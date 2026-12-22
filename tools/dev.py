#!/usr/bin/env python3
"""Headless build/deploy entry point. Never flashes USB or uses `esphome run`."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
BUILD = ROOT / '.esphome/build/bridgenet-gateway'


def digest(path): return hashlib.sha256(path.read_bytes()).hexdigest()


def input_hashes(config_file="bridgenet-gateway.yaml"):
    paths = [ROOT/'bridgenet-gateway.yaml',ROOT/'compose.yaml',ROOT/'uv.lock',ROOT/'secrets.yaml']
    paths.append(Path(config_file).resolve())
    paths += sorted((ROOT/'firmware').rglob('*.yaml'))
    paths += sorted((ROOT/'dependencies').glob('*'))
    paths += sorted((ROOT/'packages').rglob('*.yaml'))
    for suffix in ('*.h','*.cpp','*.py'): paths += sorted((ROOT/'components').rglob(suffix))
    return {str(p.relative_to(ROOT)):digest(p) for p in paths}


def binary_hashes():
    return {str(p.relative_to(ROOT)):digest(p) for p in sorted(BUILD.rglob('firmware*.bin'))}


def verify(config_file="bridgenet-gateway.yaml"):
    receipt = json.loads((ROOT/'.esphome/build-receipt.json').read_text())
    if receipt.get('config_file') != config_file or receipt['inputs'] != input_hashes(config_file) or receipt['binaries'] != binary_hashes():
        raise RuntimeError('sources, secrets or binaries changed since build; compile again')
    defines = (BUILD/'src/esphome/core/defines.h').read_text()
    for flag in ('USE_API_NOISE','USE_OTA_ENCRYPTION','USE_OTA_ENCRYPTION_REQUIRED'):
        if f'#define {flag}\n' not in defines: raise RuntimeError(f'missing encryption flag: {flag}')
    if '#define USE_OTA_PASSWORD' in defines: raise RuntimeError('unexpected legacy OTA password path')
    csv = BUILD / 'partitions.csv'
    if not csv.exists():
        matches = list(BUILD.rglob('partitions.csv'))
        if len(matches) != 1: raise RuntimeError('partition table missing or ambiguous; compile first')
        csv = matches[0]
    if (BUILD/'dependencies.lock').read_text() != (ROOT/'dependencies/esp-idf.lock.yaml').read_text():
        raise RuntimeError('resolved ESP-IDF component lock differs from reference')
    rows = [line.split(',') for line in csv.read_text().splitlines() if line.strip() and not line.startswith('#')]
    slots = [r for r in rows if r[1].strip() == 'app']
    if {r[2].strip() for r in slots} != {'ota_0','ota_1'}: raise RuntimeError('expected two OTA app slots')
    size = min(int(r[4].strip(),0) for r in slots)
    bins = {p.name:p for p in BUILD.rglob('firmware*.bin')}
    app = bins.get('firmware.ota.bin') or bins.get('firmware.bin')
    factory = bins.get('firmware.factory.bin')
    if app is None or factory is None: raise RuntimeError('app or factory binary missing')
    if app.stat().st_size > size*0.9: raise RuntimeError('less than 10% OTA slot headroom')
    if factory.stat().st_size > 4*1024*1024: raise RuntimeError('factory image exceeds flash')
    if app.read_bytes()[0] != 0xe9 or factory.read_bytes()[0] != 0xe9: raise RuntimeError('unexpected ESP image magic')
    for private in ['secrets.yaml','backups/ebusd-adapter-stick-c6-original-2026-12-14.bin']:
        subprocess.run(['git','check-ignore','-q',private],cwd=ROOT,check=True)
        tracked = subprocess.check_output(['git','ls-files','--',private],cwd=ROOT,text=True)
        if tracked: raise RuntimeError('private artifact tracked')
    backup = ROOT/'backups/ebusd-adapter-stick-c6-original-2026-12-14.bin'
    expected = backup.with_suffix('.bin.sha256').read_text().split()[0]
    if digest(backup) != expected: raise RuntimeError('original backup checksum differs')
    manifest = {'ota_slot_bytes':size,'app_bytes':app.stat().st_size,'headroom_percent':round((1-app.stat().st_size/size)*100,2),
                'binaries':{str(p.relative_to(ROOT)):digest(p) for p in (app,factory)},
                'inputs':input_hashes(config_file),'config_file':config_file,'partitions':csv.read_text()}
    report=ROOT/'.esphome/verification.json';report.write_text(json.dumps(manifest,indent=2)+'\n')
    print(json.dumps({k:v for k,v in manifest.items() if k not in ('inputs','partitions')},indent=2))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('action',choices=['config','build','clean','verify','test','test-timezone','ota','logs','check-packages','check-public-tag','web-config','web-build'])
    p.add_argument('--host',help='Explicit LAN IP for OTA and API logs')
    p.add_argument('--config-file',default='bridgenet-gateway.yaml',help='Root-level local YAML (default: bridgenet-gateway.yaml)')
    args=p.parse_args();os.chdir(ROOT)
    if args.action in ('check-packages','check-public-tag','web-config','web-build'):
        import yaml
        from web import docker, VERSION
        image = yaml.safe_load((ROOT/'compose.yaml').read_text())['services']['esphome']['image']
        (ROOT/'.esphome').mkdir(exist_ok=True)
        cmd = docker('run','--rm','--entrypoint','python3','-w','/config',
                     '-e','ESPHOME_ESP_IDF_PREFIX=/cache/idf',
                     '-e','PLATFORMIO_CORE_DIR=/cache/platformio',
                     '-e','PIP_CONSTRAINT=/config/dependencies/idf-python.txt',
                     '-v','bridgenet-web-cache:/cache')
        # Public checks never mount personal YAML, credentials, backups or captures.
        for name in ('components','packages','firmware','dependencies','tools','tests','licenses','site',
                     'LICENSE','THIRD_PARTY_NOTICES.md','compose.yaml','pyproject.toml','uv.lock',
                     'bridgenet-gateway.yaml'):
            cmd+=['-v',f'{ROOT/name}:/config/{name}:ro']
        if args.action!='check-public-tag':
            work_name = 'package-validation' if args.action=='check-packages' else 'web'
            work = ROOT/'.esphome'/work_name
            work.mkdir(exist_ok=True)
            cmd+=['-v',f'{work}:/config/.esphome/{work_name}']
        if args.action=='check-public-tag':
            cmd+=['-v',f'{ROOT/".git"}:/config/.git:ro','-e',f'GITHUB_REF={os.environ.get("GITHUB_REF", f"refs/tags/v{VERSION}")}']
        script = {'check-packages':['tests/check_packages.py'],
                  'check-public-tag':['tools/check_public_tag.py']}.get(args.action,['tools/web.py',args.action])
        subprocess.run(cmd+[image,*script],check=True);return
    selected = Path(args.config_file).resolve()
    if args.action != 'config' and selected.parent != ROOT:
        p.error('build/deploy configurations must be at the repository root')
    args.config_file = str(selected.relative_to(ROOT)) if selected.is_relative_to(ROOT) else str(selected)
    os.environ.setdefault("UV_CACHE_DIR", str(ROOT/".cache/uv"))
    if args.action=='verify': verify(args.config_file);return
    if args.action=='test-timezone':
        subprocess.run(['uv','run','--locked','python','tests/test_native_time.py'],check=True)
        return
    if args.action=='test':
        subprocess.run(['uv','run','--locked','pytest','-q'],check=True)
        binary=ROOT/'.esphome/core-tests';binary.parent.mkdir(exist_ok=True)
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-Icomponents/bridgenet','tests/test_core.cpp','-o',str(binary)],check=True)
        subprocess.run([str(binary)],check=True)
        component=ROOT/'.esphome/research-tests'
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-Itests/stubs','-Icomponents/bridgenet','tests/test_research.cpp','components/bridgenet/bridgenet.cpp','components/bridgenet_aquanext/bridgenet_aquanext.cpp','-o',str(component)],check=True)
        subprocess.run([str(component)],check=True)
        publication=ROOT/'.esphome/publication-tests'
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-DUSE_SENSOR','-Itests/stubs','-Icomponents/bridgenet','tests/test_publication.cpp','components/bridgenet/bridgenet.cpp','components/bridgenet/publication.cpp','components/bridgenet_aquanext/bridgenet_aquanext.cpp','components/bridgenet_aquanext/publication.cpp','-o',str(publication)],check=True)
        subprocess.run([str(publication)],check=True)
        generic=ROOT/'.esphome/generic-tests'
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-Itests/stubs','-Icomponents/bridgenet',
                        'tests/test_generic.cpp','components/bridgenet/bridgenet.cpp','components/bridgenet/publication.cpp','-o',str(generic)],check=True)
        subprocess.run([str(generic)],check=True)
        controls=ROOT/'.esphome/control-tests'
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-DUSE_SENSOR','-DUSE_TIME','-DUSE_DATETIME_DATETIME',
                        '-Itests/stubs','-Icomponents/bridgenet','tests/test_controls.cpp','components/bridgenet/bridgenet.cpp','components/bridgenet/publication.cpp',
                        'components/bridgenet_aquanext/bridgenet_aquanext.cpp','components/bridgenet_aquanext/publication.cpp',
                        'components/bridgenet_aquanext/holiday_end.cpp','-o',str(controls)],check=True)
        subprocess.run([str(controls)],check=True)
        print('C++ policy, correlation, bounded queue and production component lifecycle: passed');return
    command={'build':'compile','ota':'upload'}.get(args.action,args.action)
    if args.action in ('ota','logs'):
        if not args.host: p.error('--host IP is required')
        import ipaddress
        ipaddress.ip_address(args.host)
        if args.action=='ota': verify(args.config_file)
    cmd=['docker','--context',os.environ.get('BRIDGENET_DOCKER_CONTEXT','colima'),'compose','run','--rm']
    validation_config=args.config_file
    if args.config_file!='bridgenet-gateway.yaml':
        validation_config=selected.name if selected.parent == ROOT else 'validation.yaml'
        cmd+=['-v',f'{selected}:/config/{validation_config}:ro']
    cmd+=['esphome',command,validation_config]
    if args.host: cmd+=['--device',args.host]
    if args.action in ('config','build'):
        path=ROOT/f'.esphome/{args.action}.log';path.parent.mkdir(exist_ok=True)
        diagnostic_path=ROOT/f'.esphome/{args.action}.stderr.log'
        before = input_hashes(args.config_file) if args.action=='build' else None
        with path.open('w') as stream, diagnostic_path.open('w') as diagnostics:
            result=subprocess.run(cmd,stdout=stream,stderr=diagnostics)
        print(f'{args.action}: {"OK" if result.returncode==0 else "FAILED"}; private logs: {path}, {diagnostic_path}')
        if result.returncode: raise SystemExit(result.returncode)
        if args.action=='build':
            if before != input_hashes(args.config_file): raise RuntimeError('build inputs changed during compilation; rebuild')
            freeze_cmd=['docker','--context',os.environ.get('BRIDGENET_DOCKER_CONTEXT','colima'),'compose','run','--rm','--entrypoint','/cache/idf/penvs/5.5.6/bin/python','esphome','-m','pip','freeze']
            freeze=subprocess.check_output(freeze_cmd,text=True)
            if freeze.strip() != (ROOT/'dependencies/idf-python.txt').read_text().strip():
                raise RuntimeError('ESP-IDF Python environment drifted from dependency constraints')
            (ROOT/'.esphome/build-receipt.json').write_text(json.dumps({'config_file':args.config_file,'inputs':before,'binaries':binary_hashes()},indent=2)+'\n')
            verify(args.config_file)
    else: subprocess.run(cmd,check=True)

if __name__=='__main__':
    try: main()
    except (RuntimeError,subprocess.CalledProcessError) as exc:
        print(str(exc),file=sys.stderr);raise SystemExit(1) from None

"""Build the public Standard image in an isolated directory; never contact hardware."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import zipfile
import yaml

ROOT = Path(__file__).resolve().parents[1]
VERSION = '0.1.0'
VARIANT = 'bridgenet-aquanext'
URL = 'https://guix77.github.io/esphome-bridgenet-gateway'
WORK = ROOT / '.esphome/web'
BUILD = WORK / 'build'
OUTPUT = WORK / 'public'


def docker(*args):
    return ['docker', '--context', os.environ.get('BRIDGENET_DOCKER_CONTEXT', 'colima'), *args]


def sources():
    files = [ROOT / x for x in ('LICENSE', 'THIRD_PARTY_NOTICES.md', 'compose.yaml', 'pyproject.toml', 'uv.lock')]
    for folder in ('components', 'packages', 'firmware', 'dependencies', 'tools', 'licenses'):
        files += [p for p in (ROOT / folder).rglob('*') if p.is_file() and
                  '__pycache__' not in p.parts and p.suffix not in ('.pyc',)]
    return sorted(files)


def hashes():
    return {str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sources()}


def run(action):
    WORK.mkdir(parents=True, exist_ok=True)
    config = WORK / 'public.yaml'
    # Use the same public functional packages without fetching an older release tag.
    config.write_text('''substitutions:
  variant: bridgenet-aquanext
  component_source:
    type: local
    path: /config/components
packages:
  firmware: !include /config/packages/aquanext/distribution.yaml
dashboard_import:
  package_import_url: github://guix77/esphome-bridgenet-gateway/firmware/aquanext.yaml@v0.1.0
  import_full_config: false
esphome:
  build_path: /config/.esphome/web/build
''')
    BUILD.mkdir(parents=True, exist_ok=True)
    shutil.copy2(ROOT / 'dependencies/esp-idf-web.lock.yaml', BUILD / 'dependencies.lock')
    initial = hashes()
    image = yaml.safe_load((ROOT / 'compose.yaml').read_text())['services']['esphome']['image']
    cmd = docker('run', '--rm', '--platform', 'linux/arm64', '-w', '/config',
                 '-e', 'PLATFORMIO_CORE_DIR=/cache/platformio',
                 '-e', 'PIP_CONSTRAINT=/config/dependencies/idf-python.txt',
                 '-v', 'bridgenet-web-cache:/cache')
    # No secrets.yaml, personal configuration, captures or backups are mounted.
    for folder in ('components', 'packages', 'firmware', 'dependencies', '.esphome'):
        cmd += ['-v', f'{ROOT / folder}:/config/{folder}' + ('' if folder == '.esphome' else ':ro')]
    container = cmd.copy()
    cmd += [image, 'config' if action == 'web-config' else 'compile', '/config/.esphome/web/public.yaml']
    with (WORK / 'build.log').open('w') as stream:
        result = subprocess.run(cmd, stdout=stream, stderr=subprocess.STDOUT)
    if result.returncode:
        raise RuntimeError(f'Public {action} failed; see .esphome/web/build.log')
    if action == 'web-config':
        print('Public Standard configuration: OK');return
    assert hashes() == initial, 'Build sources changed during compilation'
    defines = (BUILD / 'src/esphome/core/defines.h').read_text()
    for flag in ('USE_API_NOISE', 'USE_OTA_ENCRYPTION_PROVISIONED'):
        assert f'#define {flag}\n' in defines, f'Missing {flag}'
    assert '#define USE_API_NOISE_PSK_FROM_YAML' not in defines
    assert '#define USE_OTA_PASSWORD' not in defines
    assert '-DUSE_OTA_ENCRYPTION_REQUIRED' in (BUILD / 'build/compile_commands.json').read_text()
    assert (BUILD / 'dependencies.lock').read_bytes() == (ROOT / 'dependencies/esp-idf-web.lock.yaml').read_bytes()
    rows = [line.split(',') for line in (BUILD / 'partitions.csv').read_text().splitlines()
            if line.strip() and not line.startswith('#')]
    slots = [r for r in rows if r[1].strip() == 'app']
    assert {r[2].strip() for r in slots} == {'ota_0', 'ota_1'}
    factory, ota = (BUILD / 'build' / name for name in ('firmware.factory.bin', 'firmware.ota.bin'))
    assert factory.stat().st_size <= 4 * 1024 * 1024
    assert ota.stat().st_size <= min(int(r[4].strip(), 0) for r in slots) * .9
    assert factory.read_bytes()[0] == ota.read_bytes()[0] == 0xe9
    if OUTPUT.exists():shutil.rmtree(OUTPUT)
    shutil.copytree(ROOT / 'site', OUTPUT)
    target = OUTPUT / f'firmware/v{VERSION}/{VARIANT}'
    target.mkdir(parents=True)
    shutil.copy2(factory, target / 'factory.bin');shutil.copy2(ota, target / 'ota.bin')
    manifest = {
        'name': 'ESPHome BridgeNet gateway — Aquanext', 'version': VERSION,
        'new_install_prompt_erase': True,
        'builds': [{'chipFamily': 'ESP32-C6',
                    'parts': [{'path': f'{URL}/firmware/v{VERSION}/{VARIANT}/factory.bin', 'offset': 0}],
                    'ota': {'path': f'{URL}/firmware/v{VERSION}/{VARIANT}/ota.bin',
                            'md5': hashlib.md5(ota.read_bytes()).hexdigest(),
                            'release_url': f'https://github.com/guix77/esphome-bridgenet-gateway/blob/v{VERSION}/CHANGELOG.md'}}]}
    channel = OUTPUT / f'firmware/{VARIANT}';channel.mkdir(parents=True)
    for dest in (channel, target):
        (dest / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n')
    (target / 'sources-sha256.json').write_text(json.dumps(initial, indent=2) + '\n')
    with zipfile.ZipFile(target / 'source.zip', 'w', zipfile.ZIP_DEFLATED) as archive:
        for p in sources():archive.write(p, p.relative_to(ROOT))
    for name in ('LICENSE', 'THIRD_PARTY_NOTICES.md'):
        shutil.copy2(ROOT / name, OUTPUT / name)
    shutil.copytree(ROOT / 'licenses', OUTPUT / 'licenses')
    # Preserve notices from dependencies actually used by this build.
    for root in (BUILD / 'managed_components', ROOT / '.esphome/external_components'):
        if root.exists():
            for p in root.rglob('*'):
                if p.is_file() and p.name.upper().startswith(('LICENSE', 'LICENCE', 'COPYING', 'NOTICE')):
                    dest = OUTPUT / 'licenses' / root.name / p.relative_to(root)
                    dest.parent.mkdir(parents=True, exist_ok=True);shutil.copy2(p, dest)
    subprocess.run(container + ['--entrypoint', 'python3', image, '-c', """
import json,shutil
from pathlib import Path
import esphome
out=Path('/config/.esphome/web/public/licenses')
license=Path(esphome.__file__).resolve().parents[1]/'LICENSE'
assert license.is_file(), 'ESPHome license missing'
shutil.copy2(license,out/'ESPHome-LICENSE')
description=json.loads(Path('/config/.esphome/web/build/build/project_description.json').read_text())
idf=Path(description['idf_path'])
shutil.copy2(idf/'LICENSE',out/'ESP-IDF-LICENSE')
allowed=[idf,Path('/config/.esphome/web/build/managed_components'),Path('/config/.esphome/web/.esphome/pio_components')]
for directory in map(Path,description['build_component_paths']):
    if directory==idf or not any(directory.is_relative_to(root) for root in allowed):continue
    for p in directory.rglob('*'):
        if p.is_file() and p.name.upper().startswith(('LICENSE','LICENCE','COPYING','NOTICE')):
            dest=out/'dependencies'/directory.name/p.relative_to(directory)
            dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,dest)
"""] , check=True)
    print('Public Standard build and artifact checks: OK; .esphome/web/public')

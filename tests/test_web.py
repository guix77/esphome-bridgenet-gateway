"""Exercise installer availability and the public build boundary without hardware."""
import json
from pathlib import Path
import subprocess
import shutil
import pytest
from web import sources, VERSION, VARIANT


def test_public_sources_exclude_private_artifacts():
    paths = [str(p.relative_to(Path(__file__).resolve().parents[1])) for p in sources()]
    assert 'tools/web.py' in paths and 'packages/aquanext/developer.yaml' in paths
    assert not any('secret' in p or '.local.' in p or p.startswith(('backups/', 'captures/', '.esphome/')) for p in paths)
    public = Path('firmware/aquanext.yaml').read_text()
    assert f'@v{VERSION}' in public
    assert VARIANT in public and 'developer' not in public.lower()


@pytest.mark.parametrize('reply,available', [
    ({'ok':False},False),
    ({'ok':True,'manifest':{'version':'0.1.4','builds':[{'chipFamily':'ESP32-S3','parts':[{}]}]}},False),
    ({'ok':True,'manifest':{'version':'0.1.4','builds':[{'chipFamily':'ESP32-C6','parts':[{'path':'factory.bin','offset':0}]}]}},True),
])
def test_installer_only_offers_available_c6_release(reply, available):
    if not shutil.which('node'):pytest.skip('Node is needed for browser-module checks')
    script = '''
import fs from 'node:fs';
const reply=JSON.parse(process.argv[1]);
const status={textContent:''}, installer={hidden:true,setAttribute(key,value){this[key]=value;}};
const document={getElementById(id){return id==='status'?status:installer;}};
const fetch=async()=>({ok:reply.ok,json:async()=>reply.manifest});
const AsyncFunction=Object.getPrototypeOf(async function(){}).constructor;
await new AsyncFunction('document','fetch',fs.readFileSync('site/site.js','utf8'))(document,fetch);
console.log(JSON.stringify({hidden:installer.hidden,status:status.textContent,manifest:installer.manifest}));
'''
    result = subprocess.check_output(['node','--input-type=module','-e',script,json.dumps(reply)],text=True)
    state=json.loads(result)
    assert state['hidden'] is not available
    if available:assert state['manifest']=='./firmware/bridgenet-aquanext/manifest.json'
    else:assert 'not available' in state['status']


def test_public_lock_preserves_existing_dependency_pins():
    import yaml
    base = yaml.safe_load(Path('dependencies/esp-idf.lock.yaml').read_text())
    web = yaml.safe_load(Path('dependencies/esp-idf-web.lock.yaml').read_text())
    assert web['target'] == base['target'] == 'esp32c6'
    for key, dependency in base['dependencies'].items():
        assert web['dependencies'][key] == dependency
    assert set(web['dependencies'])-set(base['dependencies']) == {'bblanchon/arduinojson','improv/Improv'}


@pytest.fixture
def relocated_web_lock(monkeypatch, tmp_path):
    import web
    import yaml
    monkeypatch.setattr(web, 'WORK', tmp_path)
    monkeypatch.setattr(web, 'BUILD', tmp_path / 'build')
    (web.BUILD / 'src').mkdir(parents=True)
    path = tmp_path / '.esphome/pio_components/idf/269704ad/improv/Improv'
    (web.BUILD / 'src/idf_component.yml').write_text(yaml.safe_dump({
        'dependencies': {'improv/Improv': {'override_path': str(path)}}}))
    resolved = yaml.safe_load(Path('dependencies/esp-idf-web.lock.yaml').read_text())
    resolved['dependencies']['improv/Improv']['source']['path'] = str(path)
    resolved['manifest_hash'] = '1' * 64
    return web, resolved


def test_public_lock_accepts_workspace_and_cache_relocation(relocated_web_lock):
    import yaml
    web, resolved = relocated_web_lock
    (web.BUILD / 'dependencies.lock').write_text(yaml.safe_dump(resolved, sort_keys=False))
    web.verify_dependency_lock()


@pytest.mark.parametrize('change', [
    lambda lock: lock['dependencies']['esphome/noise-c'].update(version='different'),
    lambda lock: lock['dependencies']['esphome/libsodium'].update(component_hash='0' * 64),
    lambda lock: lock['dependencies']['espressif/mdns']['source'].update(registry_url='https://invalid.example/'),
    lambda lock: lock['dependencies']['improv/Improv']['source'].update(path='/tmp/other/improv/Improv'),
    lambda lock: lock['dependencies'].pop('bblanchon/arduinojson'),
    lambda lock: lock['dependencies'].update(unexpected={'version': '1.0.0'}),
    lambda lock: lock['direct_dependencies'].pop(),
    lambda lock: lock.update(target='esp32s3'),
])
def test_public_lock_rejects_dependency_drift(relocated_web_lock, change):
    import yaml
    web, resolved = relocated_web_lock
    change(resolved)
    (web.BUILD / 'dependencies.lock').write_text(yaml.safe_dump(resolved))
    with pytest.raises(RuntimeError, match='dependency lock differs'):
        web.verify_dependency_lock()


def test_public_lock_rejects_manifest_source_outside_cache(relocated_web_lock):
    import yaml
    web, resolved = relocated_web_lock
    (web.BUILD / 'src/idf_component.yml').write_text(yaml.safe_dump({
        'dependencies': {'improv/Improv': {'override_path': '/tmp/unexpected/improv/Improv'}}}))
    (web.BUILD / 'dependencies.lock').write_text(yaml.safe_dump(resolved))
    with pytest.raises(RuntimeError, match='Improv source'):
        web.verify_dependency_lock()


@pytest.mark.parametrize('existing', [False, True])
def test_public_build_leaves_lock_generation_to_idf(monkeypatch, tmp_path, existing):
    import web
    monkeypatch.setattr(web, 'WORK', tmp_path)
    monkeypatch.setattr(web, 'BUILD', tmp_path / 'build')
    monkeypatch.setattr(web, 'hashes', lambda: {})
    web.BUILD.mkdir()
    lock = web.BUILD / 'dependencies.lock'
    if existing:
        lock.write_text('actual solver output')

    def run(command, **kwargs):
        assert lock.exists() == existing
        if existing:
            assert lock.read_text() == 'actual solver output'
        kwargs['stdout'].write('test compilation stopped\n')
        return subprocess.CompletedProcess(command, 1)

    monkeypatch.setattr(web.subprocess, 'run', run)
    with pytest.raises(RuntimeError, match='test compilation stopped'):
        web.run('web-build')


def test_public_tag_validation_isolates_and_cleans_each_cache(monkeypatch):
    import check_public_tag
    work = []
    validated = []
    monkeypatch.setenv('GITHUB_REF', 'refs/tags/v0.1.4')
    monkeypatch.setattr(check_public_tag.subprocess, 'check_output', lambda *args, **kwargs: 'same-commit\n')

    def run(command, **kwargs):
        if command[0] == 'git':
            checkout = Path(command[-1])
            checkout.mkdir()
            work.append(checkout.parent)
        else:
            assert command[:2] == ['esphome', 'config']
            config = Path(command[2])
            assert 'validation-password' in config.read_text()
            cache = Path(kwargs['env']['ESPHOME_DATA_DIR']) / 'packages'
            assert not cache.exists()
            cache.mkdir(parents=True)
            (cache / 'cache.lock').write_text('fixture')
            validated.append(config.parent.name)
        return subprocess.CompletedProcess(command, 0, stdout='', stderr='')

    monkeypatch.setattr(check_public_tag.subprocess, 'run', run)
    check_public_tag.main()
    assert validated == ['standard', 'developer']
    assert len(work) == 1 and not work[0].exists()

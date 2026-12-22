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
    ({'ok':True,'manifest':{'version':'0.1.3','builds':[{'chipFamily':'ESP32-S3','parts':[{}]}]}},False),
    ({'ok':True,'manifest':{'version':'0.1.3','builds':[{'chipFamily':'ESP32-C6','parts':[{'path':'factory.bin','offset':0}]}]}},True),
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


def test_public_tag_validation_isolates_and_cleans_each_cache(monkeypatch):
    import check_public_tag
    work = []
    validated = []
    monkeypatch.setenv('GITHUB_REF', 'refs/tags/v0.1.3')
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

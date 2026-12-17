"""Validate public package references from an empty disposable cache, never hardware."""
import os
from pathlib import Path
import subprocess
import tempfile
import yaml
from web import ROOT, VERSION, docker


def main():
    tag = f'v{VERSION}'
    ref = os.environ.get('GITHUB_REF', f'refs/tags/{tag}')
    assert ref == f'refs/tags/{tag}', 'Release tag must match the pinned project version'
    with tempfile.TemporaryDirectory(prefix='bridgenet-public-') as name:
        work = Path(name)
        remote = work / 'source'
        subprocess.run(['git', 'clone', '--quiet', '--depth', '1', '--branch', tag,
                        'https://github.com/guix77/esphome-bridgenet-gateway.git', str(remote)], check=True)
        head = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
        published = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=remote, text=True).strip()
        assert head == published, 'The public tag does not point to this checkout'
        image = yaml.safe_load((ROOT / 'compose.yaml').read_text())['services']['esphome']['image']
        for profile in ('standard', 'developer'):
            config = work / profile / 'install.yaml';config.parent.mkdir()
            config.write_text(f'''packages:
  standard: github://guix77/esphome-bridgenet-gateway/packages/aquanext/base.yaml@{tag}
''' + (f'  developer: github://guix77/esphome-bridgenet-gateway/packages/aquanext/developer.yaml@{tag}\n' if profile == 'developer' else '') + '''wifi:
  ssid: validation
  password: validation-password
api:
  encryption:
    key: AQIDBAUGBwgJCgsMDQ4PEBESExQVFhcYGRobHB0eHyA=
''')
            with (config.parent / 'validation.log').open('w') as stream:
                subprocess.run(docker('run', '--rm', '--user', f'{os.getuid()}:{os.getgid()}',
                                      '--platform', 'linux/arm64', '-v',
                                      f'{config.parent}:/config', '-w', '/config', image,
                                      'config', 'install.yaml'), stdout=stream, stderr=subprocess.STDOUT, check=True)
            print(f'PASS empty-cache public packages: {profile}')


if __name__ == '__main__':main()

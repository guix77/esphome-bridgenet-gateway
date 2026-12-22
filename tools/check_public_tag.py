"""Validate public package references from an empty disposable cache, never hardware."""
import os
from pathlib import Path
import subprocess
import tempfile
from web import ROOT, VERSION


def main():
    tag = f'v{VERSION}'
    ref = os.environ.get('GITHUB_REF', f'refs/tags/{tag}')
    assert ref == f'refs/tags/{tag}', 'Release tag must match the pinned project version'
    with tempfile.TemporaryDirectory(prefix='bridgenet-public-') as name:
        work = Path(name)
        remote = work / 'source'
        subprocess.run(['git', 'clone', '--quiet', '--depth', '1', '--branch', tag,
                        'https://github.com/guix77/esphome-bridgenet-gateway.git', str(remote)], check=True)
        head = subprocess.check_output(['git', '-c', f'safe.directory={ROOT}', 'rev-parse', 'HEAD'],
                                       cwd=ROOT, text=True).strip()
        published = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=remote, text=True).strip()
        assert head == published, 'The public tag does not point to this checkout'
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
            env = {**os.environ, 'ESPHOME_DATA_DIR': str(config.parent / '.esphome')}
            result = subprocess.run(['esphome', 'config', str(config)],
                                    capture_output=True, text=True, env=env)
            if result.returncode:
                raise RuntimeError(f'{profile}: ESPHome config failed\n{result.stderr}\n{result.stdout}')
            print(f'PASS empty-cache public packages: {profile}')


if __name__ == '__main__':main()

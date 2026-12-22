"""Check ESPHome output boundaries and public failure diagnostics without Docker."""
import subprocess

import pytest

import check_packages
import dev
import web


def test_package_resolution_parses_only_esphome_stdout(monkeypatch, tmp_path):
    monkeypatch.setattr(check_packages, 'WORK', tmp_path)

    def run(command, **kwargs):
        assert command[:2] == ['esphome', 'config']
        assert kwargs['capture_output'] and kwargs['text']
        return subprocess.CompletedProcess(command, 0, stdout='esphome:\n  name: fixture\n',
                                           stderr='INFO: diagnostic: not YAML\n')

    monkeypatch.setattr(check_packages.subprocess, 'run', run)
    assert check_packages.resolve('fixture', {}) == {'esphome': {'name': 'fixture'}}


def test_package_failure_includes_label_and_both_streams(monkeypatch, tmp_path):
    monkeypatch.setattr(check_packages, 'WORK', tmp_path)
    monkeypatch.setattr(check_packages.subprocess, 'run', lambda command, **kwargs:
                        subprocess.CompletedProcess(command, 1, stdout='Failed config: bad field',
                                                    stderr='ERROR component import failed'))
    with pytest.raises(RuntimeError) as error:
        check_packages.resolve('broken-package', {})
    assert all(text in str(error.value) for text in
               ('broken-package', 'Failed config: bad field', 'ERROR component import failed'))


def test_public_web_failure_includes_esphome_diagnostic(monkeypatch, tmp_path):
    monkeypatch.setattr(web, 'WORK', tmp_path / 'web')
    monkeypatch.setattr(web, 'BUILD', tmp_path / 'web/build')
    monkeypatch.setattr(web, 'hashes', lambda: {})

    def run(command, **kwargs):
        assert command[:2] == ['esphome', 'config']
        kwargs['stdout'].write('ERROR public schema: invalid option\n')
        return subprocess.CompletedProcess(command, 1)

    monkeypatch.setattr(web.subprocess, 'run', run)
    with pytest.raises(RuntimeError, match='ERROR public schema: invalid option'):
        web.run('web-config')


def test_local_public_check_mounts_no_personal_inputs(monkeypatch):
    commands = []
    monkeypatch.setattr(dev.sys, 'argv', ['dev.py', 'check-packages'])
    monkeypatch.setattr(dev.subprocess, 'run', lambda command, **kwargs: commands.append(command))
    dev.main()
    command, = commands
    assert command[-2:] == ['ghcr.io/esphome/esphome:2026.11.0', 'tests/check_packages.py']
    mounts = [command[index + 1] for index, value in enumerate(command) if value == '-v']
    assert mounts
    assert all('secrets.yaml' not in mount and '.local.' not in mount and 'backups' not in mount
               and 'captures' not in mount for mount in mounts)
    assert f'{dev.ROOT}:/config' not in mounts
    assert f'{dev.ROOT}/.esphome:/config/.esphome' not in mounts


def test_personal_config_failure_keeps_output_private(monkeypatch, tmp_path, capsys):
    monkeypatch.chdir(tmp_path)
    monkeypatch.setattr(dev, 'ROOT', tmp_path)
    monkeypatch.setattr(dev.sys, 'argv', ['dev.py', 'config'])

    def run(command, **kwargs):
        kwargs['stdout'].write('private-config-canary\n')
        kwargs['stderr'].write('private-diagnostic-canary\n')
        return subprocess.CompletedProcess(command, 1)

    monkeypatch.setattr(dev.subprocess, 'run', run)
    with pytest.raises(SystemExit) as error:
        dev.main()
    assert error.value.code == 1
    output = capsys.readouterr()
    assert 'canary' not in output.out + output.err
    assert 'private-config-canary' in (tmp_path / '.esphome/config.log').read_text()
    assert 'private-diagnostic-canary' in (tmp_path / '.esphome/config.stderr.log').read_text()

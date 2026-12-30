"""Check real ESPHome package composition inside the ESPHome environment.

Uses synthetic credentials and checkout-backed public references. Live remote-tag
resolution, Device Builder adoption and hardware provisioning remain separate checks.
"""
from pathlib import Path
import shutil
import re
import subprocess

import yaml


ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / '.esphome/package-validation'
SOURCE = WORK / 'source'
KEY = 'AQIDBAUGBwgJCgsMDQ4PEBESExQVFhcYGRobHB0eHyA='


class Loader(yaml.SafeLoader):
    pass


Loader.add_constructor('!lambda', lambda loader, node: loader.construct_scalar(node))
Loader.add_constructor('!secret', lambda loader, node: loader.construct_scalar(node))


def resolve(label, packages, *, credentials=True, adopted=False, extra=''):
    text = f'substitutions:\n  component_source:\n    type: local\n    path: {ROOT / "components"}\n'
    if adopted:
        text += '  name: bridgenet-custom-a1b2c3\n'
    text += '\npackages:\n'
    text += ''.join(f'  {key}: !include {SOURCE / path}\n' for key, path in packages.items())
    if credentials:
        text += f'\nwifi:\n  ssid: validation\n  password: validation-password\napi:\n  encryption:\n    key: {KEY}\n'
    if adopted:
        text += '\nesphome:\n  name: bridgenet-custom-a1b2c3\n  name_add_mac_suffix: false\n'
    path = WORK / f'{label}.yaml'
    path.write_text(text + extra)
    result = subprocess.run(['esphome', 'config', str(path)], cwd=ROOT,
                            capture_output=True, text=True)
    # These staged inputs contain only synthetic credentials, so failures are public.
    if result.returncode:
        raise RuntimeError(f'{label}: ESPHome config failed\n{result.stderr}\n{result.stdout}')
    try:
        data = yaml.load(result.stdout, Loader=Loader)
    except yaml.YAMLError as exc:
        raise RuntimeError(f'{label}: invalid resolved YAML\n{result.stderr}\n{result.stdout}') from exc
    print(f'PASS package schema: {label}', flush=True)
    return data


def actions(data):
    return {entry['action'] for entry in data['api'].get('actions', [])}


def standard(data):
    ha_time, = [clock for clock in data['time'] if clock['platform']=='homeassistant']
    assert str(ha_time['timezone']) == 'CET-1CEST,M3.5.0,M10.5.0/3'
    assert str(data['bridgenet_aquanext']['time_id']) == str(ha_time['id'])
    restart, = [button for button in data['button'] if button['platform'] == 'restart']
    assert restart['name'] == 'Restart' and not restart.get('device_id')
    assert not actions(data), 'Standard must expose no research API'
    assert not any('debug' in uart for uart in data['uart'])
    assert data['bridgenet']['continuous_acquisition']
    device, = data['esphome']['devices']
    assert device['id'] == 'aquanext_device' and device['relation'] == 'via'
    assert data['esphome']['friendly_name'] == 'BridgeNet gateway'
    for key in ('installer_p6_im_tmin', 'installer_p12_pv_tset'):
        parameter = data['bridgenet_aquanext']['entities'][key]
        assert parameter['disabled_by_default'] and parameter['entity_category'] == 'diagnostic'
        assert parameter['unit_of_measurement'] == '°C' and parameter['accuracy_decimals'] == 1
        assert parameter['device_class'] == 'temperature' and parameter.get('state_class', '') == ''
    interval = data['bridgenet_aquanext']['entities']['installer_p32_antibacterial_interval']
    assert interval['name']=='Antibacterial interval' and not interval['disabled_by_default']
    assert interval['unit_of_measurement']=='d' and interval['device_class']=='duration'
    assert interval['entity_category']=='diagnostic' and interval['accuracy_decimals']==0
    assert interval.get('state_class', '')==''
    board = data['bridgenet_aquanext']['entities']['main_board_firmware_version']
    assert board['name']=='Main board firmware version'
    assert not board['disabled_by_default'] and board['entity_category']=='diagnostic'
    assert not data['bridgenet_aquanext']['extra_read_registers']
    assert not data.get('sensor')
    assert data['bridgenet']['startup_reads']==[{'destination':0x7c,'command':0x2002,'payload':'000000'}]+[
        {'destination':0x7c,'command':0x2002,'payload':f'04{i:02x}'} for i in range(10)]
    history = data['bridgenet_aquanext']['entities']['error_history']
    assert history['name']=='Error history' and history['device_id']=='aquanext_device'
    assert history['entity_category']=='diagnostic' and history['disabled_by_default']
    for key in ('holiday_end_control', 'holidays_end', 'holidays_active'):
        assert data['bridgenet_aquanext']['entities'][key].get('entity_category', '') == ''
    for button in data['button']:
        if button['name'] in ('Program holidays', 'Stop holidays'):
            assert button.get('entity_category', '') == ''
    energy = data['bridgenet_aquanext']['entities']
    for key in ('energy_counter_1', 'energy_counter_2'):
        assert energy[key]['disabled_by_default']
    for key in ('total_energy', 'energy_counter_1', 'energy_counter_2'):
        assert energy[key]['unit_of_measurement'] == 'kWh'
        assert energy[key]['device_class'] == 'energy'
        assert energy[key]['state_class'] == 'total'
        assert energy[key].get('entity_category', '') == ''
        assert energy[key]['accuracy_decimals'] == 3
    assert data['ebus']['listen_only']
    entities = data['bridgenet_aquanext']['entities']
    assert all(not re.match(r'^P[0-9]+\b', entity['name']) for entity in entities.values())
    assert entities['clock']['disabled_by_default']
    status = entities['clock_out_of_sync']
    assert status['disabled_by_default']
    assert status['device_id'] == 'aquanext_device'
    assert status['entity_category'] == 'diagnostic' and status['device_class'] == 'problem'


def developer(data, *, model=True):
    expected = {'research_session', 'research_resume', 'research_read',
                'research_hardware', 'research_read_cached', 'research_cache',
                'research_write_session', 'research_stats', 'research_transaction'}
    if model:
        expected |= {'research_write_setting', 'research_write_clock', 'research_write_holidays'}
    assert actions(data) == expected
    assert data['uart'][0]['debug']['dummy_receiver'] is False


def compare_entity_defaults(standard_data, developer_data):
    # Walk all domains/components so new hidden Standard entities cannot be missed.
    def options(node, path=()):
        if isinstance(node, dict):
            if 'disabled_by_default' in node:
                yield path, node
            for key, child in node.items():
                yield from options(child, (*path, key))
        elif isinstance(node, list):
            for index, child in enumerate(node):
                yield from options(child, (*path, index))
    standard_entities = dict(options(standard_data))
    developer_entities = dict(options(developer_data))
    assert set(standard_entities)<=set(developer_entities), 'Developer must reuse existing entities'
    assert any(entity['disabled_by_default'] for entity in standard_entities.values())
    for path, entity in standard_entities.items():
        actual = developer_entities[path]
        expected = dict(entity, disabled_by_default=False)
        assert actual==expected, f'Unexpected Developer entity change: {path}'
    base_polls = standard_data['bridgenet']['polls']
    assert developer_data['bridgenet']['polls'][:len(base_polls)]==base_polls
    assert developer_data['bridgenet']['startup_reads']==standard_data['bridgenet']['startup_reads']


def experimental(standard_data, data):
    temperatures = set('60a0 61a0 63a0 68a0 6ba0 6d13 6f9e 709e 70a0 71a0 72a0 73a0'.split())
    states = set('49ac 4aac 42ae 49ae 62a0 d140'.split())
    af = set('40af 41af 42af 44af'.split())
    pairs = set('44d8_45d8 46d8_47d8 4cd8_4dd8 4ed8_4fd8 52d8_53d8 54d8_55d8 56d8_57d8'.split())
    hours = {'44d8_45d8': 'Heat pump operating hours', '56d8_57d8': 'Powered-on hours'}
    keys = temperatures | states | af | pairs
    sensors = {sensor['id'].removeprefix('unknown_'): sensor for sensor in data['sensor']}
    assert set(sensors)==keys
    regs = {int(r, 16) for key in keys for r in key.split('_')}
    assert set(data['bridgenet_aquanext']['extra_read_registers'])==regs
    extra = data['bridgenet']['polls'][len(standard_data['bridgenet']['polls']):]
    assert len(extra)==len(keys)
    assert {r for poll in extra for r in poll.get('registers', [poll.get('register')])}==regs
    for poll in extra:
        assert poll['destination']==0x7c and poll['command']==0x2000
        assert poll['prefer_broadcast'] and poll['retries']==0
        assert poll['after_startup']
        reg = poll.get('register')
        expected = '900s' if reg in {int(r,16) for r in temperatures} else '3600s'
        assert poll['interval']==poll['max_age']==expected
    assert sum(1/int(p['interval'][:-1]) for p in data['bridgenet']['polls']) < 0.2
    for key, sensor in sensors.items():
        assert sensor['device_id']=='aquanext_device' and not sensor['disabled_by_default']
        assert sensor['entity_category']=='diagnostic'
        assert sensor['name']==('Ariston NET temperature' if key=='63a0' else hours.get(key, f'unknown_{key}'))
        assert not sensor.get('state_class')
        if key in temperatures:
            assert sensor['device_class']=='temperature' and sensor['unit_of_measurement']=='°C'
        elif key in hours:
            assert sensor['device_class']=='duration' and sensor['unit_of_measurement']=='h'
        else:
            assert not sensor.get('device_class') and not sensor.get('unit_of_measurement')
    assert data['bridgenet']['min_request_interval']==standard_data['bridgenet']['min_request_interval']
    assert data['bridgenet']['group_reads']==standard_data['bridgenet']['group_reads']


def main():
    WORK.mkdir(parents=True, exist_ok=True)
    if SOURCE.exists():
        shutil.rmtree(SOURCE)
    for folder in ('packages', 'firmware'):
        shutil.copytree(ROOT / folder, SOURCE / folder, dirs_exist_ok=True)
    shutil.copy2(ROOT / 'bridgenet-gateway.yaml', SOURCE / 'bridgenet-gateway.yaml')
    (SOURCE / 'secrets.yaml').write_text(
        f'wifi_ssid: validation\nwifi_password: validation-password\napi_encryption_key: {KEY}\n')
    reference = SOURCE / 'firmware/aquanext.yaml'
    public = 'github://guix77/esphome-bridgenet-gateway/packages/aquanext/distribution.yaml@v0.1.4'
    assert public in reference.read_text()
    reference.write_text(reference.read_text().replace(public, '!include ../packages/aquanext/distribution.yaml'))

    local = resolve('standard', {'device': 'bridgenet-gateway.yaml'}, credentials=False)
    standard(local)
    local_dev = resolve('developer', {'device': 'bridgenet-gateway.yaml',
                                    'developer': 'packages/aquanext/developer.yaml'}, credentials=False)
    developer(local_dev)
    compare_entity_defaults(local, local_dev)
    experimental(local, local_dev)
    assert len(local['bridgenet']['polls']) == 30
    generic = resolve('generic', {'gateway': 'packages/base.yaml', 'developer': 'packages/developer.yaml'})
    developer(generic, model=False)
    assert 'bridgenet_aquanext' not in generic and not generic['bridgenet']['polls']
    assert not generic['bridgenet']['startup_reads']
    assert not generic['bridgenet']['continuous_acquisition']
    # Developer can explicitly add periodic acquisition through the shared engine.
    periodic = resolve('developer-periodic', {'gateway': 'packages/base.yaml',
                                             'developer': 'packages/developer.yaml'}, extra='''
bridgenet:
  continuous_acquisition: true
  polls:
    - destination: 0x7c
      command: 0x2000
      register: 0x6313
      interval: 300s
''')
    developer(periodic, model=False)
    assert len(periodic['bridgenet']['polls']) == 1

    web = resolve('web', {'firmware': 'firmware/aquanext.yaml'}, credentials=False)
    standard(web)
    assert web['bridgenet']['polls'] == local['bridgenet']['polls']
    assert 'ssid' not in web['wifi'] and 'password' not in web['wifi']
    assert not web['api']['encryption'].get('key')
    assert web['provisioning']['timeout'] == '10min' and 'improv_serial' in web
    assert len(web['update']) == 1 and web['http_request']['verify_ssl']
    assert '-DUSE_OTA_ENCRYPTION_REQUIRED' in web['esphome']['build_flags']
    assert {ota['platform'] for ota in web['ota']} == {'esphome', 'http_request'}
    assert web['dashboard_import']['import_full_config'] is False

    adopted = resolve('customized', {'firmware': 'firmware/aquanext.yaml',
                                    'developer': 'packages/aquanext/developer.yaml'}, adopted=True)
    developer(adopted)
    assert all(not entity['disabled_by_default']
               for entity in adopted['bridgenet_aquanext']['entities'].values())
    assert not adopted.get('update'), 'Customized builds must leave the stock channel'
    assert KEY in adopted['api']['encryption']['key']  # CLI may wrap secrets in conceal codes.
    assert not adopted['esphome']['name_add_mac_suffix']
    personal = resolve('developer-personal-override',
                       {'device': 'bridgenet-gateway.yaml',
                        'developer': 'packages/aquanext/developer.yaml'},
                       credentials=False, extra="""
bridgenet_aquanext:
  entities:
    installer_p6_im_tmin:
      disabled_by_default: true
""")
    assert personal['bridgenet_aquanext']['entities']['installer_p6_im_tmin']['disabled_by_default']
    assert not personal['bridgenet_aquanext']['entities']['installer_p12_pv_tset']['disabled_by_default']
    assert personal['bridgenet']['polls']==local_dev['bridgenet']['polls']
    print('PASS Standard/Developer isolation, profile-free research, periodic extension and Web policy')


if __name__ == '__main__':
    main()

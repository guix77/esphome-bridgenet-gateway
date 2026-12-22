import csv
import json
from pathlib import Path
import re
import yaml


def test_entity_contract():
    # Package composition keeps the original identities and metadata verbatim.
    root = yaml.compose(Path('packages/aquanext/base.yaml').read_text())
    fields = {k.value: v for k, v in root.value}
    core = {k.value: v for k, v in fields['esphome'].value}
    devices = core['devices'].value
    assert len(devices) == 1
    assert {k.value: v.value for k,v in devices[0].value} == {
        'id':'aquanext_device', 'name':'Aquanext', 'relation':'via'}
    component = {k.value: v for k,v in fields['bridgenet_aquanext'].value}
    entities = {k.value: v for k,v in component['entities'].value}
    business = [name for name,node in entities.items()
                if any(k.value=='device_id' and v.value=='aquanext_device' for k,v in node.value)]
    assert len(business) == 32
    assert {k.value:v.value for k,v in entities['clock'].value}['disabled_by_default'] == 'true'
    diagnostic = {k.value:v.value for k,v in entities['clock_out_of_sync'].value}
    assert diagnostic == {'name':'Clock out of sync', 'device_id':'aquanext_device',
                          'entity_category':'diagnostic', 'device_class':'problem',
                          'disabled_by_default':'true'}
    assert not {'normal_temperature_setpoint','reduced_temperature_setpoint',
                'anti_legionella_temp','power','boost','preheat','heating_mode',
                'schedule_mode','anti_legionella','sync_clock'} & entities.keys()
    for key in ('antibacterial_temperature','tank_volume'):
        entry = {k.value:v.value for k,v in entities[key].value}
        assert entry['entity_category'] == 'diagnostic'
        assert entry['disabled_by_default'] == 'true'
    assert {'switch','select','number','button'} <= fields.keys()
    switches = [{k.value:v for k,v in node.value} for node in fields['switch'].value]
    assert {node['id'].value for node in switches} == {'power','boost','preheat','silent','antibacterial','sync_clock'}
    sync = next(node for node in switches if node['id'].value == 'sync_clock')
    assert sync['restore_mode'].value == 'RESTORE_DEFAULT_ON'
    assert 'antibacterial' not in entities
    controls = []
    for domain in ('switch','number','select','button'):
        controls.extend({k.value:v.value for k,v in node.value} for node in fields[domain].value)
    controls.append({k.value:v.value for k,v in entities['holiday_end_control'].value})
    assert {node['name'] for node in controls if node.get('entity_category') != 'config'} == {'Boost','Heating mode','Schedule mode','Holiday end','Program holidays','Stop holidays'}
    assert {node['name'] for node in controls if node.get('entity_category') == 'config'} == {
        'Power','Normal temperature setpoint','Reduced temperature setpoint',
        'Preheat','Silent','Antibacterial','Sync clock'}
    assert all(node.get('disabled_by_default','false') == 'false' for node in controls)
    assert 'holiday_end_control' in entities
    assert {k.value:v.value for k,v in entities['holidays_end'].value} == {
        'name':'Actual holiday end', 'device_id':'aquanext_device'}
    core = {k.value: v for k,v in fields['bridgenet'].value}
    assert core['continuous_acquisition'].value == 'true'
    developer = yaml.compose(Path('packages/developer.yaml').read_text())
    developer = {k.value: v for k, v in developer.value}
    developer['bridgenet'] = {k.value: v.value for k, v in developer['bridgenet'].value}
    assert developer['bridgenet']['allow_active_reads'] == 'true'
    assert developer['bridgenet']['allow_writes'] == 'true'


def test_error_table_preserves_original_contract():
    rows = csv.reader(Path('reference/ebusd/config/_templates.csv').read_text().splitlines())
    original = next(row for row in rows if row and row[0]=='error_code')[2]
    expected = {int(k):v for k,v in (item.split('=',1) for item in original.split(';') if '=' in item)}
    copied = {int(k):json.loads(v) for k,v in re.findall(
        r'case (\d+): return (".*?");', Path('components/bridgenet_aquanext/error_labels.h').read_text())}
    assert copied == expected


def test_temperature_slots_match_reference_registers():
    import ast
    source = ast.parse(Path('components/bridgenet_aquanext/__init__.py').read_text())
    names = next(ast.literal_eval(node.value) for node in source.body
                 if isinstance(node, ast.Assign) and any(isinstance(t,ast.Name) and t.id=='TEMPERATURES' for t in node.targets))
    rows = csv.reader(Path('reference/ebusd/config/aquanext.csv').read_text().splitlines())
    reference = {row[2]:int(row[7],16) for row in rows if row and row[0] in ('r2','b') and len(row)>7 and row[2] in names}
    header = Path('components/bridgenet_aquanext/publication.h').read_text().split('TEMPERATURE_IDS[]={',1)[1].split('};',1)[0]
    actual = [int(value,16) for value in re.findall(r'0x[0-9a-f]+',header)]
    assert actual == [reference[name] for name in names]


def test_equipment_timezone_is_explicit_and_configurable():
    root = yaml.compose(Path('packages/aquanext/base.yaml').read_text())
    fields = {k.value: v for k, v in root.value}
    clocks = [{k.value: v.value for k, v in clock.value} for clock in fields['time'].value]
    assert clocks == [{'platform': 'homeassistant', 'id': 'ha_time', 'timezone': '${device_timezone}'}]
    substitutions = {k.value: v.value for k,v in fields['substitutions'].value}
    assert substitutions['device_timezone'] == 'Europe/Paris'


def test_p6_p12_read_only_installer_contract():
    root = yaml.compose(Path('packages/aquanext/base.yaml').read_text())
    fields = {k.value: v for k,v in root.value}
    component = {k.value: v for k,v in fields['bridgenet_aquanext'].value}
    entities = {k.value: v for k,v in component['entities'].value}
    core = {k.value: v for k,v in fields['bridgenet'].value}
    polls = [{k.value:v.value for k,v in node.value} for node in core['polls'].value]
    for key, label, register in (('installer_p6_im_tmin', 'I-M TMIN', 0x738e),
                                 ('installer_p12_pv_tset', 'PV TSET', 0x6e8b)):
        entry = {k.value:v.value for k,v in entities[key].value}
        assert entry == {'name':label, 'device_id':'aquanext_device',
                         'entity_category':'diagnostic', 'disabled_by_default':'true'}
        poll = next(p for p in polls if 'register' in p and int(p['register'],0)==register)
        assert int(poll['destination'],0)==0x7c and int(poll['command'],0)==0x2000
        assert poll['interval']==poll['max_age']=='3600s'
        for domain in ('number', 'switch', 'select'):
            assert all(key not in yaml.serialize(node) for node in fields[domain].value)


def test_developer_enablement_overlay_covers_every_hidden_standard_entity():
    root = yaml.compose(Path('packages/aquanext/base.yaml').read_text())
    fields = {k.value:v for k,v in root.value}
    component = {k.value:v for k,v in fields['bridgenet_aquanext'].value}
    entities = {k.value:v for k,v in component['entities'].value}
    hidden = {key for key,node in entities.items()
              if any(k.value=='disabled_by_default' and v.value=='true' for k,v in node.value)}
    root = yaml.compose(Path('packages/aquanext/developer.yaml').read_text())
    developer = {k.value:v for k,v in root.value}
    component = {k.value:v for k,v in developer['bridgenet_aquanext'].value}
    assert set(component)=={'entities', 'extra_read_registers'}
    overrides = {k.value:v for k,v in component['entities'].value}
    assert set(overrides)==hidden
    for node in overrides.values():
        assert {k.value:v.value for k,v in node.value}=={'disabled_by_default':'false'}


def test_installer_display_names_keep_internal_keys_without_menu_prefixes():
    root = yaml.compose(Path('packages/aquanext/base.yaml').read_text())
    fields = {k.value:v for k,v in root.value}
    component = {k.value:v for k,v in fields['bridgenet_aquanext'].value}
    entities = {k.value:v for k,v in component['entities'].value}
    expected = {
        'antibacterial_temperature': 'Antibacterial temperature',
        'installer_p4_set_max': 'Maximum setpoint',
        'installer_p5_set_min': 'Minimum setpoint',
        'installer_p6_im_tmin': 'I-M TMIN',
        'installer_p7_tmax_hp': 'Maximum heat pump temperature',
        'installer_p8_tminair': 'Minimum air temperature',
        'installer_p9_hyst_hp': 'Heat pump hysteresis',
        'tank_volume': 'Tank volume',
        'installer_p12_pv_tset': 'PV TSET',
    }
    for key, name in expected.items():
        options = {k.value:v.value for k,v in entities[key].value}
        assert options['name']==name
        assert options['device_id']=='aquanext_device'
        assert options['entity_category']=='diagnostic' and options['disabled_by_default']=='true'
    assert all(not re.match(r'^P[0-9]+\b', v.value)
               for node in entities.values() for k,v in node.value if k.value=='name')


def test_startup_diagnostics_have_one_read_per_request_and_read_only_text():
    root = yaml.compose(Path('packages/aquanext/base.yaml').read_text())
    fields = {k.value:v for k,v in root.value}
    core = {k.value:v for k,v in fields['bridgenet'].value}
    reads = [{k.value:v.value for k,v in node.value} for node in core['startup_reads'].value]
    assert reads==[{'destination':'0x7c','command':'0x2002','payload':'000000'}]+[
        {'destination':'0x7c','command':'0x2002','payload':f'04{i:02x}'} for i in range(10)]
    component = {k.value:v for k,v in fields['bridgenet_aquanext'].value}
    entities = {k.value:v for k,v in component['entities'].value}
    assert {k.value:v.value for k,v in entities['main_board_firmware_version'].value}=={
        'name':'Main board firmware version', 'device_id':'aquanext_device',
        'entity_category':'diagnostic','disabled_by_default':'false'}
    assert {k.value:v.value for k,v in entities['error_history'].value}=={
        'name':'Error history', 'device_id':'aquanext_device',
        'entity_category':'diagnostic','disabled_by_default':'true'}


def test_optimistic_controls_share_profile_presentation_without_template_optimism():
    root = yaml.compose(Path('packages/aquanext/base.yaml').read_text())
    fields = {k.value: v for k, v in root.value}
    component = {k.value: v for k, v in fields['bridgenet_aquanext'].value}
    controls = {k.value: v.value for k, v in component['controls'].value}
    expected = {'power':'0220', 'heating_mode':'de89', 'schedule_mode':'c028',
                'preheat':'0c88', 'antibacterial':'0b20', 'silent':'0b21', 'boost':'1a21'}
    assert controls == {key:key for key in expected}
    for domain in ('switch', 'select'):
        for entry in fields[domain].value:
            options = {k.value: v.value for k, v in entry.value}
            key = options['id']
            if key in expected:
                assert f'.control_value(0x{expected[key]})' in options['lambda']
                assert options.get('optimistic', 'false') == 'false'


def test_antibacterial_interval_enabled_diagnostic():
    root = yaml.compose(Path('packages/aquanext/base.yaml').read_text())
    fields = {k.value: v for k,v in root.value}
    component = {k.value: v for k,v in fields['bridgenet_aquanext'].value}
    entities = {k.value: v for k,v in component['entities'].value}
    entry = {k.value:v.value for k,v in entities['installer_p32_antibacterial_interval'].value}
    assert entry == {'name':'Antibacterial interval', 'device_id':'aquanext_device',
                     'entity_category':'diagnostic', 'disabled_by_default':'false'}
    core = {k.value: v for k,v in fields['bridgenet'].value}
    polls = [{k.value:v.value for k,v in node.value} for node in core['polls'].value]
    poll = next(p for p in polls if p.get('register')=='0x712b')
    assert poll['destination']=='0xfe' and poll['command']=='0x2001'
    assert poll['interval']==poll['max_age']=='3600s'


def test_initial_acquisition_orders_user_data_before_diagnostics():
    root = yaml.compose(Path('packages/aquanext/base.yaml').read_text())
    fields = {k.value: v for k,v in root.value}
    core = {k.value: v for k,v in fields['bridgenet'].value}
    polls = [{k.value:v for k,v in node.value} for node in core['polls'].value]
    ids = [int(p['register'].value,0) if 'register' in p else
           int(p['registers'].value[0].value,0) for p in polls]
    essential = {0x0220,0xde89,0x1a21,0xc028,0x6126,0x6226}
    temperatures = {0x6713,0x6313,0x6413,0x6513}
    energy = {0x40da,0x52da,0x54da}
    secondary = {0x0c88,0x0b21,0x0b20,0x712b}
    groups = [essential, temperatures, energy, secondary]
    for first, second in zip(groups, groups[1:]):
        assert max(ids.index(r) for r in first) < min(ids.index(r) for r in second)
    early = set.union(*groups)
    assert set(ids[:len(early)]) == early
    for reg, poll in zip(ids, polls):
        assert poll.get('after_startup') is None if reg in early else poll['after_startup'].value=='true'

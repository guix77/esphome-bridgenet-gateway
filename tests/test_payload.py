import json
import random
import subprocess
from pathlib import Path

import pytest
from bridgenet_cli.payload import decode, decode_telegram
from bridgenet_cli.telegram import parse_telegram
from bridgenet_cli.aquanext import interpret


@pytest.fixture(scope='module')
def runner(tmp_path_factory):
    exe = tmp_path_factory.mktemp('decoder')/'decode'
    subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-Icomponents/bridgenet',
                    'tests/decoder_runner.cpp', '-o', str(exe)], check=True)
    return exe


def compare(runner, vectors):
    text = ''.join(f'{cmd} {data.hex() or "-"} {"-" if reply is None else reply.hex() or "empty"}\n'
                   for cmd, data, reply in vectors)
    # Empty reply needs an unambiguous runner token.
    result = subprocess.run([str(runner)], input=text, text=True, capture_output=True, check=True)
    actual = [json.loads(line) for line in result.stdout.splitlines()]
    assert actual == [decode(*v) for v in vectors]


def test_structures_and_unknowns(runner):
    vectors = [(0x2010, bytes.fromhex('d69a0100c29a0203'), None),
               (0x2020, bytes.fromhex('02200161261c02'), None),
               (0x2000, bytes.fromhex('63130220'), bytes.fromhex('03ca0001')),
               (0x2000, bytes.fromhex('63130220'), b'\x00'),
               (0x200e, bytes.fromhex('612626029001bc02'), None)]
    compare(runner, vectors)
    d=decode(*vectors[0]); assert [r['id'] for r in d['registers']]==[0xd69a,0xc29a]
    assert d['registers'][1]['flag']==3
    assert decode(0x2020, bytes.fromhex('022001800001'))['status']=='unknown_width'
    assert decode(0x2000, bytes.fromhex('63130220'), b'\x01\x00\x00')['status']=='unsupported_mask'
    assert interpret(0x7c,0x2000,0x6313,bytes.fromhex('ca00'))['value']==20.2
    assert interpret(0x77,0x200e,0x6126,bytes.fromhex('26029001bc02'))['limits']==[40,70]
    assert interpret(0x13,0x2000,0x6313,bytes.fromhex('ca00')) is None


def test_differential_malformed_and_reordered(runner):
    rng=random.Random(4); vectors=[]
    for cmd in (0x2010,0x200f,0x2020):
        for _ in range(100):
            ids=rng.sample([0x0220,0x6126,0xc028,0x4040],4)
            data=b''.join(reg.to_bytes(2,'big')+bytes([1])*(1 if reg>>8 in (2,0xc0) else 2)
                          +(b'\x03' if cmd!=0x2020 else b'') for reg in ids)
            vectors.extend((cmd,data[:i],None) for i in range(len(data)+1))
    for _ in range(600):
        cmd=rng.choice([0x2000,0x2001,0x200e,0x2010,0x2020,0x2034])
        vectors.append((cmd,rng.randbytes(rng.randrange(35)),rng.choice([None,b'',b'\x00',b'\x01']) if cmd in (0x2000,0x2001) else None))
    compare(runner,vectors)


def test_public_wire_fixture(runner):
    vectors=[]
    for line in Path('tests/fixtures/nimbus-wire.txt').read_text().splitlines():
        if line.startswith('#'): continue
        tg=parse_telegram(line)
        assert tg.status=='ok'
        vectors.append(((tg.pb<<8)|tg.sb,tg.data,tg.reply))
        assert decode_telegram(tg)['raw']==(tg.reply if tg.reply is not None and tg.pbsb in ('2000','2001') else tg.data).hex()
    compare(runner,vectors)


def test_grouping_independent_register_summary(tmp_path):
    from bridgenet_cli.main import summary
    from bridgenet_cli.telegram import crc_of, escape
    entries = [bytes.fromhex('022001'), bytes.fromhex('61261c02'), bytes.fromhex('c02802')]
    def capture(name, groups):
        path = tmp_path/name
        stream = bytearray(b'\xaa')
        for group in groups:
            data = b''.join(group)
            frame = bytes.fromhex('77fe2020') + bytes([len(data)]) + data
            stream.extend(escape(frame + bytes([crc_of(frame)])) + b'\xaa')
        path.write_text(json.dumps({'kind':'uart','status':'rx','hex':stream.hex()})+'\n')
        return summary(path)
    a = capture('grouped.jsonl', [entries])
    b = capture('split.jsonl', [[entries[2]], [entries[0]], [entries[1]]])
    assert a['registers'] == b['registers']
    assert a['telegrams'] != b['telegrams']


def test_raw_tail_and_no_speculative_semantics():
    from bridgenet_cli.telegram import Telegram
    tg = Telegram(None, '', 'ok', src=0x77, dst=0xfe, pb=0x20, sb=0x20,
                  data=bytes.fromhex('0220018000aabb'))
    result = decode_telegram(tg)
    assert result['status'] == 'unknown_width'
    assert result['remainder'] == '8000aabb'
    assert result['registers'][0]['raw'] == '01'
    assert result['raw'] == tg.data.hex()
    tg.data = bytes.fromhex('61261c0200')
    assert decode_telegram(tg)['status'] == 'truncated_id'
    assert decode(0x200e, bytes.fromhex('61261c02'))['status'] == 'truncated_value'
    assert decode(0x2010, bytes.fromhex('022001'))['status'] == 'missing_flag'
    assert decode(0x2000, bytes.fromhex('6313'), b'')['status'] == 'missing_mask'

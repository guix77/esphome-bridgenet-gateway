import io
import json
from pathlib import Path
import pytest
from bridgenet_cli.capture import CaptureWriter, Replay, parse_log
from bridgenet_cli.telegram import crc_of, escape, parse_telegram


@pytest.mark.parametrize(("logical", "wire", "crc"), [
    ("a9", "a900", 0xed),
    ("aa", "a901", 0xec),
    ("a9aa", "a900a901", 0x8a),
    ("77fe201004a9aa00", "77fe201004a900a90100", 0xef),
])
def test_escaped_crc_vectors(logical, wire, crc):
    data = bytes.fromhex(logical)
    assert escape(data) == bytes.fromhex(wire)
    assert crc_of(data) == crc


def test_capture_gap_and_ansi():
    stream=io.StringIO(); writer=CaptureWriter(stream)
    for seq in (1,2,4): writer.log('prefix BN '+json.dumps({'v':1,'kind':'uart','boot':1,'seq':seq})+'\x1b[0m')
    records=[json.loads(s) for s in stream.getvalue().splitlines()]
    assert [r['kind'] for r in records]==['uart','uart','gap','uart']
    assert all('utc' in r for r in records)
    assert parse_log('ordinary ESPHome log') is None
    with pytest.raises(ValueError): parse_log('BN {"v":99,"kind":"uart"}')


def test_replay_fragmentation_crc_and_gap():
    logical=bytes.fromhex('77fe200e0861261c029001ee02')
    wire=escape(logical+bytes([crc_of(logical)]))
    r=Replay(); record=lambda h:{'kind':'uart','status':'rx','hex':h}
    assert not r.feed(record('ff'))  # not yet synchronized
    assert not r.feed(record('aa'+wire[:4].hex()))
    result=r.feed(record(wire[4:].hex()+'aa'))
    assert result[0].status=='ok' and result[0].data.hex()=='61261c029001ee02'
    broken=wire[:-1]+bytes([wire[-1]^1])
    assert r.feed(record(broken.hex()+'aa'))[0].status=='crc_error'
    r.feed(record(wire[:5].hex()));r.feed({'kind':'gap'})
    assert not r.feed(record(wire[5:].hex()+'aa'))


def test_nimbus_reference_capture():
    lines=Path('tests/fixtures/nimbus-wire.txt').read_text().splitlines()
    for line in lines:
        if line.startswith('#'):continue
        tg=parse_telegram(line)
        assert tg.status=='ok'
    assert len(lines)>10


def test_reboot_resets_replay_and_eof_reports_fragment():
    r=Replay()
    r.feed({'kind':'uart','status':'rx','boot':1,'hex':'aa77fe200e'})
    # New boot reports the preceding partial frame and resets synchronization.
    assert r.feed({'kind':'uart','status':'rx','boot':2,'hex':'010203aa'})[0].status == 'fragment'
    r.feed({'kind':'uart','status':'rx','boot':2,'hex':'77fe200e'})
    assert r.finish()[0].status=='fragment'
    assert r.finish()==[]


def test_boundaries_report_pending_bytes_as_fragments():
    for kind in ('gap', 'disconnect', 'connect', 'boot'):
        replay = Replay()
        replay.feed({'kind':'uart', 'status':'rx', 'hex':'aa77fe2010'})
        fragments = replay.feed({'kind':kind})
        assert len(fragments) == 1 and fragments[0].status == 'fragment'
        assert fragments[0].raw == '77fe2010'
        assert not replay.buffer and not replay.synchronized

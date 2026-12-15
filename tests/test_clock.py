from bridgenet_cli.aquanext import decode_clock_payload


def test_reference_clock_with_preserved_extra():
    value = decode_clock_payload(bytes([34, 12, 15, 12, 2, 26, 0x11]))
    assert value['local_time'] == '2026-12-15T12:34'
    assert value['weekday_matches'] and value['extra'] == '11'


def test_invalid_clock_is_raw_evidence():
    raw = bytes([0, 0, 31, 2, 1, 26])
    result = decode_clock_payload(raw)
    assert result['status'] == 'invalid' and result['raw'] == raw.hex()
    assert decode_clock_payload(b'\x00')['status'] == 'invalid'


def test_wrong_weekday_does_not_hide_calendar():
    result = decode_clock_payload(bytes([0, 11, 15, 12, 1, 26]))
    assert result['status'] == 'ok' and not result['weekday_matches']

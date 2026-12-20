"""Small validation profile from reference/ebusd/config/aquanext.csv; no entities.

Keys include responder and command. Master/slave aliases are not assumed.
"""
TEMPERATURES = {0x6713, 0x6313, 0x6413, 0x6513, 0x6613, 0x6c13, 0x7bfa,
                0x7cfa, 0x6b2d, 0x662d, 0x692d, 0x672d, 0x6a2d}


def interpret(device, command, reg, raw):
    temperature = (device == 0x7c and command == 0x2000 and reg in TEMPERATURES)
    temperature |= (device == 0x77 and command in (0x200e, 0x2020) and reg in (0x6126, 0x6226, 0x7d26))
    temperature |= (device == 0x77 and command == 0x2010 and reg == 0x6147)
    if temperature and len(raw) in (2, 6):
        values = [int.from_bytes(raw[i:i+2], 'little', signed=True)/10 for i in range(0, len(raw), 2)]
        return {'value': values[0], 'unit': '°C', 'limits': values[1:], 'evidence': 'Aquanext CSV'}
    return None


def decode_clock_payload(raw):
    """Decode passive 2070 fields, including Aquanext Sunday 0 and HDA Sunday 7.

    This is device-local wall time, with no inferred timezone or host offset.
    Invalid device dates remain visible as raw evidence.
    """
    from datetime import datetime
    result = {'raw': raw.hex(), 'status': 'invalid', 'local_time': None}
    if len(raw) < 6:
        return result
    minute, hour, day, month, weekday, year = raw[:6]
    result.update(weekday=weekday, extra=raw[6:].hex())
    try:
        if not 0 <= weekday <= 7 or year > 99:
            return result
        value = datetime(2000 + year, month, day, hour, minute)
    except ValueError:
        return result
    result.update(status='ok', local_time=value.isoformat(timespec='minutes'),
                  weekday_matches=value.isoweekday() % 7 == weekday % 7)
    return result

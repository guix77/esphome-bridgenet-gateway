# SPDX-License-Identifier: GPL-3.0-only
# Layouts adapted from koszoaron/ebusd-ariston-nimbus payload.py,
# commit 52e54c7a52411048d5a8c6ab6e3935a4fa179159.
"""Structural decoder. No Nimbus topology, units, signedness or device catalogue."""


def width_of(reg):
    b = reg >> 8
    if b <= 0x1f or 0xc0 <= b <= 0xdf:
        return 1
    if 0x40 <= b <= 0x7f:
        return 2
    return 0


def decode(command, data, reply=None):
    out = {'status': 'ok', 'consumed': 0, 'registers': []}
    def fail(status):
        out['status'] = status
        return out
    def entry(reg, offset, width, **extra):
        return dict(id=reg, offset=offset, width=width, flag=None, limits=False,
                    available=True, request=False, **extra)
    if len(data) > 32 or (reply is not None and len(reply) > 32):
        return fail('oversize')
    if command in (0x2000, 0x2001):
        if not data or len(data) % 2 or (command == 0x2001 and len(data) != 2):
            return fail('invalid_request')
        ids = [int.from_bytes(data[i:i+2], 'big') for i in range(0, len(data), 2)]
        if reply is None:
            for reg in ids:
                r = entry(reg, 0, 0); r['request'] = True
                out['registers'].append(r)
            out['consumed'] = len(data)
            return out
        pos = 0
        if command == 0x2000:
            if not reply: return fail('missing_mask')
            if len(ids) > 8: return fail('unsupported_mask_size')
            if reply[0] not in (0, (1 << len(ids))-1): return fail('unsupported_mask')
            pos = 1
            if reply[0] == 0 and len(reply) != 1: return fail('trailing_bytes')
        for reg in ids:
            r = entry(reg, pos, width_of(reg))
            r['limits'] = command == 0x2001
            r['available'] = command != 0x2000 or reply[0] != 0
            if r['available']:
                out['consumed'] = pos
                if not r['width']: return fail('unknown_width')
                size = r['width'] * (3 if r['limits'] else 1)
                if pos + size > len(reply): return fail('truncated_value')
                pos += size
            out['registers'].append(r)
        out['consumed'] = pos
        return out if pos == len(reply) else fail('trailing_bytes')
    if command not in (0x2010, 0x200f, 0x2020, 0x200e):
        return fail('unsupported_command')
    pos = 0
    while pos < len(data):
        out['consumed'] = pos
        if pos + 2 > len(data): return fail('truncated_id')
        reg = int.from_bytes(data[pos:pos+2], 'big'); pos += 2
        r = entry(reg, pos, width_of(reg)); r['limits'] = command == 0x200e
        if not r['width']: return fail('unknown_width')
        size = r['width'] * (3 if r['limits'] else 1)
        if pos + size > len(data): return fail('truncated_value')
        pos += size
        if command in (0x2010, 0x200f):
            if pos == len(data): return fail('missing_flag')
            r['flag'] = data[pos]; pos += 1
        out['registers'].append(r); out['consumed'] = pos
        if command == 0x200e and pos != len(data): return fail('trailing_bytes')
    return out if out['registers'] else fail('empty_payload')


def decode_telegram(tg):
    if tg.status != 'ok':
        return {'status': 'invalid_telegram', 'registers': []}
    result = decode((tg.pb << 8) | tg.sb, tg.data, tg.reply)
    body = tg.reply if tg.reply is not None and tg.pbsb in ('2000', '2001') else tg.data
    owner = tg.dst if tg.reply is not None else tg.src
    for r in result['registers']:
        r['device'] = None if r['request'] else owner
        r['source'] = tg.src; r['destination'] = tg.dst
        size = r['width'] * (3 if r['limits'] else 1)
        r['raw'] = body[r['offset']:r['offset']+size].hex() if r['available'] and not r['request'] else ''
    result['raw'] = body.hex()
    result['remainder'] = body[result['consumed']:].hex()
    return result

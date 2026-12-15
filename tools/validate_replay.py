#!/usr/bin/env python3
"""Compare production C++ and Python decoding on JSONL or ebusd raw-log captures.

Print aggregate counts and hashes only. Never publish private input captures.
Run from repository root: uv run --locked python tools/validate_replay.py PATH...
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re
import subprocess
import tempfile

from bridgenet_cli.capture import Replay
from bridgenet_cli.payload import decode
from bridgenet_cli.telegram import parse_telegram


def telegrams(path):
    if path.suffix == '.jsonl':
        replay = Replay()
        for line in path.read_text().splitlines():
            yield from replay.feed(json.loads(line))
        yield from replay.finish()
    else:
        for line in path.read_text().splitlines():
            match = re.search(r'(\.\.\.)?((?:[<>][0-9a-fA-F]+)+)(\.\.\.)?\s*$', line)
            if match:
                yield parse_telegram(re.sub('[<>]', '', match[2]),
                                     head_fragment=bool(match[1]), tail_fragment=bool(match[3]))
            elif line.strip() and not line.startswith('#'):
                yield parse_telegram(line.strip())  # plain wire fixture


def check_embedded(path):
    matches = 0
    if path.suffix != '.jsonl': return matches
    for line in path.read_text().splitlines():
        event = json.loads(line)
        if event.get('decoded') is None: continue
        is_reply = event['kind'] in ('response', 'result')
        data = bytes.fromhex(event['query'] if is_reply else event['hex'])
        reply = bytes.fromhex(event['hex']) if is_reply else None
        result = decode((event['pb'] << 8) | event['sb'], data, reply)
        expected = dict(status=result['status'], consumed=result['consumed'], entries=[
            [r['id'], r['offset'], r['width'], r['flag'] if r['flag'] is not None else -1,
             int(r['limits']), int(r['available']), int(r['request'])] for r in result['registers']])
        if event['decoded'] != expected:
            raise RuntimeError('Embedded/Python mismatch; inspect capture privately')
        matches += 1
    return matches


def validate(paths):
    vectors = []; report = {}
    for path in paths:
        states = Counter(); payloads = Counter(); commands = Counter()
        for tg in telegrams(path):
            states[tg.status] += 1
            if tg.status != 'ok': continue
            cmd = int(tg.pbsb, 16); commands[tg.pbsb] += 1
            vectors.append((cmd, tg.data, tg.reply))
            payloads[decode(cmd, tg.data, tg.reply)['status']] += 1
        report[str(path)] = dict(sha256=hashlib.sha256(path.read_bytes()).hexdigest(),
                                 statuses=dict(states), commands=dict(commands), payloads=dict(payloads),
                                 embedded_matches=check_embedded(path))
    with tempfile.TemporaryDirectory() as directory:
        runner = str(Path(directory)/'decoder')
        subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-Icomponents/bridgenet',
                        'tests/decoder_runner.cpp', '-o', runner], check=True)
        wire = ''.join(f'{c} {d.hex() or "-"} {"-" if r is None else r.hex() or "empty"}\n' for c,d,r in vectors)
        result = subprocess.run([runner], input=wire, text=True, capture_output=True, check=True)
        actual = [json.loads(line) for line in result.stdout.splitlines()]
        if actual != [decode(*v) for v in vectors]:
            raise RuntimeError('C++/Python decoding mismatch; inspect inputs privately')
    return dict(captures=report, differential_vectors=len(vectors), match=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('paths', nargs='+', type=Path)
    print(json.dumps(validate(parser.parse_args().paths), indent=2))

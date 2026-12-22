"""Run existing component tests with the pinned ESPHome calendar implementation.

Adapted from Aldes test_native_time.py; see THIRD_PARTY_NOTICES.md.
Invoked by tools/dev.py test-timezone after a firmware build.
"""
from pathlib import Path
import os
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def main():
    source = Path(os.environ.get('ESPHOME_SOURCE_DIR', ROOT/'.esphome/build/bridgenet-gateway/src'))
    out = ROOT/'.esphome/native-time'
    for name in ('core/time.cpp', 'core/time.h', 'components/time/posix_tz.cpp',
                 'components/time/posix_tz.h'):
        target = out/'esphome'/name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source/'esphome'/name, target)
    (out/'esphome/core/helpers.h').write_text('#pragma once\n')
    (out/'esphome/core/defines.h').write_text('#define USE_TIME_TIMEZONE\n')
    common = [os.environ.get('CXX', 'c++'), '-std=c++20', '-Wall', '-Wextra', '-Werror',
              '-DUSE_SENSOR', '-DUSE_TIME_TIMEZONE=', '-DBRIDGENET_REAL_TIMEZONE',
              '-Itests/stubs', f'-I{out}', '-Icomponents/bridgenet']
    sources = ['components/bridgenet/bridgenet.cpp', 'components/bridgenet/publication.cpp',
               'components/bridgenet_aquanext/bridgenet_aquanext.cpp',
               'components/bridgenet_aquanext/publication.cpp',
               str(out/'esphome/core/time.cpp'), str(out/'esphome/components/time/posix_tz.cpp')]
    for suite in ('publication', 'controls', 'controls-fixed'):
        binary = out/suite
        controls = suite.startswith('controls')
        flags = ['-DUSE_TIME', '-DUSE_DATETIME_DATETIME'] if controls else []
        if suite == 'controls':
            flags.append('-DUSE_HOMEASSISTANT_TIMEZONE')
        extra = ['components/bridgenet_aquanext/holiday_end.cpp'] if controls else []
        test = 'controls' if controls else suite
        subprocess.run([*common, *flags, f'tests/test_{test}.cpp', *sources, *extra,
                        '-o', str(binary)], cwd=ROOT, check=True)
        subprocess.run([str(binary)], check=True)
    # The readiness marker relies on native HA replacing the full rule, even UTC.
    connection = (source/'esphome/components/api/api_connection.cpp').read_text()
    assert 'if (value.has_parsed_timezone)' in connection
    assert 'tz.dst_start.day = static_cast<uint16_t>(pt.dst_start.day)' in connection
    assert 'time::set_global_tz(tz)' in connection
    assert '#if defined(USE_HOMEASSISTANT_TIMEZONE) && defined(USE_TIME_TIMEZONE)' in connection
    print('PASS: native ESPHome UTC, winter/summer, DST gap/fold, fixed/dynamic timezone, queued clock correction and readiness')


if __name__ == '__main__':
    main()

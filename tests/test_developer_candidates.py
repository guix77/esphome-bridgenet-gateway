"""Exercise the shipped YAML decoders against the real generic register cache."""
from pathlib import Path
import subprocess

import yaml


def test_candidate_decoders(tmp_path):
    root = yaml.compose(Path('packages/aquanext/developer.yaml').read_text())
    fields = {k.value: v for k, v in root.value}
    source = '''#include "acquisition.h"
#include <cassert>
#include <cmath>
#include <climits>
#include <optional>
using namespace esphome::bridgenet;
uint32_t now=100;
uint32_t millis() {return now;}
struct Gateway {RegisterCache storage; RegisterCache &cache() {return storage;}} research;
int main() {
'''
    for node in fields['sensor'].value:
        sensor = {k.value: v.value for k, v in node.value}
        key = sensor['id'].removeprefix('unknown_')
        regs = [int(reg, 16) for reg in key.split('_')]
        temperature = sensor.get('device_class') == 'temperature'
        source += '{\nauto read = [&]() -> std::optional<float> {\n' + sensor['lambda'].replace('id(research)', 'research') + '\n};\n'
        source += 'unsigned publications=0; float published=123;\n'
        source += 'auto update=[&]() {auto v=read();if(v){published=*v;publications++;}};\n'
        source += 'update();assert(publications==0 && published==123);\n'
        source += 'assert(!read().has_value());\n'
        for index, reg in enumerate(regs):
            width = 1 if key == 'd140' else 2
            source += f'''auto *s{index}=research.cache().get(0x7c,{reg},true);
s{index}->seen=s{index}->available=true;s{index}->width={width};
s{index}->received=now;s{index}->observation=42;
s{index}->raw[0]=0xff;s{index}->raw[1]=0xff;
'''
        expected = '-0.1f' if temperature else ('4294967295.0f' if len(regs) == 2 else ('255' if key == 'd140' else '65535'))
        source += f'assert(read()=={expected});\n'
        source += 's0->available=false;assert(!read().has_value());s0->available=true;\n'
        source += 's0->width=0;assert(!read().has_value());s0->width=' + str(width) + ';\n'
        if temperature:
            source += 's0->raw[0]=0;s0->raw[1]=0x80;assert(!read().has_value());\n'
        if len(regs) == 2:
            source += '''s1->observation=43;assert(!read().has_value());s1->observation=42;
s0->raw[0]=s0->raw[1]=0;s1->raw[0]=1;s1->raw[1]=0;assert(read()==65536);
s1->available=false;assert(!read().has_value());s1->available=true;
'''
        for index in range(len(regs)):
            source += f's{index}->raw[0]=s{index}->raw[1]=0;\n'
        source += 'assert(read()==0);update();assert(publications==1 && published==0);\n'
        source += 'now+=7200001;assert(!read().has_value());update();assert(publications==1 && published==0);\n}\n'
    source += '}\n'
    cpp = tmp_path / 'decoders.cpp'
    cpp.write_text(source)
    binary = tmp_path / 'decoders'
    subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', '-Werror',
                    '-Icomponents/bridgenet', str(cpp), '-o', str(binary)], check=True)
    subprocess.run([str(binary)], check=True)

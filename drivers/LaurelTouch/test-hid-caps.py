#!/usr/bin/env python3
"""Decode the actual expanded HID finger descriptor's contact-count feature.

The report handler defaults to PTP_MAX_CONTACT_POINTS when MaxFingers is zero.
A descriptor declaring a smaller logical maximum cannot represent that value.
This checks descriptor bytes, not KMDF execution or physical touch behavior.
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent
header = (root / 'Include/hid.h').read_text()
macros = header[header.index('// HID collections'):]
# The Windows source includes this with different filename case. Include the
# actual header below and omit only that duplicate include on Linux.
macros = macros.replace('#include "HidCommon.h"', '')
common = root / 'Include/hidCommon.h'
program = ('#include <stdio.h>\n#include "' + str(common) + '"\n' + macros +
           '\nstatic const unsigned char report[] = { FOCALTECH_FT5X_DIGITIZER_FINGER };\n' +
           'int main(void) { putchar(PTP_MAX_CONTACT_POINTS); '
           'return fwrite(report, 1, sizeof(report), stdout) != sizeof(report); }\n')
with tempfile.TemporaryDirectory() as directory:
    source = Path(directory) / 'descriptor.c'
    binary = Path(directory) / 'descriptor'
    source.write_text(program)
    subprocess.run(['gcc-15', '-std=c11', '-Wall', '-Wextra', '-Werror',
                    str(source), '-o', str(binary)], check=True)
    output = subprocess.check_output([str(binary)])

expected, descriptor = output[0], output[1:]
page = logical_max = report_id = 0
usage = None
feature_max = None
i = 0
while i < len(descriptor):
    prefix = descriptor[i]
    i += 1
    if prefix == 0xfe:
        raise AssertionError('Unexpected long item in the finger descriptor')
    size = (0, 1, 2, 4)[prefix & 3]
    assert i + size <= len(descriptor), 'Truncated HID item'
    value = int.from_bytes(descriptor[i:i+size], 'little')
    i += size
    kind, tag = (prefix >> 2) & 3, prefix >> 4
    if kind == 1:
        if tag == 0: page = value
        elif tag == 2: logical_max = value
        elif tag == 8: report_id = value
    elif kind == 2 and tag == 0:
        usage = value
    elif kind == 0:
        if tag == 11 and page == 0x0d and usage == 0x55 and report_id == 8:
            feature_max = logical_max
        usage = None

assert feature_max is not None, 'Missing maximum-contact feature'
assert feature_max >= expected, (
    f'HID logical maximum {feature_max} cannot represent the reported {expected} contacts')
print(f'HID CAPS PASS: maximum-contact feature logical_max={feature_max}, report value={expected}')

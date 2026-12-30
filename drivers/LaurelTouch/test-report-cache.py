#!/usr/bin/env python3
"""Exercise the production contact cache, including its highest declared slot.

This compiles the unchanged C function and its real structure declarations,
with fixed-width Windows scalar types and a deterministic time-service stub.
It is a logic/UB check, not a WDK build, HID-stack test or hardware emulator.
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parent
header = (root / 'include/report.h').read_text()
types = header[header.index('#define MAX_TOUCHES'):header.index('typedef struct _BUTTON_CACHE')]
source = (root / 'src/report.c').read_text()
function = source[source.index('VOID\nReportUpdateLocalObjectCache('):
                  source.index('NTSTATUS\nReportObjectsInternal(')]
prelude = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define VOID void
#define IN
#define NT_ASSERT assert
typedef uint8_t UCHAR;
typedef uint32_t UINT32;
typedef uint64_t ULONG64;
_Static_assert(sizeof(int) == 4, "Windows int width");
static ULONG64 KeQueryInterruptTimePrecise(ULONG64 *stamp) {
    *stamp = 10000; return 10000;
}
'''
cases = r'''
int main(void) {
    DETECTED_OBJECTS data = {0};
    OBJECT_CACHE cache = {0};
    const unsigned last = MAX_TOUCHES - 1;
    const uint32_t high = UINT32_C(1) << last;
    ReportUpdateLocalObjectCache(&data, &cache);
    assert(cache.DownCount == 0 && cache.SlotValid == 0);
    data.States[0] = data.States[last] = OBJECT_STATE_FINGER_PRESENT_WITH_ACCURATE_POS;
    data.Positions[last].X = 720; data.Positions[last].Y = 1560;
    ReportUpdateLocalObjectCache(&data, &cache);
    assert(cache.DownCount == 2 && cache.SlotValid == (high | 1u));
    assert(cache.Slot[last].x == 720 && cache.Slot[last].y == 1560);
    memset(&data, 0, sizeof(data));
    ReportUpdateLocalObjectCache(&data, &cache);
    assert(cache.DownCount == 2 && cache.SlotDirty == (high | 1u));
    assert(cache.SlotValid == 0 && cache.Slot[last].status == OBJECT_STATE_NOT_PRESENT);
    ReportUpdateLocalObjectCache(&data, &cache);
    assert(cache.DownCount == 0 && cache.SlotDirty == 0);
    for (unsigned i = 0; i < 10; ++i) data.States[i] = OBJECT_STATE_FINGER_PRESENT_WITH_ACCURATE_POS;
    ReportUpdateLocalObjectCache(&data, &cache);
    assert(cache.DownCount == 10 && cache.SlotValid == 0x3ffu);
    memset(&data, 0, sizeof(data));
    ReportUpdateLocalObjectCache(&data, &cache);
    data.States[4] = OBJECT_STATE_FINGER_PRESENT_WITH_ACCURATE_POS;
    ReportUpdateLocalObjectCache(&data, &cache);
    assert(cache.DownCount == 1 && cache.DownOrder[0] == 4 && cache.SlotValid == 16u);
    assert(cache.ScanTime == 10);
    puts("CONTACT CACHE PASS: idle, highest slot, release, cleanup, ten contacts, slot reuse");
    return 0;
}
'''

with tempfile.TemporaryDirectory() as directory:
    path = Path(directory)
    (path / 'cache.c').write_text(prelude + types + function + cases)
    for compiler, flags, runner in [
        ('gcc-15', ['-fsanitize=address,undefined', '-fno-sanitize-recover=undefined'], []),
        ('clang', ['-fsanitize=address,undefined', '-fno-sanitize-recover=undefined'], []),
        ('aarch64-linux-gnu-gcc', ['-static'], ['qemu-aarch64']),
    ]:
        output = path / compiler
        subprocess.run([compiler, '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2',
                        *flags, str(path / 'cache.c'), '-o', str(output)], check=True)
        print(compiler, flush=True)
        subprocess.run([*runner, str(output)], check=True, timeout=30)

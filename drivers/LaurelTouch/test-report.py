#!/usr/bin/env python3
"""Compile the production packet decoder under sanitizers and ARM64 QEMU."""
from pathlib import Path
import subprocess
import tempfile

root=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as temporary:
    for compiler,flags,runner in [
        ('gcc-15',['-fsanitize=address,undefined','-fno-omit-frame-pointer'],[]),
        ('clang',['-fsanitize=address,undefined','-fno-omit-frame-pointer'],[]),
        ('aarch64-linux-gnu-gcc',['-static'],['qemu-aarch64'])]:
        binary=Path(temporary)/compiler
        subprocess.run([compiler,'-std=c11','-Wall','-Wextra','-Werror','-O2',
                        '-I'+str(root/'include'),*flags,str(root/'src/laurel_report.c'),
                        str(root/'tests/report_test.c'),'-o',str(binary)],check=True)
        print(compiler,flush=True)
        subprocess.run([*runner,str(binary)],check=True,timeout=60)

#!/usr/bin/env python3
"""Apply proposed patches only in a temporary tree; compile and decode real AML.

Checks the isolation and encoding of two proposed IRQ experiments. Neither this
test nor ACPICA validates electrical interrupt mode, Windows binding or DMA.
The working firmware source and existing build artifacts are never modified.
"""
from pathlib import Path
import struct
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
relative = Path('Silicon/Qualcomm/sm6125/AcpiTables/Dsdt.asl')
source = (root / 'edk2-msm' / relative).read_bytes()
ufs_level = b'Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 388 }' in source
variants = [('baseline', 1 if ufs_level else 3, 11, None, False),
            ('ufs-edge-control' if ufs_level else 'ufs-level-irq',
             3 if ufs_level else 1, 11, 'ufs-level-irq.patch', ufs_level),
            ('usb-level-irq', 1 if ufs_level else 3, 9, 'usb-level-irq.patch', False)]

with tempfile.TemporaryDirectory(prefix='laurel-irq-audit-') as directory:
    for name, ufs_flags, usb_flags, patch_name, reverse in variants:
        folder = Path(directory) / name
        path = folder / relative
        path.parent.mkdir(parents=True)
        path.write_bytes(source)
        if patch_name:
            patch = root / 'research/patches' / patch_name
            direction = ['--reverse'] if reverse else []
            subprocess.run(['git', 'apply', '--check', *direction, str(patch)],
                           cwd=root / 'edk2-msm', check=True)
            subprocess.run(['git', 'apply', *direction, str(patch)], cwd=folder, check=True)
        preprocessed = folder / 'dsdt.asl'
        subprocess.run(['gcc-15', '-E', '-P', '-x', 'c',
                        '-DLAUREL_NATIVE_UFS_ENABLE=1', '-DLAUREL_USB_ENABLE=1',
                        str(path), '-o', str(preprocessed)], check=True)
        compiled = subprocess.run(['iasl', '-p', str(folder / 'dsdt'),
                                   str(preprocessed)], capture_output=True,
                                  text=True, check=True)
        print(compiled.stdout.strip())
        aml = (folder / 'dsdt.aml').read_bytes()
        assert sum(aml) % 256 == 0, 'Bad ACPI checksum'
        for irq, flags in [(388, ufs_flags), (287, usb_flags)]:
            descriptor = b'\x89\x06\x00' + bytes([flags, 1]) + struct.pack('<I', irq)
            assert aml.count(descriptor) == 1, (name, irq, flags)
        for base, length in [(0x04804000, 0x3000), (0x04e00000, 0x8000)]:
            descriptor = b'\x86\x09\x00\x01' + struct.pack('<II', base, length)
            assert aml.count(descriptor) == 1, (name, base, length)
        assert b'PRP0001' in aml and b'PNP0D10' in aml
        print(f'{name}: PASS UFS IRQ388 flags={ufs_flags:#04x}, '
              f'USB IRQ287 flags={usb_flags:#04x}; MMIO/identities unchanged')

assert (root / 'edk2-msm' / relative).read_bytes() == source
print('Firmware source unchanged; proposed patches were not installed.')

#!/usr/bin/env bash
set -euo pipefail
DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)

# 1. Host unit test with GCC ASan + UBSan
gcc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined \
  "$DIR/test_touch_driver.c" -o /tmp/test_laurel_win_touch
/tmp/test_laurel_win_touch

# 2. Cross-compile native ARM64 Windows kernel HID minidriver (LaurelTouch.sys)
clang-21 --target=aarch64-pc-windows-msvc \
  -std=c11 -O2 -ffreestanding -fno-builtin -fno-stack-protector \
  -mno-stack-arg-probe -mno-outline-atomics -funwind-tables \
  -Wall -Wextra -Werror \
  -c "$DIR/LaurelTouch.c" -o "$DIR/LaurelTouch.obj"

lld-link-21 /MACHINE:ARM64 /SUBSYSTEM:NATIVE,10.00 /OSVERSION:10.0 /DRIVER \
  /BASE:0x1C0000000 /DYNAMICBASE /HIGHENTROPYVA /NXCOMPAT /TSAWARE:NO \
  /RELEASE /ENTRY:DriverEntry /INCLUDE:g_RelocAnchor /NODEFAULTLIB /OPT:REF /OPT:ICF /FIXED:NO \
  /OUT:"$DIR/LaurelTouch.sys" \
  "$DIR/LaurelTouch.obj" "$DIR/ntoskrnl.lib" "$DIR/hidclass.lib"

# Verify non-zero PE OptionalHeader.CheckSum and non-empty Base Relocation Table (.reloc)
python3 - "$DIR/LaurelTouch.sys" <<'PY'
import struct, sys
d = open(sys.argv[1], 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
csum = struct.unpack_from('<I', d, pe + 24 + 64)[0]
dllc = struct.unpack_from('<H', d, pe + 24 + 70)[0]
reloc_rva, reloc_sz = struct.unpack_from('<II', d, pe + 24 + 112 + 5 * 8)
assert csum != 0, "PE CheckSum is 0!"
assert (dllc & 0x8000) == 0, f"Unexpected TERMINAL_SERVER_AWARE in DllCharacteristics: {dllc:#x}"
assert reloc_rva != 0 and reloc_sz > 0, f"Missing .reloc table: rva={reloc_rva:#x} sz={reloc_sz}"
print(f"PE verified: CheckSum={csum:#010x} DllChars={dllc:#06x} BaseReloc=({reloc_rva:#x}, {reloc_sz}B)")
PY

ls -lh "$DIR/LaurelTouch.sys"
echo "BUILD_LAUREL_TOUCH_SYS_OK"

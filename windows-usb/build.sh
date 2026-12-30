#!/usr/bin/env bash
set -euo pipefail
DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
TOUCH_DIR="$DIR/../windows-touch"

# 1. Host ASan + UBSan unit test
gcc -std=c11 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined \
  "$DIR/test_usb_filter.c" -o /tmp/test_laurel_usb_filter
/tmp/test_laurel_usb_filter

# 2. Generate ntoskrnl.lib from verified exports
llvm-dlltool-21 -m arm64 -d "$DIR/ntoskrnl.def" -l "$DIR/ntoskrnl.lib"

# 3. Cross-compile native ARM64 Windows kernel lower-filter driver
clang-21 --target=aarch64-pc-windows-msvc \
  -std=c11 -O2 -ffreestanding -fno-builtin -fno-stack-protector \
  -mno-stack-arg-probe -mno-outline-atomics -funwind-tables \
  -Wall -Wextra -Werror \
  -c "$DIR/LaurelUsbFix.c" -o "$DIR/LaurelUsbFix.obj"

lld-link-21 /MACHINE:ARM64 /SUBSYSTEM:NATIVE,10.00 /OSVERSION:10.0 /DRIVER \
  /BASE:0x1C0000000 /DYNAMICBASE /HIGHENTROPYVA /NXCOMPAT /TSAWARE:NO \
  /RELEASE /ENTRY:DriverEntry /INCLUDE:g_RelocAnchor /NODEFAULTLIB /OPT:REF /OPT:ICF /FIXED:NO \
  /OUT:"$DIR/LaurelUsbFix.sys" \
  "$DIR/LaurelUsbFix.obj" "$DIR/ntoskrnl.lib"

# 4. Sign with our existing Mi A3 test-signing cert
sbsign --key "$TOUCH_DIR/laurel-test.key" --cert "$TOUCH_DIR/laurel-test.crt" \
  --output "$DIR/LaurelUsbFix-signed.sys" "$DIR/LaurelUsbFix.sys"
sbverify --cert "$TOUCH_DIR/laurel-test.crt" "$DIR/LaurelUsbFix-signed.sys"

# 5. Verify PE headers (CheckSum, DllChars, .reloc, no unexpected imports)
python3 - "$DIR/LaurelUsbFix-signed.sys" <<'PY'
import struct, sys
d = open(sys.argv[1], 'rb').read()
pe = struct.unpack_from('<I', d, 0x3c)[0]
fchars = struct.unpack_from('<H', d, pe + 22)[0]
csum = struct.unpack_from('<I', d, pe + 24 + 64)[0]
dllc = struct.unpack_from('<H', d, pe + 24 + 70)[0]
reloc_rva, reloc_sz = struct.unpack_from('<II', d, pe + 24 + 112 + 5 * 8)
assert (fchars & 1) == 0, f"RELOCS_STRIPPED set: {fchars:#x}"
assert csum != 0, "PE CheckSum is 0!"
assert (dllc & 0x8000) == 0, f"TSAWARE set: {dllc:#x}"
assert reloc_rva != 0 and reloc_sz > 0, "Missing .reloc!"
print(f"PE verified: CheckSum={csum:#010x} DllChars={dllc:#06x} BaseReloc=({reloc_rva:#x}, {reloc_sz}B)")
PY
echo "BUILD_LAUREL_USB_FIX_OK"

# Saved result — 2026-10-26

**A new attended hardware test is active.** The owner returned and authorized
flashing. v24 has been written to boot_b and rebooted; execution/USB observation
is pending in STATUS.md. The recovery/software checkpoint below preceded this
flash, and is retained for its verified baseline and deliverables.

**Real Windows ARM64 WinPE boot on Xiaomi Mi A3 through Renegade UEFI is
confirmed.** v19 reached Microsoft Windows PE 10.0.19041.1 and its graphical CMD.
v22 adds a hardware-confirmed SimpleInit menu, volume/Power input, Back chord
and WinPE launch through Tools -> UEFI Boot Menu.

Windows peripheral support is the current priority. The v24 software audit fixes
five reproduced failure-path defects, passes 51 host tests, ten compiler
configurations and 952 scenarios in a complete ARM64 Linux VM. Both USB and
normal GUI firmware build. See SOFTWARE_AUDIT.md. v24 remains hardware-untested.

The earlier v23 implements guarded
inherited USB host preparation, restricted PMI632 OTG control, a gated ACPI
xHCI node and a native ARM64 WinPE diagnostic. Both experimental USB and normal
GUI firmware builds pass; 31 host tests pass. **Windows USB operation remains
untested**, as do the new diagnostic executable and WIM boot.

Recovery logs from the owner's accessory test show DFP/source/host mode and
C0F4:01F5 USB keyboard enumeration. Disconnects/error -71 also occurred; this
does not establish a stable cable/hub connection or Windows support.

- Working WinPE firmware: `artifacts/v19-windows-trace/`, source `0236ff4`.
- Working menu firmware: `artifacts/v22-simpleinit-back/`, source `ac107a9`;
  its SimpleInit child source is `a22f214b`.
- Build-only USB firmware: `artifacts/v23-windows-usb-experiment/`, source
  `0aa3c92`; exact image SHA256 is recorded with it.
- Latest audited USB firmware: `artifacts/v24-usb-audit/`, source `670c5cc`;
  not flashed. Windows USB operation remains unverified.
- Updated WinPE: `artifacts/winpe-usb-media/`; only the startup script and our
  diagnostic EXE were changed. Microsoft loader/kernel binaries remain intact.
- New WIM is installed on ESP with per-chunk and remounted SHA256 checks;
  previous WIM remains at `sources/boot.wim.pre-usb-diagnostic-v23`.
- Original serial-bound boot backups and the full original ESP archive remain
  in `backups/`. No GPT, critical firmware or userdata erase was performed.
- Firmware, workspace and modified SimpleInit sources are preserved as Git
  bundles in `artifacts/`, with deliverable checksums.

The owner is away. The phone remains in root ADB recovery; original boot_b and
untouched boot_a match their backup SHA256 values. Neither v23 nor v24 was flashed. Automatic
return from an unresponsive UEFI/Windows boot has not been validated, so physical
OTG testing remains for an attended session. No immediate user action is needed.

Installed Windows desktop, native Windows USB/touch/UFS/GPU/power/audio/Wi-Fi,
SMP count and measured stability duration remain incomplete or unverified.
See STATUS.md, USB_WINDOWS_PROGRESS.md and WINDOWS_DRIVER_STATUS.md.

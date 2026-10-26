# Saved result — 2026-10-26

**USB power confirmed in v28:** the hub indicator lights and host preparation succeeds. v30 fixes the native USB action to stay inside the live menu, passes57 tests and is flashed to boot_b; physical input observation pending. See STATUS.md.

Real Renegade UEFI on this Xiaomi Mi A3 has booted EFI Shell, Linux diagnostic
PID1 and Microsoft Windows PE ARM64 graphical CMD. The SimpleInit graphical menu,
physical volume/Power keys, both-volume Back and menu-to-WinPE launch are
owner-confirmed. Installed Windows desktop and native phone-driver support
remain incomplete.

## Current attended USB investigation

v24's native WinPE diagnostic is physically confirmed:8 processors,3042MiB RAM,
Wpeinit exit0, six zero USB/HID summaries. The owner used normal Windows through
Tools, bypassing USB preparation. v25's dedicated UEFI console found inherited
PMI632 sink-only mode. v26 changed it to DRP successfully, but a generic CC guard
stopped preparation. v27 corrects the guard to the actual PMI632 attachment
state register, verifies PMIC identity, retains power/ownership restrictions,
passes54 host tests and builds. It has been flashed to boot_b and rebooted;
current screen observation is pending. Native UEFI xHCI registration and menu
keyboard operation are not implemented yet. USB power is not working yet.

See STATUS.md, USB_WINDOWS_PROGRESS.md and USB_RELATED_PLATFORMS.md for exact
observations and source comparisons. The preceding v24 software audit remains
in SOFTWARE_AUDIT.md; its VM tests do not establish USB hardware compatibility.

## Full Windows preparation

Official Windows10Pro ARM64 22H2 build19045.3803 is exported to
`artifacts/windows-full/install.wim`. Catalog size/SHA1 and WIM resource integrity
pass; Microsoft signatures/timestamps and ARM64 headers of the boot manager,
loader and kernel pass. No activation changes or unrelated Qualcomm driver
packs were injected. The phone's existing win partition has not been formatted
or written. Native Windows UFS and usable input remain unresolved; no installed
Windows desktop is claimed. See FULL_WINDOWS_PREPARATION.md.

## Preserved milestones and recovery

- Working WinPE: `artifacts/v19-windows-trace/`, source `0236ff4`.
- Working graphical menu/Back: `artifacts/v22-simpleinit-back/`, source `ac107a9`,
  SimpleInit child `a22f214b`.
- Dedicated USB console observed: `artifacts/v25-usb-console/`, source `93db561`.
- DRP negotiation observed: `artifacts/v26-usb-drp/`, source `a53848e`.
- Current test: `artifacts/v27-usb-attach-state/`, source `b415f2f`.
- Diagnostic WinPE WIM boot is confirmed; the previous WIM is retained beside
  the active file on ESP. Both were verified after remount.
- Serial-bound original boot backups and the full original ESP archive remain
  in `backups/`. boot_a is untouched; boot_b currently holds test firmware.
- No GPT, critical firmware or userdata erase has occurred. Fastboot restoration
  of original boot_b is verified; automatic reset-to-Fastboot is not established.

Recovery previously enumerated the owner's C0F4:01F5 keyboard in DFP/source/host
mode, with disconnects/error-71 as well. This proves that the accessory and host
path can enumerate in recovery; it does not prove stable Windows/UEFI input.

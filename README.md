# Renegade Project UEFI — Xiaomi Mi A3 (laurel_sprout / SM6125)

**2026-10-27, full Windows installation:** the original win backup is complete
and verified. All 76 Fastboot chunks of the Windows 10 Pro ARM64 NTFS volume
have been transferred into the existing win partition. Complete device SHA256
matches the prepared image; matching EFI files/native BCD are installed and
remount-verified. Firmware v36 is flashed to boot_b and the phone rebooted for
its first installed-system attempt. The owner's photo confirms kernel execution
followed by INACCESSIBLE_BOOT_DEVICE (0x7B); the desktop has not started. A v37
WinPE storage diagnostic is now the temporary BCD default, preserving the full
Windows entry and prior WinPE WIM.
Original boot_a is untouched; both original boot images remain backed up.
See [STATUS.md](STATUS.md).

Matching Microsoft EFI boot files and a dual-entry BCD retaining WinPE are
installed on ESP. Firmware v36 combines opt-in native UFS ACPI with the
recovery-verified USB Edge interrupt; installed Windows reaches 0x7B. Its native
UFS binding/init is now being diagnosed from RAM-booted WinPE. v33 fixed the physical USB HC reset and v34
Windows PE starts USBXHCI, the root hub and the external hub. Keyboard input
still fails. See [FULL_WINDOWS_PREPARATION.md](FULL_WINDOWS_PREPARATION.md).

The SimpleInit graphical menu, physical volume/Power navigation, keyboard Back
chord and Windows PE launch through the menu are owner-confirmed. Current work
targets Windows USB/OTG input; see [USB_WINDOWS_PROGRESS.md](USB_WINDOWS_PROGRESS.md).
The additional [software audit](SOFTWARE_AUDIT.md) fixes five failure-path defects
in v24: 51 host tests, ten compiler configurations and 952 scenarios in an ARM64
Linux VM pass. v24 native WinPE diagnostics ran on the phone, reporting eight
processors and3042MiB RAM; the normal Windows route bypassed host preparation.
Before this attended flash, original boot_b and boot_a were independently
readback-verified in root ADB recovery. The current hardware test uses that
verified recovery baseline.

A real experimental port based on `edk2-porting/edk2-msm`. The physical Xiaomi Mi A3 has booted Renegade EFI Shell, Linux ARM64 into diagnostic PID 1, and **Windows PE ARM64 10.0.19041.1 into a graphical command prompt**. The v19 phone photograph confirms the tracked USERSPACE marker and X:\windows\system32 prompt. Full installed Windows desktop and native phone-driver support remain untested.

The root `artifacts/boot-laurel_sprout.img` is the earlier v08 Shell test image; use explicit versioned directories for later experiments. It is an Android-header-v2 image. `artifacts/SM6125_UEFI.fd` is the raw firmware, not a boot partition image. Each hardware-tested version is preserved separately under `artifacts/v*/` with SHA256 checksums. Older versions include actual failed experiments and must not be treated as known-good firmware.

- [Hardware evidence](HARDWARE_ANALYSIS.md)
- [Build and validation](BUILD.md)
- [Controlled hardware tests](FLASH.md)
- [Tested recovery path](RECOVERY.md)
- [Component state](STATUS.md)
- [Windows boot progress](WINDOWS_BOOT_PROGRESS.md)
- [Windows USB experiment](USB_WINDOWS_PROGRESS.md)
- [Windows driver status](WINDOWS_DRIVER_STATUS.md)
- [Full Windows media preparation](FULL_WINDOWS_PREPARATION.md)
- [Related USB implementations](USB_RELATED_PLATFORMS.md)
- [Additional software/VM audit](SOFTWARE_AUDIT.md)
- [Graphical menu](GUI_BOOT_PROGRESS.md)
- [Linux handoff diagnostics](LINUX_BOOT_PROGRESS.md)
- [Known issues](KNOWN_ISSUES.md)

```sh
./build.sh                    # DEBUG, regular platform; no flash
./build.sh --incremental
./build.sh --incremental --ufs-experiment  # separate, opt-in storage experiment
./build.sh --incremental --gui             # menu and physical keys
./build.sh --incremental --usb-experiment  # experimental USB diagnostic menu
./test.sh                     # host safety tests and structural image checks
./collect-logs.sh --serial DEVICE_SERIAL
```

Firmware source and all port changes are in `edk2-msm/`, branch `port/laurel-sprout-sm6125`. The workspace also holds private device backups, observed logs and reference sources. No changes to critical partitions, userdata or GPT are part of this workflow.

The tested v09 image uses the bootstrap RAM map. `artifacts/v10-upper-ram-UNTESTED/` retains its historical directory name, but the expanded RAM map has since booted Linux and WinPE. Linux loading succeeded after reading its EFI image in 64-KiB pieces into a below-4-GiB buffer and passing that buffer to LoadImage. Native Windows peripheral support and exhaustive reservation validation remain work in progress. Component status refers to evidence, not expectations from a related Qualcomm phone.

Working Windows source tag: `mi-a3-winpe-arm64-working-v19` (`0236ff4`);
working menu tag: `mi-a3-simpleinit-menu-working-v22` (`ac107a9`).
`mi-a3-windows-usb-experiment-v23` (`0aa3c92`) is build-only, not a working USB
milestone. The new USB-diagnostic WinPE WIM is installed on ESP with remounted
SHA256 verification; the previous working WIM is retained beside it. No native
Windows OTG, touch, GPU acceleration or installed desktop is claimed.

Latest software-audited USB tag: `mi-a3-windows-usb-audited-v24` (`670c5cc`),
image under `artifacts/v24-usb-audit/`. Latest built firmware v36 is `fbe59b8`;
diagnostics/deployment tools are `ecab718`. The tested v22/v19 snapshots remain intact.
Official full Windows 10 Pro ARM64 media has WIM integrity and Microsoft
boot-file signature checks; its complete installed-volume SHA256 matches and
ESP boot files passed remounted readback. The installed kernel reaches 0x7B;
native storage and a complete boot remain unproven.

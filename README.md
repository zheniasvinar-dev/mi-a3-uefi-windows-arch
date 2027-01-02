# Xiaomi Mi A3 (`laurel_sprout` / SM6125) — Renegade Project UEFI, Windows 10 ARM64 & Arch Linux ARM

An open-source UEFI port based on [`edk2-porting/edk2-msm`](https://github.com/edk2-porting/edk2-msm) for **Xiaomi Mi A3 (`laurel_sprout`, Qualcomm Snapdragon 665 / SM6125)** with:
- **Interactive SimpleInit UEFI Boot Menu** with physical buttons **and native FocalTech FT3518 touchscreen + scrolling** (`LaurelTouchDxe`),
- **Native Windows 10 Pro ARM64** booting all the way to the **Desktop** over native UFS (`QCOM24A5` / inbox `storufs.sys`),
- **Arch Linux ARM (`aarch64`)** dual-booting from ESP with **XFCE4**, **touchscreen**, **WCN3990 Wi-Fi + SSH**, and **full USB OTG Host mode** (5V VBUS + hub + keyboard + mouse + USB LAN with 0 resets),
- **Embedded USB Rescue Linux** inside `boot_b` for brick-free recovery and flashing over USB/Wi-Fi.

> **New here? Want to install Windows 10 ARM64 on your Xiaomi Mi A3?**  
> Follow the complete step-by-step partitioning, Windows deployment, `BCD.windows`, and touchscreen driver guide: **[`INSTALL_WINDOWS.md`](INSTALL_WINDOWS.md)**.

## Current Hardware-Verified Status (`v53`)

| Component | Status | Notes / Evidence |
| --- | --- | --- |
| **UEFI / BootShim / PrePi / DXE (`SM6125`)** | **Working** | Boots via ABL `boot_b` (Android boot header v2); `v53` validated & hardware-tested; permanent A/B slot `boot_b` `successful=1` GPT fix eliminates 7-boot retry fallback |
| **SimpleInit Graphical Boot Menu** | **Working** | Volume/Power navigation + custom entries (`Win10`, `Win10+USB`, `WinPE`, `Arch`, `Arch USB Host`, `USB Rescue`, `EFI Shell`) |
| **UEFI Menu Touchscreen (`LaurelTouchDxe`)** | **Working** | Native QUPv3 GENI I2C2 (`0x04A88000`) driver for FocalTech FT3518 (`0x38`) + `SimpleInit` scroll patch (`v48`/`v49`) + `ExitBootServices` `GeniQuiesce()` & NVS `TCH0` mailbox (`0x8FF70108`) |
| **Windows 10 Pro ARM64 (Native UFS `QCOM24A5`)** | **Working** | Boots natively to **Windows 10 Desktop** on `sda17` (`storufs.sys`, `0x04804000`, len `0x14000`, GSIV 388, full 4 GB RAM) |
| **Windows 10 Native Multi-Touch (`LaurelTouch.sys`)** | **Working** | **100% hardware-verified in Windows 10 Desktop!** Self-contained native ARM64 WDM/HIDCLASS minidriver (`windows-touch/LaurelTouch.c`, 5-finger HID multi-touch `720x1560`) talking directly to ACPI `TCH0` (`ACPI\LAUR3518`, QUPv3 GENI I2C2 `0x04A88000` -> FT3518 `0x38`), cross-compiled with `clang-21` + `lld-link-21` (`.reloc`+`.pdata`), signed with `sbsign` (`TESTSIGNING=ON` in `BCD` & `BCD.windows`) |
| **Arch Linux ARM (`aarch64`) + XFCE4 + Touch** | **Working** | Mainline `7.2.3-sm61x5`, `regulator_ignore_unused` display keep-alive, Xorg `fbdev` + `libinput` touch |
| **Arch Linux ARM Wi-Fi (`WCN3990`) + SSH** | **Working** | `rmtfs` + `tqftpserv` + `remoteproc0` modem start + `iwd` + `systemd-networkd` |
| **Arch Linux ARM USB OTG Host (5V VBUS + HID)** | **Working** | `vdd-vbus-supply` DTB patch enables PMI632 5V VBUS; USB2 Hub (`1a86:809d`), mouse, keyboard & USB LAN work with **0 resets** |
| **Windows 10 USB Host (`XHC0` / `QCOM0304`)** | **In Progress** | `v52` matched live-Linux DWC3 registers (`HardResetCount: 9 -> 0`); next: `<4 GB` ACPI `_DMA` + Windows USB debugging / custom USB filter. |
| **Embedded USB Rescue (`LAURELRESCUE0001`)** | **Working** | Seeded automatically from `boot_b` offset `0x800000` to `\EFI\LaurelRescue\rescue.img` |

## Latest Prebuilt Release (`v53`)
Download prebuilt images from the **GitHub Releases** page (`v53`):
- `boot-laurel_sprout-with-rescue.img` (`30,449,664` bytes, SHA256 `ac68fff2ccbe44239c7b549e144e41e91e2eb02be979d9fa0dae9101e8089575`) — complete `boot_b` image with `v53` UEFI (`TCH0` ACPI + FT3518 handoff) + embedded USB Rescue
- `LaurelTouch-signed.sys` (`12,984` bytes, SHA256 `c84a56bb7e1cd6118c0263d9dccbf7e620cbed60de1cc54d776748b1801295fa`) — signed native ARM64 Windows 10 HID multi-touch minidriver for `ACPI\LAUR3518`
- `laurel-test.crt` — public test-signing certificate (install into `ROOT` + `TrustedPublisher` with `TESTSIGNING=ON` in `BCD` and `BCD.windows`)

> **Safety warning:** Flash **only** to `boot_b` after backing up your original `boot_a` and `boot_b`. Keep `boot_a` untouched for fallback. After ~7 UEFI boots without Android marking `boot_b` successful, ABL may decrement `slot-retry-count:b` to `0` and switch to `slot a`; enter Fastboot (`Power + VolDown`) and run `fastboot set_active b && fastboot reboot` to restore slot `b` with retry count `7`.

## Repository Layout
- `edk2-msm/` — submodule pointing to the Xiaomi Mi A3 fork (`port/laurel-sprout-sm6125`):
  - `GPLDrivers/Drivers/LaurelTouchDxe/` — UEFI FocalTech FT3518 GENI I2C2 touch driver
  - `GPLDrivers/Application/LaurelMenu/` — SimpleInit profile, PMI632 OTG/DWC3 USB host handoff (`UsbHost.c`), menu entries (`Profile.c`)
  - `Silicon/Qualcomm/sm6125/AcpiTables/Dsdt.asl` — SM6125 ACPI DSDT (`UFS0`/`QCOM24A5`, `XHC0`/`QCOM0304`, 8 CPUs)
  - `Silicon/Qualcomm/sm6125/Library/PlatformMemoryMapLib/` — SM6125 memory & MMIO map
  - `scripts/tests/` & `tools/TestHarness/` — host unit tests, GCC ASan/UBSan & QEMU-user AArch64 harnesses, ACPICA `acpiexec` AML tests
- `patches/simpleinit-uefi-touch-scroll.patch` — SimpleInit `uefi_touch.c` continuous touch-drag/scroll fix
- `drivers/LaurelTouch/` — Windows KMDF FT3518 touchscreen driver sources & parser tests
- `arch-linux/` — Arch Linux ARM image builder (`build-arch.sh`) and PMI632 `vdd-vbus-supply` DTB patcher (`patch-usb-host-dtb.py`)
- `ARCH_LINUX_PROGRESS.md`, `STATUS.md`, `BUILD.md`, `FLASH.md`, `RECOVERY.md`, `KNOWN_ISSUES.md`, `HARDWARE_ANALYSIS.md`, `RESEARCH_AUDIT.md`, `USB_WINDOWS_PROGRESS.md` — full engineering logs & bring-up documentation.

## Building & Testing
```bash
git clone --recursive https://github.com/zheniasvinar-dev/mi-a3-uefi-windows-arch.git
cd mi-a3-uefi-windows-arch

# Build UEFI (Windows native UFS + USB host + GUI + Touch)
./edk2-msm/scripts/build-laurel.sh --usb-experiment --native-ufs-experiment --incremental

# Run host verification suite (C harnesses, GCC ASan/UBSan, QEMU-user AArch64, ACPICA acpiexec)
PYTHONPATH=edk2-msm/scripts:edk2-msm/scripts/tests python3 -m unittest discover -s edk2-msm/scripts/tests -v
```

---

## Historical Milestone Log (v08 – v42)

**2026-12-29 v42 build (HOST_VALIDATED_HARDWARE_UNTESTED):** Deep register audit of
both inbox `storufs.sys` binaries (19041.1 & 19041.3636), exact Mi A3 `ufs-qcom.h`/
`/proc/iomem`, upstream `phy-qcom-qmp-ufs.c` (`sm6115_ufsphy_cfg`) and working
Mu-Qcom SM6225 `fog` (Windows Boot/UFS PASS on identical `0x04804000`/`0x14000`/
GSIV 388) confirmed `QCOM24A5` + `0x14000` (covering exact `ufs_mem`+`phy_mem`+
`ufs_ice` with zero overlaps) + `DEV0` (`_ADR=8`, `_RMV=0`) as the inbox-supported
ACPI contract to resolve `0xC0000182`, alongside `XHC0` GSIV 287 Level IRQ.
Built `artifacts/v42-qcom24a5-ufs/boot-laurel_sprout.img` (SHA256
`1e4248a1d5fb91ac8e75c0a3b2ddf118d9bb7ef186a8d4dd03aa3c7806b0e8a6`) and updated
`laurel-usb-diag.exe` (recognizes `ACPI\QCOM24A5`). All 81 host tests, ACPI AML
checks, LaurelTouch tests and StorUFS/Storport replays PASS. Fixed broken symlink
`artifacts/linux-kernel-legacy/build/source`. Phone not connected; awaiting flash
to `boot_b` and physical test.

**2026-10-29 attended storage test:** v37 WinPE showed no matching storage
driver (problem28). v38's explicit class-compatible `_CID` physically selected
`service=storufs`, but startup failed with problem10 and no native disks.
Firmware v39 changed only UFS IRQ388 from Edge to Level relative to v38;
the physical result remains problem10/no native disks. The v40 WinPE update
adds read-only ProblemStatus/NTSTATUS reporting and passes80 host tests.
Its WIM is installed and remount-verified; the previous WIM is retained.
The phone reported `ProblemStatus=0xC0000182` (device configuration error).
Exact ARM64 instruction replay of both inbox StorUFS versions reproduces a
failure to select the supplied MMIO range for an ACPI adapter without vendor
flags. This is a strong candidate, pending live configuration evidence.
The Qualcomm flag also enables unverified vendor register operations beyond
our UFS aperture, so it has not been enabled. WinPE v41 adds read-only
resource/registry evidence; its WIM and81 host tests pass. The update is now
installed and remount-readback verified, preserving the v40 WIM. Both original
boot hashes were verified in recovery; GPT/BCD remained unchanged. Exact v39
firmware was returned to boot_b. The v41 photo confirms ACPI bus17, correct boot
MMIO/IRQ388, UfsInstall and absent FeatureFlags; startup still fails with
Code10/C0000182. This agrees with the reproduced MMIO-selection failure but
does not capture live miniport state. Work stopped at the owner's request;
the last observed phone screen is WinPE v41. Full Windows remains installed
and its desktop has not started.
See [RESEARCH_AUDIT.md](RESEARCH_AUDIT.md#12-фізичний-результат-v37-і-наступний-ізольований-тест).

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
installed on ESP. Firmware v36 combines opt-in native UFS ACPI with experimental
Edge IRQ descriptors; installed Windows reaches 0x7B. The 2026-10-29 research
audit found that recovery's Edge text does not establish the hardware trigger
mode; the UFS-only Level variant v39 was tested and still fails to start StorUFS. Its native
UFS binding/init is now being diagnosed from RAM-booted WinPE. v33 fixed the physical USB HC reset and v34
Windows PE starts USBXHCI, the root hub and the external hub. Keyboard input
still fails. See [FULL_WINDOWS_PREPARATION.md](FULL_WINDOWS_PREPARATION.md).

The SimpleInit graphical menu, physical volume/Power navigation, keyboard Back
chord and Windows PE launch through the menu are owner-confirmed. Current work
targets native Windows storage and USB/OTG input; see
[RESEARCH_AUDIT.md](RESEARCH_AUDIT.md) for the current evidence and next test.
The additional [software audit](SOFTWARE_AUDIT.md) fixes five failure-path defects
in v24: 51 host tests, ten compiler configurations and 952 scenarios in an ARM64
Linux VM pass. v24 native WinPE diagnostics ran on the phone, reporting eight
processors and3042MiB RAM; the normal Windows route bypassed host preparation.
Before this attended flash, original boot_b and boot_a were independently
readback-verified in root ADB recovery. The current hardware test uses that
verified recovery baseline.

A real experimental port based on `edk2-porting/edk2-msm`. The physical Xiaomi Mi A3 has booted Renegade EFI Shell, Linux ARM64 into diagnostic PID 1, and **Windows PE ARM64 10.0.19041.1 into a graphical command prompt**. The v19 phone photograph confirms the tracked USERSPACE marker and X:\windows\system32 prompt. Installed Windows reaches a kernel 0x7B; its desktop has not started and native storage/input remain unproven.

The root `artifacts/boot-laurel_sprout.img` is the earlier v08 Shell test image; use explicit versioned directories for later experiments. It is an Android-header-v2 image. `artifacts/SM6125_UEFI.fd` is the raw firmware, not a boot partition image. Each hardware-tested version is preserved separately under `artifacts/v*/` with SHA256 checksums. Older versions include actual failed experiments and must not be treated as known-good firmware.

- [Hardware evidence](HARDWARE_ANALYSIS.md)
- [2026-10-29 research audit](RESEARCH_AUDIT.md)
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

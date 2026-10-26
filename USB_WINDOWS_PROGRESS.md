# USB/OTG development checkpoint — 2026-10-26

## Owner-requested stop after v27 observation

Work stopped at the owner's request. The phone remains on the v27 USB diagnostic
screen; no restoration, reboot or further flash was performed after the stop.
v27 is physically confirmed: PMI632 subtype0x25, DRP success, attachment state
0x25 and source0x04 pass the corrected source guard. GCC inspection then stops
with EFI_NOT_READY: PHY AHB is0x80000000 (disabled), and the master clock is
reported halted. VBUS enable was not requested; the hub indicator remained off.
See `logs/photos/v27-usb-clocks-not-ready.jpg` and the version's observation JSON.

Next work: inspect master RCGR command/configuration, implement source-verified
clock enable/rollback, then test power before binding standard EDK2 xHCI/USB
keyboard drivers. No v28 implementation or build has been made. Official full
Windows media is prepared on the PC; it has not been deployed to the phone.

Historical version notes below retain their earlier observation states.

Current hardware priority: USB power and keyboard in the UEFI menu, followed by
Windows. v27 source `b415f2f` passes54 host tests, builds, and has been flashed
only to verified boot_b. The owner is observing its dedicated diagnostic.
Native UEFI xHCI registration/binding is not implemented yet; no working USB
keyboard, VBUS voltage measurement or host-prepared Windows boot is claimed.

## Actual attended results

- v24 native diagnostic runs in physical WinPE: architecture12, processors8,
  RAM3042MiB/free2586MiB, six zero xHCI/USB/HID/key samples, Wpeinit exit0.
  The owner selected normal Windows via Tools, bypassing host preparation.
- v25 separate “USB diagnostics (no Windows)” console is physically confirmed.
  MISC0x82, mode0x02, source0, OTG0: inherited sink-only mode. Preparation
  correctly stopped before controller MMIO or VBUS enable. Photo:
  `logs/photos/v25-usb-sink-only.jpg`.
- v26 SetDrp succeeds: initial MISC0x80/mode0x02/source0/OTG0,
  USBIN0x26, OTGCFG0x28; after DRP MISC0xC0/mode0/source0x04.
  Final EFI_NOT_READY: our generic MISC CC/debounce/water predicate rejected it.
  No VBUS enable or controller MMIO was requested. Photo:
  `logs/photos/v26-usb-drp-not-ready.jpg`.
- v27 corrects attachment detection to the matching downstream handler:
  STATE_MACHINE0x1509 bit5, MISC bit6 and source-status0x04/0x08. It checks
  actual PMI632 subtype0x25 before preparation and again before PMIC writes.
  External VBUS/overvoltage and software-control checks remain. Screen result
  is pending; this is not evidence that the correction works physically.

MISC bit7 alone was previously treated as a conclusive fault. That assumption
was too broad for this PMI632 source path: downstream `smblib_src_lpd` examines
source debug accessories, while the observed source0x04 follows the powered-
USB-sink path. v27 still rejects debug/audio/no-attachment and VBUS errors.
See USB_RELATED_PLATFORMS.md for exact source, similar devices and differences.

## Current phone and preserved files

Phone serial a085d4d6d474, active slot b, currently testing v27. Preflight checks
verify product, unlock state, both64MiB boot partition sizes, active slot,
battery-safe threshold and both serial-bound backup hashes. boot_a is untouched;
boot_b contains the test firmware. Original boot_b can be restored through the
verified Fastboot path. Automatic reset-to-Fastboot remains unvalidated.

Before attended tests, recovery readback verified both original boot images,
and the active/retained WinPE files. Current tests changed boot_b only; no GPT,
critical firmware or userdata erase occurred. Backup hashes:

- boot_a: `cf4771eb20e456cee8226cfcb4290c19be71252eaebf6b9aecaa62c38771cbc6`
- boot_b: `07cc041915153ea9f9fd6dede1636c51e5bee0673ede102ca8341b81c33f0922`

The diagnostic WinPE WIM is installed on the existing ESP and has now booted.
Transfers used8MiB RAM pieces and hashes; complete new/retained WIMs were
verified after unmount/remount. No BCD changes were made by that update.

| ESP file | SHA256 |
| --- | --- |
| `sources/boot.wim` (208,221,561 bytes; diagnostic userspace confirmed) | `684001c28830124f76cd517e8b72fc699667267cb33fb42defb52862309a01b4` |
| `sources/boot.wim.pre-usb-diagnostic-v23` (previous working WinPE) | `51c08c87aca0cb5db58eb6c2e28e82ae63d5207722f4e24590415779533c7422` |

Official full Windows10Pro ARM64 media is independently prepared and signature-
checked on the PC. Deployment has not started; see FULL_WINDOWS_PREPARATION.md.

## Earlier recovery and implementation evidence

The following sections record earlier baseline work and its limits. The current
state and attended results above supersede historical “not flashed/untested”
statements in individual version descriptions.

## Recovery baseline from the actual accessory test

`edk2-msm/tools/WinPE/capture-usb-recovery.sh` sampled role/power sysfs and kernel
messages into recovery RAM. The owner unplugged the PC cable, attached their
OTG accessory/keyboard and returned the PC cable. Saved evidence:
`logs/usb-recovery-baseline/role-power.txt`, `dmesg-before.txt`, `dmesg-after.txt`
and `input-devices.txt`.

- Initial PC connection: UFP / sink / device.
- Sample38, uptime306.58: DFP / source / host, powered cable with sink attached.
- Kernel enumerated keyboard VID:C0F4 PID:01F5 through xhci-hcd at 0x04E00000;
  hid-generic bound keyboard and additional HID interfaces.
- Disconnects, re-enumeration and `device not accepting address ... error -71`
  also occurred. Accessory/cable/power/signal stability remains unresolved.
- Returning the PC cable restored UFP/sink/device and ADB access.

This confirms host operation and keyboard enumeration in recovery, not Windows
keyboard input or a measured stable accessory session. The owner did not provide
an explicit recovery hub-indicator result. Device debugfs and /dev/mem are
unavailable in this kernel; raw clock-register state was not obtained there.

## v23 implementation in the Renegade tree

Source/tag: `0aa3c92546265733537fb10b28ff74897918fa41`,
`mi-a3-windows-usb-experiment-v23`. The following commit `4f7888d` only clarifies
source comments. Existing Renegade/SimpleInit components remain the base.

1. `GPLDrivers/Application/LaurelMenu/UsbHost.c` checks inherited GCC master,
   sleep, UTMI, system/config AXI and PHY AHB clocks, USB GDSC, QUSB2 power,
   DWC3 ID and reset state. It stops an active device controller with a bounded
   halt wait, applies source-derived host-mode/suspend quirks and validates xHCI
   capability/version/port fields. Failure restores saved configuration.
2. `GPLDrivers/Drivers/LaurelButtonsDxe/LaurelButtons.c` supplies an experimental
   PMIC protocol. It retains observer reads for keys, and restricts writes to
   PMI632 SID2 register0x1140 bit0. Source-mode CC/debounce, EE0 ownership,
   timeout, error status and readback checks are required before VBUS enable.
   No general PMIC writer or PMIC reset is exposed. TPL protects transactions
   from the key poller.
3. `Silicon/Qualcomm/sm6125/AcpiTables/Dsdt.asl` adds a conditional PNP0D10 xHCI
   node, MMIO0x04E00000/0x8000 and GSIV287 (DT SPI255 +32). `_STA` returns
   present/enabled only after a success word is written at reserved ACPI NVS
   address0x8FF70100. Default GUI builds omit this node and experiment.
4. A separate **root-menu `Windows PE USB host test`** entry calls preparation
   before the existing Windows boot option. The normal Windows PE entry and
   Tools -> UEFI Boot Menu path do not call USB preparation.

When a PC/charger is attached with the phone acting as sink, source-mode checks
refuse host preparation before configuring the USB controller or enabling OTG.
This path is covered by host tests; its behavior on the phone is untested.

The implementation deliberately requires already-ready clock/PHY state. It is
not cold initialization. PLL/PHY tuning, secure SMMU/DMA configuration, USB role
switching after ExitBootServices, suspend/resume and a native Windows Type-C/
PMIC power driver are not implemented. Windows xHCI binding and DMA operation
remain UNKNOWN. No SDM845/855 driver pack or opaque Mu-Qcom power binary is used.

## WinPE diagnostics

`tools/WinPE/usb-diag.c` is our native ARM64 console application. It prints CPU
count/RAM, starts standard Wpeinit Plug and Play initialization, lists present
USB/HID and ACPI xHCI nodes with started/problem/service information, then counts
key-down events for 30seconds without logging typed characters. Output is shown
on-screen and stored in volatile `X:\laurel-usb-diag.log`; reset loses this file.

LLVM21/MinGW headers build an ARM64 PE using only KERNEL32 imports and dynamically
resolved Configuration Manager APIs. The executable import table was inspected.
It has not run on the phone; its CPU/input/driver output is not a measured result.

`prepare-winpe-usb.py` first verifies all 58 files against the preserved,
publisher-verified official Microsoft ADK2004 ARM64 WinPE input. It changes only
startnet.cmd and adds the EXE, then fully verifies WIM resources. Prepared media:
`artifacts/winpe-usb-media/`; manifest:
`artifacts/winpe-usb-media-manifest.json`. Exact deployed EXE SHA256:
`b8a76efd44d71428a259c362f934ee822f0de53be715764401744c616b9b966a`.

## Build and validation results

| Check | Actual result |
| --- | --- |
| `./build.sh --incremental --usb-experiment` | Successful; `logs/usb-experiment-build-v23.txt` |
| Normal `--gui` build after USB changes | Successful; `logs/gui-regression-build-after-usb.txt`; USB node absent |
| Host suite | 31 passed; `logs/usb-final-host-tests.txt` |
| Actual USB preparation C | PC/source guard, inherited-clock checks, halt timeout, bad capabilities and rollback tested with mocked MMIO |
| Actual PMIC C | CC/owner guard, bit preservation, timeout, status/readback failures and TPL balance tested |
| Image/ACPI | Boot/FV/DTBs plus PNP0D10/resources/NVS gate validated |
| WIM | Source hashes, ARM64 executable, full WIM resource verification passed |
| ESP update | Per-piece SHA256 and full remounted old/new SHA256 passed |
| Windows USB hardware execution | Not attempted |

Exact firmware snapshot: `artifacts/v23-windows-usb-experiment/`.
Boot-image SHA256:
`c7d57c8e5033e433cd544906654526ebb849fc9ff26facc162b946185b3f94c0`.
FD SHA256:
`390130e19e789dd6db8d08189f71c6b2f28ecae315d517c27c9f432bb586b0ce`.
Build record, validation, symbols, diagnostic EXE and manifest are saved beside it.

## Next attended test and acceptance criteria

Recheck identity/slot, backups and charge before a guarded boot_b flash. Retain
the original recovery image. With the correct OTG accessory physically attached,
select the root-menu USB test entry using volume/Power. Record USB preparation
values, Windows xHCI/HID status, Wpeinit result and actual key-down count. A hub
LED alone or ACPI node presence does not prove keyboard input.

If the inherited-clock guard stops preparation, preserve its exact values and
implement source-derived cold initialization before retrying. If xHCI is present
but has a problem code, inspect resources, interrupt delivery, DMA/SMMU and driver
binding. If HID binds but repeatedly disconnects, reproduce with a known-stable
accessory/cable and distinguish the instability already seen in recovery.

Restore original boot_b and hash-readback after testing. Use RECOVERY.md for the
file-level WinPE rollback. No unattended flash/boot was attempted while the owner
was absent, because a validated remote return path is unavailable.

## Primary references

- Matching Mi A3 kernel commit `d3766fc8cda2d96de2850faa9ce58e5a37ea9f9c`:
  [DWC3](https://github.com/selurvedu/msm-4.14_kernel_xiaomi_laurel_sprout/tree/d3766fc8cda2d96de2850faa9ce58e5a37ea9f9c/drivers/usb/dwc3),
  [charger/PMIC](https://github.com/selurvedu/msm-4.14_kernel_xiaomi_laurel_sprout/tree/d3766fc8cda2d96de2850faa9ce58e5a37ea9f9c/drivers/power/supply/qcom),
  [GCC](https://github.com/selurvedu/msm-4.14_kernel_xiaomi_laurel_sprout/blob/d3766fc8cda2d96de2850faa9ce58e5a37ea9f9c/drivers/clk/qcom/gcc-trinket.c).
  Downloaded source snapshots are in `sources/usb-reference/`; live DT resources
  take precedence over assumptions from other platforms.
- Microsoft [xHCI host drivers](https://learn.microsoft.com/en-us/windows-hardware/drivers/usbcon/developing-windows-drivers-for-usb-host-controllers)
  and [ACPI namespace](https://learn.microsoft.com/en-us/windows-hardware/drivers/bringup/other-acpi-namespace-objects)
  document the inbox host stack and PNP0D10 resource description; compatibility
  still requires real controller and power initialization.
- Microsoft [Wpeinit](https://learn.microsoft.com/en-us/windows-hardware/manufacture/desktop/wpeinit-and-startnetcmd-using-winpe-startup-scripts?view=windows-11)
  documents Plug and Play initialization. It does not supply missing board power,
  PHY or Windows peripheral drivers.

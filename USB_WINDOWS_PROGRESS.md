## v54-diag Live Hardware Capture (`LaurelUsbFix.sys` v2 — GICD + PMI632 + ERSTBA + `PORT1_CHANGE`)

Full raw capture saved in `windows-usb/LaurelUsb-v2.log` (with real `0x15000007` `< 4 GB` RAM: `DCLO=0xFFFC9000`, `DCHI=0`, `EBLO=0xFFFCE000`, `EBHI=0`, `ERLO=0xFFFCD010..0xFFFCDFA0`, `ERHI=0`, and **0** `LiveKernelReports` dumps):

1. **PMI632 VBUS / OTG / Type-C — 100% RULED OUT as root cause:**
   - Read-only SPMI Observer (`0x03E00000`) logged identical healthy state across all 76 seconds and all 16 `PORT1_CHANGE` events: `OTGS=00 OTGR=00 OTGC=01 USBI=26 TCS=24 TCST=26 TCM=C9 TCMD=00`. Zero OTG fault, zero VBUS droop, zero Type-C detach.
2. **GICv3 GSIV 287 (SPI 255) — 100% RULED OUT as root cause:**
   - `GICD` (`0x0F200000`) logged `EN8=80000000` (enabled), `PD8=00000000` (not stuck pending), `AC8=00000000` (not stuck active), `CF17=00000000` (Level High) throughout.
3. **Exact Failure Signature Captured — Periodic ~18.5 s `USBXHCI.SYS` Internal Controller Reset Loop:**
   - Despite all xHCI rings strictly `< 4 GB`, all DWC3/QSCRATCH/QUSB2PHY/GCC registers matching Arch Linux bit-for-bit (`rst=0 fix=0`), PMI632 VBUS rock-solid, and GIC GSIV 287 healthy, `USBXHCI.SYS` resets the xHCI controller every ~18.5 s (`T+16.3s`, `T+36.0s`, `T+54.4s`, `T+73.4s`): `CRLO` drops `0x08 -> 0x00`, `ERLO` resets to `0xFFFCD010`, `P1` resets `0x000206E1 -> 0x00000E03`, then ~15.5 s later (`5s command timeout + 5s abort + 5s recovery`) resets again.
   - Meanwhile Arch Linux ARM (`dmesg` / `/sys/kernel/iommu_groups/7`) explicitly binds `4e00000.usb` to `c600000.iommu` (`apps_smmu`, Stream ID `0x100`, non-coherent Stage-1 translation), whereas Windows has no ACPI `IORT` table.
   - **Remaining top suspects:** (a) `apps_smmu` (`0x0C600000`, Stream ID `0x100`) ABL/TZ cache-attribute / translation mismatch vs Windows `_CCA = 0`, or (b) `USBXHCI.SYS` internal command/endpoint sequence (`StopEndpoint`) on SM6125 DWC3 rev `3.30a`.

---

# USB/OTG development checkpoint — 2026-12-30 (v52–v54 Live Register Telemetry)

## Live Windows 10 ARM64 Register Capture (`LaurelUsbFix.sys` on `ACPI\QCOM0304\0`)

After bringing up native 5-finger Windows 10 ARM64 touchscreen (`v53`, `LaurelTouch.sys`), we built and deployed a native ARM64 WDM lower-filter driver (`windows-usb/LaurelUsbFix.c`) attached beneath inbox `USBXHCI.SYS` on `ACPI\QCOM0304\0` to capture live xHCI, DWC3, QSCRATCH, QUSB2PHY, and GCC USB clock registers (`C:\Windows\LaurelUsb.log`) and verify whether `USBXHCI.SYS`'s `HCRST` drifted DWC3 state.

### Key Hardware-Verified Findings
1. **DWC3, QSCRATCH, QUSB2PHY, and GCC USB clocks stay 100% intact across Windows boot (`rst=0 fix=0`):**
   - `GSBUSCFG0=0x2222000E`, `GSBUSCFG1=0x00001700`, `GCTL=0x00101000`, `GUCTL1=0x850C1802`, `GUCTL=0x0D00C010`, `GUCTL2=0x0198440D`, `GUSB2PHYCFG0=0x00002400`, `GUSB3PIPECTL0=0x030E0002`, `GFLADJ=0x8C80C8A0`, `QSCRATCH_GENERAL_CFG=0x0000000D`, `QUSB2PHY_POWER=0x22222222`, `QUSB2PHY_PLL_STATUS=0x20/0x30` (PLL locked), `GCC_USB_GDSC=0xF8222000`, `GCC_MASTER_CBCR=0x00004221`, `GCC_UTMI_CBCR=0x00000001`, `SYS_AXI=1`, `CFG_AXI=1`, `PHY_AHB=1`.
   - Every register matches live working Arch Linux ARM (`0` resets) bit-for-bit throughout the full 30-second capture.
2. **Observed Device Behavior in Windows 10 Desktop:**
   - High-Speed USB hub (`1A86:809D`) + integrated USB Ethernet (`1A86:5394`, appears in Device Manager without driver) + hub virtual driver-installer CD-ROM/storage occasionally enumerate, then repeatedly cycle connect/disconnect (`PORTSC1` oscillates between `0x00000A03` U0-enabled and `0x00000AE1` Polling/disabled).
   - Low/Full-Speed mouse & keyboard fail with `Unknown USB Device (Configuration Descriptor Request Failed, Code 43)` and `USBXHCI` live dumps (`BugCheck 0x144 / 0x1009`).
3. **Smoking Gun Discovered in Live Register Capture — 64-bit DMA Rings Above 4 GB:**
   - `LaurelUsb.log` revealed `DCBAAP = 0x00000001_3FB77000` (`DCHI=00000001`) and `ERDP = 0x00000001_3FBC2040` (`ERHI=00000001`) — **above the 4 GB physical address boundary!**
   - Prior `<4 GB` test had used BCD element `0x15000066` (`BootUxDisplayMessageOverride`), NOT `0x15000007` (`BCDE_LIBRARY_TYPE_TRUNCATE_PHYSICAL_MEMORY`, verified directly inside Mi A3's `bcdedit.exe`!).
   - **Hardware Result of Real `0x15000007 = 0x100000000` (`truncatememory` < 4 GB):** Tested on Mi A3 Windows 10 Pro ARM64 — **same behavior** (High-Speed hub/LAN/virtual-CD intermittently enumerate and cycle connect/disconnect; Low/Full-Speed mouse/keyboard fail with `Configuration Descriptor Request Failed, Code 43`).
   - **Ruled-out hypotheses (100% verified by live `LaurelUsb.log` & hardware tests):**
     1. DWC3/QSCRATCH/QUSB2PHY/GCC clock register drift after `USBXHCI.SYS` `HCRST` — **RULED OUT** (`LaurelUsbFix.sys` proved 0 drift for 30s; every register matches working Arch Linux ARM bit-for-bit).
     2. 64-bit DMA above 4 GB (`truncatememory = 0x100000000` via real `0x15000007`) — **RULED OUT** (same failure below 4 GB).
     3. Windows `USBXHCI` vs `PNP0D10` vs `QCOM0304` (`drvmain.sdb`) — **TESTED** (`QCOM0304` + `_CID PNP0D10` active).
     4. USB Selective Suspend (`DisableSelectiveSuspend=1`) — **RULED OUT**.
   - **Open hypotheses for next investigation:**
     1. **PMI632 OTG 5V VBUS / Type-C DRP state machine under Windows** (no Linux `qcom-pmic-typec` / `smb5` keep-alive running -> possible VBUS droop/brownout or Type-C CC debounce cycling under load, explaining periodic HS connect/disconnect!).
     2. **Interrupt delivery / GIC SPI 255 (GSIV 287) Level vs Edge / Shared vs Exclusive / IMAN/IMOD pacing** (`USBXHCI` Event Ring `ERDP` advances, yet `StopEndpoint` times out with `BugCheck 0x144 / 0x1009`).
     3. **Non-coherent cache maintenance (`_CCA = Zero`) or ARM64 SMMU/IOMMU stream context** for SM6125 `0x04E00000` under Windows vs Linux `dma-noncoherent` (`iommus = <&apps_smmu ...>`).
     4. **Using inbox `urssynopsys.sys` (`ACPI\PNP0CA1`)** vs standalone `USBXHCI.SYS` (`ACPI\QCOM0304`), or inspecting `USBXHCI.SYS` `_DSM 403cb237-2d4e-42f7-b3b3-cc809172d3b2` / `ac340cb7-e901-45bf-b7e6-2b34ec931e23`.

### Raw `C:\Windows\LaurelUsb.log` Excerpt
```text
[T+0ms BEFORE_XHCI rst=0 fix=0]
  xHCI: CAP0=01100020 HCS1=02000340 HCC1=0230FE65 CMD=00000000 STS=00000011
  PORT: P1=00020AE1 P2=000002A0
  DWC3: GSB0=2222000E GSB1=00001700 GCTL=00101000 GSTS=7E800001 GUC1=850C1802 SNPS=5533330A GUCT=0D00C010 GUC2=0198440D PHY2=00002400 PIP3=030E0002 GFLA=8C80C8A0
  QCOM: QGEN=0000000D QHSP=10000000 QCGC=00000000 QPWR=00040004 QPLL=20203030 QPOE=22222222 GDSC=F8222000 MSTR=00004221 UTMI=00000001 SAXI=00000001 CAXI=00000001 PAHB=00000001
[T+514ms 0.5s rst=0 fix=0]
  xHCI: CMD=00002005 STS=00000018 CRLO=00000008 CRHI=00000000 DCLO=3FB77000 DCHI=00000001 CFG=00000040
  PORT: P1=00000A03 P2=000002A0 IMAN=00000002 IMOD=000000C8 ERSZ=00000004 ERLO=3FBC2040 ERHI=00000001
[T+1506ms 1.5s] PORT: P1=00000AE1  [T+4001ms 4s] PORT: P1=00000A03  [T+15061ms 15s] PORT: P1=00000AE1
```

---

# USB/OTG development checkpoint — 2026-10-26

## v28 power confirmed; v30 live-menu USB input test active

v28 physically confirmed board host preparation Success and a powered hub.
Photo shows DWC3 ID0x5533330A, xHCI cap0x01100020/parameters0x02000340,
PHY AHB enabled. The master clock was already ready in that run; root force-
enable was not needed. VBUS voltage remains unmeasured.

v29 added standard EDK2 XhciDxe/UsbKbDxe and guarded non-coherent registration.
The owner observed a transition into Windows instead of returning to the menu,
then reported no usable Windows output/input. Native controller binding and
keyboard input were not confirmed. Code inspection reproduced the control-flow
problem: ordinary boot entries destroy LVGL before invoking the board action,
then attempt to redraw without recreating LVGL. Keyboard installation could
also notify a stale GUI input pointer during that interval.

v30 sourceaef440d / SimpleInit5e7e2a66 runs flagged USB actions inside the live
GUI and closes keyboard protocol notifications on GUI teardown. All57 tests
pass, including GCC/Clang sanitizers, ARM64 execution, cached-protocol lifetime
and local-action routing. Firmware/image/ACPI checks pass. It is flashed only
to boot_b and rebooted; actual menu keyboard input is awaiting observation.
No successful host-prepared Windows USB boot or installed desktop is claimed.

Historical version notes below retain their earlier observation states.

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
  External VBUS/overvoltage and software-control checks remain. Its photo
  confirms attachment passed, then the clock guard stopped at disabled PHY AHB.

MISC bit7 alone was previously treated as a conclusive fault. That assumption
was too broad for this PMI632 source path: downstream `smblib_src_lpd` examines
source debug accessories, while the observed source0x04 follows the powered-
USB-sink path. v27 still rejects debug/audio/no-attachment and VBUS errors.
See USB_RELATED_PLATFORMS.md for exact source, similar devices and differences.

- v28 enables PHY AHB without changing the inherited clock mux/divider. Photo
  confirms final preparation Success and the owner reports a powered hub.
  Native keyboard input was not implemented in that version.
- v29 adds native EDK2 xHCI/USB keyboard binding and hotplug lifetime protection.
  It is flashed and awaiting actual menu keyboard input results.

## Current phone and preserved files

Phone serial a085d4d6d474, active slot b, currently testing v30. Preflight checks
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

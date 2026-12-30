# Component status — 2026-12-30

**2026-12-30 v53 milestone (CONFIRMED ON HARDWARE — NATIVE WINDOWS 10 MULTI-TOUCH WORKING!):**
- `v53` UEFI (`artifacts/v53-windows-native-touch/boot-laurel_sprout-with-rescue.img`, SHA256 `ac68fff2ccbe44239c7b549e144e41e91e2eb02be979d9fa0dae9101e8089575`) adds ACPI `TCH0` (`_HID "LAUR3518"`, MMIO `0x04A88000` len `0x4000`, `_STA` gated on NVS mailbox `0x8FF70108 == "TCH0"`) and clean `ExitBootServices` `GeniQuiesce()`.
- Native ARM64 Windows 10 HID multi-touch minidriver `windows-touch/LaurelTouch.c` (`LaurelTouch-signed.sys`, SHA256 `c84a56bb7e1cd6118c0263d9dccbf7e620cbed60de1cc54d776748b1801295fa`, 5-finger `720x1560`, forced `.reloc` + `.pdata`, `OS/Subsys 10.0`, `sbsign` + `TESTSIGNING=ON` in both `BCD` & `BCD.windows`) is **100% hardware-verified working** on the Windows 10 Pro ARM64 Desktop with full 4 GB RAM and 0 BSODs.
- Permanent A/B slot fix applied (`boot_b` `successful=1` in Primary + Backup GPT on `/dev/sde`).

**2026-12-29 v43 milestone (CONFIRMED ON HARDWARE):** Self-contained dual-BCD SimpleInit menu (`artifacts/v43-dual-bcd-tools/boot-laurel_sprout.img`, SHA256 `2d913c383fc6cb6d18d62fc38d8fbd9b328d79801ec6315a48538c7ab19ae678`) booted installed **Windows 10 Pro ARM64** past `0x7B` directly into native first-boot **"Starting services"** (`logs/photos/v43-full-windows10-starting-services.jpg`).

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
`artifacts/linux-kernel-legacy/build/source`. CONFIRMED ON HARDWARE: after restoring `backups/dtbo_b.img` (overwritten by postmarketOS) and flashing fixed v42 (`b86b1112…`), WinPE photo (`logs/photos/v42-native-ufs-97-nodes.jpg`) confirms **97 storage/volume nodes** (`STORAGE\Volume\... started=1 problem=0 service=volume`, `wpeinit exited code=0`) — native Windows UFS (`storufs.sys`) is now working on Mi A3!

## Latest attended storage checkpoint

v37 WinPE photo confirms UFS ACPI enumeration but no driver selected:
`ACPI\PRP0001\0`, started0, problem28, no service; wpeinit exited0.
The observed `ACPI\CLS_0001&SUBCLS_0009&PI_01` IDs do not match the actual
generic StorUFS INF models. This is a measured binding blocker; HCI init,
interrupts and DMA have not yet been tested by this driver on the phone.
Evidence: logs/attended-v37-storage-20261029.json and logs/photos/v37-*.jpg.

v38's explicit `PCI\CC_010901` compatible ID physically selected generic
`service=storufs`. Startup still fails: started0/problem10, no native disks.
CID acceptance and matching are now proven; HCI init/IRQ/DMA remain unknown.
Evidence: logs/attended-v38-storage-20261029.json and logs/photos/v38-*.jpg.

v39 changes only UFS IRQ388 Edge to Level, retaining the working CID and USB
IRQ287. ARM64 build and79 host tests pass. Pure compiled ACPI differs from
v38 only at DSDT offset184 (IRQ flags03->01) and offset9 (checksum);
FACP/APIC/GTDT are identical. The owner's v39 photos still show
started0/problem10/service=storufs and no native disks. Changing only the
interrupt mode did not resolve this failure. No Windows, WIM, BCD or partition layout rewrite in that test. Source patch,
image, checksums and table comparison: artifacts/v39-ufs-level-irq/.
Action log: logs/attended-v39-storage-20261029.json. The v38 build cache is
reused; its boot image, raw FD and compiled table baseline are preserved
outside that cache. Detailed analysis: RESEARCH_AUDIT.md section13.

v40 updates only the WinPE diagnostic application to read the typed
DEVPKEY_Device_ProblemStatus and print hexadecimal NTSTATUS, distinguishing
missing API/property or malformed replies from a real status. 80 host tests
pass, including production reporter GCC/Clang sanitizers and AArch64 QEMU.
Original boot_b was temporarily restored for recovery; both boot images
readback-match their original hashes. WIM update is installed and remount-
verified; its prior version is retained on ESP. GPT/BCD remained unchanged.
The same v39 firmware was flashed back to boot_b and rebooted. The owner's photo
confirms `ProblemStatus=0xC0000182` / STATUS_DEVICE_CONFIGURATION_ERROR,
service=storufs, started0/problem10 and no accessible native disks.
Logs: v40-winpe-storage-update.json,
v40-post-update-identities.json, attended-v40-storage-20261029.json under logs/.

Exact SHA-pinned ARM64 instruction replay of both19041.1 and19041.3636
StorUFS MMIO-selection routines reproduces no mapping for the modeled ACPI
adapter with zero flags/BAR and the actual board resource address. A known
PCI BAR control maps successfully. This is software evidence for a mapping
blocker, not a capture of the live miniport configuration or hardware init.
Bit30 also activates Qualcomm8996 register operations including HCI+0x3744,
beyond the board's HCI aperture0x3000; no vendor flag/HID has been enabled.
Evidence: research/replay-storufs-mmio.py, logs/v40-storufs-analysis/.

WinPE v41 reports CM allocated/boot descriptors, LegacyBusType, hardware-key
FeatureFlags/HSSeries, selected INF section/version and service overrides.
It reads registry keys with OpenExisting/KEY_QUERY_VALUE and never changes
resources. ARM64 PE, WIM integrity and81 host tests pass, including production
reader failure injection and handle cleanup under sanitizers/AArch64 QEMU.
Artifact: artifacts/v41-ufs-resources/. ADB/root identity and both original boot
hashes were verified in recovery. v41 WIM is installed and remount-readback
verified; v40 is retained as sources/boot.wim.pre-v41-resources. GPT/BCD stayed
unchanged. Exact v39 firmware was returned to boot_b and reboot accepted.
The v41 photo confirms LegacyBusType17, boot memory0x04804000..0x04806FFF,
IRQ388 and generic UfsInstall, with FeatureFlags/HSSeries absent (error2).
Allocated config is unavailable (CM14); boot descriptor enumeration ends CM15.
StorUFS still has started0/problem10/ProblemStatusC0000182. The observed
configuration agrees with the reproduced MMIO-selection failure; live miniport
ConfigInfo/extension is still not captured. Work stopped at the owner's
request, with no further phone operations; last observed screen is WinPE v41.
Logs: v41-recovery-readback.json,
v41-pre-update-identities.json, v41-winpe-storage-update.json,
v41-post-update-identities.json, v41-firmware-v39-flash.json and
attended-v41-storage-20261029.json under logs/.
Main objective remains a Windows port; no separate full Linux installation
was started. The storage-only test uses Windows Boot Manager without + USB,
with the normal PC cable connected; no UEFI USB stack preparation is needed.

## Historical checkpoints below

## Full Windows installed; native boot reaches INACCESSIBLE_BOOT_DEVICE

The owner's photo confirms that the installed Windows kernel runs and then
stops with INACCESSIBLE_BOOT_DEVICE (0x7B). Native storage access is not working;
the photo does not distinguish controller enumeration, driver initialization,
DMA or filesystem access. Firmware remains v36. A v37 WinPE diagnostic update
is installed and remount-verified, and BCD temporarily defaults to WinPE while
preserving both entries. Its final screen reports UFS PnP status, actual hardware/
compatible IDs and read-only PhysicalDrive probes. Awaiting the owner's photo.
Evidence: logs/photos/v36-full-windows-inaccessible-boot-device.jpg,
logs/v37-winpe-storage-update.json and logs/v37-bcd-selection.json.

The owner explicitly requested full Windows installation. The original win
volume backup is now complete and its entire SHA256 matches the original
source snapshot 0ba60af50a7c555118980d34902cede08b96466fccec800cf45f498ae2b0374e.
The guarded installer completed all 76 Fastboot chunks of the Windows 10 Pro
ARM64 NTFS image into win only. GPT, userdata and boot_a are preserved.
The entire 25,769,807,872-byte device readback matches the prepared NTFS image
SHA256 4e1cd3913f6b7c310f8ea6f372e6bbe2afbf939070ff65615cd666f311c85b89.
Matching Microsoft EFI files and the native/full-Windows BCD are installed and
verified after remount. The old boot files and working WinPE WIM are retained.
The first installed-OS boot reached the kernel and failed with 0x7B; no desktop claim.
Live evidence: logs/full-windows-install-journal.json and
logs/full-windows-install.txt. v36 firmware is built and structurally validated,
with native UFS ACPI and corrected USB GSIV287 Edge. It has been flashed to
boot_b and the phone rebooted for the first full-Windows attempt.

v34 WinPE physically started USBXHCI, USBHUB3 root hub and1a86:809d hub with
problem0; no HID nodes/key presses. That test used the old Level interrupt.
The Edge correction has not yet been hardware tested in Windows.

## Current checkpoint — 2026-10-27

v31 (`a3ff72c`) reproduced the USB failure on real hardware: HC Halt,
USBCMD=2 (HCRST), USBSTS=0x11, port1 connected, no USB I/O handles. v33
(`e21a926`) implemented the Mi A3 downstream kernel's HS-only QSCRATCH sequence.
The physical HC now reports Operational, USBCMD=1 and two USB I/O interfaces:
1a86:809d hub and 1a86:5394 vendor interface. The owner reports that the hub
includes Ethernet and only a keyboard is externally attached. USB keyboard
protocol count remains0. Bulk BABBLE/transaction errors and endpoint context
errors occurred; their exact cause remains under investigation.

v34 (`36e192d`) removes UEFI mass-storage probing from the USB input experiment
and adds endpoint descriptors plus Volume Up diagnostic refresh. It builds,
passes63 host tests and is flashed only to boot_b, physically enumerates the hub, vendor interface and a mass-storage interface
1a86:8084, but no keyboard. USB child control STALLs remain. The current test
boots Windows PE through its USB-host route without first binding native UEFI
USB.
Original boot_a/boot_b were independently hash-verified before this session.

Native storage experiment v32 (`839fb84`) builds and passes simulated handoff
and AML resource tests. It exposes the actual UFS aperture0x04804000/0x3000,
GSIV388 (Edge), generic UFS class01/09/01, gated by an EBS NVS word. Windows
StorUFS binding and DMA are **not hardware tested**; this is disabled in v34.

The original win backup is complete and verified against its original whole-
volume SHA256. The installed Windows volume, native BCD and Microsoft EFI files
have passed complete readback. The new ESP installer also verified the retained
WinPE WIM and original boot-file copies after remount.

FT3518 report decoding and KMDF-source integration are implemented. GCC/Clang
sanitizers, ARM64 QEMU and a Windows ARM64 COFF parser build pass. The full KMDF
SYS, GENI I2C/GPIO transports and actual touch input remain unbuilt/untested.

Historical version notes below retain their earlier observation states.

Real Renegade UEFI, Linux diagnostic PID 1 and Windows PE ARM64 graphical CMD
have run on this Mi A3. The owner also confirmed the SimpleInit menu, physical
keys, keyboard Back chord and WinPE launch through the GUI. Installed Windows
desktop and native Windows phone peripheral support remain incomplete.

Current priority is the owner's requested installed Windows boot. Physical USB
power and board preparation are confirmed. Native UEFI USB can enumerate the
hub but cannot yet use the keyboard. The current phone boot_b is combined
native-UFS/USB firmware v36; its full Windows boot reached 0x7B. The current
attempt uses its same ACPI/handoff with the diagnostic WinPE RAM disk.

The official full Windows10Pro ARM64 image is downloaded, exported, resource-
verified and its boot manager/loader/kernel signatures checked on the PC.
The win volume has been transferred; native Windows UFS is still unverified. See
FULL_WINDOWS_PREPARATION.md and USB_RELATED_PLATFORMS.md.

Before attended testing, recovery readback confirmed both original boot hashes
and installed/retained WinPE WIM hashes. boot_a remains untouched. No GPT,
critical bootloader partition or userdata erase was performed. Current evidence:
`artifacts/v26-usb-drp/hardware-observation.json`,
`artifacts/v27-usb-attach-state/`, `logs/v27-host-tests.txt`.
SOFTWARE_AUDIT.md records the preceding v24 host/VM audit.

| Component | Status | Evidence / limit |
| --- | --- | --- |
| Renegade Mi A3 source/build target | Working | Real compiled and booted edk2-msm port |
| Android-format firmware image | Working | Validated header/FV/DTBs; real ABL execution |
| BootShim / PrePi / MMU / HOB / DXE | Working | Shell, Linux and WinPE boots |
| Early display, GOP, console | Working | Readable UEFI, Linux and graphical WinPE CMD |
| EFI Shell | Working | Owner observed Shell prompt in v08 |
| EFI RAM map | Working | Linux PID 1 and WinPE userspace; exhaustive physical-memory testing unperformed |
| Timer events | Working | UEFI event test PASS and Linux heartbeat; Windows soak duration unmeasured |
| SMBIOS publication | Builds successfully | Runtime fields not individually inspected |
| Core ACPI tables | Hardware tested | CPU/GIC/timer description supports Linux and WinPE; peripheral namespace incomplete |
| UFS/GPT/FAT/ESP reads through UEFI | Working | Boot Manager and WinPE loaded from ESP using inherited ABL controller state |
| UFS PHY/clock cold initialization | Not started | Existing bootloader state inherited |
| Native Windows UFS | Investigating | Installed Windows reaches 0x7B; v37 WinPE PnP/physical-disk diagnosis pending |
| EFI volatile variables | Hardware tested | Before-exit roundtrip PASS; Windows runtime calls and persistent storage unverified |
| ExitBootServices into Windows | Working | Windows kernel and CMD execution establish completion |
| Windows Boot Manager / winload.efi | Working | Standard verified Microsoft ARM64 WinPE chain booted |
| Windows ARM64 kernel / PE userspace | Working | v19 photograph: Windows 10.0.19041.1 and tracked CMD marker |
| SimpleInit board menu / tools | Working | v21 owner confirmed display and tools entry |
| Mi A3 physical volume/Power keys | Working | Owner navigated menu and opened tools |
| Keyboard dismissal / Back chord | Working | v22 both-volume Back closed keyboard and restored navigation |
| WinPE launch through GUI | Working | Owner confirmed Tools -> UEFI Boot Menu -> Windows PE ARM64 |
| Linux launch through GUI | Investigating | Separate v16 automatic probe works; GUI path lacks observation |
| Android/recovery launch from GUI | Investigating | Existing loader identified; Mi A3 handoff unverified; deferred |
| Full recovery backup/restore UI | Not started | Current verified backup tools run on host/recovery |
| Recovery USB host / keyboard enumeration | Hardware tested | DFP/source/host and C0F4:01F5 HID binding logged; disconnects/error -71 also present |
| USB host handoff / PMIC guard in UEFI | Hardware tested | v28 final preparation Success; actual hub indicator powered; voltage unmeasured |
| Native UEFI xHCI / USB keyboard | Hardware tested | v33/v34 HC Operational and hub enumeration; keyboard count 0; child control STALLs |
| USB xHCI ACPI node | Hardware tested | v34 Windows started USBXHCI; v36 corrects the IRQ to observed Edge, not yet tested |
| ARM64 WinPE USB inventory app | Working | v24 photo confirms six inventory samples and Wpeinit exit0 on physical phone |
| USB diagnostic WIM deployment | Working | File-only installation verified; v24 photo confirms boot into diagnostic userspace |
| Native Windows USB/OTG keyboard/mouse | Investigating | v34 host-prepared WinPE starts USBXHCI/root hub/hub, but has HID count 0 and no key presses |
| Windows touchscreen | Implemented | FT3518 packet decoder and KMDF source adaptation; parser tested; full SYS/bus support/hardware input untested |
| Native Windows GPU/power/battery/audio/Wi-Fi | Not started | No compatible complete SM6125 driver set established |
| Windows CPU enumeration | Hardware tested | Native diagnostic on phone reports8 processors; per-core load/stability untested |
| Windows stability duration | Investigating | No timed soak test |
| Installed Windows desktop | Investigating | Installed kernel starts, then 0x7B; no desktop |
| Full Windows ARM64 installation | Implemented | Official 19045.3803 Pro NTFS/EFI/BCD installed with complete readback; kernel runs but boot storage is inaccessible |
| Linux kernel / diagnostic PID 1 | Working | v16 recurring ALIVE; one CPU, RAM-only initramfs and opt-in legacy SMCCC workaround |

Working source tags: `mi-a3-winpe-arm64-working-v19` (`0236ff4`),
`mi-a3-linux-initramfs-working-v16` (`2f88156`) and
`mi-a3-simpleinit-menu-working-v22` (`ac107a9`). Experimental USB tag:
`mi-a3-windows-usb-experiment-v23` (`0aa3c92`), **build-only**.
Audited tag: `mi-a3-windows-usb-audited-v24` (`670c5cc`).
Latest built firmware source: v36 `fbe59b8`; diagnostics/deployment tools `ecab718`;
SimpleInit `5e7e2a66`. USB keyboard operation is still unconfirmed.

Evidence: `logs/photos/v19-windows-pe-userspace.jpg`,
`artifacts/v22-simpleinit-back/hardware-observation.json`,
`logs/usb-recovery-baseline/`, `logs/usb-final-host-tests.txt`,
`logs/winpe-usb-update-result.json`, `logs/usb-final-recovery-state.txt`.


---

## 2026-12-30 Update (v42 – v51)

### Major Hardware-Confirmed Milestones
1. **Native Windows 10 Pro ARM64 Desktop (v42–v45):**
   - `UFS0` (`QCOM24A5`, MMIO `0x04804000` len `0x14000`, GSIV 388 Level High, child `DEV0`) resolved `storufs.sys` `0xC0000182` and booted Windows 10 Pro ARM64 natively to Desktop.
2. **UEFI Menu Touchscreen (`LaurelTouchDxe`, v48–v49):**
   - Native QUPv3 GENI I2C2 (`0x04A88000`) + FocalTech FT3518 (`0x38`) DXE driver with DFS-safe RCG handling (`0x0141F3BC`), `GeniQuiesce()`, and RX FIFO drain.
   - Owner confirmed touch working in SimpleInit menu (`v48`); `v49` added continuous drag tracking + `SimpleInit` `uefi_touch.c` `ActiveButtons` PR/REL scroll support.
3. **Arch Linux ARM (`aarch64`) + XFCE4 + Wi-Fi + USB Host (v49–v50):**
   - Mainline `7.2.3-sm61x5` with `regulator_ignore_unused` (display stays on permanently), FT3518 touch, WCN3990 Wi-Fi + direct SSH (`rmtfs`, `tqftpserv`, `remoteproc0`, `iwd`), XFCE4 + Xorg (`fbdev` + `libinput`).
   - Wiring `vdd-vbus-supply` to PMI632 `usb-vbus-regulator@1100` in `arch-usb-host.img` enabled live 5V VBUS and full `xhci-hcd` USB Host mode: QinHeng USB2 Multi-TT hub (`1a86:809d`), mouse (`275d:0ba6`), HP keyboard (`03f0:0024`), and USB LAN (`1a86:5394`) all enumerated with **0 resets**.
4. **Windows 10 USB Host (`XHC0` / `QCOM0304`, v47–v51):**
   - `v47`: Switched `XHC0` `_HID` to `QCOM0304` (`_CID "PNP0D10"`) to activate inbox `drvmain.sdb` Qualcomm DWC3 quirks (`DeviceFlags_0 = 0x00660020004c0084`, `DeviceFlags_1 = 0x4`).
   - `v48 -> v49`: Diagnosed `PAGE_FAULT_IN_NONPAGED_AREA` (`USBXHCI+0x1B90`) via `pagefile.sys` + ARM64 disassembly — `USBXHCI.SYS` reads `DWC3_GSNPSID` at `MMIO + 0xC120` when vendor is `QCOM`. Expanding `XHC0._CRS` to `0x10000` eliminated the BSOD completely.
   - `v51`: Applied live working Linux SM6125 DWC3 register parity (`GUCTL=0x0D00C010`, `GFLADJ=0x8C80C8A0`, `GUSB2PHYCFG=0x00002400`, `GUSB3PIPECTL` host flags). Both optical mouse (`HID\VID_275D&PID_0BA6` -> `mouhid`) and keyboard (`VID_C0F4&PID_01F5` -> `kbdhid` / `03F0:0024`) enumerated and mouse cursor appeared briefly before dropping on `Stop Endpoint Command` timeout (`BugCheck 0x144 / 0x1003, 0x1009`). Disassembly of `USBXHCI.SYS` revealed standalone `USBXHCI.SYS` does not call `_DSM(ce2ee385, 0, 1)`; investigating URS (`PNP0CA1`) vs remaining `Stop Endpoint` cause next.

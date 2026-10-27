# Windows ARM64 boot progress

## 2026-10-27 full Windows deployment

The owner requested full Windows10Pro ARM64 installation. A verified original
win snapshot is retained (full SHA256 matches0ba60af5...374e). The24GiB+4KiB
Windows NTFS image has completed guarded Fastboot sparse transfer into win
only (all 76 chunks acknowledged). Complete installed-volume SHA256 matches,
and matching EFI/BCD files passed remounted readback while preserving WinPE.
v36 with native UFS ACPI and USB Edge IRQ is flashed to boot_b and rebooted.
The owner's photograph confirms the installed kernel starts and stops at
INACCESSIBLE_BOOT_DEVICE (0x7B). v37 WinPE storage diagnosis is now selected
temporarily in BCD, with the installed Windows entry preserved.
No installed Windows desktop is claimed. See logs/full-windows-install-journal.json.


**Windows PE ARM64 10.0.19041.1 kernel and graphical CMD userspace have booted
on the physical Mi A3.** v19 is photo-confirmed; the owner also confirmed WinPE
launch from v22's graphical menu. USB/OTG input and native phone drivers are the
current priority. v23 builds but has not run on the phone; see
USB_WINDOWS_PROGRESS.md and WINDOWS_DRIVER_STATUS.md.

| Stage | Status | Real test / observed result |
| --- | --- | --- |
| Qualcomm ABL starts Renegade payload | Working | White-band BootShim test and full v08 Shell boot |
| UEFI initialization | Working | PrePi/MMU/HOB → DXE → EFI Shell |
| Visible EFI Shell | Working | Owner observed `Shell>` in v08 |
| UFS block reads from UEFI | Working | v09 loaded Windows Boot Manager through the real inherited-UFS stack |
| UEFI sees ESP/FAT | Working | v09 loaded the previously verified ARM64 executable from ESP |
| Windows Boot Manager starts | Working | v09 error first observed; later verified Microsoft media reached WinPE |
| winload.efi executes | Working | Standard verified Microsoft WinPE boot chain reached userspace |
| Windows kernel starts | Working | v19 phone photo identifies Windows 10.0.19041.1 |
| Windows PE userspace | Working | Graphical CMD and tracked USERSPACE marker; later GUI launch confirmed |
| Windows core ACPI initialization | Hardware tested | CPU/GIC/timer sufficient for observed WinPE; peripheral namespace incomplete |
| Native Windows USB/input | Investigating | v23 experiment built; physical test unattempted |
| Windows desktop | Not started | No execution evidence |

The sections below preserve the chronological investigation. Statements that a
stage was pending describe that specific historical revision, not current status.

## Requirements and early blockers

Microsoft lists the EFI system table, memory/image/protocol services, runtime services, GOP, Block I/O and a suitable EFI filesystem among the Windows SoC requirements: [UEFI requirements](https://learn.microsoft.com/en-us/windows-hardware/drivers/bringup/uefi-requirements-that-apply-to-all-windows-platforms).

The port provides actual EDK2 implementations of these core interfaces, but a build and Shell do not prove Windows behavior. Core ACPI resources are derived from Mi A3 DT: PSCI/SMC, GICv3 at 0x0F200000/0x0F300000 and timer GSIVs 17/18/19/16. RSDP/XSDT publication must be inspected on-device. Peripheral ACPI HIDs, interrupt routing, power resources, SMMU and driver bindings must not be invented. See [Microsoft ACPI tables](https://learn.microsoft.com/en-us/windows-hardware/drivers/bringup/acpi-system-description-tables).

The tested v09 map advertises only bootstrap RAM. The next v10 build exposes 3,193,106,432 conventional-memory bytes from observed upper RAM, subtracting the union of known upper Mi A3 carve-outs; it passed host validation but was not hardware-tested before the owner asked to finish. Firmware runtime mappings, 64-KiB requirements where applicable, ExitBootServices and SetVirtualAddressMap need explicit tests.

## Driver research

WOA-Drivers was inspected at `524346372da2091e905164841317f35c35947a82`. Its device definitions/components do not provide an identified SM6125/Mi A3 driver set. SDM845 and MSM8998 HAL/PEP/GPIO/USB/IOMMU binaries are not assumed compatible.

| Device | Evidence / candidate path | Current limit |
| --- | --- | --- |
| UFS | Standard EDK2 UFSHCI experiment; Windows has system-supplied StorUFS | Qualcomm PHY/clocks/SMMU and ACPI binding require validation |
| Display | Inherited 720×1560 linear scanout; GOP | No native SM6125 Windows display acceleration demonstrated |
| USB | Verified DWC3 MMIO; potential generic host stack plus Qualcomm power/PHY setup | No working UEFI USB controller or Windows binding yet |
| Touch | Recovery binds Focaltech fts_ts at I2C1/0x38; FT3518 firmware name, IC ID0x5452 | Native Windows I2C/GPIO transport and touch driver absent |
| GPU | SM6125 target Adreno 610 | No compatible signed ARM64 Windows driver verified |
| Power / battery | PM6125 + PMI632; SMD RPM | No validated SM6125 Windows PEP/battery implementation |
| Wi-Fi / BT | DT includes WCN3990 Bluetooth and WLAN resources | No matched Windows driver set verified |
| Audio | Qualcomm DSP/codec graph in DT | Firmware, clocks, topology and driver binding unresolved |
| GPIO / SDHCI | Actual Mi A3 TLMM/PMIC/SD-card resources sourced | A related-SoC INF is insufficient |
| Platform devices | Minimal CPU/GIC/timer ACPI implemented | Remaining namespace/driver requirements UNKNOWN |

Microsoft documents `storufs.sys` as a system-supplied miniport available from Windows 10, including UFS boot support. This does not prove it supports this Qualcomm host or its power management: [StorUFS support](https://learn.microsoft.com/en-us/windows-hardware/drivers/storage/storufs-feature-support).

Initially only existing phone Windows files were read. Later sections describe
verified official Microsoft WinPE preparation/deployment and the new tracked USB
diagnostic. No unofficial OS image, userdata erase or partition change was used.

## Resumed test: v10

Original boot_b restoration has now been verified through recovery SHA256 readback (`logs/resume-recovery-readback.txt`). The existing ESP was mounted read-only: `sources/boot.wim` is 290,639,979 bytes and `boot/boot.sdi` is 3,170,304 bytes. The v09 total advertised conventional RAM was only 267,845,632 bytes, less than boot.wim alone. This establishes a real memory deficit in v09; it does not guarantee that expanding RAM is sufficient to boot Windows.

The existing BCD was inspected read-only (`logs/resume-bcd-inspection.json`). It selects Windows Setup from `\sources\boot.wim`, with `\boot\boot.sdi`; no `badmemorylist` element was present. No BCD or ESP changes were made. Microsoft documents these ramdisk BCD options in its [Windows PE boot configuration example](https://learn.microsoft.com/en-us/windows/deployment/configure-a-pxe-server-to-load-windows-pe).

v10 was flashed to boot_b and hardware-tested. The owner observed an installer boot attempt followed by a black screen. Exact final text was not captured. ExitBootServices, winload and kernel execution remain UNKNOWN. The archived directory name still includes UNTESTED because it was created before this test; its `hardware-observation.json` records the updated evidence.

v11 diagnostics are being prepared: stream-read the whole WIM, show actual free/largest RAM, and intentionally stop at the ExitBootServices event if reached. Such a stop confirms a handoff request only, not kernel execution.

## Linux validation and Windows read compatibility

The owner confirmed v16 Renegade → Linux kernel → RAM-only PID 1 with repeated ALIVE uptime/memory output. This establishes a real OS handoff with the current RAM/GIC/timer/GOP path; it does not establish Windows runtime-services or peripheral-driver compatibility.

The next Windows diagnostic (v17) wraps only whole-LUN Block I/O reads after device discovery. It splits transfers into at most 64 KiB and supplies an aligned below-4-GiB staging buffer, matching the conditions under which the Linux EFI image load succeeded. Writes are not hooked. The wrapper preserves media/alignment/range error handling and reports read failures. The real C wrapper was host-tested for chunk boundaries, byte-for-byte copying, untouched guard bytes, midstream errors, media changes and reentrancy refusal.

v17 reads the whole existing boot.wim, then allows normal Windows boot selection. If ExitBootServices is requested, its diagnostic callback clears the screen, prints an explicit marker and intentionally stops. That marker alone confirms a handoff request, not Windows kernel execution. Hardware observation is pending.

## Verified Microsoft WinPE input (v18)

At the owner’s request, the unknown existing installation WIM was replaced by a reproducible diagnostic WinPE input from the official [Windows ADK 2004 PE add-on](https://learn.microsoft.com/en-us/windows-hardware/get-started/adk-install). The Microsoft setup link is `https://go.microsoft.com/fwlink/?linkid=2120253`, resolved to its recorded download.microsoft.com URL. The setup’s Authenticode signature and timestamp were verified using roots downloaded from the [Microsoft PKI repository](https://www.microsoft.com/pkiops/docs/repository.htm), with pinned published certificate fingerprints. Payload MSI/CAB sizes and hashes matched the signed setup manifest.

The WIM identifies Microsoft Windows PE (ARM64), build 19041. Its resource integrity passed wimlib verification. boot manager, winload.efi and ntoskrnl.exe were checked as ARM64 PE binaries. The only OS customization is the tracked diagnostic startnet.cmd, which prints a userspace marker/version and opens the normal command environment. This is not a guarantee of Mi A3 driver compatibility.

The customized WIM is 207,275,759 bytes, SHA256 `51c08c87aca0cb5db58eb6c2e28e82ae63d5207722f4e24590415779533c7422`. Preparation and all 58 media-file hashes are in `artifacts/winpe-official-manifest.json`; the exact media is archived under `artifacts/v18-official-winpe/winpe-media`.

Large ADB pushes were intermittently corrupt even with compression disabled. A failed copy differed in seven bytes across the 40, 79 and 127 MiB regions. These were caught before any original ESP file was replaced. An 8-MiB chunk transfer, with each piece hashed in recovery RAM, produced the correct complete WIM. Every installed media file was then verified after unmount/remount. Root cause of the intermittent large-transfer corruption remains UNKNOWN; compression alone is not established as the cause.

The original ESP was backed up read-only to `backups/esp-before-official-winpe.tar`: device and host SHA256 both `b96701a16f27d8dc93c4aaa4929060cb7c4c4868c8dd4f868bb1f0e779ef4d40`. Replaced files also remain beside their replacements with `.pre-codex-winpe19041` suffixes. Linux probe directories remain present. No partition-table changes were made. The deployment journal records all 58 activated files.

v17 stopped during its first WIM read, with no handoff evidence. v18 uses 64-KiB file reads into a below-4-GiB buffer as well as the Block I/O compatibility path and the fresh WinPE input. It is now flashed and awaiting the owner’s screen observation. Windows kernel execution remains unconfirmed.

The original WIM was also extracted read-only from the verified ESP archive and passed complete wimlib resource verification. It reports ARM64 build 19041. Thus corruption of the original WIM is not established; input integrity is now known for both versions, and a repeated read stall requires firmware/storage-path investigation. See logs/original-winpe-info.txt and logs/original-winpe-verification.txt.

## v18 logo observation and continuing v19 trace

The owner observed an unchanged Windows logo without spinning dots, then returned to Fastboot. No ExitBootServices stop marker or kernel output was reported. A logo alone does not establish the Windows kernel phase; Microsoft's [startup-phase description](https://learn.microsoft.com/windows/client-management/advanced-troubleshooting-boot-problems) separates Boot Manager, OS Loader and kernel execution.

v19 was built, structurally/ACPI-validated, passed 21 host tests, flashed to boot_b and started. Its `--boot-trace` mode retains bounded inherited-UFS reads, omits the separate full-WIM preread, and allows the ExitBootServices notification to return. The notification paints only a 16-row green band using the scanout saved before Windows. It makes no Boot Services calls, allocations, MMIO discovery, logging or delays at that boundary. Seeing the band confirms a notification, not successful completion or kernel execution. Its absence is not conclusive if the display changes or the marker is overwritten.

Five minutes is an observation cutoff for this experiment, not a measured normal startup time. There has not yet been a successful Windows kernel boot from which to establish a normal duration. Owner feedback on v19 is pending.

## Confirmed v19 Windows kernel and userspace

The owner supplied a photograph of the physical phone displaying the prepared WinPE graphical console. Readable evidence: `Microsoft Windows [Version 10.0.19041.1]`, `[LAUREL WINDOWS PE USERSPACE] Command processor is running.`, an ARMv8 (64-bit) CPU identifier, and `X:\windows\system32>`. This confirms successful Microsoft Boot Manager / winload / kernel / WinPE userspace execution through the Renegade port. ExitBootServices completion follows from the successful Windows kernel/userspace boot, independently of whether the green notification strip was seen.

The photograph is preserved in `logs/photos/v19-windows-pe-userspace.jpg` and the v19 artifact directory. Firmware source commit `0236ff4` is tagged `mi-a3-winpe-arm64-working-v19`. The exact firmware and verified Microsoft WinPE payload are preserved with hashes. No Windows kernel patch was used for this boot; the legacy SMCCC kernel patch described elsewhere applies only to the separate Linux probe.

The owner reports OTG unavailable; no electrical VBUS measurement was made, and interactive command entry, processor count, native disks and measured stability duration remain unverified. The included ARM64 storufs.inf supports generic ACPI UFS class matching and a QCOM24A5 path specifically labeled Qualcomm8996; the latter is not assumed suitable for SM6125. Inbox USBXHCI supports ACPI PNP0D10/PNP0D15, but the required phone host-mode, PHY/power and ACPI initialization are not implemented or tested.

At the owner’s explicit request, development ended and the phone received an acknowledged Fastboot poweroff command after original boot_b was written back. The final boot write lacks an independent readback, recorded explicitly in the final result. This milestone establishes diagnostic WinPE userspace, not an installed Windows desktop or full hardware support.

## v22 GUI launch and v23 Windows USB development

The owner confirmed WinPE launched from Tools -> UEFI Boot Menu -> Windows PE
ARM64 after the working v22 Back/menu test. The same WinPE still had no usable
OTG. At the owner's request, development moved to native Windows USB support.

Recovery now provides an actual baseline: the same accessory connection switched
into DFP/source/host and enumerated C0F4:01F5 HID keyboard interfaces, with repeated
disconnects/error-71 also recorded. The actual touchscreen was identified as
Focaltech fts_ts on I2C1/0x38; DT alternatives were not treated as bound hardware.

v23 implements guarded USB host/PMIC preparation and a gated ACPI PNP0D10 node.
A native ARM64 inventory app starts Wpeinit and reports CPU/RAM, controller/HID
status and key-event counts. Both firmware modes build and 31 host tests pass.
The diagnostic WIM was installed on ESP with per-piece and remounted full hashes,
retaining the previous WIM. Its boot and Windows USB operation are untested.
Original boot_b is restored/readback-verified and the phone remains in root ADB
recovery while the owner is away. See USB_WINDOWS_PROGRESS.md for the exact
source, artifacts, resources, limits and next attended test.

## v24 additional software audit

At the owner's request, five reproduced failure-path defects were fixed and
stricter source/xHCI resource checks were added. v24 builds, as does normal GUI;
51 host tests, ten compiler configurations and 952 scenarios in an ARM64 Linux
VM pass. Two separate generic WinPE VM attempts did not reach userspace, so no
native diagnostic EXE result is claimed. No phone files/partitions changed during
this audit. Physical USB and native Windows input remain untested. See
SOFTWARE_AUDIT.md for the complete evidence and limits.

## v24 native diagnostic observed on the phone

Photo `logs/photos/v24-winpe-usb-zero.jpg` confirms our native ARM64 diagnostic
ran, reported eight processors and3042MiB total RAM/free2586MiB, and completed
six USB inventory samples with Wpeinit exit0. xHCI/USB/HID/key counts were zero.
The owner confirmed selecting normal WinPE through the tools/options menu, so
this run bypassed USB preparation. It is not evidence of a failed host-init
attempt. The phone was returned to verified Fastboot and rebooted for a second
attempt using the explicit root-menu USB test entry. v25/v26 subsequently
confirmed sink-only handoff and a successful guarded DRP transition in a
dedicated UEFI diagnostic, without a completed host-prepared Windows boot.

## Full Windows media prepared on PC

Official Microsoft Windows10Pro ARM64 22H2 build19045.3803 is available as
`artifacts/windows-full/install.wim`. Catalog size/SHA1, WIM integrity, ARM64 PE
headers and Microsoft Authenticode/timestamps for bootmgfw/winload/ntoskrnl pass.
No installed desktop, native Windows UFS access, format or WIM apply has occurred.
See FULL_WINDOWS_PREPARATION.md for precise hashes, provenance and remaining
storage/BCD requirements. The current hardware priority is native UEFI USB.

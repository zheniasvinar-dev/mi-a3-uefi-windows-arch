# Windows ARM64 boot progress

The existing **Windows Boot Manager has been observed running** through this port. It stops with `0xc0000017`, insufficient memory to create a ramdisk. No winload.efi, kernel or desktop execution is confirmed.

| Stage | Status | Real test / observed result |
| --- | --- | --- |
| Qualcomm ABL starts Renegade payload | Working | White-band BootShim test and full v08 Shell boot |
| UEFI initialization | Working | PrePi/MMU/HOB → DXE → EFI Shell |
| Visible EFI Shell | Working | Owner observed `Shell>` in v08 |
| UFS block reads from UEFI | Working | v09 loaded Windows Boot Manager through the real inherited-UFS stack |
| UEFI sees ESP/FAT | Working | v09 loaded the previously verified ARM64 executable from ESP |
| Windows Boot Manager starts | Working | Owner photo `logs/photos/v09-windows-boot-manager.jpg`; error 0xc0000017 |
| winload.efi executes | Not started | No execution evidence |
| Windows kernel starts | Not started | No execution evidence |
| Windows ACPI/device initialization | Not started | Core tables compile and host-validate only |
| Windows desktop | Not started | No execution evidence |

## Requirements and current blockers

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
| Touch | Live DT has Synaptics/Goodix/Focaltech variants | Actual bound part and Windows interface UNKNOWN |
| GPU | SM6125 target Adreno 610 | No compatible signed ARM64 Windows driver verified |
| Power / battery | PM6125 + PMI632; SMD RPM | No validated SM6125 Windows PEP/battery implementation |
| Wi-Fi / BT | DT includes WCN3990 Bluetooth and WLAN resources | No matched Windows driver set verified |
| Audio | Qualcomm DSP/codec graph in DT | Firmware, clocks, topology and driver binding unresolved |
| GPIO / SDHCI | Actual Mi A3 TLMM/PMIC/SD-card resources sourced | A related-SoC INF is insufficient |
| Platform devices | Minimal CPU/GIC/timer ACPI implemented | Remaining namespace/driver requirements UNKNOWN |

Microsoft documents `storufs.sys` as a system-supplied miniport available from Windows 10, including UFS boot support. This does not prove it supports this Qualcomm host or its power management: [StorUFS support](https://learn.microsoft.com/en-us/windows-hardware/drivers/storage/storufs-feature-support).

Only the Windows files already present on the owner's phone have been read. No unofficial installation image was downloaded or deployed; no userdata erase or partition change was performed.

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

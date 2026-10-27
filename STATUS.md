# Component status — 2026-10-27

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

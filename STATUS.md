# Component status — 2026-10-26

Real Renegade UEFI, Linux diagnostic PID 1 and Windows PE ARM64 graphical CMD
have run on this Mi A3. The owner also confirmed the SimpleInit menu, physical
keys, keyboard Back chord and WinPE launch through the GUI. Installed Windows
desktop and native Windows phone peripheral support remain incomplete.

Current priority is Windows USB/OTG. v24 fixes five failure-path defects found
after v23 and passes 51 host tests, ten compiler configurations and 952 scenarios
in an ARM64 Linux VM. USB and normal GUI firmware both build. Its hardware
execution is now **awaiting observation after the attended flash/reboot**. See
SOFTWARE_AUDIT.md for the preceding host audit. The new
diagnostic WinPE WIM is installed on ESP with remounted SHA256 readback; the
previous working WIM is retained. See USB_WINDOWS_PROGRESS.md.

The owner returned and explicitly authorized attended hardware tests. v24 has
now been flashed only to boot_b and reboot requested; execution and USB results
are awaiting screen observation. Before flashing, recovery readback confirmed
both original boot partitions and both installed/retained WinPE WIM hashes;
battery was100%. boot_a remains untouched. No GPT, critical bootloader partition
or userdata erase was performed. Current evidence is in
`artifacts/v24-usb-audit/hardware-observation.json` and `logs/v24-hardware-*.json`.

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
| Native Windows UFS | Investigating | Inbox ARM64 storufs.sys identified; native disk access untested |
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
| USB host handoff / PMIC guard in UEFI | Builds successfully | v24 actual C/EDK2 ABI tests, ARM64 VM and firmware validation pass; flash/reboot completed; execution observation pending |
| USB xHCI ACPI node | Builds successfully | v23 validated PNP0D10/MMIO/IRQ/NVS gate; Windows binding untested |
| ARM64 WinPE USB inventory app | Builds successfully | Native PE built/import-checked and packed into verified WIM; runtime untested |
| USB diagnostic WIM deployment | Hardware tested | File-only ESP installation and remounted SHA256; WIM not booted |
| Native Windows USB/OTG keyboard/mouse | Investigating | Prior WinPE had no usable OTG; v23 requires physical accessory testing |
| Windows touchscreen | Investigating | Actual Focaltech fts_ts at I2C1/0x38 identified; no Windows driver |
| Native Windows GPU/power/battery/audio/Wi-Fi | Not started | No compatible complete SM6125 driver set established |
| Windows CPU count / SMP | Investigating | New inventory can report it; no measured result yet |
| Windows stability duration | Investigating | No timed soak test |
| Installed Windows desktop | Not started | No Explorer desktop demonstrated |
| Linux kernel / diagnostic PID 1 | Working | v16 recurring ALIVE; one CPU, RAM-only initramfs and opt-in legacy SMCCC workaround |

Working source tags: `mi-a3-winpe-arm64-working-v19` (`0236ff4`),
`mi-a3-linux-initramfs-working-v16` (`2f88156`) and
`mi-a3-simpleinit-menu-working-v22` (`ac107a9`). Experimental USB tag:
`mi-a3-windows-usb-experiment-v23` (`0aa3c92`), **build-only**.
Latest audited tag: `mi-a3-windows-usb-audited-v24` (`670c5cc`); attended flash/reboot completed, result pending.

Evidence: `logs/photos/v19-windows-pe-userspace.jpg`,
`artifacts/v22-simpleinit-back/hardware-observation.json`,
`logs/usb-recovery-baseline/`, `logs/usb-final-host-tests.txt`,
`logs/winpe-usb-update-result.json`, `logs/usb-final-recovery-state.txt`.

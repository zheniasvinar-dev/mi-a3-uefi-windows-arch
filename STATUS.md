# Component status — 2026-10-26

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

Real Renegade UEFI, Linux diagnostic PID 1 and Windows PE ARM64 graphical CMD
have run on this Mi A3. The owner also confirmed the SimpleInit menu, physical
keys, keyboard Back chord and WinPE launch through the GUI. Installed Windows
desktop and native Windows phone peripheral support remain incomplete.

Current priority is keyboard operation in the UEFI menu, followed by Windows.
Physical USB power and full board preparation are confirmed in v28. Native USB
keyboard integration is implemented and built in v29, with physical input still
unverified. The test phone currently runs v30.

The official full Windows10Pro ARM64 image is downloaded, exported, resource-
verified and its boot manager/loader/kernel signatures checked on the PC.
Deployment has not started; native Windows UFS is still unverified. See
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
| USB host handoff / PMIC guard in UEFI | Hardware tested | v28 final preparation Success; actual hub indicator powered; voltage unmeasured |
| Native UEFI xHCI / USB keyboard | Builds successfully | v29 standard EDK2 binding and hotplug lifetime checks implemented; physical observation pending |
| USB xHCI ACPI node | Builds successfully | v23 validated PNP0D10/MMIO/IRQ/NVS gate; Windows binding untested |
| ARM64 WinPE USB inventory app | Working | v24 photo confirms six inventory samples and Wpeinit exit0 on physical phone |
| USB diagnostic WIM deployment | Working | File-only installation verified; v24 photo confirms boot into diagnostic userspace |
| Native Windows USB/OTG keyboard/mouse | Investigating | No usable OTG or hub indicator; normal v24 WinPE inventory reports zero USB/HID; successful host-prepared Windows boot not demonstrated |
| Windows touchscreen | Investigating | Actual Focaltech fts_ts at I2C1/0x38 identified; no Windows driver |
| Native Windows GPU/power/battery/audio/Wi-Fi | Not started | No compatible complete SM6125 driver set established |
| Windows CPU enumeration | Hardware tested | Native diagnostic on phone reports8 processors; per-core load/stability untested |
| Windows stability duration | Investigating | No timed soak test |
| Installed Windows desktop | Not started | No Explorer desktop demonstrated |
| Full Windows ARM64 media preparation | Implemented | Official19045.3803 Pro WIM, integrity and three boot-file signatures verified; not deployed |
| Linux kernel / diagnostic PID 1 | Working | v16 recurring ALIVE; one CPU, RAM-only initramfs and opt-in legacy SMCCC workaround |

Working source tags: `mi-a3-winpe-arm64-working-v19` (`0236ff4`),
`mi-a3-linux-initramfs-working-v16` (`2f88156`) and
`mi-a3-simpleinit-menu-working-v22` (`ac107a9`). Experimental USB tag:
`mi-a3-windows-usb-experiment-v23` (`0aa3c92`), **build-only**.
Audited tag: `mi-a3-windows-usb-audited-v24` (`670c5cc`).
Latest source: v30 `aef440d`, SimpleInit `5e7e2a66`; physical input observation pending.

Evidence: `logs/photos/v19-windows-pe-userspace.jpg`,
`artifacts/v22-simpleinit-back/hardware-observation.json`,
`logs/usb-recovery-baseline/`, `logs/usb-final-host-tests.txt`,
`logs/winpe-usb-update-result.json`, `logs/usb-final-recovery-state.txt`.

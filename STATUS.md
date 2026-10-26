# Component status

Development resumed on 2026-10-26 for a SimpleInit graphical menu. v20 hit an
allocator exception; v21 fixes its NULL/size handling and passes 23 host tests,
firmware build and validation. v21 has been flashed/rebooted on the verified
Mi A3. The owner confirmed menu display, volume/Power navigation and opening
Enter Simple Init's tools. OS launch from this GUI is pending; see
GUI_BOOT_PROGRESS.md. The prior shutdown described below is the v19 checkpoint,
not the current phone state: boot_b now contains v22 menu firmware.

| New component | Status | Evidence / limit |
| --- | --- | --- |
| SimpleInit board menu | Working | v21 owner confirmed display and opening tools |
| Mi A3 physical key driver | Working | Owner used volume selection and Power to open tools |
| Keyboard dismissal / Back chord | Working | v22 owner confirmed both-volume Back closes keyboard and restores navigation |
| Android/recovery launch from GUI | Investigating | Existing SimpleInit loader identified; board handoff unverified |
| Full recovery backup/restore | Not started | Existing backup tools run on host/recovery |

Windows PE ARM64 kernel and userspace are confirmed on the physical Mi A3 by the v19 photograph. Development stopped at the owner’s request after preserving this working revision and issuing poweroff. `Working` below refers only to the evidenced function and scope.

| Component | Status | Evidence / limit |
| --- | --- | --- |
| Renegade Mi A3 source/build target | Working | Real compiled and booted edk2-msm port |
| Android-format firmware image | Working | Verified header/FV/DTBs; real ABL execution |
| BootShim / PrePi / MMU / HOB / DXE | Working | Real Shell, Linux and WinPE boots |
| Early display, GOP, console | Working | Readable UEFI, Linux and graphical WinPE CMD |
| EFI Shell | Working | Owner observed Shell prompt in v08 |
| EFI RAM map | Working | Linux PID 1 and Windows PE userspace with expanded map; exhaustive physical-memory testing remains unperformed |
| Timer events | Working | UEFI event test PASS; Linux heartbeat; Windows long-duration stability not measured |
| SMBIOS publication | Builds successfully | Runtime fields not individually inspected |
| Core ACPI tables | Hardware tested | CPU/GIC/timer description supports Linux and Windows PE; peripheral namespace remains incomplete |
| UFS/GPT/FAT/ESP reads through UEFI | Working | Microsoft Boot Manager and WinPE loaded from ESP; inherited ABL controller state only |
| UFS PHY/clock cold initialization | Not started | Existing bootloader state is inherited |
| Native Windows UFS | Investigating | Inbox ARM64 storufs.sys exists; native disk access not tested |
| EFI volatile variables | Hardware tested | Before-exit variable roundtrip PASS; individual Windows runtime calls and persistent NV storage unverified |
| ExitBootServices into Windows | Working | Windows kernel and CMD execution establish completion |
| Windows Boot Manager | Working | Verified Microsoft ARM64 media booted WinPE |
| winload.efi | Working | Successful standard Microsoft WinPE chain with verified loader and BCD |
| Windows ARM64 kernel | Working | v19 photo: Microsoft Windows 10.0.19041.1 |
| Windows PE userspace / graphical CMD | Working | v19 photo: tracked USERSPACE marker and X:\windows\system32 prompt |
| Installed Windows desktop | Not started | No installed Explorer desktop demonstrated |
| Windows CPU count / SMP | Investigating | Processor count not measured |
| Windows stability duration | Investigating | No measured soak-test duration |
| USB/OTG input and power | Investigating | Owner reports OTG unavailable; electrical VBUS state not measured |
| Native USB/touch/GPU/power/audio/Wi-Fi | Not started | No compatible complete Mi A3 Windows driver set established |
| Linux kernel / diagnostic PID 1 | Working | v16 recurring ALIVE; one CPU, RAM-only initramfs, opt-in legacy SMCCC workaround |

Working source tags: `mi-a3-winpe-arm64-working-v19` at firmware commit `0236ff4`, and `mi-a3-linux-initramfs-working-v16` at `2f88156`. The WinPE photo is `logs/photos/v19-windows-pe-userspace.jpg`; exact firmware is under `artifacts/v19-windows-trace/` and WinPE media under `artifacts/v18-official-winpe/winpe-media/`.

At shutdown, original boot_b was written from the verified backup and Fastboot reported OKAY. The final write was not independently read back before poweroff; prior restores were readback-verified. `fastboot oem poweroff` returned OKAY and the phone disappeared from both ADB/Fastboot. Its screen state was not independently observed. Original ESP contents remain in the verified tar and preserved filename suffixes; the tested WinPE files remain on ESP. No GPT, critical bootloader partition or userdata erase was performed.

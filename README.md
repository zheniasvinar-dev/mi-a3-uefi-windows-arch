# Renegade Project UEFI — Xiaomi Mi A3 (laurel_sprout / SM6125)

Development has resumed for a SimpleInit graphical boot menu and physical-key
input. See [GUI_BOOT_PROGRESS.md](GUI_BOOT_PROGRESS.md) for the new experiment;
the previously proven Windows PE/Linux milestones remain preserved separately.

A real experimental port based on `edk2-porting/edk2-msm`. The physical Xiaomi Mi A3 has booted Renegade EFI Shell, Linux ARM64 into diagnostic PID 1, and **Windows PE ARM64 10.0.19041.1 into a graphical command prompt**. The v19 phone photograph confirms the tracked USERSPACE marker and X:\windows\system32 prompt. Full installed Windows desktop and native phone-driver support remain untested.

The root `artifacts/boot-laurel_sprout.img` is the earlier v08 Shell test image; use explicit versioned directories for later experiments. It is an Android-header-v2 image. `artifacts/SM6125_UEFI.fd` is the raw firmware, not a boot partition image. Each hardware-tested version is preserved separately under `artifacts/v*/` with SHA256 checksums. Older versions include actual failed experiments and must not be treated as known-good firmware.

- [Hardware evidence](HARDWARE_ANALYSIS.md)
- [Build and validation](BUILD.md)
- [Controlled hardware tests](FLASH.md)
- [Tested recovery path](RECOVERY.md)
- [Component state](STATUS.md)
- [Windows boot progress](WINDOWS_BOOT_PROGRESS.md)
- [Linux handoff diagnostics](LINUX_BOOT_PROGRESS.md)
- [Known issues](KNOWN_ISSUES.md)

```sh
./build.sh                    # DEBUG, regular platform; no flash
./build.sh --incremental
./build.sh --incremental --ufs-experiment  # separate, opt-in storage experiment
./test.sh                     # host safety tests and structural image checks
./collect-logs.sh --serial DEVICE_SERIAL
```

Firmware source and all port changes are in `edk2-msm/`, branch `port/laurel-sprout-sm6125`. The workspace also holds private device backups, observed logs and reference sources. No changes to critical partitions, userdata or GPT are part of this workflow.

The tested v09 image uses the bootstrap RAM map. `artifacts/v10-upper-ram-UNTESTED/` retains its historical directory name, but that RAM map has now been hardware-tested and used by Linux. Later images are under v12–v16. Linux loading succeeded after reading its EFI image in 64-KiB pieces into a below-4-GiB buffer and passing that buffer to LoadImage. Physical keys, native Windows device support and full reservation validation remain work in progress. Component status refers to evidence, not expectations from a related Qualcomm phone.

Working Windows source tag: `mi-a3-winpe-arm64-working-v19` (`0236ff4`). The owner requested ending development and powering off after this result; see STATUS.md and FINAL_RESULT.md for the final phone and backup state.

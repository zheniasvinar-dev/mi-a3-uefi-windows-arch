# Current state — 2026-10-26

v21's SimpleInit menu, physical volume/Power navigation and tools screen were
confirmed by the owner. v20's allocator fault was symbolicated, reproduced with
UBSan, fixed and retested. v22 adds a volume-only Back chord and handles LVGL
keyboard dismissal. The owner confirmed keyboard dismissal, continued navigation
and Windows PE launch through the graphical menu.

Current work targets Windows USB/OTG. The v24 software audit fixes five reproduced
failure paths and passes 51 host tests, ten compiler configurations and 952 cases
in an ARM64 Linux VM; USB and normal GUI firmware build. See SOFTWARE_AUDIT.md.
USB_WINDOWS_PROGRESS.md retains the v23 firmware/WinPE deployment and recovery
host/keyboard baseline. Neither v23 nor v24 is hardware-tested. The phone
remains in root ADB recovery with original boot_b restored/readback-verified;
the owner is away. Original boot_a also matches its backup. No partition layout,
critical bootloader firmware or userdata erase was performed.

Windows PE ARM64 kernel and graphical CMD userspace are confirmed by the v19
phone photograph. The working tags, exact artifacts and limits are recorded in
FINAL_RESULT.md and STATUS.md. Shutdown and pending-stage descriptions below
are historical observations from earlier checkpoints, superseded by the current
state above; they are retained as the debugging record.

# Historical first-session save

# Saved session result — 2026-10-25

Development stopped at the owner’s request to conserve their remaining usage.

- Source branch: `port/laurel-sprout-sm6125`; firmware commit: `6a4784a`.
- Hardware confirmed: Renegade PrePi/DXE, readable console, EFI Shell, inherited UFS/ESP reads, Windows Boot Manager.
- Windows Boot Manager stops with `0xc0000017`: insufficient memory to create a ramdisk. No winload, kernel or desktop execution is confirmed.
- Hardware-demonstrated Windows Boot Manager image: `artifacts/v09-ufs/boot-laurel_sprout.img`.
- Latest expanded-RAM image: `artifacts/v10-upper-ram-UNTESTED/boot-laurel_sprout.img`; built and host-validated, never flashed or hardware-tested.
- The root artifact image is the earlier v08 Shell build. Use the explicitly versioned directories to distinguish revisions.
- 17 host tests passed; build logs, photos and validation reports remain in `logs/` and `artifacts/`.
- Firmware Git bundle: `artifacts/edk2-msm-laurel-sprout.bundle`. Dependency revisions: `source-revisions.txt`.
- Original boot_b was written back successfully through the serial-bound manifest and recovery reboot was requested. Final ADB readback was unavailable; do not treat Fastboot OKAY as independent verification. Earlier recovery restoration was readback-verified.
- Original boot_a, boot_b and other read-only backups remain in `backups/`. No critical partition, GPT or userdata writes were performed.

Next development step, if resumed: verify restored boot_b in recovery, then test v10 with the existing guarded procedure. The v10 RAM change is a candidate fix, not a proven solution to the Windows error.

Latest continuation: official Microsoft ARM64 WinPE build 19041 prepared and verified; 58 ESP media files staged, activated and readback-verified. Intermittent large ADB transfers required verified 8-MiB chunks. Old ESP preserved in a verified tar and .pre-codex-winpe19041 files. v18 is currently running with an intentional stop at ExitBootServices if reached. Linux v16 remains the last confirmed working OS payload.

v18 static Windows-logo observation led to v19. v19 removes the intentional handoff stop and whole-WIM preread; a green bottom strip marks an ExitBootServices notification and the callback returns. The owner was asked to observe for up to five minutes. Current source and artifacts are saved; do not claim Windows kernel execution without new evidence.

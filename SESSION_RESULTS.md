# Final current state

Development resumed on 2026-10-26. v21's SimpleInit menu, physical volume/Power
navigation and tools screen were confirmed by the owner. v20's allocator fault
was symbolicated, reproduced with UBSan, fixed and retested. The owner then
found a virtual-keyboard navigation trap; v22 adds a volume-only Back chord and
handles LVGL keyboard dismissal. It built, validated and booted; the owner
confirmed keyboard dismissal and navigation. WinPE launch from the GUI is the
current pending test. See GUI_BOOT_PROGRESS.md; the shutdown below
is the earlier v19 checkpoint.

Windows PE ARM64 kernel and graphical CMD userspace are confirmed by the v19 phone photograph. The working source tag, exact artifacts and scope are recorded in FINAL_RESULT.md and STATUS.md. The owner asked to finish and power off; original boot_b write and Fastboot poweroff both returned OKAY, and USB disappeared. Final boot_b readback/screen-state confirmation was not performed. All original backups remain available. No new development or tests are pending execution.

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

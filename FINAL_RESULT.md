# Final saved result

**Historical v19 checkpoint.** Development resumed on 2026-10-26: v21 now shows
the graphical SimpleInit menu with owner-confirmed volume/Power navigation and
tools entry. See GUI_BOOT_PROGRESS.md and STATUS.md for the active state.
The phone is currently running v22 menu firmware from boot_b, not powered off.

**Real Windows ARM64 boot on Xiaomi Mi A3 through Renegade Project UEFI is confirmed.** v19 reached Microsoft Windows PE 10.0.19041.1, ran the tracked startup script and displayed a graphical CMD prompt on the phone. The proof photograph and machine-readable observation are preserved with the artifact.

- Firmware: `artifacts/v19-windows-trace/boot-laurel_sprout.img` and `SM6125_UEFI.fd`.
- Firmware source: branch `port/laurel-sprout-sm6125`, working tag `mi-a3-winpe-arm64-working-v19`, commit `0236ff4`.
- Microsoft WinPE: `artifacts/v18-official-winpe/winpe-media/`; manifest `winpe-official-manifest.json` records publisher verification and file hashes.
- Windows evidence: `logs/photos/v19-windows-pe-userspace.jpg`, `logs/v19-windows-pe-working.json`.
- Linux: v16 boots diagnostic PID 1; separate working tag and exact payload preserved.
- Validation: 21 host tests passed; actual firmware builds, ACPI/image checks, flashes, failures and observations are retained.
- Recovery: original serial-bound boot backups and a complete verified original ESP archive remain in `backups/`; replaced ESP files also retain preservation suffixes.
- Shutdown: original boot_b write returned OKAY, then `fastboot oem poweroff` returned OKAY and the phone vanished from USB. Final boot_b readback and screen-off confirmation were not performed. Earlier boot restorations were independently readback-verified.

The owner asked to finish and power off. No new tests are pending execution. Native Windows UFS/USB/OTG/touch/GPU/power support, SMP count, stability duration and an installed desktop remain future work; the WinPE boot alone does not establish them. OTG was reported unavailable, with VBUS voltage unmeasured. Intermittent large ADB transfer corruption was detected and handled with per-chunk and final hashes.

See STATUS.md for current component states and WINDOWS_BOOT_PROGRESS.md for the evidence trail. Historical sections of the session documents describe earlier untested/failed revisions; this file and STATUS.md are the final checkpoint.

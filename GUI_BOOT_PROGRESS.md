# Mi A3 graphical boot menu

Development resumed at the owner's request on 2026-10-26. This extends the
existing Renegade port and its pinned SimpleInit/LVGL framework. A complete
recovery is not yet implemented.

## v20: integrated menu and physical-key experiment

- Source: `3053e2f3c9e31812ad4fcee4372bf145d2fcf958`.
- Build: `./build.sh --incremental --gui`.
- Image: `artifacts/v20-simpleinit/boot-laurel_sprout.img`.
- SHA256: `5c9c335bcb81568343881a1039fd4ce4f4d96e5ea7b5b8a90b999dec5f47c246`.
- Log: `logs/gui-build-v20.txt`; image/FV/ACPI validation passed. Both new
  module GUIDs were independently found in the uncompressed firmware volume.
- 22 host tests passed (`logs/gui-host-tests.txt`), including actual C SPMI
  observer transactions, APID selection, denied/timeout status, debounce,
  release-before-arming, one event per press and chord suppression.
- Checked Mi A3 identity, unlocked state, active slot b, battery and original
  boot_a/boot_b backup SHA256 values before guarded flash/reboot.
- Flash/reboot: `logs/v20-simpleinit-flash.json`,
  `logs/v20-simpleinit-reboot.txt`.
- Hardware result: synchronous exception in `LaurelMenu`, before the GUI.
  Photo `logs/photos/v20-simpleinit-exception.jpg`; symbolication in
  `logs/v20-simpleinit-symbolicated.txt`. Offset0x3b60 is `free`; the caller
  chain includes Lua `l_alloc`, `luaM_realloc_`, `luaH_resize`, `luaH_set`.
  Physical navigation and OS launches were not reached/verified.

The board app adapts SimpleInit's LGPL entry point and links the existing GUI,
boot, filesystem, assets and font libraries. v20 kept the original submodule;
v21 includes the tracked allocator fix below.
BDS launches this app only in GUI mode. The menu waits for input indefinitely.
Shell is built in; Windows PE and RAM-only Linux are listed only when their EFI
payload paths can be opened. Linux uses v16's command line, but its launch as a
menu UEFI boot option is a new, unverified path.

GUI mode keeps the v19 physical-LUN read wrapper (64 KiB, below-4-GiB buffers).
No ESP deployment, GPT edits, critical bootloader writes or userdata changes.

## Physical keys

Actual live FDT and matching kernel sources establish:

- Arbiter v5 revision0x50010000, EE0; core0x1c40000, cnfg0x1c0a000,
  observer0x3e00000. Corresponding MMU descriptors are added in GUI mode only.
- SID0 PM6125 PON@800+0x10: bit0 Power, bit1 Resin/VolumeDown, asserted high.
- SID0 PM6125 GPIO5@c400+0x10: bit0 VolumeUp, active low.
- APIDs are discovered from the hardware map, never copied from another SoC.
- Only one-byte observer READ commands. No PMIC/GPIO/rail/reset programming
  or interrupt ownership changes.
- VolumeUp/Down -> Up/Down, Power -> Enter. Release all keys before arming;
  three stable 20-ms samples; no repeat or chord action.
- Unknown revision, missing mapping, denied read or timeout rejects/stops input.

Source/license details:
`edk2-msm/GPLDrivers/Drivers/LaurelButtonsDxe/README.md`.

## v21: fix the observed SimpleInit allocator failure

- Firmware source: `8b4e77b798d964ab6a2e964731df810032dd1235`.
- SimpleInit fix: `6084494886c524263301097ffb3581cd633b8703` on local branch
  `port/laurel-sprout-allocator`; all existing licenses are retained.
- Image: `artifacts/v21-simpleinit-allocator/boot-laurel_sprout.img`.
- SHA256: `c6fe847f44822d0e8857ffec9c162058039337315dfecd7f89493bb8f12cf73f`.
- Build/ACPI/image validation passed; log `logs/gui-build-v21.txt`.
- 23 host tests passed, including actual allocator C compiled with LTO,
  AddressSanitizer and UBSan (`logs/gui-host-tests-v21.txt`). Running that same
  test against the old allocator reproduced NULL-pointer arithmetic UB and
  failed the overflow check (`logs/simpleinit-allocator-baseline-regression.txt`).
- Moved the NULL guard before container-pointer arithmetic in `free`; fixed
  missing overflow return, calloc multiplication overflow and realloc payload
  length/accounting that could copy private-header bytes past the user data.
- Added application/config/GUI-stage screen markers for the next failure.
- Guarded boot_b flash/reboot completed. The owner first reported the menu was
  good, then explicitly confirmed that volume-key selection and Power opened
  Enter Simple Init and its tools screen. Menu display, physical navigation and
  this tools entry are **Working within that observed scope**.
- Windows PE launch via Tools -> UEFI Boot Menu was requested but not reached:
  the owner accidentally opened the virtual keyboard and could not dismiss it
  using the available keys. The phone was returned to Fastboot for v22.

Build started at firmware commit16f86fe with the allocator edits already in
place. The allocator and its gitlink were committed while the build ran, without
changing source contents; the artifact record preserves this metadata detail.

## v22: keyboard dismissal and Back without OTG

The observed input trap is addressed by mapping both volume keys to Escape.
Partial release does not emit Up/Down, and all keys must be released before
another event. The actual C tests cover hold, partial release and rearming.
SimpleInit's keyboard handler now responds to LVGL CANCEL (hide key) and READY
(OK key), even without a focused text field. Firmware source `ac107a9`,
SimpleInit source `a22f214b`; 23 host tests pass. Firmware build, ACPI/image
validation and guarded boot_b flash/reboot passed. Image:
`artifacts/v22-simpleinit-back/boot-laurel_sprout.img`, SHA256
`8bd772d45c6c7ef0d9e05674b99830c5b61ab329fbd506c4681564b83db5eedc`.
The owner performed the requested keyboard-open/Back-chord test and confirmed
it worked. Keyboard dismissal and continued navigation are hardware-confirmed.
The owner subsequently launched Tools -> UEFI Boot Menu -> Windows PE ARM64 and
confirmed that the familiar WinPE console loaded ("все да гуд воно загрузилося").
This Windows PE launch path is hardware-confirmed. Linux launch from this GUI
has not received equivalent confirmation.

## Current checkpoint after v22

At the owner's request, work moved to Windows peripheral support, first USB/OTG.
Original boot_b has since been restored and independently SHA256-verified in
recovery. The phone currently has root ADB access in recovery. It is not running
v22 or v23. See USB_WINDOWS_PROGRESS.md for the built v23 USB experiment and
the staged diagnostic WinPE. Android/recovery GUI handoff remains deferred.

## Official documentation cross-check

Read the project's [Multiboot guide](https://github.com/edk2-porting/renegade-project.org/blob/master/en/multiboot.md)
and [Troubleshooting](https://renegade-project.tech/en/Troubleshooting).
They describe SimpleInit static configuration and existing Android/recovery
boot-image loading. The former's worked example targets Mi Mix2S, not SM6125;
its DTB model, IDs and partition names cannot be applied to this phone as-is.
The existing SimpleInit Android loader should be reused once Mi A3's payload,
DTB/DTBO selection, memory placement and A/B handoff have been verified.

## Recovery work remaining

Generic PSCI ResetSystem does not interpret SimpleInit's Qualcomm reset data.
Fastboot/poweroff entries are explicitly unverified. Android/recovery entries
are hidden while boot_b holds test UEFI. A verified Android boot-image handoff
or compatible separate recovery payload is required before offering them.

SimpleInit tools are accessible via Enter Simple Init. A full recovery needs
verified input, suitable filesystem access, backup/restore with readback, and
USB/ADB or another control path. This menu does not implement touch or OTG.
Known-working v16 Linux and v19 WinPE snapshots remain separately preserved.

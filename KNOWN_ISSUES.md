# Known issues and actual failures

## Current full Windows experiment

- Full Windows volume/ESP installation passed complete readback, but its kernel stops at INACCESSIBLE_BOOT_DEVICE (0x7B). Runtime UFS binding/init/DMA/filesystem access needs diagnosis; no desktop claim.
- v37 WinPE diagnostic is the temporary BCD default; the full Windows entry, native BCD copy and prior working WinPE WIM remain preserved.
- Native UFS ACPI v36 is build/host-tested; actual Windows StorUFS binding remains unproven.
- USB HC reset is fixed, but UEFI keyboard control transfers still fail through this hub.
- v34 Windows started USBXHCI/root hub/hub without a HID node. That test used Level IRQ; v36 uses recovery-verified Edge.
- The hub exposes vendor Ethernet and mass-storage interfaces even with only a keyboard attached.
- FT3518 decoder source/tests exist; full Windows KMDF driver and GENI/GPIO transports are not built.


## v29 GUI action / v30 correction

v29's USB menu action ran after normal boot handling destroyed LVGL. The owner
reported a transition into Windows, without confirmed USB input. The shared
menu's return path tried to rebuild its screen without `gui_pre_init`, and a
keyboard hotplug notification could touch the old LVGL input device. v30 keeps
explicitly flagged local USB actions in the active GUI, invalidates the screen
for redraw and closes keyboard notifications when the GUI actually exits.
57 host tests pass; the physical correction is awaiting observation. v28
remains the separate firmware checkpoint with confirmed USB power/preparation.


GUI continuation: v20 crashed in SimpleInit `free` called by Lua. v21 fixed
NULL-pointer arithmetic UB, allocation overflow and realloc copy sizes; the
owner confirmed the GUI and tools. Virtual-keyboard navigation could trap the
three-button input; v22 addresses this with Back (both volume buttons) and the
keyboard CANCEL/READY events. The owner confirmed that fix and Windows PE launch
through the GUI in hardware. Linux GUI launch, Android/recovery handoff, reset
targets, touch and Windows USB remain separate tests. See GUI_BOOT_PROGRESS.md
and USB_WINDOWS_PROGRESS.md for exact source and artifacts.

1. `fastboot boot` is unsupported by this ABL. Boot_b flashing with full verified backups is the tested alternative.
2. v01–v07 are diagnostic/failed historical images. Early full-screen artifacts hid the failure; v05 revealed PrePi/MMU progress; v07 captured `ASSERT [DxeCore] Page.c(168): End > Start`.
3. That assertion was caused by a pool/resource boundary mismatch. The initial 0x10000000 pool included reserved state/vector pages beyond the actual heap descriptor. Correcting the pool end to 0x8FF70000 produced the observed v08 Shell boot. A host regression check now covers this contract.
4. Logging before DXE constructors needed explicit initialization. Separately linked debug renderers also needed one shared cursor. Framebuffer base/pitch are now read from the actual SM6125 scanout; the observed values are 0x5C000000, 2880 bytes, 32 bpp.
5. The RAM mirror uses the live ramoops console layout and host-tested Reed-Solomon parity. Recovery did not export UEFI records after the v02 reset. Retention and bootloader/kernel behavior remain unresolved; this is not a working persistent-log channel.
6. Automatic PSCI reset into Fastboot is not confirmed. The entry-only probe's busy-loop delay is not calibrated and must not be taken as a reliable reset test. Physical Fastboot recovery worked.
7. The v09 bootstrap EFI map caused Windows Boot Manager error 0xc0000017. Later expanded-map builds reached Linux PID 1 and Windows PE kernel/userspace. Exhaustive memory testing and long-duration Windows stability remain unperformed.
8. The UFS experiment preserves ABL clocks/PHY and uses standard EDK2 UFSHCI. The v09 Windows Boot Manager launch confirms the inherited HCI read path, GPT and FAT/ESP access. Cold init, writes and expanded-RAM DMA behavior remain unverified. No unrelated Qualcomm BSP binary is silently enabled.
9. Physical volume/Power buttons work in UEFI GUI mode. This is a firmware input protocol, not a Windows button driver. Native Windows USB/touch and other peripheral support remain unverified.
10. EFI variables currently use emulated nonvolatile storage, so boot options do not provide proven persistence across reboot. ExitBootServices into Linux is now confirmed; Linux uses efi=noruntime, so Windows runtime transitions and full ACPI namespace compatibility remain unverified.
11. Compiler/linker warnings about RWX ELF LOAD segments are retained. PE/COFF and runtime memory attributes need further inspection before Windows claims.
12. Initial package installation also installed a newer Linux 7.1 kernel and updated GRUB through apt dependencies. The PC was not rebooted; firmware builds ran on the original 6.19 kernel. Both host kernel images remain present. Subsequent setup uses a constrained package-install command.

13. Direct filesystem LoadImage of the 32-MiB Debian EFI kernel stopped before StartImage. Reading it in 64-KiB requests into a below-4-GiB buffer, then using buffered LoadImage, reached the Linux kernel. Transfer-size and inherited DMA-address limitations have not yet been separated experimentally.
14. Stock Debian Linux panicked in arm_smccc_version_init after the TRNG SMC clobbered x6. A source-built kernel with the explicit arm_smccc.force_legacy diagnostic parameter progressed to init startup. This disables newer SMCCC TRNG/SoC-ID facilities and is not a secure-monitor repair.
15. The first minimal kernel omitted CONFIG_EFI_GENERIC_STUB_INITRD_CMDLINE_LOADER, so the external initrd= path was ignored and boot ended with No working init found. v16 enables the loader. CONFIG_PCI is also enabled because ACPICA installs a default PCI-config region handler even with no PCI root bus in the minimal DSDT; its omission produced AE_BAD_PARAMETER during region-handler installation.

16. Large ADB transfers intermittently changed a few bytes despite reporting success. Both default and uncompressed pushes were affected. Original ESP files were retained while checks failed; verified 8-MiB pieces and a final readback produced the correct WinPE WIM. The transport/kernel/hardware root cause is unresolved. File/partition transfer success alone is not treated as data integrity evidence.

17. v19 booted the Windows kernel and graphical WinPE CMD, confirmed by the owner photograph; v22 later booted WinPE from the graphical menu. Windows OTG input was unavailable and its VBUS voltage was not measured. Native Windows storage/input drivers and installed desktop remain unverified.

18. v23 adds guarded inherited USB host preparation, a gated PNP0D10 ACPI node and an ARM64 WinPE inventory app. It builds and passes host tests, but has not been flashed or executed on the phone. It requires inherited clocks/GDSC/PHY to be ready; cold initialization, SMMU/DMA state, runtime Type-C switching and Windows power management are unresolved. The normal Windows menu entry does not invoke USB preparation; the separate root-menu USB test entry does.

19. Recovery did switch to DFP/source/host and enumerate the owner's C0F4:01F5 USB keyboard. Repeated disconnects and error -71 also occurred there. This proves an available recovery host path, not a stable accessory connection or working Windows USB. Cable/hub/power/signal causes have not been separated.

20. The USB-diagnostic WIM is installed and remounted-hash-verified, but has not been booted. Its app starts standard Wpeinit and writes only X:\\laurel-usb-diag.log in volatile RAM; the log will not survive reset. No working remote Windows control or persistent diagnostic channel exists yet.

21. Recovery ADB previously became unauthorized/offline and returned Protocol error. A phone recovery reboot plus host ADB restart using ADB_LIBUSB=1 restored access. Neither the backend nor USB reset alone is established as the root cause or a universal fix. Current recovery has CONFIG_DEVMEM=n and CONFIG_DEBUG_FS=n, so raw clock/PHY inspection is unavailable through those interfaces.

22. Additional v24 tests reproduced and fixed repeat-preparation snapshot loss,
incomplete Type-C fault checks, lost cleanup state after PMIC disable failure,
and two ESP unmount omissions on transfer/cleanup errors. All51 host tests and
the ARM64 Linux VM pass. This does not establish physical USB operation.

23. Two isolated WinPE ARM64 TCG VM attempts did not reach diagnostic userspace;
the cause is unresolved. The first trace is a self-branch with an SMC caller,
the second PC0x200. The native WinPE diagnostic EXE therefore still lacks a
runtime-confirmed result. Linux VM tests execute actual firmware C with simulated
MMIO/PMIC and do not emulate this phone. See SOFTWARE_AUDIT.md.

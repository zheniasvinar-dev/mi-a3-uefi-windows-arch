# Known issues and actual failures

GUI continuation: v20 crashed in SimpleInit `free` called by Lua. v21 fixed
NULL-pointer arithmetic UB, allocation overflow and realloc copy sizes; the
owner confirmed the GUI and tools. Virtual-keyboard navigation could trap the
three-button input; v22 addresses this with Back (both volume buttons) and the
keyboard CANCEL/READY events. The owner confirmed that fix in hardware. GUI OS
launches, Android/recovery handoff, reset targets, touch and USB remain separate
tests. See GUI_BOOT_PROGRESS.md for exact source and artifacts.

1. `fastboot boot` is unsupported by this ABL. Boot_b flashing with full verified backups is the tested alternative.
2. v01–v07 are diagnostic/failed historical images. Early full-screen artifacts hid the failure; v05 revealed PrePi/MMU progress; v07 captured `ASSERT [DxeCore] Page.c(168): End > Start`.
3. That assertion was caused by a pool/resource boundary mismatch. The initial 0x10000000 pool included reserved state/vector pages beyond the actual heap descriptor. Correcting the pool end to 0x8FF70000 produced the observed v08 Shell boot. A host regression check now covers this contract.
4. Logging before DXE constructors needed explicit initialization. Separately linked debug renderers also needed one shared cursor. Framebuffer base/pitch are now read from the actual SM6125 scanout; the observed values are 0x5C000000, 2880 bytes, 32 bpp.
5. The RAM mirror uses the live ramoops console layout and host-tested Reed-Solomon parity. Recovery did not export UEFI records after the v02 reset. Retention and bootloader/kernel behavior remain unresolved; this is not a working persistent-log channel.
6. Automatic PSCI reset into Fastboot is not confirmed. The entry-only probe's busy-loop delay is not calibrated and must not be taken as a reliable reset test. Physical Fastboot recovery worked.
7. The tested v09 allocator/EFI map is a bootstrap map and Windows Boot Manager reports 0xc0000017. The expanded map has since reached Linux kernel execution. Windows boot beyond its earlier error is still unconfirmed.
8. The UFS experiment preserves ABL clocks/PHY and uses standard EDK2 UFSHCI. The v09 Windows Boot Manager launch confirms the inherited HCI read path, GPT and FAT/ESP access. Cold init, writes and expanded-RAM DMA behavior remain unverified. No unrelated Qualcomm BSP binary is silently enabled.
9. Physical buttons, USB host/device logging and native Windows device drivers are not implemented/tested yet.
10. EFI variables currently use emulated nonvolatile storage, so boot options do not provide proven persistence across reboot. ExitBootServices into Linux is now confirmed; Linux uses efi=noruntime, so Windows runtime transitions and full ACPI namespace compatibility remain unverified.
11. Compiler/linker warnings about RWX ELF LOAD segments are retained. PE/COFF and runtime memory attributes need further inspection before Windows claims.
12. Initial package installation also installed a newer Linux 7.1 kernel and updated GRUB through apt dependencies. The PC was not rebooted; firmware builds ran on the original 6.19 kernel. Both host kernel images remain present. Subsequent setup uses a constrained package-install command.

13. Direct filesystem LoadImage of the 32-MiB Debian EFI kernel stopped before StartImage. Reading it in 64-KiB requests into a below-4-GiB buffer, then using buffered LoadImage, reached the Linux kernel. Transfer-size and inherited DMA-address limitations have not yet been separated experimentally.
14. Stock Debian Linux panicked in arm_smccc_version_init after the TRNG SMC clobbered x6. A source-built kernel with the explicit arm_smccc.force_legacy diagnostic parameter progressed to init startup. This disables newer SMCCC TRNG/SoC-ID facilities and is not a secure-monitor repair.
15. The first minimal kernel omitted CONFIG_EFI_GENERIC_STUB_INITRD_CMDLINE_LOADER, so the external initrd= path was ignored and boot ended with No working init found. v16 enables the loader. CONFIG_PCI is also enabled because ACPICA installs a default PCI-config region handler even with no PCI root bus in the minimal DSDT; its omission produced AE_BAD_PARAMETER during region-handler installation.

16. Large ADB transfers intermittently changed a few bytes despite reporting success. Both default and uncompressed pushes were affected. Original ESP files were retained while checks failed; verified 8-MiB pieces and a final readback produced the correct WinPE WIM. The transport/kernel/hardware root cause is unresolved. File/partition transfer success alone is not treated as data integrity evidence.

17. v19 has now booted the Windows kernel and graphical WinPE CMD, confirmed by the owner photograph. Historical earlier failure descriptions remain for debugging. OTG input is unavailable, VBUS voltage is unmeasured, and native Windows storage/input drivers and installed desktop are still unverified. Development stopped at the owner’s request before automatic post-boot inventory or a measured stability run.

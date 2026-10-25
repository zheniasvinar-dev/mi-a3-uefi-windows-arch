# Known issues and actual failures

1. `fastboot boot` is unsupported by this ABL. Boot_b flashing with full verified backups is the tested alternative.
2. v01–v07 are diagnostic/failed historical images. Early full-screen artifacts hid the failure; v05 revealed PrePi/MMU progress; v07 captured `ASSERT [DxeCore] Page.c(168): End > Start`.
3. That assertion was caused by a pool/resource boundary mismatch. The initial 0x10000000 pool included reserved state/vector pages beyond the actual heap descriptor. Correcting the pool end to 0x8FF70000 produced the observed v08 Shell boot. A host regression check now covers this contract.
4. Logging before DXE constructors needed explicit initialization. Separately linked debug renderers also needed one shared cursor. Framebuffer base/pitch are now read from the actual SM6125 scanout; the observed values are 0x5C000000, 2880 bytes, 32 bpp.
5. The RAM mirror uses the live ramoops console layout and host-tested Reed-Solomon parity. Recovery did not export UEFI records after the v02 reset. Retention and bootloader/kernel behavior remain unresolved; this is not a working persistent-log channel.
6. Automatic PSCI reset into Fastboot is not confirmed. The entry-only probe's busy-loop delay is not calibrated and must not be taken as a reliable reset test. Physical Fastboot recovery worked.
7. The tested v09 allocator/EFI map is a bootstrap map and Windows Boot Manager reports 0xc0000017. A v10 expanded-map image is built and host-validated but remains hardware-untested; a successful boot is not claimed.
8. The UFS experiment preserves ABL clocks/PHY and uses standard EDK2 UFSHCI. The v09 Windows Boot Manager launch confirms the inherited HCI read path, GPT and FAT/ESP access. Cold init, writes and expanded-RAM DMA behavior remain unverified. No unrelated Qualcomm BSP binary is silently enabled.
9. Physical buttons, USB host/device logging and native Windows device drivers are not implemented/tested yet.
10. EFI variables currently use emulated nonvolatile storage, so boot options do not provide proven persistence across reboot. Runtime services, ACPI and ExitBootServices need targeted hardware checks.
11. Compiler/linker warnings about RWX ELF LOAD segments are retained. PE/COFF and runtime memory attributes need further inspection before Windows claims.
12. Initial package installation also installed a newer Linux 7.1 kernel and updated GRUB through apt dependencies. The PC was not rebooted; firmware builds ran on the original 6.19 kernel. Both host kernel images remain present. Subsequent setup uses a constrained package-install command.

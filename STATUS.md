# Component status

Evidence updated through v16: Linux PID 1 and heartbeat confirmed; Windows follow-up v17 is being prepared. Status words are deliberate: `Working` requires an actual hardware observation, while compiling a module is recorded separately.

| Component | Status | Evidence / limit |
| --- | --- | --- |
| Native Linux build environment | Working | Actual repeated builds; BaseTools tests pass |
| Renegade Mi A3 target | Builds successfully | Real DSC/FDF and platform libraries |
| Android test image | Builds successfully | Header v2/FV/checksum/DTB validation |
| ABL → BootShim | Working | Deliberate white-band entry test; later Shell boot |
| PrePi + MMU + HOB | Working | Readable v05/v07 photos |
| DXE Core → EFI application | Working | Owner observed `Shell>` after pool-boundary fix |
| Early display console | Working | Readable Renegade diagnostics, actual MDP registers |
| EFI Shell | Working | Owner explicitly confirmed command prompt in v08 |
| GOP protocol | Working | Readable Shell and Windows Boot Manager display |
| EFI memory map, bootstrap | Working | DXE/Shell boot; allocator pool corrected to resource boundary |
| Expanded RAM map | Hardware tested | v12 photo shows roughly 2.9 GiB free; full physical memory validation and OS handoff pending |
| Timer events | Working | v12 hardware photo captures timer event PASS |
| Runtime variable services | Hardware tested | v12 photo captures volatile roundtrip PASS; nonvolatile storage and OS runtime transition unverified |
| Runtime reset/PSCI reset | Investigating | Entry probe did not give confirmed automatic Fastboot reset |
| SMBIOS | Builds successfully | Renegade publisher + SM6125 CPU information; runtime inspection pending |
| RSDP/XSDT/FADT/DSDT/MADT/GTDT | Hardware tested | Linux uses MADT/GICv3 and GTDT; full namespace compatibility still under test |
| UFS inherited read path | Working | v09 loaded existing Windows Boot Manager from ESP; cold init/writes not verified |
| UFS cold clock/PHY initialization | Not started | Inherits ABL state only |
| GPT/FAT/Simple File System reads | Working | v09 Windows Boot Manager loaded from existing ESP |
| ESP on phone | Hardware tested | Existing Windows files read; separate Linux probe directories created in recovery and SHA256-verified |
| ESP from UEFI | Working | v09 Boot Manager is not embedded in firmware; loaded from ESP |
| Volume / Power keys in UEFI | Investigating | PMIC mapping sourced; no input driver tested |
| USB in UEFI | Not started | Controller resources sourced; ADB/Fastboot availability belongs to other firmware |
| Windows Boot Manager execution | Working | v09 photo shows Windows Boot Manager, error 0xc0000017 |
| winload.efi | Not started | No execution evidence |
| Windows kernel | Not started | No execution evidence |
| Windows desktop | Not started | No execution evidence |
| ExitBootServices into Linux | Working | v14/v15 photos show actual Linux kernel execution |
| Linux kernel core | Working | v16 boots into RAM-only PID 1 on one CPU |
| Linux PID 1 | Working | Owner confirms recurring ALIVE with uptime/memory; exact uptime not recorded |

No Windows driver is labeled compatible based solely on another Qualcomm SoC.

The original boot_b restoration was independently verified in recovery on resumption and before each Linux payload deployment. The latest active boot_b currently contains the v16 test image; original backups remain in `backups/`. No critical partition or GPT writes occurred. The owner explicitly authorized partition-layout changes during the resumed session, but none were needed.

Linux images are loaded via the same Renegade port. The unmodified Debian EFI kernel reached an actual kernel panic; the buffered image-loading path therefore passed EFI handoff. Its panic instruction was identified in the exact downloaded kernel at file offset 0x16BE1A8: `ldr w2,[x6,#0xb44]`, after a TRNG SMC at 0x16BE178, with x6 unexpectedly zero on the photographed register dump. An opt-in legacy SMCCC 1.0 kernel patch bypassed that failure. It is a diagnostic OS compatibility workaround; the secure monitor itself was not changed.

v16 Linux runs its diagnostic initramfs PID 1 and repeatedly reports ALIVE. Native phone peripherals, SMP and EFI runtime transitions are not implied by that result. Firmware source tag: `mi-a3-linux-initramfs-working-v16`.

Current test is v18 with the verified official ARM64 WinPE files. Its complete 58-file deployment passed readback, and original ESP/boot backups are intact. The original WIM also passed host integrity verification. Active boot_b contains the v18 diagnostic image; owner screen feedback is still required to establish Windows execution beyond the prior Boot Manager result.

v18 showed a static Windows logo with no reported ExitBootServices marker. v19 continuing trace is now flashed and running, with owner observation pending. Windows kernel execution remains unconfirmed; five minutes is a test observation cutoff, not a known normal boot duration.

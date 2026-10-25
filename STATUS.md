# Component status

Evidence updated after the v09 hardware test; v10 built but hardware-untested. Status words are deliberate: `Working` requires an actual hardware observation, while compiling a module is recorded separately.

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
| Expanded RAM map | Builds successfully | v10: 3,193,106,432 conventional bytes; host-validated, hardware-untested |
| Timer events | Implemented | Diagnostic exists; individual PASS output not captured |
| Runtime variable services | Implemented | Volatile test exists; nonvolatile variables are emulated |
| Runtime reset/PSCI reset | Investigating | Entry probe did not give confirmed automatic Fastboot reset |
| SMBIOS | Builds successfully | Renegade publisher + SM6125 CPU information; runtime inspection pending |
| RSDP/XSDT/FADT/DSDT/MADT/GTDT | Builds successfully | Core tables host-validated against live CPU/GIC/timer resources |
| UFS inherited read path | Working | v09 loaded existing Windows Boot Manager from ESP; cold init/writes not verified |
| UFS cold clock/PHY initialization | Not started | Inherits ABL state only |
| GPT/FAT/Simple File System reads | Working | v09 Windows Boot Manager loaded from existing ESP |
| ESP on phone | Hardware tested | Read-only access in recovery; ARM64 bootmgfw/BOOTAA64 verified |
| ESP from UEFI | Working | v09 Boot Manager is not embedded in firmware; loaded from ESP |
| Volume / Power keys in UEFI | Investigating | PMIC mapping sourced; no input driver tested |
| USB in UEFI | Not started | Controller resources sourced; ADB/Fastboot availability belongs to other firmware |
| Windows Boot Manager execution | Working | v09 photo shows Windows Boot Manager, error 0xc0000017 |
| winload.efi | Not started | No execution evidence |
| Windows kernel | Not started | No execution evidence |
| Windows desktop | Not started | No execution evidence |

No Windows driver is labeled compatible based solely on another Qualcomm SoC.

At the owner’s request, development was wrapped up before the v10 hardware test. Original boot_b was written back from the verified manifest (Fastboot OKAY), then recovery was requested. ADB was unavailable for the final readback, so final restoration integrity is not independently confirmed. See `logs/final-restore.json`. An earlier restore was fully readback-verified.

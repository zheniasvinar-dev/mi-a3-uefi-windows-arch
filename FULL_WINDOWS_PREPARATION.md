# Full Windows preparation — 2026-10-26

Status: **Full Windows volume/EFI/BCD verified; installed kernel stops at 0x7B**.
Windows PE userspace already runs on this physical phone. Installed Windows and
Explorer desktop have not been demonstrated. Current hardware work prioritizes
the first installed Windows boot, with native UFS and corrected USB interrupts.

## Prepared media

An official Microsoft Windows 10 Pro ARM64 22H2 image, build19045.3803,
English (United States), is prepared on the PC. This is a test candidate based
on the19041 servicing family already booted in WinPE, not a promise that every
Mi A3 device will work. The image is unmodified: no activation changes, third
party driver pack, or removed system components. A Windows license is not
provided by downloading this media. Windows 10 standard support ended on
2025-10-14; this is an experimental boot target.

`edk2-msm/scripts/prepare-full-windows.py` downloads the Microsoft catalog,
selects ARM64 Professional, checks the exact ESD size and SHA1 from that catalog,
exports ESD image6 into a single-image LZX WIM, verifies WIM integrity, and
checks ARM64 PE headers and Microsoft Authenticode/timestamps for bootmgfw.efi,
winload.efi and ntoskrnl.exe. It has no ADB/Fastboot or physical-disk operations.
The trusted root bundle comes from the earlier official WinPE preparation.

| File / verification | Result |
| --- | --- |
| Microsoft catalog | `https://go.microsoft.com/fwlink/?LinkId=841361` |
| ESD bytes | 3,661,354,203 |
| Catalog ESD SHA1 | `21d0723b6c8e8be77e332aa44c77c9463ab66d6a` |
| ESD SHA256 | `5b6558689ddcced1ef5653e146f6fd8cb6dd193078beca4867b979dedd85b2c9` |
| Output | `artifacts/windows-full/install.wim`, image1 |
| WIM bytes | 4,271,158,817 |
| WIM SHA256 | `ef3b15edf5441e1c3b1980c01168463e07099b2318068547b0a762228a96e41c` |
| WIM resource integrity | PASS |
| Three ARM64 boot-file headers/signatures | PASS |

The authenticated HTTPS catalog publishes a legacy HTTP CDN URL. HTTPS aliases
failed certificate/transport checks; certificate verification was not disabled.
The download was accepted only after matching catalog size and SHA1, followed by
WIM integrity checks and Microsoft PE signature verification. SHA256 records
are retained locally. Evidence: `sources/windows-full/acquisition.json`,
`artifacts/windows-full/manifest.json`, `pe-validation.json` and signature logs.

To reproduce into a new output directory:

```sh
python3 edk2-msm/scripts/prepare-full-windows.py \
  --output artifacts/windows-full-new
```

## Host NTFS volume and EFI staging

`prepare-windows-volume.py` applied image1 to a newly created host regular file
through a verified loop device, using 4096-byte NTFS sectors/clusters and the
actual existing win geometry. Windows ACLs/hardlinks were preserved with
wimlib strict ACL checks. Applied bootmgfw.efi, winload.efi and ntoskrnl.exe
match the verified WIM hashes. No phone block write was performed.

- Raw image: `artifacts/windows-full-volume/windows-ntfs.img`,25,769,807,872bytes.
- Raw SHA256: `4e1cd3913f6b7c310f8ea6f372e6bbe2afbf939070ff65615cd666f311c85b89`.
- Sparse image: `windows-ntfs.explicit-zero.sparse.img`,9,791,782,908bytes.
- Sparse SHA256: `943155d4a94a1de79b10d9f5af671b7d7293edd8d593938b20e881f1c2ba08a4`.
- Sparse parser verified the complete expanded SHA256 and chunk bounds. All
  ranges are RAW or FILL; no DONT_CARE range is relied on for zeroing.
- A separate simg2img roundtrip was interrupted before its hash completed;
  that additional independent check is not reported as PASS.

The actual phone uses4Kn UFS. Its win partition is sda17, firstLBA7161850,
GUID6326bfc3-950d-43cc-8aa5-7d50fe4de05f, under diskGUID
00a8f150-8c8a-821e-6f6a-27dc41ae86ce. Primary GPT/header/entry CRCs were checked
and raw GPT captured read-only. GPT and userdata remain unchanged.

`prepare-full-windows-bcd.py` creates a GPT-bound native OS entry while
preserving the original WinPE object unchanged. A separate parser validated
the qualified-device wire blob. Boot Manager validation is still untested.
`prepare-full-windows-boot.py` stages matching EFI files/fonts/resources and
fallback BOOTAA64.EFI in `artifacts/windows-full-esp/esp-files`. The staged kit
has now been installed and remount-verified on ESP. Existing WinPE is not deleted.
The staged BCD defaults to full Windows and retains WinPE in its10-second menu.

## Original win backup

The first full source SHA256 was captured before any Windows writes:
`0ba60af50a7c555118980d34902cede08b96466fccec800cf45f498ae2b0374e`.
The owner-requested shutdown interrupted its gzip stream. It is explicitly
marked unusable for restoration. `recover-partial-win-backup.py` recovered a
22,682,796,032-byte raw prefix; `complete-win-backup.py` read the remaining
3,087,011,840 bytes in recovery. The complete raw backup now matches the
original source SHA256 and is VERIFIED in
`backups/win-before-full-windows-resumed/manifest.json`. The original incomplete
gzip archive remains preserved and is not itself a usable restore image.

## Native Windows storage requirement

UEFI inherited UFS reads and WinPE RAM-disk boot are proven. Native Windows UFS
is not yet proven. v32 adds a separate opt-in ACPI experiment, disabled in the
v34 USB test. It uses HCI0x04804000/0x3000 and **SPI356 (0x164), GSIV388**;
recovery independently reports Edge at hwirq388. The earlier text 'SPI164'
was a hexadecimal/decimal transcription error and must not be used.

The experiment uses standard property-device IDPRP0001 with compatible
qcom,ufshc and generic class01/09/01. The inbox ARM64 storufs.inf has a generic
ACPI\CC_010901 match. Actual Windows binding is untested. It deliberately
avoids Qualcomm's8996-specific QCOM24A5 INF settings. PNP0D40 is SDHCI, not UFS.
EBS publication confirms inherited HCE/device-presence bits; it does not prove
Windows DMA, clocks/PHY cold initialization or SMMU compatibility.

The full applied image's SYSTEM hive already has storufs Start=0. No registry
hack or unrelated SoC driver pack was injected. Installing a complete OS still
requires native storage and boot verification; no Explorer desktop is claimed.

Primary references: [StorUFS](https://learn.microsoft.com/en-us/windows-hardware/drivers/storage/storufs-feature-support),
[BCDBoot](https://learn.microsoft.com/en-us/windows-hardware/manufacture/desktop/bcdboot-command-line-options-techref-di?view=windows-11),
[ARM64 driver requirements](https://learn.microsoft.com/en-us/windows/arm/iso).

## Attended installation started 2026-10-27

Original win backup is now VERIFIED at
backups/win-before-full-windows-resumed/manifest.json. The complete raw image
matches the independently recorded original source SHA256. The prior incomplete
gzip archive remains preserved. deploy-full-windows.py rehashed the complete
backup and new sparse image, revalidated recovery identity/GPT/partition bounds,
and completed all 76 Fastboot win-only chunks in 1226.143 seconds. No erase,
GPT write, resize or userdata
change command is used. Successful transfer alone will not mark installation
verified: full recovery readback must match4e1cd391...c85b89 before boot files
are installed. The new ESP installer stages/hashes files, keeps original boot
files and the working WinPE WIM, and activates BCD last. It passed simulated
corruption, lost mount acknowledgement and interrupted activation tests.

## Installation verified 2026-10-27

Recovery ADB was restored after a recovery reboot. The complete installed win
volume SHA256 matches the prepared raw image, not merely sparse-transfer
acknowledgements. Direct `sha256sum /dev/block/by-name/win` with temporary
16-MiB read-ahead completed in 51.59 seconds; the original read-ahead value0
was restored. An earlier dd-to-pipe verification was deliberately interrupted
for performance and was never accepted as a complete result.

`install-windows-boot-files.py` backed up the existing Boot tree and fallback,
staged/hashed every replacement, activated BCD last, remounted ESP read-only,
and verified all installed files, retained original loader/BCD copies and the
unchanged working WinPE WIM. The journal state is
WINDOWS_VOLUME_AND_BOOT_FILES_VERIFIED. v36 was subsequently flashed only to
boot_b and the phone rebooted. Its default entry is Windows10Pro ARM64+USB.
The first native Windows boot is awaiting the owner's observation; neither
desktop operation nor native storage/input is claimed yet.

Evidence: `logs/full-windows-installed-readback.txt`,
`logs/full-windows-readback-io-tuning.json`,
`logs/full-windows-boot-files-install.txt`,
`backups/esp-installed-full-windows/manifest.json`,
`logs/v36-hardware-flash.json` and `logs/full-windows-install-journal.json`.

## First boot and storage diagnosis

The owner supplied a photograph of the installed Windows kernel's
INACCESSIBLE_BOOT_DEVICE stop screen. This establishes execution beyond
Boot Manager/winload, but not native UFS disk access or a desktop. The native
SYSTEM hive already has storufs Start0, no StartOverride, and an ACPI class
CC_010901 driver-database association; those host facts do not prove runtime
binding. The actual controller/node status is the next required evidence.

v37 updates only the WinPE diagnostic executable/startup in the existing
verified ARM64 WIM. It enumerates PnP service/problem status, bounded actual
hardware/compatible IDs and read-only PhysicalDrive geometry/first sectors.
The WIM passed integrity and remounted phone SHA256 verification; the previous
working WIM is retained as sources/boot.wim.pre-v37-storage-diag.

select-windows-boot.py changes only the Boot Manager default element; host
roundtrip checks preserve all other hive values. Its phone transaction checks
root recovery, original boot_b, GPT/ESP geometry, current source hash, RAM and
staged hashes, retained BCD and remounted readback. The native BCD is retained
as EFI/Microsoft/Boot/BCD.pre-v37-storage; both OS entries remain. The current
temporary default is WinPE. Firmware is still the exact v36 image, so this
test changes the booted OS image while retaining the same UFS ACPI/handoff.
The installed Windows volume has not been rewritten during diagnosis.

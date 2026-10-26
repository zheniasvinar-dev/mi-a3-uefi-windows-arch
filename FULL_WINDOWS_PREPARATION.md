# Full Windows preparation — 2026-10-26

Status: **Implemented / host verified; phone deployment Not started**.
Windows PE userspace already runs on this physical phone. Installed Windows and
Explorer desktop have not been demonstrated. Current hardware work prioritizes
USB power and keyboard operation in the UEFI menu.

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

## Remaining deployment requirements

The existing phone already has an ESP and a partition named `win`.
Fastboot reported `win` size0x600001000 (24GiB +4KiB). Its previous contents,
sector size, filesystem health and recoverable backup remain to be checked
read-only in recovery. Existing Android/userdata and GPT have been preserved.
The prepared WIM is about4GiB compressed; logical uncompressed image size is
15,697,592,224 bytes. Available runtime/update space still needs evaluation. The WIM alone is below
the FAT32 single-file limit, but it cannot coexist with the current WinPE files
on the existing roughly4GiB ESP. Deployment needs separate staging or host-side
application after storage identity and backup checks; do not overwrite WinPE
to make room.

UEFI UFS reads and Windows RAM-disk boot are proven. **Native Windows UFS is
unverified**, and the current minimal DSDT does not expose a tested UFS device.
The ARM64 inbox `storufs.inf` matches generic ACPI class `CC_010901`; its
Qualcomm QCOM24A5 match explicitly describes8996 and is not evidence of6125
support. Actual Mi A3 UFS MMIO is0x04804000/0x3000, DT SPI164; IRQ trigger,
PHY/clocks, DMA/SMMU and Windows binding must be resolved before installed-OS
boot can be claimed. Reference: extracted official INF at
`sources/winpe-official/native-driver-reference/storufs-readable.txt`.

Deployment must preserve the currently working WinPE boot path and ESP backup,
inspect/backup the target `win` contents, and establish a usable native storage
path. Applying a WIM alone does not complete installation: the boot files/BCD
must identify the applied Windows volume. No format, WIM apply, BCDBoot write,
partition change or installed Windows launch has been performed in this phase.

Primary references: [Microsoft servicing family](https://support.microsoft.com/en-us/servicing/os/windows-10/2022/06/kb5015684-featured-update-to-windows-10-version-22h2-by-using-an-enablement-package),
[BCDBoot](https://learn.microsoft.com/en-us/windows-hardware/manufacture/desktop/bcdboot-command-line-options-techref-di?view=windows-11),
[ARM64 ISO driver requirements](https://learn.microsoft.com/en-us/windows/arm/iso).

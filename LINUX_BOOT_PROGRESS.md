# Linux via Renegade UEFI — diagnostic bring-up

This test was requested by the owner during continued Windows bring-up. It uses the same Renegade SM6125 port and verified ACPI CPU/GIC/timer resources. It does not establish full Linux support for the phone’s peripheral devices.

## Payload

The EFI-stub kernel was downloaded from the [official Debian ARM64 installer](https://deb.debian.org/debian/dists/bookworm/main/installer-arm64/current/images/netboot/debian-installer/arm64/linux) and matched the corresponding installer `SHA256SUMS` over HTTPS. Observed version: `6.1.0-50-arm64`, Debian `6.1.176-1`. SHA256: `84b9c190bb4589c4a9527e3191fec051f9f115e88f0a3e8afae96ba0dfb4dfef`; CRC32: `7583BF67`.

An original, statically cross-compiled AArch64 PID 1 in `edk2-msm/tools/LinuxProbe/init.c` prints kernel version, EFI/ACPI availability, memory and an uptime heartbeat. It mounts only devtmpfs, proc and sysfs. Its initramfs does not open phone block devices. A visible `[LAUREL LINUX USERSPACE] PID=1` is required to confirm userspace execution.

The first configuration uses `acpi=force maxcpus=1 efi=debug,noruntime earlycon=efifb keep_bootcon console=tty0`. This isolates the core UEFI/ACPI handoff using verified resources; it does not use an unvalidated Device Tree from another phone. Full SMP, native display, UFS and USB drivers inside Linux are separate future tests.

## Reproduction

From this workspace root, after obtaining the kernel and its official installer checksum manifest:

```sh
python3 edk2-msm/scripts/prepare-linux-probe.py \
  --kernel sources/linux-efi/linux.efi \
  --checksums sources/linux-efi/SHA256SUMS \
  --output artifacts/linux-payload
./build.sh --incremental --linux-probe
```

While original boot_b is restored and root ADB is available in recovery:

```sh
python3 edk2-msm/scripts/deploy-linux-probe.py \
  --serial DEVICE_SERIAL --manifest backups/manifest.json \
  --payload artifacts/linux-payload
```

Deployment requires the enrolled Mi A3, valid original backups and matching on-device boot_b readback. It creates only a new `\EFI\LaurelLinux` directory, refuses an existing destination and checks both copied files by device SHA256. The initial deployment succeeded; see `logs/linux-payload-deployment.json`. No partition-layout changes were made. The existing Windows boot files remain present.

Flash the explicitly chosen `artifacts/linux-probe/boot-laurel_sprout.img` through the guarded boot_b procedure in FLASH.md. This mode launches Linux directly instead of the normal Windows boot search. Kernel/initramfs files on ESP can be removed later from recovery by targeting only this dedicated directory; do not format ESP.

## Actual tests

| Revision | Observation | Conclusion |
| --- | --- | --- |
| v12 | Hardware photo shows EFI table, LoadedImage, MemoryMap, variable roundtrip, timer, GOP and RSDP PASS; text from two output cursors overlaps | Core diagnostics execute; no Linux execution evidence |
| v13 | Owner reports final line `Linux LoadImage entering` | Stops inside EFI LoadImage, before StartImage/EFI stub |
| v14 | 64-KiB reads and buffered LoadImage reached Debian 6.1.0-50-arm64; photographed panic in arm_smccc_version_init | Linux kernel execution and EFI handoff confirmed |
| v15 | Source-built 6.1.176 with arm_smccc.force_legacy reaches GICv3/timer/memory setup and init startup; No working init found | Previous SMCCC panic bypassed; userspace not yet running |
| v16 | EFI command-line initrd loader and ACPICA PCI-config support enabled; owner confirms recurring LAUREL LINUX ALIVE with uptime/memory | Kernel and diagnostic PID 1 Working on one CPU |

20 host tests pass, including ESP deployment refusal checks for corrupt payloads, missing backups and mismatched boot readback. Those results do not establish kernel execution.

## Legacy SMCCC compatibility kernel

The v14 panic matches the exact downloaded kernel instruction at file offset 0x16BE1A8 (`ldr w2,[x6,#0xb44]`). The same function computes x6 before executing the TRNG SMC at 0x16BE178 and expects that register to survive. The photographed x6 value was zero. Source/disassembly evidence is saved under `sources/linux-efi/psci-reference/` and `logs/photos/v14-linux-panic-*`.

The diagnostic patch in `edk2-msm/tools/LinuxProbe/patches/` adds an opt-in `arm_smccc.force_legacy` early parameter. It retains legacy PSCI calls while disabling SMCCC >=1.1 probing; it changes no secure-monitor firmware. This got the source-built kernel past that panic. Full modern SMCCC compatibility and SMP remain separate tasks.

The Linux 6.1.176 source archive was obtained from kernel.org and matched its release checksum manifest: SHA256 `aa19772dba40e9737356c00d0671cdedbe26cc895eff062868f0a1f688ae44f6`. Kernel configuration, patch digest, image digest and source URL are recorded in each build manifest.

```sh
bash edk2-msm/scripts/build-linux-probe-kernel.sh \
  sources/linux-efi/linux-6.1.176 artifacts/linux-kernel-legacy
python3 edk2-msm/scripts/prepare-linux-probe.py \
  --kernel artifacts/linux-kernel-legacy/Image \
  --built-kernel-manifest artifacts/linux-kernel-legacy/build-manifest.json \
  --output artifacts/linux-payload-initrd
python3 edk2-msm/scripts/deploy-linux-probe.py \
  --serial DEVICE_SERIAL --manifest backups/manifest.json \
  --payload artifacts/linux-payload-initrd --revision legacy-initrd
./build.sh --incremental --linux-probe
```

The current launcher targets `\EFI\LaurelLinux\legacy-initrd`; the original Debian payload and v15 compatibility payload remain in separate directories. Deployer refuses existing destinations, so repeating an installation requires review of existing files rather than silently replacing them. v15/v16 archives contain their exact Linux payloads/configuration as well as firmware.

The owner confirmed v16 running userspace and recalls approximately 2 GiB free. An exact uptime/memory line and a userspace photo were not captured. This is a minimal RAM-only diagnostic environment, with no desktop or interactive shell claim. v16 remains archived independently of later Windows tests.

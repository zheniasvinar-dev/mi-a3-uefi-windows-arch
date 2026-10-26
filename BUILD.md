# Building the Mi A3 port

`./build.sh --incremental --gui` builds the SimpleInit menu and Mi A3 physical
key experiment into `artifacts/gui/`. It is mutually exclusive with automatic
Linux and Windows probe modes. See GUI_BOOT_PROGRESS.md for versioned images,
input sources and actual hardware status.

The GUI allocator fix is preserved in `artifacts/simpleinit-laurel-allocator.bundle`
as well as the local SimpleInit submodule. Keep that bundle beside the workspace
when restoring sources: `edk2-msm/scripts/init-sources.sh` imports its exact commit
before submodule checkout. `LAUREL_SIMPLEINIT_BUNDLE` can select another local
copy. The fix has not been pushed to upstream GitHub.

Run commands from this workspace root. The build wrapper delegates to Renegade's actual `edk2-msm/build.sh`, target `laurel_sprout`; it does not replace EDK2 with a separate firmware project.

## Environment used

Kali Linux x86_64, running kernel `6.19.14+kali-amd64`; native Linux, no WSL required. Git 2.53, Python 3.14, LLVM 21 and GNU AArch64 binutils/GCC are available. EDK2 and its submodules are pinned by Git.

```sh
edk2-msm/scripts/setup-env.sh                # check only
edk2-msm/scripts/setup-env.sh --install      # Debian/Kali package installation
edk2-msm/scripts/init-sources.sh             # pinned required submodules
./build.sh
```

The actual configuration is `edk2-msm/Platform/Xiaomi/sm6125/laurel_sprout.dsc`; its SoC configuration and FDF are under `Platform/Qualcomm/sm6125`. Silicon libraries and core ACPI sources are under `Silicon/Qualcomm/sm6125`.

## Host compiler compatibility

The pinned BaseTools PCCTS code predates the GCC C23 default. `scripts/host-cc` uses host GCC 15 with `-std=gnu11`. This is used only for host tools. SimpleInit's generated binary rootfs object must use AArch64 GCC: setting a global host `CC` produced an actual x86-64 object/linker failure during development. The wrapper unsets `CC`/`CXX` and passes separate host compiler variables to BaseTools.

`CLANG38` is the EDK2 toolchain tag; the installed compiler is LLVM 21. `CLANG38_BIN` defaults to `/usr/lib/llvm-21/bin/`, which also provides llvm-ar. `BUILD_JOBS` defaults to 4. Full linker warnings and failures are retained in `logs/build-*.txt`.

## Build modes and packaging

```sh
./build.sh --incremental
./build.sh --release
./build.sh --incremental --ufs-experiment
./build.sh --incremental --gui
./build.sh --incremental --usb-experiment
edk2-msm/scripts/package-image.sh DEBUG  # repackage an existing firmware build
```

Regular builds go to `artifacts/`; the UFS experiment goes to `artifacts/ufs-experiment/`, with its own build directory. Incremental builds reuse the generated SimpleInit rootfs; run a full `./build.sh` after changing that rootfs.

GUI builds use `artifacts/gui/`; USB builds use `artifacts/usb-experiment/`.
The latter enables GUI/input/UFS and the opt-in USB handoff plus gated ACPI node.
It is mutually exclusive with automatic Linux/Windows probe modes. v23 compiled
and validated; it is not hardware-tested. The normal GUI build was separately
rebuilt after USB changes and passed with the USB node absent.

BootShim copies the 8 MiB FD to 0x90000000. Packaging uses the observed v2 header, page size 4096 and captured device-compatible DTB set. `tools/mkbootimg.py` is the upstream Android image generator already included in Renegade. Gzip packaging is deterministic except for firmware build contents.

## Validation

```sh
./test.sh
python3 edk2-msm/scripts/validate-memory-map.py
python3 edk2-msm/scripts/validate-acpi.py artifacts/workspace/Build/laurel_sprout/DEBUG_CLANG38
python3 edk2-msm/scripts/laurelctl.py validate artifacts/boot-laurel_sprout.img
```

Checks cover header fields, boot SHA-1 ID, gzip bounds, ARM64 magic, BootShim address/size, FV length/checksum, DTBs, resource/allocator boundaries and ACPI CPU/GIC/timer resources. Host unit tests compile the real scanout-detection and RAM-log ECC C routines, and test refusal paths in the hardware writer. Host checks never establish hardware functionality.

Raw `.fd`, boot image, validation JSON and SHA256SUMS are generated. EDK2 debug symbols/maps stay under `artifacts/workspace/Build/laurel_sprout/DEBUG_CLANG38/`.

## Licenses and reference material

Renegade's license notices and its GPLDrivers/SimpleInit licenses remain in their source trees. No Mu-Qcom UEFI implementation or third-party device binary bundle is substituted for Renegade. Captured firmware and Windows files are private device-derived inputs, not a redistributable driver package. The captured compatibility DTBs require the corresponding kernel license/source provenance before redistribution; they are not relabeled BSD.

## Windows handoff diagnostic

`./build.sh --incremental --ufs-experiment --boot-diagnostic` writes a separate build under `artifacts/boot-diagnostic/`. It reads the existing WIM without writing storage, then intentionally stops if ExitBootServices is requested. This image cannot complete an OS boot by design. A normal build omits this option.

To inspect a privately copied BCD hive without changing it, use `.venv/bin/python edk2-msm/scripts/inspect-bcd.py sources/windows-existing/BCD`. The optional `python-registry` package is installed only in the workspace virtual environment. Unknown binary device structures are retained as hex.

## Source-built Linux diagnostic kernel

See LINUX_BOOT_PROGRESS.md for the exact Linux source checksum, configuration, opt-in SMCCC patch, payload preparation and guarded ESP deployment. The kernel builder needs the existing AArch64 GCC/binutils, host gcc-15, flex/bison, bc and kernel host development libraries. This is an OS payload launched by Renegade, not a replacement firmware project.

The Windows handoff diagnostic also enables a Mi A3 inherited-storage read compatibility path: whole-LUN reads use 64-KiB chunks and below-4-GiB buffers. This is separate from the verified v16 Linux image. Twenty-one host tests pass, including actual C read-wrapper copy/error cases.

The latest suite has 51 passing tests, including real C/EDK2 ABI key/allocator/
USB/PMIC checks, sanitizers, ARM64 user-mode emulation, AML execution and WinPE
update fault injection. The test log is `logs/deep-audit-host-tests.txt`;
these results do not validate physical Windows USB. See SOFTWARE_AUDIT.md.

## Official Windows PE preparation

`python3 edk2-msm/scripts/prepare-winpe-official.py --cache sources/winpe-official --output artifacts/winpe-official-media` downloads/verifies the Microsoft ADK 2004 ARM64 payloads, extracts MSI/CAB contents without running Windows installers, adds the tracked startup script and verifies WIM resources and ARM64 executables. Host dependencies are 7z, cabextract, msiinfo, osslsigncode, OpenSSL and wimlib-imagex.

Deployment uses `deploy-winpe-official.py`, a serial-bound boot manifest, a verified full ESP tar backup and its manifest, and a separate journal. Large files have a chunked transfer fallback with per-chunk and final hashes. See the saved deployment report for the actual successful invocation/result. This writes files on the existing ESP; it does not repartition the phone.

## Continuing Windows handoff trace

`./build.sh --incremental --boot-trace` enables inherited UFS and writes a separate image under `artifacts/boot-trace/`. Unlike `--boot-diagnostic`, its ExitBootServices callback returns: a green strip marks notification, with no intentional stop or full-WIM preread. The callback uses a previously captured framebuffer and performs no firmware-service calls at the handoff boundary. Linux probe and Windows trace modes are mutually exclusive.

## Native ARM64 WinPE USB diagnostics

Extra host tools are LLVM21 clang/llvm-dlltool/lld-link, MinGW-w64 headers and
wimlib-imagex. Debian/Kali package names for the additional linker/headers are
`lld-21` and `mingw-w64-common`. The installed LLVM path is
`/usr/lib/llvm-21/bin/`; `CLANG38_BIN` can select another matching installation.

```sh
edk2-msm/scripts/build-winpe-usb-diag.sh
python3 edk2-msm/scripts/prepare-winpe-usb.py
```

Preparation requires the previously verified base media and manifest under
`artifacts/v18-official-winpe/`. It refuses an existing output directory, verifies
every base file, builds our ARM64 EXE, changes only the startup script/adds that
EXE and verifies the WIM. It does not flash or deploy. Default output is
`artifacts/winpe-usb-media/`, with an adjacent manifest. To rebuild after changes,
use a new `--output` and `--diagnostic-dir`; preserve the exact deployed media.

The actual file-only deployment command was:

```sh
python3 edk2-msm/scripts/deploy-winpe-usb-update.py \
  --serial a085d4d6d474 --boot-manifest backups/manifest.json \
  --manifest artifacts/winpe-usb-media-manifest.json \
  --wim artifacts/winpe-usb-media/sources/boot.wim \
  --previous-wim artifacts/v18-official-winpe/winpe-media/sources/boot.wim \
  --journal logs/winpe-usb-update-journal.json
```

It already completed. Do not rerun it: the existing journal and preservation
file intentionally block a second activation. See USB_WINDOWS_PROGRESS.md and
RECOVERY.md for exact hashes, limitations and file rollback.

## Saved source checkpoints

The nested firmware repository is `edk2-msm/`; its modified SimpleInit child
must also be restored from `artifacts/simpleinit-laurel-allocator.bundle` before
submodule initialization. `init-sources.sh` handles that import. Full source
bundles are `artifacts/edk2-msm-laurel-sprout.bundle` and
`artifacts/mi-a3-workspace.bundle`; they contain Git sources, not binary Windows
media, private backups or generated build directories. Deliverable hashes are
in `artifacts/SHA256SUMS-deliverables`.

The initial firmware clone was shallow. An independent bundle clone exposed
missing parent history even though bundle creation itself succeeded. Full
history was fetched from the official upstream at the pinned base; refreshed
firmware and SimpleInit bundles are checked by independent bare clones and
`git fsck --full`. Evidence: `logs/edk2-msm-history-fetch.txt` and
`logs/source-bundle-verification.json`. Do not substitute bundle creation alone
for this portability check.

## Additional ARM64 VM testing

The audit installed `qemu-system-arm`, `qemu-efi-aarch64`, `qemu-user` and
`mtools` with --no-install-recommends/--no-upgrade; no host reboot was performed.
`scripts/test-qemu-firmware.py` builds real-ABI static ARM64 harnesses into a
RAM-only initramfs and runs them under a checksum-verified Debian kernel:

```sh
python3 edk2-msm/scripts/test-qemu-firmware.py --output artifacts/new-vm-test
```

The selected output must not exist. Successful final audit output is under
`artifacts/vm-audit/linux-final/`. It tests software against simulated MMIO,
not Snapdragon hardware. The extra `prepare-qemu-winpe.py` creates a separate
disposable WinPE VM disk; it never deploys to the phone. The two attempted WinPE
VM configurations did not reach userspace; see SOFTWARE_AUDIT.md. Phone WinPE
media remains unchanged by these VM experiments.

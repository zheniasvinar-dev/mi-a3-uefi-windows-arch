# Additional software audit — v24, 2026-10-26

The owner requested deeper research and testing while away, including VM work.
This continuation found and fixed five reproducible failure-path defects and
added stricter xHCI resource checks. It did not flash the phone or establish
working Windows USB. The phone remains in root ADB recovery with original boot
images; the diagnostic WIM installed during v23 is unchanged.

Source: firmware commit `670c5cc4fd83f227e7260a4ba351da0af35ecba5`, tag
`mi-a3-windows-usb-audited-v24`. Both USB and normal GUI firmware builds pass.
Exact experimental image: `artifacts/v24-usb-audit/boot-laurel_sprout.img`, SHA256
`71ce2258b80724f8d950b7ecddcea4859fe8eb6330249baf76d2aa808245d434`.

## Reproduced defects and fixes

| Failure | Reproduction | Final behavior |
| --- | --- | --- |
| Repeated USB preparation replaced the original register snapshot and OTG ownership | First prepare succeeds, second prepare is called before cleanup; new real-ABI regression failed against the earlier code | Returns EFI_ALREADY_STARTED without clearing the success marker or replacing the snapshot |
| Incomplete Type-C source validation | Exhaustive status-byte tests accepted source bits together with water/VBUS-error flags | Rejects fault flags, disabled/sink-only mode and audio/debug/non-USB source status; accepts normal USB sink or powered-cable sink |
| Failed OTG disable lost cleanup ownership | Simulated successful prepare followed by failed PMIC disable; earlier code cleared its state despite the failure | Returns the error, hides ACPI USB, retains the original snapshot and retries cleanup before another OS launch |
| Failed staging-piece removal skipped ESP unmount | Actual updater with fake ADB raising during rm; earlier code left the modeled ESP mounted rw | Unmount is attempted in a nested finally even when RAM cleanup fails |
| Lost acknowledgement of successful rw mount skipped cleanup | Fake recovery applies the mount, then raises transport failure; earlier code never entered cleanup scope | Mount operation is inside the cleanup scope; an ambiguous mount still triggers unmount |

Baseline failures were saved before fixes:
`logs/usb-deep-baseline.txt`, `logs/usb-cleanup-baseline-failure.txt`,
`logs/winpe-transaction-baseline.txt`. The baseline also included checks for new
source-status reads, which the earlier implementation did not perform; that is
not counted as an additional reproduced defect.

Further checks validate MaxSlots/MaxIntrs/ports and doorbell/runtime offsets
against the actual 0x8000 xHCI ACPI aperture, including overlap and overflow-sized
values. Failure rolls back before exposing the ACPI node or enabling OTG.
Offsets/status definitions were cross-checked with the matching smb5 sources
and the Linux xHCI register structures. No additional cold PHY/clock setup or
opaque Qualcomm driver binary was introduced.

## Verification areas

| Area | Actual test and result |
| --- | --- |
| Primary hardware sources | Rechecked matching smb5-reg.h/smb5-lib.c, SPMI arbiter v5 channels/ownership/status, DWC3 and xHCI register definitions |
| Actual EDK2 ABI | New C harnesses include production files and real EDK2 headers; 64-bit EFI_STATUS/high-bit errors and EFIAPI are used rather than local int typedefs |
| Source/role/error matrix | 363 USB and 589 PMIC cases per full harness run; status bytes, mode/source types, owner values, read/write faults, timeout, bit preservation and stopped-service behavior |
| Rollback/state transitions | Repeat prepare, repeated cleanup, initially-on OTG, failed/ambiguous enable and disable, halted/already-host controller paths |
| xHCI MMIO bounds | Invalid slots/interrupters/ports, versions/lengths, out-of-range offsets and overlapping blocks rejected |
| Sanitizers | Actual C passes GCC and Clang AddressSanitizer plus UndefinedBehaviorSanitizer |
| Ten compiler configurations | GCC O0/O2/O3/Os/LTO and Clang O0/O2/O3/Os/LTO; all 20 executable runs passed; 952 case executions per configuration, not 9,520 unique scenarios |
| ARM64 instruction emulation | Static AArch64 harness binaries executed under qemu-aarch64 |
| Complete ARM64 Linux VM | QEMU virt/cortex-a53, two CPUs, checksum-verified Debian kernel and RAM-only PID1; both harnesses passed, 952 cases total, then guest powered off |
| AML execution | ACPICA executes production DSDT with simulated NVS: zero/wrong/near-match markers hide USB, exact marker returns0x0f, clearing it hides USB again; non-USB build omits the node |
| WinPE update faults | Actual Python updater tested with corrupt pushes/staging, two chunks, interrupted activation and an injected transport failure at each command boundary; an original WIM remains preserved |
| Static analysis | Clang analyzer emitted no diagnostics for production UsbHost.c and LaurelButtons.c |
| Firmware compilation | USB experiment and ordinary GUI both built and image/ACPI-validated; ordinary GUI reports usb_xhci_experiment=false |

The complete host suite has **51 passing unittest tests**:
`logs/deep-audit-host-tests.txt`. Numerical C cases are internal test scenarios,
not 952 separate unittest methods or physical hardware runs.

Coverage is reported for the selected production functions, not the entire
firmware. LLVM instrumentation observed 87/88 branch outcomes in
LaurelUsbHostPrepare, 40/40 in SetOtg, 10/10 in ReadByte and 8/8 in PmicRead.
Cleanup was7/8 and FindApid9/12; this is not a claim of complete coverage.
Raw records: `logs/deep-audit-coverage.json` and
`artifacts/vm-audit/coverage/`. AML tests use acpiexec's -dt option to test method
semantics without the tool's optional namespace/cache allocation tracker.

The first Clang-LTO command used a deprecated linker-path option and failed
under -Werror. It was corrected to --ld-path and all ten configurations then
passed. This was a test invocation error, not a firmware defect.

## What the VM tests do and do not establish

The Linux VM executes actual AArch64 instructions from production C linked to
simulated MMIO/PMIC functions. It checks ISA/ABI and program behavior. It does
not emulate the Snapdragon665 USB controller, PMIC, secure monitor, PHY, power
rails, SMMU or electrical accessory connection. The Mi A3 firmware FD itself is
not loaded into a generic virt machine with incompatible addresses.

An additional disposable WinPE ARM64 VM disk was prepared from the verified
diagnostic media. Only its VM-specific startup script was changed; it would
save results to its own virtual disk. No phone disk, USB passthrough or physical
block device was exposed. Two TCG attempts used stock AAVMF firmware and virtual
xHCI/keyboard/storage. Neither reached the diagnostic CMD marker. Attempt1
stopped at a self-branch with an SMC caller in the saved trace; attempt2 stopped
at PC0x200. The cause remains UNKNOWN. No success is inferred from a logo or
high virtual addresses in registers. Therefore the native Windows diagnostic
EXE still lacks a confirmed runtime test; its phone WIM is unchanged.

VM preparation/results: `artifacts/vm-audit/winpe/`,
`logs/qemu-winpe-stall-registers.txt`, `logs/qemu-winpe-attempt2-registers.txt`.
Successful Linux guest: `artifacts/vm-audit/linux-final/result.json` and
`serial.txt`; early pre-final runs are preserved separately.

## Reproduction

From the workspace root, with dependencies in BUILD.md:

```sh
python3 -m unittest discover -s edk2-msm/scripts/tests -v
python3 edk2-msm/scripts/test-qemu-firmware.py --output artifacts/new-vm-test
./build.sh --incremental --usb-experiment
./build.sh --incremental --gui
```

The VM runner refuses an existing output directory and requires the preserved,
checksum-verified Debian ARM64 kernel. Optional QEMU-dependent unittest checks
skip when that emulator is absent; it was installed and those checks ran here.
Do not deploy VM media or VM startup files to the phone. The normal phone WinPE
and the VM-only disk are separate artifacts.

## Remaining hardware work

v24 is built and software-tested, **not flashed or hardware-tested**. Inherited
clock/PHY readiness, PMIC access, xHCI interrupt/DMA/SMMU behavior, VBUS and actual
Windows HID input still require the attended OTG test in USB_WINDOWS_PROGRESS.md.
Cold initialization and native runtime Type-C/power support remain incomplete.
Neither a VM pass nor software coverage can establish those physical functions.

See the [QEMU virt documentation](https://www.qemu.org/docs/master/system/arm/virt.html)
for its generic-machine scope, and Microsoft's
[USB ACPI namespace requirements](https://learn.microsoft.com/en-us/windows-hardware/drivers/bringup/other-acpi-namespace-objects)
for host-controller identification/resources. Local sources and executed test
artifacts provide the evidence for implementation-specific statements above.

## v29 host calling-convention correction

The new native USB registration test exercises real variadic arguments. It
exposed that the EDK2 X64 GCC header expects its caller ABI from build flags:
the earlier native Linux harness used SysV EFIAPI with Microsoft VA_LIST. Earlier
tests did not consume variadic arguments; their type sizes and ARM64 runs remain
valid, but the X64 EFI ABI claim was too strong. v29 explicitly sets ms_abi on
X64 EFIAPI and reruns the production C tests under GCC/Clang sanitizers. ARM64
continues to use its correct native ABI. The complete56-test suite passes,
including native USB start/stop failures and freed keyboard-interface checks.
Evidence: `logs/v29-host-tests.txt`. No QEMU result is treated as physical USB.

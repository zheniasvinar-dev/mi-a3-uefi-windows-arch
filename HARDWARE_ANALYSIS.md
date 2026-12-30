# Xiaomi Mi A3 / SM6125 — hardware evidence

This report distinguishes observed hardware, source-derived values and proposed firmware allocations. A successful build is not proof of peripheral operation.

## Sources and provenance

- Renegade `edk2-porting/edk2-msm`: base `e1952621f419f8db60ed28271264e1b5184c571d`; platform conventions, PrePi, BootShim, DXE components and framebuffer driver reused.
- Xiaomi official [laurel-r-oss](https://github.com/MiCode/Xiaomi_Kernel_OpenSource/tree/laurel-r-oss), `arch/arm64/boot/dts/qcom/trinket*.dtsi`, `laurel_sprout-qrd*.dts*`.
- [selurvedu kernel](https://github.com/selurvedu/msm-4.14_kernel_xiaomi_laurel_sprout/tree/laurel-r-oss), commit `d3766fc8cda2d96de2850faa9ce58e5a37ea9f9c`. Its trinket.dtsi is SHA256-identical to the official Xiaomi branch snapshot fetched in this session.
- [upstream Linux SM6125](https://github.com/torvalds/linux/blob/master/arch/arm64/boot/dts/qcom/sm6125.dtsi) and [Mi A3](https://github.com/torvalds/linux/blob/master/arch/arm64/boot/dts/qcom/sm6125-xiaomi-laurel-sprout.dts); downloaded snapshots and source hashes in `sources/linux/`.
- Device evidence: `sources/device-live.dtb`, `logs/recovery-hardware.txt`, `logs/device-facts.txt`, `logs/fastboot-initial.txt`, `sources/hardware-summary.json`.
- `sources/device-uefiplat.cfg` extracted read-only from this phone's backed-up XBL. It corroborates hardware ranges but its legacy allocation map is not copied into this port.
- Mu-Qcom reference commit `da65a559b38756bb7fac8be07b399634a27ff0be`, BSD-2-Clause repository license. Its Mi A3 experiment was inspected, not used as the firmware base. Its memory map overlaps allocations and its timer GSIVs differ from the actual DT. Device-Binaries has no located top-level redistribution license; none of its drivers are incorporated.

## Device and boot chain

Fastboot reports product `laurel_sprout`, unlocked bootloader, UFS variant and two successful slots; active slot was `b`. Recovery independently identifies Xiaomi Mi A3 and grants root ADB. The owner reports NetHunter installed.

Qualcomm/Xiaomi XBL → ABL → Android boot image → Renegade BootShim → PrePi → DXE. `fastboot boot` is explicitly unsupported on the tested ABL (`unknown command`). Boot-only writes and restoration have therefore been used on slot b. No critical partition, userdata or GPT write was performed.

The phone already contains `esp` (0xFFFFF000 bytes) and `win` (0x600001000 bytes). Their presence does not prove a usable Windows installation. ESP was mounted read-only in recovery; `bootmgfw.efi` and `BOOTAA64.EFI` are ARM64 PE applications. The win partition's boot sector identifies NTFS.

## DRAM

The live FDT has the following address/length banks:

| Base | Length | Inclusive end |
| --- | --- | --- |
| 0x40000000 | 0x3DD00000 | 0x7DCFFFFF |
| 0x80000000 | 0x40000000 | 0xBFFFFFFF |
| 0xC0000000 | 0x80000000 | 0x13FFFFFFF |

The gap 0x7DD00000–0x7FFFFFFF is not advertised as DRAM. Recovery `/proc/iomem` independently confirms RAM from 0x80000000 to 0x13FFFFFFF. Actual accessible banks total 0xFDD00000 bytes; the screenshot's integer “3 GiB” is a truncated display, not a 3 GB hardware variant.

The historical v09 map advertised only a bootstrap pool smaller than 256 MiB,
firmware, DTB and required MMIO; Windows reported0xc0000017. V10 added upper
conventional ranges covered by the observed banks, preserving the union of known
Mi A3 upper reservations. That map exposed3,193,106,432 conventional bytes and
later revisions booted Linux PID1 and Windows PE userspace. Exhaustive memory
testing and full dynamic-reservation review are still required. Six-GB variants
have not been validated.

## Reserved memory from the live device

`UNKNOWN` values are not replaced by allocations from another phone. Dynamic allocation pools require observation of their actual allocated ranges or an explicit firmware policy before being exposed to an OS.

| Region | Base | Length | Evidence / policy |
| --- | --- | --- | --- |
| `hyp_region@45700000` | `0x45700000` | `0x600000` | live FDT |
| `xbl_aop_mem@45e00000` | `0x45E00000` | `0x140000` | live FDT |
| `sec_apps_region@45fff000` | `0x45FFF000` | `0x1000` | live FDT |
| `smem@46000000` | `0x46000000` | `0x200000` | live FDT |
| `removed_region@46200000` | `0x46200000` | `0x4900000` | live FDT |
| `modem_region@4b000000` | `0x4B000000` | `0x7E00000` | live FDT |
| `pil_video_region@52e00000` | `0x52E00000` | `0x500000` | live FDT |
| `wlan_msa_region@53300000` | `0x53300000` | `0x200000` | live FDT |
| `cdsp_regions@53500000` | `0x53500000` | `0x1E00000` | live FDT |
| `pil_adsp_region@55300000` | `0x55300000` | `0x2200000` | live FDT |
| `ips_fw_region@57500000` | `0x57500000` | `0x10000` | live FDT |
| `ipa_gsi_region@57510000` | `0x57510000` | `0x5000` | live FDT |
| `gpu_region@57515000` | `0x57515000` | `0x2000` | live FDT |
| `cdsp_sec_regions@5f800000` | `0x5F800000` | `0x1E00000` | live FDT |
| `qseecom_region@5e400000` | `0x5E400000` | `0x1400000` | live FDT |
| `user_contig_region` | UNKNOWN (dynamic allocation) | `0 1000000` cells | exclude until allocated resources are known |
| `qseecom_ta_region` | UNKNOWN (dynamic allocation) | `0 1000000` cells | exclude until allocated resources are known |
| `secure_display_region` | UNKNOWN (dynamic allocation) | `0 8c00000` cells | exclude until allocated resources are known |
| `ramoops@61600000` | `0x61600000` | `0x100000` | live FDT |
| `adsp_region` | UNKNOWN (dynamic allocation) | `0 800000` cells | exclude until allocated resources are known |
| `sdsp_region` | UNKNOWN (dynamic allocation) | `0 400000` cells | exclude until allocated resources are known |
| `cont_splash_region@5c000000` | `0x5C000000` | `0xF00000` | live FDT |
| `dfps_data_region@5cf00000` | `0x5CF00000` | `0x100000` | live FDT |
| `linux,cma` | UNKNOWN (dynamic allocation) | `0 2000000` cells | exclude until allocated resources are known |
| `wt_region@62000000` | `0x62000000` | `0x100000` | live FDT |

## Verified register resources

| Resource | Observed range / configuration | Evidence |
| --- | --- | --- |
| GICv3 distributor | 0x0F200000, live size 0x10000; upstream aperture 0x20000 | live FDT + upstream DT |
| GICv3 redistributors | 0x0F300000, 0x100000; stride 0x20000 | live FDT |
| Architectural timer | 19,200,000 Hz; secure/NS/virtual/hyp GSIV 17/18/19/16, active-low level | live timer node |
| PMU | PPI 6 → GSIV 22, level-high | live pmuv3 node |
| CPU MPIDR | 0,1,2,3,0x100,0x101,0x102,0x103 | live CPU nodes |
| PSCI | psci-1.0, SMC conduit | live FDT; reset call still not hardware-confirmed |
| UFS HCI | 0x04804000, 0x3000 | live `/proc/iomem` |
| UFS QMP PHY | 0x04807000, 0xDB8 | live `/proc/iomem` |
| UFS ICE | 0x04810000, 0x8000 | live `/proc/iomem` |
| GCC | 0x01400000, 0x1F0000 | live `/proc/iomem` |
| GPIO/TLMM | downstream pinctrl aperture 0x00400000–0x00FFFFFF | live iomem; upstream splits west/east/south |
| SPMI | configuration 0x01C0A000, core 0x01C40000, channel window 0x01E00000 | live iomem |
| PMIC | PM6125 + PMI632 | live DT platform name; cold initialization not implemented |
| USB DWC3 | 0x04E00000; live controller resources under ssusb | live DT + iomem |
| Display MDP | 0x05E00000, 0x84208 | live DT |
| Display SSPP | base offsets 0x5000, 0x25000, 0x27000 | trinket-sde.dtsi and live DT |
| APSS watchdog | 0x0F017000; enable +0x8 | live iomem + watchdog driver |
| PS_HOLD | 0x0440B000 | live iomem; no new power sequence is assumed |
| IMEM restart reason | 0x0C12565C; bootloader code 0x77665500 | live FDT + msm-poweroff.c |

No driver from SDM845/SM8150 is assumed compatible with these addresses.

## Display evidence and remaining fault

Photo `logs/photos/v05-prepi.jpg` confirms actual execution of Renegade PrePi, MMU setup and HOB creation. It reports VIG SRC0_ADDR=0x5C000000, stride=0xB40 (2880), SRC_FORMAT=0x237FF, 32 bpp. DMA0/DMA1 were zero. Logical dimensions 720×1560 agree with the Mi A3 upstream board DT and panel data.

The scanout library reads the active pipe and rejects UBWC/nonlinear candidates
rather than treating every pixel buffer as linear. UART-style output and GOP
share the resulting address/pitch. The default fallback is not proof of a
detected pipe. A shared cursor addressed debug-console overprinting. Subsequent
v08 Shell, v16 Linux, v19 WinPE graphical CMD and v21/v22 SimpleInit menu provide
actual later DXE/GOP execution evidence. Native Windows GPU acceleration remains
unimplemented. Recovery identifies the Samsung S6E8FCO panel path.

## GPIO / input

Upstream Mi A3: Volume Up is active-low PM6125 GPIO5. Volume Down is PMIC PON
resin; Power is PON pwrkey. These are not TLMM GPIOs and no SDM845 keypad mapping
is copied. v21/v22's real SPMI observer driver and UEFI input protocol have now
been tested: volume selection, Power/Enter, tools entry and both-volume Back
work in SimpleInit. See GUI_BOOT_PROGRESS.md for APID/EE resources and debounce.
This firmware driver does not provide native Windows button input.

The live DT contains Synaptics, Goodix and Focaltech alternatives. Recovery
sysfs now establishes that the bound device is `fts_ts`, I2C1 address0x38 at
controller0x04A88000. Its information reports Focaltech V3.0, IC ID0x5452,
720x1560, ten touches, resetGPIO87 and IRQGPIO88; firmware filename
`focaltech-ft3518-none-h57.img`. Goodix probing failed. Linux virtual IRQ232 in
this output is not an ACPI GSIV. Evidence:
`logs/windows-touch-identification.txt` and recovery inventory logs. Windows I2C/
GPIO/controller support and the Focaltech report protocol remain to be ported.

## Android boot image

The captured boot_b has header v2, page size 4096, kernel address field 0x8000, ramdisk 0x1000000, tags 0x100 and DTB 0x1F00000. Its DTB field contains eight concatenated trees; the SM6125 base has revision 0x10000 and generic board 0, with the slot DTBO producing observed board 11. The port retains that measured packaging profile for these tests. Header fields are not claimed to be final physical Linux loading addresses; ABL can calculate those dynamically.

BootShim relocation target 0x90000000 (8 MiB), pool 0x80000000–0x8FF70000 (end exclusive), vectors 0x8FF80000 and stack 0x8FFC0000 are **port allocations**, selected within measured RAM, not Qualcomm fixed hardware addresses. Their ranges are described explicitly and reserved in HOBs. Incoming ABL FDT is mapped separately. Unknown secure regions below the pool are not advertised as free memory.

## Investigation remaining after real OS boots

- Validate PSCI reset targets; Shell/GOP/physical keys and OS handoff are confirmed.
- Validate native Windows UFS, SMMU/DMA and cold clocks/PHY; inherited UEFI reads work.
- Complete dynamic-reservation review and exhaustive memory testing.
- Inspect individual Windows runtime-service transitions, SMP count and stability.
- Test v23 USB host/Windows binding and implement source-derived cold init if needed.
- Port native I2C/GPIO/touch, power/battery and other Windows peripherals.

## First diagnosed DXE fault and fix

Photo `logs/photos/v07-page-assert.jpg` captured `ASSERT [DxeCore] Page.c(168): End > Start`. The initial PHIT pool extended to 0x90000000 while its heap resource stopped at 0x8FF70000. EDK2 computes an upper free range using the resource end minus PHIT memory top; the mismatch could underflow. It also let early allocations extend into reserved state/vector pages. The pool now ends exactly at 0x8FF70000. The owner observed an EFI Shell prompt after this v08 fix.

## Historical v09 / v10 result

`logs/photos/v09-windows-boot-manager.jpg` confirms Windows Boot Manager execution from UFS/ESP with 0xc0000017, insufficient ramdisk memory. V10 therefore adds upper ranges [0x90800000,0xF3000000), [0xF3C00000,0xFFB00000), [0xFFD41000,0x13FC00000). The union of sourced upper DSP, debug/log/ramoops/cmdline and QSEE-TA carve-outs remains reserved. Lower DDR outside the known bootstrap/firmware handoff remains unavailable. `Platform/Xiaomi/sm6125/MemoryEvidence.json` records the evidence and policy. The user requested wrap-up before a v10 hardware test.

Development subsequently resumed: the expanded map reached Linux diagnostic
PID1 and Windows PE ARM64 userspace. The previous paragraph records the original
checkpoint, not the present test state.

## USB resources and recovery experiment

Live DT and matching Xiaomi kernel source establish the following resources.
These are used by the opt-in v23 experiment, not assumed compatible from SDM845.

| Resource | Verified source value | Implementation/evidence limit |
| --- | --- | --- |
| USB wrapper / DWC3 | base0x04E00000; wrapper size0x100000; child size0xCD00 | Windows xHCI CRS uses the source-defined first0x8000 bytes |
| DWC3 interrupt | SPI255 -> GSIV287, active-high level | Native Windows delivery untested |
| Other USB interrupts | power302, SS422, HS260 (DT SPI indices) | Not advertised as invented xHCI interrupts |
| USB mode | dr_mode=otg, maximum-speed=high-speed | Recovery actual host operation logged |
| QUSB2 PHY | base0x01613000; power register+0xB4 | v23 checks inherited ready state; no cold tuning sequence |
| GCC | base0x01400000 | Clock register offsets taken from gcc-trinket.c |
| USB GDSC |0x0141A004 | v23 requires power-on and collapse-clear |
| PMI632 DCDC | SID2 base0x1100; OTG command0x1140bit0 | Restricted write with ownership/status/readback guards |
| PMI632 Type-C | SID2 base0x1500; MISC0x150B; mode0x1544 | CC attached/debounced/source required before enable |
| SPMI arbiter | core0x01C40000, config0x01C0A000, observer0x03E00000; v5,EE0 | APID discovered from actual map |
| SPMI write channels |0x01E00000, size0x02000000 | Experimental restricted one-byte OTG operation only |
| USB ACPI gate |0x8FF70100 in reserved64-KiB PortState | USB mode marks this EfiACPIMemoryNVS; Windows interpretation untested |

The owner performed the recovery baseline captured in
`logs/usb-recovery-baseline/`. It records UFP/sink/device -> DFP/source/host ->
UFP/sink/device and real C0F4:01F5 HID keyboard enumeration. It also records
repeated disconnects and error-71. There was no Windows USB voltage measurement
or successful Windows keyboard event. Cold clock/PHY setup, secure SMMU state
and native Windows Type-C/PMIC power management remain UNKNOWN/unimplemented.
See USB_WINDOWS_PROGRESS.md for implementation and acceptance criteria.

## 2026-10-27 verified interrupt and USB clock corrections

Live DT UFS interrupts are `<0 0x164 0>`: SPI356decimal, GSIV388. Recovery
independently reports hwirq388 Edge for4804000.ufshc. Linux virtual IRQ13 is
not its ACPI interrupt. The prior 'SPI164' transcription was incorrect.

For USB maximum-speed=high-speed, exact downstream dwc3-msm.c POST_RESET code
sets QSCRATCH_GENERAL_CFG (0x04EF8808) PIPE_UTMI_CLK_DIS bit8, delays2-5us,
sets PIPE_UTMI_CLK_SEL bit0 and PIPE3_PHYSTATUS_SW bit3, delays2-5us, then
clears bit8. v33 implements this sequence with readback and owned-bit rollback.
Hardware changed from stuck HCRST (v31) to running HC and hub enumeration
(v33). Keyboard operation remains unconfirmed; this does not prove a complete
cold initialization path or Windows USB support.

Recovery reports `GICv3 287 Edge dwc3`, with1122 interrupts in
logs/full-windows-recovery-interrupts.txt. This motivated the v36 Edge descriptor,
but the 2026-10-29 audit found that the conclusion was unsupported: the exact
kernel prints Edge whenever IRQD_LEVEL is absent, including unspecified DT
trigger flags. It does not read the physical GIC configuration for this label.
Upstream SM6125 DT explicitly uses Level High for both UFS GSIV388 and USB
GSIV287. Separate Level experiment patches are prepared, not flashed; the actual
trigger mode and native Windows interrupt delivery remain unverified.
See RESEARCH_AUDIT.md sections4-5 for pinned sources and the test plan.

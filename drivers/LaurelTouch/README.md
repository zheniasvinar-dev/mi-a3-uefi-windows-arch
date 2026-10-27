# Mi A3 FT3518 Windows driver development

Status: packet decoder **Implemented / host tested**; full KMDF SYS **Not built**;
physical touch **Not tested**. This is not a deployable driver pack.

MIT upstream: WOA-Project/FocalTechTouch at5d4605da3d6f8721be4baa0599e6bc8b56b2d300.
All upstream notices and LICENSE are retained; see UPSTREAM.json and
UPSTREAM_README.md. Linux Mi A3 source d3766fc8cda2d96de2850faa9ce58e5a37ea9f9c
is used as the wire-format/hardware reference.

The actual sensor is FT3518, IC ID5452, I2C address38, GENI4A88000/4000,
resetGPIO87 and IRQGPIO88, ten contacts and DT coordinates0..720/0..1560.
Linux virtual IRQ232 is not an ACPI GSIV. Hardware axes and clipping remain
unverified.

The adaptation reads a bounded63-byte report and preserves hardware contact IDs,
decodes DOWN/CONTACT/UP, rejects duplicates, invalid IDs/modes, bad coordinates,
truncation and invalid zero-count activity. Failed packets cannot partially
update the output frame. The KMDF read path uses this decoder and checks the
read-only A3/9F identity before accepting FT3518. Upstream's unbounded six-slot
reader and positional resolution defaults are replaced.

`python3 test-report.py` compiles production decoding code with GCC/Clang
ASAN+UBSAN and executes ARM64 under QEMU, including ten contacts, releases,
all truncation boundaries and200000 mutated packets. A separate Windows ARM64
COFF parser object is retained in artifacts/ft3518; that is not a SYS driver.

The real vcxproj contains ARM64 configurations and the new source. A Windows
WDK/MSVC environment is still needed for the complete KMDF build. Qualcomm
GENI SPB/I2C and TLMM GPIO controller drivers, ACPI resources, reset/power policy,
HID descriptor/runtime validation and signing are unresolved. The development
INF uses only ROOT\LaurelTouchFT3518, preventing accidental matching of the
upstream Nokia/Surface IDs. No pretend ACPI ID or PNP0C50 HID-over-I2C identity
is added. The FT3518 vendor protocol is not shown to be HID-over-I2C.

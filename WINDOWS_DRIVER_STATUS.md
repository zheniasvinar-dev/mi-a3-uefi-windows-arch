# Windows device support — Mi A3 / SM6125

Core Windows PE ARM64 kernel/userspace and inherited framebuffer output work.
This table distinguishes that milestone from native peripheral-driver support.
The v24 software audit is in SOFTWARE_AUDIT.md. Later v34 hardware testing
started Windows USBXHCI, the root hub and the external hub, with no HID nodes.
No complete compatible Mi A3 Windows pack was found in the inspected WOA-Drivers
revision `524346372da2091e905164841317f35c35947a82`. A related SoC INF or binary
is not proof of SM6125 compatibility.

| Device | Actual evidence | Windows status | Required next step |
| --- | --- | --- | --- |
| USB host / keyboard / mouse | Live DWC3 at0x04E00000, SPI255/GSIV287 Edge; recovery enumerated C0F4:01F5 keyboard | v34 Windows USBXHCI/root hub/hub start; HID count0. v36 Edge IRQ correction awaiting observation | Verify HID/TT control transfers and key events after the corrected interrupt |
| USB power / Type-C | PMI632 SID2; OTG0x1140bit0; actual recovery DFP/source/host transition | Implemented experimental pre-boot guard; no native runtime Type-C driver | Confirm VBUS and inherited clocks/PHY; implement cold init and Windows role/power management as needed |
| Touchscreen | Recovery binds fts_ts, I2C1 address0x38, controller0x04A88000; FT3518 firmware name, IC ID0x5452; resetGPIO87/IRQGPIO88 | Implemented packet decoder/KMDF source; full SYS and hardware input untested | Establish Qualcomm I2C/GPIO transports, precise IRQ routing, Focaltech protocol/report format and a suitable miniport; do not assume HID-over-I2C |
| Physical keys | UEFI driver reads PM6125 PON and GPIO5 through SPMI; GUI tested | UEFI Working; Windows native driver absent | Describe verified PON/GPIO resources and build a Windows input path without reusing firmware polling after ExitBootServices |
| UFS | HCI0x04804000; UEFI inherited-state reads load WinPE | Investigating: native Windows disk access untested | Verify ACPI binding, clocks/PHY/SMMU and inbox StorUFS support on this host |
| Display | Inherited Samsung S6E8FCO scanout,720x1560,stride2880,32bpp | Working framebuffer output in WinPE; no native panel/power driver | Verify framebuffer/runtime mapping and add native display/power integration where required |
| GPU | Adreno610 target | Not started; no compatible accelerated ARM64 driver verified | Establish supported driver/HAL/firmware ABI; no claim that SDM845/855 binaries work |
| Battery / charging / power | PM6125 + PMI632; recovery battery/charger status available | Not started for native Windows | Board-specific SPMI/power services, safe charging policy, battery ACPI/driver and PEP integration |
| Wi-Fi / Bluetooth | Board DT and WLAN/BT resources captured; exact bound Wi-Fi part not positively identified | Not started | Identify actual hardware/firmware and transport; locate a matched ARM64 driver |
| Audio | Qualcomm DSP/codec graph in board sources; recovery reports no sound cards | Not started | Identify actual codec path, DSP firmware, clocks, topology and native drivers |
| GPIO / I2C / SPMI | Source/live DT resources identified for keys/touch/PMIC | Investigating; UEFI key implementation is not a Windows bus driver | Implement/verify correct Windows controller interfaces and ACPI resource consumers |
| SDHCI / removable storage | Mi A3 DT resources identified | Not started for Windows | Verify real controller, clocks/regulators/pins and binding before enabling |
| SMP / topology | v24 phone photo: native Windows diagnostic reports8 processors; source-derived MADT entries match | Hardware tested: count8; per-core workload/stability untested | Test controlled per-core workloads and stability before stronger SMP claims |

The recovery touchscreen log reports Linux virtual IRQ232. That value is not
an ACPI GSIV and must not be copied as one. DT inclusion of Goodix/Synaptics
alternatives did not establish the actual panel; the bound fts_ts driver and
device sysfs did. Evidence: `logs/windows-touch-identification.txt`,
`logs/windows-device-inventory-recovery.txt`, `logs/windows-touch-battery-inventory.txt`.

The owner requested full installed Windows before further USB-only testing.
The volume and EFI/BCD installation are now readback-verified; v36 boots its
installed kernel into INACCESSIBLE_BOOT_DEVICE (0x7B). v37 WinPE is temporarily
selected to diagnose UFS PnP binding and physical disks. Native storage and input remain unproven. Earlier WinPE
tests boot a RAM disk and do not establish native UFS access or a complete desktop.

## 2026-10-27 input and storage checkpoint

v33 HS-only QSCRATCH switching fixed stuck xHCI reset. UEFI now runs the HC
and enumerates the composite hub; v34 still fails keyboard child control
transfers. The clean v34 WinPE test used the same clock fix and Windows USB
drivers without first starting the native UEFI USB bus; it bound the HC and
both hubs, but not the keyboard.

v32 native UFS ACPI (HCI04804000/3000, GSIV388Edge, generic class01/09/01,
EBS-gated) is enabled in v36 for the full Windows attempt. The complete Windows
volume and EFI/BCD are installed, but native StorUFS hardware success is not
yet claimed. The new WinPE diagnostic is built
as ARM64 and includes PnP storage status plus read-only disk geometry/first
sector probes. Its updated WIM is prepared on the PC, not deployed; the known
working WinPE WIM remains installed as the fallback.

FT3518 source and parser tests are in drivers/LaurelTouch. Full KMDF SYS and
Qualcomm GENI I2C/TLMM GPIO dependencies remain unresolved. No GPU, Wi-Fi,
audio or battery driver is claimed by this source adaptation.

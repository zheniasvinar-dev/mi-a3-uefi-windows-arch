# Related USB implementations — 2026-10-26

Renegade `edk2-porting/edk2-msm` remains the firmware base. Mu-Qcom was inspected
as a technical reference; no opaque power/USB EFI binary was incorporated.

## SM6125 comparison

Reference Mu-Qcom commit: `da65a559b38756bb7fac8be07b399634a27ff0be` from the
user-specified vueDev-k repository. Its `ImageResources/DTBs/ginkgo.dts` and
`laurel_sprout.dts` describe the same USB controller family and PMIC pairing:

| Resource | Mi A3 / ginkgo comparison |
| --- | --- |
| SoC / PMIC family | SM6125 / PM6125 + PMI632 |
| DWC3 wrapper | 0x04E00000, length0x100000 |
| DWC3 core | offset0xCD00 |
| Interrupt | DT SPI255, ACPI GSIV287 |
| Board mode | high-speed / OTG |
| QUSB2 PHY | 0x01613000 |
| PHY initialization | **Different tuning values** |

Mi A3 PHY initialization offsets0x80/0x84/0x88/0x8C have values
0xC8/0x33/0x83/0xC7; ginkgo has0xF8/0xB3/0x81/0xC0. Regulator phandles also
differ. No ginkgo PHY table was copied into the Mi A3 firmware.

Ginkgo ACPI uses a Qualcomm URS parent with QCOM0497/QCOM0498 identifiers and
PNP0CA1 compatibility. That namespace and its vendor drivers are not a verified
replacement for Mi A3's resources. A public related fork explicitly lists both
phones as lacking USB Host & Power:
[firsthand status](https://github.com/MoonisReal/Mu-Qcom/blob/main/Status.md).
This is a limitation of that implementation, not proof that the hardware cannot
work; our physical recovery test enumerated the owner's keyboard.

The SM6125 `UsbPwrEnablerDxe` reference is binary-only. Read-only disassembly
shows a protocol lookup followed by a call at protocol offset0x50, arguments0/1.
Without establishing the protocol ABI and ownership assumptions, this is not a
usable source-level implementation or a proven OTG sequence.

## Verified Mi A3 source path

The matching kernel is `selurvedu/msm-4.14_kernel_xiaomi_laurel_sprout`, commit
`d3766fc8cda2d96de2850faa9ce58e5a37ea9f9c`. Relevant files are preserved under
`sources/usb-reference/`: smb5-lib.c, smb5-reg.h, qpnp-smb5.c, gcc-trinket.c,
dwc3-msm.c and DWC3 core sources.

`typec_attach_detach_irq_handler` reads TYPE_C_STATE_MACHINE_STATUS at0x1509,
bit5 for attachment, followed by MISC0x150B bit6 for local source mode.
`smblib_get_prop_dfp_mode` accepts source-status0x04 (sink with powered cable)
or0x08 (USB sink); debug/audio accessories follow other paths. Its source LPD
check selects debug accessories, not every raw MISC bit7 indication. The
PMI632 family identifier is0x25 at SID2 REVID0x0105.

v25 stopped at sink-only role0x02. v26 successfully changed it to DRP0x00 and
read MISC0xC0 / source0x04, but our generic CC/debounce/water predicate refused
to proceed. v27 corrects this predicate to the actual downstream state-machine
path, checks PMI632 identity and retains external-VBUS/overvoltage/software-VBUS
and EE-ownership restrictions. Hardware results belong in
USB_WINDOWS_PROGRESS.md; source similarity alone is not a working result.

## Native UEFI keyboard path

The Renegade EDK2 dependency contains source for NonDiscoverablePciDeviceDxe,
XhciDxe, UsbBusDxe and UsbKbDxe. The standard non-discoverable registration API
supports XHCI and non-coherent DMA. These are the intended reusable components
after verified host/power preparation. Current v26/v27 console tests do not yet
register or bind an xHCI host to them. USB keyboard operation in the menu remains
unimplemented, and Windows USB after ExitBootServices is a separate test.

Dynamic USB teardown must stop DMA/HCD before restoring DWC3/PMIC settings.
SimpleInit's cached keyboard-protocol pointers also need removal/validation on
disconnect before native hotplug support can be relied on.

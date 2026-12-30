# Arch Linux ARM (`aarch64`) on Xiaomi Mi A3 (`laurel_sprout` / SM6125)

Hardware-verified Linux boot environment launched directly from the SimpleInit UEFI boot menu (`v50` / `v51`).

## Hardware-Confirmed Working Features
- **Kernel:** `7.2.3-sm61x5` (mainline SM6125) booted from ESP (`/EFI/ArchLinux/arch-boot.img` and `/EFI/ArchLinux/arch-usb-host.img`) with loop-mounted ext4 rootfs (`/EFI/ArchLinux/rootfs.img`).
- **Display keep-alive:** `regulator_ignore_unused` in SimpleInit `Profile.c` keeps `efifb` / `panel_vci_3p0` enabled indefinitely (previously blanked at 33.75 s).
- **Touchscreen:** FocalTech FT3518 (`edt_ft5x06 1-0038`) working natively under Linux and Xorg (`xf86-input-libinput`).
- **Graphical Desktop:** **XFCE4 + Xorg** (`xf86-video-fbdev` on `/dev/fb0` + `xf86-input-libinput`) with `getty@tty1` autologin (`alarm` -> `startx` -> `exec startxfce4`).
- **Wi-Fi (`WCN3990`) + Direct SSH:**
  - Mi A3 firmware (`modem.*`, `adsp.*`, `cdsp.*`, `wlanmdsp.mbn`, `*.jsn`) extracted from `modem_b` (`sde25`) into `/usr/lib/firmware/qcom/sm6125/xiaomi/laurel/` and `/usr/lib/firmware/ath10k/WCN3990/hw1.0/`.
  - `rmtfs`, `tqftpserv`, `mia3-modem-start.service` (`echo start > /sys/class/remoteproc/remoteproc0/state`), `iwd`, `systemd-networkd`, `systemd-resolved`, and `sshd` enabled.
- **USB Host Mode (`Arch Linux ARM (USB Host + Wi-Fi)`):**
  - Uses `arch-usb-host.img` patched via [`arch-linux/patch-usb-host-dtb.py`](arch-linux/patch-usb-host-dtb.py) to wire `vdd-vbus-supply` on `typec@1500` to PMI632 `usb-vbus-regulator@1100`.
  - Cmdline includes `mia3_usb_host=1`, instructing `/usr/local/sbin/mia3-usb-gadget.sh` to load `tcpm` and `qcom_pmic_tcpm` instead of USB ECM gadget.
  - **Hardware verified with 0 resets:** PMI632 5V VBUS (`regulator.28: usb_vbus enabled`), `xhci-hcd`, QinHeng USB 2.0 Multi-TT Hub (`1a86:809d`), Optical Mouse (`275d:0ba6`), HP USB Keyboard (`03f0:0024`), and USB 10/100 LAN (`1a86:5394`, `cdc_ether`) all work simultaneously in XFCE4.
- **USB Gadget Mode (`Arch Linux ARM (Mi A3)`):**
  - Exposes USB ECM Ethernet (`172.16.42.1/24`) for PC SSH and NTFS inspection (`ntfs-3g` + `ntfsprogs`) of the Windows 10 partition (`sda17`).

## Live SM6125 DWC3 Working Host Register Baseline
Captured from `/sys/kernel/debug/usb/4e00000.usb/regdump` during live working USB Host operation with `1a86:809d` + mouse + keyboard:
```text
GSBUSCFG0     = 0x2222000e
GSBUSCFG1     = 0x00001700
GCTL          = 0x00101000
GUCTL1        = 0x850c1802
GUCTL         = 0x0d00c010  (REFCLKPER=52ns, USBHstInAutoRetryEn=1, CMdevAddr=1)
GUCTL2        = 0x0198440d  (RST_ACTBITLATER=1)
GUSB2PHYCFG0  = 0x00002400  (8-bit UTMI, USBTRDTIM=9, SUSPHY=0, ENBLSLPM=0)
GUSB3PIPECTL0 = 0x030e0002
GFLADJ        = 0x8c80c8a0  (19.2 MHz XO SOF/microframe adjustment)
```
This live dump directly informed the `v51` UEFI/ACPI DWC3 host register parity fixes.

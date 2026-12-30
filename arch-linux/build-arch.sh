#!/usr/bin/env bash
set -euo pipefail
WORK=/mnt/old-linux/Codex/2026-10-25-autonomous-development-task-renegade-project-uefi
ARCHDIR="$WORK/artifacts/archlinux-arm-mia3"
PMOS_ROOT=/home/zhenia/xiaomi-laurel-pmos/work/chroot_rootfs_xiaomi-laurel
RESCUE_DIR="$WORK/artifacts/v45-usb-rescue"

TARBALL="$ARCHDIR/ArchLinuxARM-aarch64-latest.tar.gz"
[ -f "$TARBALL" ] || { echo "Missing $TARBALL" >&2; exit 1; }

# 1. Patch existing rootfs.img in-place if already extracted (or create fresh if missing)
IMG="$ARCHDIR/esp-files/EFI/ArchLinux/rootfs.img"
MNT="$ARCHDIR/mnt-rootfs"
mkdir -p "$MNT" "$ARCHDIR/esp-files/EFI/ArchLinux"
umount "$MNT" 2>/dev/null || true

if [ ! -f "$IMG" ]; then
  truncate -s 2400M "$IMG"
  mkfs.ext4 -F -L "ARCH_MIA3" "$IMG"
  mount -o loop "$IMG" "$MNT"
  trap 'sync; umount "$MNT" 2>/dev/null || true' EXIT
  echo "Extracting ArchLinuxARM-aarch64-latest.tar.gz..."
  bsdtar -xpf "$TARBALL" -C "$MNT" 2>/dev/null || tar --numeric-owner -xpf "$TARBALL" -C "$MNT"
  mkdir -p "$MNT/usr/lib/modules" "$MNT/usr/lib/firmware"
  cp -a "$PMOS_ROOT/usr/lib/modules/7.2.3-sm61x5" "$MNT/usr/lib/modules/"
  [ -d "$PMOS_ROOT/usr/lib/firmware" ] && cp -a "$PMOS_ROOT/usr/lib/firmware/." "$MNT/usr/lib/firmware/" 2>/dev/null || true
else
  mount -o loop "$IMG" "$MNT"
  trap 'sync; umount "$MNT" 2>/dev/null || true' EXIT
fi

# 2. Configure hostname & fstab
echo "mia3-arch" > "$MNT/etc/hostname"
cat > "$MNT/etc/fstab" <<'EOF'
# Arch Linux ARM on Xiaomi Mi A3 (loopback on ESP)
tmpfs /tmp tmpfs defaults,nosuid,nodev 0 0
EOF

# 2b. Stability module blacklist (keep efifb + USB gadget alive)
mkdir -p "$MNT/etc/modprobe.d"
cat > "$MNT/etc/modprobe.d/mia3-blacklist.conf" <<'EOF'
# Mi A3 SM6125 Arch Linux ARM stability blacklist (keep efifb + USB gadget alive)
blacklist msm
install msm /bin/true
blacklist panel_samsung_s6e8fc0_m1906f9
install panel_samsung_s6e8fc0_m1906f9 /bin/true
blacklist qcom_pmic_tcpm
install qcom_pmic_tcpm /bin/true
blacklist tcpm
install tcpm /bin/true
blacklist qcom_q6v5_pas
install qcom_q6v5_pas /bin/true
blacklist qcom_q6v5_mss
install qcom_q6v5_mss /bin/true
blacklist qcom_q6v5_wcss
install qcom_q6v5_wcss /bin/true
blacklist qcom_wcnss_pil
install qcom_wcnss_pil /bin/true
blacklist venus_core
install venus_core /bin/true
blacklist venus_dec
install venus_dec /bin/true
blacklist venus_enc
install venus_enc /bin/true
EOF

# 3. Guarantee OpenSSH root login & sshd.service enablement (OpenSSH is first-match-wins!)
mkdir -p "$MNT/etc/ssh/sshd_config.d"
cat > "$MNT/etc/ssh/sshd_config.d/00-mia3-usb.conf" <<'EOF'
PermitRootLogin yes
PasswordAuthentication yes
EOF
if [ -f "$MNT/etc/ssh/sshd_config" ] && ! grep -q '^Include /etc/ssh/sshd_config.d/\*\.conf' "$MNT/etc/ssh/sshd_config"; then
  sed -i '1i Include /etc/ssh/sshd_config.d/*.conf' "$MNT/etc/ssh/sshd_config"
fi
[ -f "$MNT/usr/lib/systemd/system/sshd.service" ] || { echo "ERROR: sshd.service missing in Arch rootfs" >&2; exit 1; }
mkdir -p "$MNT/etc/systemd/system/multi-user.target.wants"
ln -sf /usr/lib/systemd/system/sshd.service "$MNT/etc/systemd/system/multi-user.target.wants/sshd.service"

# 4. Systemd-networkd config matching our fixed USB ECM MAC BEFORE en.network (survives udev rename + runs DHCPServer for PC!)
mkdir -p "$MNT/etc/systemd/network"
cat > "$MNT/etc/systemd/network/10-mia3-usb.network" <<'EOF'
[Match]
MACAddress=02:61:25:a3:10:01

[Network]
Address=172.16.42.1/24
DHCPServer=yes
ConfigureWithoutCarrier=yes

[DHCPServer]
PoolOffset=1
PoolSize=10
EmitDNS=no
EmitRouter=no
EOF

# 5. USB Gadget setup script with 10s UDC polling loop (systemd-networkd handles IP & DHCP)
cat > "$MNT/usr/local/sbin/mia3-usb-gadget.sh" <<'EOF'
#!/bin/sh
set -eu
modprobe libcomposite || true
modprobe u_ether || true
modprobe usb_f_ecm || true
mountpoint -q /sys/kernel/config || mount -t configfs configfs /sys/kernel/config

UDC=""
for i in $(seq 1 20); do
  UDC=$(ls /sys/class/udc 2>/dev/null | head -1 || true)
  [ -n "$UDC" ] && break
  sleep 0.5
done
[ -n "$UDC" ] || { echo "mia3-usb-gadget: no UDC after 10s" >&2; exit 1; }

G=/sys/kernel/config/usb_gadget/g1
if [ ! -d "$G" ]; then
  mkdir -p "$G/strings/0x409" "$G/configs/c.1/strings/0x409" "$G/functions/ecm.usb0"
  echo 0x18D1 > "$G/idVendor"
  echo 0xD002 > "$G/idProduct"
  echo 0x0200 > "$G/bcdUSB"
  echo "Xiaomi" > "$G/strings/0x409/manufacturer"
  echo "Mi A3 Arch Linux ARM" > "$G/strings/0x409/product"
  echo "a085d4d6d474" > "$G/strings/0x409/serialnumber"
  echo "USB Ethernet" > "$G/configs/c.1/strings/0x409/configuration"
  echo 500 > "$G/configs/c.1/MaxPower"
  echo "02:61:25:a3:10:01" > "$G/functions/ecm.usb0/dev_addr"
  echo "02:61:25:a3:10:02" > "$G/functions/ecm.usb0/host_addr"
  ln -sf "$G/functions/ecm.usb0" "$G/configs/c.1/"
  sleep 0.3
  echo "$UDC" > "$G/UDC"
fi
EOF
chmod +x "$MNT/usr/local/sbin/mia3-usb-gadget.sh"

cat > "$MNT/etc/systemd/system/mia3-usb-gadget.service" <<'EOF'
[Unit]
Description=Xiaomi Mi A3 USB Gadget Network (172.16.42.1)
After=local-fs.target systemd-udevd.service
Before=network.target sshd.service

[Service]
Type=oneshot
RemainAfterExit=yes
ExecStart=/usr/local/sbin/mia3-usb-gadget.sh

[Install]
WantedBy=multi-user.target
EOF
ln -sf /etc/systemd/system/mia3-usb-gadget.service "$MNT/etc/systemd/system/multi-user.target.wants/mia3-usb-gadget.service"
rm -f "$MNT/etc/systemd/system/network-online.target.wants/systemd-networkd-wait-online.service" 2>/dev/null || true

sync
umount "$MNT"
trap - EXIT

# 6. Build Arch loopback-boot initramfs using pure-sysfs PARTNAME=esp lookup (zero blkid dependency!)
AINIT="$ARCHDIR/initramfs-arch"
rm -rf "$AINIT"
cp -a "$RESCUE_DIR/initramfs-root" "$AINIT"
cat > "$AINIT/init" <<'EOF'
#!/bin/busybox ash
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
/bin/busybox --install -s
mkdir -p /proc /sys /dev /run /mnt/esp /sysroot
mount -t proc proc /proc
mount -t sysfs sysfs /sys
mount -t devtmpfs devtmpfs /dev 2>/dev/null || true
log() { echo "<3>[ARCH-BOOT] $*" > /dev/kmsg 2>/dev/null || true; }

find_part() {
  for u in /sys/block/sd*/sd*/uevent; do
    [ -f "$u" ] || continue
    if grep -qx "PARTNAME=$1" "$u"; then
      dev=$(sed -n 's/^DEVNAME=//p' "$u")
      [ -b "/dev/$dev" ] && echo "/dev/$dev" && return 0
    fi
  done
  return 1
}

log "Waiting for UFS ESP partition (PARTNAME=esp)..."
ESP=""
for i in $(seq 1 20); do
  mdev -s 2>/dev/null || true
  ESP=$(find_part esp || true)
  [ -n "$ESP" ] && [ -b "$ESP" ] && break
  sleep 0.5
done
[ -n "$ESP" ] || { log "ERROR: ESP partition not found!"; exec /bin/sh; }
mount -t vfat -o rw "$ESP" /mnt/esp || { log "ERROR: Failed to mount ESP $ESP"; exec /bin/sh; }
IMG=/mnt/esp/EFI/ArchLinux/rootfs.img
[ -f "$IMG" ] || { log "ERROR: Missing $IMG on ESP!"; exec /bin/sh; }
LOOP=$(losetup -f)
losetup "$LOOP" "$IMG" || { log "ERROR: losetup failed"; exec /bin/sh; }
mount -t ext4 -o rw,relatime "$LOOP" /sysroot || { log "ERROR: Failed to mount ext4 rootfs"; exec /bin/sh; }
mkdir -p /sysroot/mnt/esp
mount --move /mnt/esp /sysroot/mnt/esp 2>/dev/null || true
log "Switching root to Arch Linux ARM ($LOOP)..."
exec switch_root /sysroot /sbin/init
EOF
chmod +x "$AINIT/init"
qemu-aarch64 -L "$AINIT" "$AINIT/bin/busybox" ash -n "$AINIT/init"
(cd "$AINIT" && find . -print0 | cpio --null -o -H newc --quiet | zstd -12 -T0 > "$ARCHDIR/arch-initramfs.cpio.zst")

python3 - "$ARCHDIR" "$RESCUE_DIR" <<'PY'
import hashlib, struct, sys
from pathlib import Path
arch = Path(sys.argv[1])
res = Path(sys.argv[2])
kernel = (res / "esp-files/EFI/LaurelRescue/vmlinuz").read_bytes() + (res / "esp-files/EFI/LaurelRescue/sm6125-xiaomi-laurel-sprout.dtb").read_bytes()
ramdisk = (arch / "arch-initramfs.cpio.zst").read_bytes()
psize = 4096
cmdline = b"console=tty0 consoleblank=0 clk_ignore_unused pd_ignore_unused regulator_ignore_unused"
def pad(b):
    rem = len(b) % psize
    return b if rem == 0 else b + b"\x00" * (psize - rem)
sha = hashlib.sha1()
sha.update(kernel); sha.update(struct.pack("<I", len(kernel)))
sha.update(ramdisk); sha.update(struct.pack("<I", len(ramdisk)))
sha.update(b""); sha.update(struct.pack("<I", 0))
hdr = struct.pack("<8s10I16s512s32s1024s", b"ANDROID!", len(kernel), 0x8000, len(ramdisk), 0x1000000, 0, 0xf00000, 0x100, psize, 0, 0, b"laurel-arch", cmdline, sha.digest() + b"\x00"*12, b"")
out = arch / "esp-files/EFI/ArchLinux/arch-boot.img"
out.write_bytes(pad(hdr) + pad(kernel) + pad(ramdisk))
print(f"Packed {out} ({out.stat().st_size} bytes)")
PY
ls -lh "$ARCHDIR/esp-files/EFI/ArchLinux/"

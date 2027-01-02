# Installing Windows 10 ARM64 on Xiaomi Mi A3 (`laurel_sprout` / SM6125)

This step-by-step guide explains **exactly how to partition UFS storage, deploy Windows 10 Pro ARM64, configure `BCD` / `BCD.windows`, install the native touchscreen driver (`LaurelTouch.sys`), and boot Windows cleanly** on Xiaomi Mi A3 using release **`v53`** or newer.

> [!CAUTION]
> **Read before starting — avoid bricking your device:**
> - **Back up all personal data** first: shrinking `userdata` (`sda15`) erases Android user data.
> - **Back up critical partitions** before touching anything: `boot_a`, `boot_b`, `dtbo_b`, `persist`, `modemst1`, `modemst2`, `fsg`.
> - **NEVER flash UEFI to `boot_a`!** Always keep stock Android on slot `a` (`boot_a`) as your instant recovery fallback, and flash UEFI **only to `boot_b`**.
> - **NEVER delete or resize `sda1`–`sda14`** (`persist`, `system_a/b`, `metadata`, etc.) or touch `sde` critical firmware partitions. Only `sda15` (`userdata`) is shrunk to create `sda16` (`esp`) and `sda17` (`win`).

---

## 0. Requirements

1. **Xiaomi Mi A3 (`laurel_sprout`)** with an **unlocked bootloader** (64 GB or 128 GB UFS variant).
2. **Custom Recovery with root ADB shell & `parted`/`sgdisk`** (e.g. TWRP / OrangeFox / SHRP) — or this repo's embedded USB Rescue Linux (included in `boot-laurel_sprout-with-rescue.img`).
3. **Windows 10 Pro ARM64 ISO / WIM** — **22H2 build `19045.x`** (recommended & hardware-verified; Windows 10 19041/19045 inbox `storufs.sys` works natively with ACPI `QCOM24A5`).
4. **Release `v53` files** from [GitHub Releases (`v53`)](https://github.com/zheniasvinar-dev/mi-a3-uefi-windows-arch/releases/tag/v53):
   - `boot-laurel_sprout-with-rescue.img` — UEFI firmware (`QCOM24A5` UFS + `LAUR3518` touchscreen + SimpleInit menu + embedded USB rescue)
   - `LaurelTouch-signed.sys` — Native 5-finger FocalTech FT3518 Windows 10 ARM64 touchscreen driver
   - `laurel-test.crt` — Public test-signing certificate for `LaurelTouch-signed.sys`
5. **PC** with `adb` and `fastboot` installed (Windows PC with `dism`/`bcdboot`, or Linux PC with `wimlib-imagex`).

> **Note:** On Xiaomi Mi A3, ABL **rejects `fastboot boot`** (`unknown command`). You must flash UEFI directly to `boot_b`.

---

## 1. Back Up `boot_a` and `boot_b`

Boot into TWRP / Recovery with root ADB and back up both boot slots to your PC:

```bash
adb shell "dd if=/dev/block/by-name/boot_a of=/tmp/boot_a.img bs=1M"
adb shell "dd if=/dev/block/by-name/boot_b of=/tmp/boot_b.img bs=1M"
adb pull /tmp/boot_a.img ./boot_a.img
adb pull /tmp/boot_b.img ./boot_b.img
```

Verify both files are 64 MiB (`67,108,864` bytes) and keep them safe.

---

## 2. Partitioning UFS (`/dev/block/sda`) for Windows

### Why people get stuck on partitioning
Xiaomi Mi A3 uses **4Kn UFS storage** (**4096-byte logical sectors**, NOT 512-byte!). On stock Mi A3, `/dev/block/sda` has partitions `1..15`, where `sda15` is `userdata` spanning the rest of the disk:

| Partition | Device Node | Name | Filesystem | Type / Flag | Recommended Size |
| --- | --- | --- | --- | --- | --- |
| `1..14` | `/dev/block/sda1..14` | Stock (`ssd`, `persist`, `system_a/b`, `metadata`...) | **DO NOT TOUCH** | Stock | Stock |
| **`15`** | `/dev/block/sda15` | `userdata` | `ext4` / `f2fs` | Linux data | Remainder (e.g. ~18–25 GB on 64 GB, ~60+ GB on 128 GB) |
| **`16`** | `/dev/block/sda16` | **`esp`** | **FAT32 (4096B sector)** | **EFI System (`esp` / `ef00`)** | **512 MB** (or **4 GB** if dual-booting Arch Linux / WinPE) |
| **`17`** | `/dev/block/sda17` | **`win`** | **NTFS (4096B sector/cluster)** | **Microsoft Basic Data (`0700`)** | **24–32 GB** (64 GB model) / **40–64 GB** (128 GB model) |

> [!IMPORTANT]
> - Partition `16` (`esp`) **must** have the **EFI System Partition (`esp` / `ef00`)** flag set — otherwise UEFI/SimpleInit and `bootmgfw.efi` will not find your EFI System Partition!
> - Keep `esp` **at least 300 MB** (512 MB recommended for Windows-only; **4 GB** if you also want to put WinPE `boot.wim` or Arch Linux ARM on ESP).
> - Keep `win` **at least 24 GB** so Windows 10 ARM64 has room to boot, run first-boot setup, and create its pagefile.

### Exact `parted` Commands (via `adb shell` in TWRP / Recovery)

1. Open an ADB shell and inspect your exact disk size and `sda15` start/end:
   ```bash
   adb shell
   parted /dev/block/sda unit GB print
   ```
   Check the exact **Start** of partition `15` (`userdata`) and the total **Disk `/dev/block/sda`** size (for example, `59.4GB` on a 64 GB Mi A3 or `123GB` on a 128 GB Mi A3).

2. Unmount `/data` (if mounted) so `sda15` is not in use:
   ```bash
   umount /data /sdcard 2>/dev/null || true
   ```

3. Delete `15` (`userdata`) and recreate `15` (`userdata`), `16` (`esp`), and `17` (`win`).

   **Example for 64 GB Mi A3** (assuming `userdata` starts at e.g. `11.6GB` and disk ends at `59.4GB` — **replace `11.6GB` with YOUR exact `Start` from `parted print`!**):
   ```bash
   parted /dev/block/sda
   (parted) rm 15
   (parted) mkpart userdata ext4 11.6GB 31.0GB
   (parted) mkpart esp fat32 31.0GB 31.5GB
   (parted) mkpart win ntfs 31.5GB 59.4GB
   (parted) set 16 esp on
   (parted) print
   (parted) quit
   ```
   *(If you want 4 GB ESP for Arch Linux + WinPE too, make `esp` `31.0GB` to `35.0GB` and `win` `35.0GB` to `59.4GB` — ~24.4 GB for Windows, which is our exact hardware-verified layout!)*

   **Example for 128 GB Mi A3** (assuming `userdata` starts at `11.6GB` and disk ends at `123GB` — **replace `11.6GB` and `123GB` with YOUR exact `parted print` values!**):
   ```bash
   parted /dev/block/sda
   (parted) rm 15
   (parted) mkpart userdata ext4 11.6GB 62.0GB
   (parted) mkpart esp fat32 62.0GB 63.0GB
   (parted) mkpart win ntfs 63.0GB 123GB
   (parted) set 16 esp on
   (parted) print
   (parted) quit
   ```

4. **Reboot Recovery once** (or run `partprobe /dev/block/sda`) so `/dev/block/sda16` (`by-name/esp`) and `/dev/block/sda17` (`by-name/win`) appear cleanly.

5. **Format the new partitions (4Kn-safe!):**
   ```bash
   # Format ESP (FAT32, 4096-byte sectors)
   mkfs.fat -F 32 -s 1 -S 4096 -n ESP /dev/block/sda16

   # Format Windows partition (NTFS, 4096-byte sector & cluster size)
   mkfs.ntfs -f -s 4096 -c 4096 -L Windows /dev/block/sda17

   # Optional: format resized Android userdata if keeping Android on slot a
   mke2fs -t ext4 /dev/block/sda15
   ```
   *(If your recovery does not include `mkfs.fat` / `mkfs.ntfs`, you can format them from a Windows PC via Mass Storage Mode or WinPE `diskpart`: `format quick fs=fat32 label=ESP` and `format quick fs=ntfs unit=4096 label=Windows`.)*

---

## 3. Deploying Windows 10 Pro ARM64 to `win` (`sda17`) and Boot Files to `esp` (`sda16`)

### Method A — From a Windows PC (Recommended / Easiest)

1. Expose `/dev/block/sda` to your Windows PC using **TWRP Mass Storage Mode** (`msc.sh` / USB gadget mass storage) or boot into **WinPE** on the phone.
2. Open **Command Prompt as Administrator** and assign drive letters in `diskpart`:
   ```cmd
   diskpart
   list disk
   select disk <Mi A3 UFS disk number>
   list partition
   select partition 16
   assign letter=Y
   select partition 17
   assign letter=X
   exit
   ```
   Verify `Y:` is your `ESP` (FAT32) and `X:` is your `Windows` (NTFS) partition!
3. Check the image index inside your Windows 10 ARM64 `install.wim` (or `install.esd`):
   ```cmd
   dism /Get-WimInfo /WimFile:D:\sources\install.wim
   ```
4. Apply **Windows 10 Pro ARM64** (replace `/Index:6` with the Pro index shown above, usually `1` for single-edition WIM or `6` for multi-edition ESD/ISO):
   ```cmd
   dism /Apply-Image /ImageFile:D:\sources\install.wim /Index:6 /ApplyDir:X:\
   ```
5. Create the UEFI boot files and `BCD` on `Y:` (`esp`):
   ```cmd
   bcdboot X:\Windows /s Y: /f UEFI
   ```
6. **Enable Test Signing & Disable Integrity Checks** (required for our self-signed native touchscreen driver `LaurelTouch.sys`!):
   ```cmd
   bcdedit /store Y:\EFI\Microsoft\Boot\BCD /set {default} testsigning on
   bcdedit /store Y:\EFI\Microsoft\Boot\BCD /set {default} nointegritychecks on
   bcdedit /store Y:\EFI\Microsoft\Boot\BCD /set {bootmgr} testsigning on
   bcdedit /store Y:\EFI\Microsoft\Boot\BCD /set {bootmgr} nointegritychecks on
   ```
7. **CRITICAL — Copy `BCD` to `BCD.windows`!**
   > [!WARNING]
   > SimpleInit's `LaurelMenu` automatically copies `\EFI\Microsoft\Boot\BCD.windows` over `\EFI\Microsoft\Boot\BCD` every time you pick **`Windows 10`** in the UEFI Boot Menu (so dual-booting Windows 10 and WinPE works seamlessly).
   > **If you skip this copy, an older `BCD.windows` will overwrite your `BCD` and disable `Test Mode`!**
   ```cmd
   copy /Y Y:\EFI\Microsoft\Boot\BCD Y:\EFI\Microsoft\Boot\BCD.windows
   del /F /Q Y:\EFI\Microsoft\Boot\BCD.LOG* 2>nul
   ```

### Method B — From a Linux PC (Offline Scripts)

This repository includes automated offline preparation scripts under `edk2-msm/scripts/`:
1. Download & verify official Windows 10 Pro ARM64 ESD -> WIM:
   ```bash
   python3 edk2-msm/scripts/prepare-full-windows.py --output artifacts/windows-full
   ```
2. Apply `install.wim` to a 4Kn NTFS image (`wimlib-imagex`) and build a GPT-bound `BCD` + `BCD.windows` with `prepare-windows-volume.py`, `prepare-full-windows-bcd.py`, and `prepare-full-windows-boot.py`.

---

## 4. Installing the Native Touchscreen Driver (`LaurelTouch.sys`)

Without `LaurelTouch.sys`, Windows 10 will boot to Desktop, but you will have **no touch input** (and Windows USB Host is still experimental). Installing `LaurelTouch.sys` offline **before first boot** gives you full 5-finger multi-touch right from the Desktop!

### Step 4.1 — Copy the Signed Driver
Copy `LaurelTouch-signed.sys` from [Release `v53`](https://github.com/zheniasvinar-dev/mi-a3-uefi-windows-arch/releases/tag/v53) to:
```
X:\Windows\System32\drivers\LaurelTouch.sys
```

### Step 4.2 — Install the Test Certificate (`laurel-test.crt`) Offline
On a Windows PC (Admin CMD), load the phone's offline `SOFTWARE` hive, or import `laurel-test.crt` once Windows/WinPE is running.

**Offline on a Windows PC (recommended):**
First install `laurel-test.crt` into a temporary registry or export its `Blob` from your PC after running:
```cmd
certutil -addstore Root laurel-test.crt
certutil -addstore TrustedPublisher laurel-test.crt
```
Then copy the certificate key `603329DC2C5443BD92B1AEBC3A9E1A60FFECAD0D` into the phone's offline `X:\Windows\System32\config\SOFTWARE` hive under BOTH:
- `Microsoft\SystemCertificates\ROOT\Certificates\603329DC2C5443BD92B1AEBC3A9E1A60FFECAD0D`
- `Microsoft\SystemCertificates\TrustedPublisher\Certificates\603329DC2C5443BD92B1AEBC3A9E1A60FFECAD0D`

```cmd
reg load HKLM\OFF_SW X:\Windows\System32\config\SOFTWARE
reg copy "HKLM\SOFTWARE\Microsoft\SystemCertificates\ROOT\Certificates\603329DC2C5443BD92B1AEBC3A9E1A60FFECAD0D" "HKLM\OFF_SW\Microsoft\SystemCertificates\ROOT\Certificates\603329DC2C5443BD92B1AEBC3A9E1A60FFECAD0D" /s /f
reg copy "HKLM\SOFTWARE\Microsoft\SystemCertificates\TrustedPublisher\Certificates\603329DC2C5443BD92B1AEBC3A9E1A60FFECAD0D" "HKLM\OFF_SW\Microsoft\SystemCertificates\TrustedPublisher\Certificates\603329DC2C5443BD92B1AEBC3A9E1A60FFECAD0D" /s /f
reg unload HKLM\OFF_SW
```
*(You can afterwards remove the test cert from your host PC with `certutil -delstore Root 603329DC2C5443BD92B1AEBC3A9E1A60FFECAD0D` and `certutil -delstore TrustedPublisher 603329DC2C5443BD92B1AEBC3A9E1A60FFECAD0D`.)*

### Step 4.3 — Register `LaurelTouch` Service & `ACPI\LAUR3518\0` in Offline `SYSTEM` Hive
Save the following as `laurel-touch.reg`:

```ini
Windows Registry Editor Version 5.00

[HKEY_LOCAL_MACHINE\OFF_SYS\ControlSet001\Services\LaurelTouch]
"Type"=dword:00000001
"Start"=dword:00000003
"ErrorControl"=dword:00000001
"ImagePath"=hex(2):5c,00,53,00,79,00,73,00,74,00,65,00,6d,00,52,00,6f,00,6f,00,74,00,5c,00,53,00,79,00,73,00,74,00,65,00,6d,00,33,00,32,00,5c,00,64,00,72,00,69,00,76,00,65,00,72,00,73,00,5c,00,4c,00,61,00,75,00,72,00,65,00,6c,00,54,00,6f,00,75,00,63,00,68,00,2e,00,73,00,79,00,73,00,00,00
"DisplayName"="Xiaomi Mi A3 FocalTech FT3518 Touchscreen"
"Group"="Extended Base"

[HKEY_LOCAL_MACHINE\OFF_SYS\ControlSet001\Control\Class\{745a17a0-74d3-11d0-b6fe-00a0c90f57da}\0099]
"DriverDesc"="Xiaomi Mi A3 FocalTech FT3518 Touchscreen"
"ProviderName"="Xiaomi / FocalTech"
"MatchingDeviceId"="ACPI\\LAUR3518"
"DriverVersion"="1.0.0.0"

[HKEY_LOCAL_MACHINE\OFF_SYS\ControlSet001\Enum\ACPI\LAUR3518\0]
"Service"="LaurelTouch"
"ClassGUID"="{745a17a0-74d3-11d0-b6fe-00a0c90f57da}"
"Class"="HIDClass"
"Driver"="{745a17a0-74d3-11d0-b6fe-00a0c90f57da}\\0099"
"ConfigFlags"=dword:00000000
"Capabilities"=dword:00000030
"DeviceDesc"="Xiaomi Mi A3 FocalTech FT3518 Touchscreen"
"Mfg"="Xiaomi / FocalTech"
"HardwareID"=hex(7):41,00,43,00,50,00,49,00,5c,00,56,00,45,00,4e,00,5f,00,4c,00,41,00,55,00,52,00,26,00,44,00,45,00,56,00,5f,00,33,00,35,00,31,00,38,00,00,00,41,00,43,00,50,00,49,00,5c,00,4c,00,41,00,55,00,52,00,33,00,35,00,31,00,38,00,00,00,2a,00,4c,00,41,00,55,00,52,00,33,00,35,00,31,00,38,00,00,00,00,00

[HKEY_LOCAL_MACHINE\OFF_SYS\ControlSet001\Control\Session Manager\Power]
"HiberbootEnabled"=dword:00000000
```

Import it into the phone's offline `SYSTEM` hive:
```cmd
reg load HKLM\OFF_SYS X:\Windows\System32\config\SYSTEM
reg import laurel-touch.reg
reg unload HKLM\OFF_SYS
```

> **Note:** If you edit `SYSTEM` or `SOFTWARE` offline from Linux (`hivex`), always delete stale `SYSTEM.LOG1`/`SYSTEM.LOG2` or `SOFTWARE.LOG1`/`SOFTWARE.LOG2` so Windows does not replay an older transaction log over your edits.

---

## 5. Flash UEFI (`v53`) to `boot_b` and Boot Windows 10

1. Reboot the phone into **Fastboot Mode** (`Power + Volume Down`).
2. Switch active slot to **`b`** and flash `boot-laurel_sprout-with-rescue.img` **only to `boot_b`**:
   ```bash
   fastboot set_active b
   fastboot flash boot_b boot-laurel_sprout-with-rescue.img
   fastboot reboot
   ```
3. Wait **~10–20 seconds**. The **SimpleInit Graphical UEFI Boot Menu** will appear.
4. Navigate using **Volume Up / Volume Down + Power** (or directly with the **touchscreen**!) and select **`Windows 10`**.
5. First boot ("Getting devices ready" / "Starting services") takes **2–4 minutes** and will reboot once automatically. On the second boot, select **`Windows 10`** again in the UEFI Menu.
6. On the Desktop, verify:
   - **`Test Mode`** watermark in the bottom-right corner (`TESTSIGNING=ON` active);
   - **5-finger touchscreen** working smoothly across the entire `720×1560` screen!

> **Tip (Bypassing Windows OOBE):** If Windows Setup stalls on OOBE ("Windows Setup could not configure Windows to run on this computer's hardware" — common on ARM64 without network/pre-created account), see `edk2-msm/scripts/fix-win10-oobe.sh` which pre-completes `Setup\Status` and creates a local Administrator account offline.

---

## 6. Troubleshooting & FAQ

### Phone boots back to Android after ~7 UEFI reboots
Qualcomm's A/B bootloader (`ABL`) decrements `slot-retry-count:b` on every boot unless Android marks `boot_b` as `successful=1`. After 7 boots, ABL falls back to `slot a` (Android).
- **Quick fix (2 seconds):** Hold `Power + Volume Down` to enter Fastboot and run:
  ```bash
  fastboot set_active b
  fastboot reboot
  ```
- **Permanent fix:** From USB Rescue Linux / Arch Linux, set the GPT `successful` flag (bit 54) on `/dev/sde32` (`boot_b`) in both Primary and Backup GPT headers (keep a backup of `/dev/sde` GPT first!).

### Touch does not work and there is NO `Test Mode` watermark
You modified `\EFI\Microsoft\Boot\BCD` without copying it to **`\EFI\Microsoft\Boot\BCD.windows`**. SimpleInit copied the old `BCD.windows` back over `BCD`. Re-run Step 3.6 and 3.7 (`copy /Y BCD BCD.windows`) and delete `BCD.LOG*`.

### `INACCESSIBLE_BOOT_DEVICE` (`0x7B`)
Make sure:
1. You flashed **`v53`** (or `v42+`) UEFI — older UEFI images did not expose ACPI `UFS0` (`QCOM24A5`, `0x04804000`, `0x14000`, GSIV 388).
2. You deployed **Windows 10 ARM64 (19041 / 19045)** whose inbox `storufs.sys` matches `ACPI\QCOM24A5`.
3. Partition `17` (`win`) was formatted with **4096-byte sectors** (`4Kn`) matching Mi A3 UFS.

### How to return to stock Android at any time
Hold `Power + Volume Down` -> Fastboot:
```bash
fastboot set_active a
fastboot reboot
```
Because `boot_a` was never touched, stock Android boots immediately (re-format `userdata` if you shrank `sda15`).

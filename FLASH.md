# Controlled boot-only testing

The connected phone was independently identified as Xiaomi Mi A3 (`laurel_sprout`), bootloader unlocked, active slot b. Both boot partitions are 0x4000000 bytes. These are session observations, not assumptions for a new phone.

## Probe and backup

```sh
python3 edk2-msm/scripts/laurelctl.py probe --serial DEVICE_SERIAL
python3 edk2-msm/scripts/laurelctl.py backup --serial DEVICE_SERIAL
```

Backup requires a root ADB shell in recovery or Android. The script compares full partition size and device-side SHA256 with the received image, refuses overwriting backups, and creates a serial-bound manifest. In this session full boot_a/boot_b images and device hashes are in `backups/`; the verified manifest is `backups/manifest.json`.

## Temporary boot

```sh
./test.sh --boot --serial DEVICE_SERIAL --manifest backups/manifest.json artifacts/boot-laurel_sprout.img
```

The tested Mi A3 ABL rejects `fastboot boot` with `unknown command`. A successful transfer before this rejection is not a boot.

## Flash a reviewed test image

```sh
./flash.sh --serial DEVICE_SERIAL --partition boot_b \
  --manifest backups/manifest.json artifacts/boot-laurel_sprout.img
fastboot -s DEVICE_SERIAL reboot
```

`flash.sh` accepts only boot_a or boot_b, requires exactly the enrolled phone, rechecks product/unlocked state/slot/partition sizes and bootloader battery threshold, verifies the backup manifest, and structurally validates the image before sending it. It never changes the slot, erases partitions or writes bootloader-critical firmware. Reboot is a separate visible action.

Keep boot_a intact during this experiment. The script does not automatically boot, format, repartition or install Windows. The UFS experiment has a separate image path; use its actual validation/checksums before choosing it.

## Observe and record

A boot is confirmed by execution evidence: a distinct diagnostic pattern, readable PrePi/DXE text, a Shell prompt, protocol diagnostics or a Windows screen. Fastboot `OKAY` proves only a transfer/write. Record image SHA256, observed screen text and USB state. Preserve each experiment under `artifacts/v*/` and `logs/`.

Power + Volume Down returns the tested phone to Fastboot. If USB is absent, identify the actual screen/mode and reconnect the cable; do not run an unrestricted writer against another device.

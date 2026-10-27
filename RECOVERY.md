# Mi A3 recovery for this experiment

Current checkpoint (2026-10-26): original boot_b was restored after the v22 GUI
test and independently rehashed in recovery. Final boot_a and boot_b SHA256 both
match `backups/manifest.json`; see `logs/usb-final-recovery-state.txt`. Root ADB
works and the phone remains in recovery. Neither v23 nor v24 USB firmware was
flashed. The software/VM audit did not change any phone files or partitions.

## Tested path

The original boot_b was restored after the v02 test, recovery booted successfully, and reading boot_b in recovery produced exactly the original SHA256:

`07cc041915153ea9f9fd6dede1636c51e5bee0673ede102ca8341b81c33f0922`

boot_a is also fully backed up and was not modified. Backups preserve the user's installed boot/recovery images (NetHunter/Lineage), not a claim of factory-stock Android.

```sh
python3 edk2-msm/scripts/laurelctl.py restore --serial DEVICE_SERIAL \
  --partition boot_b --manifest backups/manifest.json
fastboot -s DEVICE_SERIAL reboot recovery
adb -s DEVICE_SERIAL shell sha256sum /dev/block/by-name/boot_b
```

The restore command selects the original image from the verified serial-bound manifest. It cannot write xbl, abl, modem, persist, EFS or GPT. The post-restore readback is essential: a fastboot write result alone is insufficient.

If ADB is unauthorized in Lineage recovery, enable ADB in Advanced and authorize the host if prompted. Sideload mode is insufficient for a shell backup. Keep the phone charged in recovery when the bootloader reports low power.

## Slots

The initial active slot was b; both slots were marked successful. Slot switching was not required or performed. Re-check `fastboot getvar current-slot` before any recovery action. If b is unusable, an intact a can be an alternative, but do not guess its contents or automatically modify slot metadata/GPT.

## If Fastboot is unavailable

Qualcomm EDL/9008 is a possible recovery route, not a guarantee. A compatible, authenticated firehose programmer and sometimes Xiaomi service authorization are required. Availability of an authorized SM6125 programmer for this exact device remains UNKNOWN. No EDL write or critical firmware change has been attempted. Hardware test-point instructions are not validated here.

A factory fastboot package must match laurel_sprout, hardware region, firmware rollback constraints and intended recovery scope. A stock package may include scripts that erase userdata, replace GPT or relock the bootloader. The owner later allowed layout changes, but none were needed or performed; that does not establish that an uninspected factory script matches the intended operation. Do not automatically run `flash_all`, erase userdata or write a programmer from a related Snapdragon device.

The original boot backups are the proven restoration inputs for the tests performed here. A full factory bundle/programmer has not been checksum-validated or used, so this project does not promise recovery from every brick.

## Factory server availability check

A HEAD request to Xiaomi's official bigota host for the indexed Global V12.0.26.0.RFQMIXM fastboot package returned HTTP 503 (CloudFront FunctionExecutionError). See `logs/stock-firmware-head.txt`. No factory archive was downloaded or checksum-validated. Public index listings are not treated as proof that a valid, matching recovery archive is available.

## ESP backup before official WinPE

A complete read-only ESP tar archive was independently SHA256-verified before changing Windows boot files: `backups/esp-before-official-winpe.tar`, with serial/hash details in the adjacent JSON. The deployment journal is `logs/official-winpe-deployment-journal.json`. Replaced files remain at their original paths plus `.pre-codex-winpe19041`. That suffix is a filename suffix, not a partition.

The installer stages and verifies new files before activation. It permits resuming only an interrupted staging operation with zero installed files, and rehashes every original archive member before doing so. A partially activated deployment requires review of the journal and restoring the preserved files or the verified archive from recovery; do not run an unrestricted disk writer. Restoring original boot_b still returns to the original Android/recovery path independently of these ESP test files.

## USB-diagnostic WIM rollback

The newer update only replaced ESP `sources/boot.wim`. Its journal is
`logs/winpe-usb-update-journal.json`, state `INSTALLED_AND_READBACK_VERIFIED`.
Current WIM SHA256 is
`684001c28830124f76cd517e8b72fc699667267cb33fb42defb52862309a01b4`.
The previous working WIM remains on ESP as
`sources/boot.wim.pre-usb-diagnostic-v23`, SHA256
`51c08c87aca0cb5db58eb6c2e28e82ae63d5207722f4e24590415779533c7422`;
an identical local copy is under `artifacts/v18-official-winpe/winpe-media/`.

To roll back in a future recovery session, first recheck serial/product, root
shell, original boot_b and both ESP hashes using a read-only mount. After checking
that the destination preservation filename is unused, remount for writing,
preserve the diagnostic WIM under a new filename, and rename the verified
`.pre-usb-diagnostic-v23` file to `sources/boot.wim`. Sync, unmount, remount
read-only and verify the active WIM equals `51c08c87...`. Preserve the diagnostic
WIM and record the operation. This rollback has not been executed; do not describe
it as a tested restoration. No BCD or partition-table edits are required.

## ADB transport observation

The stable server used for the USB phase was started with `ADB_LIBUSB=1 adb
start-server` after a phone recovery reboot. Earlier offline/Protocol error
failures were intermittent; the backend is not proven to be the sole cause.
Do not reset unrelated host USB devices when troubleshooting this phone.

## GPT capture boundary correction

The acquisition file sda-gpt-primary-before-full-windows.bin contains34physical
4096-byte sectors. This phone's GPT has32entries atLBA2 and first usableLBA6,
so the acquisition also includes ssd and the beginning of persist. Never replay
that entire34-sector file as a GPT restore. The guard now validates header and
entry-array CRCs and compares only protective MBR/header/entry metadata. Recovery
mount-time changes in persist are not partition-layout changes. No GPT restore
or raw persist write has been performed.

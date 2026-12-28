# Dual-Boot Investigation (Read-Only)

Date: 2026-12-28. No flash write, erase, partition change, bootloader change, or SD card write was done.

## Verified facts

- Installed firmware source: `https://github.com/04HM4N/flipper-bruce-dualboot-cardputerADV` (branch `main`).
- Local image: `~/Downloads/cardputer_dualboot_8mb_merged.bin`, 7,380,832 bytes, SHA-256 `86e089faff2239ca53a9e67021f1c9a024d4c2f5c0770066e67b5b487a8a6806`.
- The local image is byte-identical to the upstream `prebuilt/cardputer_dualboot_8mb_merged.bin`.
- The partition table inside the image is byte-identical to upstream `prebuilt/partition-table.bin`.
- Image file ends at `0x709f60`. The rest of the 8 MB flash (`0x709f60`–`0x800000`) is not in the file.
- MattFlix Remote release binary: 1,376,736 bytes (1.313 MB), SHA-256 `974b9afb36d9ff9a753d035b407965d73359fd6396bfb1790a8e33451bbaa3a9`.

## Upstream partition table (8 MB)

| Name | Type | Offset | Size |
| --- | --- | --- | --- |
| nvs | data/nvs | 0x9000 | 0x4000 (16 KB) |
| otadata | data/ota | 0xd000 | 0x2000 (8 KB) |
| phy_init | data/phy | 0xf000 | 0x1000 (4 KB) |
| ota_0 (Flipper port) | app/ota_0 | 0x20000 | 0x300000 (3.000 MB) |
| ota_1 (Bruce) | app/ota_1 | 0x320000 | 0x3f0000 (3.938 MB) |
| spiffs (Bruce LittleFS) | data/spiffs | 0x710000 | 0xc0000 (0.750 MB) |
| storage (FAT) | data/fat | 0x7d0000 | 0x30000 (0.188 MB) |

## Space used

| Image | Size | Slot | Free in slot |
| --- | --- | --- | --- |
| Flipper port | 2,994,528 bytes (2.856 MB) | 3.000 MB | 151,200 bytes (0.144 MB) |
| Bruce | 4,104,032 bytes (3.914 MB) | 3.938 MB | 24,736 bytes (0.024 MB) |
| MattFlix Remote 0.2.0 | 1,376,736 bytes (1.313 MB) | none | — |

Three full firmware images need 8.083 MB. The two application slots hold 6.938 MB.

## Upstream boot architecture

- Stock ESP-IDF bootloader at `0x0`, DIO flash mode. No launcher and no boot menu.
- The bootloader selects `ota_0` or `ota_1` from the `otadata` partition. If `otadata` is blank, it boots `ota_0`.
- Flipper → Bruce: Flipper's Lock menu calls `esp_ota_set_boot_partition()` and reboots into `ota_1`.
- Bruce → Flipper: Bruce erases `otadata` and reboots, so the bootloader falls back to `ota_0`.
- Upstream disables OTA rollback in `sdkconfig.dualboot_8mb`. The last slot selection wins.
- The `storage` partition is shared. Bruce keeps its settings in `spiffs` and `nvs`; Bluetooth bonds are in `nvs`.

## Comparison with the physical device

Not done yet. No serial port is present now. `/dev/cu.usbmodem1101` from the earlier session does not exist. The device must be connected (download mode if needed) before the full 8 MB backup and partition-table read can run.

## Safe alternatives

### 1. Launcher integration

There is no launcher in the upstream image. The stock bootloader only switches between the two OTA slots. Adding a launcher or a third slot needs a new partition table and bootloader work. This is out of bounds and would overwrite the existing layout.

### 2. MattFlix as an app or menu entry inside existing firmware

- Flipper port: apps run as `.fap` files from the SD card under the Flipper OS API. MattFlix Remote uses ESP32 NimBLE HID, M5GFX, and the Arduino core. It cannot run as a normal Flipper FAP without a rewrite, and its 1.313 MB image does not fit in the Flipper slot's 151,200 bytes of headroom anyway.
- Bruce: it is an Arduino ESP32 firmware with its own menus and modules. MattFlix Remote could be merged into a custom Bruce build in theory, but Bruce's slot has only 24,736 bytes free. It cannot hold Bruce plus a 1.313 MB app without shrinking Bruce or changing the partition table.
- Result: no drop-in native app or menu entry is possible with the current partition table and image sizes.

### 3. Reversible SD-card firmware switching

The ESP32-S3 bootloader boots only from SPI flash. It cannot boot an app from the microSD card. The existing upstream dual-boot does not support SD-card switching. Only launcher tools that rewrite the flash and partition table can "load from SD". Not supported and not allowed here.

### 4. Future custom triple-boot build

Not possible without changing the partition table or bootloader:
- There are only two OTA slots. A third app slot needs a custom partition table.
- Free space in the two current app slots is 175,936 bytes in total. MattFlix Remote needs 1,376,736 bytes.
- Moving space from `spiffs` (786,432 bytes), `storage` (196,608 bytes), `nvs` (16,384 bytes), or `otadata` (8,192 bytes) is not enough, and those hold Bruce data, Flipper ext storage, and device settings.
- Flipper and Bruce together use 7.098 MB of the 8 MB flash. Adding MattFlix needs 8.083 MB, which exceeds the chip size.
- The upstream bootloader supports only two OTA slots. A three-slot selector needs a new bootloader or launcher.

## Recovery plan (only after approval)

1. Back up the full chip to a file outside Git:
   `esptool.py --chip esp32s3 --port /dev/cu.usbmodemXXXX --baud 460800 read_flash 0 0x800000 cardputer-adv-backup-YYYYMMDD.bin`
2. Record `shasum -a 256` and file size (must be 8,388,608 bytes).
3. Read the partition table from the backup at `0x8000`, and compare it with the upstream one above.
4. Keep at least two copies outside Git (local and separate drive). Never commit the backup.
5. If a future approved change replaces a slot: write only to that slot with `--flash_mode keep`, never `--erase-all`. Roll back by writing the same slot region from the backup, or the full 8 MB backup at `0x0`.

## Current recommendation

Keep the device as is. Flipper and Bruce stay untouched. Use a second Cardputer ADV for MattFlix Remote testing, or use a slot-replacement plan only with explicit approval and a verified full backup. No software-only integration exists that keeps both firmwares, the partition table, and the bootloader unchanged.

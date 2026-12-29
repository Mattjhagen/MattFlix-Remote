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

## Physical device inspection and backup (2026-12-28)

- Port: `/dev/cu.usbmodem1101`. Chip: ESP32-S3 (QFN56) revision v0.2, embedded flash 8 MB (GD), crystal 40 MHz. Flash ID: manufacturer `0xC8`, device `0x4017`, detected size 8 MB. Flash type in eFuse: quad (DIO mode required).
- Full 8 MB read-only backup, stored outside Git: `~/Developer/MattFlix-Remote-Backups/cardputer-adv-flash-20261228.bin`.
- Size: **8,388,608 bytes**. SHA-256: `c5c681cb11ec5dc62d912c8d4e99a0ccec0fcfd3637c0041c61abeb87eba1377`. Sidecar checksum file `cardputer-adv-flash-20261228.bin.sha256`; `shasum -a 256 -c` passed.
- Read command used: `esptool.py --chip esp32s3 --port /dev/cu.usbmodem1101 --baud 921600 read_flash 0 0x800000 <file>`. The read took 941 s and completed with exit 0. No write or erase was done.
- Device partition table at `0x8000` is **byte-identical** to the upstream table in section above. Actual table: `nvs` 0x9000 0x4000; `otadata` 0xd000 0x2000; `phy_init` 0xf000 0x1000; `ota_0` 0x20000 0x300000; `ota_1` 0x320000 0x3f0000; `spiffs` 0x710000 0xc0000; `storage` 0x7d0000 0x30000.
- Region comparison against the downloaded merged image (missing image tail treated as erased `0xFF`):
  - Bootloader `0x0..0x8000`: identical.
  - Partition table `0x8000..0x9000`: identical.
  - `phy_init`: identical.
  - `ota_0` (Flipper): identical to the merged image and to upstream prebuilt Flipper.
  - `ota_1` (Bruce): identical to the merged image and to upstream `prebuilt/bruce_ota_1.bin`.
  - `storage`: identical (erased).
  - `nvs` `0x9000..0xd000`: differs in 9,536 bytes (device settings and Bluetooth bonds).
  - `otadata` `0xd000..0xf000`: differs in 20 bytes (one written slot selection from on-device switching).
  - `spiffs` `0x710000..0x7d0000`: differs in 59 bytes, 64 bytes used (Bruce LittleFS data).
- Conclusion: the installed Flipper and Bruce images and the partition table are exactly the upstream prebuilt dual-boot image. Differences are only user data in `nvs`, `otadata`, and `spiffs`.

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

## Bruce integration investigation (lightweight MattFlix remote mode)

Goal: add MattFlix remote functions inside Bruce without replacing the standalone MattFlix Remote 0.2.0 firmware target.

### What Bruce already provides

- BLE HID: `lib/Bad_Usb_Lib/BleKeyboard` (NimBLE HID device with keyboard report ID 1 and consumer report ID 2, bonding, battery service). It is exposed through `hid_ble` and `ducky_typer`.
- Menus: BLE menu already has `BLE Keyboard`, `Media Cmds`, `Presenter mode`, and `Bad BLE`.
- Keyboard: Cardputer ADV keyboard is already read by `boards/m5stack-cardputer/interface.cpp` through the TCA8418, with Fn combinations and arrow codes.
- Display: TFT_eSPI and the shared `tft`/`tftWidth`/`tftHeight` API are available for a MattFlix-branded screen.

### Prototype measurement

- Source used: Bruce `main` at commit `2b6ba4d` (tag 1.17, 2026-11-12), built with PlatformIO and the dual-boot `ota_1` partition table (slot 4,128,768 bytes), same DIO settings as upstream dual-boot.
- Baseline Bruce build without the feature: **4,500,432 bytes**. This is 371,664 bytes larger than the 4,128,768-byte `ota_1` slot, and 396,400 bytes larger than the installed prebuilt Bruce (4,104,032 bytes). Current upstream Bruce does **not** fit the dual-boot slot by itself.
- Prototype feature added: a new `MattFlix Remote` menu entry in the BLE menu and a small module that reuses `BleKeyboard`, keyboard input, and TFT drawing. Functions: digits 0–9, arrows (Fn combos), Enter, Backspace → Back, G → Guide, H → Home, Space → Play/Pause, `,` → Rewind, `.` → Fast Forward, `-`/`=` → Volume down/up, M → Mute, Fn+B → Bluetooth reconnect, Fn+Ok → exit. Display: black background, amber `#FFBD59`, white/gray, title "MattFlix Remote", tagline "Your television. Your world.", connection state, last action, and key legend.
- Compiled size with feature: **4,503,936 bytes**. Feature delta: **+3,504 bytes** (0.078% of the slot; 3.6% of the installed prebuilt Bruce's 24,736 free bytes).
- Rewind and Fast Forward: Bruce's `BleKeyboard` consumer report has 16 bits and did not include consumer usages `0xB4`/`0xB3`. The prototype repurposed two unused usages (WWW Home and My Computer) for Rewind and Fast Forward and added matching constants. It compiled with the same final size (the change fit in existing padding). This loses two unused media bits only.

### Fit result

- **Against the installed prebuilt Bruce (4,104,032 bytes in a 4,128,768-byte slot, 24,736 bytes free):** the +3,504-byte feature fits, leaving about 21,232 bytes free, **if** the custom build uses the same upstream Bruce source revision and library versions as the installed prebuilt image. No optional component removal is needed in that case.
- **Against current upstream Bruce 1.17 (4,500,432 bytes):** it does **not** fit even before the feature. About 372 KB of code would need to be removed (plus room for the ~3.5 KB feature), or the partition table would need to change (not allowed). `LITE_VERSION` is not a usable path because it compiles out the BLE keyboard code that this mode reuses.
- The prebuilt overlay image was built around 2026-09-09/10; exact upstream commit is not recorded. The overlay build script clones current `main`, so rebuilding today would produce a larger image that does not fit. Any custom Bruce build must pin the source and library versions.

### Recommended architecture if approved

1. Keep the standalone MattFlix Remote firmware unchanged in this repository.
2. Fork/pin Bruce at the source revision matching the installed prebuilt `ota_1` image (or pin a known fitting revision).
3. Add one small module and one BLE-menu entry as in the prototype. Reuse `BleKeyboard`; extend or repurpose consumer report bits for Rewind/Fast Forward. Keep the device name `MattFlix Remote` (15 characters, fits the library's 15-character limit).
4. Build with the dual-boot partition table, DIO mode, `ota_1` target. Check final `.bin` size is at most 4,128,768 bytes.
5. Snapshots before any future write: this repo's 0.2.0 standalone target stays separate; the current 8 MB backup stays outside Git.
6. Flash only after explicit approval: write only `0x320000` with the new app-only image and `--flash_mode keep`, never `--erase-all`. Roll back by restoring `0x320000` length `0x3f0000` from the 8 MB backup (or the full backup).

### Risks and open points

- Hardware behavior of the Bruce mode is not tested: pairing, reconnect, bonded-host reconnect, display layout, key repeat, and coexistence with Bruce's BLE stack.
- `BleKeyboard` reuses NimBLE; only one BLE owner can run at a time. The mode must fully stop BLE on exit. The existing `ducky_typer` cleanup path is the model.
- NVS holds Bluetooth bonds shared with Flipper/Bruce; do not erase NVS.
- Reconnect in the prototype restarts the HID device and advertising; the host must reconnect. Bond persistence needs a hardware test.

## Implemented pinned integration (2026-12-29, not flashed)

- Branch `feature/bruce-mattflix` adds `integrations/bruce-mattflix/`: a MattFlix Remote mode inside Bruce, a per-instance HID report map (Bruce's default mapping stays unchanged), an overlay patch, a clean-checkout build script, and a copy of the dual-boot partition CSV.
- Pinned source: upstream Bruce commit `600ac2921f7b294a3337fc382dc0711e82d5de6f` (2026-08-27, "ble"). The installed prebuilt image lacks features from later August/September commits, and this is the last commit before them. Its baseline build with pinned libraries is 4,107,140 bytes (fits the 4,128,768-byte slot); the 7 September `fe07bd7` baseline is 4,145,744 bytes and does not fit. The upstream prebuilt does not record an exact source commit, so this is the closest verified fitting source, not a bit-identical match.
- Integrated build size: **4,111,872 bytes** in the 4,128,768-byte `ota_1` slot, leaving **16,896 bytes** free. Baseline `firmware.bin`: 4,107,680 bytes; feature delta about 4.2 KB.
- Built `partitions.bin` is byte-identical to the device backup at `0x8000`. The app-only firmware is DIO, 8 MB, and fits `ota_1`. Build output for review: `~/Developer/MattFlix-Remote-Builds/bruce-mattflix-600ac292-20261229.bin` (SHA-256 `1af542806a2234962bacdf9672d1d726aa03a6f85cf4e9f1b5fe6578a98c1797`).
- Full 8 MB backup re-verified (SHA-256 matches sidecar). No flash write, erase, repartition, NVS change, or SD change was done. Bootloader, partition table, Flipper slot, OTA metadata, and shared NVS are untouched.
- Feature controls, features, exact install/rollback commands, and the keyboard/HID contract for Kali are in `integrations/bruce-mattflix/README.md` and `INSTALL.md`. Hardware behavior is still untested. Do not flash without separate owner approval.

## Current recommendation

Keep the device as is until the owner reviews the integrated build, compatibility findings, and rollback steps. Flipper and Bruce stay untouched. Use a second Cardputer ADV for MattFlix Remote testing, or use a slot-replacement plan only with explicit approval and a verified full backup. The pinned MattFlix mode inside Bruce is built and fits `ota_1`; installing it means replacing the `ota_1` slot (`0x320000`) with the app-only image and keeping the verified backup ready for rollback.

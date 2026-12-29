# MattFlix Remote — Handoff (latest)

Last updated: 2026-12-28
Current milestone: **Milestones 1 and 2 implemented in firmware 0.2.0** (software only; not hardware-tested). Next: physical hardware acceptance (waiting for user approval), then Milestone 3.
Git: `develop` is pushed to `origin/develop` (Milestones 1-2 at `b912033`, scope correction at `382ff85`, Milestone 0 at `cadc5af`). `main` is still at `cadc5af`. Release files for 0.2.0 are in `releases/v0.2.0/`. **No firmware was flashed.**

## Scope correction (2026-12-28)

- Inspected files, changes, and commits at the start of this session: only commit `cadc5af` (Milestone 0), clean working tree, no untracked files.
- The previous generic television remote configuration prompt was intended for the main MattFlix application on Kali, not this firmware repository.
- Work introduced by that prompt was **documentation only**: section B of INTEGRATION-HANDOFF.md, the "Parallel track" in DEVELOPMENT-ROADMAP.md, notes in README.md, and the handoff note. **No misplaced application code** was found in `src/`, `lib/`, or `test/`.
- Nothing was deleted or reset. The document was renamed with `git mv` to MATTFLIX-APP-CONTRACT.md and now holds the separate contract for the main MattFlix application (BLE HID contract, companion API contract, and the preserved input-wizard handoff). The parallel track was removed from the firmware roadmap and the scope notes were corrected in README.md, AGENTS.md, PROTOCOL.md, and this handoff.
- Legitimate firmware work (Milestone 0) is preserved.

## What the firmware does now (version 0.2.0)

- `src/main.cpp`: initializes Cardputer ADV through M5Cardputer with IMU/microphone/speaker disabled; reads the TCA8418 keyboard; handles Remote and Keyboard modes and Fn controls; consumes the key press that wakes the screen; non-blocking 5 ms loop.
- `src/ble_hid.*`: NimBLE HID device, name `MattFlix Remote`, appearance keyboard `0x03C1`, Device Information + Battery + HID services. Report ID 1 = keyboard (9 bytes over GATT), report ID 2 = consumer control (3 bytes over GATT). LE Secure Connections, bonding, Just Works. Auto pairing window (120 s) on first boot with no bonds and with Fn+B; reconnect advertising for bonded hosts only (whitelist); forget host (Fn+F) deletes bonds after disconnect and stops advertising. Tapped keys release after 18 ms; all keys release on mode switch, pairing, forget, and disconnect. HID battery level updates when the level changes.
- `src/midnight_ui.*`: Midnight screen (black, amber `#FFBD59`, white/gray, green/red). Shows branding, mode, Bluetooth state, battery, pairing countdown, reconnect/securing/not-paired states, last action label, and Fn help. Redraws only when the model changes.
- `src/power_manager.*`: battery poll every 10 s (`M5.Power.getBatteryLevel()`, fallback voltage estimate), charging state, dim after 30 s idle, off after 90 s, wake on key press, low-battery warning colors. Pairing keeps the screen awake.
- `lib/mattflix_core/`: version/identity (0.2.0, BLE name, pairing window), actions and display labels, key map (Backspace alias for Back), HID ASCII-to-usage and action-to-HID mapping, debounced input engine with repeat, battery voltage fallback.
- Controls: Fn+B pairing window, Fn+M Remote/Keyboard mode, Fn+F forget host. Backspace is Back because the ADV keyboard has no Esc key.
- Keyboard mode forwards printable ASCII, Enter, Backspace, and Space (with Shift). It does not forward Ctrl, Alt, Tab, arrow keys, or Fn combinations.

## Checks (2026-12-28, after `develop` push)

- `pio run -e cardputer-adv` — **SUCCESS**. RAM 40,224 of 327,680 bytes (12.3%). Flash 1,328,051 of 3,342,336 bytes (39.7%). Firmware binary: `.pio/build/cardputer-adv/firmware.bin` (1,376,736 bytes, SHA-256 `974b9afb36d9ff9a753d035b407965d73359fd6396bfb1790a8e33451bbaa3a9`).
- `pio test -e native` — **PASSED**, 15 of 15 tests in `test/test_core/test_main.cpp`: identity, key map, actions and labels, ASCII/HID usage, action/HID output, repeatable actions, battery fallback, input debounce/release/bounce/multi-key/reset.
- `lib/mattflix_core/library.json` version aligned to `0.2.0`; rebuild gave the same binary SHA-256.
- `git push -u origin develop` — **OK**; `origin/develop` is at `b912033`.
- **No hardware checks were possible**: no Cardputer was connected. Display, keyboard, BLE advertising/pairing/reconnect, battery reading, dim/wake, and HID reports were not tested on a device.
- **No backup was taken and nothing was flashed.**

## Release 0.2.0

- `releases/v0.2.0/mattflix-remote-v0.2.0-cardputer-adv.bin` — application-only image, 1,376,736 bytes, SHA-256 `974b9afb36d9ff9a753d035b407965d73359fd6396bfb1790a8e33451bbaa3a9`.
- `releases/v0.2.0/SHA256SUMS` — checksum file.
- `INSTALL.md` — release file, Bluetooth pairing instructions for Kali/BlueZ, safe-install notes for Flipper/Bruce dual-boot, and the physical hardware acceptance checklist.
- The image has **no bootloader, partition table, or NVS**. This project's default table (`app0` 0x10000, `app1` 0x340000, `spiffs` 0x670000) differs from the dual-boot table. Never flash `bootloader.bin`, `partitions.bin`, or a merged image to the user's device.

## Bruce integration work (2026-12-29, milestone 2)

- Branch `feature/bruce-mattflix` has pushed commits: `85941af` (recovery checkpoint: scaffold, partitions, handoff) and `3155561` (overlay patch, build script, integration README, `.gitignore`). Work is in `integrations/bruce-mattflix/`. No reset, clean, or forced checkout was used. `develop` and standalone 0.2.0 are unchanged.
- Full flash backup re-verified: `~/Developer/MattFlix-Remote-Backups/cardputer-adv-flash-20261228.bin` is 8,388,608 bytes and matches its `.sha256` file. No flash write, erase, repartition, NVS change, or SD change was done.
- Pinned source revision: **`600ac2921f7b294a3337fc382dc0711e82d5de6f`** (2026-08-27 15:51 -0300, "ble"), the last upstream commit before the 28 August UI/BLE additions absent from the installed prebuilt binary. Evidence: the prebuilt lacks "Menu Layout", "Carousel", "SD Files", "SEL open ESC back"; the 7 September `fe07bd7` baseline is 4,145,744 bytes and does not fit the 4,128,768-byte `ota_1` slot.
- Baseline build in `/tmp/bruce-cand600` (600ac + pins + dual-boot config): **4,107,140 bytes** (firmware.bin 4,107,680), fits with 21,088 bytes free. Installed upstream prebuilt is 4,104,032 bytes (24,736 free); it does not record its exact source commit, so 600ac is the closest verified fitting revision, not a bit-identical match.
- Integrated build: **4,111,872 bytes**, fits `ota_1` with **16,896 bytes** free; feature delta about 4.2 KB. SHA-256 `1af542806a2234962bacdf9672d1d726aa03a6f85cf4e9f1b5fe6578a98c1797`. Review candidate saved outside Git at `~/Developer/MattFlix-Remote-Builds/bruce-mattflix-600ac292-20261229.bin` with `.sha256` and build logs. Do not commit binaries.
- Built `partitions.bin` (3,072 bytes) is byte-identical to the device backup at `0x8000`. App image header bytes `e9 07 02 3f` match the installed Bruce image (ESP32-S3, DIO mode, 8 MB, 40 MHz). Image is app-only; flash at `0x320000` only, never merged/factory images.
- Overlay details: per-instance `BleKeyboard::setReportMap()` leaves Bruce's default report map unchanged; only MattFlix mode uses the custom map with Rewind `0xB4` and Fast Forward `0xB3` replacing two unused consumer bits. Mode has Midnight UI, battery percentage, BT status, automatic reconnect after ~1.2 s, numeric channels, W/S channel, A/D navigation, Fn+arrow keys, Select/Back/Guide/Home/Last/Play-Pause/Rewind/FF/Volume/Mute/Start Over/Go Live, Fn+B reconnect, Fn+Ok exit, and on-screen key legend. `build.py` was fixed to check the `ota_1` target partition instead of `ota_0`.
- Standalone checks after changes: `pio test -e native` passed 15/15; `releases/v0.2.0/SHA256SUMS` verified OK. Standalone build target untouched.
- Clean-checkout build script `integrations/bruce-mattflix/build.sh` was verified in `/tmp/bruce-script-run` with `/tmp/pio-venv/bin/pio`: exit 0, SUCCESS, 4,111,872 bytes, 16,896 free. Final review artifact is the clean-script build at `~/Developer/MattFlix-Remote-Builds/bruce-mattflix-600ac292-20261229.bin`, SHA-256 `1af542806a2234962bacdf9672d1d726aa03a6f85cf4e9f1b5fe6578a98c1797` (sidecar `.sha256`; build log `clean-checkout-build.log`). Earlier `/tmp/bruce-cand600` build had the same size but a different hash from build metadata. Both patch apply checks (full and `--baseline`) passed on a clean worktree. Hardware behavior is untested. **No flash without separate approval.**
- Milestone 3 documentation updates (README, INSTALL, DUALBOOT-INVESTIGATION, handoff) are ready to commit and push on `feature/bruce-mattflix`. After that, wait for owner review; do not flash.

## Device backup and Bruce integration investigation (2026-12-28, third pass)

- `/dev/cu.usbmodem1101` was connected. `flash_id`: ESP32-S3 (QFN56) revision v0.2, embedded flash 8 MB (GD), crystal 40 MHz, detected 8 MB, quad (DIO).
- Full 8 MB read-only backup saved outside Git: `~/Developer/MattFlix-Remote-Backups/cardputer-adv-flash-20261228.bin` (8,388,608 bytes, SHA-256 `c5c681cb11ec5dc62d912c8d4e99a0ccec0fcfd3637c0041c61abeb87eba1377`, sidecar `.sha256` verified OK). Read took 941 s; exit 0. **No flash write, erase, repartition, NVS change, or SD change was done.**
- Device partition table is byte-identical to the upstream table. Comparison with the downloaded merged image: bootloader, partition table, `phy_init`, `ota_0` (Flipper), `ota_1` (Bruce), and `storage` are identical. Only `nvs` (9,536 bytes), `otadata` (20 bytes, one written slot selection), and `spiffs` (59 bytes, 64 used) differ. Device `ota_1` equals upstream `prebuilt/bruce_ota_1.bin`.
- Bruce integration prototype (temporary, outside this repo): current upstream Bruce 1.17 `2b6ba4d` with the dual-boot `ota_1` table builds to **4,500,432 bytes**, which is 371,664 bytes over the 4,128,768-byte slot. Adding a lightweight MattFlix mode (`BleKeyboard` reuse, BLE-menu entry, branded display, digits/arrows/select/back/home/guide/play-pause/rewind-FF/volume/mute/reconnect) compiles to **4,503,936 bytes** — a **+3,504-byte** delta. Rewind/Fast Forward need two unused consumer-report bits repurposed; this compiled with no size increase.
- Fit: the feature fits in the installed prebuilt Bruce (4,104,032 in 4,128,768; 24,736 free) only if the custom build pins the same upstream source and library versions (delta 3,504 leaves about 21,232 bytes). Current upstream Bruce does not fit even without the feature; ~372 KB of optional code would need removal. `LITE_VERSION` is not usable because it removes the BLE keyboard. Details in `DUALBOOT-INVESTIGATION.md`.
- Standalone MattFlix Remote 0.2.0 firmware is unchanged and remains a separate build target. No integration code was added to this repo. **Waiting for owner approval before any Bruce modification or flash.**

## Read-only dual-boot verification (2026-12-28, second pass)

- Verified `develop` at `2ad8b96`, clean tree. `pio run -e cardputer-adv` — **SUCCESS** (RAM 40,224 / 327,680, flash 1,328,051 / 3,342,336). Release checksum check passes from `releases/v0.2.0/` (`shasum -a 256 -c SHA256SUMS`: OK); release binary is byte-identical to `.pio/build/cardputer-adv/firmware.bin`, SHA-256 `974b9afb36d9ff9a753d035b407965d73359fd6396bfb1790a8e33451bbaa3a9`.
- **No serial port is present now.** `/dev/cu.usbmodem1101` does not exist; `/dev/cu.usbmodem*` and `/dev/cu.usbserial*` are absent, and `system_profiler SPUSBDataType` / `ioreg` show no Cardputer. **The 8 MB flash backup and the physical partition-table read were not done.** Connect the device (download mode if needed) and repeat the read-only backup step.
- Local image `~/Downloads/cardputer_dualboot_8mb_merged.bin` (7,380,832 bytes, SHA-256 `86e089faff2239ca53a9e67021f1c9a024d4c2f5c0770066e67b5b487a8a6806`) is byte-identical to upstream `04HM4N/flipper-bruce-dualboot-cardputerADV` `prebuilt/cardputer_dualboot_8mb_merged.bin`. Its table at `0x8000` is byte-identical to upstream `prebuilt/partition-table.bin`.
- Upstream architecture (branch `main`): stock ESP-IDF DIO bootloader at `0x0`, **no launcher**, two OTA slots selected by `otadata`; blank `otadata` boots `ota_0` (Flipper). Flipper switches with `esp_ota_set_boot_partition()`; the Bruce patch erases `otadata` to return to Flipper; rollback is disabled.
- Verified table: `nvs` 0x9000 16 KB, `otadata` 0xd000 8 KB, `phy_init` 0xf000 4 KB, `ota_0` 0x20000 3.000 MB (Flipper uses 2,994,528; free 151,200), `ota_1` 0x320000 3.938 MB (Bruce uses 4,104,032; free 24,736), `spiffs` 0x710000 0.750 MB, `storage` 0x7d0000 0.188 MB. Image file ends at `0x709f60`; the tail of flash is not in the file.
- Space proof: Flipper + Bruce + MattFlix 0.2.0 = 8.083 MB. Two app slots total 6.938 MB; chip is 8 MB. Free space in both app slots is 175,936 bytes; MattFlix needs 1,376,736 bytes. A third firmware image cannot fit without changing the partition table and bootloader.
- Alternatives checked: no existing launcher; Flipper `.fap` apps cannot run MattFlix (ESP32 NimBLE/M5GFX/Arduino, not Flipper OS) and the slot has no room; Bruce has no room (24,736 bytes free); ESP32-S3 cannot boot from microSD under this layout; triple-boot needs a custom table and bootloader. Details and recovery plan: `DUALBOOT-INVESTIGATION.md`.
- Recommendation: keep Flipper and Bruce untouched. Use a second CARDPUTER ADV for MattFlix hardware tests, or replace a slot only with explicit approval and a verified full backup. **Nothing was flashed, erased, or written to SD.**

## Safe installation beside the existing Flipper/Bruce dual-boot (investigation only)

- The Cardputer ADV Flipper/Bruce dual-boot image (for example `04HM4N/flipper-bruce-dualboot-cardputerADV`) uses a custom 8 MB partition table with DIO flash mode: `ota_0` near `0x20000` (about 3.0 MB, Flipper) and `ota_1` near `0x320000`–`0x350000` (about 3.9–4.4 MB, Bruce), plus storage/SPIFFS near `0x710000`–`0x7b0000`. Exact offsets vary; read them from the device backup.
- Both application slots are in use. MattFlix Remote (1.31 MB) fits in either slot, but a third firmware cannot be added without changing the partition table. Changing the partition table is not allowed.
- M5Launcher-style tools rewrite the partition table and keep only one OTA slot; they would remove the dual-boot layout. Not an option under current rules.
- Safe choice now: **do not flash**; keep Flipper and Bruce untouched. With explicit approval and a verified 8 MB backup, the only in-place option is to replace one slot (for example Bruce) at the slot offset read from the backup, using `--flash_mode keep`, never `--erase-all`, and to restore that slot region from the backup to roll back.
- NVS is shared with the other firmwares (Bluetooth bonds and settings). Back up the full chip first.
- The exact launcher and partition table on the user's Cardputer are not known yet. Read the partition table from the backup before any write.

## Hardware still to verify when a Cardputer is connected

- Full checklist is in `INSTALL.md`. Back up the full 8 MB flash and microSD first (procedure in HARDWARE.md), outside Git. Wait for explicit approval before any write.
- Serial log shows board as `Cardputer ADV` and `ble=ready`, `display=240x135`.
- Display layout on the 240 x 135 screen (fonts, no clipped text) and rotation.
- All mapped keys in Remote mode over BlueZ; single press gives one key, release follows; held channel/volume repeats.
- Keyboard mode typing, Shift, Enter, Backspace, Space.
- Pairing window: auto-start on first boot, Fn+B restart, 120 s timeout, pair and bond, reconnect after power cycle and host restart, Fn+F forget, no advertising after timeout/forget.
- Battery percentage, voltage fallback, charging flag, dim after 30 s, off after 90 s, wake on key press consumes the wake key.
- Interaction with the existing launcher/FiberScout (launcher and upload method still unknown; ask the user).

## Environment facts (from Milestone 0)

- macOS arm64, PlatformIO Core 6.2.0, no Cardputer on USB. `espressif32@8.0.0` (Arduino-ESP32 3.3.12), board `esp32-s3-devkitc-1`, USB CDC on boot.
- Pinned libraries: M5Cardputer 1.1.1, M5Unified 0.3.2, M5GFX 0.3.2, IRremote 5.0.0, NimBLE-Arduino 2.6.1.
- Git remote `origin` is `https://github.com/Mattjhagen/MattFlix-Remote.git`. The main MattFlix application repository is not on this workstation.

## Next steps

1. Wait for the user's explicit approval for physical hardware testing. Ask which dual-boot package/launcher is installed on the Cardputer.
2. After approval: back up the full 8 MB flash and microSD outside Git, decode the partition table from the backup, then choose the slot plan (keep Flipper/Bruce untouched, or replace one slot). Flash only with explicit approval and run the checklist in `INSTALL.md`. Fix any display or BLE issues found.
3. Confirm key mappings against the MattFlix shortcuts and decide whether boot-protocol HID reports are needed.
4. Start Milestone 3: companion API client, secure NVS storage, offline fallback, mock fixtures (PROTOCOL.md). Backend work belongs in the main MattFlix repository (see MATTFLIX-APP-CONTRACT.md).
5. The main MattFlix application input wizard and generic remote work remain not started and need that repository and approval.

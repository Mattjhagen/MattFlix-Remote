# MattFlix Remote — Install, Pairing, and Hardware Acceptance

Applies to firmware **0.2.0** for the **M5Stack Cardputer ADV**.

**Status:** software build and host tests pass. Full 8 MB backup taken and verified on 2026-12-28 (stored outside Git). Device partition table matches upstream. No hardware test was done. Nothing was flashed.

## Release files

| Item | Value |
| --- | --- |
| Version | 0.2.0 |
| File | `releases/v0.2.0/mattflix-remote-v0.2.0-cardputer-adv.bin` |
| Size | 1,376,736 bytes |
| SHA-256 | `974b9afb36d9ff9a753d035b407965d73359fd6396bfb1790a8e33451bbaa3a9` |
| Checksum file | `releases/v0.2.0/SHA256SUMS` |
| Source commit | `b912033` on `develop` (plus the release-document commit) |
| Build command | `pio run -e cardputer-adv` |
| Build target | Platform `espressif32@8.0.0`, board `esp32-s3-devkitc-1`, 8 MB flash, no PSRAM |

Check the file before use (run from the release folder; `SHA256SUMS` uses the file name only):

```sh
(cd releases/v0.2.0 && shasum -a 256 -c SHA256SUMS)
```

The `.bin` is an **application-only** image. It has no bootloader, no partition table, no NVS data, and no SD-card content. Flash it only to an existing application (OTA) slot. Do not treat it as a full-chip image.

## Safe install beside the Flipper/Bruce dual-boot firmware

### What the dual-boot layout looks like

The common Cardputer ADV Flipper/Bruce dual-boot build (for example `04HM4N/flipper-bruce-dualboot-cardputerADV`) uses a custom partition table with DIO flash mode. The 8 MB layout puts both firmwares in separate OTA slots:

- `ota_0` at about `0x20000` (about 3.0 MB): Flipper Zero port
- `ota_1` at about `0x320000`–`0x350000` (about 3.9–4.4 MB): Bruce
- storage and SPIFFS partitions near `0x710000`–`0x7b0000`

Exact offsets differ between builds. Read the table from your own backup. Do not trust example offsets.

Read-only verification of the installed image and upstream source is in [DUALBOOT-INVESTIGATION.md](DUALBOOT-INVESTIGATION.md). The local merged image is byte-identical to upstream. The verified table has `ota_0` 0x20000 / 3.000 MB (Flipper uses 2,856 MB, free 151,200 bytes), `ota_1` 0x320000 / 3.938 MB (Bruce uses 3.914 MB, free 24,736 bytes), `spiffs` 0x710000 / 0.750 MB, `storage` 0x7d0000 / 0.188 MB. There is no launcher: the stock bootloader picks `ota_0` or `ota_1` from `otadata`.

### Result of the investigation

- **Both application slots are in use.** The dual-boot table has no free application slot. MattFlix Remote (1.31 MB) cannot be added as a third firmware. It also does not fit next to Bruce (24,736 bytes free) or next to Flipper (151,200 bytes free). Flipper, Bruce, and MattFlix together need 8.083 MB; the two slots hold 6.938 MB.
- **Changing the partition table is not allowed** under the current rules. Tools such as M5Launcher rewrite the partition table; that would destroy the Flipper/Bruce dual-boot. M5Launcher also keeps only one OTA slot, so it would not give true coexistence.
- **This project's default partition table is different** (`app0` at `0x10000`, `app1` at `0x340000`, `spiffs` at `0x670000`). Never flash `bootloader.bin`, `partitions.bin`, or a merged image from this project to the device.
- **NVS is shared.** Bluetooth bonds and the other firmwares' settings live in the `nvs` partition. Back up the full chip first.

### Safe options (choose after backup and with explicit approval)

1. **Keep Flipper and Bruce untouched.** Do not flash MattFlix Remote to this device now. Use another Cardputer ADV for testing. This is the only option that does not overwrite existing firmware or change the partition table.
2. **Replace one slot (for example Bruce) while keeping Flipper and the partition table.** This overwrites Bruce in that slot. Only do it with explicit approval, a verified full 8 MB backup, and the slot offset read from that backup. To return, restore the slot region from the backup and switch the boot slot as the dual-boot image expects.
3. **Reinstall a launcher or new partition table.** Not allowed now. It changes the partition table and removes the dual-boot layout.

### Status of the device check

On 2026-12-28 the full 8 MB backup was taken from `/dev/cu.usbmodem1101` and verified: 8,388,608 bytes, SHA-256 `c5c681cb11ec5dc62d912c8d4e99a0ccec0fcfd3637c0041c61abeb87eba1377`. It is stored outside Git at `~/Developer/MattFlix-Remote-Backups/`. The device table matches the upstream table exactly. Flipper and Bruce regions match the upstream prebuilt image; only NVS, otadata, and spiffs hold user data. See `DUALBOOT-INVESTIGATION.md`. No write was done.

### Procedure before any write (not done yet)

1. Get explicit approval.
2. Connect USB-C. Find the port on macOS (`/dev/cu.usbmodem*`) or Kali (`/dev/ttyACM*`). Enter download mode if needed: power OFF, hold G0, connect USB, release G0.
3. Read the full 8 MB flash to a file **outside Git**:

   ```sh
   esptool.py --chip esp32s3 --port /dev/cu.usbmodemXXXX --baud 460800 \
     read_flash 0 0x800000 cardputer-adv-backup-YYYYMMDD.bin
   shasum -a 256 cardputer-adv-backup-YYYYMMDD.bin
   ```

4. Extract and decode the partition table from that backup:

   ```sh
   esptool.py --chip esp32s3 --port /dev/cu.usbmodemXXXX --baud 460800 \
     read_flash 0x8000 0x1000 cardputer-adv-parttable.bin
   python3 -m esptool.gen_esp32part cardputer-adv-parttable.bin
   ```

   Or print the table from the backup file without the device:

   ```sh
   python3 -m esptool.gen_esp32part cardputer-adv-backup-YYYYMMDD.bin
   ```

5. Copy the microSD card to a local folder outside Git. Do not write the SD card.
6. Confirm the existing launcher and boot slots. Ask the user which dual-boot package is installed.
7. Do not write at `0x0`, `0x8000`, `0x9000`, `0xd000`, or `0xe000`. Do not use `--erase-all` or `erase_flash`.
8. Only for option 2, after approval, write the app-only image to the chosen slot offset with the existing bootloader's flash mode:

   ```sh
   esptool.py --chip esp32s3 --port /dev/cu.usbmodemXXXX --baud 460800 \
     write_flash --flash_mode keep 0x<slot_offset> \
     releases/v0.2.0/mattflix-remote-v0.2.0-cardputer-adv.bin
   ```

   Use DIO or `keep`, never QIO. A QIO bootloader on this dual-boot layout can boot-loop with a black screen.

9. Rollback: restore the slot region (or the full 8 MB backup) from the backup file and switch the boot slot back:

   ```sh
   esptool.py --chip esp32s3 --port /dev/cu.usbmodemXXXX --baud 460800 \
     write_flash --flash_mode keep 0x0 cardputer-adv-backup-YYYYMMDD.bin
   ```

   Check the dual-boot package's own restore steps for the boot-switch action.

## MattFlix Remote mode inside Bruce (development, not flashed)

Branch `feature/bruce-mattflix` adds a lightweight MattFlix Remote mode to a pinned Bruce build. The standalone MattFlix Remote 0.2.0 firmware above is unchanged. Files and full details: [integrations/bruce-mattflix/README.md](integrations/bruce-mattflix/README.md).

| Item | Value |
| --- | --- |
| Upstream Bruce source | `600ac2921f7b294a3337fc382dc0711e82d5de6f` (2026-08-27), closest verified fitting revision |
| Build with MattFlix mode | `PIO_BIN=/tmp/pio-venv/bin/pio ./integrations/bruce-mattflix/build.sh` |
| Review candidate image | `~/Developer/MattFlix-Remote-Builds/bruce-mattflix-600ac292-20261229.bin` (built 2026-12-29) |
| Image size / slot | 4,111,872 bytes in `ota_1` (4,128,768 bytes); 16,896 bytes free |
| Image SHA-256 | `1af542806a2234962bacdf9672d1d726aa03a6f85cf4e9f1b5fe6578a98c1797` |
| Baseline without mode | 4,107,140 bytes (fits; 21,628 bytes free) |
| Backup | Full 8 MB backup verified, outside Git (see above) |

Open **BLE → MattFlix Remote** in Bruce. **Fn+Ok** exits back to the Bruce menu. Keys: `0`-`9` channel, `W`/`S` channel up/down, `A`/`D` navigation, `Fn+; , . /` arrow keys, **OK** Select, **Backspace** Back, `G` Guide, `H` Home, `L` Last Channel, **Space** Play/Pause, `,` Rewind, `.` Fast Forward, `-`/`=` Volume down/up, `M` Mute, `R` Start Over, `V` Go Live, `Fn+B` reconnect. The screen shows Midnight branding, Bluetooth status, battery percentage, last action, and the key reference. For the HID report map and Kali `evtest` contract, see the integration README.

### Exact install command (only after separate approval)

This writes only the app image to `ota_1` at `0x320000`. It does not write the bootloader, partition table, `ota_0` (Flipper), `otadata`, NVS, SPIFFS, or storage. Replace `PORT` (`/dev/cu.usbmodem*` on macOS, `/dev/ttyACM*` on Kali).

```sh
shasum -a 256 -c ~/Developer/MattFlix-Remote-Builds/bruce-mattflix-600ac292-20261229.bin.sha256
esptool.py --chip esp32s3 --port PORT --baud 460800 \
  write_flash --flash_mode keep 0x320000 \
  ~/Developer/MattFlix-Remote-Builds/bruce-mattflix-600ac292-20261229.bin
```

Never flash `Bruce-m5stack-cardputer.bin`, `firmware.factory.bin`, or any merged image: those contain bootloader and partition data at `0x0` and would overwrite the dual-boot layout.

Verify the write by reading `ota_1` back:

```sh
esptool.py --chip esp32s3 --port PORT --baud 460800 \
  read_flash 0x320000 0x3f0000 ota_1-readback.bin
shasum -a 256 ota_1-readback.bin
```

(For comparison, the original device `ota_1` region from the backup has SHA-256 `fad9ae02ef01c61971d0ec6e0e99bfab4253271948a4104056471d076cb00048` — see rollback below.)

### Exact rollback command (only after separate approval)

Restore the original `ota_1` region from the verified backup. This leaves the bootloader, partition table, Flipper slot, OTA metadata, NVS, SPIFFS, and storage untouched.

```sh
# extract the original Bruce slot from the backup
dd if=~/Developer/MattFlix-Remote-Backups/cardputer-adv-flash-20261228.bin \
  of=ota_1-restore.bin bs=1 skip=$((0x320000)) count=$((0x3f0000))
shasum -a 256 ota_1-restore.bin
# expected: fad9ae02ef01c61971d0ec6e0e99bfab4253271948a4104056471d076cb00048

esptool.py --chip esp32s3 --port PORT --baud 460800 \
  write_flash --flash_mode keep 0x320000 ota_1-restore.bin
```

Last-resort full-chip restore (writes every region; use only if needed):

```sh
esptool.py --chip esp32s3 --port PORT --baud 460800 \
  write_flash --flash_mode keep 0x0 \
  ~/Developer/MattFlix-Remote-Backups/cardputer-adv-flash-20261228.bin
```

Do not use `erase_flash` or `--erase-all`. Do not flash NVS. No write was done for this development milestone.

## Bluetooth pairing instructions (Kali Linux / BlueZ)

1. Wake the Cardputer with any key (the first wake key is consumed and does not send a command).
2. Start the pairing window:
   - On first boot with no stored bonds, the 120-second window starts by itself. The screen shows a pairing countdown.
   - At any time, press **Fn+B** to start or restart the 120-second pairing window. Pairing keeps the screen awake.
3. On Kali, run:

   ```sh
   bluetoothctl
   power on
   agent on
   default-agent
   scan on
   ```

4. Wait for `MattFlix Remote` to appear, then:

   ```sh
   scan off
   pair <MAC>
   trust <MAC>
   connect <MAC>
   ```

   The device uses LE Secure Connections, bonding, and Just Works (no passkey, no PIN). Accept the pairing request if prompted.
5. The screen changes to the connected state. The pairing window ends at the first encrypted connection.
6. Test input with `sudo evtest` or `libinput debug-events`. Select the new keyboard device.
7. Later power cycles reconnect to the bonded host automatically. Pairing advertising stays off when no pairing window is active and a host is already bonded.
8. To remove the host bond from the remote, press **Fn+F** (forget paired hosts). The remote deletes its bonds and stops advertising. Also remove the device in Kali Bluetooth settings if needed.
9. **Fn+M** switches between Remote mode and Keyboard mode. In Keyboard mode the device types printable ASCII, Enter, Backspace, and Space. It does not send Ctrl, Alt, Tab, arrow keys, or Fn combinations.

### Remote-mode keys to check on Kali

| Key | Action | Expected host key |
| --- | --- | --- |
| 0–9 | Numeric channel entry | Digits |
| W / S | Channel up / down | W / S (repeat while held) |
| A / D | Navigate left / right | A / D |
| Enter | Select | Enter |
| Backspace | Back | Esc |
| Space | Play / pause | Consumer Play/Pause |
| G | Guide | G |
| H | Home | H |
| L | Last channel | L |
| R | Start Over | R |
| V | Go Live | V |
| C | Cast | C |
| F | Favorites | F |
| M | Mute | Consumer Mute |
| + / − | Volume up / down | Consumer Volume Up / Down |
| T | Playback destination | T |
| / | Search | / |

## Physical hardware acceptance checklist

Do this only after approval, with the backup verified. Mark each line only after you see the result.

### Before flashing

- [ ] Explicit user approval recorded
- [ ] Cardputer ADV connected; serial port found; chip reads as ESP32-S3 with 8 MB flash
- [ ] Full 8 MB flash backup taken outside Git; SHA-256 recorded
- [ ] Partition table decoded from the backup; existing slots identified
- [ ] microSD card copied outside Git; no SD writes
- [ ] Existing launcher and Flipper/Bruce dual-boot confirmed working before the test
- [ ] Release file SHA-256 matches `releases/v0.2.0/SHA256SUMS`

### Firmware startup

- [ ] Device boots MattFlix Remote after the approved install (or slot switch)
- [ ] Serial log shows `ble=ready` and display `240x135`
- [ ] Midnight screen shows branding, mode, Bluetooth state, and battery
- [ ] Text is not clipped; rotation and orientation are correct

### Keyboard and remote mode

- [ ] Every key in the table above sends the expected key in `evtest`
- [ ] One press sends one key and one release
- [ ] Held channel and volume keys repeat, and release on key up
- [ ] Backspace sends Esc (Back)
- [ ] Fn+M switches modes; held keys are released during the switch
- [ ] Keyboard mode sends printable ASCII, Shift, Enter, Backspace, Space
- [ ] Ctrl, Alt, Tab, arrow keys, and Fn combinations are not sent in Keyboard mode

### Bluetooth pairing and reconnection

- [ ] First boot with no bonds starts the 120 s pairing window
- [ ] Fn+B restarts the pairing window; timeout closes it
- [ ] `MattFlix Remote` advertises during the window only
- [ ] Pair, bond, and connect succeed from `bluetoothctl` with no passkey
- [ ] Reconnect works after a Cardputer power cycle
- [ ] Reconnect works after a Kali Bluetooth restart
- [ ] Fn+F forgets hosts and stops advertising
- [ ] No advertising when no host is bonded and no pairing window is active
- [ ] Boot-protocol HID behavior checked if the host asks for it (unverified in firmware)

### Battery, display, and power

- [ ] Battery percentage is plausible; charging state matches the USB state
- [ ] Voltage fallback works if percentage is unavailable
- [ ] Screen dims after 30 s idle and turns off after 90 s
- [ ] A key press wakes the screen and the wake key sends no command
- [ ] Pairing keeps the screen awake
- [ ] Display redraws only on change; loop stays responsive
- [ ] Battery level updates the HID battery service

### After the test

- [ ] Existing Flipper/Bruce dual-boot still starts and works, or the slot was restored
- [ ] Partition table and SD card are unchanged (compare against backup)
- [ ] Rollback steps tested or confirmed ready
- [ ] Results written to `CHATGPT-HANDOFF-LATEST.md`

## Known gaps

- No hardware test has been done. Every item above is unverified.
- Boot-protocol HID notifications are not sent by the firmware; only report characteristics notify.
- The exact launcher and partition table on the user's Cardputer are not known yet. Read them from the backup before any write.

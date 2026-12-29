# MattFlix Remote mode for Bruce (Cardputer ADV)

This directory is an overlay on the upstream Bruce firmware. It adds a
lightweight **MattFlix Remote** entry to Bruce's BLE menu, in a build pinned to
the version that fits the Cardputer ADV Flipper/Bruce dual-boot `ota_1` slot.
It does not change the standalone MattFlix Remote 0.2.0 target.

Status: **build and offline checks only. Not flashed.**

## Pinned Bruce source

| Item | Value |
| --- | --- |
| Upstream repository | `https://github.com/BruceDevices/firmware.git` |
| Commit | `600ac2921f7b294a3337fc382dc0711e82d5de6f` (2026-08-27, "ble") |
| Build target | `m5stack-cardputer` |
| Partition table | `partitions_dualboot_bruce.csv` (byte-identical to device table) |
| Flash mode / app slot | DIO / `ota_1`, `0x320000`, size `0x3f0000` (4,128,768 bytes) |
| PlatformIO environment | Platform `55.03.39`; use PlatformIO on Python 3.10+ |

Why this revision:

- The installed prebuilt Bruce (`ota_1`, 4,104,032 bytes) lacks UI strings from
  later commits ("Menu Layout", "Carousel", "SD Files", "SEL open ESC back"),
  so it is older than the 28 August 2026 feature commits.
- `600ac2921f` is the last upstream commit before those additions.
- Its baseline build with the pinned libraries is 4,107,140 bytes (4,107,680
  bytes as `firmware.bin`). It fits the slot and is close to the installed
  prebuilt image. The newer 7 September `fe07bd7` baseline is 4,145,744 bytes
  and does not fit.
- The upstream prebuilt does not record its exact source commit. This pinned
  revision is the closest verified fitting source, not a bit-identical match.

## Verified sizes

| Build | ELF text/data size | `firmware.bin` | Free in `ota_1` |
| --- | --- | --- | --- |
| Pinned Bruce baseline (`600ac2921f`) | 4,107,140 bytes | 4,107,680 bytes | 21,088 bytes |
| Baseline + MattFlix Remote mode | 4,111,872 bytes | 4,111,872 bytes | 16,896 bytes |
| Installed upstream prebuilt Bruce | — | 4,104,032 bytes | 24,736 bytes |

The feature adds about 4.2 KB. The integrated image fits with 16,896 bytes of
headroom. Build output SHA-256 (2026-12-29):

`1af542806a2234962bacdf9672d1d726aa03a6f85cf4e9f1b5fe6578a98c1797`

The built `partitions.bin` (3,072 bytes) is byte-identical to bytes
`0x8000..0x8c00` of the verified device backup. Application image header is
ESP32-S3, DIO mode, 8 MB flash. The image is app-only; the app offset inside the
bootloader image is not used when flashing `firmware.bin` at `0x320000`.

## MattFlix mode features

Open **BLE → MattFlix Remote** in Bruce. Press **Fn+Ok** to exit back to the
Bruce menu. The screen uses the Midnight style (black background, amber
`#FFBD59`, white/gray, green when connected). It shows:

- MattFlix Remote title and tagline
- Bluetooth status (`Advertising`, `Connected`, `Reconnecting`)
- Battery percentage (polled every 10 s, updated on the HID battery service)
- Last action label
- On-screen key reference

Controls:

| Key | MattFlix action | HID output |
| --- | --- | --- |
| `0`-`9` | Numeric channel tuning | Keyboard `0`-`9` |
| `W` / `S` | Channel up / down | Keyboard `w` / `s` |
| `A` / `D` | Navigate left / right | Keyboard `a` / `d` |
| `Fn` + `;` `,` `.` `/` | Navigate up / left / down / right | Keyboard Up (`0x52`), Left (`0x50`), Down (`0x51`), Right (`0x4F`) |
| `Enter` (OK) | Select | Keyboard Enter (`0x28`) |
| `Backspace` | Back | Keyboard Esc (`0x29`) |
| `G` | Guide | Keyboard `g` |
| `H` | Home | Keyboard `h` |
| `L` | Last Channel | Keyboard `l` |
| `Space` | Play / Pause | Consumer Play/Pause (`0xCD`) |
| `,` | Rewind | Consumer Rewind (`0xB4`) |
| `.` | Fast Forward | Consumer Fast Forward (`0xB3`) |
| `-` / `=` | Volume down / up | Consumer Volume Decrement (`0xEA`) / Increment (`0xE9`) |
| `M` | Mute | Consumer Mute (`0xE2`) |
| `R` | Start Over | Keyboard `r` |
| `V` | Go Live | Keyboard `v` |
| `Fn` + `B` | Restart Bluetooth advertising / reconnect | — |
| `Fn` + `Ok` | Exit to the Bruce menu | — |

Automatic Bluetooth reconnection: if a connected host drops, the mode waits
about 1.2 s, restarts the HID device and advertising, and allows the bonded
host to reconnect without a key press. Bonds are stored in the shared NVS
partition; the mode does not erase NVS.

### Keyboard/HID contract for Kali

The mode creates Bruce's `BleKeyboard` with device name **MattFlix Remote**.
It calls a new per-instance `setReportMap()` method, so Bruce's default
keyboard and media modes keep their original report map. Only this mode uses
the MattFlix map.

- Report ID 1: keyboard, 8-byte modifier/key array (standard boot-style layout).
- Report ID 2: consumer control, 16 bits (2 bytes over GATT).
- Consumer bits 0-6 are the Bruce defaults: Scan Next (`0xB5`), Scan Previous
  (`0xB6`), Stop (`0xB7`), Play/Pause (`0xCD`), Mute (`0xE2`), Volume Increment
  (`0xE9`), Volume Decrement (`0xEA`).
- Consumer bit 7 is **Rewind (`0xB4`)** and byte 1 bit 0 is **Fast Forward
  (`0xB3`)**. These replace the unused WWW Home and My Computer usages in
  this mode only. Linux evdev reports them as `KEY_REWIND` and
  `KEY_FASTFORWARD`.

Check with `sudo evtest` or `libinput debug-events` on Kali. Press each key and
confirm one key-down and one key-up. Channel tuning uses letters as above
because MattFlix's keyboard contract uses `W`/`S`, `A`/`D`, `G`, `H`, `L`,
`R`, `V`.

## Build

The script needs PlatformIO on Python 3.10 or newer. On this workstation use
`PIO_BIN=/tmp/pio-venv/bin/pio`; the system `pio` uses Python 3.9 and fails on
platform `55.03.39`.

```sh
PIO_BIN=/tmp/pio-venv/bin/pio ./integrations/bruce-mattflix/build.sh
PIO_BIN=/tmp/pio-venv/bin/pio ./integrations/bruce-mattflix/build.sh --baseline
```

The script fetches exactly `600ac2921f` into `.work/bruce` (ignored by Git),
applies `patches/0001-bruce-mattflix-mode.patch`, copies this module and the
dual-boot partition CSV, builds `m5stack-cardputer`, checks the slot size, and
writes the app-only image and checksum to `dist/` (ignored by Git). It refuses
to reuse a dirty work directory. Use a new `BRUCE_WORK_DIR` to rebuild.

The clean-checkout script build was verified on 2026-12-29: it exited 0 and
produced 4,111,872 bytes with 16,896 bytes free (SHA-256
`1af542806a2234962bacdf9672d1d726aa03a6f85cf4e9f1b5fe6578a98c1797`). A second
build from a different directory gave the same size and a different hash
because Arduino build metadata differs; use the saved artifact and its
sidecar checksum.

Patch contents:

- `platformio.ini`: pins libraries that changed since August 2026
  (FastLED `3.10.3`, ESP8266SAM `1.1.0`, ESP8266Audio tag `2.4.2`,
  AnimatedGIF `2.2.0`, PNGdec `1.1.6`, ESPAsyncWebServer `3.12.0`, AsyncTCP
  `3.5.0`, RadioLib `7.7.1`, Adafruit GFX `1.12.6`).
- `patch_library_conflicts.py`: accepts `static void yield(void)`.
- `build.py`: reads the target app partition (`ota_1`) for the size check and
  skips the `ota_0` merged-image offset check for this dual-boot target.
- Board config: DIO mode, `ota_1`, dual-boot CSV.
- `BleKeyboard`: optional per-instance report map; default behavior unchanged.
- `BleMenu.cpp`: adds the `MattFlix Remote` entry.

## Install and rollback (not performed)

**Do not flash until the owner reviews the build, compatibility, and rollback
steps.** Files created here are not flashed. The verified backup is outside Git
at `~/Developer/MattFlix-Remote-Backups/cardputer-adv-flash-20261228.bin`
(8,388,608 bytes, SHA-256
`c5c681cb11ec5dc62d912c8d4e99a0ccec0fcfd3637c0041c61abeb87eba1377`).

Before a write, verify the device port and backup again. Replace `PORT` and
`IMAGE` with the real values. On macOS `PORT` is `/dev/cu.usbmodem*`; on Kali
it is usually `/dev/ttyACM*`.

Install app-only image into `ota_1` (does not touch bootloader, partition
table, `ota_0`, `otadata`, NVS, SPIFFS, or storage):

```sh
shasum -a 256 -c dist/mattflix-remote-bruce-600ac292.bin.sha256
esptool.py --chip esp32s3 --port PORT --baud 460800 \
  write_flash --flash_mode keep 0x320000 dist/mattflix-remote-bruce-600ac292.bin
```

Never flash `Bruce-m5stack-cardputer.bin`, `firmware.factory.bin`, or any
merged image: those contain bootloader and partition data at `0x0`.

Rollback: restore the original 4,104,032-byte Bruce image to `ota_1`, or write
the `ota_1` region from the backup, then select Bruce as before:

```sh
# restore the original slot from the backup at the backup file offset 0x320000
dd if=cardputer-adv-flash-20261228.bin of=ota_1-restore.bin bs=1 skip=$((0x320000)) count=$((0x3f0000))
esptool.py --chip esp32s3 --port PORT --baud 460800 \
  write_flash --flash_mode keep 0x320000 ota_1-restore.bin
```

Full-chip last-resort restore (writes every region; use only if needed):

```sh
esptool.py --chip esp32s3 --port PORT --baud 460800 \
  write_flash --flash_mode keep 0x0 cardputer-adv-flash-20261228.bin
```

Do not use `erase_flash` or `--erase-all`. Do not flash NVS.

## Validation done (2026-12-29)

- Backup checksum verified: OK, 8,388,608 bytes. No flash write or erase.
- Baseline build at `600ac2921f` with pins: 4,107,140 bytes; fits `ota_1`.
- Integrated build: 4,111,872 bytes; fits `ota_1` with 16,896 bytes free.
- Device partition table bytes equal the built `partitions.bin`.
- Built app image contains MattFlix strings and passes esptool checksum and
  validation hash checks.
- Standalone MattFlix Remote 0.2.0 release checksum and native tests (15/15)
  still pass; standalone build target not changed.
- Not tested on hardware: boot, display layout, key handling, BLE pairing,
  reconnect, and coexistence with Bruce.

## Files

- `mattflix_mode.h` / `mattflix_mode.cpp`: the mode module.
- `partitions_dualboot_bruce.csv`: dual-boot partition table copy.
- `patches/0001-bruce-mattflix-mode.patch`: overlay patch for `600ac2921f`.
- `build.sh`: clean-checkout build script.
- `README.md`: this document.

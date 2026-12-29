# MattFlix Remote

> Your television. Your world.

Firmware for the **M5Stack Cardputer ADV**. It works as a standalone Bluetooth television remote and, later, as the companion remote for MattFlix: the personal television platform on a Kali Linux workstation with a Dell R510 media server.

Repository: <https://github.com/Mattjhagen/MattFlix-Remote>

## Status

| Milestone | Title | Status |
| --- | --- | --- |
| 0 | Project initialization | Complete (2026-12-28) |
| 1 | Bluetooth HID remote | Implemented in firmware 0.2.0; not hardware-tested |
| 2 | Midnight user interface | Implemented in firmware 0.2.0 (local data only); not hardware-tested |
| 3 | Smart Remote network integration | Next |
| 4 | Television destination control | Not started |
| 5 | Universal infrared remote | Not started |
| 6 | Advanced features | Not started |
| 7 | Validation and release | Not started |

Firmware 0.2.0 builds for the Cardputer ADV. It initializes the board, acts as a Bluetooth LE HID remote, maps the physical keyboard, shows the Midnight interface, pairs and reconnects, and reports battery status. **No firmware has been flashed to a device.** All hardware behavior is unverified. Release files are in `releases/v0.2.0/`; install, pairing, dual-boot safety, and acceptance steps are in [INSTALL.md](INSTALL.md).

## Bruce firmware integration (development branch)

Branch `feature/bruce-mattflix` adds a lightweight **MattFlix Remote** mode inside a pinned Bruce build for the Cardputer ADV Flipper/Bruce dual-boot `ota_1` slot. The standalone MattFlix Remote 0.2.0 firmware is unchanged.

- Pinned upstream Bruce revision: `600ac2921f7b294a3337fc382dc0711e82d5de6f` (2026-08-27).
- Baseline with pinned libraries: 4,107,140 bytes. Integrated with MattFlix mode: 4,111,872 bytes in the 4,128,768-byte `ota_1` slot (16,896 bytes free).
- Build script, overlay patch, feature list, HID contract for Kali, and install/rollback commands: [integrations/bruce-mattflix/README.md](integrations/bruce-mattflix/README.md).
- **Nothing is flashed.** The project waits for owner review of the final size, compatibility findings, and rollback steps.

## What the firmware does now

- Initializes the Cardputer ADV through M5Cardputer/M5Unified, with the IMU, microphone, and speaker disabled until needed.
- Advertises as `MattFlix Remote` with HID keyboard and consumer-control reports over NimBLE.
- Uses LE Secure Connections with bonding and Just Works pairing. Pairing is an explicit 120-second window; reconnect advertises only for the bonded host.
- Sends one clean key tap per press in Remote mode. Repeatable actions repeat while held.
- Supports a Keyboard mode that types to the host. Mode, pairing, and forget are on Fn combinations because the ADV has no Esc key.
- Uses host-tested core logic for HID mapping, key debounce/repeat, and the fallback battery estimate.
- Shows Bluetooth state, battery percentage, mode, pairing countdown, and the last action on the Midnight screen. Redraws only when something changes.
- Dims the screen after 30 s idle and turns it off after 90 s. The next key press wakes it and is consumed.

### Controls

| Control | Effect |
| --- | --- |
| 0-9 | Direct numeric channel entry |
| W / S | Channel up / down |
| A / D | Navigate left / right |
| Enter | Select |
| Backspace | Back (alias; the ADV keyboard has no Esc key) |
| Space | Play / pause |
| G | Guide |
| H | Home |
| L | Last channel |
| R | Start Over |
| V | Go Live |
| C | Cast |
| F | Favorites |
| M | Mute |
| + / - | Volume up / down |
| T | Playback destination |
| / | Search |
| Fn+B | Start a 120-second pairing window |
| Fn+M | Toggle Remote and Keyboard mode |
| Fn+F | Forget paired hosts |

Rewind, Fast Forward, Exit, and navigation up/down have actions in the core and HID outputs, but no default physical key yet. See [PROTOCOL.md](PROTOCOL.md) section 9.

## Hardware target

M5Stack Cardputer ADV (SKU K132-Adv):

- Stamp-S3A with ESP32-S3FN8, 8 MB flash, no PSRAM
- 240 x 135 color LCD (ST7789V2, 1.14 inch)
- 56-key keyboard through a TCA8418RTWR controller on I2C
- Bluetooth Low Energy and Wi-Fi
- Infrared emitter on GPIO 44 (transmit only; no receiver)
- BMI270 IMU, ES8311 audio codec, speaker, microphone, 3.5 mm audio jack
- microSD slot, 1500 mAh battery

The ADV is **not** software-compatible with the original Cardputer keyboard: the original uses 74HC138 GPIO scanning, the ADV uses TCA8418 over I2C. Full pin map and sources: [HARDWARE.md](HARDWARE.md).

## Architecture

The firmware is split into layers so most logic can be tested on a computer:

| Layer | Location | Role |
| --- | --- | --- |
| Core (platform independent) | `lib/mattflix_core/` | Version, remote actions and labels, key map, HID usage mapping, input debounce/repeat engine, battery fallback. Tested in the `native` environment. |
| BLE HID | `src/ble_hid.*` | NimBLE HID device, report map, pairing window, bonding, reconnect advertising, forget, key release, battery service. |
| Keyboard and main loop | `src/main.cpp` | Hardware init, key sampling, Remote/Keyboard mode, Fn controls, wake handling. |
| Midnight UI | `src/midnight_ui.*` | Redraw-on-change display for 240 x 135 landscape. |
| Power manager | `src/power_manager.*` | Battery polling, idle dim/off, wake on key press. |

BLE library: **NimBLE-Arduino 2.6.1** with `NimBLEHIDDevice`. It uses less flash and RAM than Bluedroid, gives direct control of bonding and security callbacks, advertiser whitelists for reconnect, and bond deletion for "forget host".

The firmware runs a single non-blocking loop. The loop calls `M5Cardputer.update()` often, because the keyboard is read through an interrupt on GPIO 11.

## Repository layout

```
platformio.ini              Pinned build environments (cardputer-adv, native)
HARDWARE.md                 Verified hardware facts, pin map, backup procedure
PROTOCOL.md                 Draft MattFlix companion remote protocol (v1) and BLE HID profile
MATTFLIX-APP-CONTRACT.md    Separate contract for the main MattFlix application
DEVELOPMENT-ROADMAP.md      Milestones and status
INSTALL.md                  Release file, pairing, dual-boot safety, hardware acceptance checklist
DUALBOOT-INVESTIGATION.md   Verified Flipper/Bruce dual-boot layout, space proof, integration options
CHATGPT-HANDOFF-LATEST.md   Current handoff state
integrations/bruce-mattflix/ Bruce overlay: pinned source, MattFlix mode module, patch, build script, HID contract
releases/v0.2.0/            Versioned firmware binary and SHA-256 checksum
AGENTS.md                   Rules for contributors and coding agents
lib/mattflix_core/          Platform-independent logic and host tests support
src/                        Firmware adapters and entry point
test/test_core/             Host unit tests (Unity)
```

## Build and test

Requirements: PlatformIO Core 6.2.0 or newer. The first build downloads the pinned platform and libraries.

```sh
pio run -e cardputer-adv      # compile firmware for the Cardputer ADV
pio test -e native            # run host unit tests
```

- Platform: `espressif32@8.0.0` (Arduino-ESP32 3.3.12). This is newer than the `espressif32@6.7.0` snippet in the M5Stack docs; the current M5 libraries and NimBLE-Arduino 2.x need Arduino-ESP32 3.x.
- Board: `esp32-s3-devkitc-1` (8 MB flash, no PSRAM), as in the official M5Stack profile, with USB CDC on boot.
- Pinned libraries: M5Cardputer 1.1.1, M5Unified 0.3.2, M5GFX 0.3.2, IRremote 5.0.0, NimBLE-Arduino 2.6.1.
- Firmware output: `.pio/build/cardputer-adv/firmware.bin`.

## Development rules

See [AGENTS.md](AGENTS.md). Key points:

- Never flash, erase, or write the SD card of a physical Cardputer without approval and a backup.
- Preserve the existing firmware and launcher (FiberScout and others).
- Never commit credentials, Wi-Fi details, server addresses, or private media data.
- Manual physical key presses only. No automated keystroke injection.
- This repository is firmware only. Do not modify the main MattFlix application, the R510, or Kali services from here.
- Commit each completed milestone separately. Push only the development branch until release approval.

## Main MattFlix application (out of scope)

The main MattFlix application is a separate repository. Work there includes the companion remote API, the Settings wizard for generic television remotes (Spotlight, G60S Pro, keyboards, numeric keypads), and Linux evdev input handling. That work is **not** part of this firmware project and is not implemented here. The integration contract and preserved handoff are in [MATTFLIX-APP-CONTRACT.md](MATTFLIX-APP-CONTRACT.md).

## Documents

- [INSTALL.md](INSTALL.md) — release file and checksum, Bluetooth pairing, safe install beside Flipper/Bruce dual-boot, hardware acceptance checklist
- [DUALBOOT-INVESTIGATION.md](DUALBOOT-INVESTIGATION.md) — verified dual-boot image layout, upstream switch mechanism, space limits, safe integration options, pinned integration result, and recovery plan
- [integrations/bruce-mattflix/README.md](integrations/bruce-mattflix/README.md) — pinned Bruce MattFlix mode, build script, size validation, key/HID contract for Kali, install and rollback commands
- [HARDWARE.md](HARDWARE.md) — verified Cardputer ADV facts, pin map, constraints, backup procedure
- [PROTOCOL.md](PROTOCOL.md) — draft versioned network protocol, pairing, endpoints, error model, BLE HID profile
- [MATTFLIX-APP-CONTRACT.md](MATTFLIX-APP-CONTRACT.md) — separate contract for the main MattFlix application
- [DEVELOPMENT-ROADMAP.md](DEVELOPMENT-ROADMAP.md) — milestone plan
- [CHATGPT-HANDOFF-LATEST.md](CHATGPT-HANDOFF-LATEST.md) — latest state and next steps
- [AGENTS.md](AGENTS.md) — contributor and agent rules

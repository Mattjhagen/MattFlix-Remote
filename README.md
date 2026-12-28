# MattFlix Remote

> Your television. Your world.

Firmware for the **M5Stack Cardputer ADV**. It works as a standalone Bluetooth television remote and, later, as the companion remote for MattFlix: the personal television platform on a Kali Linux workstation with a Dell R510 media server.

Repository: <https://github.com/Mattjhagen/MattFlix-Remote>

## Status

| Milestone | Title | Status |
| --- | --- | --- |
| 0 | Project initialization | Complete (2026-12-28) |
| 1 | Bluetooth HID remote | Next |
| 2 | Midnight user interface | Not started |
| 3 | Smart Remote network integration | Not started |
| 4 | Television destination control | Not started |
| 5 | Universal infrared remote | Not started |
| 6 | Advanced features | Not started |
| 7 | Validation and release | Not started |

Milestone 0 means the project is initialized, the hardware facts are verified from official M5Stack documentation, and the build compiles. **No firmware has been flashed to a device.**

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
| Core (platform independent) | `lib/mattflix_core/` | Version, remote actions, key map, later protocol models and state machines. Tested in the `native` environment. |
| Hardware adapters | `src/` | Thin wrappers around M5Cardputer, M5Unified, M5GFX, NimBLE, and HTTP. |
| Services (Milestones 1–3) | `src/` | BLE HID service, companion API client, settings store, remote action router, UI screens, power manager. |

Planned BLE library: **NimBLE-Arduino 2.6.1** with its `NimBLEHIDDevice` helper. NimBLE uses less flash and RAM than the Bluedroid stack, gives direct control of bonding and security callbacks, advertiser whitelists for reconnect, and bond deletion for "forget host".

The firmware runs a single non-blocking loop. The loop calls `M5Cardputer.update()` often, because the keyboard is read through an interrupt on GPIO 11.

## Repository layout

```
platformio.ini              Pinned build environments (cardputer-adv, native)
HARDWARE.md                 Verified hardware facts, pin map, backup procedure
PROTOCOL.md                 Draft MattFlix companion remote protocol (v1)
INTEGRATION-HANDOFF.md      Work needed in the main MattFlix platform
DEVELOPMENT-ROADMAP.md      Milestones and status
CHATGPT-HANDOFF-LATEST.md   Current handoff state
AGENTS.md                   Rules for contributors and coding agents
lib/mattflix_core/          Platform-independent logic
src/main.cpp                Firmware entry point (Milestone 0 boot screen)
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

## Development rules

See [AGENTS.md](AGENTS.md). Key points:

- Never flash, erase, or write the SD card of a physical Cardputer without approval and a backup.
- Preserve the existing firmware and launcher (FiberScout and others).
- Never commit credentials, Wi-Fi details, server addresses, or private media data.
- Manual physical key presses only. No automated keystroke injection.
- Do not modify the main MattFlix repository, the R510, or Kali services from this repository.
- Commit each completed milestone separately. Push only the development branch until release approval.

## MattFlix platform track

The MattFlix platform (main app, Help channel, Settings wizard for generic television remotes and Bluetooth HID controllers) lives in the main MattFlix repository. It was requested on 2026-12-28 but not started: that repository was not available on the development workstation. The specification is recorded in [INTEGRATION-HANDOFF.md](INTEGRATION-HANDOFF.md), section B.

## Documents

- [HARDWARE.md](HARDWARE.md) — verified Cardputer ADV facts, pin map, constraints, backup procedure
- [PROTOCOL.md](PROTOCOL.md) — draft versioned remote protocol, pairing, endpoints, error model, BLE HID profile
- [INTEGRATION-HANDOFF.md](INTEGRATION-HANDOFF.md) — backend and MattFlix platform work
- [DEVELOPMENT-ROADMAP.md](DEVELOPMENT-ROADMAP.md) — milestone plan
- [CHATGPT-HANDOFF-LATEST.md](CHATGPT-HANDOFF-LATEST.md) — latest state and next steps
- [AGENTS.md](AGENTS.md) — contributor and agent rules

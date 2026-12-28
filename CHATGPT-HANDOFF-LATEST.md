# MattFlix Remote — Handoff (latest)

Last updated: 2026-12-28
Current milestone: **Milestone 0 complete**. Next: Milestone 1 (Bluetooth HID remote).
Git: initial checkpoint commit on `main`; working branch `develop` created at the same commit. Nothing pushed.

## What was done in this session

- Inspected the workstation, toolchains, USB serial devices, and repository state.
- Verified Cardputer ADV hardware facts from official M5Stack documentation (no physical device connected).
- Created the Milestone 0 files: README.md, AGENTS.md, DEVELOPMENT-ROADMAP.md, CHATGPT-HANDOFF-LATEST.md, HARDWARE.md, PROTOCOL.md, INTEGRATION-HANDOFF.md, .gitignore, platformio.ini, source and test directories.
- Chose the build configuration and BLE library; recorded the architecture and rules.
- Added `lib/mattflix_core`: version constants, remote action enum and names, proposed default key map, with host unit tests.
- Added a minimal `src/main.cpp` boot screen for the Cardputer ADV.
- Ran the compile check and host tests (see Checks).
- **No firmware was flashed. No backup was taken** (no Cardputer was connected over USB).

## Environment findings (2026-12-28, macOS arm64)

- PlatformIO Core 6.2.0 (`/Users/matt/Library/Python/3.9/bin/pio`), penv Python 3.9.6. System `python3` is 3.15.2. `esptool.py` is present in the PlatformIO Python bin.
- `arduino-cli` is not installed. No M5Burner or launcher tool was found on PATH or in the usual application folders.
- Installed `espressif32` platforms: 6.7.0 (Arduino core 2.0.16), 7.0.1 (Arduino core 2.0.17), 8.0.0 (Arduino-ESP32 3.3.12). Xtensa ESP32-S3 toolchain packages are installed.
- USB serial: no ESP32 or Cardputer port. Only `/dev/cu.ALHydraMini20`, `/dev/cu.Bluetooth-Incoming-Port`, `/dev/cu.BoseQCUltra2Earbuds`, `/dev/cu.debug-console`.
- Git: initialized on `main` with no commits before this session. Remote `origin` is `https://github.com/Mattjhagen/MattFlix-Remote.git`; `git ls-remote` returned no refs (empty remote). User is configured (Matt Hagen).
- `~/Documents/CatFlix` contains GIF assets only. No MattFlix application repository was found on this workstation.
- Existing Cardputer firmware and launcher were not inspectable (no device, no launcher project found). Compatibility is **unknown**.

## Hardware verification (from official M5Stack docs; see HARDWARE.md)

- Stamp-S3A, ESP32-S3FN8, 8 MB flash, **no PSRAM**, 240 x 135 ST7789V2 LCD.
- 56-key keyboard through **TCA8418RTWR** at I2C 0x34 on G8/G9, INT on G11. The original Cardputer uses a 74HC138 GPIO matrix, so original keyboard code must not be used.
- BMI270 IMU on the same I2C bus. ES8311 codec + NS4150B amplifier + 3.5 mm jack. MEMS microphone.
- IR emitter on **G44, transmit only** (no receiver).
- Battery ADC on G10. Official battery capacity is **1500 mAh** (page updated 2026-07-13 from 1750 mAh; some third-party pages still say 1750 mAh).
- microSD on G12 (CS), G14 (MOSI), G40 (CLK), G39 (MISO). RGB LED on G21, supply gated by G38 (same as display backlight enable).
- Download mode: power switch OFF, hold G0, connect USB-C, release G0 after power-up. Charge with power switch ON.

## Decisions

1. **Build configuration:** `platform = espressif32@8.0.0` (Arduino-ESP32 3.3.12), `board = esp32-s3-devkitc-1` (8 MB, no PSRAM) as in the M5Stack profile, `framework = arduino`, USB CDC on boot. Reason: the pinned current M5 libraries and NimBLE-Arduino 2.x require Arduino-ESP32 3.x; M5Stack Arduino docs already require board manager >= 3.2.2. The `espressif32@6.7.0` snippet on the M5Stack page uses core 2.0.16 and is too old for NimBLE 2.x.
2. **Pinned libraries:** M5Cardputer 1.1.1, M5Unified 0.3.2, M5GFX 0.3.2, IRremote 5.0.0 (the version M5Cardputer pulls in), NimBLE-Arduino 2.6.1.
3. **BLE library:** NimBLE-Arduino 2.6.1 with `NimBLEHIDDevice`. It uses less flash and RAM than Bluedroid, gives explicit bonding and security callbacks, advertiser whitelists for reconnect, and `deleteAllBonds` for forget host.
4. **Architecture:** `lib/mattflix_core` for platform-independent logic (host-tested in the `native` env) and thin hardware adapters in `src/`. One non-blocking loop; `M5Cardputer.update()` runs often.
5. **Default key map:** proposed mapping from the brief is implemented in `lib/mattflix_core/src/keymap.cpp`. Rewind, FastForward, and Exit exist as actions but have no default key binding yet.

## Checks

- `pio run -e cardputer-adv` — **SUCCESS**. First build downloaded the pinned platform packages and took about 2 min 43 s. RAM 28,460 of 327,680 bytes (8.7%). Flash 864,275 of 3,342,336 bytes (25.9%, default 8 MB partition scheme). `firmware.bin` created by esptool v5.4.0. A second incremental run also succeeded.
- `pio test -e native` — **PASSED**, 7 of 7 tests (`test/test_core/test_main.cpp`: identity, digits, navigation keys, control keys, unmapped keys, digit helpers, action names).
- No hardware checks were possible: no Cardputer was connected. The boot screen has not been viewed on a device.

## Not verified / open items

- Physical hardware: display, keyboard, battery, BLE pairing, reconnect, sleep/wake — none tested.
- **Backup of existing firmware: not done.** Procedure is in HARDWARE.md. Back up 8 MB flash and the microSD card before any flash, store copies outside Git.
- **Existing launcher compatibility: unknown.** Ask the user which launcher is used (for example M5Launcher) and whether firmware should be loaded through it or flashed directly. This affects partition layout and upload method in Milestones 1 and 7.
- All new-request items below need the MattFlix repository before work can start.

## New request recorded (2026-12-28, second message): MattFlix generic TV remote and Bluetooth HID controller support

- Scope: main MattFlix platform, not this firmware: remote configuration wizard under Settings, discovery, button testing, per-device action mapping, reset to defaults, connection status, multiple simultaneous remotes, duplicate-event prevention, Linux `EV_KEY` and standard keyboard events, Spotlight preserved, G60S Pro support only after evtest-based discovery/calibration when hardware arrives, no exclusive grab of ordinary keyboards/mice, regression tests, Help/roadmap/handoff updates.
- **Not implemented.** The MattFlix repository is not on this workstation. Specification is recorded in INTEGRATION-HANDOFF.md section B and in the roadmap parallel track.
- Needed to proceed: the path or access to the MattFlix repository (or where it lives on Kali) and approval to modify it.

## Next steps

1. Confirm with the user: existing launcher, how firmware is loaded, and where the MattFlix repository lives.
2. When the Cardputer is connected, take the full flash and microSD backups before any flashing.
3. Milestone 1: implement the NimBLE HID device in `src/` (report map, pairing mode, bonding, reconnect, forget, key release, repeat/debounce, Remote vs Keyboard mode); keep pure key map and state logic in `lib/mattflix_core` with host tests.
4. Build, review, and flash only with explicit approval.
5. Hardware acceptance on Kali: pair, key tests, disconnect/reconnect, forget host.
6. Separately, once access is given, implement the MattFlix platform remote wizard (section B) in the main MattFlix repository.

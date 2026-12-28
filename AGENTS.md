# Agent Guide — MattFlix Remote

Read this file and CHATGPT-HANDOFF-LATEST.md before any change. Update CHATGPT-HANDOFF-LATEST.md after every milestone.

## Scope and boundaries

- This repository contains MattFlix Remote firmware for the M5Stack Cardputer ADV only.
- The main MattFlix application is a separate repository and is out of scope. Do not add backend API code, Settings wizard code, Linux evdev input handling, or Logitech Spotlight/G60S Pro support here. The separate contract and handoff are in MATTFLIX-APP-CONTRACT.md.
- Do not modify the main MattFlix repository, the R510 server, or Kali services from this repository.
- Do not flash, erase, or write the SD card of a physical Cardputer without explicit user approval. Back up the existing firmware first.
- Preserve the existing firmware and launcher on the device (FiberScout and others). Ask before writing anything.
- Do not use destructive Git operations (force push, reset --hard, history rewrite). Commit each completed milestone separately on a development branch. Push only when the user asks.
- Never commit credentials, device tokens, Wi-Fi details, Tailscale addresses, server addresses, pairing codes, or private media data. Keep local secrets in ignored files.
- Do not expose the remote API publicly.

## Hardware truth

- Target: Cardputer ADV (Stamp-S3A, ESP32-S3FN8, 8 MB flash, no PSRAM, 240 x 135 ST7789V2, TCA8418 keyboard at I2C 0x34 on G8/G9 with INT on G11, BMI270, ES8311 audio, IR emitter only on G44, battery ADC G10). Details and sources: HARDWARE.md.
- Do not use original-Cardputer keyboard code. The original scans with a 74HC138 over GPIOs; the ADV uses a TCA8418 over I2C.
- The ADV has no IR receiver. It cannot learn infrared codes.
- Use M5Cardputer, M5Unified, and M5GFX APIs instead of raw pins unless HARDWARE.md documents the pin and the reason.
- There is no PSRAM. Keep buffers small and static where possible.

## Build and test

- PlatformIO Core 6.2.0, macOS arm64.
- Firmware: `pio run -e cardputer-adv` (platform espressif32@8.0.0, Arduino-ESP32 3.3.12, board esp32-s3-devkitc-1 per the M5Stack profile, USB CDC on boot).
- Host tests: `pio test -e native`.
- The first build downloads pinned packages. Do not change pins without a recorded reason in CHATGPT-HANDOFF-LATEST.md.
- Build output stays in `.pio/` and is never committed.

## Architecture rules

- `lib/mattflix_core` holds platform-independent C++: actions, labels, key maps, HID usage mapping, input debounce/repeat engine, battery fallback, protocol models, state machines. It must compile in the `native` environment and be covered by tests in `test/test_core/`.
- Hardware code stays in `src/` as thin adapters around M5Cardputer, M5Unified, M5GFX, NimBLE, and HTTP.
- One non-blocking loop. Do not block with long delays. Keyboard events arrive through the GPIO 11 interrupt, so `M5Cardputer.update()` must run often.
- BLE: NimBLE-Arduino (pinned). Advertised name "MattFlix Remote". Manual physical key presses only; no automated keystroke injection or scripted payloads. Always send key release events, including on disconnect, error, and shutdown.
- Pairing is explicit with a timeout. Advertising stops when connected, when no host is bonded and pairing is not active, and after forgetting a host.
- The Cardputer ADV keyboard has no Esc key. Backspace is an alias for Back. Device controls use Fn combinations (Fn+B pairing, Fn+M mode, Fn+F forget).
- Network: only the protocol in PROTOCOL.md. Credentials live in NVS and never in source or logs. The API stays on the local network.
- UI: MattFlix Midnight. Black background, amber #FFBD59, white primary text, gray secondary text, green connected, red error. No invented program data: show only confirmed backend data or mark it unavailable. Avoid continuous redraws and high-frequency polling.
- Keep the action list and key map in sync with PROTOCOL.md, MATTFLIX-APP-CONTRACT.md, and the docs.

## Verification and honesty

- Separate software checks (compile, host tests) from physical hardware acceptance. State clearly which was done.
- Do not claim hardware behavior (display, pairing, battery, wake) without testing on the device.
- Do not claim playback success without backend confirmation.
- When hardware is not connected, say so.

## Commits

- One commit per completed milestone, message style: `Milestone N: <summary>`.
- Include the short footer: `Generated with Codebuff` / `Co-Authored-By: Codebuff <noreply@codebuff.com>`.
- Never commit `.pio/`, backups, secrets, or local environment files.

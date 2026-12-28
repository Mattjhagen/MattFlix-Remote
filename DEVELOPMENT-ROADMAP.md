# MattFlix Remote — Development Roadmap

Status key: `[x]` done, `[ ]` not started, `[~]` in progress.

This roadmap covers firmware in this repository only. The main MattFlix application (backend API, Settings remote wizard, Linux input handling) is a separate repository. Its contract and preserved handoff are in MATTFLIX-APP-CONTRACT.md and are out of scope here.

## Milestone 0 — Project initialization (complete, 2026-12-28)

- [x] Inspect workstation and repository (PlatformIO, ESP32-S3 toolchains, USB serial, Git state)
- [x] Verify Cardputer ADV hardware facts from official M5Stack documentation (HARDWARE.md)
- [x] Create README.md, AGENTS.md, DEVELOPMENT-ROADMAP.md, CHATGPT-HANDOFF-LATEST.md, HARDWARE.md, PROTOCOL.md, MATTFLIX-APP-CONTRACT.md, .gitignore, platformio.ini
- [x] Create source and test directories (`src/`, `test/test_core/`)
- [x] Pin the platform and libraries
- [x] Compile for Cardputer ADV and run host unit tests
- [x] Write the backup procedure without flashing
- [x] Initial development checkpoint commit

Limits of M0: no physical backup was taken (no Cardputer on USB), nothing was flashed, and the existing launcher was not inspected.

## Milestone 1 — Bluetooth HID remote (firmware implemented 2026-12-28; hardware acceptance pending)

- [x] Hardware initialization for Cardputer ADV through M5Cardputer/M5Unified; unused IMU, microphone, and speaker disabled
- [x] BLE HOGP device on NimBLE-Arduino, advertised as **MattFlix Remote**
- [x] HID report map: keyboard report (report ID 1) and consumer media-control report (report ID 2); boot keyboard characteristics present
- [x] LE Secure Connections pairing and bonding (Just Works); explicit pairing mode with 120 s timeout and auto-start on first boot with no bonds
- [x] Automatic reconnect to the bonded host (whitelist advertising); forget paired host (Fn+F)
- [x] Connection status state machine; advertising stops when connected or idle
- [x] Clean key release on every path (tap release timer, disconnect, mode switch, pairing, forget)
- [x] Configurable key repeat and debounce (host-tested `InputEngine`)
- [x] Remote-control mode and normal keyboard mode (Fn+M)
- [x] Manual physical key presses only; no keystroke injection
- [x] Default key mapping in `lib/mattflix_core/src/keymap.cpp`; Backspace alias for Back; HID output mapping in `lib/mattflix_core/src/hid.cpp`
- [ ] Confirm all mappings against the real MattFlix shortcuts before release
- [ ] Verify boot-protocol HID mode if a host requests it
- [ ] Acceptance on Kali Linux with BlueZ as a standard input device, no custom kernel driver (physical hardware required)

## Milestone 2 — Midnight user interface, battery, and power management (firmware implemented 2026-12-28; hardware acceptance pending)

- [x] Main screen: MattFlix Remote branding, Bluetooth status, battery percentage, mode, last action (Bluetooth-only state)
- [x] Pairing screen with countdown, reconnect, securing, not-paired, and keyboard-mode states
- [x] Show unavailable data honestly in Bluetooth-only mode (no invented titles, channels, or progress)
- [x] Battery status: percentage from M5Unified, fallback voltage estimate, charging state, low-battery colors, HID battery service updates
- [x] Power management: screen timeout (dim after 30 s, off after 90 s), brightness, wake on key press (wake key consumed), pairing keeps the screen awake
- [x] No continuous screen redraws or high-frequency polling (redraw on model change; battery poll every 10 s)
- [ ] Channel name, current program, playback progress, Live / time-shifted / on-demand state (needs Milestone 3 backend data)
- [ ] Menus: Remote Control, Program Guide, Now Playing, Play On, Favorites, Search, Universal Remote, Settings, System Status
- [ ] Optional deep sleep policy (BLE HID connection must stay alive while in use; screen-off is the current power saving)

## Milestone 3 — Smart Remote network integration

- [ ] Implement the versioned protocol in PROTOCOL.md
- [ ] Explicit device pairing, per-device authentication, secure credential storage in NVS
- [ ] Device revocation, configurable server address, connection recovery, request timeouts
- [ ] Offline Bluetooth fallback
- [ ] Mock API fixtures and integration tests before a live backend is required
- [ ] Never commit credentials, home-network details, Tailscale addresses, or private media data
- [ ] Exact backend changes documented in PROTOCOL.md and MATTFLIX-APP-CONTRACT.md (no changes to the MattFlix repository from here)

## Milestone 4 — Television destination control

- [ ] Select playback destinations through the backend: Kali local monitor, Roku, Fire TV, Chromecast-compatible receivers, MattFlix browser clients, Jellyfin where supported
- [ ] Cardputer and backend act as controller only; no full stream decoding or transport
- [ ] Show device availability, active destination, and failures accurately
- [ ] No unsupported casting protocols; no success claims without backend confirmation

## Milestone 5 — Universal infrared remote

- [ ] Use the built-in IR emitter on G44 for television power, volume, mute, input selection, navigation
- [ ] Configurable and selectable television profiles with documented protocols and authorized codes
- [ ] Explicit user action for every transmission
- [ ] No IR learning (the ADV has no receiver)

## Milestone 6 — Advanced features

- [ ] Configurable shortcut buttons
- [ ] One-button switch between Live TV and On Demand
- [ ] Continue Watching
- [ ] Search with the physical keyboard
- [ ] Sleep timer
- [ ] Autoplay next episode settings
- [ ] Recently watched channels
- [ ] Custom channel favorites
- [ ] Multiple television profiles
- [ ] Optional keypress sounds from original synthesized tones
- [ ] Offline cached channel lists
- [ ] Firmware version and diagnostics page
- [ ] Keep performance responsive and battery use reasonable

## Milestone 7 — Validation and release

- [x] Versioned application-only firmware binary for 0.2.0 in `releases/v0.2.0/` (2026-12-28)
- [x] SHA-256 checksum file `releases/v0.2.0/SHA256SUMS`
- [x] Bluetooth pairing instructions and physical hardware acceptance checklist (`INSTALL.md`)
- [x] Safe-installation notes for the existing Cardputer ADV Flipper/Bruce dual-boot firmware (`INSTALL.md`)
- [ ] Reproducible release builds (pinned toolchain confirmed; full reproducibility not verified)
- [ ] Release notes and hardware compatibility statement finalized after hardware acceptance
- [ ] Backup and recovery instructions verified on hardware
- [ ] Launcher installation instructions where supported (launcher not yet identified)
- [ ] USB flashing instructions, Kali Bluetooth pairing instructions, complete key map, troubleshooting guide
- [ ] Validate: compilation, BLE HID reports, numeric channel entry, key release, pairing and reconnect, sleep and wake, battery reporting, display bounds, network recovery, auth and credential handling, malformed backend responses, offline operation
- [ ] Clearly separate software tests from physical hardware acceptance

## Out of scope — main MattFlix application

The main MattFlix application repository owns the backend companion API and the generic television remote / Bluetooth HID controller support (Settings wizard, Linux `EV_KEY` handling, Spotlight preservation, G60S Pro discovery when hardware arrives, grab policy, regression tests, Help channel updates). That work was requested on 2026-12-28 and is not implemented here. It is documented separately in MATTFLIX-APP-CONTRACT.md.

## Working order

M1 and M2 firmware logic are implemented and compile. `develop` is pushed to origin. A versioned 0.2.0 binary, checksum, pairing instructions, and hardware acceptance checklist are prepared in `releases/v0.2.0/` and `INSTALL.md`. Next is physical hardware acceptance for M1/M2 (waiting for user approval), then M3, M4, M5, M6, M7. The Cardputer ADV Flipper/Bruce dual-boot uses both application slots, so a third firmware needs explicit approval to replace a slot; do not change the partition table or SD card. The main MattFlix application track runs separately in its own repository once access is available. Commit each completed milestone separately. Push only the development branch until release approval. Never flash without approval and a backup.

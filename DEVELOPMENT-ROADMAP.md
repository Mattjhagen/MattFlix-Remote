# MattFlix Remote — Development Roadmap

Status key: `[x]` done, `[ ]` not started, `[~]` in progress.

This roadmap covers firmware in this repository. MattFlix platform (backend and client) work belongs to the main MattFlix repository and is tracked in INTEGRATION-HANDOFF.md and the parallel track at the end.

## Milestone 0 — Project initialization (complete, 2026-12-28)

- [x] Inspect workstation and repository (PlatformIO, ESP32-S3 toolchains, USB serial, Git state)
- [x] Verify Cardputer ADV hardware facts from official M5Stack documentation (HARDWARE.md)
- [x] Create README.md, AGENTS.md, DEVELOPMENT-ROADMAP.md, CHATGPT-HANDOFF-LATEST.md, HARDWARE.md, PROTOCOL.md, INTEGRATION-HANDOFF.md, .gitignore, platformio.ini
- [x] Create source and test directories (`src/`, `test/test_core/`)
- [x] Pin the platform and libraries
- [x] Compile for Cardputer ADV and run host unit tests
- [x] Write the backup procedure without flashing
- [x] Initial development checkpoint commit

Limits of M0: no physical backup was taken (no Cardputer on USB), nothing was flashed, and the existing launcher was not inspected.

## Milestone 1 — Bluetooth HID remote

- [ ] BLE HOGP device on NimBLE-Arduino, advertised as **MattFlix Remote**
- [ ] HID report map: boot keyboard (standard key reports) and consumer media-control reports
- [ ] LE Secure Connections pairing and bonding; explicit pairing mode with timeout
- [ ] Automatic reconnect to the bonded host; forget paired host
- [ ] Connection status callbacks; low-power behaviour
- [ ] Clean key release on every path (release, debounce timeout, disconnect, pairing loss)
- [ ] Configurable key repeat and debounce
- [ ] Remote-control mode and normal keyboard mode
- [ ] Manual physical key presses only; no keystroke injection
- [ ] Default key mapping from `lib/mattflix_core/src/keymap.cpp`, confirmed against MattFlix shortcuts
- [ ] Acceptance on Kali Linux with BlueZ as a standard input device, no custom kernel driver

## Milestone 2 — Midnight user interface

- [ ] Main screen: MattFlix logo, Bluetooth status, Wi-Fi status, battery percentage, mode, selected channel, channel name, current program, playback progress, Live / time-shifted / on-demand state
- [ ] Show unavailable data honestly in Bluetooth-only mode (no invented titles or progress)
- [ ] Menus: Remote Control, Program Guide, Now Playing, Play On, Favorites, Search, Universal Remote, Settings, System Status
- [ ] Power management: screen timeout, brightness, dim mode, wake on key press where supported, automatic power saving, battery warnings
- [ ] No continuous screen redraws or high-frequency polling

## Milestone 3 — Smart Remote network integration

- [ ] Implement the versioned protocol in PROTOCOL.md
- [ ] Explicit device pairing, per-device authentication, secure credential storage in NVS
- [ ] Device revocation, configurable server address, connection recovery, request timeouts
- [ ] Offline Bluetooth fallback
- [ ] Mock API fixtures and integration tests before a live backend is required
- [ ] Never commit credentials, home-network details, Tailscale addresses, or private media data
- [ ] Exact backend changes documented in INTEGRATION-HANDOFF.md (no changes to the MattFlix repository from here)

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

- [ ] Reproducible release builds
- [ ] Installable firmware binary, merged image or documented flashing offsets
- [ ] SHA-256 checksum, version number, release notes, hardware compatibility statement
- [ ] Backup and recovery instructions
- [ ] Launcher installation instructions where supported
- [ ] USB flashing instructions, Kali Bluetooth pairing instructions, complete key map, troubleshooting guide
- [ ] Validate: compilation, BLE HID reports, numeric channel entry, key release, pairing and reconnect, sleep and wake, battery reporting, display bounds, network recovery, auth and credential handling, malformed backend responses, offline operation
- [ ] Clearly separate software tests from physical hardware acceptance

## Parallel track — MattFlix platform generic TV remote support (requested 2026-12-28)

This belongs to the main MattFlix repository, not this firmware repository. The MattFlix repository was not on the development workstation, so it is **not started**. Specification: INTEGRATION-HANDOFF.md, section B.

- [ ] Linux EV_KEY and standard keyboard event input with device identity (evdev)
- [ ] Support Logitech Spotlight (preserve existing implementation), G60S Pro, MattFlix Remote, generic keyboards and numeric keypads
- [ ] No hardcoded G60S Pro device IDs or button mappings; evtest-based discovery and calibration when the hardware arrives
- [ ] Settings remote configuration wizard: discover devices, test buttons, assign actions, save per-device mappings, reset to defaults, connection status, multiple simultaneous remotes, duplicate-event prevention
- [ ] Actions: direct numeric channel tuning, channel up/down, last channel, guide, home, back, select, play/pause, rewind/fast-forward, volume and mute, Start Over, Go Live, Favorites, Cast, Search, Exit
- [ ] Do not exclusively grab ordinary keyboards or mice; isolate only explicitly configured remote devices when required
- [ ] Regression tests
- [ ] Update the MattFlix Help channel, development roadmap, and handoff

## Working order

M1, then M2, then M3, M4, M5, M6, M7. The MattFlix platform track can run in parallel in its own repository once access is available. Commit each completed milestone separately. Push only the development branch until release approval.

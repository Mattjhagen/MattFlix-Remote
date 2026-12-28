# MattFlix Application Integration Contract

Status: 2026-12-28. This document is the separate contract between the MattFlix Remote firmware (this repository) and the main MattFlix application on the Kali workstation and Dell R510. **This repository contains firmware only.** Nothing in sections 2 and 3 is implemented here.

Sections:

1. Implemented BLE HID contract (firmware side)
2. Companion network protocol contract (Milestones 3-4)
3. Main MattFlix application work: generic television remotes and Bluetooth HID controllers

## 1. BLE HID contract (implemented in firmware 0.2.0, not hardware-tested)

The Cardputer ADV is a standard Bluetooth Low Energy Human Interface Device (HID over GATT). Hosts need no custom kernel driver or companion application for basic use.

| Item | Value |
| --- | --- |
| Advertised name | `MattFlix Remote` |
| Appearance | `0x03C1` (keyboard) |
| Services | Generic Access, Device Information (`0x180A`, manufacturer "MattFlix"), Battery (`0x180F`), HID (`0x1812`) |
| Report protocol | Report IDs 1 and 2 |
| Security | LE Secure Connections, bonding enabled, Just Works (NoInputNoOutput), no passkey or MITM |
| Pairing window | 120 seconds. Starts automatically at first boot with no bonds, or with Fn+B |
| Reconnect | Advertises only for bonded hosts (controller whitelist) |
| Forget host | Fn+F deletes all bonds and stops reconnecting |

### HID reports

- **Report ID 1, keyboard input:** 9 bytes over GATT = report ID, modifier byte, reserved byte, then up to 6 USB HID keyboard usages (page `0x07`). Release report is all zeros after the ID.
- **Report ID 2, consumer control input:** 3 bytes over GATT = report ID, then a 16-bit little-endian usage from page `0x0C`. Release report has usage `0x0000`.
- **Keyboard LEDs:** output report ID 1 is present. LED state is not used yet.
- **Boot keyboard input/output:** characteristics are present. The firmware sends notifications on the report characteristics only. If the main application needs boot-protocol reports, verify it on hardware and request a firmware change.

Usages sent by remote-control mode:

| Action | HID output |
| --- | --- |
| Digits 0-9 | Keyboard usages `0x27` (0) and `0x1E`-`0x26` (1-9) |
| Channel Up / Down | `W` / `S` keyboard usages |
| Navigate Left / Right | `A` / `D` keyboard usages |
| Select / Back | Enter (`0x28`) / Esc (`0x29`) |
| Guide / Home / Last Channel | `G` / `H` / `L` keyboard usages |
| Start Over / Go Live | `R` / `V` keyboard usages |
| Cast / Favorites / Search | `C` / `F` / `/` keyboard usages |
| Playback Destination | `T` keyboard usage |
| Play / Pause | Consumer Play/Pause `0x00CD` |
| Volume Up / Down | Consumer `0x00E9` / `0x00EA` |
| Mute | Consumer `0x00E2` |
| Rewind / Fast Forward | Consumer `0x00B4` / `0x00B3` (actions exist; no default key) |
| Exit | No HID output (action exists; no default key) |
| Navigation Up / Down / Left / Right actions | Arrow keys `0x52`, `0x51`, `0x50`, `0x4F` (no default physical key) |

Remote-control mode sends one key tap per press. Repeatable actions (channel, volume, navigation, rewind, fast-forward) send taps while the key is held. Every tap has a matching release.

### On-device controls

Cardputer ADV has no Esc key. Backspace is an alias for Back.

| Control | Effect |
| --- | --- |
| Fn+B | Start a 120-second pairing window |
| Fn+M | Toggle Remote mode and Keyboard mode |
| Fn+F | Forget all bonded hosts |

Keyboard mode passes printable ASCII, Enter, Backspace, and Space as keyboard HID reports, with Shift for uppercase and shifted symbols. It does not forward Ctrl, Alt, Tab, arrow keys, or Fn combinations. The host repeats held keys itself. Before a mode switch, pairing start, forget, or display wake, all held keys are released. On disconnect the firmware clears local key state because the link is already gone.

### Expectations for the main MattFlix application

- Treat the remote as a standard keyboard and consumer-control HID device.
- Identify it by its Bluetooth name `MattFlix Remote`, not by a fixed address.
- Map the keyboard shortcuts in the table above in the MattFlix input layer. Keyboard mode lets the user type into Search or other text fields.
- Do not hardcode a Bluetooth address; pairing is per host.

## 2. Companion network protocol contract (Milestones 3-4)

Status: draft. Protocol specification: [PROTOCOL.md](PROTOCOL.md). The MattFlix repository was not available on the development workstation on 2026-12-28. Not implemented on either side.

Required backend changes in the main MattFlix application:

1. **Versioned local API.** Serve `/api/remote/v1` over HTTPS on the local network only. Do not expose it to the internet, a public tunnel, or Tailscale. Bind and firewall it for LAN use only.
2. **Pairing.** Add `POST /api/remote/v1/pair` with 6-digit codes that expire after 120 s. Show and approve the code in MattFlix Settings ("Remote control" → "Pair a remote"). Issue a random per-device token and store only its hash. Return device ID, token, and the server certificate SHA-256 fingerprint.
3. **Authentication middleware.** Require `Authorization: Bearer <device_token>` on all endpoints except `/pair`. Return `401 unauthorized` for invalid tokens and `403 revoked` for revoked devices.
4. **Revocation.** Add a device list and revoke action in MattFlix Settings. Invalidate the token and close active sessions immediately.
5. **State endpoints.** Implement the read endpoints in PROTOCOL.md section 5 from existing MattFlix state: current channel, channel list, guide, now playing, favorites, continue watching, recently added, search, destinations. Use `null` for unknown values; never estimate progress.
6. **Action executor.** Add `POST /actions` for the action vocabulary in PROTOCOL.md section 4. Return `accepted` and `confirmed` truthfully. Only return `confirmed: true` after the destination confirms the state change.
7. **Playback destinations.** Add destination discovery and selection for Kali local monitor, Roku, Fire TV, Chromecast-compatible receivers, MattFlix browser clients, and Jellyfin clients where supported. Use existing integrations. Report reachability and active destination accurately. Do not claim success without confirmation.
8. **TLS.** Provide a stable certificate or stable certificate fingerprint that the remote can pin during pairing.
9. **Contract tests.** Test against the mock fixtures in PROTOCOL.md section 10: normal, empty, malformed, unauthorized, revoked, unavailable, and timeout cases.
10. **Help docs.** Document remote pairing and usage in the MattFlix Help content after the API is live.

## 3. Main MattFlix application: generic television remote and Bluetooth HID controller support

Requested: 2026-12-28. Status: **not started**. This work belongs to the main MattFlix repository, not this firmware repository. The MattFlix repository was not on the development workstation. No code for this work exists in MattFlix-Remote. This section preserves the request as a handoff.

Requested work, to be done in the MattFlix repository:

- **Input devices:** Logitech Spotlight (preserve the existing implementation), G60S Pro dual-mode Bluetooth/2.4 GHz remote, MattFlix Remote (M5Stack Cardputer ADV over BLE HID), generic keyboards and numeric keypads.
- **Input layer:** support Linux `EV_KEY` events and standard keyboard events. Identify devices by their evdev identity (name, vendor ID, product ID, physical path) and store mappings per device.
- **G60S Pro:** do not hardcode unverified device IDs or button mappings. Add support when the hardware arrives, using this evtest-based discovery and calibration procedure:
  1. Connect the remote to the Linux host (Bluetooth or 2.4 GHz receiver). List candidates: `ls -l /dev/input/by-id/`.
  2. Run `sudo evtest` and select the device. Press each button and record the event type, code, and value (`EV_KEY`, `KEY_*` codes).
  3. Enter the discovered device identity and button codes in the Settings wizard, assign actions, test each button, and save.
  4. Verify that the remote works, no duplicate events occur, and ordinary keyboards/mice still work.
  5. Only then add the device to a verified default profile.
- **Remote configuration wizard under Settings:**
  - discover supported input devices
  - test individual buttons
  - assign buttons to MattFlix actions
  - save per-device mappings
  - reset to default mappings
  - display connection status
  - support multiple connected remotes at the same time
  - prevent duplicate input events (for example, the same key arriving from two devices, or the same physical device exposed through two event nodes)
- **Actions:** direct numeric channel tuning; channel up/down; last channel; guide; home; back; select; play/pause; rewind/fast-forward; volume and mute; Start Over; Go Live; Favorites; Cast; Search; Exit. These align with PROTOCOL.md section 4 and the HID outputs in section 1.
- **Grab policy:** never exclusively grab ordinary keyboards or mice. Only isolate (for example with `EVIOCGRAB`) explicitly configured remote devices when required. Restore normal behavior when a device is removed or unconfigured.
- **Tests:** regression tests for mapping persistence, reset to defaults, duplicate-event suppression, multi-device routing, wizard discovery, and the grab policy. Keep existing Spotlight tests passing.
- **Docs:** update the MattFlix Help channel, the MattFlix development roadmap, and the handoff after implementation.

To proceed, this work needs the path or access to the MattFlix repository (or the Kali host it lives on) and approval to modify it.

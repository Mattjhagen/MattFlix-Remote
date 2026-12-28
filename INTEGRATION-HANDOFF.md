# MattFlix Backend Integration Handoff

This file lists work that belongs to the main MattFlix platform (Kali workstation and Dell R510). This repository does not modify MattFlix. Nothing in this file is implemented yet.

## A. Companion Remote API for MattFlix Remote (Milestones 3-4)

Status: draft. Protocol specification: PROTOCOL.md. The main MattFlix repository was not available on the development workstation on 2026-12-28.

Required backend changes:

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

## B. Generic television remote and Bluetooth HID controller support in MattFlix

Requested: 2026-12-28. Status: **not started**. Blocked: the MattFlix repository is not on the development workstation (only MattFlix-Remote is present). Do not implement this from the MattFlix-Remote repository.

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
- **Actions:** direct numeric channel tuning; channel up/down; last channel; guide; home; back; select; play/pause; rewind/fast-forward; volume and mute; Start Over; Go Live; Favorites; Cast; Search; Exit. These align with PROTOCOL.md section 4.
- **Grab policy:** never exclusively grab ordinary keyboards or mice. Only isolate (for example with `EVIOCGRAB`) explicitly configured remote devices when required. Restore normal behavior when a device is removed or unconfigured.
- **Tests:** regression tests for mapping persistence, reset to defaults, duplicate-event suppression, multi-device routing, wizard discovery, and the grab policy. Keep existing Spotlight tests passing.
- **Docs:** update the MattFlix Help channel, the MattFlix development roadmap, and the handoff after implementation.

To proceed, this work needs the path or access to the MattFlix repository (or the Kali host it lives on) and approval to modify it.

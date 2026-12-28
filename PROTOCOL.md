# MattFlix Remote Control Protocol (Draft)

Status: **draft for Milestone 3**. Not implemented on either side yet.

This document defines the versioned protocol between the MattFlix Remote firmware and a MattFlix companion API on the Kali workstation. The main MattFlix repository is not modified by this project; required backend work is listed in INTEGRATION-HANDOFF.md.

## 1. Goals

- Control MattFlix over the local network with explicit, per-device authentication.
- Allow the owner to revoke any paired remote.
- Never fabricate data. Show only what the backend confirms, or mark the value unavailable.
- Fall back to Bluetooth HID when the network or backend is not available.

## 2. Transport and versioning

- HTTPS over the local network. Base path: `/api/remote/v1`.
- Configurable server address (host and port, set during pairing and editable in Settings).
- JSON UTF-8. Requests send `Content-Type: application/json`; responses use `Content-Type: application/json`.
- TLS: validate the server certificate. During pairing the backend shows its certificate SHA-256 fingerprint; the firmware stores the confirmed fingerprint in NVS and rejects a later mismatch until the user re-pairs (trust on first use with explicit confirmation).
- Timeouts: connect 3 s, response 5 s. At most one retry per request with short backoff. After two consecutive failures the remote enters offline state and retries with backoff from 5 s up to 60 s.
- Do not poll continuously. Refresh when a screen opens or after an action. While a status screen is visible, refresh at most every 15 s. Stop network activity while the screen is dimmed or off.

## 3. Pairing and authentication

Pairing is explicit and per device.

1. The user opens MattFlix Settings, "Remote control", "Pair a remote". MattFlix shows a 6-digit pairing code that expires after 120 s.
2. On the Cardputer: Settings, "MattFlix pairing". Enter or confirm the server address, then type the 6-digit code on the physical keyboard.
3. The remote calls `POST /api/remote/v1/pair` (unauthenticated) with the code and its device information.
4. The backend verifies the code, creates a device record, and returns a device ID and a random device token (at least 32 bytes, base64url). The backend stores only a hash of the token.
5. The firmware stores the server address, device ID, token, and certificate fingerprint in NVS. The token is never logged and never shown again.
6. All other requests send `Authorization: Bearer <device_token>`.

- `401 unauthorized`: missing, invalid, or expired token.
- `403 revoked`: the device was revoked in MattFlix Settings. The firmware deletes the stored token and shows "Remote revoked".
- `GET /device/me` returns the device record and protocol version supported by the server.
- Revocation happens in the MattFlix UI. The remote cannot revoke itself.
- "Forget server" in the remote Settings deletes the local token and fingerprint.
- The API is never exposed publicly and never forwarded through a public tunnel.

## 4. Action vocabulary

Every remote command is one action ID from this list. The same IDs are used by the firmware key map and by `POST /actions`.

| Action ID | Meaning | Value |
| --- | --- | --- |
| `channel.tune` | Tune a channel by number | Channel number string, for example `"7"` |
| `channel.up` | Next channel | none |
| `channel.down` | Previous channel | none |
| `channel.last` | Return to last channel | none |
| `guide.open` | Open program guide | none |
| `home.open` | Open Midnight Home | none |
| `nav.back` | Back | none |
| `nav.select` | Select | none |
| `playback.play_pause` | Play or pause | none |
| `playback.rewind` | Rewind | none |
| `playback.fast_forward` | Fast-forward | none |
| `volume.up` | Volume up | none |
| `volume.down` | Volume down | none |
| `mute.toggle` | Mute or unmute | none |
| `playback.start_over` | Start Over for the current program | none |
| `playback.go_live` | Go Live from time-shifted playback | none |
| `favorites.open` | Open Favorites | none |
| `cast.open` | Open Cast / destination menu | none |
| `search.open` | Open Search | none |
| `destination.select` | Select playback destination | Destination ID |
| `app.exit` | Exit MattFlix | none |

The firmware action enum in `lib/mattflix_core/include/mattflix_core/remote_action.h` maps to these IDs. Keep both lists in sync.

## 5. Endpoints

All endpoints are under `/api/remote/v1` unless noted. All except `/pair` require the bearer token.

| Method | Path | Purpose |
| --- | --- | --- |
| POST | `/pair` | Pair a remote with a 6-digit code |
| GET | `/device/me` | Device record and server capabilities |
| GET | `/channels/current` | Current channel |
| GET | `/channels` | Channel list |
| GET | `/guide?start=<epoch>&end=<epoch>` | Program guide entries |
| GET | `/now-playing` | Playback state for the active destination |
| GET | `/destinations` | Playback destinations and availability |
| GET | `/favorites` | Favorite channels and programs |
| GET | `/continue-watching` | Continue Watching list |
| GET | `/recently-added` | Recently added programs |
| GET | `/search?q=<text>` | On-demand and channel search |
| POST | `/actions` | Execute one action from section 4 |
| POST | `/destinations/select` | Select the active playback destination |

### Examples

`POST /pair`

```json
{
  "code": "482913",
  "device": {
    "name": "MattFlix Remote",
    "hardware": "M5Stack Cardputer ADV",
    "firmware": "0.1.0-m0"
  }
}
```

Response `200`:

```json
{
  "protocol": "mattflix-remote",
  "version": 1,
  "device_id": "dev_7f3a1c",
  "device_token": "<random base64url token>",
  "server_name": "mattflix-kali",
  "certificate_fingerprint_sha256": "<hex>"
}
```

`GET /channels/current`

```json
{
  "channel": {
    "id": "ch_5",
    "number": "5",
    "name": "Example Channel",
    "logo_url": null
  }
}
```

`channel` is `null` when no channel is active.

`GET /now-playing`

```json
{
  "state": "playing",
  "mode": "live",
  "channel": {"id": "ch_5", "number": "5", "name": "Example Channel"},
  "program": {
    "title": "Example Program",
    "subtitle": null,
    "start": 1798459200,
    "end": 1798462800,
    "description": null
  },
  "position_seconds": null,
  "duration_seconds": null,
  "destination": {"id": "kali", "name": "Kali monitor", "type": "local"}
}
```

- `state`: `playing`, `paused`, `stopped`, or `unknown`.
- `mode`: `live`, `time_shifted`, `on_demand`, or `unknown`.
- `position_seconds` and `duration_seconds` are integers when known and `null` otherwise. The firmware renders `null` as unavailable; it must never estimate or invent progress.
- Timestamps are epoch seconds.

`GET /destinations`

```json
{
  "destinations": [
    {"id": "kali", "name": "Kali monitor", "type": "local", "available": true, "active": true},
    {"id": "roku_living_room", "name": "Living room Roku", "type": "roku", "available": false, "active": false}
  ]
}
```

`type` is one of `local`, `roku`, `fire_tv`, `chromecast`, `browser`, `jellyfin`, `unknown`. Only report `available: true` after the backend confirms reachability.

`POST /actions`

```json
{"action": "channel.tune", "value": "7"}
```

Response `200`:

```json
{
  "accepted": true,
  "confirmed": true,
  "message": null
}
```

- `accepted: true` means the backend accepted the request.
- `confirmed: true` means the backend confirmed the resulting state. The firmware must not show a successful state change until `confirmed` is true or a follow-up `GET /now-playing` confirms it.

`POST /destinations/select`

```json
{"destination_id": "roku_living_room"}
```

Response `200`: `{"active": true}` after the backend confirms the switch. `409` with error code `unavailable` when the destination is not reachable.

`GET /search?q=...`

```json
{
  "query": "example",
  "results": [
    {
      "id": "media_42",
      "title": "Example Movie",
      "kind": "movie",
      "year": 2026,
      "available_destinations": ["kali", "roku_living_room"]
    }
  ]
}
```

## 6. Error model

```json
{"error": {"code": "unavailable", "message": "Destination is not reachable"}}
```

| HTTP | Code | Meaning |
| --- | --- | --- |
| 400 | `invalid_request` | Malformed JSON or missing field |
| 401 | `unauthorized` | Missing, invalid, or expired token |
| 403 | `revoked` | Device has been revoked |
| 404 | `not_found` | Unknown resource or channel |
| 409 | `unavailable` | Action or destination cannot be used now |
| 422 | `pairing_failed` | Pairing code invalid or expired |
| 429 | `rate_limited` | Too many requests |
| 500 | `internal` | Backend error |
| 503 | `unavailable` | Backend dependency is down |

The firmware must handle malformed JSON, non-JSON responses, HTTP 5xx, timeouts, and connection loss without crashing, and must show a clear error state.

## 7. Firmware behaviour

- **Bluetooth-only mode:** show Bluetooth status, battery, and operating mode. Show channel, program, and progress as unavailable ("-"). Never label cached data as live.
- **Cached data:** a cached channel list or guide may be shown only with a "cached, <time> ago" label and an offline indicator.
- **Credential storage:** NVS namespace `mattflix`. Never print tokens or pairing codes to logs. Clear on forget or revocation. Optional NVS encryption or flash encryption is a release hardening item.
- **Recovery:** on reconnect, fetch `/device/me` then `/now-playing`; resume from backend state, not from optimistic local state.
- **Low power:** no network polling when idle, dimmed, or off.

## 8. BLE HID profile (Milestone 1)

This is standard Bluetooth HID over GATT, separate from the HTTP protocol.

- Advertised device name: **MattFlix Remote**.
- Appearance: keyboard (0x03C1).
- Services: Generic Access, Device Information (0x180A), Battery (0x180F), HID (0x1812) with HID Information, Report Map, HID Control Point, Protocol Mode, and Report characteristics with Report Reference descriptors.
- Report Map: boot keyboard input report (modifiers, reserved, 6 key codes), keyboard output report (LED state), and a consumer control input report using standard usages: Play/Pause, Stop, Next Track, Previous Track, Volume Up, Volume Down, Mute. Menu and navigation keys use the keyboard report.
- Pairing: LE Secure Connections with bonding. Pairing mode is explicit and times out (target 120 s) or ends on first successful pairing. Normal operation only reconnects to a bonded host (advertiser filtering); advertising stays off when no host is bonded and pairing is not active.
- Forget host: delete all local bonds and stop reconnecting.
- Every key press produces a matching release. On disconnect, pairing loss, or error, all held keys are released first.
- Manual physical key presses only. No automated keystroke injection or scripted payloads.
- Configurable key repeat and debounce.

## 9. Proposed default key mapping (remote-control mode)

| Key | Action |
| --- | --- |
| 0-9 | Direct numeric channel entry |
| W / S | Channel up / down |
| A / D | Navigate left / right |
| Enter | Select |
| Space | Play/pause |
| G | Guide |
| H | Midnight Home |
| L | Last channel |
| R | Start Over |
| V | Go Live |
| C | Cast menu |
| F | Favorites |
| M | Mute |
| + / - | Volume up / down |
| Esc | Back |
| T | Playback destination |
| / | Search |

Rewind, Fast-forward, Exit, Playback destination navigation, and rewind/fast-forward keys are defined as actions but have no default key yet. Confirm all mappings against the real MattFlix shortcuts before release. The single source of truth is `lib/mattflix_core/src/keymap.cpp`, covered by `test/test_core/test_main.cpp`.

## 10. Mock fixtures and tests (Milestone 3)

Before a live backend is required, `test/fixtures/` will hold JSON fixtures for every endpoint: normal responses, empty results, unavailable data (`null` progress), malformed JSON, error bodies, and revoked-device responses. Host tests will exercise the protocol client against these fixtures. Integration tests against the live MattFlix API happen only after the backend work in INTEGRATION-HANDOFF.md is done.

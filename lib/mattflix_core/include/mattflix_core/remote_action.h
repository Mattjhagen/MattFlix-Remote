#pragma once

#include <cstdint>

namespace mattflix {

// Remote actions. The list matches the proposed action vocabulary in
// PROTOCOL.md so key mapping, BLE HID output, and the network command
// layer can share one type.
enum class RemoteAction : uint8_t {
  None = 0,
  Digit0,
  Digit1,
  Digit2,
  Digit3,
  Digit4,
  Digit5,
  Digit6,
  Digit7,
  Digit8,
  Digit9,
  ChannelUp,
  ChannelDown,
  NavUp,
  NavDown,
  NavLeft,
  NavRight,
  Select,
  Back,
  Exit,
  PlayPause,
  Rewind,
  FastForward,
  Guide,
  Home,
  LastChannel,
  StartOver,
  GoLive,
  Cast,
  Favorites,
  Search,
  VolumeUp,
  VolumeDown,
  Mute,
  PlaybackDestination,
  Count
};

// Stable lower-case identifier for logs, protocol payloads, and tests.
const char* toString(RemoteAction action);

// Short human-readable label for the display.
const char* displayName(RemoteAction action);

}  // namespace mattflix

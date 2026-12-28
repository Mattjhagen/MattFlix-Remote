#pragma once

#include <cstdint>

#include "mattflix_core/remote_action.h"

namespace mattflix {

// Keyboard report: Report ID 1, 8 bytes after the ID
// (modifier, reserved, up to 6 key codes).
inline constexpr uint8_t kHidReportIdKeyboard = 1;
inline constexpr uint8_t kHidReportIdConsumer = 2;

// Consumer usage page 0x0C usages used by the remote.
inline constexpr uint16_t kConsumerPlayPause = 0x00CD;
inline constexpr uint16_t kConsumerMute = 0x00E2;
inline constexpr uint16_t kConsumerVolumeUp = 0x00E9;
inline constexpr uint16_t kConsumerVolumeDown = 0x00EA;
inline constexpr uint16_t kConsumerFastForward = 0x00B3;
inline constexpr uint16_t kConsumerRewind = 0x00B4;

inline constexpr uint8_t kHidModifierLeftShift = 0x02;

// One HID output for a remote action. Either a keyboard key (keycode and
// optional modifier) or a consumer-control usage. consumer == true selects
// the consumer report; consumer == false selects the keyboard report.
struct HidOutput {
  bool consumer = false;
  uint8_t keycode = 0;    // USB HID keyboard usage (page 0x07)
  uint8_t modifier = 0;   // HID modifier bits
  uint16_t usage = 0;     // Consumer usage (page 0x0C) when consumer is true
};

// USB HID keyboard usage for one ASCII character (0 if unmapped).
uint8_t hidKeycodeForAscii(uint8_t ascii);

// HID modifier bits needed for one ASCII character.
uint8_t hidModifierForAscii(uint8_t ascii);

// HID output for a remote action. Returns false when the action has no HID
// output (for example None, Exit, or Count). Keyboard-mode output is built
// from ASCII characters with hidKeycodeForAscii instead.
bool hidOutputForAction(RemoteAction action, HidOutput* out);

// True for actions that should repeat while a key is held (channel, volume,
// navigation, rewind, fast-forward).
bool isRepeatableAction(RemoteAction action);

}  // namespace mattflix

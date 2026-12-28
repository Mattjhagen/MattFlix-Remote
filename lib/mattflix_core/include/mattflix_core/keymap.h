#pragma once

#include <cstdint>

#include "mattflix_core/remote_action.h"

namespace mattflix {

// ASCII key codes used by the keyboard layer.
inline constexpr uint8_t kKeyNone = 0x00;
inline constexpr uint8_t kKeyBackspace = 0x08;
inline constexpr uint8_t kKeyTab = 0x09;
inline constexpr uint8_t kKeyEnter = 0x0D;
inline constexpr uint8_t kKeyEsc = 0x1B;
inline constexpr uint8_t kKeySpace = 0x20;

// Default mapping for remote-control mode. Letters are case-insensitive.
// Returns RemoteAction::None for unmapped keys. These are proposed mappings;
// confirm them against the MattFlix shortcuts before release.
RemoteAction defaultRemoteActionForKey(uint8_t asciiKey);

bool isChannelDigit(RemoteAction action);

// 0-9 for Digit0..Digit9, -1 for every other action.
int8_t channelDigit(RemoteAction action);

}  // namespace mattflix

#include "mattflix_core/keymap.h"

namespace mattflix {
namespace {

constexpr uint8_t toLowerAscii(uint8_t c) {
  return (c >= 'A' && c <= 'Z') ? static_cast<uint8_t>(c - 'A' + 'a') : c;
}

}  // namespace

RemoteAction defaultRemoteActionForKey(uint8_t asciiKey) {
  if (asciiKey >= '0' && asciiKey <= '9') {
    return static_cast<RemoteAction>(static_cast<uint8_t>(RemoteAction::Digit0) +
                                     (asciiKey - '0'));
  }
  if (asciiKey == '+') return RemoteAction::VolumeUp;
  if (asciiKey == '-') return RemoteAction::VolumeDown;
  if (asciiKey == '/') return RemoteAction::Search;

  switch (toLowerAscii(asciiKey)) {
    case 'w': return RemoteAction::ChannelUp;
    case 's': return RemoteAction::ChannelDown;
    case 'a': return RemoteAction::NavLeft;
    case 'd': return RemoteAction::NavRight;
    case kKeyEnter: return RemoteAction::Select;
    case kKeySpace: return RemoteAction::PlayPause;
    case 'g': return RemoteAction::Guide;
    case 'h': return RemoteAction::Home;
    case 'l': return RemoteAction::LastChannel;
    case 'r': return RemoteAction::StartOver;
    case 'v': return RemoteAction::GoLive;
    case 'c': return RemoteAction::Cast;
    case 'f': return RemoteAction::Favorites;
    case 'm': return RemoteAction::Mute;
    case kKeyEsc: return RemoteAction::Back;
    case kKeyBackspace: return RemoteAction::Back;
    case 't': return RemoteAction::PlaybackDestination;
    default: return RemoteAction::None;
  }
}

bool isChannelDigit(RemoteAction action) {
  return action >= RemoteAction::Digit0 && action <= RemoteAction::Digit9;
}

int8_t channelDigit(RemoteAction action) {
  if (!isChannelDigit(action)) {
    return -1;
  }
  return static_cast<int8_t>(static_cast<uint8_t>(action) -
                             static_cast<uint8_t>(RemoteAction::Digit0));
}

}  // namespace mattflix

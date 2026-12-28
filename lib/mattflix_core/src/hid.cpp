#include "mattflix_core/hid.h"

namespace mattflix {
namespace {

struct AsciiKey {
  uint8_t ascii;
  uint8_t usage;
  uint8_t modifier;
};

constexpr AsciiKey kAsciiMap[] = {
    {0x08, 0x2A, 0},  // Backspace
    {0x09, 0x2B, 0},  // Tab
    {0x0D, 0x28, 0},  // Enter
    {0x1B, 0x29, 0},  // Esc
    {0x20, 0x2C, 0},  // Space
    {'!', 0x1E, kHidModifierLeftShift},
    {'"', 0x34, kHidModifierLeftShift},
    {'#', 0x20, kHidModifierLeftShift},
    {'$', 0x21, kHidModifierLeftShift},
    {'%', 0x22, kHidModifierLeftShift},
    {'&', 0x24, kHidModifierLeftShift},
    {'\'', 0x34, 0},
    {'(', 0x26, kHidModifierLeftShift},
    {')', 0x27, kHidModifierLeftShift},
    {'*', 0x25, kHidModifierLeftShift},
    {'+', 0x2E, kHidModifierLeftShift},
    {',', 0x36, 0},
    {'-', 0x2D, 0},
    {'.', 0x37, 0},
    {'/', 0x38, 0},
    {'0', 0x27, 0},
    {'1', 0x1E, 0},
    {'2', 0x1F, 0},
    {'3', 0x20, 0},
    {'4', 0x21, 0},
    {'5', 0x22, 0},
    {'6', 0x23, 0},
    {'7', 0x24, 0},
    {'8', 0x25, 0},
    {'9', 0x26, 0},
    {':', 0x33, kHidModifierLeftShift},
    {';', 0x33, 0},
    {'<', 0x36, kHidModifierLeftShift},
    {'=', 0x2E, 0},
    {'>', 0x37, kHidModifierLeftShift},
    {'?', 0x38, kHidModifierLeftShift},
    {'@', 0x1F, kHidModifierLeftShift},
    {'[', 0x2F, 0},
    {'\\', 0x31, 0},
    {']', 0x30, 0},
    {'^', 0x23, kHidModifierLeftShift},
    {'_', 0x2D, kHidModifierLeftShift},
    {'`', 0x35, 0},
    {'{', 0x2F, kHidModifierLeftShift},
    {'|', 0x31, kHidModifierLeftShift},
    {'}', 0x30, kHidModifierLeftShift},
    {'~', 0x35, kHidModifierLeftShift},
};

HidOutput keyboardOutput(uint8_t usage, uint8_t modifier = 0) {
  HidOutput out;
  out.consumer = false;
  out.keycode = usage;
  out.modifier = modifier;
  return out;
}

HidOutput consumerOutput(uint16_t usage) {
  HidOutput out;
  out.consumer = true;
  out.usage = usage;
  return out;
}

}  // namespace

uint8_t hidKeycodeForAscii(uint8_t ascii) {
  if (ascii >= 'a' && ascii <= 'z') {
    return static_cast<uint8_t>(0x04 + (ascii - 'a'));
  }
  if (ascii >= 'A' && ascii <= 'Z') {
    return static_cast<uint8_t>(0x04 + (ascii - 'A'));
  }
  for (const AsciiKey& entry : kAsciiMap) {
    if (entry.ascii == ascii) {
      return entry.usage;
    }
  }
  return 0;
}

uint8_t hidModifierForAscii(uint8_t ascii) {
  if (ascii >= 'A' && ascii <= 'Z') {
    return kHidModifierLeftShift;
  }
  for (const AsciiKey& entry : kAsciiMap) {
    if (entry.ascii == ascii) {
      return entry.modifier;
    }
  }
  return 0;
}

bool hidOutputForAction(RemoteAction action, HidOutput* out) {
  if (out == nullptr) {
    return false;
  }
  *out = HidOutput{};

  switch (action) {
    case RemoteAction::Digit0:
      *out = keyboardOutput(0x27);
      return true;
    case RemoteAction::Digit1:
      *out = keyboardOutput(0x1E);
      return true;
    case RemoteAction::Digit2:
      *out = keyboardOutput(0x1F);
      return true;
    case RemoteAction::Digit3:
      *out = keyboardOutput(0x20);
      return true;
    case RemoteAction::Digit4:
      *out = keyboardOutput(0x21);
      return true;
    case RemoteAction::Digit5:
      *out = keyboardOutput(0x22);
      return true;
    case RemoteAction::Digit6:
      *out = keyboardOutput(0x23);
      return true;
    case RemoteAction::Digit7:
      *out = keyboardOutput(0x24);
      return true;
    case RemoteAction::Digit8:
      *out = keyboardOutput(0x25);
      return true;
    case RemoteAction::Digit9:
      *out = keyboardOutput(0x26);
      return true;
    case RemoteAction::ChannelUp:
      *out = keyboardOutput(hidKeycodeForAscii('w'));
      return true;
    case RemoteAction::ChannelDown:
      *out = keyboardOutput(hidKeycodeForAscii('s'));
      return true;
    case RemoteAction::NavUp:
      *out = keyboardOutput(0x52);
      return true;
    case RemoteAction::NavDown:
      *out = keyboardOutput(0x51);
      return true;
    case RemoteAction::NavLeft:
      *out = keyboardOutput(0x50);
      return true;
    case RemoteAction::NavRight:
      *out = keyboardOutput(0x4F);
      return true;
    case RemoteAction::Select:
      *out = keyboardOutput(0x28);
      return true;
    case RemoteAction::Back:
      *out = keyboardOutput(0x29);
      return true;
    case RemoteAction::PlayPause:
      *out = consumerOutput(kConsumerPlayPause);
      return true;
    case RemoteAction::Rewind:
      *out = consumerOutput(kConsumerRewind);
      return true;
    case RemoteAction::FastForward:
      *out = consumerOutput(kConsumerFastForward);
      return true;
    case RemoteAction::Guide:
      *out = keyboardOutput(hidKeycodeForAscii('g'));
      return true;
    case RemoteAction::Home:
      *out = keyboardOutput(hidKeycodeForAscii('h'));
      return true;
    case RemoteAction::LastChannel:
      *out = keyboardOutput(hidKeycodeForAscii('l'));
      return true;
    case RemoteAction::StartOver:
      *out = keyboardOutput(hidKeycodeForAscii('r'));
      return true;
    case RemoteAction::GoLive:
      *out = keyboardOutput(hidKeycodeForAscii('v'));
      return true;
    case RemoteAction::Cast:
      *out = keyboardOutput(hidKeycodeForAscii('c'));
      return true;
    case RemoteAction::Favorites:
      *out = keyboardOutput(hidKeycodeForAscii('f'));
      return true;
    case RemoteAction::Search:
      *out = keyboardOutput(hidKeycodeForAscii('/'));
      return true;
    case RemoteAction::VolumeUp:
      *out = consumerOutput(kConsumerVolumeUp);
      return true;
    case RemoteAction::VolumeDown:
      *out = consumerOutput(kConsumerVolumeDown);
      return true;
    case RemoteAction::Mute:
      *out = consumerOutput(kConsumerMute);
      return true;
    case RemoteAction::PlaybackDestination:
      *out = keyboardOutput(hidKeycodeForAscii('t'));
      return true;
    case RemoteAction::None:
    case RemoteAction::Exit:
    case RemoteAction::Count:
      return false;
  }
  return false;
}

bool isRepeatableAction(RemoteAction action) {
  switch (action) {
    case RemoteAction::ChannelUp:
    case RemoteAction::ChannelDown:
    case RemoteAction::NavUp:
    case RemoteAction::NavDown:
    case RemoteAction::NavLeft:
    case RemoteAction::NavRight:
    case RemoteAction::VolumeUp:
    case RemoteAction::VolumeDown:
    case RemoteAction::Rewind:
    case RemoteAction::FastForward:
      return true;
    default:
      return false;
  }
}

}  // namespace mattflix

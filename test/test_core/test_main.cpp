// Host unit tests for platform-independent MattFlix Remote logic.
// Run with: pio test -e native

#include <unity.h>

#include "mattflix_core/battery.h"
#include "mattflix_core/hid.h"
#include "mattflix_core/input_engine.h"
#include "mattflix_core/keymap.h"
#include "mattflix_core/remote_action.h"
#include "mattflix_core/version.h"

using mattflix::HidOutput;
using mattflix::InputEngine;
using mattflix::RemoteAction;
using mattflix::batteryPercentFromMillivolts;
using mattflix::defaultRemoteActionForKey;
using mattflix::hidKeycodeForAscii;
using mattflix::hidModifierForAscii;
using mattflix::hidOutputForAction;
using mattflix::isRepeatableAction;

void setUp(void) {}
void tearDown(void) {}

namespace {

void expectKey(uint8_t key, RemoteAction expected) {
  TEST_ASSERT_EQUAL(static_cast<int>(expected), static_cast<int>(defaultRemoteActionForKey(key)));
}

void test_identity(void) {
  TEST_ASSERT_EQUAL_STRING("MattFlix Remote", mattflix::kFirmwareName);
  TEST_ASSERT_EQUAL_STRING("Your television. Your world.", mattflix::kTagline);
  TEST_ASSERT_EQUAL_STRING("MattFlix Remote", mattflix::kBleDeviceName);
  TEST_ASSERT_EQUAL_UINT32(120000, mattflix::kPairingWindowMs);
}

void test_digits_direct_entry(void) {
  for (uint8_t d = 0; d < 10; ++d) {
    const RemoteAction action = defaultRemoteActionForKey(static_cast<uint8_t>('0' + d));
    TEST_ASSERT_TRUE(mattflix::isChannelDigit(action));
    TEST_ASSERT_EQUAL_INT(d, mattflix::channelDigit(action));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RemoteAction::Digit0) + d, static_cast<int>(action));
  }
}

void test_channel_and_navigation_keys(void) {
  expectKey('w', RemoteAction::ChannelUp);
  expectKey('W', RemoteAction::ChannelUp);
  expectKey('s', RemoteAction::ChannelDown);
  expectKey('S', RemoteAction::ChannelDown);
  expectKey('a', RemoteAction::NavLeft);
  expectKey('A', RemoteAction::NavLeft);
  expectKey('d', RemoteAction::NavRight);
  expectKey('D', RemoteAction::NavRight);
}

void test_control_keys(void) {
  expectKey(mattflix::kKeyEnter, RemoteAction::Select);
  expectKey(mattflix::kKeySpace, RemoteAction::PlayPause);
  expectKey('g', RemoteAction::Guide);
  expectKey('h', RemoteAction::Home);
  expectKey('l', RemoteAction::LastChannel);
  expectKey('r', RemoteAction::StartOver);
  expectKey('v', RemoteAction::GoLive);
  expectKey('c', RemoteAction::Cast);
  expectKey('f', RemoteAction::Favorites);
  expectKey('m', RemoteAction::Mute);
  expectKey('+', RemoteAction::VolumeUp);
  expectKey('-', RemoteAction::VolumeDown);
  expectKey(mattflix::kKeyEsc, RemoteAction::Back);
  expectKey(mattflix::kKeyBackspace, RemoteAction::Back);
  expectKey('t', RemoteAction::PlaybackDestination);
  expectKey('/', RemoteAction::Search);
}

void test_unmapped_keys(void) {
  expectKey(mattflix::kKeyNone, RemoteAction::None);
  expectKey('z', RemoteAction::None);
  expectKey('=', RemoteAction::None);
  expectKey(0xFF, RemoteAction::None);
}

void test_non_digit_helpers(void) {
  TEST_ASSERT_FALSE(mattflix::isChannelDigit(RemoteAction::ChannelUp));
  TEST_ASSERT_FALSE(mattflix::isChannelDigit(RemoteAction::None));
  TEST_ASSERT_EQUAL_INT(-1, mattflix::channelDigit(RemoteAction::ChannelUp));
  TEST_ASSERT_EQUAL_INT(-1, mattflix::channelDigit(RemoteAction::None));
}

void test_action_names(void) {
  TEST_ASSERT_EQUAL_STRING("none", mattflix::toString(RemoteAction::None));
  TEST_ASSERT_EQUAL_STRING("channel_up", mattflix::toString(RemoteAction::ChannelUp));
  TEST_ASSERT_EQUAL_STRING("play_pause", mattflix::toString(RemoteAction::PlayPause));
  TEST_ASSERT_EQUAL_STRING("start_over", mattflix::toString(RemoteAction::StartOver));
  TEST_ASSERT_EQUAL_STRING("go_live", mattflix::toString(RemoteAction::GoLive));
  TEST_ASSERT_EQUAL_STRING("playback_destination",
                           mattflix::toString(RemoteAction::PlaybackDestination));
  TEST_ASSERT_EQUAL_STRING("exit", mattflix::toString(RemoteAction::Exit));

  TEST_ASSERT_EQUAL_STRING("Ready", mattflix::displayName(RemoteAction::None));
  TEST_ASSERT_EQUAL_STRING("Channel Up", mattflix::displayName(RemoteAction::ChannelUp));
  TEST_ASSERT_EQUAL_STRING("Play / Pause", mattflix::displayName(RemoteAction::PlayPause));
  TEST_ASSERT_EQUAL_STRING("Start Over", mattflix::displayName(RemoteAction::StartOver));
  TEST_ASSERT_EQUAL_STRING("Go Live", mattflix::displayName(RemoteAction::GoLive));
  TEST_ASSERT_EQUAL_STRING("Playback Dest",
                           mattflix::displayName(RemoteAction::PlaybackDestination));
}

void test_ascii_to_hid_keyboard_usage(void) {
  TEST_ASSERT_EQUAL_HEX8(0x04, hidKeycodeForAscii('a'));
  TEST_ASSERT_EQUAL_HEX8(0x04, hidKeycodeForAscii('A'));
  TEST_ASSERT_EQUAL_HEX8(0x1D, hidKeycodeForAscii('z'));
  TEST_ASSERT_EQUAL_HEX8(0x27, hidKeycodeForAscii('0'));
  TEST_ASSERT_EQUAL_HEX8(0x1E, hidKeycodeForAscii('1'));
  TEST_ASSERT_EQUAL_HEX8(0x26, hidKeycodeForAscii('9'));
  TEST_ASSERT_EQUAL_HEX8(0x2C, hidKeycodeForAscii(' '));
  TEST_ASSERT_EQUAL_HEX8(0x28, hidKeycodeForAscii(mattflix::kKeyEnter));
  TEST_ASSERT_EQUAL_HEX8(0x29, hidKeycodeForAscii(mattflix::kKeyEsc));
  TEST_ASSERT_EQUAL_HEX8(0x2A, hidKeycodeForAscii(mattflix::kKeyBackspace));
  TEST_ASSERT_EQUAL_HEX8(0, hidKeycodeForAscii(0xFF));

  TEST_ASSERT_EQUAL_HEX8(0, hidModifierForAscii('a'));
  TEST_ASSERT_EQUAL_HEX8(mattflix::kHidModifierLeftShift, hidModifierForAscii('A'));
  TEST_ASSERT_EQUAL_HEX8(mattflix::kHidModifierLeftShift, hidModifierForAscii('+'));
  TEST_ASSERT_EQUAL_HEX8(0, hidModifierForAscii('-'));
}

void test_action_to_hid_output(void) {
  HidOutput out;
  TEST_ASSERT_TRUE(hidOutputForAction(RemoteAction::ChannelUp, &out));
  TEST_ASSERT_FALSE(out.consumer);
  TEST_ASSERT_EQUAL_HEX8(hidKeycodeForAscii('w'), out.keycode);

  TEST_ASSERT_TRUE(hidOutputForAction(RemoteAction::Digit7, &out));
  TEST_ASSERT_EQUAL_HEX8(0x24, out.keycode);

  TEST_ASSERT_TRUE(hidOutputForAction(RemoteAction::PlayPause, &out));
  TEST_ASSERT_TRUE(out.consumer);
  TEST_ASSERT_EQUAL_HEX16(mattflix::kConsumerPlayPause, out.usage);

  TEST_ASSERT_TRUE(hidOutputForAction(RemoteAction::VolumeUp, &out));
  TEST_ASSERT_TRUE(out.consumer);
  TEST_ASSERT_EQUAL_HEX16(mattflix::kConsumerVolumeUp, out.usage);

  TEST_ASSERT_TRUE(hidOutputForAction(RemoteAction::Mute, &out));
  TEST_ASSERT_TRUE(out.consumer);
  TEST_ASSERT_EQUAL_HEX16(mattflix::kConsumerMute, out.usage);

  TEST_ASSERT_FALSE(hidOutputForAction(RemoteAction::None, &out));
  TEST_ASSERT_FALSE(hidOutputForAction(RemoteAction::Exit, &out));
  TEST_ASSERT_FALSE(hidOutputForAction(RemoteAction::Count, &out));
}

void test_repeatable_actions(void) {
  TEST_ASSERT_TRUE(isRepeatableAction(RemoteAction::ChannelUp));
  TEST_ASSERT_TRUE(isRepeatableAction(RemoteAction::VolumeDown));
  TEST_ASSERT_TRUE(isRepeatableAction(RemoteAction::NavLeft));
  TEST_ASSERT_FALSE(isRepeatableAction(RemoteAction::Select));
  TEST_ASSERT_FALSE(isRepeatableAction(RemoteAction::Mute));
  TEST_ASSERT_FALSE(isRepeatableAction(RemoteAction::Guide));
}

void test_battery_fallback_percent(void) {
  TEST_ASSERT_EQUAL_INT(0, batteryPercentFromMillivolts(0));
  TEST_ASSERT_EQUAL_INT(0, batteryPercentFromMillivolts(3200));
  TEST_ASSERT_EQUAL_INT(0, batteryPercentFromMillivolts(3300));
  TEST_ASSERT_EQUAL_INT(50, batteryPercentFromMillivolts(3750));
  TEST_ASSERT_EQUAL_INT(100, batteryPercentFromMillivolts(4200));
  TEST_ASSERT_EQUAL_INT(100, batteryPercentFromMillivolts(4400));
}

void test_input_debounce_press_and_release(void) {
  InputEngine engine({.debounceMs = 10, .releaseMs = 10, .repeatDelayMs = 500,
                      .repeatIntervalMs = 100});
  InputEngine::Event events[8];
  const uint8_t w[] = {'w'};

  TEST_ASSERT_EQUAL_UINT(0, engine.update(0, w, 1, events, 8));
  TEST_ASSERT_EQUAL_UINT(0, engine.update(5, w, 1, events, 8));

  TEST_ASSERT_EQUAL_UINT(1, engine.update(10, w, 1, events, 8));
  TEST_ASSERT_EQUAL_UINT8('w', events[0].key);
  TEST_ASSERT_TRUE(events[0].pressed);
  TEST_ASSERT_FALSE(events[0].repeat);

  // Brief contact loss shorter than the release window does not release.
  TEST_ASSERT_EQUAL_UINT(0, engine.update(20, nullptr, 0, events, 8));
  TEST_ASSERT_EQUAL_UINT(0, engine.update(25, w, 1, events, 8));

  // Sustained absence releases after releaseMs.
  TEST_ASSERT_EQUAL_UINT(0, engine.update(30, nullptr, 0, events, 8));
  TEST_ASSERT_EQUAL_UINT(1, engine.update(40, nullptr, 0, events, 8));
  TEST_ASSERT_EQUAL_UINT8('w', events[0].key);
  TEST_ASSERT_FALSE(events[0].pressed);

  TEST_ASSERT_EQUAL_UINT(0, engine.update(50, nullptr, 0, events, 8));
}

void test_input_bounce_is_ignored(void) {
  InputEngine engine({.debounceMs = 20, .releaseMs = 20, .repeatDelayMs = 500,
                      .repeatIntervalMs = 100});
  InputEngine::Event events[8];
  const uint8_t g[] = {'g'};

  // Glitch shorter than the debounce window.
  TEST_ASSERT_EQUAL_UINT(0, engine.update(0, g, 1, events, 8));
  TEST_ASSERT_EQUAL_UINT(0, engine.update(10, nullptr, 0, events, 8));
  TEST_ASSERT_EQUAL_UINT(0, engine.update(20, g, 1, events, 8));
  TEST_ASSERT_EQUAL_UINT(0, engine.update(30, nullptr, 0, events, 8));
  TEST_ASSERT_EQUAL_UINT(0, engine.update(40, nullptr, 0, events, 8));
}

void test_input_repeat_only_for_repeatable_keys(void) {
  InputEngine engine({.debounceMs = 0, .releaseMs = 0, .repeatDelayMs = 500,
                      .repeatIntervalMs = 100});
  InputEngine::Event events[8];
  const uint8_t w[] = {'w'};

  TEST_ASSERT_EQUAL_UINT(1, engine.update(0, w, 1, events, 8));
  TEST_ASSERT_TRUE(events[0].pressed);
  TEST_ASSERT_FALSE(events[0].repeat);

  TEST_ASSERT_EQUAL_UINT(0, engine.update(499, w, 1, events, 8));
  TEST_ASSERT_EQUAL_UINT(1, engine.update(500, w, 1, events, 8));
  TEST_ASSERT_TRUE(events[0].pressed);
  TEST_ASSERT_TRUE(events[0].repeat);
  TEST_ASSERT_EQUAL_UINT(0, engine.update(550, w, 1, events, 8));
  TEST_ASSERT_EQUAL_UINT(1, engine.update(600, w, 1, events, 8));
  TEST_ASSERT_TRUE(events[0].repeat);

  engine.reset();
  const uint8_t enter[] = {mattflix::kKeyEnter};
  TEST_ASSERT_EQUAL_UINT(1, engine.update(0, enter, 1, events, 8));
  TEST_ASSERT_EQUAL_UINT(0, engine.update(2000, enter, 1, events, 8));
}

void test_input_multiple_keys_and_reset(void) {
  InputEngine engine({.debounceMs = 0, .releaseMs = 0, .repeatDelayMs = 500,
                      .repeatIntervalMs = 100});
  InputEngine::Event events[8];
  const uint8_t keys[] = {'a', 'd'};

  TEST_ASSERT_EQUAL_UINT(2, engine.update(0, keys, 2, events, 8));
  engine.reset();
  TEST_ASSERT_EQUAL_UINT(0, engine.update(10, nullptr, 0, events, 8));
  TEST_ASSERT_EQUAL_UINT(2, engine.update(20, keys, 2, events, 8));
}

}  // namespace

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_identity);
  RUN_TEST(test_digits_direct_entry);
  RUN_TEST(test_channel_and_navigation_keys);
  RUN_TEST(test_control_keys);
  RUN_TEST(test_unmapped_keys);
  RUN_TEST(test_non_digit_helpers);
  RUN_TEST(test_action_names);
  RUN_TEST(test_ascii_to_hid_keyboard_usage);
  RUN_TEST(test_action_to_hid_output);
  RUN_TEST(test_repeatable_actions);
  RUN_TEST(test_battery_fallback_percent);
  RUN_TEST(test_input_debounce_press_and_release);
  RUN_TEST(test_input_bounce_is_ignored);
  RUN_TEST(test_input_repeat_only_for_repeatable_keys);
  RUN_TEST(test_input_multiple_keys_and_reset);
  return UNITY_END();
}

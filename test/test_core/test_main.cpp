// Host unit tests for platform-independent MattFlix Remote logic.
// Run with: pio test -e native

#include <unity.h>

#include "mattflix_core/keymap.h"
#include "mattflix_core/remote_action.h"
#include "mattflix_core/version.h"

using mattflix::RemoteAction;

void setUp(void) {}
void tearDown(void) {}

namespace {

void expectKey(uint8_t key, RemoteAction expected) {
  TEST_ASSERT_EQUAL(static_cast<int>(expected),
                    static_cast<int>(mattflix::defaultRemoteActionForKey(key)));
}

void test_identity(void) {
  TEST_ASSERT_EQUAL_STRING("MattFlix Remote", mattflix::kFirmwareName);
  TEST_ASSERT_EQUAL_STRING("Your television. Your world.", mattflix::kTagline);
}

void test_digits_direct_entry(void) {
  for (uint8_t d = 0; d < 10; ++d) {
    const RemoteAction action =
        mattflix::defaultRemoteActionForKey(static_cast<uint8_t>('0' + d));
    TEST_ASSERT_TRUE(mattflix::isChannelDigit(action));
    TEST_ASSERT_EQUAL_INT(d, mattflix::channelDigit(action));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(RemoteAction::Digit0) + d,
                          static_cast<int>(action));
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
  return UNITY_END();
}

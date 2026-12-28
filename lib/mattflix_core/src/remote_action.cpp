#include "mattflix_core/remote_action.h"

namespace mattflix {

const char* toString(RemoteAction action) {
  switch (action) {
    case RemoteAction::None: return "none";
    case RemoteAction::Digit0: return "digit_0";
    case RemoteAction::Digit1: return "digit_1";
    case RemoteAction::Digit2: return "digit_2";
    case RemoteAction::Digit3: return "digit_3";
    case RemoteAction::Digit4: return "digit_4";
    case RemoteAction::Digit5: return "digit_5";
    case RemoteAction::Digit6: return "digit_6";
    case RemoteAction::Digit7: return "digit_7";
    case RemoteAction::Digit8: return "digit_8";
    case RemoteAction::Digit9: return "digit_9";
    case RemoteAction::ChannelUp: return "channel_up";
    case RemoteAction::ChannelDown: return "channel_down";
    case RemoteAction::NavUp: return "nav_up";
    case RemoteAction::NavDown: return "nav_down";
    case RemoteAction::NavLeft: return "nav_left";
    case RemoteAction::NavRight: return "nav_right";
    case RemoteAction::Select: return "select";
    case RemoteAction::Back: return "back";
    case RemoteAction::Exit: return "exit";
    case RemoteAction::PlayPause: return "play_pause";
    case RemoteAction::Rewind: return "rewind";
    case RemoteAction::FastForward: return "fast_forward";
    case RemoteAction::Guide: return "guide";
    case RemoteAction::Home: return "home";
    case RemoteAction::LastChannel: return "last_channel";
    case RemoteAction::StartOver: return "start_over";
    case RemoteAction::GoLive: return "go_live";
    case RemoteAction::Cast: return "cast";
    case RemoteAction::Favorites: return "favorites";
    case RemoteAction::Search: return "search";
    case RemoteAction::VolumeUp: return "volume_up";
    case RemoteAction::VolumeDown: return "volume_down";
    case RemoteAction::Mute: return "mute";
    case RemoteAction::PlaybackDestination: return "playback_destination";
    case RemoteAction::Count: break;
  }
  return "unknown";
}

const char* displayName(RemoteAction action) {
  switch (action) {
    case RemoteAction::None: return "Ready";
    case RemoteAction::Digit0: return "Channel 0";
    case RemoteAction::Digit1: return "Channel 1";
    case RemoteAction::Digit2: return "Channel 2";
    case RemoteAction::Digit3: return "Channel 3";
    case RemoteAction::Digit4: return "Channel 4";
    case RemoteAction::Digit5: return "Channel 5";
    case RemoteAction::Digit6: return "Channel 6";
    case RemoteAction::Digit7: return "Channel 7";
    case RemoteAction::Digit8: return "Channel 8";
    case RemoteAction::Digit9: return "Channel 9";
    case RemoteAction::ChannelUp: return "Channel Up";
    case RemoteAction::ChannelDown: return "Channel Down";
    case RemoteAction::NavUp: return "Up";
    case RemoteAction::NavDown: return "Down";
    case RemoteAction::NavLeft: return "Left";
    case RemoteAction::NavRight: return "Right";
    case RemoteAction::Select: return "Select";
    case RemoteAction::Back: return "Back";
    case RemoteAction::Exit: return "Exit";
    case RemoteAction::PlayPause: return "Play / Pause";
    case RemoteAction::Rewind: return "Rewind";
    case RemoteAction::FastForward: return "Fast Forward";
    case RemoteAction::Guide: return "Guide";
    case RemoteAction::Home: return "Home";
    case RemoteAction::LastChannel: return "Last Channel";
    case RemoteAction::StartOver: return "Start Over";
    case RemoteAction::GoLive: return "Go Live";
    case RemoteAction::Cast: return "Cast";
    case RemoteAction::Favorites: return "Favorites";
    case RemoteAction::Search: return "Search";
    case RemoteAction::VolumeUp: return "Volume Up";
    case RemoteAction::VolumeDown: return "Volume Down";
    case RemoteAction::Mute: return "Mute";
    case RemoteAction::PlaybackDestination: return "Playback Dest";
    case RemoteAction::Count: break;
  }
  return "Unknown";
}

}  // namespace mattflix

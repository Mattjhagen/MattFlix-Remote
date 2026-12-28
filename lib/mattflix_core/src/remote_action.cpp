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

}  // namespace mattflix

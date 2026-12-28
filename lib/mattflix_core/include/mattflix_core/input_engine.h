#pragma once

#include <cstddef>
#include <cstdint>

namespace mattflix {

// Turns a sampled list of pressed ASCII keys into debounced press, repeat and
// release events. Platform independent so it can be host-tested.
class InputEngine {
 public:
  static constexpr size_t kMaxKeys = 8;

  struct Config {
    uint32_t debounceMs = 12;       // key must be present this long to count
    uint32_t releaseMs = 12;        // key must be absent this long to count
    uint32_t repeatDelayMs = 450;   // hold time before the first repeat
    uint32_t repeatIntervalMs = 120;  // time between repeats
  };

  struct Event {
    uint8_t key = 0;       // ASCII key code
    bool pressed = false;  // true for Press and Repeat, false for Release
    bool repeat = false;   // true for a repeat while held
  };

  InputEngine() = default;
  explicit InputEngine(const Config& config) : config_(config) {}

  void setConfig(const Config& config) { config_ = config; }
  const Config& config() const { return config_; }

  // Drop all tracked keys without producing events. Call releaseAll on the
  // HID side separately when a link or mode change requires it.
  void reset();

  // Feed the keys that are pressed now. Writes at most outMax events and
  // returns the number written.
  size_t update(uint32_t nowMs, const uint8_t* keys, size_t count, Event* out, size_t outMax);

 private:
  struct Slot {
    uint8_t key = 0;
    bool used = false;
    bool present = false;
    bool down = false;
    bool rawSeen = false;
    bool repeated = false;
    bool absent = false;
    uint32_t firstSeenMs = 0;
    uint32_t absentSinceMs = 0;
    uint32_t lastRepeatMs = 0;
  };

  Config config_{};
  Slot slots_[kMaxKeys]{};
};

}  // namespace mattflix

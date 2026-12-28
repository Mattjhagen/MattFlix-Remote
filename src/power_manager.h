#pragma once

#include <cstdint>

class PowerManager {
 public:
  enum class ScreenState : uint8_t { On = 0, Dim = 1, Off = 2 };

  // Initialize timers and battery state. Call after M5Cardputer.begin().
  void begin(uint32_t nowMs);

  // Mark user activity: wake the display and restart the idle timers.
  void noteActivity(uint32_t nowMs);

  // Update idle timers and battery. keyPress is true on a new key press.
  // Returns true when the display wakes from Dim or Off.
  bool update(uint32_t nowMs, bool keyPress);

  // Read the battery now (or when the poll interval elapsed when force is false).
  void pollBattery(uint32_t nowMs, bool force);

  ScreenState screenState() const { return screenState_; }
  uint8_t brightness() const { return brightness_; }
  bool batteryValid() const { return batteryValid_; }
  uint8_t batteryPercent() const { return batteryPercent_; }
  bool charging() const { return charging_; }

  static constexpr uint32_t kDimAfterMs = 30000;
  static constexpr uint32_t kOffAfterMs = 90000;

 private:
  void applyScreen(ScreenState state);

  ScreenState screenState_ = ScreenState::On;
  uint8_t brightness_ = 0;
  uint32_t lastActivityMs_ = 0;
  uint32_t lastBatteryPollMs_ = 0;
  bool batteryPolled_ = false;
  bool batteryValid_ = false;
  uint8_t batteryPercent_ = 0;
  bool charging_ = false;
};

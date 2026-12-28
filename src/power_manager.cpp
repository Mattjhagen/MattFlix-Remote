#include "power_manager.h"

#include <M5Cardputer.h>

#include "mattflix_core/battery.h"
#include "mattflix_core/version.h"

namespace {

constexpr uint8_t kBrightnessOn = 180;
constexpr uint8_t kBrightnessDim = 35;
constexpr uint8_t kBrightnessOff = 0;

}  // namespace

void PowerManager::begin(uint32_t nowMs) {
  lastActivityMs_ = nowMs;
  screenState_ = ScreenState::On;
  applyScreen(ScreenState::On);
  pollBattery(nowMs, true);
}

void PowerManager::applyScreen(ScreenState state) {
  screenState_ = state;
  switch (state) {
    case ScreenState::On:
      brightness_ = kBrightnessOn;
      break;
    case ScreenState::Dim:
      brightness_ = kBrightnessDim;
      break;
    case ScreenState::Off:
      brightness_ = kBrightnessOff;
      break;
  }
  M5Cardputer.Display.setBrightness(brightness_);
}

void PowerManager::noteActivity(uint32_t nowMs) {
  lastActivityMs_ = nowMs;
  if (screenState_ != ScreenState::On) {
    applyScreen(ScreenState::On);
  }
}

bool PowerManager::update(uint32_t nowMs, bool keyPress) {
  bool woke = false;
  if (keyPress) {
    woke = screenState_ != ScreenState::On;
    noteActivity(nowMs);
  } else if (screenState_ == ScreenState::On) {
    const uint32_t idleMs = static_cast<uint32_t>(nowMs - lastActivityMs_);
    if (idleMs >= kOffAfterMs) {
      applyScreen(ScreenState::Off);
    } else if (idleMs >= kDimAfterMs) {
      applyScreen(ScreenState::Dim);
    }
  }

  pollBattery(nowMs, false);
  return woke;
}

void PowerManager::pollBattery(uint32_t nowMs, bool force) {
  if (!force && batteryPolled_ &&
      static_cast<uint32_t>(nowMs - lastBatteryPollMs_) < mattflix::kBatteryPollMs) {
    return;
  }

  lastBatteryPollMs_ = nowMs;
  batteryPolled_ = true;

  bool valid = false;
  uint8_t percent = 0;

  const int32_t level = M5.Power.getBatteryLevel();
  if (level >= 0 && level <= 100) {
    valid = true;
    percent = static_cast<uint8_t>(level);
  } else {
    const int16_t millivolts = M5.Power.getBatteryVoltage();
    if (millivolts > 2500 && millivolts < 4500) {
      valid = true;
      percent = static_cast<uint8_t>(mattflix::batteryPercentFromMillivolts(millivolts));
    }
  }

  batteryValid_ = valid;
  batteryPercent_ = percent;
  charging_ = valid ? M5.Power.isCharging() : false;
}

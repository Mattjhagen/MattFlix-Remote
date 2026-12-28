// MattFlix Remote — firmware for the M5Stack Cardputer ADV.
// Milestones 1-2: hardware init, Bluetooth LE HID remote, physical keyboard
// mapping, Midnight display, pairing/reconnect, battery and power management.
// The companion network protocol (PROTOCOL.md) starts in Milestone 3.

#include <Arduino.h>
#include <M5Cardputer.h>

#include <cstdio>

#include "ble_hid.h"
#include "link_state.h"
#include "midnight_ui.h"
#include "power_manager.h"
#include "mattflix_core/hid.h"
#include "mattflix_core/input_engine.h"
#include "mattflix_core/keymap.h"
#include "mattflix_core/remote_action.h"
#include "mattflix_core/version.h"

namespace {

BleHid ble;
MidnightUi ui;
PowerManager power;
mattflix::InputEngine input;

bool keyboardMode = false;
mattflix::RemoteAction lastAction = mattflix::RemoteAction::None;
bool awaitingRelease = false;

bool lastBatterySentValid = false;
uint8_t lastBatterySentPercent = 0;
bool lastBatterySentCharging = false;

LinkState lastLoggedLink = LinkState::Off;

uint8_t toLowerAscii(uint8_t c) {
  return (c >= 'A' && c <= 'Z') ? static_cast<uint8_t>(c - 'A' + 'a') : c;
}

// Build the current pressed ASCII key list from the Cardputer keyboard.
size_t collectPressedKeys(const Keyboard_Class::KeysState& keys, uint8_t* out, size_t maxKeys) {
  size_t count = 0;
  for (char c : keys.word) {
    if (count < maxKeys) {
      out[count++] = static_cast<uint8_t>(c);
    }
  }
  if (keys.enter && count < maxKeys) {
    out[count++] = mattflix::kKeyEnter;
  }
  if (keys.del && count < maxKeys) {
    out[count++] = mattflix::kKeyBackspace;
  }
  return count;
}

void logLinkState(uint32_t nowMs) {
  const LinkState link = ble.linkState();
  if (link != lastLoggedLink) {
    Serial.printf("[ble] state=%u bonds=%d t=%lu ms\n", static_cast<unsigned>(link), ble.bondCount(),
                  static_cast<unsigned long>(nowMs));
    lastLoggedLink = link;
  }
}

void syncBatteryToBle() {
  if (!power.batteryValid()) {
    return;
  }
  if (lastBatterySentValid && lastBatterySentPercent == power.batteryPercent() &&
      lastBatterySentCharging == power.charging()) {
    return;
  }
  lastBatterySentValid = true;
  lastBatterySentPercent = power.batteryPercent();
  lastBatterySentCharging = power.charging();
  ble.setBattery(power.batteryPercent(), true);
}

UiModel buildModel(uint32_t nowMs) {
  UiModel model;
  model.link = ble.linkState();
  model.bonds = ble.bondCount();
  model.keyboardMode = keyboardMode;
  model.batteryValid = power.batteryValid();
  model.batteryPercent = power.batteryPercent();
  model.charging = power.charging();
  model.pairingRemainingS = (ble.pairingRemainingMs(nowMs) + 999) / 1000;
  model.actionText = mattflix::displayName(lastAction);
  return model;
}

// Device controls available while Fn is held.
bool handleFnControl(uint8_t key, uint32_t nowMs) {
  switch (toLowerAscii(key)) {
    case 'b':
      ble.enterPairing(nowMs);
      lastAction = mattflix::RemoteAction::None;
      Serial.println("[ble] pairing mode started");
      return true;
    case 'm':
      ble.releaseAll();
      keyboardMode = !keyboardMode;
      lastAction = mattflix::RemoteAction::None;
      Serial.printf("[mode] %s\n", keyboardMode ? "keyboard" : "remote");
      return true;
    case 'f':
      ble.forgetHost();
      lastAction = mattflix::RemoteAction::None;
      Serial.println("[ble] forget host requested");
      return true;
    default:
      return false;
  }
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  // The remote does not use the IMU, microphone, or speaker yet. Skipping them
  // makes initialization faster and avoids powering idle peripherals.
  cfg.internal_imu = false;
  cfg.internal_mic = false;
  cfg.internal_spk = false;
  cfg.clear_display = true;

  M5Cardputer.begin(cfg, true);
  Serial.begin(115200);
  delay(50);

  const bool advBoard = M5.getBoard() == m5::board_t::board_M5CardputerADV;
  Serial.printf("[init] %s %s board=%s (%s)\n", mattflix::kFirmwareName,
                mattflix::kFirmwareVersion, advBoard ? "Cardputer ADV" : "other",
                advBoard ? "ok" : "check hardware");

  ui.begin();
  const uint32_t now = millis();
  power.begin(now);
  const bool bleOk = ble.begin(now);
  Serial.printf("[init] ble=%s display=%dx%d keyboard=ready\n", bleOk ? "ready" : "failed",
                static_cast<int>(M5Cardputer.Display.width()),
                static_cast<int>(M5Cardputer.Display.height()));

  syncBatteryToBle();
  ui.draw(buildModel(millis()));
  lastLoggedLink = ble.linkState();
}

void loop() {
  M5Cardputer.update();
  const uint32_t now = millis();

  const Keyboard_Class::KeysState& keys = M5Cardputer.Keyboard.keysState();
  uint8_t pressed[mattflix::InputEngine::kMaxKeys];
  const size_t pressedCount =
      collectPressedKeys(keys, pressed, mattflix::InputEngine::kMaxKeys);
  const bool fnDown = keys.fn;

  mattflix::InputEngine::Event events[8];
  size_t eventCount = 0;
  bool anyNewPress = false;

  if (!awaitingRelease) {
    eventCount = input.update(now, pressed, pressedCount, events, 8);
    for (size_t i = 0; i < eventCount; ++i) {
      if (events[i].pressed) {
        anyNewPress = true;  // includes repeats: a held key is still activity
      }
    }
  }

  const bool woke = power.update(now, anyNewPress);
  if (woke) {
    // The key press that woke the display is consumed. Wait for all keys to be
    // released before processing input again so the wake key does not fire.
    awaitingRelease = pressedCount > 0;
    input.reset();
    ble.releaseAll();
    ui.invalidate();
    ble.update(now);
    if (power.screenState() != PowerManager::ScreenState::Off) {
      ui.draw(buildModel(now));
    }
    delay(5);
    return;
  }

  if (awaitingRelease) {
    if (pressedCount == 0) {
      awaitingRelease = false;
      input.reset();
    }
  } else {
    for (size_t i = 0; i < eventCount; ++i) {
      const mattflix::InputEngine::Event& event = events[i];

      if (fnDown) {
        if (event.pressed && !event.repeat) {
          handleFnControl(event.key, now);
        }
        continue;
      }

      if (keyboardMode) {
        if (event.pressed) {
          if (event.repeat) {
            continue;  // the host repeats held keys itself
          }
          const uint8_t usage = mattflix::hidKeycodeForAscii(event.key);
          if (usage != 0) {
            ble.keyboardKeyDown(usage, mattflix::hidModifierForAscii(event.key));
          }
        } else {
          const uint8_t usage = mattflix::hidKeycodeForAscii(event.key);
          if (usage != 0) {
            ble.keyboardKeyUp(usage);
          }
        }
        continue;
      }

      // Remote-control mode: each press is one key tap. Repeatable actions
      // emit taps while the key is held.
      if (event.pressed) {
        const mattflix::RemoteAction action = mattflix::defaultRemoteActionForKey(event.key);
        if (action == mattflix::RemoteAction::None) {
          continue;
        }
        if (event.repeat && !mattflix::isRepeatableAction(action)) {
          continue;
        }
        lastAction = action;
        ble.tapAction(action, now);
      }
    }
  }

  // Keep the display awake while the pairing countdown is visible.
  if (ble.pairingActive()) {
    power.noteActivity(now);
  }

  ble.update(now);
  syncBatteryToBle();
  logLinkState(now);

  if (power.screenState() != PowerManager::ScreenState::Off) {
    ui.draw(buildModel(now));
  }

  delay(5);
}

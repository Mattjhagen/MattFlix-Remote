// MattFlix Remote — Milestone 0 boot screen.
// This is a minimal skeleton that proves the build for the Cardputer ADV.
// Bluetooth HID and the Midnight UI arrive in Milestones 1 and 2.

#include <Arduino.h>
#include <M5Cardputer.h>

#include <cstdio>

#include "mattflix_core/version.h"

namespace {

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// MattFlix Midnight palette.
constexpr uint16_t kMidnightBlack = 0x0000;
constexpr uint16_t kAmber = rgb565(0xFF, 0xBD, 0x59);
constexpr uint16_t kTextWhite = rgb565(0xFF, 0xFF, 0xFF);
constexpr uint16_t kTextGray = rgb565(0x9A, 0x9A, 0x9A);

void drawBootScreen() {
  auto& display = M5Cardputer.Display;
  display.setRotation(1);
  display.fillScreen(kMidnightBlack);

  display.setTextDatum(textdatum_t::top_left);
  display.setFont(&fonts::Font4);
  display.setTextColor(kAmber, kMidnightBlack);
  display.drawString(mattflix::kFirmwareName, 10, 22);

  display.setFont(&fonts::Font2);
  display.setTextColor(kTextGray, kMidnightBlack);
  display.drawString(mattflix::kTagline, 10, 52);

  display.setTextColor(kTextWhite, kMidnightBlack);
  char line[32];
  std::snprintf(line, sizeof(line), "v%s", mattflix::kFirmwareVersion);
  display.drawString(line, 10, 84);

  display.setTextColor(kTextGray, kMidnightBlack);
  display.drawString("Milestone 0 - build ready", 10, 104);
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  M5Cardputer.begin(cfg, true);
  drawBootScreen();
}

void loop() {
  // The ADV keyboard raises an interrupt on GPIO 11; update() must run
  // often and the loop must stay non-blocking.
  M5Cardputer.update();
  delay(10);
}

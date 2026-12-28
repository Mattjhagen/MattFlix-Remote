#include "midnight_ui.h"

#include <M5Cardputer.h>

#include <cstdio>
#include <cstring>

#include "mattflix_core/version.h"

namespace {

constexpr int kScreenWidth = 240;
constexpr int kScreenHeight = 135;

constexpr uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// MattFlix Midnight palette.
constexpr uint16_t kMidnightBlack = 0x0000;
constexpr uint16_t kAmber = rgb565(0xFF, 0xBD, 0x59);
constexpr uint16_t kAmberDim = rgb565(0x7A, 0x58, 0x28);
constexpr uint16_t kTextWhite = rgb565(0xFF, 0xFF, 0xFF);
constexpr uint16_t kTextGray = rgb565(0x9A, 0x9A, 0x9A);
constexpr uint16_t kGreen = rgb565(0x43, 0xD1, 0x7C);
constexpr uint16_t kRed = rgb565(0xFF, 0x5C, 0x5C);

void drawRight(M5GFX& display, const char* text, int rightX, int y) {
  display.setTextDatum(textdatum_t::top_right);
  display.drawString(text, rightX, y);
  display.setTextDatum(textdatum_t::top_left);
}

}  // namespace

void MidnightUi::begin() {
  auto& display = M5Cardputer.Display;
  display.setRotation(1);
  display.setColorDepth(16);
  display.fillScreen(kMidnightBlack);
  display.setTextWrap(false);
  valid_ = false;
}

bool MidnightUi::sameAsLast(const UiModel& model) const {
  if (!valid_) {
    return false;
  }
  const char* text = model.actionText != nullptr ? model.actionText : "Ready";
  return last_.link == model.link && last_.bonds == model.bonds &&
         last_.keyboardMode == model.keyboardMode &&
         last_.batteryValid == model.batteryValid &&
         last_.batteryPercent == model.batteryPercent &&
         last_.charging == model.charging &&
         last_.pairingRemainingS == model.pairingRemainingS &&
         std::strcmp(lastActionText_, text) == 0;
}

bool MidnightUi::draw(const UiModel& model) {
  if (sameAsLast(model)) {
    return false;
  }
  const char* text = model.actionText != nullptr ? model.actionText : "Ready";
  std::strncpy(lastActionText_, text, sizeof(lastActionText_) - 1);
  lastActionText_[sizeof(lastActionText_) - 1] = '\0';
  last_ = model;
  valid_ = true;
  render(model);
  return true;
}

void MidnightUi::render(const UiModel& model) {
  auto& display = M5Cardputer.Display;
  display.fillScreen(kMidnightBlack);
  drawHeader(model);
  drawStatus(model);
  drawCenter(model);
  drawFooter();
  display.display();
}

void MidnightUi::drawHeader(const UiModel& model) {
  auto& display = M5Cardputer.Display;

  display.setFont(&fonts::Font2);
  display.setTextDatum(textdatum_t::top_left);
  display.setTextColor(kAmber, kMidnightBlack);
  display.drawString(mattflix::kFirmwareName, 8, 4);

  display.setTextColor(kTextWhite, kMidnightBlack);
  drawRight(display, model.keyboardMode ? "KEYBOARD" : "REMOTE", kScreenWidth - 8, 4);

  display.fillRect(0, 24, kScreenWidth, 1, kAmberDim);
}

void MidnightUi::drawStatus(const UiModel& model) {
  auto& display = M5Cardputer.Display;
  display.setFont(&fonts::Font2);
  display.setTextDatum(textdatum_t::top_left);

  const char* linkText = "BT: Off";
  uint16_t linkColor = kTextGray;
  switch (model.link) {
    case LinkState::Off:
      linkText = "BT: Off";
      linkColor = kTextGray;
      break;
    case LinkState::Pairing:
      linkText = "BT: Pairing";
      linkColor = kAmber;
      break;
    case LinkState::WaitingForHost:
      linkText = "BT: Searching";
      linkColor = kAmber;
      break;
    case LinkState::Securing:
      linkText = "BT: Securing";
      linkColor = kAmber;
      break;
    case LinkState::Connected:
      linkText = "BT: Connected";
      linkColor = kGreen;
      break;
  }
  display.setTextColor(linkColor, kMidnightBlack);
  display.drawString(linkText, 8, 31);

  char battery[16];
  uint16_t batteryColor = kTextGray;
  if (!model.batteryValid) {
    std::snprintf(battery, sizeof(battery), "BAT --");
  } else if (model.charging) {
    std::snprintf(battery, sizeof(battery), "CHG %u%%", model.batteryPercent);
    batteryColor = kGreen;
  } else {
    std::snprintf(battery, sizeof(battery), "BAT %u%%", model.batteryPercent);
    if (model.batteryPercent <= 10) {
      batteryColor = kRed;
    } else if (model.batteryPercent <= 25) {
      batteryColor = kAmber;
    } else {
      batteryColor = kGreen;
    }
  }
  display.setTextColor(batteryColor, kMidnightBlack);
  drawRight(display, battery, kScreenWidth - 8, 31);
}

void MidnightUi::drawCenter(const UiModel& model) {
  auto& display = M5Cardputer.Display;

  // Pairing has priority over everything else.
  if (model.link == LinkState::Pairing) {
    display.setFont(&fonts::Font4);
    display.setTextColor(kAmber, kMidnightBlack);
    display.drawString("PAIRING MODE", 8, 52);

    display.setFont(&fonts::Font2);
    display.setTextColor(kTextWhite, kMidnightBlack);
    display.drawString("Select \"MattFlix Remote\"", 8, 84);

    char line[40];
    std::snprintf(line, sizeof(line), "%lu s remaining - Fn+F forgets host",
                  static_cast<unsigned long>(model.pairingRemainingS));
    display.setFont(&fonts::Font0);
    display.setTextColor(kTextGray, kMidnightBlack);
    display.drawString(line, 8, 104);
    return;
  }

  if (model.link == LinkState::Off) {
    display.setFont(&fonts::Font4);
    display.setTextColor(kTextWhite, kMidnightBlack);
    display.drawString("Not paired", 8, 56);

    display.setFont(&fonts::Font2);
    display.setTextColor(kTextGray, kMidnightBlack);
    display.drawString("Hold Fn+B to start pairing.", 8, 92);
    return;
  }

  if (model.link == LinkState::WaitingForHost) {
    display.setFont(&fonts::Font4);
    display.setTextColor(kAmber, kMidnightBlack);
    display.drawString("Reconnect host", 8, 56);

    display.setFont(&fonts::Font2);
    display.setTextColor(kTextGray, kMidnightBlack);
    display.drawString("Open Bluetooth on the host.", 8, 92);
    return;
  }

  if (model.link == LinkState::Securing) {
    display.setFont(&fonts::Font4);
    display.setTextColor(kAmber, kMidnightBlack);
    display.drawString("Securing link", 8, 56);

    display.setFont(&fonts::Font2);
    display.setTextColor(kTextGray, kMidnightBlack);
    display.drawString("Finishing secure pairing.", 8, 92);
    return;
  }

  // Connected.
  if (model.keyboardMode) {
    display.setFont(&fonts::Font4);
    display.setTextColor(kAmber, kMidnightBlack);
    display.drawString("Keyboard Mode", 8, 56);

    display.setFont(&fonts::Font2);
    display.setTextColor(kTextGray, kMidnightBlack);
    display.drawString("Keys go to the host.", 8, 92);
    return;
  }

  display.setFont(&fonts::Font4);
  display.setTextColor(kAmber, kMidnightBlack);
  display.drawString(model.actionText != nullptr ? model.actionText : "Ready", 8, 56);

  display.setFont(&fonts::Font2);
  display.setTextColor(kTextGray, kMidnightBlack);
  display.drawString(mattflix::kTagline, 8, 92);
}

void MidnightUi::drawFooter() {
  auto& display = M5Cardputer.Display;
  display.setFont(&fonts::Font0);
  display.setTextColor(kTextGray, kMidnightBlack);
  display.setTextDatum(textdatum_t::top_left);
  display.drawString("Fn+B Pair  Fn+M Mode  Fn+F Forget", 8, 122);
}

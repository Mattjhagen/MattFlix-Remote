#pragma once

#include <cstdint>

#include "link_state.h"

struct UiModel {
  LinkState link = LinkState::Off;
  int bonds = 0;
  bool keyboardMode = false;
  bool batteryValid = false;
  uint8_t batteryPercent = 0;
  bool charging = false;
  uint32_t pairingRemainingS = 0;
  const char* actionText = "Ready";
};

// Midnight display interface. Black background, amber #FFBD59, white and gray
// text, green connected, red error.
class MidnightUi {
 public:
  void begin();

  // Redraw only when the model changed. Returns true when the screen was drawn.
  bool draw(const UiModel& model);

  // Force the next draw() to redraw (for example after the display wakes).
  void invalidate() { valid_ = false; }

 private:
  bool sameAsLast(const UiModel& model) const;
  void render(const UiModel& model);
  void drawHeader(const UiModel& model);
  void drawStatus(const UiModel& model);
  void drawCenter(const UiModel& model);
  void drawFooter();

  bool valid_ = false;
  UiModel last_{};
  char lastActionText_[24] = {0};
};

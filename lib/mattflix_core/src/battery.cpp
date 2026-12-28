#include "mattflix_core/battery.h"

namespace mattflix {

int8_t batteryPercentFromMillivolts(int16_t millivolts) {
  constexpr int16_t kEmptyMv = 3300;
  constexpr int16_t kFullMv = 4200;
  if (millivolts <= kEmptyMv) {
    return 0;
  }
  if (millivolts >= kFullMv) {
    return 100;
  }
  const int32_t percent =
      (static_cast<int32_t>(millivolts - kEmptyMv) * 100) / (kFullMv - kEmptyMv);
  return static_cast<int8_t>(percent);
}

}  // namespace mattflix

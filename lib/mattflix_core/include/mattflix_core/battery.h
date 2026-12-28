#pragma once

#include <cstdint>

namespace mattflix {

// Fallback battery percentage estimate from the battery voltage in millivolts.
// Uses a simple linear range between 3300 mV (0%) and 4200 mV (100%).
// Only use it when the device API cannot report a percentage.
int8_t batteryPercentFromMillivolts(int16_t millivolts);

}  // namespace mattflix

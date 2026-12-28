#pragma once

#include <cstdint>

// Bluetooth link state shown by the display. Kept in its own header so the UI
// does not need NimBLE headers.
enum class LinkState : uint8_t {
  Off = 0,            // Bluetooth idle, no bonds and not pairing
  Pairing = 1,        // Explicit pairing window, open to any host
  WaitingForHost = 2, // Advertising for a bonded host only
  Securing = 3,       // Connected, waiting for encryption and bonding
  Connected = 4,      // Encrypted connection, HID reports can be sent
};

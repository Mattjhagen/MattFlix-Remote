#pragma once
#include <globals.h>
#include "modules/badusb_ble/ducky_typer.h"

// Lightweight MattFlix Remote mode for the pinned Bruce Cardputer ADV build.
// It reuses Bruce's BleKeyboard (NimBLE HID) and keyboard/TFT code.
void mattflixRemoteMode(HIDInterface *&hid);

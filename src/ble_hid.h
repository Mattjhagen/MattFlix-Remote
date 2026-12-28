#pragma once

#include <cstdint>

#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

#include "mattflix_core/hid.h"
#include "mattflix_core/remote_action.h"
#include "link_state.h"

class BleHidCallbacks;

// Bluetooth LE HID device for the Cardputer ADV (NimBLE-Arduino).
// Keyboard report ID 1, consumer control report ID 2.
class BleHid {
 public:
  // Start NimBLE and the HID GATT services. With no stored bond, pairing mode
  // starts automatically for kPairingWindowMs.
  bool begin(uint32_t nowMs);

  // Advance state, timers, advertising and pending key releases. Call often.
  void update(uint32_t nowMs);

  // Open an explicit pairing window (any host may connect). Ends at the first
  // successful bonding or after kPairingWindowMs. Disconnects a current host.
  void enterPairing(uint32_t nowMs);

  // Delete all bonds and whitelist entries, disconnect the host, stop
  // advertising. Deferred until a disconnect completes.
  void forgetHost();

  bool isConnected() const { return connectedRaw_ && securedRaw_; }
  LinkState linkState() const { return state_; }
  int bondCount();
  bool pairingActive() const { return pairingActive_; }
  uint32_t pairingRemainingMs(uint32_t nowMs) const;

  // Remote mode: send one key tap (press now, release after a short delay).
  bool tapAction(mattflix::RemoteAction action, uint32_t nowMs);

  // Keyboard mode: hold and release keys (up to 6 at once).
  bool keyboardKeyDown(uint8_t keycode, uint8_t modifier);
  bool keyboardKeyUp(uint8_t keycode);

  // Send all-up reports and clear pending/held keys. Safe to call when
  // disconnected.
  void releaseAll();

  // Update the HID battery level. Notify the host when connected and requested.
  void setBattery(uint8_t percent, bool notify);

 private:
  friend class BleHidCallbacks;

  void handleConnect(const NimBLEConnInfo& info);
  void handleAuthComplete(const NimBLEConnInfo& info);
  void handleDisconnect(const NimBLEConnInfo& info);

  void sendKeyboardReport(uint8_t modifier, uint8_t keycode);
  void sendKeyboardReportHeld();
  void sendConsumerUsage(uint16_t usage);
  void releasePending();
  void syncWhitelist();
  void syncAdvertising();
  void stopAdvertising();

  static constexpr size_t kMaxHeldKeys = 6;
  static constexpr uint32_t kTapReleaseMs = 18;

  struct HeldKey {
    uint8_t keycode = 0;
    uint8_t modifier = 0;
  };

  NimBLEServer* server_ = nullptr;
  NimBLEHIDDevice* hid_ = nullptr;
  NimBLECharacteristic* keyboardInput_ = nullptr;
  NimBLECharacteristic* consumerInput_ = nullptr;
  NimBLECharacteristic* bootInput_ = nullptr;
  NimBLEAdvertising* advertising_ = nullptr;
  BleHidCallbacks* callbacks_ = nullptr;

  LinkState state_ = LinkState::Off;
  bool initialized_ = false;

  volatile bool connectedRaw_ = false;
  volatile bool securedRaw_ = false;
  bool bondedPeer_ = false;
  bool havePeer_ = false;
  NimBLEAddress peerAddress_{};

  bool wasConnected_ = false;
  bool pairingActive_ = false;
  uint32_t pairingEndsMs_ = 0;
  bool pendingForget_ = false;

  // 0 = none, 1 = pairing (open), 2 = whitelist reconnect
  uint8_t advMode_ = 0;

  bool tapPending_ = false;
  bool tapConsumer_ = false;
  uint32_t tapReleaseAtMs_ = 0;
  uint8_t tapKeycode_ = 0;
  uint8_t tapModifier_ = 0;
  uint16_t tapUsage_ = 0;

  HeldKey held_[kMaxHeldKeys]{};
  size_t heldCount_ = 0;
};

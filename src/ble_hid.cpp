#include "ble_hid.h"

#include <NimBLEHIDDevice.h>

#include "mattflix_core/version.h"

namespace {

// HID report map: keyboard (report ID 1) and consumer control (report ID 2).
uint8_t kReportMap[] = {
    // Keyboard
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x06,        // Usage (Keyboard)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)
    0x05, 0x07,        //   Usage Page (Keyboard/Keypad)
    0x19, 0xE0,        //   Usage Minimum (224)
    0x29, 0xE7,        //   Usage Maximum (231)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x08,        //   Report Count (8)
    0x81, 0x02,        //   Input (Data, Variable, Absolute) - modifier byte
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x08,        //   Report Size (8)
    0x81, 0x01,        //   Input (Constant) - reserved byte
    0x95, 0x06,        //   Report Count (6)
    0x75, 0x08,        //   Report Size (8)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x65,        //   Logical Maximum (101)
    0x05, 0x07,        //   Usage Page (Keyboard/Keypad)
    0x19, 0x00,        //   Usage Minimum (0)
    0x29, 0x65,        //   Usage Maximum (101)
    0x81, 0x00,        //   Input (Data, Array) - 6 key codes
    0x05, 0x08,        //   Usage Page (LEDs)
    0x19, 0x01,        //   Usage Minimum (1)
    0x29, 0x05,        //   Usage Maximum (5)
    0x95, 0x05,        //   Report Count (5)
    0x75, 0x01,        //   Report Size (1)
    0x91, 0x02,        //   Output (Data, Variable, Absolute) - LED state
    0x95, 0x01,        //   Report Count (1)
    0x75, 0x03,        //   Report Size (3)
    0x91, 0x01,        //   Output (Constant) - LED padding
    0xC0,              // End Collection

    // Consumer control
    0x05, 0x0C,        // Usage Page (Consumer)
    0x09, 0x01,        // Usage (Consumer Control)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x02,        //   Report ID (2)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x03,  //   Logical Maximum (1023)
    0x19, 0x00,        //   Usage Minimum (0)
    0x2A, 0xFF, 0x03,  //   Usage Maximum (1023)
    0x75, 0x10,        //   Report Size (16)
    0x95, 0x01,        //   Report Count (1)
    0x81, 0x00,        //   Input (Data, Array)
    0xC0,              // End Collection
};

}  // namespace

class BleHidCallbacks : public NimBLEServerCallbacks {
 public:
  explicit BleHidCallbacks(BleHid* owner) : owner_(owner) {}

  void onConnect(NimBLEServer*, NimBLEConnInfo& connInfo) override {
    owner_->handleConnect(connInfo);
  }
  void onDisconnect(NimBLEServer*, NimBLEConnInfo& connInfo, int) override {
    owner_->handleDisconnect(connInfo);
  }
  void onAuthenticationComplete(NimBLEConnInfo& connInfo) override {
    owner_->handleAuthComplete(connInfo);
  }

 private:
  BleHid* owner_;
};

bool BleHid::begin(uint32_t nowMs) {
  if (initialized_) {
    return true;
  }

  NimBLEDevice::init(mattflix::kBleDeviceName);
  NimBLEDevice::setPower(3);  // +3 dBm
  // Bonding on, no MITM (Just Works), LE Secure Connections on.
  NimBLEDevice::setSecurityAuth(true, false, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);

  server_ = NimBLEDevice::createServer();
  callbacks_ = new BleHidCallbacks(this);
  server_->setCallbacks(callbacks_);
  server_->advertiseOnDisconnect(false);

  hid_ = new NimBLEHIDDevice(server_);
  hid_->setManufacturer("MattFlix");
  hid_->setPnp(0x02, 0x303A, 0x8000, 0x0100);
  hid_->setHidInfo(0x00, 0x02);  // no country code, normally connectable
  hid_->setReportMap(kReportMap, sizeof(kReportMap));

  keyboardInput_ = hid_->getInputReport(mattflix::kHidReportIdKeyboard);
  consumerInput_ = hid_->getInputReport(mattflix::kHidReportIdConsumer);
  hid_->getOutputReport(mattflix::kHidReportIdKeyboard);  // keyboard LEDs
  bootInput_ = hid_->getBootInput();
  hid_->getBootOutput();

  if (keyboardInput_ == nullptr || consumerInput_ == nullptr) {
    return false;
  }

  if (!server_->start()) {
    return false;
  }

  advertising_ = NimBLEDevice::getAdvertising();
  advertising_->enableScanResponse(true);
  advertising_->setName(mattflix::kBleDeviceName);
  advertising_->setAppearance(HID_KEYBOARD);
  advertising_->addServiceUUID(NimBLEUUID(static_cast<uint16_t>(0x1812)));
  advertising_->setPreferredParams(12, 24);

  syncWhitelist();

  // First boot with no bonds: open pairing mode so the host can find the
  // remote. With bonds, only reconnect to the bonded host.
  if (NimBLEDevice::getNumBonds() == 0) {
    pairingActive_ = true;
    pairingEndsMs_ = nowMs + mattflix::kPairingWindowMs;
    state_ = LinkState::Pairing;
  } else {
    state_ = LinkState::WaitingForHost;
  }
  syncAdvertising();

  initialized_ = true;
  return true;
}

int BleHid::bondCount() {
  return NimBLEDevice::getNumBonds();
}

uint32_t BleHid::pairingRemainingMs(uint32_t nowMs) const {
  if (!pairingActive_) {
    return 0;
  }
  const int32_t remaining = static_cast<int32_t>(pairingEndsMs_ - nowMs);
  return remaining > 0 ? static_cast<uint32_t>(remaining) : 0;
}

void BleHid::handleConnect(const NimBLEConnInfo& info) {
  connectedRaw_ = true;
  securedRaw_ = false;
  peerAddress_ = info.getAddress();
  havePeer_ = true;
  bondedPeer_ = false;
}

void BleHid::handleAuthComplete(const NimBLEConnInfo& info) {
  if (info.isEncrypted()) {
    securedRaw_ = true;
    if (info.isBonded()) {
      peerAddress_ = info.getAddress();
      havePeer_ = true;
      bondedPeer_ = true;
    }
  }
}

void BleHid::handleDisconnect(const NimBLEConnInfo&) {
  connectedRaw_ = false;
  securedRaw_ = false;
  bondedPeer_ = false;
}

void BleHid::syncWhitelist() {
  const int bonds = NimBLEDevice::getNumBonds();
  for (int i = 0; i < bonds; ++i) {
    const NimBLEAddress address = NimBLEDevice::getBondedAddress(i);
    if (!NimBLEDevice::onWhiteList(address)) {
      NimBLEDevice::whiteListAdd(address);
    }
  }
}

void BleHid::stopAdvertising() {
  if (advertising_ != nullptr) {
    advertising_->stop();
  }
  advMode_ = 0;
}

void BleHid::syncAdvertising() {
  uint8_t desired = 0;
  if (!connectedRaw_) {
    if (pairingActive_) {
      desired = 1;
    } else if (NimBLEDevice::getNumBonds() > 0) {
      desired = 2;
    }
  }

  if (desired == advMode_) {
    return;
  }

  if (advertising_ == nullptr) {
    advMode_ = 0;
    return;
  }

  if (advMode_ != 0) {
    advertising_->stop();
  }
  advMode_ = 0;

  if (desired == 0) {
    return;
  }

  if (desired == 1) {
    // Open pairing window: any host may connect.
    advertising_->setScanFilter(false, false);
  } else {
    syncWhitelist();
    if (NimBLEDevice::getWhiteListCount() == 0) {
      return;
    }
    // Reconnect only: the bonded host may connect.
    advertising_->setScanFilter(false, true);
  }

  if (advertising_->start(0)) {
    advMode_ = desired;
  }
}

void BleHid::update(uint32_t nowMs) {
  if (!initialized_) {
    return;
  }

  // End pairing on a successful encrypted connection.
  if (connectedRaw_ && securedRaw_) {
    pairingActive_ = false;
    if (bondedPeer_ && havePeer_ && !NimBLEDevice::onWhiteList(peerAddress_)) {
      NimBLEDevice::whiteListAdd(peerAddress_);
    }
  }

  // Detect a new or lost connection. The controller stops advertising when a
  // host connects, so clear the tracked mode and restart it after disconnect.
  if (connectedRaw_ && !wasConnected_) {
    wasConnected_ = true;
    advMode_ = 0;
  } else if (!connectedRaw_ && wasConnected_) {
    wasConnected_ = false;
    advMode_ = 0;
    tapPending_ = false;
    heldCount_ = 0;
  }

  // Deferred forget: bonds can only be deleted safely while disconnected.
  if (pendingForget_ && !connectedRaw_) {
    if (advertising_ != nullptr) {
      advertising_->stop();
    }
    advMode_ = 0;
    NimBLEDevice::deleteAllBonds();
    while (NimBLEDevice::getWhiteListCount() > 0) {
      const NimBLEAddress address = NimBLEDevice::getWhiteListAddress(0);
      NimBLEDevice::whiteListRemove(address);
    }
    pendingForget_ = false;
    pairingActive_ = false;
  }

  // Release a tapped key after a short hold.
  if (tapPending_ && static_cast<int32_t>(nowMs - tapReleaseAtMs_) >= 0) {
    releasePending();
  }

  // Pairing window timeout.
  if (pairingActive_ && !connectedRaw_ &&
      static_cast<int32_t>(nowMs - pairingEndsMs_) >= 0) {
    pairingActive_ = false;
  }

  LinkState next = LinkState::Off;
  if (connectedRaw_) {
    next = securedRaw_ ? LinkState::Connected : LinkState::Securing;
  } else if (pairingActive_) {
    next = LinkState::Pairing;
  } else if (NimBLEDevice::getNumBonds() > 0) {
    next = LinkState::WaitingForHost;
  }
  state_ = next;

  syncAdvertising();
}

void BleHid::enterPairing(uint32_t nowMs) {
  releaseAll();

  if (connectedRaw_ && server_ != nullptr) {
    const std::vector<uint16_t> peers = server_->getPeerDevices();
    for (uint16_t handle : peers) {
      server_->disconnect(handle);
    }
  }

  pendingForget_ = false;
  pairingActive_ = true;
  pairingEndsMs_ = nowMs + mattflix::kPairingWindowMs;
  syncAdvertising();
}

void BleHid::forgetHost() {
  releaseAll();
  pendingForget_ = true;
  pairingActive_ = false;
  if (connectedRaw_ && server_ != nullptr) {
    const std::vector<uint16_t> peers = server_->getPeerDevices();
    for (uint16_t handle : peers) {
      server_->disconnect(handle);
    }
  }
}

void BleHid::sendKeyboardReport(uint8_t modifier, uint8_t keycode) {
  if (!isConnected() || keyboardInput_ == nullptr) {
    return;
  }
  uint8_t report[9] = {mattflix::kHidReportIdKeyboard, modifier, 0, keycode, 0, 0, 0, 0, 0};
  if (keycode == 0) {
    report[1] = 0;
  }
  keyboardInput_->setValue(report, sizeof(report));
  keyboardInput_->notify();
}

void BleHid::sendKeyboardReportHeld() {
  if (!isConnected() || keyboardInput_ == nullptr) {
    return;
  }
  uint8_t report[9] = {mattflix::kHidReportIdKeyboard, 0, 0, 0, 0, 0, 0, 0, 0};
  uint8_t modifier = 0;
  for (size_t i = 0; i < heldCount_ && i < 6; ++i) {
    modifier |= held_[i].modifier;
    report[3 + i] = held_[i].keycode;
  }
  report[1] = modifier;
  keyboardInput_->setValue(report, sizeof(report));
  keyboardInput_->notify();
}

void BleHid::sendConsumerUsage(uint16_t usage) {
  if (!isConnected() || consumerInput_ == nullptr) {
    return;
  }
  uint8_t report[3] = {mattflix::kHidReportIdConsumer, static_cast<uint8_t>(usage & 0xFF),
                       static_cast<uint8_t>((usage >> 8) & 0xFF)};
  consumerInput_->setValue(report, sizeof(report));
  consumerInput_->notify();
}

void BleHid::releasePending() {
  if (!tapPending_) {
    return;
  }
  if (tapConsumer_) {
    sendConsumerUsage(0);
  } else {
    sendKeyboardReport(0, 0);
  }
  tapPending_ = false;
}

void BleHid::releaseAll() {
  releasePending();
  heldCount_ = 0;
  tapPending_ = false;
  if (isConnected()) {
    sendKeyboardReport(0, 0);
    sendConsumerUsage(0);
  }
}

bool BleHid::tapAction(mattflix::RemoteAction action, uint32_t nowMs) {
  if (!isConnected()) {
    return false;
  }
  mattflix::HidOutput output;
  if (!mattflix::hidOutputForAction(action, &output)) {
    return false;
  }

  // Make sure the previous tap is released first.
  releasePending();

  tapConsumer_ = output.consumer;
  tapKeycode_ = output.keycode;
  tapModifier_ = output.modifier;
  tapUsage_ = output.usage;

  if (tapConsumer_) {
    sendConsumerUsage(tapUsage_);
  } else {
    sendKeyboardReport(tapModifier_, tapKeycode_);
  }

  tapPending_ = true;
  tapReleaseAtMs_ = nowMs + kTapReleaseMs;
  return true;
}

bool BleHid::keyboardKeyDown(uint8_t keycode, uint8_t modifier) {
  if (!isConnected() || keycode == 0) {
    return false;
  }
  releasePending();

  // Ignore a repeated press of a key that is already held.
  for (size_t i = 0; i < heldCount_; ++i) {
    if (held_[i].keycode == keycode) {
      return true;
    }
  }
  if (heldCount_ >= kMaxHeldKeys) {
    return false;
  }
  held_[heldCount_].keycode = keycode;
  held_[heldCount_].modifier = modifier;
  ++heldCount_;
  sendKeyboardReportHeld();
  return true;
}

bool BleHid::keyboardKeyUp(uint8_t keycode) {
  if (keycode == 0) {
    return false;
  }
  bool found = false;
  for (size_t i = 0; i < heldCount_; ++i) {
    if (held_[i].keycode == keycode) {
      for (size_t j = i; j + 1 < heldCount_; ++j) {
        held_[j] = held_[j + 1];
      }
      --heldCount_;
      held_[heldCount_] = HeldKey{};
      found = true;
      break;
    }
  }
  if (found) {
    sendKeyboardReportHeld();
  }
  return found;
}

void BleHid::setBattery(uint8_t percent, bool notify) {
  if (hid_ == nullptr) {
    return;
  }
  if (percent > 100) {
    percent = 100;
  }
  hid_->setBatteryLevel(percent, notify && isConnected());
}

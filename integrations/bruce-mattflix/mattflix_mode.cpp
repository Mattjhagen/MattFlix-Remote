// MattFlix Remote mode for the pinned Bruce Cardputer ADV build.
// Reuses Bruce's BleKeyboard (NimBLE HID), Cardputer ADV keyboard, and TFT API.
// MattFlix-specific HID report map is set only on this mode's BleKeyboard instance,
// so Bruce's existing keyboard/media modes keep their original report map.
#include "mattflix_mode.h"
#include "core/display.h"
#include "core/mykeyboard.h"
#include "core/utils.h"
#include "modules/badusb_ble/ducky_typer.h"
#include <HIDTypes.h>
#include <NimBLEDevice.h>
#include <globals.h>

#define MF_AMBER 0xFDEB
#define MF_BLACK 0x0000
#define MF_WHITE 0xFFFF
#define MF_GRAY 0x8410
#define MF_GREEN 0x07E0

// BleKeyboard key encoding (0x88 + USB HID keyboard usage).
static constexpr uint8_t kMfKeyEnter = 0xB0;
static constexpr uint8_t kMfKeyEsc = 0xB1;
static constexpr uint8_t kMfKeyRight = 0xD7;
static constexpr uint8_t kMfKeyLeft = 0xD8;
static constexpr uint8_t kMfKeyDown = 0xD9;
static constexpr uint8_t kMfKeyUp = 0xDA;

// MattFlix-specific consumer report bits. Same 16-bit report as Bruce's
// BleKeyboard, but bit 7 (WWW Home) is Rewind (0xB4) and bit 0 of byte 1
// (My Computer) is Fast Forward (0xB3). Existing Bruce modes are unchanged.
static const MediaKeyReport kMfRewind = {128, 0};
static const MediaKeyReport kMfFastForward = {0, 1};

static const uint8_t kMfReportMap[] = {
    USAGE_PAGE(1),
    0x01, // USAGE_PAGE (Generic Desktop Ctrls)
    USAGE(1),
    0x06, // USAGE (Keyboard)
    COLLECTION(1),
    0x01, // COLLECTION (Application)
    // Keyboard
    REPORT_ID(1),
    0x01,
    USAGE_PAGE(1),
    0x07,
    USAGE_MINIMUM(1),
    0xE0,
    USAGE_MAXIMUM(1),
    0xE7,
    LOGICAL_MINIMUM(1),
    0x00,
    LOGICAL_MAXIMUM(1),
    0x01,
    REPORT_SIZE(1),
    0x01,
    REPORT_COUNT(1),
    0x08,
    HIDINPUT(1),
    0x02,
    REPORT_COUNT(1),
    0x01,
    REPORT_SIZE(1),
    0x08,
    HIDINPUT(1),
    0x01,
    REPORT_COUNT(1),
    0x05,
    REPORT_SIZE(1),
    0x01,
    USAGE_PAGE(1),
    0x08,
    USAGE_MINIMUM(1),
    0x01,
    USAGE_MAXIMUM(1),
    0x05,
    HIDOUTPUT(1),
    0x02,
    REPORT_COUNT(1),
    0x01,
    REPORT_SIZE(1),
    0x03,
    HIDOUTPUT(1),
    0x01,
    REPORT_COUNT(1),
    0x06,
    REPORT_SIZE(1),
    0x08,
    LOGICAL_MINIMUM(1),
    0x00,
    LOGICAL_MAXIMUM(1),
    0x65,
    USAGE_PAGE(1),
    0x07,
    USAGE_MINIMUM(1),
    0x00,
    USAGE_MAXIMUM(1),
    0x65,
    HIDINPUT(1),
    0x00,
    END_COLLECTION(0),
    // Consumer control
    USAGE_PAGE(1),
    0x0C,
    USAGE(1),
    0x01,
    COLLECTION(1),
    0x01,
    REPORT_ID(1),
    0x02,
    USAGE_PAGE(1),
    0x0C,
    LOGICAL_MINIMUM(1),
    0x00,
    LOGICAL_MAXIMUM(1),
    0x01,
    REPORT_SIZE(1),
    0x01,
    REPORT_COUNT(1),
    0x10,
    USAGE(1),
    0xB5, // Scan Next Track     ; bit 0: 1
    USAGE(1),
    0xB6, // Scan Previous Track ; bit 1: 2
    USAGE(1),
    0xB7, // Stop                ; bit 2: 4
    USAGE(1),
    0xCD, // Play/Pause          ; bit 3: 8
    USAGE(1),
    0xE2, // Mute                ; bit 4: 16
    USAGE(1),
    0xE9, // Volume Increment    ; bit 5: 32
    USAGE(1),
    0xEA, // Volume Decrement    ; bit 6: 64
    USAGE(1),
    0xB4, // Rewind              ; bit 7: 128 (MattFlix)
    USAGE(1),
    0xB3, // Fast Forward        ; bit 0: 1   (MattFlix)
    USAGE(2),
    0x92,
    0x01, // Calculator          ; bit 1: 2
    USAGE(2),
    0x2A,
    0x02, // WWW fav             ; bit 2: 4
    USAGE(2),
    0x21,
    0x02, // WWW search          ; bit 3: 8
    USAGE(2),
    0x26,
    0x02, // WWW stop            ; bit 4: 16
    USAGE(2),
    0x24,
    0x02, // WWW back            ; bit 5: 32
    USAGE(2),
    0x83,
    0x01, // Media sel           ; bit 6: 64
    USAGE(2),
    0x8A,
    0x01, // Mail                ; bit 7: 128
    HIDINPUT(1),
    0x02,
    END_COLLECTION(0)};

static BleKeyboard *mfKb = nullptr;
static bool mfWasConnected = false;
static bool mfHadConnection = false;
static bool mfRestarting = false;
static bool mfUsed = false;
static unsigned long mfDisconnectAt = 0;
static unsigned long mfBatteryAt = 0;
static int mfBattery = 0;
static String mfLast = "Ready";

static void mfStopKeyboard() {
    if (mfKb) {
        if (mfKb->isConnected()) mfKb->releaseAll();
        delete mfKb;
        mfKb = nullptr;
    }
    hid_ble = nullptr;
    BLEConnected = false;
    if (NimBLEDevice::isInitialized()) NimBLEDevice::deinit(true);
}

static void mfStartKeyboard() {
    mfKb = new BleKeyboard("MattFlix Remote", "MattFlix", (uint8_t)mfBattery);
    mfKb->setReportMap(kMfReportMap, sizeof(kMfReportMap));
    mfKb->begin(KeyboardLayout_en_US);
    mfKb->setDelay(8);
    hid_ble = mfKb;
    delay(100);
}

static void mfDraw() {
    bool connected = mfKb && mfKb->isConnected();
    char battery[20];
    snprintf(battery, sizeof(battery), "Bat %d%%", mfBattery);

    tft.fillScreen(MF_BLACK);
    tft.setTextSize(FM);
    tft.setTextColor(MF_AMBER, MF_BLACK);
    tft.drawCentreString("MattFlix Remote", tftWidth / 2, 2, 1);
    tft.setTextSize(FP);
    tft.setTextColor(MF_WHITE, MF_BLACK);
    tft.drawCentreString("Your television. Your world.", tftWidth / 2, 18, 1);
    tft.drawFastHLine(6, 30, tftWidth - 12, MF_AMBER);
    tft.setTextColor(connected ? MF_GREEN : MF_AMBER, MF_BLACK);
    tft.drawString(connected ? "BT: Connected" : (mfRestarting ? "BT: Reconnecting" : "BT: Advertising"), 6, 36);
    tft.setTextColor(connected ? MF_GREEN : MF_AMBER, MF_BLACK);
    tft.drawString(battery, 168, 36);
    tft.setTextColor(MF_AMBER, MF_BLACK);
    tft.drawString("Last: " + mfLast, 6, 49);
    tft.drawFastHLine(6, 61, tftWidth - 12, MF_GRAY);
    tft.setTextColor(MF_WHITE, MF_BLACK);
    tft.drawString("0-9 Ch  W/S Ch+/-  A/D Nav", 6, 66);
    tft.drawString("Fn+;,. / Arrows  OK Sel  BS Back", 6, 78);
    tft.drawString("G Guide  H Home  L Last  R Start", 6, 90);
    tft.drawString("Space Play  , Rew  . FF", 6, 102);
    tft.drawString("-/= Vol  M Mute  V GoLive", 6, 114);
    tft.setTextColor(MF_GRAY, MF_BLACK);
    tft.drawString("Fn+B Reconnect  Fn+Ok Exit", 6, 126);
}

static void mfTapKey(uint8_t asciiKey, const char *label) {
    if (!mfKb || !mfKb->isConnected()) {
        mfLast = "Not connected";
        return;
    }
    mfKb->press(asciiKey);
    delay(18);
    mfKb->releaseAll();
    mfLast = label;
}

static void mfTapConsumer(const MediaKeyReport key, const char *label) {
    if (!mfKb || !mfKb->isConnected()) {
        mfLast = "Not connected";
        return;
    }
    mfKb->press(key);
    delay(18);
    mfKb->releaseAll();
    mfLast = label;
}

void mattflixRemoteMode(HIDInterface *&hid) {
    if (mfUsed) return; // guard against accidental duplicate entry
    mfUsed = true;

    // Stop any existing Bruce BLE HID session first.
    cleanupDuckyBLE(hid);
    mfWasConnected = false;
    mfHadConnection = false;
    mfRestarting = false;
    mfLast = "Pairing";
    mfBattery = getBattery();
    if (mfBattery < 0) mfBattery = 0;
    if (mfBattery > 100) mfBattery = 100;
    mfBatteryAt = millis();

    mfStartKeyboard();
    hid = mfKb;
    mfDraw();

    keyStroke key;
    unsigned long debounce = 0;

    while (!returnToMenu) {
        bool connected = mfKb && mfKb->isConnected();
        if (connected != mfWasConnected) {
            mfWasConnected = connected;
            BLEConnected = connected;
            if (connected) {
                mfHadConnection = true;
                mfRestarting = false;
                mfLast = "Connected";
            } else {
                mfDisconnectAt = millis();
                mfLast = "Disconnected";
            }
            mfDraw();
        }

        // Automatic reconnect: if a bonded/previous host drops, restart
        // advertising once so the host can reconnect without user action.
        if (!connected && mfHadConnection && !mfRestarting && mfKb && millis() - mfDisconnectAt > 1200) {
            mfRestarting = true;
            mfDraw();
            mfStopKeyboard();
            delay(150);
            mfStartKeyboard();
            hid = mfKb;
            mfWasConnected = false;
            mfHadConnection = false;
        }

        if (millis() - mfBatteryAt > 10000) {
            mfBatteryAt = millis();
            int battery = getBattery();
            if (battery < 0) battery = 0;
            if (battery > 100) battery = 100;
            if (battery != mfBattery) {
                mfBattery = battery;
                if (mfKb) mfKb->setBatteryLevel((uint8_t)mfBattery);
                mfDraw();
            }
        }

        key = _getKeyPress();
        if (key.pressed && (millis() - debounce > 130)) {
            debounce = millis();
            bool changed = false;

            if (key.fn && key.exit_key) break;
            if (key.fn && key.word.size() == 1 && (key.word[0] == 'b' || key.word[0] == 'B')) {
                mfLast = "Reconnecting";
                mfDraw();
                mfStopKeyboard();
                delay(150);
                mfStartKeyboard();
                hid = mfKb;
                mfWasConnected = false;
                mfHadConnection = false;
                mfRestarting = true;
                changed = true;
            } else if (key.enter) {
                mfTapKey(kMfKeyEnter, "Select");
                changed = true;
            } else if (key.del) {
                mfTapKey(kMfKeyEsc, "Back");
                changed = true;
            } else {
                for (char c : key.word) {
                    uint8_t u = (uint8_t)c;
                    if (c >= '0' && c <= '9') {
                        char label[12];
                        snprintf(label, sizeof(label), "Channel %c", c);
                        mfTapKey((uint8_t)c, label);
                    } else if (c == 'w' || c == 'W') {
                        mfTapKey('w', "Channel +");
                    } else if (c == 's' || c == 'S') {
                        mfTapKey('s', "Channel -");
                    } else if (c == 'a' || c == 'A') {
                        mfTapKey('a', "Nav Left");
                    } else if (c == 'd' || c == 'D') {
                        mfTapKey('d', "Nav Right");
                    } else if (c == 'g' || c == 'G') {
                        mfTapKey('g', "Guide");
                    } else if (c == 'h' || c == 'H') {
                        mfTapKey('h', "Home");
                    } else if (c == 'l' || c == 'L') {
                        mfTapKey('l', "Last Channel");
                    } else if (c == 'r' || c == 'R') {
                        mfTapKey('r', "Start Over");
                    } else if (c == 'v' || c == 'V') {
                        mfTapKey('v', "Go Live");
                    } else if (c == 'm' || c == 'M') {
                        mfTapConsumer(KEY_MEDIA_MUTE, "Mute");
                    } else if (c == ' ') {
                        mfTapConsumer(KEY_MEDIA_PLAY_PAUSE, "Play/Pause");
                    } else if (c == ',') {
                        mfTapConsumer(kMfRewind, "Rewind");
                    } else if (c == '.') {
                        mfTapConsumer(kMfFastForward, "Fast Forward");
                    } else if (c == '-') {
                        mfTapConsumer(KEY_MEDIA_VOLUME_DOWN, "Volume -");
                    } else if (c == '=' || c == '+') {
                        mfTapConsumer(KEY_MEDIA_VOLUME_UP, "Volume +");
                    } else if (u == kMfKeyRight) {
                        mfTapKey(kMfKeyRight, "Nav Right");
                    } else if (u == kMfKeyLeft) {
                        mfTapKey(kMfKeyLeft, "Nav Left");
                    } else if (u == kMfKeyDown) {
                        mfTapKey(kMfKeyDown, "Nav Down");
                    } else if (u == kMfKeyUp) {
                        mfTapKey(kMfKeyUp, "Nav Up");
                    }
                }
                changed = true;
            }

            if (changed) mfDraw();
        }
        delay(10);
    }

    mfStopKeyboard();
    hid = nullptr;
    hid_ble = nullptr;
    BLEConnected = false;
    mfUsed = false;
    returnToMenu = true;
}

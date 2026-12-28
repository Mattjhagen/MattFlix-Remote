# MattFlix Remote — Hardware Reference (Cardputer ADV)

Verified on 2026-12-28 against official M5Stack documentation:

- Product page, SKU K132-Adv: <https://docs.m5stack.com/en/core/Cardputer-Adv>
- Schematics: `Sch_M5CardputerAdv_v1.0_2025_06_20_17_19_58.pdf` (linked from the product page)
- Core module schematics: `Sch_StampS3_v0.3.3.pdf` (Stamp-S3A)
- Arduino keyboard and IMU pages: <https://docs.m5stack.com/en/arduino/m5cardputer/keyboard>, <https://docs.m5stack.com/en/arduino/m5cardputer/imu>
- PlatformIO profile: published on the product page
- M5GFX board spec: `extras/board_spec/boards/m5cardputer_adv.json`

Status: verified from documentation. **Not yet verified on physical hardware.** No Cardputer was connected during Milestone 0.

## Specifications

| Item | Value |
| --- | --- |
| Core module | Stamp-S3A |
| SoC | ESP32-S3FN8, dual-core Xtensa LX7, up to 240 MHz |
| Flash | 8 MB |
| PSRAM | None |
| Display | ST7789V2, 1.14 inch, 240 x 135 px |
| Keyboard | 56 keys (4 x 14 legend layout), 160 gf |
| Keyboard controller | TCA8418RTWR at I2C address 0x34 |
| IMU | BMI270, 6-axis |
| Audio codec | ES8311 |
| Amplifier and speaker | NS4150B + 1 W at 8 ohm; 3.5 mm jack disables the speaker amplifier |
| Microphone | MEMS, 65 dB SNR |
| Infrared | 1 emitter, transmit only |
| Battery | 1500 mAh (official page changed from 1750 mAh on 2026-07-13) |
| Storage | microSD |
| Ports | USB-C, HY2.0-4P Grove, EXT 2.54-14P |
| Power switch | Side switch; set ON when charging |

Current draw from the official table (DC 4.2 V): operating 120.2 mA, Wi-Fi 132.3 mA, BLE 154.6 mA, off-state standby 0.23 uA.

## Pin map (from the official product page)

| Function | GPIO |
| --- | --- |
| LCD backlight enable (`DISP_BL`) / RGB LED power enable | G38 (active high) |
| LCD reset | G33 |
| LCD data/command (`RS`) | G34 |
| LCD data (`DAT`, MOSI) | G35 |
| LCD clock (`SCK`) | G36 |
| LCD chip select (`CS`) | G37 |
| System I2C SDA (TCA8418, ES8311, BMI270) | G8 |
| System I2C SCL | G9 |
| Keyboard interrupt (TCA8418 INT) | G11 |
| Battery ADC (divided battery voltage) | G10 |
| Infrared emitter TX | G44 |
| microSD CS | G12 |
| microSD MOSI | G14 |
| microSD clock | G40 |
| microSD MISO | G39 |
| Audio I2S SCLK | G41 |
| Audio I2S DSDIN (speaker path) | G42 |
| Audio I2S LRCK | G43 |
| Audio I2S ASDOUT (microphone path) | G46 |
| RGB LED data | G21 (powered through G38) |
| Grove HY2.0-4P | G1 (white/SCL), G2 (yellow/SDA), 5 V, GND |
| EXT 2.54-14P | G3, G4, G6, G5, G40, G14, G39, G13, G15, G8, G9, plus power pins |
| USB | Native USB on the Stamp-S3A (USB Serial/JTAG) |
| Boot button | G0 (hold while powering on with USB connected to enter download mode) |
| Reset button | EN |

I2C devices on G8/G9: TCA8418 keyboard at 0x34, ES8311 codec at 0x18, BMI270 IMU at 0x69 (addresses from the schematic-level hardware notes; confirm on the device if a new I2C driver is added).

## Key differences from the original Cardputer

| Item | Cardputer / v1.1 | Cardputer ADV |
| --- | --- | --- |
| Keyboard | 74HC138 GPIO matrix | TCA8418RTWR over I2C (G8/G9, INT G11) |
| IMU | None | BMI270 |
| Audio | NS4168 + SPM1423 | ES8311 + NS4150B + 3.5 mm jack |
| Core module | Stamp-S3 / Stamp-S3A (v1.1) | Stamp-S3A |
| RGB LED | Driven directly | Powered through the display backlight switch (G38) |
| Battery | 120 mAh + 1400 mAh | 1500 mAh |
| Expansion | HY2.0-4P | HY2.0-4P + EXT 2.54-14P |

Do not use original-Cardputer keyboard scanning code on the ADV.

## Constraints for firmware design

- **G8/G9 are the shared internal I2C bus.** The keyboard, IMU, and audio codec use it. Do not reuse them for other functions.
- **G11 is the keyboard interrupt.** Keep it free; do not configure it as an output.
- **G38 gates the LCD backlight and the RGB LED supply.** Control it through M5GFX/M5Unified. Dimming and screen-off must use the display API so the library stays consistent.
- **IR TX is G44, transmit only.** There is no IR receiver, so the remote cannot learn IR codes. IR commands must only be sent after an explicit user action.
- **G46 is a strap pin** (microphone data). It must not be high at reset.
- **No PSRAM.** Keep buffers small.
- **microSD shares G14, G39, G40 with the EXT header.** Do not use SD and EXT SPI devices at the same time.
- **Download mode:** power switch OFF, hold G0, connect USB-C, release G0 after power-up.
- **Charging:** power switch ON.

## Build configuration notes

The M5Stack PlatformIO profile uses `platform = espressif32@6.7.0` and `board = esp32-s3-devkitc-1` with `ESP32S3`, `ARDUINO_USB_CDC_ON_BOOT=1`, and `ARDUINO_USB_MODE=1`. M5Stack's Arduino pages also require board manager >= 3.2.2 and current library versions (M5Cardputer >= 1.1.0/1.1.1, M5Unified >= 0.2.8, M5GFX >= 0.2.10/0.3.0). This project uses `espressif32@8.0.0` (Arduino-ESP32 3.3.12) so the pinned current libraries and NimBLE-Arduino 2.6.1 work. Recheck the profile if M5Stack publishes an updated snippet.

## Firmware initialization notes (0.2.0, not hardware-tested)

- `M5Cardputer.begin(cfg, true)` initializes the board, display, power/ADC, and the TCA8418 keyboard. The IMU, microphone, and speaker are disabled in the config until later milestones, which shortens startup and keeps idle peripherals off.
- Display rotation is 1 (240 x 135 landscape). Brightness is 180 normally, 35 when dimmed, 0 when the screen is off.
- Battery uses `M5.Power.getBatteryLevel()` with a voltage fallback from `M5.Power.getBatteryVoltage()`; charging uses `M5.Power.isCharging()`.
- BLE uses the internal antenna and +3 dBm transmit power. No external RF hardware is used.
- No raw GPIO code is used outside the M5 libraries. The G11 keyboard interrupt stays owned by the M5Cardputer keyboard reader.

## Backup and flashing procedure (future, only with user approval)

Milestone 0 did **not** connect to or flash the device and did **not** back up firmware (no Cardputer was on USB).

1. Get explicit approval and identify the existing launcher (for example M5Launcher) and where it lives: flash partitions or microSD.
2. Connect USB-C. On macOS the ESP32-S3 native USB port appears as `/dev/cu.usbmodem*`.
3. Put the device in download mode only if needed: power OFF, hold G0, connect USB, release G0 after power-up.
4. Read the full 8 MB flash to a file **outside this repository**:

   ```sh
   esptool.py --chip esp32s3 --port /dev/cu.usbmodemXXXX --baud 1500000 \
     read_flash 0 0x800000 cardputer-adv-backup-YYYYMMDD.bin
   ```

5. Record the SHA-256 of the backup: `shasum -a 256 cardputer-adv-backup-YYYYMMDD.bin`.
6. Copy the microSD card contents to a local folder outside Git.
7. Confirm the partition table and launcher layout from the backup before writing anything. Do not overwrite the launcher or FiberScout.
8. Only then flash with the release procedure defined in Milestone 7, and be ready to restore the backup.

## Physical verification checklist (when hardware arrives)

- [ ] Serial port appears; esptool chip ID reads as ESP32-S3 with 8 MB flash
- [ ] Full flash backup taken and checksum recorded
- [ ] M5Unified detects the board as Cardputer ADV
- [ ] Display is 240 x 135 landscape and orientation is correct
- [ ] Keyboard scan reports all 56 keys
- [ ] Battery voltage and percentage are plausible
- [ ] Speaker, microphone, IMU identified (Milestones 2/5/6)
- [ ] IR emitter works on G44 (Milestone 5)
- [ ] BLE advertising, pairing, bonding, reconnect, and forget host (Milestone 1)
- [ ] Existing launcher and FiberScout still start after flashing

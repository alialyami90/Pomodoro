// The only place that knows which board we run on.
// Pins and chip models for the Waveshare ESP32-S3-Touch-LCD-2.8 go here and
// nowhere else, so porting to another ESP32-S3 board means editing this folder.
//
// Sources (checked 2026-12-07):
//  - Waveshare wiki pin table, https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8
//    (LCD, touch, I2S, SD, RTC INT, IMU INT)
//  - Waveshare docs header table, https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8
//    (shared I2C on GPIO10/11, spare GPIO15/18 on the 12-pin header)
// Everything marked UNVERIFIED must be confirmed at milestone 4 (bring-up).
#pragma once
#include <stdint.h>

namespace board {
inline constexpr const char* kName = "Waveshare ESP32-S3-Touch-LCD-2.8";

// Panel is 240x320 portrait (ST7789); we use it landscape, rotated 90 degrees.
inline constexpr int kPanelWidth = 240;
inline constexpr int kPanelHeight = 320;
inline constexpr int kScreenWidth = 320;
inline constexpr int kScreenHeight = 240;
inline constexpr uint8_t kRotation = 1;  // LovyanGFX rotation for landscape; UNVERIFIED direction

// ---- LCD: ST7789 over SPI ----
inline constexpr int kLcdSclk = 40;
inline constexpr int kLcdMosi = 45;
inline constexpr int kLcdMiso = -1;  // not connected
inline constexpr int kLcdCs = 42;
inline constexpr int kLcdDc = 41;
inline constexpr int kLcdRst = 39;
inline constexpr int kLcdBacklight = 5;  // PWM
inline constexpr uint32_t kLcdSpiHz = 80000000;  // UNVERIFIED; drop to 40 MHz if the image tears

// ---- Touch: CST328 (V1) or CST3530 (V2) on its own I2C bus ----
inline constexpr int kTouchSda = 1;
inline constexpr int kTouchScl = 3;
inline constexpr int kTouchInt = 4;
inline constexpr int kTouchRst = 2;
inline constexpr uint8_t kCst328Addr = 0x1A;   // from the CST328 datasheet; UNVERIFIED on this board
inline constexpr uint8_t kCst3530Addr = 0x58;  // Waveshare esp_lcd_touch_cst3530 (V2, the board in use)

// ---- Shared I2C: RTC PCF85063 and IMU QMI8658 ----
inline constexpr int kI2cSda = 11;
inline constexpr int kI2cScl = 10;
inline constexpr uint8_t kRtcAddr = 0x51;      // PCF85063 fixed address
inline constexpr uint8_t kImuAddr = 0x6B;      // QMI8658, 0x6A or 0x6B by strap; UNVERIFIED
inline constexpr int kRtcInt = 9;
inline constexpr int kImuInt1 = 13;
inline constexpr int kImuInt2 = 12;

// ---- Audio: I2S to PCM5101 DAC and speaker amp ----
inline constexpr int kI2sBclk = 48;
inline constexpr int kI2sLrck = 38;
inline constexpr int kI2sDout = 47;  // labelled I2S_DIN on the wiki (DAC input)

// ---- microSD (SPI mode); not used in v1 ----
inline constexpr int kSdSclk = 14;
inline constexpr int kSdMosi = 17;
inline constexpr int kSdMiso = 16;
inline constexpr int kSdCs = 21;

// ---- Battery power path (review F1) ----
// From Waveshare's schematic netlist (also the CircuitPython board pin map for
// this board) and the Waveshare FAQ: pressing PWR powers the board from the
// battery, and the firmware must then drive BAT_Control high to keep battery
// power on; driving it low cuts the battery. Key_BAT reads the PWR key
// (pulled low while pressed). BAT_ADC sees the battery through a 200K/100K
// divider (R5/R11), so the battery is 3x the pin voltage.
// UNVERIFIED until bring-up: key polarity, the divider ratio, and whether
// holding BAT_Control through deep sleep keeps the battery connected.
inline constexpr int kBatKey = 6;        // Key_BAT: PWR key, low while pressed
inline constexpr int kBatControl = 7;    // BAT_Control: high = keep battery power on
inline constexpr int kBatAdc = 8;        // BAT_ADC: battery / 3
inline constexpr int kBatDividerNum = 3;  // (200K + 100K) / 100K
inline constexpr bool kBatKeyPressedLevel = false;
inline constexpr uint32_t kPowerOffHoldMs = 2000;  // hold PWR this long to switch off

// ---- Lid hall sensor (enclosure spec: magnet in the cover) ----
// Spare GPIO18 on the 12-pin header. Active low (typical open-drain hall
// switch such as DRV5032 with the internal pull-up). UNVERIFIED until the
// sensor is chosen and wired.
inline constexpr int kLidHall = 18;
inline constexpr bool kLidClosedLevel = false;

}  // namespace board

// The only place that knows which board we run on.
// Pins and chip models for the Waveshare ESP32-S3-Touch-LCD-2.8 go here and
// nowhere else, so porting to another ESP32-S3 board means editing this folder.
//
// TODO(milestone 1/4): fill in LCD (ST7789 SPI), touch (CST328 V1 / CST3530 V2,
// I2C), RTC (PCF85063), audio (I2S to PCM5101) and the lid hall sensor GPIO,
// verified against Waveshare's schematic and demo code. Do not guess pins.
#pragma once

namespace board {
inline constexpr const char* kName = "Waveshare ESP32-S3-Touch-LCD-2.8";
inline constexpr int kScreenWidth = 320;   // used landscape (rotated 90 degrees)
inline constexpr int kScreenHeight = 240;
}  // namespace board

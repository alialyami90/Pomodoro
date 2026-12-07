#include "touch.h"

#include <Arduino.h>
#include <Wire.h>

#include "board.h"

// CST328 register protocol (16-bit register addresses), as used by Waveshare's
// ESP32-S3-Touch-LCD-2.8 demo code and the CST328 datasheet:
//   0xD109       enter normal reporting mode
//   0xD005       touch count in the low nibble; write 0 after each read
//   0xD000..     point records, 7 bytes each:
//                [0] id/status, [1] x high 8, [2] y high 8, [3] x low 4 | y low 4
// UNVERIFIED on hardware: confirm at milestone 4 bring-up.
//
// CST3530 (V2 boards): the register map is not published in the wiki. The chip
// is detected by address so the log says which board this is; reading points
// is a milestone 4 task with the board in hand.

namespace board {
namespace {

TwoWire& bus = Wire1;
TouchChip chip = TouchChip::None;

bool probe(uint8_t addr) {
  bus.beginTransmission(addr);
  return bus.endTransmission() == 0;
}

bool writeReg16(uint8_t addr, uint16_t reg, const uint8_t* data, size_t n) {
  bus.beginTransmission(addr);
  bus.write(static_cast<uint8_t>(reg >> 8));
  bus.write(static_cast<uint8_t>(reg & 0xFF));
  for (size_t i = 0; i < n; ++i) bus.write(data[i]);
  return bus.endTransmission() == 0;
}

bool readReg16(uint8_t addr, uint16_t reg, uint8_t* out, size_t n) {
  bus.beginTransmission(addr);
  bus.write(static_cast<uint8_t>(reg >> 8));
  bus.write(static_cast<uint8_t>(reg & 0xFF));
  if (bus.endTransmission(false) != 0) return false;
  if (bus.requestFrom(addr, static_cast<uint8_t>(n)) != n) return false;
  for (size_t i = 0; i < n; ++i) out[i] = static_cast<uint8_t>(bus.read());
  return true;
}

}  // namespace

TouchChip touchBegin() {
  pinMode(kTouchRst, OUTPUT);
  digitalWrite(kTouchRst, LOW);
  delay(10);
  digitalWrite(kTouchRst, HIGH);
  delay(60);
  pinMode(kTouchInt, INPUT_PULLUP);
  bus.begin(kTouchSda, kTouchScl, 400000);
  if (probe(kCst328Addr)) {
    chip = TouchChip::Cst328;
    writeReg16(kCst328Addr, 0xD109, nullptr, 0);
  } else if (probe(kCst3530Addr)) {
    chip = TouchChip::Cst3530;
  }
  Serial.printf("touch: %s\n", chip == TouchChip::Cst328    ? "CST328 (V1)"
                               : chip == TouchChip::Cst3530 ? "CST3530 (V2, reading not implemented yet)"
                                                            : "not found");
  return chip;
}

bool touchRead(int16_t& x, int16_t& y) {
  if (chip != TouchChip::Cst328) return false;
  uint8_t cnt = 0;
  if (!readReg16(kCst328Addr, 0xD005, &cnt, 1)) return false;
  const uint8_t n = cnt & 0x0F;
  const uint8_t zero = 0;
  if (n == 0 || n > 5) {
    writeReg16(kCst328Addr, 0xD005, &zero, 1);
    return false;
  }
  uint8_t p[7];
  const bool ok = readReg16(kCst328Addr, 0xD000, p, sizeof(p));
  writeReg16(kCst328Addr, 0xD005, &zero, 1);
  if (!ok) return false;
  // Panel space: portrait 240x320.
  const int16_t px = static_cast<int16_t>((p[1] << 4) | (p[3] >> 4));
  const int16_t py = static_cast<int16_t>((p[2] << 4) | (p[3] & 0x0F));
  // Landscape (rotation 1): screen x = panel y, screen y = 239 - panel x.
  // UNVERIFIED direction; flip here if taps land mirrored at bring-up.
  x = py;
  y = static_cast<int16_t>(kPanelWidth - 1 - px);
  if (x < 0) x = 0;
  if (x >= kScreenWidth) x = kScreenWidth - 1;
  if (y < 0) y = 0;
  if (y >= kScreenHeight) y = kScreenHeight - 1;
  return true;
}

}  // namespace board

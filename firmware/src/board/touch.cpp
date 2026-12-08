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
// CST3530 (V2 boards, the board this project uses), ported from Waveshare's
// esp_lcd_touch_cst3530 component (Apache-2.0, waveshareteam/Waveshare-ESP32-
// components @ 9daffb7, display/touch/esp_lcd_touch_cst3530). 32-bit commands,
// big-endian on the wire:
//   0xD0030000   info: 50 bytes, [2]=[3]=0xCA when valid, res x [28..29], y [30..31] (LE)
//   0xD0070000   points: 32 bytes; [0..1] checksum (LE) = 0x55 + sum of the
//                records; [2] = 0xFF when data is ready; [3] low nibble = touches,
//                high nibble = keys. Records of 5 bytes from [4 + 5*(keys+i)]:
//                x low, y low, pressure, (y high << 4 | x high), (event << 4 | id)
//   0xD00002AB   clear (after every read)
// UNVERIFIED on hardware like the rest of the touch path.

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

bool cmd3530(uint32_t cmd) {
  bus.beginTransmission(kCst3530Addr);
  bus.write(static_cast<uint8_t>(cmd >> 24));
  bus.write(static_cast<uint8_t>(cmd >> 16));
  bus.write(static_cast<uint8_t>(cmd >> 8));
  bus.write(static_cast<uint8_t>(cmd));
  return bus.endTransmission() == 0;
}

bool read3530(uint32_t cmd, uint8_t* out, size_t n) {
  bus.beginTransmission(kCst3530Addr);
  bus.write(static_cast<uint8_t>(cmd >> 24));
  bus.write(static_cast<uint8_t>(cmd >> 16));
  bus.write(static_cast<uint8_t>(cmd >> 8));
  bus.write(static_cast<uint8_t>(cmd));
  if (bus.endTransmission(false) != 0) return false;
  if (bus.requestFrom(kCst3530Addr, static_cast<uint8_t>(n)) != n) return false;
  for (size_t i = 0; i < n; ++i) out[i] = static_cast<uint8_t>(bus.read());
  return true;
}

void info3530() {
  uint8_t b[50];
  for (int tries = 0; tries < 5; ++tries) {
    if (read3530(0xD0030000u, b, sizeof(b)) && b[2] == 0xCA && b[3] == 0xCA) {
      Serial.printf("touch: CST3530 %ux%u fw %02X%02X%02X%02X\n", b[28] | (b[29] << 8), b[30] | (b[31] << 8), b[35],
                    b[34], b[33], b[32]);
      return;
    }
    delay(10);
  }
  Serial.println("touch: CST3530 info not readable");
}

// One touch point in panel space (portrait 240x320), or false.
bool point3530(int16_t& px, int16_t& py) {
  uint8_t b[32];
  bool got = false;
  if (read3530(0xD0070000u, b, sizeof(b)) && b[2] == 0xFF) {
    const uint8_t touches = b[3] & 0x0F, keys = b[3] >> 4;
    const size_t len = static_cast<size_t>(keys + touches) * 5;
    if (touches > 0 && touches <= 5 && 4 + len <= sizeof(b)) {
      uint16_t sum = 0x55;
      for (size_t i = 0; i < len; ++i) sum = static_cast<uint16_t>(sum + b[4 + i]);
      if (sum == static_cast<uint16_t>(b[0] | (b[1] << 8))) {
        for (uint8_t i = 0; i < touches && !got; ++i) {
          const size_t k = static_cast<size_t>(keys + i) * 5;
          if ((b[k + 8] >> 4) == 0) continue;  // event 0: no contact
          px = static_cast<int16_t>(b[k + 4] | ((b[k + 7] & 0x0F) << 8));
          py = static_cast<int16_t>(b[k + 5] | ((b[k + 7] & 0xF0) << 4));
          got = true;
        }
      }
    }
  }
  cmd3530(0xD00002ABu);
  return got;
}

// INT gating (review F2, F12): the chip pulls INT low when it has a report.
// While no finger is down, the bus is read only after an INT edge, plus a
// slow fallback poll in case INT is quiet on this chip setup (UNVERIFIED).
volatile bool intSeen = false;
bool wasDown = false;
uint8_t misses = 0;
int16_t lastX = 0, lastY = 0;
constexpr uint8_t kReleaseAfterMisses = 2;
bool gateOn = true;  // reads gated on INT; switched off if INT turns out not to signal
uint32_t lastPollMs = 0;
constexpr uint32_t kFallbackPollMs = 250;

void IRAM_ATTR onTouchInt() { intSeen = true; }

}  // namespace

TouchChip touchBegin() {
  // As Waveshare's CST3530 driver: INT held low as an output through the reset
  // pulse (Hynitron parts can sample INT at reset), then released to an input.
  pinMode(kTouchInt, OUTPUT);
  digitalWrite(kTouchInt, LOW);
  pinMode(kTouchRst, OUTPUT);
  digitalWrite(kTouchRst, LOW);
  delay(10);
  digitalWrite(kTouchRst, HIGH);
  delay(10);
  pinMode(kTouchInt, INPUT_PULLUP);
  delay(50);
  // 100 kHz like the upstream driver (this bus serves only the touch chip).
  bus.begin(kTouchSda, kTouchScl, 100000);
  // V2 (CST3530) is the board this project uses, so it is tried first.
  if (probe(kCst3530Addr)) {
    chip = TouchChip::Cst3530;
    info3530();
  } else if (probe(kCst328Addr)) {
    chip = TouchChip::Cst328;
    writeReg16(kCst328Addr, 0xD109, nullptr, 0);
  }
  attachInterrupt(digitalPinToInterrupt(kTouchInt), onTouchInt, FALLING);
  Serial.printf("touch: %s\n", chip == TouchChip::Cst328    ? "CST328 (V1)"
                               : chip == TouchChip::Cst3530 ? "CST3530 (V2)"
                                                            : "not found");
  return chip;
}

// CST328: one point in panel space, or false.
static bool point328(int16_t& px, int16_t& py) {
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
  px = static_cast<int16_t>((p[1] << 4) | (p[3] >> 4));
  py = static_cast<int16_t>((p[2] << 4) | (p[3] & 0x0F));
  return true;
}

void touchKick() { intSeen = true; }

bool touchRead(int16_t& x, int16_t& y) {
  int16_t px = 0, py = 0;
  bool ok = false;
  const uint32_t now = millis();
  if (gateOn && !wasDown && !intSeen && now - lastPollMs < kFallbackPollMs) return false;
  const bool viaFallback = !wasDown && !intSeen;
  intSeen = false;
  lastPollMs = now;
  if (chip == TouchChip::Cst3530) ok = point3530(px, py);
  else if (chip == TouchChip::Cst328) ok = point328(px, py);
  if (!ok) {
    // One empty or failed read is not a release (review F12): a missed frame
    // would break long presses and turn one touch into two taps. Report the
    // last point until two reads in a row come back empty (~66 ms).
    if (wasDown && ++misses < kReleaseAfterMisses) {
      x = lastX;
      y = lastY;
      return true;
    }
    wasDown = false;
    misses = 0;
    return false;
  }
  if (gateOn && viaFallback) {
    // A finger was found with no INT edge: INT does not signal on this chip
    // setup, so stop gating and poll every read from now on.
    gateOn = false;
    Serial.println("touch: no INT edge seen for a touch; polling instead");
  }
  wasDown = true;
  misses = 0;
  // Panel space: portrait 240x320.
  // Landscape (rotation 1): screen x = panel y, screen y = 239 - panel x.
  // UNVERIFIED direction; flip here if taps land mirrored at bring-up.
  x = py;
  y = static_cast<int16_t>(kPanelWidth - 1 - px);
  if (x < 0) x = 0;
  if (x >= kScreenWidth) x = kScreenWidth - 1;
  if (y < 0) y = 0;
  if (y >= kScreenHeight) y = kScreenHeight - 1;
  lastX = x;
  lastY = y;
  return true;
}

}  // namespace board

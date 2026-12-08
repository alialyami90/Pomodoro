#include "rtc.h"

#include <Arduino.h>
#include <Wire.h>

#include "board.h"
#include "core/civil.h"

namespace board {
namespace {

uint8_t bcd2bin(uint8_t v) { return static_cast<uint8_t>((v & 0x0F) + 10 * (v >> 4)); }
uint8_t bin2bcd(uint8_t v) { return static_cast<uint8_t>(((v / 10) << 4) | (v % 10)); }

constexpr uint8_t kRegControl1 = 0x00;
constexpr uint8_t kRegSeconds = 0x04;  // seconds .. years, 7 registers

}  // namespace

bool rtcBegin() {
  Wire.begin(kI2cSda, kI2cScl, 400000);
  Wire.beginTransmission(kRtcAddr);
  if (Wire.endTransmission() != 0) return false;
  // Control_1: normal mode, 24-hour, clock running.
  Wire.beginTransmission(kRtcAddr);
  Wire.write(kRegControl1);
  Wire.write(0x00);
  return Wire.endTransmission() == 0;
}

int64_t rtcRead() {
  Wire.beginTransmission(kRtcAddr);
  Wire.write(kRegSeconds);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(kRtcAddr, static_cast<uint8_t>(7)) != 7) return -1;
  uint8_t r[7];
  for (auto& b : r) b = static_cast<uint8_t>(Wire.read());
  if (r[0] & 0x80) return -1;  // OS flag: clock integrity not guaranteed (never set / power lost)
  const int s = bcd2bin(r[0] & 0x7F), mi = bcd2bin(r[1] & 0x7F), h = bcd2bin(r[2] & 0x3F);
  const int d = bcd2bin(r[3] & 0x3F), mo = bcd2bin(r[5] & 0x1F), y = 2000 + bcd2bin(r[6]);
  return core::localFromCivil(y, mo, d, h, mi, s);
}

bool rtcWrite(int64_t t) {
  const core::DayNum day = static_cast<core::DayNum>(core::floorDiv(t, 86400));
  const int64_t sec = t - static_cast<int64_t>(day) * 86400;
  const core::Date c = core::civilFromDays(day);
  Wire.beginTransmission(kRtcAddr);
  Wire.write(kRegSeconds);
  Wire.write(bin2bcd(static_cast<uint8_t>(sec % 60)));  // also clears the OS flag
  Wire.write(bin2bcd(static_cast<uint8_t>((sec / 60) % 60)));
  Wire.write(bin2bcd(static_cast<uint8_t>(sec / 3600)));
  Wire.write(bin2bcd(static_cast<uint8_t>(c.day)));
  Wire.write(static_cast<uint8_t>(core::weekday(day)));
  Wire.write(bin2bcd(static_cast<uint8_t>(c.month)));
  Wire.write(bin2bcd(static_cast<uint8_t>(c.year - 2000)));
  return Wire.endTransmission() == 0;
}

}  // namespace board

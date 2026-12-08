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
constexpr int kRtcMinYear = 2026;      // earlier dates are treated as "clock not set"

}  // namespace

bool rtcBegin() {
  Wire.begin(kI2cSda, kI2cScl, 400000);
  Wire.beginTransmission(kRtcAddr);
  if (Wire.endTransmission() != 0) return false;
  // Control_1: normal mode, 24-hour, clock running, CAP_SEL = 1 (12.5 pF
  // crystal load). Waveshare's own pcf85063a component selects 12.5 pF at init
  // (components.espressif.com/components/waveshare/pcf85063a); 0x00 would be
  // 7 pF and make the clock drift (review F20). Verify drift at bring-up.
  Wire.beginTransmission(kRtcAddr);
  Wire.write(kRegControl1);
  Wire.write(0x01);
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
  // A glitched read must not pass for a real date (review F3): every field has
  // to be valid BCD and in range, and the date no earlier than this firmware.
  const uint8_t masked[7] = {static_cast<uint8_t>(r[0] & 0x7F), static_cast<uint8_t>(r[1] & 0x7F),
                             static_cast<uint8_t>(r[2] & 0x3F), static_cast<uint8_t>(r[3] & 0x3F),
                             static_cast<uint8_t>(r[4] & 0x07), static_cast<uint8_t>(r[5] & 0x1F), r[6]};
  for (uint8_t v : masked)
    if ((v & 0x0F) > 9 || (v >> 4) > 9) return -1;
  const int s = bcd2bin(masked[0]), mi = bcd2bin(masked[1]), h = bcd2bin(masked[2]);
  const int d = bcd2bin(masked[3]), mo = bcd2bin(masked[5]), y = 2000 + bcd2bin(masked[6]);
  if (s > 59 || mi > 59 || h > 23 || mo < 1 || mo > 12 || d < 1) return -1;
  const int dim = core::civilFromDays(core::daysFromCivil(mo == 12 ? y + 1 : y, mo % 12 + 1, 1) - 1).day;
  if (d > dim || y < kRtcMinYear) return -1;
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

// User settings with the ranges from the Herbarium UI spec.
#pragma once
#include <stdint.h>

namespace core {

enum class Chime : uint8_t { Soft = 0, Off = 1, Full = 2 };

struct Settings {
  uint8_t focusMin = 25;     // 5..90 step 5
  uint8_t shortMin = 5;      // 1..30 step 1
  uint8_t longMin = 15;      // 5..60 step 5
  uint8_t longEvery = 4;     // 2..8
  uint8_t dailyGoal = 8;     // 1..12
  Chime chime = Chime::Soft;
  uint8_t dayEndHour = 4;    // a day ends at 04:00 local (0..6, see kMaxDayEndHour)
  uint8_t weekStart = 0;     // 0 = Sunday
  bool clock24h = false;
  uint8_t brightness = 80;   // 10..100 %
  int16_t tzOffsetMin = 0;   // fixed UTC offset in minutes (POSIX TZ string lives in services)

  // Clamp every field into its allowed range and step. Returns true if anything changed.
  bool sanitize();
};

struct Range {
  int min, max, step;
};

// The day boundary must stay well before the 9 PM wrap-up and the 11 AM tulip window.
constexpr uint8_t kMaxDayEndHour = 6;

constexpr Range kFocusRange{5, 90, 5};
constexpr Range kShortRange{1, 30, 1};
constexpr Range kLongRange{5, 60, 5};
constexpr Range kLongEveryRange{2, 8, 1};
constexpr Range kGoalRange{1, 12, 1};
constexpr Range kBrightnessRange{10, 100, 10};

// Value after one press of a stepper: dir is +1 or -1. Stays inside the range.
int stepValue(const Range& r, int value, int dir);

inline int clampToRange(const Range& r, int v) {
  if (v < r.min) v = r.min;
  if (v > r.max) v = r.max;
  v = r.min + ((v - r.min) / r.step) * r.step;
  return v;
}

inline bool Settings::sanitize() {
  Settings before = *this;
  focusMin = static_cast<uint8_t>(clampToRange(kFocusRange, focusMin));
  shortMin = static_cast<uint8_t>(clampToRange(kShortRange, shortMin));
  longMin = static_cast<uint8_t>(clampToRange(kLongRange, longMin));
  longEvery = static_cast<uint8_t>(clampToRange(kLongEveryRange, longEvery));
  dailyGoal = static_cast<uint8_t>(clampToRange(kGoalRange, dailyGoal));
  brightness = static_cast<uint8_t>(clampToRange(kBrightnessRange, brightness));
  if (static_cast<uint8_t>(chime) > 2) chime = Chime::Soft;
  if (dayEndHour > kMaxDayEndHour) dayEndHour = kMaxDayEndHour;
  if (weekStart > 6) weekStart = 0;
  if (tzOffsetMin < -12 * 60 || tzOffsetMin > 14 * 60) tzOffsetMin = 0;
  return before.focusMin != focusMin || before.shortMin != shortMin || before.longMin != longMin ||
         before.longEvery != longEvery || before.dailyGoal != dailyGoal || before.chime != chime ||
         before.dayEndHour != dayEndHour || before.weekStart != weekStart ||
         before.brightness != brightness || before.tzOffsetMin != tzOffsetMin;
}

inline int stepValue(const Range& r, int value, int dir) {
  return clampToRange(r, clampToRange(r, value) + (dir >= 0 ? r.step : -r.step));
}

}  // namespace core

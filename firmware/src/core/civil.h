// Calendar math on local time, with no dependency on <time.h> time zones.
// All times in core are "local seconds": seconds since 1970-01-01 00:00 in the
// device's local time zone (the services layer applies the offset).
#pragma once
#include <stdint.h>

namespace core {

using LocalTime = int64_t;  // local seconds since 1970-01-01 00:00
using DayNum = int32_t;     // days since 1970-01-01 (a logical day, see logicalDay)

struct Date {
  int year;
  int month;  // 1..12
  int day;    // 1..31
};

// Howard Hinnant's days_from_civil / civil_from_days.
inline DayNum daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<int>(doe) - 719468;
}

inline Date civilFromDays(DayNum z) {
  z += 719468;
  const int era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = static_cast<unsigned>(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int y = static_cast<int>(yoe) + era * 400;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  const int d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
  const int m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
  return Date{y + (m <= 2), m, d};
}

inline int64_t floorDiv(int64_t a, int64_t b) {
  int64_t q = a / b;
  if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
  return q;
}

// The day a moment belongs to, when a day ends at dayEndHour (0..23) local.
// With dayEndHour = 4, 02:30 on the 8th belongs to the 7th.
inline DayNum logicalDay(LocalTime t, int dayEndHour) {
  return static_cast<DayNum>(floorDiv(t - static_cast<int64_t>(dayEndHour) * 3600, 86400));
}

// 0 = Sunday .. 6 = Saturday
inline int weekday(DayNum d) {
  return static_cast<int>(((static_cast<int64_t>(d) % 7) + 11) % 7);  // 1970-01-01 was a Thursday
}

inline int hourOf(LocalTime t) { return static_cast<int>(floorDiv(t, 3600) % 24 + 24) % 24; }

inline LocalTime localFromCivil(int y, int mo, int d, int h = 0, int mi = 0, int s = 0) {
  return static_cast<LocalTime>(daysFromCivil(y, mo, d)) * 86400 + h * 3600 + mi * 60 + s;
}

// First day of the week containing d, for a week starting on weekStart (0 = Sunday).
inline DayNum weekStartOf(DayNum d, int weekStart) {
  return d - ((weekday(d) - weekStart + 7) % 7);
}

inline int monthKey(DayNum d) {
  Date c = civilFromDays(d);
  return c.year * 12 + (c.month - 1);
}

}  // namespace core

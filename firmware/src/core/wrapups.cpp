#include "wrapups.h"

namespace core {

DayNum monthFirstDay(int32_t key) {
  int y = static_cast<int>(floorDiv(key, 12));
  int m = static_cast<int>(key - y * 12) + 1;
  return daysFromCivil(y, m, 1);
}

DayNum monthLastDay(int32_t key) { return monthFirstDay(key + 1) - 1; }

// Seconds since the start of the logical day `d`.
static int64_t intoDay(LocalTime now, DayNum d, int dayEndHour) {
  return now - (static_cast<int64_t>(d) * 86400 + static_cast<int64_t>(dayEndHour) * 3600);
}

// True from 9 PM (local clock) until the logical day ends.
static bool isEvening(LocalTime now, DayNum d, int dayEndHour) {
  return intoDay(now, d, dayEndHour) >= static_cast<int64_t>(kEveningHour - dayEndHour) * 3600;
}

WrapupTargets wrapupTargets(LocalTime now, const Settings& s, const History& h) {
  const int deh = s.dayEndHour;
  const DayNum today = logicalDay(now, deh);
  const bool evening = isEvening(now, today, deh);
  WrapupTargets t;

  t.day = (evening || h.day(today).goalMet()) ? today : today - 1;

  const DayNum ws = weekStartOf(today, s.weekStart);
  const bool lastDayOfWeek = (today - ws) == 6;
  t.week = (lastDayOfWeek && evening) ? ws : ws - 7;

  const Date c = civilFromDays(today);
  const int32_t thisMonth = c.year * 12 + (c.month - 1);
  const bool firstEvening = c.day > 1 || evening;
  t.month = firstEvening ? thisMonth - 1 : thisMonth - 2;

  const bool nye = c.month == 12 && c.day == 31 && evening;
  t.year = nye ? c.year : c.year - 1;
  return t;
}

uint8_t dueWrapups(LocalTime now, const Settings& s, const History& h, const WrapupMarks& m) {
  const int deh = s.dayEndHour;
  const WrapupTargets t = wrapupTargets(now, s, h);
  uint8_t due = 0;
  if (t.day > m.day && h.day(t.day).plates > 0) due |= 1u << static_cast<int>(Wrapup::Day);
  if (t.week > m.week && h.range(t.week, t.week + 6, deh).plates > 0)
    due |= 1u << static_cast<int>(Wrapup::Week);
  if (t.month > m.month && h.range(monthFirstDay(t.month), monthLastDay(t.month), deh).plates > 0)
    due |= 1u << static_cast<int>(Wrapup::Month);
  if (t.year > m.year) {
    const YearTotal* y = h.year(t.year);
    if (y && y->plates > 0) due |= 1u << static_cast<int>(Wrapup::Year);
  }
  return due;
}

void markSeen(Wrapup w, LocalTime now, const Settings& s, const History& h, WrapupMarks& m) {
  const WrapupTargets t = wrapupTargets(now, s, h);
  switch (w) {
    case Wrapup::Day: if (t.day > m.day) m.day = t.day; break;
    case Wrapup::Week: if (t.week > m.week) m.week = t.week; break;
    case Wrapup::Month: if (t.month > m.month) m.month = t.month; break;
    case Wrapup::Year: if (t.year > m.year) m.year = t.year; break;
  }
}

bool clampMarks(LocalTime now, const Settings& s, const History& h, WrapupMarks& m) {
  const WrapupTargets t = wrapupTargets(now, s, h);
  const WrapupMarks before = m;
  // A mark in the future says nothing about whether the current period was
  // seen, so it goes back to just before it: the current one shows (again).
  if (m.day > t.day) m.day = t.day - 1;
  if (m.week > t.week) m.week = t.week - 7;
  if (m.month > t.month) m.month = t.month - 1;
  if (m.year > t.year) m.year = t.year - 1;
  return m.day != before.day || m.week != before.week || m.month != before.month || m.year != before.year;
}

}  // namespace core

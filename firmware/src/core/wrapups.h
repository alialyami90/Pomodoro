// When each wrap-up (day, week, month, year) shows itself on Ready.
//
// Spec: each wrap-up shows once at the end of its period, only on Ready.
//  - Day:   when the goal is met, or from 9 PM if at least one plate was made.
//  - Week:  the last evening of the week (from 9 PM).
//  - Month: the first evening of a month (from 9 PM on the 1st), for the month before.
//  - Year:  New Year's Eve (from 9 PM on Dec 31).
// If the device was off at that moment, the most recent unseen period still
// shows the next time Ready appears. Empty periods are skipped.
#pragma once
#include <stdint.h>

#include "civil.h"
#include "history.h"
#include "settings.h"

namespace core {

enum class Wrapup : uint8_t { Day = 0, Week = 1, Month = 2, Year = 3 };

constexpr int kEveningHour = 21;

// What was last shown, kept in flash with the settings.
struct WrapupMarks {
  DayNum day = INT32_MIN;      // logical day last shown
  DayNum week = INT32_MIN;     // first day of the week last shown
  int32_t month = INT32_MIN;   // year*12 + (month-1) last shown
  int32_t year = INT32_MIN;
};

// The period each wrap-up would show right now (whether or not it is due).
struct WrapupTargets {
  DayNum day;
  DayNum week;     // first day of that week
  int32_t month;   // year*12 + month-1
  int32_t year;
};

WrapupTargets wrapupTargets(LocalTime now, const Settings& s, const History& h);

// Bitmask of due wrap-ups (bit = 1 << Wrapup). Biggest should be shown first.
uint8_t dueWrapups(LocalTime now, const Settings& s, const History& h, const WrapupMarks& m);

// Mark one wrap-up as seen for its current target.
void markSeen(Wrapup w, LocalTime now, const Settings& s, const History& h, WrapupMarks& m);

// After the clock moves backwards, a mark can sit in the future and would keep
// that period's wrap-up hidden when it really comes (review F3). Pull every
// mark from the future back to just before the period that would show now, so
// that period shows (again). Returns true if any changed.
bool clampMarks(LocalTime now, const Settings& s, const History& h, WrapupMarks& m);

// First and last logical day of a month key.
DayNum monthFirstDay(int32_t key);
DayNum monthLastDay(int32_t key);

}  // namespace core

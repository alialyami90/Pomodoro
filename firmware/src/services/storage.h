// Saves settings and history to NVS (Arduino Preferences).
//
// Keys (namespace "flora"):
//   set   settings            mk    wrap-up marks
//   meta  history totals      days  day summaries     yrs  year totals
//   pYYYYMM  plates of one month (e.g. p202612)       pend  focus in progress
// Rules (review of PR 1):
//  - Writes happen only at session boundaries, day change and settings change.
//  - A blob that cannot be read (corrupt, or written by a newer firmware) is
//    copied to "b_<key>" before anything else and never silently overwritten.
//    After a TooNew blob, history saving is switched off for this boot.
#pragma once
#include <stdint.h>

#include "core/history.h"
#include "core/settings.h"
#include "core/wrapups.h"

namespace services {

struct LoadReport {
  bool anyCorrupt = false;
  bool anyTooNew = false;
  bool hadPending = false;
  core::PendingPlate pending{};
};

class Storage {
 public:
  bool begin();
  // nowMonthKey: year*12 + month-1 from the RTC, or INT32_MIN when the clock is not set.
  LoadReport load(core::Settings& s, core::WrapupMarks& m, core::History& h, int32_t nowMonthKey);

  void saveSettings(const core::Settings& s);
  void saveMarks(const core::WrapupMarks& m);
  // After a plate (finished or sketch): rewrites meta, days, years and the plate's month.
  void savePlate(const core::History& h, const core::Plate& p, int dayEndHour);
  void savePending(const core::PendingPlate& p);
  void clearPending();
  // Drop month keys older than the previous month (at day change).
  void pruneMonths(int32_t currentMonthKey);
  // Settings > Device > reset (hold 3 s): erases history, keeps settings.
  void eraseHistory();

  bool historyWritable() const { return historyWritable_; }

 private:
  bool historyWritable_ = true;
  uint8_t* buf_ = nullptr;
  size_t bufCap_ = 0;
};

}  // namespace services

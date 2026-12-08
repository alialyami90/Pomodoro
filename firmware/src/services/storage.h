// Saves settings and history to NVS (Arduino Preferences).
//
// Keys (namespace "flora"):
//   set   settings            mk    wrap-up marks
//   meta  history totals      days  day summaries     yrs  year totals
//   pYYYYMM  plates of one month (e.g. p202612)       pend  focus in progress
//   plants   per-plant counts and picker state        undat sessions saved on the unset clock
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
  // Loads the plate months named in meta (the two newest months with plates),
  // never by today's date, so a wrong clock cannot hide or delete plates (F3).
  LoadReport load(core::Settings& s, core::WrapupMarks& m, core::History& h);

  void saveSettings(const core::Settings& s);
  void saveMarks(const core::WrapupMarks& m);
  // After a plate (finished or sketch): rewrites meta, days, years and the
  // plate's month, then removes month keys the history no longer keeps.
  void savePlate(const core::History& h, const core::Plate& p, int dayEndHour);
  // After the clock is set and undated sessions are re-dated: rewrites every
  // section and the kept months.
  void saveHistory(const core::History& h, int dayEndHour);
  void savePending(const core::PendingPlate& p);
  void clearPending();
  // Settings > Device > reset (hold 3 s): erases history, keeps settings.
  void eraseHistory();

  bool historyWritable() const { return historyWritable_; }
  // True once any save failed (or NVS could not be opened) this boot.
  bool failed() const;

 private:
  void forgetMonths(const core::History& h);
  bool saveTotals(const core::History& h);
  bool saveMonth(const core::History& h, int32_t month, int dayEndHour);

  bool historyWritable_ = true;
  // Month keys known to be in flash. Normally the two kept months; after a
  // load of version-1 data it can be more, until the next plate tidies up.
  static constexpr int kMaxKnownMonths = 40;
  int32_t knownMonths_[kMaxKnownMonths];
  int knownCount_ = 0;
  uint8_t* buf_ = nullptr;
  size_t bufCap_ = 0;
};

}  // namespace services

// Plate history: everything the day, week, month and year wrap-ups need.
//
// Kept (Herbarium spec, "Data the wrap-ups need"):
//  - per-plate records for the current and the previous month,
//  - one summary per day for the last kDayCap days,
//  - one total per year, kept for good (up to kYearCap years),
//  - species found, total plates, current and longest streak.
// Everything is fixed-size so the whole thing serializes into one NVS blob.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <limits.h>

#include "civil.h"
#include "species.h"

namespace core {

// Plate flags. The byte was padding (always 0) before, so older records read
// as dated, no misprint, no paw print: no format change.
constexpr uint8_t kPlateMisprint = 1u << 0;     // inks swapped (1 in 25)
constexpr uint8_t kPlatePaw = 1u << 1;          // paw print beside the stamp (1 in 40)
constexpr uint8_t kPlateUndated = 1u << 2;      // saved before the clock was set ("date not confirmed")
constexpr uint8_t kPlateEarlierBoot = 1u << 3;  // undated, from an earlier boot: its clock offset is lost

struct Plate {
  uint32_t start;    // local seconds since 1970 (fits until 2106); while undated, the unset clock's time
  uint8_t minutes;   // focus minutes
  uint8_t species;   // 0..31
  uint8_t finished;  // 1 = finished, 0 = unfinished session (sketch)
  uint8_t flags;     // kPlate* bits
  bool undated() const { return flags & kPlateUndated; }
};

struct DaySummary {
  DayNum day;        // logical day
  uint8_t plates;    // finished plates
  uint8_t sketches;  // unfinished sketches
  uint16_t minutes;  // focus minutes of finished plates
  uint8_t goal;      // daily goal that day (so "goal met" survives goal changes)
  uint8_t _pad[3];
  bool goalMet() const { return plates >= goal && goal > 0; }
};

struct YearTotal {
  int16_t year;
  uint16_t plates;
  uint32_t minutes;
  uint16_t longestStreak;
  uint16_t _pad;
  uint16_t speciesCount[kSpeciesCap];
};

struct RangeStats {
  uint32_t plates = 0;
  uint32_t minutes = 0;
  uint16_t activeDays = 0;   // days with >= 1 finished plate
  uint16_t goalDays = 0;     // days the goal was met
  DayNum bestDay = 0;
  uint8_t bestCount = 0;
  uint16_t speciesCount[kSpeciesCap] = {};  // only for ranges inside the plate window
  uint32_t newSpeciesMask = 0;              // species first found inside the range
};

// Per-plant counts and the picker's memory (flash section Plants).
struct Collection {
  uint16_t grown[kSpeciesCap];     // finished sessions of each plant ("x41")
  uint8_t misprints[kSpeciesCap];  // misprints of each plant (> 0 = misprint found)
  PickState pick;                  // window counts and the queue of met feats/milestones
  uint8_t runCount;                // sessions in a row today with no break skipped (sweet pea)
  uint8_t _pad[2];
  DayNum runDay;                   // the day runCount belongs to
};

struct AddResult {
  bool newSpecies = false;  // first time this species was pressed
  bool newMisprint = false;  // first misprint of this species
  bool goalJustMet = false;  // this plate made today reach the goal
  uint16_t streak = 0;       // streak after this plate
};

// Flash sections. Each is saved as its own blob (see History::save).
// Plants (per-plant counts, picker state) and Undated (sessions saved before
// the clock was set) are new keys; older firmware never wrote them.
enum class Section : uint8_t { Meta = 0, Days = 1, Years = 2, Plates = 3, Pending = 4, Plants = 5, Undated = 6 };

enum class LoadStatus : uint8_t {
  Ok,
  Corrupt,  // bad CRC, wrong magic or bad size: keep the raw blob as a backup, start empty
  TooNew,   // written by a newer firmware: never overwrite it, keep it as a backup
};

// A focus session in progress, saved once when focus starts (a session
// boundary, so no per-second writes). If power is lost, the next boot turns
// it into an unfinished sketch (spec: "Power lost during focus").
struct PendingPlate {
  uint32_t start;       // local seconds
  uint8_t species;
  // Updated only at pause (a session boundary, no per-minute writes). After a resume
  // and a power loss the sketch is credited the minutes before the pause; fine,
  // since sketches never count.
  uint8_t minutesDone;
  uint8_t flags;  // kPlateUndated when the clock was unset at start (was padding, 0)
  uint8_t _pad;
};
static_assert(sizeof(PendingPlate) == 8, "PendingPlate layout is part of the flash format");

size_t savePending(const PendingPlate& p, uint8_t* out, size_t cap);
bool loadPending(const uint8_t* in, size_t len, PendingPlate& p);
Plate sketchFromPending(const PendingPlate& p);

class History {
 public:
  static constexpr uint16_t kVersion = 2;  // flash format version, see history.cpp
  // Two months of plates: 62 days x (goal max 12 + a few sketches).
  static constexpr uint16_t kPlatesPerMonthCap = 31 * 16;
  static constexpr uint16_t kPlateCap = 2 * kPlatesPerMonthCap;
  static constexpr uint16_t kDayCap = 400;
  static constexpr uint8_t kYearCap = 20;

  History() { clear(); }
  void clear();

  // Record a plate (finished or unfinished). dayEndHour sets the day boundary.
  AddResult add(const Plate& p, uint8_t goal, int dayEndHour);

  // Day summary lookup; returns a zeroed summary for days with nothing.
  DaySummary day(DayNum d) const;
  uint8_t finishedOn(DayNum d) const { return day(d).plates; }

  // Plates of one logical day, in time order. Returns the count written.
  size_t platesOn(DayNum d, int dayEndHour, Plate* out, size_t cap) const;

  // Totals over [from, to] inclusive.
  RangeStats range(DayNum from, DayNum to, int dayEndHour) const;

  // Streak as of `today`: consecutive days with >= 1 finished plate ending
  // today, or ending yesterday if today has none yet (so the streak is not
  // shown as broken before the day is over).
  uint16_t currentStreak(DayNum today) const;
  // Streak length if a plate is finished today.
  uint16_t streakIfFinishedToday(DayNum today) const;
  uint16_t longestStreak() const { return longestStreak_; }

  uint32_t finishedTotal() const { return finishedTotal_; }
  uint32_t foundMask() const { return foundMask_; }
  DayNum foundOn(Species s) const { return firstFound_[static_cast<uint8_t>(s)]; }
  uint8_t lastSpecies() const { return lastSpecies_; }
  // Last day before d with a finished session, or INT32_MIN.
  DayNum lastActiveBefore(DayNum d) const;
  uint16_t activeDays() const;  // days with a finished session, among the kept summaries

  // Plants: counts, misprints and the picker's state.
  Collection& collection() { return col_; }
  const Collection& collection() const { return col_; }
  bool misprintFound(uint8_t sp) const { return sp < kSpeciesCap && col_.misprints[sp] > 0; }
  // Session detail's "12TH FERN SO FAR": finished sessions of the plant up to
  // and including the one that started at `start` (all time, from the counts,
  // less the kept sessions after it).
  uint16_t grownUpTo(uint8_t sp, LocalTime start) const;
  // A break was skipped: the no-skip run starts again (sweet pea).
  void breakSkipped() { col_.runCount = 0; }

  // Sessions saved before the clock was set ("date not confirmed").
  size_t undatedCount() const;
  // At boot, after loading: undated sessions from before this boot lose their
  // clock offset (the unset clock restarts each boot).
  void markUndatedFromEarlierBoot();
  // The clock was just set. Sessions saved on the unset clock in this boot move
  // by realNow - unsetNow; those from an earlier boot go to the day the clock
  // was set. Day summaries, year totals, first-found days, the longest streak
  // and the date-dependent feats are worked out again. Returns how many moved.
  size_t redate(LocalTime unsetNow, LocalTime realNow, uint8_t goal, int dayEndHour);
  // After loading every section. hadPlants = the Plants section was in flash;
  // without it (flash from before the critique) the counts are rebuilt from
  // the year totals and met milestones and feats are queued.
  void finishLoad(bool hadPlants, int dayEndHour);
  const YearTotal* year(int y) const;
  size_t yearCount() const { return yearCount_; }
  const YearTotal& yearAt(size_t i) const { return years_[i]; }

  // Species most drawn in a year, or kNoSpecies.
  uint8_t mostDrawn(int y) const;

  // Flash format. Save each section to its own key; Plates is saved per month
  // (key by plateMonth()), so a new plate rewrites only its own month.
  // load() for Plates merges, so load every month key you have.
  static size_t maxBlobSize(Section s);
  static int32_t plateMonth(const Plate& p, int dayEndHour);
  size_t save(Section s, uint8_t* out, size_t cap, int32_t month = 0, int dayEndHour = 4) const;
  LoadStatus load(Section s, const uint8_t* in, size_t len);

  // Per-plate records are kept for the two newest months that hold plates
  // (normally this month and last). The window moves only when a plate lands
  // in a newer month, never because the clock moved (review F3).
  // keptMonth(0) is the newest, keptMonth(1) the one before; kNoMonth if none.
  static constexpr int32_t kNoMonth = INT32_MIN;
  int32_t keptMonth(int i) const { return keptMonths_[i]; }
  bool keepsMonth(int32_t m) const { return m != kNoMonth && (m == keptMonths_[0] || m == keptMonths_[1]); }
  // Drop plates outside the two newest months. add() calls this; call it once
  // after loading every month blob.
  void trimToTwoMonths(int dayEndHour);

 private:
  void insertPlate(const Plate& p);
  template <typename Pred>
  size_t writePlates(Section s, uint8_t* out, size_t cap, Pred keep) const;
  void applyToSummaries(const Plate& p, int sign, uint8_t goal, int dayEndHour);
  void queueMetFeats();
  void removeEmptySummaries();
  DaySummary* findDay(DayNum d);
  const DaySummary* findDay(DayNum d) const;
  DaySummary& dayFor(DayNum d, uint8_t goal);
  YearTotal& yearFor(int y);

  Plate plates_[kPlateCap];
  uint16_t plateCount_;
  DaySummary days_[kDayCap];  // sorted by day, oldest first
  uint16_t dayCount_;
  YearTotal years_[kYearCap];
  uint8_t yearCount_;
  uint32_t finishedTotal_;
  uint32_t foundMask_;
  DayNum firstFound_[kSpeciesCap];
  int32_t keptMonths_[2];
  uint16_t longestStreak_;
  uint8_t lastSpecies_;
  Collection col_;
};

uint32_t crc32(const uint8_t* data, size_t len);

}  // namespace core

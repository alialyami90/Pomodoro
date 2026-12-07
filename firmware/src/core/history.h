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

#include "civil.h"
#include "species.h"

namespace core {

struct Plate {
  uint32_t start;    // local seconds since 1970 (fits until 2106)
  uint8_t minutes;   // focus minutes
  uint8_t species;   // 0..8
  uint8_t finished;  // 1 = pressed, 0 = unfinished sketch
  uint8_t _pad;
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
  uint16_t speciesCount[kSpeciesCount];
};

struct RangeStats {
  uint32_t plates = 0;
  uint32_t minutes = 0;
  uint16_t activeDays = 0;   // days with >= 1 finished plate
  uint16_t goalDays = 0;     // days the goal was met
  DayNum bestDay = 0;
  uint8_t bestCount = 0;
  uint16_t speciesCount[kSpeciesCount] = {};  // only for ranges inside the plate window
  uint16_t newSpeciesMask = 0;                // species first found inside the range
};

struct AddResult {
  bool newSpecies = false;  // first time this species was pressed
  bool goalJustMet = false;  // this plate made today reach the goal
  uint16_t streak = 0;       // streak after this plate
};

class History {
 public:
  static constexpr uint16_t kPlateCap = 600;  // ~2 months at 10 plates/day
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
  uint16_t foundMask() const { return foundMask_; }
  DayNum foundOn(Species s) const { return firstFound_[static_cast<uint8_t>(s)]; }
  uint8_t lastSpecies() const { return lastSpecies_; }
  const YearTotal* year(int y) const;
  size_t yearCount() const { return yearCount_; }
  const YearTotal& yearAt(size_t i) const { return years_[i]; }

  // Species most drawn in a year, or kNoSpecies.
  uint8_t mostDrawn(int y) const;

  // Serialization for flash. Format: magic, version, payload, CRC32.
  static size_t serializedSize();
  size_t serialize(uint8_t* out, size_t cap) const;
  // On any failure (bad CRC, wrong version, truncated) the history is left empty.
  bool deserialize(const uint8_t* in, size_t len);

  // Remove plates older than the start of the month before `today`.
  void prune(DayNum today);

 private:
  bool fail();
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
  uint16_t foundMask_;
  DayNum firstFound_[kSpeciesCount];
  uint16_t longestStreak_;
  uint8_t lastSpecies_;
};

uint32_t crc32(const uint8_t* data, size_t len);

}  // namespace core

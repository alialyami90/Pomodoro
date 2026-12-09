#include "history.h"

#include <string.h>

namespace core {


uint32_t crc32(const uint8_t* data, size_t len) {
  uint32_t c = 0xFFFFFFFFu;
  for (size_t i = 0; i < len; ++i) {
    c ^= data[i];
    for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  }
  return ~c;
}

void History::clear() {
  memset(plates_, 0, sizeof(plates_));
  memset(days_, 0, sizeof(days_));
  memset(years_, 0, sizeof(years_));
  plateCount_ = 0;
  dayCount_ = 0;
  yearCount_ = 0;
  finishedTotal_ = 0;
  foundMask_ = 0;
  for (auto& f : firstFound_) f = 0;
  longestStreak_ = 0;
  lastSpecies_ = kNoSpecies;
  keptMonths_[0] = keptMonths_[1] = kNoMonth;
  memset(&col_, 0, sizeof(col_));
  col_.runDay = INT32_MIN;
}

const DaySummary* History::findDay(DayNum d) const {
  // Binary search over the sorted array.
  int lo = 0, hi = static_cast<int>(dayCount_) - 1;
  while (lo <= hi) {
    int mid = (lo + hi) / 2;
    if (days_[mid].day == d) return &days_[mid];
    if (days_[mid].day < d) lo = mid + 1;
    else hi = mid - 1;
  }
  return nullptr;
}

DaySummary* History::findDay(DayNum d) {
  return const_cast<DaySummary*>(static_cast<const History*>(this)->findDay(d));
}

DaySummary History::day(DayNum d) const {
  const DaySummary* s = findDay(d);
  if (s) return *s;
  DaySummary z{};
  z.day = d;
  return z;
}

DaySummary& History::dayFor(DayNum d, uint8_t goal) {
  if (DaySummary* s = findDay(d)) return *s;
  // Find insert position (usually the end).
  uint16_t pos = dayCount_;
  while (pos > 0 && days_[pos - 1].day > d) --pos;
  if (dayCount_ == kDayCap) {
    // Drop the oldest day.
    if (pos == 0) {
      // Older than everything we keep; overwrite the oldest slot.
      days_[0] = DaySummary{};
      days_[0].day = d;
      days_[0].goal = goal;
      return days_[0];
    }
    memmove(&days_[0], &days_[1], sizeof(DaySummary) * (dayCount_ - 1));
    --dayCount_;
    --pos;
  }
  memmove(&days_[pos + 1], &days_[pos], sizeof(DaySummary) * (dayCount_ - pos));
  days_[pos] = DaySummary{};
  days_[pos].day = d;
  days_[pos].goal = goal;
  ++dayCount_;
  return days_[pos];
}

YearTotal& History::yearFor(int y) {
  for (uint8_t i = 0; i < yearCount_; ++i)
    if (years_[i].year == y) return years_[i];
  if (yearCount_ == kYearCap) {
    memmove(&years_[0], &years_[1], sizeof(YearTotal) * (kYearCap - 1));
    --yearCount_;
  }
  YearTotal& t = years_[yearCount_++];
  memset(&t, 0, sizeof(t));
  t.year = static_cast<int16_t>(y);
  return t;
}

const YearTotal* History::year(int y) const {
  for (uint8_t i = 0; i < yearCount_; ++i)
    if (years_[i].year == y) return &years_[i];
  return nullptr;
}

uint8_t History::mostDrawn(int y) const {
  const YearTotal* t = year(y);
  if (!t) return kNoSpecies;
  uint8_t best = kNoSpecies;
  uint16_t bestN = 0;
  for (uint8_t i = 0; i < kSpeciesCount; ++i)
    if (t->speciesCount[i] > bestN) {
      bestN = t->speciesCount[i];
      best = i;
    }
  return best;
}

uint16_t History::currentStreak(DayNum today) const {
  DayNum d = today;
  if (finishedOn(d) == 0) --d;
  uint16_t n = 0;
  while (finishedOn(d) > 0) {
    ++n;
    --d;
  }
  return n;
}

uint16_t History::streakIfFinishedToday(DayNum today) const {
  if (finishedOn(today) > 0) return currentStreak(today);
  return static_cast<uint16_t>(currentStreak(today - 1) + 1);
}

AddResult History::add(const Plate& p, uint8_t goal, int dayEndHour) {
  AddResult r;
  const DayNum d = logicalDay(p.start, dayEndHour);
  const bool dated = !p.undated();
  // Read before this plate lands: the comeback feat looks at the gap before it.
  const DayNum prevActive = lastActiveBefore(d);
  const bool firstToday = finishedOn(d) == 0;

  insertPlate(p);
  trimToTwoMonths(dayEndHour);

  // An undated session on a day the full table no longer holds leaves the
  // summaries alone rather than push out a real day (review of PR 22).
  const bool skipSummaries = !dated && dayCount_ == kDayCap && !findDay(d);
  DaySummary scratch{};
  DaySummary& s = skipSummaries ? scratch : dayFor(d, goal);
  // The last species counts sketches too, so the screen never shows the same
  // species twice in a row (decided in review of PR 1).
  if (p.species < kSpeciesCount) lastSpecies_ = p.species;
  if (!p.finished) {
    if (s.sketches < 255) ++s.sketches;
    col_.runCount = 0;  // an unfinished session breaks the run
    r.streak = currentStreak(d);
    return r;
  }

  const bool wasMet = s.goalMet();
  if (s.plates < 255) ++s.plates;
  s.minutes = static_cast<uint16_t>(s.minutes + p.minutes);
  s.goal = goal;
  r.goalJustMet = !wasMet && s.goalMet();

  ++finishedTotal_;
  const uint8_t sp = p.species < kSpeciesCount ? p.species : 0;
  if (!((foundMask_ >> sp) & 1u)) {
    foundMask_ |= 1u << sp;
    firstFound_[sp] = d;
    r.newSpecies = true;
    queueRemove(col_.pick, sp);
    col_.pick.windowCount[sp] = 0;
  }
  if (col_.grown[sp] < 0xFFFF) ++col_.grown[sp];
  if (p.flags & kPlateMisprint) {
    r.newMisprint = col_.misprints[sp] == 0;
    if (col_.misprints[sp] < 255) ++col_.misprints[sp];
  }

  r.streak = currentStreak(d);
  // While undated the streak does not advance (spec "Clock never set").
  if (dated && r.streak > longestStreak_) longestStreak_ = r.streak;

  const int y = civilFromDays(d).year;
  YearTotal scratchYear{};
  YearTotal& t = skipSummaries ? scratchYear : yearFor(y);
  ++t.plates;
  t.minutes += p.minutes;
  ++t.speciesCount[sp];
  if (dated) {
    // Longest streak within this year (counted from the year's first day).
    uint16_t ys = 0;
    for (DayNum k = d; finishedOn(k) > 0 && civilFromDays(k).year == y; --k) ++ys;
    if (ys > t.longestStreak) t.longestStreak = ys;
  }

  // Milestones and feats met by this session wait in the queue for the next
  // sessions, oldest first (spec "Picking rules", step 1).
  if (col_.runDay != d) {
    col_.runDay = d;
    col_.runCount = 0;
  }
  if (col_.runCount < 255) ++col_.runCount;
  for (uint8_t k = 0; k < kSpeciesCount; ++k) {
    if ((foundMask_ >> k) & 1u) continue;
    const PlantRule& rule = plantRule(k);
    bool met = false;
    switch (rule.rule) {
      case Rule::TotalPlates: met = finishedTotal_ >= rule.value; break;
      case Rule::StreakDays: met = dated && r.streak >= rule.value; break;
      case Rule::NoSkipRun: met = col_.runCount >= rule.value; break;
      case Rule::ComebackDays:
        met = dated && firstToday && prevActive != INT32_MIN && d - prevActive - 1 >= static_cast<DayNum>(rule.value);
        break;
      case Rule::LongFocus: met = p.minutes >= rule.value; break;
      case Rule::GoalDay: met = dated && r.goalJustMet; break;
      case Rule::DaysTotal: met = dated && activeDays() >= rule.value; break;
      default: break;
    }
    if (met) queuePush(col_.pick, k);
  }
  return r;
}

DayNum History::lastActiveBefore(DayNum d) const {
  for (int i = static_cast<int>(dayCount_) - 1; i >= 0; --i)
    if (days_[i].day < d && days_[i].plates > 0) return days_[i].day;
  return INT32_MIN;
}

uint16_t History::activeDays() const {
  uint16_t n = 0;
  for (uint16_t i = 0; i < dayCount_; ++i) n += days_[i].plates > 0;
  return n;
}

// Met milestones and feats that can be read from the summaries (used after
// re-dating and when the Plants section is rebuilt). The comeback, no-skip
// and long-focus feats are events and are only seen as they happen.
void History::queueMetFeats() {
  bool goalDay = false;
  for (uint16_t i = 0; i < dayCount_; ++i) goalDay |= days_[i].goalMet();
  for (uint8_t k = 0; k < kSpeciesCount; ++k) {
    if ((foundMask_ >> k) & 1u) continue;
    const PlantRule& rule = plantRule(k);
    bool met = false;
    switch (rule.rule) {
      case Rule::TotalPlates: met = finishedTotal_ >= rule.value; break;
      case Rule::StreakDays: met = longestStreak_ >= rule.value; break;
      case Rule::GoalDay: met = goalDay; break;
      case Rule::DaysTotal: met = activeDays() >= rule.value; break;
      default: break;
    }
    if (met) queuePush(col_.pick, k);
  }
}

size_t History::undatedCount() const {
  size_t n = 0;
  for (uint16_t i = 0; i < plateCount_; ++i) n += plates_[i].undated();
  return n;
}

void History::markUndatedFromEarlierBoot() {
  for (uint16_t i = 0; i < plateCount_; ++i)
    if (plates_[i].undated()) plates_[i].flags |= kPlateEarlierBoot;
}

// Add (sign +1) or take away (sign -1) one plate's share of its day summary
// and year total.
void History::applyToSummaries(const Plate& p, int sign, uint8_t goal, int dayEndHour) {
  const DayNum d = logicalDay(p.start, dayEndHour);
  const uint8_t sp = p.species < kSpeciesCount ? p.species : 0;
  const int y = civilFromDays(d).year;
  if (sign < 0) {
    // Take away only from what is there: never create a day to subtract from
    // (review of PR 22), and never go below zero.
    DaySummary* s = findDay(d);
    if (!s) return;
    if (!p.finished) {
      if (s->sketches) --s->sketches;
      return;
    }
    if (s->plates) --s->plates;
    s->minutes = static_cast<uint16_t>(s->minutes > p.minutes ? s->minutes - p.minutes : 0);
    for (uint8_t i = 0; i < yearCount_; ++i) {
      YearTotal& t = years_[i];
      if (t.year != y) continue;
      if (t.plates) --t.plates;
      t.minutes = t.minutes > p.minutes ? t.minutes - p.minutes : 0;
      if (t.speciesCount[sp]) --t.speciesCount[sp];
    }
    return;
  }
  DaySummary& s = dayFor(d, goal);
  if (!p.finished) {
    if (s.sketches < 255) ++s.sketches;
    return;
  }
  if (s.plates < 255) ++s.plates;
  s.minutes = static_cast<uint16_t>(s.minutes + p.minutes);
  YearTotal& t = yearFor(y);
  ++t.plates;
  t.minutes += p.minutes;
  ++t.speciesCount[sp];
}

void History::removeEmptySummaries() {
  uint16_t keep = 0;
  for (uint16_t i = 0; i < dayCount_; ++i)
    if (days_[i].plates || days_[i].sketches) days_[keep++] = days_[i];
  dayCount_ = keep;
  uint8_t ky = 0;
  for (uint8_t i = 0; i < yearCount_; ++i)
    if (years_[i].plates) years_[ky++] = years_[i];
  yearCount_ = ky;
}

size_t History::redate(LocalTime unsetNow, LocalTime realNow, uint8_t goal, int dayEndHour) {
  const size_t n = undatedCount();
  if (n == 0) return 0;
  const LocalTime shift = realNow - unsetNow;
  // Sessions from earlier boots go to the clock-set day, in their old order,
  // one second apart and ending just before now.
  size_t earlier = 0;
  for (uint16_t i = 0; i < plateCount_; ++i)
    if (plates_[i].undated() && (plates_[i].flags & kPlateEarlierBoot)) ++earlier;
  // All removals first, then drop the emptied days, then all additions, so a
  // full day table never pushes out a day that is still being emptied.
  for (uint16_t i = 0; i < plateCount_; ++i)
    if (plates_[i].undated()) applyToSummaries(plates_[i], -1, goal, dayEndHour);
  removeEmptySummaries();
  size_t k = 0;
  for (uint16_t i = 0; i < plateCount_; ++i) {
    Plate& p = plates_[i];
    if (!p.undated()) continue;
    const DayNum oldDay = logicalDay(p.start, dayEndHour);
    LocalTime t;
    if (p.flags & kPlateEarlierBoot) t = realNow - static_cast<LocalTime>(earlier - k++);
    else t = p.start + shift;
    if (t > realNow) t = realNow;
    p.start = static_cast<uint32_t>(t);
    p.flags = static_cast<uint8_t>(p.flags & ~(kPlateUndated | kPlateEarlierBoot));
    applyToSummaries(p, +1, goal, dayEndHour);
    const uint8_t sp = p.species < kSpeciesCount ? p.species : 0;
    if (p.finished && firstFound_[sp] == oldDay) firstFound_[sp] = logicalDay(p.start, dayEndHour);
  }
  // Keep plates_ sorted by start (insertion sort: few plates moved).
  for (uint16_t i = 1; i < plateCount_; ++i)
    for (uint16_t j = i; j > 0 && plates_[j].start < plates_[j - 1].start; --j) {
      const Plate x = plates_[j];
      plates_[j] = plates_[j - 1];
      plates_[j - 1] = x;
    }
  for (uint16_t i = 0; i < dayCount_; ++i)
    if (days_[i].plates) days_[i].goal = days_[i].goal ? days_[i].goal : goal;
  removeEmptySummaries();
  trimToTwoMonths(dayEndHour);
  // The streak and the date-dependent feats are worked out again. Undated
  // sessions never raised a longest streak, so re-dating can only raise
  // them: the stored values (which may be older than the kept days) stay.
  for (uint16_t i = 0; i < dayCount_; ++i) {
    if (!days_[i].plates) continue;
    uint16_t run = 0;
    for (DayNum d = days_[i].day; finishedOn(d) > 0; --d) ++run;
    if (run > longestStreak_) longestStreak_ = run;
  }
  for (uint8_t i = 0; i < yearCount_; ++i) {
    YearTotal& t = years_[i];
    for (uint16_t j = 0; j < dayCount_; ++j) {
      if (!days_[j].plates || civilFromDays(days_[j].day).year != t.year) continue;
      uint16_t run = 0;
      for (DayNum d = days_[j].day; finishedOn(d) > 0 && civilFromDays(d).year == t.year; --d) ++run;
      if (run > t.longestStreak) t.longestStreak = run;
    }
  }
  queueMetFeats();
  return n;
}

void History::finishLoad(bool hadPlants, int dayEndHour) {
  trimToTwoMonths(dayEndHour);
  if (hadPlants) return;
  // Flash from before the critique: rebuild the counts from the year totals.
  memset(&col_, 0, sizeof(col_));
  col_.runDay = INT32_MIN;
  for (uint8_t i = 0; i < yearCount_; ++i)
    for (uint8_t sp = 0; sp < kSpeciesCount; ++sp) {
      const uint32_t g = col_.grown[sp] + years_[i].speciesCount[sp];
      col_.grown[sp] = static_cast<uint16_t>(g > 0xFFFF ? 0xFFFF : g);
    }
  queueMetFeats();
}

uint16_t History::grownUpTo(uint8_t sp, LocalTime start) const {
  if (sp >= kSpeciesCap) return 0;
  uint32_t later = 0;
  for (uint16_t i = 0; i < plateCount_; ++i)
    if (plates_[i].finished && plates_[i].species == sp && static_cast<LocalTime>(plates_[i].start) > start) ++later;
  const uint32_t all = col_.grown[sp];
  return static_cast<uint16_t>(all > later ? all - later : 0);
}

size_t History::platesOn(DayNum d, int dayEndHour, Plate* out, size_t cap) const {
  size_t n = 0;
  for (uint16_t i = 0; i < plateCount_ && n < cap; ++i)
    if (logicalDay(plates_[i].start, dayEndHour) == d) out[n++] = plates_[i];
  return n;
}

RangeStats History::range(DayNum from, DayNum to, int dayEndHour) const {
  RangeStats r;
  for (uint16_t i = 0; i < dayCount_; ++i) {
    const DaySummary& s = days_[i];
    if (s.day < from || s.day > to) continue;
    r.plates += s.plates;
    r.minutes += s.minutes;
    if (s.plates > 0) ++r.activeDays;
    if (s.goalMet()) ++r.goalDays;
    if (s.plates > r.bestCount) {
      r.bestCount = s.plates;
      r.bestDay = s.day;
    }
  }
  for (uint16_t i = 0; i < plateCount_; ++i) {
    const Plate& p = plates_[i];
    if (!p.finished) continue;
    DayNum d = logicalDay(p.start, dayEndHour);
    if (d >= from && d <= to && p.species < kSpeciesCount) ++r.speciesCount[p.species];
  }
  for (uint8_t sp = 0; sp < kSpeciesCount; ++sp)
    if (((foundMask_ >> sp) & 1u) && firstFound_[sp] >= from && firstFound_[sp] <= to)
      r.newSpeciesMask |= 1u << sp;
  return r;
}

void History::trimToTwoMonths(int dayEndHour) {
  // plates_ is sorted by start time, so months only go up along the array.
  int32_t newest = kNoMonth, second = kNoMonth;
  // Undated sessions (unset clock) take no part: their months are not real,
  // and they are kept until the clock is set and they are re-dated.
  for (int i = static_cast<int>(plateCount_) - 1; i >= 0; --i) {
    if (plates_[i].undated()) continue;
    const int32_t m = plateMonth(plates_[i], dayEndHour);
    if (newest == kNoMonth) newest = m;
    else if (m != newest) {
      second = m;
      break;
    }
  }
  keptMonths_[0] = newest;
  keptMonths_[1] = second;
  uint16_t keep = 0;
  for (uint16_t i = 0; i < plateCount_; ++i)
    if (plates_[i].undated() || keepsMonth(plateMonth(plates_[i], dayEndHour))) plates_[keep++] = plates_[i];
  plateCount_ = keep;
}

// ---- serialization --------------------------------------------------------
//
// Each section is its own small blob so a save rewrites only what changed and
// stays well under the NVS page size:
//   header  magic u32 ('H','R','B',section), version u16, count u16
//   payload count records (raw structs, sizes pinned by static_assert)
//   crc32   over header + payload
// Version rule: bump kVersion when any record layout changes, and add a
// migration from the old layout in loadSection(). Never drop old versions.

static_assert(sizeof(Plate) == 8, "Plate layout is part of the flash format; bump kVersion");
static_assert(sizeof(DaySummary) == 12, "DaySummary layout is part of the flash format; bump kVersion");
static_assert(sizeof(YearTotal) == 76, "YearTotal layout is part of the flash format; bump kVersion");
// Plants (section 5, new with the critique): one Collection record.
static_assert(sizeof(Collection) == 148, "Collection layout is part of the flash format; bump kVersion");

namespace {
constexpr size_t kHeader = 4 + 2 + 2;
constexpr size_t kCrc = 4;

uint32_t magicFor(Section s) { return 0x00425248u | (static_cast<uint32_t>('0' + static_cast<int>(s)) << 24); }

// Version 2 (review F30): room for 32 species, and the two plate months kept
// in flash (review F3).
struct MetaV2 {
  uint32_t finishedTotal;
  uint32_t foundMask;
  uint16_t longestStreak;
  uint8_t lastSpecies;
  uint8_t _pad;
  int32_t keptMonths[2];  // newest first; INT32_MIN = none
  DayNum firstFound[kSpeciesCap];
};
static_assert(sizeof(MetaV2) == 148, "MetaV2 layout is part of the flash format; bump kVersion");

// Version 1 layouts (firmware of 2026-12-07/08, 9 species). Read only, for migration.
constexpr uint8_t kV1Species = 9;
struct MetaV1 {
  uint32_t finishedTotal;
  uint16_t foundMask;
  uint16_t longestStreak;
  DayNum firstFound[kV1Species];
  uint8_t lastSpecies;
  uint8_t _pad[3];
};
static_assert(sizeof(MetaV1) == 48, "MetaV1 is a frozen flash layout");
struct YearTotalV1 {
  int16_t year;
  uint16_t plates;
  uint32_t minutes;
  uint16_t longestStreak;
  uint16_t speciesCount[kV1Species];
};
static_assert(sizeof(YearTotalV1) == 28, "YearTotalV1 is a frozen flash layout");

size_t writeBlob(Section s, const void* payload, size_t recSize, uint16_t count, uint8_t* out, size_t cap) {
  const size_t n = kHeader + recSize * count + kCrc;
  if (n > cap) return 0;
  const uint32_t magic = magicFor(s);
  memcpy(out, &magic, 4);
  memcpy(out + 4, &History::kVersion, 2);
  memcpy(out + 6, &count, 2);
  if (count && payload != out + kHeader) memcpy(out + kHeader, payload, recSize * count);
  const uint32_t c = crc32(out, n - kCrc);
  memcpy(out + n - kCrc, &c, 4);
  return n;
}
}  // namespace

size_t History::maxBlobSize(Section s) {
  switch (s) {
    case Section::Meta: return kHeader + sizeof(MetaV2) + kCrc;
    case Section::Days: return kHeader + sizeof(DaySummary) * kDayCap + kCrc;
    case Section::Years: return kHeader + sizeof(YearTotal) * kYearCap + kCrc;
    case Section::Plates: return kHeader + sizeof(Plate) * kPlatesPerMonthCap + kCrc;
    case Section::Pending: return kHeader + sizeof(PendingPlate) + kCrc;
    case Section::Plants: return kHeader + sizeof(Collection) + kCrc;
    case Section::Undated: return kHeader + sizeof(Plate) * kPlatesPerMonthCap + kCrc;
  }
  return 0;
}

int32_t History::plateMonth(const Plate& p, int dayEndHour) {
  return monthKey(logicalDay(p.start, dayEndHour));
}

template <typename Pred>
size_t History::writePlates(Section s, uint8_t* out, size_t cap, Pred keep) const {
  uint16_t count = 0;
  for (uint16_t i = 0; i < plateCount_; ++i) count += keep(plates_[i]) ? 1 : 0;
  uint16_t skip = count > kPlatesPerMonthCap ? static_cast<uint16_t>(count - kPlatesPerMonthCap) : 0;
  count = static_cast<uint16_t>(count - skip);
  const size_t n = kHeader + sizeof(Plate) * count + kCrc;
  if (n > cap) return 0;
  uint16_t w = 0;
  for (uint16_t i = 0; i < plateCount_ && w < count; ++i) {
    if (!keep(plates_[i])) continue;
    if (skip) {
      --skip;
      continue;
    }
    memcpy(out + kHeader + sizeof(Plate) * w++, &plates_[i], sizeof(Plate));
  }
  return writeBlob(s, out + kHeader, sizeof(Plate), count, out, cap);
}

size_t History::save(Section s, uint8_t* out, size_t cap, int32_t month, int dayEndHour) const {
  switch (s) {
    case Section::Meta: {
      MetaV2 m;
      memset(&m, 0, sizeof(m));
      m.finishedTotal = finishedTotal_;
      m.foundMask = foundMask_;
      m.longestStreak = longestStreak_;
      m.keptMonths[0] = keptMonths_[0];
      m.keptMonths[1] = keptMonths_[1];
      memcpy(m.firstFound, firstFound_, sizeof(firstFound_));
      m.lastSpecies = lastSpecies_;
      return writeBlob(s, &m, sizeof(m), 1, out, cap);
    }
    case Section::Days: return writeBlob(s, days_, sizeof(DaySummary), dayCount_, out, cap);
    case Section::Years: return writeBlob(s, years_, sizeof(YearTotal), yearCount_, out, cap);
    case Section::Plates: {
      // Dated plates of one month (undated ones have their own section). The
      // newest kPlatesPerMonthCap if there are more.
      return writePlates(s, out, cap, [&](const Plate& p) { return !p.undated() && plateMonth(p, dayEndHour) == month; });
    }
    case Section::Undated:
      return writePlates(s, out, cap, [](const Plate& p) { return p.undated(); });
    case Section::Plants: return writeBlob(s, &col_, sizeof(col_), 1, out, cap);
    case Section::Pending:
      break;  // use savePending()
  }
  return 0;
}

LoadStatus History::load(Section s, const uint8_t* in, size_t len) {
  if (len < kHeader + kCrc) return LoadStatus::Corrupt;
  uint32_t magic, stored;
  uint16_t ver, count;
  memcpy(&magic, in, 4);
  memcpy(&ver, in + 4, 2);
  memcpy(&count, in + 6, 2);
  memcpy(&stored, in + len - kCrc, 4);
  if (magic != magicFor(s) || crc32(in, len - kCrc) != stored) return LoadStatus::Corrupt;
  if (ver > kVersion) return LoadStatus::TooNew;
  if (ver == 0) return LoadStatus::Corrupt;
  // Older versions are migrated here. Days, Plates and Pending have not changed
  // since version 1; Meta and Years grew in version 2 (32 species).
  const uint8_t* p = in + kHeader;
  const size_t payload = len - kHeader - kCrc;
  switch (s) {
    case Section::Meta: {
      if (count != 1) return LoadStatus::Corrupt;
      if (ver == 1) {
        if (payload != sizeof(MetaV1)) return LoadStatus::Corrupt;
        MetaV1 m;
        memcpy(&m, p, sizeof(m));
        finishedTotal_ = m.finishedTotal;
        foundMask_ = m.foundMask;
        longestStreak_ = m.longestStreak;
        for (auto& f : firstFound_) f = 0;
        memcpy(firstFound_, m.firstFound, sizeof(m.firstFound));
        lastSpecies_ = m.lastSpecies;
        // Version 1 did not record which months are in flash: the loader
        // looks for them (Storage::load) and trimToTwoMonths() sets these.
        keptMonths_[0] = keptMonths_[1] = kNoMonth;
        return LoadStatus::Ok;
      }
      if (payload != sizeof(MetaV2)) return LoadStatus::Corrupt;
      MetaV2 m;
      memcpy(&m, p, sizeof(m));
      finishedTotal_ = m.finishedTotal;
      foundMask_ = m.foundMask;
      longestStreak_ = m.longestStreak;
      memcpy(firstFound_, m.firstFound, sizeof(firstFound_));
      lastSpecies_ = m.lastSpecies;
      keptMonths_[0] = m.keptMonths[0];
      keptMonths_[1] = m.keptMonths[1];
      return LoadStatus::Ok;
    }
    case Section::Days:
      if (count > kDayCap || payload != sizeof(DaySummary) * count) return LoadStatus::Corrupt;
      memcpy(days_, p, payload);
      dayCount_ = count;
      return LoadStatus::Ok;
    case Section::Years:
      if (count > kYearCap) return LoadStatus::Corrupt;
      if (ver == 1) {
        if (payload != sizeof(YearTotalV1) * count) return LoadStatus::Corrupt;
        memset(years_, 0, sizeof(years_));
        for (uint16_t i = 0; i < count; ++i) {
          YearTotalV1 o;
          memcpy(&o, p + i * sizeof(o), sizeof(o));
          YearTotal& t = years_[i];
          t.year = o.year;
          t.plates = o.plates;
          t.minutes = o.minutes;
          t.longestStreak = o.longestStreak;
          memcpy(t.speciesCount, o.speciesCount, sizeof(o.speciesCount));
        }
        yearCount_ = static_cast<uint8_t>(count);
        return LoadStatus::Ok;
      }
      if (payload != sizeof(YearTotal) * count) return LoadStatus::Corrupt;
      memcpy(years_, p, payload);
      yearCount_ = static_cast<uint8_t>(count);
      return LoadStatus::Ok;
    case Section::Plants:
      if (count != 1 || payload != sizeof(Collection)) return LoadStatus::Corrupt;
      memcpy(&col_, p, sizeof(col_));
      if (col_.pick.queueLen > kQueueCap) col_.pick.queueLen = 0;
      return LoadStatus::Ok;
    case Section::Undated:
    case Section::Plates: {
      if (count > kPlatesPerMonthCap || payload != sizeof(Plate) * count) return LoadStatus::Corrupt;
      // Merge into the sorted list (months may load in any order).
      for (uint16_t i = 0; i < count; ++i) {
        Plate pl;
        memcpy(&pl, p + i * sizeof(Plate), sizeof(Plate));
        // The key decides: month keys hold dated plates, "undat" undated ones.
        if (s == Section::Undated) pl.flags |= kPlateUndated;
        else pl.flags = static_cast<uint8_t>(pl.flags & ~(kPlateUndated | kPlateEarlierBoot));
        insertPlate(pl);
      }
      return LoadStatus::Ok;
    }
    case Section::Pending:
      break;  // use loadPending()
  }
  return LoadStatus::Corrupt;
}

void History::insertPlate(const Plate& p) {
  if (plateCount_ == kPlateCap) {
    memmove(&plates_[0], &plates_[1], sizeof(Plate) * (kPlateCap - 1));
    --plateCount_;
  }
  uint16_t pos = plateCount_;
  while (pos > 0 && plates_[pos - 1].start > p.start) --pos;
  memmove(&plates_[pos + 1], &plates_[pos], sizeof(Plate) * (plateCount_ - pos));
  plates_[pos] = p;
  ++plateCount_;
}

// ---- pending plate (power lost during focus) --------------------------------

size_t savePending(const PendingPlate& p, uint8_t* out, size_t cap) {
  return writeBlob(Section::Pending, &p, sizeof(p), 1, out, cap);
}

bool loadPending(const uint8_t* in, size_t len, PendingPlate& p) {
  if (len != kHeader + sizeof(PendingPlate) + kCrc) return false;
  uint32_t magic, stored;
  memcpy(&magic, in, 4);
  memcpy(&stored, in + len - kCrc, 4);
  if (magic != magicFor(Section::Pending) || crc32(in, len - kCrc) != stored) return false;
  memcpy(&p, in + kHeader, sizeof(p));
  return true;
}

Plate sketchFromPending(const PendingPlate& p) {
  Plate s{};
  s.start = p.start;
  s.minutes = p.minutesDone;
  s.species = p.species;
  s.finished = 0;
  // Read at boot, so an undated pending session is from an earlier boot.
  if (p.flags & kPlateUndated) s.flags = kPlateUndated | kPlateEarlierBoot;
  return s;
}

}  // namespace core

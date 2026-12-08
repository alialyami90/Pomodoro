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

  insertPlate(p);
  trimToTwoMonths(dayEndHour);

  DaySummary& s = dayFor(d, goal);
  // The last species counts sketches too, so the screen never shows the same
  // species twice in a row (decided in review of PR 1).
  if (p.species < kSpeciesCount) lastSpecies_ = p.species;
  if (!p.finished) {
    if (s.sketches < 255) ++s.sketches;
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
  }

  r.streak = currentStreak(d);
  if (r.streak > longestStreak_) longestStreak_ = r.streak;

  const int y = civilFromDays(d).year;
  YearTotal& t = yearFor(y);
  ++t.plates;
  t.minutes += p.minutes;
  ++t.speciesCount[sp];
  // Longest streak within this year (counted from the year's first day).
  uint16_t ys = 0;
  for (DayNum k = d; finishedOn(k) > 0 && civilFromDays(k).year == y; --k) ++ys;
  if (ys > t.longestStreak) t.longestStreak = ys;
  return r;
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
  for (int i = static_cast<int>(plateCount_) - 1; i >= 0; --i) {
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
    if (keepsMonth(plateMonth(plates_[i], dayEndHour))) plates_[keep++] = plates_[i];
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
  if (count) memcpy(out + kHeader, payload, recSize * count);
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
  }
  return 0;
}

int32_t History::plateMonth(const Plate& p, int dayEndHour) {
  return monthKey(logicalDay(p.start, dayEndHour));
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
      // Plates of one month are contiguous because plates_ is sorted by time.
      uint16_t first = 0, count = 0;
      for (uint16_t i = 0; i < plateCount_; ++i) {
        if (plateMonth(plates_[i], dayEndHour) != month) continue;
        if (count == 0) first = i;
        ++count;
      }
      if (count > kPlatesPerMonthCap) {
        first = static_cast<uint16_t>(first + count - kPlatesPerMonthCap);
        count = kPlatesPerMonthCap;
      }
      return writeBlob(s, plates_ + first, sizeof(Plate), count, out, cap);
    }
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
    case Section::Plates: {
      if (count > kPlatesPerMonthCap || payload != sizeof(Plate) * count) return LoadStatus::Corrupt;
      // Merge into the sorted list (months may load in any order).
      for (uint16_t i = 0; i < count; ++i) {
        Plate pl;
        memcpy(&pl, p + i * sizeof(Plate), sizeof(Plate));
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
  return s;
}

}  // namespace core

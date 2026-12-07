#include "history.h"

#include <string.h>

namespace core {

static constexpr uint32_t kMagic = 0x48524231;  // "HRB1"
static constexpr uint16_t kVersion = 1;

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

  // Keep the plate list; drop the oldest if full.
  if (plateCount_ == kPlateCap) {
    memmove(&plates_[0], &plates_[1], sizeof(Plate) * (kPlateCap - 1));
    --plateCount_;
  }
  uint16_t pos = plateCount_;
  while (pos > 0 && plates_[pos - 1].start > p.start) --pos;
  memmove(&plates_[pos + 1], &plates_[pos], sizeof(Plate) * (plateCount_ - pos));
  plates_[pos] = p;
  ++plateCount_;

  DaySummary& s = dayFor(d, goal);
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
    foundMask_ = static_cast<uint16_t>(foundMask_ | (1u << sp));
    firstFound_[sp] = d;
    r.newSpecies = true;
  }
  lastSpecies_ = sp;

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
      r.newSpeciesMask = static_cast<uint16_t>(r.newSpeciesMask | (1u << sp));
  return r;
}

void History::prune(DayNum today) {
  Date t = civilFromDays(today);
  int y = t.year, m = t.month - 1;
  if (m == 0) {
    m = 12;
    --y;
  }
  const LocalTime cutoff = static_cast<LocalTime>(daysFromCivil(y, m, 1)) * 86400;
  uint16_t keep = 0;
  for (uint16_t i = 0; i < plateCount_; ++i)
    if (static_cast<LocalTime>(plates_[i].start) >= cutoff) plates_[keep++] = plates_[i];
  plateCount_ = keep;
}

// ---- serialization --------------------------------------------------------

namespace {
struct Writer {
  uint8_t* p;
  size_t cap, n = 0;
  bool ok = true;
  void put(const void* src, size_t len) {
    if (n + len > cap) {
      ok = false;
      return;
    }
    memcpy(p + n, src, len);
    n += len;
  }
  template <typename T> void v(const T& x) { put(&x, sizeof(T)); }
};
struct Reader {
  const uint8_t* p;
  size_t len, n = 0;
  bool ok = true;
  void get(void* dst, size_t l) {
    if (n + l > len) {
      ok = false;
      return;
    }
    memcpy(dst, p + n, l);
    n += l;
  }
  template <typename T> void v(T& x) { get(&x, sizeof(T)); }
};
}  // namespace

size_t History::serializedSize() {
  return sizeof(uint32_t) + sizeof(uint16_t) +            // magic, version
         sizeof(uint16_t) + sizeof(Plate) * kPlateCap +   // plates (full array)
         sizeof(uint16_t) + sizeof(DaySummary) * kDayCap + sizeof(uint8_t) +
         sizeof(YearTotal) * kYearCap + sizeof(uint32_t) + sizeof(uint16_t) +
         sizeof(DayNum) * kSpeciesCount + sizeof(uint16_t) + sizeof(uint8_t) +
         sizeof(uint32_t);  // crc
}

size_t History::serialize(uint8_t* out, size_t cap) const {
  Writer w{out, cap};
  w.v(kMagic);
  w.v(kVersion);
  w.v(plateCount_);
  w.put(plates_, sizeof(Plate) * plateCount_);
  w.v(dayCount_);
  w.put(days_, sizeof(DaySummary) * dayCount_);
  w.v(yearCount_);
  w.put(years_, sizeof(YearTotal) * yearCount_);
  w.v(finishedTotal_);
  w.v(foundMask_);
  w.put(firstFound_, sizeof(firstFound_));
  w.v(longestStreak_);
  w.v(lastSpecies_);
  if (!w.ok) return 0;
  uint32_t c = crc32(out, w.n);
  w.v(c);
  return w.ok ? w.n : 0;
}

bool History::deserialize(const uint8_t* in, size_t len) {
  // Any failure leaves an empty history (the caller starts fresh).
  if (len < 4 + 2 + 4) return fail();
  uint32_t stored;
  memcpy(&stored, in + len - 4, 4);
  if (crc32(in, len - 4) != stored) return fail();
  Reader r{in, len - 4};
  uint32_t magic;
  uint16_t ver;
  r.v(magic);
  r.v(ver);
  if (!r.ok || magic != kMagic || ver != kVersion) return fail();
  // The CRC matched, so the blob is intact; read straight into this object
  // (a temporary History is ~10 KB, too big for the Arduino loop stack).
  clear();
  r.v(plateCount_);
  if (!r.ok || plateCount_ > kPlateCap) return fail();
  r.get(plates_, sizeof(Plate) * plateCount_);
  r.v(dayCount_);
  if (!r.ok || dayCount_ > kDayCap) return fail();
  r.get(days_, sizeof(DaySummary) * dayCount_);
  r.v(yearCount_);
  if (!r.ok || yearCount_ > kYearCap) return fail();
  r.get(years_, sizeof(YearTotal) * yearCount_);
  r.v(finishedTotal_);
  r.v(foundMask_);
  r.get(firstFound_, sizeof(firstFound_));
  r.v(longestStreak_);
  r.v(lastSpecies_);
  if (!r.ok || r.n != r.len) return fail();
  return true;
}

bool History::fail() {
  clear();
  return false;
}

}  // namespace core

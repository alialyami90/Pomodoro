#include <unity.h>

#include <stdlib.h>
#include <string.h>

#include "core/history.h"

using namespace core;

static History* h;
static const int DEH = 4;  // day ends at 4 AM

void setUp() { h = new History(); }
void tearDown() { delete h; }

static Plate plate(int y, int mo, int d, int hh, int mi, uint8_t sp, bool fin = true, uint8_t mins = 25) {
  Plate p{};
  p.start = static_cast<uint32_t>(localFromCivil(y, mo, d, hh, mi));
  p.minutes = mins;
  p.species = sp;
  p.finished = fin ? 1 : 0;
  return p;
}

static DayNum D(int y, int m, int d) { return daysFromCivil(y, m, d); }

static void test_civil_roundtrip_and_weekday() {
  TEST_ASSERT_EQUAL(0, D(1970, 1, 1));
  Date c = civilFromDays(D(2026, 12, 7));
  TEST_ASSERT_EQUAL(2026, c.year);
  TEST_ASSERT_EQUAL(12, c.month);
  TEST_ASSERT_EQUAL(7, c.day);
  TEST_ASSERT_EQUAL(1, weekday(D(2026, 12, 7)));  // Monday
  TEST_ASSERT_EQUAL(0, weekday(D(2026, 12, 6)));  // Sunday
  TEST_ASSERT_EQUAL(D(2026, 12, 6), weekStartOf(D(2026, 12, 12), 0));
  TEST_ASSERT_EQUAL(D(2024, 2, 29) + 1, D(2024, 3, 1));
}

static void test_logical_day_4am_rule() {
  TEST_ASSERT_EQUAL(D(2026, 12, 7), logicalDay(localFromCivil(2026, 12, 8, 2, 30), DEH));
  TEST_ASSERT_EQUAL(D(2026, 12, 8), logicalDay(localFromCivil(2026, 12, 8, 4, 0), DEH));
  TEST_ASSERT_EQUAL(D(2026, 12, 8), logicalDay(localFromCivil(2026, 12, 8, 2, 30), 0));
}

static void test_counts_and_goal() {
  for (int i = 0; i < 7; ++i) {
    AddResult r = h->add(plate(2026, 12, 7, 9 + i, 0, i % 4), 8, DEH);
    TEST_ASSERT_FALSE(r.goalJustMet);
  }
  AddResult r = h->add(plate(2026, 12, 7, 17, 0, 1), 8, DEH);
  TEST_ASSERT_TRUE(r.goalJustMet);
  r = h->add(plate(2026, 12, 7, 18, 0, 1), 8, DEH);
  TEST_ASSERT_FALSE(r.goalJustMet);  // only once
  DaySummary s = h->day(D(2026, 12, 7));
  TEST_ASSERT_EQUAL(9, s.plates);
  TEST_ASSERT_EQUAL(9 * 25, s.minutes);
  TEST_ASSERT_TRUE(s.goalMet());
  TEST_ASSERT_EQUAL(9u, h->finishedTotal());
}

static void test_unfinished_sketch_does_not_count() {
  AddResult r = h->add(plate(2026, 12, 7, 9, 0, 2, false, 10), 8, DEH);
  TEST_ASSERT_FALSE(r.newSpecies);
  DaySummary s = h->day(D(2026, 12, 7));
  TEST_ASSERT_EQUAL(0, s.plates);
  TEST_ASSERT_EQUAL(1, s.sketches);
  TEST_ASSERT_EQUAL(0u, h->finishedTotal());
  TEST_ASSERT_EQUAL(0, h->currentStreak(D(2026, 12, 7)));
  Plate out[4];
  TEST_ASSERT_EQUAL(1, h->platesOn(D(2026, 12, 7), DEH, out, 4));
  TEST_ASSERT_EQUAL(0, out[0].finished);
}

static void test_new_species_once() {
  TEST_ASSERT_TRUE(h->add(plate(2026, 12, 7, 9, 0, 8), 8, DEH).newSpecies);
  TEST_ASSERT_FALSE(h->add(plate(2026, 12, 7, 10, 0, 8), 8, DEH).newSpecies);
  TEST_ASSERT_EQUAL(1u << 8, h->foundMask());
  TEST_ASSERT_EQUAL(D(2026, 12, 7), h->foundOn(Species::Catnip));
  TEST_ASSERT_EQUAL(8, h->lastSpecies());
}

static void test_streaks() {
  for (int d = 1; d <= 5; ++d) h->add(plate(2026, 12, d, 10, 0, 0), 8, DEH);
  // Gap on the 6th, then 7th and 8th.
  h->add(plate(2026, 12, 7, 10, 0, 0), 8, DEH);
  h->add(plate(2026, 12, 9, 1, 0, 0), 8, DEH);  // 1 AM on the 9th belongs to the 8th
  TEST_ASSERT_EQUAL(2, h->currentStreak(D(2026, 12, 8)));
  // On the 9th with nothing yet the streak is still shown as 2 (not broken yet).
  TEST_ASSERT_EQUAL(2, h->currentStreak(D(2026, 12, 9)));
  TEST_ASSERT_EQUAL(3, h->streakIfFinishedToday(D(2026, 12, 9)));
  TEST_ASSERT_EQUAL(0, h->currentStreak(D(2026, 12, 11)));
  TEST_ASSERT_EQUAL(5, h->longestStreak());
}

static void test_range_and_year() {
  h->add(plate(2026, 11, 30, 10, 0, 0), 2, DEH);
  h->add(plate(2026, 12, 1, 10, 0, 1), 2, DEH);
  h->add(plate(2026, 12, 1, 11, 0, 1), 2, DEH);
  h->add(plate(2026, 12, 2, 11, 0, 2, true, 50), 2, DEH);
  RangeStats r = h->range(D(2026, 12, 1), D(2026, 12, 31), DEH);
  TEST_ASSERT_EQUAL(3u, r.plates);
  TEST_ASSERT_EQUAL(100u, r.minutes);
  TEST_ASSERT_EQUAL(2, r.activeDays);
  TEST_ASSERT_EQUAL(1, r.goalDays);
  TEST_ASSERT_EQUAL(D(2026, 12, 1), r.bestDay);
  TEST_ASSERT_EQUAL(2, r.speciesCount[1]);
  TEST_ASSERT_EQUAL((1u << 1) | (1u << 2), r.newSpeciesMask);
  const YearTotal* y = h->year(2026);
  TEST_ASSERT_NOT_NULL(y);
  TEST_ASSERT_EQUAL(4, y->plates);
  TEST_ASSERT_EQUAL(3, y->longestStreak);  // Nov 30, Dec 1, Dec 2
  TEST_ASSERT_EQUAL(1, h->mostDrawn(2026));
  TEST_ASSERT_NULL(h->year(2025));
}

static void test_year_boundary_with_4am_rule() {
  h->add(plate(2027, 1, 1, 1, 0, 0), 8, DEH);  // still Dec 31, 2026
  TEST_ASSERT_NOT_NULL(h->year(2026));
  TEST_ASSERT_NULL(h->year(2027));
}

static void test_keeps_two_newest_months() {
  h->add(plate(2026, 9, 15, 10, 0, 0), 8, DEH);
  h->add(plate(2026, 11, 1, 10, 0, 0), 8, DEH);
  Plate out[4];
  // Sept and Nov are the two newest months with plates: both kept, even with a gap.
  TEST_ASSERT_EQUAL(1, h->platesOn(D(2026, 9, 15), DEH, out, 4));
  h->add(plate(2026, 12, 5, 10, 0, 0), 8, DEH);
  TEST_ASSERT_EQUAL(0, h->platesOn(D(2026, 9, 15), DEH, out, 4));
  TEST_ASSERT_EQUAL(1, h->platesOn(D(2026, 11, 1), DEH, out, 4));
  TEST_ASSERT_EQUAL(2026 * 12 + 11, h->keptMonth(0));
  TEST_ASSERT_EQUAL(2026 * 12 + 10, h->keptMonth(1));
  // Day summaries survive.
  TEST_ASSERT_EQUAL(1, h->day(D(2026, 9, 15)).plates);
}

// Review F3: the clock alone never removes plates; only a plate in a newer month does.
static void test_clock_jumps_do_not_drop_plates() {
  h->add(plate(2026, 11, 30, 10, 0, 0), 8, DEH);
  h->add(plate(2026, 12, 7, 10, 0, 0), 8, DEH);
  Plate out[4];
  // Forward jump: a plate a year ahead (wrong year on Set the time).
  h->add(plate(2027, 12, 8, 10, 0, 1), 8, DEH);
  TEST_ASSERT_EQUAL(1, h->platesOn(D(2026, 12, 7), DEH, out, 4));
  TEST_ASSERT_EQUAL(0, h->platesOn(D(2026, 11, 30), DEH, out, 4));
  // Back to the right date: December 2026 plates are still there.
  h->add(plate(2026, 12, 8, 10, 0, 2), 8, DEH);
  TEST_ASSERT_EQUAL(1, h->platesOn(D(2026, 12, 7), DEH, out, 4));
  TEST_ASSERT_EQUAL(1, h->platesOn(D(2026, 12, 8), DEH, out, 4));
  TEST_ASSERT_EQUAL(1, h->platesOn(D(2027, 12, 8), DEH, out, 4));
  // A plate older than both kept months is counted but not kept.
  h->add(plate(2026, 10, 1, 10, 0, 3), 8, DEH);
  TEST_ASSERT_EQUAL(0, h->platesOn(D(2026, 10, 1), DEH, out, 4));
  TEST_ASSERT_EQUAL(1, h->day(D(2026, 10, 1)).plates);
  TEST_ASSERT_FALSE(h->keepsMonth(2026 * 12 + 9));
}

// Review F30: version-1 meta and years (9 species, 16-bit mask) load into version 2.
static void test_migrates_version_1() {
  uint8_t buf[256];
  // Meta v1: finishedTotal, foundMask u16, longestStreak, firstFound[9], lastSpecies, pad[3].
  uint8_t meta[48] = {};
  const uint32_t total = 42;
  const uint16_t mask = 0x0105, longest = 6;
  const int32_t ff0 = D(2026, 11, 2), ff8 = D(2026, 12, 7);
  memcpy(meta, &total, 4);
  memcpy(meta + 4, &mask, 2);
  memcpy(meta + 6, &longest, 2);
  memcpy(meta + 8, &ff0, 4);
  memcpy(meta + 8 + 8 * 4, &ff8, 4);
  meta[44] = 8;
  auto blob = [&](uint8_t section, const uint8_t* payload, size_t n, uint16_t count) {
    const uint32_t magic = 0x00425248u | (static_cast<uint32_t>('0' + section) << 24);
    const uint16_t ver = 1;
    memcpy(buf, &magic, 4);
    memcpy(buf + 4, &ver, 2);
    memcpy(buf + 6, &count, 2);
    memcpy(buf + 8, payload, n);
    const uint32_t c = crc32(buf, 8 + n);
    memcpy(buf + 8 + n, &c, 4);
    return 8 + n + 4;
  };
  size_t n = blob(0, meta, sizeof(meta), 1);
  TEST_ASSERT_EQUAL(LoadStatus::Ok, h->load(Section::Meta, buf, n));
  TEST_ASSERT_EQUAL(42u, h->finishedTotal());
  TEST_ASSERT_EQUAL_HEX32(0x0105, h->foundMask());
  TEST_ASSERT_EQUAL(6, h->longestStreak());
  TEST_ASSERT_EQUAL(ff8, h->foundOn(Species::Catnip));
  TEST_ASSERT_EQUAL(8, h->lastSpecies());
  TEST_ASSERT_EQUAL(History::kNoMonth, h->keptMonth(0));  // loader must look for months
  // Years v1: year i16, plates u16, minutes u32, longestStreak u16, speciesCount[9] (28 bytes).
  uint8_t yrs[2 * 28] = {};
  for (int k = 0; k < 2; ++k) {
    const int16_t y = static_cast<int16_t>(2025 + k);
    const uint16_t pl = static_cast<uint16_t>(10 + k), ls = 3, sc8 = static_cast<uint16_t>(4 + k);
    const uint32_t mins = 250u + k;
    memcpy(yrs + k * 28, &y, 2);
    memcpy(yrs + k * 28 + 2, &pl, 2);
    memcpy(yrs + k * 28 + 4, &mins, 4);
    memcpy(yrs + k * 28 + 8, &ls, 2);
    memcpy(yrs + k * 28 + 10 + 8 * 2, &sc8, 2);
  }
  n = blob(2, yrs, sizeof(yrs), 2);
  TEST_ASSERT_EQUAL(LoadStatus::Ok, h->load(Section::Years, buf, n));
  TEST_ASSERT_EQUAL(2u, h->yearCount());
  TEST_ASSERT_EQUAL(11, h->year(2026)->plates);
  TEST_ASSERT_EQUAL(251u, h->year(2026)->minutes);
  TEST_ASSERT_EQUAL(5, h->year(2026)->speciesCount[8]);
  TEST_ASSERT_EQUAL(0, h->year(2026)->speciesCount[9]);
  TEST_ASSERT_EQUAL(Species::Catnip, static_cast<Species>(h->mostDrawn(2026)));
  // A wrong-size version-1 blob is corrupt, not misread.
  n = blob(2, yrs, 27, 1);
  TEST_ASSERT_EQUAL(LoadStatus::Corrupt, h->load(Section::Years, buf, n));
}

static void test_kept_months_roundtrip_in_meta() {
  h->add(plate(2026, 11, 29, 10, 0, 3), 8, DEH);
  h->add(plate(2026, 12, 6, 10, 0, 12 % 9), 8, DEH);
  uint8_t buf[256];
  size_t n = h->save(Section::Meta, buf, sizeof(buf));
  TEST_ASSERT_EQUAL(History::maxBlobSize(Section::Meta), n);
  History* g = new History();
  TEST_ASSERT_EQUAL(LoadStatus::Ok, g->load(Section::Meta, buf, n));
  TEST_ASSERT_EQUAL(2026 * 12 + 11, g->keptMonth(0));
  TEST_ASSERT_EQUAL(2026 * 12 + 10, g->keptMonth(1));
  delete g;
}

static void test_day_cap_drops_oldest() {
  for (int i = 0; i < History::kDayCap + 10; ++i) {
    Plate p{};
    p.start = static_cast<uint32_t>((static_cast<int64_t>(D(2025, 1, 1)) + i) * 86400 + 12 * 3600);
    p.minutes = 25;
    p.finished = 1;
    h->add(p, 8, DEH);
  }
  TEST_ASSERT_EQUAL(0, h->day(D(2025, 1, 1)).plates);
  TEST_ASSERT_EQUAL(1, h->day(D(2025, 1, 1) + History::kDayCap + 9).plates);
  TEST_ASSERT_EQUAL(History::kDayCap + 10, (int)h->currentStreak(D(2025, 1, 1) + History::kDayCap + 9) + 10);
}

static void roundtrip(History& src, History& dst, Section sec, int32_t month = 0) {
  uint8_t* buf = static_cast<uint8_t*>(malloc(History::maxBlobSize(sec)));
  size_t n = src.save(sec, buf, History::maxBlobSize(sec), month, DEH);
  TEST_ASSERT_TRUE(n > 0);
  TEST_ASSERT_EQUAL(LoadStatus::Ok, dst.load(sec, buf, n));
  free(buf);
}

static void test_sections_roundtrip() {
  h->add(plate(2026, 11, 29, 10, 0, 3), 8, DEH);
  h->add(plate(2026, 12, 6, 10, 0, 3), 8, DEH);
  h->add(plate(2026, 12, 7, 10, 0, 8), 8, DEH);
  h->add(plate(2026, 12, 7, 11, 0, 2, false, 7), 8, DEH);
  History* g = new History();
  roundtrip(*h, *g, Section::Meta);
  roundtrip(*h, *g, Section::Days);
  roundtrip(*h, *g, Section::Years);
  roundtrip(*h, *g, Section::Plates, 2026 * 12 + 11);  // December first
  roundtrip(*h, *g, Section::Plates, 2026 * 12 + 10);  // then November (merges in order)
  TEST_ASSERT_EQUAL(3u, g->finishedTotal());
  TEST_ASSERT_EQUAL(2, g->currentStreak(D(2026, 12, 7)));
  TEST_ASSERT_EQUAL(1, g->day(D(2026, 12, 7)).sketches);
  TEST_ASSERT_EQUAL(h->foundMask(), g->foundMask());
  TEST_ASSERT_EQUAL(D(2026, 12, 7), g->foundOn(Species::Catnip));
  TEST_ASSERT_EQUAL(3, g->year(2026)->plates);
  Plate out[4];
  TEST_ASSERT_EQUAL(1, g->platesOn(D(2026, 11, 29), DEH, out, 4));
  TEST_ASSERT_EQUAL(2, g->platesOn(D(2026, 12, 7), DEH, out, 4));
  delete g;
}

static void test_month_blob_holds_only_that_month() {
  h->add(plate(2026, 11, 29, 10, 0, 3), 8, DEH);
  h->add(plate(2026, 12, 1, 2, 0, 3), 8, DEH);  // 2 AM on Dec 1 is still Nov 30
  h->add(plate(2026, 12, 7, 10, 0, 3), 8, DEH);
  uint8_t buf[64 * 8];
  size_t n = h->save(Section::Plates, buf, sizeof(buf), 2026 * 12 + 10, DEH);
  TEST_ASSERT_EQUAL(8 + 2 * 8 + 4, n);
  // Size limits from the review: every blob stays far below an NVS page set.
  TEST_ASSERT_TRUE(History::maxBlobSize(Section::Plates) <= 4096);
  TEST_ASSERT_TRUE(History::maxBlobSize(Section::Days) <= 5000);
}

static void test_corrupt_and_newer_are_reported() {
  h->add(plate(2026, 12, 7, 10, 0, 1), 8, DEH);
  uint8_t buf[256];
  size_t n = h->save(Section::Meta, buf, sizeof(buf));
  History* g = new History();
  buf[12] ^= 0x55;
  TEST_ASSERT_EQUAL(LoadStatus::Corrupt, g->load(Section::Meta, buf, n));
  TEST_ASSERT_EQUAL(LoadStatus::Corrupt, g->load(Section::Meta, buf, 3));
  buf[12] ^= 0x55;
  TEST_ASSERT_EQUAL(LoadStatus::Corrupt, g->load(Section::Days, buf, n));  // wrong section
  // A newer firmware's blob (kVersion + 1) with a valid CRC.
  uint16_t v2 = History::kVersion + 1;
  memcpy(buf + 4, &v2, 2);
  uint32_t c = crc32(buf, n - 4);
  memcpy(buf + n - 4, &c, 4);
  TEST_ASSERT_EQUAL(LoadStatus::TooNew, g->load(Section::Meta, buf, n));
  delete g;
}

static void test_pending_plate_becomes_sketch() {
  PendingPlate p{};
  p.start = static_cast<uint32_t>(localFromCivil(2026, 12, 7, 10, 0));
  p.species = 5;
  p.minutesDone = 12;
  uint8_t buf[32];
  size_t n = savePending(p, buf, sizeof(buf));
  PendingPlate q{};
  TEST_ASSERT_TRUE(loadPending(buf, n, q));
  buf[9] ^= 1;
  TEST_ASSERT_FALSE(loadPending(buf, n, q));
  Plate s = sketchFromPending(q);
  TEST_ASSERT_EQUAL(0, s.finished);
  h->add(s, 8, DEH);
  TEST_ASSERT_EQUAL(1, h->day(D(2026, 12, 7)).sketches);
  TEST_ASSERT_EQUAL(5, h->lastSpecies());  // sketches count for "never twice in a row"
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_civil_roundtrip_and_weekday);
  RUN_TEST(test_logical_day_4am_rule);
  RUN_TEST(test_counts_and_goal);
  RUN_TEST(test_unfinished_sketch_does_not_count);
  RUN_TEST(test_new_species_once);
  RUN_TEST(test_streaks);
  RUN_TEST(test_range_and_year);
  RUN_TEST(test_year_boundary_with_4am_rule);
  RUN_TEST(test_keeps_two_newest_months);
  RUN_TEST(test_clock_jumps_do_not_drop_plates);
  RUN_TEST(test_migrates_version_1);
  RUN_TEST(test_kept_months_roundtrip_in_meta);
  RUN_TEST(test_day_cap_drops_oldest);
  RUN_TEST(test_sections_roundtrip);
  RUN_TEST(test_month_blob_holds_only_that_month);
  RUN_TEST(test_corrupt_and_newer_are_reported);
  RUN_TEST(test_pending_plate_becomes_sketch);
  return UNITY_END();
}

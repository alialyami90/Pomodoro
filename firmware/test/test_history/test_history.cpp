#include <unity.h>

#include <stdlib.h>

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

static void test_prune_keeps_two_months() {
  h->add(plate(2026, 9, 15, 10, 0, 0), 8, DEH);
  h->add(plate(2026, 11, 1, 10, 0, 0), 8, DEH);
  h->add(plate(2026, 12, 5, 10, 0, 0), 8, DEH);
  h->prune(D(2026, 12, 7));
  Plate out[4];
  TEST_ASSERT_EQUAL(0, h->platesOn(D(2026, 9, 15), DEH, out, 4));
  TEST_ASSERT_EQUAL(1, h->platesOn(D(2026, 11, 1), DEH, out, 4));
  // Day summaries survive pruning.
  TEST_ASSERT_EQUAL(1, h->day(D(2026, 9, 15)).plates);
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

static void test_serialize_roundtrip_and_corruption() {
  h->add(plate(2026, 12, 6, 10, 0, 3), 8, DEH);
  h->add(plate(2026, 12, 7, 10, 0, 8), 8, DEH);
  h->add(plate(2026, 12, 7, 11, 0, 2, false, 7), 8, DEH);
  const size_t cap = History::serializedSize();
  uint8_t* buf = static_cast<uint8_t*>(malloc(cap));
  size_t n = h->serialize(buf, cap);
  TEST_ASSERT_TRUE(n > 0 && n <= cap);
  History* g = new History();
  TEST_ASSERT_TRUE(g->deserialize(buf, n));
  TEST_ASSERT_EQUAL(2u, g->finishedTotal());
  TEST_ASSERT_EQUAL(2, g->currentStreak(D(2026, 12, 7)));
  TEST_ASSERT_EQUAL(1, g->day(D(2026, 12, 7)).sketches);
  TEST_ASSERT_EQUAL(h->foundMask(), g->foundMask());
  buf[10] ^= 0x55;
  TEST_ASSERT_FALSE(g->deserialize(buf, n));
  TEST_ASSERT_EQUAL(0u, g->finishedTotal());  // a bad blob leaves an empty history
  TEST_ASSERT_FALSE(g->deserialize(buf, 3));
  delete g;
  free(buf);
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
  RUN_TEST(test_prune_keeps_two_months);
  RUN_TEST(test_day_cap_drops_oldest);
  RUN_TEST(test_serialize_roundtrip_and_corruption);
  return UNITY_END();
}

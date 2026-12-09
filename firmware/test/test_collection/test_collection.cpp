// Per-plant counts, feats and milestones, and sessions saved on an unset clock
// (docs/ui-spec.md "Plants and collecting", "Clock never set", "Data the history needs").
#include <unity.h>

#include <stdlib.h>
#include <string.h>

#include "core/history.h"

using namespace core;

static History* h;
static const int DEH = 4;

void setUp() { h = new History(); }
void tearDown() { delete h; }

static Plate plate(int y, int mo, int d, int hh, int mi, Species sp, bool fin = true, uint8_t mins = 25,
                   uint8_t flags = 0) {
  Plate p{};
  p.start = static_cast<uint32_t>(localFromCivil(y, mo, d, hh, mi));
  p.minutes = mins;
  p.species = idOf(sp);
  p.finished = fin ? 1 : 0;
  p.flags = flags;
  return p;
}

static DayNum D(int y, int m, int d) { return daysFromCivil(y, m, d); }
static bool queued(Species s) { return queueHas(h->collection().pick, idOf(s)); }

static void test_counts_and_misprints() {
  h->add(plate(2026, 12, 9, 9, 0, Species::Clover), 8, DEH);
  AddResult r = h->add(plate(2026, 12, 9, 10, 0, Species::Clover, true, 25, kPlateMisprint), 8, DEH);
  TEST_ASSERT_TRUE(r.newMisprint);
  r = h->add(plate(2026, 12, 9, 11, 0, Species::Clover, true, 25, kPlateMisprint | kPlatePaw), 8, DEH);
  TEST_ASSERT_FALSE(r.newMisprint);
  h->add(plate(2026, 12, 9, 12, 0, Species::Clover, false), 8, DEH);  // unfinished: not grown
  TEST_ASSERT_EQUAL(3, h->collection().grown[idOf(Species::Clover)]);
  TEST_ASSERT_EQUAL(2, h->collection().misprints[idOf(Species::Clover)]);
  TEST_ASSERT_TRUE(h->misprintFound(idOf(Species::Clover)));
  TEST_ASSERT_FALSE(h->misprintFound(idOf(Species::DeskIvy)));
}

static void test_milestone_queued_and_removed_when_found() {
  for (int i = 0; i < 9; ++i) h->add(plate(2026, 12, 9, 5 + i, 0, Species::Clover), 20, DEH);
  TEST_ASSERT_FALSE(queued(Species::Fiddlehead));
  h->add(plate(2026, 12, 9, 15, 0, Species::Clover), 20, DEH);  // the 10th
  TEST_ASSERT_TRUE(queued(Species::Fiddlehead));
  AddResult r = h->add(plate(2026, 12, 9, 16, 0, Species::Fiddlehead), 20, DEH);
  TEST_ASSERT_TRUE(r.newSpecies);
  TEST_ASSERT_FALSE(queued(Species::Fiddlehead));
}

static void test_long_focus_and_goal_day() {
  h->add(plate(2026, 12, 9, 9, 0, Species::Clover, true, 44), 2, DEH);
  TEST_ASSERT_FALSE(queued(Species::Bluebell));
  TEST_ASSERT_FALSE(queued(Species::Edelweiss));
  h->add(plate(2026, 12, 9, 10, 0, Species::Clover, true, 45), 2, DEH);  // goal 2 met, 45 min
  TEST_ASSERT_TRUE(queued(Species::Bluebell));
  TEST_ASSERT_TRUE(queued(Species::Edelweiss));
  // Oldest first: the order they were met in (table order within one session).
  TEST_ASSERT_EQUAL(idOf(Species::Bluebell), h->collection().pick.queue[0]);
}

static void test_sweet_pea_run() {
  h->add(plate(2026, 12, 9, 9, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 9, 10, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 9, 11, 0, Species::Clover), 8, DEH);
  h->breakSkipped();  // the run starts again
  h->add(plate(2026, 12, 9, 12, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 9, 13, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 9, 14, 0, Species::Clover, false), 8, DEH);  // stopped: starts again
  h->add(plate(2026, 12, 9, 15, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 9, 16, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 9, 17, 0, Species::Clover), 8, DEH);
  TEST_ASSERT_FALSE(queued(Species::SweetPea));
  // A new day starts a new run, even without a skip.
  h->add(plate(2026, 12, 10, 9, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 10, 10, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 10, 11, 0, Species::Clover), 8, DEH);
  TEST_ASSERT_FALSE(queued(Species::SweetPea));
  h->add(plate(2026, 12, 10, 12, 0, Species::Clover), 8, DEH);
  TEST_ASSERT_TRUE(queued(Species::SweetPea));
}

static void test_comeback_after_a_week_away() {
  h->add(plate(2026, 12, 1, 9, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 8, 9, 0, Species::Clover), 8, DEH);  // 6 days without: not yet
  TEST_ASSERT_FALSE(queued(Species::RevivalFern));
  h->add(plate(2026, 12, 16, 9, 0, Species::Clover), 8, DEH);  // 7 days without (9th to 15th)
  TEST_ASSERT_TRUE(queued(Species::RevivalFern));
}

static void test_streak_and_thirty_days() {
  for (int d = 1; d <= 6; ++d) h->add(plate(2026, 11, d, 9, 0, Species::Clover), 8, DEH);
  TEST_ASSERT_FALSE(queued(Species::Catnip));
  h->add(plate(2026, 11, 7, 9, 0, Species::Clover), 8, DEH);
  TEST_ASSERT_TRUE(queued(Species::Catnip));
  for (int d = 9; d <= 30; ++d) h->add(plate(2026, 11, d, 9, 0, Species::Clover), 8, DEH);
  TEST_ASSERT_FALSE(queued(Species::ForgetMeNot));  // 29 days
  h->add(plate(2026, 12, 2, 9, 0, Species::Clover), 8, DEH);
  TEST_ASSERT_TRUE(queued(Species::ForgetMeNot));
}

static void test_undated_sessions_do_not_advance_date_feats() {
  for (int d = 1; d <= 8; ++d)
    h->add(plate(2026, 1, d, 10, 0, Species::Clover, true, 45, kPlateUndated), 1, DEH);
  TEST_ASSERT_FALSE(queued(Species::Catnip));     // no streak while undated
  TEST_ASSERT_FALSE(queued(Species::Edelweiss));  // no goal day while undated
  TEST_ASSERT_EQUAL(0, h->longestStreak());
  TEST_ASSERT_TRUE(queued(Species::Bluebell));    // 45 minutes is 45 minutes
  TEST_ASSERT_EQUAL(8, h->undatedCount());
}

static void test_redate_same_boot_moves_by_the_offset() {
  // Unset clock runs from 2026-01-01 10:00; two sessions, then the clock is
  // set: it was really 2026-12-09 15:00 when the unset clock read 12:00.
  h->add(plate(2026, 12, 7, 9, 0, Species::Clover), 8, DEH);  // a real session before
  h->add(plate(2026, 1, 1, 10, 0, Species::DeskIvy, true, 25, kPlateUndated), 8, DEH);
  h->add(plate(2026, 1, 1, 11, 0, Species::DeskIvy, false, 10, kPlateUndated), 8, DEH);
  TEST_ASSERT_EQUAL(1, h->day(D(2026, 1, 1)).plates);
  TEST_ASSERT_EQUAL(D(2026, 1, 1), h->foundOn(Species::DeskIvy));
  const size_t n = h->redate(localFromCivil(2026, 1, 1, 12, 0), localFromCivil(2026, 12, 9, 15, 0), 8, DEH);
  TEST_ASSERT_EQUAL(2, n);
  TEST_ASSERT_EQUAL(0, h->undatedCount());
  TEST_ASSERT_EQUAL(0, h->day(D(2026, 1, 1)).plates);
  TEST_ASSERT_EQUAL(0, h->day(D(2026, 1, 1)).sketches);
  TEST_ASSERT_EQUAL(1, h->day(D(2026, 12, 9)).plates);
  TEST_ASSERT_EQUAL(1, h->day(D(2026, 12, 9)).sketches);
  TEST_ASSERT_EQUAL(D(2026, 12, 9), h->foundOn(Species::DeskIvy));
  Plate out[4];
  TEST_ASSERT_EQUAL(2, h->platesOn(D(2026, 12, 9), DEH, out, 4));
  TEST_ASSERT_EQUAL(localFromCivil(2026, 12, 9, 13, 0), static_cast<LocalTime>(out[0].start));
  TEST_ASSERT_EQUAL(2, h->year(2026)->plates);
  TEST_ASSERT_EQUAL(1, h->longestStreak());  // Dec 7 and Dec 9: no two days in a row
}

static void test_redate_earlier_boot_goes_to_the_set_day() {
  h->add(plate(2026, 1, 1, 10, 30, Species::Clover, true, 25, kPlateUndated), 8, DEH);
  h->add(plate(2026, 1, 1, 10, 50, Species::Clover, true, 25, kPlateUndated), 8, DEH);
  h->markUndatedFromEarlierBoot();
  // A session in this boot, then the clock is set.
  h->add(plate(2026, 1, 1, 10, 40, Species::DeskIvy, true, 25, kPlateUndated), 8, DEH);
  const LocalTime real = localFromCivil(2026, 12, 9, 15, 0);
  h->redate(localFromCivil(2026, 1, 1, 11, 10), real, 8, DEH);
  TEST_ASSERT_EQUAL(3, h->day(D(2026, 12, 9)).plates);
  TEST_ASSERT_EQUAL(0, h->undatedCount());
  Plate out[4];
  TEST_ASSERT_EQUAL(3, h->platesOn(D(2026, 12, 9), DEH, out, 4));
  // This boot's session moved by the offset (14:30); the earlier ones sit just before 15:00.
  TEST_ASSERT_EQUAL(localFromCivil(2026, 12, 9, 14, 30), static_cast<LocalTime>(out[0].start));
  TEST_ASSERT_EQUAL(real - 2, static_cast<LocalTime>(out[1].start));
  TEST_ASSERT_EQUAL(real - 1, static_cast<LocalTime>(out[2].start));
  TEST_ASSERT_NOT_NULL(h->year(2026));
  TEST_ASSERT_EQUAL(3, h->year(2026)->plates);
}

static void test_redate_works_out_the_streak_again() {
  // Real days Dec 1 to Dec 5, then two undated sessions that turn out to be Dec 6 and Dec 7.
  for (int d = 1; d <= 5; ++d) h->add(plate(2026, 12, d, 9, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 1, 1, 10, 0, Species::Clover, true, 25, kPlateUndated), 8, DEH);
  h->add(plate(2026, 1, 2, 10, 0, Species::Clover, true, 25, kPlateUndated), 8, DEH);
  TEST_ASSERT_FALSE(queued(Species::Catnip));
  h->redate(localFromCivil(2026, 1, 2, 11, 0), localFromCivil(2026, 12, 7, 11, 0), 8, DEH);
  TEST_ASSERT_EQUAL(7, h->longestStreak());
  TEST_ASSERT_TRUE(queued(Species::Catnip));
}

static void test_undated_kept_out_of_the_month_window() {
  h->add(plate(2026, 11, 20, 9, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 12, 2, 9, 0, Species::Clover), 8, DEH);
  h->add(plate(2026, 1, 1, 10, 0, Species::Clover, true, 25, kPlateUndated), 8, DEH);
  TEST_ASSERT_EQUAL(monthKey(D(2026, 12, 2)), h->keptMonth(0));
  TEST_ASSERT_EQUAL(monthKey(D(2026, 11, 20)), h->keptMonth(1));
  TEST_ASSERT_EQUAL(1, h->undatedCount());  // not trimmed although its "month" is older
}

static void test_plants_and_undated_sections_roundtrip() {
  h->add(plate(2026, 12, 9, 9, 0, Species::Clover, true, 50, kPlateMisprint), 8, DEH);
  h->add(plate(2026, 1, 1, 10, 0, Species::DeskIvy, true, 25, kPlateUndated), 8, DEH);
  const size_t cap = History::maxBlobSize(Section::Undated);
  uint8_t* buf = static_cast<uint8_t*>(malloc(cap));
  History* g = new History();
  size_t n = h->save(Section::Plants, buf, cap);
  TEST_ASSERT_EQUAL(History::maxBlobSize(Section::Plants), n);
  TEST_ASSERT_EQUAL(LoadStatus::Ok, g->load(Section::Plants, buf, n));
  n = h->save(Section::Undated, buf, cap);
  TEST_ASSERT_EQUAL(LoadStatus::Ok, g->load(Section::Undated, buf, n));
  // The month blob holds only dated plates.
  n = h->save(Section::Plates, buf, cap, monthKey(D(2026, 1, 1)), DEH);
  History* m = new History();
  TEST_ASSERT_EQUAL(LoadStatus::Ok, m->load(Section::Plates, buf, n));
  TEST_ASSERT_EQUAL(0, m->undatedCount());
  delete m;
  TEST_ASSERT_EQUAL(1, g->undatedCount());
  TEST_ASSERT_EQUAL(1, g->collection().grown[idOf(Species::Clover)]);
  TEST_ASSERT_TRUE(g->misprintFound(idOf(Species::Clover)));
  TEST_ASSERT_TRUE(queueHas(g->collection().pick, idOf(Species::Bluebell)));
  delete g;
  free(buf);
}

static void test_rebuild_without_plants_section() {
  // Flash from before the critique: counts come from the year totals.
  for (int i = 0; i < 12; ++i) h->add(plate(2026, 12, 9, 5 + i, 0, Species::BreakDaisy), 20, DEH);
  const size_t cap = History::maxBlobSize(Section::Days);
  uint8_t* buf = static_cast<uint8_t*>(malloc(cap));
  History* g = new History();
  size_t n = h->save(Section::Meta, buf, cap);
  g->load(Section::Meta, buf, n);
  n = h->save(Section::Years, buf, cap);
  g->load(Section::Years, buf, n);
  n = h->save(Section::Days, buf, cap);
  g->load(Section::Days, buf, n);
  g->finishLoad(false, DEH);
  TEST_ASSERT_EQUAL(12, g->collection().grown[idOf(Species::BreakDaisy)]);
  TEST_ASSERT_TRUE(queueHas(g->collection().pick, idOf(Species::Fiddlehead)));  // 12 >= 10, not found
  delete g;
  free(buf);
}

static Plate at(LocalTime t, Species sp, uint8_t flags = 0) {
  Plate p{};
  p.start = static_cast<uint32_t>(t);
  p.minutes = 25;
  p.species = idOf(sp);
  p.finished = 1;
  p.flags = flags;
  return p;
}

// Review of PR 22, point 2: re-dating keeps longest streaks older than the
// kept day summaries.
static void test_redate_keeps_old_longest_streaks() {
  for (int i = 0; i < 10; ++i) h->add(plate(2025, 1, 5 + i, 9, 0, Species::Clover), 8, DEH);
  const DayNum from = D(2025, 3, 1);
  for (int i = 0; i < 410; ++i) h->add(at(static_cast<LocalTime>(from + 2 * i) * 86400 + 9 * 3600, Species::DeskIvy), 8, DEH);
  TEST_ASSERT_EQUAL(10, h->longestStreak());
  TEST_ASSERT_EQUAL(10, h->year(2025)->longestStreak);
  h->add(plate(2026, 1, 1, 10, 0, Species::DeskIvy, true, 25, kPlateUndated), 8, DEH);
  const LocalTime real = static_cast<LocalTime>(from + 2 * 410) * 86400 + 10 * 3600;
  h->redate(localFromCivil(2026, 1, 1, 10, 30), real, 8, DEH);
  TEST_ASSERT_EQUAL(10, h->longestStreak());
  TEST_ASSERT_EQUAL(10, h->year(2025)->longestStreak);
}

// Review of PR 22, point 3: a full day table never yields a corrupt day.
static void test_redate_with_a_full_day_table() {
  const DayNum from = D(2026, 2, 1);
  for (int i = 0; i < 420; ++i) h->add(at(static_cast<LocalTime>(from + i) * 86400 + 9 * 3600, Species::Clover), 8, DEH);
  const DaySummary oldest = h->day(from + 20);
  TEST_ASSERT_EQUAL(1, oldest.plates);  // the oldest kept day
  h->add(plate(2026, 1, 1, 10, 0, Species::DeskIvy, true, 25, kPlateUndated), 8, DEH);
  h->add(plate(2026, 1, 1, 10, 30, Species::Clover, true, 25, kPlateUndated), 8, DEH);
  TEST_ASSERT_EQUAL(1, h->day(from + 20).plates);  // not pushed out by an undated day
  const LocalTime real = static_cast<LocalTime>(from + 421) * 86400 + 12 * 3600;
  h->redate(localFromCivil(2026, 1, 1, 11, 0), real, 8, DEH);
  const DaySummary fake = h->day(D(2026, 1, 1));
  TEST_ASSERT_EQUAL(0, fake.plates);
  TEST_ASSERT_EQUAL(0, fake.minutes);
  TEST_ASSERT_EQUAL(2, h->day(from + 421).plates);
  TEST_ASSERT_EQUAL(50, h->day(from + 421).minutes);
  // A table with room: the unset day is emptied and removed, the real day gets both.
  History* g = new History();
  g->add(plate(2026, 12, 1, 9, 0, Species::Clover), 8, DEH);
  g->add(plate(2026, 1, 1, 10, 0, Species::DeskIvy, true, 25, kPlateUndated), 8, DEH);
  g->add(plate(2026, 1, 1, 10, 30, Species::Clover, true, 25, kPlateUndated), 8, DEH);
  g->redate(localFromCivil(2026, 1, 1, 11, 0), localFromCivil(2026, 12, 9, 12, 0), 8, DEH);
  TEST_ASSERT_EQUAL(0, g->day(D(2026, 1, 1)).plates);
  TEST_ASSERT_EQUAL(2, g->day(D(2026, 12, 9)).plates);
  TEST_ASSERT_EQUAL(3, g->year(2026)->plates);
  delete g;
}

static void test_pending_keeps_undated() {
  PendingPlate p{};
  p.start = static_cast<uint32_t>(localFromCivil(2026, 1, 1, 10, 0));
  p.species = 9;
  p.flags = kPlateUndated;
  const Plate s = sketchFromPending(p);
  TEST_ASSERT_TRUE(s.undated());
  TEST_ASSERT_TRUE(s.flags & kPlateEarlierBoot);
}

// Session detail: "3RD FERN SO FAR" counts the plant's sessions up to this one.
static void test_grown_up_to() {
  h->clear();
  h->add(plate(2026, 12, 7, 9, 0, Species::PatienceFern), 8, DEH);
  h->add(plate(2026, 12, 8, 9, 0, Species::PatienceFern), 8, DEH);
  h->add(plate(2026, 12, 8, 10, 0, Species::PatienceFern, false), 8, DEH);  // unfinished: not counted
  h->add(plate(2026, 12, 8, 11, 0, Species::PatienceFern), 8, DEH);
  h->add(plate(2026, 12, 8, 12, 0, Species::FocusFlower), 8, DEH);
  TEST_ASSERT_EQUAL_UINT16(1, h->grownUpTo(idOf(Species::PatienceFern), localFromCivil(2026, 12, 7, 9, 0)));
  TEST_ASSERT_EQUAL_UINT16(2, h->grownUpTo(idOf(Species::PatienceFern), localFromCivil(2026, 12, 8, 9, 0)));
  TEST_ASSERT_EQUAL_UINT16(3, h->grownUpTo(idOf(Species::PatienceFern), localFromCivil(2026, 12, 8, 11, 0)));
  TEST_ASSERT_EQUAL_UINT16(1, h->grownUpTo(idOf(Species::FocusFlower), localFromCivil(2026, 12, 8, 12, 0)));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_counts_and_misprints);
  RUN_TEST(test_milestone_queued_and_removed_when_found);
  RUN_TEST(test_long_focus_and_goal_day);
  RUN_TEST(test_sweet_pea_run);
  RUN_TEST(test_comeback_after_a_week_away);
  RUN_TEST(test_streak_and_thirty_days);
  RUN_TEST(test_undated_sessions_do_not_advance_date_feats);
  RUN_TEST(test_redate_same_boot_moves_by_the_offset);
  RUN_TEST(test_redate_earlier_boot_goes_to_the_set_day);
  RUN_TEST(test_redate_works_out_the_streak_again);
  RUN_TEST(test_undated_kept_out_of_the_month_window);
  RUN_TEST(test_plants_and_undated_sections_roundtrip);
  RUN_TEST(test_rebuild_without_plants_section);
  RUN_TEST(test_pending_keeps_undated);
  RUN_TEST(test_redate_keeps_old_longest_streaks);
  RUN_TEST(test_redate_with_a_full_day_table);
  RUN_TEST(test_grown_up_to);
  return UNITY_END();
}

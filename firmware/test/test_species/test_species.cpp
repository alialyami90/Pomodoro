// Picking rules for the 32 plants (docs/ui-spec.md "Plants and collecting").
#include <unity.h>

#include <string.h>

#include "core/species.h"

using namespace core;

void setUp() {}
void tearDown() {}

static constexpr int kDeh = 4;

// Wed 2026-12-09 at the given hour (a winter weekday).
static LocalTime at(int hour, int y = 2026, int m = 12, int d = 9) { return localFromCivil(y, m, d, hour, 0); }

static PickInput input(LocalTime t, uint32_t found = 0, uint8_t last = kNoSpecies, bool dated = true) {
  PickInput in{};
  in.start = t;
  in.dayEndHour = kDeh;
  in.dated = dated;
  in.foundMask = found;
  in.last = last;
  return in;
}

static uint32_t bit(Species s) { return 1u << idOf(s); }

// Every hours and seasons plant found, so step 2 never fires.
static uint32_t allWindowsFound() {
  uint32_t m = 0;
  for (uint8_t s = 0; s < kSpeciesCount; ++s) {
    const Tier t = plantRule(s).tier;
    if (t == Tier::Hours || t == Tier::Seasons) m |= 1u << s;
  }
  return m;
}

static void test_tiers_have_spec_sizes() {
  int n[5] = {};
  for (uint8_t s = 0; s < kSpeciesCount; ++s) ++n[static_cast<int>(plantRule(s).tier)];
  TEST_ASSERT_EQUAL(32, kSpeciesCount);
  TEST_ASSERT_EQUAL(6, n[0]);  // common
  TEST_ASSERT_EQUAL(6, n[1]);  // hours and days
  TEST_ASSERT_EQUAL(8, n[2]);  // seasons
  TEST_ASSERT_EQUAL(6, n[3]);  // milestones
  TEST_ASSERT_EQUAL(6, n[4]);  // feats
}

static void test_windows() {
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::MorningGlory), at(4), kDeh));
  TEST_ASSERT_FALSE(windowOpen(idOf(Species::MorningGlory), at(8), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::MorningTulip), at(10), kDeh));
  TEST_ASSERT_FALSE(windowOpen(idOf(Species::MorningTulip), at(11), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::NoonSunflower), at(13), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::Chamomile), at(16), kDeh));
  TEST_ASSERT_FALSE(windowOpen(idOf(Species::Chamomile), at(17), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::QuietLavender), at(19), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::QuietLavender), at(3), kDeh));
  TEST_ASSERT_FALSE(windowOpen(idOf(Species::QuietLavender), at(4), kDeh));
  // Weekend by the 4 AM rule: Sat 12-12 02:00 still belongs to Friday.
  TEST_ASSERT_FALSE(windowOpen(idOf(Species::WeekendPoppy), at(2, 2026, 12, 12), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::WeekendPoppy), at(5, 2026, 12, 12), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::WeekendPoppy), at(2, 2026, 12, 14), kDeh));  // Sunday night
  // Seasons (northern months); winter wraps the year.
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::Snowdrop), at(10, 2027, 1, 15), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::Holly), at(10, 2027, 2, 28), kDeh));
  TEST_ASSERT_FALSE(windowOpen(idOf(Species::Holly), at(10, 2027, 3, 1), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::CherryBlossom), at(10, 2027, 5, 31), kDeh));
  TEST_ASSERT_TRUE(windowOpen(idOf(Species::Maple), at(10, 2027, 11, 30), kDeh));
  // Narrowest first: morning glory (4 h) before the tulip (7 h).
  TEST_ASSERT_TRUE(windowHours(idOf(Species::MorningGlory)) < windowHours(idOf(Species::MorningTulip)));
}

static void test_never_same_twice() {
  Rng r{1234};
  PickState st{};
  PickInput in = input(at(14), allWindowsFound());
  for (int i = 0; i < 500; ++i) {
    const uint8_t s = pickPlant(in, st, r);
    TEST_ASSERT_NOT_EQUAL(in.last, s);
    in.last = s;
  }
}

static void test_queue_first_oldest_first() {
  Rng r{7};
  PickState st{};
  queuePush(st, idOf(Species::Bluebell));
  queuePush(st, idOf(Species::Fiddlehead));
  queuePush(st, idOf(Species::Bluebell));  // no duplicates
  TEST_ASSERT_EQUAL(2, st.queueLen);
  TEST_ASSERT_EQUAL(idOf(Species::Bluebell), pickPlant(input(at(14)), st, r));
  // Undated: milestones only, so the fiddlehead comes first.
  TEST_ASSERT_EQUAL(idOf(Species::Fiddlehead), pickPlant(input(at(14), 0, kNoSpecies, false), st, r));
  // A found plant in the queue is passed over.
  TEST_ASSERT_EQUAL(idOf(Species::Fiddlehead), pickPlant(input(at(14), bit(Species::Bluebell)), st, r));
  queueRemove(st, idOf(Species::Bluebell));
  TEST_ASSERT_EQUAL(1, st.queueLen);
  TEST_ASSERT_EQUAL(idOf(Species::Fiddlehead), st.queue[0]);
}

static void test_window_guarantee() {
  // Noon on a winter weekday: sunflower (3 h), then the winter plants. The
  // sunflower is sure by its 3rd session in the window.
  for (uint32_t seed = 1; seed < 60; ++seed) {
    Rng r{seed};
    PickState st{};
    bool got = false;
    for (int i = 0; i < 3 && !got; ++i) got = pickPlant(input(at(12)), st, r) == idOf(Species::NoonSunflower);
    TEST_ASSERT_TRUE(got);
  }
  // A season plant is sure by its 5th session; the count carries over days.
  for (uint32_t seed = 1; seed < 60; ++seed) {
    Rng r{seed};
    PickState st{};
    const uint32_t hoursFound = bit(Species::NoonSunflower) | bit(Species::MorningTulip) | bit(Species::MorningGlory) |
                                bit(Species::Chamomile) | bit(Species::QuietLavender) | bit(Species::WeekendPoppy);
    bool got = false;
    for (int i = 0; i < 5 && !got; ++i) {
      const uint8_t s = pickPlant(input(at(12, 2026, 12, 9 + i), hoursFound), st, r);
      got = s == idOf(Species::Snowdrop) || s == idOf(Species::Holly);
    }
    TEST_ASSERT_TRUE(got);
  }
}

static void test_window_chance_is_about_one_in_three() {
  Rng r{99};
  int hits = 0;
  for (int i = 0; i < 3000; ++i) {
    PickState st{};
    // Only the sunflower open and unfound (other hours found, outside winter).
    const uint32_t found = allWindowsFound() & ~bit(Species::NoonSunflower);
    if (pickPlant(input(at(12, 2027, 7, 7), found), st, r) == idOf(Species::NoonSunflower)) ++hits;
  }
  TEST_ASSERT_INT_WITHIN(150, 1000, hits);
}

static void test_undated_only_common_and_milestones() {
  Rng r{5};
  PickState st{};
  const uint32_t found = 0xFFFFFFFFu;  // everything found
  for (int i = 0; i < 2000; ++i) {
    const uint8_t s = pickPlant(input(at(12), found, kNoSpecies, false), st, r);
    const Tier t = plantRule(s).tier;
    TEST_ASSERT_TRUE(t == Tier::Common || t == Tier::Milestones);
  }
  for (uint8_t s = 0; s < kSpeciesCount; ++s) TEST_ASSERT_EQUAL(0, st.windowCount[s]);
}

static void test_pool_weights() {
  // Everything found, at noon in July: common 6 x 10, sunflower 3, summer 2 x 2,
  // milestones and feats 12 x 0.2. Common should be about 60 / 69.4 = 86%.
  Rng r{2024};
  PickState st{};
  int common = 0, sunflower = 0, summer = 0, rare = 0, closed = 0;
  const int n = 40000;
  for (int i = 0; i < n; ++i) {
    const uint8_t s = pickPlant(input(at(12, 2027, 7, 7), 0xFFFFFFFFu), st, r);
    const Tier t = plantRule(s).tier;
    if (t == Tier::Common) ++common;
    else if (s == idOf(Species::NoonSunflower)) ++sunflower;
    else if (s == idOf(Species::Strawberry) || s == idOf(Species::WaterLily)) ++summer;
    else if (t == Tier::Milestones || t == Tier::Feats) ++rare;
    else ++closed;
  }
  TEST_ASSERT_EQUAL(0, closed);  // a found plant whose window is shut is never picked
  TEST_ASSERT_INT_WITHIN(800, n * 600 / 694, common);
  TEST_ASSERT_INT_WITHIN(300, n * 30 / 694, sunflower);
  TEST_ASSERT_INT_WITHIN(300, n * 40 / 694, summer);
  TEST_ASSERT_INT_WITHIN(250, n * 24 / 694, rare);
}

static void test_marks_odds() {
  Rng r{77};
  int mis = 0, paw = 0;
  const int n = 50000;
  for (int i = 0; i < n; ++i) {
    const Marks m = rollMarks(r);
    mis += m.misprint;
    paw += m.paw;
  }
  TEST_ASSERT_INT_WITHIN(250, n / 25, mis);
  TEST_ASSERT_INT_WITHIN(200, n / 40, paw);
}

// Ready's near-milestone line counts to the nearest unfound milestone.
static void test_sessions_to_next_milestone() {
  // UI review of PR 23: 9 finished reads 2, 10 reads 1, session 11 grows the fiddlehead.
  TEST_ASSERT_EQUAL_UINT32(4, sessionsToNextMilestone(7, 0));
  TEST_ASSERT_EQUAL_UINT32(2, sessionsToNextMilestone(9, 0));
  TEST_ASSERT_EQUAL_UINT32(1, sessionsToNextMilestone(10, 0));   // reached, not grown yet
  TEST_ASSERT_EQUAL_UINT32(1, sessionsToNextMilestone(12, 0));   // still queued
  TEST_ASSERT_EQUAL_UINT32(21, sessionsToNextMilestone(10, bit(Species::Fiddlehead)));  // ginkgo at 30
  uint32_t all = 0;
  for (uint8_t sp = 0; sp < kSpeciesCount; ++sp) all |= 1u << sp;
  TEST_ASSERT_EQUAL_UINT32(0, sessionsToNextMilestone(5, all));
  TEST_ASSERT_EQUAL_UINT32(0, sessionsToNextMilestone(2000, all));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_tiers_have_spec_sizes);
  RUN_TEST(test_windows);
  RUN_TEST(test_never_same_twice);
  RUN_TEST(test_queue_first_oldest_first);
  RUN_TEST(test_window_guarantee);
  RUN_TEST(test_window_chance_is_about_one_in_three);
  RUN_TEST(test_undated_only_common_and_milestones);
  RUN_TEST(test_pool_weights);
  RUN_TEST(test_marks_odds);
  RUN_TEST(test_sessions_to_next_milestone);
  return UNITY_END();
}

#include <unity.h>

#include "core/species.h"

using namespace core;

void setUp() {}
void tearDown() {}

static PickContext ctx(int hour) {
  PickContext c{};
  c.hour = hour;
  c.dayEndHour = 4;
  c.finishedTotal = 0;
  c.streak = 0;
  c.foundMask = 0;
  c.last = kNoSpecies;
  return c;
}

static void test_never_same_twice() {
  Rng r{1234};
  PickContext c = ctx(14);
  for (int i = 0; i < 500; ++i) {
    Species s = pickSpecies(c, r);
    TEST_ASSERT_NOT_EQUAL(c.last, static_cast<uint8_t>(s));
    c.last = static_cast<uint8_t>(s);
  }
}

static void test_time_gated_species() {
  Rng r{99};
  bool sawTulip = false, sawLavender = false;
  for (int i = 0; i < 400; ++i) {
    Species s = pickSpecies(ctx(14), r);
    TEST_ASSERT_TRUE(s != Species::MorningTulip && s != Species::QuietLavender);
    TEST_ASSERT_TRUE(static_cast<uint8_t>(s) < 4);  // no rare species while locked
    if (pickSpecies(ctx(8), r) == Species::MorningTulip) sawTulip = true;
    if (pickSpecies(ctx(19), r) == Species::QuietLavender) sawLavender = true;
    TEST_ASSERT_TRUE(pickSpecies(ctx(8), r) != Species::QuietLavender);
    TEST_ASSERT_TRUE(pickSpecies(ctx(19), r) != Species::MorningTulip);
  }
  TEST_ASSERT_TRUE(sawTulip);
  TEST_ASSERT_TRUE(sawLavender);
}

static void test_rare_unlock_is_next_plate() {
  Rng r{7};
  PickContext c = ctx(14);
  c.finishedTotal = 30;
  TEST_ASSERT_EQUAL(Species::MemoryGinkgo, pickSpecies(c, r));
  c.foundMask = 1u << static_cast<int>(Species::MemoryGinkgo);
  c.finishedTotal = 100;
  TEST_ASSERT_EQUAL(Species::CatTail, pickSpecies(c, r));
  c.streak = 6;
  TEST_ASSERT_NOT_EQUAL(Species::Catnip, pickSpecies(c, r));  // day 7 not reached yet
  c.streak = 7;
  TEST_ASSERT_EQUAL(Species::Catnip, pickSpecies(c, r));
}

static void test_found_rare_joins_pool() {
  Rng r{42};
  PickContext c = ctx(14);
  c.finishedTotal = 40;
  c.foundMask = 1u << static_cast<int>(Species::MemoryGinkgo);
  bool saw = false;
  for (int i = 0; i < 300 && !saw; ++i) saw = pickSpecies(c, r) == Species::MemoryGinkgo;
  TEST_ASSERT_TRUE(saw);
}

static void test_small_hours_are_evening() {
  // Under the 4 AM rule, 1 AM belongs to the evening before.
  Rng r{5};
  bool sawLavender = false;
  for (int i = 0; i < 400; ++i) {
    Species s = pickSpecies(ctx(1), r);
    TEST_ASSERT_TRUE(s != Species::MorningTulip);
    if (s == Species::QuietLavender) sawLavender = true;
  }
  TEST_ASSERT_TRUE(sawLavender);
  TEST_ASSERT_TRUE(isMorning(4, 4));
  TEST_ASSERT_FALSE(isMorning(3, 4));
  TEST_ASSERT_TRUE(isEvening(3, 4));
  TEST_ASSERT_FALSE(isEvening(4, 4));
  TEST_ASSERT_FALSE(isMorning(11, 4));
}

static void test_info_names() {
  TEST_ASSERT_EQUAL_STRING("Nepeta cataria", speciesInfo(Species::Catnip).latin);
  TEST_ASSERT_EQUAL_STRING("focus flower", speciesInfo(Species::FocusFlower).common);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_never_same_twice);
  RUN_TEST(test_time_gated_species);
  RUN_TEST(test_rare_unlock_is_next_plate);
  RUN_TEST(test_found_rare_joins_pool);
  RUN_TEST(test_small_hours_are_evening);
  RUN_TEST(test_info_names);
  return UNITY_END();
}

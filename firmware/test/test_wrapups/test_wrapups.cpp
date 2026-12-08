#include <unity.h>

#include "core/wrapups.h"

using namespace core;

static History* h;
static Settings s;

void setUp() {
  h = new History();
  s = Settings{};
}
void tearDown() { delete h; }

static LocalTime T(int y, int mo, int d, int hh, int mi = 0) { return localFromCivil(y, mo, d, hh, mi); }
static DayNum D(int y, int mo, int d) { return daysFromCivil(y, mo, d); }
static void addAt(LocalTime t) {
  Plate p{};
  p.start = static_cast<uint32_t>(t);
  p.minutes = 25;
  p.finished = 1;
  h->add(p, s.dailyGoal, s.dayEndHour);
}
static const uint8_t DAY = 1, WEEK = 2, MONTH = 4, YEAR = 8;

static void test_day_due_at_9pm_or_goal() {
  WrapupMarks m;
  // 2026-12-09 is a Wednesday, so no week wrap-up interferes.
  addAt(T(2026, 12, 9, 10));
  TEST_ASSERT_EQUAL(0, dueWrapups(T(2026, 12, 9, 20, 59), s, *h, m) & DAY);
  TEST_ASSERT_EQUAL(DAY, dueWrapups(T(2026, 12, 9, 21), s, *h, m) & DAY);
  TEST_ASSERT_EQUAL(DAY, dueWrapups(T(2026, 12, 10, 1), s, *h, m) & DAY);  // still that evening
  markSeen(Wrapup::Day, T(2026, 12, 9, 21), s, *h, m);
  TEST_ASSERT_EQUAL(0, dueWrapups(T(2026, 12, 9, 22), s, *h, m) & DAY);
  // Goal met early in the day shows straight away.
  s.dailyGoal = 2;
  addAt(T(2026, 12, 10, 9));
  addAt(T(2026, 12, 10, 10));
  TEST_ASSERT_EQUAL(DAY, dueWrapups(T(2026, 12, 10, 10, 30), s, *h, m) & DAY);
}

static void test_empty_day_skipped() {
  WrapupMarks m;
  TEST_ASSERT_EQUAL(0, dueWrapups(T(2026, 12, 9, 22), s, *h, m));
}

static void test_missed_day_catches_up_next_morning() {
  WrapupMarks m;
  addAt(T(2026, 12, 9, 10));
  TEST_ASSERT_EQUAL(DAY, dueWrapups(T(2026, 12, 10, 8), s, *h, m) & DAY);
}

static void test_week_on_last_evening() {
  WrapupMarks m;
  addAt(T(2026, 12, 8, 10));  // Tue; week Sun 6th .. Sat 12th
  TEST_ASSERT_EQUAL(0, dueWrapups(T(2026, 12, 12, 20), s, *h, m) & WEEK);
  TEST_ASSERT_EQUAL(WEEK, dueWrapups(T(2026, 12, 12, 21), s, *h, m) & WEEK);
  markSeen(Wrapup::Week, T(2026, 12, 12, 21), s, *h, m);
  TEST_ASSERT_EQUAL(0, dueWrapups(T(2026, 12, 14, 21), s, *h, m) & WEEK);
}

static void test_month_on_first_evening() {
  WrapupMarks m;
  addAt(T(2026, 11, 20, 10));
  TEST_ASSERT_EQUAL(0, dueWrapups(T(2026, 12, 1, 12), s, *h, m) & MONTH);
  TEST_ASSERT_EQUAL(MONTH, dueWrapups(T(2026, 12, 1, 21), s, *h, m) & MONTH);
  markSeen(Wrapup::Month, T(2026, 12, 1, 21), s, *h, m);
  TEST_ASSERT_EQUAL(0, dueWrapups(T(2026, 12, 2, 21), s, *h, m) & MONTH);
}

static void test_year_on_new_years_eve() {
  WrapupMarks m;
  addAt(T(2026, 3, 3, 10));
  TEST_ASSERT_EQUAL(0, dueWrapups(T(2026, 12, 31, 20), s, *h, m) & YEAR);
  TEST_ASSERT_EQUAL(YEAR, dueWrapups(T(2026, 12, 31, 21), s, *h, m) & YEAR);
  TEST_ASSERT_EQUAL(YEAR, dueWrapups(T(2027, 1, 5, 12), s, *h, m) & YEAR);  // catch-up
  markSeen(Wrapup::Year, T(2027, 1, 5, 12), s, *h, m);
  TEST_ASSERT_EQUAL(0, dueWrapups(T(2027, 1, 6, 12), s, *h, m) & YEAR);
}

// Review F3: after the clock jumps a year ahead and back, the real year
// wrap-up still shows on New Year's Eve.
static void test_marks_clamped_after_clock_moves_back() {
  WrapupMarks m;
  addAt(T(2026, 12, 7, 10));
  // Clock set to 8 Dec 2027 by mistake: the 2026 year wrap-up is due and seen.
  TEST_ASSERT_EQUAL(YEAR, dueWrapups(T(2027, 12, 8, 10), s, *h, m) & YEAR);
  markSeen(Wrapup::Year, T(2027, 12, 8, 10), s, *h, m);
  markSeen(Wrapup::Day, T(2027, 12, 8, 22), s, *h, m);
  TEST_ASSERT_EQUAL(2026, m.year);
  // Back to 8 Dec 2026.
  TEST_ASSERT_TRUE(clampMarks(T(2026, 12, 8, 10), s, *h, m));
  TEST_ASSERT_EQUAL(2024, m.year);  // just before the 2025 target
  TEST_ASSERT_EQUAL(D(2026, 12, 6), m.day);
  TEST_ASSERT_FALSE(clampMarks(T(2026, 12, 8, 10), s, *h, m));  // nothing more to pull back
  TEST_ASSERT_EQUAL(YEAR, dueWrapups(T(2026, 12, 31, 21), s, *h, m) & YEAR);
  // Yesterday's day wrap-up (already due before the jump) stays due.
  TEST_ASSERT_EQUAL(DAY, dueWrapups(T(2026, 12, 8, 10), s, *h, m) & DAY);
}

static void test_month_keys() {
  TEST_ASSERT_EQUAL(daysFromCivil(2026, 12, 1), monthFirstDay(2026 * 12 + 11));
  TEST_ASSERT_EQUAL(daysFromCivil(2026, 12, 31), monthLastDay(2026 * 12 + 11));
  TEST_ASSERT_EQUAL(daysFromCivil(2027, 1, 1), monthFirstDay(2026 * 12 + 12));
}

static void test_day_end_hour_is_clamped() {
  Settings t;
  t.dayEndHour = 23;
  TEST_ASSERT_TRUE(t.sanitize());
  TEST_ASSERT_EQUAL(kMaxDayEndHour, t.dayEndHour);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_day_due_at_9pm_or_goal);
  RUN_TEST(test_empty_day_skipped);
  RUN_TEST(test_missed_day_catches_up_next_morning);
  RUN_TEST(test_week_on_last_evening);
  RUN_TEST(test_month_on_first_evening);
  RUN_TEST(test_year_on_new_years_eve);
  RUN_TEST(test_marks_clamped_after_clock_moves_back);
  RUN_TEST(test_month_keys);
  RUN_TEST(test_day_end_hour_is_clamped);
  return UNITY_END();
}

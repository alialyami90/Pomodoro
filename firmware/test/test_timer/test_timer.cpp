#include <unity.h>

#include "core/timer.h"

using namespace core;

static const uint32_t MIN = 60000u;
static Settings s;

void setUp() { s = Settings{}; }
void tearDown() {}

static void test_full_cycle_short_break() {
  Timer t(s);
  TEST_ASSERT_EQUAL(Mode::Ready, t.mode());
  TEST_ASSERT_EQUAL(25u * 60u, t.remainingSec(0));
  TEST_ASSERT_EQUAL(Event::FocusStarted, t.start(1000));
  TEST_ASSERT_EQUAL(25u * 60u, t.remainingSec(1000));
  TEST_ASSERT_EQUAL(Event::None, t.tick(1000 + 25 * MIN - 1));
  TEST_ASSERT_EQUAL(1u, t.remainingSec(1000 + 25 * MIN - 1));
  TEST_ASSERT_EQUAL(Event::FocusFinished, t.tick(1000 + 25 * MIN));
  TEST_ASSERT_EQUAL(Mode::Pressed, t.mode());
  TEST_ASSERT_EQUAL(25, t.lastFocusMinutes());
  TEST_ASSERT_EQUAL(Event::BreakStarted, t.beginBreak(1000 + 25 * MIN, 1));
  TEST_ASSERT_EQUAL(Mode::ShortBreak, t.mode());
  TEST_ASSERT_EQUAL(5u * 60u, t.remainingSec(1000 + 25 * MIN));
  TEST_ASSERT_EQUAL(Event::BreakEnded, t.tick(1000 + 30 * MIN));
  TEST_ASSERT_EQUAL(Mode::Ready, t.mode());
}

static void test_long_break_every_nth() {
  Timer t(s);
  t.start(0);
  t.tick(25 * MIN);
  t.beginBreak(25 * MIN, 4);
  TEST_ASSERT_EQUAL(Mode::LongBreak, t.mode());
  TEST_ASSERT_EQUAL(15u * 60u, t.remainingSec(25 * MIN));
  s.longEvery = 3;
  Timer u(s);
  u.start(0);
  u.tick(25 * MIN);
  u.beginBreak(25 * MIN, 4);
  TEST_ASSERT_EQUAL(Mode::ShortBreak, u.mode());
}

static void test_pause_resume_keeps_time() {
  Timer t(s);
  t.start(0);
  TEST_ASSERT_EQUAL(Event::Paused, t.pause(10 * MIN));
  TEST_ASSERT_EQUAL(15u * 60u, t.remainingSec(20 * MIN));  // frozen while paused
  TEST_ASSERT_EQUAL(Event::None, t.tick(20 * MIN));
  TEST_ASSERT_EQUAL(Event::Resumed, t.resume(20 * MIN));
  TEST_ASSERT_EQUAL(15u * 60u, t.remainingSec(20 * MIN));
  TEST_ASSERT_EQUAL(Event::None, t.tick(35 * MIN - 1));
  TEST_ASSERT_EQUAL(Event::FocusFinished, t.tick(35 * MIN));
}

static void test_pause_too_long_abandons() {
  Timer t(s);
  t.start(0);
  t.pause(7 * MIN);
  TEST_ASSERT_EQUAL(Event::None, t.tick(7 * MIN + Timer::kMaxPauseMs - 1));
  TEST_ASSERT_EQUAL(Event::FocusAbandoned, t.tick(7 * MIN + Timer::kMaxPauseMs));
  TEST_ASSERT_EQUAL(Mode::Ready, t.mode());
  TEST_ASSERT_EQUAL(7, t.lastFocusMinutes());
}

static void test_end_early_only_when_paused() {
  Timer t(s);
  t.start(0);
  TEST_ASSERT_EQUAL(Event::None, t.endEarly(MIN));
  t.pause(MIN * 3);
  TEST_ASSERT_EQUAL(Event::FocusAbandoned, t.endEarly(MIN * 4));
  TEST_ASSERT_EQUAL(Mode::Ready, t.mode());
}

static void test_press_early_last_five_minutes_only() {
  Timer t(s);
  t.start(0);
  TEST_ASSERT_FALSE(t.canPressEarly(19 * MIN));
  TEST_ASSERT_EQUAL(Event::None, t.pressEarly(19 * MIN));
  TEST_ASSERT_TRUE(t.canPressEarly(20 * MIN));
  TEST_ASSERT_EQUAL(Event::FocusFinished, t.pressEarly(22 * MIN));
  TEST_ASSERT_EQUAL(22, t.lastFocusMinutes());
}

static void test_settings_change_applies_next_session() {
  Timer t(s);
  t.start(0);
  s.focusMin = 50;
  TEST_ASSERT_EQUAL(25u * 60u, t.remainingSec(0));
  t.tick(25 * MIN);
  s.shortMin = 10;
  t.beginBreak(25 * MIN, 1);
  TEST_ASSERT_EQUAL(10u * 60u, t.remainingSec(25 * MIN));
  TEST_ASSERT_EQUAL(Event::BreakSkipped, t.skipBreak(26 * MIN));  // no bell on a manual skip (F11)
  t.start(26 * MIN);
  TEST_ASSERT_EQUAL(50u * 60u, t.remainingSec(26 * MIN));
}

static void test_millis_wraparound() {
  Timer t(s);
  const uint32_t start = 0xFFFFFFFFu - 2 * MIN;
  t.start(start);
  TEST_ASSERT_EQUAL(Event::None, t.tick(start + 10 * MIN));  // wrapped
  TEST_ASSERT_EQUAL(15u * 60u, t.remainingSec(start + 10 * MIN));
  TEST_ASSERT_EQUAL(Event::FocusFinished, t.tick(start + 25 * MIN));
}

static void test_progress() {
  Timer t(s);
  TEST_ASSERT_EQUAL(0, t.progressPermille(0));
  t.start(0);
  TEST_ASSERT_EQUAL(500, t.progressPermille(12 * MIN + 30000));
}

static void test_commands_rejected_in_wrong_mode() {
  Timer t(s);
  TEST_ASSERT_EQUAL(Event::None, t.pause(0));
  TEST_ASSERT_EQUAL(Event::None, t.resume(0));
  TEST_ASSERT_EQUAL(Event::None, t.skipBreak(0));
  TEST_ASSERT_EQUAL(Event::None, t.beginBreak(0, 1));
  t.start(0);
  TEST_ASSERT_EQUAL(Event::None, t.start(1));
  TEST_ASSERT_EQUAL(Event::None, t.skipBreak(1));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_full_cycle_short_break);
  RUN_TEST(test_long_break_every_nth);
  RUN_TEST(test_pause_resume_keeps_time);
  RUN_TEST(test_pause_too_long_abandons);
  RUN_TEST(test_end_early_only_when_paused);
  RUN_TEST(test_press_early_last_five_minutes_only);
  RUN_TEST(test_settings_change_applies_next_session);
  RUN_TEST(test_millis_wraparound);
  RUN_TEST(test_progress);
  RUN_TEST(test_commands_rejected_in_wrong_mode);
  return UNITY_END();
}

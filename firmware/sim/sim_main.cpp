// Flora of Focus PC simulator: runs the real app + screens against LVGL with
// a fake clock and writes a screenshot of each step (PPM, 320x240).
//   flora_sim <out_dir>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "app/app.h"
#include "lvgl.h"
#include "ui/assets/herb_species.h"
#include "ui/plant_text.h"
#include "ui/plate_view.h"
#include "ui/theme.h"
#include "ui/screens.h"

namespace {

constexpr int W = 320, H = 240;
uint16_t fb[W * H];
uint32_t gMillis = 0;
core::LocalTime gLocal = core::localFromCivil(2026, 12, 8, 10, 0);

void flush(lv_display_t* d, const lv_area_t* a, uint8_t* px) {
  const uint16_t* src = reinterpret_cast<const uint16_t*>(px);
  for (int y = a->y1; y <= a->y2; ++y)
    for (int x = a->x1; x <= a->x2; ++x) fb[y * W + x] = *src++;
  lv_display_flush_ready(d);
}

// Scripted touch: press at (x, y) for `holdMs`.
struct Touch {
  bool down = false;
  int x = 0, y = 0;
} gTouch;

void readTouch(lv_indev_t*, lv_indev_data_t* d) {
  d->point.x = gTouch.x;
  d->point.y = gTouch.y;
  d->state = gTouch.down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

bool gClockValid = true;
int gBacklight = 100;
int gBells = 0;
int gSounds[8] = {};
int gHistorySaves = 0;
int gSettingsSaves = 0;
bool gSaveFailed = false;  // like Storage::failed(): set by a failed save, cleared by a good one
bool gFailNextSave = false;
bool gSetupActive = false;
uint32_t gSetupAtMs = 0;
bool gErased = false;

class SimPlatform : public app::Platform {
 public:
  uint32_t millis() override { return gMillis; }
  core::LocalTime localNow() override { return gLocal; }
  uint32_t random() override { return 12345; }
  void play(app::Sound s) override {
    if (s == app::Sound::Bell || s == app::Sound::BellAndPress) ++gBells;
    ++gSounds[static_cast<int>(s)];
    printf("  [sound %d]\n", static_cast<int>(s));
  }
  void setBacklight(uint8_t pct) override {
    gBacklight = pct;
    printf("  [backlight %u%%]\n", pct);
  }
  void savePlate(const core::History&, const core::Plate& p, int) override {
    printf("  [save plate species=%u finished=%u min=%u]\n", p.species, p.finished, p.minutes);
  }
  void savePending(const core::PendingPlate&) override {}
  void clearPending() override {}
  void saveSettings(const core::Settings&) override {
    ++gSettingsSaves;
    gSaveFailed = gFailNextSave;
    gFailNextSave = false;
  }
  bool saveFailed() override { return gSaveFailed; }
  void saveMarks(const core::WrapupMarks&) override {}
  void saveHistory(const core::History&, int) override { ++gHistorySaves; }
  void eraseHistory() override { gErased = true; }
  bool clockValid() override { return gClockValid; }
  void setLocalTime(core::LocalTime) override {}
  void startWifiSetup() override {
    gSetupActive = true;
    gSetupAtMs = gMillis;
  }
  void stopWifiSetup() override { gSetupActive = false; }
  uint32_t setupMsLeft() override {
    if (!gSetupActive) return 0;
    const uint32_t gone = gMillis - gSetupAtMs;
    return gone >= 600000u ? 0 : 600000u - gone;
  }
  int8_t batteryPercent() override { return 82; }
  const char* wifiName() override { return "Greenhouse"; }
  const char* timeZoneName() override { return "Europe/Berlin"; }
};

int64_t gLocalShift = 0;

void advance(uint32_t ms, app::App& a) {
  // Advance in 10 ms LVGL steps, but app/timer time jumps in bigger steps for speed.
  const uint32_t step = ms > 2000 ? 1000 : 10;
  for (uint32_t t = 0; t < ms; t += step) {
    gMillis += step;
    gLocal += 0;  // local seconds follow millis below
    lv_tick_inc(step);
    a.update();
    lv_timer_handler();
  }
  gLocal = core::localFromCivil(2026, 12, 8, 10, 0) + gLocalShift + gMillis / 1000;
}

// Horizontal swipe from x0 to x1 at height y.
void swipe(int x0, int x1, int y, app::App& a) {
  gTouch = {true, x0, y};
  advance(20, a);
  const int steps = 8;
  for (int i = 1; i <= steps; ++i) {
    gTouch.x = x0 + (x1 - x0) * i / steps;
    advance(10, a);
  }
  gTouch.down = false;
  advance(100, a);
}

void settle(app::App& a) {
  for (int i = 0; i < 120; ++i) {
    lv_tick_inc(10);
    gMillis += 10;
    a.update();
    lv_timer_handler();
  }
}

void tap(int x, int y, app::App& a, uint32_t holdMs = 80) {
  gTouch = {true, x, y};
  advance(holdMs, a);
  gTouch.down = false;
  advance(50, a);
}

std::string gOut;
int gShot = 0;

void shot(const char* name) {
  lv_obj_invalidate(lv_screen_active());
  lv_refr_now(nullptr);
  char path[512];
  snprintf(path, sizeof(path), "%s/%02d-%s.ppm", gOut.c_str(), ++gShot, name);
  if (getenv("SIM_HEAP")) {
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    printf("heap %s: used %u peak %u\n", name, (unsigned)(mon.total_size - mon.free_size), (unsigned)mon.max_used);
  }
  FILE* f = fopen(path, "wb");
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  for (int i = 0; i < W * H; ++i) {
    const uint16_t c = fb[i];
    const uint8_t rgb[3] = {static_cast<uint8_t>(((c >> 11) & 0x1F) * 255 / 31),
                            static_cast<uint8_t>(((c >> 5) & 0x3F) * 255 / 63),
                            static_cast<uint8_t>((c & 0x1F) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
  printf("%s\n", path);
}

}  // namespace

int main(int argc, char** argv) {
  gOut = argc > 1 ? argv[1] : ".";
  lv_init();
  lv_display_t* d = lv_display_create(W, H);
  static uint8_t buf[W * 40 * 2];
  lv_display_set_buffers(d, buf, nullptr, sizeof(buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(d, flush);
  lv_indev_t* in = lv_indev_create();
  lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(in, readTouch);

  SimPlatform plat;
  app::App* a = nullptr;
  struct Fwd : ui::Actions {
    app::App** a;
    void onStart() override { (*a)->onStart(); }
    void onPause() override { (*a)->onPause(); }
    void onResume() override { (*a)->onResume(); }
    void onStopAsked() override { (*a)->onStopAsked(); }
    void onStopNow() override { (*a)->onStopNow(); }
    void onFinishAsked() override { (*a)->onFinishAsked(); }
    void onFinishNow() override { (*a)->onFinishNow(); }
    void onKeepGoing() override { (*a)->onKeepGoing(); }
    void onSkipBreak() override { (*a)->onSkipBreak(); }
    void onAddToCollection() override { (*a)->onAddToCollection(); }
    void onOpenHistory() override { (*a)->onOpenHistory(); }
    void onOpenPlants() override { (*a)->onOpenPlants(); }
    void onOpenSettings() override { (*a)->onOpenSettings(); }
    void onBackToReady() override { (*a)->onBackToReady(); }
    void onSwipe(int d) override { (*a)->onSwipe(d); }
    void onPrevPage() override { (*a)->onPrevPage(); }
    void onNextPage() override { (*a)->onNextPage(); }
    void onMoreSessions() override { (*a)->onMoreSessions(); }
    void onBackToToday() override { (*a)->onBackToToday(); }
    void onPrevSession() override { (*a)->onPrevSession(); }
    void onNextSession() override { (*a)->onNextSession(); }
    void onCell(uint8_t c) override { (*a)->onCell(c); }
    void onStep(uint8_t f, int d) override { (*a)->onStep(f, d); }
    void onChimeChange() override { (*a)->onChimeChange(); }
    void onClockFormat(uint8_t h) override { (*a)->onClockFormat(h); }
    void onPlantCell(uint8_t c) override { (*a)->onPlantCell(c); }
    void onBackToPlants() override { (*a)->onBackToPlants(); }
    void onBackToSettings() override { (*a)->onBackToSettings(); }
    void onTryAgain() override { (*a)->onTryAgain(); }
    void onResetHeld() override { (*a)->onResetHeld(); }
    void onWifiRow() override { (*a)->onWifiRow(); }
    void onTimeZoneRow() override { (*a)->onTimeZoneRow(); }
    void onSetTimeByHand() override { (*a)->onSetTimeByHand(); }
    void onSaveTime() override { (*a)->onSaveTime(); }
  } fwd;
  fwd.a = &a;
  ui::Screens screens(fwd);
  app::App app(plat, screens);
  a = &app;

  // Past weeks so the wrap-ups have something to show: Oct and Nov 2026, Dec 1-7.
  // Species include ginkgo and cattail (so no rare one is forced), never catnip, and
  // Dec 2 is empty so the streak stays under 7.
  {
    uint32_t seed = 7;
    for (int day = core::daysFromCivil(2026, 10, 12); day < core::daysFromCivil(2026, 12, 8); ++day) {
      seed = seed * 1103515245u + 12345u;
      const core::Date c = core::civilFromDays(day);
      if (c.month == 12 && c.day == 2) continue;
      int n = static_cast<int>((seed >> 16) % 7);
      if (c.month == 10) n /= 2;
      if (core::weekday(day) == 0 && n > 1) n = 1;
      for (int k = 0; k < n; ++k) {
        core::Plate p{};
        p.start = static_cast<uint32_t>(core::localFromCivil(c.year, c.month, c.day, 8 + k * 1, 15 * (k % 2)));
        p.minutes = 25;
        p.species = static_cast<uint8_t>((day + k) % 8);
        p.finished = (k == 3) ? 0 : 1;
        app.history().add(p, 8, 4);
      }
    }
  }
  for (int i = 0; i < 2; ++i) {
    core::Plate p{};
    p.start = static_cast<uint32_t>(core::localFromCivil(2026, 12, 8, 7 + i, 0));
    p.minutes = 25;
    p.species = static_cast<uint8_t>(i);
    p.finished = 1;
    app.history().add(p, 8, 4);
  }
  {
    const core::LocalTime t0 = core::localFromCivil(2026, 12, 8, 10, 0);
    for (int w = 0; w < 4; ++w)
      core::markSeen(static_cast<core::Wrapup>(w), t0, app.settings(), app.history(), app.marks());
  }
  app.begin(nullptr);
  settle(app);
  shot("ready");

  int fails = 0;
  auto check = [&](bool ok, const char* what) {
    if (!ok) {
      fprintf(stderr, "FAIL: %s\n", what);
      ++fails;
    }
  };

  tap(218, 136, app);  // Start timer
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Focus, "Start timer starts the focus");
  shot("focus-start");
  advance(18u * 60u * 1000u, app);
  settle(app);
  shot("focus-18min");

  tap(183, 196, app);  // pause
  settle(app);
  advance(2u * 60u * 1000u, app);
  settle(app);
  shot("paused");
  // Stop is a plain tap with a question; keep going goes back to Paused.
  tap(262, 196, app);  // stop
  settle(app);
  check(screens.kind() == ui::Screens::Kind::StopQuestion && app.timer().mode() == core::Mode::Paused,
        "stop on Paused asks first and stops nothing");
  shot("stop-this-session");
  tap(228, 172, app);  // keep going
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Paused, "keep going on Stop this session? goes back to Paused");
  tap(187, 196, app);  // resume
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Focus && app.timer().mode() == core::Mode::Focus, "resume");
  advance(3u * 60u * 1000u, app);
  settle(app);
  shot("focus-21min-finish");
  tap(259, 196, app);  // finish -> Finish early?
  settle(app);
  check(screens.kind() == ui::Screens::Kind::FinishEarly, "finish in the last 5 minutes asks first");
  shot("finish-early");
  tap(228, 154, app);  // keep going
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Focus, "keep going on Finish early? goes back to Focus");
  app.onTouch();
  gSounds[static_cast<int>(app::Sound::BellAndPress)] = 0;
  advance(4u * 60u * 1000u - 3000, app);  // almost time up
  for (int i = 0; i < 40 && screens.kind() != ui::Screens::Kind::NewPlant && screens.kind() != ui::Screens::Kind::Break; ++i) advance(500, app);
  settle(app);
  shot("short-break-or-new-plant");
  if (screens.kind() == ui::Screens::Kind::NewPlant) {
    tap(228, 194, app);  // add to collection
    settle(app);
    shot("short-break");
  } else {
    check(gSounds[static_cast<int>(app::Sound::BellAndPress)] == 1, "focus end: the bell with the thunk");
  }
  for (int i = 0; i < 40 && screens.kind() != ui::Screens::Kind::Ready; ++i) advance(30000, app);  // break over
  settle(app);
  shot("ready-after-break");

  // Long break after the 4th plate of the day.
  tap(218, 136, app);
  advance(25u * 60u * 1000u - 3000, app);
  for (int i = 0; i < 40 && screens.kind() == ui::Screens::Kind::Focus; ++i) advance(500, app);
  settle(app);
  if (screens.kind() == ui::Screens::Kind::NewPlant) {
    shot("new-plant");
    tap(228, 194, app);
    settle(app);
  }
  shot(screens.kind() == ui::Screens::Kind::Break ? "long-break" : "break-2");
  for (int i = 0; i < 60 && screens.kind() != ui::Screens::Kind::Ready; ++i) advance(30000, app);
  settle(app);

  // 9:05 PM: the day wrap-up is due; pretend last week's was never seen so two are due.
  app.marks().week = INT32_MIN;
  gLocalShift = core::localFromCivil(2026, 12, 8, 21, 5) - (core::localFromCivil(2026, 12, 8, 10, 0) + gMillis / 1000);
  tap(160, 230, app);  // wake the screen
  advance(2000, app);
  settle(app);
  shot("wrapup-auto-week");
  swipe(260, 60, 120, app);  // next: month (November)
  settle(app);
  shot("wrapup-month");
  tap(30, 14, app);  // ‹ READY
  settle(app);
  shot("ready-unseen-dot");  // the day wrap-up is still unseen
  tap(59, 212, app);  // history -> wrap-ups opening on today
  settle(app);
  shot("wrapup-day");
  tap(292, 22, app);  // › in the header
  settle(app);
  tap(292, 22, app);
  settle(app);
  tap(292, 22, app);
  settle(app);
  shot("wrapup-year");
  swipe(260, 60, 120, app);  // past the last page: stays on Year
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Wrapup, "History: no page past Year");
  tap(30, 14, app);
  settle(app);
  tap(160, 212, app);  // plants (the old species page until part 4)
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Plants, "plants button opens the plants page");
  shot("plants-first-look");
  tap(30, 14, app);
  settle(app);
  tap(261, 212, app);  // settings
  settle(app);
  tap(50, 71, app);  // focus +
  settle(app);
  shot("settings-timings");
  swipe(260, 60, 120, app);
  settle(app);
  shot("settings-device");
  tap(30, 14, app);  // ‹ timer
  settle(app);
  gClockValid = false;     // as on a board whose clock was lost
  app.onClockSyncFailed(); // the home Wi-Fi did not answer: Welcome opens the setup network
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Welcome, "a failed clock sync on Ready opens Welcome");
  shot("welcome-wifi");
  tap(216, 210, app);      // set time by hand
  settle(app);
  tap(120, 71, app);       // month +
  settle(app);
  shot("set-time");
  tap(30, 14, app);        // ‹ READY without saving
  settle(app);
  shot("ready-clock-not-set");
  tap(211, 110, app);  // "set clock to save ›"
  settle(app);
  check(screens.kind() == ui::Screens::Kind::SetTime, "set clock to save opens Set the time");
  gClockValid = true;
  tap(30, 14, app);  // ‹ READY
  settle(app);

  // F4: with yesterday's day and last week's folio unseen, the date opens the
  // biggest due one (the week). Only that is marked seen; the day stays due.
  app.marks().day = INT32_MIN;
  app.marks().week = INT32_MIN;
  const uint8_t kDay = 1, kWeek = 2;
  check((core::dueWrapups(gLocal, app.settings(), app.history(), app.marks()) & (kDay | kWeek)) == (kDay | kWeek),
        "F4 setup: day and week wrap-ups due");
  app.onOpenHistory();
  settle(app);
  const uint8_t dueAfter = core::dueWrapups(gLocal, app.settings(), app.history(), app.marks());
  check(!(dueAfter & kWeek), "F4: the week folio on screen is marked seen");
  check(dueAfter & kDay, "F4: the day wrap-up not on screen stays due");
  app.onBackToReady();
  settle(app);

  // F5: Ready left on overnight shows the new day.
  for (int w = 0; w < 4; ++w)
    core::markSeen(static_cast<core::Wrapup>(w), gLocal, app.settings(), app.history(), app.marks());
  app.onBackToReady();
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Ready, "F5 setup: on Ready before the day change");
  lv_refr_now(nullptr);
  std::vector<uint16_t> before(fb, fb + W * H);
  gLocalShift += 86400;
  // Nothing due on the new day, so no wrap-up pops up over Ready.
  for (int w = 0; w < 4; ++w)
    core::markSeen(static_cast<core::Wrapup>(w), gLocal + 86400, app.settings(), app.history(), app.marks());
  advance(2000, app);
  settle(app);
  lv_refr_now(nullptr);
  check(screens.kind() == ui::Screens::Kind::Ready, "F5 setup: still on Ready");
  check(memcmp(before.data(), fb, W * H * 2) != 0, "F5: Ready redrawn after the day change");
  app.onBackToReady();
  settle(app);

  // F13: dimming never brightens a low setting.
  app.settings().brightness = 10;
  app.onTouch();
  advance(3u * 60u * 1000u, app);
  check(gBacklight > 0 && gBacklight <= 5, "F13: dim level at most half of brightness 10");
  check(app.onTouch(), "F13: first tap on the dimmed screen only wakes it");

  // F11 and F9: a break ended by a tap on skip, or by closing the book, rings no bell.
  auto toBreak = [&]() {
    app.onTouch();
    app.onBackToReady();
    settle(app);
    app.onStart();
    advance(26u * 60u * 1000u, app);
    if (screens.kind() == ui::Screens::Kind::NewPlant) app.onAddToCollection();
    settle(app);
    return app.timer().isBreak();
  };
  app.settings().brightness = 80;
  check(toBreak(), "F11 setup: in a break");
  gBells = 0;
  app.onSkipBreak();
  settle(app);
  check(gBells == 0, "F11: no bell on a manual skip");
  check(toBreak(), "F9 setup: in a break");
  gBells = 0;
  app.onLid(true);
  advance(20u * 60u * 1000u, app);
  check(app.timer().mode() == core::Mode::Ready, "F9: closing the book ends the break");
  check(gBells == 0 && gBacklight == 0, "F9: quietly, and the screen sleeps");
  app.onLid(false);
  settle(app);

  // New plant (critique, replaces F10's 10 s wait): on an empty history the
  // first finished session is always a new plant. It stays until tapped while
  // the break runs under it; at break end the bell rings and it says BREAK OVER.
  app.onTouch();
  app.onBackToReady();
  settle(app);
  app.history().clear();
  app.onStart();
  advance(26u * 60u * 1000u, app);
  check(screens.kind() == ui::Screens::Kind::NewPlant && app.timer().isBreak(),
        "New plant: shown with the break running under it");
  advance(60000, app);
  check(screens.kind() == ui::Screens::Kind::NewPlant, "New plant: stays until tapped");
  gBells = 0;
  advance(5u * 60u * 1000u, app);
  settle(app);
  check(app.timer().mode() == core::Mode::Ready && screens.kind() == ui::Screens::Kind::NewPlant && gBells == 1,
        "New plant: at break end the bell rings and it stays");
  shot("new-plant-break-over");
  tap(228, 194, app);  // add to collection
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Ready, "New plant after the break: the button goes to Ready");
  // Book closed during focus: the break began inside; opening shows New plant.
  app.history().clear();
  app.onStart();
  app.onLid(true);
  advance(26u * 60u * 1000u, app);
  check(app.timer().isBreak(), "lid closed at focus end: the break keeps running");
  app.onLid(false);
  settle(app);
  check(screens.kind() == ui::Screens::Kind::NewPlant, "lid opened: New plant is waiting");
  tap(228, 194, app);
  settle(app);
  check(screens.kind() == ui::Screens::Kind::Break, "add to collection during the break shows the break");
  app.onSkipBreak();
  settle(app);

  // Replay: focus ends on a dimmed screen. The break keeps it dim; the waking
  // touch brightens it and replays the press with its thunk, once.
  {
    app.onTouch();
    for (int i = 0; i < 8; ++i) {  // until a session grows a plant already found
      app.onStart();
      advance(26u * 60u * 1000u, app);
      if (screens.kind() != ui::Screens::Kind::NewPlant) break;
      app.onAddToCollection();
      app.onSkipBreak();
      app.onTouch();
    }
    check(screens.kind() == ui::Screens::Kind::Break, "replay setup: on the break");
    check(gBacklight < 80, "replay: a break that began dimmed stays dim");
    const int presses = gSounds[static_cast<int>(app::Sound::Press)];
    check(app.onTouch(), "replay: the first touch only wakes");
    advance(1000, app);
    check(gBacklight == 80, "replay: the touch brightens the screen");
    check(gSounds[static_cast<int>(app::Sound::Press)] == presses + 1, "replay: the thunk plays with the replay");
    app.onTouch();
    advance(1000, app);
    check(gSounds[static_cast<int>(app::Sound::Press)] == presses + 1, "replay: only once per break");
    app.onSkipBreak();
    settle(app);
  }

  // Stop now: the session stays as an unfinished one and counts nothing.
  {
    app.onTouch();
    const core::DaySummary before = app.history().day(core::logicalDay(gLocal, 4));
    app.onStart();
    advance(3u * 60u * 1000u, app);
    app.onPause();
    app.onStopAsked();
    settle(app);
    shot("stop-question");
    app.onStopNow();
    settle(app);
    const core::DaySummary after = app.history().day(core::logicalDay(gLocal, 4));
    check(screens.kind() == ui::Screens::Kind::Ready && after.sketches == before.sketches + 1 &&
              after.plates == before.plates,
          "stop now: an unfinished session, nothing counted");
  }

  // F25: reference "Unfinished sketch": 5 finished, goal 8, 1 sketch gives
  // five plates, two empty boxes, then the sketch in the eighth cell.
  {
    app.onTouch();
    app.history().clear();
    const core::LocalTime base = gLocal - 6 * 3600;
    for (int k = 0; k < 6; ++k) {
      core::Plate p{};
      p.start = static_cast<uint32_t>(base + k * 1800);
      p.minutes = 25;
      p.species = static_cast<uint8_t>(k % 8);
      p.finished = k == 5 ? 0 : 1;  // the last one is a sketch
      app.history().add(p, 8, 4);
    }
    check(screens.kind() == ui::Screens::Kind::Ready, "F25 setup: on Ready");
    tap(59, 212, app);  // history -> opening on today
    settle(app);
    shot("wrapup-day-sketch");
    static ui::WrapupModel m;
    m = ui::WrapupModel{};
    app.wrapupModel(m);
    bool order = m.cellCount == 8 && m.more == 0 && m.dayCount == 5 && m.goal == 8;
    for (int i = 0; order && i < 8; ++i) {
      const ui::WrapupModel::Cell& c = m.cells[i];
      if (i < 5) order = !c.toGo && c.finished;
      else if (i < 7) order = c.toGo;
      else order = !c.toGo && !c.finished;
    }
    check(order, "F25: 5 finished, goal 8, 1 sketch shows 5 plates, 2 empty boxes, then the sketch");
    tap(30, 14, app);  // back to Ready
    settle(app);
  }

  // Part 3 (History): the fullest Today (16 sessions, misprint, paw print,
  // unfinished ones), its "+N" page, Session detail, and a full month, all
  // inside the heap check. Taps that open a page cannot fall through to it.
  {
    app.onTouch();
    app.history().clear();
    const core::DayNum today = core::logicalDay(gLocal, 4);
    const core::Date td = core::civilFromDays(today);
    for (int k = 0; k < 16; ++k) {
      core::Plate p{};
      p.start = static_cast<uint32_t>(core::localFromCivil(td.year, td.month, td.day, 5, 0) + k * 1800);
      p.minutes = k % 5 == 4 ? 12 : 25;
      p.species = static_cast<uint8_t>((k * 7) % 32);
      p.finished = k % 5 == 4 ? 0 : 1;
      if (k == 2) p.flags = core::kPlateMisprint;
      if (k == 3) p.flags = core::kPlatePaw | core::kPlateMisprint;  // both: "MISPRINT · PAW PRINT"
      app.history().add(p, 8, 4);
    }
    // Every other day of the month gets sessions too (a full month page).
    for (int d = 1; d <= 31; ++d) {
      if (d == td.day || d == td.day + 1) continue;  // the next day stays empty (past-day check below)
      const core::DayNum day = core::daysFromCivil(td.year, td.month, d);
      if (core::civilFromDays(day).month != td.month) break;
      for (int k = 0; k < 1 + d % 12; ++k) {
        core::Plate p{};
        p.start = static_cast<uint32_t>(core::localFromCivil(td.year, td.month, d, 6, 0) + k * 1800);
        p.minutes = 25;
        p.species = static_cast<uint8_t>((d + k) % 32);
        p.finished = 1;
        app.history().add(p, 8, 4);
      }
    }
    check(screens.kind() == ui::Screens::Kind::Ready, "History setup: on Ready");
    app.marks() = core::WrapupMarks{};
    for (int w = 0; w < 4; ++w)
      core::markSeen(static_cast<core::Wrapup>(w), gLocal, app.settings(), app.history(), app.marks());
    tap(59, 212, app);  // history -> today
    settle(app);
    shot("history-today-full");
    static ui::WrapupModel m;
    m = ui::WrapupModel{};
    app.wrapupModel(m);
    check(m.cellCount == 7 && m.more == 9 && m.daySessions == 16,
          "Today with 16 sessions: 7 cells, then \"+9\" in the eighth");
    // Session numbers follow time order: the first cell is the first session.
    check(m.cells[0].session == 0 && m.cells[6].session == 7, "Today cells carry their session in time order");
    swipe(190, 30, 90, app);  // a swipe that starts on a session turns the page
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Wrapup, "swipe over a session cell turns the page, opens nothing");
    shot("history-week-from-cell-swipe");
    swipe(30, 190, 90, app);  // back to Today
    settle(app);
    tap(185, 170, app);  // +9
    tap(185, 170, app, 60);  // a second tap 140 ms later, on the cell under the finger
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Wrapup, "double tap on +N stays on page two");
    shot("history-today-page-two");
    m = ui::WrapupModel{};
    app.wrapupModel(m);
    check(m.todayPage == 1 && m.cellCount == 7 && m.more == 2, "page two: 7 more cells, then \"+2\"");
    check(m.dayCount == 13 && m.dayIsToday, "page two counts finished sessions only (13 of 16)");
    swipe(300, 230, 225, app);  // page two does not swipe
    settle(app);
    m = ui::WrapupModel{};
    app.wrapupModel(m);
    check(screens.kind() == ui::Screens::Kind::Wrapup && m.todayPage == 1, "page two: no swipe");
    tap(40, 22, app);  // ‹ today
    settle(app);
    tap(35, 86, app);  // the first session
    tap(35, 86, app, 60);  // second tap: falls on the plate, nothing under it to fire
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Session, "tap a session: Session detail");
    shot("session-first");
    tap(270, 203, app);  // next ›
    settle(app);
    tap(270, 203, app);
    settle(app);
    tap(270, 203, app);
    settle(app);
    shot("session-paw");
    tap(190, 203, app);  // ‹ prev
    settle(app);
    shot("session-misprint");
    for (int i = 0; i < 2; ++i) {
      tap(270, 203, app);
      settle(app);
    }
    shot("session-unfinished");
    tap(40, 22, app);  // ‹ today
    tap(40, 22, app, 60);  // second tap lands on ‹ timer: ignored
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Wrapup, "double tap on ‹ today stays on Today");
    tap(292, 22, app);
    settle(app);
    tap(292, 22, app);
    settle(app);
    shot("history-month-full");
    tap(30, 14, app);
    settle(app);

    // The next morning, with only the day wrap-up waiting: History opens on
    // yesterday. A past day shows no boxes to go, "‹ back" and its own date
    // on page two; the due year (2025, empty) gives way to this year.
    const int64_t shiftBefore = gLocalShift;
    gLocalShift += core::localFromCivil(td.year, td.month, td.day, 10, 0) + 86400 - gLocal;
    advance(0, app);
    app.onTouch();
    app.marks() = core::WrapupMarks{};
    app.marks().day = today - 1;
    for (int w = 1; w < 4; ++w)
      core::markSeen(static_cast<core::Wrapup>(w), gLocal, app.settings(), app.history(), app.marks());
    app.onBackToReady();
    app.onOpenHistory();
    settle(app);
    shot("history-past-day");
    m = ui::WrapupModel{};
    app.wrapupModel(m);
    bool noBoxes = true;
    for (int i = 0; i < m.cellCount; ++i) noBoxes = noBoxes && !m.cells[i].toGo;
    check(!m.dayIsToday && noBoxes && m.daySessions == 16, "past day: only what was done, no boxes to go");
    check(m.year == td.year && m.yearPlates > 0, "an empty due year gives way to this year");
    tap(185, 140, app);  // "+9": anywhere in its cell
    settle(app);
    shot("history-past-day-page-two");
    m = ui::WrapupModel{};
    app.wrapupModel(m);
    check(m.todayPage == 1 && strstr(m.dayTitle, "PAGE 2 OF 3") && strncmp(m.dayTitle, "TODAY", 5) != 0,
          "past day page two: its date, not TODAY");
    tap(40, 22, app);  // ‹ back
    settle(app);
    for (int i = 0; i < 3; ++i) {
      tap(292, 22, app);
      settle(app);
    }
    shot("history-year-with-sessions");
    tap(30, 14, app);
    settle(app);
    gLocalShift = shiftBefore;
    advance(0, app);
  }

  // Clock never set (spec): a session on the unset clock is saved undated,
  // then re-dated to real time when the clock is set.
  {
    app.onTouch();
    const int64_t realShift = gLocalShift;
    gClockValid = false;
    gLocalShift -= gLocal - core::localFromCivil(2026, 1, 1, 10, 0);  // the unset clock's own time
    advance(0, app);  // gLocal follows the new shift
    advance(2000, app);
    const core::LocalTime realAtStart = gLocal + (realShift - gLocalShift);
    app.onStart();
    advance(26u * 60u * 1000u, app);
    if (screens.kind() == ui::Screens::Kind::NewPlant) app.onAddToCollection();
    app.onSkipBreak();
    settle(app);
    check(app.history().undatedCount() == 1, "Clock unset: the session is saved, marked undated");
    check(app.history().day(core::daysFromCivil(2026, 1, 1)).plates == 1, "Clock unset: it counts on the unset clock's day");
    gLocalShift = realShift;
    advance(0, app);
    gClockValid = true;
    const int saves = gHistorySaves;
    app.onClockSet();
    check(app.history().undatedCount() == 0, "Clock set: no undated sessions left");
    check(app.history().day(core::daysFromCivil(2026, 1, 1)).plates == 0, "Clock set: the unset day is emptied");
    check(app.history().day(core::logicalDay(realAtStart, 4)).plates >= 1, "Clock set: the session moved to its real day");
    check(gHistorySaves == saves + 1, "Clock set: history saved once");
    settle(app);

    // Review of PR 22: the clock is set while a focus started on the unset
    // clock is still running. It must end up on its real day, then and after
    // the next daily sync.
    gClockValid = false;
    gLocalShift -= gLocal - core::localFromCivil(2026, 1, 1, 10, 0);
    advance(0, app);
    advance(2000, app);
    const int64_t unsetShift = gLocalShift;
    app.onStart();
    advance(10u * 60u * 1000u, app);
    const core::LocalTime realStart = gLocal + (realShift - unsetShift) - 600;
    gLocalShift = realShift;
    advance(0, app);
    gClockValid = true;
    app.onClockSet();  // the sync lands during the focus
    advance(16u * 60u * 1000u, app);
    if (screens.kind() == ui::Screens::Kind::NewPlant) app.onAddToCollection();
    app.onSkipBreak();
    settle(app);
    const core::DayNum realDay = core::logicalDay(realStart, 4);
    const uint8_t onReal = app.history().day(realDay).plates;
    check(app.history().undatedCount() == 0, "Clock set during focus: the session is saved dated");
    check(app.history().day(core::daysFromCivil(2026, 1, 1)).plates == 0, "Clock set during focus: nothing on the unset day");
    app.onClockSet();  // the next daily sync
    check(app.history().day(core::daysFromCivil(2026, 1, 1)).plates == 0 && app.history().day(realDay).plates == onReal,
          "Clock set during focus: the next sync changes nothing");
  }

  // The picking rules in core match the asset table's rule columns.
  check(core::kSpeciesCount == HERB_SPECIES_COUNT, "core has as many plants as the asset table");
  for (uint8_t sp = 0; sp < HERB_SPECIES_COUNT && sp < core::kSpeciesCount; ++sp) {
    const core::PlantRule& r = core::plantRule(sp);
    char what[80];
    snprintf(what, sizeof(what), "plant rule of %s matches the asset table", herb_species[sp].id);
    check(static_cast<int>(r.rule) == static_cast<int>(herb_species[sp].rule) && r.value == herb_species[sp].rule_value &&
              static_cast<int>(r.tier) == static_cast<int>(herb_species[sp].tier),
          what);
  }

  // F32: every plant draws to the end during focus: one line per sub-path.
  {
    lv_obj_t* scr = lv_obj_create(nullptr);
    for (uint8_t sp = 0; sp < HERB_SPECIES_COUNT; ++sp) {
      int subpaths = 0;
      for (uint8_t k = 0; k < herb_species[sp].n_strokes; ++k) subpaths += herb_species[sp].strokes[k].n_sub;
      ui::PlateView* pv = new ui::PlateView(scr, 0, 0);
      pv->setSpecies(sp);
      pv->setProgress(1000, false);
      char what[96];
      snprintf(what, sizeof(what), "F32: %s draws all %d sub-paths at 100%% (got %d)", herb_species[sp].id, subpaths,
               pv->lineCount());
      check(pv->lineCount() == subpaths, what);
      delete pv;
      lv_obj_clean(scr);
    }
    lv_obj_delete(scr);
  }

  // Review of PR 23: a double tap (two taps 130 ms apart) cannot answer a
  // question it just opened; the second button sits under the finger.
  {
    app.onTouch();
    app.onStart();
    advance(3u * 60u * 1000u, app);
    app.onTouch();
    app.onPause();
    settle(app);
    tap(262, 205, app);  // stop, lower half
    tap(262, 205, app);  // lands on the question's "stop"
    settle(app);
    check(screens.kind() == ui::Screens::Kind::StopQuestion && app.timer().mode() == core::Mode::Paused,
          "double tap on stop leaves Stop this session? up");
    tap(228, 172, app);  // keep going, after the guard
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Paused, "the question answers once the guard is over");
    app.onResume();
    advance(18u * 60u * 1000u, app);
    app.onTouch();
    settle(app);
    tap(259, 196, app);  // finish
    tap(259, 196, app);  // lands on "finish now"
    settle(app);
    check(screens.kind() == ui::Screens::Kind::FinishEarly && app.timer().mode() == core::Mode::Focus,
          "double tap on finish leaves Finish early? up");
    app.onKeepGoing();
    advance(6u * 60u * 1000u, app);
    if (screens.kind() == ui::Screens::Kind::NewPlant) app.onAddToCollection();
    app.onSkipBreak();
    settle(app);
  }

  // Review of PR 23: closing the book on New plant during the break ends the
  // break quietly but keeps New plant, with BREAK OVER, until it is tapped.
  {
    app.onTouch();
    app.history().clear();
    app.onStart();
    advance(26u * 60u * 1000u, app);
    check(screens.kind() == ui::Screens::Kind::NewPlant && app.timer().isBreak(), "lid on New plant: setup");
    gBells = 0;
    app.onLid(true);
    advance(2000, app);
    app.onLid(false);
    settle(app);
    check(app.timer().mode() == core::Mode::Ready && screens.kind() == ui::Screens::Kind::NewPlant && gBells == 0,
          "lid closed on New plant during the break: the break ends quietly, New plant stays");
    app.onAddToCollection();
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Ready, "then its button goes to Ready");
  }

  // Review of PR 26: every new kind of screen ignores taps for 400 ms, so a
  // double tap (two taps 130 ms apart) cannot press what opened under it.
  {
    app.onTouch();
    app.history().clear();
    app.onStart();
    advance(26u * 60u * 1000u, app);
    settle(app);
    check(screens.kind() == ui::Screens::Kind::NewPlant, "double tap on New plant: setup");
    tap(228, 200, app);  // add to collection
    tap(228, 200, app);  // lands on "skip break"
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Break && app.timer().isBreak(),
          "double tap on \"add to collection\": the break is not skipped");
    app.onSkipBreak();
    settle(app);
    tap(40, 200, app);  // history
    tap(40, 200, app);  // lands on a Today cell
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Wrapup, "double tap on \"history\": no Session detail");
    tap(30, 14, app);
    settle(app);
    const core::Settings before = app.settings();
    tap(261, 212, app);  // settings
    tap(261, 212, app);  // lands on a setting
    settle(app);
    const core::Settings& after = app.settings();
    check(screens.kind() == ui::Screens::Kind::Settings && after.chime == before.chime &&
              after.focusMin == before.focusMin && after.shortMin == before.shortMin &&
              after.longMin == before.longMin && after.dailyGoal == before.dailyGoal,
          "double tap on \"settings\": no setting changes");
    tap(30, 14, app);
    settle(app);
  }

  // Review of PR 26: a tap guard never comes back. On Ready for 25 days (the
  // signed compare wrapped after 24.9), "Start timer" still starts.
  {
    app.onTouch();
    check(screens.kind() == ui::Screens::Kind::Ready, "25 days on Ready: setup");
    for (int i = 0; i < 25; ++i) lv_tick_inc(86400000u);
    lv_timer_handler();
    tap(218, 136, app);  // Start timer
    settle(app);
    check(app.timer().mode() == core::Mode::Focus, "after 25 days on one screen, a tap still works");
    app.onPause();
    app.onStopAsked();
    app.onStopNow();  // under a minute: nothing kept
    settle(app);
    for (int i = 0; i < 50; ++i) lv_tick_inc(86400000u);  // and after 50
    lv_timer_handler();
    tap(218, 136, app);
    settle(app);
    check(app.timer().mode() == core::Mode::Focus, "after 50 days on one screen, a tap still works");
    app.onPause();
    app.onStopAsked();
    app.onStopNow();
    settle(app);
  }

  // ui-spec, Paused: a stop under a minute keeps nothing, by tap or by the
  // pause limit (review of PR 26).
  {
    app.onTouch();
    const core::DayNum d = core::logicalDay(gLocal, 4);
    const core::DaySummary before = app.history().day(d);
    app.onStart();
    advance(40000, app);
    app.onPause();
    app.onStopAsked();
    settle(app);
    shot("stop-question-under-a-minute");
    app.onStopNow();
    settle(app);
    app.onTouch();
    app.onStart();
    advance(20000, app);
    app.onPause();
    advance(31u * 60u * 1000u, app);  // the pause limit
    settle(app);
    const core::DaySummary after = app.history().day(core::logicalDay(gLocal, 4));
    check(screens.kind() == ui::Screens::Kind::Ready && after.sketches == before.sketches &&
              after.plates == before.plates,
          "a session stopped under a minute (tap or pause limit) saves nothing");
  }

  // Milestone 7 part 4: Plants with every plant found (heap per page),
  // the Plant card of the biggest drawing, the next-milestone bar.
  {
    app.onTouch();
    app.history().clear();
    const core::DayNum today = core::logicalDay(gLocal, 4);
    const core::Date td = core::civilFromDays(today);
    for (int k = 0; k < 32 * 2; ++k) {
      core::Plate p{};
      p.start = static_cast<uint32_t>(core::localFromCivil(td.year, td.month, td.day, 4, 30) - 86400 * (k / 8 + 1) +
                                      (k % 8) * 1800);
      p.minutes = 25;
      p.species = static_cast<uint8_t>(k % 32);
      p.finished = 1;
      if (k % 32 == 0 || k % 32 == 13) p.flags = core::kPlateMisprint;
      app.history().add(p, 8, 4);
    }
    check(screens.kind() == ui::Screens::Kind::Ready, "Plants setup: on Ready");
    tap(160, 212, app);  // plants
    tap(160, 212, app, 60);  // second tap lands on a plant cell: guarded
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Plants, "double tap on \"plants\": no Plant card");
    // To the first page, then every page with all 32 found.
    for (int i = 0; i < 6; ++i) {
      swipe(60, 260, 120, app);
      settle(app);
    }
    static const char* kNames[] = {"plants-common", "plants-hours", "plants-spring-summer", "plants-autumn-winter",
                                   "plants-milestones", "plants-feats"};
    for (int pg = 0; pg < 6; ++pg) {
      shot(kNames[pg]);
      if (pg == 1) {
        tap(60, 184, app);  // chamomile: the plant with the most strokes
        settle(app);
        check(screens.kind() == ui::Screens::Kind::PlantCard, "tap a found plant: its Plant card");
        shot("plant-card-chamomile");
        tap(46, 22, app);  // ‹ plants
        settle(app);
        check(screens.kind() == ui::Screens::Kind::Plants, "‹ plants goes back to its page");
      }
      tap(292, 22, app);  // ›
      settle(app);
    }
    tap(30, 14, app);
    settle(app);

    // A new collection: 15 common sessions, so the fiddlehead (10) is next.
    app.history().clear();
    for (int k = 0; k < 15; ++k) {
      core::Plate p{};
      p.start = static_cast<uint32_t>(core::localFromCivil(td.year, td.month, td.day, 4, 30) - 86400 * (k + 1));
      p.minutes = 25;
      p.species = static_cast<uint8_t>(k % 4);
      p.finished = 1;
      app.history().add(p, 8, 4);
    }
    app.onOpenPlants();
    settle(app);
    for (int i = 0; i < 4; ++i) {
      tap(292, 22, app);
      settle(app);
    }
    shot("plants-milestones-bar");
    tap(30, 14, app);
    settle(app);
  }

  // Settings: saved once when leaving and only after a change; the
  // save-failed sign shows on both pages and clears on the next good save.
  {
    app.onTouch();
    const int saves = gSettingsSaves;
    tap(261, 212, app);  // settings
    settle(app);
    tap(30, 14, app);    // leave without a change
    settle(app);
    check(gSettingsSaves == saves, "Settings: no change, no save");
    tap(261, 212, app);
    settle(app);
    tap(136, 79, app);  // focus +
    settle(app);
    tap(136, 79, app);
    settle(app);
    advance(5000, app);
    check(gSettingsSaves == saves, "Settings: nothing saved while the page is open");
    gFailNextSave = true;
    tap(30, 14, app);
    settle(app);
    check(gSettingsSaves == saves + 1, "Settings: one save when leaving after a change");
    tap(261, 212, app);
    settle(app);
    shot("settings-save-failed");
    tap(292, 22, app);
    settle(app);
    shot("settings-device-save-failed");
    tap(46, 22, app);
    settle(app);
    tap(261, 212, app);
    settle(app);
    tap(30, 79, app);  // focus −
    settle(app);
    tap(30, 14, app);
    settle(app);
    check(!gSaveFailed, "the next good save clears the save-failed sign");
    tap(261, 212, app);
    settle(app);
    shot("settings-timings-new");
    tap(292, 22, app);
    settle(app);
    shot("settings-device-new");

    // Phone setup (review F7): countdown, timed out, try again, saved.
    tap(271, 62, app);  // Wi-Fi change
    settle(app);
    check(screens.kind() == ui::Screens::Kind::PhoneSetup && gSetupActive, "Wi-Fi change: Phone setup, network open");
    advance(61000, app);
    shot("phone-setup");
    gSetupActive = false;
    app.onSetupClosed(true);
    settle(app);
    check(screens.kind() == ui::Screens::Kind::PhoneSetupTimedOut, "no phone in 10 minutes: Phone setup timed out");
    shot("phone-setup-timed-out");
    tap(222, 165, app);  // try again
    settle(app);
    check(screens.kind() == ui::Screens::Kind::PhoneSetup && gSetupActive, "try again opens the network again");
    gSetupActive = false;
    app.onSetupClosed(false);  // the phone sent its details
    advance(1000, app);
    check(screens.kind() == ui::Screens::Kind::PhoneSetup, "Saved shows for 2 s");
    advance(2100, app);  // the app checks once a second, so up to 3 s
    check(screens.kind() == ui::Screens::Kind::Settings, "then back to Settings");
    tap(271, 101, app);  // time zone change
    settle(app);
    tap(50, 22, app);    // ‹ settings
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Settings && !gSetupActive, "‹ settings closes the setup network");
    tap(30, 14, app);
    settle(app);
  }

  // A 0-minute session (power lost during focus) shows the seed.
  {
    app.onTouch();
    app.history().clear();
    core::Plate p{};
    p.start = static_cast<uint32_t>(gLocal - 120);  // today, whatever the hour
    p.minutes = 0;
    p.species = 5;
    p.finished = 0;
    app.history().add(p, 8, 4);
    tap(59, 212, app);
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Wrapup, "history opens on Today");
    shot("history-power-loss-session");
    tap(185, 168, app);  // unfinished sessions follow the empty goal cells: the last cell
    settle(app);
    check(screens.kind() == ui::Screens::Kind::Session, "the 0-minute cell opens Session detail");
    shot("session-power-loss");
    tap(40, 22, app);
    settle(app);
    tap(30, 14, app);
    settle(app);
  }

  // Erase all history: held for 3 s.
  {
    app.onTouch();
    gErased = false;
    tap(261, 212, app);
    settle(app);
    tap(292, 22, app);
    settle(app);
    tap(264, 218, app, 1000);  // a short hold does nothing
    check(!gErased && screens.kind() == ui::Screens::Kind::Settings, "erase: a 1 s hold does nothing");
    tap(264, 218, app, 3200);
    settle(app);
    check(gErased && screens.kind() == ui::Screens::Kind::Ready, "erase: a 3 s hold erases and goes to Ready");
  }

  // Review of PR 23: the 70% heap check must see the worst case, pausing and
  // resuming with the plant of the most sub-paths fully drawn.
  {
    uint8_t big = 0;
    for (uint8_t sp = 0; sp < HERB_SPECIES_COUNT; ++sp) {
      int n = 0;
      for (uint8_t k = 0; k < herb_species[sp].n_strokes; ++k) n += herb_species[sp].strokes[k].n_sub;
      if (n == HERB_MAX_SUBPATHS) big = sp;
    }
    ui::FocusModel fm{};
    fm.species = big;
    fm.sessionNo = 7;
    fm.focusMin = 25;
    snprintf(fm.date, sizeof(fm.date), "TUE 8 DEC");
    snprintf(fm.ends, sizeof(fm.ends), "ENDS 11:07");
    screens.showFocus(fm, false);
    // Grown minute by minute, as on the device (each piece fades in).
    for (int p = 40; p <= 1000; p += 40) {
      screens.focusTick(1500 - p * 3 / 2, static_cast<uint16_t>(p), static_cast<uint8_t>(p / 40), p > 800);
      advance(700, app);
    }
    screens.showPaused(28, true);
    settle(app);
    shot("paused-biggest-plant");
    screens.showStopQuestion(24);
    settle(app);
    screens.showFinishEarly(1);
    settle(app);
    screens.showPaused(28, false);
    settle(app);
    screens.showFocus(fm, true);
    settle(app);
    app.onBackToReady();
    settle(app);
  }

  // New plant: every plant's name, rule line and note fit the 160 px column
  // (one line, one line, two lines).
  {
    lv_obj_t* scr = lv_obj_create(nullptr);
    const ui::Fonts& F = ui::fonts();
    for (uint8_t sp = 0; sp < HERB_SPECIES_COUNT; ++sp) {
      char name[32], how[48];
      ui::plantName(name, sizeof(name), sp);
      ui::plantHow(how, sizeof(how), sp);
      lv_obj_t* n = ui::label(scr, F.title22, ui::blue(), 0, 0, name);
      ui::fitLine(n, 154);  // as on the break, the narrowest title column
      lv_obj_t* h = ui::label(scr, F.mono10b, ui::blue(), 0, 0, how);
      lv_obj_t* t = ui::frText(scr, F.body13, 13, 1.35f, ui::blue(), 0, 0, 160, ui::plantNote(sp));
      lv_obj_update_layout(scr);
      char what[96];
      snprintf(what, sizeof(what), "New plant: %s fits (name %d, rule %d px wide, note %d px tall)", herb_species[sp].id,
               static_cast<int>(lv_obj_get_width(n)), static_cast<int>(lv_obj_get_width(h)),
               static_cast<int>(lv_obj_get_height(t)));
      check(lv_obj_get_width(n) <= 154 && lv_label_get_long_mode(n) != LV_LABEL_LONG_DOT &&
                lv_obj_get_width(h) <= 160 && lv_obj_get_height(t) <= 2 * 18 + 2,
            what);
      lv_obj_clean(scr);
    }
    lv_obj_delete(scr);
  }

  // F31: no screen may need most of the LVGL heap. A layer the size of the
  // plate (about 80 KB) once took 91% of it; keep the peak under 70%.
  {
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    const uint32_t limit = mon.total_size * 70u / 100u;
    if (mon.total_size == 0) {
      printf("LVGL heap peak not measured (system malloc build)\n");
    } else {
      printf("LVGL heap peak %u of %u bytes\n", static_cast<unsigned>(mon.max_used), static_cast<unsigned>(mon.total_size));
      check(mon.max_used <= limit, "F31: LVGL heap peak stays under 70% of the pool");
    }
  }

  if (fails) return 1;
  printf("sim checks passed\n");
  return 0;
}

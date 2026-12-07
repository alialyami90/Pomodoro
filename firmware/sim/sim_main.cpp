// Flora of Focus PC simulator: runs the real app + screens against LVGL with
// a fake clock and writes a screenshot of each step (PPM, 320x240).
//   flora_sim <out_dir>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

#include "app/app.h"
#include "lvgl.h"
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

class SimPlatform : public app::Platform {
 public:
  uint32_t millis() override { return gMillis; }
  core::LocalTime localNow() override { return gLocal; }
  uint32_t random() override { return 12345; }
  void play(app::Sound s) override { printf("  [sound %d]\n", static_cast<int>(s)); }
  void setBacklight(uint8_t pct) override { printf("  [backlight %u%%]\n", pct); }
  void savePlate(const core::History&, const core::Plate& p, int) override {
    printf("  [save plate species=%u finished=%u min=%u]\n", p.species, p.finished, p.minutes);
  }
  void savePending(const core::PendingPlate&) override {}
  void clearPending() override {}
  void saveSettings(const core::Settings&) override {}
  void saveMarks(const core::WrapupMarks&) override {}
};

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
  gLocal = core::localFromCivil(2026, 12, 8, 10, 0) + gMillis / 1000;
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
    void onEndHeld() override { (*a)->onEndHeld(); }
    void onSkipAsked() override { (*a)->onSkipAsked(); }
    void onPressNow() override { (*a)->onPressNow(); }
    void onKeepDrawing() override { (*a)->onKeepDrawing(); }
    void onSkipBreak() override { (*a)->onSkipBreak(); }
    void onAddToHerbarium() override { (*a)->onAddToHerbarium(); }
    void onOpenWrapups() override { (*a)->onOpenWrapups(); }
    void onOpenSettings() override { (*a)->onOpenSettings(); }
  } fwd;
  fwd.a = &a;
  ui::Screens screens(fwd);
  app::App app(plat, screens);
  a = &app;

  // Two plates already done today so Ready shows progress.
  for (int i = 0; i < 2; ++i) {
    core::Plate p{};
    p.start = static_cast<uint32_t>(core::localFromCivil(2026, 12, 8, 7 + i, 0));
    p.minutes = 25;
    p.species = static_cast<uint8_t>(i);
    p.finished = 1;
    app.history().add(p, 8, 4);
  }
  app.begin(nullptr);
  settle(app);
  shot("ready");

  tap(225, 146, app);  // Start drawing
  settle(app);
  shot("focus-start");
  advance(18u * 60u * 1000u, app);
  settle(app);
  shot("focus-18min");

  tap(183, 196, app);  // pause
  settle(app);
  advance(2u * 60u * 1000u, app);
  settle(app);
  shot("paused");
  tap(187, 196, app);  // resume
  settle(app);
  advance(3u * 60u * 1000u, app);
  settle(app);
  shot("focus-21min-skip");
  tap(254, 196, app);  // skip -> press it early?
  settle(app);
  shot("press-early");
  tap(228, 154, app);  // keep drawing
  advance(4u * 60u * 1000u - 3000, app);  // almost time up
  for (int i = 0; i < 40 && screens.kind() != ui::Screens::Kind::NewSpecies && screens.kind() != ui::Screens::Kind::Break; ++i) advance(500, app);
  settle(app);
  shot("pressed-short-break-or-new-species");
  if (screens.kind() == ui::Screens::Kind::NewSpecies) {
    tap(228, 194, app);  // add to herbarium
    settle(app);
    shot("pressed-short-break");
  }
  for (int i = 0; i < 40 && screens.kind() != ui::Screens::Kind::Ready; ++i) advance(30000, app);  // break over
  settle(app);
  shot("ready-after-break");

  // Long break after the 4th plate of the day.
  tap(225, 146, app);
  advance(25u * 60u * 1000u - 3000, app);
  for (int i = 0; i < 40 && screens.kind() == ui::Screens::Kind::Focus; ++i) advance(500, app);
  settle(app);
  if (screens.kind() == ui::Screens::Kind::NewSpecies) {
    shot("new-species");
    tap(228, 194, app);
    settle(app);
  }
  shot("break-2");
  return 0;
}

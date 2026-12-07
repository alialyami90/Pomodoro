// Flora of Focus firmware entry point.
// Wires the board (display, touch, RTC), services (storage, sound, lid) and the
// app/screens together. Everything with logic lives in app/, core/ and ui/.
#include <Arduino.h>
#include <esp_random.h>

#include "app/app.h"
#include "board/board.h"
#include "board/display.h"
#include "board/rtc.h"
#include "board/touch.h"
#include "lvgl.h"
#include "services/lid.h"
#include "services/sound.h"
#include "services/storage.h"
#include "ui/screens.h"

namespace {

services::Storage storage;
bool lidClosed = false;

// Local time: read from the RTC at boot, then counted with millis() and
// re-read every hour so drift stays small.
int64_t rtcBase = -1;
uint32_t rtcBaseMs = 0;
bool rtcValid = false;

core::LocalTime localNow() {
  if (rtcBase < 0 || millis() - rtcBaseMs > 3600u * 1000u) {
    const int64_t t = board::rtcRead();
    if (t >= 0) {
      rtcBase = t;
      rtcBaseMs = millis();
      rtcValid = true;
    } else if (rtcBase < 0) {
      // Clock never set (no Wi-Fi yet): start at 2026-01-01 10:00 so the
      // timer still works; the welcome / Wi-Fi setup (milestone 5) sets it.
      rtcBase = core::localFromCivil(2026, 1, 1, 10, 0);
      rtcBaseMs = millis();
    }
  }
  return rtcBase + static_cast<int64_t>((millis() - rtcBaseMs) / 1000u);
}

class DevicePlatform : public app::Platform {
 public:
  core::Settings* settings = nullptr;
  uint32_t millis() override { return ::millis(); }
  core::LocalTime localNow() override { return ::localNow(); }
  uint32_t random() override { return esp_random(); }
  void play(app::Sound s) override { services::soundPlay(s, settings->chime, lidClosed); }
  void setBacklight(uint8_t pct) override { board::displaySetBacklight(pct); }
  void savePlate(const core::History& h, const core::Plate& p, int deh) override { storage.savePlate(h, p, deh); }
  void savePending(const core::PendingPlate& p) override { storage.savePending(p); }
  void clearPending() override { storage.clearPending(); }
  void saveSettings(const core::Settings& s) override { storage.saveSettings(s); }
  void saveMarks(const core::WrapupMarks& m) override { storage.saveMarks(m); }
  void eraseHistory() override { storage.eraseHistory(); }
  bool clockValid() override {
    ::localNow();
    return rtcValid;
  }
  void pruneMonths(int32_t mk) override { storage.pruneMonths(mk); }
  void startWifiSetup() override {}  // Wi-Fi portal: next commit
  const char* wifiName() override { return ""; }
  const char* timeZoneName() override { return ""; }
};

DevicePlatform platform;
app::App* theApp = nullptr;

struct Forward : ui::Actions {
  void onStart() override { theApp->onStart(); }
  void onPause() override { theApp->onPause(); }
  void onResume() override { theApp->onResume(); }
  void onEndHeld() override { theApp->onEndHeld(); }
  void onSkipAsked() override { theApp->onSkipAsked(); }
  void onPressNow() override { theApp->onPressNow(); }
  void onKeepDrawing() override { theApp->onKeepDrawing(); }
  void onSkipBreak() override { theApp->onSkipBreak(); }
  void onAddToHerbarium() override { theApp->onAddToHerbarium(); }
  void onOpenWrapups() override { theApp->onOpenWrapups(); }
  void onOpenSettings() override { theApp->onOpenSettings(); }
  void onBackToReady() override { theApp->onBackToReady(); }
  void onSwipe(int d) override { theApp->onSwipe(d); }
  void onStep(uint8_t f, int d) override { theApp->onStep(f, d); }
  void onChimeChange() override { theApp->onChimeChange(); }
  void onClockFormat(bool h) override { theApp->onClockFormat(h); }
  void onResetHeld() override { theApp->onResetHeld(); }
  void onWifiRow() override { theApp->onWifiRow(); }
  void onTimeZoneRow() override { theApp->onTimeZoneRow(); }
} forward;

ui::Screens* screens = nullptr;

// ---- LVGL glue ----
constexpr int kBufLines = 40;
uint16_t* buf1 = nullptr;
uint16_t* buf2 = nullptr;

void flushCb(lv_display_t* d, const lv_area_t* a, uint8_t* px) {
  board::displayPush(a->x1, a->y1, a->x2 - a->x1 + 1, a->y2 - a->y1 + 1, reinterpret_cast<uint16_t*>(px));
  lv_display_flush_ready(d);
}

bool fingerDown = false;
bool swallowing = false;

void touchCb(lv_indev_t*, lv_indev_data_t* data) {
  int16_t x, y;
  const bool down = board::touchRead(x, y);
  if (down && !fingerDown) {
    // New touch: a dim or sleeping screen only wakes (spec "Screen asleep").
    swallowing = theApp && theApp->onTouch();
  }
  fingerDown = down;
  if (down && !swallowing) {
    data->point.x = x;
    data->point.y = y;
    data->state = LV_INDEV_STATE_PRESSED;
  } else {
    data->state = LV_INDEV_STATE_RELEASED;
    if (!down) swallowing = false;
  }
}

uint32_t tickCb() { return ::millis(); }

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.printf("Flora of Focus booting on %s\n", board::kName);

  board::displayBegin();
  board::displaySetBacklight(0);
  if (!board::rtcBegin()) Serial.println("rtc: PCF85063 not found");
  board::touchBegin();
  services::soundBegin();
  services::lidBegin();

  lv_init();
  lv_tick_set_cb(tickCb);
  lv_display_t* disp = lv_display_create(board::kScreenWidth, board::kScreenHeight);
  const size_t bytes = board::kScreenWidth * kBufLines * sizeof(uint16_t);
  buf1 = static_cast<uint16_t*>(heap_caps_malloc(bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  buf2 = static_cast<uint16_t*>(heap_caps_malloc(bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  lv_display_set_buffers(disp, buf1, buf2, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(disp, flushCb);
  lv_indev_t* indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchCb);
  lv_indev_set_long_press_time(indev, 800);  // spec: long-press 0.8 s

  screens = new ui::Screens(forward);
  theApp = new app::App(platform, *screens);
  platform.settings = &theApp->settings();

  storage.begin();
  const core::LocalTime now = localNow();
  const int32_t nowMonth = rtcValid ? core::monthKey(core::logicalDay(now, theApp->settings().dayEndHour))
                                    : INT32_MIN;  // settings are not loaded yet: default day end is close enough
  services::LoadReport rep = storage.load(theApp->settings(), theApp->marks(), theApp->history(), nowMonth);
  if (rep.anyCorrupt) Serial.println("storage: some data could not be read and was kept as a backup");
  if (rep.anyTooNew) Serial.println("storage: data from a newer firmware; history saving is off");
  theApp->begin(rep.hadPending ? &rep.pending : nullptr);
  lv_timer_handler();
}

void loop() {
  theApp->update();
  bool closed;
  if (services::lidPoll(closed)) {
    lidClosed = closed;
    theApp->onLid(closed);
  }
  const uint32_t wait = lv_timer_handler();
  delay(wait < 5 ? wait : 5);
}

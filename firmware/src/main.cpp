// Flora of Focus firmware entry point.
// Wires the board (display, touch, RTC), services (storage, sound, lid) and the
// app/screens together. Everything with logic lives in app/, core/ and ui/.
#include <Arduino.h>
#include <esp_random.h>
#include <esp_system.h>
#include <time.h>

#include "app/app.h"
#include "board/board.h"
#include "board/display.h"
#include "board/power.h"
#include "board/rtc.h"
#include "board/touch.h"
#include "lvgl.h"
#include "services/lid.h"
#include "services/sound.h"
#include "services/clock.h"
#include "services/storage.h"
#include "services/wifi_setup.h"
#include "ui/screens.h"

// The loop task renders LVGL in software and calls into the app, which keeps
// some plate buffers on the stack: 16 KB instead of Arduino's 8 KB (review F15).
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

namespace {

services::Storage storage;
bool lidClosed = false;

class DevicePlatform : public app::Platform {
 public:
  core::Settings* settings = nullptr;
  uint32_t millis() override { return ::millis(); }
  core::LocalTime localNow() override { return services::clockLocalNow(); }
  uint32_t random() override { return esp_random(); }
  void play(app::Sound s) override { services::soundPlay(s, settings->chime, lidClosed); }
  void setBacklight(uint8_t pct) override {
    // Screen off = panel asleep too (review F2), not just the backlight.
    if (pct == 0 && !panelAsleep) {
      board::displaySetBacklight(0);
      board::displaySleep(true);
      panelAsleep = true;
      return;
    }
    if (pct > 0 && panelAsleep) {
      board::displaySleep(false);
      panelAsleep = false;
    }
    board::displaySetBacklight(pct);
  }
  bool panelAsleep = false;
  void savePlate(const core::History& h, const core::Plate& p, int deh) override { storage.savePlate(h, p, deh); }
  void savePending(const core::PendingPlate& p) override { storage.savePending(p); }
  void clearPending() override { storage.clearPending(); }
  void saveSettings(const core::Settings& s) override { storage.saveSettings(s); }
  void saveMarks(const core::WrapupMarks& m) override { storage.saveMarks(m); }
  void saveHistory(const core::History& h, int deh) override { storage.saveHistory(h, deh); }
  void eraseHistory() override { storage.eraseHistory(); }
  bool clockValid() override { return services::clockValid(); }
  bool saveFailed() override { return storage.failed(); }
  void setLocalTime(core::LocalTime t) override {
    // Local wall time -> UTC through the saved zone (UTC when none is set).
    const core::DayNum d = static_cast<core::DayNum>(core::floorDiv(t, 86400));
    const core::Date c = core::civilFromDays(d);
    const int64_t sec = t - static_cast<int64_t>(d) * 86400;
    struct tm lt = {};
    lt.tm_year = c.year - 1900;
    lt.tm_mon = c.month - 1;
    lt.tm_mday = c.day;
    lt.tm_hour = static_cast<int>(sec / 3600);
    lt.tm_min = static_cast<int>((sec / 60) % 60);
    lt.tm_isdst = -1;
    services::clockSetUtc(static_cast<int64_t>(mktime(&lt)));
  }
  void startWifiSetup() override { services::wifiStartSetup(); }
  void stopWifiSetup() override { services::wifiStopSetup(); }
  uint32_t setupMsLeft() override { return services::wifiSetupMsLeft(); }
  int8_t batteryPercent() override {
    // Rough LiPo curve, 3.3 V empty to 4.2 V full; USB = "CHARGING". To be
    // checked at bring-up (milestone 4) with the board's divider.
    if (board::powerUsbConnected()) return 101;
    const int mv = board::batteryMillivolts();
    if (mv < 0) return -1;
    const int p = (mv - 3300) * 100 / 900;
    return static_cast<int8_t>(p < 0 ? 0 : p > 100 ? 100 : p);
  }
  const char* wifiName() override { return services::wifiName(); }
  const char* timeZoneName() override { return services::clockZoneName(); }
};

DevicePlatform platform;
app::App* theApp = nullptr;

struct Forward : ui::Actions {
  void onStart() override { theApp->onStart(); }
  void onPause() override { theApp->onPause(); }
  void onResume() override { theApp->onResume(); }
  void onStopAsked() override { theApp->onStopAsked(); }
  void onStopNow() override { theApp->onStopNow(); }
  void onFinishAsked() override { theApp->onFinishAsked(); }
  void onFinishNow() override { theApp->onFinishNow(); }
  void onKeepGoing() override { theApp->onKeepGoing(); }
  void onSkipBreak() override { theApp->onSkipBreak(); }
  void onAddToCollection() override { theApp->onAddToCollection(); }
  void onOpenHistory() override { theApp->onOpenHistory(); }
  void onOpenPlants() override { theApp->onOpenPlants(); }
  void onOpenSettings() override { theApp->onOpenSettings(); }
  void onBackToReady() override { theApp->onBackToReady(); }
  void onSwipe(int d) override { theApp->onSwipe(d); }
  void onPrevPage() override { theApp->onPrevPage(); }
  void onNextPage() override { theApp->onNextPage(); }
  void onMoreSessions() override { theApp->onMoreSessions(); }
  void onBackToToday() override { theApp->onBackToToday(); }
  void onPrevSession() override { theApp->onPrevSession(); }
  void onNextSession() override { theApp->onNextSession(); }
  void onCell(uint8_t c) override { theApp->onCell(c); }
  void onStep(uint8_t f, int d) override { theApp->onStep(f, d); }
  void onChimeChange() override { theApp->onChimeChange(); }
  void onClockFormat(uint8_t h) override { theApp->onClockFormat(h); }
  void onPlantCell(uint8_t c) override { theApp->onPlantCell(c); }
  void onBackToPlants() override { theApp->onBackToPlants(); }
  void onBackToSettings() override { theApp->onBackToSettings(); }
  void onTryAgain() override { theApp->onTryAgain(); }
  void onResetHeld() override { theApp->onResetHeld(); }
  void onWifiRow() override { theApp->onWifiRow(); }
  void onTimeZoneRow() override { theApp->onTimeZoneRow(); }
  void onSetTimeByHand() override { theApp->onSetTimeByHand(); }
  void onSaveTime() override { theApp->onSaveTime(); }
} forward;

ui::Screens* screens = nullptr;

// ---- LVGL glue ----
constexpr int kBufLines = 40;
uint16_t* buf1 = nullptr;  // one buffer: the flush blocks, so a second buys nothing (F17)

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

// PWR key: a long press saves and switches off. The press that switched the
// board on is still held at boot, so the key counts only after a release.
bool keyArmed = false;
bool keyHeld = false;
uint32_t keyDownMs = 0;

// Light sleep while the screen is dark (review F2). Skipped while a sound
// plays, the radio is on, or USB is connected (sleep drops the serial log).
uint32_t pinWokeMs = 0;
bool pinWoke = false;
constexpr uint32_t kMaxSleepMs = 60000;   // day change, 9 PM wrap-ups, daily sync: a minute late is fine
constexpr uint32_t kAfterPinWakeMs = 300;  // let the lid debounce / the tap land before sleeping again

void maybeLightSleep() {
  if (!theApp->screenOff()) return;
  if (services::soundBusy() || services::wifiBusy() || board::powerUsbConnected()) return;
  if (pinWoke && ::millis() - pinWokeMs < kAfterPinWakeMs) return;
  uint32_t ms = theApp->msUntilDue();
  if (ms > kMaxSleepMs) ms = kMaxSleepMs;
  if (ms < 20) return;
  // Asleep on Ready a tap wakes the screen; with the lid closed only the lid does.
  const bool touchWakes = !lidClosed;
  feedLoopWDT();
  pinWoke = board::powerLightSleep(ms, lidClosed, touchWakes);
  feedLoopWDT();
  if (pinWoke) {
    pinWokeMs = ::millis();
    board::touchKick();
  }
}

void pollPowerKey() {
  const bool down = board::powerKeyDown();
  if (!down) {
    keyArmed = true;
    keyHeld = false;
    return;
  }
  if (!keyArmed) return;
  if (!keyHeld) {
    keyHeld = true;
    keyDownMs = ::millis();
  } else if (::millis() - keyDownMs >= board::kPowerOffHoldMs) {
    Serial.println("power: key held, switching off");
    theApp->onPowerOff();
    disableLoopWDT();  // powerOff() may wait up to 10 s for the key release
    board::displaySetBacklight(0);
    Serial.flush();
    board::powerOff();
  }
}

}  // namespace

// The boot log names why the chip last reset (bring-up: watchdog, brownout).
static const char* resetReasonName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_EXT: return "external pin";
    case ESP_RST_SW: return "software restart";
    case ESP_RST_PANIC: return "crash (panic)";
    case ESP_RST_INT_WDT: return "interrupt watchdog";
    case ESP_RST_TASK_WDT: return "task watchdog";
    case ESP_RST_WDT: return "other watchdog";
    case ESP_RST_DEEPSLEEP: return "wake from deep sleep";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_SDIO: return "SDIO";
    default: return "unknown";
  }
}

void setup() {
  board::powerBegin();  // first: on battery the board turns off without it (review F1)
  setCpuFrequencyMhz(80);  // review F2: SPI, I2S and Wi-Fi all run at 80 MHz
  Serial.begin(115200);
  delay(100);
  Serial.printf("Flora of Focus booting on %s, battery %d mV, reset reason: %s\n", board::kName,
                board::batteryMillivolts(), resetReasonName(esp_reset_reason()));
  enableLoopWDT();  // a hang reboots instead of freezing in the closed book (review F14)

  if (!board::displayBegin()) Serial.println("display: init failed");
  board::displaySetBacklight(0);
  if (!board::rtcBegin()) Serial.println("rtc: PCF85063 not found");
  board::touchBegin();
  services::soundBegin();
  lidClosed = services::lidBegin();

  lv_init();
  lv_tick_set_cb(tickCb);
  lv_display_t* disp = lv_display_create(board::kScreenWidth, board::kScreenHeight);
  const size_t bytes = board::kScreenWidth * kBufLines * sizeof(uint16_t);
  buf1 = static_cast<uint16_t*>(heap_caps_malloc(bytes, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
  if (!buf1) {
    Serial.println("display: no DMA memory for the draw buffer; restarting");
    delay(1000);
    esp_restart();
  }
  lv_display_set_buffers(disp, buf1, nullptr, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(disp, flushCb);
  lv_indev_t* indev = lv_indev_create();
  lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(indev, touchCb);
  lv_indev_set_long_press_time(indev, 800);  // spec: long-press 0.8 s

  screens = new ui::Screens(forward);
  theApp = new app::App(platform, *screens);
  platform.settings = &theApp->settings();

  if (!storage.begin()) Serial.println("storage: init failed");
  services::clockBegin();
  services::wifiBegin();
  services::LoadReport rep = storage.load(theApp->settings(), theApp->marks(), theApp->history());
  if (rep.anyCorrupt) Serial.println("storage: some data could not be read and was kept as a backup");
  if (rep.anyTooNew) Serial.println("storage: data from a newer firmware; history saving is off");
  theApp->begin(rep.hadPending ? &rep.pending : nullptr);
  // Booted with the book closed: sleep now, not at the next lid change (review F8).
  if (lidClosed) theApp->onLid(true);
  lv_timer_handler();
  Serial.printf("loop stack: %u bytes never used\n", static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)));
}

void loop() {
  pollPowerKey();
  static uint32_t stackLogMs = 0;
  if (::millis() - stackLogMs > 30u * 60u * 1000u) {  // bring-up aid (F15)
    stackLogMs = ::millis();
    Serial.printf("loop stack: %u bytes never used%s\n", static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)),
                  storage.failed() ? "; a save has failed this boot" : "");
  }
  // The daily sync waits for Ready: no radio during a focus or a break (F19).
  services::wifiAllowSync(theApp->timer().mode() == core::Mode::Ready);
  services::wifiPoll();
  if (services::wifiTakeClockSynced()) theApp->onClockSet();
  if (services::wifiTakeSyncFailed()) theApp->onClockSyncFailed();
  bool setupTimedOut = false;
  if (services::wifiTakeSetupClosed(&setupTimedOut)) theApp->onSetupClosed(setupTimedOut);
  theApp->update();
  bool closed;
  if (services::lidPoll(closed)) {
    lidClosed = closed;
    theApp->onLid(closed);
  }
  const uint32_t wait = lv_timer_handler();
  maybeLightSleep();
  delay(wait < 5 ? wait : 5);
}

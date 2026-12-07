// The app: joins the timer core, history and the screens. Knows nothing
// about chips; everything hardware-ish goes through Platform.
#pragma once
#include <stdint.h>

#include "core/history.h"
#include "core/settings.h"
#include "core/species.h"
#include "core/timer.h"
#include "core/wrapups.h"
#include "ui/screens.h"

namespace app {

enum class Sound : uint8_t { Press, NewSpecies, Bell, Page };

// What the app needs from the device (or the PC simulator).
class Platform {
 public:
  virtual ~Platform() = default;
  virtual uint32_t millis() = 0;
  virtual core::LocalTime localNow() = 0;  // local time from the RTC
  virtual uint32_t random() = 0;
  virtual void play(Sound s) = 0;
  virtual void setBacklight(uint8_t percent) = 0;  // 0 = off
  // Persistence (session boundaries only).
  virtual void savePlate(const core::History& h, const core::Plate& p, int dayEndHour) = 0;
  virtual void savePending(const core::PendingPlate& p) = 0;
  virtual void clearPending() = 0;
  virtual void saveSettings(const core::Settings& s) = 0;
  virtual void saveMarks(const core::WrapupMarks& m) = 0;
};

class App : public ui::Actions {
 public:
  App(Platform& p, ui::Screens& screens) : p_(p), screens_(screens), timer_(settings_) {}

  core::Settings& settings() { return settings_; }
  core::History& history() { return history_; }
  core::WrapupMarks& marks() { return marks_; }
  const core::Timer& timer() const { return timer_; }

  // After loading storage. A focus that was running when power was lost comes
  // back as an unfinished sketch (spec "Power lost during focus").
  void begin(const core::PendingPlate* lostFocus);
  // Call from loop(); cheap when nothing changes.
  void update();

  // Input from services.
  // Returns true if the touch should be swallowed (screen was dim/asleep: the
  // first tap only wakes it).
  bool onTouch();
  void onLid(bool closed);

  // ui::Actions
  void onStart() override;
  void onPause() override;
  void onResume() override;
  void onEndHeld() override;
  void onSkipAsked() override;
  void onPressNow() override;
  void onKeepDrawing() override;
  void onSkipBreak() override;
  void onAddToHerbarium() override;
  void onOpenWrapups() override {}   // milestone 5
  void onOpenSettings() override {}  // milestone 5

  // Screen power, from the spec "Left alone" and "Performance".
  static constexpr uint32_t kReadyDimMs = 2u * 60u * 1000u;
  static constexpr uint32_t kReadySleepMs = 10u * 60u * 1000u;
  static constexpr uint32_t kFocusDimMs = 60u * 1000u;
  static constexpr uint32_t kNewSpeciesWaitMs = 10u * 1000u;
  static constexpr uint8_t kDimPercent = 30;

 private:
  void showReady();
  void showFocus();
  void showBreak(bool animate);
  void handle(core::Event e);
  void finishPlate();
  void abandonPlate();
  void updateScreenPower();
  core::DayNum today() const;
  uint8_t plateNoToday() const;
  void formatDate(char* out, size_t cap, core::LocalTime t) const;

  Platform& p_;
  ui::Screens& screens_;
  core::Settings settings_;
  core::History history_;
  core::WrapupMarks marks_;
  core::Timer timer_;
  core::Rng rng_{0};

  uint8_t species_ = 0;          // species of the plate being drawn
  core::LocalTime plateStart_ = 0;
  uint8_t plateNo_ = 1;
  uint32_t lastSecond_ = 0xFFFFFFFF;
  uint32_t pausedAtMs_ = 0;
  uint32_t shownPausedAgo_ = 0;
  uint32_t newSpeciesAtMs_ = 0;
  bool waitingNewSpecies_ = false;
  uint32_t lastTouchMs_ = 0;
  uint8_t backlight_ = 100;
  bool asleep_ = false;
  bool lidClosed_ = false;
};

}  // namespace app

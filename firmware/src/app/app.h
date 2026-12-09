// The app: joins the timer core, history and the screens. Knows nothing
// about chips; everything hardware-ish goes through Platform.
#pragma once
#include <limits.h>
#include <stdint.h>

#include "core/history.h"
#include "core/settings.h"
#include "core/species.h"
#include "core/timer.h"
#include "core/wrapups.h"
#include "ui/screens.h"

namespace app {

// BellAndPress: focus over, the bell with the press thunk 0.4 s in (the stamp landing).
enum class Sound : uint8_t { Press, NewSpecies, Bell, Page, BellAndPress };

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
  // After undated sessions were re-dated (the clock was just set): every section.
  virtual void saveHistory(const core::History& h, int dayEndHour) = 0;
  // Settings > Device > hold 3 s to reset: erases history, keeps settings.
  virtual void eraseHistory() = 0;
  // False until the RTC holds a real time (first boot, or the backup cell ran out).
  // Sessions on the unset clock are saved marked undated and re-dated once it is set.
  virtual bool clockValid() = 0;
  // A flash save failed this boot and none has worked since (Ready's settings dot).
  virtual bool saveFailed() { return false; }
  // Set by hand (Set the time screen): local wall time, converted with the saved zone.
  virtual void setLocalTime(core::LocalTime t) = 0;
  // Wi-Fi setup (access point + portal). The portal also sends the phone's time zone.
  virtual void startWifiSetup() = 0;
  virtual void stopWifiSetup() {}
  // Time left before the setup network closes on its own (10 minutes).
  virtual uint32_t setupMsLeft() { return 0; }
  // Battery for the Device header: 0..100, 101 = charging, -1 = not known.
  virtual int8_t batteryPercent() { return -1; }
  virtual const char* wifiName() = 0;      // "" when not set
  virtual const char* timeZoneName() = 0;  // "" when not set
};

class App : public ui::Actions {
 public:
  App(Platform& p, ui::Screens& screens) : p_(p), screens_(screens), timer_(settings_) {}

  core::Settings& settings() { return settings_; }
  core::History& history() { return history_; }
  core::WrapupMarks& marks() { return marks_; }
  // The model of the wrap-up pages now open (the simulator checks it).
  void wrapupModel(ui::WrapupModel& m) const { buildWrapup(m); }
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
  // The power key was held: save what is unsaved before the battery is cut.
  void onPowerOff();

  // For the device's power saving (review F2): the screen is dark (lid closed
  // or asleep), and how long until the app next needs to run (a timer ends or
  // a sound is due). UINT32_MAX when nothing is scheduled.
  bool screenOff() const { return backlight_ == 0; }
  uint32_t msUntilDue() const;

  // ui::Actions
  void onStart() override;
  void onPause() override;
  void onResume() override;
  void onStopAsked() override;
  void onStopNow() override;
  void onFinishAsked() override;
  void onFinishNow() override;
  void onKeepGoing() override;
  void onSkipBreak() override;
  void onAddToCollection() override;
  void onOpenHistory() override;
  void onOpenPlants() override;
  void onOpenSettings() override;
  void onBackToReady() override;
  void onSwipe(int dir) override;
  void onPrevPage() override { onSwipe(-1); }
  void onNextPage() override { onSwipe(+1); }
  void onCell(uint8_t cell) override;
  void onMoreSessions() override;
  void onBackToToday() override;
  void onPrevSession() override;
  void onNextSession() override;
  void onStep(uint8_t field, int dir) override;
  void onChimeChange() override;
  void onClockFormat(uint8_t h24) override;
  void onPlantCell(uint8_t cell) override;
  void onBackToPlants() override;
  void onBackToSettings() override;
  void onTryAgain() override;
  void onResetHeld() override;
  void onWifiRow() override;
  void onTimeZoneRow() override;
  void onSetTimeByHand() override;
  void onSaveTime() override;
  // The clock was set (NTP): leave Welcome and redraw.
  void onClockSet();
  // Joining the saved Wi-Fi or the time sync failed.
  void onClockSyncFailed();
  // The setup network closed: after 10 minutes with no phone (timedOut), or
  // because the phone sent its details.
  void onSetupClosed(bool timedOut);

  // Screen power, from the spec "Left alone" and "Performance".
  static constexpr uint32_t kReadyDimMs = 2u * 60u * 1000u;
  static constexpr uint32_t kReadySleepMs = 10u * 60u * 1000u;
  static constexpr uint32_t kFocusDimMs = 60u * 1000u;
  static constexpr uint32_t kThunkDelayMs = 400;  // the stamp lands about 0.4 s after the cut to the break
  static constexpr uint8_t kDimPercent = 30;  // dim level, capped at half the brightness setting (F13)

 private:
  void showReady();
  void showFocus(bool fadeIn = false);
  void showPaused(bool fade);
  void showBreak(bool animate);
  void playLater(Sound s, uint32_t delayMs);
  void replayIfUnseen();
  void formatClock(char* out, size_t cap, core::LocalTime t, bool suffix) const;
  void handle(core::Event e);
  void finishPlate();
  void abandonPlate();
  void updateScreenPower();
  uint8_t dimLevel() const;
  core::DayNum today() const;
  uint8_t plateNoToday() const;
  void formatDate(char* out, size_t cap, core::LocalTime t) const;
  // Wrap-ups and settings (app_pages.cpp)
  void openWrapups(const core::WrapupTargets& t, uint8_t page);
  void showWrapupPage(bool animate = false);
  void buildWrapup(ui::WrapupModel& m) const;
  // Today's sessions in time order (finished and unfinished); returns the count.
  size_t daySessions(core::Plate* out, size_t cap) const;
  // Today's page entries: finished sessions, boxes to go (-1), then unfinished
  // ones, as indexes into daySessions(). Returns the count.
  size_t dayEntries(const core::Plate* pl, size_t n, int8_t* out, size_t cap) const;
  void showSession();
  void markPageSeen(uint8_t page);
  void showSettingsPage();
  void buildPlants(ui::PlantsModel& m) const;
  void showPlantsPage();
  void openPhoneSetup(bool fromWelcome);
  ui::SettingsModel settingsModel();
  void leaveSettings();
  void maybeAutoWrapup();

  Platform& p_;
  ui::Screens& screens_;
  core::Settings settings_;
  core::History history_;
  core::WrapupMarks marks_;
  core::Timer timer_;
  core::Rng rng_{0};

  uint8_t species_ = 0;          // species of the plate being drawn
  core::LocalTime plateStart_ = 0;
  bool plateDated_ = false;  // the clock was valid when this plate started
  core::Marks plateMarks_{};  // misprint and paw print of the last finished session
  // The unset clock's last reading, so re-dating knows its offset from real time.
  core::LocalTime unsetLocal_ = 0;
  uint32_t unsetAtMs_ = 0;
  bool unsetSeen_ = false;
  uint8_t plateNo_ = 1;
  bool newPlant_ = false;       // New plant is up; it stays until tapped, the break runs under it
  ui::NewPlantModel newPlantModel_{};
  bool pressUnseen_ = false;    // focus ended on a dark or closed screen: replay the press on wake
  bool soundDue_ = false;       // a sound waiting soundDelayMs_ from soundFromMs_
  Sound soundLater_ = Sound::Press;
  uint32_t soundFromMs_ = 0;    // elapsed times only: a stored deadline breaks after 24.9 days
  uint32_t soundDelayMs_ = 0;
  int32_t lastMinute_ = -1;     // Ready's header clock
  uint32_t lastSecond_ = 0xFFFFFFFF;
  uint32_t pausedAtMs_ = 0;
  uint32_t shownPausedAgo_ = 0;
  bool welcomeOffered_ = false;  // the portal was opened after a failed sync (once per boot)
  uint32_t lastTouchMs_ = 0;
  uint8_t backlight_ = 100;
  bool asleep_ = false;
  bool lidClosed_ = false;
  // Wrap-ups and settings
  core::WrapupTargets wrapTargets_{};
  uint8_t wrapPage_ = 0;
  uint8_t todayPage_ = 0;              // Today's later pages ("+N")
  uint8_t sessionIdx_ = 0;             // Session detail: index in time order
  uint8_t settingsPage_ = 0;
  uint8_t plantsPage_ = 0;
  uint8_t plantsCell_ = 0;             // the Plant card's cell (its "‹ plants" goes back to the page)
  bool setupFromWelcome_ = false;      // Phone setup timed out: "set time by hand" instead of settings
  bool setupSaved_ = false;            // "SAVED" for 2 s, then back to Settings
  uint32_t setupSavedAtMs_ = 0;
  uint8_t setupMinutesShown_ = 0xFF;
  bool settingsDirty_ = false;
  uint8_t autoShown_ = 0;              // due wrap-ups already shown on their own (RAM only)
  core::DayNum lastDay_ = INT32_MIN;   // for the day-change housekeeping
  ui::SetTimeModel setTime_{};         // Set the time screen
};

}  // namespace app

// The herbarium screens (docs/ui-spec.md, docs/ui/reference/*.png).
// Screens only draw and report taps; all decisions are made in app/.
#pragma once
#include <stdint.h>

#include "lvgl.h"
#include "theme.h"

namespace ui {

class PlateView;

// Taps reported to the app.
class Actions {
 public:
  virtual ~Actions() = default;
  virtual void onStart() = 0;
  virtual void onPause() = 0;
  virtual void onResume() = 0;
  virtual void onEndHeld() = 0;        // "end" held 1 s on Paused
  virtual void onSkipAsked() = 0;      // "skip" on Focus (last 5 min only)
  virtual void onPressNow() = 0;       // "press it now" on Press it early?
  virtual void onKeepDrawing() = 0;    // "keep drawing"
  virtual void onSkipBreak() = 0;
  virtual void onAddToHerbarium() = 0;
  virtual void onOpenWrapups() = 0;    // date in Ready's header
  virtual void onOpenSettings() = 0;   // "SETTINGS ›" in Ready's header
  // Wrap-ups and settings
  virtual void onBackToReady() = 0;    // "‹ READY"
  virtual void onSwipe(int dir) = 0;   // -1 = swipe right (previous page), +1 = swipe left (next)
  virtual void onStep(uint8_t field, int dir) = 0;  // settings stepper, see SettingField
  virtual void onChimeChange() = 0;
  virtual void onClockFormat(bool h24) = 0;
  virtual void onResetHeld() = 0;      // "hold 3 s to reset"
  virtual void onWifiRow() = 0;
  virtual void onTimeZoneRow() = 0;
  // Setting the clock by hand (v1 works with no Wi-Fi)
  virtual void onSetTimeByHand() = 0;
  virtual void onSaveTime() = 0;
};

enum SettingField : uint8_t {
  kFieldFocus,
  kFieldShort,
  kFieldLong,
  kFieldLongEvery,
  kFieldGoal,
  kFieldBrightness,
  // Set the time by hand
  kFieldDay,
  kFieldMonth,
  kFieldYear,
  kFieldHour,
  kFieldMinute,
  kFieldCount
};

struct SetTimeModel {
  int16_t year;
  uint8_t month, day, hour, minute;  // month 1..12
  bool clock24h;
};

struct SettingsModel {
  uint8_t focusMin, shortMin, longMin, longEvery, goal, brightness;
  uint8_t chime;  // 0 soft, 1 off, 2 full (core::Chime)
  bool clock24h;
  char wifi[33];
  char timeZone[40];
};

// Wrap-up pages, in swipe order (spec "Wrap-ups (one set of pages)").
enum WrapupPage : uint8_t { kPageDay, kPageWeek, kPageMonth, kPageYear, kPageSpecies, kPageCount };

struct WrapupModel {
  // Day
  char dayTitle[32];        // "HERBARIUM · TUE 8 DEC"
  uint8_t dayCount, goal, sketches;
  uint16_t dayMinutes, streak;
  uint8_t daySpecies;       // distinct species today
  // Cells in page order (build-notes change 4, review F25): finished plates,
  // then one empty box per plate still to go, then sketches.
  uint8_t cellCount;        // up to 8
  struct Cell {
    uint8_t species;
    bool finished;          // pressed plate
    bool toGo;              // empty dashed box: a plate still to go today
    char time[8];
  } cells[8];
  uint8_t more;             // plates and sketches beyond the 8 cells
  // Week
  char weekTitle[40];       // "FOLIO · NOV 29 – DEC 5"
  uint8_t weekCounts[7];
  bool weekGoal[7];
  char weekLetters[8];      // "SMTWTFS" from the week start
  uint32_t weekPlates, weekMinutes;
  char weekBest[16];        // "WEDNESDAY" or ""
  // Month
  char monthTitle[48];      // "FLORA · NOVEMBER · 24 OF 30"
  uint8_t monthFirstCol;    // column of day 1 (0 = first column)
  uint8_t monthDays;
  uint8_t monthCounts[31];
  uint32_t monthPlates, monthMinutes;
  int16_t monthPctVsPrev;   // INT16_MIN when there is nothing to compare
  char prevMonthShort[4];   // "OCT"
  uint8_t monthNewSpecies;
  char weekdayLetters[8];   // header letters, from the week start
  // Year
  int16_t year;
  uint32_t yearPlates, yearMinutes;
  uint16_t yearMonths[12];
  uint8_t yearMostDrawn;    // 0xFF if none
  uint16_t yearLongestStreak;
  // Species
  uint32_t foundMask;
};

struct ReadyModel {
  char date[20];        // "TUE 8 DEC"
  bool newWrapup;       // orange dot after the date
  bool clockUnset;      // no real time yet: plates are not saved, say so
  uint8_t plateNo;      // next plate number today
  uint8_t focusMin, shortMin;
  uint8_t goal, done;
};

struct FocusModel {
  uint8_t species;
  uint8_t plateNo;
  char date[20];
  uint8_t focusMin;     // one scale tick per minute
};

struct BreakModel {
  bool isLong;
  uint8_t species;      // the plate just pressed
  uint8_t plateNo;
  char stampTime[8];    // "11:35"
  char stampDate[8];    // "8 DEC"
  uint8_t minutes;      // break length
  uint8_t folioCount;   // long break: last plates today (up to 4)
  uint8_t folio[4];     // species, oldest first
  uint8_t folioNo[4];   // plate numbers
  bool animatePress;
};

struct NewSpeciesModel {
  uint8_t species;
  uint8_t found;        // collection count including this one
};

// A settings value drawn centred between its - and + buttons.
struct ValueRef {
  lv_obj_t* value = nullptr;
  lv_obj_t* unit = nullptr;
  int16_t cx = 0;
};

class Screens {
 public:
  explicit Screens(Actions& a);
  ~Screens();

  void showReady(const ReadyModel& m);
  void showFocus(const FocusModel& m);
  // Called about once a second during focus (and while paused, frozen values).
  void focusTick(uint32_t remainingSec, uint16_t progressPermille, uint8_t minutesDone, bool canSkip);
  void showPaused(uint8_t minutesAgo);
  void showPressEarly(uint8_t minutesLeft);
  void showBreak(const BreakModel& m);
  void breakTick(uint32_t remainingSec);
  void showNewSpecies(const NewSpeciesModel& m);
  void showWrapup(uint8_t page, const WrapupModel& m);
  void showSettings(uint8_t page, const SettingsModel& m);
  // Update the stepper values in place (a held stepper keeps repeating).
  void refreshSettings(const SettingsModel& m);
  // Small message screens (Wi-Fi setup, time zone): title, body, one button.
  void showWelcome(const char* apName);
  void showSetTime(const SetTimeModel& m);
  void refreshSetTime(const SetTimeModel& m);

  enum class Kind : uint8_t { None, Ready, Focus, Paused, PressEarly, Break, NewSpecies, Wrapup, Settings, Welcome, SetTime };
  Kind kind() const { return kind_; }

 private:
  lv_obj_t* begin(lv_color_t ground, Kind k);
  void pagerDots(lv_obj_t* s, uint8_t page, uint8_t count, lv_color_t ink);
  void enableSwipe(lv_obj_t* s);
  void buildDay(lv_obj_t* s, const WrapupModel& m);
  void buildWeek(lv_obj_t* s, const WrapupModel& m);
  void buildMonth(lv_obj_t* s, const WrapupModel& m);
  void buildYear(lv_obj_t* s, const WrapupModel& m);
  void buildSpecies(lv_obj_t* s, const WrapupModel& m);
  void buildFocusBody(lv_obj_t* scr, const FocusModel& m, bool paused, bool confirm, uint8_t minutesLeft);
  void setTicks(uint8_t minutesDone);  // ticks done = minutesDone / minutesPerTick_

  Actions& actions_;
  Kind kind_ = Kind::None;
  lv_obj_t* screen_ = nullptr;
  PlateView* plate_ = nullptr;
  FocusModel focus_{};
  // Focus/paused widgets
  Digits digits_{};
  lv_obj_t* ticks_[90] = {};
  uint8_t tickCount_ = 0;
  uint8_t minutesPerTick_ = 1;
  uint8_t ticksDone_ = 0xFF;
  lv_obj_t* skip_ = nullptr;
  // Settings values, by SettingField (brightness uses the boxes).
  ValueRef values_[kFieldCount];
  lv_obj_t* brightBoxes_[7] = {};
  uint16_t lastProgress_ = 0;
  uint32_t lastRemaining_ = 0;
  uint8_t lastMinutesDone_ = 0;
  bool lastCanSkip_ = false;
};

}  // namespace ui

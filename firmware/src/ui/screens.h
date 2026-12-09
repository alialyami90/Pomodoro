// The herbarium screens (docs/ui-spec.md, docs/ui/reference/*.png).
// Screens only draw and report taps; all decisions are made in app/.
#pragma once
#include <stdint.h>

#include "lvgl.h"
#include "theme.h"

namespace ui {

class PlateView;

// Ignore every bound tap for the next ms: a screen opened by a tap whose own
// buttons sit under that finger (no double tap goes through).
void guardTaps(uint32_t ms);

// Taps reported to the app.
class Actions {
 public:
  virtual ~Actions() = default;
  virtual void onStart() = 0;          // "Start timer" on Ready
  virtual void onPause() = 0;
  virtual void onResume() = 0;
  virtual void onStopAsked() = 0;      // "stop" on Paused: Stop this session?
  virtual void onStopNow() = 0;        // "stop" on Stop this session?
  virtual void onFinishAsked() = 0;    // "finish" on Focus (last 5 min only): Finish early?
  virtual void onFinishNow() = 0;      // "finish now" on Finish early?
  virtual void onKeepGoing() = 0;      // "keep going" on either question
  virtual void onSkipBreak() = 0;
  virtual void onAddToCollection() = 0;  // New plant
  virtual void onOpenHistory() = 0;    // Ready's button row
  virtual void onOpenPlants() = 0;
  virtual void onOpenSettings() = 0;
  // History (header buttons and pages)
  virtual void onPrevPage() = 0;       // ‹ in a navigation header (like a swipe right)
  virtual void onNextPage() = 0;       // ›
  virtual void onCell(uint8_t cell) = 0;  // a session on Today: Session detail
  virtual void onMoreSessions() = 0;   // "+N" on Today: the next Today page
  virtual void onBackToToday() = 0;    // "‹ today" on Today page two and Session detail
  virtual void onPrevSession() = 0;    // Session detail "‹ prev"
  virtual void onNextSession() = 0;    // "next ›"
  // Plants
  virtual void onPlantCell(uint8_t cell) = 0;  // a found plant: its Plant card
  virtual void onBackToPlants() = 0;   // "‹ plants" on the Plant card
  // Phone setup
  virtual void onBackToSettings() = 0;  // "‹ settings" / "back to settings"
  virtual void onTryAgain() = 0;        // Phone setup timed out: open the setup network again
  // Settings and the rest
  virtual void onBackToReady() = 0;    // "‹ timer"
  virtual void onSwipe(int dir) = 0;   // -1 = swipe right (previous page), +1 = swipe left (next)
  virtual void onStep(uint8_t field, int dir) = 0;  // settings stepper, see SettingField
  virtual void onChimeChange() = 0;
  virtual void onClockFormat(uint8_t h24) = 0;  // 0 = 12 H, 1 = 24 H
  virtual void onResetHeld() = 0;      // "hold 3 s": erase all history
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
  uint8_t chime;  // 0 soft, 1 off, 2 loud (core::Chime)
  bool clock24h;
  bool saveFailed;     // header "NOT SAVED: RESTART" with an orange dot (both pages)
  int8_t battery;      // Device header "BATTERY 82%"; -1 unknown, 101 charging
  char wifi[33];
  char timeZone[40];
};

// Plants: six pages (common, hours and days, spring and summer, autumn and
// winter, milestones, feats), up to 6 cells each.
constexpr uint8_t kPlantPages = 6;
struct PlantsModel {
  uint8_t page;
  uint8_t found;             // "PLANTS 11/32"
  char subtitle[48];         // "COMMON · ANY SESSION"
  uint8_t count;             // cells on this page
  struct Cell {
    uint8_t species;
    bool found;
    bool misprint;           // its misprint is found: orange corner
    uint16_t grown;          // "×41"
    bool bar;                // the next milestone: a bar and "63/100"
    uint32_t barNow, barOf;
  } cells[6];
};

struct PlantCardModel {
  uint8_t species;
  char title[32];            // "PLANTS · COMMON"
  char facts[4][40];         // "FOUND IN ANY SESSION", "GROWN 37 TIMES", ...
  uint8_t factCount;
};

// History pages, in swipe order (Today, Week, Month, Year).
enum WrapupPage : uint8_t { kPageDay, kPageWeek, kPageMonth, kPageYear, kHistoryPages = 4 };

struct WrapupModel {
  // Today
  char dayTitle[32];        // "TODAY · TUE 8 DEC", or "TODAY · PAGE 2 OF 2"
  uint8_t todayPage;        // 0 = the History page; later pages hold the sessions past the first cells
  bool dayIsToday;          // a past day (a waiting wrap-up): "‹ back", no boxes to go
  uint8_t daySessions;      // finished and unfinished, for "11 SESSIONS TODAY" on later pages
  uint8_t dayCount, goal, sketches;
  uint16_t dayMinutes, streak;
  uint8_t daySpecies;       // distinct species today
  // Cells in page order (build-notes change 4, review F25): finished plates,
  // then one empty box per plate still to go, then sketches.
  uint8_t cellCount;        // up to 8
  struct Cell {
    uint8_t species;
    bool finished;          // finished session
    bool toGo;              // empty dashed box: a session still to go today
    bool misprint;
    uint16_t permille;      // unfinished: how much of the drawing it got
    uint8_t session;        // its place in the day, in time order (Session detail)
    char time[8];
  } cells[8];
  uint8_t more;             // sessions after these cells: the 8th cell is a "+N" button
  bool animate;             // History opened (not a page turn): cells and dots appear in order
  // Week
  char weekTitle[40];       // "WEEK · NOV 29–DEC 5"
  uint8_t weekCounts[7];
  bool weekGoal[7];
  char weekLetters[8];      // "SMTWTFS" from the week start
  uint32_t weekPlates, weekMinutes;
  char weekBest[16];        // "WEDNESDAY" or ""
  // Month
  char monthTitle[48];      // "MONTH · NOVEMBER"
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
  uint8_t yearFirstMonth;   // index of months listed from here (the first with a session)
  uint8_t yearLastMonth;    // to here (this month for the current year)
  uint16_t yearLongestStreak;
};

struct ReadyModel {
  char date[20];        // "TUE 8 DEC"
  char time[12];        // "10:42 AM", or "--:--" on the unset clock
  bool newSummary;      // orange dot on "history": a History summary is waiting
  bool clockUnset;      // header "CLOCK NOT SET" + dot, "set clock to save ›"
  bool saveFailed;      // orange dot on "settings" (UI PR 21)
  uint8_t sessionNo;    // next session number today
  uint8_t focusMin, shortMin;
  uint8_t goal, done;
  uint8_t found;        // plants found, of HERB_SPECIES_COUNT
  uint8_t toMilestone;  // "3 sessions to something new." when 1..5, else 0
};

struct FocusModel {
  uint8_t species;
  uint8_t sessionNo;
  char date[20];        // Paused header
  char ends[20];        // "ENDS 11:07" ("" on the unset clock)
  uint8_t focusMin;     // one scale tick per minute (or per 2, 3... for long settings)
};

struct BreakModel {
  bool isLong;
  uint8_t species;      // the plant just grown
  bool misprint, paw;   // its marks
  uint8_t sessionNo;
  char stampTime[8];    // "11:35"
  char stampDate[8];    // "8 DEC"
  uint8_t minutes;      // break length
  uint8_t sessionsDone; // long break: "Four sessions done."
  uint8_t folioCount;   // long break: last finished sessions today (up to 4)
  uint8_t folio[4];     // species, oldest first
  uint8_t folioNo[4];   // session numbers
  bool folioMisprint[4];
  bool animatePress;
};

struct NewPlantModel {
  uint8_t species;
  bool misprint;
  uint8_t found;        // plants found including this one
};

// Session detail: one session full size, from Today.
struct SessionModel {
  uint8_t species;
  bool finished, misprint, paw;
  uint16_t permille;        // unfinished: strokes it got
  bool dayIsToday;          // "‹ today", else "‹ back"
  uint8_t no, of;           // "SESSION 4 OF 6"
  char stampTime[8], stampDate[8];
  char facts[4][40];        // "11:10 – 11:35", "25 MIN FOCUS", "12TH FERN SO FAR", "PAW PRINT"
  uint8_t factCount;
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
  void setReadyTime(const char* time);  // header clock, each minute
  void showFocus(const FocusModel& m, bool fadeIn);  // fadeIn: from Paused (300 ms)
  // Called about once a second during focus.
  void focusTick(uint32_t remainingSec, uint16_t progressPermille, uint8_t minutesDone, bool canFinish);
  // fade: from Focus, plate and digits go to 45% over 300 ms.
  void showPaused(uint8_t stopsInMin, bool fade);
  void pausedTick(uint8_t stopsInMin);
  void showStopQuestion(uint8_t minutesIn);
  void showFinishEarly(uint8_t minutesLeft);
  void showBreak(const BreakModel& m);
  // The break screen's press again (it began while nobody could see it).
  void replayPress();
  // Each second of a break, also under New plant (its header countdown).
  void breakTick(uint32_t remainingSec);
  void showNewPlant(const NewPlantModel& m, uint32_t breakLeftSec);
  // The break ran out under New plant: header "BREAK OVER".
  void newPlantBreakOver();
  void showWrapup(uint8_t page, const WrapupModel& m);
  void showPlants(const PlantsModel& m);
  void showPlantCard(const PlantCardModel& m);
  // Phone setup from Settings: the setup network is open ("CLOSES IN 9 MIN").
  void showPhoneSetup(uint8_t minutesLeft);
  void phoneSetupTick(uint8_t minutesLeft);
  // The phone sent its details: "Saved." for 2 s, then the app goes back.
  void phoneSetupSaved();
  // No phone joined in 10 minutes. fromWelcome: "set time by hand" instead of
  // "back to settings", no header button.
  void showPhoneSetupTimedOut(bool fromWelcome);
  void showSession(const SessionModel& m);
  void showSettings(uint8_t page, const SettingsModel& m);
  // Update the stepper values in place (a held stepper keeps repeating).
  void refreshSettings(const SettingsModel& m);
  // Small message screens (Wi-Fi setup, time zone): title, body, one button.
  void showWelcome(const char* apName);
  void showSetTime(const SetTimeModel& m);
  void refreshSetTime(const SetTimeModel& m);

  enum class Kind : uint8_t {
    None, Ready, Focus, Paused, StopQuestion, FinishEarly, Break, NewPlant, Wrapup, Session, Plants, PlantCard,
    Settings, Welcome, SetTime, PhoneSetup, PhoneSetupTimedOut
  };
  Kind kind() const { return kind_; }

 private:
  lv_obj_t* begin(lv_color_t ground, Kind k);
  void pagerDots(lv_obj_t* s, uint8_t page, uint8_t count, lv_color_t ink);
  void enableSwipe(lv_obj_t* s);
  void buildDay(lv_obj_t* s, const WrapupModel& m);
  void buildWeek(lv_obj_t* s, const WrapupModel& m);
  void buildMonth(lv_obj_t* s, const WrapupModel& m);
  void buildYear(lv_obj_t* s, const WrapupModel& m);
  // The plate column of Focus and the screens over it (Paused, the questions).
  void buildPlate(lv_obj_t* s, lv_opa_t opa);
  void buildScale(lv_obj_t* s, int bottom);
  void setTicks(uint8_t minutesDone);  // ticks done = minutesDone / minutesPerTick_
  void dropStamp(lv_obj_t* stamp, uint32_t delayMs);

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
  lv_obj_t* finish_ = nullptr;
  lv_obj_t* readyTime_ = nullptr;
  lv_obj_t* pausedNote_ = nullptr;
  lv_obj_t* breakHeader_ = nullptr;  // New plant: "BREAK 04:12"
  lv_obj_t* setupLeft_ = nullptr;    // Phone setup: "CLOSES IN 9 MIN"
  lv_obj_t* stamp_ = nullptr;
  lv_obj_t* cards_[4] = {};
  uint8_t cardCount_ = 0;
  bool breakOver_ = false;
  // Settings values, by SettingField (brightness uses the boxes).
  ValueRef values_[kFieldCount];
  lv_obj_t* brightBoxes_[7] = {};
  uint16_t lastProgress_ = 0;
  uint32_t lastRemaining_ = 0;
  uint8_t lastMinutesDone_ = 0;
  bool lastCanFinish_ = false;
};

}  // namespace ui

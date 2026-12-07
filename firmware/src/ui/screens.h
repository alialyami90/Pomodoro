// The herbarium screens (docs/ui-spec.md, docs/ui/reference/*.png).
// Screens only draw and report taps; all decisions are made in app/.
#pragma once
#include <stdint.h>

#include "lvgl.h"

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
};

struct ReadyModel {
  char date[20];        // "TUE 8 DEC"
  bool newWrapup;       // orange dot after the date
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

  enum class Kind : uint8_t { None, Ready, Focus, Paused, PressEarly, Break, NewSpecies };
  Kind kind() const { return kind_; }

 private:
  lv_obj_t* begin(lv_color_t ground, Kind k);
  void buildFocusBody(lv_obj_t* scr, const FocusModel& m, bool paused, bool confirm, uint8_t minutesLeft);
  void setTicks(uint8_t done);

  Actions& actions_;
  Kind kind_ = Kind::None;
  lv_obj_t* screen_ = nullptr;
  PlateView* plate_ = nullptr;
  FocusModel focus_{};
  // Focus/paused widgets
  struct DigitsRef {
    lv_obj_t* under = nullptr;
    lv_obj_t* top = nullptr;
  } digits_;
  lv_obj_t* ticks_[90] = {};
  uint8_t tickCount_ = 0;
  uint8_t ticksDone_ = 0xFF;
  lv_obj_t* skip_ = nullptr;
  uint16_t lastProgress_ = 0;
  uint32_t lastRemaining_ = 0;
  uint8_t lastMinutesDone_ = 0;
  bool lastCanSkip_ = false;
};

}  // namespace ui

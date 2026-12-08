// Pomodoro session state machine. Plain C++: no Arduino, no hardware.
//
// Time comes in as a monotonic millisecond counter (millis() on the device).
// Differences are taken with unsigned arithmetic, so the 49-day wrap of
// millis() is harmless.
//
// Flow (Herbarium spec, "Interaction and navigation"):
//   Ready --start--> Focus --pause--> Paused --resume--> Focus
//   Focus --time up / pressEarly--> Pressed --beginBreak--> ShortBreak | LongBreak
//   Paused --endEarly / 30 min idle--> Ready  (unfinished sketch, does not count)
//   Break --time up / skipBreak--> Ready
//
// "Pressed" is a short hold between the end of focus and the break so the UI
// can show the New species screen first. The app calls beginBreak() right away
// when there is nothing to show.
#pragma once
#include <stdint.h>

#include "settings.h"

namespace core {

enum class Mode : uint8_t { Ready, Focus, Paused, Pressed, ShortBreak, LongBreak };

enum class Event : uint8_t {
  None,
  FocusStarted,
  Paused,
  Resumed,
  FocusFinished,   // plate counts (time up or pressed early)
  FocusAbandoned,  // unfinished sketch (ended while paused, or paused too long)
  BreakStarted,
  BreakEnded,      // time up; now Ready (the bell rings)
  BreakSkipped,    // skipped by the user, or the book was closed; now Ready, no bell (review F11)
};

class Timer {
 public:
  static constexpr uint32_t kMaxPauseMs = 30u * 60u * 1000u;
  static constexpr uint32_t kPressEarlyWindowMs = 5u * 60u * 1000u;

  // Durations are copied from settings at the start of each session, so a
  // settings change mid-cycle only applies to the next focus or break.
  explicit Timer(const Settings& s) : settings_(&s) {}

  Mode mode() const { return mode_; }
  bool isBreak() const { return mode_ == Mode::ShortBreak || mode_ == Mode::LongBreak; }

  // Commands. Each returns the event it caused (Event::None if not allowed).
  Event start(uint32_t nowMs);
  Event pause(uint32_t nowMs);
  Event resume(uint32_t nowMs);
  Event endEarly(uint32_t nowMs);    // from Paused only; unfinished sketch
  Event pressEarly(uint32_t nowMs);  // from Focus, only in the last 5 minutes
  bool canPressEarly(uint32_t nowMs) const;
  // finishedToday: finished plates today including the one just pressed.
  Event beginBreak(uint32_t nowMs, uint16_t finishedToday);
  Event skipBreak(uint32_t nowMs);

  // Advance time. Returns the event caused by time passing, if any.
  Event tick(uint32_t nowMs);

  // Total length of the current focus or break, in ms.
  uint32_t durationMs() const { return durationMs_; }
  uint32_t elapsedMs(uint32_t nowMs) const;
  uint32_t remainingMs(uint32_t nowMs) const;
  // Whole seconds left, rounded up (so the display shows 25:00 at the start
  // and 00:00 only when time is really up).
  uint32_t remainingSec(uint32_t nowMs) const { return (remainingMs(nowMs) + 999) / 1000; }
  // Progress of the current focus or break, 0..1000 (permille).
  uint16_t progressPermille(uint32_t nowMs) const;
  // Focus minutes credited to the last finished or abandoned plate.
  uint8_t lastFocusMinutes() const { return lastFocusMinutes_; }

  // Restore a focus session that was running before a reboot is not supported
  // (spec: power lost during focus keeps the plate as an unfinished sketch);
  // reset() returns to Ready without any event.
  void reset() { mode_ = Mode::Ready; }

 private:
  Event finishFocus(uint32_t nowMs);
  void startSpan(uint32_t nowMs, uint32_t durMs) {
    startMs_ = nowMs;
    durationMs_ = durMs;
    pausedAccumMs_ = 0;
  }

  const Settings* settings_;
  Mode mode_ = Mode::Ready;
  uint32_t startMs_ = 0;
  uint32_t durationMs_ = 0;
  uint32_t pausedAccumMs_ = 0;  // time spent paused within this focus
  uint32_t pausedAtMs_ = 0;
  uint8_t lastFocusMinutes_ = 0;
};

}  // namespace core

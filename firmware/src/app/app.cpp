#include "app.h"

#include <stdio.h>

namespace app {

using core::Event;
using core::Mode;

static const char* kDays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
static const char* kMonths[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};

void App::formatDate(char* out, size_t cap, core::LocalTime t) const {
  const core::DayNum d = static_cast<core::DayNum>(core::floorDiv(t, 86400));
  const core::Date c = core::civilFromDays(d);
  snprintf(out, cap, "%s %d %s", kDays[core::weekday(d)], c.day, kMonths[c.month - 1]);
}

core::DayNum App::today() const { return core::logicalDay(p_.localNow(), settings_.dayEndHour); }

uint8_t App::plateNoToday() const {
  // Plates today, finished and sketched, plus the one about to start.
  const core::DaySummary s = history_.day(today());
  const int n = s.plates + s.sketches + 1;
  return static_cast<uint8_t>(n > 99 ? 99 : n);
}

void App::begin(const core::PendingPlate* lostFocus) {
  rng_.state = p_.random() | 1u;
  settings_.sanitize();
  // Undated sessions loaded from flash lost their clock offset with the reboot.
  history_.markUndatedFromEarlierBoot();
  if (lostFocus) {
    const core::Plate sketch = core::sketchFromPending(*lostFocus);
    history_.add(sketch, settings_.dailyGoal, settings_.dayEndHour);
    p_.savePlate(history_, sketch, settings_.dayEndHour);
  }
  if (lostFocus) p_.clearPending();
  lastTouchMs_ = p_.millis();
  p_.setBacklight(settings_.brightness);
  backlight_ = settings_.brightness;
  if (!p_.clockValid() && !p_.wifiName()[0]) {
    // First power-on: learn the time first.
    p_.startWifiSetup();
    screens_.showWelcome("herbarium-setup");
  } else {
    // The clock was lost but the home Wi-Fi is known: the device joins it a
    // few seconds after boot. Ready shows CLOCK NOT SET meanwhile, and the
    // setup network opens only if that fails (review F7).
    showReady();
  }
}

void App::onClockSyncFailed() {
  if (p_.clockValid() || welcomeOffered_) return;
  if (timer_.mode() != Mode::Ready || screens_.kind() != ui::Screens::Kind::Ready) return;
  welcomeOffered_ = true;  // once per boot; Settings and CLOCK NOT SET stay available
  p_.startWifiSetup();
  screens_.showWelcome("herbarium-setup");
}

void App::onSetupClosed(bool timedOut) {
  // The setup network is gone: no screen may keep pointing to it (review F7).
  const ui::Screens::Kind k = screens_.kind();
  setupFromWelcome_ = k == ui::Screens::Kind::Welcome;
  if (k == ui::Screens::Kind::Welcome) {
    if (timedOut) screens_.showPhoneSetupTimedOut(true);
    else showReady();  // the phone sent its details; the clock sync follows
  } else if (k == ui::Screens::Kind::PhoneSetup) {
    if (timedOut) {
      screens_.showPhoneSetupTimedOut(false);
    } else {
      // "Saved" for 2 s, then back to Settings (ui-spec "How the screens are linked").
      screens_.phoneSetupSaved();
      setupSaved_ = true;
      setupSavedAtMs_ = p_.millis();
    }
  }
}

// ------------------------------------------------------------------ screens

void App::formatClock(char* out, size_t cap, core::LocalTime t, bool suffix) const {
  int h = core::hourOf(t);
  const int mi = static_cast<int>((core::floorDiv(t, 60) % 60 + 60) % 60);
  if (settings_.clock24h) {
    snprintf(out, cap, "%02d:%02d", h, mi);
    return;
  }
  const bool pm = h >= 12;
  h %= 12;
  if (h == 0) h = 12;
  if (suffix) snprintf(out, cap, "%d:%02d %s", h, mi, pm ? "PM" : "AM");
  else snprintf(out, cap, "%d:%02d", h, mi);
}

void App::showReady() {
  ui::ReadyModel m{};
  const core::LocalTime now = p_.localNow();
  formatDate(m.date, sizeof(m.date), now);
  m.clockUnset = !p_.clockValid();
  if (m.clockUnset) snprintf(m.time, sizeof(m.time), "--:--");
  else formatClock(m.time, sizeof(m.time), now, true);
  lastMinute_ = static_cast<int32_t>(core::floorDiv(now, 60));
  m.newSummary = core::dueWrapups(now, settings_, history_, marks_) != 0;
  m.saveFailed = p_.saveFailed();
  m.sessionNo = plateNoToday();
  m.focusMin = settings_.focusMin;
  m.shortMin = settings_.shortMin;
  m.goal = settings_.dailyGoal;
  m.done = history_.finishedOn(today());
  for (uint8_t i = 0; i < core::kSpeciesCount; ++i) m.found += (history_.foundMask() >> i) & 1u;
  const uint32_t left = core::sessionsToNextMilestone(history_.finishedTotal(), history_.foundMask());
  m.toMilestone = static_cast<uint8_t>(left <= 5 ? left : 0);
  screens_.showReady(m);
}

void App::showFocus(bool fadeIn) {
  ui::FocusModel m{};
  m.species = species_;
  m.sessionNo = plateNo_;
  const core::LocalTime now = p_.localNow();
  formatDate(m.date, sizeof(m.date), now);
  if (p_.clockValid()) {
    char t[12];
    formatClock(t, sizeof(t), now + static_cast<core::LocalTime>(timer_.remainingSec(p_.millis())), false);
    snprintf(m.ends, sizeof(m.ends), "ENDS %s", t);
  }
  m.focusMin = static_cast<uint8_t>(timer_.durationMs() / 60000u);
  screens_.showFocus(m, fadeIn);
  lastSecond_ = 0xFFFFFFFF;
}

void App::showPaused(bool fade) {
  const uint32_t ago = (p_.millis() - pausedAtMs_) / 60000u;
  const uint32_t maxMin = core::Timer::kMaxPauseMs / 60000u;
  screens_.showPaused(static_cast<uint8_t>(ago >= maxMin ? 0 : maxMin - ago), fade);
  shownPausedAgo_ = ago;
}

void App::showBreak(bool animate) {
  ui::BreakModel m{};
  m.isLong = timer_.mode() == Mode::LongBreak;
  m.species = species_;
  m.misprint = plateMarks_.misprint;
  m.paw = plateMarks_.paw;
  m.sessionNo = plateNo_;
  const core::LocalTime end = p_.localNow();
  formatClock(m.stampTime, sizeof(m.stampTime), end, false);
  const core::Date c = core::civilFromDays(static_cast<core::DayNum>(core::floorDiv(end, 86400)));
  snprintf(m.stampDate, sizeof(m.stampDate), "%d %s", c.day, kMonths[c.month - 1]);
  m.minutes = static_cast<uint8_t>(timer_.durationMs() / 60000u);
  m.sessionsDone = settings_.longEvery;
  m.animatePress = animate;
  if (m.isLong) {
    // The last finished sessions of the plate's day, oldest first, up to 4.
    static core::Plate day[64];
    const core::DayNum d = core::logicalDay(plateStart_, settings_.dayEndHour);
    const size_t n = history_.platesOn(d, settings_.dayEndHour, day, 64);
    uint8_t no = 0, count = 0;
    uint8_t idx[64], nos[64];
    for (size_t i = 0; i < n; ++i) {
      ++no;
      if (!day[i].finished) continue;
      idx[count] = static_cast<uint8_t>(i);
      nos[count] = no;
      ++count;
    }
    const uint8_t start = count > 4 ? count - 4 : 0;
    for (uint8_t i = start; i < count; ++i) {
      const core::Plate& p = day[idx[i]];
      m.folio[m.folioCount] = p.species;
      m.folioNo[m.folioCount] = nos[i];
      m.folioMisprint[m.folioCount] = p.flags & core::kPlateMisprint;
      ++m.folioCount;
    }
  }
  screens_.showBreak(m);
  lastSecond_ = 0xFFFFFFFF;
}

void App::playLater(Sound s, uint32_t delayMs) {
  if (settings_.chime == core::Chime::Off) return;
  soundLater_ = s;
  soundFromMs_ = p_.millis();
  soundDelayMs_ = delayMs;
  soundDue_ = true;
}

// ----------------------------------------------------------------- actions

void App::onStart() {
  if (timer_.mode() != Mode::Ready) return;
  const core::LocalTime now = p_.localNow();
  plateDated_ = p_.clockValid();
  core::PickInput in{};
  in.start = now;
  in.dayEndHour = settings_.dayEndHour;
  in.dated = plateDated_;
  in.foundMask = history_.foundMask();
  in.last = history_.lastSpecies();
  species_ = core::pickPlant(in, history_.collection().pick, rng_);
  plateStart_ = now;
  // A session started on the unset clock keeps that time and is saved marked
  // undated, even if the clock is set before it ends; re-dating moves it.
  plateNo_ = plateNoToday();
  handle(timer_.start(p_.millis()));
}

void App::onPause() { handle(timer_.pause(p_.millis())); }
void App::onResume() { handle(timer_.resume(p_.millis())); }

void App::onStopAsked() {
  if (timer_.mode() != Mode::Paused) return;
  screens_.showStopQuestion(static_cast<uint8_t>(timer_.elapsedMs(p_.millis()) / 60000u));
}

void App::onStopNow() { handle(timer_.endEarly(p_.millis())); }

void App::onFinishAsked() {
  const uint32_t now = p_.millis();
  if (!timer_.canPressEarly(now)) return;
  const uint32_t left = (timer_.remainingMs(now) + 59999u) / 60000u;
  screens_.showFinishEarly(static_cast<uint8_t>(left));
}

void App::onFinishNow() { handle(timer_.pressEarly(p_.millis())); }

void App::onKeepGoing() {
  // From Finish early? back to Focus; from Stop this session? back to Paused.
  if (timer_.mode() == Mode::Focus) showFocus();
  else if (timer_.mode() == Mode::Paused) showPaused(false);
}

void App::onSkipBreak() { handle(timer_.skipBreak(p_.millis())); }

void App::onAddToCollection() {
  if (!newPlant_) return;
  newPlant_ = false;
  if (timer_.isBreak()) {
    // Now the press: fill, stamp and thunk, as at the end of any focus.
    showBreak(true);
    playLater(Sound::Press, kThunkDelayMs);
  } else {
    showReady();  // the break ran out under New plant
  }
}

// ------------------------------------------------------------------ events

void App::finishPlate() {
  core::Plate p{};
  p.start = static_cast<uint32_t>(plateStart_);
  p.minutes = timer_.lastFocusMinutes();
  p.species = species_;
  p.finished = 1;
  plateMarks_ = core::rollMarks(rng_);
  p.flags = static_cast<uint8_t>((plateMarks_.misprint ? core::kPlateMisprint : 0) |
                                 (plateMarks_.paw ? core::kPlatePaw : 0) | (plateDated_ ? 0 : core::kPlateUndated));
  // The plate's own logical day (a plate started 03:40 and pressed 04:05 belongs to yesterday).
  const core::DayNum plateDay = core::logicalDay(plateStart_, settings_.dayEndHour);
  // Saved even on the unset clock, marked undated (docs/ui-spec.md "Clock never set").
  const core::AddResult r = history_.add(p, settings_.dailyGoal, settings_.dayEndHour);
  p_.savePlate(history_, p, settings_.dayEndHour);
  p_.clearPending();
  // Nobody saw the press (screen dimmed or off, book closed): replay it on wake.
  pressUnseen_ = lidClosed_ || backlight_ < settings_.brightness;
  newPlant_ = r.newSpecies;
  if (newPlant_) {
    // New plant stays until tapped while the break runs under it (critique).
    newPlantModel_ = ui::NewPlantModel{};
    newPlantModel_.species = species_;
    newPlantModel_.misprint = plateMarks_.misprint;
    for (uint8_t i = 0; i < core::kSpeciesCount; ++i) newPlantModel_.found += (history_.foundMask() >> i) & 1u;
    if (settings_.chime != core::Chime::Off) p_.play(Sound::Bell);
    playLater(Sound::NewSpecies, kThunkDelayMs);
  } else if (settings_.chime != core::Chime::Off) {
    p_.play(Sound::BellAndPress);  // the bell at zero, the thunk with the stamp
  }
  handle(timer_.beginBreak(p_.millis(), history_.finishedOn(plateDay)));
}

void App::abandonPlate() {
  // A session stopped under a minute (tap or the pause limit) leaves nothing:
  // no record, no session number, the no-skip run untouched (ui-spec, Paused:
  // "none if under a minute"). Power-loss recovery keeps its session.
  if (timer_.lastFocusMinutes() == 0) {
    p_.clearPending();
    showReady();
    return;
  }
  core::Plate p{};
  p.start = static_cast<uint32_t>(plateStart_);
  p.minutes = timer_.lastFocusMinutes();
  p.species = species_;
  p.finished = 0;
  p.flags = plateDated_ ? 0 : core::kPlateUndated;
  history_.add(p, settings_.dailyGoal, settings_.dayEndHour);
  p_.savePlate(history_, p, settings_.dayEndHour);
  p_.clearPending();
  showReady();
}

void App::handle(Event e) {
  switch (e) {
    case Event::FocusStarted: {
      core::PendingPlate pend{};
      pend.start = static_cast<uint32_t>(plateStart_);
      pend.species = species_;
      pend.flags = plateDated_ ? 0 : core::kPlateUndated;
      p_.savePending(pend);
      showFocus();
      break;
    }
    case Event::Paused: {
      pausedAtMs_ = p_.millis();
      shownPausedAgo_ = 0;
      core::PendingPlate pend{};
      pend.start = static_cast<uint32_t>(plateStart_);
      pend.species = species_;
      pend.minutesDone = static_cast<uint8_t>(timer_.elapsedMs(p_.millis()) / 60000u);
      pend.flags = plateDated_ ? 0 : core::kPlateUndated;
      p_.savePending(pend);
      showPaused(true);
      break;
    }
    case Event::Resumed: showFocus(true); break;
    case Event::FocusFinished: finishPlate(); break;
    case Event::FocusAbandoned: abandonPlate(); break;
    case Event::BreakStarted:
      if (newPlant_) screens_.showNewPlant(newPlantModel_, timer_.remainingSec(p_.millis()));
      else showBreak(true);
      break;
    case Event::BreakSkipped:
      history_.breakSkipped();  // the no-skip run starts again (sweet pea)
      [[fallthrough]];
    case Event::BreakEnded:
      // The bell is for a break that ran out with nobody there, not for a tap on skip.
      if (e == Event::BreakEnded && settings_.chime != core::Chime::Off) p_.play(Sound::Bell);
      lastTouchMs_ = p_.millis();  // "Left alone" counts from here
      pressUnseen_ = false;
      if (newPlant_ && screens_.kind() == ui::Screens::Kind::NewPlant) {
        // New plant stays until tapped: header "BREAK OVER", its button goes
        // to Ready. Also when the book is closed on it during the break (the
        // break ends quietly, the no-skip run restarts above).
        screens_.newPlantBreakOver();
        break;
      }
      newPlant_ = false;
      showReady();
      break;
    case Event::None: break;
  }
}

void App::update() {
  const uint32_t now = p_.millis();
  handle(timer_.tick(now));

  if (soundDue_ && now - soundFromMs_ >= soundDelayMs_) {
    soundDue_ = false;
    if (settings_.chime != core::Chime::Off) p_.play(soundLater_);
  }

  const Mode m = timer_.mode();
  const uint32_t sec = now / 1000u;
  if (sec != lastSecond_) {
    lastSecond_ = sec;
    if (!p_.clockValid()) {
      unsetLocal_ = p_.localNow();
      unsetAtMs_ = now;
      unsetSeen_ = true;
    } else {
      // The clock turned valid on its own (an RTC read that works on a later
      // try, review F20): re-date as if it had just been set.
      if (unsetSeen_) onClockSet();
      const core::DayNum d = today();
      if (d != lastDay_) {
        lastDay_ = d;
        // Plate records are trimmed only when a plate lands in a newer month
        // (History::trimToTwoMonths), never by the clock (review F3). What a
        // day change does: pull wrap-up marks back if the clock went backwards.
        if (core::clampMarks(p_.localNow(), settings_, history_, marks_)) p_.saveMarks(marks_);
        // A Ready screen left overnight must show the new day (review F5).
        if (screens_.kind() == ui::Screens::Kind::Ready) showReady();
      }
    }
    if (m == Mode::Focus && screens_.kind() == ui::Screens::Kind::Focus) {
      const uint32_t elapsed = timer_.elapsedMs(now);
      screens_.focusTick(timer_.remainingSec(now), timer_.progressPermille(now),
                         static_cast<uint8_t>(elapsed / 60000u), timer_.canPressEarly(now));
    } else if (m == Mode::Paused && screens_.kind() == ui::Screens::Kind::Paused) {
      const uint32_t ago = (now - pausedAtMs_) / 60000u;
      if (ago != shownPausedAgo_) {
        shownPausedAgo_ = ago;
        const uint32_t maxMin = core::Timer::kMaxPauseMs / 60000u;
        screens_.pausedTick(static_cast<uint8_t>(ago >= maxMin ? 0 : maxMin - ago));
      }
    } else if (timer_.isBreak()) {
      screens_.breakTick(timer_.remainingSec(now));
    } else if (screens_.kind() == ui::Screens::Kind::PhoneSetup) {
      if (setupSaved_) {
        if (now - setupSavedAtMs_ >= 2000u) {
          setupSaved_ = false;
          showSettingsPage();
        }
      } else {
        const uint32_t left = p_.setupMsLeft();
        const uint8_t min = static_cast<uint8_t>((left + 59999u) / 60000u);
        if (min != setupMinutesShown_) {
          setupMinutesShown_ = min;
          screens_.phoneSetupTick(min);
        }
      }
    } else if (m == Mode::Ready) {
      if (screens_.kind() == ui::Screens::Kind::Ready && p_.clockValid()) {
        const core::LocalTime t = p_.localNow();
        const int32_t minute = static_cast<int32_t>(core::floorDiv(t, 60));
        if (minute != lastMinute_) {
          lastMinute_ = minute;
          char clock[12];
          formatClock(clock, sizeof(clock), t, true);
          screens_.setReadyTime(clock);
        }
      }
      maybeAutoWrapup();
    }
  }
  updateScreenPower();
}

// ------------------------------------------------------------ screen power

uint32_t App::msUntilDue() const {
  const uint32_t now = p_.millis();
  uint32_t due = UINT32_MAX;
  const Mode m = timer_.mode();
  if (m == Mode::Focus || timer_.isBreak()) due = timer_.remainingMs(now);
  if (soundDue_) {
    const uint32_t gone = now - soundFromMs_;
    const uint32_t l = gone >= soundDelayMs_ ? 0 : soundDelayMs_ - gone;
    if (l < due) due = l;
  }
  return due;
}

void App::updateScreenPower() {
  if (lidClosed_) return;
  const uint32_t idle = p_.millis() - lastTouchMs_;
  uint8_t want = settings_.brightness;
  const Mode m = timer_.mode();
  if (m == Mode::Ready) {
    if (idle >= kReadySleepMs) want = 0;
    else if (idle >= kReadyDimMs) want = dimLevel();
  } else if (m == Mode::Focus) {
    if (idle >= kFocusDimMs) want = dimLevel();
  } else if (timer_.isBreak() && pressUnseen_ && backlight_ < want) {
    // Focus ended on a dimmed screen: it stays dim (the bell calls) until a
    // touch wakes it and the press replays (build-notes "Motion").
    want = backlight_;
  }
  if (want != backlight_) {
    if (want == 0 && screens_.kind() == ui::Screens::Kind::Settings) leaveSettings();
    backlight_ = want;
    asleep_ = want < settings_.brightness;
    p_.setBacklight(want);
  }
}

uint8_t App::dimLevel() const {
  // Dimming must never brighten a low setting (review F13).
  uint8_t d = static_cast<uint8_t>(settings_.brightness / 2);
  if (d > kDimPercent) d = kDimPercent;
  return d ? d : 1;
}

void App::replayIfUnseen() {
  // The press happened on a dark screen or in the closed book: show it once
  // now that someone can see it (build-notes "Motion", once per break).
  if (!pressUnseen_) return;
  if (!timer_.isBreak() || screens_.kind() != ui::Screens::Kind::Break) return;
  pressUnseen_ = false;
  screens_.replayPress();
  playLater(Sound::Press, 600);
}

bool App::onTouch() {
  lastTouchMs_ = p_.millis();
  if (asleep_ || lidClosed_) {
    const bool wasOff = backlight_ == 0;
    asleep_ = false;
    backlight_ = settings_.brightness;
    p_.setBacklight(backlight_);
    replayIfUnseen();
    // Woken from sleep: Ready may show an old day (review F5).
    if (wasOff && screens_.kind() == ui::Screens::Kind::Ready) showReady();
    return true;  // first tap only wakes the screen
  }
  return false;
}

void App::onLid(bool closed) {
  lidClosed_ = closed;
  if (closed) {
    if (screens_.kind() == ui::Screens::Kind::Settings) leaveSettings();
    // Focus keeps running with the screen off and the chime still sounds.
    // Closing the book on a break ends it quietly (no bell from the closed
    // book) and sleeps, like closing on Ready (review F9). A break that began
    // while the book was already closed (focus ended inside) keeps running.
    if (timer_.isBreak()) handle(timer_.skipBreak(p_.millis()));
    p_.setBacklight(0);
    backlight_ = 0;
  } else {
    lastTouchMs_ = p_.millis();
    backlight_ = settings_.brightness;
    asleep_ = false;
    p_.setBacklight(backlight_);
    replayIfUnseen();
    if (screens_.kind() == ui::Screens::Kind::Ready) showReady();  // F5: may show an old day
  }
}

}  // namespace app

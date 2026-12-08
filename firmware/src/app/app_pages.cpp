// Wrap-up pages and settings: building their models from History and Settings,
// and the taps and swipes on them.
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "app.h"

namespace app {

using core::Mode;

namespace {

const char* kDayShort[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
const char* kDayLong[] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
const char* kMonShort[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
const char* kMonLong[] = {"JANUARY", "FEBRUARY", "MARCH",     "APRIL",   "MAY",      "JUNE",
                          "JULY",    "AUGUST",   "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};
const char kLetters[] = "SMTWTFS";

// Steppers on the Set the time screen wrap around (59 -> 00), except the year.
void stepTime(ui::SetTimeModel& t, uint8_t field, int dir) {
  auto wrap = [](int v, int lo, int hi) { return v < lo ? hi : (v > hi ? lo : v); };
  const int d = dir > 0 ? 1 : -1;
  switch (field) {
    case ui::kFieldYear: {
      const int y = t.year + d;
      t.year = static_cast<int16_t>(y < 2026 ? 2026 : (y > 2099 ? 2099 : y));
      break;
    }
    case ui::kFieldMonth: t.month = static_cast<uint8_t>(wrap(t.month + d, 1, 12)); break;
    case ui::kFieldHour: t.hour = static_cast<uint8_t>(wrap(t.hour + d, 0, 23)); break;
    case ui::kFieldMinute: t.minute = static_cast<uint8_t>(wrap(t.minute + d, 0, 59)); break;
    default: break;
  }
  const int dim = core::civilFromDays(core::daysFromCivil(t.month == 12 ? t.year + 1 : t.year, t.month % 12 + 1, 1) - 1).day;
  if (field == ui::kFieldDay) t.day = static_cast<uint8_t>(wrap(t.day + d, 1, dim));
  if (t.day > dim) t.day = static_cast<uint8_t>(dim);
}

int popcount32(uint32_t v) {
  int n = 0;
  for (; v; v &= v - 1) ++n;
  return n;
}

}  // namespace

// ------------------------------------------------------------------ wrap-ups

void App::onOpenPlants() {
  // Until the Plants pages are built (milestone 7 part 4), the old species page.
  core::WrapupTargets t = core::wrapupTargets(p_.localNow(), settings_, history_);
  openWrapups(t, ui::kPageSpecies);
}

void App::onOpenHistory() {
  // From the date on Ready. With a wrap-up waiting (the orange dot), open the
  // periods that are due, biggest due page first, so a tapped-away wrap-up can
  // still be seen (review F4). Otherwise the current day, week, month and year.
  const core::LocalTime now = p_.localNow();
  const uint8_t due = core::dueWrapups(now, settings_, history_, marks_);
  if (due) {
    const core::WrapupTargets t = core::wrapupTargets(now, settings_, history_);
    for (int w = static_cast<int>(core::Wrapup::Year); w >= 0; --w)
      if (due & (1u << w)) {
        openWrapups(t, static_cast<uint8_t>(w));  // Wrapup order matches the first four pages
        return;
      }
  }
  const core::DayNum d = today();
  core::WrapupTargets t;
  t.day = d;
  t.week = core::weekStartOf(d, settings_.weekStart);
  t.month = core::monthKey(d);
  t.year = core::civilFromDays(d).year;
  openWrapups(t, ui::kPageDay);
}

void App::openWrapups(const core::WrapupTargets& t, uint8_t page) {
  wrapTargets_ = t;
  wrapPage_ = page;
  showWrapupPage();
}

void App::showWrapupPage() {
  static ui::WrapupModel m;  // about 300 bytes; static keeps it off the loop task stack
  memset(&m, 0, sizeof(m));
  buildWrapup(m);
  screens_.showWrapup(wrapPage_, m);
  markPageSeen(wrapPage_);
  if (settings_.chime == core::Chime::Full) p_.play(Sound::Page);
}

void App::markPageSeen(uint8_t page) {
  // A page counts as seen when it is on screen for the period it shows.
  const core::LocalTime now = p_.localNow();
  const core::WrapupTargets cur = core::wrapupTargets(now, settings_, history_);
  // Only the period that is due right now counts (==, review F4): seeing
  // today's page in the morning must not mark yesterday's wrap-up as seen.
  core::WrapupMarks before = marks_;
  bool shown = false;
  core::Wrapup w = core::Wrapup::Day;
  switch (page) {
    case ui::kPageDay: shown = wrapTargets_.day == cur.day; w = core::Wrapup::Day; break;
    case ui::kPageWeek: shown = wrapTargets_.week == cur.week; w = core::Wrapup::Week; break;
    case ui::kPageMonth: shown = wrapTargets_.month == cur.month; w = core::Wrapup::Month; break;
    case ui::kPageYear: shown = wrapTargets_.year == cur.year; w = core::Wrapup::Year; break;
    default: break;
  }
  if (shown) core::markSeen(w, now, settings_, history_, marks_);
  if (memcmp(&before, &marks_, sizeof(marks_)) != 0) p_.saveMarks(marks_);
}

void App::maybeAutoWrapup() {
  // Only on Ready, never during focus or a break; the biggest due one first.
  if (timer_.mode() != Mode::Ready || screens_.kind() != ui::Screens::Kind::Ready || lidClosed_) return;
  const uint8_t due = core::dueWrapups(p_.localNow(), settings_, history_, marks_);
  autoShown_ &= due;  // forget the ones that were seen
  // Once tapped away, the rest sit behind the date (orange dot) instead of popping up again.
  if (!(due & static_cast<uint8_t>(~autoShown_))) return;
  autoShown_ |= due;
  const core::WrapupTargets t = core::wrapupTargets(p_.localNow(), settings_, history_);
  for (int w = static_cast<int>(core::Wrapup::Year); w >= 0; --w) {
    if (due & (1u << w)) {
      // Wrapup enum order matches the first four pages.
      openWrapups(t, static_cast<uint8_t>(w));
      return;
    }
  }
}

void App::buildWrapup(ui::WrapupModel& m) const {
  const int deh = settings_.dayEndHour;
  m.goal = settings_.dailyGoal;

  // ---- Day
  {
    const core::DayNum d = wrapTargets_.day;
    const core::Date c = core::civilFromDays(d);
    snprintf(m.dayTitle, sizeof(m.dayTitle), "HERBARIUM \xC2\xB7 %s %d %s", kDayShort[core::weekday(d)], c.day,
             kMonShort[c.month - 1]);
    const core::DaySummary s = history_.day(d);
    m.dayCount = s.plates;
    if (s.goal) m.goal = s.goal;
    m.sketches = s.sketches;
    m.dayMinutes = s.minutes;
    m.streak = history_.currentStreak(d);
    core::Plate plates[64];
    const size_t n = history_.platesOn(d, deh, plates, 64);
    uint32_t seen = 0;
    uint8_t finished = 0;
    for (size_t i = 0; i < n; ++i) {
      if (!plates[i].finished) continue;
      ++finished;
      if (plates[i].species < core::kSpeciesCap) seen |= 1u << plates[i].species;
    }
    // Page order (F25, reference "Unfinished sketch"): finished plates, empty
    // boxes for the plates still to go, then sketches. Sketches keep their
    // cells: the boxes only fill what is left after plates and sketches. Past
    // 8 cells the rest is "+N MORE" (5 finished, goal 8, 1 sketch: 5 + 2 + 1).
    auto addCell = [&](const core::Plate* pl) {
      if (m.cellCount >= 8) {
        if (pl) ++m.more;
        return;
      }
      ui::WrapupModel::Cell& cell = m.cells[m.cellCount++];
      cell.toGo = pl == nullptr;
      if (!pl) return;
      cell.species = pl->species;
      cell.finished = pl->finished != 0;
      {
        const core::LocalTime t = pl->start;
        int h = core::hourOf(t);
        const int mi = static_cast<int>(core::floorDiv(t, 60) % 60 + 60) % 60;
        if (settings_.clock24h) {
          snprintf(cell.time, sizeof(cell.time), "%02d:%02d", h, mi);
        } else {
          const char ap = h < 12 ? 'a' : 'p';
          h %= 12;
          if (h == 0) h = 12;
          snprintf(cell.time, sizeof(cell.time), "%d:%02d%c", h, mi, ap);
        }
      }
    };
    for (size_t i = 0; i < n; ++i)
      if (plates[i].finished) addCell(&plates[i]);
    const int sketchCells = static_cast<int>(n) - finished;
    const int toGo = m.goal > finished ? m.goal - finished : 0;
    const int roomForBoxes = 8 - finished - sketchCells;
    for (int k = 0; k < toGo && k < roomForBoxes; ++k) addCell(nullptr);
    for (size_t i = 0; i < n; ++i)
      if (!plates[i].finished) addCell(&plates[i]);
    m.daySpecies = static_cast<uint8_t>(popcount32(seen));
  }

  // ---- Week
  {
    const core::DayNum w0 = wrapTargets_.week;
    const core::Date a = core::civilFromDays(w0), b = core::civilFromDays(w0 + 6);
    snprintf(m.weekTitle, sizeof(m.weekTitle), "FOLIO \xC2\xB7 %s %d \xE2\x80\x93 %s %d", kMonShort[a.month - 1], a.day,
             kMonShort[b.month - 1], b.day);
    for (int i = 0; i < 7; ++i) {
      const core::DaySummary s = history_.day(w0 + i);
      m.weekCounts[i] = s.plates;
      m.weekGoal[i] = s.goalMet();
      m.weekLetters[i] = kLetters[(settings_.weekStart + i) % 7];
      m.weekdayLetters[i] = m.weekLetters[i];
    }
    const core::RangeStats r = history_.range(w0, w0 + 6, deh);
    m.weekPlates = r.plates;
    m.weekMinutes = r.minutes;
    if (r.bestCount > 0) snprintf(m.weekBest, sizeof(m.weekBest), "%s", kDayLong[core::weekday(r.bestDay)]);
  }

  // ---- Month
  {
    const int32_t key = wrapTargets_.month;
    const core::DayNum first = core::monthFirstDay(key), last = core::monthLastDay(key);
    m.monthDays = static_cast<uint8_t>(last - first + 1);
    m.monthFirstCol = static_cast<uint8_t>((core::weekday(first) - settings_.weekStart + 7) % 7);
    for (int i = 0; i < m.monthDays && i < 31; ++i) m.monthCounts[i] = history_.day(first + i).plates;
    const core::RangeStats r = history_.range(first, last, deh);
    m.monthPlates = r.plates;
    m.monthMinutes = r.minutes;
    m.monthNewSpecies = static_cast<uint8_t>(popcount32(r.newSpeciesMask));
    const int mon = static_cast<int>(((key % 12) + 12) % 12);
    snprintf(m.monthTitle, sizeof(m.monthTitle), "FLORA \xC2\xB7 %s \xC2\xB7 %u OF %u", kMonLong[mon], r.activeDays,
             m.monthDays);
    const core::RangeStats prev = history_.range(core::monthFirstDay(key - 1), core::monthLastDay(key - 1), deh);
    m.monthPctVsPrev = INT16_MIN;
    if (prev.plates > 0) {
      const long pct = (static_cast<long>(r.plates) - static_cast<long>(prev.plates)) * 100 / static_cast<long>(prev.plates);
      m.monthPctVsPrev = static_cast<int16_t>(pct > 999 ? 999 : pct);
    }
    snprintf(m.prevMonthShort, sizeof(m.prevMonthShort), "%s", kMonShort[(mon + 11) % 12]);
  }

  // ---- Year
  {
    m.year = static_cast<int16_t>(wrapTargets_.year);
    const core::YearTotal* y = history_.year(m.year);
    m.yearMostDrawn = 0xFF;
    if (y) {
      m.yearPlates = y->plates;
      m.yearMinutes = y->minutes;
      m.yearLongestStreak = y->longestStreak;
      m.yearMostDrawn = history_.mostDrawn(m.year);
    }
    for (int i = 0; i < 12; ++i) {
      const int32_t key = m.year * 12 + i;
      m.yearMonths[i] = static_cast<uint16_t>(history_.range(core::monthFirstDay(key), core::monthLastDay(key), deh).plates);
    }
  }

  m.foundMask = history_.foundMask();
}

void App::onSwipe(int dir) {
  const ui::Screens::Kind k = screens_.kind();
  if (k == ui::Screens::Kind::Wrapup) {
    const int next = wrapPage_ + (dir > 0 ? 1 : -1);
    if (next < 0 || next >= ui::kPageCount) return;
    wrapPage_ = static_cast<uint8_t>(next);
    showWrapupPage();
  } else if (k == ui::Screens::Kind::Settings) {
    const int next = settingsPage_ + (dir > 0 ? 1 : -1);
    if (next < 0 || next > 1) return;
    settingsPage_ = static_cast<uint8_t>(next);
    showSettingsPage();
  }
}

void App::onBackToReady() {
  if (screens_.kind() == ui::Screens::Kind::Settings) leaveSettings();
  showReady();
}

// ------------------------------------------------------------------ settings

void App::onOpenSettings() {
  settingsPage_ = 0;
  settingsDirty_ = false;
  showSettingsPage();
}

ui::SettingsModel App::settingsModel() {
  ui::SettingsModel m{};
  m.focusMin = settings_.focusMin;
  m.shortMin = settings_.shortMin;
  m.longMin = settings_.longMin;
  m.longEvery = settings_.longEvery;
  m.goal = settings_.dailyGoal;
  m.brightness = settings_.brightness;
  m.chime = static_cast<uint8_t>(settings_.chime);
  m.clock24h = settings_.clock24h;
  snprintf(m.wifi, sizeof(m.wifi), "%s", p_.wifiName());
  snprintf(m.timeZone, sizeof(m.timeZone), "%s", p_.timeZoneName());
  return m;
}

void App::showSettingsPage() { screens_.showSettings(settingsPage_, settingsModel()); }

void App::onPowerOff() {
  // Plates and the focus in progress are already in flash (saved at session
  // boundaries); only settings changed on an open Settings page can be pending.
  leaveSettings();
}

void App::leaveSettings() {
  // One flash write per visit, not one per stepper press.
  if (settingsDirty_) {
    settings_.sanitize();
    p_.saveSettings(settings_);
    settingsDirty_ = false;
  }
}

void App::onStep(uint8_t field, int dir) {
  switch (field) {
    case ui::kFieldFocus:
      settings_.focusMin = static_cast<uint8_t>(core::stepValue(core::kFocusRange, settings_.focusMin, dir));
      break;
    case ui::kFieldShort:
      settings_.shortMin = static_cast<uint8_t>(core::stepValue(core::kShortRange, settings_.shortMin, dir));
      break;
    case ui::kFieldLong:
      settings_.longMin = static_cast<uint8_t>(core::stepValue(core::kLongRange, settings_.longMin, dir));
      break;
    case ui::kFieldLongEvery:
      settings_.longEvery = static_cast<uint8_t>(core::stepValue(core::kLongEveryRange, settings_.longEvery, dir));
      break;
    case ui::kFieldGoal:
      settings_.dailyGoal = static_cast<uint8_t>(core::stepValue(core::kGoalRange, settings_.dailyGoal, dir));
      break;
    case ui::kFieldDay:
    case ui::kFieldMonth:
    case ui::kFieldYear:
    case ui::kFieldHour:
    case ui::kFieldMinute:
      stepTime(setTime_, field, dir);
      screens_.refreshSetTime(setTime_);
      return;
    case ui::kFieldBrightness:
      settings_.brightness = static_cast<uint8_t>(core::stepValue(core::kBrightnessRange, settings_.brightness, dir));
      backlight_ = settings_.brightness;
      p_.setBacklight(backlight_);
      break;
    default:
      return;
  }
  settingsDirty_ = true;
  screens_.refreshSettings(settingsModel());
}

void App::onChimeChange() {
  // soft -> full -> off -> soft; play the new one so it can be heard.
  switch (settings_.chime) {
    case core::Chime::Soft: settings_.chime = core::Chime::Full; break;
    case core::Chime::Full: settings_.chime = core::Chime::Off; break;
    default: settings_.chime = core::Chime::Soft; break;
  }
  settingsDirty_ = true;
  if (settings_.chime != core::Chime::Off) p_.play(Sound::Bell);
  showSettingsPage();
}

void App::onClockFormat(bool h24) {
  if (settings_.clock24h == h24) return;
  settings_.clock24h = h24;
  settingsDirty_ = true;
  showSettingsPage();
}

void App::onResetHeld() {
  history_.clear();
  marks_ = core::WrapupMarks{};
  autoShown_ = 0;
  lastDay_ = INT32_MIN;
  p_.eraseHistory();
  leaveSettings();
  showReady();
}

void App::onWifiRow() {
  leaveSettings();
  p_.startWifiSetup();
  screens_.showWelcome("herbarium-setup");
}

// The setup page reads the phone's time zone, so both rows open it.
void App::onTimeZoneRow() { onWifiRow(); }

void App::onSetTimeByHand() {
  // Start from the clock as it stands (2026-01-01 10:00 when it was never set).
  const core::LocalTime now = p_.localNow();
  const core::DayNum d = static_cast<core::DayNum>(core::floorDiv(now, 86400));
  const core::Date c = core::civilFromDays(d);
  setTime_.year = static_cast<int16_t>(c.year < 2026 ? 2026 : c.year);
  setTime_.month = static_cast<uint8_t>(c.month);
  setTime_.day = static_cast<uint8_t>(c.day);
  setTime_.hour = static_cast<uint8_t>(core::hourOf(now));
  setTime_.minute = static_cast<uint8_t>((core::floorDiv(now, 60) % 60 + 60) % 60);
  setTime_.clock24h = settings_.clock24h;
  screens_.showSetTime(setTime_);
}

void App::onSaveTime() {
  if (!p_.clockValid()) {  // the unset clock's reading, just before it is replaced
    unsetLocal_ = p_.localNow();
    unsetAtMs_ = p_.millis();
    unsetSeen_ = true;
  }
  p_.setLocalTime(core::localFromCivil(setTime_.year, setTime_.month, setTime_.day, setTime_.hour, setTime_.minute));
  onClockSet();
}

void App::onClockSet() {
  // Sessions saved on the unset clock get their real dates (spec "Clock never
  // set"): this boot's move by the clock's offset, earlier boots' go to today.
  const core::LocalTime real = p_.localNow();
  const bool offsetKnown = unsetSeen_;
  const core::LocalTime unsetNow =
      offsetKnown ? unsetLocal_ + static_cast<core::LocalTime>((p_.millis() - unsetAtMs_) / 1000u) : real;
  // A focus started on the unset clock and still running gets its real start
  // now, so it is saved dated when it ends (review of PR 22).
  const core::Mode mode = timer_.mode();
  if (!plateDated_ && (mode == core::Mode::Focus || mode == core::Mode::Paused)) {
    if (offsetKnown) plateStart_ += real - unsetNow;
    else plateStart_ = real - static_cast<core::LocalTime>(timer_.elapsedMs(p_.millis()) / 1000u);
    plateDated_ = true;
    core::PendingPlate pend{};
    pend.start = static_cast<uint32_t>(plateStart_);
    pend.species = species_;
    if (mode == core::Mode::Paused) pend.minutesDone = static_cast<uint8_t>(timer_.elapsedMs(p_.millis()) / 60000u);
    p_.savePending(pend);
  }
  if (history_.undatedCount() > 0) {
    // Without a reading of the unset clock the offset is unknown: then every
    // undated session goes to the day the clock was set, never "offset 0".
    if (!offsetKnown) history_.markUndatedFromEarlierBoot();
    history_.redate(unsetNow, real, settings_.dailyGoal, settings_.dayEndHour);
    p_.saveHistory(history_, settings_.dayEndHour);
  }
  unsetSeen_ = false;
  lastDay_ = INT32_MIN;
  autoShown_ = 0;
  const ui::Screens::Kind k = screens_.kind();
  if (k == ui::Screens::Kind::Welcome || k == ui::Screens::Kind::SetTime || k == ui::Screens::Kind::Ready) showReady();
  else if (k == ui::Screens::Kind::Focus) showFocus();  // "ENDS 11:07" now that the time is known
  else if (k == ui::Screens::Kind::Settings) showSettingsPage();
}

}  // namespace app

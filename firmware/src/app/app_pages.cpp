// Wrap-up pages and settings: building their models from History and Settings,
// and the taps and swipes on them.
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "app.h"
#include "ui/plant_text.h"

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
  // A due week, month or year with no sessions shows the current one instead
  // (UI review of PR 26: no "YEAR · 2025" with nothing in it).
  const core::DayNum d = today();
  const int deh = settings_.dayEndHour;
  if (history_.range(t.week, t.week + 6, deh).plates == 0) wrapTargets_.week = core::weekStartOf(d, settings_.weekStart);
  if (history_.range(core::monthFirstDay(t.month), core::monthLastDay(t.month), deh).plates == 0)
    wrapTargets_.month = core::monthKey(d);
  const core::YearTotal* y = history_.year(t.year);
  if (!y || y->plates == 0) wrapTargets_.year = core::civilFromDays(d).year;
  wrapPage_ = page;
  todayPage_ = 0;
  showWrapupPage(true);
}

void App::showWrapupPage(bool animate) {
  static ui::WrapupModel m;  // about 400 bytes; static keeps it off the loop task stack
  memset(&m, 0, sizeof(m));
  buildWrapup(m);
  m.animate = animate;
  screens_.showWrapup(wrapPage_, m);
  markPageSeen(wrapPage_);
  if (settings_.chime == core::Chime::Full) p_.play(Sound::Page);
}

size_t App::daySessions(core::Plate* out, size_t cap) const {
  const size_t n = history_.platesOn(wrapTargets_.day, settings_.dayEndHour, out, cap);
  for (size_t i = 1; i < n; ++i)  // time order (kept plates are nearly sorted)
    for (size_t j = i; j > 0 && out[j].start < out[j - 1].start; --j) {
      const core::Plate t = out[j];
      out[j] = out[j - 1];
      out[j - 1] = t;
    }
  return n;
}

size_t App::dayEntries(const core::Plate* pl, size_t n, int8_t* out, size_t cap) const {
  size_t k = 0, finished = 0;
  for (size_t i = 0; i < n && k < cap; ++i)
    if (pl[i].finished) {
      out[k++] = static_cast<int8_t>(i);
      ++finished;
    }
  // Boxes only fill what is left of the first page after every session, and
  // only on today's page: a past day shows only what was done (ui-spec "Past days").
  const core::DaySummary s = history_.day(wrapTargets_.day);
  const size_t goal = s.goal ? s.goal : settings_.dailyGoal;
  const size_t toGo = wrapTargets_.day == today() && goal > finished ? goal - finished : 0;
  const size_t room = n < 8 ? 8 - n : 0;
  for (size_t b = 0; b < toGo && b < room && k < cap; ++b) out[k++] = -1;
  for (size_t i = 0; i < n && k < cap; ++i)
    if (!pl[i].finished) out[k++] = static_cast<int8_t>(i);
  return k;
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

  // ---- Day (Today and its later pages)
  {
    const core::DayNum d = wrapTargets_.day;
    const core::Date c = core::civilFromDays(d);
    const core::DaySummary s = history_.day(d);
    m.dayCount = s.plates;
    if (s.goal) m.goal = s.goal;
    m.sketches = s.sketches;
    m.dayMinutes = s.minutes;
    m.streak = history_.currentStreak(d);
    static core::Plate plates[64];
    const size_t n = daySessions(plates, 64);
    m.daySessions = static_cast<uint8_t>(n);
    uint32_t seen = 0;
    for (size_t i = 0; i < n; ++i)
      if (plates[i].finished && plates[i].species < core::kSpeciesCap) seen |= 1u << plates[i].species;
    m.daySpecies = static_cast<uint8_t>(popcount32(seen));
    // Page order (F25): finished sessions, a box per session still to go,
    // then unfinished ones. Each page holds 8 cells; with more left, the 8th
    // is a "+N" button to the next page.
    int8_t entries[80];
    const size_t total = dayEntries(plates, n, entries, 80);
    uint8_t pages = 1;
    for (size_t rem = total; rem > 8; rem -= 7) ++pages;
    m.todayPage = todayPage_ < pages ? todayPage_ : static_cast<uint8_t>(pages - 1);
    const size_t from = static_cast<size_t>(m.todayPage) * 7;
    const size_t left = total - from;
    const size_t shown = left > 8 ? 7 : left;
    m.dayIsToday = d == today();
    if (m.todayPage == 0) {
      if (m.dayIsToday)
        snprintf(m.dayTitle, sizeof(m.dayTitle), "TODAY \xC2\xB7 %s %d %s", kDayShort[core::weekday(d)], c.day,
                 kMonShort[c.month - 1]);
      else
        snprintf(m.dayTitle, sizeof(m.dayTitle), "%s %d %s", kDayLong[core::weekday(d)], c.day, kMonShort[c.month - 1]);
    } else {
      if (m.dayIsToday)
        snprintf(m.dayTitle, sizeof(m.dayTitle), "TODAY \xC2\xB7 PAGE %u OF %u", m.todayPage + 1u, pages);
      else
        snprintf(m.dayTitle, sizeof(m.dayTitle), "%s %d %s \xC2\xB7 PAGE %u OF %u", kDayShort[core::weekday(d)], c.day,
                 kMonShort[c.month - 1], m.todayPage + 1u, pages);
    }
    for (size_t k = 0; k < shown; ++k) {
      ui::WrapupModel::Cell& cell = m.cells[m.cellCount++];
      const int8_t e = entries[from + k];
      cell.toGo = e < 0;
      if (e < 0) continue;
      const core::Plate& pl = plates[e];
      cell.session = static_cast<uint8_t>(e);
      cell.species = pl.species;
      cell.finished = pl.finished != 0;
      cell.misprint = (pl.flags & core::kPlateMisprint) != 0;
      const uint8_t planned = settings_.focusMin ? settings_.focusMin : 25;
      cell.permille = static_cast<uint16_t>(pl.minutes >= planned ? 1000 : pl.minutes * 1000u / planned);
      formatClock(cell.time, sizeof(cell.time), pl.start, false);
    }
    if (left > 8)
      for (size_t k = from + 7; k < total; ++k)
        if (entries[k] >= 0) ++m.more;
  }

  // ---- Week
  {
    const core::DayNum w0 = wrapTargets_.week;
    const core::Date a = core::civilFromDays(w0), b = core::civilFromDays(w0 + 6);
    snprintf(m.weekTitle, sizeof(m.weekTitle), "WEEK \xC2\xB7 %s %d\xE2\x80\x93%s%s%d", kMonShort[a.month - 1], a.day,
             a.month == b.month ? "" : kMonShort[b.month - 1], a.month == b.month ? "" : " ", b.day);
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
    snprintf(m.monthTitle, sizeof(m.monthTitle), "MONTH \xC2\xB7 %s", kMonLong[mon]);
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
    // The index lists months from the first with a session to this month
    // (December for a past year).
    const core::Date now = core::civilFromDays(today());
    m.yearLastMonth = static_cast<uint8_t>(now.year == m.year ? now.month - 1 : 11);
    m.yearFirstMonth = m.yearLastMonth;
    for (int i = 0; i <= m.yearLastMonth; ++i)
      if (m.yearMonths[i]) {
        m.yearFirstMonth = static_cast<uint8_t>(i);
        break;
      }
  }

  m.foundMask = history_.foundMask();
}

void App::onSwipe(int dir) {
  const ui::Screens::Kind k = screens_.kind();
  if (k == ui::Screens::Kind::Wrapup) {
    // History turns through its four pages; Today's later pages and the old
    // species page do not swipe.
    if (wrapPage_ >= ui::kHistoryPages || (wrapPage_ == ui::kPageDay && todayPage_ > 0)) return;
    const int next = wrapPage_ + (dir > 0 ? 1 : -1);
    if (next < 0 || next >= ui::kHistoryPages) return;
    wrapPage_ = static_cast<uint8_t>(next);
    showWrapupPage();
  } else if (k == ui::Screens::Kind::Settings) {
    const int next = settingsPage_ + (dir > 0 ? 1 : -1);
    if (next < 0 || next > 1) return;
    settingsPage_ = static_cast<uint8_t>(next);
    showSettingsPage();
  }
}

// Screens opened by a tap whose buttons sit under the finger ignore taps for
// 400 ms (review: no double tap goes through).
void App::onMoreSessions() {
  ++todayPage_;
  showWrapupPage();
  ui::guardTaps(400);
}

void App::onCell(uint8_t cell) {
  static ui::WrapupModel m;
  memset(&m, 0, sizeof(m));
  buildWrapup(m);
  if (cell >= m.cellCount || m.cells[cell].toGo) return;
  sessionIdx_ = m.cells[cell].session;
  showSession();
  ui::guardTaps(400);
}

void App::onBackToToday() {
  if (screens_.kind() == ui::Screens::Kind::Wrapup) todayPage_ = 0;  // from a later page: the first
  wrapPage_ = ui::kPageDay;
  showWrapupPage();
  ui::guardTaps(400);
}

void App::onPrevSession() {
  if (sessionIdx_ == 0) return;
  --sessionIdx_;
  showSession();
}

void App::onNextSession() {
  ++sessionIdx_;
  showSession();
}

void App::showSession() {
  static core::Plate plates[64];
  const size_t n = daySessions(plates, 64);
  if (n == 0) {
    onBackToToday();
    return;
  }
  if (sessionIdx_ >= n) sessionIdx_ = static_cast<uint8_t>(n - 1);
  const core::Plate& pl = plates[sessionIdx_];
  ui::SessionModel m{};
  m.species = pl.species;
  m.finished = pl.finished != 0;
  m.misprint = (pl.flags & core::kPlateMisprint) != 0;
  m.paw = (pl.flags & core::kPlatePaw) != 0;
  const uint8_t planned = settings_.focusMin ? settings_.focusMin : 25;
  m.permille = static_cast<uint16_t>(pl.minutes >= planned ? 1000 : pl.minutes * 1000u / planned);
  m.no = static_cast<uint8_t>(sessionIdx_ + 1);
  m.of = static_cast<uint8_t>(n);
  m.dayIsToday = wrapTargets_.day == today();
  const core::LocalTime end = pl.start + pl.minutes * 60u;
  formatClock(m.stampTime, sizeof(m.stampTime), end, false);
  const core::Date dd = core::civilFromDays(core::logicalDay(pl.start, settings_.dayEndHour));
  snprintf(m.stampDate, sizeof(m.stampDate), "%d %s", dd.day, kMonShort[dd.month - 1]);
  char a[12], b[12];
  formatClock(a, sizeof(a), pl.start, false);
  formatClock(b, sizeof(b), end, true);  // "6:30 – 6:55 AM" in 12-hour mode
  snprintf(m.facts[m.factCount++], sizeof(m.facts[0]), "%s \xE2\x80\x93 %s", a, b);
  if (m.finished) {
    snprintf(m.facts[m.factCount++], sizeof(m.facts[0]), "%u MIN FOCUS", pl.minutes);
    char name[20], ord[8];  // common names are at most 14 letters
    ui::plantNameCaps(name, sizeof(name), pl.species);
    // The plant's last word ("12TH FERN SO FAR"), but the full name where the
    // last word alone reads oddly (UI review of PR 26).
    const char* last = strrchr(name, ' ');
    const core::Species sp = static_cast<core::Species>(pl.species);
    if (sp == core::Species::MorningGlory || sp == core::Species::SweetPea || sp == core::Species::StudyLeaf)
      last = nullptr;
    const unsigned nth = history_.grownUpTo(pl.species, pl.start);
    const unsigned t = nth % 100, u = nth % 10;
    snprintf(ord, sizeof(ord), "%u%s", nth,
             (t >= 11 && t <= 13) ? "TH" : u == 1 ? "ST" : u == 2 ? "ND" : u == 3 ? "RD" : "TH");
    char* f = m.facts[m.factCount++];
    snprintf(f, sizeof(m.facts[0]), "%s %s SO FAR", ord, last ? last + 1 : name);
    if (strlen(f) > 25) snprintf(f, sizeof(m.facts[0]), "%s %s", ord, last ? last + 1 : name);  // 154 px
    if (m.paw && m.misprint) snprintf(m.facts[m.factCount++], sizeof(m.facts[0]), "MISPRINT \xC2\xB7 PAW PRINT");
    else if (m.paw) snprintf(m.facts[m.factCount++], sizeof(m.facts[0]), "PAW PRINT");
    else if (m.misprint) snprintf(m.facts[m.factCount++], sizeof(m.facts[0]), "MISPRINT");
  } else {
    snprintf(m.facts[m.factCount++], sizeof(m.facts[0]), "%u OF %u MIN", pl.minutes, planned);
    snprintf(m.facts[m.factCount++], sizeof(m.facts[0]), "STOPPED EARLY");
  }
  screens_.showSession(m);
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

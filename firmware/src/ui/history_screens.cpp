// History: Today (and its later pages), Week, Month, Year, and Session detail.
// Layout: docs/ui/screens.md; recipes: docs/ui/build-notes.md.
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "assets/herb_fonts.h"
#include "assets/herb_images.h"
#include "assets/herb_species.h"
#include "plant_text.h"
#include "plate_view.h"
#include "screens.h"
#include "theme.h"
#include "widgets.h"

namespace ui {

namespace {

const char* kMonthNames[] = {"January", "February", "March",     "April",   "May",      "June",
                             "July",    "August",   "September", "October", "November", "December"};

lv_obj_t* frameBox(lv_obj_t* p, int x, int y, int w, int h, lv_color_t c) {
  lv_obj_t* b = box(p, x, y, w, h);
  lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_border_color(b, c, 0);
  lv_obj_set_style_border_opa(b, LV_OPA_COVER, 0);
  return b;
}

lv_obj_t* rule(lv_obj_t* p, int x, int y, int w, lv_color_t c) {
  lv_obj_t* r = box(p, x, y, w, 1);
  lv_obj_set_style_bg_color(r, c, 0);
  lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
  return r;
}

// Mono lines with the mockups' line pitch.
lv_obj_t* lines(lv_obj_t* p, const lv_font_t* f, lv_color_t c, int x, int y, int pitch, const char* text, int w = 0) {
  lv_obj_t* l = label(p, f, c, x, y, text);
  lv_obj_set_style_text_line_space(l, pitch - f->line_height, 0);
  if (w > 0) {
    lv_obj_set_width(l, w);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  }
  return l;
}

// "History page open" (build-notes "Motion"): cells and dots appear in
// order, 40 ms apart, 150 ms fade each. Opacity on small objects only, no layer.
void appear(lv_obj_t* o, uint32_t order) {
  lv_obj_set_style_opa(o, LV_OPA_TRANSP, 0);
  lv_obj_fade_in(o, 150, 40u * order);
}

// A transparent container for one cell or one day, so it fades as one.
lv_obj_t* group(lv_obj_t* p, int x, int y, int w, int h) {
  lv_obj_t* g = box(p, x, y, w, h);
  lv_obj_remove_flag(g, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(g, LV_OBJ_FLAG_SCROLLABLE);
  return g;
}

// Month day grid (build-notes "Month dots"), drawn straight in the draw event.
struct MonthGrid {
  uint8_t firstCol, days;
  uint8_t counts[31];
  int maxCount, pitch;
  int32_t reveal;  // ms into the open motion (INT32_MAX: all shown)
};
MonthGrid gMonth;
const char* const kDayNums[31] = {"1",  "2",  "3",  "4",  "5",  "6",  "7",  "8",  "9",  "10", "11",
                                  "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22",
                                  "23", "24", "25", "26", "27", "28", "29", "30", "31"};

void drawMonth(lv_event_t* e) {
  lv_obj_t* o = static_cast<lv_obj_t*>(lv_event_get_target(e));
  lv_layer_t* layer = lv_event_get_layer(e);
  lv_area_t a;
  lv_obj_get_coords(o, &a);
  const MonthGrid& g = gMonth;
  const float colW = 31.43f;
  for (int d = 0; d < g.days; ++d) {
    // Each day fades in 40 ms after the one before, over 150 ms.
    const int32_t t = g.reveal == INT32_MAX ? 150 : g.reveal - 40 * d;
    if (t <= 0) continue;
    const lv_opa_t opa = static_cast<lv_opa_t>(t >= 150 ? 255 : t * 255 / 150);
    const int cell = g.firstCol + d;
    const int x = a.x1 + static_cast<int>((cell % 7) * colW);
    const int y = a.y1 + (cell / 7) * g.pitch;  // the number's top
    lv_draw_label_dsc_t ld;
    lv_draw_label_dsc_init(&ld);
    ld.font = fonts().mono10;
    ld.color = blue();
    ld.opa = opa;
    ld.text = kDayNums[d];
    lv_area_t la = {x + 1, y + kMono10Shift, x + 30, y + 13 + kMono10Shift};
    lv_draw_label(layer, &ld, &la);
    const int cx = x + 19, cy = y + 18;  // fill centre
    lv_draw_rect_dsc_t rd;
    lv_draw_rect_dsc_init(&rd);
    rd.radius = LV_RADIUS_CIRCLE;
    const int n = g.counts[d];
    if (n == 0) {
      // A day with nothing: a 2 px blue dot where the ring would be.
      rd.bg_color = blue();
      rd.bg_opa = opa;
      lv_area_t da = {cx + 1, cy - 3, cx + 2, cy - 2};
      lv_draw_rect(layer, &rd, &da);
      continue;
    }
    const int level = g.maxCount ? (n * 4 + g.maxCount - 1) / g.maxCount : 1;  // quartile 1..4
    const int dia = 6 + 3 * (level > 4 ? 4 : level);
    rd.bg_color = orange();
    rd.bg_opa = opa;
    lv_area_t fa = {cx - dia / 2, cy - dia / 2, cx - dia / 2 + dia - 1, cy - dia / 2 + dia - 1};
    lv_draw_rect(layer, &rd, &fa);
    lv_draw_rect_dsc_t ring;
    lv_draw_rect_dsc_init(&ring);
    ring.radius = LV_RADIUS_CIRCLE;
    ring.bg_opa = LV_OPA_TRANSP;
    ring.border_width = 1;
    ring.border_color = blue();
    ring.border_opa = opa;
    lv_area_t ra = fa;
    lv_area_move(&ra, 2, -2);  // off-register: 2 px right, up
    lv_draw_rect(layer, &ring, &ra);
  }
}

}  // namespace

void Screens::showWrapup(uint8_t page, const WrapupModel& m) {
  const bool year = page == kPageYear;
  lv_obj_t* s = begin(year ? orange() : paper(), Kind::Wrapup);
  switch (page) {
    case kPageDay: buildDay(s, m); break;
    case kPageWeek: buildWeek(s, m); break;
    case kPageMonth: buildMonth(s, m); break;
    default: buildYear(s, m); break;
  }
  if (page == kPageDay && m.todayPage > 0) return;  // Today's later pages: no dots, no swipe
  pagerDots(s, page, kHistoryPages, year ? overprint() : blue());
  enableSwipe(s);
}

// ---- Today: up to 8 cells, then the counts ----
void Screens::buildDay(lv_obj_t* s, const WrapupModel& m) {
  const Fonts& F = fonts();
  const bool later = m.todayPage > 0;
  if (later) navHeader(s, actions_, m.dayIsToday ? "\xE2\x80\xB9 today" : "\xE2\x80\xB9 back", &Actions::onBackToToday, m.dayTitle, blue(), 0, 0);
  else navHeader(s, actions_, "\xE2\x80\xB9 timer", &Actions::onBackToReady, m.dayTitle, blue(), kPageDay, kHistoryPages);

  // Finished sessions, then empty boxes for those still to go, then unfinished
  // ones (F25). With more than 8, the 8th cell is a "+N" button to the next page.
  const int cells = m.cellCount > 8 ? 8 : m.cellCount;
  for (int i = 0; i < cells; ++i) {
    const int x = 12 + (i % 4) * 50, y = 47 + (i / 4) * 82;
    const WrapupModel::Cell& c = m.cells[i];
    lv_obj_t* g = group(s, x, y, 46, 78);
    if (c.toGo) {
      dashedRect(g, 0, 0, 46, 78, blue());
      lv_obj_t* d = label(g, F.mono10b, blue(), 0, 61, "\xE2\x80\x94");
      lv_obj_align(d, LV_ALIGN_TOP_MID, 0, 61 + kMono10Shift);
    } else {
      if (c.finished) frameBox(g, 0, 0, 46, 78, blue());
      else dashedRect(g, 0, 0, 46, 78, blue(), 1, 2);  // unfinished: dotted
      if (c.finished) {
        // A misprint on paper: orange lines, blue fill.
        plateThumb(g, c.species, ThumbSize::Day, 3, 9, c.misprint ? orange() : blue(), true,
                   c.misprint ? blue() : orange());
      } else {
        partialThumb(g, c.species, c.permille, 3, 9, 40, 52);
      }
      lv_obj_t* t = label(g, F.mono10b, blue(), 0, 61, c.time);
      lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 61 + kMono10Shift);
      bindTapIndex(g, actions_, &Actions::onCell, static_cast<uint8_t>(i));
    }
    if (m.animate) appear(g, static_cast<uint32_t>(i));
  }
  if (m.more) {
    // "+N": outline pill 40 x 36 in the 8th cell, its bottom 3 px above the time line.
    lv_obj_t* g = group(s, 162, 129, 46, 78);
    frameBox(g, 0, 0, 46, 78, blue());
    char more[8];
    snprintf(more, sizeof(more), "+%u", m.more);
    lv_obj_t* b = pill(g, 3, 22, 40, more, blue(), paper(), false);
    lv_obj_remove_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(g, LV_OBJ_FLAG_CLICKABLE);
    bindTap(g, actions_, &Actions::onMoreSessions);  // the whole cell, not only the pill
    if (m.animate) appear(g, 7);
  }

  // The counts.
  char n[8];
  snprintf(n, sizeof(n), "%u", m.dayCount);  // finished sessions only, on every page
  lv_obj_t* big = label(s, &herb_font_fr_sb_52, orange(), 218, frauncesY(&herb_font_fr_sb_52, 52, 47 - 2.6f), n);
  if (!later) {
    lv_obj_update_layout(big);
    char g[8];
    snprintf(g, sizeof(g), "/%u", m.goal);
    label(s, &herb_font_fr_sb_24, blue(), 218 + lv_obj_get_width(big) + 2,
          frauncesY(&herb_font_fr_sb_24, 24, 66 + 2.4f), g);
  }
  label(s, F.mono10, blue(), 218, 99, later && m.dayIsToday ? "SESSIONS TODAY" : "SESSIONS DONE");
  rule(s, 218, 117, 90, blue());
  if (later) {
    char note[64];
    const int over = m.dayCount - m.goal;
    const char* w = numberWord(over);
    if (over > 0 && w) snprintf(note, sizeof(note), "%s past the goal. A very full page.", w);
    else if (over > 0) snprintf(note, sizeof(note), "%d past the goal. A very full page.", over);
    else snprintf(note, sizeof(note), "A very full page.");
    frText(s, F.body13, 13, 1.35f, blue(), 218, 122, 90, note);
  } else if (m.sketches > 0) {
    char un[24];
    snprintf(un, sizeof(un), "+%u UNFINISHED", m.sketches);
    label(s, F.mono10, blue(), 218, 123, un);
    frText(s, F.body13, 13, 1.3f, blue(), 218, 141.8f, 90, "Kept, but it doesn't count.");
  } else {
    char stats[96];
    const unsigned h = m.dayMinutes / 60, mi = m.dayMinutes % 60;
    snprintf(stats, sizeof(stats), "%uH %uM FOCUSED\nSTREAK %u DAY%s\n%u KIND%s OF PLANT", h, mi, m.streak,
             m.streak == 1 ? "" : "S", m.daySpecies, m.daySpecies == 1 ? "" : "S");
    lines(s, F.mono10, blue(), 218, 123, 16, stats, 90);
  }
}

// ---- Week: pressed leaves per day ----
void Screens::buildWeek(lv_obj_t* s, const WrapupModel& m) {
  const Fonts& F = fonts();
  navHeader(s, actions_, "\xE2\x80\xB9 timer", &Actions::onBackToReady, m.weekTitle, blue(), kPageWeek, kHistoryPages);
  rule(s, 12, 179, 296, blue());
  for (int d = 0; d < 7; ++d) {
    const int cx = 18 + d * 43;  // column x (leaf frame 26 wide)
    const int n = m.weekCounts[d];
    const int shown = n > 8 ? 8 : n;
    lv_obj_t* col = group(s, cx - 8, 40, 42, 140);  // from above the count of an 8-leaf day
    for (int i = 0; i < shown; ++i) {
      const int y = 165 - i * 15 - 40;
      {  // one orange leaf per finished session (ui-spec "Week", "Past days")
        lv_obj_t* f = lv_image_create(col);
        lv_image_set_src(f, &herb_img_leaf_fill);
        lv_obj_set_pos(f, 8 + HERB_LEAF_FILL_X, y + HERB_LEAF_FILL_Y);
        lv_obj_set_style_image_recolor(f, orange(), 0);
        lv_obj_set_style_image_recolor_opa(f, LV_OPA_COVER, 0);
      }
      lv_obj_t* l = lv_image_create(col);
      lv_image_set_src(l, &herb_img_leaf_line);
      lv_obj_set_pos(l, 8 + HERB_LEAF_LINE_X, y + HERB_LEAF_LINE_Y);
      lv_obj_set_style_image_recolor(l, blue(), 0);
      lv_obj_set_style_image_recolor_opa(l, LV_OPA_COVER, 0);
    }
    if (n > 0) {
      char c[6];
      snprintf(c, sizeof(c), "%d", n);
      lv_obj_t* cl = label(col, &herb_font_fr_sb_13, blue(), 0, 163 - shown * 15 - 40, c);  // 17 px above the top leaf
      lv_obj_update_layout(cl);
      lv_obj_set_x(cl, 8 + 13 - lv_obj_get_width(cl) / 2);
    }
    if (m.animate) appear(col, static_cast<uint32_t>(d));
    char letter[2] = {m.weekLetters[d], 0};
    lv_obj_t* lt = label(s, F.mono10b, blue(), 0, 183, letter);
    lv_obj_update_layout(lt);
    lv_obj_set_x(lt, cx + 13 - lv_obj_get_width(lt) / 2);
  }
  char tot[40];
  snprintf(tot, sizeof(tot), "%lu %s \xC2\xB7 %luH %luM", static_cast<unsigned long>(m.weekPlates),
           m.weekPlates == 1 ? "SESSION" : "SESSIONS", static_cast<unsigned long>(m.weekMinutes / 60),
           static_cast<unsigned long>(m.weekMinutes % 60));
  label(s, F.mono10b, blue(), 12, 204, tot);
  if (m.weekBest[0]) {
    char best[32];
    snprintf(best, sizeof(best), "BEST: %s", m.weekBest);
    lv_obj_t* b = label(s, F.mono10b, blue(), 0, 204, best);
    lv_obj_update_layout(b);
    lv_obj_set_x(b, kW - kMarginX - lv_obj_get_width(b));
  }
}

// ---- Month: one off-register ink dot per day ----
void Screens::buildMonth(lv_obj_t* s, const WrapupModel& m) {
  const Fonts& F = fonts();
  navHeader(s, actions_, "\xE2\x80\xB9 timer", &Actions::onBackToReady, m.monthTitle, blue(), kPageMonth, kHistoryPages);
  const float colW = 31.43f;
  for (int c = 0; c < 7; ++c) {
    char l[2] = {m.weekdayLetters[c], 0};
    lv_obj_t* hl = label(s, F.mono10b, blue(), 0, 45, l);
    lv_obj_update_layout(hl);
    lv_obj_set_x(hl, 12 + static_cast<int>(c * colW + (colW - lv_obj_get_width(hl)) / 2));
  }
  // The day grid is one object drawn in its draw event: 31 days of labels and
  // circles as objects cost about 30 KB of the LVGL heap (sim, full month).
  MonthGrid& g = gMonth;
  g.firstCol = m.monthFirstCol;
  g.days = m.monthDays > 31 ? 31 : m.monthDays;
  memcpy(g.counts, m.monthCounts, sizeof(g.counts));
  g.maxCount = 0;
  for (int d = 0; d < g.days; ++d)
    if (g.counts[d] > g.maxCount) g.maxCount = g.counts[d];
  const int rows = (g.firstCol + g.days + 6) / 7;
  g.pitch = rows > 5 ? 28 : 30;
  g.reveal = m.animate ? 0 : INT32_MAX;
  lv_obj_t* grid = box(s, 12, 58, 220, rows * g.pitch + 2);
  lv_obj_remove_flag(grid, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(grid, drawMonth, LV_EVENT_DRAW_MAIN, nullptr);
  if (m.animate) {
    lv_anim_t an;
    lv_anim_init(&an);
    lv_anim_set_var(&an, grid);
    lv_anim_set_values(&an, 0, 40 * (g.days - 1) + 150);
    lv_anim_set_duration(&an, 40 * (g.days - 1) + 150);
    lv_anim_set_exec_cb(&an, [](void* o, int32_t v) {
      gMonth.reveal = v;
      lv_obj_invalidate(static_cast<lv_obj_t*>(o));
    });
    lv_anim_start(&an);
  }
  char n[12];
  snprintf(n, sizeof(n), "%lu", static_cast<unsigned long>(m.monthPlates));
  label(s, &herb_font_fr_sb_36, orange(), 242, frauncesY(&herb_font_fr_sb_36, 36, 55 - 1.8f), n);
  char ph[40];
  const unsigned long mh = (m.monthMinutes + 30) / 60;
  snprintf(ph, sizeof(ph), "%s\n%lu %s", m.monthPlates == 1 ? "SESSION" : "SESSIONS", mh, mh == 1 ? "HOUR" : "HOURS");
  lines(s, F.mono10, blue(), 242, 92, 15, ph);
  rule(s, 242, 125, 66, blue());
  char more[64];
  int k = 0;
  if (m.monthPctVsPrev != INT16_MIN) k = snprintf(more, sizeof(more), "%+d%% VS %s\n", m.monthPctVsPrev, m.prevMonthShort);
  if (m.monthNewSpecies)
    snprintf(more + k, sizeof(more) - k, "%u NEW\n%s", m.monthNewSpecies, m.monthNewSpecies == 1 ? "PLANT" : "PLANTS");
  else if (k > 0)
    more[k - 1] = 0;  // drop the trailing newline
  else
    more[0] = 0;
  lines(s, F.mono10, blue(), 242, 131, 15, more, 66);
}

// ---- Year: the index of the flora book ----
void Screens::buildYear(lv_obj_t* s, const WrapupModel& m) {
  const Fonts& F = fonts();
  char title[24];
  snprintf(title, sizeof(title), "YEAR \xC2\xB7 %d", m.year);
  navHeader(s, actions_, "\xE2\x80\xB9 timer", &Actions::onBackToReady, title, overprint(), kPageYear, kHistoryPages);
  char t[32];
  snprintf(t, sizeof(t), "Flora of %d", m.year);
  label(s, F.title22, overprint(), 12, frauncesY(F.title22, 22, 45), t);
  char total[16];
  const unsigned long p = m.yearPlates;
  if (p >= 1000) snprintf(total, sizeof(total), "%lu,%03lu", p / 1000, p % 1000);
  else snprintf(total, sizeof(total), "%lu", p);
  Digits d = digits(s, F.digits60, 60, overprint(), paper(), 12, 75.0f, -2);
  setDigits(d, total);
  char ph[48];
  const unsigned long yh = (m.yearMinutes + 30) / 60;
  snprintf(ph, sizeof(ph), "SESSION%s DONE\n%lu %s", p == 1 ? "" : "S", yh, yh == 1 ? "HOUR" : "HOURS");
  lines(s, F.mono10b, overprint(), 12, 139, 14, ph);
  rule(s, 12, 171, 150, overprint());
  label(s, F.mono10b, overprint(), 12, 177, "MOST FOUND");
  if (m.yearMostDrawn < HERB_SPECIES_COUNT) {
    char name[32];
    plantName(name, sizeof(name), m.yearMostDrawn);
    fitLine(label(s, F.italic18, overprint(), 12, frauncesY(F.italic18, 18, 195), name), 150);
  }
  char ls[40];
  snprintf(ls, sizeof(ls), "LONGEST STREAK %u DAY%s", m.yearLongestStreak, m.yearLongestStreak == 1 ? "" : "S");
  label(s, F.mono10b, overprint(), 12, 213, ls);

  // Months from the first with a session (the index starts where the book does).
  int best = -1;
  for (int i = 0; i < 12; ++i)
    if (m.yearMonths[i] && (best < 0 || m.yearMonths[i] > m.yearMonths[best])) best = i;
  const int first = m.yearFirstMonth < 12 ? m.yearFirstMonth : 0;
  const int last = m.yearLastMonth < 12 && m.yearLastMonth >= first ? m.yearLastMonth : 11;
  for (int i = first; i <= last; ++i) {
    const int y = 58 + (i - first) * 13;
    const lv_font_t* f = i == best ? F.mono10b : F.mono10;
    lv_obj_t* name = label(s, f, overprint(), 174, y, kMonthNames[i]);
    char c[8];
    snprintf(c, sizeof(c), "%u", m.yearMonths[i]);
    lv_obj_t* cnt = label(s, f, overprint(), 0, y, c);
    lv_obj_update_layout(name);
    lv_obj_update_layout(cnt);
    const int cx = kW - kMarginX - lv_obj_get_width(cnt);
    lv_obj_set_x(cnt, cx);
    // Dotted leader between name and number (a dotted bottom border: no points to free).
    const int x0 = 174 + lv_obj_get_width(name) + 4, x1 = cx - 4;
    if (x1 > x0) {
      lv_obj_t* l = lv_line_create(s);
      static lv_point_precise_t pts[2] = {{0, 0}, {200, 0}};
      lv_line_set_points(l, pts, 2);
      lv_obj_set_pos(l, x0, y + 6);
      lv_obj_set_width(l, x1 - x0);  // clips the shared 200 px line to this gap
      lv_obj_set_style_line_color(l, overprint(), 0);
      lv_obj_set_style_line_width(l, 1, 0);
      lv_obj_set_style_line_dash_width(l, 1, 0);
      lv_obj_set_style_line_dash_gap(l, 2, 0);
    }
    if (m.animate) appear(name, static_cast<uint32_t>(i - first));
  }
}

// ---- Session detail: one session full size ----
void Screens::showSession(const SessionModel& m) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::Session);
  char title[32];
  snprintf(title, sizeof(title), "SESSION %u OF %u", m.no, m.of);
  navHeader(s, actions_, m.dayIsToday ? "\xE2\x80\xB9 today" : "\xE2\x80\xB9 back", &Actions::onBackToToday, title, blue(), 0, 0);

  plate_ = new PlateView(s, 16, 52);
  plate_->setSpecies(m.species);
  if (m.finished) {
    plate_->setPressed(m.misprint ? orange() : blue(), m.misprint ? blue() : orange(), false);
    if (m.paw) {
      // Paw print at (stamp right - 24, stamp top - 22): (128, 137).
      lv_obj_t* p = box(s, 128, 137, 20, 20);
      lv_obj_set_style_transform_pivot_x(p, 10, 0);
      lv_obj_set_style_transform_pivot_y(p, 10, 0);
      lv_obj_set_style_transform_rotation(p, 180, 0);
      static const struct {
        float cx, cy, rx, ry;
      } kParts[] = {{10, 14, 5, 4}, {3.5f, 8.5f, 2, 2.6f}, {7.5f, 4.5f, 2, 2.6f}, {12.5f, 4.5f, 2, 2.6f}, {16.5f, 8.5f, 2, 2.6f}};
      for (const auto& o : kParts) {
        lv_obj_t* d = box(p, static_cast<int>(o.cx - o.rx + 0.5f), static_cast<int>(o.cy - o.ry + 0.5f),
                          static_cast<int>(2 * o.rx + 0.5f), static_cast<int>(2 * o.ry + 0.5f));
        lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_color(d, orange(), 0);
        lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
      }
    }
    // Stamp: 58 px, paper inside, rotated -14 degrees.
    lv_obj_t* st = box(s, 94, 159, 58, 58);
    lv_obj_set_style_radius(st, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(st, paper(), 0);
    lv_obj_set_style_bg_opa(st, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(st, 2, 0);
    lv_obj_set_style_border_color(st, orange(), 0);
    lv_obj_set_style_border_opa(st, LV_OPA_COVER, 0);
    lv_obj_set_style_transform_pivot_x(st, 29, 0);
    lv_obj_set_style_transform_pivot_y(st, 29, 0);
    lv_obj_set_style_transform_rotation(st, -140, 0);
    char stamp[40];
    snprintf(stamp, sizeof(stamp), "NO. %u\n%s\n%s", m.no, m.stampTime, m.stampDate);
    lv_obj_t* sl = lv_label_create(st);
    lv_obj_set_style_text_font(sl, F.mono10b, 0);
    lv_obj_set_style_text_color(sl, orange(), 0);
    lv_obj_set_style_text_align(sl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(sl, -1, 0);
    lv_label_set_text(sl, stamp);
    lv_obj_center(sl);
  } else {
    plate_->setProgress(m.permille, false);  // only the strokes it got
    if (m.permille == 0) {
      // Interrupted before a minute was drawn: the seed, as on Ready.
      lv_obj_t* seed = box(s, 16 + 62 - 2, 52 + 154 - 2, 5, 5);
      lv_obj_set_style_radius(seed, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_style_bg_color(seed, blue(), 0);
      lv_obj_set_style_bg_opa(seed, LV_OPA_COVER, 0);
    }
  }

  if (m.finished) {
    char name[32];
    plantName(name, sizeof(name), m.species);
    fitLine(label(s, F.title22, blue(), 154, frauncesY(F.title22, 22, 49 + 0.55f), name), 154);
    lv_obj_t* latin = label(s, F.italic18, blue(), 154, frauncesY(F.italic18, 18, 76.1f + 0.9f),
                            herb_species[m.species < HERB_SPECIES_COUNT ? m.species : 0].latin);
    fitLine(latin, 154);
  } else {
    // An unfinished session never got its name.
    label(s, F.title22, blue(), 154, frauncesY(F.title22, 22, 49 + 0.55f), "Unfinished");
  }
  rule(s, 154, 102, 154, blue());
  char facts[4 * 40];
  int k = 0;
  for (uint8_t i = 0; i < m.factCount && i < 4; ++i)
    k += snprintf(facts + k, sizeof(facts) - k, "%s%s", i ? "\n" : "", m.facts[i]);
  lines(s, F.mono10, blue(), 154, 108, 16, facts, 154);

  lv_obj_t* prev = pill(s, 154, 185, 73, "\xE2\x80\xB9 prev", blue(), paper(), false);
  lv_obj_t* next = pill(s, 233, 185, 73, "next \xE2\x80\xBA", blue(), paper(), false);
  if (m.no <= 1) {
    lv_obj_set_style_opa(prev, LV_OPA_40, 0);
    lv_obj_remove_flag(prev, LV_OBJ_FLAG_CLICKABLE);
  } else {
    bindTap(prev, actions_, &Actions::onPrevSession);
  }
  if (m.no >= m.of) {
    lv_obj_set_style_opa(next, LV_OPA_40, 0);
    lv_obj_remove_flag(next, LV_OBJ_FLAG_CLICKABLE);
  } else {
    bindTap(next, actions_, &Actions::onNextSession);
  }
}

}  // namespace ui

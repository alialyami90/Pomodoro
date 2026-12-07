#include "screens.h"

#include <stdio.h>
#include <string.h>

#include "assets/herb_images.h"
#include "assets/herb_species.h"
#include "plate_view.h"
#include "theme.h"

namespace ui {

namespace {

struct CbCtx {
  Actions* a;
  void (Actions::*fn)();
};

// Tap handler that calls an Actions member. The context lives as long as the screen.
void onClicked(lv_event_t* e) {
  CbCtx* c = static_cast<CbCtx*>(lv_event_get_user_data(e));
  (c->a->*(c->fn))();
}
void freeCtx(lv_event_t* e) { lv_free(lv_event_get_user_data(e)); }

void bindTap(lv_obj_t* obj, Actions& a, void (Actions::*fn)()) {
  CbCtx* c = static_cast<CbCtx*>(lv_malloc(sizeof(CbCtx)));
  c->a = &a;
  c->fn = fn;
  lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(obj, onClicked, LV_EVENT_CLICKED, c);
  lv_obj_add_event_cb(obj, freeCtx, LV_EVENT_DELETE, c);
}

// "end" must be held for 1 s (spec: nothing destructive on a single tap).
struct HoldCtx {
  Actions* a;
  uint32_t pressedAt;
  bool fired;
};
void onHoldEvent(lv_event_t* e) {
  HoldCtx* c = static_cast<HoldCtx*>(lv_event_get_user_data(e));
  switch (lv_event_get_code(e)) {
    case LV_EVENT_PRESSED:
      c->pressedAt = lv_tick_get();
      c->fired = false;
      break;
    case LV_EVENT_PRESSING:
      if (!c->fired && lv_tick_elaps(c->pressedAt) >= 1000) {
        c->fired = true;
        c->a->onEndHeld();
      }
      break;
    case LV_EVENT_DELETE: lv_free(c); break;
    default: break;
  }
}
void bindHold(lv_obj_t* obj, Actions& a) {
  HoldCtx* c = static_cast<HoldCtx*>(lv_malloc(sizeof(HoldCtx)));
  c->a = &a;
  c->pressedAt = 0;
  c->fired = false;
  lv_obj_add_event_cb(obj, onHoldEvent, LV_EVENT_ALL, c);
}

// An invisible hit area at least 44x36 around a small header label.
lv_obj_t* hitArea(lv_obj_t* parent, lv_obj_t* around) {
  lv_obj_update_layout(around);
  const int w = lv_obj_get_width(around) < 44 ? 44 : lv_obj_get_width(around) + 8;
  lv_obj_t* h = lv_obj_create(parent);
  lv_obj_remove_style_all(h);
  lv_obj_set_size(h, w, 36);
  lv_obj_set_pos(h, lv_obj_get_x(around) - 4, 0);
  return h;
}

// Dashed rectangle from four lines (LVGL dashes only work straight across/down).
void dashedRect(lv_obj_t* parent, int x, int y, int w, int h, lv_color_t c) {
  static lv_point_precise_t pts[4][2];
  static bool init = false;
  (void)init;
  for (int i = 0; i < 4; ++i) {
    lv_obj_t* l = lv_line_create(parent);
    lv_point_precise_t* p = static_cast<lv_point_precise_t*>(lv_malloc(sizeof(lv_point_precise_t) * 2));
    switch (i) {
      case 0: p[0] = {0, 0}, p[1] = {static_cast<lv_value_precise_t>(w - 1), 0}; lv_obj_set_pos(l, x, y); break;
      case 1: p[0] = {0, 0}, p[1] = {static_cast<lv_value_precise_t>(w - 1), 0}; lv_obj_set_pos(l, x, y + h - 1); break;
      case 2: p[0] = {0, 0}, p[1] = {0, static_cast<lv_value_precise_t>(h - 1)}; lv_obj_set_pos(l, x, y); break;
      default: p[0] = {0, 0}, p[1] = {0, static_cast<lv_value_precise_t>(h - 1)}; lv_obj_set_pos(l, x + w - 1, y); break;
    }
    lv_line_set_points(l, p, 2);
    lv_obj_set_style_line_color(l, c, 0);
    lv_obj_set_style_line_width(l, 1, 0);
    lv_obj_set_style_line_dash_width(l, 4, 0);
    lv_obj_set_style_line_dash_gap(l, 3, 0);
    lv_obj_add_event_cb(l, [](lv_event_t* e) { lv_free(lv_event_get_user_data(e)); }, LV_EVENT_DELETE, p);
  }
  (void)pts;
}

lv_obj_t* box(lv_obj_t* parent, int x, int y, int w, int h) {
  lv_obj_t* b = lv_obj_create(parent);
  lv_obj_remove_style_all(b);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, w, h);
  lv_obj_remove_flag(b, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(b, LV_OBJ_FLAG_CLICKABLE);
  return b;
}

const char* numberWord(int n) {
  static const char* w[] = {"Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten",
                            "Eleven", "Twelve", "Thirteen", "Fourteen", "Fifteen", "Sixteen", "Seventeen",
                            "Eighteen", "Nineteen", "Twenty"};
  return (n >= 0 && n <= 20) ? w[n] : nullptr;
}

// A stepper-free text block with wrapping.
lv_obj_t* para(lv_obj_t* parent, const lv_font_t* f, lv_color_t c, int x, int y, int w, const char* text) {
  lv_obj_t* l = label(parent, f, c, x, y, text);
  lv_obj_set_width(l, w);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  return l;
}

}  // namespace

Screens::Screens(Actions& a) : actions_(a) {}

Screens::~Screens() {
  delete plate_;
}

lv_obj_t* Screens::begin(lv_color_t ground, Kind k) {
  delete plate_;
  plate_ = nullptr;
  skip_ = nullptr;
  digits_ = {};
  tickCount_ = 0;
  ticksDone_ = 0xFF;
  lv_obj_t* old = screen_;
  screen_ = makeScreen(ground);
  lv_screen_load(screen_);
  if (old) lv_obj_delete(old);
  kind_ = k;
  return screen_;
}

// ---------------------------------------------------------------- Ready ----

void Screens::showReady(const ReadyModel& m) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::Ready);

  char left[28];
  snprintf(left, sizeof(left), "%s \xE2\x80\xBA", m.date);  // "TUE 8 DEC ›"
  Header h = header(s, left, "SETTINGS \xE2\x80\xBA", blue());
  bindTap(hitArea(s, h.left), actions_, &Actions::onOpenWrapups);
  bindTap(hitArea(s, h.right), actions_, &Actions::onOpenSettings);
  if (m.newWrapup) {
    lv_obj_update_layout(h.left);
    lv_obj_t* dot = box(s, lv_obj_get_x(h.left) + lv_obj_get_width(h.left) + 4, 14, 5, 5);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, orange(), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
  }

  // Next plate: dashed frame, dotted placeholder (species stays a surprise).
  dashedRect(s, 12, 36, 118, 170, blue());
  lv_obj_t* outline = lv_image_create(s);
  lv_image_set_src(outline, &herb_img_ready_outline);
  lv_obj_set_pos(outline, 26 + HERB_READY_OUTLINE_X, 54 + HERB_READY_OUTLINE_Y);
  lv_obj_set_style_image_recolor(outline, blue(), 0);
  lv_obj_set_style_image_recolor_opa(outline, LV_OPA_COVER, 0);
  lv_obj_set_style_image_opa(outline, 140, 0);
  char plate[16];
  snprintf(plate, sizeof(plate), "PLATE %02u", m.plateNo);
  lv_obj_t* pl = label(s, F.mono10b, blue(), 0, 175, plate);
  lv_obj_update_layout(pl);
  lv_obj_set_x(pl, 12 + (118 - lv_obj_get_width(pl)) / 2);

  para(s, F.italic24, blue(), 142, 42, 166, "What will grow next?");
  char sub[40];
  snprintf(sub, sizeof(sub), "%u min focus, then %u off.", m.focusMin, m.shortMin);
  label(s, F.mono10, blue(), 142, 100, sub);

  lv_obj_t* start = lv_button_create(s);
  lv_obj_remove_style_all(start);
  lv_obj_set_pos(start, 142, 122);
  lv_obj_set_size(start, 166, 48);
  lv_obj_set_style_radius(start, 24, 0);
  lv_obj_set_style_bg_color(start, orange(), 0);
  lv_obj_set_style_bg_opa(start, LV_OPA_COVER, 0);
  addPressFeedback(start);
  lv_obj_t* sl = lv_label_create(start);
  lv_obj_set_style_text_font(sl, F.button20, 0);
  lv_obj_set_style_text_color(sl, overprint(), 0);
  lv_obj_set_style_text_color(sl, paper(), LV_STATE_PRESSED);
  lv_label_set_text(sl, "Start drawing");
  lv_obj_center(sl);
  bindTap(start, actions_, &Actions::onStart);

  // Goal boxes: one per plate of the daily goal, orange when done.
  const int goal = m.goal ? m.goal : 8;
  const int step = goal <= 9 ? 18 : 166 / goal;
  const int bw = step - 4;
  for (int i = 0; i < goal; ++i) {
    lv_obj_t* b = box(s, 142 + i * step, 180, bw, 18);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_set_style_border_color(b, blue(), 0);
    lv_obj_set_style_border_opa(b, LV_OPA_COVER, 0);
    if (i < m.done) {
      lv_obj_set_style_bg_color(b, orange(), 0);
      lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    }
  }
}

// ------------------------------------------------------- Focus / Paused ----

void Screens::buildFocusBody(lv_obj_t* s, const FocusModel& m, bool paused, bool confirm, uint8_t minutesLeft) {
  const Fonts& F = fonts();
  focus_ = m;
  char left[32];
  snprintf(left, sizeof(left), "PLATE %02u \xC2\xB7 %s", m.plateNo, paused ? "PAUSED" : "DRAWING");
  header(s, left, m.date, blue());

  plate_ = new PlateView(s, 13, 43);
  plate_->setSpecies(m.species);
  plate_->setProgress(lastProgress_, false);
  if (paused) plate_->setFaded(true);
  if (confirm) lv_obj_set_style_opa(plate_->frame(), LV_OPA_50, 0);

  if (confirm) {
    label(s, F.title22, blue(), 148, 40, "Press it early?");
    char msg[48];
    snprintf(msg, sizeof(msg), "%u minute%s left. It still counts.", minutesLeft, minutesLeft == 1 ? "" : "s");
    para(s, F.body14, blue(), 148, 69, 160, msg);
    lv_obj_t* keep = pill(s, 148, 136, 160, "keep drawing", blue(), paper(), true);
    bindTap(keep, actions_, &Actions::onKeepDrawing);
    lv_obj_t* now = pill(s, 148, 178, 160, "press it now", blue(), paper(), false);
    bindTap(now, actions_, &Actions::onPressNow);
    return;
  }

  const herb_species_t& sp = herb_species[m.species < HERB_SPECIES_COUNT ? m.species : 0];
  if (paused) {
    label(s, F.italic18, blue(), 148, 38, "Ink drying\xE2\x80\xA6");
  } else {
    label(s, F.italic18, blue(), 148, 38, sp.latin);
    char line[48];
    char common[32];
    snprintf(common, sizeof(common), "%s", sp.common);
    for (char* p = common; *p; ++p)
      if (*p >= 'a' && *p <= 'z') *p = static_cast<char>(*p - 32);
    snprintf(line, sizeof(line), "%s \xC2\xB7 NO. %u", common, m.plateNo);
    label(s, F.mono10, blue(), 148, 60, line);
  }

  Digits d = digits(s, F.digits60, blue(), orange(), 148, 73, -2);
  digits_.under = d.under;
  digits_.top = d.top;
  if (paused) {
    lv_obj_set_style_opa(d.under, 115, 0);
    lv_obj_set_style_opa(d.top, 115, 0);
  }

  // Scale bar: one tick per focus minute, a taller one every 5.
  tickCount_ = m.focusMin > 90 ? 90 : m.focusMin;
  const int pitch = tickCount_ <= 40 ? 4 : 160 / tickCount_;
  for (uint8_t i = 0; i < tickCount_; ++i) {
    const bool tall = (i % 5) == 4;
    lv_obj_t* t = box(s, 148 + i * pitch, tall ? 143 : 147, pitch >= 3 ? 2 : 1, tall ? 10 : 6);
    lv_obj_set_style_bg_color(t, faint(), 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    ticks_[i] = t;
  }
  ticksDone_ = 0xFF;

  if (paused) {
    lv_obj_t* res = pill(s, 148, 178, 78, "resume", blue(), paper(), true);
    bindTap(res, actions_, &Actions::onResume);
    lv_obj_t* end = pill(s, 232, 178, 56, "end", blue(), paper(), false);
    bindHold(end, actions_);
  } else {
    lv_obj_t* pause = pill(s, 148, 178, 70, "pause", blue(), paper(), true);
    bindTap(pause, actions_, &Actions::onPause);
    skip_ = pill(s, 224, 178, 60, "skip", blue(), paper(), false);
    bindTap(skip_, actions_, &Actions::onSkipAsked);
    if (!lastCanSkip_) lv_obj_add_flag(skip_, LV_OBJ_FLAG_HIDDEN);
  }
}

void Screens::setTicks(uint8_t done) {
  if (done == ticksDone_) return;
  for (uint8_t i = 0; i < tickCount_; ++i)
    lv_obj_set_style_bg_color(ticks_[i], i < done ? blue() : faint(), 0);
  ticksDone_ = done;
}

void Screens::showFocus(const FocusModel& m) {
  lv_obj_t* s = begin(paper(), Kind::Focus);
  if (m.species != focus_.species || m.plateNo != focus_.plateNo) {
    lastProgress_ = 0;
    lastMinutesDone_ = 0;
    lastCanSkip_ = false;
    lastRemaining_ = static_cast<uint32_t>(m.focusMin) * 60u;
  }
  buildFocusBody(s, m, false, false, 0);
  focusTick(lastRemaining_, lastProgress_, lastMinutesDone_, lastCanSkip_);
}

void Screens::focusTick(uint32_t remainingSec, uint16_t progressPermille, uint8_t minutesDone, bool canSkip) {
  lastRemaining_ = remainingSec;
  lastMinutesDone_ = minutesDone;
  lastCanSkip_ = canSkip;
  if (kind_ != Kind::Focus && kind_ != Kind::Paused) {
    lastProgress_ = progressPermille;
    return;
  }
  if (digits_.top) {
    char t[8];
    formatMinSec(t, sizeof(t), remainingSec);
    setDigits(Digits{digits_.under, digits_.top}, t);
  }
  setTicks(minutesDone);
  if (plate_ && progressPermille != lastProgress_) plate_->setProgress(progressPermille, kind_ == Kind::Focus);
  lastProgress_ = progressPermille;
  if (skip_) {
    if (canSkip) lv_obj_remove_flag(skip_, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(skip_, LV_OBJ_FLAG_HIDDEN);
  }
}

void Screens::showPaused(uint8_t minutesAgo) {
  (void)minutesAgo;
  lv_obj_t* s = begin(paper(), Kind::Paused);
  buildFocusBody(s, focus_, true, false, 0);
  char t[8];
  formatMinSec(t, sizeof(t), lastRemaining_);
  setDigits(Digits{digits_.under, digits_.top}, t);
  setTicks(lastMinutesDone_);
  // Paused minutes are shown under the title.
  char ago[32];
  if (minutesAgo == 0) snprintf(ago, sizeof(ago), "PAUSED JUST NOW");
  else snprintf(ago, sizeof(ago), "PAUSED %u MIN AGO", minutesAgo);
  label(s, fonts().mono10, blue(), 148, 60, ago);
}

void Screens::showPressEarly(uint8_t minutesLeft) {
  lv_obj_t* s = begin(paper(), Kind::PressEarly);
  buildFocusBody(s, focus_, false, true, minutesLeft);
}

// --------------------------------------------------------------- Breaks ----

void Screens::showBreak(const BreakModel& m) {
  const Fonts& F = fonts();
  char t[8];
  formatMinSec(t, sizeof(t), static_cast<uint32_t>(m.minutes) * 60u);
  if (!m.isLong) {
    lv_obj_t* s = begin(blue(), Kind::Break);
    plate_ = new PlateView(s, 16, 39);
    plate_->setSpecies(m.species);
    plate_->setPressed(paper(), m.animatePress);

    // Stamp: 64 px orange ring, rotated -14 degrees, with number, time and date.
    lv_obj_t* stamp = box(s, 86, 156, 64, 64);
    lv_obj_set_style_radius(stamp, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(stamp, 2, 0);
    lv_obj_set_style_border_color(stamp, orange(), 0);
    lv_obj_set_style_border_opa(stamp, LV_OPA_COVER, 0);
    lv_obj_set_style_transform_pivot_x(stamp, 32, 0);
    lv_obj_set_style_transform_pivot_y(stamp, 32, 0);
    lv_obj_set_style_transform_rotation(stamp, -140, 0);
    char st[40];
    snprintf(st, sizeof(st), "NO. %u\n%s\n%s", m.plateNo, m.stampTime, m.stampDate);
    lv_obj_t* sl = lv_label_create(stamp);
    lv_obj_set_style_text_font(sl, F.mono10b, 0);
    lv_obj_set_style_text_color(sl, orange(), 0);
    lv_obj_set_style_text_align(sl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(sl, 0, 0);
    lv_label_set_text(sl, st);
    lv_obj_center(sl);
    if (m.animatePress) {
      // Drop in with a small bounce after the fill (about 600 ms in all).
      lv_anim_t a;
      lv_anim_init(&a);
      lv_anim_set_var(&a, stamp);
      lv_anim_set_values(&a, 120, 156);
      lv_anim_set_delay(&a, 250);
      lv_anim_set_duration(&a, 350);
      lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
      lv_anim_set_exec_cb(&a, [](void* o, int32_t v) { lv_obj_set_y(static_cast<lv_obj_t*>(o), v); });
      lv_obj_set_y(stamp, 120);
      lv_anim_start(&a);
    }

    label(s, F.title34, paper(), 154, 18, "Pressed.");
    char msg[64];
    const char* w = numberWord(m.minutes);
    if (w) snprintf(msg, sizeof(msg), "%s minute%s off the page. Look out a window.", w, m.minutes == 1 ? "" : "s");
    else snprintf(msg, sizeof(msg), "%u minutes off the page. Look out a window.", m.minutes);
    para(s, F.body14, paper(), 154, 58, 154, msg);
    Digits d = digits(s, F.digits40, paper(), orange(), 154, 118, -1);
    digits_.under = d.under;
    digits_.top = d.top;
    setDigits(d, t);
    lv_obj_t* skip = pill(s, 154, 194, 121, "skip break \xE2\x86\x92", paper(), blue(), false);
    bindTap(skip, actions_, &Actions::onSkipBreak);
    return;
  }

  lv_obj_t* s = begin(orange(), Kind::Break);
  label(s, F.title34, overprint(), 12, 10, "Long break.");
  Digits d = digits(s, F.digits34, overprint(), paper(), 0, 6, -1);
  digits_.under = d.under;
  digits_.top = d.top;
  setDigits(d, t);
  lv_obj_update_layout(d.top);
  const int dx = kW - kMarginX - lv_obj_get_width(d.top) - 3;
  lv_obj_set_x(d.top, dx);
  lv_obj_set_x(d.under, dx + 3);
  const char* w = numberWord(m.folioCount);
  char msg[64];
  snprintf(msg, sizeof(msg), "%s plate%s bound into a folio. Go for a walk.", w ? w : "Your",
           m.folioCount == 1 ? "" : "s");
  label(s, F.body14, overprint(), 12, 52, msg);
  for (uint8_t i = 0; i < m.folioCount && i < 4; ++i) {
    const int x = 12 + i * 74;
    lv_obj_t* card = box(s, x, 82, 66, 96);
    lv_obj_set_style_bg_color(card, paper(), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    plateThumb(card, m.folio[i], ThumbSize::Folio, 7, 11, blue(), true);
    char no[12];
    snprintf(no, sizeof(no), "NO. %u", m.folioNo[i]);
    lv_obj_t* nl = label(card, F.mono10b, blue(), 0, 79, no);
    lv_obj_update_layout(nl);
    lv_obj_set_x(nl, (66 - lv_obj_get_width(nl)) / 2);
    if (m.animatePress) {
      lv_obj_set_style_opa(card, LV_OPA_TRANSP, 0);
      lv_obj_fade_in(card, 300, 150 * i);
    }
  }
  lv_obj_t* skip = pill(s, 12, 194, 121, "skip break \xE2\x86\x92", overprint(), orange(), false);
  bindTap(skip, actions_, &Actions::onSkipBreak);
}

void Screens::breakTick(uint32_t remainingSec) {
  if (kind_ != Kind::Break || !digits_.top) return;
  char t[8];
  formatMinSec(t, sizeof(t), remainingSec);
  setDigits(Digits{digits_.under, digits_.top}, t);
  // Last 10 seconds: digits pulse once a second.
  if (remainingSec > 0 && remainingSec <= 10) {
    lv_obj_set_style_opa(digits_.top, LV_OPA_60, 0);
    lv_obj_fade_in(digits_.top, 400, 0);
  }
}

// ---------------------------------------------------------- New species ----

void Screens::showNewSpecies(const NewSpeciesModel& m) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::NewSpecies);
  char right[32];
  snprintf(right, sizeof(right), "COLLECTION %u / %u", m.found, static_cast<unsigned>(HERB_SPECIES_COUNT));
  header(s, "NEW SPECIMEN", right, blue());
  // Flat orange ring behind the plate, slightly off-register (no glow).
  lv_obj_t* disc = box(s, 27, 54, 104, 104);
  lv_obj_set_style_radius(disc, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(disc, 2, 0);
  lv_obj_set_style_border_color(disc, orange(), 0);
  lv_obj_set_style_border_opa(disc, LV_OPA_COVER, 0);
  plate_ = new PlateView(s, 13, 43);
  plate_->setSpecies(m.species);
  plate_->setPressed(blue(), false);
  // Scale up gently.
  lv_obj_t* fr = plate_->frame();
  lv_obj_set_style_transform_pivot_x(fr, 62, 0);
  lv_obj_set_style_transform_pivot_y(fr, 80, 0);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, fr);
  lv_anim_set_values(&a, 220, 256);
  lv_anim_set_duration(&a, 500);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_set_exec_cb(&a, [](void* o, int32_t v) { lv_obj_set_style_transform_scale(static_cast<lv_obj_t*>(o), v, 0); });
  lv_anim_start(&a);

  const herb_species_t& sp = herb_species[m.species < HERB_SPECIES_COUNT ? m.species : 0];
  label(s, F.title22, blue(), 148, 38, sp.latin);
  char common[48];
  snprintf(common, sizeof(common), "%s", sp.common);
  for (char* p = common; *p; ++p)
    if (*p >= 'a' && *p <= 'z') *p = static_cast<char>(*p - 32);
  if (m.species == HERB_NEPETA) snprintf(common, sizeof(common), "CATNIP \xC2\xB7 THE RARE ONE");
  label(s, F.mono10, blue(), 148, 65, common);
  static const char* kWhere[HERB_SPECIES_COUNT] = {
      "The first flower of focus. It grows wherever you sit still.",
      "Unrolls one leaflet at a time, like a long afternoon.",
      "Split leaves let the light through. So do short breaks.",
      "It closes at night and opens again for the next session.",
      "Found before eleven, while the day is still fresh.",
      "Found after six, when the light goes soft.",
      "Found after 30 plates. It remembers every one.",
      "Found after 100 plates. Soft as a cat's tail.",
      "Found on a 7-day streak. Every cat you know will approve.",
  };
  para(s, F.body13, blue(), 148, 86, 160, kWhere[m.species < HERB_SPECIES_COUNT ? m.species : 0]);
  lv_obj_t* add = pill(s, 148, 174, 160, "add to herbarium", blue(), paper(), true);
  lv_obj_set_height(add, 40);
  lv_obj_set_style_radius(add, 20, 0);
  bindTap(add, actions_, &Actions::onAddToHerbarium);
}

}  // namespace ui

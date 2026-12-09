// The old Species page (until the Plants section), Settings and Welcome.
// History is in history_screens.cpp.
// Layout: docs/ui/screens.md; recipes: docs/ui/build-notes.md.
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "assets/herb_fonts.h"
#include "assets/herb_images.h"
#include "assets/herb_species.h"
#include "plate_view.h"
#include "screens.h"
#include "theme.h"
#include "widgets.h"

namespace ui {

namespace {

struct SwipeCtx {
  Actions* a;
};

void onGesture(lv_event_t* e) {
  SwipeCtx* c = static_cast<SwipeCtx*>(lv_event_get_user_data(e));
  const lv_dir_t d = lv_indev_get_gesture_dir(lv_indev_active());
  if (d == LV_DIR_LEFT) c->a->onSwipe(+1);
  else if (d == LV_DIR_RIGHT) c->a->onSwipe(-1);
}

void backLink(lv_obj_t* s, Actions& a, const char* text, lv_color_t ink, const char* right) {
  Header h = header(s, text, right, ink);
  bindTap(hitArea(s, h.left), a, &Actions::onBackToReady);
}

lv_obj_t* frameBox(lv_obj_t* p, int x, int y, int w, int h, lv_color_t c) {
  lv_obj_t* b = box(p, x, y, w, h);
  lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_border_color(b, c, 0);
  lv_obj_set_style_border_opa(b, LV_OPA_COVER, 0);
  return b;
}

}  // namespace

void Screens::pagerDots(lv_obj_t* s, uint8_t page, uint8_t count, lv_color_t ink) {
  const int x0 = 160 - (count * 10 - 5) / 2;
  for (uint8_t i = 0; i < count; ++i) {
    lv_obj_t* d = box(s, x0 + i * 10, 230, 5, 5);
    lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(d, 1, 0);
    lv_obj_set_style_border_color(d, ink, 0);
    lv_obj_set_style_border_opa(d, LV_OPA_COVER, 0);
    if (i == page) {
      lv_obj_set_style_bg_color(d, ink, 0);
      lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
    }
  }
}

void Screens::enableSwipe(lv_obj_t* s) {
  SwipeCtx* c = static_cast<SwipeCtx*>(lv_malloc(sizeof(SwipeCtx)));
  c->a = &actions_;
  lv_obj_add_flag(s, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(s, onGesture, LV_EVENT_GESTURE, c);
  lv_obj_add_event_cb(s, [](lv_event_t* e) { lv_free(lv_event_get_user_data(e)); }, LV_EVENT_DELETE, c);
}

// ---- Species collection ----
void Screens::buildSpecies(lv_obj_t* s, const WrapupModel& m) {
  int found = 0;
  for (int i = 0; i < HERB_SPECIES_COUNT; ++i) found += (m.foundMask >> i) & 1;
  char right[32];
  snprintf(right, sizeof(right), "SPECIES \xC2\xB7 %d OF %d FOUND", found, static_cast<int>(HERB_SPECIES_COUNT));
  navHeader(s, actions_, "\xE2\x80\xB9 timer", &Actions::onBackToReady, right, blue(), 0, 0);
  // Collection order follows the mockup: commons, then time-gated, then rare.
  static const uint8_t order[HERB_SPECIES_COUNT] = {HERB_FOCALIS, HERB_FERN,   HERB_TULIP,
                                                    HERB_MONSTERA, HERB_DAISY, HERB_LAVENDER,
                                                    HERB_GINKGO,   HERB_TYPHA, HERB_NEPETA};
  for (int i = 0; i < HERB_SPECIES_COUNT; ++i) {
    const uint8_t sp = order[i];
    const int x = 12 + (i % 5) * 60, y = 44 + (i / 5) * 97;
    const bool has = (m.foundMask >> sp) & 1;
    if (has) frameBox(s, x, y, 56, 93, blue());
    else dashedRect(s, x, y, 56, 93, blue());
    char name[40];
    if (has) {
      plateThumb(s, sp, ThumbSize::Species, x + 10, y + 20, blue(), true);
      snprintf(name, sizeof(name), "%s", herb_species[sp].latin);
      char* sp1 = strchr(name, ' ');
      if (sp1) *sp1 = '\n';
    } else {
      lv_obj_t* q = label(s, &herb_font_fr_r_30, blue(), 0, y + 26, "?");
      lv_obj_update_layout(q);
      lv_obj_set_x(q, x + (56 - lv_obj_get_width(q)) / 2);
      snprintf(name, sizeof(name), "%s", herb_species[sp].rule_text);
      // "7-DAY STREAK" -> "7-day\nstreak" to match the mockup's italic caption.
      for (char* p = name; *p; ++p) {
        if (*p >= 'A' && *p <= 'Z') *p = static_cast<char>(*p + 32);
        if (*p == ' ') *p = '\n';
      }
    }
    lv_obj_t* l = label(s, &herb_font_fr_i_10, blue(), x, y + 67, name);
    lv_obj_set_width(l, 56);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(l, -1, 0);
  }
}

// ---- Settings ----

namespace {

struct StepCtx {
  Actions* a;
  uint8_t field;
  int8_t dir;
  uint32_t holdStart;  // lv_tick at press
  uint32_t lastStep;   // lv_tick of the last step in this hold
};

void onStepEvent(lv_event_t* e) {
  StepCtx* c = static_cast<StepCtx*>(lv_event_get_user_data(e));
  const lv_event_code_t code = lv_event_get_code(e);
  const uint32_t now = lv_tick_get();
  if (code == LV_EVENT_PRESSED) {
    c->holdStart = now;
  } else if (code == LV_EVENT_SHORT_CLICKED || code == LV_EVENT_LONG_PRESSED) {
    c->a->onStep(c->field, c->dir);
    c->lastStep = now;
  } else if (code == LV_EVENT_LONG_PRESSED_REPEAT) {
    // LVGL repeats every 100 ms: step 4 per second, then every repeat
    // (10 per second) after 2 s of holding, so 0..59 minutes is quick.
    const bool fast = (now - c->holdStart) > 2000;
    if (fast || (now - c->lastStep) >= 250) {
      c->a->onStep(c->field, c->dir);
      c->lastStep = now;
    }
  } else if (code == LV_EVENT_DELETE) {
    lv_free(c);
  }
}

lv_obj_t* roundButton(lv_obj_t* s, int x, int y, bool plus, Actions& a, uint8_t field) {
  lv_obj_t* b = lv_button_create(s);
  lv_obj_remove_style_all(b);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, 38, 38);
  lv_obj_set_style_radius(b, 19, 0);
  lv_obj_set_style_border_width(b, plus ? 0 : 1, 0);
  lv_obj_set_style_border_color(b, blue(), 0);
  lv_obj_set_style_border_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(b, blue(), 0);
  lv_obj_set_style_bg_opa(b, plus ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_STATE_PRESSED);
  addPressFeedback(b);
  lv_obj_t* l = lv_label_create(b);
  lv_obj_set_style_text_font(l, &herb_font_fr_r_22, 0);
  lv_obj_set_style_text_color(l, plus ? paper() : blue(), 0);
  lv_obj_set_style_text_color(l, paper(), LV_STATE_PRESSED);
  lv_label_set_text(l, plus ? "+" : "\xE2\x88\x92");
  lv_obj_center(l);
  StepCtx* c = static_cast<StepCtx*>(lv_malloc(sizeof(StepCtx)));
  c->a = &a;
  c->field = field;
  c->dir = plus ? 1 : -1;
  c->holdStart = c->lastStep = 0;
  lv_obj_add_event_cb(b, onStepEvent, LV_EVENT_ALL, c);
  return b;
}

void placeValue(const ValueRef& r) {
  lv_obj_update_layout(r.value);
  int w = lv_obj_get_width(r.value);
  const bool hasUnit = r.unit && lv_label_get_text(r.unit)[0];
  if (hasUnit) {
    lv_obj_update_layout(r.unit);
    w += 3 + lv_obj_get_width(r.unit);
  }
  const int x = r.cx - w / 2;
  lv_obj_set_x(r.value, x);
  if (hasUnit) lv_obj_set_x(r.unit, x + lv_obj_get_width(r.value) + 3);
}

void stepperCell(lv_obj_t* s, Actions& a, int x, int y, const char* title, uint8_t field, ValueRef& r) {
  const Fonts& F = fonts();
  lv_obj_t* rule = box(s, x, y + 59, 142, 1);
  lv_obj_set_style_bg_color(rule, faint(), 0);
  lv_obj_set_style_bg_opa(rule, LV_OPA_COVER, 0);
  label(s, F.mono10b, blue(), x, y, title);
  roundButton(s, x, y + 16, false, a, field);
  roundButton(s, x + 104, y + 16, true, a, field);
  r.value = label(s, F.value22, overprint(), 0, y + 21, "");
  r.unit = label(s, F.mono10, overprint(), 0, y + 31, "");
  r.cx = static_cast<int16_t>(x + 71);
}

const char* ordinal(int n) {
  static char b[8];
  const char* suf = (n == 1) ? "st" : (n == 2) ? "nd" : (n == 3) ? "rd" : "th";
  snprintf(b, sizeof(b), "%d%s", n, suf);
  return b;
}

}  // namespace

void Screens::showSettings(uint8_t page, const SettingsModel& m) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::Settings);
  enableSwipe(s);
  if (page == 0) {
    backLink(s, actions_, "\xE2\x80\xB9 READY", blue(), "TIMINGS \xC2\xB7 1 OF 2");
    stepperCell(s, actions_, 12, 36, "FOCUS", kFieldFocus, values_[kFieldFocus]);
    stepperCell(s, actions_, 166, 36, "SHORT BREAK", kFieldShort, values_[kFieldShort]);
    stepperCell(s, actions_, 12, 102, "LONG BREAK", kFieldLong, values_[kFieldLong]);
    stepperCell(s, actions_, 166, 102, "LONG BREAK EVERY", kFieldLongEvery, values_[kFieldLongEvery]);
    stepperCell(s, actions_, 12, 168, "DAILY GOAL", kFieldGoal, values_[kFieldGoal]);
    refreshSettings(m);
    // Chime: value + "change ›"
    lv_obj_t* rule = box(s, 166, 227, 142, 1);
    lv_obj_set_style_bg_color(rule, faint(), 0);
    lv_obj_set_style_bg_opa(rule, LV_OPA_COVER, 0);
    label(s, F.mono10b, blue(), 166, 168, "CHIME");
    static const char* kChime[] = {"soft", "off", "full"};
    label(s, F.value22, overprint(), 166, 189, kChime[m.chime < 3 ? m.chime : 0]);
    lv_obj_t* ch = pill(s, 220, 185, 88, "change \xE2\x80\xBA", blue(), paper(), false);
    bindTap(ch, actions_, &Actions::onChimeChange);
    return;
  }
  backLink(s, actions_, "\xE2\x80\xB9 READY", blue(), "DEVICE \xC2\xB7 2 OF 2");
  struct Row {
    int y;
    const char* title;
    const char* value;
    void (Actions::*fn)();
  } rows[] = {{28, "WI-FI", m.wifi[0] ? m.wifi : "not set", &Actions::onWifiRow},
              {67, "TIME ZONE", m.timeZone[0] ? m.timeZone : "not set", &Actions::onTimeZoneRow}};
  for (const Row& r : rows) {
    lv_obj_t* hit = box(s, 12, r.y, 296, 39);
    lv_obj_set_style_border_side(hit, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(hit, 1, 0);
    lv_obj_set_style_border_color(hit, faint(), 0);
    lv_obj_set_style_border_opa(hit, LV_OPA_COVER, 0);
    bindTap(hit, actions_, r.fn);
    label(s, F.mono10b, blue(), 12, r.y + 12, r.title);
    lv_obj_t* val = label(s, F.body14, blue(), 0, r.y + 10, r.value);
    lv_obj_t* ch = label(s, F.mono10b, blue(), 260, r.y + 14, "CHANGE \xE2\x80\xBA");
    lv_obj_update_layout(val);
    lv_obj_update_layout(ch);
    lv_obj_set_x(val, 260 - 8 - lv_obj_get_width(val));
  }
  // Clock: segmented 12 H / 24 H
  lv_obj_t* r3 = box(s, 12, 106, 296, 39);
  lv_obj_set_style_border_side(r3, LV_BORDER_SIDE_BOTTOM, 0);
  lv_obj_set_style_border_width(r3, 1, 0);
  lv_obj_set_style_border_color(r3, faint(), 0);
  lv_obj_set_style_border_opa(r3, LV_OPA_COVER, 0);
  label(s, F.mono10b, blue(), 12, 118, "CLOCK");
  lv_obj_t* seg = box(s, 192, 107, 116, 36);
  lv_obj_set_style_radius(seg, 18, 0);
  lv_obj_set_style_border_width(seg, 1, 0);
  lv_obj_set_style_border_color(seg, blue(), 0);
  lv_obj_set_style_border_opa(seg, LV_OPA_COVER, 0);
  lv_obj_set_style_clip_corner(seg, true, 0);
  struct Ctx {
    Actions* a;
    bool h24;
  };
  for (int i = 0; i < 2; ++i) {
    const bool on = (i == 1) == m.clock24h;
    lv_obj_t* b = box(seg, i * 57, 0, 57, 34);
    lv_obj_set_style_bg_color(b, blue(), 0);
    lv_obj_set_style_bg_opa(b, on ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_t* l = lv_label_create(b);
    lv_obj_set_style_text_font(l, F.mono12b, 0);
    lv_obj_set_style_text_color(l, on ? paper() : blue(), 0);
    lv_label_set_text(l, i == 0 ? "12 H" : "24 H");
    lv_obj_center(l);
    Ctx* c = static_cast<Ctx*>(lv_malloc(sizeof(Ctx)));
    c->a = &actions_;
    c->h24 = i == 1;
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(
        b,
        [](lv_event_t* e) {
          Ctx* c = static_cast<Ctx*>(lv_event_get_user_data(e));
          if (lv_event_get_code(e) == LV_EVENT_CLICKED) c->a->onClockFormat(c->h24);
          else if (lv_event_get_code(e) == LV_EVENT_DELETE) lv_free(c);
        },
        LV_EVENT_ALL, c);
  }
  // Brightness: stepper with 7 rising boxes.
  label(s, F.mono10b, blue(), 12, 157, "BRIGHTNESS");
  roundButton(s, 142, 145, false, actions_, kFieldBrightness);
  roundButton(s, 270, 145, true, actions_, kFieldBrightness);
  for (int i = 0; i < 7; ++i) {
    const int h = 6 + 3 * i;
    brightBoxes_[i] = box(s, 188 + i * 11, 176 - h, 8, h);
    lv_obj_set_style_bg_opa(brightBoxes_[i], LV_OPA_COVER, 0);
  }
  refreshSettings(m);
  label(s, F.body13, blue(), 12, 202, "Swipe for timings.");
  lv_obj_t* reset = pill(s, 156, 192, 152, "hold 3 s to reset", overprint(), paper(), false);
  bindHold(reset, actions_, &Actions::onResetHeld, 3000);
}

void Screens::refreshSettings(const SettingsModel& m) {
  if (kind_ != Kind::Settings) return;
  const uint8_t vals[5] = {m.focusMin, m.shortMin, m.longMin, m.longEvery, m.goal};
  for (int f = kFieldFocus; f <= kFieldGoal; ++f) {
    ValueRef& r = values_[f];
    if (!r.value) continue;
    char v[8];
    if (f == kFieldLongEvery) snprintf(v, sizeof(v), "%s", ordinal(vals[f]));
    else snprintf(v, sizeof(v), "%u", vals[f]);
    lv_label_set_text(r.value, v);
    const char* unit = f == kFieldLongEvery ? "" : f == kFieldGoal ? (m.goal == 1 ? "plate" : "plates") : "min";
    lv_label_set_text(r.unit, unit);
    placeValue(r);
  }
  // Brightness 10..100 % in 7 rising boxes.
  const int lit = (m.brightness * 7 + 50) / 100;
  for (int i = 0; i < 7; ++i)
    if (brightBoxes_[i]) lv_obj_set_style_bg_color(brightBoxes_[i], i < lit ? blue() : faint(), 0);
}

// ---- Set the time by hand ----
void Screens::showSetTime(const SetTimeModel& m) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::SetTime);
  backLink(s, actions_, "\xE2\x80\xB9 READY", blue(), "SET THE TIME");
  stepperCell(s, actions_, 12, 36, "DAY", kFieldDay, values_[kFieldDay]);
  stepperCell(s, actions_, 166, 36, "MONTH", kFieldMonth, values_[kFieldMonth]);
  stepperCell(s, actions_, 12, 102, "YEAR", kFieldYear, values_[kFieldYear]);
  stepperCell(s, actions_, 166, 102, "HOUR", kFieldHour, values_[kFieldHour]);
  stepperCell(s, actions_, 12, 168, "MINUTE", kFieldMinute, values_[kFieldMinute]);
  label(s, F.body13, blue(), 166, 168, "Wi-Fi can fix it later.");
  lv_obj_t* save = pill(s, 166, 190, 142, "set clock", blue(), paper(), true);
  bindTap(save, actions_, &Actions::onSaveTime);
  refreshSetTime(m);
}

void Screens::refreshSetTime(const SetTimeModel& m) {
  if (kind_ != Kind::SetTime) return;
  static const char* kMon[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  char v[8];
  auto set = [&](uint8_t f, const char* text, const char* unit) {
    ValueRef& r = values_[f];
    if (!r.value) return;
    lv_label_set_text(r.value, text);
    lv_label_set_text(r.unit, unit);
    placeValue(r);
  };
  snprintf(v, sizeof(v), "%u", m.day);
  set(kFieldDay, v, "");
  set(kFieldMonth, kMon[(m.month + 11) % 12], "");
  snprintf(v, sizeof(v), "%d", m.year);
  set(kFieldYear, v, "");
  if (m.clock24h) {
    snprintf(v, sizeof(v), "%02u", m.hour);
    set(kFieldHour, v, "");
  } else {
    const unsigned h = m.hour % 12 == 0 ? 12 : m.hour % 12;
    snprintf(v, sizeof(v), "%u", h);
    set(kFieldHour, v, m.hour < 12 ? "am" : "pm");
  }
  snprintf(v, sizeof(v), "%02u", m.minute);
  set(kFieldMinute, v, "");
}

// ---- Welcome (first power-on, Wi-Fi setup) ----
void Screens::showWelcome(const char* apName) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::Welcome);
  plate_ = new PlateView(s, 10, 39);
  plate_->setSpecies(HERB_FOCALIS);
  plate_->setProgress(450, false);  // half drawn: a plate in progress
  label(s, F.mono10b, blue(), 144, 16, "HELLO \xC2\xB7 STEP 1 OF 2", 1);
  lv_obj_t* t = para(s, F.title22, blue(), 144, 35, 164, "A herbarium, one plate at a time.");
  lv_obj_update_layout(t);
  const int ty = 35 + lv_obj_get_height(t) + 6;
  para(s, F.body13, blue(), 144, ty > 110 ? ty : 110, 164, "To learn the time, join this Wi-Fi from your phone:");
  lv_obj_t* ap = frameBox(s, 144, 151, 164, 27, blue());
  lv_obj_t* al = label(ap, F.mono12b, blue(), 0, 0, apName);
  lv_obj_center(al);
  lv_obj_t* byHand = pill(s, 144, 192, 145, "set time by hand", blue(), paper(), false);
  bindTap(byHand, actions_, &Actions::onSetTimeByHand);
}

}  // namespace ui

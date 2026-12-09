// Settings (Timings, Device), Set the time, Welcome, Phone setup and its
// timed-out page, and the small helpers the paged screens share.
// Layout: docs/ui/screens.md; recipes: docs/ui/build-notes.md.
#include <stdio.h>
#include <string.h>

#include "assets/herb_fonts.h"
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

lv_obj_t* frameBox(lv_obj_t* p, int x, int y, int w, int h, lv_color_t c) {
  lv_obj_t* b = box(p, x, y, w, h);
  lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_border_color(b, c, 0);
  lv_obj_set_style_border_opa(b, LV_OPA_COVER, 0);
  return b;
}

// A row or cell with a faint rule under it.
void faintRule(lv_obj_t* s, int x, int y, int w) {
  lv_obj_t* r = box(s, x, y, w, 1);
  lv_obj_set_style_bg_color(r, faint(), 0);
  lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
}

// ---- steppers ----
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
    if (tapsGuarded()) return;  // a double tap from the screen before
    c->a->onStep(c->field, c->dir);
    c->lastStep = now;
  } else if (code == LV_EVENT_LONG_PRESSED_REPEAT) {
    if (tapsGuarded()) return;
    // LVGL repeats every 100 ms: 4 steps a second, then every repeat after
    // 2 s of holding. Elapsed times only (never a stored deadline).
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
  lv_obj_set_size(b, 36, 36);
  lv_obj_set_style_radius(b, 18, 0);
  lv_obj_set_style_border_width(b, 1, 0);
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

// A 142 x 58 stepper cell (screens.md "Settings"): title, − and + 36 px,
// the value between them, a faint rule under it.
void stepperCell(lv_obj_t* s, Actions& a, int x, int y, const char* title, uint8_t field, ValueRef& r) {
  const Fonts& F = fonts();
  faintRule(s, x, y + 57, 142);
  label(s, F.mono10b, blue(), x, y, title, 0);
  roundButton(s, x, y + 16, false, a, field);
  roundButton(s, x + 106, y + 16, true, a, field);
  r.value = label(s, F.value22, overprint(), 0, frauncesY(F.value22, 22, y + 20), "");
  r.unit = label(s, F.mono10, overprint(), 0, y + 30, "");
  r.cx = static_cast<int16_t>(x + 71);
}

const char* ordinal(int n) {
  static char b[8];
  const char* suf = (n == 1) ? "st" : (n == 2) ? "nd" : (n == 3) ? "rd" : "th";
  snprintf(b, sizeof(b), "%d%s", n, suf);
  return b;
}

// Text from the phone (Wi-Fi name, time zone): glyphs the font lacks become
// "?" (build-notes "Text from outside").
void fromOutside(char* out, size_t cap, const char* in, const lv_font_t* f) {
  size_t o = 0;
  uint32_t i = 0;
  const uint32_t n = static_cast<uint32_t>(strlen(in));
  while (i < n && o + 4 < cap) {
    const uint32_t start = i;
    // UTF-8 decode; a broken sequence is one "?".
    const uint8_t c0 = static_cast<uint8_t>(in[i]);
    uint32_t cp = c0, len = 1;
    if (c0 >= 0xF0) cp = c0 & 0x07, len = 4;
    else if (c0 >= 0xE0) cp = c0 & 0x0F, len = 3;
    else if (c0 >= 0xC0) cp = c0 & 0x1F, len = 2;
    else if (c0 >= 0x80) len = 0;  // a stray continuation byte
    bool ok = len > 0 && i + len <= n;
    for (uint32_t k = 1; ok && k < len; ++k) {
      const uint8_t ck = static_cast<uint8_t>(in[i + k]);
      if ((ck & 0xC0) != 0x80) ok = false;
      cp = (cp << 6) | (ck & 0x3F);
    }
    if (!ok) {
      ++i;
      out[o++] = '?';
      continue;
    }
    i += len;
    lv_font_glyph_dsc_t g;
    if (lv_font_get_glyph_dsc(f, &g, cp, 0)) {
      memcpy(out + o, in + start, i - start);
      o += i - start;
    } else {
      out[o++] = '?';
    }
  }
  out[o] = 0;
}

// The erase button fills with overprint over the 3 s hold, then calls.
struct EraseCtx {
  Actions* a;
  lv_obj_t* fill;
  uint32_t pressedAt;
  bool down, fired;
};
void onEraseEvent(lv_event_t* e) {
  EraseCtx* c = static_cast<EraseCtx*>(lv_event_get_user_data(e));
  switch (lv_event_get_code(e)) {
    case LV_EVENT_PRESSED:
      c->pressedAt = lv_tick_get();
      c->down = true;
      c->fired = false;
      break;
    case LV_EVENT_PRESSING: {
      if (!c->down || c->fired) break;
      const uint32_t held = lv_tick_elaps(c->pressedAt);
      const int32_t w = held >= 3000 ? 86 : static_cast<int32_t>(held * 86 / 3000);
      lv_obj_set_width(c->fill, w);
      if (held >= 3000) {
        c->fired = true;
        c->a->onResetHeld();  // the screen is replaced: nothing after this
        return;
      }
      break;
    }
    case LV_EVENT_RELEASED:
    case LV_EVENT_PRESS_LOST:
      c->down = false;
      if (!c->fired) lv_obj_set_width(c->fill, 0);
      break;
    case LV_EVENT_DELETE: lv_free(c); break;
    default: break;
  }
}

// Settings header: the page title, or the save-failed sign (build-notes
// "Save failed"): an orange dot and "NOT SAVED: RESTART" in overprint.
void settingsHeader(lv_obj_t* s, Actions& a, uint8_t page, const char* title, bool saveFailed) {
  lv_obj_t* t = navHeader(s, a, "\xE2\x80\xB9 timer", &Actions::onBackToReady, saveFailed ? "NOT SAVED: RESTART" : title,
                          blue(), page, 2);
  if (!saveFailed) return;
  lv_obj_set_style_text_color(t, overprint(), 0);
  lv_obj_update_layout(t);
  const int x = lv_obj_get_x(t) - 2;  // ends 2 px before ‹
  lv_obj_set_x(t, x);
  lv_obj_t* dot = box(s, x - 10, 19, 5, 5);
  lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(dot, orange(), 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
}

// The 172 px setup-network name in a 1 px frame.
void apBox(lv_obj_t* s, int x, int y, int w) {
  lv_obj_t* ap = frameBox(s, x, y, w, 23, blue());
  lv_obj_t* al = lv_label_create(ap);
  lv_obj_set_style_text_font(al, fonts().mono12b, 0);
  lv_obj_set_style_text_color(al, blue(), 0);
  lv_label_set_text(al, "herbarium-setup");
  lv_obj_align(al, LV_ALIGN_LEFT_MID, 9 - 1, 0);  // 9 px from the box edge (inside its 1 px border)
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

// ---- Settings ----
void Screens::showSettings(uint8_t page, const SettingsModel& m) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::Settings);
  enableSwipe(s);
  if (page == 0) {
    settingsHeader(s, actions_, 0, "TIMINGS \xC2\xB7 1 OF 2", m.saveFailed);
    stepperCell(s, actions_, 12, 45, "FOCUS", kFieldFocus, values_[kFieldFocus]);
    stepperCell(s, actions_, 166, 45, "SHORT BREAK", kFieldShort, values_[kFieldShort]);
    stepperCell(s, actions_, 12, 106, "LONG BREAK", kFieldLong, values_[kFieldLong]);
    stepperCell(s, actions_, 166, 106, "LONG BREAK EVERY", kFieldLongEvery, values_[kFieldLongEvery]);
    stepperCell(s, actions_, 12, 167, "DAILY GOAL", kFieldGoal, values_[kFieldGoal]);
    refreshSettings(m);
    // Sound: the value and a "change" pill (soft -> loud -> off).
    faintRule(s, 166, 224, 142);
    label(s, F.mono10b, blue(), 166, 167, "SOUND");
    static const char* kSound[] = {"soft", "off", "loud"};  // core::Chime order
    label(s, F.value22, overprint(), 166, frauncesY(F.value22, 22, 187), kSound[m.chime < 3 ? m.chime : 0]);
    lv_obj_t* ch = pill(s, 235, 183, 73, "change", blue(), paper(), false);
    bindTap(ch, actions_, &Actions::onChimeChange);
    return;
  }
  char title[32];
  if (m.battery > 100) snprintf(title, sizeof(title), "DEVICE \xC2\xB7 CHARGING");
  else if (m.battery >= 0) snprintf(title, sizeof(title), "DEVICE \xC2\xB7 BATTERY %d%%", m.battery);
  else snprintf(title, sizeof(title), "DEVICE \xC2\xB7 2 OF 2");
  settingsHeader(s, actions_, 1, title, m.saveFailed);
  struct Row {
    int y;
    const char* title;
    const char* value;
    void (Actions::*fn)();
  } rows[] = {{43, "WI-FI", m.wifi[0] ? m.wifi : "not set", &Actions::onWifiRow},
              {82, "TIME ZONE", m.timeZone[0] ? m.timeZone : "not set", &Actions::onTimeZoneRow}};
  for (const Row& r : rows) {
    faintRule(s, 12, r.y + 38, 296);
    label(s, F.mono10b, blue(), 12, r.y + 12, r.title);
    char v[48];
    fromOutside(v, sizeof(v), r.value, F.body14);
    lv_obj_t* val = label(s, F.body14, blue(), 0, frauncesY(F.body14, 14, r.y + 10), v);
    lv_obj_update_layout(val);
    if (lv_obj_get_width(val) > 150) {  // long names end in dots
      lv_obj_set_width(val, 150);
      lv_label_set_long_mode(val, LV_LABEL_LONG_DOT);
    }
    lv_obj_set_x(val, 227 - lv_obj_get_width(val));
    lv_obj_t* ch = pill(s, 235, r.y + 1, 73, "change", blue(), paper(), false);
    bindTap(ch, actions_, r.fn);
  }
  // Clock: 12 H / 24 H.
  faintRule(s, 12, 159, 296);
  label(s, F.mono10b, blue(), 12, 133, "CLOCK");
  lv_obj_t* seg = box(s, 192, 122, 116, 36);
  lv_obj_set_style_radius(seg, 18, 0);
  lv_obj_set_style_border_width(seg, 1, 0);
  lv_obj_set_style_border_color(seg, blue(), 0);
  lv_obj_set_style_border_opa(seg, LV_OPA_COVER, 0);
  lv_obj_set_style_clip_corner(seg, true, 0);
  for (int i = 0; i < 2; ++i) {
    const bool on = (i == 1) == m.clock24h;
    lv_obj_t* b = box(seg, 1 + i * 57, 1, 57, 34);
    lv_obj_set_style_bg_color(b, blue(), 0);
    lv_obj_set_style_bg_opa(b, on ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_t* l = lv_label_create(b);
    lv_obj_set_style_text_font(l, F.mono12b, 0);
    lv_obj_set_style_text_color(l, on ? paper() : blue(), 0);
    lv_label_set_text(l, i == 0 ? "12 H" : "24 H");
    lv_obj_center(l);
    lv_obj_add_flag(b, LV_OBJ_FLAG_CLICKABLE);
    bindTapIndex(b, actions_, &Actions::onClockFormat, static_cast<uint8_t>(i));
  }
  // Brightness: − and + with 7 rising boxes.
  faintRule(s, 12, 198, 296);
  label(s, F.mono10b, blue(), 12, 172, "BRIGHTNESS");
  roundButton(s, 146, 161, false, actions_, kFieldBrightness);
  roundButton(s, 272, 161, true, actions_, kFieldBrightness);
  for (int i = 0; i < 7; ++i) {
    const int h = 6 + 3 * i;
    brightBoxes_[i] = box(s, 190 + i * 11, 191 - h, 8, h);
    lv_obj_set_style_bg_opa(brightBoxes_[i], LV_OPA_COVER, 0);
  }
  refreshSettings(m);
  label(s, F.mono10b, blue(), 12, 211, "ERASE ALL HISTORY");
  lv_obj_t* erase = pill(s, 220, 200, 88, "hold 3 s", overprint(), paper(), false);
  lv_obj_t* fill = box(erase, 1, 1, 0, 34);
  lv_obj_set_style_bg_color(fill, overprint(), 0);
  lv_obj_set_style_bg_opa(fill, LV_OPA_40, 0);
  lv_obj_move_to_index(fill, 0);  // under the label
  EraseCtx* c = static_cast<EraseCtx*>(lv_malloc(sizeof(EraseCtx)));
  *c = EraseCtx{&actions_, fill, 0, false, false};
  lv_obj_add_event_cb(erase, onEraseEvent, LV_EVENT_ALL, c);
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
    lv_label_set_text(r.unit, f <= kFieldLong ? "min" : "");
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
  navHeader(s, actions_, "\xE2\x80\xB9 back", &Actions::onBackToReady, "SET THE TIME", blue(), 0, 0);
  stepperCell(s, actions_, 12, 45, "DAY", kFieldDay, values_[kFieldDay]);
  stepperCell(s, actions_, 166, 45, "MONTH", kFieldMonth, values_[kFieldMonth]);
  stepperCell(s, actions_, 12, 106, "YEAR", kFieldYear, values_[kFieldYear]);
  stepperCell(s, actions_, 166, 106, "HOUR", kFieldHour, values_[kFieldHour]);
  stepperCell(s, actions_, 12, 167, "MINUTE", kFieldMinute, values_[kFieldMinute]);
  frText(s, F.body13, 13, 1.2f, blue(), 166, 167, 142, "Wi-Fi can fix it later.");
  lv_obj_t* save = pill(s, 166, 189, 142, "set clock", blue(), paper(), true);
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
  (void)apName;
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::Welcome);
  plate_ = new PlateView(s, 10, 39);
  plate_->setSpecies(HERB_FOCALIS);
  plate_->setPressed(blue(), orange(), false);  // a finished plant, as in the mockup
  label(s, F.mono10b, blue(), 144, 12, "WAITING FOR A PHONE", 1);
  frText(s, F.title22, 22, 1.0f, blue(), 144, 29, 164, "A focus timer that grows a plant each session.");
  frText(s, F.body13, 13, 1.3f, blue(), 144, 121, 164, "Join this Wi-Fi on your phone; a page opens:");
  apBox(s, 144, 159, 164);
  lv_obj_t* byHand = pill(s, 144, 192, 145, "set time by hand", blue(), paper(), false);
  bindTap(byHand, actions_, &Actions::onSetTimeByHand);
}

// ---- Phone setup (from Settings, review F7) ----
void Screens::showPhoneSetup(uint8_t minutesLeft) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::PhoneSetup);
  navHeader(s, actions_, "\xE2\x80\xB9 settings", &Actions::onBackToSettings, "PHONE SETUP", blue(), 0, 0);
  plate_ = new PlateView(s, 6, 57);
  plate_->setSpecies(HERB_FOCALIS);
  plate_->setPressed(blue(), orange(), false);
  frText(s, F.title22, 22, 1.0f, blue(), 136, 49, 172, "Change Wi-Fi or time zone");
  frText(s, F.body13, 13, 1.3f, blue(), 136, 97, 172, "Join this Wi-Fi on your phone; a page opens:");
  apBox(s, 136, 135, 172);
  setupLeft_ = label(s, F.mono10b, blue(), 136, 212, "");
  phoneSetupTick(minutesLeft);
}

void Screens::phoneSetupTick(uint8_t minutesLeft) {
  if (kind_ != Kind::PhoneSetup || !setupLeft_) return;
  char t[24];
  if (minutesLeft <= 1) snprintf(t, sizeof(t), "CLOSES IN 1 MIN");
  else snprintf(t, sizeof(t), "CLOSES IN %u MIN", minutesLeft);
  lv_label_set_text(setupLeft_, t);
}

void Screens::phoneSetupSaved() {
  if (kind_ != Kind::PhoneSetup || !setupLeft_) return;
  lv_label_set_text(setupLeft_, "SAVED");
}

void Screens::showPhoneSetupTimedOut(bool fromWelcome) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::PhoneSetupTimedOut);
  if (fromWelcome) {
    label(s, F.mono10b, blue(), 12, 15, "PHONE SETUP", 1);
    lv_obj_t* rule = box(s, 12, 38, 296, 1);
    lv_obj_set_style_bg_color(rule, blue(), 0);
    lv_obj_set_style_bg_opa(rule, LV_OPA_COVER, 0);
  } else {
    navHeader(s, actions_, "\xE2\x80\xB9 settings", &Actions::onBackToSettings, "PHONE SETUP", blue(), 0, 0);
  }
  plate_ = new PlateView(s, 6, 57);
  plate_->setSpecies(HERB_FOCALIS);
  // The same plant at 45%, as both inks mixed into paper (no layer opacity, F31).
  plate_->setPressed(lv_color_mix(blue(), paper(), 115), lv_color_mix(orange(), paper(), 115), false);
  frText(s, F.title22, 22, 1.0f, blue(), 136, 49, 172, "No phone joined.");
  frText(s, F.body13, 13, 1.3f, blue(), 136, 75, 172, "The setup Wi-Fi closed after 10 minutes. Nothing was changed.");
  lv_obj_t* again = pill(s, 136, 147, 172, "try again", blue(), paper(), true);
  bindTap(again, actions_, &Actions::onTryAgain);
  lv_obj_t* back = pill(s, 136, 189, 172, fromWelcome ? "set time by hand" : "back to settings", blue(), paper(), false);
  bindTap(back, actions_, fromWelcome ? &Actions::onSetTimeByHand : &Actions::onBackToSettings);
}

}  // namespace ui

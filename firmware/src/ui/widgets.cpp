// Small LVGL helpers shared by the screens.
#include "widgets.h"

#include "theme.h"

namespace ui {

namespace {
struct CbCtx {
  Actions* a;
  void (Actions::*fn)();
};

// The guard stays over once it is over, however long a screen stays up: a
// signed "until" compare turns true again after 2^31 ms (24.9 days) and would
// lock every tap (review of PR 26).
uint32_t gGuardFrom = 0, gGuardMs = 0;
bool guarded() {
  if (gGuardMs && lv_tick_elaps(gGuardFrom) >= gGuardMs) gGuardMs = 0;
  return gGuardMs != 0;
}

// Tap handler that calls an Actions member. The context lives as long as the screen.
void onClicked(lv_event_t* e) {
  if (guarded()) return;
  CbCtx* c = static_cast<CbCtx*>(lv_event_get_user_data(e));
  (c->a->*(c->fn))();
}

struct IdxCtx {
  Actions* a;
  void (Actions::*fn)(uint8_t);
  uint8_t index;
};
void onClickedIdx(lv_event_t* e) {
  if (guarded()) return;
  IdxCtx* c = static_cast<IdxCtx*>(lv_event_get_user_data(e));
  (c->a->*(c->fn))(c->index);
}
void freeCtx(lv_event_t* e) { lv_free(lv_event_get_user_data(e)); }
}  // namespace

void bindTap(lv_obj_t* obj, Actions& a, void (Actions::*fn)()) {
  CbCtx* c = static_cast<CbCtx*>(lv_malloc(sizeof(CbCtx)));
  c->a = &a;
  c->fn = fn;
  lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(obj, onClicked, LV_EVENT_CLICKED, c);
  lv_obj_add_event_cb(obj, freeCtx, LV_EVENT_DELETE, c);
}

bool tapsGuarded() { return guarded(); }

void guardTaps(uint32_t ms) {
  gGuardFrom = lv_tick_get();
  gGuardMs = ms;
}

void bindTapIndex(lv_obj_t* obj, Actions& a, void (Actions::*fn)(uint8_t), uint8_t index) {
  IdxCtx* c = static_cast<IdxCtx*>(lv_malloc(sizeof(IdxCtx)));
  c->a = &a;
  c->fn = fn;
  c->index = index;
  lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(obj, onClickedIdx, LV_EVENT_CLICKED, c);
  lv_obj_add_event_cb(obj, freeCtx, LV_EVENT_DELETE, c);
}

// A 24 px outline header button (build-notes "Header button").
static lv_obj_t* headerButton(lv_obj_t* s, int x, int w, const char* text, lv_color_t ink) {
  lv_obj_t* b = lv_button_create(s);
  lv_obj_remove_style_all(b);
  lv_obj_set_pos(b, x, 10);
  lv_obj_set_size(b, w, 24);
  lv_obj_set_style_radius(b, 12, 0);
  lv_obj_set_style_border_width(b, 2, 0);
  lv_obj_set_style_border_color(b, ink, 0);
  lv_obj_set_style_border_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_TRANSP, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_STATE_PRESSED);
  addPressFeedback(b);
  lv_obj_set_ext_click_area(b, 6);  // at least 44 x 36
  lv_obj_t* l = lv_label_create(b);
  lv_obj_set_style_text_font(l, fonts().mono12b, 0);
  lv_obj_set_style_text_color(l, ink, 0);
  lv_obj_set_style_text_color(l, paper(), LV_STATE_PRESSED);
  lv_label_set_text(l, text);
  lv_obj_center(l);
  return b;
}

lv_obj_t* navHeader(lv_obj_t* s, Actions& a, const char* back, void (Actions::*backFn)(), const char* title,
                    lv_color_t ink, uint8_t page, uint8_t pageCount) {
  // Back button: label plus 10 px padding each side.
  lv_obj_t* probe = label(s, fonts().mono12b, ink, 0, 0, back);
  lv_obj_update_layout(probe);
  const int bw = lv_obj_get_width(probe) + 20;
  lv_obj_delete(probe);
  bindTap(headerButton(s, 12, bw, back, ink), a, backFn);
  const int titleEnd = pageCount ? 226 : 308;
  if (pageCount) {
    lv_obj_t* prev = headerButton(s, 232, 32, "\xE2\x80\xB9", ink);
    lv_obj_t* next = headerButton(s, 276, 32, "\xE2\x80\xBA", ink);
    // The pair turns pages like a swipe; at either end the arrow is 40% and does nothing.
    if (page == 0) {
      lv_obj_set_style_opa(prev, LV_OPA_40, 0);
      lv_obj_remove_flag(prev, LV_OBJ_FLAG_CLICKABLE);
    } else {
      bindTap(prev, a, &Actions::onPrevPage);
    }
    if (page + 1 >= pageCount) {
      lv_obj_set_style_opa(next, LV_OPA_40, 0);
      lv_obj_remove_flag(next, LV_OBJ_FLAG_CLICKABLE);
    } else {
      bindTap(next, a, &Actions::onNextPage);
    }
  }
  lv_obj_t* t = label(s, fonts().mono10b, ink, 0, 15, title, 1);
  lv_obj_update_layout(t);
  lv_obj_set_x(t, titleEnd - lv_obj_get_width(t));
  lv_obj_t* rule = box(s, 12, 38, 296, 1);
  lv_obj_set_style_bg_color(rule, ink, 0);
  lv_obj_set_style_bg_opa(rule, LV_OPA_COVER, 0);
  return t;
}

namespace {
struct HoldCtx {
  Actions* a;
  void (Actions::*fn)();
  uint32_t holdMs;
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
      if (!c->fired && lv_tick_elaps(c->pressedAt) >= c->holdMs) {
        c->fired = true;
        (c->a->*(c->fn))();
      }
      break;
    case LV_EVENT_DELETE: lv_free(c); break;
    default: break;
  }
}
}  // namespace

void bindHold(lv_obj_t* obj, Actions& a, void (Actions::*fn)(), uint32_t holdMs) {
  HoldCtx* c = static_cast<HoldCtx*>(lv_malloc(sizeof(HoldCtx)));
  c->a = &a;
  c->fn = fn;
  c->holdMs = holdMs;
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
  // Centred on the label, at least 36 px tall (header labels clamp to the top edge).
  int y = lv_obj_get_y(around) + lv_obj_get_height(around) / 2 - 18;
  if (y < 0) y = 0;
  lv_obj_set_pos(h, lv_obj_get_x(around) - 4, y);
  return h;
}

// Dashed rectangle from four lines (LVGL dashes only work straight across/down).
void dashedRect(lv_obj_t* parent, int x, int y, int w, int h, lv_color_t c, int dash, int gap) {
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
    lv_obj_set_style_line_dash_width(l, dash, 0);
    lv_obj_set_style_line_dash_gap(l, gap, 0);
    lv_obj_add_event_cb(l, [](lv_event_t* e) { lv_free(lv_event_get_user_data(e)); }, LV_EVENT_DELETE, p);
  }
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


}  // namespace ui

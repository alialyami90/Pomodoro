// Small LVGL helpers shared by the screens.
#include "widgets.h"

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
}  // namespace

void bindTap(lv_obj_t* obj, Actions& a, void (Actions::*fn)()) {
  CbCtx* c = static_cast<CbCtx*>(lv_malloc(sizeof(CbCtx)));
  c->a = &a;
  c->fn = fn;
  lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(obj, onClicked, LV_EVENT_CLICKED, c);
  lv_obj_add_event_cb(obj, freeCtx, LV_EVENT_DELETE, c);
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
void dashedRect(lv_obj_t* parent, int x, int y, int w, int h, lv_color_t c) {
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

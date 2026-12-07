// Small LVGL helpers shared by the screens (internal to ui/).
#pragma once
#include <stdint.h>

#include "lvgl.h"
#include "screens.h"

namespace ui {

// Tap calls an Actions member.
void bindTap(lv_obj_t* obj, Actions& a, void (Actions::*fn)());
// Calls an Actions member once the press has been held for holdMs (destructive actions).
void bindHold(lv_obj_t* obj, Actions& a, void (Actions::*fn)(), uint32_t holdMs);
// Invisible hit area at least 44x36 over a small header label.
lv_obj_t* hitArea(lv_obj_t* parent, lv_obj_t* around);
// Dashed rectangle from four lines (LVGL dashes only work straight across/down).
void dashedRect(lv_obj_t* parent, int x, int y, int w, int h, lv_color_t c);
// Plain positioned box without style.
lv_obj_t* box(lv_obj_t* parent, int x, int y, int w, int h);
// "Five" for 5 (0..20), else nullptr.
const char* numberWord(int n);
// Wrapped text block.
lv_obj_t* para(lv_obj_t* parent, const lv_font_t* f, lv_color_t c, int x, int y, int w, const char* text);

}  // namespace ui

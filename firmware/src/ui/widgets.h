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
// dash 4 / gap 3 for empty cells; dash 1 / gap 2 is the dotted frame of an unfinished session.
void dashedRect(lv_obj_t* parent, int x, int y, int w, int h, lv_color_t c, int dash = 4, int gap = 3);
// Tap calls an Actions member with a small number (a cell index).
void bindTapIndex(lv_obj_t* obj, Actions& a, void (Actions::*fn)(uint8_t), uint8_t index);
// Ignore every bound tap for the next ms: a screen opened by a tap whose own
// buttons sit under that finger (review of PR 23: no double tap goes through).
void guardTaps(uint32_t ms);
// True while that guard runs (for handlers not bound with bindTap: steppers).
bool tapsGuarded();
// Navigation header (build-notes "Header button"): a 24 px back button, the
// title right-aligned before the page arrows (or to the margin without them),
// and the rule at y 38. pageCount 0 = no arrows. Returns the title label.
lv_obj_t* navHeader(lv_obj_t* s, Actions& a, const char* back, void (Actions::*backFn)(), const char* title,
                    lv_color_t ink, uint8_t page, uint8_t pageCount);
// Plain positioned box without style.
lv_obj_t* box(lv_obj_t* parent, int x, int y, int w, int h);
// "Five" for 5 (0..20), else nullptr.
const char* numberWord(int n);
// Wrapped text block.
lv_obj_t* para(lv_obj_t* parent, const lv_font_t* f, lv_color_t c, int x, int y, int w, const char* text);

}  // namespace ui

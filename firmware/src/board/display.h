// ST7789 panel and backlight via LovyanGFX. Only this file knows the panel.
#pragma once
#include <stdint.h>

namespace board {

bool displayBegin();
// Push a rectangle of RGB565 pixels (LVGL flush). Blocks until sent.
void displayPush(int x, int y, int w, int h, const uint16_t* px);
void displaySetBacklight(uint8_t percent);  // 0 = off

}  // namespace board

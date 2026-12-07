// Inks, type and small building blocks for the Risograph herbarium screens.
// docs/ui-spec.md "Visual system" and docs/ui/reference/layout.json are the source.
#pragma once
#include "lvgl.h"

namespace ui {

// ---- inks ----
inline lv_color_t paper() { return lv_color_hex(0xF6F1E6); }
inline lv_color_t blue() { return lv_color_hex(0x2F52A0); }
inline lv_color_t orange() { return lv_color_hex(0xFF6A2B); }
inline lv_color_t overprint() { return lv_color_hex(0x1E2F5C); }
inline lv_color_t faint() { return lv_color_hex(0xC9C2B2); }

// ---- type ----
struct Fonts {
  const lv_font_t* digits60;   // Fraunces SemiBold 60, focus timer
  const lv_font_t* digits40;   // Fraunces SemiBold 40, short break timer
  const lv_font_t* digits34;   // Fraunces SemiBold 34, long break timer
  const lv_font_t* title34;    // Fraunces SemiBold Italic 34, "Pressed."
  const lv_font_t* italic24;   // Fraunces Italic 24, "What will grow next?"
  const lv_font_t* title22;    // Fraunces SemiBold Italic 22, new species name
  const lv_font_t* italic18;   // Fraunces Italic 18, latin name on Focus
  const lv_font_t* button20;   // Fraunces SemiBold 20, Start drawing
  const lv_font_t* value22;    // Fraunces SemiBold 22, stepper values
  const lv_font_t* body14;     // Fraunces Regular 14, messages
  const lv_font_t* body13;     // Fraunces Regular 13
  const lv_font_t* mono12b;    // IBM Plex Mono SemiBold 12, buttons
  const lv_font_t* mono10b;    // IBM Plex Mono SemiBold 10, header labels
  const lv_font_t* mono10;     // IBM Plex Mono Regular 10, data
  const lv_font_t* mono9b;     // small labels (the reviewed mockups moved 9 px text to 10 px)
};
const Fonts& fonts();

// ---- layout constants (px, landscape 320x240) ----
constexpr int kW = 320;
constexpr int kH = 240;
constexpr int kMarginX = 12;
constexpr int kMarginTop = 10;

// ---- builders ----
// A full-screen container with no padding, no scroll, the given ground.
lv_obj_t* makeScreen(lv_color_t ground);
// Plain positioned label.
lv_obj_t* label(lv_obj_t* parent, const lv_font_t* f, lv_color_t c, int x, int y, const char* text,
                int letterSpace = 0);
// Header: mono label line on the left and right over a 1.5 px rule (spec "Header rule").
struct Header {
  lv_obj_t* left;
  lv_obj_t* right;
};
Header header(lv_obj_t* parent, const char* left, const char* right, lv_color_t ink);
// Pill button 36 px tall. filled = main action. Returns the button; the label is its child 0.
lv_obj_t* pill(lv_obj_t* parent, int x, int y, int w, const char* text, lv_color_t ink, lv_color_t ground,
               bool filled);
// Timer digits as two copies: an orange copy 3 px right and 2 px down, ink on top
// (layout.json: the "off-register" print). Returns the top label; the orange copy
// is kept in the user data of the top label.
struct Digits {
  lv_obj_t* under;
  lv_obj_t* top;
};
Digits digits(lv_obj_t* parent, const lv_font_t* f, lv_color_t top, lv_color_t under, int x, int y,
              int letterSpace);
void setDigits(const Digits& d, const char* text);
// Instant "ink press" feedback: pressed controls darken to overprint for 120 ms.
void addPressFeedback(lv_obj_t* obj);

// "07:18" from seconds.
void formatMinSec(char* out, size_t cap, uint32_t seconds);

}  // namespace ui

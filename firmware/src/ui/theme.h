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
inline lv_color_t tint() { return lv_color_hex(0x758AB9); }  // 65% blue: scale ticks still to come

// ---- type ----
struct Fonts {
  const lv_font_t* digits60;   // Fraunces SemiBold 60, focus timer
  const lv_font_t* digits40;   // Fraunces SemiBold 40, short break timer
  const lv_font_t* digits34;   // Fraunces SemiBold 34, long break timer
  const lv_font_t* title34;    // Fraunces SemiBold Italic 34, "Pressed."
  const lv_font_t* italic24;   // Fraunces Italic 24, "What will grow next?"
  const lv_font_t* title22;    // Fraunces SemiBold Italic 22, new species name
  const lv_font_t* italic18;   // Fraunces Italic 18, latin name on Focus
  const lv_font_t* button20;   // Fraunces SemiBold 20, Start timer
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
// Mono 10 px text sits 2 px lower than its CSS box top (applied in label()
// and in text drawn straight in draw events).
constexpr int kMono10Shift = 2;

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
// (layout.json: the "off-register" print). Both labels live in one transparent
// container, so fading `box` (setDigitsOpa) fades the print as one layer instead of
// letting the faded inks mix where they overlap.
struct Digits {
  lv_obj_t* box = nullptr;
  lv_obj_t* under = nullptr;
  lv_obj_t* top = nullptr;
};
// cssY is the top of the mockup's line-height:1 box and px the font size, so the
// baseline lands where the browser put it (Fraunces baseline = 0.86 em).
Digits digits(lv_obj_t* parent, const lv_font_t* f, int px, lv_color_t top, lv_color_t under, int x,
              float cssY, int letterSpace);
void setDigits(const Digits& d, const char* text);
void setDigitsOpa(const Digits& d, lv_opa_t opa);
// A Fraunces text block from a mockup table: cssY is the top of the CSS line
// box, px the font size and lh the CSS line-height (1.35 for body text). Wraps
// at w when w > 0, with the mockup's line pitch.
lv_obj_t* frText(lv_obj_t* parent, const lv_font_t* f, int px, float lh, lv_color_t c, int x, float cssY, int w,
                 const char* text);
// Keep a one-line label inside w px: tighten the letters by 1 px, then cut
// with dots as a last resort. The longest plant name, "Noon sunflower", needs
// the first step on the 154 px break column.
void fitLine(lv_obj_t* l, int w);
// LVGL y for a Fraunces label so its baseline matches a CSS line-height:1 box at cssY.
int frauncesY(const lv_font_t* f, int px, float cssY);
// Instant "ink press" feedback: pressed controls darken to overprint for 120 ms.
void addPressFeedback(lv_obj_t* obj);

// "07:18" from seconds.
void formatMinSec(char* out, size_t cap, uint32_t seconds);

}  // namespace ui

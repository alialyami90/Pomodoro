#include "theme.h"

#include <stdio.h>

#include "assets/herb_fonts.h"

namespace ui {

const Fonts& fonts() {
  static const Fonts f = {
      &herb_font_fr_sb_60,  &herb_font_fr_sb_40, &herb_font_fr_sb_34, &herb_font_fr_sbi_34,
      &herb_font_fr_i_24,   &herb_font_fr_sbi_22, &herb_font_fr_i_18, &herb_font_fr_sb_20,
      &herb_font_fr_sb_22,  &herb_font_fr_r_14,  &herb_font_fr_r_13,  &herb_font_mono_sb_12,
      &herb_font_mono_sb_10, &herb_font_mono_r_10, &herb_font_mono_sb_10,
  };
  return f;
}

lv_obj_t* makeScreen(lv_color_t ground) {
  lv_obj_t* s = lv_obj_create(nullptr);
  lv_obj_remove_style_all(s);
  lv_obj_set_size(s, kW, kH);
  lv_obj_set_style_bg_color(s, ground, 0);
  lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
  lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
  return s;
}

lv_obj_t* label(lv_obj_t* parent, const lv_font_t* f, lv_color_t c, int x, int y, const char* text,
                int letterSpace) {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, c, 0);
  lv_obj_set_style_text_letter_space(l, letterSpace, 0);
  lv_label_set_text(l, text);
  // Plex Mono 10 px draws about 2 px higher than the mockups' CSS boxes
  // (UI review of PR 23): every mono 10 label moves down 2 px here, once.
  if (f == &herb_font_mono_sb_10 || f == &herb_font_mono_r_10) y += kMono10Shift;
  lv_obj_set_pos(l, x, y);
  return l;
}

Header header(lv_obj_t* parent, const char* left, const char* right, lv_color_t ink) {
  Header h;
  const Fonts& F = fonts();
  h.left = label(parent, F.mono10b, ink, kMarginX, kMarginTop, left, 1);
  h.right = label(parent, F.mono10b, ink, 0, kMarginTop, right, 1);
  lv_obj_align(h.right, LV_ALIGN_TOP_RIGHT, -kMarginX, kMarginTop + kMono10Shift);
  // 1.5 px rule: a 2 px bar would be too heavy; use 1 px + 50% second row.
  lv_obj_t* rule = lv_obj_create(parent);
  lv_obj_remove_style_all(rule);
  lv_obj_set_pos(rule, kMarginX, kMarginTop + 17);
  lv_obj_set_size(rule, kW - 2 * kMarginX, 2);
  lv_obj_set_style_bg_opa(rule, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_side(rule, LV_BORDER_SIDE_TOP, 0);
  lv_obj_set_style_border_width(rule, 1, 0);
  lv_obj_set_style_border_color(rule, ink, 0);
  lv_obj_set_style_border_opa(rule, LV_OPA_COVER, 0);
  lv_obj_set_style_outline_width(rule, 0, 0);
  lv_obj_t* half = lv_obj_create(parent);
  lv_obj_remove_style_all(half);
  lv_obj_set_pos(half, kMarginX, kMarginTop + 18);
  lv_obj_set_size(half, kW - 2 * kMarginX, 1);
  lv_obj_set_style_bg_color(half, ink, 0);
  lv_obj_set_style_bg_opa(half, LV_OPA_50, 0);
  return h;
}

void addPressFeedback(lv_obj_t* obj) {
  // LV_STATE_PRESSED styles give the instant darken; a short transition back
  // keeps it visible for ~120 ms after a quick tap.
  static lv_style_transition_dsc_t tr;
  static const lv_style_prop_t props[] = {LV_STYLE_BG_COLOR, LV_STYLE_BORDER_COLOR, LV_STYLE_PROP_INV};
  static bool init = false;
  if (!init) {
    lv_style_transition_dsc_init(&tr, props, lv_anim_path_linear, 120, 0, nullptr);
    init = true;
  }
  lv_obj_set_style_transition(obj, &tr, 0);
  lv_obj_set_style_bg_color(obj, overprint(), LV_STATE_PRESSED);
  lv_obj_set_style_border_color(obj, overprint(), LV_STATE_PRESSED);
}

lv_obj_t* pill(lv_obj_t* parent, int x, int y, int w, const char* text, lv_color_t ink, lv_color_t ground,
               bool filled) {
  lv_obj_t* b = lv_button_create(parent);
  lv_obj_remove_style_all(b);
  lv_obj_set_pos(b, x, y);
  lv_obj_set_size(b, w, 36);
  lv_obj_set_style_radius(b, 18, 0);
  lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_border_color(b, ink, 0);
  lv_obj_set_style_border_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(b, filled ? ink : ground, 0);
  lv_obj_set_style_bg_opa(b, filled ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_STATE_PRESSED);
  addPressFeedback(b);
  lv_obj_t* l = lv_label_create(b);
  lv_obj_set_style_text_font(l, fonts().mono12b, 0);
  lv_obj_set_style_text_color(l, filled ? ground : ink, 0);
  lv_obj_set_style_text_color(l, paper(), LV_STATE_PRESSED);
  lv_label_set_text(l, text);
  lv_obj_center(l);
  return b;
}

int frauncesY(const lv_font_t* f, int px, float cssY) {
  const float baseline = cssY + 0.86f * static_cast<float>(px);
  return static_cast<int>(baseline + 0.5f) - (f->line_height - f->base_line);
}

lv_obj_t* frText(lv_obj_t* parent, const lv_font_t* f, int px, float lh, lv_color_t c, int x, float cssY, int w,
                 const char* text) {
  lv_obj_t* l = label(parent, f, c, x, frauncesY(f, px, cssY + (lh - 1.0f) * px / 2.0f), text);
  if (w > 0) {
    lv_obj_set_width(l, w);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_line_space(l, static_cast<int>(lh * px + 0.5f) - f->line_height, 0);
  }
  return l;
}

void fitLine(lv_obj_t* l, int w) {
  lv_obj_update_layout(l);
  if (lv_obj_get_width(l) <= w) return;
  lv_obj_set_style_text_letter_space(l, lv_obj_get_style_text_letter_space(l, 0) - 1, 0);
  lv_obj_update_layout(l);
  if (lv_obj_get_width(l) <= w) return;
  lv_obj_set_width(l, w);
  lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
}

Digits digits(lv_obj_t* parent, const lv_font_t* f, int px, lv_color_t top, lv_color_t under, int x,
              float cssY, int letterSpace) {
  Digits d;
  d.box = lv_obj_create(parent);
  lv_obj_remove_style_all(d.box);
  lv_obj_remove_flag(d.box, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(d.box, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(d.box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_pos(d.box, x, frauncesY(f, px, cssY));
  d.under = label(d.box, f, under, 3, 2, "00:00", letterSpace);
  d.top = label(d.box, f, top, 0, 0, "00:00", letterSpace);
  return d;
}

void setDigits(const Digits& d, const char* text) {
  lv_label_set_text(d.under, text);
  lv_label_set_text(d.top, text);
}

void setDigitsOpa(const Digits& d, lv_opa_t opa) {
  // opa_layered renders the container into one layer first, then blends it once.
  lv_obj_set_style_opa_layered(d.box, opa, 0);
}

void formatMinSec(char* out, size_t cap, uint32_t seconds) {
  snprintf(out, cap, "%02u:%02u", static_cast<unsigned>(seconds / 60), static_cast<unsigned>(seconds % 60));
}

}  // namespace ui

#include "plate_view.h"

#include <math.h>
#include <string.h>

#include "assets/herb_images.h"
#include "assets/herb_species.h"
#include "theme.h"

namespace ui {

static constexpr int kFrameW = 124;
static constexpr int kFrameH = 161;

static lv_obj_t* maskImage(lv_obj_t* parent, const herb_mask_t& m, lv_color_t c, lv_opa_t opa = LV_OPA_COVER) {
  lv_obj_t* img = lv_image_create(parent);
  lv_image_set_src(img, m.img);
  lv_obj_set_pos(img, m.x, m.y);
  lv_obj_set_style_image_recolor(img, c, 0);
  lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
  lv_obj_set_style_image_opa(img, opa, 0);
  lv_obj_remove_flag(img, LV_OBJ_FLAG_CLICKABLE);
  return img;
}

// LV_EVENT_DELETE of the frame. LVGL sends it before it deletes the children,
// so every stroke line is still there to hand back its point buffer (F21).
// One handler on the frame, not one per line: a per-line event costs each
// line its own spec_attr block, about 3 KB of LVGL heap at 32 lines.
static void freeLinePoints(lv_event_t* e) {
  lv_obj_t* frame = static_cast<lv_obj_t*>(lv_event_get_target(e));
  uint32_t n = lv_obj_get_child_count(frame);
  for (uint32_t i = 0; i < n; ++i) {
    lv_obj_t* c = lv_obj_get_child(frame, static_cast<int32_t>(i));
    if (!lv_obj_check_type(c, &lv_line_class)) continue;
    lv_free(lv_obj_get_user_data(c));
    lv_obj_set_user_data(c, nullptr);
  }
}

PlateView::PlateView(lv_obj_t* parent, int x, int y) {
  frame_ = lv_obj_create(parent);
  lv_obj_add_event_cb(frame_, freeLinePoints, LV_EVENT_DELETE, nullptr);
  lv_obj_remove_style_all(frame_);
  lv_obj_set_pos(frame_, x, y);
  lv_obj_set_size(frame_, kFrameW, kFrameH);
  lv_obj_remove_flag(frame_, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(frame_, LV_OBJ_FLAG_CLICKABLE);
}

void PlateView::clearLines() {
  for (int i = 0; i < lineCount_; ++i) {
    if (lines_[i]) lv_obj_delete(lines_[i]);
    lv_free(points_[i]);
    lines_[i] = nullptr;
    points_[i] = nullptr;
  }
  lineCount_ = 0;
}

void PlateView::setSpecies(uint8_t species) {
  if (species >= HERB_SPECIES_COUNT) species = 0;
  species_ = species;
  clearLines();
  if (fill_) lv_obj_delete(fill_);
  if (line_) lv_obj_delete(line_);
  fill_ = line_ = nullptr;
  drawnLen10_ = 0;
}

// Build (or rebuild) the lv_line(s) of one stroke, cut at inkLen10 of its length.
void PlateView::buildStroke(uint8_t index, uint32_t inkLen10, bool animate) {
  const herb_species_t& sp = herb_species[species_];
  const herb_stroke_t& st = sp.strokes[index];
  // Remove any previous lines of this stroke.
  bool existed = false;
  for (int i = 0; i < lineCount_; ++i) {
    if (lineStroke_[i] != index) continue;
    existed = true;
    lv_obj_delete(lines_[i]);
    lv_free(points_[i]);
    for (int j = i; j + 1 < lineCount_; ++j) {
      lines_[j] = lines_[j + 1];
      points_[j] = points_[j + 1];
      lineStroke_[j] = lineStroke_[j + 1];
      lineLen_[j] = lineLen_[j + 1];
    }
    --lineCount_;
    --i;
  }
  uint32_t left = inkLen10;
  for (uint8_t s = 0; s < st.n_sub && left > 0 && lineCount_ < kMaxLines; ++s) {
    const herb_subpath_t& sub = st.sub[s];
    lv_point_precise_t* pts = static_cast<lv_point_precise_t*>(lv_malloc(sizeof(lv_point_precise_t) * sub.n));
    if (!pts) return;
    uint16_t n = 0;
    float px = sub.pts[0], py = sub.pts[1];
    pts[n++] = {static_cast<lv_value_precise_t>(lroundf(px * kFrameW / HERB_PLATE_W10)),
                static_cast<lv_value_precise_t>(lroundf(py * kFrameH / HERB_PLATE_H10))};
    for (uint16_t k = 1; k < sub.n && left > 0; ++k) {
      float x = sub.pts[2 * k], y = sub.pts[2 * k + 1];
      float seg = sqrtf((x - px) * (x - px) + (y - py) * (y - py));
      if (seg > left) {  // cut the last segment at the exact length
        float t = left / seg;
        x = px + (x - px) * t;
        y = py + (y - py) * t;
        left = 0;
      } else {
        left -= static_cast<uint32_t>(seg);
      }
      pts[n++] = {static_cast<lv_value_precise_t>(lroundf(x * kFrameW / HERB_PLATE_W10)),
                  static_cast<lv_value_precise_t>(lroundf(y * kFrameH / HERB_PLATE_H10))};
      px = x;
      py = y;
    }
    lv_obj_t* l = lv_line_create(frame_);
    lv_line_set_points(l, pts, n);
    // The line carries its own buffer; freeLinePoints() frees it when the
    // frame goes, however late that is (F21).
    lv_obj_set_user_data(l, pts);
    lv_obj_set_style_line_width(l, 3, 0);
    lv_obj_set_style_line_rounded(l, true, 0);
    lv_obj_set_style_line_color(l, lv_color_mix(blue(), paper(), lineOpa_), 0);
    lv_obj_set_pos(l, 0, 0);
    if (animate && !existed) {
      lv_obj_set_style_opa(l, LV_OPA_TRANSP, 0);
      lv_obj_fade_in(l, 600, 0);
    }
    lines_[lineCount_] = l;
    points_[lineCount_] = pts;
    lineStroke_[lineCount_] = index;
    lineLen_[lineCount_] = inkLen10;
    ++lineCount_;
  }
}

void PlateView::setProgress(uint16_t permille, bool animate) {
  const herb_species_t& sp = herb_species[species_];
  if (permille > 1000) permille = 1000;
  const uint32_t target = static_cast<uint32_t>((static_cast<uint64_t>(sp.len10) * permille) / 1000u);
  if (target < drawnLen10_) clearLines(), drawnLen10_ = 0;
  // Walk strokes; rebuild only those whose drawn length changes.
  uint32_t before = 0;
  for (uint8_t i = 0; i < sp.n_strokes; ++i) {
    const uint32_t len = sp.strokes[i].len10;
    const uint32_t was = drawnLen10_ > before ? (drawnLen10_ - before < len ? drawnLen10_ - before : len) : 0;
    const uint32_t now = target > before ? (target - before < len ? target - before : len) : 0;
    if (now != was && now > 0) buildStroke(i, now, animate);
    before += len;
  }
  drawnLen10_ = target;
}

static void slideFill(lv_obj_t* fill, const herb_mask_t& m, uint32_t delayMs) {
  // From (-3, -2) to the mask's own off-register place (build-notes "Motion").
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, fill);  // deleted with the image, so never outlives it
  lv_anim_set_values(&a, m.x - 3, m.x);
  lv_anim_set_duration(&a, 300);
  lv_anim_set_delay(&a, delayMs);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_set_early_apply(&a, true);
  lv_anim_set_exec_cb(&a, [](void* o, int32_t v) { lv_obj_set_x(static_cast<lv_obj_t*>(o), v); });
  lv_anim_set_start_cb(&a, [](lv_anim_t* an) {
    lv_obj_remove_flag(static_cast<lv_obj_t*>(an->var), LV_OBJ_FLAG_HIDDEN);
  });
  lv_anim_start(&a);
  lv_anim_t b = a;
  lv_anim_set_values(&b, m.y - 2, m.y);
  lv_anim_set_exec_cb(&b, [](void* o, int32_t v) { lv_obj_set_y(static_cast<lv_obj_t*>(o), v); });
  lv_anim_start(&b);
}

void PlateView::setPressed(lv_color_t line, lv_color_t fill, bool animateFill) {
  clearLines();
  if (fill_) lv_obj_delete(fill_);
  if (line_) lv_obj_delete(line_);
  const herb_plate_images_t& im = herb_plate_images[species_];
  fill_ = maskImage(frame_, im.l_fill, fill);
  line_ = maskImage(frame_, im.l_line, line);
  lv_obj_move_background(fill_);
  if (animateFill) slideFill(fill_, im.l_fill, 0);
  drawnLen10_ = herb_species[species_].len10;
}

void PlateView::replayPress(uint32_t delayMs) {
  if (!fill_) return;
  lv_anim_delete(fill_, nullptr);
  lv_obj_add_flag(fill_, LV_OBJ_FLAG_HIDDEN);
  slideFill(fill_, herb_plate_images[species_].l_fill, delayMs);
}

void PlateView::growIn(int32_t from, uint32_t ms) {
  const herb_plate_images_t& im = herb_plate_images[species_];
  const struct {
    lv_obj_t* img;
    const herb_mask_t& m;
  } parts[2] = {{fill_, im.l_fill}, {line_, im.l_line}};
  for (const auto& p : parts) {
    lv_obj_t* img = p.img;
    if (!img) continue;
    // Pivot at the frame centre, in the image's own coordinates (from the
    // asset: the object's coords are not laid out yet).
    lv_image_set_pivot(img, kFrameW / 2 - p.m.x, kFrameH / 2 - p.m.y);
    lv_image_set_scale(img, static_cast<uint32_t>(from));
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, img);  // deleted with the image, so never outlives it
    lv_anim_set_values(&a, from, 256);
    lv_anim_set_duration(&a, ms);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&a, [](void* o, int32_t v) {
      lv_image_set_scale(static_cast<lv_obj_t*>(o), static_cast<uint32_t>(v));
    });
    lv_anim_start(&a);
  }
}

// Paused and the questions fade the drawing. An opacity on the frame would
// blend each line piece on its own, and the overlapping round joins would
// come out darker; a layer for the whole plate is too big (F31). So the
// lines are recoloured to blue mixed into paper, which looks the same.
static void inkLines(lv_obj_t* frame, lv_opa_t opa) {
  const lv_color_t c = lv_color_mix(blue(), paper(), opa);
  const uint32_t n = lv_obj_get_child_count(frame);
  for (uint32_t i = 0; i < n; ++i) {
    lv_obj_t* ch = lv_obj_get_child(frame, static_cast<int32_t>(i));
    if (lv_obj_check_type(ch, &lv_line_class)) lv_obj_set_style_line_color(ch, c, 0);
  }
}

PlateView::~PlateView() {
  // frame_ and its lines belong to the screen and are deleted with it, maybe
  // later (lv_obj_delete_async). The point buffers go with the frame, in
  // freeLinePoints(), so nothing is freed here (F21).
}

void PlateView::fadeTo(lv_opa_t opa, uint32_t ms) {
  lv_anim_delete(frame_, nullptr);
  const lv_opa_t from = lineOpa_;
  lineOpa_ = opa;
  if (ms == 0 || from == opa) {
    inkLines(frame_, opa);
    return;
  }
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, frame_);  // the anim goes with the frame
  lv_anim_set_values(&a, from, opa);
  lv_anim_set_duration(&a, ms);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  lv_anim_set_exec_cb(&a, [](void* o, int32_t v) { inkLines(static_cast<lv_obj_t*>(o), static_cast<lv_opa_t>(v)); });
  lv_anim_start(&a);
}

lv_obj_t* plateThumb(lv_obj_t* parent, uint8_t species, ThumbSize size, int x, int y, lv_color_t ink,
                     bool finished, lv_color_t fillInk) {
  if (species >= HERB_SPECIES_COUNT) species = 0;
  const herb_plate_images_t& im = herb_plate_images[species];
  int w, h;
  const herb_mask_t *line, *fill;
  switch (size) {
    case ThumbSize::Folio: w = 52, h = 68, line = &im.f_line, fill = &im.f_fill; break;
    case ThumbSize::Day: w = 40, h = 52, line = &im.d_line, fill = &im.d_fill; break;
    default: w = 36, h = 47, line = &im.s_line, fill = &im.s_fill; break;
  }
  lv_obj_t* f = lv_obj_create(parent);
  lv_obj_remove_style_all(f);
  lv_obj_set_pos(f, x, y);
  lv_obj_set_size(f, w, h);
  lv_obj_remove_flag(f, LV_OBJ_FLAG_CLICKABLE);
  if (finished) {
    maskImage(f, *fill, fillInk);
    maskImage(f, *line, ink);
  }
  return f;
}

static void drawPartial(lv_event_t* e) {
  lv_obj_t* o = static_cast<lv_obj_t*>(lv_event_get_current_target(e));
  const uintptr_t ud = reinterpret_cast<uintptr_t>(lv_obj_get_user_data(o));
  const uint8_t sp = static_cast<uint8_t>(ud >> 16);
  const uint32_t permille = ud & 0xFFFF;
  if (sp >= HERB_SPECIES_COUNT) return;
  const herb_species_t& s = herb_species[sp];
  lv_area_t c;
  lv_obj_get_coords(o, &c);
  const float sx = static_cast<float>(lv_area_get_width(&c)) / HERB_PLATE_W10;
  const float sy = static_cast<float>(lv_area_get_height(&c)) / HERB_PLATE_H10;
  lv_draw_line_dsc_t d;
  lv_draw_line_dsc_init(&d);
  d.color = blue();
  d.width = 1;
  d.round_start = 1;
  d.round_end = 1;
  float left = static_cast<float>(static_cast<uint64_t>(s.len10) * (permille > 1000 ? 1000 : permille) / 1000u);
  lv_layer_t* layer = lv_event_get_layer(e);
  if (permille == 0) {
    // A 0-minute session (recovered after a power loss): the seed dot at
    // plate point (50, 124), as on Ready (UI ruling on PR 26).
    lv_draw_rect_dsc_t r;
    lv_draw_rect_dsc_init(&r);
    r.radius = LV_RADIUS_CIRCLE;
    r.bg_color = blue();
    r.bg_opa = LV_OPA_COVER;
    const int32_t cx = c.x1 + static_cast<int32_t>(HERB_PLATE_W10 / 2 * sx);
    const int32_t cy = c.y1 + static_cast<int32_t>(HERB_PLATE_H10 * 124 / 130 * sy);
    lv_area_t a = {cx - 1, cy - 1, cx + 1, cy + 1};
    lv_draw_rect(layer, &r, &a);
    return;
  }
  for (uint8_t k = 0; k < s.n_strokes && left > 0; ++k) {
    const herb_stroke_t& st = s.strokes[k];
    for (uint8_t q = 0; q < st.n_sub && left > 0; ++q) {
      const herb_subpath_t& sub = st.sub[q];
      float px = sub.pts[0], py = sub.pts[1];
      for (uint16_t i = 1; i < sub.n && left > 0; ++i) {
        float x = sub.pts[2 * i], y = sub.pts[2 * i + 1];
        const float seg = sqrtf((x - px) * (x - px) + (y - py) * (y - py));
        if (seg > left) {
          const float t = left / seg;
          x = px + (x - px) * t;
          y = py + (y - py) * t;
          left = 0;
        } else {
          left -= seg;
        }
        d.p1.x = c.x1 + px * sx;
        d.p1.y = c.y1 + py * sy;
        d.p2.x = c.x1 + x * sx;
        d.p2.y = c.y1 + y * sy;
        lv_draw_line(layer, &d);
        px = x;
        py = y;
      }
    }
  }
}

lv_obj_t* partialThumb(lv_obj_t* parent, uint8_t species, uint16_t permille, int x, int y, int w, int h) {
  lv_obj_t* f = lv_obj_create(parent);
  lv_obj_remove_style_all(f);
  lv_obj_set_pos(f, x, y);
  lv_obj_set_size(f, w, h);
  lv_obj_remove_flag(f, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_user_data(f, reinterpret_cast<void*>((static_cast<uintptr_t>(species) << 16) | permille));
  lv_obj_add_event_cb(f, drawPartial, LV_EVENT_DRAW_MAIN, nullptr);
  return f;
}

}  // namespace ui

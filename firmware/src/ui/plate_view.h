// A botanical plate on screen (docs/ui/assets.md "Drawing a plate during focus").
//  - Drawing: only the strokes drawn so far, as blue lv_lines that grow by ink
//    length with focus progress; each new piece fades in over 600 ms. Nothing
//    marks the strokes still to come (critique: no dotted outline).
//  - Pressed: line mask over the fill mask, in the screen's inks.
#pragma once
#include <stdint.h>

#include "lvgl.h"
#include "assets/herb_species.h"

namespace ui {

class PlateView {
 public:
  // Large plate, 124x161 frame at (x, y).
  PlateView(lv_obj_t* parent, int x, int y);
  ~PlateView();
  PlateView(const PlateView&) = delete;
  PlateView& operator=(const PlateView&) = delete;

  void setSpecies(uint8_t species);
  // 0..1000 of the drawing done. Only the strokes that changed are rebuilt.
  void setProgress(uint16_t permille, bool animate);
  // Finished plate: line mask in `line`, fill mask in `fill` under it.
  // animateFill slides the fill from (-3, -2) to its place, 300 ms ease out.
  void setPressed(lv_color_t line, lv_color_t fill, bool animateFill);
  // The press again, for a break that began unseen: fill hidden, then the same slide.
  void replayPress(uint32_t delayMs);
  // The drawn lines to `opa` (Paused: 45%) over ms (0 = at once), as ink mixed into paper.
  void fadeTo(lv_opa_t opa, uint32_t ms);
  lv_obj_t* frame() const { return frame_; }
  int lineCount() const { return lineCount_; }
  // Pressed plate only: grow both mask images from `from` to 256 (100%)
  // around the plate's centre. Each image is scaled as it is drawn, so no
  // layer the size of the plate is needed (review F31).
  void growIn(int32_t from, uint32_t ms);

 private:
  void clearLines();
  void buildStroke(uint8_t index, uint32_t inkLen10, bool animate);

  lv_obj_t* frame_;
  lv_obj_t* fill_ = nullptr;
  lv_obj_t* line_ = nullptr;
  uint8_t species_ = 0;
  uint32_t drawnLen10_ = 0;
  lv_opa_t lineOpa_ = LV_OPA_COVER;
  // One line per sub-path; the asset generator reports the largest plate (F32).
  static constexpr int kMaxLines = HERB_MAX_SUBPATHS;
  lv_obj_t* lines_[kMaxLines] = {};
  lv_point_precise_t* points_[kMaxLines] = {};
  uint8_t lineStroke_[kMaxLines] = {};
  uint32_t lineLen_[kMaxLines] = {};
  int lineCount_ = 0;
};

// Small finished plate as masks only (folio cards, day cells, collection).
enum class ThumbSize : uint8_t { Folio, Day, Species };
lv_obj_t* plateThumb(lv_obj_t* parent, uint8_t species, ThumbSize size, int x, int y, lv_color_t ink,
                     bool finished, lv_color_t fill = lv_color_hex(0xFF6A2B));

// Small unfinished session: only the strokes it got, drawn straight from the
// stroke data in the frame's draw event (no line objects, no buffers), so a
// Today page full of unfinished sessions costs a few hundred bytes. w x h frame.
lv_obj_t* partialThumb(lv_obj_t* parent, uint8_t species, uint16_t permille, int x, int y, int w, int h);

}  // namespace ui

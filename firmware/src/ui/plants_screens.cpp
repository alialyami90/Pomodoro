// Plants (six pages, up to six cells each) and the Plant card.
// Layout: docs/ui/screens.md "Plants: common", "Plants: milestones", "Plant card";
// rules: docs/ui-spec.md "Plants and collecting".
#include <stdio.h>
#include <string.h>

#include "assets/herb_fonts.h"
#include "assets/herb_species.h"
#include "plant_text.h"
#include "plate_view.h"
#include "screens.h"
#include "theme.h"
#include "widgets.h"

namespace ui {

namespace {

// A found misprint: a 12 x 12 orange right triangle in the cell's top right
// corner, right angle in the corner (build-notes "Misprint mark"). Drawn in
// the cell's draw event, so it costs no object.
void drawMisprintCorner(lv_event_t* e) {
  lv_obj_t* o = static_cast<lv_obj_t*>(lv_event_get_current_target(e));
  lv_area_t a;
  lv_obj_get_coords(o, &a);
  lv_draw_triangle_dsc_t d;
  lv_draw_triangle_dsc_init(&d);
  d.bg_color = orange();
  d.bg_opa = LV_OPA_COVER;
  const lv_value_precise_t r = a.x2, t = a.y1 + 1;  // inside the 1 px border
  d.p[0] = {r - 12, t};
  d.p[1] = {r, t};
  d.p[2] = {r, t + 12};
  lv_draw_triangle(lv_event_get_layer(e), &d);
}

lv_obj_t* centredLabel(lv_obj_t* parent, const lv_font_t* f, int y, int w, const char* text) {
  lv_obj_t* l = label(parent, f, blue(), 0, y, text);
  lv_obj_set_width(l, w);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  return l;
}

}  // namespace

void Screens::showPlants(const PlantsModel& m) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::Plants);
  char title[24];
  snprintf(title, sizeof(title), "PLANTS %u/%u", m.found, static_cast<unsigned>(HERB_SPECIES_COUNT));
  navHeader(s, actions_, "\xE2\x80\xB9 timer", &Actions::onBackToReady, title, blue(), m.page, kPlantPages);
  label(s, F.mono10b, blue(), 12, 43, m.subtitle);
  for (uint8_t i = 0; i < m.count && i < 6; ++i) {
    const PlantsModel::Cell& c = m.cells[i];
    const int x = 12 + (i % 3) * 100, y = 60 + (i / 3) * 84;
    lv_obj_t* cell = box(s, x, y, 96, 80);
    lv_obj_remove_flag(cell, LV_OBJ_FLAG_SCROLLABLE);
    if (c.found) {
      lv_obj_set_style_border_width(cell, 1, 0);
      lv_obj_set_style_border_color(cell, blue(), 0);
      lv_obj_set_style_border_opa(cell, LV_OPA_COVER, 0);
      plateThumb(cell, c.species, ThumbSize::Species, 30 - 1, 5 - 1, blue(), true);
      char name[24];
      plantNameCaps(name, sizeof(name), c.species);
      centredLabel(cell, F.mono10b, 52 - 1, 94, name);
      char n[12];
      snprintf(n, sizeof(n), "\xC3\x97%u", c.grown);
      centredLabel(cell, F.mono10, 64 - 1, 94, n);
      if (c.misprint) lv_obj_add_event_cb(cell, drawMisprintCorner, LV_EVENT_DRAW_POST, nullptr);
      lv_obj_add_flag(cell, LV_OBJ_FLAG_CLICKABLE);
      bindTapIndex(cell, actions_, &Actions::onPlantCell, i);
    } else {
      // Not found yet: "?" and its hint, never a silhouette. The next
      // milestone also shows a bar and "63/100".
      dashedRect(cell, 0, 0, 96, 80, blue());
      const char* hint = herb_species[c.species < HERB_SPECIES_COUNT ? c.species : 0].rule_text;
      lv_obj_t* q = centredLabel(cell, &herb_font_fr_r_30, frauncesY(&herb_font_fr_r_30, 30, c.bar ? 7 : 28), 96, "?");
      (void)q;
      if (c.bar) {
        lv_obj_t* frame = box(cell, 17, 43, 62, 6);
        lv_obj_set_style_border_width(frame, 1, 0);
        lv_obj_set_style_border_color(frame, blue(), 0);
        lv_obj_set_style_border_opa(frame, LV_OPA_COVER, 0);
        const uint32_t now = c.barNow > c.barOf ? c.barOf : c.barNow;
        const int w = c.barOf ? static_cast<int>(now * 60 / c.barOf) : 0;
        if (w > 0) {
          lv_obj_t* f = box(cell, 18, 44, w, 4);
          lv_obj_set_style_bg_color(f, blue(), 0);
          lv_obj_set_style_bg_opa(f, LV_OPA_COVER, 0);
        }
        centredLabel(cell, F.mono10b, 52, 96, hint);
        char p[24];
        // Count reached but not grown yet: it grows in the next session (UI review of PR 29).
        if (now >= c.barOf) snprintf(p, sizeof(p), "NEXT SESSION");
        else snprintf(p, sizeof(p), "%lu/%lu", static_cast<unsigned long>(now), static_cast<unsigned long>(c.barOf));
        centredLabel(cell, F.mono10, 64, 96, p);
      } else {
        centredLabel(cell, F.mono10b, 64, 96, hint);
      }
    }
  }
  pagerDots(s, m.page, kPlantPages, blue());
  enableSwipe(s);
}

void Screens::showPlantCard(const PlantCardModel& m) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::PlantCard);
  navHeader(s, actions_, "\xE2\x80\xB9 plants", &Actions::onBackToPlants, m.title, blue(), 0, 0);
  plate_ = new PlateView(s, 16, 52);
  plate_->setSpecies(m.species);
  plate_->setPressed(blue(), orange(), false);
  char name[32];
  plantName(name, sizeof(name), m.species);
  fitLine(label(s, F.title22, blue(), 154, frauncesY(F.title22, 22, 49 + 0.55f), name), 154);
  fitLine(label(s, F.italic18, blue(), 154, frauncesY(F.italic18, 18, 76.1f + 0.9f),
                herb_species[m.species < HERB_SPECIES_COUNT ? m.species : 0].latin),
          154);
  lv_obj_t* r = box(s, 154, 102, 154, 1);
  lv_obj_set_style_bg_color(r, blue(), 0);
  lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
  char facts[4 * 40];
  int k = 0;
  for (uint8_t i = 0; i < m.factCount && i < 4; ++i)
    k += snprintf(facts + k, sizeof(facts) - k, "%s%s", i ? "\n" : "", m.facts[i]);
  lv_obj_t* l = label(s, F.mono10, blue(), 154, 108, facts);
  lv_obj_set_style_text_line_space(l, 16 - F.mono10->line_height, 0);
}

}  // namespace ui

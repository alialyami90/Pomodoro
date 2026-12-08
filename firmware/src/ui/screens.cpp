#include "screens.h"

#include <stdio.h>
#include <string.h>

#include "assets/herb_images.h"
#include "assets/herb_species.h"
#include "plate_view.h"
#include "plant_text.h"
#include "theme.h"
#include "widgets.h"

namespace ui {


Screens::Screens(Actions& a) : actions_(a) {}

Screens::~Screens() {
  delete plate_;
}

lv_obj_t* Screens::begin(lv_color_t ground, Kind k) {
  delete plate_;
  plate_ = nullptr;
  finish_ = nullptr;
  readyTime_ = nullptr;
  pausedNote_ = nullptr;
  breakHeader_ = nullptr;
  stamp_ = nullptr;
  for (lv_obj_t*& c : cards_) c = nullptr;
  cardCount_ = 0;
  digits_ = {};
  for (ValueRef& v : values_) v = {};
  for (lv_obj_t*& b : brightBoxes_) b = nullptr;
  tickCount_ = 0;
  ticksDone_ = 0xFF;
  lv_obj_t* old = screen_;
  screen_ = makeScreen(ground);
  lv_screen_load(screen_);
  // The old screen may still be handling the tap that got us here (F21).
  if (old) lv_obj_delete_async(old);
  kind_ = k;
  return screen_;
}

// A 5 x 5 orange dot: something is waiting (unseen summary, clock, save failed).
static lv_obj_t* orangeDot(lv_obj_t* parent, int x, int y) {
  lv_obj_t* dot = box(parent, x, y, 5, 5);
  lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(dot, orange(), 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
  lv_obj_remove_flag(dot, LV_OBJ_FLAG_CLICKABLE);
  return dot;
}

// Information header with the right label ending at the margin. Never clickable.
static Header infoHeader(lv_obj_t* s, const char* left, const char* right, lv_color_t ink) {
  Header h = header(s, left, right, ink);
  lv_obj_remove_flag(h.left, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(h.right, LV_OBJ_FLAG_CLICKABLE);
  return h;
}

// ---------------------------------------------------------------- Ready ----

void Screens::showReady(const ReadyModel& m) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::Ready);

  // Header: the date and the time of day; on the unset clock "CLOCK NOT SET" + dot and "--:--".
  Header h = infoHeader(s, m.clockUnset ? "CLOCK NOT SET" : m.date, m.time, blue());
  readyTime_ = h.right;
  if (m.clockUnset) {
    lv_obj_update_layout(h.left);
    orangeDot(s, lv_obj_get_x(h.left) + lv_obj_get_width(h.left) + 5, 14);
  }

  // The empty sheet: no plant is shown before it is grown, only the seed.
  dashedRect(s, 12, 36, 104, 112, blue());
  // Seed: plate point (50, 124) of the 60 x 78 frame at (34, 52).
  lv_obj_t* seed = orangeDot(s, 34 + 30 - 2, 52 + 74 - 2);
  lv_obj_set_style_bg_color(seed, blue(), 0);
  char no[16];
  snprintf(no, sizeof(no), "SESSION %u", m.sessionNo);
  lv_obj_t* sn = label(s, F.mono10b, blue(), 0, 130, no);
  lv_obj_update_layout(sn);
  lv_obj_set_x(sn, 12 + (104 - lv_obj_get_width(sn)) / 2);

  // Goal boxes under the sheet: width min(10, (104 - 3 (goal - 1)) / goal), 3 px apart.
  const int goal = m.goal ? m.goal : 8;
  int bw = (104 - 3 * (goal - 1)) / goal;
  if (bw > 10) bw = 10;
  if (bw < 2) bw = 2;
  for (int i = 0; i < goal; ++i) {
    lv_obj_t* b = box(s, 12 + i * (bw + 3), 152, bw, 14);
    lv_obj_set_style_border_width(b, bw >= 8 ? 2 : 1, 0);
    lv_obj_set_style_border_color(b, blue(), 0);
    lv_obj_set_style_border_opa(b, LV_OPA_COVER, 0);
    if (i < m.done) {
      lv_obj_set_style_bg_color(b, orange(), 0);
      lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    }
  }
  if (m.done >= goal) {
    // Goal met: a tiny stamp ring centred on the last box's bottom-right corner.
    lv_obj_t* ring = box(s, 12 + (goal - 1) * (bw + 3) + bw - 6, 161, 11, 11);
    lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(ring, 1, 0);
    lv_obj_set_style_border_color(ring, overprint(), 0);
    lv_obj_set_style_border_opa(ring, LV_OPA_COVER, 0);
  }
  char today[24];
  snprintf(today, sizeof(today), "%u OF %u TODAY", m.done, goal);
  label(s, F.mono10b, blue(), 12, 170, today);

  frText(s, F.italic24, 24, 1.0f, blue(), 128, 38, 180, "What will grow next?");
  int startY = 112;
  if (m.clockUnset) {
    // Sessions are kept, but only dated once the clock is set: offer the fix.
    lv_obj_t* set = pill(s, 128, 92, 167, "set clock to save \xE2\x80\xBA", blue(), paper(), false);
    bindTap(set, actions_, &Actions::onSetTimeByHand);
    startY = 134;
  } else {
    char sub[40];
    snprintf(sub, sizeof(sub), "%u min focus, then %u off.", m.focusMin, m.shortMin);
    label(s, F.mono10, blue(), 128, 92, sub);
  }

  lv_obj_t* start = lv_button_create(s);
  lv_obj_remove_style_all(start);
  lv_obj_set_pos(start, 128, startY);
  lv_obj_set_size(start, 180, 48);
  lv_obj_set_style_radius(start, 24, 0);
  lv_obj_set_style_bg_color(start, orange(), 0);
  lv_obj_set_style_bg_opa(start, LV_OPA_COVER, 0);
  addPressFeedback(start);
  lv_obj_t* sl = lv_label_create(start);
  lv_obj_set_style_text_font(sl, F.button20, 0);
  lv_obj_set_style_text_color(sl, overprint(), 0);
  lv_obj_set_style_text_color(sl, paper(), LV_STATE_PRESSED);
  lv_label_set_text(sl, "Start timer");
  lv_obj_center(sl);
  bindTap(start, actions_, &Actions::onStart);

  if (!m.clockUnset && m.toMilestone >= 1 && m.toMilestone <= 5) {
    char near[48];
    snprintf(near, sizeof(near), "%u session%s to something new.", m.toMilestone, m.toMilestone == 1 ? "" : "s");
    frText(s, F.body13, 13, 1.3f, blue(), 128, 166, 0, near);
  }

  // The button row: history, plants n/32, settings (the header is never a link).
  lv_obj_t* hist = pill(s, 12, 194, 94, "history", blue(), paper(), false);
  bindTap(hist, actions_, &Actions::onOpenHistory);
  if (m.newSummary) {
    lv_obj_t* hl = lv_obj_get_child(hist, 0);
    lv_obj_update_layout(hl);
    const int lw = lv_obj_get_width(hl);
    lv_obj_align(hl, LV_ALIGN_CENTER, -5, 0);
    orangeDot(hist, (94 + lw) / 2, 15);  // 5 px right of the label, centred on it
  }
  char plants[20];
  snprintf(plants, sizeof(plants), "plants %u/%u", m.found, static_cast<unsigned>(HERB_SPECIES_COUNT));
  lv_obj_t* pl = pill(s, 112, 194, 96, plants, blue(), paper(), false);
  bindTap(pl, actions_, &Actions::onOpenPlants);
  lv_obj_t* set = pill(s, 214, 194, 94, "settings", blue(), paper(), false);
  bindTap(set, actions_, &Actions::onOpenSettings);
  if (m.saveFailed) orangeDot(set, 295 - 214, 15);  // at (295, 209.5); the label stays centred
}

void Screens::setReadyTime(const char* time) {
  if (kind_ == Kind::Ready && readyTime_) {
    lv_label_set_text(readyTime_, time);
    lv_obj_align(readyTime_, LV_ALIGN_TOP_RIGHT, -kMarginX, kMarginTop);
  }
}

// ------------------------------------------- Focus, Paused, the questions ----

void Screens::buildPlate(lv_obj_t* s, lv_opa_t opa) {
  plate_ = new PlateView(s, 13, 43);
  plate_->setSpecies(focus_.species);
  plate_->setProgress(lastProgress_, false);
  plate_->fadeTo(opa, 0);
}

// Scale bar (build-notes "Scale bar"): 3 px ticks across the 160 px column,
// step 157 / (ticks - 1); under 4 px a tick stands for 2 minutes (then 3...).
// Every 5th tick is 10 px tall, the rest 6; done blue, the rest tint.
void Screens::buildScale(lv_obj_t* s, int bottom) {
  const uint8_t focusMin = focus_.focusMin > 90 ? 90 : (focus_.focusMin ? focus_.focusMin : 1);
  minutesPerTick_ = 1;
  for (;;) {
    tickCount_ = static_cast<uint8_t>((focusMin + minutesPerTick_ - 1) / minutesPerTick_);
    if (tickCount_ <= 1 || 157.0f / (tickCount_ - 1) >= 4.0f) break;
    ++minutesPerTick_;
  }
  const float step = tickCount_ > 1 ? 157.0f / (tickCount_ - 1) : 0.0f;
  for (uint8_t i = 0; i < tickCount_; ++i) {
    const int h = (i % 5) == 4 ? 10 : 6;
    lv_obj_t* t = box(s, 148 + static_cast<int>(i * step + 0.5f), bottom - h, 3, h);
    lv_obj_set_style_bg_color(t, tint(), 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    ticks_[i] = t;
  }
  ticksDone_ = 0xFF;
}

void Screens::setTicks(uint8_t minutesDone) {
  const uint8_t done = static_cast<uint8_t>(minutesDone / (minutesPerTick_ ? minutesPerTick_ : 1));
  if (done == ticksDone_) return;
  for (uint8_t i = 0; i < tickCount_; ++i) {
    const bool was = ticksDone_ != 0xFF && i < ticksDone_;
    const bool now = i < done;
    if (ticksDone_ != 0xFF && was == now) continue;
    lv_obj_set_style_bg_color(ticks_[i], now ? blue() : tint(), 0);
  }
  ticksDone_ = done;
}

// Paused fades the digits by recolouring both copies to their ink mixed into
// paper: the same picture as an opacity on the pair, without the layer that
// costs about 42 KB of LVGL heap per frame (review of PR 23).
static void inkDigits(lv_obj_t* box, lv_opa_t opa) {
  lv_obj_t* under = lv_obj_get_child(box, 0);
  lv_obj_t* top = lv_obj_get_child(box, 1);
  if (under) lv_obj_set_style_text_color(under, lv_color_mix(orange(), paper(), opa), 0);
  if (top) lv_obj_set_style_text_color(top, lv_color_mix(blue(), paper(), opa), 0);
}

static void fadeDigits(const Digits& d, lv_opa_t from, lv_opa_t to, uint32_t ms) {
  inkDigits(d.box, from);
  if (ms == 0 || from == to) return;
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, d.box);
  lv_anim_set_values(&a, from, to);
  lv_anim_set_duration(&a, ms);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
  lv_anim_set_exec_cb(&a, [](void* o, int32_t v) { inkDigits(static_cast<lv_obj_t*>(o), static_cast<lv_opa_t>(v)); });
  lv_anim_start(&a);
}

// The questions' second button sits under the finger that asked: taps are
// ignored for the first 400 ms, so a double tap or a bouncing touch cannot
// answer them unread (review of PR 23). The anim goes with the button.
static constexpr uint32_t kQuestionGuardMs = 400;
static void guardTaps(lv_obj_t* btn) {
  lv_obj_remove_flag(btn, LV_OBJ_FLAG_CLICKABLE);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, btn);
  lv_anim_set_values(&a, 0, 1);
  lv_anim_set_duration(&a, 1);
  lv_anim_set_delay(&a, kQuestionGuardMs);
  lv_anim_set_exec_cb(&a, [](void*, int32_t) {});
  lv_anim_set_completed_cb(&a, [](lv_anim_t* an) { lv_obj_add_flag(static_cast<lv_obj_t*>(an->var), LV_OBJ_FLAG_CLICKABLE); });
  lv_anim_start(&a);
}

static constexpr lv_opa_t kPausedOpa = 115;  // 45%
static constexpr lv_opa_t kFullOpa = LV_OPA_COVER;
static constexpr uint32_t kPauseFadeMs = 300;

void Screens::showFocus(const FocusModel& m, bool fadeIn) {
  const Fonts& F = fonts();
  if (m.species != focus_.species || m.sessionNo != focus_.sessionNo || m.focusMin != focus_.focusMin) {
    lastProgress_ = 0;
    lastMinutesDone_ = 0;
    lastCanFinish_ = false;
    lastRemaining_ = static_cast<uint32_t>(m.focusMin) * 60u;
  }
  focus_ = m;
  lv_obj_t* s = begin(paper(), Kind::Focus);
  char left[32];
  snprintf(left, sizeof(left), "FOCUS \xC2\xB7 SESSION %u", m.sessionNo);
  infoHeader(s, left, m.ends, blue());

  buildPlate(s, fadeIn ? kPausedOpa : kFullOpa);
  if (fadeIn) plate_->fadeTo(LV_OPA_COVER, kPauseFadeMs);

  // No name and no outline: the plant is named on the break.
  frText(s, F.italic18, 18, 1.05f, blue(), 148, 38, 160, "Something is growing.");
  label(s, F.mono10, blue(), 148, 79, "NAMED AT THE END");
  // At x 146 so the ink starts at 148 and "00:00" ends near 308 (UI review of PR 23).
  digits_ = digits(s, F.digits60, 60, blue(), orange(), 146, 98.8f, -2);
  fadeDigits(digits_, fadeIn ? kPausedOpa : kFullOpa, LV_OPA_COVER, fadeIn ? kPauseFadeMs : 0);
  buildScale(s, 172);

  lv_obj_t* pause = pill(s, 148, 178, 70, "pause", blue(), paper(), true);
  bindTap(pause, actions_, &Actions::onPause);
  finish_ = pill(s, 224, 178, 70, "finish", blue(), paper(), false);
  bindTap(finish_, actions_, &Actions::onFinishAsked);
  if (!lastCanFinish_) lv_obj_add_flag(finish_, LV_OBJ_FLAG_HIDDEN);
  focusTick(lastRemaining_, lastProgress_, lastMinutesDone_, lastCanFinish_);
}

void Screens::focusTick(uint32_t remainingSec, uint16_t progressPermille, uint8_t minutesDone, bool canFinish) {
  lastRemaining_ = remainingSec;
  lastMinutesDone_ = minutesDone;
  lastCanFinish_ = canFinish;
  if (kind_ != Kind::Focus) {
    lastProgress_ = progressPermille;
    return;
  }
  if (digits_.top) {
    char t[8];
    formatMinSec(t, sizeof(t), remainingSec);
    setDigits(digits_, t);
  }
  setTicks(minutesDone);
  if (plate_ && progressPermille != lastProgress_) plate_->setProgress(progressPermille, true);
  lastProgress_ = progressPermille;
  if (finish_) {
    if (canFinish) lv_obj_remove_flag(finish_, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(finish_, LV_OBJ_FLAG_HIDDEN);
  }
}

static void pausedHeader(lv_obj_t* s, const FocusModel& m) {
  char left[32];
  snprintf(left, sizeof(left), "PAUSED \xC2\xB7 SESSION %u", m.sessionNo);
  infoHeader(s, left, m.date, blue());
}

void Screens::showPaused(uint8_t stopsInMin, bool fade) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::Paused);
  pausedHeader(s, focus_);
  buildPlate(s, fade ? kFullOpa : kPausedOpa);
  if (fade) plate_->fadeTo(kPausedOpa, kPauseFadeMs);
  frText(s, F.italic18, 18, 1.05f, blue(), 148, 38, 160, "Paused");
  pausedNote_ = label(s, F.mono10, blue(), 148, 60, "");
  pausedTick(stopsInMin);
  digits_ = digits(s, F.digits60, 60, blue(), orange(), 146, 79.9f, -2);
  char t[8];
  formatMinSec(t, sizeof(t), lastRemaining_);
  setDigits(digits_, t);
  fadeDigits(digits_, fade ? kFullOpa : kPausedOpa, kPausedOpa, fade ? kPauseFadeMs : 0);
  buildScale(s, 153);
  setTicks(lastMinutesDone_);
  lv_obj_t* res = pill(s, 148, 178, 77, "resume", blue(), paper(), true);
  bindTap(res, actions_, &Actions::onResume);
  lv_obj_t* stop = pill(s, 231, 178, 63, "stop", blue(), paper(), false);
  bindTap(stop, actions_, &Actions::onStopAsked);  // a plain tap, then a question
}

void Screens::pausedTick(uint8_t stopsInMin) {
  if (kind_ != Kind::Paused || !pausedNote_) return;
  char note[40];
  snprintf(note, sizeof(note), "STOPS IN %u MIN IF LEFT", stopsInMin);
  lv_label_set_text(pausedNote_, note);
}

void Screens::showStopQuestion(uint8_t minutesIn) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::StopQuestion);
  pausedHeader(s, focus_);
  buildPlate(s, kPausedOpa);
  frText(s, F.title22, 22, 1.05f, blue(), 148, 40, 160, "Stop this session?");
  char msg[80];
  if (minutesIn == 0) snprintf(msg, sizeof(msg), "Under a minute in. It stays on today's page but won't count.");
  else snprintf(msg, sizeof(msg), "%u minute%s in. It stays on today's page but won't count.", minutesIn,
                minutesIn == 1 ? "" : "s");
  frText(s, F.body14, 14, 1.35f, blue(), 148, 92.2f, 160, msg);
  lv_obj_t* keep = pill(s, 148, 155, 160, "keep going", blue(), paper(), true);
  bindTap(keep, actions_, &Actions::onKeepGoing);
  lv_obj_t* stop = pill(s, 148, 197, 160, "stop", blue(), paper(), false);
  bindTap(stop, actions_, &Actions::onStopNow);
  guardTaps(keep);
  guardTaps(stop);
}

void Screens::showFinishEarly(uint8_t minutesLeft) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::FinishEarly);
  char left[32];
  snprintf(left, sizeof(left), "FOCUS \xC2\xB7 SESSION %u", focus_.sessionNo);
  infoHeader(s, left, focus_.ends, blue());
  buildPlate(s, LV_OPA_50);
  frText(s, F.title22, 22, 1.05f, blue(), 148, 40, 160, "Finish early?");
  char msg[48];
  snprintf(msg, sizeof(msg), "%u minute%s left. It still counts.", minutesLeft, minutesLeft == 1 ? "" : "s");
  frText(s, F.body14, 14, 1.35f, blue(), 148, 69.1f, 160, msg);
  lv_obj_t* keep = pill(s, 148, 136, 160, "keep going", blue(), paper(), true);
  bindTap(keep, actions_, &Actions::onKeepGoing);
  lv_obj_t* now = pill(s, 148, 178, 160, "finish now", blue(), paper(), false);
  bindTap(now, actions_, &Actions::onFinishNow);
  guardTaps(keep);
  guardTaps(now);
}

// --------------------------------------------------------------- Breaks ----

// The paw print (build-notes "Misprint mark and paw print"): five orange
// ovals in a 20 x 20 box turned 18 degrees.
static void pawPrint(lv_obj_t* parent, int x, int y) {
  lv_obj_t* p = box(parent, x, y, 20, 20);
  lv_obj_set_style_transform_pivot_x(p, 10, 0);
  lv_obj_set_style_transform_pivot_y(p, 10, 0);
  lv_obj_set_style_transform_rotation(p, 180, 0);
  struct Oval {
    float cx, cy, rx, ry;
  };
  static const Oval kParts[] = {{10, 14, 5, 4}, {3.5f, 8.5f, 2, 2.6f}, {7.5f, 4.5f, 2, 2.6f},
                                {12.5f, 4.5f, 2, 2.6f}, {16.5f, 8.5f, 2, 2.6f}};
  for (const Oval& o : kParts) {
    const int w = static_cast<int>(2 * o.rx + 0.5f), h = static_cast<int>(2 * o.ry + 0.5f);
    lv_obj_t* d = box(p, static_cast<int>(o.cx - o.rx + 0.5f), static_cast<int>(o.cy - o.ry + 0.5f), w, h);
    lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(d, orange(), 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
  }
}

// Stamp drop: scale 130% -> 100% with overshoot, 250 ms, once the fill has landed.
void Screens::dropStamp(lv_obj_t* stamp, uint32_t delayMs) {
  lv_anim_delete(stamp, nullptr);
  lv_obj_add_flag(stamp, LV_OBJ_FLAG_HIDDEN);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, stamp);
  lv_anim_set_values(&a, 333, 256);
  lv_anim_set_delay(&a, delayMs);
  lv_anim_set_duration(&a, 250);
  lv_anim_set_path_cb(&a, lv_anim_path_overshoot);
  lv_anim_set_exec_cb(&a, [](void* o, int32_t v) {
    lv_obj_set_style_transform_scale(static_cast<lv_obj_t*>(o), v, 0);
  });
  lv_anim_set_start_cb(&a, [](lv_anim_t* an) {
    lv_obj_remove_flag(static_cast<lv_obj_t*>(an->var), LV_OBJ_FLAG_HIDDEN);
  });
  lv_anim_start(&a);
}

// Long break cards: slide up 12 px and fade in, 80 ms apart, 250 ms each.
static void cardIn(lv_obj_t* card, int y, uint32_t delayMs) {
  lv_obj_set_style_opa(card, LV_OPA_TRANSP, 0);
  lv_obj_set_y(card, y + 12);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, card);
  lv_anim_set_values(&a, 0, 256);
  lv_anim_set_delay(&a, delayMs);
  lv_anim_set_duration(&a, 250);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_set_exec_cb(&a, [](void* o, int32_t v) {
    lv_obj_t* c = static_cast<lv_obj_t*>(o);
    lv_obj_set_style_opa(c, static_cast<lv_opa_t>(v > 255 ? 255 : v), 0);
    lv_obj_set_style_translate_y(c, 12 - 12 * v / 256, 0);
  });
  lv_obj_set_y(card, y);
  lv_obj_set_style_translate_y(card, 12, 0);
  lv_anim_start(&a);
}

void Screens::showBreak(const BreakModel& m) {
  const Fonts& F = fonts();
  breakOver_ = false;
  char t[8];
  formatMinSec(t, sizeof(t), static_cast<uint32_t>(m.minutes) * 60u);
  char name[32];
  plantName(name, sizeof(name), m.species);
  if (!m.isLong) {
    lv_obj_t* s = begin(blue(), Kind::Break);
    plate_ = new PlateView(s, 16, 39);
    plate_->setSpecies(m.species);
    // Paper lines and orange fill; a misprint swaps them (orange lines, paper fill).
    plate_->setPressed(m.misprint ? orange() : paper(), m.misprint ? paper() : orange(), m.animatePress);

    // Stamp: 64 px orange ring, rotated -14 degrees, with number, time and date.
    stamp_ = box(s, 86, 156, 64, 64);
    lv_obj_set_style_radius(stamp_, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(stamp_, 2, 0);
    lv_obj_set_style_border_color(stamp_, orange(), 0);
    lv_obj_set_style_border_opa(stamp_, LV_OPA_COVER, 0);
    lv_obj_set_style_transform_pivot_x(stamp_, 32, 0);
    lv_obj_set_style_transform_pivot_y(stamp_, 32, 0);
    lv_obj_set_style_transform_rotation(stamp_, -140, 0);
    char st[40];
    snprintf(st, sizeof(st), "NO. %u\n%s\n%s", m.sessionNo, m.stampTime, m.stampDate);
    lv_obj_t* sl = lv_label_create(stamp_);
    lv_obj_set_style_text_font(sl, F.mono10b, 0);
    lv_obj_set_style_text_color(sl, orange(), 0);
    lv_obj_set_style_text_align(sl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_line_space(sl, -1, 0);
    lv_label_set_text(sl, st);
    lv_obj_center(sl);
    if (m.paw) pawPrint(s, 86 + 64 - 24, 156 - 22);
    if (m.animatePress) dropStamp(stamp_, 300);

    // The plant is named here (Ready and Focus never name it).
    fitLine(label(s, F.title22, paper(), 154, frauncesY(F.title22, 22, 18 + 0.55f), name), 154);
    label(s, F.mono10b, paper(), 154, 45, "SESSION DONE");
    char msg[64];
    const char* w = numberWord(m.minutes);
    if (w) snprintf(msg, sizeof(msg), "%s-minute break. Look out a window.", w);
    else snprintf(msg, sizeof(msg), "%u-minute break. Look out a window.", m.minutes);
    frText(s, F.body14, 14, 1.35f, paper(), 154, 66.1f, 154, msg);
    digits_ = digits(s, F.digits40, 40, paper(), orange(), 154, 109.9f, -1);
    setDigits(digits_, t);
    lv_obj_t* skip = pill(s, 154, 194, 120, "skip break \xE2\x86\x92", paper(), blue(), false);
    bindTap(skip, actions_, &Actions::onSkipBreak);
    return;
  }

  lv_obj_t* s = begin(orange(), Kind::Break);
  frText(s, F.title34, 34, 1.0f, overprint(), 12, 10, 0, "Long break.");
  const char* w = numberWord(m.sessionsDone);
  char msg[64];
  if (w) snprintf(msg, sizeof(msg), "%s session%s done. Go for a walk.", w, m.sessionsDone == 1 ? "" : "s");
  else snprintf(msg, sizeof(msg), "%u sessions done. Go for a walk.", m.sessionsDone);
  frText(s, F.body14, 14, 1.3f, overprint(), 12, 49, 0, msg);
  char caps[32], newLine[48];
  plantNameCaps(caps, sizeof(caps), m.species);
  snprintf(newLine, sizeof(newLine), "NEW: %s", caps);
  label(s, F.mono10b, overprint(), 12, 72, newLine);
  for (uint8_t i = 0; i < m.folioCount && i < 4; ++i) {
    const int x = 12 + i * 74;
    lv_obj_t* card = box(s, x, 92, 66, 92);
    lv_obj_set_style_bg_color(card, paper(), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    // A misprint on paper: orange lines, blue fill.
    const bool mis = m.folioMisprint[i];
    plateThumb(card, m.folio[i], ThumbSize::Folio, 7, 7, mis ? orange() : blue(), true, mis ? blue() : orange());
    char no[12];
    snprintf(no, sizeof(no), "NO. %u", m.folioNo[i]);
    lv_obj_t* nl = label(card, F.mono10b, blue(), 0, 75, no);
    lv_obj_update_layout(nl);
    lv_obj_set_x(nl, (66 - lv_obj_get_width(nl)) / 2);
    cards_[cardCount_++] = card;
    if (m.animatePress) cardIn(card, 92, 80u * i);
  }
  digits_ = digits(s, F.digits34, 34, overprint(), paper(), 12, 195.0f, -1);
  setDigits(digits_, t);
  lv_obj_t* skip = pill(s, 188, 194, 120, "skip break \xE2\x86\x92", overprint(), orange(), false);
  bindTap(skip, actions_, &Actions::onSkipBreak);
}

void Screens::replayPress() {
  if (kind_ != Kind::Break) return;
  if (plate_ && stamp_) {
    plate_->replayPress(150);
    dropStamp(stamp_, 450);
    return;
  }
  for (uint8_t i = 0; i < cardCount_; ++i) cardIn(cards_[i], 92, 80u * i);
}

void Screens::breakTick(uint32_t remainingSec) {
  char t[8];
  formatMinSec(t, sizeof(t), remainingSec);
  if (kind_ == Kind::NewPlant && breakHeader_ && !breakOver_) {
    char h[24];
    snprintf(h, sizeof(h), "BREAK %s", t);
    lv_label_set_text(breakHeader_, h);
    lv_obj_align(breakHeader_, LV_ALIGN_TOP_RIGHT, -kMarginX, kMarginTop);
    return;
  }
  if (kind_ != Kind::Break || !digits_.top) return;
  setDigits(digits_, t);
  // Last 10 seconds: digits pulse once a second.
  if (remainingSec > 0 && remainingSec <= 10) {
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, digits_.box);
    lv_anim_set_values(&a, LV_OPA_60, LV_OPA_COVER);
    lv_anim_set_duration(&a, 400);
    lv_anim_set_exec_cb(&a, [](void* o, int32_t v) {
      lv_obj_set_style_opa_layered(static_cast<lv_obj_t*>(o), static_cast<lv_opa_t>(v), 0);
    });
    lv_anim_start(&a);
  }
}

// ------------------------------------------------------------ New plant ----

void Screens::showNewPlant(const NewPlantModel& m, uint32_t breakLeftSec) {
  const Fonts& F = fonts();
  lv_obj_t* s = begin(paper(), Kind::NewPlant);
  breakOver_ = false;
  Header h = infoHeader(s, "NEW PLANT", "BREAK 00:00", blue());
  breakHeader_ = h.right;
  breakTick(breakLeftSec);
  // Flat orange ring behind the plate, sliding 6 px into place (no glow).
  lv_obj_t* ring = box(s, 27, 54, 104, 104);
  lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(ring, 2, 0);
  lv_obj_set_style_border_color(ring, orange(), 0);
  lv_obj_set_style_border_opa(ring, LV_OPA_COVER, 0);
  lv_obj_set_style_translate_y(ring, 6, 0);
  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, ring);
  lv_anim_set_values(&a, 6, 0);
  lv_anim_set_duration(&a, 400);
  lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
  lv_anim_set_exec_cb(&a, [](void* o, int32_t v) {
    lv_obj_set_style_translate_y(static_cast<lv_obj_t*>(o), v, 0);
  });
  lv_anim_start(&a);
  plate_ = new PlateView(s, 13, 43);
  plate_->setSpecies(m.species);
  plate_->setPressed(m.misprint ? orange() : blue(), m.misprint ? blue() : orange(), false);
  // Grow 90% -> 100% (build-notes motion table). The two mask images are
  // scaled one by one; a transform on the frame would need an 80 KB layer (F31).
  plate_->growIn(230, 400);

  const herb_species_t& sp = herb_species[m.species < HERB_SPECIES_COUNT ? m.species : 0];
  char name[32], how[48], found[32];
  plantName(name, sizeof(name), m.species);
  plantHow(how, sizeof(how), m.species);
  snprintf(found, sizeof(found), "%u OF %u PLANTS FOUND", m.found, static_cast<unsigned>(HERB_SPECIES_COUNT));
  fitLine(label(s, F.title22, blue(), 148, frauncesY(F.title22, 22, 38 + 0.55f), name), 160);
  lv_obj_t* latin = label(s, F.italic18, blue(), 148, frauncesY(F.italic18, 18, 65.1f + 0.9f), sp.latin);
  lv_obj_set_width(latin, 160);
  lv_label_set_long_mode(latin, LV_LABEL_LONG_DOT);
  fitLine(label(s, F.mono10b, blue(), 148, 89, how), 160);
  frText(s, F.body13, 13, 1.35f, blue(), 148, 107.9f, 160, plantNote(m.species));
  label(s, F.mono10, blue(), 148, 147, found);
  lv_obj_t* add = pill(s, 148, 174, 160, "add to collection", blue(), paper(), true);
  lv_obj_set_height(add, 40);
  lv_obj_set_style_radius(add, 20, 0);
  lv_obj_center(lv_obj_get_child(add, 0));
  bindTap(add, actions_, &Actions::onAddToCollection);
}

void Screens::newPlantBreakOver() {
  if (kind_ != Kind::NewPlant || !breakHeader_) return;
  breakOver_ = true;
  lv_label_set_text(breakHeader_, "BREAK OVER");
  lv_obj_align(breakHeader_, LV_ALIGN_TOP_RIGHT, -kMarginX, kMarginTop);
}

}  // namespace ui

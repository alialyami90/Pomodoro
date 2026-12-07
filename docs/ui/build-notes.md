# Herbarium UI: build notes for LVGL

How to turn the herbarium design into LVGL 9 screens. Read with:

- `docs/ui-spec.md`: what the screens are and how they behave (flow, gestures, edge cases, data).
- `docs/ui/screens.md`: the exact box, font and ink of every element on all 20 screens, with a 2x picture of each.
- `docs/ui/assets.md`: the generated plates, fonts and sounds, and how to use them.

The mockups in `docs/ui/mockups/` are the source of the pictures and tables. They started as the design canvas boards and carry the fixes listed at the end of this file.

## Tokens

```c
#define HERB_INK_PAPER     lv_color_hex(0xF6F1E6)  /* ground; never pure white */
#define HERB_INK_BLUE      lv_color_hex(0x2F52A0)  /* drawing, text, controls, short-break ground */
#define HERB_INK_ORANGE    lv_color_hex(0xFF6A2B)  /* finished things; long-break and year ground */
#define HERB_INK_OVERPRINT lv_color_hex(0x1E2F5C)  /* text on orange; strongest text */
#define HERB_INK_FAINT     lv_color_hex(0xC9C2B2)  /* ticks still to come, dividers; never text */
```

Expect one colour calibration pass on the real panel (milestone 4): only paper and faint should need to move.

Contrast rules (from the UI review): orange is never text below 28 px; faint is never text; nothing anyone must read is under 10 px. The stamp is the one place orange text is small, and it repeats what the screen says elsewhere.

## Grid

- Screen 320 x 240, landscape. Margins 12 px left and right, 10 px top.
- Header row: `mono_sb_10`, letter space 1 px, text at y 10, 13 px tall; a 1 px rule at y 27 across x 12 to 308 (the mockups draw 1.5 px, which the panel shows as 1 or 2; use 1 px, or 2 px if it looks thin on the device). Blue on paper screens, overprint on the year.
- Body starts at y 36 (y 34 on Focus-like screens). Plate column: 126 px wide from x 12. Text column: from x 148 to 308.
- Letter spacing in the tables is CSS (fractions of a px). LVGL takes whole pixels: round to nearest (0.6 → 1, 0.2 → 0, −1.8 → −2).

## Components

**Pill button.** Height 36, radius 18, padding 0 16 (0 14 in tight rows), label `mono_sb_12`.
Filled: bg blue, label paper. Outline: border 1.5 → 2 px blue (or the screen's ink), transparent bg, label in the same ink. Main action of a screen is filled; secondary is outline.
**Start drawing** is the only orange button: height 48, radius 24, bg orange, label `fr_sb_20` overprint.
Pressed state for every control: bg (or border and label) turns overprint for 120 ms (`LV_STATE_PRESSED` style + a 120 ms transition).

**Round stepper.** 38 x 38, radius 19. Minus: outline blue, glyph `fr_r_22` "−" blue. Plus: filled blue, glyph "+" paper. Holding repeats 4 steps per second (`LV_EVENT_LONG_PRESSED_REPEAT`, `lv_indev_set_long_press_repeat_time(indev, 250)`). The value sits between them in `fr_sb_22` overprint, unit in `mono_r_10`.

**Header link.** "‹ READY", "TUE 8 DEC ›", "SETTINGS ›", "‹ DAY", "‹ HERBARIUM", "CHANGE ›". Drawn as header text, but the touch area is at least 44 x 36: `lv_obj_set_ext_click_area(label, 12)` plus `LV_OBJ_FLAG_CLICKABLE`, or a transparent 44 x 36 parent. On Device settings the whole 38 px row is the target.

**Text from outside.** The Wi-Fi name and the time-zone label come from the phone setup and can hold characters the fonts lack (the fonts are Latin only). Before showing them, replace any glyph the font does not have with `?` (`lv_font_get_glyph_dsc` returns false) and cut to fit with `LV_LABEL_LONG_DOT`.

**Unseen dot.** 5 x 5 orange circle, 4 px right of "TUE 8 DEC ›", vertically centred on the text. Shown while a wrap-up is waiting.

**Pager dots.** Wrap-ups (5) only: 5 x 5 circles, 5 px apart, centred, bottom edge at y 235. Current page filled, others a 1 px ring, in the screen's text ink.

**Scale bar.** One 2 px wide tick per minute of the focus setting, every 4 px, bottoms aligned. Every 5th is 10 px tall, the rest 6. Done ticks blue, the rest faint. With long focus settings it would overflow the 160 px text column: if minutes × 4 > 160, use one tick per 2 minutes (and so on) so it fits; the 5th-tick rule then counts ticks.

**Timer digits (option B, pending Ali's pick).** Two labels with the same text and font: the offset copy at (+3, +2) in orange, drawn first; the main copy on top in the screen's ink (blue on paper, paper on the blue break, overprint on orange screens, where the copy is paper). Option A, if chosen: a single orange label (paper screens), and no offset copy. Fonts: Focus and Paused `fr_sb_60`, short break `fr_sb_40`, long break `fr_sb_34`, year total `fr_sb_60` (same two-label build).

**Paused.** The plate column and both timer labels at 45% opacity (about 2.1 : 1 on purpose: paused should look faded; the 60 px digits stay legible) (`lv_obj_set_style_opa(obj, 115, 0)`), faded over 300 ms.

**Stamp.** A 60 x 60 container (54 x 54 on Plate detail), radius `LV_RADIUS_CIRCLE`, 2 px orange border, transparent bg (paper bg on Plate detail), holding one centred label, `mono_sb_10` orange, line space −1, three lines: "NO. 4", "11:35", "8 DEC". Rotate the container: `lv_obj_set_style_transform_rotation(stamp, -140, 0)` with the pivot at its centre (`transform_pivot_x/y` = 30). LVGL draws a transformed object on a layer, so the text stays live; the layer is 60 x 60 and costs about 11 KB of RAM while shown. Its position is in the tables (centre of the box). The stamp is decoration: the plate number and time it repeats are shown in full on the Day page and Plate detail, so its small orange text is allowed. On Pressed it drops in: scale 130% → 100% with `lv_anim_path_overshoot`, 250 ms, after the fill has landed.

**Dashed frames.** LVGL borders cannot dash, but horizontal and vertical `lv_line`s can (`line_dash_width` 4, `line_dash_gap` 3, width 1). Draw empty goal cells and the Ready plate frame as four such lines. A plate frame with a sketch in it uses dash 1 / gap 2 (dotted).

**Month dots.** Each day: an orange filled circle of size s (s = 0 for no plates; otherwise 6 + 3 × level, level 1 to 4 by count quartile of the month) centred at (19, 20) in the 30 x 32 cell, and a 1.5 → 1 px blue ring of the same size 2 px right and 1.5 → 2 px up. A day with no plates shows only a 2 px blue dot.

**Week leaves.** `herb_img_leaf_fill` (orange on goal-met days, paper otherwise) under `herb_img_leaf_line` (blue), stacked upward with 1 px gaps; at most 8 per day, the count above is the real number.

**Goal boxes on Ready.** One per plate of the daily goal, 18 tall, 4 px apart, in a 166 px row from x 142: width = min(14, (166 − 4 × (goal − 1)) / goal), so 12 boxes still fit (10 px each). All boxes have a 1.5 → 2 px blue outline; finished plates are filled orange inside it. When the goal is met, the last box carries a tiny stamp ring.

## Plates

See `docs/ui/assets.md`. In short: dotted `todo` mask at 55%, blue strokes grow by length during focus (one step per minute, 600 ms fade), at Pressed swap to the `line` mask and slide the `fill` mask in. Check on the device that the swap from `lv_line`s to the mask does not visibly jump; if it does, keep the lines and only add the fill. On the blue break screen the same masks are recoloured paper (lines) and orange (fill).

Ready always shows `herb_img_ready_outline` (the focus flower, dotted) in its dashed frame. The species is picked at Start and only revealed as the drawing grows.

## Motion

| Moment | What moves | Duration and easing |
| --- | --- | --- |
| Focus tick (each minute) | newest stroke piece fades 0 → 100%; one scale tick turns blue | 600 ms, ease out |
| Pause / resume | plate and digits 100% ⇄ 45% | 300 ms, ease in-out |
| Pressed | screen cuts to blue; fill mask slides from (−3, −2) to its place; stamp drops in | fill 300 ms ease out, then stamp 250 ms overshoot; about 600 ms in all |
| New species | plate scales 90% → 100%; orange ring slides 6 px into place | 400 ms ease out |
| Break last 10 s | digits opacity 100 → 60 → 100 once a second | 1 s loop, ease in-out |
| Long break | four folio cards slide up 12 px and fade in, 80 ms apart | 250 ms each, ease out |
| Wrap-up open | cells or dots appear in order, 40 ms apart | 150 ms fade each |
| Page swipe | none: pages cut, like turning a printed page. Optional 120 ms fade. | |

Nothing moves during focus except the tick. No looping idle animations.

## Sound

Files: `herb_snd_press` (plate pressed), `herb_snd_chime_new` (new species), `herb_snd_bell` (break over, short or long), `herb_snd_page` (wrap-up shown, only when chime = full). Mono 16-bit, 22050 Hz, peak −3 dBFS, synthesised so there is no licence to track. Listen: `assets/ui/sounds/*.wav`.

Chime setting: **soft** (default) plays press, chime_new and bell at a low gain (start at 35%); **full** plays them louder (start at 70%) and adds page; **off** plays nothing. Tune both gains on the real speaker. Scale samples in software before I2S (PCM5101 has no volume register). Set the 70% level so the bell is clearly audible across a room with the book open; soft should be noticeable at a desk but never startling. Test inside the closed case: closing the book during focus keeps the timer, and the bell must still be heard (spec). If it is too quiet with the lid shut, raise gain only while the lid is closed.

The board's speaker is small: nothing below about 250 Hz will be heard, which is why the press thunk sits at 300 to 200 Hz.

## Changes from the design canvas

The canvas (https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH) is the concept; these files are the build reference. Changed after the UI review (https://claude.ai/artifact/9auCTHRicEy59uxad7qdS3):

1. Timer digits: ink + orange off-register copy (option B), pending Ali's choice.
2. Paused digits: Focus digits at 45%, not an outline.
3. Small orange text turned blue or overprint: week counts and "best", "/8", "+3", species rule tags.
4. Sketches sit after the empty goal boxes, so empty boxes always equal plates still to go; sketch time in full blue.
5. Header links have 44 x 36 hit areas.
6. Settings open by tapping "SETTINGS ›" in Ready's header, not by a long-press anywhere (a thumb on the lid while opening the book would trigger it). Ready drops "3 OF 8 TODAY" (the goal boxes say it).
7. Focus shows skip only in the last 5 minutes.
8. Break "skip break →" is a 36 px outline pill, not a text link.
9. Settings: both pages have "‹ READY" and "n OF 2"; chime is a value with a "change ›" pill that cycles soft → full → off; Device page has 38 px rows, steppers for brightness, a 36 px clock toggle and "CHANGE ›" rows for Wi-Fi and time zone (both open the phone setup).
10. Wrap-ups: "‹ READY" on the left, page name and range on the right, five pager dots. The year page got a header too.
11. Weeks start on Sunday (the spec's proposal); week stacks cap at 8 leaves.
12. Year: "PLATES PRESSED", not "plants drawn"; total in overprint with a paper offset copy.
13. New species: a thin orange ring behind the plate (stamp-like) instead of a tinted disc.
14. Readable text is at least 10 px (plate times, calendar numbers, Latin names, labels). Mono 9 px and 8 px are gone.
15. Font sizes rounded to the font set: welcome title 22 (was 21), sketch note 13 (was 12), plate detail name SemiBold Italic 22, year "most drawn" Italic 18.
16. Added with the firmware: Set the time (by-hand clock) and Ready's "CLOCK NOT SET ›" state.

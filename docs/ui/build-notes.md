# Herbarium UI: build notes for LVGL

How to turn the herbarium design into LVGL 9 screens. Read with:

- `docs/ui-spec.md`: what the screens are and how they behave (flow, gestures, edge cases, data).
- `docs/ui/screens.md`: the exact box, font and ink of every element on all 26 screens, with a 2x picture of each.
- `docs/ui/assets.md`: the generated plates, fonts and sounds, and how to use them.

The mockups in `docs/ui/mockups/` are the source of the pictures and tables. They started as the design canvas boards and carry the fixes listed at the end of this file.

## Tokens

```c
#define HERB_INK_PAPER     lv_color_hex(0xF6F1E6)  /* ground; never pure white */
#define HERB_INK_BLUE      lv_color_hex(0x2F52A0)  /* drawing, text, controls, short-break ground */
#define HERB_INK_ORANGE    lv_color_hex(0xFF6A2B)  /* finished things; long-break and year ground */
#define HERB_INK_OVERPRINT lv_color_hex(0x1E2F5C)  /* text on orange; strongest text */
#define HERB_INK_TINT      lv_color_hex(0x758AB9)  /* 65% screen of blue: minute ticks still to come (3.1:1 on paper) */
#define HERB_INK_FAINT     lv_color_hex(0xC9C2B2)  /* dividers, unlit brightness bars; never text */
```

Expect one colour calibration pass on the real panel (milestone 4): only paper, tint and faint should need to move.

Contrast rules (from the UI review): orange is never text below 28 px; faint is never text; nothing anyone must read is under 10 px. The stamp is the one place orange text is small, and it repeats what the screen says elsewhere.

## Grid

- Screen 320 x 240, landscape. Margins 12 px left and right, 10 px top.
- Information header (Ready, Focus, Paused, New plant, the questions): `mono_sb_10`, letter space 1 px, text at y 10, 13 px tall; a 1 px rule at y 27 across x 12 to 308 (the mockups draw 1.5 px, which the panel shows as 1 or 2; use 1 px, or 2 px if it looks thin on the device). Never clickable.
- Navigation header (History, Plants, Settings, Session detail, Set the time): 24 px header buttons at y 10, the title in `mono_sb_10` at y 15.5, right-aligned before the ‹ › buttons; rule at y 38. Blue on paper screens, overprint on the year.
- Body starts at y 36 under an information header (y 34 on Focus-like screens) and at y 45 to 47 under a navigation header. Plate column: 126 px wide from x 12. Text column: from x 148 to 308.
- Letter spacing in the tables is CSS (fractions of a px). LVGL takes whole pixels: round to nearest (0.6 → 1, 0.2 → 0, −1.8 → −2).

## Components

**The tap rule.** Header text is information only and never clickable. Everything clickable is drawn as a button: a pill with a plain label, at least 36 px tall, except the 24 px header buttons, whose touch area is grown to 44 x 36.

**Pill button.** Height 36, radius 18, padding 0 16 (0 14 in tight rows), label `mono_sb_12`.
Filled: bg blue, label paper. Outline: border 1.5 → 2 px blue (or the screen's ink), transparent bg, label in the same ink. Main action of a screen is filled; secondary is outline.
**Start timer** is the only orange button: height 48, radius 24, bg orange, label `fr_sb_20` overprint.
Pressed state for every control: bg (or border and label) turns overprint for 120 ms (`LV_STATE_PRESSED` style + a 120 ms transition).

**Header button.** "‹ timer", "‹ today", "‹ back", "‹" and "›": an outline pill 24 px tall, radius 12, 1.5 → 2 px border, label `mono_sb_12`, padding 0 10 (the arrows are 32 wide). `lv_obj_set_ext_click_area(btn, 6)` grows the touch area to at least 44 x 36. Page arrows are 32 wide and 12 px apart (‹ at x 232, › at x 276), so `lv_obj_set_ext_click_area(btn, 6)` gives each a 44 x 36 area with no overlap; titles are right-aligned to end at x 226. The ‹ › pair turns pages exactly like a swipe; on the first page ‹ is drawn at 40% opacity and does nothing (same for › on the last).

**Ready's button row.** Three outline pills, 36 tall, at y 194, x 12 to 308 with 6 px gaps (each about 94 wide, padding 0 4): "history", "plants 11/32" (found / total), "settings". The unseen dot sits 5 px right of "history" inside the pill.

**Round stepper.** 36 x 36, radius 18. Minus: outline blue, glyph `fr_r_22` "−" blue. Plus: filled blue, glyph "+" paper. Holding repeats 4 steps per second (`LV_EVENT_LONG_PRESSED_REPEAT`, `lv_indev_set_long_press_repeat_time(indev, 250)`). The value sits between them in `fr_sb_22` overprint, unit in `mono_r_10`.

**Device rows.** 38 px rows; the Wi-Fi and time-zone "change" pills, the 12 H / 24 H toggle, the brightness steppers and the erase "hold 3 s" pill are all 36 tall. The erase pill fills with overprint left to right while held and erases at 3 s.

**Text from outside.** The Wi-Fi name and the time-zone label come from the phone setup and can hold characters the fonts lack (the fonts are Latin only). Before showing them, replace any glyph the font does not have with `?` (`lv_font_get_glyph_dsc` returns false) and cut to fit with `LV_LABEL_LONG_DOT`.

**Unseen dot.** 5 x 5 orange circle, 5 px right of the "history" label inside its button, vertically centred on the text. Shown while a History summary is waiting. On Ready (clock not set) a dot of the same look follows "CLOCK NOT SET" in the header: that one is the clock warning, not the unseen-summary dot, which stays on "history".

**Pager dots.** History (4) and Plants (6) only, not Settings: 5 x 5 circles, 5 px apart, centred, bottom edge at y 235. Current page filled, others a 1 px ring, in the screen's text ink.

**Scale bar.** One 3 px wide tick per minute of the focus setting, spread across the full 160 px text column (first at x 148, last ending at x 308, step = 157 / (ticks − 1)), bottoms aligned. Every 5th is 10 px tall, the rest 6. Done ticks blue, the rest tint (not faint: faint was 1.6 : 1). With long focus settings, if the step would fall under 4 px, use one tick per 2 minutes (and so on); the 5th-tick rule then counts ticks.

**Timer digits (option B, chosen by Ali on 2026-12-08).** Two labels with the same text and font: the offset copy at (+3, +2) in orange, drawn first; the main copy on top in the screen's ink (blue on paper, paper on the blue break, overprint on orange screens, where the copy is paper). Fonts: Focus, Paused and Finish early `fr_sb_60`, short break `fr_sb_40`, long break `fr_sb_34`, year total `fr_sb_60` (same two-label build). On Focus and Paused the `fr_sb_60` label sits at x 146, so the ink starts at x 148 (the font has a 2 px left bearing). The widest string, "00:00", ends at about x 308, with its orange copy at about x 311. That small overhang into the right margin is allowed.

**Paused.** The plate column and both timer labels at 45% opacity (about 2.1 : 1 on purpose: paused should look faded; the 60 px digits stay legible) (`lv_obj_set_style_opa(obj, 115, 0)`), faded over 300 ms.

**Stamp.** A 60 x 60 container (54 x 54 on Session detail), radius `LV_RADIUS_CIRCLE`, 2 px orange border, transparent bg (paper bg on Session detail), holding one centred label, `mono_sb_10` orange, line space −1, three lines: "NO. 4", "11:35", "8 DEC". Rotate the container: `lv_obj_set_style_transform_rotation(stamp, -140, 0)` with the pivot at its centre (`transform_pivot_x/y` = 30). LVGL draws a transformed object on a layer, so the text stays live; the layer is 60 x 60 and costs about 11 KB of RAM while shown. Its position is in the tables (centre of the box). The stamp is decoration: the session number and time it repeats are shown in full on the Today page and Session detail, so its small orange text is allowed. On the break it drops in: scale 130% → 100% with `lv_anim_path_overshoot`, 250 ms, after the fill has landed.

**Dashed frames.** LVGL borders cannot dash, but horizontal and vertical `lv_line`s can (`line_dash_width` 4, `line_dash_gap` 3, width 1). Draw empty goal cells and Ready's 104 x 112 sheet as four such lines. A cell holding an unfinished session uses dash 1 / gap 2 (dotted).

**Seed.** Ready's sheet holds one blue dot, 10 px across in plate units (about 5 px on screen), at plate point (50, 124): where every stem starts. Focus starts its first stroke from the same point.

**Month dots.** Each day: an orange filled circle of size s (s = 0 for no plates; otherwise 6 + 3 × level, level 1 to 4 by count quartile of the month) centred at (19, 17) in the 30 x 28 cell, and a 1.5 → 1 px blue ring of the same size 2 px right and 1.5 → 2 px up. A day with no plates shows only a 2 px blue dot.

**Week leaves.** `herb_img_leaf_fill` (orange for every finished session, on every day, goal met or not) under `herb_img_leaf_line` (blue), stacked upward with 1 px gaps; at most 8 per day, the count above is the real number.

**"+3" on Today.** When a day has more sessions than cells, the 8th cell (x 162, y 129, 46 x 78) holds an outline pill 40 x 36, radius 18, `mono_sb_12` "+N", centred horizontally with its bottom 3 px above the time label; it opens Today page two.

**Save failed** (Settings: device (save failed)). While `Storage::failed()` is set, two quiet signs show and nothing else changes. On Ready, the settings button gets a 5 x 5 orange dot (`LV_RADIUS_CIRCLE`) at (295, 209.5), 5 px right of its label, which stays centred. This is the same pattern as other home-button dots: an orange dot means something is waiting in there. In both Settings headers (Timings and Device), the header text is replaced by the dot at (95.2, 19.5) and "NOT SAVED: RESTART" in `mono_sb_10` overprint, right-aligned so it ends 2 px before the ‹ button, exactly as in the table. On Timings it replaces "TIMINGS · 1 OF 2", and on Device it replaces the battery text. The page buttons still show which page is open. There is no popup, sound or extra screen. Both signs clear on the next save that works. To restart, hold the power key for 2 s, which saves again on the way down, then press it to turn back on.

**Misprint mark and paw print** (drawn on Plants: common and Session detail). A plant whose misprint is found gets a 12 x 12 orange right triangle in the top right corner of its Plants cell, flush with the border, right angle in the corner (draw it with `lv_draw_triangle` in the cell's draw event). The paw print is a 20 x 20 orange mark: a pad ellipse centred (10, 14), radii 5 x 4, and four toes with radii 2 x 2.6 centred (3.5, 8.5), (7.5, 4.5), (12.5, 4.5), (16.5, 8.5). Build it as five `LV_RADIUS_CIRCLE` objects in a 20 x 20 container turned 18° with `transform_rotation` (180, pivot at the centre). Its box sits at (stamp right − 24, stamp top − 22), measured on the stamp's unrotated box; on Session detail that is (128, 137). Use the same offset wherever a paw-print session shows its stamp (the Short break and its replay, Session detail). Session detail adds one facts line: "PAW PRINT", "MISPRINT", or "MISPRINT · PAW PRINT" when a session is both, so the facts never grow past four lines (the fourth line ends above the prev / next buttons at y 185).

**Goal boxes on Ready.** Under the seed sheet: one per session of the daily goal, 14 tall, 3 px apart, in a 104 px row from x 12 at y 152; width = min(10, (104 − 3 × (goal − 1)) / goal), so 12 boxes still fit (about 6 px each). All boxes have a 1.5 → 2 px blue outline; finished sessions are filled orange inside it. "3 OF 8 TODAY" (`mono_sb_10`) sits under them. When the goal is met, the last box carries a tiny stamp ring: 11 x 11, overprint, centred on the bottom-right corner of the last box (x = box right − 6, y = 161), so it stays clear of the dashed sheet edge at y 148.

**Session detail text.** The facts column has these lines:
- The time range carries AM/PM on the end time only in 12-hour mode ("11:10 – 11:35 AM").
- The minutes line.
- "Nth so far", which uses the plant's last word ("12TH FERN SO FAR"). Morning glory, sweet pea and study leaf use their full name, because the last word alone reads wrong. When the line would run past 25 characters (154 px), " SO FAR" is left out, as in "100TH MORNING GLORY".
- At most one extra line: "PAW PRINT", "MISPRINT", or "MISPRINT · PAW PRINT".

An unfinished session shows the title "Unfinished" and the lines "N OF 25 MIN" and "STOPPED EARLY". A 0-minute unfinished session (recovered after a power loss) shows the seed on the sheet instead of strokes. Its title is still "Unfinished", and its two lines are "STARTED 7:00" and "INTERRUPTED". On a past day's later pages, the header button reads "‹ back", the title reads "WED 9 DEC · PAGE 2 OF 3", and the label under the big number reads "SESSIONS DONE" instead of "SESSIONS TODAY". Today's own later pages keep "SESSIONS TODAY".

**Stop this session? under a minute.** The body reads "Under a minute in. Nothing is kept.", and stop saves no session. The buttons and layout are the same as the drawn screen.

**Plant card facts.** The first line is "FOUND IN ANY SESSION" for common plants. For the rest it is the hint word, such as "FOUND: TEA TIME" or "FOUND: 7-DAY STREAK". Then "GROWN 37 TIMES", or "GROWN ONCE" for one. "FIRST FOUND 9 DEC" carries the year when it was an earlier year ("FIRST FOUND 9 DEC 2026"). Last comes the misprint line.

**Plants pages.** The page subtitles and the "NEXT SESSION" rule for a milestone whose count is reached are in ui-spec, "The Plants pages".

**Plant names.** Common names are at most 14 letters (the generator checks this): one line of `fr_sbi_22` in the 154 to 160 px title column on the break, New plant, Plant card and Session detail, and the Plants cell shows the same name in capitals (`mono_sb_10`, up to about 92 px). No wrapping rule is needed. Latin names must fit the 154 px name column in `fr_i_18` after the firmware's 1 px letter squeeze: width − (letters − 1) ≤ 154. Width is measured from the generated font without kerning, and the generator checks this. The widest is "Amanita autumnalis" at about 165 px.

**Near-milestone line.** "3 sessions to something new." in `fr_r_13` under Start timer, only when the next milestone plant is 5 or fewer sessions away. The count includes the session that grows the plant.

## Plates

See `docs/ui/assets.md`. Blue strokes grow by length during focus (one step per minute, 600 ms fade) as `lv_line`s; nothing marks the strokes still to come. At the end, swap to the `line` mask and slide the `fill` mask in. Check on the device that the swap from `lv_line`s to the mask does not visibly jump; if it does, keep the lines and only add the fill. On the blue break screen the same masks are recoloured paper (lines) and orange (fill). A misprint recolours them the other way: lines orange, fill blue on paper; on the blue break, lines orange and fill paper (blue fill would vanish); on orange cards, lines overprint and fill paper.

Ready shows no plant at all, only the seed. The plant is picked at Start and named only on the break (or New plant). Unfinished sessions are drawn as the strokes they got, as `lv_line`s, with no outline of the rest. `herb_img_ready_outline` and the `todo` masks are no longer used; the asset PR that adds the new plants removes them.

## Motion

| Moment | What moves | Duration and easing |
| --- | --- | --- |
| Start | first stroke starts at the seed dot | with the first tick |
| Focus tick (each minute) | newest stroke piece fades 0 → 100%; one scale tick turns blue | 600 ms, ease out |
| Pause / resume | plate and digits 100% ⇄ 45% | 300 ms, ease in-out |
| Focus ends | bell; screen cuts to blue; fill mask slides from (−3, −2) to its place; stamp drops in with the thunk | fill 300 ms ease out, then stamp 250 ms overshoot; about 600 ms in all |
| Break: waking touch or lid-open | only if the screen was dimmed or the lid closed when focus ended: the fill and stamp replay once (fill hidden, then the same 600 ms); that touch only wakes, as always | once per break |
| New plant | plate scales 90% → 100%; orange ring slides 6 px into place; stays until "add to collection" (at break end: bell, header "BREAK OVER", the button goes to Ready) | 400 ms ease out |
| Break last 10 s | digits opacity 100 → 60 → 100 once a second | 1 s loop, ease in-out |
| Long break | four cards slide up 12 px and fade in, 80 ms apart | 250 ms each, ease out |
| History page open | cells or dots appear in order, 40 ms apart | 150 ms fade each |
| Page turn (swipe or ‹ ›) | none: pages cut, like turning a printed page. Optional 120 ms fade. | |
| Erase hold | the pill fills left to right | 3 s, linear |

Nothing moves during focus except the tick. No looping idle animations.

## Sound

Files: `herb_snd_bell` (focus over, and break over), `herb_snd_press` (the stamp landing, and its replay), `herb_snd_chime_new` (new plant), `herb_snd_page` (a History summary shows itself, only when sound = loud). Mono 16-bit, 22050 Hz, peak −3 dBFS, synthesised so there is no licence to track. Listen: `assets/ui/sounds/*.wav`.

Sound setting: **soft** (default) plays bell, press and chime_new at a low gain (start at 35%); **loud** plays them louder (start at 70%) and adds page; **off** plays nothing. At focus end the bell plays first and the press thunk follows with the stamp, about 0.4 s later. Tune both gains on the real speaker. Scale samples in software before I2S (PCM5101 has no volume register). Set the 70% level so the bell is clearly audible across a room with the book open; soft should be noticeable at a desk but never startling. Test inside the closed case: closing the book during focus keeps the timer, and the bell must still be heard (spec). If it is too quiet with the lid shut, raise gain only while the lid is closed.

The board's speaker is small: nothing below about 250 Hz will be heard, which is why the press thunk sits at 300 to 200 Hz.

## Changes from the design canvas

The canvas (https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH) is the concept; these files are the build reference. Changed after the UI review (https://claude.ai/artifact/9auCTHRicEy59uxad7qdS3):

1. Timer digits: ink + orange off-register copy (option B, chosen by Ali on 2026-12-08).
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

## Changes from the 2026-12-08 critique

From Ali's critique (`/mnt/project-files/ui-review/critique-2026-12-08.md`, issues 1 to 6). Mockups and spec only; firmware and generated assets follow in their own PRs.

1. Plain words: Start timer, SESSION n, FOCUS · SESSION n, finish / Finish early? / keep going / finish now, Paused + "STOPS IN 28 MIN IF LEFT", stop / Stop this session?, the break title is the plant's name, NEW PLANT / add to collection, ‹ timer, TODAY / WEEK / MONTH / YEAR, SESSIONS DONE, set clock to save, SOUND soft / loud / off, ERASE ALL HISTORY, the welcome line.
2. No dotted outline: Ready shows an empty sheet and a seed; Focus shows only what has been drawn and no name ("NAMED AT THE END"); the name is the break title. Unfinished sessions show only their strokes. The `todo` masks and the Ready outline are retired.
3. Focus header right is "ENDS 11:07" instead of the date; the session number shows once. The scale spans the text column with 3 px ticks, and the remaining ticks use the new tint ink.
4. Stop is a plain tap with a question, replacing the hidden 1 s hold on "end".
5. Collection: 32 plants in five tiers (Ali's choice), picking rules, misprints and paw prints, and two new screens (Plants: common, Plants: milestones). The species page left History, so History has four pages.
6. The tap rule: header text is never a link. Ready has a history / plants / settings button row and shows the time of day; every other screen has a "‹ timer" header button and ‹ › page buttons. "+N MORE" and Device "CHANGE ›" became pills; all steppers and toggles are 36 px.
7. The bell rings at focus end; the thunk goes with the stamp; the ink and stamp replay when the screen is woken during the break, if it was asleep at zero; New plant stays until tapped and shows the break countdown.
8. Sessions done before the clock is set are saved and re-dated, not dropped.
9. Ready's goal boxes moved under the seed sheet with "3 OF 8 TODAY"; Year lists months from the first session; Month drops "24 OF 30".
10. Review of PR 14: page arrows 32 wide, 12 apart; Plant card added (from Plants, "‹ plants"); Week and Month days are not tappable; Device rows start 4 px lower; Welcome tightened to fit.
11. Added for firmware finding F7: Phone setup (from Settings, "‹ settings", no hello line, countdown) and Phone setup timed out, replacing the reuse of Welcome.

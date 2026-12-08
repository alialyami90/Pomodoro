# Herbarium UI design spec

> First written as the [Herbarium UI design spec](https://claude.ai/artifact/MuZZvPzdeqDbxx3bv9meWC) doc on 2026-12-07. The flow diagram and original mockups live there and on the [design canvas](https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH). This file is kept up to date with what is built and wins where they differ. Last updated 2026-12-08.

> **Try it:** a [clickable prototype](https://claude.ai/artifact/FicAh4p8SZPzV8A3tE3rWR) of every screen and flow, ported from the firmware on `main`, runs in the browser with a speed-up control.

> **Build reference (2026-12-07).** The screens as they will be built, with the UI review's fixes, are in [`docs/ui/`](ui/): [`screens.md`](ui/screens.md) (exact boxes, fonts and inks of all 20 screens, with pictures), [`build-notes.md`](ui/build-notes.md) (LVGL recipes, motion, sound, and the list of changes from the canvas) and [`assets.md`](ui/assets.md) (generated plates, fonts, sounds). This file is updated to match them.

The Pomodoro device's screen is a two-ink risograph herbarium: every focus session draws one botanical plate, and the wrap-ups collect those plates into a herbarium, a folio, a flora and a yearly index. Mockups of every screen, at actual size, are on the [design canvas](https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH) (page "Herbarium (final)").

## Concept

The screen looks like a botanical art print made on a risograph: two inks, riso blue and fluoro orange, on warm paper. It is a gift for someone who loves cute, fun tech, art, fashion, plants and cats, so it should feel like a printed object they would hang on a wall, not like an app.

- **One focus session draws one plate.** A botanical drawing appears stroke by stroke over the focus time. When the session ends, the plate is "pressed": it gets its orange ink and a stamp.
- **Progress fills a herbarium.** A day is a herbarium page, a week is a folio, a month is a flora calendar, and a year is the index of the year's flora book.
- **Collecting adds the fun.** There are nine species. Most are common; rare ones (including catnip) unlock through streaks and milestones.
- **Calm during focus, fun at the edges.** During focus, only the drawing and the minute ticks move, and slowly. The playful moments (stamp, new species, colored break screens) happen when a session ends.
- **Blue means drawing, orange means finished.** Orange is reserved for finished things: the off-register copy behind the timer digits, pressed fills, stamps, the year view, and the Start button.

## Screen and layout

Every screen is designed at 320×240 px, landscape, for the Waveshare ESP32-S3-Touch-LCD-2.8 (ST7789, rotated 90°). The case is a flora book that opens like a laptop, with the screen in the lid. Touch is the only input.

- **Margins:** 12 px left and right, 10 px top.
- **Header rule:** most paper screens start with a 10 px mono label line (left: what this is, right: the date or count) over a 1.5 px blue rule.
- **Two-column body:** plate drawing on the left (about 126 px wide), words, timer and controls on the right.
- **Touch targets:** at least 36 px tall for pills and 38 px for round steppers. On a 2.8" panel at 320 px, 36 px is about 6.4 mm.
- **Full-bleed color screens:** break screens drop the header and fill the whole screen with one ink (blue for short breaks, orange for long breaks and the year).

## Visual system

Two inks on paper, no gradients, no shadows, no rounded cards on the device. Orange fills sit 3 px right and 2 px down from the blue lines, like a slightly off-register print.

**Legibility rule.** Orange on paper is low in contrast (about 2.5 to 1), so orange is only used for large numbers (28 px and up), fills, stamps and the off-register copy behind the timer digits. Anything that must be read is riso blue on paper (about 6.6 to 1) or overprint on orange, and at least 10 px. Faint is never text.

| Token | Hex | Used for |
| --- | --- | --- |
| Paper | #F6F1E6 | Main ground. Never pure white. |
| Riso blue | #2F52A0 | All drawing lines, text, controls, short-break screen |
| Fluoro orange | #FF6A2B | Finished things: the off-register copy behind timer digits, pressed fills, stamps, Start button, long-break and year screens |
| Overprint | #1E2F5C | Text on orange screens; strongest text |
| Faint | #C9C2B2 | Minute ticks still to come, dividers |

| Type role | Font | Sizes (px) |
| --- | --- | --- |
| Timer digits and big numbers | Fraunces SemiBold, ink with an orange copy 3 px right and 2 px down behind (chosen by Ali on 2026-12-08) | 60 focus and year, 52 day count, 40 short break, 36 month, 34 long break |
| Names and titles | Fraunces Italic (SemiBold for titles) | 34, 24, 22, 18; 10 for names in the collection |
| Messages | Fraunces Regular | 14, 13 |
| Labels and data | IBM Plex Mono (Regular, SemiBold) | 12, 10 |

**Components**

- **Pill buttons**, 36 px tall: filled blue is the main action (pause, resume), blue outline is secondary (skip, end). Orange is reserved for Start drawing (48 px).
- **Round steppers**, 38 px: outline minus, filled plus, value in Fraunces between them.
- **Header rule:** mono label line over a 1.5 px rule.
- **Plate:** a 100×130 drawing box. Finished lines are 2.4 units blue (about 3 px on screen, since the box is shown about 126 px wide), strokes still to come are 1.2 px dotted at 55% opacity, and finished fills are orange and offset.
- **Stamp:** a 60 px orange ring rotated −14° with plate number, time and date (live text in a rotated container).
- **Header links** (date, SETTINGS, ‹ READY, ‹ DAY, CHANGE) look like header text but take a touch area of at least 44 × 36 px.
- **Scale bar:** one tick per minute (25 at the default), with a taller tick every 5. Done ticks are blue, the rest faint.

## Screens

Thirteen main screens. All are drawn at actual size on the canvas, along with six supporting screens (listed below the table).

| Screen | Ground | When it shows | What it holds |
| --- | --- | --- | --- |
| Ready | Paper | Idle, after a break, at power-on | Next plate as a dotted outline (species is a surprise), "What will grow next?", Start drawing, one box per plate of today's goal. Tap the date for wrap-ups, tap SETTINGS in the header for settings. |
| Focus | Paper | During focus | Plate drawing itself, Latin and common name, plate number, timer 60 px, minute scale bar, pause (skip appears in the last 5 minutes) |
| Paused | Paper | After pause | Drawing and timer faded to 45%, "Ink drying…", resume and end. Ending early saves an unfinished sketch that does not count. |
| Pressed + short break | Blue | Focus finished | Finished plate in paper-colored lines with orange fill, stamp, "Pressed.", 5-minute timer, skip break |
| Long break | Orange | After every 4th plate | "Long break.", 15-minute timer, the last four plates as a folio, skip break |
| New species | Paper | A plate is a species never seen before | Large plate, name, where it was found, "add to herbarium" |
| End of day | Paper | When the goal is met, or at 9 PM if at least one plate was made that day | Herbarium page: up to 8 cells: finished plates with times, then dashed frames for the plates still needed for the goal, then unfinished sketches (extra items sit behind a +N more tag), count, focus time, streak, species |
| Week | Paper | Last evening of the week (Saturday; weeks start on Sunday) | Folio: a stack of pressed leaves per day, orange when the goal was met, totals, best day |
| Month | Paper | First evening of a month | Flora calendar: one off-register ink dot per day, size by count, totals, change vs last month, new species |
| Year | Orange | New Year's Eve | "Flora of 2026": total plates and hours, the index of months, most-drawn species, longest streak |
| Species collection | Paper | From wrap-ups | All nine species, rare ones locked with their unlock rule |
| Settings | Paper | Tap SETTINGS on Ready | Focus, short break, long break, long break every Nth, daily goal, chime. A second page, Device (swipe), holds Wi-Fi, time zone, clock format, brightness and reset. |
| Unfinished sketch | Paper | Plate ended early | Same as End of day cell, but drawn dotted, placed after the goal boxes. It appears in the day's herbarium but does not count. |

Default timings: 25 min focus, 5 min short break, 15 min long break after every 4th plate, daily goal 8 plates. Breaks start by themselves; focus never does. The next focus always waits on Ready for a tap.

The long-break count runs within a day and starts again from one each new day. The goal boxes on Ready always match the daily goal setting.

| Setting | Default | Range | Step |
| --- | --- | --- | --- |
| Focus | 25 min | 5 to 90 min | 5 min |
| Short break | 5 min | 1 to 30 min | 1 min |
| Long break | 15 min | 5 to 60 min | 5 min |
| Long break every | 4th plate | 2nd to 8th | 1 |
| Daily goal | 8 plates | 1 to 12 | 1 |
| Chime | Soft | Soft, off, full | |

The scale bar always shows one tick per minute of the chosen focus time, so it has 25 ticks only at the default.

**Supporting screens.** Drawn on the canvas in a fourth board, "Supporting screens":

- Unfinished sketch (a dotted plate in the day page)
- Large view of one plate or one day, opened from a wrap-up
- The +N more page of the day herbarium
- "Press it early?" confirmation
- Welcome and Wi-Fi setup at first power-on
- Settings page two (Device)
- Set the time: a by-hand clock (day, month, year, hour, minute steppers and "set clock") for setups without Wi-Fi, opened from "set time by hand" on Welcome or from Ready
- Ready while the clock has never been set: "CLOCK NOT SET ›" with an orange dot replaces the timings line and opens Set the time

## Flow

*(Diagram: timer flow, 6 screens. See the original doc.)*

Wrap-ups open from Ready by tapping the date, and each also appears on its own at the end of its period. Settings open by tapping SETTINGS in Ready's header (a long-press anywhere was dropped: a thumb on the lid while opening the book would trigger it). New species shows between Focus and the break, only the first time a species is drawn.

## Interaction and navigation

### Principles

- **Ready is home.** Every screen leads back to Ready, and nothing is more than one step away from it.
- **One main action per screen.** It is always the biggest thing on the screen (Start drawing, resume, skip break).
- **Only three gestures.** Tap, long-press (0.8 s) and horizontal swipe. No double-taps, no hidden swipes from edges.
- **Nothing destructive on a single tap.** Ending a plate early and resetting stats need a hold.
- **The device never interrupts focus.** Wrap-ups, new-species news and settings wait until focus is over.

### How the screens are linked

- **Ready** (home)
  - Tap **Start drawing** → **Focus**
  - Tap the **date** → **Wrap-ups**, opening on today
  - Tap **SETTINGS ›** in the header → **Settings**
- **Focus**
  - Tap **pause** → **Paused**
  - Timer reaches zero → **New species** (only the first time a species is drawn) → the break
  - Tap **skip** (shown only in the last 5 minutes) → asks "Press it early?" and counts the plate as finished
- **Paused**
  - Tap **resume** → **Focus**, picking up where it stopped
  - Hold **end** for 1 s → **Unfinished sketch** is saved → **Ready**
  - Paused for 30 min → ends on its own the same way
- **Pressed + short break** and **Long break**
  - The break timer starts by itself
  - Tap **skip break**, or the timer reaches zero → **Ready**
- **New species**
  - Tap **add to herbarium** (or wait 10 s) → the break
- **Wrap-ups** (one set of pages)
  - Swipe left and right: **Day ⇄ Week ⇄ Month ⇄ Year ⇄ Species collection**
  - Tap a plate in the Day page, or a day in Week or Month → a large view of that plate or day
  - Tap **‹ Ready** in the top left → **Ready**
- **Settings**
  - Tap − or + on a stepper to change a value, saved straight away; chime cycles soft → full → off on its pill
  - Swipe between **Timings** and **Device**
  - Tap **‹ Ready** → **Ready**

### When wrap-ups appear on their own

Each wrap-up shows itself once at the end of its period (day, week, month, year), but only on Ready, never during focus or a break. If several are due at once, the biggest comes first and the rest follow by swipe. It stays until tapped away, then sits quietly behind the date on Ready. A small orange dot on the date means there is a new one not yet seen.

### Gesture reference

| Screen | Tap | Long-press | Swipe |
| --- | --- | --- | --- |
| Ready | Start drawing; date opens wrap-ups; SETTINGS opens settings | None | None |
| Focus | Pause; skip | None | None |
| Paused | Resume | Hold end for 1 s | None |
| Breaks | Skip break | None | None |
| New species | Add to herbarium | None | None |
| Wrap-ups | Open a plate or day; ‹ Ready | None | Next or previous page |
| Settings | − and + steppers; chime pill; ‹ Ready | Hold "reset" for 3 s to clear history | Timings ⇄ Device |

### Feedback

- Every tap gets an instant ink press: the touched control darkens to overprint blue for 120 ms.
- Steppers repeat when held, 4 steps a second.
- Taps outside any control do nothing, so a brushed screen never starts or ends anything.

### Edge cases

| Situation | What happens |
| --- | --- |
| First power-on | A short welcome: "A herbarium, one plate at a time." Then Wi-Fi setup to get the time (the phone joins "herbarium-setup" and sends Wi-Fi details and its time zone), or "set time by hand", then Ready with default settings. |
| No Wi-Fi | The clock runs from the battery-backed RTC, set by hand on Set the time. Wrap-ups still work. Plates are not recorded until the clock has been set once; Ready shows CLOCK NOT SET until then. |
| Power key held 2 s | Settings are saved and the battery is cut (the board turns off). On USB it deep-sleeps until the next press. The press that switched the board on is ignored. |
| Power lost during focus | On restart the plate is kept as an unfinished sketch and Ready shows. |
| Screen asleep (dimmed) | The first tap only wakes it and does nothing else. |
| Midnight during focus | The plate belongs to the day it started (or by the 4 AM rule). |
| Settings changed mid-cycle | New timings start with the next focus or break. |
| Goal reached | The eighth box on Ready gets the stamp, and the day wrap-up is offered on Ready. Focus can go on, and extra plates still count. |

**Closing the book.** The case is a flora book that opens like a laptop. A hall sensor in the lid (GPIO18) sees a magnet in the base when the book closes; the motion sensor is not used. Closing it during focus keeps the timer running and the screen off, and the chime still sounds at the end. Closing it on Ready or a break puts the device to sleep. Opening it wakes the screen straight to where it was, with no extra tap. See [enclosure-spec.md](enclosure-spec.md).

**Left alone.** On Ready, the screen dims after 2 minutes without a touch and sleeps after 10. If a break ends and nobody is there, the bell rings once, Ready shows, and the same rule applies. Nothing nags or repeats. A day with no plates gets no day wrap-up, and an empty week or month is skipped the same way.

## Species and collecting

Each plate is one of nine species. The species is picked when focus starts and stays hidden on Ready (dotted outline), so every session is a small surprise. Common species are picked at random, never the same one twice in a row. When a rare species' rule is first met, the very next plate is that species; after that it joins the random pool. The tulip and the lavender only ever appear in their hours.

| Species | Common name | Unlock rule | Drawn as |
| --- | --- | --- | --- |
| Pomodorus focalis | focus flower | Common | Five-petal flower, two leaves |
| Filix patientia | patience fern | Common | Fern frond, 16 leaflets |
| Monstera studiosa | study leaf | Common | Split leaf with midrib |
| Bellis brevis | short-break daisy | Common | Daisy, 12 petals |
| Tulipa matutina | morning tulip | Only plates started before 11 AM | Tulip cup and long leaf |
| Lavandula quieta | quiet lavender | Only plates started after 6 PM | Three lavender spikes |
| Ginkgo memoria | memory ginkgo | 30 plates in total | Two fan leaves |
| Typha felina | cat-tail | 100 plates in total | Two cattail heads with reeds |
| Nepeta cataria | catnip, the rare one | A 7-day streak | Catnip with paired leaves |

The Latin names are playful inventions, except Nepeta cataria, which is real catnip. A streak counts days with at least one finished plate (the proposed rule, see the open questions). More species can be added later as new drawings.

## Motion and sound

Motion stays slow and rare. The only thing moving during focus is the drawing.

| Moment | Motion | Sound |
| --- | --- | --- |
| Focus running | Once a minute the drawing grows by an even share of its total ink length (in stroke order), the new piece fading in over 600 ms, and one scale tick fills. | None |
| Pause | Drawing and digits fade to 45% over 300 ms | None |
| Focus finished | Orange fill slides in from the offset position, then the stamp drops in with a small bounce (about 600 ms total). Screen turns blue. | Soft paper-press thunk |
| New species | Plate scales up gently, a thin orange ring slides in behind it, slightly off-register (no glow, to keep the print look) | Two-note chime |
| Break ending | Last 10 seconds, digits pulse once per second | Gentle bell at zero |
| Long break | Four folio cards slide in one after another | Same bell as break end |
| Wrap-ups | Plates or dots appear in order, about 40 ms apart | None |

The chime setting has three values: soft (default), off, and full (adds sounds to wrap-ups).

## Data the wrap-ups need

One small record per plate is enough to draw every screen, including the year.

| Field | Type | Why |
| --- | --- | --- |
| Start time | Local time, 4 bytes | Day, week, month, year grouping; morning and evening species |
| Focus minutes | 1 byte | Hours focused |
| Species | 1 byte (0 to 8) | Herbarium drawings, collection, most-drawn species |
| Finished | 1 bit | Unfinished sketches show but never count |

Kept on the device: per-plate records for the current and last month, plus one summary per day for the year (plates, minutes, goal met). The year needs at most 366 day summaries. Also kept: species found, total plates, current and longest streak, and settings. A full year of day summaries plus two months of plates fits easily in NVS or a small file on flash.

Year totals (plates, hours, longest streak, most-drawn species) are kept for good, one small record per year, so old years can still be opened. Times are stored in local time using the time zone from settings, so the morning and evening species and the day boundary stay right without Wi-Fi.

## Building it in LVGL

Everything here fits the Waveshare ESP32-S3 2.8 inch board (320×240 in landscape, 16-bit color, 8 MB PSRAM) with LVGL 9.

| Piece | How to build it | Notes |
| --- | --- | --- |
| Colors | Five RGB565 constants: paper, riso blue, orange, overprint, faint | Two inks plus paper keeps the screen calm and cheap to draw |
| Plates | Each species is a list of polylines (`herb_species.c`), drawn with lv_line while growing. Finished lines, orange fills and dotted outlines are A8 masks at four sizes (`herb_images.h`). | Generated from `assets/ui/species/species.js`, the same vector data as the canvas |
| Off-register look | Draw orange first, blue on top, blue at 100% | No blending needed |
| Fonts | 21 cuts in `herb_fonts.h`: big numbers digits-only, the rest Latin. Fraunces cut at its optical size for each pixel size. 4 bpp, about 103 KB in all, uncompressed. | Both fonts are open licence (SIL OFL). |
| Stamp | A ring container with a live label, rotated with `transform_rotation` | Drawn on a small layer while shown |
| Scale bar | Simple rectangles, one per minute | Redraw only the newest tick |
| Wrap-ups | Grids of small plates (plate thumbnails as cached images) and dot calendars | Build when opened, free when closed |
| Touch targets | Pills 36 px tall, Start 48 px, steppers 38 px round | All at or above the comfortable minimum for this screen size |

Performance: during focus only the new stroke and the timer digits change, so redraws stay tiny and battery use stays low. The screen can dim to 30% after a minute without touch while a focus is running.

**To check early in the build**

- **Dotted strokes.** LVGL only draws dashed lines when they are straight across or straight down, so the dotted "still to come" outline cannot be drawn as dashed lines. Use one small pre-made outline image per species instead, and draw the finished blue strokes over it.
- **Font size on flash.** Measured: about 103 KB for all 21 cuts (uncompressed), so no need to drop sizes.
- **Sound.** Four synthesised clips (press, new-species chime, bell, page) in `herb_sounds.h`. Test the volume inside the closed case.
- **Lid sensing.** See "Closing the book" above.

## Defaults in use

These were proposed, Ali hasn't objected, and the firmware on `main` uses them.

1. **Daily goal:** 8 plates. The day herbarium has 8 slots.
2. **Day end:** 4 AM, so late-night sessions count for the evening before.
3. **Streak rule:** a day counts if at least one plate was finished (gentler than meeting the full goal).
4. **Chime:** soft.
5. **Breaks:** start by themselves right after the plate is pressed; the next focus always waits for a tap on Ready.
6. **Finishing a plate early:** skip only shows in the last 5 minutes, asks "Press it early?", and the plate still counts.
7. **First day of the week:** Sunday. It decides when the week wrap-up shows.
8. **Clock format:** 12-hour, switchable in settings.
9. **Timer digits:** ink digits with an orange off-register copy behind (option B, chosen by Ali on 2026-12-08).

Still open: a short dedication line from Ali on the year page, set once in settings (optional, not built).

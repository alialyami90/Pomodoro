# Herbarium UI design spec

> First written as the [Herbarium UI design spec](https://claude.ai/artifact/MuZZvPzdeqDbxx3bv9meWC) doc on 2026-12-07. The flow diagram and original mockups live there and on the [design canvas](https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH). This file is kept up to date with what is built and wins where they differ. Last updated 2026-12-09.

> **Try it:** a [clickable prototype](https://claude.ai/artifact/FicAh4p8SZPzV8A3tE3rWR) of every screen and flow, rebuilt on 2026-12-09 from the firmware on `main` (redesigned screens, all 32 plants, History, Plants, new Settings and phone setup). It runs in the browser with a 1x to 300x speed-up and a seeded sample history.

> **Build reference (2026-12-07).** The screens as they will be built, with the UI review's fixes, are in [`docs/ui/`](ui/): [`screens.md`](ui/screens.md) (exact boxes, fonts and inks of all 25 screens, with pictures), [`build-notes.md`](ui/build-notes.md) (LVGL recipes, motion, sound, and the list of changes from the canvas) and [`assets.md`](ui/assets.md) (generated plates, fonts, sounds). This file is updated to match them.

> **Critique changes (2026-12-08).** After Ali's design critique: plain words on every control, no dotted outline (the plant is named only at the break), 32 plants in five tiers with a Plants page, every tappable thing drawn as a button with Ready's history / plants / settings row, the bell at the end of focus, and sessions saved while the clock is unset. Mockups and spec only; the firmware follows in its own PR.

The Pomodoro device's screen is a two-ink risograph herbarium: every focus session grows one plant, drawn stroke by stroke, and History collects them by day, week, month and year. Mockups of every screen, at actual size, are on the [design canvas](https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH) (page "Herbarium (final)").

## Concept

The screen looks like a botanical art print made on a risograph: two inks, riso blue and fluoro orange, on warm paper. It is a gift for someone who loves cute, fun tech, art, fashion, plants and cats, so it should feel like a printed object they would hang on a wall, not like an app.

- **One focus session grows one plant.** A botanical drawing appears stroke by stroke over the focus time, starting from a seed: stem, then leaves, then flower. There is no outline to trace and no name until the session ends. Then the plant is "pressed": it gets its orange ink and a stamp, and its name is revealed as the title of the break screen.
- **Progress fills a herbarium.** History shows today's page, the week, the month as a calendar of ink dots, and the year as an index.
- **Collecting adds the fun.** There are 32 plants in five tiers (common, hours and days, seasons, milestones, feats). Rare ones stay rare after they are found, so there is something new to find for most of a year.
- **Calm during focus, fun at the edges.** During focus, only the drawing and the minute ticks move, and slowly. The playful moments (bell, stamp, new plant, colored break screens) happen when a session ends.
- **Blue means in progress, orange means finished.** Orange is reserved for finished things: the off-register copy behind the timer digits, pressed fills, stamps, the year view, and the Start button.
- **Plain words on controls.** Buttons and headers use timer words (Start timer, pause, stop, finish, history, plants, settings). The plant voice lives in titles and one-line messages. Two nouns only: a **session** is what you do, a **plant** is what you get.

## Screen and layout

Every screen is designed at 320×240 px, landscape, for the Waveshare ESP32-S3-Touch-LCD-2.8 (ST7789, rotated 90°). The case is a flora book that opens like a laptop, with the screen in the lid. Touch is the only input.

- **Margins:** 12 px left and right, 10 px top.
- **Header:** most paper screens start with a 10 px mono line over a 1.5 px rule. Header text is information only and is never a link. Screens off Ready put a small "‹ timer" button at the left of the header, and paged screens add ‹ and › buttons at the right.
- **Two-column body:** plant drawing on the left (about 126 px wide), words, timer and controls on the right.
- **Anything tappable looks like a button:** an outline or filled pill with a plain label, at least 36 px tall (about 6.4 mm on this panel). The only smaller ones are the header buttons (24 px drawn), whose touch area is grown to 44 × 36 px.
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
| Tint | #758AB9 | A 65% screen of riso blue: minute ticks still to come (3.1 to 1 on paper) |
| Faint | #C9C2B2 | Dividers, unlit brightness bars |

| Type role | Font | Sizes (px) |
| --- | --- | --- |
| Timer digits and big numbers | Fraunces SemiBold, ink with an orange copy 3 px right and 2 px down behind (chosen by Ali on 2026-12-08) | 60 focus and year, 52 day count, 40 short break, 36 month, 34 long break |
| Names and titles | Fraunces Italic (SemiBold for titles) | 34, 24, 22, 18 |
| Messages | Fraunces Regular | 14, 13 |
| Labels and data | IBM Plex Mono (Regular, SemiBold) | 12, 10 |

**Components**

- **Pill buttons**, 36 px tall: filled blue is the main action (pause, resume, keep going), blue outline is secondary (stop, finish, history, change). Orange is reserved for Start timer (48 px).
- **Header buttons:** "‹ timer" (or "‹ today", "‹ back") and the ‹ › page buttons are 24 px outline pills in the header, with a 44 × 36 touch area.
- **Round steppers**, 36 px: outline minus, filled plus, value in Fraunces between them.
- **Plant drawing:** a 100×130 drawing box. Lines are 2.4 units blue (about 3 px on screen), finished fills are orange and offset. Strokes still to come are never shown.
- **Seed:** Ready's empty dashed sheet holds one blue dot at the bottom, where the stem will start.
- **Stamp:** a 60 px orange ring rotated −14° with session number, time and date (live text in a rotated container).
- **Scale bar:** one tick per minute (25 at the default) across the full text column, with a taller tick every 5. Focus settings over 40 minutes use one tick per 2 or 3 minutes so the ticks stay apart. Done ticks are blue, the rest tint.
- **Pager dots** under History (4 pages) and Plants (6 pages) say where you are; the ‹ › buttons and a swipe both turn the page.

## Screens

Every screen is in [`docs/ui/screens.md`](ui/screens.md) with a picture and exact layout.

| Screen | Ground | When it shows | What it holds |
| --- | --- | --- | --- |
| Ready | Paper | Idle, after a break, at power-on | Header: date and time of day (information only). An empty dashed sheet with a seed dot and "SESSION 4", goal boxes and "3 OF 8 TODAY" under it. "What will grow next?", "25 min focus, then 5 off.", Start timer, and "N sessions to something new." when a milestone plant is 5 or fewer sessions away. A bottom row of three buttons: history (orange dot when a summary is unseen), plants 11/32, settings. |
| Focus | Paper | During focus | Header "FOCUS · SESSION 4" and "ENDS 11:07". The plant drawing itself, "Something is growing." / "NAMED AT THE END", timer 60 px, minute scale across the column, pause (finish joins it in the last 5 minutes). |
| Paused | Paper | After pause | Drawing and timer faded to 45%, "Paused", "STOPS IN 28 MIN IF LEFT", resume and stop. |
| Stop this session? | Paper | Tap stop | "18 minutes in. It stays on today's page but won't count." keep going (filled) / stop. Under a minute it reads "Under a minute in. Nothing is kept." and stopping saves nothing. Taps are ignored for the first 400 ms so a double tap can't answer it. |
| Finish early? | Paper | Tap finish in the last 5 minutes | "4 minutes left. It still counts." keep going (filled) / finish now. Taps are ignored for the first 400 ms. |
| New plant | Paper | Focus ends on a plant never found before | Header "NEW PLANT" and the break countdown. Plant in an orange ring, common name, Latin name, how it was found ("FEAT · 7-DAY STREAK"), a line of fun, "12 OF 32 PLANTS FOUND", add to collection. Stays until tapped. |
| Short break | Blue | Focus finished | Finished plant in paper lines with orange fill and stamp. Title is the plant's name, "SESSION DONE", "Five-minute break. Look out a window.", 5-minute timer, skip break. |
| Long break | Orange | After every 4th session | "Long break.", "Four sessions done. Go for a walk.", "NEW: PATIENCE FERN", the last four plants as cards, 15-minute timer, skip break. |
| Today | Paper | History page 1; also after the goal is met or at 9 PM | Up to 8 cells: finished sessions with plant and time, then dashed frames for what is left of today's goal, then unfinished sessions. An unfinished session always keeps its cell (5 finished, goal 8, 1 unfinished shows 5 + 2 + 1). Count, focus time, streak, kinds of plant. |
| Week | Paper | History page 2; also on Saturday evening | A stack of pressed leaves per day, one orange leaf per finished session, totals, best day. |
| Month | Paper | History page 3; also on the first evening of a month | One off-register ink dot per day, size by count, totals, change vs last month, new plants. No "missed days" count. |
| Year | Orange | History page 4; also on New Year's Eve | "Flora of 2026": total sessions and hours, the index of months (from the first month with a session), most-found plant, longest streak. |
| Plants | Paper | Tap "plants" on Ready | Six pages (common, hours and days, seasons in two pages, milestones, feats): found plants with how often they grew, "?" and a hint for the rest, progress toward the next milestone. |
| Settings | Paper | Tap "settings" on Ready | Timings: focus, short break, long break, long break every Nth, daily goal, sound. Device (page 2): Wi-Fi, time zone, clock format, brightness, erase all history. |
| Unfinished session | Paper | A session stopped early | A Today cell in a dotted frame with only the strokes it got. Shows but never counts. A 0-minute session (recovered after a power loss) shows the seed dot in the dotted frame instead. |

Supporting screens: Phone setup and Phone setup timed out (from Settings), Session detail (a session full size, from Today), Plant card (from Plants), Today page two (+N more), Welcome and Wi-Fi setup, Set the time (by hand), and Ready while the clock has never been set ("CLOCK NOT SET" in the header, a "set clock to save ›" button in place of the timings line).

Default timings: 25 min focus, 5 min short break, 15 min long break after every 4th session, daily goal 8 sessions. Breaks start by themselves; focus never does. The next focus always waits on Ready for a tap.

The long-break count runs within a day and starts again from one each new day. The goal boxes on Ready always match the daily goal setting.

| Setting | Default | Range | Step |
| --- | --- | --- | --- |
| Focus | 25 min | 5 to 90 min | 5 min |
| Short break | 5 min | 1 to 30 min | 1 min |
| Long break | 15 min | 5 to 60 min | 5 min |
| Long break every | 4th session | 2nd to 8th | 1 |
| Daily goal | 8 sessions | 1 to 12 | 1 |
| Sound | Soft | Soft, loud, off | |

The scale bar shows one tick per minute of the chosen focus time (one per 2 or 3 minutes above 40 minutes), so it has 25 ticks only at the default.

## Flow

Ready → Start timer → Focus → (bell) → New plant, only the first time a plant is found → Short or Long break → Ready. History, Plants and Settings are each one tap from Ready's bottom row.

## Interaction and navigation

### Principles

- **Ready is home.** Every screen leads back to Ready, and nothing is more than one step away from it.
- **One main action per screen.** It is always the biggest thing on the screen (Start timer, resume, skip break).
- **What can be tapped looks like a button.** Header text is never a link, and there are no hidden tap areas.
- **Only three gestures.** Tap, long-press (only for erase all history) and horizontal swipe. Every swipe has a visible ‹ › button that does the same.
- **Nothing destructive on a single tap.** Stopping a session asks first; erasing history needs a 3-second hold.
- **The device never interrupts focus.** Summaries, new-plant news and settings wait until focus is over.

### How the screens are linked

- **Ready** (home)
  - Tap **Start timer** → **Focus**
  - Tap **history** → **Today** (History page 1)
  - Tap **plants 11/32** → **Plants**, on the page with the newest find
  - Tap **settings** → **Settings**
  - Tap **set clock to save ›** (only while the clock has never been set) → **Set the time**
- **Focus**
  - Tap **pause** → **Paused**
  - Tap **finish** (shown only in the last 5 minutes) → **Finish early?** → finish now counts the session as done
  - Timer reaches zero → bell → **New plant** (only the first time a plant is found) → the break
- **Paused**
  - Tap **resume** → **Focus**, picking up where it stopped
  - Tap **stop** → **Stop this session?** → stop saves an unfinished session (none if under a minute) → **Ready**
  - Paused for 30 min → stops on its own the same way (a session under a minute saves nothing); the line under the title counts down to it
- **New plant**
  - Tap **add to collection** → the break, which has been counting down in the header all along
  - If the break runs out first, the bell rings once, the header reads "BREAK OVER", and add to collection goes to **Ready**
  - Closing the book on New plant during the break ends the break quietly; New plant stays, reading "BREAK OVER", when the book opens
- **Short break** and **Long break**
  - The break timer starts by itself
  - Tap **skip break**, or the timer reaches zero → **Ready**
- **History** (Today ⇄ Week ⇄ Month ⇄ Year)
  - ‹ › buttons or a swipe turn the page
  - Tap a plant on Today → **Session detail** (Week and Month days are not tappable in this version)
  - Tap **‹ timer** → **Ready**
- **Plants** (Common ⇄ Hours and days ⇄ Spring and summer ⇄ Autumn and winter ⇄ Milestones ⇄ Feats)
  - ‹ › buttons or a swipe turn the page; tap a found plant → its **plant card** (back reads "‹ plants")
  - Tap **‹ timer** → **Ready**
- **Settings** (Timings ⇄ Device)
  - Tap − or + to change a value, saved straight away; sound cycles soft → loud → off on its "change" button
  - Device: "change" for Wi-Fi or time zone opens **Phone setup** (the setup network with a "‹ settings" button and a "CLOSES IN 9 MIN" countdown; on success "Saved" for 2 s, then back to Settings); hold **hold 3 s** to erase all history
  - Setup network closes after 10 minutes with no phone → **Phone setup timed out**: "No phone joined." with try again / back to settings (from Welcome: try again / set time by hand)
  - Tap **‹ timer** → **Ready**

### When summaries appear on their own

Each history page shows itself once at the end of its period (day, week, month, year), but only on Ready, never during focus or a break. If several are due at once, the biggest comes first and the rest follow by page. It stays until tapped away. An orange dot on Ready's **history** button means there is one not yet seen.

### Gesture reference

| Screen | Tap | Long-press | Swipe |
| --- | --- | --- | --- |
| Ready | Start timer; history; plants; settings | None | None |
| Focus | pause; finish (last 5 min) | None | None |
| Paused | resume; stop | None | None |
| Breaks | skip break (if the screen was asleep at the end of focus, the waking touch replays the ink and stamp instead) | None | None |
| New plant | add to collection | None | None |
| History, Plants | ‹ timer; ‹ ›; a plant on Today or Plants | None | Next or previous page |
| Settings | ‹ timer; ‹ ›; − and +; change | Hold "hold 3 s" to erase all history | Timings ⇄ Device |

### Feedback

- Every tap gets an instant ink press: the touched control darkens to overprint blue for 120 ms.
- Steppers repeat when held, 4 steps a second.
- The erase button fills with overprint from left to right over the 3-second hold.
- Taps outside any control do nothing, so a brushed screen never starts or ends anything.
- Taps are ignored for 400 ms whenever a new kind of screen opens, so the tap that opened it can't also press something on it.

### Edge cases

| Situation | What happens |
| --- | --- |
| First power-on | Welcome: "A focus timer that grows a plant each session." Then Wi-Fi setup to get the time (the phone joins "herbarium-setup" and sends Wi-Fi details and its time zone), or "set time by hand", then Ready with default settings. If the clock is lost but home Wi-Fi is saved, Ready shows CLOCK NOT SET while the device joins that Wi-Fi; Welcome and the setup network appear only if that sync fails. |
| Clock never set | Sessions are saved as usual, marked "date not confirmed". When the clock is set, sessions from the same power-on move by the exact offset between the unset clock and the real time; sessions from before any restart are dated to the day the clock was set; a session still running gets its real start time straight away. Ready says "CLOCK NOT SET" and offers "set clock to save ›" until then. |
| No Wi-Fi | The clock runs from the battery-backed RTC, set by hand on Set the time. Everything else works. |
| Power key held 2 s | Settings are saved and the battery is cut (the board turns off). On USB it deep-sleeps until the next press. The press that switched the board on is ignored. |
| Power lost during focus | On restart the session is kept as an unfinished session and Ready shows. |
| Screen asleep (dimmed) | The first tap only wakes it and does nothing else. |
| Midnight during focus | The session belongs to the day it started (by the 4 AM rule). |
| Settings changed mid-cycle | New timings start with the next focus or break. |
| Save failed | A flash write fails and the old data is kept. The only signs are an orange dot on the settings button on Ready, and "NOT SAVED: RESTART" in the header of both Settings pages, instead of "TIMINGS · 1 OF 2" or the battery level. Both clear on the next good save. To restart, hold the power key for 2 s, then press it again. |
| Low battery | Under 15%, Ready's header right reads "LOW BATTERY · 10:42 AM". The Device page header always shows the level ("BATTERY 82%", or "CHARGING"). Needs the board's battery reading, checked at bring-up. |
| Past days | Only what was done is shown. Empty goal frames appear on today's page only, and Week leaves are orange for every finished session, not only on goal days. |
| Goal reached | The last goal box on Ready gets the stamp, and the Today page is offered (dot on history). Focus can go on, and extra sessions still count. |

**Closing the book.** The case is a flora book that opens like a laptop. A hall sensor in the lid (GPIO18) sees a magnet in the base when the book closes; the motion sensor is not used. Closing it during focus keeps the timer running and the screen off, and the bell still rings at the end. Closing it on Ready puts the device to sleep. Closing it on a break ends the break quietly (no bell from a closed book) and sleeps; a break that began while the book was already closed (focus ended inside) keeps running. Opening it wakes the screen straight to where it was, with no extra tap; opening it during a break whose focus ended with the lid closed replays the ink and stamp once.

**Left alone.** On Ready, the screen dims after 2 minutes without a touch and sleeps after 10. If a break ends and nobody is there, the bell rings once, Ready shows, and the same rule applies. Nothing nags or repeats. A day with no sessions gets no Today summary, and an empty week or month is skipped the same way.

## Plants and collecting

There are 32 plants in five tiers (Ali chose 32 on 2026-12-08). The plant is picked when focus starts and stays hidden: Ready shows only a seed, focus shows only the strokes drawn so far, and the name is revealed on the break screen. Every drawing starts with its stem, so the first minutes are a guessing game, not a spoiler. Rule for every drawing: stem first, then leaves, then flower or fruit.

| Tier | Plants | How they are found |
| --- | --- | --- |
| Common (6) | focus flower, patience fern, study leaf, break daisy, *clover*, *desk ivy* | Any session. |
| Hours and days (6) | *morning glory* (4 to 8 AM), morning tulip (4 to 11 AM), *noon sunflower* (11 AM to 2 PM), *chamomile* (3 to 5 PM), quiet lavender (6 PM to 4 AM), *weekend poppy* (Saturday or Sunday) | Only for sessions started in their window. |
| Seasons (8) | spring: *cherry blossom*, *crocus*; summer: *strawberry*, *water lily*; autumn: *toadstool*, *maple*; winter: *snowdrop*, *holly* | Only in their season: Mar to May, Jun to Aug, Sep to Nov, Dec to Feb (northern-hemisphere months). Two Plants pages: spring and summer, autumn and winter. |
| Milestones (6) | *fiddlehead* (10), memory ginkgo (30), cat-tail (100), *bamboo* (250), *bonsai* (500), *yarrow* (1000) | The first session after the total of finished sessions reaches the number. |
| Feats (6) | catnip (a 7-day streak), *sweet pea* (four sessions in a row today with no break skipped; closing the book on a break counts as skipping it, and a stopped session or a new day restarts the count), *revival fern* (the first session after 7 or more days without one), *bluebell* (a finished focus of 45 minutes or more), *edelweiss* (the first day the daily goal is met), *forget-me-not* (sessions on 30 different days in all) | The first session after the feat. |

New plants in *italics*. No feat punishes a missed day: the revival fern turns a week away into a find, and forget-me-not counts days in all, not in a row.

**Picking rules.** At Start, in this order:

1. A feat or milestone that has been met and not yet found is picked, oldest first. One new plant per session; the rest wait for the next sessions.
2. Otherwise, a hours-and-days or seasons plant not yet found whose window is open: chance 1 in 3 (hours) or 1 in 8 (seasons) per session, and guaranteed on the 3rd (hours) or 5th (seasons) session in its window. The count carries over between days and is kept per plant.
3. Otherwise, any common plant (found or not), plus the found plants of the other tiers whose window is open, weighted so rare stays rare: common 10, hours and days 3, seasons 2, milestones and feats 0.2. Never the same plant twice in a row.

If two unfound window plants are open at once (morning glory and tulip at 7 AM), the narrowest window is tried first.

**Windows.** Hours run from the 4 AM day boundary: morning glory 4 to 8 AM, tulip 4 to 11 AM, sunflower 11 AM to 2 PM, chamomile 3 to 5 PM, lavender 6 PM to 4 AM. Weekend is Saturday and Sunday by the 4 AM rule. A session belongs to the window it starts in.

**Clock never set.** Until the clock is set, only common and milestone plants are picked, and the streak and the comeback feat do not advance. They are worked out again when the records are re-dated.

**Misprints and paw prints.** Any finished session has a 1 in 25 chance of a misprint: the inks swap (orange lines, blue fill). Each plant's misprint is a second checklist; a found misprint puts a small orange corner mark on its collection cell, and Session detail and the plant card say "MISPRINT". Separately, 1 session in 40 gets a paw print beside the stamp: this is where the cat lives.

**The Plants pages.** Six pages, up to six large cells each (3 × 2). A found plant shows its drawing, common name and "×41" (times grown). Tapping it opens its **plant card**: name, Latin name, how it is found, times grown, first found date, and whether its misprint is found. The card reads the per-plant counts, so it works for plants last grown long ago. A plant not found yet shows "?" and its hint word (ANY SESSION, EARLY, MORNINGS, NOON, TEA TIME, EVENINGS, WEEKENDS, SPRING, SUMMER, AUTUMN, WINTER, 7-DAY STREAK, NO SKIPS, COMEBACK, LONG FOCUS, GOAL DAY, 30 DAYS, or the milestone number). The next milestone also shows a bar and "63/100". Once the count has reached the number and the plant is not grown yet, that line reads "NEXT SESSION" instead of "100/100", because the plant grows in the session after the count is reached. Page subtitles: 1 "COMMON · ANY SESSION", 2 "HOURS AND DAYS · WHEN YOU START", 3 "SPRING AND SUMMER · IN SEASON", 4 "AUTUMN AND WINTER · IN SEASON", 5 "MILESTONES · TOTAL SESSIONS", 6 "FEATS · STREAKS AND BIG DAYS". Welcome, Phone setup and Phone setup timed out always show the focus flower at full size, so no hidden plant is given away. Never a silhouette.

**Near a milestone.** Ready counts to the session that grows the next milestone plant: N = milestone + 1 − finished sessions in all. When N is 5 or less it shows "N sessions to something new." under Start timer ("1 session" when singular). With the fiddlehead at 10: after 9 finished sessions it reads "2 sessions to something new.", after 10 it reads "1 session to something new.", and session 11 grows it.

**Pace** (an estimate at about six sessions a day): roughly 12 of 32 in the first week, about 18 by the end of the first month, then something new every two to six weeks. The season plants arrive across the first year, and yarrow at 1000 sessions comes after about six months.

| Plant | Latin | Tier | Line of fun |
| --- | --- | --- | --- |
| focus flower | Pomodorus focalis | Common | The house flower. Any session will do. |
| patience fern | Filix patientia | Common | Unrolls one leaflet at a time. |
| study leaf | Monstera studiosa | Common | Split leaves let the light through. |
| break daisy | Bellis brevis | Common | It opens again after every break. |
| morning tulip | Tulipa matutina | Hours: 4 to 11 AM | Opens with the first coffee. |
| quiet lavender | Lavandula quieta | Hours: 6 PM to 4 AM | Found when the light goes soft. |
| memory ginkgo | Ginkgo memoria | Milestone: 30 sessions | Thirty sessions. It remembers each. |
| cat-tail | Typha felina | Milestone: 100 sessions | A hundred sessions. Soft as a tail. |
| catnip | Nepeta cataria | Feat: 7-day streak | Every cat you know will approve. |
| clover | Trifolium constans | Common: any session | Luck is mostly showing up. |
| desk ivy | Hedera lucerna | Common: any session | It climbs the desk lamp a little. |
| morning glory | Ipomoea aurora | Hours: early | Up early, and so were you. |
| noon sunflower | Helianthus meridies | Hours: noon | Turns to face the midday sun. |
| chamomile | Matricaria hora | Hours: tea time | Grown while the kettle boils. |
| weekend poppy | Papaver otium | Hours: weekends | Only opens on slow days off. |
| cherry blossom | Prunus vernalis | Season: spring | Here for a few weeks of spring. |
| crocus | Crocus primus | Season: spring | First colour through the snow. |
| strawberry | Fragaria aestas | Season: summer | Sweet, small, and only in summer. |
| water lily | Nymphaea lenta | Season: summer | Floats through a long afternoon. |
| toadstool | Amanita autumnalis | Season: autumn | Comes up after the autumn rain. |
| maple | Acer ambra | Season: autumn | Turns amber one leaf at a time. |
| snowdrop | Galanthus hiemalis | Season: winter | Rings in the cold without a sound. |
| holly | Ilex brumalis | Season: winter | Keeps its green all winter. |
| fiddlehead | Osmunda prima | Milestone: 10 sessions | Ten sessions. The first curl. |
| bamboo | Bambusa constans | Milestone: 250 sessions | Two hundred and fifty, node by node. |
| bonsai | Pinus parva | Milestone: 500 sessions | Five hundred small, patient cuts. |
| yarrow | Achillea mille | Milestone: 1000 sessions | A thousand sessions, a thousand buds. |
| sweet pea | Lathyrus dulcis | Feat: no skips | Four sessions, every break taken. |
| revival fern | Pleopeltis rediviva | Feat: comeback | Dry for days, green again today. |
| bluebell | Hyacinthoides longa | Feat: long focus | One long, unbroken focus. |
| edelweiss | Leontopodium apex | Feat: goal day | Grows where the day's goal is reached. |
| forget-me-not | Myosotis memor | Feat: 30 days | Thirty days. It won't forget them. |

The line of fun shows on New plant under how the plant was found, in `fr_r_13`. Each line fits in two lines of the 160 px column (measured). All 32 plants are drawn.

Common names are at most 14 letters, so they fit the 22 px title column on one line and the Plants cell in capitals. The Latin names fit the name column in one line (checked by the generator against the 154 px name column) and are playful inventions, except Nepeta cataria, which is real catnip. A streak counts days with at least one finished session. New plants are appended to the plant list after catnip, so stored records keep their meaning.

## Motion and sound

Motion stays slow and rare. The only thing moving during focus is the drawing.

| Moment | Motion | Sound |
| --- | --- | --- |
| Start | The stem begins from the seed dot. | None |
| Focus running | Once a minute the drawing grows by an even share of its total ink length (in stroke order), the new piece fading in over 600 ms, and one scale tick turns blue. | None |
| Pause | Drawing and digits fade to 45% over 300 ms | None |
| Focus finished | Screen turns blue. Orange fill slides in from the offset position, then the stamp drops in with a small bounce (about 600 ms total). | Bell at zero, then the soft paper-press thunk with the stamp |
| Waking the screen during the break | Only if the screen was dimmed or the lid closed when focus ended: the touch or lid-open that wakes it replays the fill and stamp once, so the moment is seen. If the screen was lit at zero, there is no replay and skip break works first time. | Thunk |
| New plant | Plant scales up gently, a thin orange ring slides in behind it, slightly off-register. Stays until tapped. | Two-note chime |
| Break ending | Last 10 seconds, digits pulse once per second | Bell at zero |
| Long break | Four cards slide in one after another | Bell at focus end, as above |
| History pages | Plants or dots appear in order, about 40 ms apart | None |

The sound setting has three values: soft (default), loud, and off. Loud also plays a page sound when a summary shows itself.

## Data the history needs

One small record per session is enough to draw every screen, including the year.

| Field | Type | Why |
| --- | --- | --- |
| Start time | Local time, 4 bytes | Day, week, month, year grouping; hours, days and seasons plants |
| Focus minutes | 1 byte | Hours focused |
| Plant | 5 bits (0 to 31: exactly the 32 plants; more plants would need a new record format) | Drawings, collection, most-found plant |
| Finished | 1 bit | Unfinished sessions show but never count |
| Misprint | 1 bit | Swapped inks |
| Paw print | 1 bit | The cat stamp |
| Date not confirmed | 1 bit | Saved before the clock was set; corrected when it is |

Kept on the device: per-session records for the two newest months that hold sessions, plus one summary per day (sessions, minutes, goal met; the firmware keeps up to 400 days). Sessions from an unset clock are kept apart until they are re-dated. Also kept: for each of the 32 plants, times grown (2 bytes), first found date (2 bytes, days since 2026-01-01), misprints found (1 byte) and the window count for the guarantee (1 byte); milestone and feat plants met but not yet given; total sessions; current and longest streak; the last session's day (for the comeback feat); and settings. All of it fits easily in NVS.

Year totals (sessions, hours, longest streak, most-found plant) are kept for good, one small record per year, so old years can still be opened. Times are stored in local time using the time zone from settings, so the hours plants and the day boundary stay right without Wi-Fi.

## Building it in LVGL

Everything here fits the Waveshare ESP32-S3 2.8 inch board (320×240 in landscape, 16-bit color, 8 MB PSRAM) with LVGL 9.

| Piece | How to build it | Notes |
| --- | --- | --- |
| Colors | Six RGB565 constants: paper, riso blue, orange, overprint, tint, faint | Two inks plus paper keeps the screen calm and cheap to draw |
| Plates | Each species is a list of polylines (`herb_species.c`), drawn with lv_line while growing. Finished lines and orange fills are A8 masks at four sizes (`herb_images.h`). Unfinished sessions are drawn as their first strokes only, with lv_line. | Generated from `assets/ui/species/species.js`, the same vector data as the canvas |
| Off-register look | Draw orange first, blue on top, blue at 100% | No blending needed |
| Fonts | 21 cuts in `herb_fonts.h`: big numbers digits-only, the rest Latin. Fraunces cut at its optical size for each pixel size. 4 bpp, about 103 KB in all, uncompressed. | Both fonts are open licence (SIL OFL). |
| Stamp | A ring container with a live label, rotated with `transform_rotation` | Drawn on a small layer while shown |
| Scale bar | Simple rectangles, one per minute | Redraw only the newest tick |
| Wrap-ups | Grids of small plates (plate thumbnails as cached images) and dot calendars | Build when opened, free when closed |
| Touch targets | Pills 36 px tall, Start 48 px, steppers 36 px round, header buttons 24 px drawn with a 44 × 36 touch area | All at or above the comfortable minimum for this screen size |

Performance: during focus only the new stroke and the timer digits change, so redraws stay tiny and battery use stays low. The screen can dim to 30% after a minute without touch while a focus is running.

**To check early in the build**

- **Font size on flash.** Measured: about 103 KB for all 21 cuts (uncompressed), so no need to drop sizes.
- **Sound.** Four synthesised clips (press, new-species chime, bell, page) in `herb_sounds.h`. Test the volume inside the closed case.
- **Lid sensing.** See "Closing the book" above.

## Defaults in use

These were proposed, Ali hasn't objected, and the firmware on `main` uses them.

1. **Daily goal:** 8 sessions. The Today page has 8 cells.
2. **Day end:** 4 AM, so late-night sessions count for the evening before.
3. **Streak rule:** a day counts if at least one session was finished (gentler than meeting the full goal).
4. **Sound:** soft.
5. **Breaks:** start by themselves right after the stamp; the next focus always waits for a tap on Ready.
6. **Finishing early:** finish only shows in the last 5 minutes, asks "Finish early?", and the session still counts.
7. **First day of the week:** Sunday. It decides when the week summary shows.
8. **Clock format:** 12-hour, switchable in settings.
9. **Timer digits:** ink digits with an orange off-register copy behind (option B, chosen by Ali on 2026-12-08).

Still open: a short dedication line from Ali on the year page, set once in settings (optional, not built).

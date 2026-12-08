---
target: the complete design and styles and everything
total_score: 23
max_score: 40
na_heuristics: 
p0_count: 0
p1_count: 5
target_identity: "file:/home/claude/Pomodoro/firmware/src/ui"
timestamp: 2026-12-08T20-42-12Z
slug: firmware-src-ui
---
Method: dual-agent (A: a616169bb53f586eb · B: a6c69226dfefc93d2)

# Critique: Flora of Focus, every screen as built on main

**Score: 23 out of 40, "acceptable".** The look is strong and clearly made for this gift. The points are lost on plain usability and on how long the rewards last, which is exactly where your three changes aim. Severity tags below: P1 means fix before the gift ships, P2 means next pass.

## Design health score

| # | Heuristic | Score | Key issue |
|---|---|---|---|
| 1 | Visibility of system status | 2 | Holding `end` shows no progress. No time of day on any screen. "CLOCK NOT SET" doesn't say sessions aren't being saved. |
| 2 | Match with the real world | 2 | Buttons and page names speak the metaphor: Start drawing, skip, press it now, FOLIO, FLORA, INDEX. |
| 3 | User control and freedom | 3 | Exits nearly everywhere. The new-plant screen closes itself after 10 seconds, and Time zone "change" opens the Wi-Fi welcome screen, which has no back link. |
| 4 | Consistency and standards | 2 | `skip` keeps the session but `skip break` drops the break. `end` needs a hold but looks like a tap. "Folio" means both four plates and a week. |
| 5 | Error prevention | 3 | Good guards on early exits. But a session run with the clock unset is celebrated and then thrown away. |
| 6 | Recognition rather than recall | 2 | History and the collection hide behind the date. Once a plant is found, its unlock rule disappears. |
| 7 | Flexibility and efficiency | 3 | One tap to start, steppers speed up when held. No quick "+5 minutes". |
| 8 | Aesthetic and minimalist design | 3 | Strong. Noise from the dotted outline and a plate number shown twice; empty bands on the home and week screens. |
| 9 | Error recovery | 2 | Wi-Fi setup shows no progress or failure, and "STEP 1 OF 2" has no step 2. |
| 10 | Help and documentation | 1 | Nothing teaches the date tap, the hold or the swipe, and a gift arrives with no manual. |
| **Total** | | **23/40** | **Acceptable** |

## Design specificity verdict

**Design review.** This is authored, not interchangeable. Blue means in progress and orange means finished, and that one rule drives the digits, the goal boxes, the fills and the full-colour break screens. The long-break folio, the month calendar of ink dots and the year index could not be lifted into another product. It turns generic in three places: the week page is a bar chart in costume, the species page is a plain grid, and the collection rules are placeholder-grade. The drawings are the product, and several are icon-simple (the tulip is 3 strokes, the monstera 4), so 25 minutes of "drawing" yields a pictogram. Against your brief of wow and fun: it is tasteful and calm, but the fun only shows at the end of a session, and the cat is two plant puns and one sentence.

**Automated scan.** The detector found 118 items in the four mockup files and 151 inside the device screen across 18 screens of the web prototype.
- Real for the device: 10 px text is everywhere (133 of the 151). On this panel 10 px is 1.8 mm tall, smaller than the detector assumes. Orange numbers on paper measure 2.5 to 1 (the day count and month total). Body text sits on very tight lines (13 px text on 14 px lines). The 12 H / 24 H switch is 34 px tall, the only tap target under our 36 px minimum.
- False alarms: the "overlapping text" and half the contrast hits are the orange offset copy behind the digits, which is intended. "Overused font" and "cream palette" are taste rules about the look you locked. The rest hit the prototype's page frame, not the device.

**Visual overlays.** None. The scan ran in a hidden browser, so there is nothing to look at on your side.

## Overall impression

It looks like a print you would hang up, and the timer flow is disciplined: one main button per screen. But a first-time user has to translate the buttons, the surprise it promises is gone in the first second, and the collection is finished within a month. The biggest opportunity is the collection: make finding plants the reason to sit down for the next session, for a year and not a fortnight.

## What's working

1. **Colour as state.** Blue for in progress, orange for finished, applied without exception. The 60 px timer is about 10 mm tall at 6.6 to 1 contrast.
2. **Summaries native to the idea.** The long-break folio cards, the month of off-register ink dots sized by count, and the year index are the screens with real wow.
3. **Restraint.** A dead background so a brushed screen does nothing, a first tap that only wakes, guarded early exits, and `skip` held back until the last 5 minutes. "25 min focus, then 5 off." is the best plain line in the product.

## Priority issues

**1. [P1] Buttons speak the metaphor, not the timer (your change 1).**
- Why it matters: "Start drawing" beside a dotted outline on a touch screen reads as "trace this with your finger". `skip` sounds like it throws the session away, but it keeps it. `end` only works after a one-second hold with nothing on screen saying so, so a tap looks broken.
- Fix: one rule. Buttons and headers use timer words; the plant voice lives in titles and one-line messages. Two nouns only: a session is what you do, a plant is what you get.

| Where | Now | Proposed |
|---|---|---|
| Home button | Start drawing | Start timer |
| Home, frame label | PLATE 03 | SESSION 3 |
| Focus header | PLATE 03 · DRAWING | FOCUS · SESSION 3 |
| Focus, last 5 minutes | skip | finish |
| Early-finish question | Press it early? / keep drawing / press it now | Finish early? / keep going / finish now |
| Paused title | Ink drying… | Paused, with "ENDS IN 28 MIN" under it |
| Paused button | end (hidden 1 s hold) | stop (a tap), then "Stop this session?" with keep going / stop |
| Break title | Pressed. | The plant's name, with "SESSION DONE · 5 MIN BREAK" under it |
| Break message | Five minutes off the page. Look out a window. | Five-minute break. Look out a window. |
| New plant | NEW SPECIMEN / add to herbarium | NEW PLANT / add to collection |
| Back link | ‹ READY | ‹ TIMER |
| Summary pages | HERBARIUM · FOLIO · FLORA · INDEX | TODAY · WEEK · MONTH · YEAR |
| Day count | PLATES DRAWN | SESSIONS DONE |
| Clock warning | CLOCK NOT SET › | SET CLOCK TO SAVE › |
| Sound setting | CHIME soft / full / off | SOUND soft / loud / off |
| Reset | hold 3 s to reset | ERASE ALL HISTORY, hold 3 s |
| Welcome title | A herbarium, one plate at a time. | A focus timer that grows a plant each session. |

"What will grow next?" and "25 min focus, then 5 off." stay. All proposed labels fit the current button widths.
- Suggested command: `/impeccable clarify`

**2. [P1] The surprise is given away in the first second (your change 3).**
- Why it matters: the home screen asks "What will grow next?", then at 25:00 the whole plant is already there as a dotted outline with its Latin name printed beside it. The dots also turn to speckle where shapes overlap (the daisy head), and the home screen's dotted flower is always the same one, so it hints at the wrong plant.
- Fix: remove the dotted outline from the home and focus screens.
  - Home shows an empty framed sheet with a small seed dot at the bottom. On Start, the stem grows from that dot.
  - During focus the drawing simply appears, stroke by stroke. No name is shown; the line reads "SESSION 3 · NAMED AT THE END".
  - The name is revealed on the break screen, as its title (see the table above).
  - Progress is carried by the big digits and the minute scale, which gets the full column width and darker "still to come" ticks (today they are 1.6 to 1).
  - Every plant already starts with its stem, so the first 3 to 5 minutes are a guessing game, not a spoiler. "Stem, then leaves, then flower" becomes a rule for new drawings.
  - Paused shows the drawing so far, faded. An unfinished session shows only the strokes it got. Locked plants in the collection show "?" and a hint word, not a silhouette.
- Suggested command: `/impeccable distill`

**3. [P1] The collection runs out in a few weeks (your change 2).**
- Why it matters: I simulated the picking rules. A keen user sees all nine in under three weeks. Someone who uses it on weekdays in office hours stops at 7 of 9 after about five weeks, because lavender needs a session after 6 PM and catnip needs seven days in a row. After that nothing new ever happens, and "the rare one" then shows up as often as the common flower. The day counts are estimates from a simple schedule model.
- Fix: 24 plants in five tiers, with rare ones staying rare after they are found.

| Tier | Plants | How they are found |
|---|---|---|
| Common (6) | focus flower, fern, study leaf, daisy, plus clover and desk ivy | Any session |
| Hours and days (6) | tulip, lavender, plus noon sunflower, tea-time chamomile, weekend poppy, morning glory | Only in their time window; guaranteed by the third session in it |
| Seasons (4) | snowdrop, cherry blossom, strawberry, toadstool | Only in their season; guaranteed by the fifth session of the season |
| Milestones (5) | ginkgo 30, cat-tail 100, plus bamboo 250, bonsai 500, yarrow 1000 | The next session after the total is reached |
| Feats (3) | catnip (streak), plus sweet pea (four sessions with no break skipped) and resurrection fern (first session after a week away) | The next session after the feat |

  - The resurrection fern turns a week away into a find, which keeps "no guilt for missed days".
  - A 1 in 25 "misprint" of any plant (inks swapped) costs no new drawings and gives a second checklist that lasts years. An occasional paw-print stamp is where the cat belongs.
  - The collection gets its own page, one tap from home ("PLANTS 11/24 ›"), showing how many times each plant was found, progress toward milestones ("63/100") and hint words for locked ones ("EVENINGS", "WINTER").
  - Near a milestone, the home screen says "3 sessions to something new."
  - Pace at about six sessions a day: roughly 10 of 24 in the first week, 15 by week three, then something new every three to six weeks for most of a year.
  - Cost: 15 new drawings, about 390 KB of the 6 MB available, and a change to how history is stored, which has to happen before the gift ships.
- Suggested command: `/impeccable delight`

**4. [P1] The reward plays when nobody is looking, and focus ends on the quietest sound.**
- Why it matters: the ink-and-stamp moment runs for about 0.6 seconds at timer zero, when the user is looking at their work. The only sound at the end of focus is a 0.3 second low thunk at 35% volume; the bell is saved for the end of the break. The new-plant screen, the rarest moment, closes itself after 10 seconds.
- Fix: ring the bell when focus ends and keep the thunk for the stamp. Replay the ink and stamp on the first touch or lid-open during the break. Keep the new-plant screen up until tapped, with the break counting down in its header.
- Suggested command: `/impeccable animate`

**5. [P1] With the clock not set, a finished session is celebrated and then not saved.**
- Why it matters: the home screen shows a date, the user focuses for 25 minutes, sees the stamp, and nothing is recorded. I confirmed this in the code; a note there admits it.
- Fix: save the session and correct its date once the clock is set. Until then the home screen says "SET CLOCK TO SAVE ›".
- Suggested command: `/impeccable harden`

## Persona red flags

**Jordan (first-timer, no manual).** The welcome screen says to join a Wi-Fi network, gives no next step and promises a step 2 that never comes. Reads "Start drawing" as tracing. Taps `end` and nothing happens. Never finds the history behind the date. Doesn't know what FOLIO, FLORA and INDEX are.

**Casey (distracted, glancing).** Misses the thunk at the end of focus. Can't read 10 px labels from a normal sitting distance. The new-plant screen is gone before they look up. A 31-minute meeting during a pause silently turns the session into an unfinished one. No time of day, no battery level.

**Riley (stress tester).** Sets the goal to 4 and the day page still shows 8 slots, so 2 sessions leave 6 empty frames. Sets it to 12 and the extra sessions sit behind "+3 MORE", which is small orange text that can't be tapped. Start, pause, end leaves a zero-minute unfinished session. The year page lists a row of zeros for the months before the gift existed.

## Minor observations

- "No guilt" is contradicted on screen: empty dashed frames on past days, week leaves that turn orange only on goal-met days, and "29 OF 30" in the month header. Show past days as only what was done.
- Day cells can't be tapped; the single-plant view and the "+N more" page were drawn but never built.
- Four animations are specified but not built: the pause fade, summaries appearing one by one, the new-plant ring slide and the long-break slide-up.
- The focus screen shows the session number twice, plus a date nobody needs mid-session. "ENDS 11:07" would be more useful there.
- Remaining ticks on the minute scale are 1.6 to 1 against the paper.
- The 12 H / 24 H switch is 34 px tall; the layout reference says 36.
- The welcome screen has no orange and never says the device is a timer.
- The home screen's bottom 34 px is empty; it is the natural place for "TODAY 2 OF 8 ›" and "PLANTS 11/24 ›".

## Questions to consider

1. If the recipient never once reaches 8 sessions in a day, which screens get worse for it? Would the device be better with a lower default goal, or none?
2. The best moment happens when nobody is looking. What if the finished plant waited, un-inked, until they came back and pressed it with their own thumb?
3. Is this a herbarium or an icon set? What would make a plate a plate: a typed label, a strip of tape, a hand-written date?
4. Why does a desk object that knows the date refuse to tell the time?
5. What arrives in month six? The storage is already laid out for updates over Wi-Fi (no update feature is built yet), so a "seed packet" of new plants could be the second half of the gift.

## Addendum, same day: owner observation promoted to a priority issue

**6. [P1] The links at the top don't look like buttons.** Ali had to guess that tapping the date opens the history screens. The report had this only under heuristic 6 and the minor list; it is a priority.
- Why it matters: the date and "SETTINGS ›" are 10 px header text. Nothing marks them as tappable, and nothing says the date leads to the summaries and the collection.
- Fix: header text is information only and is never a link. Anything tappable looks like a button (an outline pill with a plain label, 36 px tall or more). The home screen gets a visible row of labelled buttons at the bottom ("history", "plants 11/24", "settings"), and its header shows the date and the time of day. Back links on the other screens become small outline buttons ("‹ timer"). Summary pages get a visible cue for the next page so the swipe isn't a guess.
- Suggested command: `/impeccable layout`

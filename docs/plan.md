# Pomodoro device plan

> First written as the [Pomodoro device plan](https://claude.ai/artifact/FgFSzRVbxHU3GHs8tQMfyu) doc on 2026-12-07 (diagrams live there). This file is kept up to date with what has been built and decided, and wins where the two disagree. Last updated 2026-12-09.

## Summary

We build a pocket-sized touchscreen Pomodoro timer on the Waveshare ESP32-S3-Touch-LCD-2.8, a single board with screen, touch, battery charging, clock chip, motion sensor and speaker. It boots in about a second, runs on a small battery, and keeps your history in its own flash.

All five decisions are made, and Ali approved building on 2026-12-07. The repo is github.com/alialyami90/Pomodoro. As of 2026-12-09, the firmware for milestones 2, 3, 5 and 7 (the UI critique) is on `main` (tested in a PC simulator), the enclosure CAD is at revision 6, and the board (V2) has not arrived yet. A [clickable prototype](https://claude.ai/artifact/FicAh4p8SZPzV8A3tE3rWR), rebuilt on 2026-12-09 from the firmware on `main` with the redesign and all 32 plants, runs every screen in the browser.

| # | Decision | Recommendation | Status |
| --- | --- | --- | --- |
| 1 | Board | Waveshare ESP32-S3-Touch-LCD-2.8, V2 (CST3530 touch) | Decided |
| 2 | UI and UX direction | Risograph herbarium, 320x240 landscape (see UI section) | Decided |
| 3 | How you control it | Touch only | Decided |
| 4 | Enclosure | "Flora of Focus" book with the Library label cover: opens like a laptop, sleeps when closed | Decided |
| 5 | Software and v1 scope | PlatformIO + Arduino + LVGL; v1 as in Features | Decided |

## Board and parts

The pick is the [Waveshare ESP32-S3-Touch-LCD-2.8](https://www.waveshare.com/esp32-s3-touch-lcd-2.8.htm) because it already has every part a focus timer needs on one board, and Waveshare publishes schematics and demo code for it ([docs](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8)). Buy the **Touch** version; the plain ESP32-S3-LCD-2.8 has no touch.

What the board gives us: a 2.8" 240x320 color screen with capacitive touch, ESP32-S3 with 16 MB flash and 8 MB PSRAM, Wi-Fi, a PCF85063 clock chip, a QMI8658 motion sensor, a speaker with amplifier, a LiPo charger with a 2-pin battery plug, and a microSD slot.

| Part | Why | Approx. price (USD) |
| --- | --- | --- |
| [Waveshare ESP32-S3-Touch-LCD-2.8](https://www.waveshare.com/esp32-s3-touch-lcd-2.8.htm) | The whole device | 25 |
| LiPo LP604050, 3.7 V ≈ 1500 mAh, 6 × 40 × 50 mm, MX1.25 2-pin plug | Runs it unplugged, likely a few days of use | 8 |
| CR1220 coin cell (if the board has a holder) | Keeps the clock running when the battery is flat | 2 |
| USB-C data cable | Flashing and charging | 5 |
| 3D-printed Flora of Focus book | The case; CAD in `enclosure/` | 0-10 |

The enclosure adds a hall-effect switch on GPIO18 with small magnets for sleep-on-close, about 230 g of steel ballast (one bar and two plates), a USB-C FPC extension, and the printed book itself. The full hardware list is in [enclosure/README.md](../enclosure/README.md#hardware).

Prices are approximate from memory; the Waveshare page did not list one when checked. Two versions of the board exist with different touch chips (CST328 on V1, CST3530 on V2, printed on the back). The firmware supports both. Ali's board is V2 (CST3530), supported since PR 4.

Board-specific pins and drivers live in one file, so moving to another ESP32-S3 touch board later means editing one file.

### Board options

| Board | Screen | Sound | Clock chip | Case | Approx. price (USD) |
| --- | --- | --- | --- | --- | --- |
| **Waveshare ESP32-S3-Touch-LCD-2.8 (recommended)** | 2.8", 240x320, touch | Speaker + amp | Yes | Custom 3D print | 25 |
| M5Stack CoreS3 | 2.0", 320x240, touch | Speaker | Yes | Included, finished | 60 |
| LilyGO T-Display-S3 Touch | 1.9", 170x320, touch | None | No | Custom 3D print | 25 |

The Waveshare board wins on screen size and built-in parts for the price. The M5Stack is the pick if you'd rather skip printing a case. Specs and prices for the M5Stack and LilyGO are from memory and need a check before buying.

## Features

v1 is a complete, fun timer that works with no Wi-Fi at all. Everything in "Later" builds on v1 without redesigning it.

| Feature | v1 | Later |
| --- | --- | --- |
| Focus 25 min, short break 5, long break 15 after 4 focus sessions | Yes | |
| Start, pause, skip, reset by touch | Yes | |
| Botanical plate drawing stroke by stroke, big countdown | Yes | |
| Pressed plates filling the day's 8 slots toward the goal | Yes | |
| Bell from the speaker at the end of each session (soft / loud / off) | Yes | Custom sounds |
| Count of completed pomodoros today | Yes | |
| Streak (days in a row reaching at least 1, or the goal) | Yes | |
| History (Today, Week, Month, Year) and a 32-plant collection | Yes | |
| Settings: durations, long-break interval, daily goal, sound (soft, loud, off), brightness, time zone, clock format | Yes | |
| Clock from the onboard RTC, set by Wi-Fi time (NTP) or by hand | Yes | |
| Screen dims while a session runs; tap to wake | Yes | |
| Flip to start (v1 is touch only) | | Maybe (motion sensor) |
| Power off by holding the board's PWR key 2 s (saves settings, cuts the battery) | Yes | |
| Battery level icon | | Yes |
| Wi-Fi setup from a phone (the device hosts a setup page) | Yes | |
| Task labels ("Writing", "Study") per pomodoro | | Yes |
| Export history to phone or microSD | | Yes |
| 3D-printed case | Yes (CAD done, not yet printed) | |

## UI and UX direction

The look is decided: **Risograph herbarium**. Each pomodoro draws one botanical plate stroke by stroke, like a print coming off a risograph. The full spec is in [docs/ui-spec.md](ui-spec.md) ([original](https://claude.ai/artifact/MuZZvPzdeqDbxx3bv9meWC)), with mockups on the [UI canvas](https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH).

| Element | Decision |
| --- | --- |
| Screen | 320x240, landscape |
| Palette | Paper #F6F1E6, riso blue #2F52A0, fluoro orange #FF6A2B, overprint #1E2F5C |
| Fonts | Fraunces (headings, time) and IBM Plex Mono (labels) |
| Focus | One botanical plate draws itself stroke by stroke as time runs |
| Session end | Plate gets an off-register orange fill and a "Pressed" stamp |
| Short break | Blue screen |
| Long break | Orange folio showing the last 4 plates |
| Timer digits | Ink digits with an orange off-register copy behind (option B, chosen by Ali 2026-12-08) |
| Words | Plain timer words on buttons and headers ("Start timer", pause, stop, finish, history, plants, settings); the plant voice stays in titles. Two nouns: session and plant (UI critique, PR 14) |
| Ready | An empty sheet with a seed; the plant is a surprise, named only on the break screen (no dotted preview) |
| Navigation | Ready has a history / plants / settings button row; other screens have a "< timer" button and < > page buttons; header text is never a link |
| History | Today, Week, Month, Year pages |
| Collecting | 32 plants in five tiers (common 6, hours and days 6, seasons 8, milestones 6, feats 6), plus rare misprints (1 in 25) and paw prints (1 in 40); Plants section and Plant card |
| Settings | Focus, short break, long break, long-break interval, daily goal, sound; a Device page for Wi-Fi, time zone, clock format, brightness and reset |

### How you control it

| Option | How it works | Recommendation |
| --- | --- | --- |
| Touch + flip | Tap to start, pause and skip; flip the device face-down to start focus, pick it up to pause | Flip is a satisfying ritual and keeps the phone-free habit; ships after the touch basics |
| Touch only | Everything by tap and swipe | Chosen for v1 |
| Touch + physical button | Add one big arcade-style button to the case | Very tactile, but needs wiring and a larger case |

## Screens and UI flow

Screens and flow follow the [UI spec](ui-spec.md): focus plate, short and long break screens, History (Today, Week, Month, Year), the Plants collection and settings. The session cycle stays focus, short break, and a long break after every 4th focus (the interval is a setting).

## Data storage and time

History is stored in the ESP32's built-in flash (NVS), so it survives power loss and needs no SD card.

- **Per day:** date and completed pomodoros. We keep a tiny record per plate plus up to 400 daily summaries, which cover the Today, Week, Month and Year history pages and the streak.
- **Settings:** durations, daily goal, chime, brightness, time zone, clock format. Wi-Fi credentials are kept by the ESP32's Wi-Fi stack.
- **Live session:** a small "pending" record is written when focus starts and when it pauses. After a power loss mid-session, the device restarts on Ready and keeps that session as an unfinished one (resuming it is a later idea).
- **Format:** sectioned NVS blobs in a 128 KB NVS partition (`firmware/partitions.csv`), format version 2 with room for 32 species (version 1 migrates on load). Plates are kept for the two newest months that hold plates; a clock change never prunes them. A blob that can't be read is backed up, never overwritten. Since PR 22, sessions on an unset clock are saved (key "undat") and re-dated once the clock is set.
- **Writes:** only at focus start and pause (the pending record), session end, day change and settings change, which keeps flash wear negligible.

"Today" comes from the onboard PCF85063 clock chip, which holds UTC; local time comes from a POSIX time-zone rule saved in settings. On first boot a welcome screen offers Wi-Fi setup: the device opens a "herbarium-setup" access point, the phone's browser sends the Wi-Fi details and its time zone, and NTP sets the clock (then once a day, radio off otherwise). If the clock is lost but home Wi-Fi is saved, the device joins it first; Welcome opens only if that sync fails. Without Wi-Fi, "set time by hand" opens a Set the time page. Until the clock is set, Ready shows CLOCK NOT SET. The day ends at 4 AM local.

## Software stack

PlatformIO with the Arduino framework and LVGL 9 for the UI. It is the easiest stack to install and flash from VS Code, and LVGL gives smooth arcs, animations and charts on a small screen.

- **Display:** LovyanGFX driving the ST7789 over SPI, feeding LVGL.
- **Touch:** small driver for CST328 and CST3530 over I2C.
- **Storage:** Arduino `Preferences` (NVS).
- **Time:** ESP32 SNTP plus a PCF85063 driver.
- **Sound:** I2S tones to the onboard speaker.

Code layout keeps the timer logic separate from the hardware, so it can be unit-tested on a laptop:

| Folder | Holds |
| --- | --- |
| `firmware/src/board/` | The one file with pins and drivers for this board |
| `firmware/src/core/` | Timer state machine and history, plain C++, no hardware |
| `firmware/src/ui/` | LVGL screens |
| `firmware/src/services/` | Storage, clock, Wi-Fi setup, sound, lid sensor |
| `firmware/src/app/` | Glue: routes timer events to screens, sound and storage |
| `firmware/sim/` | PC simulator: runs the real app and screens and writes screenshots |
| `firmware/test/` | Unit tests for timer and history, run on the PC |

### How hardware and software work together

The firmware has three layers. The app knows only about pomodoros; services turn chip signals into simple events; only the board file knows pins and chip models.

| App layer | Service | Chip | Bus |
| --- | --- | --- | --- |
| Screens | LVGL (draws screens) | ST7789 LCD | SPI |
| Screens | Touch (taps, swipes) | CST328 / CST3530 | I2C |
| History | Clock (Wi-Fi time sync) | PCF85063 RTC | I2C |
| Timer core | Lid sensor (closed = sleep) | Hall-effect switch + lid magnet | GPIO18, active low |
| Timer core | Chimes (I2S tones) | PCM5101 + amp + speaker | I2S |
| History | Storage (NVS) | 16 MB flash | in the module |

A LiPo battery and the onboard charger power everything; USB-C charges and flashes.

A typical moment: you tap Start timer, the touch chip reports it, the Touch service sends "start", the timer core begins a 25-minute focus, and the screen layer starts drawing the plate. When it ends, the timer core tells History (+1 plate, saved to flash) and Chimes (sound), then the screen shows the pressed plate.

## Enclosure

The enclosure is decided: the **"Flora of Focus" book** ([spec](enclosure-spec.md), [mockup](https://claude.ai/artifact/LSFN2wNZi9xUwXH8qeS9bi)). Closed, it looks like a cloth-bound album with riso cover art. It opens like a laptop, with a hinge stop at about 105 degrees, and the landscape screen sits inside the cover. The speaker is behind a contents page.

Closed, it measures 84 × 108 × 30 mm and weighs about 400 g. The cover is the "Library label" design Ali chose on 2026-12-08: blue cloth with a cream label, a small orange ginkgo and *Flora of Focus, Vol. I*. The lid hugs the board, with hidden closing magnets and the lid sensor in a strip above the screen and the bezel held by front hooks and two screws.

Closing the book puts the device to sleep: a hall sensor on GPIO18 in the lid sees a magnet in the base. The motion sensor can't tell closed from standing upright on a shelf, so it isn't used for this. A 25 × 10 × 76 mm steel bar and two steel plates in the base (about 230 g) and a short rear heel keep the open book from tipping (it tips at 2.05 N at the lid's top edge against a 2 N target). All board dimensions in the CAD are estimates until the real board arrives. Full details are in the [enclosure spec](enclosure-spec.md).

### CAD deliverables

- **Parametric source:** a CadQuery (Python) model with every dimension as a named parameter, so another board means changing a few numbers.
- **STEP file:** opens and edits in Fusion 360, Onshape, FreeCAD or SolidWorks.
- **STL files:** one per printed part, ready to slice and print in PLA with no supports.
- **Preview images** of the assembled case.

A first test print of the hinge section is worth doing to check fit before the final color.

## Milestones

Each milestone ends with something you can flash and try. Milestones 1 to 3 and 5 were built before the board arrived, using a PC simulator; 4 needs the board in hand.

1. **Skeleton:** repo, PlatformIO project, board file, README with parts and flashing steps, CI. **Done.**
2. **Timer core:** focus/break state machine, plates, day summaries, streak, species, 4 AM boundary, with PC unit tests. **Done** (PR 1).
3. **Herbarium screens:** Ready, Focus, Paused, Pressed and breaks, chime. **Done** (PR 1, assets in PR 2).
4. **Bring-up on hardware:** screen rotation and colours, touch (V2 read path in PR 4), clock chip, speaker volume, lid sensor polarity. **Waiting for the board.**
5. **History and settings:** wrap-ups, species collection, settings, NVS storage, Wi-Fi setup and time sync, set time by hand. This is v1. **Done** (PR 1), apart from checks on hardware; its screens were replaced by milestone 7.
6. **Enclosure:** CadQuery source, STEP, STL per part (revisions 1 to 6, PRs 3, 5, 6, 7, 11). **CAD done on estimated board values**; measure the board, re-run, print the hinge test, then the final print.
7. **UI critique build (done):** the spec and mockups are merged (PR 14), and all 32 plant drawings are generated (PR 17; common names at most 14 letters). The firmware comes in 4 parts: part 1 (core and storage: 32 plants, tiers, misprints, paw prints, undated sessions) is merged as PR 22, part 2 (timer screens in the new words, bell at focus end) as PR 23, part 3 (History: Today, Week, Month, Year, Session detail) as PR 26, part 4 (Plants, Plant card, Settings, Phone setup) as PR 29. **Done**: every screen in docs/ui/screens.md is built. Firmware review issue 12 is closed out at 32 of 32 findings. Ali chose the full critique as the scope. **In progress.**

Also merged: power key and battery latch (PR 13), power saving while the screen is dark (PR 15: 80 MHz CPU, display sleep, I2S only around a sound, touch on interrupt, light sleep that wakes on the lid, PWR key, touch or the next timer event). Review fixes F4 to F13 (PR 16: wrap-ups, day change, NTP, lid on a break, touch debounce, dimming) and hardening F14 to F23 (PR 19: loop watchdog, 16 KB loop stack, checked flash writes, one draw buffer, RTC crystal load 12.5 pF, ASan/UBSan in CI). Review status: issue 12.

## How the work is run

Work happens in role threads: **UI - Designer**, **UI - Reviewer**, **Firmware - Coder**, **Firmware - Reviewer**, **Enclosure - CAD Designer**, **Enclosure - Reviewer**, plus a docs keeper. Builders open pull requests; **only the reviewer thread of each area merges** (firmware, UI, enclosure), once every review point in its area is cleared and CI passes. Builders never merge their own PRs. Drafts are marked ready first, and dependency order is respected (UI assets before the firmware that uses them). Docs-only changes can go straight to `main`; CI skips them.

## Defaults in use

These were proposed and Ali hasn't objected, so the firmware uses them. Timings, goal, sound, clock format and time zone can be changed in Settings; the day end, week start and streak rule are fixed in firmware.

- Daily goal: 8 plates
- Day ends at 4 AM, so late sessions count for the evening before
- Streak: at least 1 finished plate a day
- Soft sound; a bell at the end of focus and of each break
- Breaks start on their own; the next focus always waits for a tap on Ready
- Week starts on Sunday; 12-hour clock
- Time zone: set from the phone during Wi-Fi setup, or chosen in Settings

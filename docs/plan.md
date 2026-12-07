# Pomodoro device plan

> Mirrored from the [Pomodoro device plan](https://claude.ai/artifact/FgFSzRVbxHU3GHs8tQMfyu) doc on 2026-12-07. Diagrams live in the original doc. If the two disagree, update both.

## Summary

We build a pocket-sized touchscreen Pomodoro timer on the Waveshare ESP32-S3-Touch-LCD-2.8, a single board with screen, touch, battery charging, clock chip, motion sensor and speaker. It boots in about a second, runs on a small battery, and keeps your history in its own flash.

All five decisions are made, and Ali approved building on 2026-12-07. The repo is github.com/alialyami90/Pomodoro; this plan is mirrored there in docs/plan.md.

| # | Decision | Recommendation | Status |
| --- | --- | --- | --- |
| 1 | Board | Waveshare ESP32-S3-Touch-LCD-2.8 | Decided |
| 2 | UI and UX direction | Risograph herbarium, 320x240 landscape (see UI section) | Decided |
| 3 | How you control it | Touch only | Decided |
| 4 | Enclosure | "Flora of Focus" book: opens like a laptop, sleeps when closed | Decided |
| 5 | Software and v1 scope | PlatformIO + Arduino + LVGL; v1 as in Features | Decided |

## Board and parts

The pick is the [Waveshare ESP32-S3-Touch-LCD-2.8](https://www.waveshare.com/esp32-s3-touch-lcd-2.8.htm) because it already has every part a focus timer needs on one board, and Waveshare publishes schematics and demo code for it ([docs](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8)). Buy the **Touch** version; the plain ESP32-S3-LCD-2.8 has no touch.

What the board gives us: a 2.8" 240x320 color screen with capacitive touch, ESP32-S3 with 16 MB flash and 8 MB PSRAM, Wi-Fi, a PCF85063 clock chip, a QMI8658 motion sensor, a speaker with amplifier, a LiPo charger with a 2-pin battery plug, and a microSD slot.

| Part | Why | Approx. price (USD) |
| --- | --- | --- |
| [Waveshare ESP32-S3-Touch-LCD-2.8](https://www.waveshare.com/esp32-s3-touch-lcd-2.8.htm) | The whole device | 25 |
| 3.7 V LiPo, MX1.25 2-pin plug, at most 6.5 mm thick (size to the enclosure spec) | Runs it unplugged, likely a few days of use | 8 |
| CR1220 coin cell (if the board has a holder) | Keeps the clock running when the battery is flat | 2 |
| USB-C data cable | Flashing and charging | 5 |
| 3D-printed case (later) | Desk stand; files can come in a later milestone | 0-10 |

The enclosure adds three small parts: a hall-effect switch with a small magnet for sleep-on-close, a steel ballast plate of about 125 g, and the printed book case itself. Exact part numbers come from the [enclosure spec](https://claude.ai/artifact/UZZbNnzvWpuXnb7RTkLsLB).

Prices are approximate from memory; the Waveshare page did not list one when checked. Two versions of the board exist with different touch chips (CST328 on V1, CST3530 on V2, printed on the back). The firmware will support both, so either is fine to buy.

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
| Chime from the speaker at the end of each session | Yes | Custom sounds |
| Count of completed pomodoros today | Yes | |
| Streak (days in a row reaching at least 1, or the goal) | Yes | |
| Last 7 days bar chart | Yes | 30-day and per-month views |
| Settings: durations, daily goal, volume, brightness | Yes | |
| Clock from the onboard RTC, set by Wi-Fi time once | Yes | |
| Screen dims while a session runs; tap to wake | Yes | |
| Flip to start (optional; v1 is touch only) | | Yes (motion sensor) |
| Battery level icon | | Yes |
| Wi-Fi setup from the screen instead of in code | | Yes |
| Task labels ("Writing", "Study") per pomodoro | | Yes |
| Export history to phone or microSD | | Yes |
| 3D-printed case | | Yes |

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
| Wrap-ups | Day (8 slots), week folio, month flora calendar, year index |
| Collecting | 9 species to unlock |
| Settings | Focus, short break, long break, long-break interval, daily goal, chime |

### How you control it

| Option | How it works | Recommendation |
| --- | --- | --- |
| Touch + flip | Tap to start, pause and skip; flip the device face-down to start focus, pick it up to pause | Flip is a satisfying ritual and keeps the phone-free habit; ships after the touch basics |
| Touch only | Everything by tap and swipe | Chosen for v1 |
| Touch + physical button | Add one big arcade-style button to the case | Very tactile, but needs wiring and a larger case |

## Screens and UI flow

Screens and flow follow the [UI spec](ui-spec.md): focus plate, short and long break screens, the day, week, month and year wrap-ups, the species collection and settings. The session cycle stays focus, short break, and a long break after every 4th focus (the interval is a setting).

## Data storage and time

History is stored in the ESP32's built-in flash (NVS), so it survives power loss and needs no SD card.

- **Per day:** date and completed pomodoros. We keep a tiny record per plate plus 366 daily summaries, which cover the day, week, month and year wrap-ups and the streak.
- **Settings:** durations, daily goal, volume, brightness, Wi-Fi name and password.
- **Live session:** mode and time left are saved each minute, so a reboot mid-session can offer to resume.
- **Writes:** only at session end, day change and settings change, which keeps flash wear negligible.

"Today" comes from the onboard PCF85063 clock chip. On first boot (and once a day if Wi-Fi is set) the device syncs the time over Wi-Fi (NTP) and writes it to the clock chip. After that it keeps time with Wi-Fi off. The day boundary and time zone are settings (the UI spec proposes a 4 AM day end).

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
| `firmware/src/services/` | Storage, clock, Wi-Fi, sound, lid sensor |
| `firmware/test/` | Unit tests for timer and history, run on the PC |

### How hardware and software work together

The firmware has three layers. The app knows only about pomodoros; services turn chip signals into simple events; only the board file knows pins and chip models.

| App layer | Service | Chip | Bus |
| --- | --- | --- | --- |
| Screens | LVGL (draws screens) | ST7789 LCD | SPI |
| Screens | Touch (taps, swipes) | CST328 / CST3530 | I2C |
| History | Clock (Wi-Fi time sync) | PCF85063 RTC | I2C |
| Timer core | Lid sensor (closed = sleep) | Hall-effect switch + lid magnet | spare GPIO |
| Timer core | Chimes (I2S tones) | PCM5101 + amp + speaker | I2S |
| History | Storage (NVS) | 16 MB flash | in the module |

A LiPo battery and the onboard charger power everything; USB-C charges and flashes.

A typical moment: you tap Start, the touch chip reports it, the Touch service sends "start", the timer core begins a 25-minute focus, and the screen layer starts drawing the plate. When it ends, the timer core tells History (+1 plate, saved to flash) and Chimes (sound), then the screen shows the pressed plate.

## Enclosure

The enclosure is decided: the **"Flora of Focus" book** ([spec](enclosure-spec.md), [mockup](https://claude.ai/artifact/LSFN2wNZi9xUwXH8qeS9bi)). Closed, it looks like a cloth-bound album with riso cover art. It opens like a laptop, with a hinge stop at about 105 degrees, and the landscape screen sits inside the cover. The speaker is behind a contents page.

Closing the book puts the device to sleep: a small magnetic (hall) sensor on a spare GPIO sees a magnet in the lid. The motion sensor can't tell closed from standing upright on a shelf, so it isn't used for this. A steel ballast plate of about 125 g in the base keeps the open book from tipping. Full details are in the [enclosure spec](enclosure-spec.md).

### CAD deliverables

- **Parametric source:** a CadQuery (Python) model with every dimension as a named parameter, so another board means changing a few numbers.
- **STEP file:** opens and edits in Fusion 360, Onshape, FreeCAD or SolidWorks.
- **STL files:** one per printed part, ready to slice and print in PLA with no supports.
- **Preview images** of the assembled case.

A first test print of the hinge section is worth doing to check fit before the final color.

## Milestones

Each milestone ends with something you can flash and try. Milestones 1 to 3 can be built and compiled before the board arrives; 4 onward need it in hand.

1. **Skeleton:** repo, PlatformIO project, board file, README with parts and flashing steps. Compiles in CI.
2. **Timer core:** focus/break state machine and day history, with PC unit tests.
3. **Main screen:** herbarium focus plate drawn stroke by stroke, countdown, controls, day slots, chime.
4. **Bring-up on hardware:** confirm screen, touch (V1 or V2), clock chip and speaker on your board; fix pins if needed.
5. **History and settings:** wrap-ups, streak, settings screen, NVS storage, Wi-Fi time sync. This is v1.
6. **Later features:** Flora of Focus book case with hall-sensor sleep, battery icon, wrap-ups and species unlocks, on-screen Wi-Fi setup, then whatever you want most after a week of use.

## Open questions

Proposed defaults, awaiting your OK:

- [ ] Daily goal: 8 plates
- [ ] Day ends at 4 AM, so late sessions count for the evening before
- [ ] Streak: at least 1 plate a day
- [ ] Soft chime at session end
- [ ] Breaks start on their own; the next focus always waits for a tap (as in the UI spec)
- [ ] Your time zone (needed for the 4 AM day boundary)

# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project status

Flora of Focus: a desk Pomodoro timer (firmware + enclosure CAD) given as a gift. All design decisions were made and building was approved on 2026-12-07. As of 2026-12-09: firmware milestones 1, 2, 3, 5 and 7 (the UI critique) are on `main` (verified in the PC simulator, not yet on hardware); the enclosure was redesigned in 3D Builds on 2026-12-21, replacing the CadQuery CAD; Ali's V2 board has not arrived, so milestone 4 (bring-up) and all measured board dimensions are still pending. A clickable prototype of every screen, rebuilt 2026-12-09 from `main` with the redesign and all 32 plants: https://claude.ai/artifact/FicAh4p8SZPzV8A3tE3rWR (source in the project files, `prototype/src.html` + `build.py`; not in the repo).

Specs in `docs/` are the source of truth and are kept up to date with what is built. The original docs below are the first drafts and may be older; if you change a decision, update the file in `docs/` and tell the owner:

| File | Original |
| --- | --- |
| `docs/plan.md` | https://claude.ai/artifact/FgFSzRVbxHU3GHs8tQMfyu |
| `docs/ui-spec.md` | https://claude.ai/artifact/MuZZvPzdeqDbxx3bv9meWC (mockups: https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH) |
| `docs/enclosure-spec.md` | https://claude.ai/artifact/UZZbNnzvWpuXnb7RTkLsLB (3D mock-up: https://claude.ai/artifact/LSFN2wNZi9xUwXH8qeS9bi) |

## Decided

- **Board:** Waveshare ESP32-S3-Touch-LCD-2.8 (ESP32-S3R8, 16 MB flash, 8 MB octal PSRAM, ST7789 240x320 over SPI, capacitive touch over I2C, PCF85063 RTC, QMI8658 IMU, PCM5101 I2S audio + amp + 8 Ω speaker, LiPo charger, microSD). Two revisions have different touch chips: **CST328 (V1)** and **CST3530 (V2, addr 0x58)**. Ali's board is **V2**; its read path is ported from Waveshare's esp_lcd_touch_cst3530 (PR 4). Firmware must support both. Board outline 73.06 x 50.54 mm; every other board dimension is an estimate until it arrives.
- **UI:** "Risograph herbarium", used **landscape 320x240** (display rotated 90°; touch mapping must match). Palette paper #F6F1E6, riso blue #2F52A0, fluoro orange #FF6A2B, overprint #1E2F5C, tint #758AB9, faint #C9C2B2. Fonts Fraunces + IBM Plex Mono. **Timer digits are final as option B:** ink digits with an orange off-register copy at (+3, +2) behind. Each focus session draws one botanical plate stroke by stroke; finished plates get an off-register orange fill and a "Pressed" stamp. Short break = blue screen, long break = orange folio. Full detail in `docs/ui-spec.md`.
- **UI critique (decided 2026-12-08, built: spec PR 14, drawings PRs 17/18, firmware PRs 22, 23, 26, 29; every screen in `docs/ui/screens.md` is built):** plain timer words on buttons and headers ("Start timer", pause, stop, finish, history, plants, settings); the plant voice stays in titles; two nouns, *session* and *plant*. No dotted preview: Ready shows an empty sheet with a seed, and the plant is named only on the break screen. **32 plants** (common names at most 14 letters, enforced by the generator) in five tiers (common 6, hours and days 6, seasons 8, milestones 6, feats 6), misprints 1 in 25, paw prints 1 in 40; a Plants section (6 pages) and a Plant card. Header text is never a link: Ready has a history / plants / settings button row, other screens a "< timer" button and < > page buttons. History has 4 pages (Today, Week, Month, Year). Bell at the end of focus (thunk with the stamp). Sessions are saved while the clock is unset and re-dated later. Stop is a tap with a question; a 3 s hold is only for erasing all history. Taps are ignored for 400 ms when a new kind of screen opens. Sound setting: soft / loud / off. Ali chose "everything in the critique" as the build scope.
- **Control:** touch only (tap, a 3 s hold only to erase history, horizontal swipe with matching ‹ › buttons). No flip-to-start, no extra physical button. The board's own PWR key (GPIO6) is a power switch only: hold 2 s to save settings and cut the battery (deep sleep on USB).
- **Enclosure:** "Flora of Focus" book that opens like a laptop (hinge stop 105°, screen in the lid, battery/speaker/steel in the base), with the **Library label** cover. Designed in 3D Builds: about **82 × 103 × 32 mm** closed, ~390 g. Six printed parts (two covers with the spine knuckles built in, two page blocks, the notes tray, the label) plus two pin caps. Hidden closing magnets (two 4 × 3 discs over two 4 × 1 discs) and the lid sensor (over a third 4 × 1 disc) above the screen; covers held by front hooks and two brass screws by the spine. The page under the screen has a recess for 51 × 38 mm sticky notes beside the speaker holes (Ali, 2026-12-21; no ribbon bookmark). Battery **604050** (~1500 mAh, 30 g); ballast one 73 × 20 × 12 mm steel bar and one 73 × 40 × 3 mm plate. USB-C plugs straight into the board through the lid's right edge (port position is an estimate). Sleep-on-close uses a **DRV5032AJ hall-effect switch on GPIO18** (active low) over a base magnet, **not the IMU**. Full detail in `docs/enclosure-spec.md` and `enclosure/README.md`.
- **Stack:** PlatformIO + Arduino framework + LVGL 9, with LovyanGFX as the display driver feeding LVGL.
- **Defaults (proposed, owner hasn't objected, used by the firmware):** focus 25, short break 5, long break 15 after every 4th plate; daily goal 8; day ends at 4 AM; streak = at least 1 finished plate per day; soft sound; breaks start on their own, focus always waits for a tap on Ready. Time zone is a setting (sent by the phone during Wi-Fi setup, or chosen on the Device page). Week starts Sunday, 12-hour clock.

## Architecture

Three layers: the app knows only about pomodoros/plates, services turn chip signals into events, and only the board layer knows pins and chip models.

| Folder | Holds |
|---|---|
| `firmware/src/board/` | The single place for pins and chip drivers (display, touch, RTC, power: battery latch GPIO7, PWR key GPIO6, battery ADC GPIO8). Porting to another ESP32-S3 board should mean editing only this. **Pins must be verified against Waveshare's schematic/demo code, never guessed.** |
| `firmware/src/core/` | Timer state machine, plate records, day summaries, streak, species picking. Plain C++17, no Arduino or hardware includes, so it runs in `pio test -e native`. |
| `firmware/src/ui/` | LVGL screens per `docs/ui-spec.md` (Ready is home): `screens.cpp` (timer screens), `history_screens.cpp`, `plants_screens.cpp`, `system_screens.cpp` (Settings, Welcome, Phone setup, Set the time), `plant_text.*`, `plate_view.*`, `widgets.*`, `theme.*`. |
| `firmware/src/ui/assets/` | Generated plates, fonts and sounds. Never edit by hand: change `assets/ui/` and run `tools/ui-assets/` (see `docs/ui/assets.md`). |
| `docs/ui/` | Build reference for the screens: `screens.md` (exact layout of all 26 screens), `build-notes.md` (LVGL recipes, motion, sound, changes from the canvas), mockup sources and renders. |
| `firmware/src/services/` | Clock (SNTP + PCF85063, RTC holds UTC, POSIX TZ), storage (NVS), sound (I2S), lid sensor, Wi-Fi setup portal. |
| `firmware/src/app/` | Glue: routes timer events to screens, sound and storage. |
| `firmware/sim/` | CMake PC simulator: runs the real `app/`, `ui/`, `core/` against LVGL and writes screenshots (see its README). |
| `firmware/test/` | Native unit tests. |
| `enclosure/` | Copy of the 3D Builds model (https://claude.ai/artifact/F78E7h4xcM2EDrLPM4KQFJ), which is the master: `source/`, `print/` (3MF, STL) and `renders/`. Change the design there, then refresh this copy. |

Data and time rules:
- Per-plate record (start time, focus minutes, species, finished bit) for the two newest months that hold plates (the window moves only when a plate lands in a newer month, never on a clock change), plus up to 400 day summaries and one small record per year, in NVS. Also per-plant counts and the queue of met feats/milestones (key "plants") and sessions from an unset clock (key "undat"), re-dated when the clock is set. Flash format version 2 has room for 32 species (32-bit found mask); version 1 migrates on load.
- Flash writes happen only at focus start and pause (a small pending record, so a power cut keeps the session as unfinished), session end, day change and settings change. Don't add per-second writes.
- "Today" comes from the PCF85063 RTC; NTP sets it on first boot and at most daily when Wi-Fi is configured. Day boundary 4 AM local, time zone from settings.
- Closing the book during focus keeps the timer running with the screen off and wakes to chime. Closing it on a break ends the break quietly (no bell) and sleeps, like closing on Ready; a break that began while the book was already closed keeps running. Closing it on Settings leaves Settings.

## Commands

From `firmware/`:
- `pio run -e waveshare_s3_28` build, `pio run -e waveshare_s3_28 -t upload` flash, `pio device monitor` serial log.
- `pio test -e native` PC unit tests for `src/core`.

Note: in Claude Code cloud sessions the PlatformIO registry (api.registry.platformio.org) has been blocked by the network policy, so local builds may fail to install platforms. GitHub Actions builds both environments on every non-docs push and PR; use its results.

## CI

`.github/workflows/firmware.yml` runs native tests and the ESP32-S3 build. Every workflow must skip documentation-only changes: put `paths-ignore` on both `push` and `pull_request` triggers covering at least `**/*.md`, `docs/**` and `LICENSE`. If a check is marked required for merging, pair it with a docs-only no-op job of the same name so doc PRs don't get stuck waiting.

## Milestones

1. Skeleton: folder structure, PlatformIO project, README with parts and flashing steps, CI. (done)
2. Timer core with native unit tests (cycle, plates, day summaries, streak, species unlocks, 4 AM boundary). (done, PR 1)
3. Herbarium screens in LVGL (Ready, Focus, Paused, breaks), chime. (done, PRs 1 and 2)
4. Bring-up on real hardware: screen, touch V1/V2, RTC, speaker, lid sensor; verify pins and landscape rotation. (waiting for the board; V2 touch read path in PR 4)
5. Wrap-ups, species collection, settings, NVS, Wi-Fi time sync, set time by hand. (done, PR 1; since replaced by the milestone 7 screens)
6. Enclosure: design, test print of the hinge, final print. (redesigned in 3D Builds 2026-12-21 on estimated board values, replacing CadQuery revisions 1 to 6; update with measurements, then print)
7. Build the UI critique (PR 14 spec): new words and navigation, hidden plant, 32 plants with their drawings, History and Plants sections. (design side complete: spec PR 14, drawings PR 17, marks PR 18. Firmware done in 4 parts: core and storage PR 22, timer screens PR 23, History PR 26, Plants and Settings PR 29. Done; hardware checks pending with milestone 4)

## Working rules

- Work runs in role threads: UI - Designer, UI - Reviewer, Firmware - Coder, Firmware - Reviewer, Enclosure - CAD Designer, Enclosure - Reviewer.
- **Only the reviewer thread of each area merges PRs** (firmware, UI, enclosure), once all review points in its area are cleared and CI passes. Builders never merge their own PRs. Mark drafts ready first and respect dependency order (UI assets before the firmware that uses them).
- Docs-only changes may be pushed straight to `main` (CI skips them). Keep `docs/`, the READMEs and this file in step with what is merged.

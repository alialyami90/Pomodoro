# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project status

Flora of Focus: a desk Pomodoro timer (firmware + enclosure CAD) given as a gift. All design decisions were made and building was approved on 2026-12-07. The repo holds the folder skeleton (milestone 1); the timer core, screens and CAD are being built next.

Specs in `docs/` are the source of truth in the repo. They mirror the original docs; if you change a decision, update both the file and the linked doc (or tell the owner):

| File | Original |
| --- | --- |
| `docs/plan.md` | https://claude.ai/artifact/FgFSzRVbxHU3GHs8tQMfyu |
| `docs/ui-spec.md` | https://claude.ai/artifact/MuZZvPzdeqDbxx3bv9meWC (mockups: https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH) |
| `docs/enclosure-spec.md` | https://claude.ai/artifact/UZZbNnzvWpuXnb7RTkLsLB (3D mock-up: https://claude.ai/artifact/LSFN2wNZi9xUwXH8qeS9bi) |

## Decided

- **Board:** Waveshare ESP32-S3-Touch-LCD-2.8 (ESP32-S3R8, 16 MB flash, 8 MB octal PSRAM, ST7789 240x320 over SPI, capacitive touch over I2C, PCF85063 RTC, QMI8658 IMU, PCM5101 I2S audio + amp + 8 Ω speaker, LiPo charger, microSD). Two revisions have different touch chips: **CST328 (V1)** and **CST3530 (V2)**. Firmware must support both. Board outline 73.06 x 50.54 mm.
- **UI:** "Risograph herbarium", used **landscape 320x240** (display rotated 90°; touch mapping must match). Palette paper #F6F1E6, riso blue #2F52A0, fluoro orange #FF6A2B, overprint #1E2F5C, faint #C9C2B2. Fonts Fraunces + IBM Plex Mono. Each focus session draws one botanical plate stroke by stroke; finished plates get an off-register orange fill and a "Pressed" stamp. Short break = blue screen, long break = orange folio. Wrap-ups: day, week, month, year. 9 collectible species. Full detail in `docs/ui-spec.md`.
- **Control:** touch only (tap, long-press 0.8 s, horizontal swipe). No flip-to-start, no physical button.
- **Enclosure:** "Flora of Focus" book that opens like a laptop (hinge stop ~105°, screen in the lid, battery/speaker/ballast in the base). Sleep-on-close uses a **hall-effect switch (or reed switch) on a spare GPIO** next to a lid magnet, **not the IMU**. ~125 g steel ballast in the base. LiPo at most 6.5 mm thick. Full detail in `docs/enclosure-spec.md`.
- **Stack:** PlatformIO + Arduino framework + LVGL 9, with LovyanGFX as the display driver feeding LVGL.
- **Defaults (proposed, owner hasn't objected):** focus 25, short break 5, long break 15 after every 4th plate; daily goal 8; day ends at 4 AM; streak = at least 1 finished plate per day; soft chime; breaks start on their own, focus always waits for a tap on Ready. Time zone not yet given: make it a setting.

## Architecture

Three layers: the app knows only about pomodoros/plates, services turn chip signals into events, and only the board layer knows pins and chip models.

| Folder | Holds |
|---|---|
| `firmware/src/board/` | The single place for pins and chip drivers. Porting to another ESP32-S3 board should mean editing only this. **Pins must be verified against Waveshare's schematic/demo code, never guessed.** |
| `firmware/src/core/` | Timer state machine, plate records, day summaries, streak, species picking. Plain C++17, no Arduino or hardware includes, so it runs in `pio test -e native`. |
| `firmware/src/ui/` | LVGL screens per `docs/ui-spec.md` (Ready is home). |
| `firmware/src/ui/assets/` | Generated plates, fonts and sounds. Never edit by hand: change `assets/ui/` and run `tools/ui-assets/` (see `docs/ui/assets.md`). |
| `docs/ui/` | Build reference for the screens: `screens.md` (exact layout of all 18 screens), `build-notes.md` (LVGL recipes, motion, sound, changes from the canvas), mockup sources and renders. |
| `firmware/src/services/` | Display/LVGL glue, touch, clock (SNTP + PCF85063), storage (NVS), sound (I2S), lid sensor. |
| `firmware/test/` | Native unit tests. |
| `enclosure/cad/` | Parametric CadQuery source; `step/`, `stl/`, `renders/` are generated exports. |

Data and time rules:
- Per-plate record (start time, focus minutes, species, finished bit) for the current and last month, plus up to 366 day summaries and one small record per year, in NVS.
- Flash writes happen only at session end, day change and settings change. Don't add per-second writes.
- "Today" comes from the PCF85063 RTC; NTP sets it on first boot and at most daily when Wi-Fi is configured. Day boundary 4 AM local, time zone from settings.
- Closing the book during focus keeps the timer running with the screen off and wakes to chime; closing on Ready or a break sleeps.

## Commands

From `firmware/`:
- `pio run -e waveshare_s3_28` build, `pio run -e waveshare_s3_28 -t upload` flash, `pio device monitor` serial log.
- `pio test -e native` PC unit tests for `src/core`.

Note: in Claude Code cloud sessions the PlatformIO registry (api.registry.platformio.org) has been blocked by the network policy, so local builds may fail to install platforms. GitHub Actions builds both environments on every non-docs push and PR; use its results.

## CI

`.github/workflows/firmware.yml` runs native tests and the ESP32-S3 build. Every workflow must skip documentation-only changes: put `paths-ignore` on both `push` and `pull_request` triggers covering at least `**/*.md`, `docs/**` and `LICENSE`. If a check is marked required for merging, pair it with a docs-only no-op job of the same name so doc PRs don't get stuck waiting.

## Milestones

1. Skeleton: folder structure, PlatformIO project, README with parts and flashing steps, CI. (done)
2. Timer core with native unit tests (cycle, plates, day summaries, streak, species unlocks, 4 AM boundary).
3. Herbarium screens in LVGL (Ready, Focus, Paused, breaks), chime.
4. Bring-up on real hardware: screen, touch V1/V2, RTC, speaker, lid sensor; verify pins and landscape rotation.
5. Wrap-ups, species collection, settings, NVS, Wi-Fi time sync. This is v1.
6. Enclosure CAD (CadQuery source, STEP, STL per part), test print of the hinge, final print.

Milestones 1 to 3 and the CAD can proceed before the board is in hand; 4 needs it.

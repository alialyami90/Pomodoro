# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project status

This repo is the firmware (and later the enclosure CAD) for a desk Pomodoro timer. As of 2026-12-07 it contains no code yet: the design is still being decided. The owner wants each decision made explicitly (options plus a recommendation) and a written plan approved before code. **Do not start firmware code until the UI/UX and enclosure decisions are final** unless the owner says otherwise.

The source of truth for the plan is the "Pomodoro device plan" doc: https://claude.ai/artifact/FgFSzRVbxHU3GHs8tQMfyu

## Decided

- **Board:** Waveshare ESP32-S3-Touch-LCD-2.8 (ESP32-S3, 16 MB flash, 8 MB PSRAM, ST7789 240x320 over SPI, capacitive touch over I2C, PCF85063 RTC, QMI8658 IMU, I2S speaker + amp, LiPo charger, microSD). Two board revisions exist with different touch chips: **CST328 (V1)** and **CST3530 (V2)**. Firmware must support both.
- **Control:** touch only for v1. Flip-to-start (IMU) and a physical button are out of scope for v1.
- **Stack:** PlatformIO + Arduino framework + LVGL 9, with LovyanGFX as the display driver feeding LVGL.
- **v1 scope:** focus 25 / short break 5 / long break 15 after 4 focus sessions; start/pause/skip/reset by touch; draining ring + big countdown colored by mode; tomato icons toward a daily goal; chime at session end; today's count; streak; 7-day bar chart; settings (durations, goal, volume, brightness); RTC clock set via Wi-Fi NTP; screen dims during a session, tap to wake. v1 must work fully with no Wi-Fi.

## Still open

- UI look/theme (decided in a separate brainstorm; the plan's starting point is a calm "tomato garden": almost nothing moves during focus, rewards happen only at session end / goal / streak milestones, no guilt for missed days).
- Enclosure shape (separate brainstorm; starting suggestion is an angled desk wedge with a raised bezel). Board outline is 73.06 x 50.54 mm; thickness, hole positions and port edges are not yet confirmed.
- Daily goal default (8?), streak rule (1 pomodoro vs full goal), auto-start breaks vs tap, chime vs silent default, time zone.

## Planned architecture

Three layers; the app knows only about pomodoros, services turn chip signals into events, and only the board layer knows pins and chip models.

| Folder | Holds |
|---|---|
| `src/board/` | The single place for pins and chip drivers for this board. Porting to another ESP32-S3 board should mean editing only this. |
| `src/core/` | Timer state machine and day history. Plain C++, no Arduino or hardware includes, so it can be unit-tested on a PC. |
| `src/ui/` | LVGL screens (timer is home; history and settings are the other two). |
| `src/services/` | Storage (NVS via Arduino `Preferences`), clock (SNTP + PCF85063), Wi-Fi, sound (I2S tones), touch. |
| `test/` | PC-side unit tests for timer and history. |

Flow example: tap → touch service emits "start" → core starts a focus session → UI drains the ring. On completion core notifies history (+1, saved to flash) and sound (chime), then the UI shows the new tomato.

Data and time rules:
- History is a ring buffer of the last 365 days (date + completed count, ~1.5 KB) in NVS.
- Live session (mode + time left) is saved each minute so a reboot can offer to resume.
- Flash writes happen only at session end, day change and settings change. Don't add per-second writes.
- "Today" comes from the PCF85063 RTC. NTP sets the RTC on first boot and at most daily when Wi-Fi is configured; day rolls over at local midnight using a time-zone setting.

## Commands

No `platformio.ini` exists yet. Once milestone 1 lands, the intended workflow is standard PlatformIO (`pio run`, `pio run -t upload`, `pio test -e native` for the PC unit tests). Update this section with the real environment names when the project is created.

## CI

No workflow exists yet. Every GitHub Actions workflow added to `.github/workflows/` must skip documentation-only changes: put `paths-ignore` on both `push` and `pull_request` triggers covering at least `**/*.md`, `docs/**` and `LICENSE`. If a check is marked required for merging, pair it with a docs-only no-op job of the same name so doc PRs don't get stuck waiting.

## Enclosure CAD (planned)

Parametric CadQuery (Python) model with every dimension as a named parameter, exported to STEP and to STL (front and back shells, printable in PLA/PETG without supports), plus preview images.

## Milestones

1. Skeleton: PlatformIO project, board file, README with parts and flashing steps, compiles in CI.
2. Timer core with PC unit tests.
3. Main screen (ring, countdown, controls, tomato row, chime).
4. Bring-up on real hardware (confirm screen, touch V1/V2, RTC, speaker; fix pins).
5. History, settings, NVS, Wi-Fi time sync. This is v1.
6. Later: flip-to-start, battery icon, on-screen Wi-Fi setup, case.

Milestones 1 to 3 can be built before the board is in hand; 4 onward need it.

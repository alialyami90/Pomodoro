# Flora of Focus

A desk Pomodoro timer that draws one botanical plate per focus session, built into a small cloth-bound "flora book" that opens like a laptop.

- **Board:** [Waveshare ESP32-S3-Touch-LCD-2.8](https://www.waveshare.com/esp32-s3-touch-lcd-2.8.htm), V2 with CST3530 touch (buy the **Touch** version; V1 with CST328 also works)
- **UI:** Risograph herbarium, 320x240 landscape, touch only ([UI spec](docs/ui-spec.md), [screen layouts](docs/ui/screens.md), [clickable prototype](https://claude.ai/artifact/FicAh4p8SZPzV8A3tE3rWR))
- **Enclosure:** Flora of Focus book with the Library label cover, 84 × 108 × 30 mm closed, 3D-printed ([enclosure spec](docs/enclosure-spec.md), [CAD and build guide](enclosure/README.md))
- **Plan and decisions:** [docs/plan.md](docs/plan.md)

## Repository layout

| Path | Holds |
| --- | --- |
| `firmware/` | PlatformIO project (Arduino + LVGL 9 + LovyanGFX). `src/board` pins and drivers, `src/core` timer and history (PC-testable), `src/services` hardware services, `src/ui` screens, `src/app` glue between them, `test/` native unit tests, `sim/` PC simulator that screenshots the real screens |
| `assets/ui/`, `tools/ui-assets/` | Source plates, fonts and sounds, and the generator that writes `firmware/src/ui/assets/` |
| `enclosure/` | Parametric CadQuery source, STEP, STL and renders |
| `docs/` | Plan, UI spec, enclosure spec; `docs/ui/` has exact screen layouts, LVGL build notes and reference renders |

## Parts

| Part | Notes |
| --- | --- |
| Waveshare ESP32-S3-Touch-LCD-2.8 | Touch version. Firmware supports V2 (CST3530) and V1 (CST328) |
| LiPo LP604050, 3.7 V ≈ 1500 mAh, 6 × 40 × 50 mm, MX1.25 2-pin plug | Fits the base; check plug polarity before connecting |
| Hall-effect switch (3.3 V) + neodymium discs (two 4 × 3, three 4 × 1) | Hidden closing magnets and the lid sensor target; sensor on GPIO18 |
| Steel: one 25 × 10 × 76 mm bright bar + 76 × 40 × 3 mm and 20 × 30 × 2 mm plates | Ballast so taps don't tip the book (≈ 230 g) |
| USB-C FPC extension (female socket to 90° male plug) | Brings the port to the book's side edge |
| M2 heat-set inserts and screws, two 3 × 26 mm steel pins, silicone bumpers | Full list in [enclosure/README.md](enclosure/README.md#hardware) |
| USB-C data cable | Flashing and charging |

## Flashing

1. Install [PlatformIO](https://platformio.org/install) (VS Code extension or `pip install platformio`).
2. Plug the board in with a USB-C data cable.
3. From `firmware/`, run `pio run -e waveshare_s3_28 -t upload`, then `pio device monitor` to see the log.
4. If upload fails, hold **BOOT**, tap **RESET**, release **BOOT**, and upload again.

Run the PC unit tests with `pio test -e native`.

## Wi-Fi and the clock

The device uses Wi-Fi only to set its clock: on first power-on, after the clock is lost, and at most once a day after that (only while it sits on Ready). The radio is off the rest of the time. Two trade-offs, accepted for this device:

- The setup network `herbarium-setup` is **open** (no password) for up to 10 minutes while the setup screen is shown. Anyone nearby could join it in that time and enter a network for the device.
- The home Wi-Fi name and password are stored **unencrypted** in the ESP32's flash (NVS namespace `wifi`). Someone with the device and a USB cable could read them. Settings > Device > reset erases history, not the Wi-Fi; flash the firmware with a full erase to remove it.

Without Wi-Fi, the time can be set by hand (Welcome > set time by hand, or tap CLOCK NOT SET on Ready).

## Status

- **Firmware:** milestones 2, 3 and 5 are on `main` and run in the PC simulator: timer core with unit tests, all herbarium screens, wrap-ups, species, settings, NVS storage, Wi-Fi time sync and a set-the-time-by-hand page. V2 touch (CST3530) is supported.
- **UI critique** (PR 14, spec and mockups merged): plain timer words, a hidden plant, 32 plants and History / Plants sections are specified in [docs/ui-spec.md](docs/ui-spec.md); all 32 plant drawings are generated (PR 17). Firmware parts 1 (core and storage, PR 22), 2 (timer screens, PR 23) and 3 (History, PR 26) of 4 are merged; Plants and the new Settings follow in part 4.
- **Firmware hardening** (PRs 13, 15, 16, 19): power key and battery latch, power saving while the screen is dark, loop watchdog, checked flash writes, sanitizer runs in CI. Review status is tracked in issue 12.
- **Waiting on the board** (milestone 4). Check on real hardware:
  - Screen rotation and touch direction, display colours, speaker volume, and which PCM5101 output feeds the amplifier.
  - Lid sensor polarity, and that the lid pin's pull-up holds during light sleep (the book must still wake when opened).
  - Battery latch: on battery alone, press PWR and release it; the board must stay on (GPIO7). Try a short tap too: if the board does not stay on, the latch is set too late and must move earlier (for example into `initVariant()`). Hold PWR for 2 s; it must switch off.
  - Current with the screen on, asleep on Ready and with the lid closed (write the numbers here; if closed-lid life is short, closed-on-Ready moves to deep sleep). Measure the touch chip's own current with the lid closed (it is gated, not asleep).
  - No task-watchdog reset after 10 minutes closed on Ready; note the loop stack figure from the boot log.
  - Battery voltage in the boot log (GPIO8, 3x divider) against a meter.
  - Clock drift with the 12.5 pF crystal load setting, and whether the clock survives a power cut (the RTC may need its own cell).
- **Enclosure:** CAD revision 6 (slimmer, hidden magnets) is complete and passes its checks, built on estimated board dimensions. Measure the board when it arrives, re-run the CAD, and print the hinge test first.

See [docs/plan.md](docs/plan.md#milestones) for the milestone list.

# Flora of Focus

A desk Pomodoro timer that draws one botanical plate per focus session, built into a small cloth-bound "flora book" that opens like a laptop.

- **Board:** [Waveshare ESP32-S3-Touch-LCD-2.8](https://www.waveshare.com/esp32-s3-touch-lcd-2.8.htm) (buy the **Touch** version)
- **UI:** Risograph herbarium, 320x240 landscape, touch only ([UI spec](docs/ui-spec.md))
- **Enclosure:** Flora of Focus book, 3D-printed ([enclosure spec](docs/enclosure-spec.md))
- **Plan and decisions:** [docs/plan.md](docs/plan.md)

## Repository layout

| Path | Holds |
| --- | --- |
| `firmware/` | PlatformIO project (Arduino + LVGL 9). `src/board` pins and drivers, `src/core` timer and history (PC-testable), `src/services` hardware services, `src/ui` screens, `test/` native unit tests |
| `enclosure/` | Parametric CadQuery source, STEP, STL and renders |
| `docs/` | Plan, UI spec, enclosure spec |

## Parts

| Part | Notes |
| --- | --- |
| Waveshare ESP32-S3-Touch-LCD-2.8 | Touch version. V1 (CST328) and V2 (CST3530) touch chips are both supported |
| 3.7 V LiPo, MX1.25 2-pin plug | At most 6.5 mm thick to fit the base |
| Hall-effect switch (3.3 V) + 6 x 2 mm magnets | Sleep when the book closes |
| Steel plate, about 90 x 60 x 3 mm (~125 g) | Ballast so taps don't tip the book |
| M2 heat-set inserts and M2 x 5 screws, 3 mm steel hinge pins, silicone feet | See the enclosure spec for the full list |
| USB-C data cable | Flashing and charging |

## Flashing

1. Install [PlatformIO](https://platformio.org/install) (VS Code extension or `pip install platformio`).
2. Plug the board in with a USB-C data cable.
3. From `firmware/`, run `pio run -e waveshare_s3_28 -t upload`, then `pio device monitor` to see the log.
4. If upload fails, hold **BOOT**, tap **RESET**, release **BOOT**, and upload again.

Run the PC unit tests with `pio test -e native`.

## Status

Milestone 1 (skeleton). See [docs/plan.md](docs/plan.md#milestones) for what comes next.

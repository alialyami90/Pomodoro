# Flora of Focus enclosure

The book is designed in Claude's 3D Builds: **[Flora of Focus enclosure](https://claude.ai/artifact/F78E7h4xcM2EDrLPM4KQFJ)**. It replaced the CadQuery model (revisions 1 to 6) on 2026-12-21, at Ali's request. The old model stays in the git history at `56070af`.

The 3D Builds page is the master: change the design there. This folder holds a copy of it.

| Path | Holds |
| --- | --- |
| `source/` | The model's source, one file per part, plus `main.asm.txt` (the assembly and the board's dimensions) |
| `print/` | `flora_of_focus.3mf` (all printed parts, laid out with print settings) and one STL per part, in print orientation |
| `renders/` | Open, closed and cross-section pictures |

Nothing has been printed yet, and **every board dimension except the 73.06 × 50.54 mm outline is an estimate**. See [Measure the board first](#measure-the-board-first).

## Printed parts

PLA, 0.4 mm nozzle, 0.2 mm layers.

| Part | Colour | Walls / infill | On the bed | What it is |
| --- | --- | --- | --- | --- |
| `back_cover` | blue | 4 / 25 % | Outside down | Underside, three spine knuckles, steel tray, two hooks and the hinge stops |
| `front_cover` | blue | 4 / 25 % | Outside down | Front cover, two spine knuckles, recess for the label |
| `base_pages` | cream | 4 / 25 % | Notes page down | Page block over the battery, speaker and steel; notes recess and sound holes |
| `notes_tray` | blue | 4 / 100 % | Flat | Floor of the notes recess |
| `lid_pages` | cream | 4 / 25 % | Window down | Page block and frame around the screen |
| `label` | cream, orange, blue | 3 / 100 % | Back down | Library label; raised 0.4 mm ink |
| `pin_cap` × 2 | orange | 4 / 25 % | Flat side down | Covers the ends of the hinge pins |

Only the hinge-stop teeth of `back_cover` overhang (about 6 mm²). The label's orange and blue ink sit at the same height, so it needs a multi-colour printer, or paint on the raised parts.

## Hardware

| Hardware | Qty | Notes |
| --- | --- | --- |
| Waveshare ESP32-S3-Touch-LCD-2.8 (V2) | 1 | With its 2030 speaker |
| LiPo 604050, 3.7 V ≈ 1500 mAh, MX1.25 plug | 1 | Check the plug's polarity against the board |
| Steel flat bar 20 × 12 mm, cut to 73 mm | 1 | ≈ 138 g |
| Steel flat bar 40 × 3 mm, cut to 73 mm | 1 | ≈ 69 g, under the battery; insulate with Kapton tape |
| Steel dowel pins 3 × 20 mm | 2 | Hinge |
| Neodymium discs 4 × 3 mm, N52 | 2 | Lid |
| Neodymium discs 4 × 1 mm, N52 | 3 | Base: two meet the lid's magnets, one is the lid sensor's target |
| DRV5032 hall switch, SOT-23 | 1 | GPIO18. Avoid the most sensitive version: the closing magnets, 19 mm away, put about 1.3 mT on it (hand estimate) even with the lid open |
| M2 × 6 mm countersunk brass screws and M2 heat-set inserts | 4 + 4 | Inserts fit 3.2 mm holes, up to 6 mm deep |
| Silicone bumpers 8 × 1.8 mm | 4 | Feet |
| Sticky notes 51 × 38 mm (1.5 × 2 in) | 1 pad | Up to about 20 sheets thick |

There is no USB-C extension any more: the plug goes straight into the board through the lid's right edge. That depends on where the port really is.

## Assembly

1. Glue the notes tray under the rim of the recess. Heat-set two inserts into each page block. Glue the two thick magnets and the hall switch into the lid's pockets, and the three thin discs into the base's. Check that each closing pair attracts before gluing.
2. Lay the board face-down in the lid's pages.
3. Lay the steel bar and plate in the back cover's tray, tape over them, and put the battery and speaker in the base's pages.
4. Bring the covers' knuckles together, slide a pin in from each end and glue on the caps, which keep the pins from sliding out.
5. Feed the battery, speaker and sensor wires through the hollow spine and plug them in.
6. Hook each cover over the front of its page block and fit its two brass screws by the spine.
7. Glue in the label and the feet.

## How the hinge holds

The two covers have five interlocking knuckles, printed as part of them. A 3 mm steel pin runs through the knuckles at each end, tight in the back cover and loose in the front cover, and an orange cap glued over each end keeps it in. Teeth hidden inside the knuckles stop the lid at 105°, where it leans back and rests. The hinge has no friction, so the lid does not stay half open. Each cover is held to its page block by two hooks at the front and two M2 screws by the spine.

## Measure the board first

Change the first three values on the 3D Builds page, and the whole book resizes. The port and the button holes are moved in `lid_pages`.

| Value | Estimate |
| --- | --- |
| `stack`: glass front to the tallest part on the back | 9 mm |
| `board_l`, `board_w` | 73.06, 50.54 mm (published) |
| USB-C port: edge, offset, depth | right edge, centred |
| BOOT and RESET buttons | either side of the port |
| Weight | 38 g; it affects tipping |

## What was checked

Calculated in 3D Builds, not on a print:

- No parts collide anywhere between shut and 105° open.
- Both blue covers are at least 0.9 mm thick everywhere.
- The open book stays put when pushed at the top of the screen with 1.8 N (about 185 g), rocks slightly at 2.0 N and tips at 2.2 N. Revision 6 managed 2.3 N there.
- The closing magnets pull with about 1.1 N.

Print the two covers' knuckles as a hinge test before the full parts.

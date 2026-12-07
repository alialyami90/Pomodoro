# Enclosure: Flora of Focus book

Design spec: [docs/enclosure-spec.md](../docs/enclosure-spec.md). This folder is the parametric CAD for it, revision 1 (not yet test-printed).

![Closed](renders/closed.png)
![Open at the stop](renders/open.png)

| Folder | Holds |
| --- | --- |
| `cad/` | `flora_book.py` (every dimension is a field of `Params`) and `build.py` (checks, exports, renders). |
| `step/` | `flora_of_focus_closed.step` and `flora_of_focus_open.step` assemblies, coloured, with reference board, ballast and battery. |
| `stl/` | One STL per printed part, the cover's four ink layers, and a two-piece hinge test. |
| `renders/` | Preview images, a hinge cross-section and `report.txt` (output of the checks). |

Exports are generated; change `Params` and rebuild rather than editing them by hand.

## Build

```sh
pip install cadquery          # 2.8 tested; VTK renders need libosmesa6 or a display
cd enclosure/cad
python build.py               # checks + STL + STEP + renders (about a minute)
python build.py --checks      # checks only
```

`build.py` exits non-zero if a hard check fails. It checks:

- no two parts (or the board, ballast, battery, speaker, pins) overlap when closed;
- the lid clears the base, spine and contents page at every angle from 0 to the stop, and hits the stop face just past it;
- tip-over: the push into the screen that lifts the front of the book, at screen centre, top row and lid top edge (spec target: 2 N at the lid top edge);
- board stack vs. lid depth, USB-C plug room, and that every part fits a 140 × 125 mm bed.

Current report (defaults): closed 130 × 116 × 29.4 mm including feet and cover relief, about 435 g. The book tips at 3.7 N on the screen centre, 2.8 N on the top row and 2.2 N at the lid's top edge. Full numbers in [renders/report.txt](renders/report.txt).

## Parts

| # | Part | Colour | Print | Notes |
| --- | --- | --- | --- | --- |
| P1 | Base shell | cream | top face down | Tray, open underneath. Magnet pockets, contents recess, speaker grille and ribs, 3 side sound slots, P2 screw bosses. |
| P2 | Back cover board | blue | outer face down, textured plate | Screws to P1 from below (4 × M2 countersunk). Holds the ballast in a shallow recess. |
| P3 | Lid frame | cream | seam face down | Open frame: P4 is its back, P6 its front. Corner magnets, USB-C tunnel, button pinholes. |
| P4 | Front cover board | blue + cream + orange + blue | art up | Layered relief, see below. Glued to P3 and P8 on 4 dowels (1.75 mm filament offcuts). |
| P5 | Lower spine | blue | on its end, **x = 0 end down** | Sloped stop face, two base knuckles, wire passage, flat rear foot. Fixed to P1 with 2 × M2 from inside the tray, plus glue. |
| P6 | Plate bezel | cream | visible face down | Window 58.2 × 43.8, engraved rule and captions. Snaps in on three sides, 2 × M2 on the hinge side. |
| P7 | Contents inlay | cream | flat | Or a printed card, with the dots punched over the speaker holes. |
| P8 | Upper spine | blue | on its end, **x = 0 end down** | The lid's rounded rear edge and its two knuckles. Fixed to P3 with 2 × M2 from inside the frame, plus glue; P4 overlaps it. |
| P9 | Pin cap × 2 | orange | on its end | Press into the counterbores at each end of the spine; they keep the pins in. |
| T1/T2 | Hinge test | blue | as P5/P8 | First 40 mm of P5 and P8: print these first to check the pin fit, the stop and the spine clearance. |

Print settings: PLA (matte for blue parts), 0.4 mm nozzle, 0.2 mm layers, 4 walls, 15 % infill. P5 and P8 stand 130 mm tall on a small footprint: use a brim. The knuckles start with 45° cones so nothing needs support.

### Cover (P4)

`P4_front_cover.stl` is one body: print it on a single-extruder printer with filament changes at heights **2.6 mm (cream), 3.0 mm (orange), 3.4 mm (blue)** above the bed. For a multi-material printer use the four `P4_front_cover_layer_*.stl` files (they share one origin). The art is a placeholder; lines are at least 1.0 mm wide and capitals at least 5 mm tall so the final art can follow the same rules.

## Hardware

| Item | Qty | Notes |
| --- | --- | --- |
| Steel hinge pins, 3 mm × 30 mm | 2 | Slip fit in P5 (3.15 hole), running fit in P8 (3.3 hole). Service: pry off the P9 cap, pull the pin out with pliers or a magnet. |
| Steel flat bar 30 × 8 mm, cut to 104 mm | 1 | Ballast, ≈ 196 g. Sits in P2's recess, in front of the battery. |
| Silicone bumpers 7.9 × 2.2 mm (e.g. 3M SJ5302) | 2 | Under the front corners of P2. The back of the book rests on P5's flat foot. |
| Neodymium discs 6 × 2 mm | 5 | Two pairs at the front corners, plus one in the base under the lid sensor. |
| Hall-effect switch, 3.3 V (or reed switch) | 1 | Glued behind P6 at the front centre, over the fifth magnet. To a spare GPIO. |
| M2 heat-set inserts + M2 screws | 12 | 4 in P1 (for P2), 2 in P3 (bezel), 2 in P5, 2 in P8; screws 5–6 mm, 8 mm for P8. |
| LiPo, ≤ 60 × 50 × 6.5 mm, MX1.25 plug | 1 | Sits behind the ballast. |
| Speaker 2030 (comes with the board) | 1 | Under the grille dots, held by corner ribs. |
| Foam tape, 1 mm | — | Between the board's back and P4. |
| Silicone wire 26–28 AWG, grosgrain ribbon 6 mm | — | Ribbon is glued into the slot at the spine's inner edge. |

## Assembly

1. Heat-set the inserts in P1, P3, P5 and P8. Glue the magnets in (check polarity across the closed book).
2. Screw P5 to P1 and P8 to P3 from the inside, with glue on the joint faces.
3. Glue P4 onto P3 and P8 on its four filament dowels.
4. Put the sensor behind P6's top margin, the board face-down onto P6's locating corners, foam on its back.
5. Lay the ballast in P2, the battery and speaker in P1. Feed the battery and speaker leads through the hollow middle of the hinge (7 mm, an MX1.25 plug passes) into the lid.
6. Bring the halves together, slide the pins in from each end, press the P9 caps in.
7. Plug everything into the board, snap P6 into the lid and fit its two screws.
8. Screw P2 on from below, stick on the feet, lay in P7, glue in the ribbon.

## Measurements still needed (defaults are guesses)

All of these are `Params` fields; change them and rebuild.

| Param | Default | What to measure |
| --- | --- | --- |
| `board_stack` | 8.0 mm | Front of the glass to the tallest part on the back. Up to 8.7 mm fits the 13 mm halves; more makes both halves thicker automatically. |
| `screen_offset` | (0, 0) | Where the visible screen sits relative to the board outline. |
| `usb_side`, `usb_y`, `usb_z` | +X edge, centred, 7.7 mm behind the glass | Which edge the USB-C port is on and its position. |
| `button_holes` | 2 holes ±12 mm from the port | BOOT / RESET / power button positions. |
| `board_mount_holes` | none (board is clamped by P6 + foam) | Only needed if you'd rather screw the board down. |
| `battery` | 60 × 50 × 6.5 | The cell you buy. |
| `BOARD_G` in `build.py` | 35 g | Board weight, for the tip-over check. |

## Known issues in revision 1

- **USB-C reach.** The port is about 26 mm inside the page edge, and a normal plug overmould is taller than the room left by the 13 mm lid. The tunnel suits a slim plug with a long rigid body; otherwise fit a short USB-C extension. Settle once the port position is measured.
- **Wires show at the hinge.** When open, the 7 mm wire passage is visible as a short gap in the gutter between the halves.
- **Bezel screw bosses** in P3 start over the bezel pocket, a 4.5 mm overhang when printing seam-face down. Most printers manage it; add a small support if yours sags.
- **Ballast is heavier than the spec's 125 g** (196 g, total ≈ 435 g), because the lid's centre of mass sits 18 mm behind the hinge at the stop. A lighter bar works if the 2 N target is relaxed: `build.py` reports the tipping force for any `ballast`.
- The cloth crosshatch texture on P5 and P4 is not modelled yet; P2 relies on a textured build plate.

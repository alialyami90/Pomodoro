# Enclosure: Flora of Focus book

Design spec: [docs/enclosure-spec.md](../docs/enclosure-spec.md). This folder is the parametric CAD for it, revision 2 (not yet test-printed).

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

Current report (defaults): closed 130 × 118 × 29.4 mm including feet and cover relief, about 440 g. The book tips at 3.9 N on the screen centre, 2.9 N on the top row and 2.3 N at the lid's top edge (board weight still a guess). Full numbers in [renders/report.txt](renders/report.txt).

## Parts

| # | Part | Colour | Print | Notes |
| --- | --- | --- | --- | --- |
| P1 | Base shell | cream | top face down | Tray, open underneath, flat top. Magnet pockets, speaker grille and ribs, 3 side sound slots, P2 screw bosses. |
| P2 | Back cover board | blue | outer face down, textured plate | Screws to P1 from below (4 × M2 countersunk). Holds the ballast in a shallow recess. |
| P3 | Lid frame | cream | seam face down | Open frame: P4 is its back, P6 its front. Corner magnets, USB-C socket pocket, button pinholes. The bezel pocket is 0.6 mm deeper than P6 so the lid closes over P7. |
| P4 | Front cover board | blue + cream + orange + blue | art up | Layered relief, see below. Glued to P3 and P8 on 4 dowels (1.75 mm filament offcuts). |
| P5 | Lower spine | blue | on its end, **x = 0 end down** | Sloped stop face, two base knuckles, wire passage, flat rear foot (18 mm behind the axis, raised 0.5 mm for a silicone strip). Fixed to P1 with 2 × M2 from inside the tray, plus glue. `P5_lower_spine_with_fin.stl` adds a breakaway stabiliser. |
| P6 | Plate bezel | cream | visible face down | Window 58.2 × 43.8, engraved 0.9 mm rule and 5 mm bold title, 72 × 6 mm recess for the printed caption label. Snaps in on three sides (6 mm × 0.8 mm arms, 0.3 mm catch, about 1 % strain), 2 × M2 on the hinge side. |
| P7 | Contents plate | cream | flat | Tipped on (glued) on top of P1, like a plate in a herbarium. Or a 0.6 mm printed card, with the dots punched over the speaker holes. |
| P8 | Upper spine | blue | on its end, **x = 0 end down** | The lid's rounded rear edge and its two knuckles. Fixed to P3 with 2 × M2 from inside the frame, plus glue; P4 overlaps it. `P8_upper_spine_with_fin.stl` adds a breakaway stabiliser. |
| P9 | Pin cap × 2 | orange | on its end | 3.3 mm peg pressed into the 3.15 pin hole (≈ 0.15 interference) with a drop of CA glue; keeps the pins in. |
| T1/T2 | Hinge test | blue | as P5/P8 | First 40 mm of P5 and P8: print these first to check the pin fit, the stop and the spine clearance. |

Print settings: PLA (matte for blue parts), 0.4 mm nozzle, 0.2 mm layers, 4 walls, 15 % infill. P5 and P8 stand 130 mm tall on a small footprint (about 10:1): print the `_with_fin` versions, or the plain ones with a 6–8 mm brim and mouse ears; snap the fin off afterwards. The knuckles start with 45° cones so nothing needs support. After printing, run a 3 mm drill through P5's pin holes by hand so the pin slips (vertical holes print about 0.1 mm small).

### Cover (P4)

`P4_front_cover.stl` is one body: print it on a single-extruder printer with filament changes at heights **2.6 mm (cream), 3.0 mm (orange), 3.4 mm (blue)** above the bed. For a multi-material printer use the four `P4_front_cover_layer_*.stl` files (they share one origin). The art is a placeholder; lines are at least 1.0 mm wide and capitals at least 5 mm tall so the final art can follow the same rules.

## Hardware

| Item | Qty | Notes |
| --- | --- | --- |
| Steel hinge pins, 3 mm × 30 mm | 2 | Slip fit in P5 (3.15 hole, reamed 3 mm), running fit in P8 (3.3 hole). Service: pry off the P9 cap, pull the pin out with pliers or a magnet. |
| USB-C FPC extension, female socket to 90° male plug, 5–10 cm | 1 | The flat ribbon kind sold for handhelds and Raspberry Pi builds. The socket board goes in the lid's page-edge pocket (modelled 14 × 12 × 5.2 mm, mouth 9.4 × 3.6); the male end plugs into the board. Measure the socket board on arrival and set `usb_socket`. |
| Steel flat bar 30 × 8 mm, cut to 104 mm | 1 | Ballast, ≈ 196 g. Sits in P2's recess, in front of the battery. |
| Silicone bumpers 7.9 × 2.2 mm (e.g. 3M SJ5302) | 2 | Under the front corners of P2. |
| Silicone or felt strip, 0.5 mm, self-adhesive | ~10 × 120 mm | Under P5's flat foot, so the back doesn't scratch or skate. |
| Printed paper caption label, 72 × 6 mm | 1 | "Drawn from life, one quiet hour at a time", risograph or laser print, glued into P6's recess. |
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
4. Glue the USB-C socket board into its pocket from inside the lid. Put the sensor behind P6's top margin, the board face-down onto P6's locating corners, foam on its back, and plug the extension into the board.
5. Lay the ballast in P2, the battery and speaker in P1. Feed the battery and speaker leads through the hollow middle of the hinge (7 mm, an MX1.25 plug passes) into the lid.
6. Bring the halves together, slide the pins in from each end, press the P9 caps in.
7. Plug everything into the board, snap P6 into the lid and fit its two screws.
8. Screw P2 on from below, stick on the feet and the rear strip, glue P7 on top of P1, glue in the ribbon and the caption label.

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

## Known issues in revision 2

- **USB-C plug at the board.** The extension's male plug needs about 1.4 mm of room each side of the port; at the guessed port height there is only 0.9 mm toward the cover. `build.py` warns until `usb_z` is measured; if it's real, the lid grows a little (raise `min_half_t`).
- **Wires show at the hinge.** When open, the 7 mm wire passage is visible as a short gap in the gutter between the halves.
- **Bezel screw bosses** in P3 start over the bezel pocket, a 4.5 mm overhang when printing seam-face down. Most printers manage it; add a small support if yours sags.
- **Ballast is heavier than the spec's 125 g** (196 g, total ≈ 440 g), because the lid's centre of mass sits 19 mm behind the hinge at the stop. Re-run the check with the real board weight.
- **Fonts.** Cover and bezel use DejaVu because Fraunces / IBM Plex Mono couldn't be downloaded here. Set `font_path` to a local Fraunces Italic .ttf before the final export.
- The cloth crosshatch texture on P5 and P4 is not modelled yet; P2 relies on a textured build plate.

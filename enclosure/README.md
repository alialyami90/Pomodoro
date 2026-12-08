# Enclosure: Flora of Focus book

Design spec: [docs/enclosure-spec.md](../docs/enclosure-spec.md). This folder is the parametric CAD for it, revision 6 (library label cover, slimmer book with hidden magnets, merged 2026-12-08 as PR 11): complete and printable, built on estimated board values until the hardware arrives (not yet test-printed).

![Closed](renders/closed.png)
![Open at the stop](renders/open.png)

| Folder | Holds |
| --- | --- |
| `cad/` | `flora_book.py` (every dimension is a field of `Params`) and `build.py` (checks, exports, renders). |
| `step/` | `flora_of_focus_closed.step` and `flora_of_focus_open.step` assemblies, coloured, with reference board, ballast, steel under-plate and battery. |
| `stl/` | One STL per printed part, the cover's four ink layers, a two-piece hinge test, fin variants of P5/P8, and `P7_contents_card_template.dxf` (1:1 outline and speaker dots for the printed contents card). |
| `cad/fonts/` | Fraunces SemiBold Italic and IBM Plex Mono Bold (SIL Open Font License), used for the cover and bezel lettering. |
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

Current report (defaults): closed 84 × 108 × 30.0 mm including feet and cover relief, about 400 g. The lid hugs the board: the bezel pocket is the board plus a 1.5 mm ledge, P3's side walls are 1.6 mm, the closing magnets and lid sensor sit in a 6.3 mm strip above the screen, and the USB-C socket sits in the strip below the board. The rear foot is a 3 mm heel blended into the round of the spine (19 mm behind the axis), and the margin against tipping comes from a stock 25 × 10 mm steel bar instead. The book tips at 3.1 N on the screen centre, 2.3 N on the top row and 2.05 N at the lid's top edge (spec target 2 N). Every STL is a closed, manifold mesh. Full numbers in [renders/report.txt](renders/report.txt).

## Parts

| # | Part | Colour | Print | Notes |
| --- | --- | --- | --- | --- |
| P1 | Base shell | cream | top face down | Tray, open underneath, flat top. Three blind pockets (from below, 1.0 mm deep inside the 1.6 mm top wall, 0.6 mm skin, `magnet_skin`) for 4 × 1 discs: the hall switch's target and one under each lid magnet, sitting over the steel bar. Speaker grille and ribs, 3 side sound slots, two front slots for P2's hooks (0.8 mm of front wall left), two rear P2 screw bosses. |
| P2 | Back cover board | blue | outer face down, textured plate | 2.0 mm. Two 10 mm hooks on its front edge (0.6 mm noses with a 45° underside) catch in slots in P1; two M2 countersunk screws at the rear. Holds the steel bar in a shallow recess. |
| P3 | Lid frame | cream | **cover side down** (so the bezel-screw bosses grow from the bed); iron the top layer, which is the visible page strip | Open frame: P4 is its back, P6 its front. Two 4 × 3 mm magnets in blind pockets (1.9 mm skin on the page, `lid_magnet_skin`, which sets the closing gap) in the strip above the screen, the hall-switch pocket in its front-left corner, USB-C socket pocket below the board with a 45° backstop gusset behind the socket, button pinholes. The bezel pocket is 0.6 mm deeper than P6 so the lid closes over P7. |
| P4 | Front cover board | blue + cream + orange + blue | art up | Layered relief, see below. Glued to P3 and P8 on 4 dowels (1.75 mm filament offcuts). |
| P5 | Lower spine | blue | on its end, **x = 0 end down** | Sloped stop face, two base knuckles, wire passage, rear heel (19 mm behind the axis, blended into the spine's round with a 6 mm radius, raised 0.5 mm for a silicone strip), slot for the bookmark ribbon. Fixed to P1 with 2 × M2 from inside the tray, plus glue. `P5_lower_spine_with_fin.stl` adds a breakaway stabiliser. |
| P6 | Plate bezel | cream | visible face down | Window 58.2 × 43.8, engraved 0.9 mm rule (no title, to keep the frame tight), 50 × 10 mm recess for the printed caption label. No snap arms (they would widen the frame): two hooks on its front edge slide under a lip in P3, then 2 × M2 countersunk on the hinge side (4.6 mm countersink, so the heads sit level with the label recess floor; screw the inserts in P3 to the bottom of their holes), sitting inside the label recess so the paper label hides their heads. |
| P7 | Contents plate | cream | flat | Tipped on (glued) on top of P1, like a plate in a herbarium. Or a 0.6 mm printed card, with the dots punched over the speaker holes. |
| P8 | Upper spine | blue | on its end, **x = 0 end down** | The lid's rounded rear edge and its two knuckles. Fixed to P3 with 2 × M2 from inside the frame, plus glue; P4 overlaps it. `P8_upper_spine_with_fin.stl` adds a breakaway stabiliser. |
| P9 | Pin cap × 2 | orange | on its end | 3.3 mm peg pressed into the 3.15 pin hole (≈ 0.15 interference) with a drop of CA glue; keeps the pins in. |
| T1/T2 | Hinge test | blue | as P5/P8 | First 40 mm of P5 and P8: print these first to check the pin fit, the stop and the spine clearance. |

Print settings: PLA (matte for blue parts), 0.4 mm nozzle, 0.2 mm layers, 4 walls, 15 % infill. P5 and P8 stand 84 mm tall on a small footprint (about 10:1): print the `_with_fin` versions, or the plain ones with a 6–8 mm brim and mouse ears; snap the fin off afterwards. The knuckles start with 45° cones so nothing needs support. After printing, run a 3 mm drill through P5's pin holes by hand so the pin slips (vertical holes print about 0.1 mm small).

### Cover (P4)

`P4_front_cover.stl` is one body: print it on a single-extruder printer with filament changes at heights **2.0 mm (cream), 2.4 mm (orange), 2.8 mm (blue)** above the bed. For a multi-material printer use the `P4_front_cover_layer_*.stl` files (they share one origin). The art comes from `cad/cover_designs.py`, which holds three designs (`cover_design` in `Params`): **label** (chosen: blue cloth with a pasted cream library label, double rule, a small orange ginkgo, *Flora of Focus* in Fraunces italic and VOL. I in orange Plex Mono, and a cream rule round the cover), **cutpaper** (a big orange monstera leaf over a cream fern) and **specimen** (a ginkgo twig on a cream plate). Text is outlined from the bundled fonts. Run `python cover_designs.py 84 85 out/` for flat previews and a stroke-width report (share of area kept at 0.8 mm).

## Hardware

| Item | Qty | Notes |
| --- | --- | --- |
| Steel hinge pins, 3 mm × 26 mm | 2 | Slip fit in P5 (3.15 hole, reamed 3 mm), running fit in P8 (3.3 hole). Service: pry off the P9 cap, pull the pin out with pliers or a magnet. |
| USB-C FPC extension, female socket to 90° male plug, 5–10 cm | 1 | The flat ribbon kind sold for handhelds and Raspberry Pi builds. The socket board goes in the lid's page-edge pocket (modelled 11 × 12 × 5.2 mm, mouth 9.4 × 3.6); the male end plugs into the board. Measure the socket board on arrival and set `usb_socket`. |
| Bright (cold-drawn) steel flat bar 25 × 10 mm, cut to 76 mm | 1 | Ballast, ≈ 149 g, in P2's recess across the front. It has 0.3 mm above it, so buy bright bar (size held to about ±0.1). If you only find hot-rolled bar and it measures over 10.3 mm, set `ballast_recess` to 0.6 + the excess and re-export P2. |
| Steel plate 76 × 40 × 3 mm, plus a 20 × 30 × 2 mm piece | 1 + 1 | ≈ 72 g + 9 g. The plate lies under the battery and the speaker, the small piece on it under the speaker. Cover with Kapton tape. |
| Silicone bumpers 7.9 × 2.2 mm (e.g. 3M SJ5302) | 2 | Under the front corners of P2. |
| Silicone or felt strip, 0.5 mm, self-adhesive | ~10 × 120 mm | Under P5's flat foot, so the back doesn't scratch or skate. |
| Printed paper caption label, 50 × 10 mm | 1 | "Drawn from life, one quiet hour at a time", risograph or laser print, glued into P6's recess. |
| Neodymium discs (N52) 4 × 3 mm, and three 4 × 1 mm | 2 + 3 | The two 4 × 3 go in P3's blind pockets. Two 4 × 1 go in P1 right under them, poles facing so they attract, and the steel bar behind them adds to the pull; the third 4 × 1 goes in P1 under the hall switch. The closing gap is 2.5 mm (1.9 skin + 0.6 skin). Pull estimate for the pair: about 0.9 to 1.3 N (charge model; the low end ignores the bar, the high end counts it as a full plate). Holding the lid shut upside down needs 0.43 N, and the base front lifts at about 2.1 N. Print a small coupon with both skins and try the real magnets before the final print; change `lid_magnet_skin` to tune it. |
| Hall-effect switch, 3.3 V (or reed switch) | 1 | In its pocket in P3's front-left corner, over the 4 × 1 disc in the base, more than 20 mm from the closing magnets. Wired to GPIO18 on the board's 12-pin header (active low). |
| M2 heat-set inserts + M2 screws | 8 | 2 in P1 (for P2), 2 in P3 (bezel), 2 in P5, 2 in P8; screws 5–6 mm, 8 mm for P8. |
| LiPo LP604050 (3.7 V, ≈ 1500 mAh, 6 × 40 × 50 mm, ≈ 30 g) with an MX1.25 plug | 1 | Sits on the steel plate behind the ballast. Check the plug polarity against the board before connecting. |
| Speaker 2030 (comes with the board) | 1 | Under the grille dots, held by corner ribs. |
| Foam tape, 0.5 mm | — | Between the board's back and P4. |
| Silicone wire 26–28 AWG, grosgrain ribbon 10 mm | — | Ribbon is glued into the slot at the spine's inner edge and laid across the gutter, where it covers the wire gap. |

## Assembly

1. Heat-set the inserts in P1, P3, P5 and P8. Drop the two closing magnets into P3's blind pockets and the three 4 × 1 discs into P1's (check each closing pair attracts before gluing), with a dot of glue.
2. Screw P5 to P1 and P8 to P3 from the inside, with glue on the joint faces.
3. Glue P4 onto P3 and P8 on its four filament dowels.
4. Glue the USB-C socket board into its pocket from inside the lid, in the strip below the board, mouth to the side edge. Put the sensor behind P6's top margin, the board face-down onto P6's locating corners, foam on its back, and plug the extension into the board.
5. Lay the steel bar and the under-plate (with the small piece under the speaker) in P2, the battery and speaker in P1. Feed the battery and speaker leads through the hollow middle of the hinge (7 mm, an MX1.25 plug passes) into the lid.
6. Bring the halves together, slide the pins in from each end, press the P9 caps in.
7. Plug everything into the board. Hook P6's front edge under the lip in P3, swing it down, and fit its two screws.
8. Hook P2's front edge into P1's slots, swing it up and fit the two rear screws, stick on the feet and the rear strip, glue P7 on top of P1, glue in the ribbon (across the gutter, over the wires) and the caption label (over the bezel screw heads).

## Estimated values to refine when the board arrives

Waveshare publishes only the 73.06 × 50.54 mm outline for the ESP32-S3-Touch-LCD-2.8 (V2, CST3530 touch, the version Ali has ordered; not yet delivered). Everything below is an estimate, and each is a single named value. When the board arrives, measure it, change the values, run `python build.py`, and check the report. The top line of `renders/report.txt` lists the estimates in use.

| Param (file) | Estimate | Why | What to measure |
| --- | --- | --- | --- |
| `board_stack` (flora_book.py) | 9.0 mm | LCD + touch glass ≈ 4.0, PCB 1.6, tallest back parts (MX1.25 headers, USB-C) ≈ 3.4 | Front of the glass to the tallest part on the back. If it changes, the halves resize themselves (now 13.3 mm each). |
| `usb_side`, `usb_y`, `usb_z` | +X edge, centred, 7.2 mm behind the glass | USB-C on a short edge, mounted on the PCB's back | Which short edge, the offset along it, and the depth behind the glass. |
| `button_holes` | 2 pinholes ±12 mm from the port, 7 mm deep | Next to the port | BOOT / RESET / power button positions (y, z). |
| `screen_offset` | (0, 0) | Visible area centred on the outline | Visible-area centre vs board centre. |
| `board_mount_holes` | none | The board is clamped by P6 + foam, so holes aren't needed | Only if you'd rather screw it down. |
| `BOARD_G` (build.py) | 38 g | Typical 2.8" touch module + PCB | Weigh it: it sets the tip-over margin. |
| `usb_socket` | 11 × 12 × 5.2 mm | Typical FPC USB-C female board | The socket board you buy. |
| USB-C extension and the chin | kept | 11.7 mm of the 19.7 mm chin under the screen exists only for the extension's socket, which keeps the case valid wherever the port turns out to be | If the port is on the +X short edge, a direct side slot can replace the extension, its pocket and the backstop. That takes about 7 mm off the chin and the depth, but needs a 34 mm battery (e.g. LP603450) and a new tip check. |
| `battery` | LP604050, 6 × 40 × 50 mm, ≈ 1500 mAh | Largest common cell that fits the smaller base under the 6.5 mm limit | Only if you buy a different one. |

Surface finish: the cloth look comes from print settings rather than modelled texture. Print P2 face-down on a textured PEI plate, and use the slicer's fuzzy skin (0.2 mm thickness) on the outer walls of P5 and P8. Leave the cover's relief smooth so the ink layers stay crisp.

## Known limits in revision 6

- **Estimated board values** (table above). The checks pass with them; re-run when the board is measured.
- **Wires at the hinge** are covered by the 10 mm bookmark ribbon laid across the gutter.
- **Ballast is heavier than the original concept's 125 g** (149 g bar + 81 g plates, total ≈ 400 g), because the lid's centre of mass sits behind the hinge at the stop and the rear foot is now only a short heel. The tip margin at the lid's top edge is 2.05 N against a 2 N target (2.32 N at the top row of the screen, the highest point anyone taps): weigh the board and battery and re-run. If it comes out short, the cheapest fix is a slightly longer heel (`spine_foot_back`).

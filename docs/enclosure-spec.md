# Flora of Focus enclosure: design spec

> First written as the [Flora of Focus enclosure design spec](https://claude.ai/artifact/UZZbNnzvWpuXnb7RTkLsLB) doc on 2026-12-07. That doc holds the original concept (about 134 × 117 × 28 mm, 125 g ballast). **This file is now the source of truth** and describes the design as built in CAD revision 6 (slimmer book, hidden magnets; merged 2026-12-08, PR 11). Build details, part-by-part print notes and assembly steps are in [enclosure/README.md](../enclosure/README.md).

## Decision

The Pomodoro timer's case is a small cloth-bound field album, **Flora of Focus, Vol. I**. Closed, it is a book with a library-label cover in two risograph inks. Opened like a laptop, it shows the landscape touchscreen inside the front cover and a contents page below. Ali chose this on 8 Dec 2026, after several rounds of exploring.

- **Size:** 84 × 108 × 30.0 mm closed, including the feet and the cover relief; about 400 g. It is bound along its top edge, so the screen is landscape when the book is open on a desk.
- **Screen:** Waveshare ESP32-S3-Touch-LCD-2.8, V2 (CST3530 touch), used landscape (320 × 240), set in the lid. The lid hugs the board: the frame at the sides is the board's own border (about 7 mm) plus a 1.5 mm ledge and a 1.6 mm wall.
- **Stand:** the back cover lies flat on the desk, weighted with steel so taps can't tip it. The lid opens to a hard stop at 105°.
- **Control:** touch only. Closing the book puts the timer to sleep, and opening it wakes it. A hall sensor in the lid, on **GPIO18**, sees a magnet in the base. The motion sensor (IMU) is not used for this.
- **Cover:** the "Library label" design, chosen by Ali on 2026-12-08 (see Look and finish).
- **Palette:** paper `#F6F1E6`, riso blue `#2F52A0`, riso orange `#FF6A2B`, deep ink `#1E2F5C`. This matches the risograph herbarium screen design.
- **Reference model:** [interactive 3D mock-up](https://claude.ai/artifact/LSFN2wNZi9xUwXH8qeS9bi) of the original concept. Its proportions and cover are out of date; the renders in `enclosure/renders/` show the current design.
- **Status:** CAD complete and every hard check passes, but **all board dimensions are estimates** until the real board arrives (stack height, USB-C and button positions, weight). Nothing has been printed yet. Print the hinge test (T1/T2) first.

## Intent and goals

The device is a gift for someone (they/them) who loves tech, coding, fashion, art, plants and cats, and the cute, fun "girlie cyberdeck" trend. It should feel like a crafted art object they're proud to keep on the desk, and it should be fun to use every day.

**Goals**

- It reads as a beautiful book when closed. Opening it to find the garden is the surprise.
- It matches the risograph herbarium screens: two inks on paper, botanical plates, "Pressed." stamps, a flora-book index.
- It stays steady when tapped on a desk.
- It's portable on battery: close it, carry it, open it somewhere else.
- It prints on an ordinary FDM printer with no supports, using flat parts and simple hardware.

**Non-goals**

- Physical controls for the timer. Touch is the only input.
- Water resistance or a rugged build.
- Production at volume. This is a single gift, so hand-finishing is fine.

**Anti-goals**

The result is a failure, even if it works, if any of these happen:

- It looks like a toy, with stuck-on decoration or "tacky" details. Ali rejected the first sketch round for exactly this.
- Anything covers or crowds the screen, or the frame lip gets in the way of tapping.
- The lid wobbles or falls back when tapped.

## Form and dimensions

The book has two halves joined by a hinge along the back long edge. Every size is a field of `Params` in `enclosure/cad/flora_book.py`; the values below are the current defaults.

| Parameter | Value | Notes |
| --- | --- | --- |
| Cover width (along spine) | 84 mm | Board 73.06 mm + 0.3 clearance + 1.5 mm ledge + 1.6 mm wall + 2 mm cover overhang each side |
| Cover depth (front edge to hinge axis) | 89 mm | Closed depth 108 mm with the spine and its rear heel |
| Half thickness | 13.3 mm each | Sized for an estimated 9 mm board stack; the halves resize if the stack changes |
| Cover boards (P2, P4) | 2.0 mm | Overhang the page block by 2 mm, like a real hardback |
| Shell wall | 1.6 mm | Four perimeters at 0.4 mm nozzle |
| Strip above the screen | 6.3 mm | Holds the closing magnets (blind pockets, hidden) and the lid sensor |
| Screen window | 58.2 × 43.8 mm | Active area 57.6 × 43.2 mm + 0.3 mm each side; lip 1.2 mm deep |
| Hinge | Two 3 × 26 mm steel pins in printed knuckles, hollow 7 mm middle for wires | An MX1.25 plug passes through the middle |
| Hinge stop | 105° | Hard stop: the upper spine lands on the lower spine's sloped face |
| Rear foot | A 3 mm heel, 19 mm behind the hinge axis, blended into the spine's round | On a 0.5 mm silicone strip |
| Front feet | 2 silicone bumpers, 7.9 × 2.2 mm | Under the front corners of P2 |
| Ballast | One stock 25 × 10 mm bright steel bar cut to 76 mm (≈ 149 g) + a 76 × 40 × 3 mm under-plate (≈ 72 g) + a 20 × 30 × 2 mm piece under the speaker (≈ 9 g) | Bar across the front of the base (it backs the closing magnets); plates under the battery and speaker |

**Staying upright.** The lid's centre of mass sits behind the hinge at the stop, so the steel in the front of the base does the work (the rear foot is now only a short heel). Target: a 2 N push at the top edge of the open lid doesn't lift the front of the book. Current result: it tips at 3.1 N on the screen centre, 2.3 N on the top row and 2.05 N at the lid's top edge. Weigh the real board and battery and re-run `build.py` before the final print.

## Parts and hardware

Nine printed parts plus two pin caps and a two-piece hinge test. The colour split follows the parts, so a single-colour printer can make it with filament swaps.

| # | Part | Colour | Holds or does |
| --- | --- | --- | --- |
| P1 | Base shell | cream | Tray open underneath: hidden pocket for the lid sensor's target disc, speaker grille, 3 side sound slots, slots for P2's front hooks, two rear P2 screw bosses |
| P2 | Back cover board | blue | Underside of the book; front hooks into P1, two screws at the rear; holds the steel bar |
| P3 | Lid frame | cream | Open frame around the board. Hidden magnet pockets and the lid sensor pocket in the strip above the screen; USB-C socket pocket in the strip below the board |
| P4 | Front cover board | blue + cream + orange | Library-label cover in layered relief, glued to P3 and P8 on dowels |
| P5 | Lower spine | blue | Base knuckles, sloped stop face, wire passage, flat rear foot |
| P6 | Plate bezel | cream | Frames the screen and is the lid's service panel. No snaps: two hooks on its front edge slide under a lip in P3, then 2 × M2 screws on the hinge side, hidden under the caption label |
| P7 | Contents plate | cream | Glued on top of P1 (or a printed card); its dotted leaders sit over the speaker holes |
| P8 | Upper spine | blue | The lid's rounded rear edge and its knuckles |
| P9 | Pin caps × 2 | orange | Press into the pin holes to keep the pins in; pry off to service |

| Hardware | Qty | Notes |
| --- | --- | --- |
| Steel hinge pins, 3 × 26 mm | 2 | |
| Neodymium discs, 4 × 3 mm and 4 × 1 mm | 2 + 3 | Two in the lid strip pull on two thin discs in the base (backed by the steel bar), about 1 N for the pair; one more thin disc in the base under the lid sensor |
| Hall-effect switch, 3.3 V (or reed switch) | 1 | In P3's strip above the screen (front-left corner), wired to GPIO18 on the 12-pin header |
| LiPo LP604050, 3.7 V, ≈ 1500 mAh, 6 × 40 × 50 mm, ≈ 30 g, MX1.25 plug | 1 | Check plug polarity against the board |
| Steel flat bar 25 × 10 mm, cut to 76 mm | 1 | ≈ 149 g |
| Steel plate 76 × 40 × 3 mm + 20 × 30 × 2 mm piece | 1 + 1 | ≈ 72 + 9 g, under the battery and speaker; Kapton tape on top |
| USB-C FPC extension (female socket to 90° male plug, 5–10 cm) | 1 | Brings the port to the lid's side page edge |
| M2 heat-set inserts + M2 screws | 8 | |
| Silicone bumpers 7.9 × 2.2 mm, 0.5 mm silicone strip | 2 + 1 | Front feet and rear foot |
| Speaker 2030 (comes with the board), foam tape, 26–28 AWG wire, 10 mm orange ribbon (covers the wires in the gutter), printed caption label | — | See the enclosure README |

## Electronics integration

The board lives in the lid. The battery, speaker and steel live in the base, and their wires cross the hinge through its hollow middle.

- **Board:** Waveshare ESP32-S3-Touch-LCD-2.8, V2 (CST3530 touch), outline 73.06 × 50.54 mm per the [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8). It is clamped face-down between P6's locating corners and a foam pad on P4, so mounting holes aren't needed. Stack height, port and button positions are estimates (see the README's table) until the board arrives.
- **Orientation:** landscape (320 × 240); firmware sets display rotation and touch mapping to match. Confirm direction on the real board (milestone 4).
- **USB-C:** the board's port is well inside the page edge, so a short FPC extension brings a female socket to a pocket in the lid's side edge, in the strip below the board.
- **Buttons:** BOOT, RESET and power get pinholes in the lid's page edge (positions estimated).
- **Battery:** LP604050 on the steel under-plate, leads through the hinge to the board's MX1.25 header.
- **Speaker:** the included 2030 speaker under P7's dotted leaders (1.5 mm sound holes), plus three side slots so the chime is heard with the book closed.
- **Sleep on close:** hall sensor on GPIO18 (active low) over a thin disc in the base, more than 20 mm from the closing magnets so they can't hold it on. It works in any position, including upright on a shelf or in a bag, which the motion sensor can't tell apart from open. It is also the wake source.
- **Timer while closed:** a running focus keeps counting with the screen off and wakes the board to chime. Closing on Ready sleeps; closing on a break ends it quietly and sleeps.

## Look and finish

The whole object is printed in the screen's two inks on paper. The outside is cloth blue, and the inside is paper.

- **Cover (P4), "Library label":** blue cloth with a pasted cream library label with a double rule, a small orange ginkgo, *Flora of Focus* in Fraunces italic, "VOL. I" in orange IBM Plex Mono, and a cream rule round the cover. Two alternatives (cut-paper monstera, specimen ginkgo) stay in `cover_designs.py`. Lesson from revisions 4 and 5: big flat riso shapes read better than thin-line drawings at relief scale.
- **How the cover is made:** layered relief, one STL with filament changes at 2.0 mm (cream), 2.4 mm (orange) and 2.8 mm (blue), or per-layer STLs for a multi-material printer. Lines and gaps at least 0.8 mm.
- **Cloth texture:** from print settings, not modelled: P2 face-down on a textured PEI plate, fuzzy skin on P5 and P8.
- **Page edges:** layer lines on the cream shells read as a block of pages (0.2 mm layers).
- **Plate bezel (P6):** cream, with an engraved 0.9 mm rule around the window and no title, to keep the frame tight. The caption "Drawn from life, one quiet hour at a time" is a printed paper label in a 50 × 6 mm recess.
- **Contents page (P7):** "Contents" over a list of plates with dotted leaders and an orange "Pressed." stamp.
- **Details:** orange pin caps at the spine ends and an orange ribbon bookmark.

## Printing and assembly

PLA, 0.4 mm nozzle, 0.2 mm layers, 4 walls, 15 % infill, no supports, bed at least 140 × 125 mm. P5 and P8 stand 84 mm tall on end: use the `_with_fin` versions or a brim. Print the hinge test T1/T2 first. Part orientations and the eight assembly steps are in [enclosure/README.md](../enclosure/README.md).

**Acceptance checks:**

- [ ] A firm tap anywhere on the screen doesn't rock the book, move the lid or slide the book.
- [ ] The lid opens to 105° without its rear edge rubbing the lower spine.
- [ ] The lid stays shut when the book is carried upside down.
- [ ] The book sleeps within 2 s of closing and wakes within 1 s of opening.
- [ ] The book stays asleep when closed and stood upright like a book on a shelf.
- [ ] The chime is clearly audible with the book open and with it closed.
- [ ] USB-C, BOOT and RESET can all be reached without opening the case, and a plugged-in cable doesn't pull the lid.

## Approaches considered

The book won because it is the only option that turns the screen's herbarium story into the object itself, while staying easy to print and steady to tap.

| Direction | What it was | Why it didn't win |
| --- | --- | --- |
| **Flora book, laptop-style** (chosen) | Closed album with cover art; opens like a laptop with the screen inside | — |
| Flora book, standing half-open | Same book standing on its edges in a V | Needs a portrait screen (a redo of the locked UI) and wobbles when tapped |
| Flower press | Boards, wing nuts and paper sheets; screen in the top board | Lower viewing angle; less of a reveal |
| Specimen frame | Shadow box with a cream mat and a raised fern | Largest, least portable, and the frame lip is near the screen |
| Overgrown grown shell | Slab swallowed by code-grown roots, vines and flowers | Big wow, but Ali preferred a case that matches the herbarium screens; also heavy on supports |
| Planter / gallery object | Desk planter, slab on a foot, arch | Too safe |
| Desk wedge / mini monitor / pocket pager | First sketch round | Felt tacky and toy-like |

All explorations are kept in the project files under `enclosure/`, and as 3D pages: [herbarium options](https://claude.ai/artifact/GymdaKQM6sG6n7jKjhriR3), [grown shell](https://claude.ai/artifact/NdNoE2fcs7WpnU5igRT2Q1).

## Open questions

**Waiting on the board (Ali's V2 board has not arrived yet)**

- [ ] Board stack: front of the glass to the tallest part on the back (estimate 9.0 mm).
- [ ] USB-C edge, offset and depth behind the glass (estimate: +X edge, centred, 7.2 mm).
- [ ] BOOT / RESET / power button positions.
- [ ] Visible-area centre vs board centre.
- [ ] Board weight (estimate 38 g) and battery weight (estimate 30 g); they set the tip margin.
- [ ] The USB-C FPC socket board as bought (estimate 11 × 12 × 5.2 mm).

Then change the values in `Params`, run `python build.py`, and check `renders/report.txt`.

**Still open with Ali**

- [ ] Printer: bed size and whether it can do multi-colour (decides single STL with filament changes vs per-layer STLs for P4).
- [ ] Whether the cover or the contents page carries the recipient's name or a dedication.

**Decided**

- Cover: Library label (Ali, 2026-12-08).
- Lid sensing: hall switch on GPIO18 over a magnet, not the IMU.
- Closing magnets hidden in blind pockets in the lid strip over base discs backed by the steel bar; hall sensor over its own base disc. Bezel held by front hooks and two screws under the caption label, no side snaps; P2 held by front hooks and two rear screws.
- Battery LP604050 (≈ 1500 mAh, 30 g); one 25 × 10 × 76 mm steel bar plus under-plates; short 19 mm rear heel (rev 6, PR 11).
- Hinge: two short steel pins with pin caps, hollow middle for wires.

**Firmware notes:** landscape rotation for display and touch, matched to the USB-C side. Lid-closed detection on GPIO18 (active low), which is also the wake source. Backlight off and sleep while closed, except a running focus keeps counting and wakes to chime.

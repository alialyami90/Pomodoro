# Flora of Focus enclosure: design spec

> **This file is the source of truth** for what the enclosure should be. The model is the [Flora of Focus enclosure](https://claude.ai/artifact/F78E7h4xcM2EDrLPM4KQFJ) in 3D Builds, made on 2026-12-21 when Ali asked to redesign the case there and drop the CadQuery model (revisions 1 to 6, last in git at `56070af`). The original concept is in the [2026-12-07 doc](https://claude.ai/artifact/UZZbNnzvWpuXnb7RTkLsLB). Parts, printing and assembly are in [enclosure/README.md](../enclosure/README.md).

## Decision

The Pomodoro timer's case is a small cloth-bound field album, **Flora of Focus, Vol. I**. Closed, it is a book with a library-label cover in two risograph inks. Opened like a laptop, it shows the landscape touchscreen inside the front cover and a page with a sticky-note recess below. Ali chose this on 8 Dec 2026, after several rounds of exploring.

- **Size:** about 82 × 103 × 32 mm closed, including the feet and the label's raised ink; about 390 g by calculation. It is bound along its top edge, so the screen is landscape when the book is open on a desk.
- **Screen:** Waveshare ESP32-S3-Touch-LCD-2.8, V2 (CST3530 touch), used landscape (320 × 240), set in the lid. The frame is the page block itself: 78 mm wide around a 73.06 mm board, with no screws showing.
- **Stand:** the back cover lies flat on the desk, weighted with steel so taps can't tip it. The lid opens to a hard stop at 105°.
- **Control:** touch only. Closing the book puts the timer to sleep, and opening it wakes it. A hall sensor in the lid, on **GPIO18**, sees a magnet in the base. The motion sensor (IMU) is not used for this.
- **Cover:** the "Library label" design, chosen by Ali on 2026-12-08 (see Look and finish).
- **Palette:** paper `#F6F1E6`, riso blue `#2F52A0`, riso orange `#FF6A2B`, deep ink `#1E2F5C`. This matches the risograph herbarium screen design.
- **Status:** the 3D Builds model is complete and passes its fit and motion checks, but **all board dimensions except the outline are estimates** until the real board arrives. Nothing has been printed yet. Print the hinge knuckles as a test first.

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

The book has two halves joined by a hinge along the back long edge. The page block and covers follow the board's length, width and thickness, so changing those three numbers resizes the book.

| Parameter | Value | Notes |
| --- | --- | --- |
| Cover | 82 mm along the spine, 102.6 mm deep | 2 mm larger than the pages, like a real hardback |
| Page block | 78 × 72 mm | Board + 4.94 mm and + 21.46 mm |
| Half thickness | Lid 13.6 mm, base 15.6 mm | Lid sized for an estimated 9 mm board stack; the base is 2 mm deeper for the notes and a thicker steel bar |
| Notes recess | 51.8 × 39.4 mm, 2.8 mm deep, with a thumb notch at the back | For a 51 × 38 mm (1.5 × 2 in) pad of about 20 sheets |
| Cover boards | 2.4 mm | |
| Screen window | 58.2 × 43.8 mm | Bevelled; lip 1.2 mm deep |
| Hinge | Two 3 × 20 mm steel pins, five knuckles, hollow middle for wires | Knuckles are part of the covers, so there are no separate spine parts |
| Hinge stop | 105° | Hidden teeth in curved slots |
| Feet | Four 8 × 1.8 mm silicone bumpers | |
| Ballast | Steel bar 73 × 20 × 12 mm (≈ 138 g) + plate 73 × 40 × 3 mm (≈ 69 g) | Bar across the front of the base, plate under the battery |

**Staying upright.** The steel in the front of the base keeps the open book from tipping. By simulation it stays put at 1.8 N (about 185 g) at the top of the screen, rocks slightly at 2.0 N and tips at 2.2 N. Revision 6 managed 2.3 N, against a working target of 2.2 N, so **this version is still slightly below that target**. Weigh the real board and battery first. **Fallback:** a 20 × 40 × 3 mm steel offcut (about 19 g) on the plate beside the battery, under the speaker, brings it to about 2.2 N with no change to the case (reviewer's estimate).

## Parts and hardware

Six printed parts plus two pin caps, down from nine plus two. Colours follow the parts, so only the label needs more than one colour.

| Part | Colour | Holds or does |
| --- | --- | --- |
| Back cover | blue | Underside, spine knuckles, steel tray; front hooks and two brass screws by the spine |
| Front cover | blue | Spine knuckles, smooth face for the label; front hooks and two brass screws by the spine |
| Base pages | cream | Battery, speaker, notes recess, sound holes, side sound slots, pockets for three thin discs |
| Notes tray | blue | Floor of the notes recess, glued under its rim, above the battery |
| Lid pages | cream | Screen frame, board pocket, hidden magnet and sensor pockets, USB-C opening, button pinholes |
| Library label | cream, orange, blue | Pasted on the front cover, 0.6 mm thick with a bevelled edge; blue ink raised 0.4 mm, orange 0.8 mm |
| Pin caps × 2 | orange | Cover the hinge pins |

The hardware list is in [enclosure/README.md](../enclosure/README.md#hardware).

## Electronics integration

The board lives in the lid. The battery, speaker and steel live in the base, and their wires cross the hinge through its hollow middle.

- **Board:** Waveshare ESP32-S3-Touch-LCD-2.8, V2 (CST3530 touch), outline 73.06 × 50.54 mm per the [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8). It sits face-down in the lid's page block, so mounting holes aren't needed. Its thickness, port and button positions are estimates until it arrives.
- **Orientation:** landscape (320 × 240); firmware sets display rotation and touch mapping to match. Confirm direction on the real board (milestone 4).
- **USB-C:** the plug goes straight into the board through a 13 mm wide opening in the lid's right page edge, with no extension. This assumes the port is on that edge; check it on the real board.
- **Buttons:** BOOT and RESET get pinholes in the lid's page edge (positions estimated).
- **Battery:** 604050 on the steel plate, leads through the hinge to the board's MX1.25 header.
- **Speaker:** the included 2030 speaker beside the notes recess under a grid of sound holes, plus side slots so the chime is heard with the book closed.
- **Sleep on close:** hall sensor on GPIO18 (active low) over a thin disc in the base, 19 mm from the closing magnets. It works in any position, including upright on a shelf or in a bag, which the motion sensor can't tell apart from open. It is also the wake source.
- **Timer while closed:** a running focus keeps counting with the screen off and wakes the board to chime. Closing on Ready sleeps; closing on a break ends it quietly and sleeps.

## Look and finish

The whole object is printed in the screen's two inks on paper. The outside is cloth blue, and the inside is paper.

- **Cover, "Library label":** blue cloth with a pasted cream library label: a rule, a small orange ginkgo with veins, *Flora of Focus* in Fraunces italic and "VOL. I" in orange IBM Plex Mono. A fine tooled line runs round the cover.
- **Page edges:** fine grooves on the cream blocks read as a stack of pages.
- **Screen page:** plain cream with a bevelled window and the caption "PL. 25".
- **Notes page:** a recess for sticky notes with a blue floor, "Field notes" in Fraunces italic and a pressed ginkgo. It replaced the contents list at Ali's request (2026-12-21).
- **Details:** orange pin caps at the spine ends and brass screws by the spine. No ribbon bookmark (Ali, 2026-12-21).

## Printing and assembly

PLA, 0.4 mm nozzle, 0.2 mm layers, 4 walls and 25 % infill (the label is solid). Every part lies flat on the bed. Orientations and assembly steps are in [enclosure/README.md](../enclosure/README.md).

**Acceptance checks:**

- [ ] A firm tap anywhere on the screen doesn't rock the book, move the lid or slide the book.
- [ ] The lid opens to 105° without the knuckles rubbing.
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

Then change the board values on the [3D Builds page](https://claude.ai/artifact/F78E7h4xcM2EDrLPM4KQFJ) and check the fit again.

**Still open with Ali**

- [ ] Printer: bed size and whether it can do multi-colour (only the label uses it; a single-nozzle printer makes it with two filament changes).
- [ ] Whether the cover or the notes page carries the recipient's name or a dedication.

**Decided**

- Cover: Library label (Ali, 2026-12-08).
- Lid sensing: hall switch on GPIO18 over a magnet, not the IMU.
- Closing magnets hidden in the lid pages over thin discs in the base; hall sensor over its own disc. Covers held by front hooks and two brass screws each by the spine.
- 3D Builds replaces CadQuery as the design tool (Ali, 2026-12-21).
- Battery 604050 (≈ 1500 mAh, 30 g); one steel bar and one plate.
- Hinge: two short steel pins with orange caps, hollow middle for wires.

**Firmware notes:** landscape rotation for display and touch, matched to the USB-C side. Lid-closed detection on GPIO18 (active low), which is also the wake source. Backlight off and sleep while closed, except a running focus keeps counting and wakes to chime.

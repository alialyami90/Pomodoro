# Flora of Focus enclosure: design spec

> Mirrored from the [Flora of Focus enclosure design spec](https://claude.ai/artifact/UZZbNnzvWpuXnb7RTkLsLB) doc on 2026-12-07. If the two disagree, update both.

## Decision

The Pomodoro timer's case is a small cloth-bound field album, **Flora of Focus, Vol. I**. Closed, it is a book with botanical cover art in two risograph inks. Opened like a laptop, it shows the landscape touchscreen inside the front cover and a contents page below. Ali chose this on 8 Dec 2026, after several rounds of exploring.

- **Size:** about 134 × 117 × 28 mm closed, including the spine and feet. It is bound along its top (long) edge.
- **Screen:** Waveshare ESP32-S3-Touch-LCD-2.8, used landscape (320 × 240), set in the lid.
- **Stand:** the back cover lies flat on the desk, weighted with a steel plate so taps can't tip it. The lid opens to a hard stop at about 105°.
- **Control:** touch only. Closing the book puts the timer to sleep, and opening it wakes it. A magnetic sensor detects the closed lid.
- **Palette:** paper `#F6F1E6`, riso blue `#2F52A0`, riso orange `#FF6A2B`, deep ink `#1E2F5C`. This matches the risograph herbarium screen design.
- **Reference model:** [interactive 3D mock-up](https://claude.ai/artifact/LSFN2wNZi9xUwXH8qeS9bi). Its proportions and labels are indicative, and this spec wins where they differ.
- **Status:** nothing here has been tested on hardware. The hinge geometry and the tip-over margin are the first things to prove in CAD and with a test print.

### Changes made in CAD revision 1 (2026-12-07)

The CAD in `enclosure/` proved the hinge and tip-over numbers and changed a few things. Where this list and the rest of the spec disagree, this list wins.

- **Size:** 84 × 117 × 31.4 mm closed, including feet and the cover relief; ≈ 350 g. The lid hugs the board: the board's own border (about 7 mm each side of the picture) plus a 1.5 mm ledge, a 1.6 mm wall and the 2 mm cover overhang is all the frame left at the sides. Magnets and the lid sensor sit in a 6.3 mm strip above the screen; the bezel has no snaps (two front hooks under a lip in P3, two screws on its hinge edge). Each half is 14 mm thick, sized for an estimated 9 mm board stack (to be measured).
- **Battery:** LP604050 LiPo (6 × 40 × 50 mm, ≈ 1500 mAh), on a 70 × 40 × 3 mm steel plate that also runs under the speaker.
- **Hinge split:** the hinge zone is two blue parts printed on end: **P5 lower spine** (base side: sloped stop face, two end knuckles, flat rear foot) and a new **P8 upper spine** (lid side: the rounded rear edge and two knuckles). P1 and P3 stop at the joint and carry no knuckles. This makes every part print without supports and makes the whole spine blue cloth.
- **Lid:** P3 is an open frame; P4 is its back (glued on 1.75 mm filament dowels) and P6 its serviceable front. The board is clamped between P6's locating corners and a foam pad, so mounting holes are optional.
- **Pins:** two 3 × 30 mm pins, slip fit, held in by two new orange press-in caps (**P9**) at the spine ends. Pry a cap off to pull a pin.
- **Wires:** the hinge middle is a 7 mm hollow (an MX1.25 plug passes) with radial exits into the lid and the base.
- **Stability:** a 2 N push at the lid's top edge needs ≈ 180 g of steel (two 12 × 9 × 62 mm bars across the front of the base plus the plate under the battery and speaker), not 125 g; it tips at 2.11 N, about 5 % margin. The rear of the book rests on P5's flat foot, which reaches 28 mm behind the hinge axis on a 0.5 mm silicone strip; two silicone bumpers (7.9 × 2.2 mm) carry the front.
- **Lid sensor:** it sits behind the bezel at the front centre over its own (fifth) base magnet, away from the corner magnets so they can't hold it on.
- **USB-C:** the board's port is ≈ 26 mm inside the page edge, so a short USB-C FPC extension brings a female socket to a pocket in the lid's side page edge, in the strip below the board so the side margins stay narrow.
- **Cover art:** Ali chose the library label (2026-12-08): blue cloth, a pasted cream label with a double rule, a small orange ginkgo, *Flora of Focus* in Fraunces italic and VOL. I in orange Plex Mono, and a cream rule round the cover. Two alternatives stay in `cover_designs.py`. Lines and gaps at least 0.8 mm.
- **Contents page:** P7 is glued on top of the base (a tipped-in plate) instead of sitting in a recess, which couldn't print; the lid's bezel sits 0.6 mm deeper to close over it.
- **Bezel text:** no title (dropped to keep the frame tight); the caption is a printed paper label in a recess, because engraved text that small won't print.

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

The book has two halves joined by a hinge along the back long edge. It is bound along its top edge like a botanist's field album. That's why the screen is landscape when the book is open on a desk. All sizes below are parameters in the CAD model. The defaults are starting points until the board and battery are measured. The lid thickness is the number most likely to grow.

| Parameter | Default | Notes |
| --- | --- | --- |
| Book width (along spine) | 130 mm | Board is 73.06 mm wide, so this leaves margin around the plate |
| Book depth (front to hinge axis) | 100 mm | Board is 50.54 mm tall in landscape |
| Base half thickness | 13 mm | About 8 mm of clear height inside for battery, speaker and ballast |
| Lid half thickness | 13 mm | About 8 mm of clear height inside; grows if the board stack is thicker (to be measured) |
| Cover board thickness | 2.6 mm | Overhangs the page block by 2 mm on three sides, like a real hardback |
| Shell wall | 1.6 mm | Four perimeters at 0.4 mm nozzle |
| Hinge axis | At the seam, on the rear face | Mid-height of the closed book |
| Lid rear edge | Quarter-round, radius 13 mm about the axis | The upper half of the spine; it is part of the lid |
| Spine shell (P5) | Quarter-round, inner radius 13.4 mm, outer 15 mm | The lower half of the spine; fixed to the base; flat at desk level |
| Base rear face | Sloped 15° forward, top to bottom | Clearance for the lid's rear edge; the lid lands on it as the hard stop |
| Hinge stop | 105° | Hard stop, not friction |
| Screen window | 58.2 × 43.8 mm | Active area 57.6 × 43.2 mm + 0.3 mm each side |
| Window lip depth | ≤ 1.2 mm | Keeps edge taps easy |
| Screen centre | 4 mm above lid centre | Leaves room for the caption under the plate |
| Ballast | Steel plate, about 90 × 60 × 3 mm (≈ 125 g) | In the front half of the base |
| Feet | 4 silicone dots, 8 mm × 1.5 mm | Under the back cover; stop sliding |
| Closed size | ≈ 134 × 117 × 28 mm | Including cover overhang, spine and feet |

**Opening.** The lid swings up and back about the hinge axis. Its rounded rear edge rolls down into the spine shell behind the base, which is why the upper half of the spine belongs to the lid and only the lower half is fixed to the base. Closed, the two halves meet with a 2 mm step, like the joint groove of a real hardback. The lid stops at 105°, which tilts the screen about 15° back from vertical. Two magnet pairs at the front corners hold it shut.

**Staying upright.** The board makes the lid the heavy half, so an unweighted base would rock backward under a tap. Three things prevent that: the steel ballast in the front of the base, the spine shell that extends the footprint 15 mm behind the hinge, and the feet. Target: a 2 N push at the top edge of the open lid doesn't lift the front of the book. Weigh the real parts and adjust the ballast before the final print.

## Parts and hardware

There are seven printed parts and a short list of off-the-shelf hardware. The colour split follows the parts, so a single-colour printer can make it with filament swaps between parts.

| # | Part | Material / colour | Holds or does |
| --- | --- | --- | --- |
| P1 | Base shell | PLA, paper cream | A tray open at the bottom. Holds the battery, speaker, ballast, magnets and two hinge knuckles. Recess on top for the contents inlay; sloped rear face |
| P2 | Back cover board | PLA, riso blue (matte) | Underside of the book and the base's service panel. Screws to P1 from below, where the screws don't show |
| P3 | Lid shell | PLA, paper cream | A tray open toward the inside of the book. Holds the board, magnets, lid sensor and the middle hinge knuckle. Its rear edge is the upper half of the spine |
| P4 | Front cover board | PLA, riso blue + cream + orange | Cover art (see Look and finish). Glued to P3 on locating pins, so no fasteners show on the cover |
| P5 | Spine shell | PLA, riso blue | Lower half of the spine, fixed to P1. Hides the hinge and extends the footprint behind it |
| P6 | Plate bezel | PLA, paper cream | Frames the screen and is the lid's service panel. Snap-fit tabs on three sides, plus two M2 screws on the hinge-side edge |
| P7 | Contents inlay | Printed card, or PLA cream | The contents page on the base. Its dotted leaders sit over the speaker holes |

| Hardware | Qty | Notes |
| --- | --- | --- |
| Steel hinge pins, 3 mm Ø × ~30 mm | 2 | One at each end. The middle knuckle has no pin, so the wires can pass through it |
| Steel plate, about 90 × 60 × 3 mm | 1 | Ballast, ≈ 125 g. Any flat steel of similar weight works |
| Silicone feet, 8 mm × 1.5 mm, self-adhesive | 4 | Under P2 |
| Neodymium disc magnets, 6 × 2 mm | 4 | Two pairs at the front corners; glued into pockets |
| Magnetic lid sensor | 1 | A 3.3 V Hall-effect switch or a reed switch, placed in the lid over one base magnet |
| M2 heat-set inserts + M2 × 5 screws | ~10 | Board mounting, P2 and P6. Inserts sit in bosses, not in the 1.6 mm walls |
| Silicone wire, 26–28 AWG | ~50 cm | Battery and speaker leads through the hinge; sensor leads |
| Grosgrain ribbon, 6 mm, orange | 15 cm | Bookmark, glued into the spine |
| LiPo cell, 3.7 V, MX1.25 plug | 1 | At most 6.5 mm thick (Open questions) |

## Electronics integration

The board lives in the lid. The battery and speaker live in the base, and their wires cross the hinge through the spine.

- **Board:** Waveshare ESP32-S3-Touch-LCD-2.8 (V2, CST3530 touch; check the label on the back), outline 73.06 × 50.54 mm per the [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8). It sits in the P3 tray on M2 bosses with the screen facing the open side, and P6 closes over it. The thickness and mounting-hole positions still need to be measured.
- **Orientation:** the display is used rotated, so firmware sets display rotation and touch mapping to landscape (320 × 240). There are two possible landscape rotations, and they put the USB-C port on opposite sides. Pick the rotation on purpose once the port's edge is known.
- **USB-C:** the port exits through a slot in the lid's page edge, where the board's port lands. A cable plugged into the raised lid pulls on it, so use the side that lets the cable drop straight down, with a right-angle plug. If the cable still tugs the lid, fit a short USB-C extension to a socket in the base instead.
- **Battery:** a flat LiPo in the base, at most 6.5 mm thick. The base is wide, so a large flat cell fits, for example the 6 × 50 × 60 mm class (roughly 2000 mAh or more). The leads run through the hinge to the board's MX1.25 battery header.
- **Ballast:** the steel plate sits beside the battery in the front half of the base, not stacked on it. It stays in the base, away from the board's antenna in the lid.
- **Speaker:** the included 8 Ω 2 W 2030 speaker sits in a pocket under P7. The dotted leaders on the contents page are 1.5 mm sound holes. Three 1.5 × 12 mm slots in the base's side page edge open from the same pocket, so the chime is audible while the book is closed.
- **Buttons:** BOOT and RESET get pinholes in the lid's page edge. The power-control button gets a pin-press through the page edge too.
- **Wires across the hinge:** the middle knuckle is hollow with a 4 mm channel and carries no pin. The leads go through it with a 20 mm service loop, so they flex at the axis and never get pinched.
- **Sleep on close:** a magnetic sensor in the lid's front corner sits over one of the base's closing magnets and connects to a spare GPIO on the board's 12-pin header. When it reads "closed", the firmware turns off the backlight and sleeps. When it reads "open", it wakes. This works in any position, including upright on a shelf or in a bag, which the motion sensor alone can't tell apart from open.
- **Timer while closed:** a running timer keeps counting in sleep and wakes the board just long enough to chime.
- **RTC backup:** if a coin cell is used for the PCF85063 RTC, it goes in the base next to the battery.

## Look and finish

The whole object is printed in the screen's two inks on paper. The outside is cloth blue, and the inside is paper.

- **Cover cloth:** matte riso blue `#2F52A0`. P2 prints outer-face down on a textured build plate, which gives it a cloth-like grain. P5 and the blue areas of P4 get a fine 0.3 mm crosshatch modelled into the surface.
- **Page edges:** the layer lines on the sides of the cream shells read as a block of pages. A 0.2 mm layer height gives the best effect.
- **Cover art (P4):** a botanical plate in a cream panel. It has orange flower heads and a fern, blue line-drawn stems over them, and a blue band at the bottom with *Flora of Focus* in Fraunces italic and "VOL. I" in IBM Plex Mono. The art in the mock-up is a placeholder, and the final artwork gets designed separately.
- **How the cover is made:** printed as layered relief with filament swaps at set heights: blue base, cream panel at +0.4 mm, orange shapes at +0.8 mm, blue linework at +1.2 mm. The slight overlaps read as risograph misregistration. Relief has limits: every line must be at least 0.8 mm wide and capital letters at least 5 mm tall. The artwork has to be drawn bold to suit, and the small tagline "A herbarium of quiet hours" is left off.
- **Alternative cover:** a plain blue cover wrapped in a real risograph-printed paper dust jacket. This keeps fine linework and small type, including the tagline.
- **Plate bezel (P6):** cream, with a thin blue rule around the screen. It carries only text that is always true: "FLORA OF FOCUS" above the screen and "Drawn from life, one quiet hour at a time" below. Plate numbers and plant names change every session, so they appear only on the screen.
- **Contents page (P7):** "Contents" over a decorative list of plates and times, with dotted leaders, plus an orange "Pressed." stamp in the corner. As a printed card (recommended, for crisp type), the dot holes are punched to line up with the speaker holes below.
- **Details:** orange headbands at both ends of the spine, and an orange ribbon bookmark that peeks out of the closed book.

## Printing and assembly

The target is that every part prints flat on the bed with no supports, on any FDM printer with a bed of at least 140 × 125 mm. That is a design target to confirm in CAD, not yet a fact. The parts most likely to need care are the hinge knuckles and the spine shell P5, which probably prints standing on its end.

**Print settings:** PLA (matte for the blue parts), 0.4 mm nozzle, 0.2 mm layers, 4 walls, 15% infill. The shells print with their closed face on the bed. The hinge knuckles are horizontal holes with a teardrop top. Print the hinge section alone first, as a short test piece, to check the fit, the 105° stop and the clearance of the lid's rear edge.

**Deliverables from CAD:** a parametric source file (CadQuery or OpenSCAD), plus STEP for the assembly and one STL per part.

**Assembly order:**

1. Press the M2 heat-set inserts into the bosses in P1 and P3. Glue the magnets into their pockets, and check the polarity across the closed book.
2. Glue the front cover P4 onto P3 on its locating pins. Glue the spine shell P5 onto P1.
3. Fit the lid sensor into its pocket in P3. Mount the board in P3 with M2 screws, screen facing the open side.
4. Fit the speaker, battery and steel plate into P1. Route the battery and speaker leads through the hollow middle knuckle, leaving the service loop.
5. Join P1 and P3 with the two hinge pins, one from each end.
6. Plug the battery, speaker and sensor into the board. Check that it powers on, that the lid stops at 105°, and that closing the lid is detected.
7. Snap the bezel P6 over the screen and fix its two screws.
8. Screw the back cover P2 on from below and stick on the feet. Glue in the ribbon, then lay in the contents inlay P7.

**Acceptance checks:**

- [ ] A firm tap anywhere on the screen doesn't rock the book, move the lid or slide the book.
- [ ] The lid opens to 105° without its rear edge rubbing the spine shell.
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

## Open questions and builder calls

**Needed from Ali before CAD is final**

- [ ] Board thickness (front of glass to tallest part on the back) and the mounting-hole positions. Calipers or a photo of the back with a ruler both work.
- [ ] Which edge the USB-C port and the three buttons sit on.
- [ ] The weight of the board, if a kitchen scale is handy. It sets how much ballast the base needs.
- [ ] Battery choice: a size and capacity, or let the builder pick a cell that fits under 6.5 mm.
- [ ] Cover art: who designs the final artwork, and whether it carries the recipient's name or a dedication.
- [ ] Cover method: bold layered relief print, or a risograph paper dust jacket with finer detail.
- [ ] Printer: bed size, and whether it can do multi-colour (affects how P4 is printed).

**Builder calls (decided, can be revisited)**

- Hinge: printed knuckles on two short 3 mm steel pins, with the middle knuckle hollow for wires. The lid's rounded rear edge is the upper spine, and it lands on the base's sloped rear face as the stop.
- Stability: steel ballast in the front of the base, spine shell as a rear footprint, silicone feet.
- Lid sensing: a magnetic switch over a closing magnet, not the motion sensor.
- Magnets: 6 × 2 mm discs, two pairs at the front corners.
- Fixings: front cover glued, back cover screwed from below, bezel snap-fit with two screws.
- Contents page: printed card inlay, with holes punched over the speaker.

**Firmware notes for the plan:** landscape rotation for the display and touch, in the rotation chosen for the USB-C side. Lid-closed detection from the magnetic sensor on a GPIO, which also serves as the wake source. Backlight off and sleep while closed. The timer keeps running while closed and wakes the board to chime.

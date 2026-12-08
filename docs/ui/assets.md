# UI assets: what exists and how to use it

Everything in `firmware/src/ui/assets/` is generated. Change the sources and re-run the tools instead of editing it.

| Generated file | From | Tool |
| --- | --- | --- |
| `herb_species.h/.c` | `assets/ui/species/species.js` | `node tools/ui-assets/build-plates.js` |
| `herb_images.h`, `img/*.c` | same | same |
| `herb_fonts.h`, `fonts/*.c` | `assets/ui/fonts/` | `python3 tools/ui-assets/build-fonts.py` |
| `herb_sounds.h`, `sounds/*.c` | synthesised | `python3 tools/ui-assets/build-sounds.py` |
| `docs/ui/reference/*.png`, `layout.json` | `docs/ui/mockups/*.dc.html` | `node tools/ui-assets/render-mockups.js` |

The Node tools need Playwright with Chromium (`npm i -D playwright && npx playwright install chromium`). The Python tools need `fonttools brotli numpy` and Node's `lv_font_conv` (`npm i -g lv_font_conv`).

`tools/ui-assets/lvgl-smoke/run.sh` builds LVGL 9.2 and the generated assets with the host gcc and renders a Focus-like frame to `docs/ui/reference/lvgl-smoke.png` (`lvgl-smoke-stamp.png` is a zoomed crop showing the stamp rotated −14° with live text): a quick check that masks, strokes, fonts and the rotated stamp work in real LVGL.

All `.c` files that use LVGL are wrapped in `#if __has_include("lvgl.h")`, so the firmware still builds before LVGL is added to `lib_deps`.

## Species and plates

`herb_species.h` (plain C, no LVGL) holds, for each of the 32 plants, in the order of `herb_species_id_t`:

- `latin`, `common`, `rule_text` (the hint word on a locked Plants cell), the find rule (`rule`, `rule_value`, see the comments in `herb_species.h`; an hour window is stored as from × 100 + to) and `tier` (which Plants page). The enum index is what a plate record stores; never reorder it, only append.
- `strokes`: the drawing as polylines, in drawing order. Points are in tenths of a plate unit, inside the 100 x 130 plate box. Multiply by the plate's scale to get screen pixels (large plate: 1.24, so `px = v * 124 / 1000`). One stroke can hold several sub-paths (monstera's veins); the generator writes the largest count as `HERB_MAX_SUBPATHS` into `herb_species.h`, so the firmware sizes its buffers to draw every plant in full. `len10` gives each stroke's ink length, and the species' total, so the drawing can grow by length.

The flattening keeps segments at or under 1.5 units (about 2 px on the large plate). The build checks the polylines against the original SVG paths and fails if they differ.

| Plant index | id | Tier | Hint | Strokes | Ink length (units) |
| --- | --- | --- | --- | --- | --- |
| 0 | focalis | common | ANY SESSION | 9 | 524 |
| 1 | fern | common | ANY SESSION | 17 | 726 |
| 2 | monstera | common | ANY SESSION | 4 | 392 |
| 3 | daisy | common | ANY SESSION | 15 | 543 |
| 4 | tulip | hours | MORNINGS | 3 | 310 |
| 5 | lavender | hours | EVENINGS | 21 | 552 |
| 6 | ginkgo | milestones | 30 SESSIONS | 5 | 336 |
| 7 | typha | milestones | 100 SESSIONS | 6 | 521 |
| 8 | nepeta | feats | 7-DAY STREAK | 10 | 514 |
| 9 | clover | common | ANY SESSION | 8 | 465 |
| 10 | ivy | common | ANY SESSION | 11 | 499 |
| 11 | morningglory | hours | EARLY | 8 | 453 |
| 12 | sunflower | hours | NOON | 24 | 805 |
| 13 | chamomile | hours | TEA TIME | 37 | 777 |
| 14 | poppy | hours | WEEKENDS | 9 | 444 |
| 15 | cherry | seasons | SPRING | 30 | 686 |
| 16 | crocus | seasons | SPRING | 8 | 481 |
| 17 | strawberry | seasons | SUMMER | 12 | 534 |
| 18 | waterlily | seasons | SUMMER | 10 | 555 |
| 19 | toadstool | seasons | AUTUMN | 8 | 490 |
| 20 | maple | seasons | AUTUMN | 4 | 537 |
| 21 | snowdrop | seasons | WINTER | 9 | 450 |
| 22 | holly | seasons | WINTER | 10 | 527 |
| 23 | fiddle | milestones | 10 SESSIONS | 7 | 312 |
| 24 | bamboo | milestones | 250 SESSIONS | 11 | 582 |
| 25 | bonsai | milestones | 500 SESSIONS | 9 | 570 |
| 26 | yarrow | milestones | 1000 SESSIONS | 13 | 751 |
| 27 | sweetpea | feats | NO SKIPS | 12 | 404 |
| 28 | resfern | feats | COMEBACK | 12 | 546 |
| 29 | bluebell | feats | LONG FOCUS | 9 | 524 |
| 30 | edelweiss | feats | GOAL DAY | 13 | 577 |
| 31 | forgetmenot | feats | 30 DAYS | 7 | 778 |

### Images (A8 masks)

`herb_images.h` declares one A8 (alpha-only) mask per species, size and kind, gathered in `herb_plate_images[species]`. An A8 image takes its colour from the style's `image_recolor`, so the same mask prints blue on paper and paper on the blue break screen:

```c
lv_obj_t *img = lv_image_create(parent);
const herb_mask_t *m = &herb_plate_images[sp].l_line;
lv_image_set_src(img, m->img);
lv_obj_set_pos(img, frame_x + m->x, frame_y + m->y);   /* masks are cropped; x, y place them in the frame */
lv_obj_set_style_image_recolor(img, lv_color_hex(0x2F52A0), 0);
lv_obj_set_style_image_recolor_opa(img, LV_OPA_COVER, 0);
```

| Size | Frame (px) | Scale | Kinds | Used on |
| --- | --- | --- | --- | --- |
| `l` | 124 x 161 | 1.24 | line, fill, todo | Focus, Paused, Pressed, New species, Plate detail, Press it early?, Welcome |
| `f` | 52 x 68 | 0.52 | line, fill | Long-break folio cards |
| `d` | 40 x 52 | 0.40 | line, fill, todo | Day herbarium cells, +N page, unfinished sketches |
| `s` | 36 x 47 | 0.36 | line, fill | Species collection |

- **line**: the finished drawing, round caps (2.4 units on `l`, 4 on `f`, 5 on `d` and `s`, as in the mockups).
- **fill**: the orange ink, already shifted 3 right and 2 down (plate units) for the off-register look. Draw it first, then the line on top.
- **todo** (retired 2026-12-08: no dotted outline is shown any more; removed with the next asset build): the dotted outline of the whole drawing (1.2 units, dash 1.5/3 on `l`; 2.2 units, dash 2/5 on `d`). Draw at 55% opacity (`lv_obj_set_style_image_opa(img, 140, 0)`), under the strokes.

Also: `herb_img_ready_outline` (retired 2026-12-08: Ready now shows an empty sheet and a seed dot; was Ready's placeholder: the focus flower dotted, 90 x 117 frame; the real species stays a surprise), and `herb_img_leaf_line` / `herb_img_leaf_fill` (the Week folio leaf, 26 x 14).

Total image data is about 875 KB of flash for the 32 plants, including the retired todo masks and Ready outline; the firmware PR that stops using them removes them. The app partition is 6 MB.

## Fonts

`herb_fonts.h` declares 21 cuts (`herb_font_<face>_<size>`): `fr_sb` Fraunces SemiBold, `fr_sbi` SemiBold Italic, `fr_i` Italic, `fr_r` Regular, `mono_sb` / `mono_r` IBM Plex Mono. Fraunces is cut at its optical size for each pixel size, like the mockups. Big-number fonts (60, 52, 40, 36, 34, 24, 13) hold only digits, `:`, `,`, `/` and space; Latin fonts hold ASCII plus `· – — ’ … ‹ › −` (mono adds `→`). 4 bpp, uncompressed, so `LV_USE_FONT_COMPRESSED` is not needed; about 103 KB in all. Which font goes where is in `docs/ui/screens.md`.

Both families are SIL Open Font License 1.1; the licences are in `assets/ui/fonts/`.

## Sounds

`herb_sounds.h`: `herb_snd_press`, `herb_snd_chime_new`, `herb_snd_bell`, `herb_snd_page`, as 16-bit mono PCM at 22050 Hz. When and how loud they play is in `docs/ui/build-notes.md`. WAV copies to listen to are in `assets/ui/sounds/`.

### Drawing a plate during focus

1. (Retired 2026-12-08.) No todo mask: start from the empty frame and the seed point.
2. Grow the blue drawing by length: at each minute tick, the drawn length is `len10 * elapsed / focus`. Walk the strokes in order and draw each complete stroke as `lv_line` (width 3 px, `line_rounded` true, riso blue). The stroke being drawn ends at the exact length (cut the last segment). Each new piece fades in over 600 ms. Only the newest piece is redrawn, so the screen stays calm and cheap.
3. When the plate is pressed, swap the lines for the `l` **line** mask and bring in the **fill** mask (it slides 3,2 px from under the line, about 300 ms).

`lv_line` takes `lv_point_precise_t` points. Scale the tenths once into a buffer per stroke (`x * 124 / 1000`, `y * 161 / 1300`, rounded); with `LV_USE_FLOAT` on you can keep fractions.

Unfinished sessions on the Today page: only the finished strokes (no todo mask since 2026-12-08), drawn with `lv_line` at scale 0.4 (width 2 px).

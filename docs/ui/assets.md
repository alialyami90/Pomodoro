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

All `.c` files that use LVGL are wrapped in `#if __has_include("lvgl.h")`, so the firmware still builds before LVGL is added to `lib_deps`.

## Species and plates

`herb_species.h` (plain C, no LVGL) holds, for each of the nine species, in the order of `herb_species_id_t`:

- `latin`, `common`, `rule_text` and the unlock rule (`rule`, `rule_value`). The enum index is what a plate record stores; never reorder it.
- `strokes`: the drawing as polylines, in drawing order. Points are in tenths of a plate unit, inside the 100 x 130 plate box. Multiply by the plate's scale to get screen pixels (large plate: 1.24, so `px = v * 124 / 1000`). One stroke can hold several sub-paths (monstera's veins). `len10` gives each stroke's ink length, and the species' total, so the drawing can grow by length.

The flattening keeps segments at or under 1.5 units (about 2 px on the large plate). The build checks the polylines against the original SVG paths and fails if they differ.

| Species index | id | Strokes | Ink length (units) |
| --- | --- | --- | --- |
| 0 | focalis | 9 | 524 |
| 1 | fern | 17 | 726 |
| 2 | monstera | 4 | 392 |
| 3 | daisy | 15 | 543 |
| 4 | tulip | 3 | 310 |
| 5 | lavender | 21 | 552 |
| 6 | ginkgo | 5 | 336 |
| 7 | typha | 6 | 521 |
| 8 | nepeta | 10 | 514 |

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
- **todo**: the dotted outline of the whole drawing (1.2 units, dash 1.5/3 on `l`; 2.2 units, dash 2/5 on `d`). Draw at 55% opacity (`lv_obj_set_style_image_opa(img, 140, 0)`), under the strokes.

Also: `herb_img_ready_outline` (Ready's placeholder: the focus flower dotted, 90 x 117 frame; the real species stays a surprise), and `herb_img_leaf_line` / `herb_img_leaf_fill` (the Week folio leaf, 26 x 14).

Total image data is about 235 KB of flash.

### Drawing a plate during focus

1. Put the `l` **todo** mask at 55% opacity in the 124 x 161 frame.
2. Grow the blue drawing by length: at each minute tick, the drawn length is `len10 * elapsed / focus`. Walk the strokes in order and draw each complete stroke as `lv_line` (width 3 px, `line_rounded` true, riso blue). The stroke being drawn ends at the exact length (cut the last segment). Each new piece fades in over 600 ms. Only the newest piece is redrawn, so the screen stays calm and cheap.
3. When the plate is pressed, swap the lines for the `l` **line** mask and bring in the **fill** mask (it slides 3,2 px from under the line, about 300 ms).

`lv_line` takes `lv_point_precise_t` points. Scale the tenths once into a buffer per stroke (`x * 124 / 1000`, `y * 161 / 1300`, rounded); with `LV_USE_FLOAT` on you can keep fractions.

Unfinished sketches on the Day page: the `d` **todo** mask, plus the finished strokes drawn with `lv_line` at scale 0.4 (width 2 px).

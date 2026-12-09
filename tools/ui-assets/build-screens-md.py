#!/usr/bin/env python3
"""Turns docs/ui/reference/layout.json into docs/ui/screens.md: one table per screen with every
element's box (screen px), font (herb_font_* name) and ink (token name).
Run after render-mockups.js. Usage: python3 tools/ui-assets/build-screens-md.py
"""
import math
import json
import os
import re

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
LAYOUT = os.path.join(ROOT, 'docs/ui/reference/layout.json')
OUT = os.path.join(ROOT, 'docs/ui/screens.md')

INKS = {'#F6F1E6': 'paper', '#2F52A0': 'blue', '#FF6A2B': 'orange', '#1E2F5C': 'overprint', '#C9C2B2': 'faint', '#758AB9': 'tint'}

# Screen order and the one-line role of each, as in docs/ui-spec.md.
ORDER = [
    ('ready', 'Home. Idle, after a break, at power-on.'),
    ('focus', 'During focus (finish appears beside pause only in the last 5 minutes; see finish-early).'),
    ('paused', 'After pause.'),
    ('stop-this-session', 'Tap stop on Paused. Under a minute the body reads "Under a minute in. Nothing is kept." and nothing is saved (build-notes).'),
    ('finish-early', 'Tap finish in the last 5 minutes of focus.'),
    ('new-plant', 'Between focus and break, the first time a plant is found. Stays until tapped.'),
    ('short-break', 'Focus finished; short break running. The title is the plant\'s name.'),
    ('long-break', 'After every Nth session.'),
    ('today', 'History page 1 of 4, from "history" on Ready.'),
    ('unfinished-session', 'Today page with an unfinished session.'),
    ('today-page-two-n-more', 'Today page 2 when there are more sessions than cells.'),
    ('session-detail', 'Tap a plant on the Today page. Unfinished and 0-minute sessions, the AM/PM and "so far" wording, and the past-day header are in build-notes, "Session detail text".'),
    ('plant-card', 'Tap a found plant on Plants.'),
    ('week', 'History page 2 of 4.'),
    ('month', 'History page 3 of 4.'),
    ('year', 'History page 4 of 4.'),
    ('plants-common', 'Plants page 1 of 6, from "plants" on Ready (common tier).'),
    ('plants-milestones', 'Plants page 5 of 6 (milestones tier). Pages 2, 3, 4 and 6 (hours and days, two of seasons, feats) use the same layout.'),
    ('settings', 'Settings page 1 of 2: Timings, from "settings" on Ready.'),
    ('settings-device', 'Settings page 2 of 2: Device.'),
    ('settings-device-save-failed', 'Device page after a failed save.'),
    ('welcome-and-wi-fi-setup', 'First power-on.'),
    ('phone-setup-from-settings', 'Tap "change" on Wi-Fi or Time zone in Settings: Device.'),
    ('phone-setup-timed-out', 'The setup network closed after 10 minutes with no phone.'),
    ('set-the-time', 'By-hand clock: from "set time by hand" on Welcome or "set clock to save" on Ready.'),
    ('ready-clock-not-set', 'Ready while the clock has never been set.'),
]


def font_name(f):
    m = re.match(r'(Fraunces|IBM Plex Mono) (\d+)( italic)? ([\d.]+)px', f)
    if not m:
        return f
    fam, w, it, size = m.group(1), int(m.group(2)), bool(m.group(3)), round(float(m.group(4)))
    if fam == 'IBM Plex Mono':
        return f'mono_{"sb" if w >= 600 else "r"}_{size}'
    style = ('sbi' if it else 'sb') if w >= 600 else ('i' if it else 'r')
    return f'fr_{style}_{size}'


def ink(c):
    if not c:
        return ''
    base, _, alpha = c.partition('@')
    name = INKS.get(base, base)
    return f'{name} {round(float(alpha) * 100)}%' if alpha else name


def border(b):
    if not b:
        return ''
    side = ''
    if b.startswith('bottom '):
        side, b = 'bottom ', b[7:]
    w, style, col = b.split(' ')
    return f'{side}{w} {style} {ink(col)}'


def collapse(items):
    """Folds runs of 5+ plain boxes of the same width (scale-bar ticks, goal boxes, brightness bars)
    into one row that lists their x positions and heights."""
    out, i = [], 0
    while i < len(items):
        j = i
        plain = lambda it: not it.get('text') and it['tag'] != 'svg' and it['tag'] != 'button'
        while j + 1 < len(items) and plain(items[i]) and plain(items[j + 1]) and items[j + 1]['w'] == items[i]['w'] \
                and items[j + 1]['y'] + items[j + 1]['h'] == items[i]['y'] + items[i]['h']:
            j += 1
        if j - i + 1 >= 5:
            run = items[i:j + 1]
            xs = [it['x'] for it in run]
            step = round(xs[1] - xs[0], 1)
            hs = sorted(set(it['h'] for it in run))
            inks = []
            for it in run:
                key = ink(it.get('bg')) or border(it.get('border'))
                if inks and inks[-1][0] == key:
                    inks[-1][1] += 1
                else:
                    inks.append([key, 1])
            out.append({'tag': 'run', 'text': f'{len(run)} boxes, every {step} px', 'x': xs[0], 'y': min(it['y'] for it in run),
                        'w': run[-1]['x'] + run[-1]['w'] - xs[0], 'h': max(hs), 'run': f'each {run[0]["w"]} wide; heights {"/".join(str(h) for h in hs)}, bottoms aligned; '
                        + ', then '.join(f'{n} {k}' for k, n in inks)})
            i = j + 1
        else:
            out.append(items[i])
            i += 1
    return out


def main():
    L = json.load(open(LAYOUT))
    out = ['# Screens: exact layout', '',
           'Generated by `tools/ui-assets/build-screens-md.py` from `docs/ui/reference/layout.json`. Do not edit by hand:',
           'change the mockup in `docs/ui/mockups/`, then run `render-mockups.js` and this script.', '',
           'Every box is in screen pixels from the top-left of the 320 x 240 landscape screen (x, y, width, height),',
           'rounded to 0.1 px; round to whole pixels in LVGL. Text boxes are the CSS line box: place an LVGL label at',
           'the same x and y, with the same font, and it lines up within 1 px (LVGL line height = font line height).',
           'Fonts are the `herb_font_*` names in `firmware/src/ui/assets/herb_fonts.h`. Inks are the six tokens.',
           'Plates (svg rows) are the frame the `herb_plate_images` masks go into. `hit` marks a small header button',
           '(24 px drawn) whose touch area must be enlarged to 44 x 36 px: `lv_obj_set_ext_click_area(btn, 6)` on the 32 px',
           'page arrows (placed 12 px apart, so the areas do not overlap), and on "‹ timer" (already wider than 44).', '',
           'Read `docs/ui/build-notes.md` first for the rules these tables follow.', '']
    known = [k for k, _ in ORDER]
    for k in [k for k in L if k not in known]:
        ORDER.append((k, ''))
    for slug, role in ORDER:
        if slug not in L:
            continue
        s = L[slug]
        out += [f'## {s["name"]}', '', f'{role} Ground: **{ink(s["bg"])}**. Source: `docs/ui/mockups/{s["source"]}`.', '',
                f'![{s["name"]}](reference/{slug}@2x.png)', '',
                '| Element | x | y | w | h | Font | Ink | Fill / border | Notes |',
                '| --- | --- | --- | --- | --- | --- | --- | --- | --- |']
        items = collapse(s['items'])
        for it in items:
            label = it.get('text', '')
            if it.get('name'):
                label = '(' + it['name'] + ')'
            elif it['tag'] == 'svg':
                label = '(plate frame)'
            elif not label:
                label = '(box)'
            label = label.replace('|', '\\|')
            notes = []
            if it.get('radius'):
                notes.append('radius ' + it['radius'])
            if it.get('opacity'):
                notes.append(f'opacity {round(it["opacity"] * 100)}%')
            if it.get('transform'):
                m = [float(v) for v in it['transform'][7:-1].split(',')]
                a = round(math.degrees(math.atan2(m[1], m[0])))
                notes.append(f'rotated {a}°' if a else f'moved {m[4]:g}, {m[5]:g}')
            if it.get('letter'):
                notes.append('letter space ' + it['letter'])
            if it.get('hit'):
                notes.append('hit ' + it['hit'])
            if it['tag'] == 'button':
                notes.append('button')
            if it.get('run'):
                notes.append(it['run'])
            fill = ', '.join(x for x in [ink(it.get('bg')), border(it.get('border'))] if x)
            out.append(f'| {label} | {it["x"]} | {it["y"]} | {it["w"]} | {it["h"]} | '
                       f'{font_name(it["font"]) if it.get("font") else ""} | {ink(it.get("color"))} | {fill} | {"; ".join(notes)} |')
        out.append('')
    open(OUT, 'w').write('\n'.join(out))
    print('wrote', os.path.relpath(OUT, ROOT))


if __name__ == '__main__':
    main()

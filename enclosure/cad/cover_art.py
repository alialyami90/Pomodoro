"""Cover art for P4: a two-ink risograph botanical plate, as 2D shapes.

Redrawn from the 3D mock-up's cover (https://claude.ai/artifact/LSFN2wNZi9xUwXH8qeS9bi):
three line-drawn flowering stems in blue, each with a pair of leaves and a five-petal
head, over loose orange "off-register" discs, and a tall orange fern with a blue rib.

The art is drawn in the mock-up's pixel space (art area 920 x 530 px, y down) and fitted
into the cover's panel. Every stroke is buffered to at least `min_line` mm so it survives
printing as relief (spec: lines >= 0.8 mm).
"""
from __future__ import annotations

import math

from shapely import affinity
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union

ART_W, ART_H = 920.0, 530.0     # mock-up art area (px), origin at the panel's top-left


def bezier(p0, p1, p2, p3, n=24):
    out = []
    for i in range(n + 1):
        t = i / n
        a = (1 - t) ** 3
        b = 3 * (1 - t) ** 2 * t
        c = 3 * (1 - t) * t ** 2
        d = t ** 3
        out.append((a * p0[0] + b * p1[0] + c * p2[0] + d * p3[0],
                    a * p0[1] + b * p1[1] + c * p2[1] + d * p3[1]))
    return out


def quad(p0, p1, p2, n=24):
    out = []
    for i in range(n + 1):
        t = i / n
        out.append(((1 - t) ** 2 * p0[0] + 2 * (1 - t) * t * p1[0] + t ** 2 * p2[0],
                    (1 - t) ** 2 * p0[1] + 2 * (1 - t) * t * p1[1] + t ** 2 * p2[1]))
    return out


def plant(x, y, s):
    """Blue linework of one flowering stem (mock-up `plant()`), as polylines + rings, in px."""
    T = lambda pts: [(x + px * s, y + py * s) for px, py in pts]
    lines = []
    lines.append(T(bezier((50, 128), (48, 100), (54, 80), (50, 52))))                     # stem
    leaf1 = bezier((50, 100), (36, 96), (28, 86), (30, 76)) + bezier((30, 76), (40, 78), (48, 88), (50, 100))[1:]
    lines.append(T(leaf1))
    lines.append(T([(34, 80), (48, 97)]))                                                 # leaf vein
    leaf2 = bezier((51, 84), (64, 80), (72, 70), (70, 60)) + bezier((70, 60), (60, 62), (52, 72), (51, 84))[1:]
    lines.append(T(leaf2))
    lines.append(T([(54, 80), (67, 64)]))                                                 # leaf vein
    rings = [((x + a * s, y + b * s), 9 * s) for a, b in [(50, 26), (63, 38), (58, 53), (42, 53), (37, 38)]]
    rings.append(((x + 50 * s, y + 40 * s), 5 * s))
    return lines, rings


def fern(x, y, s):
    """Mock-up `fern()`: rib polyline and filled leaflets (px)."""
    rib = [(x + px * s, y + py * s) for px, py in quad((0, 0), (26, -230), (-8, -460))]
    leaflets = []
    for i in range(1, 14):
        t = i / 14
        yy = -t * 440
        xx = math.sin(t * 2) * 18
        ln = 110 * (1 - t * 0.7)
        for k in (-1, 1):
            e = affinity.scale(Point(0, 0).buffer(1.0, 24), ln * 0.5, 13)
            e = affinity.rotate(e, math.degrees(k * -0.5), origin=(0, 0))
            e = affinity.translate(e, xx + k * ln * 0.5, yy - 10)
            leaflets.append(affinity.translate(affinity.scale(e, s, s, origin=(0, 0)), x, y))
    return rib, unary_union(leaflets)


def layers(panel, min_line=1.0, ring_line=1.0):
    """Return {'orange': geom, 'lines': geom} in cover mm.

    `panel` = (x0, y0, x1, y1) of the art area on the cover in mm, with y up (spine at y1).
    """
    x0, y0, x1, y1 = panel
    k = min((x1 - x0) / ART_W, (y1 - y0) / ART_H)
    ox = x0 + ((x1 - x0) - ART_W * k) / 2
    oy = y1 - ((y1 - y0) - ART_H * k) / 2

    def mm(pts):  # px (art area, y down) -> cover mm (y up)
        return [(ox + px * k, oy - py * k) for px, py in pts]

    # mock-up coordinates are on the 1040 x 800 canvas; art area starts at (60, 60)
    sh = lambda pts: [(px - 60, py - 60) for px, py in pts]

    orange = []
    for cx, cy, r in [(170, 250, 90), (420, 200, 120), (700, 260, 80), (860, 330, 60)]:
        c = Point(mm(sh([(cx, cy)]))[0]).buffer(r * k, 48)
        orange.append(c)
    rib, leaflets = fern(560, 660, 0.9)
    leaf_mm = affinity.affine_transform(affinity.translate(leaflets, -60, -60), [k, 0, 0, -k, ox, oy])
    orange.append(leaf_mm)

    blue = []
    for (px, py, s) in [(92, 170, 3.2), (330, 110, 3.6), (620, 190, 3.0)]:
        lines, rings = plant(px, py, s)
        for ln in lines:
            blue.append(LineString(mm(sh(ln))).buffer(min_line / 2, 12, cap_style=1, join_style=1))
        for (c, r) in rings:
            cm = mm(sh([c]))[0]
            rr = r * k
            blue.append(Point(cm).buffer(rr + ring_line / 2, 48).difference(Point(cm).buffer(max(rr - ring_line / 2, 0.01), 48)))
    blue.append(LineString(mm(sh(rib))).buffer(min_line / 2, 12, cap_style=1, join_style=1))

    clip = box(x0, y0, x1, y1)
    return {"orange": unary_union(orange).intersection(clip), "lines": unary_union(blue).intersection(clip)}

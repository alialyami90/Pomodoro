"""Front cover (P4) designs as 2D ink layers, in cover millimetres.

Every design returns {"cream": geom, "orange": geom, "lines": geom} as shapely geometry in
cover coordinates: x from the left edge (0..W), y from the cover's front edge (0) toward the
spine (H). Reading "up" is +y, toward the spine.

The cover prints as relief tiers on the blue board: cream +0.4, orange +0.8, blue lines +1.2.
Where tiers overlap the higher one shows, so orange sits over cream, and blue lines sit over
both. A "cut" through a tier shows the tier below it.

Print rules (spec): every line and gap at least 0.8 mm; text is outlined from the bundled
fonts so it can be checked the same way.
"""
from __future__ import annotations

import math
from pathlib import Path

from shapely import affinity
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union

FONTS = Path(__file__).resolve().parent / "fonts"
SERIF = FONTS / "Fraunces-SemiBoldItalic.ttf"
MONO = FONTS / "IBMPlexMono-Bold.ttf"

LINE = 1.0      # default stroke
VEIN = 0.85     # finest stroke


# --------------------------------------------------------------------------- #
# helpers
# --------------------------------------------------------------------------- #
def bez(p0, p1, p2, p3, n=40):
    pts = []
    for i in range(n + 1):
        t = i / n
        a, b, c, d = (1 - t) ** 3, 3 * (1 - t) ** 2 * t, 3 * (1 - t) * t ** 2, t ** 3
        pts.append((a * p0[0] + b * p1[0] + c * p2[0] + d * p3[0], a * p0[1] + b * p1[1] + c * p2[1] + d * p3[1]))
    return pts


def stroke(pts, w=LINE, cap=1):
    return LineString(pts).buffer(w / 2, cap_style=cap, join_style=1, resolution=8)


def text(s, x, y, size, font=SERIF, align="center", valign="baseline", tracking=0.0):
    """Outline text with matplotlib's TextPath. size = em size in mm. Returns a shapely geometry."""
    from matplotlib.font_manager import FontProperties
    from matplotlib.textpath import TextPath
    prop = FontProperties(fname=str(font))
    if tracking:
        geoms, cx = [], 0.0
        for ch in s:
            g = _glyphs(ch, size, prop)
            tp = TextPath((0, 0), ch, size=size, prop=prop)
            adv = tp.get_extents().x1 if ch.strip() else size * 0.35
            if g is not None:
                geoms.append(affinity.translate(g, cx, 0))
            cx += adv + tracking
        g = unary_union(geoms)
    else:
        g = _glyphs(s, size, prop)
    minx, miny, maxx, maxy = g.bounds
    dx = {"left": -minx, "center": -(minx + maxx) / 2, "right": -maxx}[align]
    dy = {"baseline": 0.0, "center": -(miny + maxy) / 2, "top": -maxy, "bottom": -miny}[valign]
    return affinity.translate(g, x + dx, y + dy)


def _glyphs(s, size, prop):
    from matplotlib.textpath import TextPath
    tp = TextPath((0, 0), s, size=size, prop=prop)
    polys = [Polygon(p) for p in tp.to_polygons() if len(p) >= 3]
    polys = [p.buffer(0) for p in polys]
    # even-odd: nest by containment
    polys.sort(key=lambda p: -p.area)
    out = None
    for p in polys:
        if out is None:
            out = p
        elif out.contains(p.representative_point()) and out.intersection(p).area > 0.9 * p.area:
            out = out.difference(p)
        else:
            out = out.union(p)
    return out


def rrect(x0, y0, x1, y1, r):
    return box(x0 + r, y0 + r, x1 - r, y1 - r).buffer(r, resolution=8)


def frame(x0, y0, x1, y1, w, r=0.0):
    outer = rrect(x0, y0, x1, y1, r) if r else box(x0, y0, x1, y1)
    inner = rrect(x0 + w, y0 + w, x1 - w, y1 - w, max(r - w, 0.01)) if r else box(x0 + w, y0 + w, x1 - w, y1 - w)
    return outer.difference(inner)


def place(g, x, y, scale=1.0, angle=0.0):
    g = affinity.scale(g, scale, scale, origin=(0, 0))
    g = affinity.rotate(g, angle, origin=(0, 0))
    return affinity.translate(g, x, y)


# --------------------------------------------------------------------------- #
# botanical motifs (local coordinates, petiole / base at the origin, growing toward +y)
# --------------------------------------------------------------------------- #
def ginkgo_leaf(R=13.0, spread=62.0, veins=11):
    """Ginkgo fan with the petiole at the origin, opening toward +y.
    Returns (blade, veins): the blade polygon and radial vein lines clipped inside it."""
    a = math.radians(spread)
    b0 = (0.0, 0.0)                            # where the blade meets the petiole

    def edge(th):
        notch = 0.20 * math.exp(-(th / 0.075) ** 2)
        wave = 0.014 * math.sin(th * 17.0) + 0.010 * math.sin(th * 29.0 + 0.9)
        return R * (1 - notch + wave)

    arc = []
    n = 140
    for i in range(n + 1):
        th = -a + 2 * a * i / n
        r = edge(th)
        arc.append((r * math.sin(th), r * math.cos(th)))
    L, Rt = arc[0], arc[-1]
    # concave shoulders from the petiole out to the arc corners
    left = bez(b0, (-0.10 * R, 0.30 * R), (L[0] * 0.55, L[1] * 0.80), L, 30)
    right = bez(Rt, (Rt[0] * 0.55, Rt[1] * 0.80), (0.10 * R, 0.30 * R), b0, 30)
    blade = Polygon(left + arc[1:] + right[1:]).buffer(0.35).buffer(-0.35)
    vs = []
    for i in range(veins):
        th = -a * 0.9 + 2 * a * 0.9 * i / (veins - 1)
        p1 = (b0[0] + 0.33 * R * math.sin(th * 0.6), b0[1] + 0.30 * R)
        p3 = (1.2 * R * math.sin(th), 1.2 * R * math.cos(th))
        vs.append(LineString(bez(b0, p1, ((p1[0] + p3[0]) / 2, (p1[1] + p3[1]) / 2), p3, 20)))
    veins_g = unary_union([v.buffer(VEIN / 2, cap_style=2) for v in vs]).intersection(blade.buffer(-1.1))
    veins_g = veins_g.difference(Point(b0).buffer(0.30 * R))
    return blade, veins_g


def monstera_leaf(L=60.0):
    """Monstera: heart-shaped blade, slits open to the edge, oval holes, midrib.
    Petiole at the origin, tip toward +y. Returns (blade with cuts removed, midrib line)."""
    half = (bez((0, 0.10), (0.14, -0.07), (0.44, -0.05), (0.50, 0.28), 40)
            + bez((0.50, 0.28), (0.54, 0.60), (0.30, 0.92), (0.0, 1.0), 40)[1:])
    pts = [(x * L, y * L) for x, y in half]
    pts += [(-x, y) for x, y in reversed(pts[1:-1])]
    blade = Polygon(pts).buffer(0)
    cuts = []
    for k, f in enumerate((0.16, 0.33, 0.50, 0.66)):
        for sgn in (-1, 1):
            p0 = (sgn * 0.10 * L, (f + 0.03) * L)
            p1 = (sgn * 0.25 * L, (f + 0.03) * L)
            p2 = (sgn * 0.42 * L, (f + 0.08) * L)
            p3 = (sgn * 0.70 * L, (f + 0.17 - 0.03 * k) * L)
            curve = bez(p0, p1, p2, p3, 30)
            w0, w1 = 0.9, 2.6 - 0.25 * k
            dots = [Point(q).buffer(w0 / 2 + (w1 - w0) / 2 * j / 30, resolution=8) for j, q in enumerate(curve)]
            cuts.append(unary_union([dots[j].union(dots[j + 1]).convex_hull for j in range(len(dots) - 1)]))
    for f in (0.30, 0.47, 0.63):
        for sgn in (-1, 1):
            hc = (sgn * 0.19 * L, f * L)
            hole = affinity.scale(Point(hc).buffer(1.0, resolution=16), 0.045 * L, 0.022 * L)
            cuts.append(affinity.rotate(hole, sgn * 28, origin=hc))
    midrib = LineString(bez((0, 0.06 * L), (0.0, 0.35 * L), (0.01 * L, 0.65 * L), (0.0, 0.82 * L))).buffer(0.5, cap_style=1)
    return blade.difference(unary_union(cuts)), midrib


def fern_frond(L=60.0, pairs=11, curl=0.18):
    """Fern frond: curved rachis with paired lens-shaped pinnae, shrinking to the tip."""
    p0, p1, p2, p3 = (0, 0), (curl * L * 0.2, 0.35 * L), (curl * L, 0.7 * L), (curl * L * 0.6, L)
    rach = bez(p0, p1, p2, p3, 80)
    ls = LineString(rach)
    pinnae = []
    for i in range(pairs):
        f = 0.12 + 0.84 * i / (pairs - 1)
        pt = ls.interpolate(f, normalized=True)
        pt2 = ls.interpolate(min(f + 0.01, 1.0), normalized=True)
        ang = math.atan2(pt2.y - pt.y, pt2.x - pt.x)
        size = (1 - f) ** 0.8 * 0.30 * L + 2.0
        wid = size * 0.30
        for sgn in (-1, 1):
            leaf = Point(0, 0).buffer(1.0, resolution=24)
            leaf = affinity.scale(leaf, size / 2, wid / 2)
            leaf = affinity.translate(leaf, size / 2 + 0.6, 0)
            leaf = affinity.rotate(leaf, math.degrees(ang) + sgn * 62, origin=(0, 0))
            pinnae.append(affinity.translate(leaf, pt.x, pt.y))
    return ls.buffer(0.6, cap_style=1), pinnae


# --------------------------------------------------------------------------- #
# designs
# --------------------------------------------------------------------------- #
def ginkgo_cluster(cx, cy, s, leaves, ink_shift=(0.9, -0.7)):
    """Leaves on long petioles from one short shoot at (cx, cy).
    leaves: [(angle_deg, petiole_len, R)]. Returns (orange blades, blue veins + petioles)."""
    fills, lines = [], []
    for ang, plen, R in leaves:
        t = math.radians(ang)
        tip = (cx - math.sin(t) * plen * s, cy + math.cos(t) * plen * s)
        mid = (cx - math.sin(t * 0.55) * plen * s * 0.5, cy + math.cos(t * 0.55) * plen * s * 0.55)
        lines.append(stroke(bez((cx, cy), mid, mid, tip, 30), VEIN + 0.15))
        b, v = ginkgo_leaf(R * s)
        b, v = place(b, *tip, 1.0, ang), place(v, *tip, 1.0, ang)
        fills.append(b)
        lines.append(affinity.translate(v, *ink_shift))     # blue plate printed slightly off register
    return unary_union(fills), unary_union(lines)


def design_specimen(W, H):
    """A: a pressed ginkgo twig on a cream plate tipped onto blue cloth. Orange blades, blue
    twig and veins printed a touch off register; title in cream on the cloth below."""
    m = 5.0
    title_h = 14.0
    py0 = m + title_h
    plate = rrect(m, py0, W - m, H - m, 0.6)
    inner = (m + 2.4, py0 + 2.4, W - m - 2.4, H - m - 2.4)
    rule = frame(*inner, VEIN)
    ix0, iy0, ix1, iy1 = inner
    iw, ih = ix1 - ix0, iy1 - iy0
    P = lambda u, v: (ix0 + u * iw, iy0 + v * ih)
    twig_pts = bez(P(0.07, 0.16), P(0.30, 0.20), P(0.52, 0.42), P(0.76, 0.66), 80)
    twig_ls = LineString(twig_pts)
    twig = twig_ls.buffer(0.65, cap_style=1)
    fills, lines = [], [twig]
    # (position along the twig, side, petiole length, blade radius, extra turn)
    for f, side, plen, R, turn in ((0.24, +1, 9.0, 9.0, 10), (0.42, -1, 6.0, 9.0, 0), (0.62, +1, 10.0, 11.5, 0),
                                    (0.82, -1, 6.5, 9.0, 10), (1.00, 0, 4.0, 9.5, 0)):
        a = twig_ls.interpolate(f, normalized=True)
        b = twig_ls.interpolate(max(f - 0.01, 0), normalized=True)
        tang = math.degrees(math.atan2(a.y - b.y, a.x - b.x))
        d = math.radians(tang + side * 62 + turn)
        tip = (a.x + math.cos(d) * plen, a.y + math.sin(d) * plen)
        mid = (a.x + math.cos(d - side * 0.25) * plen * 0.5, a.y + math.sin(d - side * 0.25) * plen * 0.5)
        lines.append(stroke(bez((a.x, a.y), mid, mid, tip, 20), VEIN + 0.1))
        bl, v = ginkgo_leaf(R, veins=max(5, int(R * 0.62)))
        ang = math.degrees(d) - 90
        fills.append(place(bl, *tip, 1.0, ang))
        lines.append(affinity.translate(place(v, *tip, 1.0, ang), 0.8, -0.6))
    clip = box(ix0 + 1.6, iy0 + 1.6, ix1 - 1.6, iy1 - 1.6)
    orange = unary_union(fills).intersection(clip)
    lines = unary_union(lines).intersection(clip).union(rule)
    t = text("Flora of Focus", W / 2, m + title_h / 2 + 0.4, 9.0, SERIF, "center", "center")
    pl = text("PL. I", ix1 - 3.0, iy0 + 2.6, 6.5, MONO, "right", "bottom")
    orange = orange.difference(pl.buffer(1.2)).union(pl)
    cream = unary_union([plate, t])
    return {"cream": cream, "orange": orange, "lines": lines.difference(pl.buffer(1.2))}


def design_cutpaper(W, H):
    """B: riso cut-paper poster on the blue cloth: a big orange monstera leaf running off the
    lower right, a cream fern frond behind it, title in cream at the top left."""
    leaf, midrib = monstera_leaf(64.0)
    pos = (W * 0.80, -6.0)
    leaf = place(leaf.difference(midrib), *pos, 1.0, 38)
    edge = box(0, 0, W, H)
    orange = leaf.intersection(edge)
    rach, pinnae = fern_frond(66.0, 12, 0.22)
    fern = place(unary_union([rach] + pinnae), 12.0, -3.0, 1.0, -22)
    cream = fern.intersection(edge)
    t1 = text("Flora", 5.0, H - 15.0, 12.5, SERIF, "left", "baseline")
    t2 = text("of Focus", 5.0, H - 27.0, 12.5, SERIF, "left", "baseline")
    vol = text("VOL. I", W - 5.0, H - 9.5, 6.5, MONO, "right", "baseline")
    title = unary_union([t1, t2])
    keep = title.buffer(1.4)
    cream = cream.difference(keep).union(title)
    orange = orange.difference(keep).union(vol)
    return {"cream": cream, "orange": orange, "lines": None}


def design_label(W, H):
    """C: plain blue cloth with a pasted library label: double rule, a small ginkgo, title, volume;
    a cream rule round the cover like a blind-stamped border."""
    lw, lh = min(70.0, W - 20.0), 46.0
    x0, y0 = (W - lw) / 2, (H - lh) / 2
    label = rrect(x0, y0, x0 + lw, y0 + lh, 1.0)
    r1 = frame(x0 + 2.2, y0 + 2.2, x0 + lw - 2.2, y0 + lh - 2.2, VEIN, 0.4)
    r2 = frame(x0 + 4.0, y0 + 4.0, x0 + lw - 4.0, y0 + lh - 4.0, VEIN, 0.2)
    b, v = ginkgo_leaf(8.5, 62, 9)
    ex, ey = W / 2, y0 + lh - 18.5
    em_fill = place(b, ex, ey)
    em_lines = unary_union([place(v, ex + 0.8, ey - 0.6), stroke([(ex, ey - 3.5), (ex, ey + 0.8)], VEIN + 0.15)])
    t = text("Flora of Focus", W / 2, y0 + 15.0, 7.6, SERIF, "center", "baseline")
    vol = text("VOL. I", W / 2, y0 + 7.0, 6.5, MONO, "center", "baseline")
    border = frame(3.2, 3.2, W - 3.2, H - 3.2, VEIN, 0.6)
    cream = unary_union([label, border])
    orange = unary_union([em_fill, vol])
    lines = unary_union([r1, r2, em_lines, t])
    return {"cream": cream, "orange": orange, "lines": lines}


DESIGNS = {"specimen": design_specimen, "cutpaper": design_cutpaper, "label": design_label}


def layers(name, W, H):
    out = DESIGNS[name](W, H)
    clip = box(0, 0, W, H)
    return {k: (g.intersection(clip) if g is not None and not g.is_empty else None) for k, g in out.items()}


# --------------------------------------------------------------------------- #
# checks and preview
# --------------------------------------------------------------------------- #
def min_feature_report(geom, w=0.8):
    """Fraction of area kept by an opening of width w (features thinner than w vanish)."""
    if geom is None or geom.is_empty:
        return 1.0
    kept = geom.buffer(-w / 2).buffer(w / 2)
    return kept.area / geom.area


def gaps_report(geom, w=0.8):
    """Fraction of the gaps (holes, cuts) narrower than w that would close: area added by a closing."""
    if geom is None or geom.is_empty:
        return 0.0
    closed = geom.buffer(w / 2).buffer(-w / 2)
    return (closed.area - geom.area) / max(geom.area, 1e-9)


def preview(name, W, H, path, px=14):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.patches import PathPatch
    from matplotlib.path import Path as MPath

    L = layers(name, W, H)
    BLUE, CREAM, ORANGE, SHADOW = "#2F52A0", "#F6F1E6", "#FF6A2B", "#1E2F5C"

    def patch(ax, g, color, dx=0.0, dy=0.0, alpha=1.0):
        if g is None or g.is_empty:
            return
        polys = [g] if g.geom_type == "Polygon" else [q for q in getattr(g, "geoms", []) if q.geom_type == "Polygon"]
        for pg in polys:
            verts, codes = [], []
            for ring in [pg.exterior] + list(pg.interiors):
                c = list(ring.coords)
                verts += [(x + dx, y + dy) for x, y in c]
                codes += [MPath.MOVETO] + [MPath.LINETO] * (len(c) - 2) + [MPath.CLOSEPOLY]
            ax.add_patch(PathPatch(MPath(verts, codes), facecolor=color, edgecolor="none", alpha=alpha))

    fig = plt.figure(figsize=(W / 25.4 * px / 3, H / 25.4 * px / 3), dpi=220)
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, W)
    ax.set_ylim(0, H)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.add_patch(plt.Rectangle((0, 0), W, H, color=BLUE))
    for k, col in (("cream", CREAM), ("orange", ORANGE), ("lines", BLUE)):
        g = L.get(k)
        patch(ax, g, SHADOW, 0.25, -0.25, 0.35)     # relief shadow
        patch(ax, g, col)
    fig.savefig(path, dpi=220)
    plt.close(fig)
    return L


if __name__ == "__main__":
    import sys
    W, H = float(sys.argv[1]), float(sys.argv[2])
    out = Path(sys.argv[3])
    out.mkdir(parents=True, exist_ok=True)
    for n in DESIGNS:
        L = preview(n, W, H, out / f"cover_{n}.png")
        for k, g in L.items():
            print(n, k, "kept@0.8 %.3f" % min_feature_report(g), "gaps<0.8 %.3f" % gaps_report(g))

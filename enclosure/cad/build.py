"""Build, check and export the Flora of Focus enclosure.

    python build.py            # checks + STL + STEP + renders
    python build.py --checks   # checks only (fast-ish)

Writes into ../stl, ../step, ../renders and prints a report (also saved as
../renders/report.txt). Exit code is non-zero if a hard check fails.
"""
from __future__ import annotations

import argparse
import math
import sys
from pathlib import Path

import cadquery as cq

import flora_book as fb

HERE = Path(__file__).resolve().parent
OUT = HERE.parent
G = 9.81e-3  # N per gram

# ---- masses of bought parts (grams) ----
BOARD_G = 38.0      # MEASURE. Estimate for the Waveshare 2.8" board incl. glass and touch panel
BATTERY_G = 30.0    # LP604050, ~1500 mAh
SPEAKER_G = 4.0
STEEL_DENSITY = 7.85e-3   # g / mm^3
PLA_DENSITY = 1.24e-3
INFILL = 0.15
SHELL_T = 0.9       # effective solid skin (walls + top/bottom layers), mm

# print orientation for each part: (bed footprint X, Y, height) from the part bbox
PRINT_ORIENT = {
    "P1_base_shell": "z",        # seam face down
    "P2_back_cover": "z",        # outer face down on a textured plate
    "P3_lid_frame": "z",         # COVER side down (flipped): bezel-screw bosses then grow from the bed
    "P4_front_cover": "z",       # underside down, art up
    "P5_lower_spine": "x",       # standing on its end
    "P6_plate_bezel": "z",       # visible face down
    "P7_contents_inlay": "z",
    "P8_upper_spine": "x",       # standing on its end
    "P9_pin_cap": "x",
}
BED = (140.0, 125.0)


def vol(s) -> float:
    try:
        return s.val().Volume() if isinstance(s, cq.Workplane) else s.Volume()
    except Exception:
        return 0.0


def inter_vol(a: cq.Workplane, b: cq.Workplane) -> float:
    ba, bb = a.val().BoundingBox(), b.val().BoundingBox()
    if (ba.xmax < bb.xmin or bb.xmax < ba.xmin or ba.ymax < bb.ymin or bb.ymax < ba.ymin
            or ba.zmax < bb.zmin or bb.zmax < ba.zmin):
        return 0.0
    try:
        return a.val().intersect(b.val()).Volume()
    except Exception:
        return float("nan")


def printed_mass(s: cq.Workplane) -> float:
    v = s.val()
    V = v.Volume()
    A = v.Area()
    skin = min(V, A * SHELL_T)
    return PLA_DENSITY * (skin + INFILL * (V - skin))


def compound(parts) -> cq.Workplane:
    return cq.Workplane("XY").newObject([cq.Compound.makeCompound([s.val() for s in parts])])


class Report:
    def __init__(self):
        self.lines, self.fail = [], False

    def __call__(self, msg="", ok=None):
        tag = "" if ok is None else ("PASS " if ok else "FAIL ")
        if ok is False:
            self.fail = True
        self.lines.append(tag + msg)
        print(tag + msg, flush=True)


def run_checks(p: fb.Params, parts: dict, R: Report):
    R("Estimated (not measured) inputs: board_stack %.1f, usb_z %.1f, usb_side %+d, button_holes %s, "
      "screen_offset %s, board weight %.0f g, usb_socket %s" % (p.board_stack, p.usb_z, p.usb_side, p.button_holes,
                                                              p.screen_offset, BOARD_G, p.usb_socket))
    R(f"Half thickness {p.half_t:.1f} mm (needed for lid: {p.lid_needed:.1f}); "
      f"closed size {p.width:.0f} x {p.depth + p.spine_foot_back:.0f} x {p.top + p.relief * 3 - p.desk:.1f} mm "
      f"(incl. feet and cover relief)")
    base = ["P1_base_shell", "P2_back_cover", "P5_lower_spine", "P7_contents_inlay"]
    lid = list(fb.LID_PARTS)
    dummies_base = {"ballast": fb.ballast_dummy(p), "under_plate": fb.under_plate_dummy(p),
                    "speaker_shim": fb.speaker_shim_dummy(p),
                    "battery": fb.battery_dummy(p), "speaker": fb.speaker_dummy(p)}
    dummies_lid = {"board": fb.board_dummy(p)}

    # 1) closed-state interference, every pair
    R("")
    R("== Closed-state interference (mm^3, should be ~0) ==")
    names = list(parts)
    allp = dict(parts)
    allp.update(dummies_base)
    allp.update(dummies_lid)
    allp["P9_pin_cap_far"] = parts["P9_pin_cap"].mirror("YZ", (p.width / 2, 0, 0))
    allp["pins"] = fb.pins_dummy(p)
    keys = list(allp)
    worst = 0.0
    for i in range(len(keys)):
        for j in range(i + 1, len(keys)):
            v = inter_vol(allp[keys[i]], allp[keys[j]])
            pair = {keys[i], keys[j]}
            if "P5_lower_spine" in pair and pair & {"P9_pin_cap", "P9_pin_cap_far"} and v <= 3.0:
                R(f"  {keys[i]} x {keys[j]}: {v:.2f} (intended press fit of the cap peg)")
                continue
            if v > 0.5 or v != v:
                R(f"  {keys[i]} x {keys[j]}: {v:.2f}", ok=False)
            worst = max(worst, v if v == v else 1e9)
    R(f"worst pair overlap {worst:.3f} mm^3", ok=worst <= 0.5)

    # 2) hinge sweep
    R("")
    R("== Hinge sweep: lid group vs base group ==")
    lid_grp = [parts[k] for k in lid] + [dummies_lid["board"]]
    base_grp = [parts[k] for k in base]
    angles = list(range(0, int(p.stop_angle) + 1, 5)) + [p.stop_angle]
    worst = 0.0
    for a in sorted(set(angles)):
        tot = 0.0
        for L in lid_grp:
            Lr = fb.open_lid(L, p, a)
            for B in base_grp:
                tot += inter_vol(Lr, B)
        worst = max(worst, tot)
        if tot > 0.5:
            R(f"  {a:5.1f} deg: overlap {tot:.2f} mm^3", ok=False)
    R(f"lid clears the base from 0 to {p.stop_angle:.0f} deg (worst {worst:.3f} mm^3)", ok=worst <= 0.5)
    over = p.stop_angle + 3.0
    tot = sum(inter_vol(fb.open_lid(parts["P8_upper_spine"], p, over), parts["P5_lower_spine"]) for _ in [0])
    R(f"hard stop: at {over:.0f} deg the upper spine would push {tot:.1f} mm^3 into the stop face", ok=tot > 1.0)

    # 3) stability at the stop
    R("")
    R("== Tip-over at the stop angle ==")
    items = []  # (mass g, y, z) in open state
    for k in base:
        c = parts[k].val().Center()
        items.append((printed_mass(parts[k]), c.y, c.z, k))
    for k in lid:
        s = fb.open_lid(parts[k], p, p.stop_angle)
        c = s.val().Center()
        items.append((printed_mass(parts[k]), c.y, c.z, k))
    caps_m = printed_mass(parts["P9_pin_cap"]) * 2
    items.append((caps_m, p.axis[0], p.axis[1], "caps"))
    bc = fb.open_lid(dummies_lid["board"], p, p.stop_angle).val().Center()
    items.append((BOARD_G, bc.y, bc.z, "board"))
    bx, by, bz = p.ballast
    steel = STEEL_DENSITY * bx * by * bz
    c = dummies_base["ballast"].val().Center()
    items.append((steel, c.y, c.z, "ballast"))
    ux, uy, uz = p.under_plate
    plate = STEEL_DENSITY * ux * uy * uz
    c = dummies_base["under_plate"].val().Center()
    items.append((plate, c.y, c.z, "under_plate"))
    sw_, sh_, _ = p.speaker
    shim = STEEL_DENSITY * sw_ * sh_ * p.speaker_shim
    c = dummies_base["speaker_shim"].val().Center()
    items.append((shim, c.y, c.z, "speaker_shim"))
    plate += shim
    c = dummies_base["battery"].val().Center()
    items.append((BATTERY_G, c.y, c.z, "battery"))
    c = dummies_base["speaker"].val().Center()
    items.append((SPEAKER_G, c.y, c.z, "speaker"))
    items.append((2 * 7.85e-3 * math.pi * (p.pin_d / 2) ** 2 * p.pin_len, p.axis[0], p.axis[1], "pins"))
    M = sum(m for m, *_ in items)
    cy = sum(m * y for m, y, *_ in items) / M
    lid_m = sum(m for m, y, z, k in items if k in lid or k == "board")
    lid_cy = sum(m * y for m, y, z, k in items if k in lid or k == "board") / lid_m
    for m, y, z, k in items:
        R(f"  {k:20s} {m:6.1f} g   CoG y={y:6.1f} z={z:6.1f}")
    pivot_y = p.axis[0] + p.spine_foot_back - p.spine_corner_r
    pivot_z = p.desk
    R(f"total {M:.0f} g (lid side {lid_m:.0f} g, CoG {lid_cy - p.axis[0]:+.1f} mm from axis); "
      f"ballast {steel:.0f} + {plate:.0f} g; book CoG y={cy:.1f}; rear tipping edge y={pivot_y:.1f}")
    restoring = M * G * (pivot_y - cy)  # N*mm
    # push into the screen, normal to the lid face, at two heights
    a = math.radians(p.stop_angle)
    # lid inner face normal (pointing out of the screen) after opening
    n_out = (-math.sin(a), -math.cos(a))  # screen face normal (y, z) after opening
    push = (-n_out[0], -n_out[1])
    scx, scy = p.screen_centre
    wh = p.screen_active[1] / 2

    def pt(y_closed):
        # point on the screen face (z = seam) at closed Y, after opening
        ay, az = p.axis
        dy, dz = y_closed - ay, 0.0
        ca, sa = math.cos(-a), math.sin(-a)
        return (ay + dy * ca - dz * sa, az + dy * sa + dz * ca)

    def max_force(y_closed):
        py, pz = pt(y_closed)
        ry, rz = py - pivot_y, pz - pivot_z
        # moment about the pivot that lifts the front (positive = tipping backward)
        tip = -(ry * push[1] - rz * push[0])
        return restoring / tip if tip > 0 else float("inf"), (py, pz)

    f_top, at_top = max_force(scy - wh)
    f_mid, at_mid = max_force(scy)
    f_edge, at_edge = max_force(p.y0)
    R(f"a push into the screen tips the book at: {f_mid:.2f} N (screen centre, {at_mid[1] - p.desk:.0f} mm up), "
      f"{f_top:.2f} N (top row of the screen), {f_edge:.2f} N (top edge of the lid)")
    R("target from the spec: 2 N at the top edge of the open lid", ok=f_edge >= 2.0)
    R(f"lid weight alone keeps the book on its feet (restoring moment {restoring:.0f} N*mm)", ok=restoring > 0)

    # 4) fits
    R("")
    R("== Fits ==")
    z_back = p.top - p.cover_t
    zg = p.bezel_face + p.bezel_t
    gap = z_back - (zg + p.board_stack)
    R(f"board stack {p.board_stack:.1f} mm leaves {gap:.2f} mm for foam behind the board", ok=gap >= p.board_foam - 1e-6)
    zu = zg + p.usb_z
    pw, ph = p.usb_plug
    room_hi = z_back - zu
    room_lo = zu - zg
    R(f"USB-C: FPC extension plug at the board port ({p.usb_z:.1f} mm behind the glass) has {room_lo:.1f} mm toward the "
      f"glass and {room_hi:.1f} mm toward the cover; it needs {ph / 2:.1f} each way")
    if min(room_lo, room_hi) < ph / 2:
        R("WARN  the extension's plug body won't fit at this (guessed) port height; re-check once usb_z is measured")
    sy, sx, sz = p.usb_socket
    R(f"USB-C socket pocket {sx:.0f} x {sy:.0f} x {sz:.1f} mm in the {'+X' if p.usb_side > 0 else '-X'} page edge, "
      f"mouth {p.usb_opening[0]} x {p.usb_opening[1]} mm", ok=sz <= (z_back - p.seam) - 2 * 1.2)
    for k, s in parts.items():
        bb = s.val().BoundingBox()
        o = PRINT_ORIENT[k]
        if o == "z":
            fx, fy, h = bb.xlen, bb.ylen, bb.zlen
        elif o == "x":
            fx, fy, h = bb.ylen, bb.zlen, bb.xlen
        else:
            fx, fy, h = bb.xlen, bb.zlen, bb.ylen
        fits = (fx <= BED[0] and fy <= BED[1]) or (fy <= BED[0] and fx <= BED[1])
        R(f"  {k:20s} prints {o}-up: footprint {fx:6.1f} x {fy:6.1f}, height {h:6.1f}, "
          f"~{printed_mass(s):5.1f} g", ok=fits)
    return items


def export(p: fb.Params, parts: dict, R: Report):
    stl = OUT / "stl"
    step = OUT / "step"
    stl.mkdir(exist_ok=True)
    step.mkdir(exist_ok=True)
    for k, s in parts.items():
        cq.exporters.export(s, str(stl / f"{k}.stl"), tolerance=0.02, angularTolerance=0.1)
    # P5/P8 with breakaway stabiliser fins for the tall on-end prints
    for k, tag in (("P5_lower_spine", "P5"), ("P8_upper_spine", "P8")):
        cq.exporters.export(parts[k].union(fb.print_fin(p, tag)), str(stl / f"{k}_with_fin.stl"),
                            tolerance=0.02, angularTolerance=0.1)
    # 2D template for the printed contents card (outline + speaker dots), 1:1 in mm
    cq.exporters.export(cq.Workplane("XY").add(fb.p7_inlay(p).faces(">Z").val()), str(stl / "P7_contents_card_template.dxf"))
    # hinge test piece: the first 40 mm of both spine halves (end knuckles + stop face)
    cut = fb.box(-1, 40, -50, 200, -50, 100)
    for k, tag in (("P5_lower_spine", "T1_hinge_test_lower"), ("P8_upper_spine", "T2_hinge_test_upper")):
        cq.exporters.export(parts[k].intersect(cut), str(stl / f"{tag}.stl"), tolerance=0.02, angularTolerance=0.1)
    layers = fb.p4_cover_layers(p)
    for k, s in layers.items():
        cq.exporters.export(s, str(stl / f"P4_front_cover_layer_{k}.stl"), tolerance=0.02, angularTolerance=0.1)
    for name, ang in (("closed", 0.0), ("open", p.stop_angle)):
        asm = cq.Assembly(name=f"flora_of_focus_{name}")
        for k, s in parts.items():
            col = fb.COLOURS[fb.PARTS[k][0]]
            shp = fb.open_lid(s, p, ang) if k in fb.LID_PARTS else s
            asm.add(shp, name=k, color=cq.Color(*col))
        asm.add(parts["P9_pin_cap"].mirror("YZ", (p.width / 2, 0, 0)), name="P9_pin_cap_far",
                color=cq.Color(*fb.COLOURS["orange"]))
        asm.add(fb.open_lid(fb.board_dummy(p), p, ang), name="board_ref", color=cq.Color(0.1, 0.1, 0.1))
        asm.add(fb.ballast_dummy(p), name="ballast_ref", color=cq.Color(0.5, 0.5, 0.5))
        asm.add(fb.battery_dummy(p), name="battery_ref", color=cq.Color(0.6, 0.6, 0.65))
        asm.add(fb.under_plate_dummy(p), name="under_plate_ref", color=cq.Color(0.5, 0.5, 0.5))
        asm.add(fb.speaker_shim_dummy(p), name="speaker_shim_ref", color=cq.Color(0.5, 0.5, 0.5))
        asm.export(str(step / f"flora_of_focus_{name}.step"))
    R(f"exported {len(parts)} part STLs, 4 cover layer STLs and closed/open assembly STEPs")


def render(p: fb.Params, parts: dict):
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    import vtk

    def polydata(s):
        vs, ts = s.val().tessellate(0.05, 0.15)
        pts = vtk.vtkPoints()
        for q in vs:
            pts.InsertNextPoint(q.x, q.y, q.z)
        cells = vtk.vtkCellArray()
        for t in ts:
            cells.InsertNextCell(3)
            for i in t:
                cells.InsertCellPoint(i)
        pd = vtk.vtkPolyData()
        pd.SetPoints(pts)
        pd.SetPolys(cells)
        nf = vtk.vtkPolyDataNormals()
        nf.SetInputData(pd)
        nf.SetFeatureAngle(35)
        nf.SplittingOn()
        nf.Update()
        return nf.GetOutput()

    def draw(path, shapes, elev, azim, title, size=(1400, 1100), zoom=1.0):
        ren = vtk.vtkRenderer()
        ren.SetBackground(0.965, 0.945, 0.902)
        ren.SetBackground2(1, 1, 1)
        ren.GradientBackgroundOn()
        win = vtk.vtkRenderWindow()
        win.SetOffScreenRendering(1)
        win.SetSize(*size)
        win.SetMultiSamples(8)
        win.AddRenderer(ren)
        for s, col in shapes:
            m = vtk.vtkPolyDataMapper()
            m.SetInputData(polydata(s))
            a = vtk.vtkActor()
            a.SetMapper(m)
            pr = a.GetProperty()
            pr.SetColor(*col)
            pr.SetAmbient(0.25)
            pr.SetDiffuse(0.75)
            pr.SetSpecular(0.08)
            ren.AddActor(a)
        cam = ren.GetActiveCamera()
        ren.ResetCamera()
        fp = cam.GetFocalPoint()
        d = cam.GetDistance()
        e, az = math.radians(elev), math.radians(azim)
        # azim measured from -Y (front of the book), counter-clockwise seen from above
        dirv = (math.sin(az) * math.cos(e), -math.cos(az) * math.cos(e), math.sin(e))
        cam.SetPosition(fp[0] + d * dirv[0], fp[1] + d * dirv[1], fp[2] + d * dirv[2])
        cam.SetViewUp(0, 0, 1)
        cam.SetViewAngle(22)
        ren.ResetCamera()
        cam.Zoom(1.15 * zoom)
        txt = vtk.vtkTextActor()
        txt.SetInput(title)
        tp = txt.GetTextProperty()
        tp.SetFontSize(30)
        tp.SetColor(0.118, 0.184, 0.361)
        txt.SetPosition(30, size[1] - 60)
        ren.AddViewProp(txt)
        win.Render()
        f = vtk.vtkWindowToImageFilter()
        f.SetInput(win)
        f.Update()
        w = vtk.vtkPNGWriter()
        w.SetFileName(str(path))
        w.SetInputConnection(f.GetOutputPort())
        w.Write()

    col = lambda k: fb.COLOURS[fb.PARTS[k][0]]
    cap2 = parts["P9_pin_cap"].mirror("YZ", (p.width / 2, 0, 0))
    layers = fb.p4_cover_layers(p)
    layer_col = {"blue": fb.COLOURS["blue"], "cream": fb.COLOURS["cream"],
                 "orange": fb.COLOURS["orange"], "lines": fb.COLOURS["blue"]}

    def scene(angle, with_board=True):
        out = []
        for k, s in parts.items():
            if k == "P4_front_cover":
                continue
            out.append((fb.open_lid(s, p, angle) if k in fb.LID_PARTS else s, col(k)))
        for k, s in layers.items():
            out.append((fb.open_lid(s, p, angle), layer_col[k]))
        out.append((cap2, fb.COLOURS["orange"]))
        if with_board and angle > 0:
            # draw the visible screen as a dark panel in the window
            scx, scy = p.screen_centre
            ww, wh = p.screen_active
            scr = fb.box(scx - ww / 2, scx + ww / 2, scy - wh / 2, scy + wh / 2, p.seam + p.bezel_t - 0.05, p.seam + p.bezel_t + 0.2)
            out.append((fb.open_lid(scr, p, angle), (0.12, 0.18, 0.36)))
        return out

    rd = OUT / "renders"
    rd.mkdir(exist_ok=True)
    views = [
        ("closed", 0.0, 35, -30, "Closed: Flora of Focus, Vol. I"),
        ("cover_top", 0.0, 90, 0, "Cover art (placeholder)"),
        ("open", p.stop_angle, 24, -25, f"Open at the {p.stop_angle:.0f} deg stop"),
        ("open_side", p.stop_angle, 0, 90, "Side view at the stop: hinge and rear foot"),
        ("closed_back", 0.0, 22, 150, "Spine and hinge end"),
    ]
    for name, ang, el, az, title in views:
        draw(rd / f"{name}.png", scene(ang), el, az, title)

    off = {"P2_back_cover": -25, "P1_base_shell": 0, "P7_contents_inlay": 18, "P6_plate_bezel": 36,
           "P3_lid_frame": 55, "P4_front_cover": 80, "P5_lower_spine": 0, "P8_upper_spine": 55, "P9_pin_cap": 0}
    shapes = []
    for k, s in parts.items():
        dy = 30 if k in ("P5_lower_spine", "P8_upper_spine") else 0
        shapes.append((s.translate((0, dy, off[k])), col(k)))
    shapes.append((fb.ballast_dummy(p).translate((0, 0, -12)), (0.55, 0.55, 0.58)))
    shapes.append((fb.under_plate_dummy(p).translate((0, 0, -12)), (0.55, 0.55, 0.58)))
    shapes.append((fb.battery_dummy(p).translate((0, 0, -12)), (0.72, 0.72, 0.78)))
    shapes.append((fb.board_dummy(p).translate((0, 0, 45)), (0.15, 0.15, 0.15)))
    draw(rd / "exploded.png", shapes, 24, -35, "Exploded (closed orientation)", size=(1400, 1400))

    # section through the hinge middle, closed and at the stop
    from matplotlib.patches import Polygon as MPoly
    fig, axs = plt.subplots(1, 2, figsize=(12, 5), dpi=140)
    for ax, ang, x in ((axs[0], 0.0, 40.0), (axs[1], p.stop_angle, 40.0)):
        for k, s in parts.items():
            shp = fb.open_lid(s, p, ang) if k in fb.LID_PARTS else s
            try:
                sec = shp.section(cq.Face.makePlane(None, None, (x, 0, 0), (1, 0, 0))) if False else \
                    cq.Workplane("XY").add(shp.val().intersect(cq.Solid.makeBox(0.2, 400, 400, cq.Vector(x, -100, -100))))
                vs, ts = sec.val().tessellate(0.1, 0.2)
            except Exception:
                continue
            if not ts:
                continue
            for t in ts:
                ax.add_patch(MPoly([(vs[i].y, vs[i].z) for i in t], closed=True, color=col(k), lw=0))
        ay, az = p.axis
        ax.plot([ay], [az], "k+", ms=10)
        ax.axhline(p.desk, color="#888", lw=0.8)
        ax.set_aspect("equal")
        ax.set_xlim(-5, 130 if ang == 0 else 135)
        ax.set_ylim(p.desk - 3, 40 if ang == 0 else 115)
        ax.set_title(f"Section at X={x:.0f} mm, {'closed' if ang == 0 else f'open {ang:.0f} deg'}", fontsize=10)
    fig.savefig(rd / "hinge_section.png", bbox_inches="tight", facecolor="white")
    plt.close(fig)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--checks", action="store_true", help="checks only")
    ap.add_argument("--no-render", action="store_true")
    ap.add_argument("--render-only", action="store_true")
    a = ap.parse_args()
    p = fb.Params()
    R = Report()
    parts = fb.build_all(p)
    if a.render_only:
        render(p, parts)
        return
    run_checks(p, parts, R)
    if not a.checks:
        export(p, parts, R)
        if not a.no_render:
            render(p, parts)
            R("renders written")
    (OUT / "renders").mkdir(exist_ok=True)
    (OUT / "renders" / "report.txt").write_text("\n".join(R.lines) + "\n")
    sys.exit(1 if R.fail else 0)


if __name__ == "__main__":
    main()

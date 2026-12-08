"""Flora of Focus: parametric enclosure for the Pomodoro desk timer.

A small cloth-bound field album, bound along its top (long) edge, that opens
like a laptop. The Waveshare ESP32-S3-Touch-LCD-2.8 sits landscape in the lid.

Coordinate system (book CLOSED, lying on a desk):
    X  along the spine (left to right as you face the front edge)
    Y  from the front edge (Y=0, nearest you) back to the spine
    Z  up. Z=0 is the underside of the back cover board (P2).
The hinge axis runs along X at (Y = p.depth, Z = seam).
Opening the lid is a rotation of -angle about +X through the axis.

Every dimension lives in `Params`. Values marked MEASURE are best guesses until
the real board / battery are measured; change them and rebuild.

Parts
    P1  base shell        cream  tray, open underneath, prints top face down
    P2  back cover board  blue   underside of the book, screws to P1 from below
    P3  lid frame         cream  frame around the board, prints seam face down
    P4  front cover board blue+  cover art relief, glued to P3/P8 on pins
    P5  lower spine       blue   base half of the hinge + rear foot, prints on end
    P6  plate bezel       cream  frames the screen, the lid's service panel
    P7  contents inlay    cream  contents page (or a printed card) over the speaker
    P8  upper spine       blue   lid half of the hinge, prints on end
    P9  pin caps (x2)     orange press-in caps that keep the hinge pins in
"""
from __future__ import annotations

import math
from dataclasses import dataclass, field

import cadquery as cq
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from shapely.geometry import Polygon

FONTS = Path(__file__).resolve().parent / "fonts"


# --------------------------------------------------------------------------- #
# Parameters
# --------------------------------------------------------------------------- #
@dataclass
class Params:
    # ---- overall book ----
    width: float = 84.0           # cover width along the spine (X): board + USB socket + page margins
    depth: float = 89.0           # front edge of cover to hinge axis (Y): bezel + page margins + hinge zone
    min_half_t: float = 13.0      # minimum thickness of each half (cover board + shell)
    cover_t: float = 2.0          # cover board thickness (P2, P4)
    overhang: float = 2.0         # cover boards overhang the page block (front, sides)
    wall: float = 1.6             # shell walls (4 perimeters at 0.4 mm)
    joint_y: float | None = None  # where the shells meet the spine parts (default depth - 12)
    groove_w: float = 2.0         # joint groove between front cover and upper spine
    cover_end_y: float | None = None  # rear edge of front cover P4 (default depth - 4)

    # ---- hinge ----
    stop_angle: float = 105.0     # lid hard stop (deg). Base rear face is sloped (stop-90) deg
    stop_clear: float = 0.2       # gap between lid rear face and base slope at the stop
    spine_inner_clear: float = 0.4  # radial gap between the lid's round edge and P5
    spine_outer_r: float = 16.0   # P5 outer radius about the axis (closed depth = depth + this)
    spine_foot_back: float = 19.0 # flat rear foot reaches this far behind the axis (Y)
    rear_pad_t: float = 0.5       # silicone/felt strip under P5's foot (foot is raised by this)
    spine_corner_r: float = 6.0   # rounding of the foot's rear bottom corner
    knuckle_r: float = 5.0        # end-knuckle radius around the pin
    knuckle_clear: float = 0.4    # radial / axial clearance around knuckles
    base_knuckle_len: float = 12.0  # P5 end knuckles, from the cover edge inward
    lid_knuckle_len: float = 18.0   # P8 knuckles next to them (the pin ends inside these)
    pin_d: float = 3.0            # steel pin diameter
    pin_len: float = 26.0
    pin_hole_base: float = 3.15   # slip fit in P5 (pin is held by the P9 cap)
    pin_hole_lid: float = 3.3     # running fit in P8
    cap_d: float = 6.0            # P9 cap diameter (counterbore in P5 end face)
    cap_t: float = 1.6            # cap head depth (sits flush)
    cap_peg_d: float = 3.3        # cap peg: ~0.15 interference in the 3.15 pin hole (+ a drop of CA)
    cap_peg_l: float = 2.0
    wire_bore_d: float = 7.0      # hollow middle of the hinge (MX1.25 plug ~5 x 3.5 passes)
    ribbon_w: float = 10.0        # grosgrain bookmark ribbon, glued in P5's slot, covers the wire gap
    wire_slot_w: float = 7.0      # radial exits into lid and base
    wire_x: tuple | None = None   # X range of the hollow wire passage (default: centre +-13)

    # ---- board (Waveshare ESP32-S3-Touch-LCD-2.8, landscape) ----
    board_w: float = 73.06        # outline, Waveshare wiki
    board_h: float = 50.54
    board_stack: float = 9.0      # MEASURE. Estimate: LCD+touch ~4.0, PCB 1.6, MX1.25/USB-C parts on the back ~3.4
    board_clear: float = 0.3      # gap around board outline
    board_foam: float = 0.5       # minimum foam pad between board back and P4
    screen_active: tuple = (57.6, 43.2)
    screen_window_clear: float = 0.3
    screen_offset: tuple = (0.0, 0.0)  # MEASURE: active-area centre minus board centre (X, Y)
    bezel_front_margin: float = 6.3    # page margin between the lid's top edge and the bezel
    board_mount_holes: list = field(default_factory=list)  # MEASURE: [(x, y)] from board centre; empty = clamp only

    # ---- ports on the board edge (MEASURE) ----
    usb_side: int = +1            # +1 = port on the +X edge, -1 = -X edge
    usb_y: float = 0.0            # port centre along the edge, from board centre (lid Y)
    usb_z: float = 7.2            # MEASURE. Estimate: port on the PCB back, centre 1.6 above it (4.0 + 1.6 + 1.6)
    usb_opening: tuple = (9.4, 3.6)  # USB-C receptacle mouth in the page edge (W x H, rounded)
    usb_socket: tuple = (11.0, 12.0, 5.2)  # MEASURE on arrival: FPC extension's female socket board, Y x X x Z
    usb_plug: tuple = (8.6, 2.8)    # FPC extension's male plug body at the board end (W x H)
    button_holes: list = field(default_factory=lambda: [(-12.0, 7.0), (12.0, 7.0)])  # MEASURE (y, z) like usb; kept clear of P3's back face
    button_hole_d: float = 1.8    # pin-press holes for BOOT / RESET / PWR

    # ---- bezel P6 ----
    bezel_t: float = 1.2          # = window lip depth (spec: <= 1.2)
    # bezel extents around the board: sides / top edge / hinge side (room for the ledge, label, screws)
    bezel_ext: tuple = (38.4, 27.1, 38.5)
    bezel_ledge: float = 1.5      # P3 ledge the bezel rests on
    bezel_screw_x: tuple = (-22.0, 22.0)  # two M2 screws on the hinge-side edge (from centre)
    bezel_rule_off: float = 2.0   # engraved rule around the window
    bezel_rule_w: float = 0.9          # >= 0.8 so it survives slicing
    engrave: float = 0.4
    bezel_caption: str = "Drawn from life, one quiet hour at a time"  # printed label, not modelled

    # ---- base contents ----
    ballast: tuple = (76.0, 25.0, 10.0)    # one stock 25 x 10 bright (cold-drawn) steel flat bar, cut to 76 (~149 g)
    ballast_recess: float = 0.6           # depth of the bar's locating recess in P2 (deepen if the bar is thick)
    under_plate: tuple = (76.0, 40.0, 3.0)  # steel plate under the battery and speaker (~72 g); insulate with Kapton tape
    speaker_shim: float = 2.0             # extra steel under the speaker only (fills the space below it)
    ballast_y0: float = 4.75
    battery: tuple = (50.0, 40.0, 6.0)    # LP604050 LiPo, ~1500 mAh, 6.0 x 40 x 50 mm, MX1.25 lead
    battery_pos: tuple | None = None      # min corner (X, Y)
    speaker: tuple = (20.0, 30.0, 4.5)    # 2030 speaker, turned 90 deg to sit beside the battery
    speaker_pos: tuple | None = None
    speaker_hole_d: float = 1.5
    speaker_slots: int = 3
    speaker_slot: tuple = (12.0, 1.5)     # side page-edge slots (Y length x Z height)
    inlay_rect: tuple | None = None       # x0, x1, y0, y1 of the contents plate on top of P1 (inside the bezel outline)
    inlay_t: float = 0.6          # P7 is tipped on top of P1; the lid's bezel sits this much deeper
    caption_label: tuple = (50.0, 10.0, 0.4)  # recess in P6 for a printed paper caption label

    # ---- magnets and sensor ----
    magnet: tuple = (4.0, 3.0)            # lid closing discs d x t, in P3's strip above the screen
    magnet_skin: float = 0.6              # P1 blind pockets: skin left on the visible face (try a test coupon)
    lid_magnet_skin: float = 1.9          # P3 blind pockets: sets the closing gap (2.5 mm to the base discs, ~1.1 N pair)
    sensor_magnet: tuple = (4.0, 1.0)     # base discs in P1's top wall: hall target + one under each lid magnet
    magnet_clear: float = 0.15
    magnet_xy: list | None = None         # front corners
    sensor_xy: tuple | None = None        # hall sensor in lid / target magnet in base
    screws_p2: list | None = None
    insert_hole: float = 3.2              # M2 heat-set insert hole
    insert_depth: float = 4.0
    m2_clear: float = 2.4
    m2_head: float = 4.2
    bezel_csk_d: float = 4.6              # bezel screws: M2 head ends level with the label recess floor
    boss_d: float = 7.0
    spine_screws_x: list | None = None    # P1->P5, P3->P8

    # ---- feet ----
    foot: tuple = (7.9, 2.2)              # silicone bumper d x h (e.g. 3M SJ5302)
    foot_xy: list | None = None

    # ---- cover art (placeholder; final art designed separately) ----
    relief: float = 0.4                   # per ink layer
    title: str = "Flora of Focus"
    cover_design: str = "label"      # cover_designs.py: label (chosen) | cutpaper | specimen
    cover_margin: float = 5.0             # cream panel inset from the cover edge
    cover_band: float = 15.0              # blue title band at the panel's foot
    cover_title_size: float = 9.0
    cover_vol_size: float = 6.5           # Plex Mono Bold: >= 6.5 keeps strokes >= 0.8 mm
    cover_line: float = 1.0               # blue linework width (spec: >= 0.8)
    volume: str = "VOL. I"
    font: str = "Fraunces"
    font_path: str | None = str(FONTS / "Fraunces-SemiBoldItalic.ttf")   # OFL, bundled
    mono_font: str = "IBM Plex Mono"
    mono_font_path: str | None = str(FONTS / "IBMPlexMono-Bold.ttf")    # OFL, bundled
    locate_pin_d: float = 1.75          # dowels: offcuts of 1.75 mm filament
    locate_pin_h: float = 2.0
    locate_pin_clear: float = 0.25

    def __post_init__(self):
        W, D = self.width, self.depth
        if self.joint_y is None:
            self.joint_y = D - 12.0
        if self.cover_end_y is None:
            self.cover_end_y = D - 4.0
        if self.wire_x is None:
            self.wire_x = (W / 2 - 11.0, W / 2 + 11.0)
        c = 4.5   # corner boss / magnet inset from the page edge
        x0, x1, y0 = self.overhang, W - self.overhang, self.overhang
        if self.magnet_xy is None:
            # in the lid's front strip (above the screen), over the steel bar in the base
            # as far back as a 0.8 mm wall to the bezel pocket allows (more of the disc over the bar)
            my = self.bezel_rect[2] - 0.8 - self.magnet[0] / 2 - self.magnet_clear
            self.magnet_xy = [(W / 2 - 15.0, my), (W / 2 + 15.0, my)]
        if self.screws_p2 is None:
            # rear only: P2's front edge hooks under lips in P1 (p2_front_hooks), which frees the
            # front for a full-width steel bar
            ry = self.joint_y - 2.6      # boss runs into the rear wall, clipped at the joint
            self.screws_p2 = [(x0 + c, ry), (x1 - c, ry)]
        if self.spine_screws_x is None:
            self.spine_screws_x = [22.0, W - 22.0]
        if self.foot_xy is None:
            self.foot_xy = [(12.0, 12.0), (W - 12.0, 12.0)]
        bx0, bx1, by0, by1 = self.bezel_rect
        if self.inlay_rect is None:
            self.inlay_rect = (bx0 + 0.6, bx1 - 0.6, by0 + 0.6, by1 - 0.6)
        if self.sensor_xy is None:
            # front-left corner, clear of the bar's end and >= 20 mm from the closing magnets
            self.sensor_xy = (x0 + 1.2 + 2.0, y0 + 1.2 + 1.75)
        if self.battery_pos is None:
            self.battery_pos = (x0 + self.wall + 0.6, self.ballast_y0 + self.ballast[1] + 0.3)
        if self.speaker_pos is None:
            ix1 = self.inlay_rect[1]
            self.speaker_pos = (ix1 - self.speaker[0] - 1.5, self.battery_pos[1] + 5.0)

    # ------------------------------------------------------------------ #
    # derived values
    # ------------------------------------------------------------------ #
    @property
    def lid_needed(self) -> float:
        return self.inlay_t + self.bezel_t + self.board_stack + self.board_foam + self.cover_t

    @property
    def half_t(self) -> float:
        """Both halves share one thickness so the hinge geometry stays symmetric."""
        return max(self.min_half_t, math.ceil(self.lid_needed * 10 - 1e-6) / 10)

    @property
    def seam(self) -> float:
        return self.half_t

    @property
    def top(self) -> float:
        return 2 * self.half_t

    @property
    def bezel_face(self) -> float:
        """Z of the bezel's visible face (recessed into the lid by the contents plate)."""
        return self.seam + self.inlay_t

    @property
    def x0(self) -> float:   # page block (shells) X range
        return self.overhang

    @property
    def x1(self) -> float:
        return self.width - self.overhang

    @property
    def y0(self) -> float:
        return self.overhang

    @property
    def axis(self) -> tuple:
        return (self.depth, self.seam)

    @property
    def slope(self) -> float:
        return self.stop_angle - 90.0

    @property
    def desk(self) -> float:
        return -self.foot[1]

    @property
    def lid_r(self) -> float:
        return self.half_t

    @property
    def screen_centre(self) -> tuple:
        return (self.width / 2, self.y0 + self.bezel_front_margin + self.bezel_ext[1])

    @property
    def board_rect(self) -> tuple:
        cx, cy = self.screen_centre
        cx -= self.screen_offset[0]
        cy -= self.screen_offset[1]
        return (cx - self.board_w / 2, cx + self.board_w / 2, cy - self.board_h / 2, cy + self.board_h / 2)

    @property
    def bezel_rect(self) -> tuple:
        cx, cy = self.screen_centre
        sx, top, bot = self.bezel_ext
        return (cx - sx, cx + sx, cy - top, cy + bot)

    @property
    def lid_cavity(self) -> tuple:
        bx0, bx1, by0, by1 = self.bezel_rect
        e = self.bezel_ledge
        return (bx0 + e, bx1 - e, by0 + e, by1 - e)


# --------------------------------------------------------------------------- #
# Small geometry helpers
# --------------------------------------------------------------------------- #
def box(x0, x1, y0, y1, z0, z1) -> cq.Workplane:
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl_x(y, z, r, x0, x1) -> cq.Workplane:
    """Cylinder along X."""
    return cq.Workplane("YZ", origin=(x0, 0, 0)).center(y, z).circle(r).extrude(x1 - x0)


def cyl_z(x, y, r, z0, z1) -> cq.Workplane:
    return cq.Workplane("XY", origin=(0, 0, z0)).center(x, y).circle(r).extrude(z1 - z0)


def cyl_y(x, z, r, y0, y1) -> cq.Workplane:
    # XZ workplane normal is -Y; build at y1 and extrude toward +Y by negative trick
    return cq.Workplane("XZ", origin=(0, y1, 0)).center(x, z).circle(r).extrude(y1 - y0)


def knuckle_x(p: "Params", xa: float, xb: float, taper_half: str) -> cq.Workplane:
    """Knuckle cylinder on the hinge axis whose `taper_half` ('upper' or 'lower') starts as a
    45 deg cone at xa, so the part prints standing on its -X end without support."""
    ay, az = p.axis
    r = p.knuckle_r
    full = cyl_x(ay, az, r, xa, xb)
    zlo, zhi = (az, az + r + 1) if taper_half == "upper" else (az - r - 1, az)
    half_start = box(xa - 0.01, xa + r, ay - r - 1, ay + r + 1, zlo, zhi)
    cone = cq.Workplane("XY").add(cq.Solid.makeCone(0.2, r, r - 0.2, cq.Vector(xa, ay, az), cq.Vector(1, 0, 0)))
    return full.cut(half_start).union(cone.intersect(half_start))


def prism_yz(pts, x0, x1) -> cq.Workplane:
    return cq.Workplane("YZ", origin=(x0, 0, 0)).polyline(pts).close().extrude(x1 - x0)


def polar(c, r, a_deg):
    a = math.radians(a_deg)
    return (c[0] + r * math.cos(a), c[1] + r * math.sin(a))


def sector_yz(c, r, a0, a1, x0, x1, r_in=0.0, n=48) -> cq.Workplane:
    """Annular sector in the YZ plane (angles from +Y toward +Z), extruded along X."""
    pts = [polar(c, r, a0 + (a1 - a0) * i / n) for i in range(n + 1)]
    if r_in > 0:
        pts += [polar(c, r_in, a1 - (a1 - a0) * i / n) for i in range(n + 1)]
    else:
        pts.append(c)
    return prism_yz(pts, x0, x1)


def rounded_rect_pts(y0, y1, z0, z1, r_br, n=16):
    """Rectangle in YZ with only the (max-Y, min-Z) corner rounded."""
    pts = [(y0, z0), (y1 - r_br, z0)]
    c = (y1 - r_br, z0 + r_br)
    for i in range(1, n):
        pts.append(polar(c, r_br, -90 + 90 * i / n))
    pts += [(y1, z0 + r_br), (y1, z1), (y0, z1)]
    return pts


def slope_front_pts(p: Params, z_lo: float, z_hi: float, y_front: float, clear: float):
    """Polygon (YZ) of everything in front of the base's sloped rear face, between two heights.

    The face is the plane through the hinge axis tilted `slope` deg from vertical,
    moved `clear` toward the front.
    """
    ay, az = p.axis
    t = math.tan(math.radians(p.slope))
    off = clear / math.cos(math.radians(p.slope))

    def y_at(z):
        return ay - (az - z) * t - off

    return [(y_front, z_lo), (y_at(z_lo), z_lo), (y_at(z_hi), z_hi), (y_front, z_hi)]


# --------------------------------------------------------------------------- #
# Hinge zone (shared by P5 and P8)
# --------------------------------------------------------------------------- #
def knuckle_ranges(p: Params):
    """X ranges: base (P5) end knuckles, lid (P8) knuckles next to them."""
    L = p.width
    b = [(0.0, p.base_knuckle_len), (L - p.base_knuckle_len, L)]
    c = p.knuckle_clear
    lid = [(p.base_knuckle_len + c, p.base_knuckle_len + c + p.lid_knuckle_len),
           (L - p.base_knuckle_len - c - p.lid_knuckle_len, L - p.base_knuckle_len - c)]
    return b, lid


def wire_passage(p: Params, part: str) -> cq.Workplane:
    """Hollow hinge middle plus a radial exit into the lid or the base."""
    ay, az = p.axis
    xa, xb = p.wire_x
    bore = cyl_x(ay, az, p.wire_bore_d / 2, xa, xb)
    w = p.wire_slot_w / 2
    if part == "lid":
        ang = 150.0   # toward the lid cavity
        length = 26.0
    else:
        ang = -150.0  # toward the base cavity
        length = 26.0
    a = math.radians(ang)
    d = (math.cos(a), math.sin(a))
    n = (-d[1], d[0])
    pts = [(ay + n[0] * w, az + n[1] * w),
           (ay + n[0] * w + d[0] * length, az + n[1] * w + d[1] * length),
           (ay - n[0] * w + d[0] * length, az - n[1] * w + d[1] * length),
           (ay - n[0] * w, az - n[1] * w)]
    slot = prism_yz(pts, xa + 3, xb - 3)
    return bore.union(slot)


# --------------------------------------------------------------------------- #
# Parts
# --------------------------------------------------------------------------- #
def p5_lower_spine(p: Params) -> cq.Workplane:
    """Base half of the hinge: sloped stop face, end knuckles, lower spine and the flat rear foot."""
    ay, az = p.axis
    yb = ay + p.spine_foot_back
    # outline: rect from joint to foot, desk to seam, rear-bottom corner rounded,
    # rear-top region bounded by the spine radius
    zf = p.desk + p.rear_pad_t
    outline = prism_yz(rounded_rect_pts(p.joint_y, yb, zf, az, p.spine_corner_r), 0, p.width)
    round_top = sector_yz(p.axis, p.spine_outer_r, -90, 0, 0, p.width)
    keep_round = box(0, p.width, ay, yb + 1, zf + p.spine_corner_r + 4, az + 1)
    outline = outline.cut(keep_round.cut(round_top))
    # lid sweep: everything within (lid_r + clear) of the axis, from the slope face round to the seam
    r_sw = p.lid_r + p.spine_inner_clear
    sweep = sector_yz(p.axis, r_sw, -p.slope - 90 - 0.0, 0.0, -1, p.width + 1)
    # keep the slope face itself exact (plane with clearance): rebuild front region
    front = prism_yz(slope_front_pts(p, p.desk - 1, az, p.joint_y - 1, p.stop_clear), -1, p.width + 1)
    sweep = sweep.cut(front)
    body = outline.cut(sweep)

    base_k, lid_k = knuckle_ranges(p)
    for (xa, xb) in base_k:
        # the far ear's upper half starts in the air when printed on end: taper it
        ear = cyl_x(ay, az, p.knuckle_r, xa, xb) if xa == 0.0 else knuckle_x(p, xa, xb, "upper")
        body = body.union(ear)
    for (xa, xb) in lid_k:
        c = p.knuckle_clear
        body = body.cut(cyl_x(ay, az, p.knuckle_r + c, xa - c, xb + c))
    # pin holes (slip) from each end face, plus cap counterbores
    for (xa, xb), outer in zip(base_k, (0.0, p.width)):
        body = body.cut(cyl_x(ay, az, p.pin_hole_base / 2, xa - 1, xb + 1))
        if outer == 0.0:
            body = body.cut(cyl_x(ay, az, p.cap_d / 2 + 0.1, -1, p.cap_t))
        else:
            body = body.cut(cyl_x(ay, az, p.cap_d / 2 + 0.1, p.width - p.cap_t, p.width + 1))
    body = body.cut(wire_passage(p, "base"))
    # horizontal screws from inside P1 into inserts in P5
    for x in p.spine_screws_x:
        body = body.cut(cyl_y(x, p.cover_t + 4.0, p.insert_hole / 2, p.joint_y - 0.1, p.joint_y + p.insert_depth + 0.5))
    # ribbon slot (bookmark glued in here, peeks out at the front when closed)
    rw = p.ribbon_w / 2 + 0.25   # wide enough to lie over the wire gap in the gutter
    body = body.cut(box(p.width / 2 - rw, p.width / 2 + rw, p.joint_y - 0.1, p.joint_y + 1.2, az - 1.4, az + 0.1))
    return body


def p8_upper_spine(p: Params) -> cq.Workplane:
    """Lid half of the hinge: rounded upper spine (rolls into P5) and lid knuckles."""
    ay, az = p.axis
    zc = p.top - p.cover_t
    g0, g1 = p.cover_end_y, p.cover_end_y + p.groove_w
    pts = [(p.joint_y, az), (ay, az), (ay, zc), (g1, zc), (g1, p.top), (ay, p.top)]
    # body under the cover and the groove, then the quarter round
    body = prism_yz([(p.joint_y, az), (ay, az), (ay, p.top), (g1, p.top), (g1, zc), (p.joint_y, zc)], 0, p.width)
    body = body.union(sector_yz(p.axis, p.lid_r, 0, 90, 0, p.width))
    base_k, lid_k = knuckle_ranges(p)
    c = p.knuckle_clear
    for (xa, xb) in base_k:
        body = body.cut(cyl_x(ay, az, p.knuckle_r + c, xa - c if xa > 0 else -1, xb + c if xb < p.width else p.width + 1))
    for (xa, xb) in lid_k:
        body = body.union(knuckle_x(p, xa, xb, "lower"))
    # pin holes: from each base knuckle into the lid knuckle
    for (bxa, bxb), (lxa, lxb) in zip(base_k, lid_k):
        if bxa == 0.0:
            x_end = p.pin_len - 0.0 + 0.5
            body = body.cut(cyl_x(ay, az, p.pin_hole_lid / 2, lxa - 1, max(lxb, x_end)))
        else:
            x_start = p.width - p.pin_len - 0.5
            body = body.cut(cyl_x(ay, az, p.pin_hole_lid / 2, min(lxa, x_start), lxb + 1))
    body = body.cut(wire_passage(p, "lid"))
    # inserts for screws coming from inside P3
    for x in p.spine_screws_x:
        body = body.cut(cyl_y(x, az + 5.0, p.insert_hole / 2, p.joint_y - 0.1, p.joint_y + p.insert_depth + 0.5))
    # locating pin holes for P4
    for x in (12.0, p.width - 12.0):
        body = body.cut(cyl_z(x, (p.joint_y + p.cover_end_y) / 2, (p.locate_pin_d + p.locate_pin_clear) / 2, zc - 2.5, zc + 0.1))
    return body


def p1_base(p: Params) -> cq.Workplane:
    z0, z1 = p.cover_t, p.seam
    w = p.wall
    body = box(p.x0, p.x1, p.y0, p.joint_y, z0, z1)
    cav = box(p.x0 + w, p.x1 - w, p.y0 + w, p.joint_y - w, z0 - 1, z1 - w)
    body = body.cut(cav)
    # bosses: P2 screws (insert from below) + magnet pockets from the top
    for (x, y) in p.screws_p2:
        body = body.union(cyl_z(x, y, p.boss_d / 2, z0, z1).intersect(box(p.x0, p.x1, p.y0, p.joint_y, z0, z1)))
        body = body.cut(cyl_z(x, y, p.insert_hole / 2, z0 - 0.1, z0 + p.insert_depth + 0.5))
    # hall-switch target disc: pocket from below in the top wall, skin on the visible face
    # (no closing magnets in the base: the lid's magnets pull on the steel bar)
    # Same 4 x 1 disc under each lid magnet: it sits over the steel bar and closes the book.
    # Pockets stay inside the 1.6 mm wall (1.0 pocket + 0.6 skin), nothing hangs below it.
    smd, smt = p.sensor_magnet
    ztop = z1 - p.magnet_skin
    for (x, y) in [p.sensor_xy] + list(p.magnet_xy):
        body = body.cut(cyl_z(x, y, smd / 2 + p.magnet_clear, z1 - w - 0.1, ztop))
    # slots for P2's front hooks
    for h in p2_front_hooks(p, grow=0.2):
        body = body.cut(h)
    # speaker: locating ribs + "dotted leader" sound holes + side slots
    sx, sy = p.speaker_pos
    sw, sh, st = p.speaker
    rib = 1.2
    ring = box(sx - rib - 0.3, sx + sw + rib + 0.3, sy - rib - 0.3, sy + sh + rib + 0.3, z1 - w - 2.0, z1 - w)
    ring = ring.cut(box(sx - 0.3, sx + sw + 0.3, sy - 0.3, sy + sh + 0.3, z1 - w - 3, z1))
    ring = ring.cut(box(sx + 4, sx + sw - 4, sy - 5, sy + sh + 5, z1 - w - 3, z1))   # leave corners only
    ring = ring.cut(box(sx - 5, sx + sw + 5, sy + 4, sy + sh - 4, z1 - w - 3, z1))
    body = body.union(ring)
    rows, cols = int((sh - 5) // 3.2) + 1, int((sw - 6) // 3.0) + 1
    for row in range(rows):
        yy = sy + 2.5 + row * (sh - 5) / (rows - 1)
        for k in range(cols):
            xx = sx + 3 + k * (sw - 6) / (cols - 1)
            body = body.cut(cyl_z(xx, yy, p.speaker_hole_d / 2, z1 - w - 1, z1 + 1))
    sl, sz = p.speaker_slot
    ymid = sy + sh / 2
    for i in range(p.speaker_slots):
        zc = z0 + 2.2 + i * 2.6
        body = body.cut(box(p.x1 - w - 1, p.x1 + 1, ymid - sl / 2, ymid + sl / 2, zc - sz / 2, zc + sz / 2))
    # wire hole through the rear wall, lined up with P5's exit
    xa, xb = p.wire_x
    body = body.cut(box(xa + 3, xb - 3, p.joint_y - w - 1, p.joint_y + 1, z0 + 0.5, z0 + 0.5 + p.wire_slot_w))
    # screws into P5 (from inside the tray, heads inside)
    for x in p.spine_screws_x:
        body = body.cut(cyl_y(x, p.cover_t + 4.0, p.m2_clear / 2, p.joint_y - w - 1, p.joint_y + 1))
    return body


def p2_front_hooks(p: Params, grow: float = 0.0):
    """P2's front edge: two corner hooks (post + nose) that catch in slots in P1's front wall.
    Fit the noses first, swing P2 up, then the two rear screws. grow = clearance (P1 slots)."""
    z0 = p.cover_t
    y_in = p.y0 + p.wall          # inner face of P1's front wall
    g, k = grow, grow * (2 ** 0.5 - 1)
    # side profile (Y, Z): post + a 0.6 mm nose with a 45 deg underside (prints clean, leads in);
    # the slot leaves 0.8 mm of P1's front wall
    prof = [(y_in + 0.05 - g, z0 - 0.01), (y_in + 0.85 + g, z0 - 0.01), (y_in + 0.85 + g, z0 + 2.4 + g),
            (y_in - 0.6 - g, z0 + 2.4 + g), (y_in - 0.6 - g, z0 + 1.8 - k), (y_in + 0.05 - g, z0 + 1.15 - k)]
    out = []
    for xc in (p.width / 2 - 25.0, p.width / 2 + 25.0):
        xa, xb = xc - 5.0 - g, xc + 5.0 + g
        out.append(cq.Workplane("YZ", origin=(xa, 0, 0)).polyline(prof).close().extrude(xb - xa))
    return out


def p2_back_cover(p: Params) -> cq.Workplane:
    body = box(0, p.width, 0, p.joint_y, 0, p.cover_t)
    for (x, y) in p.screws_p2:
        body = body.cut(cyl_z(x, y, p.m2_clear / 2, -1, p.cover_t + 1))
        body = body.cut(cq.Workplane("XY").center(x, y).circle(p.m2_head / 2).extrude(1.3)
                        .union(cq.Workplane("XY", origin=(0, 0, 1.3)).center(x, y).circle(p.m2_head / 2)
                               .workplane(offset=0.9).circle(p.m2_clear / 2).loft()))
    # ballast locating recess on the inside face
    bx, by, bz = p.ballast
    x0 = (p.width - bx) / 2
    body = body.cut(box(x0 - 0.3, x0 + bx + 0.3, p.ballast_y0 - 0.3, p.ballast_y0 + by + 0.3, p.cover_t - p.ballast_recess, p.cover_t + 1))
    for h in p2_front_hooks(p):
        body = body.union(h)
    # foot locating dimples
    for (x, y) in p.foot_xy:
        body = body.cut(cyl_z(x, y, p.foot[0] / 2 + 0.2, -1, 0.3))
    return body


def p3_lid_frame(p: Params) -> cq.Workplane:
    z0 = p.seam
    zb = p.bezel_face + p.bezel_t   # back of the bezel = front of the board glass
    zc = p.top - p.cover_t
    body = box(p.x0, p.x1, p.y0, p.joint_y, z0, zc)
    bx0, bx1, by0, by1 = p.bezel_rect
    cx0, cx1, cy0, cy1 = p.lid_cavity
    body = body.cut(box(bx0, bx1, by0, by1, z0 - 1, zb))                                                  # bezel pocket (+ recess for P7)
    for h in _front_hooks(p, grow=0.15, zgrow=0.25):   # room for the tongue to sag a little
        body = body.cut(h)                                                   # lips for P6's front hooks
    body = body.cut(box(cx0, cx1, cy0, cy1, z0 - 1, zc + 1))                # open frame (P4 is the back)
    body = body.union(socket_backstop(p))
    # bezel screw bosses on the hinge side (inserts)
    cx = p.width / 2
    for dx in p.bezel_screw_x:
        x, y = cx + dx, bezel_screw_y(p)
        body = body.union(cyl_z(x, y, 3.5, zb, zc).intersect(box(x - 4, x + 4, y - 4, cy1 + 0.0 + 4, z0, zc)))
        body = body.cut(cyl_z(x, y, p.insert_hole / 2, z0, zb + p.insert_depth + 0.5))
    # closing magnets: blind pockets from the cover side, a thin skin hides them on the page
    md, mt = p.magnet
    for (x, y) in p.magnet_xy:
        body = body.cut(cyl_z(x, y, md / 2 + p.magnet_clear, z0 + p.lid_magnet_skin, zc + 1))
    # lid sensor: hall switch on a small board, in a blind pocket in the front strip
    # (0.8 mm skin on the seam face), open to the cavity for its wires
    sx_, sy_ = p.sensor_xy
    body = body.cut(box(sx_ - 2.0, sx_ + 2.0, sy_ - 1.75, cy0 + 0.5, z0 + 0.8, zc + 1))   # >= 1.2 mm to both page edges
    # USB-C: female socket of a short FPC extension, in the side page edge
    body = body.cut(usb_socket_cut(p))
    bx0_, bx1_, by0_, by1_ = p.board_rect
    bcy = (by0_ + by1_) / 2
    for (yy, zz) in p.button_holes:
        xa, xb = (bx1_ - 1, p.x1 + 1) if p.usb_side > 0 else (p.x0 - 1, bx0_ + 1)
        body = body.cut(cyl_x(bcy + yy, zb + zz, p.button_hole_d / 2, xa, xb))
    # wire passage from P8 into the cavity
    xa, xb = p.wire_x
    body = body.cut(box(xa + 3, xb - 3, cy1 - 1, p.joint_y + 1, z0 + 2.0, z0 + 2.0 + p.wire_slot_w))
    # screws into P8 (counterbored from the cavity side)
    for x in p.spine_screws_x:
        body = body.cut(cyl_y(x, z0 + 5.0, p.m2_clear / 2, cy1 - 1, p.joint_y + 1))
    # locating pin holes for P4
    for (x, y) in _p4_pins(p):
        if y < p.joint_y:
            body = body.cut(cyl_z(x, y, (p.locate_pin_d + p.locate_pin_clear) / 2, zc - 2.5, zc + 0.1))
    return body


def bezel_screw_y(p: Params) -> float:
    """The two bezel screws sit on the hinge-side wall, under the printed caption label."""
    return p.lid_cavity[3] - 2.9


def caption_label_y(p: Params) -> float:
    """Label centre: low enough that its paper covers the two countersunk screw heads."""
    return bezel_screw_y(p) + p.bezel_csk_d / 2 + 0.3 - p.caption_label[1] / 2


def usb_socket_geom(p: Params):
    """Centre (y, z) of the USB-C socket in the lid's page edge."""
    bx0, bx1, by0, by1 = p.board_rect
    # socket sits in the strip between the board's hinge-side edge and the hinge, so the
    # page margins beside the screen stay narrow
    y = by1 + p.board_clear + 0.3 + p.usb_socket[0] / 2
    z = (p.seam + p.top - p.cover_t) / 2
    return y, z


def usb_socket_cut(p: Params) -> cq.Workplane:
    y, z = usb_socket_geom(p)
    sy, sx, sz = p.usb_socket
    ow, oh = p.usb_opening
    cx0, cx1, cy0, cy1 = p.lid_cavity
    if p.usb_side > 0:
        wall_in = p.x1 - p.wall
        pocket = box(cx1 - 1, wall_in, y - sy / 2, y + sy / 2, z - sz / 2, z + sz / 2)
        mouth = (cq.Workplane("YZ", origin=(wall_in - 0.1, 0, 0)).center(y, z)
                 .slot2D(ow, oh).extrude(p.wall + 1.2))
    else:
        wall_in = p.x0 + p.wall
        pocket = box(wall_in, cx0 + 1, y - sy / 2, y + sy / 2, z - sz / 2, z + sz / 2)
        mouth = (cq.Workplane("YZ", origin=(p.x0 - 1.1, 0, 0)).center(y, z)
                 .slot2D(ow, oh).extrude(p.wall + 1.2))
    return pocket.union(mouth)


def socket_backstop(p: Params) -> cq.Workplane:
    """45 deg gusset off the cavity's hinge-side wall, behind the inner end of the USB-C socket
    board, so pushing a cable in can't shove the socket into the lid (prints without support)."""
    y, z = usb_socket_geom(p)
    sy, sx, sz = p.usb_socket
    cx0, cx1, cy0, cy1 = p.lid_cavity
    zb = p.bezel_face + p.bezel_t
    zc = p.top - p.cover_t
    t = 1.6
    if p.usb_side > 0:
        xs = p.x1 - p.wall - sx - 0.2
        xa, xb = xs - t, xs
    else:
        xs = p.x0 + p.wall + sx + 0.2
        xa, xb = xs, xs + t
    reach = zc - zb
    prof = (cq.Workplane("YZ", origin=(xa, 0, 0))
            .polyline([(cy1 + 0.5, zb), (cy1 + 0.5, zc), (cy1 - reach, zc)]).close().extrude(xb - xa))
    return prof


def _front_hooks(p: Params, grow: float = 0.0, zgrow: float | None = None):
    """P6 front-edge hooks: two tongues that slide under a lip in P3's front strip. Fit P6 hooks
    first, swing it down, then the two hinge-side screws hold it (the board pushes it outward)."""
    bx0, bx1, by0, by1 = p.bezel_rect
    zb = p.bezel_face + p.bezel_t
    cx = p.width / 2
    out = []
    for dx in (-20.0, 20.0):
        out.append(box(cx + dx - 3.0 - grow, cx + dx + 3.0 + grow, by0 - 1.4 - grow, by0 + 0.5,
                       zb - 0.6 - (grow if zgrow is None else zgrow), zb + grow))
    return out


def _p4_pins(p: Params):
    zc_y = (p.joint_y + p.cover_end_y) / 2
    return [(10.0, 10.0), (p.width - 10.0, 10.0), (12.0, zc_y), (p.width - 12.0, zc_y)]


def p6_bezel(p: Params, with_text: bool = True) -> cq.Workplane:
    z0 = p.bezel_face
    c = 0.2
    bx0, bx1, by0, by1 = p.bezel_rect
    body = box(bx0 + c, bx1 - c, by0 + c, by1 - c, z0, z0 + p.bezel_t)
    for h in _front_hooks(p):
        body = body.union(h)
    scx, scy = p.screen_centre
    ww = p.screen_active[0] + 2 * p.screen_window_clear
    wh = p.screen_active[1] + 2 * p.screen_window_clear
    body = body.cut(box(scx - ww / 2, scx + ww / 2, scy - wh / 2, scy + wh / 2, z0 - 1, z0 + 5))
    # board locating corners on the inside face
    b = p.board_rect
    bc = p.board_clear
    corner = 6.0
    for (x, y, sx, sy) in ((b[0], b[2], 1, 1), (b[1], b[2], -1, 1), (b[0], b[3], 1, -1), (b[1], b[3], -1, -1)):
        xo, yo = x - sx * bc, y - sy * bc
        L = box(min(xo, xo - sx * 1.2), max(xo, xo - sx * 1.2), min(yo - sy * 1.2, yo + sy * corner), max(yo - sy * 1.2, yo + sy * corner), z0 + p.bezel_t, z0 + p.bezel_t + 2.0)
        L2 = box(min(xo - sx * 1.2, xo + sx * corner), max(xo - sx * 1.2, xo + sx * corner), min(yo, yo - sy * 1.2), max(yo, yo - sy * 1.2), z0 + p.bezel_t, z0 + p.bezel_t + 2.0)
        keep = box(p.lid_cavity[0] + 0.2, p.lid_cavity[1] - 0.2, p.lid_cavity[2] + 0.2, p.lid_cavity[3] - 0.2, -100, 100)
        part = L.union(L2).intersect(keep)   # where the cavity wall is this close, it locates the board itself
        if part.solids().size():
            body = body.union(part)
    # screw holes (countersunk on the visible face)
    for dx in p.bezel_screw_x:
        x, y = p.width / 2 + dx, bezel_screw_y(p)
        body = body.cut(cyl_z(x, y, p.m2_clear / 2, z0 - 1, z0 + 5))
        body = body.cut(cq.Workplane("XY", origin=(0, 0, z0 - 0.01)).center(x, y).circle(p.bezel_csk_d / 2)
                        .workplane(offset=(p.bezel_csk_d - p.m2_clear) / 2).circle(p.m2_clear / 2).loft())
    if with_text:
        # visible face is z = seam (facing down when closed). Reading "up" = -Y.
        face = cq.Plane(origin=(0, 0, z0), xDir=(1, 0, 0), normal=(0, 0, -1))
        rule = (cq.Workplane(face).center(scx, -scy)
                .rect(ww + 2 * p.bezel_rule_off + p.bezel_rule_w, wh + 2 * p.bezel_rule_off + p.bezel_rule_w)
                .rect(ww + 2 * p.bezel_rule_off - p.bezel_rule_w, wh + 2 * p.bezel_rule_off - p.bezel_rule_w)
                .extrude(-p.engrave))
        body = body.cut(rule)
        top_gap = (scy - wh / 2) - (by0 + c)
        bot_gap = (by1 - c) - (scy + wh / 2)
        # caption: too fine to print, so it goes on a printed paper label set into this recess
        lw_, lh_, ld_ = p.caption_label
        ly = caption_label_y(p)
        body = body.cut(box(scx - lw_ / 2, scx + lw_ / 2, ly - lh_ / 2, ly + lh_ / 2, z0 - 1, z0 + ld_))
    return body


def p7_inlay(p: Params) -> cq.Workplane:
    ix0, ix1, iy0, iy1 = p.inlay_rect
    c = 0.2
    z1 = p.seam + p.inlay_t
    body = box(ix0 + c, ix1 - c, iy0 + c, iy1 - c, z1 - p.inlay_t, z1)
    sx, sy = p.speaker_pos
    sw, sh, _ = p.speaker
    rows, cols = int((sh - 5) // 3.2) + 1, int((sw - 6) // 3.0) + 1
    for row in range(rows):
        yy = sy + 2.5 + row * (sh - 5) / (rows - 1)
        for k in range(cols):
            xx = sx + 3 + k * (sw - 6) / (cols - 1)
            body = body.cut(cyl_z(xx, yy, p.speaker_hole_d / 2, z1 - 2, z1 + 1))
    return body


def shapely_to_solid(geom, z0: float, h: float) -> cq.Workplane | None:
    """Extrude a shapely (Multi)Polygon between z0 and z0 + h."""
    polys = [geom] if geom.geom_type == "Polygon" else [g for g in getattr(geom, "geoms", []) if g.geom_type == "Polygon"]
    solids = []
    for pg in polys:
        if pg.is_empty or pg.area < 0.05:
            continue
        pg = pg.simplify(0.01)
        outer = cq.Wire.makePolygon([cq.Vector(x, y, z0) for x, y in list(pg.exterior.coords)[:-1]], close=True)
        inners = [cq.Wire.makePolygon([cq.Vector(x, y, z0) for x, y in list(r.coords)[:-1]], close=True)
                  for r in pg.interiors if Polygon(r).area > 0.05]
        face = cq.Face.makeFromWires(outer, inners)
        solids.append(cq.Solid.extrudeLinear(face, cq.Vector(0, 0, h)))
    if not solids:
        return None
    wp = cq.Workplane("XY").add(solids[0])
    for sld in solids[1:]:
        wp = wp.union(cq.Workplane("XY").add(sld))
    return wp


def p4_cover_layers(p: Params, art: bool = True) -> dict:
    """Front cover as ink layers: blue board, cream (+0.4), orange (+0.8), blue linework (+1.2).

    Every layer body starts on the board's top face, so a single-extruder printer
    can make it as one STL with colour changes at those heights. Reading "up" = +Y (the spine).
    """
    zc = p.top - p.cover_t
    zt = p.top
    r = p.relief
    W, H = p.width, p.cover_end_y
    board = box(0, W, 0, H, zc, zt)
    for (x, y) in _p4_pins(p):
        board = board.cut(cyl_z(x, y, (p.locate_pin_d + p.locate_pin_clear) / 2, zc - 0.1, zc + 1.5))
    layers = {"blue": board}
    if not art:
        return layers
    import cover_designs
    geo = cover_designs.layers(p.cover_design, W, H)
    tiers = {"cream": 1, "orange": 2, "lines": 3}
    for k, n in tiers.items():
        g = geo.get(k)
        if g is not None and not g.is_empty:
            layers[k] = shapely_to_solid(g, zt, n * r)
    return layers


def p4_front_cover(p: Params, art: bool = True) -> cq.Workplane:
    L = p4_cover_layers(p, art)
    body = L["blue"]
    for k in ("cream", "orange", "lines"):
        if k in L:
            body = body.union(L[k])
    return body


def print_fin(p: Params, part: str) -> cq.Workplane:
    """Breakaway stabiliser for the tall on-end prints: a 1 mm wall standing off the joint face,
    joined by 0.4 mm tabs every 15 mm. Snap it off after printing."""
    zlo, zhi = (p.desk + p.rear_pad_t, p.seam) if part == "P5" else (p.seam, p.top - p.cover_t)
    zm = (zlo + zhi) / 2
    y1 = p.joint_y - 0.3
    fin = box(0, p.width - 20, y1 - 25, y1, zm - 0.5, zm + 0.5)
    for x in range(5, int(p.width - 20), 15):
        fin = fin.union(box(x, x + 0.6, y1 - 0.01, p.joint_y + 0.05, zm - 0.2, zm + 0.2))
    return fin


def p9_pin_cap(p: Params) -> cq.Workplane:
    """Orange press-in cap, modelled in place at the -X end (mirror for the other end)."""
    ay, az = p.axis
    head = cyl_x(ay, az, p.cap_d / 2 - 0.05, 0.0, p.cap_t)
    peg = cyl_x(ay, az, p.cap_peg_d / 2, p.cap_t, p.cap_t + p.cap_peg_l)
    return head.union(peg)


# --------------------------------------------------------------------------- #
# Non-printed parts (for checks and renders)
# --------------------------------------------------------------------------- #
def board_dummy(p: Params) -> cq.Workplane:
    b = p.board_rect
    z = p.bezel_face + p.bezel_t
    return box(b[0], b[1], b[2], b[3], z, z + p.board_stack)


def ballast_dummy(p: Params) -> cq.Workplane:
    bx, by, bz = p.ballast
    x0 = (p.width - bx) / 2
    return box(x0, x0 + bx, p.ballast_y0, p.ballast_y0 + by, p.cover_t - p.ballast_recess, p.cover_t - p.ballast_recess + bz)


def under_plate_dummy(p: Params) -> cq.Workplane:
    ux, uy, uz = p.under_plate
    x0, y0 = p.battery_pos
    return box(x0, x0 + ux, y0, y0 + uy, p.cover_t, p.cover_t + uz)


def speaker_shim_dummy(p: Params) -> cq.Workplane:
    sx, sy = p.speaker_pos
    sw, sh, _ = p.speaker
    z0 = p.cover_t + p.under_plate[2]
    return box(sx, sx + sw, sy, sy + sh, z0, z0 + p.speaker_shim)


def battery_dummy(p: Params) -> cq.Workplane:
    bx, by, bz = p.battery
    x0, y0 = p.battery_pos
    z0 = p.cover_t + p.under_plate[2]
    return box(x0, x0 + bx, y0, y0 + by, z0, z0 + bz)


def speaker_dummy(p: Params) -> cq.Workplane:
    sx, sy = p.speaker_pos
    sw, sh, st = p.speaker
    z1 = p.seam - p.wall
    return box(sx, sx + sw, sy, sy + sh, z1 - st, z1)


def pins_dummy(p: Params) -> cq.Workplane:
    ay, az = p.axis
    a = cyl_x(ay, az, p.pin_d / 2, p.cap_t + p.cap_peg_l, p.cap_t + p.cap_peg_l + p.pin_len)
    b = cyl_x(ay, az, p.pin_d / 2, p.width - p.cap_t - p.cap_peg_l - p.pin_len, p.width - p.cap_t - p.cap_peg_l)
    return a.union(b)


# --------------------------------------------------------------------------- #
# Assembly
# --------------------------------------------------------------------------- #
PARTS = {
    "P1_base_shell": ("cream", p1_base),
    "P2_back_cover": ("blue", p2_back_cover),
    "P3_lid_frame": ("cream", p3_lid_frame),
    "P4_front_cover": ("blue", p4_front_cover),
    "P5_lower_spine": ("blue", p5_lower_spine),
    "P6_plate_bezel": ("cream", p6_bezel),
    "P7_contents_inlay": ("cream", p7_inlay),
    "P8_upper_spine": ("blue", p8_upper_spine),
    "P9_pin_cap": ("orange", p9_pin_cap),
}
LID_PARTS = ("P3_lid_frame", "P4_front_cover", "P6_plate_bezel", "P8_upper_spine")

COLOURS = {
    "cream": (0xF6 / 255, 0xF1 / 255, 0xE6 / 255),
    "blue": (0x2F / 255, 0x52 / 255, 0xA0 / 255),
    "orange": (0xFF / 255, 0x6A / 255, 0x2B / 255),
    "deep": (0x1E / 255, 0x2F / 255, 0x5C / 255),
}


def open_lid(shape: cq.Workplane, p: Params, angle: float) -> cq.Workplane:
    ay, az = p.axis
    return shape.rotate((0, ay, az), (1, ay, az), -angle)


def build_all(p: Params) -> dict:
    return {name: fn(p) for name, (_, fn) in PARTS.items()}

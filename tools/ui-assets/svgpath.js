// Flattens SVG path data (M L H V C Q A Z, absolute and relative) into polylines.
// Curves are split so that no segment is longer than `step` units, which keeps lv_line drawings smooth.
'use strict';

function tokenize(d) {
  const re = /([MmLlHhVvCcQqAaZz])|(-?(?:\d+\.?\d*|\.\d+)(?:e-?\d+)?)/g;
  const out = [];
  let m;
  while ((m = re.exec(d))) out.push(m[1] ? m[1] : parseFloat(m[2]));
  return out;
}

const dist = (a, b) => Math.hypot(b[0] - a[0], b[1] - a[1]);

function cubic(p0, p1, p2, p3, t) {
  const u = 1 - t;
  return [
    u * u * u * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t * t * t * p3[0],
    u * u * u * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t * t * t * p3[1],
  ];
}

function quad(p0, p1, p2, t) {
  const u = 1 - t;
  return [u * u * p0[0] + 2 * u * t * p1[0] + t * t * p2[0], u * u * p0[1] + 2 * u * t * p1[1] + t * t * p2[1]];
}

// Endpoint arc parameterisation -> sampled points (SVG spec, appendix B.2.4).
function arcPoints(p0, rx, ry, phiDeg, large, sweep, p1, step) {
  if (rx === 0 || ry === 0) return [p1];
  const phi = (phiDeg * Math.PI) / 180;
  const cos = Math.cos(phi), sin = Math.sin(phi);
  const dx = (p0[0] - p1[0]) / 2, dy = (p0[1] - p1[1]) / 2;
  const x1 = cos * dx + sin * dy, y1 = -sin * dx + cos * dy;
  rx = Math.abs(rx); ry = Math.abs(ry);
  const lam = (x1 * x1) / (rx * rx) + (y1 * y1) / (ry * ry);
  if (lam > 1) { rx *= Math.sqrt(lam); ry *= Math.sqrt(lam); }
  const num = rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1;
  const den = rx * rx * y1 * y1 + ry * ry * x1 * x1;
  let co = Math.sqrt(Math.max(0, num / den));
  if (large === sweep) co = -co;
  const cx1 = (co * rx * y1) / ry, cy1 = (-co * ry * x1) / rx;
  const cx = cos * cx1 - sin * cy1 + (p0[0] + p1[0]) / 2;
  const cy = sin * cx1 + cos * cy1 + (p0[1] + p1[1]) / 2;
  const ang = (ux, uy, vx, vy) => Math.atan2(ux * vy - uy * vx, ux * vx + uy * vy);
  const t1 = ang(1, 0, (x1 - cx1) / rx, (y1 - cy1) / ry);
  let dt = ang((x1 - cx1) / rx, (y1 - cy1) / ry, (-x1 - cx1) / rx, (-y1 - cy1) / ry);
  if (!sweep && dt > 0) dt -= 2 * Math.PI;
  if (sweep && dt < 0) dt += 2 * Math.PI;
  const n = Math.max(4, Math.ceil((Math.abs(dt) * Math.max(rx, ry)) / step));
  const pts = [];
  for (let i = 1; i <= n; i++) {
    const t = t1 + (dt * i) / n;
    const x = rx * Math.cos(t), y = ry * Math.sin(t);
    pts.push([cos * x - sin * y + cx, sin * x + cos * y + cy]);
  }
  pts[pts.length - 1] = p1.slice();
  return pts;
}

// Returns an array of sub-paths; each sub-path is an array of [x, y] points.
function flatten(d, step = 1.5) {
  const tk = tokenize(d);
  const subs = [];
  let cur = null, pos = [0, 0], start = [0, 0], cmd = null, i = 0;
  const num = () => tk[i++];
  const curveN = (len) => Math.max(2, Math.ceil(len / step));
  while (i < tk.length) {
    if (typeof tk[i] === 'string') cmd = tk[i++];
    const rel = cmd === cmd.toLowerCase();
    const C = cmd.toUpperCase();
    const ofs = (x, y) => (rel ? [pos[0] + x, pos[1] + y] : [x, y]);
    if (C === 'M') {
      pos = ofs(num(), num());
      start = pos.slice();
      cur = [pos.slice()];
      subs.push(cur);
      cmd = rel ? 'l' : 'L'; // implicit lineto after moveto
    } else if (C === 'L') {
      pos = ofs(num(), num()); cur.push(pos.slice());
    } else if (C === 'H') {
      const x = num(); pos = [rel ? pos[0] + x : x, pos[1]]; cur.push(pos.slice());
    } else if (C === 'V') {
      const y = num(); pos = [pos[0], rel ? pos[1] + y : y]; cur.push(pos.slice());
    } else if (C === 'C') {
      const p1 = ofs(num(), num()), p2 = ofs(num(), num()), p3 = ofs(num(), num());
      const n = curveN(dist(pos, p1) + dist(p1, p2) + dist(p2, p3));
      for (let k = 1; k <= n; k++) cur.push(cubic(pos, p1, p2, p3, k / n));
      pos = p3;
    } else if (C === 'Q') {
      const p1 = ofs(num(), num()), p2 = ofs(num(), num());
      const n = curveN(dist(pos, p1) + dist(p1, p2));
      for (let k = 1; k <= n; k++) cur.push(quad(pos, p1, p2, k / n));
      pos = p2;
    } else if (C === 'A') {
      const rx = num(), ry = num(), rot = num(), large = num(), sweep = num();
      const p1 = ofs(num(), num());
      cur.push(...arcPoints(pos, rx, ry, rot, large, sweep, p1, step));
      pos = p1;
    } else if (C === 'Z') {
      if (dist(pos, start) > 1e-6) cur.push(start.slice());
      pos = start.slice();
    } else {
      throw new Error('unsupported path command ' + cmd);
    }
  }
  // drop duplicate consecutive points
  return subs.map((s) => s.filter((p, k) => k === 0 || dist(p, s[k - 1]) > 0.05));
}

const polyLength = (pts) => pts.reduce((a, p, k) => (k ? a + dist(pts[k - 1], p) : 0), 0);

module.exports = { flatten, polyLength };

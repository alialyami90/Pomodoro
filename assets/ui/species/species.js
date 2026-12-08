// The 32 herbarium plants: the single source for every plate drawing.
// The first nine came from the design canvas; the other 23 were added for the 32-plant collection (2026-12-08).
// Copied from the design canvas (https://claude.ai/artifact/QB2bihsucabG18qLzq9wMH, boards HerbFlow/HerbSystem).
// If a drawing changes, change it here and run `node tools/ui-assets/build-plates.js`.
//
// Coordinates are SVG path data in a 100 x 130 "plate unit" box (origin top-left, y down).
// `lines` are the blue strokes, in drawing order: one stroke = one entry (an entry may hold several sub-paths).
// `fill` are the shapes that get orange ink when the plate is pressed; they are drawn shifted
// by FILL_OFFSET plate units (3 right, 2 down) to look off-register.
// `rule` is the unlock rule from docs/ui-spec.md, in a form core/ can use.

const C = (x, y, r) => 'M' + (x - r) + ' ' + y + ' a' + r + ' ' + r + ' 0 1 0 ' + (2 * r) + ' 0 a' + r + ' ' + r + ' 0 1 0 ' + (-2 * r) + ' 0';

const fern = [];
const fernFill = [];
for (let i = 0; i < 8; i++) {
  const t = i / 8, x = 50 + t * 9, y = 118 - i * 12, s = 1 - t * 0.6;
  const l = 'M' + x + ' ' + y + ' q' + (-14 * s) + ' ' + (-2 * s) + ' ' + (-22 * s) + ' ' + (-12 * s) + ' q' + (12 * s) + ' ' + (1 * s) + ' ' + (22 * s) + ' ' + (12 * s) + ' z';
  const r = 'M' + x + ' ' + y + ' q' + (14 * s) + ' ' + (-6 * s) + ' ' + (20 * s) + ' ' + (-16 * s) + ' q' + (-12 * s) + ' ' + (3 * s) + ' ' + (-20 * s) + ' ' + (16 * s) + ' z';
  fern.push(l, r);
  if (i >= 5) fernFill.push(l, r);
}

const daisyPetals = [];
for (let i = 0; i < 12; i++) {
  const a = i / 12 * Math.PI * 2, cx = 50 + Math.cos(a) * 13, cy = 34 + Math.sin(a) * 13;
  daisyPetals.push('M' + (50 + Math.cos(a) * 6).toFixed(1) + ' ' + (34 + Math.sin(a) * 6).toFixed(1) +
    ' Q' + (cx + Math.cos(a + 1.2) * 5).toFixed(1) + ' ' + (cy + Math.sin(a + 1.2) * 5).toFixed(1) + ' ' + (50 + Math.cos(a) * 21).toFixed(1) + ' ' + (34 + Math.sin(a) * 21).toFixed(1) +
    ' Q' + (cx + Math.cos(a - 1.2) * 5).toFixed(1) + ' ' + (cy + Math.sin(a - 1.2) * 5).toFixed(1) + ' ' + (50 + Math.cos(a) * 6).toFixed(1) + ' ' + (34 + Math.sin(a) * 6).toFixed(1));
}

const lav = [];
[[44, 30, -0.15], [60, 40, 0.12], [32, 56, -0.35]].forEach(([x, y, k]) => {
  for (let j = 0; j < 6; j++) lav.push(C(+(x + k * j * 4).toFixed(1), y + j * 5, 2.6));
});

// ---- helpers for the 23 plants added on 2026-12-08 (32-plant collection) ----
const f1 = (v) => +v.toFixed(1);
const rad = (d) => d * Math.PI / 180;
// A pointed leaf (vesica) from its base (x, y), pointing at angle a (degrees, 0 = right, -90 = up), length l, half-width w.
const leaf = (x, y, a, l, w) => {
  const c = Math.cos(rad(a)), s = Math.sin(rad(a)), tx = x + c * l, ty = y + s * l, mx = x + c * l * 0.5, my = y + s * l * 0.5;
  return 'M' + f1(x) + ' ' + f1(y) + ' Q' + f1(mx - s * w * 2) + ' ' + f1(my + c * w * 2) + ' ' + f1(tx) + ' ' + f1(ty) +
    ' Q' + f1(mx + s * w * 2) + ' ' + f1(my - c * w * 2) + ' ' + f1(x) + ' ' + f1(y) + ' Z';
};
// Midrib of the same leaf.
const rib = (x, y, a, l) => 'M' + f1(x) + ' ' + f1(y) + ' L' + f1(x + Math.cos(rad(a)) * l * 0.85) + ' ' + f1(y + Math.sin(rad(a)) * l * 0.85);
// A rounded petal: like leaf() but blunt at the tip.
const petal = (x, y, a, l, w) => {
  const c = Math.cos(rad(a)), s = Math.sin(rad(a)), tx = x + c * l, ty = y + s * l;
  const p1x = x + c * l * 0.9 - s * w, p1y = y + s * l * 0.9 + c * w, p2x = x + c * l * 0.9 + s * w, p2y = y + s * l * 0.9 - c * w;
  return 'M' + f1(x) + ' ' + f1(y) + ' C' + f1(x - s * w * 0.6) + ' ' + f1(y + c * w * 0.6) + ' ' + f1(p1x) + ' ' + f1(p1y) + ' ' + f1(tx) + ' ' + f1(ty) +
    ' C' + f1(p2x) + ' ' + f1(p2y) + ' ' + f1(x + s * w * 0.6) + ' ' + f1(y - c * w * 0.6) + ' ' + f1(x) + ' ' + f1(y) + ' Z';
};
// n petals around (x, y), starting at angle a0.
const ring = (x, y, n, r0, l, w, a0 = -90, fn = petal) => Array.from({ length: n }, (_, i) => {
  const a = a0 + i * 360 / n;
  return fn(x + Math.cos(rad(a)) * r0, y + Math.sin(rad(a)) * r0, a, l, w);
});
// A small five-petal blossom as one stroke (petals as circles), for tiny flowers.
const blossom = (x, y, r) => Array.from({ length: 5 }, (_, i) => C(f1(x + Math.cos(rad(-90 + i * 72)) * r * 1.1), f1(y + Math.sin(rad(-90 + i * 72)) * r * 1.1), r * 0.75)).join(' ');
// A hanging bell flower, hung from (x, y): rounded top, flared rim with three points.
const bell = (x, y) => 'M' + x + ' ' + y + ' C' + (x - 6) + ' ' + y + ' ' + (x - 6) + ' ' + (y + 6) + ' ' + (x - 6) + ' ' + (y + 9) +
  ' L' + (x - 8) + ' ' + (y + 13) + ' L' + (x - 3) + ' ' + (y + 11) + ' L' + x + ' ' + (y + 14) + ' L' + (x + 3) + ' ' + (y + 11) + ' L' + (x + 8) + ' ' + (y + 13) +
  ' L' + (x + 6) + ' ' + (y + 9) + ' C' + (x + 6) + ' ' + (y + 6) + ' ' + (x + 6) + ' ' + y + ' ' + x + ' ' + y + ' Z';
// An ivy leaf (five points), base at (x, y), opening toward dir (+1 right, -1 left), scale k.
const ivy = (x, y, dir, k) => {
  const P = [[0, 0], [5, -6], [9, -3], [13, -11], [14, -2], [20, 1], [12, 5], [10, 11], [4, 5]];
  return 'M' + P.map(([u, v]) => f1(x + dir * u * k) + ' ' + f1(y + v * k)).join(' L') + ' Z';
};

// tier: common | hours | seasons | milestones | feats (docs/ui-spec.md, "Plants and collecting").
// rule.kind: common | hour_window (value = from * 100 + to, local hours, may wrap past midnight) | weekend |
//   season (value = first month: 3 spring, 6 summer, 9 autumn, 12 winter) | total_plates (finished sessions) |
//   streak_days | no_skip_run | comeback_days | long_focus (minutes) | goal_day | days_total.
// ruleText is the hint word shown on a locked Plants cell. The order is the stored plant id: append only.
const SPECIES = [
  { id: 'focalis', latin: 'Pomodorus focalis', common: 'focus flower', tier: 'common', rule: { kind: 'common' }, ruleText: 'ANY SESSION',
    lines: ['M50 128 C48 100 54 80 50 52', 'M50 100 C36 96 28 86 30 76 C40 78 48 88 50 100', 'M51 84 C64 80 72 70 70 60 C60 62 52 72 51 84', C(50, 26, 9), C(63, 38, 9), C(58, 53, 9), C(42, 53, 9), C(37, 38, 9), C(50, 40, 5)],
    fill: [C(50, 26, 9), C(63, 38, 9), C(58, 53, 9), C(42, 53, 9), C(37, 38, 9)] },
  { id: 'fern', latin: 'Filix patientia', common: 'patience fern', tier: 'common', rule: { kind: 'common' }, ruleText: 'ANY SESSION',
    lines: ['M50 128 C50 96 52 50 60 14'].concat(fern), fill: fernFill },
  { id: 'monstera', latin: 'Monstera studiosa', common: 'study leaf', tier: 'common', rule: { kind: 'common' }, ruleText: 'ANY SESSION',
    lines: ['M50 128 C50 112 48 98 50 88', 'M50 88 C20 86 10 52 28 28 C40 12 62 12 74 28 C92 52 80 86 50 88 Z', 'M50 88 C50 62 52 40 52 18', 'M30 52 L45 56 M26 38 L44 44 M72 52 L56 56 M74 38 L57 44'],
    fill: ['M50 88 C20 86 10 52 28 28 C40 12 62 12 74 28 C92 52 80 86 50 88 Z'] },
  { id: 'daisy', latin: 'Bellis brevis', common: 'break daisy', tier: 'common', rule: { kind: 'common' }, ruleText: 'ANY SESSION',
    lines: ['M50 128 C52 100 48 80 50 56', 'M50 106 C40 102 34 96 34 88 C44 90 48 96 50 106'].concat(daisyPetals, [C(50, 34, 6)]),
    fill: [C(50, 34, 6)] },
  { id: 'tulip', latin: 'Tulipa matutina', common: 'morning tulip', tier: 'hours', rule: { kind: 'hour_window', value: 411 }, ruleText: 'MORNINGS',
    lines: ['M50 128 C50 100 52 80 50 58', 'M50 122 C30 104 28 82 34 62 C44 80 48 100 50 122', 'M36 34 C34 58 66 58 64 34 L57 44 L50 28 L43 44 Z'],
    fill: ['M36 34 C34 58 66 58 64 34 L57 44 L50 28 L43 44 Z'] },
  { id: 'lavender', latin: 'Lavandula quieta', common: 'quiet lavender', tier: 'hours', rule: { kind: 'hour_window', value: 1804 }, ruleText: 'EVENINGS',
    lines: ['M50 128 C50 90 46 60 44 30', 'M50 128 C52 92 56 70 60 40', 'M50 128 C48 100 38 80 32 56'].concat(lav), fill: lav },
  { id: 'ginkgo', latin: 'Ginkgo memoria', common: 'memory ginkgo', tier: 'milestones', rule: { kind: 'total_plates', value: 30 }, ruleText: '30 SESSIONS',
    lines: ['M50 128 C50 104 50 86 50 70', 'M50 70 L26 38 C34 24 66 24 74 38 Z', 'M50 70 L50 30', 'M50 100 L70 88', 'M70 88 L62 66 C70 58 88 62 88 72 Z'],
    fill: ['M50 70 L26 38 C34 24 66 24 74 38 Z', 'M70 88 L62 66 C70 58 88 62 88 72 Z'] },
  { id: 'typha', latin: 'Typha felina', common: 'cat-tail', tier: 'milestones', rule: { kind: 'total_plates', value: 100 }, ruleText: '100 SESSIONS',
    lines: ['M44 128 C44 96 42 66 42 22', 'M56 128 C56 100 58 76 60 40', 'M50 128 C36 100 28 80 22 48', 'M50 128 C64 104 72 82 80 56', 'M38 30 C38 22 46 22 46 30 L46 56 C46 64 38 64 38 56 Z', 'M56 46 C56 38 64 38 64 46 L64 70 C64 78 56 78 56 70 Z'],
    fill: ['M38 30 C38 22 46 22 46 30 L46 56 C46 64 38 64 38 56 Z', 'M56 46 C56 38 64 38 64 46 L64 70 C64 78 56 78 56 70 Z'] },
  { id: 'nepeta', latin: 'Nepeta cataria', common: 'catnip', tier: 'feats', rule: { kind: 'streak_days', value: 7 }, ruleText: '7-DAY STREAK',
    lines: ['M50 128 L50 24', 'M50 108 C36 110 26 102 24 92 C36 90 46 98 50 108', 'M50 108 C64 110 74 102 76 92 C64 90 54 98 50 108', 'M50 80 C38 82 30 76 28 66 C38 64 46 72 50 80', 'M50 80 C62 82 70 76 72 66 C62 64 54 72 50 80', 'M50 54 C42 56 36 50 35 44 C42 42 48 48 50 54', 'M50 54 C58 56 64 50 65 44 C58 42 52 48 50 54', C(50, 20, 5), C(44, 28, 4), C(56, 28, 4)],
    fill: [C(50, 20, 5), C(44, 28, 4), C(56, 28, 4)] },
  // ---- added 2026-12-08: the 32-plant collection (docs/ui-spec.md, "Plants and collecting"). Stem first, then leaves, then flower. ----
  { id: 'clover', latin: 'Trifolium constans', common: 'clover', tier: 'common', rule: { kind: 'common' }, ruleText: 'ANY SESSION',
    lines: ['M50 128 C50 112 47 88 50 62', 'M50 128 C56 114 64 104 72 96',
      petal(50, 62, -90, 22, 14), petal(50, 62, 150, 22, 14), petal(50, 62, 30, 22, 14),
      rib(50, 62, -90, 22) + ' ' + rib(50, 62, 150, 22) + ' ' + rib(50, 62, 30, 22),
      C(72, 92, 4.5), [C(67, 88, 3.2), C(77, 88, 3.2), C(72, 84, 3.2), C(68, 95, 2.6), C(76, 95, 2.6)].join(' ')],
    fill: [petal(50, 62, -90, 22, 14), petal(50, 62, 150, 22, 14), petal(50, 62, 30, 22, 14)] },
  { id: 'ivy', latin: 'Hedera lucerna', common: 'desk ivy', tier: 'common', rule: { kind: 'common' }, ruleText: 'ANY SESSION',
    lines: ['M50 128 C38 112 62 96 48 80 C36 66 58 50 52 36 C50 28 44 22 40 16',
      'M45 110 L38 108', 'M54 96 L62 94', 'M45 76 L37 74', 'M55 56 L63 54', 'M51 34 L44 30',
      ivy(38, 108, -1, 1.1), ivy(62, 94, 1, 1.15), ivy(37, 74, -1, 1.0), ivy(63, 54, 1, 0.95), ivy(44, 30, -1, 0.8)],
    fill: [ivy(38, 108, -1, 1.1), ivy(62, 94, 1, 1.15), ivy(37, 74, -1, 1.0), ivy(63, 54, 1, 0.95), ivy(44, 30, -1, 0.8)] },
  { id: 'morningglory', latin: 'Ipomoea aurora', common: 'morning glory', tier: 'hours', rule: { kind: 'hour_window', value: 408 }, ruleText: 'EARLY',
    lines: ['M50 128 C38 116 60 104 50 92 C40 82 58 72 50 60 C46 54 48 50 50 46',
      'M50 92 C58 90 64 86 66 80 M50 74 C42 72 36 68 34 62',
      'M66 80 C76 78 80 68 76 62 C72 58 68 62 68 66 C66 60 60 60 60 66 C60 72 64 76 66 80 Z',
      'M34 62 C24 62 20 52 24 46 C28 42 32 46 32 50 C34 44 40 44 40 50 C40 56 36 60 34 62 Z',
      'M50 46 L42 30 M50 46 L58 30',
      'M30 28 C30 22 70 22 70 28 C70 34 30 34 30 28 Z',
      'M50 28 L50 23 M50 28 L38 26 M50 28 L62 26 M50 28 L42 32 M50 28 L58 32',
      'M70 60 C76 56 80 50 78 44 C76 40 72 42 73 46'],
    fill: ['M30 28 C30 22 70 22 70 28 C70 34 30 34 30 28 Z'] },
  { id: 'sunflower', latin: 'Helianthus meridies', common: 'noon sunflower', tier: 'hours', rule: { kind: 'hour_window', value: 1114 }, ruleText: 'NOON',
    lines: ['M48 128 C48 100 52 72 50 46', 'M52 128 C52 100 54 72 52 46',
      leaf(49, 100, -155, 26, 7), rib(49, 100, -155, 26), leaf(52, 82, -25, 24, 6.5), rib(52, 82, -25, 24),
      ...ring(51, 32, 16, 10, 11, 3, -90),
      C(51, 32, 10), C(51, 32, 5)],
    fill: [C(51, 32, 20)] },
  { id: 'chamomile', latin: 'Matricaria hora', common: 'chamomile', tier: 'hours', rule: { kind: 'hour_window', value: 1517 }, ruleText: 'TEA TIME',
    lines: ['M50 128 C50 108 48 90 50 70 C51 60 50 52 50 46', 'M50 92 C40 84 34 74 30 64', 'M50 80 C60 72 66 64 70 56',
      'M48 112 L40 108 M42 109 L38 104 M42 109 L37 112 M52 104 L60 100 M58 101 L62 96 M58 101 L63 104',
      'M38 78 L32 78 M36 72 L30 70 M62 70 L68 70 M64 64 L70 62',
      'M42 41 C42 27 58 27 58 41 Z', 'M23 59 C23 48 37 48 37 59 Z', 'M63 51 C63 40 77 40 77 51 Z',
      ...ring(50, 40, 11, 6, 8, 2.2, 0), ...ring(30, 58, 9, 6, 6, 2, 0), ...ring(70, 50, 9, 6, 6, 2, 0)],
    fill: ['M42 41 C42 27 58 27 58 41 Z', 'M23 59 C23 48 37 48 37 59 Z', 'M63 51 C63 40 77 40 77 51 Z'] },
  { id: 'poppy', latin: 'Papaver otium', common: 'weekend poppy', tier: 'hours', rule: { kind: 'weekend' }, ruleText: 'WEEKENDS',
    lines: ['M50 128 C46 104 56 80 50 56', 'M50 128 C58 112 70 100 72 84 C73 78 70 74 66 76',
      'M48 118 L40 112 L42 106 L34 102 L38 96 L32 90 L42 94 L44 100 L50 104',
      'M62 78 C58 76 58 70 62 68 C68 68 70 74 66 78 Z',
      'M50 56 C36 58 26 46 30 34 C34 26 44 30 48 36',
      'M50 56 C64 58 74 46 70 34 C66 26 56 30 52 36',
      'M48 36 C46 26 54 26 52 36 C58 30 62 40 50 44 C38 40 42 30 48 36 Z',
      C(50, 40, 3.5), 'M50 40 L44 36 M50 40 L56 36 M50 40 L50 34'],
    fill: ['M50 56 C36 58 26 46 30 34 C34 26 44 30 48 36 L52 36 C56 30 66 26 70 34 C74 46 64 58 50 56 Z'] },
  { id: 'cherry', latin: 'Prunus vernalis', common: 'cherry blossom', tier: 'seasons', rule: { kind: 'season', value: 3 }, ruleText: 'SPRING',
    lines: ['M50 128 L48 104 L54 88 L50 74 L62 58 L66 42 L80 30', 'M53 128 L52 106 L57 90',
      'M54 88 L36 80 L26 66 L14 62', 'M62 58 L52 46 L54 32', 'M36 80 L30 92',
      leaf(66, 42, 160, 12, 3.5), leaf(36, 80, 70, 11, 3),
      ...ring(80, 26, 5, 1.5, 8, 4, -90), C(80, 26, 2),
      ...ring(14, 58, 5, 1.5, 7, 3.5, -60), C(14, 58, 1.8),
      ...ring(54, 28, 5, 1.5, 7, 3.5, -100), C(54, 28, 1.8),
      ...ring(30, 96, 5, 1.2, 6, 3, -80)],
    fill: [...ring(80, 26, 5, 1.5, 8, 4, -90), ...ring(54, 28, 5, 1.5, 7, 3.5, -100), ...ring(14, 58, 5, 1.5, 7, 3.5, -60)] },
  { id: 'crocus', latin: 'Crocus primus', common: 'crocus', tier: 'seasons', rule: { kind: 'season', value: 3 }, ruleText: 'SPRING',
    lines: ['M50 128 L50 86', 'M48 128 C40 108 34 90 32 70', 'M52 128 C60 108 66 92 70 74', 'M49 128 C46 110 42 96 40 84',
      'M50 86 C38 84 36 64 42 50 C46 58 48 72 50 86 Z', 'M50 86 C62 84 64 64 58 50 C54 58 52 72 50 86 Z',
      'M50 86 C44 76 44 58 50 44 C56 58 56 76 50 86 Z',
      'M50 70 L46 60 M50 70 L50 58 M50 70 L54 60'],
    fill: ['M50 86 C38 84 36 64 42 50 C46 58 48 72 50 86 Z', 'M50 86 C62 84 64 64 58 50 C54 58 52 72 50 86 Z', 'M50 86 C44 76 44 58 50 44 C56 58 56 76 50 86 Z'] },
  { id: 'strawberry', latin: 'Fragaria aestas', common: 'strawberry', tier: 'seasons', rule: { kind: 'season', value: 6 }, ruleText: 'SUMMER',
    lines: ['M50 128 C50 100 48 76 50 56', 'M50 104 C60 96 68 90 70 80',
      leaf(50, 56, -90, 22, 6), leaf(50, 56, -145, 20, 6), leaf(50, 56, -35, 20, 6),
      rib(50, 56, -90, 22) + ' ' + rib(50, 56, -145, 20) + ' ' + rib(50, 56, -35, 20),
      'M70 80 L64 82 M70 80 L76 82 M70 80 L66 76 M70 80 L74 76',
      'M70 82 C82 82 82 96 70 108 C58 96 58 82 70 82 Z',
      [C(66, 88, 0.9), C(74, 88, 0.9), C(70, 94, 0.9), C(65, 96, 0.9), C(75, 96, 0.9), C(70, 101, 0.9)].join(' '),
      'M50 90 C42 90 36 86 34 80', blossom(32, 76, 3.2), C(32, 76, 1.5)],
    fill: ['M70 82 C82 82 82 96 70 108 C58 96 58 82 70 82 Z'] },
  { id: 'waterlily', latin: 'Nymphaea lenta', common: 'water lily', tier: 'seasons', rule: { kind: 'season', value: 6 }, ruleText: 'SUMMER',
    lines: ['M50 128 C50 110 52 96 50 80', 'M14 112 L86 112',
      'M50 104 C26 104 18 96 30 92 C40 89 46 92 50 96 C54 92 60 89 70 92 C82 96 74 104 50 104 Z',
      leaf(50, 80, -90, 26, 5.5), leaf(50, 80, -60, 24, 5), leaf(50, 80, -120, 24, 5),
      leaf(50, 80, -25, 22, 4.5), leaf(50, 80, -155, 22, 4.5),
      'M50 80 L50 70 M50 80 L46 72 M50 80 L54 72', 'M22 118 L36 118 M62 120 L80 120'],
    fill: [leaf(50, 80, -90, 26, 5.5), leaf(50, 80, -60, 24, 5), leaf(50, 80, -120, 24, 5)] },
  { id: 'toadstool', latin: 'Amanita autumnalis', common: 'toadstool', tier: 'seasons', rule: { kind: 'season', value: 9 }, ruleText: 'AUTUMN',
    lines: ['M45 128 C47 112 46 98 45 84 M57 128 C55 112 56 98 57 84', 'M42 96 C46 100 56 100 60 96',
      'M22 86 C22 52 80 52 80 86 C64 90 38 90 22 86 Z',
      'M30 86 L34 80 M40 88 L42 81 M51 88 L51 81 M62 88 L60 81 M72 86 L68 80',
      [C(36, 70, 3), C(50, 62, 3.5), C(64, 70, 3), C(44, 76, 2), C(58, 76, 2)].join(' '),
      'M22 128 C22 120 22 114 23 110 M28 128 C28 122 29 118 29 114', 'M14 112 C14 98 34 98 34 112 C28 114 20 114 14 112 Z',
      'M10 128 L16 120 M84 128 L88 116 M88 128 L94 120'],
    fill: ['M22 86 C22 52 80 52 80 86 C64 90 38 90 22 86 Z', 'M14 112 C14 98 34 98 34 112 C28 114 20 114 14 112 Z'] },
  { id: 'maple', latin: 'Acer ambra', common: 'maple', tier: 'seasons', rule: { kind: 'season', value: 9 }, ruleText: 'AUTUMN',
    lines: ['M50 128 C50 112 49 100 50 84',
      'M50 84 L40 80 L22 84 L30 72 L16 62 L32 60 L30 46 L42 54 L44 36 L50 26 L56 36 L58 54 L70 46 L68 60 L84 62 L70 72 L78 84 L60 80 Z',
      'M50 84 L50 34 M50 84 L32 64 M50 84 L68 64 M50 84 L28 80 M50 84 L72 80',
      'M66 112 C72 110 76 104 82 96 C84 100 80 106 74 108 M66 112 C70 116 78 118 86 116 C84 112 78 110 74 111'],
    fill: ['M50 84 L40 80 L22 84 L30 72 L16 62 L32 60 L30 46 L42 54 L44 36 L50 26 L56 36 L58 54 L70 46 L68 60 L84 62 L70 72 L78 84 L60 80 Z'] },
  { id: 'snowdrop', latin: 'Galanthus hiemalis', common: 'snowdrop', tier: 'seasons', rule: { kind: 'season', value: 12 }, ruleText: 'WINTER',
    lines: ['M50 128 C50 94 52 66 60 50 C63 45 67 44 68 48', 'M48 128 C42 108 38 90 38 70 C38 64 40 60 42 58', 'M52 128 C58 110 60 96 60 84',
      C(68, 52, 2.5),
      'M68 54 C62 58 60 70 64 80 C68 74 70 62 68 54 Z', 'M68 54 C74 58 78 70 74 80 C70 74 68 62 68 54 Z',
      'M68 56 C66 62 66 70 68 76 C70 70 70 62 68 56 Z', 'M66 76 L70 76',
      'M14 124 L86 124'],
    fill: ['M68 54 C62 58 60 70 64 80 C68 74 70 62 68 54 Z', 'M68 54 C74 58 78 70 74 80 C70 74 68 62 68 54 Z'] },
  { id: 'holly', latin: 'Ilex brumalis', common: 'holly', tier: 'seasons', rule: { kind: 'season', value: 12 }, ruleText: 'WINTER',
    lines: ['M50 128 C50 106 48 86 50 62', 'M50 92 C42 86 36 80 32 72', 'M50 76 C58 70 64 64 68 56',
      'M32 72 L26 66 L22 70 L18 62 L14 64 L14 54 L20 54 L22 48 L28 54 L32 50 L32 60 L36 62 Z',
      'M68 56 L74 50 L72 46 L80 44 L80 38 L86 42 L86 50 L90 52 L84 56 L84 62 L76 60 L74 64 Z',
      'M50 62 L44 56 L46 50 L40 46 L44 40 L44 32 L50 36 L56 32 L56 40 L60 46 L54 50 L56 56 Z',
      'M32 72 L20 58 M68 56 L84 46 M50 62 L50 38',
      C(46, 70, 4.5), C(55, 72, 4.5), C(50, 79, 4.5)],
    fill: [C(46, 70, 4.5), C(55, 72, 4.5), C(50, 79, 4.5)] },
  { id: 'fiddle', latin: 'Osmunda prima', common: 'fiddlehead', tier: 'milestones', rule: { kind: 'total_plates', value: 10 }, ruleText: '10 SESSIONS',
    lines: ['M50 128 C50 104 46 82 48 62', 'M48 62 C46 40 66 30 74 42 C80 52 70 62 62 56 C56 51 62 44 67 48',
      'M49 104 C38 102 32 94 32 86 C34 82 38 82 38 86', 'M48 84 C58 82 64 74 64 66 C62 62 58 62 58 66',
      'M42 120 C34 112 30 100 30 92 C31 88 35 88 34 92', 'M56 118 C64 112 70 104 70 98 C69 94 65 94 66 98',
      'M47 76 L44 74 M48 70 L45 67 M50 96 L53 94 M49 110 L46 108'],
    fill: [C(64, 48, 9)] },
  { id: 'bamboo', latin: 'Bambusa constans', common: 'bamboo', tier: 'milestones', rule: { kind: 'total_plates', value: 250 }, ruleText: '250 SESSIONS',
    lines: ['M50 128 L50 98 M56 128 L56 98', 'M50 96 L50 64 M56 96 L56 64', 'M50 62 L50 30 M56 62 L56 30',
      'M48 97 L58 97 M48 63 L58 63 M48 29 L58 29',
      'M66 128 L66 106 M71 128 L71 106 M66 104 L66 80 M71 104 L71 80 M64 105 L73 105 M64 79 L73 79',
      leaf(56, 63, -30, 22, 3.2), leaf(56, 63, 5, 20, 3), leaf(50, 29, -150, 22, 3.2), leaf(56, 29, -40, 20, 3),
      leaf(71, 79, -20, 18, 2.8), leaf(50, 97, -170, 18, 2.8)],
    fill: [leaf(56, 63, -30, 22, 3.2), leaf(50, 29, -150, 22, 3.2), leaf(71, 79, -20, 18, 2.8)] },
  { id: 'bonsai', latin: 'Pinus parva', common: 'bonsai', tier: 'milestones', rule: { kind: 'total_plates', value: 500 }, ruleText: '500 SESSIONS',
    lines: ['M50 124 C48 116 50 112 50 110 C40 98 60 88 46 74 C38 66 50 56 52 46', 'M54 110 C46 98 64 88 50 74', 'M47 82 C38 80 30 76 24 70', 'M50 62 C58 60 66 56 72 50',
      'M14 70 C14 62 22 58 28 62 C32 56 42 58 40 66 C44 70 38 76 32 74 C26 78 16 76 14 70 Z',
      'M62 50 C62 42 70 38 76 42 C80 36 90 40 88 48 C92 52 86 58 80 56 C74 60 64 58 62 50 Z',
      'M38 44 C38 34 48 30 54 34 C58 28 68 32 66 40 C70 46 62 50 56 48 C50 52 38 52 38 44 Z',
      'M28 110 L74 110 L70 124 L32 124 Z', 'M26 110 L76 110'],
    fill: ['M14 70 C14 62 22 58 28 62 C32 56 42 58 40 66 C44 70 38 76 32 74 C26 78 16 76 14 70 Z', 'M62 50 C62 42 70 38 76 42 C80 36 90 40 88 48 C92 52 86 58 80 56 C74 60 64 58 62 50 Z', 'M38 44 C38 34 48 30 54 34 C58 28 68 32 66 40 C70 46 62 50 56 48 C50 52 38 52 38 44 Z'] },
  { id: 'yarrow', latin: 'Achillea mille', common: 'yarrow', tier: 'milestones', rule: { kind: 'total_plates', value: 1000 }, ruleText: '1000 SESSIONS',
    lines: ['M50 128 C50 100 52 72 50 52', 'M50 78 C60 70 68 60 72 50',
      'M50 52 L32 40 M50 52 L40 34 M50 52 L50 30 M50 52 L60 34 M50 52 L66 40', 'M72 50 L66 42 M72 50 L72 40 M72 50 L79 43',
      ...[0, 1, 2, 3, 4, 5].map((i) => leaf(50, 122 - i * 9, i % 2 ? -25 : -155, 20 - i * 2, 3.2)),
      'M28 37 C24 27 36 19 44 23 C48 15 60 17 60 25 C68 21 78 29 72 37 C64 43 36 43 28 37 Z',
      'M64 43 C60 37 68 31 72 35 C76 31 84 35 82 41 C78 45 68 47 64 43 Z',
      [C(34, 33, 2.2), C(41, 28, 2.2), C(49, 26, 2.2), C(57, 28, 2.2), C(64, 32, 2.2), C(40, 36, 2.2), C(49, 34, 2.2), C(58, 36, 2.2), C(70, 38, 2), C(77, 39, 2)].join(' ')],
    fill: ['M28 37 C24 27 36 19 44 23 C48 15 60 17 60 25 C68 21 78 29 72 37 C64 43 36 43 28 37 Z', 'M64 43 C60 37 68 31 72 35 C76 31 84 35 82 41 C78 45 68 47 64 43 Z'] },
  { id: 'sweetpea', latin: 'Lathyrus dulcis', common: 'sweet pea', tier: 'feats', rule: { kind: 'no_skip_run', value: 4 }, ruleText: 'NO SKIPS',
    lines: ['M50 128 C44 108 56 90 48 72 C42 58 54 46 52 34',
      leaf(47, 100, -160, 14, 4), leaf(53, 98, -20, 14, 4), leaf(46, 70, -165, 12, 3.5),
      'M52 96 C60 92 66 92 66 86 C66 82 62 82 62 86', 'M48 68 C40 62 36 56 38 50 C40 46 44 48 42 52',
      'M53 52 C60 50 64 46 66 40', 'M52 34 C46 30 42 26 40 20',
      'M66 40 C66 28 82 28 80 40 C80 46 70 48 66 40 Z', 'M66 40 C62 46 64 52 70 50',
      'M40 20 C34 10 22 14 26 24 C28 30 36 28 40 20 Z', 'M40 20 C44 26 42 32 36 30'],
    fill: ['M66 40 C66 28 82 28 80 40 C80 46 70 48 66 40 Z', 'M40 20 C34 10 22 14 26 24 C28 30 36 28 40 20 Z'] },
  { id: 'resfern', latin: 'Pleopeltis rediviva', common: 'revival fern', tier: 'feats', rule: { kind: 'comeback_days', value: 7 }, ruleText: 'COMEBACK',
    lines: ['M50 128 C50 108 46 86 40 66 C36 52 40 40 50 36 C58 34 60 42 54 44',
      'M50 128 C54 110 62 94 70 84 C76 76 80 70 78 64 C76 60 72 62 74 66',
      ...[0, 1, 2, 3, 4].map((i) => leaf(f1(48 - i * 1.6), 112 - i * 12, 200 - i * 6, 17 - i * 1.8, 4.2)),
      ...[0, 1, 2, 3].map((i) => leaf(f1(55 + i * 4), 110 - i * 9, -10 - i * 8, 15 - i * 2, 4)),
      'M16 126 C30 120 70 120 84 126'],
    fill: [leaf(48, 112, 200, 17, 4.2), leaf(46.4, 100, 194, 15.2, 4.2), leaf(55, 110, -10, 15, 4)] },
  { id: 'bluebell', latin: 'Hyacinthoides longa', common: 'bluebell', tier: 'feats', rule: { kind: 'long_focus', value: 45 }, ruleText: 'LONG FOCUS',
    lines: ['M50 128 C50 96 52 64 60 40 C64 30 70 24 76 22', 'M48 128 C38 104 32 84 30 60', 'M52 128 C58 110 62 96 64 84',
      'M56 54 L50 58 M60 42 L54 44 M66 32 L62 34 M58 48 L64 50 M70 26 L72 30',
      ...[[50, 58], [54, 44], [62, 34], [64, 50], [72, 30]].map(([x, y]) => bell(x, y))],
    fill: [[50, 58], [54, 44], [64, 50]].map(([x, y]) => bell(x, y)) },
  { id: 'edelweiss', latin: 'Leontopodium summa', common: 'edelweiss', tier: 'feats', rule: { kind: 'goal_day', value: 1 }, ruleText: 'GOAL DAY',
    lines: ['M50 128 C50 104 48 80 50 52', leaf(50, 108, -140, 16, 3), leaf(50, 96, -40, 16, 3), leaf(50, 82, -145, 13, 2.6), leaf(50, 70, -35, 13, 2.6),
      ...ring(50, 40, 7, 6, 18, 4.5, -90, leaf),
      [C(50, 40, 3.2), C(45, 37, 2.6), C(55, 37, 2.6), C(46, 44, 2.6), C(54, 44, 2.6)].join(' ')],
    fill: ring(50, 40, 7, 6, 18, 4.5, -90, leaf) },
  { id: 'forgetmenot', latin: 'Myosotis memor', common: 'forget-me-not', tier: 'feats', rule: { kind: 'days_total', value: 30 }, ruleText: '30 DAYS',
    lines: ['M50 128 C50 104 48 80 50 58 C51 50 56 46 60 46 C64 46 64 52 60 52',
      leaf(50, 116, -150, 18, 4), leaf(50, 104, -30, 18, 4), leaf(50, 90, -150, 15, 3.5), leaf(50, 78, -30, 14, 3.5),
      [blossom(44, 40, 4), blossom(55, 34, 4), blossom(42, 28, 3.6), blossom(53, 22, 3.4), blossom(63, 26, 3), blossom(34, 38, 3)].join(' '),
      [C(44, 40, 1.4), C(55, 34, 1.4), C(42, 28, 1.3), C(53, 22, 1.2), C(63, 26, 1.1), C(34, 38, 1.1)].join(' ')],
    fill: [blossom(44, 40, 4), blossom(55, 34, 4), blossom(42, 28, 3.6), blossom(53, 22, 3.4), blossom(63, 26, 3), blossom(34, 38, 3)] },
];

module.exports = { SPECIES, PLATE_W: 100, PLATE_H: 130, FILL_OFFSET: [3, 2] };

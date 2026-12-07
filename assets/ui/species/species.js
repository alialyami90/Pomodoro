// The nine herbarium species: the single source for every plate drawing.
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

// rule.kind: common | before_hour | after_hour | total_plates | streak_days
const SPECIES = [
  { id: 'focalis', latin: 'Pomodorus focalis', common: 'focus flower', rule: { kind: 'common' }, ruleText: 'COMMON',
    lines: ['M50 128 C48 100 54 80 50 52', 'M50 100 C36 96 28 86 30 76 C40 78 48 88 50 100', 'M51 84 C64 80 72 70 70 60 C60 62 52 72 51 84', C(50, 26, 9), C(63, 38, 9), C(58, 53, 9), C(42, 53, 9), C(37, 38, 9), C(50, 40, 5)],
    fill: [C(50, 26, 9), C(63, 38, 9), C(58, 53, 9), C(42, 53, 9), C(37, 38, 9)] },
  { id: 'fern', latin: 'Filix patientia', common: 'patience fern', rule: { kind: 'common' }, ruleText: 'COMMON',
    lines: ['M50 128 C50 96 52 50 60 14'].concat(fern), fill: fernFill },
  { id: 'monstera', latin: 'Monstera studiosa', common: 'study leaf', rule: { kind: 'common' }, ruleText: 'COMMON',
    lines: ['M50 128 C50 112 48 98 50 88', 'M50 88 C20 86 10 52 28 28 C40 12 62 12 74 28 C92 52 80 86 50 88 Z', 'M50 88 C50 62 52 40 52 18', 'M30 52 L45 56 M26 38 L44 44 M72 52 L56 56 M74 38 L57 44'],
    fill: ['M50 88 C20 86 10 52 28 28 C40 12 62 12 74 28 C92 52 80 86 50 88 Z'] },
  { id: 'daisy', latin: 'Bellis brevis', common: 'short-break daisy', rule: { kind: 'common' }, ruleText: 'COMMON',
    lines: ['M50 128 C52 100 48 80 50 56', 'M50 106 C40 102 34 96 34 88 C44 90 48 96 50 106'].concat(daisyPetals, [C(50, 34, 6)]),
    fill: [C(50, 34, 6)] },
  { id: 'tulip', latin: 'Tulipa matutina', common: 'morning tulip', rule: { kind: 'before_hour', value: 11 }, ruleText: 'MORNINGS',
    lines: ['M50 128 C50 100 52 80 50 58', 'M50 122 C30 104 28 82 34 62 C44 80 48 100 50 122', 'M36 34 C34 58 66 58 64 34 L57 44 L50 28 L43 44 Z'],
    fill: ['M36 34 C34 58 66 58 64 34 L57 44 L50 28 L43 44 Z'] },
  { id: 'lavender', latin: 'Lavandula quieta', common: 'quiet lavender', rule: { kind: 'after_hour', value: 18 }, ruleText: 'EVENINGS',
    lines: ['M50 128 C50 90 46 60 44 30', 'M50 128 C52 92 56 70 60 40', 'M50 128 C48 100 38 80 32 56'].concat(lav), fill: lav },
  { id: 'ginkgo', latin: 'Ginkgo memoria', common: 'memory ginkgo', rule: { kind: 'total_plates', value: 30 }, ruleText: '30 PLATES',
    lines: ['M50 128 C50 104 50 86 50 70', 'M50 70 L26 38 C34 24 66 24 74 38 Z', 'M50 70 L50 30', 'M50 100 L70 88', 'M70 88 L62 66 C70 58 88 62 88 72 Z'],
    fill: ['M50 70 L26 38 C34 24 66 24 74 38 Z', 'M70 88 L62 66 C70 58 88 62 88 72 Z'] },
  { id: 'typha', latin: 'Typha felina', common: 'cat-tail', rule: { kind: 'total_plates', value: 100 }, ruleText: '100 PLATES',
    lines: ['M44 128 C44 96 42 66 42 22', 'M56 128 C56 100 58 76 60 40', 'M50 128 C36 100 28 80 22 48', 'M50 128 C64 104 72 82 80 56', 'M38 30 C38 22 46 22 46 30 L46 56 C46 64 38 64 38 56 Z', 'M56 46 C56 38 64 38 64 46 L64 70 C64 78 56 78 56 70 Z'],
    fill: ['M38 30 C38 22 46 22 46 30 L46 56 C46 64 38 64 38 56 Z', 'M56 46 C56 38 64 38 64 46 L64 70 C64 78 56 78 56 70 Z'] },
  { id: 'nepeta', latin: 'Nepeta cataria', common: 'catnip, the rare one', rule: { kind: 'streak_days', value: 7 }, ruleText: '7-DAY STREAK',
    lines: ['M50 128 L50 24', 'M50 108 C36 110 26 102 24 92 C36 90 46 98 50 108', 'M50 108 C64 110 74 102 76 92 C64 90 54 98 50 108', 'M50 80 C38 82 30 76 28 66 C38 64 46 72 50 80', 'M50 80 C62 82 70 76 72 66 C62 64 54 72 50 80', 'M50 54 C42 56 36 50 35 44 C42 42 48 48 50 54', 'M50 54 C58 56 64 50 65 44 C58 42 52 48 50 54', C(50, 20, 5), C(44, 28, 4), C(56, 28, 4)],
    fill: [C(50, 20, 5), C(44, 28, 4), C(56, 28, 4)] },
];

module.exports = { SPECIES, PLATE_W: 100, PLATE_H: 130, FILL_OFFSET: [3, 2] };

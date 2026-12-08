// Renders every 320x240 screen in docs/ui/mockups/*.dc.html to docs/ui/reference/<screen>.png (1x and @2x)
// and writes docs/ui/reference/layout.json: the box, font and colour of every visible element, in screen pixels.
// Usage: node tools/ui-assets/render-mockups.js        (needs Playwright with Chromium)
const { chromium } = require('playwright');
const fs = require('fs');
const os = require('os');
const path = require('path');

const ROOT = path.resolve(__dirname, '../..');
const MOCKS = path.join(ROOT, 'docs/ui/mockups');
const OUT = path.join(ROOT, 'docs/ui/reference');
const FONTS = path.join(ROOT, 'assets/ui/fonts');
const FILES = ['HerbFlow', 'HerbWraps', 'HerbExtras', 'HerbSystem'];

const pageHtml = `<!doctype html><html><head><meta charset="utf-8"><style>
@font-face{font-family:Fraunces;font-style:normal;font-weight:100 900;src:url(file://${FONTS}/Fraunces-Roman-VF.woff2) format('woff2')}
@font-face{font-family:Fraunces;font-style:italic;font-weight:100 900;src:url(file://${FONTS}/Fraunces-Italic-VF.woff2) format('woff2')}
@font-face{font-family:'IBM Plex Mono';font-weight:400;src:url(file://${FONTS}/IBMPlexMono-Regular.ttf)}
@font-face{font-family:'IBM Plex Mono';font-weight:600;src:url(file://${FONTS}/IBMPlexMono-SemiBold.ttf)}
body{margin:0} a{color:#2F52A0}
</style><script src="file://${__dirname}/dc-expand.js"></script></head><body><div id="root"></div></body></html>`;

// Runs in the page: list every element that draws something, relative to the screen's top-left corner.
function dump(root) {
  const R = root.getBoundingClientRect();
  const items = [];
  const hex = (c) => {
    const m = c.match(/\d+(\.\d+)?/g);
    if (!m) return c;
    const h = '#' + m.slice(0, 3).map((v) => (+v).toString(16).padStart(2, '0')).join('').toUpperCase();
    return m[3] !== undefined && +m[3] < 1 ? h + '@' + m[3] : h;
  };
  const r1 = (v) => Math.round(v * 10) / 10;
  const walk = (el) => {
    const cs = getComputedStyle(el);
    const r = el.getBoundingClientRect();
    // text directly in this element; <br> breaks are kept as ' / '
    const direct = Array.from(el.childNodes).map((n) => (n.nodeType === 3 ? n.nodeValue : n.nodeName === 'BR' ? ' / ' : ''))
      .join('').replace(/\s+/g, ' ').replace(/^( \/ )+|( \/ )+$/g, '').trim();
    const tag = el.tagName.toLowerCase();
    const hasBg = cs.backgroundColor !== 'rgba(0, 0, 0, 0)';
    const bw = parseFloat(cs.borderTopWidth);
    const bbw = parseFloat(cs.borderBottomWidth);
    if (el !== root && (direct || tag === 'svg' || tag === 'button' || hasBg || bw > 0 || bbw > 0 || el.dataset.hit || el.dataset.name)) {
      const it = { tag, x: r1(r.left - R.left), y: r1(r.top - R.top), w: r1(r.width), h: r1(r.height) };
      if (cs.transform !== 'none') {
        // rotated: report the unrotated box around the same centre (the rotation is in `transform`)
        const cx = r.left - R.left + r.width / 2, cy = r.top - R.top + r.height / 2;
        Object.assign(it, { x: r1(cx - el.offsetWidth / 2), y: r1(cy - el.offsetHeight / 2), w: el.offsetWidth, h: el.offsetHeight });
      }
      const text = tag === 'button' ? el.textContent.trim() : direct;
      if (text) {
        it.text = text;
        it.font = `${cs.fontFamily.split(',')[0].replace(/"/g, '')} ${cs.fontWeight}${cs.fontStyle === 'italic' ? ' italic' : ''} ${cs.fontSize}`;
        it.color = hex(cs.color);
        if (cs.letterSpacing !== 'normal') it.letter = cs.letterSpacing;
      }
      if (hasBg) it.bg = hex(cs.backgroundColor);
      if (bw > 0) it.border = `${cs.borderTopWidth} ${cs.borderTopStyle} ${hex(cs.borderTopColor)}`;
      else if (bbw > 0) it.border = `bottom ${cs.borderBottomWidth} ${cs.borderBottomStyle} ${hex(cs.borderBottomColor)}`;
      if (cs.borderTopLeftRadius !== '0px') it.radius = cs.borderTopLeftRadius;
      let o = 1;
      for (let e = el; e && e !== root; e = e.parentElement) o *= +getComputedStyle(e).opacity;
      if (o < 1) it.opacity = Math.round(o * 100) / 100;
      if (cs.transform !== 'none') it.transform = cs.transform;
      if (el.dataset.hit) it.hit = el.dataset.hit;
      if (el.dataset.name) it.name = el.dataset.name;
      items.push(it);
    }
    if (tag !== 'svg' && tag !== 'button' && !el.dataset.name) for (const c of el.children) walk(c);
  };
  walk(root);
  return { bg: hex(getComputedStyle(root).backgroundColor), items };
}

(async () => {
  fs.mkdirSync(OUT, { recursive: true });
  const tmp = path.join(os.tmpdir(), 'herb-mockups.html');
  fs.writeFileSync(tmp, pageHtml);
  const browser = await chromium.launch();
  const layout = {};
  for (const scale of [1, 2]) {
    const page = await browser.newPage({ viewport: { width: 4400, height: 700 }, deviceScaleFactor: scale });
    await page.goto('file://' + tmp);
    for (const f of FILES) {
      const src = fs.readFileSync(path.join(MOCKS, f + '.dc.html'), 'utf8');
      await page.evaluate((s) => window.renderDC(s), src);
      await page.evaluate(() => document.fonts.ready);
      await page.waitForTimeout(200);
      const screens = await page.$$('div[style*="width: 320px; height: 240px"]');
      for (const el of screens) {
        const name = await el.evaluate((n) => (n.nextElementSibling ? n.nextElementSibling.textContent.trim() : 'screen'));
        const slug = name.toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '');
        await el.evaluate((n) => { n.style.borderRadius = '0'; n.style.boxShadow = 'none'; });
        await el.screenshot({ path: path.join(OUT, `${slug}${scale === 2 ? '@2x' : ''}.png`) });
        if (scale === 1) layout[slug] = { name, source: f + '.dc.html', ...(await el.evaluate(dump)) };
      }
    }
    await page.close();
  }
  await browser.close();
  fs.writeFileSync(path.join(OUT, 'layout.json'), JSON.stringify(layout, null, 1) + '\n');
  console.log('rendered', Object.keys(layout).length, 'screens to', path.relative(ROOT, OUT));
})();

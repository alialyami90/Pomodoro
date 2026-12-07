// Minimal expander for the design canvas ".dc.html" templates (sc-for, sc-if, {{expr}}).
window.DCLogic = class {};
function evalIn(expr, scope) {
  const keys = Object.keys(scope);
  return new Function(...keys, 'return (' + expr + ');')(...keys.map(k => scope[k]));
}
function subst(str, scope) {
  return str.replace(/\{\{([^}]+)\}\}/g, (_, e) => { const v = evalIn(e.trim(), scope); return v == null ? '' : String(v); });
}
function esc(s) { return s.replace(/&/g, '&amp;').replace(/</g, '&lt;'); }
function attrEsc(s) { return s.replace(/&/g, '&amp;').replace(/"/g, '&quot;'); }
function expandNode(node, scope) {
  if (node.nodeType === 3) return esc(subst(node.nodeValue, scope));
  if (node.nodeType !== 1) return '';
  const tag = node.tagName.toLowerCase();
  const kids = (sc) => Array.from(node.childNodes).map(c => expandNode(c, sc)).join('');
  if (tag === 'sc-for') {
    const m = node.getAttribute('list').match(/\{\{(.+)\}\}/);
    const list = evalIn(m[1].trim(), scope) || [];
    const as = node.getAttribute('as');
    return list.map((item, i) => kids({ ...scope, [as]: item, index: i })).join('');
  }
  if (tag === 'sc-if') {
    const m = node.getAttribute('value').match(/\{\{(.+)\}\}/);
    return evalIn(m[1].trim(), scope) ? kids(scope) : '';
  }
  if (tag === 'helmet') return '';
  const attrs = Array.from(node.attributes).filter(a => !a.name.startsWith('hint-')).map(a => ' ' + a.name + '="' + attrEsc(subst(a.value, scope)) + '"').join('');
  const voids = ['br', 'img', 'input', 'meta', 'link', 'hr'];
  if (voids.includes(tag)) return '<' + tag + attrs + '>';
  return '<' + tag + attrs + '>' + kids(scope) + '</' + tag + '>';
}
window.renderDC = function (src) {
  const doc = new DOMParser().parseFromString(src, 'text/html');
  const xdc = doc.querySelector('x-dc');
  const scriptEl = doc.querySelector('script[data-dc-script]');
  const Cls = new Function('DCLogic', scriptEl.textContent + '\nreturn Component;')(window.DCLogic);
  const vals = new Cls().renderVals();
  // the dc body is parsed by HTML parser; svg path/sc-for inside svg are fine as foreign elements
  const out = Array.from(xdc.childNodes).map(c => expandNode(c, vals)).join('');
  document.getElementById('root').innerHTML = out;
  window.__vals = vals;
};

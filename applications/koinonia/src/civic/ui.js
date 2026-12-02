// Small helpers of the civic page: elements made from data, never from markup in strings; dialogs and toasts; words for marks.

export function h(tag, attrs, ...children) {
  const el = tag === 'svg' || SVG.has(tag) ? document.createElementNS('http://www.w3.org/2000/svg', tag) : document.createElement(tag);
  for (const [k, v] of Object.entries(attrs || {})) {
    if (v === null || v === undefined || v === false) continue;
    if (k === 'class') el.setAttribute('class', v);
    else if (k === 'text') el.textContent = v;
    else if (k === 'dataset') Object.assign(el.dataset, v);
    else if (k.startsWith('on') && typeof v === 'function') el.addEventListener(k.slice(2), v);
    else if (k === 'value' && 'value' in el) el.value = v;
    else if (v === true) el.setAttribute(k, '');
    else el.setAttribute(k, v);
  }
  add(el, children);
  return el;
}
const SVG = new Set(['g', 'circle', 'path', 'text', 'textPath', 'defs', 'rect', 'line', 'title', 'tspan', 'polygon']);

function add(el, children) {
  for (const c of children) {
    if (c === null || c === undefined || c === false) continue;
    if (Array.isArray(c)) add(el, c);
    else el.append(c instanceof Node ? c : document.createTextNode(String(c)));
  }
}

export const clear = (el) => { while (el.firstChild) el.removeChild(el.firstChild); return el; };
// Children added, or put in place of what was there; what is absent (null, undefined, false) is skipped, where the DOM's own append
// would write the word.
export const put = (el, ...children) => { add(el, children); return el; };
export const fill = (el, ...children) => put(clear(el), ...children);

// ---- words -------------------------------------------------------------------------------------------------------------------------
export const plural = (n, one, many) => `${n} ${n === 1 ? one : (many || one + 's')}`;
export const cap = (s) => (s ? s.charAt(0).toUpperCase() + s.slice(1) : '');
export const list = (xs, and = 'and') => xs.length <= 1 ? xs.join('') : xs.slice(0, -1).join(', ') + ` ${and} ` + xs[xs.length - 1];
export const short = (digest, n = 10) => (digest ? String(digest).slice(0, n) : '');
export function when(iso) {
  if (!iso) return '';
  const d = new Date(iso);
  if (Number.isNaN(d.getTime())) return iso;
  return d.toLocaleString(undefined, { year: 'numeric', month: 'short', day: 'numeric', hour: '2-digit', minute: '2-digit' });
}
const A = { person: 'a person', operative: 'an agent', organisation: 'an organisation', group: 'a group', community: 'a group' };
export const kindWord = (k) => A[k] || k;
export const partyKind = (k) => (k === 'community' ? 'group' : k || 'person');

// A party as it is written everywhere: its label, marked when it is an agent or a group.
export function who(id, parties, me) {
  const p = (parties || {})[id] || {};
  const kind = partyKind(p.kind);
  return h('span', { class: `who ${kind}${id === me ? ' me' : ''}`, title: `${id}: ${kindWord(kind)}${p.controller ? `, answered for by ${p.controller}` : ''}` }, p.label || id);
}
export const mark = (tone, text) => h('span', { class: `mark ${tone}` }, text);
export function levelTag(level) {
  const cls = level === 'collective choice' ? 'collective' : level;
  return h('span', { class: `level ${cls}`, title: LEVEL[level] || '' }, level);
}
const LEVEL = {
  operational: 'Day-to-day rules: changed by the lightest decision.',
  'collective choice': 'Rules about who decides and how: changed by a weightier decision.',
  constitutional: 'The foundations: changed only by the heaviest decision.',
};

// ---- dialogs and toasts -----------------------------------------------------------------------------------------------------------
const layer = () => document.getElementById('layer');
function toasts() {
  let t = layer().querySelector('.toasts');
  if (!t) { t = h('div', { class: 'toasts', role: 'status', 'aria-live': 'polite' }); layer().append(t); }
  return t;
}
export function toast(text, tone = '') {
  const t = h('div', { class: `toast ${tone}` }, text);
  toasts().append(t);
  setTimeout(() => t.remove(), tone === 'refused' ? 9000 : 4200);
}

// A dialog: {title, body (a node or nodes), actions: [{label, tone, run}], wide}. An action's run may return false to keep it open.
export function dialog({ title, body, actions = [], wide = false, onclose }) {
  const close = () => { scrim.remove(); document.removeEventListener('keydown', key); if (onclose) onclose(); };
  const key = (e) => { if (e.key === 'Escape') close(); };
  const buttons = actions.map((a) => h('button', {
    class: `button ${a.tone || ''}`, type: 'button', onclick: async (e) => {
      e.currentTarget.disabled = true;
      try { if ((await a.run?.()) !== false) close(); } finally { if (e.currentTarget) e.currentTarget.disabled = false; }
    },
  }, a.label));
  const box = h('div', { class: `dialog${wide ? ' wide' : ''}`, role: 'dialog', 'aria-modal': 'true', 'aria-label': title },
    h('h2', {}, title), body, h('div', { class: 'actions' }, h('button', { class: 'button plain', type: 'button', onclick: close }, actions.length ? 'Cancel' : 'Close'), buttons));
  const scrim = h('div', { class: 'scrim', onmousedown: (e) => { if (e.target === scrim) close(); } }, box);
  layer().append(scrim);
  document.addEventListener('keydown', key);
  const first = box.querySelector('input, textarea, select, button.button:not(.plain)');
  if (first) first.focus();
  return { close, box };
}

export function field(label, control, hint) {
  return h('label', { class: 'field' }, h('span', {}, label), control, hint ? h('span', { class: 'hint' }, hint) : null);
}

// A JSON value written for reading: two spaces, short lists on a line.
export function pretty(value) {
  return JSON.stringify(value, (k, v) => v, 2).replace(/\[\n\s+([^\[\]{}]*?)\n\s+\]/g, (m, inner) => {
    const flat = '[' + inner.split(/,\n\s+/).join(', ') + ']';
    return flat.length <= 110 ? flat : m;
  });
}

// The three interlocking rounds, in the page's own tone.
export function emblem() {
  return h('svg', { viewBox: '0 0 40 40', fill: 'none', 'aria-hidden': 'true' },
    h('circle', { cx: 14, cy: 16, r: 10.5, stroke: 'var(--pink)', 'stroke-width': 1.7 }),
    h('circle', { cx: 26, cy: 16, r: 10.5, stroke: 'var(--pink)', 'stroke-width': 1.7 }),
    h('circle', { cx: 20, cy: 26.4, r: 10.5, stroke: 'var(--pink-deep)', 'stroke-width': 1.7 }),
    h('circle', { cx: 20, cy: 19.6, r: 2.1, fill: 'var(--pink)' }));
}

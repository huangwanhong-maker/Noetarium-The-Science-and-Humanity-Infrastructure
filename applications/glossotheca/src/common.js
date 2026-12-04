// What Glossotheca's views share (ADR 0215): the open project's corpus, the reading every view makes of it (a layer of evidence and
// an instant), the place's census when the corpus stands in Melbourne, and the small things every view needs to say who and what an
// id is. The corpus is kept once for every view, written back by the engine whenever it changes, and asked about through the
// project's route, which puts the corpus in the request: no view sends the corpus itself.

import { put } from '/visualization/js/toolbox/dom.js';

export const enc = encodeURIComponent;
export const DAY = 86400, YEAR = 365.2425 * DAY;

export const S = {
  project: null,
  corpus: null, sha: null, faults: [], counts: null,
  holdings: {},
  layer: { lowest: 'C', generated: true, invented: true, horizon_days: null, holders: [] },
  at: null,                 // the instant every view reads at, in seconds since 1970 (UTC)
  range: null,              // the clock's span: {from, to}
  span: 'recent',           // 'recent' (the last two years of items) or 'whole' (from the first date the corpus holds)
  item: null, entity: null, relation: null, language: null,
  census: null,             // the languages of the place (data/products/languages_of_place.py), when the corpus stands where it was made
  reader: 'archive',        // how the corpus is read in the Corpus view: the archive's people, the public, or a member of a family
};

export const base = (ctx) => `/api/projects/${enc(ctx.name)}`;
export const iso = (t) => (Number.isFinite(t) ? new Date(t * 1000).toISOString().replace(/\.000Z$/, 'Z') : '');
export const day = (t) => (Number.isFinite(t) ? new Date(t * 1000).toISOString().slice(0, 10) : '');
export const holdingUrl = (ctx, sha) => ctx.keyed(`${base(ctx)}/holdings/${sha}`);

export async function ensure(ctx) {
  if (S.project === ctx.name && S.corpus) return;
  Object.assign(S, { project: ctx.name, corpus: null, sha: null, faults: [], counts: null, item: null, entity: null, relation: null, language: null, at: null, range: null });
  await load(ctx);
}

export async function load(ctx) {
  const [c, h] = await Promise.all([ctx.api(`${base(ctx)}/corpus`), ctx.api(`${base(ctx)}/holdings`)]);
  S.corpus = c.corpus, S.sha = c.sha256, S.holdings = h.holdings || {};
  index();
  if (!S.census && S.corpus.entities.some((e) => (e.identifiers || []).some((i) => i.startsWith('asgs2021:') || i.startsWith('melbourne-public-art:')))) {
    try { S.census = await (await ctx.fetch('/data/products/languages-of-place/melbourne.json')).json(); } catch { S.census = null; }
  }
  if (S.sha) {
    try {
      const r = await ctx.api(`${base(ctx)}/ask`, { method: 'POST', body: { op: 'linguistics.corpus.check' } });
      S.faults = r.faults, S.counts = r.counts;
    } catch (error) { S.faults = [{ where: 'the engine', what: error.message }]; }
  }
  clock();
}

// Lookups, made again whenever the corpus changes.
const IX = { entities: new Map(), items: new Map(), materials: new Map(), languages: new Map(), byItem: new Map() };
function index() {
  const c = S.corpus;
  IX.entities = new Map(c.entities.map((e) => [e.id, e]));
  IX.items = new Map(c.items.map((i) => [i.id, i]));
  IX.materials = new Map(c.materials.map((m) => [m.id, m]));
  IX.languages = new Map(c.languages.map((l) => [l.id, l]));
  IX.byItem = new Map();
  for (const a of c.attestations) { if (!IX.byItem.has(a.item)) IX.byItem.set(a.item, []); IX.byItem.get(a.item).push(a); }
}
export const entity = (id) => IX.entities.get(id) || null;
export const item = (id) => IX.items.get(id) || null;
export const material = (id) => IX.materials.get(id) || null;
export const language = (id) => IX.languages.get(id) || null;
export const attestationsOf = (itemId) => IX.byItem.get(itemId) || [];
export const nameOf = (id) => entity(id)?.name || id;
export const placeOf = (id) => { const e = entity(id); return e?.place && Number.isFinite(e.place.lat) ? e.place : null; };

// The clock's span: the last two years of the corpus's items, or the whole from its first date (an artwork of 1850).
function clock() {
  const c = S.corpus, times = [];
  for (const i of c.items) if (i.when && Number.isFinite(i.when.start)) times.push(i.when.start);
  const all = [...times];
  for (const a of c.attestations) if (a.valid && Number.isFinite(a.valid.start)) all.push(a.valid.start);
  for (const e of c.entities) if (e.when && Number.isFinite(e.when.start)) all.push(e.when.start);
  if (!all.length) { const now = Date.now() / 1000; S.range = { from: now - YEAR, to: now }; S.at = now; return; }
  const last = Math.max(...(times.length ? times : all));
  const whole = { from: Math.min(...all), to: last + 30 * DAY };
  const recent = { from: Math.max(whole.from, last - 2 * YEAR), to: last + 30 * DAY };
  S.range = S.span === 'whole' ? whole : recent;
  S.ranges = { whole, recent };
  if (!Number.isFinite(S.at) || S.at < S.range.from || S.at > S.range.to) S.at = Math.min(S.range.to, last);
}

// Keep the corpus after a change made to a copy of it; the engine reads it and writes it back. A corpus changed meanwhile by someone
// else is read again and the change is not kept; the page says so.
export async function keep(ctx, change, what, note = '') {
  const c = JSON.parse(JSON.stringify(S.corpus));
  change(c);
  try {
    const a = await ctx.api(`${base(ctx)}/corpus`, { method: 'PUT', body: { corpus: c, base: S.sha, what, note } });
    S.corpus = a.corpus, S.sha = a.sha256, S.faults = a.faults, S.counts = a.counts;
    index();
    clock();
  } catch (error) {
    ctx.say(`${error.message}: the corpus is read again.`);
    await load(ctx);
    return false;
  }
  ctx.log(`${what[0].toUpperCase()}${what.slice(1)}${note ? `: ${note}` : ''}.`);
  return true;
}

// The engine asked about the corpus; answers kept while the corpus and the request are the same.
const ANSWERS = new Map();
export async function ask(ctx, op, body = {}) {
  const key = `${S.sha}|${op}|${JSON.stringify(body)}`;
  if (ANSWERS.has(key)) return ANSWERS.get(key);
  const p = ctx.api(`${base(ctx)}/ask`, { method: 'POST', body: { op, ...body } });
  ANSWERS.set(key, p);
  if (ANSWERS.size > 200) ANSWERS.delete(ANSWERS.keys().next().value);
  try { return await p; } catch (error) { ANSWERS.delete(key); throw error; }
}

// ---- the reading every view shares: a layer of evidence and an instant -------------------------------------------------------------

export const layerBody = () => {
  const L = { lowest: S.layer.lowest, generated: S.layer.generated, invented: S.layer.invented };
  if (Number.isFinite(S.layer.horizon_days)) L.horizon_days = S.layer.horizon_days;
  if (S.layer.holders?.length) L.holders = S.layer.holders;
  return L;
};

// The bar above a view: what evidence is admitted, and at what instant it is read, with a clock that plays.
export function readingBar(ctx, redraw, { clockOn = true } = {}) {
  const { el } = ctx;
  const bar = el('div', { class: 'gl-reading' });
  const L = S.layer;
  const set = (f) => { f(L); redraw(); };
  put(bar, 
    el('span', { class: 'gl-label' }, 'Reading'),
    el('label', { class: 'gl-pick' }, 'grades ', el('select', { 'aria-label': 'The lowest grade admitted', onchange: (e) => set((x) => { x.lowest = e.target.value; }) },
      [['A', 'A only'], ['B', 'A and B'], ['C', 'A, B and C']].map(([v, w]) => el('option', { value: v, selected: L.lowest === v }, w)))),
    el('label', { class: 'gl-check' }, el('input', { type: 'checkbox', checked: L.generated, onchange: (e) => set((x) => { x.generated = e.target.checked; }) }), ' drawn from a grammar'),
    el('label', { class: `gl-check${L.invented ? ' gl-invented-on' : ''}` }, el('input', { type: 'checkbox', checked: L.invented, onchange: (e) => set((x) => { x.invented = e.target.checked; }) }), ' invented'),
    el('label', { class: 'gl-pick' }, 'inertia for ', el('select', { 'aria-label': 'How long a relation holds by inertia with no evidence', onchange: (e) => set((x) => { x.horizon_days = e.target.value ? Number(e.target.value) : null; }) },
      [['', 'ever'], ['365', 'a year'], ['90', 'ninety days'], ['30', 'thirty days'], ['0', 'no time']].map(([v, w]) => el('option', { value: v, selected: String(L.horizon_days ?? '') === v }, w)))),
  );
  if (clockOn && S.range) {
    const fmt = (t) => day(t);
    const out = el('output', { class: 'gl-at' }, fmt(S.at));
    let timer = null, pending = null;
    const slider = el('input', { type: 'range', class: 'gl-clock', min: String(Math.floor(S.range.from)), max: String(Math.ceil(S.range.to)), step: String(DAY), value: String(Math.round(S.at)), 'aria-label': 'The instant read at',
      oninput: (e) => { S.at = Number(e.target.value); out.textContent = fmt(S.at); clearTimeout(pending); pending = setTimeout(redraw, 160); } });
    const play = el('button', { type: 'button', class: 'key edged', onclick: () => {
      if (timer) { clearInterval(timer); timer = null; play.textContent = 'Play'; return; }
      play.textContent = 'Stop';
      const step = (S.range.to - S.range.from) / 120;
      timer = setInterval(() => {
        if (!document.body.contains(slider)) { clearInterval(timer); return; }
        S.at = S.at + step > S.range.to ? S.range.from : S.at + step;
        slider.value = String(Math.round(S.at)); out.textContent = fmt(S.at); redraw({ playing: true });
      }, 900);
    } }, 'Play');
    const span = el('select', { 'aria-label': 'The span of the clock', onchange: (e) => { S.span = e.target.value; S.range = S.ranges[S.span]; if (S.at < S.range.from || S.at > S.range.to) S.at = S.range.to; redraw({ rebuild: true }); } },
      el('option', { value: 'recent', selected: S.span === 'recent' }, 'the last two years'), el('option', { value: 'whole', selected: S.span === 'whole' }, `the whole, from ${S.ranges?.whole ? new Date(S.ranges.whole.from * 1000).getUTCFullYear() : ''}`));
    put(bar, el('span', { class: 'gl-rule' }), el('span', { class: 'gl-label' }, 'at'), slider, out, play, span);
  }
  if (L.invented && S.corpus?.items.some((i) => i.origin === 'invented')) put(bar, el('span', { class: 'gl-warn', title: 'Invented items are admitted in this reading: they show how the corpus works, and are no record of what anyone said.' }, '☆ invented items admitted'));
  return bar;
}

// ---- words for what the engine says ----------------------------------------------------------------------------------------------

export const ORIGIN = {
  attested: ['●', 'attested'], elicited: ['◍', 'elicited'], transcribed: ['◐', 'transcribed'], translated: ['◑', 'translated'],
  generated: ['◇', 'drawn from a grammar'], invented: ['☆', 'invented'],
};
export const originOf = (i) => ORIGIN[i.origin || 'attested'] || ORIGIN.attested;
export const STATE_WORDS = { holds: 'holds', ended: 'ended', denied: 'denied', contested: 'contested', none: 'not read' };
export const CHANGE_WORDS = { holds: 'holds', begins: 'began', ends: 'ended', denies: 'denied' };
export const words = (s) => String(s ?? '').replace(/[_-]/g, ' ');
export const langName = (id) => { const e = entity(id); return e ? e.name : (language(id)?.name || id); };
export const short = (s, n = 90) => { const t = String(s ?? '').replace(/\s+/g, ' ').trim(); return t.length > n ? `${t.slice(0, n - 1)}…` : t; };
export const number = (v, d = 3) => (Number.isFinite(v) ? (Math.abs(v) >= 1000 ? Math.round(v).toLocaleString('en-GB') : (+v.toPrecision(d)).toString()) : '—');

// Census categories a language entity names: identifiers "census:<the category's name>".
export function censusNames() {
  const out = {};
  for (const e of S.corpus?.entities || []) if (e.kind === 'language') for (const i of e.identifiers || []) if (i.startsWith('census:')) out[e.id] = i.slice(7);
  return out;
}

// Metres east and north of an origin, for drawing a few kilometres on a plane.
export function frame(lat0, lon0) {
  const k = Math.cos((lat0 * Math.PI) / 180) * 111320;
  return { xy: (lat, lon) => [(lon - lon0) * k, (lat - lat0) * 110540], lat0, lon0 };
}

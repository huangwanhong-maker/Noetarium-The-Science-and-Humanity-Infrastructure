// The atlas (ADR 0215): the corpus where it stands. A plane of metres east and north about the corpus's centre, moved and scaled by
// hand: beneath, when the corpus stands where its census is known, the place's SA1s toned by the share of the people who use a
// language at home (the census's question: one language a person, the main one); on it the corpus's entities that have a place,
// each appearing at its date as the clock passes it (an artwork of 1937 is not there in 1930), its items at their places told by
// a glyph for what they are, and the relations read at the clock's instant as arcs from subject to object, coloured by kind and
// drawn by how they stand (full where evidence says so, dashed by inertia, dotted where contested). What a place holds opens at the
// right of the map. Nothing is drawn for a relation not read: the absence of a line is an absence of evidence, never a denial.

import { createPlane } from '/visualization/js/map/plane.js';
import { colourMap } from '/visualization/styles/palettes.js';
import { cssColour } from '/visualization/styles/colour.js';
import { hueOf, STATES } from '/visualization/js/corpus/index.js';
import { S, ensure, ask, entity, item, nameOf, langName, originOf, placeOf, readingBar, layerBody, day, short, number, censusNames, frame, iso } from './common.js';
import { put } from '/visualization/js/toolbox/dom.js';

export function atlasView() {
  return { id: 'atlas', label: 'Atlas', draw };
}

const A = { census: 'Chinese languages: Mandarin', show: { census: true, works: true, items: true, relations: true }, kinds: null, plane: null, svg: null, fitted: null };
// visits are many and brief: chosen by hand, they are best read over the recent span
const ATTITUDES = ['loves', 'likes', 'dislikes', 'remembers', 'used_at'];
const AGENTS = new Set(['agent', 'person', 'group', 'artificial_agent']);

async function draw(pane, ctx, how = {}) {
  const { el, fill, svg } = ctx;
  pane.classList.add('gl-view', 'gl-atlas');
  if (!ctx.project) return fill(pane, el('p', { class: 'note' }, 'No project is open.'));
  await ensure(ctx);
  ctx.here('the atlas');
  const c = S.corpus;
  const placed = c.entities.filter((e) => e.place && Number.isFinite(e.place.lat));
  if (!placed.length && !c.items.some((i) => i.place && Number.isFinite(i.place.lat))) return fill(pane, el('p', { class: 'note' }, 'Nothing in this corpus has a place yet.'));
  const redraw = (opts = {}) => (opts.rebuild ? ctx.show('atlas') : paint(ctx, pane));
  const relationKinds = [...new Set(c.attestations.map((a) => a.relation))].sort();
  A.kinds ||= new Set(relationKinds.filter((k) => ATTITUDES.includes(k)));

  const layers = el('div', { class: 'gl-layers' },
    el('span', { class: 'gl-label' }, 'Show'),
    ...[['census', 'the census'], ['works', 'works and places'], ['items', 'items'], ['relations', 'relations']].map(([k, w]) =>
      el('label', { class: 'gl-check' }, el('input', { type: 'checkbox', checked: A.show[k], onchange: (e) => { A.show[k] = e.target.checked; paint(ctx, pane); } }), ` ${w}`)),
    S.census ? el('label', { class: 'gl-pick' }, 'census: ', el('select', { 'aria-label': 'The language whose share tones the SA1s', onchange: (e) => { A.census = e.target.value; paint(ctx, pane); } },
      ['English only', ...Object.keys(S.census.shares).filter((k) => k !== 'English only' && k !== 'Other')].map((k) => el('option', { value: k, selected: A.census === k }, `${k} (${(100 * S.census.shares[k]).toFixed(1)}%)`)))) : null,
    el('span', { class: 'gl-rule' }),
    el('span', { class: 'gl-label' }, 'Relations'),
    ...relationKinds.map((k) => el('label', { class: 'gl-check' }, el('input', { type: 'checkbox', checked: A.kinds.has(k), onchange: (e) => { if (e.target.checked) A.kinds.add(k); else A.kinds.delete(k); paint(ctx, pane); } }),
      el('span', { class: 'gl-swatch', style: { background: hueOf(k, relationKinds) } }), ` ${k}`)));
  const map = svg('svg', { class: 'gl-map', 'aria-label': 'The atlas' });
  const side = el('aside', { class: 'gl-side' });
  const legend = el('div', { class: 'gl-legend' });
  fill(pane, readingBar(ctx, redraw), layers, el('div', { class: 'gl-map-wrap' }, map, legend, side));
  A.svg = map;
  // marks keep their size on the screen: the layers are drawn again whenever the view settles (after a fit, a zoom or a pan)
  A.plane = createPlane(map, { onPick: (e, p, target) => pick(ctx, pane, target), onSettle: () => paint(ctx, pane) });
  // the frame: about the corpus's placed things
  const pts = placed.map((e) => e.place);
  const lat0 = pts.reduce((s, p) => s + p.lat, 0) / pts.length, lon0 = pts.reduce((s, p) => s + p.lon, 0) / pts.length;
  A.f = frame(lat0, lon0);
  // the box holding all but the farthest few of the corpus's placed things (a work in a far suburb does not shrink the city)
  const box = (list) => {
    const xy = list.map((p) => A.f.xy(p.lat, p.lon));
    const q = (v, p) => { const s = [...v].sort((a, b) => a - b); return s[Math.min(s.length - 1, Math.max(0, Math.round(p * (s.length - 1))))]; };
    const xs = xy.map((v) => v[0]), ys = xy.map((v) => v[1]), lo = list.length > 40 ? 0.03 : 0, hi = 1 - lo;
    return { x0: q(xs, lo), y0: q(ys, lo), x1: q(xs, hi), y1: q(ys, hi) };
  };
  await new Promise((done) => requestAnimationFrame(() => { A.plane.fit(box(placed.map((x) => x.place)), 30); done(); }));
  await paint(ctx, pane);
}

async function paint(ctx, pane) {
  const { svg, el, fill } = ctx;
  if (!A.plane) return;
  const c = S.corpus, P = A.plane, f = A.f, px = P.px();
  const xy = (p) => P.at(...f.xy(p.lat, p.lon));
  // the census beneath
  const gc = P.layer('census');
  gc.replaceChildren();
  const legend = pane.querySelector('.gl-legend');
  if (A.show.census && S.census) {
    const ramp = colourMap('plum');
    const night = document.documentElement.dataset.theme === 'night';
    const shares = S.census.sa1s.map((s) => { const stated = s.persons - s.not_stated; const v = A.census === 'English only' ? s.english_only : (s.languages[A.census] || 0); return stated > 0 ? v / stated : NaN; });
    const top = Math.max(0.01, ...shares.filter(Number.isFinite));
    S.census.sa1s.forEach((s, k) => {
      const v = shares[k];
      const tone = Number.isFinite(v) ? cssColour(ramp.colour(night ? 0.15 + 0.85 * (v / top) : 0.95 - 0.8 * (v / top))) : 'none';
      put(gc, svg('path', { class: 'gl-sa1', d: P.path(s.boundary.map(([lon, lat]) => f.xy(lat, lon)), true), fill: tone, 'data-sa1': s.code },
        svg('title', {}, `SA1 ${s.code} (${s.sa2_name}): ${Number.isFinite(v) ? `${(100 * v).toFixed(1)}%` : 'no one stated'} of ${number(s.persons - s.not_stated)} people stating use ${A.census === 'English only' ? 'English only' : A.census} at home (2021)`)));
    });
    fill(legend, el('p', { class: 'small' }, el('b', {}, A.census), ` at home, share of people stating, by SA1 (Census 2021; 0 to ${(100 * top).toFixed(0)}%). The census asks for one language a person, the main one used at home.`));
  } else fill(legend);
  // works and places
  const gw = P.layer('works');
  gw.replaceChildren();
  if (A.show.works) {
    for (const e of c.entities) {
      if (!e.place || !Number.isFinite(e.place.lat) || AGENTS.has(e.kind)) continue;
      const born = e.when && Number.isFinite(e.when.start) ? e.when.start : null;
      if (born !== null && born > S.at) continue;
      const [x, y] = xy(e.place);
      const r = e.kind === 'place' ? 5 * px : 3.4 * px;
      put(gw, svg(e.kind === 'place' ? 'rect' : 'circle', e.kind === 'place'
        ? { class: `gl-pl${S.entity === e.id ? ' on' : ''}`, x: x - r, y: y - r, width: 2 * r, height: 2 * r, 'data-entity': e.id, 'stroke-width': px }
        : { class: `gl-work${born === null ? ' undated' : ''}${S.entity === e.id ? ' on' : ''}`, cx: x, cy: y, r, 'data-entity': e.id, 'stroke-width': px },
      svg('title', {}, `${e.name} (${e.kind}${e.when ? `, ${e.when.text}` : ', undated'})`)));
    }
    for (const e of c.entities) {
      if (!e.place || !Number.isFinite(e.place.lat) || !AGENTS.has(e.kind)) continue;
      const [x, y] = xy(e.place);
      put(gw, svg('circle', { class: `gl-agent${S.entity === e.id ? ' on' : ''}`, cx: x, cy: y, r: 5 * px, 'data-entity': e.id, 'stroke-width': 1.2 * px }, svg('title', {}, `${e.name} (${e.kind}), at home`)));
    }
  }
  // items at their places, up to the clock's instant
  const gi = P.layer('items');
  gi.replaceChildren();
  if (A.show.items) {
    for (const i of c.items) {
      if (!i.place || !Number.isFinite(i.place.lat)) continue;
      if (i.when && Number.isFinite(i.when.start) && i.when.start > S.at) continue;
      if (i.origin === 'invented' && !S.layer.invented) continue;
      if (i.origin === 'generated' && !S.layer.generated) continue;
      const [x, y] = xy(i.place);
      const [g, w] = originOf(i);
      const recent = i.when && S.at - i.when.start < 30 * 86400;
      put(gi, svg('text', { class: `gl-item-mark o-${i.origin || 'attested'}${recent ? ' recent' : ''}${S.item === i.id ? ' on' : ''}`, x, y: y + 4 * px, 'font-size': `${(recent ? 13 : 9) * px}`, 'text-anchor': 'middle', 'data-item': i.id }, g,
        svg('title', {}, `${i.kind} ${i.id} (${w}${i.when ? `, ${day(i.when.start)}` : ''}): ${short(i.text, 80)}`)));
    }
  }
  // relations at the instant
  const gr = P.layer('relations');
  gr.replaceChildren();
  const side = pane.querySelector('.gl-side');
  if (A.show.relations && A.kinds.size) {
    let g;
    try { g = await ask(ctx, 'linguistics.corpus.graph', { at: iso(S.at), layer: layerBody() }); } catch (error) { ctx.say(error.message); return; }
    const kinds = [...new Set(c.attestations.map((a) => a.relation))].sort();
    let drawn = 0;
    for (const e of g.edges) {
      if (!A.kinds.has(e.relation)) continue;
      const a = placeOf(e.subject), b = placeOf(e.object);
      if (!a || !b) continue;
      const [x1, y1] = xy(a), [x2, y2] = xy(b);
      const st = e.reading.state === 'holds' ? (e.reading.by_inertia ? 'inertia' : 'holds') : e.reading.state;
      const dx = x2 - x1, dy = y2 - y1, d = Math.hypot(dx, dy) || 1, bend = 0.18 * d;
      const mx = (x1 + x2) / 2 - (dy / d) * bend, my = (y1 + y2) / 2 + (dx / d) * bend;
      put(gr, svg('path', { class: `gl-arc s-${st}`, d: `M${x1},${y1} Q${mx},${my} ${x2},${y2}`, stroke: hueOf(e.relation, kinds), 'stroke-width': 1.6 * px, fill: 'none',
        'stroke-dasharray': STATES[st]?.dash ? STATES[st].dash.split(' ').map((v) => Number(v) * px).join(' ') : null, 'data-relation': e.relation, 'data-subject': e.subject, 'data-object': e.object },
      svg('title', {}, `${nameOf(e.subject)} ${e.relation} ${nameOf(e.object)}: ${STATES[st]?.word || st} (${e.standing})`)));
      drawn += 1;
    }
    pane.querySelector('.gl-map').dataset.relations = String(drawn);
    if (!side.childElementCount) fill(side, el('p', { class: 'small' }, `${drawn} relations of the kinds chosen read at ${day(S.at)} between things with places. Choose a work, a person or an item on the map.`));
  }
}

function pick(ctx, pane, target) {
  const { el, fill } = ctx;
  const side = pane.querySelector('.gl-side');
  const ent = target?.dataset?.entity, it = target?.dataset?.item, rel = target?.dataset?.relation;
  if (rel) {
    S.relation = { relation: rel, subject: target.dataset.subject, object: target.dataset.object };
    fill(side, el('h4', {}, `${nameOf(S.relation.subject)} ${rel} ${nameOf(S.relation.object)}`), el('button', { type: 'button', class: 'key main', onclick: () => ctx.show('relations') }, 'Its life'));
    return;
  }
  if (it) {
    S.item = it;
    const i = item(it);
    const [g, w] = originOf(i);
    fill(side, el('h4', {}, `${g} ${i.kind} ${i.id}`), el('p', { class: 'gl-text' }, i.text), el('p', { class: 'small' }, `${w} · ${(i.languages || []).map(langName).join(', ')} · ${i.when ? day(i.when.start) : 'no time'}`),
      el('button', { type: 'button', class: 'key main', onclick: () => ctx.show('corpus') }, 'Open it in the corpus'));
    paint(ctx, pane);
    return;
  }
  if (ent) {
    S.entity = ent;
    const e = entity(ent);
    const items = S.corpus.items.filter((i) => (i.mentions || []).some((m) => m.entity === ent) || (i.producers || []).some((p) => p.entity === ent));
    const atts = S.corpus.attestations.filter((a) => a.subject === ent || a.object === ent);
    fill(side, el('h4', {}, e.name), el('p', { class: 'small' }, `${e.kind}${e.when ? `, ${e.when.text}` : ''}`), e.note ? el('p', { class: 'small' }, e.note) : null,
      (e.identifiers || []).length ? el('p', { class: 'small' }, e.identifiers.join(' · ')) : null,
      el('p', { class: 'small' }, `${items.length} items mention or were made by it; ${atts.length} attestations name it.`),
      el('ul', { class: 'gl-side-list' }, atts.slice(0, 14).map((a) => el('li', {}, el('button', { type: 'button', class: 'key', onclick: () => { S.relation = { relation: a.relation, subject: a.subject, object: a.object }; ctx.show('relations'); } },
        `${nameOf(a.subject)} ${a.relation} ${nameOf(a.object)}`), ` ${a.valid ? a.valid.text : ''}`))));
    paint(ctx, pane);
    return;
  }
  const sa1 = target?.dataset?.sa1;
  if (sa1 && S.census) {
    const s = S.census.sa1s.find((x) => x.code === sa1);
    const stated = s.persons - s.not_stated;
    const rows = [['English only', s.english_only], ...Object.entries(s.languages).sort((a, b) => b[1] - a[1])].slice(0, 10);
    fill(side, el('h4', {}, `SA1 ${s.code}`), el('p', { class: 'small' }, `${s.sa2_name}: ${number(s.persons)} people, ${number(stated)} stating a language (Census 2021)`),
      el('table', { class: 'gl-table' }, el('tbody', {}, rows.map(([k, v]) => el('tr', {}, el('td', {}, k), el('td', { class: 'n' }, number(v)), el('td', { class: 'n' }, `${(100 * v / Math.max(1, stated)).toFixed(1)}%`))))),
      el('p', { class: 'small' }, 'The ABS perturbs small counts to protect privacy: a cell of 1 or 2 may be 0 or 3.'));
  }
}

// The relations a corpus attests, drawn at an instant and along time (ADR 0215).
//
// AT AN INSTANT. The entities joined by the relations read then stand on a plane: where every one has a place, by their places
// (an equirectangular projection about their centre, metres east and north); otherwise agents on an inner ring and what they
// relate to on an outer one, each ring ordered by name. Each relation is an arrow from subject to object, coloured by its kind
// (a validated hue, named in the legend) and drawn by how it stands: a full line where evidence at the instant says it holds,
// dashed where it holds by inertia from an earlier beginning, dotted where it is contested; the state is also a word in the
// arrow's title. Nothing is drawn for a relation not read, so that an absence of a line is an absence of evidence, never a
// denial; denials are drawn only when asked.
//
// ALONG TIME. A relation's life: its spans as bars along a line of time, the attestations that decide it as glyphs at their
// times (▲ began, ▼ ended, ● holds, × denied), each with its item, and the instant asked marked.

import { CHANGES, STATES, esc, hueOf, isoDay, textWidth, timeTicks } from './common.js';

const AGENTS = new Set(['agent', 'person', 'group', 'artificial_agent']);

export function stateOf(edge) {
  const r = edge.reading ?? {};
  if (r.state === 'holds') return r.by_inertia ? 'inertia' : 'holds';
  return r.state ?? 'none';
}

export function layoutRelations(edges, entities, options = {}) {
  const width = options.width ?? 640, height = options.height ?? 460, pad = options.pad ?? 56;
  const byId = new Map((entities ?? []).map((e) => [e.id, e]));
  const ids = [];
  for (const e of edges) for (const x of [e.subject, e.object]) if (!ids.includes(x)) ids.push(x);
  const nodes = ids.map((id) => ({ id, entity: byId.get(id) ?? { id, name: id, kind: 'entity' } }));
  const placed = nodes.length > 0 && nodes.every((n) => n.entity.place && Number.isFinite(n.entity.place.lat));
  if (placed) {
    const lat0 = nodes.reduce((s, n) => s + n.entity.place.lat, 0) / nodes.length;
    const lon0 = nodes.reduce((s, n) => s + n.entity.place.lon, 0) / nodes.length;
    const k = Math.cos((lat0 * Math.PI) / 180) * 111320;
    for (const n of nodes) {
      n.e = (n.entity.place.lon - lon0) * k;
      n.n = (n.entity.place.lat - lat0) * 110540;
    }
    const span = Math.max(1, ...nodes.map((n) => Math.max(Math.abs(n.e), Math.abs(n.n))));
    const s = (Math.min(width, height) / 2 - pad) / span;
    for (const n of nodes) {
      n.x = width / 2 + n.e * s;
      n.y = height / 2 - n.n * s;
    }
    // nodes at one place are spread on a small circle, so that each can be seen and picked
    const groups = new Map();
    for (const n of nodes) {
      const key = `${Math.round(n.x)},${Math.round(n.y)}`;
      if (!groups.has(key)) groups.set(key, []);
      groups.get(key).push(n);
    }
    for (const g of groups.values())
      if (g.length > 1) g.forEach((n, i) => { n.x += 18 * Math.cos((2 * Math.PI * i) / g.length); n.y += 18 * Math.sin((2 * Math.PI * i) / g.length); });
  } else {
    const inner = nodes.filter((n) => AGENTS.has(n.entity.kind)).sort((a, b) => String(a.entity.name ?? a.id).localeCompare(String(b.entity.name ?? b.id)));
    const outer = nodes.filter((n) => !AGENTS.has(n.entity.kind)).sort((a, b) => String(a.entity.name ?? a.id).localeCompare(String(b.entity.name ?? b.id)));
    // the rings are ellipses filling the plane; a node's angle says where its name goes (outward, so that names do not cross arcs)
    const rx1 = width / 2 - pad * 2.2, ry1 = height / 2 - pad, f = outer.length ? 0.5 : 1;
    const ring = (list, rx, ry, shift) => list.forEach((n, i) => {
      const a = -Math.PI / 2 + (2 * Math.PI * (i + shift)) / Math.max(1, list.length);
      Object.assign(n, { x: width / 2 + rx * Math.cos(a), y: height / 2 + ry * Math.sin(a), angle: a });
    });
    ring(inner, rx1 * f, ry1 * f, 0);
    ring(outer, rx1, ry1, 0.5);
  }
  const at = new Map(nodes.map((n) => [n.id, n]));
  const kinds = [...new Set(edges.map((e) => e.relation))].sort();
  // several relations between one pair are bent apart
  const count = new Map();
  const arcs = edges.map((e) => {
    const key = [e.subject, e.object].sort().join('\u0000');
    const k = count.get(key) ?? 0;
    count.set(key, k + 1);
    return { edge: e, a: at.get(e.subject), b: at.get(e.object), bend: k, state: stateOf(e), hue: hueOf(e.relation, kinds) };
  });
  return { nodes, arcs, kinds, width, height, placed };
}

export function svgRelations(edges, entities, options = {}) {
  const L = layoutRelations(edges, entities, options);
  const marks = [];
  // the words on the arcs only where they can be read; otherwise each arc's title and the legend say what it is
  const words = options.words ?? L.arcs.length <= 24;
  marks.push(`<defs>${L.kinds.map((k) => `<marker id="c-arrow-${esc(k)}" viewBox="0 0 10 10" refX="10" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="${hueOf(k, L.kinds)}"/></marker>`).join('')}</defs>`);
  for (const a of L.arcs) {
    if (!a.a || !a.b) continue;
    const dx = a.b.x - a.a.x, dy = a.b.y - a.a.y, d = Math.hypot(dx, dy) || 1;
    const r = 11;
    const x1 = a.a.x + (dx / d) * r, y1 = a.a.y + (dy / d) * r, x2 = a.b.x - (dx / d) * r, y2 = a.b.y - (dy / d) * r;
    const bend = (a.bend % 2 ? -1 : 1) * Math.ceil(a.bend / 2) * 26 + (a.bend === 0 ? 10 : 0);
    const mx = (x1 + x2) / 2 - (dy / d) * bend, my = (y1 + y2) / 2 + (dx / d) * bend;
    const st = STATES[a.state] ?? STATES.none;
    const title = `${a.a.entity.name || a.edge.subject} ${a.edge.relation} ${a.b.entity.name || a.edge.object}: ${st.word}${a.edge.standing ? ` (${a.edge.standing})` : ''}`;
    marks.push(`<path class="c-rel s-${a.state}" data-relation="${esc(a.edge.relation)}" data-subject="${esc(a.edge.subject)}" data-object="${esc(a.edge.object)}" d="M${x1.toFixed(1)},${y1.toFixed(1)} Q${mx.toFixed(1)},${my.toFixed(1)} ${x2.toFixed(1)},${y2.toFixed(1)}" stroke="${a.hue}"${st.dash ? ` stroke-dasharray="${st.dash}"` : ''} fill="none" marker-end="url(#c-arrow-${esc(a.edge.relation)})"><title>${esc(title)}</title></path>`);
    if (words) marks.push(`<text class="c-rel-word" x="${mx.toFixed(1)}" y="${(my - 3).toFixed(1)}" text-anchor="middle">${esc(a.edge.relation)}${a.state === 'holds' ? '' : ` · ${esc(st.word)}`}</text>`);
  }
  for (const n of L.nodes) {
    const agent = AGENTS.has(n.entity.kind);
    const name = n.entity.name || n.id;
    let label = `<text y="${agent ? 26 : 25}" text-anchor="middle">${esc(name)}</text>`;
    if (Number.isFinite(n.angle)) {
      const c = Math.cos(n.angle), s = Math.sin(n.angle);
      const anchor = Math.abs(c) < 0.3 ? 'middle' : c > 0 ? 'start' : 'end';
      label = `<text x="${(16 * c).toFixed(1)}" y="${(16 * s + 4 + (Math.abs(c) < 0.3 ? 8 * Math.sign(s) : 0)).toFixed(1)}" text-anchor="${anchor}">${esc(name)}</text>`;
    }
    marks.push(`<g class="c-ent${agent ? ' c-agent' : ''}" data-entity="${esc(n.id)}" transform="translate(${n.x.toFixed(1)},${n.y.toFixed(1)})">${agent ? '<circle r="9"/>' : '<rect x="-8" y="-8" width="16" height="16" rx="3"/>'}${label}<title>${esc(`${name} (${n.entity.kind})`)}</title></g>`);
  }
  const legend = L.kinds.map((k, i) => `<g transform="translate(12,${16 + i * 16})"><line x1="0" y1="0" x2="22" y2="0" stroke="${hueOf(k, L.kinds)}" stroke-width="2"/><text x="28" y="4">${esc(k)}</text></g>`).join('');
  const states = ['holds', 'inertia', 'contested'].map((s, i) => `<g transform="translate(${L.width - 150},${16 + i * 16})"><line x1="0" y1="0" x2="22" y2="0" class="c-rel-key" stroke-dasharray="${STATES[s].dash}"/><text x="28" y="4">${esc(STATES[s].word)}</text></g>`).join('');
  const empty = L.nodes.length === 0 ? `<text class="c-empty" x="${L.width / 2}" y="${L.height / 2}" text-anchor="middle">No relation is read at this instant under this layer.</text>` : '';
  const caption = options.at !== undefined ? `<text class="c-caption" x="${L.width - 12}" y="${L.height - 10}" text-anchor="end">read at ${esc(isoDay(options.at))}${L.placed ? ' · by place' : ''}</text>` : '';
  return `<svg class="c-relations" viewBox="0 0 ${L.width} ${L.height}" width="${L.width}" height="${L.height}">${marks.join('')}<g class="c-legend">${legend}${states}</g>${empty}${caption}</svg>`;
}

// A relation's life: spans (start and end in seconds; null where open) and the attestations deciding it, along time.
export function svgLife(life, options = {}) {
  const width = options.width ?? 640, height = options.height ?? 88, pad = 18;
  const atts = life.attestations ?? [];
  const times = [];
  for (const s of life.spans ?? []) for (const t of [s.start, s.end]) if (Number.isFinite(t)) times.push(t);
  for (const a of atts) if (a.valid && Number.isFinite(a.valid.start)) times.push(a.valid.start, a.valid.end);
  if (options.at !== undefined) times.push(options.at);
  if (times.length === 0) return `<svg class="c-life" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}"><text class="c-empty" x="${width / 2}" y="${height / 2}" text-anchor="middle">Nothing attests this relation.</text></svg>`;
  let from = Math.min(...times), to = Math.max(...times);
  const margin = Math.max((to - from) * 0.08, 86400 * 15);
  from -= margin;
  to += margin;
  const x = (t) => pad + ((t - from) / (to - from)) * (width - 2 * pad);
  const marks = [`<line class="c-axis" x1="${pad}" y1="${height - 22}" x2="${width - pad}" y2="${height - 22}"/>`];
  for (const tk of timeTicks(from, to, 7)) marks.push(`<line class="c-tick" x1="${x(tk.t).toFixed(1)}" y1="${height - 25}" x2="${x(tk.t).toFixed(1)}" y2="${height - 19}"/><text class="c-tick-label" x="${x(tk.t).toFixed(1)}" y="${height - 6}" text-anchor="middle">${esc(tk.label)}</text>`);
  for (const s of life.spans ?? []) {
    const x0 = Number.isFinite(s.start) ? x(s.start) : pad, x1 = Number.isFinite(s.end) ? x(s.end) : width - pad;
    const st = s.state === 'holds' ? 'holds' : s.state;
    marks.push(`<rect class="c-span s-${esc(st)}" x="${x0.toFixed(1)}" y="${height - 50}" width="${Math.max(2, x1 - x0).toFixed(1)}" height="12" rx="3"><title>${esc(`${STATES[st]?.word ?? st}: ${isoDay(s.start) || 'from before'} to ${isoDay(s.end) || 'open'}`)}</title></rect>`);
    if (!Number.isFinite(s.end)) marks.push(`<text class="c-open" x="${(width - pad + 2).toFixed(1)}" y="${height - 40}">→</text>`);
  }
  for (const a of atts) {
    if (!a.valid || !Number.isFinite(a.valid.start)) continue;
    const ch = CHANGES[a.change] ?? CHANGES.holds;
    marks.push(`<text class="c-att${a.admitted === false ? ' c-not-admitted' : ''}" data-attestation="${esc(a.id)}" x="${x(a.valid.start).toFixed(1)}" y="${height - 58}" text-anchor="middle">${ch.glyph}<title>${esc(`${a.id}: ${ch.word} (grade ${a.grade}${a.item ? `, item ${a.item}` : ''})${a.admitted === false ? ', not admitted by the layer' : ''}`)}</title></text>`);
  }
  if (options.at !== undefined) marks.push(`<line class="c-now" x1="${x(options.at).toFixed(1)}" y1="8" x2="${x(options.at).toFixed(1)}" y2="${height - 22}"/>`);
  const k = life.key ?? {};
  const head = k.relation ? `<text class="c-life-head" x="${pad}" y="13">${esc(`${k.subject} ${k.relation} ${k.object}`)}${life.standing ? ` · ${esc(life.standing)}` : ''}</text>` : '';
  return `<svg class="c-life" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}">${head}${marks.join('')}</svg>`;
}

export { textWidth };

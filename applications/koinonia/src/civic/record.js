// The record: every event at the node in one sealed order, and the spacetime it makes (ADR 0207). Each participant's worldline rises
// through the events it attends; an event joins its attendants by a hairline across their worldlines; a face between two participants
// runs from one of their meetings to the next, and its spin is the set of atoms of the society's code that tell what the meeting was and
// what their relation stood at after it. An event chosen opens beside the drawing: what it was, the faces it opens with their spins read
// back as words, and the network just after it (the relations then standing between those alive), each participant's defect named.
//
// What one reads is the reader's view, said at the head: the keeper at the computer that keeps the place reads every event; others the
// admitted acts, with their own refused requests and readings; no positions in a group that shows its holders to its members alone.

import * as api from './api.js';
import { S, href } from './app.js';
import { h, fill, plural, short, when, mark, cap } from './ui.js';

const SOURCE = { act: ['holds', 'admitted'], refused: ['fails', 'refused'], observed: ['awaits', 'observed'] };
const ORDER = { group: 0, community: 0, person: 1, organisation: 2, operative: 3, party: 4 };
const ROW = 30, LEFT = 30, SHOWN = 160;

const label = (id, d) => S.parties[id]?.label || (d && d.labels && d.labels[id]) || id;
const isRelation = (atom) => atom.startsWith('→') || atom.startsWith('←');

// A relation atom as a sentence about the pair (first, second) of the face that carries it.
function relationWords(atom, a, b, d) {
  const forward = atom.startsWith('→');
  const body = atom.slice(1);
  const [x, y] = forward ? [label(a, d), label(b, d)] : [label(b, d), label(a, d)];
  if (body.startsWith('holds=')) return `${x} holds ${body.slice(6)} in ${y}`;
  if (body === 'within') return `${x} was formed within ${y}`;
  if (body.startsWith('recognises=')) return `${x} recognises ${y} at the level of ${body.slice(11)}`;
  if (body === 'controls') return `${x} answers for ${y}`;
  return atom;
}
// An event atom as a short phrase: what the meeting was, and each one's part in it.
function eventWords(atom, a, b, d) {
  const [k, v] = atom.split('=');
  if (k === 'first') return `${label(a, d)}: ${v}`;
  if (k === 'second') return `${label(b, d)}: ${v}`;
  if (k === 'in') return `in ${label(v, d)}`;
  return v;
}

// A spin drawn as a strip over the whole code: an atom of the spin a full bar, every other a hairline. Two spins compare at a glance.
function strip(spin, atoms) {
  const set = new Set(spin);
  const w = Math.max(3, Math.min(7, Math.floor(300 / Math.max(1, atoms.length))));
  return h('svg', { class: 'spin', width: atoms.length * w, height: 16, viewBox: `0 0 ${atoms.length * w} 16`, role: 'img', 'aria-label': `a spin of ${set.size} atoms of ${atoms.length}` },
    atoms.map((atom, i) => h('rect', { x: i * w, y: set.has(i) ? 1 : 12, width: Math.max(1, w - 1), height: set.has(i) ? 14 : 2, class: set.has(i) ? (isRelation(atom) ? 'on relation' : 'on') : 'off' },
      h('title', {}, atom))));
}

export async function show(root, r) {
  const as = S.me || undefined;
  let data = await api.get('events', { as, limit: 4000 });
  let byIndex = new Map(data.events.map((e) => [e.index, e]));
  const last = () => (data.events.length ? data.events[data.events.length - 1].index : -1);
  let chosen = r.params.at !== undefined ? Number(r.params.at) : last();
  let st = await api.get('spacetime', { as, after: chosen >= 0 ? chosen : undefined });
  let only = '', sources = new Set(['act', 'refused', 'observed']);

  async function choose(v) {
    chosen = v;
    st = await api.get('spacetime', { as, after: v });
    draw();
  }

  // ---- the drawing ----
  function drawing() {
    const N = st.vertices.length - 1;   // the last vertex is the moment
    if (N <= 0) return h('p', { class: 'none' }, 'No events yet.');
    const lo = Math.max(0, N - SHOWN);
    const cols = st.participants.map((p, i) => ({ ...p, i })).sort((x, y) => (ORDER[x.kind] ?? 9) - (ORDER[y.kind] ?? 9) || x.i - y.i);
    // Columns fit the drawing's share of the page, between 54 and 92 pixels; narrow ones have their names set at a slant.
    const page = root.clientWidth || 1200;
    const room = page < 1040 ? page : ((page - 18) * 1.55) / 2.55;
    const COL = Math.max(54, Math.min(92, Math.floor((room - 2 * LEFT - 2) / cols.length)));
    const slant = COL < 86;
    const TOP = slant ? 112 : 76;
    const xOf = new Map(cols.map((c, k) => [c.i, LEFT + COL / 2 + k * COL]));
    const yOf = (v) => TOP + ROW * (v >= N ? 0 : N - v);
    const W = LEFT * 2 + cols.length * COL, H = TOP + ROW * (N - lo + 1) + 24;
    const opened = st.faces.filter((f) => f.from === chosen);
    const kindOf = (i) => (st.participants[i].kind === 'community' ? 'group' : st.participants[i].kind);
    const svg = h('svg', { class: 'spacetime', width: W, height: H, viewBox: `0 0 ${W} ${H}`, role: 'img', 'aria-label': `the event spacetime: ${plural(N, 'event')}, ${plural(st.participants.length, 'participant')}` },
      // the chosen event's row and the cut just after it
      chosen >= lo && chosen < N ? [h('rect', { x: 0, y: yOf(chosen) - ROW / 2, width: W, height: ROW, class: 'chosen-row' }),
        h('line', { x1: 0, x2: W, y1: yOf(chosen) - ROW / 2, y2: yOf(chosen) - ROW / 2, class: 'cut' })] : null,
      // the faces the chosen event opens, from it to the pair's next meeting
      opened.map((f) => {
        const [a, b] = f.pair.map((i) => xOf.get(i));
        const y1 = yOf(f.to), y0 = yOf(f.from);
        return h('rect', { x: Math.min(a, b), y: Math.min(y0, y1), width: Math.abs(b - a), height: Math.abs(y0 - y1), class: 'face' },
          h('title', {}, `${label(st.participants[f.pair[0]].name, st)} — ${label(st.participants[f.pair[1]].name, st)}: ${f.spin.map((x) => st.atoms[x]).join(', ')}`));
      }),
      // worldlines: each participant's segments between the events it attends, to the moment
      st.segments.filter((g) => g.to >= lo).map((g) => h('line', { x1: xOf.get(g.participant), x2: xOf.get(g.participant), y1: yOf(Math.max(g.from, lo)), y2: yOf(g.to),
        class: `worldline ${kindOf(g.participant)}` })),
      // the names at the top, at the moment
      cols.map((c) => h('g', { transform: slant ? `translate(${xOf.get(c.i) - 2},${TOP - 22}) rotate(-38)` : `translate(${xOf.get(c.i)},${TOP - 30})` },
        h('text', { class: `name ${c.kind === 'community' ? 'group' : c.kind}`, 'text-anchor': slant ? 'start' : 'middle' }, label(c.name, st).length > 16 ? label(c.name, st).slice(0, 15) + '…' : label(c.name, st),
          h('title', {}, `${label(c.name, st)} (${c.kind})`)))),
      h('line', { x1: LEFT, x2: W - LEFT, y1: yOf(N), y2: yOf(N), class: 'moment' }),
      h('text', { x: LEFT, y: yOf(N) - 6, class: 'moment-label' }, 'now'),
      // the events
      st.vertices.slice(lo, N).map((vx, k) => {
        const v = lo + k;
        const e = byIndex.get(v) || {};
        const xs = vx.present.map((i) => xOf.get(i));
        const tone = vx.source || 'act';
        return h('g', { class: `event ${tone}${v === chosen ? ' is-chosen' : ''}`, tabindex: 0, role: 'button', 'aria-label': e.text || vx.kind,
          onclick: () => choose(v), onkeydown: (ev) => { if (ev.key === 'Enter' || ev.key === ' ') { ev.preventDefault(); choose(v); } } },
          h('title', {}, `${e.text || vx.kind} (${SOURCE[tone]?.[1] || tone})`),
          h('rect', { x: 0, y: yOf(v) - ROW / 2, width: W, height: ROW, class: 'hit' }),
          xs.length > 1 ? h('line', { x1: Math.min(...xs), x2: Math.max(...xs), y1: yOf(v), y2: yOf(v), class: 'join' }) : null,
          vx.present.map((i) => {
            const role = vx.roles[String(i)] || '';
            const x = xOf.get(i), y = yOf(v);
            if (role === 'group') return h('rect', { x: x - 4.5, y: y - 4.5, width: 9, height: 9, class: 'dot group' });
            return h('circle', { cx: x, cy: y, r: role === 'author' ? 5.5 : 3.6, class: `dot ${role === 'author' ? 'author' : ''}` });
          }));
      }),
      lo > 0 ? h('text', { x: LEFT, y: H - 8, class: 'moment-label' }, `${plural(lo, 'earlier event')} not drawn`) : null);
    return h('div', { class: 'spacetime-scroll' }, svg);
  }

  // ---- the chosen event, what it encodes, and the network just after it ----
  function aside() {
    const e = byIndex.get(chosen);
    if (!e) return h('div', { class: 'card' }, h('p', { class: 'none' }, 'Choose an event in the drawing or the list.'));
    const [tone, word] = SOURCE[e.source] || ['plain', e.source];
    const faces = st.faces.filter((f) => f.from === chosen);
    const net = st.network;
    const nm = (i) => st.participants[i].name;
    const card = h('div', { class: 'card event-card' },
      h('div', { class: 'row', style: 'justify-content:space-between;align-items:baseline' }, h('span', { class: 'caps' }, `event ${chosen + 1} of ${data.size}`), mark(tone, word)),
      h('h2', {}, cap(e.text || e.kind) + (/[.!?]$/.test(e.text || '') ? '' : '.')),
      h('p', { class: 'small muted' }, h('time', { datetime: e.when }, when(e.when) || `round ${e.turn}`), ' · in ', h('a', { href: href('g', e.group) }, label(e.group, data)), ` · round ${e.turn} of its record`),
      h('dl', { class: 'facts' },
        h('dt', {}, 'Who took part'), h('dd', {}, e.attendants.map((a) => h('span', { class: 'chip' }, label(a.who, data), h('span', { class: 'faint' }, ` ${a.role.replace('named:', 'named as ')}`)))),
        e.reason ? [h('dt', {}, 'Why refused'), h('dd', {}, e.reason)] : null,
        Object.keys(e.wrote || {}).length ? [h('dt', {}, 'Left holding'), h('dd', {}, Object.entries(e.wrote).map(([p, ps]) => h('div', {}, `${label(p, data)}: ${ps.length ? ps.join(', ') : 'nothing'}`)))] : null,
        e.seal ? [h('dt', {}, 'Seal'), h('dd', { class: 'mono seal', title: e.seal }, short(e.seal, 16))] : null,
        e.episode ? [h('dt', {}, 'Episode'), h('dd', { class: 'mono', title: `the episode of conduct that constituted it: ${e.episode}` }, short(e.episode, 16))] : null,
        h('dt', {}, 'Digest'), h('dd', { class: 'mono faint', title: e.digest }, short(e.digest, 16))));
    const encodes = h('div', { class: 'card' },
      h('h3', {}, 'What its faces encode'),
      faces.length ? h('p', { class: 'small muted' }, `It opens ${plural(faces.length, 'face')}, one for each pair who met at it; each runs to the pair's next meeting. A face's spin is drawn over the society's code of ${plural(st.atoms.length, 'atom')}: what the meeting was, and, in pink, the relation it left.`)
        : h('p', { class: 'none' }, 'It joins no two participants, so it opens no face.'),
      faces.slice(0, 24).map((f) => {
        const [a, b] = f.pair.map(nm);
        const atoms = f.spin.map((x) => st.atoms[x]);
        const rel = atoms.filter(isRelation);
        return h('div', { class: 'face-row' },
          h('div', { class: 'pair' }, h('strong', {}, label(a, st)), h('span', { class: 'faint' }, ' — '), h('strong', {}, label(b, st))),
          strip(f.spin, st.atoms),
          h('div', { class: 'small' }, atoms.filter((x) => !isRelation(x)).map((x) => h('span', { class: 'atom' }, eventWords(x, a, b, st)))),
          rel.length ? h('ul', { class: 'relations' }, rel.map((x) => h('li', {}, relationWords(x, a, b, st)))) : h('div', { class: 'small faint' }, 'No relation stands between them after it.'));
      }),
      faces.length > 24 ? h('p', { class: 'small faint' }, `and ${plural(faces.length - 24, 'face')} more`) : null);
    let after = null;
    if (net) {
      const alive = net.nodes.length;
      const carrying = net.links.filter((l) => l.spin.some((x) => isRelation(st.atoms[x])));
      const defective = net.nodes.filter((n) => n.defect.length);
      after = h('div', { class: 'card' },
        h('h3', {}, 'Just after it'),
        h('p', { class: 'small muted' }, `${plural(alive, 'participant')} alive across the cut, ${plural(net.links.length, 'face')} crossing it, ${plural(carrying.length, 'carrying', 'carrying')} a relation. `,
          net.admissible ? 'Every defect vanishes: around each participant the spins cancel.' : `${plural(defective.length, 'participant carries', 'participants carry')} a defect, the sum (⊕) of the spins on its links.`),
        ring(net, nm),
        carrying.length ? h('ul', { class: 'relations' }, carrying.slice(0, 30).flatMap((l) => l.spin.map((x) => st.atoms[x]).filter(isRelation).map((x) => h('li', {}, relationWords(x, nm(l.a), nm(l.b), st))))) : null,
        defective.length ? h('details', { class: 'defects' }, h('summary', { class: 'small' }, `The defects (${defective.length})`),
          defective.map((n) => h('div', { class: 'small' }, h('strong', {}, label(nm(n.participant), st)), ': ', n.defect.map((x) => st.atoms[x]).join(', ')))) : null);
    }
    return [card, encodes, after];
  }

  // The network just after the chosen event, as a round with no head: the participants alive on a ring, each face crossing the cut a
  // chord, pink where it carries a relation; a participant with a defect ringed.
  function ring(net, nm) {
    const n = net.nodes.length;
    if (!n) return null;
    const R = 82, C = 200, CY = 122;
    const angle = (k) => -Math.PI / 2 + (2 * Math.PI * k) / n;
    const at = new Map(net.nodes.map((node, k) => [node.participant, { x: C + R * Math.cos(angle(k)), y: CY + R * Math.sin(angle(k)), a: angle(k) }]));
    return h('svg', { class: 'network', width: 2 * C, height: 2 * CY, viewBox: `0 0 ${2 * C} ${2 * CY}`, role: 'img', 'aria-label': 'the spin network just after the event' },
      net.links.map((l) => {
        const p = at.get(l.a), q = at.get(l.b);
        const rel = l.spin.some((x) => isRelation(st.atoms[x]));
        return h('path', { d: `M${p.x},${p.y} Q${C},${CY} ${q.x},${q.y}`, class: `chord${rel ? ' relation' : ''}` }, h('title', {}, `${label(nm(l.a), st)} — ${label(nm(l.b), st)}: ${l.spin.map((x) => st.atoms[x]).join(', ')}`));
      }),
      net.nodes.map((node) => {
        const p = at.get(node.participant), kind = st.participants[node.participant].kind;
        return h('g', {},
          node.defect.length ? h('circle', { cx: p.x, cy: p.y, r: 10, class: 'defect' }) : null,
          h('circle', { cx: p.x, cy: p.y, r: kind === 'group' || kind === 'community' ? 6.5 : 4.5, class: `node ${kind === 'community' ? 'group' : kind}` }),
          // Only a node straight above or below the centre is labelled on its middle; its neighbours lean away, so two names never meet.
          h('text', { x: p.x + 16 * Math.cos(p.a), y: p.y + 16 * Math.sin(p.a) + 4, 'text-anchor': Math.abs(Math.cos(p.a)) < 0.1 ? 'middle' : Math.cos(p.a) > 0 ? 'start' : 'end',
            class: `label ${kind === 'community' ? 'group' : kind}` }, (() => { const t = label(nm(node.participant), st); return t.length > 16 ? t.slice(0, 15) + '…' : t; })()),
          h('title', {}, `${label(nm(node.participant), st)}${node.defect.length ? `: a defect of ${plural(node.defect.length, 'atom')}` : ''}`));
      }));
  }

  // ---- the list of events, newest first ----
  function listing() {
    const groups = data.groups || [];
    const rows = data.events.filter((e) => (!only || e.group === only) && sources.has(e.source)).slice().reverse();
    return h('div', {},
      h('div', { class: 'row', style: 'margin:22px 0 10px;gap:16px;flex-wrap:wrap' },
        h('h2', { class: 'record-h2' }, 'Every event'),
        h('label', { class: 'field', style: 'grid-auto-flow:column;align-items:center;gap:10px' }, h('span', {}, 'In'),
          h('select', { onchange: (ev) => { only = ev.target.value; draw(); } }, h('option', { value: '' }, 'every group'), groups.map((g) => h('option', { value: g, selected: g === only }, label(g, data))))),
        Object.entries(SOURCE).map(([s, [, word]]) => h('label', { class: 'small', style: 'display:inline-flex;gap:6px;align-items:center' },
          h('input', { type: 'checkbox', checked: sources.has(s), onchange: (ev) => { if (ev.target.checked) sources.add(s); else sources.delete(s); draw(); } }), word,
          h('span', { class: 'faint' }, ` (${(data.counts || {})[s] || 0})`))),
        h('span', { class: 'small muted' }, plural(rows.length, 'event'))),
      rows.length ? h('div', { class: 'card' }, rows.slice(0, 400).map((e) => {
        const [tone, word] = SOURCE[e.source] || ['plain', e.source];
        return h('div', { class: `notice record-row${e.index === chosen ? ' is-chosen' : ''}`, tabindex: 0, role: 'button', onclick: () => choose(e.index),
          onkeydown: (ev) => { if (ev.key === 'Enter') choose(e.index); } },
          h('time', { datetime: e.when }, when(e.when) || `round ${e.turn}`),
          h('span', { class: 'where' }, h('a', { href: href('g', e.group), onclick: (ev) => ev.stopPropagation() }, label(e.group, data))),
          h('span', {}, mark(tone, word), ' ', cap(e.text || e.kind), ' ', e.seal ? h('span', { class: 'mono faint', title: `seal ${e.seal}` }, short(e.seal, 8)) : null));
      })) : h('p', { class: 'none' }, 'No events here.'));
  }

  function draw() {
    const shownCount = data.size;   // the size of the reader's view; data.withheld more stand in the whole record
    fill(root,
      h('div', { class: 'lede compact' },
        h('h1', {}, 'The ', h('em', {}, 'record')),
        h('p', {}, `Every event at this place in one sealed order, and the spacetime it makes: a worldline for each participant, a face for each pair between one meeting and the next, its spin telling what the meeting was and the relation it left. You read ${data.view || 'the record'}.`),
        h('p', { class: 'small' }, h('span', {}, plural(shownCount, 'event')),
          data.withheld ? h('span', { class: 'faint' }, ` (${data.withheld} withheld from this view)`) : null,
          ` · ${plural(st.participants.length, 'participant')} · ${plural(st.faces.length, 'face')} · χ = ${st.euler} · a code of ${plural(st.atoms.length, 'atom')} · head `,
          h('span', { class: 'mono seal', title: data.head }, short(data.head, 12)),
          data.verified ? h('span', { class: 'faint' }, ' · verified') : null)),
      h('div', { class: 'record-grid' }, h('div', { class: 'card flush' }, drawing()), h('div', { class: 'record-aside' }, aside())),
      listing());
    const scroller = root.querySelector('.spacetime-scroll');
    const row = root.querySelector('.event.is-chosen');
    if (scroller && row) {
      const box = row.getBBox ? row.getBBox() : null;
      if (box && (box.y < scroller.scrollTop || box.y > scroller.scrollTop + scroller.clientHeight - 40)) scroller.scrollTop = Math.max(0, box.y - 120);
    }
  }
  draw();
  return {
    title: 'The Record',
    refresh: async () => {
      if (!root.isConnected) return;
      const atLast = chosen === last();
      data = await api.get('events', { as, limit: 4000 });
      byIndex = new Map(data.events.map((e) => [e.index, e]));
      if (atLast) chosen = last();
      st = await api.get('spacetime', { as, after: chosen >= 0 ? chosen : undefined });
      draw();
    },
  };
}

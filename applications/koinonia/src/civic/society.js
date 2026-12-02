// The society at a node, drawn as nested rounds: a group is a round, the groups formed within it are rounds inside it, and whoever holds
// a position in it sits on its rim. One zooms from the whole to an individual; a round chosen opens beside the drawing, with what one may
// do there. The same forest is listed beneath as a table.

import { S, href, go } from './app.js';
import { h, clear, plural, who, mark, partyKind, cap, fill, put } from './ui.js';

const R = 500;

// ---- the forest and its layout ---------------------------------------------------------------------------------------------------
function forest(society) {
  const nodes = new Map();
  for (const g of society.groups) nodes.set(g.name, { ...g, children: [] });
  const roots = [];
  for (const n of nodes.values()) {
    if (n.within && nodes.has(n.within)) nodes.get(n.within).children.push(n);
    else roots.push(n);
  }
  const weigh = (n) => { n.weight = 1 + 0.5 * (n.members || []).length + n.children.reduce((a, c) => a + weigh(c), 0); return n.weight; };
  roots.forEach(weigh);
  return { nodes, roots };
}

// Rounds packed inside a round: begun on a ring, pushed apart where they overlap, drawn to the centre, kept inside; shrunk until they fit.
function pack(node, x, y, r, depth = 0) {
  Object.assign(node, { x, y, r, depth });
  const kids = node.children;
  if (!kids.length) return;
  const inner = r * 0.8;
  const w = kids.map((k) => Math.sqrt(k.weight));
  let scale = inner * Math.sqrt(0.46 / w.reduce((a, v) => a + v * v, 0));
  if (kids.length === 1) scale = Math.min(scale, (inner * 0.6) / w[0]);
  const at = kids.map((k, i) => {
    const a = -Math.PI / 2 + (2 * Math.PI * i) / kids.length + 0.35;
    const d = kids.length === 1 ? 0 : inner * 0.5;
    return { x: d * Math.cos(a), y: d * Math.sin(a) + (kids.length === 1 ? inner * 0.14 : 0) };
  });
  for (let attempt = 0; attempt < 16; attempt++) {
    const rs = w.map((v) => v * scale);
    let worst = 0;
    for (let it = 0; it < 240; it++) {
      worst = 0;
      for (let i = 0; i < kids.length; i++) {
        for (let j = i + 1; j < kids.length; j++) {
          const dx = at[j].x - at[i].x, dy = at[j].y - at[i].y, d = Math.hypot(dx, dy) || 0.01;
          const over = rs[i] + rs[j] + inner * 0.05 - d;
          if (over > 0) {
            worst = Math.max(worst, over);
            const ux = dx / d, uy = dy / d;
            at[i].x -= ux * over * 0.5; at[i].y -= uy * over * 0.5; at[j].x += ux * over * 0.5; at[j].y += uy * over * 0.5;
          }
        }
      }
      for (let i = 0; i < kids.length; i++) {
        at[i].x *= 0.995; at[i].y = at[i].y * 0.995 + inner * 0.0006;
        const d = Math.hypot(at[i].x, at[i].y), most = inner - rs[i];
        if (d > most && d > 0) { at[i].x *= most / d; at[i].y *= most / d; }
      }
    }
    if (worst < inner * 0.012 || attempt === 15) { kids.forEach((k, i) => pack(k, x + at[i].x, y + at[i].y + r * 0.04, rs[i], depth + 1)); return; }
    scale *= 0.92;
  }
}

function place(roots) {
  const main = roots.find((n) => n.root) || roots[0];
  const others = roots.filter((n) => n !== main);
  if (main) pack(main, 0, 0, R);
  const homes = others.filter((n) => n.home), apart = others.filter((n) => !n.home);
  const ring = (list, from, to) => list.forEach((n, i) => {
    const r = Math.min(150, 54 + 16 * Math.sqrt(n.weight));
    const a = list.length === 1 ? (from + to) / 2 : from + ((to - from) * i) / (list.length - 1);
    pack(n, (R + r + 46) * Math.cos(a), (R + r + 46) * Math.sin(a), r);
  });
  ring(homes, Math.PI * 0.08, Math.PI * 0.42);
  ring(apart, Math.PI * 0.6, Math.PI * 0.95);
  return main;
}

// ---- the drawing ------------------------------------------------------------------------------------------------------------------
const arc = (x, y, r) => `M ${x - r} ${y} A ${r} ${r} 0 0 1 ${x + r} ${y}`;
const all = (roots) => { const out = []; const walk = (n) => { out.push(n); n.children.forEach(walk); }; roots.forEach(walk); return out; };

export async function show(root) {
  let chosen = null, box = null, raf = 0, tree = null, svg = null, tip = null, aside = null;

  function bounds(n) {
    const everything = all(tree.roots);
    if (!n) {
      const x0 = Math.min(...everything.map((m) => m.x - m.r)), x1 = Math.max(...everything.map((m) => m.x + m.r));
      const y0 = Math.min(...everything.map((m) => m.y - m.r)), y1 = Math.max(...everything.map((m) => m.y + m.r));
      return [x0 - 40, y0 - 40, x1 - x0 + 80, y1 - y0 + 80];
    }
    return [n.x - n.r * 1.14, n.y - n.r * 1.14, n.r * 2.28, n.r * 2.28];
  }
  function fit([x, y, w, hh]) {  // widened or heightened to the drawing's own proportions, so that nothing is cut
    const rect = svg.getBoundingClientRect(), want = (rect.width || 900) / (rect.height || 640);
    if (w / hh < want) { const nw = hh * want; x -= (nw - w) / 2; w = nw; } else { const nh = w / want; y -= (nh - hh) / 2; hh = nh; }
    return [x, y, w, hh];
  }
  function zoom(n, instantly) {
    const to = fit(bounds(n)), from = box || to;
    cancelAnimationFrame(raf);
    const t0 = performance.now(), ms = instantly || matchMedia('(prefers-reduced-motion: reduce)').matches ? 0 : 520;
    const step = (now) => {
      const k = ms ? Math.min(1, (now - t0) / ms) : 1, e = 1 - (1 - k) ** 3;
      box = from.map((v, i) => v + (to[i] - v) * e);
      svg.setAttribute('viewBox', box.map((v) => v.toFixed(2)).join(' '));
      labels();
      if (k < 1) raf = requestAnimationFrame(step);
    };
    raf = requestAnimationFrame(step);
  }
  function labels() {  // a name is drawn where its round is large enough on the screen to carry it
    const rect = svg.getBoundingClientRect(), scale = (rect.width || 900) / box[2];
    for (const g of svg.querySelectorAll('.round')) {
      const px = Number(g.dataset.r) * scale;
      const name = g.querySelector(':scope > .name'), sub = g.querySelector(':scope > .sub');
      if (name) name.style.display = px > 34 ? '' : 'none';
      if (sub) sub.style.display = px > 78 ? '' : 'none';
      for (const s of g.querySelectorAll(':scope > .seatmark')) s.style.display = px > 20 ? '' : 'none';
    }
  }

  function seatMark(n, m, i, count) {
    const p = S.parties[m.party] || {}, kind = partyKind(p.kind);
    const size = Math.max(2.6, Math.min(9.5, n.r * 0.052));
    const span = Math.min(Math.PI * 1.15, (count - 1) * ((size * 2.9) / n.r));
    const a = Math.PI / 2 + (count === 1 ? 0 : -span / 2 + (span * i) / (count - 1));
    const x = n.x + n.r * Math.cos(a), y = n.y + n.r * Math.sin(a);
    const attrs = { class: `seatmark ${kind}${m.party === S.me ? ' me' : ''}`, dataset: { party: m.party, group: n.name, position: m.position } };
    const el = kind === 'operative' ? h('rect', { ...attrs, x: x - size * 0.8, y: y - size * 0.8, width: size * 1.6, height: size * 1.6, transform: `rotate(45 ${x} ${y})` })
      : kind === 'organisation' ? h('rect', { ...attrs, x: x - size * 0.85, y: y - size * 0.85, width: size * 1.7, height: size * 1.7 })
      : h('circle', { ...attrs, cx: x, cy: y, r: kind === 'group' ? size * 0.8 : size });
    el.addEventListener('mouseenter', (e) => hover(e, m, n));
    el.addEventListener('mouseleave', unhover);
    return el;
  }
  function hover(e, m, n) {
    const p = S.parties[m.party] || {};
    const rect = e.target.getBoundingClientRect(), frame = svg.parentElement.getBoundingClientRect();
    tip.textContent = `${p.label || m.party} · ${m.position}${p.kind === 'operative' ? ' · an agent' : ''}`;
    tip.style.left = `${rect.left + rect.width / 2 - frame.left}px`; tip.style.top = `${rect.top - frame.top}px`; tip.hidden = false;
    const same = [...svg.querySelectorAll('.seatmark')].filter((s) => s.dataset.party === m.party);
    for (const s of svg.querySelectorAll('.seatmark')) s.classList.toggle('dim', s.dataset.party !== m.party);
    const threads = svg.querySelector('.threads');
    clear(threads);
    const centre = (s) => { const b = s.getBBox(); return [b.x + b.width / 2, b.y + b.height / 2]; };
    for (let i = 1; i < same.length; i++) {
      const [x1, y1] = centre(same[0]), [x2, y2] = centre(same[i]);
      put(threads, h('path', { class: 'thread', d: `M ${x1} ${y1} Q ${(x1 + x2) / 2} ${(y1 + y2) / 2 - Math.hypot(x2 - x1, y2 - y1) * 0.18} ${x2} ${y2}` }));
    }
  }
  function unhover() { tip.hidden = true; for (const s of svg.querySelectorAll('.seatmark')) s.classList.remove('dim'); clear(svg.querySelector('.threads')); }

  function round(n) {
    const open = (n.petitions || 0) + (n.bills || 0) + (n.stalls || 0);
    const id = `arc-${[...n.name].map((c) => c.charCodeAt(0).toString(36)).join('')}`;
    const g = h('g', { class: `round${n.status === 'ended' ? ' ended' : ''}${n.home ? ' home' : ''}${chosen === n.name ? ' focus' : ''}`, dataset: { name: n.name, depth: String(Math.min(4, n.depth)), r: String(n.r) },
      tabindex: 0, role: 'button', 'aria-label': `${n.label || n.name}, ${n.kind}${n.within ? `, formed within ${n.within}` : ''}` },
      h('circle', { class: 'rim', cx: n.x, cy: n.y, r: n.r }),
      h('defs', {}, h('path', { id, d: arc(n.x, n.y, n.r * 0.86) }), h('path', { id: `${id}-k`, d: arc(n.x, n.y, n.r * 0.73) })),
      h('text', { class: 'name', 'font-size': Math.max(6, n.r * 0.115), 'text-anchor': 'middle' }, h('textPath', { href: `#${id}`, startOffset: '50%' }, n.label || n.name)),
      h('text', { class: 'sub', 'font-size': Math.max(5, n.r * 0.075), 'text-anchor': 'middle' }, h('textPath', { href: `#${id}-k`, startOffset: '50%' }, n.kind + (n.status === 'ended' ? ' · ended' : ''))),
      open ? h('circle', { class: 'pin', cx: n.x + n.r * 0.707, cy: n.y - n.r * 0.707, r: Math.max(2.4, Math.min(9, n.r * 0.03)) }, h('title', {}, 'Something is open here: a petition, a bill or a stall')) : null,
      n.children.map(round),
      (n.members || []).map((m, i, list) => seatMark(n, m, i, list.length)));
    const choose = (e) => { e.stopPropagation(); if (chosen === n.name && e.detail === 2) go(href('g', n.name)); else select(n.name); };
    g.addEventListener('click', choose);
    g.addEventListener('keydown', (e) => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); if (chosen === n.name) go(href('g', n.name)); else select(n.name); } });
    return g;
  }

  function select(name) {
    chosen = name;
    for (const g of svg.querySelectorAll('.round')) g.classList.toggle('focus', g.dataset.name === name);
    zoom(name ? tree.nodes.get(name) : null);
    card();
  }

  // ---- what stands beside the drawing ----
  function card() {
    clear(aside);
    const so = S.society;
    if (!chosen) {
      const persons = so.parties.filter((p) => p.kind === 'person').length, agents = so.parties.filter((p) => p.kind === 'operative').length;
      put(aside, h('div', { class: 'card' },
        h('div', { class: 'caps' }, 'The society'),
        h('h2', {}, `Everything formed at ${so.root}`),
        h('p', { class: 'purpose' }, 'Choose a round to look into it. A round within a round is a group formed within a group; a mark on a rim is someone who holds a position there.'),
        h('div', { class: 'counts' },
          h('div', {}, h('b', {}, String(so.groups.filter((g) => !g.home).length)), h('span', {}, 'groups')),
          h('div', {}, h('b', {}, String(persons)), h('span', {}, 'persons')),
          h('div', {}, h('b', {}, String(agents)), h('span', {}, 'agents'))),
        h('div', { class: 'row', style: 'margin-top:14px' }, h('a', { class: 'button', href: '#/found' }, 'Found a group'), h('a', { class: 'button quiet', href: href('g', so.root) }, `Enter ${so.root}`))));
      if (so.derivation.length) {
        put(aside, h('div', { class: 'card' }, h('div', { class: 'caps' }, 'How it came to be'),
          h('p', { class: 'small muted', style: 'margin:4px 0 10px' }, 'Each group was formed within another by its founders, as the upstream group’s rules allow: one step a group, the root first.'),
          h('div', { class: 'derivation' }, so.derivation.map((d) => h('code', {}, d)))));
      }
      if (so.faults.length) put(aside, h('div', { class: 'card' }, h('div', { class: 'caps' }, 'What does not verify'), so.faults.map((f) => h('p', { class: 'small' }, mark('fails', 'unverified'), ' ', f))));
      if ((so.notes || []).length) put(aside, h('div', { class: 'card' }, h('div', { class: 'caps' }, 'What the node could not do'), so.notes.slice(-4).map((n) => h('p', { class: 'small muted' }, `${n.group}, ${n.about}: ${n.why}`))));
      return;
    }
    const n = tree.nodes.get(chosen);
    const mine = (n.members || []).filter((m) => m.party === S.me).map((m) => m.position);
    put(aside, h('div', { class: 'card' },
      h('div', { class: 'crumbs' }, (n.lineage || []).map((l) => [h('a', { href: '#/', onclick: (e) => { e.preventDefault(); select(l); } }, l), h('span', { class: 'sep' }, '›')])),
      h('div', { class: 'caps' }, n.root ? 'the place itself' : n.home ? 'a household' : `a ${n.kind}`),
      h('h2', {}, n.label || n.name),
      n.purpose ? h('p', { class: 'purpose' }, n.purpose) : null,
      h('div', { class: 'row', style: 'margin-top:10px' },
        n.status === 'ended' ? mark('closed', 'ended') : mark('holds', 'standing'),
        n.within ? (n.verified ? mark('holds', 'birth verified') : mark('fails', 'birth not verified')) : null,
        mine.length ? mark('open', `you: ${mine.join(', ')}`) : null,
        n.stalls ? mark('awaits', plural(n.stalls, 'stall')) : null),
      h('div', { class: 'counts' },
        h('div', {}, h('b', {}, String((n.members || []).length)), h('span', {}, 'seats held')),
        h('div', {}, h('b', {}, String(n.petitions || 0)), h('span', {}, 'petitions')),
        h('div', {}, h('b', {}, String(n.bills || 0)), h('span', {}, 'bills'))),
      n.hosted === false ? h('p', { class: 'small muted', style: 'margin-top:10px' }, 'Its own record is not kept at this node; it is known from the register of the group it was formed within.') :
        h('div', { class: 'row', style: 'margin-top:14px' },
          h('a', { class: 'button', href: href('g', n.name) }, 'Enter the hall'),
          n.home ? null : h('a', { class: 'button quiet', href: `#/found?in=${encodeURIComponent(n.name)}` }, 'Form a group within'))));
    if ((n.members || []).length) {
      put(aside, h('div', { class: 'card' }, h('div', { class: 'caps' }, 'Who sits here'),
        h('ul', { class: 'stack', style: 'gap:6px;margin-top:8px' }, n.members.map((m) => h('li', { class: 'small' }, who(m.party, S.parties, S.me), h('span', { class: 'muted' }, ` · ${m.position}`))))));
    }
    if (n.children.length) {
      put(aside, h('div', { class: 'card' }, h('div', { class: 'caps' }, 'Formed within it'),
        h('ul', { class: 'stack', style: 'gap:6px;margin-top:8px' }, n.children.map((c) => h('li', { class: 'small' }, h('a', { href: '#/', onclick: (e) => { e.preventDefault(); select(c.name); } }, c.label || c.name), h('span', { class: 'muted' }, ` · ${c.kind}`))))));
    }
  }

  function table() {
    const rows = all(tree.roots);
    return h('div', { class: 'card', style: 'margin-top:18px' },
      h('div', { class: 'caps' }, 'Every group'),
      h('table', { class: 'plain', style: 'margin-top:8px' },
        h('thead', {}, h('tr', {}, ['Group', 'Kind', 'Formed within', 'Seats held', 'Open', 'Standing'].map((t) => h('th', {}, t)))),
        h('tbody', {}, rows.map((n) => h('tr', {},
          h('td', { style: `padding-left:${n.depth * 18}px` }, n.hosted === false ? (n.label || n.name) : h('a', { href: href('g', n.name) }, n.label || n.name)),
          h('td', { class: 'kind' }, n.kind),
          h('td', {}, n.within || h('span', { class: 'faint' }, n.root ? 'the root' : 'no other')),
          h('td', {}, String((n.members || []).length)),
          h('td', {}, [n.petitions ? plural(n.petitions, 'petition') : '', n.bills ? plural(n.bills, 'bill') : '', n.stalls ? plural(n.stalls, 'stall') : ''].filter(Boolean).join(', ') || h('span', { class: 'faint' }, 'nothing')),
          h('td', {}, n.status === 'ended' ? mark('closed', 'ended') : n.within ? (n.verified ? mark('holds', 'verified') : mark('fails', 'unverified')) : mark('plain', 'standing')))))));
  }

  function draw() {
    tree = forest(S.society);
    place(tree.roots);
    if (chosen && !tree.nodes.has(chosen)) chosen = null;
    svg = h('svg', { role: 'img', 'aria-label': `The groups at ${S.society.root}, each drawn as a round within the round it was formed within` },
      h('g', { class: 'rounds' }, tree.roots.map(round)), h('g', { class: 'threads' }));
    svg.addEventListener('click', () => { const n = chosen && tree.nodes.get(chosen); select(n && n.within && tree.nodes.has(n.within) ? n.within : null); });
    tip = h('div', { class: 'tip', hidden: true });
    aside = h('div', { class: 'aside' });
    fill(root, 
      h('div', { class: 'lede compact' },
        h('h1', {}, 'A society of ', h('em', {}, 'groups within groups')),
        h('p', {}, `Persons and agents form groups at ${S.society.root}; groups form groups within themselves, each under the rules of the group it is formed in, down to the individual.`)),
      h('div', { class: 'society' },
        h('div', {},
          h('div', { class: 'map' }, svg, tip,
            h('div', { class: 'tools' }, h('button', { class: 'button plain small', type: 'button', onclick: () => select(null) }, 'The whole society'))),
          h('div', { class: 'legend', 'aria-hidden': 'true' }, h('span', {}, h('i', { class: 'person' }), 'a person'), h('span', {}, h('i', { class: 'operative' }), 'an agent'),
            h('span', {}, h('i', { class: 'organisation' }), 'an organisation'), h('span', {}, h('i', { class: 'group' }), 'a group as a member'), h('span', {}, h('i', { class: 'pinmark' }), 'something is open'),
            h('span', {}, h('i', { class: 'homemark' }), 'a household'))),
        aside),
      table());
    box = null;
    zoom(chosen ? tree.nodes.get(chosen) : null, true);
    card();
  }
  draw();
  const again = () => { if (!root.isConnected) { window.removeEventListener('resize', again); return; } zoom(chosen ? tree.nodes.get(chosen) : null, true); };
  window.addEventListener('resize', again);
  return { title: cap(S.society.root), refresh: async () => { if (!root.isConnected) { window.removeEventListener('resize', again); return; } draw(); } };
}

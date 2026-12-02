// The gazette: public notices across the groups at the node, newest first, each told in words with the group it happened in and the
// seal of the act that made it so.

import * as api from './api.js';
import { S, href } from './app.js';
import { h, when, short, plural, fill } from './ui.js';

export async function show(root) {
  let data = await api.get('gazette', { limit: 240 });
  let only = '';

  function draw() {
    const groups = [...new Set(data.notices.map((n) => n.group))].sort();
    const shown = data.notices.filter((n) => !only || n.group === only);
    fill(root, 
      h('div', { class: 'lede' },
        h('h1', {}, 'The ', h('em', {}, 'gazette')),
        h('p', {}, 'Foundings, petitions and their decisions, bills and their adoption, arrivals and departures: what each group did in public, in the order it was done.')),
      h('div', { class: 'row', style: 'margin-bottom:14px' },
        h('label', { class: 'field', style: 'grid-auto-flow:column;align-items:center;gap:10px' }, h('span', {}, 'Show'),
          h('select', { onchange: (e) => { only = e.target.value; draw(); } }, h('option', { value: '' }, 'every group'), groups.map((g) => h('option', { value: g, selected: g === only }, S.parties[g]?.label || g)))),
        h('span', { class: 'small muted' }, `${plural(shown.length, 'notice')}${data.count > data.notices.length ? ` of ${data.count}` : ''}`)),
      shown.length ? h('div', { class: 'card' }, shown.map((n) => h('div', { class: 'notice' },
        h('time', { datetime: n.when }, when(n.when) || `round ${n.turn}`),
        h('span', { class: 'where' }, h('a', { href: href('g', n.group) }, S.parties[n.group]?.label || n.group)),
        h('span', {}, n.text.charAt(0).toUpperCase() + n.text.slice(1) + (/[.!?]$/.test(n.text) ? '' : '.'), ' ', h('span', { class: 'mono faint', title: `seal ${n.seal}, act ${n.n} of its record` }, short(n.seal, 8))))))
        : h('div', { class: 'empty' }, h('strong', {}, 'Nothing has been done in public yet.')));
  }
  draw();
  return { title: 'The Gazette', refresh: async () => { if (!root.isConnected) return; data = await api.get('gazette', { limit: 240 }); draw(); } };
}

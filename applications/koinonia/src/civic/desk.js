// The desk: what awaits the person who sits here, across every group that knows them, read from the groups' own records. Each matter
// says which group asks, what it asks, and carries the act that answers it.

import { S, href } from './app.js';
import { h, plural, who, mark, fill } from './ui.js';
import { workRow } from './actions.js';

export async function show(root) {
  function draw() {
    const d = S.desk || { groups: [], count: 0, agents: [] };
    const busy = d.groups.filter((g) => g.work.length), quiet = d.groups.filter((g) => !g.work.length);
    fill(root, 
      h('div', { class: 'lede' },
        h('h1', {}, d.count ? [h('em', {}, plural(d.count, 'matter')), ` ${d.count === 1 ? 'awaits' : 'await'} you`] : ['Nothing awaits you ', h('em', {}, 'now')]),
        h('p', {}, 'Consents asked of you, bills that await your vote, petitions you decide, offices you may fill: each read from the record of the group that asks, and answered by an act put to that group’s rules.')),
      h('div', { class: 'split' },
        h('div', { class: 'stack' },
          busy.length ? busy.map((g) => h('div', { class: 'card' },
            h('div', { class: 'row', style: 'justify-content:space-between' },
              h('h3', {}, h('a', { href: href('g', g.group), style: 'text-decoration:none' }, g.label), ' ', h('span', { class: 'kind small' }, `a ${g.kind}`)),
              h('span', { class: 'small muted' }, g.positions.length ? `you: ${g.positions.join(', ')}` : 'you hold no position')),
            g.acting.length ? h('p', { class: 'small', style: 'margin-top:6px' }, mark('awaits', 'acting'), ` You act in ${g.acting.join(', ')} while it is vacant.`) : null,
            g.work.map((w) => workRow(g.group, w))))
            : h('div', { class: 'empty' }, h('strong', {}, 'Your desk is clear.'), 'When a group asks something of you, it appears here with what to do about it.',
              h('div', { class: 'row', style: 'justify-content:center;margin-top:12px' }, h('a', { class: 'button quiet', href: '#/' }, 'Look over the society'), h('a', { class: 'button', href: '#/found' }, 'Found a group')))),
        h('div', { class: 'stack' },
          h('div', { class: 'card' }, h('div', { class: 'caps' }, 'Where you sit'),
            d.groups.length ? h('ul', { class: 'stack', style: 'gap:8px;margin-top:8px' }, [...busy, ...quiet].map((g) => h('li', { class: 'small' },
              h('a', { href: href('g', g.group) }, g.label), h('span', { class: 'muted' }, ` · ${g.positions.join(', ') || 'known, no position'}`)))) : h('p', { class: 'small muted', style: 'margin-top:6px' }, 'You hold no position anywhere yet.')),
          h('div', { class: 'card' }, h('div', { class: 'caps' }, 'Your agents'),
            (d.agents || []).length ? h('ul', { class: 'stack', style: 'gap:8px;margin-top:8px' }, d.agents.map((a) => h('li', { class: 'small' }, who(a.id, S.parties, S.me),
              h('span', { class: 'muted' }, ` · ${a.provider || 'provider unstated'} · known in ${(a['known in'] || []).join(', ')}`))))
              : h('p', { class: 'small muted', style: 'margin-top:6px' }, 'You answer for no agent here.'),
            h('p', { class: 'small', style: 'margin-top:10px' }, h('a', { href: '#/home' }, 'Your household'), h('span', { class: 'muted' }, ': agents, passports, mandates.'))))));
  }
  draw();
  return { title: 'Your Desk', refresh: async () => { if (root.isConnected) draw(); } };
}

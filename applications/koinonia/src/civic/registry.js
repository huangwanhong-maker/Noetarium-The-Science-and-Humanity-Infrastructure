// The registry office: every petition to form a group that is open at the node, with its examination and who decides it; the
// registers, group by group; and, for the person who keeps the place, the seats at this computer and the clock of rounds.

import * as api from './api.js';
import { S, href, changed } from './app.js';
import { h, plural, who, mark, list, toast, when, fill } from './ui.js';
import { petitionDialog, workButtons } from './actions.js';

export async function show(root) {
  let data = await api.get('registry', { as: S.me });

  function petition(g, p) {
    const ex = p.examination;
    return h('div', { class: 'bill' },
      h('h4', {}, p.name, ' ', h('span', { class: 'kind small' }, `a ${p.kind}`), ' ', h('span', { class: 'muted small' }, 'within '), h('a', { class: 'small', href: href('g', g.group) }, g.label)),
      h('div', { class: 'meta' }, mark(p.status === 'review' ? 'awaits' : 'open', p.status === 'review' ? 'under review' : p.status), h('span', {}, 'by ', who(p.author, S.parties, S.me)),
        h('span', {}, p['decided by'] === 'rule' ? 'decided by the record itself' : `decided by “${p['decided by']}”`),
        p.due !== null && p.due !== undefined ? h('span', {}, `due by round ${p.due} (now ${g.turn})`) : null, p.overdue ? mark('fails', 'overdue') : null,
        ex ? (ex.passes ? (ex.complete ? mark('holds', 'examination passes') : mark('awaits', `awaits ${list(ex.awaiting.map((a) => S.parties[a]?.label || a))}`)) : mark('fails', plural(ex.findings.length, 'finding'))) : null),
      ex && ex.findings.length ? h('ul', { class: 'findings' }, ex.findings.map((f) => h('li', { class: 'fails' }, h('span', {}, f)))) : null,
      h('div', { class: 'row' }, p.asked ? [mark('open', 'asked of you'), workButtons(g.group, p.asked)] : h('button', { class: 'button small quiet', type: 'button', onclick: () => petitionDialog(g.group, p.id) }, 'Read it')));
  }

  function draw() {
    const open = data.groups.flatMap((g) => g.petitions.map((p) => [g, p]));
    const yours = open.filter(([, p]) => p.asked), others = open.filter(([, p]) => !p.asked);
    const registers = data.groups.filter((g) => g.register.length || g.closed.length);
    fill(root, 
      h('div', { class: 'lede' },
        h('h1', {}, 'The ', h('em', {}, 'registry'), ' office'),
        h('p', {}, 'A group is formed within another by a petition: a whole draft charter and its first holders, examined by the upstream group’s own record against the rule of its kind, and decided by that record, by an office or by a body. What is admitted here the node founds.')),
      h('div', { class: 'split' },
        h('div', { class: 'stack' },
          h('div', {}, h('div', { class: 'caps' }, `Asked of you · ${yours.length}`),
            yours.length ? h('div', { class: 'stack', style: 'margin-top:8px' }, yours.map(([g, p]) => petition(g, p)))
              : h('div', { class: 'empty', style: 'margin-top:8px' }, h('strong', {}, 'No petition awaits you.'), 'A petition comes to you when your consent is asked, or when you hold the office or sit on the body that decides it.')),
          others.length ? h('div', {}, h('div', { class: 'caps' }, `Other petitions open · ${others.length}`), h('div', { class: 'stack', style: 'margin-top:8px' }, others.map(([g, p]) => petition(g, p)))) : null,
          registers.map((g) => h('div', { class: 'card' },
            h('div', { class: 'row', style: 'justify-content:space-between' }, h('h3', {}, 'The register of ', h('a', { href: href('g', g.group), style: 'text-decoration:none' }, g.label)),
              h('span', { class: 'small muted' }, g.registrar ? ['kept by the ', g.registrar, g['kept by'].length ? [': ', g['kept by'].map((x, i) => [i ? ', ' : '', who(x, S.parties, S.me)])] : ' (vacant)'] : 'no registrar')),
            g.register.length ? h('table', { class: 'plain', style: 'margin-top:8px' }, h('thead', {}, h('tr', {}, ['Group', 'Kind', 'Admitted', 'Standing'].map((t) => h('th', {}, t)))),
              h('tbody', {}, g.register.map((x) => h('tr', {},
                h('td', {}, S.society.groups.some((y) => y.name === x.name && y.hosted !== false) ? h('a', { href: href('g', x.name) }, x.name) : x.name), h('td', { class: 'kind' }, x.kind),
                h('td', {}, `round ${x.turn}, by ${x.by === 'rule' ? 'rule' : x.by === 'office' ? 'its registrar' : x.by === 'decision' ? 'the body’s count' : x.by}`),
                h('td', {}, x.status === 'founded' ? mark('holds', 'founded') : x.status === 'ended' ? mark('closed', 'ended') : mark('awaits', 'admitted, not yet founded')))))) : null,
            g.closed.length ? h('p', { class: 'small muted', style: 'margin-top:10px' }, 'Lately closed: ', g.closed.map((c, i) => [i ? '; ' : '', `${c.name} (${c.status})`])) : null))),
        h('div', { class: 'stack' },
          data['you keep the place'] ? keeper() : h('div', { class: 'card' }, h('div', { class: 'caps' }, 'The place'), h('p', { class: 'small', style: 'margin-top:6px' }, `${S.boot.root} is kept by `, who(data.keeper, S.parties, S.me), ', its registrar.')),
          (data.notes || []).length ? h('div', { class: 'card' }, h('div', { class: 'caps' }, 'What the node could not do'),
            h('ul', { class: 'stack small', style: 'gap:8px;margin-top:8px' }, [...data.notes].reverse().slice(0, 8).map((n) => h('li', {}, h('b', {}, `${n.group}, ${n.about}: `), n.why, h('div', { class: 'faint' }, when(n.at)))))) : null)));
  }

  function keeper() {
    return h('div', { class: 'card stack' }, h('div', { class: 'caps' }, 'You keep the place'),
      h('p', { class: 'small muted' }, `As registrar of ${S.boot.root} you decide the petitions made in it, and you give other people a seat at this computer (use the seat at the top right).`),
      h('hr', { class: 'hair' }),
      h('div', { class: 'caps' }, 'The clock of rounds'),
      h('p', { class: 'small muted' }, 'Terms and waits are counted in rounds. The node advances every group’s round on its own clock; you may advance it by hand.'),
      h('div', { class: 'row' }, h('button', { class: 'button small quiet', type: 'button', onclick: async () => {
        try { await api.post('tick', {}); toast('Every group is one round on.', 'admitted'); await changed(); } catch (error) { toast(error.message, 'refused'); }
      } }, 'Advance every group one round')));
  }

  draw();
  return { title: 'The Registry Office', dirty: () => Boolean(document.querySelector('#layer .scrim')),
    refresh: async () => { if (!root.isConnected) return; data = await api.get('registry', { as: S.me }); draw(); } };
}

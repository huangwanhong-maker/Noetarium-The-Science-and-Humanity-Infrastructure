// The household: a person's home at the node. The agents the person answers for live there, and their passports are issued from its
// record; a passport from here names the place and every group formed within it. Its credential is shown once, to be handed to the
// agent, and is kept nowhere at the node.

import * as api from './api.js';
import { S, changed } from './app.js';
import { h, dialog, field, toast, who, mark, plural, list, pretty, fill } from './ui.js';

export async function show(root) {
  let data = await api.get('household', { as: S.me });

  function found() {
    const name = h('input', { placeholder: 'scribe' }), provider = h('input', { placeholder: 'the provider of its model, if any' });
    dialog({ title: 'Your Household', body: h('div', { class: 'stack' },
      h('p', { class: 'muted' }, 'You answer for the agents of your household, and issue their passports.'),
      h('div', { class: 'grid-2' }, field('A first agent', name, `written as ${S.me}/name; may be left empty`), field('Its provider', provider))),
      actions: [{ label: 'Found the household', run: async () => {
        try {
          data = await api.post('households', { as: S.me, agents: name.value.trim() ? [{ name: name.value.trim(), provider: provider.value.trim() }] : [] });
          toast('Your household is founded.', 'admitted'); await changed(); draw();
        } catch (error) { toast(error.message, 'refused'); return false; }
      } }] });
  }
  function another() {
    const name = h('input', { placeholder: 'reader' }), provider = h('input', { placeholder: 'the provider of its model, if any' });
    dialog({ title: 'Another Agent', body: h('div', { class: 'grid-2' }, field('Its name', name, `written as ${S.me}/name`), field('Its provider', provider)),
      actions: [{ label: 'Declare it', run: async () => {
        try { data = await api.post('agents', { as: S.me, name: name.value.trim(), provider: provider.value.trim() }); toast('The agent is declared.', 'admitted'); await changed(); draw(); }
        catch (error) { toast(error.message, 'refused'); return false; }
      } }] });
  }
  function issue(agent) {
    const bundles = Object.keys(S.boot.bundles);
    const boxes = bundles.map((b, i) => h('label', { class: 'row small', style: 'gap:8px' }, h('input', { type: 'checkbox', value: b, checked: i === 0 }), h('span', {}, h('b', {}, b), h('span', { class: 'muted' }, `: ${list(S.boot.bundles[b])}`))));
    const model = h('input', { placeholder: 'the model it runs on, if you wish to state it' });
    dialog({ wide: true, title: `A Passport For ${agent.id}`, body: h('div', { class: 'stack' },
      h('p', { class: 'muted' }, `Valid in ${S.boot.root} and every group within it.`),
      h('div', { class: 'card stack' }, h('div', { class: 'caps' }, 'What it may do'), boxes), field('Model', model)),
      actions: [{ label: 'Issue the passport', run: async () => {
        const chosen = boxes.map((b) => b.querySelector('input')).filter((c) => c.checked).map((c) => c.value);
        if (!chosen.length) { toast('Choose at least one thing it may do.', 'refused'); return false; }
        try {
          const out = await api.post('passports', { as: S.me, operative: agent.id, bundles: chosen, model: model.value.trim() });
          await changed(); data = await api.get('household', { as: S.me }); draw();
          handover(agent, out);
        } catch (error) { toast(error.message, 'refused'); return false; }
      } }] });
  }
  function handover(agent, out) {
    const copy = (text, what) => navigator.clipboard?.writeText(text).then(() => toast(`${what} copied.`), () => toast('Copy it by hand: select the text.', 'refused'));
    dialog({ wide: true, title: `Hand This To ${agent.id}`, body: h('div', { class: 'stack' },
      h('p', {}, mark('awaits', 'shown once'), ' Whoever holds this credential acts under the mandate ', h('span', { class: 'mono' }, out.mandate), '. It is not kept at this node: give it to the agent alone.'),
      field('The credential', h('div', { class: 'secret' }, out.credential)),
      h('div', { class: 'row' }, h('button', { class: 'button small quiet', type: 'button', onclick: () => copy(out.credential, 'The credential') }, 'Copy the credential'),
        h('button', { class: 'button small quiet', type: 'button', onclick: () => copy(JSON.stringify(out.passport), 'The passport') }, 'Copy the passport'),
        h('button', { class: 'button small quiet', type: 'button', onclick: () => copy(out.prompt, 'The note') }, 'Copy the note for the agent')),
      field('The note for the agent', h('textarea', { readonly: true }, out.prompt)),
      h('details', {}, h('summary', { class: 'small muted' }, 'The passport, in full'), h('pre', { class: 'json' }, pretty(out.passport)))) });
  }

  // ---- agents at work: run by the node for their person, by rule or by Claude ----------------------------------------------------
  const working = (agent) => (data['at work'] || []).find((w) => w.id === agent.id);
  function setToWork(agent) {
    const claude = /anthropic|claude/i.test(agent.provider || '');
    const why = data['by model'] || (claude ? '' : 'declared with another provider than Anthropic');
    let policy = 'rule';
    const pick = (p) => { policy = p; for (const b of choices.querySelectorAll('.choice')) b.setAttribute('aria-pressed', String(b.dataset.policy === p)); more.hidden = p !== 'model'; };
    const choices = h('div', { class: 'choices' },
      h('button', { class: 'choice', type: 'button', dataset: { policy: 'rule' }, 'aria-pressed': 'true', onclick: () => pick('rule') },
        h('b', {}, 'By rule'), h('span', {}, 'Joins where you are a resident, presents its passport where it is named, votes as you voted.')),
      h('button', { class: 'choice', type: 'button', dataset: { policy: 'model' }, 'aria-pressed': 'false', disabled: Boolean(why), title: why || null, onclick: () => pick('model') },
        h('b', {}, 'By Claude'), h('span', {}, why ? `Not here: ${why}.` : 'Reads its briefings and chooses up to three acts each time it wakes.')));
    const model = h('select', {}, ['claude-opus-5-5', 'claude-sonnet-5-5', 'claude-haiku-5-5'].map((m) => h('option', { value: m }, m)));
    const budget = data.budget ? h('span', { class: 'small muted' }, `$${Number(data.budget.spent_usd).toFixed(2)} spent of the $${Number(data.budget.stop_at_usd).toFixed(2)} allowed`) : null;
    const more = h('div', { class: 'grid-2', hidden: true }, field('Model', model), h('div', { style: 'align-self:end' }, budget));
    const every = h('select', {}, [[30, 'every half minute'], [60, 'every minute'], [300, 'every five minutes'], [900, 'every quarter hour'], [3600, 'every hour']]
      .map(([s, t]) => h('option', { value: s, selected: s === 60 }, t)));
    const bundles = Object.keys(S.boot.bundles);
    const boxes = bundles.map((b, i) => h('label', { class: 'row small', style: 'gap:8px' }, h('input', { type: 'checkbox', value: b, checked: i === 0 }), h('span', {}, h('b', {}, b))));
    dialog({ wide: true, title: `${agent.id} At Work`, body: h('div', { class: 'stack' }, choices, more,
      h('div', { class: 'grid-2', style: 'align-items:start' }, field('Wakes', every), h('div', { class: 'card stack' }, h('div', { class: 'caps' }, 'What it may do'), boxes))),
      actions: [{ label: 'Set to work', run: async () => {
        const chosen = boxes.map((b) => b.querySelector('input')).filter((c) => c.checked).map((c) => c.value);
        if (!chosen.length) { toast('Choose at least one thing it may do.', 'refused'); return false; }
        try {
          await api.post('agents/start', { as: S.me, operative: agent.id, policy, model: policy === 'model' ? model.value : '', every: Number(every.value), bundles: chosen });
          toast(`${agent.id} is at work.`, 'admitted');
          await changed(); data = await api.get('household', { as: S.me }); draw();
        } catch (error) { toast(error.message, 'refused'); return false; }
      } }] });
  }
  async function command(agent, what) {
    try {
      const out = await api.post(`agents/${what}`, { as: S.me, operative: agent.id });
      if (what === 'wake') toast(out.idle ? 'Nothing new.' : `${plural((out.outcomes || []).length, 'operation')}: ${(out.outcomes || []).filter((o) => o.admitted).length} admitted.`);
      else toast(`${agent.id} is stopped${out.revoked ? '; its mandate is revoked' : ''}.`);
      await changed(); data = await api.get('household', { as: S.me }); draw();
    } catch (error) { toast(error.message, 'refused'); }
  }
  function told(o) {
    if (o.note) return h('li', { class: 'small muted' }, o.note);
    const what = o.op === 'present' ? `presented its passport in ${o.group}` : o.op === 'form' ? `petitioned to form ${o.kind} in ${o.group}` : `${o.kind} in ${o.group}`;
    return h('li', { class: 'small' }, mark(o.admitted ? 'holds' : 'fails', o.admitted ? 'admitted' : 'refused'), ' ', what,
      !o.admitted && o.reason ? h('span', { class: 'muted' }, `: ${o.reason}`) : null, o.why ? h('span', { class: 'faint' }, ` · ${o.why}`) : null);
  }
  function atWork(agent) {
    const w = working(agent);
    if (!w) return null;
    return h('div', { class: 'at-work' },
      h('div', { class: 'row', style: 'justify-content:space-between' },
        h('div', { class: 'row small' }, w.running ? mark('holds', 'at work') : mark('closed', 'stopped'),
          h('span', {}, w.policy === 'model' ? `by ${w.model}` : 'by rule'), h('span', { class: 'muted' }, `every ${w.every >= 60 ? plural(Math.round(w.every / 60), 'minute') : `${w.every} s`}`),
          h('span', { class: 'muted' }, `${plural(w.wakes, 'wake')} · ${plural(w.acts, 'act')} admitted · ${w.refused} refused${w.policy === 'model' ? ` · $${Number(w.usd).toFixed(3)}` : ''}`),
          !w.running && w.stopped ? h('span', { class: 'muted' }, `· ${w.stopped}`) : null),
        w.running ? h('div', { class: 'row' }, h('button', { class: 'button small quiet', type: 'button', onclick: () => command(agent, 'wake') }, 'Wake now'),
          h('button', { class: 'button small plain', type: 'button', onclick: () => command(agent, 'stop') }, 'Stop')) : null),
      (w.log || []).length ? h('ul', { class: 'stack', style: 'gap:4px;margin-top:8px' }, [...w.log].reverse().slice(0, 6).map(told)) : null);
  }

  function draw() {
    if (!data.home) {
      fill(root, h('div', { class: 'lede' }, h('h1', {}, 'Your ', h('em', {}, 'household'))),
        h('div', { class: 'empty' }, h('strong', {}, 'No household yet.'), 'A household holds the agents you answer for.',
          h('div', { class: 'row', style: 'justify-content:center;margin-top:12px' }, h('button', { class: 'button', type: 'button', onclick: found }, 'Found your household'))));
      return;
    }
    const of = (agent) => data.mandates.filter((m) => m.holder === agent.id);
    fill(root,
      h('div', { class: 'lede' }, h('h1', {}, 'Your ', h('em', {}, 'household')),
        h('p', {}, `${data.home} · ${plural(data.agents.length, 'agent')}${S.boot.node.notary ? ` · passports witnessed by ${S.boot.node.notary}` : ''}`)),
      h('div', { class: 'row', style: 'margin-bottom:14px' }, h('button', { class: 'button', type: 'button', onclick: another }, 'Declare another agent'), h('a', { class: 'button quiet', href: `#/g/${encodeURIComponent(data.home)}` }, 'Its record')),
      data.agents.length ? h('div', { class: 'stack' }, data.agents.map((a) => h('div', { class: 'card' },
        h('div', { class: 'row', style: 'justify-content:space-between' },
          h('h3', {}, who(a.id, S.parties, S.me), ' ', h('span', { class: 'small muted' }, a.provider && a.provider !== 'unstated' ? `provider: ${a.provider}` : 'provider unstated')),
          h('div', { class: 'row' }, working(a)?.running ? null : h('button', { class: 'button small quiet', type: 'button', onclick: () => setToWork(a) }, 'Set to work'),
            h('button', { class: 'button small', type: 'button', onclick: () => issue(a) }, 'Issue a passport'))),
        atWork(a),
        of(a).length ? h('table', { class: 'plain', style: 'margin-top:10px' }, h('thead', {}, h('tr', {}, ['Mandate', 'Where it may be used', 'What it covers', 'Standing', ''].map((t) => h('th', {}, t)))),
          h('tbody', {}, of(a).map((m) => h('tr', {}, h('td', { class: 'mono' }, m.id),
            h('td', {}, (m.communities || []).map((c) => (c.startsWith('within:') ? `every group within ${c.slice(7)}` : c)).join('; ')),
            h('td', { class: 'small muted' }, `${(m.kinds || []).length} kinds of act`),
            h('td', {}, m.revoked ? mark('closed', 'revoked') : mark('holds', 'standing')),
            h('td', {}, m.revoked ? null : h('button', { class: 'button small plain', type: 'button', onclick: async () => {
              try { const o = await api.post('revoke', { as: S.me, mandate: m.id }); toast(o.admitted ? 'Revoked.' : `Refused: ${o.reason}`, o.admitted ? 'admitted' : 'refused');
                data = await api.get('household', { as: S.me }); draw(); } catch (error) { toast(error.message, 'refused'); }
            } }, 'Revoke'))))))
          : h('p', { class: 'small muted', style: 'margin-top:8px' }, 'No passport yet.'))))
        : h('p', { class: 'none' }, 'No agent yet.'));
  }
  draw();
  return { title: 'Your Household', dirty: () => Boolean(document.querySelector('#layer .scrim')),
    refresh: async () => { if (!root.isConnected) return; data = await api.get('household', { as: S.me }); draw(); } };
}

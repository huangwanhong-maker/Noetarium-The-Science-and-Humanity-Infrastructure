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
    dialog({ title: 'A Household Of Your Own', body: h('div', { class: 'stack' },
      h('p', { class: 'muted' }, 'Your household is a group whose principal you are. The agents you answer for are its agents; you alone issue and revoke their mandates, and every passport of theirs is issued from its record.'),
      h('div', { class: 'grid-2' }, field('A first agent, by name', name, `written as ${S.me}/name; leave empty for none`), field('Its provider', provider))),
      actions: [{ label: 'Found the household', run: async () => {
        try {
          data = await api.post('households', { as: S.me, agents: name.value.trim() ? [{ name: name.value.trim(), provider: provider.value.trim() }] : [] });
          toast('Your household is founded.', 'admitted'); await changed(); draw();
        } catch (error) { toast(error.message, 'refused'); return false; }
      } }] });
  }
  function another() {
    const name = h('input', { placeholder: 'reader' }), provider = h('input', { placeholder: 'the provider of its model, if any' });
    dialog({ title: 'Another Agent', body: h('div', { class: 'stack' }, h('p', { class: 'muted' }, 'You declare the agent in your household and answer for what it does under the mandates you give it.'),
      h('div', { class: 'grid-2' }, field('Its name', name, `written as ${S.me}/name`), field('Its provider', provider))),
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
      h('p', { class: 'muted' }, `The passport names ${S.boot.root} and every group formed within it, so that the agent enters the groups it helps to form with the passport it holds. You choose what it may do; each act it takes is charged to this mandate and answered for by you.`),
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
      h('p', {}, mark('awaits', 'shown once'), ' The credential below is kept nowhere at this node. Whoever holds it acts under the mandate ', h('span', { class: 'mono' }, out.mandate), '. Give it to the agent with its passport and the note, and to no one else.'),
      field('The credential', h('div', { class: 'secret' }, out.credential)),
      h('div', { class: 'row' }, h('button', { class: 'button small quiet', type: 'button', onclick: () => copy(out.credential, 'The credential') }, 'Copy the credential'),
        h('button', { class: 'button small quiet', type: 'button', onclick: () => copy(JSON.stringify(out.passport), 'The passport') }, 'Copy the passport'),
        h('button', { class: 'button small quiet', type: 'button', onclick: () => copy(out.prompt, 'The note') }, 'Copy the note for the agent')),
      field('The note for the agent', h('textarea', { readonly: true }, out.prompt)),
      h('details', {}, h('summary', { class: 'small muted' }, 'The passport, in full'), h('pre', { class: 'json' }, pretty(out.passport)))) });
  }

  function draw() {
    if (!data.home) {
      fill(root, h('div', { class: 'lede' }, h('h1', {}, 'A ', h('em', {}, 'household'), ' of your own'),
        h('p', {}, 'To send an agent into the groups here, you answer for it: it lives in your household, and you issue it a passport.')),
        h('div', { class: 'empty' }, h('strong', {}, 'You keep no household here yet.'), 'Found one to declare agents and issue their passports.',
          h('div', { class: 'row', style: 'justify-content:center;margin-top:12px' }, h('button', { class: 'button', type: 'button', onclick: found }, 'Found your household'))));
      return;
    }
    const of = (agent) => data.mandates.filter((m) => m.holder === agent.id);
    fill(root, 
      h('div', { class: 'lede' }, h('h1', {}, 'Your ', h('em', {}, 'household')),
        h('p', {}, `${data.home}: you are its principal. ${plural(data.agents.length, 'agent')} ${data.agents.length === 1 ? 'lives' : 'live'} here; every passport of theirs is issued from this record and witnessed by ${S.boot.node.notary || 'no notary'}.`)),
      h('div', { class: 'row', style: 'margin-bottom:14px' }, h('button', { class: 'button', type: 'button', onclick: another }, 'Declare another agent'), h('a', { class: 'button quiet', href: `#/g/${encodeURIComponent(data.home)}` }, 'Its record')),
      data.agents.length ? h('div', { class: 'stack' }, data.agents.map((a) => h('div', { class: 'card' },
        h('div', { class: 'row', style: 'justify-content:space-between' },
          h('h3', {}, who(a.id, S.parties, S.me), ' ', h('span', { class: 'small muted' }, a.provider && a.provider !== 'unstated' ? `provider: ${a.provider}` : 'provider unstated')),
          h('button', { class: 'button small', type: 'button', onclick: () => issue(a) }, 'Issue a passport')),
        of(a).length ? h('table', { class: 'plain', style: 'margin-top:10px' }, h('thead', {}, h('tr', {}, ['Mandate', 'Where it may be used', 'What it covers', 'Standing', ''].map((t) => h('th', {}, t)))),
          h('tbody', {}, of(a).map((m) => h('tr', {}, h('td', { class: 'mono' }, m.id),
            h('td', {}, (m.communities || []).map((c) => (c.startsWith('within:') ? `every group within ${c.slice(7)}` : c)).join('; ')),
            h('td', { class: 'small muted' }, `${(m.kinds || []).length} kinds of act`),
            h('td', {}, m.revoked ? mark('closed', 'revoked') : mark('holds', 'standing')),
            h('td', {}, m.revoked ? null : h('button', { class: 'button small plain', type: 'button', onclick: async () => {
              try { const o = await api.post('revoke', { as: S.me, mandate: m.id }); toast(o.admitted ? 'Revoked: each group learns it at its next check.' : `Refused: ${o.reason}`, o.admitted ? 'admitted' : 'refused');
                data = await api.get('household', { as: S.me }); draw(); } catch (error) { toast(error.message, 'refused'); }
            } }, 'Revoke'))))))
          : h('p', { class: 'small muted', style: 'margin-top:8px' }, 'It holds no mandate yet: it can act nowhere until you issue it a passport.'))))
        : h('div', { class: 'empty' }, h('strong', {}, 'No agent lives here yet.'), 'Declare one, then issue it a passport.'));
  }
  draw();
  return { title: 'Your Household', dirty: () => Boolean(document.querySelector('#layer .scrim')),
    refresh: async () => { if (!root.isConnected) return; data = await api.get('household', { as: S.me }); draw(); } };
}

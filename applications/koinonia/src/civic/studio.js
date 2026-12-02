// The founding studio: forming a group step by step. Where it is formed, of what kind, under what name and for what, who its first
// holders are, and its charter; the examination the upstream group's record would give it is shown as one writes, before any petition is
// made. The petition then goes to whoever decides it there: the record itself, an office, or a body.

import * as api from './api.js';
import { S, href, go, changed } from './app.js';
import { h, clear, field, toast, mark, pretty, list, partyKind, fill, put } from './ui.js';
import { ruleWords, partWords, partsOf, partTitle, heldBy } from './words.js';
import { examination } from './actions.js';

export async function show(root, r) {
  const registry = await api.get('registry', { as: S.me });
  const places = registry.groups.filter((g) => g.kinds.length);
  const st = { within: r.params.in && places.some((g) => g.group === r.params.in) ? r.params.in : (places.length === 1 ? places[0].group : ''), kind: r.params.kind || '',
    name: '', purpose: '', charter: null, holders: [], hall: null, form: null, exam: null, revises: r.params.revises || '', bad: {}, busy: false };
  let timer = 0;
  const steps = h('div'), exam = h('div', { class: 'exam' });

  async function enter(group) {
    st.within = group; st.hall = null; st.exam = null;
    if (!group) return;
    st.hall = await api.get(api.group(group), { as: S.me });
    if (st.kind && !st.hall.formation.rules.kinds[st.kind]) st.kind = '';
  }
  async function choose(kind) {
    st.kind = kind; st.charter = null; st.exam = null; st.bad = {};
    if (!kind) return;
    st.form = S.boot.kinds.find((k) => k.kind === kind) || null;
    if (st.form) {
      const d = await api.get('draft', { kind, name: st.name || 'a new group', purpose: st.purpose, as: S.me });
      st.charter = d.charter;
      if (!st.name) st.charter.name = '';
      st.purpose = st.purpose || d.charter.purpose || '';
      st.holders = d.holders.length ? d.holders.map(([party, position]) => ({ party, position })) : [{ party: S.me, position: Object.keys(d.charter.positions || {})[0] || '' }];
    } else {
      st.charter = { format: 'noetarium.constitution/1', name: st.name, order: kind, purpose: st.purpose };
      st.holders = [{ party: S.me, position: '' }];
    }
  }
  async function revise() {
    const p = await api.get(`${api.group(st.within)}/petitions/${encodeURIComponent(st.revises)}`);
    st.kind = p.kind; st.name = p.name; st.charter = p.charter; st.purpose = p.charter.purpose || '';
    st.holders = (p.holders || []).map((x) => ({ party: x.party, position: x.position }));
    st.form = S.boot.kinds.find((k) => k.kind === p.kind) || null;
  }

  function judge(soon = true) {
    clearTimeout(timer);
    timer = setTimeout(async () => {
      if (!st.within || !st.kind || !st.charter) { st.exam = null; drawExam(); return; }
      const charter = { ...st.charter, name: st.name.trim(), purpose: st.purpose.trim() || st.charter.purpose };
      try { st.exam = await api.post('examine', { group: st.within, as: S.me, kind: st.kind, name: st.name.trim(), charter, holders: st.holders.filter((x) => x.party && x.position).map((x) => [x.party, x.position]), revises: st.revises || undefined }); }
      catch (error) { st.exam = { error: error.message }; }
      drawExam();
    }, soon ? 450 : 0);
  }

  function drawExam() {
    clear(exam);
    if (!st.within || !st.kind) { put(exam, h('div', { class: 'card' }, h('div', { class: 'caps' }, 'The examination'), h('p', { class: 'small muted', style: 'margin-top:6px' }, 'Choose where the group is formed and of what kind; the rule it will be examined against is shown here, and the examination itself as you write.'))); return; }
    const rule = st.hall?.formation.rules.kinds[st.kind];
    if (rule) put(exam, h('div', { class: 'card' }, h('div', { class: 'caps' }, `The rule of ${st.within} for a ${st.kind}`), h('ul', { class: 'stack small', style: 'gap:4px;margin-top:8px' }, ruleWords(rule).map((s) => h('li', {}, s)))));
    const e = st.exam;
    if (!e) { put(exam, h('div', { class: 'card' }, h('p', { class: 'small muted' }, 'Examining…'))); return; }
    if (e.error) { put(exam, h('div', { class: 'card' }, mark('fails', 'not examined'), h('p', { class: 'small', style: 'margin-top:6px' }, e.error))); return; }
    const draft = e.draft || {};
    const extra = [...(e.node || []), ...(draft.reads === false ? [`The charter does not read: ${draft.error}`] : []), ...((draft.faults || []).map((f) => `The charter is not admitted (condition ${f.condition}): ${f.reason}`)),
      ...((draft.findings || []).map((f) => `It could not keep itself staffed: ${f}`)), ...Object.values(st.bad)];
    put(exam, examination(e, extra));
    const ready = e.passes && !extra.length && st.name.trim();
    const byRule = rule && rule.by === 'rule';
    put(exam, h('div', { class: 'card stack' },
      h('p', { class: 'small muted' }, !st.name.trim() ? 'Give the group a name.' : !ready ? 'A petition with findings is still received, and is returned or declined with them. Mend what is found first.'
        : byRule ? (e.awaiting.length ? 'Formed as of right: the record admits it when the last founder consents, and the node founds it then.' : 'Formed as of right: the record admits it at once, and the node founds it.')
          : `It goes to ${rule ? (rule.by === 'office' ? `the ${rule.office || st.hall.formation.rules.registrar} of ${st.within}` : `the ${st.hall.decisions[rule.decision]?.body || 'body'} of ${st.within}`) : 'whoever decides it'}; you follow it on your desk and in the registry office.`),
      e['would admit'] === false && ready ? h('p', { class: 'small' }, mark('fails', 'would be refused'), ' ', e.reason) : null,
      h('button', { class: 'button', type: 'button', disabled: !st.name.trim() || st.busy, onclick: petition }, st.revises ? 'Send the revision' : 'Make the petition')));
  }

  async function petition() {
    st.busy = true; drawExam();
    const charter = { ...st.charter, name: st.name.trim(), purpose: st.purpose.trim() || st.charter.purpose };
    const holders = st.holders.filter((x) => x.party && x.position).map((x) => [x.party, x.position]);
    try {
      const out = st.revises
        ? await api.post('act', { group: st.within, as: S.me, kind: 'request', fields: { type: 'formation', revises: st.revises, charter }, holders })
        : await api.post('petition', { group: st.within, as: S.me, kind: st.kind, name: st.name.trim(), charter, holders });
      if (!out.admitted) { toast(`Refused: ${out.reason}`, 'refused'); st.busy = false; drawExam(); return; }
      const born = (out.followed || []).find((f) => f.founded);
      // Under a rule decided by the record itself, a petition whose examination fails is entered and declined at once: say so.
      const entered = born || st.revises ? null : await api.get(`${api.group(st.within)}/petitions/${encodeURIComponent(out.id)}`).catch(() => null);
      if (entered && entered.status === 'declined') {
        toast(`The petition was entered and declined at once: ${entered.finding || 'its examination did not pass'}`, 'refused');
        await changed(); st.busy = false; drawExam(); judge(false); return;
      }
      toast(born ? `${born.group} is founded.` : st.revises ? 'The revision is sent.' : 'The petition is made.', 'admitted');
      await changed();
      go(born ? href('g', born.group) : href('g', st.within, 'within'));
    } catch (error) { toast(error.message, 'refused'); st.busy = false; drawExam(); }
  }

  function step(n, title, done, ...body) { return h('div', { class: `step${done ? ' done' : ''}` }, h('div', { class: 'n' }, done ? '✓' : String(n)), h('div', {}, h('h2', {}, title), body)); }

  function draw() {
    const kinds = st.hall ? Object.values(st.hall.formation.rules.kinds) : [];
    const positions = st.charter ? Object.keys(st.charter.positions || {}) : [];
    const known = st.hall ? st.hall.parties : [];
    // Those who hold a position in the group it is formed in come first: most rules ask that of a founder.
    const seated = new Set(st.hall ? st.hall.offices.flatMap((o) => o.holders.map((x) => x.party)) : []);
    const candidates = [...new Map([...known.map((p) => [p.id, p]), ...S.boot.seats.map((s) => [s.id, { id: s.id, kind: 'person' }])]).values()].filter((p) => p.id !== st.within && partyKind(p.kind) !== 'group')
      .sort((a, b) => Number(seated.has(b.id)) - Number(seated.has(a.id)));
    fill(steps, 
      step(1, 'Where It Is Formed', Boolean(st.within),
        h('p', { class: 'muted' }, 'A group is formed within a group already here, under that group’s own formation rules.'),
        st.revises ? h('p', {}, mark('open', 'a revision'), ` of the petition ${st.revises} in ${st.within}`) : places.length ? h('div', { class: 'choices' }, places.map((g) => h('button', { class: 'choice', type: 'button', 'aria-pressed': String(g.group === st.within),
          onclick: async () => { await enter(g.group); st.kind = ''; st.charter = null; draw(); judge(false); } }, h('b', {}, g.label), h('span', {}, `a ${g.kind} · forms ${list(g.kinds)}`))))
          : h('div', { class: 'empty' }, 'No group here forms groups.')),
      st.within ? step(2, 'What Kind Of Group', Boolean(st.kind),
        h('div', { class: 'choices' }, kinds.map((k) => {
          const form = S.boot.kinds.find((x) => x.kind === k.kind);
          return h('button', { class: 'choice', type: 'button', disabled: Boolean(st.revises) && k.kind !== st.kind, 'aria-pressed': String(k.kind === st.kind), onclick: async () => { await choose(k.kind); draw(); judge(false); } },
            h('b', {}, k.kind), h('span', {}, k.note || form?.note || ''), h('span', { class: 'faint' }, k.by === 'rule' ? 'formed as of right' : k.by === 'office' ? 'decided by an office' : 'decided by a body’s count'));
        }))) : null,
      st.kind && st.charter ? step(3, 'Its Name And Purpose', Boolean(st.name.trim()),
        h('div', { class: 'grid-2' },
          field('Name', h('input', { value: st.name, placeholder: 'readers circle', disabled: Boolean(st.revises), oninput: (e) => { st.name = e.target.value; judge(); mark3(); } }), 'lower-case letters, digits, spaces and hyphens; it is written in every record'),
          h('span')),
        field('Purpose', h('textarea', { oninput: (e) => { st.purpose = e.target.value; judge(); } }, st.purpose), 'what the group is for, in a sentence or two')) : null,
      st.kind && st.charter ? step(4, 'Its First Holders', st.holders.some((x) => x.party && x.position),
        h('p', { class: 'muted' }, 'Every first holder is a founder, and consents by an act of their own. You petition; the others are asked on their desks.', st.form ? ` This form gives its founder the position ${st.form.founder}.` : ''),
        h('div', { class: 'stack' }, st.holders.map((x, i) => h('div', { class: 'holder' },
          h('select', { 'aria-label': 'Who', onchange: (e) => { x.party = e.target.value; judge(); } }, candidates.map((p) => h('option', { value: p.id, selected: p.id === x.party },
            `${S.parties[p.id]?.label || p.id}${partyKind(p.kind) === 'operative' ? ' (an agent)' : ''}${seated.has(p.id) ? '' : ' · holds no position here'}`))),
          h('select', { 'aria-label': 'Position', onchange: (e) => { x.position = e.target.value; judge(); } }, positions.map((p) => h('option', { value: p, selected: p === x.position }, `${p} · ${heldBy(st.charter.positions[p]['held by'])}`))),
          i ? h('button', { class: 'button small plain', type: 'button', onclick: () => { st.holders.splice(i, 1); draw(); judge(); } }, 'Remove') : h('span', { class: 'small muted' }, 'the petitioner')))),
        h('div', { class: 'row' }, h('button', { class: 'button small quiet', type: 'button', onclick: () => { st.holders.push({ party: candidates.find((p) => !st.holders.some((x) => x.party === p.id))?.id || S.me, position: st.form?.others || positions[0] || '' }); draw(); judge(); } }, 'Another founder'))) : null,
      st.kind && st.charter ? step(5, 'Its Charter', false,
        h('p', { class: 'muted' }, st.form ? `Begun from the form “${st.form.title}”. Read each part in words; open a part to change how the charter writes it. The examination at the right follows what you write.` : 'The catalogue holds no form for this kind: write the charter yourself, part by part.'),
        h('div', { class: 'card' }, partsOf(st.charter).filter((p) => p !== 'purpose').map((part) => {
          const words = partWords(part, st.charter[part]);
          const area = h('textarea', { class: 'mono', spellcheck: 'false', oninput: (e) => {
            try { st.charter[part] = JSON.parse(e.target.value); delete st.bad[part]; e.target.style.borderColor = ''; }
            catch (error) { st.bad[part] = `The part “${partTitle(part)}” is not JSON: ${error.message}`; e.target.style.borderColor = 'var(--pink)'; }
            judge();
          } });
          area.value = pretty(st.charter[part]);
          return h('div', { class: 'article' }, h('h4', {}, partTitle(part)), h('ul', { class: 'body' }, words.slice(0, 5).map((s) => h('li', {}, s)), words.length > 5 ? h('li', { class: 'faint' }, `and ${words.length - 5} more`) : null), h('span'),
            h('details', {}, h('summary', {}, 'Change how the charter writes it'), h('label', { class: 'field', style: 'margin-top:6px' }, area)));
        })),
        h('details', {}, h('summary', { class: 'small muted' }, 'Add a part the form does not have'),
          h('div', { class: 'row', style: 'margin-top:8px' }, (() => {
            const key = h('input', { class: 'input', placeholder: 'the part’s name', style: 'max-width:16rem' });
            return [key, h('button', { class: 'button small quiet', type: 'button', onclick: () => { const k = key.value.trim(); if (k && !(k in st.charter)) { st.charter[k] = {}; draw(); judge(); } } }, 'Add it')];
          })()))) : null);
  }
  function mark3() { const s = steps.querySelectorAll('.step')[2]; if (s) { s.classList.toggle('done', Boolean(st.name.trim())); s.querySelector('.n').textContent = st.name.trim() ? '✓' : '3'; } }

  fill(root, 
    h('div', { class: 'lede' }, h('h1', {}, st.revises ? ['A petition ', h('em', {}, 'revised')] : ['Found a ', h('em', {}, 'group')]),
      h('p', {}, 'Anyone who holds a position in a group may form a group within it, if its rules allow the kind and the petition passes its examination. A person or an agent founds by the same procedure, at every depth.')),
    h('div', { class: 'studio' }, steps, exam));
  if (st.within) await enter(st.within);
  if (st.revises && st.within) await revise();
  else if (st.kind) await choose(st.kind);
  draw();
  drawExam();
  judge(false);
  return { title: 'The Founding Studio', dirty: () => true, refresh: async () => {} };
}

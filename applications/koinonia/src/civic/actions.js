// What a person does from the page, each as a small dialog or a button: every one ends in an act put to a group's own rules, and the
// answer, admitted or refused with its reason, is said as it comes back.

import * as api from './api.js';
import { S, act, href, changed } from './app.js';
import { h, clear, dialog, field, toast, who, mark, levelTag, pretty, plural, list, fill, put } from './ui.js';
import { WORK, partTitle, partsOf, ruleWords, workWords } from './words.js';

const hall = (group) => api.get(api.group(group), { as: S.me });
const partyOptions = (parties, allow) => parties.filter((p) => !allow || allow.includes(p.kind === 'community' ? 'group' : p.kind)).map((p) => h('option', { value: p.id }, S.parties[p.id]?.label || p.id));

// ---- a row of work: what awaits someone, with what to do about it -----------------------------------------------------------------
export function workRow(group, w) {
  const [glyph, verb] = WORK[w.kind] || ['·', ''];
  return h('div', { class: 'todo' },
    h('span', { class: 'glyph', 'aria-hidden': 'true' }, glyph),
    h('div', { class: 'what' }, sentence(w.what), h('small', {}, h('a', { href: href('g', group) }, S.parties[group]?.label || group), verb ? ` · ${verb.toLowerCase()}` : '')),
    h('div', { class: 'row acts' }, workButtons(group, w)));
}
const sentence = (t) => (t ? t.charAt(0).toUpperCase() + t.slice(1) + (/[.!?]$/.test(t) ? '' : '.') : '');

export function workButtons(group, w) {
  const b = (label, run, tone = '') => h('button', { class: `button small ${tone}`, type: 'button', onclick: run }, label);
  if (w.kind === 'consent') return [b('Consent', () => act(group, 'attest', { formation: w.id }, { said: 'Your consent is given.' })), b('Read the petition', () => petitionDialog(group, w.id), 'quiet')];
  if (w.kind === 'vote') return voteButtons(group, w.id);
  if (w.kind === 'adopt') return [b('Adopt', () => act(group, 'amend', { id: w.id }, { said: 'Adopted: the charter in force has changed.' }))];
  if (w.kind === 'decide' || w.kind === 'revise') return [b(w.kind === 'decide' ? 'Open the petition' : 'Read what is to be mended', () => petitionDialog(group, w.id))];
  if (w.kind === 'attest') return [b('Attest the outcome', () => attestDialog(group, w.id))];
  if (w.kind === 'fill') return [b('Fill the vacancy', () => fillDialog(group, w.id))];
  if (w.kind === 'admit') return [b('Enter the admission', () => enterElection(group, w.id))];
  if (w.kind === 'answer') return [b('Answer', () => answerDialog(group, w.id))];
  // Posted work, step by step: each button is the act its kind's life asks next.
  if (w.kind === 'take') return [b('Take it', () => takeWork(group, w.id))];
  if (w.kind === 'deliver') return [b('Deliver', () => deliverDialog(group, w.id))];
  if (w.kind === 'review') return [b('Review it', () => reviewDialog(group, w.id))];
  if (w.kind === 'accept') return [b('Accept it', () => act(group, 'accept', { id: w.id }, { said: 'Accepted: the work is done.' }))];
  if (w.kind === 'award') return [b('Award it', () => act(group, 'take', { id: w.id }, { said: 'Awarded: the work is taken.' }))];
  // A check: of a delivery, entered by the office its kind names; or of a deposit, by a party of another origin than its depositor's.
  if (w.kind === 'check') return /^the delivery of /.test(w.what)
    ? [b('It passes', () => act(group, 'attest', { item: w.id, result: 'pass' }, { said: 'The check is entered: it passes.' })), b('It fails', () => act(group, 'attest', { item: w.id, result: 'fail' }, { said: 'The check is entered: it fails.' }), 'quiet')]
    : [b('Read it', () => consultDialog(group, w.id), 'quiet'), b('Attest it', () => act(group, 'attest', { holding: w.id }, { said: 'Checked: the deposit may now be used.' }))];
  return [h('a', { class: 'button small quiet', href: href('g', group) }, 'Go to the hall')];
}

// ---- what a group holds: read and written under its norms of access --------------------------------------------------------------
const labelOf = (group) => (S.parties[group] && S.parties[group].label) || group;

// A consultation is an act of the record. What the holding keeps is shown only once the act is admitted.
export function consultDialog(group, holding) {
  const purpose = h('input', { placeholder: 'to read the notices' });
  const out = h('div');
  dialog({
    wide: true, title: 'A Consultation',
    body: h('div', { class: 'stack' },
      h('p', {}, 'You consult ', h('b', {}, holding), ' in ', h('b', {}, labelOf(group)), '.'),
      h('p', { class: 'muted small' }, 'A consultation is an act of the group’s record: its norms of access admit or refuse it, and what the holding keeps is shown only once it is admitted.'),
      field('For what purpose', purpose, 'some norms admit a consultation only for a stated purpose'), out),
    actions: [{ label: 'Consult', run: async () => {
      let r;
      try { r = await api.post('consult', { group, as: S.me, holding, purpose: purpose.value.trim() }); } catch (error) { toast(error.message, 'refused'); return false; }
      if (!r.admitted) { fill(out, h('p', {}, mark('fails', 'refused'), ' ', r.reason)); return false; }
      const kept = r.content;
      fill(out, h('div', { class: 'card kept' }, h('div', { class: 'row' }, h('div', { class: 'caps' }, 'What it keeps'), mark('holds', 'admitted')),
        kept === null || kept === undefined ? h('p', { class: 'small muted', style: 'margin-top:6px' }, r['content status'] || 'Nothing is kept here yet.')
          : h('pre', { class: 'json', style: 'white-space:pre-wrap;margin-top:8px' }, typeof kept === 'string' ? kept : pretty(kept)),
        r['source sha256'] ? h('p', { class: 'small faint mono', style: 'margin-top:6px' }, `sha-256 ${r['source sha256']}`) : null));
      await changed();
      return false;
    } }],
  });
}

// A text kept in a holding: a new version of one that stands, or a new holding deposited within a container.
export function keepDialog(group, holding, within = '', kind = 'holding') {
  const fresh = !holding;
  const name = h('input', { placeholder: 'a name of its own' });
  const text = h('textarea', { placeholder: 'The text to keep.', style: 'min-height:10rem' });
  dialog({
    wide: true, title: fresh ? 'A Deposit' : 'A New Version',
    body: h('div', { class: 'stack' },
      fresh ? h('p', {}, `You deposit a new ${kind} within `, h('b', {}, within), ' in ', h('b', {}, labelOf(group)), '.') : h('p', {}, 'You keep a new version of ', h('b', {}, holding), ' in ', h('b', {}, labelOf(group)), '.'),
      h('p', { class: 'muted small' }, 'The act names the SHA-256 of the text and carries the text, so that a later reading is held to it. ',
        fresh ? 'Where the container asks it, a deposit awaits a check by a party of another origin before it is used.' : 'The earlier versions stay in the record.'),
      fresh ? field('Its name', name, 'lower-case letters, digits, spaces and hyphens') : null, field('The text', text)),
    actions: [{ label: fresh ? 'Deposit it' : 'Keep it', run: async () => {
      const id = fresh ? name.value.trim() : holding;
      if (!id || !text.value.trim()) { toast(fresh ? 'Give it a name and a text.' : 'Write the text to keep.', 'refused'); return false; }
      let r;
      try { r = await api.post('keep', { group, as: S.me, holding: id, text: text.value, within }); } catch (error) { toast(error.message, 'refused'); return false; }
      if (!r.admitted) { toast(`Refused: ${r.reason}`, 'refused'); return false; }
      toast(r.kind === 'modify' ? 'Kept: the holding has a new version.' : 'Deposited.', 'admitted');
      await changed();
      return true;
    } }],
  });
}

// ---- posted work: posted, taken, delivered, reviewed --------------------------------------------------------------------------------
export async function postWorkDialog(group) {
  let here;
  try { here = await hall(group); } catch (error) { toast(error.message, 'refused'); return; }
  const mine = (here.you && here.you.positions) || [];
  const declared = (here.charter.charter.work && here.charter.charter.work.kinds) || {};
  const kinds = Object.entries(declared).filter(([, k]) => (k['posted by'] || []).some((p) => mine.includes(p)));
  if (!kinds.length) { toast('No kind of work here is posted by a position you hold.', 'refused'); return; }
  const kind = h('select', {}, kinds.map(([k]) => h('option', { value: k }, k)));
  const matter = h('input', { placeholder: 'what is to be done' });
  const said = h('p', { class: 'small muted' });
  const tell = () => fill(said, workWords(kind.value, declared[kind.value]));
  kind.addEventListener('change', tell);
  tell();
  dialog({
    title: 'An Item Of Work',
    body: h('div', { class: 'stack' }, h('p', { class: 'muted' }, 'Posting an item is an act of the record. Its life is the one its kind declares, and every step of it is an act.'),
      field('Kind', kind), said, field('The matter', matter)),
    actions: [{ label: 'Post it', run: async () => {
      if (!matter.value.trim()) { toast('Say what is to be done.', 'refused'); return false; }
      return (await act(group, 'request', { id: here.next.w, work: kind.value, matter: matter.value.trim() }, { said: 'Posted: whoever may take it sees it on their desk.' })).admitted;
    } }],
  });
}

async function takeWork(group, item) {
  let here;
  try { here = await hall(group); } catch (error) { toast(error.message, 'refused'); return; }
  const found = (here.work || []).find((i) => i.id === item);
  const kind = found && here.charter.charter.work && here.charter.charter.work.kinds ? here.charter.charter.work.kinds[found.kind] : null;
  const offer = Boolean(kind) && kind['taken by'] === 'award';
  await act(group, offer ? 'offer' : 'commit', { id: here.next.c, item }, { said: offer ? 'Offered: an office awards it.' : 'Taken: the work is yours to deliver.' });
}

export async function deliverDialog(group, commitment) {
  let here;
  try { here = await hall(group); } catch (error) { toast(error.message, 'refused'); return; }
  const item = (here.work || []).find((i) => (i.takings || []).some((t) => t.commitment === commitment));
  if (!item) { toast('The work is no longer yours to deliver.', 'refused'); return; }
  const within = item['deliver within'] || '';
  const before = (item.deliveries || []).length;
  const name = h('input', { value: `${item.id} delivery${before ? ` ${before + 1}` : ''}` });
  const text = h('textarea', { placeholder: 'What you deliver.', style: 'min-height:10rem' });
  dialog({
    wide: true, title: 'A Delivery',
    body: h('div', { class: 'stack' },
      h('p', {}, 'You deliver ', h('b', {}, item.id), item.matter ? ` (${item.matter})` : '', ' in ', h('b', {}, labelOf(group)), '.'),
      h('p', { class: 'muted small' }, within ? `Its kind is delivered within the ${within}: the text is deposited there under the name below, and the delivery names it.` : 'The delivery names its artefact, and the text is carried with the act.'),
      field(within ? 'The deposit’s name' : 'The artefact’s name', name, 'lower-case letters, digits, spaces and hyphens'), field('The text', text)),
    actions: [{ label: 'Deliver', run: async () => {
      const artefact = name.value.trim();
      if (!artefact || !text.value.trim()) { toast('Name the artefact and write what you deliver.', 'refused'); return false; }
      if (within) {
        let kept;
        try { kept = await api.post('keep', { group, as: S.me, holding: artefact, text: text.value, within }); } catch (error) { toast(error.message, 'refused'); return false; }
        if (!kept.admitted) { toast(`The deposit was refused: ${kept.reason}`, 'refused'); return false; }
      }
      return (await act(group, 'deliver', { id: commitment, artefact }, within ? { said: 'Delivered.' } : { said: 'Delivered.', body: text.value })).admitted;
    } }],
  });
}

export async function reviewDialog(group, id) {
  let here;
  try { here = await hall(group); } catch (error) { toast(error.message, 'refused'); return; }
  const item = (here.work || []).find((i) => i.id === id);
  const last = item ? (item.deliveries || [])[(item.deliveries || []).length - 1] : null;
  if (!item || !last) { toast('There is no delivery to review.', 'refused'); return; }
  const kind = here.charter.charter.work && here.charter.charter.work.kinds ? here.charter.charter.work.kinds[item.kind] : null;
  const verdicts = (kind && kind.review && kind.review.verdicts) || [];
  const accepts = (kind && kind.review && kind.review.accepts) || [];
  const verdict = verdicts.length ? h('select', {}, verdicts.map((v) => h('option', { value: v }, v))) : h('input', { placeholder: 'the verdict' });
  dialog({
    title: 'A Review',
    body: h('div', { class: 'stack' },
      h('p', {}, who(last.by, S.parties, S.me), ' delivered ', h('b', {}, last.artefact), ' for ', h('b', {}, item.id), item.matter ? ` (${item.matter})` : '', '.'),
      item['deliver within'] ? h('p', {}, h('button', { class: 'button small quiet', type: 'button', onclick: () => consultDialog(group, last.artefact) }, 'Read what was delivered')) : null,
      field('Your verdict', verdict, accepts.length ? `the work is accepted after ${list(accepts, 'or')}` : '')),
    actions: [{ label: 'Give the verdict', run: async () => (await act(group, 'assess', { object: id, value: verdict.value.trim() }, { said: 'Your verdict is given.' })).admitted }],
  });
}

// ---- any other act ------------------------------------------------------------------------------------------------------------------
// The page has a control for the acts it knows. A charter may permit others, and declare kinds of its own: this writes any act as the
// record keeps it, a kind with its fields, and the group's own rules admit it or refuse it. The fields offered for a kind are the ones
// its rule reads; a kind with none offered begins from an empty object.
const FIELDS = {
  consult: { holding: '', purpose: '' }, use: { holding: '', purpose: '', amount: '1' }, withdraw: { holding: '' }, lend: { holding: '', to: '', until: '' },
  commit: { id: '', item: '' }, offer: { id: '', item: '' }, deliver: { id: '', artefact: '' }, assess: { object: '', value: '' }, accept: { id: '' },
  attest: { holding: '' }, recognise: { of: '', level: 'exists' },
};
export function actDialog(group, kinds, preset = null) {
  const offered = [...new Set([...kinds, ...(preset ? [preset.kind] : [])])].sort();
  const kind = h('select', {}, offered.map((k) => h('option', { value: k, selected: Boolean(preset) && preset.kind === k }, k)));
  const fields = h('textarea', { class: 'mono', spellcheck: 'false', style: 'min-height:8rem' });
  const body = h('textarea', { placeholder: 'Words carried with the act, where it has any. The rules read the fields and never these.' });
  const offer = () => { fields.value = pretty(preset && preset.kind === kind.value ? preset.fields : (FIELDS[kind.value] || {})); };
  kind.addEventListener('change', offer);
  offer();
  dialog({
    wide: true, title: 'Another Act',
    body: h('div', { class: 'stack' },
      h('p', { class: 'muted' }, 'The page has a control for the acts it knows. Your positions here permit others, and a charter may declare kinds of its own: write the act as the record keeps it, a kind with its fields. The group’s own rules admit it or refuse it, and say why.'),
      field('Kind', kind), field('Fields', fields, 'a JSON object: each kind reads the fields its rule names'), field('Body', body)),
    actions: [{ label: 'Put it to the rules', run: async () => {
      let f;
      try {
        f = JSON.parse(fields.value || '{}');
        if (!f || typeof f !== 'object' || Array.isArray(f)) throw new Error('the fields are a JSON object');
      } catch (error) { toast(`The fields do not read: ${error.message}`, 'refused'); return false; }
      return (await act(group, kind.value, f, body.value.trim() ? { body: body.value } : {})).admitted;
    } }],
  });
}

export function voteButtons(group, id) {
  const cast = (value) => act(group, 'vote', { id, value }, { said: `Your ballot is cast: ${value}.` });
  return [h('button', { class: 'button small', type: 'button', onclick: () => cast('yes') }, 'Yes'),
    h('button', { class: 'button small quiet', type: 'button', onclick: () => cast('no') }, 'No'),
    h('button', { class: 'button small plain', type: 'button', onclick: () => cast('abstain'), title: 'Counted toward the quorum and for no side' }, 'Abstain'),
    h('button', { class: 'button small plain', type: 'button', title: 'A ballot of another form, for a decision whose outcome an office attests', onclick: () => {
      const ballot = h('input', { placeholder: 'a > b > c' });
      dialog({ title: 'A Ballot As Written', body: h('div', { class: 'stack' }, h('p', { class: 'muted' }, 'Where a decision is attested by an office, a ballot is any text, kept as written: a ranking, a list of approvals, a single choice.'), field('Your ballot', ballot)),
        actions: [{ label: 'Cast it', run: async () => { if (!ballot.value.trim()) return false; await cast(ballot.value.trim()); } }] });
    } }, 'Other…')];
}

// ---- a petition, read and decided -----------------------------------------------------------------------------------------------------
export async function petitionDialog(group, id) {
  let p, here;
  try { [p, here] = await Promise.all([api.get(`${api.group(group)}/petitions/${encodeURIComponent(id)}`), hall(group)]); } catch (error) { toast(error.message, 'refused'); return; }
  const ex = p.examination;
  const rule = here.formation.rules.kinds[p.kind];
  const myWork = (here.you?.work || []).find((w) => w.id === id && (w.kind === 'decide' || w.kind === 'consent' || w.kind === 'revise'));
  const counted = rule && rule.by === 'decision' && here.decisions[rule.decision] && here.decisions[rule.decision].rule !== 'any one';
  const carrying = (here.legislation.proposals || []).find((x) => x.change && x.change.form === id);
  const finding = h('textarea', { placeholder: 'What is to be mended, or the reason for declining.' });
  const answer = (outcome, more = {}) => async () => {
    if ((outcome === 'returned' || outcome === 'declined') && !finding.value.trim()) { toast('Say what is to be mended, or why it is declined.', 'refused'); return false; }
    const out = await act(group, 'answer', { id, outcome, ...(finding.value.trim() && outcome !== 'admitted' ? { finding: finding.value.trim() } : {}), ...more });
    return out.admitted;
  };
  const actions = [];
  const open = ['open', 'returned', 'review'].includes(p.status);
  if (open && myWork?.kind === 'consent') actions.push({ label: 'Consent', run: async () => (await act(group, 'attest', { formation: id })).admitted });
  // What its petitioner may do: withdraw it while it is open, press the rule of silence once its term has passed, ask for the review of a refusal.
  if (p.author === S.me) {
    if (open) actions.push({ label: 'Withdraw it', tone: 'plain', run: async () => (await act(group, 'cancel', { formation: id }, { said: 'The petition is withdrawn.' })).admitted });
    if (open && p.overdue) actions.push({ label: 'Press the rule of silence', tone: 'quiet', run: async () => (await act(group, 'request', { type: 'formation', silence: id })).admitted });
    if (p.status === 'declined') actions.push({ label: 'Ask for its review', tone: 'quiet', run: async () => (await act(group, 'request', { type: 'formation', reviews: id }, { said: 'The review is asked.' })).admitted });
  }
  if (open && myWork?.kind === 'decide') {
    if (counted && !carrying) actions.push({ label: `Propose it to the ${here.decisions[rule.decision].body}`, run: async () => (await act(group, 'propose', { id: here.next.p, decision: rule.decision, 'change.form': id }, { said: 'Proposed: the body now votes.' })).admitted });
    else if (counted && carrying) actions.push({ label: 'Enter the admission', run: answer('admitted', { proposal: carrying.id }) });
    else {
      actions.push({ label: 'Decline', tone: 'plain', run: answer('declined') }, { label: 'Return', tone: 'quiet', run: answer('returned') },
        { label: p.status === 'review' ? 'Admit on review' : 'Admit', run: answer('admitted') });
      if (p.status === 'review') actions.unshift({ label: 'Uphold the refusal', tone: 'plain', run: answer('upheld') });
    }
  }
  // What whoever decided it said: shown with a petition returned as what is to be mended, and with one closed as what was found.
  const said = p.finding ? h('div', { class: 'card' }, h('div', { class: 'caps' }, p.status === 'returned' ? 'What is to be mended' : 'What was found'), h('p', { style: 'margin-top:6px' }, p.finding)) : null;
  let shown = null;
  shown = dialog({
    wide: true, title: `The Petition To Form ${p.name}`,
    body: h('div', { class: 'stack' },
      h('div', { class: 'row' }, mark(open ? 'awaits' : p.status === 'admitted' ? 'holds' : 'closed', p.status), h('span', { class: 'kind' }, `a ${p.kind}`), h('span', { class: 'muted' }, `within ${group}`),
        h('span', { class: 'muted' }, `petition ${p.id}, by `), who(p.author, S.parties, S.me), p.due !== null && p.due !== undefined && open ? h('span', { class: 'muted' }, `· to be decided by round ${p.due}`) : null),
      rule ? h('div', { class: 'card' }, h('div', { class: 'caps' }, 'The rule it is examined against'), h('ul', { class: 'stack small', style: 'gap:4px;margin-top:6px' }, ruleWords(rule).map((s) => h('li', {}, s)))) : null,
      h('div', { class: 'card' }, h('div', { class: 'caps' }, 'Its first holders'),
        h('div', { class: 'row', style: 'margin-top:8px' }, (p.holders || []).map((x) => h('span', { class: `chip${x.party === S.me ? ' me' : ''}` }, who(x.party, S.parties, S.me), h('span', { class: 'muted' }, x.position),
          (p.consents || []).includes(x.party) || x.party === p.author ? mark('holds', 'consents') : mark('awaits', 'awaited'))))),
      said,
      ex ? examination(ex) : null,
      h('details', {}, h('summary', { class: 'small muted' }, 'The draft charter, in full'), h('pre', { class: 'json' }, pretty(p.charter))),
      open && myWork?.kind === 'decide' && !counted ? field('To return or decline it, say why', finding) : null,
      open && myWork?.kind === 'revise' ? h('p', {}, h('a', { class: 'button quiet', href: `#/found?in=${encodeURIComponent(group)}&revises=${encodeURIComponent(id)}`, onclick: () => shown && shown.close() }, 'Revise it in the founding studio')) : null),
    actions,
  });
}

export function examination(ex, extra = []) {
  const rows = [...(ex.findings || []).map((f) => ['fails', f]), ...extra.map((f) => ['fails', f]), ...(ex.awaiting || []).map((a) => ['awaits', `The consent of ${S.parties[a]?.label || a} is awaited.`])];
  const passes = ex.passes && !extra.length;
  return h('div', { class: 'card' },
    h('div', { class: 'row' }, h('div', { class: 'caps' }, 'Its examination'), passes ? (ex.complete ? mark('holds', 'passes') : mark('awaits', 'passes, consents awaited')) : mark('fails', plural((ex.findings || []).length + extra.length, 'finding'))),
    rows.length ? h('ul', { class: 'findings', style: 'margin-top:10px' }, rows.map(([tone, text]) => h('li', { class: tone }, h('span', {}, text))))
      : h('p', { class: 'small muted', style: 'margin-top:8px' }, 'Nothing is found against it, and every founder has consented.'));
}

// ---- answering an application, filling a vacancy, entering an election, attesting --------------------------------------------------
async function answerDialog(group, id) {
  let here;
  try { here = await hall(group); } catch (error) { toast(error.message, 'refused'); return; }
  const item = (here.items || []).find((i) => i.id === id);
  if (!item) { toast('The item is no longer open.', 'refused'); return; }
  if (item.type === 'formation') { petitionDialog(group, id); return; }
  const finding = h('textarea', { placeholder: 'The reason, if you decline.' });
  const actions = [{ label: 'Decline', tone: 'plain', run: async () => { if (!finding.value.trim()) { toast('Say why it is declined.', 'refused'); return false; } return (await act(group, 'answer', { id, outcome: 'declined', finding: finding.value.trim() })).admitted; } }];
  if (item.type === 'application') actions.push({ label: `Admit as ${item.position}`, run: async () => (await act(group, 'admit', { position: item.position, whom: item.author, application: id })).admitted });
  dialog({ title: item.type === 'application' ? `An Application For ${item.position}` : `The Item ${id}`,
    body: h('div', { class: 'stack' }, h('p', {}, who(item.author, S.parties, S.me), item.type === 'application' ? ` asks to hold the position ${item.position} in ${group}.` : ` opened a ${item.type} in ${group}.`),
      item.about ? h('p', { class: 'muted' }, item.about) : null, field('Reason', finding)), actions });
}

export async function fillDialog(group, position) {
  let here;
  try { here = await hall(group); } catch (error) { toast(error.message, 'refused'); return; }
  const office = here.offices.find((o) => o.position === position) || { 'held by': ['person'] };
  const whom = h('select', {}, partyOptions(here.parties, office['held by']));
  dialog({ title: `The Vacant Office Of ${position}`, body: h('div', { class: 'stack' },
    h('p', { class: 'muted' }, `No ordinary rule can fill this office now. The residual decision “${here.continuity.residual}” fills it: a member of its body names the party.`), field('Who is to hold it', whom)),
    actions: [{ label: 'Fill it', run: async () => (await act(group, 'admit', { position, whom: whom.value, residual: 'yes' })).admitted }] });
}

async function enterElection(group, proposal) {
  let here;
  try { here = await hall(group); } catch (error) { toast(error.message, 'refused'); return; }
  const p = (here.legislation.proposals || []).find((x) => x.id === proposal);
  if (!p || !p.change.admit) { toast('The proposal is no longer open.', 'refused'); return; }
  await act(group, 'admit', { position: p.change.position, whom: p.change.admit, proposal });
}

export async function attestDialog(group, id) {
  let t;
  try { t = await api.get(`${api.group(group)}/tally/${encodeURIComponent(id)}`); } catch (error) { toast(error.message, 'refused'); return; }
  const outcome = h('select', {}, h('option', { value: 'passed' }, 'Passed'), h('option', { value: 'failed' }, 'Failed'));
  const tally = h('textarea', {}, t.text || '');
  tally.value = t.text || '';
  dialog({ title: 'The Outcome Of A Decision', body: h('div', { class: 'stack' },
    h('p', { class: 'muted' }, 'The ballots are kept as written and counted by no rule of the ground. A teller recounts them by the declared method; you attest what the outcome is and state the tally.'),
    h('div', { class: 'card' }, h('div', { class: 'caps' }, `The teller’s recount${t.method ? ` by ${t.method}` : ''}`),
      t.ok ? h('p', { style: 'margin-top:6px' }, t.text || 'No ballots are cast.') : h('p', { style: 'margin-top:6px' }, mark('fails', 'no recount'), ' ', t.reason || ''),
      (t.spoiled || []).length ? h('p', { class: 'small muted' }, `Set aside as spoiled: ${list(t.spoiled)}.`) : null),
    field('Outcome', outcome), field('Tally, as you state it', tally)),
    actions: [{ label: 'Attest', run: async () => (await act(group, 'attest', { proposal: id, outcome: outcome.value, tally: tally.value.trim(), ...(t.method ? { method: t.method } : {}) })).admitted }] });
}

// ---- entering, speaking, leaving ----------------------------------------------------------------------------------------------------
export function enterButtons(group, here) {
  const mine = new Set(here.you?.positions || []);
  const out = [];
  for (const o of here.offices) {
    if (mine.has(o.position) || !(o['held by'] || []).includes('person')) continue;
    const e = o.entry || {};
    // An application is offered where one member of a body admits, or where the charter says entry is on application; an office that is
    // assigned or elected is filled by its own rule, from within.
    const applies = e['on application'] || (e['decided by'] && here.decisions[e['decided by']] && here.decisions[e['decided by']].rule === 'any one');
    // Entering is the first thing to do for one who holds nothing here, and a lesser one for one who already holds a position.
    if (o.entry === 'open') out.push(h('button', { class: `button small${mine.size ? ' plain' : ''}`, type: 'button', onclick: () => act(group, 'join', { position: o.position }, { said: `You entered as ${o.position}.` }) }, `Enter as ${o.position}`));
    else if (applies)
      out.push(h('button', { class: `button small ${mine.size ? 'plain' : 'quiet'}`, type: 'button', onclick: () => act(group, 'request', { type: 'application', id: here.next.a, position: o.position }, { said: `Your application for ${o.position} is made.` }) }, `Apply to be ${o.position}`));
  }
  return out;
}

export function sayDialog(group) {
  const text = h('textarea', { placeholder: 'What you say is kept in the group’s record.' });
  dialog({ title: `Say Something In ${S.parties[group]?.label || group}`, body: field('Your words', text),
    actions: [{ label: 'Say it', run: async () => { if (!text.value.trim()) return false; return (await act(group, 'say', {}, { body: text.value.trim(), said: 'Said.' })).admitted; } }] });
}

export function leaveDialog(group, positions) {
  const which = h('select', {}, positions.map((p) => h('option', { value: p }, p)), positions.length > 1 ? h('option', { value: 'all' }, 'every position') : null);
  dialog({ title: `Leave ${S.parties[group]?.label || group}`, body: h('div', { class: 'stack' }, h('p', { class: 'muted' }, 'You leave with your record: what you did here stays in the group’s record, and yours to take.'), field('The position you leave', which)),
    actions: [{ label: 'Leave', run: async () => (await act(group, 'leave', { position: which.value })).admitted }] });
}

// A proposal to dissolve the group, with its reason: adopted under the constitutional rule, it ends the group, which then only winds up.
export function dissolveDialog(group, here) {
  const reason = h('textarea', { placeholder: 'Why the group should end.' });
  dialog({ title: `To Dissolve ${S.parties[group]?.label || group}`, body: h('div', { class: 'stack' },
    h('p', { class: 'muted' }, `A dissolution is proposed with its reason and adopted by “${here.charter['by level'].constitutional || 'the constitutional rule'}”. From its adoption the group takes only the acts that wind it up; its record stays.`),
    field('The reason', reason)),
    actions: [{ label: 'Propose the dissolution', run: async () => { if (!reason.value.trim()) return false;
      return (await act(group, 'propose', { id: here.next.p, level: 'constitutional', title: 'The dissolution of the group', 'change.dissolve': reason.value.trim() }, { said: 'The dissolution is proposed.' })).admitted; } }] });
}

// ---- an office filled by the one who may: an assignment, an admission, or a proposal that the body elect ----------------------------
export function seatDialog(group, here, office) {
  const whom = h('select', {}, partyOptions(here.parties, office['held by']));
  const e = office.entry || {};
  const decision = e['decided by'] ? here.decisions[e['decided by']] : null;
  const counted = decision && decision.rule !== 'any one';
  const note = e['assigned by'] ? `The ${e['assigned by']} assigns this position.` : counted ? `This position is entered by the decision “${e['decided by']}”: the ${decision.body} votes on a proposal that names the party.`
    : decision ? `Any one member of the ${decision.body} admits to this position.` : 'This position is entered by its own rule.';
  dialog({ title: `The Position Of ${office.position}`, body: h('div', { class: 'stack' }, h('p', { class: 'muted' }, note), field('Who', whom, 'Only parties this group already knows are listed; a person enters first as a visitor or applies.')),
    actions: [{ label: counted ? 'Propose' : 'Admit', run: async () => (counted
      ? await act(group, 'propose', { id: here.next.p, decision: e['decided by'], 'change.admit': whom.value, 'change.position': office.position }, { said: 'Proposed: the body now votes.' })
      : await act(group, 'admit', { position: office.position, whom: whom.value })).admitted }] });
}

// ---- a bill: the charter edited, judged as one writes, proposed -----------------------------------------------------------------------
export function billEditor(group, here) {
  const original = here.charter.charter;
  const edited = JSON.parse(JSON.stringify(original));
  const parts = partsOf(original);
  let part = parts.includes('purpose') ? 'purpose' : parts[0], judged = null, timer = 0;
  const title = h('input', { placeholder: 'A short title, as the statute book will keep it' });
  const editor = h('textarea', { class: 'mono', spellcheck: 'false' });
  const verdict = h('div', { class: 'stack' });
  const select = h('select', { onchange: () => { if (!take()) { select.value = part; return; } part = select.value; lay(); } },
    parts.map((p) => h('option', { value: p }, `${partTitle(p)} · ${here.charter.levels[p] || ''}`)));
  const lay = () => { editor.value = typeof edited[part] === 'string' ? edited[part] : pretty(edited[part]); };
  function take() {
    try { edited[part] = typeof original[part] === 'string' ? editor.value : JSON.parse(editor.value); editor.setCustomValidity(''); return true; }
    catch (error) { fill(verdict, h('p', {}, mark('fails', 'not JSON'), ' ', `This part does not read: ${error.message}`)); return false; }
  }
  async function judge() {
    if (!take()) { judged = null; return; }
    try { judged = await api.post('bill', { group, charter: edited }); } catch (error) { judged = null; fill(verdict, h('p', {}, mark('fails', 'refused'), ' ', error.message)); return; }
    clear(verdict);
    if (!judged.patch.length) { put(verdict, h('p', { class: 'muted' }, 'Nothing is changed yet. Edit a part of the charter; the bill is the difference.')); return; }
    if (!judged.applies) { put(verdict, h('p', {}, mark('fails', 'does not apply'), ' ', judged.why)); return; }
    put(verdict, 
      h('div', { class: 'row' }, judged.fault ? mark('fails', 'would be refused') : mark('holds', 'may be proposed'), levelTag(judged.level), h('span', { class: 'muted small' }, `changes ${list(judged.parts.map(partTitle))}`)),
      judged.fault ? h('p', {}, judged.fault) : null,
      h('p', { class: 'small muted' }, 'It may be adopted by ', list(judged.decisions.map((d) => `“${d.decision}” (${d.rule}${d.quorum ? `, quorum ${d.quorum}` : ''}, ${d.wait ? `after ${plural(d.wait, 'round')}` : 'at once'})`), 'or'), '.'),
      patchView(judged.patch));
  }
  editor.addEventListener('input', () => { clearTimeout(timer); timer = setTimeout(judge, 500); });
  lay();
  judge();
  dialog({ wide: true, title: `A Bill For ${S.parties[group]?.label || group}`,
    body: h('div', { class: 'stack' },
      h('p', { class: 'muted' }, 'A bill is the difference between the charter in force and the charter as you edit it. It is judged as you write: which parts it changes, the level they ask, and whether the group’s own law or the law it was formed under refuses it.'),
      h('div', { class: 'grid-2' }, field('Title', title), field('The part you edit', select)),
      field('The part, as the charter writes it', editor, 'Text for the purpose; JSON for the other parts.'),
      h('div', { class: 'card' }, h('div', { class: 'caps' }, 'As judged now'), h('div', { style: 'margin-top:8px' }, verdict))),
    actions: [{ label: 'Propose the bill', run: async () => {
      clearTimeout(timer);
      await judge();
      if (!judged || !judged.applies || !judged.patch.length) { toast('There is no change to propose yet.', 'refused'); return false; }
      if (!title.value.trim()) { toast('Give the bill a title.', 'refused'); title.focus(); return false; }
      return (await act(group, 'propose', { id: here.next.b, level: judged.level, title: title.value.trim(), 'change.patch': judged.patch }, { said: 'The bill is proposed.' })).admitted;
    } }] });
}

export function patchView(patch) {
  return h('div', { class: 'patch' }, (Array.isArray(patch) ? patch : []).map((op) => h('div', { class: `op ${op.op}` }, h('b', {}, op.op === 'test' ? 'was' : op.op), h('span', {}, op.path), h('span', {}, 'value' in op ? JSON.stringify(op.value) : (op.from || '')))));
}

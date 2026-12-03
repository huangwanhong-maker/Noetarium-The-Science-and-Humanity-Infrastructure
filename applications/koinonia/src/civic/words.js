// A charter told in words: each part of a charter read as sentences for someone who knows no field names. Nothing here decides
// anything; the charter's own text is beside every reading on the page.

import { list } from './ui.js';

const KINDS = { person: 'a person', operative: 'an agent', organisation: 'an organisation', group: 'a group', community: 'a group' };
const the = (x) => (x ? `the ${x}` : 'no one');

export function heldBy(kinds) {
  const ks = [...new Set((kinds || []).map((k) => KINDS[k] || k))];
  return ks.length ? list(ks, 'or') : 'no one';
}

export function entryWords(e) {
  if (!e) return 'by no rule';
  if (e === 'open') return 'open to anyone';
  if (e === 'founding') return 'at the founding only';
  if (typeof e === 'string') return e;
  if (e['decided by']) return `by the decision “${e['decided by']}”`;
  if (e['assigned by']) return `assigned by ${the(e['assigned by'])}`;
  if (e['sponsored by']) return `sponsored by a ${e['sponsored by']}`;
  if (e.after) return `after ${e.after}`;
  if (e['by lot among']) return `by lot among the ${e['by lot among']}s`;
  if (e['on application']) {
    const a = e['on application'];
    return 'on application' + (a && a.while ? ` while ${a.while}` : '') + (a && a['decided by'] ? `, by the decision “${a['decided by']}”` : '');
  }
  return JSON.stringify(e);
}

export function exitWords(x) {
  if (!x) return '';
  if (x === 'free') return 'left at will';
  if (typeof x === 'string') return x;
  if (x.notice) return `left with notice of ${x.notice}`;
  if (x['by the office']) return `ended by ${the(x['by the office'])}`;
  return JSON.stringify(x);
}

// How a position is entered, as a phrase that stands on its own: "open to anyone", "entered by the decision …".
export function entering(e) {
  const phrase = entryWords(e);
  return /^(open|assigned|sponsored|on application)/.test(phrase) ? phrase : `entered ${phrase}`;
}

export function officeWords(o) {
  const out = [[`held by ${heldBy(o['held by'])}`, entering(o.entry), exitWords(o.exit)].filter(Boolean).map((s) => s.charAt(0).toUpperCase() + s.slice(1)).join(' · ')];
  if (o.term) out.push(`A term of ${o.term} rounds${o['on expiry'] === 'holdover' ? ', held over until a successor enters' : ''}.`);
  if ((o['if vacant'] || []).length) out.push(`While it is vacant, ${list(o['if vacant'].map(the), 'or')} acts in it.`);
  return out;
}

const RULES = { 'any one': 'any one member decides', majority: 'a majority', 'two thirds': 'two thirds', unanimity: 'unanimity', attested: 'ballots as written, the outcome attested' };
const TEMPO = { operative: 'at once', deliberative: 'after a round', constitutional: 'after two rounds' };

export function decisionWords(name, d) {
  const parts = [`${the(d.body)}`, RULES[d.rule] || d.rule];
  if (d['count by']) parts.push(`counted by ${d['count by']}`);
  if (d.quorum) parts.push(`a quorum of ${d.quorum}`);
  if (d.tempo) parts.push(TEMPO[d.tempo] ? `decided ${TEMPO[d.tempo]}` : d.tempo);
  if (d['attested by']) parts.push(`attested by ${the(d['attested by'])}${d.method ? ` by ${d.method}` : ''}`);
  return `“${name}”: ${parts.join(', ')}.`;
}

// A formation rule (the engine's rule_json) as sentences.
export function ruleWords(r) {
  const out = [];
  const f = r.founders || {};
  const whoMay = f.who === 'anyone' ? 'anyone the group knows' : f.who === 'any position' ? 'anyone who holds a position here' : Array.isArray(f.who) ? list(f.who.map((p) => `a ${p}`), 'or') : 'its founders';
  out.push(`Founded by ${whoMay}${f['at least'] > 1 ? `, ${f['at least']} at least` : ''}.`);
  if (r.by === 'rule') out.push('Formed as of right: the record itself admits a petition that passes its examination once every founder has consented.');
  else if (r.by === 'office') out.push(`Decided by ${the(r.office || 'registrar')}, who admits, returns with what is to be mended, or declines with a reason.`);
  else out.push(`Decided by the count “${r.decision}”: the body votes on a proposal that names the petition.`);
  if ((r.requires || []).length) out.push(`Its charter must satisfy: ${r.requires.join('; ')}.`);
  if (r.limit !== null && r.limit !== undefined) out.push(`At most ${r.limit} at a time.`);
  if (r.term !== null && r.term !== undefined) out.push(`Formed for a term of ${r.term} rounds.`);
  if (r.binding === 'descendants') out.push('What it requires binds every group formed within it in turn.');
  else if (r.binding === 'formation') out.push('What it requires binds the formation alone.');
  else out.push('What it requires binds the new group’s own amendments.');
  return out;
}

const scalar = (v) => (typeof v === 'boolean' ? (v ? 'yes' : 'no') : Array.isArray(v) ? (v.length ? v.map(scalar).join(', ') : 'none') : v === null ? 'none' : typeof v === 'object' ? JSON.stringify(v) : String(v));

// A part of a charter as a list of sentences.
export function partWords(name, v) {
  if (v === null || v === undefined) return [];
  try {
    if (name === 'positions') return Object.entries(v).map(([p, o]) => `${p}: held by ${heldBy(o['held by'])}.`);
    if (name === 'boundary') return Object.entries(v).map(([p, o]) => `${p}: ${entering(o.entry)}; ${exitWords(o.exit)}${o.term ? `; a term of ${o.term} rounds${o['on expiry'] === 'holdover' ? ', held over' : ''}` : ''}${(o['if vacant'] || []).length ? `; while vacant ${list(o['if vacant'].map(the), 'or')} acts` : ''}.`);
    if (name === 'choice') {
      return v.map((r) => {
        const whoIs = r.who === 'anyone' ? 'Anyone' : `The ${r.who}`;
        const where = r.in ? ` (in ${list(r.in)})` : '';
        if (r.may) return `${whoIs} may ${list(r.may)}${where}.`;
        if (r.must) return `${whoIs} must ${list(r.must)}${r.when ? ` when ${r.when}` : ''}${r.within ? `, within ${r.within}` : ''}${r['or else'] ? `; or else ${r['or else']}` : ''}.`;
        if (r['must never']) return `${whoIs} must never ${list(r['must never'], 'or')}${where}.`;
        return JSON.stringify(r);
      });
    }
    if (name === 'bodies') return Object.entries(v).map(([b, o]) => `${b}: ${list((o.of || []).map((p) => `${p}s`))}${o.seats ? `, ${o.seats} seats at most` : ''}${o.size ? `, ${o.size} drawn` : ''}${o['drawn by lot'] ? ' by lot' : ''}.`);
    if (name === 'aggregation') return Object.entries(v).map(([n, d]) => decisionWords(n, d));
    if (name === 'amendment') {
      const out = ['operational', 'collective choice', 'constitutional'].filter((l) => v[l]).map((l) => `${l} rules are amended by “${v[l]}”.`);
      if ((v.entrenched || []).length) out.push(`Entrenched for the life of the group: ${list(v.entrenched)}.`);
      if (v.parts) out.push(Object.keys(v.parts).length ? `Levels declared for: ${Object.entries(v.parts).map(([p, l]) => `${p} (${l})`).join(', ')}.` : 'Every change is held to the level of the part it touches.');
      return out;
    }
    if (name === 'continuity') return v.residual ? [`An office that no ordinary rule can fill is filled by the decision “${v.residual}”.`] : [];
    if (name === 'tempi') return Object.entries(v).map(([k, n]) => (k === 'proposals lapse after' ? `A proposal lapses ${n} rounds after it is made.` : `${k}: waits ${n} round${n === 1 ? '' : 's'}.`));
    if (name === 'passports') {
      const from = { upstream: 'the groups it was formed within and those they witnessed', witnessed: 'issuers whose head a notary it recognises witnessed', recognised: 'issuers it recognises' }[v['accepted from']] || (Array.isArray(v['accepted from']) ? list(v['accepted from']) : v['accepted from']);
      const out = [`Passports are accepted from ${from}.`, `Facts about other records are reported by ${the(v['status by'])}${v['status also by'] === 'upstream' ? ', and by the groups it was formed within' : ''}.`];
      if ((v.require || []).length) out.push(`A passport must state its holder’s ${list(v.require)}.`);
      return out;
    }
    if (name === 'claims') return [`Claims go to ${the(v.route)}, decided by “${v['decided by']}”${v.review ? `, reviewed by ${the(v.review)}` : ''}; outsiders ${v.outsiders ? 'may' : 'may not'} claim.`];
    if (name === 'formation') {
      const out = [`The register is kept by ${the(v.registrar)}${v.review ? `; a refusal is reviewed by ${the(v.review)}` : ''}.`];
      if (v.term) out.push(`A petition is decided within ${v.term} rounds${v.silence ? `; past that, ${v.silence === 'review' ? 'the review body decides' : 'it stands admitted when its petitioner presses the rule'}` : ''}.`);
      out.push(`It forms: ${list(Object.keys(v.kinds || {}))}.`);
      return out;
    }
    if (name === 'routes') {
      const out = [];
      if (v.applications) out.push(`Applications are answered within ${v.applications.term} rounds${v.applications.review ? `, reviewed by ${the(v.applications.review)}` : ''}.`);
      if (v.questions) out.push(`Questions go to ${the(v.questions.body)}, on ${list(v.questions.subjects || [])}; rulings stand as precedent.`);
      if (v.petitions) out.push(`Petitions: ${Object.entries(v.petitions).map(([k, r]) => `${k} (${r.by}${r.within ? ` within ${r.within}` : ''})`).join(', ')}.`);
      return out;
    }
    if (name === 'holdings') return Object.entries(v).map(([n, o]) => `${n}: ${o.kind || 'a holding'}, kept by ${the(o.custodian)}, ${o.visibility === 'public' ? 'shown to anyone' : `shown to ${o.visibility || 'members'}`}.`);
    if (name === 'access') return (v.norms || []).map((n) => `${n.who === 'anyone' ? 'Anyone' : typeof n.who === 'string' ? `A ${n.who}` : 'Its custodian'} may ${n.may} the ${n.object}${n.quota ? `, up to ${n.quota}` : ''}.`);
    if (name === 'receiving') return [`It receives ${v['per round']} ${v.unit} a round.`];
    if (name === 'circulation') return [`What circulates: ${list(v)}.`];
    if (name === 'preserved') return v.map((x) => `Preserved: ${x}.`);
    if (name === 'scope') return [`It governs ${list(v.governs || [])}; it leaves ${list(v.leaves || [])}.`];
    if (name === 'records') return [`Kept: ${list(v.captured || [])}; retained ${v.retention || 'by its policy'}.`];
    if (name === 'work') return Object.entries(v.kinds || {}).map(([k, w]) => `${k}: posted by ${list((w['posted by'] || []).map(the))}, taken by ${w['taken by']}, ${w.takers} at a time${w.term ? `, within ${w.term} rounds` : ''}.`);
    if (name === 'scenes') return Object.entries(v).map(([n, s]) => `${n}: ${list(s.acts || [])}.`);
    if (name === 'custody') return [`Its powers: ${Object.entries(v.powers || {}).map(([p, w]) => `${p} (${list(w)})`).join(', ') || 'none'}.`];
    if (name === 'external') return [`Its card is ${v.card ? 'public' : 'not shown'}${(v.envoys || []).length ? `; it speaks outside through its ${list(v.envoys)}` : ''}.`];
    if (name === 'payoff') return [`Returns by ${v.returns?.basis || 'none'}; sanctions: ${list(v.sanctions || [])}.`];
  } catch {
    /* a part of an unusual shape: told plainly below */
  }
  if (typeof v !== 'object') return [scalar(v)];
  if (Array.isArray(v)) return v.map(scalar);
  return Object.entries(v).map(([k, x]) => `${k}: ${scalar(x)}`);
}

// The parts of a charter in the order a reader meets them.
export const PART_ORDER = ['purpose', 'positions', 'boundary', 'bodies', 'aggregation', 'choice', 'amendment', 'continuity', 'tempi', 'formation', 'passports', 'claims', 'routes',
  'work', 'holdings', 'access', 'receiving', 'circulation', 'scenes', 'records', 'custody', 'external', 'scope', 'payoff', 'preserved', 'conversions'];
export const PART_TITLE = { aggregation: 'decisions', boundary: 'entry and exit', choice: 'who may do what', tempi: 'tempo', access: 'norms of access', passports: 'passports and status' };
export const partTitle = (p) => PART_TITLE[p] || p;
export function partsOf(charter) {
  const keys = Object.keys(charter).filter((k) => !['format', 'name', 'order'].includes(k));
  return [...PART_ORDER.filter((k) => keys.includes(k)), ...keys.filter((k) => !PART_ORDER.includes(k))];
}

// A kind of posted work told in one sentence: who posts it, how it is taken and held, where it is delivered, who reviews it and who
// accepts it.
export function workWords(kind, w) {
  const parts = [`posted by ${list((w['posted by'] || []).map(the), 'or')}`,
    w['taken by'] === 'award' ? 'taken by an offer that an office awards' : 'taken by a commitment of the taker’s own',
    `held by ${w.takers || 1} at a time${w.term ? ` for ${w.term} rounds` : ''}`];
  if (w.deliverable && w.deliverable.within) parts.push(`delivered as a ${w.deliverable.kind || 'document'} within the ${w.deliverable.within}`);
  const by = w.review && w.review.by;
  if (by && by !== 'none') parts.push(`reviewed by ${by === 'another origin' || by === 'another provider' ? by : the(by)}${(w.review.verdicts || []).length ? `, who says ${list(w.review.verdicts, 'or')}` : ''}`);
  if (w['accepted by']) parts.push(`accepted by ${the(w['accepted by'])}`);
  return `${kind.charAt(0).toUpperCase()}${kind.slice(1)}: ${parts.join('; ')}.`;
}

// An act of access in the past tense, for the list of what was lately reached.
export const REACHED = { consult: 'consulted', use: 'used', deposit: 'deposited to', modify: 'wrote a new version of', lend: 'lent', withdraw: 'withdrew' };

// What a piece of work on a desk asks, as a glyph and a verb.
export const WORK = {
  consent: ['✓', 'Consent'], revise: ['✎', 'Revise'], decide: ['§', 'Decide'], vote: ['◉', 'Vote'], adopt: ['❖', 'Adopt'], attest: ['✦', 'Attest'], fill: ['＋', 'Fill'],
  admit: ['❖', 'Admit'], answer: ['↵', 'Answer'], review: ['◎', 'Review'], take: ['→', 'Take'], deliver: ['↑', 'Deliver'], check: ['✓', 'Check'], accept: ['✓', 'Accept'],
  award: ['❖', 'Award'], offer: ['→', 'Offer'],
};

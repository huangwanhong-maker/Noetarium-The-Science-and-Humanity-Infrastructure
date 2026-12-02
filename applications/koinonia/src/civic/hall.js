// A hall: one group as a page. Who sits in it and in which office; its chamber, where its law is made; its charter told in words, each
// part with its level; what it holds, read and written under its norms of access; the work it has posted, through its whole life; what
// it forms and what was formed within it; what keeps it going; and its record, act by act, with seals.

import * as api from './api.js';
import { S, href, act } from './app.js';
import { h, who, mark, levelTag, plural, pretty, short, when, cap, list, fill } from './ui.js';
import { officeWords, partWords, partsOf, partTitle, ruleWords, workWords, REACHED } from './words.js';
import { workRow, workButtons, billEditor, patchView, enterButtons, sayDialog, leaveDialog, seatDialog, petitionDialog, fillDialog, dissolveDialog,
  consultDialog, keepDialog, postWorkDialog, actDialog } from './actions.js';

// Every part a hall may have; one that a group has nothing to show in (no holding shown to the reader, no kind of work declared) is left out.
const SECTIONS = [['you', 'You Here'], ['offices', 'People And Offices'], ['chamber', 'The Chamber'], ['charter', 'The Charter'], ['holdings', 'What It Holds'], ['work', 'Posted Work'],
  ['within', 'Groups Within'], ['continuity', 'Continuity'], ['record', 'The Record']];
const AIM = { consult: 'Consult', modify: 'Write a new version', use: 'Use', lend: 'Lend', withdraw: 'Withdraw' };
const WORK_STATE = { open: 'awaits', waiting: 'awaits', taken: 'open', delivered: 'open', reviewed: 'open', returned: 'fails', lapsed: 'fails', accepted: 'holds', ended: 'closed', withdrawn: 'closed' };

export async function show(root, r) {
  const name = r.parts[0];
  let data = await api.get(api.group(name), { as: S.me });
  let open = new Set();   // the articles and enactments a reader has opened, kept across refreshes

  function draw() {
    const d = data, me = d.you || {};
    const may = (kind) => (me.acts || []).includes(kind);
    const lineage = d.lineage || [];

    // ---- the head ----
    const head = h('div', { class: 'hall-head' },
      h('div', {},
        h('div', { class: 'crumbs' }, h('a', { href: '#/' }, 'The society'), lineage.map((l) => [h('span', { class: 'sep' }, '›'), h('a', { href: href('g', l) }, l)]), h('span', { class: 'sep' }, '›'), h('span', {}, d.name)),
        h('h1', {}, d.label || d.name),
        h('div', { class: 'row', style: 'margin-top:10px' }, h('span', { class: 'kind' }, d.root ? 'the place itself, a host' : `a ${d.kind}`),
          d.continuity.ended ? mark('closed', 'ended') : mark('holds', 'standing'),
          lineage.length ? h('span', { class: 'muted small' }, `formed within ${lineage[lineage.length - 1]}`) : null,
          d.formation.ends !== null && d.formation.ends !== undefined ? mark('awaits', `ends at round ${d.formation.ends}`) : null,
          h('span', { class: 'muted small' }, `round ${d.turn} · ${plural(d.acts, 'act')} in its record`)),
        d.purpose ? h('p', { class: 'purpose' }, d.purpose) : null),
      youCard(d, me));

    // ---- people and offices ----
    const offices = h('section', { id: 'offices' }, h('h2', {}, 'People And Offices', h('span', { class: 'count' }, d['holders shown'] ? plural(d.members.length, 'party', 'parties') + ' hold positions' : 'holders are shown to members')),
      h('p', { class: 'about' }, 'Each position with who may hold it, how it is entered and left, and who holds it now. An office that is vacant says who acts in it meanwhile.'),
      h('div', { class: 'offices' }, d.offices.map((o) => {
        const e = o.entry || {};
        const decision = e['decided by'] ? d.decisions[e['decided by']] : null;
        const canSeat = !me.stranger && ((e['assigned by'] && (me.positions || []).includes(e['assigned by'])) || (decision && (decision.members || []).includes(S.me) && (decision.rule !== 'any one' ? may('propose') : may('admit'))));
        return h('div', { class: `office${o.vacant && e !== 'open' ? ' vacant' : ''}` },
          h('h4', {}, o.position),
          h('div', { class: 'people' }, o.holders.length ? o.holders.map((p) => h('span', { class: `chip${p.party === S.me ? ' me' : ''}` }, who(p.party, S.parties, S.me)))
            : (e === 'open' ? h('span', { class: 'muted small' }, 'no one yet') : mark('awaits', 'vacant'))),
          o.acting.map((a) => h('div', { class: 'small' }, mark('awaits', a.how), ' ', who(a.party, S.parties, S.me))),
          officeWords(o).map((s) => h('div', { class: 'rule' }, s)),
          canSeat ? h('div', { class: 'row' }, h('button', { class: 'button small quiet', type: 'button', onclick: () => seatDialog(name, d, o) }, decision && decision.rule !== 'any one' ? 'Propose a holder' : 'Admit a holder')) : null);
      })));

    // ---- the chamber ----
    const bills = d.legislation.bills || [], enacted = d.legislation.enactments || [], others = d.legislation.proposals || [];
    const chamber = h('section', { id: 'chamber' }, h('h2', {}, 'The Chamber', h('span', { class: 'count' }, `${plural(bills.length, 'bill')} open · ${plural(enacted.length, 'enactment')}`)),
      h('p', { class: 'about' }, 'The group makes its own law here. A bill is a change to the charter, judged when it is proposed and again when it is adopted; each part of the charter is changed by the decision its level asks.'),
      may('propose') ? h('div', { class: 'row', style: 'margin-bottom:14px' }, h('button', { class: 'button', type: 'button', onclick: () => billEditor(name, d) }, 'Draft a bill')) : null,
      bills.length ? h('div', { class: 'stack' }, bills.map((b) => billCard(b, d, name))) : h('div', { class: 'empty' }, h('strong', {}, 'No bill is open.'), may('propose') ? 'Draft one from the charter: the bill is the difference you make.' : 'Those who may propose here draft bills from the charter.'),
      others.length ? h('div', { style: 'margin-top:18px' }, h('div', { class: 'caps' }, 'Other proposals before its bodies'),
        h('div', { class: 'stack', style: 'margin-top:8px' }, others.map((p) => h('div', { class: 'bill' },
          h('h4', {}, p.change.form ? 'To admit a petition to form a group' : p.change.admit ? `To admit ${p.change.admit} as ${p.change.position}` : p.change.dissolve ? 'To dissolve the group' : `Proposal ${p.id}`),
          h('div', { class: 'meta' }, h('span', {}, `decided by “${p.decision}”`), h('span', {}, 'by ', who(p.author, S.parties, S.me)), h('span', {}, `${plural(p.votes, 'ballot')} cast`), p.decidable ? mark('holds', 'carried') : mark('awaits', 'open')),
          h('div', { class: 'row' }, (me.work || []).filter((w) => w.id === p.id).flatMap((w) => workButtons(name, w)),
            p.change.form ? h('button', { class: 'button small quiet', type: 'button', onclick: () => petitionDialog(name, p.change.form) }, 'Read the petition') : null))))) : null,
      enacted.length ? h('div', { style: 'margin-top:22px' }, h('div', { class: 'caps' }, 'The statute book'),
        h('div', { class: 'stack', style: 'margin-top:8px' }, [...enacted].reverse().map((e) => {
          const key = `e${e.number}`;
          return h('details', { class: 'bill', open: open.has(key), ontoggle: (ev) => (ev.target.open ? open.add(key) : open.delete(key)) },
            h('summary', { style: 'cursor:pointer' }, h('b', {}, `${e.number}. ${e.title || `Proposal ${e.proposal}`}`), ' ', levelTag(e.level), ' ',
              h('span', { class: 'muted small' }, `round ${e.turn} · “${e.decision}” · ${e.favour === 'passed' ? 'attested passed' : `${e.favour} of ${e.total}`} · adopted by `), who(e.by, S.parties, S.me)),
            h('div', { class: 'stack', style: 'margin-top:10px' },
              e.change === null ? h('p', { class: 'small muted' }, 'Its text is shown to those the charter shows these parts to.') : (e['by patch'] ? patchView(e.change) : h('p', { class: 'mono' }, String(e.change))),
              h('p', { class: 'small muted' }, 'The charter after it: ', h('span', { class: 'mono' }, short(e.charter, 16)), ' · act ', String(e.place + 1), ' of the record')));
        }))) : null);

    // ---- the charter ----
    const c = d.charter.charter;
    const charter = h('section', { id: 'charter' }, h('h2', {}, 'The Charter', h('span', { class: 'count' }, h('span', { class: 'mono' }, short(d.charter.digest, 12)), ` · ${plural(d.charter.enactments, 'enactment')}`)),
      h('p', { class: 'about' }, 'The charter in force, part by part, in words. Each part bears the level at which it is amended; what is entrenched is changed by no amendment.',
        d.withheld.length ? ` Not shown to you: ${list(d.withheld.map(partTitle))}.` : ''),
      h('div', { class: 'row', style: 'margin-bottom:6px' }, ['operational', 'collective choice', 'constitutional'].map((l) => [levelTag(l), h('span', { class: 'small muted' }, d.charter['by level'][l] ? `“${d.charter['by level'][l]}”` : 'no rule')]),
        (d.charter.entrenched || []).length ? h('span', { class: 'small muted' }, `· entrenched: ${list(d.charter.entrenched)}`) : null),
      h('div', { class: 'card' }, partsOf(c).map((part) => {
        const words = part === 'purpose' ? [String(c[part])] : partWords(part, c[part]);
        const key = `c${part}`;
        return h('div', { class: 'article' },
          h('h4', {}, partTitle(part)),
          h('ul', { class: 'body' }, words.length ? words.slice(0, open.has(key) ? words.length : 6).map((s) => h('li', {}, s)) : h('li', { class: 'faint' }, 'Nothing is declared here.'),
            words.length > 6 && !open.has(key) ? h('li', { class: 'faint' }, `and ${words.length - 6} more`) : null),
          d.charter.levels[part] ? levelTag(d.charter.levels[part]) : h('span'),
          part === 'purpose' ? null : h('details', { open: open.has(key), ontoggle: (ev) => { const was = open.has(key); if (ev.target.open) open.add(key); else open.delete(key); if (was !== ev.target.open && words.length > 6) draw(); } },
            h('summary', {}, 'As the charter writes it'), h('pre', {}, pretty(c[part]))));
      })));

    // ---- what it holds ----
    const held = d.profile.holdings || [], access = me.access || [];
    // Every kind of act the reader may take here: what the choice rules give their positions, and the acts of access a norm speaks of.
    const every = [...new Set([...(me.acts || []), ...access.filter((e) => e.covered).map((e) => e.aim)])];
    const reach = (x, e) => (e.aim === 'consult' ? consultDialog(name, x.id) : e.aim === 'modify' ? keepDialog(name, x.id)
      : actDialog(name, every, { kind: e.aim, fields: { holding: x.id, ...(e.aim === 'lend' ? { to: '', until: '' } : { purpose: '' }), ...(x.unit ? { amount: '1' } : {}) } }));
    const holdings = held.length || access.length ? h('section', { id: 'holdings' }, h('h2', {}, 'What It Holds', h('span', { class: 'count' }, plural(held.length, 'holding'))),
      h('p', { class: 'about' }, 'What the group keeps, each with its custodian and who may see it. Its norms of access, a part of the charter, say who may consult, use, deposit, change, lend or withdraw each. Every such act is in the record with the norm that admitted it.'),
      held.length ? h('div', { class: 'offices' }, held.map((x) => {
        const mine = access.filter((e) => e.holding === x.id && !e.fresh && e.covered);
        const within = access.find((e) => e.fresh && e.within === x.id && e.decision && e.decision.permitted);
        return h('div', { class: 'rulecard holding' },
          h('h4', {}, x.id),
          h('div', { class: 'row small' }, h('span', { class: 'kind' }, x.kind), mark(x.visibility === 'public' ? 'holds' : 'open', x.visibility === 'public' ? 'shown to anyone' : `shown to ${x.visibility}`),
            x.pending ? mark('awaits', 'awaits its check') : null, x.withdrawn ? mark('closed', 'withdrawn') : null),
          h('p', { class: 'small muted' }, x.within ? `within the ${x.within} · ` : '', 'kept by ', x.office ? `the ${x.custodian}` : who(x.custodian, S.parties, S.me),
            x.depositor ? [' · deposited by ', who(x.depositor, S.parties, S.me)] : null, x.versions ? ` · ${plural(x.versions, 'earlier version')}` : '',
            x.unit ? ` · ${x.available !== undefined ? x.available : x.quantity} ${x.unit} available` : ''),
          x.source ? h('p', { class: 'small' }, x.source, x.licence ? h('span', { class: 'faint' }, ` · ${x.licence}`) : null) : null,
          x.digest ? h('p', { class: 'small faint mono', title: `sha-256 ${x.digest}` }, `sha-256 ${short(x.digest, 16)}`) : null,
          mine.length || within ? h('div', { class: 'row' },
            mine.filter((e) => AIM[e.aim] && (e.decision.permitted || (e.decision.unmet || []).length)).map((e) => h('button', { class: `button small ${e.aim === 'consult' ? '' : 'quiet'}`, type: 'button',
              title: e.decision.permitted ? `by the norm “${e.decision.norm}”` : e.decision.reason, onclick: () => reach(x, e) }, AIM[e.aim])),
            within ? h('button', { class: 'button small quiet', type: 'button', title: `by the norm “${within.decision.norm}”`, onclick: () => keepDialog(name, '', x.id, within.kind || 'holding') }, `Deposit a ${within.kind || 'holding'} within it`) : null) : null,
          mine.length ? h('details', {}, h('summary', { class: 'small muted' }, 'The norms that speak of it'),
            h('ul', { class: 'small', style: 'margin-top:6px;display:grid;gap:3px' }, [...new Set(mine.flatMap((e) => e.norms || []))].map((s) => h('li', {}, s)))) : null);
      })) : h('div', { class: 'empty' }, h('strong', {}, 'Nothing is shown to you here.'), 'A group shows its public holdings to anyone, and the rest to its members or to an office.'),
      (d.reached || []).length ? h('div', { style: 'margin-top:18px' }, h('div', { class: 'caps' }, 'Lately reached'),
        h('ul', { class: 'stack small', style: 'gap:4px;margin-top:8px' }, [...d.reached].reverse().map((a) => h('li', {}, who(a.bearer || a.author, S.parties, S.me), a.aim === 'deposit' ? ` deposited ${a.holding}` : ` ${REACHED[a.aim] || a.aim} the ${a.holding}`,
          a.purpose ? `, ${a.purpose}` : '', h('span', { class: 'faint' }, ` · round ${a.turn} · by the norm “${a.norm}”`))))) : null) : null;

    // ---- posted work ----
    const declared = Object.entries((c.work && c.work.kinds) || {}), posted = d.work || [];
    const posts = declared.some(([, w]) => (w['posted by'] || []).some((p) => (me.positions || []).includes(p)));
    const work = declared.length || posted.length ? h('section', { id: 'work' }, h('h2', {}, 'Posted Work',
        h('span', { class: 'count' }, `${plural(posted.filter((i) => !['accepted', 'withdrawn', 'ended'].includes(i.state)).length, 'item')} in hand · ${posted.length} posted`)),
      h('p', { class: 'about' }, 'Work the group posts for its members to take. The charter declares the life of each kind: who posts it, how it is taken, where it is delivered, who reviews it and who accepts it. Every step is an act of the record.'),
      declared.length ? h('ul', { class: 'stack small', style: 'gap:4px;margin-bottom:12px;max-width:74ch' }, declared.map(([k, w]) => h('li', {}, workWords(k, w)))) : null,
      posts ? h('div', { class: 'row', style: 'margin-bottom:14px' }, h('button', { class: 'button', type: 'button', onclick: () => postWorkDialog(name) }, 'Post an item')) : null,
      posted.length ? h('div', { class: 'stack' }, [...posted].reverse().map((i) => {
        const ids = new Set([i.id, ...(i.takings || []).map((t) => t.commitment)]);
        const mine = (me.work || []).filter((w) => ids.has(w.id) && ['take', 'deliver', 'review', 'accept', 'check', 'award'].includes(w.kind));
        const last = (i.deliveries || [])[(i.deliveries || []).length - 1];
        return h('div', { class: 'bill item' },
          h('h4', {}, i.matter || i.id, ' ', h('span', { class: 'kind small' }, `a ${i.kind}`), ' ', h('span', { class: 'muted small mono' }, i.id)),
          h('div', { class: 'meta' }, mark(WORK_STATE[i.state] || 'open', i.state), h('span', {}, 'posted by ', who(i.poster, S.parties, S.me)),
            (i.takings || []).length ? h('span', {}, 'taken by ', i.takings.map((t, n) => [n ? ', ' : '', who(t.taker, S.parties, S.me)])) : null,
            i.due !== null && i.due !== undefined ? h('span', {}, `due by round ${i.due}`) : null, i.overdue ? mark('fails', 'overdue') : null),
          last ? h('p', { class: 'small' }, 'Delivered: ', h('b', {}, last.artefact), ' by ', who(last.by, S.parties, S.me), last.check && last.check !== 'none' ? ` · its check ${last.check}` : '',
            (i.reviews || []).map((r) => [' · ', who(r.by, S.parties, S.me), ' says ', h('b', {}, r.verdict)])) : null,
          h('div', { class: 'row' }, mine.flatMap((w) => workButtons(name, w)),
            last && i['deliver within'] && !me.stranger ? h('button', { class: 'button small quiet', type: 'button', onclick: () => consultDialog(name, last.artefact) }, 'Read what was delivered') : null,
            i.poster === S.me && ['open', 'waiting'].includes(i.state) ? h('button', { class: 'button small plain', type: 'button', onclick: () => act(name, 'cancel', { item: i.id }, { said: 'The item is withdrawn.' }) }, 'Withdraw it') : null));
      })) : h('div', { class: 'empty' }, h('strong', {}, 'No work is posted.'), posts ? 'Post an item: whoever may take it sees it on their desk.' : 'Those whose position posts a kind of work post items here.')) : null;

    // ---- groups within ----
    const f = d.formation, kinds = Object.values(f.rules.kinds || {});
    const within = h('section', { id: 'within' }, h('h2', {}, 'Groups Within', h('span', { class: 'count' }, `${plural(f.register.length, 'group')} formed · ${plural(f.petitions.length, 'petition')} open`)),
      h('p', { class: 'about' }, kinds.length ? 'What may be formed within this group, by whom and how it is decided. A petition carries a whole draft charter and its first holders, and is examined against the rule of its kind.'
        : 'This group forms no groups within itself: its charter declares no formation.'),
      f.origin ? h('div', { class: 'card', style: 'margin-bottom:12px' }, h('div', { class: 'caps' }, 'What this group was formed under'),
        h('p', { class: 'small', style: 'margin-top:6px' }, `Formed within ${f.origin.within} as a ${f.origin.kind}, by the petition ${f.origin.item}; its certificate bears the seal `, h('span', { class: 'mono' }, short(f.origin.seal, 14)), '.'),
        (f.origin.requirements || []).length ? h('p', { class: 'small muted' }, 'Its own amendments must keep: ', h('span', { class: 'mono' }, f.origin.requirements.join(' · '))) : null) : null,
      kinds.length ? h('div', { class: 'offices' }, kinds.map((k) => h('div', { class: 'rulecard' },
        h('h4', {}, k.kind), k.note ? h('p', { class: 'small muted' }, k.note) : null, h('ul', {}, ruleWords(k).map((s) => h('li', {}, s))), h('div', { class: 'production' }, k.production),
        h('div', { class: 'row' }, h('a', { class: 'button small quiet', href: `#/found?in=${encodeURIComponent(name)}&kind=${encodeURIComponent(k.kind)}` }, `Form a ${k.kind} here`))))) : null,
      f.petitions.length ? h('div', { style: 'margin-top:18px' }, h('div', { class: 'caps' }, 'Petitions open'),
        h('div', { class: 'stack', style: 'margin-top:8px' }, f.petitions.map((p) => h('div', { class: 'bill' },
          h('h4', {}, p.name, ' ', h('span', { class: 'kind small' }, `a ${p.kind}`)),
          h('div', { class: 'meta' }, mark('awaits', p.status), h('span', {}, 'by ', who(p.author, S.parties, S.me)), h('span', {}, `decided by ${p['decided by'] === 'rule' ? 'the record itself' : `“${p['decided by']}”`}`),
            p.examination ? (p.examination.passes ? (p.examination.complete ? mark('holds', 'examination passes') : mark('awaits', `awaits ${list(p.examination.awaiting)}`)) : mark('fails', plural(p.examination.findings.length, 'finding'))) : null,
            p.overdue ? mark('fails', 'overdue') : null),
          h('div', { class: 'row' }, h('button', { class: 'button small quiet', type: 'button', onclick: () => petitionDialog(name, p.id) }, 'Read it'),
            (me.work || []).filter((w) => w.id === p.id && w.kind === 'consent').flatMap((w) => workButtons(name, w).slice(0, 1))))))) : null,
      f.register.length ? h('div', { style: 'margin-top:18px' }, h('div', { class: 'caps' }, 'The register'),
        h('table', { class: 'plain', style: 'margin-top:6px' }, h('thead', {}, h('tr', {}, ['Group', 'Kind', 'Admitted', 'First holders', 'Standing'].map((t) => h('th', {}, t)))),
          h('tbody', {}, f.register.map((g) => h('tr', {},
            h('td', {}, S.society.groups.some((x) => x.name === g.name && x.hosted !== false) ? h('a', { href: href('g', g.name) }, g.name) : g.name),
            h('td', { class: 'kind' }, g.kind),
            h('td', {}, `round ${g.turn}, by ${g.by === 'rule' ? 'rule' : g.by === 'office' ? 'its registrar' : g.by === 'decision' ? 'the body’s count' : g.by}`),
            h('td', {}, g.holders.map((x, i) => [i ? ', ' : '', who(x.party, S.parties, S.me), h('span', { class: 'muted' }, ` ${x.position}`)])),
            h('td', {}, g.status === 'founded' ? mark('holds', 'founded') : g.status === 'ended' ? mark('closed', 'ended') : mark('awaits', 'admitted'))))))) : null);

    // ---- continuity ----
    const k = d.continuity;
    const continuity = h('section', { id: 'continuity' }, h('h2', {}, 'Continuity', h('span', { class: 'count' }, k.stalls.length ? plural(k.stalls.length, 'stall') : 'nothing is stalled')),
      h('p', { class: 'about' }, 'What could stop the group, and the remedy its own charter gives: an office with no one to fill it, a body with no member, an item no one may answer.'),
      h('div', { class: 'row', style: 'margin-bottom:10px' }, k.viable ? mark('holds', 'its charter can keep itself staffed') : mark('fails', 'its charter cannot keep itself staffed'),
        k.residual ? h('span', { class: 'small muted' }, `residual decision: “${k.residual}”`) : h('span', { class: 'small muted' }, 'no residual decision is declared')),
      (k.findings || []).map((x) => h('p', { class: 'small' }, mark('fails', 'viability'), ' ', x)),
      k.stalls.length ? h('div', { class: 'stack' }, k.stalls.map((s) => h('div', { class: 'stall' }, h('b', {}, cap(s.matter)), ` ${s.id}: ${s.waits}. `, h('span', { class: 'muted' }, `Remedy: ${s.remedy}.`),
        s.matter === 'office' && (me.work || []).some((w) => w.kind === 'fill' && w.id === s.id) ? h('div', { class: 'row', style: 'margin-top:8px' }, h('button', { class: 'button small', type: 'button', onclick: () => fillDialog(name, s.id) }, 'Fill it')) : null)))
        : h('div', { class: 'empty' }, h('strong', {}, 'Nothing is stalled.'), 'Every office that matters is held or acted in, and every open matter has someone who may answer it.'),
      may('propose') && !k.ended && !d.root ? h('div', { class: 'row', style: 'margin-top:14px' }, h('span', { class: 'small muted' }, 'A group ends at the term it was formed for, or by its own decision.'),
        h('button', { class: 'button small plain', type: 'button', onclick: () => dissolveDialog(name, d) }, 'Propose its dissolution')) : null);

    // ---- the record ----
    const record = h('section', { id: 'record' }, h('h2', {}, 'The Record', h('span', { class: 'count' }, `${plural(d.acts, 'act')} · head `, h('span', { class: 'mono' }, short(d.head.root, 12)))),
      h('p', { class: 'about' }, 'Every act the group admitted, in order, each sealed over the one before it. The latest are shown; the whole record replays from its founding.',
        d['reports through'] ? ` Facts about other records are reported here through ${d['reports through']}.` : ''),
      h('ol', { class: 'record' }, [...d.record].reverse().map((a) => h('li', {}, h('span', { class: 'n' }, String(a.n)), h('span', {}, a.text, a.when ? h('span', { class: 'faint small' }, ` · ${when(a.when)}`) : null),
        h('span', { class: 'seal', title: `seal ${a.seal}` }, short(a.seal, 10))))));

    const you = h('section', { id: 'you' }, h('h2', {}, 'You Here'),
      me.stranger ? h('p', { class: 'about' }, 'This group does not know you yet. Enter by a position that is open, or apply for one that is decided; the node makes you known to it when you do.')
        : h('p', { class: 'about' }, (me.positions || []).length ? `You hold ${list(me.positions)} here.` : 'You are known here and hold no position.'),
      (me.work || []).length ? h('div', { class: 'card' }, h('div', { class: 'caps' }, 'What awaits you here'), me.work.map((w) => workRow(name, w))) : null,
      h('div', { class: 'row', style: 'margin-top:12px' }, enterButtons(name, d),
        may('say') ? h('button', { class: 'button small plain', type: 'button', onclick: () => sayDialog(name) }, 'Say something') : null,
        (me.positions || []).length ? h('button', { class: 'button small plain', type: 'button', onclick: () => leaveDialog(name, me.positions) }, 'Leave a position') : null,
        every.length ? h('button', { class: 'button small plain', type: 'button', title: 'Any act your positions permit, written as the record keeps it', onclick: () => actDialog(name, every) }, 'Another act…') : null),
      (d.works || []).length ? h('div', { class: 'card', style: 'margin-top:12px' }, h('div', { class: 'caps' }, 'Works of this group'), d.works.map((w) => h('p', { class: 'small' }, h('a', { href: w.href }, w.title), w.note ? h('span', { class: 'muted' }, ` · ${w.note}`) : null))) : null);

    const sections = { you, offices, chamber, charter, holdings, work, within, continuity, record };
    const shown = SECTIONS.filter(([id]) => sections[id]);
    const scrollTop = window.scrollY;
    fill(root, head, h('div', { class: 'hall' },
      h('nav', { class: 'sections', 'aria-label': 'Parts of the hall' }, shown.map(([id, label]) => h('a', { href: `#${id}`, dataset: { to: id }, onclick: (e) => { e.preventDefault(); document.getElementById(id)?.scrollIntoView({ behavior: 'smooth', block: 'start' }); } },
        label, id === 'you' && (me.work || []).length ? h('span', { class: 'badge' }, String(me.work.length)) : id === 'continuity' && k.stalls.length ? h('span', { class: 'badge' }, String(k.stalls.length)) : null))),
      h('div', {}, shown.map(([id]) => sections[id]))));
    return scrollTop;
  }

  function youCard(d, me) {
    if (!S.me) return null;
    return h('div', { class: 'you' }, h('h3', {}, 'You here'),
      me.stranger ? h('p', {}, 'Not yet known to this group.') : h('p', {}, who(S.me, S.parties, S.me), (me.positions || []).length ? ` · ${me.positions.join(', ')}` : ' · no position'),
      (me.acting || []).length ? h('p', { class: 'small' }, mark('awaits', 'acting'), ` in ${list(me.acting)}`) : null,
      (me.work || []).length ? h('p', { class: 'small', style: 'margin-top:6px' }, mark('open', plural(me.work.length, 'matter')), ' await you here') : h('p', { class: 'small muted', style: 'margin-top:6px' }, 'Nothing awaits you here.'));
  }

  draw();
  if (r.parts[1]) requestAnimationFrame(() => document.getElementById(r.parts[1])?.scrollIntoView({ block: 'start' }));
  const spy = () => {
    if (!root.isConnected) { window.removeEventListener('scroll', spy); return; }   // a hall no longer on the page stops listening
    let current = SECTIONS[0][0];
    for (const [id] of SECTIONS) { const el = document.getElementById(id); if (el && el.getBoundingClientRect().top < 140) current = id; }
    for (const a of root.querySelectorAll('nav.sections a')) a.setAttribute('aria-current', a.dataset.to === current ? 'true' : 'false');
  };
  window.addEventListener('scroll', spy, { passive: true });
  spy();
  return {
    title: data.label || data.name,
    dirty: () => Boolean(document.querySelector('#layer .scrim')),
    refresh: async () => {
      if (!root.isConnected) { window.removeEventListener('scroll', spy); return; }
      data = await api.get(api.group(name), { as: S.me });
      const y = draw();
      window.scrollTo(0, y);
      spy();
    },
  };
}

function billCard(b, d, name) {
  const me = d.you || {};
  const mine = (me.work || []).filter((w) => w.id === b.id);
  const share = Number(b.total) > 0 ? Math.round((100 * Number(b.favour)) / Number(b.total)) : 0;
  const decision = d.decisions[b.decision] || {};
  return h('div', { class: 'bill' },
    h('h4', {}, b.title || `Proposal ${b.id}`),
    h('div', { class: 'meta' }, levelTag(b.level), h('span', {}, `decided by “${b.decision}”`), h('span', {}, 'proposed by ', who(b.author, S.parties, S.me)),
      b.lapses !== null && b.lapses !== undefined ? h('span', {}, `lapses after round ${b.lapses}`) : null,
      b.fault ? mark('fails', 'would now be refused') : b.passing ? mark('holds', b.ripe > d.turn ? `passing, ripe at round ${b.ripe}` : 'passed') : mark('awaits', 'open')),
    b.fault ? h('p', { class: 'small' }, b.fault) : null,
    b.attested || decision['attested by'] ? h('p', { class: 'small muted' }, b.attested ? `Attested ${b.attested}: ${b.tally || ''}` : `${plural(b.cast, 'ballot')} cast as written; the ${decision['attested by']} attests the outcome${b.method || decision.method ? ` by ${b.method || decision.method}` : ''}.`)
      : h('div', { class: 'tally' }, h('div', { class: 'track' }, h('div', { class: 'fill', style: `width:${share}%` })),
        h('span', {}, `${b.favour} of ${b.total} for${b.abstained ? ` · ${plural(b.abstained, 'abstention')}` : ''}${b.quorum ? ` · quorum ${b.quorum}, ${b.present} of ${b.members} present` : ''}`)),
    b.change === null ? h('p', { class: 'small muted' }, 'Its text is shown to those the charter shows these parts to.') : (b['by patch'] ? patchView(b.change) : h('p', { class: 'mono' }, String(b.change))),
    h('div', { class: 'row' }, mine.flatMap((w) => workButtons(name, w)),
      b.author === S.me ? h('button', { class: 'button small plain', type: 'button', onclick: () => act(name, 'cancel', { proposal: b.id }, { said: 'The proposal is withdrawn.' }) }, 'Withdraw') : null));
}

// A hall: one group as a page. Who sits in it and in which office; its chamber, where its law is made; its charter told in words, each
// part with its level; what it holds, read and written under its norms of access; the work it has posted, through its whole life; what
// it forms and what was formed within it; what keeps it going; and its record, act by act, with seals.

import * as api from './api.js';
import { S, href, act, changed } from './app.js';
import { h, who, mark, levelTag, plural, pretty, short, when, cap, list, fill, toast } from './ui.js';
import { officeWords, partWords, partsOf, partTitle, ruleWords, workWords, REACHED } from './words.js';
import { workRow, workButtons, billEditor, patchView, enterButtons, sayDialog, leaveDialog, seatDialog, petitionDialog, fillDialog, dissolveDialog,
  consultDialog, keepDialog, postWorkDialog, actDialog, recogniseDialog } from './actions.js';

// Every part a hall may have; one that a group has nothing to show in (no holding shown to the reader, no kind of work declared) is left out.
const SECTIONS = [['you', 'You Here'], ['offices', 'People And Offices'], ['chamber', 'The Chamber'], ['charter', 'The Charter'], ['holdings', 'What It Holds'], ['work', 'Posted Work'],
  ['within', 'Groups Within'], ['relations', 'Relations'], ['value', 'Value Together'], ['continuity', 'Continuity'], ['record', 'The Record']];
const AIM = { consult: 'Consult', modify: 'Write a new version', use: 'Use', lend: 'Lend', withdraw: 'Withdraw' };
const WORK_STATE = { open: 'awaits', waiting: 'awaits', taken: 'open', delivered: 'open', reviewed: 'open', returned: 'fails', lapsed: 'fails', accepted: 'holds', ended: 'closed', withdrawn: 'closed' };

export async function show(root, r) {
  const name = r.parts[0];
  let data = await api.get(api.group(name), { as: S.me });
  let open = new Set();   // the articles and enactments a reader has opened, kept across refreshes
  let venture = { value: '100', unit: '', method: 'proportional', with: '', work: false, result: null, error: '' };   // the last reading of value made together
  let ledger = null;                                // value made together realised, divided and paid as acts, as it concerns this group (ADR 0209)
  const realising = { venture: '', amount: '' };
  const loadLedger = async () => { try { ledger = await api.get(`${api.group(name)}/ledger`, { as: S.me }); } catch (e) { ledger = { error: e.message }; } };
  await loadLedger();

  function draw() {
    const d = data, me = d.you || {};
    const may = (kind) => (me.acts || []).includes(kind);
    const lineage = d.lineage || [];

    // ---- the head ----
    const head = h('div', { class: 'hall-head' },
      h('div', {},
        h('div', { class: 'crumbs' }, h('a', { href: '#/' }, 'Society'), lineage.map((l) => [h('span', { class: 'sep' }, '›'), h('a', { href: href('g', l) }, l)]), h('span', { class: 'sep' }, '›'), h('span', {}, d.name)),
        h('h1', {}, d.label || d.name),
        h('div', { class: 'row', style: 'margin-top:10px' }, h('span', { class: 'kind' }, d.root ? 'the place' : `a ${d.kind}`),
          lineage.length ? h('span', { class: 'muted small' }, `within ${lineage[lineage.length - 1]}`) : null,
          d.continuity.ended ? mark('closed', 'ended') : null,
          d.formation.ends !== null && d.formation.ends !== undefined ? mark('awaits', `ends at round ${d.formation.ends}`) : null,
          h('span', { class: 'faint small', title: `${plural(d.acts, 'act')} in its record` }, `round ${d.turn}`)),
        d.purpose ? h('p', { class: 'purpose' }, d.purpose) : null));

    // ---- people and offices ----
    const offices = h('section', { id: 'offices' }, h('h2', {}, 'People And Offices', h('span', { class: 'count' }, d['holders shown'] ? plural(d.members.length, 'holder') : 'shown to members')),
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
      may('propose') ? h('div', { class: 'row', style: 'margin-bottom:14px' }, h('button', { class: 'button', type: 'button', onclick: () => billEditor(name, d) }, 'Draft a bill')) : null,
      bills.length ? h('div', { class: 'stack' }, bills.map((b) => billCard(b, d, name))) : h('p', { class: 'none' }, 'No bill is open.'),
      others.length ? h('div', { style: 'margin-top:18px' }, h('div', { class: 'caps' }, 'Other proposals'),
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
              e.change === null ? h('p', { class: 'small muted' }, 'Not shown to you.') : (e['by patch'] ? patchView(e.change) : h('p', { class: 'mono' }, String(e.change))),
              h('p', { class: 'small faint', title: `the charter after it: ${e.charter}` }, `act ${e.place + 1} · charter `, h('span', { class: 'mono' }, short(e.charter, 12)))));
        }))) : null);

    // ---- the charter ----
    // Each part of the charter is one line, its first sentence beside its title; opened, it gives every sentence and the part as the
    // charter writes it. The purpose stands at the head of the hall.
    const c = d.charter.charter, byLevel = d.charter['by level'] || {};
    const keep = (key) => (ev) => (ev.target.open ? open.add(key) : open.delete(key));
    const charter = h('section', { id: 'charter' }, h('h2', {}, 'The Charter', h('span', { class: 'count', title: `sha-256 ${d.charter.digest}` }, plural(d.charter.enactments, 'enactment'))),
      h('p', { class: 'small muted levels' }, 'Amended by ', ['operational', 'collective choice', 'constitutional'].filter((l) => byLevel[l]).map((l, i) => [i ? ' · ' : '', levelTag(l), ` “${byLevel[l]}”`]),
        (d.charter.entrenched || []).length ? ` · entrenched: ${list(d.charter.entrenched)}` : '',
        d.withheld.length ? ` · not shown to you: ${list(d.withheld.map(partTitle))}` : ''),
      h('div', { class: 'card articles' }, partsOf(c).filter((part) => part !== 'purpose').map((part) => {
        const words = partWords(part, c[part]);
        const key = `c${part}`;
        return h('details', { class: 'article', open: open.has(key), ontoggle: keep(key) },
          h('summary', {}, h('h4', {}, partTitle(part)), h('span', { class: 'gist' }, words[0] || 'nothing declared', words.length > 1 ? h('span', { class: 'faint' }, `  +${words.length - 1}`) : null),
            d.charter.levels[part] ? levelTag(d.charter.levels[part]) : h('span')),
          h('ul', { class: 'body' }, words.map((s) => h('li', {}, s))),
          h('details', { class: 'raw' }, h('summary', {}, 'As written'), h('pre', {}, pretty(c[part]))));
      })));

    // ---- what it holds ----
    const held = d.profile.holdings || [], access = me.access || [];
    // Every kind of act the reader may take here: what the choice rules give their positions, and the acts of access a norm speaks of.
    const every = [...new Set([...(me.acts || []), ...access.filter((e) => e.covered).map((e) => e.aim)])];
    const reach = (x, e) => (e.aim === 'consult' ? consultDialog(name, x.id) : e.aim === 'modify' ? keepDialog(name, x.id)
      : actDialog(name, every, { kind: e.aim, fields: { holding: x.id, ...(e.aim === 'lend' ? { to: '', until: '' } : { purpose: '' }), ...(x.unit ? { amount: '1' } : {}) } }));
    const holdings = held.length || access.length ? h('section', { id: 'holdings' }, h('h2', {}, 'What It Holds', h('span', { class: 'count' }, plural(held.length, 'holding'))),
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
      })) : h('p', { class: 'none' }, 'Nothing is shown to you.'),
      (d.reached || []).length ? h('div', { style: 'margin-top:18px' }, h('div', { class: 'caps' }, 'Lately reached'),
        h('ul', { class: 'stack small', style: 'gap:4px;margin-top:8px' }, [...d.reached].reverse().map((a) => h('li', {}, who(a.bearer || a.author, S.parties, S.me), a.aim === 'deposit' ? ` deposited ${a.holding}` : ` ${REACHED[a.aim] || a.aim} the ${a.holding}`,
          a.purpose ? `, ${a.purpose}` : '', h('span', { class: 'faint' }, ` · round ${a.turn} · by the norm “${a.norm}”`))))) : null) : null;

    // ---- posted work ----
    const declared = Object.entries((c.work && c.work.kinds) || {}), posted = d.work || [];
    const posts = declared.some(([, w]) => (w['posted by'] || []).some((p) => (me.positions || []).includes(p)));
    const work = declared.length || posted.length ? h('section', { id: 'work' }, h('h2', {}, 'Posted Work',
        h('span', { class: 'count' }, `${plural(posted.filter((i) => !['accepted', 'withdrawn', 'ended'].includes(i.state)).length, 'item')} in hand · ${posted.length} posted`)),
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
      })) : h('p', { class: 'none' }, 'No work is posted.'),
      declared.length ? h('details', { class: 'kinds-of-work', open: open.has('work'), ontoggle: keep('work') }, h('summary', { class: 'small muted' }, `Kinds of work · ${declared.length}`),
        h('ul', { class: 'stack small', style: 'gap:4px;margin-top:8px;max-width:74ch' }, declared.map(([k, w]) => h('li', {}, workWords(k, w))))) : null) : null;

    // ---- groups within ----
    const f = d.formation, kinds = Object.values(f.rules.kinds || {});
    // Each kind that may be formed here is one line: its name, what it is, who decides it, and the way to form one; opened, its whole rule.
    const decider = (k) => (k.by === 'rule' ? 'as of right' : k.by === 'office' ? `by the ${k.office || f.rules.registrar || 'registrar'}` : `by “${k.decision}”`);
    const within = h('section', { id: 'within' }, h('h2', {}, 'Groups Within', h('span', { class: 'count' }, `${plural(f.register.length, 'group')} formed · ${plural(f.petitions.length, 'petition')} open`)),
      f.origin ? h('p', { class: 'small muted', style: 'margin-bottom:12px' }, `Formed within ${f.origin.within} as a ${f.origin.kind}, by petition ${f.origin.item} · certificate `, h('span', { class: 'mono', title: f.origin.seal }, short(f.origin.seal, 12)),
        (f.origin.requirements || []).length ? [h('br'), 'Its amendments must keep: ', h('span', { class: 'mono' }, f.origin.requirements.join(' · '))] : null) : null,
      kinds.length ? h('div', { class: 'card kinds' }, kinds.map((k) => {
        const key = `k${k.kind}`;
        return h('details', { class: 'kindrow', open: open.has(key), ontoggle: keep(key) },
          h('summary', {}, h('b', {}, k.kind), h('span', { class: 'note' }, k.note || ''), h('span', { class: 'by' }, decider(k)),
            h('a', { class: 'button small quiet', href: `#/found?in=${encodeURIComponent(name)}&kind=${encodeURIComponent(k.kind)}` }, 'Form')),
          h('ul', {}, ruleWords(k).map((s) => h('li', {}, s))), h('div', { class: 'production' }, k.production));
      })) : h('p', { class: 'none' }, 'Its charter forms no groups.'),
      f.petitions.length ? h('div', { style: 'margin-top:18px' }, h('div', { class: 'caps' }, 'Petitions open'),
        h('div', { class: 'stack', style: 'margin-top:8px' }, f.petitions.map((p) => h('div', { class: 'bill' },
          h('h4', {}, p.name, ' ', h('span', { class: 'kind small' }, `a ${p.kind}`)),
          h('div', { class: 'meta' }, mark('awaits', p.status), h('span', {}, 'by ', who(p.author, S.parties, S.me)), h('span', {}, `decided by ${p['decided by'] === 'rule' ? 'the record itself' : `“${p['decided by']}”`}`),
            p.examination ? (p.examination.passes ? (p.examination.complete ? mark('holds', 'examination passes') : mark('awaits', `awaits ${list(p.examination.awaiting.map((a) => (a === S.me ? 'you' : S.parties[a]?.label || a)))}`)) : mark('fails', plural(p.examination.findings.length, 'finding'))) : null,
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

    // ---- relations with the other groups at the node ----
    const rel = d.relations || {};
    const groupLink = (g, label) => (S.society.groups.some((x) => x.name === g && x.hosted !== false) ? h('a', { href: href('g', g) }, label || g) : (label || g));
    const relRows = [
      ['Recognises', (rel.recognises || []).map((r) => h('span', { class: 'chip' }, groupLink(r.of, r.label), h('span', { class: 'muted' }, ` ${r.level}${r.matter ? `, for ${r.matter}` : ''}`)))],
      ['Recognised by', (rel['recognised by'] || []).map((r) => h('span', { class: 'chip' }, groupLink(r.by, r.label), h('span', { class: 'muted' }, ` ${r.level}${r.matter ? `, for ${r.matter}` : ''}`)))],
      ['Compacts', (rel.compacts || []).map((c) => h('span', { class: 'chip mono' }, c))],
      ['Shares members with', (rel['shares members with'] || []).map((s) => h('span', { class: 'chip', title: s.members.map((m) => S.parties[m]?.label || m).join(', ') },
        groupLink(s.group, s.label), h('span', { class: 'muted' }, ` ${s.members.length}`)))],
    ].filter(([, xs]) => xs.length);
    const relations = relRows.length || may('recognise') ? h('section', { id: 'relations' }, h('h2', {}, 'Relations', h('span', { class: 'count' }, relRows.length ? '' : 'none yet')),
      relRows.length ? h('dl', { class: 'relations' }, relRows.map(([label, xs]) => [h('dt', {}, label), h('dd', {}, xs)])) : null,
      may('recognise') ? h('div', { class: 'row', style: 'margin-top:12px' }, h('button', { class: 'button small quiet', type: 'button', onclick: () => recogniseDialog(name, rel.levels) }, 'Recognise a group')) : null) : null;

    // ---- value made together: the division the charter declares, and a reading of how a value would be divided down the groups ----
    const dv = (d.division || {}).declared;
    const divisionWords = !dv ? 'Its charter declares no division: what reaches it stays in its common fund, for the group to decide on. A bill on its payoff part declares one.'
      : [`Keeps ${dv.retain && dv.retain !== '0' ? dv.retain : 'nothing'} in its common fund and divides the rest `,
        dv.by === 'position' ? `by position (${Object.entries(dv.weights || {}).map(([p, w]) => `${p} ${w}`).join(', ')})`
          : dv.by === 'shares' ? `by shares (${Object.entries(dv.shares || {}).map(([p, w]) => `${S.parties[p]?.label || p} ${w}`).join(', ')})` : 'equally among those who hold a position',
        '. What reaches a member that is a group is divided by that group’s own charter; an agent’s part goes to the person who answers for it.'];
    const decimal = (x) => Number(x).toLocaleString('en', { maximumFractionDigits: 2 });
    const amountText = (a) => (a.exact && a.exact.includes('/') ? `${decimal(a.value)} (${a.exact})` : a.exact ?? decimal(a.value));
    const vr = venture.result;
    const ranked = (m) => Object.entries(m || {}).sort((x, y) => y[1].value - x[1].value);
    const readVenture = async () => {
      venture.error = '';
      try {
        venture.result = await api.get(`${api.group(name)}/ventures`, { value: venture.value, unit: venture.unit, method: venture.method, with: venture.with, work: venture.work ? '1' : '', as: S.me });
      } catch (e) { venture.result = null; venture.error = e.message; }
      const y = window.scrollY; draw(); window.scrollTo(0, y); spy();
    };
    const field = (label, input) => h('label', { class: 'field' }, h('span', { class: 'caps' }, label), input);
    // What was realised with this group and paid as acts, read from the records; each button asks for acts that the group's norms decide.
    const L = ledger || {}, F = L.fund || {};
    const units = (n) => `${n} ${F.unit || 'units'}`;
    const payee = (p) => (p.startsWith('members of ') ? h('span', { class: 'muted' }, p) : who(p, S.parties, S.me));
    const ventureAct = async (path, body, said) => {
      try {
        const out = await api.post(path, { group: name, as: S.me, ...body });
        const outs = out.paid || out.received || [out];
        const ok = outs.filter((o) => o.admitted).length, refused = outs.filter((o) => !o.admitted);
        if (!outs.length) toast('Nothing awaits here now.');
        else if (ok) toast(`${said}: ${plural(ok, 'act')} admitted${refused.length ? `; ${refused.length} refused: ${refused[0].reason}` : ''}.`, 'admitted');
        else toast(`Refused: ${refused[0].reason}`, 'refused');
      } catch (e) { toast(e.message, 'refused'); }
      await changed();
    };
    const standingMark = (w) => (w.excess || w.discrepancy ? mark('fails', 'departs') : w.settled ? mark('holds', 'settled') : w.owed ? mark('awaits', `${w.owed} owed`) : mark('awaits', `${w['in transit']} in transit`));
    const paid = !ledger ? null : ledger.error ? h('p', { class: 'small' }, mark('fails', 'not read'), ' ', ledger.error) : h('div', { class: 'ledger', style: 'margin-top:18px' },
      h('h3', {}, 'Realised And Paid'),
      h('p', { class: 'small' }, F.fund
        ? [F.fund === 'fund' ? 'It keeps a fund' : `It keeps a fund, the ${F.fund}`, F.quantity !== null && F.quantity !== undefined ? `, now holding ${units(F.quantity)}` : '', `. Shares are carried into whole ${F.unit || 'units'} by ${cap(F.apportion)}’s method`,
          (F.ventures || []).length ? `; it hosts the venture${F.ventures.length > 1 ? 's' : ''} ${list(F.ventures.map((v) => `${v.id} (by ${v.method}${v.retain && v.retain !== '0' ? `, keeping ${v.retain}` : ''})`))}.` : '; it hosts no venture.']
        : 'Its charter declares no fund: a value made with it cannot be paid here until a bill on its payoff part declares one.'),
      F.fund && (F.ventures || []).length && S.me ? h('div', { class: 'row', style: 'margin-top:8px; align-items:flex-end; flex-wrap:wrap; gap:10px' },
        field('Venture', h('select', { onchange: (e) => { realising.venture = e.target.value; } }, F.ventures.map((v) => h('option', { value: v.id, selected: (realising.venture || F.ventures[0].id) === v.id }, v.id)))),
        field(`Realised, in ${F.unit || 'units'}`, h('input', { type: 'text', value: realising.amount, size: 6, inputmode: 'numeric', oninput: (e) => { realising.amount = e.target.value; } })),
        h('button', { class: 'button small', type: 'button', onclick: () => ventureAct('ventures/realise', { venture: realising.venture || F.ventures[0].id, amount: realising.amount }, 'Realised') }, 'Realise a value')) : null,
      (L.standing || []).length ? h('table', { class: 'plain ledger', style: 'margin-top:12px' },
        h('thead', {}, h('tr', {}, ['Venture', 'Realised', 'Kept', 'With persons', 'In transit', 'Owed', ''].map((x) => h('th', { class: x && x !== 'Venture' ? 'num' : '' }, x)))),
        h('tbody', {}, L.standing.map((w) => h('tr', { title: `tranche ${w.tranche}` }, h('td', {}, w.venture, w.host !== name ? h('span', { class: 'muted' }, ` at ${w.host}`) : null),
          ...[w.amount, w.kept, w['with parties'], w['in transit'], w.owed].map((n) => h('td', { class: 'num' }, String(n))), h('td', {}, standingMark(w)))))) : null,
      (L.owed || []).length ? h('div', { class: 'card', style: 'margin-top:12px' }, h('div', { class: 'caps' }, 'It owes'),
        h('ul', { class: 'plain small' }, L.owed.map((d) => h('li', {}, payee(d.payee), ` ${units(d.due - d.paid)}`, h('span', { class: 'muted' }, ` of ${d.venture}${d.paid ? `, ${d.paid} paid` : ''}`)))),
        S.me ? h('div', { class: 'row', style: 'margin-top:8px' }, h('button', { class: 'button small', type: 'button', onclick: () => ventureAct('ventures/pay', {}, 'Paid') }, 'Pay the division')) : null) : null,
      (L['to receive'] || []).length ? h('div', { class: 'card', style: 'margin-top:12px' }, h('div', { class: 'caps' }, 'Paid to it, not yet recorded'),
        h('ul', { class: 'plain small' }, L['to receive'].map((p) => h('li', {}, groupLink(p.group, L.labels?.[p.group]), ` ${units(p.amount)}`, h('span', { class: 'muted' }, ` of ${p.venture} · payment ${short(p.seal, 10)}`)))),
        S.me ? h('div', { class: 'row', style: 'margin-top:8px' }, h('button', { class: 'button small', type: 'button', onclick: () => ventureAct('ventures/receive', {}, 'Recorded') }, 'Record what was paid')) : null) : null,
      (L.faults || []).map((f) => h('p', { class: 'small' }, mark('fails', f.kind), ' ', f.text)),
      (L.payments || []).length ? h('details', { style: 'margin-top:8px' }, h('summary', { class: 'small' }, `Every payment (${L.payments.length})`),
        h('ol', { class: 'small' }, L.payments.map((p) => h('li', {}, S.parties[p.group]?.label || p.group, ' → ', payee(p.to), `: ${p.amount} ${p.unit}`, h('span', { class: 'muted' }, ` · ${p.status} · ${short(p.seal, 10)}`))))) : null,
      L.replayed === false ? h('p', { class: 'small muted' }, 'Some records were read under the law at their end, not replayed.') : null);
    const value = h('section', { id: 'value' }, h('h2', {}, 'Value Made Together', h('span', { class: 'count' }, dv ? 'a division declared' : 'kept in common')),
      h('p', { class: 'small' }, divisionWords),
      h('div', { class: 'row venture-form', style: 'margin-top:12px; align-items:flex-end; flex-wrap:wrap; gap:10px' },
        field('Value', h('input', { type: 'text', value: venture.value, size: 6, oninput: (e) => { venture.value = e.target.value; } })),
        field('Unit', h('input', { type: 'text', value: venture.unit, size: 8, placeholder: 'credits', oninput: (e) => { venture.unit = e.target.value; } })),
        field('Divided at the venture', h('select', { onchange: (e) => { venture.method = e.target.value; } },
          [['proportional', 'in proportion'], ['equal', 'equally']].map(([v, l]) => h('option', { value: v, selected: venture.method === v }, l)))),
        field('Made with', h('input', { type: 'text', value: venture.with, size: 24, placeholder: `${name}:3, a person:1`, oninput: (e) => { venture.with = e.target.value; } })),
        h('label', { class: 'small' }, h('input', { type: 'checkbox', checked: venture.work, onchange: (e) => { venture.work = e.target.checked; } }), ' count its accepted posted work'),
        h('button', { class: 'button small', type: 'button', onclick: readVenture }, 'Read the division')),
      h('p', { class: 'small muted', style: 'margin-top:6px' }, 'A reading of the records under each group’s own charter. It pays no one and changes no record.'),
      venture.error ? h('p', { class: 'small' }, mark('fails', 'refused'), ' ', venture.error) : null,
      vr && !vr.ok ? h('p', { class: 'small' }, mark('fails', 'not divided'), ' ', vr.refused) : null,
      vr && vr.ok ? h('div', { class: 'card', style: 'margin-top:12px' },
        h('div', { class: 'row' }, vr.conserved ? mark('holds', `all ${amountText(vr.value)}${vr.unit ? ` ${vr.unit}` : ''} accounted for`) : mark('fails', 'not conserved')),
        h('table', { class: 'plain', style: 'margin-top:8px' }, h('tbody', {},
          ranked(vr.received).map(([p, a]) => h('tr', {}, h('td', {}, p.startsWith('members of ') ? h('span', { class: 'muted' }, p) : who(p, S.parties, S.me)), h('td', { class: 'num' }, amountText(a)))),
          ranked(vr.retained).map(([g, a]) => h('tr', {}, h('td', {}, groupLink(g, vr.labels?.[g]), h('span', { class: 'muted' }, ' common fund')), h('td', { class: 'num' }, amountText(a)))),
          ranked(vr.held).map(([g, a]) => h('tr', {}, h('td', {}, g, h('span', { class: 'muted' }, ' held: its record is not here')), h('td', { class: 'num' }, amountText(a)))))),
        (vr.notes || []).map((x) => h('p', { class: 'small muted' }, x)),
        h('details', { style: 'margin-top:8px' }, h('summary', { class: 'small' }, `How it flows (${plural((vr.hops || []).length, 'step')})`),
          h('ol', { class: 'small' }, (vr.hops || []).map((s) => h('li', {}, `${s.from.startsWith('venture ') ? 'the venture' : S.parties[s.from]?.label || s.from} → ${s.from === s.to ? 'its common fund' : S.parties[s.to]?.label || s.to}: ${amountText(s.amount)}`, h('span', { class: 'muted' }, ` · ${s.why}`)))))) : null,
      paid);

    // ---- continuity ----
    const k = d.continuity;
    const continuity = h('section', { id: 'continuity' }, h('h2', {}, 'Continuity', h('span', { class: 'count' }, k.stalls.length ? plural(k.stalls.length, 'stall') : 'nothing stalled')),
      h('div', { class: 'row', style: 'margin-bottom:10px' }, k.viable ? mark('holds', 'can keep itself staffed') : mark('fails', 'cannot keep itself staffed'),
        k.residual ? h('span', { class: 'small muted' }, `residual decision “${k.residual}”`) : null),
      (k.findings || []).map((x) => h('p', { class: 'small' }, mark('fails', 'viability'), ' ', x)),
      k.stalls.length ? h('div', { class: 'stack' }, k.stalls.map((s) => h('div', { class: 'stall' }, h('b', {}, cap(s.matter)), ` ${s.id}: ${s.waits}. `, h('span', { class: 'muted' }, `Remedy: ${s.remedy}.`),
        s.matter === 'office' && (me.work || []).some((w) => w.kind === 'fill' && w.id === s.id) ? h('div', { class: 'row', style: 'margin-top:8px' }, h('button', { class: 'button small', type: 'button', onclick: () => fillDialog(name, s.id) }, 'Fill it')) : null))) : null,
      may('propose') && !k.ended && !d.root ? h('div', { class: 'row', style: 'margin-top:14px' },
        h('button', { class: 'button small plain', type: 'button', onclick: () => dissolveDialog(name, d) }, 'Propose its dissolution')) : null);

    // ---- the record ----
    const record = h('section', { id: 'record' }, h('h2', {}, 'The Record', h('span', { class: 'count', title: `head ${d.head.root}` }, plural(d.acts, 'act'))),
      d['reports through'] ? h('p', { class: 'small muted', style: 'margin-bottom:10px' }, `Reports from other records come through ${d['reports through']}.`) : null,
      // The latest dozen acts; the rest the server sent are a click away.
      h('ol', { class: 'record' }, [...d.record].reverse().slice(0, open.has('record') ? undefined : 12).map((a) => h('li', {}, h('span', { class: 'n' }, String(a.n)), h('span', {}, a.text, a.when ? h('span', { class: 'faint small' }, ` · ${when(a.when)}`) : null),
        h('span', { class: 'seal', title: `seal ${a.seal}` }, short(a.seal, 10))))),
      d.record.length > 12 ? h('button', { class: 'button small plain', type: 'button', style: 'margin-top:10px', onclick: () => { if (open.has('record')) open.delete('record'); else open.add('record'); const y = window.scrollY; draw(); window.scrollTo(0, y); spy(); } },
        open.has('record') ? 'Show the latest' : `Show all ${d.record.length}`) : null);

    // What the reader may do here: drawn for a person with a seat at the node; one who reads without a seat reads the rest.
    const you = !d.you ? null : h('section', { id: 'you' }, h('h2', {}, 'You Here'),
      h('p', { class: 'standing' }, me.stranger ? 'Not yet known to this group.' : (me.positions || []).length ? ['You are ', h('b', {}, list(me.positions)), ' here.'] : 'Known here, with no position.',
        (me.acting || []).length ? [' ', mark('awaits', `acting in ${list(me.acting)}`)] : null),
      (me.work || []).length ? h('div', { class: 'card', style: 'margin-top:10px' }, h('div', { class: 'caps' }, 'Awaiting you'), me.work.map((w) => workRow(name, w))) : null,
      h('div', { class: 'row', style: 'margin-top:12px' }, enterButtons(name, d),
        may('say') ? h('button', { class: 'button small plain', type: 'button', onclick: () => sayDialog(name) }, 'Say something') : null,
        (me.positions || []).length ? h('button', { class: 'button small plain', type: 'button', onclick: () => leaveDialog(name, me.positions) }, 'Leave a position') : null,
        every.length ? h('button', { class: 'button small plain', type: 'button', title: 'Any act your positions permit', onclick: () => actDialog(name, every) }, 'Another act…') : null),
      (d.works || []).length ? h('p', { class: 'small', style: 'margin-top:12px' }, h('span', { class: 'muted' }, 'Works: '), d.works.map((w, i) => [i ? ' · ' : '', h('a', { href: w.href, title: w.note || '' }, w.title)])) : null);

    const sections = { you, offices, chamber, charter, holdings, work, within, relations, value, continuity, record };
    const shown = SECTIONS.filter(([id]) => sections[id]);
    const scrollTop = window.scrollY;
    fill(root, head, h('div', { class: 'hall' },
      h('nav', { class: 'sections', 'aria-label': 'Parts of the hall' }, shown.map(([id, label]) => h('a', { href: `#${id}`, dataset: { to: id }, onclick: (e) => { e.preventDefault(); document.getElementById(id)?.scrollIntoView({ behavior: 'smooth', block: 'start' }); } },
        label, id === 'you' && (me.work || []).length ? h('span', { class: 'badge' }, String(me.work.length)) : id === 'continuity' && k.stalls.length ? h('span', { class: 'badge' }, String(k.stalls.length)) : null))),
      h('div', {}, shown.map(([id]) => sections[id]))));
    return scrollTop;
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
      await loadLedger();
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
    b.change === null ? h('p', { class: 'small muted' }, 'Not shown to you.') : (b['by patch'] ? patchView(b.change) : h('p', { class: 'mono' }, String(b.change))),
    h('div', { class: 'row' }, mine.flatMap((w) => workButtons(name, w)),
      b.author === S.me ? h('button', { class: 'button small plain', type: 'button', onclick: () => act(name, 'cancel', { proposal: b.id }, { said: 'The proposal is withdrawn.' }) }, 'Withdraw') : null));
}

// Koinonia, the civic page: groups at every scale. The shell: who sits here, where one is, what awaits; each view draws its subject.
//
//   #/                    the society: every group as nested rounds
//   #/g/<group>[/<part>]  a hall: one group
//   #/desk                what awaits the person who sits here
//   #/registry            the petitions and the register, for those who decide them
//   #/gazette             public notices across groups
//   #/record[?at=]        every event in one sealed order, and the event spacetime it makes
//   #/found?in=&kind=     the founding studio
//   #/home                the person's household and its agents

import * as api from './api.js';
import { h, clear, toast, dialog, field, emblem, cap, fill } from './ui.js';

export const S = { boot: null, me: '', parties: {}, society: null, desk: null, view: null, pulse: '' };

const PERSONAL = new Set(['desk', 'registry', 'home', 'found']);
const VIEWS = {
  '': () => import('./society.js'),
  g: () => import('./hall.js'),
  desk: () => import('./desk.js'),
  registry: () => import('./registry.js'),
  gazette: () => import('./gazette.js'),
  record: () => import('./record.js'),
  found: () => import('./studio.js'),
  home: () => import('./household.js'),
};

export function route() {
  const [path, query = ''] = (location.hash.replace(/^#\/?/, '') || '').split('?');
  const parts = path.split('/').filter(Boolean).map(decodeURIComponent);
  const params = Object.fromEntries(new URLSearchParams(query));
  return { view: parts[0] || '', parts: parts.slice(1), params };
}
export const href = (...parts) => '#/' + parts.map(encodeURIComponent).join('/');
export function go(hash) { if (location.hash === hash) render(); else location.hash = hash; }

// ---- what the page knows of the node --------------------------------------------------------------------------------------------
// Who sits here: the person whose key this device holds; else, at the computer that keeps the place, the keeper or a person whose seat
// is acted for from it; else no one, and the page reads what anyone may.
const atHere = (s) => !s.key || s.id === S.boot.keeper;
export async function load() {
  S.boot = await api.get('state');
  if (S.boot.key === 'unknown') {
    api.holdKey('');
    toast('That key opens no seat here.', 'refused');
    S.boot = await api.get('state');
  }
  if (!S.boot.opened) return;
  if (S.boot.you) S.me = S.boot.you;
  else if (S.boot.local) {
    const seats = S.boot.seats.filter(atHere).map((s) => s.id);
    const kept = localStorage.getItem('koinonia.seat');
    S.me = seats.includes(S.me) ? S.me : seats.includes(kept) ? kept : S.boot.keeper;
  } else S.me = '';
  await survey();
}
export async function survey() {
  const [society, desk] = await Promise.all([api.get('society'), S.me ? api.get('desk', { as: S.me }) : null]);
  S.society = society;
  S.desk = desk;
  S.parties = {};
  for (const p of society.parties) S.parties[p.id] = p;
  for (const g of society.groups) S.parties[g.name] = { id: g.name, kind: 'group', label: g.label || g.name };
}

// An act of the person who sits here, put to a group's rules; the outcome is said, whatever it is.
export async function act(group, kind, fields = {}, more = {}) {
  try {
    const out = await api.post('act', { group, as: S.me, kind, fields, ...more });
    if (out.admitted) {
      const born = (out.followed || []).filter((f) => f.founded).map((f) => f.group);
      toast(born.length ? `Admitted: ${born.join(', ')} ${born.length === 1 ? 'is' : 'are'} founded.` : (more.said || 'Admitted.'), 'admitted');
      for (const f of (out.followed || []).filter((x) => x.ended)) toast(`${f.group} has ended, and its end is ${f.reported ? 'reported' : 'not yet reported'} in ${f.within}.`);
      for (const f of (out.followed || []).filter((x) => x.founded === false)) toast(`${f.group} could not be founded here: ${f.why}`, 'refused');
    } else toast(`Refused: ${out.reason}`, 'refused');
    await changed();
    return out;
  } catch (error) {
    toast(error.message, 'refused');
    return { admitted: false, reason: error.message };
  }
}
export async function changed() {
  await survey();
  bar();
  if (S.view?.refresh) await S.view.refresh();
}

// ---- the bar ------------------------------------------------------------------------------------------------------------------------
function bar() {
  const r = route();
  const root = document.getElementById('bar');
  if (!S.boot?.opened) {
    fill(root, h('div', { class: 'bar' }, h('a', { class: 'wordmark', href: '#/' }, emblem(), 'Koinonia'), h('span', { class: 'spacer' }), themeButton()));
    return;
  }
  const link = (view, label, extra) => h('a', { href: view ? `#/${view}` : '#/', 'aria-current': r.view === view || (view === '' && r.view === 'g') ? 'page' : null }, label, extra);
  const count = S.desk?.count || 0;
  // Works a group has attached to itself are offered from the bar only where there are some.
  const works = (S.society?.groups || []).flatMap((g) => (g.works || []).map((w) => ({ ...w, group: g.name })));
  fill(root, h('div', { class: 'bar' },
    h('a', { class: 'wordmark', href: '#/', title: S.boot.root }, emblem(), 'Koinonia', h('span', { class: 'place' }, S.boot.root)),
    h('nav', { class: 'nav', 'aria-label': 'Koinonia' },
      link('', 'Society'),
      S.me ? link('desk', 'Desk', count ? h('span', { class: 'badge', title: `${count} awaiting you` }, String(count)) : null) : null,
      S.me ? link('registry', 'Registry') : null, link('gazette', 'Gazette'), link('record', 'Record'), S.me ? link('home', 'Household') : null),
    h('span', { class: 'spacer' }),
    S.me ? h('a', { class: 'button small', href: '#/found' }, 'Found a group') : null,
    works.length ? h('details', { class: 'menu' }, h('summary', {}, 'Works'),
      h('div', { class: 'sheet' }, works.map((w) => h('a', { href: w.href, title: w.note || '' }, w.title, h('span', { class: 'faint' }, ` · ${w.group}`))))) : null,
    seat(), themeButton()));
}

// The foot of every view: the work's name and licence, the address agents begin from, and the pages of the studies made earlier with
// the work, which keep their own names.
function foot() {
  const root = document.getElementById('foot');
  if (!root) return;
  fill(root, h('div', { class: 'foot' },
    h('span', {}, 'Koinonia · ', h('a', { href: 'https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/tree/main/applications/koinonia' }, 'Noetarium'), ' · MIT'),
    h('span', {}, 'For agents: ', h('a', { href: '/.well-known/noetarium.json', class: 'mono' }, '/.well-known/noetarium.json')),
    h('span', {}, 'Earlier studies: ', h('a', { href: 'observatory.html' }, 'observatory'), ' · ', h('a', { href: 'society.html' }, 'society workspace'))));
}
function seat() {
  const label = S.parties[S.me]?.label || S.boot.seats.find((s) => s.id === S.me)?.label || S.me;
  // A device that holds a person's key acts for that person alone: a new key may be taken, or the key let go here.
  if (S.boot.you) {
    return h('details', { class: 'menu seat-menu' }, h('summary', { class: 'seat', title: 'Who acts from this page' }, h('span', { class: 'dot' }, label.slice(0, 1)), h('span', {}, label)),
      h('div', { class: 'sheet' },
        h('span', { class: 'faint small' }, 'with a key of your own'),
        h('button', { class: 'linkish', type: 'button', onclick: async () => {
          try { const out = await api.post('keys/mine', {}); api.holdKey(out.key); shownKey(out, true); } catch (error) { toast(error.message, 'refused'); }
        } }, 'A new key'),
        h('button', { class: 'linkish', type: 'button', onclick: () => { api.holdKey(''); S.me = ''; load().then(render); } }, 'Let go of the key here')));
  }
  // From another address with no key: one reads what anyone may, and enters with a key.
  if (!S.boot.local) return h('button', { class: 'button small quiet', type: 'button', onclick: enterWithKey }, 'Enter with a key');
  // At the computer that keeps the place: the keeper and the persons whose seats are acted for from it. A seat with a key of its own is
  // shown, and acted for only from its person's device. Another person sits down: what the page knows is read again for them and the
  // view drawn again, unless one has chosen another view meanwhile, which is then already being drawn for the new seat.
  const select = h('select', { 'aria-label': 'Who sits here', onchange: async (e) => {
    S.me = e.target.value;
    localStorage.setItem('koinonia.seat', S.me);
    const before = drawing;
    await survey();
    bar();
    if (before === drawing) render();
  } },
    S.boot.seats.map((s) => h('option', { value: s.id, selected: s.id === S.me, disabled: !atHere(s) }, atHere(s) ? s.label : `${s.label} · own key`)),
    h('option', { value: '+' }, 'Another person…'),
    h('option', { value: 'keys' }, 'Keys…'));
  select.addEventListener('change', (e) => {
    const v = e.target.value;
    if (v === '+' || v === 'keys') { e.stopImmediatePropagation(); e.target.value = S.me; if (v === '+') newPerson(); else keysDialog(); }
  }, true);
  return h('label', { class: 'seat', title: 'Who acts from this page' }, h('span', { class: 'dot' }, label.slice(0, 1)), select);
}

// ---- keys -------------------------------------------------------------------------------------------------------------------------
// A key is shown once, with a link that carries it after '#key=' (the part of an address a browser never sends): opened on another
// device, the link keeps the key there and acts for its person.
function inviteLink(k) {
  const base = /^https?:\/\/(127\.0\.0\.1|localhost|\[::1\])(:|\/|$)/.test(S.boot.node?.url || '') || !S.boot.node?.url ? `${location.origin}/` : S.boot.node.url;
  return `${base.replace(/\/?$/, '/')}#key=${k}`;
}
function copyField(label, value) {
  const input = h('input', { value, readonly: true, class: 'mono', onfocus: (e) => e.target.select() });
  return field(label, h('div', { class: 'row', style: 'flex-wrap:nowrap' }, input,
    h('button', { class: 'button small plain', type: 'button', onclick: async () => {
      try { await navigator.clipboard.writeText(value); toast('Copied.'); } catch { input.select(); }
    } }, 'Copy')));
}
function shownKey(out, mine = false) {
  const name = S.boot.seats.find((s) => s.id === out.person)?.label || out.person;
  dialog({
    title: mine ? 'Your New Key' : `A Key For ${name}`,
    body: h('div', { class: 'stack' }, copyField('Link', inviteLink(out.key)), copyField('Key', out.key),
      h('p', { class: 'small muted' }, mine ? 'Shown once. The key it replaces opens nothing now.' : `Shown once. Whoever holds it acts as ${name}.`)),
  });
}
function enterWithKey() {
  const input = h('input', { type: 'password', autocomplete: 'off', placeholder: 'the key you were given' });
  dialog({
    title: 'Enter With A Key',
    body: field('Key', input),
    actions: [{ label: 'Enter', run: async () => {
      const value = input.value.trim().replace(/^.*#key=/, '');
      if (!value) return false;
      api.holdKey(value);
      await load();
      if (!S.boot.you) return false;
      toast(`Welcome, ${S.boot.seats.find((s) => s.id === S.me)?.label || S.me}.`, 'admitted');
      render();
    } }],
  });
}
async function keysDialog() {
  const body = h('div', {});
  const draw = () => fill(body, h('table', { class: 'plain' },
    h('thead', {}, h('tr', {}, h('th', {}, 'Person'), h('th', {}, 'Acts from'), h('th', {}))),
    h('tbody', {}, S.boot.seats.map((s) => h('tr', {},
      h('td', {}, s.label, s.id === S.boot.keeper ? h('span', { class: 'faint small' }, ' · keeper') : null),
      h('td', { class: 'small' }, s.key === 'own' ? (s.id === S.boot.keeper ? 'this computer, and a key of their own' : 'a key of their own') : s.key === 'taken' ? (s.id === S.boot.keeper ? 'this computer' : 'nowhere: the key was taken back') : 'this computer'),
      h('td', { class: 'row', style: 'justify-content:flex-end' },
        h('button', { class: 'button small quiet', type: 'button', onclick: async () => {
          try { const out = await api.post('keys', { name: s.id }); S.boot = await api.get('state'); draw(); shownKey(out); } catch (error) { toast(error.message, 'refused'); }
        } }, s.key === 'own' ? 'A new key' : 'Give a key'),
        s.key === 'own' ? h('button', { class: 'button small plain', type: 'button', onclick: async () => {
          try { await api.post('keys/take', { name: s.id }); toast(`${s.label}'s key opens nothing now.`); S.boot = await api.get('state'); draw(); } catch (error) { toast(error.message, 'refused'); }
        } }, 'Take it back') : null))))));
  draw();
  dialog({ title: 'Keys', body, wide: true, onclose: () => load().then(render) });
}
function themeButton() {
  const night = document.documentElement.dataset.theme === 'night';
  return h('button', { class: 'icon-button', type: 'button', title: night ? 'Day' : 'Night', 'aria-label': night ? 'Use the day palette' : 'Use the night palette', onclick: () => {
    document.documentElement.dataset.theme = night ? 'day' : 'night';
    localStorage.setItem('koinonia.theme', night ? 'day' : 'night');
    bar();
  } }, night ? '☀' : '☾');
}
function newPerson() {
  const name = h('input', { placeholder: 'ana', autocomplete: 'off' }), label = h('input', { placeholder: 'Ana', autocomplete: 'off' });
  const own = h('input', { type: 'checkbox' });
  dialog({
    title: 'Another Person',
    body: h('div', { class: 'stack' }, h('div', { class: 'grid-2' }, field('Name', name, 'lower-case letters, digits, spaces and hyphens'), field('Shown as', label)),
      h('label', { class: 'row small', style: 'gap:8px' }, own, h('span', {}, 'Acts from a device of their own, with a key'))),
    actions: [{ label: 'Give the seat', run: async () => {
      try {
        if (own.checked) {
          const out = await api.post('keys', { name: name.value, label: label.value });
          await load(); render();
          shownKey(out);
          return;
        }
        await api.post('persons', { name: name.value, label: label.value });
        toast(`${label.value || name.value} has a seat.`, 'admitted');
        S.me = name.value.trim();
        localStorage.setItem('koinonia.seat', S.me);
        await load(); render();
      } catch (error) { toast(error.message, 'refused'); return false; }
    } }],
  });
}

// ---- the first screen: a node with no root --------------------------------------------------------------------------------------
function first(root) {
  const place = h('input', { placeholder: 'agora', autocomplete: 'off' }), keeper = h('input', { placeholder: 'your name', autocomplete: 'off' });
  const label = h('input', { placeholder: 'how you are shown', autocomplete: 'off' }), purpose = h('textarea', { placeholder: 'What this place is for.' });
  fill(root, h('div', { class: 'first' },
    h('h1', {}, 'Open a ', h('em', {}, 'place')),
    h('p', {}, 'Every group here is formed within this place. You keep its register.'),
    h('div', { class: 'card stack' },
      h('div', { class: 'grid-2' }, field('The place', place, 'lower-case letters, digits, spaces and hyphens'), field('Your name', keeper, 'the same letters')),
      h('div', { class: 'grid-2' }, field('Shown as', label), h('span')),
      field('Purpose', purpose),
      h('div', { class: 'row' }, h('button', { class: 'button', type: 'button', onclick: async (e) => {
        e.currentTarget.disabled = true;
        try {
          await api.post('open', { name: place.value, keeper: keeper.value, label: label.value, purpose: purpose.value });
          await load(); bar(); render();
        } catch (error) { toast(error.message, 'refused'); e.currentTarget.disabled = false; }
      } }, 'Open the place')))));
  place.focus();
}

// ---- drawing a view -----------------------------------------------------------------------------------------------------------------
let drawing = 0;
export async function render() {
  const root = document.getElementById('view');
  const mine = ++drawing;
  bar();
  foot();
  if (!S.boot?.opened) {
    if (S.boot?.local) first(root);
    else fill(root, h('div', { class: 'empty' }, h('strong', {}, 'No place is open here yet.')));
    return;
  }
  const r = route();
  // What is a person's own (their desk, the registry they decide in, their household, a founding) waits for one who sits here.
  if (!S.me && PERSONAL.has(r.view)) {
    fill(root, h('div', { class: 'empty' }, h('strong', {}, 'This is for a person with a seat here.'),
      h('div', { class: 'row', style: 'justify-content:center;margin-top:12px' }, h('button', { class: 'button', type: 'button', onclick: enterWithKey }, 'Enter with a key'),
        h('a', { class: 'button quiet', href: '#/' }, 'The society'))));
    S.view = null;
    return;
  }
  const loader = VIEWS[r.view] || VIEWS[''];
  // Each drawing fills a stage of its own, and the newest stage alone is on the page. A drawing that began earlier and is still reading
  // (the seat was changed, then another view chosen) writes to a stage no longer shown, and never over a newer view.
  const stage = h('div', { class: 'stage' });
  fill(root, stage);
  try {
    const module = await loader();
    if (mine !== drawing) return;
    const view = await module.show(stage, r);
    if (mine !== drawing) return;
    S.view = view;
    document.title = `${S.view?.title ? `${S.view.title} · ` : ''}Koinonia`;
  } catch (error) {
    if (mine !== drawing) return;
    fill(root, h('div', { class: 'empty' }, h('strong', {}, 'This could not be shown.'), error.message, h('div', { class: 'row', style: 'justify-content:center;margin-top:12px' }, h('a', { class: 'button quiet', href: '#/' }, 'Back to the society'))));
    S.view = null;
  }
}

async function tick() {
  if (document.hidden || !S.boot?.opened) return;
  try {
    const p = await api.get('pulse');
    const now = JSON.stringify(p);
    if (S.pulse && now !== S.pulse && !(S.view?.dirty && S.view.dirty())) await changed();
    S.pulse = now;
  } catch { /* the server is away: the next beat asks again */ }
}

document.documentElement.dataset.theme = localStorage.getItem('koinonia.theme') || 'day';
// A link that gives a key carries it after '#key=': the key is kept on this device and taken out of the address before anything else,
// whether the link opens the page or is followed on a page already open.
function invitation() {
  const m = location.hash.match(/^#key=([A-Za-z0-9_-]{16,})$/);
  if (!m) return false;
  api.holdKey(m[1]);
  history.replaceState(null, '', `${location.pathname}${location.search}#/`);
  return true;
}
invitation();
window.addEventListener('hashchange', () => { if (invitation()) load().then(render).catch((error) => toast(error.message, 'refused')); else render(); });
document.addEventListener('click', (e) => { for (const m of document.querySelectorAll('details.menu[open]')) if (!m.contains(e.target)) m.open = false; });
load().then(render).catch((error) => { clear(document.getElementById('view')).append(h('div', { class: 'empty' }, h('strong', {}, 'The node did not answer.'), error.message)); });
setInterval(tick, 4000);

export { cap };

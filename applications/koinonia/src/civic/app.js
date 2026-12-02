// Koinonia, the civic page: groups at every scale. The shell: who sits here, where one is, what awaits; each view draws its subject.
//
//   #/                    the society: every group as nested rounds
//   #/g/<group>[/<part>]  a hall: one group
//   #/desk                what awaits the person who sits here
//   #/registry            the petitions and the register, for those who decide them
//   #/gazette             public notices across groups
//   #/found?in=&kind=     the founding studio
//   #/home                the person's household and its agents

import * as api from './api.js';
import { h, clear, toast, dialog, field, emblem, cap, fill } from './ui.js';

export const S = { boot: null, me: '', parties: {}, society: null, desk: null, view: null, pulse: '' };

const VIEWS = {
  '': () => import('./society.js'),
  g: () => import('./hall.js'),
  desk: () => import('./desk.js'),
  registry: () => import('./registry.js'),
  gazette: () => import('./gazette.js'),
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
export async function load() {
  S.boot = await api.get('state');
  if (!S.boot.opened) return;
  const seats = S.boot.seats.map((s) => s.id);
  const kept = localStorage.getItem('koinonia.seat');
  S.me = seats.includes(S.me) ? S.me : seats.includes(kept) ? kept : S.boot.keeper;
  await survey();
}
export async function survey() {
  const [society, desk] = await Promise.all([api.get('society'), api.get('desk', { as: S.me })]);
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
  const works = (S.society?.groups || []).flatMap((g) => (g.works || []).map((w) => ({ ...w, group: g.name })));
  fill(root, h('div', { class: 'bar' },
    h('a', { class: 'wordmark', href: '#/', title: 'The society at this node' }, emblem(), 'Koinonia', h('span', { class: 'place' }, S.boot.root)),
    h('nav', { class: 'nav', 'aria-label': 'Koinonia' },
      link('', 'Society'), link('desk', 'Desk', count ? h('span', { class: 'badge', title: `${count} await you` }, String(count)) : null),
      link('registry', 'Registry'), link('gazette', 'Gazette'), link('home', 'Household')),
    h('span', { class: 'spacer' }),
    h('a', { class: 'button small', href: '#/found' }, 'Found a group'),
    h('details', { class: 'menu' }, h('summary', {}, 'Works'),
      h('div', { class: 'sheet' },
        works.length ? [h('div', { class: 'caps' }, 'Attached to groups'), works.map((w) => h('a', { href: w.href, title: w.note || '' }, `${w.title} · ${w.group}`))] : null,
        h('div', { class: 'caps' }, 'Earlier pages'),
        h('a', { href: 'observatory.html' }, 'The observatory of two books'),
        h('a', { href: 'society.html' }, 'The society workspace'))),
    seat(), themeButton()));
}
function seat() {
  // Another person sits down: what the page knows is read again for them and the view is drawn again, unless one has chosen another
  // view meanwhile, which is then already being drawn for the new seat.
  const select = h('select', { 'aria-label': 'Who sits here', onchange: async (e) => {
    S.me = e.target.value;
    localStorage.setItem('koinonia.seat', S.me);
    const before = drawing;
    await survey();
    bar();
    if (before === drawing) render();
  } },
    S.boot.seats.map((s) => h('option', { value: s.id, selected: s.id === S.me }, s.label)),
    h('option', { value: '+' }, 'Another person…'));
  select.addEventListener('change', (e) => { if (e.target.value === '+') { e.stopImmediatePropagation(); e.target.value = S.me; newPerson(); } }, true);
  return h('label', { class: 'seat', title: 'The person who acts from this page' }, h('span', { class: 'dot' }, (S.parties[S.me]?.label || S.me).slice(0, 1)), select);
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
  dialog({
    title: 'A Seat For Another Person',
    body: h('div', { class: 'stack' },
      h('p', { class: 'muted' }, `The registrar of ${S.boot.root} reports that the person exists; the person then enters as a resident by an act of their own, taken from this page.`),
      field('Name in the records', name, 'lower-case letters, digits, spaces and hyphens'), field('Shown as', label)),
    actions: [{ label: 'Give the seat', run: async () => {
      try {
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
    h('div', { class: 'caps' }, 'A new node'),
    h('h1', {}, 'Name this ', h('em', {}, 'place'), ' and the person who keeps it.'),
    h('p', {}, 'Every group here is formed within a group already here, by one procedure at every depth. The first group is the place itself: its registrar is a person, who decides the petitions to form groups in it. Agents enter with passports and may form groups of their own, under the rules of the group they form them in.'),
    h('div', { class: 'card stack' },
      h('div', { class: 'grid-2' }, field('The place', place, 'lower-case letters, digits, spaces and hyphens'), field('You, in the records', keeper, 'the same letters; it is written in every act you take')),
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
  if (!S.boot?.opened) { first(root); return; }
  const r = route();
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
window.addEventListener('hashchange', render);
document.addEventListener('click', (e) => { for (const m of document.querySelectorAll('details.menu[open]')) if (!m.contains(e.target)) m.open = false; });
load().then(render).catch((error) => { clear(document.getElementById('view')).append(h('div', { class: 'empty' }, h('strong', {}, 'The node did not answer.'), error.message)); });
setInterval(tick, 4000);

export { cap };

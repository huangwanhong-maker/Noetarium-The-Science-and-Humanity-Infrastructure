// The hardware view (ADR 0224): one run's verified result booked on a system of devices in their thermal zones and
// environment, not on a profile's eleven stages alone. The system is the run's profile translated into devices (whose
// account is the profile's) or one of the domain's examples; it is drawn zone by zone, every device with what it costs,
// every figure may be changed and the account asked again of the ledger, and any variable (the ambient temperature first)
// may be swept. Every number is the engines'.

import { state, render, post, esc, number, experiment, runOf, standingNote } from './state.js';
import {
  svgSystem, svgSweep, svgLadder, variableName, STAGE_NAMES, verdict, joules, joulesInterval, percent,
} from '/visualization/js/energy/index.js';

const TRANSLATION = 'translation';

function current() {
  const run = runOf(state.shown);
  return run && run.answer.energy ? run : null;
}

// A system names the profile it opens into devices (its substrate), which every experiment declaring that profile shares.
function opens(s, run) {
  const e = experiment(run.experiment);
  return Boolean(e && s.substrate && s.substrate === e.profile);
}

function holder(run) {
  if (!state.hw[run.key]) {
    const example = Object.values(state.systems).find((s) => opens(s, run));
    state.hw[run.key] = { choice: example ? example.id : TRANSLATION, overrides: {}, variable: 'environment.ambient_temperature', from: 260, to: 330 };
  }
  return state.hw[run.key];
}

export function hardwareView() {
  const run = current();
  if (!run) {
    return `<div class="sheet-head"><h1>Hardware</h1></div><p class="lede">No run yet. Run an experiment on the bench, and its verified result can be booked
      here on a system of devices: the converters, detectors, memories and links about the substrate, its sources and drives, the refrigerators
      and thermostats of its thermal zones, its supplies, and the room they stand in.</p>`;
  }
  const e = experiment(run.experiment) || { title: run.experiment, family: '' };
  const h = holder(run);
  const matching = Object.values(state.systems).filter((s) => opens(s, run));
  const others = Object.values(state.systems).filter((s) => !opens(s, run));
  const option = (s) => `<option value="${esc(s.id)}"${h.choice === s.id ? ' selected' : ''}>${esc(s.title)}${s.fault ? ' (refused)' : ''}</option>`;
  let html = `<div class="sheet-head"><h1>${esc(e.title)}: its hardware and surroundings</h1>
    <div class="where"><b>${esc(String(e.family).replace('_', ' '))}</b> · ${esc(e.substrate || '')} ·
    <label>booked on <select id="hw-choice"><option value="${TRANSLATION}"${h.choice === TRANSLATION ? ' selected' : ''}>its profile, as devices</option>
    ${matching.length ? `<optgroup label="systems for this substrate">${matching.map(option).join('')}</optgroup>` : ''}
    ${others.length ? `<optgroup label="systems for other substrates">${others.map(option).join('')}</optgroup>` : ''}</select></label></div></div>`;
  if (h.error) html += `<p class="wrong">${esc(h.error)}</p>`;
  if (!h.answer) return html + `<p class="busy">booking the result on the system…</p>`;
  const en = h.answer, a = en.account, c = en.comparison || {};
  const profileTotal = run.answer.energy.account.total;
  const top = [...a.devices].sort((x, y) => y.mid - x.mid)[0];
  const vc = verdict(c.core_verdict || 'unknown'), vw = verdict(c.verdict || 'unknown');
  const sys = h.system || {};
  html += `<p class="lede">${esc(sys.about || 'The run\'s profile translated into devices: one for each stage it declares, its account the profile\'s, stage for stage. Change any figure, or choose a system of real devices.')}</p>`;
  html += `<p class="headline">On this system one verified result costs <b>${esc(joulesInterval(a.total))}</b> at the wall plug${a.exact ? ''
    : ` <span class="enclosure">(an enclosure: the totals attained lie in <b>${esc(joulesInterval(a.inner))}</b>)</span>`}; on the run's profile it costs ${esc(joulesInterval(profileTotal))}.
    ${(a.missing || []).includes('core') ? '' : `The primitive is <b>${esc(percent(a.core_share[0]))} – ${esc(percent(a.core_share[1]))}</b> of it.`}
    ${top && top.mid > 0 ? `The device that costs most is <b>${esc(top.title || top.id)}</b> (${esc(kindAndStage(top))}).` : ''}
    ${c.ratio ? `Against ${esc(c.baseline)}, at the core alone it is <span class="verdict-word ${esc(c.core_verdict || '')}">${esc(vc.glyph)} ${esc(vc.word)}</span>;
    with every device, <span class="verdict-word ${esc(c.verdict || '')}">${esc(vw.glyph)} ${esc(vw.word)}</span>${standingNote(c) ? `, ${esc(standingNote(c))}` : ''}.` : ''}</p>`;
  const notes = [];
  notes.push(a.exact ? 'The account is exact: every figure moves the total one way, so its ends are reached at corners of the declared box.'
    : `The account is an enclosure: ${(a.mixed || []).map(variableName).join(', ')} ${a.mixed?.length === 1 ? 'moves' : 'move'} the total both ways (one device spends more as it rises, another less), so the box was cut into ${number(a.cells)} cells and the ends bound the true ones from outside.`);
  if (a.missing?.length) notes.push(`Missing, and so not counted: ${a.missing.map((s) => STAGE_NAMES[s] || s).join('; ')}.`);
  if (a.device_faults?.length) notes.push(`⚠ ${a.device_faults.join(' · ')}`);
  if (a.faults?.length) notes.push(`⚠ Below its physical floor: ${a.faults.map((s) => STAGE_NAMES[s] || s).join('; ')}.`);
  notes.push(`${percent(a.declared_share)} of the whole, at the midpoints, rests on figures of grade C.`);
  html += `<ul class="notes">${notes.map((n) => `<li>${esc(n)}</li>`).join('')}</ul>`;
  html += `<div class="block"><h2>The system in its zones</h2><div class="drawing" id="hw-system">${svgSystem(a, { width: 940, chosen: h.device })}</div>
    <p class="notes">Choose a device to read and change its figures. A dashed line ties a supply to what it feeds; an arrow at the right carries a refrigerator's heat to the zone it rejects into. A device's whole entry is in the table beneath.</p>
    <div id="hw-device">${deviceCard(h, a)}</div></div>`;
  html += `<div class="block"><h2>As a variable is held at each value</h2>
    <div class="floor-form"><label>the variable <select id="hw-variable">${variables(a, h)}</select></label>
    <label>from <input id="hw-from" type="number" step="any" value="${esc(h.from)}"></label><label>to <input id="hw-to" type="number" step="any" value="${esc(h.to)}"></label>
    <button id="hw-sweep" class="key edged" type="button">sweep</button><span class="wrong" id="hw-sweep-error">${esc(h.sweepError || '')}</span></div>
    <div class="drawing">${h.sweep ? svgSweep(h.sweep, { width: 940, unit: unitOf(a, h.sweep.variable) }) : '<p class="busy">sweeping…</p>'}</div></div>`;
  html += `<div class="block"><h2>Every device</h2>${deviceTable(a)}</div>`;
  html += `<div class="block"><h2>From the wall plug to the primitive</h2><div class="drawing">${svgLadder(a, { width: 940 })}</div></div>`;
  html += `<div class="block"><h2>The environment, the zones and the operation</h2>${figures(h, a, (p) => !p.key.startsWith('device.'))}</div>`;
  return html;
}

// A device's kind and the stage it books to, said once where they share a name.
function kindAndStage(d) {
  const stage = (STAGE_NAMES[d.stage] || d.stage || '').split(' (')[0];
  return stage && stage !== d.kind ? `${d.kind}, ${stage}` : d.kind;
}

const unitOf = (a, id) => (a.parameters.find((p) => p.key === id) || {}).unit || (id === 'environment.ambient_temperature' ? 'K' : '');

function variables(a, h) {
  const ids = new Set(['environment.ambient_temperature', ...a.parameters.map((p) => p.key)]);
  return [...ids].map((id) => `<option value="${esc(id)}"${id === h.variable ? ' selected' : ''}>${esc(variableName(id))}</option>`).join('');
}

function deviceTable(a) {
  let html = '<table class="ledger"><tr><th>device</th><th>kind</th><th>zone</th><th>stage</th><th class="num">active</th><th class="num">waiting</th><th class="num">embodied</th><th class="num">supply losses</th><th class="num">in all</th><th>grade C</th><th></th></tr>';
  for (const d of [...a.devices].sort((x, y) => y.mid - x.mid)) {
    html += `<tr data-device="${esc(d.id)}"><td>${esc(d.title || d.id)}${d.preset ? `<br><span class="quiet">${esc(d.preset)}</span>` : ''}</td><td>${esc(d.kind)}</td><td>${esc(d.zone || 'room')}</td>
      <td>${esc((d.stage || '').replace('_', ' '))}</td><td class="num">${esc(joulesInterval(d.energy))}</td><td class="num">${esc(joulesInterval(d.waiting))}</td>
      <td class="num">${esc(joulesInterval(d.embodied))}</td><td class="num">${esc(joulesInterval(d.losses))}</td><td class="num"><b>${esc(joulesInterval(d.total))}</b></td>
      <td>${d.declared ? 'yes' : ''}</td><td class="wrong">${d.fault ? `✗ ${esc(d.fault)}` : ''}</td></tr>`;
  }
  return html + '</table>';
}

function deviceCard(h, a) {
  const d = a.devices.find((x) => x.id === h.device);
  if (!d) return '<p class="quiet">No device chosen.</p>';
  const kind = state.kinds.find((k) => k.kind === d.kind);
  let html = `<div class="stage-card"><h3>${esc(d.title || d.id)} <span class="quiet">· ${esc(d.kind)}${d.preset ? ` · preset ${esc(d.preset)}` : ''}</span></h3>
    <p>${esc(kind?.about || '')}. It stands in <b>${esc(d.zone || 'room')}</b>${d.fed_by ? `, fed by <b>${esc(d.fed_by)}</b>` : ''}, and books to <b>${esc((STAGE_NAMES[d.stage] || d.stage))}</b>${d.always_on ? ', drawing through the waiting as well' : ''}.</p>
    <p><b>${esc(joulesInterval(d.total))}</b> per verified result: ${esc(joulesInterval(d.energy))} while it runs, ${esc(joulesInterval(d.waiting))} waiting,
    ${esc(joulesInterval(d.embodied))} embodied, ${esc(joulesInterval(d.losses))} lost in its supply. It gives ${esc(joulesInterval(d.heat))} of heat to its zone.
    ${d.floor ? `Its floor: ${esc(joulesInterval(d.floor))} by ${esc(d.floor_law)}.` : ''}</p>
    ${d.detail ? `<p class="quiet">${esc(d.detail)}</p>` : ''}${d.reason ? `<p class="quiet">${esc(d.reason)}</p>` : ''}${d.fault ? `<p class="wrong">✗ ${esc(d.fault)}</p>` : ''}</div>`;
  html += figures(h, a, (p) => p.key.startsWith(`device.${d.id}.`), kind ? kind.inputs.map((i) => ({ ...i, id: `device.${d.id}.${i.key}` })) : []);
  return html;
}

// The figures of the variables chosen, each editable; a change is kept as an override by the variable's id.
function figures(h, a, which, declarable = []) {
  const params = a.parameters.filter(which);
  let html = `<table class="coeffs hw-figures"><tr><th>figure</th><th>low</th><th>high</th><th>unit</th><th>grade</th><th>source</th><th></th></tr>`;
  for (const p of params) {
    const set = p.key in h.overrides;
    html += `<tr class="${set ? 'set' : ''}${p.mixed ? ' mixed' : ''}" data-key="${esc(p.key)}"><td>${esc(variableName(p.key))}${p.law ? ` <span class="quiet">· ${esc(p.law)}</span>` : ''}${p.mixed ? ' <span class="quiet">· read both ways</span>' : ''}</td>
      <td><input type="text" class="lo" value="${esc(number(p.value[0], 6))}" aria-label="${esc(p.key)}, low"></td>
      <td><input type="text" class="hi" value="${esc(number(p.value[1], 6))}" aria-label="${esc(p.key)}, high"></td>
      <td>${esc(p.unit)}</td><td><span class="grade ${esc(p.grade)}">${esc(p.grade)}</span></td><td class="src">${esc(p.source)}${p.reason ? ` · ${esc(p.reason)}` : ''}</td>
      <td>${set ? '<button class="key small restore" type="button">restore</button>' : ''}<button class="key small remove" type="button">remove</button></td></tr>`;
  }
  for (const [k, v] of Object.entries(h.overrides)) {
    if (v === null && which({ key: k })) html += `<tr class="set" data-key="${esc(k)}"><td><s>${esc(variableName(k))}</s></td><td colspan="5" class="quiet">removed here</td><td><button class="key small restore" type="button">restore</button></td></tr>`;
  }
  html += '</table>';
  const used = new Set(params.map((p) => p.key));
  const free = declarable.filter((i) => !used.has(i.id) && !(i.id in h.overrides));
  if (free.length) {
    html += `<div class="add"><label>declare another <select class="hw-new-key"><option value="">a figure…</option>${free.map((i) => `<option value="${esc(i.id)}">${esc(i.key.replaceAll('_', ' '))} (${esc(i.unit)}) · ${esc(i.about || '')}</option>`).join('')}</select></label>
      <input type="text" class="hw-new-lo" placeholder="low" size="8"><input type="text" class="hw-new-hi" placeholder="high" size="8">
      <button class="key small edged hw-declare" type="button">declare</button></div>`;
  }
  if (Object.keys(h.overrides).length) html += '<div class="add"><button class="key small edged hw-reset" type="button">back to the system as declared</button><span class="wrong hw-error"></span></div>';
  return html;
}

// ---- asking the ledger ------------------------------------------------------------------------------------------------------

function parse(text) {
  const v = Number(String(text).trim().replace('−', '-').replace('×10^', 'e').replace(/\s/g, ''));
  return Number.isFinite(v) ? v : NaN;
}

async function systemOf(run, h) {
  if (h.choice !== TRANSLATION) return state.systems[h.choice];
  const e = experiment(run.experiment);
  const t = await post('/api/translate', { profile: run.profile || e.profile, overrides: state.overrides[run.key] || {} });
  return t.system;
}

const asking = new Map();
async function book(run, h) {
  const token = {};
  asking.set(run.key, token);
  h.error = '';
  try {
    if (!h.system || h.systemOf !== h.choice) { h.system = await systemOf(run, h); h.systemOf = h.choice; }
    if (h.system.fault) throw new Error(h.system.fault);
    const e = experiment(run.experiment), en = run.answer.energy;
    const body = { system: h.choice === TRANSLATION ? h.system : h.choice, system_overrides: h.overrides, workload: en.workload, rule: en.account.rule };
    if (e?.baseline) body.baseline = e.baseline;
    const answer = await post('/api/account', body);
    if (asking.get(run.key) !== token) return;
    h.answer = answer;
    if (!h.device || !answer.account.devices.some((d) => d.id === h.device)) h.device = [...answer.account.devices].sort((x, y) => y.mid - x.mid)[0]?.id;
    render();
    await sweep(run, h);
  } catch (err) {
    if (asking.get(run.key) !== token) return;
    h.error = err.message;
    h.answer = h.answer || null;
    render();
  }
}

async function sweep(run, h) {
  const n = 19, lo = Number(h.from), hi = Number(h.to);
  if (!(Number.isFinite(lo) && Number.isFinite(hi) && lo < hi)) { h.sweepError = ' from < to'; render(); return; }
  const values = Array.from({ length: n }, (_, i) => lo + (i * (hi - lo)) / (n - 1));
  h.sweepError = '';
  try {
    h.sweep = await post('/api/sweep', { system: h.choice === TRANSLATION ? h.system : h.choice, system_overrides: h.overrides, variable: h.variable, values,
      workload: run.answer.energy.workload, rule: run.answer.energy.account.rule });
  } catch (err) {
    h.sweep = null;
    h.sweepError = ` ${err.message}`;
  }
  render();
}

export function bookHardware(root) {
  const run = current();
  if (!run) return;
  const h = holder(run);
  if (!h.answer && !h.error && !asking.has(run.key)) book(run, h);
  root.querySelector('#hw-choice')?.addEventListener('change', (ev) => {
    h.choice = ev.target.value;
    h.overrides = {};
    h.error = '';
    h.answer = null;
    h.sweep = null;
    h.device = null;
    asking.delete(run.key);
    render();
  });
  root.querySelector('#hw-system')?.addEventListener('click', (ev) => {
    const card = ev.target.closest('[data-device]');
    if (card) { h.device = card.dataset.device; render(); }
  });
  root.querySelector('.ledger')?.addEventListener('click', (ev) => {
    const row = ev.target.closest('tr[data-device]');
    if (row) { h.device = row.dataset.device; render(); root.querySelector('#hw-device')?.scrollIntoView({ block: 'nearest' }); }
  });
  const again = () => { h.sweep = null; book(run, h); };
  for (const table of root.querySelectorAll('.hw-figures')) {
    table.addEventListener('change', (ev) => {
      const tr = ev.target.closest('tr[data-key]');
      if (!tr || !tr.querySelector('.lo')) return;
      const lo = parse(tr.querySelector('.lo').value), hi = parse(tr.querySelector('.hi').value);
      if (!(lo <= hi)) { tr.classList.add('bad'); return; }
      h.overrides[tr.dataset.key] = lo === hi ? lo : [lo, hi];
      again();
    });
    table.addEventListener('click', (ev) => {
      const tr = ev.target.closest('tr[data-key]');
      if (!tr) return;
      if (ev.target.classList.contains('remove')) { h.overrides[tr.dataset.key] = null; again(); }
      if (ev.target.classList.contains('restore')) { delete h.overrides[tr.dataset.key]; again(); }
    });
  }
  root.querySelector('.hw-declare')?.addEventListener('click', (ev) => {
    const box = ev.target.closest('.add');
    const key = box.querySelector('.hw-new-key').value;
    const lo = parse(box.querySelector('.hw-new-lo').value), hiText = box.querySelector('.hw-new-hi').value.trim();
    const hi = hiText ? parse(hiText) : lo;
    if (!key || !(lo <= hi)) return;
    h.overrides[key] = lo === hi ? lo : [lo, hi];
    again();
  });
  for (const b of root.querySelectorAll('.hw-reset')) b.addEventListener('click', () => { h.overrides = {}; again(); });
  root.querySelector('#hw-sweep')?.addEventListener('click', () => {
    h.variable = root.querySelector('#hw-variable').value;
    h.from = Number(root.querySelector('#hw-from').value);
    h.to = Number(root.querySelector('#hw-to').value);
    h.sweep = null;
    render();
    sweep(run, h);
  });
  root.querySelector('#hw-variable')?.addEventListener('change', (ev) => {
    const p = h.answer?.account.parameters.find((x) => x.key === ev.target.value);
    if (p && Number.isFinite(p.value[0])) {
      const [lo, hi] = p.value;
      const span = hi > lo ? hi - lo : Math.abs(lo) || 1;
      root.querySelector('#hw-from').value = +(lo > 0 && hi / lo > 20 ? lo / 3 : lo - span / 2).toPrecision(4);
      root.querySelector('#hw-to').value = +(lo > 0 && hi / lo > 20 ? hi * 3 : hi + span / 2).toPrecision(4);
    }
  });
}

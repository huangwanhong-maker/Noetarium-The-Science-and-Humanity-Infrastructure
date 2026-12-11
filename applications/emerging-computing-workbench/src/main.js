// The Emerging Computing Workbench's page: the rail of substrates, the views, the engines. The bench (this file) runs an experiment and
// shows what it found; the energy view books what its result cost; the hardware view books it on a system of devices in their zones
// and environment; all together sets every run side by side; the floors are physics'.

import { state, onRedraw, render, get, post, esc, number, experiment, familyName, latestOf, standingNote } from './state.js';
import { energyView, bookEnergy } from './energy.js';
import { togetherView } from './together.js';
import { floorsView, aboutView } from './floors.js';
import { hardwareView, bookHardware } from './hardware.js';
import { svgSeries, svgField, verdict, joulesInterval, percent } from '/visualization/js/energy/index.js';

const $ = (s, root = document) => root.querySelector(s);
const sheet = $('#sheet');

// ---- the rail ------------------------------------------------------------------------------------------------------------

const FAMILY_ORDER = ['fluids', 'chemical', 'molecular', 'photonics', 'probabilistic', 'analogue', 'living', 'learning', 'spintronics', 'memristive',
  'thermal', 'geophysical', 'plasma', 'infrastructure', 'quantum', 'mechanical', 'soft_matter', 'language'];

function drawRail() {
  const find = $('#find').value.trim().toLowerCase();
  const built = new Set((state.status?.engines || []).filter((e) => e.built).map((e) => e.name));
  let html = '';
  for (const fam of FAMILY_ORDER) {
    const all = state.catalogue.filter((e) => e.family === fam);
    const list = all.filter((e) => !find || `${e.title} ${e.substrate} ${e.task} ${e.id}`.toLowerCase().includes(find));
    if (!all.length && !find) {
      const written = (state.status?.engines || []).find((e) => e.name === fam)?.written;
      if (written && !built.has(fam)) html += `<div class="family unbuilt"><h3>${esc(familyName(fam))}</h3></div>`;
      continue;
    }
    if (!list.length) continue;
    html += `<div class="family"><h3>${esc(familyName(fam))}<span class="count">${list.length}</span></h3>`;
    for (const e of list) {
      const ran = latestOf(e.id) ? '<span class="ran" title="run in this session">● run</span>' : '';
      html += `<button class="pick${state.chosen === e.id ? ' on' : ''}" data-id="${esc(e.id)}" type="button">${ran}${esc(e.title)}<small>${esc(e.task || e.substrate)}</small></button>`;
    }
    html += '</div>';
  }
  $('#families').innerHTML = html || '<p class="quiet" style="padding:0 14px">No experiment yet: build the engines (the lamp at the top).</p>';
}

$('#families').addEventListener('click', (ev) => {
  const b = ev.target.closest('.pick');
  if (!b) return;
  state.chosen = b.dataset.id;
  if (state.view !== 'bench' && state.view !== 'energy' && state.view !== 'hardware') state.view = 'bench';
  if (state.view === 'energy' || state.view === 'hardware') {
    const r = latestOf(state.chosen);
    if (r) state.shown = r.key; else state.view = 'bench';
  }
  go();
});
$('#find').addEventListener('input', drawRail);

// ---- the bench -------------------------------------------------------------------------------------------------------------

function paramValue(e, p) {
  const set = state.params[e.id]?.[p.id];
  return set === undefined ? p.value : set;
}

function benchView() {
  const e = experiment(state.chosen);
  if (!e) {
    return `<div class="sheet-head"><h1>The bench</h1></div>
      <p class="lede">Choose a substrate at the left. Each is one of the physical-computing domain's simulators, run as an experiment: a task carried onto the
      substrate, the claims of the texts it reproduces tested against it, and the energy of a verified result booked from the wall plug down to the primitive.</p>
      <p class="prose quiet">${state.catalogue.length} experiments in ${new Set(state.catalogue.map((x) => x.family)).size} families are built. <i>All together</i> runs every one of them and sets their accounts side by side.</p>`;
  }
  const run = latestOf(e.id);
  let html = `<div class="sheet-head"><h1>${esc(e.title)}</h1>
    <div class="where"><b>${esc(familyName(e.family))}</b> · ${esc(e.substrate)} · the task: ${esc(e.task)} · <span title="the domain's header">${esc(e.header)}</span></div></div>
    <p class="lede">${esc(e.about)}</p>
    <p class="model"><i>The model.</i> ${esc(e.model)}</p>`;
  html += '<div class="block"><h2>The run</h2><form id="params" class="params">';
  for (const p of e.params) {
    const v = paramValue(e, p), changed = v !== p.value;
    html += `<div class="param${changed ? ' changed' : ''}"><label for="p-${esc(p.id)}">${esc(p.label)}</label>
      <input id="p-${esc(p.id)}" name="${esc(p.id)}" type="number" value="${esc(p.integer ? v : +Number(v).toPrecision(8))}" min="${esc(p.lo)}" max="${esc(p.hi)}" step="${p.integer ? 1 : 'any'}">
      <span class="help">${esc(p.unit ? `in ${p.unit}; ` : '')}${esc(number(p.lo))} to ${esc(number(p.hi))}${p.log ? ', a scale of ratios' : ''}${p.help ? ` · ${p.help}` : ''}</span></div>`;
  }
  html += `</form><div class="run-keys"><button id="run" class="key main" type="button" ${state.busy ? 'disabled' : ''}>Run, and book its energy</button>
    <button id="defaults" class="key edged" type="button">Its defaults</button>
    ${state.busy ? '<span class="busy">running in the engine…</span>' : ''}<span id="run-error" class="wrong"></span></div></div>`;
  if (run) html += found(run);
  html += `<div class="block"><h2>Sources</h2><ul class="sources">${(e.sources || []).map((s) => `<li>${esc(s)}</li>`).join('')}</ul></div>`;
  return html;
}

function found(run) {
  const res = run.answer.result, en = run.answer.energy || {};
  const a = en.account, c = en.comparison || {};
  let html = `<div class="block"><h2>What the run found <span class="quiet">· ${esc(number(run.answer.seconds, 3))} s in the engine</span></h2>`;
  if (res.summary) html += `<p class="lede">${esc(res.summary)}</p>`;
  if (a) {
    const vc = verdict(c.core_verdict || 'unknown'), vw = verdict(c.verdict || 'unknown');
    html += `<p class="headline">A verified result costs <b>${esc(joulesInterval(a.total))}</b> at the wall plug, of which the primitive is
      <b>${esc(percent(a.core_share[0]))} – ${esc(percent(a.core_share[1]))}</b>. Against ${esc(c.baseline || 'the digital baseline')}, at the core alone it is
      <span class="verdict-word ${esc(c.core_verdict || '')}">${esc(vc.glyph)} ${esc(vc.word)}</span>; with every overhead,
      <span class="verdict-word ${esc(c.verdict || '')}">${esc(vw.glyph)} ${esc(vw.word)}</span>${standingNote(c) ? ` (${esc(standingNote(c))})` : ''}.
      <button class="key small edged" data-go="energy" type="button">The account →</button> <button class="key small edged" data-go="hardware" type="button">Its hardware →</button></p>`;
  }
  if (res.claims?.length) {
    html += '<h3 class="quiet" style="font-size:14px">The claims tested</h3><ul class="claims">';
    for (const cl of res.claims) {
      const v = verdict(cl.verdict === 'undecided' ? 'undecided' : cl.verdict);
      html += `<li><span class="verdict ${esc(cl.verdict)}">${esc(v.glyph)} ${esc(v.word)}</span><span class="text">${esc(cl.text)}</span>
        ${cl.detail ? `<span class="detail">${esc(cl.detail)}</span>` : ''}${cl.source ? `<span class="source">${esc(cl.source)}</span>` : ''}</li>`;
    }
    html += '</ul>';
  }
  if (res.values?.length) {
    html += '<h3 class="quiet" style="font-size:14px">Its values</h3><table class="values">';
    for (const v of res.values) html += `<tr><td>${esc(v.label)}</td><td class="v">${esc(number(v.value))} ${esc(v.unit)}</td><td class="n">${esc(v.note)}</td></tr>`;
    html += '</table>';
  }
  if (res.series?.length || res.fields?.length) {
    html += '<div class="charts">';
    for (const s of res.series || []) html += `<div class="drawing">${svgSeries(s, { width: 560, height: 250 })}</div>`;
    for (const f of res.fields || []) html += `<div class="drawing">${svgField(f, { size: 280 })}</div>`;
    html += '</div>';
  }
  if (res.limits?.length) html += `<p class="limits"><i>What the model leaves out.</i> ${res.limits.map(esc).join(' ')}</p>`;
  return html + '</div>';
}

async function runChosen() {
  const e = experiment(state.chosen);
  if (!e || state.busy) return;
  const params = {};
  for (const input of sheet.querySelectorAll('#params input')) {
    const p = e.params.find((q) => q.id === input.name);
    const v = Number(input.value);
    if (!Number.isFinite(v)) { $('#run-error').textContent = `${p.label} is not a number`; return; }
    params[p.id] = v;
  }
  state.params[e.id] = params;
  state.busy = true;
  render();
  try {
    await runExperiment(e.id, params);
  } catch (err) {
    state.busy = false;
    render();
    $('#run-error').textContent = ` ${err.message}`;
    return;
  }
  state.busy = false;
  render();
}

let counter = 0;
export async function runExperiment(id, params) {
  const answer = await post('/api/run', { experiment: id, params });
  const run = { key: `r${++counter}`, experiment: id, params, answer, at: new Date() };
  state.runs.push(run);
  state.shown = run.key;
  return run;
}

sheet.addEventListener('click', (ev) => {
  const t = ev.target;
  if (t.id === 'run') return runChosen();
  if (t.id === 'defaults') { delete state.params[state.chosen]; return render(); }
  const goTo = t.closest('[data-go]');
  if (goTo) { state.view = goTo.dataset.go; go(); }
});
sheet.addEventListener('keydown', (ev) => { if (ev.key === 'Enter' && ev.target.closest('#params')) { ev.preventDefault(); runChosen(); } });

// ---- the views ------------------------------------------------------------------------------------------------------------

const VIEWS = { bench: benchView, energy: energyView, hardware: hardwareView, compare: togetherView, floors: floorsView, about: aboutView };

function draw() {
  for (const b of document.querySelectorAll('.tab')) b.classList.toggle('on', b.dataset.view === state.view);
  drawRail();
  const top = sheet.scrollTop, same = sheet.dataset.view === state.view && sheet.dataset.chosen === String(state.chosen);
  sheet.innerHTML = VIEWS[state.view]();
  sheet.dataset.view = state.view;
  sheet.dataset.chosen = String(state.chosen);
  if (same) sheet.scrollTop = top;
  const after = { energy: bookEnergy, hardware: bookHardware }[state.view];
  if (after) after(sheet);
}
onRedraw(draw);

function go() {
  const hash = `#${state.view}${state.chosen ? `/${state.chosen}` : ''}`;
  if (location.hash !== hash) history.replaceState(null, '', hash);
  render();
}
export { go };

for (const b of document.querySelectorAll('.tab')) b.addEventListener('click', () => {
  state.view = b.dataset.view;
  if ((state.view === 'energy' || state.view === 'hardware') && !state.shown && state.chosen) state.shown = latestOf(state.chosen)?.key ?? null;
  go();
});

// ---- the engines -----------------------------------------------------------------------------------------------------------

async function loadStatus() {
  state.status = await get('/api/status');
  const s = state.status, lamp = $('#engines');
  lamp.textContent = `${s.built} of ${s.written} engines`;
  lamp.classList.toggle('ready', s.built === s.written && s.written > 0);
  lamp.classList.toggle('none', s.built === 0);
}

async function loadAll() {
  await loadStatus();
  const [cat, prof] = await Promise.all([get('/api/catalogue').catch(() => []), get('/api/profiles')]);
  state.catalogue = cat;
  state.profiles = prof;
  state.keys = await get('/api/keys').catch(() => []);
  const [kinds, devices, systems] = await Promise.all([get('/api/kinds').catch(() => []), get('/api/devices').catch(() => ({})), get('/api/systems').catch(() => ({}))]);
  state.kinds = kinds;
  state.devices = devices;
  state.systems = systems;
}

const setup = $('#setup');
let polling = null;
async function drawSetup() {
  const view = await get('/setup');
  const done = (view.steps || []).filter((s) => s.done).length;
  $('.setup-about', setup).textContent = `${view.title}: ${done} of ${(view.steps || []).length} built. Each engine is a program around the domain's simulators of one family, compiled with g++ into the data cache, a minute or two each; it is compiled again when its sources change.`;
  $('.setup-steps', setup).innerHTML = (view.steps || []).map((s) => `<li class="${s.done ? 'done' : 'missing'}">${esc(s.title)}</li>`).join('');
  const words = { idle: '', running: 'building…', done: 'built', failed: 'failed' };
  $('.setup-state', setup).textContent = view.writable ? `${words[view.state] ?? view.state}${view.failed?.length ? `: ${view.failed.join(', ')}` : ''}` : view.refusal || '';
  $('.setup-log', setup).textContent = view.log || '';
  $('#build').disabled = $('#rebuild').disabled = !view.writable || view.running;
  return view.running ? 'running' : view.state;
}
$('#engines').addEventListener('click', async () => { setup.showModal(); await drawSetup(); });
async function build(again) {
  await post(`/setup/run${again ? '?again=1' : ''}`);
  clearInterval(polling);
  polling = setInterval(async () => {
    const st = await drawSetup();
    if (st !== 'running') {
      clearInterval(polling);
      await loadAll();
      render();
    }
  }, 2000);
}
$('#build').addEventListener('click', () => build(false));
$('#rebuild').addEventListener('click', () => build(true));

// ---- the theme -------------------------------------------------------------------------------------------------------------

const theme = $('#theme');
function setTheme(t) {
  document.documentElement.dataset.theme = t;
  theme.textContent = t === 'night' ? 'Day' : 'Night';
  try { localStorage.setItem('emerging-computing-workbench-theme', t); } catch { /* none kept */ }
}
theme.addEventListener('click', () => setTheme(document.documentElement.dataset.theme === 'night' ? 'day' : 'night'));
setTheme((() => { try { return localStorage.getItem('emerging-computing-workbench-theme'); } catch { return null; } })() || 'day');

// ---- the start ---------------------------------------------------------------------------------------------------------------

(async () => {
  const [view, chosen] = location.hash.slice(1).split('/');
  if (VIEWS[view]) state.view = view;
  if (chosen) state.chosen = chosen;
  sheet.innerHTML = '<p class="busy">asking the engines…</p>';
  try {
    await loadAll();
  } catch (err) {
    sheet.innerHTML = `<p class="wrong">The server did not answer: ${esc(err.message)}</p>`;
    return;
  }
  if ((state.view === 'energy' || state.view === 'hardware') && !state.shown) state.view = 'bench';
  render();
})();

// All together: every substrate run on its own task, and their accounts set side by side. What one verified result costs on each,
// the primitive beside the whole, the floor beneath it, the verdicts at the core and at the wall plug, and the share each stage
// takes, so that one can see across substrates whether the primitive or its overheads decide.

import { state, render, esc, number, experiment, familyName, standingNote } from './state.js';
import { runExperiment, go } from './main.js';
import { svgAccounts, svgShares, verdict, joulesInterval, percent, STAGE_NAMES } from '/visualization/js/energy/index.js';

const progress = { running: false, done: 0, of: 0, failed: [], stop: false };

function latestRuns() {
  const by = new Map();
  for (const r of state.runs) if (r.answer.energy?.account) by.set(r.experiment, r);
  const order = (r) => r.answer.energy.account.total_mid;
  return [...by.values()].sort((x, y) => order(x) - order(y));
}

// An account that costs nothing on what is declared (a model of people, which the domain keeps without a task) is set apart,
// so that a drawing on a logarithmic scale does not show it as a vanishing bar.
const costs = (r) => (r.answer.energy.account.total || [0, 0])[1] > 0;

export function togetherView() {
  const every = latestRuns(), runs = every.filter(costs), apart = every.filter((r) => !costs(r));
  const items = runs.map((r) => ({ key: r.key, name: experiment(r.experiment)?.title || r.experiment, account: r.answer.energy.account, comparison: r.answer.energy.comparison }));
  let html = `<div class="sheet-head"><h1>All together</h1><div class="where">${every.length} of ${state.catalogue.length} experiments run in this session; the latest run of each is shown</div></div>
    <p class="lede">Every substrate on its own task, at the parameters last run (its defaults until changed on the bench). A substrate that wins at the core can lose
    at the wall plug, once the light's source, the pumps, the converters, the cooling and the waiting between results are counted.</p>
    <div class="run-keys"><button id="run-all" class="key main" type="button" ${progress.running ? 'disabled' : ''}>Run every experiment</button>
    ${progress.running ? `<button id="stop-all" class="key edged" type="button">Stop after this one</button><span class="busy">${progress.done} of ${progress.of}</span>` : ''}
    ${progress.failed.length ? `<span class="wrong">${progress.failed.length} failed: ${progress.failed.map((f) => esc(`${f.id} (${f.message})`)).join('; ')}</span>` : ''}</div>`;
  if (apart.length) html += `<p class="quiet">Without an account, since nothing in them costs energy on what is declared: ${apart.map((r) => esc(experiment(r.experiment)?.title || r.experiment)).join('; ')}.
    They are models, not computers: the domain gives them no task with an encoding and a readout.</p>`;
  if (!runs.length) return html + (every.length ? '' : '<p class="quiet">Nothing run yet.</p>');
  html += `<div class="block"><h2>What one verified result costs</h2><div class="drawing" id="accounts">${svgAccounts(items, { width: 1080 })}</div></div>`;
  html += `<div class="block"><h2>Where the energy goes</h2><div class="drawing">${svgShares(items, { width: 1080 })}</div></div>`;
  const count = (k, v) => items.filter((it) => (it.comparison || {})[k] === v).length;
  const dominant = {};
  for (const it of items) if (it.account.dominant) dominant[it.account.dominant] = (dominant[it.account.dominant] || 0) + 1;
  html += `<div class="block"><h2>Tallied</h2><p class="prose">At the core alone, ${count('core_verdict', 'superior')} of ${items.length} substrates are superior to their
    digital baseline, ${count('core_verdict', 'inferior')} inferior and ${count('core_verdict', 'undecided')} undecided. With every overhead, ${count('verdict', 'superior')} are superior,
    ${count('verdict', 'inferior')} inferior and ${count('verdict', 'undecided')} undecided. The largest stage is ${Object.entries(dominant).sort((x, y) => y[1] - x[1])
      .map(([k, n]) => `${STAGE_NAMES[k] || k} in ${n}`).join(', ')}.</p></div>`;
  html += `<div class="block"><h2>The ledger</h2><table class="ledger"><tr><th>experiment</th><th>family</th><th>task</th><th>at the wall plug</th><th>the primitive</th>
    <th>its share</th><th>largest stage</th><th>missing</th><th>at the core</th><th>at the plug</th></tr>`;
  for (const r of runs) {
    const e = experiment(r.experiment) || {}, a = r.answer.energy.account, c = r.answer.energy.comparison || {};
    const vc = verdict(c.core_verdict || 'unknown'), vw = verdict(c.verdict || 'unknown');
    html += `<tr data-key="${esc(r.key)}"><td>${esc(e.title || r.experiment)}</td><td>${esc(familyName(e.family))}</td><td>${esc(e.task)}</td>
      <td class="num">${esc(joulesInterval(a.total))}</td><td class="num">${esc(joulesInterval(a.core))}</td>
      <td class="num">${(a.missing || []).includes('core') ? 'missing' : `${esc(percent(a.core_share[0]))} – ${esc(percent(a.core_share[1]))}`}</td><td>${esc((a.dominant || '—').replace('_', ' '))}</td>
      <td>${esc((a.missing || []).map((s) => s.replace('_', ' ')).join(', ') || '—')}</td>
      <td class="verdict-word ${esc(c.core_verdict || '')}">${esc(vc.glyph)} ${esc(vc.word)}</td><td class="verdict-word ${esc(c.verdict || '')}" title="${esc(standingNote(c))}">${esc(vw.glyph)} ${esc(vw.word)}${standingNote(c) ? ' †' : ''}</td></tr>`;
  }
  html += '</table>';
  if (runs.some((r) => standingNote(r.answer.energy.comparison))) html += '<p class="notes">† on what is declared: the side the verdict would turn against leaves stages undeclared, which could only add energy to it.</p>';
  html += '</div>';
  return html;
}

async function runAll() {
  const list = state.catalogue.map((e) => e.id);
  Object.assign(progress, { running: true, done: 0, of: list.length, failed: [], stop: false });
  render();
  for (const id of list) {
    if (progress.stop) break;
    const e = experiment(id), params = state.params[id] || Object.fromEntries(e.params.map((p) => [p.id, p.value]));
    try {
      await runExperiment(id, params);
    } catch (err) {
      progress.failed.push({ id, message: err.message });
    }
    progress.done++;
    if (state.view === 'compare') render();
  }
  progress.running = false;
  render();
}

document.querySelector('#sheet').addEventListener('click', (ev) => {
  if (state.view !== 'compare') return;
  if (ev.target.id === 'run-all') return runAll();
  if (ev.target.id === 'stop-all') { progress.stop = true; return; }
  const row = ev.target.closest('tr[data-key]') || ev.target.closest('#accounts .e-row');
  if (!row) return;
  const runs = latestRuns();
  const run = row.dataset.key ? state.runs.find((r) => r.key === row.dataset.key) : runs[Number(row.dataset.index)];
  if (!run) return;
  state.shown = run.key;
  state.chosen = run.experiment;
  state.view = 'energy';
  go();
});

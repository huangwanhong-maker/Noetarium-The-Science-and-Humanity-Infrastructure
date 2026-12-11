// The energy view: the account of one run's verified result, from the wall plug down to the primitive. Every stage with its
// floor; the share the primitive has of the whole; the verdict at the core alone and with every overhead; what the total turns
// on; the energy as the substrate is used more; and every declared figure with its grade and source, which may be changed here
// and the account asked again of the ledger, with no new run.

import { state, render, post, esc, number, experiment, runOf, standingNote } from './state.js';
import {
  svgLadder, svgShare, svgVerdicts, svgTornado, svgUtilisation, STAGE_NAMES, verdict, joules, joulesInterval, percent, ratio,
} from '/visualization/js/energy/index.js';

const STAGE_WORDS = {
  encoding: 'what turns the digital input into the substrate\'s own: converters, modulators, transducers, pipettes',
  core: 'the computing primitive itself: the light that interferes, the charge that switches, the reaction that runs',
  readout: 'what turns the substrate\'s state back into numbers: detectors, amplifiers, converters, cameras',
  memory_io: 'moving the operands and results to and from memory',
  drive: 'what holds the medium in its working state, and the losses of the source that feeds the primitive: pumps, heaters, bias, lasers, amplifiers',
  control: 'the digital controller that sequences a run, and calibration spread over the results it serves',
  cooling: 'the work to lift the heat from a cold stage to the room, at Carnot\'s bound divided by a declared fraction',
  consumables: 'what a run uses up: reagents, strands, media, at their embodied energy, spread over the runs they serve',
  idle: 'the power drawn while waiting between results, at the declared utilisation',
  verification: 'checking a result before it is trusted, beyond the run itself',
  embodied: 'the energy of making the device and its materials, spread over the results of its lifetime',
};

function current() {
  const run = runOf(state.shown);
  return run && run.answer.energy ? run : null;
}

export function energyView() {
  const run = current();
  if (!run) {
    return `<div class="sheet-head"><h1>Energy</h1></div><p class="lede">No run yet. Run an experiment on the bench, or run them all together, and its
      account appears here: the energy of one verified result from the wall plug down to the primitive.</p>`;
  }
  const e = experiment(run.experiment) || { title: run.experiment, family: '', substrate: '' };
  const en = run.answer.energy, a = en.account, c = en.comparison || {};
  const vc = verdict(c.core_verdict || 'unknown'), vw = verdict(c.verdict || 'unknown');
  const others = state.runs.filter((r) => r.answer.energy);
  let html = `<div class="sheet-head"><h1>${esc(e.title)}: what a verified result costs</h1>
    <div class="where"><b>${esc(String(e.family).replace('_', ' '))}</b> · ${esc(e.substrate)} · the profile <i>${esc(a.profile)}</i> · repetitions: ${esc(a.rule)}
    ${others.length > 1 ? `· <label>another run <select id="shown">${others.map((r) => `<option value="${esc(r.key)}"${r.key === run.key ? ' selected' : ''}>${esc(experiment(r.experiment)?.title || r.experiment)} (${esc(r.key)})</option>`).join('')}</select></label>` : ''}</div></div>`;
  html += `<p class="headline">One verified result costs <b>${esc(joulesInterval(a.total))}</b> at the wall plug (midpoint ${esc(joules(a.total_mid))}).
    ${(a.missing || []).includes('core') ? 'The primitive itself is <b>missing</b>: its simulator computes no energy and the profile declares none, so its share of the whole is not known.' : `The primitive itself is <b>${esc(joulesInterval(a.core))}</b>, <b>${esc(percent(a.core_share[0]))} – ${esc(percent(a.core_share[1]))}</b> of it; the overheads multiply it by
    ${esc(a.overhead_factor ? `${ratio(a.overhead_factor[0])} – ${ratio(a.overhead_factor[1])}` : 'an unbounded factor')}.`} ${a.dominant ? `The largest stage is
    <b>${esc(STAGE_NAMES[a.dominant] || a.dominant)}</b>${a.robustly_dominant ? ', at every point of the declared figures' : ', though not at every point of the declared figures'}.` : 'No stage costs anything on what is declared.'}
    ${c.ratio ? `Against ${esc(c.baseline)}, reported at the core alone the substrate is <span class="verdict-word ${esc(c.core_verdict || '')}">${esc(vc.glyph)} ${esc(vc.word)}</span>;
    with every overhead it is <span class="verdict-word ${esc(c.verdict || '')}">${esc(vw.glyph)} ${esc(vw.word)}</span>${standingNote(c) ? `, ${esc(standingNote(c))}` : ''}.` : `It is not compared with a digital baseline${c.why ? `: ${esc(c.why)}` : ''}.`}</p>`;
  const notes = [];
  if (a.missing?.length) notes.push(`Missing, and so not counted: ${a.missing.map((s) => STAGE_NAMES[s] || s).join('; ')}. A missing stage is never taken as zero; the whole is a lower bound until it is declared.`);
  if (a.faults?.length) notes.push(`⚠ Below its physical floor, a fault in the declared figures: ${a.faults.map((s) => STAGE_NAMES[s] || s).join('; ')}.`);
  if (en.repetitions_unbooked) notes.push(`Repetitions not booked: ${en.repetitions_unbooked}.`);
  if (a.repetitions && a.repetitions[1] > 1) notes.push(`A verified result needs ${number(a.repetitions[0])} – ${number(a.repetitions[1])} runs (${a.rule}); every per-run stage is multiplied by them.`);
  notes.push(`The facility's PUE, ${number(a.pue[0])} – ${number(a.pue[1])}, multiplies every electrical stage. ${percent(a.declared_share)} of the whole, at the midpoints, rests on figures of grade C: estimates, not measurements.`);
  html += `<ul class="notes">${notes.map((n) => `<li>${esc(n)}</li>`).join('')}</ul>`;
  html += `<div class="block"><h2>From the wall plug to the primitive</h2><div class="drawing" id="ladder">${svgLadder(a, { chosen: state.stage, width: 900 })}</div>
    <div id="stage-card">${stageCard(a)}</div></div>`;
  html += `<div class="block"><h2>The primitive's share</h2><div class="drawing">${svgShare(a, { width: 900 })}</div></div>`;
  if (c.ratio) html += `<div class="block"><h2>Against the digital baseline</h2><div class="drawing">${svgVerdicts(c, { width: 900 })}</div>
    <p class="notes">The baseline, ${esc(c.baseline)}, does the same result in ${esc(number(c.baseline_workload?.operations))} operations
    (${esc(c.baseline_workload?.source || '')}); its own account is ${esc(joulesInterval(c.baseline_account.total))}, its core ${esc(joulesInterval(c.baseline_account.core))}.
    A verdict is superior or inferior only where it holds at every point of both boxes of declared figures; otherwise it is undecided.</p></div>`;
  html += `<div class="cols"><div class="block"><h2>What the total turns on</h2><div class="drawing">${svgTornado(a, { width: 640 }) || '<p class="quiet">No declared range moves the total.</p>'}</div></div>
    <div class="block"><h2>As it is used more</h2><div class="drawing">${svgUtilisation(en.utilisation, c.utilisation, { width: 640, baselineName: 'the baseline' })}</div></div></div>`;
  html += coefficients(run, a, 'overrides', 'The declared figures of the substrate', 'Change a figure, or remove one, and the account is asked again of the ledger with the run\'s workload; nothing is run again. A figure changed here is grade C and says so.');
  if (c.baseline_account) html += coefficients(run, c.baseline_account, 'baselineOverrides', 'The declared figures of the baseline', 'The digital baseline\'s own figures: the energy of an operation, of a bit moved, of control and of idling, from published measurements.');
  html += `<div class="block"><h2>The workload of one result</h2>${workloadTable(en.workload)}</div>`;
  return html;
}

function stageCard(a) {
  const s = a.stages.find((x) => x.stage === state.stage);
  if (!s) return '<p class="quiet">Choose a stage in the ladder to read what it books.</p>';
  const floor = s.floor ? `${joulesInterval(s.floor)} by ${s.floor_law}${s.floor_physical === false ? ' (a reference, not a physical floor, and left out of the total floor)' : ''}` : 'no floor known';
  return `<div class="stage-card"><h3>${esc(STAGE_NAMES[s.stage] || s.stage)}</h3>
    <p>${esc(STAGE_WORDS[s.stage] || '')}.</p>
    <p>${s.present ? `<b>${esc(joulesInterval(s.energy))}</b> per verified result.` : '<b>Missing:</b> the profile declares nothing for it.'} Its floor: ${esc(floor)}.
    ${s.gap ? `It stands ${esc(ratio(s.gap[0]))} – ${esc(ratio(s.gap[1]))} times above its floor.` : ''}</p>
    ${s.detail ? `<p class="quiet">${esc(s.detail)}</p>` : ''}${s.reason ? `<p class="quiet">Declared zero: ${esc(s.reason)}</p>` : ''}
    <p class="quiet">It reads ${s.reads?.length ? s.reads.map((k) => k.replaceAll('_', ' ')).join(', ') : 'no parameter'}${s.electrical ? '; electrical, so the PUE multiplies it' : ''}.</p></div>`;
}

function coefficients(run, account, which, title, about) {
  const set = state[which][run.key] || {};
  const used = new Set(account.parameters.map((p) => p.key));
  let html = `<div class="block"><h2>${esc(title)}</h2><p class="notes">${esc(about)}</p>
    <table class="coeffs" data-which="${which}"><tr><th>stage</th><th>parameter</th><th>low</th><th>high</th><th>unit</th><th>grade</th><th>source</th><th></th></tr>`;
  const params = [...account.parameters].sort((x, y) => String(x.stage).localeCompare(String(y.stage)) || x.key.localeCompare(y.key));
  for (const p of params) {
    const changed = p.key in set;
    html += `<tr class="${changed ? 'set' : ''}" data-key="${esc(p.key)}"><td class="stage">${esc(p.stage)}</td><td>${esc(p.key.replaceAll('_', ' '))}</td>
      <td><input type="text" class="lo" value="${esc(number(p.value[0], 6))}" aria-label="${esc(p.key)}, low"></td>
      <td><input type="text" class="hi" value="${esc(number(p.value[1], 6))}" aria-label="${esc(p.key)}, high"></td>
      <td>${esc(p.unit)}</td><td><span class="grade ${esc(p.grade)}">${esc(p.grade)}</span></td><td class="src">${esc(p.source)}${p.reason ? ` · ${esc(p.reason)}` : ''}</td>
      <td><button class="key small remove" type="button" title="Remove it: its stage, if it needs it, is then missing">remove</button></td></tr>`;
  }
  for (const [k, v] of Object.entries(set)) if (v === null) html += `<tr class="set" data-key="${esc(k)}"><td class="stage"></td><td><s>${esc(k.replaceAll('_', ' '))}</s></td><td colspan="5" class="quiet">removed here</td><td><button class="key small restore" type="button">restore</button></td></tr>`;
  const free = state.keys.filter((k) => !used.has(k.key) && !(k.key in set));
  html += `</table><div class="add"><label>declare another <select class="new-key"><option value="">a parameter…</option>${free.map((k) => `<option value="${esc(k.key)}">${esc(k.stage)} · ${esc(k.key.replaceAll('_', ' '))} (${esc(k.unit)})</option>`).join('')}</select></label>
    <input type="text" class="new-lo" placeholder="low" size="8"><input type="text" class="new-hi" placeholder="high" size="8">
    <button class="key small edged declare" type="button">declare</button>
    ${Object.keys(set).length ? '<button class="key small edged reset" type="button">back to the declared profile</button>' : ''}
    <span class="wrong account-error"></span></div></div>`;
  return html;
}

function workloadTable(w) {
  const words = {
    duration: ['the time of one run', 's'], core_energy: ['the primitive\'s energy in one run', 'J'], operations: ['operations of the primitive in one run', ''],
    samples_in: ['values read in', ''], samples_out: ['values read out', ''], bits_in: ['bits written in', 'bit'], bits_out: ['bits read out', 'bit'],
    erased_bits: ['bits erased', 'bit'], run_error: ['the error of one run', ''], precision: ['the precision asked', ''], success: ['the probability one run succeeds', ''],
    delivered_power: ['power delivered into the medium', 'W'], memory_bits: ['bits moved to and from memory', 'bit'],
    digital_operations: ['operations a digital machine needs for the same result', ''], digital_memory_bits: ['bits a digital machine moves', 'bit'],
  };
  let html = '<table class="values">';
  for (const [k, [label, unit]] of Object.entries(words)) {
    const v = w[k];
    if (v === null || v === undefined || v < 0) continue;
    html += `<tr><td>${esc(label)}</td><td class="v">${esc(number(v))} ${esc(unit)}</td></tr>`;
  }
  return html + `</table><p class="notes">${esc(w.source || '')}</p>`;
}

// ---- asking the ledger again ------------------------------------------------------------------------------------------------

function parse(text) {
  const t = String(text).trim().replace('−', '-').replace('×10^', 'e').replace(/\s/g, '');
  const v = Number(t);
  return Number.isFinite(v) ? v : NaN;
}

let pending = null;
async function recompute(run) {
  const e = experiment(run.experiment);
  const en = run.answer.energy;
  const body = {
    profile: run.profile || e.profile, overrides: state.overrides[run.key] || {}, workload: en.workload, rule: en.account.rule,
    baseline: e.baseline, baseline_overrides: state.baselineOverrides[run.key] || {},
  };
  const ask = post('/api/account', body);
  pending = ask;
  try {
    const answer = await ask;
    if (pending !== ask) return;
    run.answer.energy = { ...answer, repetitions_unbooked: answer.repetitions_unbooked };
    render();
  } catch (err) {
    const box = document.querySelector('.account-error');
    if (box) box.textContent = ` ${err.message}`;
  }
}

export function bookEnergy(root) {
  const run = current();
  if (!run) return;
  const shown = root.querySelector('#shown');
  if (shown) shown.addEventListener('change', () => { state.shown = shown.value; state.stage = null; render(); });
  root.querySelector('#ladder')?.addEventListener('click', (ev) => {
    const row = ev.target.closest('[data-stage]');
    if (!row || row.dataset.stage === 'total') return;
    state.stage = state.stage === row.dataset.stage ? null : row.dataset.stage;
    render();
  });
  for (const table of root.querySelectorAll('.coeffs')) {
    const which = table.dataset.which, block = table.closest('.block');
    const set = () => (state[which][run.key] ||= {});
    table.addEventListener('change', (ev) => {
      const tr = ev.target.closest('tr[data-key]');
      if (!tr) return;
      const lo = parse(tr.querySelector('.lo').value), hi = parse(tr.querySelector('.hi').value);
      if (!(lo <= hi)) { tr.classList.add('bad'); return; }
      set()[tr.dataset.key] = lo === hi ? lo : [lo, hi];
      recompute(run);
    });
    table.addEventListener('click', (ev) => {
      const tr = ev.target.closest('tr[data-key]');
      if (!tr) return;
      if (ev.target.classList.contains('remove')) { set()[tr.dataset.key] = null; recompute(run); }
      if (ev.target.classList.contains('restore')) { delete set()[tr.dataset.key]; recompute(run); }
    });
    block.querySelector('.declare')?.addEventListener('click', () => {
      const key = block.querySelector('.new-key').value;
      const lo = parse(block.querySelector('.new-lo').value), hi0 = block.querySelector('.new-hi').value.trim();
      const hi = hi0 ? parse(hi0) : lo;
      if (!key || !(lo <= hi)) { block.querySelector('.account-error').textContent = ' a parameter and a low ≤ high'; return; }
      set()[key] = lo === hi ? lo : [lo, hi];
      recompute(run);
    });
    block.querySelector('.reset')?.addEventListener('click', () => { state[which][run.key] = {}; recompute(run); });
  }
}

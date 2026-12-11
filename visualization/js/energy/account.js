// The energy of a verified result drawn (ADR 0223), as markup that needs no page: what the API's physical-computing engines
// answer (api/cpp/science/physical_computing.hpp, an account of computer::overheads) as SVG text.
//
//   svgLadder       from the wall plug down to the primitive: every stage's energy as an interval on one logarithmic axis,
//                   its physical floor as a tick, the core at the foot, missing stages and stages declared zero told in words
//   svgShare        the whole as one strip of shares at the midpoints, the primitive's slice marked and its share in words
//   svgTornado      what the total turns on: each declared parameter moved from its low to its high end
//   svgVerdicts     the ratio to a matched digital baseline at the core alone and at the wall plug, against one
//   svgUtilisation  the energy per result as the substrate is used more, beside the baseline's
//   svgFloors       the floors by the bits a reading resolves: k_B T ln 2, 8 k_B T · SNR, the shot noise of light
//
// Every number is also written in words beside its mark, and every stage is named: a hue never carries identity alone. Ink,
// hairlines and ground come from the page's CSS variables (--e-ink, --e-faint, --e-line, --e-ground, --e-chosen), so that a
// drawing follows the page by day and by night. The stages' inks are the visualization layer's ten (dynamics/charts.js),
// the core rose; encoding and readout share one, as both are booked at the wall-plug account's conversion boundary.

import { INKS } from '../dynamics/charts.js';

export const STAGES = ['encoding', 'core', 'readout', 'memory_io', 'drive', 'control', 'cooling', 'consumables', 'idle', 'verification', 'embodied'];

// The order from the plug inward, the primitive last.
export const LADDER = ['embodied', 'idle', 'consumables', 'cooling', 'control', 'verification', 'drive', 'memory_io', 'encoding', 'readout', 'core'];

export const STAGE_NAMES = {
  encoding: 'encoding (DAC, transducer)', core: 'core: the primitive', readout: 'readout (detector, ADC)', memory_io: 'memory and I/O',
  drive: 'drive (pumps, heaters, bias, source losses)', control: 'control and calibration', cooling: 'cooling', consumables: 'consumables',
  idle: 'idle (waiting between results)', verification: 'verification', embodied: 'embodied (fabrication, materials)',
};

export const STAGE_INKS = {
  core: INKS[0], readout: INKS[1], encoding: INKS[9], memory_io: INKS[4], drive: INKS[3], control: INKS[7], cooling: INKS[8],
  consumables: INKS[2], idle: INKS[6], embodied: INKS[5],
  verification: '#9a9196',  // eleven stages and ten inks: verification, most often declared zero, takes a neutral grey
};

// A parameter's key in words; a system's variables are named by their ids (device.laser.efficiency → laser: efficiency).
const keyName = (k) => {
  const parts = String(k).split('.');
  if (parts.length < 2) return String(k).replaceAll('_', ' ');
  const words = (x) => x.replaceAll('_', ' ');
  if (parts[0] === 'device' || parts[0] === 'zone') return `${words(parts.slice(1, -1).join('.'))}: ${words(parts[parts.length - 1])}`;
  return `${words(parts[0])}: ${words(parts.slice(1).join('.'))}`;
};

export const esc = (s) => String(s ?? '').replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));

const PREFIXES = [[1e9, 'GJ'], [1e6, 'MJ'], [1e3, 'kJ'], [1, 'J'], [1e-3, 'mJ'], [1e-6, 'µJ'], [1e-9, 'nJ'], [1e-12, 'pJ'], [1e-15, 'fJ'], [1e-18, 'aJ'], [1e-21, 'zJ'], [1e-24, 'yJ']];

// An energy as it is read: three significant figures with an SI prefix.
export function joules(x) {
  if (x === null || x === undefined || !Number.isFinite(x)) return '—';
  if (x === 0) return '0 J';
  const a = Math.abs(x);
  for (const [scale, unit] of PREFIXES) if (a >= scale * 0.9995) return `${+(x / scale).toPrecision(3)} ${unit}`;
  return `${x.toExponential(2)} J`;
}

// An interval of energies in words: one value where its ends agree to three figures.
export function joulesInterval(v) {
  if (!Array.isArray(v)) return joules(v);
  const [lo, hi] = v;
  return joules(lo) === joules(hi) ? joules(lo) : `${joules(lo)} – ${joules(hi)}`;
}

// A ratio or a share as it is read.
export function ratio(x) {
  if (x === null || x === undefined || !Number.isFinite(x)) return '—';
  const a = Math.abs(x);
  if (a >= 1e4 || (a > 0 && a < 1e-3)) return x.toExponential(1).replace('e+', 'e');
  return String(+x.toPrecision(3));
}
export function percent(x) {
  if (x === null || x === undefined || !Number.isFinite(x)) return '—';
  const p = 100 * x;
  if (p !== 0 && Math.abs(p) < 0.01) return `${p.toExponential(1).replace('e+', 'e')} %`;
  return `${+p.toPrecision(3)} %`;
}

export const mid = (v) => (Array.isArray(v) ? (v[0] > 0 && Number.isFinite(v[1]) ? Math.sqrt(v[0] * v[1]) : (v[0] + v[1]) / 2) : v);

// Decades that cover the positive values given, at least `least` of them.
export function decades(values, least = 2) {
  const pos = values.filter((v) => Number.isFinite(v) && v > 0);
  if (!pos.length) return [-15, -14];
  let lo = Math.floor(Math.log10(Math.min(...pos))), hi = Math.ceil(Math.log10(Math.max(...pos)));
  if (hi - lo < least) { const pad = least - (hi - lo); lo -= Math.floor(pad / 2); hi += Math.ceil(pad / 2); }
  return [lo, hi];
}

// The words and glyphs a verdict is told by.
export const VERDICTS = {
  superior: { glyph: '▲', word: 'superior', note: 'cheaper than the baseline at every point of both boxes' },
  inferior: { glyph: '▼', word: 'inferior', note: 'dearer than the baseline at every point of both boxes' },
  tie: { glyph: '＝', word: 'a tie', note: 'equal to the baseline: no win' },
  undecided: { glyph: '◇', word: 'undecided', note: 'the interval of the ratio contains one: the declared figures do not settle it' },
  'latency missed': { glyph: '⧗', word: 'latency missed', note: 'too slow for the workload' },
  unknown: { glyph: '?', word: 'not compared', note: '' },
  holds: { glyph: '✓', word: 'holds', note: '' },
  fails: { glyph: '✗', word: 'fails', note: '' },
};
export const verdict = (v) => VERDICTS[v] || VERDICTS.unknown;

function open(width, height, what, cls = '') {
  return `<svg xmlns="http://www.w3.org/2000/svg" class="e-chart ${cls}" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}" role="img" aria-label="${esc(what)}">`;
}

// ---- the ladder ----------------------------------------------------------------------------------------------------------

export function svgLadder(account, options = {}) {
  if (!account || !account.stages) return '';
  const width = options.width ?? 760, rowH = options.rowH ?? 30, labelW = 252, wordsW = 210, top = 34, bottom = 40;
  const plotW = width - labelW - wordsW - 16;
  const byStage = Object.fromEntries(account.stages.map((s) => [s.stage, s]));
  const rows = [{ stage: 'total', energy: account.total, present: true, floor: account.floor, floor_physical: true }, ...LADDER.map((k) => byStage[k]).filter(Boolean)];
  const values = [];
  for (const r of rows) {
    if (r.present) values.push(...r.energy.filter((v) => v > 0));
    if (r.floor) values.push(...r.floor.filter((v) => v > 0));
  }
  const [d0, d1] = decades(values, 3);
  const x = (v) => labelW + ((Math.log10(v) - d0) / (d1 - d0)) * plotW;
  const height = top + rows.length * rowH + bottom;
  const total = mid(account.total);
  let g = open(width, height, options.what ?? 'the energy of a verified result, stage by stage', 'e-ladder');
  g += `<text class="e-head" x="0" y="14">from the wall plug</text><text class="e-head" x="${width}" y="14" text-anchor="end">energy per verified result · share</text>`;
  const every = Math.max(1, Math.ceil(((d1 - d0) * 46) / plotW));  // a label every few decades where they would crowd
  for (let d = d0; d <= d1; d++) {
    const xx = x(10 ** d).toFixed(1);
    g += `<line class="e-grid" x1="${xx}" y1="${top - 6}" x2="${xx}" y2="${height - bottom + 4}"/>`;
    if ((d - d0) % every === 0) g += `<text class="e-tick" x="${xx}" y="${height - bottom + 18}" text-anchor="middle">${esc(joules(10 ** d))}</text>`;
  }
  g += `<text class="e-axis" x="${labelW + plotW / 2}" y="${height - 6}" text-anchor="middle">joules, on a logarithmic axis; the band is the interval over the declared figures, the dot its midpoint, the bar | the stage's physical floor</text>`;
  rows.forEach((r, i) => {
    const y = top + i * rowH, cy = y + rowH / 2;
    const isTotal = r.stage === 'total', isCore = r.stage === 'core';
    const name = isTotal ? 'at the wall plug: the whole' : STAGE_NAMES[r.stage] || r.stage;
    const ink = isTotal ? 'var(--e-ink)' : STAGE_INKS[r.stage];
    const chosen = options.chosen === r.stage ? ' e-chosen' : '';
    g += `<g class="e-row${isCore ? ' e-core' : ''}${isTotal ? ' e-total' : ''}${chosen}" data-stage="${esc(r.stage)}">`;
    if (isTotal || isCore) g += `<rect class="e-band-row" x="0" y="${y + 1}" width="${width}" height="${rowH - 2}"/>`;
    g += `<rect class="e-swatch" x="0" y="${cy - 5}" width="10" height="10" fill="${ink}"/>`;
    g += `<text class="e-label" x="16" y="${cy + 4}">${esc(name)}</text>`;
    let words = '';
    if (!r.present) {
      g += `<line class="e-missing" x1="${labelW}" y1="${cy}" x2="${labelW + plotW}" y2="${cy}"/>`;
      words = 'missing: nothing declared';
    } else if (r.energy[1] <= 0) {
      words = r.reason ? `zero: ${r.reason}` : 'zero';
    } else {
      const lo = Math.max(r.energy[0], 10 ** d0), hi = r.energy[1], m = mid(r.energy);
      g += `<rect class="e-band" x="${x(lo).toFixed(1)}" y="${cy - 6}" width="${Math.max(1.5, x(hi) - x(lo)).toFixed(1)}" height="12" fill="${ink}"/>`;
      g += `<line class="e-stem" x1="${labelW}" y1="${cy}" x2="${x(m).toFixed(1)}" y2="${cy}" stroke="${ink}"/>`;
      g += `<circle class="e-dot" cx="${x(m).toFixed(1)}" cy="${cy}" r="3.6" fill="${ink}"/>`;
      words = `${joulesInterval(r.energy)}${isTotal ? '' : ` · ${percent(m / total)}`}`;
    }
    if (r.floor && r.floor[1] > 0 && r.floor[0] >= 10 ** d0) {
      const fx = x(r.floor[0]).toFixed(1);
      g += `<line class="e-floor${r.floor_physical === false ? ' e-reference' : ''}" x1="${fx}" y1="${cy - 10}" x2="${fx}" y2="${cy + 10}"><title>${esc((r.floor_law || 'floor') + ': ' + joulesInterval(r.floor))}</title></line>`;
    }
    if (r.below_floor) words = `⚠ below its floor · ${words}`;
    if (account.dominant === r.stage) words = `◆ ${words}`;
    g += `<text class="e-words" x="${width}" y="${cy + 4}" text-anchor="end">${esc(words)}</text>`;
    g += '</g>';
  });
  return g + '</svg>';
}

// ---- the share strip -----------------------------------------------------------------------------------------------------

export function svgShare(account, options = {}) {
  if (!account || !account.stages) return '';
  const width = options.width ?? 760, height = 92, barY = 26, barH = 22;
  const parts = LADDER.slice().reverse().map((k) => account.stages.find((s) => s.stage === k)).filter((s) => s && s.present && s.mid > 0);
  const sum = parts.reduce((a, s) => a + s.mid, 0) || 1;
  let g = open(width, height, options.what ?? 'the whole as shares of its stages', 'e-share');
  const share = account.core_share || [0, 0];
  const coreMissing = (account.missing || []).includes('core');
  g += `<text class="e-head" x="0" y="14">${coreMissing ? 'the primitive is missing: its share of the whole is not known' : `the primitive's share of the whole: ${esc(percent(share[0]))} – ${esc(percent(share[1]))}; the overheads multiply it by ${esc(ratio((account.overhead_factor || [])[0]))} – ${esc(ratio((account.overhead_factor || [])[1]))}`}</text>`;
  let at = 0;
  for (const s of parts) {
    const w = (s.mid / sum) * width;
    g += `<rect class="e-slice${s.stage === 'core' ? ' e-core' : ''}" data-stage="${esc(s.stage)}" x="${at.toFixed(2)}" y="${barY}" width="${Math.max(0, w).toFixed(2)}" height="${barH}" fill="${STAGE_INKS[s.stage]}"><title>${esc(`${STAGE_NAMES[s.stage]}: ${percent(s.mid / sum)}`)}</title></rect>`;
    if (w > 70) g += `<text class="e-slice-label" x="${(at + 4).toFixed(1)}" y="${barY + 15}">${esc(s.stage.replace('_', ' '))} ${esc(percent(s.mid / sum))}</text>`;
    at += w;
  }
  const core = parts.find((s) => s.stage === 'core');  // the strip runs from the core outward, so the core stands first
  if (core) g += `<path class="e-pointer" d="M2 ${barY + barH + 2} v10 h14"/><text class="e-words" x="20" y="${barY + barH + 16}">← the core, at the midpoints: ${esc(percent(core.mid / sum))}</text>`;
  else g += `<text class="e-words" x="0" y="${barY + barH + 16}">the core is missing or zero at the midpoints</text>`;
  return g + '</svg>';
}

// ---- the tornado ---------------------------------------------------------------------------------------------------------

export function svgTornado(account, options = {}) {
  const items = (account?.tornado || []).filter((t) => t.low > 0 && t.high > 0).slice(0, options.most ?? 8);
  if (!items.length) return '';
  const width = options.width ?? 760, rowH = 24, labelW = 220, wordsW = 150, top = 26, bottom = 30;
  const plotW = width - labelW - wordsW - 12;
  const centre = account.total_mid ?? mid(account.total);
  const [d0, d1] = decades([...items.flatMap((t) => [t.low, t.high]), centre], 1);
  const x = (v) => labelW + ((Math.log10(v) - d0) / (d1 - d0)) * plotW;
  const height = top + items.length * rowH + bottom;
  let g = open(width, height, options.what ?? 'what the total turns on', 'e-tornado');
  g += `<text class="e-head" x="0" y="14">what the total turns on: each parameter from its low to its high end, the others at their midpoints</text>`;
  for (let d = d0; d <= d1; d++) g += `<line class="e-grid" x1="${x(10 ** d).toFixed(1)}" y1="${top - 4}" x2="${x(10 ** d).toFixed(1)}" y2="${height - bottom}"/><text class="e-tick" x="${x(10 ** d).toFixed(1)}" y="${height - bottom + 14}" text-anchor="middle">${esc(joules(10 ** d))}</text>`;
  g += `<line class="e-centre" x1="${x(centre).toFixed(1)}" y1="${top - 6}" x2="${x(centre).toFixed(1)}" y2="${height - bottom}"/>`;
  items.forEach((t, i) => {
    const cy = top + i * rowH + rowH / 2, a = Math.min(t.low, t.high), b = Math.max(t.low, t.high);
    g += `<g class="e-row" data-key="${esc(t.key)}"><text class="e-label" x="0" y="${cy + 4}">${esc(keyName(t.key))} <tspan class="e-grade">${esc(t.grade ? 'grade ' + t.grade : '')}</tspan></text>`;
    g += `<rect class="e-swing" x="${x(a).toFixed(1)}" y="${cy - 7}" width="${Math.max(1.5, x(b) - x(a)).toFixed(1)}" height="14"/>`;
    g += `<text class="e-words" x="${width}" y="${cy + 4}" text-anchor="end">×${esc(ratio(Math.exp(t.log_swing ?? 0)))} · ${esc(joules(a))} – ${esc(joules(b))}</text></g>`;
  });
  return g + '</svg>';
}

// ---- the verdicts against a baseline -------------------------------------------------------------------------------------

export function svgVerdicts(comparison, options = {}) {
  if (!comparison || !comparison.ratio) return '';
  const width = options.width ?? 760, rowH = 34, labelW = 210, wordsW = 210, top = 28, bottom = 34;
  const plotW = width - labelW - wordsW - 12;
  const rows = [];
  if (comparison.core_ratio) rows.push({ name: 'at the core alone', r: comparison.core_ratio, v: comparison.core_verdict });
  rows.push({ name: 'at the wall plug', r: comparison.ratio, v: comparison.verdict });
  const [d0, d1] = decades([...rows.flatMap((r) => r.r), 1], 2);
  const x = (v) => labelW + ((Math.log10(Math.min(Math.max(v, 10 ** d0), 10 ** d1)) - d0) / (d1 - d0)) * plotW;
  const height = top + rows.length * rowH + bottom;
  let g = open(width, height, options.what ?? 'the ratio to the matched digital baseline', 'e-verdicts');
  g += `<text class="e-head" x="0" y="14">baseline ÷ substrate: above one the substrate spends less (${esc(comparison.baseline || 'baseline')})</text>`;
  for (let d = d0; d <= d1; d++) g += `<line class="e-grid${d === 0 ? ' e-one' : ''}" x1="${x(10 ** d).toFixed(1)}" y1="${top - 4}" x2="${x(10 ** d).toFixed(1)}" y2="${height - bottom}"/><text class="e-tick" x="${x(10 ** d).toFixed(1)}" y="${height - bottom + 14}" text-anchor="middle">${esc(ratio(10 ** d))}</text>`;
  rows.forEach((r, i) => {
    const cy = top + i * rowH + rowH / 2, v = verdict(r.v);
    g += `<g class="e-row e-verdict-${esc(String(r.v).replace(' ', '-'))}"><text class="e-label" x="0" y="${cy + 4}">${esc(r.name)}</text>`;
    g += `<rect class="e-ratio" x="${x(r.r[0]).toFixed(1)}" y="${cy - 7}" width="${Math.max(2, x(r.r[1]) - x(r.r[0])).toFixed(1)}" height="14"/>`;
    g += `<text class="e-words" x="${width}" y="${cy + 4}" text-anchor="end">${esc(v.glyph)} ${esc(v.word)} · ${esc(ratio(r.r[0]))} – ${esc(ratio(r.r[1]))}</text></g>`;
  });
  return g + '</svg>';
}

// ---- the utilisation curve ------------------------------------------------------------------------------------------------

export function svgUtilisation(curve, baseline, options = {}) {
  if (!curve || !curve.length) return '';
  const width = options.width ?? 760, height = options.height ?? 240, m = { l: 66, r: 150, t: 24, b: 40 };
  const w = width - m.l - m.r, h = height - m.t - m.b;
  const all = [...curve, ...(baseline || [])].map((p) => p[1]);
  const [d0, d1] = decades(all, 1);
  const sx = (u) => m.l + ((Math.log10(u) + 2) / 2) * w;  // utilisation from 1 % to 100 % on a logarithmic axis
  const sy = (e) => m.t + h - ((Math.log10(e) - d0) / (d1 - d0)) * h;
  let g = open(width, height, options.what ?? 'the energy per result over the utilisation', 'e-utilisation');
  g += `<text class="e-head" x="0" y="14">energy per verified result as the substrate is used more (idle and embodied energy spread over more results)</text>`;
  for (const u of [0.01, 0.03, 0.1, 0.3, 1]) g += `<line class="e-grid" x1="${sx(u).toFixed(1)}" y1="${m.t}" x2="${sx(u).toFixed(1)}" y2="${m.t + h}"/><text class="e-tick" x="${sx(u).toFixed(1)}" y="${m.t + h + 15}" text-anchor="middle">${esc(percent(u))}</text>`;
  for (let d = d0; d <= d1; d++) g += `<line class="e-grid" x1="${m.l}" y1="${sy(10 ** d).toFixed(1)}" x2="${m.l + w}" y2="${sy(10 ** d).toFixed(1)}"/><text class="e-tick" x="${m.l - 6}" y="${(sy(10 ** d) + 4).toFixed(1)}" text-anchor="end">${esc(joules(10 ** d))}</text>`;
  g += `<text class="e-axis" x="${m.l + w / 2}" y="${height - 6}" text-anchor="middle">utilisation: the share of the time it computes</text>`;
  const line = (pts, cls, ink, name) => {
    const d = pts.filter((p) => p[0] > 0 && p[1] > 0).map((p, i) => `${i ? 'L' : 'M'}${sx(p[0]).toFixed(1)} ${sy(p[1]).toFixed(1)}`).join(' ');
    const last = pts[pts.length - 1];
    return `<path class="${cls}" d="${d}" stroke="${ink}"/><text class="e-words" x="${m.l + w + 8}" y="${(sy(last[1]) + 4).toFixed(1)}" fill="${ink}">${esc(name)} ${esc(joules(last[1]))}</text>`;
  };
  g += line(curve, 'e-curve', INKS[0], options.name ?? 'the substrate');
  if (baseline && baseline.length) g += line(baseline, 'e-curve e-baseline', INKS[4], options.baselineName ?? 'the baseline');
  return g + '</svg>';
}

// ---- the floors ------------------------------------------------------------------------------------------------------------

export function svgFloors(floors, options = {}) {
  const rows = floors?.by_bits || [];
  if (!rows.length) return '';
  const width = options.width ?? 760, height = options.height ?? 280, m = { l: 66, r: 190, t: 24, b: 40 };
  const w = width - m.l - m.r, h = height - m.t - m.b;
  const [d0, d1] = decades(rows.flatMap((r) => [r.adc, r.shot, r.shannon]), 2);
  const b0 = rows[0].bits, b1 = rows[rows.length - 1].bits;
  const sx = (b) => m.l + ((b - b0) / (b1 - b0)) * w, sy = (e) => m.t + h - ((Math.log10(e) - d0) / (d1 - d0)) * h;
  let g = open(width, height, options.what ?? 'the physical floors by the bits a reading resolves', 'e-floors');
  g += `<text class="e-head" x="0" y="14">the least energy physics allows for one reading of b bits, at ${esc(String(floors.temperature))} K</text>`;
  for (let b = b0; b <= b1; b += 2) g += `<line class="e-grid" x1="${sx(b).toFixed(1)}" y1="${m.t}" x2="${sx(b).toFixed(1)}" y2="${m.t + h}"/><text class="e-tick" x="${sx(b).toFixed(1)}" y="${m.t + h + 15}" text-anchor="middle">${b}</text>`;
  for (let d = d0; d <= d1; d += Math.max(1, Math.ceil((d1 - d0) / 8))) g += `<line class="e-grid" x1="${m.l}" y1="${sy(10 ** d).toFixed(1)}" x2="${m.l + w}" y2="${sy(10 ** d).toFixed(1)}"/><text class="e-tick" x="${m.l - 6}" y="${(sy(10 ** d) + 4).toFixed(1)}" text-anchor="end">${esc(joules(10 ** d))}</text>`;
  g += `<text class="e-axis" x="${m.l + w / 2}" y="${height - 6}" text-anchor="middle">bits resolved by one reading</text>`;
  const curves = [['adc', 'a conversion: 8 k_B T · SNR', INKS[1]], ['shot', 'light: SNR photons of h ν', INKS[3]], ['shannon', 'information: b k_B T ln 2', INKS[2]]];
  for (const [k, name, ink] of curves) {
    const d = rows.map((r, i) => `${i ? 'L' : 'M'}${sx(r.bits).toFixed(1)} ${sy(r[k]).toFixed(1)}`).join(' ');
    const last = rows[rows.length - 1];
    g += `<path class="e-curve" d="${d}" stroke="${ink}"/><text class="e-words" x="${m.l + w + 8}" y="${(sy(last[k]) + 4).toFixed(1)}" fill="${ink}">${esc(name)}</text>`;
  }
  return g + '</svg>';
}

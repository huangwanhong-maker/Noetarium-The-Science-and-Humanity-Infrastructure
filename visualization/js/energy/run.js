// What a run of a physical computer shows, drawn (ADR 0223): a series (a curve, points, steps or bars, on linear or logarithmic
// axes, every curve named in a legend) and a field on a grid (a magnitude in the layer's orchid map, a signed one in its
// orchid-gold map, with its scale in words). They take a run's `result` as the API's physical-computing engines answer it
// (science/physical_computing/experiment.hpp) and ask no server.

import { INKS } from '../dynamics/charts.js';
import { colourMap } from '../../styles/palettes.js';
import { cssColour } from '../../styles/colour.js';
import { esc } from './account.js';

const num = (v) => {
  if (!Number.isFinite(v)) return '—';
  const a = Math.abs(v);
  if (a !== 0 && (a < 1e-3 || a >= 1e5)) return v.toExponential(1).replace('e+', 'e');
  return String(+v.toPrecision(4));
};

function niceTicks(lo, hi, n = 5) {
  if (!(hi > lo)) return [lo];
  const raw = (hi - lo) / n, p = 10 ** Math.floor(Math.log10(raw));
  const step = [1, 2, 5, 10].map((k) => k * p).find((s) => s >= raw) ?? raw;
  const out = [];
  for (let v = Math.ceil(lo / step - 1e-9) * step; v <= hi + 1e-9 * step; v += step) out.push(Math.abs(v) < step * 1e-9 ? 0 : v);
  return out;
}

// One axis's scale: linear, or logarithmic over the positive values.
function axis(values, log, lo0, hi0) {
  const fin = values.filter((v) => Number.isFinite(v) && (!log || v > 0));
  if (!fin.length) return { lo: 0, hi: 1, log: false, ticks: [0, 1], f: (v) => v };
  let lo = lo0 ?? Math.min(...fin), hi = hi0 ?? Math.max(...fin);
  if (log) {
    let a = Math.floor(Math.log10(lo)), b = Math.ceil(Math.log10(hi));
    if (a === b) b = a + 1;
    const ticks = [];
    const step = Math.max(1, Math.ceil((b - a) / 6));
    for (let d = a; d <= b; d += step) ticks.push(10 ** d);
    return { lo: a, hi: b, log: true, ticks, f: (v) => Math.log10(v) };
  }
  if (lo === hi) { const pad = Math.abs(lo) > 0 ? Math.abs(lo) * 0.1 : 1; lo -= pad; hi += pad; }
  const pad = (hi - lo) * 0.04;
  lo -= pad, hi += pad;
  return { lo, hi, log: false, ticks: niceTicks(lo, hi), f: (v) => v };
}

export function svgSeries(s, options = {}) {
  if (!s || !s.x || !s.ys || !s.ys.length) return '';
  const width = options.width ?? 640, height = options.height ?? 260;
  const names = s.names || [];
  const legend = names.length > 1 ? Math.min(220, 24 + 6.6 * Math.max(...names.map((n) => String(n).length))) : 0;
  const m = { l: 62, r: 14 + legend, t: 26, b: 44 };
  const w = width - m.l - m.r, h = height - m.t - m.b;
  const bars = s.kind === 'bars';
  const X = bars ? { lo: -0.6, hi: s.x.length - 0.4, log: false, ticks: [], f: (v) => v } : axis(s.x, s.log_x);
  const Y = axis(s.ys.flat().concat(bars && !s.log_y ? [0] : []), s.log_y);
  const sx = (v) => m.l + ((X.f(v) - X.lo) / (X.hi - X.lo)) * w, sy = (v) => m.t + h - ((Y.f(v) - Y.lo) / (Y.hi - Y.lo)) * h;
  let g = `<svg xmlns="http://www.w3.org/2000/svg" class="e-chart e-series" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}" role="img" aria-label="${esc(s.title || s.id)}">`;
  g += `<text class="e-head" x="0" y="14">${esc(s.title || s.id)}</text>`;
  for (const t of X.ticks) g += `<line class="e-grid" x1="${sx(t).toFixed(1)}" y1="${m.t}" x2="${sx(t).toFixed(1)}" y2="${m.t + h}"/><text class="e-tick" x="${sx(t).toFixed(1)}" y="${m.t + h + 14}" text-anchor="middle">${esc(num(t))}</text>`;
  for (const t of Y.ticks) g += `<line class="e-grid" x1="${m.l}" y1="${sy(t).toFixed(1)}" x2="${m.l + w}" y2="${sy(t).toFixed(1)}"/><text class="e-tick" x="${m.l - 6}" y="${(sy(t) + 4).toFixed(1)}" text-anchor="end">${esc(num(t))}</text>`;
  const xl = [s.x_label, s.x_unit ? `(${s.x_unit})` : ''].filter(Boolean).join(' '), yl = [s.y_label, s.y_unit ? `(${s.y_unit})` : ''].filter(Boolean).join(' ');
  g += `<text class="e-axis" x="${m.l + w / 2}" y="${height - 6}" text-anchor="middle">${esc(xl)}</text>`;
  g += `<text class="e-axis" transform="translate(12 ${m.t + h / 2}) rotate(-90)" text-anchor="middle">${esc(yl)}</text>`;
  if (bars) {
    const labels = String(s.x_label || '').split('·').map((t) => t.trim());
    const k = s.ys.length, slot = w / s.x.length, bw = Math.min(46, (slot * 0.7) / k);
    s.ys.forEach((ys, j) => ys.forEach((v, i) => {
      if (!Number.isFinite(v)) return;
      const base = s.log_y ? m.t + h : sy(0);
      const x0 = m.l + slot * i + slot / 2 - (k * bw) / 2 + j * bw, y0 = Math.min(base, sy(v));
      g += `<rect class="e-bar" x="${x0.toFixed(1)}" y="${y0.toFixed(1)}" width="${bw.toFixed(1)}" height="${Math.abs(base - sy(v)).toFixed(1)}" fill="${INKS[j % 10]}"/>`;
      g += `<text class="e-words" x="${(x0 + bw / 2).toFixed(1)}" y="${(y0 - 4).toFixed(1)}" text-anchor="middle">${esc(num(v))}</text>`;
    }));
    labels.forEach((t, i) => { if (i < s.x.length) g += `<text class="e-tick" x="${(m.l + slot * i + slot / 2).toFixed(1)}" y="${m.t + h + 14}" text-anchor="middle">${esc(t)}</text>`; });
  } else {
    s.ys.forEach((ys, j) => {
      const ink = INKS[j % 10];
      let d = '';
      for (let i = 0; i < s.x.length; i++) {
        const v = ys[i];
        if (!Number.isFinite(v) || (Y.log && !(v > 0)) || (X.log && !(s.x[i] > 0))) continue;
        if (s.kind === 'points') g += `<circle class="e-point" cx="${sx(s.x[i]).toFixed(1)}" cy="${sy(v).toFixed(1)}" r="2.2" fill="${ink}"/>`;
        else if (s.kind === 'steps' && d) d += `H${sx(s.x[i]).toFixed(1)}V${sy(v).toFixed(1)}`;
        else d += `${d ? 'L' : 'M'}${sx(s.x[i]).toFixed(1)} ${sy(v).toFixed(1)}`;
      }
      if (d) g += `<path class="e-curve" d="${d}" stroke="${ink}"/>`;
    });
  }
  if (legend && !bars) names.forEach((n, j) => {
    g += `<rect x="${width - legend + 4}" y="${m.t + j * 16}" width="10" height="10" fill="${INKS[j % 10]}"/><text class="e-words" x="${width - legend + 18}" y="${m.t + j * 16 + 9}">${esc(n)}</text>`;
  });
  if (s.note) g += `<text class="e-note" x="${m.l}" y="${m.t - 6}">${esc(s.note)}</text>`;
  return g + '</svg>';
}

export function svgField(f, options = {}) {
  if (!f || !f.rows || !f.cols || !f.values?.length) return '';
  const size = options.size ?? 300, legendW = 120;
  const cell = Math.max(1, Math.min(24, size / Math.max(f.rows, f.cols)));
  const w = cell * f.cols, h = cell * f.rows, width = w + legendW + 10, height = h + 40;
  const fin = f.values.filter(Number.isFinite);
  const diverging = f.palette === 'diverging';
  let lo = Math.min(...fin), hi = Math.max(...fin);
  if (diverging) { const a = Math.max(Math.abs(lo), Math.abs(hi)) || 1; lo = -a, hi = a; }
  const ramp = colourMap(diverging ? 'orchid-gold' : 'orchid').colour;
  const colour = (v) => (Number.isFinite(v) ? cssColour(ramp(hi > lo ? (v - lo) / (hi - lo) : 0.5)) : 'none');
  let g = `<svg xmlns="http://www.w3.org/2000/svg" class="e-chart e-field" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}" role="img" aria-label="${esc(f.title || f.id)}">`;
  g += `<text class="e-head" x="0" y="14">${esc(f.title || f.id)}</text><g transform="translate(0 24)">`;
  for (let i = 0; i < f.rows; i++) for (let j = 0; j < f.cols; j++) {
    const v = f.values[i * f.cols + j];
    g += `<rect x="${(j * cell).toFixed(2)}" y="${(i * cell).toFixed(2)}" width="${(cell + 0.3).toFixed(2)}" height="${(cell + 0.3).toFixed(2)}" fill="${colour(v)}"/>`;
  }
  g += '</g>';
  const lx = w + 14;
  for (let k = 0; k < 20; k++) g += `<rect x="${lx}" y="${(24 + (h * k) / 20).toFixed(1)}" width="14" height="${(h / 20 + 0.5).toFixed(1)}" fill="${colour(hi - ((hi - lo) * k) / 19)}"/>`;
  g += `<text class="e-tick" x="${lx + 20}" y="34">${esc(num(hi))} ${esc(f.unit || '')}</text><text class="e-tick" x="${lx + 20}" y="${24 + h}">${esc(num(lo))} ${esc(f.unit || '')}</text>`;
  if (f.note) g += `<text class="e-note" x="0" y="${height - 4}">${esc(f.note)}</text>`;
  return g + '</svg>';
}

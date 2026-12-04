// A corpus in time (ADR 0215): its items along a line of time in lanes (by language, by producer or by kind), each item a mark
// at its time or a bar over its interval, told apart by a glyph for what it is (said, signed, written, drawn from a grammar,
// invented), and the relational state over time as the number of relations read holding and contested.

import { esc, hueOf, isoDay, textWidth, timeTicks } from './common.js';

export const ORIGIN_GLYPHS = { attested: '●', elicited: '◍', transcribed: '◐', translated: '◑', generated: '◇', invented: '☆' };

export function lanesOf(items, by = 'language') {
  const lanes = new Map();
  for (const i of items) {
    const keys = by === 'producer' ? (i.producers ?? []).map((p) => p.entity) : by === 'kind' ? [i.kind] : (i.languages ?? []);
    for (const k of keys.length ? keys : ['—']) {
      if (!lanes.has(k)) lanes.set(k, []);
      lanes.get(k).push(i);
    }
  }
  return [...lanes.entries()].sort((a, b) => b[1].length - a[1].length || String(a[0]).localeCompare(String(b[0])));
}

export function svgTimeline(items, options = {}) {
  const by = options.by ?? 'language', names = options.names ?? {};
  const dated = items.filter((i) => i.when && Number.isFinite(i.when.start));
  const lanes = lanesOf(dated, by);
  const left = Math.max(80, ...lanes.map(([k]) => textWidth(names[k] ?? k, 12) + 16));
  const width = options.width ?? 720, row = 24, top = 10, height = top + lanes.length * row + 34;
  if (dated.length === 0) return `<svg class="c-timeline" viewBox="0 0 ${width} 60" width="${width}" height="60"><text class="c-empty" x="${width / 2}" y="30" text-anchor="middle">No item here has a time.</text></svg>`;
  let from = options.from ?? Math.min(...dated.map((i) => i.when.start)), to = options.to ?? Math.max(...dated.map((i) => i.when.end ?? i.when.start));
  if (to <= from) { from -= 86400 * 30; to += 86400 * 30; }
  const x = (t) => left + ((t - from) / (to - from)) * (width - left - 14);
  const marks = [];
  lanes.forEach(([k, xs], r) => {
    const y = top + r * row + row / 2;
    const hue = hueOf(k, lanes.map(([n]) => n));
    marks.push(`<text class="c-lane" x="${left - 8}" y="${y + 4}" text-anchor="end">${esc(names[k] ?? k)}</text><line class="c-lane-rule" x1="${left}" y1="${y}" x2="${width - 14}" y2="${y}"/>`);
    for (const i of xs) {
      const t0 = Math.max(from, i.when.start), t1 = Math.min(to, i.when.end ?? i.when.start);
      const glyph = ORIGIN_GLYPHS[i.origin ?? 'attested'] ?? '●';
      const title = `${i.id}: ${(i.text ?? '').slice(0, 80)} (${i.kind}, ${i.origin ?? 'attested'}, ${isoDay(i.when.start)}${i.when.end > i.when.start ? ` to ${isoDay(i.when.end)}` : ''})`;
      if (t1 - t0 > (to - from) * 0.01) marks.push(`<rect class="c-item-bar" data-item="${esc(i.id)}" x="${x(t0).toFixed(1)}" y="${y - 4}" width="${(x(t1) - x(t0)).toFixed(1)}" height="8" rx="2" fill="${hue}" opacity="0.45"><title>${esc(title)}</title></rect>`);
      marks.push(`<text class="c-item" data-item="${esc(i.id)}" x="${x((t0 + t1) / 2).toFixed(1)}" y="${y + 4}" text-anchor="middle" fill="${hue}">${glyph}<title>${esc(title)}</title></text>`);
    }
  });
  const base = top + lanes.length * row + 6;
  marks.push(`<line class="c-axis" x1="${left}" y1="${base}" x2="${width - 14}" y2="${base}"/>`);
  for (const tk of timeTicks(from, to, 8)) marks.push(`<line class="c-tick" x1="${x(tk.t).toFixed(1)}" y1="${base - 3}" x2="${x(tk.t).toFixed(1)}" y2="${base + 3}"/><text class="c-tick-label" x="${x(tk.t).toFixed(1)}" y="${base + 17}" text-anchor="middle">${esc(tk.label)}</text>`);
  if (options.at !== undefined && options.at >= from && options.at <= to) marks.push(`<line class="c-now" x1="${x(options.at).toFixed(1)}" y1="${top - 4}" x2="${x(options.at).toFixed(1)}" y2="${base}"/>`);
  return `<svg class="c-timeline" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}">${marks.join('')}</svg>`;
}

// The relational state over time: relations read holding (a filled area) and contested (a line), from the engine's snapshots.
export function svgState(snapshots, options = {}) {
  const width = options.width ?? 720, height = options.height ?? 120, left = 36, bottom = 22;
  if (!snapshots || snapshots.length < 2) return `<svg class="c-state" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}"></svg>`;
  const from = snapshots[0].t, to = snapshots[snapshots.length - 1].t;
  const top = Math.max(1, ...snapshots.map((s) => Math.max(s.holds, s.contested)));
  const x = (t) => left + ((t - from) / (to - from || 1)) * (width - left - 10);
  const y = (v) => height - bottom - (v / top) * (height - bottom - 10);
  const area = `M${x(from).toFixed(1)},${y(0).toFixed(1)} ` + snapshots.map((s) => `L${x(s.t).toFixed(1)},${y(s.holds).toFixed(1)}`).join(' ') + ` L${x(to).toFixed(1)},${y(0).toFixed(1)} Z`;
  const contested = snapshots.map((s, i) => `${i ? 'L' : 'M'}${x(s.t).toFixed(1)},${y(s.contested).toFixed(1)}`).join(' ');
  const ticks = timeTicks(from, to, 7).map((tk) => `<text class="c-tick-label" x="${x(tk.t).toFixed(1)}" y="${height - 6}" text-anchor="middle">${esc(tk.label)}</text>`).join('');
  return `<svg class="c-state" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}"><path class="c-state-holds" d="${area}"><title>relations read holding</title></path><path class="c-state-contested" d="${contested}" fill="none"><title>relations contested</title></path><text class="c-tick-label" x="${left - 6}" y="${y(top) + 4}" text-anchor="end">${top}</text><text class="c-tick-label" x="${left - 6}" y="${y(0) + 4}" text-anchor="end">0</text>${ticks}<text class="c-caption" x="${width - 10}" y="14" text-anchor="end">holding (area) · contested (line)</text></svg>`;
}

// Anchors on a material (ADR 0215): where an item lies in a recording, a film or an image, after W3C Media Fragments. A
// recording is drawn as the envelope of its samples with each anchored span over it and its item named; an image or a film's
// frame as its box with each anchored region outlined. Both take the anchors the engine gives (t0, t1, box) and nothing else of
// the material: the bytes are the holding's, read by the page that has them.

import { esc, hueOf } from './common.js';

// The envelope of a sound: the largest magnitude in each of `columns` equal runs of samples (a Float32Array or an array).
export function envelope(samples, columns) {
  const out = new Array(columns).fill(0);
  const n = samples.length;
  for (let c = 0; c < columns; c += 1) {
    const a = Math.floor((c * n) / columns), b = Math.max(a + 1, Math.floor(((c + 1) * n) / columns));
    let m = 0;
    for (let i = a; i < b && i < n; i += 1) m = Math.max(m, Math.abs(samples[i]));
    out[c] = m;
  }
  return out;
}

export function svgWaveform(samples, duration, anchors = [], options = {}) {
  const width = options.width ?? 640, height = options.height ?? 96, mid = height / 2 - 8;
  const env = envelope(samples ?? [], width);
  const peak = Math.max(1e-9, ...env);
  const wave = env.map((v, i) => `M${i}.5,${(mid - (v / peak) * (mid - 6)).toFixed(1)} V${(mid + (v / peak) * (mid - 6)).toFixed(1)}`).join('');
  const x = (t) => (t / (duration || 1)) * width;
  const spans = anchors
    .filter((a) => Number.isFinite(a.t0))
    .map((a) => `<g class="c-anchor" data-item="${esc(a.item ?? '')}"><rect x="${x(a.t0).toFixed(1)}" y="2" width="${Math.max(2, x(a.t1) - x(a.t0)).toFixed(1)}" height="${(mid * 2 - 4).toFixed(1)}" fill="${hueOf(a.item ?? '')}" opacity="0.18"/><text x="${(x(a.t0) + 3).toFixed(1)}" y="${height - 4}">${esc(a.label ?? a.item ?? '')}</text><title>${esc(`${a.item ?? ''}: t=${a.t0},${a.t1}`)}</title></g>`)
    .join('');
  return `<svg class="c-wave" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}">${spans}<path class="c-wave-line" d="${wave}"/><text class="c-caption" x="${width - 4}" y="12" text-anchor="end">${(duration ?? 0).toFixed(2)} s</text></svg>`;
}

export function svgRegions(width, height, anchors = [], options = {}) {
  const scale = Math.min(1, (options.width ?? 480) / (width || 1));
  const W = width * scale, H = height * scale;
  const boxes = anchors
    .filter((a) => Array.isArray(a.box))
    .map((a) => {
      const [x, y, w, h] = a.box.map((v) => v * scale);
      return `<g class="c-region" data-item="${esc(a.item ?? '')}"><rect x="${x.toFixed(1)}" y="${y.toFixed(1)}" width="${w.toFixed(1)}" height="${h.toFixed(1)}" stroke="${hueOf(a.item ?? '')}" fill="none"/><text x="${(x + 3).toFixed(1)}" y="${(y + 13).toFixed(1)}">${esc(a.label ?? a.item ?? '')}</text><title>${esc(`${a.item ?? ''}: xywh=pixel:${a.box.join(',')}${Number.isFinite(a.t0) ? ` at t=${a.t0},${a.t1}` : ''}`)}</title></g>`;
    })
    .join('');
  const image = options.href ? `<image href="${esc(options.href)}" x="0" y="0" width="${W.toFixed(1)}" height="${H.toFixed(1)}" preserveAspectRatio="none"/>` : `<rect class="c-frame" x="0" y="0" width="${W.toFixed(1)}" height="${H.toFixed(1)}"/>`;
  return `<svg class="c-regions" viewBox="0 0 ${W.toFixed(1)} ${H.toFixed(1)}" width="${W.toFixed(1)}" height="${H.toFixed(1)}">${image}${boxes}</svg>`;
}

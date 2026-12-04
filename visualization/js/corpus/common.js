// What every drawing of a corpus shares (ADR 0215): escaping, the widths of text, the validated hues, and the words and marks
// by which a relation's state and an attestation's change are told, never by colour alone.

import { MAPS } from '../../styles/palettes.js';

export const HUES = MAPS['categorical-apart'].stops;

export function esc(s) {
  return String(s ?? '').replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
}

// The width of a text in a serif face at a size, roughly: wide scripts take a full em, narrow letters less.
export function textWidth(s, size = 12) {
  let w = 0;
  for (const ch of String(s ?? '')) {
    const c = ch.codePointAt(0);
    if (c >= 0x2e80) w += 1;
    else if ('iljt.,;:!|\'"()[] '.includes(ch)) w += 0.32;
    else if ('mwMW'.includes(ch)) w += 0.85;
    else if (ch >= 'A' && ch <= 'Z') w += 0.66;
    else w += 0.53;
  }
  return Math.round(w * size * 100) / 100;
}

// How a relation stands at an instant: words, a line and a glyph for each state.
export const STATES = {
  holds: { word: 'holds', dash: '', glyph: '●' },
  inertia: { word: 'holds, by inertia', dash: '6 4', glyph: '◐' },
  contested: { word: 'contested', dash: '2 3', glyph: '◇' },
  ended: { word: 'ended', dash: '1 5', glyph: '○' },
  denied: { word: 'denied', dash: '1 5', glyph: '×' },
  none: { word: 'not attested', dash: '1 7', glyph: '·' },
};

// What an attestation says of a relation: that it holds, begins, ends, or is denied.
export const CHANGES = {
  holds: { glyph: '●', word: 'says it holds' },
  begins: { glyph: '▲', word: 'says it began' },
  ends: { glyph: '▼', word: 'says it ended' },
  denies: { glyph: '×', word: 'denies it' },
};

// A stable hue for a name among the validated ten (the same name, the same hue, in every drawing of a session).
export function hueOf(name, names = null) {
  if (names) {
    const i = names.indexOf(name);
    if (i >= 0) return HUES[i % HUES.length];
  }
  let h = 0;
  for (const ch of String(name)) h = (h * 31 + ch.codePointAt(0)) >>> 0;
  return HUES[h % HUES.length];
}

export function isoDay(t) {
  if (t === null || t === undefined || !Number.isFinite(t)) return '';
  return new Date(t * 1000).toISOString().slice(0, 10);
}

// Ticks over an interval of seconds: years, months or days, at most `most` of them.
export function timeTicks(from, to, most = 8) {
  const day = 86400, span = to - from;
  const out = [];
  if (!(span > 0)) return out;
  const d0 = new Date(from * 1000);
  if (span > 3 * 365 * day) {
    const y0 = d0.getUTCFullYear(), y1 = new Date(to * 1000).getUTCFullYear();
    const step = Math.max(1, Math.ceil((y1 - y0 + 1) / most));
    for (let y = y0 + 1; y <= y1; y += step) out.push({ t: Date.UTC(y, 0, 1) / 1000, label: String(y) });
  } else if (span > 60 * day) {
    const months = Math.ceil(span / (30.44 * day));
    const step = Math.max(1, Math.ceil(months / most));
    let y = d0.getUTCFullYear(), m = d0.getUTCMonth() + 1;
    for (let k = 0; k <= months + 1; k += 1) {
      if (m > 11) { m = 0; y += 1; }
      const t = Date.UTC(y, m, 1) / 1000;
      if (t > from && t < to && k % step === 0) out.push({ t, label: `${y}-${String(m + 1).padStart(2, '0')}` });
      m += 1;
    }
  } else {
    const step = Math.max(1, Math.ceil(span / day / most));
    for (let t = Math.ceil(from / day) * day; t < to; t += step * day) out.push({ t, label: isoDay(t) });
  }
  return out;
}

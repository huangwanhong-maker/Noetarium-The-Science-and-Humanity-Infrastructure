// What the page holds, and how it asks the server. Every number is the engines'; the page only keeps what was asked and drawn.

export const state = {
  status: null,       // the engines
  catalogue: [],      // every built family's experiments
  profiles: {},       // the declared profiles by id
  keys: [],           // the parameters a profile may declare
  kinds: [],          // the kinds of device a system may use (ADR 0224)
  devices: {},        // the device presets by id
  systems: {},        // the example systems by id, resolved
  hw: {},             // run key → the hardware view's state: the system chosen, its overrides, its account and sweep
  view: 'bench',
  chosen: null,       // the experiment on the bench
  params: {},         // experiment id → {parameter: value}, what the person set
  runs: [],           // every run of this session: {key, experiment, params, answer, at}; the latest last
  shown: null,        // the run whose energy is shown
  overrides: {},      // run key → {key: [lo, hi] | null}: figures changed by hand in its profile
  baselineOverrides: {},
  stage: null,        // the stage chosen in the ladder
  busy: false,
};

let redraw = () => {};
export const onRedraw = (f) => { redraw = f; };
export const render = () => redraw();

async function ask(method, path, body) {
  const r = await fetch(path, { method, headers: body ? { 'Content-Type': 'application/json' } : {}, body: body ? JSON.stringify(body) : undefined });
  let answer;
  try { answer = await r.json(); } catch { answer = { message: `the server answered ${r.status} with no JSON` }; }
  if (!r.ok) throw new Error(answer.message || `the server answered ${r.status}`);
  return answer;
}
export const get = (path) => ask('GET', path);
export const post = (path, body) => ask('POST', path, body);

export const esc = (s) => String(s ?? '').replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));

export function number(v, digits = 4) {
  if (v === null || v === undefined) return '—';
  if (typeof v !== 'number') return String(v);
  if (!Number.isFinite(v)) return v > 0 ? '∞' : v < 0 ? '−∞' : '—';
  const a = Math.abs(v);
  if (a !== 0 && (a < 1e-3 || a >= 1e6)) return v.toExponential(2).replace('e+', 'e').replace('-', '−');
  return String(+v.toPrecision(digits)).replace('-', '−');
}

// A verdict that holds only on what is declared: the side it would turn against has stages missing.
export function standingNote(c) {
  if (!c || c.standing !== 'on what is declared') return '';
  const missing = c.verdict === 'superior' ? c.substrate_missing : c.verdict === 'inferior' ? c.baseline_missing : [...(c.substrate_missing || []), ...(c.baseline_missing || [])];
  const side = c.verdict === 'superior' ? 'the substrate' : c.verdict === 'inferior' ? 'the baseline' : 'an account';
  return `on what is declared: ${side} leaves ${(missing || []).map((s) => s.replace('_', ' ')).join(', ')} undeclared, which could only add to it`;
}

export const experiment = (id) => state.catalogue.find((e) => e.id === id);
export const familyName = (f) => String(f || '').replace('_', ' ');
export const runOf = (key) => state.runs.find((r) => r.key === key);
export const latestOf = (id) => [...state.runs].reverse().find((r) => r.experiment === id);

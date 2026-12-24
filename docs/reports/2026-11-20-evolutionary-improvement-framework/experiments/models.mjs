// The two minimal models of Section 7, stated in full. Every number in the paper's numerical
// illustrations is produced by this file through run.mjs; nothing here calls a language model.
//
// E1. Growth against the rate of variation. Two types and an environment with two states. The
//     environment changes state with probability q in each turn. A type is multiplied by HI in its own
//     state and by LO in the other; after that a share mu of each type becomes the other type.
// E2. Reliance under proportional attachment. K lineages; in each turn one unit of reliance goes to a
//     lineage with probability proportional to (stock + a) x fit. Four mechanisms may be switched on:
//     upkeep, a term, scrutiny in proportion to reliance, and a shifting environment.

export const HI = 2.0, LO = 0.4;

// A small seeded generator (mulberry32), so that every run is repeatable.
export const mulberry = (a) => () => {
  a |= 0; a = (a + 0x6D2B79F5) | 0;
  let t = Math.imul(a ^ (a >>> 15), 1 | a);
  t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
  return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
};

// ---- E1 ------------------------------------------------------------------------------------------
export function environment(q, turns, seed) {
  const r = mulberry(seed), e = new Uint8Array(turns);
  let s = 0;
  for (let t = 0; t < turns; t++) { if (r() < q) s = 1 - s; e[t] = s; }
  return e;
}

// The long-run rate of growth, the mean of the logarithm of the factor by which the whole grows.
export function growthRate(env, mu) {
  let n0 = 0.5, n1 = 0.5, sum = 0;
  for (let t = 0; t < env.length; t++) {
    const a = n0 * (env[t] === 0 ? HI : LO), b = n1 * (env[t] === 1 ? HI : LO);
    n0 = (1 - mu) * a + mu * b; n1 = (1 - mu) * b + mu * a;
    const total = n0 + n1; sum += Math.log(total); n0 /= total; n1 /= total;
  }
  return sum / env.length;
}

// The rate of variation at which growth is greatest, by golden-section search on log10(mu).
export function bestVariation(env, lo = -6, hi = Math.log10(0.5)) {
  const g = (x) => growthRate(env, 10 ** x), phi = (Math.sqrt(5) - 1) / 2;
  let a = lo, b = hi, c = b - phi * (b - a), d = a + phi * (b - a), fc = g(c), fd = g(d);
  for (let k = 0; k < 40; k++) {
    if (fc > fd) { b = d; d = c; fd = fc; c = b - phi * (b - a); fc = g(c); }
    else { a = c; c = d; fc = fd; d = a + phi * (b - a); fd = g(d); }
  }
  const x = (a + b) / 2;
  const edge = g(hi);
  return edge > g(x) ? { mu: 10 ** hi, growth: edge } : { mu: 10 ** x, growth: g(x) };
}

// The bound of Proposition 3 for this model: the best sequence is the matched type in every turn.
export function trackingBound(env, mu, kinds = 2) {
  let switches = 0;
  for (let t = 1; t < env.length; t++) if (env[t] !== env[t - 1]) switches++;
  const T = env.length;
  return Math.log(HI) - (Math.log(kinds) + switches * Math.log((kinds - 1) / mu) + (T - 1 - switches) * Math.log(1 / (1 - mu))) / T;
}

// ---- E2 ------------------------------------------------------------------------------------------
// Returns the summary of a run and, if asked, who led in each turn after the first `burn` turns.
export function reliance({ kinds = 20, turns = 60000, burn = 10000, upkeep = 0, scrutiny = 0, term = 0, shift = 0, baseline = 1, seed = 1, keep = false }) {
  const r = mulberry(seed);
  const stock = new Float64Array(kinds), age = new Float64Array(kinds), weight = new Float64Array(kinds);
  const ids = Array.from({ length: kinds }, (_, i) => i);
  let nextId = kinds, env = 0, leader = -1, changes = 0, shareSum = 0, count = 0;
  if (term) for (let i = 0; i < kinds; i++) age[i] = Math.floor(r() * term);
  const reign = new Map(), led = keep ? new Int32Array(turns - burn) : null;
  for (let t = 0; t < turns; t++) {
    if (shift && r() < shift) env = 1 - env;
    // one unit of reliance arrives
    let total = 0;
    for (let i = 0; i < kinds; i++) { const fit = shift ? ((i % 2) === env ? 1 : 0.25) : 1; weight[i] = (stock[i] + baseline) * fit; total += weight[i]; }
    let x = r() * total, pick = 0;
    for (; pick < kinds - 1; pick++) { x -= weight[pick]; if (x <= 0) break; }
    stock[pick] += 1;
    // upkeep: every stock loses a share
    if (upkeep) for (let i = 0; i < kinds; i++) stock[i] *= 1 - upkeep;
    // scrutiny: a refutation falls on a lineage with probability proportional to its reliance
    if (scrutiny && r() < scrutiny) {
      let s = 0; for (let i = 0; i < kinds; i++) s += stock[i];
      if (s > 0) { let y = r() * s, j = 0; for (; j < kinds - 1; j++) { y -= stock[j]; if (y <= 0) break; } stock[j] = 0; }
    }
    // the term: a lineage ends, and its successor starts with nothing
    if (term) for (let i = 0; i < kinds; i++) if (++age[i] >= term) { age[i] = 0; stock[i] = 0; ids[i] = nextId++; }
    if (t >= burn) {
      let m = 0, s = 0;
      for (let i = 0; i < kinds; i++) { s += stock[i]; if (stock[i] > stock[m]) m = i; }
      const id = ids[m];
      if (id !== leader) { if (leader !== -1) changes++; leader = id; }
      reign.set(id, (reign.get(id) || 0) + 1);
      shareSum += s > 0 ? stock[m] / s : 0; count++;
      if (keep) led[t - burn] = id;
    }
  }
  let longest = 0, entropy = 0;
  for (const v of reign.values()) { longest = Math.max(longest, v); const p = v / count; entropy -= p * Math.log(p); }
  return { changes, longestReign: longest / count, leaderShare: shareSum / count, effectiveLeaders: Math.exp(entropy), led };
}

export const conditions = [
  ['attachment alone', {}],
  ['upkeep', { upkeep: 0.002 }],
  ['upkeep, shifting environment', { upkeep: 0.002, shift: 0.0005 }],
  ['upkeep, scrutiny', { upkeep: 0.002, scrutiny: 0.002 }],
  ['upkeep, term', { upkeep: 0.002, term: 8000 }],
  ['all four', { upkeep: 0.002, shift: 0.0005, scrutiny: 0.002, term: 8000 }],
];

export const quantile = (xs, p) => { const s = [...xs].sort((a, b) => a - b); return s[Math.min(s.length - 1, Math.floor(p * s.length))]; };

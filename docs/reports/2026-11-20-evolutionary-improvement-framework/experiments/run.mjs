// Runs the two minimal models and writes results.json, from which the figures and the tables of
// Section 7 are made:  node experiments/run.mjs
import { writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';
import { environment, growthRate, bestVariation, trackingBound, reliance, conditions, quantile, HI, LO } from './models.mjs';

const here = dirname(fileURLToPath(import.meta.url));
const round = (x, d = 4) => Number(x.toFixed(d));

// ---- E1
const TURNS = 400000, SEED = 7;
const rates = [0.002, 0.01, 0.05, 0.2, 0.5];
const grid = [];
for (let k = 0; k <= 60; k++) grid.push(10 ** (-6 + (6 + Math.log10(0.5)) * k / 60));
const curves = rates.map((q) => {
  const env = environment(q, TURNS, SEED);
  const best = bestVariation(env);
  return {
    q, none: round(growthRate(env, 0)),
    points: grid.map((mu) => [mu, round(growthRate(env, mu))]),
    best: { mu: Number(best.mu.toPrecision(3)), growth: round(best.growth) },
    boundAtBest: round(trackingBound(env, best.mu)),
  };
});
const matching = [];
for (let k = 0; k <= 12; k++) {
  const q = 10 ** (-3 + (3 + Math.log10(0.5)) * k / 12);
  const best = bestVariation(environment(q, TURNS, SEED));
  matching.push({ q: Number(q.toPrecision(3)), mu: Number(best.mu.toPrecision(3)), growth: round(best.growth) });
}

// ---- E2
const SEEDS = 25;
const rotation = conditions.map(([name, options]) => {
  const runs = [];
  for (let seed = 1; seed <= SEEDS; seed++) runs.push(reliance({ ...options, seed }));
  const stat = (key, d) => ({ median: round(quantile(runs.map((x) => x[key]), 0.5), d), low: round(quantile(runs.map((x) => x[key]), 0.25), d), high: round(quantile(runs.map((x) => x[key]), 0.75), d) });
  return { name, options, longestReign: stat('longestReign', 3), effectiveLeaders: stat('effectiveLeaders', 1), leaderShare: stat('leaderShare', 3), changes: stat('changes', 0) };
});
const upkeepSweep = [0.0005, 0.002, 0.008].map((upkeep) => {
  const runs = [];
  for (let seed = 1; seed <= SEEDS; seed++) runs.push(reliance({ upkeep, seed }));
  return { upkeep, longestReign: round(quantile(runs.map((x) => x.longestReign), 0.5), 3), effectiveLeaders: round(quantile(runs.map((x) => x.effectiveLeaders), 0.5), 1) };
});

const results = {
  note: 'Made by experiments/run.mjs from experiments/models.mjs. Minimal models; no language model is called.',
  e1: { high: HI, low: LO, turns: TURNS, seed: SEED, curves, matching },
  e2: { kinds: 20, turns: 60000, burn: 10000, seeds: SEEDS, baseline: 1, rotation, upkeepSweep },
};
writeFileSync(join(here, 'results.json'), JSON.stringify(results, null, 1) + '\n');
for (const c of curves) console.log('q', c.q, 'no variation', c.none, 'best mu', c.best.mu, 'growth', c.best.growth, 'bound', c.boundAtBest);
for (const m of matching) console.log('  q', m.q, 'mu*', m.mu);
for (const r of rotation) console.log(r.name.padEnd(30), 'longest reign', r.longestReign.median, 'effective leaders', r.effectiveLeaders.median, 'leader share', r.leaderShare.median);
for (const u of upkeepSweep) console.log('upkeep', u.upkeep, 'longest reign', u.longestReign, 'effective leaders', u.effectiveLeaders);

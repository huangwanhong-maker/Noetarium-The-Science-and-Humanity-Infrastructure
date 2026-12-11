// Checks of the energy drawings (visualization/js/energy), ADR 0223. On an account as the API's physical-computing engines answer
// one (api/cpp/science/physical_computing.hpp), abridged: energies read with their prefixes and intervals in words; the ladder from
// the wall plug to the primitive with the whole and eleven stages, a missing stage drawn as missing and never as zero, a stage
// declared zero with its reason, floors marked and the drive's reference told apart, the dominant stage and a fault marked; the
// share strip running from the core outward and summing to its width; the tornado ranked; the verdicts at the core and at the plug
// by glyph and word; utilisation and floors as curves; a run's series on logarithmic axes with only positive values, bars with
// their labels, a field signed about nought; many accounts side by side with the primitive and the whole and a verdict on what is
// declared marked; the shares of each; and no two stages that stand next to each other in the ladder sharing an ink. A system of
// devices (ADR 0224): its zones from the warmest to the coldest, every device a card in its zone with its energy in words, the
// core ringed and a fault told in words, a supply tied to what it feeds and a refrigerator's heat carried to the zone it rejects
// into; an account swept over the ambient, its attained band drawn where it is an enclosure, and a system's variables named in
// words. Called by run-tests.mjs; it imports nothing of Node's, so a page can run it too.

import { energy as E } from '../js/index.js';

const st = (stage, lo, hi, extra = {}) => ({ stage, present: true, energy: [lo, hi], mid: lo > 0 ? Math.sqrt(lo * hi) : (lo + hi) / 2, floor: null, floor_law: 'no floor known', floor_physical: true, reads: [], reason: '', below_floor: false, electrical: true, ...extra });
export const ACCOUNT = {
  profile: 'photonics.mesh', title: 'a mesh',
  stages: [
    st('encoding', 1e-11, 3e-10, { floor: [1.4e-19, 1.4e-19], floor_law: 'Shannon' }),
    st('core', 3e-14, 5e-14, { floor: [0, 0], floor_law: 'Landauer' }),
    st('readout', 3e-12, 9e-11, { floor: [6.3e-15, 6.3e-15], floor_law: 'shot noise' }),
    st('memory_io', 1.7e-11, 2.5e-10),
    st('drive', 1e-10, 1.9e-10, { floor: [9.3e-11, 9.3e-11], floor_law: 'delivered at efficiency one', floor_physical: false }),
    st('control', 1.2e-12, 1.6e-9),
    st('cooling', 0, 0, { reason: 'room temperature' }),
    { ...st('consumables', 0, 0), present: false, mid: 0 },
    st('idle', 1.2e-13, 1.4e-9, { floor: [0, 0] }),
    st('verification', 0, 0, { reason: 'nothing checks it' }),
    st('embodied', 2e-12, 4e-10, { electrical: false, below_floor: false }),
  ],
  total: [1.35e-10, 4.3e-9], total_mid: 7.6e-10, core: [3e-14, 5e-14], floor: [6.3e-15, 6.3e-15], core_share: [7e-6, 3.7e-4], overhead_factor: [2700, 1.4e5],
  dominant: 'control', robustly_dominant: false, declared_share: 0.98, missing: ['consumables'], faults: [], rule: 'none', pue: [1.1, 1.6], repetitions: [1, 1],
  tornado: [
    { key: 'idle_power', low: 3e-10, high: 1.5e-9, log_swing: 1.6, grade: 'C' },
    { key: 'dac_fom', low: 4e-10, high: 9e-10, log_swing: 0.8, grade: 'C' },
    { key: 'pue', low: 6e-10, high: 8.5e-10, log_swing: 0.35, grade: 'B' },
  ],
  parameters: [],
};
const COMPARISON = { baseline: 'digital.fp32-45nm', ratio: [0.4, 30], verdict: 'undecided', core_ratio: [1e4, 8e4], core_verdict: 'superior', standing: 'complete', substrate_missing: ['consumables'], baseline_missing: [] };
const count = (s, re) => (s.match(re) || []).length;

export function energyChecks({ assert }) {
  assert('energy: energies are read with their prefixes, an interval in words, nought as nought and nothing as a dash',
    E.joules(2.87e-21) === '2.87 zJ' && E.joules(1.5e-6) === '1.5 µJ' && E.joules(0) === '0 J' && E.joules(NaN) === '—'
    && E.joulesInterval([1e-9, 3e-6]) === '1 nJ – 3 µJ' && E.joulesInterval([2e-9, 2.0001e-9]) === '2 nJ', [E.joules(2.87e-21), E.joulesInterval([1e-9, 3e-6])].join(' | '));
  assert('energy: a midpoint is geometric where an interval is positive', Math.abs(E.mid([1e-12, 1e-6]) - 1e-9) < 1e-21 && E.mid([0, 2]) === 1);
  assert('energy: every stage has a name and an ink, and no two stages next to each other in the ladder share one',
    E.STAGES.every((s) => E.STAGE_NAMES[s] && E.STAGE_INKS[s]) && E.LADDER.every((s, i) => i === 0 || E.STAGE_INKS[s] !== E.STAGE_INKS[E.LADDER[i - 1]]) && E.LADDER.length === 11 && E.LADDER[10] === 'core');
  assert('energy: a verdict is told by a glyph and a word', E.verdict('superior').glyph === '▲' && E.verdict('inferior').word === 'inferior' && E.verdict('nonsense').word === 'not compared');

  const ladder = E.svgLadder(ACCOUNT, { chosen: 'drive' });
  assert('energy: the ladder holds the whole and eleven stages, from the plug to the primitive', count(ladder, /data-stage="/g) === 12
    && ladder.indexOf('data-stage="total"') < ladder.indexOf('data-stage="embodied"') && ladder.indexOf('data-stage="readout"') < ladder.indexOf('data-stage="core"'));
  assert('energy: a missing stage is drawn as missing, never as nought', /data-stage="consumables"[\s\S]*?e-missing[\s\S]*?missing: nothing declared/.test(ladder));
  assert('energy: a stage declared zero says why', ladder.includes('zero: room temperature') && ladder.includes('zero: nothing checks it'));
  assert('energy: floors are marked, the drive\'s reference told apart from a law', count(ladder, /class="e-floor"/g) >= 2 && count(ladder, /e-floor e-reference/g) === 1);
  assert('energy: the dominant stage is marked and the stage chosen is ringed', /data-stage="control"[\s\S]*?◆/.test(ladder) && /e-row e-chosen" data-stage="drive"|e-row[^"]*e-chosen[^"]*" data-stage="drive"/.test(ladder));
  const faulty = E.svgLadder({ ...ACCOUNT, stages: ACCOUNT.stages.map((s) => (s.stage === 'readout' ? { ...s, below_floor: true } : s)) });
  assert('energy: a stage below its floor is marked as a fault', faulty.includes('⚠ below its floor'));
  assert('energy: text in the ladder is escaped', !E.svgLadder({ ...ACCOUNT, stages: ACCOUNT.stages.map((s) => (s.stage === 'cooling' ? { ...s, reason: '<b>x</b>' } : s)) }).includes('<b>x</b>'));

  const share = E.svgShare(ACCOUNT, { width: 700 });
  const slices = [...share.matchAll(/class="e-slice[^"]*" data-stage="([a-z_]+)" x="([\d.]+)" y="\d+" width="([\d.]+)"/g)];
  const total = slices.reduce((s, m) => s + Number(m[3]), 0);
  assert('energy: the share strip runs from the core outward and fills its width', slices[0]?.[1] === 'core' && Math.abs(total - 700) < 0.05 && !slices.some((m) => m[1] === 'consumables'), `${slices.map((m) => m[1]).join(',')} ${total}`);
  assert('energy: the share strip says the primitive\'s share and the overheads\' factor', share.includes('7.0e-4 % – 0.037 %') && share.includes('2700 – 1.4e5'), share.slice(0, 400));

  const tornado = E.svgTornado(ACCOUNT, { most: 2 });
  assert('energy: the tornado holds the parameters that move the whole most, at most as many as asked', count(tornado, /data-key="/g) === 2 && tornado.indexOf('idle_power') < tornado.indexOf('dac_fom'));
  const verdicts = E.svgVerdicts(COMPARISON);
  assert('energy: the verdicts at the core and at the plug are told by glyph and word', verdicts.includes('▲ superior') && verdicts.includes('◇ undecided') && verdicts.indexOf('at the core alone') < verdicts.indexOf('at the wall plug'));
  assert('energy: one is marked on the axis of ratios', verdicts.includes('e-grid e-one'));
  const util = E.svgUtilisation([[0.01, 1e-7], [0.1, 1e-8], [1, 2e-9]], [[0.01, 5e-8], [1, 1e-9]]);
  assert('energy: the energy over the utilisation is drawn for the substrate and the baseline', count(util, /<path class="e-curve/g) === 2 && util.includes('e-baseline'));
  const floors = E.svgFloors({ temperature: 300, by_bits: Array.from({ length: 16 }, (_, i) => ({ bits: i + 1, adc: 8 * 4.14e-21 * 1.5 * 4 ** (i + 1), shot: 1.28e-19 * 1.5 * 4 ** (i + 1), shannon: (i + 1) * 2.87e-21 })) });
  assert('energy: the floors are three curves by the bits a reading resolves', count(floors, /<path class="e-curve"/g) === 3 && floors.includes('300 K'));

  const logs = E.svgSeries({ id: 's', title: 'error by size', x: [1, 10, 100, 1000], ys: [[0.5, 0.05, 0, 5e-4], [1, 0.1, 0.01, 0.001]], names: ['loop', 'twin'], kind: 'line', log_x: true, log_y: true, x_label: 'size', y_label: 'error' });
  assert('energy: a series on logarithmic axes drops what is not positive and names its curves', count(logs, /<path class="e-curve"/g) === 2 && count(logs.match(/<path class="e-curve" d="([^"]+)"/)[1], /[ML]/g) === 3 && logs.includes('twin'));
  const bars = E.svgSeries({ id: 'b', title: 'held-out error', x: [0, 1, 2], ys: [[0.4, 0.33, 0.34]], names: ['NRMSE'], kind: 'bars', x_label: 'loop · twin · delay line' });
  assert('energy: bars carry their values and labels', count(bars, /class="e-bar"/g) === 3 && bars.includes('>twin<') && bars.includes('>0.33<'));
  const field = E.svgField({ id: 'f', title: 'phase', unit: 'rad', rows: 2, cols: 2, values: [-1, 0.5, 0, 0.25], palette: 'diverging' });
  assert('energy: a signed field is scaled symmetrically about nought', field.includes('>1 rad<') && field.includes('>-1 rad<') && count(field, /<rect x=/g) >= 4);

  const items = [
    { name: 'a mesh', account: ACCOUNT, comparison: COMPARISON },
    { name: 'a loop', account: { ...ACCOUNT, total: [3e-6, 8e-5], core: [5e-8, 8e-8] }, comparison: { ...COMPARISON, verdict: 'superior', standing: 'on what is declared' } },
  ];
  const side = E.svgAccounts(items);
  assert('energy: accounts side by side show the primitive and the whole of each, with both verdicts', count(side, /class="e-row/g) === 2 && count(side, /e-core-mark/g) === 2 && count(side, /class="e-whole"/g) === 2 && side.includes('▲ superior'));
  assert('energy: a verdict that holds only on what is declared is marked', count(side, /†/g) === 1);
  const shares = E.svgShares(items);
  assert('energy: the shares of each account are drawn with a legend of every stage', count(shares, /data-index="/g) === 2 && E.STAGES.every((s) => shares.includes(E.STAGE_NAMES[s].replace('&', '&amp;'))));
  assert('energy: nothing is drawn from nothing', E.svgLadder(null) === '' && E.svgAccounts([]) === '' && E.svgSeries(null) === '' && E.svgField({}) === ''
    && E.svgSystem(null) === '' && E.svgSweep({ points: [] }) === '');

  const dev = (id, kind, stage, zone, total, extra = {}) => ({ id, kind, title: '', preset: '', zone, fed_by: '', role: '', cools: '', rejects_to: '', stage, present: true, total, fault: '', ...extra });
  const SYSTEM = {
    ...ACCOUNT, system: 'cryo',
    zones: [{ id: 'cold', title: 'the cold stage', temperature: [4, 4], heat: [1e-6, 1e-6], cooled_by: 'fridge', follows_ambient: false },
      { id: 'room', title: 'the room', temperature: [280, 320], heat: [8e-4, 9e-4], cooled_by: '', follows_ambient: true }],
    devices: [dev('core', 'core', 'core', 'cold', [1.5e-6, 1.5e-6]), dev('fridge', 'refrigerator', 'cooling', 'room', [1e-3, 1.2e-3], { cools: 'cold', rejects_to: 'room' }),
      dev('psu', 'supply', 'idle', 'room', [3e-4, 9e-4]), dev('ctrl', 'controller', 'control', 'room', [1.9e-4, 1.9e-4], { fed_by: 'psu' }),
      dev('adc', 'converter', 'readout', 'room', [0, 0], { role: 'output', fault: 'samples faster than its rate <allows>' })],
  };
  const sys = E.svgSystem(SYSTEM, { chosen: 'ctrl' });
  assert('energy: a system\'s zones run from the warmest to the coldest, every device a card in its zone',
    sys.indexOf('data-zone="room"') < sys.indexOf('data-zone="cold"') && count(sys, /data-device="/g) === 6 && /data-zone="cold"[\s\S]*data-device="core"/.test(sys), sys.slice(0, 300));
  assert('energy: each card says its energy in words, the core ringed and the device chosen marked', sys.includes('1.5 µJ') && sys.includes('e-core-card') && /e-chosen" data-device="ctrl"|e-chosen[^"]*" data-device="ctrl"/.test(sys));
  assert('energy: a fault is told by a glyph and a word, and escaped', sys.includes('✗ samples faster') && !sys.includes('<allows>'));
  assert('energy: a supply is tied to what it feeds, and a refrigerator lifts heat from the zone it cools', sys.includes('data-feeds="psu→ctrl"') && sys.includes('heat lifted by fridge') && sys.includes('cold → room'));
  const pt = (value, lo, hi, exact, inner) => ({ value, total: [lo, hi], inner: inner || [lo, hi], mid: Math.sqrt(lo * hi), exact, stages: { cooling: lo * 0.8, idle: lo * 0.1, core: 1e-9, encoding: 0 } });
  const sweep = E.svgSweep({ variable: 'environment.ambient_temperature', points: [pt(260, 1e-3, 2e-3, true), pt(300, 1.2e-3, 2.4e-3, false, [1.3e-3, 2.2e-3]), pt(340, 1.4e-3, 2.8e-3, true)] }, { unit: 'K' });
  assert('energy: an account swept over the ambient is a band and the whole at the midpoints, its largest stages named',
    sweep.includes('as the ambient temperature is held at each value') && count(sweep, /class="e-band/g) === 2 && sweep.includes('e-attained') && sweep.includes('the whole') && sweep.includes('cooling') && !sweep.includes('>encoding'), sweep.slice(0, 400));
  assert('energy: where the account is an enclosure the drawing says so', sweep.includes('an enclosure'));
  assert('energy: a system\'s variables are named in words', E.variableName('device.laser.wall_plug') === 'laser: wall plug' && E.variableName('zone.cold.temperature') === 'the temperature of cold'
    && E.svgTornado({ ...ACCOUNT, tornado: [{ key: 'device.ctrl.power', low: 1e-9, high: 2e-9, log_swing: 0.3, grade: 'C' }] }).includes('ctrl: power'));
}

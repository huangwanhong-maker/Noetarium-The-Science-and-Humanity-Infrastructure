// Makes the paper's fifteen figures as SVG:  node figures/make.mjs   (then node figures/render.mjs)
//   node figures/make.mjs 3 7      makes figures 3 and 7 only
//
// Every figure is drawn here at print size (see lib.mjs), and numbered in the order in which the paper
// shows it. Figures 13 and 14 are computed from experiments/results.json and the models; Figures 9, 10
// and 11 from the laws stated in their captions.
// manifest.json records each figure with the SHA-256 of its SVG.

import { readFileSync, writeFileSync } from 'node:fs';
import { createHash } from 'node:crypto';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';
import { W, C, frame, T, R, B, A, line, sup, sub, panel, DOT, DASH } from './lib.mjs';
import { reliance, conditions } from '../experiments/models.mjs';

const here = dirname(fileURLToPath(import.meta.url));
const results = JSON.parse(readFileSync(join(here, '..', 'experiments', 'results.json'), 'utf8'));
const small = { size: 11.5 };
const mute = { size: 11.5, fill: C.mute };

// ---------------------------------------------------------------------------------------------
// 1. Closed recursion, and recursion through an environment.
function closedAndOpen() {
  const H = 292, o = [];
  o.push(panel(8, 20, 'a'));
  o.push(B(44, 70, 128, 40, 'agent'));
  o.push(A('M92,70 C92,40 124,40 124,68'));
  o.push(T(108, 34, 'self-modification', { size: 12 }));
  o.push(B(44, 190, 128, 48, 'evaluator', { sub: 'utility U, fixed' }));
  o.push(A('M84,110 V188')); o.push(T(78, 153, 'candidate', { size: 12, anchor: 'end' }));
  o.push(A('M132,190 V112')); o.push(T(138, 153, 'score', { size: 12, anchor: 'start' }));

  o.push(panel(244, 20, 'b'));
  o.push(R(262, 34, 256, 244, { rx: 18, dash: DASH, stroke: C.lilac, fill: '#FCFAFE', sw: 1.1 }));
  o.push(T(274, 52, 'membrane', { ...mute, anchor: 'start' }));
  o.push(B(322, 92, 136, 40, 'lineages', { rx: 20, stroke: C.orchid, fill: C.tOrchid }));
  o.push(B(322, 212, 136, 40, 'infrastructure', { rx: 20, stroke: C.orchid, fill: C.tOrchid }));
  o.push(A('M390,134 V210', 'orchid', { start: true }));
  o.push(T(398, 176, 'production, use', { size: 12, anchor: 'start' }));
  o.push(A('M372,92 C372,64 408,64 408,90', 'orchid'));
  o.push(T(390, 60, 'variation', { size: 12 }));
  o.push(R(596, 104, 112, 116, { rx: 8, fill: C.tMoss, stroke: C.moss, dash: DASH, sw: 1.1 }));
  o.push(T(652, 142, 'environment', { weight: 600 }));
  o.push(T(652, 164, 'state ε', { size: 12 }));
  o.push(T(652, 184, 'partly observed', { size: 12 }));
  o.push(A('M596,120 H521', 'moss')); o.push(T(558, 114, 'demand', { size: 12 }));
  o.push(A('M596,152 H521', 'moss')); o.push(T(558, 146, 'records', { size: 12 }));
  o.push(A('M519,200 H594', 'moss')); o.push(T(557, 194, 'harvest', { size: 12 }));
  o.push(A('M632,104 C632,76 672,76 672,102', 'moss'));
  o.push(T(652, 68, 'exogenous change', { size: 12 }));
  return frame(W, H, 'Closed recursion and recursion through an environment', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 2. Evaluation as an office, and evaluation as an interaction.
function officeAndInteraction() {
  const H = 332, o = [];
  o.push(panel(8, 20, 'a'));
  const rows = [['person', 34], ['judge', 104], ['proposers', 174], ['infrastructure', 244]];
  for (const [name, y] of rows) o.push(B(36, y, 116, 34, name));
  ['revision', 'score', 'change'].forEach((lab, k) => {
    const y = rows[k][1];
    o.push(A(`M94,${y + 34} V${y + 68}`));
    o.push(T(101, y + 55, lab, { size: 12, anchor: 'start' }));
  });
  o.push(A('M152,121 C202,121 202,261 154,261'));
  o.push(T(204, 191, 'admission', { size: 12, rotate: -90 }));

  o.push(panel(232, 20, 'b'));
  o.push(R(248, 30, 320, 276, { rx: 18, dash: DASH, stroke: C.lilac, fill: '#FCFAFE', sw: 1.1 }));
  o.push(T(260, 48, 'membrane', { ...mute, anchor: 'start' }));
  const pill = { rx: 18, stroke: C.orchid, fill: C.tOrchid };
  o.push(B(264, 66, 104, 36, 'artefacts', pill));
  o.push(B(448, 66, 104, 36, 'lineages', pill));
  o.push(B(356, 152, 104, 36, 'norms', pill));
  o.push(A('M370,84 H446', 'orchid', { start: true }));
  o.push(T(408, 60, 'production, use', { size: 12 }));
  o.push(A('M486,104 L438,150', 'orchid', { start: true }));
  o.push(T(476, 124, 'enactment,', { ...small, anchor: 'start' }));
  o.push(T(476, 138, 'disposition', { ...small, anchor: 'start' }));
  o.push(A('M330,104 L378,150', 'orchid', { start: true }));
  o.push(T(340, 124, 'terms,', { ...small, anchor: 'end' }));
  o.push(T(340, 138, 'cases', { ...small, anchor: 'end' }));
  o.push(R(264, 212, 288, 68, { fill: C.tSand, stroke: C.sand }));
  o.push(T(408, 233, 'ground', { weight: 600 }));
  o.push(T(408, 251, 'conservation, record of facts,', small));
  o.push(T(408, 266, 'escrow, anonymity, confinement', small));
  o.push(R(618, 98, 96, 86, { rx: 8, fill: C.tMoss, stroke: C.moss, dash: DASH, sw: 1.1 }));
  o.push(T(666, 145, 'environment', { size: 12.5, weight: 600 }));
  o.push(A('M618,112 H571', 'moss')); o.push(T(594, 106, 'energy', small));
  o.push(A('M618,140 H571', 'moss')); o.push(T(594, 134, 'signals', small));
  o.push(A('M569,170 H616', 'moss')); o.push(T(593, 164, 'harvest', small));
  o.push(A('M408,280 V322', 'mute'));
  o.push(T(415, 318, 'dissipation', { ...small, anchor: 'start' }));
  return frame(W, H, 'Evaluation as an office and evaluation as an interaction', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 3. The ground and the lineage.
function groundAndLineage() {
  const H = 334, o = [];
  o.push(R(12, 12, 250, 310, { fill: C.tSand, stroke: C.sand, rx: 4 }));
  o.push(T(137, 35, 'ground', { size: 14, weight: 600 }));
  const prim = [
    ['run', 'a turn, metered'], ['write', 'content, append-only'], ['carry', 'a lineage’s world'],
    ['fact', 'a check on a tree'], ['transfer', 'energy, conserved'], ['escrow', 'on a decidable condition'],
    ['divide', 'a new lineage, bounded'],
  ];
  prim.forEach(([verb, gloss], k) => {
    const y = 50 + k * 38;
    o.push(B(26, y, 72, 26, verb));
    o.push(T(106, y + 17.5, gloss, { size: 12, anchor: 'start', fill: C.ink2 }));
  });
  o.push(A('M264,128 H316')); o.push(T(290, 122, 'energy', small));
  o.push(A('M264,162 H316')); o.push(T(290, 156, 'facts', small));
  o.push(A('M316,200 H264')); o.push(T(290, 194, 'acts', small));

  o.push(R(318, 12, 390, 310, { fill: C.tOrchid, stroke: C.orchid, rx: 14 }));
  o.push(T(513, 35, 'lineage', { size: 14, weight: 600 }));
  o.push(R(350, 48, 256, 262));
  o.push(T(360, 65, 'genome', { ...mute, anchor: 'start' }));
  const organs = [['perception', 'foraging', 'craft'], ['immunity', 'challenge', 'exchange'], ['values', 'metabolism', 'life history']];
  organs.forEach((row, r) => row.forEach((name, c) => o.push(B(358 + c * 82, 76 + r * 46, 76, 38, name, { size: 11.5 }))));
  o.push(R(358, 222, 240, 74, { fill: C.tRose, stroke: C.orchid, sw: 1.2 }));
  o.push(T(478, 245, 'reproduction', { weight: 600 }));
  o.push(T(478, 264, 'copy, variation,', small));
  o.push(T(478, 279, 'recombination, proof', small));
  o.push(A('M358,259 H338 V58 H348', 'orchid', { w: 1.2 }));
  o.push(T(331, 158, 'genome ↦ genome′', { size: 11.5, rotate: -90 }));
  ['memory', 'world', 'energy'].forEach((name, k) => o.push(B(616, 76 + k * 46, 82, 38, name, { size: 12 })));
  o.push(B(616, 232, 82, 54, 'offspring', { size: 12, dash: DASH, stroke: C.orchid }));
  o.push(A('M598,259 H614', 'orchid', { w: 1.2 }));
  o.push(T(657, 304, 'divide', { size: 12 }));
  return frame(W, H, 'The ground and the lineage', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 4. Reproduction as an organ: description, copy and interpretation; the bottleneck.
function reproduction() {
  const H = 322, o = [];
  const machine = (x, name, p) => {
    o.push(T(x, 44, name, { ...mute, anchor: 'start' }));
    o.push(R(x, 50, 300, 96));
    [['A', 'constructor', 'craft'], ['B', 'copier', 'reproduction'], ['C', 'controller', 'life history']].forEach(([l, role, organ], k) => {
      const cx = x + 12 + k * 96, hot = l === 'B';
      o.push(R(cx, 60, 84, 50, { fill: hot ? C.tRose : C.white, stroke: hot ? C.orchid : C.line, sw: hot ? 1.2 : 1 }));
      o.push(T(cx + 42, 80, l + p, { weight: 600 }));
      o.push(T(cx + 42, 97, role, small));
      o.push(T(cx + 42, 132, organ, mute));
    });
    o.push(R(x, 182, 300, 34, { fill: C.tLilac, stroke: C.lilac }));
    o.push(T(x + 150, 204, `φ${p}(A${p} + B${p} + C${p})`));
    o.push(T(x + 150, 234, 'description (genome)', mute));
  };
  machine(14, 'parent', '');
  machine(406, 'offspring', '′');
  o.push(line(360, 36, 360, 162, { dash: DASH }));
  o.push(line(360, 222, 360, 276, { dash: DASH }));
  o.push(T(360, 292, 'division', { size: 12 }));
  o.push(A('M314,199 H404', 'lilac', { w: 1.3 }));
  o.push(T(360, 177, 'copy by B,', small));
  o.push(T(360, 191, 'variation ε', small));
  o.push(A('M68,60 V28 H556 V48'));
  o.push(T(200, 22, 'provision by A', small));
  o.push(A('M164,182 V148', 'sand', { dash: DOT, w: 1.3 }));
  o.push(A('M556,182 V148', 'sand', { dash: DOT, w: 1.3 }));
  o.push(T(172, 170, 'interpretation', { ...mute, anchor: 'start' }));
  o.push(T(564, 170, 'interpretation', { ...mute, anchor: 'start' }));
  o.push(T(164, 262, 'not transmitted: memory, reliance, contracts', small));
  o.push(T(556, 262, 'transmitted: φ′, testament, endowment', small));
  o.push(T(360, 314, 'φ′ = φ + ε ⟹ B′ ≠ B'));
  return frame(W, H, 'Reproduction as an organ of the individual', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 5. Energy flows and is dissipated; knowledge is kept and returns.
function energyAndKnowledge() {
  const H = 392, o = [];
  o.push(R(96, 16, 610, 30, { fill: C.tLilac, stroke: C.lilac }));
  o.push(T(401, 36, 'record: content store, append-only', { size: 12.5 }));
  o.push(line(96, 362, 706, 362, { w: 1 }));
  o.push(T(704, 379, 'dissipation', { size: 12, anchor: 'end' }));
  o.push(`  <circle cx="36" cy="190" r="24" fill="${C.tRose}" stroke="${C.rose}" stroke-width="1.1"/>`);
  o.push(T(36, 194, 'source', { size: 12 }));
  o.push(B(116, 173, 76, 34, 'needs'));
  o.push(B(244, 173, 96, 34, 'producers'));
  o.push(B(392, 98, 90, 34, 'carriers'));
  o.push(B(468, 262, 104, 34, 'challengers'));
  o.push(B(596, 173, 110, 34, 'decomposers'));
  for (const [x, y] of [[290, 207], [424, 132], [520, 296], [668, 207]]) o.push(A(`M${x},${y} V360`, 'mute', { w: 0.9 }));
  o.push(T(660, 330, 'upkeep, metabolism', { ...small, anchor: 'end' }));
  const E = (d, w = 1.4) => o.push(A(d, 'rose', { w }));
  E('M60,190 H114'); o.push(T(88, 183, 'demand', small));
  E('M192,190 H242'); o.push(T(217, 183, 'bounty', small));
  E('M392,115 C356,118 338,140 322,171'); o.push(T(366, 153, 'premium', { ...small, anchor: 'start' }));
  E('M316,207 C350,252 404,274 466,279'); o.push(T(350, 268, 'stake', { ...small, anchor: 'end' }));
  E('M482,112 C540,116 584,140 612,171'); o.push(T(572, 100, 'premium', small));
  E('M36,214 C50,300 210,300 262,209', 1.2); o.push(T(140, 294, 'seed', small));
  const K = (d) => o.push(A(d, 'lilac', { w: 1.3, dash: DOT }));
  K('M256,46 V171'); o.push(T(250, 112, 'reading', { ...small, anchor: 'end' }));
  K('M284,171 V48'); o.push(T(290, 104, 'artefact,', { ...small, anchor: 'start' })); o.push(T(290, 118, 'claim', { ...small, anchor: 'start' }));
  K('M437,96 V48'); o.push(T(443, 76, 'adoption', { ...small, anchor: 'start' }));
  K('M530,260 V48'); o.push(T(536, 196, 'counter-', { ...small, anchor: 'start' })); o.push(T(536, 210, 'example', { ...small, anchor: 'start' }));
  K('M632,171 V48'); o.push(T(638, 92, 'lesson', { ...small, anchor: 'start' }));
  K('M692,48 V171'); o.push(T(686, 134, 'remains', { ...small, anchor: 'end' }));
  o.push(A('M16,332 H50', 'rose', { w: 1.4 })); o.push(T(56, 336, 'energy', { ...small, anchor: 'start' }));
  o.push(A('M16,352 H50', 'lilac', { w: 1.3, dash: DOT })); o.push(T(56, 356, 'knowledge', { ...small, anchor: 'start' }));
  return frame(W, H, 'Flows of energy and cycles of knowledge', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 7. The evidential chain between the environment and the garden, and the two recursions.
function environment() {
  const H = 492, o = [];
  // the bedrock, from which what is harvested is used outside and the instruments of the chain are taken
  o.push(B(420, 10, 110, 32, 'bedrock', { fill: C.tSand, stroke: C.sand }));
  o.push(A('M624,62 V26 H532', 'moss', { w: 1.3 }));
  o.push(T(631, 47, 'harvest', { ...small, anchor: 'start' }));
  o.push(A('M420,20 H71 V58', 'moss', { w: 1.3 }));
  o.push(T(250, 14, 'use', small));
  o.push(A('M420,32 H236 V110', 'sand', { w: 1.3 }));
  o.push(T(328, 46, 'instruments', small));

  // the environment: its dynamics, the phenomena they make observable, and its components
  o.push(R(12, 60, 118, 420, { rx: 12, fill: C.tMoss, stroke: C.moss, dash: DASH, sw: 1.1 }));
  o.push(T(71, 82, 'environment', { weight: 600 }));
  o.push(B(24, 92, 94, 38, 'dynamics', { sub: 'state ε', stroke: C.moss, dash: DASH }));
  o.push(A('M71,130 V142', 'moss'));
  o.push(B(24, 144, 94, 34, 'phenomena', { stroke: C.moss }));
  ['problems', 'goals', 'values, policy', 'economy', 'knowledge', 'use'].forEach((name, k) =>
    o.push(B(24, 204 + k * 34, 94, 26, name, { size: 11.5, stroke: C.moss })));

  // the witnesses and the five stages of the chain, each open to people
  o.push(R(148, 112, 176, 258, { rx: 10, fill: '#FDFBF7', stroke: C.sand, dash: DASH, sw: 1.1 }));
  o.push(T(160, 132, 'witnesses', { size: 12.5, weight: 600, anchor: 'start' }));
  o.push(R(288, 146, 22, 206, { fill: '#EEF3F9', stroke: C.blue }));
  o.push(T(303, 249, 'people', { size: 12, rotate: -90 }));
  ['collection', 'estimation', 'representation', 'interpretation', 'presentation'].forEach((name, k) => {
    const y = 146 + k * 44;
    o.push(B(160, y, 112, 30, name, { size: 12, fill: C.tSand, stroke: C.sand }));
    o.push(A(`M288,${y + 15} H275`, 'blue'));
    if (k < 4) o.push(A(`M216,${y + 30} V${y + 42}`));
  });
  o.push(A('M118,161 H158', 'moss', { w: 1.3 }));

  // the sources, which post needs with energy
  o.push(B(160, 432, 112, 40, 'sources', { sub: 'demand', fill: C.tSand, stroke: C.sand }));
  o.push(A('M130,452 H158', 'moss', { w: 1.3 }));

  // the garden within its membrane
  o.push(R(350, 62, 358, 418, { rx: 18, dash: DASH, stroke: C.lilac, fill: '#FCFAFE', sw: 1.1 }));
  o.push(T(362, 81, 'membrane', { ...mute, anchor: 'start' }));
  o.push(B(374, 226, 78, 28, 'feeds'));
  o.push(B(374, 254, 78, 28, 'references'));
  o.push(B(374, 438, 78, 28, 'needs'));
  o.push(A('M216,352 V394 H337 V254 H372', 'lilac', { w: 1.3, dash: DOT }));
  o.push(T(277, 388, 'records', small));
  o.push(A('M272,452 H372', 'rose', { w: 1.4 }));
  o.push(T(322, 446, 'energy', small));
  ['ℓ₁', 'ℓ₂', 'ℓ₃'].forEach((name, k) => {
    const y = 84 + k * 122;
    o.push(R(548, y, 150, 112, { rx: 4, stroke: C.orchid, fill: C.tOrchid }));
    o.push(T(560, y + 60, name, { weight: 600, anchor: 'start' }));
    ['perception', 'reconstruction', 'acts'].forEach((organ, j) => {
      o.push(B(590, y + 8 + j * 36, 100, 24, organ, { size: 11.5 }));
      if (j < 2) o.push(A(`M640,${y + 32 + j * 36} V${y + 43 + j * 36}`));
    });
  });
  o.push(A('M452,234 C510,234 520,104 588,104', 'lilac', { w: 1.3, dash: DOT }));
  o.push(A('M452,240 C500,240 540,226 588,226', 'lilac', { w: 1.3, dash: DOT }));
  o.push(A('M452,246 C510,246 520,348 588,348', 'lilac', { w: 1.3, dash: DOT }));
  o.push(A('M452,452 C512,452 532,420 588,420', 'rose', { w: 1.1 }));
  return frame(W, H, 'The evidential chain and the two recursions', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 7. The life of a need, as a sequence of acts.
function lifeOfANeed() {
  const H = 440, o = [];
  const lanes = ['source', 'producer', 'ground', 'challenger', 'carrier', 'steward'];
  const X = (k) => 62 + k * 119.2;
  lanes.forEach((name, k) => {
    const g = name === 'ground';
    o.push(line(X(k), 42, X(k), H - 10, { dash: '2 3', stroke: C.soft }));
    o.push(B(X(k) - 46, 12, 92, 28, name, { size: 12.5, fill: g ? C.tSand : C.white, stroke: g ? C.sand : C.line }));
  });
  const msg = (n, from, to, y, label, color = 'ink', dash = '') => {
    const a = X(from), b = X(to), dir = b > a ? 1 : -1;
    o.push(A(`M${a + 3 * dir},${y} H${b - 3 * dir}`, color, { w: color === 'rose' ? 1.4 : 1.1, dash }));
    o.push(T((a + b) / 2, y - 6, `${n} ${label}`, { ...small, halo: C.white }));
  };
  msg(1, 0, 2, 72, 'need, bounty', 'rose');
  msg(2, 1, 2, 106, 'artefact', 'lilac', DOT);
  msg(3, 1, 2, 140, 'claim, stake');
  o.push(B(X(2) - 24, 160, 48, 22, 'fact', { size: 11.5, fill: C.tSand, stroke: C.sand }));
  o.push(T(X(2) - 32, 175, '4', { ...small, anchor: 'end' }));
  msg(5, 3, 2, 214, 'counterexample');
  msg(6, 2, 3, 248, 'verdict', 'sand');
  msg(7, 2, 1, 282, 'bounty', 'rose');
  msg(8, 4, 2, 316, 'carrying, premium');
  msg(9, 2, 1, 350, 'premium', 'rose');
  msg(10, 2, 5, 384, 'record', 'lilac', DOT);
  msg(11, 5, 1, 418, 'payment on harvest', 'rose');
  return frame(W, H, 'The life of a need as a sequence of acts', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 8. A flow of pairwise advantages split into a gradient and a cyclic part.
function decomposition() {
  const H = 246, o = [];
  const nodes = { 1: [24, 92], 2: [100, 24], 3: [100, 160], 4: [176, 92] };
  const panels = [
    { x: 34, title: 'a', norm: '‖a‖² = 14', edges: [[1, 2, 2], [2, 3, 2], [1, 3, 1], [2, 4, 2], [3, 4, 1]], color: 'ink' },
    { x: 268, title: 'dφ', norm: '‖dφ‖² = 11', edges: [[1, 2, 1], [2, 3, 1], [1, 3, 2], [2, 4, 2], [3, 4, 1]], color: 'lilac', phi: { 1: 0, 2: 1, 3: 2, 4: 3 } },
    { x: 502, title: 'r', norm: '‖r‖² = 3', edges: [[1, 2, 1], [2, 3, 1], [3, 1, 1]], faint: [[2, 4], [3, 4]], color: 'rose' },
  ];
  const col = { ink: C.line, lilac: C.lilac, rose: C.rose };
  for (const p of panels) {
    const P = (n) => [nodes[n][0] + p.x, nodes[n][1] + 36];
    for (const [a, b] of p.faint || []) { const [x1, y1] = P(a), [x2, y2] = P(b); o.push(line(x1, y1, x2, y2, { stroke: C.soft, dash: '3 3' })); }
    for (const [a, b, v] of p.edges) {
      const [x1, y1] = P(a), [x2, y2] = P(b), L = Math.hypot(x2 - x1, y2 - y1), ux = (x2 - x1) / L, uy = (y2 - y1) / L, r = 15;
      o.push(A(`M${(x1 + ux * r).toFixed(1)},${(y1 + uy * r).toFixed(1)} L${(x2 - ux * (r + 2)).toFixed(1)},${(y2 - uy * (r + 2)).toFixed(1)}`, p.color, { w: 1 + 0.9 * (v - 1) }));
      o.push(T(((x1 + x2) / 2 - uy * 12).toFixed(1), ((y1 + y2) / 2 + ux * 12 + 4).toFixed(1), String(v), { size: 11.5 }));
    }
    for (const n of [1, 2, 3, 4]) {
      const [x, y] = P(n);
      o.push(`  <circle cx="${x}" cy="${y}" r="13" fill="${C.white}" stroke="${col[p.color]}" stroke-width="1.1"/>`);
      o.push(T(x, y + 4.4, p.phi ? `${p.phi[n]}` : `${n}`));
    }
    o.push(T(p.x + 100, 22, p.title, { size: 14, weight: 600, italic: true }));
    o.push(T(p.x + 100, 236, p.norm, { size: 12 }));
  }
  o.push(T(251, 134, '=', { size: 16 }));
  o.push(T(485, 134, '+', { size: 16 }));
  return frame(W, H, 'A flow of pairwise advantages as a gradient part and a cyclic part', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 9. Rank indexed by the environment; growth in a changing one, with and without a signal.
function signal() {
  const H = 286, o = [];
  o.push(panel(8, 20, 'a'));
  const x0 = 54, y0 = 236, cw = 200, ch = 190;
  o.push(A(`M${x0},${y0} H${x0 + cw + 10}`, 'mute', { w: 0.9 }));
  o.push(A(`M${x0},${y0} V${y0 - ch - 10}`, 'mute', { w: 0.9 }));
  o.push(T(x0 + cw / 2, y0 + 30, 'state of the environment ε', { size: 12 }));
  o.push(T(22, y0 - ch / 2, 'rate of growth', { size: 12, rotate: -90 }));
  const norms = [[0.86, 0.14, C.lilac, 'type 1', ''], [0.12, 0.90, C.rose, 'type 2', '7 3'], [0.56, 0.60, C.moss, 'type 3', '2 2.5']];
  for (const [l, r, color, name, dash] of norms) {
    o.push(line(x0, y0 - l * ch, x0 + cw, y0 - r * ch, { stroke: color, w: 1.7, dash }));
    o.push(T(x0 + cw + 8, y0 - r * ch + 4, name, { ...small, anchor: 'start' }));
  }

  o.push(panel(356, 20, 'b'));
  const bx = 408, by = 236, bw = 190, bh = 190, turns = 60, lo = -12, hi = 26;
  const X = (t) => bx + (t / turns) * bw, Y = (v) => by - ((v - lo) / (hi - lo)) * bh;
  o.push(A(`M${bx},${by} H${bx + bw + 10}`, 'mute', { w: 0.9 }));
  o.push(A(`M${bx},${by} V${by - bh - 10}`, 'mute', { w: 0.9 }));
  o.push(T(bx + bw / 2, by + 30, 'turns', { size: 12 }));
  o.push(T(372, by - bh / 2, 'logarithm of size', { size: 12, rotate: -90 }));
  for (const t of [0, 20, 40, 60]) { o.push(line(X(t), by, X(t), by + 4)); o.push(T(X(t), by + 15, String(t), { size: 11 })); }
  for (const v of [-10, 0, 10, 20]) { o.push(line(bx - 4, Y(v), bx, Y(v))); o.push(T(bx - 7, Y(v) + 4, String(v).replace('-', '−'), { size: 11, anchor: 'end' })); }
  o.push(line(bx, Y(0), bx + bw, Y(0), { stroke: C.soft, dash: '3 3' }));
  // a fixed sequence in which each state occurs 30 times and the signal is right 48 times
  let seed = 139; const rnd = () => (seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0) / 4294967296;
  const hiPay = 2.0, loPay = 0.4, acc = 0.8, b = 0.95, paths = { s1: [0], s2: [0], mix: [0], cue: [0] };
  for (let t = 0; t < turns; t++) {
    const env = rnd() < 0.5 ? 1 : 2, right = rnd() < acc;
    paths.s1.push(paths.s1[t] + Math.log(env === 1 ? hiPay : loPay));
    paths.s2.push(paths.s2[t] + Math.log(env === 2 ? hiPay : loPay));
    paths.mix.push(paths.mix[t] + Math.log(0.5 * hiPay + 0.5 * loPay));
    paths.cue.push(paths.cue[t] + Math.log(right ? b * hiPay + (1 - b) * loPay : b * loPay + (1 - b) * hiPay));
  }
  const draw = (arr, color, w, dash = '') => o.push(`  <polyline points="${arr.map((v, t) => `${X(t).toFixed(1)},${Y(v).toFixed(1)}`).join(' ')}" fill="none" stroke="${color}" stroke-width="${w}"${dash ? ` stroke-dasharray="${dash}"` : ''}/>`);
  draw(paths.s1, C.lilac, 1.3); draw(paths.s2, C.rose, 1.3, '7 3'); draw(paths.mix, C.moss, 1.8); draw(paths.cue, C.ink, 1.8);
  const lab = (arr, name, dy = 4) => o.push(T(bx + bw + 8, Y(arr[turns]) + dy, name, { ...small, anchor: 'start' }));
  lab(paths.cue, 'mixture, signal'); lab(paths.mix, 'mixture'); lab(paths.s1, 'type 1 alone', -2); lab(paths.s2, 'type 2 alone', 12);
  return frame(W, H, 'Rank indexed by the environment, and the worth of a signal', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 10. Growth against the rate of variation, and the best rate against the rate of change.
function variationAndChange() {
  const H = 300, o = [];
  const tones = [C.lilac, C.orchid, C.rose, C.moss, C.ink], dashes = ['', '8 3', '2.2 2.6', '9 3 2 3', ''];
  o.push(panel(8, 20, 'a'));
  const ax = 58, x0 = 106, y0 = 244, cw = 278, ch = 204, lo = -6, hi = Math.log10(0.5), gmin = -0.2, gmax = 0.75;
  const X = (mu) => x0 + ((Math.log10(mu) - lo) / (hi - lo)) * cw, Y = (g) => y0 - ((g - gmin) / (gmax - gmin)) * ch;
  o.push(A(`M${x0},${y0} H${x0 + cw + 10}`, 'mute', { w: 0.9 }));
  o.push(A(`M${ax},${y0} V${y0 - ch - 10}`, 'mute', { w: 0.9 }));
  o.push(line(ax, y0, ax + 30, y0));
  o.push(T(x0 + cw / 2, y0 + 36, 'rate of variation μ', { size: 12 }));
  o.push(T(18, y0 - ch / 2, 'rate of growth', { size: 12, rotate: -90 }));
  for (const e of [-6, -5, -4, -3, -2, -1]) { o.push(line(X(10 ** e), y0, X(10 ** e), y0 + 4)); o.push(T(X(10 ** e), y0 + 16, sup('10', `−${-e}`), { size: 11 })); }
  o.push(T(ax + 22, y0 + 16, '0', { size: 11 }));
  o.push(line(ax + 22, y0, ax + 22, y0 + 4));
  for (const g of [0, 0.2, 0.4, 0.6]) { o.push(line(ax - 4, Y(g), ax, Y(g))); o.push(T(ax - 7, Y(g) + 4, g.toFixed(1), { size: 11, anchor: 'end' })); }
  o.push(line(ax, Y(0), x0 + cw, Y(0), { stroke: C.soft, dash: '3 3' }));
  const dy = [-8, 17, -12, -10, 17];
  results.e1.curves.forEach((c, k) => {
    const pts = c.points.map(([mu, g]) => `${X(mu).toFixed(1)},${Y(g).toFixed(1)}`).join(' ');
    o.push(`  <polyline points="${pts}" fill="none" stroke="${tones[k]}" stroke-width="1.7"${dashes[k] ? ` stroke-dasharray="${dashes[k]}"` : ''}/>`);
    o.push(`  <circle cx="${X(c.best.mu).toFixed(1)}" cy="${Y(c.best.growth).toFixed(1)}" r="3.6" fill="${C.white}" stroke="${tones[k]}" stroke-width="1.5"/>`);
    o.push(T(X(1.5e-6), Y(c.points[0][1]) + dy[k], `q = ${c.q}`, { size: 11, anchor: 'start' }));
  });

  const none = results.e1.curves.reduce((a, c) => a + c.none, 0) / results.e1.curves.length;
  o.push(`  <circle cx="${ax + 22}" cy="${Y(none).toFixed(1)}" r="3" fill="${C.ink}"/>`);

  o.push(panel(424, 20, 'b'));
  const bx = 486, by = 244, bw = 204, bh = 204, l0 = -3, l1 = Math.log10(0.5);
  const QX = (q) => bx + ((Math.log10(q) - l0) / (l1 - l0)) * bw, MY = (m) => by - ((Math.log10(m) - l0) / (l1 - l0)) * bh;
  o.push(A(`M${bx},${by} H${bx + bw + 10}`, 'mute', { w: 0.9 }));
  o.push(A(`M${bx},${by} V${by - bh - 10}`, 'mute', { w: 0.9 }));
  o.push(T(bx + bw / 2, by + 36, 'rate of change q', { size: 12 }));
  o.push(T(444, by - bh / 2, 'best rate of variation μ*', { size: 12, rotate: -90 }));
  for (const e of [-3, -2, -1]) {
    o.push(line(QX(10 ** e), by, QX(10 ** e), by + 4)); o.push(T(QX(10 ** e), by + 16, sup('10', `−${-e}`), { size: 11 }));
    o.push(line(bx - 4, MY(10 ** e), bx, MY(10 ** e))); o.push(T(bx - 7, MY(10 ** e) + 4, sup('10', `−${-e}`), { size: 11, anchor: 'end' }));
  }
  o.push(line(QX(1e-3), MY(1e-3), QX(0.5), MY(0.5), { dash: '5 3.5' }));
  o.push(T(QX(0.008), MY(0.02), 'μ = q', { size: 11.5, anchor: 'end' }));
  for (const m of results.e1.matching) o.push(`  <circle cx="${QX(m.q).toFixed(1)}" cy="${MY(m.mu).toFixed(1)}" r="3.6" fill="${C.white}" stroke="${C.orchid}" stroke-width="1.5"/>`);
  return frame(W, H, 'Growth against the rate of variation, and the best rate against the rate of change', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 11. Reliance is a stock that decays; scrutiny grows with reliance.
function relianceAndScrutiny() {
  const H = 292, o = [];
  o.push(panel(8, 20, 'a'));
  const x0 = 54, y0 = 226, cw = 252, ch = 184, turns = 170, ymax = 22, delta = 0.05, U = 1;
  const X = (t) => x0 + (t / turns) * cw, Y = (v) => y0 - (v / ymax) * ch;
  o.push(A(`M${x0},${y0} H${x0 + cw + 10}`, 'mute', { w: 0.9 }));
  o.push(A(`M${x0},${y0} V${y0 - ch - 10}`, 'mute', { w: 0.9 }));
  o.push(T(x0 + cw / 2, y0 + 30, 'turns', { size: 12 }));
  o.push(T(18, y0 - ch / 2, 'stock of reliance', { size: 12, rotate: -90 }));
  for (const t of [0, 40, 80, 120, 160]) { o.push(line(X(t), y0, X(t), y0 + 4)); o.push(T(X(t), y0 + 15, String(t), { size: 11 })); }
  for (const v of [0, 10, 20]) { o.push(line(x0 - 4, Y(v), x0, Y(v))); o.push(T(x0 - 7, Y(v) + 4, String(v), { size: 11, anchor: 'end' })); }
  o.push(line(x0, Y(U / delta), x0 + cw, Y(U / delta), { dash: '5 3.5' }));
  o.push(T(x0 + cw + 4, Y(U / delta) + 4, 'U/δ', { size: 11.5, anchor: 'start', italic: true }));
  const episodes = [[0, 45, C.lilac, ''], [32, 80, C.orchid, '8 3'], [70, 118, C.rose, '2.2 2.6'], [104, 150, C.moss, '9 3 2 3']];
  episodes.forEach(([a, b, color, dash]) => {
    let e = 0; const pts = [];
    for (let t = 0; t <= turns; t++) { pts.push(`${X(t).toFixed(1)},${Y(e).toFixed(1)}`); e = (1 - delta) * e + (t >= a && t < b ? U : 0); }
    o.push(`  <polyline points="${pts.join(' ')}" fill="none" stroke="${color}" stroke-width="1.6"${dash ? ` stroke-dasharray="${dash}"` : ''}/>`);
  });
  const eA = (U / delta) * (1 - (1 - delta) ** 45), half = Math.log(2) / -Math.log(1 - delta);
  o.push(line(X(45), Y(eA / 2), X(45 + half), Y(eA / 2), { w: 1 }));
  o.push(line(X(45), Y(eA / 2) - 4, X(45), Y(eA / 2) + 4)); o.push(line(X(45 + half), Y(eA / 2) - 4, X(45 + half), Y(eA / 2) + 4));
  o.push(T(X(45 + half) + 5, Y(eA / 2) + 4, sub('t', '1/2'), { size: 11.5, anchor: 'start', italic: true }));
  episodes.forEach(([, , color, dash], k) => {
    const kx = x0 + k * 64, ky = 276;
    o.push(line(kx, ky, kx + 20, ky, { stroke: color, w: 1.6, dash }));
    o.push(T(kx + 24, ky + 4, `ℓ${'₁₂₃₄'[k]}`, { size: 11.5, anchor: 'start' }));
  });

  o.push(panel(352, 20, 'b'));
  const pill = { rx: 15, stroke: C.orchid, fill: C.tOrchid };
  const N = { reliance: [564, 50], income: [660, 122], bounty: [626, 226], scrutiny: [494, 226], refutation: [458, 122] };
  for (const [k, [cx, cy]] of Object.entries(N)) o.push(B(cx - 48, cy - 15, 96, 30, k, { ...pill, size: 12.5 }));
  const sign = (x, y, s) => o.push(T(x, y, s, { size: 14, weight: 600 }));
  o.push(A('M612,56 C642,66 656,84 660,105', 'orchid')); sign(650, 72, '+');
  o.push(A('M660,139 C660,172 648,194 636,209', 'orchid')); sign(668, 180, '+');
  o.push(A('M576,226 H546', 'orchid')); sign(561, 218, '+');
  o.push(A('M484,209 C472,192 460,164 458,139', 'orchid')); sign(452, 182, '+');
  o.push(A('M462,105 C470,82 492,64 514,56', 'rose')); sign(470, 76, '−');
  o.push(B(372, 30, 56, 28, 'term', { size: 12.5 }));
  o.push(A('M430,44 H514', 'rose')); sign(472, 38, '−');
  return frame(W, H, 'Reliance as a decaying stock; scrutiny in proportion to reliance', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 12. Who is most relied on, turn by turn, under six conditions.
const hsl = (h, s, l) => {
  const a = s * Math.min(l, 1 - l), f = (n) => { const k = (n + h / 30) % 12; return Math.round(255 * (l - a * Math.max(-1, Math.min(k - 3, 9 - k, 1)))).toString(16).padStart(2, '0'); };
  return `#${f(0)}${f(8)}${f(4)}`;
};
function rotation() {
  const H = 300, o = [];
  const x0 = 206, sw = 352, sh = 22, gap = 14, top = 52, seed = 3, turns = 60000, burn = 10000;
  const tones = [];
  for (const l of [0.32, 0.47, 0.62, 0.77]) for (const [h, sat] of [[262, 0.34], [335, 0.42], [135, 0.26], [38, 0.42], [212, 0.38]]) tones.push(hsl(h, sat, l));
  o.push(T(616, 28, 'longest', small)); o.push(T(616, 42, 'reign', small));
  o.push(T(680, 28, 'effective', small)); o.push(T(680, 42, 'leaders', small));
  results.e2.rotation.forEach((row, k) => {
    const y = top + k * (sh + gap);
    const run = reliance({ ...conditions[k][1], seed, turns, burn, keep: true });
    o.push(T(x0 - 10, y + sh / 2 + 4, row.name, { size: 12, anchor: 'end' }));
    let start = 0; const n = run.led.length, px = (t) => x0 + (t / n) * sw;
    for (let t = 1; t <= n; t++) if (t === n || run.led[t] !== run.led[start]) {
      o.push(`  <rect x="${px(start).toFixed(2)}" y="${y}" width="${Math.max(px(t) - px(start), 0.15).toFixed(2)}" height="${sh}" fill="${tones[run.led[start] % tones.length]}"/>`);
      start = t;
    }
    o.push(`  <rect x="${x0}" y="${y}" width="${sw}" height="${sh}" fill="none" stroke="${C.line}" stroke-width="0.8"/>`);
    o.push(T(616, y + sh / 2 + 4.5, row.longestReign.median.toFixed(2), { size: 12.5 }));
    o.push(T(680, y + sh / 2 + 4.5, row.effectiveLeaders.median.toFixed(1), { size: 12.5 }));
  });
  const yb = top + 6 * (sh + gap) - gap + 8;
  o.push(A(`M${x0},${yb} H${x0 + sw + 10}`, 'mute', { w: 0.9 }));
  for (const t of [0, 10, 20, 30, 40, 50]) { const x = x0 + (t / 50) * sw; o.push(line(x, yb, x, yb + 4)); o.push(T(x, yb + 15, String(t), { size: 11 })); }
  o.push(T(x0 + sw / 2, yb + 32, 'thousands of turns', { size: 12 }));
  return frame(W, H, 'The lineage most relied on, turn by turn, under six conditions', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 13. Cycles nested by level, and the law of cascade sizes.
const lgamma = (n) => { let s = 0; for (let k = 2; k < n; k++) s += Math.log(k); return s; };
function cyclesAndCascades() {
  const H = 318, o = [];
  o.push(panel(8, 20, 'a'));
  const ax0 = 44, ay0 = 270;
  o.push(A(`M${ax0},${ay0} H336`, 'mute', { w: 0.9 }));
  o.push(A(`M${ax0},${ay0} V28`, 'mute', { w: 0.9 }));
  o.push(T(190, ay0 + 26, 'reach (number of dependants)', { size: 12 }));
  o.push(T(18, 150, 'persistence (turns per cycle)', { size: 12, rotate: -90 }));
  const at = (cx, cy, a, k) => { const t = -(k / 240) * 2 * Math.PI, d = 1 + Math.sin(t) ** 2; return [cx + (a * Math.cos(t)) / d, cy - (1.8 * a * Math.sin(t) * Math.cos(t)) / d]; };
  const cycles = [[100, 226, 34, 'rose', 'level 0'], [184, 152, 44, 'orchid', 'level 1'], [272, 82, 52, 'lilac', 'level 2']];
  const tone = { rose: C.rose, orchid: C.orchid, lilac: C.lilac };
  for (const [cx, cy, a, name, level] of cycles) {
    const pts = []; for (let k = 0; k <= 240; k++) { const [x, y] = at(cx, cy, a, k); pts.push(`${x.toFixed(1)},${y.toFixed(1)}`); }
    o.push(`  <polyline points="${pts.join(' ')}" fill="none" stroke="${tone[name]}" stroke-width="1.5"/>`);
    for (const k of [44, 164]) { const [x1, y1] = at(cx, cy, a, k), [x2, y2] = at(cx, cy, a, k + 6); o.push(A(`M${x1.toFixed(1)},${y1.toFixed(1)} L${x2.toFixed(1)},${y2.toFixed(1)}`, name, { w: 1.5 })); }
    const q = a * 0.6, v = a * 0.26, s = { size: 11.5 };
    o.push(T(cx - q, cy + v + 4, 'r', { ...s, italic: true })); o.push(T(cx + q, cy - v + 4, 'K', { ...s, italic: true }));
    o.push(T(cx + q, cy + v + 4, 'Ω', s)); o.push(T(cx - q, cy - v + 4, 'α', { ...s, italic: true }));
    o.push(T(cx, cy + a * 0.66 + 16, level, { size: 11.5 }));
  }
  // revolt: from the release of a level to the conservation of the next, round its outside
  o.push(A('M131,248 C196,256 250,196 222,134', 'rose', { dash: DASH, w: 1.2 }));
  o.push(T(234, 214, 'revolt', { ...small, anchor: 'start' }));
  o.push(A('M224,180 C292,190 348,128 318,58', 'rose', { dash: DASH, w: 1.2 }));
  o.push(T(326, 150, 'revolt', { ...small, anchor: 'start' }));
  // remember: from the conservation of a level, over it, to the reorganisation of the one below
  o.push(A('M208,122 C182,92 68,140 78,200', 'lilac', { dash: DOT, w: 1.3 }));
  o.push(T(122, 110, 'remember', { ...small, anchor: 'end' }));
  o.push(A('M300,46 C270,8 144,66 156,124', 'lilac', { dash: DOT, w: 1.3 }));
  o.push(T(176, 50, 'remember', { ...small, anchor: 'end' }));

  o.push(panel(386, 20, 'b'));
  const bx = 444, by = 270, bw = 244, bh = 232;
  const lx = (s) => bx + (Math.log10(s) / 3) * bw, ly = (p) => by - ((Math.log10(p) + 8) / 8) * bh;
  o.push(A(`M${bx},${by} H${bx + bw + 10}`, 'mute', { w: 0.9 }));
  o.push(A(`M${bx},${by} V${by - bh - 10}`, 'mute', { w: 0.9 }));
  o.push(T(bx + bw / 2, by + 34, 'size of a cascade s', { size: 12 }));
  o.push(T(402, by - bh / 2, 'probability', { size: 12, rotate: -90 }));
  for (const e of [0, 1, 2, 3]) { o.push(line(lx(10 ** e), by, lx(10 ** e), by + 4)); o.push(T(lx(10 ** e), by + 16, sup('10', String(e)), { size: 11 })); }
  for (const e of [0, -2, -4, -6, -8]) { o.push(line(bx - 4, ly(10 ** e), bx, ly(10 ** e))); o.push(T(bx - 7, ly(10 ** e) + 4, sup('10', e === 0 ? '0' : `−${-e}`), { size: 11, anchor: 'end' })); }
  const borel = (r, s) => Math.exp(-r * s + (s - 1) * Math.log(r * s) - lgamma(s + 1));
  [[0.5, C.lilac, '8 3'], [0.8, C.orchid, '2.2 2.6'], [1.0, C.rose, '']].forEach(([r, color, dash]) => {
    const pts = []; for (let s = 1; s <= 1000; s++) { const p = borel(r, s); if (p < 1e-8) break; pts.push(`${lx(s).toFixed(1)},${ly(p).toFixed(1)}`); }
    o.push(`  <polyline points="${pts.join(' ')}" fill="none" stroke="${color}" stroke-width="1.7"${dash ? ` stroke-dasharray="${dash}"` : ''}/>`);
  });
  o.push(T(lx(9), ly(1e-7), 'ϱ = 0.5', { size: 11.5, anchor: 'start' }));
  o.push(T(lx(100), ly(1e-7), 'ϱ = 0.8', { size: 11.5, anchor: 'start' }));
  o.push(T(lx(200), ly(4e-4) - 4, 'ϱ = 1', { size: 11.5, anchor: 'start' }));
  o.push(line(lx(30), ly(0.2), lx(300), ly(0.2 * 10 ** -1.5), { dash: '5 3.5' }));
  o.push(T(lx(100) + 8, ly(0.05), sup('s', '−3/2'), { size: 11.5, anchor: 'start', italic: true }));
  return frame(W, H, 'Cycles nested by level and the law of cascade sizes', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 14. Regimes of a garden: a schematic map on the two ratios of Section 7.
function regimes() {
  const H = 300, o = [];
  const x0 = 76, y0 = 244, cw = 600, ch = 204;
  const X = (r) => x0 + ((Math.log10(r) + 3) / 6) * cw, Y = (v) => y0 - (v / 2) * ch;
  o.push(R(x0, Y(2), X(0.03) - x0, ch, { fill: C.tLilac, stroke: 'none', rx: 0 }));
  o.push(R(X(30), Y(2), x0 + cw - X(30), ch, { fill: C.tRose, stroke: 'none', rx: 0 }));
  o.push(R(X(0.03), Y(2), X(30) - X(0.03), Y(1) - Y(2), { fill: C.tSand, stroke: 'none', rx: 0 }));
  o.push(R(X(0.03), Y(1), X(30) - X(0.03), y0 - Y(1), { fill: C.tMoss, stroke: 'none', rx: 0 }));
  o.push(line(X(0.03), Y(2), X(0.03), y0, { dash: DASH, stroke: C.mute }));
  o.push(line(X(30), Y(2), X(30), y0, { dash: DASH, stroke: C.mute }));
  o.push(line(X(0.03), Y(1), X(30), Y(1), { dash: DASH, stroke: C.mute }));
  o.push(line(X(1), Y(2), X(1), y0, { dash: DOT, stroke: C.moss, w: 1.2 }));
  o.push(A(`M${x0},${y0} H${x0 + cw + 10}`, 'mute', { w: 0.9 }));
  o.push(A(`M${x0},${y0} V${Y(2) - 10}`, 'mute', { w: 0.9 }));
  for (const e of [-2, 0, 2]) { o.push(line(X(10 ** e), y0, X(10 ** e), y0 + 4)); o.push(T(X(10 ** e), y0 + 16, e === 0 ? '1' : sup('10', e < 0 ? `−${-e}` : String(e)), { size: 11 })); }
  for (const v of [0, 1, 2]) { o.push(line(x0 - 4, Y(v), x0, Y(v))); o.push(T(x0 - 7, Y(v) + 4, String(v), { size: 11, anchor: 'end' })); }
  o.push(T(x0 + cw / 2, y0 + 40, 'rate of variation relative to the rate of change, μ/q', { size: 12 }));
  o.push(T(30, y0 - ch / 2, 'branching ratio ϱ', { size: 12, rotate: -90 }));
  o.push(T((x0 + X(0.03)) / 2, Y(1) + 4, 'fixation', { size: 13 }));
  o.push(T((X(30) + x0 + cw) / 2, Y(1) - 4, 'loss of', { size: 13 }));
  o.push(T((X(30) + x0 + cw) / 2, Y(1) + 12, 'heredity', { size: 13 }));
  o.push(T(X(1), Y(1.5) + 4, 'unbounded cascades', { size: 13, halo: C.tSand }));
  o.push(T(X(1) + 6, Y(0.5) - 4, 'non-equilibrium', { size: 13, anchor: 'start' }));
  o.push(T(X(1) + 6, Y(0.5) + 12, 'steady state', { size: 13, anchor: 'start' }));
  o.push(T(X(1) - 6, Y(0.12), 'μ = q', { size: 11.5, anchor: 'end', italic: true }));
  return frame(W, H, 'Regimes of a garden, schematically', o.join('\n'));
}

// ---------------------------------------------------------------------------------------------
// 15. The membrane, the steward and the stages.
function membraneAndStages() {
  const H = 360, o = [];
  o.push(panel(8, 20, 'a'));
  o.push(R(14, 28, 372, 320, { rx: 18, dash: DASH, stroke: C.lilac, fill: '#FCFAFE', sw: 1.1 }));
  o.push(T(26, 46, 'membrane', { ...mute, anchor: 'start' }));
  ['ℓ₁', 'ℓ₂', 'ℓ₃', 'ℓ₄'].forEach((name, k) => {
    const x = 28 + k * 88;
    o.push(R(x, 54, 80, 102, { rx: 4, stroke: C.orchid, fill: C.tOrchid, dash: k === 3 ? DASH : '' }));
    o.push(T(x + 40, 72, name, { weight: 600 }));
    ['genome', 'memory', 'world'].forEach((part, j) => o.push(B(x + 8, 80 + j * 24, 64, 19, part, { size: 11 })));
  });
  o.push(T(200, 174, 'carrying, challenge, escrow, division', mute));
  o.push(B(28, 186, 344, 28, 'content store, append-only', { fill: C.tLilac, stroke: C.lilac, size: 12 }));
  o.push(R(28, 226, 344, 108, { fill: C.tSand, stroke: C.sand }));
  o.push(T(200, 246, 'ground', { weight: 600 }));
  [['scheduler', 44, 256, 92], ['harness', 148, 256, 84], ['journal', 244, 256, 112], ['ledger of energy', 44, 292, 150], ['ledger of facts', 206, 292, 150]].forEach(([part, x, y, w]) =>
    o.push(B(x, y, w, 26, part, { size: 11.5 })));
  o.push(B(452, 36, 86, 24, 'sources', { size: 12 }));
  o.push(B(452, 64, 86, 24, 'witnesses', { size: 12 }));
  o.push(B(452, 92, 86, 28, 'steward'));
  o.push(A('M452,48 H389')); o.push(T(420, 42, 'demand', small));
  o.push(A('M452,76 H389')); o.push(T(420, 70, 'records', small));
  o.push(A('M387,106 H450')); o.push(T(419, 100, 'harvest', small));
  o.push(B(452, 174, 86, 34, 'bedrock'));
  o.push(A('M495,120 V172')); o.push(T(489, 150, 'review', { ...small, anchor: 'end' }));
  o.push(A('M452,200 H374', 'lilac', { w: 1.2 })); o.push(T(413, 194, 'rebase', small));
  o.push(B(444, 262, 100, 34, 'observatory', { size: 12.5 }));
  o.push(A('M372,279 H442', 'lilac', { dash: DOT, w: 1.3 })); o.push(T(408, 273, 'record', small));
  o.push(A('M538,106 H556 V318 H374', 'rose', { dash: DASH, w: 1.1 }));
  o.push(T(566, 190, 'stop', { ...small, rotate: 90 }));

  o.push(panel(584, 20, 'b'));
  o.push(R(586, 28, 126, 320, { rx: 8, stroke: C.lilac, fill: C.tLilac }));
  o.push(T(596, 46, 'gardens', { anchor: 'start', weight: 600 })); o.push(T(596, 61, 'migration', { size: 11, anchor: 'start', fill: C.mute }));
  o.push(R(594, 100, 110, 240, { rx: 8, stroke: C.orchid, fill: C.tOrchid }));
  o.push(T(604, 118, 'garden', { anchor: 'start', weight: 600 })); o.push(T(604, 133, 'several sources', { size: 11, anchor: 'start', fill: C.mute }));
  o.push(R(602, 172, 94, 160, { rx: 8, stroke: C.rose, fill: '#FCF4F7' }));
  o.push(T(612, 190, 'terrarium', { anchor: 'start', weight: 600 })); o.push(T(612, 205, 'few lineages', { size: 11, anchor: 'start', fill: C.mute }));
  o.push(R(610, 244, 78, 80, { rx: 8, stroke: C.line, fill: C.white }));
  o.push(T(620, 262, 'jar', { anchor: 'start', weight: 600 })); o.push(T(620, 277, 'synthetic', { size: 11, anchor: 'start', fill: C.mute }));
  return frame(W, H, 'The membrane, the steward and the stages', o.join('\n'));
}

const figures = {
  1: ['fig-1-closed-and-open', closedAndOpen, 'drawn'],
  2: ['fig-2-office-and-interaction', officeAndInteraction, 'drawn'],
  3: ['fig-3-ground-and-lineage', groundAndLineage, 'drawn'],
  4: ['fig-4-reproduction', reproduction, 'drawn'],
  5: ['fig-5-energy-and-knowledge', energyAndKnowledge, 'drawn'],
  6: ['fig-6-life-of-a-need', lifeOfANeed, 'drawn'],
  7: ['fig-7-environment', environment, 'drawn'],
  8: ['fig-8-decomposition', decomposition, 'drawn, with the numbers of its caption'],
  9: ['fig-9-signal', signal, 'computed from the law stated in its caption'],
  10: ['fig-10-reliance-and-scrutiny', relianceAndScrutiny, 'panel a computed from the law stated in its caption'],
  11: ['fig-11-cycles-and-cascades', cyclesAndCascades, 'panel b computed from the law stated in its caption'],
  12: ['fig-12-regimes', regimes, 'schematic'],
  13: ['fig-13-variation-and-change', variationAndChange, 'computed from experiments/results.json'],
  14: ['fig-14-rotation', rotation, 'computed from experiments/results.json and experiments/models.mjs'],
  15: ['fig-15-membrane-and-stages', membraneAndStages, 'drawn'],
};

const want = process.argv.slice(2).map(Number).filter(Boolean);
const manifestPath = join(here, 'manifest.json');
let manifest = { note: 'The SVG is the source of each figure; the PDF and PNG are made from it by figures/render.mjs. All figures are made by figures/make.mjs.', figures: [] };
try { manifest = JSON.parse(readFileSync(manifestPath, 'utf8')); } catch { /* first run */ }
const byNumber = new Map((manifest.figures || []).map((f) => [f.figure, f]));
for (const [n, [name, make, kind]] of Object.entries(figures)) {
  if (want.length && !want.includes(Number(n))) continue;
  const file = join(here, name + '.svg');
  writeFileSync(file, make());
  byNumber.set(Number(n), { figure: Number(n), file: name + '.svg', kind, sha256: createHash('sha256').update(readFileSync(file)).digest('hex') });
  console.log('wrote', name + '.svg');
}
manifest.figures = [...byNumber.values()].filter((f) => figures[f.figure] && figures[f.figure][0] + '.svg' === f.file).sort((a, b) => a.figure - b.figure);
writeFileSync(manifestPath, JSON.stringify(manifest, null, 1) + '\n');

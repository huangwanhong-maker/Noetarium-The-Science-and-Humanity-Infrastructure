// Draws the two figures of the paper as SVG on the shared helpers of lib.mjs.
//
//   node make.mjs            both figures
//
// Figure 1 is schematic. Figure 2 is drawn from data.json, which ../numbers.py writes from the kept results.
// render.mjs then makes the PDF and the PNG of each.

import { readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';
import { W, C, frame, T, R, B, A, line, panel, DOT, DASH } from './lib.mjs';

const here = dirname(fileURLToPath(import.meta.url));

// ---- Figure 1. The relocation of generativity and the debt of generativity.
function relocationAndDebt() {
  const o = [], H = 300;
  // (a) the relocation
  o.push(panel(8, 18, 'a'));
  o.push(B(12, 40, 80, 36, 'person', { fill: C.tLilac, stroke: C.lilac, weight: 600 }));
  o.push(R(190, 30, 164, 62, { fill: C.tSand, stroke: C.sand }));
  o.push(T(272, 46, 'generative materials', { size: 12.5, weight: 600 }));
  o.push(B(195, 58, 58, 24, 'genomes', { size: 11 }));
  o.push(B(257, 58, 44, 24, 'record', { size: 11 }));
  o.push(B(305, 58, 44, 24, 'corpus', { size: 11 }));
  o.push(A('M94,58 L188,58', 'ink'));
  o.push(T(141, 50, 'initialisation', { size: 11 }));
  o.push(B(174, 150, 196, 46, 'process', { sub: 'variation · development · selection', fill: C.tOrchid, stroke: C.orchid, weight: 600 }));
  o.push(A('M272,94 L272,148', 'ink'));
  o.push(T(279, 125, 'founding', { size: 11, anchor: 'start' }));
  o.push(B(192, 238, 160, 40, 'environment', { sub: 'demand · evidence', fill: C.tMoss, stroke: C.moss }));
  o.push(A('M272,238 L272,198', 'moss', { dash: DOT }));
  o.push(T(279, 222, 'knowledge', { size: 11, anchor: 'start' }));
  o.push(B(12, 150, 80, 46, 'project', { fill: C.white, stroke: C.line, weight: 600 }));
  o.push(A('M172,173 L94,173', 'orchid', { dash: DASH }));
  o.push(T(133, 165, 'standing work', { size: 11 }));
  o.push(A('M52,78 L52,148', 'lilac'));
  o.push(T(59, 106, 'reserved acts', { size: 11, anchor: 'start' }));
  o.push(T(59, 120, 'ask · read · accept · sign', { size: 11, anchor: 'start', fill: C.ink2 }));

  // (b) the debt
  o.push(panel(386, 18, 'b'));
  const x0 = 424, x1 = 700, yb = 262, yt = 40;
  const y = (x) => 250 - (x - x0) * (190 / (x1 - x0));
  o.push(line(x0, yb, x1, yb, { stroke: C.line, w: 1 }));
  o.push(line(x0, yb, x0, yt, { stroke: C.line, w: 1 }));
  o.push(T((x0 + x1) / 2, 290, 'turns', { size: 12 }));
  o.push(T(404, (yb + yt) / 2, 'history and relations', { size: 12, rotate: -90 }));
  const stride = 34.5, stop = x0 + 3 * stride;
  o.push(`  <path d="M${stop},${y(stop).toFixed(1)} L${x1},${y(x1).toFixed(1)} L${x1},${y(stop).toFixed(1)} Z" fill="${C.tRose}" stroke="none"/>`);
  const steps = (until) => {
    let d = `M${x0},250`, level = 250;
    for (let k = 1; x0 + stride * k <= until + 0.01; k++) {
      const x = x0 + stride * k;
      d += ` L${x},${level.toFixed(1)}`;
      level = y(x);
      d += ` L${x},${level.toFixed(1)}`;
    }
    return `${d} L${x1},${level.toFixed(1)}`;
  };
  o.push(`  <path d="${steps(x1)}" fill="none" stroke="${C.moss}" stroke-width="1.3"/>`);
  o.push(`  <path d="${steps(stop)}" fill="none" stroke="${C.rose}" stroke-width="1.5" stroke-dasharray="${DASH}"/>`);
  o.push(line(x0, 250, x1, y(x1), { stroke: C.lilac, w: 1.8 }));
  o.push(T(640, 173, 'debt of generativity', { size: 11.5, weight: 600, fill: C.rose }));
  for (let k = 1; x0 + stride * k <= x1 + 0.01; k++) o.push(line(x0 + stride * k, yb, x0 + stride * k, yb + 6, { stroke: C.moss, w: 1.2 }));
  const legend = [['project', C.lilac, '', 1.8], ['participation, steady', C.moss, '', 1.3], ['participation, ceased', C.rose, DASH, 1.5]];
  legend.forEach(([label, stroke, dash, w], i) => {
    const ly = 56 + 18 * i;
    o.push(line(434, ly, 460, ly, { stroke, w, dash }));
    o.push(T(466, ly + 4, label, { size: 11, anchor: 'start' }));
  });
  o.push(line(447, 107, 447, 115, { stroke: C.moss, w: 1.2 }));
  o.push(T(466, 115, 'reserved act', { size: 11, anchor: 'start' }));
  return frame(W, H, 'The relocation of generativity and the debt of generativity', o.join('\n'));
}

// ---- Figure 2. Observations that bear on the debt.
function report() {
  const data = JSON.parse(readFileSync(join(here, 'data.json'), 'utf8'));
  const o = [], H = 286;
  // (a) what a rewriting organ kept of its founder, over generations
  o.push(panel(8, 18, 'a'));
  const ax0 = 48, ax1 = 236, ayb = 190, ayt = 36;
  const gx = (g) => ax0 + (g - 1) * (ax1 - ax0) / 5, gy = (v) => ayb - v * (ayb - ayt);
  o.push(line(ax0, ayb, ax1, ayb, { stroke: C.line, w: 1 }));
  o.push(line(ax0, ayb, ax0, ayt, { stroke: C.line, w: 1 }));
  for (const v of [0, 0.5, 1]) {
    o.push(line(ax0 - 4, gy(v), ax0, gy(v), { stroke: C.line, w: 1 }));
    o.push(T(ax0 - 8, gy(v) + 4, v === 0.5 ? '0.5' : String(v), { size: 11, anchor: 'end' }));
  }
  for (const g of data.generations) {
    o.push(line(gx(g), ayb, gx(g), ayb + 4, { stroke: C.line, w: 1 }));
    o.push(T(gx(g), ayb + 16, String(g), { size: 11 }));
  }
  o.push(T((ax0 + ax1) / 2, ayb + 33, 'generation', { size: 12 }));
  const path = (values) => values.map((v, i) => `${i ? 'L' : 'M'}${gx(i + 1).toFixed(1)},${gy(v).toFixed(1)}`).join(' ');
  const series = [['words kept', data.words_kept, C.lilac, ''], ['numerals kept', data.numerals_kept, C.rose, DASH], ['decisions agreeing', data.conduct_agreement, C.moss, DOT]];
  series.forEach(([label, values, stroke, dash], i) => {
    o.push(`  <path d="${path(values)}" fill="none" stroke="${stroke}" stroke-width="1.6"${dash ? ` stroke-dasharray="${dash}"` : ''}/>`);
    const ly = 244 + 15 * i;
    o.push(line(52, ly, 74, ly, { stroke, w: 1.6, dash }));
    o.push(T(78, ly + 4, label, { size: 11, anchor: 'start' }));
  });

  // (b) the bare identity: every check passed, every function sound
  o.push(panel(262, 18, 'b'));
  const bx0 = 300, bx1 = 472, byb = 190, byt = 36, of = 7;
  const by = (v) => byb - v * (byb - byt) / of;
  o.push(line(bx0, byb, bx1, byb, { stroke: C.line, w: 1 }));
  o.push(line(bx0, byb, bx0, byt, { stroke: C.line, w: 1 }));
  for (const v of [0, 7]) {
    o.push(line(bx0 - 4, by(v), bx0, by(v), { stroke: C.line, w: 1 }));
    o.push(T(bx0 - 8, by(v) + 4, String(v), { size: 11, anchor: 'end' }));
  }
  o.push(T(280, (byb + byt) / 2, 'developments', { size: 12, rotate: -90 }));
  const units = [['sphere', 'sphere'], ['sun', 'Sun'], ['climate', 'climates']];
  units.forEach(([key, label], i) => {
    const cx = 332 + i * 54, d = data.identity_alone[key];
    [[d.pass, C.lilac, -11], [d.sound, C.moss, 11]].forEach(([v, fill, dx]) => {
      o.push(R(cx + dx - 9, by(v), 18, byb - by(v), { fill, stroke: 'none', rx: 0 }));
      o.push(T(cx + dx, by(v) - 5, String(v), { size: 11 }));
    });
    o.push(T(cx, byb + 16, label, { size: 11 }));
  });
  o.push(R(300, 240, 10, 10, { fill: C.lilac, stroke: 'none', rx: 0 }));
  o.push(T(315, 249, 'every check passed', { size: 11, anchor: 'start' }));
  o.push(R(300, 255, 10, 10, { fill: C.moss, stroke: 'none', rx: 0 }));
  o.push(T(315, 264, 'every function sound', { size: 11, anchor: 'start' }));

  // (c) errors found by four readings
  o.push(panel(496, 18, 'c'));
  const cx0 = 636, unit = 1.75;
  Object.entries(data.readings).forEach(([label, v], i) => {
    const ry = 50 + i * 36;
    o.push(T(cx0 - 8, ry + 13, label, { size: 11, anchor: 'end' }));
    o.push(R(cx0, ry, v * unit, 18, { fill: C.orchid, stroke: 'none', rx: 0 }));
    o.push(T(cx0 + v * unit + 6, ry + 13, String(v), { size: 11, anchor: 'start' }));
  });
  o.push(line(cx0, 40, cx0, 186, { stroke: C.line, w: 1 }));
  o.push(T(cx0 + 30, 208, 'errors found', { size: 12 }));
  return frame(W, H, 'Observations that bear on the debt of generativity', o.join('\n'));
}

writeFileSync(join(here, 'fig-1-relocation-and-debt.svg'), relocationAndDebt());
writeFileSync(join(here, 'fig-2-report.svg'), report());
console.log('wrote fig-1-relocation-and-debt.svg and fig-2-report.svg');

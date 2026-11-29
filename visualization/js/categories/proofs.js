// Drawings of categorical verification proofs: factorization and update squares, rival interpreter functors with
// naturality/breakage markers, sheaf gluing and Čech H¹ obstructions, and procedural path commutativity.
//
// Pure functions returning standalone SVG and HTML markup using the shared colour-vision-safe palette (HUES) and
// semantic classes from categories.css. Every status is shown by glyph and word as well as colour.

import { MAPS } from '../../styles/palettes.js';

const HUES = MAPS['categorical-apart'].stops;
const hue = (i) => HUES[i % HUES.length];
const esc = (s) => String(s ?? '').replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');
const f1 = (v) => Number(v).toFixed(1);
const GLYPH = { holds: '✓', fails: '✗', undecided: '?', error: '!' };

function arrowHead(x, y, angle, back = 7.5, open = 0.42) {
  return `M${f1(x - back * Math.cos(angle - open))} ${f1(y - back * Math.sin(angle - open))} L${f1(x)} ${f1(y)} L${f1(x - back * Math.cos(angle + open))} ${f1(y - back * Math.sin(angle + open))}`;
}

function drawEdge(x1, y1, x2, y2, label, cls = '', dashed = false, labelOffset = { dx: 0, dy: -8 }) {
  const angle = Math.atan2(y2 - y1, x2 - x1);
  const mx = (x1 + x2) / 2 + labelOffset.dx;
  const my = (y1 + y2) / 2 + labelOffset.dy;
  const dash = dashed ? ' stroke-dasharray="5 4"' : '';
  return `<g class="k-arrow ${cls}"><path class="k-shaft" d="M${f1(x1)} ${f1(y1)} L${f1(x2)} ${f1(y2)}"${dash}/>` +
         `<path class="k-head" d="${arrowHead(x2, y2, angle)}"/>` +
         `<text class="k-name" x="${f1(mx)}" y="${f1(my)}" text-anchor="middle">${esc(label)}</text></g>`;
}

function drawNode(x, y, label, cls = '', rx = 44, ry = 18) {
  return `<g class="k-obj ${cls}"><ellipse cx="${f1(x)}" cy="${f1(y)}" rx="${f1(rx)}" ry="${f1(ry)}"/>` +
         `<text x="${f1(x)}" y="${f1(y + 5)}" text-anchor="middle">${esc(label)}</text></g>`;
}

// ---- 1. Factorization Triangle / Commutative Update Square ----------------------------------------------------------------
// view: {
//   type: 'factorization' | 'update_square',
//   title?, status: 'holds'|'fails'|'undecided',
//   topLeft, topRight, bottomLeft, bottomRight,    // object labels (for triangle, omit topRight)
//   topArrow?, leftArrow, rightArrow?, bottomArrow, diagonalArrow?,
//   reason?, counterexample?: { h1, h2, mergedAt, left, right }, spurious?: string[]
// }
export function svgFactorizationSquare(view) {
  const isSquare = Boolean(view.topRight);
  const w = 360, h = isSquare ? 210 : 200;
  const status = view.status || 'undecided';
  const sign = status === 'holds' ? '=' : status === 'fails' ? '≠' : '⊆';
  const badgeCls = status === 'holds' ? 'holds' : status === 'fails' ? 'fails' : 'undecided';
  const parts = [
    `<svg xmlns="http://www.w3.org/2000/svg" class="k-category k-proof-diagram ${badgeCls}" viewBox="0 0 ${w} ${h}" width="${w}" height="${h}" role="img" aria-label="${esc(view.title || 'factorization diagram')}">`,
  ];

  if (isSquare) {
    // 4-corner commutative square: TL --top--> TR, TL --left--> BL, TR --right--> BR, BL --bottom--> BR
    const TL = { x: 82, y: 46 }, TR = { x: 278, y: 46 }, BL = { x: 82, y: 162 }, BR = { x: 278, y: 162 };
    parts.push(drawEdge(TL.x + 48, TL.y, TR.x - 48, TR.y, view.topArrow || 'T', 'shape', false, { dx: 0, dy: -10 }));
    parts.push(drawEdge(TL.x, TL.y + 20, BL.x, BL.y - 20, view.leftArrow || 'q', '', false, { dx: -18, dy: 4 }));
    parts.push(drawEdge(TR.x, TR.y + 20, BR.x, BR.y - 20, view.rightArrow || 'q', '', false, { dx: 18, dy: 4 }));
    parts.push(drawEdge(BL.x + 48, BL.y, BR.x - 48, BR.y, view.bottomArrow || 'T̄', status === 'fails' ? 'obstruction' : 'leg', status !== 'holds', { dx: 0, dy: 18 }));
    parts.push(`<text class="k-commute-sign ${badgeCls}" x="180" y="110" text-anchor="middle">${esc(sign)}</text>`);
    parts.push(drawNode(TL.x, TL.y, view.topLeft || 'H', 'shape'));
    parts.push(drawNode(TR.x, TR.y, view.topRight || 'H', 'shape'));
    parts.push(drawNode(BL.x, BL.y, view.bottomLeft || 'R', 'apex'));
    parts.push(drawNode(BR.x, BR.y, view.bottomRight || 'R', 'apex'));
  } else {
    // Factorization triangle: H (top-left) --e--> S (bottom-left) --d--> R (bottom-right), H --q--> R
    const H = { x: 84, y: 46 }, S = { x: 84, y: 158 }, R = { x: 276, y: 158 };
    parts.push(drawEdge(H.x, H.y + 20, S.x, S.y - 20, view.leftArrow || 'e', 'shape', false, { dx: -18, dy: 4 }));
    parts.push(drawEdge(H.x + 44, H.y + 12, R.x - 44, R.y - 12, view.diagonalArrow || view.topArrow || 'q', 'shape', false, { dx: 16, dy: -10 }));
    parts.push(drawEdge(S.x + 48, S.y, R.x - 48, R.y, view.bottomArrow || 'd', status === 'fails' ? 'obstruction' : 'leg', status !== 'holds', { dx: 0, dy: 18 }));
    parts.push(`<text class="k-commute-sign ${badgeCls}" x="150" y="128" text-anchor="middle">${esc(sign)}</text>`);
    parts.push(drawNode(H.x, H.y, view.topLeft || 'H', 'shape'));
    parts.push(drawNode(S.x, S.y, view.bottomLeft || 'S', 'apex'));
    parts.push(drawNode(R.x, R.y, view.bottomRight || 'R', 'apex'));
  }

  parts.push('</svg>');
  return parts.join('');
}

export function htmlFactorizationSquare(view) {
  const st = view.status || 'undecided';
  let extra = '';
  if (view.counterexample) {
    const c = view.counterexample;
    extra += `<p class="k-note k-obstruction-note">Counterexample: ${esc(c.h1)} and ${esc(c.h2)} merge at ${esc(c.mergedAt)}, yet split into ${esc(c.left)} ≠ ${esc(c.right)}.</p>`;
  }
  if (view.spurious && view.spurious.length) {
    extra += `<p class="k-note k-obstruction-note">Spurious abstract trajectory: ${esc(view.spurious.join(' → '))}</p>`;
  }
  return `<div class="k-proof-card ${esc(st)}">` +
         `<h5><span class="k-glyph">${GLYPH[st] || ''}</span>${esc(view.title || 'Factorization')} <em>${esc(st)}</em></h5>` +
         `<div class="k-figure">${svgFactorizationSquare(view)}</div>` +
         (view.reason ? `<p class="k-note">${esc(view.reason)}</p>` : '') + extra + `</div>`;
}

// ---- 2. Rival Interpreter Functors & Natural Transformation / Incommensurability ------------------------------------------
// view: {
//   type: 'rival_functors',
//   title?, status: 'holds'|'fails'|'undecided',
//   functorA: string, functorB: string,
//   contexts: string[],
//   imagesA: string[], imagesB: string[],
//   components?: [{ label: string, status: 'holds'|'fails' }],
//   breakage?: { arrow: string, from: number, to: number, reason: string },
//   reason?
// }
export function svgRivalFunctors(view) {
  const ctxs = view.contexts || [];
  const n = Math.max(1, ctxs.length);
  const colW = 148;
  const w = Math.max(320, 80 + n * colW);
  const h = 215;
  const status = view.status || 'undecided';
  const parts = [
    `<svg xmlns="http://www.w3.org/2000/svg" class="k-category k-proof-diagram ${esc(status)}" viewBox="0 0 ${w} ${h}" width="${w}" height="${h}" role="img" aria-label="${esc(view.title || 'rival interpreter functors')}">`,
    `<text class="k-row-label" x="16" y="54">${esc(view.functorA || 'I₁')}</text>`,
    `<text class="k-row-label" x="16" y="162">${esc(view.functorB || 'I₂')}</text>`,
  ];

  const xs = ctxs.map((_, i) => 112 + i * colW);
  // Horizontal functor action arrows across consecutive contexts.
  for (let i = 0; i + 1 < ctxs.length; i++) {
    const broken = view.breakage && view.breakage.from === i && view.breakage.to === i + 1;
    parts.push(drawEdge(xs[i] + 46, 50, xs[i + 1] - 46, 50, `${view.functorA || 'I₁'}(u${i})`, broken ? 'obstruction' : '', false, { dx: 0, dy: -9 }));
    parts.push(drawEdge(xs[i] + 46, 158, xs[i + 1] - 46, 158, `${view.functorB || 'I₂'}(u${i})`, broken ? 'obstruction' : '', false, { dx: 0, dy: 16 }));
    if (broken) {
      parts.push(`<text class="k-commute-sign fails" x="${f1((xs[i] + xs[i + 1]) / 2)}" y="110" text-anchor="middle">≠</text>`);
    }
  }
  // Vertical natural transformation components η_c : I₁(c) → I₂(c).
  ctxs.forEach((c, i) => {
    const comp = (view.components && view.components[i]) || { label: `η_${c}`, status };
    const isFail = comp.status === 'fails';
    parts.push(drawEdge(xs[i], 70, xs[i], 138, comp.label, isFail ? 'obstruction' : 'leg', isFail, { dx: 24, dy: 4 }));
    parts.push(drawNode(xs[i], 50, (view.imagesA && view.imagesA[i]) || `${c}₁`, 'shape'));
    parts.push(drawNode(xs[i], 158, (view.imagesB && view.imagesB[i]) || `${c}₂`, 'apex'));
    parts.push(`<circle class="k-dot" cx="${f1(xs[i])}" cy="24" r="3.6" fill="${hue(i)}"/>` +
               `<text class="k-type" x="${f1(xs[i])}" y="16" text-anchor="middle">${esc(c)}</text>`);
  });

  parts.push('</svg>');
  return parts.join('');
}

export function htmlRivalFunctors(view) {
  const st = view.status || 'undecided';
  const brk = view.breakage ? `<p class="k-note k-obstruction-note">Naturality breaks on ${esc(view.breakage.arrow)}: ${esc(view.breakage.reason)}</p>` : '';
  return `<div class="k-proof-card ${esc(st)}">` +
         `<h5><span class="k-glyph">${GLYPH[st] || ''}</span>${esc(view.title || `${view.functorA || 'I₁'} ⇒ ${view.functorB || 'I₂'}`)} <em>${esc(st)}</em></h5>` +
         `<div class="k-figure">${svgRivalFunctors(view)}</div>` +
         (view.reason ? `<p class="k-note">${esc(view.reason)}</p>` : '') + brk + `</div>`;
}

// ---- 3. Sheaf Gluing and Čech H¹ Obstruction Diagram ----------------------------------------------------------------------
// view: {
//   type: 'sheaf_gluing',
//   title?, status: 'holds'|'fails'|'undecided',
//   patches: [{ name: string, section?: string }],
//   overlaps: [{ from: number, to: number, label?: string, obstructed?: boolean }],
//   globalSection?: string,
//   obstructionKind?: string,   // 'glued' | 'overlap_mismatch' | 'gluing_obstruction' | 'ambiguous_gluing' | 'cech_h1'
//   holonomy?: number,
//   reason?
// }
export function svgSheafGluing(view) {
  const patches = view.patches || [];
  const n = Math.max(1, patches.length);
  const w = 380, h = 260, cx = 190, cy = 132, R = 92;
  const status = view.status || 'undecided';
  const pos = patches.map((_, i) => {
    const a = -Math.PI / 2 + (2 * Math.PI * i) / n;
    return { x: cx + R * Math.cos(a), y: cy + R * Math.sin(a) };
  });

  const parts = [
    `<svg xmlns="http://www.w3.org/2000/svg" class="k-category k-proof-diagram ${esc(status)}" viewBox="0 0 ${w} ${h}" width="${w}" height="${h}" role="img" aria-label="${esc(view.title || 'sheaf gluing diagram')}">`,
  ];

  // Draw overlap chords between patches.
  (view.overlaps || []).forEach((ov) => {
    const p = pos[ov.from], q = pos[ov.to];
    if (!p || !q) return;
    const cls = ov.obstructed ? 'obstruction' : 'shape';
    const mx = (p.x + q.x) / 2, my = (p.y + q.y) / 2;
    parts.push(`<g class="k-arrow ${cls}"><path class="k-shaft" d="M${f1(p.x)} ${f1(p.y)} L${f1(q.x)} ${f1(q.y)}"${ov.obstructed ? ' stroke-dasharray="5 3"' : ''}/>` +
               (ov.label ? `<text class="k-name" x="${f1(mx)}" y="${f1(my - 6)}" text-anchor="middle">${esc(ov.label)}</text>` : '') + `</g>`);
  });

  // Draw central global section / obstruction badge.
  const centerLabel = status === 'holds' ? (view.globalSection || 'glued') : (view.holonomy !== undefined ? `H¹ ≠ 0 (${view.holonomy})` : 'no gluing');
  parts.push(`<g class="k-obj ${status === 'holds' ? 'apex' : 'obstruction'}">` +
             `<ellipse cx="${cx}" cy="${cy}" rx="46" ry="20"/>` +
             `<text x="${cx}" y="${cy + 5}" text-anchor="middle">${esc(centerLabel)}</text></g>`);

  // Draw patch nodes with local sections.
  patches.forEach((pt, i) => {
    const p = pos[i];
    const lbl = pt.section ? `${pt.name}: ${pt.section}` : pt.name;
    parts.push(`<g class="k-obj shape"><ellipse cx="${f1(p.x)}" cy="${f1(p.y)}" rx="46" ry="17"/>` +
               `<text x="${f1(p.x)}" y="${f1(p.y + 4)}" text-anchor="middle">${esc(lbl)}</text>` +
               `<circle class="k-dot" cx="${f1(p.x)}" cy="${f1(p.y + 19)}" r="3.2" fill="${hue(i)}"/></g>`);
  });

  parts.push('</svg>');
  return parts.join('');
}

export function htmlSheafGluing(view) {
  const st = view.status || 'undecided';
  return `<div class="k-proof-card ${esc(st)}">` +
         `<h5><span class="k-glyph">${GLYPH[st] || ''}</span>${esc(view.title || 'Sheaf Gluing')} <em>${esc(view.obstructionKind || st)}</em></h5>` +
         `<div class="k-figure">${svgSheafGluing(view)}</div>` +
         (view.reason ? `<p class="k-note">${esc(view.reason)}</p>` : '') + `</div>`;
}

// ---- 4. Parallel Procedural Paths (Commutativity / Noncommutativity) ------------------------------------------------------
// view: {
//   type: 'procedural_paths',
//   title?, status: 'holds'|'fails',
//   startState: string, endState: string,
//   pathA: string, pathB: string,
//   witness?: { input: string, outA: string, outB: string },
//   reason?
// }
export function svgProceduralPaths(view) {
  const w = 360, h = 165;
  const st = view.status || 'undecided';
  const sign = st === 'holds' ? '=' : '≠';
  const parts = [
    `<svg xmlns="http://www.w3.org/2000/svg" class="k-category k-proof-diagram ${esc(st)}" viewBox="0 0 ${w} ${h}" width="${w}" height="${h}" role="img" aria-label="${esc(view.title || 'procedural paths')}">`,
    // Upper curved arc (path A)
    `<g class="k-arrow shape"><path class="k-shaft" d="M 96 74 Q 180 18 264 74"/>` +
    `<path class="k-head" d="${arrowHead(264, 74, 0.52)}"/>` +
    `<text class="k-name" x="180" y="34" text-anchor="middle">${esc(view.pathA || 'p₁')}</text></g>`,
    // Lower curved arc (path B)
    `<g class="k-arrow ${st === 'fails' ? 'obstruction' : 'leg'}"><path class="k-shaft" d="M 96 92 Q 180 148 264 92"/>` +
    `<path class="k-head" d="${arrowHead(264, 92, -0.52)}"/>` +
    `<text class="k-name" x="180" y="142" text-anchor="middle">${esc(view.pathB || 'p₂')}</text></g>`,
    `<text class="k-commute-sign ${esc(st)}" x="180" y="89" text-anchor="middle">${esc(sign)}</text>`,
    drawNode(56, 83, view.startState || 'X', 'shape', 42, 18),
    drawNode(304, 83, view.endState || 'Y', 'apex', 42, 18),
    `</svg>`,
  ];
  return parts.join('');
}

export function htmlProceduralPaths(view) {
  const st = view.status || 'undecided';
  const wit = view.witness
    ? `<p class="k-note k-obstruction-note">Witness at ${esc(view.witness.input)}: ${esc(view.pathA)} ↦ ${esc(view.witness.outA)} ${st === 'holds' ? '=' : '≠'} ${esc(view.witness.outB)} ↤ ${esc(view.pathB)}.</p>`
    : '';
  return `<div class="k-proof-card ${esc(st)}">` +
         `<h5><span class="k-glyph">${GLYPH[st] || ''}</span>${esc(view.title || 'Procedural Order')} <em>${esc(st)}</em></h5>` +
         `<div class="k-figure">${svgProceduralPaths(view)}</div>` +
         (view.reason ? `<p class="k-note">${esc(view.reason)}</p>` : '') + wit + `</div>`;
}

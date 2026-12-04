// A declared language's sounds as the IPA charts them (International Phonetic Association 2015): consonants in a table of
// places by manners, the voiceless to the left of each cell and the voiced to the right; vowels on the trapezoid of height by
// backness, the unrounded to the left of each point and the rounded to the right. A phoneme whose features were declared rather
// than looked up is marked so. A family of languages as a tree joined by distance.

import { esc, textWidth } from './common.js';

export const PLACES = ['bilabial', 'labiodental', 'dental', 'alveolar', 'postalveolar', 'retroflex', 'alveolo-palatal', 'palatal', 'labial-velar', 'velar', 'uvular', 'pharyngeal', 'glottal'];
export const MANNERS = ['plosive', 'affricate', 'nasal', 'trill', 'tap', 'fricative', 'lateral fricative', 'approximant', 'lateral approximant'];
export const HEIGHTS = ['close', 'near-close', 'close-mid', 'mid', 'open-mid', 'near-open', 'open'];
export const BACKNESSES = ['front', 'central', 'back'];

export function htmlConsonants(inventory) {
  const cons = (inventory ?? []).filter((p) => p.consonant);
  const places = PLACES.filter((pl) => cons.some((p) => p.place === pl));
  const manners = MANNERS.filter((m) => cons.some((p) => p.manner === m));
  if (cons.length === 0) return '<p class="c-empty">No consonants are declared.</p>';
  const cell = (pl, m) => {
    const here = cons.filter((p) => p.place === pl && p.manner === m);
    const side = (v) => here.filter((p) => !!p.voiced === v).map((p) => `<span class="c-ph${p.declared ? ' c-declared' : ''}" title="${esc(`/${p.symbol}/ ${p.voiced ? 'voiced' : 'voiceless'} ${pl} ${m}${p.declared ? ', its features declared' : ''}`)}">${esc(p.symbol)}</span>`).join(' ');
    return `<td><span class="c-vl">${side(false)}</span><span class="c-vd">${side(true)}</span></td>`;
  };
  return `<table class="c-consonants"><thead><tr><th></th>${places.map((p) => `<th>${esc(p)}</th>`).join('')}</tr></thead><tbody>${manners.map((m) => `<tr><th>${esc(m)}</th>${places.map((pl) => cell(pl, m)).join('')}</tr>`).join('')}</tbody></table>`;
}

export function svgVowels(inventory, options = {}) {
  const vow = (inventory ?? []).filter((p) => !p.consonant);
  const w = options.width ?? 300, h = options.height ?? 220, pad = 26;
  // the trapezoid: the front edge slants, the back edge stands
  const corner = { tl: [pad, pad], tr: [w - pad, pad], br: [w - pad, h - pad], bl: [pad + (w - 2 * pad) * 0.45, h - pad] };
  const at = (height, back) => {
    const v = HEIGHTS.indexOf(height) / (HEIGHTS.length - 1), u = BACKNESSES.indexOf(back) / (BACKNESSES.length - 1);
    const xl = corner.tl[0] + (corner.bl[0] - corner.tl[0]) * v, xr = corner.tr[0];
    return [xl + (xr - xl) * u, pad + (h - 2 * pad) * v];
  };
  const shape = `<path class="c-trapezoid" d="M${corner.tl} L${corner.tr} L${corner.br} L${corner.bl} Z"/>`;
  const marks = vow.map((p) => {
    if (!HEIGHTS.includes(p.height) || !BACKNESSES.includes(p.backness)) return '';
    const [x, y] = at(p.height, p.backness);
    const dx = p.rounded ? 10 : -10;
    return `<g class="c-vowel${p.declared ? ' c-declared' : ''}"><circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="2.5"/><text x="${(x + dx).toFixed(1)}" y="${(y + 5).toFixed(1)}" text-anchor="middle">${esc(p.symbol)}</text><title>${esc(`/${p.symbol}/ ${p.height} ${p.backness} ${p.rounded ? 'rounded' : 'unrounded'}`)}</title></g>`;
  });
  const words = `<text class="c-tick-label" x="${pad}" y="14">front</text><text class="c-tick-label" x="${w - pad}" y="14" text-anchor="end">back</text>`;
  return `<svg class="c-vowels" viewBox="0 0 ${w} ${h}" width="${w}" height="${h}">${shape}${words}${marks.join('')}</svg>`;
}

// A dendrogram from the engine's tree: nodes with left and right children (−1 at a leaf), heights and members.
export function svgDendrogram(tree, options = {}) {
  const leaves = tree?.leaves ?? [], nodes = tree?.nodes ?? [];
  const row = 26, left = 16, label = Math.max(60, ...leaves.map((l) => textWidth(l, 12) + 10));
  const width = options.width ?? 420, height = Math.max(60, leaves.length * row + 24);
  if (nodes.length === 0) return `<svg class="c-tree-family" width="${width}" height="${height}"></svg>`;
  const root = nodes[nodes.length - 1], top = root.height || 1;
  const order = [];
  const walk = (i) => { const n = nodes[i]; if (n.left < 0) order.push(i); else { walk(n.left); walk(n.right); } };
  walk(nodes.length - 1);
  const yOf = new Map(order.map((i, k) => [i, 14 + k * row]));
  const x = (hgt) => left + ((top - hgt) / top) * (width - left - label);
  const marks = [];
  const place = (i) => {
    const n = nodes[i];
    if (n.left < 0) {
      marks.push(`<text class="c-leaf" x="${(x(0) + 6).toFixed(1)}" y="${(yOf.get(i) + 4).toFixed(1)}">${esc(leaves[i])}</text>`);
      return yOf.get(i);
    }
    const a = place(n.left), b = place(n.right), xh = x(n.height);
    const xa = x(nodes[n.left].height), xb = x(nodes[n.right].height);
    marks.push(`<path class="c-join" d="M${xa.toFixed(1)},${a.toFixed(1)} H${xh.toFixed(1)} V${b.toFixed(1)} H${xb.toFixed(1)}"><title>${esc(`joined at ${n.height.toFixed(3)}`)}</title></path>`);
    return (a + b) / 2;
  };
  place(nodes.length - 1);
  return `<svg class="c-tree-family" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}">${marks.join('')}<text class="c-caption" x="${left}" y="${height - 4}">joined by ${esc(tree.by ?? 'distance')}, UPGMA</text></svg>`;
}

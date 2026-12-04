// A sentence's constituent tree as the parser gave it (the linguistics domain's languages::parse): phrases above word classes
// above the words, the words in their order along the foot, each phrase centred over what it spans. layoutTree is arithmetic;
// svgTree returns markup.

import { esc, textWidth } from './common.js';

export function layoutTree(tree, options = {}) {
  const level = options.level ?? 46, gap = options.gap ?? 18, size = options.size ?? 13;
  const leaves = [];
  let depth = 0;
  const walk = (n, d) => {
    depth = Math.max(depth, d);
    if (n.leaf || !n.children || n.children.length === 0) { leaves.push(n); return; }
    for (const k of n.children) walk(k, d + 1);
  };
  walk(tree, 0);
  let x = gap;
  const at = new Map();
  for (const l of leaves) {
    const w = Math.max(textWidth(l.label, size), 24);
    at.set(l, { x: x + w / 2, w });
    x += w + gap;
  }
  const nodes = [], edges = [];
  const place = (n, d) => {
    if (at.has(n)) {
      const p = at.get(n);
      const node = { label: n.label, x: p.x, y: (depth + 1) * level, leaf: true, depth: d };
      nodes.push(node);
      return node;
    }
    const kids = n.children.map((k) => place(k, d + 1));
    const node = { label: n.label, x: (kids[0].x + kids[kids.length - 1].x) / 2, y: d * level + level * 0.6, leaf: false, depth: d, span: [n.begin, n.end] };
    nodes.push(node);
    for (const k of kids) edges.push({ a: node, b: k });
    return node;
  };
  place(tree, 0);
  return { nodes, edges, width: Math.max(x, 60), height: (depth + 1) * level + level * 0.5 };
}

export function svgTree(tree, options = {}) {
  if (!tree) return '<svg class="c-tree" width="0" height="0"></svg>';
  const L = layoutTree(tree, options);
  const lines = L.edges.map((e) => `<line class="c-tree-edge" x1="${e.a.x.toFixed(1)}" y1="${(e.a.y + 6).toFixed(1)}" x2="${e.b.x.toFixed(1)}" y2="${(e.b.y - 13).toFixed(1)}"/>`);
  const labels = L.nodes.map((n) => `<text class="${n.leaf ? 'c-tree-word' : 'c-tree-phrase'}" x="${n.x.toFixed(1)}" y="${n.y.toFixed(1)}" text-anchor="middle">${esc(n.label)}</text>`);
  return `<svg class="c-tree" viewBox="0 0 ${L.width.toFixed(0)} ${L.height.toFixed(0)}" width="${L.width.toFixed(0)}" height="${L.height.toFixed(0)}" role="img" aria-label="${esc(bracketedOf(tree))}">${lines.join('')}${labels.join('')}</svg>`;
}

export function bracketedOf(t) {
  if (!t) return '';
  if (t.leaf || !t.children || t.children.length === 0) return t.label;
  return `[${t.label} ${t.children.map(bracketedOf).join(' ')}]`;
}

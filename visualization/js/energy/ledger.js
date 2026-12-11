// Many accounts side by side (ADR 0223): what one verified result costs on each substrate, the primitive beside the whole and
// the floor beneath it, with the verdicts at the core and at the wall plug told by glyph and word; and the whole of each as the
// shares of its stages, so that what dominates can be seen across substrates. An item is {name, account, comparison?}.

import { LADDER, STAGE_INKS, STAGE_NAMES, decades, esc, joules, joulesInterval, mid, percent, verdict } from './account.js';

function open(width, height, what, cls) {
  return `<svg xmlns="http://www.w3.org/2000/svg" class="e-chart ${cls}" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}" role="img" aria-label="${esc(what)}">`;
}

export function svgAccounts(items, options = {}) {
  const rows = (items || []).filter((it) => it.account && it.account.total);
  if (!rows.length) return '';
  const width = options.width ?? 980, rowH = options.rowH ?? 30, labelW = options.labelW ?? 280, wordsW = 250, top = 40, bottom = 46;
  const plotW = width - labelW - wordsW - 16;
  const values = rows.flatMap((it) => [...it.account.total, ...it.account.core, ...(it.account.floor || [])]).filter((v) => v > 0);
  const [d0, d1] = decades(values, 3);
  const x = (v) => labelW + ((Math.log10(Math.max(v, 10 ** d0)) - d0) / (d1 - d0)) * plotW;
  const height = top + rows.length * rowH + bottom;
  let g = open(width, height, options.what ?? 'what one verified result costs on each substrate', 'e-accounts');
  g += `<text class="e-head" x="0" y="14">energy per verified result: the primitive alone (◆ in rose) and the whole at the wall plug (● on the dark band); the bar | is the physical floor</text>`;
  g += `<text class="e-head" x="${width}" y="30" text-anchor="end">against the digital baseline: at the core · at the plug</text>`;
  for (let d = d0; d <= d1; d += Math.max(1, Math.ceil((d1 - d0) / 10))) {
    const xx = x(10 ** d).toFixed(1);
    g += `<line class="e-grid" x1="${xx}" y1="${top - 6}" x2="${xx}" y2="${height - bottom + 4}"/><text class="e-tick" x="${xx}" y="${height - bottom + 18}" text-anchor="middle">${esc(joules(10 ** d))}</text>`;
  }
  g += `<text class="e-axis" x="${labelW + plotW / 2}" y="${height - 8}" text-anchor="middle">joules per verified result, on a logarithmic axis</text>`;
  rows.forEach((it, i) => {
    const a = it.account, y = top + i * rowH, cy = y + rowH / 2;
    const chosen = options.chosen != null && options.chosen === (it.key ?? i) ? ' e-chosen' : '';
    g += `<g class="e-row${chosen}" data-index="${i}">`;
    if (chosen) g += `<rect class="e-band-row" x="0" y="${y + 1}" width="${width}" height="${rowH - 2}"/>`;
    g += `<text class="e-label" x="0" y="${cy + 4}">${esc(it.name)}</text>`;
    if (a.core && a.core[1] > 0) {
      g += `<rect class="e-band" x="${x(a.core[0]).toFixed(1)}" y="${cy - 9}" width="${Math.max(1.5, x(a.core[1]) - x(a.core[0])).toFixed(1)}" height="6" fill="${STAGE_INKS.core}"/>`;
      g += `<path class="e-core-mark" d="M${x(mid(a.core)).toFixed(1)} ${cy - 11}l4 5l-4 5l-4 -5z" fill="${STAGE_INKS.core}"><title>${esc('the primitive: ' + joulesInterval(a.core))}</title></path>`;
    }
    g += `<rect class="e-whole" x="${x(a.total[0]).toFixed(1)}" y="${cy - 1}" width="${Math.max(1.5, x(a.total[1]) - x(a.total[0])).toFixed(1)}" height="8"><title>${esc('the whole: ' + joulesInterval(a.total))}</title></rect>`;
    g += `<circle class="e-dot" cx="${x(mid(a.total)).toFixed(1)}" cy="${cy + 3}" r="3.4" fill="var(--e-ink)"/>`;
    if (a.floor && a.floor[0] > 0) g += `<line class="e-floor" x1="${x(a.floor[0]).toFixed(1)}" y1="${cy - 11}" x2="${x(a.floor[0]).toFixed(1)}" y2="${cy + 9}"/>`;
    const c = it.comparison || {};
    const vc = verdict(c.core_verdict || 'unknown'), vw = verdict(c.verdict || 'unknown');
    const coreMissing = (a.missing || []).includes('core');
    const share = coreMissing ? 'missing' : a.core_share ? `${percent(a.core_share[0])}–${percent(a.core_share[1])}` : '';
    const provisional = c.standing === 'on what is declared' ? ' †' : '';  // the side it would turn against leaves stages undeclared
    g += `<text class="e-words" x="${width}" y="${cy + 4}" text-anchor="end">${esc(`core ${share} · ${vc.glyph} ${vc.word} · ${vw.glyph} ${vw.word}${provisional}`)}</text>`;
    g += '</g>';
  });
  return g + '</svg>';
}

export function svgShares(items, options = {}) {
  const rows = (items || []).filter((it) => it.account && it.account.stages);
  if (!rows.length) return '';
  const width = options.width ?? 980, rowH = options.rowH ?? 24, labelW = options.labelW ?? 280, top = 30, legendH = 46;
  const plotW = width - labelW - 60;
  const order = LADDER.slice().reverse();
  const height = top + rows.length * rowH + legendH;
  let g = open(width, height, options.what ?? 'the whole of each as the shares of its stages', 'e-shares');
  g += `<text class="e-head" x="0" y="14">each result's energy as the shares of its stages, at the midpoints of the declared figures; the core stands first</text>`;
  rows.forEach((it, i) => {
    const cy = top + i * rowH + rowH / 2;
    const parts = order.map((k) => it.account.stages.find((s) => s.stage === k)).filter((s) => s && s.present && s.mid > 0);
    const sum = parts.reduce((s, p) => s + p.mid, 0) || 1;
    g += `<g class="e-row" data-index="${i}"><text class="e-label" x="0" y="${cy + 4}">${esc(it.name)}</text>`;
    let at = labelW;
    for (const p of parts) {
      const w = (p.mid / sum) * plotW;
      g += `<rect class="e-slice${p.stage === 'core' ? ' e-core' : ''}" x="${at.toFixed(2)}" y="${cy - 8}" width="${Math.max(0, w).toFixed(2)}" height="16" fill="${STAGE_INKS[p.stage]}"><title>${esc(`${STAGE_NAMES[p.stage]}: ${percent(p.mid / sum)}`)}</title></rect>`;
      at += w;
    }
    const core = parts.find((p) => p.stage === 'core');
    g += `<text class="e-words" x="${width}" y="${cy + 4}" text-anchor="end">${esc(core ? percent(core.mid / sum) : '—')}</text></g>`;
  });
  let lx = 0, ly = top + rows.length * rowH + 18;
  for (const k of order) {
    const name = STAGE_NAMES[k] || k, w = 18 + name.length * 6.1;
    if (lx + w > width) { lx = 0; ly += 16; }
    g += `<rect x="${lx}" y="${ly - 9}" width="10" height="10" fill="${STAGE_INKS[k]}"/><text class="e-words" x="${lx + 14}" y="${ly}">${esc(name)}</text>`;
    lx += w + 10;
  }
  return g + '</svg>';
}

// Hardware and its surroundings drawn (ADR 0224), as markup that needs no page: a system of devices around a substrate, as
// the API's physical-computing engines answer its account (api/cpp/science/physical_computing/hardware.hpp), and the account
// as one of the system's variables is held at each value in turn.
//
//   svgSystem   the thermal zones as bands from the warmest to the coldest, each with its temperature and the heat arriving
//               in it per result; each device a card in its zone with its energy per result, its kind and the stage it books
//               to, the core ringed; a supply tied to what it feeds; a refrigerator's heat carried from the zone it cools to the
//               zone it rejects into, at the right edge; a fault told by a glyph and a word
//   svgSweep    the energy per result as one variable (the ambient temperature, a zone's temperature, a device's parameter)
//               is held at each value: the band of the account, the band attained where the account is an enclosure, the
//               total at the midpoints, and the largest stages at the midpoints
//
// Every number is also written in words beside its mark, and every device and stage is named: a hue never carries identity
// alone. The stages' inks are account.js's.

import { INKS } from '../dynamics/charts.js';
import { STAGE_INKS, STAGE_NAMES, esc, joules, joulesInterval, decades, mid } from './account.js';

function open(width, height, what, cls = '') {
  return `<svg xmlns="http://www.w3.org/2000/svg" class="e-chart ${cls}" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}" role="img" aria-label="${esc(what)}">`;
}

const kelvin = (t) => {
  if (!Array.isArray(t)) return `${+Number(t).toPrecision(4)} K`;
  const [lo, hi] = t.map((x) => +Number(x).toPrecision(4));
  return lo === hi ? `${lo} K` : `${lo} – ${hi} K`;
};

const clip = (s, n) => (s.length > n ? `${s.slice(0, n - 1)}…` : s);

// A variable's id in words: device.laser.efficiency → "laser: efficiency".
export function variableName(id) {
  const parts = String(id || '').split('.');
  const words = (s) => s.replaceAll('_', ' ');
  if (parts[0] === 'environment') return parts[1] === 'ambient_temperature' ? 'the ambient temperature' : `the environment's ${words(parts.slice(1).join('.'))}`;
  if (parts[0] === 'operation') return `the ${words(parts.slice(1).join('.'))}`;
  if (parts[0] === 'zone') return `the temperature of ${words(parts.slice(1, -1).join('.'))}`;
  if (parts[0] === 'device') return `${words(parts.slice(1, -1).join('.'))}: ${words(parts[parts.length - 1])}`;
  return words(id);
}

// ---- the system ----------------------------------------------------------------------------------------------------------

export function svgSystem(account, options = {}) {
  const devices = account?.devices || [];
  if (!devices.length) return '';
  const width = options.width ?? 760;
  const zones = [...(account.zones || [])].sort((a, b) => mid(b.temperature) - mid(a.temperature));
  const zoneOf = (d) => d.zone || 'room';
  for (const d of devices) if (!zones.some((z) => z.id === zoneOf(d))) zones.push({ id: zoneOf(d), title: zoneOf(d), temperature: [NaN, NaN], heat: [0, 0] });
  const label = 150, right = 62, cw = 178, ch = 64, gap = 10, pad = 12;
  const cols = Math.max(1, Math.floor((width - label - right + gap) / (cw + gap)));
  const head = 22;
  const bands = [];
  let y = head;
  for (const z of zones) {
    const here = devices.filter((d) => zoneOf(d) === z.id);
    const rows = Math.max(1, Math.ceil(here.length / cols));
    const h = rows * ch + (rows - 1) * gap + 2 * pad;
    bands.push({ z, here, y, h });
    y += h + 6;
  }
  const height = y + 4;
  const where = new Map();
  let g = open(width, height, options.what ?? 'the system of devices in its thermal zones', 'e-system');
  g += `<text class="e-head" x="0" y="14">the devices about the substrate in their thermal zones, from the warmest to the coldest; each card the energy of one verified result</text>`;
  // the zones' bands first, then the supplies' lines, then the cards over them, so that no line crosses a card's words
  let cards = '';
  for (const b of bands) {
    const z = b.z;
    g += `<g class="e-zone" data-zone="${esc(z.id)}"><rect class="e-zone-band" x="0" y="${b.y}" width="${width - right + 46}" height="${b.h}" rx="5"/>`;
    g += `<text class="e-label" x="10" y="${b.y + 20}">${esc(clip(z.title || z.id, 20))}</text>`;
    g += `<text class="e-words" x="10" y="${b.y + 36}">${esc(Number.isFinite(mid(z.temperature)) ? kelvin(z.temperature) : 'temperature not given')}</text>`;
    g += `<text class="e-note" x="10" y="${b.y + 51}">${esc(z.follows_ambient ? 'follows the ambient' : z.cooled_by ? `cooled by ${z.cooled_by}` : 'held')}</text>`;
    if (z.heat && (z.heat[0] > 0 || z.heat[1] > 0)) g += `<text class="e-note" x="10" y="${b.y + 65}">${esc(`heat in: ${joulesInterval(z.heat)}`)}</text>`;
    b.here.forEach((d, i) => {
      const cx = label + (i % cols) * (cw + gap), cy = b.y + pad + Math.floor(i / cols) * (ch + gap);
      where.set(d.id, { x: cx, y: cy });
      const ink = STAGE_INKS[d.stage] || INKS[6];
      const cls = ['e-card', d.stage === 'core' ? 'e-core-card' : '', d.fault ? 'e-fault' : '', d.present ? '' : 'e-absent', options.chosen === d.id ? 'e-chosen' : ''].filter(Boolean).join(' ');
      cards += `<g class="${cls}" data-device="${esc(d.id)}" data-zone-of="${esc(z.id)}"><rect class="e-card-face" x="${cx}" y="${cy}" width="${cw}" height="${ch}" rx="3"/>`;
      cards += `<rect x="${cx}" y="${cy}" width="5" height="${ch}" rx="2" fill="${ink}"/>`;
      cards += `<text class="e-label" x="${cx + 12}" y="${cy + 17}">${esc(clip(d.title || d.id, d.preset ? 17 : 25))}</text>`;
      const role = d.kind === 'refrigerator' ? `${d.cools || '?'} → ${d.rejects_to || 'room'}` : d.role ? d.role : '';
      cards += `<text class="e-note" x="${cx + 12}" y="${cy + 32}">${esc(clip(`${d.kind}${role ? ` (${role})` : ''} · ${(d.stage || '').replace('_', ' ')}`, 34))}</text>`;
      const words = d.fault ? `✗ ${clip(d.fault, 30)}` : !d.present ? 'nothing declared' : joulesInterval(d.total);
      cards += `<text class="e-words${d.fault ? ' e-wrong' : ''}" x="${cx + 12}" y="${cy + 50}">${esc(words)}</text>`;
      if (d.preset) cards += `<text class="e-grade" x="${cx + cw - 6}" y="${cy + 17}" text-anchor="end">${esc('preset')}</text>`;
      cards += '</g>';
    });
    g += '</g>';
  }
  // supplies tied to what they feed
  for (const d of devices) {
    if (!d.fed_by || !where.has(d.fed_by) || !where.has(d.id)) continue;
    const a = where.get(d.fed_by), b = where.get(d.id);
    const x1 = a.x + cw / 2, y1 = a.y + ch, x2 = b.x + cw / 2, y2 = b.y;
    const sameRow = Math.abs(a.y - b.y) < 1;
    const path = sameRow ? `M${a.x + cw} ${a.y + ch / 2} L${b.x} ${b.y + ch / 2}` : `M${x1} ${y1} C${x1} ${(y1 + y2) / 2} ${x2} ${(y1 + y2) / 2} ${x2} ${y2}`;
    g += `<path class="e-feed" d="${path}" data-feeds="${esc(d.fed_by)}→${esc(d.id)}"/>`;
  }
  g += cards;
  // refrigerators: heat carried up from the zone cooled to the zone rejected into
  let lane = 0;
  for (const d of devices) {
    if (d.kind !== 'refrigerator') continue;
    const from = bands.find((b) => b.z.id === d.cools), to = bands.find((b) => b.z.id === (d.rejects_to || 'room'));
    if (!from || !to) continue;
    const x = width - right + 14 + 18 * (lane++ % 3);
    const y1 = from.y + from.h / 2, y2 = to.y + to.h / 2;
    const room = Math.max(6, Math.floor((Math.abs(y2 - y1) - 16) / 5.2));
    g += `<g class="e-lift" data-device="${esc(d.id)}"><path class="e-heat" d="M${x} ${y1} L${x} ${y2 + (y2 < y1 ? 6 : -6)}"/>`;
    g += `<path class="e-heat-head" d="M${x - 4} ${y2 + (y2 < y1 ? 8 : -8)} L${x} ${y2} L${x + 4} ${y2 + (y2 < y1 ? 8 : -8)}"/>`;
    g += `<text class="e-note" x="${x - 4}" y="${(y1 + y2) / 2}" text-anchor="end" transform="rotate(-90 ${x - 4} ${(y1 + y2) / 2})">${esc(clip(`heat lifted by ${d.title || d.id}`, room))}</text></g>`;
  }
  return g + '</svg>';
}

// ---- the account swept over one variable --------------------------------------------------------------------------------

export function svgSweep(sweep, options = {}) {
  const pts = (sweep?.points || []).filter((p) => Number.isFinite(p.value));
  if (pts.length < 2) return '';
  const width = options.width ?? 760, height = options.height ?? 290, m = { l: 66, r: 190, t: 38, b: 42 };
  const w = width - m.l - m.r, h = height - m.t - m.b;
  const xs = pts.map((p) => p.value);
  const x0 = Math.min(...xs), x1 = Math.max(...xs);
  const logx = options.log ?? (x0 > 0 && x1 / x0 >= 20);
  const fx = (v) => (logx ? Math.log10(v) : v);
  const sx = (v) => m.l + ((fx(v) - fx(x0)) / (fx(x1) - fx(x0) || 1)) * w;
  const stageNames = Object.keys(pts[0].stages || {});
  const largest = stageNames.map((s) => [s, Math.max(...pts.map((p) => p.stages[s] || 0))]).filter(([, v]) => v > 0)
    .sort((a, b) => b[1] - a[1]).slice(0, options.stages ?? 3).map(([s]) => s);
  const values = pts.flatMap((p) => [p.total[0], p.total[1], p.mid, ...largest.map((s) => p.stages[s])]);
  const [d0, d1] = decades(values, 1);
  const sy = (e) => m.t + h - ((Math.log10(Math.max(e, 10 ** d0)) - d0) / (d1 - d0)) * h;
  const name = options.name ?? variableName(sweep.variable);
  let g = open(width, height, options.what ?? `the energy per result over ${name}`, 'e-sweep');
  g += `<text class="e-head" x="0" y="14">${esc(`energy per verified result as ${name} is held at each value in turn`)}</text>`;
  const ticks = logx ? decades(xs, 1) : null;
  const xticks = logx ? Array.from({ length: ticks[1] - ticks[0] + 1 }, (_, i) => 10 ** (ticks[0] + i)).filter((v) => v >= x0 && v <= x1)
    : Array.from({ length: 6 }, (_, i) => x0 + (i * (x1 - x0)) / 5);
  for (const v of xticks) g += `<line class="e-grid" x1="${sx(v).toFixed(1)}" y1="${m.t}" x2="${sx(v).toFixed(1)}" y2="${m.t + h}"/><text class="e-tick" x="${sx(v).toFixed(1)}" y="${m.t + h + 15}" text-anchor="middle">${esc(String(+v.toPrecision(3)))}</text>`;
  for (let d = d0; d <= d1; d++) g += `<line class="e-grid" x1="${m.l}" y1="${sy(10 ** d).toFixed(1)}" x2="${m.l + w}" y2="${sy(10 ** d).toFixed(1)}"/><text class="e-tick" x="${m.l - 6}" y="${(sy(10 ** d) + 4).toFixed(1)}" text-anchor="end">${esc(joules(10 ** d))}</text>`;
  g += `<text class="e-axis" x="${m.l + w / 2}" y="${height - 6}" text-anchor="middle">${esc(`${name}${options.unit ? ` (${options.unit})` : ''}`)}</text>`;
  const band = (lo, hi, cls, ink) => {
    const up = pts.map((p, i) => `${i ? 'L' : 'M'}${sx(p.value).toFixed(1)} ${sy(hi(p)).toFixed(1)}`).join(' ');
    const down = [...pts].reverse().map((p) => `L${sx(p.value).toFixed(1)} ${sy(lo(p)).toFixed(1)}`).join(' ');
    return `<path class="${cls}" d="${up} ${down} Z" fill="${ink}"/>`;
  };
  g += band((p) => p.total[0], (p) => p.total[1], 'e-band', INKS[0]);
  const enclosed = pts.some((p) => !p.exact);
  if (enclosed) g += band((p) => (p.inner || p.total)[0], (p) => (p.inner || p.total)[1], 'e-band e-attained', INKS[0]);
  const labels = [];
  const line = (f, cls, ink, label) => {
    const d = pts.map((p, i) => `${i ? 'L' : 'M'}${sx(p.value).toFixed(1)} ${sy(f(p)).toFixed(1)}`).join(' ');
    labels.push({ y: sy(f(pts[pts.length - 1])) + 4, ink, label });
    return `<path class="${cls}" d="${d}" stroke="${ink}"/>`;
  };
  for (const s of largest) g += line((p) => p.stages[s] || 0, 'e-curve e-stage-curve', STAGE_INKS[s], `${(STAGE_NAMES[s] || s).split(' (')[0]} ${joules(pts[pts.length - 1].stages[s])}`);
  g += line((p) => p.mid, 'e-curve', INKS[0], `the whole ${joules(pts[pts.length - 1].mid)}`);
  // the labels at the right, each at its curve's end, pushed apart where they would touch
  labels.sort((a, b) => a.y - b.y);
  for (let i = 1; i < labels.length; i++) labels[i].y = Math.max(labels[i].y, labels[i - 1].y + 13);
  const over = labels.length ? labels[labels.length - 1].y - (m.t + h + 4) : 0;
  if (over > 0) for (const l of labels) l.y -= over;
  for (const l of labels) g += `<text class="e-words" x="${m.l + w + 8}" y="${l.y.toFixed(1)}" fill="${l.ink}">${esc(l.label)}</text>`;
  if (enclosed) g += `<text class="e-note" x="0" y="29">${esc('the account is an enclosure at some values: the totals attained lie in the darker band, the lighter one bounds them')}</text>`;
  return g + '</svg>';
}

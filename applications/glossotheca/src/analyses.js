// Analyses (ADR 0215): what a corpus and its place say of the languages there, and of the relations among its people and things.
//
// The landscape: how many languages the corpus's items are in and how evenly (Hill's numbers of order 0, 1 and 2, observed and
// estimated at the sample's coverage, with Chao's bound on how many there are); the signs' languages against the census's shares of
// the languages used at home, each with its interval, so that a language seen on walls more or less than it is spoken at home is
// said, and a sign whose language its record does not say is counted as undetermined; and a language's items on a grid of cells
// with Moran's I, whether they gather. Vitality: UNESCO's nine factors as a profile a person declares, never summed, and EGIDS by
// its tree. Shift: Abrams and Strogatz's model of two languages, fitted to the census's three counts with what three observations
// cannot identify said, and run from parameters a person declares. Relational dynamics: a relational event model of the relations
// chosen (inertia, popularity, activity, nearness), fitted on a part of the record and judged on the rest; the lives of relations
// (how long one lasts, by Kaplan and Meier); and where relations stand on a grid at the clock's instant.

import { S, ensure, ask, nameOf, langName, readingBar, layerBody, day, iso, number, censusNames, short } from './common.js';
import { put } from '/visualization/js/toolbox/dom.js';

export function analysesView() {
  return { id: 'analyses', label: 'Analyses', draw };
}

const X = { part: 'landscape', kinds: ['sign'], language: '', census: 'Chinese languages: Mandarin', fix_a: true, a: 1.31, s: 0.45, c: 0.1,
  relations: ['visits'], statistics: ['inertia', 'popularity'], nearness: true, train: 0.8, lifeKinds: ['loves', 'likes', 'dislikes'], egids: {}, grades: Array(9).fill(null), model: null };
const FACTORS = ['Intergenerational transmission', 'Absolute number of speakers', 'Proportion of speakers in the population', 'Trends in existing language domains', 'Response to new domains and media',
  'Materials for education and literacy', 'Governmental and institutional attitudes and policies', 'Community members\' attitudes towards their own language', 'Amount and quality of documentation'];

async function draw(pane, ctx) {
  const { el, fill } = ctx;
  pane.classList.add('gl-view', 'gl-analyses');
  if (!ctx.project) return fill(pane, el('p', { class: 'note' }, 'No project is open.'));
  await ensure(ctx);
  ctx.here('the analyses');
  const redraw = () => ctx.show('analyses');
  const tabs = el('div', { class: 'gl-layers' }, el('span', { class: 'gl-label' }, 'Analysis'),
    ...[['landscape', 'The languages of the place'], ['vitality', 'Vitality'], ['shift', 'Shift'], ['dynamics', 'Relational dynamics']].map(([k, w]) =>
      el('button', { type: 'button', class: `key${X.part === k ? ' main' : ' edged'}`, onclick: () => { X.part = k; redraw(); } }, w)));
  const body = el('section', { class: 'gl-analysis' });
  fill(pane, readingBar(ctx, redraw), tabs, body);
  try {
    if (X.part === 'landscape') await landscape(ctx, body, redraw);
    else if (X.part === 'vitality') await vitality(ctx, body, redraw);
    else if (X.part === 'shift') await shift(ctx, body, redraw);
    else await dynamics(ctx, body, redraw);
  } catch (error) { put(body, el('p', { class: 'note wrong' }, error.message)); }
}

function table(ctx, head, rows) {
  const { el } = ctx;
  return el('table', { class: 'gl-table' }, el('thead', {}, el('tr', {}, head.map((h) => el('th', {}, h)))), el('tbody', {}, rows.map((r) => el('tr', {}, r.map((x, k) => el('td', { class: typeof x === 'number' || /^[−\d.,%\s[\]–-]+$/.test(String(x)) ? 'n' : '' }, typeof x === 'number' ? number(x) : x))))));
}

async function landscape(ctx, box, redraw) {
  const { el } = ctx;
  const kinds = [...new Set(S.corpus.items.map((i) => i.kind))].sort();
  const langs = [...new Set(S.corpus.items.flatMap((i) => i.languages || []))].sort();
  const choose = el('div', { class: 'gl-row' }, 'items of the kinds ', ...kinds.map((k) => el('label', { class: 'gl-check' }, el('input', { type: 'checkbox', checked: X.kinds.includes(k), onchange: (e) => { X.kinds = e.target.checked ? [...X.kinds, k] : X.kinds.filter((x) => x !== k); redraw(); } }), ` ${k}`)));
  const selection = { kinds: X.kinds, made: S.layer.generated || S.layer.invented };
  const census = {};
  const names = censusNames();
  if (S.census) for (const [id, cat] of Object.entries(names)) if (S.census.shares[cat] !== undefined) census[id] = S.census.shares[cat];
  const r = await ask(ctx, 'linguistics.landscape', { selection, census, language: X.language || langs.find((l) => l !== 'en' && l !== 'und') || '', resolution: 9, order: 1 });
  const d = r.diversity;
  put(box, el('h3', {}, 'How many languages, and how evenly'), choose,
    el('p', { class: 'small' }, `${d.items} items in ${Object.keys(d.counts).length} languages${d.undetermined ? `, and ${d.undetermined} whose record names no language, left out of the classes, since a language not said is no language` : ''}. Hill's numbers: q = 0 (how many) ${number(d.observed[0])}, q = 1 (exp of Shannon's entropy) ${number(d.observed[1])}, q = 2 (inverse Simpson) ${number(d.observed[2])}; estimated at full coverage ${d.estimate.map((v) => number(v)).join(', ')}; the sample's coverage ${number(d.coverage)}; Chao1 ${number(d.chao1.estimate)} [${number(d.chao1.lower)}, ${number(d.chao1.upper)}].`),
    table(ctx, ['language', 'items'], Object.entries(d.counts).sort((a, b) => b[1] - a[1]).map(([k, v]) => [langName(k), v])));
  if (r.visibility) {
    put(box, el('h3', {}, 'On the walls, against at home'),
      el('p', { class: 'small' }, 'Each language\'s share of the signs (with its 95% interval, Wilson) beside its share of the people stating a language used at home at the Census of 2021 in the place. A language on the walls more than at home is over-visible; less, under-visible. A sign whose record does not say its language may bear any: each language\'s share is then only bounded, up to its own signs with every undetermined one, and a census share inside the bound is read undetermined, since the record cannot say. The census counts one language a person, the main one at home: not the languages people read, nor those of visitors.'),
      table(ctx, ['language', 'signs', 'share of signs', 'interval', 'with the undetermined', 'at home (census)', 'reading'], r.visibility.map((v) => [langName(v.language), v.signs, `${(100 * v.share).toFixed(1)}%`, `[${(100 * v.lower).toFixed(1)}%, ${(100 * v.upper).toFixed(1)}%]`, v.undetermined ? `up to ${(100 * v.upper_bound).toFixed(1)}%` : '—', v.census === null ? '—' : `${(100 * v.census).toFixed(1)}%`, v.reading])));
  }
  if (r.field) {
    const f = r.field;
    put(box, el('h3', {}, `Where ${langName(f.language)} is found`),
      el('div', { class: 'gl-row' }, 'language ', el('select', { onchange: (e) => { X.language = e.target.value; redraw(); } }, langs.map((l) => el('option', { value: l, selected: l === f.language }, langName(l))))),
      el('p', { class: 'small' }, `${f.cells.length} cells of H3's resolution ${f.resolution} hold items; ${f.tested ? `Moran's I of its share ${number(f.moran.I)} (expected ${number(f.moran.expected)}), p ${number(f.moran.p_permutation)} by ${f.moran.permutations} permutations: ${f.moran.p_permutation < 0.05 ? (f.moran.I > f.moran.expected ? 'its items gather' : 'its items are spread apart more than by chance') : 'no pattern is shown'}` : 'too few cells to test whether they gather'}.`));
  }
}

async function vitality(ctx, box, redraw) {
  const { el } = ctx;
  const languages = S.corpus.entities.filter((e) => e.kind === 'language');
  put(box, el('h3', {}, 'A language\'s vitality, as a person declares it'),
    el('p', { class: 'small' }, 'Nothing here is read from the corpus: these are judgements a person makes and declares, with their source. UNESCO\'s Ad Hoc Expert Group (2003) gives nine factors, each graded 0 (none) to 5 (safe), to be read as a profile and never added up; EGIDS (Lewis and Simons 2010) places a language by a tree of questions.'));
  const grades = el('div', { class: 'gl-grades' }, FACTORS.map((f, k) => el('label', { class: 'gl-field' }, el('span', { class: 'gl-field-label' }, `${k + 1}. ${f}`),
    el('select', { onchange: (e) => { X.grades[k] = e.target.value === '' ? null : Number(e.target.value); } }, el('option', { value: '' }, 'not graded'), [0, 1, 2, 3, 4, 5].map((g) => el('option', { value: String(g), selected: X.grades[k] === g }, String(g)))))));
  const lang = el('select', {}, languages.map((l) => el('option', { value: l.id }, l.name)));
  const out = el('div');
  put(box, el('div', { class: 'gl-row' }, 'the language ', lang), grades, el('button', { type: 'button', class: 'key main', onclick: async () => {
    try {
      const r = await ctx.api('/api/ask', { method: 'POST', body: { op: 'linguistics.vitality', profile: { language: lang.value, grades: X.grades, source: 'declared on this page', date: new Date().toISOString().slice(0, 10) } } });
      out.replaceChildren(r.faults.length ? el('p', { class: 'note wrong' }, r.faults.map((f) => f.what).join('; ')) : null,
        el('p', {}, r.lowest < 0 ? 'No factor is graded.' : `Its weakest factors (graded ${r.lowest}): ${r.weakest.map((k) => FACTORS[k - 1]).join('; ')}. By transmission it is ${r.transmission}.`, r.missing.length ? ` Not graded: ${r.missing.length} factors.` : ''),
        el('p', { class: 'small' }, r.note));
    } catch (error) { out.replaceChildren(el('p', { class: 'note wrong' }, error.message)); }
  } }, 'Read the profile'), out);
  const Q = X.egids;
  const q = (key, label, options) => el('label', { class: 'gl-field' }, el('span', { class: 'gl-field-label' }, label), el('select', { onchange: (e) => { Q[key] = e.target.value === '' ? undefined : e.target.value === 'true' ? true : e.target.value === 'false' ? false : e.target.value; } },
    el('option', { value: '' }, '—'), options.map(([v, w]) => el('option', { value: String(v), selected: Q[key] === v }, w))));
  const eg = el('div');
  put(box, el('h4', {}, 'EGIDS, by its questions'),
    q('identity', 'What is its identity function?', [['historical', 'historical'], ['heritage', 'heritage'], ['home', 'home'], ['vehicular', 'vehicular']]),
    q('official', 'At what level is it official?', [['international', 'international'], ['national', 'national'], ['regional', 'regional'], ['none', 'none']]),
    q('all_parents_transmit', 'Do all parents pass it on to their children?', [[true, 'yes'], [false, 'no']]),
    q('literacy', 'Its literacy?', [['institutional', 'taught in institutions'], ['incipient', 'incipient'], ['none', 'none']]),
    q('youngest', 'Who are its youngest speakers?', [['children', 'children'], ['parents', 'parents\' generation'], ['grandparents', 'grandparents\''], ['great-grandparents', 'great-grandparents\''], ['none', 'none']]),
    el('button', { type: 'button', class: 'key main', onclick: async () => {
      try {
        const r = await ctx.api('/api/ask', { method: 'POST', body: { op: 'linguistics.vitality', answers: Q } });
        eg.replaceChildren(r.fault ? el('p', { class: 'note wrong' }, r.fault) : el('p', {}, el('b', {}, `${r.level} ${r.label}`), ` — by ${r.path.join(' → ')}`));
      } catch (error) { eg.replaceChildren(el('p', { class: 'note wrong' }, error.message)); }
    } }, 'Place it'), eg);
}

async function shift(ctx, box, redraw) {
  const { el } = ctx;
  put(box, el('h3', {}, 'Shift between two languages'),
    el('p', { class: 'small' }, 'Abrams and Strogatz (2003): the share x of speakers of a language grows as dx/dt = c[(1−x) xᵃ s − x (1−x)ᵃ (1−s)], s the language\'s status, a the curvature (1.31 in their fits), c a rate. Here x is the share of the people stating a language used at home who use the chosen one, against English only, summed over the SA2s about the corpus at the Censuses of 2011, 2016 and 2021. Three counts cannot identify three parameters: the engine says so, and the path drawn is a declared reading, not an estimate.'));
  if (!S.census) { put(box, el('p', { class: 'note' }, 'This corpus has no census of its place.')); return; }
  const cats = new Set();
  for (const s of S.census.series) for (const row of Object.values(s.years['2021'] || {})) if (row.name && !/Tot|not stated/i.test(row.name)) cats.add(row.name);
  const pick = el('select', { onchange: (e) => { X.census = e.target.value; redraw(); } }, [...cats].sort().map((k) => el('option', { value: k, selected: X.census === k }, k)));
  const obs = [];
  for (const y of ['2011', '2016', '2021']) {
    let lang = 0, eng = 0;
    for (const s of S.census.series) for (const row of Object.values(s.years[y] || {})) { if (row.name === X.census) lang += row.persons; if (row.name === 'Uses English only') eng += row.persons; }
    if (lang + eng > 0) obs.push({ t: Number(y), share: lang / (lang + eng), lang, eng });
  }
  put(box, el('div', { class: 'gl-row' }, 'the language ', pick, ' against English only'),
    table(ctx, ['census', `using ${X.census}`, 'using English only', 'share x'], obs.map((o) => [String(o.t), o.lang, o.eng, number(o.share, 4)])));
  if (obs.length < 2) return;
  const fit = await ctx.api('/api/ask', { method: 'POST', body: { op: 'linguistics.shift.fit', observations: obs.map(({ t, share }) => ({ t, share })), fix_a: X.fix_a, parameters: { a: X.a, s: X.s, c: X.c } } });
  const params = el('div', { class: 'gl-row' }, ...['a', 's', 'c'].map((k) => el('label', { class: 'gl-pick' }, `${k} `, el('input', { type: 'number', step: '0.01', value: X[k], class: 'gl-num', onchange: (e) => { X[k] = Number(e.target.value); redraw(); } }))));
  const times = Array.from({ length: 51 }, (_, k) => 2011 + k);
  const run = await ctx.api('/api/ask', { method: 'POST', body: { op: 'linguistics.shift.run', times, x0: obs[0].share, t0: obs[0].t, parameters: { a: X.a, s: X.s, c: X.c } } });
  put(box, el('p', {}, el('b', {}, fit.identified ? 'Identified' : 'Not identified'), `: ${String(fit.note).replace(/^(not )?identified:\s*/i, '').replace(/; the shares turn.*$/, '')}. The least squares reach s ${number(fit.parameters.s)}, c ${number(fit.parameters.c)} (rmse ${number(fit.rmse)}).`),
    fit.turns ? el('p', {}, el('b', {}, 'Outside the model'), ': the shares rise and fall, and no path of a one-dimensional autonomous flow does, whatever its parameters. Something the model leaves out moved them: arrivals and departures, a census taken in an unusual year, a change in how the question was answered.') : null,
    el('h4', {}, 'A path from declared parameters'), params, chart(ctx, run.path, obs),
    el('p', { class: 'small' }, `Fixed points: ${run.fixed_points.map((p) => `x = ${number(p.x)} ${p.stable ? 'stable' : 'unstable'}`).join('; ')}. With a above 1 the two states of one language alone are both stable and the interior point divides their basins: a share starting below it is lost, above it prevails, and the lower the status s the higher that point. The model knows nothing of migration, of schools or of a second language at home.`));
}

function chart(ctx, path, obs) {
  const { svg } = ctx;
  const W = 560, H = 200, L = 44, B = 24;
  const t0 = path[0][0], t1 = path[path.length - 1][0];
  const top = Math.max(0.05, ...path.map((p) => p[1]), ...obs.map((o) => o.share)) * 1.1;
  const x = (t) => L + ((t - t0) / (t1 - t0)) * (W - L - 10), y = (v) => H - B - (v / top) * (H - B - 10);
  return svg('svg', { class: 'gl-chart', viewBox: `0 0 ${W} ${H}`, width: W, height: H },
    svg('line', { class: 'gl-axis', x1: L, y1: H - B, x2: W - 10, y2: H - B }), svg('line', { class: 'gl-axis', x1: L, y1: 10, x2: L, y2: H - B }),
    ...[t0, 2016, 2021, 2031, 2041, 2051, t1].filter((t) => t >= t0 && t <= t1).map((t) => svg('text', { class: 'gl-tick', x: x(t), y: H - 6, 'text-anchor': 'middle' }, String(t))),
    svg('text', { class: 'gl-tick', x: L - 6, y: y(top / 1.1) + 4, 'text-anchor': 'end' }, `${(100 * top / 1.1).toFixed(0)}%`), svg('text', { class: 'gl-tick', x: L - 6, y: y(0) + 4, 'text-anchor': 'end' }, '0'),
    svg('path', { class: 'gl-path', d: path.map((p, k) => `${k ? 'L' : 'M'}${x(p[0]).toFixed(1)},${y(p[1]).toFixed(1)}`).join('') }),
    ...obs.map((o) => svg('circle', { class: 'gl-obs', cx: x(o.t), cy: y(o.share), r: 4 }, svg('title', {}, `${o.t}: ${(100 * o.share).toFixed(2)}%`))));
}

async function dynamics(ctx, box, redraw) {
  const { el, svg } = ctx;
  const kinds = [...new Set(S.corpus.attestations.map((a) => a.relation))].sort();
  const checks = (list, set, all) => all.map((k) => el('label', { class: 'gl-check' }, el('input', { type: 'checkbox', checked: list.includes(k), onchange: (e) => { set(e.target.checked ? [...list, k] : list.filter((x) => x !== k)); redraw(); } }), ` ${k}`));
  put(box, el('h3', {}, 'A relational event model'),
    el('p', { class: 'small' }, 'Each attestation that a relation holds at an instant is an event; at each, the model says how likely each pair of subject and object was to be the one, from what had happened before (Butts 2008): inertia (the pair\'s own past), popularity (the object\'s), activity (the subject\'s), recency (how lately the pair last met), and nearness, −log(1 + d / 1 km) between their places. It is fitted on the first part of the record and judged on the rest by the rank it gave each later event among every pair.'),
    el('div', { class: 'gl-row' }, 'relations ', ...checks(X.relations, (v) => { X.relations = v; }, kinds)),
    el('div', { class: 'gl-row' }, 'statistics ', ...checks(X.statistics, (v) => { X.statistics = v; }, ['inertia', 'popularity', 'activity', 'recency']),
      el('label', { class: 'gl-check' }, el('input', { type: 'checkbox', checked: X.nearness, onchange: (e) => { X.nearness = e.target.checked; redraw(); } }), ' nearness'),
      el('label', { class: 'gl-pick' }, ' fitted on the first ', el('select', { onchange: (e) => { X.train = Number(e.target.value); redraw(); } }, [[1, 'all'], [0.8, 'four fifths'], [0.6, 'three fifths']].map(([v, w]) => el('option', { value: String(v), selected: X.train === v }, w))), ' of the record')));
  if (X.relations.length) {
    try {
      const m = await ask(ctx, 'linguistics.dynamics.model', { relations: X.relations, statistics: X.statistics, nearness: X.nearness, train_share: X.train, layer: layerBody() });
      put(box, table(ctx, ['statistic', 'β', 'standard error', 'z', 'p'], m.coefficients.map((k) => [k.name, number(k.beta), number(k.se), number(k.z), k.p < 0.001 ? '< 0.001' : number(k.p)])),
        el('p', { class: 'small' }, `${m.events} events fitted among ${m.senders.length} subjects and ${m.receivers.length} objects (the largest risk set ${m.largest_risk_set} pairs); log-likelihood ${number(m.log_likelihood, 6)} against ${number(m.null_log_likelihood, 6)} with no statistic${m.converged ? '' : '; it did not converge'}.`,
          m.held_out ? ` On the ${m.held_out.events} events held back, the mean reciprocal rank of what happened was ${number(m.held_out.mean_reciprocal_rank)} against ${number(m.held_out.uniform_reciprocal_rank)} for a uniform guess; ${(100 * m.held_out.within_5).toFixed(1)}% fell among the model's five likeliest pairs.` : ''),
        S.corpus.items.some((i) => i.origin === 'invented' && (i.note || '').includes('declared process')) ? el('p', { class: 'small gl-note' }, 'In the Melbourne template the visits were drawn by this model with inertia 1.0 and nearness 1.5: what it finds there is a check of the method, not a finding about anyone.') : null);
    } catch (error) { put(box, el('p', { class: 'note wrong' }, error.message)); }
  }
  put(box, el('h3', {}, 'How long relations last'), el('div', { class: 'gl-row' }, 'relations ', ...checks(X.lifeKinds, (v) => { X.lifeKinds = v; }, kinds)));
  try {
    const lv = await ask(ctx, 'linguistics.dynamics.lives', { record_end: iso(S.range.to), relations: X.lifeKinds, layer: layerBody() });
    const s = lv.survival;
    const W = 520, H = 170, L = 40, B = 22, T = Math.max(30, ...s.days.filter(Number.isFinite));
    const x = (d) => L + (d / T) * (W - L - 10), y = (p) => H - B - p * (H - B - 10);
    let path = `M${x(0)},${y(1)}`, prev = 1;
    s.days.forEach((d, k) => { path += ` L${x(d).toFixed(1)},${y(prev).toFixed(1)} L${x(d).toFixed(1)},${y(s.survival[k]).toFixed(1)}`; prev = s.survival[k]; });
    put(box, svg('svg', { class: 'gl-chart', viewBox: `0 0 ${W} ${H}`, width: W, height: H }, svg('line', { class: 'gl-axis', x1: L, y1: H - B, x2: W - 10, y2: H - B }), svg('line', { class: 'gl-axis', x1: L, y1: 10, x2: L, y2: H - B }),
      svg('path', { class: 'gl-path', d: path }), svg('text', { class: 'gl-tick', x: L - 6, y: y(1) + 4, 'text-anchor': 'end' }, '1'), svg('text', { class: 'gl-tick', x: L - 6, y: y(0) + 4, 'text-anchor': 'end' }, '0'),
      svg('text', { class: 'gl-tick', x: W - 10, y: H - 6, 'text-anchor': 'end' }, `${number(T)} days`)),
    el('p', { class: 'small' }, `${lv.lives.length} lives, ${lv.lives.filter((l) => l.ended).length} ended and the rest still holding when the record ends (censored); the median life ${s.median_days === null ? 'is not reached' : `${number(s.median_days)} days`} (Kaplan and Meier).`),
    table(ctx, ['relation', 'began', 'days', ''], lv.lives.slice(0, 20).map((l) => [`${nameOf(l.key.subject)} ${l.key.relation} ${nameOf(l.key.object)}`, day(l.start), l.days, l.ended ? 'ended' : 'holding'])));
  } catch (error) { put(box, el('p', { class: 'note wrong' }, error.message)); }
  put(box, el('h3', {}, `Where relations stand at ${day(S.at)}`));
  try {
    const f = await ask(ctx, 'linguistics.dynamics.field', { at: iso(S.at), resolution: 9, relations: X.relations, layer: layerBody() });
    put(box, el('p', { class: 'small' }, `${f.cells.length} cells of H3's resolution ${f.resolution} hold the objects of relations read then; ${f.tested ? `Moran's I ${number(f.moran.I)} (expected ${number(f.moran.expected)}), p ${number(f.moran.p_permutation)}` : 'too few to test whether they gather'}.`),
      table(ctx, ['cell', 'centre', 'relations'], f.cells.sort((a, b) => b.relations - a.relations).slice(0, 12).map((c) => [c.cell, `${c.lat.toFixed(4)}, ${c.lon.toFixed(4)}`, c.relations])));
  } catch (error) { put(box, el('p', { class: 'note wrong' }, error.message)); }
}

// Checks of the corpus drawings (visualization/js/corpus), ADR 0215. A gloss's pieces are told apart (labels with their persons,
// separators, lexical glosses) and set as the Leipzig rules print them, the labels in small capitals, the translation in quotation
// marks, a translation put together from the glosses said to be; the plain gloss aligns each word over its segments and glosses. A
// constituent tree lays its words in their order, none on another, each phrase centred over what it spans, and reads back as the
// bracketing it was given. Relations at an instant stand by place where every entity has one and on two rings otherwise, agents
// within; each arc's state is told by its line and in words; words on arcs are left out where they could not be read; things at one
// place are spread apart; nothing is drawn for nothing read, and that is said. A relation's life has a bar for each span, a glyph
// for each attestation and the instant marked. Ticks are years, months or days as the span asks, in order. A language's
// consonants are charted voiceless to the left and voiced to the right in the IPA's order of places; its vowels rounded to the right
// of their points; a family's tree joins n languages in n − 1 joins. A sound's envelope keeps the largest magnitude of each run; an
// anchored span lies where its times say; a region scales with its image. A corpus in time has a lane for each language and a glyph
// for each origin. Called by run-tests.mjs; it imports nothing of Node, so that it runs in a page too.

import * as C from '../js/corpus/index.js';

const count = (s, re) => (String(s).match(re) || []).length;
const near = (a, b, e = 1e-6) => Math.abs(a - b) <= e;

export function corpusChecks({ assert }) {
  // ---- glosses ----
  const pieces = C.glossPieces('3SG-love=PST.PL');
  assert('corpus: a gloss\'s pieces are labels with their persons, separators and lexical glosses',
    pieces.map((p) => `${p.kind}:${p.text}`).join(' ') === 'label:3SG separator:- lexical:love separator:= label:PST separator:. label:PL',
    JSON.stringify(pieces));
  const g = { text: 'Mi ola ne irema.', words: ['Mi', 'ola', 'ne', 'irema'], segmented: ['mi', 'ola', 'ne', 'irema'], glosses: ['1SG', 'love', 'PROX', 'art'], translation: 'I love this art.', language: 'telari' };
  const html = C.htmlInterlinear(g, { languageName: 'Telari', number: 3 });
  assert('corpus: interlinear glosses in a column a word, labels in small capitals written small, the translation in quotation marks',
    count(html, /class="c-igt-col"/g) === 4 && /<span class="c-sc">1sg<\/span>/.test(html) && /<span class="c-sc">prox<\/span>/.test(html) && /‘I love this art\.’/.test(html) && /\(3\)/.test(html) && !/c-igt-lit/.test(html), html);
  assert('corpus: a translation put together from the glosses is said to be', /put together from the glosses/.test(C.htmlInterlinear({ ...g, literal: true })));
  const plain = C.textInterlinear(g).split('\n');
  const col = (line, k) => { let at = 0; const ws = line.split(/(\s{2,})/); for (let i = 0; i < 2 * k; i++) at += [...ws[i]].length; return at; };
  assert('corpus: the plain gloss aligns each word over its segments and its gloss',
    plain.length === 4 && [1, 2, 3].every((k) => col(plain[0], k) === col(plain[1], k) && col(plain[1], k) === col(plain[2], k)) && plain[3] === '‘I love this art.’', plain.join(' | '));
  assert('corpus: what is drawn is escaped', C.esc('<a href="x">&\'') === '&lt;a href=&quot;x&quot;&gt;&amp;&#39;' && /&lt;b&gt;/.test(C.htmlInterlinear({ words: ['<b>'], glosses: ['x'] })));

  // ---- trees ----
  const leaf = (label, i) => ({ label, leaf: true, begin: i, end: i + 1 });
  const tree = { label: 'S', begin: 0, end: 4, children: [{ label: 'PRO', begin: 0, end: 1, children: [leaf('Mi', 0)] }, { label: 'VP', begin: 1, end: 4, children: [{ label: 'V', begin: 1, end: 2, children: [leaf('ola', 1)] }, { label: 'NP', begin: 2, end: 4, children: [{ label: 'DET', begin: 2, end: 3, children: [leaf('ne', 2)] }, { label: 'N', begin: 3, end: 4, children: [leaf('irema', 3)] }] }] }] };
  const L = C.layoutTree(tree);
  const words = L.nodes.filter((n) => n.leaf).sort((a, b) => a.x - b.x);
  const kidsOf = (n) => L.edges.filter((e) => e.a === n).map((e) => e.b).sort((a, b) => a.x - b.x);
  assert('corpus: a tree lays its words in their order along one foot, none on another',
    words.map((w) => w.label).join(' ') === 'Mi ola ne irema' && words.every((w) => w.y === words[0].y) && words.every((w, i) => i === 0 || w.x - words[i - 1].x > 20), words.map((w) => `${w.label}@${w.x}`).join(' '));
  assert('corpus: each phrase is centred over what it spans and stands above it',
    L.nodes.filter((n) => !n.leaf).every((n) => { const k = kidsOf(n); return near(n.x, (k[0].x + k[k.length - 1].x) / 2) && k.every((c) => c.y > n.y); }));
  assert('corpus: a tree reads back as the bracketing it was given, and says it to a reader of the page',
    C.bracketedOf(tree) === '[S [PRO Mi] [VP [V ola] [NP [DET ne] [N irema]]]]' && /aria-label="\[S \[PRO Mi\]/.test(C.svgTree(tree)) && /width="0"/.test(C.svgTree(null)));

  // ---- relations at an instant ----
  const ents = [
    { id: 'ana', kind: 'person', name: 'Ana', place: { lat: -37.8164, lon: 144.9692 } },
    { id: 'ben', kind: 'person', name: 'Ben', place: { lat: -37.8164, lon: 144.9692 } },
    { id: 'art', kind: 'artwork', name: 'A mural', place: { lat: -37.8150, lon: 144.9700 } },
    { id: 'en', kind: 'language', name: 'English' },
  ];
  const edge = (relation, subject, object, state, by_inertia = false) => ({ relation, subject, object, reading: { state, by_inertia }, standing: 'attested' });
  const placed = [edge('loves', 'ana', 'art', 'holds'), edge('loves', 'ben', 'art', 'contested')];
  const P = C.layoutRelations(placed, ents, { width: 600, height: 400 });
  const at = Object.fromEntries(P.nodes.map((n) => [n.id, n]));
  assert('corpus: where every entity has a place the relations stand by place, north up, and two at one place are spread apart',
    P.placed && at.art.y < Math.min(at.ana.y, at.ben.y) + 18 && Math.hypot(at.ana.x - at.ben.x, at.ana.y - at.ben.y) > 20, JSON.stringify(P.nodes.map((n) => [n.id, Math.round(n.x), Math.round(n.y)])));
  const mixed = [...placed, edge('speaks', 'ana', 'en', 'holds', true)];
  const M = C.layoutRelations(mixed, ents, { width: 600, height: 400 });
  const r = (n) => Math.hypot((n.x - 300) / 300, (n.y - 200) / 200);
  const inner = M.nodes.filter((n) => n.entity.kind === 'person'), outer = M.nodes.filter((n) => n.entity.kind !== 'person');
  assert('corpus: otherwise agents stand on an inner ring and what they relate to on an outer one, each with the angle its name is written by',
    !M.placed && Math.max(...inner.map(r)) < Math.min(...outer.map(r)) && M.nodes.every((n) => Number.isFinite(n.angle)), JSON.stringify(M.nodes.map((n) => [n.id, r(n).toFixed(2)])));
  const svg = C.svgRelations(mixed, ents, { at: Date.UTC(2026, 5, 1) / 1000 });
  assert('corpus: each arc\'s state is told by its line and in words, with its kind\'s hue named in the legend',
    count(svg, /class="c-rel s-/g) === 3 && /s-contested[^>]*stroke-dasharray="2 3"/.test(svg) && /s-inertia[^>]*stroke-dasharray="6 4"/.test(svg) && /Ben loves A mural: contested/.test(svg) && /Ana speaks English: holds, by inertia/.test(svg)
    && /<text x="28" y="4">loves<\/text>/.test(svg) && /read at 2026-06-01/.test(svg), svg.slice(0, 400));
  assert('corpus: the words on arcs are written where few, and left to each arc\'s title where many',
    count(svg, /class="c-rel-word"/g) === 3 && count(C.svgRelations(Array.from({ length: 30 }, (_, k) => edge('visits', 'ana', `w${k}`, 'holds')), ents), /class="c-rel-word"/g) === 0);
  assert('corpus: nothing is drawn for nothing read, and that is said', /No relation is read at this instant/.test(C.svgRelations([], ents)) && count(C.svgRelations([], ents), /c-rel s-/g) === 0);
  const bend = C.layoutRelations([edge('loves', 'ana', 'art', 'holds'), edge('likes', 'ana', 'art', 'holds')], ents);
  assert('corpus: two relations between one pair are bent apart', bend.arcs[0].bend === 0 && bend.arcs[1].bend === 1);
  assert('corpus: a state is read from an edge as holds, inertia or what the engine said', C.stateOf(edge('x', 'a', 'b', 'holds', true)) === 'inertia' && C.stateOf(edge('x', 'a', 'b', 'ended')) === 'ended' && C.stateOf({}) === 'none');

  // ---- a relation's life ----
  const y = (yr, m = 1) => Date.UTC(yr, m - 1, 1) / 1000;
  const life = { key: { relation: 'loves', subject: 'ana', object: 'art' }, standing: 'contested', spans: [{ start: y(2025, 3), end: y(2026, 3), state: 'holds' }, { start: y(2026, 3), end: y(2026, 6), state: 'contested' }, { start: y(2026, 6), end: null, state: 'holds' }],
    attestations: [{ id: 'a1', change: 'holds', valid: { start: y(2025, 3), end: y(2025, 3) }, grade: 'B', item: 'say-ana' }, { id: 'a2', change: 'denies', valid: { start: y(2026, 3), end: y(2026, 6) }, grade: 'B', admitted: false }] };
  const ls = C.svgLife(life, { at: y(2026, 9) });
  assert('corpus: a relation\'s life has a bar for each span, a glyph for each attestation, an open end, and the instant marked',
    count(ls, /class="c-span /g) === 3 && /c-span s-contested/.test(ls) && count(ls, /class="c-att/g) === 2 && /c-not-admitted/.test(ls) && />×</.test(ls) && /c-open/.test(ls) && /class="c-now"/.test(ls) && /ana loves art · contested/.test(ls), ls.slice(0, 300));
  assert('corpus: a life with nothing attesting it says so', /Nothing attests this relation/.test(C.svgLife({ spans: [], attestations: [] })));

  // ---- ticks ----
  const years = C.timeTicks(y(2011), y(2026), 8), months = C.timeTicks(y(2026, 1), y(2026, 8), 8), days = C.timeTicks(y(2026, 3), y(2026, 3) + 10 * 86400, 12);
  const ordered = (xs) => xs.every((t, i) => i === 0 || t.t > xs[i - 1].t);
  assert('corpus: ticks are years, months or days as the span asks, in order, at most as many as asked and within it',
    years.length <= 8 && years.every((t) => /^\d{4}$/.test(t.label)) && ordered(years) && months.every((t) => /^\d{4}-\d\d$/.test(t.label)) && months.length >= 5 && ordered(months)
    && days.every((t) => /^\d{4}-\d\d-\d\d$/.test(t.label)) && days.length === 10 && [...years, ...months].every((t) => t.t > y(2011) - 1) && C.timeTicks(5, 5).length === 0,
    JSON.stringify({ years, months: months.map((m) => m.label), days: days.length }));

  // ---- sounds and families ----
  const inv = [
    { symbol: 'p', consonant: true, place: 'bilabial', manner: 'plosive', voiced: false }, { symbol: 'b', consonant: true, place: 'bilabial', manner: 'plosive', voiced: true },
    { symbol: 'k', consonant: true, place: 'velar', manner: 'plosive', voiced: false }, { symbol: 's', consonant: true, place: 'alveolar', manner: 'fricative', voiced: false, declared: true },
    { symbol: 'i', consonant: false, height: 'close', backness: 'front', rounded: false }, { symbol: 'u', consonant: false, height: 'close', backness: 'back', rounded: true },
    { symbol: 'a', consonant: false, height: 'open', backness: 'front', rounded: false },
  ];
  const cons = C.htmlConsonants(inv);
  const heads = [...cons.matchAll(/<th>([a-z -]+)<\/th>/g)].map((m) => m[1]);
  assert('corpus: consonants are charted in the IPA\'s order of places and manners, voiceless to the left and voiced to the right, a declared one marked',
    heads.slice(0, 3).join(',') === 'bilabial,alveolar,velar' && heads.slice(3).join(',') === 'plosive,fricative' && /<span class="c-vl"><span class="c-ph"[^>]*>p<\/span><\/span><span class="c-vd"><span class="c-ph"[^>]*>b<\/span>/.test(cons) && /c-ph c-declared[^>]*>s</.test(cons), heads.join(','));
  const vow = C.svgVowels(inv, { width: 300, height: 220 });
  const pos = Object.fromEntries([...vow.matchAll(/<circle cx="([\d.]+)" cy="([\d.]+)"[^>]*\/><text x="([\d.]+)"[^>]*>(\w)</g)].map((m) => [m[4], { cx: +m[1], cy: +m[2], tx: +m[3] }]));
  assert('corpus: vowels stand on the trapezoid by height and backness, the rounded written to the right of their points',
    pos.u.tx > pos.u.cx && pos.i.tx < pos.i.cx && pos.a.cy > pos.i.cy && pos.u.cx > pos.i.cx && pos.a.cx > pos.i.cx, JSON.stringify(pos));
  const fam = { leaves: ['Telari', 'Lower Telari', 'Upper Telari'], by: 'ldnd', nodes: [{ left: -1, right: -1, height: 0 }, { left: -1, right: -1, height: 0 }, { left: -1, right: -1, height: 0 }, { left: 0, right: 1, height: 0.14 }, { left: 3, right: 2, height: 0.4 }] };
  const den = C.svgDendrogram(fam);
  assert('corpus: a family\'s tree names every language and joins n of them in n − 1 joins, by the distance said', count(den, /class="c-leaf"/g) === 3 && count(den, /class="c-join"/g) === 2 && /joined by ldnd, UPGMA/.test(den));
  assert('corpus: a language with no consonants declared says so', /No consonants are declared/.test(C.htmlConsonants([])));

  // ---- media ----
  const samples = new Float32Array(1000).map((_, i) => (i >= 500 && i < 600 ? (i % 2 ? -0.8 : 0.5) : 0.1 * Math.sin(i)));
  const env = C.envelope(samples, 10);
  assert('corpus: a sound\'s envelope keeps the largest magnitude of each run', env.length === 10 && near(env[5], 0.8, 1e-6) && env.every((v, k) => k === 5 || v <= 0.1 + 1e-9), env.join(','));
  const wave = C.svgWaveform(samples, 2, [{ item: 'say', label: 'say', t0: 0.5, t1: 1.0 }], { width: 400, height: 90 });
  const rect = wave.match(/<g class="c-anchor" data-item="say"><rect x="([\d.]+)" y="2" width="([\d.]+)"/);
  assert('corpus: an anchored span lies on the sound where its times say, with its item named and the duration given',
    rect && near(+rect[1], 100, 0.11) && near(+rect[2], 100, 0.11) && /2\.00 s/.test(wave) && count(wave, /M\d+\.5,/g) === 400, rect);
  const reg = C.svgRegions(1000, 500, [{ item: 'sign', box: [100, 50, 400, 100] }, { item: 'nothing' }], { width: 500 });
  assert('corpus: a region is drawn on its image at the image\'s scale, and an anchor with no box draws nothing',
    /viewBox="0 0 500.0 250.0"/.test(reg) && /<rect x="50.0" y="25.0" width="200.0" height="50.0"/.test(reg) && count(reg, /class="c-region"/g) === 1 && /xywh=pixel:100,50,400,100/.test(reg), reg);

  // ---- a corpus in time ----
  const items = [
    { id: 'i1', kind: 'utterance', languages: ['en'], origin: 'attested', when: { start: y(2025, 3) }, text: 'I love this art.' },
    { id: 'i2', kind: 'sign', languages: ['telari', 'en'], origin: 'invented', when: { start: y(2025, 4) }, text: 'Mira ola ne selu.' },
    { id: 'i3', kind: 'text', languages: ['telari'], origin: 'generated', when: { start: y(2025, 5) }, text: 'ena lumo ko kesis.' },
    { id: 'i4', kind: 'text', languages: ['en'], text: 'no time' },
  ];
  const lanes = C.lanesOf(items.filter((i) => i.when));
  const tl = C.svgTimeline(items, { names: { en: 'English', telari: 'Telari' }, at: y(2025, 4) });
  assert('corpus: a corpus in time has a lane for each language, the fullest first, a glyph for each origin, and items with no time left out',
    lanes.map(([k]) => k).join(',') === 'en,telari' && count(tl, /class="c-lane"/g) === 2 && />Telari</.test(tl) && /☆/.test(tl) && /◇/.test(tl) && /●/.test(tl) && !/i4/.test(tl) && /class="c-now"/.test(tl), lanes.map(([k, v]) => `${k}:${v.length}`).join(','));
  assert('corpus: a corpus with no time says so', /No item here has a time/.test(C.svgTimeline([items[3]])));
  const st = C.svgState([{ t: y(2025), holds: 2, contested: 0 }, { t: y(2026), holds: 5, contested: 1 }]);
  assert('corpus: the relational state over time is an area of relations holding and a line of those contested, its top the most held', /class="c-state-holds"/.test(st) && /class="c-state-contested"/.test(st) && />5</.test(st));
  assert('corpus: a name keeps its hue among the validated ten', C.HUES.length === 10 && C.hueOf('loves') === C.hueOf('loves') && C.hueOf('b', ['a', 'b']) === C.HUES[1]);
}

// Languages (ADR 0215): the languages a corpus declares, natural or constructed, each by its sounds, its spelling, the shapes of its
// syllables, its words with their etymologies, its affixes and a weighted grammar, whose digest names it. A language chosen is drawn
// as the IPA charts its sounds, its words and grammar laid out; a sentence typed is parsed into its tree and glossed after Leipzig,
// or refused with what could have come next; sentences are drawn from the grammar from a seed (the same seed, the same sentence,
// and the grammar's digest kept with it), kept as items drawn from a grammar if wished; new words are coined as its sounds allow;
// a daughter is derived by sound changes, each word's history kept; the corpus's languages are joined into a family by their
// distances. A new language is made, or one edited, in a form the engine reads: nothing the page writes is a language until the
// engine has read it and found no fault.

import { htmlConsonants, svgVowels, svgTree, svgDendrogram, htmlInterlinear } from '/visualization/js/corpus/index.js';
import { S, ensure, keep, language, entity, short, number, words } from './common.js';
import { put } from '/visualization/js/toolbox/dom.js';

export function languagesView() {
  return { id: 'languages', label: 'Languages', draw };
}

const V = { sentence: '', parsed: null, seed: 1, count: 6, drawn: null, coined: null, rules: 'k > x / V_\ns > ʃ / _i\na > ɑ / _#', derived: null, family: null, editing: null, checked: null };

const api = (ctx, op, body) => ctx.api('/api/ask', { method: 'POST', body: { op, ...body } });
const strip = (l) => { const x = { ...l }; delete x.digest; return x; };

async function draw(pane, ctx) {
  const { el, fill } = ctx;
  pane.classList.add('gl-view', 'gl-languages');
  if (!ctx.project) return fill(pane, el('p', { class: 'note' }, 'No project is open.'));
  await ensure(ctx);
  ctx.here('the languages');
  const c = S.corpus, redraw = () => ctx.show('languages');
  if (!S.language || !language(S.language)) S.language = c.languages[0]?.id || null;
  const picker = el('div', { class: 'gl-layers' },
    el('span', { class: 'gl-label' }, 'Language'),
    ...c.languages.map((l) => el('button', { type: 'button', class: `key${S.language === l.id && !V.editing ? ' main' : ' edged'}`, onclick: () => { S.language = l.id; Object.assign(V, { parsed: null, drawn: null, coined: null, derived: null, editing: null, checked: null }); redraw(); } },
      `${l.name}${l.constructed ? ' ✦' : ''}`)),
    el('button', { type: 'button', class: `key${V.editing === 'new' ? ' main' : ''}`, onclick: () => { V.editing = 'new'; V.checked = null; redraw(); } }, '＋ Make a language'),
    S.language ? el('button', { type: 'button', class: `key${V.editing === S.language ? ' main' : ''}`, onclick: () => { V.editing = S.language; V.checked = null; redraw(); } }, 'Edit this one') : null);
  if (V.editing) return fill(pane, picker, editor(ctx, V.editing === 'new' ? null : language(V.editing), redraw));
  if (!S.language) return fill(pane, picker, el('p', { class: 'note' }, 'This corpus declares no language yet. Make one: its sounds, its words and a grammar.'));
  const l = language(S.language);
  let check = null;
  try { check = await api(ctx, 'linguistics.language.check', { language: strip(l) }); } catch (error) { return fill(pane, picker, el('p', { class: 'note wrong' }, error.message)); }

  const head = el('header', { class: 'gl-head' },
    el('h2', {}, l.name, l.constructed ? el('span', { class: 'gl-tag' }, ' ✦ constructed') : null),
    el('p', { class: 'small' }, `${l.id}${l.codes?.length ? ` · ${l.codes.join(', ')}` : ''}${l.parent ? ` · a daughter of ${language(l.parent)?.name || l.parent} by ${l.changes.length} sound changes` : ''} · digest ${check.digest.slice(0, 16)}…`),
    l.source ? el('p', { class: 'small gl-note' }, l.source) : null,
    check.faults.length ? el('p', { class: 'note wrong' }, `${check.faults.length} faults: ${check.faults.slice(0, 6).map((f) => `${f.where}: ${f.what}`).join('; ')}`) : el('p', { class: 'gl-ok small' }, '✓ The engine finds no fault in its declaration.'));

  const sounds = el('section', { class: 'gl-sounds' }, el('h4', {}, 'Its sounds'));
  const cons = el('div'), vow = el('div');
  cons.innerHTML = htmlConsonants(l.inventory);
  vow.innerHTML = svgVowels(l.inventory, { width: 280, height: 200 });
  put(sounds, el('div', { class: 'gl-two-tight' }, cons, vow), el('p', { class: 'small' }, `Syllables: ${l.phonotactics.syllables.join(', ')}. Spelt by ${l.orthography.graphemes.length} graphemes${l.orthography.fold_case ? ', capitals read as small letters' : ''}.`));

  const lexicon = el('section', { class: 'gl-lexicon' }, el('h4', {}, `Its words (${l.lexicon.length})`),
    el('table', { class: 'gl-table' }, el('thead', {}, el('tr', {}, ['form', 'class', 'gloss', 'meaning', 'history'].map((h) => el('th', {}, h)))),
      el('tbody', {}, l.lexicon.map((e) => el('tr', {}, el('td', { class: 'gl-form' }, e.form), el('td', {}, e.category), el('td', { class: 'gl-sc' }, e.gloss), el('td', {}, e.meaning || ''),
        el('td', { class: 'small' }, e.etymology?.kind && e.etymology.kind !== 'unknown' ? `${e.etymology.kind}${e.etymology.source_entry ? ` from ${e.etymology.source_language}:${e.etymology.source_entry}` : ''}${e.etymology.changes?.length ? ` by ${e.etymology.changes.join('; ')}` : ''}` : ''))))),
    l.affixes.length ? el('p', { class: 'small' }, `Affixes: ${l.affixes.map((a) => `${a.position === 'prefix' ? `${a.form}-` : `-${a.form}`} ${a.gloss} (on ${a.categories.join(', ')})`).join('; ')}.`) : null);

  const grammar = el('section', { class: 'gl-grammar' }, el('h4', {}, 'Its grammar'),
    el('ol', { class: 'gl-productions' }, l.syntax.productions.map((p) => el('li', {}, el('code', {}, `${p.lhs} → ${p.rhs.join(' ')}`), el('span', { class: 'small' }, `  weight ${number(p.weight)}`)))),
    el('p', { class: 'small' }, `From ${l.syntax.start}. A word class with affixes (N+PL) asks for the word with them; a sentence drawn from it takes each production by its weight.`));

  // Parse.
  const parse = el('section', { class: 'gl-parse' }, el('h4', {}, 'Parse a sentence'));
  const input = el('input', { type: 'text', class: 'gl-sentence', value: V.sentence || (S.corpus.items.find((i) => (i.languages || []).includes(l.id))?.text || ''), placeholder: 'a sentence in the language', 'aria-label': 'A sentence to parse' });
  const go = async () => { V.sentence = input.value; try { V.parsed = await api(ctx, 'linguistics.language.parse', { language: strip(l), sentence: V.sentence }); } catch (error) { V.parsed = { error: error.message }; } redraw(); };
  input.addEventListener('keydown', (e) => { if (e.key === 'Enter') go(); });
  put(parse, el('div', { class: 'gl-row' }, input, el('button', { type: 'button', class: 'key main', onclick: go }, 'Parse')));
  if (V.parsed?.error) put(parse, el('p', { class: 'note wrong' }, V.parsed.error));
  else if (V.parsed?.accepts) {
    const t = el('div', { class: 'gl-tree' }), gl = el('div', { class: 'gl-igt' });
    t.innerHTML = svgTree(V.parsed.tree);
    gl.innerHTML = htmlInterlinear({ ...V.parsed.gloss, language: l.id }, { languageName: l.name });
    put(parse, t, gl, el('p', { class: 'small' }, `${V.parsed.bracketed} · log probability ${V.parsed.log_probability.toFixed(3)}${V.parsed.analyses.length > 1 ? ` · ${V.parsed.analyses.length} readings of its words` : ''}`));
  } else if (V.parsed) {
    put(parse, el('p', { class: 'note wrong' }, `Not a sentence of ${l.name}${V.parsed.faults.length ? `: ${V.parsed.faults.map((f) => `${f.where}: ${f.what}`).join('; ')}` : ''}.`),
      el('p', { class: 'small' }, `It reads as far as word ${V.parsed.furthest + 1}; what could have come there: ${V.parsed.expected.join(', ') || 'nothing'}.`));
  }

  // Draw sentences from the grammar.
  const gen = el('section', { class: 'gl-generate' }, el('h4', {}, 'Draw sentences from its grammar'));
  const seed = el('input', { type: 'number', value: V.seed, min: 0, class: 'gl-num', 'aria-label': 'The seed' }), count = el('input', { type: 'number', value: V.count, min: 1, max: 40, class: 'gl-num', 'aria-label': 'How many' });
  put(gen, el('div', { class: 'gl-row' }, 'from seed ', seed, ' draw ', count, ' ', el('button', { type: 'button', class: 'key main', onclick: async () => {
    V.seed = Number(seed.value), V.count = Number(count.value);
    try { V.drawn = await api(ctx, 'linguistics.language.generate', { language: strip(l), seed: V.seed, count: V.count }); } catch (error) { V.drawn = { error: error.message }; }
    redraw();
  } }, 'Draw')));
  if (V.drawn?.error || V.drawn?.fault) put(gen, el('p', { class: 'note wrong' }, V.drawn.error || V.drawn.fault));
  if (V.drawn?.sentences) put(gen, el('ol', { class: 'gl-drawn' }, V.drawn.sentences.map((s) => el('li', {}, el('i', {}, s.text), el('span', { class: 'small' }, ` ‘${s.gloss.glosses.join(' ')}’ · seed ${s.seed}`), ' ',
    el('button', { type: 'button', class: 'key', onclick: () => keepDrawn(ctx, l, s, redraw) }, 'keep as an item')))),
  el('p', { class: 'small' }, `Each carries the grammar's digest ${String(V.drawn.language_digest || '').slice(0, 12)}… and its seed: anyone with this grammar draws the same sentence again.`));

  // Coin words.
  const coin = el('section', { class: 'gl-coin' }, el('h4', {}, 'Coin words its sounds allow'), el('button', { type: 'button', class: 'key edged', onclick: async () => {
    try { V.coined = await api(ctx, 'linguistics.language.coin', { language: strip(l), count: 12, seed: V.seed }); } catch (error) { V.coined = { error: error.message }; }
    redraw();
  } }, 'Coin twelve'));
  if (V.coined?.words) put(coin, el('p', { class: 'gl-coined' }, V.coined.words.map((w) => el('span', { class: 'gl-form', title: `/${w.phonemes.join('')}/` }, w.form || `/${w.phonemes.join('')}/`)).flatMap((x) => [x, ' '])),
    el('p', { class: 'small' }, 'None is in its lexicon; each is a word its syllables allow. A word joins the lexicon only when someone gives it a meaning, in the editor.'));

  // Derive a daughter.
  const derive = el('section', { class: 'gl-derive' }, el('h4', {}, 'Derive a daughter by sound changes'));
  const rules = el('textarea', { rows: 4, class: 'gl-rules', 'aria-label': 'Sound changes, one a line, as a > b / context' });
  rules.value = V.rules;
  put(derive, rules, el('div', { class: 'gl-row' }, el('button', { type: 'button', class: 'key main', onclick: async () => {
    V.rules = rules.value;
    try { V.derived = await api(ctx, 'linguistics.language.derive', { language: strip(l), rules: V.rules.split('\n').map((x) => x.trim()).filter(Boolean), id: `${l.id}-d${Date.now() % 100000}`, name: `${l.name} (daughter)` }); } catch (error) { V.derived = { error: error.message }; }
    redraw();
  } }, 'Derive'), el('span', { class: 'small' }, ' One change a line: a > b, or a > b / V_ (between what), _# at a word\'s end, #_ at its start.')));
  if (V.derived?.error) put(derive, el('p', { class: 'note wrong' }, V.derived.error));
  else if (V.derived?.language) {
    const d = V.derived.language;
    const changed = d.lexicon.filter((e, k) => e.form !== l.lexicon[k]?.form);
    put(derive, V.derived.faults.length ? el('p', { class: 'note wrong' }, V.derived.faults.map((f) => `${f.where}: ${f.what}`).join('; ')) : null,
      el('p', { class: 'small' }, `${changed.length} of ${d.lexicon.length} words changed: `, changed.slice(0, 16).map((e) => `${l.lexicon.find((x) => x.id === e.id)?.form} → ${e.form}`).join(', '), changed.length > 16 ? ' …' : ''),
      el('div', { class: 'gl-row' }, 'name it ', el('input', { type: 'text', value: d.name, class: 'gl-name', onchange: (e) => { d.name = e.target.value; } }), ' ',
        el('button', { type: 'button', class: 'key main', onclick: () => keepLanguage(ctx, d, `derived from ${l.name} by ${d.changes.length} sound changes`, redraw) }, 'Keep it as a language of the corpus')));
  }

  // The family.
  const fam = el('section', { class: 'gl-family' }, el('h4', {}, 'The family of the corpus\'s languages'));
  if (c.languages.length >= 2) {
    try {
      const f = await api(ctx, 'linguistics.language.family', { languages: c.languages.map(strip) });
      const d = el('div');
      d.innerHTML = svgDendrogram({ ...f.tree, leaves: f.leaves.map((x) => language(x)?.name || x) }, { width: 420 });
      put(fam, d, el('table', { class: 'gl-table' }, el('thead', {}, el('tr', {}, ['', '', 'LDN', 'LDND', 'concepts', 'changes between'].map((h) => el('th', {}, h)))),
        el('tbody', {}, f.pairs.map((p) => el('tr', {}, el('td', {}, language(p.a)?.name || p.a), el('td', {}, language(p.b)?.name || p.b), el('td', { class: 'n' }, number(p.ldn)), el('td', { class: 'n' }, number(p.ldnd)),
          el('td', { class: 'n' }, p.concepts), el('td', { class: 'small' }, p.changes_between === null || p.changes_between === undefined ? 'not of one line' : Array.isArray(p.changes_between) ? (p.changes_between.join('; ') || 'none') : `${p.changes_between} sound change${p.changes_between === 1 ? '' : 's'}`))))),
      el('p', { class: 'small' }, 'Distances are the Levenshtein distance between the forms of each concept the two share (by gloss), normalised by length (LDN) and divided by the mean between unlike concepts (LDND, Wichmann et al. 2010); the tree joins by UPGMA.'));
    } catch (error) { put(fam, el('p', { class: 'note wrong' }, error.message)); }
  } else put(fam, el('p', { class: 'small' }, 'A family needs two languages: derive a daughter, or make another.'));

  fill(pane, picker, head, el('div', { class: 'gl-two wide' }, el('div', {}, sounds, lexicon, grammar), el('div', {}, parse, gen, coin, derive, fam)));
}

async function keepDrawn(ctx, l, s, redraw) {
  const ent = S.corpus.entities.find((e) => e.kind === 'language' && e.language === l.id);
  const lid = ent ? ent.id : l.id;
  // the same sentence is the same grammar at the same seed: kept once, whatever it was called
  const same = S.corpus.items.find((i) => i.origin === 'generated' && i.generator_digest === s.language_digest && i.seed === s.seed);
  if (same) { ctx.say(`That sentence (seed ${s.seed}) is already the item ${same.id}.`); return; }
  const taken = new Set([...S.corpus.items, ...S.corpus.entities, ...S.corpus.attestations].map((x) => x.id));
  let id = `${l.id}-seed-${s.seed}`;
  for (let k = 2; taken.has(id); k++) id = `${l.id}-seed-${s.seed}-${k}`;
  const sampler = S.corpus.entities.find((e) => e.kind === 'artificial_agent');
  await keep(ctx, (c) => {
    if (!ent) c.entities.push({ id: l.id, kind: 'language', name: l.name, language: l.id, axes: { status: l.constructed ? 'constructed' : 'living' } });
    c.items.push({ id, kind: 'text', languages: [lid], text: s.text, origin: 'generated', generator: l.id, generator_digest: s.language_digest, seed: s.seed, when: new Date().toISOString().replace(/\.\d+Z$/, 'Z'),
      glosses: [{ ...s.gloss, language: lid }], producers: sampler ? [{ entity: sampler.id, role: 'generator' }] : [], note: `drawn from the grammar of ${l.name} on this page` });
  }, 'kept a sentence drawn from a grammar', `${s.text} (seed ${s.seed})`);
  redraw();
}

async function keepLanguage(ctx, lang, note, redraw) {
  const l = strip(lang);
  await keep(ctx, (c) => {
    const k = c.languages.findIndex((x) => x.id === l.id);
    if (k >= 0) c.languages[k] = l; else c.languages.push(l);
    if (!c.entities.some((e) => e.kind === 'language' && e.language === l.id) && !c.entities.some((e) => e.id === l.id))
      c.entities.push({ id: l.id, kind: 'language', name: l.name, language: l.id, axes: { status: l.constructed ? 'constructed' : 'living' }, note });
  }, 'kept a language', `${l.name}: ${note}`);
  S.language = l.id;
  V.editing = null, V.derived = null, V.checked = null;
  redraw();
}

// The form in which a language is made or edited, and read by the engine before it is kept.
function editor(ctx, l, redraw) {
  const { el } = ctx;
  const lines = (xs) => xs.join('\n');
  const f = {
    id: el('input', { type: 'text', value: l?.id || '', placeholder: 'an id: lower case, no spaces', class: 'gl-name' }),
    name: el('input', { type: 'text', value: l?.name || '', placeholder: 'its name', class: 'gl-name' }),
    constructed: el('input', { type: 'checkbox', checked: l ? l.constructed : true }),
    source: el('input', { type: 'text', value: l?.source || '', placeholder: 'who made or described it, and from what', class: 'gl-wide' }),
    inventory: el('input', { type: 'text', value: l ? l.inventory.map((p) => p.symbol).join(' ') : 'p t k m n s l r a e i o u', class: 'gl-wide', 'aria-label': 'Its phonemes, by their IPA symbols' }),
    syllables: el('input', { type: 'text', value: l ? l.phonotactics.syllables.join(' ') : 'CV V', class: 'gl-wide', 'aria-label': 'The shapes of its syllables' }),
    labels: el('input', { type: 'text', value: l ? l.labels.join(' ') : '1SG 2SG 3SG PL PST', class: 'gl-wide', 'aria-label': 'Its grammatical labels' }),
    lexicon: el('textarea', { rows: 12, class: 'gl-code', 'aria-label': 'Its words, one a line: form | class | gloss | meaning' }),
    affixes: el('textarea', { rows: 3, class: 'gl-code', 'aria-label': 'Its affixes, one a line: id | form | gloss | classes | prefix or suffix' }),
    productions: el('textarea', { rows: 6, class: 'gl-code', 'aria-label': 'Its grammar, one production a line: A -> x y @weight' }),
  };
  f.lexicon.value = l ? lines(l.lexicon.map((e) => [e.form, e.category, e.gloss, e.meaning].join(' | '))) : 'mi | PRO | 1SG | I\nola | V | love | to love\nne | DET | PROX | this\nirema | N | art | a work of art';
  f.affixes.value = l ? lines(l.affixes.map((a) => [a.id, a.form, a.gloss, a.categories.join(' '), a.position].join(' | '))) : 'PL | s | PL | N | suffix';
  f.productions.value = l ? lines(l.syntax.productions.map((p) => `${p.lhs} -> ${p.rhs.join(' ')} @${p.weight}`)) : 'S -> PRO V NP @1\nNP -> DET N @2\nNP -> DET N+PL @1';
  const build = () => {
    const inv = f.inventory.value.trim().split(/\s+/).filter(Boolean);
    const old = new Map((l?.lexicon || []).map((e) => [e.form, e]));
    return {
      id: f.id.value.trim(), name: f.name.value.trim(), constructed: f.constructed.checked, source: f.source.value.trim(), codes: l?.codes || (f.constructed.checked ? ['qaa'] : []),
      parent: l?.parent || '', changes: l?.changes || [],
      inventory: inv, orthography: { graphemes: inv.map((p) => ({ grapheme: p, phonemes: [p] })), fold_case: true },
      phonotactics: { syllables: f.syllables.value.trim().split(/\s+/).filter(Boolean), classes: l?.phonotactics?.classes || {} },
      lexicon: f.lexicon.value.split('\n').map((x) => x.split('|').map((y) => y.trim())).filter((x) => x[0]).map(([form, category, gloss, meaning]) => {
        const was = old.get(form);
        return { id: was?.id || form, form, category: category || '', gloss: gloss || '', meaning: meaning || '', weight: was?.weight ?? 1, ...(was?.etymology?.kind ? { etymology: was.etymology } : {}) };
      }),
      affixes: f.affixes.value.split('\n').map((x) => x.split('|').map((y) => y.trim())).filter((x) => x[0]).map(([id, form, gloss, cats, position]) => ({ id, form, gloss, categories: (cats || '').split(/\s+/).filter(Boolean), position: position || 'suffix', slot: 0 })),
      syntax: { start: 'S', productions: f.productions.value.split('\n').map((x) => x.trim()).filter(Boolean) },
      labels: f.labels.value.trim().split(/\s+/).filter(Boolean),
    };
  };
  const out = el('div', { class: 'gl-checked' });
  const check = async () => {
    try {
      const r = await api(ctx, 'linguistics.language.check', { language: build() });
      V.checked = r;
      out.replaceChildren(r.faults.length ? el('p', { class: 'note wrong' }, `${r.faults.length} faults: `, r.faults.map((x) => `${x.where}: ${x.what}`).join('; '))
        : el('p', { class: 'gl-ok' }, `✓ The engine reads it and finds no fault. Its digest: ${r.digest.slice(0, 16)}…`),
      el('details', {}, el('summary', {}, 'Its declaration, as the engine writes it'), el('pre', { class: 'gl-doc' }, r.declaration)),
      r.faults.length ? null : el('button', { type: 'button', class: 'key main', onclick: () => keepLanguage(ctx, r.language, l ? 'edited' : 'made on this page', redraw) }, l ? 'Keep the edited language' : 'Keep it as a language of the corpus'));
    } catch (error) { out.replaceChildren(el('p', { class: 'note wrong' }, error.message)); }
  };
  const row = (label, input, help = '') => el('label', { class: 'gl-field' }, el('span', { class: 'gl-field-label' }, label), input, help ? el('span', { class: 'small' }, help) : null);
  return el('section', { class: 'gl-editor' }, el('h3', {}, l ? `Editing ${l.name}` : 'Making a language'),
    el('p', { class: 'small' }, 'A language is its sounds, the shapes of its syllables, its words, its affixes and its grammar. The engine reads what is written here, says what is wrong with it, and gives it a digest; it is kept only when it reads without fault.'),
    row('id', f.id), row('name', f.name), row('constructed', f.constructed, ' a language someone made, as against one described'), row('source', f.source),
    row('sounds', f.inventory, 'IPA symbols, spaced; each is spelt by its symbol'), row('syllables', f.syllables, 'C a consonant, V a vowel'), row('labels', f.labels, 'the glosses written in small capitals'),
    row('words', f.lexicon, 'form | class | gloss | meaning'), row('affixes', f.affixes, 'id | form | gloss | classes | prefix or suffix'), row('grammar', f.productions, 'A -> x y @weight; N+PL is a noun with the plural'),
    el('div', { class: 'gl-row' }, el('button', { type: 'button', class: 'key main', onclick: check }, 'Read it'), el('button', { type: 'button', class: 'key', onclick: () => { V.editing = null; redraw(); } }, 'Leave')), out);
}

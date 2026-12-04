// The corpus (ADR 0215): its items, found by what they are, in what language, from where they came, and by their words; an item
// opened in place with what it says, in its own words and glossed after Leipzig, the entities it mentions marked in its text, the
// relations it attests with how each stands, and the materials that hold it, heard and seen with the part the item lies in marked:
// a span of a recording on its waveform, a region of an image, a film with its region, a range of a transcription. Read as someone
// other than the archive's people, the corpus is what that reader may have, and what is withheld is said with the reason.

import { htmlInterlinear, svgWaveform, svgRegions } from '/visualization/js/corpus/index.js';
import {
  S, ensure, ask, keep, item, entity, material, attestationsOf, nameOf, langName, originOf, ORIGIN, CHANGE_WORDS, day, short, number, holdingUrl, words, layerBody,
} from './common.js';
import { put } from '/visualization/js/toolbox/dom.js';

export function corpusView() {
  return { id: 'corpus', label: 'Corpus', draw };
}

const F = { kind: '', language: '', origin: '', text: '', shown: 150 };
const READERS = {
  archive: { word: 'as the archive\'s people (all of it)' },
  anyone: { word: 'as anyone (the public)', reader: { id: 'anyone' } },
  family: { word: 'as a member of Ben\'s family', reader: { id: 'a cousin', roles: ['family'] } },
};

async function draw(pane, ctx) {
  const { el, fill } = ctx;
  pane.classList.add('gl-view', 'gl-corpus');
  if (!ctx.project) return fill(pane, el('p', { class: 'note' }, 'No project is open.'));
  await ensure(ctx);
  ctx.here('the corpus');
  const c = S.corpus;
  if (!c.items.length && !c.entities.length) return fill(pane, begin(ctx));

  // As a reader: the engine's view of the corpus for that reader at the instant, with what it withholds.
  let shown = c, withheld = {}, places = {}, notices = [];
  const R = READERS[S.reader] || READERS.archive;
  if (R.reader) {
    try {
      const v = await ask(ctx, 'linguistics.corpus.view', { reader: R.reader, at: new Date(S.at * 1000).toISOString() });
      shown = v.corpus, withheld = v.withheld, places = v.places, notices = v.notices;
    } catch (error) { ctx.say(error.message); }
  }
  const items = shown.items.filter((i) => (!F.kind || i.kind === F.kind) && (!F.language || (i.languages || []).includes(F.language)) && (!F.origin || (i.origin || 'attested') === F.origin)
    && (!F.text || `${i.text} ${Object.values(i.translations || {}).join(' ')}`.toLowerCase().includes(F.text.toLowerCase())));
  const kinds = [...new Set(c.items.map((i) => i.kind))].sort(), langs = [...new Set(c.items.flatMap((i) => i.languages || []))].sort((a, b) => langName(a).localeCompare(langName(b)));
  const redraw = () => ctx.show('corpus');
  const sel = (label, value, options, set) => el('label', { class: 'gl-pick' }, label, ' ', el('select', { onchange: (e) => { set(e.target.value); F.shown = 150; redraw(); } },
    el('option', { value: '', selected: !value }, 'any'), options.map(([v, w]) => el('option', { value: v, selected: v === value }, w))));
  const filters = el('div', { class: 'gl-filters' },
    el('input', { type: 'text', class: 'gl-search', placeholder: 'words in the text or a translation', value: F.text, 'aria-label': 'Find items by their words', onchange: (e) => { F.text = e.target.value; redraw(); } }),
    sel('kind', F.kind, kinds.map((k) => [k, k]), (v) => { F.kind = v; }),
    sel('language', F.language, langs.map((l) => [l, langName(l)]), (v) => { F.language = v; }),
    sel('origin', F.origin, Object.entries(ORIGIN).map(([k, [g, w]]) => [k, `${g} ${w}`]), (v) => { F.origin = v; }),
    el('label', { class: 'gl-pick' }, 'read ', el('select', { onchange: (e) => { S.reader = e.target.value; redraw(); } },
      Object.entries(READERS).map(([k, r]) => el('option', { value: k, selected: S.reader === k }, r.word)))));
  const list = el('ol', { class: 'gl-items' }, items.slice(0, F.shown).map((i) => {
    const [g, w] = originOf(i);
    return el('li', { class: `gl-item-row${S.item === i.id ? ' on' : ''}${i.origin === 'invented' ? ' invented' : ''}`, tabindex: 0, onclick: () => { S.item = i.id; redraw(); }, onkeydown: (e) => { if (e.key === 'Enter') { S.item = i.id; redraw(); } } },
      el('span', { class: 'gl-glyph', title: w }, g),
      el('span', { class: 'gl-row-text' }, short(i.text, 72) || el('i', {}, '(no text)')),
      el('span', { class: 'gl-row-meta' }, [i.kind, (i.languages || []).map(langName).join(', '), i.when ? day(i.when.start) : ''].filter(Boolean).join(' · ')));
  }));
  const more = items.length > F.shown ? el('button', { type: 'button', class: 'key edged', onclick: () => { F.shown += 300; redraw(); } }, `Show more (${items.length - F.shown} more)`) : null;
  const head = el('header', { class: 'gl-head' },
    el('h2', {}, c.name || 'The corpus'),
    el('p', { class: 'small' }, `${number(c.items.length)} items, ${number(c.entities.length)} entities, ${number(c.attestations.length)} attestations of relations, ${c.materials.length} materials, ${c.languages.length} declared languages.`,
      S.faults?.length ? el('span', { class: 'gl-faults' }, ` ${S.faults.length} faults: `, el('button', { type: 'button', class: 'key', onclick: () => faultsDialog(ctx) }, 'see them')) : el('span', { class: 'gl-ok' }, ' ✓ the engine finds no fault in it.')),
    R.reader ? el('p', { class: 'gl-reader-note' }, `Read ${R.word}: ${shown.items.length} of ${c.items.length} items.`, Object.keys(withheld).length ? ` ${Object.keys(withheld).length} withheld, each with its reason.` : '', notices.length ? ` Notices: ${notices.join('; ')}.` : '') : null);
  const chosen = S.item ? shown.items.find((i) => i.id === S.item) : null;
  const detail = el('section', { class: 'gl-detail' });
  if (S.item && !chosen && withheld[S.item]) put(detail, el('p', { class: 'note' }, `${S.item} is withheld from this reader: ${withheld[S.item]}.`));
  else if (chosen) await itemCard(ctx, detail, chosen, places[chosen.id]);
  else put(detail, el('p', { class: 'note' }, 'Choose an item to open it: its words, glosses, mentions, the relations it attests and the materials that hold it.'));
  fill(pane, head, filters, el('div', { class: 'gl-two' }, el('div', { class: 'gl-list' }, el('p', { class: 'small' }, `${items.length} items found${items.length > F.shown ? `, the first ${F.shown} listed` : ''}.`), list, more), detail));
}

function begin(ctx) {
  const { el } = ctx;
  const box = el('section', { class: 'gl-begin' }, el('h2', {}, 'An empty corpus'),
    el('p', {}, 'A corpus holds what people said, signed and wrote, each item at its time and place, with the materials that hold it and the relations it attests. Begin from a template a plug-in brings, or declare a language first in the Languages view.'));
  ctx.api('/api/templates').then((t) => {
    for (const x of t.templates) put(box, el('div', { class: 'gl-template' }, el('h3', {}, x.title), el('p', { class: 'small' }, x.about),
      el('button', { type: 'button', class: 'key main', onclick: async () => {
        ctx.say('Laying out the template…');
        try {
          const r = await ctx.api(`/api/projects/${encodeURIComponent(ctx.name)}/example`, { method: 'POST', body: { template: x.id } });
          ctx.log(`Laid out ${x.title}: ${r.counts.items} items, ${r.counts.entities} entities, ${r.counts.attestations} attestations, ${r.counts.materials} materials${r.faults.length ? `, ${r.faults.length} faults` : ''}.`);
          for (const n of r.notes || []) ctx.log(n);
          S.project = null;
          ctx.show('corpus');
        } catch (error) { ctx.say(error.message); }
      } }, 'Lay it out')));
  }).catch((error) => put(box, el('p', { class: 'note wrong' }, error.message)));
  return box;
}

function faultsDialog(ctx) {
  const { el } = ctx;
  ctx.say(S.faults.slice(0, 12).map((f) => `${f.where}: ${f.what}`).join(' · ') + (S.faults.length > 12 ? ` · and ${S.faults.length - 12} more` : ''));
}

// An item opened: its words, glosses, mentions, attestations and materials.
async function itemCard(ctx, box, i, placeShown) {
  const { el } = ctx;
  const [g, w] = originOf(i);
  const producers = (i.producers || []).map((p) => `${nameOf(p.entity)} (${p.role})`).join(', ');
  const text = el('p', { class: 'gl-text', lang: (i.languages || [])[0] || '' });
  // the text with each mention marked; mentions are ranges of code points
  const cps = [...(i.text || '')];
  const marks = [...(i.mentions || [])].sort((a, b) => a.begin - b.begin);
  let at = 0;
  for (const m of marks) {
    if (m.begin < at) continue;
    put(text, cps.slice(at, m.begin).join(''));
    put(text, el('mark', { class: 'gl-mention', title: `mentions ${nameOf(m.entity)} (${m.basis || 'no basis said'}, grade ${m.grade}${m.by ? `, by ${nameOf(m.by)}` : ''})`, tabindex: 0,
      onclick: () => { S.entity = m.entity; ctx.show('atlas'); } }, cps.slice(m.begin, m.end).join('')));
    at = m.end;
  }
  put(text, cps.slice(at).join(''));
  put(box, 
    el('header', { class: 'gl-card-head' },
      el('span', { class: `gl-origin o-${i.origin || 'attested'}` }, `${g} ${w}`),
      el('h3', {}, `${i.kind} ${i.id}`),
      el('p', { class: 'small' }, [(i.languages || []).map(langName).join(' and ') || 'no language said', i.when ? (i.when.text || day(i.when.start)) : 'no time', placeShown ? `place shown as ${placeShown}` : i.place && Number.isFinite(i.place.lat) ? `${i.place.lat.toFixed(5)}, ${i.place.lon.toFixed(5)} (±${i.place.radius || 0} m)` : 'no place'].join(' · '))),
    text,
    Object.entries(i.translations || {}).length ? el('p', { class: 'gl-translation' }, Object.entries(i.translations).map(([l, t]) => `‘${t}’ (${langName(l)})`).join(' ')) : null,
    producers ? el('p', { class: 'small' }, `Made by ${producers}.`) : null,
    i.origin === 'generated' ? el('p', { class: 'small gl-generated' }, `Drawn from the grammar of ${langName(i.generator)} at seed ${i.seed}; the grammar's digest ${String(i.generator_digest).slice(0, 16)}… says which grammar.`) : null,
    i.protocol ? el('p', { class: 'small' }, `Under the protocol “${S.corpus.protocols.find((p) => p.id === i.protocol)?.name || i.protocol}”.`) : null,
    i.note ? el('p', { class: 'small gl-note' }, i.note) : null);
  for (const gl of i.glosses || []) {
    const div = el('div', { class: 'gl-igt' });
    div.innerHTML = htmlInterlinear(gl, { languageName: langName(gl.language) });
    put(box, div);
  }
  // The relations this item attests, each with its standing now.
  const atts = attestationsOf(i.id);
  if (atts.length) {
    const rows = await Promise.all(atts.slice(0, 12).map(async (a) => {
      let reading = null;
      try { reading = await ask(ctx, 'linguistics.corpus.relation', { relation: a.relation, subject: a.subject, object: a.object, at: new Date(S.at * 1000).toISOString(), layer: layerBody() }); } catch { /* said below */ }
      const st = reading?.reading?.state || 'none';
      return el('li', { class: 'gl-att' },
        el('span', { class: `gl-state s-${st}` }, st === 'holds' && reading.reading.by_inertia ? '┄ holds by inertia' : `${({ holds: '━', contested: '┈', ended: '▼', denied: '×' })[st] || '·'} ${st === 'none' ? 'not read' : st}`),
        el('span', {}, `${nameOf(a.subject)} ${words(a.relation)} ${nameOf(a.object)}`),
        el('span', { class: 'small' }, ` — ${CHANGE_WORDS[a.change] || a.change}, on ${a.holder ? `${nameOf(a.holder)}'s word` : 'no one\'s word'} (${a.basis}, grade ${a.grade})${a.valid ? `, valid ${a.valid.text}` : ''}${reading ? `; ${reading.standing}` : ''}`),
        el('button', { type: 'button', class: 'key', onclick: () => { S.relation = { relation: a.relation, subject: a.subject, object: a.object }; ctx.show('relations'); } }, 'its life'));
    }));
    put(box, el('h4', {}, 'What it attests'), el('ul', { class: 'gl-atts' }, rows), atts.length > 12 ? el('p', { class: 'small' }, `and ${atts.length - 12} more`) : null);
  }
  // The materials that hold it.
  for (const a of i.anchors || []) {
    const m = material(a.material);
    if (!m) continue;
    put(box, await materialFigure(ctx, m, [{ ...a, item: i.id, label: i.id }]));
  }
}

// A material with the anchors on it: heard, seen, read.
export async function materialFigure(ctx, m, anchors) {
  const { el } = ctx;
  const d = m.descriptor || {};
  const url = holdingUrl(ctx, m.sha256);
  const fig = el('figure', { class: 'gl-material' });
  const cap = el('figcaption', {}, el('b', {}, m.title || m.id), ` — ${m.media_type}, ${d.bytes ? `${number(d.bytes)} bytes, ` : ''}SHA-256 ${String(m.sha256).slice(0, 12)}…${m.licence ? `, ${m.licence}` : ''}${m.made_how ? `, ${m.made_how}` : ''}`);
  const medium = d.medium || (m.media_type.startsWith('audio/') ? 'audio' : m.media_type.startsWith('video/') ? 'video' : m.media_type.startsWith('image/') ? 'image' : 'text');
  try {
    if (medium === 'audio') {
      const audio = el('audio', { controls: true, preload: 'metadata', src: url });
      const wave = el('div', { class: 'gl-wave' });
      put(fig, audio, wave);
      const bytes = await (await ctx.fetch(`${url}`)).arrayBuffer();
      const ac = new (window.OfflineAudioContext || window.webkitOfflineAudioContext)(1, 2, 16000);
      const buf = await ac.decodeAudioData(bytes);
      wave.innerHTML = svgWaveform(buf.getChannelData(0), buf.duration, anchors.map((a) => ({ item: a.item, label: a.label, t0: a.t0, t1: a.t1 })), { width: 600, height: 90 });
      for (const r of wave.querySelectorAll('.c-anchor')) r.addEventListener('click', () => { const a = anchors[0]; if (Number.isFinite(a.t0)) { audio.currentTime = a.t0; audio.play().catch(() => {}); } });
    } else if (medium === 'image') {
      const div = el('div', { class: 'gl-image' });
      div.innerHTML = svgRegions(d.width, d.height, anchors.map((a) => ({ item: a.item, label: a.label, box: a.box })), { width: 560, href: url });
      put(fig, div);
    } else if (medium === 'video') {
      const box = anchors.find((a) => a.box)?.box;
      const scale = Math.min(1, 560 / (d.width || 560));
      const video = el('video', { controls: true, preload: 'metadata', src: url, width: Math.round((d.width || 560) * scale) });
      const wrap = el('div', { class: 'gl-film' }, video);
      if (box) put(wrap, el('div', { class: 'gl-film-box', style: { left: `${box[0] * scale}px`, top: `${box[1] * scale}px`, width: `${box[2] * scale}px`, height: `${box[3] * scale}px` }, title: `${anchors[0].item}: ${anchors[0].fragment}` }));
      put(fig, wrap, el('p', { class: 'small' }, anchors.map((a) => `${a.item} lies at ${a.fragment}`).join('; ')));
    } else {
      const txt = await (await ctx.fetch(url)).text();
      const pre = el('pre', { class: 'gl-doc' });
      const a = anchors.find((x) => Number.isFinite(x.begin));
      if (a) {
        const cps = [...txt];
        put(pre, cps.slice(0, a.begin).join(''), el('mark', { class: 'gl-mention' }, cps.slice(a.begin, a.end).join('')), cps.slice(a.end).join(''));
      } else pre.textContent = txt;
      put(fig, pre);
    }
  } catch (error) { put(fig, el('p', { class: 'note wrong' }, `The holding could not be read: ${error.message}`)); }
  put(fig, cap);
  return fig;
}

// Interlinear glossed text as the Leipzig Glossing Rules print it (Comrie, Haspelmath and Bickel 2008): the line as written,
// then each word above its segmented form above its gloss, word by word in columns, then the free translation in quotation
// marks. Grammatical labels (PL, 3SG, PST) are set in small capitals, lexical glosses in ordinary type; the separators '-'
// and '=' are kept, and a morpheme in '< >' too. Markup only; corpus.css gives it a look.

import { esc } from './common.js';

// The pieces of a gloss with what each is: a label in capitals (with persons 1–3 in front, as in 3SG), a separator, or a
// lexical gloss.
export function glossPieces(gloss) {
  const out = [];
  for (const part of String(gloss ?? '').split(/([-=.<>])/)) {
    if (part === '') continue;
    if ('-=.<>'.includes(part)) out.push({ text: part, kind: 'separator' });
    else if (/^[1-3]?[A-Z][A-Z0-9]*$/.test(part) || /^[1-3]$/.test(part)) out.push({ text: part, kind: 'label' });
    else out.push({ text: part, kind: 'lexical' });
  }
  return out;
}

function glossHtml(g) {
  return glossPieces(g).map((p) => (p.kind === 'label' ? `<span class="c-sc">${esc(p.text.toLowerCase())}</span>` : esc(p.text))).join('');
}

export function htmlInterlinear(g, options = {}) {
  const words = g.words ?? [];
  const cols = words.map((w, i) => `<span class="c-igt-col"><span class="c-igt-word">${esc(w)}</span><span class="c-igt-seg">${esc((g.segmented ?? [])[i] ?? '')}</span><span class="c-igt-gloss">${glossHtml((g.glosses ?? [])[i] ?? '')}</span></span>`);
  const number = options.number ? `<span class="c-igt-number">(${esc(options.number)})</span>` : '';
  const lang = g.language || options.language ? `<span class="c-igt-lang">${esc(options.languageName ?? g.language)}</span>` : '';
  const translation = g.translation ? `<div class="c-igt-free">‘${esc(g.translation)}’${g.literal ? ' <span class="c-igt-lit">(put together from the glosses)</span>' : ''}</div>` : '';
  return `<div class="c-igt">${number}${lang}<div class="c-igt-line">${esc(g.text ?? words.join(' '))}</div><div class="c-igt-cols">${cols.join('')}</div>${translation}</div>`;
}

// The plain text of a gloss as a linguist would type it, three aligned lines and the translation.
export function textInterlinear(g) {
  const words = g.words ?? [], seg = g.segmented ?? [], gl = g.glosses ?? [];
  const width = words.map((w, i) => Math.max([...w].length, [...(seg[i] ?? '')].length, [...(gl[i] ?? '')].length));
  const pad = (s, n) => s + ' '.repeat(Math.max(0, n - [...s].length));
  const line = (xs) => xs.map((x, i) => pad(x ?? '', width[i])).join('  ').replace(/\s+$/, '');
  const rows = [line(words)];
  if (seg.length) rows.push(line(seg));
  rows.push(line(gl));
  if (g.translation) rows.push(`‘${g.translation}’`);
  return rows.join('\n');
}

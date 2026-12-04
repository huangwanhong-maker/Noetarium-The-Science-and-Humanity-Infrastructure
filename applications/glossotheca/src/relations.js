// Relations (ADR 0215): what the corpus's items attest of who stands how to whom and to what, read at the clock's instant under the
// layer of evidence chosen, and along time. At the instant, the relations read as a graph (by place where every entity has one, else
// agents within and what they relate to without), each arc drawn by how it stands; along time, how many relations hold and how many
// are contested; and a relation chosen, its life: the spans where it holds, ends or is contested, and the attestations that decide it,
// each with its item, its holder, its basis and grade, and whether the layer admits it. An item attests a relation and never
// establishes it: a relation's standing (established, attested, denied, proposed, contested) says by how many items of what grade.

import { svgRelations, svgLife, svgState, hueOf } from '/visualization/js/corpus/index.js';
import { S, ensure, ask, item, nameOf, readingBar, layerBody, day, iso, short, originOf, CHANGE_WORDS, words, number } from './common.js';
import { put } from '/visualization/js/toolbox/dom.js';

export function relationsView() {
  return { id: 'relations', label: 'Relations', draw };
}

const R = { kinds: null, of: '' };
const DEFAULT = ['loves', 'likes', 'dislikes', 'remembers', 'speaks', 'member_of'];

async function draw(pane, ctx) {
  const { el, fill } = ctx;
  pane.classList.add('gl-view', 'gl-relations');
  if (!ctx.project) return fill(pane, el('p', { class: 'note' }, 'No project is open.'));
  await ensure(ctx);
  ctx.here('the relations');
  const c = S.corpus;
  if (!c.attestations.length) return fill(pane, el('p', { class: 'note' }, 'Nothing in this corpus attests a relation yet.'));
  const redraw = () => ctx.show('relations');
  const kinds = [...new Set(c.attestations.map((a) => a.relation))].sort();
  R.kinds ||= new Set(kinds.filter((k) => DEFAULT.includes(k)));
  const people = [...new Set(c.attestations.flatMap((a) => [a.subject, a.object]))].sort((a, b) => nameOf(a).localeCompare(nameOf(b)));
  const pick = el('div', { class: 'gl-layers' },
    el('span', { class: 'gl-label' }, 'Relations'),
    ...kinds.map((k) => el('label', { class: 'gl-check' }, el('input', { type: 'checkbox', checked: R.kinds.has(k), onchange: (e) => { if (e.target.checked) R.kinds.add(k); else R.kinds.delete(k); redraw(); } }),
      el('span', { class: 'gl-swatch', style: { background: hueOf(k, kinds) } }), ` ${k} (${c.attestations.filter((a) => a.relation === k).length})`)),
    el('label', { class: 'gl-pick' }, 'of ', el('select', { 'aria-label': 'Only the relations of an entity', onchange: (e) => { R.of = e.target.value; redraw(); } },
      el('option', { value: '', selected: !R.of }, 'everyone and everything'), people.map((p) => el('option', { value: p, selected: R.of === p }, nameOf(p))))));

  let g = null, tl = null, wrong = '';
  try {
    [g, tl] = await Promise.all([
      ask(ctx, 'linguistics.corpus.graph', { at: iso(S.at), layer: layerBody() }),
      ask(ctx, 'linguistics.corpus.timeline', { from: iso(S.range.from), to: iso(S.range.to), steps: 60, layer: layerBody(), relations: [...R.kinds] }),
    ]);
  } catch (error) { wrong = error.message; }
  const edges = (g?.edges || []).filter((e) => R.kinds.has(e.relation) && (!R.of || e.subject === R.of || e.object === R.of));
  const graph = el('div', { class: 'gl-graph' });
  graph.innerHTML = svgRelations(edges.slice(0, 160), c.entities, { at: S.at, width: 820, height: 620 });
  graph.addEventListener('click', (e) => {
    const p = e.target.closest('[data-relation]');
    if (p) { S.relation = { relation: p.dataset.relation, subject: p.dataset.subject, object: p.dataset.object }; redraw(); return; }
    const n = e.target.closest('[data-entity]');
    if (n) { R.of = R.of === n.dataset.entity ? '' : n.dataset.entity; redraw(); }
  });
  const state = el('div', { class: 'gl-state' });
  state.innerHTML = svgState(tl?.snapshots || [], { width: 760, height: 110 });
  const counts = el('p', { class: 'small' }, g ? `${edges.length} relations of the kinds chosen read at ${day(S.at)}${edges.length > 160 ? ' (the first 160 drawn)' : ''}: ${['holds', 'contested'].map((s) => `${edges.filter((e) => e.reading.state === s).length} ${s}`).join(', ')}, ${edges.filter((e) => e.reading.by_inertia).length} of them by inertia.` : '');
  const life = el('section', { class: 'gl-life' });
  if (S.relation) await lifeOf(ctx, life, S.relation);
  else put(life, el('p', { class: 'note' }, 'Choose an arc to see that relation\'s life: where it holds, ended or is contested, and the items that decide it.'));
  fill(pane, readingBar(ctx, redraw), pick, wrong ? el('p', { class: 'note wrong' }, wrong) : null,
    el('section', {}, counts, graph), life, el('section', {}, el('h4', {}, 'Along the clock\'s span'), state));
}

async function lifeOf(ctx, box, k) {
  const { el } = ctx;
  let r;
  try { r = await ask(ctx, 'linguistics.corpus.relation', { ...k, at: iso(S.at), layer: layerBody() }); } catch (error) { put(box, el('p', { class: 'note wrong' }, error.message)); return; }
  const fig = el('div', { class: 'gl-life-fig' });
  fig.innerHTML = svgLife(r, { at: S.at, width: 560, height: 96 });
  const st = r.reading?.state || 'none';
  put(box, 
    el('h3', {}, `${nameOf(k.subject)} ${words(k.relation)} ${nameOf(k.object)}`),
    el('p', { class: `gl-standing s-${r.standing}` }, el('b', {}, r.standing), ` over all time; at ${day(S.at)} it ${st === 'holds' ? (r.reading.by_inertia ? 'holds by inertia from an earlier beginning' : 'holds on evidence of that time') : st === 'none' ? 'is not read' : `is ${st}`}.`),
    fig,
    el('ol', { class: 'gl-decide' }, r.attestations.map((a) => {
      const it = item(a.item);
      const [g, w] = it ? originOf(it) : ['·', ''];
      return el('li', { class: a.admitted ? '' : 'not-admitted' },
        el('b', {}, CHANGE_WORDS[a.change] || a.change), ` ${a.valid ? a.valid.text : 'no time'} — grade ${a.grade}${a.admitted ? '' : ', not admitted by this layer'}`,
        it ? el('p', { class: 'small' }, el('span', { title: w }, g), ' ', el('button', { type: 'button', class: 'key', onclick: () => { S.item = it.id; ctx.show('corpus'); } }, it.id), ` “${short(it.text, 110)}”`) : null);
    })),
    el('p', { class: 'small' }, 'Standing: established when attested to hold by at least two items of grade A or B; attested by one; denied when such items say only that it does not hold or has ended; proposed when only by invented, generated or grade C items; contested when it is attested to hold and not to hold over times that meet (a period is read up to, not including, its end, so one that ends where another begins does not meet it).'));
}

# Generative Grammar Representations

The paper's title: *Generative Grammar Representations for Autonomous Evolutionary Algorithms in Large-Scale Projects* (set by the author on 2026-11-23;
formerly *Grammars as Genomes*).

Status: seed (2026-11-23). The author's idea, discussed on 2026-11-23; the record and the prototypes are the
assistant's proposal, awaiting the author's reading.

## 1. The Idea

Living things prolong their generativity through compact heritable material that a costly development expresses
(the author's essays *Rethinking the Mechanism of Life: Beyond M–C–M′*, doi:10.17613/6tkfn-g2j33, and *Generativity
Prolonging Generativity*, doi:10.17613/ja4j4-g6n73). The author proposes to evolve a large project in the same way:
each individual of the population holds a compact, highly generative material, and the project is developed from
it, in place of a chromosome that is the whole project. A weighted generative grammar is the first candidate; when
a project is run by agents, the grammar may be induced from the record of its acts (which agent gave which agent
which prompt, what a person asked, what was generated, committed and accepted, how the workspace grew), as a
typed temporal graph read by a geometric or topological graph grammar.

## 2. Two Papers

1. **Generative grammar representations** (this record, `docs/reports/2026-11-23-grammars-as-genomes/`): a proposal paper whose
   major part is formal, with prototypes: records as typed event complexes and their grammars, derivation and
   reduction, induction; five representations of a record with a geometric version (a variant of Fiser et al. 2016,
   records drawn in time and lanes) and a spin-foam version (derivations weighed by the state sums of their
   2-complexes) of the grammar, at the author's request for the final revision; development with its machinery and
   cost, generativity, evolution over materials, reserved human acts, the debt of generativity; how life prolongs
   generativity through heritable material and development. The grammar of 2-complexes and spin foams, first planned
   as a third paper, is this paper's spin-foam version; its non-abelian and group-field-theory continuation is
   further work.
2. **Evolution as the prolongation of generativity** (`docs/reports/2026-11-23-generativity-outside-the-individual/`,
   its design record `development/ideas/2026-11-23-generativity-outside-the-individual.md`): the carriers outside the
   individual (static records, generators, shared workspaces, shared experience, maintained partners) in an
   evolutionary framework read as the prolongation of generativity, simulated as a relational ecosystem whose
   relations of power adapt, at the author's word that teaching is one example among them.

## 3. Records as Typed Complexes and Their Schema

At the author's word (2026-11-23) the nodes of a record are heterogeneous events: a record is the author's
event-coupling-primitive complex typed by an ontology of events, and its schema is a category. `schema/records.cat`
states the ontology (a thin order of kinds, act terminal), the schema with its five typing equations, a cycle that
holds, two records refused (an agent's acceptance, a mistyped coupling) and the move to a later ontology by Kan
extension; kategoria answers its 17 statements as expected (`schema/figures/README.md`).

## 4. Prototypes

`2026-11-23-grammars-as-genomes/prototypes/` (standard library Python; results in `results/`):

- `p1_exact.py`: the debt bound on 2,000 random grammars, the cost of development for a modular and a maximally
  shared grammar of one phenotype size, reserved acts kept by restricted operators and lost by unrestricted ones.
- `p2_evolution.py`: a project evolved through three epochs by a direct encoding and a grammar genome, the cost of
  development counted, with a change of a shared convention in one symbol, in two symbols, and a control.
- `p3_record.py`: three grammars induced from the commit records of this repository and its submodules, judged by
  description length, held-out coverage and generativity against the repository's own discipline.
- `p4_act_grammar.py`: a grammar of records induced from records of a planted grammar by Re-Pair and k-tails, the
  dial between compression and merging, judged against the planted language.
- `p5_geometric.py`: the planted records drawn in lanes and compressed by geometric keys (positive affine maps of
  time, permutations of lanes); replay from rules and placements, invariance of the rule keys, whole-cycle keys
  telling rhythm from tempo, variants without jitter and slow reviews, and whether induced rules carry rhythm (only
  from windows of three positions and at a resolution finer than the tolerance).
- `p6_spin_foams.py`: state sums of records over Z_N checked against brute force, factorisation over derivations,
  the tilted grammar renormalised after Smith and Johnson, and closure faces across applications computed by
  elimination along the derivation tree.

## 5. Survey

`2026-11-23-grammars-as-genomes/survey/`: five parts, each entry verified by its identifier: generative encodings
in evolutionary computation (A), grammar induction and process discovery (B), the biology of continuation (C),
theory (D), spin foams, gauge sums, contraction and drawings of process records (E).

## 6. Examinations and Open Matters

- `examination-1.md`: an independent examination of the first draft (sixteen errors, among them a false coupling bound,
  a gap in the proof of reserved acts, an artefact of P2's rule for ties); all corrected. `examination-2.md`: of the
  revised paper (four errors: the reserved-acts proof again, reduction's dangling condition, an ill-typed running
  example, a figure's caption; eight overstatements); all corrected, with merging alone shown to recover the planted
  language exactly up to length 14. `examination-3.md`: of the final revision (six errors, among them a cause given
  for P5's extra rules that a rerun refuted, a check reported over 40 records that covered 39, prototypes assigned to
  representations they do not read; overstatements and gaps in the geometric version's definitions); all corrected,
  its Part IV recording how.
- The author's reading of the formal model, of the two versions and of the claims of novelty.
- Induction of typed graph grammars from records of acts (syntaxis plans hyperedge replacement).
- Where the generativity resides when the machinery is a language model.
- Geometric rules that carry rhythm at a useful resolution; closure faces generated by productions; non-abelian
  state sums.

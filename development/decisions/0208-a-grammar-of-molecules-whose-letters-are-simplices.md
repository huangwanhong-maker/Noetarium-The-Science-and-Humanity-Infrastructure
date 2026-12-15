# 0208. A Grammar of Molecules Whose Letters Are Simplices

- **Status:** Proposed, built and awaiting the user's review
- **Date:** 2026-12-03
- **Amends:** [ADR 0061](0061-the-domains-of-life.md) (molecular science, planned there, gains its first modules)
- **Decided by:** Claude, at the user's words on 2026-12-03:
  - on the alphabet: "Yes, please do such, chemistry grammar, may be try both (P)CFG and (P)CSG. And I think a simplexes based "word"/alphabet is good?";
  - on the survey and the paper: "Also survey related work. If no similar idea, after all finish, also write a paper";
  - on the hypothesis: that the generation process's structure "also decide the semantics";
  - on the equivalence: that "identical" needs an equivalence and the conditions under which it is taken, and that grammars carrying symmetry and transformation information are the valuable extension;
  - on the paper's content: "Even the formal grammar not haven't present.. I think this is a main part", and that the variants carrying symmetry and transformation information "should also present".

  Every choice here is open to the user's revision.

## 1. Context

Molecular science was placed in the order as a planned field at height 0 (ADR 0061), with no code. The user asked for a grammar of chemistry, context-free and context-sensitive, whose letters are simplices, and for a paper if the idea proved new. The survey (`research/literature/reports/Grammars of molecules and simplex alphabets.md`) found its nearest neighbours but not the combination:
- hyperedge replacement grammars induced from clique trees;
- molecular hypergraph grammars whose rules hold rings whole;
- probabilities conditioned on the parent rule;
- grammars over SMILES strings.

The combination is: a canonical derivation, a bounded alphabet of simplices with one vertex for each production, and held-out code lengths measured rung by rung against a ladder of contexts.

## 2. Decision

1. **The general part is syntaxis's.** Words of simplices glued along faces, their canonical reading, one machine of growth for reading and writing, nested levels of context and the grammar judged in bits are syntaxis's module `stacked` (its decision 0008). Nothing in it names a molecule.
2. **Molecular science founded with two modules**, C++ from the start, status draft. The domain declares syntaxis.
   - `graphs`: molecules as labelled graphs. It reads and writes SMILES with OpenSMILES's normal valences, gives Kekulé forms by perfect matching (a canonical one among them) and a key that the placing of a ring's double bonds does not change, and writes Hill formulae. It is held to RDKit on 1,305 molecules. Chirality marks are read and dropped.
   - `syntax`: the chemistry a stacked word is given. An atom's label is its element, charge and valence (`C:4`); an edge's label is its bond order in the canonical Kekulé form; capacity is valence and weight is order. A molecule is read as its canonical word, or refused with the reason, and a word is read back as a molecule.
3. **The corpora are the data library's.** `data/products/molecular_corpora.py` and the registry entries `qm9`, `zinc250k` and `moses` fetch QM9 (CC0), ZINC250k (Apache 2.0, in the repository of Gómez-Bombarelli et al.) and MOSES (MIT) into the cache. None is committed.
4. **The study and its paper.** The study is `research/experiments/2026-12-03-grammar-of-molecules/`: the program `study` (`read`, `census`, `ladder`, `sample`, `semantics`, `grammar`, `derive`, `map`) and scripts in Python with RDKit. It runs the treewidth census of the three collections, a ladder of five levels of context priced in bits held out, a generation study and a semantic study of eight properties of QM9. It also builds an oriented reading of words on ZINC250k. The paper is `docs/reports/2026-12-03-grammar-of-molecules/` (*Simplicial Stochastic Grammars of Molecules and the Compositional Semantics of Their Derivations*, CC BY-NC 4.0 for its text, the programs under MIT). Every number in it is written from the results by `values.py`, which also asserts the statements the text makes about them.
5. **The grammar is stated formally** in the paper's Section 4, as a grammar of hyperedge replacement:
   - a signature of labels with capacities and weights;
   - letters $\lambda(\varepsilon_1, \dots, \varepsilon_m)$, and nonterminals $F^c_\varphi$, a face type with a count of cones cut at 2;
   - three schemata of productions: root, glue and close;
   - the order of growth, a queue in which the continuing hyperedge keeps the front, and a proof that derivations in that order correspond one to one to words;
   - the levels of context as context functions, of which span, room and size are application conditions;
   - a budgeted grammar that carries valence in its nonterminals exactly;
   - the grammars learned from each collection, MOSES's listed in an appendix.
6. **Its variants are stated formally** in the paper's Section 10, each a change to one part:
   - *Oriented grammar* (letters). A glue that completes a stereogenic element carries its sign. The oriented reading is the canonical word with the least list of signs over the word's automorphisms; equal readings mean isomorphic configurations, with a proof. It is built (`oriented.py`, `oriented_words.py`) and held to RDKit on all of ZINC250k:
     - 249,453 oriented words for 249,453 configurations;
     - all 1,658 pairs of stereoisomers that shared a word now separated;
     - every mirror word found is held by the enantiomer;
     - signs agree with embedded geometry at 946 of 946 centres;
     - a held-out sign costs 0.995 bits.
   - *Orbit grammar* (nonterminals). Orbits of open faces under the automorphisms of an oriented form, proper and improper ones told apart by signs and parities. The choice between enantiotopic faces is a recorded step. Stated, with the glycerol phosphates of bacteria and archaea as the example.
   - *Transformation-labelled grammar* (labels). Letters carry $(d, \theta, \omega)$ against reference atoms, as a Z-matrix, with ring closure as an application condition and positions as attributes in Knuth's sense. Stated, with benzene's closure as the example.

## 3. Alternatives Considered

- **The grammar in the domain.** It names no molecule, so it belongs in a foundation (CLAUDE.md §2.1); syntaxis holds grammars whose words are geometric or topological.
- **Rings as whole letters.** The alphabet would grow with the corpus, and a ring system never seen could not be derived.
- **RDKit behind `graphs`.** The C++ core may not depend on Python. RDKit is used only in the study's scripts, to judge samples, to read stereochemistry and to make the fixtures `graphs` is held to.
- **The oriented reading in `syntax` now.** `graphs` does not read stereo descriptors, so carrying the reading into the domain's C++ waits on that. It stands in the study, on RDKit's reading, where it was measured.

## 4. Consequences

- Molecular science has code; its status is draft; it stands at height 0 on calx, morphe, physis and syntaxis.
- The remaining planned modules of molecular science (`atoms`, `geometry`, `dynamics`, `electronic`, `biopolymers`, `reactions`) are unchanged.
- The paper is a draft circulated for discussion. Its AI disclosure says that the study was made with Claude at the author's direction, and records each of the author's corrections that shaped it.

## 5. Not Built

- Stereo descriptors in `graphs`, and the oriented reading in `syntax`.
- A grammar of configurations learned over oriented words beyond the local price of a sign.
- The orbit grammar and the transformation-labelled grammar.
- Width four for the residue.
- The rung of conjugated subsystems that the paper predicts would tell what the derivation's parts leave open in the HOMO–LUMO gap.
- The historical reading of derivations as syntheses.

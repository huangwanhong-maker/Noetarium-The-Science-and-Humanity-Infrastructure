# A Grammar of Molecules Whose Letters Are Simplices

*Status: draft (2026-12-03; [ADR 0208](../../../development/decisions/0208-a-grammar-of-molecules-whose-letters-are-simplices.md)).* A record of **research**. The study asks how much of chemistry's syntax and semantics a generative grammar holds when its letters are simplices: a molecule is written one atom at a time, each atom the apex of an edge, a triangle or a tetrahedron glued along a face of what is already there. The general construction is syntaxis's `stacked` (its decision 0008). The chemistry is the molecular-science domain's `graphs` and `syntax` ([theory note](../../../domains/molecular-science/theory/molecules-as-words.md)). The paper is [docs/reports/2026-12-03-grammar-of-molecules](../../../docs/reports/2026-12-03-grammar-of-molecules/README.md).

## 1. Collections

QM9 (133,885 molecules, CC0), ZINC250k (249,455, Apache 2.0 as distributed by Gómez-Bombarelli et al.) and MOSES (1,936,962, MIT) are fetched by the data library's `data/products/molecular_corpora.py` into `data/cache/products/molecular-corpora/`. None is committed. QM9 and ZINC250k are split into training and held-out parts by a hash of each molecule's key; MOSES keeps its own parts.

## 2. Programs

| File | Role |
|---|---|
| `study.cpp`, `semantics.cpp`, `common.hpp`, `CMakeLists.txt` | The program `study`, C++20 on the domain and the foundations: `read` (canonical words), `census`, `ladder` (grammars at five levels of context, priced in bits held out), `sample`, `semantics` (eight properties of QM9 read additively over a derivation's parts, rung by rung), `grammar` (the context-free grammar as its rules), `derive` (canonical derivations event by event), `map` (each word with the atom of the input that each vertex is) |
| `judge_samples.py` | The molecules drawn samples spell, judged with RDKit (validity, uniqueness, novelty, distributions; the Fréchet ChemNet distance with `--fcd`) |
| `identical_words.py` | The molecules of QM9 and ZINC250k that share a canonical word, and how RDKit tells them apart |
| `oriented.py`, `oriented_words.py` | The oriented reading: a sign at each specified stereogenic element, least over the word's automorphisms; held to RDKit's configurations, to reflection, to rewritten SMILES and to embedded geometry on all of ZINC250k |
| `figures.py` | The figures, in `figures/` |
| `run.py` | Every step in order, from the collections to `results/` |

## 3. Reproduction

```
python run.py --build ~/.cache/science-build/grammar-of-molecules --python <python with RDKit>
```

The run is deterministic: the split is by each molecule's key and the draws by the seed 20261203. It needs CMake, Ninja and a C++20 compiler. The steps that fetch the collections, judge samples, compare duplicate words and read orientations need Python with RDKit (2026.09.3 here). It takes about 40 minutes on eight cores, most of it MOSES.

## 4. Results

| File | What it holds |
|---|---|
| `census.json` | Each collection's exact treewidths, the readings and the residue refused, atoms, bonds, cones by dimension, letters |
| `ladder-<collection>.json`, `ladder-moses-<n>.json` | Each level of context learned from a collection's training part and priced in bits on every collection's held-out part; MOSES's learning curve from 1,000, 10,000 and 100,000 molecules |
| `samples-<collection>.json`, `samples-<collection>-<k>.smi`, `judged.json`, `judged-distributions.json` | 30,000 words drawn from each of six grammars, the molecules they spell and their judgement |
| `semantics.json`, `classes.json`, `semantics-strain.tsv` | The additive readings of QM9's properties rung by rung, the within-group comparisons, and the classes of molecules with equal parts at each rung |
| `identical-words.json`, `identical-words-zinc.json` | Molecules that share a whole canonical word: in QM9, 87 pairs that agree to the archive's last digit; in ZINC250k, 1,644 groups, every one a group of stereoisomers |
| `grammar-<collection>.json`, `grammar-<collection>.tsv` | The context-free grammar of each collection's training words: its letters, faces, nonterminals and productions, and every rule with its count, relative frequency and the faces it opens |
| `derivations.json` | The canonical derivations of ethanol, benzene, naphthalene, glycerol, glycerol phosphate, adamantane and the two alanines |
| `oriented-words-zinc.json` | The oriented reading on ZINC250k: 249,453 oriented words for 249,453 configurations, all 1,658 pairs of stereoisomers that shared a word separated, every mirror word found held by the enantiomer, 946 of 946 centres agreeing with embedded geometry, 0.995 bits per held-out sign |
| `*.log` | What each step wrote on its standard error |

`semantics-predictions.tsv`, every molecule's predicted properties rung by rung, is written by `study semantics --export` and kept out of git for its size (56 MB).

## 5. Findings

The paper states them with the numbers. In short:

- **Residue.** Every molecule of treewidth at most three is read except 22 in QM9, 2 in ZINC250k and 4 in MOSES, cages that cannot stay connected while they are written.
- **Code length.** A molecule of MOSES costs 82.1 bits held out at the context-free level, 58.1 knowing the parent, 47.5 knowing also the span and the room, and 42.9 knowing also the size. The last is 1.7 times the bits reported for a chemical language model.
- **Generation.** The grammar conditioned on valence draws only valid molecules. The grammars of local context draw molecules of the wrong sizes; the size level brings the body of the law of sizes to the collection's, but not its tail.
- **Semantics.** Among QM9's molecules made of the same atoms and bonds, the productions together with their parents tell 0.84 of the differences in atomisation energy and 0.47 of those in the HOMO–LUMO gap.
- **Equivalence.** A grammar of constitutions gives mirror images one word. The oriented reading separates every configuration of ZINC250k.

## 6. Errors Found

- **Sulfoxides.** The first oriented reading gave no sign to a sulfoxide's sulfur, whose fourth position is a lone pair, so nine groups of stereoisomers kept one word. The lone pair is now counted.
- **Absolute meaning of a sign.** The check by rewritten SMILES cannot fix whether +1 means a positive determinant, since the two placements of an implicit hydrogen differ by one global sign. The check against embedded geometry fixes it.
- **Further corrections** made in drafting are listed in the paper's Appendix D.

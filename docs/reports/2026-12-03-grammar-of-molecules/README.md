# Simplicial Stochastic Grammars of Molecules and the Compositional Semantics of Their Derivations

A research paper by Wanhong HUANG. Status: `draft`, prepared on 3 December 2026 for the author's reading. The title is a proposal, and the text awaits the author's reading and approval.

- [Read the PDF](paper.pdf), built from its LaTeX source [paper.tex](paper.tex) and the parts under [sections/](sections/).
- The paper is written directly in LaTeX. Its text is under CC BY-NC 4.0 ([REPORT_LICENCE.md](REPORT_LICENCE.md)).

## 1. Summary

Chemistry has a syntax, the ways atoms may be joined, and a semantics, what a molecule so joined does. The paper measures how much of each a generative grammar holds when its letters are as small as they can be. A molecule is written one atom at a time, each atom the apex of a simplex of dimension one, two or three glued along a face of what is already there. A ring is a fan of triangles on edges that are no bonds.

The grammar is stated formally (Section 4) as a grammar of hyperedge replacement. Its nonterminals are faces with a count of the cones they carry, and it has three schemata of productions. Its derivations in the order of growth correspond one to one to words. Its richer contexts are application conditions, and valence can be carried in its nonterminals exactly.

The paper measures it on QM9, ZINC250k and MOSES:
- the treewidth census and the residue the reading refuses;
- a ladder of contexts priced in bits on molecules held out;
- generation;
- a semantic study of eight properties of QM9, which asks how much of a property the parts of a derivation tell among molecules made of the same atoms and bonds.

How far a derivation can decide meaning is bounded by the equivalence the grammar quotients by. Section 10 states three variants formally: letters that carry orientation, nonterminals that are orbits under the symmetries of the molecule so far, and letters labelled by the rigid motion that places their apex. The first is built, and its oriented words separate every configuration of ZINC250k.

The study's record is [research/experiments/2026-12-03-grammar-of-molecules](../../../research/experiments/2026-12-03-grammar-of-molecules/README.md). The decision is [ADR 0208](../../../development/decisions/0208-a-grammar-of-molecules-whose-letters-are-simplices.md).

## 2. Contents

| Path | Contents |
|---|---|
| `paper.tex`, `sections/` | The paper: preamble, title and abstract; a front note (Note, Conditions of Use, Notice, Disclosure of AI Assistance); twelve sections, among them the formal grammar (`03b-formal.tex`) and its variants (`08b-variants.tex`); five appendices (proofs, conventions of the reading, reproduction, preparation of the study, the productions of the grammar learned from MOSES) |
| `values.py`, `numbers.tex` | Every number that reports a result, read from the study's results. `values.py` also asserts the statements the text makes in words about them, so a rerun that changed a finding stops the build |
| `listings.py`, `generated/` | The tables that list a grammar or a derivation, written row by row from the results |
| `figures/` | The figures, copied from the study's `figures/` (drawn by its `figures.py`) |
| `references.bib` | The bibliography |
| `build.sh` | The build: `values.py`, `listings.py`, the figures, then XeLaTeX and BibTeX; it stops on a missing value, citation or label |
| `paper.pdf` | The built paper (62 pages), with a copy under its title |

## 3. Build

```
sh build.sh
```

The build runs in Linux or WSL with XeLaTeX (TeX Gyre Pagella, Latin Modern Mono), BibTeX and Python 3. Auxiliary files are kept in `.build/`.

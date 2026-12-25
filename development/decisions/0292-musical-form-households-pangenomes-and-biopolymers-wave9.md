# 0292. Wave 9: Musical Form, Household Demography, Microbial Pangenomes, and Biopolymer Geometry

- **Status:** Accepted
- **Date:** 2026-12-25
- **Decided by:** Autonomous Noetarium Self-Evolution Experiment (Wave 9)

## 1. Context

Following Wave 8 (ADR 0291), `demography::households` was the last remaining planned submodule of `demography`, while `musicology::form`, `microbiology::genomes`, and `molecular_science::biopolymers` represented core planned modules bridging humanities structure, demographic household economics, comparative microbial genomics, and 3D macromolecular structural biology.

## 2. Decision

Implement four pure header-only C++20 modules (zero I/O, `-Wall -Wextra -Wpedantic -Werror` clean, wired into root `CMakeLists.txt`), bringing the self-evolution corpus to **58 pure C++20 modules across 23 domains** (with `demography` joining `geodesy`, `climate`, and `meteorology` at zero remaining planned submodules), certified by 20 new pure-`Init` Lean 4.36.0 theorems (**260 total theorems across 11 libraries**) and 10 new SymPy symbolic parity checks (**95 total SymPy checks**):

1. **`musicology::form`** (`domains/musicology/form/include/musicology/form/form.hpp`): Formal section grammar classification (Strophic, Binary, Ternary, Rondo, Arch, Through-Composed), palindromic symmetry, Shannon structural entropy, symmetric cosine Self-Similarity Matrix, Foote (2000) checkerboard kernel novelty curve, and golden-section climax diagnostics.
2. **`demography::households`** (`domains/demography/households/include/demography/households/households.hpp`): UN (1973) headship-rate household projection ($H = \sum_a P_a h_a$, $\bar{s} H \equiv P$), square-root and OECD-modified equivalence scales, equivalized income, and exact subadditive pooling surplus.
3. **`microbiology::genomes`** (`domains/microbiology/genomes/include/microbiology/genomes/genomes.hpp`): Heaps' Law open vs. closed pangenome scaling $P(N) = \kappa N^\gamma$ and marginal discovery rate, Tettelin (2005) core-genome exponential decay, exact Jaccard / Sørensen-Dice gene-repertoire similarity ($D = 2J/(1+J)$), and 95% ANI species delineation.
4. **`molecular_science::biopolymers`** (`domains/molecular-science/biopolymers/include/molecular_science/biopolymers/biopolymers.hpp`): Exact $SE(3)$-invariant 3D Blondel–Karplus backbone dihedral angles (with chirality reflection flip), Ramachandran basin classification, Plaxco (1998) Relative Contact Order, and Zhang–Skolnick (2004) length-normalized TM-score.
5. **Formal Lean 4.36.0 & SymPy Verification:** `formal/lean/Noetarium/FormHouseholdsGenomesBiopolymers/FormHouseholdsGenomesBiopolymersLaws.lean` (`V01`–`V20`, 0 Mathlib, 0 `sorry`, 0 warnings) and `api/tests/check_wave9_symbolic.py` (10 exact algebraic/calculus parity checks).

## 3. Alternatives Considered

- Deferring structural biopolymer geometry and pangenomes to later sessions would have left `molecular-science` outside the self-evolution corpus and left `demography::households` planned.

## 4. Consequences

- All 58 newly added root CTests compile cleanly and pass under CTest; all 260 Lean 4.36.0 theorems compile cleanly with zero warnings; all 95 SymPy symbolic parity checks pass.

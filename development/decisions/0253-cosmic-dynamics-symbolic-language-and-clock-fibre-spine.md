# ADR 0253: Formal Lean 4 and C++20 Symbolic-Dynamics Spine for Cosmic Dynamics as Language and Computational Machine

- **Status:** Accepted (`2026-12-16`)
- **Author:** Wanhong HUANG (`huangwanhong@serendip.ngo`)
- **Context Inquiry:** `knowlege-dissimulation-space/01-inquiries/2026-12-astrodynamics-as-language-and-computing/` (`ARCHITECTURE_AND_MANIFEST.md`, `02-claude-and-chatgpt-review-audit.md`)

## Decision

Establish a pure, zero-`sorry`, zero-external-dependency Lean `4.36.0` verification library (`formal/lean/Noetarium/AstroLang/`) paired with a header-only C++20 module (`domains/astronomy/symbolic/`, target `astronomy::symbolic`) inside *The Science*. Together they anchor the staged scientific programme (*Order Is the Harder Language*; *Clock--Fibre Compilation, Heterogeneous Coupling, and Microcanonical Negative-Heat-Capacity Bounds*; and the unified treatise *Cosmic Dynamics as Language and Computational Machine*) without duplicating existing `domains/astronomy/{ephemerides,rotation,transits,stars,black_holes}` or `foundations/{syntaxis,kinesis,morphe,physis}` components.

## New Machine-Checked Lean `4.36.0` Modules (`38` Kernel-Audited Declarations, `0` `sorry`, `0` Custom Axioms)

Registered in `formal/lean/Noetarium.lean` and audited with `#print axioms` in `formal/lean/Tests/AuditAll.lean`:

1. **`Noetarium.AstroLang.MinimalSubshift`** (`6` theorems): Proposition 1 (`infinite_minimal_subshift_not_cf`, proving infinite minimal subshifts exclude every context-free language via periodic pumping obstruction), plus kernel-decided circular Christoffel balance for the Babylonian Saros (`8-7-8-7-8`, 38 eclipse possibilities in 223 synodic months) and Metonic 19-year luni-solar cycle (`3, 6, 8, 11, 14, 17, 19`).
2. **`Noetarium.AstroLang.FareyMarkov`** (`7` theorems): Farey unimodularity, strict mediant ordering, cross-multiplied convex endpoint-mixture slope reproduction, positive 2-state noisy HMM normalization, and Press--Schechter white-noise Borel exponent hit (`n = 0`) paired with exact CDM exclusion (`n in (-3, 0)`) for all multi-type algebraic exponents `k >= 1`.
3. **`Noetarium.AstroLang.PlanarBraidSyzygy`** (`7` theorems): General reduced 3-body syzygy stack involution (`reduceSyzygy (u ++ u.reverse) = []`) and full exponential Hankel identity submatrix for every word length `m >= 1`, closed-form word count `3 * 2^m`, and exact Burau `t = 2` matrix witnesses separating commuting disjoint generators in `B_4` from non-commuting adjacent generators in `B_3`.
4. **`Noetarium.AstroLang.ClockFibreCoupling`** (`9` theorems): Functorial Clock--Fibre composition (`clockFibre_eval_append`), exact rational Doron-Arad and Mossel leading-order counter identities (`shearInc_adds_one`, `shearDec_subtracts_one`, unit Jacobian determinant), hydrogen ionization-recombination non-commutativity (`1/4 != 1/2`) and stationary-order reversal, hidden-event separation witness, and synchronized `CF ∩ CF -> a^n b^n c^n` context-free escape.
5. **`Noetarium.AstroLang.HodgeTorsionSeparation`** (`4` theorems): Pythagorean `(3, 4, 5)` integer boundary-matrix separation showing identical real Hodge spectrum `{0, 25}` and determinant `25` alongside distinct integral torsion (`gcd(5, 0) = 5` versus `gcd(3, 4) = 1`), cospectral non-isomorphism of `K_{1,4}` and `C_4 ⊔ K_1`, and gravitational-lens `2^d` delay-line state growth.
6. **`Noetarium.AstroLang.NegativeHeatCapacity`** (`5` theorems): Exact nonlinear Proposition 4a/4b over any `OrderedExpField` (`C > 0 -> Q > T_0 * Delta S`, `C < 0 -> Q < T_0 * Delta S`) and Proposition 4c virial `N`-star binding-energy monotone ceiling strictly below `|E_0|`.

## New Header-Only C++20 Module (`domains/astronomy/symbolic/`)

Wired into `domains/astronomy/CMakeLists.txt` as `astronomy::symbolic` with CTest suite `check_astronomy_symbolic` (`16/16` checks passing under `-Wall -Wextra`, `0.65 s`):

- `sturmian_farey.hpp`: Mechanical Sturmian generator, linear and circular balance verifiers, exact integer open Farey slope-interval solver, factor complexity counter `p(n)`, and finite-horizon Farey--Markov law builder.
- `clock_fibre.hpp`: Generic Clock--Fibre engine, reduced 3-body syzygy stack reducer, Doron-Arad--Mossel `ab +/- 1` area-preserving counter, `AD22` exact finite coupled audit (intact conservation defect `0` versus broken coupling detected), and Proposition 4 microcanonical Landauer and virial binding-energy evaluators.
- `sitnikov_kozai.hpp`: Yoshida 4th-order symplectic Sitnikov integrator (`D = 1600/3200`) and `AD23` hierarchical Kozai--Lidov + equilibrium-tide Clock--Fibre benchmark comparing direct coupled RK4 integration against exact zero-fitted-parameter Beta-Laplace closed-loop (`Beta(1/2, 7) = 2048/3003`, `Beta(1/2, 6) = 512/693`) and open-loop impulse compilers, together with the dimensionless adiabaticity breakdown indicator `eta_ad`.

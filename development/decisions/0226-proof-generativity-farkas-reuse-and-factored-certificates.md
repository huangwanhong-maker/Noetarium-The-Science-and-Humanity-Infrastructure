# 0226. Proof Generativity, Farkas Dual-Ray Reuse, and Factored Provenance Circuits (`science.proof_generativity` and `Noetarium.Category.ProofGenerativity`)

- **Status:** Accepted and verified (2026-12-13); implemented as part of Wave 1 of the Open Formalisms research program (`P25`).
- **Date:** 2026-12-13
- **Decided by:** Wanhong HUANG (program directive, 2026-12-13) and Antigravity (implementation and verification).
- **Relates to:**
  - [ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) (Noetarium Lean 4 library),
  - [ADR 0225](0225-revision-rights-signed-graphs-and-cycle-localization.md) (revision rights and cycle localization),
  - `knowlege-dissimulation-space/01-inquiries/2026-12-open-formalisms-level3-type-theory/10-phase0-grounding-audit-and-wave1-kickoff.md`.

## 1. Context

Standard proof assistants and optimization solvers verify individual queries in isolation without caching reusable certificate generators. When solving families of perturbed linear feasibility problems `A x <= b_t` with fixed constraint structure `A`, a single Farkas dual ray `y >= 0, A^T y = 0` certifies infeasibility across an entire reverse-polar half-space `{b' : y^T b' < 0}`. However, two fundamental questions remained untested in reusable workspace code:

1. Does online Farkas dual-ray caching yield net end-to-end wall-clock speedup on real public benchmark LPs once Phase-I ray extraction and cache-scan time are fully charged, and in what parameter regimes does it honestly lose?
2. On duplicate-free diamond networks with `2^n` minimal negative cycles, how does an `O(n)` factored provenance circuit compare in recall and latency against single-seed caching, affine-basis ray caches, Bellman-Ford, and full LP solves?

## 2. Decision

Implement a dual Python + genuine `F2` Lean 4.36.0 infrastructure pair inside the Science workspace:

1. **Reusable Python module:** [`api/python/science/proof_generativity.py`](../../api/python/science/proof_generativity.py)
   - `parse_mps_to_canonical(path)`: pure-Python MPS parser converting public Netlib/HiGHS `.mps` files directly into canonical `A x <= b` matrices (`CanonicalLP`) with `scipy.sparse.csc_matrix` storage.
   - `extract_farkas_certificate(A, b, tol)`: Phase-I LP dual extractor returning certified nonnegative rays `y >= 0, ||A^T y||_inf <= tol, y^T b < -tol` with zero false-positive verification.
   - `verify_farkas_reuse(Y_store, b_new, tol)` and `check_lp_feasibility(A, b)`: vectorized online Farkas ray screening against fresh HiGHS baselines with exact timing accounting.
   - `build_diamond_network(n)`, `diamond_factored_refute(n, b)`, `diamond_bellman_ford_refute(n, edges, b)`, and `coupled_section_return_map(...)`: exact `O(n)` factored provenance circuit, matched Bellman-Ford comparator, and coupled solvability-section return maps.
2. **Genuine `F2` Lean 4.36.0 module:** [`formal/lean/Noetarium/Category/ProofGenerativity.lean`](../../formal/lean/Noetarium/Category/ProofGenerativity.lean)
   - 10 machine-checked zero-sorry theorems audited in `formal/lean/Tests/AuditAll.lean` using only standard Lean axioms (`propext`, `Classical.choice`, `Quot.sound`), proving Farkas soundness (`farkas_ray_refutes`), conic closure (`farkas_ray_conic_add`), reverse-polar cone reuse (`farkas_reverse_polar_reuse`), affine invariance (`farkas_affine_invariance`), the exact gauge-separation duality between linear refutations (`linear_refutation_gauge_blind`) and constructive right-inverse sections (`constructive_section_fixes_gauge`), and exact equivalence of the `O(n)` factored diamond circuit with all `2^n` directed paths (`diamondFactored_neg_iff_exists_neg_path`).

## 3. Empirical Verification

- Evaluated on `20` public Netlib / HiGHS `.mps` benchmark LPs across `4,800` perturbed RHS queries (`0` false positives across all `4,800` queries, with Phase-I extraction and cache checks fully charged):
  - **Regime A (correlated capacity shocks):** `19/19` infeasible-bearing LPs achieve net speedup (`> 1.0x`), median `2.90x` (up to `48.50x` on `KLEIN1`, `44.71x` on `GALENET`, `44.52x` on `WOODINFE`), median hit rate `98.9%`.
  - **Regime B (diverse multi-row shocks, adverse control):** `14/19` win (median `1.75x`), while `5/19` large high-dimensional LPs honestly lose (`ETAMACRO` `0.33x`, `BANDM` `0.40x`, `DCMULTI` `0.41x`, `REFINERY` `0.59x`, `E226` `0.65x`) when extraction cost exceeds amortization.
- Evaluated on duplicate-free `n`-diamond networks: exact 4-diamond `6,561`-RHS enumeration (`5,415` infeasible: seed `2,511`, affine basis `4,484`, factored `5,415`); at `n = 64` (`2^64` cycles), seed recall drops to `9.8%` and affine basis (`65` rays) drops to `14.0%`, while the `O(n)` factored circuit attains `100.0%` recall in `24.7 us/query` (`121.7x` faster than Bellman-Ford, `53.7x` faster than fresh HiGHS).
- Covered by automated unit tests in [`api/tests/check_wave1_open_formalisms.py`](../../api/tests/check_wave1_open_formalisms.py).

# 0240. Order-Convex Process Mining, Failure-Wire Preservation, Prop 26 Compression Thresholds, and Incidence-Coalgebra Hierarchy (`science.process_mining` and `Noetarium.Category.ProcessMining`)

- **Status:** Accepted and verified (2026-12-13); implemented as part of Wave 5 of the Open Formalisms research program (`P15`).
- **Date:** 2026-12-13
- **Decided by:** Wanhong HUANG (program directive, 2026-12-13) and Antigravity (implementation and verification).
- **Relates to:**
  - [ADR 0226](0226-proof-generativity-farkas-reuse-and-factored-certificates.md) (`science.proof_generativity` certificate reuse and factored provenance),
  - [ADR 0236](0236-dual-dueling-evolutionary-verification-and-viability-kernels.md) (`science.dual_evolutionary_verification` typed grammar viability),
  - `knowlege-dissimulation-space/01-inquiries/2026-12-open-formalisms-level3-type-theory/chatgpt/communication-1/Open-Formalisms-Review-I.txt` (P15 order-convexity, joint-contraction cycle obstruction, `D_U` failure-wire substitution lemma, and Schmitt incidence-coalgebra refinement),
  - `knowlege-dissimulation-space/01-inquiries/2026-12-open-formalisms-level3-type-theory/chatgpt/communication-1/Open-Formalisms-Foundations-II.txt` (P15 Theorem 15.1 Tzeng/Kiefer `n + m - 1` weighted-automaton equivalence and Proposition 15.2 signed rank-3 vs. 4-state probabilistic obstruction),
  - `knowlege-dissimulation-space/01-inquiries/2026-12-open-formalisms-level3-type-theory/claude-fable-critical-review/03-derivations-dynamics-development-and-invariants.md` (Section 16 and Proposition 26 length-vs.-branching threshold),
  - Berlot-Attwell et al. (2024), *Library Learning Doesn't: The Curious Case of the Single-Use Abstraction* (`arXiv:2410.20274`), and Schmitt (1994), *Incidence Hopf Algebras*.

## 1. Context

Automated discovery of reusable proof, verification, and evaluation workflows from execution traces confronts four exact structural and quantitative boundaries that separate sound, search-accelerating process abstraction from unsound or bloat-inducing pattern mining:

1. **Order-Convexity and Joint Quotient Acyclicity:** Collapsing a single vertex subset `S` of a finite DAG into a macro node preserves strict acyclicity if and only if `S` is order-convex (`u, w in S` and `u ->* v ->* w` implies `v in S`). Contracting a non-convex subset (such as `{0, 2}` in the 3-node chain `0 -> 1 -> 2`) creates the directed 2-cycle `S -> 1 -> S`. Moreover, individual order-convexity is insufficient for simultaneous multi-block contraction: on the 4-node DAG `0 -> 1, 2 -> 3`, both `X = {0, 3}` and `Y = {1, 2}` are individually order-convex, yet simultaneously contracting `{X, Y}` creates the directed 2-cycle `X -> Y -> X`. Sound process miners must therefore enforce both individual order-convexity and joint quotient acyclicity (equivalently, a strict topological rank on quotient blocks).
2. **Failure, Residual, and Provenance Wire Preservation (`D_U`):** Proof and evaluation procedures expose complete typed interfaces `D_U` carrying `(out_ok, out_fail, out_residual, provenance)`. Replacing a block `U` by a guarded macro `M` satisfying `D_M = D_U` on guarded inputs (with faithful fallback off the guard) commutes identically with arbitrary upstream and downstream workflow contexts across both successful and faulted executions. By contrast, successes-only mining satisfies equivalence strictly on passing traces (`tag = ok`), silently drops failure wires and residual proof obligations on faulted inputs (such as totalized division on `(1, 0)` where `b != 0` fails), and falls under the general identification obstruction on unobserved inputs.
3. **Exact `Prop 26` Length-vs.-Branching Threshold and `Library Learning Doesn't` (`arXiv:2410.20274`):** Expanding a base vocabulary of size `V >= 2` by `m >= 1` learned macros changes the enumerative search-space bound from `V^n` to `(V + m)^{n'}`. Search volume strictly shrinks (`(V + m)^{n'} < V^n`) if and only if `n' / n < ln V / ln(V + m)`, equivalently `n' ln(V + m) - n ln V < 0`. Adding unused macros (`n' = n`) strictly inflates search volume, and over-mining unabstracted or rare domain-specific macros causes net search-space volume to reverse positive even while syntactic compression `n' / n < 1` appears nominally favorable.
4. **Schmitt (1994) Incidence-Coalgebra Hierarchy and Tzeng `n + m - 1` Equivalence:** Replacing loose physical "renormalization" terminology with exact combinatorics, admissible refinement partitions of a workflow DAG form a finite poset whose interval comultiplication `Delta([x, z]) = sum_{x <= y <= z} ([x, y], [y, z])` satisfies exact coassociativity `((Delta (x) id) o Delta) = ((id (x) Delta) o Delta)` and both counit laws. For interactive procedures with hidden state of dimensions `n` and `m`, exact rational weighted-automaton equivalence (Tzeng 1992; Kiefer et al. 2013) decides observational equivalence across all adaptive callers within word length at most `n + m - 1`, returning a finite distinguishing failure word whenever wire contracts diverge.

## 2. Decision

Implement a paired genuine `F2` Lean 4.36.0 formalization and reusable Python process-mining engine inside the Science workspace:

1. **Genuine `F2` Lean 4.36.0 module:** [`formal/lean/Noetarium/Category/ProcessMining.lean`](../../formal/lean/Noetarium/Category/ProcessMining.lean) (`namespace Noetarium.Category.ProcessMining`)
   - 20 machine-checked, zero-sorry `F2` public theorems verified read-only via `lake env lean` (0 errors, 0 warnings; standard Lean axioms `propext`, `Classical.choice`, `Quot.sound` only, with 4 theorems depending on zero axioms):
     - **Order-Convex & Jointly Acyclic DAG Contractions (8 theorems):** `posReach_rank_lt`, `rankedDAG_isAcyclic`, `convex_contraction_preserves_acyclic`, `acyclic_contraction_implies_convex`, `convex_iff_contraction_acyclic`, `nonconvex_contraction_creates_cycle`, `joint_contraction_of_convex_sets_creates_cycle`, and `quotient_ranked_isAcyclic`.
     - **Failure, Residual & Provenance Wire Preservation `D_U` (4 theorems):** `wire_preserving_contraction_sound`, `wire_preserving_seq_commutes`, `success_only_drops_failure_soundness`, and `identification_obstruction_on_unobserved_input`.
     - **Exact `Prop 26` Search-Space Volume Threshold (6 theorems):** `prop26_search_volume_threshold`, `prop26_log_volume_iff`, `macro_bloat_inflates_search`, `macro_bloat_strict_mono`, `prop26_compression_win_witness` (`V = 20, m = 20, n = 10, n' = 8`: `40^8 < 20^{10}`), and `prop26_macro_bloat_reversal_witness` (`V = 20, m = 80, n = 10, n' = 8`: `20^{10} < 100^8`).
     - **Schmitt (1994) Incidence-Coalgebra Coassociativity & Counits (2 theorems):** `incidence_coalgebra_coassoc` and `incidence_coalgebra_counit` over arbitrary finite posets `P` and commutative semirings `R`.
2. **Reusable Python engine:** [`api/python/science/process_mining.py`](../../api/python/science/process_mining.py)
   - `WorkflowDAG`, `WorkflowNode`, `WireOutcome`, `ExecutionTrace`, `is_order_convex(G, subset)`, `is_jointly_acyclic(G, blocks)`, `contract_convex_macro(G, subset, ...)`
   - `prop26_compression_gain(V, m, n_before, n_after)`
   - `WeightedProcedureAutomaton`, `tzeng_equivalence_check(aut1, aut2)`, `build_trace_automaton(...)` (exact `fractions.Fraction` rational Krylov RREF certifying `n + m - 1` equivalence or returning a shortest distinguishing word)
   - `verify_incidence_coalgebra(elements, le_pairs)`
   - `extract_mathlib_tactic_corpus(...)` (both anti-unified tactic-head skeletons and concrete lemma-bound tactic calls) and `mine_reusable_tactic_macros(train_traces, test_traces, max_macros, include_failure_wires=True)`

## 3. Empirical Verification and Real-Data Benchmarks

Executed reproducibly via [`experiments/run_p15_benchmarks.py`](../../knowlege-dissimulation-space/02-proposals-and-reports/paper-automated-discovery-reusable-proof-processes/experiments/run_p15_benchmarks.py) with archived JSON [`results/p15_results.json`](../../knowlege-dissimulation-space/02-proposals-and-reports/paper-automated-discovery-reusable-proof-processes/results/p15_results.json) and visually verified 300-DPI serif vector PDF figures [`fig_p15_mathlib_cross_area_reuse.pdf`](../../knowlege-dissimulation-space/02-proposals-and-reports/paper-automated-discovery-reusable-proof-processes/figures/fig_p15_mathlib_cross_area_reuse.pdf) and [`fig_p15_prop26_and_failure_wires.pdf`](../../knowlege-dissimulation-space/02-proposals-and-reports/paper-automated-discovery-reusable-proof-processes/figures/fig_p15_prop26_and_failure_wires.pdf):

- **Exact Mathematical Calibrations:**
  - **Graph Obstructions:** Verified `chain3` non-convex `{0, 2}` rejection under convex gating vs. cycle creation under unchecked contraction, exact `joint4` cycle creation from individually convex `{0, 3}` and `{1, 2}`, and `30/671` (`4.47%`) individually convex disjoint pairs becoming jointly cyclic across `960` random 6-node DAG trials.
  - **Prop 26 Witnesses:** `V = 20, m = 20, n = 10, n' = 8` attains `n'/n = 0.8000 < 0.8121` (`net_log_ratio = -0.4463` nats, `beats_prop26 = true`); bloating to `m = 80` at identical `n' = 8` reverses to `0.8000 > 0.6505` (`net_log_ratio = +6.8840` nats, `beats_prop26 = false`).
  - **Tzeng `n + m - 1` & Rank-3 vs. 4-State Obstruction:** Wire-preserving guarded division certifies `equivalent = true` (`discrepancy = 0.0`, `basis_dim = 5`, `max_word_len = 2 <= 11`); successes-only ablation fails at length `1 <= 10` with witness `[["check_nonzero", "fail"]]` (`discrepancy = 0.5`). The 4x4 cyclic Hankel matrix `S` verifies signed linear rank `3` (`det_3x3 = 0.125`) vs. nonnegative rectangle cover lower bound `4`.
  - **Schmitt (1994) Incidence Coalgebra:** Exact `max_coassoc_defect = 0` and `max_counit_defect = 0` across both the 5-element diamond-chain poset (`14` intervals, `55` 3-chains) and Boolean refinement lattice `B_3` (`27` intervals, `125` 3-chains).

- **Real `mathlib4` Cross-Area Tactic-Workflow Mining (`4,729` real `.lean` files, `13,594` multi-step `by` proofs, `77,958` tactic tokens, `V = 118` real Lean 4 tactic heads across 10 top-level areas):**
  - **Full 10x10 Cross-Area Held-Out Transfer Matrix (`m = 50`, anti-unified tactic skeletons, diagonal = 80/20 file-grouped split):**
    - Mean within-area held-out token reduction: **`23.21%`** (mean `Prop 26` net log-ratio **`-4.8567` nats/proof**).
    - Mean strict cross-area held-out token reduction: **`20.68%`** (mean `Prop 26` net log-ratio **`-4.0960` nats/proof**).
  - **Anti-Unified Tactic Skeletons (`V = 118`, `Algebra` source -> held-out targets across `m = 1..1000`):**
    - Strong cross-area transfer up to an exact empirical `Prop 26` sweet spot `m*`:
      - `Algebra -> Algebra (80/20)`: `m* = 122` (`-4.837` nats/proof), reversing under post-`m*` vocabulary bloat to `-3.274` nats/proof at `m = 800` (`206/800` active).
      - `Algebra -> NumberTheory`: `m* = 98` (`-5.330` nats/proof; `m = 100` gives `n'/n = 0.7349`, `net_log = -4,115.95`, `84/100` active), eroding by `47.9%` to `-2,145.69` (`-2.776` nats/proof, only `317/1000` active) at `m = 1000`.
      - `Algebra -> Analysis`: `m* = 127`, `Algebra -> MeasureTheory`: `m* = 126`, `Algebra -> Topology`: `m* = 139`, `Algebra -> CategoryTheory`: `m* = 174`.
    - Even at `m = 100`, `15.9%` to `20.1%` of individual held-out proofs still experience per-proof `Prop 26` search-space inflation when no learned macro matches them.
  - **Concrete Lemma-Bound (Unabstracted) Tactic Macros (`V = 118` tactic dispatch space; confronting `arXiv:2410.20274`):**
    - Retaining concrete source-area lemma arguments produces superficial syntactic reduction (`n'/n = 0.9394` to `0.9710` at `m = 100`) that FAILS the `Prop 26` threshold (`0.8860`), triggering **strict positive search-space bloat reversal** right inside `m in [1, 100]`:
      - `Algebra_within`: `m* = 6` (`m = 10: -36.94` -> `m = 20: +19.02` -> `m = 50: +367.65` -> `m = 100: +830.35`, only `24/100` active).
      - `Algebra -> Topology`: `m* = 10` (`m = 10: -702.31` -> `m = 50: +728.11` -> `m = 100: +2,146.60`, `48/100` active).
      - `Algebra -> Analysis`: `m* = 1` (`m = 10: -581.79` -> `m = 20: +134.26` -> `m = 50: +1,982.34` -> `m = 100: +4,552.81`, `50/100` active).
      - `Algebra -> MeasureTheory`: `m* = 1` (`m = 10: -76.37` -> `m = 20: +369.96` -> `m = 50: +1,472.24` -> `m = 100: +2,982.53`, `35/100` active).
      - `Algebra -> NumberTheory`: `m* = 2` (`m = 10: -146.30` -> `m = 20: +105.66` -> `m = 50: +826.27` -> `m = 100: +1,896.00`, `34/100` active).

- **300-DAG Success+Failure Wire Preservation Benchmark (5-Fold Out-of-Fold across 100 Guarded Pipelines, 100 Diamond Non-Convex Traps, and 100 Coupled Joint-Cycle Traps):**
  - **Convex + Failure-Wire Miner:** `100.00%` (`300/300`, 95% CI `[98.74%, 100.00%]`) acyclicity preservation (`0.00%` cycle corruption), `100.00%` clean soundness, `100.00%` (`300/300`, CI `[98.74%, 100.00%]`) faulted-run wire+residual soundness, `100.00%` cross-task reuse (`0.6696` node compression ratio, `Prop 26` net log-ratio `-2,552.79`), and exact Tzeng `n + m - 1` equivalence (`discrepancy = 0.0`, `basis_dim = 25`, `max_word_len = 3 <= 99`).
  - **Successes-Only Ablation:** `100.00%` acyclicity and `100.00%` clean soundness, yet collapses to **`13.33%` (`40/300`, CI `[9.95%, 17.65%]`) faulted-run soundness** (surviving strictly on uncontracted outer tail faults while silently dropping failure and residual wires on `100%` of contracted faulted guards), exposed by exact Tzeng witness `[["parse_spec", "ok"], ["check_bounds", "fail"]]` of length `2 <= 75` (`discrepancy = 0.1667`).
  - **Unchecked Non-Convex Contraction:** **`58.33%` (`175/300`) cycle-corruption rate** (`41.67%` acyclicity, CI `[36.23%, 47.32%]`; `100%` cycle-corrupted on Diamond Non-Convex Traps and `75.0%` cycle-corrupted on Coupled Joint-Cycle Traps), degrading both clean and faulted soundness to `41.67%`.
  - **BPE / Greedy Sequence Compression:** Achieves `0.6370` node compression (`m = 20`) and `100.00%` acyclicity on FIFO topological linearizations, yet drops failure and residual wire contracts identically to successes-only mining (**`13.33%` faulted-run soundness**, CI `[9.95%, 17.65%]`).

## 4. Consequences

1. **Resolution of the `Library Learning Doesn't` Paradox:** Cross-area proof process reuse in `mathlib4` succeeds when extracted macros anti-unify concrete lemma arguments into typed workflow skeletons and enforce a `Prop 26` marginal admission gate stopping at `m*`. Unabstracted concrete lemma-bound libraries produce positive syntactic compression (`3%` to `6%`) while causing strict `Prop 26` search-space bloat (`+830` to `+4,553` nats worse than zero macros) by `m = 20` to `100`.
2. **Mandatory Structural and Wire Gates:** Production workflow miners in Noetarium MUST verify individual order-convexity, joint quotient acyclicity, full `(out_ok, out_fail, out_residual, provenance)` wire preservation (`D_U`), and bounded-horizon Tzeng `n + m - 1` equivalence rather than relying on syntactic compression or passing-trace logs alone.
3. **Formal-Empirical Traceability:** Every theoretical claim in P15 maps either to one of the 20 zero-sorry `F2` theorems in `Noetarium.Category.ProcessMining` or to deterministic records in `results/p15_results.json`.

# 0228. OpenCIC Library-First Architecture: External Currency, Quantitative Accuracy Transport, and Staged Succession (`science.open_cic` and `Noetarium.Semantics.OpenCIC`)

- **Status:** Accepted and verified (2026-12-13); implemented as part of Wave 2 of the Open Formalisms research program (`P06`).
- **Date:** 2026-12-13
- **Decided by:** Wanhong HUANG (program directive, 2026-12-13) and Antigravity (implementation and verification).
- **Relates to:**
  - [ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) (Noetarium Lean 4 library),
  - [ADR 0225](0225-revision-rights-signed-graphs-and-cycle-localization.md) (revision rights and cycle localization),
  - [ADR 0227](0227-claim-vitality-lindy-upkeep-and-sequential-auditing.md) (claim vitality, Lindy upkeep, and sequential auditing),
  - `knowlege-dissimulation-space/01-inquiries/2026-12-open-formalisms-level3-type-theory/09-eigenius-full-read-gap-verdict.md`.

## 1. Context

A full-text audit of `Eigenius` (`arXiv:2608.04457v3` and `arXiv:2611.07432v1`, 14,759 lines) confirmed that `EigenTT` already formalizes proof-relevant dependent type theory, non-factive Artemov justification logic inside `Set`, proposition-relative alternative support families in the provenance semiring `Why(X)` / `PosBool(X)`, and institutional comorphisms. Consequently, `OpenCIC` does not duplicate qualitative provenance semirings or alternative-support families; it cites `Eigenius` directly as its baseline and targets the three verified zero-hit territories (`0` hits on `expir*`, `stale`, `clock`, `revok*`, `lipschitz`, `error bound`, `uncertain`, `succession`, `migration`):

1. **Continuous-time currency and bitemporal validity outside the proof kernel:** empirical warrants lapse over calendar time without any manual withdrawal commit, requiring external clocks so stored kernel certificates remain permanent while preventing hindsight leakage into historical `(t_eff, t_obs)` queries.
2. **Quantitative affine accuracy transport, shared-parameter cancellation, and joint-assumption compatibility:** replacing idempotent Boolean lattice aggregation with the non-commutative affine error-enclosure monoid `(eps, L)`, backward weakest-precondition certification (`Prop A5(c)`), correlated shared-parameter cancellation, and polyhedral feasibility checks across coupled empirical premises.
3. **Guarded-clock stratification (`Prop 6`) and staged micro-kernel succession (`Prop 7`):** keeping classical host axioms stratified off guarded clocks to avoid collapse to `False`, and separating conservative (relative) checker transitions from strengthening (loophole-patching) transitions during `K_n -> K_{n+1}` migrations.

Following the Boulier, Pedrot, and Tabareau (2017) syntactic-model criterion, `OpenCIC` is implemented **library-first over Lean 4** rather than as a new standalone kernel, explicitly recording where a library suffices and where kernel-level extensions would be strictly required.

## 2. Decision

Implement a paired genuine `F2` Lean 4.36.0 module and reusable Python verification engine inside the Science workspace:

1. **Genuine `F2` Lean 4.36.0 module:** [`formal/lean/Noetarium/Semantics/OpenCIC.lean`](../../formal/lean/Noetarium/Semantics/OpenCIC.lean)
   - Contains 16 machine-checked, zero-`sorry`, zero-custom-axiom theorems (`propext`, `Classical.choice`, `Quot.sound` only; compiled with zero errors and zero warnings under Lean 4.36.0):
     - *Pillar 1 (External Bitemporal Currency):* `cert_permanence`, `anti_hindsight_monotone` (including future-commit replay isolation), and `zero_commit_expiry`.
     - *Pillar 2 (Quantitative Affine Accuracy & Cancellation):* `affineComp_assoc`, `affineComp_id_left`, `affineComp_id_right`, `affineComp_noncomm`, `affine_transport_sound`, `composeStage_dom_subset`, `composeStage_dom_strict_witness` (`Prop A5(c)` strict non-associativity of compressed summaries), and `shared_param_cancellation_strict`.
     - *Pillar 3 (Stratification & Staged Succession):* `guarded_clock_em_contradiction` (`Prop 6` collapse), `stratified_guarded_model_consistent` (explicit Topos-of-Trees `Nat -> Prop` consistent model with Lob induction, classical host EM, host forcing, and internal EM separation on `later False`), `prop7_no_self_certifying_extension`, `conservative_succession_preserves`, and `strengthening_succession_separation`.
2. **Reusable Python engine:** [`api/python/science/open_cic.py`](../../api/python/science/open_cic.py)
   - `LeafSpec`, `WithdrawalEvent`, `TypeChangeEvent`, `MaintainedClaim`, `BitemporalLedger`: external wall-clock zero-commit expiry, `(t_eff, t_obs)` bitemporal queries, anti-hindsight replay verification, and type-hash dependency tracking.
   - `AffineBound`, `compose_affine`, `backward_wp_domain` (exact `O(d * |G|)` dynamic programming) vs. `forward_interval_domain`, `AffineForm` / `analyze_shared_parameter_cancellation`, and `check_joint_assumptions_lp` (SciPy HiGHS LP solver).
   - `KernelSpec`, `KernelSuccessionPipeline`, and `evaluate_four_checkers_on_case`: staged `K_n -> K_{n+1}` migration audit and 4-checker benchmark harness.
3. **Explicit Library-First Boundary (Boulier, Pedrot, and Tabareau 2017):**
   - A library encoding over Lean 4 cannot turn affine associativity or bitemporal normalization into kernel definitional conversion, cannot combine unstratified guarded clocks with Lean's classical `Prop` (Theorem 12), cannot force uninstrumented host modules to respect `MaintainedClaim` wrappers or raise logical strength beyond ZFC plus countably many inaccessible cardinals, and incurs LP solver overhead unsuitable inside a tight kernel unification loop.

## 3. Empirical Verification

Evaluated reproducibly via `knowlege-dissimulation-space/02-proposals-and-reports/paper-open-dependent-type-theory-opencic-beyond-eigenius/experiments/run_p06_benchmarks.py` with full outputs recorded in `results/p06_results.json`:

- **Five blind-seeded fault classes (`500` trials total = `100` per class, 4 checkers head-to-head):**
  - Overall decision accuracy: `OpenCIC` library-first **500/500 (100.0%)**, vs. `Lean + Static Date Table` **200/500 (40.0%)**, `Plain Static Lean` **100/500 (20.0%)**, and `Eigenius`-style provenance semiring **100/500 (20.0%)** (on a matched 100-trial explicit committed-withdrawal baseline, both `Eigenius` and `OpenCIC` score `100%`).
  - *Class A (Zero-commit expiry):* `Lean + Dates` and `OpenCIC` detect `100/100`, while `Plain Static` and commit-indexed `Eigenius` detect `0/100`; anti-hindsight replay isolation passes `100/100`.
  - *Class B (Shared-parameter cancellation):* `OpenCIC` achieves `100%` true-fault recall (`50/50`), reduces false alarms on cancelled-safe expressions from `100%` (`50/50`) to `0.0%` (`0/50`) with median tightening factor `19.39x`, and verifies `100,000/100,000` (`100.0%`) Monte Carlo tight-enclosure soundness.
  - *Class C (Joint-assumption incompatibility):* `OpenCIC` HiGHS LP catches `100/100` infeasible regimes (`0/20` false positives on feasible controls) vs. `0/100` for all three baselines.
  - *Class D (Type-only upstream drift on cached cross-store digests):* `OpenCIC` type-hash auditing catches `100/100` vs. `0/100` for value-digest baselines (noting explicitly that single-environment Lean 4 kernel re-elaboration and `CollectAxioms.lean` traverse both types and values).
  - *Class E (Strengthening succession loophole and silent statement weakening):* all baselines catch `50/50` rejected loopholes yet miss `50/50` silently weakened statements (`50/100`), whereas `OpenCIC` catches `100/100`.
- **`Prop A5(c)` transport benchmark (`10,000` random nonlinear chains, `250,000` input-chain pairs):**
  - Canonical `|y|` witness (`41`-point grid): backward WP certifies `41/41 (100.0%)` vs. forward compressed `22/41 (53.7%)`.
  - Across depths `d = 2..6`, backward WP recovers `6,434` additional safe input-chain pairs with **`0` subset violations**; at `d = 6`, certified domain rises from `52.05%` to `60.45%` (`+8.40` percentage points, strictly wider on `1,162/2,000 = 58.1%` of chains).
- **Real `mathlib4` staged version-succession audit (`36,254` commits, `283` real `lean-toolchain` bumps up to `v4.36.0`):**
  - Overall: `120/283 (42.4%)` bumps are empirically conservative (zero `Mathlib/*.lean` adaptations) and `163/283 (57.6%)` require `18,909` file adaptations across bumps (`701` `deprecated` commits repo-wide).
  - Sharp bifurcation between `v4.X.0-rc1` checker transitions (`31` bumps: **0.0%** zero-breakage, median **141**, mean **422.0**, max **3,425** files in `v4.29.0-rc1`) and final `v4.X.0` releases (`39` bumps: **84.6%** zero-breakage, median **0**, mean **4.2** files). Across the 15 largest `Mathlib` areas, normalized bump adaptations per HEAD file peak in `Data` (`3.148`), `GroupTheory` (`3.064`), `NumberTheory` (`2.882`), and `Tactic` (`2.465`), vs. `Topology` (`1.622`) and `Order` (`1.633`).
- **Matched adverse control (runtime overhead):**
  - At `p = 8` across `d = 1..64`, `OpenCIC` bitemporal + affine runs in `0.0035` to `0.0833 ms` (`5.3x` to `147.4x` SHA-256 hash), while full `OpenCIC` with HiGHS LP runs in `0.846` to `1.381 ms` (`1,291x` to `2,634x` hash). At `d = 16` across `p = 2..32`, full `OpenCIC` runs in `0.943` to `1.271 ms` (`2,092x` to `2,862x` hash), confirming practicality for offline/CI verification while precluding unguarded inner-loop kernel calls.

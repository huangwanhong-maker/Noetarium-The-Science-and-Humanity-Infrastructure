# 0227. Claim Vitality, Heavy-Tail Lindy Upkeep, and Anytime-Valid Auditing (`science.claim_vitality` and `Noetarium.Semantics.ClaimVitality`)

- **Status:** Accepted and verified (2026-12-13); implemented as part of Wave 1 of the Open Formalisms research program (`P05`).
- **Date:** 2026-12-13
- **Decided by:** Wanhong HUANG (program directive, 2026-12-13) and Antigravity (implementation and verification).
- **Relates to:**
  - [ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) (Noetarium Lean 4 library),
  - [ADR 0225](0225-revision-rights-signed-graphs-and-cycle-localization.md) (revision rights and cycle localization),
  - `knowlege-dissimulation-space/01-inquiries/2026-12-open-formalisms-level3-type-theory/10-phase0-grounding-audit-and-wave1-kickoff.md`.

## 1. Context

Static verification checks whether a proof term inhabits a type at a single point in time, whereas scientific and formal-library claims live in open systems where upstream dependencies drift, refactorings occur, and audit budgets are strictly finite. Evaluating maintained claims requires separating:

1. empirical multistate survival (maintenance fixes vs. retirement/deletion vs. external scientific conclusion lapse);
2. upkeep budget allocation across heterogeneous hazard rates, reconciling Cho and Garcia-Molina (1999) abandonment behavior under bounded staleness with non-abandonment under unbounded or non-integrable heavy-tail (Lindy) age-loss profiles;
3. sequential audit validity under continuous optional stopping via anytime-valid e-processes rather than fixed-horizon p-values.

## 2. Decision

Implement a dual Python + genuine `F2` Lean 4.36.0 infrastructure pair inside the Science workspace:

1. **Reusable Python module:** [`api/python/science/claim_vitality.py`](../../api/python/science/claim_vitality.py)
   - `kaplan_meier(times, events)`: right-censored Kaplan-Meier survival estimator.
   - `solve_cho_garcia_molina(lambdas, budget, weights)`: exact KKT solver for Poisson staleness minimization reproducing Cho and Garcia-Molina (1999) abandonment thresholds.
   - `solve_linear_age_loss_upkeep(lambdas, budget, weights)`, `solve_prop_a6_sqrt_proxy(...)`, and `solve_uniform_upkeep(...)`: matched comparators for growing-age loss and square-root proxy policies.
   - `run_anytime_eprocess_comparison(...)`: Waudby-Smith and Ramdas (2024) betting e-process comparator against naive peeked fixed-horizon z-tests.
2. **Genuine `F2` Lean 4.36.0 module:** [`formal/lean/Noetarium/Semantics/ClaimVitality.lean`](../../formal/lean/Noetarium/Semantics/ClaimVitality.lean)
   - 11 machine-checked zero-sorry theorems audited in `formal/lean/Tests/AuditAll.lean` using only standard Lean axioms (`propext`, `Classical.choice`, `Quot.sound`), proving exactness of backward weakest-precondition certification (`wpChain_iff_directSafe`) and dominance over conservative summaries (`wpChain_dominates_conservative`), minimal failure-cut absorption (`minimalCut_absorption`), integrable-tail abandonment ceilings (`tailGapSum_le_of_summable_gap`), and the explicit bounded Pareto/Lindy counterexample `lindyLoss k = 1 - 1/(k+1)` proving unbounded divergence of cumulative marginal checking value (`lindyLoss_tailGapSum_unbounded`).

## 3. Empirical Verification

- Evaluated strictly out-of-time on the real `36,254`-commit `mathlib4` git repository (`v4.36.0`, landmark `T0 = 5c3d6a8766`, `6,389` files, `15,583` post-`T0` commits over `548.02` days):
  - `1`-year fix-free survival `54.12%` (`3,374` files fixed in `1.50` yr), `1`-year retirement-free survival `94.93%` (`458` retired), vs. Shojania et al. (2007) `85%` 1-year clinical review survival.
  - Direct falsification test of `Prop 32`: raw dependent count (`p = 0.973` detection; `p = 0.357` time-to-fix) and distinct importer areas (`p = 0.463`; `p = 0.949`) are null, whereas closed consumer check triangles show significant positive fix detection (`beta = +0.0552, p = 0.0040`) and borderline faster time-to-fix (`beta = -0.0947, p = 0.0465`, tiny `R^2 = 0.0085`).
  - Out-of-time held-out fix ROC-AUC: `Patel et al.` `proof/stmt` ratio alone scores `0.4813` (below chance univariately), vs. `0.7348` for file length and `0.7428` for 5-fold CV multi-axis prediction.
  - Across the 15 largest `Mathlib` areas (`annual_fix_rate` from `0.532` in `Data` to `1.180` in `Geometry`), Cho and Garcia-Molina abandons `5/15` areas at `B = 2.0` and `10/15` at `B = 0.5`, while growing-age loss abandons `0/15`; `Prop A6` sqrt-proxy underperforms uniform (`12.300` vs. `12.238`).
  - Anytime-valid e-process holds empirical Type-I error to `0.014 <= 0.05` with `0.887` power (`2,000` streams, `T = 200`), while naive optional stopping inflates Type-I error to `0.3115`.
- Covered by automated unit tests in [`api/tests/check_wave1_open_formalisms.py`](../../api/tests/check_wave1_open_formalisms.py).

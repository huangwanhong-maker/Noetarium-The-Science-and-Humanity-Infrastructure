# 0247. Morphogenetic Seed-Cell Evolutionary Algorithms: Cue-Guarded Compression, Separated Developmental Membranes, Adaptive Stopping DP, and Unbiased IPW Pruning Audits (`science.morphogenetic_ea` and `Noetarium.Field.MorphogeneticEA`)

- **Status:** Accepted and verified (2026-12-13); implemented as part of Wave 6 of the Open Formalisms research program (`P21`).
- **Date:** 2026-12-13
- **Decided by:** Wanhong HUANG (program directive, 2026-12-13) and Antigravity (implementation and verification).
- **Relates to:**
  - [ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) (Noetarium Lean 4 library),
  - [ADR 0232](0232-mortal-invariants-redundancy-floors-and-quarantine-membranes.md) (`Noetarium.Semantics.MortalInvariants` observation-fiber breaches and quarantine membranes),
  - [ADR 0236](0236-dual-dueling-evolutionary-verification-and-viability-kernels.md) (`Noetarium.Field.DualEvolutionaryVerification` evolutionary dynamics and viability),
  - [ADR 0242](0242-two-tier-search-open-languages-and-kraft-nonstarvation.md) (`Noetarium.Semantics.SearchOpenLanguage` compression tradeoffs and open-environment adaptation).

## 1. Context

Developmental and generative-compression evolutionary algorithms (`Reduce: P -> Z`, `Vary` in compressed seed space `Z`, and `Cultivate: Z -> P`) promise rapid multi-scale synthesis across combinatorial, programmatic, and controller phenotypes. However, deploying naive indirect encodings or DreamCoder-style wake-sleep compression inside noisy, shifting open environments exposes four structural failure modes:

1. **Unactivated-Branch MDL Erasure Hazard (`L_0 < L_0 + L_1`):** A cue-branched developmental seed `Z` carrying an active epoch-1 branch `b_0` (length `L_0`) and a dormant plasticity branch `b_1` (length `L_1 > 0`, triggered only under environmental cue `c_1`) incurs zero epoch-1 data loss when `b_1` is stripped. Static epoch-1 MDL therefore strictly selects the pruned seed (`beta * L_0 < beta * (L_0 + L_1)`), deterministically erasing dormant adaptive capacity. Upon epoch-2 cue switch `c_0 -> c_1`, the MDL-pruned seed suffers `100%` adaptation loss (`= 1`) whereas the cue-guarded seed achieves `0` loss. Preserving `b_1` is optimal under shift-aware MDL strictly above the exact phase boundary `rho* = beta * L_1`.
2. **Scalar Developmental Membrane SNR Invariance (`alpha * g_sig / (alpha * g_noise) = g_sig / g_noise`):** Developmental rollouts must simultaneously admit weak environmental cue signals (`g_sig`) and buffer high perturbation noise (`g_noise`). Any undifferentiated scalar attenuation `alpha in (0, 1]` cancels identically between signal and noise, leaving channel SNR invariant (`1.0x` gain) and forcing an impossible trade-off between cue deafness and developmental damage. Decoupling cue admission from noise buffering via a separated two-gate membrane `(alpha_cue, alpha_noise)` with `0 < alpha_noise < alpha_cue` strictly amplifies SNR by `alpha_cue / alpha_noise` per stage and compounds exponentially as `(alpha_cue / alpha_noise)^n` across `n`-stage developmental cascades.
3. **Shift-Blind Fixed-Horizon Rollout Over-Investment (`V(j, t)`):** Spending a fixed cultivation horizon `t_fix` regardless of per-step environmental shift risk `rho` either under-develops phenotypes in low-shift regimes or loses accumulated progress to mid-rollout environmental shifts in high-shift regimes. Exact finite-horizon Bellman dynamic programming `V(j, t) = max(commitValue j, (1 - rho) * E[V(j', t + 1) | j] + rho * shiftValue)` yields provably optimal stopping over all deterministic stopping policies and monotonically contracts optimal stopping time `t*(rho)` as shift risk `rho` rises.
4. **Silent Bias of Zero-Audit Deterministic Rollout Pruning (`q = 0` vs. IPW `1 / q`):** Early pruning of slow-starting ("late-blooming") developmental rollouts saves compute but introduces unmeasured silent selection bias whenever pruned branches are discarded without auditing (`q = 0`). Auditing early-pruned rollouts independently with positive probability `q > 0` and weighting post-cultivation payoffs by `1 / q` yields an exact unbiased Horvitz--Thompson / inverse-probability-weighted (IPW) estimator with exact closed-form variance `((1 - q) / q) * v^2`, eliminating silent pruning bias while rescuing late-blooming seeds.

In addition, honest engineering evaluation requires charging **all** reverse-compression (`Reduce`), developmental cultivation (`Cultivate`), membrane-filtering, bit-storage, and audit costs against the **exact same** total compute-bit budget as direct-phenotype baselines, including on stationary non-shifting (`rho = 0.0`) adverse controls where direct grouped mutation incurs zero compression overhead.

## 2. Decision

Adopt the Cue-Guarded Morphogenetic Seed-Cell Evolutionary Algorithm (`MGEA`) architecture backed by a genuine `F2` Lean 4.36.0 formalization and a reusable Python scientific engine:

1. **Genuine `F2` Lean 4.36.0 module:** [`formal/lean/Noetarium/Field/MorphogeneticEA.lean`](../../formal/lean/Noetarium/Field/MorphogeneticEA.lean) (`namespace Noetarium.Field.MorphogeneticEA`)
   - Contains `20` machine-checked, zero-`sorry`, zero-`F0`-lookup-table, zero-custom-axiom theorems (verified read-only via `lake env lean -DautoImplicit=false` with `0` errors and `0` warnings; `#print axioms` confirms standard axioms `[propext, Classical.choice, Quot.sound]` only across all `20` theorems):
     - *Unactivated-Branch MDL Erasure Hazard (`5` theorems):* `pruneDormant_preserves_epoch1_behavior`, `naive_mdl_prefers_erasing_dormant_branch`, `naive_mdl_erases_dormant_cue_branch`, `shift_aware_mdl_preserves_dormant_branch` (exact phase boundary `rho* = beta * L_1`), and `multi_cue_erasure_regret_lower_bound`.
     - *Separated Developmental Membrane Schedule (`5` theorems):* `scalar_membrane_cannot_improve_snr`, `typed_membrane_snr_gain_factor`, `typed_membrane_strictly_improves_snr`, `typed_membrane_beats_every_scalar_membrane`, and `multistage_typed_membrane_compounds_snr`.
     - *Exact Shift-Dependent Adaptive Stopping DP `V(j, t)` (`6` theorems):* `adaptive_dp_bellman_equation`, `adaptive_dp_ge_commit`, `adaptive_dp_bellman_optimal` (optimality over all deterministic stopping policies `pi : S -> Nat -> Bool` and exact attainment by `optimalStopPolicy`), `adaptive_dp_antitone_in_shift_risk`, `higher_shift_risk_lowers_continuation_value`, and `higher_shift_risk_expands_stopping_region`.
     - *Randomized Unbiased Pruning Audit via IPW (`4` theorems):* `randomized_pruning_audit_unbiased`, `ipw_audit_variance_exact`, `population_ipw_audit_unbiased`, and `deterministic_zero_audit_silent_bias`.
2. **Reusable Python engine:** [`api/python/science/morphogenetic_ea.py`](../../api/python/science/morphogenetic_ea.py)
   - `solve_adaptive_training_stopping_dp(rho, horizon, reward_grid)`: exact backward-induction DP solver returning `V(j, t)`, continuation table `Q(j, t)`, optimal stopping policy, stopping thresholds `j*(t)`, analytical expected stopping time `t*(rho)`, analytical fixed-horizon baselines, and Monte Carlo rollout simulator.
   - Structural primitives: `evaluate_mdl_erasure_hazard`, `MembraneSchedule` (`scalar` vs. `typed`), and `IPWPruningAuditor`.
   - Full-cost-accounted pure black-box evolutionary solvers (`CostModel`, `CostLedger`, `MorphogeneticTask`, zero target peeking):
     - `MorphogeneticEA` (`Reduce` with cue-branch plasticity guard at `beta * L_1 < rho`, `Vary` in compressed seed space, `Cultivate` with separated two-gate membrane `(0.90, 0.15)` + adaptive stopping DP `V(j, t)` + randomized IPW pruning audit `q = 0.18`, and `Pareto Evaluate`).
     - Matched comparators: `GroupedDirectMutationEA`, `OneWayDevelopmentalHybrID`, `NaiveMDLCompressionEA` (DreamCoder-style without cue-branch guard and `q = 0` pruning), and `StaticUnmodifiedEA`.

## 3. Empirical Verification

Evaluated reproducibly via `knowlege-dissimulation-space/02-proposals-and-reports/paper-morphogenetic-seed-cell-evolutionary-algorithms/experiments/run_p21_benchmarks.py` with full numerical telemetry in `results/p21_results.json` and visually verified 300-DPI classical serif vector PDFs (`figures/fig_p21_dp_calibration_and_mdl_hazard.pdf`, `figures/fig_p21_mgea_head_to_head.pdf`):

- **Analytical and Structural Audits:**
  - *MDL Erasure Phase Boundary (`L_0 = 22` bits, `L_1 = 18` bits, `beta = 0.0022`):* Exact boundary `rho* = beta * L_1 = 0.0396`. Static epoch-1 MDL strictly prefers pruning (`0.0484 < 0.0880`) and suffers `100%` epoch-2 loss (`1.0` vs. `0.0`), whereas shift-aware MDL at `rho = 0.15` strictly prefers the cue-guarded seed (`0.0880 < 0.1984`).
  - *Separated Membrane SNR (`g_sig = 0.35`, `g_noise = 1.05`, raw SNR `= 0.3333`):* Every scalar attenuation `alpha in {0.15, 0.35, 0.55, 0.75, 0.90, 1.00}` yields exact SNR `0.3333` (`1.000x` gain, zero invariant error). Typed membrane `(0.90, 0.15)` achieves exact single-stage SNR `2.0000` (`6.000x` gain) and `5`-stage cascaded SNR `2,592.0` (`7,776.0x` raw SNR).
  - *IPW Pruning Audit Sweep (`5,000` pruned branches/level):* At `q = 0.18`, empirical per-sample IPW variance (`1.3647`) matches exact theoretical variance `((1 - q) / q) * E[v^2] = 1.3663` with near-zero bias (`-0.0173`), contrasted against `-0.5241` zero-audit silent bias at `q = 0.0` and `-0.1991` biased early-proxy error.
- **Tier 1 Calibration (`V(j, t)` Across `rho in {0.0, 0.05, 0.10, 0.20, 0.35}`, `2,000` rollouts per `rho`, `M = 12`, `T = 20`):**
  - Strictly monotone `t*(rho)` and `V(0, 0)` across all `5` shift risks (`max` payoff MC error `= 0.0038`, `max` stopping-time MC error `= 0.068` steps):
    - `rho = 0.00`: `V(0, 0) = 0.8245` (`MC 0.8235 +- 0.0039`), `t* = 19.92` (`MC 19.91`), `j* = 12`, matching optimal `t_fix = 20` (`0.8245`).
    - `rho = 0.05`: `V(0, 0) = 0.3594` (`MC 0.3556 +- 0.0146`), `t* = 9.20` (`MC 9.27`), `j* = 8`, beating oracle best fixed `t_fix = 11` (`0.3504`, `+2.57%`) and full horizon `t_fix = 20` (`0.2956`, `+21.58%`).
    - `rho = 0.10`: `V(0, 0) = 0.2221` (`MC 0.2205 +- 0.0109`), `t* = 5.56` (`MC 5.57`), `j* = 6`, beating oracle best fixed `t_fix = 7` (`0.2182`) and `t_fix = 20` (`0.1002`, `+121.66%`).
    - `rho = 0.20`: `V(0, 0) = 0.1209` (`MC 0.1191 +- 0.0055`), `t* = 2.58` (`MC 2.60`), `j* = 3`, beating oracle best fixed `t_fix = 4` (`0.1204`) and `t_fix = 20` (`0.0095`, `12.7x`).
    - `rho = 0.35`: `V(0, 0) = 0.0682` (`MC 0.0683 +- 0.0036`), `t* = 1.69` (`MC 1.69`), `j* = 2`, beating oracle best fixed `t_fix = 2` (`0.0675`) and `t_fix = 20` (`0.0001`, `682x`).
- **Tier 2 Head-to-Head Multi-Scale Synthesis (`120` shifting tasks across `rho in {0.05, 0.15, 0.30}`, `40` per `rho`, `3` domains, equal all-in budget `280.0` compute-bit units):**
  - **MGEA (Cue-Guarded):** pre-shift `0.7956`, immediate post-shift `0.7436`, final post-shift **`0.8485`** (by `rho`: `0.8653` at `0.05`, `0.8639` at `0.15`, `0.8162` at `0.30`), dormant-cue retention **`90.0%`** (`91.4%`, `90.1%`, `88.5%`), all-in efficiency **`0.3041`** fit/100 units, adaptive cultivation steps monotonically decreasing with `rho` (`439.7 -> 387.9 -> 331.3`), and IPW audit bias **`+0.0057`** across `24,654` pruned rollouts (`4,486` audited, `71` late bloomers rescued; per-task 95% CI `[-0.0085, +0.0207]` containing `0.0`) versus `-0.5438` zero-audit silent bias.
  - **One-Way Developmental (HybrID):** pre-shift `0.8219`, immediate post-shift collapse to `0.1493`, final post-shift `0.5485`, dormant retention `0.0%`, all-in efficiency `0.1964`, zero-audit silent bias `-0.4328`.
  - **Grouped Direct Mutation:** pre-shift `0.6333`, immediate post-shift collapse to `0.1688`, final post-shift `0.5411`, dormant retention `0.0%`, all-in efficiency `0.1939`.
  - **Naive MDL Compression (No Cue Guard):** pre-shift `0.7856`, catastrophic immediate post-shift collapse to `0.1669` (erased dormant branch), final post-shift `0.5380`, dormant retention `0.0%`, all-in efficiency `0.1929`, zero-audit silent bias `-0.3295`.
  - **Static Unmodified EA:** pre-shift `0.5380`, immediate post-shift `0.2116`, final post-shift `0.4245`, dormant retention `0.0%`, all-in efficiency `0.1521`.
- **Honest Matched Adverse Control (`40` Stationary Non-Shifting Tasks, `rho = 0.0`, `10` local non-modular residuals, equal all-in budget `280.0`):**
  - **One-Way Developmental (HybrID):** **`0.8316`** (95% CI `[0.8098, 0.8534]`), efficiency `0.2976` (`215.7` evals, `0.0` reduction cost).
  - **Grouped Direct Mutation:** **`0.7458`** (95% CI `[0.7268, 0.7648]`), efficiency `0.2672` (`275.0` evals, `0.0` reduction cost, `0.0` cultivation cost).
  - **Static Unmodified EA:** `0.6532` (CI `[0.6392, 0.6671]`), efficiency `0.2340` (`275.0` evals).
  - **Naive MDL Compression (No Cue Guard):** `0.6172` (CI `[0.5827, 0.6516]`), efficiency `0.2211` (`86.9` evals).
  - **MGEA (Cue-Guarded):** `0.5958` (CI `[0.5717, 0.6199]`), efficiency `0.2135` (`142.5` evals; `55.8%` of total budget spent on `Reduce`, `Cultivate`, and `IPW Audit` with zero environmental shift payoff).
  - **Honest Overhead Finding:** On stationary (`rho = 0.0`) tasks containing non-modular residuals, `Grouped Direct Mutation` outperforms `MGEA` by **`+0.1499`** fitness (`+0.0537` all-in efficiency, `+25.2%` relative) once full `Reduce(P -> Z)` and developmental rollout costs are charged honestly.

## 4. Consequences

- All morphogenetic or wake-sleep compression EAs deployed in open, shifting environments (`rho > beta * L_1`) MUST enable a cue-branch plasticity guard during `Reduce(P -> Z)` to prevent unactivated-branch MDL erasure.
- All noisy developmental rollout pipelines MUST implement separated cue-admission vs. noise-buffering membranes (`0 < alpha_noise < alpha_cue`) rather than scalar attenuation schedules, which provably cannot improve channel SNR.
- Developmental cultivation horizons MUST be governed by shift-aware Bellman stopping `solve_adaptive_training_stopping_dp(rho, horizon, reward_grid)` rather than fixed horizons, preventing both under-development at low `rho` and shift-induced rollout loss at high `rho`.
- Any early-stage rollout pruning heuristic MUST incorporate a strictly positive randomized IPW audit probability `q > 0` (weighted by `1 / q`) so pruned-branch value estimation remains provably unbiased and late-blooming lineages remain recoverable.
- For strictly stationary (`rho = 0.0`) tasks with substantial non-modular local residuals and no anticipated cue switch, practitioners SHOULD select `Grouped Direct Mutation` or `One-Way Developmental (HybrID)` over full `MGEA` to avoid the documented `55.8%` all-in compression and cultivation overhead.

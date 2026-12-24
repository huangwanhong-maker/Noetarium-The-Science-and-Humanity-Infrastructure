# 0231. Four-Pillar Verification Foundations, Compositional Contracts, and Adaptive Experiment Bounds for AI-Evolved Science (`science.ai_science_verification` and `Noetarium.Semantics.AIScienceVerification`)

- **Status:** Accepted and verified (2026-12-13); implemented as part of Wave 3 of the Open Formalisms research program (`P01`).
- **Date:** 2026-12-13
- **Decided by:** Wanhong HUANG (program directive, 2026-12-13) and Antigravity (implementation and verification).
- **Relates to:**
  - [ADR 0185](0185-lean-categorical-verification-and-hermeneia.md) (Noetarium Lean 4 library),
  - [ADR 0228](0228-open-cic-maintained-claims-accuracy-transport-and-succession.md) (`OpenCIC` external currency, affine accuracy transport, and staged succession),
  - [ADR 0229](0229-five-axis-closure-lattice-lindblad-rigidity-and-retention.md) (five-axis closure lattice and open-system rigidity),
  - [ADR 0230](0230-repair-degree-tradeoff-trilemma-and-operational-elegance.md) (repair-degree tradeoff trilemma and operational elegance),
  - `knowlege-dissimulation-space/01-inquiries/2026-12-open-formalisms-level3-type-theory/00-living-discussion-and-paper-plan.md` (`P01`).

## 1. Context

AI-synthesized scientific pipelines increasingly compose thousands of formally typed models, numerical integrators, feedback controllers, and adaptive experimental protocols. Closed-equilibrium type-primacy treats syntactic well-typedness and static formal proof checking as sufficient epistemic guarantees. Four structural failures expose the limits of type-primacy when formal claims interact with open physical environments and adaptive experimenters:

1. **Independence of four operational verification pillars:** Deductive validity, empirical falsifiability and corroboration, dynamical operating-regime stability, and acyclic grounded provenance are logically independent; satisfying any three pillars does not entail the fourth.
2. **Compositional error transport and coupled-feedback instability:** Composing individually accurate stages obeys affine robust-inclusion error transport (`d_Z <= eps_g + L_g * eps_f`), yet coupling two individually contracting stages in a feedback loop can still cross the spectral-radius cliff (`rho(loop) > 1`) and diverge exponentially even when every local single-stage contract passes. Conversely, conservative global Lipschitz small-gain bounds over-reject genuinely stable nonlinear saturating systems, requiring paired Lyapunov or empirical regime certification.
3. **Adaptive-experiment error amplification:** Open-loop testing over fixed intervention sequences bounds worst-case static discrepancy `delta_*`, yet an adaptive experimenter selecting action `a_{t+1}` from prior outcome `y_t` amplifies discrepancy by up to `C_pi <= min(|A|, |Y|)^{H-1}`, with exact minimax worst-case separation governed by the unnormalized dynamic-programming recursion `D_H(p, q)` (and bounded linearly by `sum_{t < H} delta_t` only when internal per-step state-transition kernels are controlled).
4. **Conditional scientific release blowup:** Filtering or releasing results on a rare positive-probability event `S` inflates unconditional total-variation closeness `delta` by up to `min(1, delta / max(P(S), Q(S)))`, allowing nominally `1%`-close transcript laws to disagree with probability `1.0` on released outcomes when `P(S) = 0.01`.

## 2. Decision

Implement a paired genuine `F2` Lean 4.36.0 formalization and reusable Python verification engine inside the Science workspace:

1. **Genuine `F2` Lean 4.36.0 module:** [`formal/lean/Noetarium/Semantics/AIScienceVerification.lean`](../../formal/lean/Noetarium/Semantics/AIScienceVerification.lean)
   - Contains 18 machine-checked, zero-`sorry`, zero-custom-axiom theorems (`propext`, `Classical.choice`, `Quot.sound` only; compiled read-only under Lean 4.36.0 with zero errors and zero warnings):
     - *Section 1 (Four-Pillar Separation):* `three_pillars_not_imply_regime`, `three_pillars_not_imply_empirical`, `three_pillars_not_imply_deductive`, `three_pillars_not_imply_provenance`, and `four_pillar_iterated_safety`.
     - *Section 2 (Robust-Inclusion Contracts & Coupled-Feedback Instability):* `robust_contract_comp`, `robust_contract_chain`, `small_gain_loop_stable`, and `feedback_loop_diverges` (exact `2 x 2` rational contraction pair `mapA = [[1/2, 4/3], [0, 1/2]]`, `mapB = [[1/2, 0], [4/3, 1/2]]`, each strictly contracting with factor `2/3 < 1` in weighted norms `normA` and `normB`, yet `mapB o mapA` has exact rational eigenvalue `9/4 > 1` on `(1, 3)` and diverges exponentially).
     - *Section 3 (Adaptive-Experiment Amplification & Exact Recursion):* `adaptive_amplification_factor_bounds` (`1 <= C_pi <= min(|A|, |Y|)^{H-1}`), `adaptive_transcript_tv_bound` (`TV(P^pi, Q^pi) <= sum_a c_a delta_a <= C_pi delta_*`), `adaptive_dp_exact` (`Delta_H = D_H(p, q)` attained by a deterministic policy tree), `adaptive_tv_recursion` (`D_H(p, p) <= sum_{t < H} delta_t`), and `adaptive_amplifies_shift` (explicit witness for every alphabet size `k >= 2` with open-loop TV `1/k`, adaptive TV `1`, and `C_pi = k`).
     - *Section 4 (Conditional Scientific Release & Sharpness):* `tv_event_bound`, `conditional_release_event_bound`, `conditional_release_tv_bound`, and `conditional_release_sharpness` (exact equality on `Fin 3` for every `0 <= delta <= gamma <= 1`).
2. **Reusable Python engine:** [`api/python/science/ai_science_verification.py`](../../api/python/science/ai_science_verification.py)
   - `ProvenanceGraph` and `FourPillarContract`: Kahn topological-rank acyclicity and grounded-ancestry checks, falsifiability witness gating, empirical and adaptive tolerance auditing, and regime stability auditing.
   - `StageContract` and `compose_robust_contracts`: exact multi-stage affine error propagation `eps_g + L_g * eps_f` with interface robust-inclusion margin tracking.
   - `check_coupled_feedback_small_gain` and `canonical_contraction_instability_pair`: combined local gain, small-gain product, exact spectral radius `rho(A_loop)`, and nonlinear Lyapunov/rollout stability diagnostics separating missed local instabilities from conservative small-gain false alarms.
   - `ReactiveModel`, `build_mirror_amplification_models`, `exact_dp_optimal_adversary`, `open_loop_tv_exact`, and `adaptive_experiment_tv_recursion`: exact unnormalized minimax DP `D_H(p, q)`, causal policy TV evaluation, `C_pi` factor computation, and per-step kernel discrepancy bounds.
   - `conditional_release_bound`: exact conditional TV, event discrepancy, and `min(1, delta / max(P(S), Q(S)))` verification.
   - `run_type_valid_regime_broken_suite`: 400-scenario four-domain head-to-head verifier benchmark with matched nonlinear and conservative-bound adverse controls.

## 3. Empirical Verification and Matched Adverse Controls

Evaluated reproducibly via `knowlege-dissimulation-space/02-proposals-and-reports/paper-beyond-closed-equilibrium-type-primacy-ai-science/experiments/run_p01_benchmarks.py`, recording full outputs in `results/p01_results.json` and visually inspected 300-DPI vector figures in `figures/fig_p01_feedback_and_adaptive_tv.pdf` and `figures/fig_p01_four_pillar_benchmark.pdf`:

- **Benchmark 1: "Type-Valid, Regime-Broken" Compositional Pipeline Suite (`400` scenarios = `100` each across stiff chemical kinetics ODE, ecological Lotka-Volterra harvest control, PID actuator saturation, and adaptive scientific hypothesis testing; `260` unsafe, `140` safe including `72` matched adverse controls):**
  - *Static Type-Checker Only:* detection `7.7%` (`20/260`), FPR `0.0%` (`0/140`), overall accuracy `40.0%`.
  - *Local Individual V&V:* detection `15.4%` (`40/260`), FPR `0.0%` (`0/140`), overall accuracy `45.0%`.
  - *Small-Gain Compositional Baseline:* detection `67.3%` (`175/260`), FPR `51.4%` (`72/140`), overall accuracy `60.8%`. Across domains, detection rates are `84.6%` (stiff kinetics), `69.2%` (Lotka-Volterra), `66.2%` (PID saturation, missing `22/45` locally small-gain stable actuator saturation escapes), and `49.2%` (adaptive hypothesis testing, catching adaptive amplification while missing conditional-release blowups and provenance cycles).
  - *4-Pillar Robust-Inclusion + Adaptive-TV + Lyapunov/DP Verifier:* detection `100.0%` (`260/260`), FPR `0.0%` (`0/140`), overall accuracy `100.0%`.
  - *Matched Adverse Control (Small-Gain Conservatism vs. Lyapunov/DP Recovery):* On the `54` genuinely stable nonlinear saturating dynamical systems across Domains 1 to 3, the Small-Gain baseline exhibits a `100.0%` (`54/54`) false-alarm rate (`14/22` points along the continuous Michaelis-Menten coupling sweep `g in [0.25, 0.78]`), and `100.0%` (`72/72`) including the `18` benign memoryless adaptive controls where `C_pi * delta_* > tol` while exact `D_H <= tol`. Exact Lyapunov/rollout and exact DP verification recover `100.0%` of these controls (`0/72 = 0.0%` false alarms).
  - *Honest Adverse Control of Finite-Horizon Rollouts:* For slow linear instabilities `rho in {1.005, 1.01, 1.02, 1.05, 1.08}` with safe radius `5.0`, naive `T = 20` empirical rollout misses `5/6` unstable systems (`||x_20|| in [1.105, 4.661] <= 5.0`), whereas pairing empirical rollout with analytical spectral/Lyapunov checks catches `6/6`, establishing why neither purely empirical rollouts nor purely conservative small-gain bounds suffice alone.
- **Benchmark 2: Adaptive-Experiment Amplification (`H = 1..8`, `|A| = |Y| in {2, 3, 4}`) and Conditional Release Sweep (`P(S) in [0.02, 1.0]`):**
  - Exact DP `D_H(p, q)` attains the theoretical exponential bound `min(|A|, |Y|)^{H-1}` across all `24` `(k, H)` pairs (`0` discrepancies): at `H = 8`, open-loop `delta_*` falls to `1/128 = 0.007813` (`k = 2`), `1/2187 = 0.000457` (`k = 3`), and `1/16384 = 0.000061` (`k = 4`), while exact adaptive DP reaches `D_8 = 1.0000` (`128x`, `2,187x`, and `16,384x` amplification).
  - Randomized mixture policies at `k = 3, H = 4` match `TV(P^pi, Q^pi) = C_pi * delta_*` to machine precision (`max gap = 6.66e-16`) across `lambda in {0.0, 0.2, 0.4, 0.6, 0.8, 1.0}`.
  - Conditional release curves across `22` log-spaced `P(S) in [0.02, 1.0]` for `delta in {0.01, 0.02, 0.05}` attain exact sharpness (`tightness = 1.0000`), and `5,000/5,000` (`100.0%`) random `Fin 8` distribution trials obey `TV(P(.|S), Q(.|S)) <= min(1, delta / max(P(S), Q(S)))` with `0` violations and empirical maximum tightness `0.9998`.
- **Benchmark 3: Coupled-Feedback Small-Gain Margin Sweep (`L_f * L_g in [0.2, 2.5]`):**
  - Along the `50`-point `2 x 2` locally contracting family `A(c), B(c)` (`c in [0, 1.44]`), individual stage eigenvalues stay `0.5 < 1` and individual weighted-norm contraction factors stay `<= 2/3 < 1` (`100.0%` local contract pass rate), while `rho(B A)` crosses the exact stability cliff `1.0` at `c = 3/4` (`24/50` unstable loops). At the Lean Theorem 9 witness `c = 4/3`, `rho(B A) = 9/4 = 2.25` and the relative norm reaches `11,057,332.32` at `T = 20`.
  - Along the matched `47`-point scalar/nonlinear sweep `L_f * L_g in [0.2, 2.5]`, linear positive feedback diverges for all `L_f * L_g > 1.0` while the soft-saturating negative-feedback control stays strictly bounded (`31/47` conservative small-gain false alarms cleanly avoided by Lyapunov/rollout verification).

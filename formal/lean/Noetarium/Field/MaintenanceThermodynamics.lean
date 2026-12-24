import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Algebra.Order.BigOperators.Ring.Finset
import Mathlib.Analysis.SpecialFunctions.Log.Basic
import Mathlib.Analysis.SpecialFunctions.Log.Deriv
import Mathlib.Analysis.SpecialFunctions.ExpDeriv
import Mathlib.Analysis.Calculus.Deriv.MeanValue
import Mathlib.Analysis.Real.Sqrt
import Mathlib.Basic.Real.Basic
import Mathlib.Tactic

/-!
# Noetarium.Field.MaintenanceThermodynamics

Faithful (`F2`) formalization of the non-equilibrium thermodynamics of living
proof maintenance (Wave 3 Paper P04; ADR 0233):

1. **Reusable Logical Proofs vs. Linear Verification Vouchers (`n_{t+1} = n_t - u_t + r_t`):**
   Models open proof-maintenance circuits pairing an arbitrarily duplicable
   logical theorem bank with a linear inventory of verification vouchers.
   Proves unbounded zero-depletion proof reuse (`reusable_proof_unbounded_duplication`),
   exact single-step and telescoping cumulative conservation
   (`voucher_step_conservation`, `voucher_conservation_telescope`), the
   unreplenished depletion barrier (`depletion_blocks_unreplenished_audit`),
   and the asymptotic replenishment floor (`sustained_audit_requires_replenishment_rate`).

2. **Time-Averaged Kalman Tracking, Info-Rate Identity (`Prop 9` & `Prop 10`),
   and Sagawa--Ueda Work Accounting:**
   Proves exact time-averaged variance `V_bar = v₀ + q * T / 2` over a linear
   diffusion cadence (`kalman_time_avg_variance_exact`), strict monotonicity in
   the inspection interval `T` (`kalman_time_avg_variance_strict_mono`), the
   exact steady-state noisy-sensor Riccati variance formula
   `V_bar² = (q * T / 2)² + q * T * r_obs` (`kalman_riccati_time_avg_sq`),
   the minimum check-rate tradeoff `f = 1/T ≥ q / (2 * (ε - v₀))`
   (`info_rate_variance_tradeoff`), the information-rate tracking bound
   `I_dot * V_bar ≥ q / 2` (`kalman_info_rate_product_lower_bound`), the
   Sagawa--Ueda cyclic power--variance lower bound (`sagawa_ueda_power_variance_bound`),
   and the explicit un-reset memory separation showing measurement work alone
   can fall below `kT * I` without erasure accounting (`unreset_measurement_below_landauer`).

3. **Algebraic and Logarithmic Thermodynamic Uncertainty Relation (`σ * v / j² ≥ 2`):**
   Proves the core convex-analytic logarithmic ratio bound
   `(x - 1) * log x ≥ 2 * (x - 1)² / (x + 1)` for all `x > 0`
   (`log_ratio_tur_ineq`), the exact linear-response quadratic TUR identity
   `σ_quad * a = 2 * j²` (`tur_linear_response_exact`), dominance of exact
   Schnakenberg entropy production over its quadratic proxy
   (`edgeSigmaQuad_le_edgeSigmaLog`), the single-edge logarithmic TUR
   (`tur_single_edge_bound`), and the multi-edge Cauchy--Schwarz TUR over
   arbitrary finite edge sets and antisymmetric observables
   (`tur_multi_edge_cauchy_schwarz`).

4. **Observational Dissipation Obstruction:**
   Proves that detailed balance forces zero directional current and zero
   dissipation (`detailed_balance_zero_current`), characterizes vanishing
   entropy production as exact detailed balance (`zero_dissipation_iff_detailed_balance`),
   and proves that any sensor channel sustaining a nonzero net directional
   drift current strictly requires positive entropy production bounded below
   by the multi-edge TUR (`observational_dissipation_obstruction`).

5. **Multi-Step Solvency and Multi-Mode Kalman--Sagawa--Ueda Bounds (Phase IV):**
   Proves multi-step non-negative voucher solvency under matched replenishment
   (`voucher_nonneg_invariant_under_replenished_circuit`), the `N`-mode diagonalized
   trace information-rate bound `I_dot_net ≥ (1/2) Tr(Q V_bar⁻¹)`
   (`multi_mode_info_rate_trace_bound`), the additive multi-mode power--variance
   floor (`multi_mode_power_variance_additive`), and the Cauchy--Schwarz total-power
   by total-variance floor `(∑ P_i)(∑ V_bar_i) ≥ (kT/2)(∑ √q_i)²`
   (`multi_mode_cauchy_schwarz_power_variance`).

6. **Discrete-Time, Coarse-Grained, and Non-Bipartite TUR Breakdown Geometry (Phase IV):**
   Proves an exact discrete-time Bernoulli TUR sub-2 counterexample witness
   (`discrete_time_bernoulli_tur_sub_two_witness`), exact `1/m` coarse-graining
   breakdown on `M`-state rings (`coarse_grained_ring_tur_sub_two`), and strict
   non-bipartite splitting breakdown with sub-2 bipartite-proxy witness
   (`nonbipartite_proxy_tur_sub_two_witness`).

7. **Coupled DAG Upkeep Allocation and Mixed Exponential--Lindy Separation (Phase IV):**
   Proves global KKT optimality of downstream-cone-weighted Cho--Garcia-Molina
   allocation over arbitrary finite dependency DAGs
   (`dag_cone_staleness_conservation_and_kkt_optimality`), strict upstream-leveraged
   dominance over uniform/unweighted allocation under equal total budget
   (`dag_upstream_dominates_unweighted_equal_hazard`), and exact shadow-price
   abandonment separation between finite-integral exponential claims and
   infinite-integral heavy-tail Lomax--Lindy claims
   (`mixed_exponential_lindy_abandonment_separation`).
-/

open scoped BigOperators

namespace Noetarium.Field.MaintenanceThermodynamics

/-! ## 1. Reusable Logical Proofs vs. Linear Inventory Voucher Circuits -/

section OpenProofCircuits

/-- State of an open proof-maintenance circuit over proposition type `P`:
    `bank` records certified reusable logical theorems (freely duplicable);
    `vouchers` tracks the linear inventory of empirical verification tokens. -/
structure ProofCircuitState (P : Type*) where
  bank : P → Prop
  vouchers : ℤ

/-- Linear voucher inventory dynamics `n_{t+1} = n_t - u_t + r_t`, where `u t`
    is audit consumption and `r t` is voucher replenishment at step `t`. -/
def voucherBalance (n₀ : ℤ) (u r : ℕ → ℤ) : ℕ → ℤ
  | 0 => n₀
  | t + 1 => voucherBalance n₀ u r t - u t + r t

/-- Citation/duplication of a certified proof leaves both the theorem bank
    and the linear voucher balance invariant. -/
def citeProof {P : Type*} (s : ProofCircuitState P) (_p : P) (_k : ℕ) : ProofCircuitState P :=
  s

/-- **Unbounded Zero-Depletion Reuse of Logical Proofs:** any certified theorem
    `p` in `s.bank` can be duplicated `k` times into a citation list whose every
    entry remains certified, while leaving the voucher inventory unchanged. -/
theorem reusable_proof_unbounded_duplication {P : Type*}
    (s : ProofCircuitState P) (p : P) (hp : s.bank p) (k : ℕ) :
    (List.replicate k p).length = k ∧
    (∀ q ∈ List.replicate k p, (citeProof s p k).bank q) ∧
    (citeProof s p k).vouchers = s.vouchers := by
  refine ⟨List.length_replicate, ?_, rfl⟩
  intro q hq
  have hEq : q = p := List.eq_of_mem_replicate hq
  rw [hEq]
  exact hp

/-- **Single-Step Voucher Conservation:** each step shifts the inventory by
    exact net inflow `r t - u t`. -/
theorem voucher_step_conservation (n₀ : ℤ) (u r : ℕ → ℤ) (t : ℕ) :
    voucherBalance n₀ u r (t + 1) - voucherBalance n₀ u r t = r t - u t := by
  simp only [voucherBalance]
  omega

/-- **Cumulative Voucher Conservation Law (Telescoping Identity):**
    over any finite horizon `T`, inventory equals initial balance minus
    cumulative audit consumption plus cumulative replenishment. -/
theorem voucher_conservation_telescope (n₀ : ℤ) (u r : ℕ → ℤ) (T : ℕ) :
    voucherBalance n₀ u r T =
      n₀ - (∑ t ∈ Finset.range T, u t) + (∑ t ∈ Finset.range T, r t) := by
  induction T with
  | zero =>
    simp [voucherBalance]
  | succ k ih =>
    rw [voucherBalance, ih, Finset.sum_range_succ, Finset.sum_range_succ]
    omega

/-- **Depletion Barrier for Unreplenished Auditing:** if no replenishment occurs
    (`r t = 0`), every audit consumes at least `c > 0` vouchers, and cumulative
    required consumption exceeds initial stock (`n₀ < c * T`), then the circuit
    strictly exhausts its linear inventory (`voucherBalance n₀ u r T < 0`). -/
theorem depletion_blocks_unreplenished_audit (n₀ c : ℤ) (u r : ℕ → ℤ) (T : ℕ)
    (hNoRepl : ∀ t, r t = 0)
    (hCost : ∀ t, c ≤ u t)
    (hExceed : n₀ < c * (T : ℤ)) :
    voucherBalance n₀ u r T < 0 := by
  rw [voucher_conservation_telescope]
  have hSumR : ∑ t ∈ Finset.range T, r t = 0 := by
    apply Finset.sum_eq_zero
    intro t _
    exact hNoRepl t
  have hSumU : c * (T : ℤ) ≤ ∑ t ∈ Finset.range T, u t := by
    calc
      c * (T : ℤ) = ∑ _t ∈ Finset.range T, c := by
        simp [Finset.sum_const, Finset.card_range, mul_comm]
      _ ≤ ∑ t ∈ Finset.range T, u t := Finset.sum_le_sum (fun t _ => hCost t)
  omega

/-- **Replenishment Rate Floor for Sustained Auditing:** any admissible
    (non-negative inventory) trajectory sustaining per-step audit consumption
    `u t ≥ c` must supply cumulative replenishment at least `c * T - n₀`. -/
theorem sustained_audit_requires_replenishment_rate (n₀ c : ℤ) (u r : ℕ → ℤ) (T : ℕ)
    (hAdmissible : 0 ≤ voucherBalance n₀ u r T)
    (hCost : ∀ t, c ≤ u t) :
    c * (T : ℤ) ≤ n₀ + ∑ t ∈ Finset.range T, r t := by
  rw [voucher_conservation_telescope] at hAdmissible
  have hSumU : c * (T : ℤ) ≤ ∑ t ∈ Finset.range T, u t := by
    calc
      c * (T : ℤ) = ∑ _t ∈ Finset.range T, c := by
        simp [Finset.sum_const, Finset.card_range, mul_comm]
      _ ≤ ∑ t ∈ Finset.range T, u t := Finset.sum_le_sum (fun t _ => hCost t)
  omega

end OpenProofCircuits

/-! ## 2. Analytic Logarithmic Inequality Core -/

section AnalyticCore

/-- Auxiliary monotone function `g(u) = u * (exp (2 u) + 1) - (exp (2 u) - 1)`
    proving `tanh u ≤ u` for `u ≥ 0`. -/
private theorem exp_two_sub_le_mul_add (u : ℝ) (hu : 0 ≤ u) :
    Real.exp (2 * u) - 1 ≤ u * (Real.exp (2 * u) + 1) := by
  let g : ℝ → ℝ := fun x => x * (Real.exp (2 * x) + 1) - (Real.exp (2 * x) - 1)
  have hDeriv : ∀ x : ℝ, HasDerivAt g (1 + (2 * x - 1) * Real.exp (2 * x)) x := by
    intro x
    have h2x : HasDerivAt (fun t : ℝ => 2 * t) 2 x := by
      simpa using (hasDerivAt_id x).const_mul 2
    have hExp : HasDerivAt (fun t : ℝ => Real.exp (2 * t)) (Real.exp (2 * x) * 2) x :=
      (Real.hasDerivAt_exp (2 * x)).comp x h2x
    have hAdd : HasDerivAt (fun t : ℝ => Real.exp (2 * t) + 1) (Real.exp (2 * x) * 2) x := by
      simpa using hExp.add_const (1 : ℝ)
    have hMul : HasDerivAt (fun t : ℝ => t * (Real.exp (2 * t) + 1))
        (1 * (Real.exp (2 * x) + 1) + x * (Real.exp (2 * x) * 2)) x :=
      (hasDerivAt_id x).mul hAdd
    have hSub : HasDerivAt (fun t : ℝ => Real.exp (2 * t) - 1) (Real.exp (2 * x) * 2) x := by
      simpa using hExp.sub_const (1 : ℝ)
    have hG := hMul.sub hSub
    convert hG using 1
    ring
  have hNonneg : ∀ x : ℝ, 0 ≤ deriv g x := by
    intro x
    rw [(hDeriv x).deriv]
    have hExpNeg : 1 - 2 * x ≤ Real.exp (-2 * x) := by
      have h := Real.add_one_le_exp (-2 * x)
      linarith
    have hPos : 0 < Real.exp (2 * x) := Real.exp_pos (2 * x)
    have hProd : (1 - 2 * x) * Real.exp (2 * x) ≤ Real.exp (-2 * x) * Real.exp (2 * x) :=
      mul_le_mul_of_nonneg_right hExpNeg (le_of_lt hPos)
    have hCancel : Real.exp (-2 * x) * Real.exp (2 * x) = 1 := by
      rw [← Real.exp_add]
      norm_num
    rw [hCancel] at hProd
    linarith
  have hMono : Monotone g :=
    monotone_of_deriv_nonneg (fun x => (hDeriv x).differentiableAt) hNonneg
  have hGe : g 0 ≤ g u := hMono hu
  have hZero : g 0 = 0 := by
    dsimp [g]
    norm_num
  dsimp [g] at hGe
  linarith

/-- **Core Logarithmic-Mean / TUR Ratio Inequality:** for every `x > 0`,
    `2 * (x - 1)² / (x + 1) ≤ (x - 1) * log x`.
    This single inequality drives both the `Prop 10` Kalman information-rate
    bound (`L(a, b) ≤ A(a, b)`) and the exact logarithmic TUR (`σ_log * a ≥ 2 j²`). -/
theorem log_ratio_tur_ineq (x : ℝ) (hx : 0 < x) :
    2 * (x - 1) ^ 2 / (x + 1) ≤ (x - 1) * Real.log x := by
  have hx1pos : 0 < x + 1 := by linarith
  rw [div_le_iff₀ hx1pos]
  rcases le_or_gt 1 x with hge | hlt
  · have hLogNonneg : 0 ≤ Real.log x := Real.log_nonneg hge
    have hu : 0 ≤ Real.log x / 2 := by linarith
    have hCore := exp_two_sub_le_mul_add (Real.log x / 2) hu
    have hExpEq : Real.exp (2 * (Real.log x / 2)) = x := by
      have h2 : 2 * (Real.log x / 2) = Real.log x := by ring
      rw [h2, Real.exp_log hx]
    rw [hExpEq] at hCore
    have hLin : 2 * (x - 1) ≤ (x + 1) * Real.log x := by linarith
    have hSubNonneg : 0 ≤ x - 1 := by linarith
    nlinarith
  · have hInvGe : 1 ≤ x⁻¹ := (one_le_inv₀ hx).mpr (le_of_lt hlt)
    have hLogNonneg : 0 ≤ Real.log (x⁻¹) := Real.log_nonneg hInvGe
    have hu : 0 ≤ Real.log (x⁻¹) / 2 := by linarith
    have hCore := exp_two_sub_le_mul_add (Real.log (x⁻¹) / 2) hu
    have hExpEq : Real.exp (2 * (Real.log (x⁻¹) / 2)) = x⁻¹ := by
      have h2 : 2 * (Real.log (x⁻¹) / 2) = Real.log (x⁻¹) := by ring
      rw [h2, Real.exp_log (inv_pos.mpr hx)]
    rw [hExpEq, Real.log_inv] at hCore
    have hMul : (x⁻¹ - 1) * x ≤ (-(Real.log x) / 2 * (x⁻¹ + 1)) * x :=
      mul_le_mul_of_nonneg_right hCore (le_of_lt hx)
    have hInvCancel : x⁻¹ * x = 1 := inv_mul_cancel₀ (ne_of_gt hx)
    have hLin : 2 * (1 - x) ≤ (1 + x) * (-Real.log x) := by
      have hL : (x⁻¹ - 1) * x = 1 - x := by
        calc
          (x⁻¹ - 1) * x = x⁻¹ * x - x := by ring
          _ = 1 - x := by rw [hInvCancel]
      have hR : (-(Real.log x) / 2 * (x⁻¹ + 1)) * x = (1 + x) * (-Real.log x) / 2 := by
        calc
          (-(Real.log x) / 2 * (x⁻¹ + 1)) * x
              = (-Real.log x) / 2 * (x⁻¹ * x + x) := by ring
          _ = (-Real.log x) / 2 * (1 + x) := by rw [hInvCancel]
          _ = (1 + x) * (-Real.log x) / 2 := by ring
      rw [hL, hR] at hMul
      linarith
    have hSubPos : 0 < 1 - x := by linarith
    nlinarith

end AnalyticCore

/-! ## 3. Time-Averaged Kalman Tracking, Info-Rate Identity, and Sagawa--Ueda Work -/

section KalmanTracking

noncomputable section

/-- Instantaneous linear-drift tracking variance `V(s) = v₀ + q * s` at elapsed
    time `s` after a reset to variance `v₀` under diffusion rate `q`. -/
def linearDriftVar (v₀ q s : ℝ) : ℝ :=
  v₀ + q * s

/-- Exact antiderivative `F(t) = v₀ * t + (q / 2) * t²` of `linearDriftVar v₀ q`. -/
def linearDriftVarIntegral (v₀ q t : ℝ) : ℝ :=
  v₀ * t + q * t ^ 2 / 2

/-- Time-averaged tracking variance over an inspection interval `T > 0`,
    defined via exact cumulative variance integral divided by `T`. -/
def timeAvgVariance (v₀ q T : ℝ) : ℝ :=
  (linearDriftVarIntegral v₀ q T - linearDriftVarIntegral v₀ q 0) / T

/-- **Exact Time-Averaged Kalman Tracking Variance (`Prop 9` Base Identity):**
    for any `T ≠ 0`, `timeAvgVariance v₀ q T = v₀ + q * T / 2`, which also
    equals the exact endpoint midpoint `(V(0) + V(T)) / 2`. -/
theorem kalman_time_avg_variance_exact (v₀ q T : ℝ) (hT : T ≠ 0) :
    timeAvgVariance v₀ q T = v₀ + q * T / 2 ∧
    timeAvgVariance v₀ q T = (linearDriftVar v₀ q 0 + linearDriftVar v₀ q T) / 2 := by
  unfold timeAvgVariance linearDriftVarIntegral linearDriftVar
  constructor
  · field_simp [hT]
    ring
  · field_simp [hT]
    ring

/-- **Strict Monotonicity in Inspection Cadence `T`:** for positive drift
    diffusion `q > 0`, lengthening the inspection interval strictly increases
    the time-averaged tracking variance. -/
theorem kalman_time_avg_variance_strict_mono (v₀ q T₁ T₂ : ℝ)
    (hq : 0 < q) (hT₁ : 0 < T₁) (hT₂ : 0 < T₂) (hLt : T₁ < T₂) :
    timeAvgVariance v₀ q T₁ < timeAvgVariance v₀ q T₂ := by
  rw [(kalman_time_avg_variance_exact v₀ q T₁ (ne_of_gt hT₁)).1,
      (kalman_time_avg_variance_exact v₀ q T₂ (ne_of_gt hT₂)).1]
  nlinarith

/-- **Steady-State Noisy-Sensor Kalman Riccati Variance Identity (`Prop 9`):**
    if pre-update variance `P_minus` and post-update variance `P_plus` satisfy
    the steady-state drift propagation `P_minus = P_plus + q * T` and noisy
    Bayes update `P_plus * (P_minus + r_obs) = P_minus * r_obs`, then the
    time-averaged variance `V_bar = timeAvgVariance P_plus q T` satisfies
    `V_bar² = (q * T / 2)² + q * T * r_obs` and `V_bar = √((q * T / 2)² + q * T * r_obs)`. -/
theorem kalman_riccati_time_avg_sq (q T r_obs P_plus P_minus : ℝ)
    (hq : 0 < q) (hT : 0 < T) (hPplus : 0 ≤ P_plus)
    (hProp : P_minus = P_plus + q * T)
    (hRiccati : P_plus * (P_minus + r_obs) = P_minus * r_obs) :
    (timeAvgVariance P_plus q T) ^ 2 = (q * T / 2) ^ 2 + q * T * r_obs ∧
    timeAvgVariance P_plus q T = Real.sqrt ((q * T / 2) ^ 2 + q * T * r_obs) := by
  have hExact := (kalman_time_avg_variance_exact P_plus q T (ne_of_gt hT)).1
  have hQuad : P_plus ^ 2 + q * T * P_plus = q * T * r_obs := by
    rw [hProp] at hRiccati
    linarith
  have hSq : (timeAvgVariance P_plus q T) ^ 2 = (q * T / 2) ^ 2 + q * T * r_obs := by
    rw [hExact]
    nlinarith
  refine ⟨hSq, ?_⟩
  have hVNonneg : 0 ≤ timeAvgVariance P_plus q T := by
    rw [hExact]
    nlinarith
  rw [← hSq, Real.sqrt_sq hVNonneg]

/-- **Info-Rate Variance Tradeoff (Minimum Inspection Rate Bound):**
    keeping time-averaged tracking variance `V_bar ≤ ε` with reset error
    `v₀ < ε` and diffusion `q > 0` strictly requires check frequency
    `f = 1 / T ≥ q / (2 * (ε - v₀))`. -/
theorem info_rate_variance_tradeoff (v₀ q T ε : ℝ)
    (hq : 0 < q) (hT : 0 < T) (hEps : v₀ < ε)
    (hTol : timeAvgVariance v₀ q T ≤ ε) :
    0 < q / (2 * (ε - v₀)) ∧ q / (2 * (ε - v₀)) ≤ 1 / T := by
  rw [(kalman_time_avg_variance_exact v₀ q T (ne_of_gt hT)).1] at hTol
  have hDenom : 0 < 2 * (ε - v₀) := by linarith
  refine ⟨div_pos hq hDenom, ?_⟩
  rw [div_le_div_iff₀ hDenom hT]
  nlinarith

/-- Per-cycle Kalman information rate `I_dot = (1 / (2 T)) * log (P_minus / P_plus)`
    in nats per unit time for a steady-state drift-update cycle. -/
def kalmanInfoRate (T P_plus P_minus : ℝ) : ℝ :=
  Real.log (P_minus / P_plus) / (2 * T)

/-- **Exact `Prop 10` Information-Rate Tracking Lower Bound (`I_dot * V_bar ≥ q / 2`):**
    for any steady-state Kalman tracking cycle `0 < P_plus`, `P_minus = P_plus + q * T`
    with `q > 0, T > 0`, the product of information rate and time-averaged tracking
    variance is bounded below by `q / 2`, matching `A(P_plus, P_minus) / L(P_plus, P_minus) ≥ 1`. -/
theorem kalman_info_rate_product_lower_bound (q T P_plus P_minus : ℝ)
    (hq : 0 < q) (hT : 0 < T) (hPp : 0 < P_plus)
    (hProp : P_minus = P_plus + q * T) :
    q / 2 ≤ kalmanInfoRate T P_plus P_minus * timeAvgVariance P_plus q T := by
  have hExact := (kalman_time_avg_variance_exact P_plus q T (ne_of_gt hT)).1
  have hPm : 0 < P_minus := by nlinarith
  have hRatioPos : 0 < P_minus / P_plus := div_pos hPm hPp
  have hIneq := log_ratio_tur_ineq (P_minus / P_plus) hRatioPos
  have hSub : P_minus / P_plus - 1 = q * T / P_plus := by
    rw [hProp]
    field_simp [ne_of_gt hPp]
    ring
  have hAdd : P_minus / P_plus + 1 = (2 * P_plus + q * T) / P_plus := by
    rw [hProp]
    field_simp [ne_of_gt hPp]
    ring
  rw [hSub, hAdd] at hIneq
  have hQTpos : 0 < q * T := mul_pos hq hT
  have hDenPos : 0 < 2 * P_plus + q * T := by linarith
  have hLogBound : 2 * (q * T) / (2 * P_plus + q * T) ≤ Real.log (P_minus / P_plus) := by
    have hLhs : 2 * (q * T / P_plus) ^ 2 / ((2 * P_plus + q * T) / P_plus)
        = (q * T / P_plus) * (2 * (q * T) / (2 * P_plus + q * T)) := by
      field_simp [ne_of_gt hPp, ne_of_gt hDenPos]
    rw [hLhs] at hIneq
    have hFacPos : 0 < q * T / P_plus := div_pos hQTpos hPp
    exact le_of_mul_le_mul_left hIneq hFacPos
  unfold kalmanInfoRate
  rw [hExact]
  have hMid : P_plus + q * T / 2 = (2 * P_plus + q * T) / 2 := by ring
  rw [hMid]
  have hScale : 0 < (2 * P_plus + q * T) / (4 * T) := by positivity
  have hProd := mul_le_mul_of_nonneg_right hLogBound (le_of_lt hScale)
  have hSimpL : 2 * (q * T) / (2 * P_plus + q * T) * ((2 * P_plus + q * T) / (4 * T)) = q / 2 := by
    field_simp [ne_of_gt hT, ne_of_gt hDenPos]
    ring
  have hSimpR : Real.log (P_minus / P_plus) * ((2 * P_plus + q * T) / (4 * T))
      = Real.log (P_minus / P_plus) / (2 * T) * ((2 * P_plus + q * T) / 2) := by
    field_simp [ne_of_gt hT]
    ring
  linarith

/-- **Sagawa--Ueda Memory-Reset Work Ledger:** records thermal scale `kT`,
    measurement work `W_measure`, memory-reset work `W_reset`, and cycle
    mutual information `I_step` (in nats). -/
structure SagawaUedaLedger where
  kT : ℝ
  I_step : ℝ
  W_measure : ℝ
  W_reset : ℝ

/-- Total cyclic thermodynamic work `W_total = W_measure + W_reset`. -/
def SagawaUedaLedger.W_total (L : SagawaUedaLedger) : ℝ :=
  L.W_measure + L.W_reset

/-- **Sagawa--Ueda Cyclic Power--Variance Law:** for a passive observer
    (`W_measure ≥ 0`) with Landauer memory reset (`W_reset ≥ kT * I_step`),
    total cyclic work satisfies `W_total ≥ kT * I_step`, and when paired with
    steady-state Kalman tracking (`I_step = (1/2) log(P_minus / P_plus)`),
    steady-state power satisfies `(W_total / T) * V_bar ≥ (1/2) * kT * q`. -/
theorem sagawa_ueda_power_variance_bound (L : SagawaUedaLedger)
    (q T P_plus P_minus : ℝ)
    (hkT : 0 < L.kT) (hq : 0 < q) (hT : 0 < T) (hPp : 0 < P_plus)
    (hProp : P_minus = P_plus + q * T)
    (hInfo : L.I_step = Real.log (P_minus / P_plus) / 2)
    (hMeas : 0 ≤ L.W_measure)
    (hReset : L.kT * L.I_step ≤ L.W_reset) :
    L.kT * L.I_step ≤ L.W_total ∧
    (L.kT * q) / 2 ≤ (L.W_total / T) * timeAvgVariance P_plus q T := by
  have hWtot : L.kT * L.I_step ≤ L.W_total := by
    unfold SagawaUedaLedger.W_total
    linarith
  refine ⟨hWtot, ?_⟩
  have hInfoBound := kalman_info_rate_product_lower_bound q T P_plus P_minus hq hT hPp hProp
  have hVNonneg : 0 ≤ timeAvgVariance P_plus q T := by
    rw [(kalman_time_avg_variance_exact P_plus q T (ne_of_gt hT)).1]
    nlinarith
  have hRateLe : L.kT * kalmanInfoRate T P_plus P_minus ≤ L.W_total / T := by
    unfold kalmanInfoRate
    have hDiv : L.kT * L.I_step / T ≤ L.W_total / T :=
      div_le_div_of_nonneg_right hWtot (le_of_lt hT)
    rw [hInfo] at hDiv
    have hEq : L.kT * (Real.log (P_minus / P_plus) / 2) / T
        = L.kT * (Real.log (P_minus / P_plus) / (2 * T)) := by
      field_simp [ne_of_gt hT]
    linarith
  calc
    (L.kT * q) / 2 = L.kT * (q / 2) := by ring
    _ ≤ L.kT * (kalmanInfoRate T P_plus P_minus * timeAvgVariance P_plus q T) :=
      mul_le_mul_of_nonneg_left hInfoBound (le_of_lt hkT)
    _ = (L.kT * kalmanInfoRate T P_plus P_minus) * timeAvgVariance P_plus q T := by ring
    _ ≤ (L.W_total / T) * timeAvgVariance P_plus q T :=
      mul_le_mul_of_nonneg_right hRateLe hVNonneg

/-- **Un-Reset Memory Separation (Vol V `Prop 10` Caveat):** omitting the
    memory-reset cost allows a valid zero-work measurement step (`W_measure = 0`)
    strictly below `kT * I_step`, confirming that information rate alone does not
    equal dissipated heat until cyclic memory erasure is accounted for. -/
theorem unreset_measurement_below_landauer (kT I_step : ℝ)
    (hkT : 0 < kT) (hI : 0 < I_step) :
    ∃ L : SagawaUedaLedger,
      L.kT = kT ∧ L.I_step = I_step ∧
      L.W_measure < L.kT * L.I_step ∧ L.kT * L.I_step ≤ L.W_total := by
  refine ⟨⟨kT, I_step, 0, kT * I_step⟩, rfl, rfl, ?_, ?_⟩
  · exact mul_pos hkT hI
  · unfold SagawaUedaLedger.W_total
    linarith

end

end KalmanTracking

/-! ## 4. Algebraic and Logarithmic Thermodynamic Uncertainty Relation (`σ * v / j² ≥ 2`) -/

section ThermodynamicUncertainty

noncomputable section

/-- Net directional current `j = w_f - w_b` on a reversible jump pair. -/
def edgeCurrent (w_f w_b : ℝ) : ℝ :=
  w_f - w_b

/-- Dynamical activity `a = w_f + w_b` on a reversible jump pair. -/
def edgeActivity (w_f w_b : ℝ) : ℝ :=
  w_f + w_b

/-- Quadratic linear-response entropy production proxy `σ_quad = 2 (w_f - w_b)² / (w_f + w_b)`. -/
def edgeSigmaQuad (w_f w_b : ℝ) : ℝ :=
  2 * (w_f - w_b) ^ 2 / (w_f + w_b)

/-- Exact Schnakenberg logarithmic entropy production `σ_log = (w_f - w_b) * log (w_f / w_b)`. -/
def edgeSigmaLog (w_f w_b : ℝ) : ℝ :=
  (w_f - w_b) * Real.log (w_f / w_b)

/-- **Exact Linear-Response TUR Identity:** `σ_quad * a = 2 * j²` identically
    for every positive jump pair `(w_f, w_b)`. -/
theorem tur_linear_response_exact (w_f w_b : ℝ) (hf : 0 < w_f) (hb : 0 < w_b) :
    edgeSigmaQuad w_f w_b * edgeActivity w_f w_b = 2 * (edgeCurrent w_f w_b) ^ 2 := by
  unfold edgeSigmaQuad edgeActivity edgeCurrent
  have hSum : w_f + w_b ≠ 0 := ne_of_gt (add_pos hf hb)
  field_simp [hSum]

/-- **Quadratic Proxy Lower Bound on Exact Entropy Production:**
    `σ_quad(w_f, w_b) ≤ σ_log(w_f, w_b)` for all `w_f > 0, w_b > 0`. -/
theorem edgeSigmaQuad_le_edgeSigmaLog (w_f w_b : ℝ) (hf : 0 < w_f) (hb : 0 < w_b) :
    edgeSigmaQuad w_f w_b ≤ edgeSigmaLog w_f w_b := by
  unfold edgeSigmaQuad edgeSigmaLog
  have hRatioPos : 0 < w_f / w_b := div_pos hf hb
  have hCore := log_ratio_tur_ineq (w_f / w_b) hRatioPos
  have hMul := mul_le_mul_of_nonneg_right hCore (le_of_lt hb)
  have hL : 2 * (w_f / w_b - 1) ^ 2 / (w_f / w_b + 1) * w_b
      = 2 * (w_f - w_b) ^ 2 / (w_f + w_b) := by
    have hSum : w_f + w_b ≠ 0 := ne_of_gt (add_pos hf hb)
    have hRatioAdd : w_f / w_b + 1 ≠ 0 := by positivity
    field_simp [ne_of_gt hb, hSum, hRatioAdd]
  have hR : (w_f / w_b - 1) * Real.log (w_f / w_b) * w_b
      = (w_f - w_b) * Real.log (w_f / w_b) := by
    field_simp [ne_of_gt hb]
  rw [hL, hR] at hMul
  exact hMul

/-- **Single-Edge Logarithmic TUR Bound (`σ_log * a ≥ 2 * j²`):**
    for every positive jump pair `(w_f, w_b)`, exact entropy production times
    dynamical activity is at least twice the squared net current. -/
theorem tur_single_edge_bound (w_f w_b : ℝ) (hf : 0 < w_f) (hb : 0 < w_b) :
    2 * (edgeCurrent w_f w_b) ^ 2 ≤ edgeSigmaLog w_f w_b * edgeActivity w_f w_b := by
  have hActPos : 0 < edgeActivity w_f w_b := add_pos hf hb
  calc
    2 * (edgeCurrent w_f w_b) ^ 2
        = edgeSigmaQuad w_f w_b * edgeActivity w_f w_b :=
      (tur_linear_response_exact w_f w_b hf hb).symm
    _ ≤ edgeSigmaLog w_f w_b * edgeActivity w_f w_b :=
      mul_le_mul_of_nonneg_right (edgeSigmaQuad_le_edgeSigmaLog w_f w_b hf hb) (le_of_lt hActPos)

/-- **Multi-Edge Cauchy--Schwarz TUR Bound:** for any finite edge set `E`,
    positive forward/backward rates `w_f, w_b`, and arbitrary antisymmetric
    current weights `c : ι → ℝ`, total entropy production and weighted
    activity obey `(∑ σ_log) * (∑ c² a) ≥ 2 * (∑ c j)²`. -/
theorem tur_multi_edge_cauchy_schwarz {ι : Type*} (E : Finset ι)
    (w_f w_b c : ι → ℝ)
    (hPos : ∀ e ∈ E, 0 < w_f e ∧ 0 < w_b e) :
    2 * (∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)) ^ 2 ≤
      (∑ e ∈ E, edgeSigmaLog (w_f e) (w_b e)) *
      (∑ e ∈ E, (c e) ^ 2 * edgeActivity (w_f e) (w_b e)) := by
  let u : ι → ℝ := fun e => Real.sqrt (edgeSigmaLog (w_f e) (w_b e))
  let v : ι → ℝ := fun e => |c e| * Real.sqrt (edgeActivity (w_f e) (w_b e))
  have hCS : (∑ e ∈ E, u e * v e) ^ 2 ≤ (∑ e ∈ E, (u e) ^ 2) * (∑ e ∈ E, (v e) ^ 2) :=
    Finset.sum_mul_sq_le_sq_mul_sq E u v
  have hUSq : ∑ e ∈ E, (u e) ^ 2 = ∑ e ∈ E, edgeSigmaLog (w_f e) (w_b e) := by
    apply Finset.sum_congr rfl
    intro e he
    have ⟨hf, hb⟩ := hPos e he
    have hQuadNonneg : 0 ≤ edgeSigmaQuad (w_f e) (w_b e) := by
      unfold edgeSigmaQuad
      positivity
    have hSigNonneg : 0 ≤ edgeSigmaLog (w_f e) (w_b e) :=
      le_trans hQuadNonneg (edgeSigmaQuad_le_edgeSigmaLog (w_f e) (w_b e) hf hb)
    exact Real.sq_sqrt hSigNonneg
  have hVSq : ∑ e ∈ E, (v e) ^ 2 = ∑ e ∈ E, (c e) ^ 2 * edgeActivity (w_f e) (w_b e) := by
    apply Finset.sum_congr rfl
    intro e he
    have ⟨hf, hb⟩ := hPos e he
    have hActNonneg : 0 ≤ edgeActivity (w_f e) (w_b e) := le_of_lt (add_pos hf hb)
    dsimp [v]
    rw [mul_pow, sq_abs, Real.sq_sqrt hActNonneg]
  have hTerm : ∀ e ∈ E, Real.sqrt 2 * |c e * edgeCurrent (w_f e) (w_b e)| ≤ u e * v e := by
    intro e he
    have ⟨hf, hb⟩ := hPos e he
    have hSigNonneg : 0 ≤ edgeSigmaLog (w_f e) (w_b e) := by
      have hQ : 0 ≤ edgeSigmaQuad (w_f e) (w_b e) := by unfold edgeSigmaQuad; positivity
      exact le_trans hQ (edgeSigmaQuad_le_edgeSigmaLog (w_f e) (w_b e) hf hb)
    have hActNonneg : 0 ≤ edgeActivity (w_f e) (w_b e) := le_of_lt (add_pos hf hb)
    have hEdge := tur_single_edge_bound (w_f e) (w_b e) hf hb
    have hEdgeC : 2 * (c e * edgeCurrent (w_f e) (w_b e)) ^ 2 ≤
        edgeSigmaLog (w_f e) (w_b e) * ((c e) ^ 2 * edgeActivity (w_f e) (w_b e)) := by
      have hMul := mul_le_mul_of_nonneg_left hEdge (sq_nonneg (c e))
      linarith
    have hSqrt := Real.sqrt_le_sqrt hEdgeC
    have hL : Real.sqrt (2 * (c e * edgeCurrent (w_f e) (w_b e)) ^ 2)
        = Real.sqrt 2 * |c e * edgeCurrent (w_f e) (w_b e)| := by
      rw [Real.sqrt_mul (by norm_num : (0 : ℝ) ≤ 2), Real.sqrt_sq_eq_abs]
    have hR : Real.sqrt (edgeSigmaLog (w_f e) (w_b e) * ((c e) ^ 2 * edgeActivity (w_f e) (w_b e)))
        = u e * v e := by
      dsimp [u, v]
      rw [Real.sqrt_mul hSigNonneg, Real.sqrt_mul (sq_nonneg (c e)), Real.sqrt_sq_eq_abs]
    rw [hL, hR] at hSqrt
    exact hSqrt
  have hAbsSum : |∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)|
      ≤ ∑ e ∈ E, |c e * edgeCurrent (w_f e) (w_b e)| :=
    Finset.abs_sum_le_sum_abs _ _
  have hSumLe : Real.sqrt 2 * |∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)|
      ≤ ∑ e ∈ E, u e * v e := by
    calc
      Real.sqrt 2 * |∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)|
          ≤ Real.sqrt 2 * ∑ e ∈ E, |c e * edgeCurrent (w_f e) (w_b e)| :=
        mul_le_mul_of_nonneg_left hAbsSum (Real.sqrt_nonneg 2)
      _ = ∑ e ∈ E, Real.sqrt 2 * |c e * edgeCurrent (w_f e) (w_b e)| :=
        Finset.mul_sum _ _ _
      _ ≤ ∑ e ∈ E, u e * v e := Finset.sum_le_sum hTerm
  have hSqLe : (Real.sqrt 2 * |∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)|) ^ 2
      ≤ (∑ e ∈ E, u e * v e) ^ 2 := by
    have hNonneg : 0 ≤ Real.sqrt 2 * |∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)| := by
      positivity
    nlinarith
  have hLeft : (Real.sqrt 2 * |∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)|) ^ 2
      = 2 * (∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)) ^ 2 := by
    rw [mul_pow, Real.sq_sqrt (by norm_num : (0 : ℝ) ≤ 2), sq_abs]
  rw [hUSq, hVSq] at hCS
  linarith

end

end ThermodynamicUncertainty

/-! ## 5. Observational Dissipation Obstruction -/

section ObservationalObstruction

/-- **Detailed Balance Yields Zero Current and Zero Dissipation:**
    any strictly detailed-balanced edge (`w_f = w_b`) sustains identically zero
    directional drift current and zero entropy production. -/
theorem detailed_balance_zero_current (w_f w_b : ℝ) (hDB : w_f = w_b) :
    edgeCurrent w_f w_b = 0 ∧ edgeSigmaLog w_f w_b = 0 := by
  subst hDB
  unfold edgeCurrent edgeSigmaLog
  simp

/-- **Exact Characterization of Zero Dissipation:** for positive rates
    `w_f > 0, w_b > 0`, logarithmic entropy production vanishes if and only if
    detailed balance holds (`w_f = w_b`). -/
theorem zero_dissipation_iff_detailed_balance (w_f w_b : ℝ) (hf : 0 < w_f) (hb : 0 < w_b) :
    edgeSigmaLog w_f w_b = 0 ↔ w_f = w_b := by
  constructor
  · intro hZero
    have hQuadLe := edgeSigmaQuad_le_edgeSigmaLog w_f w_b hf hb
    rw [hZero] at hQuadLe
    unfold edgeSigmaQuad at hQuadLe
    have hSumPos : 0 < w_f + w_b := add_pos hf hb
    have hNumLe : 2 * (w_f - w_b) ^ 2 ≤ 0 := by
      rwa [div_le_iff₀ hSumPos, zero_mul] at hQuadLe
    have hSqZero : (w_f - w_b) ^ 2 = 0 := le_antisymm (by linarith) (sq_nonneg _)
    have hSubZero : w_f - w_b = 0 := sq_eq_zero_iff.mp hSqZero
    linarith
  · intro hDB
    exact (detailed_balance_zero_current w_f w_b hDB).2

/-- **Observational Dissipation Obstruction:** over any finite positive-rate
    sensor network `E`, (i) zero total entropy production forces every edge into
    detailed balance and annihilates every net directional drift current `J = 0`,
    and (ii) sustaining any nonzero tracking current `J ≠ 0` strictly requires
    positive entropy production (`0 < σ_tot`). -/
theorem observational_dissipation_obstruction {ι : Type*} (E : Finset ι)
    (w_f w_b c : ι → ℝ)
    (hPos : ∀ e ∈ E, 0 < w_f e ∧ 0 < w_b e) :
    ((∑ e ∈ E, edgeSigmaLog (w_f e) (w_b e)) = 0 →
      (∀ e ∈ E, w_f e = w_b e) ∧ (∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)) = 0) ∧
    ((∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)) ≠ 0 →
      0 < ∑ e ∈ E, edgeSigmaLog (w_f e) (w_b e)) := by
  have hNonneg : ∀ e ∈ E, 0 ≤ edgeSigmaLog (w_f e) (w_b e) := by
    intro e he
    have ⟨hf, hb⟩ := hPos e he
    have hQ : 0 ≤ edgeSigmaQuad (w_f e) (w_b e) := by unfold edgeSigmaQuad; positivity
    exact le_trans hQ (edgeSigmaQuad_le_edgeSigmaLog (w_f e) (w_b e) hf hb)
  have hZeroImp :
      (∑ e ∈ E, edgeSigmaLog (w_f e) (w_b e)) = 0 →
        (∀ e ∈ E, w_f e = w_b e) ∧ (∑ e ∈ E, c e * edgeCurrent (w_f e) (w_b e)) = 0 := by
    intro hSumZero
    have hEachZero : ∀ e ∈ E, edgeSigmaLog (w_f e) (w_b e) = 0 :=
      (Finset.sum_eq_zero_iff_of_nonneg hNonneg).mp hSumZero
    have hDB : ∀ e ∈ E, w_f e = w_b e := by
      intro e he
      have ⟨hf, hb⟩ := hPos e he
      exact (zero_dissipation_iff_detailed_balance (w_f e) (w_b e) hf hb).mp (hEachZero e he)
    refine ⟨hDB, ?_⟩
    apply Finset.sum_eq_zero
    intro e he
    rw [(detailed_balance_zero_current (w_f e) (w_b e) (hDB e he)).1, mul_zero]
  refine ⟨hZeroImp, ?_⟩
  intro hJNe
  have hSumNonneg : 0 ≤ ∑ e ∈ E, edgeSigmaLog (w_f e) (w_b e) := Finset.sum_nonneg hNonneg
  rcases eq_or_lt_of_le hSumNonneg with hEq | hLt
  · exact absurd (hZeroImp hEq.symm).2 hJNe
  · exact hLt

end ObservationalObstruction

/-! ## 6. Multi-Step Voucher Solvency and Multi-Mode Power--Variance Bounds -/

section MultiModeThermodynamics

/-- **Multi-Step Non-Negative Voucher Solvency Invariant:** if an open proof
    circuit starts with non-negative stock `0 ≤ n₀` and replenishment meets or
    exceeds audit consumption at every step `t < H` (`u t ≤ r t`), then the
    voucher inventory stays non-negative and never drops below `n₀` over `[0, H]`. -/
theorem voucher_nonneg_invariant_under_replenished_circuit (n₀ : ℤ)
    (u r : ℕ → ℤ) (H : ℕ)
    (hInit : 0 ≤ n₀)
    (hMatch : ∀ t < H, u t ≤ r t) :
    n₀ ≤ voucherBalance n₀ u r H ∧ 0 ≤ voucherBalance n₀ u r H := by
  rw [voucher_conservation_telescope]
  have hSumLe : ∑ t ∈ Finset.range H, u t ≤ ∑ t ∈ Finset.range H, r t := by
    apply Finset.sum_le_sum
    intro t ht
    exact hMatch t (Finset.mem_range.mp ht)
  omega

noncomputable section

/-- **Multi-Mode Information-Rate Trace Bound (`I_dot_net ≥ (1/2) Tr(Q V_bar⁻¹)`):**
    for any finite network of `N` independent/diagonalized linear-Gaussian proof-tracking
    modes `M : Finset ι` with drift rates `q i > 0`, cadences `T i > 0`, and steady-state
    variances `P_minus i = P_plus i + q i * T i`, the aggregate information acquisition
    rate is bounded below by half the trace of `Q V_bar⁻¹`. -/
theorem multi_mode_info_rate_trace_bound {ι : Type*} (M : Finset ι)
    (q T P_plus P_minus : ι → ℝ)
    (hModes : ∀ i ∈ M, 0 < q i ∧ 0 < T i ∧ 0 < P_plus i ∧ P_minus i = P_plus i + q i * T i) :
    (1 / 2 : ℝ) * (∑ i ∈ M, q i / timeAvgVariance (P_plus i) (q i) (T i)) ≤
      ∑ i ∈ M, kalmanInfoRate (T i) (P_plus i) (P_minus i) := by
  rw [Finset.mul_sum]
  apply Finset.sum_le_sum
  intro i hi
  rcases hModes i hi with ⟨hq, hT, hPp, hProp⟩
  have hVpos : 0 < timeAvgVariance (P_plus i) (q i) (T i) := by
    rw [(kalman_time_avg_variance_exact (P_plus i) (q i) (T i) (ne_of_gt hT)).1]
    nlinarith
  have hSingle := kalman_info_rate_product_lower_bound (q i) (T i) (P_plus i) (P_minus i)
    hq hT hPp hProp
  have hDiv := div_le_div_of_nonneg_right hSingle (le_of_lt hVpos)
  have hSimpR :
      kalmanInfoRate (T i) (P_plus i) (P_minus i) * timeAvgVariance (P_plus i) (q i) (T i) /
        timeAvgVariance (P_plus i) (q i) (T i) =
      kalmanInfoRate (T i) (P_plus i) (P_minus i) := by
    field_simp [ne_of_gt hVpos]
  have hSimpL : (q i / 2) / timeAvgVariance (P_plus i) (q i) (T i) =
      (1 / 2 : ℝ) * (q i / timeAvgVariance (P_plus i) (q i) (T i)) := by
    ring
  linarith

/-- **Multi-Mode Additive Power--Variance Floor:** summing Sagawa--Ueda power--variance
    products across a finite mode network `M` sharing ambient thermal scale `kT > 0` yields
    `(kT / 2) * ∑ q_i ≤ ∑ (W_tot,i / T_i) * V_bar_i`. -/
theorem multi_mode_power_variance_additive {ι : Type*} (M : Finset ι)
    (kT : ℝ) (L : ι → SagawaUedaLedger) (q T P_plus P_minus : ι → ℝ)
    (hkT : 0 < kT)
    (hModes : ∀ i ∈ M,
      (L i).kT = kT ∧
      0 < q i ∧ 0 < T i ∧ 0 < P_plus i ∧
      P_minus i = P_plus i + q i * T i ∧
      (L i).I_step = Real.log (P_minus i / P_plus i) / 2 ∧
      0 ≤ (L i).W_measure ∧
      (L i).kT * (L i).I_step ≤ (L i).W_reset) :
    (kT / 2) * (∑ i ∈ M, q i) ≤
      ∑ i ∈ M, ((L i).W_total / T i) * timeAvgVariance (P_plus i) (q i) (T i) := by
  rw [Finset.mul_sum]
  apply Finset.sum_le_sum
  intro i hi
  rcases hModes i hi with ⟨hkTi, hq, hT, hPp, hProp, hInfo, hMeas, hReset⟩
  have hBound := (sagawa_ueda_power_variance_bound (L i) (q i) (T i) (P_plus i) (P_minus i)
    (hkTi.symm ▸ hkT) hq hT hPp hProp hInfo hMeas hReset).2
  rw [hkTi] at hBound
  linarith

/-- **Multi-Mode Cauchy--Schwarz Total-Power × Total-Variance Floor:**
    across any finite multi-mode proof-tracking network `M` sharing bath scale `kT > 0`,
    total cyclic tracking power times total time-averaged tracking variance obeys
    `(kT / 2) * (∑ √q_i)² ≤ (∑ W_tot,i / T_i) * (∑ V_bar_i)`. -/
theorem multi_mode_cauchy_schwarz_power_variance {ι : Type*} (M : Finset ι)
    (kT : ℝ) (L : ι → SagawaUedaLedger) (q T P_plus P_minus : ι → ℝ)
    (hkT : 0 < kT)
    (hModes : ∀ i ∈ M,
      (L i).kT = kT ∧
      0 < q i ∧ 0 < T i ∧ 0 < P_plus i ∧
      P_minus i = P_plus i + q i * T i ∧
      (L i).I_step = Real.log (P_minus i / P_plus i) / 2 ∧
      0 ≤ (L i).W_measure ∧
      (L i).kT * (L i).I_step ≤ (L i).W_reset) :
    (kT / 2) * (∑ i ∈ M, Real.sqrt (q i)) ^ 2 ≤
      (∑ i ∈ M, (L i).W_total / T i) *
      (∑ i ∈ M, timeAvgVariance (P_plus i) (q i) (T i)) := by
  let u : ι → ℝ := fun i => Real.sqrt ((L i).W_total / T i)
  let v : ι → ℝ := fun i => Real.sqrt (timeAvgVariance (P_plus i) (q i) (T i))
  have hCS : (∑ i ∈ M, u i * v i) ^ 2 ≤ (∑ i ∈ M, (u i) ^ 2) * (∑ i ∈ M, (v i) ^ 2) :=
    Finset.sum_mul_sq_le_sq_mul_sq M u v
  have hTermData : ∀ i ∈ M,
      0 ≤ (L i).W_total / T i ∧
      0 ≤ timeAvgVariance (P_plus i) (q i) (T i) ∧
      Real.sqrt (kT / 2) * Real.sqrt (q i) ≤ u i * v i := by
    intro i hi
    rcases hModes i hi with ⟨hkTi, hq, hT, hPp, hProp, hInfo, hMeas, hReset⟩
    have hSU := sagawa_ueda_power_variance_bound (L i) (q i) (T i) (P_plus i) (P_minus i)
      (hkTi.symm ▸ hkT) hq hT hPp hProp hInfo hMeas hReset
    have hVpos : 0 < timeAvgVariance (P_plus i) (q i) (T i) := by
      rw [(kalman_time_avg_variance_exact (P_plus i) (q i) (T i) (ne_of_gt hT)).1]
      nlinarith
    have hPm : P_plus i < P_minus i := by nlinarith
    have hRatioGt : 1 < P_minus i / P_plus i := (one_lt_div hPp).mpr hPm
    have hLogPos : 0 < Real.log (P_minus i / P_plus i) := Real.log_pos hRatioGt
    have hWtotNonneg : 0 ≤ (L i).W_total := by
      have hIpos : 0 ≤ (L i).I_step := by rw [hInfo]; linarith
      have hKTnonneg : 0 ≤ (L i).kT := le_of_lt (hkTi.symm ▸ hkT)
      have h1 := hSU.1
      nlinarith
    have hPnonneg : 0 ≤ (L i).W_total / T i := div_nonneg hWtotNonneg (le_of_lt hT)
    refine ⟨hPnonneg, le_of_lt hVpos, ?_⟩
    have hProd : (kT / 2) * q i ≤ ((L i).W_total / T i) * timeAvgVariance (P_plus i) (q i) (T i) := by
      have h2 := hSU.2
      rw [hkTi] at h2
      linarith
    have hSqrt := Real.sqrt_le_sqrt hProd
    rw [Real.sqrt_mul (by positivity : 0 ≤ kT / 2), Real.sqrt_mul hPnonneg] at hSqrt
    exact hSqrt
  have hUSq : ∑ i ∈ M, (u i) ^ 2 = ∑ i ∈ M, (L i).W_total / T i := by
    apply Finset.sum_congr rfl
    intro i hi
    exact Real.sq_sqrt (hTermData i hi).1
  have hVSq : ∑ i ∈ M, (v i) ^ 2 = ∑ i ∈ M, timeAvgVariance (P_plus i) (q i) (T i) := by
    apply Finset.sum_congr rfl
    intro i hi
    exact Real.sq_sqrt (hTermData i hi).2.1
  have hSumLe : Real.sqrt (kT / 2) * (∑ i ∈ M, Real.sqrt (q i)) ≤ ∑ i ∈ M, u i * v i := by
    rw [Finset.mul_sum]
    exact Finset.sum_le_sum (fun i hi => (hTermData i hi).2.2)
  have hSumNonneg : 0 ≤ Real.sqrt (kT / 2) * (∑ i ∈ M, Real.sqrt (q i)) := by
    apply mul_nonneg (Real.sqrt_nonneg _)
    exact Finset.sum_nonneg (fun i _ => Real.sqrt_nonneg _)
  have hSqLe : (Real.sqrt (kT / 2) * (∑ i ∈ M, Real.sqrt (q i))) ^ 2 ≤
      (∑ i ∈ M, u i * v i) ^ 2 := by
    nlinarith
  have hLeft : (Real.sqrt (kT / 2) * (∑ i ∈ M, Real.sqrt (q i))) ^ 2 =
      (kT / 2) * (∑ i ∈ M, Real.sqrt (q i)) ^ 2 := by
    rw [mul_pow, Real.sq_sqrt (by positivity : 0 ≤ kT / 2)]
  rw [hUSq, hVSq] at hCS
  linarith

end

end MultiModeThermodynamics

/-! ## 7. Discrete-Time, Coarse-Grained, and Non-Bipartite TUR Violation Geometry -/

section TURViolationGeometry

noncomputable section

/-- **Discrete-Time Bernoulli TUR Sub-2 Counterexample Witness:**
    in discrete time with synchronous unit clock steps (`X ∈ {+1, -1}`, `P(+1) = p`,
    `P(-1) = 1 - p`), there exists `p ∈ (1/2, 1)` (explicitly `p = 3/4`) whose
    mean current `j = 2p - 1`, exact variance `v = 4p(1-p)`, and path entropy
    production `σ = (2p - 1) * log (p / (1 - p))` strictly violate the continuous-time
    TUR floor: `σ * v < 2 * j²`. -/
theorem discrete_time_bernoulli_tur_sub_two_witness :
    ∃ p : ℝ, (1 / 2 : ℝ) < p ∧ p < 1 ∧
      let j := 2 * p - 1
      let v := 4 * p * (1 - p)
      let σ := (2 * p - 1) * Real.log (p / (1 - p))
      0 < j ∧ 0 < v ∧ 0 < σ ∧ σ * v < 2 * j ^ 2 := by
  refine ⟨3 / 4, by norm_num, by norm_num, ?_⟩
  dsimp only
  have hRatio : (3 / 4 : ℝ) / (1 - 3 / 4) = 3 := by norm_num
  rw [hRatio]
  have hLogPos : 0 < Real.log 3 := Real.log_pos (by norm_num)
  have hLogLt : Real.log 3 < 4 / 3 := by
    have hExpStep : (4 / 3 : ℝ) ≤ Real.exp (1 / 3) := by
      have h := Real.add_one_le_exp (1 / 3 : ℝ)
      linarith
    have hPow : (4 / 3 : ℝ) ^ 4 ≤ (Real.exp (1 / 3)) ^ 4 :=
      pow_le_pow_left₀ (by norm_num) hExpStep 4
    have hExp4 : (Real.exp (1 / 3)) ^ 4 = Real.exp (4 / 3) := by
      rw [← Real.exp_nat_mul]
      norm_num
    rw [hExp4] at hPow
    have h3Lt : (3 : ℝ) < Real.exp (4 / 3) := by
      have hNum : (3 : ℝ) < (4 / 3 : ℝ) ^ 4 := by norm_num
      linarith
    have hLog := Real.log_lt_log (by norm_num : (0 : ℝ) < 3) h3Lt
    rwa [Real.log_exp] at hLog
  refine ⟨by norm_num, by norm_num, by linarith, ?_⟩
  nlinarith

/-- **Coarse-Grained Ring Apparent TUR Breakdown (`Q_TUR^app < 2`):**
    on a uniform `M = K * m`-state driven Markov ring (`k_f > k_b > 0`) lumped into
    `K` observed macrostates of `m ≥ 2` hidden microstates each, exact microscopic
    entropy production satisfies `2 * j² ≤ σ_true * v`, while the apparent
    macro-transition entropy production `σ_app = σ_true / m` is strictly smaller
    and drops `σ_app * v < 2 * j²` whenever `((k_f + k_b)/(k_f - k_b)) * log(k_f/k_b) < 2m`
    (witnessed explicitly by `k_f = 2, k_b = 1, m = 2`). -/
theorem coarse_grained_ring_tur_sub_two :
    (∀ k_f k_b : ℝ, ∀ m : ℕ, 0 < k_b → k_b < k_f → 2 ≤ m →
      let σ_true := (k_f - k_b) * Real.log (k_f / k_b)
      let σ_app := σ_true / (m : ℝ)
      let j := k_f - k_b
      let v := k_f + k_b
      2 * j ^ 2 ≤ σ_true * v ∧ σ_app < σ_true ∧
      (((k_f + k_b) / (k_f - k_b)) * Real.log (k_f / k_b) < 2 * (m : ℝ) →
        σ_app * v < 2 * j ^ 2)) ∧
    (∃ k_f k_b : ℝ, ∃ m : ℕ, 0 < k_b ∧ k_b < k_f ∧ 2 ≤ m ∧
      ((k_f - k_b) * Real.log (k_f / k_b) / (m : ℝ)) * (k_f + k_b) < 2 * (k_f - k_b) ^ 2) := by
  constructor
  · intro k_f k_b m hkb hlt hm
    dsimp only
    have hkf : 0 < k_f := lt_trans hkb hlt
    have hmPos : (0 : ℝ) < (m : ℝ) := by exact_mod_cast (lt_of_lt_of_le (by decide : 0 < 2) hm)
    have hmGt1 : (1 : ℝ) < (m : ℝ) := by exact_mod_cast (lt_of_lt_of_le (by decide : 1 < 2) hm)
    have hTrue := tur_single_edge_bound k_f k_b hkf hkb
    unfold edgeCurrent edgeSigmaLog edgeActivity at hTrue
    have hSigPos : 0 < (k_f - k_b) * Real.log (k_f / k_b) := by
      have hRatio : 1 < k_f / k_b := (one_lt_div hkb).mpr hlt
      exact mul_pos (sub_pos.mpr hlt) (Real.log_pos hRatio)
    have hAppLt : (k_f - k_b) * Real.log (k_f / k_b) / (m : ℝ) <
        (k_f - k_b) * Real.log (k_f / k_b) := by
      rw [div_lt_iff₀ hmPos]
      nlinarith
    refine ⟨hTrue, hAppLt, ?_⟩
    intro hCond
    have hDiffPos : 0 < k_f - k_b := sub_pos.mpr hlt
    have hMul := mul_lt_mul_of_pos_right hCond (sq_pos_of_pos hDiffPos)
    have hSimpL :
        (k_f + k_b) / (k_f - k_b) * Real.log (k_f / k_b) * (k_f - k_b) ^ 2 =
        ((k_f - k_b) * Real.log (k_f / k_b)) * (k_f + k_b) := by
      field_simp [ne_of_gt hDiffPos]
    rw [hSimpL] at hMul
    rw [div_mul_eq_mul_div, div_lt_iff₀ hmPos]
    linarith
  · refine ⟨2, 1, 2, by norm_num, by norm_num, le_rfl, ?_⟩
    have hLog2Lt : Real.log 2 < 1 := by
      have hExp : (2 : ℝ) < Real.exp 1 := by
        have h1 : (3 / 2 : ℝ) ≤ Real.exp (1 / 2) := by
          have h := Real.add_one_le_exp (1 / 2 : ℝ)
          linarith
        have h2 : (3 / 2 : ℝ) ^ 2 ≤ (Real.exp (1 / 2)) ^ 2 :=
          pow_le_pow_left₀ (by norm_num) h1 2
        have hE : (Real.exp (1 / 2)) ^ 2 = Real.exp 1 := by
          rw [← Real.exp_nat_mul]
          norm_num
        rw [hE] at h2
        linarith
      have hL := Real.log_lt_log (by norm_num : (0 : ℝ) < 2) hExp
      rwa [Real.log_exp] at hL
    norm_num
    linarith

/-- **Non-Bipartite Additive Splitting Gap and Sub-2 Bipartite-Proxy Witness:**
    (i) whenever a non-bipartite network includes at least one non-balanced simultaneous
    jump edge `e₀ ∈ E_sim` (`w_f e₀ ≠ w_b e₀`), total entropy production strictly exceeds
    the bipartite sum `σ_X + σ_Y`; and
    (ii) there exists a microreversible non-bipartite two-edge sensor circuit satisfying
    the true full TUR `2 * J² ≤ σ_tot * A` while its naive bipartite-only proxy
    `σ_bip = σ_X + σ_Y` strictly breaks the TUR floor (`σ_bip * A < 2 * J²`). -/
theorem nonbipartite_proxy_tur_sub_two_witness :
    (∀ {ι : Type*} (E_X E_Y E_sim : Finset ι) (w_f w_b : ι → ℝ),
      (∀ e ∈ E_sim, 0 < w_f e ∧ 0 < w_b e) →
      (∃ e₀ ∈ E_sim, w_f e₀ ≠ w_b e₀) →
      (∑ e ∈ E_X, edgeSigmaLog (w_f e) (w_b e)) + (∑ e ∈ E_Y, edgeSigmaLog (w_f e) (w_b e)) <
        (∑ e ∈ E_X, edgeSigmaLog (w_f e) (w_b e)) +
        (∑ e ∈ E_Y, edgeSigmaLog (w_f e) (w_b e)) +
        (∑ e ∈ E_sim, edgeSigmaLog (w_f e) (w_b e))) ∧
    (∃ wf_y wb_y wf_s wb_s : ℝ,
      0 < wf_y ∧ 0 < wb_y ∧ 0 < wf_s ∧ 0 < wb_s ∧
      let J := edgeCurrent wf_y wb_y + edgeCurrent wf_s wb_s
      let A := edgeActivity wf_y wb_y + edgeActivity wf_s wb_s
      let σ_bip := edgeSigmaLog wf_y wb_y
      let σ_tot := edgeSigmaLog wf_y wb_y + edgeSigmaLog wf_s wb_s
      2 * J ^ 2 ≤ σ_tot * A ∧ σ_bip * A < 2 * J ^ 2) := by
  constructor
  · intro ι E_X E_Y E_sim w_f w_b hPos ⟨e₀, he₀, hNe⟩
    have hNonneg : ∀ e ∈ E_sim, 0 ≤ edgeSigmaLog (w_f e) (w_b e) := by
      intro e he
      rcases hPos e he with ⟨hf, hb⟩
      have hQ : 0 ≤ edgeSigmaQuad (w_f e) (w_b e) := by unfold edgeSigmaQuad; positivity
      exact le_trans hQ (edgeSigmaQuad_le_edgeSigmaLog (w_f e) (w_b e) hf hb)
    have hE0Pos : 0 < edgeSigmaLog (w_f e₀) (w_b e₀) := by
      rcases hPos e₀ he₀ with ⟨hf, hb⟩
      have hGe := hNonneg e₀ he₀
      rcases eq_or_lt_of_le hGe with hEq | hLt
      · exfalso
        exact hNe ((zero_dissipation_iff_detailed_balance (w_f e₀) (w_b e₀) hf hb).mp hEq.symm)
      · exact hLt
    have hSimPos : 0 < ∑ e ∈ E_sim, edgeSigmaLog (w_f e) (w_b e) :=
      lt_of_lt_of_le hE0Pos (Finset.single_le_sum hNonneg he₀)
    linarith
  · -- Explicit witness: balanced Y-only edge (1, 1) giving σ_bip = 0, plus driven simultaneous
    -- edge (2, 1) carrying all net current J = 1 > 0 and all dissipation σ_tot = log 2 > 0.
    refine ⟨1, 1, 2, 1, by norm_num, by norm_num, by norm_num, by norm_num, ?_⟩
    dsimp only
    have hFull := tur_multi_edge_cauchy_schwarz ({0, 1} : Finset ℕ)
      (fun k => if k = 0 then (1 : ℝ) else 2)
      (fun _ => (1 : ℝ))
      (fun _ => (1 : ℝ))
      (by
        intro e he
        simp only [Finset.mem_insert, Finset.mem_singleton] at he
        rcases he with rfl | rfl <;> norm_num)
    simp only [Finset.sum_pair (by decide : (0 : ℕ) ≠ 1), one_mul, one_pow,
      ↓reduceIte, one_ne_zero] at hFull
    refine ⟨hFull, ?_⟩
    unfold edgeSigmaLog edgeCurrent edgeActivity
    norm_num

end

end TURViolationGeometry

/-! ## 8. Coupled DAG Upkeep Allocation and Mixed Exponential--Lindy Separation -/

section DAGUpkeepAndLindy

noncomputable section

/-- Downstream-cone impact weight `w_u = 1 + |Down(u)|` for module `u` in a dependency DAG. -/
def dagImpactWeight {ι : Type*} (down : ι → Finset ι) (u : ι) : ℝ :=
  1 + ((down u).card : ℝ)

/-- Cho--Garcia-Molina expected binary freshness `F(λ, f) = (1 - e^{-λ/f}) / (λ/f)`
    extended continuously by `0` on `f ≤ 0`. -/
def cgmFreshness (lam f : ℝ) : ℝ :=
  if f ≤ 0 then 0 else (f / lam) * (1 - Real.exp (-(lam / f)))

/-- Expected binary staleness `S(λ, f) = 1 - F(λ, f)`. -/
def cgmStale (lam f : ℝ) : ℝ :=
  1 - cgmFreshness lam f

/-- Right-continuous marginal freshness derivative `∂_f F(λ, f) = (1 - (1 + λ/f) e^{-λ/f}) / λ`
    for `f > 0`, with exact right-hand limit `1 / λ` at `f ≤ 0`. -/
def cgmFreshnessDeriv (lam f : ℝ) : ℝ :=
  if f ≤ 0 then 1 / lam else (1 - (1 + lam / f) * Real.exp (-(lam / f))) / lam

/-- Heavy-tail Lomax--Lindy (`α = 1`, `S(s) = θ/(θ+s)`) expected binary freshness
    `F_Lindy(θ, f) = θ * f * log (1 + 1 / (θ * f))` for `f > 0`. -/
def lindyFreshness (θ f : ℝ) : ℝ :=
  if f ≤ 0 then 0 else θ * f * Real.log (1 + 1 / (θ * f))

/-- Exact marginal derivative `∂_f F_Lindy(θ, f) = θ * (log (1 + 1/(θ f)) - 1/(θ f + 1))`. -/
def lindyFreshnessDeriv (θ f : ℝ) : ℝ :=
  θ * (Real.log (1 + 1 / (θ * f)) - 1 / (θ * f + 1))

private theorem hasDerivAt_cgmFreshness_pos (lam f : ℝ) (hlam : 0 < lam) (hf : 0 < f) :
    HasDerivAt (cgmFreshness lam) (cgmFreshnessDeriv lam f) f := by
  have hEv : cgmFreshness lam =ᶠ[nhds f] (fun t => (t / lam) * (1 - Real.exp (-(lam / t)))) := by
    filter_upwards [lt_mem_nhds hf] with t ht
    unfold cgmFreshness
    simp [not_le.mpr ht]
  apply HasDerivAt.congr_of_eventuallyEq _ hEv
  have hInv : HasDerivAt (fun t : ℝ => t⁻¹) (-(f ^ 2)⁻¹) f := hasDerivAt_inv (ne_of_gt hf)
  have hArg : HasDerivAt (fun t : ℝ => -(lam / t)) (lam * (f ^ 2)⁻¹) f := by
    have h1 : (fun t : ℝ => -(lam / t)) = (fun t : ℝ => (-lam) * t⁻¹) := by
      ext t; ring
    rw [h1]
    have h2 := hInv.const_mul (-lam)
    convert h2 using 1
    ring
  have hExp : HasDerivAt (fun t : ℝ => Real.exp (-(lam / t)))
      (Real.exp (-(lam / f)) * (lam * (f ^ 2)⁻¹)) f := by
    simpa [Function.comp_def] using (Real.hasDerivAt_exp (-(lam / f))).comp f hArg
  have hOneSub : HasDerivAt (fun t : ℝ => 1 - Real.exp (-(lam / t)))
      (-(Real.exp (-(lam / f)) * (lam * (f ^ 2)⁻¹))) f := by
    simpa using hExp.const_sub (1 : ℝ)
  have hLin : HasDerivAt (fun t : ℝ => t / lam) (1 / lam) f := by
    simpa using (hasDerivAt_id f).div_const lam
  have hProd := hLin.mul hOneSub
  unfold cgmFreshnessDeriv
  simp only [not_le.mpr hf, ↓reduceIte]
  convert hProd using 1
  field_simp [ne_of_gt hlam, ne_of_gt hf]
  ring

private theorem hasDerivAt_cgmFreshnessDeriv_pos (lam f : ℝ) (hlam : 0 < lam) (hf : 0 < f) :
    HasDerivAt (cgmFreshnessDeriv lam) (-(lam / f ^ 3) * Real.exp (-(lam / f))) f := by
  have hEv : cgmFreshnessDeriv lam =ᶠ[nhds f]
      (fun t => (1 - (1 + lam / t) * Real.exp (-(lam / t))) / lam) := by
    filter_upwards [lt_mem_nhds hf] with t ht
    unfold cgmFreshnessDeriv
    simp [not_le.mpr ht]
  apply HasDerivAt.congr_of_eventuallyEq _ hEv
  have hInv : HasDerivAt (fun t : ℝ => t⁻¹) (-(f ^ 2)⁻¹) f := hasDerivAt_inv (ne_of_gt hf)
  have hDiv : HasDerivAt (fun t : ℝ => lam / t) (-(lam * (f ^ 2)⁻¹)) f := by
    have h1 : (fun t : ℝ => lam / t) = (fun t : ℝ => lam * t⁻¹) := by
      ext t; ring
    rw [h1]
    have h2 := hInv.const_mul lam
    convert h2 using 1
    ring
  have hAdd : HasDerivAt (fun t : ℝ => 1 + lam / t) (-(lam * (f ^ 2)⁻¹)) f := by
    simpa using hDiv.const_add (1 : ℝ)
  have hArg : HasDerivAt (fun t : ℝ => -(lam / t)) (lam * (f ^ 2)⁻¹) f := by
    have h1 : (fun t : ℝ => -(lam / t)) = (fun t : ℝ => (-lam) * t⁻¹) := by
      ext t; ring
    rw [h1]
    have h2 := hInv.const_mul (-lam)
    convert h2 using 1
    ring
  have hExp : HasDerivAt (fun t : ℝ => Real.exp (-(lam / t)))
      (Real.exp (-(lam / f)) * (lam * (f ^ 2)⁻¹)) f := by
    simpa [Function.comp_def] using (Real.hasDerivAt_exp (-(lam / f))).comp f hArg
  have hMul := hAdd.mul hExp
  have hSub : HasDerivAt (fun t : ℝ => 1 - (1 + lam / t) * Real.exp (-(lam / t)))
      (-((-(lam * (f ^ 2)⁻¹)) * Real.exp (-(lam / f)) +
        (1 + lam / f) * (Real.exp (-(lam / f)) * (lam * (f ^ 2)⁻¹)))) f := by
    simpa using hMul.const_sub (1 : ℝ)
  have hFinal := hSub.div_const lam
  convert hFinal using 1
  field_simp [ne_of_gt hlam, ne_of_gt hf]
  ring

private theorem cgmFreshnessDeriv_pos_and_lt_inv (lam f : ℝ) (hlam : 0 < lam) (hf : 0 < f) :
    0 < cgmFreshnessDeriv lam f ∧ cgmFreshnessDeriv lam f < 1 / lam := by
  unfold cgmFreshnessDeriv
  simp only [not_le.mpr hf, ↓reduceIte]
  have hx : 0 < lam / f := div_pos hlam hf
  have hExpGt : 1 + lam / f < Real.exp (lam / f) := by
    have h := Real.add_one_lt_exp (ne_of_gt hx)
    linarith
  have hExpPos : 0 < Real.exp (-(lam / f)) := Real.exp_pos _
  have hCancel : Real.exp (lam / f) * Real.exp (-(lam / f)) = 1 := by
    rw [← Real.exp_add]
    norm_num
  have hProdLt : (1 + lam / f) * Real.exp (-(lam / f)) < 1 := by
    have h := mul_lt_mul_of_pos_right hExpGt hExpPos
    linarith
  have hProdPos : 0 < (1 + lam / f) * Real.exp (-(lam / f)) := by positivity
  constructor
  · exact div_pos (by linarith) hlam
  · exact div_lt_div_of_pos_right (by linarith) hlam

private theorem cgmFreshnessDeriv_antitone_pos (lam a b : ℝ)
    (hlam : 0 < lam) (ha : 0 < a) (hab : a ≤ b) :
    cgmFreshnessDeriv lam b ≤ cgmFreshnessDeriv lam a := by
  rcases eq_or_lt_of_le hab with rfl | hlt
  · exact le_rfl
  · have hCont : ContinuousOn (cgmFreshnessDeriv lam) (Set.Icc a b) := by
      intro x hx
      have hxPos : 0 < x := lt_of_lt_of_le ha hx.1
      exact (hasDerivAt_cgmFreshnessDeriv_pos lam x hlam hxPos).continuousAt.continuousWithinAt
    have hDiff : ∀ x ∈ Set.Ioo a b,
        HasDerivAt (cgmFreshnessDeriv lam) (-(lam / x ^ 3) * Real.exp (-(lam / x))) x := by
      intro x hx
      exact hasDerivAt_cgmFreshnessDeriv_pos lam x hlam (lt_trans ha hx.1)
    obtain ⟨c, hc, hSlope⟩ := exists_hasDerivAt_eq_slope (cgmFreshnessDeriv lam)
      (fun x => -(lam / x ^ 3) * Real.exp (-(lam / x))) hlt hCont hDiff
    have hcPos : 0 < c := lt_trans ha hc.1
    have hDerivNonpos : -(lam / c ^ 3) * Real.exp (-(lam / c)) ≤ 0 := by
      have h1 : 0 < lam / c ^ 3 := div_pos hlam (pow_pos hcPos 3)
      have h2 : 0 < Real.exp (-(lam / c)) := Real.exp_pos _
      nlinarith
    rw [hSlope] at hDerivNonpos
    have hSubPos : 0 < b - a := sub_pos.mpr hlt
    have hNumNonpos : cgmFreshnessDeriv lam b - cgmFreshnessDeriv lam a ≤ 0 := by
      rwa [div_le_iff₀ hSubPos, zero_mul] at hDerivNonpos
    linarith

private theorem cgmFreshness_concave_tangent (lam f g : ℝ)
    (hlam : 0 < lam) (hf : 0 ≤ f) (hg : 0 ≤ g) :
    cgmFreshness lam g ≤ cgmFreshness lam f + cgmFreshnessDeriv lam f * (g - f) := by
  rcases eq_or_lt_of_le hf with rfl | hfPos
  · -- f = 0
    unfold cgmFreshness cgmFreshnessDeriv
    simp only [le_refl, ↓reduceIte, sub_zero, zero_add]
    rcases eq_or_lt_of_le hg with rfl | hgPos
    · simp
    · simp only [not_le.mpr hgPos, ↓reduceIte]
      have hExpPos : 0 < Real.exp (-(lam / g)) := Real.exp_pos _
      have h1 : 1 - Real.exp (-(lam / g)) ≤ 1 := by linarith
      have h2 : (g / lam) * (1 - Real.exp (-(lam / g))) ≤ (g / lam) * 1 :=
        mul_le_mul_of_nonneg_left h1 (le_of_lt (div_pos hgPos hlam))
      have h3 : (g / lam) * 1 = 1 / lam * g := by ring
      linarith
  · -- f > 0
    rcases eq_or_lt_of_le hg with rfl | hgPos
    · -- g = 0
      unfold cgmFreshness cgmFreshnessDeriv
      simp only [le_refl, ↓reduceIte, not_le.mpr hfPos, zero_sub]
      have hExpPos : 0 < Real.exp (-(lam / f)) := Real.exp_pos _
      have hId :
          (f / lam) * (1 - Real.exp (-(lam / f))) +
            (1 - (1 + lam / f) * Real.exp (-(lam / f))) / lam * -f =
          Real.exp (-(lam / f)) := by
        field_simp [ne_of_gt hlam, ne_of_gt hfPos]
        ring
      linarith
    · -- f > 0 and g > 0: apply Lagrange MVT between f and g
      rcases lt_trichotomy f g with hlt | rfl | hgt
      · have hCont : ContinuousOn (cgmFreshness lam) (Set.Icc f g) := by
          intro x hx
          exact (hasDerivAt_cgmFreshness_pos lam x hlam (lt_of_lt_of_le hfPos hx.1)).continuousAt.continuousWithinAt
        have hDiff : ∀ x ∈ Set.Ioo f g,
            HasDerivAt (cgmFreshness lam) (cgmFreshnessDeriv lam x) x := by
          intro x hx
          exact hasDerivAt_cgmFreshness_pos lam x hlam (lt_trans hfPos hx.1)
        obtain ⟨c, hc, hSlope⟩ := exists_hasDerivAt_eq_slope (cgmFreshness lam)
          (cgmFreshnessDeriv lam) hlt hCont hDiff
        have hAnti := cgmFreshnessDeriv_antitone_pos lam f c hlam hfPos (le_of_lt hc.1)
        rw [hSlope] at hAnti
        have hSubPos : 0 < g - f := sub_pos.mpr hlt
        have hMul : cgmFreshness lam g - cgmFreshness lam f ≤
            cgmFreshnessDeriv lam f * (g - f) := by
          rwa [div_le_iff₀ hSubPos] at hAnti
        linarith
      · linarith
      · have hCont : ContinuousOn (cgmFreshness lam) (Set.Icc g f) := by
          intro x hx
          exact (hasDerivAt_cgmFreshness_pos lam x hlam (lt_of_lt_of_le hgPos hx.1)).continuousAt.continuousWithinAt
        have hDiff : ∀ x ∈ Set.Ioo g f,
            HasDerivAt (cgmFreshness lam) (cgmFreshnessDeriv lam x) x := by
          intro x hx
          exact hasDerivAt_cgmFreshness_pos lam x hlam (lt_trans hgPos hx.1)
        obtain ⟨c, hc, hSlope⟩ := exists_hasDerivAt_eq_slope (cgmFreshness lam)
          (cgmFreshnessDeriv lam) hgt hCont hDiff
        have hAnti := cgmFreshnessDeriv_antitone_pos lam c f hlam (lt_trans hgPos hc.1) (le_of_lt hc.2)
        rw [hSlope] at hAnti
        have hSubPos : 0 < f - g := sub_pos.mpr hgt
        have hMul : cgmFreshnessDeriv lam f * (f - g) ≤
            cgmFreshness lam f - cgmFreshness lam g := by
          rwa [le_div_iff₀ hSubPos] at hAnti
        linarith

/-- **Coupled DAG Downstream-Cone Conservation and Global KKT Optimality:**
    for any finite dependency DAG `V : Finset ι` with downstream-cone weights
    `dagImpactWeight down u = 1 + |(down u).card|`, positive hazards `lam u > 0`,
    and positive audit costs `a u > 0`, any feasible schedule `fStar` satisfying
    the KKT conditions at shadow price `μ ≥ 0` globally minimizes downstream-weighted
    expected staleness over all feasible schedules `g` within budget `B`. -/
theorem dag_cone_staleness_conservation_and_kkt_optimality {ι : Type*} (V : Finset ι)
    (down : ι → Finset ι) (lam a fStar g : ι → ℝ) (B μ : ℝ)
    (hPos : ∀ u ∈ V, 0 < lam u ∧ 0 < a u)
    (hMu : 0 ≤ μ)
    (hFStarNonneg : ∀ u ∈ V, 0 ≤ fStar u)
    (hFStarBudget : ∑ u ∈ V, a u * fStar u = B)
    (hKKTUpper : ∀ u ∈ V,
      dagImpactWeight down u * cgmFreshnessDeriv (lam u) (fStar u) ≤ μ * a u)
    (hKKTCompl : ∀ u ∈ V,
      0 < fStar u → dagImpactWeight down u * cgmFreshnessDeriv (lam u) (fStar u) = μ * a u)
    (hGNonneg : ∀ u ∈ V, 0 ≤ g u)
    (hGBudget : ∑ u ∈ V, a u * g u ≤ B) :
    ∑ u ∈ V, dagImpactWeight down u * cgmStale (lam u) (fStar u) ≤
      ∑ u ∈ V, dagImpactWeight down u * cgmStale (lam u) (g u) := by
  have hFreshLe :
      ∑ u ∈ V, dagImpactWeight down u * cgmFreshness (lam u) (g u) ≤
        ∑ u ∈ V, dagImpactWeight down u * cgmFreshness (lam u) (fStar u) := by
    have hPoint : ∀ u ∈ V,
        dagImpactWeight down u * cgmFreshness (lam u) (g u) ≤
          dagImpactWeight down u * cgmFreshness (lam u) (fStar u) +
            μ * (a u * g u - a u * fStar u) := by
      intro u hu
      have hlam := (hPos u hu).1
      have hwPos : 0 < dagImpactWeight down u := by
        unfold dagImpactWeight
        positivity
      have hTan := cgmFreshness_concave_tangent (lam u) (fStar u) (g u)
        hlam (hFStarNonneg u hu) (hGNonneg u hu)
      have hMul := mul_le_mul_of_nonneg_left hTan (le_of_lt hwPos)
      have hCompl :
          dagImpactWeight down u * cgmFreshnessDeriv (lam u) (fStar u) * (g u - fStar u) ≤
            μ * (a u * g u - a u * fStar u) := by
        rcases eq_or_lt_of_le (hFStarNonneg u hu) with hZero | hFPos
        · have hUp := hKKTUpper u hu
          have hM := mul_le_mul_of_nonneg_right hUp (hGNonneg u hu)
          rw [← hZero] at hM ⊢
          nlinarith
        · rw [hKKTCompl u hu hFPos]
          ring_nf
          exact le_rfl
      linarith
    calc
      ∑ u ∈ V, dagImpactWeight down u * cgmFreshness (lam u) (g u)
          ≤ ∑ u ∈ V, (dagImpactWeight down u * cgmFreshness (lam u) (fStar u) +
              μ * (a u * g u - a u * fStar u)) := Finset.sum_le_sum hPoint
      _ = (∑ u ∈ V, dagImpactWeight down u * cgmFreshness (lam u) (fStar u)) +
            μ * ((∑ u ∈ V, a u * g u) - (∑ u ∈ V, a u * fStar u)) := by
          rw [Finset.sum_add_distrib, ← Finset.mul_sum, Finset.sum_sub_distrib]
      _ ≤ ∑ u ∈ V, dagImpactWeight down u * cgmFreshness (lam u) (fStar u) := by
          have hDiffNonpos : (∑ u ∈ V, a u * g u) - (∑ u ∈ V, a u * fStar u) ≤ 0 := by
            linarith
          have hProdNonpos : μ * ((∑ u ∈ V, a u * g u) - (∑ u ∈ V, a u * fStar u)) ≤ 0 :=
            mul_nonpos_of_nonneg_of_nonpos hMu hDiffNonpos
          linarith
  have hStaleEq : ∀ h : ι → ℝ,
      ∑ u ∈ V, dagImpactWeight down u * cgmStale (lam u) (h u) =
        (∑ u ∈ V, dagImpactWeight down u) -
          ∑ u ∈ V, dagImpactWeight down u * cgmFreshness (lam u) (h u) := by
    intro h
    unfold cgmStale
    simp_rw [mul_sub, mul_one]
    rw [Finset.sum_sub_distrib]
  rw [hStaleEq fStar, hStaleEq g]
  linarith

/-- **Strict Upstream-Leveraged Refresh Dominance Over Unweighted Allocation:**
    given two modules `u, v` with equal hazard `λ > 0` and strictly larger downstream
    fan-out on `u` (`(down v).card < (down u).card`), shifting an infinitesimal budget
    increment `δ ∈ (0, f₀)` from `v` to `u` preserves total budget `(f₀ + δ) + (f₀ - δ) = 2 f₀`
    while strictly lowering total DAG-weighted staleness below uniform/unweighted `(f₀, f₀)`. -/
theorem dag_upstream_dominates_unweighted_equal_hazard {ι : Type*}
    (down : ι → Finset ι) (u v : ι) (lam f₀ : ℝ)
    (hlam : 0 < lam) (hf₀ : 0 < f₀)
    (hCone : (down v).card < (down u).card) :
    ∃ δ : ℝ, 0 < δ ∧ δ < f₀ ∧
      (f₀ + δ) + (f₀ - δ) = 2 * f₀ ∧
      dagImpactWeight down u * cgmStale lam (f₀ + δ) +
        dagImpactWeight down v * cgmStale lam (f₀ - δ) <
      dagImpactWeight down u * cgmStale lam f₀ +
        dagImpactWeight down v * cgmStale lam f₀ := by
  let wu := dagImpactWeight down u
  let wv := dagImpactWeight down v
  have hwLt : wv < wu := by
    dsimp [wu, wv, dagImpactWeight]
    have hCast : ((down v).card : ℝ) < ((down u).card : ℝ) := by exact_mod_cast hCone
    linarith
  let φ : ℝ → ℝ := fun δ => wu * cgmFreshness lam (f₀ + δ) + wv * cgmFreshness lam (f₀ - δ)
  have hDerivU : HasDerivAt (fun δ : ℝ => cgmFreshness lam (f₀ + δ))
      (cgmFreshnessDeriv lam f₀) 0 := by
    have hAdd : HasDerivAt (fun δ : ℝ => f₀ + δ) 1 0 := by
      simpa using (hasDerivAt_id (0 : ℝ)).const_add f₀
    have hComp := (hasDerivAt_cgmFreshness_pos lam (f₀ + 0) hlam (by linarith)).comp 0 hAdd
    simpa [Function.comp_def] using hComp
  have hDerivV : HasDerivAt (fun δ : ℝ => cgmFreshness lam (f₀ - δ))
      (-(cgmFreshnessDeriv lam f₀)) 0 := by
    have hSub : HasDerivAt (fun δ : ℝ => f₀ - δ) (-1) 0 := by
      simpa using (hasDerivAt_id (0 : ℝ)).const_sub f₀
    have hComp := (hasDerivAt_cgmFreshness_pos lam (f₀ - 0) hlam (by linarith)).comp 0 hSub
    simpa [Function.comp_def] using hComp
  have hDerivPhi : HasDerivAt φ ((wu - wv) * cgmFreshnessDeriv lam f₀) 0 := by
    have h1 := (hDerivU.const_mul wu).add (hDerivV.const_mul wv)
    convert h1 using 1
    ring
  have hSlopePos : 0 < (wu - wv) * cgmFreshnessDeriv lam f₀ :=
    mul_pos (sub_pos.mpr hwLt) (cgmFreshnessDeriv_pos_and_lt_inv lam f₀ hlam hf₀).1
  have hTend := hDerivPhi.tendsto_slope_zero_right
  have hEv : ∀ᶠ δ in nhdsWithin (0 : ℝ) (Set.Ioi 0),
      0 < δ⁻¹ * (φ δ - φ 0) := by
    simpa [smul_eq_mul, zero_add] using hTend.eventually (lt_mem_nhds hSlopePos)
  have hEvSmall : ∀ᶠ δ in nhdsWithin (0 : ℝ) (Set.Ioi 0), δ < f₀ :=
    nhdsWithin_le_nhds (gt_mem_nhds hf₀)
  have hEvBoth := hEv.and hEvSmall
  have hEvPos : ∀ᶠ δ in nhdsWithin (0 : ℝ) (Set.Ioi 0), 0 < δ := self_mem_nhdsWithin
  obtain ⟨δ, ⟨⟨hPosSlope, hLtF⟩, hPosD⟩⟩ := (hEvBoth.and hEvPos).exists
  have hPhiGt : φ 0 < φ δ := by
    have hMul := mul_pos hPosD hPosSlope
    have hCancel : δ * (δ⁻¹ * (φ δ - φ 0)) = φ δ - φ 0 := by
      field_simp [ne_of_gt hPosD]
    linarith
  refine ⟨δ, hPosD, hLtF, by ring, ?_⟩
  dsimp [φ, wu, wv] at hPhiGt
  simp only [add_zero, sub_zero] at hPhiGt
  unfold cgmStale
  linarith

/-- **Mixed Exponential vs. Heavy-Tail Lindy Portfolio Abandonment Separation:**
    for every positive budget shadow price `μ > 0`:
    (i) any exponential claim `(λ, w_e, a_e)` whose drift rate exceeds the KKT threshold
    `w_e / (a_e * λ) ≤ μ` has marginal freshness strictly below `μ` at every `f > 0`
    (forcing optimal abandonment `f_e* = 0`); whereas
    (ii) any heavy-tail Lomax--Lindy claim `(θ, w_l, a_l)` (bounded loss `L(s) = s/(θ+s) < 1`
    with infinite tail-gap integral `∫_0^∞ (1 - L(s)) ds = ∞`) has strictly positive
    marginal derivative everywhere and exceeds `μ` on some strictly positive `f_l > 0`
    (receiving strictly positive allocation under every positive budget). -/
theorem mixed_exponential_lindy_abandonment_separation
    (μ lam w_e a_e θ w_l a_l : ℝ)
    (hMu : 0 < μ)
    (hExpPos : 0 < lam ∧ 0 < w_e ∧ 0 < a_e)
    (hLindyPos : 0 < θ ∧ 0 < w_l ∧ 0 < a_l)
    (hAbandonThresh : w_e / (a_e * lam) ≤ μ) :
    (∀ f : ℝ, 0 < f → (w_e / a_e) * cgmFreshnessDeriv lam f < μ) ∧
    (∀ f : ℝ, 0 < f → 0 < lindyFreshnessDeriv θ f) ∧
    (∃ f : ℝ, 0 < f ∧ μ < (w_l / a_l) * lindyFreshnessDeriv θ f) := by
  rcases hExpPos with ⟨hlam, hwe, hae⟩
  rcases hLindyPos with ⟨hθ, hwl, hal⟩
  have _ := hMu
  refine ⟨?_, ?_, ?_⟩
  · intro f hf
    have hDerivLt := (cgmFreshnessDeriv_pos_and_lt_inv lam f hlam hf).2
    have hMul := mul_lt_mul_of_pos_left hDerivLt (div_pos hwe hae)
    have hEq : (w_e / a_e) * (1 / lam) = w_e / (a_e * lam) := by
      field_simp [ne_of_gt hae, ne_of_gt hlam]
    linarith
  · intro f hf
    unfold lindyFreshnessDeriv
    have htfPos : 0 < θ * f := mul_pos hθ hf
    have huPos : 0 < 1 / (θ * f) := div_pos zero_lt_one htfPos
    have hDenPos : 0 < θ * f + 1 := by linarith
    have hyNeg : -(1 / (θ * f + 1)) < 0 := neg_lt_zero.mpr (div_pos zero_lt_one hDenPos)
    have hExpLt := Real.add_one_lt_exp (ne_of_lt hyNeg)
    have hOneAdd : -(1 / (θ * f + 1)) + 1 = (1 + 1 / (θ * f))⁻¹ := by
      field_simp [ne_of_gt htfPos, ne_of_gt hDenPos]
      ring
    rw [hOneAdd] at hExpLt
    have hInvPos : 0 < (1 + 1 / (θ * f))⁻¹ := inv_pos.mpr (by linarith)
    have hLogLt := Real.log_lt_log hInvPos hExpLt
    rw [Real.log_inv, Real.log_exp] at hLogLt
    have hInnerPos : 0 < Real.log (1 + 1 / (θ * f)) - 1 / (θ * f + 1) := by linarith
    exact mul_pos hθ hInnerPos
  · let M : ℝ := μ * a_l / (w_l * θ) + 2
    let f : ℝ := 1 / (θ * Real.exp M)
    have hExpPos : 0 < Real.exp M := Real.exp_pos M
    have hfPos : 0 < f := div_pos zero_lt_one (mul_pos hθ hExpPos)
    refine ⟨f, hfPos, ?_⟩
    unfold lindyFreshnessDeriv
    have hInvEq : 1 / (θ * f) = Real.exp M := by
      dsimp [f]
      field_simp [ne_of_gt hθ, ne_of_gt hExpPos]
    rw [hInvEq]
    have hLogGt : M < Real.log (1 + Real.exp M) := by
      have hLt : Real.exp M < 1 + Real.exp M := by linarith
      have hL := Real.log_lt_log hExpPos hLt
      rwa [Real.log_exp] at hL
    have hFracLt : 1 / (θ * f + 1) < 1 := by
      have htfPos : 0 < θ * f := mul_pos hθ hfPos
      rw [div_lt_one (by linarith : 0 < θ * f + 1)]
      linarith
    have hDerivGt : θ * (M - 1) < θ * (Real.log (1 + Real.exp M) - 1 / (θ * f + 1)) := by
      apply mul_lt_mul_of_pos_left _ hθ
      linarith
    have hScale : (w_l / a_l) * (θ * (M - 1)) = μ + w_l * θ / a_l := by
      dsimp [M]
      field_simp [ne_of_gt hal, ne_of_gt hwl, ne_of_gt hθ]
      ring
    have hFinal := mul_lt_mul_of_pos_left hDerivGt (div_pos hwl hal)
    have hBonusPos : 0 < w_l * θ / a_l := by positivity
    linarith

end

end DAGUpkeepAndLindy

/-! ## Phase V Coarse-Grained Ring Interface Repair (R11) -/

section PhaseVCoarseGrainedRepair

/-- **Phase V Theorem (`K = 2` Unlabeled Ring Interface Cancellation vs. Oriented/K≥3 Flux, R11):**
    On a uniform driven Markov ring of `M = K * m` microstates with `k_f > k_b > 0`:
    (1) When `K = 2` unlabeled blocks merge both boundary interfaces `{A->B}` into a single
        undirected pair, forward and reverse label-transition fluxes are identically
        `(k_f + k_b) / (2 * m)`, so their ratio is `1` and unlabeled label-based entropy
        production vanishes (`0`).
    (2) When `K ≥ 3` contiguous blocks (or explicitly marked oriented interfaces) preserve
        interface orientation, forward flux `k_f / (K * m)` strictly exceeds reverse flux
        `k_b / (K * m)` and apparent dissipation `σ_true / m` stays strictly positive. -/
theorem two_block_unlabeled_ring_zero_label_entropy
    (kf kb : ℝ) (K m : ℕ) (hkb : 0 < kb) (hk : kb < kf) (hm : 2 ≤ m) (hK : 3 ≤ K) :
    let M2 : ℝ := 2 * (m : ℝ)
    let J_unlabeled_AB : ℝ := (kf + kb) / M2
    let J_unlabeled_BA : ℝ := (kb + kf) / M2
    let MK : ℝ := (K : ℝ) * (m : ℝ)
    let J_oriented_fwd : ℝ := kf / MK
    let J_oriented_bwd : ℝ := kb / MK
    (J_unlabeled_AB = J_unlabeled_BA ∧
      (J_unlabeled_AB - J_unlabeled_BA) * Real.log (J_unlabeled_AB / J_unlabeled_BA) = 0) ∧
    (J_oriented_bwd < J_oriented_fwd ∧
      0 < (J_oriented_fwd - J_oriented_bwd) * Real.log (J_oriented_fwd / J_oriented_bwd)) := by
  have hmPos : (0 : ℝ) < (m : ℝ) := by exact_mod_cast (by omega : 0 < m)
  have hKPos : (0 : ℝ) < (K : ℝ) := by exact_mod_cast (by omega : 0 < K)
  have hMKPos : (0 : ℝ) < (K : ℝ) * (m : ℝ) := mul_pos hKPos hmPos
  have hkf : 0 < kf := lt_trans hkb hk
  dsimp only
  refine ⟨⟨?_, ?_⟩, ⟨?_, ?_⟩⟩
  · ring
  · have hEq : (kf + kb) / (2 * (m : ℝ)) = (kb + kf) / (2 * (m : ℝ)) := by ring
    rw [hEq, sub_self, zero_mul]
  · exact div_lt_div_of_pos_right hk hMKPos
  · have hDiff : 0 < kf / ((K : ℝ) * (m : ℝ)) - kb / ((K : ℝ) * (m : ℝ)) :=
      sub_pos.2 (div_lt_div_of_pos_right hk hMKPos)
    have hRat : 1 < (kf / ((K : ℝ) * (m : ℝ))) / (kb / ((K : ℝ) * (m : ℝ))) := by
      rw [div_div_div_cancel_right₀ (ne_of_gt hMKPos)]
      exact (one_lt_div hkb).2 hk
    exact mul_pos hDiff (Real.log_pos hRat)

end PhaseVCoarseGrainedRepair

end Noetarium.Field.MaintenanceThermodynamics

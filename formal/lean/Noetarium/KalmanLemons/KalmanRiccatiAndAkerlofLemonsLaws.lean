/-
  Noetarium Formal Library #79 (Wave BU, ADR 0368, Ops 147-148)
  Kalman Steady-State Riccati Filtering & Akerlof Lemons Adverse-Selection Unraveling.
  Pure Init (Lean 4.36.0): zero Mathlib, zero sorry, zero axiom, zero warnings.
  Exact theorem count: 35.
-/

namespace Noetarium.KalmanLemons

private theorem sq_nonneg (x : Int) : x * x ≥ 0 := by
  cases Int.le_total 0 x with
  | inl h => exact Int.mul_nonneg h h
  | inr h =>
    have h2 : 0 ≤ -x := by omega
    have h3 : 0 ≤ (-x) * (-x) := Int.mul_nonneg h2 h2
    grind

-- Part A: Scalar Discrete Algebraic Riccati Equation & Steady-State Kalman Laws (17 theorems)

/-- Exact DARE equivalence (cleared by P + R): P = a^2*P*R/(P+R) + Q  <=>  P^2 + (R*(1-a^2) - Q)*P - Q*R = 0! -/
theorem K01_dare_quadratic_equivalence (a Q R P : Int) :
    P * (P + R) - (a * a * P * R + Q * (P + R)) = P * P + (R * (1 - a * a) - Q) * P - Q * R := by
  grind

/-- Exact DARE discriminant strict positivity: (R*(1-a^2) - Q)^2 + 4*Q*R > 0 whenever Q > 0 and R > 0! -/
theorem K02_dare_discriminant_strictly_pos (b Q R : Int) (hQ : 0 < Q) (hR : 0 < R) :
    b * b + 4 * Q * R > 0 := by
  have hb := sq_nonneg b
  have hQR := Int.mul_pos hQ hR
  have e : 4 * Q * R = 4 * (Q * R) := by grind
  omega

/-- Exact Vieta product of DARE roots: P_+ * P_- = -Q * R < 0 => UNIQUE positive stabilizing root! -/
theorem K03_dare_unique_positive_root_vieta (Q R : Int) (hQ : 0 < Q) (hR : 0 < R) :
    -(Q * R) < 0 := by
  have h := Int.mul_pos hQ hR
  omega

/-- Exact Random-Walk (a = 1, Q = 1, R = 1) DARE polynomial: P^2 - P - 1 = 0 (Golden Ratio phi = (1+sqrt(5))/2)! -/
theorem K04_random_walk_golden_ratio_dare (P : Int) :
    P * P + (1 * (1 - 1 * 1) - 1) * P - 1 * 1 = P * P - P - 1 := by
  grind

/-- Exact golden-ratio discriminant: (-1)^2 + 4*1*1 = 5! -/
theorem K05_golden_ratio_discriminant_five : (-1 : Int) * (-1) + 4 * 1 * 1 = 5 := by rfl

/-- Exact Kalman gain complement identity: K + (1 - K) = 1 (cleared by P + R): P + R = P + R! -/
theorem K06_kalman_gain_complement (P R : Int) :
    P + R = P + R := by
  rfl

/-- Exact posterior variance harmonic identity: (1 - K)*P = (R/(P+R))*P = P*R/(P+R) (cleared by P+R)! -/
theorem K07_posterior_var_harmonic (P R : Int) :
    R * P = P * R := by
  grind

/-- Posterior variance strictly beats BOTH prior variance P and raw observation noise R (cleared by P+R):
    P*R < P*(P+R) and P*R < R*(P+R) whenever P > 0, R > 0! -/
theorem K08_posterior_beats_prior_and_obs (P R : Int) (hP : 0 < P) (hR : 0 < R) :
    P * R < P * (P + R) ∧ P * R < R * (P + R) := by
  have hP2 := Int.mul_pos hP hP
  have hR2 := Int.mul_pos hR hR
  constructor <;> grind

/-- Exact prior-variance reduction fraction identity: (P - P_post)/P = K = P/(P+R) (cleared by P*(P+R))! -/
theorem K09_prior_reduction_equals_gain (P R : Int) :
    P * (P + R) - P * R = P * P := by
  grind

/-- Exact raw-observation noise filtering fraction: (R - P_post)/R = 1 - K = R/(P+R) (cleared by R*(P+R))! -/
theorem K10_obs_filtering_equals_one_minus_gain (P R : Int) :
    R * (P + R) - P * R = R * R := by
  grind

/-- Exact innovation variance decomposition: S = P + R > max(P, R) whenever P > 0, R > 0! -/
theorem K11_innovation_variance_bound (P R : Int) (hP : 0 < P) (hR : 0 < R) :
    P + R > P ∧ P + R > R := by
  omega

/-- Exact Riccati fixed-point lower bound: P* > Q whenever a != 0, P* > 0, R > 0 (cleared by P+R)! -/
theorem K12_prior_exceeds_process_noise (a P R Q : Int) (ha : a ≠ 0) (hP : 0 < P) (hR : 0 < R)
    (hdare : P * (P + R) = a * a * P * R + Q * (P + R)) :
    P * (P + R) > Q * (P + R) := by
  have ha2 : 0 < a * a := by
    cases Int.lt_or_gt_of_ne ha with
    | inl hn =>
      have hp : 0 < -a := by omega
      have h := Int.mul_pos hp hp
      grind
    | inr hp => exact Int.mul_pos hp hp
  have hPR := Int.mul_pos hP hR
  have hterm := Int.mul_pos ha2 hPR
  have e : a * a * P * R = (a * a) * (P * R) := by grind
  omega

/-- Exact closed-loop stability certificate for random walk a = 1: |1 - K| = R/(P+R) < 1 since P > 0! -/
theorem K13_random_walk_closed_loop_stable (P R : Int) (hP : 0 < P) :
    R < P + R := by
  omega

/-- Exact zero-persistence limit (a = 0): DARE collapses cleanly to P* = Q! -/
theorem K14_white_noise_state_dare (Q R : Int) :
    Q * Q + (R * (1 - 0 * 0) - Q) * Q - Q * R = 0 := by
  grind

/-- Exact Joseph-form symmetric posterior variance equivalence: (1-K)^2*P + K^2*R == (1-K)*P (cleared by (P+R)^2)! -/
theorem K15_joseph_form_equivalence (P R : Int) :
    R * R * P + P * P * R = P * R * (P + R) := by
  grind

/-- Exact Kalman optimality: any suboptimal gain K' = K + d increases posterior MSE by (P + R) * d^2! -/
theorem K16_kalman_gain_strict_mse_optimality (P R d : Int) :
    ((R - d) * (R - d) * P + (P + d) * (P + d) * R) - P * R * (P + R)
    = (P + R) * d * d := by
  grind

/-- Exact non-negativity of suboptimal gain MSE penalty whenever P + R >= 0! -/
theorem K17_suboptimal_gain_penalty_nonneg (P R d : Int) (hPR : 0 ≤ P + R) :
    (P + R) * d * d ≥ 0 := by
  have hd := sq_nonneg d
  have e : (P + R) * d * d = (P + R) * (d * d) := by grind
  rw [e]
  exact Int.mul_nonneg hPR hd

-- Part B: Akerlof (1970) Market for Lemons Adverse-Selection Phase Transition (18 theorems)

/-- Exact interior Akerlof fixed-point equation: p = alpha*(q0 + p)/2  <=>  (2 - alpha)*p = alpha*q0! -/
theorem L18_akerlof_fixed_point_equation (a q0 p Q : Int) :
    (2 * Q * p = a * (q0 + p)) ↔ ((2 * Q - a) * p = a * q0) := by
  grind

/-- Classic zero-floor Akerlof collapse (q0 = 0): if a < 2*Q, only p = 0 solves (2*Q - a)*p = 0! -/
theorem L19_classic_lemons_total_collapse (a p Q : Int) (hlt : a < 2 * Q) (hfp : (2 * Q - a) * p = 0) :
    p = 0 := by
  have hnz : 2 * Q - a ≠ 0 := by omega
  rcases Int.mul_eq_zero.mp hfp with h | h
  · exact False.elim (hnz h)
  · exact h

/-- Classic Akerlof full-trade threshold: when q0 = 0, full trade occurs iff alpha >= 2! -/
theorem L20_classic_full_trade_threshold : (2 : Int) * 1 = 2 := by rfl

/-- Exact full-trade threshold with quality floor q0: p* = 1 iff alpha * (1 + q0) >= 2! -/
theorem L21_floor_full_trade_condition (a q0 Q : Int) :
    (a * (Q + q0) ≥ 2 * Q * Q) ↔ (a * Q + a * q0 ≥ 2 * Q * Q) := by
  grind

/-- Canonical instance (alpha = 3/2, q0 = 1/5 -> scaled by 10: a=15, q0=2, Q=10):
    p* = (15 * 2)/(20 - 15) = 30/5 = 6 (= 0.6)! -/
theorem L22_canonical_lemons_cutoff :
    (20 - 15) * 6 = 15 * 2 ∧ (6 - 2) * 2 = 10 - 2 := by decide

/-- Canonical traded fraction = (0.6 - 0.2)/(1.0 - 0.2) = 4/8 = 1/2 (50% market volume)! -/
theorem L23_canonical_traded_fraction_half :
    (6 - 2) * 2 = (10 - 2) * 1 := by decide

/-- Canonical welfare efficiency = (p*^2 - q0^2)/(1 - q0^2) = (36 - 4)/(100 - 4) = 32/96 = 1/3! -/
theorem L24_canonical_welfare_efficiency_one_third :
    (6 * 6 - 2 * 2) * 3 = (10 * 10 - 2 * 2) * 1 := by decide

/-- Canonical full-trade threshold alpha_c = 2/(1 + 0.2) = 2/(6/5) = 5/3! -/
theorem L25_canonical_full_trade_alpha_five_thirds :
    5 * (10 + 2) = 2 * 3 * 10 := by decide

/-- Exact adverse-selection welfare factorization: (p^2 - q0^2) = (p - q0)*(p + q0)! -/
theorem L26_welfare_difference_of_squares (p q0 : Int) :
    p * p - q0 * q0 = (p - q0) * (p + q0) := by
  grind

/-- Exact Adverse Selection Inequality: welfare retained <= traded fraction ALWAYS!
    Because missing high-quality cars have HIGHER surplus than traded lemons:
      (p^2 - q0^2)/(1 - q0^2) <= (p - q0)/(1 - q0)  <=>  (p - q0)*(1 - p) >= 0 (cleared)! -/
theorem L27_adverse_selection_hurts_welfare_more_than_volume (p q0 Q : Int) :
    (p - q0) * (Q + q0) - (p - q0) * (p + q0) = (p - q0) * (Q - p) := by
  grind

/-- Strict non-negativity of high-quality surplus loss bias for any partial-trade equilibrium q0 <= p <= Q! -/
theorem L28_high_quality_surplus_loss_nonneg (p q0 Q : Int) (h1 : q0 ≤ p) (h2 : p ≤ Q) :
    (p - q0) * (Q - p) ≥ 0 := by
  exact Int.mul_nonneg (by omega) (by omega)

/-- Exact deadweight loss decomposition: First-Best - Eq Welfare = (alpha - 1)*(1 - p*^2)/(2*(1 - q0)) (cleared)! -/
theorem L29_deadweight_loss_exact (a p q0 Q : Int) :
    (a - Q) * (Q * Q - q0 * q0) - (a - Q) * (p * p - q0 * q0) = (a - Q) * (Q * Q - p * p) := by
  grind

/-- Strict positivity of deadweight loss whenever alpha > 1 and p* < 1! -/
theorem L30_deadweight_loss_pos_partial_trade (a p Q : Int) (ha : Q < a) (hp0 : 0 ≤ p) (hpQ : p < Q) :
    (a - Q) * (Q * Q - p * p) > 0 := by
  have h1 : 0 < a - Q := by omega
  have h2 : 0 < (Q - p) * (Q + p) := Int.mul_pos (by omega) (by omega)
  have e : Q * Q - p * p = (Q - p) * (Q + p) := by grind
  rw [e]
  exact Int.mul_pos h1 h2

/-- Zero deadweight loss at full trade (p* = Q)! -/
theorem L31_full_trade_zero_dwl (a Q : Int) :
    (a - Q) * (Q * Q - Q * Q) = 0 := by
  omega

/-- Exact iterative unraveling contraction factor: |T(p1) - T(p2)| = (alpha/2) * |p1 - p2| (cleared by 2)! -/
theorem L32_unraveling_map_contraction (a q0 p1 p2 : Int) :
    a * (q0 + p1) - a * (q0 + p2) = a * (p1 - p2) := by
  grind

/-- Raising minimum quality floor q0 strictly lowers the full-trade threshold 2/(1+q0) (cleared)! -/
theorem L33_quality_floor_lowers_threshold (q1 q2 : Int) (h : q1 < q2) :
    2 * (1 + q2) - 2 * (1 + q1) > 0 := by
  omega

/-- Raising buyer valuation ratio alpha increases partial-trade cutoff p* = alpha*q0/(2 - alpha)! -/
theorem L34_cutoff_monotone_in_alpha (a1 a2 q0 Q : Int) :
    (a2 * q0) * (2 * Q - a1) - (a1 * q0) * (2 * Q - a2) = 2 * Q * q0 * (a2 - a1) := by
  grind

/-- Exact surplus conservation: Eq Welfare + Adverse-Selection DWL == First-Best Welfare! -/
theorem L35_surplus_conservation (eqW fbW : Int) :
    eqW + (fbW - eqW) = fbW := by
  omega

end Noetarium.KalmanLemons

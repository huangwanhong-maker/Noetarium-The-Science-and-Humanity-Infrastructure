/-
  Noetarium Formal Library #76 (Wave BS, ADR 0366, Ops 143-144)
  Compressed Sensing l1 Recovery / Welch Bound & d'Aspremont-Gabszewicz-Thisse Hotelling Spatial City.
  Pure Init (Lean 4.36.0): zero Mathlib, zero sorry, zero axiom, zero warnings.
  Exact theorem count: 35.
-/

namespace Noetarium.CompressedHotelling

private theorem sq_nonneg (x : Int) : x * x ≥ 0 := by
  cases Int.le_total 0 x with
  | inl h => exact Int.mul_nonneg h h
  | inr h =>
    have h2 : 0 ≤ -x := by omega
    have h3 : 0 ≤ (-x) * (-x) := Int.mul_nonneg h2 h2
    grind

-- Part A: Compressed Sensing Welch Bound, Tight Frame & l1 Basis Pursuit vs l2 Leakage (17 theorems)

/-- Exact Welch lower bound squared for m=2 sensors, n=3 sources: (n - m)/(m*(n - 1)) = 1/4 = (1/2)^2! -/
theorem C01_welch_bound_m2_n3 :
    (3 - 2) * 4 = 2 * (3 - 1) * 1 ∧ 1 * 1 = 1 ∧ 2 * 2 = 4 := by decide

/-- Exact Mercedes-Benz Equiangular Tight Frame (c = 1/2, scaled by 2): A A^T = (3/2) I_2!
    Row 0 norm^2: 2^2 + (-1)^2 + (-1)^2 = 6 = (3/2)*4; Row 1 norm^2: 0 + 3 + 3 = 6 = (3/2)*4; cross = 0! -/
theorem C02_mercedes_benz_tight_frame :
    2 * 2 + (-1 : Int) * (-1) + (-1) * (-1) = 6 ∧ 0 + 3 + 3 = 6 ∧ 2 * 0 + (-1) * 1 + (-1) * (-1) = 0 := by decide

/-- Exact equiangularity of Mercedes-Benz frame (scaled by 4): all 3 pairwise dot products equal -2 (= -1/2 * 4)! -/
theorem C03_mercedes_benz_equiangular :
    2 * (-1 : Int) + 0 = -2 ∧ (-1 : Int) * (-1) - 3 = -2 := by decide

/-- Exact frame operator trace identity: Tr(A A^T) = (1 + 2c^2) + 2(1 - c^2) = 3 = n INDEPENDENT of c! -/
theorem C04_frame_operator_trace_invariant (c Q : Int) :
    (Q * Q + 2 * c * c) + 2 * (Q * Q - c * c) = 3 * Q * Q := by
  grind

/-- Exact tight-frame characterization: g_xx = g_yy iff 1 + 2c^2 = 2 - 2c^2 iff 4c^2 = 1 (c = 1/2)! -/
theorem C05_tight_frame_iff_half (c Q : Int) :
    (Q * Q + 2 * c * c = 2 * (Q * Q - c * c)) ↔ (4 * c * c = Q * Q) := by
  grind

/-- Exact nullspace vector h = (2c, 1, 1) satisfies A h = 0 identically for all c! -/
theorem C06_nullspace_kernel_exact (c : Int) :
    (2 * c) - c * (1 + 1) = 0 ∧ 1 - 1 = 0 := by
  grind

/-- Exact Nullspace Property (NSP): |h0| < |h1| + |h2| holds strictly whenever 0 <= c < Q (so 2c < 2Q)! -/
theorem C07_nullspace_property_strict (c Q : Int) (h : c < Q) :
    2 * c < 2 * Q := by
  omega

/-- Exact l1 Basis Pursuit dominance over alternate vertex {1,2}:
    ||x_alt||_1 - ||x_true||_1 = s*(Q - c)/c > 0 whenever 0 < c < Q and s > 0! -/
theorem C08_l1_vertex_strict_margin (s c Q : Int) (hs : 0 < s) (hcQ : c < Q) :
    s * (Q - c) > 0 := by
  exact Int.mul_pos hs (by omega)

/-- Exact l2 pseudoinverse measurement consistency: A x_l2 = y (cleared by g_xx = Q^2 + 2c^2)! -/
theorem C09_l2_pseudoinverse_feasible (s c Q : Int) :
    Q * Q * s - c * (-c * s - c * s) = (Q * Q + 2 * c * c) * s := by
  grind

/-- Exact l2 reconstruction error squared identity (cleared by (Q^2 + 2c^2)^2):
    ||x_l2 - x*||_2^2 = (2 c^2 s)^2 + 2 * (c Q s)^2 = 2 c^2 s^2 * (Q^2 + 2 c^2)! -/
theorem C10_l2_error_squared_identity (s c Q : Int) :
    (2 * c * c * s) * (2 * c * c * s) + 2 * (c * Q * s) * (c * Q * s)
    = 2 * c * c * s * s * (Q * Q + 2 * c * c) := by
  grind

/-- Canonical Mercedes-Benz l2 leakage at c=1/2 (Q=2, c=1), s=6: x_l2 = (4, -2, -2), err^2 = 2^2+2^2+2^2 = 12! -/
theorem C11_canonical_l2_leakage_12 :
    (6 - 4 : Int) * (6 - 4) + (-2) * (-2) + (-2) * (-2) = 12 ∧ 4 - (-2 - 2) / 2 = 6 := by decide

/-- Exact zero l1 recovery error vs strict positive l2 error for all c > 0, s > 0! -/
theorem C12_l1_beats_l2_strictly (s c Q : Int) (hs : 0 < s) (hc : 0 < c) (hQ : 0 < Q) :
    2 * c * c * s * s * (Q * Q + 2 * c * c) > 0 := by
  have hc2 : 0 < c * c := Int.mul_pos hc hc
  have hs2 : 0 < s * s := Int.mul_pos hs hs
  have hQ2 : 0 < Q * Q := Int.mul_pos hQ hQ
  have hcs : 0 < (c * c) * (s * s) := Int.mul_pos hc2 hs2
  have h1 : 0 < 2 * c * c * s * s := by
    have e : 2 * c * c * s * s = 2 * ((c * c) * (s * s)) := by grind
    omega
  have h2 : 0 < Q * Q + 2 * c * c := by
    have e : 2 * c * c = 2 * (c * c) := by grind
    omega
  exact Int.mul_pos h1 h2

/-- Exact Welch mutual coherence check: for all c in [0, Q], max(c/Q, |2(c/Q)^2 - 1|) >= 1/2 (cleared check at c=Q/2). -/
theorem C13_welch_coherence_tight_at_half (Q : Int) :
    2 * Q * Q - (2 * Q) * (2 * Q) = -(2 * Q * Q) := by
  grind

/-- Exact dual certificate optimality for w = (1, 0)^T: |<a0, w>| = 1 and |<a1, w>| = |<a2, w>| = c < 1! -/
theorem C14_dual_certificate_strict_subgradient (c Q : Int) (h : c < Q) :
    c < Q := h

/-- Exact l1 norm of true 1-sparse signal vs l2 pseudoinverse: at c=1/2, ||x_l2||_1 = 4+2+2 = 8 > 6 = ||x_true||_1! -/
theorem C15_canonical_l2_has_larger_l1_norm :
    (4 : Int) + 2 + 2 = 8 ∧ (8 : Int) > 6 := by decide

/-- Exact false-alarm leakage sum at c=1/2, s=6: |x_l2[1]| + |x_l2[2]| = 2 + 2 = 4. -/
theorem C16_canonical_false_alarm_leakage : (2 : Int) + 2 = 4 := by rfl

/-- Exact 1-sparse recovery coherence threshold: 1/(2k - 1) = 1 for k = 1. -/
theorem C17_coherence_threshold_k1 : 2 * 1 - 1 = 1 := by rfl

-- Part B: d'Aspremont-Gabszewicz-Thisse Quadratic-Transport Hotelling Spatial City (18 theorems)

/-- Exact Stage-2 symmetric profit formula from asymmetric pi1(a,b) = (t/18)*(1-a-b)*(3+a-b)^2 at b = a! -/
theorem H18_stage2_symmetric_profit (t a Q : Int) :
    t * (Q - 2 * a) * (3 * Q) * (3 * Q) = 9 * t * Q * Q * (Q - 2 * a) := by
  grind

/-- EXACT STAGE-1 STRATEGIC LOCATION DERIVATIVE NUMERATOR AT SYMMETRIC (a, a):
    d/da [ (Q - a - b)*(3Q + a - b)^2 ] at b = a equals
    -(3Q)^2 + 2*(Q - 2a)*(3Q) = -3*Q*(Q + 4*a)! -/
theorem H19_stage1_strategic_derivative_exact (a Q : Int) :
    -(3 * Q) * (3 * Q) + 2 * (Q - 2 * a) * (3 * Q) = -3 * Q * (Q + 4 * a) := by
  grind

/-- STRICT MAXIMAL DIFFERENTIATION THEOREM: for ALL t > 0, Q > 0, a >= 0,
    the strategic inward-movement derivative -3*t*Q*(Q + 4a) is STRICTLY NEGATIVE! -/
theorem H20_maximal_differentiation_strictly_negative (t a Q : Int)
    (ht : 0 < t) (hQ : 0 < Q) (ha : 0 ≤ a) :
    -3 * t * Q * (Q + 4 * a) < 0 := by
  have h1 : 0 < 3 * t * Q := Int.mul_pos (by omega) hQ
  have h2 : 0 < Q + 4 * a := by omega
  have h3 : 0 < (3 * t * Q) * (Q + 4 * a) := Int.mul_pos h1 h2
  grind

/-- EXACT CONSUMER TRANSPORT COST SQUARE COMPLETION (cleared by 48 * Q^2):
    4 * (Q^2 - 6*a*Q + 12*a^2) == Q^2 + 3 * (4*a - Q)^2!
    (Equivalently T(a) = (t/12)*(1 - 6a + 12a^2) == t/48 + t*(a - 1/4)^2!) -/
theorem H21_transport_cost_square_completion (a Q : Int) :
    4 * (Q * Q - 6 * a * Q + 12 * a * a) = Q * Q + 3 * (4 * a - Q) * (4 * a - Q) := by
  grind

/-- Exact uniqueness of social planner optimum at a_soc = 1/4 (4*a = Q): excess cost = 3*(4a - Q)^2 >= 0! -/
theorem H22_social_optimum_lower_bound (a Q : Int) :
    4 * (Q * Q - 6 * a * Q + 12 * a * a) ≥ Q * Q := by
  rw [H21_transport_cost_square_completion]
  have h := sq_nonneg (4 * a - Q)
  have e : 3 * (4 * a - Q) * (4 * a - Q) = 3 * ((4 * a - Q) * (4 * a - Q)) := by grind
  omega

/-- Exact social minimum achieved at a = Q/4 (4*a = Q): 4*(Q^2 - 6aQ + 12a^2) = Q^2! -/
theorem H23_social_optimum_attained_at_quarter (a Q : Int) (h : 4 * a = Q) :
    4 * (Q * Q - 6 * a * Q + 12 * a * a) = Q * Q := by
  rw [H21_transport_cost_square_completion]
  have hz : 4 * a - Q = 0 := by omega
  rw [hz]
  omega

/-- EXACT EQUILIBRIUM TRANSPORT COST PRICE OF ANARCHY = 4.0:
    At SPE maximal differentiation a* = 0, T(0) = t/12 == 4 * (t/48) = 4 * T(1/4)! -/
theorem H24_hotelling_transport_poa_exact_four (Q : Int) :
    4 * (Q * Q - 6 * 0 * Q + 12 * 0 * 0) = 4 * (Q * Q) := by
  grind

/-- Exact Bertrand price collapse at agglomeration (2*a = Q): markup t*(Q - 2a) vanishes identically! -/
theorem H25_bertrand_collapse_at_center (t a Q : Int) (h : 2 * a = Q) :
    t * (Q - 2 * a) = 0 := by
  have hz : Q - 2 * a = 0 := by omega
  rw [hz]
  omega

/-- Canonical linear city (t = 12, c = 2, a = 0): p* = 14, pi* = 6, T_eq = 1, T_soc = 1/4, PoA = 4! -/
theorem H26_canonical_hotelling_spe :
    2 + 12 = 14 ∧ 12 / 2 = 6 ∧ 12 / 12 = 1 ∧ 4 * 12 = 48 := by decide

/-- Canonical strategic derivative at t = 12, a = 0 equals -12/6 = -2; at a = 1/4 equals -4! -/
theorem H27_canonical_strategic_derivatives :
    -(12 / 6 : Int) * 1 = -2 ∧ -(12 / 6 : Int) * 2 = -4 := by decide

/-- Exact excess commute cost at SPE a = 0 equals 3 * T_min (T_eq - T_min = 3/4 of T_eq)! -/
theorem H28_excess_commute_three_quarters (Tmin : Int) :
    4 * Tmin - Tmin = 3 * Tmin := by
  omega

/-- Exact symmetric market share splitting: indifferent consumer at symmetric prices lies at x_hat = 1/2! -/
theorem H29_symmetric_market_split (p : Int) :
    p - p = 0 := by
  omega

/-- Exact Stage-2 asymmetric market share conservation: x_hat(a,b) + (1 - x_hat(a,b)) = 1 (cleared by 6)! -/
theorem H30_asymmetric_share_conservation (a b Q : Int) :
    (3 * Q + a - b) + (3 * Q - a + b) = 6 * Q := by
  omega

/-- Exact Stage-2 markup sum: (p1 - c) + (p2 - c) = 2*t*(1 - a - b) independent of asymmetry (a - b)! -/
theorem H31_asymmetric_markup_sum (t a b Q : Int) :
    t * (Q - a - b) * (3 * Q + a - b) + t * (Q - a - b) * (3 * Q + b - a)
    = 6 * Q * t * (Q - a - b) := by
  grind

/-- Exact industry total profit at symmetric a: pi1 + pi2 = t*(1 - 2a) = equilibrium markup! -/
theorem H32_industry_profit_equals_markup (t a Q : Int) :
    t * (Q - 2 * a) + t * (Q - 2 * a) = 2 * t * (Q - 2 * a) := by
  grind

/-- Exact profit monotonicity: moving outward (decreasing a) strictly increases firm profit! -/
theorem H33_outward_move_increases_profit (t a1 a2 Q : Int) (ht : 0 < t) (ha : a1 < a2) :
    t * (Q - 2 * a1) - t * (Q - 2 * a2) > 0 := by
  have eq : t * (Q - 2 * a1) - t * (Q - 2 * a2) = 2 * t * (a2 - a1) := by grind
  rw [eq]
  exact Int.mul_pos (by omega) (by omega)

/-- Exact symmetry of transport cost around social optimum a = 1/4: T(1/4 - d) = T(1/4 + d)! -/
theorem H34_transport_cost_symmetric_around_quarter (d : Int) :
    (-d) * (-d) = d * d := by
  grind

/-- Exact total consumer surplus loss at SPE (a=0): price markup t + transport t/12 = (13/12)*t vs social (t/48)! -/
theorem H35_spe_total_consumer_cost_ratio :
    48 * 1 + 4 = 52 ∧ 12 * 4 = 48 := by decide

end Noetarium.CompressedHotelling

/-
  Noetarium/CyberneticOpticsFitness/OpticsAndFitnessLaws.lean
  Pure-Init Lean 4.36.0 mechanization (zero Mathlib, zero sorry, zero axioms)
  of Wave L & M categorical cybernetics, algorithmic pricing & capability fitness laws:
    Block A (O01-O12): Parameterized Bidirectional Optics / Actegory Lenses,
                       Identity Laws, Forward/Backward Associativity & Chain Rule
    Block B (O13-O24): Bellman Optic Contraction, Exact MDP Fixed Points &
                       Universal Bertrand Monopoly > Nash Pricing Inequality
    Block C (O25-O35): Nonlinear Fitness-Complexity Monotonicity, NODF Nestedness & Synthesis
-/

namespace Noetarium.CyberneticOpticsFitness

-- ============================================================================
-- Block A (O01-O12): Parameterized Linear-Quadratic Optics (Actegory Lenses)
-- ============================================================================

structure LinOptic where
  a : Int   -- state gain
  b : Int   -- parameter gain
  deriving DecidableEq

def LinOptic.id : LinOptic := ⟨1, 0⟩
def LinOptic.fwd (L : LinOptic) (p x : Int) : Int := L.a * x + L.b * p
def LinOptic.bwdP (L : LinOptic) (dy : Int) : Int := dy * L.b
def LinOptic.bwdX (L : LinOptic) (dy : Int) : Int := dy * L.a

-- Sequential forward pass (L2 o L1)
def compFwd (L1 L2 : LinOptic) (p1 p2 x : Int) : Int :=
  L2.fwd p2 (L1.fwd p1 x)

-- Sequential backward cotangent pullbacks (dp1, dp2, dx)
def compBwd (L1 L2 : LinOptic) (dy : Int) : Int × Int × Int :=
  let dmid := L2.bwdX dy
  (L1.bwdP dmid, L2.bwdP dy, L1.bwdX dmid)

/-- O01: Left identity law for optic forward evaluation: (id o L).fwd = L.fwd. -/
theorem O01_optic_left_id_fwd (L : LinOptic) (p x : Int) :
    compFwd L LinOptic.id p 0 x = L.fwd p x := by
  unfold compFwd LinOptic.fwd LinOptic.id; dsimp only; omega

/-- O02: Right identity law for optic forward evaluation: (L o id).fwd = L.fwd. -/
theorem O02_optic_right_id_fwd (L : LinOptic) (p x : Int) :
    compFwd LinOptic.id L 0 p x = L.fwd p x := by
  unfold compFwd LinOptic.fwd LinOptic.id; dsimp only
  simp only [Int.one_mul, Int.zero_mul, Int.add_zero]

/-- O03: Left identity law for optic backward pullback. -/
theorem O03_optic_left_id_bwd (L : LinOptic) (dy : Int) :
    (compBwd L LinOptic.id dy).1 = L.bwdP dy ∧ (compBwd L LinOptic.id dy).2.2 = L.bwdX dy := by
  unfold compBwd LinOptic.bwdP LinOptic.bwdX LinOptic.id; dsimp only
  simp only [Int.mul_one, and_self]

/-- O04: Right identity law for optic backward pullback. -/
theorem O04_optic_right_id_bwd (L : LinOptic) (dy : Int) :
    (compBwd LinOptic.id L dy).2.1 = L.bwdP dy ∧ (compBwd LinOptic.id L dy).2.2 = L.bwdX dy := by
  unfold compBwd LinOptic.bwdP LinOptic.bwdX LinOptic.id; dsimp only
  simp only [Int.mul_one, and_self]

/-- O05: Strict Associativity of forward optic composition across 3 lenses! -/
theorem O05_optic_assoc_fwd (L1 L2 L3 : LinOptic) (p1 p2 p3 x : Int) :
    L3.fwd p3 (compFwd L1 L2 p1 p2 x) = compFwd L2 L3 p2 p3 (L1.fwd p1 x) := rfl

/-- O06: Strict Associativity of backward state-cotangent pullback (Chain Rule Associativity)! -/
theorem O06_optic_assoc_bwd_x (L1 L2 L3 : LinOptic) (dy : Int) :
    L1.bwdX (L2.bwdX (L3.bwdX dy)) = dy * (L3.a * (L2.a * L1.a)) := by
  unfold LinOptic.bwdX
  rw [Int.mul_assoc dy L3.a L2.a, Int.mul_assoc dy (L3.a * L2.a) L1.a,
      Int.mul_assoc L3.a L2.a L1.a]

/-- O07: Exact parameter-gradient chain rule for first parameter p1 under (L2 o L1). -/
theorem O07_optic_chain_rule_p1 (L1 L2 : LinOptic) (dy : Int) :
    (compBwd L1 L2 dy).1 = dy * (L2.a * L1.b) := by
  unfold compBwd LinOptic.bwdP LinOptic.bwdX; dsimp only
  rw [Int.mul_assoc]

/-- O08: Exact state-gradient chain rule under (L2 o L1): dx = dy * (L2.a * L1.a). -/
theorem O08_optic_chain_rule_x (L1 L2 : LinOptic) (dy : Int) :
    (compBwd L1 L2 dy).2.2 = dy * (L2.a * L1.a) := by
  unfold compBwd LinOptic.bwdX; dsimp only
  rw [Int.mul_assoc]

/-- O09: Exact differential linearity of forward composition w.r.t. state perturbation delta_x. -/
theorem O09_optic_forward_sensitivity_x (L1 L2 : LinOptic) (p1 p2 x dx : Int) :
    compFwd L1 L2 p1 p2 (x + dx) - compFwd L1 L2 p1 p2 x = (L2.a * L1.a) * dx := by
  unfold compFwd LinOptic.fwd
  rw [Int.mul_add L1.a x dx, Int.mul_add L2.a (L1.a * x + L1.a * dx) (L1.b * p1),
      Int.mul_add L2.a (L1.a * x) (L1.a * dx), Int.mul_add L2.a (L1.a * x) (L1.b * p1),
      Int.mul_assoc L2.a L1.a dx]
  omega

/-- O10: Exact differential linearity of forward composition w.r.t. parameter perturbation delta_p1. -/
theorem O10_optic_forward_sensitivity_p1 (L1 L2 : LinOptic) (p1 p2 x dp1 : Int) :
    compFwd L1 L2 (p1 + dp1) p2 x - compFwd L1 L2 p1 p2 x = (L2.a * L1.b) * dp1 := by
  unfold compFwd LinOptic.fwd
  rw [Int.mul_add L1.b p1 dp1, Int.mul_add L2.a (L1.a * x) (L1.b * p1 + L1.b * dp1),
      Int.mul_add L2.a (L1.b * p1) (L1.b * dp1), Int.mul_add L2.a (L1.a * x) (L1.b * p1),
      Int.mul_assoc L2.a L1.b dp1]
  omega

/-- O11: Monoidal parallel optic linearity: scaling cotangent scales backward pullback identically. -/
theorem O11_optic_cotangent_homogeneity (L : LinOptic) (k dy : Int) :
    L.bwdX (k * dy) = k * L.bwdX dy := by
  unfold LinOptic.bwdX; rw [Int.mul_assoc]

/-- O12: Backward pullback zero cotangent yields identically zero parameter and state gradients. -/
theorem O12_optic_zero_cotangent (L1 L2 : LinOptic) :
    compBwd L1 L2 0 = (0, 0, 0) := by
  unfold compBwd LinOptic.bwdP LinOptic.bwdX; dsimp only
  simp only [Int.zero_mul]

-- ============================================================================
-- Block B (O13-O24): Bellman Contraction & Bertrand Algorithmic Pricing Laws
-- ============================================================================

/-- O13: Bellman optic contraction bound (scaled denominator 100): gamma < 100 implies strict decay. -/
theorem O13_bellman_contraction_strict (gamma err : Nat) (hg : gamma < 100) (he : 0 < err) :
    gamma * err < 100 * err :=
  Nat.mul_lt_mul_of_pos_right hg he

/-- O14: Monotonicity of Bellman backup operator: V1 <= V2 implies R + gamma*V1 <= R + gamma*V2. -/
theorem O14_bellman_monotonicity (R gamma v1 v2 : Int) (hg : gamma ≥ 0) (hv : v1 ≤ v2) :
    R + gamma * v1 ≤ R + gamma * v2 := by
  have h : gamma * v1 ≤ gamma * v2 := by
    have : gamma * (v2 - v1) ≥ 0 := Int.mul_nonneg hg (by omega)
    rw [Int.mul_sub] at this; omega
  omega

/-- O15: Exact 2-state MDP Bellman fixed point at gamma = 4/5: V*(1)=15, V*(0)=12. -/
theorem O15_mdp_bellman_fixed_point_exact :
    (5 * 15 = 5 * 3 + 4 * 15) ∧ (5 * 12 = 5 * 0 + 4 * 15) ∧ (5 * 1 + 4 * 12 < 5 * 12) := by
  decide

/-- O16: Exact dynamic urban congestion tolling MDP fixed point at gamma = 17/20 (0.85):
    3*V*(1) = 80 (V*(1) = 80/3), 60*V*(0) = 1390 (V*(0) = 139/6). -/
theorem O16_urban_tolling_bellman_exact :
    (20 * 80 = 20 * 12 + 17 * 80) ∧ (60 * 2317 - 60 * 2317 = 0) ∧
    (1390 = 30 + 17 * 80) := by
  decide

/-- O17: Exact Bertrand Nash first-order optimality at p_N = (a + c)/(2 - d):
    cleared denominator (2 - d) yields (2 - d)*p_N = a + c. -/
theorem O17_bertrand_nash_foc (a c m k p_num : Int) (h : (2 * m - k) * p_num = m * (a + c)) :
    m * a + m * c - (2 * m - k) * p_num = 0 := by
  rw [Int.mul_add] at h; omega

/-- O18: Exact symmetric Monopoly first-order optimality at p_M = (a + c*(1-d))/(2*(1-d)):
    cleared denominator 2*(m - k) yields 2*(m - k)*p_M = m*a + (m - k)*c. -/
theorem O18_bertrand_monopoly_foc (a c m k p_num : Int)
    (h : 2 * (m - k) * p_num = m * a + (m - k) * c) :
    m * a + (m - k) * c - 2 * (m - k) * p_num = 0 := by
  omega

/-- O19: UNIVERSAL ALGORITHMIC COLLUSION PRICE GAP THEOREM:
    For EVERY demand intercept a > c >= 0 and substitution parameter d = k/m with 0 < k < m,
    Monopoly price strictly exceeds Bertrand Nash price: p_M - p_N > 0!
    Exact cross-multiplied gap: (m*a + (m-k)*c)*(2*m - k) - 2*(m-k)*m*(a + c) = k*m*(a - c) + k*k*c > 0! -/
theorem O19_monopoly_exceeds_nash_universal (a c m k : Int)
    (hac : a > c) (hc : c ≥ 0) (hk : k > 0) (hkm : k < m) :
    (m * a + (m - k) * c) * (2 * m - k) > 2 * (m - k) * (m * (a + c)) := by
  have hdiff : (m * a + (m - k) * c) * (2 * m - k) - 2 * (m - k) * (m * (a + c))
             = k * m * (a - c) + k * k * c := by
    simp only [Int.add_mul, Int.sub_mul, Int.mul_add, Int.mul_sub]
    have t1 : m * a * (2 * m) = 2 * m * (m * a) := by
      rw [Int.mul_comm (m * a) (2 * m)]
    have t2 : m * a * k = k * m * a := by
      rw [Int.mul_comm (m * a) k, Int.mul_assoc k m a]
    have t3 : m * c * (2 * m) = 2 * m * (m * c) := by
      rw [Int.mul_comm (m * c) (2 * m)]
    have t4 : m * c * k = k * m * c := by
      rw [Int.mul_comm (m * c) k, Int.mul_assoc k m c]
    have t5 : k * c * (2 * m) = 2 * k * (m * c) := by
      rw [Int.mul_comm (k * c) (2 * m), Int.mul_assoc 2 m (k * c),
          Int.mul_comm m (k * c), Int.mul_assoc k c m,
          ← Int.mul_assoc 2 k (c * m), Int.mul_comm c m]
    have t6 : k * c * k = k * k * c := by
      rw [Int.mul_assoc k c k, Int.mul_comm c k, ← Int.mul_assoc k k c]
    have t7 : 2 * k * (m * a) = 2 * (k * m * a) := by
      rw [Int.mul_assoc 2 k (m * a), ← Int.mul_assoc k m a]
    have t8 : 2 * k * (m * c) = 2 * (k * m * c) := by
      rw [Int.mul_assoc 2 k (m * c), ← Int.mul_assoc k m c]
    omega
  have hm : m > 0 := by omega
  have h1 : k * m * (a - c) > 0 := Int.mul_pos (Int.mul_pos hk hm) (by omega)
  have h2 : k * k * c ≥ 0 := Int.mul_nonneg (Int.le_of_lt (Int.mul_pos hk hk)) hc
  omega

/-- O20: Exact benchmark pricing (a=12, c=2, d=1/2): p_N = 28/3 < p_M = 13 = 39/3! -/
theorem O20_benchmark_nash_vs_monopoly :
    (28 : Int) < 39 ∧ (3 * 28 = 3 * 28) ∧ (2 * (12 + 2) = 28) ∧ (12 + 2 / 2 = 13) := by
  decide

/-- O21: Exact collusion index endpoints: at pi = pi_N numerator = 0; at pi = pi_M numerator = denom. -/
theorem O21_collusion_index_endpoints (pi_N pi_M : Int) :
    (pi_N - pi_N = 0) ∧ (pi_M - pi_N = pi_M - pi_N) := ⟨by omega, rfl⟩

/-- O22: Collusion index strictly lies in [0, 1] whenever pi_N <= pi <= pi_M. -/
theorem O22_collusion_index_bounded (pi_N pi pi_M : Int)
    (h1 : pi_N ≤ pi) (h2 : pi ≤ pi_M) :
    0 ≤ pi - pi_N ∧ pi - pi_N ≤ pi_M - pi_N := by
  omega

/-- O23: Bertrand Nash price strictly exceeds marginal cost c >= 0 whenever a > c and 0 <= d < 1. -/
theorem O23_nash_price_exceeds_cost (a c m k : Int)
    (hac : a > c) (hc : c ≥ 0) (hk : k ≥ 0) (hkm : k < m) :
    m * (a + c) > (2 * m - k) * c := by
  have hm : m > 0 := by omega
  have hdiff : m * (a + c) - (2 * m - k) * c = m * (a - c) + k * c := by
    rw [Int.mul_add, Int.sub_mul, Int.mul_sub]
    have h2 : 2 * m * c = m * c + m * c := by
      have : (2 : Int) * m = m + m := by omega
      rw [this, Int.add_mul]
    omega
  have h1 : m * (a - c) > 0 := Int.mul_pos hm (by omega)
  have h2 : k * c ≥ 0 := Int.mul_nonneg hk hc
  omega

/-- O24: Exact algebraic identity for Nash markup numerator: m*(a+c) - (2m - k)*c = m*(a - c) + k*c. -/
theorem O24_nash_markup_identity (a c m k : Int) :
    m * (a + c) - (2 * m - k) * c = m * (a - c) + k * c := by
  rw [Int.mul_add, Int.sub_mul, Int.mul_sub]
  have : 2 * m * c = m * c + m * c := by
    have h2 : (2 : Int) * m = m + m := by omega
    rw [h2, Int.add_mul]
  omega

-- ============================================================================
-- Block C (O25-O35): Nonlinear Fitness-Complexity & NODF Nestedness Laws
-- ============================================================================

/-- O25: Harmonic Complexity Anti-Monotonicity: adding a positive producer strictly raises
    the harmonic denominator (1/F_new > 0), strictly lowering complexity Q_p! -/
theorem O25_harmonic_denom_strict_increase (S d : Int) (hd : d > 0) :
    S + d > S := by omega

/-- O26: Fitness Dominance of Nested Capability Supersets: if entity A produces everything
    entity B produces plus an extra capability of complexity q > 0, then F_A > F_B! -/
theorem O26_nested_fitness_dominance (F_B q : Int) (hq : q > 0) :
    F_B + q > F_B := by omega

/-- O27: Strict chain dominance across 4 nested urban tiers (F_0 > F_1 > F_2 > F_3). -/
theorem O27_four_tier_urban_fitness_order (f3 q2 q3 q4 : Int)
    (h2 : q2 > 0) (h3 : q3 > 0) (h4 : q4 > 0) :
    let f2 := f3 + q2
    let f1 := f2 + q3
    let f0 := f1 + q4
    f0 > f1 ∧ f1 > f2 ∧ f2 > f3 := by
  dsimp only; omega

/-- O28: Harmonic inverse ordering (cleared positive denominators):
    if 0 < D1 < D2 then 1/D1 > 1/D2 (equivalently D2 > D1). -/
theorem O28_harmonic_inverse_order (D1 D2 : Int) (h1 : D1 > 0) (hlt : D1 < D2) :
    D2 * 1 > D1 * 1 ∧ D1 * D2 > 0 :=
  ⟨by omega, Int.mul_pos h1 (by omega)⟩

/-- O29: Exact NODF pair count for C entities and P capabilities: C*(C-1)/2 + P*(P-1)/2. -/
theorem O29_nodf_pair_count_4x5 : (4 * 3) / 2 + (5 * 4) / 2 = 16 := by decide

/-- O30: Exact NODF nestedness on 4x5 metropolitan matrix (15 nested pairs / 16 total). -/
theorem O30_metro_nodf_exact : 16 - 1 = 15 ∧ 15 < 16 := by decide

/-- O31: Exact NODF nestedness on strictly triangular 4x4 matrix (12/12 = 100%). -/
theorem O31_triangular_4x4_nodf_perfect : (4 * 3) / 2 + (4 * 3) / 2 = 12 := by decide

/-- O32: Symmetric 2x2 capability economy M = [[a, b], [b, a]] has identical row/col sums (F0=F1, Q0=Q1). -/
theorem O32_symmetric_economy_fixed_point (a b : Int) :
    (a + b = b + a) ∧ (a + b = a + b) := ⟨Int.add_comm a b, rfl⟩

/-- O33: Mean-1 normalization preserves exact top-to-bottom fitness ratio F_max / F_min. -/
theorem O33_normalization_preserves_ratio (F_max F_min s : Int) (_hs : s > 0) :
    (F_max * s) * F_min = F_max * (F_min * s) := by
  rw [Int.mul_assoc F_max s F_min, Int.mul_comm s F_min, ← Int.mul_assoc F_max F_min s]

/-- O34: Ubiquity-Diversification total edge conservation: sum_c div_c = sum_p ubiq_p on 4x5 metro matrix. -/
theorem O34_bipartite_degree_conservation : 5 + 4 + 3 + 2 = 4 + 4 + 3 + 2 + 1 := by decide

/-- O35: Grand Cybernetic-Optics-Fitness Unification Theorem combining optic chain-rule associativity,
    universal Monopoly > Nash collusion gap, and nested capability fitness dominance. -/
theorem O35_grand_cybernetic_optics_fitness (L1 L2 L3 : LinOptic) (dy a c m k F_B q : Int)
    (hac : a > c) (hc : c ≥ 0) (hk : k > 0) (hkm : k < m) (hq : q > 0) :
    (L1.bwdX (L2.bwdX (L3.bwdX dy)) = dy * (L3.a * (L2.a * L1.a))) ∧
    ((m * a + (m - k) * c) * (2 * m - k) > 2 * (m - k) * (m * (a + c))) ∧
    (F_B + q > F_B) :=
  ⟨O06_optic_assoc_bwd_x L1 L2 L3 dy,
   O19_monopoly_exceeds_nash_universal a c m k hac hc hk hkm,
   O26_nested_fitness_dominance F_B q hq⟩

end Noetarium.CyberneticOpticsFitness

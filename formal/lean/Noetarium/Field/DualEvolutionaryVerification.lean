import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Analysis.SpecificLimits.Basic
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Matrix.Basic
import Mathlib.Data.Matrix.Mul
import Mathlib.Data.Rat.Defs
import Mathlib.Analysis.Real.Sqrt
import Mathlib.LinearAlgebra.Matrix.Determinant.Basic
import Mathlib.LinearAlgebra.Matrix.Notation
import Mathlib.LinearAlgebra.Matrix.Trace
import Mathlib.Order.FixedPoints
import Mathlib.Tactic

/-!
# Noetarium.Field.DualEvolutionaryVerification

Faithful (`F2`) algebraic, dynamical, order-theoretic, and graph-theoretic formalization
of **Dual and Dueling Evolutionary Verification: Co-Evolving Typed Grammars Under
Dynamical Viability** (Wave 4 Paper P09; ADR 0236):

1. **Retiring Universal Eigen Error-Threshold Under Back-Mutation:**
   Over the concrete 2-type quasispecies simplex map with master fitness `a > 1`, copying
   error rate `q ∈ (0, 1]`, and back-mutation rate `b ∈ [0, 1]`:
   - proves the exact `b = 0` error catastrophe (`zero_back_mutation_eigen_threshold`,
     `zero_back_mutation_extinction_decay`), where a positive fixed point exists iff
     `a * (1 - q) > 1` (`q < 1 - 1 / a`) and every trajectory decays to `0` at or above
     the threshold;
   - proves that any positive back-mutation `b > 0` eliminates extinction as a fixed point,
     yields a unique strictly positive stationary master fraction
     `p* ≥ b / (a * q + b) > 0` for ALL `q ∈ (0, 1]` (`back_mutation_prevents_eigen_extinction`),
     and enforces a strict positive orbital floor for all `q ∈ (0, 1)`
     (`back_mutation_orbit_lower_bound`).

2. **Switched-Instability Negative Control (`ρ(A) = ρ(B) = 1/2`, `λ_max(B A) > 17/4`):**
   Constructs the exact rational `2 × 2` matrices `A = [[1/2, 2], [0, 1/2]]` and
   `B = Aᵀ = [[1/2, 0], [2, 1/2]]`:
   - proves exact closed-form powers `A^n` and `B^n` with both eigenvalues equal to `1/2`
     and convergence `A^n → 0`, `B^n → 0` individually (`switchedA_pow_exact`,
     `switchedB_pow_exact`, `switched_individual_decay_to_zero`);
   - proves `B * A = [[1/4, 1], [1, 17/4]]` has trace `9/2 > 17/4`, Rayleigh quotient
     `17/4` on `e₁`, exact largest real eigenvalue `λ_max = (9 + 4√5)/4 > 17/4`
     (`switched_product_exact_and_trace`, `switched_product_max_eigenvalue_gt_17_4`),
     and exact exponential blowup `((B * A)^n * v) 1 ≥ (17/4)^n * v 1 ≥ 4^n * v 1`
     along the nonnegative cone (`switched_instability_blowup`).

3. **Imperfect-Information Safety Game Viability Kernel (`W_inf = gfp Φ`):**
   Over arbitrary state, instrument, observation, and action spaces:
   - constructs the monotone belief-set controllable predecessor `safetyPre`
     (`safetyPre_monotone`), proves Knaster--Tarski existence and fixed-point invariance
     of `W_inf = gfp Φ` (`safety_kernel_invariant`), proves maximality over all post-fixed
     viability families (`safety_kernel_greatest`), proves downward closure in nonempty
     beliefs (`safety_kernel_downward_closed`), and extracts a certified belief-feedback
     strategy guaranteeing safety and action legality for all finite horizons against all
     adversarial observations and disturbances (`safety_kernel_infinite_soundness`).

4. **Cycle-Mean Replenishment `r_*`, Simple-Path Burst Reserve `C_*`, and Shortcut Validity Failure:**
   Over finite weighted directed control-transition graphs with capped reserve recursion
   `R' = min C (R + w(e))` (equivalently debt `z' = max 0 (z - w(e))`):
   - proves the exact suffix-drain unrolling identity (`debt_eq_max_suffix_drain`);
   - proves that infinite viability under any finite reserve cap `C ≥ 0` requires every
     reachable directed cycle to have nonnegative total and mean weight
     (`cycle_mean_nonneg_necessary`);
   - proves via cycle stripping that if every directed cycle has nonnegative weight and
     `C_*` bounds the drain of every simple directed path, then initial reserve `C_*`
     suffices for arbitrary finite horizons (`burst_reserve_suffices`), alongside the
     compact local potential certificate theorem (`potential_certificate_suffices`);
   - constructs the exact 3-node control graph (`0→1→2→0` with costs `(1, 1, 0)` plus
     free self-loop `0→0` at `r = 2/3`), proving infinite viability at `C_* = 2/3` and
     burst failure at `C = 1/3` (`base_graph_viability_and_sharp_burst`), and proves that
     inserting the locally appealing reset shortcut `1→0` creates a negative-weight 2-cycle
     that drains EVERY finite reserve `C ≥ 0` to failure (`shortcut_creates_negative_cycle_failure`).

5. **1D Gain-Split Unit Calibration:**
   Proves that robust one-step invariance on `[-1, 1]` under disturbance `|w| ≤ 1/10` is
   impossible with a single gain on `[0, 2]` (`unsplit_gain_infeasible`) and uniformly
   achievable with contraction factor `3/5` after splitting into `[0, 1]` and `[1, 2]`
   (`split_gain_uniformly_safe`).
-/

namespace Noetarium.Field.DualEvolutionaryVerification

open scoped BigOperators
open Matrix Filter

/-! ## 1. Retiring Universal Eigen Error-Threshold Under Back-Mutation -/

/-- One-generation master fraction map for the 2-type linear quasispecies model with
    master fitness `a`, background fitness `1`, forward mutation probability `q`, and
    back-mutation probability `b`:
    `F(p) = (a (1 - q) p + b (1 - p)) / (a p + (1 - p))`. -/
noncomputable def quasispeciesNext (a q b p : ℝ) : ℝ :=
  (a * (1 - q) * p + b * (1 - p)) / (a * p + (1 - p))

/-- Helper: the mean fitness denominator `a p + (1 - p)` is strictly positive when `a > 1`
    and `0 ≤ p ≤ 1`. -/
private lemma quasispecies_denom_pos {a p : ℝ} (ha : 1 < a) (hp0 : 0 ≤ p) :
    0 < a * p + (1 - p) := by
  nlinarith

/-- Helper: `quasispeciesNext` preserves `[0, 1]` when `a > 1`, `q ∈ [0, 1]`, `b ∈ [0, 1]`. -/
private lemma quasispeciesNext_mem_Icc {a q b p : ℝ} (ha : 1 < a)
    (hq0 : 0 ≤ q) (hq1 : q ≤ 1) (hb0 : 0 ≤ b) (hb1 : b ≤ 1)
    (hp0 : 0 ≤ p) (hp1 : p ≤ 1) :
    0 ≤ quasispeciesNext a q b p ∧ quasispeciesNext a q b p ≤ 1 := by
  have hden : 0 < a * p + (1 - p) := quasispecies_denom_pos ha hp0
  unfold quasispeciesNext
  constructor
  · apply div_nonneg
    · have h1 : 0 ≤ a * (1 - q) * p := mul_nonneg (mul_nonneg (by linarith) (by linarith)) hp0
      have h2 : 0 ≤ b * (1 - p) := mul_nonneg hb0 (by linarith)
      linarith
    · exact le_of_lt hden
  · rw [div_le_one hden]
    have h1 : a * (1 - q) * p ≤ a * p := by
      have : 0 ≤ a * q * p := mul_nonneg (mul_nonneg (by linarith) hq0) hp0
      linarith
    have h2 : b * (1 - p) ≤ 1 - p := by
      have : 0 ≤ (1 - b) * (1 - p) := mul_nonneg (by linarith) (by linarith)
      linarith
    linarith

/-- **Zero Back-Mutation Eigen Error Threshold (`b = 0`):**
    When back-mutation vanishes (`b = 0`), a strictly positive fixed point `p ∈ (0, 1]`
    exists if and only if `a * (1 - q) > 1` (equivalently `q < 1 - 1 / a`), in which case
    it is unique and equals `(a * (1 - q) - 1) / (a - 1)`. At or above the error threshold
    (`a * (1 - q) ≤ 1`), `p = 0` is the unique fixed point in `[0, 1]` and every strictly
    positive master fraction strictly decreases in one step. -/
theorem zero_back_mutation_eigen_threshold {a q : ℝ} (ha : 1 < a)
    (hq0 : 0 ≤ q) (_hq1 : q ≤ 1) :
    ((∃ p : ℝ, 0 < p ∧ p ≤ 1 ∧ quasispeciesNext a q 0 p = p) ↔ 1 < a * (1 - q)) ∧
    (a * (1 - q) ≤ 1 →
      (∀ p : ℝ, 0 < p → p ≤ 1 → quasispeciesNext a q 0 p < p) ∧
      (∀ p : ℝ, 0 ≤ p → p ≤ 1 → quasispeciesNext a q 0 p = p → p = 0)) := by
  constructor
  · constructor
    · rintro ⟨p, hp0, _, hfix⟩
      have hden : 0 < a * p + (1 - p) := quasispecies_denom_pos ha (le_of_lt hp0)
      unfold quasispeciesNext at hfix
      rw [div_eq_iff (ne_of_gt hden)] at hfix
      have hsq : 0 < (a - 1) * p ^ 2 := mul_pos (by linarith) (sq_pos_of_pos hp0)
      nlinarith
    · intro hgt
      refine ⟨(a * (1 - q) - 1) / (a - 1), ?_, ?_, ?_⟩
      · exact div_pos (by linarith) (by linarith)
      · rw [div_le_one (by linarith)]
        nlinarith
      · set pStar := (a * (1 - q) - 1) / (a - 1) with hpStar
        have hpPos : 0 < pStar := div_pos (by linarith) (by linarith)
        have hden : 0 < a * pStar + (1 - pStar) := quasispecies_denom_pos ha (le_of_lt hpPos)
        unfold quasispeciesNext
        rw [div_eq_iff (ne_of_gt hden)]
        have ha1 : a - 1 ≠ 0 := by linarith
        rw [hpStar]
        field_simp [ha1]
        ring
  · intro hle
    constructor
    · intro p hp0 _
      have hden : 0 < a * p + (1 - p) := quasispecies_denom_pos ha (le_of_lt hp0)
      unfold quasispeciesNext
      rw [div_lt_iff₀ hden]
      have hsq : 0 < (a - 1) * p ^ 2 := mul_pos (by linarith) (sq_pos_of_pos hp0)
      nlinarith
    · intro p hp0 _ hfix
      by_contra hne
      have hpPos : 0 < p := lt_of_le_of_ne hp0 (Ne.symm hne)
      have hden : 0 < a * p + (1 - p) := quasispecies_denom_pos ha hp0
      unfold quasispeciesNext at hfix
      rw [div_eq_iff (ne_of_gt hden)] at hfix
      have hsq : 0 < (a - 1) * p ^ 2 := mul_pos (by linarith) (sq_pos_of_pos hpPos)
      nlinarith

/-- **Zero Back-Mutation Extinction Decay (`b = 0`):**
    Under `b = 0` and `a * (1 - q) ≤ 1`, the `n`-th iterate of `quasispeciesNext a q 0`
    starting from any `p₀ ∈ [0, 1]` satisfies both the geometric bound
    `pₙ ≤ (a * (1 - q))^n * p₀` (exponential extinction whenever `a * (1 - q) < 1`) and
    the exact algebraic `1 / n` extinction law `pₙ = p₀ / (1 + n * (a - 1) * p₀)` at the
    critical error threshold `a * (1 - q) = 1`. -/
theorem zero_back_mutation_extinction_decay {a q p0 : ℝ} (ha : 1 < a)
    (hq0 : 0 ≤ q) (hq1 : q ≤ 1) (hp0 : 0 ≤ p0) (hp1 : p0 ≤ 1) :
    (∀ n : ℕ, (quasispeciesNext a q 0)^[n] p0 ≤ (a * (1 - q)) ^ n * p0) ∧
    (a * (1 - q) = 1 → ∀ n : ℕ,
      (quasispeciesNext a q 0)^[n] p0 = p0 / (1 + (n : ℝ) * (a - 1) * p0)) := by
  have hmem : ∀ n : ℕ, 0 ≤ (quasispeciesNext a q 0)^[n] p0 ∧ (quasispeciesNext a q 0)^[n] p0 ≤ 1 := by
    intro n
    induction n with
    | zero => exact ⟨hp0, hp1⟩
    | succ n ih =>
      rw [Function.iterate_succ_apply']
      exact quasispeciesNext_mem_Icc ha hq0 hq1 (le_refl 0) (by norm_num) ih.1 ih.2
  constructor
  · intro n
    induction n with
    | zero => simp
    | succ n ih =>
      rw [Function.iterate_succ_apply', pow_succ']
      set pn := (quasispeciesNext a q 0)^[n] p0
      have hpn0 : 0 ≤ pn := (hmem n).1
      have hden1 : 1 ≤ a * pn + (1 - pn) := by nlinarith
      have hdenPos : 0 < a * pn + (1 - pn) := lt_of_lt_of_le zero_lt_one hden1
      have hstep : quasispeciesNext a q 0 pn ≤ a * (1 - q) * pn := by
        unfold quasispeciesNext
        rw [div_le_iff₀ hdenPos]
        have hnum : 0 ≤ a * (1 - q) * pn := by nlinarith
        nlinarith
      have haqNonneg : 0 ≤ a * (1 - q) := by nlinarith
      calc
        quasispeciesNext a q 0 pn ≤ a * (1 - q) * pn := hstep
        _ ≤ a * (1 - q) * ((a * (1 - q)) ^ n * p0) := mul_le_mul_of_nonneg_left ih haqNonneg
        _ = (a * (1 - q)) * (a * (1 - q)) ^ n * p0 := by ring
  · intro hcrit n
    induction n with
    | zero => simp
    | succ n ih =>
      rw [Function.iterate_succ_apply', ih]
      unfold quasispeciesNext
      set D1 : ℝ := 1 + (n : ℝ) * (a - 1) * p0
      set D2 : ℝ := 1 + ((n + 1 : ℕ) : ℝ) * (a - 1) * p0
      have hD1 : 0 < D1 := by
        have : 0 ≤ (n : ℝ) * (a - 1) * p0 := mul_nonneg (mul_nonneg (Nat.cast_nonneg n) (by linarith)) hp0
        linarith
      have hD1ne : D1 ≠ 0 := ne_of_gt hD1
      have hnum : a * (1 - q) * (p0 / D1) + 0 * (1 - p0 / D1) = p0 / D1 := by
        rw [hcrit]; ring
      have hdenEq : a * (p0 / D1) + (1 - p0 / D1) = D2 / D1 := by
        simp only [D1, D2]
        push_cast
        field_simp [hD1ne]
        ring
      rw [hnum, hdenEq, div_div_div_cancel_right₀ hD1ne]

/-- **Retiring Universal Eigen Error-Threshold Under Back-Mutation (`b > 0`):**
    For EVERY master fitness `a > 1`, EVERY mutation rate `q ∈ (0, 1]` (including complete
    copying failure `q = 1`), and EVERY positive back-mutation rate `b ∈ (0, 1]`:
    1. Extinction `p = 0` is never a fixed point (`F(0) = b > 0`).
    2. There exists a unique stationary master fraction `p* ∈ (0, 1)`.
    3. This stationary master fraction satisfies the uniform strictly positive floor
       `p* ≥ b / (a * q + b) > 0`. -/
theorem back_mutation_prevents_eigen_extinction {a q b : ℝ} (ha : 1 < a)
    (hq0 : 0 < q) (_hq1 : q ≤ 1) (hb0 : 0 < b) (_hb1 : b ≤ 1) :
    quasispeciesNext a q b 0 = b ∧
    0 < quasispeciesNext a q b 0 ∧
    ∃! pStar : ℝ, 0 ≤ pStar ∧ pStar ≤ 1 ∧ quasispeciesNext a q b pStar = pStar ∧
      b / (a * q + b) ≤ pStar ∧ 0 < pStar ∧ pStar < 1 := by
  have hF0 : quasispeciesNext a q b 0 = b := by
    unfold quasispeciesNext
    ring
  refine ⟨hF0, by linarith, ?_⟩
  -- Explicit quadratic root of (a - 1) p^2 + c p - b = 0 where c = 1 + b - a (1 - q)
  set c : ℝ := 1 + b - a * (1 - q) with hc
  set D : ℝ := c ^ 2 + 4 * (a - 1) * b with hD
  have hDpos : 0 < D := by
    rw [hD]
    have h1 : 0 ≤ c ^ 2 := sq_nonneg c
    have h2 : 0 < 4 * (a - 1) * b := by nlinarith
    linarith
  have hsqrtD : Real.sqrt D ^ 2 = D := Real.sq_sqrt (le_of_lt hDpos)
  set pStar : ℝ := (-c + Real.sqrt D) / (2 * (a - 1)) with hpStar
  have h2a : 0 < 2 * (a - 1) := by linarith
  have hquad : (a - 1) * pStar ^ 2 + c * pStar - b = 0 := by
    rw [hpStar]
    have h2ane : 2 * (a - 1) ≠ 0 := ne_of_gt h2a
    field_simp [h2ane]
    nlinarith [hsqrtD, hD]
  have hpPos : 0 < pStar := by
    rw [hpStar]
    apply div_pos _ h2a
    have hlt : c < Real.sqrt D := by
      by_cases hc0 : c ≤ 0
      · exact lt_of_le_of_lt hc0 (Real.sqrt_pos.mpr hDpos)
      · push Not at hc0
        have hsq : c ^ 2 < D := by rw [hD]; nlinarith
        have hlt2 : Real.sqrt (c ^ 2) < Real.sqrt D := Real.sqrt_lt_sqrt (sq_nonneg c) hsq
        rwa [Real.sqrt_sq (le_of_lt hc0)] at hlt2
    linarith
  have hpLt1 : pStar < 1 := by
    rw [hpStar, div_lt_one h2a]
    have hlin : 0 < 2 * (a - 1) + c := by rw [hc]; nlinarith
    have hsq : D < (2 * (a - 1) + c) ^ 2 := by
      have hdiff : (2 * (a - 1) + c) ^ 2 - D = 4 * (a - 1) * (a * q) := by
        rw [hD, hc]; ring
      have hpos : 0 < 4 * (a - 1) * (a * q) :=
        mul_pos (mul_pos (by norm_num) (by linarith)) (mul_pos (by linarith) hq0)
      linarith
    have hlt2 : Real.sqrt D < Real.sqrt ((2 * (a - 1) + c) ^ 2) :=
      Real.sqrt_lt_sqrt (le_of_lt hDpos) hsq
    rw [Real.sqrt_sq (le_of_lt hlin)] at hlt2
    linarith
  have hfix : quasispeciesNext a q b pStar = pStar := by
    have hden : 0 < a * pStar + (1 - pStar) := quasispecies_denom_pos ha (le_of_lt hpPos)
    unfold quasispeciesNext
    rw [div_eq_iff (ne_of_gt hden)]
    linarith [hquad, hc]
  have hfloor : b / (a * q + b) ≤ pStar := by
    have haqb : 0 < a * q + b := by nlinarith
    rw [div_le_iff₀ haqb]
    -- Since pStar < 1 and a > 1, (a - 1) * pStar^2 <= (a - 1) * pStar
    have h1 : (a - 1) * pStar ^ 2 ≤ (a - 1) * pStar := by
      nlinarith [mul_pos (by linarith : 0 < a - 1) hpPos]
    -- b = (a - 1) pStar^2 + (1 + b - a + a q) pStar <= (a q + b) pStar
    nlinarith [hquad, hc, h1]
  refine ⟨pStar, ⟨le_of_lt hpPos, le_of_lt hpLt1, hfix, hfloor, hpPos, hpLt1⟩, ?_⟩
  rintro p ⟨hp0, hp1, hfixP, _, _, _⟩
  have hdenP : 0 < a * p + (1 - p) := quasispecies_denom_pos ha hp0
  unfold quasispeciesNext at hfixP
  rw [div_eq_iff (ne_of_gt hdenP)] at hfixP
  have hquadP : (a - 1) * p ^ 2 + c * p - b = 0 := by linarith [hc]
  -- Two roots of (a-1) X^2 + c X - b = 0 have product -b/(a-1) < 0, so unique nonnegative root
  have hdiff : (p - pStar) * ((a - 1) * (p + pStar) + c) = 0 := by
    nlinarith [hquad, hquadP]
  rcases mul_eq_zero.mp hdiff with h0 | hsum
  · linarith
  · exfalso
    -- If (a-1)*(p + pStar) + c = 0, then p * pStar = -b / (a - 1) < 0, contradicting p >= 0, pStar > 0
    have hprod : (a - 1) * (p * pStar) = -b := by nlinarith [hquad, hsum]
    have hnn : 0 ≤ (a - 1) * (p * pStar) := by positivity
    linarith

/-- **Strict Orbital Lower Bound Under Back-Mutation:**
    Whenever `q ∈ (0, 1)` and `b ∈ (0, 1]`, EVERY iterate `n ≥ 1` starting from ANY
    initial master fraction `p₀ ∈ [0, 1]` stays bounded below by `min (a * (1 - q)) b / a > 0`. -/
theorem back_mutation_orbit_lower_bound {a q b p0 : ℝ} (ha : 1 < a)
    (hq0 : 0 < q) (hq1 : q < 1) (hb0 : 0 < b) (hb1 : b ≤ 1)
    (hp0 : 0 ≤ p0) (hp1 : p0 ≤ 1) :
    ∀ n : ℕ, 1 ≤ n → min (a * (1 - q)) b / a ≤ (quasispeciesNext a q b)^[n] p0 := by
  have hmem : ∀ m : ℕ, 0 ≤ (quasispeciesNext a q b)^[m] p0 ∧ (quasispeciesNext a q b)^[m] p0 ≤ 1 := by
    intro m
    induction m with
    | zero => exact ⟨hp0, hp1⟩
    | succ m ih =>
      rw [Function.iterate_succ_apply']
      exact quasispeciesNext_mem_Icc ha (le_of_lt hq0) (le_of_lt hq1) (le_of_lt hb0) hb1 ih.1 ih.2
  intro n hn
  obtain ⟨m, rfl⟩ := Nat.exists_eq_succ_of_ne_zero (Nat.one_le_iff_ne_zero.mp hn)
  rw [Function.iterate_succ_apply']
  set pm := (quasispeciesNext a q b)^[m] p0
  have hpm0 : 0 ≤ pm := (hmem m).1
  have hpm1 : pm ≤ 1 := (hmem m).2
  have hdenPos : 0 < a * pm + (1 - pm) := quasispecies_denom_pos ha hpm0
  have hdenLe : a * pm + (1 - pm) ≤ a := by nlinarith
  have hnumGe : min (a * (1 - q)) b ≤ a * (1 - q) * pm + b * (1 - pm) := by
    have h1 : min (a * (1 - q)) b * pm ≤ a * (1 - q) * pm :=
      mul_le_mul_of_nonneg_right (min_le_left _ _) hpm0
    have h2 : min (a * (1 - q)) b * (1 - pm) ≤ b * (1 - pm) :=
      mul_le_mul_of_nonneg_right (min_le_right _ _) (by linarith)
    linarith
  have hminPos : 0 ≤ min (a * (1 - q)) b := le_min (by nlinarith) (le_of_lt hb0)
  unfold quasispeciesNext
  calc
    min (a * (1 - q)) b / a
        ≤ min (a * (1 - q)) b / (a * pm + (1 - pm)) :=
          div_le_div_of_nonneg_left hminPos hdenPos hdenLe
    _ ≤ (a * (1 - q) * pm + b * (1 - pm)) / (a * pm + (1 - pm)) :=
          div_le_div_of_nonneg_right hnumGe (le_of_lt hdenPos)

/-! ## 2. Switched-Instability Negative Control (`ρ(A) = ρ(B) = 1/2`, `λ_max(B A) > 17/4`) -/

/-- Rational switched mode `A = [[1/2, 2], [0, 1/2]]` with both eigenvalues equal to `1/2`. -/
def switchedA : Matrix (Fin 2) (Fin 2) ℚ :=
  !![1 / 2, 2; 0, 1 / 2]

/-- Rational switched mode `B = Aᵀ = [[1/2, 0], [2, 1/2]]` with both eigenvalues equal to `1/2`. -/
def switchedB : Matrix (Fin 2) (Fin 2) ℚ :=
  !![1 / 2, 0; 2, 1 / 2]

/-- **Exact Power Formula for `A`:**
    `A^n = [[(1/2)^n, 4 n (1/2)^n], [0, (1/2)^n]]` for every `n : ℕ`. -/
theorem switchedA_pow_exact (n : ℕ) :
    switchedA ^ n = !![((1 : ℚ) / 2) ^ n, 4 * (n : ℚ) * ((1 : ℚ) / 2) ^ n;
                       0, ((1 : ℚ) / 2) ^ n] := by
  induction n with
  | zero =>
    ext i j
    fin_cases i <;> fin_cases j <;> simp
  | succ n ih =>
    rw [pow_succ, ih]
    ext i j
    fin_cases i <;> fin_cases j <;>
      simp [switchedA, Matrix.mul_apply, Fin.sum_univ_two, pow_succ]
    ring

/-- **Exact Power Formula for `B`:**
    `B^n = [[(1/2)^n, 0], [4 n (1/2)^n, (1/2)^n]]` for every `n : ℕ`. -/
theorem switchedB_pow_exact (n : ℕ) :
    switchedB ^ n = !![((1 : ℚ) / 2) ^ n, 0;
                       4 * (n : ℚ) * ((1 : ℚ) / 2) ^ n, ((1 : ℚ) / 2) ^ n] := by
  induction n with
  | zero =>
    ext i j
    fin_cases i <;> fin_cases j <;> simp
  | succ n ih =>
    rw [pow_succ, ih]
    ext i j
    fin_cases i <;> fin_cases j <;>
      simp [switchedB, Matrix.mul_apply, Fin.sum_univ_two, pow_succ]
    ring

/-- **Individual Asymptotic Stability (`A^n → 0` and `B^n → 0`):**
    Both `A` and `B` have characteristic roots equal to `1/2 < 1`, and every entry of
    `A^n` and `B^n` (cast to `ℝ`) converges to `0` as `n → ∞`. -/
theorem switched_individual_decay_to_zero :
    (∀ μ : ℚ, Matrix.det (μ • (1 : Matrix (Fin 2) (Fin 2) ℚ) - switchedA) = (μ - 1 / 2) ^ 2) ∧
    (∀ μ : ℚ, Matrix.det (μ • (1 : Matrix (Fin 2) (Fin 2) ℚ) - switchedB) = (μ - 1 / 2) ^ 2) ∧
    (∀ i j : Fin 2, Tendsto (fun n : ℕ => ((switchedA ^ n) i j : ℝ)) atTop (nhds 0)) ∧
    (∀ i j : Fin 2, Tendsto (fun n : ℕ => ((switchedB ^ n) i j : ℝ)) atTop (nhds 0)) := by
  have hhalf : Tendsto (fun n : ℕ => ((1 : ℝ) / 2) ^ n) atTop (nhds 0) :=
    tendsto_pow_atTop_nhds_zero_of_lt_one (by norm_num) (by norm_num)
  have hnhalf : Tendsto (fun n : ℕ => (4 : ℝ) * (n : ℝ) * ((1 : ℝ) / 2) ^ n) atTop (nhds 0) := by
    have h1 : Tendsto (fun n : ℕ => (n : ℝ) * ((1 : ℝ) / 2) ^ n) atTop (nhds 0) := by
      simpa [pow_one] using tendsto_self_mul_const_pow_of_lt_one (r := (1 : ℝ) / 2) (by norm_num) (by norm_num)
    simpa [mul_assoc] using h1.const_mul (4 : ℝ)
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro μ
    simp [switchedA, Matrix.det_fin_two]
    ring
  · intro μ
    simp [switchedB, Matrix.det_fin_two]
    ring
  · intro i j
    fin_cases i <;> fin_cases j <;> simp [switchedA_pow_exact]
    · simpa [one_div, inv_pow] using hhalf
    · simpa [one_div, inv_pow] using hnhalf
    · simpa [one_div, inv_pow] using hhalf
  · intro i j
    fin_cases i <;> fin_cases j <;> simp [switchedB_pow_exact]
    · simpa [one_div, inv_pow] using hhalf
    · simpa [one_div, inv_pow] using hnhalf
    · simpa [one_div, inv_pow] using hhalf

/-- **Exact Product `B * A`, Trace, Determinant, and Rayleigh Bound `17/4`:**
    `B * A = [[1/4, 1], [1, 17/4]]` is symmetric with `trace(B A) = 9/2 > 17/4`,
    `det(B A) = 1/16`, and Rayleigh quotient `e₁ᵀ (B A) e₁ = 17/4`. -/
theorem switched_product_exact_and_trace :
    switchedB * switchedA = !![1 / 4, 1; 1, 17 / 4] ∧
    Matrix.trace (switchedB * switchedA) = 9 / 2 ∧
    (17 : ℚ) / 4 < Matrix.trace (switchedB * switchedA) ∧
    Matrix.det (switchedB * switchedA) = 1 / 16 ∧
    dotProduct ![0, 1] ((switchedB * switchedA).mulVec ![0, 1]) = 17 / 4 := by
  have hBA : switchedB * switchedA = !![1 / 4, 1; 1, 17 / 4] := by
    ext i j
    fin_cases i <;> fin_cases j <;>
      simp [switchedA, switchedB, Matrix.mul_apply, Fin.sum_univ_two] <;> norm_num
  refine ⟨hBA, ?_, ?_, ?_, ?_⟩
  · rw [hBA]
    simp [Matrix.trace, Fin.sum_univ_two]
    norm_num
  · rw [hBA]
    simp [Matrix.trace, Fin.sum_univ_two]
  · rw [hBA]
    simp [Matrix.det_fin_two]
    norm_num
  · rw [hBA]
    simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two]

/-- **Exact Real Eigenvalue Exceeding `17/4`:**
    Over `ℝ`, `λ_max = (9 + 4√5) / 4 > 17/4` is an exact eigenvalue of `B * A` with
    explicit strictly positive eigenvector `v = (1, 2 + √5)`. -/
theorem switched_product_max_eigenvalue_gt_17_4 :
    let BA_R : Matrix (Fin 2) (Fin 2) ℝ := !![(1 : ℝ) / 4, 1; 1, 17 / 4]
    let lamMax : ℝ := (9 + 4 * Real.sqrt 5) / 4
    let v : Fin 2 → ℝ := ![1, 2 + Real.sqrt 5]
    (17 : ℝ) / 4 < lamMax ∧ v ≠ 0 ∧ BA_R.mulVec v = lamMax • v := by
  dsimp only
  have hsq5 : Real.sqrt 5 ^ 2 = 5 := Real.sq_sqrt (by norm_num)
  have hgt : (2 : ℝ) < Real.sqrt 5 := by
    have h45 : (4 : ℝ) < 5 := by norm_num
    have hlt : Real.sqrt 4 < Real.sqrt 5 := Real.sqrt_lt_sqrt (by norm_num) h45
    have h4 : Real.sqrt 4 = 2 := by
      rw [show (4 : ℝ) = 2 ^ 2 by norm_num, Real.sqrt_sq (by norm_num)]
    linarith
  refine ⟨by linarith, ?_, ?_⟩
  · intro hv
    have h0 := congrFun hv 0
    norm_num at h0
  · ext i
    fin_cases i
    · simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two]
      ring
    · simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two]
      nlinarith [hsq5]

/-- **Switched-Instability Exponential Blowup (`≥ (17/4)^n ≥ 4^n`):**
    Even though `A^n → 0` and `B^n → 0` individually, alternating `B` and `A` preserves
    the nonnegative orthant and blows up exponentially: for every `n : ℕ` and every
    nonnegative vector `v`, `((B * A)^n * v) 1 ≥ (17/4)^n * v 1 ≥ 4^n * v 1`. In
    particular, `((B * A)^n) 1 1 ≥ (17/4)^n ≥ 4^n`. -/
theorem switched_instability_blowup (n : ℕ) :
    (∀ v : Fin 2 → ℚ, 0 ≤ v 0 → 0 ≤ v 1 →
      0 ≤ ((switchedB * switchedA) ^ n).mulVec v 0 ∧
      ((17 : ℚ) / 4) ^ n * v 1 ≤ ((switchedB * switchedA) ^ n).mulVec v 1) ∧
    ((4 : ℚ) ^ n ≤ ((switchedB * switchedA) ^ n) 1 1 ∧
     ((17 : ℚ) / 4) ^ n ≤ ((switchedB * switchedA) ^ n) 1 1) := by
  have hBA : switchedB * switchedA = !![1 / 4, 1; 1, 17 / 4] :=
    switched_product_exact_and_trace.1
  have hcone : ∀ m : ℕ, ∀ v : Fin 2 → ℚ, 0 ≤ v 0 → 0 ≤ v 1 →
      0 ≤ ((switchedB * switchedA) ^ m).mulVec v 0 ∧
      ((17 : ℚ) / 4) ^ m * v 1 ≤ ((switchedB * switchedA) ^ m).mulVec v 1 := by
    intro m
    induction m with
    | zero =>
      intro v hv0 hv1
      simp [hv0]
    | succ m ih =>
      intro v hv0 hv1
      have ihm := ih v hv0 hv1
      set w := ((switchedB * switchedA) ^ m).mulVec v with hw
      have hw0 : 0 ≤ w 0 := ihm.1
      have hw1ge : ((17 : ℚ) / 4) ^ m * v 1 ≤ w 1 := ihm.2
      have hpow : ((switchedB * switchedA) ^ (m + 1)).mulVec v =
          (switchedB * switchedA).mulVec w := by
        rw [pow_succ', Matrix.mulVec_mulVec]
      rw [hpow, hBA]
      constructor
      · simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two]
        have hw1 : 0 ≤ w 1 := le_trans (by positivity) hw1ge
        nlinarith
      · simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two, pow_succ']
        nlinarith
  refine ⟨hcone n, ?_⟩
  have he1 := (hcone n ![0, 1] (by norm_num) (by norm_num)).2
  have hentry : ((switchedB * switchedA) ^ n).mulVec ![0, 1] 1 =
      ((switchedB * switchedA) ^ n) 1 1 := by
    simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two]
  have hbound : ((17 : ℚ) / 4) ^ n ≤ ((switchedB * switchedA) ^ n) 1 1 := by
    simpa [hentry] using he1
  have h4le : (4 : ℚ) ^ n ≤ ((17 : ℚ) / 4) ^ n :=
    pow_le_pow_left₀ (by norm_num) (by norm_num) n
  exact ⟨le_trans h4le hbound, hbound⟩

/-! ## 3. Imperfect-Information Safety Game Viability Kernel (`W_inf = gfp Φ`) -/

/-- Imperfect-information safety game with state space `State`, instrument menu `Inst`,
    adversarial observation space `Obs`, and typed action menu `Act`. -/
structure ImperfectInfoSafetyGame (State Inst Obs Act : Type*) where
  safe : Set State
  obsRel : State → Inst → Obs → Prop
  legal : State → Inst → Obs → Act → Prop
  step : State → Inst → Obs → Act → State → Prop

/-- Observation-conditioned belief subset `B_o = { x ∈ B | o ∈ O_d(x) }`. -/
def beliefObs {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act)
    (B : Set State) (d : Inst) (o : Obs) : Set State :=
  { x | x ∈ B ∧ G.obsRel x d o }

/-- Post-action successor belief subset `B'_{d,o,u} = { x' | ∃ x ∈ B_o, x' ∈ T(x,d,o,u) }`. -/
def beliefPost {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act)
    (B : Set State) (d : Inst) (o : Obs) (u : Act) : Set State :=
  { x' | ∃ x ∈ beliefObs G B d o, G.step x d o u x' }

/-- One-step controllable predecessor operator `Φ` on families of belief sets:
    a belief set `B` survives one step into `W` iff `B` is nonempty and safe, and there
    exists an instrument `d` such that for every feasible observation `o`, there is a
    common legal action `u` whose nonempty successor belief set lies in `W`. -/
def safetyPre {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act)
    (W : Set (Set State)) : Set (Set State) :=
  { B | B.Nonempty ∧ B ⊆ G.safe ∧
        ∃ d : Inst, ∀ o : Obs, (beliefObs G B d o).Nonempty →
          ∃ u : Act, (∀ x ∈ beliefObs G B d o, G.legal x d o u) ∧
            ((beliefPost G B d o u).Nonempty → beliefPost G B d o u ∈ W) }

/-- **Monotonicity of `safetyPre`:** `Φ` is order-preserving on the complete lattice
    `Set (Set State)`. -/
theorem safetyPre_monotone {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act) :
    Monotone (safetyPre G) := by
  intro W₁ W₂ hW B hB
  rcases hB with ⟨hne, hsafe, d, hd⟩
  refine ⟨hne, hsafe, d, ?_⟩
  intro o ho
  rcases hd o ho with ⟨u, hleg, hpost⟩
  exact ⟨u, hleg, fun hnePost => hW (hpost hnePost)⟩

/-- `safetyPre` packaged as an `OrderHom` on the complete lattice `Set (Set State)`. -/
def safetyPreHom {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act) :
    Set (Set State) →o Set (Set State) :=
  ⟨safetyPre G, safetyPre_monotone G⟩

/-- The imperfect-information safety viability kernel `W_inf = gfp Φ` defined via
    Knaster--Tarski on the complete lattice `Set (Set State)`. -/
def safetyKernel {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act) : Set (Set State) :=
  OrderHom.gfp (safetyPreHom G)

/-- **Viability Kernel Invariance (`W_inf = Φ(W_inf)`):**
    `W_inf` is an exact fixed point of `safetyPre G`: every belief set `B ∈ W_inf` is
    nonempty, contained in `G.safe`, and admits an instrument and per-observation legal
    actions keeping every nonempty successor belief in `W_inf`. -/
theorem safety_kernel_invariant {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act) :
    safetyPre G (safetyKernel G) = safetyKernel G :=
  OrderHom.map_gfp (safetyPreHom G)

/-- **Maximality of `W_inf` (Knaster--Tarski Greatest Post-Fixed Point):**
    Every controlled-invariant family `W ⊆ Φ(W)` of belief sets is contained in
    `W_inf = safetyKernel G`. -/
theorem safety_kernel_greatest {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act)
    (W : Set (Set State)) (hW : W ⊆ safetyPre G W) :
    W ⊆ safetyKernel G :=
  OrderHom.le_gfp (safetyPreHom G) hW

/-- **Downward Closure of `W_inf`:**
    Restricting a winning belief set `B ∈ W_inf` to any nonempty sharper information set
    `B' ⊆ B` preserves membership in `W_inf`. -/
theorem safety_kernel_downward_closed {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act)
    {B B' : Set State} (hB : B ∈ safetyKernel G) (hsub : B' ⊆ B) (hne : B'.Nonempty) :
    B' ∈ safetyKernel G := by
  let Wdown : Set (Set State) := { S | S.Nonempty ∧ ∃ T ∈ safetyKernel G, S ⊆ T }
  have hpost : Wdown ⊆ safetyPre G Wdown := by
    rintro S ⟨hSne, T, hT, hST⟩
    have hTpre : T ∈ safetyPre G (safetyKernel G) := by
      rwa [safety_kernel_invariant G]
    rcases hTpre with ⟨_, hTsafe, d, hd⟩
    refine ⟨hSne, Set.Subset.trans hST hTsafe, d, ?_⟩
    intro o hSo
    have hObsSub : beliefObs G S d o ⊆ beliefObs G T d o := by
      intro x hx
      exact ⟨hST hx.1, hx.2⟩
    have hTo : (beliefObs G T d o).Nonempty := hSo.mono hObsSub
    rcases hd o hTo with ⟨u, hleg, hpostT⟩
    refine ⟨u, fun x hx => hleg x (hObsSub hx), ?_⟩
    intro hPostS
    have hPostSub : beliefPost G S d o u ⊆ beliefPost G T d o u := by
      rintro x' ⟨x, hx, hstep⟩
      exact ⟨x, hObsSub hx, hstep⟩
    have hPostT : (beliefPost G T d o u).Nonempty := hPostS.mono hPostSub
    exact ⟨hPostS, beliefPost G T d o u, hpostT hPostT, hPostSub⟩
  exact safety_kernel_greatest G Wdown hpost ⟨hne, B, hB, hsub⟩

/-- A belief-feedback strategy selects an instrument from the current belief set and a
    common action from the current belief set and received observation. -/
structure BeliefStrategy (State Inst Obs Act : Type*) where
  chooseInst : Set State → Inst
  chooseAct : Set State → Obs → Act

/-- Valid adversarial play of length `n` under strategy `σ` starting from belief `B₀` and
    hidden physical state `x₀`: tracks both the public belief `B_n` and hidden state `x_n`,
    recording that every intermediate step was observed, legal, and physically realized. -/
inductive PlayUnder {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act)
    (σ : BeliefStrategy State Inst Obs Act) :
    ℕ → Set State → State → Set State → State → Prop where
  | zero (B : Set State) (x : State) (hx : x ∈ B) :
      PlayUnder G σ 0 B x B x
  | step {n : ℕ} {B₀ B : Set State} {x₀ x x' : State} {o : Obs}
      (hprev : PlayUnder G σ n B₀ x₀ B x)
      (hobs : G.obsRel x (σ.chooseInst B) o)
      (hstep : G.step x (σ.chooseInst B) o (σ.chooseAct B o) x') :
      PlayUnder G σ (n + 1) B₀ x₀
        (beliefPost G B (σ.chooseInst B) o (σ.chooseAct B o)) x'

/-- **Infinite-Horizon Soundness of `W_inf`:**
    There exists a single positional belief-feedback strategy `σ` such that for EVERY
    winning initial belief `B₀ ∈ W_inf`, EVERY initial hidden state `x₀ ∈ B₀`, EVERY
    horizon `n : ℕ`, and EVERY adversarial observation/disturbance trajectory `PlayUnder G σ`,
    the current belief `B_n` remains in `W_inf`, the hidden state `x_n` lies in `B_n ⊆ G.safe`,
    and for any next feasible observation `o`, the chosen action `σ.chooseAct B_n o` is
    legal at `x_n`. -/
theorem safety_kernel_infinite_soundness {State Inst Obs Act : Type*}
    [Nonempty Inst] [Nonempty Act]
    (G : ImperfectInfoSafetyGame State Inst Obs Act) :
    ∃ σ : BeliefStrategy State Inst Obs Act,
      ∀ (B₀ : Set State), B₀ ∈ safetyKernel G →
        ∀ (n : ℕ) (x₀ : State) (B_n : Set State) (x_n : State),
          PlayUnder G σ n B₀ x₀ B_n x_n →
          B_n ∈ safetyKernel G ∧ x_n ∈ B_n ∧ x_n ∈ G.safe ∧
          (∀ o : Obs, G.obsRel x_n (σ.chooseInst B_n) o →
            G.legal x_n (σ.chooseInst B_n) o (σ.chooseAct B_n o)) := by
  classical
  -- Extract canonical winning instrument and action on `W_inf` via Classical.choose
  have hInv : ∀ B : Set State, B ∈ safetyKernel G →
      B.Nonempty ∧ B ⊆ G.safe ∧
      ∃ d : Inst, ∀ o : Obs, (beliefObs G B d o).Nonempty →
        ∃ u : Act, (∀ x ∈ beliefObs G B d o, G.legal x d o u) ∧
          ((beliefPost G B d o u).Nonempty → beliefPost G B d o u ∈ safetyKernel G) := by
    intro B hB
    rwa [← safety_kernel_invariant G] at hB
  let chooseInstFn : Set State → Inst := fun B =>
    if h : B ∈ safetyKernel G then Classical.choose (hInv B h).2.2 else Classical.arbitrary Inst
  let chooseActFn : Set State → Obs → Act := fun B o =>
    if h : B ∈ safetyKernel G then
      if ho : (beliefObs G B (Classical.choose (hInv B h).2.2) o).Nonempty then
        Classical.choose (Classical.choose_spec (hInv B h).2.2 o ho)
      else Classical.arbitrary Act
    else Classical.arbitrary Act
  let σ : BeliefStrategy State Inst Obs Act := ⟨chooseInstFn, chooseActFn⟩
  have hStepProp : ∀ B : Set State, ∀ hB : B ∈ safetyKernel G,
      B ⊆ G.safe ∧
      ∀ o : Obs, (beliefObs G B (σ.chooseInst B) o).Nonempty →
        (∀ x ∈ beliefObs G B (σ.chooseInst B) o,
          G.legal x (σ.chooseInst B) o (σ.chooseAct B o)) ∧
        ((beliefPost G B (σ.chooseInst B) o (σ.chooseAct B o)).Nonempty →
          beliefPost G B (σ.chooseInst B) o (σ.chooseAct B o) ∈ safetyKernel G) := by
    intro B hB
    refine ⟨(hInv B hB).2.1, ?_⟩
    intro o ho
    have hdSpec := Classical.choose_spec (hInv B hB).2.2
    have hInstEq : σ.chooseInst B = Classical.choose (hInv B hB).2.2 := by
      simp [σ, chooseInstFn, hB]
    have ho' : (beliefObs G B (Classical.choose (hInv B hB).2.2) o).Nonempty := by
      simpa [hInstEq] using ho
    have hActEq : σ.chooseAct B o = Classical.choose (hdSpec o ho') := by
      simp [σ, chooseActFn, hB, ho']
    have huSpec := Classical.choose_spec (hdSpec o ho')
    rw [hInstEq, hActEq]
    exact huSpec
  refine ⟨σ, ?_⟩
  intro B₀ hB₀ n x₀ B_n x_n hplay
  induction hplay with
  | zero B x hx =>
    have hp := hStepProp B hB₀
    refine ⟨hB₀, hx, hp.1 hx, ?_⟩
    intro o hobs
    have ho : (beliefObs G B (σ.chooseInst B) o).Nonempty := ⟨x, hx, hobs⟩
    exact (hp.2 o ho).1 x ⟨hx, hobs⟩
  | @step m B₀' B x₀' x x' o hprev hobs hstep ih =>
    rcases ih hB₀ with ⟨hBk, hxB, _, _⟩
    have hp := hStepProp B hBk
    have ho : (beliefObs G B (σ.chooseInst B) o).Nonempty := ⟨x, hxB, hobs⟩
    have hx'Post : x' ∈ beliefPost G B (σ.chooseInst B) o (σ.chooseAct B o) :=
      ⟨x, ⟨hxB, hobs⟩, hstep⟩
    have hPostNe : (beliefPost G B (σ.chooseInst B) o (σ.chooseAct B o)).Nonempty := ⟨x', hx'Post⟩
    have hPostK : beliefPost G B (σ.chooseInst B) o (σ.chooseAct B o) ∈ safetyKernel G :=
      (hp.2 o ho).2 hPostNe
    have hpNext := hStepProp _ hPostK
    refine ⟨hPostK, hx'Post, hpNext.1 hx'Post, ?_⟩
    intro o' hobs'
    have ho' : (beliefObs G (beliefPost G B (σ.chooseInst B) o (σ.chooseAct B o))
        (σ.chooseInst _) o').Nonempty := ⟨x', hx'Post, hobs'⟩
    exact (hpNext.2 o' ho').1 x' ⟨hx'Post, hobs'⟩

/-! ## 4. Cycle-Mean Replenishment `r_*`, Simple-Path Burst Reserve `C_*`, & Shortcut Failure -/

/-- Weighted directed control-transition graph where each edge carries a rational net
    replenishment/drain weight `w(e) = r - g(e)` (positive for net replenishment,
    negative for net drain). -/
structure WeightedControlGraph (V : Type*) where
  edge : V → V → ℚ → Prop

/-- A directed walk from `u` to `v` in `G` is a list of `(src, dst, weight)` edges forming
    a contiguous valid path. -/
inductive GraphWalk {V : Type*} (G : WeightedControlGraph V) :
    V → V → List (V × V × ℚ) → Prop where
  | nil (u : V) : GraphWalk G u u []
  | cons {u v w : V} {wt : ℚ} {es : List (V × V × ℚ)}
      (he : G.edge u v wt) (hrest : GraphWalk G v w es) :
      GraphWalk G u w ((u, v, wt) :: es)

/-- Total net weight `∑_{e ∈ p} w(e)` along a list of weighted edges. -/
def walkWeight {V : Type*} (es : List (V × V × ℚ)) : ℚ :=
  (es.map (fun e => e.2.2)).sum

/-- Mean weight `(∑_{e ∈ p} w(e)) / |p|` of a nonempty edge list. -/
def walkMeanWeight {V : Type*} (es : List (V × V × ℚ)) : ℚ :=
  walkWeight es / (es.length : ℚ)

/-- Sequence of vertices visited along a walk starting at `u`. -/
def walkVertices {V : Type*} (u : V) : List (V × V × ℚ) → List V
  | [] => [u]
  | (_, v, _) :: es => u :: walkVertices v es

/-- A walk is vertex-simple (`SimpleWalk`) if no vertex is visited twice. -/
def SimpleWalk {V : Type*} (G : WeightedControlGraph V) (u v : V)
    (es : List (V × V × ℚ)) : Prop :=
  GraphWalk G u v es ∧ (walkVertices u es).Nodup

/-- A nonempty closed walk from `v` to `v` is a directed cycle. -/
def IsDirectedCycle {V : Type*} (G : WeightedControlGraph V) (v : V)
    (es : List (V × V × ℚ)) : Prop :=
  GraphWalk G v v es ∧ es ≠ []

/-- One-step debt update `z' = max 0 (z - w)` corresponding to capped reserve
    `R' = min C (R + w)` under the identity `R = C - z`. -/
def stepDebt (z w : ℚ) : ℚ :=
  max 0 (z - w)

/-- Cumulative debt after executing a list of weighted edges from initial debt `z₀`. -/
def runDebt {V : Type*} (z₀ : ℚ) (es : List (V × V × ℚ)) : ℚ :=
  es.foldl (fun z e => stepDebt z e.2.2) z₀

/-- One-step capped reserve update `R' = min C (R + w)`. -/
def stepReserve (C R w : ℚ) : ℚ :=
  min C (R + w)

/-- Cumulative capped reserve after executing a list of weighted edges from initial
    reserve `R₀` with cap `C`. -/
def runReserve {V : Type*} (C R₀ : ℚ) (es : List (V × V × ℚ)) : ℚ :=
  es.foldl (fun R e => stepReserve C R e.2.2) R₀

/-- Helper: exact duality `runReserve C (C - z₀) es = C - runDebt z₀ es`. -/
private lemma runReserve_eq_cap_sub_debt {V : Type*} (C z₀ : ℚ) (es : List (V × V × ℚ)) :
    runReserve C (C - z₀) es = C - runDebt z₀ es := by
  induction es generalizing z₀ with
  | nil => simp [runReserve, runDebt]
  | cons e es ih =>
    simp only [runReserve, runDebt, List.foldl_cons, stepReserve, stepDebt]
    have hstep : min C (C - z₀ + e.2.2) = C - max 0 (z₀ - e.2.2) := by
      rcases le_total 0 (z₀ - e.2.2) with h | h
      · rw [max_eq_right h, min_eq_right (by linarith)]; ring
      · rw [max_eq_left h, min_eq_left (by linarith)]; ring
    rw [hstep]
    exact ih (max 0 (z₀ - e.2.2))

/-- Helper: `walkWeight` is additive over list concatenation. -/
private lemma walkWeight_append {V : Type*} (es₁ es₂ : List (V × V × ℚ)) :
    walkWeight (es₁ ++ es₂) = walkWeight es₁ + walkWeight es₂ := by
  simp [walkWeight]

/-- Helper: walk concatenation preserves `GraphWalk`. -/
private lemma graphWalk_append {V : Type*} {G : WeightedControlGraph V}
    {u v w : V} {es₁ es₂ : List (V × V × ℚ)}
    (h₁ : GraphWalk G u v es₁) (h₂ : GraphWalk G v w es₂) :
    GraphWalk G u w (es₁ ++ es₂) := by
  induction h₁ with
  | nil _ => simpa using h₂
  | cons he _ ih => exact GraphWalk.cons he (ih h₂)

/-- Helper: repeating a cycle `m` times yields a closed walk with `m`-fold total weight. -/
private lemma cycle_repeat {V : Type*} {G : WeightedControlGraph V} {v : V}
    {c : List (V × V × ℚ)} (hc : GraphWalk G v v c) :
    ∀ m : ℕ, ∃ es : List (V × V × ℚ), GraphWalk G v v es ∧ walkWeight es = (m : ℚ) * walkWeight c := by
  intro m
  induction m with
  | zero =>
    refine ⟨[], GraphWalk.nil v, by simp [walkWeight]⟩
  | succ m ih =>
    rcases ih with ⟨es, hwalk, hwt⟩
    refine ⟨es ++ c, graphWalk_append hwalk hc, ?_⟩
    rw [walkWeight_append, hwt]
    push_cast
    ring

/-- **Exact Suffix-Drain Unrolling Identity (`debt_eq_max_suffix_drain`):**
    Starting from zero debt (`R₀ = C`), the debt `runDebt 0 es` after any edge sequence `es`
    dominates `-walkWeight s` for every suffix `s` of `es`, and is attained by some suffix
    `s` of `es` (including the empty suffix). -/
theorem debt_eq_max_suffix_drain {V : Type*} (es : List (V × V × ℚ)) :
    (∀ p s : List (V × V × ℚ), p ++ s = es → -walkWeight s ≤ runDebt 0 es) ∧
    (∃ p s : List (V × V × ℚ), p ++ s = es ∧ runDebt 0 es = -walkWeight s) := by
  induction es using List.reverseRecOn with
  | nil =>
    constructor
    · intro p s hps
      have hs : s = [] := (List.append_eq_nil_iff.mp hps).2
      subst hs
      simp [walkWeight, runDebt]
    · exact ⟨[], [], rfl, by simp [walkWeight, runDebt]⟩
  | append_singleton es e ih =>
    have hfold : runDebt 0 (es ++ [e]) = max 0 (runDebt 0 es - e.2.2) := by
      simp [runDebt, List.foldl_append, stepDebt]
    rw [hfold]
    constructor
    · intro p s hps
      cases s using List.reverseRecOn with
      | nil =>
        simp [walkWeight]
      | append_singleton s' e' =>
        have hps_assoc : (p ++ s') ++ [e'] = es ++ [e] := by
          simpa [List.append_assoc] using hps
        have hlen : (p ++ s').length = es.length := by
          have := congrArg List.length hps_assoc
          simp at this
          simp
          omega
        have ⟨hps', heq'⟩ := List.append_inj hps_assoc hlen
        have heq : e' = e := by simpa using heq'
        subst heq
        have hPrev : -walkWeight s' ≤ runDebt 0 es := ih.1 p s' hps'
        have hWt : walkWeight (s' ++ [e']) = walkWeight s' + e'.2.2 := by
          simp [walkWeight]
        rw [hWt]
        exact le_trans (by linarith) (le_max_right _ _)
    · rcases le_total 0 (runDebt 0 es - e.2.2) with hge | hle
      · rw [max_eq_right hge]
        rcases ih.2 with ⟨p, s, hps, hdebt⟩
        refine ⟨p, s ++ [e], by simp [← List.append_assoc, hps], ?_⟩
        rw [hdebt]
        simp [walkWeight]
        ring
      · rw [max_eq_left hle]
        exact ⟨es ++ [e], [], by simp, by simp [walkWeight]⟩

/-- **Cycle-Mean Nonnegativity Necessity (`cycle_mean_nonneg_necessary`):**
    If every walk reachable from `v₀` maintains nonnegative capped reserve `runReserve C C ≥ 0`
    under some finite reserve cap `C ≥ 0`, then EVERY reachable directed cycle `c` has
    nonnegative total weight `0 ≤ walkWeight c` and nonnegative mean weight
    `0 ≤ walkMeanWeight c`. -/
theorem cycle_mean_nonneg_necessary {V : Type*} (G : WeightedControlGraph V)
    (v₀ v : V) (C : ℚ) (_hC : 0 ≤ C)
    (hViable : ∀ (u : V) (es : List (V × V × ℚ)), GraphWalk G v₀ u es → 0 ≤ runReserve C C es)
    (p c : List (V × V × ℚ)) (hp : GraphWalk G v₀ v p) (hc : IsDirectedCycle G v c) :
    0 ≤ walkWeight c ∧ 0 ≤ walkMeanWeight c := by
  have hwtNonneg : 0 ≤ walkWeight c := by
    by_contra hneg
    push Not at hneg
    have hpos : 0 < -walkWeight c := by linarith
    obtain ⟨m, hm⟩ := exists_nat_gt (C / (-walkWeight c))
    have hm' : C < (m : ℚ) * (-walkWeight c) := (div_lt_iff₀ hpos).mp hm
    obtain ⟨cm, hcmWalk, hcmWt⟩ := cycle_repeat hc.1 m
    have hfull : GraphWalk G v₀ v (p ++ cm) := graphWalk_append hp hcmWalk
    have hres := hViable v (p ++ cm) hfull
    have hdual : runReserve C C (p ++ cm) = C - runDebt 0 (p ++ cm) := by
      simpa using runReserve_eq_cap_sub_debt C 0 (p ++ cm)
    rw [hdual] at hres
    have hdebtGe : -walkWeight cm ≤ runDebt 0 (p ++ cm) :=
      (debt_eq_max_suffix_drain (p ++ cm)).1 p cm rfl
    rw [hcmWt] at hdebtGe
    linarith
  have hlenPos : (0 : ℚ) < (c.length : ℚ) := by
    exact_mod_cast List.length_pos_of_ne_nil hc.2
  exact ⟨hwtNonneg, div_nonneg hwtNonneg (le_of_lt hlenPos)⟩

/-- Helper: splitting a walk at the position of a vertex `x` appearing inside `walkVertices u es`. -/
private lemma graphWalk_split_at_vertex {V : Type*} {G : WeightedControlGraph V}
    {u v x : V} {es : List (V × V × ℚ)}
    (hwalk : GraphWalk G u v es) (hx : x ∈ walkVertices u es) :
    ∃ es₁ es₂ : List (V × V × ℚ),
      es₁ ++ es₂ = es ∧ GraphWalk G u x es₁ ∧ GraphWalk G x v es₂ := by
  induction hwalk with
  | nil u =>
    simp [walkVertices] at hx
    subst hx
    exact ⟨[], [], rfl, GraphWalk.nil _, GraphWalk.nil _⟩
  | @cons u a w wt rest he hrest ih =>
    simp [walkVertices] at hx
    rcases hx with rfl | hx'
    · exact ⟨[], (_, a, wt) :: rest, rfl, GraphWalk.nil _, GraphWalk.cons he hrest⟩
    · rcases ih hx' with ⟨es₁, es₂, happ, h1, h2⟩
      exact ⟨(u, a, wt) :: es₁, es₂, by simp [happ], GraphWalk.cons he h1, h2⟩

/-- Helper: any suffix of a valid `GraphWalk` is itself a valid `GraphWalk`. -/
private lemma graphWalk_suffix {V : Type*} {G : WeightedControlGraph V}
    {u v : V} {p s : List (V × V × ℚ)}
    (hwalk : GraphWalk G u v (p ++ s)) :
    ∃ w : V, GraphWalk G w v s := by
  induction p generalizing u with
  | nil => exact ⟨u, by simpa using hwalk⟩
  | cons e p ih =>
    cases hwalk with
    | cons _ hrest => exact ih hrest

/-- Helper: cycle stripping reduces any walk to a vertex-simple walk with weight at most
    the original walk's weight whenever every directed cycle has nonnegative weight. -/
private lemma walk_reduce_to_simple {V : Type*} {G : WeightedControlGraph V}
    (hCyc : ∀ (x : V) (c : List (V × V × ℚ)), IsDirectedCycle G x c → 0 ≤ walkWeight c) :
    ∀ (k : ℕ) (u v : V) (es : List (V × V × ℚ)), es.length ≤ k → GraphWalk G u v es →
      ∃ es' : List (V × V × ℚ), SimpleWalk G u v es' ∧ walkWeight es' ≤ walkWeight es := by
  intro k
  induction k with
  | zero =>
    intro u v es hlen hwalk
    have hnil : es = [] := List.eq_nil_of_length_eq_zero (Nat.le_zero.mp hlen)
    subst hnil
    cases hwalk with
    | nil _ =>
      exact ⟨[], ⟨GraphWalk.nil u, by simp [walkVertices]⟩, le_refl _⟩
  | succ k ih =>
    intro u v es hlen hwalk
    by_cases hnodup : (walkVertices u es).Nodup
    · exact ⟨es, ⟨hwalk, hnodup⟩, le_refl _⟩
    · cases hwalk with
      | nil _ =>
        exact (hnodup (by simp [walkVertices])).elim
      | @cons _ a _ wt rest he hrest =>
        simp only [walkVertices, List.nodup_cons] at hnodup
        push Not at hnodup
        by_cases hmem : u ∈ walkVertices a rest
        · -- `u` recurs inside `rest`, creating a nonempty cycle from `u` back to `u`
          rcases graphWalk_split_at_vertex hrest hmem with ⟨c₁, es₂, happ, hc₁, hes₂⟩
          have hcyc : IsDirectedCycle G u ((u, a, wt) :: c₁) :=
            ⟨GraphWalk.cons he hc₁, List.cons_ne_nil _ _⟩
          have hcycNonneg : 0 ≤ walkWeight ((u, a, wt) :: c₁) := hCyc u _ hcyc
          have hlen₂ : es₂.length ≤ k := by
            have h1 : rest.length ≤ k := by simpa using hlen
            have h2 : es₂.length ≤ rest.length := by rw [← happ, List.length_append]; omega
            exact le_trans h2 h1
          rcases ih u v es₂ hlen₂ hes₂ with ⟨es', hsimp, hwt'⟩
          have hwtEq : walkWeight ((u, a, wt) :: rest) =
              walkWeight ((u, a, wt) :: c₁) + walkWeight es₂ := by
            rw [← happ]
            change wt + walkWeight (c₁ ++ es₂) = (wt + walkWeight c₁) + walkWeight es₂
            rw [walkWeight_append]
            ring
          exact ⟨es', hsimp, by linarith⟩
        · -- `u` does not recur, so `walkVertices a rest` already contains a duplicate
          have hrestLen : rest.length ≤ k := by simpa using hlen
          rcases ih a v rest hrestLen hrest with ⟨rest', ⟨hrest'Walk, hrest'Nodup⟩, hrest'Wt⟩
          by_cases hu' : u ∈ walkVertices a rest'
          · rcases graphWalk_split_at_vertex hrest'Walk hu' with ⟨c₁, es₂, happ, hc₁, hes₂⟩
            have hcyc : IsDirectedCycle G u ((u, a, wt) :: c₁) :=
              ⟨GraphWalk.cons he hc₁, List.cons_ne_nil _ _⟩
            have hcycNonneg : 0 ≤ walkWeight ((u, a, wt) :: c₁) := hCyc u _ hcyc
            have hNodupSub : (walkVertices u es₂).Nodup := by
              -- `walkVertices u es₂` is a suffix of `walkVertices a rest'`
              have hSuffix : ∀ {x y z : V} {p q : List (V × V × ℚ)},
                  GraphWalk G x y p → GraphWalk G y z q →
                  ∃ pre : List V, walkVertices x (p ++ q) = pre ++ walkVertices y q := by
                intro x y z p q hp hq
                induction hp with
                | nil _ => exact ⟨[], rfl⟩
                | @cons x b _ _ r _ _ ihp =>
                  rcases ihp hq with ⟨pre, hpre⟩
                  exact ⟨x :: pre, by simp [walkVertices, hpre]⟩
              rcases hSuffix hc₁ hes₂ with ⟨pre, hpre⟩
              rw [happ] at hpre
              rw [hpre] at hrest'Nodup
              exact (List.nodup_append.mp hrest'Nodup).2.1
            have hwtEq : walkWeight ((u, a, wt) :: rest') =
                walkWeight ((u, a, wt) :: c₁) + walkWeight es₂ := by
              rw [← happ]
              change wt + walkWeight (c₁ ++ es₂) = (wt + walkWeight c₁) + walkWeight es₂
              rw [walkWeight_append]
              ring
            have hwtOrig : walkWeight ((u, a, wt) :: rest') ≤ walkWeight ((u, a, wt) :: rest) := by
              change wt + walkWeight rest' ≤ wt + walkWeight rest
              linarith
            exact ⟨es₂, ⟨hes₂, hNodupSub⟩, by linarith⟩
          · refine ⟨(u, a, wt) :: rest', ⟨GraphWalk.cons he hrest'Walk, ?_⟩, ?_⟩
            · simp [walkVertices, hu', hrest'Nodup]
            · change wt + walkWeight rest' ≤ wt + walkWeight rest
              linarith

/-- **Simple-Path Burst Reserve Sufficiency (`burst_reserve_suffices`):**
    If every directed cycle in `G` has nonnegative weight and initial reserve `C_* ≥ 0`
    bounds the net drain `-walkWeight p` of every simple directed path `p`, then starting
    from `C_*` maintains nonnegative capped reserve `runReserve C_* C_* es ≥ 0` along EVERY
    walk `es` of arbitrary finite horizon! -/
theorem burst_reserve_suffices {V : Type*} (G : WeightedControlGraph V) (Cstar : ℚ)
    (hCyc : ∀ (x : V) (c : List (V × V × ℚ)), IsDirectedCycle G x c → 0 ≤ walkWeight c)
    (hBurst : ∀ (u v : V) (p : List (V × V × ℚ)), SimpleWalk G u v p → -walkWeight p ≤ Cstar)
    (u v : V) (es : List (V × V × ℚ)) (hwalk : GraphWalk G u v es) :
    0 ≤ runReserve Cstar Cstar es := by
  have hdual : runReserve Cstar Cstar es = Cstar - runDebt 0 es := by
    simpa using runReserve_eq_cap_sub_debt Cstar 0 es
  rw [hdual]
  rcases (debt_eq_max_suffix_drain es).2 with ⟨p, s, hps, hdebt⟩
  rw [hdebt]
  have hwalkPS : GraphWalk G u v (p ++ s) := by rwa [hps]
  rcases graphWalk_suffix hwalkPS with ⟨w, hsWalk⟩
  rcases walk_reduce_to_simple hCyc s.length w v s (le_refl _) hsWalk with ⟨s', hs'Simp, hs'Wt⟩
  have hBound : -walkWeight s' ≤ Cstar := hBurst w v s' hs'Simp
  linarith

/-- **Compact Potential Certificate Sufficiency (`potential_certificate_suffices`):**
    If a vertex potential `Φ : V → ℚ` satisfies `0 ≤ Φ v ≤ C` and `Φ w ≥ Φ v - wt` for
    every edge `(v, w, wt)` of `G`, then starting from `z₀ ≤ Φ u` (in particular `z₀ = 0`,
    `R₀ = C`), every walk `u → v` keeps `runDebt z₀ es ≤ Φ v ≤ C` and `runReserve C C es ≥ 0`. -/
theorem potential_certificate_suffices {V : Type*} (G : WeightedControlGraph V) (C : ℚ)
    (Φ : V → ℚ) (hΦ0 : ∀ v, 0 ≤ Φ v) (hΦC : ∀ v, Φ v ≤ C)
    (hPot : ∀ u v wt, G.edge u v wt → Φ u - wt ≤ Φ v) :
    ∀ (u v : V) (es : List (V × V × ℚ)), GraphWalk G u v es →
      ∀ z₀ : ℚ, z₀ ≤ Φ u → runDebt z₀ es ≤ Φ v ∧ 0 ≤ runReserve C (C - z₀) es := by
  intro u v es hwalk
  induction hwalk with
  | nil u =>
    intro z₀ hz₀
    have hres : runReserve (V := V) C (C - z₀) [] = C - z₀ := rfl
    rw [hres]
    exact ⟨hz₀, by linarith [hΦC u]⟩
  | @cons u a w wt rest he hrest ih =>
    intro z₀ hz₀
    have hNext : stepDebt z₀ wt ≤ Φ a := by
      unfold stepDebt
      exact max_le (hΦ0 a) (by linarith [hPot u a wt he])
    have ihStep := ih (stepDebt z₀ wt) hNext
    have hDebtEq : runDebt z₀ ((u, a, wt) :: rest) = runDebt (stepDebt z₀ wt) rest := rfl
    have hResEq : runReserve C (C - z₀) ((u, a, wt) :: rest) =
        C - runDebt z₀ ((u, a, wt) :: rest) :=
      runReserve_eq_cap_sub_debt C z₀ _
    rw [hResEq, hDebtEq]
    exact ⟨ihStep.1, by linarith [ihStep.1, hΦC w]⟩

/-- The canonical 3-vertex base control graph from Foundations-II:
    cycle `0 → 1` (cost `1`), `1 → 2` (cost `1`), `2 → 0` (cost `0`), plus free self-loop
    `0 → 0` (cost `0`), evaluated at replenishment rate `r = 2/3` so edge weights are
    `(-1/3, -1/3, +2/3, +2/3)`. -/
def baseControlGraph : WeightedControlGraph (Fin 3) where
  edge u v wt :=
    (u = 0 ∧ v = 1 ∧ wt = -1 / 3) ∨
    (u = 1 ∧ v = 2 ∧ wt = -1 / 3) ∨
    (u = 2 ∧ v = 0 ∧ wt = 2 / 3) ∨
    (u = 0 ∧ v = 0 ∧ wt = 2 / 3)

/-- Shortcut-augmented control graph obtained by inserting the locally appealing reset
    shortcut edge `1 → 0` with cost `1` (net weight `-1/3` at `r = 2/3`) while leaving
    all existing edges unchanged. -/
def shortcutControlGraph : WeightedControlGraph (Fin 3) where
  edge u v wt :=
    baseControlGraph.edge u v wt ∨ (u = 1 ∧ v = 0 ∧ wt = -1 / 3)

/-- **Base Control Graph Viability at `C_* = 2/3` and Burst Failure at `C = 1/3`:**
    At replenishment `r = 2/3`, `baseControlGraph` is infinitely viable with reserve
    `C_* = 2/3` (certified by the exact potential `Φ = (0, 1/3, 2/3)`), whereas reducing
    the burst reserve to `C = 1/3` fails along the 2-step reset burst `0 → 1 → 2`
    (reserve drops to `-1/3 < 0`). -/
theorem base_graph_viability_and_sharp_burst :
    (∀ (u v : Fin 3) (es : List (Fin 3 × Fin 3 × ℚ)),
      GraphWalk baseControlGraph u v es → 0 ≤ runReserve (2 / 3) (2 / 3) es) ∧
    (∃ (es : List (Fin 3 × Fin 3 × ℚ)),
      GraphWalk baseControlGraph 0 2 es ∧ runReserve (1 / 3) (1 / 3) es < 0) := by
  constructor
  · intro u v es hwalk
    let Φ : Fin 3 → ℚ := ![0, 1 / 3, 2 / 3]
    have hΦ0 : ∀ x : Fin 3, 0 ≤ Φ x := by
      intro x; fin_cases x <;> norm_num [Φ]
    have hΦC : ∀ x : Fin 3, Φ x ≤ 2 / 3 := by
      intro x; fin_cases x <;> norm_num [Φ]
    have hPot : ∀ a b wt, baseControlGraph.edge a b wt → Φ a - wt ≤ Φ b := by
      intro a b wt hedge
      rcases hedge with ⟨rfl, rfl, rfl⟩ | ⟨rfl, rfl, rfl⟩ | ⟨rfl, rfl, rfl⟩ | ⟨rfl, rfl, rfl⟩ <;>
        norm_num [Φ]
    have hmain := potential_certificate_suffices baseControlGraph (2 / 3) Φ hΦ0 hΦC
      hPot u v es hwalk 0 (hΦ0 u)
    simpa using hmain.2
  · refine ⟨[(0, 1, -1 / 3), (1, 2, -1 / 3)], ?_, ?_⟩
    · exact GraphWalk.cons (Or.inl ⟨rfl, rfl, rfl⟩)
        (GraphWalk.cons (Or.inr (Or.inl ⟨rfl, rfl, rfl⟩)) (GraphWalk.nil 2))
    · norm_num [runReserve, stepReserve]

/-- **Shortcut-Induced Validity Failure Witness (`shortcut_creates_negative_cycle_failure`):**
    Adding the reset shortcut edge `1 → 0` (net weight `-1/3`) to the viable `baseControlGraph`
    preserves every existing edge yet creates the reachable 2-cycle `0 → 1 → 0` of total
    weight `-2/3` and mean weight `-1/3 < 0`:
    1. No finite reserve cap `C ≥ 0` can maintain infinite viability on `shortcutControlGraph`.
    2. Specifically, at the previously certified reserve `C_* = 2/3`, the 4-step cyclic
       walk `0 → 1 → 0 → 1 → 0` drains the reserve strictly below zero (`-2/3 < 0`). -/
theorem shortcut_creates_negative_cycle_failure :
    (∀ u v wt, baseControlGraph.edge u v wt → shortcutControlGraph.edge u v wt) ∧
    (∃ c : List (Fin 3 × Fin 3 × ℚ),
      IsDirectedCycle shortcutControlGraph 0 c ∧
      walkWeight c = -2 / 3 ∧ walkMeanWeight c = -1 / 3) ∧
    (∀ C : ℚ, 0 ≤ C → ∃ (u : Fin 3) (es : List (Fin 3 × Fin 3 × ℚ)),
      GraphWalk shortcutControlGraph 0 u es ∧ runReserve C C es < 0) ∧
    (∃ es : List (Fin 3 × Fin 3 × ℚ),
      GraphWalk shortcutControlGraph 0 0 es ∧ runReserve (2 / 3) (2 / 3) es = -2 / 3) := by
  let c2 : List (Fin 3 × Fin 3 × ℚ) := [(0, 1, -1 / 3), (1, 0, -1 / 3)]
  have hc2Walk : GraphWalk shortcutControlGraph 0 0 c2 :=
    GraphWalk.cons (Or.inl (Or.inl ⟨rfl, rfl, rfl⟩))
      (GraphWalk.cons (Or.inr ⟨rfl, rfl, rfl⟩) (GraphWalk.nil 0))
  have hc2Cyc : IsDirectedCycle shortcutControlGraph 0 c2 :=
    ⟨hc2Walk, List.cons_ne_nil _ _⟩
  have hc2Wt : walkWeight c2 = -2 / 3 := by
    norm_num [c2, walkWeight]
  have hc2Mean : walkMeanWeight c2 = -1 / 3 := by
    norm_num [c2, walkMeanWeight, walkWeight]
  refine ⟨fun u v wt h => Or.inl h, ⟨c2, hc2Cyc, hc2Wt, hc2Mean⟩, ?_, ?_⟩
  · intro C hC
    by_contra hAll
    push Not at hAll
    have hNonneg := cycle_mean_nonneg_necessary shortcutControlGraph 0 0 C hC
      hAll [] c2 (GraphWalk.nil 0) hc2Cyc
    linarith [hNonneg.1, hc2Wt]
  · refine ⟨c2 ++ c2, graphWalk_append hc2Walk hc2Walk, ?_⟩
    norm_num [c2, runReserve, stepReserve]

/-! ## 5. 1D Gain-Split Unit Calibration -/

/-- **Unsplit 1D Gain Infeasibility:**
    For `x_{t+1} = (θ - k) x_t + w_t` with `|x_t| ≤ 1`, `|w_t| ≤ 1/10`, and `θ ∈ [0, 2]`,
    no single gain `k : ℚ` keeps `|x_{t+1}| ≤ 1` for all `θ ∈ [0, 2]` and `|w| ≤ 1/10`:
    every `k` incurs a worst-case next state magnitude `≥ 11/10 > 1`. -/
theorem unsplit_gain_infeasible (k : ℚ) :
    ∃ θ x w : ℚ, 0 ≤ θ ∧ θ ≤ 2 ∧ |x| ≤ 1 ∧ |w| ≤ 1 / 10 ∧ 11 / 10 ≤ |(θ - k) * x + w| := by
  by_cases hk : k ≤ 1
  · refine ⟨2, 1, 1 / 10, by norm_num, by norm_num, by norm_num, by norm_num, ?_⟩
    have hpos : 0 ≤ (2 - k) * 1 + 1 / 10 := by linarith
    rw [abs_of_nonneg hpos]
    linarith
  · push Not at hk
    refine ⟨0, 1, -1 / 10, by norm_num, by norm_num, by norm_num, by norm_num, ?_⟩
    have hneg : (0 - k) * 1 + (-1 / 10) ≤ 0 := by linarith
    rw [abs_of_nonpos hneg]
    linarith

/-- **Split 1D Gain Uniform Safety:**
    Splitting `[0, 2]` at `1` with gains `k₀ = 1/2` on `[0, 1]` and `k₁ = 3/2` on `[1, 2]`
    achieves uniform contraction `|(θ - k) x + w| ≤ 3/5 ≤ 1` across arbitrary regime
    switching and disturbances `|w| ≤ 1/10`. -/
theorem split_gain_uniformly_safe (θ x w : ℚ) (hθ0 : 0 ≤ θ) (hθ2 : θ ≤ 2)
    (hx : |x| ≤ 1) (hw : |w| ≤ 1 / 10) :
    let k : ℚ := if θ ≤ 1 then 1 / 2 else 3 / 2
    |(θ - k) * x + w| ≤ 3 / 5 := by
  dsimp only
  have hgain : |θ - (if θ ≤ 1 then (1 : ℚ) / 2 else 3 / 2)| ≤ 1 / 2 := by
    split_ifs with h
    · rw [abs_le]; constructor <;> linarith
    · push Not at h; rw [abs_le]; constructor <;> linarith
  have hmul : |(θ - (if θ ≤ 1 then (1 : ℚ) / 2 else 3 / 2)) * x| ≤ 1 / 2 := by
    rw [abs_mul]
    calc
      |θ - (if θ ≤ 1 then (1 : ℚ) / 2 else 3 / 2)| * |x|
          ≤ (1 / 2) * 1 := mul_le_mul hgain hx (abs_nonneg x) (by norm_num)
      _ = 1 / 2 := by ring
  calc
    |(θ - (if θ ≤ 1 then (1 : ℚ) / 2 else 3 / 2)) * x + w|
        ≤ |(θ - (if θ ≤ 1 then (1 : ℚ) / 2 else 3 / 2)) * x| + |w| := abs_add_le _ _
    _ ≤ 1 / 2 + 1 / 10 := add_le_add hmul hw
    _ = 3 / 5 := by norm_num

/-! ## 6. Arbitrary-Dimension Switched Instability and Exact Dwell-Time Stabilization -/

/-- First canonical coordinate `0 : Fin (n + 2)` for arbitrary dimension `n + 2 ≥ 2`. -/
def fin0 (n : ℕ) : Fin (n + 2) := ⟨0, by omega⟩

/-- Second canonical coordinate `1 : Fin (n + 2)` for arbitrary dimension `n + 2 ≥ 2`. -/
def fin1 (n : ℕ) : Fin (n + 2) := ⟨1, by omega⟩

private lemma fin0_ne_fin1 (n : ℕ) : fin0 n ≠ fin1 n := by
  intro h
  have := congrArg Fin.val h
  simp [fin0, fin1] at this

/-- Rank-1 upper shear nilpotent `E_{0,1}` on `Fin (n + 2)`. -/
def shearNilpA (n : ℕ) : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ :=
  Matrix.of fun i j => if i = fin0 n ∧ j = fin1 n then 1 else 0

/-- Rank-1 lower shear nilpotent `E_{1,0}` on `Fin (n + 2)`. -/
def shearNilpB (n : ℕ) : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ :=
  Matrix.of fun i j => if i = fin1 n ∧ j = fin0 n then 1 else 0

/-- Arbitrary-dimension (`n + 2 ≥ 2`) switched mode `A_n` embedding the `2 × 2` non-normal
    shear block `[[1/2, 2], [0, 1/2]]` on coordinates `(0, 1)` with contraction `1/2` on
    all remaining `n` coordinates. -/
def embedShearA (n : ℕ) : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ :=
  ((1 : ℚ) / 2) • (1 : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ) + (2 : ℚ) • shearNilpA n

/-- Arbitrary-dimension (`n + 2 ≥ 2`) switched mode `B_n = A_nᵀ`. -/
def embedShearB (n : ℕ) : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ :=
  ((1 : ℚ) / 2) • (1 : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ) + (2 : ℚ) • shearNilpB n

private lemma shearNilpA_sq (n : ℕ) : shearNilpA n * shearNilpA n = 0 := by
  ext i j
  simp only [Matrix.mul_apply, shearNilpA, Matrix.of_apply, Matrix.zero_apply]
  apply Finset.sum_eq_zero
  intro k _
  by_cases h1 : i = fin0 n ∧ k = fin1 n
  · simp [h1, (fin0_ne_fin1 n).symm]
  · simp [h1]

private lemma shearNilpB_sq (n : ℕ) : shearNilpB n * shearNilpB n = 0 := by
  ext i j
  simp only [Matrix.mul_apply, shearNilpB, Matrix.of_apply, Matrix.zero_apply]
  apply Finset.sum_eq_zero
  intro k _
  by_cases h1 : i = fin1 n ∧ k = fin0 n
  · simp [h1, fin0_ne_fin1 n]
  · simp [h1]

private lemma shearNilpB_mul_A (n : ℕ) :
    shearNilpB n * shearNilpA n =
      Matrix.of fun i j => if i = fin1 n ∧ j = fin1 n then 1 else 0 := by
  ext i j
  simp only [Matrix.mul_apply, shearNilpB, shearNilpA, Matrix.of_apply]
  rw [Finset.sum_eq_single (fin0 n)]
  · by_cases hi : i = fin1 n <;> by_cases hj : j = fin1 n <;> simp [hi, hj]
  · intro k _ hk
    simp [hk]
  · intro hmem
    exact (hmem (Finset.mem_univ _)).elim

/-- **Higher-Dimensional Switched Modes Decay Individually (`∀ n ≥ 2`):**
    For every dimension `n + 2 ≥ 2`, `embedShearA n` and `embedShearB n` admit exact
    closed-form powers `(1/2)^t • I + (4 t (1/2)^t) • E_{0,1}` (resp. `E_{1,0}`), and
    every entry of both `(embedShearA n)^t` and `(embedShearB n)^t` converges to `0` in `ℝ`
    as `t → ∞`. -/
theorem highdim_switched_individual_decay (n : ℕ) :
    (∀ t : ℕ, (embedShearA n) ^ t =
        (((1 : ℚ) / 2) ^ t) • (1 : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ) +
        (4 * (t : ℚ) * ((1 : ℚ) / 2) ^ t) • shearNilpA n) ∧
    (∀ t : ℕ, (embedShearB n) ^ t =
        (((1 : ℚ) / 2) ^ t) • (1 : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ) +
        (4 * (t : ℚ) * ((1 : ℚ) / 2) ^ t) • shearNilpB n) ∧
    (∀ i j : Fin (n + 2),
        Tendsto (fun t : ℕ => (((embedShearA n) ^ t) i j : ℝ)) atTop (nhds 0)) ∧
    (∀ i j : Fin (n + 2),
        Tendsto (fun t : ℕ => (((embedShearB n) ^ t) i j : ℝ)) atTop (nhds 0)) := by
  have hpowA : ∀ t : ℕ, (embedShearA n) ^ t =
      (((1 : ℚ) / 2) ^ t) • (1 : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ) +
      (4 * (t : ℚ) * ((1 : ℚ) / 2) ^ t) • shearNilpA n := by
    intro t
    induction t with
    | zero => simp
    | succ t ih =>
      rw [pow_succ, ih, embedShearA]
      simp only [add_mul, mul_add, smul_mul_assoc, mul_smul_comm, smul_add, one_mul, mul_one,
        shearNilpA_sq n, smul_zero, add_zero]
      rw [add_assoc, smul_smul, smul_smul, smul_smul, ← add_smul]
      congr 1
      · congr 1; rw [pow_succ]; ring
      · congr 1; push_cast; rw [pow_succ]; ring
  have hpowB : ∀ t : ℕ, (embedShearB n) ^ t =
      (((1 : ℚ) / 2) ^ t) • (1 : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ) +
      (4 * (t : ℚ) * ((1 : ℚ) / 2) ^ t) • shearNilpB n := by
    intro t
    induction t with
    | zero => simp
    | succ t ih =>
      rw [pow_succ, ih, embedShearB]
      simp only [add_mul, mul_add, smul_mul_assoc, mul_smul_comm, smul_add, one_mul, mul_one,
        shearNilpB_sq n, smul_zero, add_zero]
      rw [add_assoc, smul_smul, smul_smul, smul_smul, ← add_smul]
      congr 1
      · congr 1; rw [pow_succ]; ring
      · congr 1; push_cast; rw [pow_succ]; ring
  have hhalf : Tendsto (fun t : ℕ => ((1 : ℝ) / 2) ^ t) atTop (nhds 0) :=
    tendsto_pow_atTop_nhds_zero_of_lt_one (by norm_num) (by norm_num)
  have hnhalf : Tendsto (fun t : ℕ => (4 : ℝ) * (t : ℝ) * ((1 : ℝ) / 2) ^ t) atTop (nhds 0) := by
    have h1 : Tendsto (fun t : ℕ => (t : ℝ) * ((1 : ℝ) / 2) ^ t) atTop (nhds 0) := by
      simpa [pow_one] using tendsto_self_mul_const_pow_of_lt_one (r := (1 : ℝ) / 2) (by norm_num) (by norm_num)
    simpa [mul_assoc] using h1.const_mul (4 : ℝ)
  refine ⟨hpowA, hpowB, ?_, ?_⟩
  · intro i j
    have hfun : (fun t : ℕ => (((embedShearA n) ^ t) i j : ℝ)) =
        fun t : ℕ =>
          (if i = j then ((1 : ℝ) / 2) ^ t else 0) +
          (if i = fin0 n ∧ j = fin1 n then (4 : ℝ) * (t : ℝ) * ((1 : ℝ) / 2) ^ t else 0) := by
      funext t
      rw [hpowA t]
      simp only [Matrix.add_apply, Matrix.smul_apply, Matrix.one_apply, shearNilpA,
        Matrix.of_apply, smul_eq_mul, Rat.cast_add, Rat.cast_mul, Rat.cast_pow,
        Rat.cast_natCast, Rat.cast_ofNat, Rat.cast_div, Rat.cast_one]
      split_ifs <;> simp
    rw [hfun]
    have h1 : Tendsto (fun t : ℕ => if i = j then ((1 : ℝ) / 2) ^ t else 0) atTop (nhds 0) := by
      split_ifs
      · exact hhalf
      · exact tendsto_const_nhds
    have h2 : Tendsto (fun t : ℕ => if i = fin0 n ∧ j = fin1 n then (4 : ℝ) * (t : ℝ) * ((1 : ℝ) / 2) ^ t else 0) atTop (nhds 0) := by
      split_ifs
      · exact hnhalf
      · exact tendsto_const_nhds
    simpa using h1.add h2
  · intro i j
    have hfun : (fun t : ℕ => (((embedShearB n) ^ t) i j : ℝ)) =
        fun t : ℕ =>
          (if i = j then ((1 : ℝ) / 2) ^ t else 0) +
          (if i = fin1 n ∧ j = fin0 n then (4 : ℝ) * (t : ℝ) * ((1 : ℝ) / 2) ^ t else 0) := by
      funext t
      rw [hpowB t]
      simp only [Matrix.add_apply, Matrix.smul_apply, Matrix.one_apply, shearNilpB,
        Matrix.of_apply, smul_eq_mul, Rat.cast_add, Rat.cast_mul, Rat.cast_pow,
        Rat.cast_natCast, Rat.cast_ofNat, Rat.cast_div, Rat.cast_one]
      split_ifs <;> simp
    rw [hfun]
    have h1 : Tendsto (fun t : ℕ => if i = j then ((1 : ℝ) / 2) ^ t else 0) atTop (nhds 0) := by
      split_ifs
      · exact hhalf
      · exact tendsto_const_nhds
    have h2 : Tendsto (fun t : ℕ => if i = fin1 n ∧ j = fin0 n then (4 : ℝ) * (t : ℝ) * ((1 : ℝ) / 2) ^ t else 0) atTop (nhds 0) := by
      split_ifs
      · exact hnhalf
      · exact tendsto_const_nhds
    simpa using h1.add h2

/-- **Higher-Dimensional Switched-Instability Exponential Blowup (`∀ n ≥ 2`):**
    For every dimension `n + 2 ≥ 2` and every `t : ℕ`, although both `embedShearA n` and
    `embedShearB n` decay individually to `0`, their alternating product
    `embedShearB n * embedShearA n` preserves the nonnegative orthant and blows up
    exponentially along coordinate `1`:
    `((B_n * A_n)^t * v) (fin1 n) ≥ (17/4)^t * v (fin1 n)` and
    `((B_n * A_n)^t) (fin1 n) (fin1 n) ≥ (17/4)^t ≥ 4^t`. -/
theorem highdim_switched_instability_blowup (n t : ℕ) :
    (∀ v : Fin (n + 2) → ℚ, (∀ i, 0 ≤ v i) →
      (∀ i, 0 ≤ ((embedShearB n * embedShearA n) ^ t).mulVec v i) ∧
      ((17 : ℚ) / 4) ^ t * v (fin1 n) ≤
        ((embedShearB n * embedShearA n) ^ t).mulVec v (fin1 n)) ∧
    ((4 : ℚ) ^ t ≤ ((embedShearB n * embedShearA n) ^ t) (fin1 n) (fin1 n) ∧
     ((17 : ℚ) / 4) ^ t ≤ ((embedShearB n * embedShearA n) ^ t) (fin1 n) (fin1 n)) := by
  have hBA_eq : embedShearB n * embedShearA n =
      ((1 : ℚ) / 4) • (1 : Matrix (Fin (n + 2)) (Fin (n + 2)) ℚ) +
      shearNilpA n + shearNilpB n +
      (4 : ℚ) • (Matrix.of fun i j => if i = fin1 n ∧ j = fin1 n then (1 : ℚ) else 0) := by
    rw [embedShearB, embedShearA]
    simp only [add_mul, mul_add, smul_mul_assoc, mul_smul_comm, one_mul, mul_one,
      shearNilpB_mul_A n]
    ext i j
    simp only [Matrix.add_apply, Matrix.smul_apply, Matrix.one_apply, shearNilpA, shearNilpB,
      Matrix.of_apply, smul_eq_mul]
    ring
  have hBA_nonneg : ∀ i j : Fin (n + 2), 0 ≤ (embedShearB n * embedShearA n) i j := by
    intro i j
    rw [hBA_eq]
    simp only [Matrix.add_apply, Matrix.smul_apply, Matrix.one_apply, shearNilpA, shearNilpB,
      Matrix.of_apply, smul_eq_mul]
    have h1 : (0 : ℚ) ≤ (1 / 4) * (if i = j then 1 else 0) := by split_ifs <;> norm_num
    have h2 : (0 : ℚ) ≤ (if i = fin0 n ∧ j = fin1 n then 1 else 0) := by split_ifs <;> norm_num
    have h3 : (0 : ℚ) ≤ (if i = fin1 n ∧ j = fin0 n then 1 else 0) := by split_ifs <;> norm_num
    have h4 : (0 : ℚ) ≤ 4 * (if i = fin1 n ∧ j = fin1 n then 1 else 0) := by split_ifs <;> norm_num
    linarith
  have hBA_11 : (embedShearB n * embedShearA n) (fin1 n) (fin1 n) = 17 / 4 := by
    rw [hBA_eq]
    have hne : fin1 n ≠ fin0 n := (fin0_ne_fin1 n).symm
    simp only [Matrix.add_apply, Matrix.smul_apply, Matrix.one_apply, shearNilpA, shearNilpB,
      Matrix.of_apply, smul_eq_mul, hne, false_and, and_false, ↓reduceIte]
    norm_num
  have hcone : ∀ m : ℕ, ∀ v : Fin (n + 2) → ℚ, (∀ i, 0 ≤ v i) →
      (∀ i, 0 ≤ ((embedShearB n * embedShearA n) ^ m).mulVec v i) ∧
      ((17 : ℚ) / 4) ^ m * v (fin1 n) ≤
        ((embedShearB n * embedShearA n) ^ m).mulVec v (fin1 n) := by
    intro m
    induction m with
    | zero =>
      intro v hv
      simp [hv]
    | succ m ih =>
      intro v hv
      rcases ih v hv with ⟨hw_nn, hw_ge⟩
      set w := ((embedShearB n * embedShearA n) ^ m).mulVec v with hw
      have hpow : ((embedShearB n * embedShearA n) ^ (m + 1)).mulVec v =
          (embedShearB n * embedShearA n).mulVec w := by
        rw [pow_succ', Matrix.mulVec_mulVec]
      rw [hpow]
      constructor
      · intro i
        simp only [Matrix.mulVec, dotProduct]
        exact Finset.sum_nonneg fun j _ => mul_nonneg (hBA_nonneg i j) (hw_nn j)
      · simp only [Matrix.mulVec, dotProduct]
        have hterm :
            (embedShearB n * embedShearA n) (fin1 n) (fin1 n) * w (fin1 n) ≤
              ∑ j : Fin (n + 2), (embedShearB n * embedShearA n) (fin1 n) j * w j :=
          Finset.single_le_sum (fun j _ => mul_nonneg (hBA_nonneg (fin1 n) j) (hw_nn j))
            (Finset.mem_univ (fin1 n))
        rw [hBA_11] at hterm
        calc
          ((17 : ℚ) / 4) ^ (m + 1) * v (fin1 n)
              = (17 / 4) * (((17 : ℚ) / 4) ^ m * v (fin1 n)) := by rw [pow_succ']; ring
          _ ≤ (17 / 4) * w (fin1 n) := mul_le_mul_of_nonneg_left hw_ge (by norm_num)
          _ ≤ ∑ j : Fin (n + 2), (embedShearB n * embedShearA n) (fin1 n) j * w j := hterm
  refine ⟨hcone t, ?_⟩
  let e1 : Fin (n + 2) → ℚ := fun i => if i = fin1 n then 1 else 0
  have he1_nn : ∀ i, 0 ≤ e1 i := fun i => by simp only [e1]; split_ifs <;> norm_num
  have h1 := (hcone t e1 he1_nn).2
  have hentry : ((embedShearB n * embedShearA n) ^ t).mulVec e1 (fin1 n) =
      ((embedShearB n * embedShearA n) ^ t) (fin1 n) (fin1 n) := by
    simp only [Matrix.mulVec, dotProduct, e1]
    rw [Finset.sum_eq_single (fin1 n)]
    · simp
    · intro j _ hj; simp [hj]
    · intro hmem; exact (hmem (Finset.mem_univ _)).elim
  have h17 : ((17 : ℚ) / 4) ^ t ≤ ((embedShearB n * embedShearA n) ^ t) (fin1 n) (fin1 n) := by
    simpa [hentry, e1] using h1
  have h4 : (4 : ℚ) ^ t ≤ ((17 : ℚ) / 4) ^ t :=
    pow_le_pow_left₀ (by norm_num) (by norm_num) t
  exact ⟨le_trans h4 h17, h17⟩

/-- **Dwell Time `τ = 4` Still Diverges Exponentially:**
    For the canonical pair `(switchedA, switchedB)`, holding each mode for `τ = 4` steps
    still fails to stabilize switching: `B^4 * A^4 = [[1/256, 1/16], [1/16, 257/256]]`,
    preserving the nonnegative orthant and diverging exponentially as `((B^4 A^4)^k)_{1,1} ≥ (257/256)^k`. -/
theorem switched_dwell_four_still_diverges (k : ℕ) :
    switchedB ^ 4 * switchedA ^ 4 = !![1 / 256, 1 / 16; 1 / 16, 257 / 256] ∧
    (∀ v : Fin 2 → ℚ, 0 ≤ v 0 → 0 ≤ v 1 →
      0 ≤ ((switchedB ^ 4 * switchedA ^ 4) ^ k).mulVec v 0 ∧
      ((257 : ℚ) / 256) ^ k * v 1 ≤ ((switchedB ^ 4 * switchedA ^ 4) ^ k).mulVec v 1) ∧
    ((257 : ℚ) / 256) ^ k ≤ ((switchedB ^ 4 * switchedA ^ 4) ^ k) 1 1 := by
  have hB4A4 : switchedB ^ 4 * switchedA ^ 4 = !![1 / 256, 1 / 16; 1 / 16, 257 / 256] := by
    rw [switchedB_pow_exact 4, switchedA_pow_exact 4]
    ext i j
    fin_cases i <;> fin_cases j <;>
      simp [Matrix.mul_apply, Fin.sum_univ_two] <;> norm_num
  have hcone : ∀ m : ℕ, ∀ v : Fin 2 → ℚ, 0 ≤ v 0 → 0 ≤ v 1 →
      0 ≤ ((switchedB ^ 4 * switchedA ^ 4) ^ m).mulVec v 0 ∧
      ((257 : ℚ) / 256) ^ m * v 1 ≤ ((switchedB ^ 4 * switchedA ^ 4) ^ m).mulVec v 1 := by
    intro m
    induction m with
    | zero => intro v hv0 hv1; simp [hv0]
    | succ m ih =>
      intro v hv0 hv1
      have ihm := ih v hv0 hv1
      set w := ((switchedB ^ 4 * switchedA ^ 4) ^ m).mulVec v with hw
      have hw0 : 0 ≤ w 0 := ihm.1
      have hw1ge : ((257 : ℚ) / 256) ^ m * v 1 ≤ w 1 := ihm.2
      have hpow : ((switchedB ^ 4 * switchedA ^ 4) ^ (m + 1)).mulVec v =
          (switchedB ^ 4 * switchedA ^ 4).mulVec w := by
        rw [pow_succ', Matrix.mulVec_mulVec]
      rw [hpow, hB4A4]
      constructor
      · simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two]
        have hw1 : 0 ≤ w 1 := le_trans (by positivity) hw1ge
        nlinarith
      · simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two, pow_succ']
        nlinarith
  refine ⟨hB4A4, hcone k, ?_⟩
  have he1 := (hcone k ![0, 1] (by norm_num) (by norm_num)).2
  have hentry : ((switchedB ^ 4 * switchedA ^ 4) ^ k).mulVec ![0, 1] 1 =
      ((switchedB ^ 4 * switchedA ^ 4) ^ k) 1 1 := by
    simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two]
  simpa [hentry] using he1

/-- Rational `ℓ_∞` vector norm on `ℚ^2`. -/
def vecInfNorm2 (v : Fin 2 → ℚ) : ℚ :=
  max |v 0| |v 1|

/-- Product matrix of an arbitrary dwell-time switching schedule `sched : List (Bool × ℕ)`
    over `(switchedA, switchedB)` (`true` = `switchedA ^ τ`, `false` = `switchedB ^ τ`). -/
def dwellScheduleMat : List (Bool × ℕ) → Matrix (Fin 2) (Fin 2) ℚ
  | [] => 1
  | (mode, τ) :: rest =>
      (if mode then switchedA ^ τ else switchedB ^ τ) * dwellScheduleMat rest

private lemma dwell_five_factor_bound (τ : ℕ) (hτ : 5 ≤ τ) :
    (1 + 4 * (τ : ℚ)) * ((1 : ℚ) / 2) ^ τ ≤ 21 / 32 := by
  obtain ⟨m, rfl⟩ := Nat.exists_eq_add_of_le hτ
  clear hτ
  induction m with
  | zero => norm_num
  | succ m ih =>
    have hstep : (1 + 4 * ((5 + (m + 1) : ℕ) : ℚ)) * ((1 : ℚ) / 2) ^ (5 + (m + 1)) ≤
        (1 + 4 * ((5 + m : ℕ) : ℚ)) * ((1 : ℚ) / 2) ^ (5 + m) := by
      rw [show 5 + (m + 1) = (5 + m) + 1 by omega, pow_succ]
      have hpos : (0 : ℚ) ≤ ((1 : ℚ) / 2) ^ (5 + m) := by positivity
      have hlin : (1 + 4 * (((5 + m) + 1 : ℕ) : ℚ)) * (1 / 2) ≤ 1 + 4 * ((5 + m : ℕ) : ℚ) := by
        push_cast
        linarith
      nlinarith
    exact le_trans hstep ih

private lemma switched_dwell_five_step_contraction (mode : Bool) (τ : ℕ) (hτ : 5 ≤ τ)
    (v : Fin 2 → ℚ) :
    vecInfNorm2 ((if mode then switchedA ^ τ else switchedB ^ τ).mulVec v) ≤
      (21 / 32) * vecInfNorm2 v := by
  have hfac := dwell_five_factor_bound τ hτ
  have hv0 : |v 0| ≤ vecInfNorm2 v := le_max_left _ _
  have hv1 : |v 1| ≤ vecInfNorm2 v := le_max_right _ _
  have hvnn : 0 ≤ vecInfNorm2 v := le_trans (abs_nonneg _) hv0
  have hhalf_nn : (0 : ℚ) ≤ ((1 : ℚ) / 2) ^ τ := by positivity
  have h4τ_nn : (0 : ℚ) ≤ 4 * (τ : ℚ) * ((1 : ℚ) / 2) ^ τ := by positivity
  have hrow_le : ((1 : ℚ) / 2) ^ τ ≤ 21 / 32 := by
    have h1 : ((1 : ℚ) / 2) ^ τ ≤ (1 + 4 * (τ : ℚ)) * ((1 : ℚ) / 2) ^ τ := by
      have : (0 : ℚ) ≤ 4 * (τ : ℚ) * ((1 : ℚ) / 2) ^ τ := h4τ_nn
      nlinarith
    exact le_trans h1 hfac
  cases mode
  · -- mode = false : switchedB ^ τ
    simp only [Bool.false_eq_true, ↓reduceIte, switchedB_pow_exact τ, vecInfNorm2]
    apply max_le
    · simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_two, Matrix.of_apply,
        Matrix.cons_val_zero, Matrix.cons_val_one, zero_mul, add_zero]
      rw [abs_mul, abs_of_nonneg hhalf_nn]
      exact mul_le_mul hrow_le hv0 (abs_nonneg _) (by norm_num)
    · simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_two, Matrix.of_apply,
        Matrix.cons_val_zero, Matrix.cons_val_one]
      calc
        |4 * (τ : ℚ) * (1 / 2) ^ τ * v 0 + (1 / 2) ^ τ * v 1|
            ≤ |4 * (τ : ℚ) * (1 / 2) ^ τ * v 0| + |(1 / 2) ^ τ * v 1| := abs_add_le _ _
        _ = 4 * (τ : ℚ) * (1 / 2) ^ τ * |v 0| + (1 / 2) ^ τ * |v 1| := by
            rw [abs_mul (4 * (τ : ℚ) * (1 / 2) ^ τ) (v 0), abs_mul ((1 / 2) ^ τ) (v 1),
              abs_of_nonneg h4τ_nn, abs_of_nonneg hhalf_nn]
        _ ≤ 4 * (τ : ℚ) * (1 / 2) ^ τ * vecInfNorm2 v + (1 / 2) ^ τ * vecInfNorm2 v := by
            exact add_le_add (mul_le_mul_of_nonneg_left hv0 h4τ_nn)
              (mul_le_mul_of_nonneg_left hv1 hhalf_nn)
        _ = (1 + 4 * (τ : ℚ)) * ((1 : ℚ) / 2) ^ τ * vecInfNorm2 v := by ring
        _ ≤ (21 / 32) * vecInfNorm2 v := mul_le_mul_of_nonneg_right hfac hvnn
  · -- mode = true : switchedA ^ τ
    simp only [↓reduceIte, switchedA_pow_exact τ, vecInfNorm2]
    apply max_le
    · simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_two, Matrix.of_apply,
        Matrix.cons_val_zero, Matrix.cons_val_one]
      calc
        |(1 / 2) ^ τ * v 0 + 4 * (τ : ℚ) * (1 / 2) ^ τ * v 1|
            ≤ |(1 / 2) ^ τ * v 0| + |4 * (τ : ℚ) * (1 / 2) ^ τ * v 1| := abs_add_le _ _
        _ = (1 / 2) ^ τ * |v 0| + 4 * (τ : ℚ) * (1 / 2) ^ τ * |v 1| := by
            rw [abs_mul ((1 / 2) ^ τ) (v 0), abs_mul (4 * (τ : ℚ) * (1 / 2) ^ τ) (v 1),
              abs_of_nonneg hhalf_nn, abs_of_nonneg h4τ_nn]
        _ ≤ (1 / 2) ^ τ * vecInfNorm2 v + 4 * (τ : ℚ) * (1 / 2) ^ τ * vecInfNorm2 v := by
            exact add_le_add (mul_le_mul_of_nonneg_left hv0 hhalf_nn)
              (mul_le_mul_of_nonneg_left hv1 h4τ_nn)
        _ = (1 + 4 * (τ : ℚ)) * ((1 : ℚ) / 2) ^ τ * vecInfNorm2 v := by ring
        _ ≤ (21 / 32) * vecInfNorm2 v := mul_le_mul_of_nonneg_right hfac hvnn
    · simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_two, Matrix.of_apply,
        Matrix.cons_val_zero, Matrix.cons_val_one, zero_mul, zero_add]
      rw [abs_mul, abs_of_nonneg hhalf_nn]
      exact mul_le_mul hrow_le hv1 (abs_nonneg _) (by norm_num)

/-- **Sharp Dwell-Time Global Contraction at `τ_* = 5`:**
    Whenever every segment `(mode, τ)` of an arbitrary switching schedule `sched` dwells
    for at least `τ ≥ 5` steps, the closed-loop trajectory of `(switchedA, switchedB)`
    strictly contracts in `ℓ_∞` norm by at least `(21 / 32) ^ sched.length`. Together with
    `switched_dwell_four_still_diverges`, this establishes `τ_* = 5` as the exact sharp
    minimum stabilizing dwell time. -/
theorem switched_dwell_five_global_contraction (sched : List (Bool × ℕ))
    (hdwell : ∀ seg ∈ sched, 5 ≤ seg.2) (v : Fin 2 → ℚ) :
    vecInfNorm2 ((dwellScheduleMat sched).mulVec v) ≤
      ((21 : ℚ) / 32) ^ sched.length * vecInfNorm2 v := by
  induction sched with
  | nil => simp [dwellScheduleMat]
  | cons seg rest ih =>
    rcases seg with ⟨mode, τ⟩
    have hτ : 5 ≤ τ := hdwell (mode, τ) List.mem_cons_self
    have hrest : ∀ s ∈ rest, 5 ≤ s.2 := fun s hs => hdwell s (List.mem_cons_of_mem _ hs)
    simp only [dwellScheduleMat, List.length_cons, pow_succ']
    rw [← Matrix.mulVec_mulVec]
    calc
      vecInfNorm2 ((if mode then switchedA ^ τ else switchedB ^ τ).mulVec ((dwellScheduleMat rest).mulVec v))
          ≤ (21 / 32) * vecInfNorm2 ((dwellScheduleMat rest).mulVec v) :=
            switched_dwell_five_step_contraction mode τ hτ _
      _ ≤ (21 / 32) * (((21 : ℚ) / 32) ^ rest.length * vecInfNorm2 v) :=
            mul_le_mul_of_nonneg_left (ih hrest) (by norm_num)
      _ = (21 / 32) * ((21 : ℚ) / 32) ^ rest.length * vecInfNorm2 v := by ring

/-- Parametric real `2 × 2` Schur-stable Jordan shear mode `A(ρ, s) = [[ρ, s], [0, ρ]]`. -/
def jordanShearA (ρ s : ℝ) : Matrix (Fin 2) (Fin 2) ℝ :=
  !![ρ, s; 0, ρ]

/-- Parametric real `2 × 2` Schur-stable Jordan shear mode `B(ρ, s) = [[ρ, 0], [s, ρ]]`. -/
def jordanShearB (ρ s : ℝ) : Matrix (Fin 2) (Fin 2) ℝ :=
  !![ρ, 0; s, ρ]

/-- Real `ℓ_∞` vector norm on `ℝ^2`. -/
noncomputable def vecInfNorm2R (v : Fin 2 → ℝ) : ℝ :=
  max |v 0| |v 1|

/-- Product matrix of an arbitrary dwell-time schedule over `(jordanShearA ρ s, jordanShearB ρ s)`. -/
def jordanScheduleMat (ρ s : ℝ) : List (Bool × ℕ) → Matrix (Fin 2) (Fin 2) ℝ
  | [] => 1
  | (mode, τ) :: rest =>
      (if mode then jordanShearA ρ s ^ τ else jordanShearB ρ s ^ τ) * jordanScheduleMat ρ s rest

private lemma jordanShearA_pow (ρ s : ℝ) (τ : ℕ) (hτ : 1 ≤ τ) :
    jordanShearA ρ s ^ τ = !![ρ ^ τ, (τ : ℝ) * s * ρ ^ (τ - 1); 0, ρ ^ τ] := by
  obtain ⟨m, rfl⟩ := Nat.exists_eq_add_of_le hτ
  clear hτ
  induction m with
  | zero =>
    ext i j
    fin_cases i <;> fin_cases j <;> simp [jordanShearA]
  | succ m ih =>
    have h1 : 1 + (m + 1) = (1 + m) + 1 := by omega
    rw [h1, pow_succ, ih]
    ext i j
    fin_cases i <;> fin_cases j <;>
      simp [jordanShearA, Matrix.mul_apply, Fin.sum_univ_two, pow_succ]
    · rw [add_comm 1 m, pow_succ]
      ring

private lemma jordanShearB_pow (ρ s : ℝ) (τ : ℕ) (hτ : 1 ≤ τ) :
    jordanShearB ρ s ^ τ = !![ρ ^ τ, 0; (τ : ℝ) * s * ρ ^ (τ - 1), ρ ^ τ] := by
  obtain ⟨m, rfl⟩ := Nat.exists_eq_add_of_le hτ
  clear hτ
  induction m with
  | zero =>
    ext i j
    fin_cases i <;> fin_cases j <;> simp [jordanShearB]
  | succ m ih =>
    have h1 : 1 + (m + 1) = (1 + m) + 1 := by omega
    rw [h1, pow_succ, ih]
    ext i j
    fin_cases i <;> fin_cases j <;>
      simp [jordanShearB, Matrix.mul_apply, Fin.sum_univ_two, pow_succ]
    · rw [add_comm 1 m, pow_succ]
      ring

/-- **General Dwell-Time Stabilization Theorem:**
    For EVERY Schur contraction rate `ρ ∈ (0, 1)` and EVERY arbitrary shear strength `s ≥ 0`
    (no matter how violently `B(ρ, s) A(ρ, s)` blows up under fast switching!), there exists
    a finite minimum dwell time `τ_d ≥ 1` such that EVERY arbitrary switching schedule with
    segment durations `τ ≥ τ_d` globally contracts every state in `ℓ_∞` norm by `(1/2)^L`. -/
theorem general_dwell_time_stabilization {ρ s : ℝ} (hρ0 : 0 < ρ) (hρ1 : ρ < 1) (hs : 0 ≤ s) :
    ∃ τ_d : ℕ, 1 ≤ τ_d ∧
      ∀ (sched : List (Bool × ℕ)), (∀ seg ∈ sched, τ_d ≤ seg.2) →
        ∀ v : Fin 2 → ℝ,
          vecInfNorm2R ((jordanScheduleMat ρ s sched).mulVec v) ≤
            ((1 : ℝ) / 2) ^ sched.length * vecInfNorm2R v := by
  have h1 : Tendsto (fun τ : ℕ => ρ ^ τ) atTop (nhds 0) :=
    tendsto_pow_atTop_nhds_zero_of_lt_one (le_of_lt hρ0) hρ1
  have h2 : Tendsto (fun τ : ℕ => (τ : ℝ) * ρ ^ τ) atTop (nhds 0) := by
    simpa [pow_one] using tendsto_self_mul_const_pow_of_lt_one (le_of_lt hρ0) hρ1
  have hsum : Tendsto (fun τ : ℕ => ρ ^ τ + (s / ρ) * ((τ : ℝ) * ρ ^ τ)) atTop (nhds 0) := by
    simpa using h1.add (h2.const_mul (s / ρ))
  have hev : ∀ᶠ τ : ℕ in atTop, ρ ^ τ + (s / ρ) * ((τ : ℝ) * ρ ^ τ) < 1 / 2 :=
    hsum.eventually (gt_mem_nhds (by norm_num : (0 : ℝ) < 1 / 2))
  rw [Filter.eventually_atTop] at hev
  rcases hev with ⟨N, hN⟩
  refine ⟨max 1 N, le_max_left 1 N, ?_⟩
  have hstep : ∀ (mode : Bool) (τ : ℕ), max 1 N ≤ τ → ∀ v : Fin 2 → ℝ,
      vecInfNorm2R ((if mode then jordanShearA ρ s ^ τ else jordanShearB ρ s ^ τ).mulVec v) ≤
        (1 / 2) * vecInfNorm2R v := by
    intro mode τ hτ v
    have hτ1 : 1 ≤ τ := le_trans (le_max_left 1 N) hτ
    have hτN : N ≤ τ := le_trans (le_max_right 1 N) hτ
    have hbound : ρ ^ τ + (τ : ℝ) * s * ρ ^ (τ - 1) ≤ 1 / 2 := by
      have hpow_eq : ρ ^ τ = ρ * ρ ^ (τ - 1) := by
        conv_lhs => rw [← Nat.sub_add_cancel hτ1, pow_succ']
      have hterm_eq : (τ : ℝ) * s * ρ ^ (τ - 1) = (s / ρ) * ((τ : ℝ) * ρ ^ τ) := by
        rw [hpow_eq]
        field_simp [ne_of_gt hρ0]
      rw [hterm_eq]
      exact le_of_lt (hN τ hτN)
    have hρpow_nn : 0 ≤ ρ ^ τ := pow_nonneg (le_of_lt hρ0) τ
    have hshear_nn : 0 ≤ (τ : ℝ) * s * ρ ^ (τ - 1) := by positivity
    have hρpow_le : ρ ^ τ ≤ 1 / 2 := by linarith
    have hv0 : |v 0| ≤ vecInfNorm2R v := le_max_left _ _
    have hv1 : |v 1| ≤ vecInfNorm2R v := le_max_right _ _
    have hvnn : 0 ≤ vecInfNorm2R v := le_trans (abs_nonneg _) hv0
    cases mode
    · simp only [Bool.false_eq_true, ↓reduceIte, jordanShearB_pow ρ s τ hτ1, vecInfNorm2R]
      apply max_le
      · simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_two, Matrix.of_apply,
          Matrix.cons_val_zero, Matrix.cons_val_one, zero_mul, add_zero]
        rw [abs_mul, abs_of_nonneg hρpow_nn]
        exact mul_le_mul hρpow_le hv0 (abs_nonneg _) (by norm_num)
      · simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_two, Matrix.of_apply,
          Matrix.cons_val_zero, Matrix.cons_val_one]
        calc
          |(τ : ℝ) * s * ρ ^ (τ - 1) * v 0 + ρ ^ τ * v 1|
              ≤ |(τ : ℝ) * s * ρ ^ (τ - 1) * v 0| + |ρ ^ τ * v 1| := abs_add_le _ _
          _ = (τ : ℝ) * s * ρ ^ (τ - 1) * |v 0| + ρ ^ τ * |v 1| := by
              rw [abs_mul ((τ : ℝ) * s * ρ ^ (τ - 1)) (v 0), abs_mul (ρ ^ τ) (v 1),
                abs_of_nonneg hshear_nn, abs_of_nonneg hρpow_nn]
          _ ≤ (τ : ℝ) * s * ρ ^ (τ - 1) * vecInfNorm2R v + ρ ^ τ * vecInfNorm2R v :=
              add_le_add (mul_le_mul_of_nonneg_left hv0 hshear_nn)
                (mul_le_mul_of_nonneg_left hv1 hρpow_nn)
          _ = (ρ ^ τ + (τ : ℝ) * s * ρ ^ (τ - 1)) * vecInfNorm2R v := by ring
          _ ≤ (1 / 2) * vecInfNorm2R v := mul_le_mul_of_nonneg_right hbound hvnn
    · simp only [↓reduceIte, jordanShearA_pow ρ s τ hτ1, vecInfNorm2R]
      apply max_le
      · simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_two, Matrix.of_apply,
          Matrix.cons_val_zero, Matrix.cons_val_one]
        calc
          |ρ ^ τ * v 0 + (τ : ℝ) * s * ρ ^ (τ - 1) * v 1|
              ≤ |ρ ^ τ * v 0| + |(τ : ℝ) * s * ρ ^ (τ - 1) * v 1| := abs_add_le _ _
          _ = ρ ^ τ * |v 0| + (τ : ℝ) * s * ρ ^ (τ - 1) * |v 1| := by
              rw [abs_mul (ρ ^ τ) (v 0), abs_mul ((τ : ℝ) * s * ρ ^ (τ - 1)) (v 1),
                abs_of_nonneg hρpow_nn, abs_of_nonneg hshear_nn]
          _ ≤ ρ ^ τ * vecInfNorm2R v + (τ : ℝ) * s * ρ ^ (τ - 1) * vecInfNorm2R v :=
              add_le_add (mul_le_mul_of_nonneg_left hv0 hρpow_nn)
                (mul_le_mul_of_nonneg_left hv1 hshear_nn)
          _ = (ρ ^ τ + (τ : ℝ) * s * ρ ^ (τ - 1)) * vecInfNorm2R v := by ring
          _ ≤ (1 / 2) * vecInfNorm2R v := mul_le_mul_of_nonneg_right hbound hvnn
      · simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_two, Matrix.of_apply,
          Matrix.cons_val_zero, Matrix.cons_val_one, zero_mul, zero_add]
        rw [abs_mul, abs_of_nonneg hρpow_nn]
        exact mul_le_mul hρpow_le hv1 (abs_nonneg _) (by norm_num)
  intro sched hdwell v
  induction sched with
  | nil => simp [jordanScheduleMat]
  | cons seg rest ih =>
    rcases seg with ⟨mode, τ⟩
    have hτ : max 1 N ≤ τ := hdwell (mode, τ) List.mem_cons_self
    have hrest : ∀ s ∈ rest, max 1 N ≤ s.2 := fun s hs => hdwell s (List.mem_cons_of_mem _ hs)
    simp only [jordanScheduleMat, List.length_cons, pow_succ']
    rw [← Matrix.mulVec_mulVec]
    calc
      vecInfNorm2R ((if mode then jordanShearA ρ s ^ τ else jordanShearB ρ s ^ τ).mulVec ((jordanScheduleMat ρ s rest).mulVec v))
          ≤ (1 / 2) * vecInfNorm2R ((jordanScheduleMat ρ s rest).mulVec v) := hstep mode τ hτ _
      _ ≤ (1 / 2) * (((1 : ℝ) / 2) ^ rest.length * vecInfNorm2R v) :=
            mul_le_mul_of_nonneg_left (ih hrest) (by norm_num)
      _ = (1 / 2) * ((1 : ℝ) / 2) ^ rest.length * vecInfNorm2R v := by ring

/-! ## 7. Full-Information vs. Imperfect-Information Viability Kernel Separation -/

/-- Full-information refinement of an imperfect-information safety game `G`:
    every observation reveals the exact physical state `x` alongside the original
    report `o`, leaving legality and physical transitions unchanged. -/
def fullInfoGame {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act) :
    ImperfectInfoSafetyGame State Inst (State × Obs) Act where
  safe := G.safe
  obsRel x d xo := xo.1 = x ∧ G.obsRel x d xo.2
  legal x d xo u := G.legal x d xo.2 u
  step x d xo u x' := G.step x d xo.2 u x'

/-- **Full-Information Viability Dominance (`W_∞^{obs} ⊆ W_∞^{full}`):**
    For EVERY imperfect-information safety game `G`, every winning belief set under partial
    observation remains winning under full state information:
    `safetyKernel G ⊆ safetyKernel (fullInfoGame G)`. -/
theorem safety_kernel_full_info_dominates {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act) :
    safetyKernel G ⊆ safetyKernel (fullInfoGame G) := by
  apply safety_kernel_greatest (fullInfoGame G) (safetyKernel G)
  intro B hB
  have hBpre : B ∈ safetyPre G (safetyKernel G) := by
    rwa [safety_kernel_invariant G]
  rcases hBpre with ⟨hne, hsafe, d, hd⟩
  refine ⟨hne, hsafe, d, ?_⟩
  rintro ⟨x₀, o⟩ ho
  have hObsSub : beliefObs (fullInfoGame G) B d (x₀, o) ⊆ beliefObs G B d o := by
    intro x hx
    exact ⟨hx.1, hx.2.2⟩
  have hoG : (beliefObs G B d o).Nonempty := ho.mono hObsSub
  rcases hd o hoG with ⟨u, hleg, hpost⟩
  refine ⟨u, fun x hx => hleg x (hObsSub hx), ?_⟩
  intro hPostNe
  have hPostSub : beliefPost (fullInfoGame G) B d (x₀, o) u ⊆ beliefPost G B d o u := by
    rintro x' ⟨x, hx, hstep⟩
    exact ⟨x, hObsSub hx, hstep⟩
  have hPostGNe : (beliefPost G B d o u).Nonempty := hPostNe.mono hPostSub
  exact safety_kernel_downward_closed G (hpost hPostGNe) hPostSub hPostNe

/-- Explicit finite 3-state witness game (`0`, `1` safe hidden modes; `2` absorbing `FAIL`):
    blind observation (`Unit`), matching action (`u = 0` at `0`, `u = 1` at `1`) triggers an
    adversarial hidden-mode reset to `{0, 1}`, while mismatched actions jump to `2 = FAIL`. -/
def blindResetWitnessGame : ImperfectInfoSafetyGame (Fin 3) Unit Unit (Fin 2) where
  safe := { x : Fin 3 | x ≠ 2 }
  obsRel _ _ _ := True
  legal _ _ _ _ := True
  step x _ _ u x' :=
    if (x = 0 ∧ u = 0) ∨ (x = 1 ∧ u = 1) then x' = 0 ∨ x' = 1 else x' = 2

/-- **Strict Separation Witness (`∅ = W_∞^{obs} ⊊ W_∞^{full}`):**
    On `blindResetWitnessGame`, every individual safe state `{0}`, `{1}` and the full safe
    set `{0, 1}` lie inside the full-information viability kernel `W_∞^{full}`, yet NO
    nonempty belief survives under partial observation (`W_∞^{obs} = ∅`). -/
theorem full_info_safe_obs_empty_witness :
    ({(0 : Fin 3)} ∈ safetyKernel (fullInfoGame blindResetWitnessGame) ∧
     {(1 : Fin 3)} ∈ safetyKernel (fullInfoGame blindResetWitnessGame) ∧
     ({(0 : Fin 3), 1} : Set (Fin 3)) ∈ safetyKernel (fullInfoGame blindResetWitnessGame)) ∧
    safetyKernel blindResetWitnessGame = ∅ := by
  constructor
  · let Wfull : Set (Set (Fin 3)) := { B | B.Nonempty ∧ B ⊆ blindResetWitnessGame.safe }
    have hpost : Wfull ⊆ safetyPre (fullInfoGame blindResetWitnessGame) Wfull := by
      rintro B ⟨hne, hsafe⟩
      refine ⟨hne, hsafe, (), ?_⟩
      rintro ⟨x, ⟨⟩⟩ ⟨y, hyB, hxy, _⟩
      subst hxy
      have hxSafe : x ≠ 2 := hsafe hyB
      fin_cases x
      · refine ⟨0, fun _ _ => trivial, ?_⟩
        intro hPostNe
        refine ⟨hPostNe, ?_⟩
        rintro x' ⟨z, ⟨_, hzEq, _⟩, hstep⟩
        subst hzEq
        simp [fullInfoGame, blindResetWitnessGame] at hstep ⊢
        rcases hstep with rfl | rfl <;> decide
      · refine ⟨1, fun _ _ => trivial, ?_⟩
        intro hPostNe
        refine ⟨hPostNe, ?_⟩
        rintro x' ⟨z, ⟨_, hzEq, _⟩, hstep⟩
        subst hzEq
        simp [fullInfoGame, blindResetWitnessGame] at hstep ⊢
        rcases hstep with rfl | rfl <;> decide
      · exact (hxSafe rfl).elim
    have hsub := safety_kernel_greatest (fullInfoGame blindResetWitnessGame) Wfull hpost
    refine ⟨hsub ⟨⟨0, rfl⟩, ?_⟩, hsub ⟨⟨1, rfl⟩, ?_⟩, hsub ⟨⟨0, Or.inl rfl⟩, ?_⟩⟩
    · intro x hx; rw [Set.mem_singleton_iff] at hx; subst hx; simp [blindResetWitnessGame]
    · intro x hx; rw [Set.mem_singleton_iff] at hx; subst hx; simp [blindResetWitnessGame]
    · intro x hx; simp [blindResetWitnessGame]; rcases hx with rfl | rfl <;> decide
  · have hpair_not : ({(0 : Fin 3), 1} : Set (Fin 3)) ∉ safetyKernel blindResetWitnessGame := by
      intro hmem
      have hpre : ({(0 : Fin 3), 1} : Set (Fin 3)) ∈
          safetyPre blindResetWitnessGame (safetyKernel blindResetWitnessGame) := by
        rwa [safety_kernel_invariant blindResetWitnessGame]
      rcases hpre with ⟨_, _, ⟨⟩, hd⟩
      have ho : (beliefObs blindResetWitnessGame {(0 : Fin 3), 1} () ()).Nonempty :=
        ⟨0, Or.inl rfl, trivial⟩
      rcases hd () ho with ⟨u, _, hpost⟩
      have hfail : (2 : Fin 3) ∈ beliefPost blindResetWitnessGame {(0 : Fin 3), 1} () () u := by
        fin_cases u
        · exact ⟨1, ⟨Or.inr rfl, trivial⟩, by simp [blindResetWitnessGame]⟩
        · exact ⟨0, ⟨Or.inl rfl, trivial⟩, by simp [blindResetWitnessGame]⟩
      have hPostK : beliefPost blindResetWitnessGame {(0 : Fin 3), 1} () () u ∈
          safetyKernel blindResetWitnessGame := hpost ⟨2, hfail⟩
      have hPostPre : beliefPost blindResetWitnessGame {(0 : Fin 3), 1} () () u ∈
          safetyPre blindResetWitnessGame (safetyKernel blindResetWitnessGame) := by
        rwa [safety_kernel_invariant blindResetWitnessGame]
      exact hPostPre.2.1 hfail rfl
    ext B
    simp only [Set.mem_empty_iff_false, iff_false]
    intro hB
    have hBpre : B ∈ safetyPre blindResetWitnessGame (safetyKernel blindResetWitnessGame) := by
      rwa [safety_kernel_invariant blindResetWitnessGame]
    rcases hBpre with ⟨⟨x, hxB⟩, hsafe, ⟨⟩, hd⟩
    have ho : (beliefObs blindResetWitnessGame B () ()).Nonempty := ⟨x, hxB, trivial⟩
    rcases hd () ho with ⟨u, _, hpost⟩
    have hxSafe : x ≠ 2 := hsafe hxB
    fin_cases x
    · fin_cases u
      · have h0 : (0 : Fin 3) ∈ beliefPost blindResetWitnessGame B () () 0 :=
          ⟨0, ⟨hxB, trivial⟩, by simp [blindResetWitnessGame]⟩
        have h1 : (1 : Fin 3) ∈ beliefPost blindResetWitnessGame B () () 0 :=
          ⟨0, ⟨hxB, trivial⟩, by simp [blindResetWitnessGame]⟩
        have hPostK := hpost ⟨0, h0⟩
        have hsub : ({(0 : Fin 3), 1} : Set (Fin 3)) ⊆
            beliefPost blindResetWitnessGame B () () 0 := by
          intro y hy; rcases hy with rfl | rfl; exact h0; exact h1
        exact hpair_not (safety_kernel_downward_closed blindResetWitnessGame hPostK hsub ⟨0, Or.inl rfl⟩)
      · have h2 : (2 : Fin 3) ∈ beliefPost blindResetWitnessGame B () () 1 :=
          ⟨0, ⟨hxB, trivial⟩, by simp [blindResetWitnessGame]⟩
        have hPostK := hpost ⟨2, h2⟩
        have hPostPre : beliefPost blindResetWitnessGame B () () 1 ∈
            safetyPre blindResetWitnessGame (safetyKernel blindResetWitnessGame) := by
          rwa [safety_kernel_invariant blindResetWitnessGame]
        exact hPostPre.2.1 h2 rfl
    · fin_cases u
      · have h2 : (2 : Fin 3) ∈ beliefPost blindResetWitnessGame B () () 0 :=
          ⟨1, ⟨hxB, trivial⟩, by simp [blindResetWitnessGame]⟩
        have hPostK := hpost ⟨2, h2⟩
        have hPostPre : beliefPost blindResetWitnessGame B () () 0 ∈
            safetyPre blindResetWitnessGame (safetyKernel blindResetWitnessGame) := by
          rwa [safety_kernel_invariant blindResetWitnessGame]
        exact hPostPre.2.1 h2 rfl
      · have h0 : (0 : Fin 3) ∈ beliefPost blindResetWitnessGame B () () 1 :=
          ⟨1, ⟨hxB, trivial⟩, by simp [blindResetWitnessGame]⟩
        have h1 : (1 : Fin 3) ∈ beliefPost blindResetWitnessGame B () () 1 :=
          ⟨1, ⟨hxB, trivial⟩, by simp [blindResetWitnessGame]⟩
        have hPostK := hpost ⟨0, h0⟩
        have hsub : ({(0 : Fin 3), 1} : Set (Fin 3)) ⊆
            beliefPost blindResetWitnessGame B () () 1 := by
          intro y hy; rcases hy with rfl | rfl; exact h0; exact h1
        exact hpair_not (safety_kernel_downward_closed blindResetWitnessGame hPostK hsub ⟨0, Or.inl rfl⟩)
    · exact hxSafe rfl

/-! ## 8. Exact Viability Bi-Implication, Zero-Cost Shortcut Collapse, & Co-Evolutionary Minimax -/

/-- **Exact Necessity and Sufficiency of Cycle-Mean and Burst Reserve:**
    For any weighted control graph `G` and finite reserve cap `C ≥ 0`, every finite walk
    maintains nonnegative capped reserve `runReserve C C es ≥ 0` IF AND ONLY IF every
    directed cycle has nonnegative weight (`r ≥ r_*`) AND every vertex-simple walk has
    net drain at most `C` (`C ≥ C_*`). -/
theorem exact_viability_iff_cycle_and_burst {V : Type*} (G : WeightedControlGraph V)
    {C : ℚ} (hC : 0 ≤ C) :
    (∀ (u v : V) (es : List (V × V × ℚ)), GraphWalk G u v es → 0 ≤ runReserve C C es) ↔
    ((∀ (x : V) (c : List (V × V × ℚ)), IsDirectedCycle G x c → 0 ≤ walkWeight c) ∧
     (∀ (u v : V) (p : List (V × V × ℚ)), SimpleWalk G u v p → -walkWeight p ≤ C)) := by
  constructor
  · intro hViable
    constructor
    · intro x c hc
      exact (cycle_mean_nonneg_necessary G x x C hC (fun u es hw => hViable x u es hw)
        [] c (GraphWalk.nil x) hc).1
    · intro u v p hp
      have hres := hViable u v p hp.1
      have hdual : runReserve C C p = C - runDebt 0 p := by
        simpa using runReserve_eq_cap_sub_debt C 0 p
      rw [hdual] at hres
      have hdebt : -walkWeight p ≤ runDebt 0 p :=
        (debt_eq_max_suffix_drain p).1 [] p rfl
      linarith
  · rintro ⟨hCyc, hBurst⟩ u v es hwalk
    exact burst_reserve_suffices G C hCyc hBurst u v es hwalk

/-- 4-vertex base control graph evaluated at replenishment `r = 2/5`:
    reset edge `0 → 1` (cost `1`, net `-3/5`) followed by three free replenishment edges
    `1 → 2`, `2 → 3`, `3 → 0` (cost `0`, net `+2/5` each). Backbone cycle has strictly
    positive total weight `+3/5` (mean `+3/20 > 0`). -/
def zeroCostBaseGraph : WeightedControlGraph (Fin 4) where
  edge u v wt :=
    (u = 0 ∧ v = 1 ∧ wt = -3 / 5) ∨
    (u = 1 ∧ v = 2 ∧ wt = 2 / 5) ∨
    (u = 2 ∧ v = 3 ∧ wt = 2 / 5) ∨
    (u = 3 ∧ v = 0 ∧ wt = 2 / 5)

/-- Augmented graph adding the zero-cost (strictly positive net weight `+2/5`) shortcut
    edge `1 → 0`, which bypasses the replenishment tail `1 → 2 → 3 → 0`. -/
def zeroCostShortcutGraph : WeightedControlGraph (Fin 4) where
  edge u v wt :=
    zeroCostBaseGraph.edge u v wt ∨ (u = 1 ∧ v = 0 ∧ wt = 2 / 5)

/-- **Zero-Cost Shortcut Collapse Witness (`zero_cost_shortcut_collapse_witness`):**
    Even when a base graph has strictly positive cycle mean (`+3/20 > 0`) and is globally
    viable at `C_* = 3/5`, inserting a single ZERO-COST shortcut edge `(1 → 0)` with
    STRICTLY POSITIVE net weight `+2/5 > 0` creates the negative-mean 2-cycle `0 → 1 → 0`
    (weight `-1/5`, mean `-1/10 < 0`), destroying viability for EVERY finite reserve `C ≥ 0`. -/
theorem zero_cost_shortcut_collapse_witness :
    (∀ (u v : Fin 4) (es : List (Fin 4 × Fin 4 × ℚ)),
      GraphWalk zeroCostBaseGraph u v es → 0 ≤ runReserve (3 / 5) (3 / 5) es) ∧
    (∀ u v wt, zeroCostBaseGraph.edge u v wt → zeroCostShortcutGraph.edge u v wt) ∧
    (zeroCostShortcutGraph.edge 1 0 (2 / 5) ∧ (0 : ℚ) < 2 / 5) ∧
    (∃ c : List (Fin 4 × Fin 4 × ℚ),
      IsDirectedCycle zeroCostShortcutGraph 0 c ∧
      walkWeight c = -1 / 5 ∧ walkMeanWeight c = -1 / 10) ∧
    (∀ C : ℚ, 0 ≤ C → ∃ (u : Fin 4) (es : List (Fin 4 × Fin 4 × ℚ)),
      GraphWalk zeroCostShortcutGraph 0 u es ∧ runReserve C C es < 0) := by
  let c2 : List (Fin 4 × Fin 4 × ℚ) := [(0, 1, -3 / 5), (1, 0, 2 / 5)]
  have hc2Walk : GraphWalk zeroCostShortcutGraph 0 0 c2 :=
    GraphWalk.cons (Or.inl (Or.inl ⟨rfl, rfl, rfl⟩))
      (GraphWalk.cons (Or.inr ⟨rfl, rfl, rfl⟩) (GraphWalk.nil 0))
  have hc2Cyc : IsDirectedCycle zeroCostShortcutGraph 0 c2 :=
    ⟨hc2Walk, List.cons_ne_nil _ _⟩
  have hc2Wt : walkWeight c2 = -1 / 5 := by norm_num [c2, walkWeight]
  have hc2Mean : walkMeanWeight c2 = -1 / 10 := by norm_num [c2, walkMeanWeight, walkWeight]
  refine ⟨?_, fun u v wt h => Or.inl h, ⟨Or.inr ⟨rfl, rfl, rfl⟩, by norm_num⟩,
    ⟨c2, hc2Cyc, hc2Wt, hc2Mean⟩, ?_⟩
  · intro u v es hwalk
    let Φ : Fin 4 → ℚ := ![0, 3 / 5, 1 / 5, 0]
    have hΦ0 : ∀ x : Fin 4, 0 ≤ Φ x := by intro x; fin_cases x <;> norm_num [Φ]
    have hΦC : ∀ x : Fin 4, Φ x ≤ 3 / 5 := by intro x; fin_cases x <;> norm_num [Φ]
    have hPot : ∀ a b wt, zeroCostBaseGraph.edge a b wt → Φ a - wt ≤ Φ b := by
      intro a b wt hedge
      rcases hedge with ⟨rfl, rfl, rfl⟩ | ⟨rfl, rfl, rfl⟩ | ⟨rfl, rfl, rfl⟩ | ⟨rfl, rfl, rfl⟩ <;>
        norm_num [Φ]
    simpa using (potential_certificate_suffices zeroCostBaseGraph (3 / 5) Φ hΦ0 hΦC
      hPot u v es hwalk 0 (hΦ0 u)).2
  · intro C hC
    by_contra hAll
    push Not at hAll
    have hNonneg := cycle_mean_nonneg_necessary zeroCostShortcutGraph 0 0 C hC
      hAll [] c2 (GraphWalk.nil 0) hc2Cyc
    linarith [hNonneg.1, hc2Wt]

/-- A Primal-Dual verification saddle point `(π*, α*)` for two-player zero-sum viability
    margin `U : Primal → Dual → ℝ`: `π*` maximizes against `α*`, and `α*` minimizes against `π*`. -/
def IsMinimaxSaddle {Primal Dual : Type*} (U : Primal → Dual → ℝ)
    (πs : Primal) (αs : Dual) : Prop :=
  (∀ π : Primal, U π αs ≤ U πs αs) ∧ (∀ α : Dual, U πs αs ≤ U πs α)

/-- **Co-Evolutionary Minimax Saddle Properties and Archive Monotonicity:**
    For any two-player zero-sum Primal-vs-Dual verification payoff `U : Primal → Dual → ℝ`:
    1. *Weak duality & saddle optimality:* every minimax saddle `(π*, α*)` simultaneously
       maximizes the worst-case safety margin (`(∀ α, m ≤ U π α) → m ≤ U π* α*`) and
       minimizes the best unilateral score (`(∀ π, U π α ≤ M) → U π* α* ≤ M`).
    2. *Saddle-point interchangeability:* any two saddle points `(π₁, α₁)` and `(π₂, α₂)`
       share the exact same value and cross-pair into valid saddle points `(π₁, α₂)` and `(π₂, α₁)`.
    3. *Archive monotonicity:* along any growing archive `A ⊆ A'`, surviving `A'` implies
       surviving `A`. (Note: this statement does NOT prove evolutionary loop convergence;
       see `archive_monotone_narrowing_and_witness_certification` below for strict survivor-set
       narrowing and non-vacuous archive-complement global certification.) -/
theorem minimax_duel_saddle_and_archive_certification {Primal Dual : Type*}
    (U : Primal → Dual → ℝ) :
    (∀ πs αs, IsMinimaxSaddle U πs αs →
      (∀ π m, (∀ α, m ≤ U π α) → m ≤ U πs αs) ∧
      (∀ α M, (∀ π, U π α ≤ M) → U πs αs ≤ M)) ∧
    (∀ π₁ α₁ π₂ α₂, IsMinimaxSaddle U π₁ α₁ → IsMinimaxSaddle U π₂ α₂ →
      U π₁ α₁ = U π₂ α₂ ∧ U π₁ α₂ = U π₁ α₁ ∧ U π₂ α₁ = U π₁ α₁ ∧
      IsMinimaxSaddle U π₁ α₂ ∧ IsMinimaxSaddle U π₂ α₁) ∧
    (∀ (A A' : Set Dual) (π : Primal) (m : ℝ), A ⊆ A' →
      ((∀ α ∈ A', m ≤ U π α) → (∀ α ∈ A, m ≤ U π α)) ∧
      ((∀ α ∈ A, m ≤ U π α) → (¬ ∃ α : Dual, U π α < m) → (∀ α : Dual, m ≤ U π α))) := by
  refine ⟨?_, ?_, ?_⟩
  · intro πs αs ⟨hP, hD⟩
    exact ⟨fun π m hm => le_trans (hm αs) (hP π), fun α M hM => le_trans (hD α) (hM πs)⟩
  · intro π₁ α₁ π₂ α₂ ⟨hP₁, hD₁⟩ ⟨hP₂, hD₂⟩
    have hle1 : U π₁ α₁ ≤ U π₁ α₂ := hD₁ α₂
    have hle2 : U π₁ α₂ ≤ U π₂ α₂ := hP₂ π₁
    have hle3 : U π₂ α₂ ≤ U π₂ α₁ := hD₂ α₁
    have hle4 : U π₂ α₁ ≤ U π₁ α₁ := hP₁ π₂
    have h12 : U π₁ α₁ = U π₂ α₂ := le_antisymm (le_trans hle1 hle2) (le_trans hle3 hle4)
    have h1a2 : U π₁ α₂ = U π₁ α₁ := le_antisymm (by linarith) hle1
    have h2a1 : U π₂ α₁ = U π₁ α₁ := le_antisymm hle4 (by linarith)
    refine ⟨h12, h1a2, h2a1, ?_, ?_⟩
    · exact ⟨fun π => by linarith [hP₂ π], fun α => by linarith [hD₁ α]⟩
    · exact ⟨fun π => by linarith [hP₁ π], fun α => by linarith [hD₂ α]⟩
  · intro A A' π m hsub
    refine ⟨fun h' α hα => h' α (hsub hα), ?_⟩
    intro _ hNoRef α
    by_contra hlt
    push Not at hlt
    exact hNoRef ⟨α, hlt⟩

/-- Set of Primal defenders achieving at least safety margin `m` against every archived Dual
    counterexample `α ∈ A`. -/
def ArchiveSurvivors {Primal Dual : Type*} (U : Primal → Dual → ℝ) (m : ℝ)
    (A : Set Dual) : Set Primal :=
  {π : Primal | ∀ α ∈ A, m ≤ U π α}

/-- **Phase VI Strengthening (`archive_monotone_narrowing_and_witness_certification`):**
    Replaces the unused-archive `¬∃ ⇒ ∀` tautology of Report A (P09-4) with genuine
    set-level archive narrowing and non-vacuous complement certification:
    (1) *Monotone survivor narrowing:* for any growing archive `A ⊆ A' ⊆ Dual`,
        `ArchiveSurvivors U m A' ⊆ ArchiveSurvivors U m A`;
    (2) *Strict counterexample narrowing:* whenever an archive-surviving defender
        `π ∈ ArchiveSurvivors U m A` is refuted by a newly discovered adversary `α*`
        (`U π α* < m`), admitting `α*` strictly shrinks the surviving defender set:
        `ArchiveSurvivors U m (insert α* A) ⊂ ArchiveSurvivors U m A`, witnessed explicitly
        by `π ∈ ArchiveSurvivors U m A \ ArchiveSurvivors U m (insert α* A)`;
    (3) *Non-vacuous archive-complement global certification:* for any archive survivor
        `π ∈ ArchiveSurvivors U m A`, global certification `∀ α : Dual, m ≤ U π α` holds
        IF AND ONLY IF no refuting adversary exists OUTSIDE `A` (`¬ ∃ α, α ∉ A ∧ U π α < m`). -/
theorem archive_monotone_narrowing_and_witness_certification {Primal Dual : Type*}
    (U : Primal → Dual → ℝ) (m : ℝ) :
    (∀ A A' : Set Dual, A ⊆ A' →
      ArchiveSurvivors U m A' ⊆ ArchiveSurvivors U m A) ∧
    (∀ (A : Set Dual) (π : Primal) (αs : Dual),
      π ∈ ArchiveSurvivors U m A → U π αs < m →
      ArchiveSurvivors U m (insert αs A) ⊂ ArchiveSurvivors U m A ∧
      π ∈ ArchiveSurvivors U m A \ ArchiveSurvivors U m (insert αs A)) ∧
    (∀ (A : Set Dual) (π : Primal),
      π ∈ ArchiveSurvivors U m A →
      ((∀ α : Dual, m ≤ U π α) ↔ ¬ ∃ α : Dual, α ∉ A ∧ U π α < m)) := by
  have hMono : ∀ A A' : Set Dual, A ⊆ A' →
      ArchiveSurvivors U m A' ⊆ ArchiveSurvivors U m A :=
    fun _ _ hSub _ hSurv α hα => hSurv α (hSub hα)
  refine ⟨hMono, ?_, ?_⟩
  · intro A π αs hSurv hRef
    have hSub : ArchiveSurvivors U m (insert αs A) ⊆ ArchiveSurvivors U m A :=
      hMono A (insert αs A) (Set.subset_insert αs A)
    have hNotIn : π ∉ ArchiveSurvivors U m (insert αs A) := by
      intro hIn
      have hGe : m ≤ U π αs := hIn αs (Set.mem_insert αs A)
      linarith
    refine ⟨Set.ssubset_iff_subset_ne.mpr ⟨hSub, ?_⟩, ⟨hSurv, hNotIn⟩⟩
    intro hEq
    rw [hEq] at hNotIn
    exact hNotIn hSurv
  · intro A π hSurv
    constructor
    · rintro hGlobal ⟨α, _, hLt⟩
      linarith [hGlobal α]
    · intro hNoOut α
      by_cases hMem : α ∈ A
      · exact hSurv α hMem
      · by_contra hLt
        push Not at hLt
        exact hNoOut ⟨α, hMem, hLt⟩

/-! ## 9. Phase VIII: Serial-Transition Equivalence of `safetyPre` and `unionSafetyPre` -/

/-- Union-form one-step controllable predecessor operator requiring every feasible observation
    `o` to yield a strictly nonempty post-action successor belief set `beliefPost G B d o u ∈ W`
    (preventing vacuous satisfaction at deadlocking transitions). -/
def unionSafetyPre {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act)
    (W : Set (Set State)) : Set (Set State) :=
  { B | B.Nonempty ∧ B ⊆ G.safe ∧
        ∃ d : Inst, ∀ o : Obs, (beliefObs G B d o).Nonempty →
          ∃ u : Act, (∀ x ∈ beliefObs G B d o, G.legal x d o u) ∧
            (beliefPost G B d o u).Nonempty ∧ beliefPost G B d o u ∈ W }

/-- **Phase VIII Theorem (`safetyPre_eq_unionSafetyPre_of_serial`):**
    Whenever the physical transition relation `G.step` is serial on every reachable
    observed legal state-action tuple (`G.obsRel x d o → G.legal x d o u → ∃ y, G.step x d o u y`),
    the implication-form predecessor `safetyPre G W` coincides identically with the
    nonempty-post-belief union predecessor `unionSafetyPre G W`. -/
theorem safetyPre_eq_unionSafetyPre_of_serial {State Inst Obs Act : Type*}
    (G : ImperfectInfoSafetyGame State Inst Obs Act)
    (hSerial : ∀ x d o u, G.obsRel x d o → G.legal x d o u → ∃ y, G.step x d o u y)
    (W : Set (Set State)) :
    safetyPre G W = unionSafetyPre G W := by
  ext B
  constructor
  · rintro ⟨hne, hs, d, hd⟩
    refine ⟨hne, hs, d, ?_⟩
    intro o ho
    obtain ⟨u, hl, hp⟩ := hd o ho
    obtain ⟨x, hx⟩ := ho
    obtain ⟨y, hy⟩ := hSerial x d o u hx.2 (hl x hx)
    have hne' : (beliefPost G B d o u).Nonempty := ⟨y, x, hx, hy⟩
    exact ⟨u, hl, hne', hp hne'⟩
  · rintro ⟨hne, hs, d, hd⟩
    refine ⟨hne, hs, d, ?_⟩
    intro o ho
    obtain ⟨u, hl, _, hp⟩ := hd o ho
    exact ⟨u, hl, fun _ => hp⟩

end Noetarium.Field.DualEvolutionaryVerification

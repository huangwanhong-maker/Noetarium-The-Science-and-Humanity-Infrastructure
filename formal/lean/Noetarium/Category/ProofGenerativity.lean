import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Fin.Tuple.Basic
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Basic.Real.Basic
import Mathlib.Analysis.Real.Sqrt
import Mathlib.LinearAlgebra.Matrix.Rank
import Mathlib.Tactic

/-!
# Noetarium.Category.ProofGenerativity

Faithful (`F2`) algebraic formalization of proof generativity across polyhedral,
semialgebraic, cooperative-synergy, and archive-receiver foundations (P25; ADR 0226):

1. **Farkas Dual-Ray Soundness, Conic Closure & Reverse-Polar Cone (`Claude Prop A3`):**
   Over arbitrary dimensions `m, n : Nat` and integer/rational systems `A x ≤ b`,
   proves that every valid Farkas ray `y ≥ 0, Aᵀ y = 0, yᵀ b < 0` refutes `A x ≤ b`,
   that valid rays form a convex cone, and that every RHS in the reverse-polar cone
   `b' = t • b + A x - s` (`t > 0, s ≥ 0`) stays refuted by the exact same ray `y`.
2. **Linear Refutation vs. Constructive Solvability Section (`Vol V Ch. 2`, `Prop A2`):**
   Proves BOTH halves of the sharpened gauge theorem:
   (a) a linear refutation (`yᵀ A = 0`) is strictly blind to any gauge redundancy `A (R t) = 0`;
   (b) conversely, a constructive right-inverse solvability section `s` (`A (s b) = b`)
       induces an exact idempotent gauge-fixing projector `P = s ∘ A` canonicalizing every fiber.
3. **Duplicate-Free Diamond `O(n)` Factored Provenance Circuit (`Vol V Prop 4.1`):**
   For arbitrary depth `n : Nat`, proves that the `O(n)` factored sum
   `ret + ∑ i : Fin n, min (c₀ i) (c₁ i)` equals the EXACT minimum over all `2^n`
   directed paths `bits : Fin n → Bool` (`diamondFactored_le_path` and
   `exists_path_eq_diamondFactored`), certifying `diamondFactored < 0 ↔ ∃ bits, pathCost < 0`.
4. **Quadratic S-Lemma Soundness, Spectrahedral Receivers, and Degree-4 Non-SOS Gap:**
   Proves arbitrary-dimension quadratic S-lemma / PSD refutation soundness and
   spectrahedral receiver reuse under PSD perturbations, alongside both halves of the
   exact degree-4 Choi--Lam quartic counterexample over `ℝ` (`choi_lam_quartic_nonneg`
   and `choi_lam_quartic_not_deg2_sos`).
5. **Harsanyi Synergy Dividends & Signed Dichotomy:**
   Proves symmetry, inclusion-exclusion / two-party Shapley conservation, universal
   nonpositivity of disjunctive (OR) certificate unions (`I_∪ ≤ 0`), and universal
   nonnegativity of conjunctive (AND) enabling closure on disjoint archives (`I_∧ ≥ 0`).
6. **Factored Circuit Monotonicity & Inductive Diamond Extension:**
   Proves recall-preserving monotonicity under branch/return tightening and exact
   inductive stage factoring `Φ_{n+1} = Φ_n + min a b`.
7. **Archive-Receiver Equivalence, Anonymized Attribution Bound, & Box-Upset Caveat:**
   Proves `Vol V Ch. 11` observational equivalence congruence, the exact `1/2`
   anonymized-contributor attribution error lower bound (`Vol V P25.md`), and the
   exact `(ℕ², ≤)` box-upset obstruction (`Vol V Ch. 11`).
-/

open scoped BigOperators

namespace Noetarium.Category.ProofGenerativity

/-! ## 1. Farkas Dual-Ray Soundness & Reverse-Polar Cone (`Prop A3`) -/

section FarkasReuse

variable {m n : Nat}

/-- Linear system `A x ≤ b` over `Int` (equivalently any cleared-denominator rational LP). -/
def Satisfies (A : Fin m → Fin n → Int) (b : Fin m → Int) (x : Fin n → Int) : Prop :=
  ∀ i : Fin m, (∑ j : Fin n, A i j * x j) ≤ b i

/-- Valid Farkas dual ray for matrix `A`: nonnegative `y` in the left nullspace `Aᵀ y = 0`. -/
def IsFarkasRay (A : Fin m → Fin n → Int) (y : Fin m → Int) : Prop :=
  (∀ i : Fin m, 0 ≤ y i) ∧ (∀ j : Fin n, (∑ i : Fin m, y i * A i j) = 0)

/-- Inner product `⟨y, b⟩ = ∑ i, y i * b i`. -/
def dot (y b : Fin m → Int) : Int :=
  ∑ i : Fin m, y i * b i

/-- Fundamental dual-primal identity for any ray `y` in the left nullspace of `A`:
    `∑ i, y i * (A x)_i = 0`. -/
theorem farkas_dot_Ax_eq_zero (A : Fin m → Fin n → Int) (y : Fin m → Int) (x : Fin n → Int)
    (hy : IsFarkasRay A y) :
    (∑ i : Fin m, y i * (∑ j : Fin n, A i j * x j)) = 0 := by
  have h1 :
      (∑ i : Fin m, y i * (∑ j : Fin n, A i j * x j)) =
      ∑ i : Fin m, ∑ j : Fin n, (y i * A i j) * x j := by
    refine Finset.sum_congr rfl (fun i _ => ?_)
    rw [Finset.mul_sum]
    refine Finset.sum_congr rfl (fun j _ => ?_)
    ring
  rw [h1, Finset.sum_comm]
  have h2 :
      (∑ j : Fin n, ∑ i : Fin m, (y i * A i j) * x j) =
      ∑ j : Fin n, (∑ i : Fin m, y i * A i j) * x j := by
    refine Finset.sum_congr rfl (fun j _ => (Finset.sum_mul ..).symm)
  rw [h2]
  refine Finset.sum_eq_zero (fun j _ => ?_)
  rw [hy.2 j, zero_mul]

/-- **Farkas Refutation Soundness:** any valid ray `y` with `dot y b < 0` proves `A x ≤ b`
    is infeasible (`¬ ∃ x, Satisfies A b x`). -/
theorem farkas_ray_refutes (A : Fin m → Fin n → Int) (b y : Fin m → Int)
    (hy : IsFarkasRay A y) (hNeg : dot y b < 0) :
    ¬ ∃ x : Fin n → Int, Satisfies A b x := by
  rintro ⟨x, hx⟩
  have hLe : (∑ i : Fin m, y i * (∑ j : Fin n, A i j * x j)) ≤ dot y b := by
    unfold dot
    refine Finset.sum_le_sum (fun i _ => ?_)
    exact mul_le_mul_of_nonneg_left (hx i) (hy.1 i)
  rw [farkas_dot_Ax_eq_zero A y x hy] at hLe
  omega

/-- **Conic Closure of Valid Farkas Rays:** nonnegative linear combinations of valid rays
    remain valid rays for `A`. -/
theorem farkas_ray_conic_add (A : Fin m → Fin n → Int) (y₁ y₂ : Fin m → Int) (c₁ c₂ : Int)
    (hc₁ : 0 ≤ c₁) (hc₂ : 0 ≤ c₂) (h₁ : IsFarkasRay A y₁) (h₂ : IsFarkasRay A y₂) :
    IsFarkasRay A (fun i => c₁ * y₁ i + c₂ * y₂ i) := by
  refine ⟨fun i => add_nonneg (mul_nonneg hc₁ (h₁.1 i)) (mul_nonneg hc₂ (h₂.1 i)), fun j => ?_⟩
  have hSplit :
      (∑ i : Fin m, (c₁ * y₁ i + c₂ * y₂ i) * A i j) =
      c₁ * (∑ i : Fin m, y₁ i * A i j) + c₂ * (∑ i : Fin m, y₂ i * A i j) := by
    rw [Finset.mul_sum, Finset.mul_sum, ← Finset.sum_add_distrib]
    refine Finset.sum_congr rfl (fun i _ => by ring)
  rw [hSplit, h₁.2 j, h₂.2 j]
  ring

/-- **Reverse-Polar Cone Certificate Reuse (`Claude Prop A3`):**
    If `y` refutes `(A, b)` (`dot y b < 0`), then `y` ALSO refutes EVERY future RHS `b'` of
    the form `b'_i = t * b_i + (A x)_i - s_i` with `t > 0` and slack `s_i ≥ 0`. -/
theorem farkas_reverse_polar_reuse (A : Fin m → Fin n → Int) (b y : Fin m → Int)
    (x : Fin n → Int) (s : Fin m → Int) (t : Int)
    (hy : IsFarkasRay A y) (hNeg : dot y b < 0) (ht : 0 < t) (hs : ∀ i, 0 ≤ s i) :
    dot y (fun i => t * b i + (∑ j : Fin n, A i j * x j) - s i) < 0 := by
  have hExpand :
      dot y (fun i => t * b i + (∑ j : Fin n, A i j * x j) - s i) =
      t * dot y b + (∑ i : Fin m, y i * (∑ j : Fin n, A i j * x j)) - dot y s := by
    unfold dot
    rw [Finset.mul_sum, ← Finset.sum_add_distrib, ← Finset.sum_sub_distrib]
    refine Finset.sum_congr rfl (fun i _ => by ring)
  rw [hExpand, farkas_dot_Ax_eq_zero A y x hy, add_zero]
  have hys : 0 ≤ dot y s := by
    unfold dot
    exact Finset.sum_nonneg (fun i _ => mul_nonneg (hy.1 i) (hs i))
  have htb : t * dot y b < 0 := mul_neg_of_pos_of_neg ht hNeg
  omega

/-- **Exact Affine Equality Receiver (`Vol V Thm 3.1` core):**
    If `b'` differs from `b` by `A x` (`b' = b + A x`), then EVERY Farkas ray `y` evaluates
    identically on `b'` and `b` (`dot y b' = dot y b`). -/
theorem farkas_affine_invariance (A : Fin m → Fin n → Int) (b y : Fin m → Int) (x : Fin n → Int)
    (hy : IsFarkasRay A y) :
    dot y (fun i => b i + ∑ j : Fin n, A i j * x j) = dot y b := by
  have hExpand :
      dot y (fun i => b i + ∑ j : Fin n, A i j * x j) =
      dot y b + ∑ i : Fin m, y i * (∑ j : Fin n, A i j * x j) := by
    unfold dot
    rw [← Finset.sum_add_distrib]
    refine Finset.sum_congr rfl (fun i _ => by ring)
  rw [hExpand, farkas_dot_Ax_eq_zero A y x hy, add_zero]

end FarkasReuse

/-! ## 2. Linear Refutation vs. Constructive Solvability Section (`Vol V Ch. 2`, `Prop A2`) -/

section GaugeSeparation

variable {X B T Y : Type*}
variable [AddCommGroup X] [AddCommGroup B] [AddCommGroup Y]

/-- **Narrowed `Prop A2` (Linear Refutation Gauge Blindness):**
    If `R : T → X` parameterizes a gauge redundancy (`∀ t, A (R t) = 0`) and `y : B →+ Y`
    satisfies `y ∘ A = 0`, then `y ∘ A` evaluates identically on `x` and `x + R t` (always `0`). -/
theorem linear_refutation_gauge_blind (A : X →+ B) (R : T → X) (y : B →+ Y)
    (hGauge : ∀ t, A (R t) = 0) (x : X) (t : T) :
    y (A (x + R t)) = y (A x) := by
  rw [map_add, hGauge t, add_zero]

/-- **Constructive Solvability Section Fixes Gauge (`Vol V Ch. 2`):**
    Conversely, a constructive right-inverse solvability section `s : B → X` (`∀ b, A (s b) = b`)
    induces an exact idempotent projector `P = s ∘ A` that preserves fiber membership
    (`A (P x) = A x`) and collapses every gauge-equivalent representative `x + R t` to `P x`. -/
theorem constructive_section_fixes_gauge (A : X →+ B) (s : B → X) (R : T → X)
    (hSec : ∀ b, A (s b) = b) (hGauge : ∀ t, A (R t) = 0) :
    (∀ x, A (s (A x)) = A x) ∧
    (∀ x, s (A (s (A x))) = s (A x)) ∧
    (∀ x t, s (A (x + R t)) = s (A x)) := by
  refine ⟨fun x => hSec (A x), fun x => by rw [hSec (A x)], fun x t => ?_⟩
  rw [map_add, hGauge t, add_zero]

end GaugeSeparation

/-! ## 3. Duplicate-Free Diamond `O(n)` Factored Provenance Circuit (`Vol V Prop 4.1`) -/

section DuplicateFreeDiamond

/-- Cost of a single directed cycle `bits : Fin n → Bool` through an `n`-diamond network
    with branch costs `c₀, c₁ : Fin n → Int` and return-edge cost `ret : Int`. -/
def diamondPathCost {n : Nat} (c₀ c₁ : Fin n → Int) (ret : Int) (bits : Fin n → Bool) : Int :=
  ret + ∑ i : Fin n, if bits i then c₁ i else c₀ i

/-- Exact `O(n)` factored provenance circuit (`Vol V Eq. 4.1`) requiring `n` comparisons
    instead of enumerating all `2^n` minimal cycles. -/
def diamondFactored {n : Nat} (c₀ c₁ : Fin n → Int) (ret : Int) : Int :=
  ret + ∑ i : Fin n, min (c₀ i) (c₁ i)

/-- **Lower Bound Over All `2^n` Paths:** the `O(n)` factored circuit lower-bounds every
    individual directed cycle in the `n`-diamond network. -/
theorem diamondFactored_le_path {n : Nat} (c₀ c₁ : Fin n → Int) (ret : Int) (bits : Fin n → Bool) :
    diamondFactored c₀ c₁ ret ≤ diamondPathCost c₀ c₁ ret bits := by
  unfold diamondFactored diamondPathCost
  refine Int.add_le_add_left ?_ ret
  refine Finset.sum_le_sum (fun i _ => ?_)
  cases bits i
  · simp
  · simp

/-- **Exact Attainment:** there exists a concrete path `bits* : Fin n → Bool` achieving the
    exact `O(n)` factored value. -/
theorem exists_path_eq_diamondFactored {n : Nat} (c₀ c₁ : Fin n → Int) (ret : Int) :
    ∃ bits : Fin n → Bool, diamondPathCost c₀ c₁ ret bits = diamondFactored c₀ c₁ ret := by
  refine ⟨fun i => decide (c₁ i < c₀ i), ?_⟩
  unfold diamondPathCost diamondFactored
  congr 1
  refine Finset.sum_congr rfl (fun i _ => ?_)
  by_cases h : c₁ i < c₀ i
  · simp [h, min_eq_right (le_of_lt h)]
  · simp [h, min_eq_left (not_lt.mp h)]

/-- **Exact Equivalence of `O(n)` Factored Circuit and Full `2^n`-Cycle Enumeration (`Prop 4.1`):**
    The `n`-diamond network contains a negative cycle iff the `O(n)` factored circuit is negative. -/
theorem diamondFactored_neg_iff_exists_neg_path {n : Nat} (c₀ c₁ : Fin n → Int) (ret : Int) :
    diamondFactored c₀ c₁ ret < 0 ↔ ∃ bits : Fin n → Bool, diamondPathCost c₀ c₁ ret bits < 0 := by
  constructor
  · intro hNeg
    rcases exists_path_eq_diamondFactored c₀ c₁ ret with ⟨bits, hEq⟩
    exact ⟨bits, hEq.symm ▸ hNeg⟩
  · rintro ⟨bits, hNeg⟩
    exact lt_of_le_of_lt (diamondFactored_le_path c₀ c₁ ret bits) hNeg

end DuplicateFreeDiamond

/-! ## 4. Quadratic S-Lemma Soundness, Spectrahedral Receivers, and Degree-4 Non-SOS Gap -/

section QuadraticAndSemialgebraic

/-- Evaluate a quadratic constraint `q(x) = xᵀ A x + 2 gᵀ x - b` over `ℝ` in dimension `d`. -/
def quadEval {d : Nat} (A : Fin d → Fin d → Real) (g : Fin d → Real) (b : Real)
    (x : Fin d → Real) : Real :=
  (∑ u : Fin d, ∑ v : Fin d, x u * A u v * x v) + 2 * (∑ u : Fin d, g u * x u) - b

/-- **Quadratic S-Lemma / PSD Refutation Soundness:**
    For arbitrary dimension `d` and `k` quadratic constraints `q_i(x) ≤ 0`, if nonnegative
    multipliers `lam : Fin k → Real` satisfy `0 < ∑ i, lam i * q_i(x)` for every `x`
    (as certified by a positive-definite aggregated quadratic matrix `M(lam) ≻ 0`),
    then the quadratic inequality system is infeasible. -/
theorem quadratic_slemma_sound {d k : Nat}
    (A : Fin k → Fin d → Fin d → Real) (g : Fin k → Fin d → Real) (b : Fin k → Real)
    (lam : Fin k → Real)
    (hNonneg : ∀ i : Fin k, 0 ≤ lam i)
    (hPos : ∀ x : Fin d → Real, 0 < ∑ i : Fin k, lam i * quadEval (A i) (g i) (b i) x) :
    ¬ ∃ x : Fin d → Real, ∀ i : Fin k, quadEval (A i) (g i) (b i) x ≤ 0 := by
  rintro ⟨x, hx⟩
  have hLe : (∑ i : Fin k, lam i * quadEval (A i) (g i) (b i) x) ≤ 0 := by
    refine Finset.sum_nonpos (fun i _ => ?_)
    exact mul_nonpos_of_nonneg_of_nonpos (hNonneg i) (hx i)
  linarith [hPos x]

/-- **Spectrahedral Inverse Receiver Reuse:**
    If `lam ≥ 0` certifies infeasibility of `(A, g, b)` via strict positivity of
    `∑ i, lam i * q_i(x)` and a perturbed quadratic system `(A', g', b')` satisfies the
    positive-semidefinite shift condition `∀ x, ∑ i, lam i * q'_i(x) ≥ ∑ i, lam i * q_i(x)`
    (holding in particular whenever `M'(lam) - M(lam) ⪰ 0`, including every RHS tightening
    `b'_i ≤ b_i` and curvature stiffening `A'_i - A_i ⪰ 0`), then the EXACT same multiplier
    `lam` refutes `(A', g', b')`. -/
theorem quadratic_spectrahedral_receiver_reuse {d k : Nat}
    (A A' : Fin k → Fin d → Fin d → Real) (g g' : Fin k → Fin d → Real) (b b' : Fin k → Real)
    (lam : Fin k → Real)
    (hNonneg : ∀ i : Fin k, 0 ≤ lam i)
    (hBase : ∀ x : Fin d → Real, 0 < ∑ i : Fin k, lam i * quadEval (A i) (g i) (b i) x)
    (hSpec : ∀ x : Fin d → Real,
      (∑ i : Fin k, lam i * quadEval (A i) (g i) (b i) x) ≤
      (∑ i : Fin k, lam i * quadEval (A' i) (g' i) (b' i) x)) :
    ¬ ∃ x : Fin d → Real, ∀ i : Fin k, quadEval (A' i) (g' i) (b' i) x ≤ 0 := by
  refine quadratic_slemma_sound A' g' b' lam hNonneg (fun x => ?_)
  exact lt_of_lt_of_le (hBase x) (hSpec x)

/-- The Choi--Lam degree-4 ternary quartic polynomial
    `C(x, y, z) = x² y² + y² z² + z² x² + 1 - 4 x y z`. -/
def choiLamQuartic (x y z : Real) : Real :=
  x ^ 2 * y ^ 2 + y ^ 2 * z ^ 2 + z ^ 2 * x ^ 2 + 1 - 4 * x * y * z

/-- **Global Nonnegativity of the Degree-4 Choi--Lam Quartic:**
    For every `(x, y, z) ∈ ℝ³`, `C(x, y, z) ≥ 0` (hence `C(x, y, z) ≤ -ε` is genuinely
    infeasible for every `ε > 0`). Proved via an exact algebraic sum-of-nonnegative-terms
    identity using absolute values without invoking fourth roots. -/
theorem choi_lam_quartic_nonneg (x y z : Real) : 0 ≤ choiLamQuartic x y z := by
  unfold choiLamQuartic
  have hId :
      x ^ 2 * y ^ 2 + y ^ 2 * z ^ 2 + z ^ 2 * x ^ 2 + 1 - 4 * x * y * z =
      y ^ 2 * (|x| - |z|) ^ 2 + (|x * z| - 1) ^ 2 + 2 * |x * z| * (|y| - 1) ^ 2 +
      4 * (|x * y * z| - x * y * z) := by
    have hx : |x| ^ 2 = x ^ 2 := sq_abs x
    have hy : |y| ^ 2 = y ^ 2 := sq_abs y
    have hz : |z| ^ 2 = z ^ 2 := sq_abs z
    have hxz : |x * z| = |x| * |z| := abs_mul x z
    have hxyz : |x * y * z| = |x| * |y| * |z| := by rw [abs_mul, abs_mul]
    rw [hxz, hxyz]
    nlinarith [hx, hy, hz]
  rw [hId]
  have h1 : 0 ≤ y ^ 2 * (|x| - |z|) ^ 2 := mul_nonneg (sq_nonneg y) (sq_nonneg _)
  have h2 : 0 ≤ (|x * z| - 1) ^ 2 := sq_nonneg _
  have h3 : 0 ≤ 2 * |x * z| * (|y| - 1) ^ 2 :=
    mul_nonneg (mul_nonneg (by norm_num) (abs_nonneg _)) (sq_nonneg _)
  have h4 : 0 ≤ 4 * (|x * y * z| - x * y * z) := by
    have habs : x * y * z ≤ |x * y * z| := le_abs_self _
    linarith
  linarith

/-- Explicit 10-coefficient representation of an arbitrary degree-`≤ 2` polynomial
    in three real variables `(x, y, z)`. -/
structure Deg2Poly3 where
  c0 : Real
  cx : Real
  cy : Real
  cz : Real
  cxx : Real
  cyy : Real
  czz : Real
  cxy : Real
  cyz : Real
  czx : Real

/-- Evaluation of a degree-`≤ 2` trivariate polynomial at `(x, y, z) ∈ ℝ³`. -/
def evalDeg2Poly3 (p : Deg2Poly3) (x y z : Real) : Real :=
  p.c0 + p.cx * x + p.cy * y + p.cz * z +
  p.cxx * x ^ 2 + p.cyy * y ^ 2 + p.czz * z ^ 2 +
  p.cxy * (x * y) + p.cyz * (y * z) + p.czx * (z * x)

private lemma bounded_univariate_quad_const (a b c : Real)
    (hBound : ∀ t : Real, (a + b * t + c * t ^ 2) ^ 2 ≤ 1) :
    b = 0 ∧ c = 0 := by
  have hAbs : ∀ t : Real, |a + b * t + c * t ^ 2| ≤ 1 := by
    intro t
    have h1 : (a + b * t + c * t ^ 2) ^ 2 ≤ 1 ^ 2 := by simpa using hBound t
    exact abs_le_of_sq_le_sq h1 (by norm_num)
  have hc : c = 0 := by
    by_contra hne
    have hpos : 0 < |c| := abs_pos.mpr hne
    set t : Real := 2 / |c| + 1
    have ht_pos : 0 < t := by positivity
    have ht_sq : 2 < |c| * t ^ 2 := by
      have h1 : 2 / |c| < t := by linarith
      have h2 : 1 < t := by
        have : 0 < 2 / |c| := by positivity
        linarith
      have h3 : 2 < |c| * t := by
        have := mul_lt_mul_of_pos_left h1 hpos
        field_simp [hne] at this
        linarith
      nlinarith
    have h0 := abs_le.mp (hAbs 0)
    have hp := abs_le.mp (hAbs t)
    have hm := abs_le.mp (hAbs (-t))
    have hdiff : (a + b * t + c * t ^ 2) + (a + b * (-t) + c * (-t) ^ 2) - 2 * (a + b * 0 + c * 0 ^ 2) = 2 * c * t ^ 2 := by ring
    have hle : |2 * c * t ^ 2| ≤ 4 := by
      rw [← hdiff]
      rw [abs_le]
      constructor <;> linarith
    have habs_eq : |2 * c * t ^ 2| = 2 * (|c| * t ^ 2) := by
      rw [abs_mul, abs_mul, abs_of_pos (by norm_num : (0 : Real) < 2), abs_of_pos (sq_pos_of_pos ht_pos)]
      ring
    linarith
  subst hc
  have hb : b = 0 := by
    by_contra hne
    have hpos : 0 < |b| := abs_pos.mpr hne
    set t : Real := 2 / |b| + 1
    have ht_pos : 0 < t := by positivity
    have hbt : 2 < |b| * t := by
      have h1 : 2 / |b| < t := by linarith
      have := mul_lt_mul_of_pos_left h1 hpos
      field_simp [hne] at this
      linarith
    have h0 := abs_le.mp (hAbs 0)
    have hp := abs_le.mp (hAbs t)
    have hdiff : (a + b * t + 0 * t ^ 2) - (a + b * 0 + 0 * 0 ^ 2) = b * t := by ring
    have hle : |b * t| ≤ 2 := by
      rw [← hdiff]
      rw [abs_le]
      constructor <;> linarith
    rw [abs_mul, abs_of_pos ht_pos] at hle
    linarith
  exact ⟨hb, rfl⟩

/-- **Degree-4 Non-Convex SOS Gap (Choi--Lam Non-SOS Theorem over `ℝ`):**
    Even though `choiLamQuartic x y z ≥ 0` everywhere on `ℝ³`, NO finite sum of squares
    of real degree-`≤ 2` polynomials equals `choiLamQuartic`. Evaluating along the three
    coordinate axes forces every linear and pure-quadratic term to vanish, making every
    square even under `(x, y, z) ↦ (-x, -y, -z)` and contradicting `C(1, 1, 1) = 0 ≠ 8 = C(-1, -1, -1)`. -/
theorem choi_lam_quartic_not_deg2_sos {r : Nat} (qs : Fin r → Deg2Poly3) :
    ¬ (∀ x y z : Real, (∑ i : Fin r, (evalDeg2Poly3 (qs i) x y z) ^ 2) = choiLamQuartic x y z) := by
  intro hEq
  have hTermLe : ∀ (i : Fin r) (x y z : Real),
      (evalDeg2Poly3 (qs i) x y z) ^ 2 ≤ choiLamQuartic x y z := by
    intro i x y z
    rw [← hEq x y z]
    exact Finset.single_le_sum (f := fun j : Fin r => (evalDeg2Poly3 (qs j) x y z) ^ 2)
      (fun j _ => sq_nonneg _) (Finset.mem_univ i)
  have hEven : ∀ i : Fin r,
      evalDeg2Poly3 (qs i) (-1) (-1) (-1) = evalDeg2Poly3 (qs i) 1 1 1 := by
    intro i
    have hx : (qs i).cx = 0 ∧ (qs i).cxx = 0 := by
      refine bounded_univariate_quad_const (qs i).c0 (qs i).cx (qs i).cxx (fun t => ?_)
      have h := hTermLe i t 0 0
      unfold evalDeg2Poly3 choiLamQuartic at h
      simpa using h
    have hy : (qs i).cy = 0 ∧ (qs i).cyy = 0 := by
      refine bounded_univariate_quad_const (qs i).c0 (qs i).cy (qs i).cyy (fun t => ?_)
      have h := hTermLe i 0 t 0
      unfold evalDeg2Poly3 choiLamQuartic at h
      simpa using h
    have hz : (qs i).cz = 0 ∧ (qs i).czz = 0 := by
      refine bounded_univariate_quad_const (qs i).c0 (qs i).cz (qs i).czz (fun t => ?_)
      have h := hTermLe i 0 0 t
      unfold evalDeg2Poly3 choiLamQuartic at h
      simpa using h
    unfold evalDeg2Poly3
    rw [hx.1, hx.2, hy.1, hy.2, hz.1, hz.2]
    ring
  have hSumEq :
      (∑ i : Fin r, (evalDeg2Poly3 (qs i) (-1) (-1) (-1)) ^ 2) =
      (∑ i : Fin r, (evalDeg2Poly3 (qs i) 1 1 1) ^ 2) := by
    refine Finset.sum_congr rfl (fun i _ => ?_)
    rw [hEven i]
  rw [hEq (-1) (-1) (-1), hEq 1 1 1] at hSumEq
  unfold choiLamQuartic at hSumEq
  norm_num at hSumEq

end QuadraticAndSemialgebraic

/-! ## 5. Harsanyi Synergy Dividends and Signed Submodular/Supermodular Dichotomy -/

section HarsanyiSynergy

variable {α β : Type*} [DecidableEq α] [DecidableEq β]

/-- Pairwise Harsanyi interaction dividend `I_v(A, B) = v(A ∪ B) - v(A) - v(B) + v(∅)`. -/
def harsanyiInteraction (v : Finset α → Int) (A B : Finset α) : Int :=
  v (A ∪ B) - v A - v B + v ∅

/-- **Symmetry of Harsanyi Interaction Dividend:** `I_v(A, B) = I_v(B, A)` for any set valuation `v`. -/
theorem harsanyi_interaction_symm (v : Finset α → Int) (A B : Finset α) :
    harsanyiInteraction v A B = harsanyiInteraction v B A := by
  unfold harsanyiInteraction
  rw [Finset.union_comm]
  ring

/-- **Inclusion-Exclusion & Two-Party Shapley Conservation:**
    Every set valuation decomposes exactly as `v(A ∪ B) = v(A) + v(B) - v(∅) + I_v(A, B)`,
    and splitting `I_v(A, B)` equally between `A` and `B` conserves total marginal value
    `2 * (v(A ∪ B) - v(∅))`. -/
theorem harsanyi_inclusion_exclusion (v : Finset α → Int) (A B : Finset α) :
    v (A ∪ B) = v A + v B - v ∅ + harsanyiInteraction v A B ∧
    (2 * (v A - v ∅) + harsanyiInteraction v A B) +
    (2 * (v B - v ∅) + harsanyiInteraction v A B) = 2 * (v (A ∪ B) - v ∅) := by
  unfold harsanyiInteraction
  constructor <;> ring

/-- **Disjunctive (OR) Certificate Union is Always Redundant (`I_∪ ≤ 0`):**
    When an archive settles every target reachable from AT LEAST ONE stored certificate
    (`v_∪(S) = |⋃_{a ∈ S} Reach(a)|`), the Harsanyi interaction dividend equals minus the
    shared coverage overlap `-|Reach(A) ∩ Reach(B)| ≤ 0`. -/
theorem harsanyi_disjunctive_nonpos (Reach : α → Finset β) (A B : Finset α) :
    harsanyiInteraction (fun S => ((S.biUnion Reach).card : Int)) A B =
      -(((A.biUnion Reach) ∩ (B.biUnion Reach)).card : Int) ∧
    harsanyiInteraction (fun S => ((S.biUnion Reach).card : Int)) A B ≤ 0 := by
  unfold harsanyiInteraction
  have hEmpty : ((∅ : Finset α).biUnion Reach).card = 0 := by simp
  have hUnion : (A ∪ B).biUnion Reach = (A.biUnion Reach) ∪ (B.biUnion Reach) :=
    Finset.union_biUnion
  have hCard : ((A.biUnion Reach) ∪ (B.biUnion Reach)).card +
      ((A.biUnion Reach) ∩ (B.biUnion Reach)).card =
      (A.biUnion Reach).card + (B.biUnion Reach).card :=
    Finset.card_union_add_card_inter _ _
  have hEq :
      (((A ∪ B).biUnion Reach).card : Int) - ((A.biUnion Reach).card : Int) -
      ((B.biUnion Reach).card : Int) + (((∅ : Finset α).biUnion Reach).card : Int) =
      -(((A.biUnion Reach) ∩ (B.biUnion Reach)).card : Int) := by
    rw [hUnion, hEmpty]
    omega
  refine ⟨hEq, ?_⟩
  rw [hEq]
  omega

/-- **Conjunctive (AND) Enabling Closure is Always Synergistic for Disjoint Archives (`I_∧ ≥ 0`):**
    When `A` and `B` are disjoint (`Disjoint A B`) and a target `t ∈ T` is enabled by
    archive `S` (relative to foundation `B₀`) iff ALL prerequisites of `t` lie in `B₀ ∪ S`,
    the Harsanyi interaction dividend `I_∧(A, B)` is always nonnegative (`≥ 0`), equaling the
    exact count of bridge targets unlocked jointly by `A ∪ B` that neither `A` nor `B` unlocks
    alone. -/
theorem harsanyi_conjunctive_nonneg (T : Finset β) (Req : β → Finset α) (B₀ A B : Finset α)
    (hDisj : Disjoint A B) :
    0 ≤ harsanyiInteraction
      (fun S => ((T.filter (fun t => Req t ⊆ B₀ ∪ S)).card : Int)) A B := by
  unfold harsanyiInteraction
  set E0 := T.filter (fun t => Req t ⊆ B₀ ∪ ∅)
  set EA := T.filter (fun t => Req t ⊆ B₀ ∪ A)
  set EB := T.filter (fun t => Req t ⊆ B₀ ∪ B)
  set EAB := T.filter (fun t => Req t ⊆ B₀ ∪ (A ∪ B))
  have hSubUnion : EA ∪ EB ⊆ EAB := by
    intro t ht
    rw [Finset.mem_union] at ht
    rcases ht with htA | htB
    · rw [Finset.mem_filter] at htA ⊢
      refine ⟨htA.1, Finset.Subset.trans htA.2 ?_⟩
      intro x hx
      rw [Finset.mem_union] at hx ⊢
      rcases hx with hx0 | hxA
      · exact Or.inl hx0
      · exact Or.inr (Finset.mem_union_left B hxA)
    · rw [Finset.mem_filter] at htB ⊢
      refine ⟨htB.1, Finset.Subset.trans htB.2 ?_⟩
      intro x hx
      rw [Finset.mem_union] at hx ⊢
      rcases hx with hx0 | hxB
      · exact Or.inl hx0
      · exact Or.inr (Finset.mem_union_right A hxB)
  have hInterEq : EA ∩ EB = E0 := by
    ext t
    simp only [EA, EB, E0, Finset.mem_inter, Finset.mem_filter, Finset.union_empty]
    constructor
    · rintro ⟨⟨htT, htA⟩, ⟨_, htB⟩⟩
      refine ⟨htT, fun x hx => ?_⟩
      have hxA := Finset.mem_union.mp (htA hx)
      have hxB := Finset.mem_union.mp (htB hx)
      rcases hxA with h0 | hA
      · exact h0
      · rcases hxB with h0 | hB
        · exact h0
        · exact False.elim (Finset.disjoint_left.mp hDisj hA hB)
    · rintro ⟨htT, ht0⟩
      exact ⟨⟨htT, Finset.Subset.trans ht0 Finset.subset_union_left⟩,
             ⟨htT, Finset.Subset.trans ht0 Finset.subset_union_left⟩⟩
  have h1 : (EA ∪ EB).card ≤ EAB.card := Finset.card_le_card hSubUnion
  have h3 : (EA ∪ EB).card + (EA ∩ EB).card = EA.card + EB.card :=
    Finset.card_union_add_card_inter EA EB
  rw [hInterEq] at h3
  change (0 : Int) ≤ (EAB.card : Int) - (EA.card : Int) - (EB.card : Int) + (E0.card : Int)
  omega

end HarsanyiSynergy

/-! ## 6. Factored Min-Plus Circuit Monotonicity & Inductive Diamond Extension -/

section FactoredMonotonicity

/-- **Monotonicity and Inductive Extension of Factored Provenance Circuits:**
    (i) Coordinatewise tightening (`c₀' ≤ c₀`, `c₁' ≤ c₁`, `ret' ≤ ret`) lowers the
    factored circuit value `Φ_n`, preserving every existing infeasibility refutation;
    (ii) Extending an `n`-diamond by one stage `(a, b)` via `Fin.snoc` satisfies exact
    inductive factoring `Φ_{n+1} = Φ_n + min a b`. -/
theorem diamondFactored_monotone_and_append {n : Nat}
    (c₀ c₁ c₀' c₁' : Fin n → Int) (ret ret' a b : Int)
    (h0 : ∀ i, c₀' i ≤ c₀ i) (h1 : ∀ i, c₁' i ≤ c₁ i) (hret : ret' ≤ ret) :
    diamondFactored c₀' c₁' ret' ≤ diamondFactored c₀ c₁ ret ∧
    diamondFactored (Fin.snoc c₀ a) (Fin.snoc c₁ b) ret =
      diamondFactored c₀ c₁ ret + min a b := by
  constructor
  · unfold diamondFactored
    refine add_le_add hret ?_
    refine Finset.sum_le_sum (fun i _ => min_le_min (h0 i) (h1 i))
  · unfold diamondFactored
    rw [Fin.sum_univ_castSucc]
    have hLast :
        min (Fin.snoc (α := fun _ => Int) c₀ a (Fin.last n))
            (Fin.snoc (α := fun _ => Int) c₁ b (Fin.last n)) = min a b := by
      simp [Fin.snoc_last]
    have hInit :
        (∑ i : Fin n, min (Fin.snoc (α := fun _ => Int) c₀ a i.castSucc)
                          (Fin.snoc (α := fun _ => Int) c₁ b i.castSucc)) =
        (∑ i : Fin n, min (c₀ i) (c₁ i)) := by
      refine Finset.sum_congr rfl (fun i _ => ?_)
      simp [Fin.snoc_castSucc]
    rw [hInit, hLast]
    ring

end FactoredMonotonicity

/-! ## 7. Archive-Receiver Equivalence, Anonymized Attribution Bound, and Box-Upset Caveat -/

section ArchiveAndSpectralCaveat

/-- Observational equivalence induced by a family of receivers `F : ι → X → Y` (`Vol V Eq. 11.1`). -/
def ArchiveEquiv {ι X Y : Type*} (F : ι → X → Y) (x x' : X) : Prop :=
  ∀ i : ι, F i x = F i x'

/-- **Archive-Receiver Equivalence & Congruence (`Vol V Ch. 11`):**
    `ArchiveEquiv F` is an exact equivalence relation (reflexive, symmetric, transitive),
    and an archive map `q : X → Q` is sufficient for `F` iff `q`-equality refines
    `ArchiveEquiv F` (every receiver factors congruently through `q`). -/
theorem archive_receiver_equiv_congruence {ι X Q Y : Type*} [Nonempty Y]
    (F : ι → X → Y) (q : X → Q) :
    Equivalence (ArchiveEquiv F) ∧
    ((∀ x x' : X, q x = q x' → ArchiveEquiv F x x') ↔
      ∀ i : ι, ∃ g : Q → Y, ∀ x : X, F i x = g (q x)) := by
  refine ⟨⟨fun _ _ => rfl, fun h i => (h i).symm, fun h1 h2 i => (h1 i).trans (h2 i)⟩, ?_⟩
  constructor
  · intro hSuff i
    classical
    refine ⟨fun c => if h : ∃ x : X, q x = c then F i h.choose else Classical.arbitrary Y, ?_⟩
    intro x
    have hex : ∃ x' : X, q x' = q x := ⟨x, rfl⟩
    dsimp only
    rw [dite_eq_left_of_eq_true (eq_true hex)]
    exact (hSuff hex.choose x hex.choose_spec i).symm
  · intro hFact x x' hq i
    rcases hFact i with ⟨g, hg⟩
    rw [hg x, hg x', hq]

/-- **Anonymized Contributor Attribution `1/2` Error Lower Bound (`Vol V P25.md`):**
    If a label-swap symmetry `σ : X → X` leaves an anonymized archive invariant
    (`q (σ x) = q x`) while changing the true contributor identity (`attr (σ x) ≠ attr x`),
    then EVERY deterministic archive reader `g : Q → Y` commits at least one error on EVERY
    swapped pair `(x, σ x)` (forcing error rate `≥ 1/2` on any `σ`-paired dataset). -/
theorem anonymized_attribution_half_error_bound {X Q Y : Type*}
    (q : X → Q) (σ : X → X) (attr : X → Y)
    (hAnon : ∀ x : X, q (σ x) = q x)
    (hFlip : ∀ x : X, attr (σ x) ≠ attr x)
    (g : Q → Y) (x : X) :
    g (q x) ≠ attr x ∨ g (q (σ x)) ≠ attr (σ x) := by
  by_cases h : g (q x) = attr x
  · right
    rw [hAnon x, h]
    exact (hFlip x).symm
  · exact Or.inl h

/-- **Vol V Ch. 11 Box-Upset Obstruction (Spectrum vs. Closure Caveat):**
    On `(ℕ², ≤)`, coordinate threshold conjunctions `x ≥ k₁ ∧ y ≥ k₂` generate only
    coordinate boxes and can NEVER represent the upward-closed set `{(x, y) : x + y ≥ 1}`. -/
theorem box_upset_obstruction :
    ¬ ∃ k₁ k₂ : Nat, ∀ x y : Nat, (k₁ ≤ x ∧ k₂ ≤ y) ↔ 1 ≤ x + y := by
  rintro ⟨k₁, k₂, h⟩
  have h10 : k₁ ≤ 1 ∧ k₂ ≤ 0 := (h 1 0).mpr (by omega)
  have h01 : k₁ ≤ 0 ∧ k₂ ≤ 1 := (h 0 1).mpr (by omega)
  have h00 : 1 ≤ (0 : Nat) + 0 := (h 0 0).mp ⟨by omega, by omega⟩
  omega

end ArchiveAndSpectralCaveat

/-! ## Phase V Radius-Certified Farkas Transfer & Choi-Lam Exact Gram Rank (R57, R58) -/

section PhaseVFarkasRadiusAndChoiLamRank

open Finset

/-- **Phase V Theorem (Radius-Certified Approximate Farkas Infeasibility, R57 / Repairs.radius_check):**
    In exact rational arithmetic, if `y ≥ 0`, dual residual satisfies `|(A^T y)_j| ≤ ε` for
    every coordinate `j`, and `y^T b + ε * R < 0`, then no primal vector `x` with `‖x‖_1 ≤ R`
    can satisfy `A x ≤ b`. -/
theorem farkas_radius_certified_infeasibility {m n : ℕ}
    (A : Fin m → Fin n → ℚ) (b y : Fin m → ℚ) (ε R : ℚ)
    (hy : ∀ i, 0 ≤ y i) (hε : 0 ≤ ε)
    (hRes : ∀ j, |∑ i, y i * A i j| ≤ ε)
    (hMargin : (∑ i, y i * b i) + ε * R < 0) :
    ¬ ∃ x : Fin n → ℚ, (∑ j, |x j|) ≤ R ∧ (∀ i, ∑ j, A i j * x j ≤ b i) := by
  rintro ⟨x, hxR, hxFeas⟩
  have hLower : -(ε * R) ≤ ∑ i, y i * b i := by
    calc
      -(ε * R) ≤ -(ε * ∑ j, |x j|) := neg_le_neg (mul_le_mul_of_nonneg_left hxR hε)
      _ = ∑ j, -(ε * |x j|) := by rw [mul_sum, sum_neg_distrib]
      _ ≤ ∑ j, (∑ i, y i * A i j) * x j := by
        refine sum_le_sum fun j _ => ?_
        have hu := mul_le_mul_of_nonneg_right (hRes j) (abs_nonneg (x j))
        rw [← abs_mul] at hu
        exact (neg_le_neg hu).trans (neg_abs_le _)
      _ = ∑ i, y i * ∑ j, A i j * x j := by
        simp only [sum_mul, mul_sum, mul_assoc]
        rw [sum_comm]
      _ ≤ ∑ i, y i * b i :=
        sum_le_sum fun i _ => mul_le_mul_of_nonneg_left (hxFeas i) (hy i)
  linarith

/-- **Phase V Theorem (Exact Annihilator Unrestricted Farkas Infeasibility, R57 / Repairs.unrestricted_check):**
    When `A^T y = 0` holds identically (`ε = 0`), `y ≥ 0` and `y^T b < 0` certify unrestricted
    global infeasibility over all `x : Fin n → ℚ` with no norm bound `R`. -/
theorem farkas_exact_annihilator_unrestricted_infeasibility {m n : ℕ}
    (A : Fin m → Fin n → ℚ) (b y : Fin m → ℚ)
    (hy : ∀ i, 0 ≤ y i)
    (hAnn : ∀ j, ∑ i, y i * A i j = 0)
    (hMargin : (∑ i, y i * b i) < 0) :
    ¬ ∃ x : Fin n → ℚ, ∀ i, ∑ j, A i j * x j ≤ b i := by
  rintro ⟨x, hx⟩
  apply farkas_radius_certified_infeasibility A b y 0 (∑ j, |x j|) hy le_rfl
  · intro j; simp [hAnn]
  · simpa using hMargin
  · exact ⟨x, le_rfl, hx⟩

/-- **Phase V Theorem (Approximate Residual False-Refutation Witness, R57):**
    For `A = (10^{-10}, -1)^T`, `b = (-1, 0)^T`, and shifted `b' = (-1, 2 * 10^{10})^T`:
    (1) the seed system `A x ≤ b` is genuinely infeasible;
    (2) the shifted system `A x ≤ b'` IS feasible via `x = -10^{10}`;
    (3) yet the approximate dual vector `y = (1, 0)` passes a `10^{-6}` residual check and
        gives `y^T b' = -1 < -10^{-7}`, whereas the true exact annihilator `y_exact = (1, 10^{-10})`
        gives `y_exact^T b' = 1 > 0` and refuses the false cache hit. -/
theorem farkas_residual_false_refutation_witness :
    (¬ ∃ x : ℚ, (1 / 10000000000 : ℚ) * x ≤ -1 ∧ -x ≤ 0) ∧
    (∃ x : ℚ, (1 / 10000000000 : ℚ) * x ≤ -1 ∧ -x ≤ 20000000000) ∧
    ((1 : ℚ) / 10000000000 < 1 / 1000000 ∧
     (1 : ℚ) * (-1) + 0 * 20000000000 < -(1 / 10000000) ∧
     (1 : ℚ) * (-1) + (1 / 10000000000) * 20000000000 = 1) := by
  refine ⟨?_, ?_, ?_⟩
  · rintro ⟨x, h1, h2⟩
    linarith
  · exact ⟨-10000000000, by norm_num, by norm_num⟩
  · norm_num

/-- **Phase V Polynomial Identity & Pivot-Sign Lemma (Choi-Lam SOS Identity, R58):**
    For `P_{α,β}(x,y,z) - b = x^2 y^2 + y^2 z^2 + z^2 x^2 + α(x^2 + y^2 + z^2) - β x y z + (1 - b)`:
    (1) The algebraic decomposition into `3` mixed squares + `3` excess quadratic squares + `1`
        constant term holds identically for all `α, β, b, x, y, z : ℚ`.
    (2) On the boundary `α = β^2 / 36`, the excess quadratic coefficient `α - β^2 / 36` vanishes.
    (3) In the strict interior `α > β^2 / 36` with `b < 1`, both `α - β^2 / 36 > 0` and `1 - b > 0`.
    **Note:** This lemma proves the polynomial identity and coefficient signs; for the explicit
    `7 × 7` symmetric block-diagonal Gram matrix congruence `L * Q * Lᵀ = diag(...)`, exact
    positive-semidefinite/positive-definite equivalence, and machine-checked `Matrix.rank`
    (`Q.rank = 4` on the boundary vs. `Q.rank = 7` in the strict interior), see
    `choi_lam_gram_matrix_congruence_psd_and_exact_rank` immediately below. -/
theorem choi_lam_gram_rank_strict_interior_vs_boundary
    (α β b x y z : ℚ) :
    (x ^ 2 * y ^ 2 + y ^ 2 * z ^ 2 + z ^ 2 * x ^ 2 + α * (x ^ 2 + y ^ 2 + z ^ 2) - β * x * y * z + (1 - b) =
      (x * y - (β / 6) * z) ^ 2 + (y * z - (β / 6) * x) ^ 2 + (z * x - (β / 6) * y) ^ 2 +
      (α - β ^ 2 / 36) * (x ^ 2 + y ^ 2 + z ^ 2) + (1 - b)) ∧
    (α = β ^ 2 / 36 → α - β ^ 2 / 36 = 0) ∧
    (β ^ 2 / 36 < α → b < 1 → 0 < α - β ^ 2 / 36 ∧ 0 < 1 - b) := by
  refine ⟨by ring, ?_, ?_⟩
  · intro h; linarith
  · intro h1 h2; exact ⟨by linarith, by linarith⟩

/-- **Phase VII Theorem (`farkas_exact_shift_requires_strict_neg_pairing`, R57 / P19 §14):**
    Establishes both soundness and necessity of the shifted RHS sign condition `yᵀ b' < 0`
    in exact Farkas certificate reuse:
    (1) *Soundness:* for any `m, n`, `A`, `b'`, `y`, if `y ≥ 0`, `Aᵀ y = 0`, AND `yᵀ b' < 0`,
        then `A x ≤ b'` is globally infeasible (`¬ ∃ x, A x ≤ b'`);
    (2) *Necessity (exact shifted-RHS counterexample):* `y ≥ 0` and `Aᵀ y = 0` alone do NOT
        certify infeasibility of `A x ≤ b'` without verifying `yᵀ b' < 0` — for
        `A = (1, -1)ᵀ`, `y = (1, 1)ᵀ`, seed `b = (-1, 0)ᵀ`, and shifted `b' = (1, 1)ᵀ`,
        we have `y ≥ 0`, `Aᵀ y = 0`, `yᵀ b = -1 < 0` (so the seed system is infeasible),
        yet `yᵀ b' = 2 > 0` and `x = 0` IS feasible for `A x ≤ b'`. -/
theorem farkas_exact_shift_requires_strict_neg_pairing :
    (∀ {m n : ℕ} (A : Fin m → Fin n → ℚ) (b' y : Fin m → ℚ),
      (∀ i, 0 ≤ y i) →
      (∀ j, ∑ i, y i * A i j = 0) →
      (∑ i, y i * b' i) < 0 →
      ¬ ∃ x : Fin n → ℚ, ∀ i, ∑ j, A i j * x j ≤ b' i) ∧
    (let A : Fin 2 → Fin 1 → ℚ := ![![1], ![-1]]
     let y : Fin 2 → ℚ := ![1, 1]
     let b : Fin 2 → ℚ := ![-1, 0]
     let b' : Fin 2 → ℚ := ![1, 1]
     let x : Fin 1 → ℚ := ![0]
     (∀ i, 0 ≤ y i) ∧
     (∀ j, ∑ i, y i * A i j = 0) ∧
     (∑ i, y i * b i = -1) ∧
     (¬ ∃ x₀ : Fin 1 → ℚ, ∀ i, ∑ j, A i j * x₀ j ≤ b i) ∧
     (∑ i, y i * b' i = 2) ∧
     (0 < ∑ i, y i * b' i) ∧
     (∀ i, ∑ j, A i j * x j ≤ b' i)) := by
  refine ⟨?_, ?_⟩
  · intro m n A b' y hy hAnn hNeg
    exact farkas_exact_annihilator_unrestricted_infeasibility A b' y hy hAnn hNeg
  · dsimp only
    have hy : ∀ i : Fin 2, (0 : ℚ) ≤ (![1, 1] : Fin 2 → ℚ) i := by
      intro i; fin_cases i <;> norm_num
    have hAnn : ∀ j : Fin 1, ∑ i : Fin 2, (![1, 1] : Fin 2 → ℚ) i * (![![1], ![-1]] : Fin 2 → Fin 1 → ℚ) i j = 0 := by
      intro j; fin_cases j; simp [Fin.sum_univ_two]
    have hSeedDot : ∑ i : Fin 2, (![1, 1] : Fin 2 → ℚ) i * (![-1, 0] : Fin 2 → ℚ) i = -1 := by
      simp [Fin.sum_univ_two]
    have hSeedInf : ¬ ∃ x₀ : Fin 1 → ℚ, ∀ i : Fin 2,
        ∑ j : Fin 1, (![![1], ![-1]] : Fin 2 → Fin 1 → ℚ) i j * x₀ j ≤ (![-1, 0] : Fin 2 → ℚ) i :=
      farkas_exact_annihilator_unrestricted_infeasibility _ _ _ hy hAnn (by rw [hSeedDot]; norm_num)
    have hShiftDot : ∑ i : Fin 2, (![1, 1] : Fin 2 → ℚ) i * (![1, 1] : Fin 2 → ℚ) i = 2 := by
      simp [Fin.sum_univ_two]; norm_num
    have hFeas : ∀ i : Fin 2,
        ∑ j : Fin 1, (![![1], ![-1]] : Fin 2 → Fin 1 → ℚ) i j * (![0] : Fin 1 → ℚ) j ≤ (![1, 1] : Fin 2 → ℚ) i := by
      intro i; fin_cases i <;> simp
    exact ⟨hy, hAnn, hSeedDot, hSeedInf, hShiftDot, by rw [hShiftDot]; norm_num, hFeas⟩

open scoped Matrix

/-- Explicit `7 × 7` symmetric block-diagonal Gram matrix for the Choi-Lam family
    `P_{α,β}(x, y, z) - b` in the monomial basis `(x y, z, y z, x, z x, y, 1)`:
    three decoupled `2 × 2` blocks `[[1, -β/6], [-β/6, α]]` plus one `1 × 1` block `[1 - b]`. -/
def choiLamGram (α β b : ℚ) : Matrix (Fin 7) (Fin 7) ℚ :=
  !![ 1,      -(β / 6), 0,       0,       0,       0,       0;
     -(β / 6), α,       0,       0,       0,       0,       0;
      0,       0,       1,      -(β / 6), 0,       0,       0;
      0,       0,      -(β / 6), α,       0,       0,       0;
      0,       0,       0,       0,       1,      -(β / 6), 0;
      0,       0,       0,       0,      -(β / 6), α,       0;
      0,       0,       0,       0,       0,       0,       1 - b]

/-- Unit lower-triangular block-elimination matrix `L(β)` satisfying
    `L(β) * choiLamGram α β b * L(β)ᵀ = Matrix.diagonal (choiLamPivots α β b)`. -/
def choiLamCongruenceL (β : ℚ) : Matrix (Fin 7) (Fin 7) ℚ :=
  !![1,     0, 0,     0, 0,     0, 0;
     β / 6, 1, 0,     0, 0,     0, 0;
     0,     0, 1,     0, 0,     0, 0;
     0,     0, β / 6, 1, 0,     0, 0;
     0,     0, 0,     0, 1,     0, 0;
     0,     0, 0,     0, β / 6, 1, 0;
     0,     0, 0,     0, 0,     0, 1]

/-- Exact block-elimination pivot vector `(1, α - β²/36, 1, α - β²/36, 1, α - β²/36, 1 - b)`. -/
def choiLamPivots (α β b : ℚ) : Fin 7 → ℚ :=
  ![1, α - β ^ 2 / 36, 1, α - β ^ 2 / 36, 1, α - β ^ 2 / 36, 1 - b]

/-- Monomial vector `m(x, y, z) = (x y, z, y z, x, z x, y, 1)` indexing `choiLamGram`. -/
def choiLamMonomials (x y z : ℚ) : Fin 7 → ℚ :=
  ![x * y, z, y * z, x, z * x, y, 1]

private lemma choiLamCongruenceL_isLowerTriangular (β : ℚ) :
    (choiLamCongruenceL β).IsLowerTriangular := by
  intro i j hij
  have hlt : i < j := OrderDual.toDual_lt_toDual.mp hij
  fin_cases i <;> fin_cases j <;> simp_all [choiLamCongruenceL]

private lemma choiLamCongruenceL_det (β : ℚ) :
    (choiLamCongruenceL β).det = 1 := by
  rw [Matrix.det_of_isLowerTriangular _ (choiLamCongruenceL_isLowerTriangular β)]
  simp [choiLamCongruenceL, Fin.prod_univ_succ]

private lemma choiLamGram_congruence (α β b : ℚ) :
    choiLamCongruenceL β * choiLamGram α β b * (choiLamCongruenceL β)ᵀ =
      Matrix.diagonal (choiLamPivots α β b) := by
  ext i j
  fin_cases i <;> fin_cases j <;>
    simp [choiLamCongruenceL, choiLamGram, choiLamPivots, Matrix.mul_apply,
      Matrix.diagonal, Fin.sum_univ_succ] <;> ring

private lemma choiLamGram_quadForm (α β b : ℚ) (u : Fin 7 → ℚ) :
    u ⬝ᵥ (choiLamGram α β b *ᵥ u) =
      (u 0 - (β / 6) * u 1) ^ 2 + (α - β ^ 2 / 36) * (u 1) ^ 2 +
      (u 2 - (β / 6) * u 3) ^ 2 + (α - β ^ 2 / 36) * (u 3) ^ 2 +
      (u 4 - (β / 6) * u 5) ^ 2 + (α - β ^ 2 / 36) * (u 5) ^ 2 +
      (1 - b) * (u 6) ^ 2 := by
  simp [choiLamGram, dotProduct, Matrix.mulVec, Fin.sum_univ_succ]
  ring

/-- **Phase VII Theorem (`choi_lam_gram_matrix_congruence_psd_and_exact_rank`, R58):**
    Machine-checked block-elimination, PSD/PD threshold, and exact `Matrix.rank` theorem on
    the explicit `7 × 7` symmetric Choi-Lam Gram matrix `Q = choiLamGram α β b`:
    (1) *Symmetry & polynomial representation:* `Qᵀ = Q` and
        `m(x,y,z)ᵀ Q m(x,y,z) = P_{α,β}(x,y,z) - b` identically;
    (2) *Exact invertible congruence:* `L(β) Q L(β)ᵀ = diag(1, α - β²/36, 1, α - β²/36, 1, α - β²/36, 1 - b)`
        with `det(L(β)) = 1`;
    (3) *Exact PSD equivalence:* `Q` is positive semidefinite (`∀ u, 0 ≤ uᵀ Q u`) iff
        `β² / 36 ≤ α ∧ b ≤ 1`;
    (4) *Exact PD equivalence:* `Q` is strictly positive definite (`∀ u ≠ 0, 0 < uᵀ Q u`) iff
        `β² / 36 < α ∧ b < 1`;
    (5) *Exact boundary `Matrix.rank`:* when `α = β² / 36` and `b < 1`, `(choiLamGram α β b).rank = 4`;
    (6) *Exact strict-interior `Matrix.rank`:* when `β² / 36 < α` and `b < 1`,
        `(choiLamGram α β b).rank = 7`.
    **Scope note (Phase VIII refinement):** Ranks `4` vs. `7` here characterize the explicit
    `7 × 7` permutation-symmetric block-diagonal Gram family `choiLamGram α β b`. Dropping
    permutation symmetry while keeping the positive constant margin `1 - b` in an isolated
    block compresses the Gram rank to at most `5` everywhere on `0 ≤ s ≤ 3a` (and `4` on
    `s ∈ {a, 3a}`), while mixing the constant into the linear-quadratic blocks achieves
    unrestricted Gram rank `4` on the interior hypersurface `1 - b = d(3d + u²)`; see
    `choi_lam_unrestricted_five_square_compressed_gram` and
    `choi_lam_isolated_constant_rank4_forces_boundary` below (crediting the independent
    reviewer's constant-mixing Gram rank supplement). -/
theorem choi_lam_gram_matrix_congruence_psd_and_exact_rank (α β b : ℚ) :
    (choiLamGram α β b)ᵀ = choiLamGram α β b ∧
    (∀ x y z : ℚ,
      choiLamMonomials x y z ⬝ᵥ (choiLamGram α β b *ᵥ choiLamMonomials x y z) =
        x ^ 2 * y ^ 2 + y ^ 2 * z ^ 2 + z ^ 2 * x ^ 2 +
          α * (x ^ 2 + y ^ 2 + z ^ 2) - β * x * y * z + (1 - b)) ∧
    ((choiLamCongruenceL β).det = 1 ∧
      choiLamCongruenceL β * choiLamGram α β b * (choiLamCongruenceL β)ᵀ =
        Matrix.diagonal (choiLamPivots α β b)) ∧
    ((∀ u : Fin 7 → ℚ, 0 ≤ u ⬝ᵥ (choiLamGram α β b *ᵥ u)) ↔
      (β ^ 2 / 36 ≤ α ∧ b ≤ 1)) ∧
    ((∀ u : Fin 7 → ℚ, u ≠ 0 → 0 < u ⬝ᵥ (choiLamGram α β b *ᵥ u)) ↔
      (β ^ 2 / 36 < α ∧ b < 1)) ∧
    (α = β ^ 2 / 36 → b < 1 → (choiLamGram α β b).rank = 4) ∧
    (β ^ 2 / 36 < α → b < 1 → (choiLamGram α β b).rank = 7) := by
  have hSymm : (choiLamGram α β b)ᵀ = choiLamGram α β b := by
    ext i j
    fin_cases i <;> fin_cases j <;> simp [choiLamGram]
  have hPoly : ∀ x y z : ℚ,
      choiLamMonomials x y z ⬝ᵥ (choiLamGram α β b *ᵥ choiLamMonomials x y z) =
        x ^ 2 * y ^ 2 + y ^ 2 * z ^ 2 + z ^ 2 * x ^ 2 +
          α * (x ^ 2 + y ^ 2 + z ^ 2) - β * x * y * z + (1 - b) := by
    intro x y z
    rw [choiLamGram_quadForm]
    simp [choiLamMonomials]
    ring
  have hDetL : (choiLamCongruenceL β).det = 1 := choiLamCongruenceL_det β
  have hCong := choiLamGram_congruence α β b
  have hRankEq : (choiLamGram α β b).rank = (Matrix.diagonal (choiLamPivots α β b)).rank := by
    have hDetLNe : (choiLamCongruenceL β).det ≠ 0 := by rw [hDetL]; norm_num
    have hDetLTNe : ((choiLamCongruenceL β)ᵀ).det ≠ 0 := by
      rw [Matrix.det_transpose, hDetL]; norm_num
    rw [← hCong]
    rw [Matrix.rank_mul_eq_left_of_det_ne_zero (choiLamCongruenceL β)ᵀ
          (choiLamCongruenceL β * choiLamGram α β b) hDetLTNe]
    rw [Matrix.rank_mul_eq_right_of_det_ne_zero (choiLamCongruenceL β) (choiLamGram α β b) hDetLNe]
  have hPSD : (∀ u : Fin 7 → ℚ, 0 ≤ u ⬝ᵥ (choiLamGram α β b *ᵥ u)) ↔
      (β ^ 2 / 36 ≤ α ∧ b ≤ 1) := by
    constructor
    · intro hPos
      have h1 := hPos ![β / 6, 1, 0, 0, 0, 0, 0]
      have h2 := hPos ![0, 0, 0, 0, 0, 0, 1]
      rw [choiLamGram_quadForm] at h1 h2
      simp only [Matrix.cons_val_zero, Matrix.cons_val_one, Matrix.cons_val] at h1 h2
      constructor <;> linarith
    · rintro ⟨hα, hb⟩ u
      rw [choiLamGram_quadForm]
      have hp : 0 ≤ α - β ^ 2 / 36 := by linarith
      have hq : 0 ≤ 1 - b := by linarith
      positivity
  have hPD : (∀ u : Fin 7 → ℚ, u ≠ 0 → 0 < u ⬝ᵥ (choiLamGram α β b *ᵥ u)) ↔
      (β ^ 2 / 36 < α ∧ b < 1) := by
    constructor
    · intro hPos
      have hu1 : (![β / 6, 1, 0, 0, 0, 0, 0] : Fin 7 → ℚ) ≠ 0 := by
        intro hEq
        have hVal := congrFun hEq 1
        simp at hVal
      have hu2 : (![0, 0, 0, 0, 0, 0, 1] : Fin 7 → ℚ) ≠ 0 := by
        intro hEq
        have hVal := congrFun hEq 6
        simp at hVal
      have h1 := hPos _ hu1
      have h2 := hPos _ hu2
      rw [choiLamGram_quadForm] at h1 h2
      simp only [Matrix.cons_val_zero, Matrix.cons_val_one, Matrix.cons_val] at h1 h2
      constructor <;> linarith
    · rintro ⟨hα, hb⟩ u hu
      rw [choiLamGram_quadForm]
      have hp : 0 < α - β ^ 2 / 36 := by linarith
      have hq : 0 < 1 - b := by linarith
      by_contra hLe
      push Not at hLe
      have hSq0 : 0 ≤ (u 0 - (β / 6) * u 1) ^ 2 := sq_nonneg _
      have hSq1 : 0 ≤ (α - β ^ 2 / 36) * (u 1) ^ 2 := mul_nonneg (le_of_lt hp) (sq_nonneg _)
      have hSq2 : 0 ≤ (u 2 - (β / 6) * u 3) ^ 2 := sq_nonneg _
      have hSq3 : 0 ≤ (α - β ^ 2 / 36) * (u 3) ^ 2 := mul_nonneg (le_of_lt hp) (sq_nonneg _)
      have hSq4 : 0 ≤ (u 4 - (β / 6) * u 5) ^ 2 := sq_nonneg _
      have hSq5 : 0 ≤ (α - β ^ 2 / 36) * (u 5) ^ 2 := mul_nonneg (le_of_lt hp) (sq_nonneg _)
      have hSq6 : 0 ≤ (1 - b) * (u 6) ^ 2 := mul_nonneg (le_of_lt hq) (sq_nonneg _)
      have hp1 : (α - β ^ 2 / 36) * (u 1) ^ 2 = 0 := by linarith
      have hp3 : (α - β ^ 2 / 36) * (u 3) ^ 2 = 0 := by linarith
      have hp5 : (α - β ^ 2 / 36) * (u 5) ^ 2 = 0 := by linarith
      have hq6 : (1 - b) * (u 6) ^ 2 = 0 := by linarith
      have hu1 : u 1 = 0 := sq_eq_zero_iff.mp ((mul_eq_zero.mp hp1).resolve_left (ne_of_gt hp))
      have hu3 : u 3 = 0 := sq_eq_zero_iff.mp ((mul_eq_zero.mp hp3).resolve_left (ne_of_gt hp))
      have hu5 : u 5 = 0 := sq_eq_zero_iff.mp ((mul_eq_zero.mp hp5).resolve_left (ne_of_gt hp))
      have hu6 : u 6 = 0 := sq_eq_zero_iff.mp ((mul_eq_zero.mp hq6).resolve_left (ne_of_gt hq))
      have h0z : (u 0 - (β / 6) * u 1) ^ 2 = 0 := by linarith
      have h2z : (u 2 - (β / 6) * u 3) ^ 2 = 0 := by linarith
      have h4z : (u 4 - (β / 6) * u 5) ^ 2 = 0 := by linarith
      have hu0 : u 0 = 0 := by
        have := sq_eq_zero_iff.mp h0z
        rw [hu1] at this; linarith
      have hu2 : u 2 = 0 := by
        have := sq_eq_zero_iff.mp h2z
        rw [hu3] at this; linarith
      have hu4 : u 4 = 0 := by
        have := sq_eq_zero_iff.mp h4z
        rw [hu5] at this; linarith
      apply hu
      funext i
      fin_cases i <;> simp [hu0, hu1, hu2, hu3, hu4, hu5, hu6]
  have hRankBdry : α = β ^ 2 / 36 → b < 1 → (choiLamGram α β b).rank = 4 := by
    intro hα hb
    rw [hRankEq, Matrix.rank_diagonal]
    have hZero : α - β ^ 2 / 36 = 0 := by linarith
    have h1b : 1 - b ≠ 0 := by linarith
    have hCard : Fintype.card {i : Fin 7 // choiLamPivots α β b i ≠ 0} =
        (Finset.univ.filter (fun i : Fin 7 => choiLamPivots α β b i ≠ 0)).card :=
      Fintype.card_subtype _
    rw [hCard]
    have hFilt : Finset.univ.filter (fun i : Fin 7 => choiLamPivots α β b i ≠ 0) =
        ({0, 2, 4, 6} : Finset (Fin 7)) := by
      ext i
      fin_cases i <;> simp [choiLamPivots, hZero, h1b]
    rw [hFilt]
    decide
  have hRankInt : β ^ 2 / 36 < α → b < 1 → (choiLamGram α β b).rank = 7 := by
    intro hα hb
    rw [hRankEq, Matrix.rank_diagonal]
    have hPos : α - β ^ 2 / 36 ≠ 0 := by linarith
    have h1b : 1 - b ≠ 0 := by linarith
    have hAll : ∀ i : Fin 7, choiLamPivots α β b i ≠ 0 := by
      intro i
      fin_cases i
      · exact one_ne_zero
      · exact hPos
      · exact one_ne_zero
      · exact hPos
      · exact one_ne_zero
      · exact hPos
      · exact h1b
    have hCard : Fintype.card {i : Fin 7 // choiLamPivots α β b i ≠ 0} =
        (Finset.univ.filter (fun i : Fin 7 => choiLamPivots α β b i ≠ 0)).card :=
      Fintype.card_subtype _
    rw [hCard, Finset.filter_true_of_mem (fun i _ => hAll i)]
    simp
  exact ⟨hSymm, hPoly, ⟨hDetL, hCong⟩, hPSD, hPD, hRankBdry, hRankInt⟩

end PhaseVFarkasRadiusAndChoiLamRank

/-! ## Phase VIII: Nonzero-Residual Feasibility & Unrestricted / Constant-Mixing Gram Compression -/

section PhaseVIIIFarkasResidualAndCompressedGram

open Finset

/-- **Phase VIII Theorem (`farkas_nonzero_residual_admits_feasible_negative_shift`):**
    Strengthens the single-matrix witness `farkas_residual_false_refutation_witness` to EVERY
    rational matrix `A : Fin m → Fin n → ℚ` and EVERY dual vector `y : Fin m → ℚ` (with no
    sign assumption needed on `y`): whenever the dual residual `v_j = (Aᵀ y)_j` has at least
    one nonzero coordinate, choosing `x = -Aᵀ y` and `b = A x` produces a feasible system
    `A x ≤ b` whose shifted RHS pairing satisfies `yᵀ b = -‖Aᵀ y‖₂² < 0`. Hence ANY nonzero
    dual residual invalidates unrestricted RHS-shift reuse. -/
theorem farkas_nonzero_residual_admits_feasible_negative_shift {m n : ℕ}
    (A : Fin m → Fin n → ℚ) (y : Fin m → ℚ)
    (h : ∃ j, (∑ i, y i * A i j) ≠ 0) :
    ∃ (x : Fin n → ℚ) (b : Fin m → ℚ),
      (∀ i, (∑ j, A i j * x j) ≤ b i) ∧ (∑ i, y i * b i) < 0 := by
  let v : Fin n → ℚ := fun j => ∑ i, y i * A i j
  let x : Fin n → ℚ := fun j => -(v j)
  let b : Fin m → ℚ := fun i => ∑ j, A i j * x j
  refine ⟨x, b, fun _ => le_rfl, ?_⟩
  have pos : 0 < ∑ j, (v j) ^ 2 := by
    obtain ⟨j, hj⟩ := h
    exact Finset.sum_pos' (fun i _ => sq_nonneg (v i))
      ⟨j, Finset.mem_univ _, sq_pos_of_ne_zero hj⟩
  calc
    (∑ i, y i * b i) = ∑ i, ∑ j, (y i * A i j) * x j := by
      simp only [b, Finset.mul_sum, mul_assoc]
    _ = ∑ j, ∑ i, (y i * A i j) * x j := Finset.sum_comm
    _ = -(∑ j, (v j) ^ 2) := by
      rw [← Finset.sum_neg_distrib]
      refine Finset.sum_congr rfl ?_
      intro j _
      rw [← Finset.sum_mul]
      change v j * (-v j) = -(v j) ^ 2
      ring
    _ < 0 := neg_lt_zero.mpr pos

/-- Parameterized Choi--Lam ternary quartic over `ℝ` with `α = a²` and `β = 2 s`:
    `P_{a,s}(x, y, z) = (y z)² + (z x)² + (x y)² + a² (x² + y² + z²) - 2 s x y z + 1`. -/
def choiLamParamQuartic (a s x y z : ℝ) : ℝ :=
  (y * z) ^ 2 + (z * x) ^ 2 + (x * y) ^ 2 + a ^ 2 * (x ^ 2 + y ^ 2 + z ^ 2) - 2 * s * x * y * z + 1

/-- **Phase VIII Theorem (`choi_lam_unrestricted_five_square_compressed_gram`):**
    Formalizes the independent reviewer's constant-mixing and asymmetric Gram-rank compression
    supplement for P25 §5:
    (1) *Asymmetric 5-square separated-constant compression:* for EVERY `a ≥ 0` and
        `0 ≤ s ≤ 3 a`, dropping permutation symmetry across the three `2 × 2` blocks produces
        real `(u, v, w)` with `u² = v² = a²`, `u + v + w = s`, `0 ≤ a² - w²`, and exact identity
        `choiLamParamQuartic a s x y z - b = (yz - ux)² + (zx - vy)² + (xy - wz)² + (√(a² - w²) z)² + (1 - b)`,
        yielding Gram rank at most `5` throughout the interior (vs. `7` for the symmetric
        block-diagonal ansatz `choiLamGram`), collapsing to rank `4` iff `w² = a² ↔ s = a ∨ s = 3 a`.
    (2) *Constant-mixing 4-square hypersurface:* putting `u = s / 3` and `d = a² - u² ≥ 0`,
        mixing the constant margin `c = 1 - b = d (3 d + u²)` into the linear-quadratic blocks
        achieves an exact 4-square decomposition
        `(yz - ux - d)² + (zx - uy - d)² + (xy - uz - d)² + (√d (x + y + z - u))²`
        even in the strict interior (e.g. `a = 1, s = 0, c = 3`), confirming that permutation-symmetric
        block rank (`7`), separated-constant minimum rank (`5`), and unrestricted Gram minimum
        rank (`4` on `c = d(3d + u²)`) are three distinct certificate specifications. -/
theorem choi_lam_unrestricted_five_square_compressed_gram (a s : ℝ)
    (ha : 0 ≤ a) (hs : 0 ≤ s) (h : s ≤ 3 * a) :
    (∃ u v w : ℝ, u ^ 2 = a ^ 2 ∧ v ^ 2 = a ^ 2 ∧ u + v + w = s ∧ 0 ≤ a ^ 2 - w ^ 2 ∧
      (w ^ 2 = a ^ 2 ↔ s = a ∨ s = 3 * a) ∧
      ∀ x y z b : ℝ, choiLamParamQuartic a s x y z - b =
        (y * z - u * x) ^ 2 + (z * x - v * y) ^ 2 + (x * y - w * z) ^ 2 +
        (Real.sqrt (a ^ 2 - w ^ 2) * z) ^ 2 + (1 - b)) ∧
    (let u := s / 3
     let d := a ^ 2 - u ^ 2
     0 ≤ d ∧
     ∀ x y z : ℝ,
       choiLamParamQuartic a s x y z - (1 - d * (3 * d + u ^ 2)) =
         (y * z - u * x - d) ^ 2 + (z * x - u * y - d) ^ 2 + (x * y - u * z - d) ^ 2 +
         (Real.sqrt d * (x + y + z - u)) ^ 2) := by
  constructor
  · by_cases small : s ≤ a
    · have pos : 0 ≤ a ^ 2 - s ^ 2 := by nlinarith
      refine ⟨a, -a, s, rfl, by ring, by ring, pos, ?_, ?_⟩
      · constructor
        · intro heq
          left
          nlinarith
        · rintro (heq | heq)
          · rw [heq]
          · have : s = a := by linarith
            rw [this]
      · intro x y z b
        rw [mul_pow (Real.sqrt _) z, Real.sq_sqrt pos]
        unfold choiLamParamQuartic
        ring
    · have lo : 0 < (s - 2 * a) + a := by linarith
      have hi : 0 ≤ a - (s - 2 * a) := by linarith
      have pos : 0 ≤ a ^ 2 - (s - 2 * a) ^ 2 := by nlinarith [mul_nonneg lo.le hi]
      refine ⟨a, a, s - 2 * a, rfl, rfl, by ring, pos, ?_, ?_⟩
      · constructor
        · intro heq
          right
          by_contra neq
          have gt : 0 < a - (s - 2 * a) := by
            have : s < 3 * a := lt_of_le_of_ne h neq
            linarith
          nlinarith [mul_pos lo gt]
        · rintro (heq | heq)
          · linarith
          · rw [heq]
            ring
      · intro x y z b
        rw [mul_pow (Real.sqrt _) z, Real.sq_sqrt pos]
        unfold choiLamParamQuartic
        ring
  · dsimp only
    have hd : 0 ≤ a ^ 2 - (s / 3) ^ 2 := by nlinarith
    refine ⟨hd, ?_⟩
    intro x y z
    rw [mul_pow (Real.sqrt _) _, Real.sq_sqrt hd]
    unfold choiLamParamQuartic
    ring

/-- **Phase VIII Theorem (`choi_lam_isolated_constant_rank4_forces_boundary`):**
    Formalizes the scalar saturation step of the independent reviewer's constant-mixing Gram
    rank supplement (`P25Gram.lean` / `90-Gram.md`): when a positive constant margin `1 - b > 0`
    is isolated in its own orthogonal 1D block, any rank-4 Gram representation leaves only 3
    orthogonal dimensions for `(yz, zx, xy)` and forces the three linear correlation scalars
    `(u, v, w)` to saturate `u² = v² = w² = a²` with `u + v + w = s`; for `a ≥ 0` and `s ≥ 0`,
    these equations force the boundary locus `s = a ∨ s = 3 * a`. -/
theorem choi_lam_isolated_constant_rank4_forces_boundary (a s u v w : ℝ)
    (ha : 0 ≤ a) (hs : 0 ≤ s)
    (ht : u + v + w = s) (hu : u ^ 2 = a ^ 2) (hv : v ^ 2 = a ^ 2) (hw : w ^ 2 = a ^ 2) :
    s = a ∨ s = 3 * a := by
  have sign : ∀ x : ℝ, x ^ 2 = a ^ 2 → x = a ∨ x = -a := by
    intro x hx
    have : (x - a) * (x + a) = 0 := by nlinarith
    rcases mul_eq_zero.mp this with hp | hp
    · left
      linarith
    · right
      linarith
  by_contra bad
  push Not at bad
  rcases sign u hu with e₁ | e₁ <;> rcases sign v hv with e₂ | e₂ <;>
    rcases sign w hw with e₃ | e₃ <;> first | exact bad.1 (by linarith) | exact bad.2 (by linarith)

end PhaseVIIIFarkasResidualAndCompressedGram

end Noetarium.Category.ProofGenerativity

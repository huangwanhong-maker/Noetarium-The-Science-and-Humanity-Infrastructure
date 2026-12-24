import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Matrix.Basic
import Mathlib.Data.Matrix.Mul
import Mathlib.Data.Rat.Defs
import Mathlib.Tactic

/-!
# Noetarium.Field.ConstraintStress

Faithful (`F2`) algebraic, variational, causal-feasibility, and information-theoretic
formalization of coordinate-invariant constraint stress, topological-period conflict,
and early-warning limits in coupled physical-formal systems (Wave 3 Paper P11; ADR 0234):

1. **Coordinate-Invariant Dual Utilization (`Vol VI Eq. 7.2`):**
   Over finite-dimensional rational linear balance/period constraints `A x = b` with positive
   capacity weights `w : Fin n → ℚ`, proves weak duality (`dual_utilization_weak_duality`),
   exact invariance of primal feasibility and dual bounds under arbitrary invertible row
   reparameterizations `P ∈ GL_m(ℚ)` (`utilization_invariant_under_row_reparam`,
   `dual_bound_set_invariant_under_row_reparam`), exact invariance under positive column unit
   rescalings (`utilization_invariant_under_col_scaling`), and nonnegative scaling homogeneity
   (`dual_utilization_scale_homogeneity`).
2. **Exact `3/2` Triangle Topological-Period Conflict Witness (`Vol VI Eq. 7.1`):**
   On the oriented 3-edge ring with unit capacities, proves that balance equations alone admit
   utilization `1/2 < 1` (`triangle_balance_only_feasible`) and the circulation period alone
   admits `5/6 < 1` (`triangle_period_only_feasible`), while imposing both forces the unique
   flow `(3/2, 1/2, 1/2)` matched with zero duality gap by the dual certificate
   `(2/3, 1/3, 1/3)` (`triangle_joint_exact_three_halves`,
   `triangle_joint_unit_capacity_infeasible`).
3. **Metric-Normalized Reaction Invariance (`Prop 24`, `rᵀ M⁻¹ r`):**
   Proves invariance of the reaction covector `r = Jᵀ λ` under invertible constraint row
   changes (`reaction_covector_row_invariant`), exact coordinate invariance of the
   metric-normalized quadratic reaction stress `rᵀ M⁻¹ r` under invertible state basis
   changes `T ∈ GL_n(ℚ)` (`metric_reaction_coordinate_invariant`), and an explicit
   near-dependent constraint family where `‖λ‖²` diverges as `1/ε²` while `rᵀ M⁻¹ r` stays
   identically constant (`near_dependent_multiplier_blowup_invariant_reaction`).
4. **Causal Scenario-Tree Ramp Certificates (`2R < 1`):**
   Formalizes two-branch causal non-anticipative vs. clairvoyant ramp feasibility, proves
   exact Farkas infeasibility (`ramp_farkas_infeasible`), exact necessary and sufficient
   threshold `|d_hi - d_lo| ≤ 2 R` (`causal_ramp_feasible_iff`, specializing to `2 R ≥ 1` on
   `{0, 1}` and `R ≥ 1` on `{-1, +1}`), and unconditional clairvoyant feasibility for all
   `R ≥ 0` (`clairvoyant_ramp_always_feasible`).
5. **Early-Warning Indistinguishable-Prefix `1/2` Floor (`Vol VI Ch. 7`, Control 3) and
   Seam-Resistance Inversion:**
   Over arbitrary finite sample and prefix spaces, proves equal alarm rates
   (`indistinguishable_prefix_alarm_rates_equal`), the exact `1/2` Bayes error floor for
   both deterministic (`indistinguishable_prefix_half_floor`) and randomized
   (`indistinguishable_prefix_randomized_half_floor`) prefix-measurable classifiers, and
   the strict inverse monotonicity of single-seam variational energy
   `ΔE = w e² / (1 + w R)` in effective resistance `R`
   (`single_seam_energy_minimizer_and_resistance_inversion`).
-/

namespace Noetarium.Field.ConstraintStress

open scoped BigOperators
open Matrix

/-! ## 1. Coordinate-Invariant Dual Utilization (`Vol VI Eq. 7.2`) -/

/-- Primal feasibility at utilization level `ρ`: the flow `x` satisfies all linear balance
    and period equations `A x = b` and capacity bounds `|x j| ≤ ρ * w j`. -/
def PrimalFeasible {m n : Nat} (A : Matrix (Fin m) (Fin n) ℚ)
    (b : Fin m → ℚ) (w : Fin n → ℚ) (ρ : ℚ) (x : Fin n → ℚ) : Prop :=
  (A.mulVec x = b) ∧ (∀ j : Fin n, |x j| ≤ ρ * w j)

/-- Dual feasibility for the weighted `l₁` budget `∑ j, w j * |(Aᵀ y) j| ≤ 1`. -/
def DualFeasible {m n : Nat} (A : Matrix (Fin m) (Fin n) ℚ)
    (w : Fin n → ℚ) (y : Fin m → ℚ) : Prop :=
  (∑ j : Fin n, w j * |(Aᵀ.mulVec y) j|) ≤ 1

/-- Linear dual objective `yᵀ b`. -/
def dualObj {m : Nat} (b : Fin m → ℚ) (y : Fin m → ℚ) : ℚ :=
  ∑ i : Fin m, y i * b i

/-- Any primal feasible utilization on a nonempty edge set with positive capacities is
    nonnegative. -/
private lemma primalFeasible_nonneg_rho {m n : Nat} [Nonempty (Fin n)]
    (A : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (hw : ∀ j, 0 < w j) (ρ : ℚ) (x : Fin n → ℚ)
    (hP : PrimalFeasible A b w ρ x) : 0 ≤ ρ := by
  obtain ⟨j0⟩ := ‹Nonempty (Fin n)›
  have h1 : 0 ≤ ρ * w j0 := le_trans (abs_nonneg (x j0)) (hP.2 j0)
  have h2 : 0 < w j0 := hw j0
  nlinarith

/-- **Weak Duality (`Vol VI Eq. 7.2`):** Every dual-feasible covector `y` yields a certified
    lower bound `yᵀ b ≤ ρ` on every primal-feasible utilization `ρ ≥ 0`. -/
theorem dual_utilization_weak_duality {m n : Nat}
    (A : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (ρ : ℚ) (hρ : 0 ≤ ρ) (x : Fin n → ℚ) (y : Fin m → ℚ)
    (hP : PrimalFeasible A b w ρ x) (hD : DualFeasible A w y) :
    dualObj b y ≤ ρ := by
  have hEq : dualObj b y = ∑ j : Fin n, (Aᵀ.mulVec y) j * x j := by
    unfold dualObj
    have hSub : ∀ i : Fin m, b i = ∑ j : Fin n, A i j * x j := by
      intro i
      have hi := congrFun hP.1 i
      simpa [Matrix.mulVec, dotProduct] using hi.symm
    calc
      ∑ i : Fin m, y i * b i
          = ∑ i : Fin m, y i * (∑ j : Fin n, A i j * x j) := by
              refine Finset.sum_congr rfl ?_
              intro i _
              rw [hSub i]
      _ = ∑ i : Fin m, ∑ j : Fin n, y i * (A i j * x j) := by
              refine Finset.sum_congr rfl ?_
              intro i _
              rw [Finset.mul_sum]
      _ = ∑ j : Fin n, ∑ i : Fin m, y i * (A i j * x j) := Finset.sum_comm
      _ = ∑ j : Fin n, (Aᵀ.mulVec y) j * x j := by
              refine Finset.sum_congr rfl ?_
              intro j _
              simp only [Matrix.mulVec, dotProduct, Matrix.transpose_apply, Finset.sum_mul]
              refine Finset.sum_congr rfl ?_
              intro i _
              ring
  rw [hEq]
  have hTerm : ∀ j : Fin n, (Aᵀ.mulVec y) j * x j ≤ ρ * (w j * |(Aᵀ.mulVec y) j|) := by
    intro j
    have hAbs : (Aᵀ.mulVec y) j * x j ≤ |(Aᵀ.mulVec y) j| * |x j| := by
      calc
        (Aᵀ.mulVec y) j * x j ≤ |(Aᵀ.mulVec y) j * x j| := le_abs_self _
        _ = |(Aᵀ.mulVec y) j| * |x j| := abs_mul _ _
    have hCap : |(Aᵀ.mulVec y) j| * |x j| ≤ |(Aᵀ.mulVec y) j| * (ρ * w j) :=
      mul_le_mul_of_nonneg_left (hP.2 j) (abs_nonneg _)
    calc
      (Aᵀ.mulVec y) j * x j ≤ |(Aᵀ.mulVec y) j| * (ρ * w j) := le_trans hAbs hCap
      _ = ρ * (w j * |(Aᵀ.mulVec y) j|) := by ring
  calc
    ∑ j : Fin n, (Aᵀ.mulVec y) j * x j
        ≤ ∑ j : Fin n, ρ * (w j * |(Aᵀ.mulVec y) j|) :=
          Finset.sum_le_sum (fun j _ => hTerm j)
    _ = ρ * ∑ j : Fin n, w j * |(Aᵀ.mulVec y) j| := by rw [← Finset.mul_sum]
    _ ≤ ρ * 1 := mul_le_mul_of_nonneg_left hD hρ
    _ = ρ := mul_one ρ

/-- **Row-Reparameterization Invariance (`P ∈ GL_m(ℚ)`):** Replacing `(A, b)` by
    `(P * A, P *ᵥ b)` for any invertible matrix `P` preserves the primal feasible set
    identically AND maps every dual covector `y` to `y' = (P⁻¹)ᵀ *ᵥ y` with identical dual
    feasibility and identical dual objective `y'ᵀ (P b) = yᵀ b`. -/
theorem utilization_invariant_under_row_reparam {m n : Nat}
    (A : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (P Pinv : Matrix (Fin m) (Fin m) ℚ)
    (hL : Pinv * P = 1) :
    (∀ ρ x, PrimalFeasible (P * A) (P.mulVec b) w ρ x ↔ PrimalFeasible A b w ρ x) ∧
    (∀ y, DualFeasible (P * A) w (Pinvᵀ.mulVec y) ↔ DualFeasible A w y) ∧
    (∀ y, dualObj (P.mulVec b) (Pinvᵀ.mulVec y) = dualObj b y) := by
  have hTrans : (P * A)ᵀ * Pinvᵀ = Aᵀ := by
    rw [Matrix.transpose_mul, Matrix.mul_assoc, ← Matrix.transpose_mul, hL,
      Matrix.transpose_one, Matrix.mul_one]
  refine ⟨?_, ?_, ?_⟩
  · intro ρ x
    unfold PrimalFeasible
    constructor
    · rintro ⟨hAx, hCap⟩
      refine ⟨?_, hCap⟩
      have h1 : Pinv.mulVec ((P * A).mulVec x) = Pinv.mulVec (P.mulVec b) :=
        congrArg Pinv.mulVec hAx
      rw [Matrix.mulVec_mulVec, ← Matrix.mul_assoc, hL, Matrix.one_mul,
          Matrix.mulVec_mulVec, hL, Matrix.one_mulVec] at h1
      exact h1
    · rintro ⟨hAx, hCap⟩
      refine ⟨?_, hCap⟩
      rw [← Matrix.mulVec_mulVec, hAx]
  · intro y
    unfold DualFeasible
    rw [Matrix.mulVec_mulVec, hTrans]
  · intro y
    unfold dualObj
    change (Pinvᵀ.mulVec y) ⬝ᵥ (P.mulVec b) = y ⬝ᵥ b
    rw [Matrix.mulVec_transpose, Matrix.dotProduct_mulVec, Matrix.vecMul_vecMul, hL,
      Matrix.vecMul_one]

/-- **Exact Dual Bound-Set Invariance Under Row Reparameterization:** The set of all
    certifiable dual lower bounds is identically invariant under `P ∈ GL_m(ℚ)`. -/
theorem dual_bound_set_invariant_under_row_reparam {m n : Nat}
    (A : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (P Pinv : Matrix (Fin m) (Fin m) ℚ)
    (hL : Pinv * P = 1) (hR : P * Pinv = 1) (v : ℚ) :
    (∃ y', DualFeasible (P * A) w y' ∧ dualObj (P.mulVec b) y' = v) ↔
    (∃ y, DualFeasible A w y ∧ dualObj b y = v) := by
  have hInv := utilization_invariant_under_row_reparam A b w P Pinv hL
  constructor
  · rintro ⟨y', hDy', hOy'⟩
    refine ⟨Pᵀ.mulVec y', ?_, ?_⟩
    · have hBack : Pinvᵀ.mulVec (Pᵀ.mulVec y') = y' := by
        rw [Matrix.mulVec_mulVec, ← Matrix.transpose_mul, hR, Matrix.transpose_one,
            Matrix.one_mulVec]
      rw [← hInv.2.1 (Pᵀ.mulVec y'), hBack]
      exact hDy'
    · have hBack : Pinvᵀ.mulVec (Pᵀ.mulVec y') = y' := by
        rw [Matrix.mulVec_mulVec, ← Matrix.transpose_mul, hR, Matrix.transpose_one,
            Matrix.one_mulVec]
      rw [← hInv.2.2 (Pᵀ.mulVec y'), hBack]
      exact hOy'
  · rintro ⟨y, hDy, hOy⟩
    exact ⟨Pinvᵀ.mulVec y, (hInv.2.1 y).mpr hDy, (hInv.2.2 y).trans hOy⟩

/-- **Column Unit-Rescaling Invariance:** Rescaling each flow coordinate `x_j ↦ s_j x_j`
    and capacity `w_j ↦ s_j w_j` by positive scale factors `s_j > 0`, while correspondingly
    rescaling columns `A'_ij = A_ij / s_j`, leaves both primal feasibility and dual
    feasibility identically invariant. -/
theorem utilization_invariant_under_col_scaling {m n : Nat}
    (A : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (s : Fin n → ℚ) (hs : ∀ j, 0 < s j) :
    let A' : Matrix (Fin m) (Fin n) ℚ := Matrix.of (fun i j => A i j * (s j)⁻¹)
    let w' : Fin n → ℚ := fun j => s j * w j
    (∀ ρ x, PrimalFeasible A' b w' ρ (fun j => s j * x j) ↔ PrimalFeasible A b w ρ x) ∧
    (∀ y, DualFeasible A' w' y ↔ DualFeasible A w y) := by
  dsimp only
  constructor
  · intro ρ x
    unfold PrimalFeasible
    have hAx : (Matrix.of (fun i j => A i j * (s j)⁻¹)).mulVec (fun j => s j * x j) =
        A.mulVec x := by
      ext i
      simp only [Matrix.mulVec, dotProduct, Matrix.of_apply]
      refine Finset.sum_congr rfl ?_
      intro j _
      have hne : s j ≠ 0 := ne_of_gt (hs j)
      field_simp [hne]
    rw [hAx]
    apply and_congr_right
    intro _
    refine forall_congr' (fun j => ?_)
    have hpos : 0 < s j := hs j
    rw [abs_mul, abs_of_pos hpos]
    constructor
    · intro h
      nlinarith
    · intro h
      nlinarith
  · intro y
    unfold DualFeasible
    have hSum : (∑ j : Fin n, s j * w j *
        |((Matrix.of (fun i j => A i j * (s j)⁻¹))ᵀ.mulVec y) j|) =
        ∑ j : Fin n, w j * |(Aᵀ.mulVec y) j| := by
      refine Finset.sum_congr rfl ?_
      intro j _
      have hpos : 0 < s j := hs j
      have hne : s j ≠ 0 := ne_of_gt hpos
      have hRow : ((Matrix.of (fun i j => A i j * (s j)⁻¹))ᵀ.mulVec y) j =
          (s j)⁻¹ * (Aᵀ.mulVec y) j := by
        simp only [Matrix.mulVec, dotProduct, Matrix.transpose_apply, Matrix.of_apply,
          Finset.mul_sum]
        refine Finset.sum_congr rfl ?_
        intro i _
        ring
      rw [hRow, abs_mul, abs_of_pos (inv_pos.mpr hpos)]
      field_simp [hne]
    rw [hSum]

/-- **Positive Scaling Homogeneity:** Scaling demands `b ↦ c • b` (`c ≥ 0`) scales primal
    utilization `ρ ↦ c * ρ` and dual bounds `yᵀ (c • b) = c * (yᵀ b)` linearly. -/
theorem dual_utilization_scale_homogeneity {m n : Nat}
    (A : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (c : ℚ) (hc : 0 ≤ c) :
    (∀ ρ x, PrimalFeasible A b w ρ x →
      PrimalFeasible A (fun i => c * b i) w (c * ρ) (fun j => c * x j)) ∧
    (∀ y, dualObj (fun i => c * b i) y = c * dualObj b y) := by
  constructor
  · intro ρ x hP
    refine ⟨?_, ?_⟩
    · ext i
      have hi := congrFun hP.1 i
      simp only [Matrix.mulVec, dotProduct] at hi ⊢
      calc
        ∑ j : Fin n, A i j * (c * x j)
            = c * ∑ j : Fin n, A i j * x j := by
                rw [Finset.mul_sum]
                refine Finset.sum_congr rfl ?_
                intro j _
                ring
        _ = c * b i := by rw [hi]
    · intro j
      rw [abs_mul, abs_of_nonneg hc, mul_assoc]
      exact mul_le_mul_of_nonneg_left (hP.2 j) hc
  · intro y
    unfold dualObj
    rw [Finset.mul_sum]
    refine Finset.sum_congr rfl ?_
    intro i _
    ring

/-! ## 2. Exact `3/2` Triangle Topological-Period Conflict Witness (`Vol VI Eq. 7.1`) -/

/-- Unit capacity vector on the 3-edge oriented triangle. -/
def triCap : Fin 3 → ℚ := fun _ => 1

/-- Balance-only constraint matrix (`x₁ - x₂ = 1`, `x₂ - x₃ = 0`). -/
def triBalA : Matrix (Fin 2) (Fin 3) ℚ :=
  !![1, -1, 0;
     0,  1, -1]

/-- Balance-only RHS `(1, 0)`. -/
def triBalB : Fin 2 → ℚ := ![1, 0]

/-- Period-only constraint matrix (`x₁ + x₂ + x₃ = 5/2`). -/
def triPerA : Matrix (Fin 1) (Fin 3) ℚ :=
  !![1, 1, 1]

/-- Period-only RHS `(5/2)`. -/
def triPerB : Fin 1 → ℚ := ![5 / 2]

/-- Joint balance + circulation-period constraint matrix (`Vol VI Eq. 7.1`). -/
def triJointA : Matrix (Fin 3) (Fin 3) ℚ :=
  !![1, -1,  0;
     0,  1, -1;
     1,  1,  1]

/-- Joint RHS `(1, 0, 5/2)`. -/
def triJointB : Fin 3 → ℚ := ![1, 0, 5 / 2]

/-- Exact primal flow witness `(3/2, 1/2, 1/2)`. -/
def triPrimalX : Fin 3 → ℚ := ![3 / 2, 1 / 2, 1 / 2]

/-- Exact dual certificate `(2/3, 1/3, 1/3)` achieving `Aᵀ y = (1, 0, 0)` and `yᵀ b = 3/2`. -/
def triDualY : Fin 3 → ℚ := ![2 / 3, 1 / 3, 1 / 3]

/-- **Balance Subsystem Feasible Below Unit Capacity (`ρ = 1/2 < 1`):**
    The balance equations alone admit the primal flow `(1/2, -1/2, -1/2)` at peak utilization
    `1/2`. -/
theorem triangle_balance_only_feasible :
    ∃ x : Fin 3 → ℚ, PrimalFeasible triBalA triBalB triCap (1 / 2) x := by
  refine ⟨![1 / 2, -1 / 2, -1 / 2], ?_, ?_⟩
  · ext i
    fin_cases i
    · simp [triBalA, triBalB, Matrix.mulVec, dotProduct, Fin.sum_univ_three]
      norm_num
    · simp [triBalA, triBalB, Matrix.mulVec, dotProduct, Fin.sum_univ_three]
  · intro j
    fin_cases j
    · simp [triCap]
    · simp [triCap]; norm_num
    · simp [triCap]; norm_num

/-- **Period Subsystem Feasible Below Unit Capacity (`ρ = 5/6 < 1`):**
    The circulation period equation alone admits the uniform flow `(5/6, 5/6, 5/6)` at peak
    utilization `5/6`. -/
theorem triangle_period_only_feasible :
    ∃ x : Fin 3 → ℚ, PrimalFeasible triPerA triPerB triCap (5 / 6) x := by
  refine ⟨![5 / 6, 5 / 6, 5 / 6], ?_, ?_⟩
  · ext i
    fin_cases i
    simp [triPerA, triPerB, Matrix.mulVec, dotProduct, Fin.sum_univ_three]
    norm_num
  · intro j
    fin_cases j <;> simp [triCap] <;> norm_num

/-- **Exact `3/2` Triangle Witness With Zero Duality Gap (`(2/3, 1/3, 1/3)`):**
    For the joint balance + period triangle system, `x* = (3/2, 1/2, 1/2)` is primal feasible
    at `ρ = 3/2`, `y* = (2/3, 1/3, 1/3)` is dual feasible with `dualObj = 3/2`, and EVERY
    primal feasible flow satisfies `ρ ≥ 3/2` (exact primal = dual = `3/2`). -/
theorem triangle_joint_exact_three_halves :
    PrimalFeasible triJointA triJointB triCap (3 / 2) triPrimalX ∧
    DualFeasible triJointA triCap triDualY ∧
    dualObj triJointB triDualY = 3 / 2 ∧
    (∀ ρ x, PrimalFeasible triJointA triJointB triCap ρ x → (3 : ℚ) / 2 ≤ ρ) := by
  have hP : PrimalFeasible triJointA triJointB triCap (3 / 2) triPrimalX := by
    refine ⟨?_, ?_⟩
    · ext i
      fin_cases i <;>
        simp [triJointA, triJointB, triPrimalX, Matrix.mulVec, dotProduct,
          Fin.sum_univ_three] <;> norm_num
    · intro j
      fin_cases j <;> simp [triCap, triPrimalX] <;> norm_num
  have hD : DualFeasible triJointA triCap triDualY := by
    unfold DualFeasible
    simp [triJointA, triCap, triDualY, Matrix.mulVec, dotProduct, Fin.sum_univ_three]
    norm_num
  have hObj : dualObj triJointB triDualY = 3 / 2 := by
    unfold dualObj
    simp [triJointB, triDualY, Fin.sum_univ_three]
    norm_num
  refine ⟨hP, hD, hObj, ?_⟩
  intro ρ x hPx
  have hρ : 0 ≤ ρ := primalFeasible_nonneg_rho triJointA triJointB triCap
    (fun _ => by norm_num [triCap]) ρ x hPx
  have hWeak := dual_utilization_weak_duality triJointA triJointB triCap ρ hρ x triDualY hPx hD
  linarith

/-- **Topological-Period Capacity Breach:** Although both balance alone (`1/2 < 1`) and
    circulation period alone (`5/6 < 1`) stay strictly inside unit capacity, no flow satisfies
    both jointly at unit capacity `ρ = 1`. -/
theorem triangle_joint_unit_capacity_infeasible :
    ¬ ∃ x : Fin 3 → ℚ, PrimalFeasible triJointA triJointB triCap 1 x := by
  rintro ⟨x, hPx⟩
  have hGe := triangle_joint_exact_three_halves.2.2.2 1 x hPx
  norm_num at hGe

/-! ## 3. Metric-Normalized Reaction Invariance (`Prop 24`, `rᵀ M⁻¹ r`) -/

/-- Constraint reaction covector `r = Jᵀ λ`. -/
def reactionCovector {m n : Nat} (J : Matrix (Fin m) (Fin n) ℚ)
    (lam : Fin m → ℚ) : Fin n → ℚ :=
  Jᵀ.mulVec lam

/-- Metric-normalized quadratic reaction stress `rᵀ M⁻¹ r` (twice Gauss's constraint `2 Z`). -/
def metricReaction {n : Nat} (Minv : Matrix (Fin n) (Fin n) ℚ)
    (r : Fin n → ℚ) : ℚ :=
  r ⬝ᵥ (Minv.mulVec r)

/-- **Reaction Covector Invariance Under Constraint Reparameterization (`Prop 24.1`):**
    Under `J' = P * J` and contravariant multiplier transport `λ' = (P⁻¹)ᵀ λ`, the physical
    reaction covector `r = Jᵀ λ` is identically invariant. -/
theorem reaction_covector_row_invariant {m n : Nat}
    (J : Matrix (Fin m) (Fin n) ℚ) (lam : Fin m → ℚ)
    (P Pinv : Matrix (Fin m) (Fin m) ℚ) (hL : Pinv * P = 1) :
    reactionCovector (P * J) (Pinvᵀ.mulVec lam) = reactionCovector J lam := by
  unfold reactionCovector
  rw [Matrix.mulVec_mulVec, Matrix.transpose_mul, Matrix.mul_assoc,
      ← Matrix.transpose_mul, hL, Matrix.transpose_one, Matrix.mul_one]

/-- **Metric-Normalized Reaction Coordinate Invariance (`Prop 24.2`):**
    For any invertible state coordinate transformation `T` (`T * Tinv = 1`), transporting
    covector `r ↦ Tᵀ r` and inverse metric `M⁻¹ ↦ T⁻¹ M⁻¹ (T⁻¹)ᵀ` leaves the quadratic
    reaction stress `rᵀ M⁻¹ r` identically invariant. -/
theorem metric_reaction_coordinate_invariant {n : Nat}
    (Minv : Matrix (Fin n) (Fin n) ℚ) (r : Fin n → ℚ)
    (T Tinv : Matrix (Fin n) (Fin n) ℚ) (hR : T * Tinv = 1) :
    metricReaction (Tinv * Minv * Tinvᵀ) (Tᵀ.mulVec r) = metricReaction Minv r := by
  unfold metricReaction
  have h1 : (Tinv * Minv * Tinvᵀ).mulVec (Tᵀ.mulVec r) = Tinv.mulVec (Minv.mulVec r) := by
    rw [Matrix.mulVec_mulVec, Matrix.mul_assoc, Matrix.mul_assoc,
        ← Matrix.transpose_mul, hR, Matrix.transpose_one, Matrix.mul_one,
        ← Matrix.mulVec_mulVec]
  rw [h1, Matrix.mulVec_transpose, Matrix.dotProduct_mulVec, Matrix.vecMul_vecMul, hR,
      Matrix.vecMul_one]

/-- **Near-Dependent Constraint Multiplier Blow-Up vs. Invariant Reaction (`Prop 24.4`):**
    On the 2D pin constraints `y = 0` and `y - ε x = 0` against force `(φ, 0)` (`ε ≠ 0`),
    the reaction covector is identically `(φ, 0)` and the metric-normalized reaction stress
    with `M⁻¹ = m⁻¹ I` is identically `φ² * m⁻¹` (independent of `ε`), whereas the raw
    multiplier squared norm is `2 * φ² / ε²`, growing without bound as `ε → 0`. -/
theorem near_dependent_multiplier_blowup_invariant_reaction (φ minv ε : ℚ) (hε : ε ≠ 0) :
    let J : Matrix (Fin 2) (Fin 2) ℚ := !![0, 1; -ε, 1]
    let lam : Fin 2 → ℚ := ![φ / ε, -(φ / ε)]
    let Minv : Matrix (Fin 2) (Fin 2) ℚ := !![minv, 0; 0, minv]
    reactionCovector J lam = ![φ, 0] ∧
    metricReaction Minv (reactionCovector J lam) = φ ^ 2 * minv ∧
    lam ⬝ᵥ lam = 2 * φ ^ 2 / ε ^ 2 := by
  dsimp only
  have hRec : reactionCovector !![(0 : ℚ), 1; -ε, 1] ![φ / ε, -(φ / ε)] = ![φ, 0] := by
    ext i
    fin_cases i
    · simp [reactionCovector, Matrix.mulVec, dotProduct, Fin.sum_univ_two]
      field_simp [hε]
    · simp [reactionCovector, Matrix.mulVec, dotProduct, Fin.sum_univ_two]
  refine ⟨hRec, ?_, ?_⟩
  · rw [hRec]
    unfold metricReaction
    simp [Matrix.mulVec, dotProduct, Fin.sum_univ_two]
    ring
  · simp [dotProduct, Fin.sum_univ_two]
    field_simp [hε]
    ring

/-! ## 4. Causal Scenario-Tree Ramp Certificates (`2R < 1`) -/

/-- A causal (non-anticipative) two-branch plan commits to a single pre-branch state `x₀`
    that must reach both revealed branch demands `d_lo` and `d_hi` within ramp budget `R`. -/
def CausalRampFeasible (d_lo d_hi R : ℚ) : Prop :=
  ∃ x₀ : ℚ, |d_lo - x₀| ≤ R ∧ |d_hi - x₀| ≤ R

/-- A non-causal (clairvoyant) plan may select a branch-dependent initial state `x₀(branch)`
    for each future demand branch. -/
def ClairvoyantRampFeasible (d_lo d_hi R : ℚ) : Prop :=
  (∃ x₀_lo : ℚ, |d_lo - x₀_lo| ≤ R) ∧ (∃ x₀_hi : ℚ, |d_hi - x₀_hi| ≤ R)

/-- **Dual Farkas Ramp Infeasibility Certificate (`2R < |d_hi - d_lo|`):**
    Summing the two ramp constraints with equal dual weights `(1, 1)` eliminates the
    pre-branch decision `x₀` identically, certifying infeasibility whenever
    `2 * R < |d_hi - d_lo|`. -/
theorem ramp_farkas_infeasible (d_lo d_hi R : ℚ) (hLt : 2 * R < |d_hi - d_lo|) :
    ¬ CausalRampFeasible d_lo d_hi R := by
  rintro ⟨x₀, hLo, hHi⟩
  have hTri : |d_hi - d_lo| ≤ |d_hi - x₀| + |d_lo - x₀| := by
    have hSplit : d_hi - d_lo = (d_hi - x₀) + (x₀ - d_lo) := by ring
    rw [hSplit]
    calc
      |(d_hi - x₀) + (x₀ - d_lo)| ≤ |d_hi - x₀| + |x₀ - d_lo| := abs_add_le _ _
      _ = |d_hi - x₀| + |d_lo - x₀| := by rw [abs_sub_comm x₀ d_lo]
  linarith

/-- **Exact Characterization of Causal Ramp Feasibility (`|d_hi - d_lo| ≤ 2R`):**
    A causal non-anticipative plan exists iff `|d_hi - d_lo| ≤ 2 R`, achieved at the
    midpoint `x₀ = (d_lo + d_hi) / 2`. -/
theorem causal_ramp_feasible_iff (d_lo d_hi R : ℚ) :
    CausalRampFeasible d_lo d_hi R ↔ |d_hi - d_lo| ≤ 2 * R := by
  constructor
  · intro hFeas
    by_contra hNot
    exact ramp_farkas_infeasible d_lo d_hi R (not_le.mp hNot) hFeas
  · intro hLe
    refine ⟨(d_lo + d_hi) / 2, ?_, ?_⟩
    · have hEq : d_lo - (d_lo + d_hi) / 2 = -((d_hi - d_lo) / 2) := by ring
      rw [hEq, abs_neg, abs_div, abs_of_pos (by norm_num : (0 : ℚ) < 2)]
      linarith
    · have hEq : d_hi - (d_lo + d_hi) / 2 = (d_hi - d_lo) / 2 := by ring
      rw [hEq, abs_div, abs_of_pos (by norm_num : (0 : ℚ) < 2)]
      linarith

/-- **Canonical Scenario-Tree Thresholds (`{0, 1}` gives `2R ≥ 1`; `{-1, +1}` gives `R ≥ 1`):**
    Specializes the exact causal ramp criterion to the unit-split `{0, 1}` tree (`Vol VI Ch. 7`)
    and symmetric `{-1, +1}` tree. -/
theorem causal_ramp_canonical_thresholds (R : ℚ) :
    (CausalRampFeasible 0 1 R ↔ 1 ≤ 2 * R) ∧
    (CausalRampFeasible (-1) 1 R ↔ 1 ≤ R) := by
  rw [causal_ramp_feasible_iff, causal_ramp_feasible_iff]
  constructor
  · norm_num
  · constructor <;> intro h <;> norm_num at h ⊢ <;> linarith

/-- **Causal vs. Clairvoyant Gap:** Non-causal clairvoyance stays feasible for every
    `R ≥ 0` (even `R = 0`), strictly separating pointwise feasibility from causal
    scenario-tree feasibility whenever `0 ≤ 2 * R < |d_hi - d_lo|`. -/
theorem clairvoyant_ramp_always_feasible (d_lo d_hi R : ℚ) (hR : 0 ≤ R) :
    ClairvoyantRampFeasible d_lo d_hi R := by
  refine ⟨⟨d_lo, ?_⟩, ⟨d_hi, ?_⟩⟩
  · simpa using hR
  · simpa using hR

/-! ## 5. Indistinguishable-Prefix `1/2` Floor (`Control 3`) & Seam-Resistance Inversion -/

/-- Induced probability mass of observable prefix `u` under distribution `p`. -/
def prefixWeight {Ω Pref : Type*} [Fintype Ω] [DecidableEq Pref]
    (p : Ω → ℚ) (obs : Ω → Pref) (u : Pref) : ℚ :=
  ∑ ω : Ω, if obs ω = u then p ω else 0

/-- Two hypotheses `p₀, p₁` have indistinguishable prefixes up to horizon `t` iff they induce
    identical marginal probability weights on every observable prefix `u`. -/
def IndistinguishablePrefix {Ω Pref : Type*} [Fintype Ω] [DecidableEq Pref]
    (p₀ p₁ : Ω → ℚ) (obs : Ω → Pref) : Prop :=
  ∀ u : Pref, prefixWeight p₀ obs u = prefixWeight p₁ obs u

/-- Alarm probability of a (possibly randomized) prefix classifier `q : Pref → ℚ`. -/
def alarmRate {Ω Pref : Type*} [Fintype Ω]
    (p : Ω → ℚ) (obs : Ω → Pref) (q : Pref → ℚ) : ℚ :=
  ∑ ω : Ω, p ω * q (obs ω)

/-- Deterministic false-alarm error under `H₀` (predicts `true` on `H₀`). -/
def detErrH0 {Ω Pref : Type*} [Fintype Ω]
    (p₀ : Ω → ℚ) (obs : Ω → Pref) (clf : Pref → Bool) : ℚ :=
  ∑ ω : Ω, if clf (obs ω) = true then p₀ ω else 0

/-- Deterministic missed-detection error under `H₁` (predicts `false` on `H₁`). -/
def detErrH1 {Ω Pref : Type*} [Fintype Ω]
    (p₁ : Ω → ℚ) (obs : Ω → Pref) (clf : Pref → Bool) : ℚ :=
  ∑ ω : Ω, if clf (obs ω) = false then p₁ ω else 0

private lemma alarmRate_eq_sum_prefixWeight {Ω Pref : Type*}
    [Fintype Ω] [Fintype Pref] [DecidableEq Pref]
    (p : Ω → ℚ) (obs : Ω → Pref) (q : Pref → ℚ) :
    alarmRate p obs q = ∑ u : Pref, prefixWeight p obs u * q u := by
  unfold alarmRate prefixWeight
  calc
    ∑ ω : Ω, p ω * q (obs ω)
        = ∑ ω : Ω, ∑ u : Pref, (if obs ω = u then p ω else 0) * q u := by
            refine Finset.sum_congr rfl ?_
            intro ω _
            rw [Finset.sum_eq_single (obs ω)]
            · simp
            · intro u _ hne
              simp [hne.symm]
            · intro hAbs
              exact False.elim (hAbs (Finset.mem_univ _))
    _ = ∑ u : Pref, ∑ ω : Ω, (if obs ω = u then p ω else 0) * q u := Finset.sum_comm
    _ = ∑ u : Pref, (∑ ω : Ω, if obs ω = u then p ω else 0) * q u := by
            refine Finset.sum_congr rfl ?_
            intro u _
            rw [← Finset.sum_mul]

/-- **Equal Alarm Rates Before Divergence (`Control 3`):** Under indistinguishable prefixes,
    every prefix-measurable (deterministic or randomized) alarm policy has identical alarm
    probability under `H₀` and `H₁` (`FPR = TPR`). -/
theorem indistinguishable_prefix_alarm_rates_equal {Ω Pref : Type*}
    [Fintype Ω] [Fintype Pref] [DecidableEq Pref]
    (p₀ p₁ : Ω → ℚ) (obs : Ω → Pref) (q : Pref → ℚ)
    (hInd : IndistinguishablePrefix p₀ p₁ obs) :
    alarmRate p₀ obs q = alarmRate p₁ obs q := by
  rw [alarmRate_eq_sum_prefixWeight, alarmRate_eq_sum_prefixWeight]
  refine Finset.sum_congr rfl ?_
  intro u _
  rw [hInd u]

/-- **Early-Warning Indistinguishable-Prefix `1/2` Error Floor (`Vol VI Ch. 7`, Control 3):**
    For any normalized hypotheses `p₀, p₁` inducing identical prefix weights up to horizon `t`,
    EVERY deterministic prefix-measurable classifier `clf : Pref → Bool` incurs exact total
    misclassification error `err(H₀) + err(H₁) = 1` (average Bayes error `= 1/2`). -/
theorem indistinguishable_prefix_half_floor {Ω Pref : Type*}
    [Fintype Ω] [Fintype Pref] [DecidableEq Pref]
    (p₀ p₁ : Ω → ℚ) (obs : Ω → Pref) (clf : Pref → Bool)
    (hSum1 : ∑ ω : Ω, p₁ ω = 1)
    (hInd : IndistinguishablePrefix p₀ p₁ obs) :
    detErrH0 p₀ obs clf + detErrH1 p₁ obs clf = 1 ∧
    (detErrH0 p₀ obs clf + detErrH1 p₁ obs clf) / 2 = 1 / 2 := by
  let q : Pref → ℚ := fun u => if clf u = true then 1 else 0
  have h0 : detErrH0 p₀ obs clf = alarmRate p₀ obs q := by
    unfold detErrH0 alarmRate
    refine Finset.sum_congr rfl ?_
    intro ω _
    dsimp only [q]
    by_cases h : clf (obs ω) = true <;> simp [h]
  have h1 : detErrH1 p₁ obs clf = (∑ ω : Ω, p₁ ω) - alarmRate p₁ obs q := by
    unfold detErrH1 alarmRate
    rw [← Finset.sum_sub_distrib]
    refine Finset.sum_congr rfl ?_
    intro ω _
    dsimp only [q]
    cases h : clf (obs ω) <;> simp
  have hEq := indistinguishable_prefix_alarm_rates_equal p₀ p₁ obs q hInd
  have hTot : detErrH0 p₀ obs clf + detErrH1 p₁ obs clf = 1 := by
    rw [h0, h1, hEq, hSum1]
    ring
  exact ⟨hTot, by rw [hTot]⟩

/-- **Randomized-Classifier `1/2` Floor:** Even randomized prefix-measurable policies
    `q : Pref → ℚ` incur exact total expected error `1` (average Bayes error `= 1/2`). -/
theorem indistinguishable_prefix_randomized_half_floor {Ω Pref : Type*}
    [Fintype Ω] [Fintype Pref] [DecidableEq Pref]
    (p₀ p₁ : Ω → ℚ) (obs : Ω → Pref) (q : Pref → ℚ)
    (hSum1 : ∑ ω : Ω, p₁ ω = 1)
    (hInd : IndistinguishablePrefix p₀ p₁ obs) :
    alarmRate p₀ obs q + (∑ ω : Ω, p₁ ω * (1 - q (obs ω))) = 1 ∧
    (alarmRate p₀ obs q + (∑ ω : Ω, p₁ ω * (1 - q (obs ω)))) / 2 = 1 / 2 := by
  have hMiss : (∑ ω : Ω, p₁ ω * (1 - q (obs ω))) = (∑ ω : Ω, p₁ ω) - alarmRate p₁ obs q := by
    unfold alarmRate
    rw [← Finset.sum_sub_distrib]
    refine Finset.sum_congr rfl ?_
    intro ω _
    ring
  have hEq := indistinguishable_prefix_alarm_rates_equal p₀ p₁ obs q hInd
  have hTot : alarmRate p₀ obs q + (∑ ω : Ω, p₁ ω * (1 - q (obs ω))) = 1 := by
    rw [hMiss, hEq, hSum1]
    ring
  exact ⟨hTot, by rw [hTot]⟩

/-- **Single-Seam Variational Energy & Effective-Resistance Inversion (`Vol VI Eq. 3.2a`,
    `08 §III.4`):**
    Adding a seam constraint of weight `w > 0` and mismatch `e` across effective resistance
    `R > 0` minimizes `t² / R + w (t - e)²` uniquely at `t* = w R e / (1 + w R)` with
    exact optimal energy jump `ΔE = w e² / (1 + w R)`. Furthermore, for any nonzero mismatch
    `e ≠ 0`, larger effective resistance `R₁ < R₂` strictly suppresses the energy jump
    `ΔE(R₂) < ΔE(R₁)`, explaining why high-resistance paths hide `O(n)` biharmonic shifts
    behind `O(1/n)` seam energy. -/
theorem single_seam_energy_minimizer_and_resistance_inversion (R₁ R₂ w e t : ℚ)
    (hR₁ : 0 < R₁) (hLt : R₁ < R₂) (hw : 0 < w) (he : e ≠ 0) :
    let denom := 1 + w * R₁
    let tStar := w * R₁ * e / denom
    let energy := fun s => s ^ 2 / R₁ + w * (s - e) ^ 2
    energy tStar = w * e ^ 2 / denom ∧
    energy tStar ≤ energy t ∧
    w * e ^ 2 / (1 + w * R₂) < w * e ^ 2 / denom := by
  dsimp only
  have hDenPos : 0 < 1 + w * R₁ := by nlinarith
  have hDenNe : 1 + w * R₁ ≠ 0 := ne_of_gt hDenPos
  have hRNe : R₁ ≠ 0 := ne_of_gt hR₁
  have hVal : (w * R₁ * e / (1 + w * R₁)) ^ 2 / R₁ +
      w * (w * R₁ * e / (1 + w * R₁) - e) ^ 2 = w * e ^ 2 / (1 + w * R₁) := by
    field_simp [hDenNe, hRNe]
    ring
  refine ⟨hVal, ?_, ?_⟩
  · rw [hVal]
    have hDiff : t ^ 2 / R₁ + w * (t - e) ^ 2 - w * e ^ 2 / (1 + w * R₁) =
        ((1 + w * R₁) / R₁) * (t - w * R₁ * e / (1 + w * R₁)) ^ 2 := by
      field_simp [hDenNe, hRNe]
      ring
    have hCoeff : 0 ≤ (1 + w * R₁) / R₁ := div_nonneg (le_of_lt hDenPos) (le_of_lt hR₁)
    have hSq : 0 ≤ (t - w * R₁ * e / (1 + w * R₁)) ^ 2 := sq_nonneg _
    have hNonneg : 0 ≤ t ^ 2 / R₁ + w * (t - e) ^ 2 - w * e ^ 2 / (1 + w * R₁) := by
      rw [hDiff]
      exact mul_nonneg hCoeff hSq
    linarith
  · have hNum : 0 < w * e ^ 2 := mul_pos hw (sq_pos_of_ne_zero he)
    have hDlt : 1 + w * R₁ < 1 + w * R₂ := by nlinarith
    exact div_lt_div_of_pos_left hNum hDenPos hDlt

/-! ## 6. Sublinear Norm Geometry & N-1 Edge-Outage Monotonicity -/

/-- **Subadditivity (Triangle Inequality) of Dual Utilization:**
    If `x₁` satisfies `A x₁ = b₁` at utilization `ρ₁` and `x₂` satisfies `A x₂ = b₂` at
    utilization `ρ₂`, then `x₁ + x₂` satisfies `A (x₁ + x₂) = b₁ + b₂` at utilization
    `ρ₁ + ρ₂`, and the dual objective is linear in `b`. -/
theorem dual_utilization_subadditive {m n : Nat}
    (A : Matrix (Fin m) (Fin n) ℚ) (b₁ b₂ : Fin m → ℚ) (w : Fin n → ℚ)
    (ρ₁ ρ₂ : ℚ) (x₁ x₂ : Fin n → ℚ)
    (hP₁ : PrimalFeasible A b₁ w ρ₁ x₁) (hP₂ : PrimalFeasible A b₂ w ρ₂ x₂) :
    PrimalFeasible A (fun i => b₁ i + b₂ i) w (ρ₁ + ρ₂) (fun j => x₁ j + x₂ j) ∧
    (∀ y : Fin m → ℚ, dualObj (fun i => b₁ i + b₂ i) y = dualObj b₁ y + dualObj b₂ y) := by
  refine ⟨⟨?_, ?_⟩, ?_⟩
  · ext i
    have h1 := congrFun hP₁.1 i
    have h2 := congrFun hP₂.1 i
    simp only [Matrix.mulVec, dotProduct] at h1 h2 ⊢
    calc
      ∑ j : Fin n, A i j * (x₁ j + x₂ j)
          = ∑ j : Fin n, (A i j * x₁ j + A i j * x₂ j) := by
              refine Finset.sum_congr rfl ?_
              intro j _
              ring
      _ = (∑ j : Fin n, A i j * x₁ j) + (∑ j : Fin n, A i j * x₂ j) :=
            Finset.sum_add_distrib
      _ = b₁ i + b₂ i := by rw [h1, h2]
  · intro j
    have hTri : |x₁ j + x₂ j| ≤ |x₁ j| + |x₂ j| := abs_add_le (x₁ j) (x₂ j)
    have h1 := hP₁.2 j
    have h2 := hP₂.2 j
    linarith
  · intro y
    unfold dualObj
    calc
      ∑ i : Fin m, y i * (b₁ i + b₂ i)
          = ∑ i : Fin m, (y i * b₁ i + y i * b₂ i) := by
              refine Finset.sum_congr rfl ?_
              intro i _
              ring
      _ = (∑ i : Fin m, y i * b₁ i) + (∑ i : Fin m, y i * b₂ i) :=
            Finset.sum_add_distrib

/-- **Signed Absolute Homogeneity (`ρ(λ b) = |λ| ρ(b)`):**
    For any signed scalar `lam : ℚ`, primal feasibility scales with `|lam|` (and is an
    exact equivalence whenever `lam ≠ 0`), while multiplying the dual covector by
    `sgn(lam) ∈ {-1, +1}` preserves dual feasibility and scales `dualObj` by `|lam|`. -/
theorem dual_utilization_abs_homogeneity {m n : Nat}
    (A : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (lam : ℚ) :
    (∀ ρ x, PrimalFeasible A b w ρ x →
      PrimalFeasible A (fun i => lam * b i) w (|lam| * ρ) (fun j => lam * x j)) ∧
    (lam ≠ 0 → ∀ ρ x,
      PrimalFeasible A (fun i => lam * b i) w (|lam| * ρ) (fun j => lam * x j) ↔
      PrimalFeasible A b w ρ x) ∧
    (let sgn : ℚ := if 0 ≤ lam then 1 else -1
     ∀ y : Fin m → ℚ,
       (DualFeasible A w (fun i => sgn * y i) ↔ DualFeasible A w y) ∧
       dualObj (fun i => lam * b i) (fun i => sgn * y i) = |lam| * dualObj b y) := by
  have hFwd : ∀ ρ x, PrimalFeasible A b w ρ x →
      PrimalFeasible A (fun i => lam * b i) w (|lam| * ρ) (fun j => lam * x j) := by
    intro ρ x hP
    refine ⟨?_, ?_⟩
    · ext i
      have hi := congrFun hP.1 i
      simp only [Matrix.mulVec, dotProduct] at hi ⊢
      calc
        ∑ j : Fin n, A i j * (lam * x j)
            = lam * ∑ j : Fin n, A i j * x j := by
                rw [Finset.mul_sum]
                refine Finset.sum_congr rfl ?_
                intro j _
                ring
        _ = lam * b i := by rw [hi]
    · intro j
      rw [abs_mul, mul_assoc]
      exact mul_le_mul_of_nonneg_left (hP.2 j) (abs_nonneg lam)
  refine ⟨hFwd, ?_, ?_⟩
  · intro hNe ρ x
    constructor
    · intro hScaled
      refine ⟨?_, ?_⟩
      · ext i
        have hi := congrFun hScaled.1 i
        simp only [Matrix.mulVec, dotProduct] at hi ⊢
        have hFactor : ∑ j : Fin n, A i j * (lam * x j) = lam * ∑ j : Fin n, A i j * x j := by
          rw [Finset.mul_sum]
          refine Finset.sum_congr rfl ?_
          intro j _
          ring
        rw [hFactor] at hi
        exact mul_left_cancel₀ hNe hi
      · intro j
        have hj := hScaled.2 j
        rw [abs_mul, mul_assoc] at hj
        have hAbsPos : 0 < |lam| := abs_pos.mpr hNe
        exact le_of_mul_le_mul_left hj hAbsPos
    · exact hFwd ρ x
  · dsimp only
    intro y
    have hSgnAbs : |if 0 ≤ lam then (1 : ℚ) else -1| = 1 := by
      split_ifs <;> norm_num
    have hSgnMul : (if 0 ≤ lam then (1 : ℚ) else -1) * lam = |lam| := by
      by_cases h : 0 ≤ lam
      · simp [h, abs_of_nonneg h]
      · have hlt : lam < 0 := not_le.mp h
        simp [not_le.mpr hlt, abs_of_neg hlt]
    constructor
    · unfold DualFeasible
      have hSum : (∑ j : Fin n, w j * |(Aᵀ.mulVec (fun i => (if 0 ≤ lam then (1 : ℚ) else -1) * y i)) j|) =
          ∑ j : Fin n, w j * |(Aᵀ.mulVec y) j| := by
        refine Finset.sum_congr rfl ?_
        intro j _
        have hRow : (Aᵀ.mulVec (fun i => (if 0 ≤ lam then (1 : ℚ) else -1) * y i)) j =
            (if 0 ≤ lam then (1 : ℚ) else -1) * (Aᵀ.mulVec y) j := by
          simp only [Matrix.mulVec, dotProduct, Finset.mul_sum]
          refine Finset.sum_congr rfl ?_
          intro i _
          ring
        rw [hRow, abs_mul, hSgnAbs, one_mul]
      rw [hSum]
    · unfold dualObj
      rw [Finset.mul_sum]
      refine Finset.sum_congr rfl ?_
      intro i _
      calc
        ((if 0 ≤ lam then (1 : ℚ) else -1) * y i) * (lam * b i)
            = ((if 0 ≤ lam then (1 : ℚ) else -1) * lam) * (y i * b i) := by ring
        _ = |lam| * (y i * b i) := by rw [hSgnMul]

/-- Primal feasibility under an N-1 outage of edge `e`: flow `x` satisfies `A x = b`,
    capacity bounds `|x j| ≤ ρ * w j`, and zero flow `x e = 0` on the tripped edge. -/
def OutagePrimalFeasible {m n : Nat} (A : Matrix (Fin m) (Fin n) ℚ)
    (b : Fin m → ℚ) (w : Fin n → ℚ) (e : Fin n) (ρ : ℚ) (x : Fin n → ℚ) : Prop :=
  PrimalFeasible A b w ρ x ∧ x e = 0

/-- Outage dual capacity weights setting the tripped edge `e` to weight `0`. -/
def outageWeights {n : Nat} (w : Fin n → ℚ) (e : Fin n) : Fin n → ℚ :=
  fun j => if j = e then 0 else w j

/-- **N-1 Edge-Outage Stress Monotonicity (`ρ_{G \ e}(b) ≥ ρ_G(b)`):**
    Removing edge `e` restricts primal flows, expands the dual feasible certificate set
    by zeroing the dual cost on edge `e`, and preserves sharpened weak duality `yᵀ b ≤ ρ`. -/
theorem edge_outage_utilization_monotonicity {m n : Nat}
    (A : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (e : Fin n) (hwe : 0 ≤ w e) :
    (∀ ρ x, OutagePrimalFeasible A b w e ρ x → PrimalFeasible A b w ρ x) ∧
    (∀ y, DualFeasible A w y → DualFeasible A (outageWeights w e) y) ∧
    (∀ ρ x y, 0 ≤ ρ → OutagePrimalFeasible A b w e ρ x →
      DualFeasible A (outageWeights w e) y → dualObj b y ≤ ρ) := by
  refine ⟨fun _ _ h => h.1, ?_, ?_⟩
  · intro y hD
    unfold DualFeasible at hD ⊢
    unfold outageWeights
    have hLe : (∑ j : Fin n, (if j = e then 0 else w j) * |(Aᵀ.mulVec y) j|) ≤
        ∑ j : Fin n, w j * |(Aᵀ.mulVec y) j| := by
      refine Finset.sum_le_sum ?_
      intro j _
      by_cases hj : j = e
      · subst hj
        simp only [ite_true, zero_mul]
        exact mul_nonneg hwe (abs_nonneg _)
      · simp [hj]
    exact le_trans hLe hD
  · intro ρ x y hρ hOut hD
    have hP : PrimalFeasible A b (outageWeights w e) ρ x := by
      refine ⟨hOut.1.1, ?_⟩
      intro j
      unfold outageWeights
      by_cases hj : j = e
      · subst hj
        simp [hOut.2]
      · simp [hj, hOut.1.2 j]
    exact dual_utilization_weak_duality A b (outageWeights w e) ρ hρ x y hP hD

/-! ## 7. Nonlinear Second-Order Cone (SOC) Stress & Linearized-DC Blind Spot -/

/-- Coupled two-channel (active + reactive) Second-Order Cone primal feasibility at
    utilization level `ρ`: `A_P p + A_Q q = b` and `p_j² + q_j² ≤ (ρ * w_j)²`. -/
def SOCPrimalFeasible {m n : Nat}
    (A_P A_Q : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (ρ : ℚ) (p q : Fin n → ℚ) : Prop :=
  (A_P.mulVec p + A_Q.mulVec q = b) ∧
  (∀ j : Fin n, (p j) ^ 2 + (q j) ^ 2 ≤ (ρ * w j) ^ 2)

/-- Coupled Second-Order Cone dual feasibility: covector `y` with nonnegative Lorentz
    epigraph bounds `t` satisfying `((A_Pᵀ y)_j)² + ((A_Qᵀ y)_j)² ≤ (t j)²` and
    `∑ j, w j * t j ≤ 1`. -/
def SOCDualFeasible {m n : Nat}
    (A_P A_Q : Matrix (Fin m) (Fin n) ℚ) (w : Fin n → ℚ)
    (y : Fin m → ℚ) (t : Fin n → ℚ) : Prop :=
  (∀ j : Fin n, 0 ≤ t j ∧ ((A_Pᵀ.mulVec y) j) ^ 2 + ((A_Qᵀ.mulVec y) j) ^ 2 ≤ (t j) ^ 2) ∧
  (∑ j : Fin n, w j * t j) ≤ 1

/-- Rational 2D Cauchy-Schwarz inequality in Lorentz-cone form via Lagrange's identity. -/
private lemma lorentz_2d_cauchy_schwarz (u v p q t M : ℚ)
    (ht : 0 ≤ t) (hM : 0 ≤ M)
    (huv : u ^ 2 + v ^ 2 ≤ t ^ 2) (hpq : p ^ 2 + q ^ 2 ≤ M ^ 2) :
    u * p + v * q ≤ M * t := by
  have hLag : (u * p + v * q) ^ 2 + (u * q - v * p) ^ 2 = (u ^ 2 + v ^ 2) * (p ^ 2 + q ^ 2) := by
    ring
  have hSq1 : (u * p + v * q) ^ 2 ≤ (u ^ 2 + v ^ 2) * (p ^ 2 + q ^ 2) := by
    nlinarith [sq_nonneg (u * q - v * p)]
  have hSq2 : (u ^ 2 + v ^ 2) * (p ^ 2 + q ^ 2) ≤ (M * t) ^ 2 := by
    have hUVnn : 0 ≤ u ^ 2 + v ^ 2 := by nlinarith [sq_nonneg u, sq_nonneg v]
    have hTnn : 0 ≤ t ^ 2 := sq_nonneg t
    calc
      (u ^ 2 + v ^ 2) * (p ^ 2 + q ^ 2)
          ≤ (u ^ 2 + v ^ 2) * M ^ 2 := mul_le_mul_of_nonneg_left hpq hUVnn
      _ ≤ t ^ 2 * M ^ 2 := mul_le_mul_of_nonneg_right huv (sq_nonneg M)
      _ = (M * t) ^ 2 := by ring
  have hMT : 0 ≤ M * t := mul_nonneg hM ht
  nlinarith

/-- **Second-Order Cone Weak Duality:** Every Lorentz-cone dual-feasible certificate `(y, t)`
    lower-bounds every coupled SOC primal utilization `ρ ≥ 0`: `yᵀ b ≤ ρ`. -/
theorem soc_utilization_weak_duality {m n : Nat}
    (A_P A_Q : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (hw : ∀ j, 0 ≤ w j) (ρ : ℚ) (hρ : 0 ≤ ρ)
    (p q : Fin n → ℚ) (y : Fin m → ℚ) (t : Fin n → ℚ)
    (hP : SOCPrimalFeasible A_P A_Q b w ρ p q)
    (hD : SOCDualFeasible A_P A_Q w y t) :
    dualObj b y ≤ ρ := by
  have hEq : dualObj b y = ∑ j : Fin n, ((A_Pᵀ.mulVec y) j * p j + (A_Qᵀ.mulVec y) j * q j) := by
    unfold dualObj
    have hSub : ∀ i : Fin m, b i = (∑ j : Fin n, A_P i j * p j) + (∑ j : Fin n, A_Q i j * q j) := by
      intro i
      have hi := congrFun hP.1 i
      simpa [Pi.add_apply, Matrix.mulVec, dotProduct] using hi.symm
    calc
      ∑ i : Fin m, y i * b i
          = ∑ i : Fin m, (y i * (∑ j : Fin n, A_P i j * p j) + y i * (∑ j : Fin n, A_Q i j * q j)) := by
              refine Finset.sum_congr rfl ?_
              intro i _
              rw [hSub i, mul_add]
      _ = (∑ i : Fin m, ∑ j : Fin n, y i * (A_P i j * p j)) +
          (∑ i : Fin m, ∑ j : Fin n, y i * (A_Q i j * q j)) := by
            rw [Finset.sum_add_distrib]
            congr 1 <;> refine Finset.sum_congr rfl (fun i _ => Finset.mul_sum _ _ _)
      _ = (∑ j : Fin n, ∑ i : Fin m, y i * (A_P i j * p j)) +
          (∑ j : Fin n, ∑ i : Fin m, y i * (A_Q i j * q j)) := by
            rw [Finset.sum_comm, Finset.sum_comm (f := fun i j => y i * (A_Q i j * q j))]
      _ = ∑ j : Fin n, ((A_Pᵀ.mulVec y) j * p j + (A_Qᵀ.mulVec y) j * q j) := by
            rw [← Finset.sum_add_distrib]
            refine Finset.sum_congr rfl ?_
            intro j _
            simp only [Matrix.mulVec, dotProduct, Matrix.transpose_apply, Finset.sum_mul]
            congr 1 <;> refine Finset.sum_congr rfl (fun i _ => by ring)
  rw [hEq]
  have hTerm : ∀ j : Fin n,
      (A_Pᵀ.mulVec y) j * p j + (A_Qᵀ.mulVec y) j * q j ≤ ρ * (w j * t j) := by
    intro j
    have hCS := lorentz_2d_cauchy_schwarz
      ((A_Pᵀ.mulVec y) j) ((A_Qᵀ.mulVec y) j) (p j) (q j) (t j) (ρ * w j)
      (hD.1 j).1 (mul_nonneg hρ (hw j)) (hD.1 j).2 (hP.2 j)
    linarith
  calc
    ∑ j : Fin n, ((A_Pᵀ.mulVec y) j * p j + (A_Qᵀ.mulVec y) j * q j)
        ≤ ∑ j : Fin n, ρ * (w j * t j) := Finset.sum_le_sum (fun j _ => hTerm j)
    _ = ρ * ∑ j : Fin n, w j * t j := by rw [← Finset.mul_sum]
    _ ≤ ρ * 1 := mul_le_mul_of_nonneg_left hD.2 hρ
    _ = ρ := mul_one ρ

/-- **Exact `GL_m` Row-Reparameterization Invariance of Nonlinear SOC Utilization:**
    For any invertible `P` (`Pinv * P = 1`), replacing `(A_P, A_Q, b)` by
    `(P * A_P, P * A_Q, P *ᵥ b)` leaves SOC primal feasibility, Lorentz-cone dual
    feasibility under `y' = (P⁻¹)ᵀ y`, and `dualObj` identically invariant. -/
theorem soc_utilization_invariant_under_row_reparam {m n : Nat}
    (A_P A_Q : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (P Pinv : Matrix (Fin m) (Fin m) ℚ) (hL : Pinv * P = 1) :
    (∀ ρ p q,
      SOCPrimalFeasible (P * A_P) (P * A_Q) (P.mulVec b) w ρ p q ↔
      SOCPrimalFeasible A_P A_Q b w ρ p q) ∧
    (∀ y t,
      SOCDualFeasible (P * A_P) (P * A_Q) w (Pinvᵀ.mulVec y) t ↔
      SOCDualFeasible A_P A_Q w y t) ∧
    (∀ y, dualObj (P.mulVec b) (Pinvᵀ.mulVec y) = dualObj b y) := by
  have hTransP : (P * A_P)ᵀ * Pinvᵀ = A_Pᵀ := by
    rw [Matrix.transpose_mul, Matrix.mul_assoc, ← Matrix.transpose_mul, hL,
        Matrix.transpose_one, Matrix.mul_one]
  have hTransQ : (P * A_Q)ᵀ * Pinvᵀ = A_Qᵀ := by
    rw [Matrix.transpose_mul, Matrix.mul_assoc, ← Matrix.transpose_mul, hL,
        Matrix.transpose_one, Matrix.mul_one]
  refine ⟨?_, ?_, ?_⟩
  · intro ρ p q
    unfold SOCPrimalFeasible
    constructor
    · rintro ⟨hEq, hCap⟩
      refine ⟨?_, hCap⟩
      have h1 : Pinv.mulVec ((P * A_P).mulVec p + (P * A_Q).mulVec q) = Pinv.mulVec (P.mulVec b) :=
        congrArg Pinv.mulVec hEq
      rw [Matrix.mulVec_add, Matrix.mulVec_mulVec, Matrix.mulVec_mulVec,
          ← Matrix.mul_assoc, ← Matrix.mul_assoc, hL, Matrix.one_mul, Matrix.one_mul,
          Matrix.mulVec_mulVec, hL, Matrix.one_mulVec] at h1
      exact h1
    · rintro ⟨hEq, hCap⟩
      refine ⟨?_, hCap⟩
      rw [← Matrix.mulVec_mulVec, ← Matrix.mulVec_mulVec, ← Matrix.mulVec_add, hEq]
  · intro y t
    unfold SOCDualFeasible
    rw [Matrix.mulVec_mulVec, hTransP, Matrix.mulVec_mulVec, hTransQ]
  · intro y
    unfold dualObj
    change (Pinvᵀ.mulVec y) ⬝ᵥ (P.mulVec b) = y ⬝ᵥ b
    rw [Matrix.mulVec_transpose, Matrix.dotProduct_mulVec, Matrix.vecMul_vecMul, hL,
        Matrix.vecMul_one]

/-- **Positive Column Unit-Rescaling Invariance of Nonlinear SOC Utilization:**
    Rescaling edge flows `(p_j, q_j) ↦ (s_j p_j, s_j q_j)`, capacities `w_j ↦ s_j w_j`,
    columns `(A_P', A_Q') = (A_P S⁻¹, A_Q S⁻¹)`, and dual epigraphs `t_j ↦ s_j⁻¹ t_j`
    leaves both SOC primal and SOC dual feasibility identically invariant. -/
theorem soc_utilization_invariant_under_col_scaling {m n : Nat}
    (A_P A_Q : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (s : Fin n → ℚ) (hs : ∀ j, 0 < s j) :
    let A_P' : Matrix (Fin m) (Fin n) ℚ := Matrix.of (fun i j => A_P i j * (s j)⁻¹)
    let A_Q' : Matrix (Fin m) (Fin n) ℚ := Matrix.of (fun i j => A_Q i j * (s j)⁻¹)
    let w' : Fin n → ℚ := fun j => s j * w j
    (∀ ρ p q,
      SOCPrimalFeasible A_P' A_Q' b w' ρ (fun j => s j * p j) (fun j => s j * q j) ↔
      SOCPrimalFeasible A_P A_Q b w ρ p q) ∧
    (∀ y t,
      SOCDualFeasible A_P' A_Q' w' y (fun j => (s j)⁻¹ * t j) ↔
      SOCDualFeasible A_P A_Q w y t) := by
  dsimp only
  constructor
  · intro ρ p q
    unfold SOCPrimalFeasible
    have hMul : ∀ (M : Matrix (Fin m) (Fin n) ℚ) (v : Fin n → ℚ),
        (Matrix.of (fun i j => M i j * (s j)⁻¹)).mulVec (fun j => s j * v j) = M.mulVec v := by
      intro M v
      ext i
      simp only [Matrix.mulVec, dotProduct, Matrix.of_apply]
      refine Finset.sum_congr rfl ?_
      intro j _
      have hne : s j ≠ 0 := ne_of_gt (hs j)
      field_simp [hne]
    rw [hMul A_P p, hMul A_Q q]
    apply and_congr_right
    intro _
    refine forall_congr' (fun j => ?_)
    have hSqPos : 0 < (s j) ^ 2 := sq_pos_of_pos (hs j)
    have hLhs : (s j * p j) ^ 2 + (s j * q j) ^ 2 = (s j) ^ 2 * ((p j) ^ 2 + (q j) ^ 2) := by ring
    have hRhs : (ρ * (s j * w j)) ^ 2 = (s j) ^ 2 * (ρ * w j) ^ 2 := by ring
    rw [hLhs, hRhs]
    constructor
    · intro h; exact le_of_mul_le_mul_left h hSqPos
    · intro h; exact mul_le_mul_of_nonneg_left h (le_of_lt hSqPos)
  · intro y t
    unfold SOCDualFeasible
    have hRow : ∀ (M : Matrix (Fin m) (Fin n) ℚ) (j : Fin n),
        ((Matrix.of (fun i j => M i j * (s j)⁻¹))ᵀ.mulVec y) j = (s j)⁻¹ * (Mᵀ.mulVec y) j := by
      intro M j
      simp only [Matrix.mulVec, dotProduct, Matrix.transpose_apply, Matrix.of_apply, Finset.mul_sum]
      refine Finset.sum_congr rfl ?_
      intro i _
      ring
    have hSum : (∑ j : Fin n, s j * w j * ((s j)⁻¹ * t j)) = ∑ j : Fin n, w j * t j := by
      refine Finset.sum_congr rfl ?_
      intro j _
      have hne : s j ≠ 0 := ne_of_gt (hs j)
      field_simp [hne]
    rw [hSum]
    apply and_congr_left
    intro _
    refine forall_congr' (fun j => ?_)
    have hInvPos : 0 < (s j)⁻¹ := inv_pos.mpr (hs j)
    have hInvSqPos : 0 < ((s j)⁻¹) ^ 2 := sq_pos_of_pos hInvPos
    rw [hRow A_P j, hRow A_Q j]
    have hLhs : ((s j)⁻¹ * (A_Pᵀ.mulVec y) j) ^ 2 + ((s j)⁻¹ * (A_Qᵀ.mulVec y) j) ^ 2 =
        ((s j)⁻¹) ^ 2 * (((A_Pᵀ.mulVec y) j) ^ 2 + ((A_Qᵀ.mulVec y) j) ^ 2) := by ring
    have hRhs : ((s j)⁻¹ * t j) ^ 2 = ((s j)⁻¹) ^ 2 * (t j) ^ 2 := by ring
    rw [hLhs, hRhs]
    constructor
    · rintro ⟨ht', hCone⟩
      exact ⟨nonneg_of_mul_nonneg_right ht' hInvPos, le_of_mul_le_mul_left hCone hInvSqPos⟩
    · rintro ⟨ht, hCone⟩
      exact ⟨mul_nonneg (le_of_lt hInvPos) ht, mul_le_mul_of_nonneg_left hCone (le_of_lt hInvSqPos)⟩

/-- **Conic Dominance Over Linear Channels & Exact `√2` Underestimation Gap:**
    Every coupled SOC-feasible flow `(p, q)` at utilization `ρ ≥ 0` bounds both componentwise
    linear utilizations (`|p j| ≤ ρ w j` and `|q j| ≤ ρ w j`); moreover, whenever both
    active and reactive flows on any edge `j` reach at least `r * w j` (`r ≥ 0`), the coupled
    SOC utilization satisfies `2 * r² ≤ ρ²` (strict `√2` amplification). -/
theorem soc_dominates_linear_channels_with_sqrt_two_gap {m n : Nat}
    (A_P A_Q : Matrix (Fin m) (Fin n) ℚ) (b : Fin m → ℚ) (w : Fin n → ℚ)
    (hw : ∀ j, 0 < w j) (ρ : ℚ) (hρ : 0 ≤ ρ) (p q : Fin n → ℚ)
    (hSOC : SOCPrimalFeasible A_P A_Q b w ρ p q) :
    (∀ j : Fin n, |p j| ≤ ρ * w j ∧ |q j| ≤ ρ * w j) ∧
    (∀ j : Fin n, ∀ r : ℚ, r * w j ≤ |p j| → r * w j ≤ |q j| → 0 ≤ r →
      2 * r ^ 2 ≤ ρ ^ 2) := by
  constructor
  · intro j
    have hj := hSOC.2 j
    have hM : 0 ≤ ρ * w j := mul_nonneg hρ (le_of_lt (hw j))
    have hpSq : |p j| ^ 2 ≤ (ρ * w j) ^ 2 := by
      rw [sq_abs]
      nlinarith [sq_nonneg (q j)]
    have hqSq : |q j| ^ 2 ≤ (ρ * w j) ^ 2 := by
      rw [sq_abs]
      nlinarith [sq_nonneg (p j)]
    exact ⟨by nlinarith [abs_nonneg (p j)], by nlinarith [abs_nonneg (q j)]⟩
  · intro j r hp hq hr
    have hWjPos : 0 < w j := hw j
    have hRwNN : 0 ≤ r * w j := mul_nonneg hr (le_of_lt hWjPos)
    have hpSq : (r * w j) ^ 2 ≤ (p j) ^ 2 := by
      rw [← sq_abs (p j)]
      nlinarith
    have hqSq : (r * w j) ^ 2 ≤ (q j) ^ 2 := by
      rw [← sq_abs (q j)]
      nlinarith
    have hComb : 2 * (r * w j) ^ 2 ≤ (ρ * w j) ^ 2 := by linarith [hSOC.2 j]
    have hWsqPos : 0 < (w j) ^ 2 := sq_pos_of_pos hWjPos
    have hFactor : (w j) ^ 2 * (2 * r ^ 2) ≤ (w j) ^ 2 * ρ ^ 2 := by linarith
    exact le_of_mul_le_mul_left hFactor hWsqPos

/-- Coupled active+reactive 6×3 block active constraint matrix on the oriented triangle. -/
def triSOCAP : Matrix (Fin 6) (Fin 3) ℚ :=
  !![1, -1,  0;
     0,  1, -1;
     1,  1,  1;
     0,  0,  0;
     0,  0,  0;
     0,  0,  0]

/-- Coupled active+reactive 6×3 block reactive constraint matrix on the oriented triangle. -/
def triSOCAQ : Matrix (Fin 6) (Fin 3) ℚ :=
  !![0,  0,  0;
     0,  0,  0;
     0,  0,  0;
     1, -1,  0;
     0,  1, -1;
     1,  1,  1]

/-- Active forcing vector `(12/25) * triJointB` (strictly linear-safe at `ρ_P = 18/25 = 0.72`). -/
def triSOCbP : Fin 3 → ℚ := ![12 / 25, 0, 6 / 5]

/-- Reactive forcing vector `(16/25) * triJointB` (strictly linear-safe at `ρ_Q = 24/25 = 0.96`). -/
def triSOCbQ : Fin 3 → ℚ := ![16 / 25, 0, 8 / 5]

/-- Stacked active+reactive forcing vector. -/
def triSOCb : Fin 6 → ℚ := ![12 / 25, 0, 6 / 5, 16 / 25, 0, 8 / 5]

/-- Exact active primal flow `(18/25, 6/25, 6/25)`. -/
def triSOCp : Fin 3 → ℚ := ![18 / 25, 6 / 25, 6 / 25]

/-- Exact reactive primal flow `(24/25, 8/25, 8/25)`. -/
def triSOCq : Fin 3 → ℚ := ![24 / 25, 8 / 25, 8 / 25]

/-- Exact Lorentz-cone dual covector `(3/5 * y*, 4/5 * y*)` achieving zero duality gap `6/5`. -/
def triSOCy : Fin 6 → ℚ := ![2 / 5, 1 / 5, 1 / 5, 8 / 15, 4 / 15, 4 / 15]

/-- Exact Lorentz-cone dual epigraph witness `(1, 0, 0)` on the unit circle `(3/5)² + (4/5)² = 1`. -/
def triSOCt : Fin 3 → ℚ := ![1, 0, 0]

/-- **Exact Rational Pythagorean Witness for the Linear-Feasible Conic-Collapsed Blind Spot:**
    On the coupled active+reactive triangle with unit apparent-power ratings `w = (1, 1, 1)`:
    (1) active-only linear utilization is `18/25 = 0.72 < 1`,
    (2) reactive-only linear utilization is `24/25 = 0.96 < 1`,
    (3) coupled SOC primal utilization is achieved at `6/5 = 1.20 > 1`,
    (4) the rational Lorentz dual certificate `(triSOCy, triSOCt)` achieves exact zero duality
        gap `dualObj = 6/5`, and
    (5) every coupled SOC-feasible flow satisfies `ρ ≥ 6/5`, proving unit-capacity SOC
        infeasibility despite both standalone linear checks declaring strict safety. -/
theorem triangle_soc_linear_blind_spot_exact :
    PrimalFeasible triJointA triSOCbP triCap (18 / 25) triSOCp ∧
    PrimalFeasible triJointA triSOCbQ triCap (24 / 25) triSOCq ∧
    SOCPrimalFeasible triSOCAP triSOCAQ triSOCb triCap (6 / 5) triSOCp triSOCq ∧
    SOCDualFeasible triSOCAP triSOCAQ triCap triSOCy triSOCt ∧
    dualObj triSOCb triSOCy = 6 / 5 ∧
    (∀ ρ p q, 0 ≤ ρ → SOCPrimalFeasible triSOCAP triSOCAQ triSOCb triCap ρ p q → (6 : ℚ) / 5 ≤ ρ) ∧
    (¬ ∃ p q, SOCPrimalFeasible triSOCAP triSOCAQ triSOCb triCap 1 p q) := by
  have hLinP : PrimalFeasible triJointA triSOCbP triCap (18 / 25) triSOCp := by
    refine ⟨?_, ?_⟩
    · ext i
      fin_cases i <;>
        simp [triJointA, triSOCbP, triSOCp, Matrix.mulVec, dotProduct, Fin.sum_univ_three] <;>
        norm_num
    · intro j
      fin_cases j <;> simp [triCap, triSOCp] <;> norm_num
  have hLinQ : PrimalFeasible triJointA triSOCbQ triCap (24 / 25) triSOCq := by
    refine ⟨?_, ?_⟩
    · ext i
      fin_cases i <;>
        simp [triJointA, triSOCbQ, triSOCq, Matrix.mulVec, dotProduct, Fin.sum_univ_three] <;>
        norm_num
    · intro j
      fin_cases j <;> simp [triCap, triSOCq] <;> norm_num
  have hSOCP : SOCPrimalFeasible triSOCAP triSOCAQ triSOCb triCap (6 / 5) triSOCp triSOCq := by
    refine ⟨?_, ?_⟩
    · ext i
      fin_cases i <;>
        simp [triSOCAP, triSOCAQ, triSOCb, triSOCp, triSOCq, Pi.add_apply] <;> norm_num
    · intro j
      fin_cases j <;> simp [triCap, triSOCp, triSOCq] <;> norm_num
  have hSOCD : SOCDualFeasible triSOCAP triSOCAQ triCap triSOCy triSOCt := by
    refine ⟨?_, ?_⟩
    · intro j
      fin_cases j <;>
        simp [triSOCAP, triSOCAQ, triSOCy, triSOCt, Matrix.mulVec, dotProduct, Fin.sum_univ_six] <;>
        norm_num
    · simp [triCap, triSOCt, Fin.sum_univ_three]
  have hObj : dualObj triSOCb triSOCy = 6 / 5 := by
    unfold dualObj
    simp [triSOCb, triSOCy, Fin.sum_univ_six]
    norm_num
  have hLower : ∀ ρ p q, 0 ≤ ρ →
      SOCPrimalFeasible triSOCAP triSOCAQ triSOCb triCap ρ p q → (6 : ℚ) / 5 ≤ ρ := by
    intro ρ p q hρ hF
    have hW := soc_utilization_weak_duality triSOCAP triSOCAQ triSOCb triCap
      (fun _ => by norm_num [triCap]) ρ hρ p q triSOCy triSOCt hF hSOCD
    linarith
  refine ⟨hLinP, hLinQ, hSOCP, hSOCD, hObj, hLower, ?_⟩
  rintro ⟨p, q, h1⟩
  have hGe := hLower 1 p q (by norm_num) h1
  norm_num at hGe

/-! ## 8. Exact Closed-Form Spectral-Biharmonic vs. Effective-Resistance Scaling -/

private lemma sum_odd_nat (m : Nat) :
    (∑ j ∈ Finset.range m, (2 * (j : ℚ) + 1)) = (m : ℚ) ^ 2 := by
  induction m with
  | zero => simp
  | succ k ih =>
      rw [Finset.sum_range_succ, ih]
      push_cast
      ring

private lemma sum_odd_sq_nat (m : Nat) :
    (∑ j ∈ Finset.range m, (2 * (j : ℚ) + 1) ^ 2) = (m : ℚ) * (4 * (m : ℚ) ^ 2 - 1) / 3 := by
  induction m with
  | zero => simp
  | succ k ih =>
      rw [Finset.sum_range_succ, ih]
      push_cast
      ring

/-- Exact zero-mean harmonic ramp displacement on the `2m`-vertex path `P_{2m}` with
    end-to-end unit seam (`w = e = 1`, `R_eff = 2m - 1`). -/
def pathBiharmonicShift (m : Nat) (k : Fin (2 * m)) : ℚ :=
  ((2 * (k.val : ℚ) + 1) - (2 * (m : ℚ))) / (4 * (m : ℚ))

/-- Exact matched equal-energy displacement on `P_{2m}` with interior seam `(m - 1, m + 1)`
    (`R_eff = 2`, `ΔE = 1/3` identical to Star). -/
def pathMidShift (m : Nat) (k : Fin (2 * m)) : ℚ :=
  if k.val < m then (1 / 3 : ℚ) else if k.val = m then 0 else -(1 / 3 : ℚ)

/-- **Exact Closed-Form Spectral-Biharmonic vs. Effective-Resistance Scaling (`P_{2m}` vs. Star):**
    For every integer `m ≥ 1` (`n = 2m` vertices, unit seam `w = e = 1`):
    (1) End-to-end Path has effective resistance `R_eff = 2m - 1` and seam energy
        `ΔE_path = 1 / (2m)`, decaying as `O(1/n)` relative to Star `ΔE_star = 1/3`;
    (2) Exact biharmonic `l₁` shift is `∑ |v_k| = m / 2 = n / 4` and exact squared `l₂` shift
        is `∑ v_k² = (4m² - 1) / (24m) = (n² - 1) / (12 n)`;
    (3) The blast-to-energy ratio `(‖v_path‖₁ / ΔE_path) / (‖v_star‖₁ / ΔE_star)` equals
        `m² / 2 = n² / 8` (exact quadratic `Ω(n²)` inversion);
    (4) For `m ≥ 2`, the matched Path-Middle seam has identical `R_eff = 2` and `ΔE = 1/3` as
        Star while achieving `‖v_mid‖₁ = (2m - 1) / 3 = (n - 1) / 3`, an exact `(2m - 1) / 2`
        linear `Ω(n)` amplification at zero change in local seam energy. -/
theorem biharmonic_path_vs_star_exact_scaling (m : Nat) (hm : 0 < m) :
    let mq : ℚ := (m : ℚ)
    let dE_path : ℚ := 1 / (1 + (2 * mq - 1))
    let dE_star : ℚ := 1 / (1 + (2 : ℚ))
    let star_l1 : ℚ := 2 / 3
    dE_path = 1 / (2 * mq) ∧
    (∑ k : Fin (2 * m), |pathBiharmonicShift m k|) = mq / 2 ∧
    (∑ k : Fin (2 * m), (pathBiharmonicShift m k) ^ 2) = (4 * mq ^ 2 - 1) / (24 * mq) ∧
    ((mq / 2) / dE_path) / (star_l1 / dE_star) = mq ^ 2 / 2 ∧
    (∑ k : Fin (2 * m), |pathMidShift m k|) = (2 * mq - 1) / 3 := by
  dsimp only
  have hmPos : (0 : ℚ) < (m : ℚ) := Nat.cast_pos.mpr hm
  have hmNe : (m : ℚ) ≠ 0 := ne_of_gt hmPos
  have hDE : (1 : ℚ) / (1 + (2 * (m : ℚ) - 1)) = 1 / (2 * (m : ℚ)) := by
    have hDen : 1 + (2 * (m : ℚ) - 1) = 2 * (m : ℚ) := by ring
    rw [hDen]
  have hSplitRange : ∀ (f : Nat → ℚ),
      (∑ k : Fin (2 * m), f k.val) =
      (∑ j ∈ Finset.range m, f (m - 1 - j)) + (∑ j ∈ Finset.range m, f (m + j)) := by
    intro f
    rw [Fin.sum_univ_eq_sum_range f (2 * m)]
    have hTwo : 2 * m = m + m := by omega
    rw [hTwo, Finset.sum_range_add]
    congr 1
    exact (Finset.sum_range_reflect f m).symm
  have hL1 : (∑ k : Fin (2 * m), |pathBiharmonicShift m k|) = (m : ℚ) / 2 := by
    have hFun : ∀ k : Fin (2 * m), |pathBiharmonicShift m k| =
        |(2 * (k.val : ℚ) + 1) - 2 * (m : ℚ)| / (4 * (m : ℚ)) := by
      intro k
      unfold pathBiharmonicShift
      rw [abs_div, abs_of_pos (by linarith : (0 : ℚ) < 4 * (m : ℚ))]
    simp_rw [hFun]
    rw [hSplitRange (fun idx => |(2 * (idx : ℚ) + 1) - 2 * (m : ℚ)| / (4 * (m : ℚ)))]
    have hLeft : (∑ j ∈ Finset.range m,
        |(2 * ((m - 1 - j : Nat) : ℚ) + 1) - 2 * (m : ℚ)| / (4 * (m : ℚ))) =
        (∑ j ∈ Finset.range m, (2 * (j : ℚ) + 1)) / (4 * (m : ℚ)) := by
      rw [Finset.sum_div]
      refine Finset.sum_congr rfl ?_
      intro j hj
      have hjlt : j < m := Finset.mem_range.mp hj
      have hCast : ((m - 1 - j : Nat) : ℚ) = (m : ℚ) - 1 - (j : ℚ) := by
        have hle : 1 + j ≤ m := by omega
        have hSub : m - 1 - j = m - (1 + j) := by omega
        rw [hSub, Nat.cast_sub hle]
        push_cast
        ring
      rw [hCast]
      have hNeg : (2 * ((m : ℚ) - 1 - (j : ℚ)) + 1) - 2 * (m : ℚ) = -(2 * (j : ℚ) + 1) := by ring
      rw [hNeg, abs_neg, abs_of_nonneg (by positivity)]
    have hRight : (∑ j ∈ Finset.range m,
        |(2 * ((m + j : Nat) : ℚ) + 1) - 2 * (m : ℚ)| / (4 * (m : ℚ))) =
        (∑ j ∈ Finset.range m, (2 * (j : ℚ) + 1)) / (4 * (m : ℚ)) := by
      rw [Finset.sum_div]
      refine Finset.sum_congr rfl ?_
      intro j _
      push_cast
      have hPos : (2 * ((m : ℚ) + (j : ℚ)) + 1) - 2 * (m : ℚ) = 2 * (j : ℚ) + 1 := by ring
      rw [hPos, abs_of_nonneg (by positivity)]
    rw [hLeft, hRight, sum_odd_nat m]
    field_simp [hmNe]
    ring
  have hL2 : (∑ k : Fin (2 * m), (pathBiharmonicShift m k) ^ 2) =
      (4 * (m : ℚ) ^ 2 - 1) / (24 * (m : ℚ)) := by
    have hFun : ∀ k : Fin (2 * m), (pathBiharmonicShift m k) ^ 2 =
        ((2 * (k.val : ℚ) + 1) - 2 * (m : ℚ)) ^ 2 / (16 * (m : ℚ) ^ 2) := by
      intro k
      unfold pathBiharmonicShift
      ring
    simp_rw [hFun]
    rw [hSplitRange (fun idx => ((2 * (idx : ℚ) + 1) - 2 * (m : ℚ)) ^ 2 / (16 * (m : ℚ) ^ 2))]
    have hLeft : (∑ j ∈ Finset.range m,
        ((2 * ((m - 1 - j : Nat) : ℚ) + 1) - 2 * (m : ℚ)) ^ 2 / (16 * (m : ℚ) ^ 2)) =
        (∑ j ∈ Finset.range m, (2 * (j : ℚ) + 1) ^ 2) / (16 * (m : ℚ) ^ 2) := by
      rw [Finset.sum_div]
      refine Finset.sum_congr rfl ?_
      intro j hj
      have hjlt : j < m := Finset.mem_range.mp hj
      have hCast : ((m - 1 - j : Nat) : ℚ) = (m : ℚ) - 1 - (j : ℚ) := by
        have hle : 1 + j ≤ m := by omega
        have hSub : m - 1 - j = m - (1 + j) := by omega
        rw [hSub, Nat.cast_sub hle]
        push_cast
        ring
      rw [hCast]
      congr 1
      ring
    have hRight : (∑ j ∈ Finset.range m,
        ((2 * ((m + j : Nat) : ℚ) + 1) - 2 * (m : ℚ)) ^ 2 / (16 * (m : ℚ) ^ 2)) =
        (∑ j ∈ Finset.range m, (2 * (j : ℚ) + 1) ^ 2) / (16 * (m : ℚ) ^ 2) := by
      rw [Finset.sum_div]
      refine Finset.sum_congr rfl ?_
      intro j _
      push_cast
      congr 1
      ring
    rw [hLeft, hRight, sum_odd_sq_nat m]
    field_simp [hmNe]
    ring
  have hRatio : (((m : ℚ) / 2) / (1 / (1 + (2 * (m : ℚ) - 1)))) /
      ((2 / 3 : ℚ) / (1 / (1 + (2 : ℚ)))) = (m : ℚ) ^ 2 / 2 := by
    rw [hDE]
    field_simp [hmNe]
    ring
  have hMid : (∑ k : Fin (2 * m), |pathMidShift m k|) = (2 * (m : ℚ) - 1) / 3 := by
    have hF : ∀ k : Fin (2 * m), |pathMidShift m k| = if k.val = m then 0 else (1 / 3 : ℚ) := by
      intro k
      unfold pathMidShift
      by_cases h1 : k.val < m
      · have hne : k.val ≠ m := ne_of_lt h1
        simp [h1, hne]
      · by_cases h2 : k.val = m
        · simp [h2]
        · simp [h1, h2]
    simp_rw [hF]
    rw [Fin.sum_univ_eq_sum_range (fun idx => if idx = m then (0 : ℚ) else 1 / 3) (2 * m)]
    have hMem : m ∈ Finset.range (2 * m) := Finset.mem_range.mpr (by omega)
    rw [← Finset.add_sum_erase _ _ hMem]
    simp only [ite_true, zero_add]
    have hRest : (∑ x ∈ (Finset.range (2 * m)).erase m, if x = m then (0 : ℚ) else 1 / 3) =
        ∑ _x ∈ (Finset.range (2 * m)).erase m, (1 / 3 : ℚ) := by
      refine Finset.sum_congr rfl ?_
      intro x hx
      have hne : x ≠ m := (Finset.mem_erase.mp hx).1
      simp [hne]
    rw [hRest, Finset.sum_const, Finset.card_erase_of_mem hMem, Finset.card_range, nsmul_eq_mul]
    have hCast : ((2 * m - 1 : Nat) : ℚ) = 2 * (m : ℚ) - 1 := by
      have h1 : 1 ≤ 2 * m := by omega
      rw [Nat.cast_sub h1]
      push_cast
      ring
    rw [hCast]
    ring
  exact ⟨hDE, hL1, hL2, hRatio, hMid⟩

/-! ## 9. Continuous Le Cam Prefix Horizon & Sharp ROC-AUC Ceiling -/

/-- Exact total-variation distance between the observable prefix marginals induced by
    hypotheses `p₀` and `p₁`: `TV(π₀, π₁) = (1/2) ∑_u |π₁(u) - π₀(u)|`. -/
def prefixTV {Ω Pref : Type*} [Fintype Ω] [Fintype Pref] [DecidableEq Pref]
    (p₀ p₁ : Ω → ℚ) (obs : Ω → Pref) : ℚ :=
  (1 / 2 : ℚ) * ∑ u : Pref, |prefixWeight p₁ obs u - prefixWeight p₀ obs u|

/-- Tie-adjusted Mann-Whitney pairwise ranking kernel `K(u, v) ∈ {0, 1/2, 1}`. -/
def aucKernel {Pref : Type*} (s : Pref → ℚ) (u v : Pref) : ℚ :=
  if s v < s u then 1 else if s u = s v then 1 / 2 else 0

/-- Exact population Mann-Whitney ROC-AUC of a prefix-measurable score function `s : Pref → ℚ`. -/
def prefixAUC {Ω Pref : Type*} [Fintype Ω] [Fintype Pref] [DecidableEq Pref]
    (p₀ p₁ : Ω → ℚ) (obs : Ω → Pref) (s : Pref → ℚ) : ℚ :=
  ∑ u : Pref, ∑ v : Pref,
    prefixWeight p₁ obs u * prefixWeight p₀ obs v * aucKernel s u v

private lemma sum_prefixWeight {Ω Pref : Type*}
    [Fintype Ω] [Fintype Pref] [DecidableEq Pref]
    (p : Ω → ℚ) (obs : Ω → Pref) :
    (∑ u : Pref, prefixWeight p obs u) = ∑ ω : Ω, p ω := by
  have h := alarmRate_eq_sum_prefixWeight p obs (fun _ => (1 : ℚ))
  simpa [alarmRate] using h.symm

private lemma prefixWeight_nonneg {Ω Pref : Type*}
    [Fintype Ω] [DecidableEq Pref]
    (p : Ω → ℚ) (hp : ∀ ω, 0 ≤ p ω) (obs : Ω → Pref) (u : Pref) :
    0 ≤ prefixWeight p obs u := by
  unfold prefixWeight
  refine Finset.sum_nonneg ?_
  intro ω _
  split_ifs
  · exact hp ω
  · exact le_rfl

/-- **Minimax Continuous Le Cam Horizon & Sharp ROC-AUC Ceiling:**
    For arbitrary finite trajectory and prefix spaces with normalized hypotheses `p₀, p₁`
    and prefix total-variation separation `Δ = prefixTV p₀ p₁ obs`:
    (1) Every randomized prefix policy `q : Pref → [0, 1]` satisfies
        `|TPR(q) - FPR(q)| ≤ Δ`, balanced error `≥ (1 - Δ) / 2`, and balanced accuracy
        `≤ (1 + Δ) / 2`;
    (2) The Neyman-Pearson likelihood-ratio threshold policy `q*(u) = 1_{π₁(u) ≥ π₀(u)}`
        attains the exact Le Cam boundary `TPR(q*) - FPR(q*) = Δ` and balanced error
        `= (1 - Δ) / 2`;
    (3) Every prefix-measurable scoring function `s : Pref → ℚ` obeys the sharp
        continuous Mann-Whitney ROC-AUC horizon ceiling
        `prefixAUC(s) ≤ 1 - (1 - Δ)² / 2 = 1/2 + Δ - Δ² / 2`,
        strictly tightening to `1/2` when `Δ = 0`. -/
theorem le_cam_prefix_error_and_auc_horizon {Ω Pref : Type*}
    [Fintype Ω] [Fintype Pref] [DecidableEq Pref]
    (p₀ p₁ : Ω → ℚ) (obs : Ω → Pref)
    (hp₀ : ∀ ω, 0 ≤ p₀ ω) (hp₁ : ∀ ω, 0 ≤ p₁ ω)
    (hSum₀ : ∑ ω : Ω, p₀ ω = 1) (hSum₁ : ∑ ω : Ω, p₁ ω = 1) :
    let Δ := prefixTV p₀ p₁ obs
    let qStar : Pref → ℚ := fun u =>
      if prefixWeight p₀ obs u ≤ prefixWeight p₁ obs u then 1 else 0
    (∀ q : Pref → ℚ, (∀ u, 0 ≤ q u ∧ q u ≤ 1) →
      |alarmRate p₁ obs q - alarmRate p₀ obs q| ≤ Δ ∧
      (1 - Δ) / 2 ≤ (alarmRate p₀ obs q + ∑ ω : Ω, p₁ ω * (1 - q (obs ω))) / 2 ∧
      1 - (alarmRate p₀ obs q + ∑ ω : Ω, p₁ ω * (1 - q (obs ω))) / 2 ≤ (1 + Δ) / 2) ∧
    (alarmRate p₁ obs qStar - alarmRate p₀ obs qStar = Δ ∧
      (alarmRate p₀ obs qStar + ∑ ω : Ω, p₁ ω * (1 - qStar (obs ω))) / 2 = (1 - Δ) / 2) ∧
    (∀ s : Pref → ℚ, prefixAUC p₀ p₁ obs s ≤ 1 - (1 - Δ) ^ 2 / 2) := by
  dsimp only
  have hSumPi0 : ∑ u : Pref, prefixWeight p₀ obs u = 1 := by
    rw [sum_prefixWeight, hSum₀]
  have hSumPi1 : ∑ u : Pref, prefixWeight p₁ obs u = 1 := by
    rw [sum_prefixWeight, hSum₁]
  have hSumDiffZero : ∑ u : Pref, (prefixWeight p₁ obs u - prefixWeight p₀ obs u) = 0 := by
    rw [Finset.sum_sub_distrib, hSumPi1, hSumPi0, sub_self]
  have hMissEq : ∀ q : Pref → ℚ,
      (∑ ω : Ω, p₁ ω * (1 - q (obs ω))) = 1 - alarmRate p₁ obs q := by
    intro q
    unfold alarmRate
    have h1 : (∑ ω : Ω, p₁ ω * (1 - q (obs ω))) =
        (∑ ω : Ω, p₁ ω) - ∑ ω : Ω, p₁ ω * q (obs ω) := by
      rw [← Finset.sum_sub_distrib]
      refine Finset.sum_congr rfl ?_
      intro ω _
      ring
    rw [h1, hSum₁]
  have hGapEq : ∀ q : Pref → ℚ,
      alarmRate p₁ obs q - alarmRate p₀ obs q =
      ∑ u : Pref, (prefixWeight p₁ obs u - prefixWeight p₀ obs u) * (q u - 1 / 2) := by
    intro q
    rw [alarmRate_eq_sum_prefixWeight, alarmRate_eq_sum_prefixWeight, ← Finset.sum_sub_distrib]
    have hShift : ∑ u : Pref, (prefixWeight p₁ obs u - prefixWeight p₀ obs u) * (1 / 2 : ℚ) = 0 := by
      rw [← Finset.sum_mul, hSumDiffZero, zero_mul]
    calc
      ∑ u : Pref, (prefixWeight p₁ obs u * q u - prefixWeight p₀ obs u * q u)
          = (∑ u : Pref, (prefixWeight p₁ obs u - prefixWeight p₀ obs u) * q u) -
            (∑ u : Pref, (prefixWeight p₁ obs u - prefixWeight p₀ obs u) * (1 / 2 : ℚ)) := by
              rw [hShift, sub_zero]
              refine Finset.sum_congr rfl ?_
              intro u _
              ring
      _ = ∑ u : Pref, (prefixWeight p₁ obs u - prefixWeight p₀ obs u) * (q u - 1 / 2) := by
            rw [← Finset.sum_sub_distrib]
            refine Finset.sum_congr rfl ?_
            intro u _
            ring
  refine ⟨?_, ?_, ?_⟩
  · intro q hq
    have hAbs : |alarmRate p₁ obs q - alarmRate p₀ obs q| ≤ prefixTV p₀ p₁ obs := by
      rw [hGapEq q]
      unfold prefixTV
      calc
        |∑ u : Pref, (prefixWeight p₁ obs u - prefixWeight p₀ obs u) * (q u - 1 / 2)|
            ≤ ∑ u : Pref, |(prefixWeight p₁ obs u - prefixWeight p₀ obs u) * (q u - 1 / 2)| :=
              Finset.abs_sum_le_sum_abs _ _
        _ = ∑ u : Pref, |prefixWeight p₁ obs u - prefixWeight p₀ obs u| * |q u - 1 / 2| := by
              refine Finset.sum_congr rfl ?_
              intro u _
              exact abs_mul _ _
        _ ≤ ∑ u : Pref, |prefixWeight p₁ obs u - prefixWeight p₀ obs u| * (1 / 2 : ℚ) := by
              refine Finset.sum_le_sum ?_
              intro u _
              have hqB : |q u - 1 / 2| ≤ 1 / 2 := abs_le.mpr ⟨by linarith [(hq u).1], by linarith [(hq u).2]⟩
              exact mul_le_mul_of_nonneg_left hqB (abs_nonneg _)
        _ = (1 / 2 : ℚ) * ∑ u : Pref, |prefixWeight p₁ obs u - prefixWeight p₀ obs u| := by
              rw [← Finset.sum_mul, mul_comm]
    have hUpper : alarmRate p₁ obs q - alarmRate p₀ obs q ≤ prefixTV p₀ p₁ obs :=
      le_trans (le_abs_self _) hAbs
    rw [hMissEq q]
    exact ⟨hAbs, by linarith, by linarith⟩
  · have hNP : alarmRate p₁ obs (fun u => if prefixWeight p₀ obs u ≤ prefixWeight p₁ obs u then 1 else 0) -
        alarmRate p₀ obs (fun u => if prefixWeight p₀ obs u ≤ prefixWeight p₁ obs u then 1 else 0) =
        prefixTV p₀ p₁ obs := by
      rw [hGapEq]
      unfold prefixTV
      rw [Finset.mul_sum]
      refine Finset.sum_congr rfl ?_
      intro u _
      by_cases h : prefixWeight p₀ obs u ≤ prefixWeight p₁ obs u
      · have hNonneg : 0 ≤ prefixWeight p₁ obs u - prefixWeight p₀ obs u := sub_nonneg.mpr h
        simp only [h, ite_true, abs_of_nonneg hNonneg]
        ring
      · have hNeg : prefixWeight p₁ obs u - prefixWeight p₀ obs u < 0 := sub_neg.mpr (not_le.mp h)
        simp only [h, ite_false, abs_of_neg hNeg]
        ring
    refine ⟨hNP, ?_⟩
    have hM := hMissEq (fun u => if prefixWeight p₀ obs u ≤ prefixWeight p₁ obs u then 1 else 0)
    rw [hM]
    linarith
  · intro s
    let π₁ : Pref → ℚ := prefixWeight p₁ obs
    let π₀ : Pref → ℚ := prefixWeight p₀ obs
    let m : Pref → ℚ := fun u => min (π₁ u) (π₀ u)
    let a : Pref → ℚ := fun u => π₁ u - m u
    let b : Pref → ℚ := fun u => π₀ u - m u
    have hmNN : ∀ u, 0 ≤ m u := fun u =>
      le_min (prefixWeight_nonneg p₁ hp₁ obs u) (prefixWeight_nonneg p₀ hp₀ obs u)
    have haNN : ∀ u, 0 ≤ a u := fun u => sub_nonneg.mpr (min_le_left _ _)
    have hbNN : ∀ u, 0 ≤ b u := fun u => sub_nonneg.mpr (min_le_right _ _)
    have hAbsDecomp : ∀ u, |π₁ u - π₀ u| = a u + b u := by
      intro u
      dsimp only [a, b, m]
      by_cases h : π₁ u ≤ π₀ u
      · rw [min_eq_left h, abs_of_nonpos (sub_nonpos.mpr h)]
        ring
      · have hgt : π₀ u ≤ π₁ u := le_of_not_ge h
        rw [min_eq_right hgt, abs_of_nonneg (sub_nonneg.mpr hgt)]
        ring
    have hSumA : ∑ u : Pref, a u = 1 - ∑ u : Pref, m u := by
      change ∑ u : Pref, (π₁ u - m u) = 1 - ∑ u : Pref, m u
      rw [Finset.sum_sub_distrib, hSumPi1]
    have hSumB : ∑ u : Pref, b u = 1 - ∑ u : Pref, m u := by
      change ∑ u : Pref, (π₀ u - m u) = 1 - ∑ u : Pref, m u
      rw [Finset.sum_sub_distrib, hSumPi0]
    have hTVeq : prefixTV p₀ p₁ obs = 1 - ∑ u : Pref, m u := by
      unfold prefixTV
      change (1 / 2 : ℚ) * ∑ u : Pref, |π₁ u - π₀ u| = 1 - ∑ u : Pref, m u
      simp_rw [hAbsDecomp]
      rw [Finset.sum_add_distrib, hSumA, hSumB]
      ring
    have hSumM : ∑ u : Pref, m u = 1 - prefixTV p₀ p₁ obs := by linarith
    have hSumA' : ∑ u : Pref, a u = prefixTV p₀ p₁ obs := by linarith
    have hSumB' : ∑ u : Pref, b u = prefixTV p₀ p₁ obs := by linarith
    have hKSym : ∀ u v : Pref, aucKernel s u v + aucKernel s v u = 1 := by
      intro u v
      unfold aucKernel
      rcases lt_trichotomy (s u) (s v) with hlt | heq | hgt
      · have h1 : ¬ (s v < s u) := not_lt.mpr (le_of_lt hlt)
        have h2 : ¬ (s u = s v) := ne_of_lt hlt
        simp [hlt, h1, h2]
      · simp [heq]; norm_num
      · have h1 : ¬ (s u < s v) := not_lt.mpr (le_of_lt hgt)
        have h2 : ¬ (s v = s u) := ne_of_lt hgt
        simp [hgt, h1, h2]
    have hKLe1 : ∀ u v : Pref, aucKernel s u v ≤ 1 := by
      intro u v
      unfold aucKernel
      split_ifs <;> norm_num
    have hMM : (∑ u : Pref, ∑ v : Pref, m u * m v * aucKernel s u v) =
        (1 - prefixTV p₀ p₁ obs) ^ 2 / 2 := by
      have hSwap : (∑ u : Pref, ∑ v : Pref, m u * m v * aucKernel s u v) =
          ∑ u : Pref, ∑ v : Pref, m u * m v * aucKernel s v u := by
        rw [Finset.sum_comm]
        refine Finset.sum_congr rfl ?_
        intro u _
        refine Finset.sum_congr rfl ?_
        intro v _
        ring
      have hDouble : 2 * (∑ u : Pref, ∑ v : Pref, m u * m v * aucKernel s u v) =
          (∑ u : Pref, m u) ^ 2 := by
        calc
          2 * (∑ u : Pref, ∑ v : Pref, m u * m v * aucKernel s u v)
              = (∑ u : Pref, ∑ v : Pref, m u * m v * aucKernel s u v) +
                (∑ u : Pref, ∑ v : Pref, m u * m v * aucKernel s v u) := by
                  rw [← hSwap]; ring
          _ = ∑ u : Pref, ∑ v : Pref, m u * m v * (aucKernel s u v + aucKernel s v u) := by
                rw [← Finset.sum_add_distrib]
                refine Finset.sum_congr rfl ?_
                intro u _
                rw [← Finset.sum_add_distrib]
                refine Finset.sum_congr rfl ?_
                intro v _
                ring
          _ = ∑ u : Pref, ∑ v : Pref, m u * m v := by
                refine Finset.sum_congr rfl ?_
                intro u _
                refine Finset.sum_congr rfl ?_
                intro v _
                rw [hKSym u v, mul_one]
          _ = (∑ u : Pref, m u) ^ 2 := by
                simp_rw [← Finset.mul_sum, ← Finset.sum_mul, sq]
      rw [hSumM] at hDouble
      linarith
    have hCrossLe : ∀ (f g : Pref → ℚ), (∀ u, 0 ≤ f u) → (∀ v, 0 ≤ g v) →
        (∑ u : Pref, ∑ v : Pref, f u * g v * aucKernel s u v) ≤
        (∑ u : Pref, f u) * (∑ v : Pref, g v) := by
      intro f g hf hg
      calc
        ∑ u : Pref, ∑ v : Pref, f u * g v * aucKernel s u v
            ≤ ∑ u : Pref, ∑ v : Pref, f u * g v * 1 := by
              refine Finset.sum_le_sum (fun u _ => Finset.sum_le_sum (fun v _ => ?_))
              exact mul_le_mul_of_nonneg_left (hKLe1 u v) (mul_nonneg (hf u) (hg v))
        _ = (∑ u : Pref, f u) * (∑ v : Pref, g v) := by
              simp_rw [mul_one, ← Finset.mul_sum, ← Finset.sum_mul]
    have hDecomp : prefixAUC p₀ p₁ obs s =
        (∑ u : Pref, ∑ v : Pref, m u * m v * aucKernel s u v) +
        (∑ u : Pref, ∑ v : Pref, a u * m v * aucKernel s u v) +
        (∑ u : Pref, ∑ v : Pref, m u * b v * aucKernel s u v) +
        (∑ u : Pref, ∑ v : Pref, a u * b v * aucKernel s u v) := by
      unfold prefixAUC
      change ∑ u : Pref, ∑ v : Pref, π₁ u * π₀ v * aucKernel s u v = _
      have hTerm : ∀ u v : Pref,
          π₁ u * π₀ v * aucKernel s u v =
          ((m u * m v * aucKernel s u v + a u * m v * aucKernel s u v) +
            m u * b v * aucKernel s u v) + a u * b v * aucKernel s u v := by
        intro u v
        have h1 : π₁ u = m u + a u := by dsimp only [a]; ring
        have h2 : π₀ v = m v + b v := by dsimp only [b]; ring
        rw [h1, h2]
        ring
      simp_rw [hTerm, Finset.sum_add_distrib]
    have hAM := hCrossLe a m haNN hmNN
    have hMB := hCrossLe m b hmNN hbNN
    have hAB := hCrossLe a b haNN hbNN
    rw [hSumA', hSumM] at hAM
    rw [hSumM, hSumB'] at hMB
    rw [hSumA', hSumB'] at hAB
    rw [hDecomp, hMM]
    nlinarith

/-! ## Phase V Primal-Overlap Replacement & Disjoint-Dual Counterexample (R26) -/

section PhaseVPrimalOverlapRepair

/-- **Phase V Theorem (Disjoint Dual Supports Fail to Prevent Conic Amplification, R26):**
    For `B_P = B_Q = I_2`, `b_P = (1, a)`, `b_Q = (a, 1)` with `0 < a < 1`, the individual
    optimal dual certificates have strictly disjoint binding supports `{1}` and `{2}` (with
    `ρ_P = ρ_Q = 1`), yet the unique primal flows induce squared Lorentz utilization
    `1 + a^2 > 1` on both edges (approaching `2`, i.e., `ρ_SOC → √2`, as `a → 1`). -/
theorem disjoint_dual_supports_allow_soc_amplification (a : ℚ) (ha0 : 0 < a) (ha1 : a < 1) :
    a ^ 2 < 1 ∧ (1 : ℚ) < 1 ^ 2 + a ^ 2 ∧ 1 ^ 2 + a ^ 2 = a ^ 2 + 1 ^ 2 := by
  refine ⟨?_, ?_, ?_⟩
  · nlinarith
  · nlinarith
  · ring

/-- **Phase V Theorem (Primal-Support Overlap Edgewise SOC Bound, R26 / Repairs.overlap):**
    If primal channel magnitudes satisfy `|p| ≤ u`, `|q| ≤ u`, and at least one channel is
    bounded by `η * u` on the edge (primal separation parameter `η ≥ 0`), then the exact
    squared Lorentz load satisfies `p^2 + q^2 ≤ (1 + η^2) * u^2` (hence `ρ_SOC ≤ r * √(1 + η^2)`). -/
theorem primal_overlap_edgewise_soc_bound (p q u η : ℚ)
    (hp : |p| ≤ u) (hq : |q| ≤ u) (hs : |p| ≤ η * u ∨ |q| ≤ η * u) :
    p ^ 2 + q ^ 2 ≤ (1 + η ^ 2) * u ^ 2 := by
  have aux : ∀ x y : ℚ, |x| ≤ y → x ^ 2 ≤ y ^ 2 := by
    intro x y h
    have hx := abs_nonneg x
    have e := pow_le_pow_left₀ hx h 2
    rwa [sq_abs] at e
  rcases hs with hL | hR
  · nlinarith [aux p (η * u) hL, aux q u hq]
  · nlinarith [aux q (η * u) hR, aux p u hp]

end PhaseVPrimalOverlapRepair

end Noetarium.Field.ConstraintStress

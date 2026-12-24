import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Matrix.Basic
import Mathlib.Data.Matrix.Mul
import Mathlib.LinearAlgebra.Matrix.Kronecker
import Mathlib.Data.Nat.Prime.Basic
import Mathlib.Data.Rat.Cast.Defs
import Mathlib.Basic.Real.Basic
import Mathlib.Data.ZMod.Basic
import Mathlib.LinearAlgebra.Matrix.Rank
import Mathlib.LinearAlgebra.Matrix.Trace
import Mathlib.Tactic

/-!
# Noetarium.Field.ATF.Core

Foundational axiomatic core of **Arithmetic Tensor Fields (ATF)** in Lean 4:

1. **Local Arithmetic Coefficient Ring (`localRatSubring p`):**
   The DVR localization `ℤ_(p) = { q : ℚ | Nat.Coprime p q.den }` realized as a
   canonical `Subring ℚ` for every integer `p` (in particular every prime `p`).
2. **Multi-Place Evaluation Homomorphisms (`archEval p`, `modEval p k`):**
   Simultaneous archimedean embedding `σ : ℤ_(p) →+* ℝ` (proved injective) and
   projective tower of non-archimedean modular reductions `ρ_{p,k} : ℤ_(p) →+* ZMod (p^k)`
   (proved to be ring homomorphisms compatible across precision drops `k ≤ K`).
3. **Compositional Finite Transport & Lattice Basis Invariance:**
   Ring-homomorphism transport through serial contraction (`Matrix.mul`) and parallel
   tensor composition (`Matrix.kronecker`), lattice basis-change invariance under `GL_n(R)`
   (`lattice_basis_change_mul`, `lattice_basis_change_trace`), and the weighted trace
   closure criterion `tr(W A B) = tr(W B A) ∀ B ↔ W A = A W` (`weightedClosure_comm_iff`).
4. **Normalization Precision-Loss Theorem:**
   Exact sufficiency of `k + α` raw digits for `k` quotient digits when the denominator has
   `p`-adic valuation `α` (`normalization_precision_sufficient`) together with sharp
   failure at `k + α - 1` digits (`normalization_precision_sharp`).
5. **Dual-Place Operational Boundary Witnesses:**
   - Simultaneous archimedean collapse vs. modular persistence (`dual_place_arch_vanish_mod_one`).
   - Quantum Hadamard basis-relativity control (`hadamard4_orthog`, `id4_zmod2_rank`,
     `hadamard4_zmod2_rank`): `H₄ H₄ᵀ = 4 I₄` over `ℤ`, yet `rank_{𝔽₂}(I₄) = 4` vs.
     `rank_{𝔽₂}(H₄) = 1`.
-/

open scoped BigOperators Matrix Kronecker

namespace Noetarium.Field.ATF.Core

/-! ## 1. Local Arithmetic Coefficient Ring `ℤ_(p)` and Dual-Place Evaluations -/

section LocalRing

/-- Predicate certifying that a rational number `q` is `p`-integral (`Nat.Coprime p q.den`). -/
def IsLocalAt (p : ℕ) (q : ℚ) : Prop :=
  Nat.Coprime p q.den

lemma isLocalAt_zero (p : ℕ) : IsLocalAt p 0 := by
  simp [IsLocalAt]

lemma isLocalAt_one (p : ℕ) : IsLocalAt p 1 := by
  simp [IsLocalAt]

lemma isLocalAt_neg (p : ℕ) {q : ℚ} (hq : IsLocalAt p q) : IsLocalAt p (-q) := by
  simpa [IsLocalAt] using hq

lemma isLocalAt_add (p : ℕ) {a b : ℚ} (ha : IsLocalAt p a) (hb : IsLocalAt p b) :
    IsLocalAt p (a + b) := by
  unfold IsLocalAt at *
  have hdvd : (a + b).den ∣ a.den * b.den := Rat.add_den_dvd a b
  exact (ha.mul_right hb).coprime_dvd_right hdvd

lemma isLocalAt_mul (p : ℕ) {a b : ℚ} (ha : IsLocalAt p a) (hb : IsLocalAt p b) :
    IsLocalAt p (a * b) := by
  unfold IsLocalAt at *
  have hdvd : (a * b).den ∣ a.den * b.den := Rat.mul_den_dvd a b
  exact (ha.mul_right hb).coprime_dvd_right hdvd

/-- The subring `ℤ_(p) ⊆ ℚ` of rational numbers whose reduced denominator is coprime to `p`. -/
def localRatSubring (p : ℕ) : Subring ℚ where
  carrier := { q : ℚ | IsLocalAt p q }
  zero_mem' := isLocalAt_zero p
  one_mem' := isLocalAt_one p
  add_mem' := isLocalAt_add p
  neg_mem' := isLocalAt_neg p
  mul_mem' := isLocalAt_mul p

/-- Archimedean real evaluation homomorphism `σ : ℤ_(p) →+* ℝ`. -/
noncomputable def archEval (p : ℕ) : localRatSubring p →+* ℝ :=
  (Rat.castHom ℝ).comp (localRatSubring p).subtype

/-- The archimedean evaluation `σ : ℤ_(p) →+* ℝ` is injective. -/
theorem archEval_injective (p : ℕ) : Function.Injective (archEval p) := by
  intro x y h
  apply Subtype.ext
  exact Rat.cast_injective (α := ℝ) h

/-- Reduction of a `p`-integral rational `q` modulo `p^k`, defined as `q.num * (q.den)⁻¹`. -/
def modEvalFun (p k : ℕ) (x : localRatSubring p) : ZMod (p ^ k) :=
  (x.1.num : ZMod (p ^ k)) * ((x.1.den : ZMod (p ^ k))⁻¹)

/-- Key algebraic lemma: for `q = n / d` with `d` coprime to `p`,
    `(d : ZMod (p^k)) * modEvalFun p k q = (n : ZMod (p^k))`. -/
lemma den_mul_modEvalFun (p k : ℕ) (x : localRatSubring p) :
    (x.1.den : ZMod (p ^ k)) * modEvalFun p k x = (x.1.num : ZMod (p ^ k)) := by
  unfold modEvalFun
  have hcop : Nat.Coprime x.1.den (p ^ k) := (x.2.pow_left k).symm
  have hu : IsUnit (x.1.den : ZMod (p ^ k)) := (ZMod.isUnit_iff_coprime x.1.den (p ^ k)).2 hcop
  calc
    (x.1.den : ZMod (p ^ k)) * ((x.1.num : ZMod (p ^ k)) * (x.1.den : ZMod (p ^ k))⁻¹)
        = (x.1.num : ZMod (p ^ k)) * ((x.1.den : ZMod (p ^ k)) * (x.1.den : ZMod (p ^ k))⁻¹) := by
          ring
    _ = (x.1.num : ZMod (p ^ k)) * 1 := by
          rw [ZMod.mul_inv_of_unit _ hu]
    _ = (x.1.num : ZMod (p ^ k)) := mul_one _

/-- Cross-multiplication characterization of `modEvalFun`: any presentation `x = a / b` with
    `b > 0` coprime to `p` gives the same residue in `ZMod (p^k)`. -/
theorem modEvalFun_eq_of_eq_div (p k : ℕ) (x : localRatSubring p) (a : ℤ) (b : ℕ)
    (hb_pos : 0 < b) (hb_cop : Nat.Coprime p b) (heq : x.1 = (a : ℚ) / (b : ℚ)) :
    modEvalFun p k x = (a : ZMod (p ^ k)) * ((b : ZMod (p ^ k))⁻¹) := by
  have hq : (x.1.num : ℚ) / (x.1.den : ℚ) = (a : ℚ) / (b : ℚ) := by
    rw [Rat.num_div_den x.1, heq]
  have hd_pos : (0 : ℚ) < (x.1.den : ℚ) := Nat.cast_pos.mpr x.1.pos
  have hb_qpos : (0 : ℚ) < (b : ℚ) := Nat.cast_pos.mpr hb_pos
  have hcross_q : (x.1.num : ℚ) * (b : ℚ) = (a : ℚ) * (x.1.den : ℚ) := by
    have h1 := (div_eq_div_iff (ne_of_gt hd_pos) (ne_of_gt hb_qpos)).mp hq
    exact h1
  have hcross_z : x.1.num * (b : ℤ) = a * (x.1.den : ℤ) := by
    exact_mod_cast hcross_q
  have hcross_m : (x.1.num : ZMod (p ^ k)) * (b : ZMod (p ^ k)) =
      (a : ZMod (p ^ k)) * (x.1.den : ZMod (p ^ k)) := by
    have h := congrArg (fun t : ℤ => (t : ZMod (p ^ k))) hcross_z
    simpa [Int.cast_mul, Int.cast_natCast] using h
  have hu_d : IsUnit (x.1.den : ZMod (p ^ k)) :=
    (ZMod.isUnit_iff_coprime x.1.den (p ^ k)).2 (x.2.pow_left k).symm
  have hu_b : IsUnit (b : ZMod (p ^ k)) :=
    (ZMod.isUnit_iff_coprime b (p ^ k)).2 (hb_cop.pow_left k).symm
  have hmul : (x.1.den : ZMod (p ^ k)) * (b : ZMod (p ^ k)) * modEvalFun p k x =
      (x.1.den : ZMod (p ^ k)) * (b : ZMod (p ^ k)) *
        ((a : ZMod (p ^ k)) * (b : ZMod (p ^ k))⁻¹) := by
    calc
      (x.1.den : ZMod (p ^ k)) * (b : ZMod (p ^ k)) * modEvalFun p k x
          = (b : ZMod (p ^ k)) * ((x.1.den : ZMod (p ^ k)) * modEvalFun p k x) := by ring
      _ = (b : ZMod (p ^ k)) * (x.1.num : ZMod (p ^ k)) := by rw [den_mul_modEvalFun]
      _ = (x.1.num : ZMod (p ^ k)) * (b : ZMod (p ^ k)) := mul_comm _ _
      _ = (a : ZMod (p ^ k)) * (x.1.den : ZMod (p ^ k)) := hcross_m
      _ = (x.1.den : ZMod (p ^ k)) * ((a : ZMod (p ^ k)) * 1) := by ring
      _ = (x.1.den : ZMod (p ^ k)) *
            ((a : ZMod (p ^ k)) * ((b : ZMod (p ^ k)) * (b : ZMod (p ^ k))⁻¹)) := by
            rw [ZMod.mul_inv_of_unit _ hu_b]
      _ = (x.1.den : ZMod (p ^ k)) * (b : ZMod (p ^ k)) *
            ((a : ZMod (p ^ k)) * (b : ZMod (p ^ k))⁻¹) := by ring
  exact (hu_d.mul hu_b).mul_left_cancel hmul

/-- Non-archimedean modular reduction homomorphism `ρ_{p,k} : ℤ_(p) →+* ZMod (p^k)`. -/
def modEval (p k : ℕ) : localRatSubring p →+* ZMod (p ^ k) where
  toFun := modEvalFun p k
  map_one' := by
    unfold modEvalFun
    simp
  map_zero' := by
    unfold modEvalFun
    simp
  map_add' := by
    intro x y
    have hcop_prod : Nat.Coprime p (x.1.den * y.1.den) := x.2.mul_right y.2
    have hpos_prod : 0 < x.1.den * y.1.den := Nat.mul_pos x.1.pos y.1.pos
    have hsum : (x + y).1 =
        ((x.1.num * (y.1.den : ℤ) + y.1.num * (x.1.den : ℤ) : ℤ) : ℚ) /
          ((x.1.den * y.1.den : ℕ) : ℚ) := by
      have hx : x.1 = (x.1.num : ℚ) / (x.1.den : ℚ) := (Rat.num_div_den x.1).symm
      have hy : y.1 = (y.1.num : ℚ) / (y.1.den : ℚ) := (Rat.num_div_den y.1).symm
      have hxd : (x.1.den : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr (ne_of_gt x.1.pos)
      have hyd : (y.1.den : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr (ne_of_gt y.1.pos)
      change x.1 + y.1 = _
      conv_lhs => rw [hx, hy]
      push_cast
      field_simp [hxd, hyd]
    rw [modEvalFun_eq_of_eq_div p k (x + y)
          (x.1.num * (y.1.den : ℤ) + y.1.num * (x.1.den : ℤ))
          (x.1.den * y.1.den) hpos_prod hcop_prod hsum]
    have hu_x : IsUnit (x.1.den : ZMod (p ^ k)) :=
      (ZMod.isUnit_iff_coprime x.1.den (p ^ k)).2 (x.2.pow_left k).symm
    have hu_y : IsUnit (y.1.den : ZMod (p ^ k)) :=
      (ZMod.isUnit_iff_coprime y.1.den (p ^ k)).2 (y.2.pow_left k).symm
    have hu_xy : IsUnit ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k)) := by
      simpa [Nat.cast_mul] using hu_x.mul hu_y
    apply hu_xy.mul_left_cancel
    have hL : ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k)) *
        (((x.1.num * (y.1.den : ℤ) + y.1.num * (x.1.den : ℤ) : ℤ) : ZMod (p ^ k)) *
          ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k))⁻¹) =
        (x.1.num : ZMod (p ^ k)) * (y.1.den : ZMod (p ^ k)) +
        (y.1.num : ZMod (p ^ k)) * (x.1.den : ZMod (p ^ k)) := by
      calc
        ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k)) *
          (((x.1.num * (y.1.den : ℤ) + y.1.num * (x.1.den : ℤ) : ℤ) : ZMod (p ^ k)) *
            ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k))⁻¹)
            = (((x.1.num * (y.1.den : ℤ) + y.1.num * (x.1.den : ℤ) : ℤ) : ZMod (p ^ k))) *
                (((x.1.den * y.1.den : ℕ) : ZMod (p ^ k)) *
                  ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k))⁻¹) := by ring
        _ = (((x.1.num * (y.1.den : ℤ) + y.1.num * (x.1.den : ℤ) : ℤ) : ZMod (p ^ k))) * 1 := by
              rw [ZMod.mul_inv_of_unit _ hu_xy]
        _ = (x.1.num : ZMod (p ^ k)) * (y.1.den : ZMod (p ^ k)) +
            (y.1.num : ZMod (p ^ k)) * (x.1.den : ZMod (p ^ k)) := by
              simp [Int.cast_add, Int.cast_mul, Int.cast_natCast]
    rw [hL]
    push_cast
    calc
      (x.1.num : ZMod (p ^ k)) * (y.1.den : ZMod (p ^ k)) +
        (y.1.num : ZMod (p ^ k)) * (x.1.den : ZMod (p ^ k))
          = ((x.1.den : ZMod (p ^ k)) * modEvalFun p k x) * (y.1.den : ZMod (p ^ k)) +
            ((y.1.den : ZMod (p ^ k)) * modEvalFun p k y) * (x.1.den : ZMod (p ^ k)) := by
              rw [den_mul_modEvalFun, den_mul_modEvalFun]
      _ = (x.1.den : ZMod (p ^ k)) * (y.1.den : ZMod (p ^ k)) *
            (modEvalFun p k x + modEvalFun p k y) := by ring
  map_mul' := by
    intro x y
    have hcop_prod : Nat.Coprime p (x.1.den * y.1.den) := x.2.mul_right y.2
    have hpos_prod : 0 < x.1.den * y.1.den := Nat.mul_pos x.1.pos y.1.pos
    have hprod : (x * y).1 =
        ((x.1.num * y.1.num : ℤ) : ℚ) / ((x.1.den * y.1.den : ℕ) : ℚ) := by
      have hx : x.1 = (x.1.num : ℚ) / (x.1.den : ℚ) := (Rat.num_div_den x.1).symm
      have hy : y.1 = (y.1.num : ℚ) / (y.1.den : ℚ) := (Rat.num_div_den y.1).symm
      change x.1 * y.1 = _
      conv_lhs => rw [hx, hy]
      push_cast
      ring
    rw [modEvalFun_eq_of_eq_div p k (x * y)
          (x.1.num * y.1.num) (x.1.den * y.1.den) hpos_prod hcop_prod hprod]
    have hu_x : IsUnit (x.1.den : ZMod (p ^ k)) :=
      (ZMod.isUnit_iff_coprime x.1.den (p ^ k)).2 (x.2.pow_left k).symm
    have hu_y : IsUnit (y.1.den : ZMod (p ^ k)) :=
      (ZMod.isUnit_iff_coprime y.1.den (p ^ k)).2 (y.2.pow_left k).symm
    have hu_xy : IsUnit ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k)) := by
      simpa [Nat.cast_mul] using hu_x.mul hu_y
    apply hu_xy.mul_left_cancel
    calc
      ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k)) *
        (((x.1.num * y.1.num : ℤ) : ZMod (p ^ k)) *
          ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k))⁻¹)
          = ((x.1.num * y.1.num : ℤ) : ZMod (p ^ k)) *
              (((x.1.den * y.1.den : ℕ) : ZMod (p ^ k)) *
                ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k))⁻¹) := by ring
      _ = ((x.1.num * y.1.num : ℤ) : ZMod (p ^ k)) * 1 := by
            rw [ZMod.mul_inv_of_unit _ hu_xy]
      _ = (x.1.num : ZMod (p ^ k)) * (y.1.num : ZMod (p ^ k)) := by
            simp [Int.cast_mul]
      _ = ((x.1.den : ZMod (p ^ k)) * modEvalFun p k x) *
            ((y.1.den : ZMod (p ^ k)) * modEvalFun p k y) := by
            rw [den_mul_modEvalFun, den_mul_modEvalFun]
      _ = ((x.1.den * y.1.den : ℕ) : ZMod (p ^ k)) *
            (modEvalFun p k x * modEvalFun p k y) := by
            push_cast
            ring

/-- Projective tower compatibility: reducing from precision `K` to `k ≤ K` commutes with `modEval`. -/
theorem modEval_tower_compat (p : ℕ) {k K : ℕ} (hk : k ≤ K) (x : localRatSubring p) :
    ZMod.castHom (pow_dvd_pow p hk) (ZMod (p ^ k)) (modEval p K x) = modEval p k x := by
  have hu_k : IsUnit (x.1.den : ZMod (p ^ k)) :=
    (ZMod.isUnit_iff_coprime x.1.den (p ^ k)).2 (x.2.pow_left k).symm
  apply hu_k.mul_left_cancel
  have hK := congrArg (ZMod.castHom (pow_dvd_pow p hk) (ZMod (p ^ k))) (den_mul_modEvalFun p K x)
  simp only [map_mul, map_natCast, map_intCast] at hK
  change (x.1.den : ZMod (p ^ k)) *
      ZMod.castHom (pow_dvd_pow p hk) (ZMod (p ^ k)) (modEvalFun p K x) =
      (x.1.den : ZMod (p ^ k)) * modEvalFun p k x
  rw [hK, den_mul_modEvalFun]

end LocalRing

/-! ## 2. Finite Transport, Lattice Basis Invariance, and Weighted Trace Closure -/

section TransportAndLattices

/-- Entrywise application of a ring homomorphism commutes with serial composition (matrix multiplication). -/
theorem transport_serial {R S : Type*} [CommRing R] [CommRing S] (φ : R →+* S)
    {l m n : Type*} [Fintype m] (B : Matrix l m R) (A : Matrix m n R) :
    (B * A).map φ = B.map φ * A.map φ := by
  ext i j
  simp [Matrix.mul_apply, map_sum, map_mul]

/-- Entrywise application of a ring homomorphism commutes with parallel composition (Kronecker product). -/
theorem transport_parallel {R S : Type*} [CommRing R] [CommRing S] (φ : R →+* S)
    {l₁ m₁ l₂ m₂ : Type*} (A : Matrix l₁ m₁ R) (B : Matrix l₂ m₂ R) :
    (A ⊗ₖ B).map φ = A.map φ ⊗ₖ B.map φ := by
  ext ⟨i₁, i₂⟩ ⟨j₁, j₂⟩
  simp [Matrix.kroneckerMap_apply, map_mul]

/-- Lattice basis change preserves serial contraction of boundary tables (Prop 1.4). -/
theorem lattice_basis_change_mul {R : Type*} [CommRing R] {a b c : Type*}
    [Fintype a] [Fintype b] [Fintype c] [DecidableEq a] [DecidableEq b] [DecidableEq c]
    (Sa : Matrix a a R) (Sb SbInv : Matrix b b R) (ScInv : Matrix c c R)
    (hSb : Sb * SbInv = 1)
    (A : Matrix b a R) (B : Matrix c b R) :
    (ScInv * B * Sb) * (SbInv * A * Sa) = ScInv * (B * A) * Sa := by
  calc
    (ScInv * B * Sb) * (SbInv * A * Sa)
        = ScInv * B * (Sb * SbInv) * A * Sa := by simp only [Matrix.mul_assoc]
    _ = ScInv * B * (1 : Matrix b b R) * A * Sa := by rw [hSb]
    _ = ScInv * (B * A) * Sa := by
          rw [Matrix.mul_one]
          simp only [Matrix.mul_assoc]

/-- Lattice basis change preserves closed-loop trace readings (Prop 1.4). -/
theorem lattice_basis_change_trace {R : Type*} [CommRing R] {a : Type*}
    [Fintype a] [DecidableEq a]
    (S SInv : Matrix a a R) (hS : S * SInv = 1) (A : Matrix a a R) :
    (SInv * A * S).trace = A.trace := by
  calc
    (SInv * A * S).trace = (S * (SInv * A)).trace := by
      rw [Matrix.trace_mul_comm (SInv * A) S]
    _ = ((S * SInv) * A).trace := by rw [Matrix.mul_assoc]
    _ = (1 * A).trace := by rw [hS]
    _ = A.trace := by rw [Matrix.one_mul]

/-- Weighted Closure Identity (Prop 1.A.1): For any diagonal boundary measure `W = diag(w)`
    and square operator `A` over any commutative ring `R`,
    `tr(W A B) = tr(W B A)` for all square matrices `B` if and only if `W A = A W`. -/
theorem weightedClosure_comm_iff {R : Type*} [CommRing R] {n : Type*}
    [Fintype n] [DecidableEq n] (w : n → R) (A : Matrix n n R) :
    (∀ B : Matrix n n R,
      (Matrix.diagonal w * A * B).trace = (Matrix.diagonal w * B * A).trace) ↔
      Matrix.diagonal w * A = A * Matrix.diagonal w := by
  constructor
  · intro h
    ext i j
    let E : Matrix n n R := Matrix.of (fun r c => if r = j ∧ c = i then (1 : R) else 0)
    have hB := h E
    have hL : (Matrix.diagonal w * A * E).trace = (Matrix.diagonal w * A) i j := by
      simp only [Matrix.trace, Matrix.diag_apply]
      rw [Finset.sum_eq_single i]
      · simp only [Matrix.mul_apply, E, Matrix.of_apply]
        rw [Finset.sum_eq_single j]
        · simp
        · intro k _ hk; simp [hk]
        · intro hi; exact absurd (Finset.mem_univ j) hi
      · intro k _ hk
        simp only [Matrix.mul_apply, E, Matrix.of_apply]
        refine Finset.sum_eq_zero (fun l _ => ?_)
        simp [hk]
      · intro hi; exact absurd (Finset.mem_univ i) hi
    have hR : (Matrix.diagonal w * E * A).trace = (A * Matrix.diagonal w) i j := by
      rw [Matrix.trace_mul_comm (Matrix.diagonal w * E) A]
      rw [← Matrix.mul_assoc]
      simp only [Matrix.trace, Matrix.diag_apply]
      rw [Finset.sum_eq_single i]
      · simp only [Matrix.mul_apply, E, Matrix.of_apply]
        rw [Finset.sum_eq_single j]
        · simp
        · intro k _ hk; simp [hk]
        · intro hi; exact absurd (Finset.mem_univ j) hi
      · intro k _ hk
        simp only [Matrix.mul_apply, E, Matrix.of_apply]
        refine Finset.sum_eq_zero (fun l _ => ?_)
        simp [hk]
      · intro hi; exact absurd (Finset.mem_univ i) hi
    rw [hL, hR] at hB
    exact hB
  · intro hcomm B
    calc
      (Matrix.diagonal w * A * B).trace
          = (A * Matrix.diagonal w * B).trace := by rw [hcomm]
      _ = (A * (Matrix.diagonal w * B)).trace := by rw [Matrix.mul_assoc]
      _ = (Matrix.diagonal w * B * A).trace := by rw [Matrix.trace_mul_comm]

end TransportAndLattices

/-! ## 3. Normalization Precision-Loss Theorem (Prop 1.5 & 1.A.3) -/

section NormalizationPrecision

/-- Exact Sufficiency of `k + α` Raw Digits (Prop 1.5):
    Suppose `Z₁ = p^α * u₁` and `Z₂ = p^α * u₂` have valuation `α` (`p ∤ u₁, u₂`),
    the numerators are divisible by `p^α` (`A₁ = p^α * n₁`, `A₂ = p^α * n₂`), and both raw pairs
    agree modulo `p^(k + α)`. Then the exact normalized quotients `n₁/u₁` and `n₂/u₂`
    agree modulo `p^k` in `ZMod (p^k)`. -/
theorem normalization_precision_sufficient (p k α : ℕ) (hp : p ≠ 0)
    (n₁ n₂ u₁ u₂ : ℤ)
    (hu₁ : Nat.Coprime p u₁.natAbs) (hu₂ : Nat.Coprime p u₂.natAbs)
    (hA : ((p : ℤ) ^ (k + α)) ∣ ((p : ℤ) ^ α * n₁ - (p : ℤ) ^ α * n₂))
    (hZ : ((p : ℤ) ^ (k + α)) ∣ ((p : ℤ) ^ α * u₁ - (p : ℤ) ^ α * u₂)) :
    (n₁ : ZMod (p ^ k)) * ((u₁ : ZMod (p ^ k))⁻¹) =
      (n₂ : ZMod (p ^ k)) * ((u₂ : ZMod (p ^ k))⁻¹) := by
  have hpα_ne : (p : ℤ) ^ α ≠ 0 := pow_ne_zero α (Int.natCast_ne_zero.mpr hp)
  have hA' : ((p : ℤ) ^ k) ∣ (n₁ - n₂) := by
    rcases hA with ⟨c, hc⟩
    refine ⟨c, ?_⟩
    have hc' : (p : ℤ) ^ α * (n₁ - n₂) = (p : ℤ) ^ α * ((p : ℤ) ^ k * c) := by
      calc
        (p : ℤ) ^ α * (n₁ - n₂) = (p : ℤ) ^ α * n₁ - (p : ℤ) ^ α * n₂ := by ring
        _ = (p : ℤ) ^ (k + α) * c := hc
        _ = (p : ℤ) ^ α * ((p : ℤ) ^ k * c) := by rw [pow_add]; ring
    exact mul_left_cancel₀ hpα_ne hc'
  have hZ' : ((p : ℤ) ^ k) ∣ (u₁ - u₂) := by
    rcases hZ with ⟨c, hc⟩
    refine ⟨c, ?_⟩
    have hc' : (p : ℤ) ^ α * (u₁ - u₂) = (p : ℤ) ^ α * ((p : ℤ) ^ k * c) := by
      calc
        (p : ℤ) ^ α * (u₁ - u₂) = (p : ℤ) ^ α * u₁ - (p : ℤ) ^ α * u₂ := by ring
        _ = (p : ℤ) ^ (k + α) * c := hc
        _ = (p : ℤ) ^ α * ((p : ℤ) ^ k * c) := by rw [pow_add]; ring
    exact mul_left_cancel₀ hpα_ne hc'
  have hn_eq : (n₁ : ZMod (p ^ k)) = (n₂ : ZMod (p ^ k)) := by
    rw [← sub_eq_zero, ← Int.cast_sub]
    exact (ZMod.intCast_zmod_eq_zero_iff_dvd (n₁ - n₂) (p ^ k)).2 (by simpa using hA')
  have hu_eq : (u₁ : ZMod (p ^ k)) = (u₂ : ZMod (p ^ k)) := by
    rw [← sub_eq_zero, ← Int.cast_sub]
    exact (ZMod.intCast_zmod_eq_zero_iff_dvd (u₁ - u₂) (p ^ k)).2 (by simpa using hZ')
  -- Avoid unused-hypothesis warning by confirming both denominators are units in `ZMod (p^k)`
  have _hu₁_cop : Nat.Coprime (p ^ k) u₁.natAbs := hu₁.pow_left k
  have _hu₂_cop : Nat.Coprime (p ^ k) u₂.natAbs := hu₂.pow_left k
  rw [hn_eq, hu_eq]

/-- Sharpness of the `k + α` Budget (Prop 1.5 Converse):
    For every `p ≥ 2`, `α ≥ 0`, `k ≥ 1`, there exist raw numerators `A₁ = 0`, `A₂ = p^(k+α-1)`
    with common denominator `Z = p^α` whose raw readings agree modulo `p^(k+α-1)` while their
    exact normalized quotients `0` and `p^(k-1)` disagree modulo `p^k`. -/
theorem normalization_precision_sharp (p k α : ℕ) (hp : 2 ≤ p) (hk : 1 ≤ k) :
    let A₁ : ℤ := 0
    let A₂ : ℤ := (p : ℤ) ^ (k - 1 + α)
    let Z : ℤ := (p : ℤ) ^ α
    ((p : ℤ) ^ (k - 1 + α)) ∣ (A₂ - A₁) ∧
      Z ∣ A₁ ∧ Z ∣ A₂ ∧
      ¬ (((p : ℤ) ^ k) ∣ ((A₂ / Z) - (A₁ / Z))) := by
  intro A₁ A₂ Z
  have hp_pos : (0 : ℤ) < (p : ℤ) := by omega
  have hZ_ne : Z ≠ 0 := pow_ne_zero α (ne_of_gt hp_pos)
  refine ⟨by simp [A₁, A₂], dvd_zero Z, ?_, ?_⟩
  · refine ⟨(p : ℤ) ^ (k - 1), ?_⟩
    simp only [A₂, Z]
    rw [pow_add]
    ring
  · have hq1 : A₁ / Z = 0 := Int.zero_ediv Z
    have hq2 : A₂ / Z = (p : ℤ) ^ (k - 1) := by
      have hmul : A₂ = Z * (p : ℤ) ^ (k - 1) := by
        simp only [A₂, Z]
        rw [pow_add]
        ring
      rw [hmul, Int.mul_ediv_cancel_left _ hZ_ne]
    rw [hq1, hq2, sub_zero]
    intro hdvd
    have hle : (p : ℤ) ^ k ≤ (p : ℤ) ^ (k - 1) :=
      Int.le_of_dvd (pow_pos hp_pos (k - 1)) hdvd
    have hlt : (p : ℤ) ^ (k - 1) < (p : ℤ) ^ k := by
      have h1 : k - 1 < k := by omega
      exact pow_lt_pow_right₀ (by omega : (1 : ℤ) < p) h1
    omega

end NormalizationPrecision

/-! ## 4. Dual-Place Operational Boundary Witnesses -/

section OperationalBoundaries

/-- Simultaneous Archimedean Collapse and Non-Archimedean Persistence:
    For every `p ≥ 2` and `k ≥ 1`, `x = 1 / (1 + p^k)` belongs to `ℤ_(p)`, satisfies
    `ρ_{p,k}(x) = 1` in `ZMod (p^k)`, yet `0 < σ(x) < 1 / p^k` in `ℝ`. -/
theorem dual_place_arch_vanish_mod_one (p k : ℕ) (hp : 2 ≤ p) (hk : 1 ≤ k) :
    ∃ x : localRatSubring p,
      modEval p k x = 1 ∧ 0 < archEval p x ∧ archEval p x < ((p : ℝ) ^ k)⁻¹ := by
  let b : ℕ := 1 + p ^ k
  have hb_pos : 0 < b := by positivity
  have hpk_ge2 : 2 ≤ p ^ k := by
    calc 2 ≤ p := hp
    _ = p ^ 1 := (pow_one p).symm
    _ ≤ p ^ k := Nat.pow_le_pow_right (by omega) hk
  have hb_cop : Nat.Coprime p b := by
    have hd : p ∣ p ^ k := dvd_pow_self p (by omega)
    rcases hd with ⟨m, hm⟩
    rw [Nat.coprime_iff_gcd_eq_one]
    have hgcd : Nat.gcd p (1 + p * m) = Nat.gcd p 1 := by
      rw [Nat.add_comm, Nat.gcd_mul_left_add_right]
    simp [b, hm, hgcd]
  have hq_loc : IsLocalAt p ((1 : ℚ) / (b : ℚ)) := by
    unfold IsLocalAt
    rw [one_div, Rat.inv_natCast_den b]
    have hne : b ≠ 0 := ne_of_gt hb_pos
    simpa [hne] using hb_cop
  refine ⟨⟨(1 : ℚ) / (b : ℚ), hq_loc⟩, ?_, ?_, ?_⟩
  · change modEvalFun p k ⟨(1 : ℚ) / (b : ℚ), hq_loc⟩ = 1
    rw [modEvalFun_eq_of_eq_div p k ⟨(1 : ℚ) / (b : ℚ), hq_loc⟩ 1 b hb_pos hb_cop rfl]
    have hb_mod : (b : ZMod (p ^ k)) = 1 := by
      simp [b]
    rw [hb_mod]
    simp
  · change (0 : ℝ) < (((1 : ℚ) / (b : ℚ) : ℚ) : ℝ)
    push_cast
    positivity
  · change (((1 : ℚ) / (b : ℚ) : ℚ) : ℝ) < ((p : ℝ) ^ k)⁻¹
    push_cast
    rw [one_div]
    have hpk_pos : (0 : ℝ) < (p : ℝ) ^ k := by positivity
    have hlt : (p : ℝ) ^ k < (b : ℝ) := by
      have : p ^ k < b := by omega
      exact_mod_cast this
    exact inv_strictAnti₀ hpk_pos hlt

/-- The 4×4 Walsh–Hadamard matrix over `ℤ`. -/
def hadamard4Int : Matrix (Fin 4) (Fin 4) ℤ :=
  !![1, 1, 1, 1;
     1, -1, 1, -1;
     1, 1, -1, -1;
     1, -1, -1, 1]

/-- The 4×4 Walsh–Hadamard matrix over `ZMod 2` (entrywise mod-2 reduction of `hadamard4Int`). -/
def hadamard4Mod2 : Matrix (Fin 4) (Fin 4) (ZMod 2) :=
  hadamard4Int.map (Int.castRingHom (ZMod 2))

/-- Orthogonality of `hadamard4Int`: `H₄ H₄ᵀ = 4 I₄` over `ℤ`, certifying that `H₄ / 2` is
    a local real unitary / orthogonal matrix (Section 4.3 Quantum Control Experiment). -/
theorem hadamard4_orthog : hadamard4Int * hadamard4Intᵀ = (4 : ℤ) • (1 : Matrix (Fin 4) (Fin 4) ℤ) := by
  ext i j
  fin_cases i <;> fin_cases j <;> decide

/-- Over `𝔽₂`, the primitive identity amplitude `I₄` has full binary rank `4`. -/
theorem id4_zmod2_rank : Matrix.rank (1 : Matrix (Fin 4) (Fin 4) (ZMod 2)) = 4 := by
  rw [Matrix.rank_one]
  simp

/-- Over `𝔽₂`, every entry of `H₄` reduces to `1`, so `H₄ = v vᵀ` is an outer product of rank `1`.
    Thus two locally unitarily equivalent maximally entangled states (`I₄/2` and `H₄/4`) exhibit
    primitive binary ranks `4` and `1` respectively (Quantum Basis-Relativity Control). -/
theorem hadamard4_zmod2_rank : Matrix.rank hadamard4Mod2 = 1 := by
  let v : Fin 4 → ZMod 2 := fun _ => 1
  have hH : hadamard4Mod2 = Matrix.vecMulVec v v := by
    ext i j
    fin_cases i <;> fin_cases j <;> decide
  rw [hH]
  have hle : Matrix.rank (Matrix.vecMulVec v v) ≤ 1 := by
    have h1 := Matrix.rank_vecMulVec_le v v
    exact h1
  have hpos : 0 < Matrix.rank (Matrix.vecMulVec v v) := by
    rw [Matrix.rank]
    rw [Module.finrank_pos_iff_exists_ne_zero]
    let e0 : Fin 4 → ZMod 2 := Pi.single 0 1
    refine ⟨⟨Matrix.mulVecLin (Matrix.vecMulVec v v) e0, ⟨e0, rfl⟩⟩, ?_⟩
    intro h0
    have hval : (Matrix.mulVecLin (Matrix.vecMulVec v v) e0) 0 = 0 := by
      have h1 := congrFun (congrArg Subtype.val h0) 0
      exact h1
    have hcomp : (Matrix.mulVecLin (Matrix.vecMulVec v v) e0) 0 = 1 := by
      simp [Matrix.mulVec, dotProduct, Matrix.vecMulVec, v, e0]
    rw [hcomp] at hval
    exact one_ne_zero hval
  omega

end OperationalBoundaries

end Noetarium.Field.ATF.Core

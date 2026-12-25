/-
  Noetarium.Philosophy.AestheticJudgment
  ====================================================================
  Standalone Pure-Init Lean 4.36.0 Mechanization for Reflective Aesthetic
  Judgment, Non-Scalar Plural Evaluation, Exact Discrete Helmholtz-Hodge
  Decomposition on Pairwise Preference Tournaments (K_3 and K_4), the
  Condorcet Aesthetic Intransitivity Theorem, Cross-Judge Orthogonal
  Alignment Decomposition, Three-Step Aesthetic Quotient Tower &
  Discriminative Inversion, Bench-Capon Value-Based Argumentation, and
  Four-Language Rosetta Aesthetic Expressivity Bounds.

  Zero Mathlib dependencies, zero custom axioms, zero `sorry`.
  32 numbered core theorems (A01–A32).
  ADR 0283 | Noetarium: The Science and Humanity Infrastructure
-/

set_option autoImplicit false
set_option relaxedAutoImplicit false

namespace Noetarium.Philosophy.AestheticJudgment

/-! ## Block I: Non-Scalar Plural Aesthetic Spaces & Pareto Partial Orders (A01–A06) -/

structure Reg3 where
  r1 : Int
  r2 : Int
  r3 : Int
deriving DecidableEq, Repr

def paretoDom (a b : Reg3) : Prop :=
  a.r1 ≥ b.r1 ∧ a.r2 ≥ b.r2 ∧ a.r3 ≥ b.r3 ∧
  (a.r1 > b.r1 ∨ a.r2 > b.r2 ∨ a.r3 > b.r3)

theorem A01_pareto_irreflexive (a : Reg3) : ¬ paretoDom a a := by
  intro h; rcases h with ⟨_, _, _, hlt⟩; rcases hlt with h1 | h2 | h3 <;> omega

theorem A02_pareto_asymmetric (a b : Reg3) (hab : paretoDom a b) : ¬ paretoDom b a := by
  intro hba
  rcases hab with ⟨h1, h2, h3, hs⟩
  rcases hba with ⟨g1, g2, g3, _⟩
  rcases hs with s1 | s2 | s3 <;> omega

theorem A03_pareto_transitive (a b c : Reg3) (hab : paretoDom a b) (hbc : paretoDom b c) :
    paretoDom a c := by
  rcases hab with ⟨a1, a2, a3, as⟩
  rcases hbc with ⟨b1, b2, b3, _⟩
  refine ⟨by omega, by omega, by omega, ?_⟩
  rcases as with s1 | s2 | s3
  · left; omega
  · right; left; omega
  · right; right; omega

def workBach     : Reg3 := ⟨9, 5, 7⟩
def workColtrane : Reg3 := ⟨7, 9, 8⟩

theorem A04_plural_incomparability_witness :
    ¬ paretoDom workBach workColtrane ∧ ¬ paretoDom workColtrane workBach := by
  simp only [paretoDom, workBach, workColtrane]; omega

/-- No scalar functional f : Reg3 -> Int can simultaneously preserve strict dominance and keep incomparable works distinct
    in order (strictly reflecting incomparability fails because Int is totally ordered). -/
theorem A05_no_order_embedding_into_total_scalar_order :
    ¬ ∃ f : Reg3 → Int,
      (∀ x y, paretoDom x y ↔ f x > f y) := by
  intro ⟨f, hf⟩
  have h1 : ¬ f workBach > f workColtrane := fun h => A04_plural_incomparability_witness.1 ((hf _ _).mpr h)
  have h2 : ¬ f workColtrane > f workBach := fun h => A04_plural_incomparability_witness.2 ((hf _ _).mpr h)
  -- Then f workBach = f workColtrane; lift workBach strictly on r1 while staying incomparable with workColtrane:
  let workBachPlus : Reg3 := ⟨10, 5, 7⟩
  have hdom : paretoDom workBachPlus workBach := by simp only [paretoDom, workBachPlus, workBach]; omega
  have hgt : f workBachPlus > f workBach := (hf _ _).mp hdom
  have hgt2 : f workBachPlus > f workColtrane := by omega
  have hdom2 : paretoDom workBachPlus workColtrane := (hf _ _).mpr hgt2
  simp only [paretoDom, workBachPlus, workColtrane] at hdom2
  omega

theorem A06_finite_triple_has_pareto_undominated (a b c : Reg3) :
    (¬ paretoDom b a ∧ ¬ paretoDom c a) ∨
    (¬ paretoDom a b ∧ ¬ paretoDom c b) ∨
    (¬ paretoDom a c ∧ ¬ paretoDom b c) := by
  by_cases hba : paretoDom b a
  · by_cases hcb : paretoDom c b
    · right; right
      have hca : paretoDom c a := A03_pareto_transitive c b a hcb hba
      exact ⟨A02_pareto_asymmetric c a hca, A02_pareto_asymmetric c b hcb⟩
    · right; left
      exact ⟨A02_pareto_asymmetric b a hba, hcb⟩
  · by_cases hca : paretoDom c a
    · by_cases hbc : paretoDom b c
      · have hba' : paretoDom b a := A03_pareto_transitive b c a hbc hca
        exact False.elim (hba hba')
      · right; right
        exact ⟨A02_pareto_asymmetric c a hca, hbc⟩
    · left; exact ⟨hba, hca⟩

/-! ## Block II: Exact Discrete Helmholtz-Hodge Decomposition on K_3 and K_4 (A07–A16) -/

/-- Skew-symmetric pairwise aesthetic judgment matrix on 3 works: upper-triangular entries (y01, y02, y12). -/
structure Skew3 where
  y01 : Int
  y02 : Int
  y12 : Int
deriving DecidableEq, Repr

def addS3 (a b : Skew3) : Skew3 := ⟨a.y01 + b.y01, a.y02 + b.y02, a.y12 + b.y12⟩
def scaleS3 (k : Int) (a : Skew3) : Skew3 := ⟨k * a.y01, k * a.y02, k * a.y12⟩
def innerS3 (a b : Skew3) : Int := a.y01 * b.y01 + a.y02 * b.y02 + a.y12 * b.y12
def normSqS3 (a : Skew3) : Int := innerS3 a a

/-- Scaled Hodge gradient 3 * grad(s) on K_3, where 3*s = (y01 + y02, -y01 + y12, -y02 - y12). -/
def grad3Scaled (y : Skew3) : Skew3 :=
  let s0 := y.y01 + y.y02
  let s1 := -y.y01 + y.y12
  let s2 := -y.y02 - y.y12
  ⟨s0 - s1, s0 - s2, s1 - s2⟩

/-- Scaled Hodge harmonic curl 3 * H = 3 * Y - 3 * grad(s) on K_3 (equals (w, -w, w) with w = y01 - y02 + y12). -/
def harm3Scaled (y : Skew3) : Skew3 :=
  let w := y.y01 - y.y02 + y.y12
  ⟨w, -w, w⟩

theorem A07_hodge_K3_exact_decomposition (y : Skew3) :
    addS3 (grad3Scaled y) (harm3Scaled y) = scaleS3 3 y := by
  rcases y with ⟨a, b, c⟩
  simp only [addS3, grad3Scaled, harm3Scaled, scaleS3, Skew3.mk.injEq]
  omega

theorem A08_hodge_K3_exact_orthogonality (y : Skew3) :
    innerS3 (grad3Scaled y) (harm3Scaled y) = 0 := by
  rcases y with ⟨a, b, c⟩
  simp only [innerS3, grad3Scaled, harm3Scaled]
  have h1 : (a + b - (-a + c)) * (a - b + c) + (a + b - (-b - c)) * -(a - b + c) + (-a + c - (-b - c)) * (a - b + c) =
            ((a + b - (-a + c)) - (a + b - (-b - c)) + (-a + c - (-b - c))) * (a - b + c) := by
    rw [Int.mul_neg, ← Int.sub_eq_add_neg, ← Int.sub_mul, ← Int.add_mul]
  rw [h1]
  have h0 : (a + b - (-a + c)) - (a + b - (-b - c)) + (-a + c - (-b - c)) = 0 := by omega
  rw [h0, Int.zero_mul]

theorem A09_hodge_K3_pythagorean_energy (y : Skew3) :
    9 * normSqS3 y = normSqS3 (grad3Scaled y) + normSqS3 (harm3Scaled y) := by
  have hdec := A07_hodge_K3_exact_decomposition y
  have horth := A08_hodge_K3_exact_orthogonality y
  -- Expand directly via inner product bilinearity:
  rcases y with ⟨a, b, c⟩
  have h_bilin : ∀ u v : Skew3, normSqS3 (addS3 u v) = normSqS3 u + 2 * innerS3 u v + normSqS3 v := by
    intro ⟨u1, u2, u3⟩ ⟨v1, v2, v3⟩
    simp only [normSqS3, innerS3, addS3]
    have e1 : (u1 + v1) * (u1 + v1) = u1 * u1 + 2 * (u1 * v1) + v1 * v1 := by
      rw [Int.add_mul, Int.mul_add, Int.mul_add, Int.mul_comm v1 u1]; omega
    have e2 : (u2 + v2) * (u2 + v2) = u2 * u2 + 2 * (u2 * v2) + v2 * v2 := by
      rw [Int.add_mul, Int.mul_add, Int.mul_add, Int.mul_comm v2 u2]; omega
    have e3 : (u3 + v3) * (u3 + v3) = u3 * u3 + 2 * (u3 * v3) + v3 * v3 := by
      rw [Int.add_mul, Int.mul_add, Int.mul_add, Int.mul_comm v3 u3]; omega
    rw [e1, e2, e3]; omega
  have h_sc : normSqS3 (scaleS3 3 ⟨a, b, c⟩) = 9 * normSqS3 ⟨a, b, c⟩ := by
    simp only [normSqS3, innerS3, scaleS3]
    have e1 : (3 * a) * (3 * a) = 9 * (a * a) := by
      rw [Int.mul_assoc, Int.mul_left_comm a 3 a, ← Int.mul_assoc]; rfl
    have e2 : (3 * b) * (3 * b) = 9 * (b * b) := by
      rw [Int.mul_assoc, Int.mul_left_comm b 3 b, ← Int.mul_assoc]; rfl
    have e3 : (3 * c) * (3 * c) = 9 * (c * c) := by
      rw [Int.mul_assoc, Int.mul_left_comm c 3 c, ← Int.mul_assoc]; rfl
    rw [e1, e2, e3]; omega
  rw [← h_sc, ← hdec, h_bilin, horth]; omega

/-- Skew-symmetric pairwise aesthetic judgment matrix on 4 works: upper-triangular entries (y01, y02, y03, y12, y13, y23). -/
structure Skew4 where
  y01 : Int
  y02 : Int
  y03 : Int
  y12 : Int
  y13 : Int
  y23 : Int
deriving DecidableEq, Repr

def addS4 (a b : Skew4) : Skew4 :=
  ⟨a.y01 + b.y01, a.y02 + b.y02, a.y03 + b.y03, a.y12 + b.y12, a.y13 + b.y13, a.y23 + b.y23⟩

def scaleS4 (k : Int) (a : Skew4) : Skew4 :=
  ⟨k * a.y01, k * a.y02, k * a.y03, k * a.y12, k * a.y13, k * a.y23⟩

def innerS4 (a b : Skew4) : Int :=
  a.y01 * b.y01 + a.y02 * b.y02 + a.y03 * b.y03 + a.y12 * b.y12 + a.y13 * b.y13 + a.y23 * b.y23

def normSqS4 (a : Skew4) : Int := innerS4 a a

def grad4Scaled (y : Skew4) : Skew4 :=
  let s0 := y.y01 + y.y02 + y.y03
  let s1 := -y.y01 + y.y12 + y.y13
  let s2 := -y.y02 - y.y12 + y.y23
  let s3 := -y.y03 - y.y13 - y.y23
  ⟨s0 - s1, s0 - s2, s0 - s3, s1 - s2, s1 - s3, s2 - s3⟩

def harm4Scaled (y : Skew4) : Skew4 :=
  let g := grad4Scaled y
  ⟨4 * y.y01 - g.y01, 4 * y.y02 - g.y02, 4 * y.y03 - g.y03,
   4 * y.y12 - g.y12, 4 * y.y13 - g.y13, 4 * y.y23 - g.y23⟩

theorem A10_hodge_K4_exact_decomposition (y : Skew4) :
    addS4 (grad4Scaled y) (harm4Scaled y) = scaleS4 4 y := by
  rcases y with ⟨a, b, c, d, e, f⟩
  simp only [addS4, grad4Scaled, harm4Scaled, scaleS4, Skew4.mk.injEq]
  omega

/-- Helper: any gradient flow grad(u) is strictly orthogonal to any divergence-free flow H on K_4! -/
private theorem grad_orth_divfree_K4 (u0 u1 u2 u3 : Int) (h : Skew4)
    (hd0 : h.y01 + h.y02 + h.y03 = 0)
    (hd1 : -h.y01 + h.y12 + h.y13 = 0)
    (hd2 : -h.y02 - h.y12 + h.y23 = 0)
    (hd3 : -h.y03 - h.y13 - h.y23 = 0) :
    innerS4 ⟨u0 - u1, u0 - u2, u0 - u3, u1 - u2, u1 - u3, u2 - u3⟩ h = 0 := by
  rcases h with ⟨h01, h02, h03, h12, h13, h23⟩
  simp only [innerS4]
  have e1 : (u0 - u1) * h01 = u0 * h01 - u1 * h01 := Int.sub_mul u0 u1 h01
  have e2 : (u0 - u2) * h02 = u0 * h02 - u2 * h02 := Int.sub_mul u0 u2 h02
  have e3 : (u0 - u3) * h03 = u0 * h03 - u3 * h03 := Int.sub_mul u0 u3 h03
  have e4 : (u1 - u2) * h12 = u1 * h12 - u2 * h12 := Int.sub_mul u1 u2 h12
  have e5 : (u1 - u3) * h13 = u1 * h13 - u3 * h13 := Int.sub_mul u1 u3 h13
  have e6 : (u2 - u3) * h23 = u2 * h23 - u3 * h23 := Int.sub_mul u2 u3 h23
  rw [e1, e2, e3, e4, e5, e6]
  have g0 : u0 * (h01 + h02 + h03) = u0 * h01 + u0 * h02 + u0 * h03 := by rw [Int.mul_add, Int.mul_add]
  have g1 : u1 * (-h01 + h12 + h13) = -(u1 * h01) + u1 * h12 + u1 * h13 := by
    rw [Int.mul_add, Int.mul_add, Int.mul_neg]
  have g2 : u2 * (-h02 - h12 + h23) = -(u2 * h02) - u2 * h12 + u2 * h23 := by
    rw [Int.mul_add, Int.mul_sub, Int.mul_neg]
  have g3 : u3 * (-h03 - h13 - h23) = -(u3 * h03) - u3 * h13 - u3 * h23 := by
    rw [Int.mul_sub, Int.mul_sub, Int.mul_neg]
  rw [hd0, Int.mul_zero] at g0
  rw [hd1, Int.mul_zero] at g1
  rw [hd2, Int.mul_zero] at g2
  rw [hd3, Int.mul_zero] at g3
  omega

theorem A11_hodge_K4_exact_orthogonality (y : Skew4) :
    innerS4 (grad4Scaled y) (harm4Scaled y) = 0 := by
  let s0 := y.y01 + y.y02 + y.y03
  let s1 := -y.y01 + y.y12 + y.y13
  let s2 := -y.y02 - y.y12 + y.y23
  let s3 := -y.y03 - y.y13 - y.y23
  exact grad_orth_divfree_K4 s0 s1 s2 s3 (harm4Scaled y)
    (by simp [harm4Scaled, grad4Scaled]; omega)
    (by simp [harm4Scaled, grad4Scaled]; omega)
    (by simp [harm4Scaled, grad4Scaled]; omega)
    (by simp [harm4Scaled, grad4Scaled]; omega)

theorem A12_hodge_K4_pythagorean_energy (y : Skew4) :
    16 * normSqS4 y = normSqS4 (grad4Scaled y) + normSqS4 (harm4Scaled y) := by
  have hdec := A10_hodge_K4_exact_decomposition y
  have horth := A11_hodge_K4_exact_orthogonality y
  have h_bilin : ∀ u v : Skew4, normSqS4 (addS4 u v) = normSqS4 u + 2 * innerS4 u v + normSqS4 v := by
    intro ⟨u1, u2, u3, u4, u5, u6⟩ ⟨v1, v2, v3, v4, v5, v6⟩
    simp only [normSqS4, innerS4, addS4]
    have sq : ∀ p q : Int, (p + q) * (p + q) = p * p + 2 * (p * q) + q * q := by
      intro p q; rw [Int.add_mul, Int.mul_add, Int.mul_add, Int.mul_comm q p]; omega
    rw [sq u1 v1, sq u2 v2, sq u3 v3, sq u4 v4, sq u5 v5, sq u6 v6]; omega
  have h_sc : normSqS4 (scaleS4 4 y) = 16 * normSqS4 y := by
    rcases y with ⟨a, b, c, d, e, f⟩
    simp only [normSqS4, innerS4, scaleS4]
    have m4 : ∀ p : Int, (4 * p) * (4 * p) = 16 * (p * p) := by
      intro p; rw [Int.mul_assoc, Int.mul_left_comm p 4 p, ← Int.mul_assoc]; rfl
    rw [m4 a, m4 b, m4 c, m4 d, m4 e, m4 f]; omega
  rw [← h_sc, ← hdec, h_bilin, horth]; omega

theorem A13_pure_gradient_has_zero_harmonic_curl (u0 u1 u2 u3 : Int) :
    harm4Scaled ⟨u0 - u1, u0 - u2, u0 - u3, u1 - u2, u1 - u3, u2 - u3⟩ = ⟨0, 0, 0, 0, 0, 0⟩ := by
  simp only [harm4Scaled, grad4Scaled, Skew4.mk.injEq]
  omega

/-- Condorcet Aesthetic Intransitivity Theorem: cyclic taste (A > B > C > A) has identically zero gradient potential
    and 100% harmonic curl energy! -/
theorem A14_condorcet_cycle_zero_gradient_pure_curl (c : Int) :
    let cyc : Skew3 := ⟨c, -c, c⟩
    grad3Scaled cyc = ⟨0, 0, 0⟩ ∧
    harm3Scaled cyc = ⟨3 * c, -(3 * c), 3 * c⟩ ∧
    normSqS3 (harm3Scaled cyc) = 9 * normSqS3 cyc := by
  refine ⟨?_, ?_, ?_⟩
  · simp [grad3Scaled]; omega
  · simp [harm3Scaled]; omega
  · have h := A09_hodge_K3_pythagorean_energy ⟨c, -c, c⟩
    have hg : grad3Scaled ⟨c, -c, c⟩ = ⟨0, 0, 0⟩ := by simp [grad3Scaled]; omega
    rw [hg] at h
    simp [normSqS3, innerS3] at h ⊢
    omega

theorem A15_cross_judge_orthogonal_alignment_K3 (a b : Skew3) :
    9 * innerS3 a b =
      innerS3 (grad3Scaled a) (grad3Scaled b) + innerS3 (harm3Scaled a) (harm3Scaled b) := by
  have ha := A07_hodge_K3_exact_decomposition a
  have hb := A07_hodge_K3_exact_decomposition b
  -- Also cross-orthogonality <grad(a), harm(b)> = 0 and <harm(a), grad(b)> = 0:
  have hcross : ∀ x y : Skew3, innerS3 (grad3Scaled x) (harm3Scaled y) = 0 := by
    intro ⟨x1, x2, x3⟩ ⟨y1, y2, y3⟩
    simp only [innerS3, grad3Scaled, harm3Scaled]
    let w := y1 - y2 + y3
    have h1 : (x1 + x2 - (-x1 + x3)) * w + (x1 + x2 - (-x2 - x3)) * -w + (-x1 + x3 - (-x2 - x3)) * w =
              ((x1 + x2 - (-x1 + x3)) - (x1 + x2 - (-x2 - x3)) + (-x1 + x3 - (-x2 - x3))) * w := by
      rw [Int.mul_neg, ← Int.sub_eq_add_neg, ← Int.sub_mul, ← Int.add_mul]
    rw [h1]
    have h0 : (x1 + x2 - (-x1 + x3)) - (x1 + x2 - (-x2 - x3)) + (-x1 + x3 - (-x2 - x3)) = 0 := by omega
    rw [h0, Int.zero_mul]
  have hcomm : ∀ u v : Skew3, innerS3 u v = innerS3 v u := by
    intro ⟨u1, u2, u3⟩ ⟨v1, v2, v3⟩
    simp only [innerS3, Int.mul_comm]
  have hbil : ∀ u1 u2 v1 v2 : Skew3,
      innerS3 (addS3 u1 u2) (addS3 v1 v2) =
        innerS3 u1 v1 + innerS3 u1 v2 + innerS3 u2 v1 + innerS3 u2 v2 := by
    intro ⟨a1, a2, a3⟩ ⟨b1, b2, b3⟩ ⟨c1, c2, c3⟩ ⟨d1, d2, d3⟩
    simp only [innerS3, addS3]
    have e : ∀ p q r s : Int, (p + q) * (r + s) = p * r + p * s + q * r + q * s := by
      intro p q r s; rw [Int.add_mul, Int.mul_add, Int.mul_add]; omega
    rw [e a1 b1 c1 d1, e a2 b2 c2 d2, e a3 b3 c3 d3]; omega
  have hsc : innerS3 (scaleS3 3 a) (scaleS3 3 b) = 9 * innerS3 a b := by
    rcases a with ⟨a1, a2, a3⟩; rcases b with ⟨b1, b2, b3⟩
    simp only [innerS3, scaleS3]
    have m : ∀ p q : Int, (3 * p) * (3 * q) = 9 * (p * q) := by
      intro p q; rw [Int.mul_assoc, Int.mul_left_comm p 3 q, ← Int.mul_assoc]; rfl
    rw [m a1 b1, m a2 b2, m a3 b3]; omega
  rw [← hsc, ← ha, ← hb, hbil, hcross a b, hcomm (harm3Scaled a) (grad3Scaled b), hcross b a]
  omega

theorem A16_cross_judge_orthogonal_alignment_K4 (a b : Skew4) :
    16 * innerS4 a b =
      innerS4 (grad4Scaled a) (grad4Scaled b) + innerS4 (harm4Scaled a) (harm4Scaled b) := by
  have ha := A10_hodge_K4_exact_decomposition a
  have hb := A10_hodge_K4_exact_decomposition b
  have hcross : ∀ x y : Skew4, innerS4 (grad4Scaled x) (harm4Scaled y) = 0 := by
    intro x y
    exact grad_orth_divfree_K4
      (x.y01 + x.y02 + x.y03) (-x.y01 + x.y12 + x.y13) (-x.y02 - x.y12 + x.y23) (-x.y03 - x.y13 - x.y23)
      (harm4Scaled y)
      (by simp [harm4Scaled, grad4Scaled]; omega)
      (by simp [harm4Scaled, grad4Scaled]; omega)
      (by simp [harm4Scaled, grad4Scaled]; omega)
      (by simp [harm4Scaled, grad4Scaled]; omega)
  have hcomm : ∀ u v : Skew4, innerS4 u v = innerS4 v u := by
    intro ⟨u1, u2, u3, u4, u5, u6⟩ ⟨v1, v2, v3, v4, v5, v6⟩
    simp only [innerS4, Int.mul_comm]
  have hbil : ∀ u1 u2 v1 v2 : Skew4,
      innerS4 (addS4 u1 u2) (addS4 v1 v2) =
        innerS4 u1 v1 + innerS4 u1 v2 + innerS4 u2 v1 + innerS4 u2 v2 := by
    intro ⟨a1, a2, a3, a4, a5, a6⟩ ⟨b1, b2, b3, b4, b5, b6⟩ ⟨c1, c2, c3, c4, c5, c6⟩ ⟨d1, d2, d3, d4, d5, d6⟩
    simp only [innerS4, addS4]
    have e : ∀ p q r s : Int, (p + q) * (r + s) = p * r + p * s + q * r + q * s := by
      intro p q r s; rw [Int.add_mul, Int.mul_add, Int.mul_add]; omega
    rw [e a1 b1 c1 d1, e a2 b2 c2 d2, e a3 b3 c3 d3, e a4 b4 c4 d4, e a5 b5 c5 d5, e a6 b6 c6 d6]; omega
  have hsc : innerS4 (scaleS4 4 a) (scaleS4 4 b) = 16 * innerS4 a b := by
    rcases a with ⟨a1, a2, a3, a4, a5, a6⟩; rcases b with ⟨b1, b2, b3, b4, b5, b6⟩
    simp only [innerS4, scaleS4]
    have m : ∀ p q : Int, (4 * p) * (4 * q) = 16 * (p * q) := by
      intro p q; rw [Int.mul_assoc, Int.mul_left_comm p 4 q, ← Int.mul_assoc]; rfl
    rw [m a1 b1, m a2 b2, m a3 b3, m a4 b4, m a5 b5, m a6 b6]; omega
  rw [← hsc, ← ha, ← hb, hbil, hcross a b, hcomm (harm4Scaled a) (grad4Scaled b), hcross b a]
  omega

/-! ## Block III: Three-Step Aesthetic Quotient Tower & Discriminative Inversion (A17–A22) -/

def collapsedPairs12 (q : Fin 12 → Nat) : Nat :=
  (List.finRange 12).foldl (fun acc i =>
    acc + (List.finRange 12).countP (fun j => i.val < j.val && q i == q j)) 0

def q1Canon (x : Fin 12) : Nat := x.val / 2
def q2Canon (x : Fin 12) : Nat := x.val / 6
def q3Canon (_ : Fin 12) : Nat := 0

theorem A17_canon_q2_factors_through_q1 :
    ∀ x y : Fin 12, q1Canon x = q1Canon y → q2Canon x = q2Canon y := by decide

theorem A18_canon_q3_factors_through_q2 :
    ∀ x y : Fin 12, q2Canon x = q2Canon y → q3Canon x = q3Canon y := by decide

theorem A19_three_step_quotient_strict_blindness_chain :
    collapsedPairs12 q1Canon = 6 ∧
    collapsedPairs12 q2Canon = 30 ∧
    collapsedPairs12 q3Canon = 66 ∧
    0 < collapsedPairs12 q1Canon ∧
    collapsedPairs12 q1Canon < collapsedPairs12 q2Canon ∧
    collapsedPairs12 q2Canon < collapsedPairs12 q3Canon := by decide

theorem A20_injective_quotient_zero_blindness :
    collapsedPairs12 (fun x => x.val) = 0 := by decide

/-- Discriminative Inversion Obstruction: no post-verbal classifier f ∘ q3 can separate two distinct states merged by q3. -/
theorem A21_discriminative_inversion_obstruction {α β γ : Type} (q : α → β) (x y : α)
    (_hneq : x ≠ y) (hmerge : q x = q y) :
    ∀ f : β → γ, f (q x) = f (q y) := by
  intro f; rw [hmerge]

theorem A22_canon_q3_inseparability_witness :
    let x : Fin 12 := ⟨0, by decide⟩
    let y : Fin 12 := ⟨7, by decide⟩
    x ≠ y ∧ ∀ f : Nat → Bool, f (q3Canon x) = f (q3Canon y) := by
  refine ⟨by decide, fun f => by rfl⟩

/-! ## Block IV: Bench-Capon Value-Based Argumentation & Four-Language Aesthetic Coupling (A23–A32) -/

def vafAttackSucceeds (pref : Nat → Nat → Bool) (valOf : Nat → Nat) (a b : Nat) : Bool :=
  !pref (valOf b) (valOf a)

-- Canonical 3-argument tuning/aesthetic dispute:
-- arg 0 (Meantone, val 0 = Purity) <-> arg 1 (EqualTemp, val 1 = Modulation); arg 2 (Holonomy, val 2 = Honesty) unattacked.
def tuningVal : Nat → Nat | 0 => 0 | 1 => 1 | _ => 2
def prefPurityFirst (u v : Nat) : Bool := u < v
def prefModFirst (u v : Nat) : Bool := (u == 1 && v == 0) || (u == 1 && v == 2) || (u == 0 && v == 2)
def prefPartial (u v : Nat) : Bool := u == 2 && v == 0

theorem A23_vaf_purity_audience_blocks_equal_temp :
    vafAttackSucceeds prefPurityFirst tuningVal 0 1 = true ∧
    vafAttackSucceeds prefPurityFirst tuningVal 1 0 = false := by decide

theorem A24_vaf_modulation_audience_flips_verdict :
    vafAttackSucceeds prefModFirst tuningVal 0 1 = false ∧
    vafAttackSucceeds prefModFirst tuningVal 1 0 = true := by decide

theorem A25_vaf_partial_audience_preserves_incomparable_tie :
    vafAttackSucceeds prefPartial tuningVal 0 1 = true ∧
    vafAttackSucceeds prefPartial tuningVal 1 0 = true := by decide

theorem A26_unattacked_argument_objectively_undefeated (pref : Nat → Nat → Bool) (valOf : Nat → Nat)
    (target : Nat) (attacks : List (Nat × Nat))
    (hnone : ∀ p ∈ attacks, p.2 ≠ target) :
    ∀ p ∈ attacks, !(p.2 == target && vafAttackSucceeds pref valOf p.1 p.2) := by
  intro p hp
  have hne : p.2 ≠ target := hnone p hp
  have hbf : (p.2 == target) = false := beq_false_of_ne hne
  simp [hbf]

theorem A27_chain_reinstatement_flip :
    let val : Nat → Nat := fun i => i
    -- A (0) attacks B (1), B (1) attacks C (2):
    let p_B_over_A : Nat → Nat → Bool := fun u v => (u == 1 && v == 0) || (u == 1 && v == 2) || (u == 0 && v == 2)
    let p_A_over_B : Nat → Nat → Bool := fun u v => u < v
    -- Under B > A > C: A fails to defeat B, B defeats C; under A > B > C: A defeats B (reinstating C)!
    vafAttackSucceeds p_B_over_A val 0 1 = false ∧
    vafAttackSucceeds p_B_over_A val 1 2 = true ∧
    vafAttackSucceeds p_A_over_B val 0 1 = true := by decide

theorem A28_same_value_attack_always_succeeds (pref : Nat → Nat → Bool) (valOf : Nat → Nat)
    (hirref : ∀ v, pref v v = false) (a b : Nat) (hsame : valOf a = valOf b) :
    vafAttackSucceeds pref valOf a b = true := by
  simp [vafAttackSucceeds, hsame, hirref]

-- Four-Language Rosetta Aesthetic Fiber Coverage (bridging ADR 0282):
-- 10 fibers: [grad, hol, ord, syn, pad, deg, fish, dev, mem, mod]
def maskL1 : List Bool := [true,  true,  false, false, false, true,  true,  true,  false, false]
def maskL2 : List Bool := [true,  false, true,  false, false, true,  false, false, true,  true ]
def maskL3 : List Bool := [true,  false, false, true,  false, false, true,  false, true,  false]
def maskL4 : List Bool := [true,  false, false, false, true,  false, true,  true,  false, true ]
def maskMCF : List Bool := [true, true,  true,  true,  true,  true,  true,  true,  true,  true ]

def keptFibers (m : List Bool) : Nat := m.countP (fun b => b)
def droppedFibers (m : List Bool) : Nat := m.countP (fun b => !b)

theorem A29_every_pure_language_drops_at_least_five_aesthetic_fibers :
    droppedFibers maskL1 = 5 ∧ droppedFibers maskL2 = 5 ∧
    droppedFibers maskL3 = 6 ∧ droppedFibers maskL4 = 5 := by decide

theorem A30_mcf_ir_preserves_all_ten_fibers_losslessly :
    keptFibers maskMCF = 10 ∧ droppedFibers maskMCF = 0 := by decide

theorem A31_union_of_four_languages_covers_all_ten_fibers :
    List.zipWith (fun a b => a || b)
      (List.zipWith (fun a b => a || b) maskL1 maskL2)
      (List.zipWith (fun a b => a || b) maskL3 maskL4) = maskMCF := by decide

theorem A32_grand_aesthetic_judgment_synthesis :
    (¬ ∃ f : Reg3 → Int, ∀ x y, paretoDom x y ↔ f x > f y) ∧
    (∀ y : Skew4, 16 * normSqS4 y = normSqS4 (grad4Scaled y) + normSqS4 (harm4Scaled y)) ∧
    (∀ a b : Skew4, 16 * innerS4 a b = innerS4 (grad4Scaled a) (grad4Scaled b) + innerS4 (harm4Scaled a) (harm4Scaled b)) ∧
    (0 < collapsedPairs12 q1Canon ∧ collapsedPairs12 q1Canon < collapsedPairs12 q2Canon ∧ collapsedPairs12 q2Canon < collapsedPairs12 q3Canon) ∧
    (keptFibers maskMCF = 10 ∧ droppedFibers maskMCF = 0) :=
  ⟨A05_no_order_embedding_into_total_scalar_order,
   A12_hodge_K4_pythagorean_energy,
   A16_cross_judge_orthogonal_alignment_K4,
   ⟨A19_three_step_quotient_strict_blindness_chain.2.2.2.1,
    A19_three_step_quotient_strict_blindness_chain.2.2.2.2.1,
    A19_three_step_quotient_strict_blindness_chain.2.2.2.2.2⟩,
   A30_mcf_ir_preserves_all_ten_fibers_losslessly⟩

end Noetarium.Philosophy.AestheticJudgment

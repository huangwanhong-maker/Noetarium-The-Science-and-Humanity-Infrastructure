import Noetarium.Mathematics.AreaCertificates

/-!
# Compatible joint distributions and additional information

These are algebraic certificates for the overlap and regret problems.
A score may be a difference between two actions on the same population.
All probabilities, conditional bounds and measurement errors are rational.
-/

set_option autoImplicit false
namespace Noetarium.Mathematics.FiniteCertificates.Overlap

open Bilateral

/-- The four cells determined by the two marginals and their overlap. -/
def cells (x y z : Rat) : Prop :=
  0 ≤ z ∧ 0 ≤ x - z ∧ 0 ≤ y - z ∧ 0 ≤ 1 - x - y + z

theorem frechet (x y z : Rat) :
    cells x y z ↔ (0 ≤ z ∧ x + y - 1 ≤ z ∧ z ≤ x ∧ z ≤ y) := by
  unfold cells
  grind

theorem complete (x y z : Rat) (h : cells x y z) :
    ∃ a b c d : Rat, 0 ≤ a ∧ 0 ≤ b ∧ 0 ≤ c ∧ 0 ≤ d ∧
      a + b + c + d = 1 ∧ a + b = x ∧ a + c = y ∧ a = z := by
  exact ⟨z, x-z, y-z, 1-x-y+z, h.1, h.2.1, h.2.2.1, h.2.2.2, by grind⟩

/-- The threshold in the World Bank exercise, in integer points. -/
theorem cutoff (mon edu service : Nat) (e : edu ≤ 2) (s : service ≤ 3) :
    6 ≤ 6*mon + 3*edu + 2*service ↔
      1 ≤ mon ∨ edu = 2 ∨ service = 3 ∨ (edu = 1 ∧ 2 ≤ service) := by
  omega

/-- The only threshold exits from clearing all three services. -/
theorem clearing (mon edu service : Nat) (e : edu ≤ 2) (s : service ≤ 3) :
    (6 ≤ 6*mon + 3*edu + 2*service ∧ 6*mon + 3*edu < 6) ↔
      (mon = 0 ∧ edu < 2 ∧ (service = 3 ∨ (edu = 1 ∧ 2 ≤ service))) := by
  omega

/-- Measuring the share with the first deficit alone reduces the possible
separation of two joint shares to at most twice the release error. -/
theorem single_gap (x a b err reading : Rat)
    (p : x-a-err ≤ reading ∧ reading ≤ x-a+err)
    (q : x-b-err ≤ reading ∧ reading ≤ x-b+err) :
    b-a ≤ 2*err := by
  grind

/-- A shared reading in the water and sanitation example attains that bound.
The true shares without water alone are 0.22 and 0.18. -/
theorem attained :
    let a : Rat := 9/50
    let b : Rat := 11/50
    let e : Rat := 1/50
    let r : Rat := 1/5
    cells (2/5) (1/2) a ∧ cells (2/5) (1/2) b ∧
      (2/5-a-e ≤ r ∧ r ≤ 2/5-a+e) ∧ (2/5-b-e ≤ r ∧ r ≤ 2/5-b+e) ∧
      b-a = 2*e := by
  unfold cells
  decide +kernel

variable {I J : Type}

def admits (measure err : I → Rat) (reading : I → Rat) : Prop :=
  ∀ i, measure i - err i ≤ reading i ∧ reading i ≤ measure i + err i

def indistinguishable (x y err : I → Rat) : Prop :=
  ∀ i, x i - y i ≤ 2 * err i ∧ y i - x i ≤ 2 * err i

/-- A single common vector of readings is enough, even with infinitely
many indices. A midpoint is a constructive witness. -/
theorem common (x y err : I → Rat) :
    indistinguishable x y err ↔
      ∃ reading, admits x err reading ∧ admits y err reading := by
  constructor
  · intro h
    refine ⟨fun i => (x i + y i) * (1/2 : Rat), ?_, ?_⟩
    · intro i
      have := h i
      grind
    · intro i
      have := h i
      grind
  · rintro ⟨r, h, k⟩ i
    have := h i
    have := k i
    grind

/-- A uniform post-release guarantee holds exactly when the two-copy
program has no feasible pair violating it. The set of populations may
include any other constraints, even nonconvex ones. -/
theorem diameter (P : J → Prop) (a : J → I → Rat) (err : I → Rat)
    (target : J → Rat) (width : Rat) :
    (∀ reading p q, P p → P q → admits (a p) err reading → admits (a q) err reading →
      target q - target p ≤ width) ↔
    (∀ p q, P p → P q → indistinguishable (a p) (a q) err →
      target q - target p ≤ width) := by
  constructor
  · intro h p q hp hq indist
    obtain ⟨r, x, y⟩ := (common _ _ _).mp indist
    exact h r p q hp hq x y
  · intro h r p q hp hq x y
    exact h p q hp hq ((common _ _ _).mpr ⟨r, x, y⟩)

structure Mixture (xs : List I) (p : I → Rat) : Prop where
  positive : ∀ i ∈ xs, 0 ≤ p i
  unit : total xs p = 1

def value (xs : List I) (p f : I → Rat) := total xs (fun i => p i * f i)

variable {xs : List I} {ys : List J} {p : I → Rat} {q : J → Rat}

theorem constant (ok : Mixture xs p) (c : Rat) :
    value xs p (fun _ => c) = c := by
  unfold value
  rw [Aggregation.congr xs _ (fun i => c * p i) (by intros; grind), Aggregation.scale, ok.unit]
  grind

theorem mono (ok : Mixture xs p) (f h : I → Rat) (le : ∀ i ∈ xs, f i ≤ h i) :
    value xs p f ≤ value xs p h := by
  apply Aggregation.monotone
  intro i hi
  exact Rat.mul_le_mul_of_nonneg_left (le i hi) (ok.positive i hi)

theorem interchange (loss : I → J → Rat) :
    value ys q (fun j => value xs p (fun i => loss i j)) =
    value xs p (fun i => value ys q (loss i)) := by
  unfold value
  simp only [← Aggregation.scale]
  rw [← Aggregation.exchange xs ys (fun i j => p i * (q j * loss i j))]
  apply Aggregation.congr
  intro j _
  apply Aggregation.congr
  intro i _
  grind

/-- A finite list of adverse examples lower-bounds the regret of every
randomized action. The objective in each column is a common-world regret
against a particular rival. -/
theorem minimax_lower (players : Mixture xs p) (adverse : Mixture ys q)
    (loss : I → J → Rat) (low high : Rat)
    (columns : ∀ j ∈ ys, value xs p (fun i => loss i j) ≤ high)
    (rows : ∀ i ∈ xs, low ≤ value ys q (loss i)) : low ≤ high := by
  have upper := mono adverse (fun j => value xs p (fun i => loss i j)) (fun _ => high) columns
  have lower := mono players (fun _ => low) (fun i => value ys q (loss i)) rows
  rw [constant players] at lower
  rw [constant adverse, interchange] at upper
  exact Rat.le_trans lower upper

end Noetarium.Mathematics.FiniteCertificates.Overlap

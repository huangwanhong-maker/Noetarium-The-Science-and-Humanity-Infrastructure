import Std

/-!
# Integer witnesses for an accumulated heat product

Temperatures and the gate are integer hundredths of a degree. The input
is a sequence of days in calendar order. A scalar report is expressed
in hundredths of degree-weeks. There are no half ties when dividing a
whole number by seven.
-/

set_option autoImplicit false

namespace Noetarium.Mathematics.FiniteCertificates.Thermal

def daily (gate base temp : Int) : Int :=
  if base + gate ≤ temp then temp - base else 0

def heat (gate base : Int) : List Int → Int
  | [] => 0
  | x :: xs => daily gate base x + heat gate base xs

def published (sum : Int) : Int := (sum + 3) / 7

variable {g b b' t t' lo hi : Int}

theorem corners (positive : 0 < g) (warm : t ≤ t') (reference : b' ≤ b) :
    daily g b t ≤ daily g b' t' := by
  unfold daily
  split <;> split <;> omega

theorem decreasing (positive : 0 < g) (h : b ≤ b') (xs : List Int) :
    heat g b' xs ≤ heat g b xs := by
  induction xs with
  | nil => simp [heat]
  | cons x xs ih =>
    have step := corners positive (Int.le_refl x) h
    simp only [heat]
    omega

/-- All integer totals compatible with the rounded product. -/
theorem rounding (x : Int) :
    (lo ≤ published x ∧ published x ≤ hi) ↔ (7*lo - 3 ≤ x ∧ x ≤ 7*hi + 3) := by
  unfold published
  omega

/-- A daily amount between the two endpoints may still be forbidden. -/
theorem admissible (positive : 0 < g) (ordered : lo ≤ hi) (a : Int) :
    (∃ x, lo ≤ x ∧ x ≤ hi ∧ daily g b x = a) ↔
      (daily g b lo ≤ a ∧ a ≤ daily g b hi ∧ (a = 0 ∨ g ≤ a)) := by
  constructor
  · rintro ⟨x, l, h, rfl⟩
    refine ⟨corners positive l (Int.le_refl b), corners positive h (Int.le_refl b), ?_⟩
    unfold daily
    split <;> omega
  · rintro ⟨l, h, zero | hot⟩
    · refine ⟨lo, Int.le_refl _, ordered, ?_⟩
      unfold daily at l ⊢
      split <;> split at l <;> omega
    · refine ⟨b + a, ?_⟩
      unfold daily at l h ⊢
      split at l <;> split at h <;> split <;> omega

structure Report where
  days : List Int
  low : Int
  high : Int

def compatible (g b : Int) (r : Report) : Prop :=
  r.low ≤ published (heat g b r.days) ∧ published (heat g b r.days) ≤ r.high

/-- Justifies returning an interval of compatible reference temperatures. -/
theorem interval (positive : 0 < g) (reports : List Report) {mid : Int}
    (left : ∀ r ∈ reports, compatible g b r)
    (right : ∀ r ∈ reports, compatible g b' r)
    (l : b ≤ mid) (h : mid ≤ b') :
    ∀ r ∈ reports, compatible g mid r := by
  intro r hr
  have a := left r hr
  have c := right r hr
  have p := decreasing positive l r.days
  have q := decreasing positive h r.days
  unfold compatible published at *
  omega

theorem append (xs ys : List Int) :
    heat g b (xs ++ ys) = heat g b xs + heat g b ys := by
  induction xs with
  | nil => simp [heat]
  | cons x xs ih =>
    simp only [List.cons_append, heat, ih]
    omega

/-- Fixing known contributions commutes with passing to prefix differences. -/
theorem remove_known (before window : List Int) (fixed : Int) :
    let difference := heat g b (before ++ window) - heat g b before - fixed
    (lo ≤ published (heat g b window) ∧ published (heat g b window) ≤ hi) ↔
      (7*lo - 3 - fixed ≤ difference ∧ difference ≤ 7*hi + 3 - fixed) := by
  dsimp only
  rw [append, rounding]
  omega

/-- A path in a graph of upper difference constraints. Each edge
`(i,j,c)` requires `label j ≤ label i + c`. -/
inductive Path (edge : Nat → Nat → Int → Prop) : Nat → Nat → Int → Prop where
  | nil (i : Nat) : Path edge i i 0
  | step {i j k : Nat} {a c : Int} (prefixPath : Path edge i j a)
      (last : edge j k c) : Path edge i k (a + c)

variable {edge : Nat → Nat → Int → Prop}

def witness (edge : Nat → Nat → Int → Prop) (label : Nat → Int) : Prop :=
  ∀ i j c, edge i j c → label j ≤ label i + c

theorem telescope {label : Nat → Int} (ok : witness edge label) {i j : Nat} {a : Int}
    (p : Path edge i j a) : label j ≤ label i + a := by
  induction p with
  | nil => omega
  | step _ last ih =>
    have bound := ok _ _ _ last
    omega

theorem negative_cycle {i : Nat} {cost : Int} (p : Path edge i i cost) (neg : cost < 0) :
    ¬ ∃ label, witness edge label := by
  rintro ⟨label, ok⟩
  have impossible := telescope ok p
  omega

/-- The one-week case in the C++ guide, with six known days at the gate. -/
theorem missing_day (x : Int) :
    published (600 + daily 100 3000 x) = 100 ↔ 3100 ≤ x ∧ x ≤ 3103 := by
  unfold daily published
  split <;> omega

end Noetarium.Mathematics.FiniteCertificates.Thermal

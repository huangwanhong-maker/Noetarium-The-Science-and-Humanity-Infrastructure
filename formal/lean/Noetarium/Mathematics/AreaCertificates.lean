import Noetarium.Mathematics.FiniteCertificates

/-!
# Finite spatial support

The inputs are exact overlap measures. Geometric construction and rounding
are separate obligations. Each index list counts entries with multiplicity.
-/

set_option autoImplicit false
namespace Noetarium.Mathematics.FiniteCertificates
open Bilateral

namespace Aggregation
variable {A B R : Type} [Lean.Grind.CommRing R]

theorem congr (xs : List A) (f g : A → R) (h : ∀ i ∈ xs, f i = g i) :
    total xs f = total xs g := by
  unfold total
  rw [List.map_congr_left h]

theorem zero (xs : List A) : total xs (fun _ => (0 : R)) = 0 := by
  induction xs <;> simp only [total, List.map_nil, List.sum_nil, List.map_cons, List.sum_cons] at * <;> grind

theorem add (xs : List A) (f g : A → R) :
    total xs (fun i => f i + g i) = total xs f + total xs g := by
  induction xs <;> simp only [total, List.map_nil, List.sum_nil, List.map_cons, List.sum_cons] at * <;> grind

theorem scale (xs : List A) (f : A → R) (k : R) :
    total xs (fun i => k * f i) = k * total xs f := by
  induction xs <;> simp only [total, List.map_nil, List.sum_nil, List.map_cons, List.sum_cons] at * <;> grind

theorem exchange (xs : List A) (ys : List B) (f : A → B → R) :
    total ys (fun j => total xs (fun i => f i j)) =
      total xs (fun i => total ys (f i)) := by
  induction xs with
  | nil =>
    change total ys (fun _ => 0) = 0
    exact zero ys
  | cons x xs ih =>
    change total ys (fun j => f x j + total xs (fun i => f i j)) =
        total ys (f x) + total xs (fun i => total ys (f i))
    rw [add, ih]

theorem monotone (xs : List A) (f g : A → Rat) (h : ∀ i ∈ xs, f i ≤ g i) :
    total xs f ≤ total xs g := by
  induction xs with
  | nil => exact Rat.le_refl
  | cons i xs ih =>
    have hh := h i (by simp)
    have ht := ih (fun j hj => h j (by simp [hj]))
    simp only [total, List.map_cons, List.sum_cons] at *
    grind

theorem nonneg (xs : List A) (f : A → Rat) (h : ∀ i ∈ xs, 0 ≤ f i) :
    0 ≤ total xs f := by
  rw [← zero (R := Rat) xs]
  exact monotone xs _ _ h
end Aggregation

namespace Area
variable {I J R : Type} [Lean.Grind.CommRing R]

/-- A linear transfer of a scalar density. Multiplying the overlap by a
coverage fraction before constructing the operator keeps masks explicit. -/
def push (xs : List I) (w : I → J → R) (x : I → R) (j : J) : R :=
  total xs (fun i => x i * w i j)

def pull (ys : List J) (w : I → J → R) (v : J → R) (i : I) : R :=
  total ys (fun j => v j * w i j)

theorem row_total (xs : List I) (ys : List J) (w : I → J → R) (x : I → R) :
    total ys (push xs w x) = total xs (fun i => x i * total ys (w i)) := by
  unfold push
  rw [Aggregation.exchange xs ys (fun i j => x i * w i j)]
  apply Aggregation.congr
  intro i _
  exact Aggregation.scale ys (w i) (x i)

/-- The signed excluded integral closes the budget for a clipped window. -/
theorem coverage_budget (xs : List I) (ys : List J) (w : I → J → R)
    (source outside value : I → R)
    (balance : ∀ i ∈ xs, total ys (w i) + outside i = source i) :
    total ys (push xs w value) + total xs (fun i => value i * outside i) =
      total xs (fun i => value i * source i) := by
  rw [row_total, ← Aggregation.add]
  apply Aggregation.congr
  intro i hi
  rw [← balance i hi]
  grind

theorem conserved (xs : List I) (ys : List J) (w : I → J → R)
    (source value : I → R) (h : ∀ i ∈ xs, total ys (w i) = source i) :
    total ys (push xs w value) = total xs (fun i => value i * source i) := by
  rw [row_total]
  exact Aggregation.congr xs _ _ (fun i hi => by rw [h i hi])

/-- Extensive amounts transfer without any second coverage factor. -/
theorem totals_conserved (xs : List I) (ys : List J) (fraction : I → J → R)
    (amount : I → R) (h : ∀ i ∈ xs, total ys (fraction i) = 1) :
    total ys (push xs fraction amount) = total xs amount := by
  rw [conserved xs ys fraction (fun _ => 1) amount h]
  exact Aggregation.congr xs _ _ (fun i _ => by grind)

/-- Adding first moments about the source centroid cannot change the
domain integral when the pieces close both moments in each source. -/
theorem linear_conserved (xs : List I) (ys : List J)
    (w mx my : I → J → R) (a value gx gy : I → R)
    (hw : ∀ i ∈ xs, total ys (w i) = a i)
    (hx : ∀ i ∈ xs, total ys (mx i) = 0)
    (hy : ∀ i ∈ xs, total ys (my i) = 0) :
    total ys (fun j => push xs w value j + push xs mx gx j + push xs my gy j) =
      total xs (fun i => value i * a i) := by
  rw [Aggregation.add, Aggregation.add, conserved xs ys w a value hw,
      conserved xs ys mx (fun _ => 0) gx hx, conserved xs ys my (fun _ => 0) gy hy]
  have cancel (g : I → R) : total xs (fun i => g i * 0) = 0 := by
    apply Eq.trans _ (Aggregation.zero (R := R) xs)
    exact Aggregation.congr xs _ _ (fun i _ => by grind)
  rw [cancel gx, cancel gy]
  grind

/-- One source error contributes once to a weighted regional contrast,
even when split across target cells. Also valid for signed weights. -/
theorem adjoint (xs : List I) (ys : List J) (w : I → J → R)
    (value : I → R) (v : J → R) :
    total ys (fun j => v j * push xs w value j) =
      total xs (fun i => value i * pull ys w v i) := by
  calc
    _ = total ys (fun j => total xs (fun i => v j * (value i * w i j))) := by
      apply Aggregation.congr
      intro j _
      exact (Aggregation.scale xs (fun i => value i * w i j) (v j)).symm
    _ = total xs (fun i => total ys (fun j => v j * (value i * w i j))) :=
      Aggregation.exchange xs ys (fun i j => v j * (value i * w i j))
    _ = _ := by
      apply Aggregation.congr
      intro i _
      unfold pull
      rw [← Aggregation.scale]
      exact Aggregation.congr ys _ _ (fun j _ => by grind)

/-- The residual about a supplied first-moment match has zero weighted sum. -/
theorem weighted_center (xs : List I) (w x : I → R) (m : R)
    (hm : total xs (fun i => x i * w i) = m * total xs w) :
    total xs (fun i => (x i - m) * w i) = 0 := by
  have heq : total xs (fun i => (x i - m) * w i) =
      total xs (fun i => x i * w i + (-m) * w i) :=
    Aggregation.congr xs _ _ (fun i _ => by grind)
  rw [heq, Aggregation.add, Aggregation.scale xs w (-m), hm]
  grind

private theorem split_square (xs : List I) (w x : I → R) (m c : R) :
    total xs (fun i => (x i - c)^2 * w i) =
      total xs (fun i => (x i - m)^2 * w i) + (m-c)^2 * total xs w +
        (2*(m-c)) * total xs (fun i => (x i - m) * w i) := by
  induction xs <;> simp only [total, List.map_nil, List.sum_nil, List.map_cons, List.sum_cons] at * <;> grind

/-- Exact variance ledger. An empty cell may have any representative
when all its weights vanish. It contributes zero to both terms. -/
theorem within_between (xs : List I) (ys : List J) (w : I → J → R)
    (a x : I → R) (m : J → R) (c : R)
    (balance : ∀ i ∈ xs, total ys (w i) = a i)
    (means : ∀ j ∈ ys, push xs w x j = m j * total xs (fun i => w i j)) :
    total xs (fun i => (x i - c)^2 * a i) =
      total ys (fun j => total xs (fun i => (x i - m j)^2 * w i j)) +
      total ys (fun j => (m j - c)^2 * total xs (fun i => w i j)) := by
  rw [← conserved xs ys w a (fun i => (x i - c)^2) balance, ← Aggregation.add]
  apply Aggregation.congr
  intro j hj
  unfold push
  rw [split_square xs (fun i => w i j) x (m j) c, weighted_center xs (fun i => w i j) x (m j) (means j hj)]
  grind

/-- A single step of a source-coverage perturbation. Multiplication by
the new denominator avoids assumptions about floating point division. -/
theorem updated_mean (mass center z a newCenter : R)
    (h : (mass + a) * newCenter = mass * center + a * z) :
    (mass + a) * (newCenter - center) = a * (z - center) := by
  grind

section
variable (xs : List I) (w x : I → Rat)

/-- Zero-weight values need not lie in the supplied range. -/
theorem bounded_mean (lower m upper : Rat) (hw : ∀ i ∈ xs, 0 ≤ w i)
    (mass : 0 < total xs w)
    (range : ∀ i ∈ xs, 0 < w i → lower ≤ x i ∧ x i ≤ upper)
    (mean : total xs (fun i => x i * w i) = m * total xs w) :
    lower ≤ m ∧ m ≤ upper := by
  have per (i : I) (hi : i ∈ xs) :
      lower * w i ≤ x i * w i ∧ x i * w i ≤ upper * w i := by
    have nonneg := hw i hi
    by_cases h : 0 < w i
    · obtain ⟨a,b⟩ := range i hi h
      exact ⟨Rat.mul_le_mul_of_nonneg_right a nonneg, Rat.mul_le_mul_of_nonneg_right b nonneg⟩
    · have hzero : w i = 0 := by grind
      rw [hzero]
      grind
  have lowerBound := Aggregation.monotone xs (fun i => lower * w i) (fun i => x i * w i)
    (fun i hi => (per i hi).1)
  have upperBound := Aggregation.monotone xs (fun i => x i * w i) (fun i => upper * w i)
    (fun i hi => (per i hi).2)
  rw [Aggregation.scale, mean] at lowerBound
  rw [Aggregation.scale, mean] at upperBound
  constructor
  · apply Rat.le_of_mul_le_mul_left _ mass
    grind
  · apply Rat.le_of_mul_le_mul_left _ mass
    grind

theorem reduced_variation (ys : List J) (overlap : I → J → Rat)
    (m : J → Rat) (c : Rat)
    (positive : ∀ i ∈ xs, ∀ j ∈ ys, 0 ≤ overlap i j)
    (balance : ∀ i ∈ xs, total ys (overlap i) = w i)
    (means : ∀ j ∈ ys, push xs overlap x j = m j * total xs (fun i => overlap i j)) :
    total ys (fun j => (m j - c)^2 * total xs (fun i => overlap i j)) ≤
      total xs (fun i => (x i - c)^2 * w i) := by
  rw [within_between xs ys overlap w x m c balance means]
  have within : 0 ≤ total ys (fun j => total xs (fun i => (x i - m j)^2 * overlap i j)) := by
    apply Aggregation.nonneg
    intro j hj
    apply Aggregation.nonneg
    intro i hi
    apply Rat.mul_nonneg _ (positive i hi j hj)
    by_cases h : 0 ≤ x i - m j
    · have := Rat.mul_nonneg h h
      grind
    · have hx : 0 ≤ -(x i - m j) := by grind
      have := Rat.mul_nonneg hx hx
      grind
  grind
end
end Area
end Noetarium.Mathematics.FiniteCertificates

import Std

/-!
# Finite certificates used in the algebra and geometry examples

These are statements about identities in commutative rings and additive groups.
They justify certificate checks without making any assumption about the
algorithm used to search for a certificate.
-/

set_option autoImplicit false
namespace Noetarium.Mathematics.FiniteCertificates

section
variable {R : Type} [Lean.Grind.CommRing R]

/-- Value of a finite polynomial combination after substitution at a point.
The pairs are coefficient value and generator value, in that order. -/
def combine : List (R × R) → R
  | [] => 0
  | (c, g) :: rest => c * g + combine rest

theorem combine_vanishes (terms : List (R × R))
    (h : ∀ t ∈ terms, t.2 = 0) : combine terms = 0 := by
  induction terms with
  | nil => rfl
  | cons t rest ih =>
    obtain ⟨c,g⟩ := t
    have hg : g = 0 := h (c,g) (by simp)
    have hr : combine rest = 0 := ih (by
      intro x hx
      exact h x (by simp [hx]))
    simp only [combine, hg, hr]
    grind

/-- At a common zero, division by a family with witnesses preserves the value. -/
theorem membership_sound (target remainder : R) (terms : List (R × R))
    (identity : target = combine terms + remainder)
    (zeros : ∀ t ∈ terms, t.2 = 0) : target = remainder := by
  rw [combine_vanishes terms zeros] at identity
  grind

/-- The first elimination example, with two explicit generator coefficients. -/
theorem elimination (x y : R) :
    y*y*y - 1 = (x*y - 1) + y*(y*y - x) := by grind

/-- A determinant in homogeneous coordinates under simultaneous local action. -/
theorem bracket_map (a b c d x y z w : R) :
    (a*x+b*y)*(c*z+d*w) - (a*z+b*w)*(c*x+d*y) =
      (a*d-b*c)*(x*w-y*z) := by grind

/-- Tensoring a local map on each factor preserves simple tensors. -/
theorem local_maps (a b c d x y z w : R) :
    a*(x*z)*c + a*(x*w)*d + b*(y*z)*c + b*(y*w)*d =
      (a*x+b*y)*(c*z+d*w) := by grind

def minor (a b c d e f g h i : R) : R :=
  a*(e*i-f*h) - b*(d*i-f*g) + c*(d*h-e*g)

/-- Every 3-by-3 minor vanishes for a sum of two outer products. This is
the necessary rank condition for a binary edge flattening. -/
theorem binary_edge_minor (a b c d e f u v w x y z : R) :
    minor (a*u+d*x) (a*v+d*y) (a*w+d*z)
          (b*u+e*x) (b*v+e*y) (b*w+e*z)
          (c*u+f*x) (c*v+f*y) (c*w+f*z) = 0 := by
  unfold minor
  grind

/-- The even Fourier quadrics in the split 01|23, with internal fidelity t. -/
theorem quartet_relations (a b c d t : R) :
    (a*b*c*d - (a*b)*(c*d) = 0) ∧
    ((a*c*t)*(b*d*t) - (a*d*t)*(b*c*t) = 0) := by grind

/-- A division-free condition for the inferred internal squared fidelity. -/
theorem internal_edge (a b c d t : R) :
    (a*c*t)*(b*d*t) = t*t*((a*b)*(c*d)) := by grind

/-- The connection terms of an upper and a lower index cancel on contraction. -/
theorem contracted_connection (g u v du dv : R) :
    (du+g*u)*v + u*(dv-g*v) = du*v + u*dv := by grind

/-- Difference of conformal weights on the two sides of a pairing. -/
theorem antisymmetric_derivative (t a b da db : R) :
    a*(db+t*b)-b*(da+t*a) = a*db-b*da := by grind

end

section
variable {A B : Type} [Lean.Grind.AddCommMonoid A]

/-- With a chain contraction, a cycle bounds before reduction exactly when
its projection bounds. Only addition on the original complex is needed. -/
theorem boundary_equivalence (d : A → A) (δ : B → B) (i : B → A) (p : A → B)
    (h : A → A) (dadd : ∀ a b, d (a + b) = d a + d b)
    (hzero : h 0 = 0) (project : ∀ x, p (d x) = δ (p x))
    (include_map : ∀ x, d (i x) = i (δ x))
    (contraction : ∀ x, x = i (p x) + (d (h x) + h (d x)))
    (z : A) (cycle : d z = 0) :
    (∃ x, d x = z) ↔ (∃ y, δ y = p z) := by
  constructor
  · rintro ⟨x, rfl⟩
    exact ⟨p x, (project x).symm⟩
  · rintro ⟨y, hy⟩
    refine ⟨i y + h z, ?_⟩
    rw [dadd, include_map, hy]
    have lifted := contraction z
    rw [cycle, hzero, Lean.Grind.AddCommMonoid.add_zero] at lifted
    exact lifted.symm

end

/-- Entrywise dyadic bookkeeping. If Z has denominator dividing 2^b
and G is divisible by 2^q, the residual has denominator dividing 2^b. No analytic assertion about the norm is made. -/
theorem dyadic_residual (y zNum gNum : Int) (b q : Nat) :
    ∃ lNum : Int, (2:Int)^b * y = zNum + 2^b * (2^q * gNum) + lNum := by
  exact ⟨2^b * y - (zNum + 2^b * (2^q * gNum)), by omega⟩

section
open Lean.Grind.AddCommMonoid Lean.Grind.AddCommGroup
variable {A B : Type} [Lean.Grind.AddCommGroup A] [Lean.Grind.AddCommGroup B]

/-- The boundary on the direct sum of the target with the shifted source.
The grading is suppressed by taking the sum over all degrees. -/
def cone (d : A → A) (δ : B → B) (f : A → B) (x : B × A) : B × A :=
  (δ x.1 + f x.2, -(d x.2))

theorem cone_square (d : A → A) (δ : B → B) (f : A → B)
    (dd : ∀ x, d (d x) = 0) (δδ : ∀ y, δ (δ y) = 0)
    (dneg : ∀ x, d (-x) = -(d x)) (δadd : ∀ x y, δ (x+y) = δ x + δ y)
    (fneg : ∀ x, f (-x) = -(f x)) (comm : ∀ x, δ (f x) = f (d x))
    (x : B × A) : cone d δ f (cone d δ f x) = (0,0) := by
  unfold cone
  simp only [δadd, δδ, comm, fneg, dneg, dd]
  rw [zero_add, add_neg_cancel, neg_zero, neg_zero]

/-- A closed cone element exactly witnesses a cycle whose image bounds. -/
theorem cone_cycle (d : A → A) (δ : B → B) (f : A → B) (z : A) (b : B) :
    cone d δ f (b,z) = (0,0) ↔ d z = 0 ∧ f z = -(δ b) := by
  simp only [cone, Prod.mk.injEq, neg_eq_zero]
  rw [and_comm, ← add_right_inj (δ b) (f z) (-(δ b)), add_neg_cancel]

/-- An integral homotopy gives the actual chain filling the difference
of the images on a cycle. -/
theorem homotopy_filling (d : A → A) (δ : B → B) (f g h : A → B)
    (hom : ∀ x, f x = g x + (δ (h x) + h (d x))) (hzero : h 0 = 0)
    (z : A) (closed : d z = 0) : δ (h z) = f z - g z := by
  rw [hom, closed, hzero, add_zero, sub_eq_add_neg, add_comm (g z), add_assoc,
    add_neg_cancel, add_zero]

/-- A homotopy gives an explicit change of coordinates between cones. -/
def shear (h : A → B) (x : B × A) : B × A := (x.1 + h x.2, x.2)

omit [Lean.Grind.AddCommGroup A] in
theorem shear_inverse (h : A → B) (x : B × A) :
    shear (fun z => -(h z)) (shear h x) = x ∧ shear h (shear (fun z => -(h z)) x) = x := by
  cases x
  simp only [shear, add_assoc, add_neg_cancel, neg_add_cancel, add_zero,
    and_self]

theorem shear_commutes (d : A → A) (δ : B → B) (f g h : A → B)
    (hom : ∀ x, f x = g x + (δ (h x) + h (d x)))
    (δadd : ∀ x y, δ (x+y) = δ x + δ y) (hneg : ∀ x, h (-x) = -(h x))
    (x : B × A) : cone d δ g (shear h x) = shear h (cone d δ f x) := by
  simp only [cone, shear, hom, δadd, hneg, Prod.mk.injEq, add_assoc, add_neg_cancel, add_zero]
  rw [add_comm (δ (h x.2))]
  exact ⟨rfl, trivial⟩

omit [Lean.Grind.AddCommGroup A] in
/-- Discrete Ampère update with integrated current j and an exact
continuity update. The electric Gauss residual is unchanged. -/
theorem gauss_update {C : Type} [Lean.Grind.AddCommGroup C]
    (curl : A → B) (div : B → C)
    (divadd : ∀ x y, div (x+y) = div x + div y)
    (divneg : ∀ x, div (-x) = -(div x)) (dc : ∀ x, div (curl x) = 0)
    (e j : B) (ρ : C) (h : A) :
    div (e + curl h + (-j)) - (ρ - div j) = div e - ρ := by
  simp only [divadd, dc, divneg, sub_eq_add_neg, zero_add, neg_add, neg_neg, add_assoc]
  rw [add_comm (-ρ), ← add_assoc (-(div j)), neg_add_cancel, zero_add]
end

section
variable {R : Type} [Lean.Grind.CommRing R]

/-- Coordinates of the wedge of two vectors in four dimensions. -/
def wedge4 (x y : Fin 4 → R) (i j : Fin 4) : R := x i * y j - x j * y i

theorem plucker4 (x y : Fin 4 → R) :
    wedge4 x y 0 1 * wedge4 x y 2 3 - wedge4 x y 0 2 * wedge4 x y 1 3 +
      wedge4 x y 0 3 * wedge4 x y 1 2 = 0 := by
  unfold wedge4
  grind

/-- The converse on the chart with invertible first coordinate p01.
All six entries of the reconstructed blade are checked. -/
theorem plucker4_chart (a b c d e f t : R) (unit : t*a = 1)
    (relation : a*f - b*e + c*d = 0) :
    ∃ x y : Fin 4 → R, wedge4 x y 0 1 = a ∧ wedge4 x y 0 2 = b ∧
      wedge4 x y 0 3 = c ∧ wedge4 x y 1 2 = d ∧ wedge4 x y 1 3 = e ∧
      wedge4 x y 2 3 = f := by
  let x : Fin 4 → R := fun i => if i = 0 then 1 else if i = 1 then 0 else
    if i = 2 then -t*d else -t*e
  let y : Fin 4 → R := fun i => if i = 0 then 0 else if i = 1 then a else
    if i = 2 then b else c
  refine ⟨x, y, ?_⟩
  simp [x, y, wedge4]
  grind
end

namespace Bilateral
variable {R : Type} [Lean.Grind.CommRing R]

/-- Conjugation followed by multiplication by an arbitrary phase. The phase p+iq has unit modulus. -/
def reflect (p q : R) (w : R × R) : R × R :=
  (p*w.1 + q*w.2, q*w.1 - p*w.2)

def dot (v w : R × R) := v.1*w.1 + v.2*w.2

theorem reflection (p q : R) (unit : p*p+q*q = 1) (v w : R × R) :
    reflect p q (reflect p q v) = v ∧
    dot (reflect p q v) (reflect p q w) = dot v w := by
  simp only [reflect, dot]
  grind

/-- The even and odd projections are orthogonal on a pair of labels.
A fixed label corresponds to x=y. No division by two is needed. -/
theorem projections (p q : R) (unit : p*p+q*q = 1) (x y : R × R) :
    let u := reflect p q x
    let v := reflect p q y
    dot (x.1+v.1,x.2+v.2) (x.1-v.1,x.2-v.2) +
      dot (y.1+u.1,y.2+u.2) (y.1-u.1,y.2-u.2) = 0 := by
  have hx := (reflection p q unit x x).2
  have hy := (reflection p q unit y y).2
  simp only [dot] at *
  grind

/-- A row is one specimen mean and its replicate coordinates. -/
abbrev Rows (R : Type) := List (R × List R)

def total {A : Type} (xs : List A) (f : A → R) : R := (xs.map f).sum

theorem shift (xs : List R) (m t : R) :
    total xs (fun x => (x-t)*(x-t)) =
      total xs (fun x => (x-m)*(x-m)) + total xs (fun _ => (m-t)*(m-t)) +
      2*(m-t)*total xs (fun x => x-m) := by
  induction xs with
  | nil =>
    simp only [total,List.map_nil,List.sum_nil]
    grind
  | cons x xs ih =>
    simp only [total,List.map_cons,List.sum_cons] at *
    grind

/-- Centering each row partitions the spread about any reference t
into replicate error and between-specimen displacement. -/
theorem partition (rows : Rows R) (t : R)
    (centered : ∀ w ∈ rows, total w.2 (fun x => x-w.1) = 0) :
    total rows (fun w => total w.2 (fun x => (x-t)*(x-t))) =
      total rows (fun w => total w.2 (fun x => (x-w.1)*(x-w.1))) +
      total rows (fun w => total w.2 (fun _ => (w.1-t)*(w.1-t))) := by
  induction rows with
  | nil =>
    simp [total]
    grind
  | cons w rows ih =>
    have first := shift w.2 w.1 t
    rw [centered w (by simp)] at first
    have rest := ih (fun z hz => centered z (by simp [hz]))
    simp only [total,List.map_cons,List.sum_cons] at *
    grind

/-- For each coordinate, the two entries are the observed and sign-flipped
values. A pair contributes twice its product when its signs differ. -/
def changed : List (R × R) → R
  | [] => 0
  | (x,y) :: t => x * total t Prod.fst - y * total t Prod.snd + changed t

theorem sign_statistic (xs : List (R × R))
    (flips : ∀ z ∈ xs, z.2 = z.1 ∨ z.2 = -z.1) :
    total xs Prod.fst * total xs Prod.fst - total xs Prod.snd * total xs Prod.snd =
      2 * changed xs := by
  induction xs with
  | nil =>
    simp only [total,List.map_nil,List.sum_nil,changed]
    grind
  | cons z xs ih =>
    obtain ⟨x,y⟩ := z
    have first : y = x ∨ y = -x := flips (x,y) (by simp)
    have rest := ih (fun z hz => flips z (by simp [hz]))
    simp only [changed,total,List.map_cons,List.sum_cons] at *
    grind

end Bilateral
end Noetarium.Mathematics.FiniteCertificates

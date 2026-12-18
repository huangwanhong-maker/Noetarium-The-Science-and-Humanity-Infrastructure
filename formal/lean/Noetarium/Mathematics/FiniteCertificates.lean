import Std

/-!
# Finite certificates used in the algebra and geometry examples

These are independent statements about identities in commutative rings.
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

end Noetarium.Mathematics.FiniteCertificates

import Std

/-!
# Time reversal of finite observations

Observations can be words, entire records or labels. A rational recording
kernel is stored as natural multiplicities with one common denominator.
This keeps the comparison of total variations exact even at zero counts.
-/

set_option autoImplicit false
namespace Noetarium.Mathematics.FiniteCertificates.Reversal

variable {A B : Type}

def rewind (flip : A → A) (word : List A) : List A := word.reverse.map flip

theorem rewind_twice (flip : A → A) (h : ∀ a, flip (flip a) = a) (word : List A) :
    rewind flip (rewind flip word) = word := by
  simp only [rewind, List.map_reverse, List.reverse_reverse, List.map_map]
  have eq : flip ∘ flip = id := funext h
  simp [eq]

theorem rewind_commutes (f : A → B) (r : A → A) (s : B → B)
    (h : ∀ a, f (r a) = s (f a)) (word : List A) :
    (rewind r word).map f = rewind s (word.map f) := by
  have eq : f ∘ r = s ∘ f := funext h
  simp only [rewind, List.map_reverse, List.map_map, eq]

/-- Sum of test function values on the finite list, counting repetitions. -/
def total (f : A → Nat) : List A → Nat
  | [] => 0
  | a :: xs => f a + total f xs

theorem total_add (f g : A → Nat) (xs : List A) :
    total (fun a => f a + g a) xs = total f xs + total g xs := by
  induction xs <;> simp only [total, *] <;> omega

theorem total_mul (f : A → Nat) (k : Nat) (xs : List A) :
    total (fun a => f a * k) xs = total f xs * k := by
  induction xs <;> simp [total, Nat.add_mul, *]

theorem total_perm (f : A → Nat) {xs ys : List A} (p : xs.Perm ys) :
    total f xs = total f ys := by
  induction p <;> simp only [total, *] <;> omega

theorem total_map (f : B → Nat) (g : A → B) (xs : List A) :
    total f (xs.map g) = total (fun a => f (g a)) xs := by
  induction xs <;> simp [total, *]

theorem total_swap (xs : List A) (ys : List B) (f : A → B → Nat) :
    total (fun b => total (fun a => f a b) xs) ys =
    total (fun a => total (f a) ys) xs := by
  induction xs with
  | nil => simp only [total]; induction ys <;> simp [total, *]
  | cons a xs ih => simp only [total, total_add, ih]

theorem total_mono (f g : A → Nat) (h : ∀ x, f x ≤ g x) (xs : List A) :
    total f xs ≤ total g xs := by
  induction xs with
  | nil => exact Nat.le_refl _
  | cons a _ ih => exact Nat.add_le_add (h a) ih

/-- Unnormalized distance, equal to twice total variation times common mass. -/
def gap (a b : Nat) := ((a : Int) - b).natAbs
def distance (xs : List A) (p q : A → Nat) := total (fun a => gap (p a) (q a)) xs

theorem gap_mul (a b k : Nat) : gap (a * k) (b * k) = gap a b * k := by
  unfold gap
  rw [Int.natCast_mul, Int.natCast_mul, ← Int.sub_mul, Int.natAbs_mul, Int.natAbs_natCast]

theorem gap_total (xs : List A) (p q : A → Nat) :
    gap (total p xs) (total q xs) ≤ distance xs p q := by
  induction xs with
  | nil => simp [gap, distance, total]
  | cons a xs ih =>
    unfold distance gap at *
    simp only [total, Int.natCast_add]
    have bound := Int.natAbs_add_le ((p a : Int) - q a) ((total p xs : Int) - total q xs)
    omega

def record (xs : List A) (kernel : A → B → Nat) (p : A → Nat) (b : B) : Nat :=
  total (fun a => p a * kernel a b) xs

theorem total_congr (f g : A → Nat) (xs : List A)
    (h : ∀ a ∈ xs, f a = g a) : total f xs = total g xs := by
  induction xs with
  | nil => rfl
  | cons a xs ih =>
    rw [total, total, h a (by simp), ih (by
      intro x hx
      exact h x (by simp [hx]))]

theorem mass (xs : List A) (ys : List B) (kernel : A → B → Nat)
    (k : Nat) (rows : ∀ a ∈ xs, total (kernel a) ys = k) (p : A → Nat) :
    total (record xs kernel p) ys = total p xs * k := by
  unfold record
  rw [total_swap xs ys (fun a b => p a * kernel a b)]
  simp only [Nat.mul_comm (p _), total_mul]
  rw [← total_mul]
  apply total_congr
  intro a ha
  simp only [rows a ha, Nat.mul_comm k]

/-- Aggregating paths with a common detector cannot increase normalized distance. -/
theorem contraction (xs : List A) (ys : List B) (kernel : A → B → Nat)
    (k : Nat) (rows : ∀ a ∈ xs, total (kernel a) ys = k) (p q : A → Nat) :
    distance ys (record xs kernel p) (record xs kernel q) ≤ distance xs p q * k := by
  have h := fun b => gap_total xs (fun a => p a * kernel a b) (fun a => q a * kernel a b)
  refine Nat.le_trans (total_mono _ _ h ys) ?_
  simp only [distance, gap_mul]
  rw [total_swap xs ys (fun a b => gap (p a) (q a) * kernel a b)]
  simp only [Nat.mul_comm (gap _ _), total_mul]
  rw [← total_mul]
  apply Nat.le_of_eq
  apply total_congr
  intro a ha
  simp only [rows a ha, Nat.mul_comm k]

theorem equivariant (xs : List A) (kernel : A → B → Nat)
    (r : A → A) (s : B → B) (closed : (xs.map r).Perm xs)
    (respect : ∀ a b, kernel (r a) (s b) = kernel a b) (p : A → Nat) :
    record xs kernel p ∘ s = record xs kernel (p ∘ r) := by
  funext b
  simp only [Function.comp_apply, record]
  have h := total_perm (fun a => p a * kernel a (s b)) closed
  rw [total_map] at h
  simp only [respect] at h
  exact h.symm

/-- The recording of a reversed path agrees with the reversed recording.
Together with mass preservation this gives data processing for variation. -/
theorem observed_reversal (xs : List A) (ys : List B) (kernel : A → B → Nat)
    (r : A → A) (s : B → B) (closed : (xs.map r).Perm xs)
    (respect : ∀ a b, kernel (r a) (s b) = kernel a b)
    (k : Nat) (rows : ∀ a ∈ xs, total (kernel a) ys = k) (p : A → Nat) :
    distance ys (record xs kernel p) (record xs kernel p ∘ s) ≤ distance xs p (p ∘ r) * k := by
  rw [equivariant xs kernel r s closed respect]
  exact contraction xs ys kernel k rows p (p ∘ r)

section Detector

/-- Multiplicities of independent readings along a path. Different lengths
are incompatible. A path of length zero has exactly one empty observation. -/
def sensor (emit : A → B → Nat) : List A → List B → Nat
  | [], [] => 1
  | a :: xs, b :: ys => emit a b * sensor emit xs ys
  | _, _ => 0

theorem sensor_snoc (emit : A → B → Nat) (a : A) (b : B) (xs : List A) (ys : List B) :
    sensor emit (xs ++ [a]) (ys ++ [b]) = sensor emit xs ys * emit a b := by
  induction xs generalizing ys with
  | nil => cases ys <;> simp [sensor]
  | cons x xs ih => cases ys <;> simp [sensor, ih, Nat.mul_assoc]

theorem sensor_reverse (emit : A → B → Nat) (r : A → A) (s : B → B)
    (respect : ∀ a b, emit (r a) (s b) = emit a b) (xs : List A) (ys : List B) :
    sensor emit (rewind r xs) (rewind s ys) = sensor emit xs ys := by
  have cons {C : Type} (g : C → C) (c : C) (cs : List C) :
      rewind g (c :: cs) = rewind g cs ++ [g c] := by simp [rewind]
  induction xs generalizing ys with
  | nil =>
    cases ys with
    | nil => rfl
    | cons y ys =>
      rw [cons]
      change sensor emit [] _ = 0
      cases rewind s ys <;> rfl
  | cons x xs ih =>
    cases ys with
    | nil =>
      rw [cons]
      change sensor emit _ [] = 0
      cases rewind r xs <;> rfl
    | cons y ys => rw [cons, cons, sensor_snoc, ih, respect, sensor, Nat.mul_comm]

def reports (symbols : List B) : Nat → List (List B)
  | 0 => [[]]
  | n+1 => symbols.flatMap fun b => (reports symbols n).map (b :: ·)

theorem total_append (f : A → Nat) (xs ys : List A) :
    total f (xs ++ ys) = total f xs + total f ys := by
  induction xs <;> simp [total, *, Nat.add_assoc]

theorem total_flat (f : B → Nat) (g : A → List B) (xs : List A) :
    total f (xs.flatMap g) = total (fun a => total f (g a)) xs := by
  induction xs <;> simp [total, *, total_append]

theorem sensor_mass (symbols : List B) (emit : A → B → Nat)
    (k : Nat) (rows : ∀ a, total (emit a) symbols = k) (xs : List A) :
    total (sensor emit xs) (reports symbols xs.length) = k ^ xs.length := by
  induction xs with
  | nil => simp [reports, total, sensor]
  | cons a xs ih =>
    rw [List.length_cons, reports, total_flat]
    simp only [total_map, sensor, Nat.mul_comm (emit a _), total_mul, ih]
    simp only [Nat.mul_comm (k ^ xs.length), total_mul, rows, Nat.pow_succ]

theorem observed_words (paths : List (List A)) (symbols : List B) (emit : A → B → Nat)
    (r : A → A) (s : B → B) (closed : (paths.map (rewind r)).Perm paths)
    (respect : ∀ a b, emit (r a) (s b) = emit a b)
    (k n : Nat) (rows : ∀ a, total (emit a) symbols = k)
    (size : ∀ xs ∈ paths, xs.length = n) (p : List A → Nat) :
    let observed := record paths (sensor emit) p
    distance (reports symbols n) observed (observed ∘ rewind s) ≤
      distance paths p (p ∘ rewind r) * k ^ n := by
  apply observed_reversal paths (reports symbols n) (sensor emit) (rewind r) (rewind s)
    closed (sensor_reverse emit r s respect) (k ^ n)
  intro xs hxs
  rw [← size xs hxs, sensor_mass symbols emit k rows]

end Detector

/-- Every stationary binary recording has a symmetric triple distribution.
The endpoints can differ only for a word with a doubled letter. -/
theorem binary_triples (p : Bool → Bool → Bool → Nat)
    (stationary : ∀ a b, p a b false + p a b true = p false a b + p true a b)
    (a b c : Bool) : p a b c = p c b a := by
  have h₀ := stationary false false
  have h₁ := stationary true true
  cases a <;> cases b <;> cases c <;> omega

/-- Merging two bins of positive masses u and v cannot increase the
triangular score. Multiplying the loss by u v (u+v) gives a square. -/
theorem merge_loss (a b u v : Int) :
    (a*a*v + b*b*u)*(u+v) - (a+b)*(a+b)*u*v = (a*v-b*u)*(a*v-b*u) := by
  grind

section Orientations

/-- All signed sums of the block differences, retaining repeated values. -/
def orientations : List Int → Int → List Int
  | [], z => [z]
  | d :: rest, z => orientations rest (z+d) ++ orientations rest (z-d)

theorem orientation_count (ds : List Int) (z : Int) :
    (orientations ds z).length = 2 ^ ds.length := by
  induction ds generalizing z with
  | nil => simp [orientations]
  | cons d ds ih => simp only [orientations, List.length_append, ih, List.length_cons,
      Nat.pow_succ, Nat.mul_two]

theorem complement (ds : List Int) (z : Int) :
    orientations ds (-z) = ((orientations ds z).map (fun x => -x)).reverse := by
  induction ds generalizing z with
  | nil => simp [orientations]
  | cons d ds ih =>
    rw [orientations, orientations, List.map_append, List.reverse_append, ← ih, ← ih]
    rw [show -z+d = -(z-d) by omega, show -z-d = -(z+d) by omega]

def squares (ds : List Int) : Int := (ds.map fun d => d*d).sum

theorem sum_squares (ds : List Int) (z : Int) :
    squares (orientations ds z) = 2 ^ ds.length * (z*z + squares ds) := by
  induction ds generalizing z with
  | nil => simp [orientations, squares]
  | cons d ds ih =>
    have app (a b : List Int) : squares (a ++ b) = squares a + squares b := by
      simp [squares]
    rw [orientations, app, ih, ih, List.length_cons, Int.pow_succ]
    have h : squares (d :: ds) = d*d + squares ds := by simp [squares]
    rw [h]
    grind

/-- Squaring makes complementary orientations identical, so fixing one
block sign leaves both the mean and every paired squared score unchanged. -/
theorem paired (ds : List Int) (z : Int) :
    (orientations ds (-z)).map (fun x => x*x) =
    ((orientations ds z).map (fun x => x*x)).reverse := by
  rw [complement, List.map_reverse, List.map_map]
  simp [Function.comp_def, Int.neg_mul_neg]

theorem fix_one (ds : List Int) (d : Int) :
    squares (orientations ds d) = 2 ^ ds.length * squares (d :: ds) := by
  rw [sum_squares]
  simp [squares]

end Orientations
end Noetarium.Mathematics.FiniteCertificates.Reversal

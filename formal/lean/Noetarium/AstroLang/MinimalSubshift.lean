/-!
# Noetarium.AstroLang.MinimalSubshift

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of:
1. **Proposition 1 (`infinite_minimal_subshift_not_cf`):**
   Any infinite factor-closed language with no periodic power chain cannot
   satisfy the context-free pumping property. In celestial mechanics, ordered
   quasi-periodic orbits read through a finite partition generate infinite
   minimal subshifts whose factor languages lie strictly outside the
   context-free class.
2. **Historical Christoffel / Sturmian Astronomical Words:**
   Kernel-verified circular balance of the Babylonian Saros eclipse scheme
   `8-7-8-7-8` (`38` eclipse possibilities across `223` synodic months: `33`
   six-month and `5` five-month intervals) and the `19`-year Metonic leap-year
   cycle (`3, 6, 8, 11, 14, 17, 19`).
-/

namespace Noetarium.AstroLang.MinimalSubshift

section Proposition1

variable {α : Type}

/-- `u` is a contiguous factor (subword) of `w`. -/
def IsFactor (u w : List α) : Prop :=
  ∃ p s : List α, w = p ++ u ++ s

/-- A language `L` is factor-closed if every factor of a word in `L` belongs to `L`. -/
def FactorClosed (L : List α → Prop) : Prop :=
  ∀ u w : List α, L w → IsFactor u w → L u

/-- Repeat a list `n` times (`u^n`). -/
def repeatList (u : List α) : Nat → List α
  | 0 => []
  | n + 1 => u ++ repeatList u n

/-- Context-free pumping property (Bar-Hillel conclusion): there exists a pumping
    length `p` such that every word `z ∈ L` with `z.length ≥ p` splits as
    `u ++ v ++ w ++ x ++ y` with `v ++ x ≠ []` and all pumped words in `L`. -/
def SatisfiesCFPumping (L : List α → Prop) : Prop :=
  ∃ p : Nat, ∀ z : List α, L z → p ≤ z.length →
    ∃ u v w x y : List α,
      z = u ++ v ++ w ++ x ++ y ∧
      (v ≠ [] ∨ x ≠ []) ∧
      ∀ n : Nat, L (u ++ repeatList v n ++ w ++ repeatList x n ++ y)

/-- A language has unbounded word lengths (equivalent to infinity over a finite alphabet). -/
def UnboundedLength (L : List α → Prop) : Prop :=
  ∀ p : Nat, ∃ z : List α, L z ∧ p ≤ z.length

/-- Aperiodicity of the associated subshift: no nonempty word has all its powers in `L`. -/
def AperiodicPowers (L : List α → Prop) : Prop :=
  ∀ v : List α, v ≠ [] → ¬ (∀ n : Nat, L (repeatList v n))

theorem isFactor_middle_left (u a b c d : List α) :
    IsFactor a (u ++ a ++ b ++ c ++ d) := by
  refine ⟨u, b ++ c ++ d, ?_⟩
  simp [List.append_assoc]

theorem isFactor_middle_right (u a b c d : List α) :
    IsFactor c (u ++ a ++ b ++ c ++ d) := by
  refine ⟨u ++ a ++ b, d, ?_⟩
  simp [List.append_assoc]

/-- **Proposition 1 (`infinite_minimal_subshift_not_cf`):**
    No unbounded-length, factor-closed, aperiodic language satisfies the
    context-free pumping property. In particular, the factor language of every
    infinite minimal subshift is not context-free. -/
theorem infinite_minimal_subshift_not_cf
    (L : List α → Prop)
    (hfc : FactorClosed L)
    (hunb : UnboundedLength L)
    (haper : AperiodicPowers L) :
    ¬ SatisfiesCFPumping L := by
  rintro ⟨p, hpump⟩
  obtain ⟨z, hzL, hzlen⟩ := hunb p
  obtain ⟨u, v, w, x, y, _, hvx, hiter⟩ := hpump z hzL hzlen
  rcases hvx with hv | hx
  · apply haper v hv
    intro n
    exact hfc (repeatList v n) _ (hiter n)
      (isFactor_middle_left u (repeatList v n) w (repeatList x n) y)
  · apply haper x hx
    intro n
    exact hfc (repeatList x n) _ (hiter n)
      (isFactor_middle_right u (repeatList v n) w (repeatList x n) y)

end Proposition1

section HistoricalChristoffelWords

/-- Count occurrences of `1` in a binary list. -/
def countOnes (w : List Nat) : Nat :=
  w.foldl (fun acc b => acc + b) 0

/-- Extract circular window of length `len` starting at index `start` in `w`. -/
def circWindow (w : List Nat) (start len : Nat) : List Nat :=
  let dbl := w ++ w
  (dbl.drop start).take len

/-- Decidable check that a binary word `w` is circularly balanced at length `len`. -/
def isBalancedAt (w : List Nat) (len : Nat) : Bool :=
  let n := w.length
  let counts := (List.range n).map (fun i => countOnes (circWindow w i len))
  match counts with
  | [] => true
  | c :: cs =>
    let mn := cs.foldl Nat.min c
    let mx := cs.foldl Nat.max c
    mx - mn ≤ 1

/-- Decidable check that `w` is circularly balanced across all lengths `1 .. w.length - 1`. -/
def isCircularlyBalanced (w : List Nat) : Bool :=
  (List.range w.length).all (fun len => if len == 0 then true else isBalancedAt w len)

/-- Helper creating a Saros block of `k - 1` six-month intervals (`0`) followed by one
    five-month interval (`1`). -/
def sarosBlock (k : Nat) : List Nat :=
  List.replicate (k - 1) 0 ++ [1]

/-- The Babylonian Saros word `8-7-8-7-8` (`38` eclipse possibilities in `223` months). -/
def saros87878 : List Nat :=
  sarosBlock 8 ++ sarosBlock 7 ++ sarosBlock 8 ++ sarosBlock 7 ++ sarosBlock 8

/-- Total synodic months encoded by a Saros binary word (`0` = 6 months, `1` = 5 months). -/
def sarosMonths (w : List Nat) : Nat :=
  w.foldl (fun acc b => acc + if b == 1 then 5 else 6) 0

/-- The `19`-year Metonic calendar leap-year word (`1` at years `3, 6, 8, 11, 14, 17, 19`). -/
def metonic19 : List Nat :=
  (List.range 19).map (fun i =>
    let y := i + 1
    if y == 3 || y == 6 || y == 8 || y == 11 || y == 14 || y == 17 || y == 19 then 1 else 0)

theorem saros_87878_length : saros87878.length = 38 := by decide
theorem saros_87878_months : sarosMonths saros87878 = 223 := by decide
theorem saros_87878_five_month_count : countOnes saros87878 = 5 := by decide
theorem saros_87878_balanced : isCircularlyBalanced saros87878 = true := by decide

theorem metonic_19_length : metonic19.length = 19 := by decide
theorem metonic_19_leap_count : countOnes metonic19 = 7 := by decide
theorem metonic_19_balanced : isCircularlyBalanced metonic19 = true := by decide

end HistoricalChristoffelWords

end Noetarium.AstroLang.MinimalSubshift

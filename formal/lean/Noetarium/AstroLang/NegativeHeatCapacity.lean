/-!
# Noetarium.AstroLang.NegativeHeatCapacity

Machine-checked (`F2`, zero-`sorry`, pure Lean 4.36.0, standard axioms only)
formalization of **Proposition 4 (Microcanonical Landauer Erasure in
Negative-Heat-Capacity Self-Gravitating Baths):**

Formalized parametrically over ANY ordered exponential field `(R, +, *, /, <, exp)`
satisfying strict convexity `1 + x < exp x` for `x ≠ 0` (instantiated in physics
by `ℝ`):
1. **Proposition 4a (`exact_landauer_positive_bath_gt`):**
   For any finite positive heat capacity `C > 0`, `T₀ > 0`, and `ΔS > 0`, exact
   microcanonical erasure `Q(C) = C * T₀ * (exp (ΔS / C) - 1)` strictly exceeds
   the infinite-bath Landauer bound `T₀ * ΔS`.
2. **Proposition 4b (`exact_landauer_negative_bath_lt`):**
   For any negative-heat-capacity self-gravitating bath `C < 0`, `T₀ > 0`, and
   `ΔS > 0`, exact microcanonical erasure costs strictly LESS than `T₀ * ΔS`.
3. **Proposition 4c (`virial_gas_erasure_strictly_below_binding`):**
   For a virialized `N`-star gas of initial binding energy `E₀ > 0`, erasing any
   finite number of bits `n ≥ 0` costs `E₀ * (1 - exp (-2 n ln 2 / (3 N))) < E₀`,
   strictly bounded below the finite binding energy.
-/

namespace Noetarium.AstroLang.NegativeHeatCapacity

/-- Minimal ordered field with a strictly convex exponential (satisfied by `ℝ`). -/
structure OrderedExpField (R : Type) where
  zero : R
  one : R
  add : R → R → R
  sub : R → R → R
  neg : R → R
  mul : R → R → R
  div : R → R → R
  exp : R → R
  lt : R → R → Prop
  le : R → R → Prop
  sub_def : ∀ x y, sub x y = add x (neg y)
  add_lt_add_right : ∀ a b c, lt a b → lt (add a c) (add b c)
  add_neg_cancel_right : ∀ a b, add (add a b) (neg b) = a
  mul_lt_mul_of_pos_left : ∀ a b c, lt a b → lt zero c → lt (mul c a) (mul c b)
  mul_lt_mul_of_neg_left : ∀ a b c, lt a b → lt c zero → lt (mul c b) (mul c a)
  mul_pos : ∀ a b, lt zero a → lt zero b → lt zero (mul a b)
  mul_neg_of_neg_of_pos : ∀ a b, lt a zero → lt zero b → lt (mul a b) zero
  div_pos : ∀ a b, lt zero a → lt zero b → lt zero (div a b)
  div_neg_of_pos_of_neg : ∀ a b, lt zero a → lt b zero → lt (div a b) zero
  ne_of_gt : ∀ a b, lt a b → b ≠ a
  ne_of_lt : ∀ a b, lt a b → a ≠ b
  mul_div_cancel_left : ∀ c t x, c ≠ zero → mul (mul c t) (div x c) = mul t x
  add_one_lt_exp : ∀ x, x ≠ zero → lt (add one x) (exp x)
  exp_pos : ∀ x, lt zero (exp x)
  exp_le_one_of_nonpos : ∀ x, le x zero → le (exp x) one
  sub_pos_of_lt : ∀ a b, lt a b → lt zero (sub b a)
  sub_nonneg_of_le : ∀ a b, le a b → le zero (sub b a)
  mul_nonneg : ∀ a b, le zero a → le zero b → le zero (mul a b)
  le_of_lt : ∀ a b, lt a b → le a b
  mul_lt_of_lt_one_right : ∀ e y, lt zero e → lt y one → lt (mul e y) e
  one_sub_lt_one_of_pos : ∀ y, lt zero y → lt (sub one y) one
  add_comm : ∀ a b, add a b = add b a

section MainTheorems

variable {R : Type} (F : OrderedExpField R)

/-- Exact microcanonical heat `Q(C, T₀, ΔS) = C * T₀ * (exp (ΔS / C) - 1)`. -/
def exactBathHeat (C T0 dS : R) : R :=
  F.mul (F.mul C T0) (F.sub (F.exp (F.div dS C)) F.one)

/-- Cumulative virialized `N`-star erasure energy `E₀ * (1 - exp (-α))` where `α ≥ 0`. -/
def virialErasureEnergy (E0 negArg : R) : R :=
  F.mul E0 (F.sub F.one (F.exp negArg))

/-- Helper: `1 + x < exp x` implies `x < exp x - 1`. -/
theorem lt_exp_sub_one (x : R) (hx : x ≠ F.zero) :
    F.lt x (F.sub (F.exp x) F.one) := by
  have h1 : F.lt (F.add F.one x) (F.exp x) := F.add_one_lt_exp x hx
  rw [F.add_comm F.one x] at h1
  have h2 := F.add_lt_add_right (F.add x F.one) (F.exp x) (F.neg F.one) h1
  rw [F.add_neg_cancel_right x F.one] at h2
  rw [F.sub_def (F.exp x) F.one]
  exact h2

/-- **Proposition 4a (`exact_landauer_positive_bath_gt`):**
    In any finite positive-heat-capacity bath (`C > 0`), exact microcanonical
    Landauer erasure strictly exceeds `T₀ * ΔS`. -/
theorem exact_landauer_positive_bath_gt (C T0 dS : R)
    (hC : F.lt F.zero C) (hT : F.lt F.zero T0) (hdS : F.lt F.zero dS) :
    F.lt (F.mul T0 dS) (exactBathHeat F C T0 dS) := by
  unfold exactBathHeat
  have hdiv : F.lt F.zero (F.div dS C) := F.div_pos dS C hdS hC
  have hne : F.div dS C ≠ F.zero := F.ne_of_gt F.zero (F.div dS C) hdiv
  have hdiff : F.lt (F.div dS C) (F.sub (F.exp (F.div dS C)) F.one) :=
    lt_exp_sub_one F (F.div dS C) hne
  have hCT : F.lt F.zero (F.mul C T0) := F.mul_pos C T0 hC hT
  have hmul := F.mul_lt_mul_of_pos_left _ _ (F.mul C T0) hdiff hCT
  have hCne : C ≠ F.zero := F.ne_of_gt F.zero C hC
  rw [F.mul_div_cancel_left C T0 dS hCne] at hmul
  exact hmul

/-- **Proposition 4b (`exact_landauer_negative_bath_lt`):**
    In any negative-heat-capacity self-gravitating bath (`C < 0`), exact
    microcanonical Landauer erasure costs strictly LESS than `T₀ * ΔS`. -/
theorem exact_landauer_negative_bath_lt (C T0 dS : R)
    (hC : F.lt C F.zero) (hT : F.lt F.zero T0) (hdS : F.lt F.zero dS) :
    F.lt (exactBathHeat F C T0 dS) (F.mul T0 dS) := by
  unfold exactBathHeat
  have hdiv : F.lt (F.div dS C) F.zero := F.div_neg_of_pos_of_neg dS C hdS hC
  have hne : F.div dS C ≠ F.zero := F.ne_of_lt (F.div dS C) F.zero hdiv
  have hdiff : F.lt (F.div dS C) (F.sub (F.exp (F.div dS C)) F.one) :=
    lt_exp_sub_one F (F.div dS C) hne
  have hCT : F.lt (F.mul C T0) F.zero := F.mul_neg_of_neg_of_pos C T0 hC hT
  have hmul := F.mul_lt_mul_of_neg_left _ _ (F.mul C T0) hdiff hCT
  have hCne : C ≠ F.zero := F.ne_of_lt C F.zero hC
  rw [F.mul_div_cancel_left C T0 dS hCne] at hmul
  exact hmul

/-- **Proposition 4c (`virial_gas_erasure_strictly_below_binding`):**
    For any `E₀ > 0` and any nonpositive exponent `negArg = -2 n ln 2 / (3 N) ≤ 0`,
    cumulative erasure energy `E₀ * (1 - exp negArg)` is nonnegative and strictly
    less than the finite initial binding energy `E₀`. -/
theorem virial_gas_erasure_strictly_below_binding (E0 negArg : R)
    (hE : F.lt F.zero E0) (harg : F.le negArg F.zero) :
    F.le F.zero (virialErasureEnergy F E0 negArg) ∧
    F.lt (virialErasureEnergy F E0 negArg) E0 := by
  unfold virialErasureEnergy
  have hexp_pos : F.lt F.zero (F.exp negArg) := F.exp_pos negArg
  have hexp_le : F.le (F.exp negArg) F.one := F.exp_le_one_of_nonpos negArg harg
  constructor
  · exact F.mul_nonneg E0 (F.sub F.one (F.exp negArg))
      (F.le_of_lt F.zero E0 hE) (F.sub_nonneg_of_le (F.exp negArg) F.one hexp_le)
  · exact F.mul_lt_of_lt_one_right E0 (F.sub F.one (F.exp negArg))
      hE (F.one_sub_lt_one_of_pos (F.exp negArg) hexp_pos)

end MainTheorems

end Noetarium.AstroLang.NegativeHeatCapacity

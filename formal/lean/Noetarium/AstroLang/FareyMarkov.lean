/-!
# Noetarium.AstroLang.FareyMarkov

Machine-checked (`F2`, zero-`sorry`, pure Lean 4.36.0, standard axioms only)
formalization of:
1. **Farey Unimodularity and Mediant Preservation:**
   Adjacent Farey fractions `(a, b)` and `(c, d)` with `c*b - a*d = 1` generate
   unimodular left and right children around the mediant `(a+c)/(b+d)` and obey
   strict ordering `a/b < (a+c)/(b+d) < c/d`.
2. **Exact Farey Endpoint Convex-Mixture Identities:**
   For any rational slope `x = p/q` bracketed by Farey endpoints `l = a/b < r = c/d`,
   the cross-multiplied weights `w_L = (c*q - p*d)*b` and `w_R = (p*b - a*q)*d`
   over total denominator `W = q*(c*b - a*d)` sum identically to `W`, satisfy
   `w_L ≥ 0, w_R ≥ 0` on `[a/b, c/d]`, and reproduce the exact slope:
   `(w_L/W)*(a/b) + (w_R/W)*(c/d) = p/q` (in integer form:
   `(c*q - p*d)*a + (p*b - a*q)*c = p*(c*b - a*d)`).
3. **Press--Schechter White-Noise Borel vs. Cold Dark Matter Exclusion Theorem:**
   For every negative spectral index `n = p/q < 0` (`q > 0`, `p < 0`, covering
   the entire CDM regime `n ∈ (-3, 0)`) and every Banderier--Drmota critical-chain
   depth `k ≥ 1`, the Press--Schechter slope `-2 + (n + 3)/6 = (p - 9*q)/(6*q)`
   lies strictly below `-3/2`, while every finite-PCFG critical exponent
   `-1 - 1/2^k = -(2^k + 1)/2^k` satisfies `≥ -3/2`, proving exact exclusion
   `(p - 9*q) * 2^k ≠ -(2^k + 1) * (6*q)`, whereas white noise `p = 0` matches
   the Borel `k = 1` exponent `-3/2` identically.
-/

namespace Noetarium.AstroLang.FareyMarkov

section FareyUnimodular

/-- Left child unimodularity of a Farey pair: `(a, b)` and `(a + c, b + d)`. -/
theorem farey_mediant_left_unimodular (a b c d : Int) (h : c * b - a * d = 1) :
    (a + c) * b - a * (b + d) = 1 := by
  have h1 : (a + c) * b - a * (b + d) = c * b - a * d := by
    rw [Int.add_mul, Int.mul_add]
    omega
  rw [h1, h]

/-- Right child unimodularity of a Farey pair: `(a + c, b + d)` and `(c, d)`. -/
theorem farey_mediant_right_unimodular (a b c d : Int) (h : c * b - a * d = 1) :
    c * (b + d) - (a + c) * d = 1 := by
  have h1 : c * (b + d) - (a + c) * d = c * b - a * d := by
    rw [Int.mul_add, Int.add_mul]
    omega
  rw [h1, h]

/-- Strict mediant ordering `a/b < (a+c)/(b+d) < c/d` in exact cross-multiplied form. -/
theorem farey_mediant_strict_ordering (a b c d : Int) (h : c * b - a * d = 1) :
    a * (b + d) < (a + c) * b ∧ (a + c) * d < c * (b + d) := by
  have hL := farey_mediant_left_unimodular a b c d h
  have hR := farey_mediant_right_unimodular a b c d h
  omega

/-- Exact Farey convex-mixture weight sum:
    `w_L + w_R = q * (c*b - a*d)` where `w_L = (c*q - p*d)*b`, `w_R = (p*b - a*q)*d`. -/
theorem farey_convex_weights_sum (a b c d p q : Int) :
    (c * q - p * d) * b + (p * b - a * q) * d = q * (c * b - a * d) := by
  rw [Int.sub_mul, Int.sub_mul, Int.mul_sub]
  have hc1 : c * q * b = q * (c * b) := by
    rw [Int.mul_comm c q, Int.mul_assoc]
  have hc2 : p * d * b = p * b * d := by
    rw [Int.mul_assoc, Int.mul_comm d b, ← Int.mul_assoc]
  have hc3 : a * q * d = q * (a * d) := by
    rw [Int.mul_comm a q, Int.mul_assoc]
  rw [hc1, hc2, hc3]
  omega

/-- Exact Farey convex-mixture slope reproduction:
    `(w_L / W) * (a / b) + (w_R / W) * (c / d) = p / q` clears denominators identically to
    `(c*q - p*d)*a + (p*b - a*q)*c = p*(c*b - a*d)`. -/
theorem farey_convex_mixture_reproduces_slope (a b c d p q : Int) :
    (c * q - p * d) * a + (p * b - a * q) * c = p * (c * b - a * d) := by
  rw [Int.sub_mul, Int.sub_mul, Int.mul_sub]
  have h1 : c * q * a = a * q * c := by
    rw [Int.mul_comm c q, Int.mul_assoc, Int.mul_comm c a, ← Int.mul_assoc, Int.mul_comm q a]
  have h2 : p * d * a = p * (a * d) := by
    rw [Int.mul_assoc, Int.mul_comm d a]
  have h3 : p * b * c = p * (c * b) := by
    rw [Int.mul_assoc, Int.mul_comm b c]
  rw [h1, h2, h3]
  omega

/-- Nonnegativity of cross-multiplied Farey convex weights whenever `a/b ≤ p/q ≤ c/d`. -/
theorem farey_convex_weights_nonneg (a b c d p q : Int)
    (hb : 0 < b) (hd : 0 < d) (hL : a * q ≤ p * b) (hR : p * d ≤ c * q) :
    0 ≤ (c * q - p * d) * b ∧ 0 ≤ (p * b - a * q) * d := by
  constructor
  · exact Int.mul_nonneg (by omega) (by omega)
  · exact Int.mul_nonneg (by omega) (by omega)

end FareyUnimodular

section PressSchechterCDMExclusion

/-- White-noise cosmology (`n = 0`, i.e., `p = 0, q > 0`) matches the `k = 1` Borel
    critical exponent `-3/2` identically in cross-multiplied form:
    `(0 - 9*q) * 2^1 = -(2^1 + 1) * (6*q)`. -/
theorem press_schechter_white_noise_hits_borel (q : Int) :
    (0 - 9 * q) * ((2 : Int) ^ 1) = -(((2 : Int) ^ 1) + 1) * (6 * q) := by
  omega

/-- Helper: `2 ≤ 2^k` for every `k ≥ 1` in `Int`. -/
theorem two_le_two_pow (k : Nat) (hk : 1 ≤ k) : (2 : Int) ≤ (2 : Int) ^ k := by
  cases k with
  | zero => omega
  | succ m =>
      induction m with
      | zero => decide
      | succ j ih =>
          have h1 : (2 : Int) ≤ (2 : Int) ^ (j + 1) := ih (Nat.succ_le_succ (Nat.zero_le j))
          have h2 : (2 : Int) ^ (j + 2) = (2 : Int) ^ (j + 1) * 2 := by
            rw [Int.pow_succ]
          omega

/-- **Press--Schechter CDM Exclusion Theorem (`press_schechter_cdm_excludes_finite_pcfg`):**
    For every negative rational spectral index `n = p/q` (`p < 0`, `q > 0`, covering
    the entire CDM range `-3 < n < 0`) and every Banderier--Drmota critical chain
    depth `k ≥ 1`, the Press--Schechter slope `-2 + (n + 3)/6 = (p - 9*q)/(6*q)` is
    strictly less than the finite-PCFG critical exponent `-1 - 1/2^k = -(2^k + 1)/2^k`,
    hence strictly unequal in cross-multiplied form. -/
theorem press_schechter_cdm_excludes_finite_pcfg
    (p q : Int) (hp : p < 0) (hq : 0 < q) (k : Nat) (hk : 1 ≤ k) :
    (p - 9 * q) * ((2 : Int) ^ k) < -(((2 : Int) ^ k) + 1) * (6 * q) ∧
    (p - 9 * q) * ((2 : Int) ^ k) ≠ -(((2 : Int) ^ k) + 1) * (6 * q) := by
  have h2k : (2 : Int) ≤ (2 : Int) ^ k := two_le_two_pow k hk
  have hpow_pos : (0 : Int) < (2 : Int) ^ k := by omega
  -- Exact identity: RHS - LHS = 3*q*(2^k - 2) - p*2^k > 0!
  have hdiff :
      -(((2 : Int) ^ k) + 1) * (6 * q) - (p - 9 * q) * ((2 : Int) ^ k) =
      3 * q * (((2 : Int) ^ k) - 2) + (-p) * ((2 : Int) ^ k) := by
    have e1 : -(((2 : Int) ^ k) + 1) * (6 * q) =
        -((2 : Int) ^ k) * (6 * q) - 6 * q := by
      rw [Int.neg_add, Int.add_mul, Int.neg_mul, Int.neg_mul, Int.one_mul]
      omega
    have e2 : (p - 9 * q) * ((2 : Int) ^ k) =
        p * ((2 : Int) ^ k) - (9 * q) * ((2 : Int) ^ k) := Int.sub_mul _ _ _
    have e3 : 3 * q * (((2 : Int) ^ k) - 2) =
        (3 * q) * ((2 : Int) ^ k) - 6 * q := by
      rw [Int.mul_sub]
      omega
    have c1 : -((2 : Int) ^ k) * (6 * q) = -((6 * q) * ((2 : Int) ^ k)) := by
      rw [Int.neg_mul, Int.mul_comm ((2 : Int) ^ k) (6 * q)]
    have c2 : (9 * q) * ((2 : Int) ^ k) - (6 * q) * ((2 : Int) ^ k) =
        (3 * q) * ((2 : Int) ^ k) := by
      rw [← Int.sub_mul]
      have : 9 * q - 6 * q = 3 * q := by omega
      rw [this]
    have c3 : (-p) * ((2 : Int) ^ k) = -(p * ((2 : Int) ^ k)) := Int.neg_mul _ _
    rw [e1, e2, e3, c1, c3]
    omega
  have hterm1 : (0 : Int) ≤ 3 * q * (((2 : Int) ^ k) - 2) :=
    Int.mul_nonneg (by omega) (by omega)
  have hterm2 : (0 : Int) < (-p) * ((2 : Int) ^ k) :=
    Int.mul_pos (by omega) hpow_pos
  have hlt : (p - 9 * q) * ((2 : Int) ^ k) < -(((2 : Int) ^ k) + 1) * (6 * q) := by
    omega
  exact ⟨hlt, Int.ne_of_lt hlt⟩

end PressSchechterCDMExclusion

end Noetarium.AstroLang.FareyMarkov

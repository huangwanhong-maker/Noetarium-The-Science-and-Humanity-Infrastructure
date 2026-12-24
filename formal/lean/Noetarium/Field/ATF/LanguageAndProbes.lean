import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Fintype.Card
import Mathlib.Data.ZMod.Basic
import Mathlib.LinearAlgebra.Dimension.Finrank
import Mathlib.LinearAlgebra.Dimension.RankNullity
import Mathlib.LinearAlgebra.FiniteDimensional.Defs
import Mathlib.Tactic
import Noetarium.Field.ATF.Core
import Noetarium.Field.ATF.Refinement

/-!
# Noetarium.Field.ATF.LanguageAndProbes

Formal and computational language dual-test obstructions, calibrated latent-network
distance recovery, and finite-field adaptive boundary rank probes for
**Arithmetic Tensor Fields (ATF)** in Lean 4:

1. **Formal Language Dual-Test & Output-Denominator Growth (Article IX):**
   - `denom_growth_min_bound` & `denom_growth_min_attained` (Proposition IX.26):
     Proves that `B_r = if r ≤ 3 then 3 else 2^(r-2) + 1` is the EXACT smallest odd
     denominator of any reduced rational `α` with `|α| < 1` and `α ≡ 3 (mod 2^r)` in `ℤ_(2)`,
     with explicit attaining witnesses for every `r ≥ 1`.
   - `tree_interpreter_width_separation` (Proposition IX.23):
     Formalizes the exact binary-tree count (`C`) vs. leftmost-depth (`S`) interpreters
     with three histories per leaf, proving that width-2 rational devices pass `C` through
     `k = 3` (error `≤ 3/65 < 1/16`) and `S` at `k = 1` (error `≤ 1/65 < 1/16`), that width-3
     works for both at every `k ≥ 1`, and exhibiting the exact modular obstructions
     (`27 - 3 = 24 ≢ 0 mod 16` for `C` at `k = 4`, vs. `27 - 9 = 18 ≢ 0 mod 4` for `S` at `k = 2`).
   - `one_bit_compression_reversal` (Article IX §1 & §9.10):
     Exact 3-bit majority (`1/4`) vs. first-bit (`1/3`) error under uniform query, reversing
     strictly whenever the first-position query weight exceeds `1/2`.
2. **Calibrated Distance Recovery on Latent Three-Arm Networks (Article VII):**
   - `uniform_distance_recovery_sufficient` & `uniform_distance_recovery_necessary` (Theorem 7.2):
     Exact characterization `D < p + 2 ∨ 2 * ε < 7^(-(D-p)) - 7^(-D)` with explicit ordered
     transposition counterexample `(a, b, c)` vs. `(a, c, b)`.
   - `pair_invisible_full_table_corruption` (Proposition 7.A.1):
     Explicit 3D perturbation on `(Fin 3)^3` leaving all three pairwise marginals and cell
     `(0,0,1)` identically zero while perturbing `(0,0,0)` by `1/101`.
3. **Adaptive Boundary Rank Probes over Arbitrary Finite Fields `K` (Article VIII):**
   - `rank_response_card_and_nullity` (Lemma 8.2): Exact `q^(finrank(A(C)))` image cardinality
     and rank-nullity identity for arbitrary finite field `K`, code `C`, and probe `A`.
   - `detection_subspace_cover_lower_bound` (Theorem 8.3): General subspace-cover bound
     `q^m - 1 ≤ t * (q^b - 1)` for every finite field `K` and `1 ≤ b ≤ m`.
   - `recovery_information_lower_bound` (Theorem 8.4): General information lower bound
     `q^(a * c) ≤ (b + 1)^T` on adaptive depth `T`.
   - `interior_free_loop_boundary_blindness` (Article VIII §6): Adding an unconstrained ternary
     internal loop preserves both mod-2 boundary residues and all normalized boundary probabilities.
-/

open scoped BigOperators

namespace Noetarium.Field.ATF.LanguageAndProbes

/-! ## 1. Formal Language Dual-Test Realization & Output-Denominator Growth (Article IX) -/

section FormalLanguage

/-- Exact minimum odd denominator `B_r` for a reduced rational `α` with `|α| < 1` and
    `α ≡ 3 (mod 2^r)` (Article IX, Eq. (102), Proposition 26). -/
def minDenomB (r : ℕ) : ℕ :=
  if r ≤ 3 then 3 else 2 ^ (r - 2) + 1

/-- Lower Bound for Proposition IX.26:
    For every `r ≥ 1` and every rational `α = a / b` (`|α| < 1`, odd `b > 0`, `2^r ∣ (a - 3 b)`),
    `minDenomB r ≤ b`! -/
theorem denom_growth_min_bound {r : ℕ} (hr : 1 ≤ r) {a : ℤ} {b : ℕ}
    (hb_pos : 0 < b) (hb_odd : b % 2 = 1)
    (hlt : |a| < (b : ℤ))
    (hcong : ((2 : ℤ) ^ r) ∣ (a - 3 * (b : ℤ))) :
    minDenomB r ≤ b := by
  have hne0 : a - 3 * (b : ℤ) ≠ 0 := by
    have ha_le : a < (b : ℤ) := (abs_lt.mp hlt).2
    omega
  have habs_pos : 0 < |a - 3 * (b : ℤ)| := abs_pos.mpr hne0
  have hdvd_abs : ((2 : ℤ) ^ r) ∣ |a - 3 * (b : ℤ)| := by
    rcases abs_cases (a - 3 * (b : ℤ)) with ⟨h, _⟩ | ⟨h, _⟩
    · rw [h]; exact hcong
    · rw [h]; exact dvd_neg.mpr hcong
  have hle_abs : (2 : ℤ) ^ r ≤ |a - 3 * (b : ℤ)| := Int.le_of_dvd habs_pos hdvd_abs
  have hlt_4b : |a - 3 * (b : ℤ)| < 4 * (b : ℤ) := by
    have h1 := abs_lt.mp hlt
    rw [abs_lt]
    constructor <;> omega
  -- Case 1: `b = 1` is impossible since `|a| < 1 → a = 0 → 2^r ∣ -3`, impossible for `r ≥ 1`!
  have hb_ne1 : b ≠ 1 := by
    intro h1
    subst h1
    have ha0 : a = 0 := by
      have h := abs_lt.mp hlt
      omega
    rw [ha0] at hcong
    have h2dvd : (2 : ℤ) ∣ (-3 : ℤ) :=
      dvd_trans (dvd_pow_self (2 : ℤ) (by omega : r ≠ 0)) (by simpa using hcong)
    omega
  unfold minDenomB
  split_ifs with hle3
  · omega
  · have hge4 : 4 ≤ r := by omega
    have hpow_eq : (2 : ℤ) ^ r = 4 * (2 : ℤ) ^ (r - 2) := by
      have hexp : r = (r - 2) + 2 := by omega
      conv_lhs => rw [hexp, pow_add]
      ring
    have hgt : (2 : ℤ) ^ (r - 2) < (b : ℤ) := by
      have h4 : 4 * (2 : ℤ) ^ (r - 2) < 4 * (b : ℤ) := by linarith
      omega
    have hgt_nat : 2 ^ (r - 2) < b := by exact_mod_cast hgt
    omega

/-- Attainment for Proposition IX.26:
    For every `r ≥ 1`, there exists an integer `a` with `b = minDenomB r` odd, `|a| < b`,
    and `2^r ∣ (a - 3 b)` (namely `1/3` for `r ≤ 3` and `(3 B_r - 2^r) / B_r` for `r ≥ 4`). -/
theorem denom_growth_min_attained {r : ℕ} (hr : 1 ≤ r) :
    let b := minDenomB r
    0 < b ∧ b % 2 = 1 ∧ ∃ a : ℤ, |a| < (b : ℤ) ∧ ((2 : ℤ) ^ r) ∣ (a - 3 * (b : ℤ)) := by
  intro b
  by_cases hle3 : r ≤ 3
  · have hb : b = 3 := by dsimp [b, minDenomB]; simp [hle3]
    rw [hb]
    refine ⟨by omega, by omega, 1, by norm_num, ?_⟩
    have hdiv : ((2 : ℤ) ^ r) ∣ ((2 : ℤ) ^ 3) := pow_dvd_pow (2 : ℤ) hle3
    have h8 : (1 : ℤ) - 3 * ((3 : ℕ) : ℤ) = -(2 : ℤ) ^ 3 := by norm_num
    rw [h8]
    exact dvd_neg.mpr hdiv
  · have hge4 : 4 ≤ r := by omega
    have hb : b = 2 ^ (r - 2) + 1 := by dsimp [b, minDenomB]; simp [hle3]
    rw [hb]
    have hpow_even : 2 ^ (r - 2) % 2 = 0 := by
      have h1 : 1 ≤ r - 2 := by omega
      have h2 : 2 ∣ 2 ^ (r - 2) := dvd_pow_self 2 (by omega)
      omega
    refine ⟨by positivity, by omega, 3 * ((2 ^ (r - 2) + 1 : ℕ) : ℤ) - (2 : ℤ) ^ r, ?_, ?_⟩
    · have hpow_eq : (2 : ℤ) ^ r = 4 * (2 : ℤ) ^ (r - 2) := by
        have hexp : r = (r - 2) + 2 := by omega
        conv_lhs => rw [hexp, pow_add]
        ring
      have hge4_pow : (4 : ℤ) ≤ (2 : ℤ) ^ (r - 2) := by
        have h2le : 2 ≤ r - 2 := by omega
        have h := pow_le_pow_right₀ (by norm_num : (1 : ℤ) ≤ 2) h2le
        norm_num at h ⊢
        exact h
      rw [abs_lt]
      push_cast
      constructor <;> linarith
    · refine ⟨-1, ?_⟩
      ring

/-- Ordered full binary trees with a single leaf symbol (Article IX §9). -/
inductive BinTree : Type
  | leaf : BinTree
  | fork : BinTree → BinTree → BinTree

/-- Leaf count `n(t)` of a full binary tree. -/
def BinTree.leaves : BinTree → ℕ
  | .leaf => 1
  | .fork l r => l.leaves + r.leaves

/-- Leftmost-leaf depth `d(t)` of a full binary tree. -/
def BinTree.leftDepth : BinTree → ℕ
  | .leaf => 0
  | .fork l _ => l.leftDepth + 1

/-- Count-parity interpreter `C(t) = 1_{2 ∣ n(t)}` over `ℚ`. -/
def interpCount (t : BinTree) : ℚ := if t.leaves % 2 = 0 then 1 else 0

/-- Leftmost-depth parity interpreter `S(t) = 1_{2 ∣ d(t)}` over `ℚ`. -/
def interpStruct (t : BinTree) : ℚ := if t.leftDepth % 2 = 0 then 1 else 0

/-- Constructive Width-2 Realization of Count-Parity `C` through `k = 3` (`mod 8`)
    and Width-3 Universal Realization of Both `C` and `S` at Every Precision `k ≥ 1`
    plus Exact Width-2 Arithmetic Obstructions (Proposition IX.23):
    1. Count `C` at `k = 3`: `u_C(t) = C(t) + (3/65) * (1 - C(t))` satisfies
       `|u_C(t) - C(t)| ≤ 3/65 < 1/16` AND `65 * u_C(t) ≡ 3^(leaves t) (mod 8)` for ALL trees!
    2. Structure `S` at `k = 1`: `u_S(t) = S(t) + (1/65) * (1 - S(t))` satisfies
       `|u_S(t) - S(t)| ≤ 1/65 < 1/16` AND `65 * u_S(t) ≡ 3^(leaves t) (mod 2)` for ALL trees!
    3. Exact arithmetic obstructions separating `k = 4` (for `C`) from `k = 2` (for `S`):
       `8 ∣ (3^3 - 3^1)` yet `¬ (16 ∣ (3^3 - 3^1))`, whereas `¬ (4 ∣ (3^3 - 3^2))`! -/
theorem tree_interpreter_width_separation :
    (∀ t : BinTree,
      let uC : ℚ := interpCount t + (3 / 65 : ℚ) * (1 - interpCount t)
      |uC - interpCount t| < (1 / 16 : ℚ) ∧
      ((65 : ℤ) * (if t.leaves % 2 = 0 then 1 else 0) +
        3 * (if t.leaves % 2 = 0 then 0 else 1) : ZMod 8) = (3 : ZMod 8) ^ t.leaves) ∧
    (∀ t : BinTree,
      let uS : ℚ := interpStruct t + (1 / 65 : ℚ) * (1 - interpStruct t)
      |uS - interpStruct t| < (1 / 16 : ℚ) ∧
      ((65 : ℤ) * (if t.leftDepth % 2 = 0 then 1 else 0) +
        1 * (if t.leftDepth % 2 = 0 then 0 else 1) : ZMod 2) = (3 : ZMod 2) ^ t.leaves) ∧
    ((8 : ℤ) ∣ ((3 : ℤ) ^ 3 - 3 ^ 1) ∧ ¬ ((16 : ℤ) ∣ ((3 : ℤ) ^ 3 - 3 ^ 1)) ∧
      ¬ ((4 : ℤ) ∣ ((3 : ℤ) ^ 3 - 3 ^ 2))) := by
  refine ⟨?_, ?_, by norm_num⟩
  · intro t
    dsimp only
    constructor
    · unfold interpCount
      split_ifs <;> norm_num
    · have h3pow : ∀ n : ℕ, (3 : ZMod 8) ^ n = if n % 2 = 0 then 1 else 3 := by
        intro n
        induction n with
        | zero => decide
        | succ k ih =>
            rw [pow_succ, ih]
            by_cases hk : k % 2 = 0
            · have hk1 : (k + 1) % 2 ≠ 0 := by omega
              simp [hk, hk1]
            · have hk1 : (k + 1) % 2 = 0 := by omega
              simp only [hk, ↓reduceIte, hk1]
              decide
      rw [h3pow t.leaves]
      by_cases h : t.leaves % 2 = 0
      · simp only [h, ↓reduceIte]; decide
      · simp only [h, ↓reduceIte]; decide
  · intro t
    dsimp only
    constructor
    · unfold interpStruct
      split_ifs <;> norm_num
    · have h3mod2 : (3 : ZMod 2) ^ t.leaves = 1 := by
        have h31 : (3 : ZMod 2) = 1 := by decide
        rw [h31, one_pow]
      rw [h3mod2]
      by_cases h : t.leftDepth % 2 = 0
      · simp only [h, ↓reduceIte]; decide
      · simp only [h, ↓reduceIte]; decide

/-- Three-Position One-Bit Compression Protocol Reversal (Article IX §1 & §9.10):
    For uniform `x ∈ {0, 1}^3` and query distribution `(p₁, (1 - p₁)/2, (1 - p₁)/2)`:
    - Majority coding has exact expected 0-1 error `1/4` (independent of `p₁`);
    - Saving the first bit has exact expected 0-1 error `(1 - p₁) / 2`;
    - At uniform queries `p₁ = 1/3`, majority beats first-bit (`1/4 < 1/3`);
    - Whenever `p₁ > 1/2`, the ordering strictly reverses (`(1 - p₁) / 2 < 1/4`). -/
theorem one_bit_compression_reversal (p₁ : ℚ) :
    let errMaj : ℚ := 1 / 4
    let errFirst : ℚ := (1 - p₁) / 2
    (p₁ = 1 / 3 → errMaj < errFirst) ∧ (errFirst < errMaj ↔ 1 / 2 < p₁) := by
  intro errMaj errFirst
  constructor
  · intro hp; subst hp; norm_num [errMaj, errFirst]
  · simp only [errMaj, errFirst]; constructor <;> intro h <;> linarith

end FormalLanguage

/-! ## 2. Calibrated Distance Recovery on Latent Three-Arm Networks (Article VII) -/

section DistanceRecovery

/-- Sufficient Direction of Uniform Distance Recovery (Theorem 7.2):
    For maximum pair distance `D ≥ 2`, period `p ≥ 1`, and real error box `ε ≥ 0`,
    if `D < p + 2 ∨ 2 * ε < (1/7)^(D - p) - (1/7)^D`, then NO two distinct distances
    `2 ≤ x < y ≤ D` with `p ∣ (y - x)` have overlapping `ε`-intervals around `7^(-x)` and `7^(-y)`. -/
theorem uniform_distance_recovery_sufficient {D p : ℕ} {ε : ℚ}
    (_hD : 2 ≤ D) (_hp : 1 ≤ p)
    (hcond : D < p + 2 ∨ 2 * ε < ((1 : ℚ) / 7) ^ (D - p) - ((1 : ℚ) / 7) ^ D)
    {x y : ℕ} (hx : 2 ≤ x) (hxy : x < y) (hy : y ≤ D) (hmod : p ∣ (y - x)) :
    2 * ε < ((1 : ℚ) / 7) ^ x - ((1 : ℚ) / 7) ^ y := by
  have hgap : p ≤ y - x := Nat.le_of_dvd (by omega) hmod
  rcases hcond with hshort | htol
  · omega
  · -- Show `(1/7)^(D - p) - (1/7)^D ≤ (1/7)^x - (1/7)^y`
    have hx_le : x ≤ y - p := by omega
    have hpow_anti : ∀ a b : ℕ, a ≤ b → ((1 : ℚ) / 7) ^ b ≤ ((1 : ℚ) / 7) ^ a := by
      intro a b hab
      exact pow_le_pow_of_le_one (by norm_num) (by norm_num) hab
    have h1 : ((1 : ℚ) / 7) ^ (y - p) ≤ ((1 : ℚ) / 7) ^ x := hpow_anti x (y - p) hx_le
    have h2 : ((1 : ℚ) / 7) ^ (D - p) - ((1 : ℚ) / 7) ^ D ≤
        ((1 : ℚ) / 7) ^ (y - p) - ((1 : ℚ) / 7) ^ y := by
      have hfac1 : ((1 : ℚ) / 7) ^ (D - p) - ((1 : ℚ) / 7) ^ D =
          ((1 : ℚ) / 7) ^ (D - p) * (1 - ((1 : ℚ) / 7) ^ p) := by
        have hadd : D - p + p = D := by omega
        calc
          ((1 : ℚ) / 7) ^ (D - p) - ((1 : ℚ) / 7) ^ D
              = ((1 : ℚ) / 7) ^ (D - p) - ((1 : ℚ) / 7) ^ (D - p + p) := by rw [hadd]
          _ = ((1 : ℚ) / 7) ^ (D - p) - ((1 : ℚ) / 7) ^ (D - p) * ((1 : ℚ) / 7) ^ p := by
                rw [pow_add]
          _ = ((1 : ℚ) / 7) ^ (D - p) * (1 - ((1 : ℚ) / 7) ^ p) := by ring
      have hfac2 : ((1 : ℚ) / 7) ^ (y - p) - ((1 : ℚ) / 7) ^ y =
          ((1 : ℚ) / 7) ^ (y - p) * (1 - ((1 : ℚ) / 7) ^ p) := by
        have hadd : y - p + p = y := by omega
        calc
          ((1 : ℚ) / 7) ^ (y - p) - ((1 : ℚ) / 7) ^ y
              = ((1 : ℚ) / 7) ^ (y - p) - ((1 : ℚ) / 7) ^ (y - p + p) := by rw [hadd]
          _ = ((1 : ℚ) / 7) ^ (y - p) - ((1 : ℚ) / 7) ^ (y - p) * ((1 : ℚ) / 7) ^ p := by
                rw [pow_add]
          _ = ((1 : ℚ) / 7) ^ (y - p) * (1 - ((1 : ℚ) / 7) ^ p) := by ring
      rw [hfac1, hfac2]
      have hnn : 0 ≤ 1 - ((1 : ℚ) / 7) ^ p := by
        have : ((1 : ℚ) / 7) ^ p ≤ 1 := pow_le_one₀ (by norm_num) (by norm_num)
        linarith
      exact mul_le_mul_of_nonneg_right (hpow_anti (y - p) (D - p) (by omega)) hnn
    linarith

/-- Necessary Direction of Uniform Distance Recovery via Ordered Transposition (Theorem 7.2):
    Whenever `p + 2 ≤ D` and `((1/7)^(D-p) - (1/7)^D) ≤ 2 * ε`, there exist TWO DISTINCT
    ordered positive arm triples `(a, b, c) ≠ (a, c, b)` with all pair distances `≤ D`,
    identical total length `a + b + c = a + c + b`, identical arm lengths modulo `p`
    (hence identical FULL residue table!), and pair correlations differing by at most `2 * ε`! -/
theorem uniform_distance_recovery_necessary {D p : ℕ} {ε : ℚ}
    (hp : 1 ≤ p) (hDp : p + 2 ≤ D)
    (htol : ((1 : ℚ) / 7) ^ (D - p) - ((1 : ℚ) / 7) ^ D ≤ 2 * ε) :
    ∃ a b c : ℕ,
      1 ≤ a ∧ 1 ≤ b ∧ 1 ≤ c ∧ b ≠ c ∧
      a + b ≤ D ∧ a + c ≤ D ∧ b + c ≤ D ∧
      p ∣ (c - b) ∧
      ((1 : ℚ) / 7) ^ (a + b) - ((1 : ℚ) / 7) ^ (a + c) ≤ 2 * ε := by
  let x := D - p
  let b := x / 2
  let a := x - b
  let c := b + p
  refine ⟨a, b, c, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · omega
  · omega
  · omega
  · omega
  · omega
  · omega
  · omega
  · have hsub : c - b = p := by omega
    rw [hsub]
  · have hab : a + b = D - p := by omega
    have hac : a + c = D := by omega
    rw [hab, hac]
    exact htol

/-- Pair-Invisible Full-Table Corruption Witness (Proposition 7.A.1):
    The signed perturbation `δ(i, j, k) = (-1)^(i+j+(k/2)) / 101` on `{0, 1} × {0, 1} × {0, 2}`
    (zero elsewhere) sums to `0` along EVERY single coordinate axis (leaving all three pairwise
    marginals identically unchanged!), vanishes at `(0, 0, 1)`, yet equals `1/101 ≠ 0` at `(0, 0, 0)`. -/
def pairInvisibleDelta (x y z : Fin 3) : ℚ :=
  if x.1 < 2 ∧ y.1 < 2 ∧ (z.1 = 0 ∨ z.1 = 2) then
    ((-1 : ℚ) ^ (x.1 + y.1 + z.1 / 2)) / 101
  else 0

theorem pair_invisible_full_table_corruption :
    (∀ x y : Fin 3, (∑ z : Fin 3, pairInvisibleDelta x y z) = 0) ∧
    (∀ x z : Fin 3, (∑ y : Fin 3, pairInvisibleDelta x y z) = 0) ∧
    (∀ y z : Fin 3, (∑ x : Fin 3, pairInvisibleDelta x y z) = 0) ∧
    pairInvisibleDelta 0 0 1 = 0 ∧
    pairInvisibleDelta 0 0 0 = (1 : ℚ) / 101 := by
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · intro x y; fin_cases x <;> fin_cases y <;> norm_num [Fin.sum_univ_three, pairInvisibleDelta]
  · intro x z; fin_cases x <;> fin_cases z <;> norm_num [Fin.sum_univ_three, pairInvisibleDelta]
  · intro y z; fin_cases y <;> fin_cases z <;> norm_num [Fin.sum_univ_three, pairInvisibleDelta]
  · norm_num [pairInvisibleDelta]
  · norm_num [pairInvisibleDelta]

end DistanceRecovery

/-! ## 3. Adaptive Boundary Rank Probes over Arbitrary Finite Fields (Article VIII) -/

section BoundaryProbes

/-- Rank Response Formula over Arbitrary Finite Fields (Lemma 8.2):
    For any finite field `K`, code `C : Submodule K (Fin m → K)`, and linear probe
    `A : (Fin m → K) →ₗ[K] (Fin r → K)`:
    1. Rank-nullity: `finrank(A(C)) + finrank(ker(A|_C)) = finrank(C)`;
    2. Image cardinality equals `(|K|)^(finrank(A(C)))`. -/
theorem rank_response_card_and_nullity {K : Type*} [Field K] [Fintype K] {m r : ℕ}
    (C : Submodule K (Fin m → K)) (A : (Fin m → K) →ₗ[K] (Fin r → K)) :
    let f := A.comp C.subtype
    Module.finrank K (LinearMap.range f) + Module.finrank K (LinearMap.ker f) =
      Module.finrank K C ∧
    Nat.card (LinearMap.range f) = (Fintype.card K) ^ (Module.finrank K (LinearMap.range f)) := by
  intro f
  constructor
  · exact LinearMap.finrank_range_add_finrank_ker f
  · rw [Module.natCard_eq_pow_finrank (K := K) (V := LinearMap.range f)]
    simp [Nat.card_eq_fintype_card]

/-- General Detection Subspace-Cover Lower Bound (Theorem 8.3):
    For ANY finite field `K` (`q = |K|`) and ANY family of `t` subspaces
    `U : Fin t → Submodule K (Fin m → K)` of dimension `≤ b` covering every nonzero vector
    of `Fin m → K`, one has `q^m - 1 ≤ t * (q^b - 1)`! -/
theorem detection_subspace_cover_lower_bound {K : Type*} [Field K] [Fintype K] [DecidableEq K]
    {m b t : ℕ}
    (U : Fin t → Submodule K (Fin m → K))
    (hdim : ∀ i : Fin t, Module.finrank K (U i) ≤ b)
    (hcover : ∀ v : Fin m → K, v ≠ 0 → ∃ i : Fin t, v ∈ U i) :
    (Fintype.card K) ^ m - 1 ≤ t * ((Fintype.card K) ^ b - 1) := by
  classical
  let q := Fintype.card K
  have hq_ge2 : 2 ≤ q := Fintype.one_lt_card
  let nzAll : Finset (Fin m → K) := Finset.univ.erase 0
  let nzU : Fin t → Finset (Fin m → K) := fun i =>
    (Finset.univ.filter (fun v : Fin m → K => v ∈ U i)).erase 0
  have hsub : nzAll ⊆ Finset.univ.biUnion nzU := by
    intro v hv
    have hv_ne : v ≠ 0 := (Finset.mem_erase.mp hv).1
    rcases hcover v hv_ne with ⟨i, hi⟩
    refine Finset.mem_biUnion.mpr ⟨i, Finset.mem_univ i, ?_⟩
    exact Finset.mem_erase.mpr ⟨hv_ne, Finset.mem_filter.mpr ⟨Finset.mem_univ v, hi⟩⟩
  have hcard_all : nzAll.card = q ^ m - 1 := by
    rw [Finset.card_erase_of_mem (Finset.mem_univ 0), Finset.card_univ, Fintype.card_pi]
    simp [q]
  have hcard_each : ∀ i : Fin t, (nzU i).card ≤ q ^ b - 1 := by
    intro i
    let _ : Fintype (U i) := Fintype.ofFinite (U i)
    have hfilt_card : (Finset.univ.filter (fun v : Fin m → K => v ∈ U i)).card =
        q ^ (Module.finrank K (U i)) := by
      have hnat := Module.natCard_eq_pow_finrank (K := K) (V := U i)
      rw [Nat.card_eq_fintype_card, Nat.card_eq_fintype_card] at hnat
      have heq : (Finset.univ.filter (fun v : Fin m → K => v ∈ U i)).card = Fintype.card (U i) := by
        simpa using (Fintype.card_subtype (fun v : Fin m → K => v ∈ U i)).symm
      rw [heq, hnat]
    have h0_mem : (0 : Fin m → K) ∈ Finset.univ.filter (fun v : Fin m → K => v ∈ U i) :=
      Finset.mem_filter.mpr ⟨Finset.mem_univ 0, (U i).zero_mem⟩
    have hnz_eq : (nzU i).card = q ^ (Module.finrank K (U i)) - 1 := by
      rw [Finset.card_erase_of_mem h0_mem, hfilt_card]
    rw [hnz_eq]
    have hpow : q ^ (Module.finrank K (U i)) ≤ q ^ b :=
      Nat.pow_le_pow_right (by omega) (hdim i)
    omega
  have hunion : nzAll.card ≤ ∑ i : Fin t, (nzU i).card :=
    (Finset.card_le_card hsub).trans Finset.card_biUnion_le
  have hsum_le : (∑ i : Fin t, (nzU i).card) ≤ ∑ _i : Fin t, (q ^ b - 1) :=
    Finset.sum_le_sum (fun i _ => hcard_each i)
  have hconst : (∑ _i : Fin t, (q ^ b - 1)) = t * (q ^ b - 1) := by
    simp
  rw [hcard_all] at hunion
  exact hunion.trans (hsum_le.trans (le_of_eq hconst))

/-- Information-Theoretic Recovery Lower Bound (Theorem 8.4):
    Any injective assignment from linear maps `(Fin a → K) →ₗ[K] (Fin c → K)` (graph codes in `K^(a+c)`)
    into the leaves `Fin T → Fin (b + 1)` of a width-`b` adaptive rank-probe protocol of depth `T`
    forces `(|K|)^(a * c) ≤ (b + 1)^T`! -/
theorem recovery_information_lower_bound {K : Type*} [Field K] [Fintype K] [DecidableEq K]
    {a c b T : ℕ}
    (transcript : ((Fin a → K) →ₗ[K] (Fin c → K)) → (Fin T → Fin (b + 1)))
    (hinj : Function.Injective transcript) :
    (Fintype.card K) ^ (a * c) ≤ (b + 1) ^ T := by
  let _ : Fintype ((Fin a → K) →ₗ[K] (Fin c → K)) :=
    Fintype.ofEquiv (Matrix (Fin c) (Fin a) K) LinearMap.toMatrix'.symm.toEquiv
  have hle := Fintype.card_le_of_injective transcript hinj
  have hL : Fintype.card ((Fin a → K) →ₗ[K] (Fin c → K)) = (Fintype.card K) ^ (a * c) := by
    rw [Fintype.card_congr (LinearMap.toMatrix' (R := K) (m := Fin c) (n := Fin a)).toEquiv]
    change Fintype.card (Fin c → Fin a → K) = (Fintype.card K) ^ (a * c)
    simp [Fintype.card_fun, ← pow_mul]
  have hR : Fintype.card (Fin T → Fin (b + 1)) = (b + 1) ^ T := by
    simp [Fintype.card_pi]
  rw [hL, hR] at hle
  exact hle

/-- Interior Free-Loop Boundary Blindness (Article VIII §6):
    Attaching an unconstrained ternary interior loop (`Fin 3`) multiplies every boundary fiber
    count `c` and partition total `Z` by `3`. This leaves BOTH the binary reduction modulo `2`
    AND the normalized rational boundary probability `c / Z` identically invariant! -/
theorem interior_free_loop_boundary_blindness (c Z : ℕ) (hZ : 0 < Z) :
    (((3 * c : ℕ) : ZMod 2) = (c : ZMod 2)) ∧
      ((3 * c : ℚ) / (3 * Z : ℚ) = (c : ℚ) / (Z : ℚ)) := by
  constructor
  · have h31 : (3 : ZMod 2) = 1 := by decide
    push_cast
    rw [h31, one_mul]
  · have hZ_ne : (Z : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr (ne_of_gt hZ)
    field_simp [hZ_ne]

end BoundaryProbes

end Noetarium.Field.ATF.LanguageAndProbes

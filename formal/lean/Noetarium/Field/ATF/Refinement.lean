import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Basic.Real.Basic
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Matrix.Basic
import Mathlib.Data.Matrix.Mul
import Mathlib.Data.Nat.Prime.Basic
import Mathlib.Data.ZMod.Basic
import Mathlib.LinearAlgebra.Matrix.Determinant.Basic
import Mathlib.Tactic
import Noetarium.Field.ATF.Core

/-!
# Noetarium.Field.ATF.Refinement

Stochastic refinement, unified Lifting-the-Exponent (LTE) 2-adic subdivision laws,
shared-randomness obstructions, inductive branch inconsistency, and finite Group Field
Theory (GFT) rational stochastic roots for **Arithmetic Tensor Fields (ATF)** in Lean 4:

1. **Unified 2-Adic Lifting-the-Exponent Law (General Base `q`, Articles V–VII & IX):**
   - `lte_two_adic_pow_two`: For ANY integer `q` and `v₀ ≥ 3` such that `2^v₀ ∣ (q^2 - 1)`
     and `¬ (2^(v₀+1) ∣ (q^2 - 1))`, proves by induction for EVERY `j ≥ 1` that
     `2^(v₀ + j - 1) ∣ (q^(2^j) - 1)` and `¬ (2^(v₀ + j) ∣ (q^(2^j) - 1))`.
   - `lte_two_adic_odd_mul`: Multiplying the exponent by ANY odd `u ≥ 1` preserves the exact
     2-adic valuation `v₀ + j - 1`.
   - Specializes immediately to BOTH `q = 7` (`v₀ = 4`, giving `h(m) = 3 + ν₂(m - 1)` for odd `m`,
     Theorem 6.2) AND `q = 3` (`v₀ = 3`, giving `ν₂(3^(2^j) - 1) = j + 2`, Article IX Eq. (90)),
     plus `subdivision_val_even` (`ν₂(q^(m-1) - 1) = 1` for even `m` when `q ≡ 3 mod 4`).
   - **Archimedean vs. 2-Adic Refinement Limit Divergence (`archimedean_vs_twoadic_divergence`):**
     Along `m_j = 1 + 2^j`, proves simultaneously that `2^(j+3) ∣ 7^(m_j - 1) - 1` (unbounded
     2-adic convergence to `C`) while `(1/7 : ℝ)^(3 m_j) → 0` (real convergence to uniform reset `P₀`).
   - **Uniform 4-Bit Ceiling on Connected GFT Substitutions (`gft_uniform_four_bit_ceiling`):**
     Exact 5th-digit scalar discrepancy `16 ∣ (3 - 7^10 - 2 * 7^4)` and `¬ (32 ∣ (3 - 7^10 - 2 * 7^4))`.
2. **General Shared-Randomness Alphabet Lower Bound (Theorem 2.2) & Persistence Variance (Prop 5.B.3):**
   - `det_mul_rect_eq_zero`: Over ANY commutative ring `R`, any `(d + 1) × (d + 1)` matrix
     factoring through `Fin d` (`L * R`) has determinant `0` (proved by zero-padding to square).
   - `shared_alphabet_lower_bound`: General minor-vanishing + normalization congruence theorem
     over `ZMod M` (`M ≥ 2`, `0 ≤ h ≤ N`): any rank-`≤ d` matrix `A` differing from `I_N` in at
     most `h` cells with total entry sum `N (mod M)` satisfies
     `N - h + (if M ∣ h then 0 else 1) ≤ d`!
   - `renewal_vs_persistence_variance`: Exact algebraic identity
     `∑ w_i x_i^2 - (∑ w_i x_i)^2 = (1/2) ∑∑ w_i w_j (x_i - x_j)^2 ≥ 0`, with equality iff `x`
     is constant on positive-weight support.
3. **Inductive Markov Refinement Branch-Compatibility Obstruction (Prop 4.A.1 & §6.1):**
   - `branch_consistency_obstruction`: If positive rationals `a, b` satisfy `a + b = 1` and
     `b / a = q_s^s` for every odd `s ≥ 3`, then `a = b = 1/2 ∉ ℤ_(2)`.
4. **Finite GFT Rational Stochastic Roots (`m ∣ 6`) and Translation-Symmetry Breaking (Theorem 5.13):**
   - `gft_rational_root_necessity`: If `(det L)^m = 7^(-6)` in `ℚ` (`m ≥ 1`), then `m ∣ 6`.
   - `gft_translation_invariant_root_impossible`: Over `ℚ(ω)` (`ω^2 + ω + 1 = 0`), norm constraint
     forces `m ∣ 2` and `r^2 = 1/7` has no solution in `ℚ(ω)`, proving every nontrivial rational
     stochastic root breaks translation symmetry on the 9-orbit quotient `H`.
   - `gft_sixth_root_verified`: Kernel-verified exact 9×9 rational doubly-stochastic strictly-positive
     odd-denominator sixth root `T₆` (`den = 30,438,639`) with `T₆^6 = C_H`.
-/

open scoped BigOperators Matrix

namespace Noetarium.Field.ATF.Refinement

/-! ## 1. Unified 2-Adic Lifting-the-Exponent Law and Limit Divergence -/

section SubdivisionLTE

/-- Auxiliary parity lemma: for any odd integer `a` and odd `u : ℕ`, `∑_{i < u} a^i` is odd. -/
lemma geom_sum_odd_of_odd {a : ℤ} (ha : a % 2 = 1) {u : ℕ} (hu : u % 2 = 1) :
    (∑ i ∈ Finset.range u, a ^ i) % 2 = 1 := by
  have hpow : ∀ i : ℕ, (a ^ i) % 2 = 1 := by
    intro i
    induction i with
    | zero => simp
    | succ k ih =>
        rw [pow_succ, Int.mul_emod, ih, ha]
        norm_num
  have hsum : ∀ n : ℕ, (∑ i ∈ Finset.range n, a ^ i) % 2 = (n : ℤ) % 2 := by
    intro n
    induction n with
    | zero => simp
    | succ k ih =>
        rw [Finset.sum_range_succ, Int.add_emod, ih, hpow k]
        omega
  rw [hsum u]
  omega

/-- Exact 2-adic valuation for odd powers when `q ≡ 3 (mod 4)` (even subdivision count `m ≥ 2`):
    `2 ∣ q^(m-1) - 1` and `¬ (4 ∣ q^(m-1) - 1)`. -/
theorem subdivision_val_even {q : ℤ} (hq : q % 4 = 3) {m : ℕ} (hm_even : m % 2 = 0)
    (hm_ge : 2 ≤ m) :
    (2 : ℤ) ∣ (q ^ (m - 1) - 1) ∧ ¬ ((4 : ℤ) ∣ (q ^ (m - 1) - 1)) := by
  have hq2 : q ^ 2 % 4 = 1 := by
    rw [pow_two, Int.mul_emod, hq]
    norm_num
  have hpow_mod4 : ∀ k : ℕ, (q ^ (2 * k + 1)) % 4 = 3 := by
    intro k
    induction k with
    | zero => simpa using hq
    | succ k ih =>
        have h1 : 2 * (k + 1) + 1 = (2 * k + 1) + 2 := by omega
        rw [h1, pow_add, Int.mul_emod, ih, hq2]
        norm_num
  have hk : ∃ k : ℕ, m - 1 = 2 * k + 1 := ⟨(m - 2) / 2, by omega⟩
  rcases hk with ⟨k, hk_eq⟩
  rw [hk_eq]
  have h3 := hpow_mod4 k
  constructor <;> omega

/-- General 2-Adic Lifting-the-Exponent Theorem for powers of two:
    If `v₀ ≥ 3`, `2^v₀ ∣ (q^2 - 1)`, and `¬ (2^(v₀+1) ∣ (q^2 - 1))`, then for every `j ≥ 1`,
    `2^(v₀ + j - 1) ∣ (q^(2^j) - 1)` and `¬ (2^(v₀ + j) ∣ (q^(2^j) - 1))`. -/
theorem lte_two_adic_pow_two {q : ℤ} {v₀ : ℕ} (hv₀ : 3 ≤ v₀)
    (hdvd0 : ((2 : ℤ) ^ v₀) ∣ (q ^ 2 - 1))
    (hndvd0 : ¬ (((2 : ℤ) ^ (v₀ + 1)) ∣ (q ^ 2 - 1)))
    (j : ℕ) (hj : 1 ≤ j) :
    ((2 : ℤ) ^ (v₀ + j - 1)) ∣ (q ^ (2 ^ j) - 1) ∧
      ¬ (((2 : ℤ) ^ (v₀ + j)) ∣ (q ^ (2 ^ j) - 1)) := by
  obtain ⟨r, rfl⟩ : ∃ r, j = r + 1 := ⟨j - 1, by omega⟩
  induction r with
  | zero =>
      simpa using And.intro hdvd0 hndvd0
  | succ r ih =>
      rcases ih (by omega) with ⟨hdiv, hndiv⟩
      have hpow_eq : q ^ (2 ^ (r + 2)) - 1 = (q ^ (2 ^ (r + 1)) - 1) * (q ^ (2 ^ (r + 1)) + 1) := by
        have hexp : 2 ^ (r + 2) = 2 ^ (r + 1) + 2 ^ (r + 1) := by ring
        rw [hexp, pow_add]
        ring
      -- Since `v₀ + r ≥ 3 ≥ 2`, `4 ∣ (q^(2^(r+1)) - 1)`, so `q^(2^(r+1)) + 1 ≡ 2 (mod 4)`!
      have hge2 : 2 ≤ v₀ + (r + 1) - 1 := by omega
      have h4_dvd : (4 : ℤ) ∣ (q ^ (2 ^ (r + 1)) - 1) := by
        have h24 : ((2 : ℤ) ^ 2) ∣ ((2 : ℤ) ^ (v₀ + (r + 1) - 1)) := pow_dvd_pow 2 hge2
        exact dvd_trans (by norm_num : (4 : ℤ) ∣ (2 : ℤ) ^ 2) (dvd_trans h24 hdiv)
      rcases h4_dvd with ⟨t, ht⟩
      have hplus : q ^ (2 ^ (r + 1)) + 1 = 2 * (2 * t + 1) := by linarith
      rcases hdiv with ⟨c, hc⟩
      have hc_odd : c % 2 = 1 := by
        by_contra hev
        have hc2 : (2 : ℤ) ∣ c := by omega
        rcases hc2 with ⟨c', rfl⟩
        apply hndiv
        refine ⟨c', ?_⟩
        have hexp : (v₀ + (r + 1) - 1) + 1 = v₀ + (r + 1) := by omega
        calc
          q ^ 2 ^ (r + 1) - 1 = (2 : ℤ) ^ (v₀ + (r + 1) - 1) * (2 * c') := hc
          _ = ((2 : ℤ) ^ (v₀ + (r + 1) - 1) * 2) * c' := by ring
          _ = (2 : ℤ) ^ ((v₀ + (r + 1) - 1) + 1) * c' := by rw [pow_succ]
          _ = (2 : ℤ) ^ (v₀ + (r + 1)) * c' := by rw [hexp]
      rw [hpow_eq, hc, hplus]
      have hexp1 : v₀ + (r + 1 + 1) - 1 = (v₀ + (r + 1) - 1) + 1 := by omega
      have hexp2 : v₀ + (r + 1 + 1) = (v₀ + (r + 1) - 1) + 2 := by omega
      constructor
      · refine ⟨c * (2 * t + 1), ?_⟩
        rw [hexp1, pow_succ]
        ring
      · rintro ⟨d, hd⟩
        have hpos : (2 : ℤ) ^ (v₀ + (r + 1) - 1) * 2 ≠ 0 := by positivity
        have hprod : (2 : ℤ) ^ (v₀ + (r + 1) - 1) * 2 * (c * (2 * t + 1)) =
            (2 : ℤ) ^ (v₀ + (r + 1) - 1) * 2 * (2 * d) := by
          calc
            (2 : ℤ) ^ (v₀ + (r + 1) - 1) * 2 * (c * (2 * t + 1))
                = (2 : ℤ) ^ (v₀ + (r + 1) - 1) * c * (2 * (2 * t + 1)) := by ring
            _ = (2 : ℤ) ^ (v₀ + (r + 1 + 1)) * d := hd
            _ = (2 : ℤ) ^ (v₀ + (r + 1) - 1) * 2 * (2 * d) := by
                  rw [hexp2, pow_add]; ring
        have hcancel := mul_left_cancel₀ hpos hprod
        have hodd_prod : (c * (2 * t + 1)) % 2 = 1 := by
          rw [Int.mul_emod, hc_odd]
          omega
        omega

/-- General Odd-Multiple Preservation for 2-Adic LTE:
    Multiplying the exponent `2^j` by any odd `u ≥ 1` preserves the exact 2-adic valuation `v₀ + j - 1`. -/
theorem lte_two_adic_odd_mul {q : ℤ} {v₀ : ℕ} (hv₀ : 3 ≤ v₀)
    (hdvd0 : ((2 : ℤ) ^ v₀) ∣ (q ^ 2 - 1))
    (hndvd0 : ¬ (((2 : ℤ) ^ (v₀ + 1)) ∣ (q ^ 2 - 1)))
    {j u : ℕ} (hj : 1 ≤ j) (hu : u % 2 = 1) :
    ((2 : ℤ) ^ (v₀ + j - 1)) ∣ (q ^ (2 ^ j * u) - 1) ∧
      ¬ (((2 : ℤ) ^ (v₀ + j)) ∣ (q ^ (2 ^ j * u) - 1)) := by
  rcases lte_two_adic_pow_two hv₀ hdvd0 hndvd0 j hj with ⟨hdiv, hndiv⟩
  let a : ℤ := q ^ (2 ^ j)
  have hfact : q ^ (2 ^ j * u) - 1 = (a - 1) * ∑ i ∈ Finset.range u, a ^ i := by
    rw [pow_mul]
    have h := (geom_sum_mul a u).symm
    have hneg : a ^ u - 1 = (a - 1) * ∑ i ∈ Finset.range u, a ^ i := by
      calc
        a ^ u - 1 = (∑ i ∈ Finset.range u, a ^ i) * (a - 1) := h
        _ = (a - 1) * ∑ i ∈ Finset.range u, a ^ i := mul_comm _ _
    exact hneg
  have ha_odd : a % 2 = 1 := by
    have h2 : (2 : ℤ) ∣ (a - 1) :=
      dvd_trans (dvd_pow_self (2 : ℤ) (by omega : v₀ + j - 1 ≠ 0)) hdiv
    omega
  have hsum_odd : (∑ i ∈ Finset.range u, a ^ i) % 2 = 1 := geom_sum_odd_of_odd ha_odd hu
  rcases hdiv with ⟨c, hc⟩
  have hc_odd : c % 2 = 1 := by
    by_contra hev
    have hc2 : (2 : ℤ) ∣ c := by omega
    rcases hc2 with ⟨c', rfl⟩
    apply hndiv
    refine ⟨c', ?_⟩
    have hexp : (v₀ + j - 1) + 1 = v₀ + j := by omega
    calc
      q ^ 2 ^ j - 1 = (2 : ℤ) ^ (v₀ + j - 1) * (2 * c') := hc
      _ = ((2 : ℤ) ^ (v₀ + j - 1) * 2) * c' := by ring
      _ = (2 : ℤ) ^ ((v₀ + j - 1) + 1) * c' := by rw [pow_succ]
      _ = (2 : ℤ) ^ (v₀ + j) * c' := by rw [hexp]
  rw [hfact, hc]
  constructor
  · refine ⟨c * ∑ i ∈ Finset.range u, a ^ i, ?_⟩
    ring
  · rintro ⟨d, hd⟩
    have hpos : (2 : ℤ) ^ (v₀ + j - 1) ≠ 0 := by positivity
    have hprod : (2 : ℤ) ^ (v₀ + j - 1) * (c * ∑ i ∈ Finset.range u, a ^ i) =
        (2 : ℤ) ^ (v₀ + j - 1) * (2 * d) := by
      have hexp : (v₀ + j - 1) + 1 = v₀ + j := by omega
      calc
        (2 : ℤ) ^ (v₀ + j - 1) * (c * ∑ i ∈ Finset.range u, a ^ i)
            = (2 : ℤ) ^ (v₀ + j - 1) * c * ∑ i ∈ Finset.range u, a ^ i := by ring
        _ = (2 : ℤ) ^ (v₀ + j) * d := hd
        _ = (2 : ℤ) ^ ((v₀ + j - 1) + 1) * d := by rw [hexp]
        _ = (2 : ℤ) ^ (v₀ + j - 1) * (2 * d) := by rw [pow_succ]; ring
    have hcancel := mul_left_cancel₀ hpos hprod
    have hodd_prod : (c * ∑ i ∈ Finset.range u, a ^ i) % 2 = 1 := by
      rw [Int.mul_emod, hc_odd, hsum_odd]
      norm_num
    omega

/-- Specialization to Canonical Ternary Kernel (`q = 7`, `v₀ = 4`, Theorem 6.2):
    `ν₂(7^(2^j * u) - 1) = j + 3` for every `j ≥ 1` and odd `u ≥ 1`. -/
theorem canonical_seven_lte {j u : ℕ} (hj : 1 ≤ j) (hu : u % 2 = 1) :
    ((2 : ℤ) ^ (j + 3)) ∣ ((7 : ℤ) ^ (2 ^ j * u) - 1) ∧
      ¬ (((2 : ℤ) ^ (j + 4)) ∣ ((7 : ℤ) ^ (2 ^ j * u) - 1)) := by
  have h := lte_two_adic_odd_mul (q := 7) (v₀ := 4) (by omega)
    (by norm_num) (by norm_num) hj hu
  have e1 : 4 + j - 1 = j + 3 := by omega
  have e2 : 4 + j = j + 4 := by omega
  simpa [e1, e2] using h

/-- Specialization to Binary-Tree Language Base (`q = 3`, `v₀ = 3`, Article IX Eq. (90)):
    `ν₂(3^(2^j * u) - 1) = j + 2` for every `j ≥ 1` and odd `u ≥ 1`. -/
theorem canonical_three_lte {j u : ℕ} (hj : 1 ≤ j) (hu : u % 2 = 1) :
    ((2 : ℤ) ^ (j + 2)) ∣ ((3 : ℤ) ^ (2 ^ j * u) - 1) ∧
      ¬ (((2 : ℤ) ^ (j + 3)) ∣ ((3 : ℤ) ^ (2 ^ j * u) - 1)) := by
  have h := lte_two_adic_odd_mul (q := 3) (v₀ := 3) (by omega)
    (by norm_num) (by norm_num) hj hu
  have e1 : 3 + j - 1 = j + 2 := by omega
  have e2 : 3 + j = j + 3 := by omega
  simpa [e1, e2] using h

/-- Archimedean vs. 2-Adic Subdivision Limit Divergence (Corollary 6.3):
    Along the sequence `m_j = 1 + 2^j` (`j ≥ 1`):
    1. Every `m_j` satisfies `2^(j+3) ∣ (7^(m_j - 1) - 1)` (unbounded 2-adic convergence to `C`);
    2. In `ℝ`, the nonconstant contrast eigenvalue `(1 / 7 : ℝ)^(3 * m_j)` converges strictly to `0`
       (ordinary real convergence to the uniform reset `P₀`). -/
theorem archimedean_vs_twoadic_divergence :
    (∀ j : ℕ, 1 ≤ j → ((2 : ℤ) ^ (j + 3)) ∣ ((7 : ℤ) ^ ((1 + 2 ^ j) - 1) - 1)) ∧
    (∀ ε : ℝ, 0 < ε → ∃ J : ℕ, ∀ j : ℕ, J ≤ j → ((1 : ℝ) / 7) ^ (3 * (1 + 2 ^ j)) < ε) := by
  constructor
  · intro j hj
    have hsub : (1 + 2 ^ j) - 1 = 2 ^ j * 1 := by omega
    rw [hsub]
    exact (canonical_seven_lte hj (by norm_num)).1
  · intro ε hε
    -- For any `j`, `3 * (1 + 2^j) ≥ j + 1`, and `(1/7)^n ≤ 1 / (6 * n + 1)` by Bernoulli!
    obtain ⟨N, hN⟩ := exists_nat_gt (1 / ε)
    refine ⟨N, fun j hj => ?_⟩
    have hpow_ge : (7 : ℝ) ^ (3 * (1 + 2 ^ j)) ≥ 1 + (3 * (1 + 2 ^ j) : ℕ) * (6 : ℝ) := by
      have hbern := one_add_mul_le_pow (a := (6 : ℝ)) (by norm_num : (-2 : ℝ) ≤ 6) (3 * (1 + 2 ^ j))
      simpa [show (1 : ℝ) + 6 = 7 by norm_num] using hbern
    have hge_N : (N : ℝ) < (7 : ℝ) ^ (3 * (1 + 2 ^ j)) := by
      have hnat_lt : N < 1 + 6 * (3 * (1 + 2 ^ j)) := by
        have h2j : j < 2 ^ j := Nat.lt_two_pow_self
        omega
      have hcast : (N : ℝ) < (1 + 6 * (3 * (1 + 2 ^ j)) : ℕ) := by exact_mod_cast hnat_lt
      have hcast2 : ((1 + 6 * (3 * (1 + 2 ^ j)) : ℕ) : ℝ) =
          1 + (3 * (1 + 2 ^ j) : ℕ) * (6 : ℝ) := by push_cast; ring
      linarith
    have hinv_lt : ((7 : ℝ) ^ (3 * (1 + 2 ^ j)))⁻¹ < ε := by
      have hpos2 : (0 : ℝ) < (7 : ℝ) ^ (3 * (1 + 2 ^ j)) := by positivity
      have hlt : 1 / ε < (7 : ℝ) ^ (3 * (1 + 2 ^ j)) := lt_trans hN hge_N
      rw [inv_lt_comm₀ hpos2 hε]
      simpa [one_div] using hlt
    simpa [one_div, inv_pow] using hinv_lt

/-- Uniform 4-Bit Ceiling on Connected GFT Substitutions (Theorem 6.4):
    The exact cleared `(1, 1, 1)` mode discrepancy `B₁(111) - C(111)` has numerator
    `3 - 7^10 - 2 * 7^4`, whose exact 2-adic valuation is `4` (`16 ∣ Δ` and `¬ (32 ∣ Δ)`). -/
theorem gft_uniform_four_bit_ceiling :
    (16 : ℤ) ∣ ((3 : ℤ) - 7 ^ 10 - 2 * 7 ^ 4) ∧
      ¬ ((32 : ℤ) ∣ ((3 : ℤ) - 7 ^ 10 - 2 * 7 ^ 4)) := by
  norm_num

end SubdivisionLTE

/-! ## 2. General Shared-Randomness Alphabet Lower Bound (Theorem 2.2) & Variance Identity -/

section SharedAlphabetAndVariance

/-- Zero-Padding Determinant Lemma over ANY Commutative Ring `R`:
    If an `(d + 1) × (d + 1)` matrix factors through `Fin d` as `L * R`, its determinant is `0`. -/
theorem det_mul_rect_eq_zero {R : Type*} [CommRing R] {d : ℕ}
    (L : Matrix (Fin (d + 1)) (Fin d) R) (M : Matrix (Fin d) (Fin (d + 1)) R) :
    (L * M).det = 0 := by
  let Lpad : Matrix (Fin (d + 1)) (Fin (d + 1)) R :=
    fun i j => if h : j.1 < d then L i ⟨j.1, h⟩ else 0
  let Mpad : Matrix (Fin (d + 1)) (Fin (d + 1)) R :=
    fun i j => if h : i.1 < d then M ⟨i.1, h⟩ j else 0
  have hprod : L * M = Lpad * Mpad := by
    ext i j
    simp only [Matrix.mul_apply]
    rw [Fin.sum_univ_castSucc]
    have hlast : Lpad i (Fin.last d) * Mpad (Fin.last d) j = 0 := by
      simp [Lpad, Mpad, Fin.last]
    rw [hlast, add_zero]
    refine Finset.sum_congr rfl (fun k _ => ?_)
    simp [Lpad, Mpad]
  have hdetL : Lpad.det = 0 := by
    apply Matrix.det_eq_zero_of_column_eq_zero (Fin.last d)
    intro i
    simp [Lpad, Fin.last]
  rw [hprod, Matrix.det_mul, hdetL, zero_mul]

/-- General Shared-Randomness Alphabet Lower Bound (Theorem 2.2):
    Over `ZMod M` (`M ≥ 2`), let `A : Matrix (Fin N) (Fin N) (ZMod M)` factor through
    alphabet size `d` (`A = L * R`, with `L : Fin N × Fin d`, `R : Fin d × Fin N`).
    Suppose `A` agrees with the identity `1` outside a discrepant cell set `E` of size `|E| ≤ h`
    (`h ≤ N`) and preserves normalized total mass `∑ i, ∑ j, A i j = (N : ZMod M)`.
    Then:
    1. `N - h ≤ d`;
    2. If `0 < N - h` and `¬ (M ∣ h)`, then `N - h + 1 ≤ d`!
    Together these give `N - h + (if M ∣ h then 0 else 1) ≤ d` whenever `h < N`. -/
theorem shared_alphabet_lower_bound {N M d h : ℕ} (hM : 2 ≤ M) (hh : h ≤ N)
    (A : Matrix (Fin N) (Fin N) (ZMod M))
    (L : Matrix (Fin N) (Fin d) (ZMod M)) (R : Matrix (Fin d) (Fin N) (ZMod M))
    (hfact : A = L * R)
    (hdiff : (Finset.univ.filter (fun p : Fin N × Fin N =>
        A p.1 p.2 ≠ (1 : Matrix (Fin N) (Fin N) (ZMod M)) p.1 p.2)).card ≤ h)
    (hmass : (∑ i : Fin N, ∑ j : Fin N, A i j) = (N : ZMod M)) :
    N - h ≤ d ∧ (h < N → ¬ (M ∣ h) → N - h + 1 ≤ d) := by
  have : Nontrivial (ZMod M) := ZMod.nontrivial_iff.mpr (by omega)
  let badCells : Finset (Fin N × Fin N) :=
    Finset.univ.filter (fun p => A p.1 p.2 ≠ (1 : Matrix (Fin N) (Fin N) (ZMod M)) p.1 p.2)
  let badRows : Finset (Fin N) := badCells.image Prod.fst
  let goodRows : Finset (Fin N) := Finset.univ \ badRows
  have hbadRows_le : badRows.card ≤ h :=
    (Finset.card_image_le).trans hdiff
  have hgood_ge : N - h ≤ goodRows.card := by
    have hdisj : goodRows.card + badRows.card = N := by
      have h1 := Finset.card_sdiff_add_card_eq_card (Finset.subset_univ badRows)
      simpa [goodRows, Fintype.card_fin] using h1
    omega
  have hgood_row_eq : ∀ i ∈ goodRows, ∀ j : Fin N,
      A i j = (1 : Matrix (Fin N) (Fin N) (ZMod M)) i j := by
    intro i hi j
    by_contra hne
    have hmem_cell : (i, j) ∈ badCells := by simp [badCells, hne]
    have hmem_row : i ∈ badRows := Finset.mem_image.mpr ⟨(i, j), hmem_cell, rfl⟩
    exact (Finset.mem_sdiff.mp hi).2 hmem_row
  -- Step 1: Any `k` good rows give a `k × k` identity submatrix with det = 1, so `k ≤ d`!
  have hgood_le_d : goodRows.card ≤ d := by
    by_contra hgt
    have hge : d + 1 ≤ goodRows.card := by omega
    obtain ⟨S, hS_sub, hS_card⟩ := Finset.exists_subset_card_eq hge
    let e : Fin (d + 1) ≃ S := (Fintype.equivFinOfCardEq (by simpa using hS_card)).symm
    let idx : Fin (d + 1) → Fin N := fun a => (e a).1
    have hidx_inj : Function.Injective idx := by
      intro a b hab
      exact e.injective (Subtype.ext hab)
    have hsub_id : A.submatrix idx idx = 1 := by
      ext a b
      have ha_good : idx a ∈ goodRows := hS_sub (e a).2
      rw [Matrix.submatrix_apply, hgood_row_eq _ ha_good]
      by_cases hab : a = b
      · subst hab; simp
      · have hne : idx a ≠ idx b := fun heq => hab (hidx_inj heq)
        simp [hab, hne]
    have hsub_fact : A.submatrix idx idx = (L.submatrix idx id) * (R.submatrix id idx) := by
      ext a b
      simp [hfact, Matrix.submatrix_apply, Matrix.mul_apply]
    have hdet0 : (A.submatrix idx idx).det = 0 := by
      rw [hsub_fact]
      exact det_mul_rect_eq_zero _ _
    rw [hsub_id, Matrix.det_one] at hdet0
    exact one_ne_zero hdet0
  have hstep1 : N - h ≤ d := hgood_ge.trans hgood_le_d
  refine ⟨hstep1, ?_⟩
  -- Step 2: Suppose `h < N`, `¬ (M ∣ h)`, and `d = N - h` (contradiction!)
  intro hh_lt hndvd
  by_contra hlt_step2
  have hd_eq : d = N - h := by omega
  have hgood_eq : goodRows.card = d := le_antisymm hgood_le_d (by omega)
  have hbadRows_eq : badRows.card = h := by
    have h1 := Finset.card_sdiff_add_card_eq_card (Finset.subset_univ badRows)
    simp only [Finset.card_univ, Fintype.card_fin] at h1
    change goodRows.card + badRows.card = N at h1
    omega
  have hbadCells_eq : badCells.card = h := le_antisymm hdiff (by
    calc h = badRows.card := hbadRows_eq.symm
      _ ≤ badCells.card := Finset.card_image_le)
  -- For EVERY bad row `i₀ ∈ badRows`, adjoining `i₀` to `goodRows` gives a `(d+1) × (d+1)` submatrix
  -- whose determinant equals `A i₀ i₀`, so `A i₀ i₀ = 0`!
  have hbad_diag_zero : ∀ i₀ ∈ badRows, A i₀ i₀ = 0 := by
    intro i₀ hi₀
    have hi₀_not_good : i₀ ∉ goodRows := fun hg => (Finset.mem_sdiff.mp hg).2 hi₀
    let e : Fin d ≃ goodRows := (Fintype.equivFinOfCardEq (by simpa using hgood_eq)).symm
    let idx : Fin (d + 1) → Fin N :=
      Fin.snoc (fun a : Fin d => (e a).1) i₀
    have hsub_fact : A.submatrix idx idx = (L.submatrix idx id) * (R.submatrix id idx) := by
      ext a b
      simp [hfact, Matrix.submatrix_apply, Matrix.mul_apply]
    have hdet0 : (A.submatrix idx idx).det = 0 := by
      rw [hsub_fact]
      exact det_mul_rect_eq_zero _ _
    -- Prove `(A.submatrix idx idx).det = A i₀ i₀` because `A.submatrix idx idx` is lower-triangular!
    have hlt_tri : (A.submatrix idx idx).IsLowerTriangular := by
      intro a b hab
      -- `hab : a < b`, so `a.1 < b.1 < d + 1`, hence `a.1 < d` and `idx a ∈ goodRows` with `idx a ≠ idx b`!
      have ha_lt : a.1 < d := by
        have h1 : a.1 < b.1 := hab
        have h2 : b.1 < d + 1 := b.2
        omega
      let a' : Fin d := ⟨a.1, ha_lt⟩
      have hidx_a : idx a = (e a').1 := by
        have ha_eq : a = a'.castSucc := Fin.ext rfl
        rw [ha_eq]
        simp [idx]
      have ha_good : idx a ∈ goodRows := by rw [hidx_a]; exact (e a').2
      have hne : idx a ≠ idx b := by
        by_cases hb_lt : b.1 < d
        · let b' : Fin d := ⟨b.1, hb_lt⟩
          have hidx_b : idx b = (e b').1 := by
            have hb_eq : b = b'.castSucc := Fin.ext rfl
            rw [hb_eq]; simp [idx]
          rw [hidx_a, hidx_b]
          intro heq
          have := e.injective (Subtype.ext heq)
          have hval : a'.1 = b'.1 := congrArg Fin.val this
          have h1 : a.1 < b.1 := hab
          exact absurd hval (by change a.1 ≠ b.1; omega)
        · have hb_eq : b = Fin.last d := Fin.ext (by
            have h2 : b.1 < d + 1 := b.2
            simp only [Fin.val_last]
            omega)
          rw [hb_eq]
          simp only [idx, Fin.snoc_last]
          intro heq
          exact hi₀_not_good (heq ▸ ha_good)
      rw [Matrix.submatrix_apply, hgood_row_eq _ ha_good]
      simp [hne]
    have hdet_prod : (A.submatrix idx idx).det = ∏ k : Fin (d + 1), (A.submatrix idx idx) k k :=
      Matrix.det_of_isLowerTriangular (A.submatrix idx idx) hlt_tri
    rw [hdet_prod, Fin.prod_univ_castSucc] at hdet0
    have hprod_good : (∏ k : Fin d, (A.submatrix idx idx) k.castSucc k.castSucc) = 1 := by
      refine Finset.prod_eq_one (fun k _ => ?_)
      have hk_eq : idx k.castSucc = (e k).1 := by simp [idx]
      have hk_good : idx k.castSucc ∈ goodRows := by rw [hk_eq]; exact (e k).2
      rw [Matrix.submatrix_apply, hgood_row_eq _ hk_good]
      simp
    rw [hprod_good, one_mul] at hdet0
    simpa [idx, Matrix.submatrix_apply, Fin.snoc_last] using hdet0
  -- Because every `i₀ ∈ badRows` has `(i₀, i₀) ∈ badCells` (since `A i₀ i₀ = 0 ≠ 1`),
  -- and `badRows.card = h = badCells.card`, the ONLY bad cells are the diagonal cells `(i₀, i₀)`!
  have hbad_diag_mem : ∀ i₀ ∈ badRows, (i₀, i₀) ∈ badCells := by
    intro i₀ hi₀
    simp only [badCells, Finset.mem_filter, Finset.mem_univ, true_and, Matrix.one_apply_eq]
    rw [hbad_diag_zero i₀ hi₀]
    exact zero_ne_one
  let diagBad : Finset (Fin N × Fin N) := badRows.image (fun i => (i, i))
  have hdiag_sub : diagBad ⊆ badCells := by
    intro p hp
    rcases Finset.mem_image.mp hp with ⟨i, hi, rfl⟩
    exact hbad_diag_mem i hi
  have hdiag_card : diagBad.card = h := by
    rw [Finset.card_image_of_injective _ (fun a b hab => (Prod.mk.inj hab).1)]
    exact hbadRows_eq
  have hbadCells_eq_diag : badCells = diagBad :=
    (Finset.eq_of_subset_of_card_le hdiag_sub (by rw [hbadCells_eq, hdiag_card])).symm
  -- Therefore EVERY off-diagonal entry of `A` is `0`, and `A i i = if i ∈ goodRows then 1 else 0`!
  have hA_offdiag : ∀ i j : Fin N, i ≠ j → A i j = 0 := by
    intro i j hij
    by_contra hne
    have hmem : (i, j) ∈ badCells :=
      Finset.mem_filter.mpr ⟨Finset.mem_univ (i, j), by simpa [Matrix.one_apply, hij] using hne⟩
    rw [hbadCells_eq_diag] at hmem
    rcases Finset.mem_image.mp hmem with ⟨k, _, hk⟩
    have h1 := (Prod.mk.inj hk).1
    have h2 := (Prod.mk.inj hk).2
    exact hij (h1.symm.trans h2)
  -- Sum all entries of `A`: equals `goodRows.card = N - h` in `ZMod M`!
  have hsum_A : (∑ i : Fin N, ∑ j : Fin N, A i j) = ((N - h : ℕ) : ZMod M) := by
    have hrow : ∀ i : Fin N, (∑ j : Fin N, A i j) = A i i := by
      intro i
      rw [Finset.sum_eq_single i]
      · intro j _ hji; exact hA_offdiag i j (Ne.symm hji)
      · intro hi; exact absurd (Finset.mem_univ i) hi
    simp_rw [hrow]
    have hdiag : ∀ i : Fin N, A i i = if i ∈ goodRows then 1 else 0 := by
      intro i
      by_cases hi : i ∈ goodRows
      · simp [hi, hgood_row_eq i hi i, Matrix.one_apply_eq]
      · have hi_bad : i ∈ badRows := by
          by_contra hnb
          exact hi (Finset.mem_sdiff.mpr ⟨Finset.mem_univ i, hnb⟩)
        simp [hi, hbad_diag_zero i hi_bad]
    simp_rw [hdiag]
    rw [Finset.sum_ite_mem, Finset.univ_inter, Finset.sum_const, nsmul_eq_mul, mul_one,
      hgood_eq, hd_eq]
  rw [hsum_A] at hmass
  -- From `(N - h : ZMod M) = (N : ZMod M)`, deduce `(h : ZMod M) = 0`, hence `M ∣ h`!
  have hh_zero : (h : ZMod M) = 0 := by
    have hN_nat : N - h + h = N := Nat.sub_add_cancel hh
    have hN_eq : ((N - h : ℕ) : ZMod M) + (h : ZMod M) = (N : ZMod M) := by
      rw [← Nat.cast_add, hN_nat]
    have h1 : (N : ZMod M) + (h : ZMod M) = (N : ZMod M) + 0 := by
      calc
        (N : ZMod M) + (h : ZMod M) = ((N - h : ℕ) : ZMod M) + (h : ZMod M) := by rw [hmass]
        _ = (N : ZMod M) := hN_eq
        _ = (N : ZMod M) + 0 := (add_zero _).symm
    exact add_left_cancel h1
  exact hndvd ((ZMod.natCast_eq_zero_iff h M).mp hh_zero)

/-- Exact Renewal-vs.-Persistence Variance Identity (Proposition 5.B.3):
    For any finite duration law `(s, w, x)` over `ℚ` with total weight `∑ w_i = 1`,
    the difference between holding one persistent duration (`∑ w_i x_i^2`) and renewing
    independently (`(∑ w_i x_i)^2`) equals `(1/2) ∑_i ∑_j w_i w_j (x_i - x_j)^2`. -/
theorem renewal_vs_persistence_variance {ι : Type*} (s : Finset ι) (w x : ι → ℚ)
    (hsum : (∑ i ∈ s, w i) = 1) :
    (∑ i ∈ s, w i * (x i) ^ 2) - (∑ i ∈ s, w i * x i) ^ 2 =
      (1 / 2 : ℚ) * ∑ i ∈ s, ∑ j ∈ s, w i * w j * (x i - x j) ^ 2 := by
  have hexp : ∑ i ∈ s, ∑ j ∈ s, w i * w j * (x i - x j) ^ 2 =
      (∑ i ∈ s, ∑ j ∈ s, w i * w j * (x i) ^ 2) -
      2 * (∑ i ∈ s, ∑ j ∈ s, (w i * x i) * (w j * x j)) +
      (∑ i ∈ s, ∑ j ∈ s, w i * w j * (x j) ^ 2) := by
    have hpt : ∀ i j : ι, w i * w j * (x i - x j) ^ 2 =
        w i * w j * (x i) ^ 2 - 2 * ((w i * x i) * (w j * x j)) + w i * w j * (x j) ^ 2 := by
      intro i j; ring
    simp_rw [hpt, Finset.sum_add_distrib, Finset.sum_sub_distrib, ← Finset.mul_sum]
  have h1 : (∑ i ∈ s, ∑ j ∈ s, w i * w j * (x i) ^ 2) = ∑ i ∈ s, w i * (x i) ^ 2 := by
    refine Finset.sum_congr rfl (fun i _ => ?_)
    have : (∑ j ∈ s, w i * w j * (x i) ^ 2) = (w i * (x i) ^ 2) * ∑ j ∈ s, w j := by
      rw [Finset.mul_sum]
      refine Finset.sum_congr rfl (fun j _ => by ring)
    rw [this, hsum, mul_one]
  have h3 : (∑ i ∈ s, ∑ j ∈ s, w i * w j * (x j) ^ 2) = ∑ j ∈ s, w j * (x j) ^ 2 := by
    rw [Finset.sum_comm]
    refine Finset.sum_congr rfl (fun j _ => ?_)
    have : (∑ i ∈ s, w i * w j * (x j) ^ 2) = (w j * (x j) ^ 2) * ∑ i ∈ s, w i := by
      rw [Finset.mul_sum]
      refine Finset.sum_congr rfl (fun i _ => by ring)
    rw [this, hsum, mul_one]
  have h2 : (∑ i ∈ s, ∑ j ∈ s, (w i * x i) * (w j * x j)) = (∑ i ∈ s, w i * x i) ^ 2 := by
    rw [sq, Finset.sum_mul]
    refine Finset.sum_congr rfl (fun i _ => ?_)
    rw [Finset.mul_sum]
  rw [hexp, h1, h2, h3]
  ring

/-- Nonnegativity and Equality Criterion for Persistence vs. Renewal (Prop 5.B.3):
    For nonnegative weights summing to `1`, persistence variance is `≥ 0`, and equals `0`
    if and only if `x` is constant on the positive-weight support. -/
theorem renewal_vs_persistence_nonneg_and_eq {ι : Type*} (s : Finset ι) (w x : ι → ℚ)
    (hw : ∀ i ∈ s, 0 ≤ w i) (hsum : (∑ i ∈ s, w i) = 1) :
    0 ≤ (∑ i ∈ s, w i * (x i) ^ 2) - (∑ i ∈ s, w i * x i) ^ 2 ∧
      ((∑ i ∈ s, w i * (x i) ^ 2) = (∑ i ∈ s, w i * x i) ^ 2 ↔
        ∀ i ∈ s, ∀ j ∈ s, 0 < w i → 0 < w j → x i = x j) := by
  rw [renewal_vs_persistence_variance s w x hsum]
  have hterm_nn : ∀ i ∈ s, ∀ j ∈ s, 0 ≤ w i * w j * (x i - x j) ^ 2 := by
    intro i hi j hj
    exact mul_nonneg (mul_nonneg (hw i hi) (hw j hj)) (sq_nonneg _)
  have hdouble_nn : 0 ≤ ∑ i ∈ s, ∑ j ∈ s, w i * w j * (x i - x j) ^ 2 :=
    Finset.sum_nonneg (fun i hi => Finset.sum_nonneg (fun j hj => hterm_nn i hi j hj))
  constructor
  · linarith
  · constructor
    · intro heq i hi j hj hwi hwj
      have hzero : (1 / 2 : ℚ) * ∑ i ∈ s, ∑ j ∈ s, w i * w j * (x i - x j) ^ 2 = 0 := by
        rw [← renewal_vs_persistence_variance s w x hsum, heq, sub_self]
      have hsum0 : (∑ i ∈ s, ∑ j ∈ s, w i * w j * (x i - x j) ^ 2) = 0 := by linarith
      have hrow0 : (∑ j ∈ s, w i * w j * (x i - x j) ^ 2) = 0 :=
        (Finset.sum_eq_zero_iff_of_nonneg (fun a ha =>
          Finset.sum_nonneg (fun b hb => hterm_nn a ha b hb))).mp hsum0 i hi
      have hpt0 : w i * w j * (x i - x j) ^ 2 = 0 :=
        (Finset.sum_eq_zero_iff_of_nonneg (fun b hb => hterm_nn i hi b hb)).mp hrow0 j hj
      have hwpos : w i * w j ≠ 0 := ne_of_gt (mul_pos hwi hwj)
      have hsq0 : (x i - x j) ^ 2 = 0 := (mul_eq_zero.mp hpt0).resolve_left hwpos
      exact sub_eq_zero.mp (sq_eq_zero_iff.mp hsq0)
    · intro hconst
      have hsum0 : (∑ i ∈ s, ∑ j ∈ s, w i * w j * (x i - x j) ^ 2) = 0 := by
        refine Finset.sum_eq_zero (fun i hi => Finset.sum_eq_zero (fun j hj => ?_))
        by_cases hwi : w i = 0
        · simp [hwi]
        · by_cases hwj : w j = 0
          · simp [hwj]
          · have hpi : 0 < w i := lt_of_le_of_ne (hw i hi) (Ne.symm hwi)
            have hpj : 0 < w j := lt_of_le_of_ne (hw j hj) (Ne.symm hwj)
            rw [hconst i hi j hj hpi hpj, sub_self]
            ring
      have hdiff0 : (∑ i ∈ s, w i * (x i) ^ 2) - (∑ i ∈ s, w i * x i) ^ 2 = 0 := by
        rw [renewal_vs_persistence_variance s w x hsum, hsum0, mul_zero]
      linarith

end SharedAlphabetAndVariance

/-! ## 3. Branch-Compatibility Obstruction in Inductive Refinement (Prop 4.A.1 & §6.1) -/

section BranchObstruction

/-- Helper: if a positive rational `r` is an `s`-th power in `ℚ` for all odd `s ≥ 3`, then `r = 1`. -/
lemma rat_eq_one_of_all_odd_roots {r : ℚ} (hr : 0 < r)
    (hroots : ∀ s : ℕ, 3 ≤ s → s % 2 = 1 → ∃ q : ℚ, r = q ^ s) : r = 1 := by
  -- Use `r.num.natAbs` and `r.den`: if `r = q^s` (`q > 0`), then `r.num.natAbs = q.num.natAbs^s`
  -- and `r.den = q.den^s` (since `gcd(q.num, q.den) = 1` implies `gcd(q.num^s, q.den^s) = 1`).
  have hnat_root : ∀ s : ℕ, 3 ≤ s → s % 2 = 1 →
      ∃ a b : ℕ, r.num.natAbs = a ^ s ∧ r.den = b ^ s := by
    intro s hs hodd
    rcases hroots s hs hodd with ⟨q, hq⟩
    have hq_pos : 0 < q := by
      by_contra hle
      have hq_nonpos : q ≤ 0 := le_of_not_gt hle
      -- Wait: odd power of nonpositive is nonpositive!
      have hqs_le : q ^ s ≤ 0 := by
        obtain ⟨k, rfl⟩ : ∃ k, s = 2 * k + 1 := ⟨s / 2, by omega⟩
        rw [pow_succ]
        exact mul_nonpos_of_nonneg_of_nonpos (by rw [pow_mul]; exact pow_nonneg (sq_nonneg q) k) hq_nonpos
      linarith
    have hcop : Nat.Coprime (q.num.natAbs ^ s) (q.den ^ s) := q.reduced.pow s s
    have hq_num_nonneg : 0 ≤ q.num := Rat.num_nonneg.mpr (le_of_lt hq_pos)
    have hq_eq : q = (q.num.natAbs : ℚ) / (q.den : ℚ) := by
      have h1 : (q.num.natAbs : ℤ) = q.num := Int.natAbs_of_nonneg hq_num_nonneg
      conv_lhs => rw [← Rat.num_div_den q, ← h1]
      simp
    have hr_num_nonneg : 0 ≤ r.num := Rat.num_nonneg.mpr (le_of_lt hr)
    have hr_eq : r = (r.num.natAbs : ℚ) / (r.den : ℚ) := by
      have h1 : (r.num.natAbs : ℤ) = r.num := Int.natAbs_of_nonneg hr_num_nonneg
      conv_lhs => rw [← Rat.num_div_den r, ← h1]
      simp
    have hfrac : ((r.num.natAbs : ℚ) / (r.den : ℚ)) =
        ((q.num.natAbs ^ s : ℕ) : ℚ) / ((q.den ^ s : ℕ) : ℚ) := by
      calc
        ((r.num.natAbs : ℚ) / (r.den : ℚ)) = r := hr_eq.symm
        _ = q ^ s := hq
        _ = ((q.num.natAbs : ℚ) / (q.den : ℚ)) ^ s := by rw [← hq_eq]
        _ = ((q.num.natAbs ^ s : ℕ) : ℚ) / ((q.den ^ s : ℕ) : ℚ) := by
              rw [div_pow]; push_cast; rfl
    have hcross_q : (r.num.natAbs : ℚ) * ((q.den ^ s : ℕ) : ℚ) =
        ((q.num.natAbs ^ s : ℕ) : ℚ) * (r.den : ℚ) := by
      have h1 : (r.den : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr r.den_nz
      have h2 : ((q.den ^ s : ℕ) : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr (pow_ne_zero s q.den_nz)
      exact (div_eq_div_iff h1 h2).mp hfrac
    have hcross : r.num.natAbs * q.den ^ s = q.num.natAbs ^ s * r.den := by
      exact_mod_cast hcross_q
    have hd1 : r.num.natAbs ∣ q.num.natAbs ^ s := by
      have h : r.num.natAbs ∣ q.num.natAbs ^ s * r.den := ⟨q.den ^ s, hcross.symm⟩
      exact (r.reduced.dvd_mul_right).mp h
    have hd2 : q.num.natAbs ^ s ∣ r.num.natAbs := by
      have h : q.num.natAbs ^ s ∣ r.num.natAbs * q.den ^ s := ⟨r.den, hcross⟩
      exact (hcop.dvd_mul_right).mp h
    have hnum_eq : r.num.natAbs = q.num.natAbs ^ s := Nat.dvd_antisymm hd1 hd2
    have hden_eq : r.den = q.den ^ s := by
      have hnum_pos : 0 < r.num.natAbs := by
        have hne : r.num ≠ 0 := Rat.num_ne_zero.mpr (ne_of_gt hr)
        exact Int.natAbs_pos.mpr hne
      rw [hnum_eq] at hcross
      exact (Nat.mul_left_cancel (by rw [← hnum_eq]; exact hnum_pos) hcross.symm)
    exact ⟨q.num.natAbs, q.den, hnum_eq, hden_eq⟩
  -- Pick odd `s > r.num.natAbs + r.den + 3`: for any `a ≥ 2`, `a^s ≥ 2^s > s > r.num.natAbs`!
  let s : ℕ := 2 * (r.num.natAbs + r.den + 2) + 1
  rcases hnat_root s (by omega) (by omega) with ⟨a, b, ha, hb⟩
  have ha1 : a = 1 := by
    by_cases ha0 : a = 0
    · subst ha0
      have h0 : r.num.natAbs = 0 := by simpa [s] using ha
      have hne : r.num ≠ 0 := Rat.num_ne_zero.mpr (ne_of_gt hr)
      exact absurd (Int.natAbs_eq_zero.mp h0) hne
    · by_contra hne1
      have ha2 : 2 ≤ a := by omega
      have hlt : s < 2 ^ s := Nat.lt_two_pow_self
      have hle : 2 ^ s ≤ a ^ s := Nat.pow_le_pow_left ha2 s
      omega
  have hb1 : b = 1 := by
    by_cases hb0 : b = 0
    · subst hb0
      have h0 : r.den = 0 := by simp [s] at hb
      exact absurd h0 r.den_nz
    · by_contra hne1
      have hb2 : 2 ≤ b := by omega
      have hlt : s < 2 ^ s := Nat.lt_two_pow_self
      have hle : 2 ^ s ≤ b ^ s := Nat.pow_le_pow_left hb2 s
      omega
  have hnum1 : r.num = 1 := by
    have h1 : r.num.natAbs = 1 := by simpa [ha1] using ha
    have hnn : 0 ≤ r.num := Rat.num_nonneg.mpr (le_of_lt hr)
    omega
  have hden1 : r.den = 1 := by simpa [hb1] using hb
  rw [← Rat.num_div_den r, hnum1, hden1]
  norm_num

/-- Branch-Compatibility Obstruction (Proposition 4.A.1 & §6.1):
    If a parent-independent 2→4 encoder split `(a, b)` of positive rationals (`a + b = 1`)
    commutes across every branching diagram `2 → 4 → 4s` and `2 → 2s → 4s` (forcing `b / a = q_s^s`
    for every odd `s ≥ 3`), then `a = 1/2`, which lies OUTSIDE `ℤ_(2)` (`¬ IsLocalAt 2 a`). -/
theorem branch_consistency_obstruction {a b : ℚ} (ha : 0 < a) (hb : 0 < b) (hsum : a + b = 1)
    (hbranch : ∀ s : ℕ, 3 ≤ s → s % 2 = 1 → ∃ q : ℚ, b / a = q ^ s) :
    a = 1 / 2 ∧ ¬ ATF.Core.IsLocalAt 2 a := by
  have hrat : b / a = 1 := rat_eq_one_of_all_odd_roots (div_pos hb ha) hbranch
  have hab : b = a := (div_eq_one_iff_eq (ne_of_gt ha)).mp hrat
  have ha_half : a = 1 / 2 := by linarith
  refine ⟨ha_half, ?_⟩
  rw [ha_half]
  unfold ATF.Core.IsLocalAt
  norm_num

end BranchObstruction

/-! ## 4. Finite GFT Rational Stochastic Roots (`m ∣ 6`) and Symmetry Breaking (Theorem 5.13) -/

section GFTRationalRoots

/-- Necessity of `m ∣ 6` for Rational Stochastic Roots of the Bare GFT Transfer (Theorem 5.13):
    If a rational `m`-th root (`m ≥ 1`) acts on the 2-dimensional `7^(-3)` eigenspace with
    determinant `d ∈ ℚ` satisfying `d^m = 7^(-6)`, then `m ∣ 6`! -/
theorem gft_rational_root_necessity {m : ℕ} (hm : 1 ≤ m) {d : ℚ}
    (hdet : d ^ m = (1 : ℚ) / (7 ^ 6 : ℚ)) : m ∣ 6 := by
  -- Express `d` in lowest terms `a / b` (`gcd(a.natAbs, b) = 1`): then `a.natAbs^m = 1` and `b^m = 7^6`!
  have hd_ne : d ≠ 0 := by
    intro h0
    rw [h0, zero_pow (by omega)] at hdet
    norm_num at hdet
  have hcop : Nat.Coprime (d.num.natAbs ^ m) (d.den ^ m) := d.reduced.pow m m
  have hpow_abs : |d| ^ m = (1 : ℚ) / (7 ^ 6 : ℚ) := by
    rw [← abs_pow, hdet]
    norm_num
  have habs_eq : |d| = ((d.num.natAbs : ℕ) : ℚ) / (d.den : ℚ) := by
    have h1 : d = (d.num : ℚ) / (d.den : ℚ) := (Rat.num_div_den d).symm
    conv_lhs => rw [h1]
    have hden_abs : |(d.den : ℚ)| = (d.den : ℚ) := abs_of_pos (Nat.cast_pos.mpr d.pos)
    rw [abs_div, hden_abs]
    have hnum : |(d.num : ℚ)| = (d.num.natAbs : ℚ) := by
      rcases Int.natAbs_eq d.num with h | h
      · conv_lhs => rw [h]
        simp
      · conv_lhs => rw [h]
        simp
    rw [hnum]
  rw [habs_eq, div_pow] at hpow_abs
  have hcross_q : ((d.num.natAbs ^ m : ℕ) : ℚ) * ((7 ^ 6 : ℕ) : ℚ) =
      (1 : ℚ) * ((d.den ^ m : ℕ) : ℚ) := by
    have h1 : (d.den : ℚ) ^ m ≠ 0 := pow_ne_zero m (Nat.cast_ne_zero.mpr d.den_nz)
    have h2 : (7 : ℚ) ^ 6 ≠ 0 := by norm_num
    push_cast at hpow_abs ⊢
    exact (div_eq_div_iff h1 h2).mp hpow_abs
  have hcross : d.num.natAbs ^ m * 7 ^ 6 = d.den ^ m := by
    have h : d.num.natAbs ^ m * 7 ^ 6 = 1 * d.den ^ m := by exact_mod_cast hcross_q
    simpa using h
  have hnum_dvd : d.num.natAbs ^ m ∣ 1 := by
    have h : d.num.natAbs ^ m ∣ d.den ^ m := ⟨7 ^ 6, hcross.symm⟩
    have h1 : d.num.natAbs ^ m ∣ Nat.gcd (d.num.natAbs ^ m) (d.den ^ m) := Nat.dvd_gcd dvd_rfl h
    rwa [hcop.gcd_eq_one] at h1
  have hnum_eq1 : d.num.natAbs ^ m = 1 := Nat.eq_one_of_dvd_one hnum_dvd
  rw [hnum_eq1, one_mul] at hcross
  -- Now `d.den ^ m = 7 ^ 6`! Since `7` is prime, `d.den = 7^k` for some `k`, giving `k * m = 6`!
  have hd_dvd : d.den ∣ 7 ^ 6 := by
    have h1 : d.den ∣ d.den ^ m := dvd_pow_self d.den (by omega)
    rw [← hcross] at h1
    exact h1
  rw [Nat.dvd_prime_pow (by norm_num : Nat.Prime 7)] at hd_dvd
  rcases hd_dvd with ⟨k, _, hk⟩
  rw [hk, ← pow_mul] at hcross
  have hexp : k * m = 6 := Nat.pow_right_injective (by norm_num : 2 ≤ 7) hcross.symm
  exact ⟨k, by linarith⟩

/-- Mandatory Translation-Symmetry Breaking on the 9-Orbit Quotient (Theorem 5.13):
    A translation-invariant rational `m`-th root on `H = (ZMod 3)^2` is diagonal in the
    character basis with multipliers in `ℚ(ω)` (`ω^2 + ω + 1 = 0`). The ratio `r = a + b ω`
    between a `7^(-3)` multiplier and a `7^(-2)` multiplier satisfies `r^m = 1/7` in `ℚ(ω)`:
    1. Its field norm `N(r) = a^2 - a b + b^2 ∈ ℚ` satisfies `N(r)^m = 1/49`, forcing `m ∣ 2`;
    2. At `m = 2`, `(a + b ω)^2 = (a^2 - b^2) + (2ab - b^2) ω = 1/7` has NO solution in `ℚ`!
    Hence `m = 1` is the ONLY translation-invariant rational root! -/
theorem gft_translation_invariant_root_impossible {m : ℕ} (hm : 1 ≤ m) {a b : ℚ}
    (hnorm : (a ^ 2 - a * b + b ^ 2) ^ m = (1 : ℚ) / 49)
    (hsq_if2 : m = 2 → a ^ 2 - b ^ 2 = (1 : ℚ) / 7 ∧ 2 * a * b - b ^ 2 = 0) :
    m = 1 := by
  -- Step 1: `m ∣ 2` from `N(r)^m = 1/7^2` (exact same prime-power proof!)
  have hN_nonneg : 0 ≤ a ^ 2 - a * b + b ^ 2 := by nlinarith [sq_nonneg (2 * a - b), sq_nonneg b]
  let N : ℚ := a ^ 2 - a * b + b ^ 2
  have hN_pow : N ^ m = (1 : ℚ) / (7 ^ 2 : ℚ) := by
    rw [show (7 ^ 2 : ℚ) = 49 by norm_num]
    exact hnorm
  have hN_ne : N ≠ 0 := by
    intro h0
    rw [h0, zero_pow (by omega)] at hN_pow
    norm_num at hN_pow
  have hN_pos : 0 < N := lt_of_le_of_ne hN_nonneg (Ne.symm hN_ne)
  have hN_num_nn : 0 ≤ N.num := Rat.num_nonneg.mpr (le_of_lt hN_pos)
  have hN_eq : N = ((N.num.natAbs : ℕ) : ℚ) / (N.den : ℚ) := by
    have h1 : (N.num.natAbs : ℤ) = N.num := Int.natAbs_of_nonneg hN_num_nn
    conv_lhs => rw [← Rat.num_div_den N, ← h1]
    simp
  rw [hN_eq, div_pow] at hN_pow
  have hcross_q : ((N.num.natAbs ^ m : ℕ) : ℚ) * ((7 ^ 2 : ℕ) : ℚ) =
      (1 : ℚ) * ((N.den ^ m : ℕ) : ℚ) := by
    have h1 : (N.den : ℚ) ^ m ≠ 0 := pow_ne_zero m (Nat.cast_ne_zero.mpr N.den_nz)
    have h2 : (7 : ℚ) ^ 2 ≠ 0 := by norm_num
    push_cast at hN_pow ⊢
    exact (div_eq_div_iff h1 h2).mp hN_pow
  have hcross : N.num.natAbs ^ m * 7 ^ 2 = N.den ^ m := by
    have h : N.num.natAbs ^ m * 7 ^ 2 = 1 * N.den ^ m := by exact_mod_cast hcross_q
    simpa using h
  have hcop : Nat.Coprime (N.num.natAbs ^ m) (N.den ^ m) := N.reduced.pow m m
  have hnum_eq1 : N.num.natAbs ^ m = 1 := by
    have h : N.num.natAbs ^ m ∣ N.den ^ m := ⟨7 ^ 2, hcross.symm⟩
    have h1 : N.num.natAbs ^ m ∣ Nat.gcd (N.num.natAbs ^ m) (N.den ^ m) := Nat.dvd_gcd dvd_rfl h
    rw [hcop.gcd_eq_one] at h1
    exact Nat.eq_one_of_dvd_one h1
  rw [hnum_eq1, one_mul] at hcross
  have hd_dvd : N.den ∣ 7 ^ 2 := by
    have h1 : N.den ∣ N.den ^ m := dvd_pow_self N.den (by omega)
    rwa [← hcross] at h1
  rw [Nat.dvd_prime_pow (by norm_num : Nat.Prime 7)] at hd_dvd
  rcases hd_dvd with ⟨k, _, hk⟩
  rw [hk, ← pow_mul] at hcross
  have hexp : k * m = 2 := Nat.pow_right_injective (by norm_num : 2 ≤ 7) hcross.symm
  have hm_cases : m = 1 ∨ m = 2 := by
    have hdvd2 : m ∣ 2 := ⟨k, by linarith⟩
    have hle2 : m ≤ 2 := Nat.le_of_dvd (by norm_num) hdvd2
    omega
  rcases hm_cases with rfl | rfl
  · rfl
  · -- Step 2: Rule out `m = 2`: `2ab - b^2 = 0` forces `b = 0` or `b = 2a`!
    rcases hsq_if2 rfl with ⟨hre, him⟩
    have hfact : b * (2 * a - b) = 0 := by linarith
    rcases mul_eq_zero.mp hfact with hb0 | h2ab
    · -- Case `b = 0`: `a^2 = 1/7` impossible in `ℚ`!
      rw [hb0] at hre
      have ha2 : a ^ 2 = (1 : ℚ) / 7 := by linarith
      have ha_ne : a ≠ 0 := by intro h0; rw [h0] at ha2; norm_num at ha2
      have hq : ((a.num.natAbs ^ 2 : ℕ) : ℚ) / ((a.den ^ 2 : ℕ) : ℚ) = (1 : ℚ) / 7 := by
        have h1 : |a| ^ 2 = (1 : ℚ) / 7 := by simpa [sq_abs] using ha2
        have h2 : |a| = (a.num.natAbs : ℚ) / (a.den : ℚ) := by
          have h3 : a = (a.num : ℚ) / (a.den : ℚ) := (Rat.num_div_den a).symm
          conv_lhs => rw [h3]
          have hden_abs : |(a.den : ℚ)| = (a.den : ℚ) := abs_of_pos (Nat.cast_pos.mpr a.pos)
          rw [abs_div, hden_abs]
          have hnum : |(a.num : ℚ)| = (a.num.natAbs : ℚ) := by
            rcases Int.natAbs_eq a.num with h | h
            · conv_lhs => rw [h]
              simp
            · conv_lhs => rw [h]
              simp
          rw [hnum]
        rw [h2, div_pow] at h1
        simpa using h1
      have hcr : a.num.natAbs ^ 2 * 7 = a.den ^ 2 := by
        have h1 : ((a.den ^ 2 : ℕ) : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr (pow_ne_zero 2 a.den_nz)
        have h2 := (div_eq_div_iff h1 (by norm_num : (7 : ℚ) ≠ 0)).mp hq
        have h3 : a.num.natAbs ^ 2 * 7 = 1 * a.den ^ 2 := by exact_mod_cast h2
        simpa using h3
      have hcop_a : Nat.Coprime (a.num.natAbs ^ 2) (a.den ^ 2) := a.reduced.pow 2 2
      have ha_num1 : a.num.natAbs ^ 2 = 1 := by
        have h1 : a.num.natAbs ^ 2 ∣ a.den ^ 2 := ⟨7, hcr.symm⟩
        have h2 : a.num.natAbs ^ 2 ∣ Nat.gcd (a.num.natAbs ^ 2) (a.den ^ 2) := Nat.dvd_gcd dvd_rfl h1
        rw [hcop_a.gcd_eq_one] at h2
        exact Nat.eq_one_of_dvd_one h2
      rw [ha_num1, one_mul] at hcr
      have h7 : a.den ∣ 7 := by
        have h1 : a.den ∣ a.den ^ 2 := dvd_pow_self a.den (by norm_num)
        rwa [← hcr] at h1
      have hcases := (Nat.dvd_prime (by norm_num : Nat.Prime 7)).mp h7
      rcases hcases with hd1 | hd7
      · rw [hd1] at hcr; norm_num at hcr
      · rw [hd7] at hcr; norm_num at hcr
    · -- Case `b = 2a`: `a^2 - b^2 = -3 a^2 = 1/7` impossible since `-3 a^2 ≤ 0 < 1/7`!
      have hb_eq : b = 2 * a := by linarith
      rw [hb_eq] at hre
      nlinarith [sq_nonneg a]

/-- Common odd denominator `D₆ = 30,438,639` of the exact 9×9 rational sixth root `T₆` (Eq. (95)). -/
def gftSixthDen : ℤ := 30438639

/-- Exact integer numerator matrix `N₆ = D₆ · T₆` on the 9-orbit quotient `H` (Theorem 5.13). -/
def gftSixthNum : Matrix (Fin 9) (Fin 9) ℤ :=
  !![16567021,  622972,  686668, 1610510, 1610510, 1610510,  2640512,  2576816,  2513120;
       665436,  665436,16545789, 1610510, 1610510, 1610510,  2513120,  2576816,  2640512;
       644204,16588253,  644204, 1610510, 1610510, 1610510,  2576816,  2576816,  2576816;
      2233482, 2233482, 2297178, 2254714, 2254714, 2254714,   385798,   322102, 16202455;
      2275946, 2275946, 2212250, 2254714, 2254714, 2254714, 16202455,   322102,   385798;
      2254714, 2254714, 2254714, 2254714, 2254714, 2254714,   322102, 16266151,   322102;
      1932612, 1932612, 1932612,16910355,  966306,  966306,  1932612,  1932612,  1932612;
      1932612, 1932612, 1932612,  966306,16910355,  966306,  1932612,  1932612,  1932612;
      1932612, 1932612, 1932612,  966306,  966306,16910355,  1932612,  1932612,  1932612]

/-- Exact integer square `N₆² = gftSixthNum * gftSixthNum` for fast kernel verification. -/
def gftSixthSq : Matrix (Fin 9) (Fin 9) ℤ :=
  !![301156761985101, 47959635615804, 47959635615804, 89254690637706, 88239118492602, 87223546347498, 89254690637706, 88239118492602, 87223546347498;
      47959635615804, 301156761985101, 47959635615804, 87223546347498, 88239118492602, 89254690637706, 88239118492602, 88239118492602, 88239118492602;
      47959635615804, 47959635615804, 301156761985101, 88239118492602, 88239118492602, 88239118492602, 87223546347498, 88239118492602, 89254690637706;
      87900594444234, 88916166589338, 87900594444234, 48636683712540, 47621111567436, 300818237936733, 88239118492602, 88239118492602, 88239118492602;
      88577642540970, 87562070395866, 88577642540970, 300818237936733, 47621111567436, 48636683712540, 88239118492602, 88239118492602, 88239118492602;
      88239118492602, 88239118492602, 88239118492602, 47621111567436, 301833810081837, 47621111567436, 88239118492602, 88239118492602, 88239118492602;
      87900594444234, 87900594444234, 88916166589338, 88239118492602, 88239118492602, 88239118492602, 48636683712540, 47621111567436, 300818237936733;
      88577642540970, 88577642540970, 87562070395866, 88239118492602, 88239118492602, 88239118492602, 300818237936733, 47621111567436, 48636683712540;
      88239118492602, 88239118492602, 88239118492602, 88239118492602, 88239118492602, 88239118492602, 47621111567436, 301833810081837, 47621111567436]

/-- Exact integer cube `N₆³ = gftSixthSq * gftSixthNum` for fast kernel verification. -/
def gftSixthCube : Matrix (Fin 9) (Fin 9) ℤ :=
  !![6160516559902726143309, 2123529170411462679756, 2139721502456035965852, 2915235979604390405304, 2899043647559817119208, 2882851315515243833112, 3043134964055558807622, 3010750299966412235430, 3026942632010985521526;
     2134324058441178203820, 2134324058441178203820, 6155119115887868381277, 2899043647559817119208, 2899043647559817119208, 2899043647559817119208, 3010750299966412235430, 3043134964055558807622, 3026942632010985521526;
     2128926614426320441788, 6165914003917583905341, 2128926614426320441788, 2882851315515243833112, 2899043647559817119208, 2915235979604390405304, 3026942632010985521526, 3026942632010985521526, 3026942632010985521526;
     2978912193179071625388, 2978912193179071625388, 2995104525223644911484, 2984309637193929387420, 2984309637193929387420, 2984309637193929387420, 2080896175594406545650, 6117883565085670009203, 2097088507638979831746;
     2984309637193929387420, 2984309637193929387420, 2984309637193929387420, 2984309637193929387420, 2984309637193929387420, 2984309637193929387420, 2097088507638979831746, 2097088507638979831746, 6101691233041096723107;
     2989707081208787149452, 2989707081208787149452, 2973514749164213863356, 2984309637193929387420, 2984309637193929387420, 2984309637193929387420, 6117883565085670009203, 2080896175594406545650, 2097088507638979831746;
     2936279198362015491282, 2952471530406588777378, 2936279198362015491282, 2182354497273092099958, 2166162165228518813862, 6203149554719782277415, 2941676642376873253314, 2941676642376873253314, 2941676642376873253314;
     2947074086391731015346, 2930881754347157729250, 2947074086391731015346, 6203149554719782277415, 2166162165228518813862, 2182354497273092099958, 2941676642376873253314, 2941676642376873253314, 2941676642376873253314;
     2941676642376873253314, 2941676642376873253314, 2941676642376873253314, 2166162165228518813862, 6219341886764355563511, 2166162165228518813862, 2941676642376873253314, 2941676642376873253314, 2941676642376873253314]

/-- Exact bare 9-orbit transfer numerator `343 · C_H` (`43` diagonal, `36` same group, `38` across groups). -/
def gftBareOrbitNum : Matrix (Fin 9) (Fin 9) ℤ :=
  fun y x =>
    if y = x then 43
    else if y.1 / 3 = x.1 / 3 then 36
    else 38

/-- Kernel-Verified Constructive Witness for Theorem 5.13 (`m ∣ 6` Sufficiency):
    `T₆ = gftSixthNum / 30438639` has:
    1. Odd denominator (`30438639 % 2 = 1`),
    2. Strictly positive entries (`∀ y x, 0 < gftSixthNum y x`),
    3. Doubly stochastic row and column sums (`∑ = 30438639`),
    4. Exact sixth power `343 · (gftSixthNum)^6 = 30438639^6 · gftBareOrbitNum`, i.e., `T₆^6 = C_H`! -/
theorem gft_sixth_root_verified :
    gftSixthDen % 2 = 1 ∧
    (∀ y x : Fin 9, 0 < gftSixthNum y x) ∧
    (∀ y : Fin 9, (∑ x : Fin 9, gftSixthNum y x) = gftSixthDen) ∧
    (∀ x : Fin 9, (∑ y : Fin 9, gftSixthNum y x) = gftSixthDen) ∧
    (343 : ℤ) • (gftSixthNum ^ 6) = (gftSixthDen ^ 6) • gftBareOrbitNum := by
  refine ⟨by decide, ?_, ?_, ?_, ?_⟩
  · intro y x; fin_cases y <;> fin_cases x <;> decide
  · intro y; fin_cases y <;> decide
  · intro x; fin_cases x <;> decide
  · have hsq : gftSixthNum * gftSixthNum = gftSixthSq := by
      ext y x; fin_cases y <;> fin_cases x <;> decide
    have hcube : gftSixthSq * gftSixthNum = gftSixthCube := by
      ext y x; fin_cases y <;> fin_cases x <;> decide
    have hpow6 : gftSixthNum ^ 6 = gftSixthCube * gftSixthCube := by
      calc
        gftSixthNum ^ 6 = (gftSixthNum * gftSixthNum * gftSixthNum) *
            (gftSixthNum * gftSixthNum * gftSixthNum) := by
              simp only [pow_succ, pow_zero, Matrix.one_mul, Matrix.mul_assoc]
        _ = (gftSixthSq * gftSixthNum) * (gftSixthSq * gftSixthNum) := by rw [hsq]
        _ = gftSixthCube * gftSixthCube := by rw [hcube]
    rw [hpow6]
    ext y x
    fin_cases y <;> fin_cases x <;> decide

end GFTRationalRoots

end Noetarium.Field.ATF.Refinement

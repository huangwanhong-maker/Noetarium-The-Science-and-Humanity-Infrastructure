/-!
# Noetarium.Probing.SchurDecimation

Pure zero-dependency, machine-checked (`F2`, zero-`sorry`, standard axioms only)
formalization of field-theoretic multi-scale factor decimation via exact Schur
complements, bare-versus-mediated coupling confounding, frequency-resolved bare
coupling separation, discrete Mori-Zwanzig memory kernel persistence, and
non-commutativity of sequential perturbation and policy operators (ADR 0262).
-/

namespace Noetarium.Probing.SchurDecimation

/-! ## 1. Exact Block Schur-Complement Decimation -/

/-- Exact cleared-denominator Schur complement `aFF * aSS - aSF * aFS` of a
    2x2 coupled fast-slow linear block operator `[[aSS, aSF], [aFS, aFF]]`. -/
def schurNum (aSS aSF aFS aFF : Int) : Int :=
  aFF * aSS - aSF * aFS

/-- **Theorem 1.1 (Exact Block Schur-Complement Elimination):**
    Eliminating the latent fast coordinate `xF` from the coupled linear system
    `aSS * xS + aSF * xF = jS` and `aFS * xS + aFF * xF = 0` yields the exact
    decimated observable equation `schurNum aSS aSF aFS aFF * xS = aFF * jS`. -/
theorem schur_elimination_exact (aSS aSF aFS aFF xS xF jS : Int)
    (hSlow : aSS * xS + aSF * xF = jS)
    (hFast : aFS * xS + aFF * xF = 0) :
    schurNum aSS aSF aFS aFF * xS = aFF * jS := by
  unfold schurNum
  grind

/-- **Theorem 1.2 (Converse Lifting of Reduced Solution):**
    Every solution `(xS, xF)` satisfying the Schur-decimated law
    `schurNum aSS aSF aFS aFF * xS = aFF * jS` together with the fast slaving
    equation `aFS * xS + aFF * xF = 0` (`aFF ≠ 0`) recovers the full coupled
    slow equation `aSS * xS + aSF * xF = jS` uniquely. -/
theorem schur_lifting_exact (aSS aSF aFS aFF xS xF jS : Int)
    (hFF : aFF ≠ 0)
    (hRed : schurNum aSS aSF aFS aFF * xS = aFF * jS)
    (hFast : aFS * xS + aFF * xF = 0) :
    aSS * xS + aSF * xF = jS := by
  unfold schurNum at hRed
  have hScaled : aFF * (aSS * xS + aSF * xF) = aFF * jS := by grind
  exact Int.eq_of_mul_eq_mul_left hFF hScaled

/-! ## 2. Bare-Zero Mediated-Nonzero Factor Confounding -/

/-- Cleared-denominator static effective off-diagonal coupling numerator
    `m01_bare * gammaF - g0F * gF1` after decimating a latent fast factor. -/
def effectiveOffDiagNum (m01_bare g0F gF1 gammaF : Int) : Int :=
  m01_bare * gammaF - g0F * gF1

/-- **Theorem 2.1 (Bare-Zero Mediated-Nonzero Confounding):**
    Even when observable slow factors 0 and 1 have strictly zero bare direct
    coupling (`m01_bare = 0`), eliminating a single latent fast factor coupled
    to both (`g0F ≠ 0`, `gF1 ≠ 0`) induces a strictly nonzero static effective
    coupling, proving that static single-scale factor analysis confounds
    indirect mediated pathways with direct edges. -/
theorem bare_zero_mediated_nonzero (g0F gF1 gammaF : Int)
    (h0 : g0F ≠ 0) (h1 : gF1 ≠ 0) :
    effectiveOffDiagNum 0 g0F gF1 gammaF ≠ 0 := by
  unfold effectiveOffDiagNum
  intro hEq
  have hProd : g0F * gF1 = 0 := by omega
  rcases Int.mul_eq_zero.mp hProd with h | h
  · exact h0 h
  · exact h1 h

/-! ## 3. Frequency-Resolved Bare vs. Mediated Separation -/

/-- Frequency-dependent complex Schur denominator `D(ω) = γ_F^2 + (ω τ_F)^2`. -/
def schurDenom (gammaF tauF omega : Int) : Int :=
  gammaF * gammaF + (omega * tauF) * (omega * tauF)

/-- Real mediated magnitude numerator `c * γ_F` of `|Re ΔM(ω)| = c γ_F / D(ω)`. -/
def mediatedRealNum (c gammaF : Int) : Int := c * gammaF

/-- Imaginary (reactive / phase-lag) mediated magnitude numerator `c * ω * τ_F`
    of `|Im ΔM(ω)| = c ω τ_F / D(ω)`. -/
def mediatedImagNum (c tauF omega : Int) : Int := c * omega * tauF

private theorem sq_nonneg_int (x : Int) : 0 ≤ x * x := by
  by_cases h : 0 ≤ x
  · exact Int.mul_nonneg h h
  · have hn : 0 ≤ -x := by omega
    have hp := Int.mul_nonneg hn hn
    grind

/-- **Theorem 3.1 (Strict Positivity of Frequency-Domain Schur Denominator):** -/
theorem schurDenom_pos (gammaF tauF omega : Int) (hG : 0 < gammaF) :
    0 < schurDenom gammaF tauF omega := by
  unfold schurDenom
  have h1 : 0 < gammaF * gammaF := Int.mul_pos hG hG
  have h2 : 0 ≤ (omega * tauF) * (omega * tauF) := sq_nonneg_int (omega * tauF)
  omega

/-- **Theorem 3.2 (Strict High-Frequency Attenuation of Mediated Coupling):**
    For `c > 0`, `γ_F > 0`, `τ_F > 0`, and `0 ≤ ω₁ < ω₂`, cross-multiplying
    `|Re ΔM(ω₂)| < |Re ΔM(ω₁)|` gives
    `c γ_F * D(ω₁) < c γ_F * D(ω₂)`, proving strict monotonic attenuation of
    mediated couplings at high probe frequencies while bare couplings remain flat. -/
theorem mediated_real_strict_decay (c gammaF tauF w1 w2 : Int)
    (hc : 0 < c) (hG : 0 < gammaF) (hT : 0 < tauF)
    (hw1 : 0 ≤ w1) (hlt : w1 < w2) :
    mediatedRealNum c gammaF * schurDenom gammaF tauF w1 <
      mediatedRealNum c gammaF * schurDenom gammaF tauF w2 := by
  unfold mediatedRealNum schurDenom
  have hCG : 0 < c * gammaF := Int.mul_pos hc hG
  have hDiff : 0 < (w2 * tauF) * (w2 * tauF) - (w1 * tauF) * (w1 * tauF) := by
    have hFactor :
        (w2 * tauF) * (w2 * tauF) - (w1 * tauF) * (w1 * tauF) =
          (w2 - w1) * (w2 + w1) * (tauF * tauF) := by grind
    rw [hFactor]
    have h1 : 0 < w2 - w1 := by omega
    have h2 : 0 < w2 + w1 := by omega
    have h3 : 0 < tauF * tauF := Int.mul_pos hT hT
    exact Int.mul_pos (Int.mul_pos h1 h2) h3
  have hProd : 0 < (c * gammaF) *
      ((w2 * tauF) * (w2 * tauF) - (w1 * tauF) * (w1 * tauF)) :=
    Int.mul_pos hCG hDiff
  grind

/-- **Theorem 3.3 (Inverse-Square High-Frequency Envelope):**
    Cross-multiplying `|Re ΔM(ω)| ≤ c γ_F / (ω τ_F)^2` yields
    `c γ_F * (ω τ_F)^2 ≤ c γ_F * D(ω)`. -/
theorem mediated_real_inv_sq_bound (c gammaF tauF omega : Int)
    (hc : 0 ≤ c) (hG : 0 ≤ gammaF) :
    mediatedRealNum c gammaF * ((omega * tauF) * (omega * tauF)) ≤
      mediatedRealNum c gammaF * schurDenom gammaF tauF omega := by
  unfold mediatedRealNum schurDenom
  have h1 : 0 ≤ c * gammaF := Int.mul_nonneg hc hG
  have h2 : 0 ≤ gammaF * gammaF := sq_nonneg_int gammaF
  have h3 : 0 ≤ (c * gammaF) * (gammaF * gammaF) := Int.mul_nonneg h1 h2
  grind

/-- **Theorem 3.4 (Zero Static Phase Lag):**
    At DC (`ω = 0`), the mediated reactive phase-lag response vanishes identically. -/
theorem mediated_imag_dc_zero (c tauF : Int) :
    mediatedImagNum c tauF 0 = 0 := by
  unfold mediatedImagNum
  grind

/-- **Theorem 3.5 (AM-GM Peak Bound for Mediated Phase-Lag Susceptibility):**
    Cross-multiplying `|Im ΔM(ω)| ≤ c / (2 γ_F)` yields
    `2 γ_F * (c ω τ_F) ≤ c * (γ_F^2 + (ω τ_F)^2)` for all `c ≥ 0`, with exact
    equality attained at the fast relaxation frequency `ω τ_F = γ_F`. -/
theorem mediated_imag_peak_bound (c gammaF tauF omega : Int) (hc : 0 ≤ c) :
    2 * gammaF * mediatedImagNum c tauF omega ≤
      c * schurDenom gammaF tauF omega := by
  unfold mediatedImagNum schurDenom
  have hSq : 0 ≤ (gammaF - omega * tauF) * (gammaF - omega * tauF) :=
    sq_nonneg_int (gammaF - omega * tauF)
  have hProd : 0 ≤ c * ((gammaF - omega * tauF) * (gammaF - omega * tauF)) :=
    Int.mul_nonneg hc hSq
  grind

theorem mediated_imag_peak_attained (c gammaF tauF omega : Int)
    (hRes : omega * tauF = gammaF) :
    2 * gammaF * mediatedImagNum c tauF omega =
      c * schurDenom gammaF tauF omega := by
  unfold mediatedImagNum schurDenom
  grind

/-! ## 4. Discrete Mori-Zwanzig Memory Kernel & Non-Commutativity -/

/-- Exact integer-scaled discrete Mori-Zwanzig memory weight `c * (q - p)^k`,
    representing relaxation fraction `α = p / q`. -/
def mzWeight (c p q : Int) (k : Nat) : Int :=
  c * (q - p) ^ k

/-- **Theorem 4.1 (Persistent Non-Markovian Memory Under Finite Scale Separation):**
    Whenever fast relaxation is incomplete (`p < q`) and coupling `c ≠ 0`,
    every finite-lag Mori-Zwanzig memory weight `mzWeight c p q k` is strictly
    nonzero. -/
theorem mz_memory_nonzero_finite_scale (c p q : Int) (k : Nat)
    (hc : c ≠ 0) (hlt : p < q) :
    mzWeight c p q k ≠ 0 := by
  unfold mzWeight
  have hqp : q - p ≠ 0 := by omega
  have hPow : ∀ n : Nat, (q - p) ^ n ≠ 0 := by
    intro n
    induction n with
    | zero => simp
    | succ m ih =>
      intro h0
      rw [Int.pow_succ] at h0
      rcases Int.mul_eq_zero.mp h0 with hm | hbase
      · exact ih hm
      · exact hqp hbase
  intro h0
  rcases Int.mul_eq_zero.mp h0 with h1 | h2
  · exact hc h1
  · exact hPow k h2

/-- **Theorem 4.2 (Instantaneous Adiabatic Markov Limit):**
    When relaxation is instantaneous (`p = q`), every positive-lag memory weight
    `k ≥ 1` vanishes identically, recovering memoryless Markovian closure. -/
theorem mz_memory_markov_adiabatic_limit (c q : Int) (k : Nat) (hk : 1 ≤ k) :
    mzWeight c q q k = 0 := by
  unfold mzWeight
  cases k with
  | zero => omega
  | succ m =>
    have hsub : q - q = 0 := by omega
    rw [hsub, Int.pow_succ]
    grind

/-- **Theorem 4.3 (Non-Commutativity of Sequential Perturbation / Policy Operators):**
    Coupled factor operators `T_A` and `T_B` fail to commute in general
    (`T_A (T_B v) ≠ T_B (T_A v)`), proving order sensitivity of staged probes
    and policy bundles. -/
def opA (v : Int × Int) : Int × Int := (2 * v.1 + v.2, v.2)
def opB (v : Int × Int) : Int × Int := (v.1, v.1 + 3 * v.2)

theorem sequential_operators_noncommutative :
    opA (opB (1, 1)) ≠ opB (opA (1, 1)) := by
  decide

end Noetarium.Probing.SchurDecimation

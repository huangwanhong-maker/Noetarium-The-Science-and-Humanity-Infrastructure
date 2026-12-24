import Noetarium.Field.ATF.Core
import Noetarium.Field.ATF.Realization
import Noetarium.Field.ATF.Refinement
import Noetarium.Field.ATF.LanguageAndProbes

/-!
# Noetarium.Field.ArithmeticTensorFields

Umbrella module for the Lean 4.36.0 formalization of **Arithmetic Tensor Fields (ATF)**:

- `Noetarium.Field.ATF.Core`: Local ring `ℤ_(p)`, dual-place evaluation homomorphisms
  (`archEval`, `modEval`), finite transport, lattice-basis invariance, weighted trace closure,
  exact normalization precision-loss (`k + α`), simultaneous archimedean collapse vs. modular
  persistence, and the 4×4 quantum Hadamard binary-rank control.
- `Noetarium.Field.ATF.Realization`: Context equivalence & maximal congruence theorem
  (Theorem 1.8), Smith-exponent free widths, two-copy strict compression, multi-prime CRT
  width identity, and the complete general Cross-Precision Strict Comparison Pareto
  Non-Simultaneity Theorem (`{(r, r), (1, r + 1)}`, Theorem 1.12).
- `Noetarium.Field.ATF.Refinement`: Unified 2-adic Lifting-the-Exponent law (specializing to
  both `q = 7` and `q = 3`), archimedean-vs.-2-adic subdivision limit divergence, uniform
  4-bit connected GFT substitution ceiling, general shared-randomness alphabet lower bound
  (`N - h + 1_{M ∤ h}`), renewal-vs.-persistence variance identity, inductive branch-consistency
  obstruction (`a = 1/2 ∉ ℤ_(2)`), and GFT rational stochastic roots (`m ∣ 6`, translation-symmetry
  breaking over `ℚ(ω)`, and kernel-verified exact 9×9 sixth root `T₆`).
- `Noetarium.Field.ATF.LanguageAndProbes`: Exact output-denominator growth bound `B_r`
  (Prop IX.26), binary-tree count vs. leftmost-depth width separation (Prop IX.23), 3-position
  one-bit compression reversal, calibrated latent-tree uniform distance-recovery threshold and
  pair-invisible corruption (Theorem 7.2 & Prop 7.A.1), general `𝔽_q` boundary rank-probe
  nullity/covering/information bounds (Theorems 8.2–8.4), and interior free-loop blindness.
-/

import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Basic.Real.Basic
import Mathlib.Tactic

/-!
# Noetarium.Field.MorphogeneticEA

Faithful (`F2`) algebraic, decision-theoretic, and statistical formalization of
**Morphogenetic Seed-Cell Evolutionary Algorithms: Practical Generative Compression,
Noisy Developmental Rollout, and Open-Environment Adaptation** (Wave 6 Paper P21; ADR 0247).

This module formalizes four core mathematical pillars with zero `sorry`, zero lookup tables,
and zero custom axioms:

1. **Unactivated-Branch MDL Erasure Hazard (`5` theorems):**
   Over cue-branched developmental seeds containing an active branch `b_0` (length `L_0`) and
   dormant plasticity branch(es) `b_1` (length `L_1 > 0`, triggered only under environmental
   cue `c_1`):
   - proves that pruning `b_1` preserves exact epoch-1 behavior and `0` epoch-1 loss
     (`pruneDormant_preserves_epoch1_behavior`);
   - proves that static epoch-1 MDL strictly prefers erasing `b_1` (`L_0 < L_0 + L_1`) with
     zero epoch-1 penalty (`naive_mdl_prefers_erasing_dormant_branch`);
   - proves that upon epoch-2 cue switch `c_1`, the MDL-pruned seed suffers `100%` adaptation
     loss (`= 1`) whereas the cue-guarded seed achieves `0` loss
     (`naive_mdl_erases_dormant_cue_branch`);
   - proves the exact shift-aware phase boundary `rho* = beta * L_1` separating preservation
     from compression (`shift_aware_mdl_preserves_dormant_branch`);
   - generalizes to `k` unseen cue branches (`multi_cue_erasure_regret_lower_bound`).

2. **Separated Developmental Membrane Schedule (`5` theorems):**
   On a developmental channel with signal gain `g_sig > 0` and perturbation noise gain
   `g_noise > 0`:
   - proves that any undifferentiated scalar attenuation `alpha != 0` leaves SNR identically
     invariant (`scalar_membrane_cannot_improve_snr`);
   - proves the exact multiplicative gain factorization `alpha_cue / alpha_noise`
     (`typed_membrane_snr_gain_factor`) and strict SNR improvement whenever
     `0 < alpha_noise < alpha_cue` (`typed_membrane_strictly_improves_snr`);
   - proves uniform dominance over every positive scalar attenuation schedule together with
     simultaneous noise attenuation and signal admission
     (`typed_membrane_beats_every_scalar_membrane`);
   - proves exponential compounding across `n`-stage developmental rollouts
     (`multistage_typed_membrane_compounds_snr`).

3. **Exact Shift-Dependent Adaptive Stopping DP `V(j, t)` (`6` theorems):**
   Over an arbitrary finite developmental state space `S`, Markov transition kernel `trans`,
   finite horizon `T`, salvage payoff `shiftValue`, and environmental shift risk `rho in [0, 1]`:
   - proves the exact forward-time Bellman equation (`adaptive_dp_bellman_equation`) and
     commit-value lower bound (`adaptive_dp_ge_commit`);
   - proves exact Bellman optimality over all deterministic stopping policies `pi : S -> Nat -> Bool`
     and exact attainment by `optimalStopPolicy` (`adaptive_dp_bellman_optimal`);
   - proves global antitonicity of `V(j, t)` in shift risk `rho`
     (`adaptive_dp_antitone_in_shift_risk`), strict decrease of continuation value under higher
     shift risk (`higher_shift_risk_lowers_continuation_value`), and monotone expansion of the
     optimal stopping region (`higher_shift_risk_expands_stopping_region`).

4. **Randomized Unbiased Pruning Audit via IPW (`4` theorems):**
   Over early-pruned developmental rollouts audited with probability `q > 0` and weighted by
   `1 / q`:
   - proves exact unbiasedness for arbitrary pruned-branch value `v`
     (`randomized_pruning_audit_unbiased`);
   - proves the exact variance identity `((1 - q) / q) * v^2` and strict variance reduction
     with audit rate `q` (`ipw_audit_variance_exact`);
   - proves finite-population Horvitz--Thompson total and mean unbiasedness under heterogeneous
     per-branch audit probabilities (`population_ipw_audit_unbiased`);
   - contrasts zero-audit deterministic pruning silent bias against zero-bias IPW auditing
     (`deterministic_zero_audit_silent_bias`).
-/

namespace Noetarium.Field.MorphogeneticEA

open scoped BigOperators

/-! ## 1. Unactivated-Branch MDL Erasure Hazard -/

/-- Binary environmental cue distinguishing epoch-1 (`c0`) from post-shift epoch-2 (`c1`). -/
inductive EnvCue where
  | c0 : EnvCue
  | c1 : EnvCue
  deriving DecidableEq, Repr

/-- A cue-branched developmental seed encoding an active base branch `baseBranch` (of
    description length `baseLen`) and an optional dormant plasticity branch `dormantBranch`
    (of description length `dormantLen`), activated only upon receiving cue `c1`. -/
structure CueSeed (α : Type*) where
  baseBranch : α
  baseLen : ℝ
  dormantBranch : Option α
  dormantLen : ℝ

/-- Total MDL description length of a cue-branched seed: active length `L_0`, plus
    `L_1` whenever a dormant plasticity branch is present. -/
def seedDescLen {α : Type*} (s : CueSeed α) : ℝ :=
  s.baseLen + if s.dormantBranch.isSome then s.dormantLen else 0

/-- Developmental expression map `Cultivate(s, c)`: expresses `baseBranch` under `c0`, and
    expresses `dormantBranch` (falling back to `baseBranch` if pruned) under `c1`. -/
def develop {α : Type*} (s : CueSeed α) (c : EnvCue) : α :=
  match c with
  | EnvCue.c0 => s.baseBranch
  | EnvCue.c1 => s.dormantBranch.getD s.baseBranch

/-- Naive MDL pruning operator that strips the unactivated dormant plasticity branch. -/
def pruneDormant {α : Type*} (s : CueSeed α) : CueSeed α :=
  { baseBranch := s.baseBranch
    baseLen := s.baseLen
    dormantBranch := none
    dormantLen := 0 }

/-- Normalized `0-1` adaptation loss against cue-indexed target phenotypes:
    `0` upon exact match, `1` (`100%` adaptation loss) upon mismatch. -/
def adaptLoss {α : Type*} [DecidableEq α] (target : EnvCue → α) (c : EnvCue) (p : α) : ℝ :=
  if p = target c then 0 else 1

/-- Static epoch-1 MDL objective observing only cue `c0`, with bit-cost weight `β`. -/
def epoch1MDL {α : Type*} [DecidableEq α] (target : EnvCue → α) (β : ℝ) (s : CueSeed α) : ℝ :=
  adaptLoss target EnvCue.c0 (develop s EnvCue.c0) + β * seedDescLen s

/-- Shift-aware two-epoch MDL objective with cue-switch risk `ρ` and bit-cost weight `β`. -/
def shiftAwareMDL {α : Type*} [DecidableEq α] (target : EnvCue → α) (ρ β : ℝ)
    (s : CueSeed α) : ℝ :=
  (1 - ρ) * adaptLoss target EnvCue.c0 (develop s EnvCue.c0)
    + ρ * adaptLoss target EnvCue.c1 (develop s EnvCue.c1)
    + β * seedDescLen s

/-- **Theorem 1 (Epoch-1 Observational Equivalence of Pruning):**
    Stripping the unactivated dormant branch leaves epoch-1 expressed phenotype and epoch-1
    adaptation loss identically unchanged. -/
theorem pruneDormant_preserves_epoch1_behavior {α : Type*} [DecidableEq α]
    (target : EnvCue → α) (s : CueSeed α) :
    develop (pruneDormant s) EnvCue.c0 = develop s EnvCue.c0 ∧
      adaptLoss target EnvCue.c0 (develop (pruneDormant s) EnvCue.c0) =
        adaptLoss target EnvCue.c0 (develop s EnvCue.c0) :=
  ⟨rfl, rfl⟩

/-- **Theorem 2 (Static Epoch-1 MDL Strictly Prefers Erasing Dormant Plasticity):**
    Whenever a cue-branched seed carries a dormant plasticity branch of strictly positive
    description length `L_1 > 0` and matches `target c0`, pruning `b_1` strictly lowers total
    description length (`L_0 < L_0 + L_1`), incurs `0` epoch-1 loss, and strictly lowers the
    static epoch-1 MDL score for every positive code-length weight `β > 0`. -/
theorem naive_mdl_prefers_erasing_dormant_branch {α : Type*} [DecidableEq α]
    (target : EnvCue → α) (β : ℝ) (s : CueSeed α)
    (hDorm : s.dormantBranch.isSome = true) (hLen : 0 < s.dormantLen)
    (hBeta : 0 < β) (hBase : s.baseBranch = target EnvCue.c0) :
    seedDescLen (pruneDormant s) < seedDescLen s ∧
      adaptLoss target EnvCue.c0 (develop (pruneDormant s) EnvCue.c0) = 0 ∧
      epoch1MDL target β (pruneDormant s) < epoch1MDL target β s := by
  have hLenLt : seedDescLen (pruneDormant s) < seedDescLen s := by
    simp only [seedDescLen, pruneDormant, Option.isSome_none, Bool.false_eq_true, ↓reduceIte,
      hDorm, add_zero]
    linarith
  have hLoss0 : adaptLoss target EnvCue.c0 (develop (pruneDormant s) EnvCue.c0) = 0 := by
    simp [adaptLoss, develop, pruneDormant, hBase]
  have hLossS : adaptLoss target EnvCue.c0 (develop s EnvCue.c0) = 0 := by
    simp [adaptLoss, develop, hBase]
  refine ⟨hLenLt, hLoss0, ?_⟩
  unfold epoch1MDL
  rw [hLoss0, hLossS, zero_add, zero_add]
  exact mul_lt_mul_of_pos_left hLenLt hBeta

/-- **Theorem 3 (Unactivated-Branch MDL Erasure Hazard):**
    Suppose epoch-2 cue `c1` demands a distinct target phenotype `target c1 != target c0`, and
    the cue-guarded seed encodes both `target c0` and dormant branch `some (target c1)` with
    length `L_1 > 0`. Then static epoch-1 MDL strictly selects the pruned seed over the
    cue-guarded seed, yet upon epoch-2 cue switch `c1`, the MDL-pruned seed suffers `100%`
    adaptation loss (`= 1`) while the cue-guarded seed achieves `0` adaptation loss. -/
theorem naive_mdl_erases_dormant_cue_branch {α : Type*} [DecidableEq α]
    (target : EnvCue → α) (β : ℝ) (s : CueSeed α)
    (hDistinct : target EnvCue.c0 ≠ target EnvCue.c1)
    (hBase : s.baseBranch = target EnvCue.c0)
    (hDorm : s.dormantBranch = some (target EnvCue.c1))
    (hLen : 0 < s.dormantLen) (hBeta : 0 < β) :
    epoch1MDL target β (pruneDormant s) < epoch1MDL target β s ∧
      adaptLoss target EnvCue.c1 (develop (pruneDormant s) EnvCue.c1) = 1 ∧
      adaptLoss target EnvCue.c1 (develop s EnvCue.c1) = 0 := by
  have hIsSome : s.dormantBranch.isSome = true := by simp [hDorm]
  have hPref := naive_mdl_prefers_erasing_dormant_branch target β s hIsSome hLen hBeta hBase
  refine ⟨hPref.2.2, ?_, ?_⟩
  · simp [adaptLoss, develop, pruneDormant, hBase, hDistinct]
  · simp [adaptLoss, develop, hDorm]

/-- **Theorem 4 (Exact Shift-Aware MDL Preservation Phase Boundary `rho* = beta * L_1`):**
    Under the two-epoch shift-aware MDL objective with cue-switch risk `ρ` and bit penalty
    `β > 0`:
    (a) whenever `β * L_1 < ρ`, the cue-guarded seed strictly beats naive pruning;
    (b) conversely, whenever `ρ < β * L_1` (including stationary `ρ = 0`), pruning strictly
        lowers total shift-aware MDL cost. -/
theorem shift_aware_mdl_preserves_dormant_branch {α : Type*} [DecidableEq α]
    (target : EnvCue → α) (ρ β : ℝ) (s : CueSeed α)
    (hDistinct : target EnvCue.c0 ≠ target EnvCue.c1)
    (hBase : s.baseBranch = target EnvCue.c0)
    (hDorm : s.dormantBranch = some (target EnvCue.c1)) :
    (β * s.dormantLen < ρ →
      shiftAwareMDL target ρ β s < shiftAwareMDL target ρ β (pruneDormant s)) ∧
    (ρ < β * s.dormantLen →
      shiftAwareMDL target ρ β (pruneDormant s) < shiftAwareMDL target ρ β s) := by
  have hS : shiftAwareMDL target ρ β s = β * (s.baseLen + s.dormantLen) := by
    simp [shiftAwareMDL, adaptLoss, develop, seedDescLen, hBase, hDorm]
  have hP : shiftAwareMDL target ρ β (pruneDormant s) = ρ + β * s.baseLen := by
    simp [shiftAwareMDL, adaptLoss, develop, seedDescLen, pruneDormant, hBase, hDistinct]
  constructor <;> intro h <;> rw [hS, hP] <;> linarith

/-- Multi-cue developmental seed with an active base branch and `k` dormant plasticity
    branches indexed by `Fin k`. -/
structure MultiCueSeed (α : Type*) (k : ℕ) where
  baseBranch : α
  baseLen : ℝ
  dormantBranches : Fin k → Option α
  dormantLens : Fin k → ℝ

/-- Total description length of a multi-cue seed. -/
def multiSeedDescLen {α : Type*} {k : ℕ} (s : MultiCueSeed α k) : ℝ :=
  s.baseLen + ∑ i : Fin k, if (s.dormantBranches i).isSome then s.dormantLens i else 0

/-- Naive static epoch-1 pruning stripping all `k` unactivated dormant cue branches. -/
def pruneAllDormant {α : Type*} {k : ℕ} (s : MultiCueSeed α k) : MultiCueSeed α k :=
  { baseBranch := s.baseBranch
    baseLen := s.baseLen
    dormantBranches := fun _ => none
    dormantLens := fun _ => 0 }

/-- Post-shift cumulative adaptation loss across all `k` unseen environmental cues. -/
def multiDormantLoss {α : Type*} [DecidableEq α] {k : ℕ}
    (targetDormant : Fin k → α) (s : MultiCueSeed α k) : ℝ :=
  ∑ i : Fin k, if (s.dormantBranches i).getD s.baseBranch = targetDormant i then 0 else 1

/-- **Theorem 5 (Multi-Cue Dormant Erasure Regret Lower Bound):**
    Across `k >= 1` unactivated dormant cue branches with strictly positive lengths `L_i > 0`
    and unseen targets distinct from `baseBranch`, naive static pruning strictly reduces
    description length by `sum L_i` while incurring exact cumulative post-shift loss `k`
    (`100%` failure across every unseen cue) against `0` loss for the cue-guarded seed. -/
theorem multi_cue_erasure_regret_lower_bound {α : Type*} [DecidableEq α] {k : ℕ}
    (hk : 0 < k) (targetDormant : Fin k → α) (s : MultiCueSeed α k)
    (hDistinct : ∀ i : Fin k, s.baseBranch ≠ targetDormant i)
    (hDorm : ∀ i : Fin k, s.dormantBranches i = some (targetDormant i))
    (hLen : ∀ i : Fin k, 0 < s.dormantLens i) :
    multiSeedDescLen (pruneAllDormant s) < multiSeedDescLen s ∧
      multiSeedDescLen s - multiSeedDescLen (pruneAllDormant s) = ∑ i : Fin k, s.dormantLens i ∧
      multiDormantLoss targetDormant (pruneAllDormant s) = (k : ℝ) ∧
      multiDormantLoss targetDormant s = 0 := by
  have hPrunedLen : multiSeedDescLen (pruneAllDormant s) = s.baseLen := by
    simp [multiSeedDescLen, pruneAllDormant]
  have hFullLen : multiSeedDescLen s = s.baseLen + ∑ i : Fin k, s.dormantLens i := by
    unfold multiSeedDescLen
    congr 1
    apply Finset.sum_congr rfl
    intro i _
    simp [hDorm i]
  have hSumPos : 0 < ∑ i : Fin k, s.dormantLens i := by
    have hne : (Finset.univ : Finset (Fin k)).Nonempty := by
      exact ⟨⟨0, hk⟩, Finset.mem_univ _⟩
    exact Finset.sum_pos (fun i _ => hLen i) hne
  refine ⟨?_, ?_, ?_, ?_⟩
  · rw [hPrunedLen, hFullLen]
    linarith
  · rw [hPrunedLen, hFullLen]
    ring
  · unfold multiDormantLoss pruneAllDormant
    have hTerm : ∀ i : Fin k,
        (if (Option.none : Option α).getD s.baseBranch = targetDormant i then (0 : ℝ) else 1) = 1 := by
      intro i
      simp [hDistinct i]
    calc
      ∑ i : Fin k, (if (Option.none : Option α).getD s.baseBranch = targetDormant i then (0 : ℝ) else 1)
          = ∑ _i : Fin k, (1 : ℝ) := Finset.sum_congr rfl (fun i _ => hTerm i)
      _ = (k : ℝ) := by simp
  · unfold multiDormantLoss
    have hTerm : ∀ i : Fin k,
        (if (s.dormantBranches i).getD s.baseBranch = targetDormant i then (0 : ℝ) else 1) = 0 := by
      intro i
      simp [hDorm i]
    calc
      ∑ i : Fin k, (if (s.dormantBranches i).getD s.baseBranch = targetDormant i then (0 : ℝ) else 1)
          = ∑ _i : Fin k, (0 : ℝ) := Finset.sum_congr rfl (fun i _ => hTerm i)
      _ = 0 := by simp

/-! ## 2. Separated Developmental Membrane Schedule -/

/-- Baseline signal-to-noise ratio `g_sig / g_noise` of an unfiltered environmental channel. -/
noncomputable def channelSNR (g_sig g_noise : ℝ) : ℝ :=
  g_sig / g_noise

/-- Output SNR under an undifferentiated scalar developmental membrane `α`. -/
noncomputable def scalarMembraneSNR (α g_sig g_noise : ℝ) : ℝ :=
  (α * g_sig) / (α * g_noise)

/-- Output SNR under a separated two-gate developmental membrane `(α_cue, α_noise)` decoupling
    information admission `α_cue` from perturbation/damage buffering `α_noise`. -/
noncomputable def typedMembraneSNR (α_cue α_noise g_sig g_noise : ℝ) : ℝ :=
  (α_cue * g_sig) / (α_noise * g_noise)

/-- **Theorem 6 (Scalar Membrane SNR Invariance):**
    Any undifferentiated scalar attenuation `α != 0` (in particular every `α in (0, 1]`)
    cancels identically between signal and noise, leaving SNR completely invariant. -/
theorem scalar_membrane_cannot_improve_snr (α g_sig g_noise : ℝ)
    (hα : α ≠ 0) (hg : g_noise ≠ 0) :
    scalarMembraneSNR α g_sig g_noise = channelSNR g_sig g_noise := by
  unfold scalarMembraneSNR channelSNR
  field_simp [hα, hg]

/-- **Theorem 7 (Typed Membrane Multiplicative SNR Gain Factorization):**
    A separated two-gate membrane multiplies channel SNR by the exact gate selectivity ratio
    `α_cue / α_noise`. -/
theorem typed_membrane_snr_gain_factor (α_cue α_noise g_sig g_noise : ℝ)
    (hNoise : α_noise ≠ 0) (hg : g_noise ≠ 0) :
    typedMembraneSNR α_cue α_noise g_sig g_noise =
      (α_cue / α_noise) * channelSNR g_sig g_noise := by
  unfold typedMembraneSNR channelSNR
  field_simp [hNoise, hg]

/-- **Theorem 8 (Separated Two-Gate Membrane Strictly Improves SNR):**
    Whenever `0 < g_sig`, `0 < g_noise`, and the noise gate is strictly tighter than the cue
    admission gate (`0 < α_noise < α_cue`), the typed two-gate membrane strictly increases
    channel SNR. -/
theorem typed_membrane_strictly_improves_snr (α_cue α_noise g_sig g_noise : ℝ)
    (hSig : 0 < g_sig) (hGNoise : 0 < g_noise)
    (hANoise : 0 < α_noise) (hGate : α_noise < α_cue) :
    channelSNR g_sig g_noise < typedMembraneSNR α_cue α_noise g_sig g_noise := by
  rw [typed_membrane_snr_gain_factor α_cue α_noise g_sig g_noise (ne_of_gt hANoise) (ne_of_gt hGNoise)]
  have hRatio : 1 < α_cue / α_noise := (one_lt_div hANoise).2 hGate
  have hSnrPos : 0 < channelSNR g_sig g_noise := div_pos hSig hGNoise
  nlinarith

/-- **Theorem 9 (Uniform Dominance of Typed Membrane Over Every Scalar Attenuation):**
    A typed membrane with `0 < α_noise < α_cue` strictly outperforms EVERY positive scalar
    attenuation `α > 0` in output SNR, while achieving strictly lower transmitted noise damage
    than any looser scalar `α > α_noise` and strictly stronger cue admission than any tighter
    scalar `α < α_cue`. -/
theorem typed_membrane_beats_every_scalar_membrane (α_cue α_noise g_sig g_noise : ℝ)
    (hSig : 0 < g_sig) (hGNoise : 0 < g_noise)
    (hANoise : 0 < α_noise) (hGate : α_noise < α_cue) :
    ∀ α : ℝ, 0 < α →
      scalarMembraneSNR α g_sig g_noise < typedMembraneSNR α_cue α_noise g_sig g_noise ∧
      (α_noise < α → α_noise * g_noise < α * g_noise) ∧
      (α < α_cue → α * g_sig < α_cue * g_sig) := by
  intro α hα
  refine ⟨?_, ?_, ?_⟩
  · rw [scalar_membrane_cannot_improve_snr α g_sig g_noise (ne_of_gt hα) (ne_of_gt hGNoise)]
    exact typed_membrane_strictly_improves_snr α_cue α_noise g_sig g_noise hSig hGNoise hANoise hGate
  · intro hlt
    exact mul_lt_mul_of_pos_right hlt hGNoise
  · intro hlt
    exact mul_lt_mul_of_pos_right hlt hSig

/-- **Theorem 10 (Multi-Stage Typed Membrane Exponential SNR Compounding):**
    Across an `n`-stage developmental cascade (`n >= 1`) with per-stage selectivity
    `α_cue i / α_noise i >= r > 1`, the cumulative typed membrane amplifies SNR by at least
    `r ^ n > 1`, whereas any `n`-stage scalar cascade (`α i != 0`) leaves SNR unchanged. -/
theorem multistage_typed_membrane_compounds_snr {n : ℕ} (hn : 0 < n)
    (α_cue α_noise α_scalar : Fin n → ℝ) (r g_sig g_noise : ℝ)
    (hr : 1 < r) (hSig : 0 < g_sig) (hGNoise : 0 < g_noise)
    (hANoise : ∀ i : Fin n, 0 < α_noise i)
    (hRatio : ∀ i : Fin n, r * α_noise i ≤ α_cue i)
    (hScalar : ∀ i : Fin n, α_scalar i ≠ 0) :
    (((∏ i : Fin n, α_scalar i) * g_sig) / ((∏ i : Fin n, α_scalar i) * g_noise) =
      channelSNR g_sig g_noise) ∧
    (r ^ n * channelSNR g_sig g_noise ≤
      ((∏ i : Fin n, α_cue i) * g_sig) / ((∏ i : Fin n, α_noise i) * g_noise)) ∧
    (channelSNR g_sig g_noise <
      ((∏ i : Fin n, α_cue i) * g_sig) / ((∏ i : Fin n, α_noise i) * g_noise)) := by
  have hProdScalarNe : (∏ i : Fin n, α_scalar i) ≠ 0 :=
    Finset.prod_ne_zero_iff.mpr (fun i _ => hScalar i)
  have hProdNoisePos : 0 < ∏ i : Fin n, α_noise i :=
    Finset.prod_pos (fun i _ => hANoise i)
  have hProdBound : r ^ n * (∏ i : Fin n, α_noise i) ≤ ∏ i : Fin n, α_cue i := by
    have h1 : ∏ i : Fin n, (r * α_noise i) ≤ ∏ i : Fin n, α_cue i := by
      classical
      have hGen : ∀ (s : Finset (Fin n)),
          ∏ i ∈ s, (r * α_noise i) ≤ ∏ i ∈ s, α_cue i := by
        intro s
        induction s using Finset.induction_on with
        | empty => simp
        | @insert a s ha ih =>
            rw [Finset.prod_insert ha, Finset.prod_insert ha]
            have hLhsNonneg : 0 ≤ ∏ i ∈ s, (r * α_noise i) :=
              Finset.prod_nonneg (fun i _ => mul_nonneg (by linarith) (le_of_lt (hANoise i)))
            have hCuePos : 0 ≤ α_cue a :=
              le_trans (mul_nonneg (by linarith) (le_of_lt (hANoise a))) (hRatio a)
            exact mul_le_mul (hRatio a) ih hLhsNonneg hCuePos
      exact hGen Finset.univ
    rw [Finset.prod_mul_distrib, Finset.prod_const, Finset.card_univ, Fintype.card_fin] at h1
    exact h1
  have hSnrPos : 0 < channelSNR g_sig g_noise := div_pos hSig hGNoise
  have hPowGtOne : 1 < r ^ n := one_lt_pow₀ hr (Nat.ne_of_gt hn)
  have hCascadeGe :
      r ^ n * channelSNR g_sig g_noise ≤
        ((∏ i : Fin n, α_cue i) * g_sig) / ((∏ i : Fin n, α_noise i) * g_noise) := by
    have hDenPos : 0 < (∏ i : Fin n, α_noise i) * g_noise := mul_pos hProdNoisePos hGNoise
    rw [channelSNR, show r ^ n * (g_sig / g_noise) =
      (r ^ n * (∏ i : Fin n, α_noise i) * g_sig) / ((∏ i : Fin n, α_noise i) * g_noise) by
      field_simp [ne_of_gt hProdNoisePos, ne_of_gt hGNoise]]
    apply div_le_div_of_nonneg_right _ (le_of_lt hDenPos)
    exact mul_le_mul_of_nonneg_right hProdBound (le_of_lt hSig)
  refine ⟨?_, hCascadeGe, ?_⟩
  · unfold channelSNR
    field_simp [hProdScalarNe, ne_of_gt hGNoise]
  · have hStrict : channelSNR g_sig g_noise < r ^ n * channelSNR g_sig g_noise := by nlinarith
    exact lt_of_lt_of_le hStrict hCascadeGe

/-! ## 3. Exact Shift-Dependent Adaptive Stopping DP `V(j, t)` -/

section AdaptiveStoppingDP

variable {S : Type*} [Fintype S]

/-- Recursive optimal value function indexed by remaining developmental steps `rem = T - t`. -/
noncomputable def dpValRem (ρ : ℝ) (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) : ℕ → S → ℝ
  | 0, j => commitValue j
  | rem + 1, j =>
      max (commitValue j)
        ((1 - ρ) * (∑ j' : S, trans j j' * dpValRem ρ commitValue shiftValue trans rem j')
          + ρ * shiftValue)

/-- Forward-time Bellman value function `V(j, t)` over horizon `T`:
    at `t = T`, `V(j, T) = commitValue j`; at `t < T`, `V(j, t)` maximizes between immediate
    commitment and one additional shift-risky developmental step. -/
noncomputable def dpVal (T : ℕ) (ρ : ℝ) (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) (j : S) (t : ℕ) : ℝ :=
  dpValRem ρ commitValue shiftValue trans (T - t) j

/-- Expected continuation value at state `j` and time `t` (`t < T`):
    `(1 - ρ) * E[V(j', t + 1) | j] + ρ * shiftValue`. -/
noncomputable def continuationVal (T : ℕ) (ρ : ℝ) (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) (j : S) (t : ℕ) : ℝ :=
  (1 - ρ) * (∑ j' : S, trans j j' * dpVal T ρ commitValue shiftValue trans j' (t + 1))
    + ρ * shiftValue

/-- Expected value of an arbitrary deterministic stopping policy `π : S → ℕ → Bool`
    (`true` = stop/commit at `(j, t)`, `false` = continue cultivating), indexed by remaining
    steps `rem = T - t`. -/
noncomputable def policyValRem (π : S → ℕ → Bool) (T : ℕ) (ρ : ℝ)
    (commitValue : S → ℝ) (shiftValue : ℝ) (trans : S → S → ℝ) : ℕ → S → ℝ
  | 0, j => commitValue j
  | rem + 1, j =>
      if π j (T - (rem + 1)) then
        commitValue j
      else
        (1 - ρ) * (∑ j' : S, trans j j' * policyValRem π T ρ commitValue shiftValue trans rem j')
          + ρ * shiftValue

/-- Forward-time expected value of deterministic stopping policy `π` starting from `(j, t)`. -/
noncomputable def policyVal (π : S → ℕ → Bool) (T : ℕ) (ρ : ℝ)
    (commitValue : S → ℝ) (shiftValue : ℝ) (trans : S → S → ℝ) (j : S) (t : ℕ) : ℝ :=
  policyValRem π T ρ commitValue shiftValue trans (T - t) j

/-- Bellman-optimal greedy stopping policy: stop at `(j, t)` iff continuation value does not
    exceed immediate commitment payoff `commitValue j`. -/
noncomputable def optimalStopPolicy (T : ℕ) (ρ : ℝ) (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) (j : S) (t : ℕ) : Bool :=
  if continuationVal T ρ commitValue shiftValue trans j t ≤ commitValue j then true else false

/-- **Theorem 11 (Exact Forward-Time Bellman Equation):**
    `V(j, t)` satisfies `V(j, T) = commitValue j` at horizon `T`, and for every `t < T`:
    `V(j, t) = max(commitValue j, (1 - ρ) * E[V(j', t + 1) | j] + ρ * shiftValue)`. -/
theorem adaptive_dp_bellman_equation (T : ℕ) (ρ : ℝ) (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) (j : S) :
    dpVal T ρ commitValue shiftValue trans j T = commitValue j ∧
      ∀ t : ℕ, t < T →
        dpVal T ρ commitValue shiftValue trans j t =
          max (commitValue j) (continuationVal T ρ commitValue shiftValue trans j t) := by
  constructor
  · simp [dpVal, dpValRem]
  · intro t ht
    have hSub : T - t = (T - (t + 1)) + 1 := by omega
    unfold dpVal continuationVal
    rw [hSub, dpValRem]
    rfl

/-- **Theorem 12 (Commit-Value Lower Bound):**
    Optimal adaptive stopping value never falls below immediate commitment payoff `commitValue j`. -/
theorem adaptive_dp_ge_commit (T : ℕ) (ρ : ℝ) (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) (j : S) (t : ℕ) :
    commitValue j ≤ dpVal T ρ commitValue shiftValue trans j t := by
  unfold dpVal
  cases h : T - t with
  | zero =>
      simp [dpValRem]
  | succ rem =>
      simp [dpValRem]

private lemma policyValRem_le_dpValRem (π : S → ℕ → Bool) (T : ℕ) (ρ : ℝ)
    (commitValue : S → ℝ) (shiftValue : ℝ) (trans : S → S → ℝ)
    (hρ1 : ρ ≤ 1) (hTransNonneg : ∀ j j' : S, 0 ≤ trans j j') :
    ∀ (rem : ℕ) (j : S),
      policyValRem π T ρ commitValue shiftValue trans rem j ≤
        dpValRem ρ commitValue shiftValue trans rem j
  | 0, j => by simp [policyValRem, dpValRem]
  | rem + 1, j => by
      simp only [policyValRem, dpValRem]
      split_ifs
      · exact le_max_left _ _
      · apply le_trans _ (le_max_right _ _)
        have hSum :
            ∑ j' : S, trans j j' * policyValRem π T ρ commitValue shiftValue trans rem j' ≤
              ∑ j' : S, trans j j' * dpValRem ρ commitValue shiftValue trans rem j' := by
          apply Finset.sum_le_sum
          intro j' _
          exact mul_le_mul_of_nonneg_left
            (policyValRem_le_dpValRem π T ρ commitValue shiftValue trans hρ1 hTransNonneg rem j')
            (hTransNonneg j j')
        have hMul := mul_le_mul_of_nonneg_left hSum (show 0 ≤ 1 - ρ by linarith)
        linarith

private lemma optimalStopPolicy_attains_rem (T : ℕ) (ρ : ℝ)
    (commitValue : S → ℝ) (shiftValue : ℝ) (trans : S → S → ℝ) :
    ∀ (rem : ℕ), rem ≤ T → ∀ (j : S),
      policyValRem (optimalStopPolicy T ρ commitValue shiftValue trans)
        T ρ commitValue shiftValue trans rem j =
        dpValRem ρ commitValue shiftValue trans rem j
  | 0, _, j => by simp [policyValRem, dpValRem]
  | rem + 1, hrem, j => by
      have ih : ∀ j' : S,
          policyValRem (optimalStopPolicy T ρ commitValue shiftValue trans)
            T ρ commitValue shiftValue trans rem j' =
            dpValRem ρ commitValue shiftValue trans rem j' :=
        optimalStopPolicy_attains_rem T ρ commitValue shiftValue trans rem (by omega)
      have hTime : T - (T - (rem + 1) + 1) = rem := by omega
      have hContEq :
          continuationVal T ρ commitValue shiftValue trans j (T - (rem + 1)) =
            (1 - ρ) * (∑ j' : S, trans j j' * dpValRem ρ commitValue shiftValue trans rem j')
              + ρ * shiftValue := by
        unfold continuationVal dpVal
        simp only [hTime]
      rw [policyValRem, dpValRem]
      by_cases hle : continuationVal T ρ commitValue shiftValue trans j (T - (rem + 1)) ≤ commitValue j
      · have hPol : optimalStopPolicy T ρ commitValue shiftValue trans j (T - (rem + 1)) = true := by
          unfold optimalStopPolicy
          simp [hle]
        rw [hPol]
        simp only [↓reduceIte]
        rw [hContEq] at hle
        exact (max_eq_left hle).symm
      · have hPol : optimalStopPolicy T ρ commitValue shiftValue trans j (T - (rem + 1)) = false := by
          unfold optimalStopPolicy
          simp [hle]
        rw [hPol]
        simp only [Bool.false_eq_true, ↓reduceIte]
        rw [hContEq] at hle
        push Not at hle
        have hSumEq :
            ∑ j' : S, trans j j' *
              policyValRem (optimalStopPolicy T ρ commitValue shiftValue trans)
                T ρ commitValue shiftValue trans rem j' =
            ∑ j' : S, trans j j' * dpValRem ρ commitValue shiftValue trans rem j' := by
          apply Finset.sum_congr rfl
          intro j' _
          rw [ih j']
        rw [hSumEq]
        exact (max_eq_right (le_of_lt hle)).symm

/-- **Theorem 13 (Exact Bellman Optimality Over All Deterministic Stopping Policies):**
    For any finite horizon `T`, shift risk `ρ <= 1`, and nonnegative transition kernel `trans`:
    (a) EVERY deterministic stopping policy `π : S → ℕ → Bool` achieves expected value at most
        `V(j, t)` from every `(j, t)`; and
    (b) `optimalStopPolicy` attains exact equality `policyVal = V(j, t)` for all `t <= T`. -/
theorem adaptive_dp_bellman_optimal (T : ℕ) (ρ : ℝ) (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) (hρ1 : ρ ≤ 1) (hTransNonneg : ∀ j j' : S, 0 ≤ trans j j')
    (j : S) (t : ℕ) (ht : t ≤ T) :
    (∀ π : S → ℕ → Bool,
      policyVal π T ρ commitValue shiftValue trans j t ≤
        dpVal T ρ commitValue shiftValue trans j t) ∧
    policyVal (optimalStopPolicy T ρ commitValue shiftValue trans)
      T ρ commitValue shiftValue trans j t =
      dpVal T ρ commitValue shiftValue trans j t := by
  constructor
  · intro π
    exact policyValRem_le_dpValRem π T ρ commitValue shiftValue trans hρ1 hTransNonneg (T - t) j
  · exact optimalStopPolicy_attains_rem T ρ commitValue shiftValue trans (T - t) (by omega) j

private lemma shiftValue_le_dpValRem (ρ : ℝ) (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) (hFloor : ∀ j : S, shiftValue ≤ commitValue j) :
    ∀ (rem : ℕ) (j : S), shiftValue ≤ dpValRem ρ commitValue shiftValue trans rem j
  | 0, j => hFloor j
  | _ + 1, j => le_trans (hFloor j) (le_max_left _ _)

private lemma dpValRem_antitone_rho (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) (ρ₁ ρ₂ : ℝ)
    (hρ₂1 : ρ₂ ≤ 1) (hρLe : ρ₁ ≤ ρ₂)
    (hFloor : ∀ j : S, shiftValue ≤ commitValue j)
    (hTransNonneg : ∀ j j' : S, 0 ≤ trans j j')
    (hTransSum : ∀ j : S, ∑ j' : S, trans j j' = 1) :
    ∀ (rem : ℕ) (j : S),
      dpValRem ρ₂ commitValue shiftValue trans rem j ≤
        dpValRem ρ₁ commitValue shiftValue trans rem j
  | 0, j => by simp [dpValRem]
  | rem + 1, j => by
      simp only [dpValRem]
      apply max_le_max_left
      have hExpLe :
          ∑ j' : S, trans j j' * dpValRem ρ₂ commitValue shiftValue trans rem j' ≤
            ∑ j' : S, trans j j' * dpValRem ρ₁ commitValue shiftValue trans rem j' := by
        apply Finset.sum_le_sum
        intro j' _
        exact mul_le_mul_of_nonneg_left
          (dpValRem_antitone_rho commitValue shiftValue trans ρ₁ ρ₂ hρ₂1 hρLe hFloor
            hTransNonneg hTransSum rem j')
          (hTransNonneg j j')
      have hExpGeShift :
          shiftValue ≤ ∑ j' : S, trans j j' * dpValRem ρ₁ commitValue shiftValue trans rem j' := by
        calc
          shiftValue = (∑ j' : S, trans j j') * shiftValue := by rw [hTransSum j, one_mul]
          _ = ∑ j' : S, trans j j' * shiftValue := by rw [Finset.sum_mul]
          _ ≤ ∑ j' : S, trans j j' * dpValRem ρ₁ commitValue shiftValue trans rem j' := by
              apply Finset.sum_le_sum
              intro j' _
              exact mul_le_mul_of_nonneg_left
                (shiftValue_le_dpValRem ρ₁ commitValue shiftValue trans hFloor rem j')
                (hTransNonneg j j')
      have h1 :
          (1 - ρ₂) * (∑ j' : S, trans j j' * dpValRem ρ₂ commitValue shiftValue trans rem j') ≤
            (1 - ρ₂) * (∑ j' : S, trans j j' * dpValRem ρ₁ commitValue shiftValue trans rem j') :=
        mul_le_mul_of_nonneg_left hExpLe (by linarith)
      nlinarith

/-- **Theorem 14 (Global Antitonicity of Optimal Value in Shift Risk `ρ`):**
    Whenever environmental shift salvage `shiftValue` does not exceed immediate commitment
    payoffs, increasing environmental shift risk `ρ₁ <= ρ₂ <= 1` weakly lowers optimal DP
    value `V(j, t)` across every state `j` and time `t`. -/
theorem adaptive_dp_antitone_in_shift_risk (T : ℕ) (commitValue : S → ℝ) (shiftValue : ℝ)
    (trans : S → S → ℝ) (ρ₁ ρ₂ : ℝ)
    (hρ₂1 : ρ₂ ≤ 1) (hρLe : ρ₁ ≤ ρ₂)
    (hFloor : ∀ j : S, shiftValue ≤ commitValue j)
    (hTransNonneg : ∀ j j' : S, 0 ≤ trans j j')
    (hTransSum : ∀ j : S, ∑ j' : S, trans j j' = 1)
    (j : S) (t : ℕ) :
    dpVal T ρ₂ commitValue shiftValue trans j t ≤
      dpVal T ρ₁ commitValue shiftValue trans j t :=
  dpValRem_antitone_rho commitValue shiftValue trans ρ₁ ρ₂ hρ₂1 hρLe hFloor
    hTransNonneg hTransSum (T - t) j

/-- **Theorem 15 (Higher Shift Risk Strictly Lowers Continuation Value):**
    Under `ρ₁ < ρ₂ <= 1`, whenever expected next-step optimal value under `ρ₁` strictly
    exceeds the shift salvage floor `shiftValue`, higher shift risk strictly lowers the
    continuation value `Q(j, t)` at `(j, t)`. -/
theorem higher_shift_risk_lowers_continuation_value (T : ℕ) (commitValue : S → ℝ)
    (shiftValue : ℝ) (trans : S → S → ℝ) (ρ₁ ρ₂ : ℝ)
    (hρ₂1 : ρ₂ ≤ 1) (hρLt : ρ₁ < ρ₂)
    (hFloor : ∀ j : S, shiftValue ≤ commitValue j)
    (hTransNonneg : ∀ j j' : S, 0 ≤ trans j j')
    (hTransSum : ∀ j : S, ∑ j' : S, trans j j' = 1)
    (j : S) (t : ℕ)
    (hAboveShift :
      shiftValue < ∑ j' : S, trans j j' * dpVal T ρ₁ commitValue shiftValue trans j' (t + 1)) :
    continuationVal T ρ₂ commitValue shiftValue trans j t <
      continuationVal T ρ₁ commitValue shiftValue trans j t := by
  unfold continuationVal
  have hExpLe :
      ∑ j' : S, trans j j' * dpVal T ρ₂ commitValue shiftValue trans j' (t + 1) ≤
        ∑ j' : S, trans j j' * dpVal T ρ₁ commitValue shiftValue trans j' (t + 1) := by
    apply Finset.sum_le_sum
    intro j' _
    exact mul_le_mul_of_nonneg_left
      (adaptive_dp_antitone_in_shift_risk T commitValue shiftValue trans ρ₁ ρ₂ hρ₂1
        (le_of_lt hρLt) hFloor hTransNonneg hTransSum j' (t + 1))
      (hTransNonneg j j')
  have h1 :
      (1 - ρ₂) * (∑ j' : S, trans j j' * dpVal T ρ₂ commitValue shiftValue trans j' (t + 1)) ≤
        (1 - ρ₂) * (∑ j' : S, trans j j' * dpVal T ρ₁ commitValue shiftValue trans j' (t + 1)) :=
    mul_le_mul_of_nonneg_left hExpLe (by linarith)
  nlinarith

/-- **Theorem 16 (Monotone Expansion of Optimal Stopping Region in Shift Risk):**
    As shift risk increases (`ρ₁ <= ρ₂ <= 1`), the optimal stopping region monotonically
    expands: any `(j, t)` where immediate commitment is optimal under `ρ₁` remains optimal
    to commit immediately under higher shift risk `ρ₂`. -/
theorem higher_shift_risk_expands_stopping_region (T : ℕ) (commitValue : S → ℝ)
    (shiftValue : ℝ) (trans : S → S → ℝ) (ρ₁ ρ₂ : ℝ)
    (hρ₂1 : ρ₂ ≤ 1) (hρLe : ρ₁ ≤ ρ₂)
    (hFloor : ∀ j : S, shiftValue ≤ commitValue j)
    (hTransNonneg : ∀ j j' : S, 0 ≤ trans j j')
    (hTransSum : ∀ j : S, ∑ j' : S, trans j j' = 1)
    (j : S) (t : ℕ)
    (hStop1 : optimalStopPolicy T ρ₁ commitValue shiftValue trans j t = true) :
    optimalStopPolicy T ρ₂ commitValue shiftValue trans j t = true := by
  have hContLe :
      continuationVal T ρ₂ commitValue shiftValue trans j t ≤
        continuationVal T ρ₁ commitValue shiftValue trans j t := by
    unfold continuationVal
    have hExpLe :
        ∑ j' : S, trans j j' * dpVal T ρ₂ commitValue shiftValue trans j' (t + 1) ≤
          ∑ j' : S, trans j j' * dpVal T ρ₁ commitValue shiftValue trans j' (t + 1) := by
      apply Finset.sum_le_sum
      intro j' _
      exact mul_le_mul_of_nonneg_left
        (adaptive_dp_antitone_in_shift_risk T commitValue shiftValue trans ρ₁ ρ₂ hρ₂1
          hρLe hFloor hTransNonneg hTransSum j' (t + 1))
        (hTransNonneg j j')
    have hExpGeShift :
        shiftValue ≤ ∑ j' : S, trans j j' * dpVal T ρ₁ commitValue shiftValue trans j' (t + 1) := by
      calc
        shiftValue = (∑ j' : S, trans j j') * shiftValue := by rw [hTransSum j, one_mul]
        _ = ∑ j' : S, trans j j' * shiftValue := by rw [Finset.sum_mul]
        _ ≤ ∑ j' : S, trans j j' * dpVal T ρ₁ commitValue shiftValue trans j' (t + 1) := by
            apply Finset.sum_le_sum
            intro j' _
            exact mul_le_mul_of_nonneg_left
              (shiftValue_le_dpValRem ρ₁ commitValue shiftValue trans hFloor (T - (t + 1)) j')
              (hTransNonneg j j')
    have h1 :
        (1 - ρ₂) * (∑ j' : S, trans j j' * dpVal T ρ₂ commitValue shiftValue trans j' (t + 1)) ≤
          (1 - ρ₂) * (∑ j' : S, trans j j' * dpVal T ρ₁ commitValue shiftValue trans j' (t + 1)) :=
      mul_le_mul_of_nonneg_left hExpLe (by linarith)
    nlinarith
  unfold optimalStopPolicy at hStop1 ⊢
  by_cases hle1 : continuationVal T ρ₁ commitValue shiftValue trans j t ≤ commitValue j
  · have hle2 : continuationVal T ρ₂ commitValue shiftValue trans j t ≤ commitValue j :=
      le_trans hContLe hle1
    simp [hle2]
  · simp [hle1] at hStop1

end AdaptiveStoppingDP

/-! ## 4. Randomized Unbiased Pruning Audit (IPW Soundness) -/

/-- Inverse-Probability-Weighted (IPW) audit estimator for an early-pruned developmental
    rollout with true post-cultivation value `v` and audit probability `q`. -/
noncomputable def ipwEst (q v : ℝ) (audited : Bool) : ℝ :=
  if audited then v / q else 0

/-- Exact expectation of the Bernoulli(`q`) IPW audit estimator. -/
noncomputable def ipwExpected (q v : ℝ) : ℝ :=
  q * ipwEst q v true + (1 - q) * ipwEst q v false

/-- Exact variance of the Bernoulli(`q`) IPW audit estimator around true value `v`. -/
noncomputable def ipwVariance (q v : ℝ) : ℝ :=
  q * (ipwEst q v true - v) ^ 2 + (1 - q) * (ipwEst q v false - v) ^ 2

/-- **Theorem 17 (Randomized Pruning Audit Unbiasedness):**
    Auditing a pruned developmental rollout with any strictly positive probability `q != 0`
    and weighting observed post-cultivation values by `1 / q` yields an exact unbiased
    estimator of the true pruned-branch value `v`. -/
theorem randomized_pruning_audit_unbiased (q v : ℝ) (hq : q ≠ 0) :
    ipwExpected q v = v := by
  unfold ipwExpected ipwEst
  simp only [↓reduceIte, Bool.false_eq_true, mul_zero, add_zero]
  field_simp [hq]

/-- **Theorem 18 (Exact IPW Audit Variance Identity and Monotonicity in `q`):**
    For any `q != 0`, the IPW audit estimator has exact closed-form variance
    `((1 - q) / q) * v ^ 2`, which is nonnegative for `q in (0, 1]`, vanishes identically at
    full audit `q = 1`, and strictly decreases as audit probability `q` increases whenever
    `v != 0`. -/
theorem ipw_audit_variance_exact (q v : ℝ) (hq : q ≠ 0) :
    ipwVariance q v = ((1 - q) / q) * v ^ 2 ∧
      (0 < q → q ≤ 1 → 0 ≤ ipwVariance q v) ∧
      (∀ q₂ : ℝ, 0 < q → q < q₂ → v ≠ 0 → ipwVariance q₂ v < ipwVariance q v) := by
  have hVar : ipwVariance q v = ((1 - q) / q) * v ^ 2 := by
    unfold ipwVariance ipwEst
    simp only [↓reduceIte, Bool.false_eq_true]
    field_simp [hq]
    ring
  refine ⟨hVar, ?_, ?_⟩
  · intro hqPos hqLe
    rw [hVar]
    exact mul_nonneg (div_nonneg (by linarith) (le_of_lt hqPos)) (sq_nonneg v)
  · intro q₂ hqPos hlt hv
    have hq₂Pos : 0 < q₂ := lt_trans hqPos hlt
    have hVar₂ : ipwVariance q₂ v = ((1 - q₂) / q₂) * v ^ 2 := by
      unfold ipwVariance ipwEst
      simp only [↓reduceIte, Bool.false_eq_true]
      field_simp [ne_of_gt hq₂Pos]
      ring
    rw [hVar, hVar₂]
    have hv2 : 0 < v ^ 2 := sq_pos_of_ne_zero hv
    have hCoeff : (1 - q₂) / q₂ < (1 - q) / q := by
      rw [div_lt_div_iff₀ hq₂Pos hqPos]
      nlinarith
    exact mul_lt_mul_of_pos_right hCoeff hv2

/-- **Theorem 19 (Finite-Population Horvitz--Thompson Pruning Audit Unbiasedness):**
    Over any finite population `S` of pruned developmental rollouts with heterogeneous
    strictly positive audit probabilities `q i != 0`, the IPW total and population mean
    expectations equal the exact true sum and true mean of pruned-branch values. -/
theorem population_ipw_audit_unbiased {ι : Type*} (S : Finset ι) (q v : ι → ℝ)
    (hq : ∀ i ∈ S, q i ≠ 0) :
    (∑ i ∈ S, ipwExpected (q i) (v i)) = ∑ i ∈ S, v i ∧
      (S.Nonempty →
        (∑ i ∈ S, ipwExpected (q i) (v i)) / (S.card : ℝ) =
          (∑ i ∈ S, v i) / (S.card : ℝ)) := by
  have hSum : (∑ i ∈ S, ipwExpected (q i) (v i)) = ∑ i ∈ S, v i := by
    apply Finset.sum_congr rfl
    intro i hi
    exact randomized_pruning_audit_unbiased (q i) (v i) (hq i hi)
  exact ⟨hSum, fun _ => by rw [hSum]⟩

/-- **Theorem 20 (Silent Bias of Zero-Audit Deterministic Pruning vs. Zero-Bias IPW):**
    Deterministic pruning without randomized auditing (`q = 0`) that substitutes a proxy
    estimate `proxy` (such as `0`) for true pruned-branch value `v` incurs strictly positive
    silent estimation bias `|proxy - v| > 0` whenever `proxy != v`, whereas randomized IPW
    auditing with ANY positive probability `q != 0` achieves exact zero estimation bias. -/
theorem deterministic_zero_audit_silent_bias (q v proxy : ℝ)
    (hq : q ≠ 0) (hBias : proxy ≠ v) :
    0 < |proxy - v| ∧ |ipwExpected q v - v| = 0 := by
  constructor
  · exact abs_pos.mpr (sub_ne_zero.mpr hBias)
  · rw [randomized_pruning_audit_unbiased q v hq, sub_self, abs_zero]

/-! ## 5. Heterogeneous Multi-Cue Option-Value MDL Phase Boundary & Stationary Reversal -/

/-- Heterogeneous multi-cue shift-aware MDL objective over `k` dormant environmental cues
    with shift probabilities `ρ`, post-shift adaptation value gains `ΔF`, branch bit costs `L`,
    code-length penalty `β`, base seed length `L_0`, and retention mask `keep : Fin k → Bool`
    (`true` retains dormant branch `i` at bit cost `β * L i`; `false` erases branch `i` and
    incurs expected post-shift adaptation loss `ρ i * ΔF i`). -/
def hetShiftAwareMDL {k : ℕ} (L_0 β : ℝ) (ρ ΔF L : Fin k → ℝ) (keep : Fin k → Bool) : ℝ :=
  β * L_0 + ∑ i : Fin k, if keep i then β * L i else ρ i * ΔF i

/-- Expected post-shift adaptation loss across `k` heterogeneous environmental cues under
    retention mask `keep`. -/
def hetAdaptationLoss {k : ℕ} (ρ ΔF : Fin k → ℝ) (keep : Fin k → Bool) : ℝ :=
  ∑ i : Fin k, if keep i then 0 else ρ i * ΔF i

/-- Exact per-cue option-value threshold mask: retain dormant cue `i` iff its expected
    adaptation option value strictly exceeds its MDL bit cost (`β * L i < ρ i * ΔF i`). -/
noncomputable def hetOptimalMask {k : ℕ} (β : ℝ) (ρ ΔF L : Fin k → ℝ) : Fin k → Bool :=
  fun i => decide (β * L i < ρ i * ΔF i)

/-- **Theorem 21 (Exact Heterogeneous Multi-Cue Option-Value Retention Threshold):**
    Toggling a single dormant cue branch `j` in an arbitrary retention mask `keep` shifts
    total heterogeneous MDL by the exact additive option value `ρ j * ΔF j - β * L j`,
    establishing the exact per-cue retention threshold `ρ j * ΔF j > β * L j`. -/
theorem het_multi_cue_option_value_threshold {k : ℕ} (L_0 β : ℝ) (ρ ΔF L : Fin k → ℝ)
    (keep : Fin k → Bool) (j : Fin k) :
    (hetShiftAwareMDL L_0 β ρ ΔF L (Function.update keep j false) -
      hetShiftAwareMDL L_0 β ρ ΔF L (Function.update keep j true) =
        ρ j * ΔF j - β * L j) ∧
    (β * L j < ρ j * ΔF j ↔
      hetShiftAwareMDL L_0 β ρ ΔF L (Function.update keep j true) <
        hetShiftAwareMDL L_0 β ρ ΔF L (Function.update keep j false)) ∧
    (ρ j * ΔF j < β * L j ↔
      hetShiftAwareMDL L_0 β ρ ΔF L (Function.update keep j false) <
        hetShiftAwareMDL L_0 β ρ ΔF L (Function.update keep j true)) := by
  have hDiff :
      hetShiftAwareMDL L_0 β ρ ΔF L (Function.update keep j false) -
        hetShiftAwareMDL L_0 β ρ ΔF L (Function.update keep j true) =
        ρ j * ΔF j - β * L j := by
    unfold hetShiftAwareMDL
    have hCancel :
        (β * L_0 + ∑ i : Fin k, if Function.update keep j false i then β * L i else ρ i * ΔF i) -
          (β * L_0 + ∑ i : Fin k, if Function.update keep j true i then β * L i else ρ i * ΔF i) =
          ∑ i : Fin k,
            ((if Function.update keep j false i then β * L i else ρ i * ΔF i) -
              (if Function.update keep j true i then β * L i else ρ i * ΔF i)) := by
      rw [add_sub_add_left_eq_sub, ← Finset.sum_sub_distrib]
    rw [hCancel]
    rw [Finset.sum_eq_single j]
    · simp
    · intro i _ hij
      simp [Function.update_of_ne hij]
    · intro hNotMem
      exact absurd (Finset.mem_univ j) hNotMem
  refine ⟨hDiff, ?_, ?_⟩
  · constructor <;> intro h <;> linarith
  · constructor <;> intro h <;> linarith

/-- **Theorem 22 (Global Optimality of Per-Cue Threshold Retention Across All `2^k` Masks):**
    The additive threshold policy `hetOptimalMask` globally minimizes `hetShiftAwareMDL`
    over every possible dormant-cue retention mask `keep : Fin k → Bool`. -/
theorem het_multi_cue_optimal_mask_dominates {k : ℕ} (L_0 β : ℝ) (ρ ΔF L : Fin k → ℝ)
    (keep : Fin k → Bool) :
    hetShiftAwareMDL L_0 β ρ ΔF L (hetOptimalMask β ρ ΔF L) ≤
      hetShiftAwareMDL L_0 β ρ ΔF L keep := by
  unfold hetShiftAwareMDL
  apply add_le_add le_rfl
  apply Finset.sum_le_sum
  intro i _
  unfold hetOptimalMask
  by_cases h : β * L i < ρ i * ΔF i
  · simp only [h, decide_true, ↓reduceIte]
    cases keep i
    · exact le_of_lt h
    · exact le_rfl
  · simp only [h, decide_false, Bool.false_eq_true, ↓reduceIte]
    cases keep i
    · exact le_rfl
    · exact not_lt.mp h

/-- **Theorem 23 (Exact Naive MDL Erasure Regret Identity and Strict Lower Bound):**
    Relative to any retention mask `keep`, Naive MDL (which erases every dormant branch via
    `fun _ => false`) incurs exact post-shift adaptation regret
    `∑_{i : keep i} ρ i * ΔF i` and exact net MDL regret
    `∑_{i : keep i} (ρ i * ΔF i - β * L i)`. Whenever retained cues satisfy
    `β * L i ≤ ρ i * ΔF i` with at least one strict inequality, Naive MDL is strictly
    suboptimal. -/
theorem het_naive_mdl_erasure_regret_exact {k : ℕ} (L_0 β : ℝ) (ρ ΔF L : Fin k → ℝ)
    (keep : Fin k → Bool) :
    (hetAdaptationLoss ρ ΔF (fun _ => false) - hetAdaptationLoss ρ ΔF keep =
      ∑ i : Fin k, if keep i then ρ i * ΔF i else 0) ∧
    (hetShiftAwareMDL L_0 β ρ ΔF L (fun _ => false) - hetShiftAwareMDL L_0 β ρ ΔF L keep =
      ∑ i : Fin k, if keep i then (ρ i * ΔF i - β * L i) else 0) ∧
    ((∀ i : Fin k, keep i = true → β * L i ≤ ρ i * ΔF i) →
      (∃ j : Fin k, keep j = true ∧ β * L j < ρ j * ΔF j) →
      hetShiftAwareMDL L_0 β ρ ΔF L keep <
        hetShiftAwareMDL L_0 β ρ ΔF L (fun _ => false)) := by
  have hAdapt :
      hetAdaptationLoss ρ ΔF (fun _ => false) - hetAdaptationLoss ρ ΔF keep =
        ∑ i : Fin k, if keep i then ρ i * ΔF i else 0 := by
    unfold hetAdaptationLoss
    rw [← Finset.sum_sub_distrib]
    apply Finset.sum_congr rfl
    intro i _
    cases keep i <;> simp
  have hNet :
      hetShiftAwareMDL L_0 β ρ ΔF L (fun _ => false) - hetShiftAwareMDL L_0 β ρ ΔF L keep =
        ∑ i : Fin k, if keep i then (ρ i * ΔF i - β * L i) else 0 := by
    unfold hetShiftAwareMDL
    rw [add_sub_add_left_eq_sub, ← Finset.sum_sub_distrib]
    apply Finset.sum_congr rfl
    intro i _
    cases keep i <;> simp
  refine ⟨hAdapt, hNet, ?_⟩
  intro hNonneg hExists
  rcases hExists with ⟨j, hjKeep, hjStrict⟩
  have hSumPos :
      0 < ∑ i : Fin k, if keep i then (ρ i * ΔF i - β * L i) else 0 := by
    apply Finset.sum_pos'
    · intro i _
      cases hki : keep i
      · simp
      · simp only [↓reduceIte]
        linarith [hNonneg i hki]
    · refine ⟨j, Finset.mem_univ j, ?_⟩
      simp only [hjKeep, ↓reduceIte]
      linarith
  linarith

/-- **Theorem 24 (Exact Stationary Zero-Shift Reversal Favoring Naive MDL):**
    In a stationary world where every dormant cue has zero shift probability (`ρ i = 0`),
    with `k >= 1`, `β > 0`, and `L i > 0`, Naive MDL strictly beats Cue-Guarded retention by
    the exact additive overhead margin `β * ∑ i, L i > 0`. -/
theorem het_stationary_zero_shift_reversal {k : ℕ} (hk : 0 < k) (L_0 β : ℝ)
    (ρ ΔF L : Fin k → ℝ)
    (hStat : ∀ i : Fin k, ρ i = 0)
    (hBeta : 0 < β) (hLen : ∀ i : Fin k, 0 < L i) :
    (hetShiftAwareMDL L_0 β ρ ΔF L (fun _ => true) -
      hetShiftAwareMDL L_0 β ρ ΔF L (fun _ => false) = β * ∑ i : Fin k, L i) ∧
    (0 < β * ∑ i : Fin k, L i) ∧
    (hetShiftAwareMDL L_0 β ρ ΔF L (fun _ => false) <
      hetShiftAwareMDL L_0 β ρ ΔF L (fun _ => true)) := by
  have hDiff :
      hetShiftAwareMDL L_0 β ρ ΔF L (fun _ => true) -
        hetShiftAwareMDL L_0 β ρ ΔF L (fun _ => false) = β * ∑ i : Fin k, L i := by
    unfold hetShiftAwareMDL
    have hZero : (∑ i : Fin k, ρ i * ΔF i) = 0 := by
      apply Finset.sum_eq_zero
      intro i _
      simp [hStat i]
    simp only [↓reduceIte, Bool.false_eq_true, hZero, add_zero]
    rw [add_sub_cancel_left, ← Finset.mul_sum]
  have hSumPos : 0 < ∑ i : Fin k, L i :=
    Finset.sum_pos (fun i _ => hLen i) ⟨⟨0, hk⟩, Finset.mem_univ _⟩
  have hMarginPos : 0 < β * ∑ i : Fin k, L i := mul_pos hBeta hSumPos
  exact ⟨hDiff, hMarginPos, by linarith⟩

/-! ## 6. Multi-Stage Two-Gate Membrane Quadratic Power-SNR Compounding -/

/-- Unfiltered channel power signal-to-noise ratio `(sig / noise) ^ 2`. -/
noncomputable def channelPowerSNR (sig noise : ℝ) : ℝ :=
  (sig / noise) ^ 2

/-- Output power SNR of an `m`-stage separated two-gate membrane cascade with per-stage
    information-admission gain `g_info` and damage-buffering gain `g_dmg`. -/
noncomputable def multistagePowerSNR (m : ℕ) (g_info g_dmg sig noise : ℝ) : ℝ :=
  ((g_info ^ m * sig) / (g_dmg ^ m * noise)) ^ 2

/-- Output power SNR of an `m`-stage undifferentiated scalar single-gain membrane cascade
    with uniform gain `g_scalar`. -/
noncomputable def multistageScalarPowerSNR (m : ℕ) (g_scalar sig noise : ℝ) : ℝ :=
  ((g_scalar ^ m * sig) / (g_scalar ^ m * noise)) ^ 2

/-- **Theorem 25 (Exact Closed-Form `m`-Stage Two-Gate Power-SNR Compounding):**
    Across `m` developmental membrane stages, separated information-admission gain `g_info`
    and damage-buffering gain `g_dmg != 0` compound channel power SNR by the exact factor
    `(g_info / g_dmg) ^ (2 * m)`. -/
theorem multistage_power_snr_compounding_exact (m : ℕ) (g_info g_dmg sig noise : ℝ)
    (hDmg : g_dmg ≠ 0) (hNoise : noise ≠ 0) :
    multistagePowerSNR m g_info g_dmg sig noise =
      (g_info / g_dmg) ^ (2 * m) * channelPowerSNR sig noise := by
  unfold multistagePowerSNR channelPowerSNR
  rw [mul_comm 2 m, pow_mul]
  have hDmgPow : g_dmg ^ m ≠ 0 := pow_ne_zero m hDmg
  rw [div_pow, mul_pow, mul_pow, div_pow, div_pow]
  field_simp [hDmg, hDmgPow, hNoise]

/-- **Theorem 26 (Exact `m`-Stage Scalar Membrane Power-SNR `1`-Invariance):**
    Any `m`-stage scalar single-gain membrane (`g_info = g_dmg = g_scalar != 0`) leaves
    channel power SNR identically unchanged at `1.0x` for every depth `m`. -/
theorem multistage_scalar_power_snr_invariant (m : ℕ) (g_scalar sig noise : ℝ)
    (hScalar : g_scalar ≠ 0) (hNoise : noise ≠ 0) :
    multistageScalarPowerSNR m g_scalar sig noise = channelPowerSNR sig noise := by
  unfold multistageScalarPowerSNR channelPowerSNR
  have hPow : g_scalar ^ m ≠ 0 := pow_ne_zero m hScalar
  field_simp [hPow, hNoise]

/-- **Theorem 27 (Strict Monotonicity of Two-Gate Power-SNR in Stage Depth `m`):**
    Whenever `0 < g_dmg < g_info` and both `sig` and `noise` are nonzero, adding
    separated two-gate developmental membrane stages (`m₁ < m₂`) strictly amplifies output
    power SNR. -/
theorem multistage_power_snr_strictly_monotone_in_depth (m₁ m₂ : ℕ)
    (g_info g_dmg sig noise : ℝ)
    (hDmgPos : 0 < g_dmg) (hGate : g_dmg < g_info)
    (hSig : sig ≠ 0) (hNoise : noise ≠ 0) (hDepth : m₁ < m₂) :
    multistagePowerSNR m₁ g_info g_dmg sig noise <
      multistagePowerSNR m₂ g_info g_dmg sig noise := by
  rw [multistage_power_snr_compounding_exact m₁ g_info g_dmg sig noise (ne_of_gt hDmgPos) hNoise]
  rw [multistage_power_snr_compounding_exact m₂ g_info g_dmg sig noise (ne_of_gt hDmgPos) hNoise]
  have hRatioGtOne : 1 < g_info / g_dmg := (one_lt_div hDmgPos).2 hGate
  have hExpLt : 2 * m₁ < 2 * m₂ := by omega
  have hPowLt : (g_info / g_dmg) ^ (2 * m₁) < (g_info / g_dmg) ^ (2 * m₂) :=
    pow_lt_pow_right₀ hRatioGtOne hExpLt
  have hChPos : 0 < channelPowerSNR sig noise := by
    unfold channelPowerSNR
    exact sq_pos_of_ne_zero (div_ne_zero hSig hNoise)
  exact mul_lt_mul_of_pos_right hPowLt hChPos

/-! ## 7. Late-Bloomer Recall Separation & Control-Variate IPW Variance -/

/-- Deterministic early-deadline pruning gate at step `t_early` with threshold `τ`. -/
noncomputable def detDeadlineAccept (traj : ℕ → ℝ) (t_early : ℕ) (τ : ℝ) : Bool :=
  decide (τ ≤ traj t_early)

/-- Selection probability under deterministic early-deadline culling (`1` if accepted at
    `t_early`, `0` if culled). -/
noncomputable def detDeadlineSelectProb (traj : ℕ → ℝ) (t_early : ℕ) (τ : ℝ) : ℝ :=
  if detDeadlineAccept traj t_early τ then 1 else 0

/-- Selection probability under randomized IPW developmental pruning at audit rate `q`
    (`1` if accepted at `t_early`, `q` if pruned and audited). -/
noncomputable def ipwSelectProb (traj : ℕ → ℝ) (t_early : ℕ) (τ q : ℝ) : ℝ :=
  if detDeadlineAccept traj t_early τ then 1 else q

/-- Explicit late-blooming developmental trajectory witness: `0` fitness before folding
    stage `t_fold`, rising to `1` fitness once folding completes (`t >= t_fold`). -/
def lateBloomerWitness (t_fold : ℕ) (t : ℕ) : ℝ :=
  if t < t_fold then 0 else 1

/-- Control-variate (doubly robust) IPW pruning audit estimator combining an early-stage
    proxy `p` with the inverse-probability-weighted residual `(v - p) / q`. -/
noncomputable def ipwCVEst (q v p : ℝ) (audited : Bool) : ℝ :=
  p + if audited then (v - p) / q else 0

/-- Exact Bernoulli(`q`) expectation of the control-variate IPW audit estimator. -/
noncomputable def ipwCVExpected (q v p : ℝ) : ℝ :=
  q * ipwCVEst q v p true + (1 - q) * ipwCVEst q v p false

/-- Exact Bernoulli(`q`) variance of the control-variate IPW audit estimator around `v`. -/
noncomputable def ipwCVVariance (q v p : ℝ) : ℝ :=
  q * (ipwCVEst q v p true - v) ^ 2 + (1 - q) * (ipwCVEst q v p false - v) ^ 2

/-- **Theorem 28 (Late-Bloomer Deterministic-Deadline Zero Recall vs. IPW Positive Survival):**
    For any late-blooming trajectory satisfying `traj t_early < τ < traj t_mature` and any
    audit rate `q > 0`, deterministic early-deadline culling incurs `100%` false rejection
    (`0` selection probability), whereas randomized IPW preserves strictly positive selection
    probability `q > 0` and exact unbiased expectation `traj t_mature`. Moreover, the
    explicit trajectory `lateBloomerWitness 2` witnesses this separation at `t_early = 1`,
    `t_mature = 2`, `τ = 1 / 2`. -/
theorem late_bloomer_deterministic_deadline_zero_recall (traj : ℕ → ℝ)
    (t_early t_mature : ℕ) (τ q : ℝ)
    (hEarly : traj t_early < τ) (hq : 0 < q) :
    (detDeadlineSelectProb traj t_early τ = 0 ∧
      ipwSelectProb traj t_early τ q = q ∧
      0 < ipwSelectProb traj t_early τ q ∧
      ipwExpected q (traj t_mature) = traj t_mature) ∧
    (lateBloomerWitness 2 1 < (1 / 2 : ℝ) ∧
      (1 / 2 : ℝ) < lateBloomerWitness 2 2 ∧
      detDeadlineSelectProb (lateBloomerWitness 2) 1 (1 / 2) = 0 ∧
      ipwSelectProb (lateBloomerWitness 2) 1 (1 / 2) q = q) := by
  have hNotLe : ¬ (τ ≤ traj t_early) := not_le.mpr hEarly
  have hWitEarly : lateBloomerWitness 2 1 < (1 / 2 : ℝ) := by
    unfold lateBloomerWitness
    norm_num
  have hWitMat : (1 / 2 : ℝ) < lateBloomerWitness 2 2 := by
    unfold lateBloomerWitness
    norm_num
  have hWitNotLe : ¬ ((1 / 2 : ℝ) ≤ lateBloomerWitness 2 1) := not_le.mpr hWitEarly
  refine ⟨⟨?_, ?_, ?_, ?_⟩, hWitEarly, hWitMat, ?_, ?_⟩
  · simp [detDeadlineSelectProb, detDeadlineAccept, hNotLe]
  · simp [ipwSelectProb, detDeadlineAccept, hNotLe]
  · simp [ipwSelectProb, detDeadlineAccept, hNotLe, hq]
  · exact randomized_pruning_audit_unbiased q (traj t_mature) (ne_of_gt hq)
  · simp only [detDeadlineSelectProb, detDeadlineAccept, hWitNotLe, decide_false,
      Bool.false_eq_true, ↓reduceIte]
  · simp only [ipwSelectProb, detDeadlineAccept, hWitNotLe, decide_false,
      Bool.false_eq_true, ↓reduceIte]

/-- **Theorem 29 (Finite-Population Late-Bloomer Recall Separation):**
    Over any nonempty finite population `S` of late-blooming developmental trajectories
    (`traj i t_early < τ`), deterministic early-deadline culling achieves `0` expected rescues
    (`0%` recall), whereas randomized IPW auditing at rate `q > 0` achieves exact expected
    rescues `q * |S| > 0` and exact population recall `q`. -/
theorem late_bloomer_population_recall_separation {ι : Type*} (S : Finset ι)
    (hS : S.Nonempty) (traj : ι → ℕ → ℝ) (t_early : ℕ) (τ q : ℝ)
    (hLate : ∀ i ∈ S, traj i t_early < τ) (hq : 0 < q) :
    (∑ i ∈ S, detDeadlineSelectProb (traj i) t_early τ) = 0 ∧
    (∑ i ∈ S, ipwSelectProb (traj i) t_early τ q) = q * (S.card : ℝ) ∧
    0 < (∑ i ∈ S, ipwSelectProb (traj i) t_early τ q) ∧
    (∑ i ∈ S, ipwSelectProb (traj i) t_early τ q) / (S.card : ℝ) = q := by
  have hDet : (∑ i ∈ S, detDeadlineSelectProb (traj i) t_early τ) = 0 := by
    apply Finset.sum_eq_zero
    intro i hi
    have hNotLe : ¬ (τ ≤ traj i t_early) := not_le.mpr (hLate i hi)
    simp [detDeadlineSelectProb, detDeadlineAccept, hNotLe]
  have hIpw : (∑ i ∈ S, ipwSelectProb (traj i) t_early τ q) = q * (S.card : ℝ) := by
    have hTerm : ∀ i ∈ S, ipwSelectProb (traj i) t_early τ q = q := by
      intro i hi
      have hNotLe : ¬ (τ ≤ traj i t_early) := not_le.mpr (hLate i hi)
      simp [ipwSelectProb, detDeadlineAccept, hNotLe]
    calc
      ∑ i ∈ S, ipwSelectProb (traj i) t_early τ q
          = ∑ _i ∈ S, q := Finset.sum_congr rfl hTerm
      _ = (S.card : ℝ) * q := by simp
      _ = q * (S.card : ℝ) := mul_comm _ _
  have hCardPos : (0 : ℝ) < (S.card : ℝ) := Nat.cast_pos.mpr hS.card_pos
  refine ⟨hDet, hIpw, ?_, ?_⟩
  · rw [hIpw]
    exact mul_pos hq hCardPos
  · rw [hIpw]
    field_simp [ne_of_gt hCardPos]

/-- **Theorem 30 (Control-Variate IPW Audit Unbiasedness & Strict Variance Reduction):**
    Augmenting randomized IPW auditing with any early-stage proxy `p` preserves exact
    unbiasedness (`ipwCVExpected q v p = v`), yields exact closed-form variance
    `((1 - q) / q) * (v - p) ^ 2`, and strictly lowers variance below plain IPW whenever
    `0 < q < 1` and `|v - p| < |v|`. -/
theorem ipw_control_variate_unbiased_and_variance_exact (q v p : ℝ) (hq : q ≠ 0) :
    ipwCVExpected q v p = v ∧
      ipwCVVariance q v p = ((1 - q) / q) * (v - p) ^ 2 ∧
      (0 < q → q < 1 → |v - p| < |v| → ipwCVVariance q v p < ipwVariance q v) := by
  have hExp : ipwCVExpected q v p = v := by
    unfold ipwCVExpected ipwCVEst
    simp only [↓reduceIte, Bool.false_eq_true, add_zero]
    field_simp [hq]
    ring
  have hVar : ipwCVVariance q v p = ((1 - q) / q) * (v - p) ^ 2 := by
    unfold ipwCVVariance ipwCVEst
    simp only [↓reduceIte, Bool.false_eq_true, add_zero]
    field_simp [hq]
    ring
  refine ⟨hExp, hVar, ?_⟩
  intro hqPos hqLt hAbs
  have hPlain := (ipw_audit_variance_exact q v hq).1
  rw [hVar, hPlain]
  have hCoeffPos : 0 < (1 - q) / q := div_pos (by linarith) hqPos
  have hSqLt : (v - p) ^ 2 < v ^ 2 := by
    have h1 : |v - p| ^ 2 < |v| ^ 2 := by nlinarith [abs_nonneg (v - p), abs_nonneg v]
    simpa [sq_abs] using h1
  exact mul_lt_mul_of_pos_left hSqLt hCoeffPos

/-- **Theorem 31 (Unbounded IPW Variance Blowup as Audit Rate Vanishes):**
    For every nonzero pruned-branch value `v != 0` and every variance bound `B`, there exists
    an audit rate `q in (0, 1)` whose IPW estimator variance strictly exceeds `B`, proving
    the irreducible bias-variance cost of shrinking `q` toward zero. -/
theorem ipw_variance_diverges_as_audit_rate_vanishes (v B : ℝ) (hv : v ≠ 0) :
    ∃ q : ℝ, 0 < q ∧ q < 1 ∧ B < ipwVariance q v := by
  have hv2 : 0 < v ^ 2 := sq_pos_of_ne_zero hv
  set M : ℝ := max B 0 + 1
  have hMPos : 0 < M := by
    dsimp [M]
    linarith [le_max_right B 0]
  have hDenPos : 0 < M + v ^ 2 + 1 := by linarith
  refine ⟨v ^ 2 / (M + v ^ 2 + 1), ?_, ?_, ?_⟩
  · exact div_pos hv2 hDenPos
  · rw [div_lt_one hDenPos]
    linarith
  · have hqPos : 0 < v ^ 2 / (M + v ^ 2 + 1) := div_pos hv2 hDenPos
    rw [(ipw_audit_variance_exact _ v (ne_of_gt hqPos)).1]
    have hEq :
        ((1 - v ^ 2 / (M + v ^ 2 + 1)) / (v ^ 2 / (M + v ^ 2 + 1))) * v ^ 2 = M + 1 := by
      field_simp [ne_of_gt hDenPos, ne_of_gt hv2]
      ring
    rw [hEq]
    dsimp [M]
    linarith [le_max_left B 0]

/-! ## 8. Variational Reachability Neighborhood Expansion Under Periodic `Reduce(P -> Z)` -/

/-- A `k`-module expressed phenotype assigning a module state in `α` to each block `Fin k`. -/
abbrev ModularPhenotype (α : Type*) (k : ℕ) := Fin k → α

/-- Exact module-level Hamming mutational distance between two `k`-module phenotypes. -/
def moduleHammingDist {α : Type*} [DecidableEq α] {k : ℕ}
    (p₁ p₂ : ModularPhenotype α k) : ℕ :=
  (Finset.univ.filter (fun i : Fin k => p₁ i ≠ p₂ i)).card

/-- Mutational distance in compressed single-seed motif space (`0` if equal, `1` if a single
    motif edit connects `m₁` to `m₂`). -/
def seedMotifDist {α : Type*} [DecidableEq α] (m₁ m₂ : α) : ℕ :=
  if m₁ = m₂ then 0 else 1

/-- Unfolding a `1`-seed motif `m` into a `k`-module phenotype through per-module
    instantiation maps `inst : Fin k → α → α`. -/
def unfoldModularSeed {α : Type*} {k : ℕ} (inst : Fin k → α → α) (m : α) :
    ModularPhenotype α k :=
  fun i => inst i m

private lemma moduleHammingDist_triangle {α : Type*} [DecidableEq α] {k : ℕ}
    (p₁ p₂ p₃ : ModularPhenotype α k) :
    moduleHammingDist p₁ p₃ ≤ moduleHammingDist p₁ p₂ + moduleHammingDist p₂ p₃ := by
  unfold moduleHammingDist
  have hSub :
      Finset.univ.filter (fun i : Fin k => p₁ i ≠ p₃ i) ⊆
        Finset.univ.filter (fun i : Fin k => p₁ i ≠ p₂ i) ∪
          Finset.univ.filter (fun i : Fin k => p₂ i ≠ p₃ i) := by
    intro i hi
    simp only [Finset.mem_filter, Finset.mem_univ, true_and] at hi
    simp only [Finset.mem_union, Finset.mem_filter, Finset.mem_univ, true_and]
    by_cases h12 : p₁ i = p₂ i
    · right
      rwa [← h12]
    · left
      exact h12
  exact le_trans (Finset.card_le_card hSub) (Finset.card_union_le _ _)

/-- **Theorem 32 (Direct Phenotype Distance of a Coordinated `k`-Module Shift):**
    For any `k`-module instantiation family of injective module maps `inst : Fin k → α → α`
    and any distinct motifs `m₁ != m₂`, the resulting coordinated `k`-module shift sits at
    exact Hamming distance `k` in direct phenotype space. -/
theorem direct_coordinated_k_module_shift_distance {α : Type*} [DecidableEq α] {k : ℕ}
    (inst : Fin k → α → α) (m₁ m₂ : α)
    (hInj : ∀ i : Fin k, Function.Injective (inst i)) (hNe : m₁ ≠ m₂) :
    moduleHammingDist (unfoldModularSeed inst m₁) (unfoldModularSeed inst m₂) = k := by
  unfold moduleHammingDist unfoldModularSeed
  have hAll :
      Finset.univ.filter (fun i : Fin k => inst i m₁ ≠ inst i m₂) = Finset.univ := by
    ext i
    simp only [Finset.mem_filter, Finset.mem_univ, true_and, iff_true]
    intro hEq
    exact hNe (hInj i hEq)
  rw [hAll, Finset.card_univ, Fintype.card_fin]

/-- **Theorem 33 (`k`-Fold Variational Reachability Compression Under `Reduce(P -> Z)`):**
    Compressing a `k`-module phenotype into a `1`-seed + `k`-instantiation generative grammar
    reduces the mutational distance of a coordinated `k`-module shift from `k` direct module
    mutations down to exactly `1` seed mutation (`moduleHammingDist = k * seedMotifDist`). -/
theorem compressed_seed_single_mutation_reachability {α : Type*} [DecidableEq α] {k : ℕ}
    (inst : Fin k → α → α) (m₁ m₂ : α)
    (hInj : ∀ i : Fin k, Function.Injective (inst i)) (hNe : m₁ ≠ m₂) :
    seedMotifDist m₁ m₂ = 1 ∧
      moduleHammingDist (unfoldModularSeed inst m₁) (unfoldModularSeed inst m₂) =
        k * seedMotifDist m₁ m₂ := by
  have hSeed : seedMotifDist m₁ m₂ = 1 := by
    unfold seedMotifDist
    simp [hNe]
  have hDir := direct_coordinated_k_module_shift_distance inst m₁ m₂ hInj hNe
  exact ⟨hSeed, by rw [hSeed, mul_one, hDir]⟩

/-- **Theorem 34 (Strict Single-Step Neighborhood Expansion and Direct Multi-Step Barrier):**
    For any `k >= 2`, injective module maps `inst`, and distinct motifs `m₁ != m₂`:
    (a) the coordinated target phenotype lies inside the `1`-mutation seed reachability ball
        (`seedMotifDist m₁ m₂ <= 1`) yet strictly outside the `1`-mutation direct phenotype
        ball (`1 < moduleHammingDist`); and
    (b) no chain of `r < k` single-module direct mutations (`step i` with Hamming step `<= 1`)
        starting from `unfoldModularSeed inst m₁` can reach `unfoldModularSeed inst m₂`. -/
theorem compressed_single_step_neighborhood_strictly_larger {α : Type*} [DecidableEq α] {k : ℕ}
    (hk : 2 ≤ k) (inst : Fin k → α → α) (m₁ m₂ : α)
    (hInj : ∀ i : Fin k, Function.Injective (inst i)) (hNe : m₁ ≠ m₂) :
    (seedMotifDist m₁ m₂ ≤ 1 ∧
      1 < moduleHammingDist (unfoldModularSeed inst m₁) (unfoldModularSeed inst m₂)) ∧
    (∀ (r : ℕ) (path : ℕ → ModularPhenotype α k),
      r < k →
      path 0 = unfoldModularSeed inst m₁ →
      (∀ t < r, moduleHammingDist (path t) (path (t + 1)) ≤ 1) →
      path r ≠ unfoldModularSeed inst m₂) := by
  have hReach := compressed_seed_single_mutation_reachability inst m₁ m₂ hInj hNe
  have hDir := direct_coordinated_k_module_shift_distance inst m₁ m₂ hInj hNe
  refine ⟨⟨by omega, by omega⟩, ?_⟩
  intro r path hr hStart hStep hEnd
  have hBound : ∀ n : ℕ, n ≤ r → moduleHammingDist (path 0) (path n) ≤ n := by
    intro n
    induction n with
    | zero =>
        intro _
        unfold moduleHammingDist
        simp
    | succ n ih =>
        intro hn
        have hPrev := ih (by omega)
        have hTri := moduleHammingDist_triangle (path 0) (path n) (path (n + 1))
        have hOne := hStep n (by omega)
        omega
  have hFinal := hBound r le_rfl
  rw [hStart, hEnd, hDir] at hFinal
  omega

end Noetarium.Field.MorphogeneticEA

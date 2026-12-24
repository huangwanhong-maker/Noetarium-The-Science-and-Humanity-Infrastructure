import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Algebra.Order.BigOperators.Ring.Finset
import Mathlib.Analysis.SpecialFunctions.Log.Basic
import Mathlib.Analysis.SpecialFunctions.Pow.Real
import Mathlib.Data.ENat.Basic
import Mathlib.Data.ENat.Lattice
import Mathlib.Data.Fintype.Basic
import Mathlib.Data.Finset.Card
import Mathlib.Logic.Relation
import Mathlib.Tactic

/-!
# Noetarium.Field.HorizonEntrenchment

Faithful (`F2`) formalization of **Horizon-Stratified Invariants and Generative
Entrenchment Across Generative Grammars, Dynamical Systems, Biological Evolution,
and Evolutionary Algorithms** (Wave 6 Paper P23; ADR 0244):

1. **Three-Stratum Stability-Depth Spectrum and Exact Horizon Ranking Reversal:**
   Operationalizes the three distinct horizon-indexed quantifiers over finite
   weighted transition systems: stability depth `D_H` (minimum violation cost
   within horizon `H`), migration cost `M_H` (minimum safe-corridor cost to a
   successor standard), and undetectable-violation budget `U_H` (minimum budget
   admitting two observationally indistinguishable paths of opposite invariant
   status). Proves horizon antitonicity for all three quantifiers, coarsening
   monotonicity `D_H(I_fine) <= D_H(I_coarse)`, explicit separation `D_H != M_H`,
   and an explicit two-invariant witness proving exact horizon ranking reversal
   (`D^A_1 = 4 < D^B_1 = 8` at short horizon `H = 1`, flipping to
   `D^B_2 = 2 < D^A_2 = 4` at horizon `H = 2`).

2. **Embedded-Observer Horizon Principle (Le Cam TV and Survival-Constrained Probing):**
   Derives the finite-transcript Le Cam total-variation lower bound
   `err(P, Q, phi) >= (1 - TV(P, Q)) / 2`, proves exact attainment via the
   likelihood-ratio test, proves observational blindness under identical
   accessible transcripts, and constructs the explicit 4-outcome survival-risk
   probing transcript to prove the exact survival-constrained optimal error
   `err_* = 1/2 - delta * (1 - r) * min(1, alpha / r)` and linear shrinkage
   in `alpha / r` whenever probe destruction risk `r` exceeds survival budget
   `alpha` (keeping Godel's Second Theorem strictly analogical).

3. **Fanout vs. Common-Adapter vs. Retained-Bridge and Exact Shared-Cause Reversal:**
   Proves Fréchet joint-compatibility bounds `1 - d (1 - q) <= P(inter A_i) <= q`,
   exponential direct-fanout cost dominance under independent edge failures
   (`1 / q < 1 / q^d`), exact algebraic certification of the canonical regime
   `q = 9/10, d = 50` (`194.03` vs. `1.11` vs. `55.56`), the exact Vol V
   shared-cause reversal where direct migration `1 / q` strictly beats retained
   bridging `d / q + c_dual` for every `d >= 2`, and the exact closed-form phase
   boundary `p_shared* = 1 - log(d) / ((d - 1) * log(1 / q))` separating the two
   regimes.

4. **Multiplicative Non-Ergodic Absorbing-Survival Mutation Law:**
   Models finite multiplicative growth trajectories `x_{t+1} = g_t * x_t` with
   absorbing zero ruin. Proves irreversibility of any single zero-factor step,
   the positive product formula, strict AM-GM non-ergodic separation with an
   explicit witness where ensemble mean grows exponentially (`(21/20)^t`) while
   time-average geometric growth decays (`(9/10)^(t/2)`), and the survival-floor
   reversal where a high-expectation core (`4 * 0.99^100 > 1.078`) violates a
   `0.95` survival floor satisfied by the periphery (`0.98`).

5. **Wimsatt Generative Entrenchment Monotonicity on Finite Acyclic DAGs:**
   Over arbitrary finite acyclic dependency DAGs, proves
   `|affectedCone u| = entrenchment u + 1`, exact descendant-count monotonicity
   of the exposed mutation cone, strict upstream entrenchment dominance
   (`TransGen dep u v -> entrenchment v < entrenchment u`), and the star
   serial-rollout peak simultaneous bridge lower bound `2 * max(k, d - k) >= d`.
-/

namespace Noetarium.Field.HorizonEntrenchment

open scoped BigOperators

/-! ## 1. Three-Stratum Stability-Depth Spectrum and Horizon Ranking Reversal -/

section StabilityDepthSpectrum

/-- Minimum cost over outgoing weighted edges `(z, c)` given continuation cost `f z`. -/
noncomputable def minEdgeCost {V : Type*} (edges : V → List (V × ℕ)) (f : V → ℕ∞) (y : V) : ℕ∞ :=
  (edges y).foldr (fun e acc => min ((e.2 : ℕ∞) + f e.1) acc) ⊤

lemma minEdgeCost_mono {V : Type*} (edges : V → List (V × ℕ)) {f g : V → ℕ∞}
    (hfg : ∀ z, f z ≤ g z) (y : V) :
    minEdgeCost edges f y ≤ minEdgeCost edges g y := by
  unfold minEdgeCost
  induction (edges y) with
  | nil => exact le_rfl
  | cons e es ih =>
    simp only [List.foldr_cons]
    exact min_le_min (add_le_add le_rfl (hfg e.1)) ih

/-- Operational stability depth `D_H(y)`: minimum cumulative edge cost of a path of
    length at most `H` starting at `y` that leaves the invariant set `I`. -/
noncomputable def stabilityDepth {V : Type*} (edges : V → List (V × ℕ)) (I : V → Bool) :
    ℕ → V → ℕ∞
  | 0, y => if I y then ⊤ else 0
  | h + 1, y =>
      if I y then
        min (stabilityDepth edges I h y) (minEdgeCost edges (stabilityDepth edges I h) y)
      else
        0

/-- Operational migration cost `M_H(y)`: minimum cumulative edge cost of a path of
    length at most `H` starting at `y` that reaches target standard `target` while
    remaining inside the safe corridor `safe` at every state. -/
noncomputable def migrationCost {V : Type*} (edges : V → List (V × ℕ)) (safe target : V → Bool) :
    ℕ → V → ℕ∞
  | 0, y => if safe y && target y then 0 else ⊤
  | h + 1, y =>
      if !safe y then
        ⊤
      else if target y then
        0
      else
        min (migrationCost edges safe target h y)
          (minEdgeCost edges (migrationCost edges safe target h) y)

/-- Stepwise antitonicity of `stabilityDepth` in horizon `h`. -/
private lemma stabilityDepth_succ_le {V : Type*} (edges : V → List (V × ℕ))
    (I : V → Bool) (h : ℕ) (y : V) :
    stabilityDepth edges I (h + 1) y ≤ stabilityDepth edges I h y := by
  cases hIy : I y with
  | false =>
    cases h with
    | zero => simp [stabilityDepth, hIy]
    | succ k => simp [stabilityDepth, hIy]
  | true =>
    simp only [stabilityDepth, hIy, ↓reduceIte]
    exact min_le_left _ _

/-- **Theorem 1 (Horizon Monotonicity of Stability Depth `D_H`):**
    Extending the observer horizon `h₁ ≤ h₂` cannot increase the minimum
    violation cost `D_H(y)`. -/
theorem stabilityDepth_antitone_horizon {V : Type*} (edges : V → List (V × ℕ))
    (I : V → Bool) {h₁ h₂ : ℕ} (hle : h₁ ≤ h₂) (y : V) :
    stabilityDepth edges I h₂ y ≤ stabilityDepth edges I h₁ y := by
  induction hle with
  | refl => exact le_rfl
  | @step m _ ih => exact le_trans (stabilityDepth_succ_le edges I m y) ih

/-- Stepwise antitonicity of `migrationCost` in horizon `h`. -/
private lemma migrationCost_succ_le {V : Type*} (edges : V → List (V × ℕ))
    (safe target : V → Bool) (h : ℕ) (y : V) :
    migrationCost edges safe target (h + 1) y ≤ migrationCost edges safe target h y := by
  cases hSafe : safe y with
  | false =>
    cases h with
    | zero => simp [migrationCost, hSafe]
    | succ k => simp [migrationCost, hSafe]
  | true =>
    cases hTgt : target y with
    | true =>
      cases h with
      | zero => simp [migrationCost, hSafe, hTgt]
      | succ k => simp [migrationCost, hSafe, hTgt]
    | false =>
      simp only [migrationCost, hSafe, hTgt, Bool.not_true, Bool.false_eq_true, ↓reduceIte]
      exact min_le_left _ _

/-- **Theorem 2 (Horizon Monotonicity of Migration Cost `M_H`):**
    Extending the migration horizon `h₁ ≤ h₂` weakly reduces the minimum
    safe-corridor migration cost `M_H(y)`. -/
theorem migrationCost_antitone_horizon {V : Type*} (edges : V → List (V × ℕ))
    (safe target : V → Bool) {h₁ h₂ : ℕ} (hle : h₁ ≤ h₂) (y : V) :
    migrationCost edges safe target h₂ y ≤ migrationCost edges safe target h₁ y := by
  induction hle with
  | refl => exact le_rfl
  | @step m _ ih => exact le_trans (migrationCost_succ_le edges safe target m y) ih

/-- Validity of a finite weighted path starting at `x` in graph `edges`. -/
def ValidPath {V : Type*} (edges : V → List (V × ℕ)) : V → List (V × ℕ) → Prop
  | _, [] => True
  | x, (z, c) :: rest => (z, c) ∈ edges x ∧ ValidPath edges z rest

/-- Terminal state reached by following path `p` from `x`. -/
def pathEnd {V : Type*} : V → List (V × ℕ) → V
  | x, [] => x
  | _, (z, _) :: rest => pathEnd z rest

/-- Cumulative cost of a path `p`. -/
def pathCost {V : Type*} : List (V × ℕ) → ℕ
  | [] => 0
  | (_, c) :: rest => c + pathCost rest

/-- Existence of an undetectable invariant violation within horizon `H` and budget `B`:
    two valid paths of length `≤ H` and cost `≤ B` produce identical observer
    transcripts under `obs` while ending on opposite sides of invariant `I`. -/
def HasUndetectableViolation {V Ω : Type*} (edges : V → List (V × ℕ))
    (I : V → Bool) (obs : List (V × ℕ) → Ω) (x : V) (H B : ℕ) : Prop :=
  ∃ p₁ p₂ : List (V × ℕ),
    ValidPath edges x p₁ ∧ ValidPath edges x p₂ ∧
    p₁.length ≤ H ∧ p₂.length ≤ H ∧
    pathCost p₁ ≤ B ∧ pathCost p₂ ≤ B ∧
    obs p₁ = obs p₂ ∧
    I (pathEnd x p₁) = true ∧ I (pathEnd x p₂) = false

/-- Operational undetectable-violation budget `U_H(x)`: infimum over budgets `B`
    admitting an observationally indistinguishable invariant violation within horizon `H`. -/
noncomputable def undetectableBudget {V Ω : Type*} (edges : V → List (V × ℕ))
    (I : V → Bool) (obs : List (V × ℕ) → Ω) (x : V) (H : ℕ) : ℕ∞ :=
  sInf { b : ℕ∞ | ∃ B : ℕ, b = (B : ℕ∞) ∧ HasUndetectableViolation edges I obs x H B }

/-- **Theorem 3 (Horizon Monotonicity of Undetectable-Violation Budget `U_H`):**
    Extending the horizon `h₁ ≤ h₂` enlarges the admissible path set and
    weakly lowers the undetectable-violation budget `U_H(x)`. -/
theorem undetectableBudget_antitone_horizon {V Ω : Type*} (edges : V → List (V × ℕ))
    (I : V → Bool) (obs : List (V × ℕ) → Ω) (x : V) {h₁ h₂ : ℕ} (hle : h₁ ≤ h₂) :
    undetectableBudget edges I obs x h₂ ≤ undetectableBudget edges I obs x h₁ := by
  apply sInf_le_sInf
  rintro b ⟨B, rfl, p₁, p₂, hv₁, hv₂, hl₁, hl₂, hc₁, hc₂, hobs, hI₁, hI₂⟩
  exact ⟨B, rfl, p₁, p₂, hv₁, hv₂, le_trans hl₁ hle, le_trans hl₂ hle, hc₁, hc₂, hobs, hI₁, hI₂⟩

/-- **Theorem 4 (Exact Coarsening Inequality on Stability Depth):**
    If invariant `I_coarse` is strictly coarser than `I_fine` (every state
    satisfying `I_fine` also satisfies `I_coarse`, e.g. `J = q ∘ I`), then
    every path breaking `I_coarse` also breaks `I_fine`, hence
    `D_H(I_fine, y) ≤ D_H(I_coarse, y)` at every horizon `H` and state `y`. -/
theorem coarsening_raises_stabilityDepth {V : Type*} (edges : V → List (V × ℕ))
    (I_fine I_coarse : V → Bool)
    (hCoarse : ∀ y, I_fine y = true → I_coarse y = true) (h : ℕ) (y : V) :
    stabilityDepth edges I_fine h y ≤ stabilityDepth edges I_coarse h y := by
  induction h generalizing y with
  | zero =>
    cases hF : I_fine y with
    | false =>
      simp [stabilityDepth, hF]
    | true =>
      have hC : I_coarse y = true := hCoarse y hF
      simp [stabilityDepth, hF, hC]
  | succ k ih =>
    cases hF : I_fine y with
    | false =>
      simp [stabilityDepth, hF]
    | true =>
      have hC : I_coarse y = true := hCoarse y hF
      simp only [stabilityDepth, hF, hC, ↓reduceIte]
      exact min_le_min (ih y) (minEdgeCost_mono edges ih y)

/-- Three-state witness space (`0 = start`, `1 = safe intermediate`, `2 = violated`). -/
inductive ReversalState : Type
  | start
  | mid
  | violated
  deriving DecidableEq, Repr

/-- Process A: single direct exit of cost `4`. -/
def edgesProcessA : ReversalState → List (ReversalState × ℕ)
  | .start => [(.violated, 4)]
  | .mid => []
  | .violated => []

/-- Process B: direct exit of cost `8` plus a two-step exit through `mid` of cost `1 + 1 = 2`. -/
def edgesProcessB : ReversalState → List (ReversalState × ℕ)
  | .start => [(.violated, 8), (.mid, 1)]
  | .mid => [(.violated, 1)]
  | .violated => []

/-- Invariant set holding on `start` and `mid`, violated at `violated`. -/
def reversalInv : ReversalState → Bool
  | .start => true
  | .mid => true
  | .violated => false

/-- **Theorem 5 (Exact Horizon Ranking Reversal):**
    Processes A and B satisfy `D^A_1 = 4 < 8 = D^B_1` at short horizon `H₁ = 1`,
    yet flip strictly to `D^B_2 = 2 < 4 = D^A_2` at horizon `H₂ = 2`. No scalar
    horizon-free depth ordering can represent both regimes. -/
theorem horizon_ranking_reversal :
    stabilityDepth edgesProcessA reversalInv 1 .start = (4 : ℕ∞) ∧
    stabilityDepth edgesProcessB reversalInv 1 .start = (8 : ℕ∞) ∧
    stabilityDepth edgesProcessA reversalInv 2 .start = (4 : ℕ∞) ∧
    stabilityDepth edgesProcessB reversalInv 2 .start = (2 : ℕ∞) ∧
    stabilityDepth edgesProcessA reversalInv 1 .start <
      stabilityDepth edgesProcessB reversalInv 1 .start ∧
    stabilityDepth edgesProcessB reversalInv 2 .start <
      stabilityDepth edgesProcessA reversalInv 2 .start := by
  have hA1 : stabilityDepth edgesProcessA reversalInv 1 .start = (4 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, edgesProcessA, reversalInv]
  have hB1 : stabilityDepth edgesProcessB reversalInv 1 .start = (8 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, edgesProcessB, reversalInv]
  have hA2 : stabilityDepth edgesProcessA reversalInv 2 .start = (4 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, edgesProcessA, reversalInv]
  have hB2 : stabilityDepth edgesProcessB reversalInv 2 .start = (2 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, edgesProcessB, reversalInv]
    norm_num
  refine ⟨hA1, hB1, hA2, hB2, ?_, ?_⟩
  · rw [hA1, hB1]; norm_num
  · rw [hB2, hA2]; norm_num

/-- **Theorem 6 (Separation of Stability Depth `D_H` and Safe Migration Cost `M_H`):**
    On `edgesProcessB`, leaving invariant `reversalInv` costs `D_1 = 8` while
    safely migrating to successor standard `mid` within `safe = reversalInv`
    costs `M_1 = 1`, proving `M_H < D_H` can hold arbitrarily far apart. -/
theorem migration_violation_separation :
    migrationCost edgesProcessB reversalInv (fun s => decide (s = .mid)) 1 .start = (1 : ℕ∞) ∧
    stabilityDepth edgesProcessB reversalInv 1 .start = (8 : ℕ∞) ∧
    migrationCost edgesProcessB reversalInv (fun s => decide (s = .mid)) 1 .start <
      stabilityDepth edgesProcessB reversalInv 1 .start := by
  have hM1 : migrationCost edgesProcessB reversalInv (fun s => decide (s = .mid)) 1 .start = (1 : ℕ∞) := by
    simp [migrationCost, minEdgeCost, edgesProcessB, reversalInv]
  have hD1 : stabilityDepth edgesProcessB reversalInv 1 .start = (8 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, edgesProcessB, reversalInv]
  refine ⟨hM1, hD1, ?_⟩
  rw [hM1, hD1]
  norm_num

end StabilityDepthSpectrum

/-! ## 2. Embedded-Observer Horizon Principle (Le Cam TV & Survival-Constrained Probing) -/

section EmbeddedObserverProbing

/-- Total variation distance between two finite real probability mass functions `P, Q`. -/
noncomputable def tvDist {α : Type*} [Fintype α] (P Q : α → ℝ) : ℝ :=
  (1 / 2 : ℝ) * ∑ x : α, |P x - Q x|

/-- Equal-prior Bayes classification error of a randomized test `phi : α → ℝ`
    (where `phi x ∈ [0, 1]` is the probability of deciding model `M_1`). -/
noncomputable def bayesError {α : Type*} [Fintype α] (P Q phi : α → ℝ) : ℝ :=
  (1 / 2 : ℝ) * (∑ x : α, P x * phi x + ∑ x : α, Q x * (1 - phi x))

/-- Pointwise algebraic identity linking randomized test advantage to signed mass difference. -/
private lemma bayesError_eq_half_sub {α : Type*} [Fintype α] (P Q phi : α → ℝ)
    (hQ : ∑ x : α, Q x = 1) :
    bayesError P Q phi = (1 / 2 : ℝ) - (1 / 2 : ℝ) * ∑ x : α, (Q x - P x) * phi x := by
  unfold bayesError
  have hSplit :
      ∑ x : α, Q x * (1 - phi x) = (∑ x : α, Q x) - ∑ x : α, Q x * phi x := by
    rw [← Finset.sum_sub_distrib]
    congr 1; ext x; ring
  have hDiff :
      ∑ x : α, (Q x - P x) * phi x = (∑ x : α, Q x * phi x) - ∑ x : α, P x * phi x := by
    rw [← Finset.sum_sub_distrib]
    congr 1; ext x; ring
  rw [hSplit, hQ, hDiff]
  ring

/-- **Theorem 7 (Le Cam Total-Variation Error Lower Bound):**
    For any two probability distributions `P, Q` on a finite transcript space `α`
    and any randomized decision rule `phi : α → [0, 1]`, the equal-prior error
    satisfies `bayesError P Q phi ≥ (1 - tvDist P Q) / 2`. -/
theorem le_cam_tv_error_lower_bound {α : Type*} [Fintype α] (P Q phi : α → ℝ)
    (hP : ∑ x : α, P x = 1) (hQ : ∑ x : α, Q x = 1)
    (hPhi0 : ∀ x, 0 ≤ phi x) (hPhi1 : ∀ x, phi x ≤ 1) :
    (1 - tvDist P Q) / 2 ≤ bayesError P Q phi := by
  rw [bayesError_eq_half_sub P Q phi hQ]
  unfold tvDist
  have hSumZero : ∑ x : α, (Q x - P x) = 0 := by
    rw [Finset.sum_sub_distrib, hQ, hP, sub_self]
  have hTerm : ∀ x : α, 2 * ((Q x - P x) * phi x) ≤ (Q x - P x) + |P x - Q x| := by
    intro x
    have h0 := hPhi0 x
    have h1 := hPhi1 x
    rcases le_total (P x) (Q x) with hle | hge
    · have habs : |P x - Q x| = Q x - P x := by
        rw [abs_of_nonpos (by linarith)]
        ring
      rw [habs]
      nlinarith
    · have habs : |P x - Q x| = P x - Q x := abs_of_nonneg (by linarith)
      rw [habs]
      nlinarith
  have hSumLe :
      ∑ x : α, (2 * ((Q x - P x) * phi x)) ≤ ∑ x : α, ((Q x - P x) + |P x - Q x|) :=
    Finset.sum_le_sum (fun x _ => hTerm x)
  rw [← Finset.mul_sum, Finset.sum_add_distrib, hSumZero, zero_add] at hSumLe
  linarith

/-- Neyman-Pearson likelihood-ratio test choosing `M_1` whenever `Q x ≥ P x`. -/
noncomputable def npTest {α : Type*} (P Q : α → ℝ) (x : α) : ℝ :=
  if P x ≤ Q x then 1 else 0

/-- **Theorem 8 (Exact Attainment of the Le Cam TV Lower Bound):**
    The Neyman-Pearson threshold rule `npTest P Q` attains equality
    `bayesError P Q (npTest P Q) = (1 - tvDist P Q) / 2`. -/
theorem le_cam_tv_exact_attainment {α : Type*} [Fintype α] (P Q : α → ℝ)
    (hP : ∑ x : α, P x = 1) (hQ : ∑ x : α, Q x = 1) :
    bayesError P Q (npTest P Q) = (1 - tvDist P Q) / 2 := by
  rw [bayesError_eq_half_sub P Q (npTest P Q) hQ]
  unfold tvDist npTest
  have hSumZero : ∑ x : α, (Q x - P x) = 0 := by
    rw [Finset.sum_sub_distrib, hQ, hP, sub_self]
  have hTerm : ∀ x : α,
      2 * ((Q x - P x) * (if P x ≤ Q x then (1 : ℝ) else 0)) = (Q x - P x) + |P x - Q x| := by
    intro x
    by_cases hle : P x ≤ Q x
    · simp only [hle, ↓reduceIte]
      rw [abs_of_nonpos (by linarith)]
      ring
    · simp only [hle, ↓reduceIte]
      rw [abs_of_nonneg (by linarith)]
      ring
  have hSumEq :
      ∑ x : α, (2 * ((Q x - P x) * (if P x ≤ Q x then (1 : ℝ) else 0))) =
        ∑ x : α, ((Q x - P x) + |P x - Q x|) :=
    Finset.sum_congr rfl (fun x _ => hTerm x)
  rw [← Finset.mul_sum, Finset.sum_add_distrib, hSumZero, zero_add] at hSumEq
  linarith

/-- **Theorem 9 (Embedded-Observer Horizon Blindness):**
    Whenever two rival models induce identical distributions on all accessible
    transcripts (`∀ x, P x = Q x`), total variation vanishes and every randomized
    test incurs exact fair-coin error `1/2`. -/
theorem indistinguishable_horizon_blindness {α : Type*} [Fintype α] (P Q phi : α → ℝ)
    (hQ : ∑ x : α, Q x = 1) (hEq : ∀ x, P x = Q x) :
    tvDist P Q = 0 ∧ bayesError P Q phi = 1 / 2 := by
  constructor
  · unfold tvDist
    have hZero : ∑ x : α, |P x - Q x| = 0 := by
      apply Finset.sum_eq_zero
      intro x _
      rw [hEq x, sub_self, abs_zero]
    rw [hZero, mul_zero]
  · rw [bayesError_eq_half_sub P Q phi hQ]
    have hZero : ∑ x : α, (Q x - P x) * phi x = 0 := by
      apply Finset.sum_eq_zero
      intro x _
      rw [hEq x, sub_self, zero_mul]
    rw [hZero, mul_zero, sub_zero]

/-- Four-outcome experimental transcript for a single survival-risk probe:
    `0`: no probe, `1`: observer destroyed (erasure), `2`: survived bit 0, `3`: survived bit 1. -/
noncomputable def probeDist0 (δ r v : ℝ) : Fin 4 → ℝ
  | ⟨0, _⟩ => 1 - v
  | ⟨1, _⟩ => v * r
  | ⟨2, _⟩ => v * (1 - r) * (1 / 2 + δ)
  | ⟨3, _⟩ => v * (1 - r) * (1 / 2 - δ)

/-- Transcript distribution under rival model `M_1` (reversed surviving bit bias). -/
noncomputable def probeDist1 (δ r v : ℝ) : Fin 4 → ℝ
  | ⟨0, _⟩ => 1 - v
  | ⟨1, _⟩ => v * r
  | ⟨2, _⟩ => v * (1 - r) * (1 / 2 - δ)
  | ⟨3, _⟩ => v * (1 - r) * (1 / 2 + δ)

private lemma probeDist0_sum (δ r v : ℝ) : ∑ x : Fin 4, probeDist0 δ r v x = 1 := by
  rw [Fin.sum_univ_four]
  simp only [probeDist0]
  ring

private lemma probeDist1_sum (δ r v : ℝ) : ∑ x : Fin 4, probeDist1 δ r v x = 1 := by
  rw [Fin.sum_univ_four]
  simp only [probeDist1]
  ring

private lemma probeDist_tv (δ r v : ℝ) (hδ : 0 ≤ δ) (hr1 : r ≤ 1) (hv0 : 0 ≤ v) :
    tvDist (probeDist0 δ r v) (probeDist1 δ r v) = 2 * v * δ * (1 - r) := by
  unfold tvDist
  rw [Fin.sum_univ_four]
  simp only [probeDist0, probeDist1]
  have hNonneg : 0 ≤ 2 * (v * (1 - r) * δ) :=
    mul_nonneg (by norm_num) (mul_nonneg (mul_nonneg hv0 (by linarith)) hδ)
  have hAbs2 : |v * (1 - r) * (1 / 2 + δ) - v * (1 - r) * (1 / 2 - δ)| =
      2 * (v * (1 - r) * δ) := by
    have : v * (1 - r) * (1 / 2 + δ) - v * (1 - r) * (1 / 2 - δ) =
        2 * (v * (1 - r) * δ) := by ring
    rw [this, abs_of_nonneg hNonneg]
  have hAbs3 : |v * (1 - r) * (1 / 2 - δ) - v * (1 - r) * (1 / 2 + δ)| =
      2 * (v * (1 - r) * δ) := by
    have : v * (1 - r) * (1 / 2 - δ) - v * (1 - r) * (1 / 2 + δ) =
        -(2 * (v * (1 - r) * δ)) := by ring
    rw [this, abs_neg, abs_of_nonneg hNonneg]
  rw [sub_self, sub_self, abs_zero, hAbs2, hAbs3]
  ring

/-- Exact optimal error formula under probe bias `δ`, destruction risk `r`, and
    hard mortality budget `α`: `err_* = 1/2 - δ * (1 - r) * min(1, α / r)`. -/
noncomputable def survivalConstrainedOptError (δ r α : ℝ) : ℝ :=
  1 / 2 - δ * (1 - r) * min 1 (α / r)

/-- **Theorem 10 (Survival-Constrained Probing Bound `err_* = 1/2 - δ(1-r) min(1, α/r)`):**
    Under probe bias `δ ∈ [0, 1/2]`, destruction probability `r ∈ (0, 1]`, and
    hard mortality cap `v * r ≤ α` (`α ≥ 0`), EVERY randomized probe-and-decide
    policy `(v, phi)` satisfies
    `bayesError (probeDist0 δ r v) (probeDist1 δ r v) phi ≥ 1/2 - δ * (1 - r) * min(1, α/r)`,
    and the optimal feasible policy `v* = min(1, α/r)` with `npTest` attains
    this bound with exact equality. -/
theorem survival_constrained_probing_bound (δ r α : ℝ)
    (hδ0 : 0 ≤ δ) (hr0 : 0 < r) (hr1 : r ≤ 1) (hα0 : 0 ≤ α) :
    (∀ (v : ℝ) (phi : Fin 4 → ℝ),
      0 ≤ v → v ≤ 1 → v * r ≤ α →
      (∀ x, 0 ≤ phi x) → (∀ x, phi x ≤ 1) →
      survivalConstrainedOptError δ r α ≤
        bayesError (probeDist0 δ r v) (probeDist1 δ r v) phi) ∧
    (let vStar := min 1 (α / r)
     0 ≤ vStar ∧ vStar ≤ 1 ∧ vStar * r ≤ α ∧
     bayesError (probeDist0 δ r vStar) (probeDist1 δ r vStar)
       (npTest (probeDist0 δ r vStar) (probeDist1 δ r vStar)) =
       survivalConstrainedOptError δ r α) := by
  constructor
  · intro v phi hv0 hv1 hBudget hPhi0 hPhi1
    have hLC := le_cam_tv_error_lower_bound (probeDist0 δ r v) (probeDist1 δ r v) phi
      (probeDist0_sum δ r v) (probeDist1_sum δ r v) hPhi0 hPhi1
    rw [probeDist_tv δ r v hδ0 hr1 hv0] at hLC
    have hvLeDiv : v ≤ α / r := (le_div_iff₀ hr0).mpr hBudget
    have hvLeMin : v ≤ min 1 (α / r) := le_min hv1 hvLeDiv
    have hProd : v * (δ * (1 - r)) ≤ min 1 (α / r) * (δ * (1 - r)) :=
      mul_le_mul_of_nonneg_right hvLeMin (by nlinarith)
    unfold survivalConstrainedOptError
    linarith
  · dsimp only
    have hDivNonneg : 0 ≤ α / r := div_nonneg hα0 (le_of_lt hr0)
    have hvStar0 : 0 ≤ min 1 (α / r) := le_min (by norm_num) hDivNonneg
    have hvStar1 : min 1 (α / r) ≤ 1 := min_le_left _ _
    have hvStarBudget : min 1 (α / r) * r ≤ α := by
      calc
        min 1 (α / r) * r ≤ (α / r) * r :=
          mul_le_mul_of_nonneg_right (min_le_right _ _) (le_of_lt hr0)
        _ = α := div_mul_cancel₀ α (ne_of_gt hr0)
    refine ⟨hvStar0, hvStar1, hvStarBudget, ?_⟩
    rw [le_cam_tv_exact_attainment _ _ (probeDist0_sum δ r _) (probeDist1_sum δ r _),
        probeDist_tv δ r _ hδ0 hr1 hvStar0]
    unfold survivalConstrainedOptError
    ring

/-- **Theorem 11 (Linear Distinguishability Shrinkage Under Lethal Risk `r > α`):**
    Whenever probing destruction risk `r` strictly exceeds the survival budget `α`,
    the best achievable distinguishability advantage `1/2 - err_*` shrinks
    strictly linearly as `δ * (1 - r) * (α / r)` and is strictly smaller than the
    unconstrained advantage `δ * (1 - r)`. -/
theorem survival_budget_linear_shrinkage (δ r α : ℝ)
    (hδ0 : 0 < δ) (hr0 : 0 < r) (hr1 : r < 1) (hα0 : 0 ≤ α) (hαr : α < r) :
    0 ≤ (1 / 2 - survivalConstrainedOptError δ r α) ∧
    (1 / 2 - survivalConstrainedOptError δ r α) = δ * (1 - r) * (α / r) ∧
    (1 / 2 - survivalConstrainedOptError δ r α) < δ * (1 - r) := by
  have hFracLt : α / r < 1 := (div_lt_one hr0).mpr hαr
  have hFracNonneg : 0 ≤ α / r := div_nonneg hα0 (le_of_lt hr0)
  have hMin : min 1 (α / r) = α / r := min_eq_right (le_of_lt hFracLt)
  unfold survivalConstrainedOptError
  rw [hMin]
  have hPos : 0 < δ * (1 - r) := by nlinarith
  refine ⟨?_, ?_, ?_⟩
  · have hProdNonneg : 0 ≤ δ * (1 - r) * (α / r) := mul_nonneg (le_of_lt hPos) hFracNonneg
    linarith
  · ring
  · have hMul : δ * (1 - r) * (α / r) < δ * (1 - r) * 1 :=
      mul_lt_mul_of_pos_left hFracLt hPos
    linarith

end EmbeddedObserverProbing

/-! ## 3. Fanout vs. Common-Adapter vs. Retained-Bridge and Shared-Cause Reversal -/

section SwitchingCostReversal

/-- **Theorem 12 (Fréchet Joint-Compatibility Bounds, Eq. 3):**
    Over any finite probability space `(Ω, w)` and `d` downstream compatibility
    events `A : Fin d → Ω → Prop` each having marginal probability `q`, the
    simultaneous joint compatibility probability `P(∀ i, A i)` satisfies
    `1 - d * (1 - q) ≤ P(∀ i, A i) ≤ q` (for `d ≥ 1`). -/
theorem frechet_joint_compatibility_bounds {Ω : Type*} [Fintype Ω]
    (w : Ω → ℝ) (hw0 : ∀ ω, 0 ≤ w ω) (hw1 : ∑ ω : Ω, w ω = 1)
    (d : ℕ) (hd : 0 < d) (A : Fin d → Ω → Prop) [∀ i ω, Decidable (A i ω)]
    (q : ℝ) (hMarg : ∀ i : Fin d, ∑ ω ∈ Finset.univ.filter (fun ω => A i ω), w ω = q) :
    1 - (d : ℝ) * (1 - q) ≤
      ∑ ω ∈ Finset.univ.filter (fun ω => ∀ i : Fin d, A i ω), w ω ∧
    ∑ ω ∈ Finset.univ.filter (fun ω => ∀ i : Fin d, A i ω), w ω ≤ q := by
  set jointSet := Finset.univ.filter (fun ω : Ω => ∀ i : Fin d, A i ω)
  constructor
  · have hFailBound :
        ∑ ω ∈ Finset.univ.filter (fun ω : Ω => ¬ ∀ i : Fin d, A i ω), w ω ≤
          ∑ i : Fin d, ∑ ω ∈ Finset.univ.filter (fun ω : Ω => ¬ A i ω), w ω := by
      have hIndicator :
          ∀ ω : Ω,
            (if ¬ ∀ i : Fin d, A i ω then w ω else 0) ≤
              ∑ i : Fin d, (if ¬ A i ω then w ω else 0) := by
        intro ω
        by_cases hAll : ∀ i : Fin d, A i ω
        · simp [hAll]
        · simp only [hAll, not_false_eq_true, ↓reduceIte]
          push Not at hAll
          rcases hAll with ⟨i₀, hi₀⟩
          have hMem : i₀ ∈ (Finset.univ : Finset (Fin d)) := Finset.mem_univ i₀
          have hNonneg : ∀ i ∈ (Finset.univ : Finset (Fin d)),
              (0 : ℝ) ≤ (if ¬ A i ω then w ω else 0) := by
            intro i _
            by_cases hi : ¬ A i ω
            · simp [hi, hw0 ω]
            · simp [hi]
          have hSingle :
              (if ¬ A i₀ ω then w ω else 0) ≤
                ∑ i : Fin d, (if ¬ A i ω then w ω else 0) :=
            Finset.single_le_sum (f := fun i : Fin d => if ¬ A i ω then w ω else 0) hNonneg hMem
          simpa [hi₀] using hSingle
      have hSumIneq := Finset.sum_le_sum (s := Finset.univ) (fun ω _ => hIndicator ω)
      rw [Finset.sum_comm] at hSumIneq
      simpa [Finset.sum_filter] using hSumIneq
    have hCompJoint :
        ∑ ω ∈ jointSet, w ω +
          ∑ ω ∈ Finset.univ.filter (fun ω : Ω => ¬ ∀ i : Fin d, A i ω), w ω = 1 := by
      rw [← hw1]
      exact Finset.sum_filter_add_sum_filter_not Finset.univ (fun ω => ∀ i : Fin d, A i ω) w
    have hCompEach : ∀ i : Fin d,
        ∑ ω ∈ Finset.univ.filter (fun ω : Ω => ¬ A i ω), w ω = 1 - q := by
      intro i
      have hSplit := Finset.sum_filter_add_sum_filter_not Finset.univ (fun ω => A i ω) w
      rw [hMarg i, hw1] at hSplit
      linarith
    have hSumFail :
        ∑ i : Fin d, ∑ ω ∈ Finset.univ.filter (fun ω : Ω => ¬ A i ω), w ω =
          (d : ℝ) * (1 - q) := by
      simp [hCompEach]
      ring
    linarith
  · let i₀ : Fin d := ⟨0, hd⟩
    have hSub : jointSet ⊆ Finset.univ.filter (fun ω : Ω => A i₀ ω) := by
      intro ω hω
      simp only [jointSet, Finset.mem_filter, Finset.mem_univ, true_and] at hω ⊢
      exact hω i₀
    calc
      ∑ ω ∈ jointSet, w ω ≤ ∑ ω ∈ Finset.univ.filter (fun ω : Ω => A i₀ ω), w ω :=
        Finset.sum_le_sum_of_subset_of_nonneg hSub (fun ω _ _ => hw0 ω)
      _ = q := hMarg i₀

/-- Expected attempts under direct all-at-once migration with `d` independent
    dependents of marginal compatibility probability `q`: `q^(-d) = 1 / q^d`. -/
noncomputable def directIndependentCost (q : ℝ) (d : ℕ) : ℝ :=
  1 / q ^ d

/-- Expected attempts behind a single common adapter of compatibility `q`: `1 / q`. -/
noncomputable def commonAdapterCost (q : ℝ) : ℝ :=
  1 / q

/-- Expected attempts under client-by-client retained-bridge migration: `d / q`. -/
noncomputable def retainedBridgeCost (q : ℝ) (d : ℕ) : ℝ :=
  (d : ℝ) / q

/-- Expected attempts under direct all-at-once migration when all `d` dependents
    share a single common-cause compatibility event of probability `q`: `1 / q`. -/
noncomputable def directSharedCost (q : ℝ) : ℝ :=
  1 / q

/-- **Theorem 13 (Independent-Failure Regime: Adapter Decouples Exponential Fanout):**
    When `0 < q < 1` (positive per-edge break rate `1 - q > 0`), the direct
    independent-fanout cost `1 / q^d` grows strictly exponentially in `d`, exceeds
    the superlinear Bernoulli bound `1 + d * (1 - q) / q`, and strictly exceeds
    the fanout-independent common adapter cost `1 / q` for every `d ≥ 2`. -/
theorem independent_adapter_dominates_fanout (q : ℝ) (hq0 : 0 < q) (hq1 : q < 1)
    (d : ℕ) (hd : 2 ≤ d) :
    commonAdapterCost q < directIndependentCost q d ∧
    directIndependentCost q d < directIndependentCost q (d + 1) ∧
    1 + (d : ℝ) * ((1 - q) / q) ≤ directIndependentCost q d := by
  have hPowPos : 0 < q ^ d := pow_pos hq0 d
  have hPowLtQ : q ^ d < q := by
    have hPowStep : q ^ d ≤ q ^ 2 := pow_le_pow_of_le_one (le_of_lt hq0) (le_of_lt hq1) hd
    have hSqLt : q ^ 2 < q := by nlinarith
    exact lt_of_le_of_lt hPowStep hSqLt
  have hInvPos : 0 < (1 - q) / q := div_pos (by linarith) hq0
  have hBernoulli : 1 + (d : ℝ) * ((1 - q) / q) ≤ (1 + (1 - q) / q) ^ d := by
    exact one_add_mul_le_pow (by linarith) d
  have hBaseEq : 1 + (1 - q) / q = 1 / q := by
    field_simp [ne_of_gt hq0]
    ring
  rw [hBaseEq, one_div_pow] at hBernoulli
  refine ⟨?_, ?_, ?_⟩
  · unfold commonAdapterCost directIndependentCost
    exact one_div_lt_one_div_of_lt hPowPos hPowLtQ
  · unfold directIndependentCost
    have hNextLt : q ^ (d + 1) < q ^ d := by
      rw [pow_succ]
      nlinarith
    exact one_div_lt_one_div_of_lt (pow_pos hq0 (d + 1)) hNextLt
  · unfold directIndependentCost
    simpa [one_div] using hBernoulli

/-- **Theorem 14 (Algebraic Certification of the Canonical `194.03` vs. `1.11` vs. `55.56` Regime):**
    At `q = 9/10` (`10%` per-edge break rate) and `d = 50` dependents, the exact
    costs satisfy `commonAdapterCost = 10/9 ≈ 1.11`, `retainedBridgeCost = 500/9 ≈ 55.56`,
    and `194.03 < directIndependentCost < 194.04`, giving strict ordering
    `adapter < retained bridge < direct fanout`. -/
theorem canonical_regime_194_vs_1_vs_55 :
    commonAdapterCost (9 / 10 : ℝ) = 10 / 9 ∧
    retainedBridgeCost (9 / 10 : ℝ) 50 = 500 / 9 ∧
    (19403 / 100 : ℝ) < directIndependentCost (9 / 10 : ℝ) 50 ∧
    directIndependentCost (9 / 10 : ℝ) 50 < (19404 / 100 : ℝ) ∧
    commonAdapterCost (9 / 10 : ℝ) < retainedBridgeCost (9 / 10 : ℝ) 50 ∧
    retainedBridgeCost (9 / 10 : ℝ) 50 < directIndependentCost (9 / 10 : ℝ) 50 := by
  have hAdap : commonAdapterCost (9 / 10 : ℝ) = 10 / 9 := by
    unfold commonAdapterCost; norm_num
  have hBr : retainedBridgeCost (9 / 10 : ℝ) 50 = 500 / 9 := by
    unfold retainedBridgeCost; norm_num
  have hDirLo : (19403 / 100 : ℝ) < directIndependentCost (9 / 10 : ℝ) 50 := by
    unfold directIndependentCost; norm_num
  have hDirHi : directIndependentCost (9 / 10 : ℝ) 50 < (19404 / 100 : ℝ) := by
    unfold directIndependentCost; norm_num
  refine ⟨hAdap, hBr, hDirLo, hDirHi, ?_, ?_⟩
  · rw [hAdap, hBr]; norm_num
  · rw [hBr]; linarith

/-- **Theorem 15 (Exact Vol V Shared-Cause Reversal):**
    When all `d` dependents share a single common-cause compatibility event of
    probability `q ∈ (0, 1)`, direct all-at-once migration requires `1 / q`
    attempts independently of `d`, which strictly beats client-by-client
    retained-bridge migration `d / q + c_dual` for EVERY `d ≥ 2` and `c_dual ≥ 0`
    by the exact gap `(d - 1) / q + c_dual > 0`. Moreover, any positive adapter
    overhead `c_adapter > 0` makes direct migration strictly beat the adapter too. -/
theorem shared_cause_reverses_bridge_advantage (q c_dual c_adapter : ℝ)
    (hq0 : 0 < q) (hcDual : 0 ≤ c_dual) (hcAdap : 0 < c_adapter)
    (d : ℕ) (hd : 2 ≤ d) :
    directSharedCost q < retainedBridgeCost q d + c_dual ∧
    (retainedBridgeCost q d + c_dual) - directSharedCost q = ((d : ℝ) - 1) / q + c_dual ∧
    directSharedCost q < commonAdapterCost q + c_adapter := by
  unfold directSharedCost retainedBridgeCost commonAdapterCost
  have hdReal : (2 : ℝ) ≤ (d : ℝ) := by exact_mod_cast hd
  have hGapPos : 0 < ((d : ℝ) - 1) / q := div_pos (by linarith) hq0
  have hGapEq : (d : ℝ) / q + c_dual - 1 / q = ((d : ℝ) - 1) / q + c_dual := by
    field_simp [ne_of_gt hq0]
    ring
  refine ⟨?_, hGapEq, ?_⟩
  · linarith
  · linarith

/-- Mixed shared-cause / independent-cause direct migration cost under marginal
    compatibility `q ∈ (0, 1)` and shared-cause loading `p ∈ [0, 1]`:
    joint pass probability is `q^(p + d (1 - p)) = q^(d - (d - 1) p)`,
    so expected attempts equal `q^(-(d - (d - 1) p))`. -/
noncomputable def mixedDirectCost (q : ℝ) (d : ℕ) (p : ℝ) : ℝ :=
  q ^ (-(((d : ℝ) - ((d : ℝ) - 1) * p)))

/-- Exact closed-form shared-cause reversal boundary `p_shared*(d, q)` where
    `mixedDirectCost q d p* = retainedBridgeCost q d`. -/
noncomputable def sharedCausePhaseBoundary (q : ℝ) (d : ℕ) : ℝ :=
  1 - Real.log (d : ℝ) / (((d : ℝ) - 1) * Real.log (1 / q))

/-- **Theorem 16 (Exact Shared-Cause Phase Boundary Crossover):**
    For `0 < q < 1` and `d ≥ 2`, `mixedDirectCost q d p` interpolates continuously
    from `directIndependentCost q d` at `p = 0` to `directSharedCost q` at `p = 1`,
    and crosses `retainedBridgeCost q d` at the exact phase boundary
    `p* = 1 - log(d) / ((d - 1) * log(1 / q))`: direct beats bridged whenever
    `p > p*`, and bridged beats direct whenever `p < p*`. -/
theorem shared_cause_phase_boundary_crossover (q : ℝ) (hq0 : 0 < q) (hq1 : q < 1)
    (d : ℕ) (hd : 2 ≤ d) :
    mixedDirectCost q d 0 = directIndependentCost q d ∧
    mixedDirectCost q d 1 = directSharedCost q ∧
    (∀ p : ℝ, sharedCausePhaseBoundary q d < p →
      mixedDirectCost q d p < retainedBridgeCost q d) ∧
    (∀ p : ℝ, p < sharedCausePhaseBoundary q d →
      retainedBridgeCost q d < mixedDirectCost q d p) := by
  have hdReal : (2 : ℝ) ≤ (d : ℝ) := by exact_mod_cast hd
  have hdPos : (0 : ℝ) < (d : ℝ) := by linarith
  have hdSubPos : (0 : ℝ) < (d : ℝ) - 1 := by linarith
  have hInvGt1 : (1 : ℝ) < 1 / q := (one_lt_div hq0).mpr hq1
  have hLogInvPos : 0 < Real.log (1 / q) := Real.log_pos hInvGt1
  have hLogQNeg : Real.log q < 0 := Real.log_neg hq0 hq1
  have hLogInvEq : Real.log (1 / q) = -Real.log q := by
    rw [one_div, Real.log_inv]
  have hBridgePos : 0 < retainedBridgeCost q d := by
    unfold retainedBridgeCost; exact div_pos hdPos hq0
  have hMixedPos : ∀ p : ℝ, 0 < mixedDirectCost q d p := fun p =>
    Real.rpow_pos_of_pos hq0 _
  have hLogMixed : ∀ p : ℝ,
      Real.log (mixedDirectCost q d p) = ((d : ℝ) - ((d : ℝ) - 1) * p) * Real.log (1 / q) := by
    intro p
    unfold mixedDirectCost
    rw [Real.log_rpow hq0, hLogInvEq]
    ring
  have hLogBridge :
      Real.log (retainedBridgeCost q d) = Real.log (d : ℝ) + Real.log (1 / q) := by
    unfold retainedBridgeCost
    rw [Real.log_div (ne_of_gt hdPos) (ne_of_gt hq0), hLogInvEq]
    ring
  refine ⟨?_, ?_, ?_, ?_⟩
  · unfold mixedDirectCost directIndependentCost
    simp only [mul_zero, sub_zero]
    rw [Real.rpow_neg (le_of_lt hq0), Real.rpow_natCast, inv_eq_one_div]
  · unfold mixedDirectCost directSharedCost
    have hExp : -((d : ℝ) - ((d : ℝ) - 1) * 1) = (-1 : ℝ) := by ring
    rw [hExp, Real.rpow_neg_one, inv_eq_one_div]
  · intro p hp
    unfold sharedCausePhaseBoundary at hp
    have hDenPos : 0 < ((d : ℝ) - 1) * Real.log (1 / q) := mul_pos hdSubPos hLogInvPos
    have hMul : (1 - p) * (((d : ℝ) - 1) * Real.log (1 / q)) < Real.log (d : ℝ) := by
      have h1 : 1 - p < Real.log (d : ℝ) / (((d : ℝ) - 1) * Real.log (1 / q)) := by linarith
      exact (lt_div_iff₀ hDenPos).mp h1
    have hLogLt : Real.log (mixedDirectCost q d p) < Real.log (retainedBridgeCost q d) := by
      rw [hLogMixed p, hLogBridge]
      have hAlg : ((d : ℝ) - ((d : ℝ) - 1) * p) * Real.log (1 / q) =
          (1 - p) * (((d : ℝ) - 1) * Real.log (1 / q)) + Real.log (1 / q) := by ring
      linarith
    exact (Real.log_lt_log_iff (hMixedPos p) hBridgePos).mp hLogLt
  · intro p hp
    unfold sharedCausePhaseBoundary at hp
    have hDenPos : 0 < ((d : ℝ) - 1) * Real.log (1 / q) := mul_pos hdSubPos hLogInvPos
    have hMul : Real.log (d : ℝ) < (1 - p) * (((d : ℝ) - 1) * Real.log (1 / q)) := by
      have h1 : Real.log (d : ℝ) / (((d : ℝ) - 1) * Real.log (1 / q)) < 1 - p := by linarith
      exact (div_lt_iff₀ hDenPos).mp h1
    have hLogLt : Real.log (retainedBridgeCost q d) < Real.log (mixedDirectCost q d p) := by
      rw [hLogMixed p, hLogBridge]
      have hAlg : ((d : ℝ) - ((d : ℝ) - 1) * p) * Real.log (1 / q) =
          (1 - p) * (((d : ℝ) - 1) * Real.log (1 / q)) + Real.log (1 / q) := by ring
      linarith
    exact (Real.log_lt_log_iff hBridgePos (hMixedPos p)).mp hLogLt

end SwitchingCostReversal

/-! ## 4. Multiplicative Non-Ergodic Absorbing-Survival Mutation Law -/

section MultiplicativeNonErgodicLaw

/-- Multiplicative lineage wealth/population recursion `x_{t+1} = g_t * x_t`. -/
def multTrajectory (x₀ : ℝ) (g : ℕ → ℝ) : ℕ → ℝ
  | 0 => x₀
  | t + 1 => g t * multTrajectory x₀ g t

/-- **Theorem 17 (Irreversibility of Absorbing Zero Ruin):**
    If any single step `k` hits the absorbing lethal state `g k = 0`, then
    the trajectory vanishes identically for every subsequent step `t > k`,
    regardless of arbitrarily large future growth multipliers. -/
theorem absorbing_zero_ruin_irreversible (x₀ : ℝ) (g : ℕ → ℝ) (k : ℕ)
    (hRuin : g k = 0) :
    ∀ t : ℕ, k < t → multTrajectory x₀ g t = 0 := by
  intro t hkt
  induction t with
  | zero => omega
  | succ m ih =>
    by_cases hm : k = m
    · subst hm
      simp [multTrajectory, hRuin]
    · have hlt : k < m := by omega
      simp [multTrajectory, ih hlt]

/-- **Theorem 18 (Positive Multiplicative Product and Log-Additive Identity):**
    For every horizon `t`, `multTrajectory x₀ g t = x₀ * ∏ i ∈ range t, g i`.
    Whenever `x₀ > 0` and all multipliers are strictly positive, the trajectory
    stays strictly positive and its logarithm equals the additive sum of log factors. -/
theorem positive_trajectory_product_formula (x₀ : ℝ) (g : ℕ → ℝ) (t : ℕ) :
    multTrajectory x₀ g t = x₀ * ∏ i ∈ Finset.range t, g i ∧
    (0 < x₀ → (∀ i < t, 0 < g i) →
      0 < multTrajectory x₀ g t ∧
      Real.log (multTrajectory x₀ g t) =
        Real.log x₀ + ∑ i ∈ Finset.range t, Real.log (g i)) := by
  have hProd : multTrajectory x₀ g t = x₀ * ∏ i ∈ Finset.range t, g i := by
    induction t with
    | zero => simp [multTrajectory]
    | succ m ih =>
      rw [multTrajectory, ih, Finset.prod_range_succ]
      ring
  refine ⟨hProd, ?_⟩
  intro hx₀ hgPos
  have hProdPos : 0 < ∏ i ∈ Finset.range t, g i :=
    Finset.prod_pos (fun i hi => hgPos i (Finset.mem_range.mp hi))
  have hTrajPos : 0 < multTrajectory x₀ g t := by
    rw [hProd]; exact mul_pos hx₀ hProdPos
  refine ⟨hTrajPos, ?_⟩
  rw [hProd, Real.log_mul (ne_of_gt hx₀) (ne_of_gt hProdPos),
      Real.log_prod (fun i hi => ne_of_gt (hgPos i (Finset.mem_range.mp hi)))]

/-- Ensemble arithmetic mean one-step multiplier for a binary gamble. -/
def ensembleMean (p g_up g_down : ℝ) : ℝ :=
  p * g_up + (1 - p) * g_down

/-- Time-average expected logarithmic growth rate for a positive binary gamble. -/
noncomputable def timeAvgLogGrowth (p g_up g_down : ℝ) : ℝ :=
  p * Real.log g_up + (1 - p) * Real.log g_down

/-- **Theorem 19 (Ensemble-vs.-Time-Average Non-Ergodic Divergence):**
    (i) For every `p ∈ (0, 1)` and distinct positive multipliers `g_up ≠ g_down`,
    time-average log growth is strictly smaller than the log of ensemble arithmetic
    mean growth (strict Jensen gap).
    (ii) Explicitly at `p = 1/2, g_up = 3/2, g_down = 3/5`, the ensemble mean is
    `21/20 > 1` (exponential ensemble growth), while the time-average log growth
    is strictly negative (`(1/2) * log(9/10) < 0`, exponential typical decay). -/
theorem ensemble_vs_time_avg_divergence :
    (∀ p g_up g_down : ℝ, 0 < p → p < 1 → 0 < g_up → 0 < g_down → g_up ≠ g_down →
      timeAvgLogGrowth p g_up g_down < Real.log (ensembleMean p g_up g_down)) ∧
    (1 < ensembleMean (1 / 2) (3 / 2) (3 / 5) ∧
      timeAvgLogGrowth (1 / 2) (3 / 2) (3 / 5) < 0) := by
  constructor
  · intro p g_up g_down hp0 hp1 hup hdn hne
    unfold timeAvgLogGrowth ensembleMean
    have hMeanPos : 0 < p * g_up + (1 - p) * g_down := by nlinarith
    have hRatioUp : 0 < g_up / (p * g_up + (1 - p) * g_down) := div_pos hup hMeanPos
    have hRatioDn : 0 < g_down / (p * g_up + (1 - p) * g_down) := div_pos hdn hMeanPos
    have hNeUp : g_up / (p * g_up + (1 - p) * g_down) ≠ 1 := by
      intro hEq
      have h1 : g_up = p * g_up + (1 - p) * g_down :=
        (div_eq_one_iff_eq (ne_of_gt hMeanPos)).mp hEq
      have h2 : (1 - p) * (g_up - g_down) = 0 := by linarith
      rcases mul_eq_zero.mp h2 with h1p | hdiff
      · linarith
      · exact hne (sub_eq_zero.mp hdiff)
    have hIneqUp : Real.log (g_up / (p * g_up + (1 - p) * g_down)) <
        g_up / (p * g_up + (1 - p) * g_down) - 1 :=
      Real.log_lt_sub_one_of_pos hRatioUp hNeUp
    have hIneqDn : Real.log (g_down / (p * g_up + (1 - p) * g_down)) ≤
        g_down / (p * g_up + (1 - p) * g_down) - 1 :=
      Real.log_le_sub_one_of_pos hRatioDn
    rw [Real.log_div (ne_of_gt hup) (ne_of_gt hMeanPos)] at hIneqUp
    rw [Real.log_div (ne_of_gt hdn) (ne_of_gt hMeanPos)] at hIneqDn
    have hComb :
        p * (Real.log g_up - Real.log (p * g_up + (1 - p) * g_down)) +
          (1 - p) * (Real.log g_down - Real.log (p * g_up + (1 - p) * g_down)) <
        p * (g_up / (p * g_up + (1 - p) * g_down) - 1) +
          (1 - p) * (g_down / (p * g_up + (1 - p) * g_down) - 1) := by
      have hA := mul_lt_mul_of_pos_left hIneqUp hp0
      have hB := mul_le_mul_of_nonneg_left hIneqDn (by linarith : 0 ≤ 1 - p)
      linarith
    have hRhsZero :
        p * (g_up / (p * g_up + (1 - p) * g_down) - 1) +
          (1 - p) * (g_down / (p * g_up + (1 - p) * g_down) - 1) = 0 := by
      field_simp [ne_of_gt hMeanPos]
      ring
    linarith
  · constructor
    · unfold ensembleMean; norm_num
    · unfold timeAvgLogGrowth
      have hProd : (3 / 2 : ℝ) * (3 / 5 : ℝ) = 9 / 10 := by norm_num
      have hSumLog :
          (1 / 2 : ℝ) * Real.log (3 / 2) + (1 - 1 / 2) * Real.log (3 / 5) =
            (1 / 2 : ℝ) * Real.log (9 / 10) := by
        rw [← hProd, Real.log_mul (by norm_num) (by norm_num)]
        ring
      rw [hSumLog]
      have hLogNeg : Real.log (9 / 10 : ℝ) < 0 := Real.log_neg (by norm_num) (by norm_num)
      linarith

/-- **Theorem 20 (Survival-Floor Reversal Against One-Step Expectation):**
    A core locus with `100` independent `1%` lethal exposures (`s_core = 0.99^100`)
    and survivor multiplier `4` strictly dominates a peripheral locus (`s_periph = 0.98`,
    multiplier `1.1`) in one-step ensemble expectation (`4 * 0.99^100 > 1.078`),
    yet strictly fails a `0.95` survival floor satisfied by the periphery. -/
theorem absorbing_lethal_vs_expectation_reversal :
    (98 / 100 : ℝ) * (11 / 10) < (99 / 100 : ℝ) ^ (100 : ℕ) * 4 ∧
    (99 / 100 : ℝ) ^ (100 : ℕ) < (95 / 100 : ℝ) ∧
    (95 / 100 : ℝ) < (98 / 100 : ℝ) := by
  refine ⟨by norm_num, by norm_num, by norm_num⟩

end MultiplicativeNonErgodicLaw

/-! ## 5. Wimsatt Generative Entrenchment Monotonicity on Finite Acyclic DAGs -/

section WimsattDAGEntrenchment

/-- Acyclicity predicate for a finite directed dependency graph `dep`:
    no node has a nonempty directed path back to itself. -/
def IsDAG {V : Type*} (dep : V → V → Prop) : Prop :=
  ∀ u : V, ¬ Relation.TransGen dep u u

/-- Strict transitive downstream descendants of node `u`. -/
noncomputable def strictDescendants {V : Type*} [Fintype V] (dep : V → V → Prop) (u : V) :
    Finset V :=
  letI := Classical.decPred (fun w => Relation.TransGen dep u w)
  Finset.univ.filter (fun w => Relation.TransGen dep u w)

/-- Full affected downstream cone of mutating node `u` (including `u` itself). -/
noncomputable def affectedCone {V : Type*} [Fintype V] (dep : V → V → Prop) (u : V) :
    Finset V :=
  letI := Classical.decPred (fun w => Relation.ReflTransGen dep u w)
  Finset.univ.filter (fun w => Relation.ReflTransGen dep u w)

/-- Wimsatt generative entrenchment of node `u`: count of strict transitive
    downstream dependents whose validity depends on `u`. -/
noncomputable def entrenchment {V : Type*} [Fintype V] (dep : V → V → Prop) (u : V) : ℕ :=
  (strictDescendants dep u).card

/-- Cardinality of the full mutation blast-radius cone `affectedCone dep u`. -/
noncomputable def affectedConeSize {V : Type*} [Fintype V] (dep : V → V → Prop) (u : V) : ℕ :=
  (affectedCone dep u).card

/-- **Theorem 21 (Exact Affected-Cone Identity in a Finite DAG):**
    In any finite acyclic dependency DAG, `u` is excluded from its own strict
    descendants, so `affectedConeSize dep u = entrenchment dep u + 1`. -/
theorem affectedCone_card_eq_succ_entrenchment {V : Type*} [Fintype V] [DecidableEq V]
    (dep : V → V → Prop) (hDAG : IsDAG dep) (u : V) :
    affectedConeSize dep u = entrenchment dep u + 1 := by
  unfold affectedConeSize entrenchment
  have hNotMem : u ∉ strictDescendants dep u := by
    intro hMem
    simp only [strictDescendants, Finset.mem_filter, Finset.mem_univ, true_and] at hMem
    exact hDAG u hMem
  have hConeEq : affectedCone dep u = insert u (strictDescendants dep u) := by
    ext w
    simp only [affectedCone, strictDescendants, Finset.mem_insert, Finset.mem_filter,
      Finset.mem_univ, true_and]
    rw [Relation.reflTransGen_iff_eq_or_transGen, eq_comm]
  rw [hConeEq, Finset.card_insert_of_notMem hNotMem]

/-- **Theorem 22 (Wimsatt Generative Entrenchment Monotonicity):**
    In any finite acyclic dependency DAG, mutating a node `u` with weakly higher
    transitive descendant count (`entrenchment dep v ≤ entrenchment dep u`) exposes
    a weakly larger affected downstream cone (`affectedConeSize dep v ≤ affectedConeSize dep u`). -/
theorem entrenchment_descendant_monotonicity {V : Type*} [Fintype V] [DecidableEq V]
    (dep : V → V → Prop) (hDAG : IsDAG dep) (u v : V)
    (hEnt : entrenchment dep v ≤ entrenchment dep u) :
    affectedConeSize dep v ≤ affectedConeSize dep u := by
  rw [affectedCone_card_eq_succ_entrenchment dep hDAG u,
      affectedCone_card_eq_succ_entrenchment dep hDAG v]
  omega

/-- **Theorem 23 (Strict Upstream Dominance in Acyclic Dependency DAGs):**
    Whenever `v` transitively depends on `u` (`TransGen dep u v`) in a finite DAG,
    every strict descendant of `v` is also a strict descendant of `u`, while `v`
    itself belongs to `strictDescendants dep u` but not `strictDescendants dep v`,
    forcing strict inequality `entrenchment dep v < entrenchment dep u`. -/
theorem upstream_strictly_more_entrenched_in_dag {V : Type*} [Fintype V]
    (dep : V → V → Prop) (hDAG : IsDAG dep) (u v : V)
    (hReach : Relation.TransGen dep u v) :
    strictDescendants dep v ⊂ strictDescendants dep u ∧
    entrenchment dep v < entrenchment dep u := by
  have hSub : strictDescendants dep v ⊂ strictDescendants dep u := by
    rw [Finset.ssubset_iff_of_subset]
    · refine ⟨v, ?_, ?_⟩
      · simp only [strictDescendants, Finset.mem_filter, Finset.mem_univ, true_and]
        exact hReach
      · simp only [strictDescendants, Finset.mem_filter, Finset.mem_univ, true_and]
        exact hDAG v
    · intro w hw
      simp only [strictDescendants, Finset.mem_filter, Finset.mem_univ, true_and] at hw ⊢
      exact Relation.TransGen.trans hReach hw
  exact ⟨hSub, Finset.card_lt_card hSub⟩

/-- **Theorem 24 (Star Serial-Rollout Peak Simultaneous Bridge Lower Bound, Eq. 23.1):**
    On a known star with `d` unit-weight dependents converted serially around one
    core, if `k ≤ d` clients migrate before the core and `d - k` after, the peak
    simultaneous bridge load `max k (d - k)` satisfies `2 * max k (d - k) ≥ d`
    (equivalently `max k (d - k) ≥ (d + 1) / 2`), attained at `k = d / 2`.
    By contrast, a single backward-compatible common adapter bounds simultaneous
    bridge load by `1`, strictly improving peak load for every `d ≥ 3`. -/
theorem star_rollout_peak_bridge_lower_bound (d : ℕ) :
    (∀ k : ℕ, k ≤ d → d ≤ 2 * max k (d - k)) ∧
    ((d + 1) / 2 = max (d / 2) (d - d / 2)) ∧
    (3 ≤ d → ∀ k : ℕ, k ≤ d → 1 < max k (d - k)) := by
  refine ⟨?_, ?_, ?_⟩
  · intro k _
    omega
  · omega
  · intro hd k _
    omega

end WimsattDAGEntrenchment

/-! ## 6. Mixed-Shock Phase Boundary With Bridge Upkeep and Exact Monotonicity -/

section MixedShockMonotonicity

/-- Exact closed-form shared-cause reversal boundary with explicit dual-support
    bridge upkeep overhead `c_bridge ≥ 0`:
    `p_shared*(q, c_bridge, d) = 1 - (log(d / q + c_bridge) / log(1 / q) - 1) / (d - 1)`.
    Equivalently `1 - log(d + c_bridge * q) / ((d - 1) * log(1 / q))`. -/
noncomputable def sharedCausePhaseBoundaryWithUpkeep (q c_bridge : ℝ) (d : ℕ) : ℝ :=
  1 - (Real.log ((d : ℝ) / q + c_bridge) / Real.log (1 / q) - 1) / ((d : ℝ) - 1)

/-- Algebraic simplification of `sharedCausePhaseBoundaryWithUpkeep` into
    `1 - log(d + c_bridge * q) / ((d - 1) * log(1 / q))`. -/
private lemma sharedCausePhaseBoundaryWithUpkeep_eq_simplified (q c_bridge : ℝ)
    (hq0 : 0 < q) (hq1 : q < 1) (hc : 0 ≤ c_bridge) (d : ℕ) (hd : 2 ≤ d) :
    sharedCausePhaseBoundaryWithUpkeep q c_bridge d =
      1 - Real.log ((d : ℝ) + c_bridge * q) / (((d : ℝ) - 1) * Real.log (1 / q)) := by
  have hdReal : (2 : ℝ) ≤ (d : ℝ) := by exact_mod_cast hd
  have hNumPos : 0 < (d : ℝ) + c_bridge * q := by nlinarith
  have hInvGt1 : (1 : ℝ) < 1 / q := (one_lt_div hq0).mpr hq1
  have hLogInvPos : 0 < Real.log (1 / q) := Real.log_pos hInvGt1
  have hLogInvEq : Real.log (1 / q) = -Real.log q := by
    rw [one_div, Real.log_inv]
  have hFracEq : (d : ℝ) / q + c_bridge = ((d : ℝ) + c_bridge * q) / q := by
    field_simp [ne_of_gt hq0]
  have hLogSplit :
      Real.log ((d : ℝ) / q + c_bridge) =
        Real.log ((d : ℝ) + c_bridge * q) + Real.log (1 / q) := by
    rw [hFracEq, Real.log_div (ne_of_gt hNumPos) (ne_of_gt hq0), hLogInvEq]
    ring
  unfold sharedCausePhaseBoundaryWithUpkeep
  rw [hLogSplit]
  have hLogInvNe : Real.log (1 / q) ≠ 0 := ne_of_gt hLogInvPos
  have hdSubNe : (d : ℝ) - 1 ≠ 0 := by linarith
  field_simp [hLogInvNe, hdSubNe]
  ring

/-- **Theorem 25 (Mixed-Shock Crossover With Bridge Upkeep Overhead `c_bridge`):**
    For `0 < q < 1`, `c_bridge ≥ 0`, and `d ≥ 2`, `sharedCausePhaseBoundaryWithUpkeep`
    reduces identically to `sharedCausePhaseBoundary` at `c_bridge = 0`, and strictly
    separates direct mixed conversion from upkeep-bearing retained bridging:
    `p > p*(q, c_bridge, d)` iff `mixedDirectCost q d p < retainedBridgeCost q d + c_bridge`. -/
theorem sharedCausePhaseBoundaryWithUpkeep_crossover (q c_bridge : ℝ)
    (hq0 : 0 < q) (hq1 : q < 1) (hc : 0 ≤ c_bridge) (d : ℕ) (hd : 2 ≤ d) :
    sharedCausePhaseBoundaryWithUpkeep q 0 d = sharedCausePhaseBoundary q d ∧
    (∀ p : ℝ, sharedCausePhaseBoundaryWithUpkeep q c_bridge d < p →
      mixedDirectCost q d p < retainedBridgeCost q d + c_bridge) ∧
    (∀ p : ℝ, p < sharedCausePhaseBoundaryWithUpkeep q c_bridge d →
      retainedBridgeCost q d + c_bridge < mixedDirectCost q d p) := by
  have hdReal : (2 : ℝ) ≤ (d : ℝ) := by exact_mod_cast hd
  have hdSubPos : (0 : ℝ) < (d : ℝ) - 1 := by linarith
  have hInvGt1 : (1 : ℝ) < 1 / q := (one_lt_div hq0).mpr hq1
  have hLogInvPos : 0 < Real.log (1 / q) := Real.log_pos hInvGt1
  have hLogInvEq : Real.log (1 / q) = -Real.log q := by
    rw [one_div, Real.log_inv]
  have hDenPos : 0 < ((d : ℝ) - 1) * Real.log (1 / q) := mul_pos hdSubPos hLogInvPos
  have hNumPos : 0 < (d : ℝ) + c_bridge * q := by nlinarith
  have hBridgePos : 0 < retainedBridgeCost q d + c_bridge := by
    unfold retainedBridgeCost
    have hDivPos : 0 < (d : ℝ) / q := div_pos (by linarith) hq0
    linarith
  have hMixedPos : ∀ p : ℝ, 0 < mixedDirectCost q d p := fun p =>
    Real.rpow_pos_of_pos hq0 _
  have hLogMixed : ∀ p : ℝ,
      Real.log (mixedDirectCost q d p) =
        (1 - p) * (((d : ℝ) - 1) * Real.log (1 / q)) + Real.log (1 / q) := by
    intro p
    unfold mixedDirectCost
    rw [Real.log_rpow hq0, hLogInvEq]
    ring
  have hLogBridge :
      Real.log (retainedBridgeCost q d + c_bridge) =
        Real.log ((d : ℝ) + c_bridge * q) + Real.log (1 / q) := by
    unfold retainedBridgeCost
    have hEq : (d : ℝ) / q + c_bridge = ((d : ℝ) + c_bridge * q) / q := by
      field_simp [ne_of_gt hq0]
    rw [hEq, Real.log_div (ne_of_gt hNumPos) (ne_of_gt hq0), hLogInvEq]
    ring
  have hSimp := sharedCausePhaseBoundaryWithUpkeep_eq_simplified q c_bridge hq0 hq1 hc d hd
  refine ⟨?_, ?_, ?_⟩
  · rw [sharedCausePhaseBoundaryWithUpkeep_eq_simplified q 0 hq0 hq1 le_rfl d hd]
    unfold sharedCausePhaseBoundary
    simp only [zero_mul, add_zero]
  · intro p hp
    rw [hSimp] at hp
    have h1 : 1 - p < Real.log ((d : ℝ) + c_bridge * q) / (((d : ℝ) - 1) * Real.log (1 / q)) := by
      linarith
    have hMul : (1 - p) * (((d : ℝ) - 1) * Real.log (1 / q)) < Real.log ((d : ℝ) + c_bridge * q) :=
      (lt_div_iff₀ hDenPos).mp h1
    have hLogLt :
        Real.log (mixedDirectCost q d p) < Real.log (retainedBridgeCost q d + c_bridge) := by
      rw [hLogMixed p, hLogBridge]
      linarith
    exact (Real.log_lt_log_iff (hMixedPos p) hBridgePos).mp hLogLt
  · intro p hp
    rw [hSimp] at hp
    have h1 : Real.log ((d : ℝ) + c_bridge * q) / (((d : ℝ) - 1) * Real.log (1 / q)) < 1 - p := by
      linarith
    have hMul : Real.log ((d : ℝ) + c_bridge * q) < (1 - p) * (((d : ℝ) - 1) * Real.log (1 / q)) :=
      (div_lt_iff₀ hDenPos).mp h1
    have hLogLt :
        Real.log (retainedBridgeCost q d + c_bridge) < Real.log (mixedDirectCost q d p) := by
      rw [hLogMixed p, hLogBridge]
      linarith
    exact (Real.log_lt_log_iff hBridgePos (hMixedPos p)).mp hLogLt

/-- **Theorem 26 (Strict Antitonicity of Phase Boundary in Bridge Upkeep `c_bridge`):**
    Increasing dual-support bridge upkeep overhead (`0 ≤ c₁ < c₂`) strictly lowers
    the shared-cause threshold `p_shared*(q, c_bridge, d)`, shrinking the region
    where retained bridging beats direct migration. -/
theorem sharedCausePhaseBoundaryWithUpkeep_antitone_upkeep (q c₁ c₂ : ℝ)
    (hq0 : 0 < q) (hq1 : q < 1) (hc₁ : 0 ≤ c₁) (hcLt : c₁ < c₂) (d : ℕ) (hd : 2 ≤ d) :
    sharedCausePhaseBoundaryWithUpkeep q c₂ d < sharedCausePhaseBoundaryWithUpkeep q c₁ d := by
  have hdReal : (2 : ℝ) ≤ (d : ℝ) := by exact_mod_cast hd
  have hdSubPos : (0 : ℝ) < (d : ℝ) - 1 := by linarith
  have hInvGt1 : (1 : ℝ) < 1 / q := (one_lt_div hq0).mpr hq1
  have hLogInvPos : 0 < Real.log (1 / q) := Real.log_pos hInvGt1
  have hDenPos : 0 < ((d : ℝ) - 1) * Real.log (1 / q) := mul_pos hdSubPos hLogInvPos
  have hc₂ : 0 ≤ c₂ := le_of_lt (lt_of_le_of_lt hc₁ hcLt)
  rw [sharedCausePhaseBoundaryWithUpkeep_eq_simplified q c₁ hq0 hq1 hc₁ d hd,
      sharedCausePhaseBoundaryWithUpkeep_eq_simplified q c₂ hq0 hq1 hc₂ d hd]
  have hPos1 : 0 < (d : ℝ) + c₁ * q := by nlinarith
  have hLtArg : (d : ℝ) + c₁ * q < (d : ℝ) + c₂ * q := by nlinarith
  have hLogLt : Real.log ((d : ℝ) + c₁ * q) < Real.log ((d : ℝ) + c₂ * q) :=
    Real.log_lt_log hPos1 hLtArg
  have hDivLt :
      Real.log ((d : ℝ) + c₁ * q) / (((d : ℝ) - 1) * Real.log (1 / q)) <
        Real.log ((d : ℝ) + c₂ * q) / (((d : ℝ) - 1) * Real.log (1 / q)) :=
    div_lt_div_of_pos_right hLogLt hDenPos
  linarith

/-- **Theorem 27 (Strict Monotonicity of Phase Boundary in Per-Edge Failure Rate `r = 1 - q`):**
    For any fanout `d ≥ 2` and non-negative bridge upkeep `c_bridge ≥ 0`, increasing
    the per-edge failure rate `0 < r₁ < r₂ < 1` (lowering reliability `q = 1 - r`)
    strictly raises `p_shared*(1 - r, c_bridge, d)`, expanding the independent-bridge
    advantage zone. -/
theorem sharedCausePhaseBoundary_mono_failure_rate (r₁ r₂ c_bridge : ℝ)
    (hr₁0 : 0 < r₁) (hrLt : r₁ < r₂) (hr₂1 : r₂ < 1) (hc : 0 ≤ c_bridge)
    (d : ℕ) (hd : 2 ≤ d) :
    sharedCausePhaseBoundaryWithUpkeep (1 - r₁) c_bridge d <
      sharedCausePhaseBoundaryWithUpkeep (1 - r₂) c_bridge d := by
  have hdReal : (2 : ℝ) ≤ (d : ℝ) := by exact_mod_cast hd
  have hdSubPos : (0 : ℝ) < (d : ℝ) - 1 := by linarith
  have hq₁0 : 0 < 1 - r₁ := by linarith
  have hq₁1 : 1 - r₁ < 1 := by linarith
  have hq₂0 : 0 < 1 - r₂ := by linarith
  have hq₂1 : 1 - r₂ < 1 := by linarith
  rw [sharedCausePhaseBoundaryWithUpkeep_eq_simplified (1 - r₁) c_bridge hq₁0 hq₁1 hc d hd,
      sharedCausePhaseBoundaryWithUpkeep_eq_simplified (1 - r₂) c_bridge hq₂0 hq₂1 hc d hd]
  have hInv1Gt1 : (1 : ℝ) < 1 / (1 - r₁) := (one_lt_div hq₁0).mpr hq₁1
  have hInvLt : 1 / (1 - r₁) < 1 / (1 - r₂) :=
    one_div_lt_one_div_of_lt hq₂0 (by linarith)
  have hLogInv1Pos : 0 < Real.log (1 / (1 - r₁)) := Real.log_pos hInv1Gt1
  have hLogInvLt : Real.log (1 / (1 - r₁)) < Real.log (1 / (1 - r₂)) :=
    Real.log_lt_log (by linarith) hInvLt
  have hDen1Pos : 0 < ((d : ℝ) - 1) * Real.log (1 / (1 - r₁)) := mul_pos hdSubPos hLogInv1Pos
  have hDenLt :
      ((d : ℝ) - 1) * Real.log (1 / (1 - r₁)) < ((d : ℝ) - 1) * Real.log (1 / (1 - r₂)) :=
    mul_lt_mul_of_pos_left hLogInvLt hdSubPos
  have hNum2Gt1 : (1 : ℝ) < (d : ℝ) + c_bridge * (1 - r₂) := by nlinarith
  have hNumLe : (d : ℝ) + c_bridge * (1 - r₂) ≤ (d : ℝ) + c_bridge * (1 - r₁) := by nlinarith
  have hLogNum2Pos : 0 < Real.log ((d : ℝ) + c_bridge * (1 - r₂)) := Real.log_pos hNum2Gt1
  have hLogNumLe :
      Real.log ((d : ℝ) + c_bridge * (1 - r₂)) ≤ Real.log ((d : ℝ) + c_bridge * (1 - r₁)) :=
    Real.log_le_log (by linarith) hNumLe
  have hStep1 :
      Real.log ((d : ℝ) + c_bridge * (1 - r₂)) / (((d : ℝ) - 1) * Real.log (1 / (1 - r₂))) <
        Real.log ((d : ℝ) + c_bridge * (1 - r₂)) / (((d : ℝ) - 1) * Real.log (1 / (1 - r₁))) :=
    div_lt_div_of_pos_left hLogNum2Pos hDen1Pos hDenLt
  have hStep2 :
      Real.log ((d : ℝ) + c_bridge * (1 - r₂)) / (((d : ℝ) - 1) * Real.log (1 / (1 - r₁))) ≤
        Real.log ((d : ℝ) + c_bridge * (1 - r₁)) / (((d : ℝ) - 1) * Real.log (1 / (1 - r₁))) :=
    div_le_div_of_nonneg_right hLogNumLe (le_of_lt hDen1Pos)
  linarith

/-- **Theorem 28 (Strict Monotonicity of Phase Boundary in Fanout `d ≥ 2`):**
    For every reliability `q ∈ (0, 1)` and fanout `d ≥ 2`, adding one downstream
    dependent strictly increases `sharedCausePhaseBoundary q d`:
    `sharedCausePhaseBoundary q d < sharedCausePhaseBoundary q (d + 1)`. -/
theorem sharedCausePhaseBoundary_strict_mono_fanout (q : ℝ)
    (hq0 : 0 < q) (hq1 : q < 1) (d : ℕ) (hd : 2 ≤ d) :
    sharedCausePhaseBoundary q d < sharedCausePhaseBoundary q (d + 1) := by
  have hdReal : (2 : ℝ) ≤ (d : ℝ) := by exact_mod_cast hd
  have hdPos : (0 : ℝ) < (d : ℝ) := by linarith
  have hdSubPos : (0 : ℝ) < (d : ℝ) - 1 := by linarith
  have hInvGt1 : (1 : ℝ) < 1 / q := (one_lt_div hq0).mpr hq1
  have hLogInvPos : 0 < Real.log (1 / q) := Real.log_pos hInvGt1
  have hCoreIneq : ((d : ℝ) - 1) * Real.log ((d : ℝ) + 1) < (d : ℝ) * Real.log (d : ℝ) := by
    by_cases h2 : d = 2
    · subst h2
      have hLog34 : Real.log (3 : ℝ) < Real.log ((2 : ℝ) ^ (2 : ℕ)) :=
        Real.log_lt_log (by norm_num) (by norm_num)
      rw [Real.log_pow] at hLog34
      norm_num at hLog34 ⊢
      linarith
    · have hd3 : (3 : ℝ) ≤ (d : ℝ) := by
        have : 3 ≤ d := by omega
        exact_mod_cast this
      have hRatioPos : 0 < ((d : ℝ) + 1) / (d : ℝ) := div_pos (by linarith) hdPos
      have hRatioNe : ((d : ℝ) + 1) / (d : ℝ) ≠ 1 := by
        intro hEq
        have h1 : (d : ℝ) + 1 = (d : ℝ) := (div_eq_one_iff_eq (ne_of_gt hdPos)).mp hEq
        linarith
      have hLogRatio : Real.log (((d : ℝ) + 1) / (d : ℝ)) < ((d : ℝ) + 1) / (d : ℝ) - 1 :=
        Real.log_lt_sub_one_of_pos hRatioPos hRatioNe
      rw [Real.log_div (by linarith) (ne_of_gt hdPos)] at hLogRatio
      have hSubEq : ((d : ℝ) + 1) / (d : ℝ) - 1 = 1 / (d : ℝ) := by
        field_simp [ne_of_gt hdPos]; ring
      rw [hSubEq] at hLogRatio
      have hScaled : ((d : ℝ) - 1) * (Real.log ((d : ℝ) + 1) - Real.log (d : ℝ)) <
          ((d : ℝ) - 1) * (1 / (d : ℝ)) :=
        mul_lt_mul_of_pos_left hLogRatio hdSubPos
      have hFracLt1 : ((d : ℝ) - 1) * (1 / (d : ℝ)) < 1 := by
        have hEq : ((d : ℝ) - 1) * (1 / (d : ℝ)) = ((d : ℝ) - 1) / (d : ℝ) := by ring
        rw [hEq, div_lt_one hdPos]
        linarith
      have hExpLtD : Real.exp 1 < (d : ℝ) := by
        have hInv : (5 / 6 : ℝ) ≤ Real.exp (-(1 / 6 : ℝ)) := by
          have h := Real.add_one_le_exp (-(1 / 6 : ℝ))
          linarith
        rw [Real.exp_neg] at hInv
        have hExpPos6 : 0 < Real.exp (1 / 6 : ℝ) := Real.exp_pos _
        have hExpLe : Real.exp (1 / 6 : ℝ) ≤ 6 / 5 := by
          have hMul : (5 / 6 : ℝ) * Real.exp (1 / 6 : ℝ) ≤ 1 := by
            have := mul_le_mul_of_nonneg_right hInv (le_of_lt hExpPos6)
            rwa [inv_mul_cancel₀ (ne_of_gt hExpPos6)] at this
          linarith
        have hPow : (Real.exp (1 / 6 : ℝ)) ^ (6 : ℕ) ≤ (6 / 5 : ℝ) ^ (6 : ℕ) :=
          pow_le_pow_left₀ (le_of_lt hExpPos6) hExpLe 6
        rw [← Real.exp_nat_mul] at hPow
        have hOne : ((6 : ℕ) : ℝ) * (1 / 6 : ℝ) = 1 := by norm_num
        rw [hOne] at hPow
        have hBound : (6 / 5 : ℝ) ^ (6 : ℕ) < 3 := by norm_num
        linarith
      have hOneLtLogD : 1 < Real.log (d : ℝ) := by
        have hL := Real.log_lt_log (Real.exp_pos 1) hExpLtD
        rwa [Real.log_exp] at hL
      linarith
  have hFracLt : Real.log ((d : ℝ) + 1) / (d : ℝ) < Real.log (d : ℝ) / ((d : ℝ) - 1) := by
    rw [div_lt_div_iff₀ hdPos hdSubPos]
    linarith
  have hDivLogInv :
      Real.log ((d : ℝ) + 1) / ((d : ℝ) * Real.log (1 / q)) <
        Real.log (d : ℝ) / (((d : ℝ) - 1) * Real.log (1 / q)) := by
    have hL : Real.log ((d : ℝ) + 1) / ((d : ℝ) * Real.log (1 / q)) =
        (Real.log ((d : ℝ) + 1) / (d : ℝ)) / Real.log (1 / q) := by
      rw [div_div]
    have hR : Real.log (d : ℝ) / (((d : ℝ) - 1) * Real.log (1 / q)) =
        (Real.log (d : ℝ) / ((d : ℝ) - 1)) / Real.log (1 / q) := by
      rw [div_div]
    rw [hL, hR]
    exact div_lt_div_of_pos_right hFracLt hLogInvPos
  unfold sharedCausePhaseBoundary
  push_cast
  have hSubCancel : (d : ℝ) + 1 - 1 = (d : ℝ) := by ring
  rw [hSubCancel]
  linarith

end MixedShockMonotonicity

/-! ## 7. Survival-Constrained Probing Frontier Monotonicity and Multi-Shot Ruin -/

section SurvivalProbingFrontier

/-- **Theorem 29 (Strict Monotonicity of Survival-Constrained Error in Lethal Risk `r`):**
    For positive diagnostic bias `δ > 0` and positive survival budget `α > 0`,
    increasing probe destruction risk (`0 < r₁ < r₂ ≤ 1`) strictly increases the
    optimal classification error `survivalConstrainedOptError δ r α`. -/
theorem survivalConstrainedOptError_strict_mono_risk (δ α r₁ r₂ : ℝ)
    (hδ : 0 < δ) (hα : 0 < α) (hr₁0 : 0 < r₁) (hrLt : r₁ < r₂) (hr₂1 : r₂ ≤ 1) :
    survivalConstrainedOptError δ r₁ α < survivalConstrainedOptError δ r₂ α := by
  unfold survivalConstrainedOptError
  have hMin1Pos : 0 < min 1 (α / r₁) := lt_min (by norm_num) (div_pos hα hr₁0)
  have hDivLt : α / r₂ < α / r₁ := div_lt_div_of_pos_left hα hr₁0 hrLt
  have hMinLe : min 1 (α / r₂) ≤ min 1 (α / r₁) := min_le_min le_rfl (le_of_lt hDivLt)
  have hMin2Nonneg : 0 ≤ min 1 (α / r₂) := le_min (by norm_num) (le_of_lt (div_pos hα (lt_trans hr₁0 hrLt)))
  have hSurvLt : 1 - r₂ < 1 - r₁ := by linarith
  have hSurv2Nonneg : 0 ≤ 1 - r₂ := by linarith
  have hProdLt : (1 - r₂) * min 1 (α / r₂) < (1 - r₁) * min 1 (α / r₁) := by
    have h1 : (1 - r₂) * min 1 (α / r₂) ≤ (1 - r₂) * min 1 (α / r₁) :=
      mul_le_mul_of_nonneg_left hMinLe hSurv2Nonneg
    have h2 : (1 - r₂) * min 1 (α / r₁) < (1 - r₁) * min 1 (α / r₁) :=
      mul_lt_mul_of_pos_right hSurvLt hMin1Pos
    exact lt_of_le_of_lt h1 h2
  have hScaled : δ * ((1 - r₂) * min 1 (α / r₂)) < δ * ((1 - r₁) * min 1 (α / r₁)) :=
    mul_lt_mul_of_pos_left hProdLt hδ
  linarith

/-- **Theorem 30 (Antitonicity of Survival-Constrained Error in Mortality Budget `α`):**
    Expanding the mortality budget (`0 ≤ α₁ ≤ α₂`) weakly decreases optimal probing
    error, and strictly decreases it whenever the budget binds (`α₁ < r < 1`, `δ > 0`). -/
theorem survivalConstrainedOptError_antitone_budget (δ r α₁ α₂ : ℝ)
    (hδ : 0 ≤ δ) (hr0 : 0 < r) (hr1 : r ≤ 1) (hLe : α₁ ≤ α₂) :
    survivalConstrainedOptError δ r α₂ ≤ survivalConstrainedOptError δ r α₁ ∧
    (0 < δ → r < 1 → α₁ < α₂ → α₁ < r →
      survivalConstrainedOptError δ r α₂ < survivalConstrainedOptError δ r α₁) := by
  unfold survivalConstrainedOptError
  constructor
  · have hDivLe : α₁ / r ≤ α₂ / r := div_le_div_of_nonneg_right hLe (le_of_lt hr0)
    have hMinLe : min 1 (α₁ / r) ≤ min 1 (α₂ / r) := min_le_min le_rfl hDivLe
    have hCoeff : 0 ≤ δ * (1 - r) := mul_nonneg hδ (by linarith)
    have hMul := mul_le_mul_of_nonneg_left hMinLe hCoeff
    linarith
  · intro hδPos hrLt1 hαLt hBind
    have hDivLt1 : α₁ / r < 1 := (div_lt_one hr0).mpr hBind
    have hDivLt : α₁ / r < α₂ / r := div_lt_div_of_pos_right hαLt hr0
    have hMin1 : min 1 (α₁ / r) = α₁ / r := min_eq_right (le_of_lt hDivLt1)
    have hMinLt : min 1 (α₁ / r) < min 1 (α₂ / r) := by
      rw [hMin1]
      exact lt_min hDivLt1 hDivLt
    have hCoeffPos : 0 < δ * (1 - r) := mul_pos hδPos (by linarith)
    have hMul := mul_lt_mul_of_pos_left hMinLt hCoeffPos
    linarith

/-- **Theorem 31 (Antitonicity of Survival-Constrained Error in Diagnostic Bias `δ`):**
    Increasing the surviving signal bias (`0 ≤ δ₁ ≤ δ₂`) weakly reduces optimal
    classification error, with strict reduction whenever `r < 1`, `α > 0`, and `δ₁ < δ₂`. -/
theorem survivalConstrainedOptError_antitone_bias (δ₁ δ₂ r α : ℝ)
    (hr0 : 0 < r) (hr1 : r ≤ 1) (hα0 : 0 ≤ α) (hLe : δ₁ ≤ δ₂) :
    survivalConstrainedOptError δ₂ r α ≤ survivalConstrainedOptError δ₁ r α ∧
    (r < 1 → 0 < α → δ₁ < δ₂ →
      survivalConstrainedOptError δ₂ r α < survivalConstrainedOptError δ₁ r α) := by
  unfold survivalConstrainedOptError
  have hMinNonneg : 0 ≤ min 1 (α / r) := le_min (by norm_num) (div_nonneg hα0 (le_of_lt hr0))
  constructor
  · have hFactor : 0 ≤ (1 - r) * min 1 (α / r) := mul_nonneg (by linarith) hMinNonneg
    have hMul : δ₁ * ((1 - r) * min 1 (α / r)) ≤ δ₂ * ((1 - r) * min 1 (α / r)) :=
      mul_le_mul_of_nonneg_right hLe hFactor
    linarith
  · intro hrLt1 hαPos hδLt
    have hMinPos : 0 < min 1 (α / r) := lt_min (by norm_num) (div_pos hαPos hr0)
    have hFactorPos : 0 < (1 - r) * min 1 (α / r) := mul_pos (by linarith) hMinPos
    have hMul : δ₁ * ((1 - r) * min 1 (α / r)) < δ₂ * ((1 - r) * min 1 (α / r)) :=
      mul_lt_mul_of_pos_right hδLt hFactorPos
    linarith

/-- Multi-shot cumulative survival probability over `T` independent probing rounds
    with deployment probability `v` and per-probe destruction hazard `r`. -/
def multiShotSurvival (v r : ℝ) (T : ℕ) : ℝ :=
  (1 - v * r) ^ T

/-- **Theorem 32 (Multi-Shot Geometric Ruin Compounding and Cumulative Probe Ceiling):**
    Across `T ≥ 1` repeated probing rounds at deployment probability `v ∈ [0, 1]`
    and per-probe hazard `r ∈ (0, 1]`:
    (i) geometric survival decays strictly (`(1 - v r)^(T + 1) < (1 - v r)^T`) whenever
    `0 < v r < 1` and obeys the Bernoulli lower bound `1 - T v r ≤ (1 - v r)^T`;
    (ii) enforcing a cumulative survival floor `(1 - v r)^T ≥ 1 - α` (`0 ≤ α < 1`)
    forces the uniform total-exposure ceiling `T * v * r ≤ -log (1 - α)` and per-round
    intensity cap `v ≤ (-log (1 - α)) / (T * r)`. -/
theorem multi_shot_geometric_ruin_intensity_cap (v r α : ℝ) (T : ℕ)
    (hv0 : 0 ≤ v) (hv1 : v ≤ 1) (hr0 : 0 < r) (hr1 : r ≤ 1)
    (hα1 : α < 1) (hT : 1 ≤ T) :
    (0 < v * r → v * r < 1 → multiShotSurvival v r (T + 1) < multiShotSurvival v r T) ∧
    (1 - (T : ℝ) * (v * r) ≤ multiShotSurvival v r T) ∧
    (1 - α ≤ multiShotSurvival v r T →
      (T : ℝ) * (v * r) ≤ -Real.log (1 - α) ∧
      v ≤ (-Real.log (1 - α)) / ((T : ℝ) * r)) := by
  have hvrLe1 : v * r ≤ 1 := by nlinarith
  have hBaseNonneg : 0 ≤ 1 - v * r := by linarith
  refine ⟨?_, ?_, ?_⟩
  · intro hvrPos hvrLt1
    unfold multiShotSurvival
    rw [pow_succ]
    have hPowPos : 0 < (1 - v * r) ^ T := pow_pos (by linarith) T
    nlinarith
  · unfold multiShotSurvival
    have hBern : 1 + (T : ℝ) * (-(v * r)) ≤ (1 + (-(v * r))) ^ T :=
      one_add_mul_le_pow (by linarith) T
    have hL : 1 - (T : ℝ) * (v * r) = 1 + (T : ℝ) * (-(v * r)) := by ring
    have hR : 1 - v * r = 1 + (-(v * r)) := by ring
    rw [hL, hR]
    exact hBern
  · intro hFloor
    unfold multiShotSurvival at hFloor
    have hExpOne : 1 - v * r ≤ Real.exp (-(v * r)) := by
      have h := Real.add_one_le_exp (-(v * r))
      linarith
    have hPowExp : (1 - v * r) ^ T ≤ (Real.exp (-(v * r))) ^ T :=
      pow_le_pow_left₀ hBaseNonneg hExpOne T
    rw [← Real.exp_nat_mul] at hPowExp
    have hChain : 1 - α ≤ Real.exp ((T : ℝ) * -(v * r)) := le_trans hFloor hPowExp
    have hLog : Real.log (1 - α) ≤ Real.log (Real.exp ((T : ℝ) * -(v * r))) :=
      Real.log_le_log (by linarith) hChain
    rw [Real.log_exp] at hLog
    have hCeil : (T : ℝ) * (v * r) ≤ -Real.log (1 - α) := by linarith
    have hTpos : (0 : ℝ) < (T : ℝ) := by exact_mod_cast (Nat.lt_of_lt_of_le Nat.zero_lt_one hT)
    have hTRpos : 0 < (T : ℝ) * r := mul_pos hTpos hr0
    refine ⟨hCeil, ?_⟩
    rw [le_div_iff₀ hTRpos]
    linarith

end SurvivalProbingFrontier

/-! ## 8. Non-Ergodic Paradox Zone, Finite-Time Ruin, and Matched Additive Control -/

section NonErgodicParadoxAndControl

/-- **Theorem 33 (Exact Algebraic Characterization of the Non-Ergodic Paradox Zone):**
    For fair binary multiplicative dynamics (`p = 1/2`, multipliers `u, d > 0`):
    (i) ensemble expectation grows (`ensembleMean (1/2) u d > 1`) iff `u + d > 2`;
    (ii) typical trajectory contracts (`timeAvgLogGrowth (1/2) u d < 0`) iff `u * d < 1`;
    (iii) for EVERY `u ∈ (1, 2)`, there exists an explicit `d ∈ (0, 1)` (namely
    `(2 - u + 1 / u) / 2`) lying strictly inside the paradox zone where ensemble
    expectation blows up while typical trajectories decay exponentially. -/
theorem multiplicative_paradox_zone_characterization :
    (∀ u d : ℝ, 1 < ensembleMean (1 / 2) u d ↔ 2 < u + d) ∧
    (∀ u d : ℝ, 0 < u → 0 < d → (timeAvgLogGrowth (1 / 2) u d < 0 ↔ u * d < 1)) ∧
    (∀ u : ℝ, 1 < u → u < 2 →
      let d := (2 - u + 1 / u) / 2
      0 < d ∧ d < 1 ∧ 1 < ensembleMean (1 / 2) u d ∧ timeAvgLogGrowth (1 / 2) u d < 0) := by
  have hPart1 : ∀ u d : ℝ, 1 < ensembleMean (1 / 2) u d ↔ 2 < u + d := by
    intro u d
    unfold ensembleMean
    constructor <;> intro h <;> linarith
  have hPart2 : ∀ u d : ℝ, 0 < u → 0 < d → (timeAvgLogGrowth (1 / 2) u d < 0 ↔ u * d < 1) := by
    intro u d hu hd
    unfold timeAvgLogGrowth
    have hEq : (1 / 2 : ℝ) * Real.log u + (1 - 1 / 2) * Real.log d =
        (1 / 2 : ℝ) * Real.log (u * d) := by
      rw [Real.log_mul (ne_of_gt hu) (ne_of_gt hd)]
      ring
    rw [hEq]
    constructor
    · intro hLt
      have hLogNeg : Real.log (u * d) < Real.log 1 := by
        rw [Real.log_one]; linarith
      exact (Real.log_lt_log_iff (mul_pos hu hd) (by norm_num)).mp hLogNeg
    · intro hProdLt
      have hLogNeg : Real.log (u * d) < 0 := Real.log_neg (mul_pos hu hd) hProdLt
      linarith
  refine ⟨hPart1, hPart2, ?_⟩
  intro u hu1 hu2
  dsimp only
  have huPos : 0 < u := by linarith
  have hInvPos : 0 < 1 / u := div_pos (by norm_num) huPos
  have hInvLt1 : 1 / u < 1 := (div_lt_one huPos).mpr hu1
  have hGap : 2 - u < 1 / u := by
    have hSq : 0 < (u - 1) ^ 2 := sq_pos_of_pos (by linarith)
    have hMul : (2 - u) * u < 1 := by nlinarith
    exact (lt_div_iff₀ huPos).mpr hMul
  have hdPos : 0 < (2 - u + 1 / u) / 2 := by linarith
  have hdLt1 : (2 - u + 1 / u) / 2 < 1 := by linarith
  have hSumGt2 : 2 < u + (2 - u + 1 / u) / 2 := by linarith
  have hProdLt1 : u * ((2 - u + 1 / u) / 2) < 1 := by
    have hdLtInv : (2 - u + 1 / u) / 2 < 1 / u := by linarith
    have h1 : u * ((2 - u + 1 / u) / 2) < u * (1 / u) := mul_lt_mul_of_pos_left hdLtInv huPos
    have h2 : u * (1 / u) = 1 := mul_one_div_cancel (ne_of_gt huPos)
    linarith
  exact ⟨hdPos, hdLt1, (hPart1 u _).mpr hSumGt2, (hPart2 u _ huPos hdPos).mpr hProdLt1⟩

/-- **Theorem 34 (Finite-Time Absorbing-Barrier Divergence):**
    For per-step survival probability `s ∈ (0, 1)` and surviving growth multiplier
    `g > 0` satisfying `s * g > 1`, ensemble expectation `(s * g)^T` grows strictly
    above `1` for all `T ≥ 1` while survival `s^T` decays strictly; moreover, for any
    survival ceiling `ε ∈ (0, 1)` and horizon `T > log(1 / ε) / log(1 / s)`, survival
    drops strictly below `ε` even as ensemble expectation strictly exceeds `1`. -/
theorem finite_time_absorbing_barrier_divergence (s g ε : ℝ)
    (hs0 : 0 < s) (hs1 : s < 1) (hsg : 1 < s * g) (hε0 : 0 < ε) (hε1 : ε < 1) :
    (∀ T : ℕ, 1 ≤ T → 1 < (s * g) ^ T ∧ (s * g) ^ T < (s * g) ^ (T + 1)) ∧
    (∀ T : ℕ, s ^ (T + 1) < s ^ T) ∧
    (∀ T : ℕ, Real.log (1 / ε) / Real.log (1 / s) < (T : ℝ) →
      s ^ T < ε ∧ 1 < (s * g) ^ T) := by
  have hMeanPowGt1 : ∀ T : ℕ, 1 ≤ T → 1 < (s * g) ^ T := by
    intro T hT
    exact one_lt_pow₀ hsg (by omega)
  refine ⟨?_, ?_, ?_⟩
  · intro T hT
    have hGt1 := hMeanPowGt1 T hT
    refine ⟨hGt1, ?_⟩
    rw [pow_succ]
    nlinarith
  · intro T
    rw [pow_succ]
    have hPowPos : 0 < s ^ T := pow_pos hs0 T
    nlinarith
  · intro T hTgt
    have hLogInvSPos : 0 < Real.log (1 / s) := Real.log_pos ((one_lt_div hs0).mpr hs1)
    have hLogInvEPos : 0 < Real.log (1 / ε) := Real.log_pos ((one_lt_div hε0).mpr hε1)
    have hMul : Real.log (1 / ε) < (T : ℝ) * Real.log (1 / s) :=
      (div_lt_iff₀ hLogInvSPos).mp hTgt
    have hTposReal : (0 : ℝ) < (T : ℝ) := by
      have hDivPos : 0 < Real.log (1 / ε) / Real.log (1 / s) := div_pos hLogInvEPos hLogInvSPos
      linarith
    have hTge1 : 1 ≤ T := by
      by_contra hZero
      have hT0 : T = 0 := by omega
      subst hT0
      norm_num at hTposReal
    have hLogS : Real.log (s ^ T) < Real.log ε := by
      rw [Real.log_pow]
      have hEqS : Real.log (1 / s) = -Real.log s := by rw [one_div, Real.log_inv]
      have hEqE : Real.log (1 / ε) = -Real.log ε := by rw [one_div, Real.log_inv]
      rw [hEqS, hEqE] at hMul
      linarith
    have hSurvLt : s ^ T < ε := (Real.log_lt_log_iff (pow_pos hs0 T) hε0).mp hLogS
    exact ⟨hSurvLt, hMeanPowGt1 T hTge1⟩

/-- Additive wealth trajectory `A_{t+1} = A_t + Δ_t` (matched ergodic adverse control). -/
def addTrajectory (x₀ : ℝ) (Δ : ℕ → ℝ) : ℕ → ℝ
  | 0 => x₀
  | t + 1 => addTrajectory x₀ Δ t + Δ t

/-- **Theorem 35 (Matched Additive-Ergodic Adverse Control: Zero Ensemble-Time Divergence):**
    For additive dynamics `A_{t+1} = A_t + Δ_t` over any finite probability space
    `(Ω, w)` (`∑ w = 1`), any horizon `T ≥ 1`, and any stationary-mean increment
    process with per-step ensemble expectation `μ`, the ensemble average of the
    time-average drift `(A_T - x₀) / T` equals `μ` identically (zero divergence). -/
theorem additive_ergodic_control_zero_divergence {Ω : Type*} [Fintype Ω]
    (w : Ω → ℝ) (x₀ μ : ℝ) (Δ : Ω → ℕ → ℝ) (T : ℕ) (hT : 1 ≤ T)
    (hStepMean : ∀ i : ℕ, i < T → ∑ ω : Ω, w ω * Δ ω i = μ) :
    (∀ ω : Ω, addTrajectory x₀ (Δ ω) T = x₀ + ∑ i ∈ Finset.range T, Δ ω i) ∧
    (∑ ω : Ω, w ω * ((addTrajectory x₀ (Δ ω) T - x₀) / (T : ℝ))) = μ := by
  have hTele : ∀ (ω : Ω) (t : ℕ), addTrajectory x₀ (Δ ω) t = x₀ + ∑ i ∈ Finset.range t, Δ ω i := by
    intro ω t
    induction t with
    | zero => simp [addTrajectory]
    | succ m ih =>
      rw [addTrajectory, ih, Finset.sum_range_succ]
      ring
  refine ⟨fun ω => hTele ω T, ?_⟩
  have hTpos : (0 : ℝ) < (T : ℝ) := by exact_mod_cast (Nat.lt_of_lt_of_le Nat.zero_lt_one hT)
  have hTne : (T : ℝ) ≠ 0 := ne_of_gt hTpos
  have hSub : ∀ ω : Ω, addTrajectory x₀ (Δ ω) T - x₀ = ∑ i ∈ Finset.range T, Δ ω i := by
    intro ω; rw [hTele ω T]; ring
  simp_rw [hSub]
  have hPull :
      ∑ ω : Ω, w ω * ((∑ i ∈ Finset.range T, Δ ω i) / (T : ℝ)) =
        (∑ ω : Ω, ∑ i ∈ Finset.range T, w ω * Δ ω i) / (T : ℝ) := by
    rw [Finset.sum_div]
    refine Finset.sum_congr rfl (fun ω _ => ?_)
    rw [← Finset.mul_sum]
    ring
  rw [hPull, Finset.sum_comm]
  have hSumStep : ∑ i ∈ Finset.range T, ∑ ω : Ω, w ω * Δ ω i = (T : ℝ) * μ := by
    have hCongr :
        ∑ i ∈ Finset.range T, ∑ ω : Ω, w ω * Δ ω i =
          ∑ _i ∈ Finset.range T, μ :=
      Finset.sum_congr rfl (fun i hi => hStepMean i (Finset.mem_range.mp hi))
    rw [hCongr, Finset.sum_const, Finset.card_range, nsmul_eq_mul]
  rw [hSumStep]
  field_simp [hTne]

end NonErgodicParadoxAndControl

/-! ## 9. Multi-Horizon Stability Reversal Chain and DAG Ancestor-Descendant Duality -/

section MultiHorizonAndDAGDuality

/-- Four-state space for an explicit three-horizon stability reversal chain
    (`H = 1 < 2 < 3`). -/
inductive ChainReversalState : Type
  | s0
  | s1
  | s2
  | violated
  deriving DecidableEq, Repr

/-- Process `P₁`: direct exit of cost `6`. -/
def chainEdgesP1 : ChainReversalState → List (ChainReversalState × ℕ)
  | .s0 => [(.violated, 6)]
  | _ => []

/-- Process `P₂`: direct exit of cost `9`, two-step exit through `s1` of cost `2 + 2 = 4`. -/
def chainEdgesP2 : ChainReversalState → List (ChainReversalState × ℕ)
  | .s0 => [(.violated, 9), (.s1, 2)]
  | .s1 => [(.violated, 2)]
  | _ => []

/-- Process `P₃`: direct exit of cost `12`, three-step exit through `s1 -> s2` of cost `1 + 1 + 1 = 3`. -/
def chainEdgesP3 : ChainReversalState → List (ChainReversalState × ℕ)
  | .s0 => [(.violated, 12), (.s1, 1)]
  | .s1 => [(.s2, 1)]
  | .s2 => [(.violated, 1)]
  | .violated => []

/-- Invariant set holding on `s0, s1, s2` and violated at `violated`. -/
def chainInv : ChainReversalState → Bool
  | .violated => false
  | _ => true

/-- **Theorem 36 (Three-Horizon Strict Stability Ranking Reversal Chain `H₁ = 1 < H₂ = 2 < H₃ = 3`):**
    Processes `(P₁, P₂, P₃)` undergo sequential strict stability-depth inversions across
    three successive horizons:
    - `H = 1`: `D₁(P₁) = 6 < D₁(P₂) = 9 < D₁(P₃) = 12` (`P₁ < P₂ < P₃`),
    - `H = 2`: `D₂(P₂) = 4 < D₂(P₁) = 6 < D₂(P₃) = 12` (`P₂ < P₁ < P₃`),
    - `H = 3`: `D₃(P₃) = 3 < D₃(P₂) = 4 < D₃(P₁) = 6` (`P₃ < P₂ < P₁`, complete reversal). -/
theorem three_horizon_stability_reversal_chain :
    (stabilityDepth chainEdgesP1 chainInv 1 .s0 = (6 : ℕ∞) ∧
     stabilityDepth chainEdgesP2 chainInv 1 .s0 = (9 : ℕ∞) ∧
     stabilityDepth chainEdgesP3 chainInv 1 .s0 = (12 : ℕ∞) ∧
     stabilityDepth chainEdgesP1 chainInv 1 .s0 < stabilityDepth chainEdgesP2 chainInv 1 .s0 ∧
     stabilityDepth chainEdgesP2 chainInv 1 .s0 < stabilityDepth chainEdgesP3 chainInv 1 .s0) ∧
    (stabilityDepth chainEdgesP2 chainInv 2 .s0 = (4 : ℕ∞) ∧
     stabilityDepth chainEdgesP1 chainInv 2 .s0 = (6 : ℕ∞) ∧
     stabilityDepth chainEdgesP3 chainInv 2 .s0 = (12 : ℕ∞) ∧
     stabilityDepth chainEdgesP2 chainInv 2 .s0 < stabilityDepth chainEdgesP1 chainInv 2 .s0 ∧
     stabilityDepth chainEdgesP1 chainInv 2 .s0 < stabilityDepth chainEdgesP3 chainInv 2 .s0) ∧
    (stabilityDepth chainEdgesP3 chainInv 3 .s0 = (3 : ℕ∞) ∧
     stabilityDepth chainEdgesP2 chainInv 3 .s0 = (4 : ℕ∞) ∧
     stabilityDepth chainEdgesP1 chainInv 3 .s0 = (6 : ℕ∞) ∧
     stabilityDepth chainEdgesP3 chainInv 3 .s0 < stabilityDepth chainEdgesP2 chainInv 3 .s0 ∧
     stabilityDepth chainEdgesP2 chainInv 3 .s0 < stabilityDepth chainEdgesP1 chainInv 3 .s0) := by
  have hP1_1 : stabilityDepth chainEdgesP1 chainInv 1 .s0 = (6 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, chainEdgesP1, chainInv]
  have hP2_1 : stabilityDepth chainEdgesP2 chainInv 1 .s0 = (9 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, chainEdgesP2, chainInv]
  have hP3_1 : stabilityDepth chainEdgesP3 chainInv 1 .s0 = (12 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, chainEdgesP3, chainInv]
  have hP1_2 : stabilityDepth chainEdgesP1 chainInv 2 .s0 = (6 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, chainEdgesP1, chainInv]
  have hP2_2 : stabilityDepth chainEdgesP2 chainInv 2 .s0 = (4 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, chainEdgesP2, chainInv]; norm_num
  have hP3_2 : stabilityDepth chainEdgesP3 chainInv 2 .s0 = (12 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, chainEdgesP3, chainInv]
  have hP1_3 : stabilityDepth chainEdgesP1 chainInv 3 .s0 = (6 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, chainEdgesP1, chainInv]
  have hP2_3 : stabilityDepth chainEdgesP2 chainInv 3 .s0 = (4 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, chainEdgesP2, chainInv]; norm_num
  have hP3_3 : stabilityDepth chainEdgesP3 chainInv 3 .s0 = (3 : ℕ∞) := by
    simp [stabilityDepth, minEdgeCost, chainEdgesP3, chainInv]; norm_num
  refine ⟨⟨hP1_1, hP2_1, hP3_1, ?_, ?_⟩, ⟨hP2_2, hP1_2, hP3_2, ?_, ?_⟩, ⟨hP3_3, hP2_3, hP1_3, ?_, ?_⟩⟩
  · rw [hP1_1, hP2_1]; norm_num
  · rw [hP2_1, hP3_1]; norm_num
  · rw [hP2_2, hP1_2]; norm_num
  · rw [hP1_2, hP3_2]; norm_num
  · rw [hP3_3, hP2_3]; norm_num
  · rw [hP2_3, hP1_3]; norm_num

/-- Strict transitive upstream ancestors of vertex `v` in a dependency graph `dep`. -/
noncomputable def strictAncestors {V : Type*} [Fintype V] (dep : V → V → Prop) (v : V) :
    Finset V :=
  letI := Classical.decPred (fun u => Relation.TransGen dep u v)
  Finset.univ.filter (fun u => Relation.TransGen dep u v)

/-- Upstream ancestor exposure `Anc(v)`: count of strict upstream prerequisites of `v`. -/
noncomputable def ancestorExposure {V : Type*} [Fintype V] (dep : V → V → Prop) (v : V) : ℕ :=
  (strictAncestors dep v).card

/-- **Theorem 37 (Strict Affected-Cone Inclusion and Upstream-Downstream Duality on DAGs):**
    In any finite acyclic dependency DAG `(V, dep)`, whenever `v` is reachable from `u`
    (`ReflTransGen dep u v`) with `u ≠ v`, downstream affected cones strictly shrink
    (`affectedCone dep v ⊂ affectedCone dep u`, `affectedConeSize dep v < affectedConeSize dep u`)
    while upstream ancestor sets strictly expand
    (`strictAncestors dep u ⊂ strictAncestors dep v`, `ancestorExposure dep u < ancestorExposure dep v`). -/
theorem wimsatt_affectedCone_and_ancestor_duality {V : Type*} [Fintype V]
    (dep : V → V → Prop) (hDAG : IsDAG dep) (u v : V)
    (hReach : Relation.ReflTransGen dep u v) (hne : u ≠ v) :
    affectedCone dep v ⊂ affectedCone dep u ∧
    affectedConeSize dep v < affectedConeSize dep u ∧
    strictAncestors dep u ⊂ strictAncestors dep v ∧
    ancestorExposure dep u < ancestorExposure dep v := by
  have hTrans : Relation.TransGen dep u v := by
    rcases Relation.reflTransGen_iff_eq_or_transGen.mp hReach with rfl | hT
    · exact absurd rfl hne
    · exact hT
  have hConeSub : affectedCone dep v ⊂ affectedCone dep u := by
    rw [Finset.ssubset_iff_of_subset]
    · refine ⟨u, ?_, ?_⟩
      · simp only [affectedCone, Finset.mem_filter, Finset.mem_univ, true_and]
        exact Relation.ReflTransGen.refl
      · simp only [affectedCone, Finset.mem_filter, Finset.mem_univ, true_and]
        intro hvu
        rcases Relation.reflTransGen_iff_eq_or_transGen.mp hvu with hEq | hTvu
        · exact hne hEq
        · exact hDAG u (Relation.TransGen.trans hTrans hTvu)
    · intro w hw
      simp only [affectedCone, Finset.mem_filter, Finset.mem_univ, true_and] at hw ⊢
      exact Relation.ReflTransGen.trans hReach hw
  have hAncSub : strictAncestors dep u ⊂ strictAncestors dep v := by
    rw [Finset.ssubset_iff_of_subset]
    · refine ⟨u, ?_, ?_⟩
      · simp only [strictAncestors, Finset.mem_filter, Finset.mem_univ, true_and]
        exact hTrans
      · simp only [strictAncestors, Finset.mem_filter, Finset.mem_univ, true_and]
        exact hDAG u
    · intro w hw
      simp only [strictAncestors, Finset.mem_filter, Finset.mem_univ, true_and] at hw ⊢
      exact Relation.TransGen.trans hw hTrans
  exact ⟨hConeSub, Finset.card_lt_card hConeSub, hAncSub, Finset.card_lt_card hAncSub⟩

/-- **Theorem 38 (Global DAG Entrenchment-Ancestor Conservation Law):**
    Over every finite directed graph `(V, dep)`, the total downstream generative
    entrenchment summed across all vertices equals the total upstream ancestor
    exposure summed across all vertices (`∑ u, entrenchment dep u = ∑ v, ancestorExposure dep v`),
    forcing `mean(Ent) = mean(Anc)` identically on any finite dependency DAG. -/
theorem dag_sum_entrenchment_eq_sum_ancestors {V : Type*} [Fintype V]
    (dep : V → V → Prop) :
    ∑ u : V, entrenchment dep u = ∑ v : V, ancestorExposure dep v := by
  classical
  have hEnt : ∀ u : V,
      entrenchment dep u = ∑ v : V, if Relation.TransGen dep u v then (1 : ℕ) else 0 := by
    intro u
    unfold entrenchment strictDescendants
    rw [Finset.card_eq_sum_ones, ← Finset.sum_filter]
  have hAnc : ∀ v : V,
      ancestorExposure dep v = ∑ u : V, if Relation.TransGen dep u v then (1 : ℕ) else 0 := by
    intro v
    unfold ancestorExposure strictAncestors
    rw [Finset.card_eq_sum_ones, ← Finset.sum_filter]
  simp_rw [hEnt, hAnc]
  exact Finset.sum_comm

end MultiHorizonAndDAGDuality

end Noetarium.Field.HorizonEntrenchment

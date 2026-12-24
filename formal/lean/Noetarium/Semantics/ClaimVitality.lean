import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Rat.Defs
import Mathlib.Data.Rat.Lemmas
import Mathlib.Tactic

/-!
# Noetarium.Semantics.ClaimVitality

Faithful (`F2`) formalization of backward predicate-transformer certification,
minimal failure-cut evaluation, and the heavy-tail Lindy abandonment boundary
for maintained claims (P05 & P06; ADR 0227):

1. **Exact Backward Predicate-Transformer Certification (`Vol V Thm 5.1`):**
   For an arbitrary state space `X` and an arbitrary pipeline `fs : List (UncertainStage X)`
   whose stages map each state `x ∈ dom` into a set of plausible next states `step x`,
   proves by induction on `fs` that backward weakest-precondition certification `wpChain fs`
   is **exact** (`wpChain fs x ↔ DirectSafe fs x`), and dominates any conservative
   over-approximating envelope `envChain` (`envChain_subset_wpChain`).
2. **Minimal-Cut Failure Absorption (`P05` Sequential Evaluation):**
   For any finite family of dependency cuts `Cuts : List (List ι)`, proves that
   adding a superset cut `D₁ ⊆ D₂` never changes whether a claim fails on some cut
   (`minimalCut_absorption`), justifying evaluating sequential e-processes strictly
   over inclusion-minimal cuts.
3. **Heavy-Tail Lindy Counterexample to Bounded-Loss Abandonment (`Prop 33`, Round 34 Fix):**
   Formalizes discrete nondecreasing bounded loss `L : Nat → Rat` (`0 ≤ L k ≤ 1`) and
   cumulative tail-gap marginal value `tailGapSum L T = ∑ k ∈ range T, (L T - L k)`:
   - Proves `tailGapSum` is monotonically nondecreasing in `T`;
   - Proves the exact bounded-gap ceiling (`∀ T, tailGapSum L T ≤ K` whenever tail gaps are
     uniformly summable);
   - Constructs the explicit bounded Pareto/Lindy loss `lindyLoss k = 1 - 1 / (k + 1)`
     (`0 ≤ lindyLoss k < 1` for all `k`), and proves **unbounded divergence**
     (`∀ M : Nat, ∃ T : Nat, (M : Rat) ≤ tailGapSum lindyLoss T`) via dyadic harmonic blocks!
     Hence boundedness of `L` alone does NOT force abandonment; an integrable tail gap
     (finite expected lifetime) is strictly required.
4. **Countable Version-Budget Safety, Minimal-Cut Risk, and Betting E-Processes (`P05` Phase III):**
   - Exact telescoping identity `∑_{j=0}^{N-1} 1/((j+1)(j+2)) = N/(N+1)` and strict budget ceiling
     `versionBudgetSum α N < α` for countably arriving claim versions;
   - Minimal-cut union-bound monotonicity `cutRisk_mono_of_subset`;
   - Predictable betting e-process nonnegativity (`bettingWealth_nonneg`) and one-step
     supermartingale contraction under composite null `H₀ : p ≤ p₀` (`bernoulliNextWealth_le_self`).
5. **Pareto-vs-Scalar Goodhart Separation (`P05` Phase III):**
   - Strict partial order (irreflexivity and transitivity) of multi-axis `ParetoDominates`;
   - Exact constructive witness (`linearScalarization_goodhart_breach`) proving that every
     positive linear scalarization `(w₁, w₂)` admits an adversarial proxy-inflating profile that
     strictly beats any safe baseline while violating the safety floor by arbitrary severity `δ > 0`.
6. **Decreasing-Hazard Lindy Survival vs. Memoryless Geometric Survival (`P05` Phase III):**
   - Proves that under any nonincreasing discrete hazard sequence `h`, conditional `k`-step
     survival `condSurv h t k` increases monotonically with age `t` and dominates memoryless
     geometric survival `(1 - h t₀)^k` (`decreasingHazard_lindy_mono_and_dominates_geometric`).
-/

open scoped BigOperators

namespace Noetarium.Semantics.ClaimVitality

/-! ## 1. Exact Backward Weakest-Precondition Certification (`Vol V Thm 5.1`) -/

section BackwardCertification

variable {X : Type*}

/-- One stage of an uncertain transformation pipeline on state space `X`:
    `dom` is the certified safe input set, and `step x` is the set of possible outputs from `x`. -/
structure UncertainStage (X : Type*) where
  dom : X → Prop
  step : X → X → Prop

/-- Direct forward multi-stage safety: every reachable trajectory from `x` stays inside
    every intermediate safe domain `f.dom`. -/
def DirectSafe : List (UncertainStage X) → X → Prop
  | [], _ => True
  | f :: fs, x => f.dom x ∧ ∀ y, f.step x y → DirectSafe fs y

/-- Backward weakest-precondition predicate transformer for a single stage. -/
def wp (f : UncertainStage X) (P : X → Prop) (x : X) : Prop :=
  f.dom x ∧ ∀ y, f.step x y → P y

/-- Right-associated (backward) chain composition of weakest preconditions. -/
def wpChain (fs : List (UncertainStage X)) (P : X → Prop) : X → Prop :=
  fs.foldr wp P

/-- **Exactness of Backward Certification (`Vol V Thm 5.1`):**
    For any pipeline `fs` of arbitrary length, `wpChain fs (fun _ => True) x` holds
    iff `DirectSafe fs x` holds. -/
theorem wpChain_iff_directSafe (fs : List (UncertainStage X)) (x : X) :
    wpChain fs (fun _ => True) x ↔ DirectSafe fs x := by
  induction fs generalizing x with
  | nil =>
    simp [wpChain, DirectSafe]
  | cons f rest ih =>
    simp only [wpChain, List.foldr_cons, wp, DirectSafe]
    constructor
    · rintro ⟨hd, hs⟩
      exact ⟨hd, fun y hy => (ih y).mp (hs y hy)⟩
    · rintro ⟨hd, hs⟩
      exact ⟨hd, fun y hy => (ih y).mpr (hs y hy)⟩

/-- Monotonicity of `wp` in its postcondition. -/
theorem wp_mono (f : UncertainStage X) {P Q : X → Prop} (hPQ : ∀ y, P y → Q y) {x : X}
    (hx : wp f P x) : wp f Q x :=
  ⟨hx.1, fun y hy => hPQ y (hx.2 y hy)⟩

/-- **Exact Dominance Over Conservative Over-Approximations:**
    If an approximate summary stage `g` shrinks safe domains (`g.dom x → f.dom x`) and
    widens reachable error balls (`f.step x y → g.step x y`), then every input certified
    by the conservative pipeline `gs` is certified by the exact backward pipeline `fs`. -/
theorem wpChain_dominates_conservative :
    ∀ (fs gs : List (UncertainStage X)),
      List.Forall₂ (fun f g => (∀ x, g.dom x → f.dom x) ∧ (∀ x y, f.step x y → g.step x y)) fs gs →
      ∀ (P : X → Prop) (x : X), wpChain gs P x → wpChain fs P x
  | [], [], List.Forall₂.nil, _, _, hx => hx
  | f :: fs, g :: gs, List.Forall₂.cons hfg hrest, P, x, ⟨hgDom, hgStep⟩ => by
      refine ⟨hfg.1 x hgDom, fun y hfxy => ?_⟩
      exact wpChain_dominates_conservative fs gs hrest P y (hgStep y (hfg.2 x y hfxy))

end BackwardCertification

/-! ## 2. Minimal-Cut Failure Absorption (`P05` Sequential Evaluation) -/

section MinimalCuts

variable {ι : Type*}

/-- A failure state `bad : ι → Prop` triggers cut `D` when every leaf in `D` fails. -/
def CutTriggered (bad : ι → Prop) (D : List ι) : Prop :=
  ∀ i ∈ D, bad i

/-- A claim fails on a family of cuts when at least one cut is triggered. -/
def FamilyTriggered (bad : ι → Prop) (cuts : List (List ι)) : Prop :=
  ∃ D ∈ cuts, CutTriggered bad D

/-- **Minimal-Cut Absorption:** if `D₁ ⊆ D₂` and `D₁` is already in `cuts`, adding the
    redundant superset cut `D₂` leaves `FamilyTriggered` logically unchanged. -/
theorem minimalCut_absorption (bad : ι → Prop) (cuts : List (List ι)) (D₁ D₂ : List ι)
    (hMem : D₁ ∈ cuts) (hSub : ∀ i ∈ D₁, i ∈ D₂) :
    FamilyTriggered bad (D₂ :: cuts) ↔ FamilyTriggered bad cuts := by
  constructor
  · rintro ⟨D, hD, hTrig⟩
    rcases List.mem_cons.mp hD with rfl | hOld
    · exact ⟨D₁, hMem, fun i hi => hTrig i (hSub i hi)⟩
    · exact ⟨D, hOld, hTrig⟩
  · rintro ⟨D, hD, hTrig⟩
    exact ⟨D, List.mem_cons_of_mem D₂ hD, hTrig⟩

end MinimalCuts

/-! ## 3. Heavy-Tail Lindy Counterexample to Bounded-Loss Abandonment (`Prop 33` Fix) -/

section LindyAbandonment

/-- Discrete cumulative tail-gap marginal value for a loss profile `L : Nat → Rat`:
    `tailGapSum L T = ∑ k ∈ range T, (L T - L k)` (exact Riemann counterpart of `∫₀ᵀ (L(T) - L(s)) ds`). -/
def tailGapSum (L : Nat → Rat) (T : Nat) : Rat :=
  ∑ k ∈ Finset.range T, (L T - L k)

/-- **Monotonicity of Marginal Value in Check Interval `T`:** for any nondecreasing loss `L`,
    `tailGapSum L T` is nondecreasing in `T`. -/
theorem tailGapSum_mono (L : Nat → Rat) (hMono : ∀ a b, a ≤ b → L a ≤ L b) (T : Nat) :
    tailGapSum L T ≤ tailGapSum L (T + 1) := by
  unfold tailGapSum
  rw [Finset.sum_range_succ]
  have hZero : L (T + 1) - L T ≥ 0 := sub_nonneg.mpr (hMono T (T + 1) (Nat.le_succ T))
  have hStep : (∑ k ∈ Finset.range T, (L T - L k)) ≤ ∑ k ∈ Finset.range T, (L (T + 1) - L k) := by
    refine Finset.sum_le_sum (fun k _ => ?_)
    have hLT : L T ≤ L (T + 1) := hMono T (T + 1) (Nat.le_succ T)
    linarith
  linarith

/-- **Integrable-Tail Ceiling:** if `L` is bounded above by `M` with partial tail-gap sums
    bounded by `K` (`∑ k ∈ range T, (M - L k) ≤ K`), then `tailGapSum L T ≤ K` for all `T`. -/
theorem tailGapSum_le_of_summable_gap (L : Nat → Rat) (M K : Rat)
    (hBound : ∀ k, L k ≤ M)
    (hGap : ∀ T, (∑ k ∈ Finset.range T, (M - L k)) ≤ K) (T : Nat) :
    tailGapSum L T ≤ K := by
  have h1 : tailGapSum L T ≤ ∑ k ∈ Finset.range T, (M - L k) := by
    unfold tailGapSum
    refine Finset.sum_le_sum (fun k _ => ?_)
    have := hBound T
    linarith
  exact le_trans h1 (hGap T)

/-- Explicit bounded Pareto / Lindy loss profile `L(k) = 1 - 1 / (k + 1)`. -/
def lindyLoss (k : Nat) : Rat :=
  1 - (1 : Rat) / ((k + 1 : Nat) : Rat)

/-- `lindyLoss` is strictly bounded in `[0, 1)` for every `k : Nat`. -/
theorem lindyLoss_bounded (k : Nat) : 0 ≤ lindyLoss k ∧ lindyLoss k < 1 := by
  unfold lindyLoss
  have hPos : (0 : Rat) < ((k + 1 : Nat) : Rat) := by positivity
  have hGe1 : (1 : Rat) ≤ ((k + 1 : Nat) : Rat) := by exact_mod_cast Nat.succ_le_succ (Nat.zero_le k)
  have hFracPos : (0 : Rat) < (1 : Rat) / ((k + 1 : Nat) : Rat) := div_pos zero_lt_one hPos
  have hFracLe1 : (1 : Rat) / ((k + 1 : Nat) : Rat) ≤ 1 := by
    rw [div_le_one hPos]
    exact hGe1
  exact ⟨by linarith, by linarith⟩

/-- Harmonic partial sum `H(n) = ∑ k ∈ range n, 1 / (k + 1)`. -/
def harmSum (n : Nat) : Rat :=
  ∑ k ∈ Finset.range n, (1 : Rat) / ((k + 1 : Nat) : Rat)

/-- Exact identity: `tailGapSum lindyLoss T = harmSum T - T / (T + 1)`. -/
theorem tailGapSum_lindyLoss_eq (T : Nat) :
    tailGapSum lindyLoss T = harmSum T - (T : Rat) / ((T + 1 : Nat) : Rat) := by
  unfold tailGapSum harmSum lindyLoss
  have hSimp :
      (∑ k ∈ Finset.range T, ((1 - (1 : Rat) / ((T + 1 : Nat) : Rat)) -
        (1 - (1 : Rat) / ((k + 1 : Nat) : Rat)))) =
      (∑ k ∈ Finset.range T, ((1 : Rat) / ((k + 1 : Nat) : Rat) -
        (1 : Rat) / ((T + 1 : Nat) : Rat))) := by
    refine Finset.sum_congr rfl (fun k _ => by ring)
  rw [hSimp, Finset.sum_sub_distrib, Finset.sum_const, Finset.card_range, nsmul_eq_mul]
  ring

/-- Each dyadic harmonic block `k ∈ [m, 2m)` contributes at least `1/2` to `harmSum`. -/
theorem harmSum_double_ge (m : Nat) (hm : 1 ≤ m) :
    harmSum m + (1 : Rat) / 2 ≤ harmSum (2 * m) := by
  have hSplit :
      harmSum (2 * m) = harmSum m +
        ∑ j ∈ Finset.range m, (1 : Rat) / (((m + j + 1 : Nat) : Rat)) := by
    unfold harmSum
    rw [show 2 * m = m + m by omega, Finset.sum_range_add]
  rw [hSplit]
  have hBlock : (1 : Rat) / 2 ≤ ∑ j ∈ Finset.range m, (1 : Rat) / (((m + j + 1 : Nat) : Rat)) := by
    have hTerm : ∀ j ∈ Finset.range m,
        (1 : Rat) / ((2 * m : Nat) : Rat) ≤ (1 : Rat) / (((m + j + 1 : Nat) : Rat)) := by
      intro j hj
      have hjLt : j < m := Finset.mem_range.mp hj
      have hLe : ((m + j + 1 : Nat) : Rat) ≤ ((2 * m : Nat) : Rat) := by
        exact_mod_cast (show m + j + 1 ≤ 2 * m by omega)
      have hPos : (0 : Rat) < ((m + j + 1 : Nat) : Rat) := by positivity
      exact one_div_le_one_div_of_le hPos hLe
    have hSum := Finset.sum_le_sum hTerm
    rw [Finset.sum_const, Finset.card_range, nsmul_eq_mul] at hSum
    have hmPos : (m : Rat) ≠ 0 := by
      have : (0 : Rat) < (m : Rat) := by exact_mod_cast Nat.lt_of_lt_of_le Nat.zero_lt_one hm
      exact ne_of_gt this
    have hHalf : (m : Rat) * ((1 : Rat) / ((2 * m : Nat) : Rat)) = (1 : Rat) / 2 := by
      push_cast
      field_simp [hmPos]
    linarith
  linarith

/-- Dyadic lower bound: `harmSum (2^r) ≥ 1 + r / 2` for every `r : Nat`. -/
theorem harmSum_pow_two_ge (r : Nat) :
    1 + (r : Rat) / 2 ≤ harmSum (2 ^ r) := by
  induction r with
  | zero =>
    simp [harmSum]
  | succ k ih =>
    have hPow : 2 ^ (k + 1) = 2 * 2 ^ k := by ring
    rw [hPow]
    have hGe1 : 1 ≤ 2 ^ k := Nat.one_le_two_pow
    have hStep := harmSum_double_ge (2 ^ k) hGe1
    push_cast
    linarith

/-- **Heavy-Tail Lindy Non-Abandonment Theorem (`Prop 33` Counterexample & Refinement):**
    Although `lindyLoss` is strictly bounded in `[0, 1)`, its cumulative marginal checking value
    `tailGapSum lindyLoss T` diverges without bound as `T → ∞`. Therefore bounded loss alone
    does NOT induce abandonment; an integrable tail gap is strictly necessary. -/
theorem lindyLoss_tailGapSum_unbounded (M : Nat) :
    ∃ T : Nat, (M : Rat) ≤ tailGapSum lindyLoss T := by
  refine ⟨2 ^ (2 * M), ?_⟩
  rw [tailGapSum_lindyLoss_eq]
  have hHarm := harmSum_pow_two_ge (2 * M)
  have hDenPos : (0 : Rat) < ((2 ^ (2 * M) + 1 : Nat) : Rat) := by positivity
  have hFracLt1 : ((2 ^ (2 * M) : Nat) : Rat) / ((2 ^ (2 * M) + 1 : Nat) : Rat) ≤ 1 := by
    rw [div_le_one hDenPos]
    exact_mod_cast Nat.le_succ (2 ^ (2 * M))
  push_cast at hHarm hFracLt1 ⊢
  linarith

end LindyAbandonment

/-! ## 4. Countable Version-Budget Convergence, Minimal-Cut Risk, and Betting E-Processes -/

section AnytimeAuditing

/-- Countable telescoping error-allocation weight `w(j) = 1 / ((j + 1) * (j + 2))`
    (indexing versions `1, 2, ..., N` as `j = 0, ..., N - 1`). -/
def telescopingWeight (j : Nat) : Rat :=
  (1 : Rat) / (((j + 1 : Nat) : Rat) * ((j + 2 : Nat) : Rat))

/-- Cumulative Type-I error budget allocated across the first `N` dynamically arriving
    claim versions under the telescoping schedule `α_j = α / ((j + 1) * (j + 2))`. -/
def versionBudgetSum (α : Rat) (N : Nat) : Rat :=
  ∑ j ∈ Finset.range N, α * telescopingWeight j

/-- **Exact Countable Telescoping Identity:**
    `∑ j ∈ range N, 1 / ((j + 1) * (j + 2)) = N / (N + 1)` for every `N : Nat`. -/
theorem telescopingWeight_sum_eq (N : Nat) :
    (∑ j ∈ Finset.range N, telescopingWeight j) = (N : Rat) / ((N + 1 : Nat) : Rat) := by
  induction N with
  | zero =>
    simp [telescopingWeight]
  | succ k ih =>
    rw [Finset.sum_range_succ, ih]
    unfold telescopingWeight
    have h1 : ((k + 1 : Nat) : Rat) ≠ 0 := by positivity
    have h2 : ((k + 2 : Nat) : Rat) ≠ 0 := by positivity
    push_cast at h1 h2 ⊢
    field_simp [h1, h2]
    ring

/-- **Countable Version-Budget Safety:** for every nominal Type-I ceiling `α > 0` and
    every finite horizon `N : Nat` of dynamically arriving versions or specifications,
    the total allocated error budget stays strictly below `α`. -/
theorem versionBudgetSum_lt_alpha (α : Rat) (hα : 0 < α) (N : Nat) :
    versionBudgetSum α N < α := by
  unfold versionBudgetSum
  rw [← Finset.mul_sum, telescopingWeight_sum_eq]
  have hDenPos : (0 : Rat) < ((N + 1 : Nat) : Rat) := by positivity
  have hFracLt : (N : Rat) / ((N + 1 : Nat) : Rat) < 1 := by
    rw [div_lt_one hDenPos]
    exact_mod_cast Nat.lt_succ_self N
  nlinarith

/-- Aggregate leaf-level Type-I risk budget summed over a finite cut `D`. -/
def cutRisk {ι : Type*} (α : ι → Rat) (D : Finset ι) : Rat :=
  ∑ i ∈ D, α i

/-- **Minimal-Cut Risk-Budget Monotonicity:** for nonnegative leaf risk allocations `α`,
    any superset cut `D₁ ⊆ D₂` incurs at least as much union-bound risk as `D₁`, proving
    that stripping redundant supersets to the inclusion-minimal antichain strictly tightens
    worst-case risk bounds. -/
theorem cutRisk_mono_of_subset {ι : Type*} [DecidableEq ι] (α : ι → Rat)
    (hNonneg : ∀ i, 0 ≤ α i) {D₁ D₂ : Finset ι} (hSub : D₁ ⊆ D₂) :
    cutRisk α D₁ ≤ cutRisk α D₂ := by
  unfold cutRisk
  exact Finset.sum_le_sum_of_subset_of_nonneg hSub (fun i _ _ => hNonneg i)

/-- Predictable betting e-process wealth product `E_T = ∏_{t < T} (1 + λ_t (X_t - p₀))`. -/
def bettingWealth (p₀ : Rat) (bets obs : Nat → Rat) (T : Nat) : Rat :=
  ∏ t ∈ Finset.range T, (1 + bets t * (obs t - p₀))

/-- **Nonnegativity of Predictable Betting E-Processes (Ville Prerequisite):**
    Whenever `p₀ > 0`, observations satisfy `0 ≤ X_t`, and predictable betting fractions obey
    the admissibility cap `0 ≤ λ_t` and `λ_t * p₀ ≤ 1`, the betting wealth `E_T` remains
    nonnegative at every horizon `T : Nat`. -/
theorem bettingWealth_nonneg (p₀ : Rat) (bets obs : Nat → Rat)
    (hObs : ∀ t, 0 ≤ obs t)
    (hBetNonneg : ∀ t, 0 ≤ bets t)
    (hBetCap : ∀ t, bets t * p₀ ≤ 1) (T : Nat) :
    0 ≤ bettingWealth p₀ bets obs T := by
  unfold bettingWealth
  refine Finset.prod_nonneg (fun t _ => ?_)
  have h1 : 0 ≤ bets t * obs t := mul_nonneg (hBetNonneg t) (hObs t)
  have h2 : bets t * p₀ ≤ 1 := hBetCap t
  linarith

/-- One-step expected betting wealth under a Bernoulli(`p`) audit step starting from wealth `E`. -/
def bernoulliNextWealth (E p₀ p lam : Rat) : Rat :=
  p * (E * (1 + lam * (1 - p₀))) + (1 - p) * (E * (1 + lam * (0 - p₀)))

/-- **One-Step Supermartingale Contraction Under Composite Null (`H₀: p ≤ p₀`):**
    For any nonnegative prior wealth `E ≥ 0`, nonnegative bet `λ ≥ 0`, and conditional failure
    probability `p ≤ p₀`, the expected next-step betting wealth never exceeds `E`. -/
theorem bernoulliNextWealth_le_self (E p₀ p lam : Rat)
    (hE : 0 ≤ E) (hLam : 0 ≤ lam) (hNull : p ≤ p₀) :
    bernoulliNextWealth E p₀ p lam ≤ E := by
  have hId : bernoulliNextWealth E p₀ p lam = E + E * lam * (p - p₀) := by
    unfold bernoulliNextWealth
    ring
  rw [hId]
  have hELam : 0 ≤ E * lam := mul_nonneg hE hLam
  have hDiff : p - p₀ ≤ 0 := sub_nonpos.mpr hNull
  have hProd : E * lam * (p - p₀) ≤ 0 := mul_nonpos_of_nonneg_of_nonpos hELam hDiff
  linarith

end AnytimeAuditing

/-! ## 5. Pareto-vs-Scalar Goodhart Separation -/

section ParetoGoodhart

/-- Strict Pareto dominance on `d`-axis rational evaluation profiles:
    `u` dominates `v` iff `u` is at least as good on every axis and strictly better on at least one. -/
def ParetoDominates {d : Nat} (u v : Fin d → Rat) : Prop :=
  (∀ i, v i ≤ u i) ∧ (∃ i, v i < u i)

/-- **Strict Partial Order of Pareto Vitality Profiles:**
    `ParetoDominates` is both irreflexive and transitive for every dimension `d : Nat`. -/
theorem paretoDominates_strictOrder {d : Nat} :
    (∀ u : Fin d → Rat, ¬ ParetoDominates u u) ∧
    (∀ u v w : Fin d → Rat, ParetoDominates u v → ParetoDominates v w → ParetoDominates u w) := by
  constructor
  · intro u h
    rcases h with ⟨_, i, hi⟩
    exact lt_irrefl (u i) hi
  · intro u v w huv hvw
    rcases huv with ⟨huv_le, i, hi⟩
    rcases hvw with ⟨hvw_le, _, _⟩
    refine ⟨fun j => le_trans (hvw_le j) (huv_le j), i, lt_of_le_of_lt (hvw_le i) hi⟩

/-- **Exact Pareto-vs-Scalar Goodhart Separation:**
    For every positive linear scalarization `(w₁, w₂) ∈ ℚ_{>0}²`, every safe baseline profile
    `(u₁, u₂)` meeting safety floor `τ ≤ u₂`, and every catastrophic breach severity `δ > 0`,
    there exists an adversarial Goodhart profile `(v₁, v₂)` that strictly beats `(u₁, u₂)` under
    the linear scalarization while violating the safety floor by `v₂ ≤ τ - δ` and failing to
    Pareto-dominate `(u₁, u₂)`. -/
theorem linearScalarization_goodhart_breach
    (w₁ w₂ u₁ u₂ τ δ : Rat)
    (hw₁ : 0 < w₁) (hw₂ : 0 < w₂) (hSafe : τ ≤ u₂) (hδ : 0 < δ) :
    ∃ v₁ v₂ : Rat,
      u₁ < v₁ ∧
      w₁ * u₁ + w₂ * u₂ < w₁ * v₁ + w₂ * v₂ ∧
      v₂ ≤ τ - δ ∧
      ¬ ParetoDominates ![v₁, v₂] ![u₁, u₂] := by
  refine ⟨u₁ + (w₂ * (u₂ - (τ - δ)) + 1) / w₁, τ - δ, ?_, ?_, le_refl _, ?_⟩
  · have hGapPos : 0 < u₂ - (τ - δ) := by linarith
    have hNumPos : 0 < w₂ * (u₂ - (τ - δ)) + 1 := by
      have : 0 < w₂ * (u₂ - (τ - δ)) := mul_pos hw₂ hGapPos
      linarith
    have hShiftPos : 0 < (w₂ * (u₂ - (τ - δ)) + 1) / w₁ := div_pos hNumPos hw₁
    linarith
  · have hw1_ne : w₁ ≠ 0 := ne_of_gt hw₁
    have hEq : w₁ * (u₁ + (w₂ * (u₂ - (τ - δ)) + 1) / w₁) + w₂ * (τ - δ) =
        w₁ * u₁ + w₂ * u₂ + 1 := by
      field_simp [hw1_ne]
      ring
    linarith
  · intro hDom
    have hAxis2 : (![u₁, u₂] : Fin 2 → Rat) 1 ≤ (![u₁ + (w₂ * (u₂ - (τ - δ)) + 1) / w₁, τ - δ] : Fin 2 → Rat) 1 :=
      hDom.1 1
    simp only [Matrix.cons_val_one, Matrix.cons_val_zero] at hAxis2
    linarith

end ParetoGoodhart

/-! ## 6. Decreasing-Hazard Lindy Conditional Survival vs. Memoryless Geometric Survival -/

section LindyHazard

/-- Discrete conditional `k`-step survival probability starting at age `t` under
    step-wise hazard sequence `h : Nat → Rat`: `R_h(t, k) = ∏_{j < k} (1 - h(t + j))`. -/
def condSurv (h : Nat → Rat) (t k : Nat) : Rat :=
  ∏ j ∈ Finset.range k, (1 - h (t + j))

/-- **Discrete Decreasing-Hazard Lindy Monotonicity and Geometric Dominance:**
    For any nonincreasing discrete hazard sequence `h : Nat → Rat` bounded in `[0, 1]`:
    (1) surviving to a greater age `t₁ ≤ t₂` monotonically increases conditional `k`-step survival
        `condSurv h t₁ k ≤ condSurv h t₂ k` (Lindy aging stability); and
    (2) conditional `k`-step survival at any age `t ≥ t₀` dominates memoryless geometric
        survival `(1 - h t₀) ^ k` calibrated to the earlier hazard `h(t₀)`. -/
theorem decreasingHazard_lindy_mono_and_dominates_geometric (h : Nat → Rat)
    (hRange : ∀ s, 0 ≤ h s ∧ h s ≤ 1)
    (hDec : ∀ a b, a ≤ b → h b ≤ h a) :
    (∀ t₁ t₂ k, t₁ ≤ t₂ → condSurv h t₁ k ≤ condSurv h t₂ k) ∧
    (∀ t₀ t k, t₀ ≤ t → (1 - h t₀) ^ k ≤ condSurv h t k) := by
  constructor
  · intro t₁ t₂ k ht
    induction k with
    | zero =>
      simp [condSurv]
    | succ m ih =>
      unfold condSurv at ih ⊢
      rw [Finset.prod_range_succ, Finset.prod_range_succ]
      have hTerm1Nonneg : 0 ≤ 1 - h (t₁ + m) := by
        have := (hRange (t₁ + m)).2
        linarith
      have hTermLe : 1 - h (t₁ + m) ≤ 1 - h (t₂ + m) := by
        have := hDec (t₁ + m) (t₂ + m) (Nat.add_le_add_right ht m)
        linarith
      have hProd2Nonneg : 0 ≤ ∏ j ∈ Finset.range m, (1 - h (t₂ + j)) :=
        Finset.prod_nonneg (fun j _ => by have := (hRange (t₂ + j)).2; linarith)
      exact mul_le_mul ih hTermLe hTerm1Nonneg hProd2Nonneg
  · intro t₀ t k ht
    induction k with
    | zero =>
      simp [condSurv]
    | succ m ih =>
      unfold condSurv at ih ⊢
      rw [pow_succ, Finset.prod_range_succ]
      have hBaseNonneg : 0 ≤ 1 - h t₀ := by
        have := (hRange t₀).2
        linarith
      have hTermLe : 1 - h t₀ ≤ 1 - h (t + m) := by
        have := hDec t₀ (t + m) (le_trans ht (Nat.le_add_right t m))
        linarith
      have hProdNonneg : 0 ≤ ∏ j ∈ Finset.range m, (1 - h (t + j)) :=
        Finset.prod_nonneg (fun j _ => by have := (hRange (t + j)).2; linarith)
      exact mul_le_mul ih hTermLe hBaseNonneg hProdNonneg

end LindyHazard

end Noetarium.Semantics.ClaimVitality

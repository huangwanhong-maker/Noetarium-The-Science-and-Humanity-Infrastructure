import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Finset.Card
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Fintype.Card
import Mathlib.Data.Rat.Defs
import Mathlib.Data.Rat.Lemmas
import Mathlib.Logic.Relation
import Mathlib.Tactic

/-!
# Noetarium.Semantics.MortalInvariants

Faithful (`F2`) formalization of Mortal Invariants and Survivable Failure in Evolving
Formal Systems (Wave 3 Paper P03; ADR 0232):

1. **Observation-Fiber Breach vs. Justification Survival Separation:**
   Characterizes exact observation-based monitoring (`exact_monitor_iff_fiber_constant`),
   proves impossibility under observation-blind breaches (`obs_blind_breach_no_monitor`),
   establishes bidirectional independence between latent invariant breaches and justification
   survival (`obs_blind_breach_witness`), and verifies soundness of the three-way fiber
   monitor with abstention (`three_way_fiber_monitor_sound`).

2. **Le Cam Common-Mode Redundancy Floor & Independent Decay:**
   Proves the universal finite-space Le Cam two-point testing bound (`le_cam_two_point_bound`),
   the common-mode redundancy floor for both joint all-replica failure and `k`-replica
   majority voting (`common_mode_redundancy_floor`, `common_mode_mixture_floor`), and the
   exact contrast with independent-failure exponential decay `p^k -> 0`
   (`independent_redundancy_decay`).

3. **Three-Way Witness Separation & Minimal-Obstruction Hitting:**
   Separates pointwise survival `P_u`, common named witness `W_u`, and authorized witness `A_u`
   via the strict inclusion chain (`authorized_implies_common`, `common_implies_pointwise`) and
   explicit finite countermodels refuting both converses (`pointwise_not_implies_common`,
   `common_not_implies_authorized`). Proves positive-support intersection equivalence
   (`common_witness_iff_intersection_support`) and the exact minimal-obstruction hitting
   theorem for witness-recovering test suites (`minimal_obstruction_hitting_iff_recovery`).

4. **Empty-Fiber Model-Misspecification Obstruction:**
   Proves that an external data stream outside a finite hypothesis family `H` collapses the
   consistent fiber to `∅`, destroys any fiber-supported posterior, and forces contradictions
   in every in-model selector (`empty_fiber_misspecification`), while demonstrating the
   vacuous-universal hazard and necessity of an explicit escape state
   (`vacuous_universal_hazard_and_escape`).

5. **Quarantined Blast-Radius Membrane Theorem:**
   Proves over arbitrary directed dependency graphs that a quarantine edge cut `Q` blocks
   propagation from source component `A` into protected component `B`
   (`quarantine_membrane_blocks_propagation`), enforces an exact finite blast-radius ceiling
   (`quarantine_blast_radius_bound`), and contracts propagation monotonically under larger
   cuts (`quarantine_monotone_blast_radius`).

6. **Exchangeable Common-Mode Redundancy Limits (de Finetti & Correlation Floors):**
   Proves exact total-variation contraction under shared common-mode shocks
   (`le_cam_common_mode_tv_ceiling`), the discrete de Finetti exchangeable glass ceiling
   and marginal saturation bound (`exchangeable_mixture_redundancy_ceiling`), and exact
   exchangeable correlation variance inflation vs. independent decay crossover
   (`exchangeable_variance_inflation_floor`).

7. **Multi-Step Active-Recovery POMDP & Escape-State Dominance:**
   Proves multi-step Bellman value monotonicity in budget and terminal reward
   (`bellman_recovery_monotone_in_budget`), global weak dominance and strict
   structural-rupture loss separation of Escape-enabled POMDPs over closed-world policies
   (`escape_state_dominates_closed_world_bellman`), and vacuous-universal immunization via
   guarded survival coupled with `classifyWithEscape`
   (`escape_state_vacuous_universal_immunization`).

8. **Directed DAG Quarantine Min-Cut, Cascade Composition & Non-Submodularity:**
   Proves weighted blast-radius and surviving-weight monotonicity under membrane addition
   (`weighted_blast_monotone_under_membrane_addition`), dual multi-membrane union-cut
   composition (`multi_membrane_union_cut_separation`), explicit `Fin 4` diamond-DAG
   refutation of submodularity (`quarantine_non_submodularity_diamond_witness`), and
   positive-support `AuthorizedWitness` closure under quarantine membranes
   (`authorized_witness_closure_under_quarantine`).
-/

open scoped BigOperators

namespace Noetarium.Semantics.MortalInvariants

/-! ## 1. Observation-Fiber Breach vs. Justification Survival Separation -/

section ObservationFiber

variable {S O C : Type*}

/-- An observation-based monitor `m : O → Prop` is exact for latent invariant `Inv : S → Prop`
    under observation map `obs : S → O` when `m (obs s)` agrees with `Inv s` on every state. -/
def ExactMonitor (obs : S → O) (Inv : S → Prop) (m : O → Prop) : Prop :=
  ∀ s, m (obs s) ↔ Inv s

/-- Latent invariant `Inv` is constant on every observation fiber of `obs`. -/
def FiberConstant (obs : S → O) (Inv : S → Prop) : Prop :=
  ∀ s₁ s₂, obs s₁ = obs s₂ → (Inv s₁ ↔ Inv s₂)

/-- An observation-blind breach consists of two indistinguishable states where the invariant
    holds in `s₁` and fails in `s₂`. -/
def ObsBlindBreach (obs : S → O) (Inv : S → Prop) (s₁ s₂ : S) : Prop :=
  obs s₁ = obs s₂ ∧ Inv s₁ ∧ ¬ Inv s₂

/-- Whether state `s` retains at least one valid justification witness under `certValid`. -/
def HasJustification (certValid : S → C → Prop) (s : S) : Prop :=
  ∃ c, certValid s c

/-- **Theorem 1 (Exact Finite-Horizon Diagnosis Criterion):**
    An exact observation-based monitor exists if and only if `Inv` is constant on every
    nonempty fiber of `obs`. -/
theorem exact_monitor_iff_fiber_constant (obs : S → O) (Inv : S → Prop) :
    (∃ m : O → Prop, ExactMonitor obs Inv m) ↔ FiberConstant obs Inv := by
  constructor
  · rintro ⟨m, hm⟩ s₁ s₂ hEq
    rw [← hm s₁, ← hm s₂, hEq]
  · intro hConst
    refine ⟨fun o => ∃ s', obs s' = o ∧ Inv s', fun s => ?_⟩
    constructor
    · rintro ⟨s', hEq, hInv⟩
      exact (hConst s' s hEq).mp hInv
    · intro hInv
      exact ⟨s, rfl, hInv⟩

/-- **Theorem 2 (Impossibility of Monitoring Under Observation-Blind Breach):**
    Any observation-blind breach pair `(s₁, s₂)` rules out every observation-based exact
    monitor for `Inv`. -/
theorem obs_blind_breach_no_monitor (obs : S → O) (Inv : S → Prop) (s₁ s₂ : S)
    (hBreach : ObsBlindBreach obs Inv s₁ s₂) :
    ¬ ∃ m : O → Prop, ExactMonitor obs Inv m := by
  rintro ⟨m, hm⟩
  have h1 : m (obs s₁) := (hm s₁).mpr hBreach.2.1
  have h2 : m (obs s₂) := hBreach.1 ▸ h1
  exact hBreach.2.2 ((hm s₂).mp h2)

/-- **Theorem 3 (Observation-Fiber Breach vs. Justification Survival Separation):**
    There exists a finite system `(S, O, C)` with observation map `obs`, latent invariant
    `Inv`, and justification relation `certValid` demonstrating exact bidirectional
    independence:
    (1) states `s₀, s₁` form an observation-blind breach (`obs s₀ = obs s₁`, `Inv s₀`,
        `¬ Inv s₁`) while a justification witness still survives at both `s₀` and `s₁`;
    (2) state `s₂` preserves the invariant (`Inv s₂`) while every justification witness
        collapses (`¬ HasJustification certValid s₂`). -/
theorem obs_blind_breach_witness :
    ∃ (obs : Fin 3 → Fin 2) (Inv : Fin 3 → Prop) (certValid : Fin 3 → Fin 2 → Prop)
      (s₀ s₁ s₂ : Fin 3),
      ObsBlindBreach obs Inv s₀ s₁ ∧
      (¬ ∃ m : Fin 2 → Prop, ExactMonitor obs Inv m) ∧
      (∃ c : Fin 2, certValid s₀ c ∧ certValid s₁ c) ∧
      HasJustification certValid s₁ ∧
      (Inv s₂ ∧ ¬ HasJustification certValid s₂) := by
  let obs : Fin 3 → Fin 2 := fun s => if s = 2 then 1 else 0
  let Inv : Fin 3 → Prop := fun s => s ≠ 1
  let certValid : Fin 3 → Fin 2 → Prop := fun s c =>
    (s = 0 ∧ (c = 0 ∨ c = 1)) ∨ (s = 1 ∧ c = 1)
  refine ⟨obs, Inv, certValid, 0, 1, 2, ?_, ?_, ?_, ?_, ?_⟩
  · refine ⟨by decide, by decide, by decide⟩
  · exact obs_blind_breach_no_monitor obs Inv 0 1 ⟨by decide, by decide, by decide⟩
  · exact ⟨1, Or.inl ⟨rfl, Or.inr rfl⟩, Or.inr ⟨rfl, rfl⟩⟩
  · exact ⟨1, Or.inr ⟨rfl, rfl⟩⟩
  · refine ⟨by decide, ?_⟩
    rintro ⟨c, hc⟩
    rcases hc with ⟨h20, _⟩ | ⟨h21, _⟩
    · exact absurd h20 (by decide)
    · exact absurd h21 (by decide)

/-- Sound four-way verdict returned by a fiber monitor with explicit abstention and
    empty-fiber escalation. -/
inductive FiberVerdict
  | clear
  | broken
  | unresolved
  | emptyFiber
  deriving DecidableEq, Repr

/-- Soundness specification of a fiber verdict relative to belief fiber `B` and invariant `Inv`. -/
def FiberVerdictSound (B : S → Prop) (Inv : S → Prop) : FiberVerdict → Prop
  | .clear => (∃ s, B s) ∧ ∀ s, B s → Inv s
  | .broken => (∃ s, B s) ∧ ∀ s, B s → ¬ Inv s
  | .unresolved => ∃ s₁ s₂, B s₁ ∧ B s₂ ∧ Inv s₁ ∧ ¬ Inv s₂
  | .emptyFiber => ∀ s, ¬ B s

/-- **Theorem 4 (Sound Three-Way Fiber Monitor & Binary-Error Obstruction):**
    Every belief fiber `B` admits a sound verdict in `{clear, broken, unresolved, emptyFiber}`,
    and whenever the fiber is mixed (`unresolved`), every deterministic Boolean decision
    `d : Bool` commits an error on some feasible state in `B`. -/
theorem three_way_fiber_monitor_sound (B : S → Prop) (Inv : S → Prop) :
    (∃ v : FiberVerdict, FiberVerdictSound B Inv v) ∧
    (FiberVerdictSound B Inv .unresolved →
      ∀ d : Bool, ∃ s, B s ∧ ((d = true ∧ ¬ Inv s) ∨ (d = false ∧ Inv s))) := by
  constructor
  · by_cases hNonempty : ∃ s, B s
    · by_cases hAll : ∀ s, B s → Inv s
      · exact ⟨.clear, hNonempty, hAll⟩
      · by_cases hNone : ∀ s, B s → ¬ Inv s
        · exact ⟨.broken, hNonempty, hNone⟩
        · push Not at hAll hNone
          rcases hAll with ⟨s₂, hBs₂, hNotInv⟩
          rcases hNone with ⟨s₁, hBs₁, hInv⟩
          exact ⟨.unresolved, s₁, s₂, hBs₁, hBs₂, hInv, hNotInv⟩
    · push Not at hNonempty
      exact ⟨.emptyFiber, hNonempty⟩
  · rintro ⟨s₁, s₂, hBs₁, hBs₂, hInv₁, hNotInv₂⟩ d
    cases d
    · exact ⟨s₁, hBs₁, Or.inr ⟨rfl, hInv₁⟩⟩
    · exact ⟨s₂, hBs₂, Or.inl ⟨rfl, hNotInv₂⟩⟩

end ObservationFiber

/-! ## 2. Le Cam Common-Mode Redundancy Floor & Independent Decay -/

section CommonModeFloor

/-- A finite rational probability space over a finite outcome type `Ω`. -/
structure FiniteProbSpace (Ω : Type*) [Fintype Ω] where
  prob : Ω → Rat
  nonneg : ∀ ω, 0 ≤ prob ω
  sum_one : ∑ ω : Ω, prob ω = 1

/-- Probability mass of a finite event `E ⊆ Ω`. -/
def eventProb {Ω : Type*} [Fintype Ω] (P : FiniteProbSpace Ω) (E : Finset Ω) : Rat :=
  ∑ ω ∈ E, P.prob ω

/-- Total variation distance between two finite rational probability distributions. -/
def tvDist {Ω : Type*} [Fintype Ω] (P₀ P₁ : FiniteProbSpace Ω) : Rat :=
  (1 / 2 : Rat) * ∑ ω : Ω, |P₀.prob ω - P₁.prob ω|

/-- **Theorem 5 (Exact Le Cam Two-Point Testing Lower Bound):**
    For any two finite probability laws `P₀, P₁` over `Ω` and any randomized alarm rule
    `φ : Ω → Rat` with `0 ≤ φ ω ≤ 1`, the sum of false-positive rate and miss rate is
    bounded below by `1 - tvDist P₀ P₁`. -/
theorem le_cam_two_point_bound {Ω : Type*} [Fintype Ω]
    (P₀ P₁ : FiniteProbSpace Ω) (φ : Ω → Rat)
    (hPhi : ∀ ω, 0 ≤ φ ω ∧ φ ω ≤ 1) :
    1 - tvDist P₀ P₁ ≤
      (∑ ω : Ω, P₀.prob ω * φ ω) + (∑ ω : Ω, P₁.prob ω * (1 - φ ω)) := by
  have hPointwise : ∀ ω : Ω,
      (P₁.prob ω - P₀.prob ω) * φ ω ≤
        (1 / 2 : Rat) * ((P₁.prob ω - P₀.prob ω) + |P₀.prob ω - P₁.prob ω|) := by
    intro ω
    have h0 := (hPhi ω).1
    have h1 := (hPhi ω).2
    have hAbsSym : |P₀.prob ω - P₁.prob ω| = |P₁.prob ω - P₀.prob ω| := abs_sub_comm _ _
    rw [hAbsSym]
    by_cases hSign : 0 ≤ P₁.prob ω - P₀.prob ω
    · rw [abs_of_nonneg hSign]
      have hMul : (P₁.prob ω - P₀.prob ω) * φ ω ≤ (P₁.prob ω - P₀.prob ω) * 1 :=
        mul_le_mul_of_nonneg_left h1 hSign
      linarith
    · push Not at hSign
      rw [abs_of_neg hSign]
      have hMul : (P₁.prob ω - P₀.prob ω) * φ ω ≤ 0 :=
        mul_nonpos_of_nonpos_of_nonneg (le_of_lt hSign) h0
      linarith
  have hSumLe :
      ∑ ω : Ω, (P₁.prob ω - P₀.prob ω) * φ ω ≤
        ∑ ω : Ω, (1 / 2 : Rat) * ((P₁.prob ω - P₀.prob ω) + |P₀.prob ω - P₁.prob ω|) :=
    Finset.sum_le_sum (fun ω _ => hPointwise ω)
  have hRhsEq :
      (∑ ω : Ω, (1 / 2 : Rat) * ((P₁.prob ω - P₀.prob ω) + |P₀.prob ω - P₁.prob ω|)) =
        tvDist P₀ P₁ := by
    rw [← Finset.mul_sum, Finset.sum_add_distrib, Finset.sum_sub_distrib,
        P₁.sum_one, P₀.sum_one]
    simp [tvDist]
  have hAlphaBeta :
      (∑ ω : Ω, P₀.prob ω * φ ω) + (∑ ω : Ω, P₁.prob ω * (1 - φ ω)) =
        1 - ∑ ω : Ω, (P₁.prob ω - P₀.prob ω) * φ ω := by
    have hSplit :
        ∑ ω : Ω, P₁.prob ω * (1 - φ ω) =
          (∑ ω : Ω, P₁.prob ω) - ∑ ω : Ω, P₁.prob ω * φ ω := by
      rw [← Finset.sum_sub_distrib]
      refine Finset.sum_congr rfl (fun ω _ => by ring)
    rw [hSplit, P₁.sum_one]
    have hDiff :
        ∑ ω : Ω, (P₁.prob ω - P₀.prob ω) * φ ω =
          (∑ ω : Ω, P₁.prob ω * φ ω) - ∑ ω : Ω, P₀.prob ω * φ ω := by
      rw [← Finset.sum_sub_distrib]
      refine Finset.sum_congr rfl (fun ω _ => by ring)
    linarith
  linarith

/-- Joint all-replica failure event: every replica `i : Fin k` fails. -/
def allFailEvent {Ω : Type*} [Fintype Ω] [DecidableEq Ω] {k : Nat}
    (Fail : Fin k → Finset Ω) : Finset Ω :=
  Finset.univ.filter (fun ω => ∀ i : Fin k, ω ∈ Fail i)

/-- Strict majority failure event: strictly more than `k / 2` replicas fail. -/
def majFailEvent {Ω : Type*} [Fintype Ω] [DecidableEq Ω] {k : Nat}
    (Fail : Fin k → Finset Ω) : Finset Ω :=
  Finset.univ.filter (fun ω => k < 2 * (Finset.univ.filter (fun i : Fin k => ω ∈ Fail i)).card)

/-- **Theorem 6 (Le Cam Common-Mode Redundancy Floor):**
    Over any finite probability space `P`, if a shared common-mode shock event `C` forces
    failure of every replica (`∀ i : Fin k, C ⊆ Fail i`) for any replica count `k ≥ 1`,
    then BOTH joint all-replica failure probability and strict majority-voting failure
    probability are unconditionally lower-bounded by `eventProb P C`, regardless of `k`. -/
theorem common_mode_redundancy_floor {Ω : Type*} [Fintype Ω] [DecidableEq Ω]
    (P : FiniteProbSpace Ω) {k : Nat} (hk : 0 < k)
    (Fail : Fin k → Finset Ω) (C : Finset Ω)
    (hCommon : ∀ i : Fin k, C ⊆ Fail i) :
    eventProb P C ≤ eventProb P (allFailEvent Fail) ∧
    eventProb P C ≤ eventProb P (majFailEvent Fail) := by
  have hSubAll : C ⊆ allFailEvent Fail := by
    intro ω hω
    simp only [allFailEvent, Finset.mem_filter, Finset.mem_univ, true_and]
    intro i
    exact hCommon i hω
  have hSubMaj : C ⊆ majFailEvent Fail := by
    intro ω hω
    simp only [majFailEvent, Finset.mem_filter, Finset.mem_univ, true_and]
    have hFilterEq : Finset.univ.filter (fun i : Fin k => ω ∈ Fail i) = Finset.univ := by
      ext i
      simp [hCommon i hω]
    rw [hFilterEq, Finset.card_univ, Fintype.card_fin]
    omega
  constructor
  · exact Finset.sum_le_sum_of_subset_of_nonneg hSubAll (fun ω _ _ => P.nonneg ω)
  · exact Finset.sum_le_sum_of_subset_of_nonneg hSubMaj (fun ω _ _ => P.nonneg ω)

/-- **Theorem 7 (Correlated Mixture Majority Floor):**
    Under the common-mode mixture law `p_total = p_c + (1 - p_c) * p_ind`, the total failure
    probability is unconditionally at least `p_c`, and strictly exceeds `p_c` whenever
    `p_c < 1` and `p_ind > 0`. -/
theorem common_mode_mixture_floor (p_c p_ind : Rat)
    (hpc1 : p_c ≤ 1) (hpind0 : 0 ≤ p_ind) :
    p_c ≤ p_c + (1 - p_c) * p_ind ∧
    (p_c < 1 → 0 < p_ind → p_c < p_c + (1 - p_c) * p_ind) := by
  constructor
  · have hNonneg : 0 ≤ (1 - p_c) * p_ind := mul_nonneg (sub_nonneg.mpr hpc1) hpind0
    linarith
  · intro hlt1 hpos
    have hPos : 0 < (1 - p_c) * p_ind := mul_pos (sub_pos.mpr hlt1) hpos
    linarith

private lemma bernoulli_rat (δ : Rat) (hδ : 0 ≤ δ) :
    ∀ k : Nat, (1 : Rat) + (k : Rat) * δ ≤ (1 + δ) ^ k
  | 0 => by simp
  | k + 1 => by
    have ih := bernoulli_rat δ hδ k
    have h1δ : 0 ≤ 1 + δ := by linarith
    have hMul : ((1 : Rat) + (k : Rat) * δ) * (1 + δ) ≤ (1 + δ) ^ k * (1 + δ) :=
      mul_le_mul_of_nonneg_right ih h1δ
    have hQuad : 0 ≤ (k : Rat) * δ * δ := by positivity
    rw [pow_succ]
    push_cast
    linarith

/-- **Theorem 8 (Independent-Failure Exponential Decay Contrast):**
    When replica failures are strictly independent with per-replica error `0 ≤ p < 1`,
    joint failure `p ^ k` decreases monotonically and can be driven strictly below any
    positive error tolerance `ε > 0` by choosing enough replicas `k`, in sharp contrast
    to the irreducible common-mode floor `p_c > 0`. -/
theorem independent_redundancy_decay (p : Rat) (hp0 : 0 ≤ p) (hp1 : p < 1) :
    (∀ k : Nat, p ^ (k + 1) ≤ p ^ k) ∧
    (∀ ε : Rat, 0 < ε → ∃ k : Nat, p ^ k < ε) := by
  constructor
  · intro k
    rw [pow_succ]
    have hPowNonneg : 0 ≤ p ^ k := pow_nonneg hp0 k
    have hMul : p ^ k * p ≤ p ^ k * 1 := mul_le_mul_of_nonneg_left (le_of_lt hp1) hPowNonneg
    linarith
  · intro ε hε
    by_cases hpZero : p = 0
    · refine ⟨1, ?_⟩
      simp [hpZero, hε]
    · have hpPos : 0 < p := lt_of_le_of_ne hp0 (Ne.symm hpZero)
      set q : Rat := 1 / p
      have hqGt1 : 1 < q := by
        dsimp [q]
        rw [one_lt_div hpPos]
        exact hp1
      set δ : Rat := q - 1
      have hδPos : 0 < δ := sub_pos.mpr hqGt1
      obtain ⟨k, hk⟩ := exists_nat_gt ((1 / ε) / δ)
      refine ⟨k, ?_⟩
      have hkMul : 1 / ε < (k : Rat) * δ := by
        have := (div_lt_iff₀ hδPos).mp hk
        exact this
      have hBern : (1 : Rat) + (k : Rat) * δ ≤ q ^ k := by
        have hqEq : 1 + δ = q := by dsimp [δ]; ring
        rw [← hqEq]
        exact bernoulli_rat δ (le_of_lt hδPos) k
      have hInvLt : 1 / ε < q ^ k := by linarith
      have hqPos : 0 < q ^ k := pow_pos (by linarith) k
      have hpPowEq : p ^ k = 1 / (q ^ k) := by
        have hqp : q * p = 1 := by
          dsimp [q]
          exact one_div_mul_cancel hpZero
        have hPow : q ^ k * p ^ k = 1 := by
          rw [← mul_pow, hqp, one_pow]
        have hqNe : q ^ k ≠ 0 := ne_of_gt hqPos
        field_simp [hqNe]
        linarith
      rw [hpPowEq]
      rw [div_lt_iff₀ hqPos]
      have hEps := (div_lt_iff₀ hε).mp hInvLt
      linarith

end CommonModeFloor

/-! ## 3. Three-Way Witness Separation & Minimal-Obstruction Hitting -/

section WitnessSeparation

variable {S C L J O : Type*}

/-- Pointwise survival `P_u(B)`: every consistent state `s ∈ B` retains some valid certificate. -/
def PointwiseSurvival (B : S → Prop) (C_u : S → C → Prop) : Prop :=
  ∀ s, B s → ∃ c, C_u s c

/-- Common named witness `W_u(B)`: a single nameable certificate `c` is valid across all `s ∈ B`. -/
def CommonWitness (B : S → Prop) (C_u : S → C → Prop) : Prop :=
  ∃ c, ∀ s, B s → C_u s c

/-- Authorized witness `A_u(B)`: a single nameable certificate `c` is both valid and permitted
    by governing decision procedure `G_u` across all `s ∈ B`. -/
def AuthorizedWitness (B : S → Prop) (C_u G_u : S → C → Prop) : Prop :=
  ∃ c, ∀ s, B s → C_u s c ∧ G_u s c

/-- **Theorem 9 (Authorized Implies Common Witness):** `A_u(B) → W_u(B)`. -/
theorem authorized_implies_common (B : S → Prop) (C_u G_u : S → C → Prop)
    (hAuth : AuthorizedWitness B C_u G_u) :
    CommonWitness B C_u := by
  rcases hAuth with ⟨c, hc⟩
  exact ⟨c, fun s hs => (hc s hs).1⟩

/-- **Theorem 10 (Common Witness Implies Pointwise Survival):** `W_u(B) → P_u(B)`. -/
theorem common_implies_pointwise (B : S → Prop) (C_u : S → C → Prop)
    (hCommon : CommonWitness B C_u) :
    PointwiseSurvival B C_u := by
  rcases hCommon with ⟨c, hc⟩
  exact fun s hs => ⟨c, hc s hs⟩

/-- **Theorem 11 (Strict Separation `P_u ⊬ W_u`):**
    Explicit finite 2-state, 2-certificate countermodel where every state in `B` retains a
    surviving certificate (`PointwiseSurvival`), yet no single certificate survives in both
    states (`¬ CommonWitness`). -/
theorem pointwise_not_implies_common :
    ∃ (B : Fin 2 → Prop) (C_u : Fin 2 → Fin 2 → Prop),
      PointwiseSurvival B C_u ∧ ¬ CommonWitness B C_u := by
  let B : Fin 2 → Prop := fun _ => True
  let C_u : Fin 2 → Fin 2 → Prop := fun s c => s = c
  refine ⟨B, C_u, ?_, ?_⟩
  · intro s _
    exact ⟨s, rfl⟩
  · rintro ⟨c, hc⟩
    have h0 : (0 : Fin 2) = c := hc 0 trivial
    have h1 : (1 : Fin 2) = c := hc 1 trivial
    have hEq : (0 : Fin 2) = 1 := h0.trans h1.symm
    exact absurd hEq (by decide)

/-- **Theorem 12 (Strict Separation `W_u ⊬ A_u`):**
    Explicit finite 2-state, 1-certificate countermodel where a single certificate is valid
    in all states of `B` (`CommonWitness`), yet governance bars its use in one state
    (`¬ AuthorizedWitness`). -/
theorem common_not_implies_authorized :
    ∃ (B : Fin 2 → Prop) (C_u G_u : Fin 2 → Fin 1 → Prop),
      CommonWitness B C_u ∧ ¬ AuthorizedWitness B C_u G_u := by
  let B : Fin 2 → Prop := fun _ => True
  let C_u : Fin 2 → Fin 1 → Prop := fun _ _ => True
  let G_u : Fin 2 → Fin 1 → Prop := fun s _ => s = 0
  refine ⟨B, C_u, G_u, ?_, ?_⟩
  · exact ⟨0, fun _ _ => trivial⟩
  · rintro ⟨c, hc⟩
    have h1 : (1 : Fin 2) = 0 := (hc 1 trivial).2
    exact absurd h1 (by decide)

/-- **Theorem 13 (Positive-Support Intersection Characterization, Prop 1):**
    When each certificate `c` depends positively on a fixed record support `supp c : L → Prop`
    and holds in state `s` iff every record in `supp c` is live in `s`, a common named witness
    over `B` exists if and only if some certificate's support fits inside the intersection of
    live sets `⋂_{s ∈ B} live s`. -/
theorem common_witness_iff_intersection_support
    (B : S → Prop) (supp : C → L → Prop) (live : S → L → Prop) :
    CommonWitness B (fun s c => ∀ l, supp c l → live s l) ↔
      ∃ c, ∀ l, supp c l → ∀ s, B s → live s l := by
  constructor
  · rintro ⟨c, hc⟩
    exact ⟨c, fun l hl s hs => hc s hs l hl⟩
  · rintro ⟨c, hc⟩
    exact ⟨c, fun s hs l hl => hc l hl s hs⟩

/-- An obstruction inside a finite belief set `B` is a nonempty subset `T ⊆ B` admitting no
    common named certificate. -/
def IsObstruction (B : Finset S) (C_u : S → C → Prop) (T : Finset S) : Prop :=
  T ⊆ B ∧ T.Nonempty ∧ ¬ CommonWitness (fun s => s ∈ T) C_u

/-- An inclusion-minimal obstruction inside `B`: an obstruction whose every proper nonempty
    subset admits a common witness. -/
def IsMinimalObstruction (B : Finset S) (C_u : S → C → Prop) (T : Finset S) : Prop :=
  IsObstruction B C_u T ∧
    ∀ T' : Finset S, T' ⊂ T → T'.Nonempty → CommonWitness (fun s => s ∈ T') C_u

/-- Test `j` splits subset `T` when two states in `T` yield distinct test outcomes. -/
def Splits (o : J → S → O) (j : J) (T : Finset S) : Prop :=
  ∃ s₁ ∈ T, ∃ s₂ ∈ T, o j s₁ ≠ o j s₂

/-- Output equivalence cell of state `s₀` inside `B` under selected test suite `T_sel`. -/
def outputCell [DecidableEq O] (B : Finset S) (o : J → S → O) (T_sel : Finset J) (s₀ : S) :
    Finset S :=
  B.filter (fun s => ∀ j ∈ T_sel, o j s = o j s₀)

private lemma exists_minimal_obstruction_aux {S C : Type*} (B : Finset S) (C_u : S → C → Prop) :
    ∀ n : Nat, ∀ K : Finset S, K.card ≤ n → IsObstruction B C_u K →
      ∃ T : Finset S, T ⊆ K ∧ IsMinimalObstruction B C_u T
  | 0, K, hCard, hObs => by
    have hEmpty : K = ∅ := Finset.card_eq_zero.mp (Nat.eq_zero_of_le_zero hCard)
    exact False.elim (hObs.2.1.ne_empty hEmpty)
  | n + 1, K, hCard, hObs => by
    by_cases hMin : ∀ T' : Finset S, T' ⊂ K → T'.Nonempty → CommonWitness (fun s => s ∈ T') C_u
    · exact ⟨K, Finset.Subset.refl K, hObs, hMin⟩
    · push Not at hMin
      rcases hMin with ⟨T', hSSub, hT'Nonempty, hNoW⟩
      have hCardLt : T'.card < K.card := Finset.card_lt_card hSSub
      have hT'Le : T'.card ≤ n := by omega
      have hT'Obs : IsObstruction B C_u T' :=
        ⟨Finset.Subset.trans hSSub.1 hObs.1, hT'Nonempty, hNoW⟩
      obtain ⟨T, hTSub, hTMin⟩ := exists_minimal_obstruction_aux B C_u n T' hT'Le hT'Obs
      exact ⟨T, Finset.Subset.trans hTSub hSSub.1, hTMin⟩

/-- **Theorem 14 (Exact Minimal-Obstruction Hitting Criterion, Eq. 3):**
    A finite selected test suite `T_sel` guarantees a common named witness on every reachable
    output cell of `B` if and only if every inclusion-minimal obstruction `T ⊆ B` is split by
    at least one selected test `j ∈ T_sel`. -/
theorem minimal_obstruction_hitting_iff_recovery [DecidableEq O]
    (B : Finset S) (C_u : S → C → Prop) (o : J → S → O) (T_sel : Finset J) :
    (∀ s₀ ∈ B, CommonWitness (fun s => s ∈ outputCell B o T_sel s₀) C_u) ↔
      (∀ T : Finset S, IsMinimalObstruction B C_u T → ∃ j ∈ T_sel, Splits o j T) := by
  constructor
  · intro hCells T hMin
    rcases hMin.1.2.1 with ⟨s₀, hs₀T⟩
    have hs₀B : s₀ ∈ B := hMin.1.1 hs₀T
    by_contra hNoSplit
    push Not at hNoSplit
    have hSubCell : T ⊆ outputCell B o T_sel s₀ := by
      intro s hsT
      simp only [outputCell, Finset.mem_filter]
      refine ⟨hMin.1.1 hsT, fun j hj => ?_⟩
      by_contra hNe
      exact hNoSplit j hj ⟨s, hsT, s₀, hs₀T, hNe⟩
    rcases hCells s₀ hs₀B with ⟨c, hc⟩
    exact hMin.1.2.2 ⟨c, fun s hsT => hc s (hSubCell hsT)⟩
  · intro hHit s₀ hs₀B
    by_contra hNoW
    set K := outputCell B o T_sel s₀
    have hKSub : K ⊆ B := Finset.filter_subset _ B
    have hs₀K : s₀ ∈ K := by
      simp [K, outputCell, hs₀B]
    have hKObs : IsObstruction B C_u K := ⟨hKSub, ⟨s₀, hs₀K⟩, hNoW⟩
    obtain ⟨T, hTK, hTMin⟩ := exists_minimal_obstruction_aux B C_u K.card K (le_refl _) hKObs
    obtain ⟨j, hjSel, s₁, hs₁T, s₂, hs₂T, hNe⟩ := hHit T hTMin
    have hs₁K : s₁ ∈ K := hTK hs₁T
    have hs₂K : s₂ ∈ K := hTK hs₂T
    simp only [K, outputCell, Finset.mem_filter] at hs₁K hs₂K
    have hEq1 : o j s₁ = o j s₀ := hs₁K.2 j hjSel
    have hEq2 : o j s₂ = o j s₀ := hs₂K.2 j hjSel
    exact hNe (hEq1.trans hEq2.symm)

end WitnessSeparation

/-! ## 4. Empty-Fiber Model-Misspecification Obstruction & Escape State -/

section EmptyFiberMisspecification

variable {Obs : Type*}

/-- Model `H i` is consistent with observed data stream `D : List (Obs × Bool)`. -/
def ConsistentWith {m : Nat} (H : Fin m → (Obs → Bool)) (D : List (Obs × Bool)) (i : Fin m) :
    Prop :=
  ∀ p ∈ D, H i p.1 = p.2

instance instDecidableConsistentWith {m : Nat} (H : Fin m → (Obs → Bool))
    (D : List (Obs × Bool)) (i : Fin m) : Decidable (ConsistentWith H D i) := by
  unfold ConsistentWith
  infer_instance

/-- The finite fiber of hypotheses inside `H` consistent with stream `D`. -/
def consistentFiber {m : Nat} (H : Fin m → (Obs → Bool)) (D : List (Obs × Bool)) :
    Finset (Fin m) :=
  Finset.univ.filter (fun i => ConsistentWith H D i)

/-- **Theorem 15 (Empty-Fiber Model-Misspecification Obstruction):**
    If an external data stream `D` lies outside every hypothesis `H i` in the finite model
    family `H : Fin m → (Obs → Bool)`, then:
    (1) the consistent fiber `consistentFiber H D` is strictly empty;
    (2) any posterior weight function `post : Fin m → Rat` supported strictly on
        `consistentFiber H D` has total mass `0` (cannot form a valid probability law);
    (3) every forced in-model selector `sel : List (Obs × Bool) → Fin m` selects a model
        strictly contradicted by `D`. -/
theorem empty_fiber_misspecification {m : Nat}
    (H : Fin m → (Obs → Bool)) (D : List (Obs × Bool))
    (hOutside : ∀ i : Fin m, ∃ p ∈ D, H i p.1 ≠ p.2) :
    consistentFiber H D = ∅ ∧
    (∀ post : Fin m → Rat, (∀ i, i ∉ consistentFiber H D → post i = 0) →
      (∑ i : Fin m, post i) = 0 ∧ (∑ i : Fin m, post i) ≠ 1) ∧
    (∀ sel : List (Obs × Bool) → Fin m, ∃ p ∈ D, H (sel D) p.1 ≠ p.2) := by
  have hEmpty : consistentFiber H D = ∅ := by
    ext i
    simp only [consistentFiber, Finset.mem_filter, Finset.mem_univ, true_and,
      Finset.notMem_empty, iff_false]
    intro hCons
    rcases hOutside i with ⟨p, hpD, hNe⟩
    exact hNe (hCons p hpD)
  refine ⟨hEmpty, ?_, ?_⟩
  · intro post hSupp
    have hAllZero : ∀ i : Fin m, post i = 0 := by
      intro i
      apply hSupp i
      rw [hEmpty]
      simp
    have hSumZero : (∑ i : Fin m, post i) = 0 := by
      simp [hAllZero]
    exact ⟨hSumZero, by rw [hSumZero]; norm_num⟩
  · intro sel
    exact hOutside (sel D)

/-- Soundness of a total classifier with an explicit escape/escalation state `none`. -/
def SoundWithEscape {m : Nat} (H : Fin m → (Obs → Bool))
    (cls : List (Obs × Bool) → Option (Fin m)) : Prop :=
  ∀ D, (∀ i, cls D = some i → ConsistentWith H D i) ∧
       (cls D = none → consistentFiber H D = ∅)

/-- Canonical total classifier equipped with an explicit empty-fiber escape state `none`. -/
def classifyWithEscape {m : Nat} (H : Fin m → (Obs → Bool))
    (D : List (Obs × Bool)) : Option (Fin m) :=
  (List.finRange m).find? (fun i : Fin m => decide (ConsistentWith H D i))

/-- **Theorem 16 (Vacuous-Universal Hazard & Necessity of Explicit Escape State):**
    (1) On an empty belief fiber `fun _ => False`, `PointwiseSurvival` holds vacuously for
        every relation `C_u`, even the unsatisfiable relation `fun _ _ => False`.
    (2) Extending the decision codomain to `Option (Fin m)` admits a sound total classifier
        (`classifyWithEscape H`) that returns a consistent model whenever one exists and
        escalates (`none`) precisely on empty fibers.
    (3) Whenever an outside-`H` data stream exists, no sound forced in-model selector into
        `Fin m` alone can exist. -/
theorem vacuous_universal_hazard_and_escape {S C : Type*} {m : Nat}
    (H : Fin m → (Obs → Bool)) :
    (∀ C_u : S → C → Prop, PointwiseSurvival (fun _ : S => False) C_u) ∧
    SoundWithEscape H (classifyWithEscape H) ∧
    ((∃ D : List (Obs × Bool), ∀ i : Fin m, ∃ p ∈ D, H i p.1 ≠ p.2) →
      ¬ ∃ sel : List (Obs × Bool) → Fin m, ∀ D, ConsistentWith H D (sel D)) := by
  refine ⟨?_, ?_, ?_⟩
  · intro C_u s hs
    exact False.elim hs
  · intro D
    constructor
    · intro i hSome
      unfold classifyWithEscape at hSome
      have hDec := List.find?_some hSome
      exact of_decide_eq_true hDec
    · intro hNone
      unfold classifyWithEscape at hNone
      ext i
      simp only [consistentFiber, Finset.mem_filter, Finset.mem_univ, true_and,
        Finset.notMem_empty, iff_false]
      intro hCons
      have hMem : i ∈ List.finRange m := List.mem_finRange i
      have hNotTrue : ¬ decide (ConsistentWith H D i) = true :=
        (List.find?_eq_none.mp hNone) i hMem
      exact hNotTrue (decide_eq_true hCons)
  · rintro ⟨D, hOut⟩ ⟨sel, hSound⟩
    rcases hOut (sel D) with ⟨p, hpD, hNe⟩
    exact hNe (hSound D p hpD)

end EmptyFiberMisspecification

/-! ## 5. Quarantined Blast-Radius Membrane Theorem -/

section QuarantineMembrane

variable {V : Type*}

/-- Remaining propagation edges after installing quarantine firewall cut `Q`. -/
def ActiveEdge (edge Q : V → V → Prop) (u v : V) : Prop :=
  edge u v ∧ ¬ Q u v

/-- Failure propagation reachability along a directed edge relation. -/
def Propagates (rel : V → V → Prop) (u v : V) : Prop :=
  Relation.ReflTransGen rel u v

/-- A quarantine edge cut `Q` forms a separating membrane between source component `A` and
    protected component `B` witnessed by invariant closure set `Side` when `A ⊆ Side`,
    `B ∩ Side = ∅`, and every directed edge leaving `Side` is cut by `Q`. -/
def IsQuarantineMembrane (edge Q : V → V → Prop) (A B Side : V → Prop) : Prop :=
  (∀ a, A a → Side a) ∧
  (∀ b, B b → ¬ Side b) ∧
  (∀ u v, Side u → ¬ Side v → edge u v → Q u v)

/-- **Theorem 17 (Quarantined Blast-Radius Membrane Theorem):**
    Over any directed dependency graph `edge`, if quarantine cut `Q` forms a membrane
    separating component `A` from protected component `B`, then no failure originating in
    `A` can propagate to any node in `B`. -/
theorem quarantine_membrane_blocks_propagation (edge Q : V → V → Prop)
    (A B Side : V → Prop)
    (hMem : IsQuarantineMembrane edge Q A B Side) :
    ∀ a b, A a → B b → ¬ Propagates (ActiveEdge edge Q) a b := by
  have hInv : ∀ u v, Propagates (ActiveEdge edge Q) u v → Side u → Side v := by
    intro u v hPath
    induction hPath with
    | refl =>
      intro hu
      exact hu
    | tail _ hStep ih =>
      intro hu
      have hMid : Side _ := ih hu
      by_contra hNotSide
      exact hStep.2 (hMem.2.2 _ _ hMid hNotSide hStep.1)
  intro a b hAa hBb hProp
  exact hMem.2.1 b hBb (hInv a b hProp (hMem.1 a hAa))

/-- **Theorem 18 (Finite Quarantine Blast-Radius Ceiling):**
    In any finite directed dependency graph `[Fintype V]`, if quarantine membrane `Q`
    separates `A` from `B`, then any finite set `Infected` of nodes reachable from `A`
    under `ActiveEdge edge Q` is disjoint from every protected finite set `Protected ⊆ B`,
    enforcing the exact cardinality cap `Infected.card + Protected.card ≤ Fintype.card V`. -/
theorem quarantine_blast_radius_bound [Fintype V] [DecidableEq V]
    (edge Q : V → V → Prop) (A B Side : V → Prop)
    (hMem : IsQuarantineMembrane edge Q A B Side)
    (Infected Protected : Finset V)
    (hInf : ∀ v ∈ Infected, ∃ a, A a ∧ Propagates (ActiveEdge edge Q) a v)
    (hProt : ∀ b ∈ Protected, B b) :
    Disjoint Infected Protected ∧ Infected.card + Protected.card ≤ Fintype.card V := by
  have hDisj : Disjoint Infected Protected := by
    rw [Finset.disjoint_left]
    intro v hvInf hvProt
    rcases hInf v hvInf with ⟨a, hAa, hProp⟩
    exact quarantine_membrane_blocks_propagation edge Q A B Side hMem a v hAa (hProt v hvProt) hProp
  have hCard : Infected.card + Protected.card ≤ Fintype.card V := by
    calc
      Infected.card + Protected.card = (Infected ∪ Protected).card :=
        (Finset.card_union_of_disjoint hDisj).symm
      _ ≤ Finset.univ.card := Finset.card_le_card (Finset.subset_univ _)
      _ = Fintype.card V := Finset.card_univ
  exact ⟨hDisj, hCard⟩

/-- **Theorem 19 (Monotonic Blast-Radius Contraction Under Enlarged Cuts):**
    Expanding a quarantine cut (`Q₁ ⊆ Q₂`) can only reduce or preserve failure propagation. -/
theorem quarantine_monotone_blast_radius (edge Q₁ Q₂ : V → V → Prop)
    (hSub : ∀ u v, Q₁ u v → Q₂ u v) :
    ∀ u v, Propagates (ActiveEdge edge Q₂) u v → Propagates (ActiveEdge edge Q₁) u v := by
  intro u v hPath
  induction hPath with
  | refl =>
    exact Relation.ReflTransGen.refl
  | tail _ hStep ih =>
    exact Relation.ReflTransGen.tail ih ⟨hStep.1, fun hQ1 => hStep.2 (hSub _ _ hQ1)⟩

end QuarantineMembrane

/-! ## 6. Exchangeable Common-Mode Redundancy Limits (de Finetti & Correlation Floors) -/

section ExchangeableCommonMode

/-- Rational mixture of two finite probability spaces `(1 - p_c) * R + p_c * Q`. -/
def mixProbSpace {Ω : Type*} [Fintype Ω] (R Q : FiniteProbSpace Ω)
    (p_c : Rat) (hp0 : 0 ≤ p_c) (hp1 : p_c ≤ 1) : FiniteProbSpace Ω where
  prob ω := (1 - p_c) * R.prob ω + p_c * Q.prob ω
  nonneg ω := by
    have h1 : 0 ≤ (1 - p_c) * R.prob ω := mul_nonneg (sub_nonneg.mpr hp1) (R.nonneg ω)
    have h2 : 0 ≤ p_c * Q.prob ω := mul_nonneg hp0 (Q.nonneg ω)
    linarith
  sum_one := by
    rw [Finset.sum_add_distrib, ← Finset.mul_sum, ← Finset.mul_sum, R.sum_one, Q.sum_one]
    ring

/-- **Theorem 20 (Le Cam Common-Mode Total-Variation Contraction Ceiling):**
    When two finite observation laws `P₀, P₁` share a common-mode shock distribution `Q`
    with weight `p_c ∈ [0, 1]`, total variation distance contracts strictly by `(1 - p_c)`:
    `tvDist P₀ P₁ = (1 - p_c) * tvDist R₀ R₁ ≤ 1 - p_c`. Consequently, EVERY randomized
    decision rule `φ : Ω → [0, 1]` (regardless of replica count `k`, weighting, or
    nonlinearity) obeys the irreducible testing error floor `p_c ≤ α(φ) + β(φ)`. -/
theorem le_cam_common_mode_tv_ceiling {Ω : Type*} [Fintype Ω]
    (R₀ R₁ Q : FiniteProbSpace Ω) (p_c : Rat) (hp0 : 0 ≤ p_c) (hp1 : p_c ≤ 1)
    (φ : Ω → Rat) (hPhi : ∀ ω, 0 ≤ φ ω ∧ φ ω ≤ 1) :
    let P₀ := mixProbSpace R₀ Q p_c hp0 hp1
    let P₁ := mixProbSpace R₁ Q p_c hp0 hp1
    tvDist P₀ P₁ = (1 - p_c) * tvDist R₀ R₁ ∧
    tvDist P₀ P₁ ≤ 1 - p_c ∧
    p_c ≤ (∑ ω : Ω, P₀.prob ω * φ ω) + (∑ ω : Ω, P₁.prob ω * (1 - φ ω)) := by
  dsimp only
  set P₀ := mixProbSpace R₀ Q p_c hp0 hp1
  set P₁ := mixProbSpace R₁ Q p_c hp0 hp1
  have h1m : 0 ≤ 1 - p_c := sub_nonneg.mpr hp1
  have hTvEq : tvDist P₀ P₁ = (1 - p_c) * tvDist R₀ R₁ := by
    unfold tvDist
    have hDiff : ∀ ω : Ω, |P₀.prob ω - P₁.prob ω| = (1 - p_c) * |R₀.prob ω - R₁.prob ω| := by
      intro ω
      have hSub : P₀.prob ω - P₁.prob ω = (1 - p_c) * (R₀.prob ω - R₁.prob ω) := by
        simp [P₀, P₁, mixProbSpace]
        ring
      rw [hSub, abs_mul, abs_of_nonneg h1m]
    simp_rw [hDiff]
    rw [← Finset.mul_sum]
    ring
  have hTvRLe : tvDist R₀ R₁ ≤ 1 := by
    unfold tvDist
    have hTri : ∀ ω : Ω, |R₀.prob ω - R₁.prob ω| ≤ R₀.prob ω + R₁.prob ω := by
      intro ω
      have h1 := abs_sub (R₀.prob ω) (R₁.prob ω)
      rw [abs_of_nonneg (R₀.nonneg ω), abs_of_nonneg (R₁.nonneg ω)] at h1
      exact h1
    have hSum : ∑ ω : Ω, |R₀.prob ω - R₁.prob ω| ≤ ∑ ω : Ω, (R₀.prob ω + R₁.prob ω) :=
      Finset.sum_le_sum (fun ω _ => hTri ω)
    rw [Finset.sum_add_distrib, R₀.sum_one, R₁.sum_one] at hSum
    linarith
  have hTvLe : tvDist P₀ P₁ ≤ 1 - p_c := by
    rw [hTvEq]
    have hMul : (1 - p_c) * tvDist R₀ R₁ ≤ (1 - p_c) * 1 :=
      mul_le_mul_of_nonneg_left hTvRLe h1m
    linarith
  have hLeCam := le_cam_two_point_bound P₀ P₁ φ hPhi
  refine ⟨hTvEq, hTvLe, by linarith⟩

/-- **Theorem 21 (Exchangeable Mixture Glass-Ceiling and Marginal Saturation Bound):**
    (1) Over any finite latent-type distribution `μ` (discrete de Finetti / Beta-Binomial
        mixture), if every latent state `θ ∈ Bad` imposes conditional failure floor `c₀`
        for all replica counts `k`, then unconditional failure stays bounded below by
        `c₀ * eventProb μ Bad` for ALL `k : Nat`.
    (2) Under the common-mode mixture law `P_tot(k) = p_c + (1 - p_c) * p_ind^k`, the
        marginal gain from scaling replicas from `k₁` to `k₂ ≥ k₁` is bounded above by
        `(1 - p_c) * p_ind^k₁`. -/
theorem exchangeable_mixture_redundancy_ceiling {Θ : Type*} [Fintype Θ] [DecidableEq Θ]
    (μ : FiniteProbSpace Θ) (q : Nat → Θ → Rat) (Bad : Finset Θ) (c₀ : Rat)
    (hqNonneg : ∀ k θ, 0 ≤ q k θ)
    (hBadFloor : ∀ k θ, θ ∈ Bad → c₀ ≤ q k θ)
    (p_c p_ind : Rat) (hpc1 : p_c ≤ 1) (hp0 : 0 ≤ p_ind) (hp1 : p_ind ≤ 1) :
    (∀ k : Nat, c₀ * eventProb μ Bad ≤ ∑ θ : Θ, μ.prob θ * q k θ) ∧
    (∀ k₁ k₂ : Nat, k₁ ≤ k₂ →
      (p_c + (1 - p_c) * p_ind ^ k₁) - (p_c + (1 - p_c) * p_ind ^ k₂) ≤
        (1 - p_c) * p_ind ^ k₁) := by
  constructor
  · intro k
    have hSub : ∑ θ ∈ Bad, μ.prob θ * q k θ ≤ ∑ θ ∈ (Finset.univ : Finset Θ), μ.prob θ * q k θ :=
      Finset.sum_le_sum_of_subset_of_nonneg (Finset.subset_univ Bad)
        (fun θ _ _ => mul_nonneg (μ.nonneg θ) (hqNonneg k θ))
    have hBad : c₀ * eventProb μ Bad ≤ ∑ θ ∈ Bad, μ.prob θ * q k θ := by
      unfold eventProb
      rw [Finset.mul_sum]
      refine Finset.sum_le_sum (fun θ hθ => ?_)
      have hMul := mul_le_mul_of_nonneg_left (hBadFloor k θ hθ) (μ.nonneg θ)
      linarith
    exact le_trans hBad hSub
  · intro k₁ k₂ _
    have hNonneg : 0 ≤ (1 - p_c) * p_ind ^ k₂ :=
      mul_nonneg (sub_nonneg.mpr hpc1) (pow_nonneg hp0 k₂)
    have hPowLe : p_ind ^ k₂ ≤ p_ind ^ k₁ := by
      -- Not even needed because subtracting a nonnegative quantity suffices!
      exact pow_le_pow_of_le_one hp0 hp1 (by assumption)
    linarith

/-- Closed-form variance expression `(p*(1-p)/k) * (1 + (k - 1) * ρ)` for the empirical
    failure rate of `k` exchangeable Bernoulli sensors with mean `p` and pairwise correlation `ρ`.
    Derived directly from finite-sample-space expectations in
    `exchangeable_bernoulli_rate_variance_exact` below. -/
def exchangeableRateVariance (p ρ : Rat) (k : Nat) : Rat :=
  (p * (1 - p) / (k : Rat)) * (1 + ((k : Rat) - 1) * ρ)

/-- Weighted finite-sample-space expectation `E_w[f] = ∑ ω, w ω * f ω` over a finite
    sample space `Ω`. -/
def finSampleExpect {Ω : Type*} [Fintype Ω] (w : Ω → ℚ) (f : Ω → ℚ) : ℚ :=
  ∑ ω : Ω, w ω * f ω

/-- **Phase VI Strengthening (`exchangeable_bernoulli_rate_variance_exact`):**
    Derives the exact finite-sample-space variance identity directly from the expectation
    definition (fixing the P03 Lean-to-prose mismatch where `exchangeableRateVariance` was
    previously only a closed formula without random variables):
    For any finite weighted sample space `(Ω, w)` with `∑ ω, w ω = 1`, any `k ≥ 1`
    exchangeable Bernoulli indicators `X : Fin k → Ω → ℚ` satisfying `E[X_i] = p`,
    `E[X_i^2] = p`, and pairwise `E[X_i * X_j] = p^2 + ρ * p * (1 - p)` for `i ≠ j`
    with `p, ρ ∈ [0, 1]`:
    `E[((∑ i, X i ω) / k - p)^2] = exchangeableRateVariance p ρ k`
    `= p * (1 - p) * ρ + p * (1 - p) * (1 - ρ) / k ≥ p * (1 - p) * ρ`. -/
theorem exchangeable_bernoulli_rate_variance_exact {Ω : Type*} [Fintype Ω]
    (k : Nat) (hk : 0 < k)
    (w : Ω → ℚ) (hSumW : ∑ ω : Ω, w ω = 1)
    (X : Fin k → Ω → ℚ) (p ρ : ℚ)
    (hp0 : 0 ≤ p) (hp1 : p ≤ 1) (hρ0 : 0 ≤ ρ) (hρ1 : ρ ≤ 1)
    (hMean : ∀ i : Fin k, finSampleExpect w (X i) = p)
    (hSq : ∀ i : Fin k, finSampleExpect w (fun ω => X i ω * X i ω) = p)
    (hPair : ∀ i j : Fin k, i ≠ j →
      finSampleExpect w (fun ω => X i ω * X j ω) = p ^ 2 + ρ * p * (1 - p)) :
    finSampleExpect w (fun ω => ((∑ i : Fin k, X i ω) / (k : ℚ) - p) ^ 2) =
      exchangeableRateVariance p ρ k ∧
    exchangeableRateVariance p ρ k =
      p * (1 - p) * ρ + p * (1 - p) * (1 - ρ) / (k : ℚ) ∧
    0 ≤ p * (1 - p) * ρ ∧
    p * (1 - p) * ρ ≤
      finSampleExpect w (fun ω => ((∑ i : Fin k, X i ω) / (k : ℚ) - p) ^ 2) := by
  have hkPos : (0 : ℚ) < (k : ℚ) := Nat.cast_pos.mpr hk
  have hkNe : (k : ℚ) ≠ 0 := ne_of_gt hkPos
  have hLinearSum :
      finSampleExpect w (fun ω => ∑ i : Fin k, X i ω) = (k : ℚ) * p := by
    unfold finSampleExpect
    simp_rw [Finset.mul_sum]
    rw [Finset.sum_comm]
    have hEach : ∀ i : Fin k, ∑ ω : Ω, w ω * X i ω = p := hMean
    simp_rw [hEach]
    simp
  have hQuadSum :
      finSampleExpect w (fun ω => (∑ i : Fin k, X i ω) ^ 2) =
        (k : ℚ) * (p + ((k : ℚ) - 1) * (p ^ 2 + ρ * p * (1 - p))) := by
    unfold finSampleExpect
    have hPoint : ∀ ω : Ω,
        w ω * (∑ i : Fin k, X i ω) ^ 2 =
          ∑ i : Fin k, ∑ j : Fin k, w ω * (X i ω * X j ω) := by
      intro ω
      rw [sq, Finset.sum_mul_sum, Finset.mul_sum]
      refine Finset.sum_congr rfl (fun i _ => ?_)
      rw [Finset.mul_sum]
    simp_rw [hPoint]
    rw [Finset.sum_comm]
    have hInner : ∀ i : Fin k,
        ∑ ω : Ω, ∑ j : Fin k, w ω * (X i ω * X j ω) =
          p + ((k : ℚ) - 1) * (p ^ 2 + ρ * p * (1 - p)) := by
      intro i
      rw [Finset.sum_comm]
      have hSplit :
          ∑ j : Fin k, ∑ ω : Ω, w ω * (X i ω * X j ω) =
            (∑ ω : Ω, w ω * (X i ω * X i ω)) +
              ∑ j ∈ Finset.univ.erase i, ∑ ω : Ω, w ω * (X i ω * X j ω) := by
        rw [← Finset.add_sum_erase Finset.univ _ (Finset.mem_univ i)]
      rw [hSplit]
      have hDiag : ∑ ω : Ω, w ω * (X i ω * X i ω) = p := hSq i
      have hOff :
          ∑ j ∈ Finset.univ.erase i, ∑ ω : Ω, w ω * (X i ω * X j ω) =
            ((k : ℚ) - 1) * (p ^ 2 + ρ * p * (1 - p)) := by
        have hCon : ∀ j ∈ Finset.univ.erase i,
            ∑ ω : Ω, w ω * (X i ω * X j ω) = p ^ 2 + ρ * p * (1 - p) := by
          intro j hj
          have hNe : i ≠ j := (Finset.mem_erase.mp hj).1.symm
          exact hPair i j hNe
        rw [Finset.sum_congr rfl hCon, Finset.sum_const,
          Finset.card_erase_of_mem (Finset.mem_univ i), Finset.card_univ, Fintype.card_fin]
        rw [nsmul_eq_mul]
        have hk1 : ((k - 1 : ℕ) : ℚ) = (k : ℚ) - 1 := by
          rw [Nat.cast_sub (Nat.succ_le_of_lt hk), Nat.cast_one]
        rw [hk1]
      rw [hDiag, hOff]
    simp_rw [hInner]
    simp
    ring
  have hExpand :
      finSampleExpect w (fun ω => ((∑ i : Fin k, X i ω) / (k : ℚ) - p) ^ 2) =
        (1 / (k : ℚ) ^ 2) * finSampleExpect w (fun ω => (∑ i : Fin k, X i ω) ^ 2) -
        (2 * p / (k : ℚ)) * finSampleExpect w (fun ω => ∑ i : Fin k, X i ω) +
        p ^ 2 * (∑ ω : Ω, w ω) := by
    unfold finSampleExpect
    have hPoint : ∀ ω : Ω,
        w ω * ((∑ i : Fin k, X i ω) / (k : ℚ) - p) ^ 2 =
          (1 / (k : ℚ) ^ 2) * (w ω * (∑ i : Fin k, X i ω) ^ 2) -
          (2 * p / (k : ℚ)) * (w ω * (∑ i : Fin k, X i ω)) +
          p ^ 2 * w ω := by
      intro ω
      field_simp [hkNe]
      ring
    simp_rw [hPoint]
    rw [Finset.sum_add_distrib, Finset.sum_sub_distrib,
      ← Finset.mul_sum, ← Finset.mul_sum, ← Finset.mul_sum]
  have hExact :
      finSampleExpect w (fun ω => ((∑ i : Fin k, X i ω) / (k : ℚ) - p) ^ 2) =
        exchangeableRateVariance p ρ k := by
    rw [hExpand, hQuadSum, hLinearSum, hSumW]
    unfold exchangeableRateVariance
    field_simp [hkNe]
    ring
  have hDecomp :
      exchangeableRateVariance p ρ k =
        p * (1 - p) * ρ + p * (1 - p) * (1 - ρ) / (k : ℚ) := by
    unfold exchangeableRateVariance
    field_simp [hkNe]
    ring
  have hFloorNonneg : 0 ≤ p * (1 - p) * ρ :=
    mul_nonneg (mul_nonneg hp0 (sub_nonneg.mpr hp1)) hρ0
  have hTail : 0 ≤ p * (1 - p) * (1 - ρ) / (k : ℚ) :=
    div_nonneg (mul_nonneg (mul_nonneg hp0 (sub_nonneg.mpr hp1)) (sub_nonneg.mpr hρ1))
      (le_of_lt hkPos)
  refine ⟨hExact, hDecomp, hFloorNonneg, ?_⟩
  rw [hExact, hDecomp]
  linarith

/-- **Theorem 22 (Exchangeable Correlation Variance Floor and Independent Crossover):**
    For `p ∈ [0, 1]` and exchangeable pairwise correlation `ρ ∈ [0, 1]`:
    (1) Exact decomposition for every `k ≥ 1`:
        `exchangeableRateVariance p ρ k = p*(1-p)*ρ + p*(1-p)*(1-ρ)/k ≥ p*(1-p)*ρ`.
    (2) Under strict independence (`ρ = 0`), the rate variance drops below every `ε > 0`
        for sufficiently large `k ≥ 1`.
    (3) For any positive common-mode floor `0 < p_c ≤ 1` and `0 ≤ p_ind < 1`, there exists
        a crossover replica count `K` such that for all `k ≥ K`, independent joint error
        falls strictly below the common-mode floor: `p_ind^k < p_c ≤ p_c + (1-p_c)*p_ind^k`. -/
theorem exchangeable_variance_inflation_floor (p ρ p_c p_ind : Rat)
    (hp0 : 0 ≤ p) (hp1 : p ≤ 1) (hρ0 : 0 ≤ ρ) (hρ1 : ρ ≤ 1)
    (hpcPos : 0 < p_c) (hpc1 : p_c ≤ 1) (hpi0 : 0 ≤ p_ind) (hpi1 : p_ind < 1) :
    (∀ k : Nat, 0 < k →
      exchangeableRateVariance p ρ k =
        p * (1 - p) * ρ + p * (1 - p) * (1 - ρ) / (k : Rat) ∧
      0 ≤ p * (1 - p) * ρ ∧
      p * (1 - p) * ρ ≤ exchangeableRateVariance p ρ k) ∧
    (∀ ε : Rat, 0 < ε → ∃ k : Nat, 0 < k ∧ exchangeableRateVariance p 0 k < ε) ∧
    (∃ K : Nat, ∀ k : Nat, K ≤ k →
      p_ind ^ k < p_c ∧ p_c ≤ p_c + (1 - p_c) * p_ind ^ k) := by
  have hpv : 0 ≤ p * (1 - p) := mul_nonneg hp0 (sub_nonneg.mpr hp1)
  have hFloorNonneg : 0 ≤ p * (1 - p) * ρ := mul_nonneg hpv hρ0
  refine ⟨?_, ?_, ?_⟩
  · intro k hk
    have hkPos : (0 : Rat) < (k : Rat) := Nat.cast_pos.mpr hk
    have hkNe : (k : Rat) ≠ 0 := ne_of_gt hkPos
    have hDecomp :
        exchangeableRateVariance p ρ k =
          p * (1 - p) * ρ + p * (1 - p) * (1 - ρ) / (k : Rat) := by
      unfold exchangeableRateVariance
      field_simp [hkNe]
      ring
    have hTail : 0 ≤ p * (1 - p) * (1 - ρ) / (k : Rat) :=
      div_nonneg (mul_nonneg hpv (sub_nonneg.mpr hρ1)) (le_of_lt hkPos)
    exact ⟨hDecomp, hFloorNonneg, by linarith⟩
  · intro ε hε
    obtain ⟨k0, hk0⟩ := exists_nat_gt (p * (1 - p) / ε)
    refine ⟨k0 + 1, Nat.succ_pos k0, ?_⟩
    have hkPos : (0 : Rat) < ((k0 + 1 : Nat) : Rat) := Nat.cast_pos.mpr (Nat.succ_pos k0)
    have hEq : exchangeableRateVariance p 0 (k0 + 1) = p * (1 - p) / ((k0 + 1 : Nat) : Rat) := by
      unfold exchangeableRateVariance
      ring
    rw [hEq, div_lt_iff₀ hkPos]
    have hLt : p * (1 - p) / ε < ((k0 + 1 : Nat) : Rat) := by
      have hStep : (k0 : Rat) < ((k0 + 1 : Nat) : Rat) := by push_cast; linarith
      linarith
    have hMul := (div_lt_iff₀ hε).mp hLt
    linarith
  · obtain ⟨hMono, hDecay⟩ := independent_redundancy_decay p_ind hpi0 hpi1
    obtain ⟨K, hK⟩ := hDecay p_c hpcPos
    refine ⟨K, fun k hKk => ?_⟩
    have hPowLe : p_ind ^ k ≤ p_ind ^ K := pow_le_pow_of_le_one hpi0 (le_of_lt hpi1) hKk
    have hFloor := (common_mode_mixture_floor p_c (p_ind ^ k) hpc1 (pow_nonneg hpi0 k)).1
    exact ⟨lt_of_le_of_lt hPowLe hK, hFloor⟩

end ExchangeableCommonMode

/-! ## 7. Multi-Step Active-Recovery POMDP & Escape-State Dominance -/

section ActiveRecoveryPOMDP

/-- Finite-horizon Bellman value recursion for multi-step active recovery with probe cost `c_p`,
    observation probability weights `P_obs`, Bayes posterior transitions `nextB`, and
    terminal decision value `termVal`. -/
def bellmanRecoveryVal {B Y : Type*} [Fintype Y]
    (termVal : B → Rat) (P_obs : B → Y → Rat) (nextB : B → Y → B) (c_p : Rat) :
    Nat → B → Rat
  | 0, b => termVal b
  | r + 1, b =>
      max (termVal b) (-c_p + ∑ y : Y, P_obs b y * bellmanRecoveryVal termVal P_obs nextB c_p r (nextB b y))

/-- **Theorem 23 (Multi-Step Active-Recovery Bellman Monotonicity):**
    Whenever observation probabilities are nonnegative (`∀ b y, 0 ≤ P_obs b y`):
    (1) `bellmanRecoveryVal` is monotone nondecreasing in the terminal reward function
        (`term₁ ≤ term₂ → V(term₁, r, b) ≤ V(term₂, r, b)` for all `r, b`);
    (2) `bellmanRecoveryVal` is monotone nondecreasing in remaining probe budget `r`
        (`V(r, b) ≤ V(r + 1, b)` for all `r, b`). -/
theorem bellman_recovery_monotone_in_budget {B Y : Type*} [Fintype Y]
    (P_obs : B → Y → Rat) (nextB : B → Y → B) (c_p : Rat)
    (hProb : ∀ b y, 0 ≤ P_obs b y) :
    (∀ (term₁ term₂ : B → Rat), (∀ b, term₁ b ≤ term₂ b) →
      ∀ r b, bellmanRecoveryVal term₁ P_obs nextB c_p r b ≤
             bellmanRecoveryVal term₂ P_obs nextB c_p r b) ∧
    (∀ (term : B → Rat) (r : Nat) (b : B),
      bellmanRecoveryVal term P_obs nextB c_p r b ≤
      bellmanRecoveryVal term P_obs nextB c_p (r + 1) b) := by
  have hTermMono :
      ∀ (term₁ term₂ : B → Rat), (∀ b, term₁ b ≤ term₂ b) →
        ∀ r b, bellmanRecoveryVal term₁ P_obs nextB c_p r b ≤
               bellmanRecoveryVal term₂ P_obs nextB c_p r b := by
    intro term₁ term₂ hLe r
    induction r with
    | zero =>
      intro b
      exact hLe b
    | succ r ih =>
      intro b
      simp only [bellmanRecoveryVal]
      refine max_le_max (hLe b) ?_
      have hSum :
          ∑ y : Y, P_obs b y * bellmanRecoveryVal term₁ P_obs nextB c_p r (nextB b y) ≤
          ∑ y : Y, P_obs b y * bellmanRecoveryVal term₂ P_obs nextB c_p r (nextB b y) :=
        Finset.sum_le_sum (fun y _ => mul_le_mul_of_nonneg_left (ih (nextB b y)) (hProb b y))
      linarith
  refine ⟨hTermMono, ?_⟩
  intro term r
  induction r with
  | zero =>
    intro b
    simp only [bellmanRecoveryVal]
    exact le_max_left _ _
  | succ r ih =>
    intro b
    change max (term b) (-c_p + ∑ y : Y, P_obs b y * bellmanRecoveryVal term P_obs nextB c_p r (nextB b y)) ≤
           max (term b) (-c_p + ∑ y : Y, P_obs b y * bellmanRecoveryVal term P_obs nextB c_p (r + 1) (nextB b y))
    refine max_le_max (le_refl _) ?_
    have hSum :
        ∑ y : Y, P_obs b y * bellmanRecoveryVal term P_obs nextB c_p r (nextB b y) ≤
        ∑ y : Y, P_obs b y * bellmanRecoveryVal term P_obs nextB c_p (r + 1) (nextB b y) :=
      Finset.sum_le_sum (fun y _ => mul_le_mul_of_nonneg_left (ih (nextB b y)) (hProb b y))
    linarith

/-- **Theorem 24 (Escape-State POMDP Dominance and Structural-Rupture Loss Separation):**
    (1) Extending closed-world terminal value `termClosed` with an explicit Escape action
        `termEscape b := max (termClosed b) (escapeVal b)` weakly dominates the closed-world
        Bellman DP at every horizon `r` and every belief state `b`.
    (2) Whenever `bellmanRecoveryVal termClosed ... r b < escapeVal b` (structural rupture),
        Escape-enabled recovery strictly outperforms the closed-world POMDP by at least
        `escapeVal b - V_closed(r, b) > 0`.
    (3) On an out-of-model structural rupture (`θ* ∉ Θ`) with `C_exp < L_qm ≤ L_sm`,
        a closed-world policy (ATMS or majority voting) certifying with probability
        `p_cert ∈ [0, 1]` and otherwise quarantining incurs expected loss
        `L_closed = p_cert * L_sm + (1 - p_cert) * L_qm`, whereas an escape detector
        escalating with probability `d ∈ (0, 1]` and otherwise quarantining incurs
        `L_escape = d * C_exp + (1 - d) * L_qm`, achieving exact strict loss reduction
        `L_closed - L_escape = d * (L_qm - C_exp) + p_cert * (L_sm - L_qm) > 0`. -/
theorem escape_state_dominates_closed_world_bellman {B Y : Type*} [Fintype Y]
    (termClosed escapeVal : B → Rat) (P_obs : B → Y → Rat) (nextB : B → Y → B) (c_p : Rat)
    (hProb : ∀ b y, 0 ≤ P_obs b y) :
    let termWithEscape : B → Rat := fun b => max (termClosed b) (escapeVal b)
    (∀ r b, bellmanRecoveryVal termClosed P_obs nextB c_p r b ≤
            bellmanRecoveryVal termWithEscape P_obs nextB c_p r b) ∧
    (∀ r b, bellmanRecoveryVal termClosed P_obs nextB c_p r b < escapeVal b →
      bellmanRecoveryVal termClosed P_obs nextB c_p r b <
      bellmanRecoveryVal termWithEscape P_obs nextB c_p r b) ∧
    (∀ (L_sm L_qm C_exp p_cert d : Rat),
      C_exp < L_qm → L_qm ≤ L_sm → 0 ≤ p_cert → 0 < d →
      let L_closed := p_cert * L_sm + (1 - p_cert) * L_qm
      let L_escape := d * C_exp + (1 - d) * L_qm
      L_closed - L_escape = d * (L_qm - C_exp) + p_cert * (L_sm - L_qm) ∧
      L_escape < L_closed) := by
  dsimp only
  set termWithEscape : B → Rat := fun b => max (termClosed b) (escapeVal b)
  have hDom := (bellman_recovery_monotone_in_budget P_obs nextB c_p hProb).1
    termClosed termWithEscape (fun b => le_max_left _ _)
  have hGeTerm : ∀ r b, termWithEscape b ≤ bellmanRecoveryVal termWithEscape P_obs nextB c_p r b := by
    intro r b
    cases r with
    | zero => exact le_refl _
    | succ r => exact le_max_left _ _
  refine ⟨hDom, ?_, ?_⟩
  · intro r b hLt
    have hEscLe : escapeVal b ≤ bellmanRecoveryVal termWithEscape P_obs nextB c_p r b :=
      le_trans (le_max_right _ _) (hGeTerm r b)
    exact lt_of_lt_of_le hLt hEscLe
  · intro L_sm L_qm C_exp p_cert d hCqm hQsm hp0 hdPos
    have hEq :
        (p_cert * L_sm + (1 - p_cert) * L_qm) - (d * C_exp + (1 - d) * L_qm) =
          d * (L_qm - C_exp) + p_cert * (L_sm - L_qm) := by ring
    have hTerm1 : 0 < d * (L_qm - C_exp) := mul_pos hdPos (sub_pos.mpr hCqm)
    have hTerm2 : 0 ≤ p_cert * (L_sm - L_qm) := mul_nonneg hp0 (sub_nonneg.mpr hQsm)
    exact ⟨hEq, by linarith⟩

/-- Guarded pointwise survival explicitly requires a nonempty consistent belief fiber,
    eliminating vacuous universal truth on empty fibers. -/
def GuardedPointwiseSurvival {S C : Type*} (B : S → Prop) (C_u : S → C → Prop) : Prop :=
  (∃ s, B s) ∧ PointwiseSurvival B C_u

/-- **Theorem 25 (Escape-State Vacuous-Universal Immunization):**
    (1) Unlike unguarded `PointwiseSurvival`, `GuardedPointwiseSurvival` is strictly FALSE
        on the empty belief fiber `fun _ => False` for EVERY certificate relation `C_u`.
    (2) Over any finite hypothesis family `H` and data stream `D`, guarded survival on
        `consistentFiber H D` strictly implies `classifyWithEscape H D ≠ none` (empty fibers
        force escape and can never emit a guarded survival certification).
    (3) On any nonempty belief fiber `∃ s, B s`, the strict witness hierarchy holds intact:
        `AuthorizedWitness B C_u G_u → CommonWitness B C_u → GuardedPointwiseSurvival B C_u`. -/
theorem escape_state_vacuous_universal_immunization {S C Obs : Type*} {m : Nat}
    (H : Fin m → (Obs → Bool)) (D : List (Obs × Bool))
    (B : S → Prop) (C_u G_u : S → C → Prop) :
    (¬ GuardedPointwiseSurvival (fun _ : S => False) C_u) ∧
    (∀ C_h : Fin m → C → Prop,
      GuardedPointwiseSurvival (fun i => i ∈ consistentFiber H D) C_h →
      classifyWithEscape H D ≠ none) ∧
    ((∃ s, B s) →
      (AuthorizedWitness B C_u G_u → CommonWitness B C_u) ∧
      (CommonWitness B C_u → GuardedPointwiseSurvival B C_u)) := by
  refine ⟨?_, ?_, ?_⟩
  · rintro ⟨⟨_, hs⟩, _⟩
    exact hs
  · intro C_h hGuard hNone
    have hSound := (vacuous_universal_hazard_and_escape (S := S) (C := C) H).2.1 D
    have hEmpty : consistentFiber H D = ∅ := hSound.2 hNone
    rcases hGuard.1 with ⟨i, hi⟩
    rw [hEmpty] at hi
    exact Finset.notMem_empty i hi
  · intro hNonempty
    refine ⟨authorized_implies_common B C_u G_u, fun hW =>
      ⟨hNonempty, common_implies_pointwise B C_u hW⟩⟩

end ActiveRecoveryPOMDP

/-! ## 8. Directed DAG Quarantine Min-Cut, Cascade Composition & Non-Submodularity -/

section QuarantineMinCutCascade

variable {V : Type*}

/-- **Theorem 26 (Weighted Blast-Radius Monotonicity Under Membrane Addition):**
    In any finite directed dependency graph with nonnegative node weights `w : V → Rat`,
    enlarging a quarantine cut (`Q₁ ⊆ Q₂`) monotonically contracts the exact reachable
    infected set (`Inf₂ ⊆ Inf₁`), monotonically lowers weighted blast radius
    `∑ v ∈ Inf₂, w v ≤ ∑ v ∈ Inf₁, w v`, and monotonically raises surviving verified weight
    `∑ v ∈ univ \ Inf₁, w v ≤ ∑ v ∈ univ \ Inf₂, w v`. -/
theorem weighted_blast_monotone_under_membrane_addition [Fintype V] [DecidableEq V]
    (edge Q₁ Q₂ : V → V → Prop) (A : V → Prop) (w : V → Rat)
    (hw : ∀ v, 0 ≤ w v)
    (hSub : ∀ u v, Q₁ u v → Q₂ u v)
    (Inf₁ Inf₂ : Finset V)
    (hInf₁ : ∀ v, v ∈ Inf₁ ↔ ∃ a, A a ∧ Propagates (ActiveEdge edge Q₁) a v)
    (hInf₂ : ∀ v, v ∈ Inf₂ ↔ ∃ a, A a ∧ Propagates (ActiveEdge edge Q₂) a v) :
    Inf₂ ⊆ Inf₁ ∧
    (∑ v ∈ Inf₂, w v) ≤ (∑ v ∈ Inf₁, w v) ∧
    (∑ v ∈ (Finset.univ \ Inf₁), w v) ≤ (∑ v ∈ (Finset.univ \ Inf₂), w v) := by
  have hSetSub : Inf₂ ⊆ Inf₁ := by
    intro v hv
    rw [hInf₁]
    rcases (hInf₂ v).mp hv with ⟨a, hAa, hPath⟩
    exact ⟨a, hAa, quarantine_monotone_blast_radius edge Q₁ Q₂ hSub a v hPath⟩
  have hBlastLe : (∑ v ∈ Inf₂, w v) ≤ (∑ v ∈ Inf₁, w v) :=
    Finset.sum_le_sum_of_subset_of_nonneg hSetSub (fun v _ _ => hw v)
  have hCompSub : Finset.univ \ Inf₁ ⊆ Finset.univ \ Inf₂ := by
    intro v hv
    simp only [Finset.mem_sdiff, Finset.mem_univ, true_and] at hv ⊢
    exact fun hv2 => hv (hSetSub hv2)
  have hSurvLe : (∑ v ∈ (Finset.univ \ Inf₁), w v) ≤ (∑ v ∈ (Finset.univ \ Inf₂), w v) :=
    Finset.sum_le_sum_of_subset_of_nonneg hCompSub (fun v _ _ => hw v)
  exact ⟨hSetSub, hBlastLe, hSurvLe⟩

/-- **Theorem 27 (Dual Multi-Membrane Union-Cut Composition):**
    Combining two quarantine membranes `Q₁ ∪ Q₂` satisfies both exact dual isolation laws:
    (1) Protected-domain union: if `Q₁` isolates `A` from `B₁` (via `Side₁`) and `Q₂`
        isolates `A` from `B₂` (via `Side₂`), then `Q₁ ∪ Q₂` isolates `A` from `B₁ ∪ B₂`
        (via `Side₁ ∩ Side₂`).
    (2) Multi-shock source union: if `Q₁` isolates `A₁` from `B` (via `Side₁`) and `Q₂`
        isolates `A₂` from `B` (via `Side₂`), then `Q₁ ∪ Q₂` isolates `A₁ ∪ A₂` from `B`
        (via `Side₁ ∪ Side₂`). -/
theorem multi_membrane_union_cut_separation (edge Q₁ Q₂ : V → V → Prop) :
    (∀ A B₁ B₂ Side₁ Side₂ : V → Prop,
      IsQuarantineMembrane edge Q₁ A B₁ Side₁ →
      IsQuarantineMembrane edge Q₂ A B₂ Side₂ →
      IsQuarantineMembrane edge (fun u v => Q₁ u v ∨ Q₂ u v)
        A (fun b => B₁ b ∨ B₂ b) (fun x => Side₁ x ∧ Side₂ x)) ∧
    (∀ A₁ A₂ B Side₁ Side₂ : V → Prop,
      IsQuarantineMembrane edge Q₁ A₁ B Side₁ →
      IsQuarantineMembrane edge Q₂ A₂ B Side₂ →
      IsQuarantineMembrane edge (fun u v => Q₁ u v ∨ Q₂ u v)
        (fun a => A₁ a ∨ A₂ a) B (fun x => Side₁ x ∨ Side₂ x)) := by
  constructor
  · intro A B₁ B₂ Side₁ Side₂ hM₁ hM₂
    refine ⟨fun a hAa => ⟨hM₁.1 a hAa, hM₂.1 a hAa⟩, ?_, ?_⟩
    · rintro b (hB₁ | hB₂) ⟨hS₁, hS₂⟩
      · exact hM₁.2.1 b hB₁ hS₁
      · exact hM₂.2.1 b hB₂ hS₂
    · intro u v ⟨hSu₁, hSu₂⟩ hNotSv hEdge
      by_cases hSv₁ : Side₁ v
      · have hNotSv₂ : ¬ Side₂ v := fun hSv₂ => hNotSv ⟨hSv₁, hSv₂⟩
        exact Or.inr (hM₂.2.2 u v hSu₂ hNotSv₂ hEdge)
      · exact Or.inl (hM₁.2.2 u v hSu₁ hSv₁ hEdge)
  · intro A₁ A₂ B Side₁ Side₂ hM₁ hM₂
    refine ⟨?_, ?_, ?_⟩
    · rintro a (hA₁ | hA₂)
      · exact Or.inl (hM₁.1 a hA₁)
      · exact Or.inr (hM₂.1 a hA₂)
    · rintro b hBb (hS₁ | hS₂)
      · exact hM₁.2.1 b hBb hS₁
      · exact hM₂.2.1 b hBb hS₂
    · intro u v hSu hNotSv hEdge
      have hNotSv₁ : ¬ Side₁ v := fun h => hNotSv (Or.inl h)
      have hNotSv₂ : ¬ Side₂ v := fun h => hNotSv (Or.inr h)
      rcases hSu with hSu₁ | hSu₂
      · exact Or.inl (hM₁.2.2 u v hSu₁ hNotSv₁ hEdge)
      · exact Or.inr (hM₂.2.2 u v hSu₂ hNotSv₂ hEdge)

/-- Diamond dependency DAG on `Fin 4`: `0 → 1`, `0 → 2`, `1 → 3`, `2 → 3`. -/
def diamondEdge (u v : Fin 4) : Prop :=
  (u = 0 ∧ v = 1) ∨ (u = 0 ∧ v = 2) ∨ (u = 1 ∧ v = 3) ∨ (u = 2 ∧ v = 3)

/-- **Theorem 28 (Strict Non-Submodularity of Multi-Membrane DAG Blast Reduction):**
    On the `4`-node diamond DAG `0 → 1, 0 → 2, 1 → 3, 2 → 3` with breached source `0`,
    cutting `e₁ = (1, 3)` alone leaves vertex `3` reachable via `0 → 2 → 3` (saving `0` nodes),
    cutting `e₂ = (2, 3)` alone leaves vertex `3` reachable via `0 → 1 → 3` (saving `0` nodes),
    whereas cutting both `{e₁, e₂}` isolates vertex `3` completely (saving `1` node).
    Thus marginal blast-radius reduction strictly increases under cut enlargement
    (`f({e₁, e₂}) - f({e₂}) = 1 > 0 = f({e₁}) - f(∅)`), refuting submodularity and
    explaining why single-edge greedy placement fails on diamond dependencies. -/
theorem quarantine_non_submodularity_diamond_witness :
    let Q₀ : Fin 4 → Fin 4 → Prop := fun _ _ => False
    let Q₁ : Fin 4 → Fin 4 → Prop := fun u v => u = 1 ∧ v = 3
    let Q₂ : Fin 4 → Fin 4 → Prop := fun u v => u = 2 ∧ v = 3
    let Q₁₂ : Fin 4 → Fin 4 → Prop := fun u v => Q₁ u v ∨ Q₂ u v
    (∀ v : Fin 4, Propagates (ActiveEdge diamondEdge Q₀) 0 v) ∧
    (∀ v : Fin 4, Propagates (ActiveEdge diamondEdge Q₁) 0 v) ∧
    (∀ v : Fin 4, Propagates (ActiveEdge diamondEdge Q₂) 0 v) ∧
    (¬ Propagates (ActiveEdge diamondEdge Q₁₂) 0 3) ∧
    (∀ v : Fin 4, v ≠ 3 → Propagates (ActiveEdge diamondEdge Q₁₂) 0 v) := by
  dsimp only
  set Q₀ : Fin 4 → Fin 4 → Prop := fun _ _ => False
  set Q₁ : Fin 4 → Fin 4 → Prop := fun u v => u = 1 ∧ v = 3
  set Q₂ : Fin 4 → Fin 4 → Prop := fun u v => u = 2 ∧ v = 3
  set Q₁₂ : Fin 4 → Fin 4 → Prop := fun u v => Q₁ u v ∨ Q₂ u v
  have step : ∀ {Q : Fin 4 → Fin 4 → Prop} {u v : Fin 4},
      diamondEdge u v → ¬ Q u v → Propagates (ActiveEdge diamondEdge Q) u v :=
    fun hE hQ => Relation.ReflTransGen.single ⟨hE, hQ⟩
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · intro v
    fin_cases v
    · exact Relation.ReflTransGen.refl
    · exact step (Or.inl ⟨rfl, rfl⟩) (by simp [Q₀])
    · exact step (Or.inr (Or.inl ⟨rfl, rfl⟩)) (by simp [Q₀])
    · exact Relation.ReflTransGen.trans
        (step (Or.inl ⟨rfl, rfl⟩) (by simp [Q₀]))
        (step (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩))) (by simp [Q₀]))
  · intro v
    fin_cases v
    · exact Relation.ReflTransGen.refl
    · exact step (Or.inl ⟨rfl, rfl⟩) (by simp [Q₁])
    · exact step (Or.inr (Or.inl ⟨rfl, rfl⟩)) (by simp [Q₁])
    · exact Relation.ReflTransGen.trans
        (step (Or.inr (Or.inl ⟨rfl, rfl⟩)) (by simp [Q₁]))
        (step (Or.inr (Or.inr (Or.inr ⟨rfl, rfl⟩))) (by simp [Q₁]))
  · intro v
    fin_cases v
    · exact Relation.ReflTransGen.refl
    · exact step (Or.inl ⟨rfl, rfl⟩) (by simp [Q₂])
    · exact step (Or.inr (Or.inl ⟨rfl, rfl⟩)) (by simp [Q₂])
    · exact Relation.ReflTransGen.trans
        (step (Or.inl ⟨rfl, rfl⟩) (by simp [Q₂]))
        (step (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩))) (by simp [Q₂]))
  · have hMem : IsQuarantineMembrane diamondEdge Q₁₂ (fun x => x = 0) (fun x => x = 3)
        (fun x => x ≠ 3) := by
      refine ⟨by intro a ha; subst ha; decide, by intro b hb; subst hb; decide, ?_⟩
      intro u v _ hNotSv hEdge
      have hv3 : v = 3 := by
        by_contra hNe
        exact hNotSv hNe
      subst hv3
      rcases hEdge with ⟨_, h⟩ | ⟨_, h⟩ | ⟨hu1, _⟩ | ⟨hu2, _⟩
      · exact absurd h (by decide)
      · exact absurd h (by decide)
      · exact Or.inl ⟨hu1, rfl⟩
      · exact Or.inr ⟨hu2, rfl⟩
    exact quarantine_membrane_blocks_propagation diamondEdge Q₁₂
      (fun x => x = 0) (fun x => x = 3) (fun x => x ≠ 3) hMem 0 3 rfl rfl
  · intro v hv
    fin_cases v
    · exact Relation.ReflTransGen.refl
    · exact step (Or.inl ⟨rfl, rfl⟩) (by simp [Q₁₂, Q₁, Q₂])
    · exact step (Or.inr (Or.inl ⟨rfl, rfl⟩)) (by simp [Q₁₂, Q₁, Q₂])
    · exact absurd rfl hv

/-- **Theorem 29 (Authorized-Witness Closure Under Quarantine Membranes):**
    Suppose quarantine membrane `Q` isolates breached upstream region `A` from protected
    dependency domain `B` (via closure `Side`). Let belief states `s ∈ Belief` preserve
    every unreached dependency (`∀ u, (¬ ∃ a, A a ∧ Propagates (ActiveEdge edge Q) a u) →
    live s u`). Then any authorized certificate `c` whose positive dependency support lies
    inside `B` (`∀ u, supp c u → B u`) remains a valid `AuthorizedWitness` across the entire
    quarantined belief fiber, unifying positive-support witnesses with structural membranes. -/
theorem authorized_witness_closure_under_quarantine {S C : Type*}
    (edge Q : V → V → Prop) (A B Side : V → Prop)
    (hMem : IsQuarantineMembrane edge Q A B Side)
    (Belief : S → Prop) (supp : C → V → Prop) (live : S → V → Prop) (G_u : S → C → Prop)
    (hQuarLive : ∀ s, Belief s → ∀ u,
      (¬ ∃ a, A a ∧ Propagates (ActiveEdge edge Q) a u) → live s u)
    (c : C) (hSupp : ∀ u, supp c u → B u) (hAuth : ∀ s, Belief s → G_u s c) :
    AuthorizedWitness Belief (fun s c' => ∀ u, supp c' u → live s u) G_u := by
  refine ⟨c, fun s hs => ⟨fun u hu => ?_, hAuth s hs⟩⟩
  apply hQuarLive s hs u
  rintro ⟨a, hAa, hProp⟩
  exact quarantine_membrane_blocks_propagation edge Q A B Side hMem a u hAa (hSupp u hu) hProp

end QuarantineMinCutCascade

end Noetarium.Semantics.MortalInvariants

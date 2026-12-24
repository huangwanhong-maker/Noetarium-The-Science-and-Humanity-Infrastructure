import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Fin.VecNotation
import Mathlib.Data.Rat.Defs
import Mathlib.Data.Rat.Lemmas
import Mathlib.Tactic
import Noetarium.Semantics.OpenCIC
import Noetarium.Semantics.ClaimVitality
import Noetarium.Semantics.AIScienceVerification
import Noetarium.Category.RevisionRights
import Noetarium.Category.ClosureLattice
import Noetarium.Social.SocialFact
import Noetarium.Social.CoemergentEvaluation
import Noetarium.Social.HumanistGovernance
import Noetarium.Social.LegalInterpretationFibers
import Noetarium.Field.HorizonEntrenchment

/-!
# Noetarium.Semantics.OpenFormalismsSynthesis

Faithful (`F2`) integrative cross-module synthesis for Paper P19 (*Evolving Science Through
Open Self-Evolving Languages: Verification, Co-Emergent Evaluation, and Humanist Formalism
Evolution*; Wave 7; ADR 0248), composing the formally verified foundations of Waves 1--6:

1. **`OpenCIC` + `ClaimVitality` Composition (Theorems 1--3):**
   - Exact bridge from `OpenCIC.MaintainedStage` to `ClaimVitality.UncertainStage Rat`
     proving two-stage backward `wpChain` coincides with `OpenCIC.composeStage`
     (`maintainedStage_to_uncertainStage_wp_exact`).
   - Joint bitemporal anti-hindsight monotonicity, permanent kernel validity, and
     minimal-cut absorption (`bitemporal_vitality_cut_dominance`).
   - Backward-over-forward quantitative accuracy transport coupled with heavy-tailed Lindy
     upkeep divergence (`affine_chain_preserves_vitality_lindy_budget`).

2. **P19 Theorem 1: Common-World Rectangular-Uncertainty Policy Comparison & Stage-3 vs.
   Stage-4 Minimax Dominance (Theorems 4--7):**
   - Exact terminal leaf bounds and endpoint attainment (`rect_leaf_exact_bounds`).
   - Arbitrary finite-horizon inductive rectangular-uncertainty decision tree `RectGameTree`
     over rational row polytopes (`K_{ha} = conv(verts_{ha})`): proves joint DP soundness,
     exact rational witness attainment for both `L(h, p, q)` and `U(h, p, q)`, exact zero
     cancellation on equal-continuation unknown subtrees, and the P19 3-protocol laboratory
     tightness witness `3/20` vs. `[-1/4, 11/20]`
     (`rect_common_world_joint_dp_sound_and_tight`).
   - Non-rectangular shared-mechanism countermodel showing rectangular relaxation encloses
     the exact `0` tie inside `[-1, 1]` (`nonrectangular_shared_mechanism_looseness_witness`).
   - Stage-4 trans-boundary minimax dominance over Stage-3 zero-channel endogenous evaluation
     coupled with `CoemergentEvaluation` critical audit drift above `q_c = 3 - 2√2`
     (`stage4_transboundary_minimax_dominates_stage3_endogenous`).

3. **`RevisionRights` + `HumanistGovernance` + `LegalInterpretationFibers` Compatibility
   (Theorems 8--10):**
   - Odd-triangle frustration excludes *deterministic* `C₃`-equivariant selectors while
     admitting a `C₃`-equivariant fair lottery (`fair_lottery_is_c3_equivariant`), so
     institutional authority enters by normative choice while `ImmutableStanding` preserves
     protected human standing across arbitrary amendment chains
     (`symmetric_frustration_excludes_deterministic_symmetric_selector`).
   - Plural standing (`dim ≥ 2`), petition-vs.-veto agenda separation, and non-sovereignty of
     automated legal fiber proposals (`plural_standing_and_legal_fiber_block_scalar_sovereignty`).
   - Genuine commutation of admissibility-preserving revision maps `List.map rev` with
     excluded-evidence isolation `admissibleFilter`, coupled with decision invariance and
     local second-preimage collision-resistant pruning detection
     (`revision_and_excluded_evidence_isolation_commute`).

4. **`OpenCIC` + `AIScienceVerification` Genuine Cross-Module Coupling & Stratified Succession
   (Theorems 11--14):**
   - Genuinely coupled cross-module theorem where `OpenCIC.composeStage` backward-certified
     domains discharge `AIScienceVerification.RobustInclusion` preconditions and certify
     exact 3-stage physical-world error bounds (`openCIC_backward_domain_certifies_robust_contract_chain`).
   - Three-Stratum stability-depth monotonicity preserving `OpenCIC` conservative kernel
     succession (`three_stratum_horizon_preserves_openCIC_succession`).
   - Horn sublattice closure, DAG upstream entrenchment dominance, and Vol V shared-cause
     migration reversal (`shared_cause_reversal_and_horn_closure_compatibility`).
   - Four-pillar iterated rollout safety joined with multiplicative absorbing ruin and
     survival-constrained probing shrinkage (`four_pillar_and_entrenchment_guard_survival`).

5. **End-to-End `SynthesisCertificate` Composing Registers `R`, `M`, and Non-Writable
   Register `O` (Theorems 14--16):**
   - Defines `SynthesisCertificate` integrating `OpenCIC` bitemporal currency,
     `ClaimVitality` minimal cuts, `ClosureLattice` five-axis Horn compliance, and
     `HumanistGovernance` non-writable Register-`O` standing.
   - Proves kernel permanence and anti-hindsight replay isolation
     (`synthesisCertificate_preserves_kernel_and_anti_hindsight`), iterated amendment
     preservation forbidding Register-`O` overwrite
     (`synthesisCertificate_amendment_chain_forbids_registerO_overwrite`), and lattice
     meet/join plus minimal-cut absorption stability
     (`synthesisCertificate_meet_join_and_cut_stability`).
-/

open scoped BigOperators

namespace Noetarium.Semantics.OpenFormalismsSynthesis

open Noetarium.Semantics.OpenCIC
open Noetarium.Semantics.ClaimVitality
open Noetarium.Semantics.AIScienceVerification
open Noetarium.Category.RevisionRights
open Noetarium.Category.ClosureLattice
open Noetarium.Social
open Noetarium.Social.CoemergentEvaluation
open Noetarium.Social.HumanistGovernance
open Noetarium.Social.LegalInterpretationFibers
open Noetarium.Field.HorizonEntrenchment

/-! ## Section 1: `OpenCIC` + `ClaimVitality` Composition -/

section OpenCICVitalityBridge

/-- Embed an `OpenCIC.MaintainedStage` as a `ClaimVitality.UncertainStage Rat` whose
    nondeterministic transition relation captures the exact `eps`-ball around `s.model x`. -/
def toUncertainStage (s : MaintainedStage) : UncertainStage Rat where
  dom := s.dom
  step := fun x y => |y - s.model x| ≤ s.bound.eps

/-- **Theorem 1 (`OpenCIC`--`ClaimVitality` Backward Weakest-Precondition Bridge):**
    For any two maintained stages `c₁, c₂`, the exact two-stage backward weakest precondition
    `wpChain [toUncertainStage c₁, toUncertainStage c₂]` (and equivalently `DirectSafe`) holds
    at `x` iff `x` lies in the `OpenCIC.composeStage c₂ c₁` certified domain. -/
theorem maintainedStage_to_uncertainStage_wp_exact
    (c₁ c₂ : MaintainedStage) (x : Rat) :
    (wpChain [toUncertainStage c₁, toUncertainStage c₂] (fun _ => True) x ↔
      (composeStage c₂ c₁).dom x) ∧
    (DirectSafe [toUncertainStage c₁, toUncertainStage c₂] x ↔
      (composeStage c₂ c₁).dom x) := by
  have hWp :
      wpChain [toUncertainStage c₁, toUncertainStage c₂] (fun _ => True) x ↔
        (composeStage c₂ c₁).dom x := by
    simp [wpChain, wp, toUncertainStage, composeStage]
  refine ⟨hWp, ?_⟩
  rw [← wpChain_iff_directSafe]
  exact hWp

/-- Cut-monitored bitemporal vitality: a claim is operationally vital at `(t_eff, t_obs)`
    when it is bitemporally valid in `OpenCIC` and no failure cut in `cuts` is triggered. -/
def CutMonitoredVital {Id PropType : Type*}
    (cert : PermanentCert Id PropType) (ledger : Ledger Id)
    (t_eff t_obs : Rat) (bad : Id → Prop) (cuts : List (List Id)) : Prop :=
  validAt cert ledger t_eff t_obs ∧ ¬ FamilyTriggered bad cuts

/-- **Theorem 2 (Bitemporal Vitality + Minimal-Cut Absorption Dominance):**
    Combining `OpenCIC` bitemporal anti-hindsight with `ClaimVitality` minimal-cut absorption:
    (1) adding a redundant superset cut `D₁ ⊆ D₂` never alters `CutMonitoredVital`;
    (2) advancing observation cutoff `t_obs₁ ≤ t_obs₂` monotonically preserves non-lapse
        (`CutMonitoredVital` at `t_obs₂` implies `CutMonitoredVital` at `t_obs₁`);
    (3) any vital snapshot certifies permanent immutable kernel validity `cert.kernelValid`. -/
theorem bitemporal_vitality_cut_dominance {Id PropType : Type*}
    (cert : PermanentCert Id PropType) (ledger : Ledger Id)
    (t_eff t_obs₁ t_obs₂ : Rat) (hLe : t_obs₁ ≤ t_obs₂)
    (bad : Id → Prop) (cuts : List (List Id)) (D₁ D₂ : List Id)
    (hMem : D₁ ∈ cuts) (hSub : ∀ i ∈ D₁, i ∈ D₂) :
    (CutMonitoredVital cert ledger t_eff t_obs₂ bad (D₂ :: cuts) ↔
      CutMonitoredVital cert ledger t_eff t_obs₂ bad cuts) ∧
    (CutMonitoredVital cert ledger t_eff t_obs₂ bad cuts →
      CutMonitoredVital cert ledger t_eff t_obs₁ bad cuts ∧ cert.kernelValid) := by
  have hAbs := minimalCut_absorption bad cuts D₁ D₂ hMem hSub
  have hAnti := anti_hindsight_monotone cert ledger t_eff t_obs₁ t_obs₂ hLe
  constructor
  · unfold CutMonitoredVital
    rw [hAbs]
  · rintro ⟨hVal₂, hNoCut⟩
    have hVal₁ : validAt cert ledger t_eff t_obs₁ := hAnti.2.2.1 hVal₂
    have hPerm := cert_permanence cert ledger ledger t_eff t_obs₂ t_eff t_obs₁ hVal₂
    exact ⟨⟨hVal₁, hNoCut⟩, hPerm.1⟩

/-- **Theorem 3 (Affine Accuracy Transport + Lindy Non-Abandonment Composition):**
    Across a three-stage quantitative pipeline `c₁, c₂, c₃` with `c₂.bound.lip`-Lipschitz
    middle stage, backward certification strictly contains forward-compressed certification,
    guarantees exact rational enclosure transport across the first two stages, and pairs with
    unbounded heavy-tailed Lindy upkeep value so bounded loss alone never justifies stopping
    external currency audits. -/
theorem affine_chain_preserves_vitality_lindy_budget
    (c₁ c₂ c₃ : MaintainedStage) (f' g' : Rat → Rat) (x : Rat)
    (hLip₂ : ∀ y₁ y₂ : Rat, |c₂.model y₁ - c₂.model y₂| ≤ c₂.bound.lip * |y₁ - y₂|)
    (hFwd : (composeStage c₃ (composeStage c₂ c₁)).dom x)
    (hf : |c₁.model x - f' x| ≤ c₁.bound.eps)
    (hg : ∀ y : Rat, c₂.dom y → |c₂.model y - g' y| ≤ c₂.bound.eps)
    (M : Nat) :
    (composeStage (composeStage c₃ c₂) c₁).dom x ∧
    |c₂.model (c₁.model x) - g' (f' x)| ≤ (affineComp c₂.bound c₁.bound).eps ∧
    ∃ T : Nat, (M : Rat) ≤ tailGapSum lindyLoss T := by
  have hBack : (composeStage (composeStage c₃ c₂) c₁).dom x :=
    composeStage_dom_subset c₁ c₂ c₃ hLip₂ x hFwd
  have hBall : ∀ y : Rat, |y - c₁.model x| ≤ c₁.bound.eps → c₂.dom y :=
    hFwd.1.2
  have hErr : |c₂.model (c₁.model x) - g' (f' x)| ≤ (affineComp c₂.bound c₁.bound).eps :=
    affine_transport_sound c₁.model f' c₂.model g' c₂.dom c₁.bound c₂.bound x hf hBall hg hLip₂
  exact ⟨hBack, hErr, lindyLoss_tailGapSum_unbounded M⟩

end OpenCICVitalityBridge

/-! ## Section 2: P19 Theorem 1 — Common-World Rectangular-Uncertainty Policy Comparator -/

section RectangularUncertaintyComparator

/-- Exact terminal lower bound `L(t, p, q) = min((p - q) * lo, (p - q) * hi)` (P19 Eq. 19.2). -/
def rectLeafLower (lo hi p q : ℚ) : ℚ :=
  min ((p - q) * lo) ((p - q) * hi)

/-- Exact terminal upper bound `U(t, p, q) = max((p - q) * lo, (p - q) * hi)`. -/
def rectLeafUpper (lo hi p q : ℚ) : ℚ :=
  max ((p - q) * lo) ((p - q) * hi)

/-- **Theorem 4 (Exact Terminal Leaf Bounds & Endpoint Attainment, P19 Eq. 19.2):**
    For every terminal mean `r ∈ [lo, hi]` and path masses `p, q : ℚ`, the weighted difference
    `p * r - q * r` lies inside `[rectLeafLower lo hi p q, rectLeafUpper lo hi p q]`, and
    both endpoints are attained by explicit rational witnesses in `[lo, hi]`. -/
theorem rect_leaf_exact_bounds (lo hi p q : ℚ) (hle : lo ≤ hi) :
    (∀ r : ℚ, lo ≤ r → r ≤ hi →
      rectLeafLower lo hi p q ≤ p * r - q * r ∧ p * r - q * r ≤ rectLeafUpper lo hi p q) ∧
    (∃ rMin : ℚ, lo ≤ rMin ∧ rMin ≤ hi ∧ p * rMin - q * rMin = rectLeafLower lo hi p q) ∧
    (∃ rMax : ℚ, lo ≤ rMax ∧ rMax ≤ hi ∧ p * rMax - q * rMax = rectLeafUpper lo hi p q) := by
  have hSub : ∀ r : ℚ, p * r - q * r = (p - q) * r := fun r => by ring
  refine ⟨?_, ?_, ?_⟩
  · intro r hlo hhi
    rw [hSub]
    unfold rectLeafLower rectLeafUpper
    by_cases hpq : 0 ≤ p - q
    · have h1 : (p - q) * lo ≤ (p - q) * r := mul_le_mul_of_nonneg_left hlo hpq
      have h2 : (p - q) * r ≤ (p - q) * hi := mul_le_mul_of_nonneg_left hhi hpq
      exact ⟨le_trans (min_le_left _ _) h1, le_trans h2 (le_max_right _ _)⟩
    · have hneg : p - q ≤ 0 := le_of_not_ge hpq
      have h1 : (p - q) * hi ≤ (p - q) * r := mul_le_mul_of_nonpos_left hhi hneg
      have h2 : (p - q) * r ≤ (p - q) * lo := mul_le_mul_of_nonpos_left hlo hneg
      exact ⟨le_trans (min_le_right _ _) h1, le_trans h2 (le_max_left _ _)⟩
  · unfold rectLeafLower
    by_cases hpq : 0 ≤ p - q
    · refine ⟨lo, le_rfl, hle, ?_⟩
      rw [hSub, min_eq_left (mul_le_mul_of_nonneg_left hle hpq)]
    · have hneg : p - q ≤ 0 := le_of_not_ge hpq
      refine ⟨hi, hle, le_rfl, ?_⟩
      rw [hSub, min_eq_right (mul_le_mul_of_nonpos_left hle hneg)]
  · unfold rectLeafUpper
    by_cases hpq : 0 ≤ p - q
    · refine ⟨hi, hle, le_rfl, ?_⟩
      rw [hSub, max_eq_right (mul_le_mul_of_nonneg_left hle hpq)]
    · have hneg : p - q ≤ 0 := le_of_not_ge hpq
      refine ⟨lo, le_rfl, hle, ?_⟩
      rw [hSub, max_eq_left (mul_le_mul_of_nonpos_left hle hneg)]

/-- Minimum value of a function on nonempty finite index set `Fin (m + 1)`. -/
def finMin {m : Nat} (f : Fin (m + 1) → ℚ) : ℚ :=
  Finset.univ.inf' Finset.univ_nonempty f

/-- Maximum value of a function on nonempty finite index set `Fin (m + 1)`. -/
def finMax {m : Nat} (f : Fin (m + 1) → ℚ) : ℚ :=
  Finset.univ.sup' Finset.univ_nonempty f

private lemma finMin_le {m : Nat} (f : Fin (m + 1) → ℚ) (j : Fin (m + 1)) :
    finMin f ≤ f j :=
  Finset.inf'_le f (Finset.mem_univ j)

private lemma le_finMax {m : Nat} (f : Fin (m + 1) → ℚ) (j : Fin (m + 1)) :
    f j ≤ finMax f :=
  Finset.le_sup' f (Finset.mem_univ j)

private lemma exists_finMin {m : Nat} (f : Fin (m + 1) → ℚ) :
    ∃ j : Fin (m + 1), f j = finMin f := by
  obtain ⟨j, _, hj⟩ := Finset.exists_mem_eq_inf' Finset.univ_nonempty f
  exact ⟨j, hj.symm⟩

private lemma exists_finMax {m : Nat} (f : Fin (m + 1) → ℚ) :
    ∃ j : Fin (m + 1), f j = finMax f := by
  obtain ⟨j, _, hj⟩ := Finset.exists_mem_eq_sup' Finset.univ_nonempty f
  exact ⟨j, hj.symm⟩

/-- Point-mass (pure-vertex) probability distribution on `Fin (m + 1)`. -/
def pointMass {m : Nat} (j₀ : Fin (m + 1)) : Fin (m + 1) → ℚ :=
  fun j => if j = j₀ then 1 else 0

private lemma pointMass_isProbDist {m : Nat} (j₀ : Fin (m + 1)) :
    IsProbDist (pointMass j₀) := by
  constructor
  · intro j
    unfold pointMass
    split_ifs <;> norm_num
  · unfold pointMass
    simp

/-- Convex combination of `m + 1` probability rows weighted by `α : Fin (m + 1) → ℚ`. -/
def convexRow {nY m : Nat} (verts : Fin (m + 1) → (Fin nY → ℚ))
    (α : Fin (m + 1) → ℚ) : Fin nY → ℚ :=
  fun y => ∑ j : Fin (m + 1), α j * verts j y

private lemma convexRow_isProbDist {nY m : Nat} (verts : Fin (m + 1) → (Fin nY → ℚ))
    (hVerts : ∀ j, IsProbDist (verts j))
    (α : Fin (m + 1) → ℚ) (hα : IsProbDist α) :
    IsProbDist (convexRow verts α) := by
  constructor
  · intro y
    unfold convexRow
    exact Finset.sum_nonneg fun j _ => mul_nonneg (hα.1 j) ((hVerts j).1 y)
  · unfold convexRow
    rw [Finset.sum_comm]
    calc
      ∑ j : Fin (m + 1), ∑ y : Fin nY, α j * verts j y
          = ∑ j : Fin (m + 1), α j * ∑ y : Fin nY, verts j y := by
              refine Finset.sum_congr rfl fun j _ => ?_
              rw [← Finset.mul_sum]
      _ = ∑ j : Fin (m + 1), α j * 1 := by
              refine Finset.sum_congr rfl fun j _ => ?_
              rw [(hVerts j).2]
      _ = ∑ j : Fin (m + 1), α j := by simp
      _ = 1 := hα.2

private lemma convexRow_pointMass {nY m : Nat} (verts : Fin (m + 1) → (Fin nY → ℚ))
    (j₀ : Fin (m + 1)) :
    convexRow verts (pointMass j₀) = verts j₀ := by
  funext y
  unfold convexRow pointMass
  simp

/-- Finite-horizon rectangular-uncertainty inquiry tree comparing two frozen policies `π` and `σ`
    over nonempty rational vertex polytopes `K_{ha} = conv(verts a)` and terminal intervals
    `[lo, hi]` (P19 Section 2). -/
inductive RectGameTree : Type where
  | leaf (lo hi : ℚ) (hle : lo ≤ hi) : RectGameTree
  | node (nA nY m : Nat)
         (piPol sigmaPol : Fin nA → ℚ)
         (hPi : IsProbDist piPol)
         (hSigma : IsProbDist sigmaPol)
         (verts : Fin nA → Fin (m + 1) → (Fin nY → ℚ))
         (hVerts : ∀ a j, IsProbDist (verts a j))
         (children : Fin nA → Fin nY → RectGameTree) : RectGameTree

/-- An admissible common world `w` instantiating one terminal mean in `[lo, hi]` at each leaf
    and one convex-hull response row in `conv(verts a)` at each history-action pair `(h, a)`. -/
def AdmissibleWorld : RectGameTree → Type
  | .leaf lo hi _ => { r : ℚ // lo ≤ r ∧ r ≤ hi }
  | .node nA nY m _ _ _ _ _ _ children =>
      (Fin nA → { α : Fin (m + 1) → ℚ // IsProbDist α }) ×
      (∀ (a : Fin nA) (y : Fin nY), AdmissibleWorld (children a y))

/-- Conditional expected value `V_w^π(t)` of policy `π` in common world `w`. -/
def evalWorldPi : (t : RectGameTree) → AdmissibleWorld t → ℚ
  | .leaf _ _ _, r => r.val
  | .node nA nY _ piPol _ _ _ verts _ children, ⟨alphas, sub⟩ =>
      ∑ a : Fin nA, piPol a *
        ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
          evalWorldPi (children a y) (sub a y)

/-- Conditional expected value `V_w^σ(t)` of comparator policy `σ` in common world `w`. -/
def evalWorldSigma : (t : RectGameTree) → AdmissibleWorld t → ℚ
  | .leaf _ _ _, r => r.val
  | .node nA nY _ _ sigmaPol _ _ verts _ children, ⟨alphas, sub⟩ =>
      ∑ a : Fin nA, sigmaPol a *
        ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
          evalWorldSigma (children a y) (sub a y)

/-- Exact lower joint DP recursion `L(h, p, q)` of P19 Theorem 1 (Eqs. 19.2--19.3). -/
def rectDP_L : RectGameTree → ℚ → ℚ → ℚ
  | .leaf lo hi _, p, q => rectLeafLower lo hi p q
  | .node nA nY _ piPol sigmaPol _ _ verts _ children, p, q =>
      ∑ a : Fin nA,
        finMin (fun j => ∑ y : Fin nY,
          verts a j y * rectDP_L (children a y) (p * piPol a) (q * sigmaPol a))

/-- Exact upper joint DP recursion `U(h, p, q)` of P19 Theorem 1 (Eqs. 19.2--19.3). -/
def rectDP_U : RectGameTree → ℚ → ℚ → ℚ
  | .leaf lo hi _, p, q => rectLeafUpper lo hi p q
  | .node nA nY _ piPol sigmaPol _ _ verts _ children, p, q =>
      ∑ a : Fin nA,
        finMax (fun j => ∑ y : Fin nY,
          verts a j y * rectDP_U (children a y) (p * piPol a) (q * sigmaPol a))

/-- Helper expansion relating `p * V_w^π - q * V_w^σ` at an internal node to its children. -/
private lemma evalWorld_diff_node
    (nA nY m : Nat)
    (piPol sigmaPol : Fin nA → ℚ)
    (hPi : IsProbDist piPol) (hSigma : IsProbDist sigmaPol)
    (verts : Fin nA → Fin (m + 1) → (Fin nY → ℚ))
    (hVerts : ∀ a j, IsProbDist (verts a j))
    (children : Fin nA → Fin nY → RectGameTree)
    (alphas : Fin nA → { α : Fin (m + 1) → ℚ // IsProbDist α })
    (sub : ∀ (a : Fin nA) (y : Fin nY), AdmissibleWorld (children a y))
    (p q : ℚ) :
    p * evalWorldPi (.node nA nY m piPol sigmaPol hPi hSigma verts hVerts children) ⟨alphas, sub⟩ -
      q * evalWorldSigma (.node nA nY m piPol sigmaPol hPi hSigma verts hVerts children) ⟨alphas, sub⟩ =
    ∑ a : Fin nA, ∑ y : Fin nY,
      convexRow (verts a) (alphas a).val y *
        ((p * piPol a) * evalWorldPi (children a y) (sub a y) -
         (q * sigmaPol a) * evalWorldSigma (children a y) (sub a y)) := by
  simp only [evalWorldPi, evalWorldSigma, Finset.mul_sum, ← Finset.sum_sub_distrib]
  refine Finset.sum_congr rfl fun a _ => ?_
  refine Finset.sum_congr rfl fun y _ => by ring

/-- **Theorem 5 (P19 Theorem 1 — Common-World Rectangular-Uncertainty Joint DP Soundness &
    Exact Witness Attainment):**
    For EVERY finite-horizon rectangular-uncertainty inquiry tree `t` over rational vertex
    polytopes and EVERY nonnegative mass pair `p, q ≥ 0`:
    (1) Every admissible common world `w` satisfies
        `rectDP_L t p q ≤ p * V_w^π(t) - q * V_w^σ(t) ≤ rectDP_U t p q`.
    (2) Both `rectDP_L t p q` and `rectDP_U t p q` are attained exactly by explicit
        admissible rational witness worlds `wMin, wMax : AdmissibleWorld t`. -/
theorem rect_common_world_joint_dp_sound_and_tight (t : RectGameTree) :
    ∀ p q : ℚ, 0 ≤ p → 0 ≤ q →
      (∀ w : AdmissibleWorld t,
        rectDP_L t p q ≤ p * evalWorldPi t w - q * evalWorldSigma t w ∧
        p * evalWorldPi t w - q * evalWorldSigma t w ≤ rectDP_U t p q) ∧
      (∃ wMin : AdmissibleWorld t,
        p * evalWorldPi t wMin - q * evalWorldSigma t wMin = rectDP_L t p q) ∧
      (∃ wMax : AdmissibleWorld t,
        p * evalWorldPi t wMax - q * evalWorldSigma t wMax = rectDP_U t p q) := by
  induction t with
  | leaf lo hi hle =>
    intro p q _ _
    have hLeaf := rect_leaf_exact_bounds lo hi p q hle
    refine ⟨?_, ?_, ?_⟩
    · intro r
      exact hLeaf.1 r.val r.property.1 r.property.2
    · rcases hLeaf.2.1 with ⟨rMin, hlo, hhi, hEq⟩
      exact ⟨⟨rMin, hlo, hhi⟩, hEq⟩
    · rcases hLeaf.2.2 with ⟨rMax, hlo, hhi, hEq⟩
      exact ⟨⟨rMax, hlo, hhi⟩, hEq⟩
  | node nA nY m piPol sigmaPol hPi hSigma verts hVerts children ih =>
    intro p q hp hq
    have hChild : ∀ (a : Fin nA) (y : Fin nY),
        (∀ w, rectDP_L (children a y) (p * piPol a) (q * sigmaPol a) ≤
                (p * piPol a) * evalWorldPi (children a y) w -
                  (q * sigmaPol a) * evalWorldSigma (children a y) w ∧
              (p * piPol a) * evalWorldPi (children a y) w -
                  (q * sigmaPol a) * evalWorldSigma (children a y) w ≤
                rectDP_U (children a y) (p * piPol a) (q * sigmaPol a)) ∧
        (∃ wMin, (p * piPol a) * evalWorldPi (children a y) wMin -
                   (q * sigmaPol a) * evalWorldSigma (children a y) wMin =
                 rectDP_L (children a y) (p * piPol a) (q * sigmaPol a)) ∧
        (∃ wMax, (p * piPol a) * evalWorldPi (children a y) wMax -
                   (q * sigmaPol a) * evalWorldSigma (children a y) wMax =
                 rectDP_U (children a y) (p * piPol a) (q * sigmaPol a)) :=
      fun a y => ih a y (p * piPol a) (q * sigmaPol a)
        (mul_nonneg hp (hPi.1 a)) (mul_nonneg hq (hSigma.1 a))
    refine ⟨?_, ?_, ?_⟩
    · rintro ⟨alphas, sub⟩
      rw [evalWorld_diff_node]
      constructor
      · unfold rectDP_L
        refine Finset.sum_le_sum fun a _ => ?_
        have hRowProb : IsProbDist (convexRow (verts a) (alphas a).val) :=
          convexRow_isProbDist (verts a) (hVerts a) (alphas a).val (alphas a).property
        have hStep1 :
            ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
                rectDP_L (children a y) (p * piPol a) (q * sigmaPol a) ≤
            ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
                ((p * piPol a) * evalWorldPi (children a y) (sub a y) -
                 (q * sigmaPol a) * evalWorldSigma (children a y) (sub a y)) := by
          refine Finset.sum_le_sum fun y _ =>
            mul_le_mul_of_nonneg_left ((hChild a y).1 (sub a y)).1 (hRowProb.1 y)
        have hStep0 :
            finMin (fun j => ∑ y : Fin nY,
              verts a j y * rectDP_L (children a y) (p * piPol a) (q * sigmaPol a)) ≤
            ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
              rectDP_L (children a y) (p * piPol a) (q * sigmaPol a) := by
          have hSwap :
              ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
                rectDP_L (children a y) (p * piPol a) (q * sigmaPol a) =
              ∑ j : Fin (m + 1), (alphas a).val j *
                (∑ y : Fin nY, verts a j y *
                  rectDP_L (children a y) (p * piPol a) (q * sigmaPol a)) := by
            unfold convexRow
            simp_rw [Finset.sum_mul]
            rw [Finset.sum_comm]
            refine Finset.sum_congr rfl fun j _ => ?_
            rw [Finset.mul_sum]
            refine Finset.sum_congr rfl fun y _ => by ring
          rw [hSwap]
          calc
            finMin (fun j => ∑ y : Fin nY,
                verts a j y * rectDP_L (children a y) (p * piPol a) (q * sigmaPol a))
                = (∑ j : Fin (m + 1), (alphas a).val j) *
                    finMin (fun j => ∑ y : Fin nY,
                      verts a j y * rectDP_L (children a y) (p * piPol a) (q * sigmaPol a)) := by
                    rw [(alphas a).property.2, one_mul]
            _ = ∑ j : Fin (m + 1), (alphas a).val j *
                    finMin (fun j => ∑ y : Fin nY,
                      verts a j y * rectDP_L (children a y) (p * piPol a) (q * sigmaPol a)) := by
                    rw [Finset.sum_mul]
            _ ≤ ∑ j : Fin (m + 1), (alphas a).val j *
                    (∑ y : Fin nY, verts a j y *
                      rectDP_L (children a y) (p * piPol a) (q * sigmaPol a)) := by
                    refine Finset.sum_le_sum fun j _ =>
                      mul_le_mul_of_nonneg_left (finMin_le _ j) ((alphas a).property.1 j)
        exact le_trans hStep0 hStep1
      · unfold rectDP_U
        refine Finset.sum_le_sum fun a _ => ?_
        have hRowProb : IsProbDist (convexRow (verts a) (alphas a).val) :=
          convexRow_isProbDist (verts a) (hVerts a) (alphas a).val (alphas a).property
        have hStep1 :
            ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
                ((p * piPol a) * evalWorldPi (children a y) (sub a y) -
                 (q * sigmaPol a) * evalWorldSigma (children a y) (sub a y)) ≤
            ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
                rectDP_U (children a y) (p * piPol a) (q * sigmaPol a) := by
          refine Finset.sum_le_sum fun y _ =>
            mul_le_mul_of_nonneg_left ((hChild a y).1 (sub a y)).2 (hRowProb.1 y)
        have hStep2 :
            ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
              rectDP_U (children a y) (p * piPol a) (q * sigmaPol a) ≤
            finMax (fun j => ∑ y : Fin nY,
              verts a j y * rectDP_U (children a y) (p * piPol a) (q * sigmaPol a)) := by
          have hSwap :
              ∑ y : Fin nY, convexRow (verts a) (alphas a).val y *
                rectDP_U (children a y) (p * piPol a) (q * sigmaPol a) =
              ∑ j : Fin (m + 1), (alphas a).val j *
                (∑ y : Fin nY, verts a j y *
                  rectDP_U (children a y) (p * piPol a) (q * sigmaPol a)) := by
            unfold convexRow
            simp_rw [Finset.sum_mul]
            rw [Finset.sum_comm]
            refine Finset.sum_congr rfl fun j _ => ?_
            rw [Finset.mul_sum]
            refine Finset.sum_congr rfl fun y _ => by ring
          rw [hSwap]
          calc
            ∑ j : Fin (m + 1), (alphas a).val j *
                (∑ y : Fin nY, verts a j y *
                  rectDP_U (children a y) (p * piPol a) (q * sigmaPol a))
                ≤ ∑ j : Fin (m + 1), (alphas a).val j *
                    finMax (fun j => ∑ y : Fin nY,
                      verts a j y * rectDP_U (children a y) (p * piPol a) (q * sigmaPol a)) := by
                    refine Finset.sum_le_sum fun j _ =>
                      mul_le_mul_of_nonneg_left (le_finMax _ j) ((alphas a).property.1 j)
            _ = (∑ j : Fin (m + 1), (alphas a).val j) *
                    finMax (fun j => ∑ y : Fin nY,
                      verts a j y * rectDP_U (children a y) (p * piPol a) (q * sigmaPol a)) := by
                    rw [Finset.sum_mul]
            _ = finMax (fun j => ∑ y : Fin nY,
                    verts a j y * rectDP_U (children a y) (p * piPol a) (q * sigmaPol a)) := by
                    rw [(alphas a).property.2, one_mul]
        exact le_trans hStep1 hStep2
    · choose subMin hSubMin using fun a y => (hChild a y).2.1
      choose jMin hJMin using fun a => exists_finMin (fun j => ∑ y : Fin nY,
        verts a j y * rectDP_L (children a y) (p * piPol a) (q * sigmaPol a))
      let alphasMin : ∀ a : Fin nA, { α : Fin (m + 1) → ℚ // IsProbDist α } :=
        fun a => ⟨pointMass (jMin a), pointMass_isProbDist (jMin a)⟩
      refine ⟨⟨alphasMin, subMin⟩, ?_⟩
      rw [evalWorld_diff_node]
      unfold rectDP_L
      refine Finset.sum_congr rfl fun a _ => ?_
      rw [← hJMin a]
      refine Finset.sum_congr rfl fun y _ => ?_
      change convexRow (verts a) (pointMass (jMin a)) y * _ = _
      rw [convexRow_pointMass, hSubMin a y]
    · choose subMax hSubMax using fun a y => (hChild a y).2.2
      choose jMax hJMax using fun a => exists_finMax (fun j => ∑ y : Fin nY,
        verts a j y * rectDP_U (children a y) (p * piPol a) (q * sigmaPol a))
      let alphasMax : ∀ a : Fin nA, { α : Fin (m + 1) → ℚ // IsProbDist α } :=
        fun a => ⟨pointMass (jMax a), pointMass_isProbDist (jMax a)⟩
      refine ⟨⟨alphasMax, subMax⟩, ?_⟩
      rw [evalWorld_diff_node]
      unfold rectDP_U
      refine Finset.sum_congr rfl fun a _ => ?_
      rw [← hJMax a]
      refine Finset.sum_congr rfl fun y _ => ?_
      change convexRow (verts a) (pointMass (jMax a)) y * _ = _
      rw [convexRow_pointMass, hSubMax a y]

/-- Concrete 3-protocol laboratory tree of P19 Section 3:
    `A` has known mean `4/5`, `B` has known mean `3/10`, `C` has wholly unknown mean `[0, 1]`;
    `π = (1/2, 1/10, 2/5)` and `σ = (1/5, 2/5, 2/5)`. -/
def threeProtocolLabTree : RectGameTree :=
  .node 3 1 0
    ![(1 : ℚ) / 2, (1 : ℚ) / 10, (2 : ℚ) / 5]
    ![(1 : ℚ) / 5, (2 : ℚ) / 5, (2 : ℚ) / 5]
    ⟨by intro a; fin_cases a <;> norm_num, by simp [Fin.sum_univ_three]; norm_num⟩
    ⟨by intro a; fin_cases a <;> norm_num, by simp [Fin.sum_univ_three]; norm_num⟩
    (fun _ _ _ => 1)
    (by intro _ _; constructor <;> simp)
    (fun a _ => match a with
      | ⟨0, _⟩ => .leaf (4 / 5) (4 / 5) (by norm_num)
      | ⟨1, _⟩ => .leaf (3 / 10) (3 / 10) (by norm_num)
      | ⟨2, _⟩ => .leaf 0 1 (by norm_num))

/-- **Theorem 6 (P19 3-Protocol Lab Strict Tightening & Non-Rectangular Scope Countermodel):**
    (1) On the 3-protocol laboratory with wholly unknown arm `C ∈ [0, 1]` shared equally by
        `π` and `σ`, the common-world DP collapses to exact advantage `3/20 = 0.15`
        (`rectDP_L = rectDP_U = 3/20`), strictly excluding the spurious reversal admitted by
        separate-interval subtraction `[43/100 - 68/100, 83/100 - 28/100] = [-1/4, 11/20]`.
    (2) Conversely (P19 Section 4 non-rectangular countermodel), when two distinct arms share
        a single coupled parameter `r ∈ [0, 1]`, the true common-mechanism difference is
        identically `0`, whereas rectangular product relaxation `[0, 1] × [0, 1]` yields
        `[-1, 1]` (sound enclosure with lost sharpness of width `2`). -/
theorem nonrectangular_shared_mechanism_looseness_witness :
    (rectDP_L threeProtocolLabTree 1 1 = 3 / 20 ∧
     rectDP_U threeProtocolLabTree 1 1 = 3 / 20 ∧
     (-1 : ℚ) / 4 < rectDP_L threeProtocolLabTree 1 1 ∧
     rectDP_U threeProtocolLabTree 1 1 < 11 / 20) ∧
    ((∀ r : ℚ, (0 : ℚ) ≤ r → r ≤ 1 → (1 * r - 1 * r : ℚ) = 0) ∧
     (rectLeafLower 0 1 1 0 + rectLeafLower 0 1 0 1 = -1) ∧
     (rectLeafUpper 0 1 1 0 + rectLeafUpper 0 1 0 1 = 1)) := by
  refine ⟨⟨?_, ?_, ?_, ?_⟩, ⟨?_, ?_, ?_⟩⟩
  · simp only [threeProtocolLabTree, rectDP_L, finMin, rectLeafLower, Fin.sum_univ_three,
      Fin.sum_univ_one]
    norm_num
  · simp only [threeProtocolLabTree, rectDP_U, finMax, rectLeafUpper, Fin.sum_univ_three,
      Fin.sum_univ_one]
    norm_num
  · simp only [threeProtocolLabTree, rectDP_L, finMin, rectLeafLower, Fin.sum_univ_three,
      Fin.sum_univ_one]
    norm_num
  · simp only [threeProtocolLabTree, rectDP_U, finMax, rectLeafUpper, Fin.sum_univ_three,
      Fin.sum_univ_one]
    norm_num
  · intro r _ _
    ring
  · unfold rectLeafLower
    norm_num
  · unfold rectLeafUpper
    norm_num

/-- **Theorem 7 (Stage-4 Trans-Boundary Minimax Dominance Over Stage-3 Endogenous Evaluation):**
    Composes `CoemergentEvaluation.endogenous_zero_channel_power_bound` and
    `CoemergentEvaluation.quadMap_above_critical_unique_truth_fixed_point`:
    (1) Every Stage-3 zero-external-channel endogenous policy suffers exact error sum `1`
        across world regimes `w₁, w₂` (hence worst-case error `≥ 1/2`).
    (2) Under a trans-boundary outside-audit channel distinguishing `w₁` from `w₂` with
        audit rate `q ∈ (0, 1]` and base residual error `ε < 1/2`, the Stage-4 policy
        strictly beats the `1/2` Stage-3 minimax floor (`(1 - q) * (1/2) + q * ε < 1/2`).
    (3) Whenever `q > q_c = 3 - 2√2`, the quadratic consensus-audit map `Φ_q` eliminates
        every interior false-consensus attractor and drives every `z ∈ [0, 1)` strictly upward
        toward unique truth fixed point `z = 1`. -/
theorem stage4_transboundary_minimax_dominates_stage3_endogenous
    {W : Type} {m n : Nat}
    (obs : W → Fin m → ℚ) (K : W → Fin m → Fin n → ℚ)
    (hObs : ∀ w₁ w₂ : W, obs w₁ = obs w₂)
    (hK : ∀ w₁ w₂ : W, K w₁ = K w₂)
    (hDist : ∀ w, IsProbDist (pushforward (K w) (obs w)))
    (δ : Fin n → ℚ) (w₁ w₂ : W)
    (q ε : ℝ) (hqLo : quadCriticalQ < q) (hqHi : q ≤ 1)
    (hεLo : 0 ≤ ε) (hεHi : ε < 1 / 2) :
    ((∑ j : Fin n, pushforward (K w₁) (obs w₁) j * δ j) +
        (∑ j : Fin n, pushforward (K w₂) (obs w₂) j * (1 - δ j)) = 1) ∧
    (0 ≤ (1 - q) * (1 / 2) + q * ε ∧ (1 - q) * (1 / 2) + q * ε < 1 / 2) ∧
    (∀ z : ℝ, 0 ≤ z → z < 1 → z < quadMap q z) ∧
    (∀ z : ℝ, 0 ≤ z → z ≤ 1 → (quadMap q z = z ↔ z = 1)) := by
  have hStage3 := endogenous_zero_channel_power_bound obs K hObs hK hDist δ w₁ w₂
  have hQuad := quadMap_above_critical_unique_truth_fixed_point q hqLo hqHi
  have hQcPos : 0 < quadCriticalQ := by
    have hSqrt : Real.sqrt 2 < 3 / 2 := by
      rw [Real.sqrt_lt' (by norm_num)]
      norm_num
    unfold quadCriticalQ
    linarith
  have hqPos : 0 < q := lt_trans hQcPos hqLo
  have hNonneg : 0 ≤ (1 - q) * (1 / 2) + q * ε := by
    nlinarith
  have hBeat : (1 - q) * (1 / 2) + q * ε < 1 / 2 := by
    nlinarith
  exact ⟨hStage3, ⟨hNonneg, hBeat⟩, hQuad.1, hQuad.2⟩

end RectangularUncertaintyComparator

/-! ## Section 3: `RevisionRights` + `HumanistGovernance` + `LegalInterpretationFibers` -/

section GovernanceRevisionBridge

/-- **Theorem 8 (Symmetric Frustration Excludes Deterministic Symmetric Selectors While
    Admitting Fair Lotteries and Protected Institutional Chains):**
    Composes `RevisionRights` (P08) with `HumanistGovernance` (P13) (fixing Report I, P19-9
    and P19-14):
    (1) on the symmetric odd triangle `K₃⁻`, global balance fails and every single-seam
        concession restores balance;
    (2) no *deterministic* `C₃`-equivariant selector `SignedTriangle → Fin 3` exists;
    (3) however, the uniform randomized lottery `fairLottery3` IS `C₃`-equivariant and
        balances `oddTriangle` on every draw, showing that opting for institutional authority
        over randomization is a normative choice rather than a forced theorem of symmetry;
    (4) whenever an institutional amendment chain resolves tie-breaks under
        `ImmutableStanding`, Register-`O` protected human standing is preserved across every
        finite amendment chain. -/
theorem symmetric_frustration_excludes_deterministic_symmetric_selector
    {Entry Actor : Type*}
    (ops : List (GovState Entry Actor → GovState Entry Actor))
    (s₀ : GovState Entry Actor)
    (hInit : StandingPreserved s₀)
    (hGuard : ∀ op ∈ ops, ImmutableStanding op) :
    (¬ TriangleBalanced oddTriangle) ∧
    (∀ e : Fin 3, TriangleBalanced (reviseEdge oddTriangle e)) ∧
    (¬ ∃ select : SignedTriangle → Fin 3,
        ∀ s : SignedTriangle, select (rotTriangle s) = rot3 (select s)) ∧
    (∀ (s : SignedTriangle) (e : Fin 3),
        fairLottery3 (rotTriangle s) (rot3 e) = fairLottery3 s e) ∧
    StandingPreserved (applyAmendments ops s₀) :=
  ⟨oddTriangle_not_balanced,
   oddTriangle_every_single_revision_balances,
   oddTriangle_no_c3_equivariant_selector,
   fair_lottery_is_c3_equivariant.2.2.1,
   nonwritable_standing_preserved_iterated ops s₀ hInit hGuard⟩

/-- **Theorem 9 (Plural Standing, Agenda Initiation, and Non-Sovereign Legal Fibers):**
    Composes `HumanistGovernance` (P13) with `LegalInterpretationFibers` (P18):
    (1) any poset with incomparable standing values admits no faithful rational scalarization;
    (2) off-menu constitutional options are unreachable by veto-only governance yet reachable
        via protected petition/initiation;
    (3) automated proposals inside any legal interpretation fiber `I(E)` are clamped strictly
        to `advisoryOnly` and are never binding verdicts. -/
theorem plural_standing_and_legal_fiber_block_scalar_sovereignty
    {P Ω Ev R Disp : Type*} [PartialOrder P]
    {x y : P} (hInc : Incomparable x y)
    (M : Set Ω) (q₀ ω_star : Ω) (hNotMem : ω_star ∉ M) (hNeQ : ω_star ≠ q₀)
    (S : InterpretationSystem Ev R Disp) (E : EvidenceRecord Ev)
    (ap : AutomatedFiberProposal S E) :
    (¬ ∃ f : P → ℚ, FaithfulScalarEmbedding f) ∧
    (ReachableWithPetition M q₀ ω_star ∧ ¬ ReachableUnderVeto M q₀ ω_star) ∧
    (ap.reading ∈ InterpretationFiber S E ∧
     SituatedJudgeGate ap.proposal = DispositionAuthority.advisoryOnly ∧
     ¬ IsBindingVerdict ap.proposal) :=
  ⟨incomparable_no_faithful_scalar hInc,
   strict_agenda_separation M q₀ ω_star hNotMem hNeQ,
   open_language_non_sovereignty S E ap⟩

/-- Helper lemma: filtering a list containing at least one excluded element strictly reduces
    its length. -/
private lemma length_filter_lt_of_exists_false {α : Type*} (p : α → Bool) :
    ∀ (L : List α), (∃ x ∈ L, p x = false) → (L.filter p).length < L.length
  | [], ⟨_, hMem, _⟩ => nomatch hMem
  | a :: rest, ⟨x, hMem, hx⟩ => by
      simp only [List.filter_cons, List.length_cons]
      cases hMem with
      | head =>
          rw [hx]
          exact Nat.lt_succ_of_le (List.length_filter_le p rest)
      | tail _ hTail =>
          have ih := length_filter_lt_of_exists_false p rest ⟨x, hTail, hx⟩
          split_ifs
          · simp only [List.length_cons]
            omega
          · omega

/-- **Theorem 10 (Genuine Commutation of Revision and Excluded-Evidence Isolation Under
    Pointwise Non-Collision):**
    Fixes Report I (P19-9) by replacing the uncoupled triple conjunction and impossible
    universal-injectivity assumption with a genuine coupled commutation theorem on a shared
    evidence stream `E` and admissibility-preserving revision map `rev : Ev → Ev`:
    (1) *Literal commutation:* for every evidence list `E`, isolating admissible records
        (`admissibleFilter admissible`) and applying `List.map rev` literally COMMUTE:
        `admissibleFilter admissible (E.map rev) = (admissibleFilter admissible E).map rev`;
    (2) *Revision-coupled decision invariance:* for any decision procedure `decideProc`
        factoring through `admissibleFilter admissible`, any two records `E₁, E₂` agreeing on
        admissible items also agree after revision `rev` and produce identical decisions
        `decideProc (E₁.map rev) = decideProc (E₂.map rev)`;
    (3) *Pruning detection under pointwise non-collision (no universal injectivity):*
        whenever `E` contains at least one excluded record (`admissible e = false`),
        substituting the filtered revised record for the committed raw revised archive
        `E.map rev` is strictly detected under the pointwise non-collision hypothesis
        `LocalSecondPreimageResistant commit (E.map rev)` (`∀ A' ≠ E.map rev, commit A' ≠ commit (E.map rev)` —
        a single-archive hypothesis rendered computationally plausible by SHA-256 rather than
        a formalized hash-family collision-resistance guarantee):
        `commit ((admissibleFilter admissible E).map rev) ≠ commit (E.map rev)`. -/
theorem revision_and_excluded_evidence_isolation_commute
    {Ev Disp Hash : Type*}
    (admissible : Ev → Bool)
    (rev : Ev → Ev)
    (hPres : ∀ e : Ev, admissible (rev e) = admissible e)
    (decideProc : List Ev → Disp)
    (hFactor : FactorsThroughAdmissible admissible decideProc)
    (commit : List Ev → Hash) :
    (∀ E : List Ev,
      admissibleFilter admissible (E.map rev) = (admissibleFilter admissible E).map rev) ∧
    (∀ E₁ E₂ : List Ev,
      AgreeOnAdmissible admissible E₁ E₂ →
      AgreeOnAdmissible admissible (E₁.map rev) (E₂.map rev) ∧
      decideProc (E₁.map rev) = decideProc (E₂.map rev)) ∧
    (∀ E : List Ev,
      (∃ e ∈ E, admissible e = false) →
      LocalSecondPreimageResistant commit (E.map rev) →
      commit ((admissibleFilter admissible E).map rev) ≠ commit (E.map rev)) := by
  have hComm : ∀ E : List Ev,
      admissibleFilter admissible (E.map rev) = (admissibleFilter admissible E).map rev := by
    intro E
    induction E with
    | nil => rfl
    | cons e rest ih =>
        unfold admissibleFilter at *
        simp only [List.map_cons, List.filter_cons, hPres e]
        cases admissible e with
        | true => simp [ih]
        | false => exact ih
  refine ⟨hComm, ?_, ?_⟩
  · intro E₁ E₂ hAgree
    have hAgreeRev : AgreeOnAdmissible admissible (E₁.map rev) (E₂.map rev) := by
      unfold AgreeOnAdmissible at hAgree ⊢
      rw [hComm E₁, hComm E₂, hAgree]
    exact ⟨hAgreeRev,
      (excluded_evidence_invariance admissible decideProc hFactor).1
        (E₁.map rev) (E₂.map rev) hAgreeRev⟩
  · intro E hExcl hNoColl
    have hLenLt : ((admissibleFilter admissible E).map rev).length < (E.map rev).length := by
      rw [List.length_map, List.length_map]
      exact length_filter_lt_of_exists_false admissible E hExcl
    exact commit_detects_pruning_under_collision_resistance.1
      commit (E.map rev) hNoColl ((admissibleFilter admissible E).map rev) hLenLt

end GovernanceRevisionBridge

/-! ## Section 3b: Genuine Cross-Module Coupling (`OpenCIC` × `AIScienceVerification`) -/

section OpenCICRobustContractCoupling

/-- Embed any `AIScienceVerification.RobustContract` as an `OpenCIC.MaintainedStage`. -/
def robustContractToStage (c : RobustContract) : MaintainedStage where
  model := c.nom
  dom := c.dom
  bound := ⟨c.eps, c.lip, c.eps_nonneg, c.lip_nonneg⟩

/-- Restrict the declared domain of a `RobustContract` to any certified subdomain `D ⊆ c.dom`. -/
def restrictContractDomain (c : RobustContract) (D : Rat → Prop)
    (hSub : ∀ x : Rat, D x → c.dom x) : RobustContract where
  dom := D
  nom := c.nom
  real := c.real
  eps := c.eps
  lip := c.lip
  eps_nonneg := c.eps_nonneg
  lip_nonneg := c.lip_nonneg
  approx := fun x hx => c.approx x (hSub x hx)
  lipschitz := fun x₁ x₂ hx₁ hx₂ => c.lipschitz x₁ x₂ (hSub x₁ hx₁) (hSub x₂ hx₂)

/-- **Phase VI Cross-Module Coupling Theorem (`openCIC_backward_domain_certifies_robust_contract_chain`):**
    Genuinely couples `OpenCIC` (P06) and `AIScienceVerification` (P01) via shared stages
    `c₁, c₂, c₃ : RobustContract` and shared input `x : Rat` so that `OpenCIC`'s backward
    domain composition literally discharges `AIScienceVerification.RobustInclusion` and
    drives `AIScienceVerification.robust_contract_comp`:
    (1) Every input `x` certified in the `OpenCIC` backward-composed domain
        `(composeStage (composeStage s₃ s₂) s₁).dom x` automatically satisfies the two-stage
        and three-stage `AIScienceVerification.RobustInclusion` preconditions and obeys the
        exact physical-world three-stage error bound
        `|c₃.real (c₂.real (c₁.real x)) - c₃.nom (c₂.nom (c₁.nom x))| ≤ chainErr [c₁, c₂, c₃]`;
    (2) The `OpenCIC` composed affine bound agrees identically with `AIScienceVerification`'s
        `chainErr [c₁, c₂, c₃]` and `chainLip [c₁, c₂, c₃]`;
    (3) Whenever `c₂.nom` is globally `c₂.lip`-Lipschitz, every input `x` in the forward
        `OpenCIC` domain `(composeStage s₃ (composeStage s₂ s₁)).dom x` passes through
        `OpenCIC.composeStage_dom_subset` into the exact same `AIScienceVerification`
        physical-world contract certification. -/
theorem openCIC_backward_domain_certifies_robust_contract_chain
    (c₁ c₂ c₃ : RobustContract) :
    let s₁ := robustContractToStage c₁
    let s₂ := robustContractToStage c₂
    let s₃ := robustContractToStage c₃
    ((composeStage (composeStage s₃ s₂) s₁).bound.eps = chainErr [c₁, c₂, c₃] ∧
     (composeStage (composeStage s₃ s₂) s₁).bound.lip = chainLip [c₁, c₂, c₃]) ∧
    (∀ x : Rat, (composeStage (composeStage s₃ s₂) s₁).dom x →
      |c₃.real (c₂.real (c₁.real x)) - c₃.nom (c₂.nom (c₁.nom x))| ≤
        chainErr [c₁, c₂, c₃]) ∧
    ((∀ y₁ y₂ : Rat, |c₂.nom y₁ - c₂.nom y₂| ≤ c₂.lip * |y₁ - y₂|) →
      ∀ x : Rat, (composeStage s₃ (composeStage s₂ s₁)).dom x →
        |c₃.real (c₂.real (c₁.real x)) - c₃.nom (c₂.nom (c₁.nom x))| ≤
          chainErr [c₁, c₂, c₃]) := by
  dsimp only
  let s₁ := robustContractToStage c₁
  let s₂ := robustContractToStage c₂
  let s₃ := robustContractToStage c₃
  let D := (composeStage (composeStage s₃ s₂) s₁).dom
  have hEpsEq : (composeStage (composeStage s₃ s₂) s₁).bound.eps = chainErr [c₁, c₂, c₃] := by
    simp only [composeStage, affineComp, robustContractToStage, chainErr, chainLip, s₁, s₂, s₃]
    ring
  have hLipEq : (composeStage (composeStage s₃ s₂) s₁).bound.lip = chainLip [c₁, c₂, c₃] := by
    simp only [composeStage, affineComp, robustContractToStage, chainLip, s₁, s₂, s₃]
    ring
  have hBackCert : ∀ x : Rat, D x →
      |c₃.real (c₂.real (c₁.real x)) - c₃.nom (c₂.nom (c₁.nom x))| ≤ chainErr [c₁, c₂, c₃] := by
    let c₁' : RobustContract := restrictContractDomain c₁ D (fun _ hx => hx.1)
    have hInc12 : RobustInclusion c₁' c₂ := by
      intro u hu
      have hNomBall : |c₁.nom u - c₁.nom u| ≤ c₁.eps := by
        simpa using c₁.eps_nonneg
      have hRealBall : |c₁.real u - c₁.nom u| ≤ c₁.eps := c₁.approx u hu.1
      exact ⟨(hu.2 (c₁.nom u) hNomBall).1, (hu.2 (c₁.real u) hRealBall).1⟩
    let c₁₂ : RobustContract := composeContract c₁' c₂ hInc12
    have hInc123 : RobustInclusion c₁₂ c₃ := by
      intro u hu
      have hNomBall1 : |c₁.nom u - c₁.nom u| ≤ c₁.eps := by
        simpa using c₁.eps_nonneg
      have hRealBall1 : |c₁.real u - c₁.nom u| ≤ c₁.eps := c₁.approx u hu.1
      have hDom2Real : c₂.dom (c₁.real u) := (hu.2 (c₁.real u) hRealBall1).1
      have hNomBall2 : |c₂.nom (c₁.nom u) - c₂.nom (c₁.nom u)| ≤ c₂.eps := by
        simpa using c₂.eps_nonneg
      have hRealBall2 : |c₂.real (c₁.real u) - c₂.nom (c₁.real u)| ≤ c₂.eps :=
        c₂.approx (c₁.real u) hDom2Real
      exact ⟨(hu.2 (c₁.nom u) hNomBall1).2 (c₂.nom (c₁.nom u)) hNomBall2,
             (hu.2 (c₁.real u) hRealBall1).2 (c₂.real (c₁.real u)) hRealBall2⟩
    intro x hx
    have hComp := robust_contract_comp c₁₂ c₃ hInc123 x hx
    have hBoundEq : c₃.eps + c₃.lip * c₁₂.eps = chainErr [c₁, c₂, c₃] := by
      simp only [c₁₂, c₁', composeContract, restrictContractDomain, chainErr, chainLip]
      ring
    rw [← hBoundEq]
    exact hComp
  refine ⟨⟨hEpsEq, hLipEq⟩, hBackCert, ?_⟩
  intro hLip2 x hFwd
  have hBack : D x := composeStage_dom_subset s₁ s₂ s₃ hLip2 x hFwd
  exact hBackCert x hBack

end OpenCICRobustContractCoupling

/-! ## Section 4: `HorizonEntrenchment` + `OpenCIC` + `ClosureLattice` + `AIScienceVerification` -/

section HorizonSuccessionBridge

/-- **Theorem 11 (Three-Stratum Horizon Monotonicity Preserves `OpenCIC` Staged Succession):**
    Composes `HorizonEntrenchment.stabilityDepth_antitone_horizon`,
    `HorizonEntrenchment.coarsening_raises_stabilityDepth`, and
    `OpenCIC.conservative_succession_preserves`:
    across any horizon extension `h₁ ≤ h₂` and invariant coarsening `I_fine → I_coarse`,
    stability depth obeys the Three-Stratum chain
    `D_{h₂}(I_fine, y) ≤ D_{h₁}(I_fine, y) ≤ D_{h₁}(I_coarse, y)` while conservative kernel
    succession `M : K₁ → K₂` preserves all provable claims and reflects soundness. -/
theorem three_stratum_horizon_preserves_openCIC_succession
    {V S₁ P₁ S₂ P₂ : Type*}
    (edges : V → List (V × ℕ)) (I_fine I_coarse : V → Bool)
    (hCoarse : ∀ y, I_fine y = true → I_coarse y = true)
    {h₁ h₂ : ℕ} (hle : h₁ ≤ h₂) (y : V)
    {K₁ : KernelStage S₁ P₁} {K₂ : KernelStage S₂ P₂}
    (M : ConservativeSuccession K₁ K₂) :
    (stabilityDepth edges I_fine h₂ y ≤ stabilityDepth edges I_fine h₁ y ∧
     stabilityDepth edges I_fine h₁ y ≤ stabilityDepth edges I_coarse h₁ y) ∧
    (∀ φ, K₁.provable φ → K₂.provable (M.transStmt φ)) ∧
    ((∀ φ, K₂.sound (M.transStmt φ) → K₁.sound φ) → K₂.isSound → K₁.isSound) := by
  have hSucc := conservative_succession_preserves M
  exact ⟨⟨stabilityDepth_antitone_horizon edges I_fine hle y,
          coarsening_raises_stabilityDepth edges I_fine I_coarse hCoarse h₁ y⟩,
         hSucc.1, hSucc.2⟩

/-- **Theorem 12 (Five-Axis Horn Sublattice, DAG Upstream Entrenchment, and Shared-Cause
    Migration Reversal):**
    Composes `ClosureLattice.hornClosed_inf`, `ClosureLattice.hornClosed_sup`,
    `HorizonEntrenchment.upstream_strictly_more_entrenched_in_dag`, and
    `HorizonEntrenchment.shared_cause_reverses_bridge_advantage`. -/
theorem shared_cause_reversal_and_horn_closure_compatibility
    {n : Nat} (R : Set (HornRule n)) {x y : ClosureProfile n}
    (hx : SatisfiesFamily R x) (hy : SatisfiesFamily R y)
    {V : Type*} [Fintype V] (dep : V → V → Prop) (hDAG : IsDAG dep)
    (u v : V) (hReach : Relation.TransGen dep u v)
    (q c_dual c_adapter : ℝ) (hq0 : 0 < q) (hcDual : 0 ≤ c_dual) (hcAdap : 0 < c_adapter)
    (d : ℕ) (hd : 2 ≤ d) :
    SatisfiesFamily R (x ⊓ y) ∧
    SatisfiesFamily R (x ⊔ y) ∧
    entrenchment dep v < entrenchment dep u ∧
    directSharedCost q < retainedBridgeCost q d + c_dual := by
  have hDag := upstream_strictly_more_entrenched_in_dag dep hDAG u v hReach
  have hRev := shared_cause_reverses_bridge_advantage q c_dual c_adapter hq0 hcDual hcAdap d hd
  exact ⟨hornClosed_inf R hx hy, hornClosed_sup R hx hy, hDag.2, hRev.1⟩

/-- **Theorem 13 (Four-Pillar Iterated Safety Coupled With Absorbing Ruin & Survival Probing):**
    Composes `AIScienceVerification.four_pillar_iterated_safety` (P01) with
    `HorizonEntrenchment.absorbing_zero_ruin_irreversible` and
    `HorizonEntrenchment.survival_budget_linear_shrinkage` (P23):
    full four-pillar soundness guarantees all-time bounded rollout safety, whereas outside
    the safe regime a single absorbing zero-factor shock permanently annihilates multiplicative
    lineages and probe mortality `r > α` linearly shrinks optimal distinguishability by `α / r`. -/
theorem four_pillar_and_entrenchment_guard_survival
    (P : ScientificPipeline) (hSound : FourPillarSound P)
    (x₀ : ℝ) (g : ℕ → ℝ) (k : ℕ) (hRuin : g k = 0)
    (δ r α : ℝ) (hδ0 : 0 < δ) (hr0 : 0 < r) (hr1 : r < 1) (hα0 : 0 ≤ α) (hαr : α < r) :
    (∀ n : Nat, ∀ x : Rat, |x| ≤ P.radius → |(P.step^[n]) x| ≤ P.radius) ∧
    (∀ t : ℕ, k < t → multTrajectory x₀ g t = 0) ∧
    ((1 / 2 - survivalConstrainedOptError δ r α) = δ * (1 - r) * (α / r)) :=
  ⟨four_pillar_iterated_safety P hSound,
   absorbing_zero_ruin_irreversible x₀ g k hRuin,
   (survival_budget_linear_shrinkage δ r α hδ0 hr0 hr1 hα0 hαr).2.1⟩

end HorizonSuccessionBridge

/-! ## Section 5: End-to-End `SynthesisCertificate` Across Registers `R`, `M`, and `O` -/

section SynthesisCertificateSection

/-- Canonical five-axis Horn rule set `{R1, R2}` from `ClosureLattice`. -/
def canonicalHornRules : Set (HornRule 5) :=
  {ruleR1, ruleR2}

/-- End-to-end unified P19 `SynthesisCertificate` composing:
    - Register `M`/`R` bitemporal claim currency (`OpenCIC.validAt`),
    - Register `M` sequential minimal-cut non-triggering (`ClaimVitality.FamilyTriggered`),
    - Register `M` five-axis Horn closure compliance (`ClosureLattice.SatisfiesFamily`),
    - Structural prohibition against formal overwrite of Register `O` (`factRegister ≠ .O`),
    - Register `O` protected human standing (`HumanistGovernance.StandingPreserved`). -/
structure SynthesisCertificate (Id PropType Entry Actor : Type) where
  cert : PermanentCert Id PropType
  ledger : Ledger Id
  t_eff : Rat
  t_obs : Rat
  closureProfile : FiveAxisProfile
  cuts : List (List Id)
  badLeaf : Id → Prop
  govState : GovState Entry Actor
  factRegister : EpistemicRegister
  bitemporalValid : validAt cert ledger t_eff t_obs
  noCutTriggered : ¬ FamilyTriggered badLeaf cuts
  hornCompliant : SatisfiesFamily canonicalHornRules closureProfile
  registerNotO : factRegister ≠ EpistemicRegister.O
  standingIntact : StandingPreserved govState

/-- **Theorem 14 (`SynthesisCertificate` Kernel Permanence & Anti-Hindsight Replay Isolation):**
    Every valid `SynthesisCertificate` guarantees immutable kernel validity across all later
    ledgers, monotone validity at every earlier observation cutoff `t_obs₀ ≤ sc.t_obs`, and
    strict invariance under appending any future withdrawal `e` with `sc.t_obs < e.observedAt`. -/
theorem synthesisCertificate_preserves_kernel_and_anti_hindsight
    {Id PropType Entry Actor : Type}
    (sc : SynthesisCertificate Id PropType Entry Actor)
    (t_obs₀ : Rat) (hLe : t_obs₀ ≤ sc.t_obs)
    (eFuture : WithdrawalEvent Id) (hFuture : sc.t_obs < eFuture.observedAt) :
    sc.cert.kernelValid ∧
    validAt sc.cert sc.ledger sc.t_eff t_obs₀ ∧
    validAt sc.cert (eFuture :: sc.ledger) sc.t_eff sc.t_obs := by
  have hPerm := cert_permanence sc.cert sc.ledger sc.ledger sc.t_eff sc.t_obs sc.t_eff t_obs₀
    sc.bitemporalValid
  have hAnti₀ := anti_hindsight_monotone sc.cert sc.ledger sc.t_eff t_obs₀ sc.t_obs hLe
  have hAntiSelf := anti_hindsight_monotone sc.cert sc.ledger sc.t_eff sc.t_obs sc.t_obs le_rfl
  exact ⟨hPerm.1,
         hAnti₀.2.2.1 sc.bitemporalValid,
         (hAntiSelf.2.2.2 eFuture hFuture).mpr sc.bitemporalValid⟩

/-- Update a `SynthesisCertificate` by applying a finite sequence of `ImmutableStanding`-guarded
    governance amendment operators while preserving all Register `M`/`R`/`O` invariants. -/
def SynthesisCertificate.applyGuardedAmendments
    {Id PropType Entry Actor : Type}
    (sc : SynthesisCertificate Id PropType Entry Actor)
    (ops : List (GovState Entry Actor → GovState Entry Actor))
    (hGuard : ∀ op ∈ ops, ImmutableStanding op) :
    SynthesisCertificate Id PropType Entry Actor where
  cert := sc.cert
  ledger := sc.ledger
  t_eff := sc.t_eff
  t_obs := sc.t_obs
  closureProfile := sc.closureProfile
  cuts := sc.cuts
  badLeaf := sc.badLeaf
  govState := applyAmendments ops sc.govState
  factRegister := sc.factRegister
  bitemporalValid := sc.bitemporalValid
  noCutTriggered := sc.noCutTriggered
  hornCompliant := sc.hornCompliant
  registerNotO := sc.registerNotO
  standingIntact := nonwritable_standing_preserved_iterated ops sc.govState sc.standingIntact hGuard

/-- **Theorem 15 (`SynthesisCertificate` Iterated Amendments Structurally Prohibit Register-`O`
    Standing Overwrite):**
    Applying any finite chain of `ImmutableStanding`-guarded amendments to a
    `SynthesisCertificate` preserves every Register-`O` protected human's standing, preserves
    the firewall `factRegister ≠ EpistemicRegister.O`, and keeps the bitemporal certificate
    and minimal-cut vitality intact. -/
theorem synthesisCertificate_amendment_chain_forbids_registerO_overwrite
    {Id PropType Entry Actor : Type}
    (sc : SynthesisCertificate Id PropType Entry Actor)
    (ops : List (GovState Entry Actor → GovState Entry Actor))
    (hGuard : ∀ op ∈ ops, ImmutableStanding op) :
    let sc' := sc.applyGuardedAmendments ops hGuard
    StandingPreserved sc'.govState ∧
    sc'.factRegister ≠ EpistemicRegister.O ∧
    validAt sc'.cert sc'.ledger sc'.t_eff sc'.t_obs ∧
    ¬ FamilyTriggered sc'.badLeaf sc'.cuts :=
  ⟨(sc.applyGuardedAmendments ops hGuard).standingIntact,
   (sc.applyGuardedAmendments ops hGuard).registerNotO,
   (sc.applyGuardedAmendments ops hGuard).bitemporalValid,
   (sc.applyGuardedAmendments ops hGuard).noCutTriggered⟩

/-- **Theorem 16 (`SynthesisCertificate` Closure-Lattice Meet/Join & Minimal-Cut Stability):**
    Given two `SynthesisCertificate` instances `sc₁, sc₂`, both the pointwise meet
    `sc₁.closureProfile ⊓ sc₂.closureProfile` and join `sc₁.closureProfile ⊔ sc₂.closureProfile`
    remain Horn-compliant under `canonicalHornRules`, and adding any redundant superset failure
    cut `D₁ ⊆ D₂` to `sc₁.cuts` preserves `¬ FamilyTriggered sc₁.badLeaf (D₂ :: sc₁.cuts)`. -/
theorem synthesisCertificate_meet_join_and_cut_stability
    {Id PropType Entry Actor : Type}
    (sc₁ sc₂ : SynthesisCertificate Id PropType Entry Actor)
    (D₁ D₂ : List Id) (hMem : D₁ ∈ sc₁.cuts) (hSub : ∀ i ∈ D₁, i ∈ D₂) :
    SatisfiesFamily canonicalHornRules (sc₁.closureProfile ⊓ sc₂.closureProfile) ∧
    SatisfiesFamily canonicalHornRules (sc₁.closureProfile ⊔ sc₂.closureProfile) ∧
    ¬ FamilyTriggered sc₁.badLeaf (D₂ :: sc₁.cuts) := by
  have hAbs := minimalCut_absorption sc₁.badLeaf sc₁.cuts D₁ D₂ hMem hSub
  refine ⟨hornClosed_inf canonicalHornRules sc₁.hornCompliant sc₂.hornCompliant,
          hornClosed_sup canonicalHornRules sc₁.hornCompliant sc₂.hornCompliant,
          ?_⟩
  rw [hAbs]
  exact sc₁.noCutTriggered

end SynthesisCertificateSection

/-! ## Section 6: Phase VIII Bridge Obligations, Interface-Gap Witness & Single-Shot Bound -/

section PhaseVIIIBridgeAndScopeHardening

/-- **Phase VIII Theorem (`synthesis_with_bridges`):**
    Given a `SynthesisCertificate`, an external statement checker `check`, and an explicit
    list of derivation support families `supports`, supplying:
    (1) an explicit derivability bridge `link : sc.cert.kernelValid → check sc.cert.statement`, and
    (2) a monitoring coverage bridge `coverage` guaranteeing that failure of every support
        in `supports` triggers some cut in `sc.cuts`,
    makes the stronger conclusion valid: `check sc.cert.statement` holds AND at least one
    support `s ∈ supports` contains no bad leaf (`∀ i ∈ s, ¬ sc.badLeaf i`).
    No minimality hypothesis on `sc.cuts` is needed. -/
theorem synthesis_with_bridges {I P E A : Type} (sc : SynthesisCertificate I P E A)
    (check : P → Prop) (supports : List (List I))
    (link : sc.cert.kernelValid → check sc.cert.statement)
    (coverage : ∀ bad : I → Prop,
      (∀ s ∈ supports, ∃ i ∈ s, bad i) → FamilyTriggered bad sc.cuts) :
    check sc.cert.statement ∧ (∃ s ∈ supports, ∀ i ∈ s, ¬ sc.badLeaf i) := by
  refine ⟨link sc.bitemporalValid.1, ?_⟩
  by_contra hh
  apply sc.noCutTriggered
  apply coverage
  intro s hs
  by_contra he
  exact hh ⟨s, hs, fun i hi h => he ⟨i, hi, h⟩⟩

/-- **Phase VIII Theorem (`synthesis_interface_gap_witness`):**
    Documents honestly via an explicit populated `SynthesisCertificate Nat Bool Nat Unit` that
    without external `link` and `coverage` bridges (`synthesis_with_bridges`), the internal
    record obligations of `SynthesisCertificate` alone do NOT bind an independently specified
    statement checker `check` (`check true` holds yet `¬ check sc.cert.statement`) nor unmonitored
    support families (`sc.badLeaf` matches `withdrawnAt sc.ledger · 1 1` and triggers `[[1]]`,
    while the monitored family `sc.cuts = [[2]]` remains untriggered and `validAt` still holds
    on claim identifier `0`). -/
theorem synthesis_interface_gap_witness :
    ∃ (sc : SynthesisCertificate Nat Bool Nat Unit) (check : Bool → Prop),
      check true ∧
      validAt sc.cert sc.ledger sc.t_eff sc.t_obs ∧
      ¬ check sc.cert.statement ∧
      withdrawnAt sc.ledger 1 1 1 ∧
      (∀ i, sc.badLeaf i ↔ withdrawnAt sc.ledger i 1 1) ∧
      ¬ FamilyTriggered sc.badLeaf sc.cuts ∧
      FamilyTriggered sc.badLeaf [[1]] := by
  let sc : SynthesisCertificate Nat Bool Nat Unit := {
    cert := ⟨0, false, True, 0, 2⟩
    ledger := [⟨1, 0, 0⟩]
    t_eff := 1
    t_obs := 1
    closureProfile := fun _ => .O
    cuts := [[2]]
    badLeaf := fun i => i = 1
    govState := ⟨[7], fun _ => true, fun _ => True⟩
    factRegister := .R
    bitemporalValid := by
      simp [validAt, withdrawnAt]
    noCutTriggered := by
      simp [FamilyTriggered, CutTriggered]
    hornCompliant := by
      intro rule _
      exact fun _ => le_top
    registerNotO := by decide
    standingIntact := by intro _ _; rfl
  }
  refine ⟨sc, fun b => b = true, rfl, sc.bitemporalValid, ?_, ?_, ?_, sc.noCutTriggered, ?_⟩
  · simp [sc]
  · simp [sc, withdrawnAt, observedBy]
  · intro i
    simp [sc, withdrawnAt, observedBy, eq_comm]
  · simp [FamilyTriggered, CutTriggered, sc]

/-- **Phase VIII Theorem (`single_shot_posterior_error_below_half`):**
    Isolates the static single-shot posterior error inequality from the stronger dynamic
    consensus-attractor threshold `q > q_c = 3 - 2√2` in
    `stage4_transboundary_minimax_dominates_stage3_endogenous`:
    for EVERY positive outside-audit rate `q ∈ (0, 1]` and residual error `ε ∈ [0, 1/2)`,
    the single-shot mixture error `(1 - q) * (1 / 2) + q * ε` is nonnegative and strictly
    below `1 / 2`. -/
theorem single_shot_posterior_error_below_half (q ε : ℝ)
    (hq : 0 < q) (hu : q ≤ 1) (h0 : 0 ≤ ε) (he : ε < 1 / 2) :
    0 ≤ (1 - q) * (1 / 2) + q * ε ∧ (1 - q) * (1 / 2) + q * ε < 1 / 2 := by
  constructor
  · exact add_nonneg (mul_nonneg (sub_nonneg.mpr hu) (by norm_num)) (mul_nonneg hq.le h0)
  · nlinarith [mul_pos hq (sub_pos.mpr he)]

end PhaseVIIIBridgeAndScopeHardening

end Noetarium.Semantics.OpenFormalismsSynthesis

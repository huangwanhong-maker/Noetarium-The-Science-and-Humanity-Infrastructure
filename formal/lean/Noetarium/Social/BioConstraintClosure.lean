import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Finset.Basic
import Mathlib.Data.Finset.Card
import Mathlib.Data.Matrix.Basic
import Mathlib.Data.Matrix.Mul
import Mathlib.Data.Rat.Defs
import Mathlib.LinearAlgebra.Dimension.Constructions
import Mathlib.LinearAlgebra.Dimension.Finrank
import Mathlib.LinearAlgebra.Matrix.ToLin
import Mathlib.Tactic

/-!
# Noetarium.Social.BioConstraintClosure

Faithful (`F2`) order-theoretic, relational, information-theoretic, and linear-algebraic
formalization of open-ended biological evolution, coinductive constraint closure, and
limited anticipation (Wave 4 Paper P07; ADR 0235):

1. **Coinductive Constraint Closure (`Prop 18`, Greatest Fixed Point vs. Inductive Closure):**
   For any finite ambient reaction set `R_all : Finset R` and monotone, deflationary
   self-maintenance operator `Phi : Finset R -> Finset R`, proves exact convergence of
   downward pruning `Phi^[k] R_all` in at most `|R_all|` steps (`gfp_converges_le_card`),
   Knaster-Tarski greatest-fixed-point characterization (`gfp_is_fixedPoint`, `gfp_greatest`),
   and existence iff nonempty greatest fixed point (`gfp_nonempty_iff_exists_selfMaintaining`).
   Instantiates `typedClosureOp` on finite typed reaction/enablement networks
   (`typedClosureOp_monotone_deflationary`), proves exact `100%` agreement with Hordijk-Steel
   polynomial RAF on untyped networks (`coinductive_eq_raf_when_untyped`), and constructs an
   explicit finite catalytic-constraint scaffold witnessing strict separation between
   coinductive typed constraint closure and bare-food inductive closure
   (`coinductive_strictly_extends_inductive`).
2. **Representational Coding vs. Affordance Enablement Separation (`Review-I` L1350):**
   Proves that any lumpable latent-variable refinement inside a fixed state space `X`
   preserves quotient reachability identically (`latent_refinement_preserves_quotient_reachability`),
   whereas genuine physical enablement / exaptation monotonically preserves prior affordances
   (`enablement_monotone_reachable`) and strictly enlarges reachable affordances beyond any
   lumpable latent refinement of the pre-enablement system
   (`enablement_strictly_enlarges_reachable`).
3. **Indistinguishable-History `>= 1/2` Anticipation Bound (`Review-I` L1352):**
   Over arbitrary finite history spaces, proves that any deterministic or randomized predictor
   facing two admissible worlds with identical pre-fork history distributions satisfies
   `err0 + err1 = 1` (`anticipation_error_sum_eq_one`) and worst-case error `>= 1/2` with
   tight attainment at `1/2` (`anticipation_half_lower_bound`), together with the generalized
   Le Cam total-variation tradeoff `(1 - tvDist mu1 mu2) / 2 <= max err0 err1`
   (`anticipation_tv_lower_bound`).
4. **Stochastic-Bisimulation Split Witness (`TV / 2`) and Kalman/Krylov Archive-Repair
   Dimension (`Foundations-II` P07 Thm 1):**
   Proves the exact `TV / 2` worst-case loss lower bound for merging distinct transition
   laws with midpoint attainment (`bisimulation_split_tv_half_bound`), verifies the worked
   bracket-orientation exaptation witness (`bracket_exaptation_split_witness`), proves
   `<= n - 1` Krylov observability stabilization (`krylov_observability_stabilizes_le_n_sub_one`),
   characterizes zero repair dimension (`archive_repair_zero_iff_contained`), proves the exact
   necessary and constructively attainable archive-repair dimension
   `d = dim(col A + V') - rank A` over `Q` (`archive_repair_dim_exact`), and proves nonlinear
   unrecoverability via indistinguishable probability laws whenever `f notin col A`
   (`archive_noncontained_indistinguishable_laws`).
-/

namespace Noetarium.Social.BioConstraintClosure

open scoped BigOperators
open Matrix

/-! ## 1. Coinductive Constraint Closure (`Prop 18`) and Typed Reaction Networks -/

/-- A self-maintenance pruning operator on subsets of a finite reaction set is
    monotone and deflationary. -/
structure PruningOp (R : Type) [DecidableEq R] where
  op : Finset R → Finset R
  mono : ∀ ⦃A B : Finset R⦄, A ⊆ B → op A ⊆ op B
  defl : ∀ A : Finset R, op A ⊆ A

/-- The canonical greatest-fixed-point candidate obtained by iterating downward pruning
    `|R_all|` times from the full reaction set `R_all`. -/
def maxClosed {R : Type} [DecidableEq R] (P : PruningOp R) (R_all : Finset R) : Finset R :=
  P.op^[R_all.card] R_all

private lemma iter_succ_subset {R : Type} [DecidableEq R] (P : PruningOp R)
    (R_all : Finset R) (k : Nat) :
    P.op^[k + 1] R_all ⊆ P.op^[k] R_all := by
  rw [Function.iterate_succ_apply']
  exact P.defl (P.op^[k] R_all)

private lemma iter_fixed_of_step {R : Type} [DecidableEq R] (P : PruningOp R)
    (R_all : Finset R) {k : Nat} (hfix : P.op (P.op^[k] R_all) = P.op^[k] R_all) :
    ∀ m : Nat, P.op^[k + m] R_all = P.op^[k] R_all := by
  intro m
  induction m with
  | zero => simp
  | succ m ih =>
    rw [← Nat.add_assoc, Function.iterate_succ_apply', ih, hfix]

private lemma card_strict_descent {R : Type} [DecidableEq R] (P : PruningOp R)
    (R_all : Finset R) (k : Nat)
    (hNoFix : ∀ j < k, P.op (P.op^[j] R_all) ≠ P.op^[j] R_all) :
    (P.op^[k] R_all).card + k ≤ R_all.card := by
  induction k with
  | zero => simp
  | succ k ih =>
    have ih' := ih (fun j hj => hNoFix j (Nat.lt_succ_of_lt hj))
    have hsub : P.op^[k + 1] R_all ⊆ P.op^[k] R_all := iter_succ_subset P R_all k
    have hne : P.op^[k + 1] R_all ≠ P.op^[k] R_all := by
      rw [Function.iterate_succ_apply']
      exact hNoFix k (Nat.lt_succ_self k)
    have hssub : P.op^[k + 1] R_all ⊂ P.op^[k] R_all := Finset.ssubset_iff_subset_ne.mpr ⟨hsub, hne⟩
    have hlt : (P.op^[k + 1] R_all).card < (P.op^[k] R_all).card := Finset.card_lt_card hssub
    omega

/-- **Finite Convergence (`Prop 18`, Part 1):** Downward pruning from `R_all` reaches a fixed
    point in at most `|R_all|` steps, and `maxClosed P R_all` equals that fixed point. -/
theorem gfp_converges_le_card {R : Type} [DecidableEq R] (P : PruningOp R) (R_all : Finset R) :
    ∃ n ≤ R_all.card, P.op (P.op^[n] R_all) = P.op^[n] R_all ∧
      maxClosed P R_all = P.op^[n] R_all := by
  by_cases hExists : ∃ j < R_all.card, P.op (P.op^[j] R_all) = P.op^[j] R_all
  · rcases hExists with ⟨j, hjLt, hfix⟩
    refine ⟨j, Nat.le_of_lt hjLt, hfix, ?_⟩
    unfold maxClosed
    have hEq : R_all.card = j + (R_all.card - j) := by omega
    rw [hEq]
    exact iter_fixed_of_step P R_all hfix (R_all.card - j)
  · push Not at hExists
    have hCard := card_strict_descent P R_all R_all.card hExists
    have hZero : (P.op^[R_all.card] R_all).card = 0 := by omega
    have hEmpty : P.op^[R_all.card] R_all = ∅ := Finset.card_eq_zero.mp hZero
    have hFixEmpty : P.op (P.op^[R_all.card] R_all) = P.op^[R_all.card] R_all := by
      rw [hEmpty]
      exact Finset.subset_empty.mp (P.defl ∅)
    exact ⟨R_all.card, le_refl _, hFixEmpty, rfl⟩

/-- **Knaster-Tarski Fixed Point (`Prop 18`, Part 2):** `maxClosed P R_all` is a fixed point
    of the pruning operator `P.op`. -/
theorem gfp_is_fixedPoint {R : Type} [DecidableEq R] (P : PruningOp R) (R_all : Finset R) :
    P.op (maxClosed P R_all) = maxClosed P R_all := by
  rcases gfp_converges_le_card P R_all with ⟨n, _, hfix, hEq⟩
  rw [hEq]
  exact hfix

/-- **Knaster-Tarski Greatest Fixed Point (`Prop 18`, Part 3):** Every post-fixed point
    `X ⊆ R_all` satisfying `X ⊆ P.op X` is contained in `maxClosed P R_all`. -/
theorem gfp_greatest {R : Type} [DecidableEq R] (P : PruningOp R) (R_all X : Finset R)
    (hSub : X ⊆ R_all) (hPost : X ⊆ P.op X) :
    X ⊆ maxClosed P R_all := by
  have hIter : ∀ k : Nat, X ⊆ P.op^[k] R_all := by
    intro k
    induction k with
    | zero => simpa using hSub
    | succ k ih =>
      rw [Function.iterate_succ_apply']
      exact Finset.Subset.trans hPost (P.mono ih)
  exact hIter R_all.card

/-- **Existence Criterion (`Prop 18`, Part 4):** A nonempty self-maintaining subset
    `X ⊆ R_all` (`X ⊆ P.op X`) exists if and only if `maxClosed P R_all` is nonempty. -/
theorem gfp_nonempty_iff_exists_selfMaintaining {R : Type} [DecidableEq R]
    (P : PruningOp R) (R_all : Finset R) :
    (maxClosed P R_all).Nonempty ↔ ∃ X : Finset R, X ⊆ R_all ∧ X.Nonempty ∧ X ⊆ P.op X := by
  constructor
  · intro hNe
    have hSub : maxClosed P R_all ⊆ R_all := by
      have hAll : ∀ k : Nat, P.op^[k] R_all ⊆ R_all := by
        intro k
        induction k with
        | zero => exact Finset.Subset.refl R_all
        | succ k ih => exact Finset.Subset.trans (iter_succ_subset P R_all k) ih
      exact hAll R_all.card
    refine ⟨maxClosed P R_all, hSub, hNe, ?_⟩
    rw [gfp_is_fixedPoint P R_all]
  · rintro ⟨X, hSub, hNe, hPost⟩
    exact hNe.mono (gfp_greatest P R_all X hSub hPost)

/-! ### Typed Catalytic and Enabling-Constraint Reaction Networks -/

/-- A typed reaction over finite species `S`, separating consumed material substrates
    (`reactants`), material `products`, disjunctive `catalysts`, conjunctive enabling
    constraints (`enablers`), and structural constraints maintained while the reaction
    operates (`maintained`). -/
structure TypedReaction (S : Type) where
  reactants : Finset S
  products : Finset S
  catalysts : Finset S
  enablers : Finset S
  maintained : Finset S
  deriving DecidableEq

/-- A finite typed reaction/enablement network `(species, food, reactions)`. -/
structure TypedReactionNetwork (S : Type) where
  species : Finset S
  food : Finset S
  reactions : Finset (TypedReaction S)

/-- One-step material food closure under a reaction subset `R'`. -/
def materialStep {S : Type} [DecidableEq S] (R' : Finset (TypedReaction S))
    (X : Finset S) : Finset S :=
  X ∪ (R'.filter (fun r => r.reactants ⊆ X)).biUnion (fun r => r.products)

/-- Material food closure `cl_{R'}(F)` computed in `|species|` monotone steps from `food`. -/
def materialClosure {S : Type} [DecidableEq S] (net : TypedReactionNetwork S)
    (R' : Finset (TypedReaction S)) : Finset S :=
  (materialStep R')^[net.species.card] net.food

private lemma materialStep_mono {S : Type} [DecidableEq S]
    {R₁ R₂ : Finset (TypedReaction S)} {X₁ X₂ : Finset S}
    (hR : R₁ ⊆ R₂) (hX : X₁ ⊆ X₂) :
    materialStep R₁ X₁ ⊆ materialStep R₂ X₂ := by
  intro s hs
  unfold materialStep at hs ⊢
  rw [Finset.mem_union] at hs ⊢
  rcases hs with hsX | hsProd
  · exact Or.inl (hX hsX)
  · right
    rw [Finset.mem_biUnion] at hsProd ⊢
    rcases hsProd with ⟨r, hr, hsr⟩
    rw [Finset.mem_filter] at hr
    refine ⟨r, ?_, hsr⟩
    rw [Finset.mem_filter]
    exact ⟨hR hr.1, Finset.Subset.trans hr.2 hX⟩

private lemma materialClosure_mono {S : Type} [DecidableEq S] (net : TypedReactionNetwork S)
    {R₁ R₂ : Finset (TypedReaction S)} (hR : R₁ ⊆ R₂) :
    materialClosure net R₁ ⊆ materialClosure net R₂ := by
  unfold materialClosure
  have hIter : ∀ k : Nat, (materialStep R₁)^[k] net.food ⊆ (materialStep R₂)^[k] net.food := by
    intro k
    induction k with
    | zero => exact Finset.Subset.refl _
    | succ k ih =>
      rw [Function.iterate_succ_apply', Function.iterate_succ_apply']
      exact materialStep_mono hR ih
  exact hIter net.species.card

/-- Coinductive active species and constraint pool of a candidate organization `R'`:
    combines material food closure with constraints reciprocally maintained by `R'`. -/
def coinductivePool {S : Type} [DecidableEq S] (net : TypedReactionNetwork S)
    (R' : Finset (TypedReaction S)) : Finset S :=
  materialClosure net R' ∪ R'.biUnion (fun r => r.maintained)

private lemma coinductivePool_mono {S : Type} [DecidableEq S] (net : TypedReactionNetwork S)
    {R₁ R₂ : Finset (TypedReaction S)} (hR : R₁ ⊆ R₂) :
    coinductivePool net R₁ ⊆ coinductivePool net R₂ := by
  intro s hs
  unfold coinductivePool at hs ⊢
  rw [Finset.mem_union] at hs ⊢
  rcases hs with hMat | hMaint
  · exact Or.inl (materialClosure_mono net hR hMat)
  · right
    rw [Finset.mem_biUnion] at hMaint ⊢
    rcases hMaint with ⟨r, hr, hsr⟩
    exact ⟨r, hR hr, hsr⟩

/-- **Coinductive Typed Constraint-Closure Operator (`Phi_coind`):** keeps reactions whose
    material reactants are food-generated in `materialClosure net R'`, whose catalyst set
    (when nonempty) intersects `coinductivePool net R'`, and whose conjunctive typed
    enabling constraints all lie in `coinductivePool net R'`. -/
def typedClosureFilter {S : Type} [DecidableEq S] (net : TypedReactionNetwork S)
    (R' : Finset (TypedReaction S)) : Finset (TypedReaction S) :=
  let mat := materialClosure net R'
  let pool := coinductivePool net R'
  R'.filter (fun r =>
    r.reactants ⊆ mat ∧
    (r.catalysts = ∅ ∨ (r.catalysts ∩ pool).Nonempty) ∧
    r.enablers ⊆ pool)

/-- **Standard Polynomial RAF Operator (`Gamma_RAF`, Hordijk & Steel 2004):** keeps reactions
    whose reactants lie in `materialClosure net R'` and whose catalyst set (when nonempty)
    intersects `materialClosure net R'`, ignoring typed enabling constraints and maintained
    scaffolds. -/
def rafFilter {S : Type} [DecidableEq S] (net : TypedReactionNetwork S)
    (R' : Finset (TypedReaction S)) : Finset (TypedReaction S) :=
  let mat := materialClosure net R'
  R'.filter (fun r =>
    r.reactants ⊆ mat ∧
    (r.catalysts = ∅ ∨ (r.catalysts ∩ mat).Nonempty))

/-- **Monotonicity and Deflationarity of Coinductive Typed Constraint Closure:**
    `typedClosureFilter net` is a valid `PruningOp` satisfying Proposition 18. -/
def typedClosureOp {S : Type} [DecidableEq S] (net : TypedReactionNetwork S) :
    PruningOp (TypedReaction S) where
  op := typedClosureFilter net
  mono := by
    intro A B hAB r hr
    unfold typedClosureFilter at hr ⊢
    rw [Finset.mem_filter] at hr ⊢
    have hMat := materialClosure_mono net hAB
    have hPool := coinductivePool_mono net hAB
    refine ⟨hAB hr.1, Finset.Subset.trans hr.2.1 hMat, ?_, Finset.Subset.trans hr.2.2.2 hPool⟩
    rcases hr.2.2.1 with hEmp | ⟨c, hc⟩
    · exact Or.inl hEmp
    · right
      rw [Finset.mem_inter] at hc
      exact ⟨c, Finset.mem_inter.mpr ⟨hc.1, hPool hc.2⟩⟩
  defl := by
    intro A
    exact Finset.filter_subset _ A

/-- Standard Hordijk-Steel polynomial RAF operator packaged as a `PruningOp`. -/
def rafOp {S : Type} [DecidableEq S] (net : TypedReactionNetwork S) :
    PruningOp (TypedReaction S) where
  op := rafFilter net
  mono := by
    intro A B hAB r hr
    unfold rafFilter at hr ⊢
    rw [Finset.mem_filter] at hr ⊢
    have hMat := materialClosure_mono net hAB
    refine ⟨hAB hr.1, Finset.Subset.trans hr.2.1 hMat, ?_⟩
    rcases hr.2.2 with hEmp | ⟨c, hc⟩
    · exact Or.inl hEmp
    · right
      rw [Finset.mem_inter] at hc
      exact ⟨c, Finset.mem_inter.mpr ⟨hc.1, hMat hc.2⟩⟩
  defl := by
    intro A
    exact Finset.filter_subset _ A

/-- **Prop 18 Instantiation Theorem:** `typedClosureFilter net` is monotone and deflationary,
    so its greatest fixed point `maxClosed (typedClosureOp net) net.reactions` exists,
    stabilizes in `<= |net.reactions|` steps, and contains every self-maintaining typed subset. -/
theorem typedClosureOp_monotone_deflationary {S : Type} [DecidableEq S]
    (net : TypedReactionNetwork S) :
    (∀ ⦃A B : Finset (TypedReaction S)⦄, A ⊆ B →
      typedClosureFilter net A ⊆ typedClosureFilter net B) ∧
    (∀ A : Finset (TypedReaction S), typedClosureFilter net A ⊆ A) :=
  ⟨(typedClosureOp net).mono, (typedClosureOp net).defl⟩

/-- **Matched Adverse Control Theorem (`100%` Agreement on Untyped Networks):**
    Whenever a network carries no typed enabling constraints and no non-material scaffold
    maintenance (`enablers = ∅` and `maintained = ∅` for all reactions), coinductive typed
    constraint closure agrees identically with Hordijk-Steel polynomial RAF. -/
theorem coinductive_eq_raf_when_untyped {S : Type} [DecidableEq S]
    (net : TypedReactionNetwork S)
    (hUntyped : ∀ r ∈ net.reactions, r.enablers = ∅ ∧ r.maintained = ∅) :
    maxClosed (typedClosureOp net) net.reactions = maxClosed (rafOp net) net.reactions := by
  have hStep : ∀ R' : Finset (TypedReaction S), R' ⊆ net.reactions →
      typedClosureFilter net R' = rafFilter net R' := by
    intro R' hSub
    have hPoolEq : coinductivePool net R' = materialClosure net R' := by
      unfold coinductivePool
      have hBiEmp : R'.biUnion (fun r => r.maintained) = ∅ := by
        ext s
        simp only [Finset.mem_biUnion, Finset.notMem_empty, iff_false, not_exists, not_and]
        intro r hr
        rw [(hUntyped r (hSub hr)).2]
        simp
      rw [hBiEmp, Finset.union_empty]
    ext r
    unfold typedClosureFilter rafFilter
    rw [Finset.mem_filter, Finset.mem_filter, hPoolEq]
    constructor
    · intro h
      exact ⟨h.1, h.2.1, h.2.2.1⟩
    · intro h
      refine ⟨h.1, h.2.1, h.2.2, ?_⟩
      rw [(hUntyped r (hSub h.1)).1]
      exact Finset.empty_subset _
  have hIter : ∀ k : Nat,
      (typedClosureOp net).op^[k] net.reactions = (rafOp net).op^[k] net.reactions ∧
      (rafOp net).op^[k] net.reactions ⊆ net.reactions := by
    intro k
    induction k with
    | zero => exact ⟨rfl, Finset.Subset.refl _⟩
    | succ k ih =>
      rw [Function.iterate_succ_apply', Function.iterate_succ_apply', ih.1]
      have hEq := hStep ((rafOp net).op^[k] net.reactions) ih.2
      refine ⟨hEq, Finset.Subset.trans ((rafOp net).defl _) ih.2⟩
  exact (hIter net.reactions.card).1

/-- Bare-food inductive bootstrapping step: a reaction can fire from current species `X`
    only when its reactants, at least one catalyst (if required), AND all of its enabling
    constraints are already present in `X`. -/
def inductiveBootStep {S : Type} [DecidableEq S] (R_all : Finset (TypedReaction S))
    (X : Finset S) : Finset S :=
  let fireable := R_all.filter (fun r =>
    r.reactants ⊆ X ∧
    (r.catalysts = ∅ ∨ (r.catalysts ∩ X).Nonempty) ∧
    r.enablers ⊆ X)
  X ∪ fireable.biUnion (fun r => r.products ∪ r.maintained)

/-- Species reachable inductively from bare food `net.food` without an initial enabling
    scaffold. -/
def inductiveBootSpecies {S : Type} [DecidableEq S] (net : TypedReactionNetwork S) : Finset S :=
  (inductiveBootStep net.reactions)^[net.species.card] net.food

/-- Reactions fireable within the bare-food inductive closure. -/
def inductiveBootReactions {S : Type} [DecidableEq S] (net : TypedReactionNetwork S) :
    Finset (TypedReaction S) :=
  let X := inductiveBootSpecies net
  net.reactions.filter (fun r =>
    r.reactants ⊆ X ∧
    (r.catalysts = ∅ ∨ (r.catalysts ∩ X).Nonempty) ∧
    r.enablers ⊆ X)

/-- Concrete 4-species alphabet for a minimal reciprocal constraint-closure loop:
    two external food substrates (`f1, f2`) and two mutually enabling constraints (`c1, c2`). -/
inductive ScaffoldSpecies where
  | f1 | f2 | c1 | c2
  deriving DecidableEq, Repr

private def rxnMaintainC1 : TypedReaction ScaffoldSpecies :=
  { reactants := {ScaffoldSpecies.f1}
    products := ∅
    catalysts := ∅
    enablers := {ScaffoldSpecies.c2}
    maintained := {ScaffoldSpecies.c1} }

private def rxnMaintainC2 : TypedReaction ScaffoldSpecies :=
  { reactants := {ScaffoldSpecies.f2}
    products := ∅
    catalysts := ∅
    enablers := {ScaffoldSpecies.c1}
    maintained := {ScaffoldSpecies.c2} }

/-- Minimal typed catalytic/constraint network witnessing reciprocal Montevil-Mossio
    constraint closure (`c1` enables maintenance of `c2` from `f2`, and `c2` enables
    maintenance of `c1` from `f1`). -/
def mutualScaffoldNet : TypedReactionNetwork ScaffoldSpecies :=
  { species := {ScaffoldSpecies.f1, ScaffoldSpecies.f2, ScaffoldSpecies.c1, ScaffoldSpecies.c2}
    food := {ScaffoldSpecies.f1, ScaffoldSpecies.f2}
    reactions := {rxnMaintainC1, rxnMaintainC2} }

private lemma rxnMaintain_ne : rxnMaintainC1 ≠ rxnMaintainC2 := by
  intro hEq
  have hReact : rxnMaintainC1.reactants = rxnMaintainC2.reactants :=
    congrArg TypedReaction.reactants hEq
  have hMem : ScaffoldSpecies.f1 ∈ rxnMaintainC2.reactants := by
    rw [← hReact]
    simp [rxnMaintainC1]
  simp [rxnMaintainC2] at hMem

private lemma mutualScaffold_inductive_step_fixed :
    inductiveBootStep mutualScaffoldNet.reactions mutualScaffoldNet.food =
      mutualScaffoldNet.food := by
  unfold inductiveBootStep
  have hFilt :
      mutualScaffoldNet.reactions.filter (fun r =>
        r.reactants ⊆ mutualScaffoldNet.food ∧
        (r.catalysts = ∅ ∨ (r.catalysts ∩ mutualScaffoldNet.food).Nonempty) ∧
        r.enablers ⊆ mutualScaffoldNet.food) = ∅ := by
    ext r
    simp only [Finset.mem_filter, Finset.notMem_empty, iff_false, not_and]
    intro hr _ _ hEnab
    have hrCases : r = rxnMaintainC1 ∨ r = rxnMaintainC2 := by
      simpa [mutualScaffoldNet] using hr
    rcases hrCases with rfl | rfl
    · have hc2 : ScaffoldSpecies.c2 ∈ mutualScaffoldNet.food :=
        hEnab (by simp [rxnMaintainC1])
      simp [mutualScaffoldNet] at hc2
    · have hc1 : ScaffoldSpecies.c1 ∈ mutualScaffoldNet.food :=
        hEnab (by simp [rxnMaintainC2])
      simp [mutualScaffoldNet] at hc1
  dsimp only
  rw [hFilt, Finset.biUnion_empty, Finset.union_empty]

private lemma mutualScaffold_inductive_species :
    inductiveBootSpecies mutualScaffoldNet = mutualScaffoldNet.food := by
  unfold inductiveBootSpecies
  have hIter : ∀ k : Nat,
      (inductiveBootStep mutualScaffoldNet.reactions)^[k] mutualScaffoldNet.food =
        mutualScaffoldNet.food := by
    intro k
    induction k with
    | zero => rfl
    | succ k ih =>
      rw [Function.iterate_succ_apply', ih]
      exact mutualScaffold_inductive_step_fixed
  exact hIter mutualScaffoldNet.species.card

private lemma mutualScaffold_food_sub_material :
    mutualScaffoldNet.food ⊆ materialClosure mutualScaffoldNet mutualScaffoldNet.reactions := by
  unfold materialClosure
  have hIter : ∀ k : Nat,
      mutualScaffoldNet.food ⊆
        (materialStep mutualScaffoldNet.reactions)^[k] mutualScaffoldNet.food := by
    intro k
    induction k with
    | zero => exact Finset.Subset.refl _
    | succ k ih =>
      rw [Function.iterate_succ_apply']
      exact Finset.Subset.trans ih Finset.subset_union_left
  exact hIter mutualScaffoldNet.species.card

private lemma mutualScaffold_coinductive_fixed :
    typedClosureFilter mutualScaffoldNet mutualScaffoldNet.reactions =
      mutualScaffoldNet.reactions := by
  ext r
  unfold typedClosureFilter
  rw [Finset.mem_filter]
  constructor
  · exact fun h => h.1
  · intro hr
    refine ⟨hr, ?_, ?_, ?_⟩
    · have hrCases : r = rxnMaintainC1 ∨ r = rxnMaintainC2 := by
        simpa [mutualScaffoldNet] using hr
      rcases hrCases with rfl | rfl
      · exact Finset.Subset.trans (by simp [rxnMaintainC1, mutualScaffoldNet])
          mutualScaffold_food_sub_material
      · exact Finset.Subset.trans (by simp [rxnMaintainC2, mutualScaffoldNet])
          mutualScaffold_food_sub_material
    · have hrCases : r = rxnMaintainC1 ∨ r = rxnMaintainC2 := by
        simpa [mutualScaffoldNet] using hr
      rcases hrCases with rfl | rfl
      · exact Or.inl rfl
      · exact Or.inl rfl
    · have hrCases : r = rxnMaintainC1 ∨ r = rxnMaintainC2 := by
        simpa [mutualScaffoldNet] using hr
      rcases hrCases with rfl | rfl
      · intro s hs
        have hsEq : s = ScaffoldSpecies.c2 := by simpa [rxnMaintainC1] using hs
        subst hsEq
        unfold coinductivePool
        rw [Finset.mem_union]
        right
        rw [Finset.mem_biUnion]
        exact ⟨rxnMaintainC2, by simp [mutualScaffoldNet], by simp [rxnMaintainC2]⟩
      · intro s hs
        have hsEq : s = ScaffoldSpecies.c1 := by simpa [rxnMaintainC2] using hs
        subst hsEq
        unfold coinductivePool
        rw [Finset.mem_union]
        right
        rw [Finset.mem_biUnion]
        exact ⟨rxnMaintainC1, by simp [mutualScaffoldNet], by simp [rxnMaintainC1]⟩

/-- **Strict Separation of Coinductive Constraint Closure from Food-Generated Inductive
    Closure:** On `mutualScaffoldNet`, bare-food inductive closure fires zero reactions
    (the enabling scaffold `(c1, c2)` is unreachable from bare food `{f1, f2}`), whereas the
    coinductive typed greatest fixed point recovers the full 2-reaction self-maintaining loop. -/
theorem coinductive_strictly_extends_inductive :
    inductiveBootReactions mutualScaffoldNet = ∅ ∧
    maxClosed (typedClosureOp mutualScaffoldNet) mutualScaffoldNet.reactions =
      mutualScaffoldNet.reactions ∧
    (inductiveBootReactions mutualScaffoldNet).card <
      (maxClosed (typedClosureOp mutualScaffoldNet) mutualScaffoldNet.reactions).card := by
  have hInd : inductiveBootReactions mutualScaffoldNet = ∅ := by
    unfold inductiveBootReactions
    rw [mutualScaffold_inductive_species]
    ext r
    simp only [Finset.mem_filter, Finset.notMem_empty, iff_false, not_and]
    intro hr _ _ hEnab
    have hrCases : r = rxnMaintainC1 ∨ r = rxnMaintainC2 := by
      simpa [mutualScaffoldNet] using hr
    rcases hrCases with rfl | rfl
    · have hc2 : ScaffoldSpecies.c2 ∈ mutualScaffoldNet.food :=
        hEnab (by simp [rxnMaintainC1])
      simp [mutualScaffoldNet] at hc2
    · have hc1 : ScaffoldSpecies.c1 ∈ mutualScaffoldNet.food :=
        hEnab (by simp [rxnMaintainC2])
      simp [mutualScaffoldNet] at hc1
  have hCoind :
      maxClosed (typedClosureOp mutualScaffoldNet) mutualScaffoldNet.reactions =
        mutualScaffoldNet.reactions := by
    unfold maxClosed
    have hIter : ∀ k : Nat,
        (typedClosureOp mutualScaffoldNet).op^[k] mutualScaffoldNet.reactions =
          mutualScaffoldNet.reactions := by
      intro k
      induction k with
      | zero => rfl
      | succ k ih =>
        rw [Function.iterate_succ_apply', ih]
        exact mutualScaffold_coinductive_fixed
    exact hIter mutualScaffoldNet.reactions.card
  refine ⟨hInd, hCoind, ?_⟩
  rw [hInd, hCoind, Finset.card_empty]
  have hCardPos : 0 < mutualScaffoldNet.reactions.card := by
    exact Finset.card_pos.mpr ⟨rxnMaintainC1, by simp [mutualScaffoldNet]⟩
  exact hCardPos

/-! ## 2. Representational Coding vs. Affordance Enablement Separation (`Review-I` L1350) -/

/-- Multi-step reachability in a labeled transition system `(X, step)`. -/
inductive Reachable {X A : Type} (step : X → A → X → Prop) (x0 : X) : X → Prop where
  | refl : Reachable step x0 x0
  | step {x1 x2 : X} {a : A} : Reachable step x0 x1 → step x1 a x2 → Reachable step x0 x2

/-- **Lumpable Latent-Variable Refinement Preserves Quotient Reachability:**
    Adding latent coordinates inside a fixed state space without changing projected transition
    permissions (forward soundness plus backward lifting) preserves the set of reachable
    coarse states identically. -/
theorem latent_refinement_preserves_quotient_reachability
    {X X_fine A : Type}
    (step : X → A → X → Prop) (step_fine : X_fine → A → X_fine → Prop)
    (q : X_fine → X)
    (hSound : ∀ x1 a x2, step_fine x1 a x2 → step (q x1) a (q x2))
    (hLift : ∀ x1 a y2, step (q x1) a y2 → ∃ x2, q x2 = y2 ∧ step_fine x1 a x2)
    (x0 : X_fine) (y : X) :
    Reachable step (q x0) y ↔ ∃ x, q x = y ∧ Reachable step_fine x0 x := by
  constructor
  · intro hReach
    induction hReach with
    | refl => exact ⟨x0, rfl, Reachable.refl⟩
    | @step y1 y2 a _ hStep ih =>
      rcases ih with ⟨x1, hq1, hReachFine⟩
      rw [← hq1] at hStep
      rcases hLift x1 a y2 hStep with ⟨x2, hq2, hFineStep⟩
      exact ⟨x2, hq2, Reachable.step hReachFine hFineStep⟩
  · rintro ⟨x, rfl, hReachFine⟩
    induction hReachFine with
    | refl => exact Reachable.refl
    | @step x1 x2 a _ hFineStep ih =>
      exact Reachable.step ih (hSound x1 a x2 hFineStep)

/-- **Monotonicity of Physical Enablement:** Adding enabled transitions preserves every
    previously reachable affordance. -/
theorem enablement_monotone_reachable {X A : Type}
    (step1 step2 : X → A → X → Prop)
    (hExt : ∀ x a y, step1 x a y → step2 x a y)
    {x0 y : X} (hReach : Reachable step1 x0 y) :
    Reachable step2 x0 y := by
  induction hReach with
  | refl => exact Reachable.refl
  | step _ hStep ih => exact Reachable.step ih (hExt _ _ _ hStep)

/-- States of the Funk et al. (2020) lung-to-gas-bladder enablement transition model:
    ancestral ventral respiratory lung, dorsoventral connective scaffold, and exapted
    dorsal hydrostatic gas-bladder buoyancy affordance. -/
inductive ExaptationState where
  | ancestralLung
  | scaffoldVariant
  | dorsalGasBladder
  deriving DecidableEq, Repr

/-- Actions available in the exaptation transition model. -/
inductive ExaptationAction where
  | neutralDrift
  | enableBuoyancy
  deriving DecidableEq, Repr

/-- Pre-enablement transition relation: neutral drift toggles between `ancestralLung` and
    `scaffoldVariant`, while hydrostatic buoyancy (`dorsalGasBladder`) is unenabled. -/
def preEnablementStep : ExaptationState → ExaptationAction → ExaptationState → Prop
  | .ancestralLung, .neutralDrift, .scaffoldVariant => True
  | .scaffoldVariant, .neutralDrift, .ancestralLung => True
  | _, _, _ => False

/-- Post-enablement transition relation: retains all pre-enablement transitions and unlocks
    the physical dorsal gas-bladder buoyancy affordance from `scaffoldVariant`. -/
def postEnablementStep : ExaptationState → ExaptationAction → ExaptationState → Prop
  | .ancestralLung, .neutralDrift, .scaffoldVariant => True
  | .scaffoldVariant, .neutralDrift, .ancestralLung => True
  | .scaffoldVariant, .enableBuoyancy, .dorsalGasBladder => True
  | _, _, _ => False

private lemma preEnablement_never_dorsal {s : ExaptationState}
    (h : Reachable preEnablementStep .ancestralLung s) :
    s ≠ .dorsalGasBladder := by
  induction h with
  | refl => decide
  | @step s1 s2 a _ hStep _ =>
    cases s1 <;> cases a <;> cases s2 <;> simp [preEnablementStep] at hStep ⊢

/-- **Genuine Physical Enablement Strictly Enlarges Reachable Affordances:**
    Post-enablement reachability strictly extends pre-enablement reachability to
    `dorsalGasBladder`, and no lumpable latent-variable refinement of `preEnablementStep`
    can reach any state projecting to `dorsalGasBladder`. -/
theorem enablement_strictly_enlarges_reachable :
    (∀ s, Reachable preEnablementStep .ancestralLung s →
      Reachable postEnablementStep .ancestralLung s) ∧
    ¬ Reachable preEnablementStep .ancestralLung .dorsalGasBladder ∧
    Reachable postEnablementStep .ancestralLung .dorsalGasBladder ∧
    (∀ {X_fine : Type} (step_fine : X_fine → ExaptationAction → X_fine → Prop)
       (q : X_fine → ExaptationState) (x0 : X_fine),
       q x0 = .ancestralLung →
       (∀ x1 a x2, step_fine x1 a x2 → preEnablementStep (q x1) a (q x2)) →
       (∀ x1 a y2, preEnablementStep (q x1) a y2 → ∃ x2, q x2 = y2 ∧ step_fine x1 a x2) →
       ¬ ∃ x, q x = .dorsalGasBladder ∧ Reachable step_fine x0 x) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro s hs
    refine enablement_monotone_reachable preEnablementStep postEnablementStep ?_ hs
    intro x a y hxy
    cases x <;> cases a <;> cases y <;> simp [preEnablementStep, postEnablementStep] at hxy ⊢
  · intro hBad
    exact preEnablement_never_dorsal hBad rfl
  · exact @Reachable.step _ _ postEnablementStep .ancestralLung .scaffoldVariant
      .dorsalGasBladder .enableBuoyancy
      (@Reachable.step _ _ postEnablementStep .ancestralLung .ancestralLung
        .scaffoldVariant .neutralDrift Reachable.refl trivial)
      trivial
  · intro X_fine step_fine q x0 hq0 hSound hLift hEx
    have hPre : Reachable preEnablementStep (q x0) .dorsalGasBladder :=
      (latent_refinement_preserves_quotient_reachability
        preEnablementStep step_fine q hSound hLift x0 .dorsalGasBladder).mpr hEx
    rw [hq0] at hPre
    exact preEnablement_never_dorsal hPre rfl

/-! ## 3. Indistinguishable-History `>= 1/2` Anticipation Bound (`Review-I` L1352) -/

/-- Total variation distance `(1/2) * sum_i |p i - q i|` on finite rational distributions. -/
def tvDist {H : Type} [Fintype H] (p q : H → ℚ) : ℚ :=
  (1 / 2 : ℚ) * ∑ h : H, |p h - q h|

/-- Expected error of a randomized predictor `pi : H -> Q` (outputting 1 with probability
    `pi h`) in World 0 where the novel test has true outcome 0. -/
def anticipationErr0 {H : Type} [Fintype H] (mu0 pi : H → ℚ) : ℚ :=
  ∑ h : H, mu0 h * pi h

/-- Expected error of a randomized predictor `pi : H -> Q` in World 1 where the novel test
    has true outcome 1. -/
def anticipationErr1 {H : Type} [Fintype H] (mu1 pi : H → ℚ) : ℚ :=
  ∑ h : H, mu1 h * (1 - pi h)

/-- **Exact Complementary Error Sum Under Indistinguishable Histories:**
    When two worlds assign identical probability distributions `mu0 = mu1` to all observable
    prefixes up to time `t`, the sum of expected errors of any predictor equals 1. -/
theorem anticipation_error_sum_eq_one {H : Type} [Fintype H]
    (mu0 mu1 pi : H → ℚ)
    (hSum0 : ∑ h : H, mu0 h = 1)
    (hIndist : ∀ h : H, mu0 h = mu1 h) :
    anticipationErr0 mu0 pi + anticipationErr1 mu1 pi = 1 := by
  unfold anticipationErr0 anticipationErr1
  rw [← Finset.sum_add_distrib]
  have hTerm : ∀ h : H, mu0 h * pi h + mu1 h * (1 - pi h) = mu0 h := by
    intro h
    rw [← hIndist h]
    ring
  simp_rw [hTerm]
  exact hSum0

/-- **Indistinguishable-History `>= 1/2` Worst-Case Anticipation Bound (`Review-I` L1352):**
    For any two worlds sharing identical history distributions up to time `t`, every
    deterministic or randomized predictor suffers worst-case error at least `1/2`, and the
    uniform coin-flip predictor `pi h = 1/2` attains exact equality `1/2`. -/
theorem anticipation_half_lower_bound {H : Type} [Fintype H]
    (mu0 mu1 : H → ℚ)
    (hSum0 : ∑ h : H, mu0 h = 1)
    (hIndist : ∀ h : H, mu0 h = mu1 h) :
    (∀ pi : H → ℚ, (1 / 2 : ℚ) ≤ max (anticipationErr0 mu0 pi) (anticipationErr1 mu1 pi)) ∧
    max (anticipationErr0 mu0 (fun _ => (1 / 2 : ℚ)))
        (anticipationErr1 mu1 (fun _ => (1 / 2 : ℚ))) = (1 / 2 : ℚ) := by
  constructor
  · intro pi
    have hEq := anticipation_error_sum_eq_one mu0 mu1 pi hSum0 hIndist
    have h0 : anticipationErr0 mu0 pi ≤ max (anticipationErr0 mu0 pi) (anticipationErr1 mu1 pi) :=
      le_max_left _ _
    have h1 : anticipationErr1 mu1 pi ≤ max (anticipationErr0 mu0 pi) (anticipationErr1 mu1 pi) :=
      le_max_right _ _
    linarith
  · have hErr0 : anticipationErr0 mu0 (fun _ => (1 / 2 : ℚ)) = (1 / 2 : ℚ) := by
      unfold anticipationErr0
      rw [← Finset.sum_mul, hSum0]
      ring
    have hErr1 : anticipationErr1 mu1 (fun _ => (1 / 2 : ℚ)) = (1 / 2 : ℚ) := by
      unfold anticipationErr1
      have hSimp : ∀ h : H, mu1 h * (1 - (1 / 2 : ℚ)) = mu0 h * (1 / 2 : ℚ) := by
        intro h
        rw [← hIndist h]
        ring
      simp_rw [hSimp]
      rw [← Finset.sum_mul, hSum0]
      ring
    rw [hErr0, hErr1, max_self]

/-- **Generalized Le Cam Anticipation Bound:** Even when prefix laws `mu0, mu1` differ,
    every randomized predictor `pi : H -> [0, 1]` suffers worst-case anticipation error at
    least `(1 - tvDist mu0 mu1) / 2`. -/
theorem anticipation_tv_lower_bound {H : Type} [Fintype H]
    (mu0 mu1 pi : H → ℚ)
    (hSum0 : ∑ h : H, mu0 h = 1) (hSum1 : ∑ h : H, mu1 h = 1)
    (hPi : ∀ h : H, 0 ≤ pi h ∧ pi h ≤ 1) :
    (1 - tvDist mu0 mu1) / 2 ≤ max (anticipationErr0 mu0 pi) (anticipationErr1 mu1 pi) := by
  have hSumLe : 1 - tvDist mu0 mu1 ≤ anticipationErr0 mu0 pi + anticipationErr1 mu1 pi := by
    have hPoint : ∀ h : H,
        (mu0 h + mu1 h - |mu0 h - mu1 h|) / 2 ≤ mu0 h * pi h + mu1 h * (1 - pi h) := by
      intro h
      rcases hPi h with ⟨hp0, hp1⟩
      rcases le_or_gt (mu0 h) (mu1 h) with hle | hlt
      · have habs : |mu0 h - mu1 h| = mu1 h - mu0 h := by
          rw [abs_of_nonpos (by linarith)]
          ring
        rw [habs]
        nlinarith
      · have habs : |mu0 h - mu1 h| = mu0 h - mu1 h := abs_of_nonneg (by linarith)
        rw [habs]
        nlinarith
    have hTot := Finset.sum_le_sum (s := (Finset.univ : Finset H)) (fun h _ => hPoint h)
    have hLhs :
        (∑ h : H, (mu0 h + mu1 h - |mu0 h - mu1 h|) / 2) = 1 - tvDist mu0 mu1 := by
      unfold tvDist
      have hRewrite :
          (∑ h : H, (mu0 h + mu1 h - |mu0 h - mu1 h|) / 2) =
          (1 / 2 : ℚ) * ((∑ h : H, mu0 h) + (∑ h : H, mu1 h) - ∑ h : H, |mu0 h - mu1 h|) := by
        rw [← Finset.sum_add_distrib, ← Finset.sum_sub_distrib, Finset.mul_sum]
        refine Finset.sum_congr rfl (fun h _ => ?_)
        ring
      rw [hRewrite, hSum0, hSum1]
      ring
    rw [hLhs, Finset.sum_add_distrib] at hTot
    exact hTot
  have h0 : anticipationErr0 mu0 pi ≤ max (anticipationErr0 mu0 pi) (anticipationErr1 mu1 pi) :=
    le_max_left _ _
  have h1 : anticipationErr1 mu1 pi ≤ max (anticipationErr0 mu0 pi) (anticipationErr1 mu1 pi) :=
    le_max_right _ _
  linarith

/-! ## 4. Stochastic-Bisimulation Split Witness (`TV / 2`) -/

private lemma tvDist_triangle {H : Type} [Fintype H] (p q v : H → ℚ) :
    tvDist p q ≤ tvDist p v + tvDist v q := by
  unfold tvDist
  rw [← mul_add, ← Finset.sum_add_distrib]
  have hHalf : (0 : ℚ) ≤ 1 / 2 := by norm_num
  refine mul_le_mul_of_nonneg_left ?_ hHalf
  refine Finset.sum_le_sum (fun h _ => ?_)
  exact abs_sub_le (p h) (v h) (q h)

private lemma tvDist_symm {H : Type} [Fintype H] (p q : H → ℚ) :
    tvDist p q = tvDist q p := by
  unfold tvDist
  congr 1
  refine Finset.sum_congr rfl (fun h _ => abs_sub_comm (p h) (q h))

/-- **Stochastic-Bisimulation Split Witness (`Review-I` Eq. 2, `TV / 2`):**
    If two states merged in an old quotient type induce distinct transition laws `p_x, p_y`
    under a new test, every single type-level prediction `v` suffers worst-case total
    variation error at least `(1/2) * tvDist p_x p_y`, with exact attainment by the midpoint
    `(p_x + p_y) / 2`. -/
theorem bisimulation_split_tv_half_bound {k : Nat} (p_x p_y : Fin k → ℚ) :
    (∀ v : Fin k → ℚ, (1 / 2 : ℚ) * tvDist p_x p_y ≤ max (tvDist p_x v) (tvDist p_y v)) ∧
    max (tvDist p_x (fun i => (p_x i + p_y i) / 2))
        (tvDist p_y (fun i => (p_x i + p_y i) / 2)) = (1 / 2 : ℚ) * tvDist p_x p_y := by
  constructor
  · intro v
    have hTri : tvDist p_x p_y ≤ tvDist p_x v + tvDist p_y v := by
      have h1 := tvDist_triangle p_x p_y v
      rw [tvDist_symm v p_y] at h1
      exact h1
    have hL : tvDist p_x v ≤ max (tvDist p_x v) (tvDist p_y v) := le_max_left _ _
    have hR : tvDist p_y v ≤ max (tvDist p_x v) (tvDist p_y v) := le_max_right _ _
    linarith
  · have hMidX : tvDist p_x (fun i => (p_x i + p_y i) / 2) = (1 / 2 : ℚ) * tvDist p_x p_y := by
      unfold tvDist
      have hTerm : ∀ i : Fin k, |p_x i - (p_x i + p_y i) / 2| = (1 / 2 : ℚ) * |p_x i - p_y i| := by
        intro i
        have hEq : p_x i - (p_x i + p_y i) / 2 = (1 / 2 : ℚ) * (p_x i - p_y i) := by ring
        rw [hEq, abs_mul, abs_of_nonneg (by norm_num : (0 : ℚ) ≤ 1 / 2)]
      simp_rw [hTerm]
      rw [← Finset.mul_sum]
    have hMidY : tvDist p_y (fun i => (p_x i + p_y i) / 2) = (1 / 2 : ℚ) * tvDist p_x p_y := by
      unfold tvDist
      have hTerm : ∀ i : Fin k, |p_y i - (p_x i + p_y i) / 2| = (1 / 2 : ℚ) * |p_x i - p_y i| := by
        intro i
        have hEq : p_y i - (p_x i + p_y i) / 2 = -(1 / 2 : ℚ) * (p_x i - p_y i) := by ring
        rw [hEq, abs_mul, abs_neg, abs_of_nonneg (by norm_num : (0 : ℚ) ≤ 1 / 2)]
      simp_rw [hTerm]
      rw [← Finset.mul_sum]
    rw [hMidX, hMidY, max_self]

/-- Bracket-orientation exaptation witness (`Review-I` Section 4):
    old-block distribution over `{intact (0), failed (1)}` for orientation `r in {0, 1}`
    under ordinary tick (`u = 0`) vs. side-source tick (`u = 1`). -/
def bracketOldBlockLaw (u r : Fin 2) : Fin 2 → ℚ
  | ⟨0, _⟩ => if u = 0 then 1 else if r = 1 then 1 else 0
  | ⟨1, _⟩ => if u = 0 then 0 else if r = 1 then 0 else 1

/-- **Worked Exaptation Bisimulation-Split Witness (`Review-I` Section 4):**
    Under the ordinary tick (`u = 0`), orientations `r = 0` and `r = 1` are observationally
    bisimilar (`tvDist = 0`); under the newly enabled side-source tick (`u = 1`), their
    old-block transition laws separate maximally (`tvDist = 1`), forcing worst-case error
    at least `1/2` on any unsplit prediction. -/
theorem bracket_exaptation_split_witness :
    tvDist (bracketOldBlockLaw 0 0) (bracketOldBlockLaw 0 1) = 0 ∧
    tvDist (bracketOldBlockLaw 1 0) (bracketOldBlockLaw 1 1) = 1 ∧
    ∀ v : Fin 2 → ℚ,
      (1 / 2 : ℚ) ≤ max (tvDist (bracketOldBlockLaw 1 0) v)
                        (tvDist (bracketOldBlockLaw 1 1) v) := by
  have h0 : tvDist (bracketOldBlockLaw 0 0) (bracketOldBlockLaw 0 1) = 0 := by
    unfold tvDist bracketOldBlockLaw
    norm_num [Fin.sum_univ_two]
  have h1 : tvDist (bracketOldBlockLaw 1 0) (bracketOldBlockLaw 1 1) = 1 := by
    unfold tvDist bracketOldBlockLaw
    norm_num [Fin.sum_univ_two]
  refine ⟨h0, h1, ?_⟩
  intro v
  have hB := (bisimulation_split_tv_half_bound
    (bracketOldBlockLaw 1 0) (bracketOldBlockLaw 1 1)).1 v
  rw [h1] at hB
  linarith

/-! ## 5. Kalman/Krylov Observability and Exact Archive-Repair Dimension -/

/-- Column space `col(A)` of a rational matrix `A : Matrix (Fin n) (Fin m) Q`. -/
def colSpace {n m : Nat} (A : Matrix (Fin n) (Fin m) ℚ) : Submodule ℚ (Fin n → ℚ) :=
  LinearMap.range A.mulVecLin

/-- Exact linear archive-repair dimension `d = dim(col A + V') - rank(A)`. -/
noncomputable def archiveRepairDim {n m : Nat}
    (A : Matrix (Fin n) (Fin m) ℚ) (V' : Submodule ℚ (Fin n → ℚ)) : Nat :=
  Module.finrank ℚ ↥(colSpace A ⊔ V') - Module.finrank ℚ ↥(colSpace A)

private lemma krylov_strict_growth {n : Nat} (V : Nat → Submodule ℚ (Fin n → ℚ))
    (hMono : ∀ k, V k ≤ V (k + 1)) (k : Nat)
    (hStrict : ∀ j < k, V (j + 1) ≠ V j) :
    Module.finrank ℚ ↥(V 0) + k ≤ Module.finrank ℚ ↥(V k) := by
  induction k with
  | zero => simp
  | succ k ih =>
    have ih' := ih (fun j hj => hStrict j (Nat.lt_succ_of_lt hj))
    have hLt : V k < V (k + 1) := lt_of_le_of_ne (hMono k) (Ne.symm (hStrict k (Nat.lt_succ_self k)))
    have hFinLt : Module.finrank ℚ ↥(V k) < Module.finrank ℚ ↥(V (k + 1)) :=
      Submodule.finrank_lt_finrank_of_lt hLt
    omega

private lemma krylov_persist {n : Nat} (V : Nat → Submodule ℚ (Fin n → ℚ))
    (hPersist : ∀ k, V (k + 1) = V k → V (k + 2) = V (k + 1))
    {k : Nat} (hFix : V (k + 1) = V k) :
    ∀ m : Nat, V (k + m) = V k := by
  intro m
  induction m with
  | zero => simp
  | succ m ih =>
    cases m with
    | zero => exact hFix
    | succ m' =>
      have hStep : V (k + (m' + 1) + 1) = V (k + (m' + 1)) := by
        have hPrev : ∀ r, V (k + r + 1) = V (k + r) := by
          intro r
          induction r with
          | zero => exact hFix
          | succ r ihr => exact hPersist (k + r) ihr
        exact hPrev (m' + 1)
      have hEqIdx : k + (m' + 1 + 1) = k + (m' + 1) + 1 := by omega
      rw [hEqIdx, hStep, ih]

/-- **Krylov Observability Stabilization Bound (`Foundations-II` P07 Eq. 2):**
    Any nested subspace chain `V_0 <= V_1 <= ...` in `Q^n` (`n >= 1`) with `V_0 != bot`
    (containing the constant vector `1`) and Krylov persistence stabilizes by step `n - 1`. -/
theorem krylov_observability_stabilizes_le_n_sub_one {n : Nat} (hn : 1 ≤ n)
    (V : Nat → Submodule ℚ (Fin n → ℚ))
    (hV0 : V 0 ≠ ⊥)
    (hMono : ∀ k, V k ≤ V (k + 1))
    (hPersist : ∀ k, V (k + 1) = V k → V (k + 2) = V (k + 1)) :
    ∀ m : Nat, n - 1 ≤ m → V m = V (n - 1) := by
  have hExists : ∃ j < n, V (j + 1) = V j := by
    by_contra hNo
    push Not at hNo
    have hGrow := krylov_strict_growth V hMono n hNo
    have hPos0 : 0 < Module.finrank ℚ ↥(V 0) :=
      Nat.pos_of_ne_zero (fun h0 => hV0 (Submodule.finrank_eq_zero.mp h0))
    have hLeAmbient : Module.finrank ℚ ↥(V n) ≤ n := by
      have h1 := Submodule.finrank_le (V n)
      simpa [Module.finrank_pi_fintype] using h1
    omega
  rcases hExists with ⟨j, hjLt, hFix⟩
  have hAll := krylov_persist V hPersist hFix
  have hN1 : V (n - 1) = V j := by
    have hEq : n - 1 = j + (n - 1 - j) := by omega
    rw [hEq]
    exact hAll (n - 1 - j)
  intro m hm
  have hEqM : m = j + (m - j) := by omega
  rw [hEqM, hAll (m - j), hN1]

/-- **Zero Repair Dimension Criterion:** `archiveRepairDim A V' = 0` holds if and only if
    the enlarged test space `V'` is already contained in `colSpace A`. -/
theorem archive_repair_zero_iff_contained {n m : Nat}
    (A : Matrix (Fin n) (Fin m) ℚ) (V' : Submodule ℚ (Fin n → ℚ)) :
    archiveRepairDim A V' = 0 ↔ V' ≤ colSpace A := by
  unfold archiveRepairDim
  have hLe : colSpace A ≤ colSpace A ⊔ V' := le_sup_left
  have hRankLe : Module.finrank ℚ ↥(colSpace A) ≤ Module.finrank ℚ ↥(colSpace A ⊔ V') :=
    Submodule.finrank_mono hLe
  constructor
  · intro hZero
    have hEqRank : Module.finrank ℚ ↥(colSpace A) = Module.finrank ℚ ↥(colSpace A ⊔ V') := by omega
    have hEqSub : colSpace A = colSpace A ⊔ V' :=
      Submodule.eq_of_le_of_finrank_eq hLe hEqRank
    rw [hEqSub]
    exact le_sup_right
  · intro hSub
    have hEqSub : colSpace A ⊔ V' = colSpace A := sup_eq_left.mpr hSub
    rw [hEqSub]
    exact Nat.sub_self _

/-- **Exact Archive-Repair Subspace Dimension (`Foundations-II` P07 Thm 1, Eq. 3):**
    Let `d = dim(col A + V') - rank(A)`.
    (1) **Lower bound:** Every repair matrix `C` with `k` columns achieving
        `V' <= col A + col C` satisfies `d <= k`.
    (2) **Constructive attainability:** There exists a `d`-column matrix `C` whose columns
        all belong to `V'` such that `col A + col C = col A + V'` (hence `V' <= col A + col C`). -/
theorem archive_repair_dim_exact {n m : Nat}
    (A : Matrix (Fin n) (Fin m) ℚ) (V' : Submodule ℚ (Fin n → ℚ)) :
    (∀ (k : Nat) (C : Matrix (Fin n) (Fin k) ℚ),
      V' ≤ colSpace A ⊔ colSpace C → archiveRepairDim A V' ≤ k) ∧
    (∃ C : Matrix (Fin n) (Fin (archiveRepairDim A V')) ℚ,
      (∀ j : Fin (archiveRepairDim A V'), (fun i => C i j) ∈ V') ∧
      colSpace A ⊔ colSpace C = colSpace A ⊔ V' ∧
      V' ≤ colSpace A ⊔ colSpace C) := by
  constructor
  · intro k C hCov
    have hSupLe : colSpace A ⊔ V' ≤ colSpace A ⊔ colSpace C := sup_le le_sup_left hCov
    have hR1 : Module.finrank ℚ ↥(colSpace A ⊔ V') ≤ Module.finrank ℚ ↥(colSpace A ⊔ colSpace C) :=
      Submodule.finrank_mono hSupLe
    have hGrass := Submodule.finrank_sup_add_finrank_inf_eq (colSpace A) (colSpace C)
    have hRangeLe : Module.finrank ℚ ↥(colSpace C) ≤ k := by
      unfold colSpace
      have h1 := LinearMap.finrank_range_le C.mulVecLin
      simpa [Module.finrank_pi_fintype] using h1
    unfold archiveRepairDim
    omega
  · -- Take a direct complement of `(colSpace A) ⊓ V'` inside `V'`
    let I : Submodule ℚ ↥V' := (colSpace A).comap V'.subtype
    rcases Submodule.exists_isCompl I with ⟨W0, hCompl⟩
    let W : Submodule ℚ (Fin n → ℚ) := W0.map V'.subtype
    have hWLeV : W ≤ V' := by
      intro x hx
      rcases hx with ⟨y, _, rfl⟩
      exact y.2
    have hInfBot : colSpace A ⊓ W = ⊥ := by
      rw [eq_bot_iff]
      rintro x ⟨hxA, ⟨y, hyW0, rfl⟩⟩
      have hyI : y ∈ I := hxA
      have hyInf : y ∈ I ⊓ W0 := ⟨hyI, hyW0⟩
      rw [hCompl.inf_eq_bot] at hyInf
      have hyZero : y = 0 := hyInf
      simp [hyZero]
    have hSupEq : colSpace A ⊔ W = colSpace A ⊔ V' := by
      apply le_antisymm
      · exact sup_le le_sup_left (le_trans hWLeV le_sup_right)
      · refine sup_le le_sup_left ?_
        intro x hxV
        have hMem : (⟨x, hxV⟩ : ↥V') ∈ I ⊔ W0 := by
          rw [hCompl.sup_eq_top]
          trivial
        rcases Submodule.mem_sup.mp hMem with ⟨a, haI, b, hbW0, hab⟩
        have hSum : (a : Fin n → ℚ) + (b : Fin n → ℚ) = x := congrArg Subtype.val hab
        rw [← hSum]
        exact Submodule.add_mem_sup haI ⟨b, hbW0, rfl⟩
    have hDimW : Module.finrank ℚ ↥W = archiveRepairDim A V' := by
      have hGrass := Submodule.finrank_sup_add_finrank_inf_eq (colSpace A) W
      rw [hSupEq, hInfBot, finrank_bot, add_zero] at hGrass
      unfold archiveRepairDim
      omega
    let b : Module.Basis (Fin (archiveRepairDim A V')) ℚ ↥W :=
      Module.finBasisOfFinrankEq ℚ ↥W hDimW
    let C : Matrix (Fin n) (Fin (archiveRepairDim A V')) ℚ :=
      fun i j => ((b j : ↥W) : Fin n → ℚ) i
    have hColEqW : colSpace C = W := by
      apply le_antisymm
      · rintro x ⟨c, rfl⟩
        change C.mulVec c ∈ W
        have hExpand : C.mulVec c = ∑ j : Fin (archiveRepairDim A V'), c j • ((b j : ↥W) : Fin n → ℚ) := by
          ext i
          simp [C, Matrix.mulVec, dotProduct, mul_comm]
        rw [hExpand]
        exact Submodule.sum_mem W (fun j _ => Submodule.smul_mem W (c j) (b j).2)
      · intro x hxW
        let c : Fin (archiveRepairDim A V') → ℚ := fun j => b.repr ⟨x, hxW⟩ j
        refine ⟨c, ?_⟩
        change C.mulVec c = x
        have hRepr := b.sum_repr ⟨x, hxW⟩
        have hVal : (∑ j : Fin (archiveRepairDim A V'), c j • ((b j : ↥W) : Fin n → ℚ)) = x := by
          have h1 : ((∑ j : Fin (archiveRepairDim A V'), c j • b j : ↥W) : Fin n → ℚ) = x :=
            congrArg Subtype.val hRepr
          simp only [Submodule.coe_sum, SetLike.val_smul] at h1
          exact h1
        ext i
        have hValI := congrFun hVal i
        simp only [Finset.sum_apply, Pi.smul_apply, smul_eq_mul] at hValI
        simpa [C, Matrix.mulVec, dotProduct, mul_comm] using hValI
    refine ⟨C, ?_, ?_, ?_⟩
    · intro j
      exact hWLeV (b j).2
    · rw [hColEqW]
      exact hSupEq
    · rw [hColEqW, hSupEq]
      exact le_sup_right

/-- **Nonlinear Archive-Unrecoverability Witness (`Foundations-II` P07 Thm 1):**
    Whenever the constant vector `1` belongs to `colSpace A` and a new test vector `f` lies
    outside `colSpace A`, there exist two valid probability laws `mu1, mu2` over `Fin n` with
    identical archived linear summaries `mu1 * A = mu2 * A` that yield strictly different
    expectations on `f`, ruling out even arbitrary nonlinear decoders. -/
theorem archive_noncontained_indistinguishable_laws {n m : Nat} (hn : 1 ≤ n)
    (A : Matrix (Fin n) (Fin m) ℚ) (f : Fin n → ℚ)
    (hOne : (fun _ : Fin n => (1 : ℚ)) ∈ colSpace A)
    (hf : f ∉ colSpace A) :
    ∃ mu1 mu2 : Fin n → ℚ,
      (∀ i, 0 ≤ mu1 i) ∧ (∑ i : Fin n, mu1 i = 1) ∧
      (∀ i, 0 ≤ mu2 i) ∧ (∑ i : Fin n, mu2 i = 1) ∧
      (∀ j : Fin m, ∑ i : Fin n, mu1 i * A i j = ∑ i : Fin n, mu2 i * A i j) ∧
      (∑ i : Fin n, mu1 i * f i ≠ ∑ i : Fin n, mu2 i * f i) := by
  let q := Submodule.mkQ (colSpace A)
  have hqfNe : q f ≠ 0 := by
    intro hZero
    exact hf ((Submodule.Quotient.mk_eq_zero (colSpace A)).mp hZero)
  let g : ℚ →ₗ[ℚ] ((Fin n → ℚ) ⧸ colSpace A) := LinearMap.toSpanSingleton ℚ _ (q f)
  have hgKer : LinearMap.ker g = ⊥ := by
    rw [LinearMap.ker_eq_bot']
    intro c hc
    have hSmul : c • q f = 0 := by simpa [g] using hc
    rcases smul_eq_zero.mp hSmul with hc0 | hq0
    · exact hc0
    · exact False.elim (hqfNe hq0)
  rcases LinearMap.exists_leftInverse_of_injective g hgKer with ⟨psi, hLeft⟩
  let phi : (Fin n → ℚ) →ₗ[ℚ] ℚ := psi.comp q
  have hPhiZero : ∀ x ∈ colSpace A, phi x = 0 := by
    intro x hx
    simp [phi, q, (Submodule.Quotient.mk_eq_zero (colSpace A)).mpr hx]
  have hPhiF : phi f = 1 := by
    have h1 := LinearMap.congr_fun hLeft (1 : ℚ)
    simpa [phi, g] using h1
  let v : Fin n → ℚ := fun i => phi (Pi.single i 1)
  have hPhiDot : ∀ x : Fin n → ℚ, phi x = ∑ i : Fin n, v i * x i := by
    intro x
    have hxExpand : x = ∑ i : Fin n, x i • Pi.single i (1 : ℚ) := by
      ext k
      simp [Finset.sum_apply, Pi.single_apply]
    conv_lhs => rw [hxExpand]
    rw [map_sum]
    refine Finset.sum_congr rfl (fun i _ => ?_)
    rw [map_smul, smul_eq_mul, mul_comm]
  have hVSum : ∑ i : Fin n, v i = 0 := by
    have h := hPhiZero (fun _ => (1 : ℚ)) hOne
    rw [hPhiDot] at h
    simpa using h
  have hVCol : ∀ j : Fin m, ∑ i : Fin n, v i * A i j = 0 := by
    intro j
    have hColMem : (fun i => A i j) ∈ colSpace A := by
      refine ⟨Pi.single j 1, ?_⟩
      ext i
      simp [Matrix.mulVec, dotProduct, Pi.single_apply]
    have h := hPhiZero (fun i => A i j) hColMem
    rw [hPhiDot] at h
    exact h
  have hVF : ∑ i : Fin n, v i * f i = 1 := by
    rw [← hPhiDot f]
    exact hPhiF
  have hnPos : (0 : ℚ) < (n : ℚ) := by exact_mod_cast hn
  let L : ℚ := 1 + ∑ i : Fin n, |v i|
  have hLPos : 0 < L := by
    have hNonneg : (0 : ℚ) ≤ ∑ i : Fin n, |v i| :=
      Finset.sum_nonneg (fun i _ => abs_nonneg (v i))
    dsimp [L]
    linarith
  let t : ℚ := 1 / ((n : ℚ) * L)
  have htPos : 0 < t := div_pos (by norm_num) (mul_pos hnPos hLPos)
  let mu1 : Fin n → ℚ := fun i => (1 : ℚ) / (n : ℚ) + t * v i
  let mu2 : Fin n → ℚ := fun i => (1 : ℚ) / (n : ℚ) - t * v i
  have hBound : ∀ i : Fin n, |t * v i| ≤ (1 : ℚ) / (n : ℚ) := by
    intro i
    rw [abs_mul, abs_of_pos htPos]
    have hViLe : |v i| ≤ L := by
      have hSingle : |v i| ≤ ∑ k : Fin n, |v k| :=
        Finset.single_le_sum (fun k _ => abs_nonneg (v k)) (Finset.mem_univ i)
      dsimp [L]
      linarith
    have hMul : t * |v i| ≤ t * L := mul_le_mul_of_nonneg_left hViLe (le_of_lt htPos)
    have hEq : t * L = (1 : ℚ) / (n : ℚ) := by
      dsimp [t]
      field_simp [ne_of_gt hnPos, ne_of_gt hLPos]
    linarith
  refine ⟨mu1, mu2, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro i
    have hB := (abs_le.mp (hBound i)).1
    dsimp [mu1]
    linarith
  · dsimp [mu1]
    rw [Finset.sum_add_distrib, Finset.sum_const, Finset.card_univ, Fintype.card_fin,
        nsmul_eq_mul, ← Finset.mul_sum, hVSum]
    field_simp [ne_of_gt hnPos]
    ring
  · intro i
    have hB := (abs_le.mp (hBound i)).2
    dsimp [mu2]
    linarith
  · dsimp [mu2]
    rw [Finset.sum_sub_distrib, Finset.sum_const, Finset.card_univ, Fintype.card_fin,
        nsmul_eq_mul, ← Finset.mul_sum, hVSum]
    field_simp [ne_of_gt hnPos]
    ring
  · intro j
    have hDiff : (∑ i : Fin n, mu1 i * A i j) - (∑ i : Fin n, mu2 i * A i j) = 0 := by
      rw [← Finset.sum_sub_distrib]
      have hTerm : ∀ i : Fin n, mu1 i * A i j - mu2 i * A i j = (2 * t) * (v i * A i j) := by
        intro i
        dsimp [mu1, mu2]
        ring
      simp_rw [hTerm]
      rw [← Finset.mul_sum, hVCol j, mul_zero]
    linarith
  · intro hEq
    have hDiff : (∑ i : Fin n, mu1 i * f i) - (∑ i : Fin n, mu2 i * f i) = 2 * t := by
      rw [← Finset.sum_sub_distrib]
      have hTerm : ∀ i : Fin n, mu1 i * f i - mu2 i * f i = (2 * t) * (v i * f i) := by
        intro i
        dsimp [mu1, mu2]
        ring
      simp_rw [hTerm]
      rw [← Finset.mul_sum, hVF, mul_one]
    linarith

/-! ## 6. Deepened Lattice Algebra, Subadditivity, Delayed Witness, and Multi-Step Anticipation -/

private lemma maxClosed_subset_ambient {R : Type} [DecidableEq R]
    (P : PruningOp R) (R_all : Finset R) :
    maxClosed P R_all ⊆ R_all := by
  unfold maxClosed
  have hAll : ∀ k : Nat, P.op^[k] R_all ⊆ R_all := by
    intro k
    induction k with
    | zero => exact Finset.Subset.refl R_all
    | succ k ih => exact Finset.Subset.trans (iter_succ_subset P R_all k) ih
  exact hAll R_all.card

/-- **Monotonicity and Idempotence of Coinductive Pruning Closure:**
    For any pruning operators `P₁, P₂` and ambient sets `A ⊆ B` with `P₁ ≤ P₂` on subsets of `B`:
    (1) `maxClosed P₁` is monotone in the ambient reaction set (`A ⊆ B -> maxClosed P₁ A ⊆ maxClosed P₁ B`),
    (2) `maxClosed P₁` is idempotent (`maxClosed P₁ (maxClosed P₁ A) = maxClosed P₁ A`), and
    (3) `maxClosed` is monotone in the pruning operator (`maxClosed P₁ B ⊆ maxClosed P₂ B`). -/
theorem maxClosed_mono_and_idempotent {R : Type} [DecidableEq R]
    (P₁ P₂ : PruningOp R) (A B : Finset R)
    (hAB : A ⊆ B)
    (hOp : ∀ X : Finset R, X ⊆ B → P₁.op X ⊆ P₂.op X) :
    maxClosed P₁ A ⊆ maxClosed P₁ B ∧
    maxClosed P₁ (maxClosed P₁ A) = maxClosed P₁ A ∧
    maxClosed P₁ B ⊆ maxClosed P₂ B := by
  refine ⟨?_, ?_, ?_⟩
  · have hSubB : maxClosed P₁ A ⊆ B := Finset.Subset.trans (maxClosed_subset_ambient P₁ A) hAB
    have hPost : maxClosed P₁ A ⊆ P₁.op (maxClosed P₁ A) := by
      rw [gfp_is_fixedPoint P₁ A]
    exact gfp_greatest P₁ B (maxClosed P₁ A) hSubB hPost
  · apply Finset.Subset.antisymm
    · exact maxClosed_subset_ambient P₁ (maxClosed P₁ A)
    · have hPost : maxClosed P₁ A ⊆ P₁.op (maxClosed P₁ A) := by
        rw [gfp_is_fixedPoint P₁ A]
      exact gfp_greatest P₁ (maxClosed P₁ A) (maxClosed P₁ A) (Finset.Subset.refl _) hPost
  · have hSubB : maxClosed P₁ B ⊆ B := maxClosed_subset_ambient P₁ B
    have hPost2 : maxClosed P₁ B ⊆ P₂.op (maxClosed P₁ B) := by
      have hFix : maxClosed P₁ B ⊆ P₁.op (maxClosed P₁ B) := by
        rw [gfp_is_fixedPoint P₁ B]
      exact Finset.Subset.trans hFix (hOp (maxClosed P₁ B) hSubB)
    exact gfp_greatest P₂ B (maxClosed P₁ B) hSubB hPost2

/-- **Exact Lattice Sandwich `RAF(N) ⊆ CoindClosure(N)` on Enabler-Free Catalytic Networks:**
    Whenever reactions impose no additional conjunctive enabling constraints (`r.enablers = ∅`),
    every reaction surviving Hordijk-Steel polynomial RAF pruning also survives coinductive
    typed constraint closure. -/
theorem raf_subset_coinductive_when_enabler_free {S : Type} [DecidableEq S]
    (net : TypedReactionNetwork S)
    (hNoEnab : ∀ r ∈ net.reactions, r.enablers = ∅) :
    maxClosed (rafOp net) net.reactions ⊆ maxClosed (typedClosureOp net) net.reactions := by
  have hOp : ∀ X : Finset (TypedReaction S), X ⊆ net.reactions →
      (rafOp net).op X ⊆ (typedClosureOp net).op X := by
    intro X hX r hr
    change r ∈ typedClosureFilter net X
    change r ∈ rafFilter net X at hr
    unfold typedClosureFilter
    unfold rafFilter at hr
    rw [Finset.mem_filter] at hr ⊢
    refine ⟨hr.1, hr.2.1, ?_, ?_⟩
    · rcases hr.2.2 with hEmp | ⟨c, hc⟩
      · exact Or.inl hEmp
      · right
        rw [Finset.mem_inter] at hc
        refine ⟨c, Finset.mem_inter.mpr ⟨hc.1, ?_⟩⟩
        unfold coinductivePool
        exact Finset.mem_union_left _ hc.2
    · rw [hNoEnab r (hX hr.1)]
      exact Finset.empty_subset _
  exact (maxClosed_mono_and_idempotent (rafOp net) (typedClosureOp net)
    net.reactions net.reactions (Finset.Subset.refl _) hOp).2.2

private def rxnCatC1 : TypedReaction ScaffoldSpecies :=
  { reactants := {ScaffoldSpecies.f1}
    products := ∅
    catalysts := {ScaffoldSpecies.c2}
    enablers := ∅
    maintained := {ScaffoldSpecies.c1} }

private def rxnCatC2 : TypedReaction ScaffoldSpecies :=
  { reactants := {ScaffoldSpecies.f2}
    products := ∅
    catalysts := {ScaffoldSpecies.c1}
    enablers := ∅
    maintained := {ScaffoldSpecies.c2} }

/-- Enabler-free catalytic-scaffold cycle where non-material enzymes `c1, c2` mutually
    catalyze each other's maintenance from external food substrates `f1, f2`. -/
def catalyticScaffoldNet : TypedReactionNetwork ScaffoldSpecies :=
  { species := {ScaffoldSpecies.f1, ScaffoldSpecies.f2, ScaffoldSpecies.c1, ScaffoldSpecies.c2}
    food := {ScaffoldSpecies.f1, ScaffoldSpecies.f2}
    reactions := {rxnCatC1, rxnCatC2} }

private lemma catalyticScaffold_material_eq_food (R' : Finset (TypedReaction ScaffoldSpecies))
    (hSub : R' ⊆ catalyticScaffoldNet.reactions) :
    materialClosure catalyticScaffoldNet R' = catalyticScaffoldNet.food := by
  unfold materialClosure
  have hStep : ∀ X : Finset ScaffoldSpecies, materialStep R' X = X := by
    intro X
    unfold materialStep
    have hBi : (R'.filter (fun r => r.reactants ⊆ X)).biUnion (fun r => r.products) = ∅ := by
      ext s
      simp only [Finset.mem_biUnion, Finset.mem_filter, Finset.notMem_empty, iff_false,
        not_exists, not_and]
      intro r hr hs
      have hrNet : r ∈ catalyticScaffoldNet.reactions := hSub hr.1
      have hrCases : r = rxnCatC1 ∨ r = rxnCatC2 := by
        simpa [catalyticScaffoldNet] using hrNet
      have hProdEmp : r.products = ∅ := by
        rcases hrCases with rfl | rfl <;> rfl
      rw [hProdEmp] at hs
      exact Finset.notMem_empty s hs
    rw [hBi, Finset.union_empty]
  have hIter : ∀ k : Nat, (materialStep R')^[k] catalyticScaffoldNet.food = catalyticScaffoldNet.food := by
    intro k
    induction k with
    | zero => rfl
    | succ k ih =>
      rw [Function.iterate_succ_apply', ih, hStep]
  exact hIter catalyticScaffoldNet.species.card

/-- **Strict Separation of Coinductive Constraint Closure from Polynomial RAF:**
    On the enabler-free catalytic scaffold `catalyticScaffoldNet`, Hordijk-Steel polynomial
    RAF collapses to `∅`, whereas coinductive constraint closure recovers the entire
    self-maintaining catalytic cycle `{rxnCatC1, rxnCatC2}`. -/
theorem coinductive_strictly_extends_raf_catalytic_cycle :
    (∀ r ∈ catalyticScaffoldNet.reactions, r.enablers = ∅) ∧
    maxClosed (rafOp catalyticScaffoldNet) catalyticScaffoldNet.reactions = ∅ ∧
    maxClosed (typedClosureOp catalyticScaffoldNet) catalyticScaffoldNet.reactions =
      catalyticScaffoldNet.reactions ∧
    (maxClosed (rafOp catalyticScaffoldNet) catalyticScaffoldNet.reactions).card <
      (maxClosed (typedClosureOp catalyticScaffoldNet) catalyticScaffoldNet.reactions).card := by
  have hNoEnab : ∀ r ∈ catalyticScaffoldNet.reactions, r.enablers = ∅ := by
    intro r hr
    have hrCases : r = rxnCatC1 ∨ r = rxnCatC2 := by
      simpa [catalyticScaffoldNet] using hr
    rcases hrCases with rfl | rfl <;> rfl
  have hRafEmpty : rafFilter catalyticScaffoldNet catalyticScaffoldNet.reactions = ∅ := by
    ext r
    unfold rafFilter
    rw [Finset.mem_filter, catalyticScaffold_material_eq_food _ (Finset.Subset.refl _)]
    simp only [Finset.notMem_empty, iff_false, not_and]
    intro hr _ hCat
    have hrCases : r = rxnCatC1 ∨ r = rxnCatC2 := by
      simpa [catalyticScaffoldNet] using hr
    rcases hrCases with rfl | rfl
    · rcases hCat with hEmp | ⟨c, hc⟩
      · simp [rxnCatC1] at hEmp
      · rw [Finset.mem_inter] at hc
        have hcEq : c = ScaffoldSpecies.c2 := by simpa [rxnCatC1] using hc.1
        subst hcEq
        simp [catalyticScaffoldNet] at hc
    · rcases hCat with hEmp | ⟨c, hc⟩
      · simp [rxnCatC2] at hEmp
      · rw [Finset.mem_inter] at hc
        have hcEq : c = ScaffoldSpecies.c1 := by simpa [rxnCatC2] using hc.1
        subst hcEq
        simp [catalyticScaffoldNet] at hc
  have hRafMax : maxClosed (rafOp catalyticScaffoldNet) catalyticScaffoldNet.reactions = ∅ := by
    have hPos : 0 < catalyticScaffoldNet.reactions.card :=
      Finset.card_pos.mpr ⟨rxnCatC1, by simp [catalyticScaffoldNet]⟩
    have hEqCard : catalyticScaffoldNet.reactions.card = 1 + (catalyticScaffoldNet.reactions.card - 1) := by
      omega
    unfold maxClosed
    rw [hEqCard]
    have hOne : (rafOp catalyticScaffoldNet).op^[1] catalyticScaffoldNet.reactions = ∅ := by
      simpa [rafOp] using hRafEmpty
    have hFixEmpty : (rafOp catalyticScaffoldNet).op ((rafOp catalyticScaffoldNet).op^[1]
        catalyticScaffoldNet.reactions) = (rafOp catalyticScaffoldNet).op^[1]
        catalyticScaffoldNet.reactions := by
      rw [hOne]
      exact Finset.subset_empty.mp ((rafOp catalyticScaffoldNet).defl ∅)
    rw [iter_fixed_of_step (rafOp catalyticScaffoldNet) catalyticScaffoldNet.reactions hFixEmpty]
    exact hOne
  have hCoindFix : typedClosureFilter catalyticScaffoldNet catalyticScaffoldNet.reactions =
      catalyticScaffoldNet.reactions := by
    ext r
    unfold typedClosureFilter
    rw [Finset.mem_filter, catalyticScaffold_material_eq_food _ (Finset.Subset.refl _)]
    constructor
    · exact fun h => h.1
    · intro hr
      have hrCases : r = rxnCatC1 ∨ r = rxnCatC2 := by
        simpa [catalyticScaffoldNet] using hr
      rcases hrCases with rfl | rfl
      · refine ⟨hr, by simp [rxnCatC1, catalyticScaffoldNet], ?_, by simp [rxnCatC1]⟩
        right
        refine ⟨ScaffoldSpecies.c2, Finset.mem_inter.mpr ⟨by simp [rxnCatC1], ?_⟩⟩
        unfold coinductivePool
        rw [Finset.mem_union]
        right
        rw [Finset.mem_biUnion]
        exact ⟨rxnCatC2, by simp [catalyticScaffoldNet], by simp [rxnCatC2]⟩
      · refine ⟨hr, by simp [rxnCatC2, catalyticScaffoldNet], ?_, by simp [rxnCatC2]⟩
        right
        refine ⟨ScaffoldSpecies.c1, Finset.mem_inter.mpr ⟨by simp [rxnCatC2], ?_⟩⟩
        unfold coinductivePool
        rw [Finset.mem_union]
        right
        rw [Finset.mem_biUnion]
        exact ⟨rxnCatC1, by simp [catalyticScaffoldNet], by simp [rxnCatC1]⟩
  have hCoindMax : maxClosed (typedClosureOp catalyticScaffoldNet) catalyticScaffoldNet.reactions =
      catalyticScaffoldNet.reactions := by
    unfold maxClosed
    have hIter : ∀ k : Nat,
        (typedClosureOp catalyticScaffoldNet).op^[k] catalyticScaffoldNet.reactions =
          catalyticScaffoldNet.reactions := by
      intro k
      induction k with
      | zero => rfl
      | succ k ih =>
        rw [Function.iterate_succ_apply', ih]
        exact hCoindFix
    exact hIter catalyticScaffoldNet.reactions.card
  refine ⟨hNoEnab, hRafMax, hCoindMax, ?_⟩
  rw [hRafMax, hCoindMax, Finset.card_empty]
  exact Finset.card_pos.mpr ⟨rxnCatC1, by simp [catalyticScaffoldNet]⟩

private lemma inductiveBootStep_infl {S : Type} [DecidableEq S]
    (R_all : Finset (TypedReaction S)) (X : Finset S) :
    X ⊆ inductiveBootStep R_all X := by
  unfold inductiveBootStep
  exact Finset.subset_union_left

private lemma inductiveBoot_iter_mono {S : Type} [DecidableEq S]
    (R_all : Finset (TypedReaction S)) (F : Finset S) {k m : Nat} (hkm : k ≤ m) :
    (inductiveBootStep R_all)^[k] F ⊆ (inductiveBootStep R_all)^[m] F := by
  obtain ⟨d, rfl⟩ := Nat.exists_eq_add_of_le hkm
  clear hkm
  induction d with
  | zero => simp
  | succ d ih =>
    rw [← Nat.add_assoc, Function.iterate_succ_apply']
    exact Finset.Subset.trans ih (inductiveBootStep_infl R_all _)

/-- **Lower Lattice Sandwich `indBoot(N) ⊆ CoindClosure(N)` Under Substrate-Constraint Separation:**
    Whenever material reactants are disjoint from non-material maintained structural constraints
    (the Montevil-Mossio thermodynamic separation between consumed substrates and enabling
    constraints), every bare-food inductively bootable reaction belongs to the coinductive
    greatest fixed point `maxClosed (typedClosureOp net) net.reactions`. -/
theorem inductive_subset_coinductive_when_substrates_disjoint_maintained
    {S : Type} [DecidableEq S]
    (net : TypedReactionNetwork S)
    (hDisj : ∀ r₁ ∈ net.reactions, ∀ r₂ ∈ net.reactions,
      Disjoint r₁.reactants r₂.maintained) :
    inductiveBootReactions net ⊆ maxClosed (typedClosureOp net) net.reactions := by
  let R_ind := inductiveBootReactions net
  have hRindSub : R_ind ⊆ net.reactions := Finset.filter_subset _ _
  have hStepContain : ∀ k : Nat, k ≤ net.species.card →
      (inductiveBootStep net.reactions)^[k] net.food ⊆
        (materialStep R_ind)^[k] net.food ∪ R_ind.biUnion (fun r => r.maintained) := by
    intro k hk
    induction k with
    | zero =>
      simp only [Function.iterate_zero, id_eq]
      exact Finset.subset_union_left
    | succ k ih =>
      have hkLe : k ≤ net.species.card := Nat.le_of_succ_le hk
      have ih' := ih hkLe
      rw [Function.iterate_succ_apply', Function.iterate_succ_apply']
      intro s hs
      unfold inductiveBootStep at hs
      dsimp only at hs
      rw [Finset.mem_union] at hs ⊢
      rcases hs with hsPrev | hsFire
      · have hsIH := ih' hsPrev
        rw [Finset.mem_union] at hsIH
        rcases hsIH with hsMat | hsMaint
        · left
          unfold materialStep
          exact Finset.mem_union_left _ hsMat
        · exact Or.inr hsMaint
      · rw [Finset.mem_biUnion] at hsFire
        rcases hsFire with ⟨r, hrFilt, hsr⟩
        rw [Finset.mem_filter] at hrFilt
        have hXkSub : (inductiveBootStep net.reactions)^[k] net.food ⊆ inductiveBootSpecies net :=
          inductiveBoot_iter_mono net.reactions net.food hkLe
        have hrInd : r ∈ R_ind := by
          unfold R_ind inductiveBootReactions
          rw [Finset.mem_filter]
          refine ⟨hrFilt.1, Finset.Subset.trans hrFilt.2.1 hXkSub, ?_,
            Finset.Subset.trans hrFilt.2.2.2 hXkSub⟩
          rcases hrFilt.2.2.1 with hEmp | ⟨c, hc⟩
          · exact Or.inl hEmp
          · right
            rw [Finset.mem_inter] at hc
            exact ⟨c, Finset.mem_inter.mpr ⟨hc.1, hXkSub hc.2⟩⟩
        rw [Finset.mem_union] at hsr
        rcases hsr with hsProd | hsMaint
        · left
          have hReactMat : r.reactants ⊆ (materialStep R_ind)^[k] net.food := by
            intro a ha
            have haIH := ih' (hrFilt.2.1 ha)
            rw [Finset.mem_union] at haIH
            rcases haIH with haMat | haMaint
            · exact haMat
            · rw [Finset.mem_biUnion] at haMaint
              rcases haMaint with ⟨r₂, hr₂Ind, haM₂⟩
              exact False.elim (Finset.disjoint_left.mp (hDisj r hrFilt.1 r₂ (hRindSub hr₂Ind)) ha haM₂)
          unfold materialStep
          rw [Finset.mem_union]
          right
          rw [Finset.mem_biUnion]
          exact ⟨r, Finset.mem_filter.mpr ⟨hrInd, hReactMat⟩, hsProd⟩
        · right
          rw [Finset.mem_biUnion]
          exact ⟨r, hrInd, hsMaint⟩
  have hBootSubPool : inductiveBootSpecies net ⊆ coinductivePool net R_ind := by
    unfold inductiveBootSpecies coinductivePool materialClosure
    exact hStepContain net.species.card (le_refl _)
  have hPost : R_ind ⊆ (typedClosureOp net).op R_ind := by
    intro r hrInd
    change r ∈ typedClosureFilter net R_ind
    unfold typedClosureFilter
    rw [Finset.mem_filter]
    have hrFilt := (Finset.mem_filter.mp hrInd)
    have hReactMat : r.reactants ⊆ materialClosure net R_ind := by
      intro a ha
      have haPool := hBootSubPool (hrFilt.2.1 ha)
      unfold coinductivePool at haPool
      rw [Finset.mem_union] at haPool
      rcases haPool with haMat | haMaint
      · exact haMat
      · rw [Finset.mem_biUnion] at haMaint
        rcases haMaint with ⟨r₂, hr₂Ind, haM₂⟩
        exact False.elim (Finset.disjoint_left.mp (hDisj r hrFilt.1 r₂ (hRindSub hr₂Ind)) ha haM₂)
    refine ⟨hrInd, hReactMat, ?_, Finset.Subset.trans hrFilt.2.2.2 hBootSubPool⟩
    rcases hrFilt.2.2.1 with hEmp | ⟨c, hc⟩
    · exact Or.inl hEmp
    · right
      rw [Finset.mem_inter] at hc
      exact ⟨c, Finset.mem_inter.mpr ⟨hc.1, hBootSubPool hc.2⟩⟩
  exact gfp_greatest (typedClosureOp net) net.reactions R_ind hRindSub hPost

/-- Block-projected transition law of a finite rational transition kernel `K` under quotient `q`. -/
def blockTransitionLaw {n m : Nat} (K : Matrix (Fin n) (Fin n) ℚ) (q : Fin n → Fin m)
    (x : Fin n) (b : Fin m) : ℚ :=
  ∑ j ∈ Finset.univ.filter (fun j : Fin n => q j = b), K x j

/-- **Stochastic Lumpable Quotient Invariance vs. Physical Affordance-Splitting Perturbation:**
    Under a lumpable kernel `K` (pure latent-variable refinement over quotient `q`), merged states
    exhibit exact zero total-variation separation (`tvDist = 0`). Conversely, whenever a physical
    affordance perturbation `K'` splits a block (`blockTransitionLaw K' q x ≠ blockTransitionLaw K' q y`),
    total-variation separation becomes strictly positive and every unsplit block-level predictor `v`
    incurs strictly positive worst-case loss bounded below by `(1/2) * tvDist > 0`. -/
theorem stochastic_lumpable_quotient_invariance_vs_split {n m : Nat}
    (K K' : Matrix (Fin n) (Fin n) ℚ) (q : Fin n → Fin m)
    (hLump : ∀ x y : Fin n, q x = q y → blockTransitionLaw K q x = blockTransitionLaw K q y) :
    (∀ x y : Fin n, q x = q y →
      tvDist (blockTransitionLaw K q x) (blockTransitionLaw K q y) = 0) ∧
    (∀ x y : Fin n, q x = q y →
      blockTransitionLaw K' q x ≠ blockTransitionLaw K' q y →
      0 < (1 / 2 : ℚ) * tvDist (blockTransitionLaw K' q x) (blockTransitionLaw K' q y) ∧
      ∀ v : Fin m → ℚ,
        (1 / 2 : ℚ) * tvDist (blockTransitionLaw K' q x) (blockTransitionLaw K' q y) ≤
          max (tvDist (blockTransitionLaw K' q x) v)
              (tvDist (blockTransitionLaw K' q y) v)) := by
  constructor
  · intro x y hq
    rw [hLump x y hq]
    unfold tvDist
    simp
  · intro x y _ hNe
    have hExists : ∃ b : Fin m, blockTransitionLaw K' q x b ≠ blockTransitionLaw K' q y b :=
      Function.ne_iff.mp hNe
    rcases hExists with ⟨b₀, hb₀⟩
    have hAbsPos : 0 < |blockTransitionLaw K' q x b₀ - blockTransitionLaw K' q y b₀| :=
      abs_pos.mpr (sub_ne_zero.mpr hb₀)
    have hSumGe :
        |blockTransitionLaw K' q x b₀ - blockTransitionLaw K' q y b₀| ≤
          ∑ b : Fin m, |blockTransitionLaw K' q x b - blockTransitionLaw K' q y b| :=
      Finset.single_le_sum
        (f := fun b : Fin m => |blockTransitionLaw K' q x b - blockTransitionLaw K' q y b|)
        (fun b _ => abs_nonneg _) (Finset.mem_univ b₀)
    have hTvPos : 0 < tvDist (blockTransitionLaw K' q x) (blockTransitionLaw K' q y) := by
      unfold tvDist
      linarith
    refine ⟨by linarith, fun v => (bisimulation_split_tv_half_bound _ _).1 v⟩

/-- **Exact Bounds, Grassmann Identity, and Monotonicity of Kalman-Krylov Archive Repair:**
    Establishes `d(A, V) = dim V - dim(col A ⊓ V)`, the tight bounds `d ≤ dim V` and
    `d ≤ n - rank A`, monotonic growth in the target observability space `V1 ≤ V2`,
    and antitonic reduction under archive enrichment `col A1 ≤ col A2`. -/
theorem archive_repair_dim_bounds_and_monotone {n m1 m2 : Nat}
    (A1 : Matrix (Fin n) (Fin m1) ℚ) (A2 : Matrix (Fin n) (Fin m2) ℚ)
    (V1 V2 : Submodule ℚ (Fin n → ℚ))
    (hV : V1 ≤ V2) (hA : colSpace A1 ≤ colSpace A2) :
    archiveRepairDim A1 V1 =
      Module.finrank ℚ ↥V1 - Module.finrank ℚ ↥(colSpace A1 ⊓ V1) ∧
    archiveRepairDim A1 V1 ≤ Module.finrank ℚ ↥V1 ∧
    archiveRepairDim A1 V1 ≤ n - Module.finrank ℚ ↥(colSpace A1) ∧
    archiveRepairDim A1 V1 ≤ archiveRepairDim A1 V2 ∧
    archiveRepairDim A2 V1 ≤ archiveRepairDim A1 V1 := by
  have hGrass1 := Submodule.finrank_sup_add_finrank_inf_eq (colSpace A1) V1
  have hGrass2 := Submodule.finrank_sup_add_finrank_inf_eq (colSpace A2) V1
  have hAmb : Module.finrank ℚ ↥(colSpace A1 ⊔ V1) ≤ n := by
    have h1 := Submodule.finrank_le (colSpace A1 ⊔ V1)
    simpa [Module.finrank_pi_fintype] using h1
  have hSupMono : Module.finrank ℚ ↥(colSpace A1 ⊔ V1) ≤ Module.finrank ℚ ↥(colSpace A1 ⊔ V2) :=
    Submodule.finrank_mono (sup_le_sup_left hV (colSpace A1))
  have hInfMono : Module.finrank ℚ ↥(colSpace A1 ⊓ V1) ≤ Module.finrank ℚ ↥(colSpace A2 ⊓ V1) :=
    Submodule.finrank_mono (inf_le_inf_right V1 hA)
  unfold archiveRepairDim
  omega

/-- **Exact Subadditivity of Kalman-Krylov Archive-Repair Dimension:**
    Jointly repairing an archive `A` for two newly enabled observability spaces `V1` and `V2`
    requires no more scalar summaries than the sum of their individual repair dimensions. -/
theorem archive_repair_dim_subadditive {n m : Nat}
    (A : Matrix (Fin n) (Fin m) ℚ) (V1 V2 : Submodule ℚ (Fin n → ℚ)) :
    archiveRepairDim A (V1 ⊔ V2) ≤ archiveRepairDim A V1 + archiveRepairDim A V2 := by
  have hGrassJoint := Submodule.finrank_sup_add_finrank_inf_eq (colSpace A ⊔ V1) V2
  have hGrass2 := Submodule.finrank_sup_add_finrank_inf_eq (colSpace A) V2
  have hInfLe : Module.finrank ℚ ↥(colSpace A ⊓ V2) ≤ Module.finrank ℚ ↥((colSpace A ⊔ V1) ⊓ V2) :=
    Submodule.finrank_mono (inf_le_inf_right V2 le_sup_left)
  have hMono1 : Module.finrank ℚ ↥(colSpace A) ≤ Module.finrank ℚ ↥(colSpace A ⊔ V1) :=
    Submodule.finrank_mono le_sup_left
  have hMono2 : Module.finrank ℚ ↥(colSpace A ⊔ V1) ≤ Module.finrank ℚ ↥((colSpace A ⊔ V1) ⊔ V2) :=
    Submodule.finrank_mono le_sup_left
  have hAssoc : colSpace A ⊔ (V1 ⊔ V2) = (colSpace A ⊔ V1) ⊔ V2 := (sup_assoc _ _ _).symm
  unfold archiveRepairDim
  rw [hAssoc]
  omega

/-- **Finite-Carrier Telescoping Bound for Sequential Archive Repairs:**
    Along any nested sequence of observability enlargements `V 0 ≤ V 1 ≤ ... ≤ V L` inside `Q^n`,
    the cumulative repair cost telescopes identically to `dim V_L - dim V_0` and is bounded above
    by `n - dim V_0`. -/
theorem archive_repair_telescoping_bound {n L : Nat}
    (V : Fin (L + 1) → Submodule ℚ (Fin n → ℚ))
    (hMono : ∀ i : Fin L, V i.castSucc ≤ V i.succ) :
    (∑ i : Fin L, (Module.finrank ℚ ↥(V i.succ) - Module.finrank ℚ ↥(V i.castSucc))) =
      Module.finrank ℚ ↥(V (Fin.last L)) - Module.finrank ℚ ↥(V 0) ∧
    (∑ i : Fin L, (Module.finrank ℚ ↥(V i.succ) - Module.finrank ℚ ↥(V i.castSucc))) ≤
      n - Module.finrank ℚ ↥(V 0) := by
  have hTele : ∀ k : Nat, ∀ (W : Fin (k + 1) → Submodule ℚ (Fin n → ℚ)),
      (∀ i : Fin k, W i.castSucc ≤ W i.succ) →
      (∑ i : Fin k, (Module.finrank ℚ ↥(W i.succ) - Module.finrank ℚ ↥(W i.castSucc))) =
        Module.finrank ℚ ↥(W (Fin.last k)) - Module.finrank ℚ ↥(W 0) ∧
      Module.finrank ℚ ↥(W 0) ≤ Module.finrank ℚ ↥(W (Fin.last k)) := by
    intro k
    induction k with
    | zero =>
      intro W _
      simp
    | succ k ih =>
      intro W hW
      let W' : Fin (k + 1) → Submodule ℚ (Fin n → ℚ) := fun j => W j.castSucc
      have hW' : ∀ i : Fin k, W' i.castSucc ≤ W' i.succ := fun i => hW i.castSucc
      rcases ih W' hW' with ⟨hSum', hLe'⟩
      have hStepLe : Module.finrank ℚ ↥(W (Fin.last k).castSucc) ≤
          Module.finrank ℚ ↥(W (Fin.last (k + 1))) := by
        have hEqLast : (Fin.last k).succ = Fin.last (k + 1) := rfl
        rw [← hEqLast]
        exact Submodule.finrank_mono (hW (Fin.last k))
      rw [Fin.sum_univ_castSucc]
      have hCastSum :
          (∑ i : Fin k, (Module.finrank ℚ ↥(W i.castSucc.succ) -
              Module.finrank ℚ ↥(W i.castSucc.castSucc))) =
            ∑ i : Fin k, (Module.finrank ℚ ↥(W' i.succ) - Module.finrank ℚ ↥(W' i.castSucc)) := by
        refine Finset.sum_congr rfl (fun i _ => ?_)
        rfl
      rw [hCastSum, hSum']
      have hLastEq : (Fin.last k).succ = Fin.last (k + 1) := rfl
      have hZeroEq : W' 0 = W 0 := rfl
      have hWLastEq : W' (Fin.last k) = W (Fin.last k).castSucc := rfl
      rw [hZeroEq, hWLastEq] at hLe'
      rw [hLastEq, hZeroEq, hWLastEq]
      constructor <;> omega
  rcases hTele L V hMono with ⟨hSumEq, _⟩
  have hAmb : Module.finrank ℚ ↥(V (Fin.last L)) ≤ n := by
    have h1 := Submodule.finrank_le (V (Fin.last L))
    simpa [Module.finrank_pi_fintype] using h1
  refine ⟨hSumEq, ?_⟩
  rw [hSumEq]
  omega

/-- Ancestral 4-column archive basis matrix `A_old` of the canonical six-state delayed-revelation
    witness `{p=0, q=1, r=2, s=3, t=4, d=5}` (`Foundations-II` P07 Section 3). -/
def sixStateOldArchive : Matrix (Fin 6) (Fin 4) ℚ
  | ⟨0, _⟩, ⟨0, _⟩ => 1
  | ⟨0, _⟩, ⟨3, _⟩ => (1 / 2 : ℚ)
  | ⟨1, _⟩, ⟨0, _⟩ => 1
  | ⟨1, _⟩, ⟨3, _⟩ => (1 / 2 : ℚ)
  | ⟨2, _⟩, ⟨0, _⟩ => 1
  | ⟨2, _⟩, ⟨1, _⟩ => 1
  | ⟨3, _⟩, ⟨0, _⟩ => 1
  | ⟨3, _⟩, ⟨2, _⟩ => 1
  | ⟨4, _⟩, ⟨0, _⟩ => 1
  | ⟨4, _⟩, ⟨1, _⟩ => (1 / 2 : ℚ)
  | ⟨4, _⟩, ⟨2, _⟩ => (1 / 2 : ℚ)
  | ⟨5, _⟩, ⟨0, _⟩ => 1
  | _, _ => 0

/-- Two-step delayed separating test vector `e_q` induced by word `(a, alpha)(b, 1)`. -/
def sixStateDelayedTest : Fin 6 → ℚ := Pi.single (1 : Fin 6) 1

/-- **Canonical Six-State Delayed-Revelation Witness (`d = 2 > 1 = Δ|T|`):**
    Verifies over `Q^6` that every archived test vector in `col(sixStateOldArchive)` merges
    `p` and `q` (`x 0 = x 1`) and obeys the mixture degeneracy `2 x_t = x_r + x_s`, the two-step
    delayed test `e_q` lies outside `col(sixStateOldArchive)`, `rank(sixStateOldArchive) = 4`,
    and enlarging to full observability `⊤` forces exact archive-repair dimension `d = 2 > 1 = Δ|T|`. -/
theorem six_state_delayed_witness_repair_gt_type_split :
    (∀ x ∈ colSpace sixStateOldArchive, x 0 = x 1 ∧ 2 * x 4 = x 2 + x 3) ∧
    sixStateDelayedTest ∉ colSpace sixStateOldArchive ∧
    Module.finrank ℚ ↥(colSpace sixStateOldArchive) = 4 ∧
    archiveRepairDim sixStateOldArchive (⊤ : Submodule ℚ (Fin 6 → ℚ)) = 2 ∧
    1 < archiveRepairDim sixStateOldArchive (⊤ : Submodule ℚ (Fin 6 → ℚ)) := by
  have hInv : ∀ x ∈ colSpace sixStateOldArchive, x 0 = x 1 ∧ 2 * x 4 = x 2 + x 3 := by
    rintro x ⟨c, rfl⟩
    change sixStateOldArchive.mulVec c 0 = sixStateOldArchive.mulVec c 1 ∧
      2 * sixStateOldArchive.mulVec c 4 =
        sixStateOldArchive.mulVec c 2 + sixStateOldArchive.mulVec c 3
    simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_four]
    change (1 : ℚ) * c 0 + 0 * c 1 + 0 * c 2 + (1 / 2 : ℚ) * c 3 =
           (1 : ℚ) * c 0 + 0 * c 1 + 0 * c 2 + (1 / 2 : ℚ) * c 3 ∧
           2 * ((1 : ℚ) * c 0 + (1 / 2 : ℚ) * c 1 + (1 / 2 : ℚ) * c 2 + 0 * c 3) =
           ((1 : ℚ) * c 0 + 1 * c 1 + 0 * c 2 + 0 * c 3) +
           ((1 : ℚ) * c 0 + 0 * c 1 + 1 * c 2 + 0 * c 3)
    constructor <;> ring
  have hNotMem : sixStateDelayedTest ∉ colSpace sixStateOldArchive := by
    intro hMem
    have hEq := (hInv sixStateDelayedTest hMem).1
    have h0 : sixStateDelayedTest 0 = 0 := by simp [sixStateDelayedTest]
    have h1 : sixStateDelayedTest 1 = 1 := by simp [sixStateDelayedTest]
    linarith
  have hKer : LinearMap.ker sixStateOldArchive.mulVecLin = ⊥ := by
    rw [LinearMap.ker_eq_bot']
    intro c hc
    have hRow : ∀ i : Fin 6, sixStateOldArchive.mulVec c i = 0 := fun i => congrFun hc i
    have h5 : (1 : ℚ) * c 0 + 0 * c 1 + 0 * c 2 + 0 * c 3 = 0 := by
      have h := hRow 5
      simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_four] at h
      exact h
    have h2 : (1 : ℚ) * c 0 + 1 * c 1 + 0 * c 2 + 0 * c 3 = 0 := by
      have h := hRow 2
      simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_four] at h
      exact h
    have h3 : (1 : ℚ) * c 0 + 0 * c 1 + 1 * c 2 + 0 * c 3 = 0 := by
      have h := hRow 3
      simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_four] at h
      exact h
    have h0 : (1 : ℚ) * c 0 + 0 * c 1 + 0 * c 2 + (1 / 2 : ℚ) * c 3 = 0 := by
      have h := hRow 0
      simp only [Matrix.mulVec, dotProduct, Fin.sum_univ_four] at h
      exact h
    have hc0 : c 0 = 0 := by linarith
    have hc1 : c 1 = 0 := by linarith
    have hc2 : c 2 = 0 := by linarith
    have hc3 : c 3 = 0 := by linarith
    ext j
    fin_cases j
    · exact hc0
    · exact hc1
    · exact hc2
    · exact hc3
  have hRank : Module.finrank ℚ ↥(colSpace sixStateOldArchive) = 4 := by
    unfold colSpace
    have hRN := LinearMap.finrank_range_add_finrank_ker sixStateOldArchive.mulVecLin
    rw [hKer, finrank_bot, add_zero] at hRN
    simpa [Module.finrank_pi_fintype] using hRN
  have hRepair : archiveRepairDim sixStateOldArchive (⊤ : Submodule ℚ (Fin 6 → ℚ)) = 2 := by
    unfold archiveRepairDim
    rw [sup_top_eq, hRank]
    have hTop : Module.finrank ℚ ↥(⊤ : Submodule ℚ (Fin 6 → ℚ)) = 6 := by
      rw [finrank_top]
      simp
    rw [hTop]
  refine ⟨hInv, hNotMem, hRank, hRepair, ?_⟩
  omega

/-- Probability of a `T`-step action-observation transcript `tr : Fin T → U × O` under an
    adaptive history-dependent stochastic policy `pol` and world observation kernel `obs`. -/
def rolloutProb {T : Nat} {U O : Type}
    (pol : (t : Fin T) → (Fin t.1 → U × O) → U → ℚ)
    (obs : (t : Fin T) → (Fin t.1 → U × O) → U → O → ℚ)
    (tr : Fin T → U × O) : ℚ :=
  ∏ t : Fin T,
    pol t (fun s => tr ⟨s.1, Nat.lt_trans s.2 t.2⟩) (tr t).1 *
    obs t (fun s => tr ⟨s.1, Nat.lt_trans s.2 t.2⟩) (tr t).1 (tr t).2

/-- **Multi-Step Adaptive Anticipation Horizon Impossibility and Sequential Cumulative Bound:**
    Across `M` sequential novel-affordance emergence epochs, each preceded by `T` adaptive
    interaction steps under arbitrary history-dependent policies `pol e`, whenever two candidate
    worlds share identical pre-emergence observation kernels (`obs0 = obs1` before emergence):
    (1) the induced `T`-step adaptive transcript distributions have exact zero total-variation
        distance (`tvDist = 0`, zero pre-emergence divergence/support separation),
    (2) every `T`-step adaptive predictor incurs worst-case anticipation error at least `1/2`
        at every emergence epoch, and
    (3) cumulative worst-case anticipation error across all `M` epochs is bounded below by `M / 2`. -/
theorem multistep_adaptive_anticipation_horizon_bound
    {M T : Nat} {U O : Type} [Fintype U] [Fintype O]
    (pol : Fin M → (t : Fin T) → (Fin t.1 → U × O) → U → ℚ)
    (obs0 obs1 : Fin M → (t : Fin T) → (Fin t.1 → U × O) → U → O → ℚ)
    (hSum : ∀ e : Fin M, ∑ tr : Fin T → U × O, rolloutProb (pol e) (obs0 e) tr = 1)
    (hIndist : ∀ (e : Fin M) (t : Fin T) (pref : Fin t.1 → U × O) (u : U) (o : O),
      obs0 e t pref u o = obs1 e t pref u o) :
    (∀ e : Fin M,
      tvDist (rolloutProb (pol e) (obs0 e)) (rolloutProb (pol e) (obs1 e)) = 0) ∧
    (∀ (e : Fin M) (pi : (Fin T → U × O) → ℚ),
      (1 / 2 : ℚ) ≤
        max (anticipationErr0 (rolloutProb (pol e) (obs0 e)) pi)
            (anticipationErr1 (rolloutProb (pol e) (obs1 e)) pi)) ∧
    (∀ piSeq : Fin M → (Fin T → U × O) → ℚ,
      (M : ℚ) / 2 ≤
        ∑ e : Fin M,
          max (anticipationErr0 (rolloutProb (pol e) (obs0 e)) (piSeq e))
              (anticipationErr1 (rolloutProb (pol e) (obs1 e)) (piSeq e))) := by
  have hRollEq : ∀ (e : Fin M) (tr : Fin T → U × O),
      rolloutProb (pol e) (obs0 e) tr = rolloutProb (pol e) (obs1 e) tr := by
    intro e tr
    unfold rolloutProb
    refine Finset.prod_congr rfl (fun t _ => ?_)
    rw [hIndist e t]
  have hPerEpoch : ∀ (e : Fin M) (pi : (Fin T → U × O) → ℚ),
      (1 / 2 : ℚ) ≤
        max (anticipationErr0 (rolloutProb (pol e) (obs0 e)) pi)
            (anticipationErr1 (rolloutProb (pol e) (obs1 e)) pi) := by
    intro e pi
    exact (anticipation_half_lower_bound
      (rolloutProb (pol e) (obs0 e)) (rolloutProb (pol e) (obs1 e))
      (hSum e) (hRollEq e)).1 pi
  refine ⟨?_, hPerEpoch, ?_⟩
  · intro e
    unfold tvDist
    have hZero : ∀ tr : Fin T → U × O,
        |rolloutProb (pol e) (obs0 e) tr - rolloutProb (pol e) (obs1 e) tr| = 0 := by
      intro tr
      rw [hRollEq e tr, sub_self, abs_zero]
    simp [hZero]
  · intro piSeq
    have hSumGe :
        (∑ _e : Fin M, (1 / 2 : ℚ)) ≤
          ∑ e : Fin M,
            max (anticipationErr0 (rolloutProb (pol e) (obs0 e)) (piSeq e))
                (anticipationErr1 (rolloutProb (pol e) (obs1 e)) (piSeq e)) :=
      Finset.sum_le_sum (fun e _ => hPerEpoch e (piSeq e))
    have hConst : (∑ _e : Fin M, (1 / 2 : ℚ)) = (M : ℚ) / 2 := by
      rw [Finset.sum_const, Finset.card_univ, Fintype.card_fin, nsmul_eq_mul]
      ring
    linarith

end Noetarium.Social.BioConstraintClosure

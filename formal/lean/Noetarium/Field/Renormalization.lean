import Noetarium.Field.ProofSpacetime

/-!
# Noetarium.Field.Renormalization

Wilsonian and Connes-Kreimer Renormalization Group (RG) formalisation for
derivation trees and non-perturbative axiom extensions (ADR 0219):
1. `DerivationTree`: inductive rooted proof trees with axioms, abstracted
   effective lemma vertices, unary rules, and binary inference rules.
2. `AdmissibleCut` and `CoarseGrainStep`: proof-carrying Connes-Kreimer
   admissible cuts ensuring at most one cut along every root-to-leaf path,
   producing the renormalized trunk `coarseGrain` and pruned lemma library
   `prunedForest`.
3. `EffectiveAction`: scale-dependent action `S_eff(Λ) = S_kin(Λ) + S_int(Λ)`
   integrating directly with `Noetarium.Field.FieldAction` and
   `Noetarium.Field.WardSoundness`.
4. `PerturbativeSector` vs. `AxiomExtensionJump` (`S₀ → S₀ + ΔS`): exact
   closure of disconnected perturbative sectors under arbitrary finite
   `S₀`-derivations and strict reachability lift under non-perturbative axiom
   extension.
-/

universe u v w

namespace Noetarium.Field

/-! ## 1. Derivation Trees and Admissible Cuts -/

/-- Elementary maximum on `Nat` for proof-tree depth calculations. -/
def natMax (a b : Nat) : Nat :=
  if a ≤ b then b else a

theorem natMax_mono {a₁ a₂ b₁ b₂ : Nat} (ha : a₁ ≤ a₂) (hb : b₁ ≤ b₂) :
    natMax a₁ b₁ ≤ natMax a₂ b₂ := by
  unfold natMax
  by_cases h1 : a₁ ≤ b₁ <;> by_cases h2 : a₂ ≤ b₂ <;> simp [h1, h2] <;> omega

/-- Rooted derivation tree whose nodes carry target propositions `P` and
    inference rule labels `R`, plus abstracted effective lemma vertices
    (`lemmaLeaf`) produced by Wilsonian / Connes-Kreimer coarse-graining. -/
inductive DerivationTree (P : Type u) (R : Type v) : Type (max u v) where
  | leaf (prop : P) : DerivationTree P R
  | lemmaLeaf (prop : P) (lemmaId : Nat) : DerivationTree P R
  | unary (prop : P) (rule : R) (sub : DerivationTree P R) : DerivationTree P R
  | binary (prop : P) (rule : R) (left right : DerivationTree P R) : DerivationTree P R

namespace DerivationTree

/-- Target proposition proved at the root of a derivation tree. -/
def conclusion {P : Type u} {R : Type v} : DerivationTree P R → P
  | .leaf p => p
  | .lemmaLeaf p _ => p
  | .unary p _ _ => p
  | .binary p _ _ _ => p

/-- Proof depth (longest root-to-leaf inference chain). Abstracted lemma
    vertices have depth `0`. -/
def depth {P : Type u} {R : Type v} : DerivationTree P R → Nat
  | .leaf _ => 0
  | .lemmaLeaf _ _ => 0
  | .unary _ _ sub => sub.depth + 1
  | .binary _ _ l r => natMax l.depth r.depth + 1

/-- Total vertex count of a derivation tree. -/
def size {P : Type u} {R : Type v} : DerivationTree P R → Nat
  | .leaf _ => 1
  | .lemmaLeaf _ _ => 1
  | .unary _ _ sub => sub.size + 1
  | .binary _ _ l r => l.size + r.size + 1

theorem size_pos {P : Type u} {R : Type v} (t : DerivationTree P R) :
    1 ≤ t.size := by
  cases t <;> simp [size] <;> omega

end DerivationTree

/-- **Connes-Kreimer Admissible Cut:** indexed over a tree `t`, structurally
    guaranteeing that every path from the root to a leaf crosses at most one
    cut vertex (`cutHere`). -/
inductive AdmissibleCut {P : Type u} {R : Type v} :
    DerivationTree P R → Type (max u v) where
  | cutHere (t : DerivationTree P R) (lemmaId : Nat) : AdmissibleCut t
  | keepLeaf (p : P) : AdmissibleCut (.leaf p)
  | keepLemma (p : P) (lemmaId : Nat) : AdmissibleCut (.lemmaLeaf p lemmaId)
  | stepUnary (p : P) (rule : R) {sub : DerivationTree P R}
      (c : AdmissibleCut sub) : AdmissibleCut (.unary p rule sub)
  | stepBinary (p : P) (rule : R) {l r : DerivationTree P R}
      (cl : AdmissibleCut l) (cr : AdmissibleCut r) : AdmissibleCut (.binary p rule l r)

/-- Explicit coarse-graining step bundling a derivation tree and an admissible
    cut that collapses repeated subtrees into effective lemma vertices. -/
structure CoarseGrainStep (P : Type u) (R : Type v) where
  source : DerivationTree P R
  cut : AdmissibleCut source

namespace AdmissibleCut

/-- Renormalized trunk `R_c(t)` obtained by replacing every cut subtree with
    an effective lemma leaf bearing the exact same conclusion. -/
def coarseGrain {P : Type u} {R : Type v} :
    {t : DerivationTree P R} → AdmissibleCut t → DerivationTree P R
  | _, .cutHere t lemmaId => .lemmaLeaf t.conclusion lemmaId
  | _, .keepLeaf p => .leaf p
  | _, .keepLemma p lemmaId => .lemmaLeaf p lemmaId
  | _, .stepUnary p rule c => .unary p rule (coarseGrain c)
  | _, .stepBinary p rule cl cr => .binary p rule (coarseGrain cl) (coarseGrain cr)

/-- Pruned forest `P_c(t)` of subtrees extracted into the effective lemma library. -/
def prunedForest {P : Type u} {R : Type v} :
    {t : DerivationTree P R} → AdmissibleCut t → List (DerivationTree P R)
  | _, .cutHere t _ => [t]
  | _, .keepLeaf _ => []
  | _, .keepLemma _ _ => []
  | _, .stepUnary _ _ c => prunedForest c
  | _, .stepBinary _ _ cl cr => prunedForest cl ++ prunedForest cr

/-- Predicate stating that an admissible cut abstracts at least one non-trivial
    (multi-node) subtree. -/
def hasDeepCut {P : Type u} {R : Type v} :
    {t : DerivationTree P R} → AdmissibleCut t → Prop
  | _, .cutHere t _ => 1 < t.size
  | _, .keepLeaf _ => False
  | _, .keepLemma _ _ => False
  | _, .stepUnary _ _ c => hasDeepCut c
  | _, .stepBinary _ _ cl cr => hasDeepCut cl ∨ hasDeepCut cr

/-- **Conclusion Preservation (Subject Reduction of Coarse-Graining):**
    abstracting any admissible cut leaves the proved root proposition
    identically unchanged. -/
theorem coarseGrain_preserves_conclusion {P : Type u} {R : Type v}
    {t : DerivationTree P R} (c : AdmissibleCut t) :
    (coarseGrain c).conclusion = t.conclusion := by
  cases c <;> rfl

/-- **Monotone Proof-Depth Compression:** coarse-graining along any admissible
    cut never increases proof depth. -/
theorem coarseGrain_depth_le {P : Type u} {R : Type v}
    {t : DerivationTree P R} (c : AdmissibleCut t) :
    (coarseGrain c).depth ≤ t.depth := by
  induction c with
  | cutHere t lemmaId =>
    simp [coarseGrain, DerivationTree.depth]
  | keepLeaf p =>
    simp [coarseGrain, DerivationTree.depth]
  | keepLemma p lemmaId =>
    simp [coarseGrain, DerivationTree.depth]
  | stepUnary p rule c ih =>
    simp only [coarseGrain, DerivationTree.depth]
    omega
  | stepBinary p rule cl cr ihl ihr =>
    simp only [coarseGrain, DerivationTree.depth]
    have hMax := natMax_mono ihl ihr
    omega

/-- **Monotone Proof-Size Compression:** coarse-graining along any admissible
    cut never increases total derivation tree size. -/
theorem coarseGrain_size_le {P : Type u} {R : Type v}
    {t : DerivationTree P R} (c : AdmissibleCut t) :
    (coarseGrain c).size ≤ t.size := by
  induction c with
  | cutHere t lemmaId =>
    simp only [coarseGrain, DerivationTree.size]
    exact t.size_pos
  | keepLeaf p =>
    simp [coarseGrain, DerivationTree.size]
  | keepLemma p lemmaId =>
    simp [coarseGrain, DerivationTree.size]
  | stepUnary p rule c ih =>
    simp only [coarseGrain, DerivationTree.size]
    omega
  | stepBinary p rule cl cr ihl ihr =>
    simp only [coarseGrain, DerivationTree.size]
    omega

/-- **Strict Compression Under Relevant Lemma Abstraction:** abstracting at
    least one non-trivial subtree strictly decreases total proof size. -/
theorem coarseGrain_size_lt_of_deepCut {P : Type u} {R : Type v}
    {t : DerivationTree P R} (c : AdmissibleCut t) (hDeep : hasDeepCut c) :
    (coarseGrain c).size < t.size := by
  induction c with
  | cutHere t lemmaId =>
    simp only [coarseGrain, DerivationTree.size]
    exact hDeep
  | keepLeaf p =>
    exact False.elim hDeep
  | keepLemma p lemmaId =>
    exact False.elim hDeep
  | stepUnary p rule c ih =>
    simp only [coarseGrain, DerivationTree.size]
    have hSub := ih hDeep
    omega
  | stepBinary p rule cl cr ihl ihr =>
    simp only [coarseGrain, DerivationTree.size]
    cases hDeep with
    | inl hL =>
      have hLt := ihl hL
      have hLe := coarseGrain_size_le cr
      omega
    | inr hR =>
      have hLe := coarseGrain_size_le cl
      have hLt := ihr hR
      omega

/-- **Strict Depth Drop at Root Lemma Abstraction:** collapsing a non-leaf
    derivation tree at the root drops its depth strictly from `> 0` to `0`. -/
theorem coarseGrain_root_depth_drop {P : Type u} {R : Type v}
    (t : DerivationTree P R) (lemmaId : Nat) (hPos : 0 < t.depth) :
    (coarseGrain (AdmissibleCut.cutHere t lemmaId)).depth < t.depth := by
  simp only [coarseGrain, DerivationTree.depth]
  exact hPos

end AdmissibleCut

/-- Renormalized output tree of a `CoarseGrainStep`. -/
def CoarseGrainStep.apply {P : Type u} {R : Type v}
    (s : CoarseGrainStep P R) : DerivationTree P R :=
  AdmissibleCut.coarseGrain s.cut

/-! ## 2. Effective Action `S_eff(Λ)` and Ward-Soundness Preservation -/

/-- Scale-dependent Wilsonian effective action `S_eff(Λ)` on derivation trees,
    splitting propagator weights (`leafCost`, `lemmaCost`) from interaction
    vertex weights (`unaryCost`, `binaryCost`). -/
structure EffectiveAction (P : Type u) (R : Type v) where
  leafCost : Nat → P → Nat
  lemmaCost : Nat → Nat → Nat
  unaryCost : Nat → R → Nat
  binaryCost : Nat → R → Nat

namespace EffectiveAction

/-- Kinetic (propagator/leaf) action at scale `Λ`. -/
def sKin {P : Type u} {R : Type v} (E : EffectiveAction P R) (scale : Nat) :
    DerivationTree P R → Nat
  | .leaf p => E.leafCost scale p
  | .lemmaLeaf _ lemmaId => E.lemmaCost scale lemmaId
  | .unary _ _ sub => E.sKin scale sub
  | .binary _ _ l r => E.sKin scale l + E.sKin scale r

/-- Interaction (inference-vertex) action at scale `Λ`. -/
def sInt {P : Type u} {R : Type v} (E : EffectiveAction P R) (scale : Nat) :
    DerivationTree P R → Nat
  | .leaf _ => 0
  | .lemmaLeaf _ _ => 0
  | .unary _ rule sub => E.unaryCost scale rule + E.sInt scale sub
  | .binary _ rule l r => E.binaryCost scale rule + E.sInt scale l + E.sInt scale r

/-- Induced `FieldAction` on `DerivationTree P R` at RG scale `Λ`. -/
def toFieldAction {P : Type u} {R : Type v} (E : EffectiveAction P R) (scale : Nat) :
    FieldAction (DerivationTree P R) where
  sKin := E.sKin scale
  sInt := E.sInt scale

/-- Total effective action `S_eff(Λ, t) = S_kin(Λ, t) + S_int(Λ, t)`. -/
def eval {P : Type u} {R : Type v} (E : EffectiveAction P R) (scale : Nat)
    (t : DerivationTree P R) : Nat :=
  (E.toFieldAction scale).total t

theorem eval_unary {P : Type u} {R : Type v} (E : EffectiveAction P R) (scale : Nat)
    (p : P) (rule : R) (sub : DerivationTree P R) :
    E.eval scale (.unary p rule sub) = E.unaryCost scale rule + E.eval scale sub := by
  simp only [eval, toFieldAction, FieldAction.total, sKin, sInt]
  omega

theorem eval_binary {P : Type u} {R : Type v} (E : EffectiveAction P R) (scale : Nat)
    (p : P) (rule : R) (l r : DerivationTree P R) :
    E.eval scale (.binary p rule l r) =
      E.binaryCost scale rule + E.eval scale l + E.eval scale r := by
  simp only [eval, toFieldAction, FieldAction.total, sKin, sInt]
  omega

/-- Every cut vertex replaces a subtree whose bare action is at least the
    effective lemma vertex cost at scale `Λ`. -/
def CutCostBounded {P : Type u} {R : Type v} (E : EffectiveAction P R) (scale : Nat) :
    {t : DerivationTree P R} → AdmissibleCut t → Prop
  | _, .cutHere t lemmaId => E.lemmaCost scale lemmaId ≤ E.eval scale t
  | _, .keepLeaf _ => True
  | _, .keepLemma _ _ => True
  | _, .stepUnary _ _ c => CutCostBounded E scale c
  | _, .stepBinary _ _ cl cr => CutCostBounded E scale cl ∧ CutCostBounded E scale cr

/-- Exact RG matching condition: each abstracted lemma counterterm equals the
    exact effective action of the replaced subtree at scale `Λ`. -/
def CutCostMatched {P : Type u} {R : Type v} (E : EffectiveAction P R) (scale : Nat) :
    {t : DerivationTree P R} → AdmissibleCut t → Prop
  | _, .cutHere t lemmaId => E.lemmaCost scale lemmaId = E.eval scale t
  | _, .keepLeaf _ => True
  | _, .keepLemma _ _ => True
  | _, .stepUnary _ _ c => CutCostMatched E scale c
  | _, .stepBinary _ _ cl cr => CutCostMatched E scale cl ∧ CutCostMatched E scale cr

/-- **Monotone Effective-Action Reduction:** whenever effective lemma vertices
    cost no more than their cut subtrees, coarse-graining monotonically reduces
    or preserves `S_eff(Λ)`. -/
theorem eval_coarseGrain_le {P : Type u} {R : Type v}
    (E : EffectiveAction P R) (scale : Nat)
    {t : DerivationTree P R} (c : AdmissibleCut t)
    (hBound : CutCostBounded E scale c) :
    E.eval scale (AdmissibleCut.coarseGrain c) ≤ E.eval scale t := by
  induction c with
  | cutHere t lemmaId =>
    change E.lemmaCost scale lemmaId + 0 ≤ E.eval scale t
    rw [Nat.add_zero]
    exact hBound
  | keepLeaf p =>
    exact Nat.le_refl _
  | keepLemma p lemmaId =>
    exact Nat.le_refl _
  | stepUnary p rule c ih =>
    simp only [AdmissibleCut.coarseGrain]
    rw [eval_unary, eval_unary]
    have hSub := ih hBound
    omega
  | stepBinary p rule cl cr ihl ihr =>
    simp only [AdmissibleCut.coarseGrain]
    rw [eval_binary, eval_binary]
    have hL := ihl hBound.1
    have hR := ihr hBound.2
    omega

/-- **Exact Effective-Action Conservation under RG Matching:** when lemma
    counterterms exactly match cut subtree actions, `S_eff(Λ)` is invariant. -/
theorem eval_coarseGrain_eq {P : Type u} {R : Type v}
    (E : EffectiveAction P R) (scale : Nat)
    {t : DerivationTree P R} (c : AdmissibleCut t)
    (hMatch : CutCostMatched E scale c) :
    E.eval scale (AdmissibleCut.coarseGrain c) = E.eval scale t := by
  induction c with
  | cutHere t lemmaId =>
    change E.lemmaCost scale lemmaId + 0 = E.eval scale t
    rw [Nat.add_zero]
    exact hMatch
  | keepLeaf p =>
    rfl
  | keepLemma p lemmaId =>
    rfl
  | stepUnary p rule c ih =>
    simp only [AdmissibleCut.coarseGrain]
    rw [eval_unary, eval_unary, ih hMatch]
  | stepBinary p rule cl cr ihl ihr =>
    simp only [AdmissibleCut.coarseGrain]
    rw [eval_binary, eval_binary, ihl hMatch.1, ihr hMatch.2]

/-- **Ward-Soundness Preservation Under Coarse-Graining:** any admissible cut
    policy satisfying exact RG matching induces a `WardSoundness` operator
    preserving both derived propositions (`conclusion`) and effective action
    `S_eff(Λ)`. -/
theorem coarseGrain_policy_ward_sound {P : Type u} {R : Type v}
    (E : EffectiveAction P R) (scale : Nat)
    (policy : (t : DerivationTree P R) → AdmissibleCut t)
    (hMatch : ∀ t : DerivationTree P R, CutCostMatched E scale (policy t)) :
    WardSoundness DerivationTree.conclusion (E.toFieldAction scale)
      (fun t => AdmissibleCut.coarseGrain (policy t)) where
  subject_reduction := fun t => AdmissibleCut.coarseGrain_preserves_conclusion (policy t)
  action_invariant := fun t => eval_coarseGrain_eq E scale (policy t) (hMatch t)

end EffectiveAction

/-! ## 3. Perturbative Sector Closure vs. Non-Perturbative Axiom Extension Jump -/

/-- Perturbative derivation system `S₀` with topological sector invariant
    `sector : St → Sec` conserved by every `S₀`-step. -/
structure PerturbativeSector (St : Type u) (Sec : Type v) where
  step0 : St → St → Prop
  sector : St → Sec
  conserves_sector : ∀ (x y : St), step0 x y → sector y = sector x

/-- Non-perturbative axiom extension `S₀ → S₀ + ΔS` adding new transitions
    `deltaStep` on top of a perturbative base `base`. -/
structure AxiomExtensionJump (St : Type u) (Sec : Type v) where
  base : PerturbativeSector St Sec
  deltaStep : St → St → Prop

/-- Finite multi-step perturbative reachability using only `S₀` rules. -/
inductive PerturbativeReach {St : Type u} {Sec : Type v}
    (P : PerturbativeSector St Sec) (x₀ : St) : St → Prop where
  | refl : PerturbativeReach P x₀ x₀
  | step {x y : St} : PerturbativeReach P x₀ x → P.step0 x y → PerturbativeReach P x₀ y

/-- Finite multi-step reachability under extended action `S₀ + ΔS`. -/
inductive ExtendedReach {St : Type u} {Sec : Type v}
    (J : AxiomExtensionJump St Sec) (x₀ : St) : St → Prop where
  | refl : ExtendedReach J x₀ x₀
  | stepBase {x y : St} : ExtendedReach J x₀ x → J.base.step0 x y → ExtendedReach J x₀ y
  | stepJump {x y : St} : ExtendedReach J x₀ x → J.deltaStep x y → ExtendedReach J x₀ y

/-- **Sector Invariance Along Arbitrary Finite `S₀`-Derivations:** every
    perturbatively reachable proposition lies in the exact same sector as `x₀`. -/
theorem perturbative_sector_invariant {St : Type u} {Sec : Type v}
    (P : PerturbativeSector St Sec) {x₀ y : St}
    (hReach : PerturbativeReach P x₀ y) :
    P.sector y = P.sector x₀ := by
  induction hReach with
  | refl => rfl
  | step _ hStep ih => exact (P.conserves_sector _ _ hStep).trans ih

/-- **Exact Perturbative Sector Closure Theorem:** any proposition `target`
    lying in a disconnected topological sector (`sector target ≠ sector start`)
    is strictly unreachable in ANY finite number of perturbative `S₀`-steps. -/
theorem disconnected_sector_unreachable_perturbatively {St : Type u} {Sec : Type v}
    (P : PerturbativeSector St Sec) {start target : St}
    (hDiff : P.sector target ≠ P.sector start) :
    ¬ PerturbativeReach P start target := by
  intro hReach
  exact hDiff (perturbative_sector_invariant P hReach)

/-- **Conservativity of Axiom Embedding:** every perturbatively reachable state
    remains reachable after extending `S₀` to `S₀ + ΔS`. -/
theorem perturbative_embeds_in_extended {St : Type u} {Sec : Type v}
    (J : AxiomExtensionJump St Sec) {x₀ y : St}
    (hReach : PerturbativeReach J.base x₀ y) :
    ExtendedReach J x₀ y := by
  induction hReach with
  | refl => exact ExtendedReach.refl
  | step _ hStep ih => exact ExtendedReach.stepBase ih hStep

/-- **Strict Reachability Lift Under Non-Perturbative Axiom Extension:** if an
    axiom extension `ΔS` introduces a transition `start → target` crossing into
    a distinct sector (`sector target ≠ sector start`), then `target` is
    unprovable in `S₀` yet provable in `S₀ + ΔS`. -/
theorem axiom_extension_strict_reachability_lift {St : Type u} {Sec : Type v}
    (J : AxiomExtensionJump St Sec) {start target : St}
    (hDiff : J.base.sector target ≠ J.base.sector start)
    (hJump : J.deltaStep start target) :
    ¬ PerturbativeReach J.base start target ∧ ExtendedReach J start target := by
  constructor
  · exact disconnected_sector_unreachable_perturbatively J.base hDiff
  · exact ExtendedReach.stepJump ExtendedReach.refl hJump

/-- Concrete Gödelian / universe-level sector jump witness: `S₀` acts within a
    fixed sector `s` (`(s, n) → (s, n + 1)`), while `ΔS` jumps `(0, 0) → (1, 0)`. -/
def godelSectorJump : AxiomExtensionJump (Nat × Nat) Nat where
  base := {
    step0 := fun x y => x.1 = y.1 ∧ y.2 = x.2 + 1
    sector := fun x => x.1
    conserves_sector := fun _ _ h => h.1.symm
  }
  deltaStep := fun x y => x = (0, 0) ∧ y = (1, 0)

theorem godel_sector_jump_strict_lift :
    ¬ PerturbativeReach godelSectorJump.base (0, 0) (1, 0) ∧
    ExtendedReach godelSectorJump (0, 0) (1, 0) :=
  axiom_extension_strict_reachability_lift godelSectorJump
    (by decide) ⟨rfl, rfl⟩

end Noetarium.Field

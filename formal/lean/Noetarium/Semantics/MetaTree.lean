import Noetarium.Kernel.Verdict
import Mathlib.CategoryTheory.Functor.Basic

/-!
# Noetarium.Semantics.MetaTree

Formal algebraic foundation of the **Contextual Syntax-Tree Semantic Meta-Framework**
(`hermeneia::meta` in Lean 4).

Provides both:
  - **Part A (Hooked Multi-Branching Trees):** `SyntaxTree`/`SyntaxForest`,
    `ContextualAlgebra`, `MergeCheckHook`, observational purity
    (`evalTreeWithChecks_fst_eq_evalTree`), inductive soundness
    (`sound_hook_implies_trace_clean`), and failure localisation
    (`failure_localizes_to_event`).
  - **Part B (Many-Sorted Dependent-Arity Signatures, Transport, Substitution,
    Category-Valued Functorial Semantics, Anti-Silent-Repair Sort Checking, and
    Authorized Action Gates):**
    - `Sorted.Signature I`, `Sorted.Term S s`, `Sorted.Interpretation S`, `Sorted.eval_unique`
    - Two-law `Sorted.Comparison` (`slotLaw` + `resultLaw`) and `Sorted.eval_transport`
    - Typed `Sorted.Occurrence`, `Sorted.fill`, `Sorted.focus`, and `Sorted.eval_substitute`
    - Machine-checked Mathlib functor construction `Sorted.CatInterpretation.evalFunctor`
    - Static sort-checker anti-silent-repair contract `Sorted.SortChecker`
    - `AuthorizedGate` (`schedule_idempotent`, `changed_requires_gate`, `replay_stale`)
      and `unresolved_erasure_refutes_update` (proving why erasing unresolved trace reasons
      breaks deterministic update descent!).
-/

universe u₁ u₂ u₃ u₄ u₅ u₆ u₇ u₈

namespace Noetarium.Semantics

open Noetarium.Kernel

mutual
/-- Multi-branching typed syntax tree with leaf atoms and interior merge operators. -/
inductive SyntaxTree (Op : Type u₁) (Atom : Type u₂) : Type (max u₁ u₂) where
  | leaf (nodeId : String) (atom : Atom) : SyntaxTree Op Atom
  | node (nodeId : String) (op : Op) (children : SyntaxForest Op Atom) : SyntaxTree Op Atom

/-- Ordered sequence of sub-syntax trees attached to a merge node. -/
inductive SyntaxForest (Op : Type u₁) (Atom : Type u₂) : Type (max u₁ u₂) where
  | nil : SyntaxForest Op Atom
  | cons (head : SyntaxTree Op Atom) (tail : SyntaxForest Op Atom) : SyntaxForest Op Atom
end

/-- Convenience conversion from a standard `List` of subtrees to a `SyntaxForest`. -/
def SyntaxForest.ofList {Op : Type u₁} {Atom : Type u₂} :
    List (SyntaxTree Op Atom) → SyntaxForest Op Atom
  | [] => .nil
  | t :: ts => .cons t (SyntaxForest.ofList ts)

/-- A bidirectional contextual semantic algebra over a syntax signature `(Op, Atom)`.
    `Ctx` and `Sem` may come from ANY well-formed semantic space category (non-metric
    posets, relational/sheaf spaces, logical theories, dynamical states, or LLM adapters). -/
structure ContextualAlgebra (Op : Type u₁) (Atom : Type u₂) (Ctx : Type u₃) (Sem : Type u₄) where
  pushCtx : Ctx → Op → Nat → Ctx
  evalAtom : Ctx → Atom → Sem
  merge : Ctx → Op → List Sem → Sem

/-- A context-and-semantics homomorphism `(fCtx, fSem)` between two contextual algebras
    `alg₁` and `alg₂` preserves context propagation, leaf evaluation, and subtree merging. -/
structure ContextualHom
    {Op : Type u₁} {Atom : Type u₂}
    {Ctx₁ : Type u₃} {Sem₁ : Type u₄} {Ctx₂ : Type u₅} {Sem₂ : Type u₆}
    (alg₁ : ContextualAlgebra Op Atom Ctx₁ Sem₁)
    (alg₂ : ContextualAlgebra Op Atom Ctx₂ Sem₂) where
  fCtx : Ctx₁ → Ctx₂
  fSem : Sem₁ → Sem₂
  map_push : ∀ ctx op idx, fCtx (alg₁.pushCtx ctx op idx) = alg₂.pushCtx (fCtx ctx) op idx
  map_atom : ∀ ctx a, fSem (alg₁.evalAtom ctx a) = alg₂.evalAtom (fCtx ctx) a
  map_merge : ∀ ctx op xs, fSem (alg₁.merge ctx op xs) = alg₂.merge (fCtx ctx) op (xs.map fSem)

/-- Actions decided by merge-triggered check hooks (pure data — side-effect-free in core). -/
inductive MergeAction : Type where
  | accept : MergeAction
  | annotateReport (note : String) : MergeAction
  | requestRevision (reason : String) : MergeAction
  | requestExternalProposal (modelHint : String) (prompt : String) : MergeAction
  | escalateToLean (obligationName : String) : MergeAction
  | haltObstruction (reason : String) : MergeAction
  deriving DecidableEq, Repr

/-- Record emitted whenever a check event fires at a syntax tree merge node. -/
structure CheckEventRecord where
  nodeId : String
  checkName : String
  status : Status
  action : MergeAction
  report : String
  deriving DecidableEq, Repr

/-- A merge-triggered check hook inspects `(nodeId, ctx, op, childValues, mergedValue)`
    and produces zero or more `CheckEventRecord`s. -/
abbrev MergeCheckHook (Op : Type u₁) (Ctx : Type u₃) (Sem : Type u₄) :=
  String → Ctx → Op → List Sem → Sem → List CheckEventRecord

/-- Predicate asserting that no check event in a trace failed (`status ≠ fails`). -/
def TraceClean (events : List CheckEventRecord) : Prop :=
  ∀ e ∈ events, e.status ≠ Status.fails

/-- **Obstruction Localization Theorem:** if a tree evaluation trace is NOT clean,
    then there exists an explicit failing `CheckEventRecord` naming the exact `nodeId`,
    `checkName`, `action`, and `report` where the merge check failed. -/
theorem failure_localizes_to_event {events : List CheckEventRecord}
    (hDirty : ¬ TraceClean events) :
    ∃ e ∈ events, e.status = Status.fails := by
  apply Classical.byContradiction
  intro hNoFail
  apply hDirty
  intro e he hFails
  exact hNoFail ⟨e, he, hFails⟩

mutual
/-- Evaluate a syntax tree under root context `ctx`, returning its synthesised semantic value. -/
def evalTree {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem) (ctx : Ctx) :
    SyntaxTree Op Atom → Sem
  | .leaf _ a => alg.evalAtom ctx a
  | .node _ op children => alg.merge ctx op (evalForest alg ctx op 0 children)

def evalForest {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (ctx : Ctx) (op : Op) (idx : Nat) : SyntaxForest Op Atom → List Sem
  | .nil => []
  | .cons t ts => evalTree alg (alg.pushCtx ctx op idx) t :: evalForest alg ctx op (idx + 1) ts
end

/-- **Compositional Evaluation Law:** evaluating a merge node equals applying `alg.merge`
    to the recursively evaluated sub-syntax trees under their pushed contexts. -/
theorem evalTree_node {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (ctx : Ctx) (nid : String) (op : Op) (children : SyntaxForest Op Atom) :
    evalTree alg ctx (.node nid op children) =
      alg.merge ctx op (evalForest alg ctx op 0 children) := by
  simp [evalTree]

mutual
/-- **Context Naturality / Initial-Algebra Homomorphism Theorem:**
    any structure-preserving translation `(fCtx, fSem)` commutes with evaluating EVERY
    syntax tree of arbitrary depth! -/
theorem evalTree_natural
    {Op : Type u₁} {Atom : Type u₂}
    {Ctx₁ : Type u₃} {Sem₁ : Type u₄} {Ctx₂ : Type u₅} {Sem₂ : Type u₆}
    {alg₁ : ContextualAlgebra Op Atom Ctx₁ Sem₁}
    {alg₂ : ContextualAlgebra Op Atom Ctx₂ Sem₂}
    (φ : ContextualHom alg₁ alg₂) (ctx : Ctx₁) :
    ∀ (t : SyntaxTree Op Atom),
      φ.fSem (evalTree alg₁ ctx t) = evalTree alg₂ (φ.fCtx ctx) t
  | .leaf _ a => by simp only [evalTree]; exact φ.map_atom ctx a
  | .node _ op children => by
      simp only [evalTree]
      rw [φ.map_merge, evalForest_natural φ ctx op 0 children]

theorem evalForest_natural
    {Op : Type u₁} {Atom : Type u₂}
    {Ctx₁ : Type u₃} {Sem₁ : Type u₄} {Ctx₂ : Type u₅} {Sem₂ : Type u₆}
    {alg₁ : ContextualAlgebra Op Atom Ctx₁ Sem₁}
    {alg₂ : ContextualAlgebra Op Atom Ctx₂ Sem₂}
    (φ : ContextualHom alg₁ alg₂) (ctx : Ctx₁) (op : Op) (idx : Nat) :
    ∀ (ts : SyntaxForest Op Atom),
      (evalForest alg₁ ctx op idx ts).map φ.fSem =
        evalForest alg₂ (φ.fCtx ctx) op idx ts
  | .nil => by simp [evalForest]
  | .cons t ts => by
      simp only [evalForest, List.map_cons]
      rw [evalTree_natural φ (alg₁.pushCtx ctx op idx) t,
          φ.map_push ctx op idx,
          evalForest_natural φ ctx op (idx + 1) ts]
end

mutual
/-- Run compositional evaluation with merge-triggered check hooks, collecting both the
    synthesised semantic value and the complete trace of check events across the tree. -/
def evalTreeWithChecks {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (hook : MergeCheckHook Op Ctx Sem) (ctx : Ctx) :
    SyntaxTree Op Atom → Sem × List CheckEventRecord
  | .leaf _ a => (alg.evalAtom ctx a, [])
  | .node nid op children =>
      let res := evalForestChecks alg hook ctx op 0 children
      let merged := alg.merge ctx op res.1
      let here := hook nid ctx op res.1 merged
      (merged, res.2 ++ here)

def evalForestChecks {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (hook : MergeCheckHook Op Ctx Sem)
    (ctx : Ctx) (op : Op) (idx : Nat) :
    SyntaxForest Op Atom → List Sem × List CheckEventRecord
  | .nil => ([], [])
  | .cons t ts =>
      let r1 := evalTreeWithChecks alg hook (alg.pushCtx ctx op idx) t
      let r2 := evalForestChecks alg hook ctx op (idx + 1) ts
      (r1.1 :: r2.1, r1.2 ++ r2.2)
end

mutual
/-- Adding merge-triggered check hooks NEVER alters the pure synthesised semantic value! -/
theorem evalTreeWithChecks_fst_eq_evalTree {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (hook : MergeCheckHook Op Ctx Sem) (ctx : Ctx) :
    ∀ (t : SyntaxTree Op Atom),
      (evalTreeWithChecks alg hook ctx t).1 = evalTree alg ctx t
  | .leaf _ _ => by simp [evalTreeWithChecks, evalTree]
  | .node _ op children => by
      simp only [evalTreeWithChecks, evalTree]
      rw [evalForestChecks_fst_eq_evalForest alg hook ctx op 0 children]

theorem evalForestChecks_fst_eq_evalForest {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (hook : MergeCheckHook Op Ctx Sem) (ctx : Ctx) (op : Op) (idx : Nat) :
    ∀ (ts : SyntaxForest Op Atom),
      (evalForestChecks alg hook ctx op idx ts).1 = evalForest alg ctx op idx ts
  | .nil => by simp [evalForestChecks, evalForest]
  | .cons t ts => by
      simp only [evalForestChecks, evalForest]
      rw [evalTreeWithChecks_fst_eq_evalTree alg hook (alg.pushCtx ctx op idx) t,
          evalForestChecks_fst_eq_evalForest alg hook ctx op (idx + 1) ts]
end

mutual
/-- **Inductive Merge Soundness Theorem:** if a hook never emits a failing event on any
    merge, then the entire syntax tree's evaluation trace is guaranteed `TraceClean`. -/
theorem sound_hook_implies_trace_clean {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (hook : MergeCheckHook Op Ctx Sem)
    (hSound : ∀ nid ctx op vals merged e, e ∈ hook nid ctx op vals merged → e.status ≠ Status.fails)
    (ctx : Ctx) :
    ∀ (t : SyntaxTree Op Atom), TraceClean (evalTreeWithChecks alg hook ctx t).2
  | .leaf _ _ => by
      intro e he
      simp [evalTreeWithChecks] at he
  | .node nid op children => by
      intro e he
      simp only [evalTreeWithChecks, List.mem_append] at he
      rcases he with hChild | hHere
      · exact sound_hook_implies_forest_clean alg hook hSound ctx op 0 children e hChild
      · exact hSound nid ctx op _ _ e hHere

theorem sound_hook_implies_forest_clean {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (hook : MergeCheckHook Op Ctx Sem)
    (hSound : ∀ nid ctx op vals merged e, e ∈ hook nid ctx op vals merged → e.status ≠ Status.fails)
    (ctx : Ctx) (op : Op) (idx : Nat) :
    ∀ (ts : SyntaxForest Op Atom), TraceClean (evalForestChecks alg hook ctx op idx ts).2
  | .nil => by
      intro e he
      simp [evalForestChecks] at he
  | .cons t ts => by
      intro e he
      simp only [evalForestChecks, List.mem_append] at he
      rcases he with h1 | h2
      · exact sound_hook_implies_trace_clean alg hook hSound (alg.pushCtx ctx op idx) t e h1
      · exact sound_hook_implies_forest_clean alg hook hSound ctx op (idx + 1) ts e h2
end

/-! ## Part B. Many-Sorted Contextual Signatures, Transport, Substitution, and Functorial Semantics -/

namespace Sorted

/-- A finite-arity many-sorted syntax signature over sort index type `I`.
    Nullary constructors (`arity o = 0`) act uniformly as context-sensitive leaves. -/
structure Signature (I : Type u₁) where
  Op : I → Type u₂
  arity : {s : I} → Op s → Nat
  slot : {s : I} → (o : Op s) → Fin (arity o) → I

/-- Well-sorted syntax trees indexed by their output sort `s : I`. -/
inductive Term {I : Type u₁} (S : Signature.{u₁, u₂} I) : I → Type (max u₁ u₂) where
  | node {s : I} (o : S.Op s) (child : (i : Fin (S.arity o)) → Term S (S.slot o i)) :
      Term S s

/-- Sort-indexed contextual interpretation: inherited contexts `K s` flow downward via
    `slotMap`, and synthesised values `V s` combine upward via `combine`. No metric assumed. -/
structure Interpretation {I : Type u₁} (S : Signature.{u₁, u₂} I) where
  K : I → Type u₃
  V : I → Type u₄
  slotMap : {s : I} → (o : S.Op s) → (i : Fin (S.arity o)) → K s → K (S.slot o i)
  combine : {s : I} → (o : S.Op s) → K s → ((i : Fin (S.arity o)) → V (S.slot o i)) → V s

/-- Structural evaluation of a many-sorted tree under inherited context `ctx`. -/
def eval {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : Interpretation.{u₁, u₂, u₃, u₄} S) {s : I} (t : Term S s) : A.K s → A.V s :=
  match t with
  | .node o child => fun ctx =>
      A.combine o ctx (fun i => eval A (child i) (A.slotMap o i ctx))
termination_by structural t

theorem eval_node {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : Interpretation.{u₁, u₂, u₃, u₄} S) {s : I} (o : S.Op s)
    (child : (i : Fin (S.arity o)) → Term S (S.slot o i)) (ctx : A.K s) :
    eval A (.node o child) ctx =
      A.combine o ctx (fun i => eval A (child i) (A.slotMap o i ctx)) := rfl

/-- **Pointwise Uniqueness of Contextual Evaluation:** any function satisfying the
    local recursion law coincides pointwise with `eval A`. -/
theorem eval_unique {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : Interpretation.{u₁, u₂, u₃, u₄} S)
    (F : (s : I) → Term S s → A.K s → A.V s)
    (recLaw : ∀ (s : I) (o : S.Op s) (child : (i : Fin (S.arity o)) → Term S (S.slot o i))
      (ctx : A.K s), F s (.node o child) ctx =
        A.combine o ctx (fun i => F _ (child i) (A.slotMap o i ctx)))
    {s : I} (t : Term S s) (ctx : A.K s) : F s t ctx = eval A t ctx := by
  induction t with
  | node o child ih =>
    rw [recLaw, eval_node]
    apply congrArg (A.combine o ctx)
    funext i
    exact ih i (A.slotMap o i ctx)

/-- **Two-Law Contextual Comparison** between rival interpretations `A` and `B` of the same
    signature `S`: separates inherited-context compatibility (`slotLaw`) from local merge
    compatibility (`resultLaw`). -/
structure Comparison {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : Interpretation.{u₁, u₂, u₃, u₄} S)
    (B : Interpretation.{u₁, u₂, u₅, u₆} S) where
  onContext : (s : I) → A.K s → B.K s
  onValue : (s : I) → A.V s → B.V s
  slotLaw : ∀ {s : I} (o : S.Op s) (i : Fin (S.arity o)) (ctx : A.K s),
    onContext (S.slot o i) (A.slotMap o i ctx) = B.slotMap o i (onContext s ctx)
  resultLaw : ∀ {s : I} (o : S.Op s) (ctx : A.K s) (vs : (i : Fin (S.arity o)) → A.V (S.slot o i)),
    onValue s (A.combine o ctx vs) =
      B.combine o (onContext s ctx) (fun i => onValue (S.slot o i) (vs i))

/-- **Compositional Transport Theorem:** any two-law comparison commutes with whole-tree
    evaluation at every sort, term, and inherited context. -/
theorem eval_transport {I : Type u₁} {S : Signature.{u₁, u₂} I}
    {A : Interpretation.{u₁, u₂, u₃, u₄} S}
    {B : Interpretation.{u₁, u₂, u₅, u₆} S}
    (h : Comparison A B) {s : I} (t : Term S s) (ctx : A.K s) :
    h.onValue s (eval A t ctx) = eval B t (h.onContext s ctx) := by
  induction t with
  | node o child ih =>
    rw [eval_node, eval_node, h.resultLaw]
    apply congrArg (B.combine o (h.onContext _ ctx))
    funext i
    exact (ih i (A.slotMap o i ctx)).trans (congrArg (eval B (child i)) (h.slotLaw o i ctx))

/-- One-hole typed occurrence (zipper context) inside a many-sorted term. -/
inductive Occurrence {I : Type u₁} (S : Signature.{u₁, u₂} I) (hole : I) :
    I → Type (max u₁ u₂) where
  | here : Occurrence S hole hole
  | slotIn {s : I} (o : S.Op s) (i : Fin (S.arity o))
      (siblings : (j : Fin (S.arity o)) → Term S (S.slot o j))
      (inner : Occurrence S hole (S.slot o i)) : Occurrence S hole s

private def replaceAt {I : Type u₁} {S : Signature.{u₁, u₂} I}
    {s : I} (o : S.Op s) (i : Fin (S.arity o))
    (siblings : (j : Fin (S.arity o)) → Term S (S.slot o j))
    (u : Term S (S.slot o i)) (j : Fin (S.arity o)) : Term S (S.slot o j) :=
  if h : i = j then h ▸ u else siblings j

def fill {I : Type u₁} {S : Signature.{u₁, u₂} I} {hole s : I}
    (frame : Occurrence S hole s) (t : Term S hole) : Term S s :=
  match frame with
  | .here => t
  | .slotIn o i siblings inner => .node o (replaceAt o i siblings (fill inner t))

/-- Follow the occurrence path downward to compute the exact inherited context at the hole. -/
def focus {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : Interpretation.{u₁, u₂, u₃, u₄} S) {hole s : I}
    (frame : Occurrence S hole s) : A.K s → A.K hole :=
  match frame with
  | .here => fun ctx => ctx
  | .slotIn o i _ inner => fun ctx => focus A inner (A.slotMap o i ctx)

/-- **Contextual Substitution Theorem:** substituting `t'` for `t` at a typed occurrence
    preserves the root evaluation whenever `t` and `t'` agree at the single inherited
    context `focus A frame ctx` actually reaching that occurrence. -/
theorem eval_substitute {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : Interpretation.{u₁, u₂, u₃, u₄} S) {hole s : I}
    (frame : Occurrence S hole s) (t t' : Term S hole) (ctx : A.K s)
    (agree : eval A t (focus A frame ctx) = eval A t' (focus A frame ctx)) :
    eval A (fill frame t) ctx = eval A (fill frame t') ctx := by
  induction frame with
  | here => exact agree
  | slotIn o i siblings inner ih =>
    simp only [fill, eval_node]
    apply congrArg (A.combine o ctx)
    funext j
    by_cases h : i = j
    · subst j
      simpa [replaceAt] using ih (A.slotMap o i ctx) agree
    · simp [replaceAt, h]

/-- **Anti-Silent-Repair Static Sort-Checker Contract:** any raw external/LLM tree
    accepted by `check` MUST erase back identically to the submitted raw tree. -/
structure SortChecker {I : Type u₁} (S : Signature.{u₁, u₂} I) (Raw : Type u₃) where
  erase : {s : I} → Term S s → Raw
  check : Raw → Option ((s : I) × Term S s)
  check_erase : ∀ {s : I} (t : Term S s), check (erase t) = some ⟨s, t⟩
  checked_source : ∀ (raw : Raw) {s : I} {t : Term S s},
    check raw = some ⟨s, t⟩ → erase t = raw

/-! ### Category-Valued Functorial Contextual Semantics (Machine-Checked over Mathlib!) -/

open CategoryTheory in
/-- A category-valued contextual interpretation: each sort carries a context category `K s`
    and a semantic value category `V s`; each downward slot map is a functor; and each
    `combine` acts functorially on both context morphisms and child-value morphism tuples. -/
structure CategoryInterpretation {I : Type u₁} (S : Signature.{u₁, u₂} I) where
  K : I → Type u₃
  [instK : ∀ s, Category.{u₄} (K s)]
  V : I → Type u₅
  [instV : ∀ s, Category.{u₆} (V s)]
  slotFunctor : {s : I} → (o : S.Op s) → (i : Fin (S.arity o)) → K s ⥤ K (S.slot o i)
  combineObj : {s : I} → (o : S.Op s) → K s → ((i : Fin (S.arity o)) → V (S.slot o i)) → V s
  combineMap : {s : I} → (o : S.Op s) → {k₁ k₂ : K s} → (f : k₁ ⟶ k₂) →
    {vs₁ vs₂ : (i : Fin (S.arity o)) → V (S.slot o i)} →
    (gs : ∀ i, vs₁ i ⟶ vs₂ i) →
    combineObj o k₁ vs₁ ⟶ combineObj o k₂ vs₂
  combine_id : ∀ {s : I} (o : S.Op s) (k : K s) (vs : (i : Fin (S.arity o)) → V (S.slot o i)),
    combineMap o (𝟙 k) (fun i => 𝟙 (vs i)) = 𝟙 (combineObj o k vs)
  combine_comp : ∀ {s : I} (o : S.Op s) {k₁ k₂ k₃ : K s} (f₁ : k₁ ⟶ k₂) (f₂ : k₂ ⟶ k₃)
    {vs₁ vs₂ vs₃ : (i : Fin (S.arity o)) → V (S.slot o i)}
    (gs₁ : ∀ i, vs₁ i ⟶ vs₂ i) (gs₂ : ∀ i, vs₂ i ⟶ vs₃ i),
    combineMap o (f₁ ≫ f₂) (fun i => gs₁ i ≫ gs₂ i) =
      combineMap o f₁ gs₁ ≫ combineMap o f₂ gs₂

attribute [instance] CategoryInterpretation.instK CategoryInterpretation.instV

open CategoryTheory in
def CategoryInterpretation.evalObj {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : CategoryInterpretation.{u₁, u₂, u₃, u₄, u₅, u₆} S)
    {s : I} (t : Term S s) (k : A.K s) : A.V s :=
  match t with
  | .node o child =>
      A.combineObj o k (fun i => A.evalObj (child i) ((A.slotFunctor o i).obj k))
termination_by structural t

open CategoryTheory in
def CategoryInterpretation.evalMap {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : CategoryInterpretation.{u₁, u₂, u₃, u₄, u₅, u₆} S)
    {s : I} (t : Term S s) {k₁ k₂ : A.K s} (f : k₁ ⟶ k₂) :
    A.evalObj t k₁ ⟶ A.evalObj t k₂ :=
  match t with
  | .node o child =>
      A.combineMap o f (fun i => A.evalMap (child i) ((A.slotFunctor o i).map f))
termination_by structural t

open CategoryTheory in
theorem CategoryInterpretation.evalMap_id {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : CategoryInterpretation.{u₁, u₂, u₃, u₄, u₅, u₆} S)
    {s : I} (t : Term S s) (k : A.K s) :
    A.evalMap t (𝟙 k) = 𝟙 (A.evalObj t k) := by
  induction t with
  | node o child ih =>
    change A.combineMap o (𝟙 k) (fun i => A.evalMap (child i) ((A.slotFunctor o i).map (𝟙 k))) = _
    have hChild : (fun i => A.evalMap (child i) ((A.slotFunctor o i).map (𝟙 k))) =
        (fun i => 𝟙 (A.evalObj (child i) ((A.slotFunctor o i).obj k))) := by
      funext i
      rw [(A.slotFunctor o i).map_id, ih i]
    rw [hChild]
    exact A.combine_id o k _

open CategoryTheory in
theorem CategoryInterpretation.evalMap_comp {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : CategoryInterpretation.{u₁, u₂, u₃, u₄, u₅, u₆} S)
    {s : I} (t : Term S s) {k₁ k₂ k₃ : A.K s} (f₁ : k₁ ⟶ k₂) (f₂ : k₂ ⟶ k₃) :
    A.evalMap t (f₁ ≫ f₂) = A.evalMap t f₁ ≫ A.evalMap t f₂ := by
  induction t with
  | node o child ih =>
    change A.combineMap o (f₁ ≫ f₂) (fun i => A.evalMap (child i) ((A.slotFunctor o i).map (f₁ ≫ f₂))) = _
    have hChild : (fun i => A.evalMap (child i) ((A.slotFunctor o i).map (f₁ ≫ f₂))) =
        (fun i => A.evalMap (child i) ((A.slotFunctor o i).map f₁) ≫
                  A.evalMap (child i) ((A.slotFunctor o i).map f₂)) := by
      funext i
      rw [(A.slotFunctor o i).map_comp, ih i]
    rw [hChild]
    exact A.combine_comp o f₁ f₂ _ _

open CategoryTheory in
/-- **Machine-Checked Functoriality of Contextual Evaluation:** every fixed well-sorted
    term `t : Term S s` induces a genuine Mathlib functor `A.K s ⥤ A.V s`. -/
def CategoryInterpretation.evalFunctor {I : Type u₁} {S : Signature.{u₁, u₂} I}
    (A : CategoryInterpretation.{u₁, u₂, u₃, u₄, u₅, u₆} S)
    {s : I} (t : Term S s) : A.K s ⥤ A.V s where
  obj := A.evalObj t
  map := A.evalMap t
  map_id := A.evalMap_id t
  map_comp := A.evalMap_comp t

end Sorted

/-! ## Part C. Trace-to-Authorized-Action Gate & Unresolved-Reason Preservation Theorem -/

namespace AuthorizedGate

/-- Separation between trace recommendations and authorized revision transitions. -/
structure Docket (Ctx : Type u₁) where
  context : Ctx
  revision : Nat
  queued : Bool
  deriving DecidableEq, Repr

inductive ActorRole : Type where
  | reviewer : ActorRole
  | observer : ActorRole
  deriving DecidableEq, Repr

structure ApprovalEvent where
  role : ActorRole
  revision : Nat
  deriving DecidableEq, Repr

inductive GateDisposition : Type where
  | wrongRole : GateDisposition
  | staleRevision : GateDisposition
  | alreadyPermitted : GateDisposition
  | noQueuedRequest : GateDisposition
  | granted : GateDisposition
  deriving DecidableEq, Repr

/-- Queueing a review request from a trace predicate never mutates `context` or `revision`. -/
def schedule {Ctx : Type u₁} (needsReview : Ctx → Bool) (d : Docket Ctx) : Docket Ctx :=
  if needsReview d.context then { d with queued := true } else d

/-- Scheduling twice is identically equal to scheduling once. -/
theorem schedule_idempotent {Ctx : Type u₁} (needsReview : Ctx → Bool) (d : Docket Ctx) :
    schedule needsReview (schedule needsReview d) = schedule needsReview d := by
  unfold schedule
  cases h : needsReview d.context <;> simp [h]

/-- Pure authorized context transition gate: enforces role, revision match, not-yet-permitted,
    and queued request before mutating context and incrementing revision. -/
def authorize {Ctx : Type u₁}
    (isPermitted : Ctx → Bool) (grantContext : Ctx → Ctx)
    (d : Docket Ctx) (ev : ApprovalEvent) : Docket Ctx × GateDisposition :=
  if ev.role ≠ .reviewer then (d, .wrongRole)
  else if ev.revision ≠ d.revision then (d, .staleRevision)
  else if isPermitted d.context then (d, .alreadyPermitted)
  else if !d.queued then (d, .noQueuedRequest)
  else ({ context := grantContext d.context, revision := d.revision + 1, queued := false }, .granted)

/-- **Gate Safety Theorem:** any state change by `authorize` requires a reviewer event
    targeting the exact current revision on a queued, not-yet-permitted docket. -/
theorem changed_requires_gate {Ctx : Type u₁}
    (isPermitted : Ctx → Bool) (grantContext : Ctx → Ctx)
    (d : Docket Ctx) (ev : ApprovalEvent)
    (hChanged : (authorize isPermitted grantContext d ev).1 ≠ d) :
    ev.role = .reviewer ∧ ev.revision = d.revision ∧
      isPermitted d.context = false ∧ d.queued = true := by
  by_cases hr : ev.role = .reviewer
  · by_cases hv : ev.revision = d.revision
    · cases hp : isPermitted d.context <;> cases hq : d.queued <;>
        simp_all [authorize]
    · simp [authorize, hr, hv] at hChanged
  · simp [authorize, hr] at hChanged

/-- **Anti-Replay Theorem:** replaying an approval event immediately after it succeeds
    always returns `staleRevision` and leaves the docket unchanged. -/
theorem replay_stale {Ctx : Type u₁}
    (isPermitted : Ctx → Bool) (grantContext : Ctx → Ctx)
    (d : Docket Ctx) (ev : ApprovalEvent)
    (hGrant : (authorize isPermitted grantContext d ev).2 = .granted) :
    (authorize isPermitted grantContext (authorize isPermitted grantContext d ev).1 ev).2 = .staleRevision ∧
    (authorize isPermitted grantContext (authorize isPermitted grantContext d ev).1 ev).1 =
      (authorize isPermitted grantContext d ev).1 := by
  by_cases hr : ev.role = .reviewer
  · by_cases hv : ev.revision = d.revision
    · cases hp : isPermitted d.context <;> cases hq : d.queued <;>
        simp_all [authorize]
    · simp [authorize, hr, hv] at hGrant
  · simp [authorize, hr] at hGrant

/-- **Unresolved-Reason Preservation Theorem:** if two dockets `d₁, d₂` both yield an erased
    root answer `none`, yet a fixed continuation `advance` resolves `d₁` to `some v` while
    leaving `d₂` unresolved (`none`), then NO update function `Option α → Option α` can
    predict post-continuation outcomes from erased root answers alone! -/
theorem unresolved_erasure_refutes_update {D : Type u₁} {α : Type u₂}
    (rootAnswer : D → Option α) (advance : D → D)
    (d₁ d₂ : D) (v : α)
    (h1 : rootAnswer d₁ = none) (h2 : rootAnswer d₂ = none)
    (h1' : rootAnswer (advance d₁) = some v) (h2' : rootAnswer (advance d₂) = none) :
    ¬ ∃ u : Option α → Option α, ∀ d, u (rootAnswer d) = rootAnswer (advance d) := by
  rintro ⟨u, hu⟩
  have e1 : u none = some v := (congrArg u h1.symm).trans ((hu d₁).trans h1')
  have e2 : u none = none := (congrArg u h2.symm).trans ((hu d₂).trans h2')
  have hImp : some v = none := e1.symm.trans e2
  cases hImp

end AuthorizedGate

/-! ## Part D. Reasoning Trajectories & Epistemic Procedural Separation -/

namespace Trajectory

inductive Phase : Type where
  | leafConsult : Phase
  | mergeEval : Phase
  deriving DecidableEq, Repr

/-- One step of a recorded reasoning trajectory carrying its epistemic/participatory footprint. -/
structure Step where
  phase : Phase
  nodeId : String
  sourcesConsulted : List String
  sourcesBlocked : List String
  deriving DecidableEq, Repr

abbrev ReasoningTrajectory := List Step

mutual
/-- Evaluate a syntax tree while recording the ordered reasoning trajectory (consulted vs blocked sources). -/
def evalTreeWithTrajectory {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (leafFootprint : Ctx → Atom → List String × List String)
    (ctx : Ctx) : SyntaxTree Op Atom → Sem × ReasoningTrajectory
  | .leaf nid a =>
      let fp := leafFootprint ctx a
      (alg.evalAtom ctx a, [{ phase := .leafConsult, nodeId := nid, sourcesConsulted := fp.1, sourcesBlocked := fp.2 }])
  | .node nid op children =>
      let res := evalForestWithTrajectory alg leafFootprint ctx op 0 children
      let merged := alg.merge ctx op res.1
      (merged, res.2 ++ [{ phase := .mergeEval, nodeId := nid, sourcesConsulted := [], sourcesBlocked := [] }])

def evalForestWithTrajectory {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (leafFootprint : Ctx → Atom → List String × List String)
    (ctx : Ctx) (op : Op) (idx : Nat) : SyntaxForest Op Atom → List Sem × ReasoningTrajectory
  | .nil => ([], [])
  | .cons t ts =>
      let r1 := evalTreeWithTrajectory alg leafFootprint (alg.pushCtx ctx op idx) t
      let r2 := evalForestWithTrajectory alg leafFootprint ctx op (idx + 1) ts
      (r1.1 :: r2.1, r1.2 ++ r2.2)
end

mutual
/-- **Trajectory Recording Purity:** recording the full reasoning trajectory never alters
    the underlying denotational semantic value. -/
theorem evalTreeWithTrajectory_fst_eq_evalTree
    {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (leafFootprint : Ctx → Atom → List String × List String)
    (ctx : Ctx) :
    ∀ (t : SyntaxTree Op Atom), (evalTreeWithTrajectory alg leafFootprint ctx t).1 = evalTree alg ctx t
  | .leaf _ _ => by simp [evalTreeWithTrajectory, evalTree]
  | .node _ op children => by
      simp only [evalTreeWithTrajectory, evalTree]
      rw [evalForestWithTrajectory_fst_eq_evalForest alg leafFootprint ctx op 0 children]

theorem evalForestWithTrajectory_fst_eq_evalForest
    {Op : Type u₁} {Atom : Type u₂} {Ctx : Type u₃} {Sem : Type u₄}
    (alg : ContextualAlgebra Op Atom Ctx Sem)
    (leafFootprint : Ctx → Atom → List String × List String)
    (ctx : Ctx) (op : Op) (idx : Nat) :
    ∀ (ts : SyntaxForest Op Atom), (evalForestWithTrajectory alg leafFootprint ctx op idx ts).1 = evalForest alg ctx op idx ts
  | .nil => by simp [evalForestWithTrajectory, evalForest]
  | .cons t ts => by
      simp only [evalForestWithTrajectory, evalForest]
      rw [evalTreeWithTrajectory_fst_eq_evalTree alg leafFootprint (alg.pushCtx ctx op idx) t,
          evalForestWithTrajectory_fst_eq_evalForest alg leafFootprint ctx op (idx + 1) ts]
end

/-- **Epistemic Procedural Separation Theorem:** two syntax trees over the exact same
    commutative semantic algebra and context can produce the **identical terminal semantic value**
    while generating **provably distinct reasoning trajectories** (differing in which voice is
    consulted first or excluded), proving formally that epistemic procedural justice is strictly
    finer than terminal disposition equivalence. -/
theorem same_value_distinct_trajectory_possible :
    let alg : ContextualAlgebra Unit String Unit Bool := {
      pushCtx := fun _ _ _ => ()
      evalAtom := fun _ _ => true
      merge := fun _ _ xs => xs.foldl (· || ·) false
    }
    let fp : Unit → String → List String × List String := fun _ s => ([s], [])
    let t₁ : SyntaxTree Unit String :=
      .node "m" () (.cons (.leaf "l1" "voice_A") (.cons (.leaf "l2" "voice_B") .nil))
    let t₂ : SyntaxTree Unit String :=
      .node "m" () (.cons (.leaf "l2" "voice_B") (.cons (.leaf "l1" "voice_A") .nil))
    (evalTreeWithTrajectory alg fp () t₁).1 = (evalTreeWithTrajectory alg fp () t₂).1 ∧
    (evalTreeWithTrajectory alg fp () t₁).2 ≠ (evalTreeWithTrajectory alg fp () t₂).2 := by
  simp [evalTreeWithTrajectory, evalForestWithTrajectory]

end Trajectory

end Noetarium.Semantics

import Noetarium.Kernel.Verdict

/-!
# Noetarium.Semantics.MetaTree

Formal algebraic foundation of the **Contextual Syntax-Tree Semantic Meta-Framework**
(`hermeneia::meta` in Lean 4).

Models syntax-directed contextual semantics over ANY well-formed semantic space
(non-metric or metric alike):
  - Multi-branching syntax trees (`SyntaxTree Op Atom` / `SyntaxForest Op Atom`)
  - Top-down inherited context propagation `pushCtx : Ctx → Op → Nat → Ctx`
  - Bottom-up semantic merge `merge : Ctx → Op → List Sem → Sem`
  - Merge-triggered check events, actions, and structured reports (`MergeCheckHook`)

Machine-checked soundness theorems:
  1. `evalTree_node` — compositional initial-algebra evaluation law
  2. `evalTree_natural` — transforming context commutes with evaluating the entire tree
  3. `evalTreeWithChecks_fst_eq_evalTree` — check hooks never distort pure semantic values
  4. `sound_hook_implies_trace_clean` — local merge checks inductively guarantee global soundness
  5. `failure_localizes_to_event` — any global verification failure localises to an explicit failing merge node!
-/

universe u₁ u₂ u₃ u₄ u₅ u₆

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

end Noetarium.Semantics

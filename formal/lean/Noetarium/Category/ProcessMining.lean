import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Analysis.SpecialFunctions.Log.Basic
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Fintype.Prod
import Mathlib.Data.Fintype.Sets
import Mathlib.Logic.Relation
import Mathlib.Order.Interval.Finset.Basic
import Mathlib.Tactic

/-!
# Noetarium.Category.ProcessMining

Faithful (`F2`) order-theoretic, graph-rewriting, operational-semantics, search-volume,
and incidence-coalgebra formalization of Automated Discovery of Reusable Proof,
Verification, and Evaluation Processes From Success and Failure Traces (P15; ADR 0240):

1. **Order-Convex & Jointly Acyclic DAG Contractions:**
   Formalizes finite DAGs via strict topological rank maps `rank : V -> Nat`
   (`adj u v -> rank u < rank v`), defines order-convexity of a subset `S`,
   proves that contracting an order-convex subset `S` into a single macro node preserves
   strict acyclicity (`convex_contraction_preserves_acyclic`) and characterizes acyclicity
   of single-block contractions identically by order-convexity
   (`convex_iff_contraction_acyclic`), constructs the explicit 3-node chain `0 -> 1 -> 2`
   showing that contracting the non-convex subset `{0, 2}` creates a directed cycle
   `S -> 1 -> S` (`nonconvex_contraction_creates_cycle`), constructs the 4-node obstruction
   where two disjoint individually convex subsets create a cycle under simultaneous
   contraction (`joint_contraction_of_convex_sets_creates_cycle`), and proves strict
   acyclicity of jointly ranked quotients (`quotient_ranked_isAcyclic`).
2. **Failure, Residual & Provenance Wire Preservation (`D_U`):**
   Formalizes typed workflow blocks carrying explicit `(out_ok, out_fail, out_residual)`
   and provenance wires; proves that wire-preserving guarded macro contraction commutes
   with arbitrary downstream contexts on both success and failure outcomes
   (`wire_preserving_contraction_sound`) and composes soundly across failure-routing
   sequential stages (`wire_preserving_seq_commutes`); constructs an explicit guarded
   verification workflow proving that successes-only macro equivalence drops failure
   branches and loses soundness on faulted traces (`success_only_drops_failure_soundness`);
   and proves the general identification obstruction on unobserved inputs
   (`identification_obstruction_on_unobserved_input`).
3. **Exact `Prop 26` Length-vs.-Branching Compression Threshold (`(V + m)^{n'} < V^n`):**
   Over vocabulary size `V >= 2`, `m >= 1` learned macros, original proof length `n >= 1`,
   and compressed length `n'`, proves exact search-space volume reduction iff
   `n' / n < ln V / ln(V + m)` (`prop26_search_volume_threshold`) and equivalently iff
   `n' ln(V + m) - n ln V < 0` (`prop26_log_volume_iff`); proves that adding unused
   macros with `n' = n` strictly inflates search space (`macro_bloat_inflates_search`)
   and is strictly monotone in `m` (`macro_bloat_strict_mono`); and proves exact
   numerical witnesses of both a compression win (`prop26_compression_win_witness`)
   and macro-bloat reversal (`prop26_macro_bloat_reversal_witness`).
4. **Schmitt (1994) Incidence-Coalgebra Coassociativity & Counit Laws:**
   Over arbitrary finite posets `P` and commutative semirings `R`, defines interval
   comultiplication `Delta([x, z]) = sum_{x <= y <= z} ([x, y], [y, z])` and proves
   exact coassociativity `((Delta (x) id) o Delta) = ((id (x) Delta) o Delta)`
   (`incidence_coalgebra_coassoc`) together with exact left and right counit laws
   (`incidence_coalgebra_counit`).
-/

open scoped BigOperators

namespace Noetarium.Category.ProcessMining

/-! ## 1. Order-Convex & Jointly Acyclic DAG Contractions -/

section DAGContraction

/-- A directed graph certified acyclic by a strict topological rank map `rank : V -> Nat`. -/
structure RankedDAG (V : Type) where
  adj : V → V → Prop
  rank : V → Nat
  rank_strict : ∀ u v, adj u v → rank u < rank v

/-- Reflexive-transitive reachability along directed edges. -/
abbrev Reach {V : Type} (adj : V → V → Prop) : V → V → Prop :=
  Relation.ReflTransGen adj

/-- Strict (nonempty-path) reachability along directed edges. -/
abbrev PosReach {V : Type} (adj : V → V → Prop) : V → V → Prop :=
  Relation.TransGen adj

/-- Strict acyclicity: no vertex has a nonempty directed path back to itself. -/
def IsAcyclic {V : Type} (adj : V → V → Prop) : Prop :=
  ∀ v : V, ¬ PosReach adj v v

/-- Every nonempty directed path in a `RankedDAG` strictly increases topological rank. -/
theorem posReach_rank_lt {V : Type} (G : RankedDAG V) {u v : V}
    (h : PosReach G.adj u v) : G.rank u < G.rank v := by
  induction h with
  | single hEdge => exact G.rank_strict _ _ hEdge
  | tail _ hEdge ih => exact Nat.lt_trans ih (G.rank_strict _ _ hEdge)

/-- Every `RankedDAG` is strictly acyclic. -/
theorem rankedDAG_isAcyclic {V : Type} (G : RankedDAG V) : IsAcyclic G.adj := by
  intro v hCycle
  exact Nat.lt_irrefl (G.rank v) (posReach_rank_lt G hCycle)

/-- Order-convexity of a vertex subset `S` in a `RankedDAG`: every vertex on a directed
    path between two members of `S` also belongs to `S`. -/
def IsOrderConvex {V : Type} (G : RankedDAG V) (S : V → Prop) : Prop :=
  ∀ u v w : V, S u → S w → Reach G.adj u v → Reach G.adj v w → S v

/-- Vertex set after contracting subset `S` into a single macro node `none`, while
    preserving every external vertex `v` (`¬ S v`) as `some ⟨v, hv⟩`. -/
abbrev ContractV (V : Type) (S : V → Prop) := Option { v : V // ¬ S v }

/-- Directed edges of the single-subset contraction of `G` along `S`, deleting internal
    edges inside `S` and routing crossing edges through the contracted macro node `none`. -/
def contractAdj {V : Type} (G : RankedDAG V) (S : V → Prop) :
    ContractV V S → ContractV V S → Prop
  | some u, some v => G.adj u.1 v.1
  | some u, none   => ∃ s : V, S s ∧ G.adj u.1 s
  | none,   some v => ∃ s : V, S s ∧ G.adj s v.1
  | none,   none   => False

private lemma contract_some_to_none_posReach {V : Type} (G : RankedDAG V) (S : V → Prop)
    {x y : ContractV V S} (h : PosReach (contractAdj G S) x y) :
    ∀ (u : { v : V // ¬ S v }), x = some u → y = none →
      ∃ s : V, S s ∧ PosReach G.adj u.1 s := by
  refine Relation.TransGen.head_induction_on h ?_ ?_
  · intro r hE u hr hy
    subst hr; subst hy
    rcases hE with ⟨s, hs, hAdj⟩
    exact ⟨s, hs, Relation.TransGen.single hAdj⟩
  · intro r z hRZ _ ih u hr hy
    subst hr
    cases z with
    | none =>
      rcases hRZ with ⟨s, hs, hAdj⟩
      exact ⟨s, hs, Relation.TransGen.single hAdj⟩
    | some z' =>
      rcases ih z' rfl hy with ⟨s, hs, hReach⟩
      exact ⟨s, hs, Relation.TransGen.head hRZ hReach⟩

private lemma contract_no_none_cycle {V : Type} (G : RankedDAG V) (S : V → Prop)
    (hConv : IsOrderConvex G S) : ¬ PosReach (contractAdj G S) none none := by
  intro hCycle
  have hAux : ∀ {x y : ContractV V S}, PosReach (contractAdj G S) x y →
      x = none → y = none → False := by
    intro x y hXY
    refine Relation.TransGen.head_induction_on hXY ?_ ?_
    · intro r hStep hx hy
      subst hx; subst hy
      exact hStep
    · intro r z hStep hTail _ hx hy
      subst hx; subst hy
      cases z with
      | none => exact hStep
      | some v =>
        rcases hStep with ⟨s₁, hs₁, hAdj₁⟩
        rcases contract_some_to_none_posReach G S hTail v rfl rfl with ⟨s₂, hs₂, hReach₂⟩
        have hSv : S v.1 :=
          hConv s₁ v.1 s₂ hs₁ hs₂
            (Relation.ReflTransGen.single hAdj₁)
            (Relation.TransGen.to_reflTransGen hReach₂)
        exact v.2 hSv
  exact hAux hCycle rfl rfl

private lemma contract_some_to_some_split {V : Type} (G : RankedDAG V) (S : V → Prop)
    {x y : ContractV V S} (h : PosReach (contractAdj G S) x y) :
    ∀ (u v : { w : V // ¬ S w }), x = some u → y = some v →
      PosReach G.adj u.1 v.1 ∨
        (PosReach (contractAdj G S) (some u) none ∧ PosReach (contractAdj G S) none (some v)) := by
  refine Relation.TransGen.head_induction_on h ?_ ?_
  · intro r hE u v hr hy
    subst hr; subst hy
    exact Or.inl (Relation.TransGen.single hE)
  · intro r z hRZ hTail ih u v hr hy
    subst hr; subst hy
    cases z with
    | none =>
      exact Or.inr ⟨Relation.TransGen.single hRZ, hTail⟩
    | some z' =>
      rcases ih z' v rfl rfl with hWalk | ⟨hToNone, hFromNone⟩
      · exact Or.inl (Relation.TransGen.head hRZ hWalk)
      · exact Or.inr ⟨Relation.TransGen.head hRZ hToNone, hFromNone⟩

/-- **Order-Convex Contraction Soundness:** contracting any order-convex subset `S`
    of a `RankedDAG` into a single macro node preserves strict acyclicity. -/
theorem convex_contraction_preserves_acyclic {V : Type} (G : RankedDAG V) (S : V → Prop)
    (hConv : IsOrderConvex G S) : IsAcyclic (contractAdj G S) := by
  intro x hCycle
  cases x with
  | none =>
    exact contract_no_none_cycle G S hConv hCycle
  | some u =>
    rcases contract_some_to_some_split G S hCycle u u rfl rfl with hOrig | ⟨h1, h2⟩
    · exact rankedDAG_isAcyclic G u.1 hOrig
    · exact contract_no_none_cycle G S hConv (Relation.TransGen.trans h2 h1)

private noncomputable def contractProj {V : Type} (S : V → Prop) (v : V) : ContractV V S :=
  letI := Classical.decPred S
  if hv : S v then none else some ⟨v, hv⟩

private lemma contractProj_eq_none {V : Type} (S : V → Prop) {v : V} (hv : S v) :
    contractProj S v = none := by
  unfold contractProj
  simp [hv]

private lemma contractProj_eq_some {V : Type} (S : V → Prop) {v : V} (hv : ¬ S v) :
    contractProj S v = some ⟨v, hv⟩ := by
  unfold contractProj
  simp [hv]

private lemma reach_map_contractProj {V : Type} (G : RankedDAG V) (S : V → Prop)
    {u v : V} (h : Reach G.adj u v) :
    Reach (contractAdj G S) (contractProj S u) (contractProj S v) := by
  induction h with
  | refl => exact Relation.ReflTransGen.refl
  | @tail b c _ hBC ih =>
    refine Relation.ReflTransGen.trans ih ?_
    by_cases hb : S b <;> by_cases hc : S c
    · rw [contractProj_eq_none S hb, contractProj_eq_none S hc]
    · rw [contractProj_eq_none S hb, contractProj_eq_some S hc]
      exact Relation.ReflTransGen.single ⟨b, hb, hBC⟩
    · rw [contractProj_eq_some S hb, contractProj_eq_none S hc]
      exact Relation.ReflTransGen.single ⟨c, hc, hBC⟩
    · rw [contractProj_eq_some S hb, contractProj_eq_some S hc]
      exact Relation.ReflTransGen.single hBC

private lemma reflTransGen_to_transGen_of_ne {α : Type} {r : α → α → Prop} {a b : α}
    (h : Relation.ReflTransGen r a b) (hne : a ≠ b) : Relation.TransGen r a b := by
  cases Relation.reflTransGen_iff_eq_or_transGen.mp h with
  | inl heq => exact False.elim (hne heq.symm)
  | inr hpos => exact hpos

/-- **Converse Characterization:** if contracting subset `S` yields an acyclic quotient,
    then `S` is necessarily order-convex in `G`. -/
theorem acyclic_contraction_implies_convex {V : Type} (G : RankedDAG V) (S : V → Prop)
    (hAcyc : IsAcyclic (contractAdj G S)) : IsOrderConvex G S := by
  intro u v w hu hw hUV hVW
  by_contra hv
  have h1 : Reach (contractAdj G S) none (some ⟨v, hv⟩) := by
    have h := reach_map_contractProj G S hUV
    rwa [contractProj_eq_none S hu, contractProj_eq_some S hv] at h
  have h2 : Reach (contractAdj G S) (some ⟨v, hv⟩) none := by
    have h := reach_map_contractProj G S hVW
    rwa [contractProj_eq_some S hv, contractProj_eq_none S hw] at h
  have hPos1 : PosReach (contractAdj G S) none (some ⟨v, hv⟩) :=
    reflTransGen_to_transGen_of_ne h1 (by simp)
  have hPos2 : PosReach (contractAdj G S) (some ⟨v, hv⟩) none :=
    reflTransGen_to_transGen_of_ne h2 (by simp)
  exact hAcyc none (Relation.TransGen.trans hPos1 hPos2)

/-- **Exact Order-Convexity Equivalence:** contracting a single subset `S` of a `RankedDAG`
    preserves strict acyclicity if and only if `S` is order-convex. -/
theorem convex_iff_contraction_acyclic {V : Type} (G : RankedDAG V) (S : V → Prop) :
    IsOrderConvex G S ↔ IsAcyclic (contractAdj G S) :=
  ⟨convex_contraction_preserves_acyclic G S, acyclic_contraction_implies_convex G S⟩

/-- Explicit 3-node chain DAG `0 -> 1 -> 2`. -/
def chain3DAG : RankedDAG (Fin 3) where
  adj u v := (u = 0 ∧ v = 1) ∨ (u = 1 ∧ v = 2)
  rank u := u.val
  rank_strict u v h := by
    rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;> decide

/-- Non-convex subset `{0, 2}` of `chain3DAG` omitting the intermediate node `1`. -/
def chain3NonConvex : Fin 3 → Prop := fun i => i = 0 ∨ i = 2

/-- **Non-Convex Contraction Cycle Counterexample:** in the 3-node chain `0 -> 1 -> 2`,
    `S = {0, 2}` is non-convex and contracting `S` creates the directed 2-cycle `S -> 1 -> S`. -/
theorem nonconvex_contraction_creates_cycle :
    ¬ IsOrderConvex chain3DAG chain3NonConvex ∧
    ¬ IsAcyclic (contractAdj chain3DAG chain3NonConvex) := by
  have h1NotS : ¬ chain3NonConvex (1 : Fin 3) := by
    unfold chain3NonConvex
    decide
  let v1 : { v : Fin 3 // ¬ chain3NonConvex v } := ⟨1, h1NotS⟩
  have hOut : contractAdj chain3DAG chain3NonConvex none (some v1) :=
    ⟨0, Or.inl rfl, Or.inl ⟨rfl, rfl⟩⟩
  have hIn : contractAdj chain3DAG chain3NonConvex (some v1) none :=
    ⟨2, Or.inr rfl, Or.inr ⟨rfl, rfl⟩⟩
  have hCycle : PosReach (contractAdj chain3DAG chain3NonConvex) none none :=
    Relation.TransGen.trans (Relation.TransGen.single hOut) (Relation.TransGen.single hIn)
  have hNotAcyc : ¬ IsAcyclic (contractAdj chain3DAG chain3NonConvex) :=
    fun hAcyc => hAcyc none hCycle
  have hNotConv : ¬ IsOrderConvex chain3DAG chain3NonConvex :=
    fun hConv => hNotAcyc (convex_contraction_preserves_acyclic chain3DAG chain3NonConvex hConv)
  exact ⟨hNotConv, hNotAcyc⟩

/-- General partition quotient adjacency induced by a block assignment `pi : V -> Q`,
    deleting intra-block edges and preserving inter-block dependencies. -/
def quotientAdj {V Q : Type} (adj : V → V → Prop) (pi : V → Q) : Q → Q → Prop :=
  fun p q => p ≠ q ∧ ∃ u v : V, pi u = p ∧ pi v = q ∧ adj u v

/-- Explicit 4-node DAG with two disjoint edges `0 -> 1` and `2 -> 3`. -/
def joint4DAG : RankedDAG (Fin 4) where
  adj u v := (u = 0 ∧ v = 1) ∨ (u = 2 ∧ v = 3)
  rank u := if u = 0 ∨ u = 2 then 0 else 1
  rank_strict u v h := by
    rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;> decide

/-- First individually convex block `X = {0, 3}` in `joint4DAG`. -/
def joint4BlockX : Fin 4 → Prop := fun i => i = 0 ∨ i = 3

/-- Second individually convex block `Y = {1, 2}` in `joint4DAG`. -/
def joint4BlockY : Fin 4 → Prop := fun i => i = 1 ∨ i = 2

/-- Simultaneous quotient map collapsing `X = {0, 3} |-> false` and `Y = {1, 2} |-> true`. -/
def joint4QuotMap : Fin 4 → Bool := fun i => i = 1 || i = 2

private lemma joint4_reach_cases {u v : Fin 4} (h : Reach joint4DAG.adj u v) :
    u = v ∨ (u = 0 ∧ v = 1) ∨ (u = 2 ∧ v = 3) := by
  induction h with
  | refl => exact Or.inl rfl
  | @tail b c _ hBC ih =>
    rcases ih with rfl | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩
    · rcases hBC with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩
      · exact Or.inr (Or.inl ⟨rfl, rfl⟩)
      · exact Or.inr (Or.inr ⟨rfl, rfl⟩)
    · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ <;> simp at h
    · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ <;> simp at h

/-- **Jointly Cyclic Contraction Obstruction:** in `joint4DAG` (`0 -> 1`, `2 -> 3`),
    both `X = {0, 3}` and `Y = {1, 2}` are individually order-convex, yet simultaneously
    contracting `{X, Y}` produces the directed 2-cycle `X -> Y -> X`. -/
theorem joint_contraction_of_convex_sets_creates_cycle :
    IsOrderConvex joint4DAG joint4BlockX ∧
    IsOrderConvex joint4DAG joint4BlockY ∧
    ¬ IsAcyclic (quotientAdj joint4DAG.adj joint4QuotMap) := by
  have hConvX : IsOrderConvex joint4DAG joint4BlockX := by
    intro u v w hu hw hUV hVW
    rcases joint4_reach_cases hUV with rfl | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩
    · exact hu
    · rcases joint4_reach_cases hVW with rfl | ⟨h10, _⟩ | ⟨h12, _⟩
      · exfalso; rcases hw with h | h <;> simp at h
      · simp at h10
      · simp at h12
    · exact Or.inr rfl
  have hConvY : IsOrderConvex joint4DAG joint4BlockY := by
    intro u v w hu hw hUV hVW
    rcases joint4_reach_cases hUV with rfl | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩
    · exact hu
    · exact Or.inl rfl
    · rcases joint4_reach_cases hVW with rfl | ⟨h30, _⟩ | ⟨h32, _⟩
      · exfalso; rcases hw with h | h <;> simp at h
      · simp at h30
      · simp at h32
  have hXY : quotientAdj joint4DAG.adj joint4QuotMap false true :=
    ⟨by decide, 0, 1, by decide, by decide, Or.inl ⟨rfl, rfl⟩⟩
  have hYX : quotientAdj joint4DAG.adj joint4QuotMap true false :=
    ⟨by decide, 2, 3, by decide, by decide, Or.inr ⟨rfl, rfl⟩⟩
  have hCycle : PosReach (quotientAdj joint4DAG.adj joint4QuotMap) false false :=
    Relation.TransGen.trans (Relation.TransGen.single hXY) (Relation.TransGen.single hYX)
  exact ⟨hConvX, hConvY, fun hAcyc => hAcyc false hCycle⟩

/-- **Jointly Acyclic Quotient Certificate:** any multi-block contraction partition `pi : V -> Q`
    admitting a strict topological rank on quotient blocks yields a strictly acyclic quotient DAG. -/
theorem quotient_ranked_isAcyclic {V Q : Type} (adj : V → V → Prop) (pi : V → Q)
    (qRank : Q → Nat)
    (hStrict : ∀ u v : V, adj u v → pi u ≠ pi v → qRank (pi u) < qRank (pi v)) :
    IsAcyclic (quotientAdj adj pi) := by
  let QDAG : RankedDAG Q :=
    { adj := quotientAdj adj pi
      rank := qRank
      rank_strict := by
        intro p q ⟨hne, u, v, hpu, hqv, hAdj⟩
        subst hpu; subst hqv
        exact hStrict u v hAdj hne }
  exact rankedDAG_isAcyclic QDAG

end DAGContraction

/-! ## 2. Failure, Residual & Provenance Wire Preservation (`D_U`) -/

section FailureWirePreservation

/-- Binary observable outcome tag distinguishing verified success from typed failure. -/
inductive OutcomeTag where
  | ok
  | fail
  deriving DecidableEq, Repr

/-- Complete typed interface wire bundle `D_U` exposing `(out_ok, out_fail, out_residual)`
    alongside observable outcome status and provenance records. -/
structure WireOutput (Val Err Res Prov : Type) where
  tag : OutcomeTag
  out_ok : Option Val
  out_fail : Option Err
  out_residual : List Res
  provenance : List Prov
  deriving DecidableEq, Repr

/-- A guarded reusable macro carrying a precondition guard, a contracted body, and a
    fallback path when the guard is unsatisfied. -/
structure GuardedMacro (In Val Err Res Prov : Type) where
  guard : In → Prop
  fast : In → WireOutput Val Err Res Prov
  fallback : In → WireOutput Val Err Res Prov

/-- Total execution semantics of a guarded macro. -/
noncomputable def GuardedMacro.eval {In Val Err Res Prov : Type}
    (M : GuardedMacro In Val Err Res Prov) (x : In) : WireOutput Val Err Res Prov :=
  letI := Classical.dec (M.guard x)
  if M.guard x then M.fast x else M.fallback x

/-- Complete wire-preserving contract `D_M = D_U` on guarded inputs with sound fallback. -/
def WirePreservingOnGuard {In Val Err Res Prov : Type}
    (U : In → WireOutput Val Err Res Prov) (M : GuardedMacro In Val Err Res Prov) : Prop :=
  ∀ x : In, (M.guard x → M.fast x = U x) ∧ (¬ M.guard x → M.fallback x = U x)

private lemma guardedMacro_eval_eq {In Val Err Res Prov : Type}
    (U : In → WireOutput Val Err Res Prov) (M : GuardedMacro In Val Err Res Prov)
    (hWP : WirePreservingOnGuard U M) (x : In) : M.eval x = U x := by
  unfold GuardedMacro.eval
  by_cases hg : M.guard x
  · simp [hg, (hWP x).1 hg]
  · simp [hg, (hWP x).2 hg]

/-- **Wire-Preserving Contraction Soundness (`D_U` Substitution):**
    replacing a workflow block `U` with a wire-preserving guarded macro `M` commutes with
    arbitrary upstream preprocessing `pre` and downstream continuation `post` on BOTH
    success and failure traces, preserving `(out_ok, out_fail, out_residual, provenance)`. -/
theorem wire_preserving_contraction_sound {Env In Val Err Res Prov Out : Type}
    (U : In → WireOutput Val Err Res Prov)
    (M : GuardedMacro In Val Err Res Prov)
    (hWP : WirePreservingOnGuard U M)
    (pre : Env → In)
    (post : Env → WireOutput Val Err Res Prov → Out) :
    ∀ e : Env,
      post e (M.eval (pre e)) = post e (U (pre e)) ∧
      (M.eval (pre e)).tag = (U (pre e)).tag ∧
      (M.eval (pre e)).out_ok = (U (pre e)).out_ok ∧
      (M.eval (pre e)).out_fail = (U (pre e)).out_fail ∧
      (M.eval (pre e)).out_residual = (U (pre e)).out_residual ∧
      (M.eval (pre e)).provenance = (U (pre e)).provenance := by
  intro e
  have hEq : M.eval (pre e) = U (pre e) := guardedMacro_eval_eq U M hWP (pre e)
  simp [hEq]

/-- Failure-routing sequential composition of two typed workflow stages that forwards
    `out_ok` into the next stage while accumulating residuals and provenance, and routes
    failures immediately along the failure wire without erasing residuals or provenance. -/
def seqWire {A B C Err Res Prov : Type}
    (U₁ : A → WireOutput B Err Res Prov)
    (U₂ : B → WireOutput C Err Res Prov)
    (a : A) : WireOutput C Err Res Prov :=
  let r₁ := U₁ a
  match r₁.tag, r₁.out_ok with
  | .ok, some b =>
    let r₂ := U₂ b
    { tag := r₂.tag
      out_ok := r₂.out_ok
      out_fail := r₂.out_fail
      out_residual := r₁.out_residual ++ r₂.out_residual
      provenance := r₁.provenance ++ r₂.provenance }
  | _, _ =>
    { tag := .fail
      out_ok := none
      out_fail := r₁.out_fail
      out_residual := r₁.out_residual
      provenance := r₁.provenance }

/-- **Compositional Wire Soundness:** sequentially composing two wire-preserving guarded
    macros commutes identically with executing the uncompressed two-stage workflow on every
    input, across both success and faulted executions. -/
theorem wire_preserving_seq_commutes {A B C Err Res Prov : Type}
    (U₁ : A → WireOutput B Err Res Prov) (M₁ : GuardedMacro A B Err Res Prov)
    (U₂ : B → WireOutput C Err Res Prov) (M₂ : GuardedMacro B C Err Res Prov)
    (h₁ : WirePreservingOnGuard U₁ M₁) (h₂ : WirePreservingOnGuard U₂ M₂) :
    ∀ a : A, seqWire M₁.eval M₂.eval a = seqWire U₁ U₂ a := by
  intro a
  unfold seqWire
  rw [guardedMacro_eval_eq U₁ M₁ h₁ a]
  rcases U₁ a with ⟨tag, out_ok, out_fail, out_res, prov⟩
  cases tag with
  | fail => rfl
  | ok =>
    cases out_ok with
    | none => rfl
    | some b =>
      dsimp only
      rw [guardedMacro_eval_eq U₂ M₂ h₂ b]

/-- Successes-only equivalence: agrees with `U` on every input where `U` succeeds,
    imposing no contract on faulted traces. -/
def SuccessOnlyEquiv {In Val Err Res Prov : Type}
    (U M : In → WireOutput Val Err Res Prov) : Prop :=
  ∀ x : In, (U x).tag = .ok → M x = U x

/-- Reference verification workflow checking `b != 0` before computing `a / b`, exposing a
    typed failure wire and residual obligation `"b != 0"` when `b = 0`. -/
def divVerifyWorkflow : Int × Int → WireOutput Int String String String
  | (a, b) =>
    if b = 0 then
      { tag := .fail
        out_ok := none
        out_fail := some "div_by_zero"
        out_residual := ["b != 0"]
        provenance := ["guard_check:fail"] }
    else
      { tag := .ok
        out_ok := some (a / b)
        out_fail := none
        out_residual := []
        provenance := ["guard_check:ok", "div_exec"] }

/-- Successes-only mined macro that matches `divVerifyWorkflow` identically on every
    successful trace (`b != 0`) yet drops the failure and residual wires on `b = 0`. -/
def divSuccessOnlyMacro : Int × Int → WireOutput Int String String String
  | (a, b) =>
    { tag := .ok
      out_ok := some (a / b)
      out_fail := none
      out_residual := []
      provenance := ["guard_check:ok", "div_exec"] }

/-- Downstream verification dispatcher branching on outcome tag and residual presence. -/
def auditDispatcher (w : WireOutput Int String String String) : String :=
  match w.tag with
  | .ok => "ACCEPT"
  | .fail => "ESCALATE_REPAIR"

/-- **Successes-Only Soundness Failure:** `divSuccessOnlyMacro` satisfies exact
    successes-only equivalence against `divVerifyWorkflow` across all nonzero divisors,
    yet drops the failure wire and residual obligation on faulted input `(1, 0)`,
    causing silent acceptance where the true workflow escalates for repair. -/
theorem success_only_drops_failure_soundness :
    SuccessOnlyEquiv divVerifyWorkflow divSuccessOnlyMacro ∧
    auditDispatcher (divSuccessOnlyMacro (1, 0)) ≠ auditDispatcher (divVerifyWorkflow (1, 0)) ∧
    (divSuccessOnlyMacro (1, 0)).out_fail ≠ (divVerifyWorkflow (1, 0)).out_fail ∧
    (divSuccessOnlyMacro (1, 0)).out_residual ≠ (divVerifyWorkflow (1, 0)).out_residual := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro ⟨a, b⟩ hOk
    unfold divVerifyWorkflow at hOk ⊢
    by_cases hb : b = 0
    · simp [hb] at hOk
    · simp [hb, divSuccessOnlyMacro]
  · decide
  · decide
  · decide

/-- **General Identification Obstruction on Unobserved Inputs:** whenever a trace corpus
    `Observed` misses at least one input `x0` and the output space carries two distinct
    outcomes `y1 != y2`, two distinct total workflows agree identically on every observed
    trace while disagreeing on `x0`. -/
theorem identification_obstruction_on_unobserved_input {In Out : Type}
    (Observed : In → Prop) (x₀ : In) (hMiss : ¬ Observed x₀)
    (y₁ y₂ : Out) (hNe : y₁ ≠ y₂) :
    ∃ f₁ f₂ : In → Out,
      (∀ x : In, Observed x → f₁ x = f₂ x) ∧ f₁ x₀ ≠ f₂ x₀ := by
  classical
  refine ⟨fun _ => y₁, fun x => if x = x₀ then y₂ else y₁, ?_, ?_⟩
  · intro x hx
    have hne : x ≠ x₀ := fun h => hMiss (h ▸ hx)
    simp [hne]
  · simp [hNe]

end FailureWirePreservation

/-! ## 3. Exact `Prop 26` Length-vs.-Branching Compression Threshold -/

section Prop26SearchVolume

/-- **Exact `Prop 26` Search-Space Volume Threshold:**
    over vocabulary size `V >= 2`, `m >= 1` learned macros, original length `n >= 1`,
    and compressed length `n'`, adding `m` macros reduces enumerative search-space volume
    `(V + m)^{n'} < V^n` if and only if the compression ratio strictly beats
    `ln V / ln(V + m)`. -/
theorem prop26_search_volume_threshold {V m n n' : Nat}
    (hV : 2 ≤ V) (hm : 1 ≤ m) (hn : 1 ≤ n) :
    (V + m) ^ n' < V ^ n ↔
      (n' : Real) / (n : Real) < Real.log (V : Real) / Real.log ((V + m : Nat) : Real) := by
  have hV_gt1 : (1 : Real) < (V : Real) := by exact_mod_cast (show 1 < V by omega)
  have hV_pos : (0 : Real) < (V : Real) := by linarith
  have hVm_gt1 : (1 : Real) < ((V + m : Nat) : Real) := by
    exact_mod_cast (show 1 < V + m by omega)
  have hVm_pos : (0 : Real) < ((V + m : Nat) : Real) := by linarith
  have hLogVm_pos : (0 : Real) < Real.log ((V + m : Nat) : Real) := Real.log_pos hVm_gt1
  have hn_pos : (0 : Real) < (n : Real) := by exact_mod_cast (show 0 < n by omega)
  have hNatReal :
      (V + m) ^ n' < V ^ n ↔ (((V + m : Nat) : Real) ^ n' < (V : Real) ^ n) := by
    exact_mod_cast Iff.rfl
  rw [hNatReal]
  have hPowPos1 : (0 : Real) < ((V + m : Nat) : Real) ^ n' := pow_pos hVm_pos n'
  have hPowPos2 : (0 : Real) < (V : Real) ^ n := pow_pos hV_pos n
  rw [← Real.log_lt_log_iff hPowPos1 hPowPos2, Real.log_pow, Real.log_pow]
  rw [div_lt_div_iff₀ hn_pos hLogVm_pos, mul_comm (Real.log (V : Real)) (n : Real)]

/-- **Exact `Prop 26` Net Log-Volume Criterion:**
    `(V + m)^{n'} < V^n` holds if and only if the net search-space log-ratio
    `n' * ln(V + m) - n * ln V` is strictly negative. -/
theorem prop26_log_volume_iff {V m n n' : Nat}
    (hV : 2 ≤ V) (hm : 1 ≤ m) :
    (V + m) ^ n' < V ^ n ↔
      (n' : Real) * Real.log ((V + m : Nat) : Real) - (n : Real) * Real.log (V : Real) < 0 := by
  have hV_pos : (0 : Real) < (V : Real) := by exact_mod_cast (show 0 < V by omega)
  have hVm_pos : (0 : Real) < ((V + m : Nat) : Real) := by
    exact_mod_cast (show 0 < V + m by omega)
  have hNatReal :
      (V + m) ^ n' < V ^ n ↔ (((V + m : Nat) : Real) ^ n' < (V : Real) ^ n) := by
    exact_mod_cast Iff.rfl
  rw [hNatReal]
  have hPowPos1 : (0 : Real) < ((V + m : Nat) : Real) ^ n' := pow_pos hVm_pos n'
  have hPowPos2 : (0 : Real) < (V : Real) ^ n := pow_pos hV_pos n
  rw [← Real.log_lt_log_iff hPowPos1 hPowPos2, Real.log_pow, Real.log_pow, sub_lt_zero]

/-- **Macro Bloat Inflates Search:** adding any `m >= 1` unused macros (leaving length
    unchanged at `n' = n >= 1`) strictly increases search-space volume. -/
theorem macro_bloat_inflates_search {V m n : Nat}
    (hV : 2 ≤ V) (hm : 1 ≤ m) (hn : 1 ≤ n) :
    V ^ n < (V + m) ^ n := by
  have _ : 0 < V := Nat.lt_of_lt_of_le (by decide) hV
  exact Nat.pow_lt_pow_left (by omega) (by omega)

/-- **Strict Monotonicity of Vocabulary Bloat:** at any fixed compressed length `n' >= 1`,
    strictly enlarging the macro library `m₁ < m₂` strictly inflates search-space volume. -/
theorem macro_bloat_strict_mono {V m₁ m₂ n' : Nat}
    (hV : 1 ≤ V) (hLt : m₁ < m₂) (hn' : 1 ≤ n') :
    (V + m₁) ^ n' < (V + m₂) ^ n' := by
  have _ : 0 < V := Nat.lt_of_lt_of_le (by decide) hV
  exact Nat.pow_lt_pow_left (by omega) (by omega)

/-- **Exact `Prop 26` Compression-Win Witness (`V = 20, m = 20, n = 10, n' = 8`):**
    a 20% length reduction (`n'/n = 0.8`) over a doubled vocabulary (`20 -> 40`) beats
    the `ln 20 / ln 40` threshold and strictly shrinks search volume (`40^8 < 20^{10}`). -/
theorem prop26_compression_win_witness :
    (20 + 20 : Nat) ^ 8 < 20 ^ 10 ∧
    (8 : Real) / (10 : Real) < Real.log (20 : Real) / Real.log ((20 + 20 : Nat) : Real) := by
  have hNum : (20 + 20 : Nat) ^ 8 < 20 ^ 10 := by norm_num
  have hLog :
      (8 : Real) / (10 : Real) < Real.log (20 : Real) / Real.log ((20 + 20 : Nat) : Real) :=
    (prop26_search_volume_threshold (V := 20) (m := 20) (n := 10) (n' := 8)
      (by omega) (by omega) (by omega)).mp hNum
  exact ⟨hNum, hLog⟩

/-- **Exact `Prop 26` Macro-Bloat Reversal Witness (`V = 20, m = 80, n = 10, n' = 8`):**
    keeping the exact same compressed length `n' = 8` while bloating the macro library to
    `m = 80` (`V + m = 100`) reverses the gain (`20^{10} < 100^8`) and turns the net
    search-space log-ratio strictly positive. -/
theorem prop26_macro_bloat_reversal_witness :
    20 ^ 10 < (20 + 80 : Nat) ^ 8 ∧
    0 < (8 : Real) * Real.log ((20 + 80 : Nat) : Real) - (10 : Real) * Real.log (20 : Real) := by
  have hNum : 20 ^ 10 < (20 + 80 : Nat) ^ 8 := by norm_num
  have hReal : ((20 : Nat) : Real) ^ 10 < ((20 + 80 : Nat) : Real) ^ 8 := by
    exact_mod_cast hNum
  have hLog :
      Real.log (((20 : Nat) : Real) ^ 10) < Real.log (((20 + 80 : Nat) : Real) ^ 8) :=
    Real.log_lt_log (by positivity) hReal
  rw [Real.log_pow, Real.log_pow] at hLog
  exact ⟨hNum, sub_pos.mpr hLog⟩

end Prop26SearchVolume

/-! ## 4. Schmitt (1994) Incidence-Coalgebra Coassociativity & Counit Laws -/

section IncidenceCoalgebra

variable {P : Type} [PartialOrder P] [Fintype P] [DecidableEq P] [DecidableLE P]
variable {R : Type} [CommSemiring R]

/-- Closed intervals `[x, z]` (`x <= z`) of a finite poset `P`. -/
abbrev Interval (P : Type) [PartialOrder P] := { p : P × P // p.1 ≤ p.2 }

/-- Basis comultiplication `Delta([x, z]) = sum_{x <= y <= z} ([x, y], [y, z])` evaluated
    at output pair `(A, B) : Interval P x Interval P`. -/
def comulBasis (I : Interval P) (AB : Interval P × Interval P) : R :=
  ∑ y ∈ Finset.univ.filter (fun y : P => I.1.1 ≤ y ∧ y ≤ I.1.2),
    if AB.1.1 = (I.1.1, y) ∧ AB.2.1 = (y, I.1.2) then (1 : R) else 0

/-- Linear extension of incidence comultiplication to `Interval P -> R`. -/
def comul (f : Interval P → R) (AB : Interval P × Interval P) : R :=
  ∑ I : Interval P, f I * comulBasis I AB

/-- Left-iterated comultiplication `((Delta (x) id) o Delta)(f)` evaluated at `((A, B), C)`. -/
def comulLeft (f : Interval P → R) (ABC : (Interval P × Interval P) × Interval P) : R :=
  ∑ D : Interval P, comul f (D, ABC.2) * comulBasis D ABC.1

/-- Right-iterated comultiplication `((id (x) Delta) o Delta)(f)` evaluated at `(A, (B, C))`. -/
def comulRight (f : Interval P → R) (ABC : Interval P × (Interval P × Interval P)) : R :=
  ∑ E : Interval P, comul f (ABC.1, E) * comulBasis E ABC.2

/-- Incidence counit: `1` on degenerate intervals `[x, x]` and `0` on strict intervals. -/
def counit (I : Interval P) : R :=
  if I.1.1 = I.1.2 then 1 else 0

private lemma comulBasis_eq_ite (I A B : Interval P) :
    (comulBasis I (A, B) : R) =
      if I.1.1 = A.1.1 ∧ A.1.2 = B.1.1 ∧ B.1.2 = I.1.2 then 1 else 0 := by
  unfold comulBasis
  split_ifs with h
  · rcases h with ⟨h1, h2, h3⟩
    have hMem : A.1.2 ∈ Finset.univ.filter (fun y : P => I.1.1 ≤ y ∧ y ≤ I.1.2) := by
      simp only [Finset.mem_filter, Finset.mem_univ, true_and]
      exact ⟨h1 ▸ A.2, h3 ▸ (h2 ▸ B.2)⟩
    rw [Finset.sum_eq_single A.1.2]
    · have hCond : A.1 = (I.1.1, A.1.2) ∧ B.1 = (A.1.2, I.1.2) := by
        constructor
        · exact Prod.ext h1.symm rfl
        · exact Prod.ext h2.symm h3
      split_ifs with hIf
      · rfl
      · exact False.elim (hIf hCond)
    · intro y _ hyNe
      have hNot : ¬ (A.1 = (I.1.1, y) ∧ B.1 = (y, I.1.2)) := by
        intro hEq
        have hAy : A.1.2 = y := congrArg Prod.snd hEq.1
        exact hyNe hAy.symm
      split_ifs with hIf
      · exact False.elim (hNot hIf)
      · rfl
    · intro hNotMem
      exact False.elim (hNotMem hMem)
  · refine Finset.sum_eq_zero (fun y _ => ?_)
    have hNot : ¬ (A.1 = (I.1.1, y) ∧ B.1 = (y, I.1.2)) := by
      intro hEq
      rcases hEq with ⟨hA, hB⟩
      have h1 : I.1.1 = A.1.1 := (congrArg Prod.fst hA).symm
      have h2a : A.1.2 = y := congrArg Prod.snd hA
      have h2b : B.1.1 = y := congrArg Prod.fst hB
      have h3 : B.1.2 = (y, I.1.2).2 := congrArg Prod.snd hB
      exact h ⟨h1, h2a.trans h2b.symm, h3⟩
    split_ifs with hIf
    · exact False.elim (hNot hIf)
    · rfl

private lemma comulBasis_left_iter (I A B C : Interval P) :
    (∑ D : Interval P, (comulBasis I (D, C) : R) * comulBasis D (A, B)) =
      if I.1.1 = A.1.1 ∧ A.1.2 = B.1.1 ∧ B.1.2 = C.1.1 ∧ C.1.2 = I.1.2 then 1 else 0 := by
  split_ifs with h
  · rcases h with ⟨h1, h2, h3, h4⟩
    let D₀ : Interval P := ⟨(A.1.1, B.1.2), le_trans A.2 (h2 ▸ B.2)⟩
    rw [Finset.sum_eq_single D₀]
    · rw [comulBasis_eq_ite, comulBasis_eq_ite]
      simp [D₀, h1, h2, h3, h4]
    · intro D _ hDne
      rw [comulBasis_eq_ite, comulBasis_eq_ite]
      split_ifs with hL hR
      · exfalso
        apply hDne
        apply Subtype.ext
        ext
        · exact hR.1
        · exact hR.2.2.symm
      · simp
      · simp
      · simp
    · intro hNotMem
      exact False.elim (hNotMem (Finset.mem_univ D₀))
  · refine Finset.sum_eq_zero (fun D _ => ?_)
    rw [comulBasis_eq_ite, comulBasis_eq_ite]
    split_ifs with hL hR
    · exfalso
      apply h
      exact ⟨hL.1.trans hR.1, hR.2.1, hR.2.2.trans hL.2.1, hL.2.2⟩
    · simp
    · simp
    · simp

private lemma comulBasis_right_iter (I A B C : Interval P) :
    (∑ E : Interval P, (comulBasis I (A, E) : R) * comulBasis E (B, C)) =
      if I.1.1 = A.1.1 ∧ A.1.2 = B.1.1 ∧ B.1.2 = C.1.1 ∧ C.1.2 = I.1.2 then 1 else 0 := by
  split_ifs with h
  · rcases h with ⟨h1, h2, h3, h4⟩
    let E₀ : Interval P := ⟨(B.1.1, C.1.2), le_trans B.2 (h3 ▸ C.2)⟩
    rw [Finset.sum_eq_single E₀]
    · rw [comulBasis_eq_ite, comulBasis_eq_ite]
      simp [E₀, h1, h2, h3, h4]
    · intro E _ hEne
      rw [comulBasis_eq_ite, comulBasis_eq_ite]
      split_ifs with hL hR
      · exfalso
        apply hEne
        apply Subtype.ext
        ext
        · exact hR.1
        · exact hR.2.2.symm
      · simp
      · simp
      · simp
    · intro hNotMem
      exact False.elim (hNotMem (Finset.mem_univ E₀))
  · refine Finset.sum_eq_zero (fun E _ => ?_)
    rw [comulBasis_eq_ite, comulBasis_eq_ite]
    split_ifs with hL hR
    · exfalso
      apply h
      exact ⟨hL.1, hL.2.1.trans hR.1, hR.2.1, hR.2.2.trans hL.2.2⟩
    · simp
    · simp
    · simp

/-- **Schmitt (1994) Incidence-Coalgebra Coassociativity:**
    for every finite poset `P`, commutative semiring `R`, element `f : Interval P -> R`,
    and interval triple `(A, B, C)`, `((Delta (x) id) o Delta)(f) = ((id (x) Delta) o Delta)(f)`. -/
theorem incidence_coalgebra_coassoc (f : Interval P → R) (A B C : Interval P) :
    comulLeft f ((A, B), C) = comulRight f (A, (B, C)) := by
  unfold comulLeft comulRight comul
  have hL :
      (∑ D : Interval P, (∑ I : Interval P, f I * comulBasis I (D, C)) * comulBasis D (A, B)) =
      ∑ I : Interval P, f I * (∑ D : Interval P, comulBasis I (D, C) * comulBasis D (A, B)) := by
    trans (∑ D : Interval P, ∑ I : Interval P, f I * (comulBasis I (D, C) * comulBasis D (A, B)))
    · refine Finset.sum_congr rfl (fun D _ => ?_)
      rw [Finset.sum_mul]
      refine Finset.sum_congr rfl (fun I _ => mul_assoc _ _ _)
    · rw [Finset.sum_comm]
      refine Finset.sum_congr rfl (fun I _ => (Finset.mul_sum ..).symm)
  have hR :
      (∑ E : Interval P, (∑ I : Interval P, f I * comulBasis I (A, E)) * comulBasis E (B, C)) =
      ∑ I : Interval P, f I * (∑ E : Interval P, comulBasis I (A, E) * comulBasis E (B, C)) := by
    trans (∑ E : Interval P, ∑ I : Interval P, f I * (comulBasis I (A, E) * comulBasis E (B, C)))
    · refine Finset.sum_congr rfl (fun E _ => ?_)
      rw [Finset.sum_mul]
      refine Finset.sum_congr rfl (fun I _ => mul_assoc _ _ _)
    · rw [Finset.sum_comm]
      refine Finset.sum_congr rfl (fun I _ => (Finset.mul_sum ..).symm)
  rw [hL, hR]
  refine Finset.sum_congr rfl (fun I _ => ?_)
  rw [comulBasis_left_iter, comulBasis_right_iter]

/-- **Schmitt (1994) Incidence-Coalgebra Counit Laws:**
    both left counit `((eps (x) id) o Delta)(f) = f` and right counit
    `((id (x) eps) o Delta)(f) = f` hold identically over every finite poset `P`. -/
theorem incidence_coalgebra_counit (f : Interval P → R) (X : Interval P) :
    (∑ A : Interval P, comul f (A, X) * counit A = f X) ∧
    (∑ B : Interval P, comul f (X, B) * counit B = f X) := by
  constructor
  · unfold comul
    have hSwap :
        (∑ A : Interval P, (∑ I : Interval P, f I * comulBasis I (A, X)) * counit A) =
        ∑ I : Interval P, f I * (∑ A : Interval P, comulBasis I (A, X) * counit A) := by
      trans (∑ A : Interval P, ∑ I : Interval P, f I * (comulBasis I (A, X) * counit A))
      · refine Finset.sum_congr rfl (fun A _ => ?_)
        rw [Finset.sum_mul]
        refine Finset.sum_congr rfl (fun I _ => mul_assoc _ _ _)
      · rw [Finset.sum_comm]
        refine Finset.sum_congr rfl (fun I _ => (Finset.mul_sum ..).symm)
    rw [hSwap, Finset.sum_eq_single X]
    · let A₀ : Interval P := ⟨(X.1.1, X.1.1), le_rfl⟩
      have hInner : (∑ A : Interval P, (comulBasis X (A, X) : R) * counit A) = 1 := by
        rw [Finset.sum_eq_single A₀]
        · rw [comulBasis_eq_ite]
          simp [A₀, counit]
        · intro A _ hAne
          rw [comulBasis_eq_ite]
          unfold counit
          split_ifs with h1 h2
          · exfalso
            apply hAne
            apply Subtype.ext
            ext
            · exact h1.1.symm
            · exact h1.2.1
          · simp
          · simp
          · simp
        · intro hNotMem
          exact False.elim (hNotMem (Finset.mem_univ A₀))
      rw [hInner, mul_one]
    · intro I _ hIne
      have hZero : (∑ A : Interval P, (comulBasis I (A, X) : R) * counit A) = 0 := by
        refine Finset.sum_eq_zero (fun A _ => ?_)
        rw [comulBasis_eq_ite]
        unfold counit
        split_ifs with h1 h2
        · exfalso
          apply hIne
          apply Subtype.ext
          ext
          · exact (h1.1.trans h2).trans h1.2.1
          · exact h1.2.2.symm
        · simp
        · simp
        · simp
      rw [hZero, mul_zero]
    · intro hNotMem
      exact False.elim (hNotMem (Finset.mem_univ X))
  · unfold comul
    have hSwap :
        (∑ B : Interval P, (∑ I : Interval P, f I * comulBasis I (X, B)) * counit B) =
        ∑ I : Interval P, f I * (∑ B : Interval P, comulBasis I (X, B) * counit B) := by
      trans (∑ B : Interval P, ∑ I : Interval P, f I * (comulBasis I (X, B) * counit B))
      · refine Finset.sum_congr rfl (fun B _ => ?_)
        rw [Finset.sum_mul]
        refine Finset.sum_congr rfl (fun I _ => mul_assoc _ _ _)
      · rw [Finset.sum_comm]
        refine Finset.sum_congr rfl (fun I _ => (Finset.mul_sum ..).symm)
    rw [hSwap, Finset.sum_eq_single X]
    · let B₀ : Interval P := ⟨(X.1.2, X.1.2), le_rfl⟩
      have hInner : (∑ B : Interval P, (comulBasis X (X, B) : R) * counit B) = 1 := by
        rw [Finset.sum_eq_single B₀]
        · rw [comulBasis_eq_ite]
          simp [B₀, counit]
        · intro B _ hBne
          rw [comulBasis_eq_ite]
          unfold counit
          split_ifs with h1 h2
          · exfalso
            apply hBne
            apply Subtype.ext
            ext
            · exact h1.2.1.symm
            · exact h1.2.2
          · simp
          · simp
          · simp
        · intro hNotMem
          exact False.elim (hNotMem (Finset.mem_univ B₀))
      rw [hInner, mul_one]
    · intro I _ hIne
      have hZero : (∑ B : Interval P, (comulBasis I (X, B) : R) * counit B) = 0 := by
        refine Finset.sum_eq_zero (fun B _ => ?_)
        rw [comulBasis_eq_ite]
        unfold counit
        split_ifs with h1 h2
        · exfalso
          apply hIne
          apply Subtype.ext
          ext
          · exact h1.1
          · exact (h1.2.2.symm.trans h2.symm).trans h1.2.1.symm
        · simp
        · simp
        · simp
      rw [hZero, mul_zero]
    · intro hNotMem
      exact False.elim (hNotMem (Finset.mem_univ X))

end IncidenceCoalgebra

/-! ## 5. Connected Joint-Cycle Obstruction, Topological-Interval Separability,
        Four-Wire Conservation, and Marginal Bloat Crossover -/

section ExtendedJointAcyclicity

/-- Six-node ranked DAG demonstrating that even two disjoint, **weakly connected**,
    individually order-convex blocks can induce a directed cycle upon simultaneous
    contraction: `B₁ = {0, 2, 5}` (star `0 -> 2`, `0 -> 5`) and `B₂ = {1, 3, 4}`
    (star `1 -> 3`, `1 -> 4`), linked by cross-edges `2 -> 4` and `3 -> 5`. -/
def connJoint6DAG : RankedDAG (Fin 6) where
  adj u v :=
    (u = 0 ∧ v = 2) ∨ (u = 0 ∧ v = 5) ∨
    (u = 1 ∧ v = 3) ∨ (u = 1 ∧ v = 4) ∨
    (u = 2 ∧ v = 4) ∨ (u = 3 ∧ v = 5)
  rank u := u.val
  rank_strict u v h := by
    rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ <;>
      decide

/-- First connected, individually order-convex block `B₁ = {0, 2, 5}` in `connJoint6DAG`. -/
def connJoint6Block1 : Fin 6 → Prop := fun i => i = 0 ∨ i = 2 ∨ i = 5

/-- Second connected, individually order-convex block `B₂ = {1, 3, 4}` in `connJoint6DAG`. -/
def connJoint6Block2 : Fin 6 → Prop := fun i => i = 1 ∨ i = 3 ∨ i = 4

/-- Simultaneous quotient map collapsing `B₁ |-> false` and `B₂ |-> true`. -/
def connJoint6QuotMap : Fin 6 → Bool := fun i => i = 1 || i = 3 || i = 4

private lemma connJoint6_reach_cases {u v : Fin 6} (h : Reach connJoint6DAG.adj u v) :
    u = v ∨
    (u = 0 ∧ (v = 2 ∨ v = 4 ∨ v = 5)) ∨
    (u = 1 ∧ (v = 3 ∨ v = 4 ∨ v = 5)) ∨
    (u = 2 ∧ v = 4) ∨
    (u = 3 ∧ v = 5) := by
  induction h with
  | refl => exact Or.inl rfl
  | @tail b c _ hBC ih =>
    rcases ih with rfl | ⟨rfl, hb⟩ | ⟨rfl, hb⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩
    · rcases hBC with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩
      · exact Or.inr (Or.inl ⟨rfl, Or.inl rfl⟩)
      · exact Or.inr (Or.inl ⟨rfl, Or.inr (Or.inr rfl)⟩)
      · exact Or.inr (Or.inr (Or.inl ⟨rfl, Or.inl rfl⟩))
      · exact Or.inr (Or.inr (Or.inl ⟨rfl, Or.inr (Or.inl rfl)⟩))
      · exact Or.inr (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩)))
      · exact Or.inr (Or.inr (Or.inr (Or.inr ⟨rfl, rfl⟩)))
    · rcases hb with rfl | rfl | rfl
      · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨_, rfl⟩ | ⟨h, _⟩ <;>
          try (simp at h)
        exact Or.inr (Or.inl ⟨rfl, Or.inr (Or.inl rfl)⟩)
      · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ <;> simp at h
      · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ <;> simp at h
    · rcases hb with rfl | rfl | rfl
      · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨_, rfl⟩ <;>
          try (simp at h)
        exact Or.inr (Or.inr (Or.inl ⟨rfl, Or.inr (Or.inr rfl)⟩))
      · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ <;> simp at h
      · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ <;> simp at h
    · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ <;> simp at h
    · rcases hBC with ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ <;> simp at h

/-- **Connected Jointly-Cyclic Contraction Obstruction:** even when two disjoint blocks
    `B₁ = {0, 2, 5}` and `B₂ = {1, 3, 4}` are BOTH internally directed-star connected
    (hence weakly connected) AND individually order-convex, simultaneously contracting
    `{B₁, B₂}` still produces the directed 2-cycle `B₁ -> B₂ -> B₁`. -/
theorem connected_joint_convex_blocks_create_cycle :
    IsOrderConvex connJoint6DAG connJoint6Block1 ∧
    IsOrderConvex connJoint6DAG connJoint6Block2 ∧
    (∀ v : Fin 6, connJoint6Block1 v → Reach connJoint6DAG.adj 0 v) ∧
    (∀ v : Fin 6, connJoint6Block2 v → Reach connJoint6DAG.adj 1 v) ∧
    ¬ IsAcyclic (quotientAdj connJoint6DAG.adj connJoint6QuotMap) := by
  have hConv1 : IsOrderConvex connJoint6DAG connJoint6Block1 := by
    intro u v w hu hw hUV hVW
    rcases connJoint6_reach_cases hUV with rfl | ⟨rfl, hv⟩ | ⟨rfl, _⟩ | ⟨rfl, rfl⟩ | ⟨rfl, _⟩
    · exact hu
    · rcases hv with rfl | rfl | rfl
      · exact Or.inr (Or.inl rfl)
      · rcases connJoint6_reach_cases hVW with rfl | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩
        · exfalso; rcases hw with h | h | h <;> simp at h
        · simp at h
        · simp at h
        · simp at h
        · simp at h
      · exact Or.inr (Or.inr rfl)
    · exfalso; rcases hu with h | h | h <;> simp at h
    · rcases connJoint6_reach_cases hVW with rfl | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩
      · exfalso; rcases hw with h | h | h <;> simp at h
      · simp at h
      · simp at h
      · simp at h
      · simp at h
    · exfalso; rcases hu with h | h | h <;> simp at h
  have hConv2 : IsOrderConvex connJoint6DAG connJoint6Block2 := by
    intro u v w hu hw hUV hVW
    rcases connJoint6_reach_cases hUV with rfl | ⟨rfl, _⟩ | ⟨rfl, hv⟩ | ⟨rfl, _⟩ | ⟨rfl, rfl⟩
    · exact hu
    · exfalso; rcases hu with h | h | h <;> simp at h
    · rcases hv with rfl | rfl | rfl
      · exact Or.inr (Or.inl rfl)
      · exact Or.inr (Or.inr rfl)
      · rcases connJoint6_reach_cases hVW with rfl | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩
        · exfalso; rcases hw with h | h | h <;> simp at h
        · simp at h
        · simp at h
        · simp at h
        · simp at h
    · exfalso; rcases hu with h | h | h <;> simp at h
    · rcases connJoint6_reach_cases hVW with rfl | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩ | ⟨h, _⟩
      · exfalso; rcases hw with h | h | h <;> simp at h
      · simp at h
      · simp at h
      · simp at h
      · simp at h
  have hConn1 : ∀ v : Fin 6, connJoint6Block1 v → Reach connJoint6DAG.adj 0 v := by
    intro v hv
    rcases hv with rfl | rfl | rfl
    · exact Relation.ReflTransGen.refl
    · exact Relation.ReflTransGen.single (Or.inl ⟨rfl, rfl⟩)
    · exact Relation.ReflTransGen.single (Or.inr (Or.inl ⟨rfl, rfl⟩))
  have hConn2 : ∀ v : Fin 6, connJoint6Block2 v → Reach connJoint6DAG.adj 1 v := by
    intro v hv
    rcases hv with rfl | rfl | rfl
    · exact Relation.ReflTransGen.refl
    · exact Relation.ReflTransGen.single (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩)))
    · exact Relation.ReflTransGen.single (Or.inr (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩))))
  have h12 : quotientAdj connJoint6DAG.adj connJoint6QuotMap false true :=
    ⟨by decide, 2, 4, by decide, by decide, Or.inr (Or.inr (Or.inr (Or.inr (Or.inl ⟨rfl, rfl⟩))))⟩
  have h21 : quotientAdj connJoint6DAG.adj connJoint6QuotMap true false :=
    ⟨by decide, 3, 5, by decide, by decide, Or.inr (Or.inr (Or.inr (Or.inr (Or.inr ⟨rfl, rfl⟩))))⟩
  have hCycle : PosReach (quotientAdj connJoint6DAG.adj connJoint6QuotMap) false false :=
    Relation.TransGen.trans (Relation.TransGen.single h12) (Relation.TransGen.single h21)
  exact ⟨hConv1, hConv2, hConn1, hConn2, fun hAcyc => hAcyc false hCycle⟩

/-- **Exact Finite Quotient-Rank Characterization:** over any finite quotient block
    type `Q`, a multi-block contraction `quotientAdj adj pi` is strictly acyclic if and
    only if there exists a strict quotient topological rank map `qRank : Q -> Nat`. -/
theorem joint_acyclic_iff_quotient_rank_exists {V Q : Type} [Fintype Q]
    (adj : V → V → Prop) (pi : V → Q) :
    IsAcyclic (quotientAdj adj pi) ↔
      ∃ qRank : Q → Nat, ∀ u v : V, adj u v → pi u ≠ pi v → qRank (pi u) < qRank (pi v) := by
  constructor
  · intro hAcyc
    classical
    refine ⟨fun q => (Finset.univ.filter (fun p : Q => PosReach (quotientAdj adj pi) p q)).card, ?_⟩
    intro u v hAdj hNe
    have hStep : quotientAdj adj pi (pi u) (pi v) := ⟨hNe, u, v, rfl, rfl, hAdj⟩
    apply Finset.card_lt_card
    rw [Finset.ssubset_iff_subset_ne]
    refine ⟨?_, ?_⟩
    · intro p hp
      simp only [Finset.mem_filter, Finset.mem_univ, true_and] at hp ⊢
      exact Relation.TransGen.tail hp hStep
    · intro hEq
      have hMem : pi u ∈ Finset.univ.filter (fun p : Q => PosReach (quotientAdj adj pi) p (pi v)) := by
        simp only [Finset.mem_filter, Finset.mem_univ, true_and]
        exact Relation.TransGen.single hStep
      rw [← hEq] at hMem
      simp only [Finset.mem_filter, Finset.mem_univ, true_and] at hMem
      exact hAcyc (pi u) hMem
  · rintro ⟨qRank, hStrict⟩
    exact quotient_ranked_isAcyclic adj pi qRank hStrict

/-- A multi-block partition `pi : V -> Q` of a `RankedDAG V` is **topological-interval
    separable** if `G` admits a strict topological re-ranking `r' : V -> Nat` together
    with pairwise disjoint closed rank intervals `[lo q, hi q]` containing each block
    `pi⁻¹(q)`. -/
def IsTopologicalIntervalSeparable {V Q : Type} (G : RankedDAG V) (pi : V → Q) : Prop :=
  ∃ (r' : V → Nat) (lo hi : Q → Nat),
    (∀ u v : V, G.adj u v → r' u < r' v) ∧
    (∀ v : V, lo (pi v) ≤ r' v ∧ r' v ≤ hi (pi v)) ∧
    (∀ p q : Q, p ≠ q → hi p < lo q ∨ hi q < lo p)

/-- **Exact Topological-Interval Separability Theorem (Necessary and Sufficient):**
    for any finite `RankedDAG V` and finite quotient map `pi : V -> Q`, simultaneous
    multi-block contraction preserves strict acyclicity if and only if `pi` is
    topological-interval separable relative to a strict topological re-ranking of `G`. -/
theorem joint_acyclic_iff_topological_interval_separable {V Q : Type} [Fintype V] [Fintype Q]
    (G : RankedDAG V) (pi : V → Q) :
    IsAcyclic (quotientAdj G.adj pi) ↔ IsTopologicalIntervalSeparable G pi := by
  constructor
  · intro hAcyc
    classical
    obtain ⟨qRank, hQStrict⟩ := (joint_acyclic_iff_quotient_rank_exists G.adj pi).mp hAcyc
    let e : Q ≃ Fin (Fintype.card Q) := Fintype.equivFin Q
    let K : Nat := Fintype.card Q + 1
    let linRank : Q → Nat := fun q => K * qRank q + (e q).val
    have hLinInj : ∀ p q : Q, p ≠ q → linRank p ≠ linRank q := by
      intro p q hNe hEq
      have hpLt : (e p).val < K := Nat.lt_succ_of_lt (e p).isLt
      have hqLt : (e q).val < K := Nat.lt_succ_of_lt (e q).isLt
      have hRankEq : qRank p = qRank q := by
        by_contra hRne
        rcases Nat.lt_or_gt_of_ne hRne with hLt | hGt
        · have h1 : qRank p + 1 ≤ qRank q := hLt
          have h2 : K * qRank p + (e p).val < K * (qRank p + 1) := by
            rw [Nat.mul_add, Nat.mul_one]
            exact Nat.add_lt_add_left hpLt (K * qRank p)
          have h3 : K * (qRank p + 1) ≤ K * qRank q := Nat.mul_le_mul_left K h1
          have h4 : K * qRank q ≤ K * qRank q + (e q).val := Nat.le_add_right _ _
          exact Nat.ne_of_lt (Nat.lt_of_lt_of_le h2 (Nat.le_trans h3 h4)) hEq
        · have h1 : qRank q + 1 ≤ qRank p := hGt
          have h2 : K * qRank q + (e q).val < K * (qRank q + 1) := by
            rw [Nat.mul_add, Nat.mul_one]
            exact Nat.add_lt_add_left hqLt (K * qRank q)
          have h3 : K * (qRank q + 1) ≤ K * qRank p := Nat.mul_le_mul_left K h1
          have h4 : K * qRank p ≤ K * qRank p + (e p).val := Nat.le_add_right _ _
          exact Nat.ne_of_lt (Nat.lt_of_lt_of_le h2 (Nat.le_trans h3 h4)) hEq.symm
      have hValEq : (e p).val = (e q).val := by
        dsimp only [linRank] at hEq
        rw [hRankEq] at hEq
        exact Nat.add_left_cancel hEq
      exact hNe (e.injective (Fin.ext hValEq))
    have hLinStrict : ∀ u v : V, G.adj u v → pi u ≠ pi v → linRank (pi u) < linRank (pi v) := by
      intro u v hAdj hNe
      have hQ : qRank (pi u) + 1 ≤ qRank (pi v) := hQStrict u v hAdj hNe
      have huLt : (e (pi u)).val < K := Nat.lt_succ_of_lt (e (pi u)).isLt
      have h1 : K * qRank (pi u) + (e (pi u)).val < K * (qRank (pi u) + 1) := by
        rw [Nat.mul_add, Nat.mul_one]
        exact Nat.add_lt_add_left huLt (K * qRank (pi u))
      have h2 : K * (qRank (pi u) + 1) ≤ K * qRank (pi v) := Nat.mul_le_mul_left K hQ
      exact Nat.lt_of_lt_of_le h1 (Nat.le_trans h2 (Nat.le_add_right _ _))
    let maxR : Nat := Finset.univ.sup G.rank
    let M : Nat := maxR + 1
    have hRankLe : ∀ v : V, G.rank v ≤ maxR := fun v => Finset.le_sup (f := G.rank) (Finset.mem_univ v)
    refine ⟨fun v => M * linRank (pi v) + G.rank v,
            fun q => M * linRank q,
            fun q => M * linRank q + maxR, ?_, ?_, ?_⟩
    · intro u v hAdj
      dsimp only
      by_cases hEq : pi u = pi v
      · rw [hEq]
        exact Nat.add_lt_add_left (G.rank_strict u v hAdj) (M * linRank (pi v))
      · have hL : linRank (pi u) + 1 ≤ linRank (pi v) := hLinStrict u v hAdj hEq
        have huLt : G.rank u < M := Nat.lt_succ_of_le (hRankLe u)
        have h1 : M * linRank (pi u) + G.rank u < M * (linRank (pi u) + 1) :=
          calc M * linRank (pi u) + G.rank u
            _ < M * linRank (pi u) + M := Nat.add_lt_add_left huLt _
            _ = M * (linRank (pi u) + 1) := by ring
        have h2 : M * (linRank (pi u) + 1) ≤ M * linRank (pi v) := Nat.mul_le_mul_left M hL
        exact Nat.lt_of_lt_of_le h1 (Nat.le_trans h2 (Nat.le_add_right _ _))
    · intro v
      exact ⟨Nat.le_add_right _ _, Nat.add_le_add_left (hRankLe v) (M * linRank (pi v))⟩
    · intro p q hNe
      dsimp only
      rcases Nat.lt_or_gt_of_ne (hLinInj p q hNe) with hLt | hGt
      · left
        have h1 : M * linRank p + maxR < M * (linRank p + 1) :=
          calc M * linRank p + maxR
            _ < M * linRank p + M := Nat.add_lt_add_left (Nat.lt_succ_self maxR) _
            _ = M * (linRank p + 1) := by ring
        exact Nat.lt_of_lt_of_le h1 (Nat.mul_le_mul_left M hLt)
      · right
        have h1 : M * linRank q + maxR < M * (linRank q + 1) :=
          calc M * linRank q + maxR
            _ < M * linRank q + M := Nat.add_lt_add_left (Nat.lt_succ_self maxR) _
            _ = M * (linRank q + 1) := by ring
        exact Nat.lt_of_lt_of_le h1 (Nat.mul_le_mul_left M hGt)
  · rintro ⟨r', lo, hi, hRank, hBound, hDisj⟩
    refine quotient_ranked_isAcyclic G.adj pi lo ?_
    intro u v hAdj hNe
    have hUV : r' u < r' v := hRank u v hAdj
    have hu := hBound u
    have hv := hBound v
    rcases hDisj (pi u) (pi v) hNe with h1 | h2
    · omega
    · omega

private lemma reach_rank_le_of_strict {V : Type} (adj : V → V → Prop) (r' : V → Nat)
    (hStrict : ∀ u v : V, adj u v → r' u < r' v) {u v : V} (h : Reach adj u v) :
    r' u ≤ r' v := by
  induction h with
  | refl => exact Nat.le_refl _
  | tail _ hEdge ih => exact Nat.le_trans ih (Nat.le_of_lt (hStrict _ _ hEdge))

/-- **Individual Convexity Corollary of Topological-Interval Separability:**
    every block `pi⁻¹(q)` of a topological-interval separable partition is automatically
    order-convex in `G`. -/
theorem topological_interval_separable_implies_blocks_convex {V Q : Type}
    (G : RankedDAG V) (pi : V → Q) (hSep : IsTopologicalIntervalSeparable G pi) :
    ∀ q : Q, IsOrderConvex G (fun v => pi v = q) := by
  rcases hSep with ⟨r', lo, hi, hRank, hBound, hDisj⟩
  intro q u v w hu hw hUV hVW
  have h1 : r' u ≤ r' v := reach_rank_le_of_strict G.adj r' hRank hUV
  have h2 : r' v ≤ r' w := reach_rank_le_of_strict G.adj r' hRank hVW
  have hbu := hBound u
  have hbv := hBound v
  have hbw := hBound w
  rw [hu] at hbu
  rw [hw] at hbw
  by_contra hNe
  rcases hDisj (pi v) q hNe with hLt | hGt <;> omega

end ExtendedJointAcyclicity

section ExtendedFourWireConservation

/-- Erasure map dropping the typed failure diagnostic wire `out_fail`. -/
def eraseFailWire {Val Err Res Prov : Type}
    (w : WireOutput Val Err Res Prov) : WireOutput Val Err Res Prov :=
  { w with out_fail := none }

/-- Erasure map dropping the undischarged residual-obligation wire `out_residual`. -/
def eraseResidualWire {Val Err Res Prov : Type}
    (w : WireOutput Val Err Res Prov) : WireOutput Val Err Res Prov :=
  { w with out_residual := [] }

/-- Four-wire fault-recovery combinator routing passing values through `onOk` and
    faulted outcomes through a diagnostic recovery handler `onFail` that inspects BOTH
    `out_fail` and `out_residual`, while conserving upstream residuals and provenance. -/
def composeWithRecovery {A B C Err Res Prov : Type}
    (U : A → WireOutput B Err Res Prov)
    (onOk : B → WireOutput C Err Res Prov)
    (onFail : Option Err → List Res → WireOutput C Err Res Prov)
    (a : A) : WireOutput C Err Res Prov :=
  let r₁ := U a
  match r₁.tag, r₁.out_ok with
  | .ok, some b =>
    let r₂ := onOk b
    { tag := r₂.tag
      out_ok := r₂.out_ok
      out_fail := r₂.out_fail
      out_residual := r₁.out_residual ++ r₂.out_residual
      provenance := r₁.provenance ++ r₂.provenance }
  | _, _ =>
    let r₂ := onFail r₁.out_fail r₁.out_residual
    { tag := r₂.tag
      out_ok := r₂.out_ok
      out_fail := r₂.out_fail
      out_residual := r₁.out_residual ++ r₂.out_residual
      provenance := r₁.provenance ++ r₂.provenance }

/-- Process emitting a transient retryable timeout code on non-positive inputs. -/
def transientFailProc (x : Int) : WireOutput Int String String String :=
  if 0 < x then
    { tag := .ok, out_ok := some x, out_fail := none,
      out_residual := [], provenance := ["check:ok"] }
  else
    { tag := .fail, out_ok := none, out_fail := some "transient_timeout",
      out_residual := ["x > 0"], provenance := ["check:fail"] }

/-- Process emitting a fatal invariant violation code on non-positive inputs, matching
    `transientFailProc` identically on every passing input and after `out_fail` erasure. -/
def fatalFailProc (x : Int) : WireOutput Int String String String :=
  if 0 < x then
    { tag := .ok, out_ok := some x, out_fail := none,
      out_residual := [], provenance := ["check:ok"] }
  else
    { tag := .fail, out_ok := none, out_fail := some "invariant_violation",
      out_residual := ["x > 0"], provenance := ["check:fail"] }

/-- Recovery continuation that retries `"transient_timeout"` into a safe fallback while
    escalating fatal invariant violations. -/
def retryTimeoutRecovery (err : Option String) (_res : List String) :
    WireOutput Int String String String :=
  match err with
  | some "transient_timeout" =>
    { tag := .ok, out_ok := some 0, out_fail := none,
      out_residual := [], provenance := ["retry:recovered"] }
  | _ =>
    { tag := .fail, out_ok := none, out_fail := err,
      out_residual := [], provenance := ["escalate:fatal"] }

/-- Identity passing continuation for four-wire recovery witnesses. -/
def passThroughOk (v : Int) : WireOutput Int String String String :=
  { tag := .ok, out_ok := some v, out_fail := none,
    out_residual := [], provenance := ["pass:ok"] }

/-- **Failure-Wire Erasure Non-Congruence:** `transientFailProc` and `fatalFailProc`
    have identical success traces AND become identical on every input after erasing
    `out_fail`, yet behave oppositely under fault-recovery composition on input `0`. -/
theorem fail_erasure_breaks_recovery_congruence :
    SuccessOnlyEquiv transientFailProc fatalFailProc ∧
    (∀ x : Int, eraseFailWire (transientFailProc x) = eraseFailWire (fatalFailProc x)) ∧
    (composeWithRecovery transientFailProc passThroughOk retryTimeoutRecovery 0).tag = .ok ∧
    (composeWithRecovery fatalFailProc passThroughOk retryTimeoutRecovery 0).tag = .fail := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro x hOk
    unfold transientFailProc at hOk ⊢
    unfold fatalFailProc
    split_ifs at hOk ⊢
    rfl
  · intro x
    unfold eraseFailWire transientFailProc fatalFailProc
    split_ifs <;> rfl
  · decide
  · decide

/-- Process failing with an empty residual obligation list (safe for default fallback). -/
def zeroResidualFailProc (x : Int) : WireOutput Int String String String :=
  if 0 < x then
    { tag := .ok, out_ok := some x, out_fail := none,
      out_residual := [], provenance := ["check:ok"] }
  else
    { tag := .fail, out_ok := none, out_fail := some "guard_violation",
      out_residual := [], provenance := ["check:fail"] }

/-- Process failing with an undischarged proof obligation `"discharge_x_pos"`, matching
    `zeroResidualFailProc` identically on passing runs and after `out_residual` erasure. -/
def pendingResidualFailProc (x : Int) : WireOutput Int String String String :=
  if 0 < x then
    { tag := .ok, out_ok := some x, out_fail := none,
      out_residual := [], provenance := ["check:ok"] }
  else
    { tag := .fail, out_ok := none, out_fail := some "guard_violation",
      out_residual := ["discharge_x_pos"], provenance := ["check:fail"] }

/-- Residual-gated recovery continuation allowing automatic fallback strictly when no
    undischarged residual obligations remain. -/
def residualGatedRecovery (err : Option String) (res : List String) :
    WireOutput Int String String String :=
  if res.isEmpty then
    { tag := .ok, out_ok := some 0, out_fail := none,
      out_residual := [], provenance := ["fallback:clean"] }
  else
    { tag := .fail, out_ok := none, out_fail := err,
      out_residual := [], provenance := ["escalate:residual_pending"] }

/-- **Residual-Wire Erasure Non-Congruence:** `zeroResidualFailProc` and
    `pendingResidualFailProc` have identical success traces AND become identical on every
    input after erasing `out_residual`, yet behave oppositely under residual-gated
    recovery composition on input `0`. -/
theorem residual_erasure_breaks_recovery_congruence :
    SuccessOnlyEquiv zeroResidualFailProc pendingResidualFailProc ∧
    (∀ x : Int, eraseResidualWire (zeroResidualFailProc x) = eraseResidualWire (pendingResidualFailProc x)) ∧
    (composeWithRecovery zeroResidualFailProc passThroughOk residualGatedRecovery 0).tag = .ok ∧
    (composeWithRecovery pendingResidualFailProc passThroughOk residualGatedRecovery 0).tag = .fail := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro x hOk
    unfold zeroResidualFailProc at hOk ⊢
    unfold pendingResidualFailProc
    split_ifs at hOk ⊢
    rfl
  · intro x
    unfold eraseResidualWire zeroResidualFailProc pendingResidualFailProc
    split_ifs <;> rfl
  · decide
  · decide

/-- **Four-Wire Fault-Recovery Congruence:** any four-wire-preserving guarded macro `M`
    (`WirePreservingOnGuard U M`) commutes identically under arbitrary passing and
    fault-recovery continuations `(onOk, onFail)` on every input. -/
theorem four_wire_recovery_congruence {A B C Err Res Prov : Type}
    (U : A → WireOutput B Err Res Prov)
    (M : GuardedMacro A B Err Res Prov)
    (hWP : WirePreservingOnGuard U M)
    (onOk : B → WireOutput C Err Res Prov)
    (onFail : Option Err → List Res → WireOutput C Err Res Prov) :
    ∀ a : A,
      composeWithRecovery M.eval onOk onFail a =
      composeWithRecovery U onOk onFail a := by
  intro a
  unfold composeWithRecovery
  rw [guardedMacro_eval_eq U M hWP a]

/-- **Associativity and Residual/Provenance Conservation of Four-Wire Composition:**
    failure-routing sequential composition `seqWire` is strictly associative across
    arbitrary three-stage pipelines and conserves every upstream residual obligation and
    provenance record as an exact list prefix across both passing and faulted runs. -/
theorem seqWire_assoc_and_conservation {A B C D Err Res Prov : Type}
    (U₁ : A → WireOutput B Err Res Prov)
    (U₂ : B → WireOutput C Err Res Prov)
    (U₃ : C → WireOutput D Err Res Prov) (a : A) :
    seqWire (seqWire U₁ U₂) U₃ a = seqWire U₁ (seqWire U₂ U₃) a ∧
    (U₁ a).out_residual <+: (seqWire U₁ U₂ a).out_residual ∧
    (U₁ a).provenance <+: (seqWire U₁ U₂ a).provenance := by
  refine ⟨?_, ?_, ?_⟩
  · unfold seqWire
    rcases h1 : U₁ a with ⟨t1, ok1, f1, res1, prov1⟩
    cases t1 with
    | fail => rfl
    | ok =>
      cases ok1 with
      | none => rfl
      | some b =>
        dsimp only
        rcases h2 : U₂ b with ⟨t2, ok2, f2, res2, prov2⟩
        cases t2 with
        | fail => rfl
        | ok =>
          cases ok2 with
          | none => rfl
          | some c =>
            dsimp only
            rcases h3 : U₃ c with ⟨t3, ok3, f3, res3, prov3⟩
            simp [List.append_assoc]
  · unfold seqWire
    rcases U₁ a with ⟨t1, ok1, f1, res1, prov1⟩
    cases t1 with
    | fail => exact List.prefix_refl res1
    | ok =>
      cases ok1 with
      | none => exact List.prefix_refl res1
      | some b => exact List.prefix_append res1 _
  · unfold seqWire
    rcases U₁ a with ⟨t1, ok1, f1, res1, prov1⟩
    cases t1 with
    | fail => exact List.prefix_refl prov1
    | ok =>
      cases ok1 with
      | none => exact List.prefix_refl prov1
      | some b => exact List.prefix_append prov1 _

end ExtendedFourWireConservation

section ExtendedProp26Bloat

/-- **Exact `Prop 26` Marginal Diminishing-Returns Crossover Theorem:**
    expanding a library from `m` to `m + k` macros (`k >= 1`) while shortening proofs
    from `n₁` to `n₂` strictly degrades enumerative search volume
    `(V + m)^{n₁} < (V + m + k)^{n₂}` if and only if the marginal length-saving gain
    `(n₁ - n₂) * ln(V + m)` is strictly outweighed by the marginal branching penalty
    `n₂ * ln((V + m + k) / (V + m))`. -/
theorem prop26_marginal_diminishing_returns_iff {V m k n₁ n₂ : Nat}
    (hV : 2 ≤ V) (hk : 1 ≤ k) :
    (V + m) ^ n₁ < (V + m + k) ^ n₂ ↔
      ((n₁ : Real) - (n₂ : Real)) * Real.log ((V + m : Nat) : Real) <
        (n₂ : Real) * Real.log (((V + m + k : Nat) : Real) / ((V + m : Nat) : Real)) := by
  have _ : 0 < k := Nat.lt_of_lt_of_le (by decide) hk
  have hVm_pos : (0 : Real) < ((V + m : Nat) : Real) := by
    exact_mod_cast (show 0 < V + m by omega)
  have hVmk_pos : (0 : Real) < ((V + m + k : Nat) : Real) := by
    exact_mod_cast (show 0 < V + m + k by omega)
  have hNatReal :
      (V + m) ^ n₁ < (V + m + k) ^ n₂ ↔
        (((V + m : Nat) : Real) ^ n₁ < ((V + m + k : Nat) : Real) ^ n₂) := by
    exact_mod_cast Iff.rfl
  rw [hNatReal]
  have hPow1 : (0 : Real) < ((V + m : Nat) : Real) ^ n₁ := pow_pos hVm_pos n₁
  have hPow2 : (0 : Real) < ((V + m + k : Nat) : Real) ^ n₂ := pow_pos hVmk_pos n₂
  rw [← Real.log_lt_log_iff hPow1 hPow2, Real.log_pow, Real.log_pow]
  rw [Real.log_div (ne_of_gt hVmk_pos) (ne_of_gt hVm_pos)]
  constructor <;> intro h <;> linarith

/-- **Eventual Macro-Bloat Reversal Theorem:** for every base vocabulary `V >= 2`,
    every original length `n >= 1`, and every positive compressed length floor `n' >= 1`,
    there exists an explicit library-size threshold `m₀` beyond which EVERY larger library
    `m >= m₀` strictly degrades enumerative search volume (`V^n < (V + m)^{n'}`) and
    yields a strictly positive net search log-ratio. -/
theorem prop26_eventual_macro_bloat_reversal {V n n' : Nat}
    (hV : 2 ≤ V) (hn : 1 ≤ n) (hn' : 1 ≤ n') :
    ∃ m₀ : Nat, ∀ m : Nat, m₀ ≤ m →
      V ^ n < (V + m) ^ n' ∧
      0 < (n' : Real) * Real.log ((V + m : Nat) : Real) - (n : Real) * Real.log (V : Real) := by
  have _ : 0 < n := Nat.lt_of_lt_of_le (by decide) hn
  refine ⟨V ^ n, ?_⟩
  intro m hm
  have hLtBase : V ^ n < V + m := by omega
  have hBasePos : 1 ≤ V + m := by omega
  have hPowGe : V + m ≤ (V + m) ^ n' := by
    simpa only [pow_one] using Nat.pow_le_pow_right hBasePos hn'
  have hNum : V ^ n < (V + m) ^ n' := Nat.lt_of_lt_of_le hLtBase hPowGe
  have hV_pos : (0 : Real) < (V : Real) := by exact_mod_cast (show 0 < V by omega)
  have hReal : ((V : Nat) : Real) ^ n < ((V + m : Nat) : Real) ^ n' := by
    exact_mod_cast hNum
  have hLog :
      Real.log (((V : Nat) : Real) ^ n) < Real.log (((V + m : Nat) : Real) ^ n') :=
    Real.log_lt_log (pow_pos hV_pos n) hReal
  rw [Real.log_pow, Real.log_pow] at hLog
  exact ⟨hNum, sub_pos.mpr hLog⟩

end ExtendedProp26Bloat

end Noetarium.Category.ProcessMining

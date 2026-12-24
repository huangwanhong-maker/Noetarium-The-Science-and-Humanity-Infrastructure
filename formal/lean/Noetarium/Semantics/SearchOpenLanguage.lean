import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Finset.Card
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Fintype.Card
import Mathlib.Data.List.Perm.Basic
import Mathlib.Data.Rat.Defs
import Mathlib.Data.Rat.Lemmas
import Mathlib.Tactic

/-!
# Noetarium.Semantics.SearchOpenLanguage

Faithful (`F2`) formalization of **Search-Oriented Self-Evolving Open Languages**
(Wave 5 Paper P17; ADR 0242):

1. **Depth-vs.-Branching Reversal (`2,047` vs. `69,905` nodes):**
   - Defines exact complete `b`-ary search-tree volume `treeNodes b d = ∑ k ∈ range (d + 1), b ^ k`.
   - Proves the exact geometric identity `(b - 1) * treeNodes b d = b ^ (d + 1) - 1`
     (`treeNodes_geom_formula`), strict depth monotonicity (`treeNodes_strictMono_depth`),
     a general branching-inflation reversal theorem (`branching_beats_depth_saving`), and the
     exact witness `treeNodes 2 10 = 2047 < 69905 = treeNodes 16 4`
     (`depth_branching_reversal_exact`, `34.15x` search-space inflation from cutting 6 levels of
     depth via raising branching `2 -> 16`).

2. **Exponential DAG-to-Tree Macro Expansion Blowup:**
   - Formalizes the `n`-stage duplicating macro chain (`m_0 = atom`, `m_{k+1} = pair m_k m_k`)
     and an explicit acyclic macro-definition telescope (`MacroDAG` / `dupDAG`).
   - Proves `expandedSize (macroChain n) = 2 ^ n` (`dag_to_tree_exponential_blowup`),
     exact AST node identity `totalAstNodes (macroChain n) = treeNodes 2 n = 2 ^ (n + 1) - 1`
     (`macroChain_ast_nodes_eq_binary_tree`), and exact linear-DAG (`n + 1`) vs. exponential-tree
     (`2 ^ n`) separation (`shared_dag_linear_vs_tree_exponential`).

3. **Typed Obligation-Telescope Branch Substitution Commutativity (`E(t[θ]) = E(t)[E(θ)]`):**
   - Formalizes intrinsically typed de Bruijn Tier-1 core terms (`CoreTerm`) and Tier-2 macro
     surface terms (`SurfTerm` with scoped `letMacro` and duplicating `dupBranch`) over typed
     obligation telescopes (`Ctx := List Ty`) with simultaneous typed substitutions.
   - Proves renaming naturality (`elab_ren_commute`), exact substitution commutativity
     `elab (substSurf θ t) = substCore (elabSubst θ) (elab t)` (`eval_subst_commute`),
     faithful Tier-1 retraction (`core_embed_retract`), and functorial substitution composition
     (`core_subst_comp`).

4. **Strict Four-Tag External Reply Firewall (`hint / cert / obs / attrib`):**
   - Formalizes external environment/oracle replies tagged with `ReplyTag := hint | cert | obs | attrib`
     and a two-tier search state separating immutable kernel theorems from abductive search priorities.
   - Proves exact Bool-to-Prop reflection (`kernelAdmitsBool_iff`), unforgeability of non-`cert`
     and checker-rejected replies (`unverified_hint_obs_never_admitted`), inductive stream soundness
     (`firewall_stream_soundness`), and lawful abductive priority updating by `obs` replies without
     kernel admission (`obs_lawfully_updates_abductive_priority`).

5. **Kraft--Chaitin Online Non-Starvation Theorem (`s_i + 2^{l_i} T_i`):**
   - Maps prefix-free binary codes `w : Fin n → List Bool` via least-significant-bit offsets
     `s_i = bitVal (w i) < 2 ^ l_i` into pairwise disjoint dyadic arithmetic progressions
     `t ≡ s_i (mod 2 ^ l_i)` (`dyadic_schedule_disjoint`).
   - Proves the finite Kraft inequality (`kraft_sum_le_one`), a constructive online Kraft--Chaitin
     prefix-code allocator handling arbitrary unsorted length streams with Kraft sum `≤ 1`
     (`kraft_online_prefix_feasible`), exact non-starvation wait and slot-count bounds for both
     initial prefixes `Finset.range (2 ^ l_i * k)` and arbitrary shifted windows
     `Finset.Ico t₀ (t₀ + 2 ^ l_i * k)` (`kraft_nonstarvation_wait_bound`), and the end-to-end
     online non-starvation theorem (`kraft_chaitin_online_nonstarvation`).
-/

open scoped BigOperators

namespace Noetarium.Semantics.SearchOpenLanguage

/-! ## Section 1: Depth-vs.-Branching Reversal -/

section DepthBranching

/-- Exact node count of a complete `b`-ary search tree of depth `d` (levels `0, 1, ..., d`). -/
def treeNodes (b d : Nat) : Nat :=
  ∑ k ∈ Finset.range (d + 1), b ^ k

lemma treeNodes_zero (b : Nat) : treeNodes b 0 = 1 := by
  simp [treeNodes]

lemma treeNodes_succ (b d : Nat) : treeNodes b (d + 1) = treeNodes b d + b ^ (d + 1) := by
  simp [treeNodes, Finset.sum_range_succ]

/-- **Theorem 1 (Exact Geometric Tree-Volume Identity):**
    For all branching factors `b` and depths `d`, `(b - 1) * treeNodes b d = b ^ (d + 1) - 1`. -/
theorem treeNodes_geom_formula (b d : Nat) :
    (b - 1) * treeNodes b d = b ^ (d + 1) - 1 := by
  induction d with
  | zero =>
      simp [treeNodes]
  | succ d ih =>
      rw [treeNodes_succ, Nat.mul_add, ih]
      cases b with
      | zero =>
          simp
      | succ m =>
          have h1 : 1 ≤ (m + 1) ^ (d + 1) := Nat.one_le_pow _ _ (Nat.succ_pos m)
          have h2 : (m + 1) ^ (d + 1 + 1) = (m + 1) ^ (d + 1) + m * (m + 1) ^ (d + 1) := by
            rw [pow_succ']
            ring
          simp only [Nat.add_sub_cancel]
          omega

/-- **Theorem 2 (Strict Monotonicity in Depth):**
    For every positive branching factor `b ≥ 1`, increasing search depth strictly increases
    the number of complete tree nodes. -/
theorem treeNodes_strictMono_depth (b : Nat) (hb : 1 ≤ b) :
    StrictMono (treeNodes b) := by
  refine strictMono_nat_of_lt_succ ?_
  intro d
  rw [treeNodes_succ]
  have hpos : 0 < b ^ (d + 1) := Nat.pow_pos (Nat.lt_of_lt_of_le Nat.zero_lt_one hb)
  omega

/-- **Theorem 3 (General Branching-Inflation Reversal):**
    Whenever an unfiltered macro expansion raises branching from `b ≥ 2` to `b' ≥ 1` while
    reducing depth from `d` to `d'` such that `b ^ (d + 1) ≤ b' ^ d'`, the shallower
    high-branching tree strictly contains more search nodes than the deeper low-branching tree. -/
theorem branching_beats_depth_saving (b d b' d' : Nat)
    (hb : 2 ≤ b) (hDom : b ^ (d + 1) ≤ b' ^ d') :
    treeNodes b d < treeNodes b' d' := by
  have hgeom := treeNodes_geom_formula b d
  have hb1 : 1 ≤ b - 1 := by omega
  have hle : treeNodes b d ≤ (b - 1) * treeNodes b d := by
    calc
      treeNodes b d = 1 * treeNodes b d := (Nat.one_mul _).symm
      _ ≤ (b - 1) * treeNodes b d := Nat.mul_le_mul_right _ hb1
  have hpow : 1 ≤ b ^ (d + 1) := Nat.one_le_pow _ _ (by omega)
  have hlt : treeNodes b d < b ^ (d + 1) := by omega
  have hleaf : b' ^ d' ≤ treeNodes b' d' := by
    unfold treeNodes
    exact Finset.single_le_sum (fun _ _ => Nat.zero_le _) (Finset.mem_range.mpr (Nat.lt_succ_self d'))
  omega

/-- **Theorem 4 (Exact Depth-vs.-Branching Reversal Witness: `2,047` vs. `69,905`):**
    Cutting search depth by 6 levels (`d = 10 -> 4`) by inflating branching (`b = 2 -> 16`)
    expands the complete search tree from `2,047` nodes to `69,905` nodes (a `34.15x` blowup,
    strictly between `34x` and `35x`). -/
theorem depth_branching_reversal_exact :
    treeNodes 2 10 = 2047 ∧
    treeNodes 16 4 = 69905 ∧
    treeNodes 2 10 < treeNodes 16 4 ∧
    34 * treeNodes 2 10 < treeNodes 16 4 ∧
    treeNodes 16 4 < 35 * treeNodes 2 10 := by
  have h2 : treeNodes 2 10 = 2047 := by
    decide
  have h16 : treeNodes 16 4 = 69905 := by
    decide
  refine ⟨h2, h16, ?_, ?_, ?_⟩ <;> omega

end DepthBranching

/-! ## Section 2: Exponential DAG-to-Tree Macro Expansion Blowup -/

section MacroExpansionBlowup

/-- Unshared syntax tree produced by eagerly expanding a macro term. -/
inductive MacroTree where
  | atom : MacroTree
  | pair : MacroTree → MacroTree → MacroTree
  deriving DecidableEq, Repr

/-- The `n`-stage duplicating macro chain: `m_0 = atom`, `m_{k+1} = pair m_k m_k`. -/
def macroChain : Nat → MacroTree
  | 0 => .atom
  | k + 1 => .pair (macroChain k) (macroChain k)

/-- Leaf-level expanded size of a macro tree (each atom contributes `1`; pairs sum). -/
def expandedSize : MacroTree → Nat
  | .atom => 1
  | .pair l r => expandedSize l + expandedSize r

/-- Total AST node count of a macro tree (atoms plus internal pair nodes). -/
def totalAstNodes : MacroTree → Nat
  | .atom => 1
  | .pair l r => 1 + totalAstNodes l + totalAstNodes r

/-- **Theorem 5 (Exponential DAG-to-Tree Macro Expansion Blowup):**
    Eager tree expansion of the `n`-stage duplicating macro chain yields exact leaf size `2 ^ n`. -/
theorem dag_to_tree_exponential_blowup (n : Nat) :
    expandedSize (macroChain n) = 2 ^ n := by
  induction n with
  | zero => rfl
  | succ k ih =>
      simp [macroChain, expandedSize, ih, pow_succ']
      ring

/-- **Theorem 6 (Exact AST Volume of the Duplicating Macro Chain):**
    Total AST nodes of `macroChain n` equal the complete binary tree volume `treeNodes 2 n`
    and `2 ^ (n + 1) - 1`. -/
theorem macroChain_ast_nodes_eq_binary_tree (n : Nat) :
    totalAstNodes (macroChain n) = treeNodes 2 n ∧
    totalAstNodes (macroChain n) = 2 ^ (n + 1) - 1 := by
  have hpow : totalAstNodes (macroChain n) = 2 ^ (n + 1) - 1 := by
    induction n with
    | zero => rfl
    | succ k ih =>
        simp only [macroChain, totalAstNodes, ih]
        have h1 : 1 ≤ 2 ^ (k + 1) := Nat.one_le_pow _ _ (by decide)
        have h2 : 2 ^ (k + 2) = 2 ^ (k + 1) + 2 ^ (k + 1) := by
          rw [pow_succ']
          ring
        omega
  have htree : treeNodes 2 n = 2 ^ (n + 1) - 1 := by
    have hg := treeNodes_geom_formula 2 n
    simpa using hg
  exact ⟨hpow.trans htree.symm, hpow⟩

/-- One node in an explicit structure-sharing macro DAG telescope.
    Each `pair i j` references two earlier definitions by relative De Bruijn offset. -/
inductive DAGNode where
  | atom : DAGNode
  | pair (left right : Nat) : DAGNode
  deriving DecidableEq, Repr

/-- Evaluate a macro-definition telescope (newest definition at head) into its list of
    unfolded syntax trees. -/
def evalTelescope : List DAGNode → List MacroTree
  | [] => []
  | node :: rest =>
      let env := evalTelescope rest
      let t := match node with
        | .atom => MacroTree.atom
        | .pair i j => MacroTree.pair (env.getD i .atom) (env.getD j .atom)
      t :: env

/-- Root syntax tree denoted by a macro DAG telescope. -/
def evalDAGRoot (dag : List DAGNode) : MacroTree :=
  (evalTelescope dag).headD .atom

/-- Compact `n`-stage duplicating macro DAG: `n + 1` shared definitions where each stage
    duplicates the immediately preceding definition (`pair 0 0`). -/
def dupDAG : Nat → List DAGNode
  | 0 => [.atom]
  | k + 1 => .pair 0 0 :: dupDAG k

lemma dupDAG_length (n : Nat) : (dupDAG n).length = n + 1 := by
  induction n with
  | zero => rfl
  | succ k ih => simp [dupDAG, ih]

lemma evalTelescope_dupDAG_head (n : Nat) :
    ∃ env, evalTelescope (dupDAG n) = macroChain n :: env := by
  induction n with
  | zero =>
      exact ⟨[], rfl⟩
  | succ k ih =>
      rcases ih with ⟨env, henv⟩
      refine ⟨macroChain k :: env, ?_⟩
      simp [dupDAG, evalTelescope, henv, macroChain]

private lemma nat_succ_lt_two_pow (n : Nat) (hn : 2 ≤ n) : n + 1 < 2 ^ n := by
  induction n with
  | zero => omega
  | succ k ih =>
      cases k with
      | zero => omega
      | succ m =>
          cases m with
          | zero => decide
          | succ r =>
              have hstep : r + 2 + 1 < 2 ^ (r + 2) := ih (by omega)
              have hpow : 2 ^ (r + 3) = 2 ^ (r + 2) + 2 ^ (r + 2) := by
                rw [pow_succ']
                ring
              omega

/-- **Theorem 7 (Linear Shared DAG vs. Exponential Unshared Tree Separation):**
    `dupDAG n` requires exactly `n + 1` shared definitions, unfolds to `macroChain n` of
    expanded size `2 ^ n`, and is strictly smaller than its unshared expansion for all `n ≥ 2`. -/
theorem shared_dag_linear_vs_tree_exponential (n : Nat) :
    (dupDAG n).length = n + 1 ∧
    evalDAGRoot (dupDAG n) = macroChain n ∧
    expandedSize (evalDAGRoot (dupDAG n)) = 2 ^ n ∧
    (2 ≤ n → (dupDAG n).length < expandedSize (evalDAGRoot (dupDAG n))) := by
  have hroot : evalDAGRoot (dupDAG n) = macroChain n := by
    rcases evalTelescope_dupDAG_head n with ⟨env, henv⟩
    simp [evalDAGRoot, henv]
  have hexp : expandedSize (evalDAGRoot (dupDAG n)) = 2 ^ n := by
    rw [hroot, dag_to_tree_exponential_blowup]
  refine ⟨dupDAG_length n, hroot, hexp, ?_⟩
  intro hn
  rw [dupDAG_length, hexp]
  exact nat_succ_lt_two_pow n hn

end MacroExpansionBlowup

/-! ## Section 3: Typed Obligation-Telescope Branch Substitution Commutativity -/

section TypedObligationTelescope

/-- Simple types for obligation telescopes (base sorts, functions, and branch products). -/
inductive Ty where
  | base (id : Nat) : Ty
  | arr (dom cod : Ty) : Ty
  | prod (fst snd : Ty) : Ty
  deriving DecidableEq, Repr

/-- Typed obligation telescope (context of active hypotheses/obligations). -/
abbrev Ctx := List Ty

/-- Intrinsically well-typed de Bruijn variable pointing into an obligation telescope. -/
inductive Var : Ctx → Ty → Type where
  | vz {Γ : Ctx} {A : Ty} : Var (A :: Γ) A
  | vs {Γ : Ctx} {A B : Ty} : Var Γ A → Var (B :: Γ) A

/-- Tier-1 conservative core language over typed obligation telescopes. -/
inductive CoreTerm (Const : Ty → Type) : Ctx → Ty → Type where
  | var {Γ : Ctx} {A : Ty} : Var Γ A → CoreTerm Const Γ A
  | const {Γ : Ctx} {A : Ty} : Const A → CoreTerm Const Γ A
  | lam {Γ : Ctx} {A B : Ty} : CoreTerm Const (A :: Γ) B → CoreTerm Const Γ (.arr A B)
  | app {Γ : Ctx} {A B : Ty} : CoreTerm Const Γ (.arr A B) → CoreTerm Const Γ A → CoreTerm Const Γ B
  | pair {Γ : Ctx} {A B : Ty} : CoreTerm Const Γ A → CoreTerm Const Γ B → CoreTerm Const Γ (.prod A B)
  | fst {Γ : Ctx} {A B : Ty} : CoreTerm Const Γ (.prod A B) → CoreTerm Const Γ A
  | snd {Γ : Ctx} {A B : Ty} : CoreTerm Const Γ (.prod A B) → CoreTerm Const Γ B

/-- Tier-2 surface language extending Tier-1 core with typed local macro definitions
    (`letMacro`) and duplicating obligation-branch fanout (`dupBranch`). -/
inductive SurfTerm (Const : Ty → Type) : Ctx → Ty → Type where
  | var {Γ : Ctx} {A : Ty} : Var Γ A → SurfTerm Const Γ A
  | const {Γ : Ctx} {A : Ty} : Const A → SurfTerm Const Γ A
  | lam {Γ : Ctx} {A B : Ty} : SurfTerm Const (A :: Γ) B → SurfTerm Const Γ (.arr A B)
  | app {Γ : Ctx} {A B : Ty} : SurfTerm Const Γ (.arr A B) → SurfTerm Const Γ A → SurfTerm Const Γ B
  | pair {Γ : Ctx} {A B : Ty} : SurfTerm Const Γ A → SurfTerm Const Γ B → SurfTerm Const Γ (.prod A B)
  | fst {Γ : Ctx} {A B : Ty} : SurfTerm Const Γ (.prod A B) → SurfTerm Const Γ A
  | snd {Γ : Ctx} {A B : Ty} : SurfTerm Const Γ (.prod A B) → SurfTerm Const Γ B
  | letMacro {Γ : Ctx} {A B : Ty} : SurfTerm Const Γ A → SurfTerm Const (A :: Γ) B → SurfTerm Const Γ B
  | dupBranch {Γ : Ctx} {A : Ty} : SurfTerm Const Γ A → SurfTerm Const Γ (.prod A A)

/-- Context renaming between typed obligation telescopes. -/
abbrev Ren (Γ Δ : Ctx) := ∀ {A : Ty}, Var Γ A → Var Δ A

/-- Lift a renaming under a new telescope binder `B`. -/
def liftRen {Γ Δ : Ctx} {B : Ty} (ρ : Ren Γ Δ) : Ren (B :: Γ) (B :: Δ)
  | _, .vz => .vz
  | _, .vs v => .vs (ρ v)

/-- Rename free variables in a Tier-1 core term. -/
def renCore {Const : Ty → Type} {Γ Δ : Ctx} (ρ : Ren Γ Δ) :
    ∀ {A : Ty}, CoreTerm Const Γ A → CoreTerm Const Δ A
  | _, .var v => .var (ρ v)
  | _, .const c => .const c
  | _, .lam b => .lam (renCore (liftRen ρ) b)
  | _, .app f a => .app (renCore ρ f) (renCore ρ a)
  | _, .pair l r => .pair (renCore ρ l) (renCore ρ r)
  | _, .fst p => .fst (renCore ρ p)
  | _, .snd p => .snd (renCore ρ p)

/-- Rename free variables in a Tier-2 surface term. -/
def renSurf {Const : Ty → Type} {Γ Δ : Ctx} (ρ : Ren Γ Δ) :
    ∀ {A : Ty}, SurfTerm Const Γ A → SurfTerm Const Δ A
  | _, .var v => .var (ρ v)
  | _, .const c => .const c
  | _, .lam b => .lam (renSurf (liftRen ρ) b)
  | _, .app f a => .app (renSurf ρ f) (renSurf ρ a)
  | _, .pair l r => .pair (renSurf ρ l) (renSurf ρ r)
  | _, .fst p => .fst (renSurf ρ p)
  | _, .snd p => .snd (renSurf ρ p)
  | _, .letMacro d b => .letMacro (renSurf ρ d) (renSurf (liftRen ρ) b)
  | _, .dupBranch e => .dupBranch (renSurf ρ e)

/-- Simultaneous typed substitution in the Tier-1 core calculus. -/
abbrev CoreSubst (Const : Ty → Type) (Γ Δ : Ctx) :=
  ∀ {A : Ty}, Var Γ A → CoreTerm Const Δ A

/-- Simultaneous typed substitution in the Tier-2 surface calculus. -/
abbrev SurfSubst (Const : Ty → Type) (Γ Δ : Ctx) :=
  ∀ {A : Ty}, Var Γ A → SurfTerm Const Δ A

/-- Lift a Tier-1 substitution under a new telescope binder `B`. -/
def liftCoreSubst {Const : Ty → Type} {Γ Δ : Ctx} {B : Ty}
    (θ : CoreSubst Const Γ Δ) : CoreSubst Const (B :: Γ) (B :: Δ)
  | _, .vz => .var .vz
  | _, .vs v => renCore Var.vs (θ v)

/-- Lift a Tier-2 substitution under a new telescope binder `B`. -/
def liftSurfSubst {Const : Ty → Type} {Γ Δ : Ctx} {B : Ty}
    (θ : SurfSubst Const Γ Δ) : SurfSubst Const (B :: Γ) (B :: Δ)
  | _, .vz => .var .vz
  | _, .vs v => renSurf Var.vs (θ v)

/-- Apply a simultaneous typed substitution `θ` to a Tier-1 core term (`t[θ]`). -/
def substCore {Const : Ty → Type} {Γ Δ : Ctx} (θ : CoreSubst Const Γ Δ) :
    ∀ {A : Ty}, CoreTerm Const Γ A → CoreTerm Const Δ A
  | _, .var v => θ v
  | _, .const c => .const c
  | _, .lam b => .lam (substCore (liftCoreSubst θ) b)
  | _, .app f a => .app (substCore θ f) (substCore θ a)
  | _, .pair l r => .pair (substCore θ l) (substCore θ r)
  | _, .fst p => .fst (substCore θ p)
  | _, .snd p => .snd (substCore θ p)

/-- Apply a simultaneous typed substitution `θ` to a Tier-2 surface term (`t[θ]`). -/
def substSurf {Const : Ty → Type} {Γ Δ : Ctx} (θ : SurfSubst Const Γ Δ) :
    ∀ {A : Ty}, SurfTerm Const Γ A → SurfTerm Const Δ A
  | _, .var v => θ v
  | _, .const c => .const c
  | _, .lam b => .lam (substSurf (liftSurfSubst θ) b)
  | _, .app f a => .app (substSurf θ f) (substSurf θ a)
  | _, .pair l r => .pair (substSurf θ l) (substSurf θ r)
  | _, .fst p => .fst (substSurf θ p)
  | _, .snd p => .snd (substSurf θ p)
  | _, .letMacro d b => .letMacro (substSurf θ d) (substSurf (liftSurfSubst θ) b)
  | _, .dupBranch e => .dupBranch (substSurf θ e)

/-- Environment / macro-elaboration functor `E : SurfTerm → CoreTerm`, preserving types
    and obligation telescopes conservatively. -/
def elabTerm {Const : Ty → Type} : ∀ {Γ : Ctx} {A : Ty}, SurfTerm Const Γ A → CoreTerm Const Γ A
  | _, _, .var v => .var v
  | _, _, .const c => .const c
  | _, _, .lam b => .lam (elabTerm b)
  | _, _, .app f a => .app (elabTerm f) (elabTerm a)
  | _, _, .pair l r => .pair (elabTerm l) (elabTerm r)
  | _, _, .fst p => .fst (elabTerm p)
  | _, _, .snd p => .snd (elabTerm p)
  | _, _, .letMacro d b => .app (.lam (elabTerm b)) (elabTerm d)
  | _, _, .dupBranch e => .pair (elabTerm e) (elabTerm e)

/-- Action of the elaboration functor `E` on a surface substitution (`E(θ)`). -/
def elabSubst {Const : Ty → Type} {Γ Δ : Ctx}
    (θ : SurfSubst Const Γ Δ) : CoreSubst Const Γ Δ :=
  fun v => elabTerm (θ v)

/-- Faithful inclusion of Tier-1 core terms into the Tier-2 surface language. -/
def embedCore {Const : Ty → Type} : ∀ {Γ : Ctx} {A : Ty}, CoreTerm Const Γ A → SurfTerm Const Γ A
  | _, _, .var v => .var v
  | _, _, .const c => .const c
  | _, _, .lam b => .lam (embedCore b)
  | _, _, .app f a => .app (embedCore f) (embedCore a)
  | _, _, .pair l r => .pair (embedCore l) (embedCore r)
  | _, _, .fst p => .fst (embedCore p)
  | _, _, .snd p => .snd (embedCore p)

/-- **Theorem 8 (Renaming Naturality of Elaboration):**
    Macro elaboration `elabTerm` commutes identically with typed context renamings. -/
theorem elab_ren_commute {Const : Ty → Type} {Γ Δ : Ctx} {A : Ty}
    (ρ : Ren Γ Δ) (t : SurfTerm Const Γ A) :
    elabTerm (renSurf ρ t) = renCore ρ (elabTerm t) := by
  induction t generalizing Δ with
  | var v => rfl
  | const c => rfl
  | lam b ih => simp [renSurf, renCore, elabTerm, ih]
  | app f a ihf iha => simp [renSurf, renCore, elabTerm, ihf, iha]
  | pair l r ihl ihr => simp [renSurf, renCore, elabTerm, ihl, ihr]
  | fst p ih => simp [renSurf, renCore, elabTerm, ih]
  | snd p ih => simp [renSurf, renCore, elabTerm, ih]
  | letMacro d b ihd ihb => simp [renSurf, renCore, elabTerm, ihd, ihb]
  | dupBranch e ih => simp [renSurf, renCore, elabTerm, ih]

lemma elabSubst_lift {Const : Ty → Type} {Γ Δ : Ctx} {B : Ty}
    (θ : SurfSubst Const Γ Δ) :
    (fun {A} => elabSubst (liftSurfSubst (B := B) θ) (A := A)) =
      (fun {A} => liftCoreSubst (B := B) (elabSubst θ) (A := A)) := by
  funext A v
  cases v with
  | vz => rfl
  | vs v => exact elab_ren_commute Var.vs (θ v)

/-- **Theorem 9 (Typed Obligation-Telescope Branch Substitution Commutativity `E(t[θ]) = E(t)[E(θ)]`):**
    Elaborating a substituted surface term produces the exact same Tier-1 core term as
    applying the elaborated substitution to the elaborated term, guaranteeing that conservative
    core tactics never break under macro elaboration. -/
theorem eval_subst_commute {Const : Ty → Type} {Γ Δ : Ctx} {A : Ty}
    (θ : SurfSubst Const Γ Δ) (t : SurfTerm Const Γ A) :
    elabTerm (substSurf θ t) = substCore (elabSubst θ) (elabTerm t) := by
  induction t generalizing Δ with
  | var v => rfl
  | const c => rfl
  | lam b ih =>
      simp only [substSurf, substCore, elabTerm]
      rw [ih]
      exact congrArg (fun σ => CoreTerm.lam (substCore σ (elabTerm b))) (elabSubst_lift θ)
  | app f a ihf iha =>
      simp [substSurf, substCore, elabTerm, ihf, iha]
  | pair l r ihl ihr =>
      simp [substSurf, substCore, elabTerm, ihl, ihr]
  | fst p ih =>
      simp [substSurf, substCore, elabTerm, ih]
  | snd p ih =>
      simp [substSurf, substCore, elabTerm, ih]
  | letMacro d b ihd ihb =>
      simp only [substSurf, substCore, elabTerm]
      rw [ihd, ihb]
      exact congrArg (fun σ => CoreTerm.app (CoreTerm.lam (substCore σ (elabTerm b)))
        (substCore (elabSubst θ) (elabTerm d))) (elabSubst_lift θ)
  | dupBranch e ih =>
      simp [substSurf, substCore, elabTerm, ih]

/-- **Theorem 10 (Conservative Tier-1 Retraction):**
    Every Tier-1 core term embedded into the Tier-2 surface language elaborates identically
    to itself, preserving all existing Tier-1 proofs and tactics without distortion. -/
theorem core_embed_retract {Const : Ty → Type} {Γ : Ctx} {A : Ty}
    (c : CoreTerm Const Γ A) :
    elabTerm (embedCore c) = c := by
  induction c with
  | var v => rfl
  | const k => rfl
  | lam b ih => simp [embedCore, elabTerm, ih]
  | app f a ihf iha => simp [embedCore, elabTerm, ihf, iha]
  | pair l r ihl ihr => simp [embedCore, elabTerm, ihl, ihr]
  | fst p ih => simp [embedCore, elabTerm, ih]
  | snd p ih => simp [embedCore, elabTerm, ih]

private lemma liftRen_comp {Γ Δ Ξ : Ctx} {B : Ty} (ρ₁ : Ren Γ Δ) (ρ₂ : Ren Δ Ξ) :
    (fun {A} => liftRen (B := B) (fun v => ρ₂ (ρ₁ v)) (A := A)) =
      (fun {A} v => liftRen (B := B) ρ₂ (liftRen (B := B) ρ₁ (A := A) v)) := by
  funext A v
  cases v <;> rfl

private lemma renCore_comp {Const : Ty → Type} {Γ Δ Ξ : Ctx} {A : Ty}
    (ρ₁ : Ren Γ Δ) (ρ₂ : Ren Δ Ξ) (c : CoreTerm Const Γ A) :
    renCore ρ₂ (renCore ρ₁ c) = renCore (fun v => ρ₂ (ρ₁ v)) c := by
  induction c generalizing Δ Ξ with
  | var v => rfl
  | const k => rfl
  | lam b ih =>
      simp only [renCore]
      rw [ih]
      exact congrArg (fun ρ => CoreTerm.lam (renCore ρ b)) (liftRen_comp ρ₁ ρ₂).symm
  | app f a ihf iha => simp [renCore, ihf, iha]
  | pair l r ihl ihr => simp [renCore, ihl, ihr]
  | fst p ih => simp [renCore, ih]
  | snd p ih => simp [renCore, ih]

private lemma liftCoreSubst_renCore {Const : Ty → Type} {Γ Δ Ξ : Ctx} {B : Ty}
    (θ : CoreSubst Const Γ Δ) (ρ : Ren Δ Ξ) :
    (fun {A} => liftCoreSubst (B := B) (fun v => renCore ρ (θ v)) (A := A)) =
      (fun {A} v => renCore (liftRen (B := B) ρ) (liftCoreSubst (B := B) θ (A := A) v)) := by
  funext A v
  cases v with
  | vz => rfl
  | vs v =>
      simp only [liftCoreSubst]
      rw [renCore_comp, renCore_comp]
      rfl

private lemma renCore_substCore {Const : Ty → Type} {Γ Δ Ξ : Ctx} {A : Ty}
    (ρ : Ren Δ Ξ) (θ : CoreSubst Const Γ Δ) (c : CoreTerm Const Γ A) :
    renCore ρ (substCore θ c) = substCore (fun v => renCore ρ (θ v)) c := by
  induction c generalizing Δ Ξ with
  | var v => rfl
  | const k => rfl
  | lam b ih =>
      simp only [renCore, substCore]
      rw [ih]
      exact congrArg (fun σ => CoreTerm.lam (substCore σ b)) (liftCoreSubst_renCore θ ρ).symm
  | app f a ihf iha => simp [renCore, substCore, ihf, iha]
  | pair l r ihl ihr => simp [renCore, substCore, ihl, ihr]
  | fst p ih => simp [renCore, substCore, ih]
  | snd p ih => simp [renCore, substCore, ih]

private lemma liftCoreSubst_preRen {Const : Ty → Type} {Γ Δ Ξ : Ctx} {B : Ty}
    (ρ : Ren Γ Δ) (θ : CoreSubst Const Δ Ξ) :
    (fun {A} => liftCoreSubst (B := B) (fun v => θ (ρ v)) (A := A)) =
      (fun {A} v => liftCoreSubst (B := B) θ (liftRen (B := B) ρ (A := A) v)) := by
  funext A v
  cases v <;> rfl

private lemma substCore_renCore {Const : Ty → Type} {Γ Δ Ξ : Ctx} {A : Ty}
    (θ : CoreSubst Const Δ Ξ) (ρ : Ren Γ Δ) (c : CoreTerm Const Γ A) :
    substCore θ (renCore ρ c) = substCore (fun v => θ (ρ v)) c := by
  induction c generalizing Δ Ξ with
  | var v => rfl
  | const k => rfl
  | lam b ih =>
      simp only [renCore, substCore]
      rw [ih]
      exact congrArg (fun σ => CoreTerm.lam (substCore σ b)) (liftCoreSubst_preRen ρ θ).symm
  | app f a ihf iha => simp [renCore, substCore, ihf, iha]
  | pair l r ihl ihr => simp [renCore, substCore, ihl, ihr]
  | fst p ih => simp [renCore, substCore, ih]
  | snd p ih => simp [renCore, substCore, ih]

/-- Composition of simultaneous Tier-1 obligation-telescope substitutions. -/
def compCoreSubst {Const : Ty → Type} {Γ Δ Ξ : Ctx}
    (σ : CoreSubst Const Δ Ξ) (θ : CoreSubst Const Γ Δ) : CoreSubst Const Γ Ξ :=
  fun v => substCore σ (θ v)

private lemma liftCoreSubst_comp {Const : Ty → Type} {Γ Δ Ξ : Ctx} {B : Ty}
    (σ : CoreSubst Const Δ Ξ) (θ : CoreSubst Const Γ Δ) :
    (fun {A} => liftCoreSubst (B := B) (compCoreSubst σ θ) (A := A)) =
      (fun {A} => compCoreSubst (liftCoreSubst (B := B) σ) (liftCoreSubst (B := B) θ) (A := A)) := by
  funext A v
  cases v with
  | vz => rfl
  | vs v =>
      simp only [liftCoreSubst, compCoreSubst]
      rw [renCore_substCore, substCore_renCore]
      rfl

/-- **Theorem 11 (Functoriality of Typed Obligation-Telescope Substitution):**
    Simultaneous substitutions compose associatively on Tier-1 core terms, and any
    core tactic validity predicate `CoreValid` agrees across `elabTerm (t[θ])` and
    `(elabTerm t)[elabSubst θ]`. -/
theorem core_subst_comp {Const : Ty → Type} {Γ Δ Ξ : Ctx} {A : Ty}
    (σ : CoreSubst Const Δ Ξ) (θ : CoreSubst Const Γ Δ) (c : CoreTerm Const Γ A) :
    substCore σ (substCore θ c) = substCore (compCoreSubst σ θ) c := by
  induction c generalizing Δ Ξ with
  | var v => rfl
  | const k => rfl
  | lam b ih =>
      simp only [substCore]
      rw [ih]
      exact congrArg (fun τ => CoreTerm.lam (substCore τ b)) (liftCoreSubst_comp σ θ).symm
  | app f a ihf iha => simp [substCore, ihf, iha]
  | pair l r ihl ihr => simp [substCore, ihl, ihr]
  | fst p ih => simp [substCore, ih]
  | snd p ih => simp [substCore, ih]

end TypedObligationTelescope

/-! ## Section 4: Strict Four-Tag External Reply Firewall (`hint / cert / obs / attrib`) -/

section FourTagFirewall

/-- The four strict protocol tags partitioning external oracle/environment replies. -/
inductive ReplyTag where
  | hint
  | cert
  | obs
  | attrib
  deriving DecidableEq, Repr

/-- An external reply emitted by an untrusted solver, neural proposer, simulator, or instrument. -/
structure ExternalReply (Claim Proof Obs Attrib : Type*) where
  tag : ReplyTag
  claim : Claim
  proofPayload : Option Proof
  obsPayload : Option Obs
  attribPayload : Option Attrib

/-- Two-tier search-language state separating immutable Tier-1 kernel theorems from
    mutable Tier-2 abductive search priorities and observation logs. -/
structure TwoTierState (Claim Hyp Obs : Type*) where
  kernelTheorems : List Claim
  searchPriority : Hyp → Nat
  abductiveLog : List Obs

/-- Trusted kernel admission predicate: admits ONLY `cert` replies accompanied by a proof
    witness verified by the trusted kernel `checker`. -/
def kernelAdmits {Claim Proof Obs Attrib : Type*}
    (checker : Claim → Proof → Bool) (r : ExternalReply Claim Proof Obs Attrib) : Prop :=
  r.tag = .cert ∧ ∃ p, r.proofPayload = some p ∧ checker r.claim p = true

/-- Executable boolean firewall check matching `kernelAdmits`. -/
def kernelAdmitsBool {Claim Proof Obs Attrib : Type*}
    (checker : Claim → Proof → Bool) (r : ExternalReply Claim Proof Obs Attrib) : Bool :=
  match r.tag, r.proofPayload with
  | .cert, some p => checker r.claim p
  | _, _ => false

/-- Process one tagged external reply through the strict four-tag firewall:
    - `cert` with passing checker appends `r.claim` to `kernelTheorems`;
    - `obs` with observation payload leaves `kernelTheorems` untouched while updating
      `searchPriority` and `abductiveLog`;
    - `hint` and `attrib` (and any failing `cert`) leave `kernelTheorems` untouched. -/
def processReply {Claim Proof Obs Attrib Hyp : Type*}
    (checker : Claim → Proof → Bool)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (st : TwoTierState Claim Hyp Obs)
    (r : ExternalReply Claim Proof Obs Attrib) : TwoTierState Claim Hyp Obs :=
  match r.tag with
  | .cert =>
      match r.proofPayload with
      | some p =>
          if checker r.claim p = true then
            { st with kernelTheorems := r.claim :: st.kernelTheorems }
          else
            st
      | none => st
  | .obs =>
      match r.obsPayload with
      | some o =>
          { st with
            searchPriority := priorityUpdate o st.searchPriority
            abductiveLog := o :: st.abductiveLog }
      | none => st
  | .hint => st
  | .attrib => st

/-- Fold the firewall over an arbitrary stream of external replies. -/
def processStream {Claim Proof Obs Attrib Hyp : Type*}
    (checker : Claim → Proof → Bool)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (st : TwoTierState Claim Hyp Obs)
    (stream : List (ExternalReply Claim Proof Obs Attrib)) : TwoTierState Claim Hyp Obs :=
  stream.foldl (processReply checker priorityUpdate) st

/-- **Theorem 12 (Executable Firewall Reflection):**
    The boolean kernel admission check `kernelAdmitsBool` reflects the specification
    `kernelAdmits` exactly. -/
theorem kernelAdmitsBool_iff {Claim Proof Obs Attrib : Type*}
    (checker : Claim → Proof → Bool) (r : ExternalReply Claim Proof Obs Attrib) :
    kernelAdmitsBool checker r = true ↔ kernelAdmits checker r := by
  cases r with
  | mk tag claim proofPayload obsPayload attribPayload =>
      cases tag <;> cases proofPayload <;> simp [kernelAdmitsBool, kernelAdmits]

/-- **Theorem 13 (Strict Four-Tag Unforgeability):**
    Neither `hint`, `obs`, nor `attrib` replies (nor any `cert` reply lacking a passing
    checker witness) can ever be admitted by the kernel or mutate `kernelTheorems`. -/
theorem unverified_hint_obs_never_admitted {Claim Proof Obs Attrib Hyp : Type*}
    (checker : Claim → Proof → Bool)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (st : TwoTierState Claim Hyp Obs)
    (r : ExternalReply Claim Proof Obs Attrib) :
    (r.tag ≠ .cert →
      ¬ kernelAdmits checker r ∧
      (processReply checker priorityUpdate st r).kernelTheorems = st.kernelTheorems) ∧
    (r.tag = .hint → ¬ kernelAdmits checker r) ∧
    (r.tag = .obs → ¬ kernelAdmits checker r) ∧
    (r.tag = .attrib → ¬ kernelAdmits checker r) ∧
    (∀ p, r.proofPayload = some p → checker r.claim p = false →
      ¬ kernelAdmits checker r ∧
      (processReply checker priorityUpdate st r).kernelTheorems = st.kernelTheorems) := by
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · intro hne
    refine ⟨fun h => hne h.1, ?_⟩
    cases r with
    | mk tag claim proofPayload obsPayload attribPayload =>
        cases tag with
        | cert => exact absurd rfl hne
        | obs =>
            cases obsPayload <;> rfl
        | hint => rfl
        | attrib => rfl
  · intro htag h
    have : ReplyTag.hint = ReplyTag.cert := htag.symm.trans h.1
    cases this
  · intro htag h
    have : ReplyTag.obs = ReplyTag.cert := htag.symm.trans h.1
    cases this
  · intro htag h
    have : ReplyTag.attrib = ReplyTag.cert := htag.symm.trans h.1
    cases this
  · intro p hp hfail
    refine ⟨?_, ?_⟩
    · rintro ⟨_, p', hp', htrue⟩
      rw [hp] at hp'
      cases hp'
      rw [hfail] at htrue
      cases htrue
    · cases r with
      | mk tag claim proofPayload obsPayload attribPayload =>
          simp only at hp hfail
          subst hp
          cases tag with
          | cert => simp [processReply, hfail]
          | obs => cases obsPayload <;> rfl
          | hint => rfl
          | attrib => rfl

/-- **Theorem 14 (Stream-Level Kernel Soundness Invariant):**
    Across any finite stream of arbitrarily interleaved `hint`, `cert`, `obs`, and `attrib`
    replies, every newly admitted theorem in `kernelTheorems` is backed by a verified witness
    accepted by the trusted `checker`. -/
theorem firewall_stream_soundness {Claim Proof Obs Attrib Hyp : Type*}
    (checker : Claim → Proof → Bool)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (st : TwoTierState Claim Hyp Obs)
    (stream : List (ExternalReply Claim Proof Obs Attrib)) :
    ∀ c ∈ (processStream checker priorityUpdate st stream).kernelTheorems,
      c ∈ st.kernelTheorems ∨ ∃ p, checker c p = true := by
  induction stream generalizing st with
  | nil =>
      intro c hc
      exact Or.inl hc
  | cons r rs ih =>
      intro c hc
      simp only [processStream, List.foldl_cons] at hc
      have hstep := ih (processReply checker priorityUpdate st r) c hc
      rcases hstep with hprev | hcert
      · cases r with
        | mk tag claim proofPayload obsPayload attribPayload =>
            cases tag with
            | cert =>
                cases proofPayload with
                | none =>
                    exact Or.inl hprev
                | some p =>
                    simp only [processReply] at hprev
                    split_ifs at hprev with hchk
                    · simp only [List.mem_cons] at hprev
                      rcases hprev with rfl | hold
                      · exact Or.inr ⟨p, hchk⟩
                      · exact Or.inl hold
                    · exact Or.inl hprev
            | obs =>
                cases obsPayload <;> exact Or.inl hprev
            | hint =>
                exact Or.inl hprev
            | attrib =>
                exact Or.inl hprev
      · exact Or.inr hcert

/-- **Theorem 15 (Lawful Abductive Priority Updating Without Kernel Forgery):**
    (1) Every `obs` reply carrying an observation `o` leaves `kernelTheorems` strictly invariant
    while recording `o` in `abductiveLog` and applying `priorityUpdate o` to `searchPriority`.
    (2) Explicitly, there exists a concrete `obs` transition that strictly boosts an abductive
    hypothesis priority (`1 -> 5`) while adding zero theorems to the kernel. -/
theorem obs_lawfully_updates_abductive_priority :
    (∀ {Claim Proof Obs Attrib Hyp : Type*}
        (checker : Claim → Proof → Bool)
        (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
        (st : TwoTierState Claim Hyp Obs)
        (r : ExternalReply Claim Proof Obs Attrib) (o : Obs),
        r.tag = .obs → r.obsPayload = some o →
        let st' := processReply checker priorityUpdate st r
        st'.kernelTheorems = st.kernelTheorems ∧
        st'.abductiveLog = o :: st.abductiveLog ∧
        st'.searchPriority = priorityUpdate o st.searchPriority) ∧
    (∃ (st : TwoTierState Nat Nat Nat)
        (r : ExternalReply Nat Nat Nat Nat)
        (priorityUpdate : Nat → (Nat → Nat) → (Nat → Nat)),
        let st' := processReply (fun _ _ => false) priorityUpdate st r
        st'.kernelTheorems = [] ∧
        st.searchPriority 0 = 1 ∧
        st'.searchPriority 0 = 5 ∧
        st.searchPriority 0 < st'.searchPriority 0) := by
  constructor
  · intro Claim Proof Obs Attrib Hyp checker priorityUpdate st r o htag hobs
    cases r with
    | mk tag claim proofPayload obsPayload attribPayload =>
        simp only at htag hobs
        subst htag
        subst hobs
        exact ⟨rfl, rfl, rfl⟩
  · refine ⟨⟨[], fun _ => 1, []⟩, ⟨.obs, 42, none, some 4, none⟩,
      fun o f h => if h = 0 then f h + o else f h, ?_⟩
    decide

end FourTagFirewall

/-! ## Section 5: Kraft--Chaitin Online Non-Starvation Theorem (`s_i + 2^{l_i} T_i`) -/

section KraftChaitinScheduler

/-- Least-significant-bit-first natural value of a binary code word.
    For `w = [b₀, b₁, ..., b_{l-1}]`, `bitVal w = ∑ r, (if b_r then 2^r else 0) < 2 ^ l`. -/
def bitVal : List Bool → Nat
  | [] => 0
  | b :: bs => (if b then 1 else 0) + 2 * bitVal bs

lemma bitVal_lt_pow (w : List Bool) : bitVal w < 2 ^ w.length := by
  induction w with
  | nil => decide
  | cons b bs ih =>
      simp only [bitVal, List.length_cons, pow_succ']
      cases b <;> simp <;> omega

lemma bitVal_append (u v : List Bool) :
    bitVal (u ++ v) = bitVal u + 2 ^ u.length * bitVal v := by
  induction u with
  | nil => simp [bitVal]
  | cons b us ih =>
      simp only [List.cons_append, bitVal, List.length_cons, ih, pow_succ']
      ring

lemma bitVal_mod_take (w : List Bool) (k : Nat) (hk : k ≤ w.length) :
    bitVal w % 2 ^ k = bitVal (w.take k) := by
  have hsplit : w = w.take k ++ w.drop k := (List.take_append_drop k w).symm
  have hlen : (w.take k).length = k := List.length_take_of_le hk
  have hlt : bitVal (w.take k) < 2 ^ k := by
    simpa [hlen] using bitVal_lt_pow (w.take k)
  conv_lhs => rw [hsplit]
  rw [bitVal_append, hlen, Nat.add_mul_mod_self_left, Nat.mod_eq_of_lt hlt]

lemma bitVal_injective_same_length (u v : List Bool)
    (hlen : u.length = v.length) (hval : bitVal u = bitVal v) : u = v := by
  induction u generalizing v with
  | nil =>
      cases v with
      | nil => rfl
      | cons _ _ => simp at hlen
  | cons b₁ us ih =>
      cases v with
      | nil => simp at hlen
      | cons b₂ vs =>
          simp only [List.length_cons, Nat.succ.injEq] at hlen
          simp only [bitVal] at hval
          cases b₁ <;> cases b₂ <;> simp at hval
          · exact congrArg (List.cons false) (ih vs hlen hval)
          · omega
          · omega
          · exact congrArg (List.cons true) (ih vs hlen hval)

/-- A finite family of binary branch codes is prefix-free when no distinct branch's code
    is a prefix of another's. -/
def PrefixFree {n : Nat} (w : Fin n → List Bool) : Prop :=
  ∀ i j : Fin n, i ≠ j → ¬ (w i <+: w j)

/-- **Theorem 16 (Disjointness of Prefix-Free Dyadic Arithmetic Progressions):**
    Mapping each branch `i` to the dyadic residue class `t ≡ bitVal (w i) (mod 2 ^ |w i|)`
    is strictly collision-free whenever `w` is prefix-free. -/
theorem dyadic_schedule_disjoint {n : Nat} (w : Fin n → List Bool) (hpf : PrefixFree w)
    (i j : Fin n) (t : Nat)
    (hi : t % 2 ^ (w i).length = bitVal (w i))
    (hj : t % 2 ^ (w j).length = bitVal (w j)) :
    i = j := by
  by_contra hij
  rcases le_total (w i).length (w j).length with hle | hle
  · have hdvd : 2 ^ (w i).length ∣ 2 ^ (w j).length := Nat.pow_dvd_pow 2 hle
    have hmod : bitVal (w j) % 2 ^ (w i).length = bitVal (w i) := by
      rw [← hj, Nat.mod_mod_of_dvd t hdvd, hi]
    rw [bitVal_mod_take (w j) (w i).length hle] at hmod
    have hlen : ((w j).take (w i).length).length = (w i).length := List.length_take_of_le hle
    have heq : (w j).take (w i).length = w i :=
      bitVal_injective_same_length _ _ hlen hmod
    have hpre : w i <+: w j := heq ▸ List.take_prefix (w i).length (w j)
    exact hpf i j hij hpre
  · have hdvd : 2 ^ (w j).length ∣ 2 ^ (w i).length := Nat.pow_dvd_pow 2 hle
    have hmod : bitVal (w i) % 2 ^ (w j).length = bitVal (w j) := by
      rw [← hi, Nat.mod_mod_of_dvd t hdvd, hj]
    rw [bitVal_mod_take (w i) (w j).length hle] at hmod
    have hlen : ((w i).take (w j).length).length = (w j).length := List.length_take_of_le hle
    have heq : (w i).take (w j).length = w j :=
      bitVal_injective_same_length _ _ hlen hmod
    have hpre : w j <+: w i := heq ▸ List.take_prefix (w j).length (w i)
    exact hpf j i (Ne.symm hij) hpre

/-- Fair online dyadic round-robin scheduler induced by a prefix-free code family `w`.
    At tick `t`, executes the unique branch `i` satisfying `t % 2 ^ |w i| = bitVal (w i)`. -/
def dyadicSched {n : Nat} (w : Fin n → List Bool) (t : Nat) : Option (Fin n) :=
  (List.finRange n).find? (fun i => decide (t % 2 ^ (w i).length = bitVal (w i)))

lemma dyadicSched_eq_some_iff {n : Nat} (w : Fin n → List Bool) (hpf : PrefixFree w)
    (t : Nat) (i : Fin n) :
    dyadicSched w t = some i ↔ t % 2 ^ (w i).length = bitVal (w i) := by
  constructor
  · intro h
    have hpred := List.find?_some h
    exact of_decide_eq_true hpred
  · intro hmod
    unfold dyadicSched
    cases hfind : (List.finRange n).find? (fun j => decide (t % 2 ^ (w j).length = bitVal (w j))) with
    | none =>
        have hnone := List.find?_eq_none.mp hfind i (List.mem_finRange i)
        simp [hmod] at hnone
    | some j =>
        have hj : t % 2 ^ (w j).length = bitVal (w j) :=
          of_decide_eq_true
            (List.find?_some (p := fun k => decide (t % 2 ^ (w k).length = bitVal (w k))) hfind)
        have heq : j = i := dyadic_schedule_disjoint w hpf j i t hj hmod
        rw [heq]

lemma dyadicSched_exact_count {n : Nat} (w : Fin n → List Bool) (hpf : PrefixFree w)
    (i : Fin n) (k : Nat) :
    ((Finset.range (2 ^ (w i).length * k)).filter (fun t => dyadicSched w t = some i)).card = k := by
  set l := (w i).length
  set s := bitVal (w i)
  have hs : s < 2 ^ l := bitVal_lt_pow (w i)
  have hpos : 0 < 2 ^ l := Nat.pow_pos (by decide)
  let f : Nat → Nat := fun m => s + 2 ^ l * m
  have hinj : Function.Injective f := by
    intro a b hab
    dsimp [f] at hab
    have hmul : 2 ^ l * a = 2 ^ l * b := by omega
    exact Nat.eq_of_mul_eq_mul_left hpos hmul
  have hset : (Finset.range (2 ^ l * k)).filter (fun t => dyadicSched w t = some i) =
      (Finset.range k).image f := by
    ext t
    simp only [Finset.mem_filter, Finset.mem_range, Finset.mem_image,
      dyadicSched_eq_some_iff w hpf]
    constructor
    · rintro ⟨ht, hmod⟩
      change t % 2 ^ l = s at hmod
      refine ⟨t / 2 ^ l, ?_, ?_⟩
      · have hdiv : 2 ^ l * (t / 2 ^ l) ≤ t := Nat.mul_div_le t (2 ^ l)
        nlinarith
      · dsimp [f]
        have hdm := Nat.div_add_mod t (2 ^ l)
        omega
    · rintro ⟨m, hm, rfl⟩
      dsimp [f]
      constructor
      · have hm1 : m + 1 ≤ k := hm
        have hmul : 2 ^ l * (m + 1) ≤ 2 ^ l * k := Nat.mul_le_mul_left (2 ^ l) hm1
        rw [Nat.mul_add, Nat.mul_one] at hmul
        omega
      · rw [Nat.add_mul_mod_self_left, Nat.mod_eq_of_lt hs]
  rw [hset, Finset.card_image_of_injective _ hinj, Finset.card_range]

/-- **Theorem 17 (Finite Kraft Inequality `∑ 2^{-l_i} ≤ 1`):**
    Every prefix-free binary branch code family `w : Fin n → List Bool` satisfies the exact
    finite Kraft bound `∑ i, (1 : Rat) / (2 ^ (w i).length) ≤ 1`. -/
theorem kraft_sum_le_one {n : Nat} (w : Fin n → List Bool) (hpf : PrefixFree w) :
    (∑ i : Fin n, (1 : Rat) / (2 ^ (w i).length : Rat)) ≤ 1 := by
  let M : Nat := Finset.univ.sup (fun i : Fin n => (w i).length)
  let S : Fin n → Finset Nat :=
    fun i => (Finset.range (2 ^ M)).filter (fun t => dyadicSched w t = some i)
  have hcard : ∀ i : Fin n, (S i).card = 2 ^ (M - (w i).length) := by
    intro i
    have hle : (w i).length ≤ M := Finset.le_sup (f := fun j : Fin n => (w j).length) (Finset.mem_univ i)
    have hpow : 2 ^ M = 2 ^ (w i).length * 2 ^ (M - (w i).length) := by
      rw [← pow_add, Nat.add_sub_of_le hle]
    dsimp [S]
    rw [hpow]
    exact dyadicSched_exact_count w hpf i (2 ^ (M - (w i).length))
  have hdisj : Set.PairwiseDisjoint (Finset.univ : Finset (Fin n)) S := by
    intro i _ j _ hij
    change Disjoint (S i) (S j)
    rw [Finset.disjoint_left]
    intro t hti htj
    simp only [S, Finset.mem_filter] at hti htj
    have : some i = some j := hti.2.symm.trans htj.2
    exact hij (Option.some.inj this)
  have hsub : Finset.univ.biUnion S ⊆ Finset.range (2 ^ M) := by
    intro t ht
    rcases Finset.mem_biUnion.mp ht with ⟨i, _, hti⟩
    exact (Finset.mem_filter.mp hti).1
  have hnat : (∑ i : Fin n, 2 ^ (M - (w i).length)) ≤ 2 ^ M := by
    calc
      (∑ i : Fin n, 2 ^ (M - (w i).length))
          = ∑ i : Fin n, (S i).card := Finset.sum_congr rfl (fun i _ => (hcard i).symm)
      _ = (Finset.univ.biUnion S).card := (Finset.card_biUnion hdisj).symm
      _ ≤ (Finset.range (2 ^ M)).card := Finset.card_le_card hsub
      _ = 2 ^ M := Finset.card_range (2 ^ M)
  have hposM : (0 : Rat) < (2 ^ M : Rat) := by positivity
  have hrat : (∑ i : Fin n, (2 ^ (M - (w i).length) : Rat)) ≤ (2 ^ M : Rat) := by
    exact_mod_cast hnat
  have hdiv : (∑ i : Fin n, (2 ^ (M - (w i).length) : Rat)) / (2 ^ M : Rat) ≤ 1 := by
    rw [div_le_one hposM]
    exact hrat
  rw [Finset.sum_div] at hdiv
  refine le_trans (le_of_eq ?_) hdiv
  refine Finset.sum_congr rfl ?_
  intro i _
  have hle : (w i).length ≤ M := Finset.le_sup (f := fun j : Fin n => (w j).length) (Finset.mem_univ i)
  have hpowR : (2 ^ M : Rat) = (2 ^ (w i).length : Rat) * (2 ^ (M - (w i).length) : Rat) := by
    rw [← pow_add, Nat.add_sub_of_le hle]
  have hp1 : (2 ^ (w i).length : Rat) ≠ 0 := by positivity
  have hp2 : (2 ^ (M - (w i).length) : Rat) ≠ 0 := by positivity
  rw [hpowR]
  field_simp [hp1, hp2]

/-- Dyadic Kraft weight `2^{-l}` over `Rat`. -/
def codeWeight (l : Nat) : Rat :=
  (1 : Rat) / (2 ^ l : Rat)

lemma codeWeight_pos (l : Nat) : (0 : Rat) < codeWeight l := by
  unfold codeWeight
  positivity

lemma codeWeight_succ_add (l : Nat) :
    codeWeight (l + 1) + codeWeight (l + 1) = codeWeight l := by
  unfold codeWeight
  have h1 : (2 ^ l : Rat) ≠ 0 := by positivity
  rw [pow_succ']
  field_simp [h1]
  ring

/-- Sum of Kraft weights of a list of requested code lengths. -/
def listKraftSum (ls : List Nat) : Rat :=
  (ls.map codeWeight).sum

/-- Sum of Kraft weights of a list of binary code words. -/
def wordsKraftSum (ws : List (List Bool)) : Rat :=
  (ws.map (fun w => codeWeight w.length)).sum

lemma wordsKraftSum_append (u v : List (List Bool)) :
    wordsKraftSum (u ++ v) = wordsKraftSum u + wordsKraftSum v := by
  simp [wordsKraftSum, List.map_append, List.sum_append]

lemma wordsKraftSum_perm {u v : List (List Bool)} (h : u.Perm v) :
    wordsKraftSum u = wordsKraftSum v := by
  unfold wordsKraftSum
  exact (h.map (fun w => codeWeight w.length)).sum_eq

private lemma geom_tail_sum (l m : Nat) :
    (∑ k ∈ Finset.Ico (l + 1) (l + 1 + m), codeWeight k) + codeWeight (l + m) =
      codeWeight l := by
  induction m with
  | zero =>
      simp
  | succ m ih =>
      have hle : l + 1 ≤ l + 1 + m := Nat.le_add_right _ _
      have hinc : l + 1 + (m + 1) = (l + 1 + m) + 1 := by omega
      rw [hinc, Finset.sum_Ico_succ_top hle]
      have hidx : l + (m + 1) = l + 1 + m := by omega
      rw [hidx, add_assoc]
      have hmerge : codeWeight (l + 1 + m) + codeWeight (l + 1 + m) = codeWeight (l + m) := by
        have hstep : l + 1 + m = (l + m) + 1 := by omega
        rw [hstep, codeWeight_succ_add]
      rw [hmerge]
      exact ih

private lemma sum_distinct_gt_lt (ls : List Nat) (l : Nat)
    (hnodup : ls.Nodup) (hgt : ∀ x ∈ ls, l < x) :
    listKraftSum ls < codeWeight l := by
  have hsum : listKraftSum ls = ∑ k ∈ ls.toFinset, codeWeight k := by
    unfold listKraftSum
    induction ls with
    | nil => simp
    | cons a as ih =>
        rw [List.nodup_cons] at hnodup
        rw [List.toFinset_cons, Finset.sum_insert (by simp [hnodup.1])]
        simp only [List.map_cons, List.sum_cons]
        rw [ih hnodup.2 (fun x hx => hgt x (List.mem_cons_of_mem a hx))]
  rw [hsum]
  let S := ls.toFinset
  let m : Nat := S.sup id + 1
  have hsub : S ⊆ Finset.Ico (l + 1) (l + 1 + m) := by
    intro k hk
    have hmem : k ∈ ls := List.mem_toFinset.mp hk
    have h1 : l + 1 ≤ k := hgt k hmem
    have h2 : k ≤ S.sup id := Finset.le_sup (f := id) hk
    exact Finset.mem_Ico.mpr ⟨h1, by omega⟩
  have hle : (∑ k ∈ S, codeWeight k) ≤ ∑ k ∈ Finset.Ico (l + 1) (l + 1 + m), codeWeight k :=
    Finset.sum_le_sum_of_subset_of_nonneg hsub (fun k _ _ => le_of_lt (codeWeight_pos k))
  have hgeom := geom_tail_sum l m
  have hpos : (0 : Rat) < codeWeight (l + m) := codeWeight_pos (l + m)
  linarith

/-- Extract from `free` the code word of maximum length `≤ l`, returning `(chosen, rest)`. -/
def extractMaxLe (l : Nat) : List (List Bool) → Option (List Bool × List (List Bool))
  | [] => none
  | w :: ws =>
      match extractMaxLe l ws with
      | none =>
          if w.length ≤ l then some (w, ws) else none
      | some (best, rest) =>
          if w.length ≤ l ∧ best.length < w.length then
            some (w, best :: rest)
          else
            some (best, w :: rest)

private lemma extractMaxLe_exists (l : Nat) (free : List (List Bool))
    (hex : ∃ w ∈ free, w.length ≤ l) :
    ∃ best rest, extractMaxLe l free = some (best, rest) := by
  induction free with
  | nil =>
      rcases hex with ⟨w, hw, _⟩
      cases hw
  | cons w ws ih =>
      simp only [extractMaxLe]
      cases hrec : extractMaxLe l ws with
      | none =>
          have hno : ¬ ∃ u ∈ ws, u.length ≤ l := by
            intro h
            rcases ih h with ⟨b, r, hbr⟩
            rw [hrec] at hbr
            cases hbr
          rcases hex with ⟨u, hu, hule⟩
          simp only [List.mem_cons] at hu
          rcases hu with rfl | hmem
          · exact ⟨u, ws, by simp [hule]⟩
          · exact absurd ⟨u, hmem, hule⟩ hno
      | some br =>
          rcases br with ⟨best, rest⟩
          dsimp only
          split_ifs
          · exact ⟨w, best :: rest, rfl⟩
          · exact ⟨best, w :: rest, rfl⟩

private lemma extractMaxLe_spec (l : Nat) (free : List (List Bool))
    {best : List Bool} {rest : List (List Bool)}
    (heq : extractMaxLe l free = some (best, rest)) :
    best.length ≤ l ∧
    free.Perm (best :: rest) ∧
    (∀ u ∈ rest, u.length ≤ l → u.length ≤ best.length) := by
  induction free generalizing best rest with
  | nil =>
      simp [extractMaxLe] at heq
  | cons w ws ih =>
      simp only [extractMaxLe] at heq
      cases hrec : extractMaxLe l ws with
      | none =>
          rw [hrec] at heq
          dsimp only at heq
          split_ifs at heq with hw
          injection heq with hpair
          injection hpair with h1 h2
          subst h1
          subst h2
          refine ⟨hw, List.Perm.refl _, ?_⟩
          intro u hu hule
          exfalso
          rcases extractMaxLe_exists l ws ⟨u, hu, hule⟩ with ⟨b, r, hbr⟩
          rw [hrec] at hbr
          cases hbr
      | some br =>
          rcases br with ⟨b, r⟩
          rw [hrec] at heq
          dsimp only at heq
          rcases ih hrec with ⟨hble, hperm, hmax⟩
          split_ifs at heq with hcond
          · injection heq with hpair
            injection hpair with h1 h2
            subst h1
            subst h2
            refine ⟨hcond.1, List.Perm.cons w hperm, ?_⟩
            intro u hu hule
            simp only [List.mem_cons] at hu
            rcases hu with rfl | hmem
            · omega
            · exact le_trans (hmax u hmem hule) (le_of_lt hcond.2)
          · injection heq with hpair
            injection hpair with h1 h2
            subst h1
            subst h2
            have hperm' : (w :: ws).Perm (b :: w :: r) :=
              (List.Perm.cons w hperm).trans (List.Perm.swap b w r)
            refine ⟨hble, hperm', ?_⟩
            intro u hu hule
            simp only [List.mem_cons] at hu
            rcases hu with rfl | hmem
            · omega
            · exact hmax u hmem hule

/-- Split a free dyadic prefix `w` down `d` levels into `(target, siblings)`,
    where `target` has length `w.length + d` and `siblings` are the `d` unused right
    sub-blocks of lengths `w.length + 1, ..., w.length + d`. -/
def splitPrefix : List Bool → Nat → List Bool × List (List Bool)
  | w, 0 => (w, [])
  | w, d + 1 =>
      let (target, sibs) := splitPrefix (w ++ [false]) d
      (target, (w ++ [true]) :: sibs)

private lemma prefix_or_prefix_of_prefix {u v w : List Bool}
    (hu : u <+: w) (hv : v <+: w) : u <+: v ∨ v <+: u := by
  induction u generalizing v w with
  | nil =>
      exact Or.inl (List.nil_prefix)
  | cons a us ih =>
      cases v with
      | nil => exact Or.inr List.nil_prefix
      | cons b vs =>
          cases w with
          | nil =>
              rcases hu with ⟨t, ht⟩
              cases ht
          | cons c ws =>
              rcases hu with ⟨tu, htu⟩
              rcases hv with ⟨tv, htv⟩
              simp only [List.cons_append, List.cons.injEq] at htu htv
              have hab : a = b := htu.1.trans htv.1.symm
              subst hab
              rcases ih ⟨tu, htu.2⟩ ⟨tv, htv.2⟩ with h1 | h2
              · exact Or.inl (List.cons_prefix_cons.mpr ⟨rfl, h1⟩)
              · exact Or.inr (List.cons_prefix_cons.mpr ⟨rfl, h2⟩)

private lemma not_prefix_diff_bit (w u v : List Bool) :
    ¬ ((w ++ [false] ++ u) <+: (w ++ [true] ++ v)) ∧
    ¬ ((w ++ [true] ++ v) <+: (w ++ [false] ++ u)) := by
  constructor
  · rintro ⟨t, ht⟩
    rw [List.append_assoc, List.append_assoc, List.append_assoc] at ht
    have htail := List.append_cancel_left ht
    simp at htail
  · rintro ⟨t, ht⟩
    rw [List.append_assoc, List.append_assoc, List.append_assoc] at ht
    have htail := List.append_cancel_left ht
    simp at htail

private lemma splitPrefix_props (w : List Bool) (d : Nat) :
    let (target, sibs) := splitPrefix w d
    target.length = w.length + d ∧
    (∀ x ∈ target :: sibs, w <+: x) ∧
    (∀ s ∈ sibs, w.length < s.length ∧ s.length ≤ w.length + d) ∧
    (sibs.map List.length).Nodup ∧
    (target :: sibs).Pairwise (fun u v => ¬ (u <+: v) ∧ ¬ (v <+: u)) ∧
    codeWeight target.length + wordsKraftSum sibs = codeWeight w.length := by
  induction d generalizing w with
  | zero =>
      simp [splitPrefix, wordsKraftSum]
  | succ d ih =>
      have hrec := ih (w ++ [false])
      dsimp only [splitPrefix]
      set res := splitPrefix (w ++ [false]) d with hres_def
      rcases res with ⟨target, sibs⟩
      dsimp only at hrec ⊢
      rcases hrec with ⟨htlen, hpre, hsbnd, hsnodup, hspw, hsmass⟩
      have hwlen : (w ++ [false]).length = w.length + 1 := by simp
      have hwtlen : (w ++ [true]).length = w.length + 1 := by simp
      refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
      · omega
      · intro x hx
        simp only [List.mem_cons] at hx
        rcases hx with rfl | rfl | hmem
        · exact List.IsPrefix.trans ⟨[false], rfl⟩ (hpre x (by simp))
        · exact ⟨[true], rfl⟩
        · exact List.IsPrefix.trans ⟨[false], rfl⟩ (hpre x (List.mem_cons_of_mem _ hmem))
      · intro s hs
        simp only [List.mem_cons] at hs
        rcases hs with rfl | hmem
        · rw [hwtlen]; omega
        · have hb := hsbnd s hmem
          omega
      · simp only [List.map_cons, List.nodup_cons, hwtlen]
        refine ⟨?_, hsnodup⟩
        intro hmem
        rcases List.mem_map.mp hmem with ⟨s, hs, hslen⟩
        have hb := hsbnd s hs
        omega
      · rw [List.pairwise_cons] at hspw ⊢
        refine ⟨?_, ?_⟩
        · intro y hy
          simp only [List.mem_cons] at hy
          rcases hy with rfl | hmem
          · rcases hpre target (by simp) with ⟨u, hu⟩
            rw [← hu]
            have hdiff := not_prefix_diff_bit w u []
            simp only [List.append_nil] at hdiff
            exact hdiff
          · exact hspw.1 y hmem
        · rw [List.pairwise_cons]
          refine ⟨?_, hspw.2⟩
          intro y hy
          rcases hpre y (List.mem_cons_of_mem _ hy) with ⟨u, hu⟩
          rw [← hu]
          have hdiff := not_prefix_diff_bit w u []
          simp only [List.append_nil] at hdiff
          exact ⟨hdiff.2, hdiff.1⟩
      · simp only [wordsKraftSum, List.map_cons, List.sum_cons, hwtlen]
        have h1 : codeWeight target.length + (sibs.map (fun s => codeWeight s.length)).sum =
            codeWeight (w.length + 1) := by
          simpa [wordsKraftSum, hwlen] using hsmass
        have h2 : codeWeight (w.length + 1) + codeWeight (w.length + 1) = codeWeight w.length :=
          codeWeight_succ_add w.length
        linarith

/-- State of the constructive online Kraft--Chaitin dyadic allocator. -/
structure KraftState where
  alloc : List (List Bool)
  free : List (List Bool)

/-- Initial state: no branches allocated, full unit interval `[0, 1)` free (`[[]]`). -/
def KraftState.init : KraftState :=
  { alloc := [], free := [[]] }

/-- Online allocation step for a single arriving branch code-length request `l`. -/
def kraftStep (st : KraftState) (l : Nat) : Option KraftState :=
  match extractMaxLe l st.free with
  | none => none
  | some (best, rest) =>
      let (target, sibs) := splitPrefix best (l - best.length)
      some { alloc := st.alloc ++ [target], free := sibs ++ rest }

/-- Constructive online Kraft--Chaitin allocator over an arbitrary (possibly unsorted)
    sequence of requested branch code lengths. -/
def onlineKraftAlloc (reqs : List Nat) : Option (List (List Bool)) :=
  let rec go (st : KraftState) : List Nat → Option KraftState
    | [] => some st
    | l :: ls =>
        match kraftStep st l with
        | none => none
        | some st' => go st' ls
  (go KraftState.init reqs).map KraftState.alloc

private def KraftInv (st : KraftState) : Prop :=
  (st.alloc ++ st.free).Pairwise (fun u v => ¬ (u <+: v) ∧ ¬ (v <+: u)) ∧
  (st.free.map List.length).Nodup ∧
  wordsKraftSum st.alloc + wordsKraftSum st.free = 1

private lemma pairwise_symm_perm {α : Type*} {R : α → α → Prop}
    (hsym : ∀ a b, R a b → R b a) {l₁ l₂ : List α} (hp : l₁.Perm l₂) :
    l₁.Pairwise R → l₂.Pairwise R := by
  exact (List.Perm.pairwise_iff (by intro a b h; exact hsym a b h) hp).mp

private lemma kraftStep_preserves (st : KraftState) (l : Nat)
    (hinv : KraftInv st) (hbudget : wordsKraftSum st.alloc + codeWeight l ≤ 1) :
    ∃ st' target,
      kraftStep st l = some st' ∧
      st'.alloc = st.alloc ++ [target] ∧
      target.length = l ∧
      KraftInv st' := by
  rcases hinv with ⟨hpw, hfnodup, hmass⟩
  have hfree_ge : codeWeight l ≤ wordsKraftSum st.free := by linarith
  have hex : ∃ w ∈ st.free, w.length ≤ l := by
    by_contra hnone
    push Not at hnone
    have hlt : listKraftSum (st.free.map List.length) < codeWeight l :=
      sum_distinct_gt_lt (st.free.map List.length) l hfnodup (by
        intro k hk
        rcases List.mem_map.mp hk with ⟨w, hw, rfl⟩
        exact hnone w hw)
    have heq : listKraftSum (st.free.map List.length) = wordsKraftSum st.free := by
      simp [listKraftSum, wordsKraftSum, List.map_map, Function.comp_def]
    linarith
  rcases extractMaxLe_exists l st.free hex with ⟨best, rest, hex_eq⟩
  rcases extractMaxLe_spec l st.free hex_eq with ⟨hble, hperm, hmax⟩
  set d := l - best.length
  rcases hres_def : splitPrefix best d with ⟨target, sibs⟩
  have hsp := splitPrefix_props best d
  rw [hres_def] at hsp
  dsimp only at hsp
  rcases hsp with ⟨htlen, hpre, hsbnd, hsnodup, hspw, hsmass⟩
  have htlen' : target.length = l := by omega
  let st' : KraftState := { alloc := st.alloc ++ [target], free := sibs ++ rest }
  refine ⟨st', target, ?_, rfl, htlen', ?_⟩
  · unfold kraftStep
    rw [hex_eq]
    dsimp only
    change (let (target_1, sibs_1) := splitPrefix best d;
      some { alloc := st.alloc ++ [target_1], free := sibs_1 ++ rest }) = some st'
    rw [hres_def]
  · have hfnodup_perm : (best :: rest).map List.length |>.Nodup :=
      (hperm.map List.length).nodup_iff.mp hfnodup
    rw [List.map_cons, List.nodup_cons] at hfnodup_perm
    have hrest_nodup : (rest.map List.length).Nodup := hfnodup_perm.2
    have hbest_not_rest : best.length ∉ rest.map List.length := hfnodup_perm.1
    -- 1. Distinct lengths in `sibs ++ rest`
    have hfree'_nodup : ((sibs ++ rest).map List.length).Nodup := by
      rw [List.map_append, List.nodup_append]
      refine ⟨hsnodup, hrest_nodup, ?_⟩
      intro a ha b hb hab
      subst hab
      rcases List.mem_map.mp ha with ⟨s, hs, rfl⟩
      rcases List.mem_map.mp hb with ⟨u, hu, hlen_eq⟩
      have hbnd := hsbnd s hs
      have hule : u.length ≤ l := by omega
      have hle_best := hmax u hu hule
      omega
    -- 2. Mass invariant
    have hfree_sum : wordsKraftSum st.free = codeWeight best.length + wordsKraftSum rest := by
      rw [wordsKraftSum_perm hperm]
      simp [wordsKraftSum]
    have hmass' : wordsKraftSum st'.alloc + wordsKraftSum st'.free = 1 := by
      dsimp only [st']
      rw [wordsKraftSum_append, wordsKraftSum_append]
      simp only [wordsKraftSum, List.map_cons, List.map_nil, List.sum_cons, List.sum_nil, add_zero] at hsmass ⊢
      have hsmass' : codeWeight target.length + (sibs.map (fun w => codeWeight w.length)).sum =
          codeWeight best.length := hsmass
      have hfree_sum' : (st.free.map (fun w => codeWeight w.length)).sum =
          codeWeight best.length + (rest.map (fun w => codeWeight w.length)).sum := hfree_sum
      have hmass0 : (st.alloc.map (fun w => codeWeight w.length)).sum +
          (st.free.map (fun w => codeWeight w.length)).sum = 1 := hmass
      linarith
    -- 3. Pairwise prefix-free invariant for `st'.alloc ++ st'.free`
    have hsym : ∀ a b : List Bool, (¬ (a <+: b) ∧ ¬ (b <+: a)) → (¬ (b <+: a) ∧ ¬ (a <+: b)) :=
      fun _ _ h => ⟨h.2, h.1⟩
    have hpw_perm : (best :: (st.alloc ++ rest)).Pairwise (fun u v => ¬ (u <+: v) ∧ ¬ (v <+: u)) := by
      have hp1 : (st.alloc ++ st.free).Perm (st.alloc ++ (best :: rest)) :=
        List.Perm.append_left st.alloc hperm
      have hp2 : (st.alloc ++ (best :: rest)).Perm (best :: (st.alloc ++ rest)) :=
        List.perm_middle
      exact pairwise_symm_perm hsym (hp1.trans hp2) hpw
    rw [List.pairwise_cons] at hpw_perm
    have hbest_disj : ∀ x ∈ st.alloc ++ rest, ¬ (best <+: x) ∧ ¬ (x <+: best) := hpw_perm.1
    have hold_pw : (st.alloc ++ rest).Pairwise (fun u v => ¬ (u <+: v) ∧ ¬ (v <+: u)) := hpw_perm.2
    have hcross : ∀ y ∈ target :: sibs, ∀ x ∈ st.alloc ++ rest,
        ¬ (y <+: x) ∧ ¬ (x <+: y) := by
      intro y hy x hx
      have hby : best <+: y := hpre y hy
      have hbx := hbest_disj x hx
      refine ⟨?_, ?_⟩
      · intro hyx
        exact hbx.1 (List.IsPrefix.trans hby hyx)
      · intro hxy
        rcases prefix_or_prefix_of_prefix hby hxy with h1 | h2
        · exact hbx.1 h1
        · exact hbx.2 h2
    have hcomb_pw : ((target :: sibs) ++ (st.alloc ++ rest)).Pairwise
        (fun u v => ¬ (u <+: v) ∧ ¬ (v <+: u)) := by
      rw [List.pairwise_append]
      exact ⟨hspw, hold_pw, hcross⟩
    have hperm_final : ((target :: sibs) ++ (st.alloc ++ rest)).Perm (st'.alloc ++ st'.free) := by
      dsimp only [st']
      have p1 : ((target :: sibs) ++ (st.alloc ++ rest)).Perm
          ((target :: st.alloc) ++ (sibs ++ rest)) := by
        simp only [List.cons_append]
        refine List.Perm.cons target ?_
        rw [← List.append_assoc, ← List.append_assoc]
        exact List.Perm.append_right rest List.perm_append_comm
      have p2 : ((target :: st.alloc) ++ (sibs ++ rest)).Perm
          ((st.alloc ++ [target]) ++ (sibs ++ rest)) := by
        refine List.Perm.append_right (sibs ++ rest) ?_
        exact List.perm_append_singleton target st.alloc |>.symm
      exact p1.trans p2
    have hpw' : (st'.alloc ++ st'.free).Pairwise (fun u v => ¬ (u <+: v) ∧ ¬ (v <+: u)) :=
      pairwise_symm_perm hsym hperm_final hcomb_pw
    exact ⟨hpw', hfree'_nodup, hmass'⟩

private lemma listKraftSum_nonneg (ls : List Nat) : (0 : Rat) ≤ listKraftSum ls := by
  induction ls with
  | nil => simp [listKraftSum]
  | cons a as ih =>
      simp only [listKraftSum, List.map_cons, List.sum_cons] at ih ⊢
      have ha := le_of_lt (codeWeight_pos a)
      linarith

/-- **Theorem 18 (Constructive Online Kraft--Chaitin Prefix Feasibility):**
    For any finite (possibly unsorted) online request stream `reqs : List Nat` satisfying
    `listKraftSum reqs ≤ 1`, the constructive allocator `onlineKraftAlloc reqs` succeeds and
    produces a pairwise prefix-free code list `ws` whose lengths match `reqs` identically. -/
theorem kraft_online_prefix_feasible (reqs : List Nat) (hkraft : listKraftSum reqs ≤ 1) :
    ∃ ws : List (List Bool),
      onlineKraftAlloc reqs = some ws ∧
      ws.map List.length = reqs ∧
      ws.Pairwise (fun u v => ¬ (u <+: v) ∧ ¬ (v <+: u)) := by
  suffices hgo : ∀ (st : KraftState) (rs : List Nat),
      KraftInv st →
      wordsKraftSum st.alloc + listKraftSum rs ≤ 1 →
      ∃ st' suffix,
        onlineKraftAlloc.go st rs = some st' ∧
        st'.alloc = st.alloc ++ suffix ∧
        suffix.map List.length = rs ∧
        KraftInv st' by
    have hinit : KraftInv KraftState.init := by
      refine ⟨?_, ?_, ?_⟩
      · simp [KraftState.init]
      · simp [KraftState.init]
      · simp [KraftState.init, wordsKraftSum, codeWeight]
    have hbud : wordsKraftSum KraftState.init.alloc + listKraftSum reqs ≤ 1 := by
      simpa [KraftState.init, wordsKraftSum] using hkraft
    rcases hgo KraftState.init reqs hinit hbud with ⟨st', suffix, hres, halloc, hlen, hinv'⟩
    refine ⟨st'.alloc, ?_, ?_, ?_⟩
    · simp [onlineKraftAlloc, hres]
    · simpa [KraftState.init] using congrArg (List.map List.length) halloc |>.trans hlen
    · exact (List.pairwise_append.mp hinv'.1).1
  intro st rs
  induction rs generalizing st with
  | nil =>
      intro hinv _
      exact ⟨st, [], rfl, by simp, rfl, hinv⟩
  | cons l ls ih =>
      intro hinv hbud
      have htail_nonneg : (0 : Rat) ≤ listKraftSum ls := listKraftSum_nonneg ls
      have hcons : listKraftSum (l :: ls) = codeWeight l + listKraftSum ls := by
        simp [listKraftSum]
      have hbud1 : wordsKraftSum st.alloc + codeWeight l ≤ 1 := by
        rw [hcons] at hbud
        linarith
      rcases kraftStep_preserves st l hinv hbud1 with ⟨st1, target, hstep, halloc1, htlen, hinv1⟩
      have hbud2 : wordsKraftSum st1.alloc + listKraftSum ls ≤ 1 := by
        have hstep_sum : wordsKraftSum st1.alloc = wordsKraftSum st.alloc + codeWeight l := by
          rw [halloc1, wordsKraftSum_append]
          simp [wordsKraftSum, htlen]
        rw [hstep_sum]
        rw [hcons] at hbud
        linarith
      rcases ih st1 hinv1 hbud2 with ⟨st', rest_suf, hgo_eq, halloc2, hlen2, hinv'⟩
      refine ⟨st', target :: rest_suf, ?_, ?_, ?_, hinv'⟩
      · simp [onlineKraftAlloc.go, hstep, hgo_eq]
      · rw [halloc2, halloc1, List.append_assoc]
        rfl
      · simp [htlen, hlen2]

/-- **Theorem 19 (Exact Kraft--Chaitin Non-Starvation Wait & Slot Bound `s_i + 2^{l_i} T_i`):**
    Under the dyadic scheduler `dyadicSched w` of any prefix-free code family `w`:
    (1) Every branch `i` executes at exact ticks `s_i + 2 ^ l_i * m` (`s_i = bitVal (w i) < 2 ^ l_i`);
    (2) Within the first `2 ^ l_i * k` ticks, branch `i` receives exactly `k` execution slots
        (hence at least `k` slots within `≤ 2 ^ l_i * k` ticks);
    (3) Within any arbitrary shifted window `[t₀, t₀ + 2 ^ l_i * k)` of length `2 ^ l_i * k`,
        branch `i` receives at least `k` execution slots;
    (4) All `T_i` slots `m = 0, ..., T_i - 1` complete strictly before `s_i + 2 ^ l_i * T_i`
        (and strictly before `2 ^ l_i * T_i`). -/
theorem kraft_nonstarvation_wait_bound {n : Nat} (w : Fin n → List Bool) (hpf : PrefixFree w)
    (i : Fin n) :
    bitVal (w i) < 2 ^ (w i).length ∧
    (∀ m : Nat, dyadicSched w (bitVal (w i) + 2 ^ (w i).length * m) = some i) ∧
    (∀ k : Nat,
      ((Finset.range (2 ^ (w i).length * k)).filter
        (fun t => dyadicSched w t = some i)).card = k) ∧
    (∀ t₀ k : Nat,
      k ≤ ((Finset.Ico t₀ (t₀ + 2 ^ (w i).length * k)).filter
        (fun t => dyadicSched w t = some i)).card) ∧
    (∀ T m : Nat, m < T →
      bitVal (w i) + 2 ^ (w i).length * m < bitVal (w i) + 2 ^ (w i).length * T ∧
      bitVal (w i) + 2 ^ (w i).length * m < 2 ^ (w i).length * T) := by
  set l := (w i).length
  set s := bitVal (w i)
  have hs : s < 2 ^ l := bitVal_lt_pow (w i)
  have hpos : 0 < 2 ^ l := Nat.pow_pos (by decide)
  refine ⟨hs, ?_, ?_, ?_, ?_⟩
  · intro m
    rw [dyadicSched_eq_some_iff w hpf, Nat.add_mul_mod_self_left, Nat.mod_eq_of_lt hs]
  · intro k
    exact dyadicSched_exact_count w hpf i k
  · intro t₀ k
    let δ : Nat := (s + 2 ^ l - t₀ % 2 ^ l) % 2 ^ l
    let g : Nat → Nat := fun r => t₀ + δ + 2 ^ l * r
    have hδ_lt : δ < 2 ^ l := Nat.mod_lt _ hpos
    have hmod_base : (t₀ + δ) % 2 ^ l = s := by
      have hrem_lt : t₀ % 2 ^ l < 2 ^ l := Nat.mod_lt _ hpos
      calc
        (t₀ + δ) % 2 ^ l
            = (t₀ % 2 ^ l + δ % 2 ^ l) % 2 ^ l := Nat.add_mod t₀ δ (2 ^ l)
        _ = (t₀ % 2 ^ l + (s + 2 ^ l - t₀ % 2 ^ l) % 2 ^ l) % 2 ^ l := by
                simp only [δ, Nat.mod_mod]
        _ = (t₀ % 2 ^ l + (s + 2 ^ l - t₀ % 2 ^ l)) % 2 ^ l := by
                rw [Nat.add_mod_mod]
        _ = (s + 2 ^ l) % 2 ^ l := by
                congr 1; omega
        _ = s % 2 ^ l := Nat.add_mod_right s (2 ^ l)
        _ = s := Nat.mod_eq_of_lt hs
    have hinj : Function.Injective g := by
      intro a b hab
      dsimp [g] at hab
      have hmul : 2 ^ l * a = 2 ^ l * b := by omega
      exact Nat.eq_of_mul_eq_mul_left hpos hmul
    have hsub : (Finset.range k).image g ⊆
        (Finset.Ico t₀ (t₀ + 2 ^ l * k)).filter (fun t => dyadicSched w t = some i) := by
      intro t ht
      rcases Finset.mem_image.mp ht with ⟨r, hr, rfl⟩
      have hrk : r < k := Finset.mem_range.mp hr
      rw [Finset.mem_filter, Finset.mem_Ico, dyadicSched_eq_some_iff w hpf]
      refine ⟨⟨by dsimp [g]; omega, ?_⟩, ?_⟩
      · dsimp [g]
        have hm1 : r + 1 ≤ k := hrk
        have hmul : 2 ^ l * (r + 1) ≤ 2 ^ l * k := Nat.mul_le_mul_left (2 ^ l) hm1
        rw [Nat.mul_add, Nat.mul_one] at hmul
        omega
      · dsimp [g]
        rw [Nat.add_mul_mod_self_left, hmod_base]
    calc
      k = (Finset.range k).card := (Finset.card_range k).symm
      _ = ((Finset.range k).image g).card := (Finset.card_image_of_injective _ hinj).symm
      _ ≤ ((Finset.Ico t₀ (t₀ + 2 ^ l * k)).filter
            (fun t => dyadicSched w t = some i)).card := Finset.card_le_card hsub
  · intro T m hm
    have hm1 : m + 1 ≤ T := hm
    have hmul : 2 ^ l * (m + 1) ≤ 2 ^ l * T := Nat.mul_le_mul_left (2 ^ l) hm1
    rw [Nat.mul_add, Nat.mul_one] at hmul
    constructor <;> omega

/-- **Theorem 20 (End-to-End Kraft--Chaitin Online Non-Starvation Theorem):**
    Given ANY finite online sequence of requested branch code lengths `reqs : List Nat`
    satisfying `listKraftSum reqs ≤ 1`, there exist collision-free dyadic offsets
    `s : Fin reqs.length → Nat` (`s i < 2 ^ reqs[i]`) and an online scheduler
    `sched : Nat → Option (Fin reqs.length)` such that every branch `i` receives exact slots
    `sched (s i + 2 ^ reqs[i] * m) = some i`, receives exactly `k` slots within
    `≤ 2 ^ reqs[i] * k` ticks, and suffers zero starvation across every shifted window. -/
theorem kraft_chaitin_online_nonstarvation (reqs : List Nat) (hkraft : listKraftSum reqs ≤ 1) :
    ∃ (s : Fin reqs.length → Nat) (sched : Nat → Option (Fin reqs.length)),
      (∀ i : Fin reqs.length, s i < 2 ^ reqs[i.1]) ∧
      (∀ (i : Fin reqs.length) (m : Nat), sched (s i + 2 ^ reqs[i.1] * m) = some i) ∧
      (∀ (i : Fin reqs.length) (k : Nat),
        ((Finset.range (2 ^ reqs[i.1] * k)).filter (fun t => sched t = some i)).card = k) ∧
      (∀ (i : Fin reqs.length) (t₀ k : Nat),
        k ≤ ((Finset.Ico t₀ (t₀ + 2 ^ reqs[i.1] * k)).filter
          (fun t => sched t = some i)).card) := by
  rcases kraft_online_prefix_feasible reqs hkraft with ⟨ws, _, hlen, hpw⟩
  have hcard : ws.length = reqs.length := by
    have := congrArg List.length hlen
    simpa using this
  let w : Fin reqs.length → List Bool := fun i => ws[i.1]'(by omega)
  have hwlen : ∀ i : Fin reqs.length, (w i).length = reqs[i.1] := by
    intro i
    have hidx := congrArg (fun l => l[i.1]?) hlen
    have hiw : i.1 < ws.length := by omega
    have hir : i.1 < reqs.length := i.2
    simp only [List.getElem?_map, List.getElem?_eq_getElem hiw, List.getElem?_eq_getElem hir,
      Option.map_some, Option.some.injEq] at hidx
    exact hidx
  have hpf : PrefixFree w := by
    intro i j hij
    have hpw' := List.pairwise_iff_getElem.mp hpw
    rcases lt_or_gt_of_ne (Fin.val_ne_of_ne hij) with hlt | hgt
    · exact (hpw' i.1 j.1 (by omega) (by omega) hlt).1
    · exact (hpw' j.1 i.1 (by omega) (by omega) hgt).2
  refine ⟨fun i => bitVal (w i), dyadicSched w, ?_, ?_, ?_, ?_⟩
  · intro i
    rw [← hwlen i]
    exact (kraft_nonstarvation_wait_bound w hpf i).1
  · intro i m
    rw [← hwlen i]
    exact (kraft_nonstarvation_wait_bound w hpf i).2.1 m
  · intro i k
    rw [← hwlen i]
    exact (kraft_nonstarvation_wait_bound w hpf i).2.2.1 k
  · intro i t₀ k
    rw [← hwlen i]
    exact (kraft_nonstarvation_wait_bound w hpf i).2.2.2.1 t₀ k

end KraftChaitinScheduler

/-! ## Section 6: Exact Depth-vs.-Branching Crossover, Hash-Consed DAG Sharing, and Hyperoctahedral Unreachability -/

section DeepenedCombinatoricsAndAlgebra

/-- **Theorem 21 (Exact Closed-Form Depth-vs.-Branching Crossover & Compression Regime):**
    For all branching factors `b₁, b₂ ≥ 2` and depths `d₁, d₂`:
    (1) `treeNodes b₁ d₁ < treeNodes b₂ d₂` holds if and only if the exact closed-form cross-product
        `(b₂ - 1) * (b₁ ^ (d₁ + 1) - 1) < (b₁ - 1) * (b₂ ^ (d₂ + 1) - 1)` holds;
    (2) Exact boundary equality `treeNodes b₁ d₁ = treeNodes b₂ d₂` holds if and only if
        `(b₂ - 1) * (b₁ ^ (d₁ + 1) - 1) = (b₁ - 1) * (b₂ ^ (d₂ + 1) - 1)`;
    (3) In the compression regime where `b₂ ^ (d₂ + 1) ≤ b₁ ^ d₁`, macro-induced depth compression
        strictly shrinks complete search-tree volume (`treeNodes b₂ d₂ < treeNodes b₁ d₁`). -/
theorem depth_branching_crossover_iff (b₁ d₁ b₂ d₂ : Nat)
    (hb₁ : 2 ≤ b₁) (hb₂ : 2 ≤ b₂) :
    (treeNodes b₁ d₁ < treeNodes b₂ d₂ ↔
      (b₂ - 1) * (b₁ ^ (d₁ + 1) - 1) < (b₁ - 1) * (b₂ ^ (d₂ + 1) - 1)) ∧
    (treeNodes b₁ d₁ = treeNodes b₂ d₂ ↔
      (b₂ - 1) * (b₁ ^ (d₁ + 1) - 1) = (b₁ - 1) * (b₂ ^ (d₂ + 1) - 1)) ∧
    (b₂ ^ (d₂ + 1) ≤ b₁ ^ d₁ → treeNodes b₂ d₂ < treeNodes b₁ d₁) := by
  have h1 := treeNodes_geom_formula b₁ d₁
  have h2 := treeNodes_geom_formula b₂ d₂
  have hp1 : 0 < b₁ - 1 := by omega
  have hp2 : 0 < b₂ - 1 := by omega
  have hprod : 0 < (b₁ - 1) * (b₂ - 1) := Nat.mul_pos hp1 hp2
  have hlhs : ((b₁ - 1) * (b₂ - 1)) * treeNodes b₁ d₁ = (b₂ - 1) * (b₁ ^ (d₁ + 1) - 1) := by
    calc
      ((b₁ - 1) * (b₂ - 1)) * treeNodes b₁ d₁
          = (b₂ - 1) * ((b₁ - 1) * treeNodes b₁ d₁) := by ring
      _ = (b₂ - 1) * (b₁ ^ (d₁ + 1) - 1) := by rw [h1]
  have hrhs : ((b₁ - 1) * (b₂ - 1)) * treeNodes b₂ d₂ = (b₁ - 1) * (b₂ ^ (d₂ + 1) - 1) := by
    calc
      ((b₁ - 1) * (b₂ - 1)) * treeNodes b₂ d₂
          = (b₁ - 1) * ((b₂ - 1) * treeNodes b₂ d₂) := by ring
      _ = (b₁ - 1) * (b₂ ^ (d₂ + 1) - 1) := by rw [h2]
  refine ⟨?_, ?_, ?_⟩
  · rw [← hlhs, ← hrhs]
    exact (Nat.mul_lt_mul_left hprod).symm
  · rw [← hlhs, ← hrhs]
    constructor
    · intro heq; rw [heq]
    · intro heq; exact Nat.eq_of_mul_eq_mul_left hprod heq
  · intro hcomp
    exact branching_beats_depth_saving b₂ d₂ b₁ d₁ hb₂ hcomp

/-- Exact hash-consed memory footprint (word count) of a structure-sharing macro DAG:
    each `atom` occupies `1` tag word and each binary `pair i j` occupies `2` child-reference
    pointer words (equivalently `1` root plus `2k` directed edges, or `2k + 1` nodes in a
    let-bound doubling macro term). -/
def hashConsedCells : List DAGNode → Nat
  | [] => 0
  | .atom :: rest => 1 + hashConsedCells rest
  | .pair _ _ :: rest => 2 + hashConsedCells rest

private lemma hashConsedCells_dupDAG (k : Nat) :
    hashConsedCells (dupDAG k) = 2 * k + 1 := by
  induction k with
  | zero => rfl
  | succ m ih =>
      simp only [dupDAG, hashConsedCells, ih]
      omega

private lemma linear_lt_exp_ast (k : Nat) (hk : 2 ≤ k) :
    2 * k + 1 < 2 ^ (k + 1) - 1 := by
  induction k with
  | zero => omega
  | succ m ih =>
      cases m with
      | zero => omega
      | succ r =>
          cases r with
          | zero => decide
          | succ s =>
              have hprev : 2 * (s + 2) + 1 < 2 ^ (s + 2 + 1) - 1 := ih (by omega)
              have hpow : 2 ^ (s + 3 + 1) = 2 ^ (s + 2 + 1) + 2 ^ (s + 2 + 1) := by
                rw [pow_succ']
                ring
              have hge : 4 ≤ 2 ^ (s + 2 + 1) := by
                have h1 := Nat.pow_le_pow_right (n := 2) (by decide : 1 ≤ 2) (by omega : 2 ≤ s + 2 + 1)
                simpa using h1
              omega

private lemma double_linear_le_exp_ast (k : Nat) (hk : 4 ≤ k) :
    2 * (2 * k + 1) ≤ 2 ^ (k + 1) - 1 := by
  induction k with
  | zero => omega
  | succ m ih =>
      have hcases : m = 3 ∨ 4 ≤ m := by omega
      rcases hcases with rfl | hm
      · decide
      · have hprev : 2 * (2 * m + 1) ≤ 2 ^ (m + 1) - 1 := ih hm
        have hpow : 2 ^ (m + 1 + 1) = 2 ^ (m + 1) + 2 ^ (m + 1) := by
          rw [pow_succ']
          ring
        have hge : 16 ≤ 2 ^ (m + 1) := by
          have h1 := Nat.pow_le_pow_right (n := 2) (by decide : 1 ≤ 2) (by omega : 4 ≤ m + 1)
          simpa using h1
        omega

/-- **Theorem 22 (Exact Exponential Separation: `2^{k+1} - 1` Tree AST vs. `2k + 1` Hash-Consed DAG):**
    For every macro-duplication depth `k : Nat`, hash-consed DAG sharing stores `dupDAG k` in
    exactly `2 * k + 1` cells while eager tree expansion materializes `2 ^ (k + 1) - 1` AST nodes,
    yielding strict compression for all `k ≥ 2` and at least `2x` compression for all `k ≥ 4`. -/
theorem hash_consed_dag_vs_tree_ast_separation (k : Nat) :
    hashConsedCells (dupDAG k) = 2 * k + 1 ∧
    totalAstNodes (evalDAGRoot (dupDAG k)) = 2 ^ (k + 1) - 1 ∧
    (2 ≤ k → hashConsedCells (dupDAG k) < totalAstNodes (evalDAGRoot (dupDAG k))) ∧
    (4 ≤ k → 2 * hashConsedCells (dupDAG k) ≤ totalAstNodes (evalDAGRoot (dupDAG k))) := by
  have hcells : hashConsedCells (dupDAG k) = 2 * k + 1 := hashConsedCells_dupDAG k
  have hroot : evalDAGRoot (dupDAG k) = macroChain k := (shared_dag_linear_vs_tree_exponential k).2.1
  have hast : totalAstNodes (evalDAGRoot (dupDAG k)) = 2 ^ (k + 1) - 1 := by
    rw [hroot]
    exact (macroChain_ast_nodes_eq_binary_tree k).2
  refine ⟨hcells, hast, ?_, ?_⟩
  · intro hk
    rw [hcells, hast]
    exact linear_lt_exp_ast k hk
  · intro hk
    rw [hcells, hast]
    exact double_linear_le_exp_ast k hk

/-- General `n`-dimensional signed coordinate-map affine operator extending `B_n ⋊ ℤ^n`,
    acting on integer register states `x : Fin n → Int` by signed coordinate reindexing
    and translation: `(op.apply x) i = op.signs i * x (op.perm i) + op.shift i`.
    Note: `HyperAffineOp n` intentionally leaves `perm : Fin n → Fin n` unrestricted so it
    also admits non-invertible coordinate collapses (see `nonbijective_hyperAffine_not_injective`);
    use `BijectiveHyperAffineOp n` to enforce `Function.Bijective perm` and recover the
    invertible hyperoctahedral affine group `B_n ⋊ ℤ^n` (`bijectiveHyperAffine_bijective`). -/
structure HyperAffineOp (n : Nat) where
  perm : Fin n → Fin n
  signs : Fin n → Int
  shift : Fin n → Int
  sign_unit : ∀ i : Fin n, signs i = 1 ∨ signs i = -1

/-- Action of a hyperoctahedral affine operator on an `n`-register obligation state. -/
def HyperAffineOp.apply {n : Nat} (op : HyperAffineOp n) (x : Fin n → Int) : Fin n → Int :=
  fun i => op.signs i * x (op.perm i) + op.shift i

/-- Identity element of `B_n ⋊ ℤ^n`. -/
def HyperAffineOp.id (n : Nat) : HyperAffineOp n where
  perm := fun i => i
  signs := fun _ => 1
  shift := fun _ => 0
  sign_unit := fun _ => Or.inl rfl

/-- Exact algebraic composition in `B_n ⋊ ℤ^n` (`op₁` applied first, then `op₂`). -/
def HyperAffineOp.comp {n : Nat} (op₂ op₁ : HyperAffineOp n) : HyperAffineOp n where
  perm := fun i => op₁.perm (op₂.perm i)
  signs := fun i => op₂.signs i * op₁.signs (op₂.perm i)
  shift := fun i => op₂.signs i * op₁.shift (op₂.perm i) + op₂.shift i
  sign_unit := by
    intro i
    rcases op₂.sign_unit i with h2 | h2 <;> rcases op₁.sign_unit (op₂.perm i) with h1 | h1 <;>
      simp [h1, h2]

private lemma hyperAffine_comp_apply {n : Nat} (op₂ op₁ : HyperAffineOp n) (x : Fin n → Int) :
    (op₂.comp op₁).apply x = op₂.apply (op₁.apply x) := by
  funext i
  simp only [HyperAffineOp.comp, HyperAffineOp.apply]
  ring

/-- Compose a finite sequence of hyperoctahedral rules left-to-right into a single macro operator. -/
def HyperAffineOp.compSeq {n : Nat} (ops : List (HyperAffineOp n)) : HyperAffineOp n :=
  ops.foldl (fun acc r => r.comp acc) (HyperAffineOp.id n)

/-- Apply a finite sequence of hyperoctahedral rules step-by-step to an obligation state. -/
def HyperAffineOp.applySeq {n : Nat} (ops : List (HyperAffineOp n)) (x : Fin n → Int) :
    Fin n → Int :=
  ops.foldl (fun st r => r.apply st) x

private lemma hyperAffine_foldl_apply {n : Nat} (ops : List (HyperAffineOp n))
    (acc : HyperAffineOp n) (x : Fin n → Int) :
    (ops.foldl (fun a r => r.comp a) acc).apply x =
      ops.foldl (fun st r => r.apply st) (acc.apply x) := by
  induction ops generalizing acc with
  | nil => rfl
  | cons r rs ih =>
      simp only [List.foldl_cons]
      rw [ih (r.comp acc), hyperAffine_comp_apply]

private lemma hyperAffine_foldl_pos_signs {n : Nat} (ops : List (HyperAffineOp n))
    (acc : HyperAffineOp n)
    (hacc : ∀ i, acc.signs i = 1)
    (hops : ∀ r ∈ ops, ∀ i, r.signs i = 1) :
    ∀ i, (ops.foldl (fun a r => r.comp a) acc).signs i = 1 := by
  induction ops generalizing acc with
  | nil =>
      exact hacc
  | cons r rs ih =>
      simp only [List.foldl_cons]
      refine ih (r.comp acc) ?_ ?_
      · intro i
        simp only [HyperAffineOp.comp]
        rw [hops r (List.mem_cons_self ..) i, hacc (r.perm i)]
        rfl
      · intro r' hr'
        exact hops r' (List.mem_cons_of_mem r hr')

/-- **Theorem 23 (General-`n` Hyperoctahedral Composition & Positive-Core Abductive Unreachability):**
    In every dimension `n : Nat`, finite rule compositions in `B_n ⋊ ℤ^n` satisfy:
    (1) Exact macro-composition soundness: `(compSeq ops).apply x = applySeq ops x`;
    (2) Positive-sign submonoid closure: any finite composition of positive-sign Tier-1 core rules
        (`∀ r ∈ ops, ∀ i, r.signs i = 1`) retains strictly positive signs (`+1`) on all coordinates;
    (3) Extensional unreachability of latent reflection operators: whenever a target abductive law
        `target : HyperAffineOp n` reflects at least one coordinate (`∃ i₀, target.signs i₀ = -1`),
        NO finite sequence of positive-sign Tier-1 core rules can functionally realize `target`
        (`∃ x : Fin n → Int, applySeq ops x ≠ target.apply x`). -/
theorem hyperoctahedral_positive_core_unreachability {n : Nat}
    (ops : List (HyperAffineOp n)) :
    (∀ x : Fin n → Int, (HyperAffineOp.compSeq ops).apply x = HyperAffineOp.applySeq ops x) ∧
    ((∀ r ∈ ops, ∀ i, r.signs i = 1) → ∀ i, (HyperAffineOp.compSeq ops).signs i = 1) ∧
    ((∀ r ∈ ops, ∀ i, r.signs i = 1) →
      ∀ target : HyperAffineOp n, (∃ i₀ : Fin n, target.signs i₀ = -1) →
        ∃ x : Fin n → Int, HyperAffineOp.applySeq ops x ≠ target.apply x) := by
  have hcomp : ∀ x : Fin n → Int,
      (HyperAffineOp.compSeq ops).apply x = HyperAffineOp.applySeq ops x := by
    intro x
    unfold HyperAffineOp.compSeq HyperAffineOp.applySeq
    rw [hyperAffine_foldl_apply]
    have hid : (HyperAffineOp.id n).apply x = x := by
      funext i
      simp [HyperAffineOp.id, HyperAffineOp.apply]
    rw [hid]
  have hpos : (∀ r ∈ ops, ∀ i, r.signs i = 1) →
      ∀ i, (HyperAffineOp.compSeq ops).signs i = 1 := by
    intro hops
    exact hyperAffine_foldl_pos_signs ops (HyperAffineOp.id n) (fun _ => rfl) hops
  refine ⟨hcomp, hpos, ?_⟩
  intro hops target ⟨i₀, hi₀⟩
  by_contra hall
  push Not at hall
  have heq0 : (HyperAffineOp.compSeq ops).apply (fun _ => 0) i₀ =
      target.apply (fun _ => 0) i₀ := by
    rw [hcomp]
    exact congrFun (hall (fun _ => 0)) i₀
  have hshift : (HyperAffineOp.compSeq ops).shift i₀ = target.shift i₀ := by
    simpa [HyperAffineOp.apply] using heq0
  let x₁ : Fin n → Int := fun j => if j = target.perm i₀ then 1 else 0
  have heq1 : (HyperAffineOp.compSeq ops).apply x₁ i₀ = target.apply x₁ i₀ := by
    rw [hcomp]
    exact congrFun (hall x₁) i₀
  have hsign1 : (HyperAffineOp.compSeq ops).signs i₀ = 1 := hpos hops i₀
  simp only [HyperAffineOp.apply, hsign1, hi₀, hshift, one_mul, neg_one_mul] at heq1
  have hx1_target : x₁ (target.perm i₀) = 1 := by
    simp [x₁]
  rw [hx1_target] at heq1
  have hx1_nonneg : 0 ≤ x₁ ((HyperAffineOp.compSeq ops).perm i₀) := by
    dsimp [x₁]
    split_ifs <;> omega
  omega

end DeepenedCombinatoricsAndAlgebra

/-! ## Section 7: Hostile Oracle Non-Interference and Firewall-Elaboration Coupling -/

section AdversarialFirewallNonInterference

private lemma processReply_kernel_eq_of_not_admits {Claim Proof Obs Attrib Hyp : Type*}
    (checker : Claim → Proof → Bool)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (st : TwoTierState Claim Hyp Obs)
    (r : ExternalReply Claim Proof Obs Attrib)
    (hnot : ¬ kernelAdmits checker r) :
    (processReply checker priorityUpdate st r).kernelTheorems = st.kernelTheorems := by
  cases r with
  | mk tag claim proofPayload obsPayload attribPayload =>
      cases tag with
      | cert =>
          cases proofPayload with
          | none => rfl
          | some p =>
              cases hchk : checker claim p with
              | false => simp [processReply, hchk]
              | true =>
                  exfalso
                  exact hnot ⟨rfl, p, rfl, hchk⟩
      | obs =>
          cases obsPayload <;> rfl
      | hint => rfl
      | attrib => rfl

private lemma processReply_kernel_congr {Claim Proof Obs Attrib Hyp : Type*}
    (checker : Claim → Proof → Bool)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    {st₁ st₂ : TwoTierState Claim Hyp Obs}
    (hk : st₁.kernelTheorems = st₂.kernelTheorems)
    (r : ExternalReply Claim Proof Obs Attrib) :
    (processReply checker priorityUpdate st₁ r).kernelTheorems =
      (processReply checker priorityUpdate st₂ r).kernelTheorems := by
  cases r with
  | mk tag claim proofPayload obsPayload attribPayload =>
      cases tag with
      | cert =>
          cases proofPayload with
          | none => exact hk
          | some p =>
              simp only [processReply]
              split_ifs
              · simp [hk]
              · exact hk
      | obs =>
          cases obsPayload <;> exact hk
      | hint => exact hk
      | attrib => exact hk

private lemma processStream_kernel_congr {Claim Proof Obs Attrib Hyp : Type*}
    (checker : Claim → Proof → Bool)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (stream : List (ExternalReply Claim Proof Obs Attrib))
    {st₁ st₂ : TwoTierState Claim Hyp Obs}
    (hk : st₁.kernelTheorems = st₂.kernelTheorems) :
    (processStream checker priorityUpdate st₁ stream).kernelTheorems =
      (processStream checker priorityUpdate st₂ stream).kernelTheorems := by
  induction stream generalizing st₁ st₂ with
  | nil => exact hk
  | cons r rs ih =>
      simp only [processStream, List.foldl_cons]
      exact ih (processReply_kernel_congr checker priorityUpdate hk r)

/-- **Theorem 24 (Hostile External Oracle Non-Interference):**
    Any arbitrary finite stream of hostile external packets (spoofed `hint`, `obs`, and `attrib`
    messages even carrying plausible proof payloads, together with forged or missing-witness
    `cert` packets rejected by `checker`) leaves `kernelTheorems` identically unchanged. -/
theorem adversarial_oracle_noninterference {Claim Proof Obs Attrib Hyp : Type*}
    (checker : Claim → Proof → Bool)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (st : TwoTierState Claim Hyp Obs)
    (hostileStream : List (ExternalReply Claim Proof Obs Attrib))
    (hHostile : ∀ r ∈ hostileStream, ¬ kernelAdmits checker r) :
    (processStream checker priorityUpdate st hostileStream).kernelTheorems =
      st.kernelTheorems := by
  induction hostileStream generalizing st with
  | nil => rfl
  | cons r rs ih =>
      simp only [processStream, List.foldl_cons]
      have h1 : (processReply checker priorityUpdate st r).kernelTheorems = st.kernelTheorems :=
        processReply_kernel_eq_of_not_admits checker priorityUpdate st r
          (hHostile r (List.mem_cons_self ..))
      have h2 := ih (processReply checker priorityUpdate st r)
        (fun x hx => hHostile x (List.mem_cons_of_mem r hx))
      exact h2.trans h1

/-- **Theorem 25 (Exact Adversarial-Stream Kernel Projection / Non-Interference):**
    Across ANY stream arbitrarily interleaving legitimate `cert` packets with hostile `hint`,
    `obs`, `attrib`, and forged `cert` packets, the post-stream `kernelTheorems` is identically
    equal to processing ONLY the verified `cert` sub-stream `stream.filter (kernelAdmitsBool checker)`. -/
theorem firewall_interleaved_kernel_projection {Claim Proof Obs Attrib Hyp : Type*}
    (checker : Claim → Proof → Bool)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (st : TwoTierState Claim Hyp Obs)
    (stream : List (ExternalReply Claim Proof Obs Attrib)) :
    (processStream checker priorityUpdate st stream).kernelTheorems =
      (processStream checker priorityUpdate st
        (stream.filter (kernelAdmitsBool checker))).kernelTheorems := by
  induction stream generalizing st with
  | nil => rfl
  | cons r rs ih =>
      cases hb : kernelAdmitsBool checker r with
      | true =>
          simp only [List.filter_cons, hb, processStream, List.foldl_cons]
          exact ih (processReply checker priorityUpdate st r)
      | false =>
          have hnot : ¬ kernelAdmits checker r := by
            intro hadm
            have ht : kernelAdmitsBool checker r = true := (kernelAdmitsBool_iff checker r).mpr hadm
            rw [hb] at ht
            cases ht
          simp only [List.filter_cons, hb, processStream, List.foldl_cons]
          have hstep : (processReply checker priorityUpdate st r).kernelTheorems =
              st.kernelTheorems :=
            processReply_kernel_eq_of_not_admits checker priorityUpdate st r hnot
          have hcongr := processStream_kernel_congr checker priorityUpdate rs hstep
          exact hcongr.trans (ih st)

/-- A typed elaboration claim pairing a surface term `t`, a simultaneous surface substitution `θ`,
    and a target Tier-1 core term `target`. -/
structure SurfElabClaim (Const : Ty → Type) (Γ Δ : Ctx) (A : Ty) where
  term : SurfTerm Const Γ A
  subst : SurfSubst Const Γ Δ
  target : CoreTerm Const Δ A

/-- Kernel checker validating that elaborating `c.term[c.subst]` matches both the supplied
    core witness and `c.target` under a sound boolean core equality predicate `coreEq`. -/
def elabFirewallChecker {Const : Ty → Type} {Γ Δ : Ctx} {A : Ty}
    (coreEq : CoreTerm Const Δ A → CoreTerm Const Δ A → Bool)
    (c : SurfElabClaim Const Γ Δ A) (witness : CoreTerm Const Δ A) : Bool :=
  coreEq (elabTerm (substSurf c.subst c.term)) witness && coreEq witness c.target

/-- **Theorem 26 (Joint Firewall-Elaboration Soundness Coupling):**
    When the strict four-tag firewall guards typed surface-to-core elaboration using any sound
    core equality predicate `coreEq`:
    (1) Every claim admitted from an arbitrary stream into an initially empty kernel store satisfies
        BOTH `elabTerm (substSurf c.subst c.term) = c.target` AND the commuted Tier-1 core
        identity `substCore (elabSubst c.subst) (elabTerm c.term) = c.target`;
    (2) Zero `hint`, `obs`, or `attrib` packets can bypass elaboration commutativity or smuggle
        any uncertified claim into `kernelTheorems`. -/
theorem firewall_preserves_elab_commutativity {Const : Ty → Type} {Γ Δ : Ctx} {A : Ty}
    {Obs Attrib Hyp : Type*}
    (coreEq : CoreTerm Const Δ A → CoreTerm Const Δ A → Bool)
    (hEqSound : ∀ x y, coreEq x y = true → x = y)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (st : TwoTierState (SurfElabClaim Const Γ Δ A) Hyp Obs)
    (hEmpty : st.kernelTheorems = [])
    (stream : List (ExternalReply (SurfElabClaim Const Γ Δ A) (CoreTerm Const Δ A) Obs Attrib)) :
    (∀ c ∈ (processStream (elabFirewallChecker coreEq) priorityUpdate st stream).kernelTheorems,
      elabTerm (substSurf c.subst c.term) = c.target ∧
      substCore (elabSubst c.subst) (elabTerm c.term) = c.target) ∧
    ((∀ r ∈ stream, r.tag ≠ .cert) →
      (processStream (elabFirewallChecker coreEq) priorityUpdate st stream).kernelTheorems = []) := by
  constructor
  · intro c hc
    have hsound := firewall_stream_soundness (elabFirewallChecker coreEq) priorityUpdate st stream c hc
    rw [hEmpty] at hsound
    rcases hsound with hmem | ⟨w, hw⟩
    · cases hmem
    · unfold elabFirewallChecker at hw
      simp only [Bool.and_eq_true] at hw
      have h1 : elabTerm (substSurf c.subst c.term) = w := hEqSound _ _ hw.1
      have h2 : w = c.target := hEqSound _ _ hw.2
      have helab : elabTerm (substSurf c.subst c.term) = c.target := h1.trans h2
      have hcomm : substCore (elabSubst c.subst) (elabTerm c.term) = c.target :=
        (eval_subst_commute c.subst c.term).symm.trans helab
      exact ⟨helab, hcomm⟩
  · intro hNoCert
    have hHostile : ∀ r ∈ stream, ¬ kernelAdmits (elabFirewallChecker coreEq) r := by
      intro r hr hadm
      exact hNoCert r hr hadm.1
    rw [adversarial_oracle_noninterference (elabFirewallChecker coreEq) priorityUpdate st stream hHostile]
    exact hEmpty

end AdversarialFirewallNonInterference

/-! ## Section 8: Dynamic Arrival Stability, Binary-Trie Dispatch Bounds, and Greedy Starvation Separation -/

section DeepenedKraftScheduling

private lemma listKraftSum_append (u v : List Nat) :
    listKraftSum (u ++ v) = listKraftSum u + listKraftSum v := by
  simp [listKraftSum, List.map_append, List.sum_append]

private lemma onlineKraftAlloc_go_append (st : KraftState) (r₁ r₂ : List Nat) :
    onlineKraftAlloc.go st (r₁ ++ r₂) =
      match onlineKraftAlloc.go st r₁ with
      | none => none
      | some st₁ => onlineKraftAlloc.go st₁ r₂ := by
  induction r₁ generalizing st with
  | nil =>
      simp [onlineKraftAlloc.go]
  | cons l ls ih =>
      simp only [List.cons_append, onlineKraftAlloc.go]
      cases hstep : kraftStep st l with
      | none => rfl
      | some st' => exact ih st'

private lemma onlineKraftAlloc_go_preserves_prefix (st : KraftState) (rs : List Nat)
    (st' : KraftState) (hgo : onlineKraftAlloc.go st rs = some st') :
    ∃ suf : List (List Bool),
      st'.alloc = st.alloc ++ suf ∧ suf.map List.length = rs := by
  induction rs generalizing st with
  | nil =>
      simp [onlineKraftAlloc.go] at hgo
      subst hgo
      exact ⟨[], by simp, rfl⟩
  | cons l ls ih =>
      simp only [onlineKraftAlloc.go] at hgo
      cases hstep : kraftStep st l with
      | none =>
          rw [hstep] at hgo
          cases hgo
      | some st1 =>
          rw [hstep] at hgo
          rcases ih st1 hgo with ⟨suf, halloc, hlen⟩
          unfold kraftStep at hstep
          cases hex : extractMaxLe l st.free with
          | none =>
              rw [hex] at hstep
              cases hstep
          | some br =>
              rcases br with ⟨best, rest⟩
              rw [hex] at hstep
              dsimp only at hstep
              rcases hsp_eq : splitPrefix best (l - best.length) with ⟨target, sibs⟩
              rw [hsp_eq] at hstep
              injection hstep with hst1
              subst hst1
              have hble : best.length ≤ l := (extractMaxLe_spec l st.free hex).1
              have htlen : target.length = best.length + (l - best.length) := by
                have hp := (splitPrefix_props best (l - best.length)).1
                rw [hsp_eq] at hp
                exact hp
              refine ⟨target :: suf, ?_, ?_⟩
              · rw [halloc]
                simp [List.append_assoc]
              · simp [hlen, htlen]
                omega

/-- **Theorem 27 (Dynamic Arrival Non-Interference & Prefix Stability):**
    Whenever an initial stream `reqs₁` is later extended online by ANY stream `reqs₂` of newer
    (possibly strictly higher-priority) branch requests with `listKraftSum (reqs₁ ++ reqs₂) ≤ 1`,
    the constructive online allocator produces `ws₁ ++ ws₂` extending the original code list `ws₁`
    strictly by appending: every previously registered branch `i < reqs₁.length` retains its
    exact code word, exact dyadic offset `s_i`, and exact period `2 ^ l_i`. -/
theorem kraft_online_append_preserves_existing (reqs₁ reqs₂ : List Nat)
    (hkraft : listKraftSum (reqs₁ ++ reqs₂) ≤ 1) :
    ∃ ws₁ ws₂ : List (List Bool),
      onlineKraftAlloc reqs₁ = some ws₁ ∧
      onlineKraftAlloc (reqs₁ ++ reqs₂) = some (ws₁ ++ ws₂) ∧
      ws₁.map List.length = reqs₁ ∧
      ws₂.map List.length = reqs₂ ∧
      (ws₁ ++ ws₂).Pairwise (fun u v => ¬ (u <+: v) ∧ ¬ (v <+: u)) := by
  have h1_le : listKraftSum reqs₁ ≤ 1 := by
    have hnonneg := listKraftSum_nonneg reqs₂
    rw [listKraftSum_append] at hkraft
    linarith
  rcases kraft_online_prefix_feasible reqs₁ h1_le with ⟨ws₁, halloc1, hlen1, _⟩
  rcases kraft_online_prefix_feasible (reqs₁ ++ reqs₂) hkraft with ⟨wsAll, hallocAll, hlenAll, hpwAll⟩
  unfold onlineKraftAlloc at halloc1 hallocAll
  cases hgo1 : onlineKraftAlloc.go KraftState.init reqs₁ with
  | none =>
      rw [hgo1] at halloc1
      cases halloc1
  | some st₁ =>
      rw [hgo1] at halloc1
      simp only [Option.map_some, Option.some.injEq] at halloc1
      subst halloc1
      rw [onlineKraftAlloc_go_append, hgo1] at hallocAll
      dsimp only at hallocAll
      cases hgo2 : onlineKraftAlloc.go st₁ reqs₂ with
      | none =>
          rw [hgo2] at hallocAll
          cases hallocAll
      | some st₂ =>
          rw [hgo2] at hallocAll
          simp only [Option.map_some, Option.some.injEq] at hallocAll
          subst hallocAll
          rcases onlineKraftAlloc_go_preserves_prefix st₁ reqs₂ st₂ hgo2 with ⟨ws₂, halloc2, hlen2⟩
          refine ⟨st₁.alloc, ws₂, ?_, ?_, hlen1, hlen2, ?_⟩
          · simp [onlineKraftAlloc, hgo1]
          · simp [onlineKraftAlloc, onlineKraftAlloc_go_append, hgo1, hgo2, halloc2]
          · rw [← halloc2]
            exact hpwAll

/-- **Theorem 28 (Arrival-Invariant Non-Starvation Latency Bound `s_i + 2^{l_i} T_i`):**
    Regardless of how many newer higher-priority branches `reqs₂` arrive dynamically after
    `reqs₁` (subject to `listKraftSum (reqs₁ ++ reqs₂) ≤ 1`), every pre-existing branch
    `i < reqs₁.length` preserves its exact offset `s_i < 2^{l_i}`, exact scheduled ticks
    `s_i + 2^{l_i} m`, exact shifted-window slot guarantee, and strict completion horizon
    `s_i + 2^{l_i} T_i` without displacement or starvation. -/
theorem kraft_online_wait_invariant_under_arrivals (reqs₁ reqs₂ : List Nat)
    (hkraft : listKraftSum (reqs₁ ++ reqs₂) ≤ 1) :
    ∃ (s₁ : Fin reqs₁.length → Nat)
      (sched₁ : Nat → Option (Fin reqs₁.length))
      (schedAll : Nat → Option (Fin (reqs₁ ++ reqs₂).length)),
      (∀ i : Fin reqs₁.length, s₁ i < 2 ^ reqs₁[i.1]) ∧
      (∀ (i : Fin reqs₁.length) (t : Nat),
        sched₁ t = some i → schedAll t = some ⟨i.1, by simp; omega⟩) ∧
      (∀ (i : Fin reqs₁.length) (m : Nat),
        schedAll (s₁ i + 2 ^ reqs₁[i.1] * m) = some ⟨i.1, by simp; omega⟩) ∧
      (∀ (i : Fin reqs₁.length) (t₀ k : Nat),
        k ≤ ((Finset.Ico t₀ (t₀ + 2 ^ reqs₁[i.1] * k)).filter
          (fun t => schedAll t = some ⟨i.1, by simp; omega⟩)).card) ∧
      (∀ (i : Fin reqs₁.length) (T m : Nat), m < T →
        s₁ i + 2 ^ reqs₁[i.1] * m < s₁ i + 2 ^ reqs₁[i.1] * T) := by
  rcases kraft_online_append_preserves_existing reqs₁ reqs₂ hkraft with
    ⟨ws₁, ws₂, _, _, hlen1, hlen2, hpwAll⟩
  have hcard1 : ws₁.length = reqs₁.length := by
    have := congrArg List.length hlen1; simpa using this
  have hcard2 : ws₂.length = reqs₂.length := by
    have := congrArg List.length hlen2; simpa using this
  have hlenAll : (ws₁ ++ ws₂).map List.length = reqs₁ ++ reqs₂ := by
    simp [hlen1, hlen2]
  have hcardAll : (ws₁ ++ ws₂).length = (reqs₁ ++ reqs₂).length := by
    simp [hcard1, hcard2]
  let w₁ : Fin reqs₁.length → List Bool := fun i => ws₁[i.1]'(by omega)
  let wAll : Fin (reqs₁ ++ reqs₂).length → List Bool := fun j => (ws₁ ++ ws₂)[j.1]'(by omega)
  have hw₁_len : ∀ i : Fin reqs₁.length, (w₁ i).length = reqs₁[i.1] := by
    intro i
    have hidx := congrArg (fun l => l[i.1]?) hlen1
    have hiw : i.1 < ws₁.length := by omega
    simp only [List.getElem?_map, List.getElem?_eq_getElem hiw, List.getElem?_eq_getElem i.2,
      Option.map_some, Option.some.injEq] at hidx
    exact hidx
  have hw_agree : ∀ i : Fin reqs₁.length,
      wAll ⟨i.1, by simp; omega⟩ = w₁ i := by
    intro i
    dsimp [wAll, w₁]
    exact List.getElem_append_left (by omega : i.1 < ws₁.length)
  have hpw₁ : ws₁.Pairwise (fun u v => ¬ (u <+: v) ∧ ¬ (v <+: u)) :=
    (List.pairwise_append.mp hpwAll).1
  have hpf₁ : PrefixFree w₁ := by
    intro i j hij
    have hpw' := List.pairwise_iff_getElem.mp hpw₁
    rcases lt_or_gt_of_ne (Fin.val_ne_of_ne hij) with hlt | hgt
    · exact (hpw' i.1 j.1 (by omega) (by omega) hlt).1
    · exact (hpw' j.1 i.1 (by omega) (by omega) hgt).2
  have hpfAll : PrefixFree wAll := by
    intro i j hij
    have hpw' := List.pairwise_iff_getElem.mp hpwAll
    rcases lt_or_gt_of_ne (Fin.val_ne_of_ne hij) with hlt | hgt
    · exact (hpw' i.1 j.1 (by omega) (by omega) hlt).1
    · exact (hpw' j.1 i.1 (by omega) (by omega) hgt).2
  refine ⟨fun i => bitVal (w₁ i), dyadicSched w₁, dyadicSched wAll, ?_, ?_, ?_, ?_, ?_⟩
  · intro i
    rw [← hw₁_len i]
    exact bitVal_lt_pow (w₁ i)
  · intro i t ht
    rw [dyadicSched_eq_some_iff w₁ hpf₁] at ht
    rw [dyadicSched_eq_some_iff wAll hpfAll, hw_agree i]
    exact ht
  · intro i m
    have hbound := (kraft_nonstarvation_wait_bound wAll hpfAll ⟨i.1, by simp; omega⟩).2.1 m
    rw [hw_agree i, hw₁_len i] at hbound
    exact hbound
  · intro i t₀ k
    have hwin := (kraft_nonstarvation_wait_bound wAll hpfAll ⟨i.1, by simp; omega⟩).2.2.2.1 t₀ k
    rw [hw_agree i, hw₁_len i] at hwin
    exact hwin
  · intro i T m hm
    have hlt := (kraft_nonstarvation_wait_bound w₁ hpf₁ i).2.2.2.2 T m hm
    rw [hw₁_len i] at hlt
    exact hlt.1

/-- Worst-case LSB binary-trie lookup steps at global tick `t` (traversing `|w i|` bit edges plus
    `1` leaf hit when branch `i` owns tick `t`, or at most `maxLen + 1` steps on an idle tick). -/
def trieDispatchSteps {n : Nat} (w : Fin n → List Bool) (t : Nat) : Nat :=
  match dyadicSched w t with
  | some i => (w i).length + 1
  | none => (Finset.univ.sup (fun i : Fin n => (w i).length)) + 1

/-- Active-slot trie lookup steps at global tick `t` (`|w i| + 1` on allocated ticks, `0` on idle). -/
def activeDispatchSteps {n : Nat} (w : Fin n → List Bool) (t : Nat) : Nat :=
  match dyadicSched w t with
  | some i => (w i).length + 1
  | none => 0

/-- **Theorem 29 (Exact Binary-Trie Dispatch-Overhead Upper Bound & Hyperperiod Entropy Identity):**
    For every prefix-free code family `w : Fin n → List Bool` with maximum code length
    `M = sup_i |w i|`:
    (1) Every single tick completes trie dispatch in at most `M + 1` operations (independent of
        total branch count `n`, time `t`, and frontier queue size);
    (2) Every tick owned by branch `i` completes trie dispatch in exactly `|w i| + 1` operations;
    (3) Over a complete hyperperiod `[0, 2 ^ M)`, total active dispatch operations equal
        `∑ i, 2 ^ (M - |w i|) * (|w i| + 1)`, so the exact mean active dispatch cost per tick
        equals the Kraft-weighted code-length expectation `∑ i, (|w i| + 1) / 2 ^ |w i|`. -/
theorem kraft_trie_dispatch_cost_bounded {n : Nat} (w : Fin n → List Bool) (hpf : PrefixFree w) :
    let M := Finset.univ.sup (fun i : Fin n => (w i).length)
    (∀ t : Nat, trieDispatchSteps w t ≤ M + 1) ∧
    (∀ (i : Fin n) (m : Nat),
      trieDispatchSteps w (bitVal (w i) + 2 ^ (w i).length * m) = (w i).length + 1) ∧
    ((∑ t ∈ Finset.range (2 ^ M), activeDispatchSteps w t) =
      ∑ i : Fin n, 2 ^ (M - (w i).length) * ((w i).length + 1)) ∧
    (((∑ t ∈ Finset.range (2 ^ M), activeDispatchSteps w t : Nat) : Rat) / (2 ^ M : Rat) =
      ∑ i : Fin n, (((w i).length + 1 : Nat) : Rat) / (2 ^ (w i).length : Rat)) := by
  intro M
  have h1 : ∀ t : Nat, trieDispatchSteps w t ≤ M + 1 := by
    intro t
    unfold trieDispatchSteps
    cases dyadicSched w t with
    | none => exact le_refl _
    | some i =>
        dsimp only
        have hle : (w i).length ≤ M :=
          Finset.le_sup (f := fun j : Fin n => (w j).length) (Finset.mem_univ i)
        omega
  have h2 : ∀ (i : Fin n) (m : Nat),
      trieDispatchSteps w (bitVal (w i) + 2 ^ (w i).length * m) = (w i).length + 1 := by
    intro i m
    unfold trieDispatchSteps
    have hown := (kraft_nonstarvation_wait_bound w hpf i).2.1 m
    rw [hown]
  let S : Fin n → Finset Nat :=
    fun i => (Finset.range (2 ^ M)).filter (fun t => dyadicSched w t = some i)
  have hcard : ∀ i : Fin n, (S i).card = 2 ^ (M - (w i).length) := by
    intro i
    have hle : (w i).length ≤ M :=
      Finset.le_sup (f := fun j : Fin n => (w j).length) (Finset.mem_univ i)
    have hpow : 2 ^ M = 2 ^ (w i).length * 2 ^ (M - (w i).length) := by
      rw [← pow_add, Nat.add_sub_of_le hle]
    dsimp [S]
    rw [hpow]
    exact dyadicSched_exact_count w hpf i (2 ^ (M - (w i).length))
  have hdisj : Set.PairwiseDisjoint (Finset.univ : Finset (Fin n)) S := by
    intro i _ j _ hij
    change Disjoint (S i) (S j)
    rw [Finset.disjoint_left]
    intro t hti htj
    simp only [S, Finset.mem_filter] at hti htj
    have : some i = some j := hti.2.symm.trans htj.2
    exact hij (Option.some.inj this)
  have hsub : Finset.univ.biUnion S ⊆ Finset.range (2 ^ M) := by
    intro t ht
    rcases Finset.mem_biUnion.mp ht with ⟨i, _, hti⟩
    exact (Finset.mem_filter.mp hti).1
  have hzero_outside : ∀ t ∈ Finset.range (2 ^ M),
      t ∉ Finset.univ.biUnion S → activeDispatchSteps w t = 0 := by
    intro t ht hnot
    unfold activeDispatchSteps
    cases hd : dyadicSched w t with
    | none => rfl
    | some i =>
        exfalso
        apply hnot
        refine Finset.mem_biUnion.mpr ⟨i, Finset.mem_univ i, ?_⟩
        exact Finset.mem_filter.mpr ⟨ht, hd⟩
  have h3 : (∑ t ∈ Finset.range (2 ^ M), activeDispatchSteps w t) =
      ∑ i : Fin n, 2 ^ (M - (w i).length) * ((w i).length + 1) := by
    have hrestrict : (∑ t ∈ Finset.range (2 ^ M), activeDispatchSteps w t) =
        ∑ t ∈ Finset.univ.biUnion S, activeDispatchSteps w t := by
      symm
      exact Finset.sum_subset hsub hzero_outside
    rw [hrestrict, Finset.sum_biUnion hdisj]
    refine Finset.sum_congr rfl ?_
    intro i _
    have hconst : ∀ t ∈ S i, activeDispatchSteps w t = (w i).length + 1 := by
      intro t ht
      have hdt := (Finset.mem_filter.mp ht).2
      simp [activeDispatchSteps, hdt]
    rw [Finset.sum_congr rfl hconst, Finset.sum_const, smul_eq_mul, hcard i]
  have h4 : (((∑ t ∈ Finset.range (2 ^ M), activeDispatchSteps w t : Nat) : Rat) / (2 ^ M : Rat)) =
      ∑ i : Fin n, (((w i).length + 1 : Nat) : Rat) / (2 ^ (w i).length : Rat) := by
    rw [h3]
    push_cast
    rw [Finset.sum_div]
    refine Finset.sum_congr rfl ?_
    intro i _
    have hle : (w i).length ≤ M :=
      Finset.le_sup (f := fun j : Fin n => (w j).length) (Finset.mem_univ i)
    have hpowR : (2 ^ M : Rat) = (2 ^ (w i).length : Rat) * (2 ^ (M - (w i).length) : Rat) := by
      rw [← pow_add, Nat.add_sub_of_le hle]
    have hp1 : (2 ^ (w i).length : Rat) ≠ 0 := by positivity
    have hp2 : (2 ^ (M - (w i).length) : Rat) ≠ 0 := by positivity
    rw [hpowR]
    field_simp [hp1, hp2]
  exact ⟨h1, h2, h3, h4⟩

/-- Greedy static-priority scheduler choosing between a high-priority branch (`0`) and a
    low-priority / abductive branch (`1`): whenever `p₁ ≤ p₀`, greedy always picks `0`. -/
def greedyPairSched (p₀ p₁ : Nat) (_t : Nat) : Fin 2 :=
  if p₁ ≤ p₀ then 0 else 1

/-- **Theorem 30 (Formal Starvation Separation: Greedy Priority Queues vs. Kraft--Chaitin Scheduling):**
    Whenever a deceptive heuristic assigns priority `p₀ ≥ p₁` to a dominant branch `0` over a
    low-prior or abductive branch `1`, while dyadic code lengths `l₀, l₁` satisfy `2^{-l₀} + 2^{-l₁} ≤ 1`:
    (1) Under greedy priority scheduling, branch `1` receives `0` slots across EVERY finite horizon `H`;
    (2) Under constructive online Kraft--Chaitin scheduling for `[l₀, l₁]`, branch `1` receives
        exact `k` slots in `[0, 2^{l₁} * k)` and at least `k` slots in every shifted window
        `[t₀, t₀ + 2^{l₁} * k)`, yielding unbounded starvation separation `0 < k` for every `k ≥ 1`. -/
theorem kraft_greedy_starvation_separation (p₀ p₁ l₀ l₁ : Nat)
    (hdom : p₁ ≤ p₀) (hkraft : codeWeight l₀ + codeWeight l₁ ≤ 1) :
    (∀ H : Nat, ((Finset.range H).filter (fun t => greedyPairSched p₀ p₁ t = 1)).card = 0) ∧
    (∃ (s : Fin 2 → Nat) (sched : Nat → Option (Fin 2)),
      s 1 < 2 ^ l₁ ∧
      (∀ k : Nat,
        ((Finset.range (2 ^ l₁ * k)).filter (fun t => sched t = some 1)).card = k) ∧
      (∀ t₀ k : Nat,
        k ≤ ((Finset.Ico t₀ (t₀ + 2 ^ l₁ * k)).filter (fun t => sched t = some 1)).card) ∧
      (∀ k : Nat, 1 ≤ k →
        ((Finset.range (2 ^ l₁ * k)).filter (fun t => greedyPairSched p₀ p₁ t = 1)).card <
        ((Finset.range (2 ^ l₁ * k)).filter (fun t => sched t = some 1)).card)) := by
  have hgreedy : ∀ H : Nat,
      ((Finset.range H).filter (fun t => greedyPairSched p₀ p₁ t = 1)).card = 0 := by
    intro H
    rw [Finset.card_eq_zero, Finset.filter_eq_empty_iff]
    intro t _
    simp [greedyPairSched, hdom]
  refine ⟨hgreedy, ?_⟩
  have hlist : listKraftSum [l₀, l₁] ≤ 1 := by
    simpa [listKraftSum] using hkraft
  rcases kraft_chaitin_online_nonstarvation [l₀, l₁] hlist with
    ⟨s, sched, hs, _, hexact, hwin⟩
  refine ⟨s, sched, ?_, ?_, ?_, ?_⟩
  · simpa using hs 1
  · intro k
    simpa using hexact 1 k
  · intro t₀ k
    simpa using hwin 1 t₀ k
  · intro k hk
    rw [hgreedy (2 ^ l₁ * k)]
    have heq : ((Finset.range (2 ^ l₁ * k)).filter (fun t => sched t = some 1)).card = k := by
      simpa using hexact 1 k
    omega

end DeepenedKraftScheduling

/-! ## Phase VI Closure: Mutable-Checker `OBS` Poisoning vs. Immutable Kernel Firewall -/

section PhaseVIMutableVsImmutableFirewall

/-- Stateful two-tier firewall in which incoming `obs` packets can mutate `activeChecker`
    via `checkerUpdate`, faithfully modeling the P17-1 engine vulnerability where staging
    candidate rules refreshes the kernel checker (`_refresh_checker`). -/
structure MutableCheckerState (Claim Proof Obs : Type*) where
  kernelTheorems : List Claim
  activeChecker : Claim → Proof → Bool
  abductiveLog : List Obs

/-- Single-step transition of a mutable-checker firewall: `obs` packets update `activeChecker`,
    and subsequent `cert` packets are checked against the mutated `st.activeChecker`. -/
def processMutableReply {Claim Proof Obs Attrib : Type*}
    (checkerUpdate : Obs → (Claim → Proof → Bool) → (Claim → Proof → Bool))
    (st : MutableCheckerState Claim Proof Obs)
    (r : ExternalReply Claim Proof Obs Attrib) : MutableCheckerState Claim Proof Obs :=
  match r.tag with
  | .cert =>
      match r.proofPayload with
      | some p =>
          if st.activeChecker r.claim p = true then
            { st with kernelTheorems := r.claim :: st.kernelTheorems }
          else
            st
      | none => st
  | .obs =>
      match r.obsPayload with
      | some o =>
          { st with
            activeChecker := checkerUpdate o st.activeChecker
            abductiveLog := o :: st.abductiveLog }
      | none => st
  | .hint => st
  | .attrib => st

/-- Fold a mutable-checker firewall over a finite stream of external replies. -/
def processMutableStream {Claim Proof Obs Attrib : Type*}
    (checkerUpdate : Obs → (Claim → Proof → Bool) → (Claim → Proof → Bool))
    (st : MutableCheckerState Claim Proof Obs)
    (stream : List (ExternalReply Claim Proof Obs Attrib)) :
    MutableCheckerState Claim Proof Obs :=
  stream.foldl (processMutableReply checkerUpdate) st

/-- Concrete sound base checker over coordinate-sum pairs `(startSum, goalSum)`: core rules
    never decrease coordinate sum, so only claims with `c.1 ≤ c.2` are soundly derivable. -/
def monotoneBaseChecker (c : Nat × Nat) (p : Bool) : Bool :=
  p && decide (c.1 ≤ c.2)

/-- Mutable checker updater modeling self-declared-weight rule staging (`w ≥ 2`): an `obs`
    packet `(claim, weight)` with `weight ≥ 2` adds `claim` to the accepted checker rules. -/
def weightStagedCheckerUpdate (o : (Nat × Nat) × Nat)
    (chk : (Nat × Nat) → Bool → Bool) : (Nat × Nat) → Bool → Bool :=
  fun c p => chk c p || (p && decide (2 ≤ o.2) && decide (c = o.1))

/-- **Phase VI Closure Theorem (`mutable_checker_poisoning_witness`):**
    Closes the §5 false non-interference overclaim in P17 (Report H, P17-1):
    When untrusted `OBS` packets are allowed to mutate the checker used by the firewall
    (`processMutableStream`), an explicit 2-packet stream `[obsPoison, certFalse]` causes
    the unprovable false claim `(10, 0)` (violating `c.1 ≤ c.2`, rejected by `monotoneBaseChecker`
    for every proof `p`) to be ADMITTED into `kernelTheorems`. By contrast, running the exact
    same stream through the immutable-checker firewall `processStream monotoneBaseChecker`
    admits zero theorems and rejects `(10, 0)`. -/
theorem mutable_checker_poisoning_witness :
    let falseClaim : Nat × Nat := (10, 0)
    let obsPoison : ExternalReply (Nat × Nat) Bool ((Nat × Nat) × Nat) Unit :=
      { tag := .obs, claim := (0, 0), proofPayload := none,
        obsPayload := some (falseClaim, 5), attribPayload := none }
    let certFalse : ExternalReply (Nat × Nat) Bool ((Nat × Nat) × Nat) Unit :=
      { tag := .cert, claim := falseClaim, proofPayload := some true,
        obsPayload := none, attribPayload := none }
    let stream := [obsPoison, certFalse]
    let stMut : MutableCheckerState (Nat × Nat) Bool ((Nat × Nat) × Nat) :=
      { kernelTheorems := [], activeChecker := monotoneBaseChecker, abductiveLog := [] }
    let stImm : TwoTierState (Nat × Nat) Nat ((Nat × Nat) × Nat) :=
      { kernelTheorems := [], searchPriority := fun _ => 0, abductiveLog := [] }
    (¬ (falseClaim.1 ≤ falseClaim.2)) ∧
    (∀ p : Bool, monotoneBaseChecker falseClaim p = false) ∧
    falseClaim ∈ (processMutableStream weightStagedCheckerUpdate stMut stream).kernelTheorems ∧
    falseClaim ∉ (processStream monotoneBaseChecker (fun _ pr => pr) stImm stream).kernelTheorems := by
  dsimp only
  refine ⟨by omega, ?_, ?_, ?_⟩
  · intro p
    cases p <;> decide
  · simp [processMutableStream, processMutableReply, weightStagedCheckerUpdate, monotoneBaseChecker]
  · simp [processStream, processReply, monotoneBaseChecker]

/-- **Phase VI Closure Theorem (`immutable_kernel_checker_blocks_obs_poisoning`):**
    Paired soundness guarantee for P17 (Report H, P17-1):
    When the firewall is bound strictly to an immutable base checker `baseChecker` that only
    accepts claims satisfying `SoundClaim` (`∀ c p, baseChecker c p = true → SoundClaim c`),
    then across ANY finite stream of arbitrarily interleaved `obs`, `hint`, `attrib`, and
    `cert` packets:
    (1) Every theorem in `(processStream baseChecker priorityUpdate st stream).kernelTheorems`
        satisfies `SoundClaim` (assuming `st.kernelTheorems` initially does);
    (2) NO false claim `cFalse` (`¬ SoundClaim cFalse`) can EVER be admitted into
        `kernelTheorems` by `processStream`;
    (3) Equivalently, in `processMutableStream`, enforcing a no-op checker update
        (`fun _ chk => chk`) keeps `activeChecker` identically equal to `baseChecker` and
        blocks `cFalse` from ever entering `kernelTheorems`. -/
theorem immutable_kernel_checker_blocks_obs_poisoning
    {Claim Proof Obs Attrib Hyp : Type*}
    (SoundClaim : Claim → Prop)
    (baseChecker : Claim → Proof → Bool)
    (hBaseSound : ∀ c p, baseChecker c p = true → SoundClaim c)
    (priorityUpdate : Obs → (Hyp → Nat) → (Hyp → Nat))
    (st : TwoTierState Claim Hyp Obs)
    (hInitSound : ∀ c ∈ st.kernelTheorems, SoundClaim c)
    (stMut : MutableCheckerState Claim Proof Obs)
    (hMutInitSound : ∀ c ∈ stMut.kernelTheorems, SoundClaim c)
    (hMutBase : stMut.activeChecker = baseChecker)
    (stream : List (ExternalReply Claim Proof Obs Attrib))
    (cFalse : Claim) (hFalse : ¬ SoundClaim cFalse) :
    (∀ c ∈ (processStream baseChecker priorityUpdate st stream).kernelTheorems, SoundClaim c) ∧
    (cFalse ∉ (processStream baseChecker priorityUpdate st stream).kernelTheorems) ∧
    (processMutableStream (fun _ chk => chk) stMut stream).activeChecker = baseChecker ∧
    (cFalse ∉ (processMutableStream (fun _ chk => chk) stMut stream).kernelTheorems) := by
  have hImmSound :
      ∀ c ∈ (processStream baseChecker priorityUpdate st stream).kernelTheorems, SoundClaim c := by
    intro c hc
    rcases firewall_stream_soundness baseChecker priorityUpdate st stream c hc with hOld | ⟨p, hp⟩
    · exact hInitSound c hOld
    · exact hBaseSound c p hp
  have hMutInv :
      ∀ (s : MutableCheckerState Claim Proof Obs)
        (xs : List (ExternalReply Claim Proof Obs Attrib)),
        s.activeChecker = baseChecker →
        (∀ c ∈ s.kernelTheorems, SoundClaim c) →
        (processMutableStream (fun _ chk => chk) s xs).activeChecker = baseChecker ∧
        (∀ c ∈ (processMutableStream (fun _ chk => chk) s xs).kernelTheorems, SoundClaim c) := by
    intro s xs
    induction xs generalizing s with
    | nil =>
        intro hChk hSnd
        exact ⟨hChk, hSnd⟩
    | cons r rs ih =>
        intro hChk hSnd
        simp only [processMutableStream, List.foldl_cons]
        apply ih
        · cases r with
          | mk tag claim proofPayload obsPayload attribPayload =>
              cases tag with
              | cert =>
                  cases proofPayload with
                  | none => exact hChk
                  | some p =>
                      simp only [processMutableReply]
                      split_ifs <;> exact hChk
              | obs =>
                  cases obsPayload <;> exact hChk
              | hint => exact hChk
              | attrib => exact hChk
        · intro c hc
          cases r with
          | mk tag claim proofPayload obsPayload attribPayload =>
              cases tag with
              | cert =>
                  cases proofPayload with
                  | none => exact hSnd c hc
                  | some p =>
                      simp only [processMutableReply] at hc
                      split_ifs at hc with hPass
                      · simp only [List.mem_cons] at hc
                        rcases hc with rfl | hOld
                        · rw [hChk] at hPass
                          exact hBaseSound c p hPass
                        · exact hSnd c hOld
                      · exact hSnd c hc
              | obs =>
                  cases obsPayload with
                  | none => exact hSnd c hc
                  | some o => exact hSnd c hc
              | hint => exact hSnd c hc
              | attrib => exact hSnd c hc
  have hMutRes := hMutInv stMut stream hMutBase hMutInitSound
  refine ⟨hImmSound, fun hIn => hFalse (hImmSound cFalse hIn), hMutRes.1,
    fun hIn => hFalse (hMutRes.2 cFalse hIn)⟩

end PhaseVIMutableVsImmutableFirewall

/-! ## Phase VIII: Surface-Syntax Quotienting & Bijective vs. Non-Bijective HyperAffineOp -/

section PhaseVIIISyntaxQuotientAndBijectiveHyperAffine

/-- **Phase VIII Theorem (`elabTerm_quotients_surface_syntax`):**
    Raw Tier-2 surface syntax distinguishes `SurfTerm.dupBranch e` from `SurfTerm.pair e e`
    before elaboration, while macro elaboration `elabTerm` strictly quotients both surface
    presentations to the exact same Tier-1 core term. -/
theorem elabTerm_quotients_surface_syntax {Const : Ty → Type} {Γ : Ctx} {A : Ty}
    (e : SurfTerm Const Γ A) :
    SurfTerm.dupBranch e ≠ SurfTerm.pair e e ∧
    elabTerm (SurfTerm.dupBranch e) = elabTerm (SurfTerm.pair e e) := by
  constructor
  · intro h
    cases h
  · rfl

/-- Genuine invertible element of the hyperoctahedral affine group `B_n ⋊ ℤ^n`, extending
    `HyperAffineOp n` with the coordinate-bijectivity obligation `Function.Bijective perm`. -/
structure BijectiveHyperAffineOp (n : Nat) extends HyperAffineOp n where
  perm_bijective : Function.Bijective perm

/-- **Phase VIII Theorem (`bijectiveHyperAffine_injective`):**
    Every `BijectiveHyperAffineOp n` acts injectively on `n`-register obligation states
    `Fin n → Int`. -/
theorem bijectiveHyperAffine_injective {n : Nat} (op : BijectiveHyperAffineOp n) :
    Function.Injective op.toHyperAffineOp.apply := by
  intro x y hxy
  funext j
  obtain ⟨i, hi⟩ := op.perm_bijective.2 j
  have heq : op.signs i * x (op.perm i) + op.shift i =
      op.signs i * y (op.perm i) + op.shift i := congrFun hxy i
  rw [hi] at heq
  rcases op.sign_unit i with hs | hs <;> simp only [hs, one_mul, neg_one_mul] at heq <;> omega

/-- **Phase VIII Theorem (`bijectiveHyperAffine_bijective`):**
    Every `BijectiveHyperAffineOp n` acts bijectively on `n`-register obligation states
    `Fin n → Int`, with explicit algebraic inverse constructed via `Equiv.ofBijective`. -/
theorem bijectiveHyperAffine_bijective {n : Nat} (op : BijectiveHyperAffineOp n) :
    Function.Bijective op.toHyperAffineOp.apply := by
  refine ⟨bijectiveHyperAffine_injective op, ?_⟩
  intro y
  let e : Fin n ≃ Fin n := Equiv.ofBijective op.perm op.perm_bijective
  refine ⟨fun j => op.signs (e.symm j) * (y (e.symm j) - op.shift (e.symm j)), ?_⟩
  funext i
  have hsymm : e.symm (op.perm i) = i := e.symm_apply_apply i
  simp only [HyperAffineOp.apply, hsymm]
  rcases op.sign_unit i with hs | hs <;> rw [hs] <;> ring

/-- **Phase VIII Theorem (`nonbijective_hyperAffine_not_injective`):**
    Explicit `n = 2` witness (`perm := fun _ => 0`, `signs := 1`, `shift := 0`) proving that
    an unrestricted `HyperAffineOp 2` admits non-bijective coordinate maps that collapse
    distinct states `(0, 0)` and `(0, 1)` to the same output and therefore fail injectivity. -/
theorem nonbijective_hyperAffine_not_injective :
    ∃ op : HyperAffineOp 2,
      ¬ Function.Bijective op.perm ∧ ¬ Function.Injective op.apply := by
  let duplicateFirst : HyperAffineOp 2 := {
    perm := fun _ => 0
    signs := fun _ => 1
    shift := fun _ => 0
    sign_unit := fun _ => Or.inl rfl
  }
  refine ⟨duplicateFirst, ?_, ?_⟩
  · intro hbij
    have h01 : (0 : Fin 2) = 1 := hbij.1 (show duplicateFirst.perm 0 = duplicateFirst.perm 1 from rfl)
    exact absurd h01 (by decide)
  · intro hinj
    let x : Fin 2 → Int := fun _ => 0
    let y : Fin 2 → Int := fun i => if i = 0 then 0 else 1
    have he : duplicateFirst.apply x = duplicateFirst.apply y := by
      funext i
      rfl
    have bad : (0 : Int) = 1 := congrFun (hinj he) 1
    exact zero_ne_one bad

end PhaseVIIISyntaxQuotientAndBijectiveHyperAffine

end Noetarium.Semantics.SearchOpenLanguage

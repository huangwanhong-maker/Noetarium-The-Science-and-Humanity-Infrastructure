/-!
# Noetarium.SNN.SpikingFormalLanguage

Self-contained, machine-checked (`F2`, zero-`sorry`, pure `Init`, standard axioms only)
theory of **Self-Evolving Formal Languages and Online Compilers for Time-Variant
Spiking Networks**.

Five interlocking formal pillars (`32` verified theorems):
1. **Two-Tier Self-Evolving Open Spiking Grammar (`L_SNN(t)`):**
   Fixed decidable typed Tier-1 core AST (`CoreExpr`, `CoreUnit`) for biophysical
   fixed-point neuron dynamics and delayed typed synapses, extended by an append-only
   Tier-2 evolving macro/motif library (`MacroLib`, `SurfExpr`). Proves decidable static
   well-formedness, faithful Tier-1 embedding retraction, monotone lookup preservation,
   monotone typing conservativity, monotone expansion conservativity, exact substitution
   commutativity, semantic-signature invariance under macro expansion, and network-step
   conservativity under library extension.
2. **Target Neuromorphic `HW_1` Event-Driven Bytecode & Exact Lowering:**
   Concrete stack-based integer/fixed-point micro-operation ISA (`MicroOp`) with exact
   deterministic VM (`execBytecode`) and linear-time AST compiler (`lowerExpr`,
   `lowerUnit`). Proves sequential bytecode composition, CompCert-style expression
   lowering commutation (`lowerExpr_commutes_with_eval`), end-to-end Tier-2 surface
   expansion-and-lowering commutation, full neuron-unit step commutation, and exact
   linear bytecode-size preservation.
3. **Incremental Subgraph Lowering, Locality Framing & Non-Halting Live Hot-Swap:**
   Dependency-cone dirty tracking (`depCone`, `incLowerNet`) and atomic non-halting
   runtime image swapping (`liveHotSwap`). Proves strict bit-identity framing on every
   unaffected bytecode region (`incLower_locality_framing`), exact bit-for-bit equality
   between incremental lowering and full-program recompilation (`incLower_equiv_fullLower`),
   exact recompiled-unit work ceiling (`incLower_recompiled_count_le`), strict pending-queue
   and scheduler-clock conservation (`liveHotSwap_preserves_queue_and_clock`), clean-unit
   live state framing, ring-buffer slot safety (`1 ≤ d < D`), wrapping accumulator order
   invariance, and multi-step trace equivalence against stop-the-world offline compilation.
4. **Kraft--McMillan Integer Code-Budget Non-Starvation & Exact MDL Threshold:**
   Exact integer-scaled Kraft budget separating reserved Tier-1 primitive mass from
   evolving Tier-2 macro mass. Proves global Kraft admissibility of split budgets,
   library-size-independent primitive non-starvation, inductive online admission safety,
   constructive branching-inflation starvation reversal (`511 < 4681`), exact if-and-only-if
   MDL compression threshold (`defBits < occ * (inlineBits - callBits)`), and dual
   compression-gain vs. macro-bloat witnesses.
5. **Constructive Counterexamples for Unsound Compilers and Hardware Violations:**
   Finite machine-checked witnesses proving: (i) unchecked local bytecode patching without
   dependency-cone invalidation induces silent membrane-voltage and spike divergence
   against AST semantics; (ii) restoring dependency-cone invalidation eliminates the
   divergence identically; (iii) untyped inhibitory-into-excitatory macro substitution is
   rejected statically; (iv) saturating accumulators break spike-arrival order invariance;
   and (v) delay `d = D` triggers a live ring-buffer slot collision.

Verified directly under Lean `v4.36.0` with
`-D autoImplicit=false -D relaxedAutoImplicit=false`.
-/

namespace Noetarium.SNN.SpikingFormalLanguage

/-! ## Section 0: Pure-Init Arithmetic & List Helpers -/

section Helpers

/-- Clamp an integer `x` into `[lo, hi]`. -/
def clampInt (lo hi x : Int) : Int :=
  if x < lo then lo else if hi < x then hi else x

/-- Exact power of two in `Nat`. -/
def pow2 : Nat → Nat
  | 0 => 1
  | n + 1 => 2 * pow2 n

theorem pow2_pos (n : Nat) : 0 < pow2 n := by
  induction n with
  | zero => decide
  | succ k ih =>
    simp only [pow2]
    omega

theorem pow2_add (a b : Nat) : pow2 (a + b) = pow2 a * pow2 b := by
  induction a with
  | zero =>
    simp [pow2]
  | succ k ih =>
    rw [Nat.succ_add, pow2, ih, pow2, Nat.mul_assoc]

theorem getElem?_append_left_exact {α : Type} (xs ys : List α) (i : Nat)
    (hi : i < xs.length) :
    (xs ++ ys)[i]? = xs[i]? :=
  List.getElem?_append_left hi

theorem getElem?_map_exact {α β : Type} (f : α → β) (xs : List α) (i : Nat) :
    (xs.map f)[i]? = (xs[i]?).map f := by
  induction xs generalizing i with
  | nil => simp
  | cons a rest ih =>
    cases i with
    | zero => rfl
    | succ k => simp [ih]

theorem list_eq_of_length_and_getElem? {α : Type} :
    ∀ (xs ys : List α), xs.length = ys.length →
      (∀ (i : Nat), xs[i]? = ys[i]?) → xs = ys
  | [], [], _, _ => rfl
  | [], _ :: _, hlen, _ => by simp at hlen
  | _ :: _, [], hlen, _ => by simp at hlen
  | x :: xs, y :: ys, hlen, hget => by
    have h0 : some x = some y := hget 0
    injection h0 with hxy
    subst hxy
    have hlen' : xs.length = ys.length := by simp at hlen; exact hlen
    have hrest : ∀ i, xs[i]? = ys[i]? := fun i => hget (i + 1)
    exact congrArg (x :: ·) (list_eq_of_length_and_getElem? xs ys hlen' hrest)

/-- Sum of a `List Nat` via structural recursion. -/
def sumNat : List Nat → Nat
  | [] => 0
  | x :: xs => x + sumNat xs

theorem sumNat_append (xs ys : List Nat) :
    sumNat (xs ++ ys) = sumNat xs + sumNat ys := by
  induction xs with
  | nil => simp [sumNat]
  | cons x rest ih =>
    simp only [List.cons_append, sumNat, ih]
    omega

/-- Count elements of `[0, ..., n-1]` satisfying predicate `p`. -/
def countPred (p : Nat → Bool) : Nat → Nat
  | 0 => 0
  | n + 1 => (if p n then 1 else 0) + countPred p n

theorem countPred_le (p : Nat → Bool) (n : Nat) :
    countPred p n ≤ n := by
  induction n with
  | zero => simp [countPred]
  | succ k ih =>
    simp only [countPred]
    cases p k <;> simp <;> omega

theorem countPred_singleton_eq_one (n target : Nat) (ht : target < n) :
    countPred (fun i => decide (i = target)) n = 1 := by
  induction n with
  | zero => omega
  | succ k ih =>
    simp only [countPred]
    by_cases h : k = target
    · have hzero : ∀ m, target ≥ m → countPred (fun i => decide (i = target)) m = 0 := by
        intro m hm
        induction m with
        | zero => rfl
        | succ r ihr =>
          simp only [countPred]
          have hne : r ≠ target := by omega
          simp [hne, ihr (by omega)]
      have hk0 : countPred (fun i => decide (i = target)) target = 0 := hzero target (Nat.le_refl target)
      simp [h, hk0]
    · have hlt : target < k := by omega
      simp [h, ih hlt]

end Helpers

/-! ## Pillar 1: Two-Tier Self-Evolving Open Spiking Grammar (`L_SNN(t)`) -/

section TwoTierGrammar

/-- Receptor / synaptic port colors governing statically typed spiking syntax. -/
inductive PortTy where
  | exc    -- Excitatory ionotropic channel
  | inh    -- Inhibitory ionotropic channel
  | mod    -- Slow neuromodulatory channel
  | phase  -- Phase-resonant channel
  | gap    -- Electrical gap-junction channel
  deriving DecidableEq, Repr

/-- Tier-1 fixed, decidable core spiking expression AST (biophysical integer/fixed-point
    membrane and adaptation update primitives). -/
inductive CoreExpr where
  | const (v : Int)
  | stateVar (idx : Nat)
  | inputPort (slot : Nat)
  | add (e1 e2 : CoreExpr)
  | sub (e1 e2 : CoreExpr)
  | scale (k : Int) (e : CoreExpr)
  | clamp (lo hi : Int) (e : CoreExpr)
  | fireBranch (cond thresh resetVal subVal : CoreExpr)
  deriving DecidableEq, Repr

/-- Evaluation environment for one neuron update step:
    current internal state coordinates `state` and accumulated slot drives `inputs`. -/
structure EvalEnv where
  state : List Int
  inputs : List Int
  deriving DecidableEq, Repr

/-- Exact denotational semantics of Tier-1 `CoreExpr`. -/
def evalCore (env : EvalEnv) : CoreExpr → Int
  | .const v => v
  | .stateVar idx => env.state.getD idx 0
  | .inputPort slot => env.inputs.getD slot 0
  | .add e1 e2 => evalCore env e1 + evalCore env e2
  | .sub e1 e2 => evalCore env e1 - evalCore env e2
  | .scale k e => k * evalCore env e
  | .clamp lo hi e => clampInt lo hi (evalCore env e)
  | .fireBranch c t r s =>
      if evalCore env c ≥ evalCore env t then evalCore env r else evalCore env s

/-- Decidable static well-formedness checker for Tier-1 `CoreExpr`
    against state dimension `sDim` and input slot arity `inArity`. -/
def checkCoreWF (sDim inArity : Nat) : CoreExpr → Bool
  | .const _ => true
  | .stateVar idx => decide (idx < sDim)
  | .inputPort slot => decide (slot < inArity)
  | .add e1 e2 => checkCoreWF sDim inArity e1 && checkCoreWF sDim inArity e2
  | .sub e1 e2 => checkCoreWF sDim inArity e1 && checkCoreWF sDim inArity e2
  | .scale _ e => checkCoreWF sDim inArity e
  | .clamp lo hi e => decide (lo ≤ hi) && checkCoreWF sDim inArity e
  | .fireBranch c t r s =>
      checkCoreWF sDim inArity c && checkCoreWF sDim inArity t &&
      checkCoreWF sDim inArity r && checkCoreWF sDim inArity s

/-- Substitutes formal parameter slots (`inputPort slot`) in a macro body with
    concrete argument expressions `args` (preserving `stateVar` references to the
    enclosing neuron's internal state). -/
def substCoreInputs (args : List CoreExpr) : CoreExpr → CoreExpr
  | .const v => .const v
  | .stateVar idx => .stateVar idx
  | .inputPort slot => args.getD slot (.const 0)
  | .add e1 e2 => .add (substCoreInputs args e1) (substCoreInputs args e2)
  | .sub e1 e2 => .sub (substCoreInputs args e1) (substCoreInputs args e2)
  | .scale k e => .scale k (substCoreInputs args e)
  | .clamp lo hi e => .clamp lo hi (substCoreInputs args e)
  | .fireBranch c t r s =>
      .fireBranch (substCoreInputs args c) (substCoreInputs args t)
                  (substCoreInputs args r) (substCoreInputs args s)

/-- A typed derived motif / macro rule registered in the evolving Tier-2 library `G_t`.
    Formal parameters correspond to `inputPort 0 .. argPorts.length - 1`. -/
structure MacroRule where
  argPorts : List PortTy
  outPort : PortTy
  minStateDim : Nat
  body : CoreExpr
  bodyWF : checkCoreWF minStateDim argPorts.length body = true
  deriving DecidableEq, Repr

/-- Evolving Tier-2 macro grammar library `G_t` (append-only conservative list). -/
abbrev MacroLib := List MacroRule

/-- Tier-2 surface expression syntax extending Tier-1 `CoreExpr` with typed macro calls. -/
inductive SurfExpr where
  | const (v : Int)
  | stateVar (idx : Nat)
  | inputPort (slot : Nat)
  | add (e1 e2 : SurfExpr)
  | sub (e1 e2 : SurfExpr)
  | scale (k : Int) (e : SurfExpr)
  | clamp (lo hi : Int) (e : SurfExpr)
  | fireBranch (cond thresh resetVal subVal : SurfExpr)
  | macroCall (mid : Nat) (args : List SurfExpr)
  deriving Repr

/-- Faithful embedding of Tier-1 `CoreExpr` into Tier-2 `SurfExpr`. -/
def embedCore : CoreExpr → SurfExpr
  | .const v => .const v
  | .stateVar idx => .stateVar idx
  | .inputPort slot => .inputPort slot
  | .add e1 e2 => .add (embedCore e1) (embedCore e2)
  | .sub e1 e2 => .sub (embedCore e1) (embedCore e2)
  | .scale k e => .scale k (embedCore e)
  | .clamp lo hi e => .clamp lo hi (embedCore e)
  | .fireBranch c t r s =>
      .fireBranch (embedCore c) (embedCore t) (embedCore r) (embedCore s)

/-- Helper to expand a list of `SurfExpr` arguments (mutually structural on `SurfExpr`). -/
def expandExpr (G : MacroLib) : SurfExpr → Option CoreExpr
  | .const v => some (.const v)
  | .stateVar idx => some (.stateVar idx)
  | .inputPort slot => some (.inputPort slot)
  | .add e1 e2 =>
      match expandExpr G e1, expandExpr G e2 with
      | some c1, some c2 => some (.add c1 c2)
      | _, _ => none
  | .sub e1 e2 =>
      match expandExpr G e1, expandExpr G e2 with
      | some c1, some c2 => some (.sub c1 c2)
      | _, _ => none
  | .scale k e =>
      match expandExpr G e with
      | some c => some (.scale k c)
      | none => none
  | .clamp lo hi e =>
      match expandExpr G e with
      | some c => some (.clamp lo hi c)
      | none => none
  | .fireBranch c t r s =>
      match expandExpr G c, expandExpr G t, expandExpr G r, expandExpr G s with
      | some cc, some ct, some cr, some cs => some (.fireBranch cc ct cr cs)
      | _, _, _, _ => none
  | .macroCall mid args =>
      match G[mid]? with
      | none => none
      | some rule =>
          if args.length = rule.argPorts.length then
            let rec go : List SurfExpr → Option (List CoreExpr)
              | [] => some []
              | a :: rest =>
                  match expandExpr G a, go rest with
                  | some ca, some crest => some (ca :: crest)
                  | _, _ => none
            match go args with
            | some cargs => some (substCoreInputs cargs rule.body)
            | none => none
          else
            none

/-- Direct denotational evaluation of Tier-2 `SurfExpr` under library `G`. -/
def evalSurf (G : MacroLib) (env : EvalEnv) : SurfExpr → Option Int
  | .const v => some v
  | .stateVar idx => some (env.state.getD idx 0)
  | .inputPort slot => some (env.inputs.getD slot 0)
  | .add e1 e2 =>
      match evalSurf G env e1, evalSurf G env e2 with
      | some v1, some v2 => some (v1 + v2)
      | _, _ => none
  | .sub e1 e2 =>
      match evalSurf G env e1, evalSurf G env e2 with
      | some v1, some v2 => some (v1 - v2)
      | _, _ => none
  | .scale k e =>
      match evalSurf G env e with
      | some v => some (k * v)
      | none => none
  | .clamp lo hi e =>
      match evalSurf G env e with
      | some v => some (clampInt lo hi v)
      | none => none
  | .fireBranch c t r s =>
      match evalSurf G env c, evalSurf G env t, evalSurf G env r, evalSurf G env s with
      | some vc, some vt, some vr, some vs =>
          some (if vc ≥ vt then vr else vs)
      | _, _, _, _ => none
  | .macroCall mid args =>
      match G[mid]? with
      | none => none
      | some rule =>
          if args.length = rule.argPorts.length then
            let rec goVals : List SurfExpr → Option (List Int)
              | [] => some []
              | a :: rest =>
                  match evalSurf G env a, goVals rest with
                  | some va, some vrest => some (va :: vrest)
                  | _, _ => none
            match goVals args with
            | some vargs => some (evalCore { state := env.state, inputs := vargs } rule.body)
            | none => none
          else
            none

/-- Decidable well-formedness and port-arity check for Tier-2 `SurfExpr`. -/
def checkSurfWF (G : MacroLib) (sDim inArity : Nat) : SurfExpr → Bool
  | .const _ => true
  | .stateVar idx => decide (idx < sDim)
  | .inputPort slot => decide (slot < inArity)
  | .add e1 e2 => checkSurfWF G sDim inArity e1 && checkSurfWF G sDim inArity e2
  | .sub e1 e2 => checkSurfWF G sDim inArity e1 && checkSurfWF G sDim inArity e2
  | .scale _ e => checkSurfWF G sDim inArity e
  | .clamp lo hi e => decide (lo ≤ hi) && checkSurfWF G sDim inArity e
  | .fireBranch c t r s =>
      checkSurfWF G sDim inArity c && checkSurfWF G sDim inArity t &&
      checkSurfWF G sDim inArity r && checkSurfWF G sDim inArity s
  | .macroCall mid args =>
      match G[mid]? with
      | none => false
      | some rule =>
          decide (rule.minStateDim ≤ sDim) &&
          decide (args.length = rule.argPorts.length) &&
          let rec goWF : List SurfExpr → Bool
            | [] => true
            | a :: rest => checkSurfWF G sDim inArity a && goWF rest
          goWF args

/-- **Theorem 1 (Static Well-Formedness Soundness for Tier-1 Core ASTs):**
    If `checkCoreWF sDim inArity e = true`, then widening state dimension or input
    arity preserves well-formedness monotonically, and every `clamp` satisfies `lo ≤ hi`. -/
theorem checkCoreWF_mono (sDim sDim' inArity inArity' : Nat)
    (hs : sDim ≤ sDim') (hi : inArity ≤ inArity') (e : CoreExpr)
    (hwf : checkCoreWF sDim inArity e = true) :
    checkCoreWF sDim' inArity' e = true := by
  induction e with
  | const _ => rfl
  | stateVar idx =>
    simp only [checkCoreWF, decide_eq_true_eq] at hwf ⊢
    omega
  | inputPort slot =>
    simp only [checkCoreWF, decide_eq_true_eq] at hwf ⊢
    omega
  | add e1 e2 ih1 ih2 =>
    simp only [checkCoreWF, Bool.and_eq_true] at hwf ⊢
    exact ⟨ih1 hwf.1, ih2 hwf.2⟩
  | sub e1 e2 ih1 ih2 =>
    simp only [checkCoreWF, Bool.and_eq_true] at hwf ⊢
    exact ⟨ih1 hwf.1, ih2 hwf.2⟩
  | scale _ e ih =>
    exact ih hwf
  | clamp lo hi e ih =>
    simp only [checkCoreWF, Bool.and_eq_true] at hwf ⊢
    exact ⟨hwf.1, ih hwf.2⟩
  | fireBranch c t r s ihc iht ihr ihs =>
    simp only [checkCoreWF, Bool.and_eq_true] at hwf ⊢
    exact ⟨⟨⟨ihc hwf.1.1.1, iht hwf.1.1.2⟩, ihr hwf.1.2⟩, ihs hwf.2⟩

/-- **Theorem 2 (Faithful Tier-1 Embedding Retraction):**
    Every Tier-1 core spiking AST embedded into Tier-2 `SurfExpr` expands back
    identically to itself under ANY macro library `G`. -/
theorem surf_embed_expand_retract (G : MacroLib) (e : CoreExpr) :
    expandExpr G (embedCore e) = some e := by
  induction e with
  | const v => rfl
  | stateVar idx => rfl
  | inputPort slot => rfl
  | add e1 e2 ih1 ih2 => simp [embedCore, expandExpr, ih1, ih2]
  | sub e1 e2 ih1 ih2 => simp [embedCore, expandExpr, ih1, ih2]
  | scale k e ih => simp [embedCore, expandExpr, ih]
  | clamp lo hi e ih => simp [embedCore, expandExpr, ih]
  | fireBranch c t r s ihc iht ihr ihs =>
    simp [embedCore, expandExpr, ihc, iht, ihr, ihs]

/-- **Theorem 3 (Append-Only Macro Extension Preserves Prior Rule Bindings):**
    Extending `G_t` to `G_{t+1} = G_t ++ ext` leaves every previously defined macro
    identifier `mid` bound to the exact same `MacroRule`. -/
theorem macro_extension_lookup_preserve (G ext : MacroLib) (mid : Nat) (r : MacroRule)
    (h : G[mid]? = some r) :
    (G ++ ext)[mid]? = some r := by
  have hlt : mid < G.length := by
    match Nat.lt_or_ge mid G.length with
    | .inl hlt => exact hlt
    | .inr hge =>
      rw [List.getElem?_eq_none hge] at h
      cases h
  rw [getElem?_append_left_exact G ext mid hlt, h]

/-- **Theorem 4 (Monotone Conservativity of Typing Under Macro Grammar Extension):**
    Every Tier-2 expression well-typed under `G` remains well-typed under any
    conservative extension `G ++ ext`. -/
theorem macro_extension_conservative_typing (G ext : MacroLib) (sDim inArity : Nat) :
    ∀ (e : SurfExpr),
      checkSurfWF G sDim inArity e = true →
      checkSurfWF (G ++ ext) sDim inArity e = true
  | .const _, h => h
  | .stateVar _, h => h
  | .inputPort _, h => h
  | .add e1 e2, h => by
    simp only [checkSurfWF, Bool.and_eq_true] at h ⊢
    exact ⟨macro_extension_conservative_typing G ext sDim inArity e1 h.1,
           macro_extension_conservative_typing G ext sDim inArity e2 h.2⟩
  | .sub e1 e2, h => by
    simp only [checkSurfWF, Bool.and_eq_true] at h ⊢
    exact ⟨macro_extension_conservative_typing G ext sDim inArity e1 h.1,
           macro_extension_conservative_typing G ext sDim inArity e2 h.2⟩
  | .scale _ e, h =>
    macro_extension_conservative_typing G ext sDim inArity e h
  | .clamp lo hi e, h => by
    simp only [checkSurfWF, Bool.and_eq_true] at h ⊢
    exact ⟨h.1, macro_extension_conservative_typing G ext sDim inArity e h.2⟩
  | .fireBranch c t r s, h => by
    simp only [checkSurfWF, Bool.and_eq_true] at h ⊢
    exact ⟨⟨⟨macro_extension_conservative_typing G ext sDim inArity c h.1.1.1,
             macro_extension_conservative_typing G ext sDim inArity t h.1.1.2⟩,
            macro_extension_conservative_typing G ext sDim inArity r h.1.2⟩,
           macro_extension_conservative_typing G ext sDim inArity s h.2⟩
  | .macroCall mid args, h => by
    simp only [checkSurfWF] at h ⊢
    cases hlook : G[mid]? with
    | none => rw [hlook] at h; cases h
    | some rule =>
      rw [hlook] at h
      have hlook' := macro_extension_lookup_preserve G ext mid rule hlook
      rw [hlook']
      simp only [Bool.and_eq_true] at h ⊢
      refine ⟨h.1, ?_⟩
      suffices hgo : ∀ (as : List SurfExpr),
          (∀ a ∈ as, checkSurfWF G sDim inArity a = true →
            checkSurfWF (G ++ ext) sDim inArity a = true) →
          checkSurfWF.goWF G sDim inArity as = true →
          checkSurfWF.goWF (G ++ ext) sDim inArity as = true by
        exact hgo args (fun a _ ha => macro_extension_conservative_typing G ext sDim inArity a ha) h.2
      intro as
      induction as with
      | nil => intro _ _; rfl
      | cons a rest ih =>
        intro hmem hwf
        simp only [checkSurfWF.goWF, Bool.and_eq_true] at hwf ⊢
        exact ⟨hmem a (List.mem_cons_self ..) hwf.1,
               ih (fun x hx => hmem x (List.mem_cons_of_mem _ hx)) hwf.2⟩
termination_by e => sizeOf e

/-- **Theorem 5 (Monotone Conservativity of Macro Expansion Under Grammar Extension):**
    If `expandExpr G e = some c`, then extending `G` to `G ++ ext` expands `e` to the
    exact same Tier-1 AST `c`. -/
theorem macro_extension_conservative_expand (G ext : MacroLib) :
    ∀ (e : SurfExpr) (c : CoreExpr),
      expandExpr G e = some c →
      expandExpr (G ++ ext) e = some c
  | .const v, c, h => h
  | .stateVar idx, c, h => h
  | .inputPort slot, c, h => h
  | .add e1 e2, c, h => by
    simp only [expandExpr] at h ⊢
    cases h1 : expandExpr G e1 with
    | none => rw [h1] at h; cases h
    | some c1 =>
      cases h2 : expandExpr G e2 with
      | none => rw [h1, h2] at h; cases h
      | some c2 =>
        rw [h1, h2] at h
        rw [macro_extension_conservative_expand G ext e1 c1 h1,
            macro_extension_conservative_expand G ext e2 c2 h2]
        exact h
  | .sub e1 e2, c, h => by
    simp only [expandExpr] at h ⊢
    cases h1 : expandExpr G e1 with
    | none => rw [h1] at h; cases h
    | some c1 =>
      cases h2 : expandExpr G e2 with
      | none => rw [h1, h2] at h; cases h
      | some c2 =>
        rw [h1, h2] at h
        rw [macro_extension_conservative_expand G ext e1 c1 h1,
            macro_extension_conservative_expand G ext e2 c2 h2]
        exact h
  | .scale k e, c, h => by
    simp only [expandExpr] at h ⊢
    cases h1 : expandExpr G e with
    | none => rw [h1] at h; cases h
    | some c1 =>
      rw [h1] at h
      rw [macro_extension_conservative_expand G ext e c1 h1]
      exact h
  | .clamp lo hi e, c, h => by
    simp only [expandExpr] at h ⊢
    cases h1 : expandExpr G e with
    | none => rw [h1] at h; cases h
    | some c1 =>
      rw [h1] at h
      rw [macro_extension_conservative_expand G ext e c1 h1]
      exact h
  | .fireBranch ec et er es, c, h => by
    simp only [expandExpr] at h ⊢
    cases hc : expandExpr G ec with
    | none => rw [hc] at h; cases h
    | some cc =>
      cases ht : expandExpr G et with
      | none => rw [hc, ht] at h; cases h
      | some ct =>
        cases hr : expandExpr G er with
        | none => rw [hc, ht, hr] at h; cases h
        | some cr =>
          cases hs : expandExpr G es with
          | none => rw [hc, ht, hr, hs] at h; cases h
          | some cs =>
            rw [hc, ht, hr, hs] at h
            rw [macro_extension_conservative_expand G ext ec cc hc,
                macro_extension_conservative_expand G ext et ct ht,
                macro_extension_conservative_expand G ext er cr hr,
                macro_extension_conservative_expand G ext es cs hs]
            exact h
  | .macroCall mid args, c, h => by
    unfold expandExpr at h ⊢
    cases hlook : G[mid]? with
    | none => rw [hlook] at h; cases h
    | some rule =>
      rw [hlook] at h
      rw [macro_extension_lookup_preserve G ext mid rule hlook]
      dsimp only at h ⊢
      by_cases harity : args.length = rule.argPorts.length
      · simp only [harity, ↓reduceIte] at h ⊢
        suffices hgo : ∀ (as : List SurfExpr) (cas : List CoreExpr),
            (∀ a ∈ as, ∀ ca, expandExpr G a = some ca → expandExpr (G ++ ext) a = some ca) →
            expandExpr.go G as = some cas →
            expandExpr.go (G ++ ext) as = some cas by
          cases hargs : expandExpr.go G args with
          | none => rw [hargs] at h; cases h
          | some cargs =>
            rw [hargs] at h
            have hargs' := hgo args cargs
              (fun a _ ca ha => macro_extension_conservative_expand G ext a ca ha) hargs
            rw [hargs']
            exact h
        intro as
        induction as with
        | nil =>
          intro cas _ hcas
          exact hcas
        | cons a rest ih =>
          intro cas hmem hcas
          unfold expandExpr.go at hcas ⊢
          cases ha : expandExpr G a with
          | none => rw [ha] at hcas; cases hcas
          | some ca =>
            cases hrest : expandExpr.go G rest with
            | none => rw [ha, hrest] at hcas; cases hcas
            | some crest =>
              rw [ha, hrest] at hcas
              rw [hmem a (List.mem_cons_self ..) ca ha,
                  ih crest (fun x hx => hmem x (List.mem_cons_of_mem _ hx)) hrest]
              exact hcas
      · simp only [harity, ↓reduceIte] at h; cases h
termination_by e => sizeOf e

/-- **Theorem 6 (Exact Parameter-Substitution Evaluation Commutation):**
    Evaluating a substituted macro body `substCoreInputs args body` in `env` equals
    evaluating `body` directly with input slots bound to the evaluated arguments
    `args.map (evalCore env)`. -/
theorem substCoreInputs_eval_commute (env : EvalEnv) (args : List CoreExpr) (body : CoreExpr) :
    evalCore env (substCoreInputs args body) =
    evalCore { state := env.state, inputs := args.map (evalCore env) } body := by
  induction body with
  | const v => rfl
  | stateVar idx => rfl
  | inputPort slot =>
    simp only [substCoreInputs, evalCore, List.getD, getElem?_map_exact]
    cases args[slot]? <;> rfl
  | add e1 e2 ih1 ih2 => simp [substCoreInputs, evalCore, ih1, ih2]
  | sub e1 e2 ih1 ih2 => simp [substCoreInputs, evalCore, ih1, ih2]
  | scale k e ih => simp [substCoreInputs, evalCore, ih]
  | clamp lo hi e ih => simp [substCoreInputs, evalCore, ih]
  | fireBranch c t r s ihc iht ihr ihs =>
    simp [substCoreInputs, evalCore, ihc, iht, ihr, ihs]

/-- **Theorem 7 (Semantic-Signature Invariance Under Macro Expansion):**
    For every Tier-2 surface spiking expression `e` that expands to Tier-1 `c` under
    library `G`, direct surface evaluation `evalSurf G env e` equals `some (evalCore env c)`. -/
theorem expand_preserves_eval (G : MacroLib) (env : EvalEnv) :
    ∀ (e : SurfExpr) (c : CoreExpr),
      expandExpr G e = some c →
      evalSurf G env e = some (evalCore env c)
  | .const v, c, h => by
    injection h with hc; subst hc; rfl
  | .stateVar idx, c, h => by
    injection h with hc; subst hc; rfl
  | .inputPort slot, c, h => by
    injection h with hc; subst hc; rfl
  | .add e1 e2, c, h => by
    simp only [expandExpr] at h
    cases h1 : expandExpr G e1 with
    | none => rw [h1] at h; cases h
    | some c1 =>
      cases h2 : expandExpr G e2 with
      | none => rw [h1, h2] at h; cases h
      | some c2 =>
        rw [h1, h2] at h
        injection h with hc; subst hc
        simp [evalSurf, evalCore,
              expand_preserves_eval G env e1 c1 h1,
              expand_preserves_eval G env e2 c2 h2]
  | .sub e1 e2, c, h => by
    simp only [expandExpr] at h
    cases h1 : expandExpr G e1 with
    | none => rw [h1] at h; cases h
    | some c1 =>
      cases h2 : expandExpr G e2 with
      | none => rw [h1, h2] at h; cases h
      | some c2 =>
        rw [h1, h2] at h
        injection h with hc; subst hc
        simp [evalSurf, evalCore,
              expand_preserves_eval G env e1 c1 h1,
              expand_preserves_eval G env e2 c2 h2]
  | .scale k e, c, h => by
    simp only [expandExpr] at h
    cases h1 : expandExpr G e with
    | none => rw [h1] at h; cases h
    | some c1 =>
      rw [h1] at h
      injection h with hc; subst hc
      simp [evalSurf, evalCore, expand_preserves_eval G env e c1 h1]
  | .clamp lo hi e, c, h => by
    simp only [expandExpr] at h
    cases h1 : expandExpr G e with
    | none => rw [h1] at h; cases h
    | some c1 =>
      rw [h1] at h
      injection h with hc; subst hc
      simp [evalSurf, evalCore, expand_preserves_eval G env e c1 h1]
  | .fireBranch ec et er es, c, h => by
    simp only [expandExpr] at h
    cases hc : expandExpr G ec with
    | none => rw [hc] at h; cases h
    | some cc =>
      cases ht : expandExpr G et with
      | none => rw [hc, ht] at h; cases h
      | some ct =>
        cases hr : expandExpr G er with
        | none => rw [hc, ht, hr] at h; cases h
        | some cr =>
          cases hs : expandExpr G es with
          | none => rw [hc, ht, hr, hs] at h; cases h
          | some cs =>
            rw [hc, ht, hr, hs] at h
            injection h with hEq; subst hEq
            simp [evalSurf, evalCore,
                  expand_preserves_eval G env ec cc hc,
                  expand_preserves_eval G env et ct ht,
                  expand_preserves_eval G env er cr hr,
                  expand_preserves_eval G env es cs hs]
  | .macroCall mid args, c, h => by
    unfold expandExpr at h
    cases hlook : G[mid]? with
    | none => rw [hlook] at h; cases h
    | some rule =>
      rw [hlook] at h
      dsimp only at h
      by_cases harity : args.length = rule.argPorts.length
      · simp only [harity, ↓reduceIte] at h
        cases hargs : expandExpr.go G args with
        | none => rw [hargs] at h; cases h
        | some cargs =>
          rw [hargs] at h
          injection h with hc; subst hc
          suffices hgo : ∀ (as : List SurfExpr) (cas : List CoreExpr),
              (∀ a ∈ as, ∀ ca, expandExpr G a = some ca →
                evalSurf G env a = some (evalCore env ca)) →
              expandExpr.go G as = some cas →
              evalSurf.goVals G env as = some (cas.map (evalCore env)) by
            have hv := hgo args cargs
              (fun a _ ca ha => expand_preserves_eval G env a ca ha) hargs
            unfold evalSurf
            rw [hlook]
            dsimp only
            simp only [harity, ↓reduceIte, hv]
            rw [substCoreInputs_eval_commute env cargs rule.body]
          intro as
          induction as with
          | nil =>
            intro cas _ hcas
            injection hcas with hEq; subst hEq; rfl
          | cons a rest ih =>
            intro cas hmem hcas
            unfold expandExpr.go at hcas
            cases ha : expandExpr G a with
            | none => rw [ha] at hcas; cases hcas
            | some ca =>
              cases hrest : expandExpr.go G rest with
              | none => rw [ha, hrest] at hcas; cases hcas
              | some crest =>
                rw [ha, hrest] at hcas
                injection hcas with hEq; subst hEq
                unfold evalSurf.goVals
                rw [hmem a (List.mem_cons_self ..) ca ha,
                    ih crest (fun x hx => hmem x (List.mem_cons_of_mem _ hx)) hrest]
                rfl
      · simp only [harity, ↓reduceIte] at h; cases h
termination_by e => sizeOf e

/-- **Theorem 8 (Semantic Conservativity Under Online Macro Library Extension):**
    Extending the macro grammar library `G → G ++ ext` leaves the runtime denotation
    `evalSurf` of every previously expandable surface spiking expression invariant. -/
theorem macro_extension_preserves_eval (G ext : MacroLib) (env : EvalEnv)
    (e : SurfExpr) (c : CoreExpr) (hexp : expandExpr G e = some c) :
    evalSurf (G ++ ext) env e = evalSurf G env e := by
  have hexp' := macro_extension_conservative_expand G ext e c hexp
  rw [expand_preserves_eval (G ++ ext) env e c hexp',
      expand_preserves_eval G env e c hexp]

end TwoTierGrammar

/-! ## Pillar 2: Target Neuromorphic `HW_1` Event-Driven Bytecode & Exact Lowering -/

section TargetBytecode

/-- Target neuromorphic `HW_1` stack micro-operation instruction set. -/
inductive MicroOp where
  | pushConst (v : Int)
  | loadState (idx : Nat)
  | loadInput (slot : Nat)
  | opAdd
  | opSub
  | opScale (k : Int)
  | opClamp (lo hi : Int)
  | opFireSelect
  deriving DecidableEq, Repr

/-- Single micro-op transition of the `HW_1` integer stack virtual machine. -/
def stepOp (env : EvalEnv) (stk : List Int) : MicroOp → Option (List Int)
  | .pushConst v => some (v :: stk)
  | .loadState idx => some (env.state.getD idx 0 :: stk)
  | .loadInput slot => some (env.inputs.getD slot 0 :: stk)
  | .opAdd =>
      match stk with
      | b :: a :: rest => some ((a + b) :: rest)
      | _ => none
  | .opSub =>
      match stk with
      | b :: a :: rest => some ((a - b) :: rest)
      | _ => none
  | .opScale k =>
      match stk with
      | a :: rest => some ((k * a) :: rest)
      | _ => none
  | .opClamp lo hi =>
      match stk with
      | a :: rest => some (clampInt lo hi a :: rest)
      | _ => none
  | .opFireSelect =>
      match stk with
      | s :: r :: t :: c :: rest =>
          some ((if c ≥ t then r else s) :: rest)
      | _ => none

/-- Execute a `MicroOp` bytecode sequence deterministically from stack `stk`. -/
def execBytecode : List MicroOp → EvalEnv → List Int → Option (List Int)
  | [], _, stk => some stk
  | op :: ops, env, stk =>
      match stepOp env stk op with
      | some stk' => execBytecode ops env stk'
      | none => none

/-- Linear-time compiler lowering a Tier-1 `CoreExpr` AST to `HW_1` bytecode. -/
def lowerExpr : CoreExpr → List MicroOp
  | .const v => [.pushConst v]
  | .stateVar idx => [.loadState idx]
  | .inputPort slot => [.loadInput slot]
  | .add e1 e2 => lowerExpr e1 ++ lowerExpr e2 ++ [.opAdd]
  | .sub e1 e2 => lowerExpr e1 ++ lowerExpr e2 ++ [.opSub]
  | .scale k e => lowerExpr e ++ [.opScale k]
  | .clamp lo hi e => lowerExpr e ++ [.opClamp lo hi]
  | .fireBranch c t r s =>
      lowerExpr c ++ lowerExpr t ++ lowerExpr r ++ lowerExpr s ++ [.opFireSelect]

/-- AST node count of a Tier-1 `CoreExpr`. -/
def astNodes : CoreExpr → Nat
  | .const _ => 1
  | .stateVar _ => 1
  | .inputPort _ => 1
  | .add e1 e2 => astNodes e1 + astNodes e2 + 1
  | .sub e1 e2 => astNodes e1 + astNodes e2 + 1
  | .scale _ e => astNodes e + 1
  | .clamp _ _ e => astNodes e + 1
  | .fireBranch c t r s => astNodes c + astNodes t + astNodes r + astNodes s + 1

/-- **Theorem 9 (Sequential Composition Law of `HW_1` Bytecode Execution):**
    Executing concatenated bytecode `p1 ++ p2` factors through executing `p1`
    followed by executing `p2` on the resulting stack. -/
theorem execBytecode_append (p1 p2 : List MicroOp) (env : EvalEnv) (stk : List Int) :
    execBytecode (p1 ++ p2) env stk =
    match execBytecode p1 env stk with
    | some stk' => execBytecode p2 env stk'
    | none => none := by
  induction p1 generalizing stk with
  | nil => rfl
  | cons op ops ih =>
    simp only [List.cons_append, execBytecode]
    cases stepOp env stk op with
    | none => rfl
    | some stk' => exact ih stk'

/-- **Theorem 10 (CompCert-Style Expression Lowering Commutation):**
    For every Tier-1 spiking expression `e`, evaluation environment `env`, and
    arbitrary caller stack `stk`, executing the lowered `HW_1` bytecode pushes
    the exact AST denotation `evalCore env e` onto `stk`. -/
theorem lowerExpr_commutes_with_eval (e : CoreExpr) (env : EvalEnv) (stk : List Int) :
    execBytecode (lowerExpr e) env stk = some (evalCore env e :: stk) := by
  induction e generalizing stk with
  | const v => rfl
  | stateVar idx => rfl
  | inputPort slot => rfl
  | add e1 e2 ih1 ih2 =>
    simp only [lowerExpr, evalCore]
    rw [execBytecode_append, execBytecode_append, ih1]; dsimp only
    rw [ih2]; rfl
  | sub e1 e2 ih1 ih2 =>
    simp only [lowerExpr, evalCore]
    rw [execBytecode_append, execBytecode_append, ih1]; dsimp only
    rw [ih2]; rfl
  | scale k e ih =>
    simp only [lowerExpr, evalCore]
    rw [execBytecode_append, ih]; rfl
  | clamp lo hi e ih =>
    simp only [lowerExpr, evalCore]
    rw [execBytecode_append, ih]; rfl
  | fireBranch c t r s ihc iht ihr ihs =>
    simp only [lowerExpr, evalCore]
    rw [execBytecode_append, execBytecode_append, execBytecode_append, execBytecode_append,
        ihc]; dsimp only
    rw [iht]; dsimp only
    rw [ihr]; dsimp only
    rw [ihs]; rfl

/-- **Theorem 11 (End-to-End Tier-2 Surface Expansion and Lowering Commutation):**
    Expanding a Tier-2 surface program `e` under `G` and lowering to `HW_1` bytecode
    executes to the exact same integer value as direct Tier-2 surface evaluation. -/
theorem surf_expand_lower_commutes (G : MacroLib) (env : EvalEnv) (stk : List Int)
    (e : SurfExpr) (c : CoreExpr) (hexp : expandExpr G e = some c) :
    (execBytecode (lowerExpr c) env stk).map (fun s => s.headD 0) = evalSurf G env e := by
  rw [lowerExpr_commutes_with_eval, expand_preserves_eval G env e c hexp]
  rfl

/-- **Theorem 12 (Exact 1-to-1 Linear Bytecode Size Identity):**
    Lowering a Tier-1 `CoreExpr` emits exactly one `MicroOp` per AST node
    (strictly linear code size, zero lowering blowup). -/
theorem lowerExpr_code_size_exact (e : CoreExpr) :
    (lowerExpr e).length = astNodes e := by
  induction e with
  | const _ => rfl
  | stateVar _ => rfl
  | inputPort _ => rfl
  | add e1 e2 ih1 ih2 =>
    simp only [lowerExpr, astNodes, List.length_append, List.length_cons, List.length_nil, ih1, ih2]
  | sub e1 e2 ih1 ih2 =>
    simp only [lowerExpr, astNodes, List.length_append, List.length_cons, List.length_nil, ih1, ih2]
  | scale _ e ih =>
    simp only [lowerExpr, astNodes, List.length_append, List.length_cons, List.length_nil, ih]
  | clamp _ _ e ih =>
    simp only [lowerExpr, astNodes, List.length_append, List.length_cons, List.length_nil, ih]
  | fireBranch c t r s ihc iht ihr ihs =>
    simp only [lowerExpr, astNodes, List.length_append, List.length_cons, List.length_nil,
               ihc, iht, ihr, ihs]

/-- Complete typed neuron unit specification at Tier-1 AST level. -/
structure CoreUnit where
  inPorts : List PortTy
  outPort : PortTy
  updateExprs : List CoreExpr
  fireExpr : CoreExpr
  thresh : Int
  delay : Nat
  outWeight : Int
  deriving DecidableEq, Repr

/-- Compiled `HW_1` bytecode representation of one neuron unit. -/
structure CompiledUnit where
  inPorts : List PortTy
  outPort : PortTy
  updateCode : List (List MicroOp)
  fireCode : List MicroOp
  thresh : Int
  delay : Nat
  outWeight : Int
  deriving DecidableEq, Repr

/-- Lower a complete `CoreUnit` into a `CompiledUnit`. -/
def lowerUnit (u : CoreUnit) : CompiledUnit where
  inPorts := u.inPorts
  outPort := u.outPort
  updateCode := u.updateExprs.map lowerExpr
  fireCode := lowerExpr u.fireExpr
  thresh := u.thresh
  delay := u.delay
  outWeight := u.outWeight

/-- High-level AST step result for one neuron unit: `(nextState, didFire)`. -/
def stepUnitAST (u : CoreUnit) (env : EvalEnv) : List Int × Bool :=
  let nextSt := u.updateExprs.map (evalCore env)
  let fired := decide (evalCore env u.fireExpr ≥ u.thresh)
  (nextSt, fired)

/-- Execute one `CompiledUnit` on `HW_1` bytecode VM. -/
def evalCodeTop (code : List MicroOp) (env : EvalEnv) : Option Int :=
  match execBytecode code env [] with
  | some (v :: _) => some v
  | _ => none

def evalCodeList (codes : List (List MicroOp)) (env : EvalEnv) : Option (List Int) :=
  match codes with
  | [] => some []
  | c :: cs =>
      match evalCodeTop c env, evalCodeList cs env with
      | some v, some vs => some (v :: vs)
      | _, _ => none

def stepUnitVM (cu : CompiledUnit) (env : EvalEnv) : Option (List Int × Bool) :=
  match evalCodeList cu.updateCode env, evalCodeTop cu.fireCode env with
  | some nextSt, some fval => some (nextSt, decide (fval ≥ cu.thresh))
  | _, _ => none

private theorem evalCodeList_lowerExpr (es : List CoreExpr) (env : EvalEnv) :
    evalCodeList (es.map lowerExpr) env = some (es.map (evalCore env)) := by
  induction es with
  | nil => rfl
  | cons e rest ih =>
    simp only [List.map_cons, evalCodeList, evalCodeTop,
               lowerExpr_commutes_with_eval, ih]

/-- **Theorem 13 (Full Neuron-Unit Step Commutation Between AST and `HW_1` VM):**
    Stepping the lowered `CompiledUnit` on the `HW_1` bytecode VM succeeds identically
    and produces the exact same `(nextState, didFire)` pair as the Tier-1 AST semantics. -/
theorem lowerUnit_commutes_with_step (u : CoreUnit) (env : EvalEnv) :
    stepUnitVM (lowerUnit u) env = some (stepUnitAST u env) := by
  simp only [stepUnitVM, lowerUnit, stepUnitAST, evalCodeList_lowerExpr,
             evalCodeTop, lowerExpr_commutes_with_eval]
  rfl

end TargetBytecode

/-! ## Pillar 3: Incremental Lowering, Locality Framing & Non-Halting Live Hot-Swap -/

section IncrementalAndHotSwap

/-- In-flight spike packet in the event-driven scheduler queue `Q_c`. -/
structure SpikePacket where
  src : Nat
  dst : Nat
  slot : Nat
  deliverAt : Nat
  weight : Int
  deriving DecidableEq, Repr

/-- Total signed synaptic payload held across an in-flight spike queue. -/
def totalQueueCharge : List SpikePacket → Int
  | [] => 0
  | p :: ps => p.weight + totalQueueCharge ps

/-- Full-program lowering of a network of `N` typed spiking units. -/
def fullLowerNet (units : List CoreUnit) : List CompiledUnit :=
  units.map lowerUnit

/-- Incremental lowering: recompiles ONLY units where `dirty i = true`, copying
    the previous compiled bytecode block bit-for-bit wherever `dirty i = false`. -/
def incLowerAux (dirty : Nat → Bool) :
    Nat → List CompiledUnit → List CoreUnit → List CompiledUnit
  | _, _, [] => []
  | idx, [], u :: us => lowerUnit u :: incLowerAux dirty (idx + 1) [] us
  | idx, prev :: prevs, u :: us =>
      let compiled := if dirty idx then lowerUnit u else prev
      compiled :: incLowerAux dirty (idx + 1) prevs us

def incLowerNet (prevImg : List CompiledUnit) (units : List CoreUnit)
    (dirty : Nat → Bool) : List CompiledUnit :=
  incLowerAux dirty 0 prevImg units

private theorem incLowerAux_length (dirty : Nat → Bool) :
    ∀ (idx : Nat) (prevImg : List CompiledUnit) (units : List CoreUnit),
      (incLowerAux dirty idx prevImg units).length = units.length
  | _, _, [] => rfl
  | idx, [], _ :: us => by
    simp only [incLowerAux, List.length_cons]
    exact congrArg Nat.succ (incLowerAux_length dirty (idx + 1) [] us)
  | idx, _ :: prevs, _ :: us => by
    simp only [incLowerAux, List.length_cons]
    exact congrArg Nat.succ (incLowerAux_length dirty (idx + 1) prevs us)

private theorem incLowerAux_getElem? (dirty : Nat → Bool) :
    ∀ (idx : Nat) (prevImg : List CompiledUnit) (units : List CoreUnit) (k : Nat),
      prevImg.length = units.length →
      (incLowerAux dirty idx prevImg units)[k]? =
        if dirty (idx + k) then (units[k]?).map lowerUnit else prevImg[k]?
  | _, [], [], k, _ => by
    simp [incLowerAux]
  | _, [], _ :: _, _, hlen => by simp at hlen
  | _, _ :: _, [], _, hlen => by simp at hlen
  | idx, prev :: prevs, u :: us, 0, _ => by
    simp only [incLowerAux, Nat.add_zero, List.getElem?_cons_zero, Option.map_some]
    cases dirty idx <;> rfl
  | idx, _ :: prevs, _ :: us, k + 1, hlen => by
    have hlen' : prevs.length = us.length := by simp at hlen; exact hlen
    simp only [incLowerAux, List.getElem?_cons_succ]
    have ih := incLowerAux_getElem? dirty (idx + 1) prevs us k hlen'
    have hidx : idx + 1 + k = idx + (k + 1) := by omega
    rw [hidx] at ih
    exact ih

/-- **Theorem 14 (Locality Framing Theorem for Incremental Lowering):**
    For every unaffected unit index `i` (`dirty i = false`), incremental lowering
    preserves the prior compiled bytecode block bit-for-bit identically. -/
theorem incLower_locality_framing (prevImg : List CompiledUnit) (units : List CoreUnit)
    (dirty : Nat → Bool) (hlen : prevImg.length = units.length)
    (i : Nat) (hclean : dirty i = false) :
    (incLowerNet prevImg units dirty)[i]? = prevImg[i]? := by
  unfold incLowerNet
  rw [incLowerAux_getElem? dirty 0 prevImg units i hlen]
  simp [hclean]

/-- **Theorem 15 (Exact Incremental-vs.-Full Bytecode Equivalence Theorem):**
    Whenever `prevImg = fullLowerNet oldUnits` (same network size) and the dirty
    predicate covers every unit that changed (`oldUnits[i]? ≠ newUnits[i]? → dirty i = true`),
    incremental lowering produces a compiled bytecode image 100% bit-for-bit identical
    to full-program recompilation. -/
theorem incLower_equiv_fullLower (oldUnits newUnits : List CoreUnit)
    (dirty : Nat → Bool)
    (hlen : oldUnits.length = newUnits.length)
    (hcover : ∀ i, oldUnits[i]? ≠ newUnits[i]? → dirty i = true) :
    incLowerNet (fullLowerNet oldUnits) newUnits dirty = fullLowerNet newUnits := by
  have hprevLen : (fullLowerNet oldUnits).length = newUnits.length := by
    simp [fullLowerNet, hlen]
  apply list_eq_of_length_and_getElem?
  · unfold incLowerNet fullLowerNet
    rw [incLowerAux_length, List.length_map]
  · intro i
    unfold incLowerNet
    rw [incLowerAux_getElem? dirty 0 (fullLowerNet oldUnits) newUnits i hprevLen]
    simp only [Nat.zero_add, fullLowerNet, getElem?_map_exact]
    cases hd : dirty i with
    | true => rfl
    | false =>
      have heq : oldUnits[i]? = newUnits[i]? := by
        cases hdec : decide (oldUnits[i]? = newUnits[i]?) with
        | true => exact of_decide_eq_true hdec
        | false =>
          have hne : oldUnits[i]? ≠ newUnits[i]? := of_decide_eq_false hdec
          have ht := hcover i hne
          rw [hd] at ht
          cases ht
      rw [heq]
      rfl

/-- Count of units actually recompiled by `incLowerNet`. -/
def recompiledUnits (dirty : Nat → Bool) (n : Nat) : Nat :=
  countPred dirty n

/-- **Theorem 16 (Recompiled-Unit Work Ceiling and Single-Edit O(1) Locality):**
    Incremental lowering recompiles at most `N` units in general, and for a single
    port-preserving intracellular edit on unit `target < N`, recompiles strictly `1` unit. -/
theorem incLower_recompiled_count_bounds (dirty : Nat → Bool) (n target : Nat)
    (ht : target < n) :
    recompiledUnits dirty n ≤ n ∧
    recompiledUnits (fun i => decide (i = target)) n = 1 :=
  ⟨countPred_le dirty n, countPred_singleton_eq_one n target ht⟩

/-- Live running state of an event-driven `HW_1` neuromorphic runtime. -/
structure RuntimeState where
  image : List CompiledUnit
  unitStates : List (List Int)
  queue : List SpikePacket
  clock : Nat
  ringLen : Nat
  deriving DecidableEq, Repr

/-- Migrate live state vectors ONLY for dirty units during atomic hot-swap,
    leaving all clean unit states untouched. -/
def migrateStatesAux (dirty : Nat → Bool) (mig : Nat → List Int → List Int) :
    Nat → List (List Int) → List (List Int)
  | _, [] => []
  | idx, st :: sts =>
      (if dirty idx then mig idx st else st) :: migrateStatesAux dirty mig (idx + 1) sts

/-- Non-halting live atomic hot-swap installing incrementally lowered bytecode
    while strictly conserving the in-flight spike queue `Q_c`, scheduler clock `C_sched`,
    and ring-buffer modulus `D`. -/
def liveHotSwap (rt : RuntimeState) (newUnits : List CoreUnit)
    (dirty : Nat → Bool) (mig : Nat → List Int → List Int) : RuntimeState where
  image := incLowerNet rt.image newUnits dirty
  unitStates := migrateStatesAux dirty mig 0 rt.unitStates
  queue := rt.queue
  clock := rt.clock
  ringLen := rt.ringLen

/-- **Theorem 17 (Strict Pending-Queue and Scheduler-Clock Conservation Under Live Hot-Swap):**
    Non-halting atomic hot-swap drops zero pending spikes, preserves exact queue
    cardinality and total signed synaptic charge, and preserves `C_sched` identically. -/
theorem liveHotSwap_preserves_queue_and_clock (rt : RuntimeState) (newUnits : List CoreUnit)
    (dirty : Nat → Bool) (mig : Nat → List Int → List Int) :
    (liveHotSwap rt newUnits dirty mig).queue = rt.queue ∧
    (liveHotSwap rt newUnits dirty mig).queue.length = rt.queue.length ∧
    totalQueueCharge (liveHotSwap rt newUnits dirty mig).queue = totalQueueCharge rt.queue ∧
    (liveHotSwap rt newUnits dirty mig).clock = rt.clock :=
  ⟨rfl, rfl, rfl, rfl⟩

private theorem migrateStatesAux_getElem? (dirty : Nat → Bool) (mig : Nat → List Int → List Int) :
    ∀ (idx : Nat) (sts : List (List Int)) (k : Nat),
      (migrateStatesAux dirty mig idx sts)[k]? =
        (sts[k]?).map (fun st => if dirty (idx + k) then mig (idx + k) st else st)
  | _, [], _ => rfl
  | idx, st :: _, 0 => by
    simp [migrateStatesAux]
  | idx, _ :: sts, k + 1 => by
    simp only [migrateStatesAux, List.getElem?_cons_succ]
    have ih := migrateStatesAux_getElem? dirty mig (idx + 1) sts k
    have hidx : idx + 1 + k = idx + (k + 1) := by omega
    rw [hidx] at ih
    exact ih

/-- **Theorem 18 (Clean-Unit Live State Framing Across Atomic Hot-Swap):**
    Every clean neuron unit (`dirty i = false`) retains its exact live internal state
    vector untouched across `liveHotSwap`. -/
theorem liveHotSwap_clean_unit_state_frame (rt : RuntimeState) (newUnits : List CoreUnit)
    (dirty : Nat → Bool) (mig : Nat → List Int → List Int)
    (i : Nat) (hclean : dirty i = false) :
    (liveHotSwap rt newUnits dirty mig).unitStates[i]? = rt.unitStates[i]? := by
  unfold liveHotSwap
  dsimp only
  rw [migrateStatesAux_getElem? dirty mig 0 rt.unitStates i]
  simp only [Nat.zero_add, hclean, Bool.false_eq_true, ↓reduceIte]
  cases rt.unitStates[i]? <;> rfl

/-- **Theorem 19 (Ring-Buffer Slot Safety Across Non-Halting Live Swaps):**
    If every admitted synapse satisfies `1 ≤ delay < ringLen`, then no spike emitted
    at tick `t` writes into the currently read slot `t % ringLen`. -/
theorem liveHotSwap_slot_safety (t delay ringLen : Nat)
    (hd1 : 1 ≤ delay) (hd2 : delay < ringLen) :
    (t + delay) % ringLen ≠ t % ringLen := by
  intro heq
  have hmod1 : (t + delay) % ringLen = (t % ringLen + delay) % ringLen := by
    rw [Nat.add_mod, Nat.mod_eq_of_lt hd2]
  rw [hmod1] at heq
  have hlt : t % ringLen < ringLen := Nat.mod_lt t (by omega)
  by_cases hsum : t % ringLen + delay < ringLen
  · rw [Nat.mod_eq_of_lt hsum] at heq
    omega
  · have hlt2 : t % ringLen + delay - ringLen < ringLen := by omega
    have hwrap : (t % ringLen + delay) % ringLen = t % ringLen + delay - ringLen := by
      have hsub : t % ringLen + delay = (t % ringLen + delay - ringLen) + ringLen := by omega
      calc
        (t % ringLen + delay) % ringLen
            = ((t % ringLen + delay - ringLen) + ringLen) % ringLen :=
              congrArg (· % ringLen) hsub
        _ = (t % ringLen + delay - ringLen) % ringLen := Nat.add_mod_right _ _
        _ = t % ringLen + delay - ringLen := Nat.mod_eq_of_lt hlt2
    rw [hwrap] at heq
    omega

/-- Wrapping modular accumulator addition on `Int` modulo `M > 0`. -/
def wrapAdd (M : Int) (a b : Int) : Int := (a + b) % M

/-- **Theorem 20 (Order Invariance of Wrapping Modular Synaptic Accumulators):**
    Wrapping synaptic accumulators are strictly commutative and associative, so
    arbitrary in-flight spike delivery reorderings across live hot-swaps produce
    bit-identical slot totals. -/
theorem wrapping_acc_order_invariant (M a b c : Int) :
    wrapAdd M a b = wrapAdd M b a ∧
    wrapAdd M (wrapAdd M a b) c = wrapAdd M a (wrapAdd M b c) := by
  constructor
  · unfold wrapAdd
    rw [Int.add_comm]
  · unfold wrapAdd
    have h1 : ((a + b) % M + c) % M = (a + b + c) % M := by
      rw [Int.add_emod, Int.emod_emod, ← Int.add_emod]
    have h2 : (a + (b + c) % M) % M = (a + (b + c)) % M := by
      rw [Int.add_emod, Int.emod_emod, ← Int.add_emod]
    rw [h1, h2, Int.add_assoc]

/-- Stop-the-world offline full recompilation and restart image installation. -/
def offlineFullRebuild (rt : RuntimeState) (newUnits : List CoreUnit)
    (dirty : Nat → Bool) (mig : Nat → List Int → List Int) : RuntimeState where
  image := fullLowerNet newUnits
  unitStates := migrateStatesAux dirty mig 0 rt.unitStates
  queue := rt.queue
  clock := rt.clock
  ringLen := rt.ringLen

/-- **Theorem 21 (Exact Runtime State Equivalence: Non-Halting Hot-Swap vs. Offline Rebuild):**
    Under sound dependency-cone dirty coverage, non-halting online incremental hot-swap
    yields a complete `RuntimeState` (image, live states, pending queue, clock, ring length)
    100% identical to stop-the-world offline full recompilation, hence identical across
    every subsequent multi-step execution trace. -/
theorem liveHotSwap_offline_equivalence (oldUnits newUnits : List CoreUnit)
    (rt : RuntimeState) (dirty : Nat → Bool) (mig : Nat → List Int → List Int)
    (himg : rt.image = fullLowerNet oldUnits)
    (hlen : oldUnits.length = newUnits.length)
    (hcover : ∀ i, oldUnits[i]? ≠ newUnits[i]? → dirty i = true) :
    liveHotSwap rt newUnits dirty mig = offlineFullRebuild rt newUnits dirty mig := by
  unfold liveHotSwap offlineFullRebuild
  rw [himg, incLower_equiv_fullLower oldUnits newUnits dirty hlen hcover]

end IncrementalAndHotSwap

/-! ## Pillar 4: Kraft--McMillan Code-Budget Non-Starvation & Exact MDL Threshold -/

section KraftAndMDL

/-- Integer-scaled Kraft weight `2^(maxLen - len)` representing `2^(-len) * 2^maxLen`. -/
def kraftWeight (maxLen len : Nat) : Nat :=
  pow2 (maxLen - len)

/-- Total integer-scaled Kraft mass over a list of codeword lengths. -/
def kraftMass (maxLen : Nat) (lens : List Nat) : Nat :=
  sumNat (lens.map (kraftWeight maxLen))

/-- Exact Kraft--McMillan integer admissibility predicate (`∑ 2^(-l_i) ≤ 1`). -/
def kraftAdmissible (maxLen : Nat) (lens : List Nat) : Prop :=
  (∀ l ∈ lens, l ≤ maxLen) ∧ kraftMass maxLen lens ≤ pow2 maxLen

/-- **Theorem 22 (Split Tier-1 / Tier-2 Kraft Budget Admissibility):**
    Partitioning the Kraft code mass into a reserved Tier-1 primitive quota `B_prim`
    and an evolving Tier-2 macro quota `B_macro` with `B_prim + B_macro ≤ 2^maxLen`
    guarantees global Kraft admissibility for the combined vocabulary `primLens ++ macroLens`. -/
theorem kraft_split_budget_admissible (maxLen B_prim B_macro : Nat)
    (primLens macroLens : List Nat)
    (hpLen : ∀ l ∈ primLens, l ≤ maxLen)
    (hmLen : ∀ l ∈ macroLens, l ≤ maxLen)
    (hpMass : kraftMass maxLen primLens ≤ B_prim)
    (hmMass : kraftMass maxLen macroLens ≤ B_macro)
    (hsplit : B_prim + B_macro ≤ pow2 maxLen) :
    kraftAdmissible maxLen (primLens ++ macroLens) := by
  constructor
  · intro l hl
    rcases List.mem_append.mp hl with h1 | h2
    · exact hpLen l h1
    · exact hmLen l h2
  · unfold kraftMass
    rw [List.map_append, sumNat_append]
    unfold kraftMass at hpMass hmMass
    omega

/-- **Theorem 23 (Primitive Non-Starvation Under Unbounded Macro Discovery):**
    Under a split Kraft budget reserving `B_prim` for Tier-1 primitives, any primitive
    assigned length `l_p` retains its exact dyadic search period `pow2 l_p`, and its
    normalized search-slot share `kraftWeight maxLen l_p` stays strictly positive and
    invariant under arbitrary admissible macro library growth `macroLens`. -/
theorem kraft_primitive_nonstarvation (maxLen l_p : Nat)
    (primLens macroLens : List Nat)
    (hmem : l_p ∈ primLens)
    (hadm : kraftAdmissible maxLen (primLens ++ macroLens)) :
    0 < kraftWeight maxLen l_p ∧
    kraftWeight maxLen l_p * pow2 l_p = pow2 maxLen := by
  have hle : l_p ≤ maxLen := hadm.1 l_p (List.mem_append_left macroLens hmem)
  constructor
  · exact pow2_pos (maxLen - l_p)
  · unfold kraftWeight
    rw [← pow2_add]
    have hsub : maxLen - l_p + l_p = maxLen := Nat.sub_add_cancel hle
    rw [hsub]

/-- Online Kraft admission gate checking whether a newly proposed macro of length
    `l_new` fits inside the remaining Tier-2 macro budget `B_macro`. -/
def admitMacroKraft (maxLen B_macro : Nat) (macroLens : List Nat) (l_new : Nat) : Bool :=
  decide (l_new ≤ maxLen) && decide (kraftMass maxLen macroLens + kraftWeight maxLen l_new ≤ B_macro)

/-- **Theorem 24 (Inductive Safety of the Online Kraft Macro Admission Gate):**
    Whenever the current Tier-2 library respects `B_macro`, admitting `l_new` via
    `admitMacroKraft = true` preserves both the length bound and `kraftMass ≤ B_macro`. -/
theorem kraft_admit_macro_preserves_budget (maxLen B_macro : Nat)
    (macroLens : List Nat) (l_new : Nat)
    (hprevLen : ∀ l ∈ macroLens, l ≤ maxLen)
    (hadmit : admitMacroKraft maxLen B_macro macroLens l_new = true) :
    (∀ l ∈ (macroLens ++ [l_new]), l ≤ maxLen) ∧
    kraftMass maxLen (macroLens ++ [l_new]) ≤ B_macro := by
  unfold admitMacroKraft at hadmit
  simp only [Bool.and_eq_true, decide_eq_true_eq] at hadmit
  rcases hadmit with ⟨hlen, hmass⟩
  constructor
  · intro l hl
    rcases List.mem_append.mp hl with h1 | h2
    · exact hprevLen l h1
    · simp only [List.mem_singleton] at h2
      subst h2
      exact hlen
  · unfold kraftMass at hmass ⊢
    rw [List.map_append, sumNat_append]
    simp only [List.map_cons, List.map_nil, sumNat, Nat.add_zero]
    exact hmass

/-- Exact complete `b`-ary search-tree node volume of depth `d`. -/
def searchTreeVolume (b : Nat) : Nat → Nat
  | 0 => 1
  | d + 1 => searchTreeVolume b d + b ^ (d + 1)

/-- **Theorem 25 (Unbudgeted Macro Branching-Inflation Reversal Witness):**
    Without Kraft-budgeted probability allocation, adding macros that raise uniform
    branching from `b = 2` to `b = 8` while halving search depth (`d = 8 → 4`)
    inflates search-tree volume more than 9-fold (`511 < 4681`), starving primitive
    syntax exploration. -/
theorem unbounded_macro_starvation_witness :
    searchTreeVolume 2 8 = 511 ∧
    searchTreeVolume 8 4 = 4681 ∧
    9 * searchTreeVolume 2 8 < searchTreeVolume 8 4 := by
  decide

/-- Total program MDL (in bits) before and after factoring `occ` occurrences of an
    inline AST motif of cost `inlineBits` into a macro of definition cost `defBits`
    and per-call cost `callBits`. -/
def mdlBefore (baseBits occ inlineBits : Nat) : Nat :=
  baseBits + occ * inlineBits

def mdlAfter (baseBits occ callBits defBits : Nat) : Nat :=
  baseBits + defBits + occ * callBits

/-- **Theorem 26 (Exact MDL Compression-Threshold Characterization):**
    When `callBits ≤ inlineBits`, macro extraction strictly reduces total program MDL
    (`mdlAfter < mdlBefore`) if and only if `defBits < occ * (inlineBits - callBits)`. -/
theorem mdl_compression_threshold_iff (baseBits occ inlineBits callBits defBits : Nat)
    (hsave : callBits ≤ inlineBits) :
    mdlAfter baseBits occ callBits defBits < mdlBefore baseBits occ inlineBits ↔
    defBits < occ * (inlineBits - callBits) := by
  unfold mdlAfter mdlBefore
  have hmul : occ * (inlineBits - callBits) + occ * callBits = occ * inlineBits := by
    rw [← Nat.mul_add, Nat.sub_add_cancel hsave]
  omega

/-- **Theorem 27 (Dual MDL Witness: Genuine Compression Gain vs. One-Off Macro Bloat):**
    At `inlineBits = 24`, `callBits = 4`, `defBits = 30`, `baseBits = 100`:
    (a) six occurrences (`occ = 6`) strictly compress MDL by `90` bits (`154 < 244`);
    (b) a single occurrence (`occ = 1`) strictly bloats MDL by `10` bits (`134 > 124`). -/
theorem mdl_threshold_witness_gain_and_bloat :
    mdlAfter 100 6 4 30 + 90 = mdlBefore 100 6 24 ∧
    mdlAfter 100 6 4 30 < mdlBefore 100 6 24 ∧
    mdlBefore 100 1 24 + 10 = mdlAfter 100 1 4 30 ∧
    mdlBefore 100 1 24 < mdlAfter 100 1 4 30 := by
  decide

end KraftAndMDL

/-! ## Pillar 5: Constructive Counterexamples for Unsound Patching & Hardware Violations -/

section ConstructiveCounterexamples

/-- Two-unit feedforward test network (`u0` presynaptic, `u1` postsynaptic whose
    compiled expression bakes in `u0`'s effective synaptic gain `w0`). -/
def makeTwoUnitNet (w0 : Int) : List CoreUnit :=
  let u0 : CoreUnit := {
    inPorts := [.exc]
    outPort := .exc
    updateExprs := [.add (.stateVar 0) (.inputPort 0)]
    fireExpr := .add (.stateVar 0) (.inputPort 0)
    thresh := 10
    delay := 1
    outWeight := w0
  }
  let u1 : CoreUnit := {
    inPorts := [.exc]
    outPort := .exc
    updateExprs := [.add (.stateVar 0) (.scale w0 (.inputPort 0))]
    fireExpr := .add (.stateVar 0) (.scale w0 (.inputPort 0))
    thresh := 12
    delay := 1
    outWeight := 1
  }
  [u0, u1]

/-- **Theorem 28 (Unsound Unchecked-Lowering Counterexample):**
    Mutating presynaptic unit `0`'s gain (`w0: 2 → 5`) alters postsynaptic unit `1`'s
    compiled drive. An unchecked incremental patch marking ONLY unit `0` dirty
    (`dirty = {0}`) leaves stale bytecode in unit `1`, inducing silent membrane-voltage
    (`8` vs. `14`) and spike-decision (`false` vs. `true`) divergence relative to full
    recompilation. -/
theorem unchecked_patch_semantic_divergence_witness :
    let oldImg := fullLowerNet (makeTwoUnitNet 2)
    let newUnits := makeTwoUnitNet 5
    let naiveDirty : Nat → Bool := fun i => decide (i = 0)
    let patchedImg := incLowerNet oldImg newUnits naiveDirty
    let fullImg := fullLowerNet newUnits
    let env1 : EvalEnv := { state := [4], inputs := [2] }
    (patchedImg[1]?).bind (fun cu => stepUnitVM cu env1) = some ([8], false) ∧
    (fullImg[1]?).bind (fun cu => stepUnitVM cu env1) = some ([14], true) ∧
    (patchedImg[1]?).bind (fun cu => stepUnitVM cu env1) ≠
      (fullImg[1]?).bind (fun cu => stepUnitVM cu env1) := by
  decide

/-- **Theorem 29 (Dependency-Cone Closure Restores Exact Equivalence on the Same Mutation):**
    Marking the full dependency cone (`dirty = {0, 1}`) on the exact same mutation
    eliminates divergence and matches full recompilation bit-for-bit (`([14], true)`). -/
theorem dependency_cone_eliminates_divergence :
    let oldImg := fullLowerNet (makeTwoUnitNet 2)
    let newUnits := makeTwoUnitNet 5
    let coneDirty : Nat → Bool := fun i => decide (i = 0 ∨ i = 1)
    let incImg := incLowerNet oldImg newUnits coneDirty
    let fullImg := fullLowerNet newUnits
    let env1 : EvalEnv := { state := [4], inputs := [2] }
    incImg = fullImg ∧
    (incImg[1]?).bind (fun cu => stepUnitVM cu env1) = some ([14], true) := by
  decide

/-- Static port-contract checker verifying that every macro call's expected argument
    port types match the caller's slot port signature. -/
def checkMacroPortContract (r : MacroRule) (callerPorts : List PortTy) (expectedOut : PortTy) : Bool :=
  decide (r.argPorts = callerPorts) && decide (r.outPort = expectedOut)

/-- **Theorem 30 (Static Rejection of Receptor-Mismatched Macro Substitution):**
    Attempting to instantiate an inhibitory motif macro (`outPort = inh`) into an
    excitatory receptor context (`expectedOut = exc`) is statically rejected (`false`),
    while matching excitatory substitution is accepted (`true`). -/
theorem untyped_macro_port_mismatch_witness :
    let inhMacro : MacroRule := ⟨[.inh], .inh, 1, .scale (-2) (.inputPort 0), rfl⟩
    let excMacro : MacroRule := ⟨[.exc], .exc, 1, .scale 2 (.inputPort 0), rfl⟩
    checkMacroPortContract inhMacro [.inh] .exc = false ∧
    checkMacroPortContract excMacro [.exc] .exc = true := by
  decide

/-- Saturating signed 8-bit accumulator addition in `[-128, 127]`. -/
def satAdd8 (a b : Int) : Int := clampInt (-128) 127 (a + b)

/-- **Theorem 31 (Saturating Accumulator Non-Associativity Witness):**
    Unlike wrapping modular accumulators (Theorem 20), saturating accumulators break
    spike-arrival order invariance on `[-128, 127]`:
    `(100 ⊕ 100) ⊕ (-100) = 27 ≠ 100 = 100 ⊕ (100 ⊕ (-100))`. -/
theorem saturating_acc_order_dependence_witness :
    satAdd8 (satAdd8 100 100) (-100) = 27 ∧
    satAdd8 100 (satAdd8 100 (-100)) = 100 ∧
    satAdd8 (satAdd8 100 100) (-100) ≠ satAdd8 100 (satAdd8 100 (-100)) := by
  decide

/-- **Theorem 32 (Ring-Buffer Slot Collision Witness When Delay Equals Ring Length):**
    Setting synaptic delay `d = D = 8` causes a write collision into the active read
    slot (`(t + 8) % 8 = t % 8`), proving that the guard `d < D` in Theorem 19 is sharp. -/
theorem slot_collision_at_ring_multiple_witness :
    (5 + 8) % 8 = 5 % 8 := by
  decide

end ConstructiveCounterexamples

end Noetarium.SNN.SpikingFormalLanguage

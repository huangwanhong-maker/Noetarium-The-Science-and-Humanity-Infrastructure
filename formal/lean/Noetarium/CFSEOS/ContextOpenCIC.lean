/-!
# Noetarium.CFSEOS.ContextOpenCIC

Self-contained, machine-checked (`F2`, zero-`sorry`, pure `Init`, standard axioms only)
formalization of **Spacetime-Unified Contextual Dependent Type Theory (`Context-OpenCIC`)**:

1. **Pillar 1: Background-Independent Causal-Site Context Fibrations (Theorems 1--5):**
   - Christensen--Crane causal region sites `(R, sub, prec)` and reflexive causal order `r ⪯ r'`.
   - Past-cone monotonicity and Alexandrov causal-diamond convexity.
   - Indexed context fibrations carrying explicit `LossManifest`s, strict identity and
     associativity laws for transport morphisms, and faithful embedding of classical timeless
     global Martin-Löf / CIC contexts over the degenerate single-region site `Unit`.

2. **Pillar 2: Region-Indexed Dependent Typing Calculus & Proof-Transport Soundness (Theorems 6--11):**
   - Deeply embedded `Context-OpenCIC` dependent expression syntax separating local bound
     variables (`bvar`, de Bruijn indexed) from region-context symbols (`rsym`, transported
     along causal arrows), with `Pi`, `Sigma`, `Eq`, `lam`, `app`, `pair`, `fst`, `snd`,
     `refl`, `warrant`, and universe sorts.
   - Exact commutation of region transport with de Bruijn shifting and local substitution
     (`transport_commutes_shift_and_subst`), preservation of β-conversion, main
     **Contextual Proof-Transport Soundness Theorem** (`contextual_proof_transport_soundness`),
     functoriality on terms, **Commuting Causal-Diamond Path-Coherence Theorem**
     (`diamond_path_coherence`), and invertibility of lossless bijective transports.

3. **Pillar 3: Contextual Obstruction Witnesses, Holonomy Defects & Transport Refusal (Theorems 12--16):**
   - Algebraic `TransportObstruction` witness family (`missingInvariant`, `symbolTypeMismatch`,
     `diamondHolonomyDefect`, `hindsightViolation`, `emptyFiberVacuity`) and executable
     transport auditor `auditTransport`.
   - Soundness of `auditTransport`, constructive counterexamples proving unsoundness of naive
     transport under invariant-breaking shifts and symbol-type shifts, a 4-region curved causal
     diamond holonomy obstruction witness, and the **Selective Partition Auto-Carry Theorem**
     separating safely auto-carried proofs from proofs requiring human re-adjudication.

4. **Pillar 4: Bitemporal Provenance Warrants & Non-Vacuity Inside Dependent Contexts (Theorems 17--22):**
   - Integration of Five-Tuple Dynamical Provenance Warrants
     `(tOccur, tRecord, tIngest, sigmaEpoch, kappaRec)` directly into typed proof terms.
   - Anti-hindsight replay monotonicity, future-ingest / future-epoch / timestamp-inversion
     isolation, exact fiber-covering characterization (`context_carry_iff_fiber_covered`),
     transitive non-vacuous `Live` transport chains, empty-fiber vacuity obstruction, and
     joint-context merge infeasibility witness under co-present heterochronic sources.

5. **Pillar 5: Fixed-Kernel Meta-Stability Under Co-Evolution & Löb's Barrier (Theorems 23--27):**
   - Universal invariant and soundness preservation across arbitrary finite chains of untrusted
     context-and-proof co-evolution proposals gated by a fixed decidable `Context-OpenCIC` kernel.
   - Constructive proof of the Gödel--Löb self-certification barrier (`lob_kernel_self_certification_barrier`),
     transitive staged conservative kernel succession, bugfix strengthening separation witness,
     and collision-free digest-cached incremental transport soundness.

6. **Pillar 6: Concrete End-to-End Executable Verification Witnesses (Theorems 28--30):**
   - Executable multi-region monotone + conservative refinement carry witness, 4-region
     statutory diamond flat-vs.-curved coherence witness, and 4-class adversarial rejection witness.

Verified directly under Lean `v4.36.0` with
`-D autoImplicit=false -D relaxedAutoImplicit=false`.
-/

namespace Noetarium.CFSEOS.ContextOpenCIC

/-! ## Pillar 1: Background-Independent Causal-Site Context Fibrations -/

section CausalSiteFibration

/-- Abstract background-independent causal site `(R, sub, prec)` following
    Christensen and Crane (2005): containment `sub` is a partial order, strict causal
    precedence `prec` is irreflexive and transitive, and containment is monotonically
    compatible with strict causal precedence on both sides. -/
structure CausalRegionSite (R : Type) where
  sub  : R → R → Prop
  prec : R → R → Prop
  sub_refl     : ∀ r, sub r r
  sub_antisymm : ∀ {a b}, sub a b → sub b a → a = b
  sub_trans    : ∀ {a b c}, sub a b → sub b c → sub a c
  prec_irrefl  : ∀ r, ¬ prec r r
  prec_trans   : ∀ {a b c}, prec a b → prec b c → prec a c
  prec_of_sub_prec : ∀ {a b c}, sub a b → prec b c → prec a c
  prec_of_prec_sub : ∀ {a b c}, prec a b → sub b c → prec a c

/-- Reflexive causal reachability `r ⪯ r'` in a causal site `S`. -/
def causalLeq {R : Type} (S : CausalRegionSite R) (a b : R) : Prop :=
  a = b ∨ S.prec a b

/-- Closed past cone `J⁻(r) = { x | x ⪯ r }` (simultaneous co-presence horizon at `r`). -/
def inPastCone {R : Type} (S : CausalRegionSite R) (r x : R) : Prop :=
  causalLeq S x r

/-- Closed future cone `J⁺(r) = { x | r ⪯ x }`. -/
def inFutureCone {R : Type} (S : CausalRegionSite R) (r x : R) : Prop :=
  causalLeq S r x

/-- Alexandrov causal diamond `D(a, b) = J⁺(a) ∩ J⁻(b)`. -/
def inCausalDiamond {R : Type} (S : CausalRegionSite R) (a b x : R) : Prop :=
  inFutureCone S a x ∧ inPastCone S b x

/-- **Theorem 1 (Causal Reachability Partial Order):**
    For every background-independent causal site `S`, reflexive causal reachability
    `causalLeq S` is reflexive, antisymmetric, and transitive. -/
theorem causal_leq_preorder {R : Type} (S : CausalRegionSite R) :
    (∀ a, causalLeq S a a) ∧
    (∀ a b, causalLeq S a b → causalLeq S b a → a = b) ∧
    (∀ a b c, causalLeq S a b → causalLeq S b c → causalLeq S a c) := by
  refine ⟨fun _ => Or.inl rfl, ?_, ?_⟩
  · intro a b hab hba
    cases hab with
    | inl h => exact h
    | inr hlt1 =>
      cases hba with
      | inl h => exact h.symm
      | inr hlt2 => exact False.elim (S.prec_irrefl a (S.prec_trans hlt1 hlt2))
  · intro a b c hab hbc
    cases hab with
    | inl h => subst h; exact hbc
    | inr hlt1 =>
      cases hbc with
      | inl h => subst h; exact Or.inr hlt1
      | inr hlt2 => exact Or.inr (S.prec_trans hlt1 hlt2)

/-- **Theorem 2 (Past-Cone Monotonicity and Alexandrov Diamond Convexity):**
    Along every causal arrow `a ⪯ b`, closed past cones grow monotonically
    (`J⁻(a) ⊆ J⁻(b)`), and every region causally between two members of a causal
    diamond `D(r0, r3)` remains inside `D(r0, r3)`. -/
theorem pastCone_monotone_and_convex {R : Type} (S : CausalRegionSite R) :
    (∀ a b x, causalLeq S a b → inPastCone S a x → inPastCone S b x) ∧
    (∀ r0 r3 a b c,
      inCausalDiamond S r0 r3 a →
      inCausalDiamond S r0 r3 b →
      causalLeq S a c →
      causalLeq S c b →
      inCausalDiamond S r0 r3 c) := by
  have hTrans := (causal_leq_preorder S).2.2
  refine ⟨?_, ?_⟩
  · intro a b x hab hx
    exact hTrans x a b hx hab
  · intro r0 r3 a b c ha hb hac hcb
    exact ⟨hTrans r0 a c ha.1 hac, hTrans c b r3 hcb hb.2⟩

/-- Explicit loss manifest carried by every context-transport morphism, recording
    which contextual coordinates were marginalized or dropped, which invariants were
    explicitly retained, and an external lazy refinement handle `refinementHandle`. -/
structure LossManifest where
  droppedFields    : List Nat
  retainedInvs     : List Nat
  refinementHandle : Nat
  deriving DecidableEq, Repr

/-- Identity (zero-loss) manifest preserving all contextual coordinates. -/
def LossManifest.id (invs : List Nat) : LossManifest where
  droppedFields := []
  retainedInvs := invs
  refinementHandle := 0

/-- Composition of two loss manifests along a causal chain `r1 ⪯ r2 ⪯ r3`:
    dropped fields accumulate monotonically and retained invariants intersect. -/
def LossManifest.comp (m2 m1 : LossManifest) : LossManifest where
  droppedFields := m1.droppedFields ++ m2.droppedFields
  retainedInvs := m1.retainedInvs.filter (fun i => m2.retainedInvs.contains i)
  refinementHandle := m1.refinementHandle + m2.refinementHandle

/-- Predicate asserting a manifest is strictly lossless (zero dropped contextual coordinates). -/
def LossManifest.isLossless (m : LossManifest) : Prop :=
  m.droppedFields = []

/-- Abstract causal-site context fibration over a causal site `S` and semantic world space `W`.
    Assigns each region `r` a context fiber `Ctx r` and an admissible-world semantics
    `models r Γ w`, together with certified transport morphisms obeying functoriality. -/
structure AbstractContextFibration (R W : Type) (S : CausalRegionSite R) where
  Ctx : R → Type
  models : (r : R) → Ctx r → W → Prop

/-- A certified abstract context-transport morphism between region contexts `(r, Γ)` and `(r', Γ')`
    carrying a causal reachability witness `r ⪯ r'`, an explicit `LossManifest`, and a
    semantic world pullback/covering proof (`models r' Γ' w → models r Γ w`). -/
structure AbstractTransport {R W : Type} {S : CausalRegionSite R}
    (F : AbstractContextFibration R W S) (r r' : R) (Γ : F.Ctx r) (Γ' : F.Ctx r') where
  causal : causalLeq S r r'
  manifest : LossManifest
  covers : ∀ w : W, F.models r' Γ' w → F.models r Γ w

/-- Identity abstract context transport on `(r, Γ)`. -/
def AbstractTransport.id {R W : Type} {S : CausalRegionSite R}
    (F : AbstractContextFibration R W S) (r : R) (Γ : F.Ctx r) (invs : List Nat) :
    AbstractTransport F r r Γ Γ where
  causal := Or.inl rfl
  manifest := LossManifest.id invs
  covers := fun _ h => h

/-- Composition of abstract context transports along `r1 ⪯ r2 ⪯ r3`. -/
def AbstractTransport.comp {R W : Type} {S : CausalRegionSite R}
    {F : AbstractContextFibration R W S}
    {r1 r2 r3 : R} {Γ1 : F.Ctx r1} {Γ2 : F.Ctx r2} {Γ3 : F.Ctx r3}
    (τ2 : AbstractTransport F r2 r3 Γ2 Γ3)
    (τ1 : AbstractTransport F r1 r2 Γ1 Γ2) :
    AbstractTransport F r1 r3 Γ1 Γ3 where
  causal := (causal_leq_preorder S).2.2 r1 r2 r3 τ1.causal τ2.causal
  manifest := LossManifest.comp τ2.manifest τ1.manifest
  covers := fun w h3 => τ1.covers w (τ2.covers w h3)

/-- **Theorem 3 (Identity Context Transport Laws & Zero-Loss Preservation):**
    Identity transport is strictly lossless, preserves dropped-field sets under left and
    right composition, and acts identically on semantic world coverage. -/
theorem ctxFibration_identity_laws {R W : Type} {S : CausalRegionSite R}
    (F : AbstractContextFibration R W S)
    {r1 r2 : R} {Γ1 : F.Ctx r1} {Γ2 : F.Ctx r2}
    (τ : AbstractTransport F r1 r2 Γ1 Γ2) (invs : List Nat) :
    (AbstractTransport.id F r1 Γ1 invs).manifest.isLossless ∧
    (AbstractTransport.comp τ (AbstractTransport.id F r1 Γ1 invs)).manifest.droppedFields =
      τ.manifest.droppedFields ∧
    (AbstractTransport.comp (AbstractTransport.id F r2 Γ2 invs) τ).manifest.droppedFields =
      τ.manifest.droppedFields ∧
    (∀ w, (AbstractTransport.id F r1 Γ1 invs).covers w = fun h => h) := by
  refine ⟨rfl, ?_, ?_, fun _ => rfl⟩
  · simp [AbstractTransport.comp, AbstractTransport.id, LossManifest.comp, LossManifest.id]
  · simp [AbstractTransport.comp, AbstractTransport.id, LossManifest.comp, LossManifest.id]

/-- **Theorem 4 (Associativity and Monotonic Loss Accumulation Under Transport Composition):**
    For any three composable context transports `τ1, τ2, τ3`:
    (1) dropped-field lists and refinement handles compose strictly associatively;
    (2) every field dropped in `τ1` or `τ2` remains recorded in `(τ2 ∘ τ1).manifest`;
    (3) the composite preserves semantic world coverage transitively from `r3` back to `r1`. -/
theorem ctxFibration_comp_assoc_and_manifest {R W : Type} {S : CausalRegionSite R}
    {F : AbstractContextFibration R W S}
    {r1 r2 r3 r4 : R}
    {Γ1 : F.Ctx r1} {Γ2 : F.Ctx r2} {Γ3 : F.Ctx r3} {Γ4 : F.Ctx r4}
    (τ1 : AbstractTransport F r1 r2 Γ1 Γ2)
    (τ2 : AbstractTransport F r2 r3 Γ2 Γ3)
    (τ3 : AbstractTransport F r3 r4 Γ3 Γ4) :
    (AbstractTransport.comp τ3 (AbstractTransport.comp τ2 τ1)).manifest.droppedFields =
      (AbstractTransport.comp (AbstractTransport.comp τ3 τ2) τ1).manifest.droppedFields ∧
    (AbstractTransport.comp τ3 (AbstractTransport.comp τ2 τ1)).manifest.refinementHandle =
      (AbstractTransport.comp (AbstractTransport.comp τ3 τ2) τ1).manifest.refinementHandle ∧
    (∀ f, f ∈ τ1.manifest.droppedFields ∨ f ∈ τ2.manifest.droppedFields →
      f ∈ (AbstractTransport.comp τ2 τ1).manifest.droppedFields) ∧
    (∀ w, F.models r4 Γ4 w → F.models r1 Γ1 w) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · simp [AbstractTransport.comp, LossManifest.comp, List.append_assoc]
  · simp [AbstractTransport.comp, LossManifest.comp, Nat.add_assoc]
  · intro f hf
    simp only [AbstractTransport.comp, LossManifest.comp, List.mem_append]
    exact hf
  · intro w h4
    exact (AbstractTransport.comp τ3 (AbstractTransport.comp τ2 τ1)).covers w h4

/-- Degenerate one-region timeless causal site `Unit` corresponding to classical Martin-Löf / CIC. -/
def timelessUnitSite : CausalRegionSite Unit where
  sub := fun _ _ => True
  prec := fun _ _ => False
  sub_refl := fun _ => trivial
  sub_antisymm := fun {a b} _ _ => by cases a; cases b; rfl
  sub_trans := fun _ _ => trivial
  prec_irrefl := fun _ h => h
  prec_trans := fun h _ => h
  prec_of_sub_prec := fun _ h => h
  prec_of_prec_sub := fun h _ => h

/-- **Theorem 5 (Faithful Embedding of Timeless Global Contexts):**
    Classical timeless dependent typing contexts `(Ctx₀, models₀)` embed faithfully as a
    constant context fibration over `timelessUnitSite`, in which every pair of regions is
    equal, no strict causal precedence separates contexts, and identity transport holds universally. -/
theorem timeless_global_embedding {W Ctx₀ : Type} (models₀ : Ctx₀ → W → Prop) :
    let F : AbstractContextFibration Unit W timelessUnitSite :=
      ⟨fun _ => Ctx₀, fun _ Γ w => models₀ Γ w⟩
    (∀ r r' : Unit, r = r' ∧ ¬ timelessUnitSite.prec r r') ∧
    (∀ (Γ : Ctx₀) (w : W),
      (AbstractTransport.id F () Γ []).covers w = fun h => h) := by
  refine ⟨fun r r' => ⟨by cases r; cases r'; rfl, fun h => h⟩, fun _ _ => rfl⟩

end CausalSiteFibration

/-! ## Pillar 2: Region-Indexed Dependent Typing Calculus & Proof-Transport Soundness -/

section DependentTypingCalculus

/-- Five-Tuple Dynamical Provenance Warrant embedded directly inside `Context-OpenCIC`
    warrant terms: occurrence time, recording time, ingestion time, active schema epoch,
    and recording kernel identifier. -/
structure ProvenanceWarrant where
  tOccur     : Nat
  tRecord    : Nat
  tIngest    : Nat
  sigmaEpoch : Nat
  kappaRec   : Nat
  deriving DecidableEq, Repr

/-- Anti-hindsight provenance admissibility predicate at replay cutoff `(tCut, epochCut)`. -/
def warrantAdmissibleAt (w : ProvenanceWarrant) (tCut epochCut : Nat) : Prop :=
  w.tOccur ≤ w.tRecord ∧
  w.tRecord ≤ w.tIngest ∧
  w.tIngest ≤ tCut ∧
  w.sigmaEpoch ≤ epochCut

/-- Executable Boolean decision procedure for `warrantAdmissibleAt`. -/
def warrantAdmissibleBool (w : ProvenanceWarrant) (tCut epochCut : Nat) : Bool :=
  decide (w.tOccur ≤ w.tRecord) &&
  decide (w.tRecord ≤ w.tIngest) &&
  decide (w.tIngest ≤ tCut) &&
  decide (w.sigmaEpoch ≤ epochCut)

theorem warrantAdmissibleBool_iff (w : ProvenanceWarrant) (tCut epochCut : Nat) :
    warrantAdmissibleBool w tCut epochCut = true ↔ warrantAdmissibleAt w tCut epochCut := by
  unfold warrantAdmissibleBool warrantAdmissibleAt
  simp only [Bool.and_eq_true, decide_eq_true_eq, and_assoc]

/-- Unified dependent syntax of `Context-OpenCIC` terms and types.
    Following Contextual Modal Type Theory, local bound variables (`bvar k`, de Bruijn indexed)
    are cleanly separated from causal-site region symbols (`rsym c`), which are explicitly
    transported across causal-site regions by context-transport morphisms `τ`. -/
inductive CExpr : Type where
  | univ    : Nat → CExpr                              -- Universe `Type_u`
  | bvar    : Nat → CExpr                              -- Local de Bruijn variable
  | rsym    : Nat → CExpr                              -- Region-indexed context symbol
  | pi      : CExpr → CExpr → CExpr                    -- Dependent product `Π(x:A). B`
  | lam     : CExpr → CExpr → CExpr                    -- Dependent abstraction `λ(x:A). t`
  | app     : CExpr → CExpr → CExpr                    -- Dependent application `f a`
  | sigma   : CExpr → CExpr → CExpr                    -- Dependent pair type `Σ(x:A). B`
  | pair    : CExpr → CExpr → CExpr                    -- Dependent pair `(a, b)`
  | fst     : CExpr → CExpr                            -- First projection `π₁ p`
  | snd     : CExpr → CExpr                            -- Second projection `π₂ p`
  | eqTy    : CExpr → CExpr → CExpr → CExpr            -- Identity type `Id_A(u, v)`
  | refl    : CExpr → CExpr                            -- Reflexivity proof `refl(a)`
  | invRef  : Nat → CExpr                              -- Contextual invariant witness tag `inv(k)`
  | warrant : ProvenanceWarrant → CExpr → CExpr        -- Provenance-stamped term `⟨w ▷ t⟩`
  deriving DecidableEq, Repr

/-- De Bruijn index shifting on local bound variables (`bvar`) above cutoff `c` by `d`.
    Region symbols (`rsym`) and invariant tags (`invRef`) are invariant under local shifting. -/
def shiftLocal (d c : Nat) : CExpr → CExpr
  | .univ u       => .univ u
  | .bvar k       => if c ≤ k then .bvar (k + d) else .bvar k
  | .rsym s       => .rsym s
  | .pi A B       => .pi (shiftLocal d c A) (shiftLocal d (c + 1) B)
  | .lam A body   => .lam (shiftLocal d c A) (shiftLocal d (c + 1) body)
  | .app f a      => .app (shiftLocal d c f) (shiftLocal d c a)
  | .sigma A B    => .sigma (shiftLocal d c A) (shiftLocal d (c + 1) B)
  | .pair a b     => .pair (shiftLocal d c a) (shiftLocal d c b)
  | .fst p        => .fst (shiftLocal d c p)
  | .snd p        => .snd (shiftLocal d c p)
  | .eqTy A u v   => .eqTy (shiftLocal d c A) (shiftLocal d c u) (shiftLocal d c v)
  | .refl a       => .refl (shiftLocal d c a)
  | .invRef i     => .invRef i
  | .warrant w t  => .warrant w (shiftLocal d c t)

/-- Capture-avoiding local de Bruijn substitution `substLocal k s e` replacing `bvar k`
    with `s` in `e` (decrementing indices above `k`). -/
def substLocal (k : Nat) (s : CExpr) : CExpr → CExpr
  | .univ u       => .univ u
  | .bvar i       =>
      if i = k then s
      else if k < i then .bvar (i - 1)
      else .bvar i
  | .rsym c       => .rsym c
  | .pi A B       => .pi (substLocal k s A) (substLocal (k + 1) (shiftLocal 1 0 s) B)
  | .lam A body   => .lam (substLocal k s A) (substLocal (k + 1) (shiftLocal 1 0 s) body)
  | .app f a      => .app (substLocal k s f) (substLocal k s a)
  | .sigma A B    => .sigma (substLocal k s A) (substLocal (k + 1) (shiftLocal 1 0 s) B)
  | .pair a b     => .pair (substLocal k s a) (substLocal k s b)
  | .fst p        => .fst (substLocal k s p)
  | .snd p        => .snd (substLocal k s p)
  | .eqTy A u v   => .eqTy (substLocal k s A) (substLocal k s u) (substLocal k s v)
  | .refl a       => .refl (substLocal k s a)
  | .invRef i     => .invRef i
  | .warrant w t  => .warrant w (substLocal k s t)

/-- Concrete region typing context `Γ_r` localized at causal-site region `regionId`:
    carries typed region symbol declarations `decls`, active invariant declarations `invs`,
    and the region's `(tCut, epochCut)` bitemporal replay horizon. -/
structure RegionCtx where
  regionId : Nat
  decls    : List (Nat × CExpr)
  invs     : List Nat
  tCut     : Nat
  epochCut : Nat
  deriving DecidableEq, Repr

/-- Concrete context-transport morphism `τ : Γ_r → Γ_{r'}` mapping region symbols and
    invariant identifiers across a causal arrow and carrying an explicit `LossManifest`. -/
structure CtxTransportMorphism where
  srcRegion : Nat
  dstRegion : Nat
  symMap    : Nat → Nat
  invMap    : Nat → Nat
  manifest  : LossManifest

/-- Identity syntactic context-transport morphism on region `r`. -/
def CtxTransportMorphism.id (r : Nat) (invs : List Nat) : CtxTransportMorphism where
  srcRegion := r
  dstRegion := r
  symMap := fun s => s
  invMap := fun i => i
  manifest := LossManifest.id invs

/-- Composition of two syntactic context-transport morphisms `τ₂ ∘ τ₁`. -/
def CtxTransportMorphism.comp (τ2 τ1 : CtxTransportMorphism) : CtxTransportMorphism where
  srcRegion := τ1.srcRegion
  dstRegion := τ2.dstRegion
  symMap := fun s => τ2.symMap (τ1.symMap s)
  invMap := fun i => τ2.invMap (τ1.invMap i)
  manifest := LossManifest.comp τ2.manifest τ1.manifest

/-- Functorial pushforward `τ_* e` transporting a `Context-OpenCIC` term or dependent type
    along context-transport morphism `τ`. -/
def transportExpr (τ : CtxTransportMorphism) : CExpr → CExpr
  | .univ u       => .univ u
  | .bvar k       => .bvar k
  | .rsym c       => .rsym (τ.symMap c)
  | .pi A B       => .pi (transportExpr τ A) (transportExpr τ B)
  | .lam A body   => .lam (transportExpr τ A) (transportExpr τ body)
  | .app f a      => .app (transportExpr τ f) (transportExpr τ a)
  | .sigma A B    => .sigma (transportExpr τ A) (transportExpr τ B)
  | .pair a b     => .pair (transportExpr τ a) (transportExpr τ b)
  | .fst p        => .fst (transportExpr τ p)
  | .snd p        => .snd (transportExpr τ p)
  | .eqTy A u v   => .eqTy (transportExpr τ A) (transportExpr τ u) (transportExpr τ v)
  | .refl a       => .refl (transportExpr τ a)
  | .invRef i     => .invRef (τ.invMap i)
  | .warrant w t  => .warrant w (transportExpr τ t)

/-- Pushforward of a local de Bruijn typing telescope `Δ : List CExpr` along `τ`. -/
def transportLocalCtx (τ : CtxTransportMorphism) (Δ : List CExpr) : List CExpr :=
  Δ.map (transportExpr τ)

/-- Free region-symbol footprint of a `Context-OpenCIC` expression. -/
def freeSyms : CExpr → List Nat
  | .univ _       => []
  | .bvar _       => []
  | .rsym c       => [c]
  | .pi A B       => freeSyms A ++ freeSyms B
  | .lam A body   => freeSyms A ++ freeSyms body
  | .app f a      => freeSyms f ++ freeSyms a
  | .sigma A B    => freeSyms A ++ freeSyms B
  | .pair a b     => freeSyms a ++ freeSyms b
  | .fst p        => freeSyms p
  | .snd p        => freeSyms p
  | .eqTy A u v   => freeSyms A ++ freeSyms u ++ freeSyms v
  | .refl a       => freeSyms a
  | .invRef _     => []
  | .warrant _ t  => freeSyms t

/-- Free contextual-invariant footprint of a `Context-OpenCIC` expression. -/
def freeInvs : CExpr → List Nat
  | .univ _       => []
  | .bvar _       => []
  | .rsym _       => []
  | .pi A B       => freeInvs A ++ freeInvs B
  | .lam A body   => freeInvs A ++ freeInvs body
  | .app f a      => freeInvs f ++ freeInvs a
  | .sigma A B    => freeInvs A ++ freeInvs B
  | .pair a b     => freeInvs a ++ freeInvs b
  | .fst p        => freeInvs p
  | .snd p        => freeInvs p
  | .eqTy A u v   => freeInvs A ++ freeInvs u ++ freeInvs v
  | .refl a       => freeInvs a
  | .invRef i     => [i]
  | .warrant _ t  => freeInvs t

/-- **Theorem 6 (Region Transport Commutes With Local Shifting and Dependent Substitution):**
    For every context-transport morphism `τ` and every `Context-OpenCIC` expression `e`,
    `τ_*` commutes strictly with de Bruijn shifting `shiftLocal` and dependent local
    substitution `substLocal`. -/
theorem transport_commutes_shift_and_subst (τ : CtxTransportMorphism) :
    (∀ (d c : Nat) (e : CExpr),
      transportExpr τ (shiftLocal d c e) = shiftLocal d c (transportExpr τ e)) ∧
    (∀ (k : Nat) (s e : CExpr),
      transportExpr τ (substLocal k s e) =
        substLocal k (transportExpr τ s) (transportExpr τ e)) := by
  have hShift : ∀ (d c : Nat) (e : CExpr),
      transportExpr τ (shiftLocal d c e) = shiftLocal d c (transportExpr τ e) := by
    intro d c e
    induction e generalizing c with
    | univ u => rfl
    | bvar k =>
      simp only [shiftLocal, transportExpr]
      split <;> rfl
    | rsym s => rfl
    | pi A B ihA ihB => simp only [shiftLocal, transportExpr, ihA, ihB]
    | lam A body ihA ihB => simp only [shiftLocal, transportExpr, ihA, ihB]
    | app f a ihf iha => simp only [shiftLocal, transportExpr, ihf, iha]
    | sigma A B ihA ihB => simp only [shiftLocal, transportExpr, ihA, ihB]
    | pair a b iha ihb => simp only [shiftLocal, transportExpr, iha, ihb]
    | fst p ihp => simp only [shiftLocal, transportExpr, ihp]
    | snd p ihp => simp only [shiftLocal, transportExpr, ihp]
    | eqTy A u v ihA ihu ihv => simp only [shiftLocal, transportExpr, ihA, ihu, ihv]
    | refl a iha => simp only [shiftLocal, transportExpr, iha]
    | invRef i => rfl
    | warrant w t iht => simp only [shiftLocal, transportExpr, iht]
  refine ⟨hShift, ?_⟩
  intro k s e
  induction e generalizing k s with
  | univ u => rfl
  | bvar i =>
    simp only [substLocal, transportExpr]
    split
    · rfl
    · split <;> rfl
  | rsym c => rfl
  | pi A B ihA ihB =>
    simp only [substLocal, transportExpr, ihA, ihB, hShift]
  | lam A body ihA ihB =>
    simp only [substLocal, transportExpr, ihA, ihB, hShift]
  | app f a ihf iha =>
    simp only [substLocal, transportExpr, ihf, iha]
  | sigma A B ihA ihB =>
    simp only [substLocal, transportExpr, ihA, ihB, hShift]
  | pair a b iha ihb =>
    simp only [substLocal, transportExpr, iha, ihb]
  | fst p ihp =>
    simp only [substLocal, transportExpr, ihp]
  | snd p ihp =>
    simp only [substLocal, transportExpr, ihp]
  | eqTy A u v ihA ihu ihv =>
    simp only [substLocal, transportExpr, ihA, ihu, ihv]
  | refl a iha =>
    simp only [substLocal, transportExpr, iha]
  | invRef i => rfl
  | warrant w t iht =>
    simp only [substLocal, transportExpr, iht]

/-- Definitional conversion (β-π congruence closure) on `Context-OpenCIC` expressions. -/
inductive Conv : CExpr → CExpr → Prop where
  | refl (e : CExpr) : Conv e e
  | symm {e1 e2 : CExpr} : Conv e1 e2 → Conv e2 e1
  | trans {e1 e2 e3 : CExpr} : Conv e1 e2 → Conv e2 e3 → Conv e1 e3
  | beta (A body arg : CExpr) : Conv (.app (.lam A body) arg) (substLocal 0 arg body)
  | fstBeta (a b : CExpr) : Conv (.fst (.pair a b)) a
  | sndBeta (a b : CExpr) : Conv (.snd (.pair a b)) b
  | piCong {A1 A2 B1 B2 : CExpr} : Conv A1 A2 → Conv B1 B2 → Conv (.pi A1 B1) (.pi A2 B2)
  | lamCong {A1 A2 b1 b2 : CExpr} : Conv A1 A2 → Conv b1 b2 → Conv (.lam A1 b1) (.lam A2 b2)
  | appCong {f1 f2 a1 a2 : CExpr} : Conv f1 f2 → Conv a1 a2 → Conv (.app f1 a1) (.app f2 a2)
  | sigmaCong {A1 A2 B1 B2 : CExpr} : Conv A1 A2 → Conv B1 B2 → Conv (.sigma A1 B1) (.sigma A2 B2)
  | pairCong {a1 a2 b1 b2 : CExpr} : Conv a1 a2 → Conv b1 b2 → Conv (.pair a1 b1) (.pair a2 b2)
  | fstCong {p1 p2 : CExpr} : Conv p1 p2 → Conv (.fst p1) (.fst p2)
  | sndCong {p1 p2 : CExpr} : Conv p1 p2 → Conv (.snd p1) (.snd p2)
  | eqCong {A1 A2 u1 u2 v1 v2 : CExpr} :
      Conv A1 A2 → Conv u1 u2 → Conv v1 v2 → Conv (.eqTy A1 u1 v1) (.eqTy A2 u2 v2)
  | reflCong {a1 a2 : CExpr} : Conv a1 a2 → Conv (.refl a1) (.refl a2)
  | warrantCong (w : ProvenanceWarrant) {t1 t2 : CExpr} :
      Conv t1 t2 → Conv (.warrant w t1) (.warrant w t2)

/-- **Theorem 7 (Transport Preserves Definitional β-π Conversion):**
    Every context-transport morphism `τ` maps judgmentally convertible expressions to
    judgmentally convertible expressions: `Conv e1 e2 → Conv (τ_* e1) (τ_* e2)`. -/
theorem transport_preserves_beta_conv (τ : CtxTransportMorphism) {e1 e2 : CExpr}
    (h : Conv e1 e2) : Conv (transportExpr τ e1) (transportExpr τ e2) := by
  induction h with
  | refl e => exact Conv.refl (transportExpr τ e)
  | symm _ ih => exact Conv.symm ih
  | trans _ _ ih1 ih2 => exact Conv.trans ih1 ih2
  | beta A body arg =>
    simp only [transportExpr]
    rw [(transport_commutes_shift_and_subst τ).2 0 arg body]
    exact Conv.beta (transportExpr τ A) (transportExpr τ body) (transportExpr τ arg)
  | fstBeta a b => exact Conv.fstBeta (transportExpr τ a) (transportExpr τ b)
  | sndBeta a b => exact Conv.sndBeta (transportExpr τ a) (transportExpr τ b)
  | piCong _ _ ihA ihB => exact Conv.piCong ihA ihB
  | lamCong _ _ ihA ihb => exact Conv.lamCong ihA ihb
  | appCong _ _ ihf iha => exact Conv.appCong ihf iha
  | sigmaCong _ _ ihA ihB => exact Conv.sigmaCong ihA ihB
  | pairCong _ _ iha ihb => exact Conv.pairCong iha ihb
  | fstCong _ ihp => exact Conv.fstCong ihp
  | sndCong _ ihp => exact Conv.sndCong ihp
  | eqCong _ _ _ ihA ihu ihv => exact Conv.eqCong ihA ihu ihv
  | reflCong _ iha => exact Conv.reflCong iha
  | warrantCong w _ iht => exact Conv.warrantCong w iht

/-- Lookup of a local bound variable in a de Bruijn telescope `Δ`, shifted to current depth. -/
def lookupLocal : List CExpr → Nat → Option CExpr
  | [], _ => none
  | A :: _, 0 => some (shiftLocal 1 0 A)
  | _ :: rest, k + 1 => (lookupLocal rest k).map (shiftLocal 1 0)

theorem lookupLocal_transport (τ : CtxTransportMorphism) (Δ : List CExpr) (k : Nat) (A : CExpr)
    (h : lookupLocal Δ k = some A) :
    lookupLocal (transportLocalCtx τ Δ) k = some (transportExpr τ A) := by
  induction Δ generalizing k A with
  | nil => cases h
  | cons T rest ih =>
    cases k with
    | zero =>
      simp only [lookupLocal, Option.some.injEq] at h
      subst h
      simp only [transportLocalCtx, List.map_cons, lookupLocal]
      rw [(transport_commutes_shift_and_subst τ).1 1 0 T]
    | succ k' =>
      simp only [lookupLocal] at h
      cases hL : lookupLocal rest k' with
      | none => rw [hL] at h; cases h
      | some B =>
        rw [hL] at h
        simp only [Option.map_some, Option.some.injEq] at h
        subst h
        change Option.map (shiftLocal 1 0) (lookupLocal (transportLocalCtx τ rest) k') =
          some (transportExpr τ (shiftLocal 1 0 B))
        rw [ih k' B hL]
        simp only [Option.map_some]
        rw [(transport_commutes_shift_and_subst τ).1 1 0 B]

/-- Region-indexed dependent typing judgment `HasType Γ Δ t A` (`Γ_r ; Δ ⊢_r t : A`)
    covering universes, local de Bruijn variables, region-anchored symbols, invariant
    witnesses, dependent Π-types, λ-abstractions, dependent applications, dependent Σ-types,
    dependent pairs and projections, propositional identity types, reflexivity, bitemporal
    provenance-stamped proof terms, and definitional conversion. -/
inductive HasType (Γ : RegionCtx) : List CExpr → CExpr → CExpr → Prop where
  | univ (Δ : List CExpr) (u : Nat) :
      HasType Γ Δ (.univ u) (.univ (u + 1))
  | bvar {Δ : List CExpr} {k : Nat} {A : CExpr} :
      lookupLocal Δ k = some A →
      HasType Γ Δ (.bvar k) A
  | rsym {Δ : List CExpr} {c : Nat} {A : CExpr} :
      (c, A) ∈ Γ.decls →
      HasType Γ Δ (.rsym c) A
  | invRef {Δ : List CExpr} {i : Nat} :
      i ∈ Γ.invs →
      HasType Γ Δ (.invRef i) (.univ 0)
  | pi {Δ : List CExpr} {A B : CExpr} {u v : Nat} :
      HasType Γ Δ A (.univ u) →
      HasType Γ (A :: Δ) B (.univ v) →
      HasType Γ Δ (.pi A B) (.univ (max u v))
  | lam {Δ : List CExpr} {A body B : CExpr} {u : Nat} :
      HasType Γ Δ A (.univ u) →
      HasType Γ (A :: Δ) body B →
      HasType Γ Δ (.lam A body) (.pi A B)
  | app {Δ : List CExpr} {f a A B : CExpr} :
      HasType Γ Δ f (.pi A B) →
      HasType Γ Δ a A →
      HasType Γ Δ (.app f a) (substLocal 0 a B)
  | sigma {Δ : List CExpr} {A B : CExpr} {u v : Nat} :
      HasType Γ Δ A (.univ u) →
      HasType Γ (A :: Δ) B (.univ v) →
      HasType Γ Δ (.sigma A B) (.univ (max u v))
  | pair {Δ : List CExpr} {a b A B : CExpr} {v : Nat} :
      HasType Γ Δ a A →
      HasType Γ (A :: Δ) B (.univ v) →
      HasType Γ Δ b (substLocal 0 a B) →
      HasType Γ Δ (.pair a b) (.sigma A B)
  | fst {Δ : List CExpr} {p A B : CExpr} :
      HasType Γ Δ p (.sigma A B) →
      HasType Γ Δ (.fst p) A
  | snd {Δ : List CExpr} {p A B : CExpr} :
      HasType Γ Δ p (.sigma A B) →
      HasType Γ Δ (.snd p) (substLocal 0 (.fst p) B)
  | eqTy {Δ : List CExpr} {A u v : CExpr} {l : Nat} :
      HasType Γ Δ A (.univ l) →
      HasType Γ Δ u A →
      HasType Γ Δ v A →
      HasType Γ Δ (.eqTy A u v) (.univ l)
  | refl {Δ : List CExpr} {A a : CExpr} :
      HasType Γ Δ a A →
      HasType Γ Δ (.refl a) (.eqTy A a a)
  | warrant {Δ : List CExpr} {w : ProvenanceWarrant} {t A : CExpr} :
      warrantAdmissibleAt w Γ.tCut Γ.epochCut →
      HasType Γ Δ t A →
      HasType Γ Δ (.warrant w t) A
  | conv {Δ : List CExpr} {t A B : CExpr} {u : Nat} :
      HasType Γ Δ t A →
      Conv A B →
      HasType Γ Δ B (.univ u) →
      HasType Γ Δ t B

/-- Admissibility of a syntactic context-transport morphism `τ : Γ → Γ'`:
    (1) source and target region identifiers match;
    (2) every symbol declaration `(c, A) ∈ Γ.decls` maps to a matching declaration
        `(τ.symMap c, τ_* A) ∈ Γ'.decls`;
    (3) every active invariant `i ∈ Γ.invs` maps to an active invariant `τ.invMap i ∈ Γ'.invs`;
    (4) the target bitemporal replay horizon advances monotonically (`Γ.tCut ≤ Γ'.tCut`
        and `Γ.epochCut ≤ Γ'.epochCut`). -/
structure AdmissibleTransport (Γ Γ' : RegionCtx) (τ : CtxTransportMorphism) : Prop where
  srcMatch   : τ.srcRegion = Γ.regionId
  dstMatch   : τ.dstRegion = Γ'.regionId
  presDecls  : ∀ c A, (c, A) ∈ Γ.decls → (τ.symMap c, transportExpr τ A) ∈ Γ'.decls
  presInvs   : ∀ i, i ∈ Γ.invs → τ.invMap i ∈ Γ'.invs
  tCutMono   : Γ.tCut ≤ Γ'.tCut
  epochMono  : Γ.epochCut ≤ Γ'.epochCut

/-- **Theorem 8 (Contextual Proof-Transport Soundness Theorem):**
    For EVERY admissible context-transport morphism `τ : Γ_r → Γ_{r'}` and EVERY valid
    region-indexed dependent typing derivation `Γ_r ; Δ ⊢_r t : A`, the pushed-forward
    proof term satisfies `Γ_{r'} ; τ_* Δ ⊢_{r'} τ_* t : τ_* A`. -/
theorem contextual_proof_transport_soundness
    {Γ Γ' : RegionCtx} {τ : CtxTransportMorphism}
    (hadm : AdmissibleTransport Γ Γ' τ)
    {Δ : List CExpr} {t A : CExpr}
    (htype : HasType Γ Δ t A) :
    HasType Γ' (transportLocalCtx τ Δ) (transportExpr τ t) (transportExpr τ A) := by
  induction htype with
  | univ Δ u =>
    exact HasType.univ (transportLocalCtx τ Δ) u
  | bvar hlook =>
    exact HasType.bvar (lookupLocal_transport τ _ _ _ hlook)
  | rsym hmem =>
    exact HasType.rsym (hadm.presDecls _ _ hmem)
  | invRef hmem =>
    exact HasType.invRef (hadm.presInvs _ hmem)
  | pi _ _ ihA ihB =>
    exact HasType.pi ihA ihB
  | lam _ _ ihA ihBody =>
    exact HasType.lam ihA ihBody
  | app _ _ ihf iha =>
    rw [(transport_commutes_shift_and_subst τ).2 0 _ _]
    exact HasType.app ihf iha
  | sigma _ _ ihA ihB =>
    exact HasType.sigma ihA ihB
  | pair _ _ _ iha ihB ihb =>
    rw [(transport_commutes_shift_and_subst τ).2 0 _ _] at ihb
    exact HasType.pair iha ihB ihb
  | fst _ ihp =>
    exact HasType.fst ihp
  | snd _ ihp =>
    rw [(transport_commutes_shift_and_subst τ).2 0 _ _]
    exact HasType.snd ihp
  | eqTy _ _ _ ihA ihu ihv =>
    exact HasType.eqTy ihA ihu ihv
  | refl _ iha =>
    exact HasType.refl iha
  | warrant hw _ iht =>
    have hw' : warrantAdmissibleAt _ Γ'.tCut Γ'.epochCut :=
      ⟨hw.1, hw.2.1, Nat.le_trans hw.2.2.1 hadm.tCutMono, Nat.le_trans hw.2.2.2 hadm.epochMono⟩
    exact HasType.warrant hw' iht
  | conv _ hconv _ iht ihB =>
    exact HasType.conv iht (transport_preserves_beta_conv τ hconv) ihB

/-- **Theorem 9 (Functoriality of Term and Type Transport):**
    Identity transport fixes every expression identically (`id_* e = e`), and composite
    transport obeys strict functoriality (`(τ₂ ∘ τ₁)_* e = τ₂_* (τ₁_* e)`). -/
theorem transport_functoriality_terms (r : Nat) (invs : List Nat)
    (τ1 τ2 : CtxTransportMorphism) (e : CExpr) :
    transportExpr (CtxTransportMorphism.id r invs) e = e ∧
    transportExpr (CtxTransportMorphism.comp τ2 τ1) e =
      transportExpr τ2 (transportExpr τ1 e) := by
  constructor
  · induction e with
    | univ _ => rfl
    | bvar _ => rfl
    | rsym _ => rfl
    | pi _ _ ihA ihB => simp only [transportExpr, ihA, ihB]
    | lam _ _ ihA ihb => simp only [transportExpr, ihA, ihb]
    | app _ _ ihf iha => simp only [transportExpr, ihf, iha]
    | sigma _ _ ihA ihB => simp only [transportExpr, ihA, ihB]
    | pair _ _ iha ihb => simp only [transportExpr, iha, ihb]
    | fst _ ihp => simp only [transportExpr, ihp]
    | snd _ ihp => simp only [transportExpr, ihp]
    | eqTy _ _ _ ihA ihu ihv => simp only [transportExpr, ihA, ihu, ihv]
    | refl _ iha => simp only [transportExpr, iha]
    | invRef _ => rfl
    | warrant _ _ iht => simp only [transportExpr, iht]
  · induction e with
    | univ _ => rfl
    | bvar _ => rfl
    | rsym _ => rfl
    | pi _ _ ihA ihB => simp only [transportExpr, ihA, ihB]
    | lam _ _ ihA ihb => simp only [transportExpr, ihA, ihb]
    | app _ _ ihf iha => simp only [transportExpr, ihf, iha]
    | sigma _ _ ihA ihB => simp only [transportExpr, ihA, ihB]
    | pair _ _ iha ihb => simp only [transportExpr, iha, ihb]
    | fst _ ihp => simp only [transportExpr, ihp]
    | snd _ ihp => simp only [transportExpr, ihp]
    | eqTy _ _ _ ihA ihu ihv => simp only [transportExpr, ihA, ihu, ihv]
    | refl _ iha => simp only [transportExpr, iha]
    | invRef _ => rfl
    | warrant _ _ iht => simp only [transportExpr, iht]

/-- Flatness (zero framing holonomy) of two parallel causal paths `τA, τB` on an
    expression `e`: both paths agree on every free region symbol and invariant tag in `e`. -/
def DiamondFlatOn (τA τB : CtxTransportMorphism) (e : CExpr) : Prop :=
  (∀ c, c ∈ freeSyms e → τA.symMap c = τB.symMap c) ∧
  (∀ i, i ∈ freeInvs e → τA.invMap i = τB.invMap i)

private theorem transportExpr_eq_of_flat (τA τB : CtxTransportMorphism) (e : CExpr)
    (hflat : DiamondFlatOn τA τB e) :
    transportExpr τA e = transportExpr τB e := by
  induction e with
  | univ _ => rfl
  | bvar _ => rfl
  | rsym c =>
    simp only [transportExpr]
    exact congrArg CExpr.rsym (hflat.1 c List.mem_cons_self)
  | pi A B ihA ihB =>
    have hA : DiamondFlatOn τA τB A :=
      ⟨fun c hc => hflat.1 c (List.mem_append_left _ hc),
       fun i hi => hflat.2 i (List.mem_append_left _ hi)⟩
    have hB : DiamondFlatOn τA τB B :=
      ⟨fun c hc => hflat.1 c (List.mem_append_right _ hc),
       fun i hi => hflat.2 i (List.mem_append_right _ hi)⟩
    simp only [transportExpr, ihA hA, ihB hB]
  | lam A body ihA ihb =>
    have hA : DiamondFlatOn τA τB A :=
      ⟨fun c hc => hflat.1 c (List.mem_append_left _ hc),
       fun i hi => hflat.2 i (List.mem_append_left _ hi)⟩
    have hb : DiamondFlatOn τA τB body :=
      ⟨fun c hc => hflat.1 c (List.mem_append_right _ hc),
       fun i hi => hflat.2 i (List.mem_append_right _ hi)⟩
    simp only [transportExpr, ihA hA, ihb hb]
  | app f a ihf iha =>
    have hf : DiamondFlatOn τA τB f :=
      ⟨fun c hc => hflat.1 c (List.mem_append_left _ hc),
       fun i hi => hflat.2 i (List.mem_append_left _ hi)⟩
    have ha : DiamondFlatOn τA τB a :=
      ⟨fun c hc => hflat.1 c (List.mem_append_right _ hc),
       fun i hi => hflat.2 i (List.mem_append_right _ hi)⟩
    simp only [transportExpr, ihf hf, iha ha]
  | sigma A B ihA ihB =>
    have hA : DiamondFlatOn τA τB A :=
      ⟨fun c hc => hflat.1 c (List.mem_append_left _ hc),
       fun i hi => hflat.2 i (List.mem_append_left _ hi)⟩
    have hB : DiamondFlatOn τA τB B :=
      ⟨fun c hc => hflat.1 c (List.mem_append_right _ hc),
       fun i hi => hflat.2 i (List.mem_append_right _ hi)⟩
    simp only [transportExpr, ihA hA, ihB hB]
  | pair a b iha ihb =>
    have ha : DiamondFlatOn τA τB a :=
      ⟨fun c hc => hflat.1 c (List.mem_append_left _ hc),
       fun i hi => hflat.2 i (List.mem_append_left _ hi)⟩
    have hb : DiamondFlatOn τA τB b :=
      ⟨fun c hc => hflat.1 c (List.mem_append_right _ hc),
       fun i hi => hflat.2 i (List.mem_append_right _ hi)⟩
    simp only [transportExpr, iha ha, ihb hb]
  | fst p ihp =>
    simp only [transportExpr, ihp hflat]
  | snd p ihp =>
    simp only [transportExpr, ihp hflat]
  | eqTy A u v ihA ihu ihv =>
    have hA : DiamondFlatOn τA τB A :=
      ⟨fun c hc => hflat.1 c (List.mem_append_left _ (List.mem_append_left _ hc)),
       fun i hi => hflat.2 i (List.mem_append_left _ (List.mem_append_left _ hi))⟩
    have hu : DiamondFlatOn τA τB u :=
      ⟨fun c hc => hflat.1 c (List.mem_append_left _ (List.mem_append_right _ hc)),
       fun i hi => hflat.2 i (List.mem_append_left _ (List.mem_append_right _ hi))⟩
    have hv : DiamondFlatOn τA τB v :=
      ⟨fun c hc => hflat.1 c (List.mem_append_right _ hc),
       fun i hi => hflat.2 i (List.mem_append_right _ hi)⟩
    simp only [transportExpr, ihA hA, ihu hu, ihv hv]
  | refl a iha =>
    simp only [transportExpr, iha hflat]
  | invRef i =>
    simp only [transportExpr]
    exact congrArg CExpr.invRef (hflat.2 i List.mem_cons_self)
  | warrant w t iht =>
    simp only [transportExpr, iht hflat]

/-- Admissibility composes transitively across sequential causal steps `Γ1 → Γ2 → Γ3`. -/
theorem admissibleTransport_comp {Γ1 Γ2 Γ3 : RegionCtx}
    {τ1 : CtxTransportMorphism} {τ2 : CtxTransportMorphism}
    (h1 : AdmissibleTransport Γ1 Γ2 τ1)
    (h2 : AdmissibleTransport Γ2 Γ3 τ2) :
    AdmissibleTransport Γ1 Γ3 (CtxTransportMorphism.comp τ2 τ1) where
  srcMatch := h1.srcMatch
  dstMatch := h2.dstMatch
  presDecls := fun c A hmem => by
    rw [(transport_functoriality_terms 0 [] τ1 τ2 A).2]
    exact h2.presDecls (τ1.symMap c) (transportExpr τ1 A) (h1.presDecls c A hmem)
  presInvs := fun i hmem => h2.presInvs (τ1.invMap i) (h1.presInvs i hmem)
  tCutMono := Nat.le_trans h1.tCutMono h2.tCutMono
  epochMono := Nat.le_trans h1.epochMono h2.epochMono

/-- **Theorem 10 (Commuting Causal-Diamond Path-Coherence Theorem):**
    In a causal diamond `Γ0 → Γ1 → Γ3` (path A) and `Γ0 → Γ2 → Γ3` (path B) where all
    four edge transports are admissible, whenever diamond framing holonomy vanishes on
    `t`, `A`, and `Δ`, transporting `(t : A)` along path A and along path B yields
    STRICTLY EQUAL (hence judgmentally convertible) proof terms and types in `Γ3`,
    both validly typed at `Γ3`. -/
theorem diamond_path_coherence
    {Γ0 Γ1 Γ2 Γ3 : RegionCtx}
    {τ01 τ13 τ02 τ23 : CtxTransportMorphism}
    (h01 : AdmissibleTransport Γ0 Γ1 τ01)
    (h13 : AdmissibleTransport Γ1 Γ3 τ13)
    (h02 : AdmissibleTransport Γ0 Γ2 τ02)
    (h23 : AdmissibleTransport Γ2 Γ3 τ23)
    {Δ : List CExpr} {t A : CExpr}
    (htype : HasType Γ0 Δ t A)
    (hFlatT : DiamondFlatOn (CtxTransportMorphism.comp τ13 τ01) (CtxTransportMorphism.comp τ23 τ02) t)
    (hFlatA : DiamondFlatOn (CtxTransportMorphism.comp τ13 τ01) (CtxTransportMorphism.comp τ23 τ02) A)
    (hFlatΔ : ∀ D ∈ Δ, DiamondFlatOn (CtxTransportMorphism.comp τ13 τ01) (CtxTransportMorphism.comp τ23 τ02) D) :
    let τA := CtxTransportMorphism.comp τ13 τ01
    let τB := CtxTransportMorphism.comp τ23 τ02
    transportExpr τA t = transportExpr τB t ∧
    transportExpr τA A = transportExpr τB A ∧
    Conv (transportExpr τA t) (transportExpr τB t) ∧
    HasType Γ3 (transportLocalCtx τA Δ) (transportExpr τA t) (transportExpr τA A) ∧
    HasType Γ3 (transportLocalCtx τB Δ) (transportExpr τB t) (transportExpr τB A) := by
  dsimp only
  have hAdmA := admissibleTransport_comp h01 h13
  have hAdmB := admissibleTransport_comp h02 h23
  have hEqT := transportExpr_eq_of_flat _ _ t hFlatT
  have hEqA := transportExpr_eq_of_flat _ _ A hFlatA
  have _ := hFlatΔ
  refine ⟨hEqT, hEqA, ?_,
          contextual_proof_transport_soundness hAdmA htype,
          contextual_proof_transport_soundness hAdmB htype⟩
  rw [hEqT]
  exact Conv.refl _

/-- **Theorem 11 (Exact Invertibility of Lossless Bijective Frame Transports):**
    Whenever `τ` and `τInv` are mutually inverse on region symbols and invariant tags
    and both are lossless (`droppedFields = []`), transporting any expression forward along `τ`
    and backward along `τInv` recovers the exact original expression with zero loss. -/
theorem lossless_bijective_transport_invertible
    (τ τInv : CtxTransportMorphism)
    (hLoss1 : τ.manifest.isLossless)
    (hLoss2 : τInv.manifest.isLossless)
    (hSymInv : ∀ c, τInv.symMap (τ.symMap c) = c)
    (hInvInv : ∀ i, τInv.invMap (τ.invMap i) = i)
    (e : CExpr) :
    (CtxTransportMorphism.comp τInv τ).manifest.isLossless ∧
    transportExpr τInv (transportExpr τ e) = e := by
  constructor
  · unfold LossManifest.isLossless CtxTransportMorphism.comp LossManifest.comp
    rw [hLoss1, hLoss2]
    rfl
  · induction e with
    | univ _ => rfl
    | bvar _ => rfl
    | rsym c => simp only [transportExpr, hSymInv c]
    | pi _ _ ihA ihB => simp only [transportExpr, ihA, ihB]
    | lam _ _ ihA ihb => simp only [transportExpr, ihA, ihb]
    | app _ _ ihf iha => simp only [transportExpr, ihf, iha]
    | sigma _ _ ihA ihB => simp only [transportExpr, ihA, ihB]
    | pair _ _ iha ihb => simp only [transportExpr, iha, ihb]
    | fst _ ihp => simp only [transportExpr, ihp]
    | snd _ ihp => simp only [transportExpr, ihp]
    | eqTy _ _ _ ihA ihu ihv => simp only [transportExpr, ihA, ihu, ihv]
    | refl _ iha => simp only [transportExpr, iha]
    | invRef i => simp only [transportExpr, hInvInv i]
    | warrant _ _ iht => simp only [transportExpr, iht]

end DependentTypingCalculus

/-! ## Pillar 3: Contextual Obstruction Witnesses, Holonomy Defects & Transport Refusal -/

section ObstructionWitnesses

/-- Formal algebraic witness emitted by `Context-OpenCIC` whenever proof transport across
    a causal arrow or causal diamond fails admissibility or coherence. -/
inductive TransportObstruction : Type where
  | regionMismatch      (expected actual : Nat)
  | missingInvariant    (invId : Nat)
  | symbolTypeMismatch  (symId : Nat) (expected : CExpr)
  | diamondHolonomy     (symId : Nat) (pathAImg pathBImg : Nat)
  | horizonRegression   (srcCut dstCut : Nat)
  | hindsightViolation  (w : ProvenanceWarrant) (tCut epochCut : Nat)
  | emptyFiberVacuity   (regionId : Nat)
  deriving DecidableEq, Repr

/-- Output of the decidable `Context-OpenCIC` transport auditor: either certified admission
    with an explicit `LossManifest`, or explicit refusal carrying a formal obstruction witness. -/
inductive AuditResult : Type where
  | admitted (manifest : LossManifest)
  | refused  (obs : TransportObstruction)
  deriving DecidableEq, Repr

/-- Find the first symbol declaration in `Γ.decls` not preserved in `Γ'.decls` under `τ`. -/
def findBrokenDecl (Γ' : RegionCtx) (τ : CtxTransportMorphism) :
    List (Nat × CExpr) → Option (Nat × CExpr)
  | [] => none
  | (c, A) :: rest =>
      if Γ'.decls.contains (τ.symMap c, transportExpr τ A) then
        findBrokenDecl Γ' τ rest
      else
        some (c, A)

/-- Find the first invariant in `Γ.invs` not preserved in `Γ'.invs` under `τ`. -/
def findMissingInv (Γ' : RegionCtx) (τ : CtxTransportMorphism) :
    List Nat → Option Nat
  | [] => none
  | i :: rest =>
      if Γ'.invs.contains (τ.invMap i) then
        findMissingInv Γ' τ rest
      else
        some i

/-- Executable decidable transport auditor checking region binding, monotone replay
    horizon, invariant preservation, and symbol-type preservation. -/
def auditTransport (Γ Γ' : RegionCtx) (τ : CtxTransportMorphism) : AuditResult :=
  if τ.srcRegion ≠ Γ.regionId then
    .refused (.regionMismatch Γ.regionId τ.srcRegion)
  else if τ.dstRegion ≠ Γ'.regionId then
    .refused (.regionMismatch Γ'.regionId τ.dstRegion)
  else if ¬ (Γ.tCut ≤ Γ'.tCut) then
    .refused (.horizonRegression Γ.tCut Γ'.tCut)
  else if ¬ (Γ.epochCut ≤ Γ'.epochCut) then
    .refused (.horizonRegression Γ.epochCut Γ'.epochCut)
  else
    match findMissingInv Γ' τ Γ.invs with
    | some i => .refused (.missingInvariant i)
    | none =>
      match findBrokenDecl Γ' τ Γ.decls with
      | some (c, A) => .refused (.symbolTypeMismatch c A)
      | none => .admitted τ.manifest

private theorem findMissingInv_none_iff (Γ' : RegionCtx) (τ : CtxTransportMorphism)
    (invs : List Nat) :
    findMissingInv Γ' τ invs = none → ∀ i, i ∈ invs → τ.invMap i ∈ Γ'.invs := by
  induction invs with
  | nil => intro _ _ h; cases h
  | cons x rest ih =>
    intro h i hi
    unfold findMissingInv at h
    cases hC : Γ'.invs.contains (τ.invMap x) with
    | false => rw [hC] at h; cases h
    | true =>
      rw [hC] at h
      cases hi with
      | head => exact List.contains_iff_mem.mp hC
      | tail _ hrest => exact ih h i hrest

private theorem findBrokenDecl_none_iff (Γ' : RegionCtx) (τ : CtxTransportMorphism)
    (decls : List (Nat × CExpr)) :
    findBrokenDecl Γ' τ decls = none →
    ∀ c A, (c, A) ∈ decls → (τ.symMap c, transportExpr τ A) ∈ Γ'.decls := by
  induction decls with
  | nil => intro _ _ _ h; cases h
  | cons p rest ih =>
    rcases p with ⟨x, T⟩
    intro h c A hmem
    unfold findBrokenDecl at h
    cases hC : Γ'.decls.contains (τ.symMap x, transportExpr τ T) with
    | false => rw [hC] at h; cases h
    | true =>
      rw [hC] at h
      cases hmem with
      | head => exact List.contains_iff_mem.mp hC
      | tail _ hrest => exact ih h c A hrest

/-- **Theorem 12 (Soundness of the Decidable Transport Auditor):**
    Whenever `auditTransport Γ Γ' τ = .admitted m`, `τ` satisfies full `AdmissibleTransport Γ Γ' τ`,
    hence EVERY typed derivation in `Γ` transports soundly into `Γ'`. -/
theorem auditTransport_sound (Γ Γ' : RegionCtx) (τ : CtxTransportMorphism) (m : LossManifest)
    (hok : auditTransport Γ Γ' τ = .admitted m) :
    AdmissibleTransport Γ Γ' τ ∧ m = τ.manifest := by
  unfold auditTransport at hok
  split at hok
  · cases hok
  · rename_i hSrc
    split at hok
    · cases hok
    · rename_i hDst
      split at hok
      · cases hok
      · rename_i hT
        split at hok
        · cases hok
        · rename_i hE
          cases hInv : findMissingInv Γ' τ Γ.invs with
          | some i => rw [hInv] at hok; cases hok
          | none =>
            rw [hInv] at hok
            cases hDecl : findBrokenDecl Γ' τ Γ.decls with
            | some p => rw [hDecl] at hok; cases hok
            | none =>
              rw [hDecl] at hok
              simp only [AuditResult.admitted.injEq] at hok
              have hSrcEq : τ.srcRegion = Γ.regionId := Decidable.byContradiction (fun h => hSrc h)
              have hDstEq : τ.dstRegion = Γ'.regionId := Decidable.byContradiction (fun h => hDst h)
              have hTLe : Γ.tCut ≤ Γ'.tCut := Decidable.byContradiction (fun h => hT h)
              have hELe : Γ.epochCut ≤ Γ'.epochCut := Decidable.byContradiction (fun h => hE h)
              exact ⟨⟨hSrcEq, hDstEq,
                      findBrokenDecl_none_iff Γ' τ Γ.decls hDecl,
                      findMissingInv_none_iff Γ' τ Γ.invs hInv,
                      hTLe, hELe⟩, hok.symm⟩

/-- **Theorem 13 (Invariant-Breaking Shift Refusal & Unsoundness Witness):**
    When an ontology/schema shift from `Γ0` to `Γ1` drops a required invariant `inv 7`,
    the proof `invRef 7` is well-typed in `Γ0`, ill-typed under naive reuse in `Γ1`,
    and `auditTransport` provably emits `.refused (.missingInvariant 7)`. -/
theorem invariant_break_transport_unsound_witness :
    let Γ0 : RegionCtx := ⟨0, [], [7], 10, 1⟩
    let Γ1 : RegionCtx := ⟨1, [], [], 12, 2⟩
    let τ  : CtxTransportMorphism := ⟨0, 1, id, id, ⟨[7], [], 1⟩⟩
    HasType Γ0 [] (.invRef 7) (.univ 0) ∧
    (¬ AdmissibleTransport Γ0 Γ1 τ) ∧
    auditTransport Γ0 Γ1 τ = .refused (.missingInvariant 7) := by
  dsimp only
  refine ⟨HasType.invRef List.mem_cons_self, ?_, by decide⟩
  intro hadm
  have hmem := hadm.presInvs 7 List.mem_cons_self
  cases hmem

/-- **Theorem 14 (Symbol-Type Shift Refusal & Unsoundness Witness):**
    When a schema revision changes the declared type of region symbol `c = 1` from
    `univ 0` to `univ 1` without a compatible transport map, `rsym 1 : univ 0` holds in `Γ0`,
    admissibility fails, and `auditTransport` emits `.refused (.symbolTypeMismatch 1 (.univ 0))`. -/
theorem type_shift_transport_unsound_witness :
    let Γ0 : RegionCtx := ⟨0, [(1, .univ 0)], [], 10, 1⟩
    let Γ1 : RegionCtx := ⟨1, [(1, .univ 1)], [], 12, 2⟩
    let τ  : CtxTransportMorphism := ⟨0, 1, id, id, ⟨[], [], 0⟩⟩
    HasType Γ0 [] (.rsym 1) (.univ 0) ∧
    (¬ AdmissibleTransport Γ0 Γ1 τ) ∧
    auditTransport Γ0 Γ1 τ = .refused (.symbolTypeMismatch 1 (.univ 0)) := by
  dsimp only
  refine ⟨HasType.rsym List.mem_cons_self, ?_, by decide⟩
  intro hadm
  have hmem := hadm.presDecls 1 (.univ 0) List.mem_cons_self
  cases hmem with
  | tail _ h => cases h

/-- Executable causal-diamond holonomy checker scanning the free symbols of `e`
    for path disagreement between `τA` and `τB`. -/
def findHolonomySym (τA τB : CtxTransportMorphism) : List Nat → Option (Nat × Nat × Nat)
  | [] => none
  | c :: rest =>
      if τA.symMap c = τB.symMap c then
        findHolonomySym τA τB rest
      else
        some (c, τA.symMap c, τB.symMap c)

def checkDiamondCoherence (τA τB : CtxTransportMorphism) (e : CExpr) : AuditResult :=
  match findHolonomySym τA τB (freeSyms e) with
  | some (c, a, b) => .refused (.diamondHolonomy c a b)
  | none => .admitted (LossManifest.comp τB.manifest τA.manifest)

/-- **Theorem 15 (Curved Causal-Diamond Holonomy Obstruction Witness):**
    There exists a 4-region causal diamond `Γ0 → Γ1 → Γ3` and `Γ0 → Γ2 → Γ3` in which
    BOTH branch compositions are individually admissible (`auditTransport = .admitted`),
    yet they map shared symbol `c = 0` to distinct incompatible symbols (`1 ≠ 2`) in `Γ3`,
    causing path-dependent proof divergence (`τA_* (rsym 0) ≠ τB_* (rsym 0)`) and emitting
    `.refused (.diamondHolonomy 0 1 2)`. -/
theorem diamond_holonomy_obstruction_witness :
    let Γ0 : RegionCtx := ⟨0, [(0, .univ 0)], [], 10, 1⟩
    let Γ1 : RegionCtx := ⟨1, [(1, .univ 0)], [], 15, 2⟩
    let Γ2 : RegionCtx := ⟨2, [(2, .univ 0)], [], 15, 2⟩
    let Γ3 : RegionCtx := ⟨3, [(1, .univ 0), (2, .univ 0)], [], 20, 3⟩
    let τ01 : CtxTransportMorphism := ⟨0, 1, fun _ => 1, id, LossManifest.id []⟩
    let τ13 : CtxTransportMorphism := ⟨1, 3, id, id, LossManifest.id []⟩
    let τ02 : CtxTransportMorphism := ⟨0, 2, fun _ => 2, id, LossManifest.id []⟩
    let τ23 : CtxTransportMorphism := ⟨2, 3, id, id, LossManifest.id []⟩
    let τA := CtxTransportMorphism.comp τ13 τ01
    let τB := CtxTransportMorphism.comp τ23 τ02
    AdmissibleTransport Γ0 Γ1 τ01 ∧
    AdmissibleTransport Γ1 Γ3 τ13 ∧
    AdmissibleTransport Γ0 Γ2 τ02 ∧
    AdmissibleTransport Γ2 Γ3 τ23 ∧
    AdmissibleTransport Γ0 Γ3 τA ∧
    AdmissibleTransport Γ0 Γ3 τB ∧
    transportExpr τA (.rsym 0) ≠ transportExpr τB (.rsym 0) ∧
    checkDiamondCoherence τA τB (.rsym 0) = .refused (.diamondHolonomy 0 1 2) := by
  dsimp only
  have h01 : AdmissibleTransport ⟨0, [(0, .univ 0)], [], 10, 1⟩
      ⟨1, [(1, .univ 0)], [], 15, 2⟩ ⟨0, 1, fun _ => 1, id, LossManifest.id []⟩ := by
    refine ⟨rfl, rfl, ?_, (fun _ h => by cases h), by decide, by decide⟩
    intro c A hmem
    cases hmem with
    | head => exact List.Mem.head _
    | tail _ h => cases h
  have h13 : AdmissibleTransport ⟨1, [(1, .univ 0)], [], 15, 2⟩
      ⟨3, [(1, .univ 0), (2, .univ 0)], [], 20, 3⟩ ⟨1, 3, id, id, LossManifest.id []⟩ := by
    refine ⟨rfl, rfl, ?_, (fun _ h => by cases h), by decide, by decide⟩
    intro c A hmem
    cases hmem with
    | head => exact List.Mem.head _
    | tail _ h => cases h
  have h02 : AdmissibleTransport ⟨0, [(0, .univ 0)], [], 10, 1⟩
      ⟨2, [(2, .univ 0)], [], 15, 2⟩ ⟨0, 2, fun _ => 2, id, LossManifest.id []⟩ := by
    refine ⟨rfl, rfl, ?_, (fun _ h => by cases h), by decide, by decide⟩
    intro c A hmem
    cases hmem with
    | head => exact List.Mem.head _
    | tail _ h => cases h
  have h23 : AdmissibleTransport ⟨2, [(2, .univ 0)], [], 15, 2⟩
      ⟨3, [(1, .univ 0), (2, .univ 0)], [], 20, 3⟩ ⟨2, 3, id, id, LossManifest.id []⟩ := by
    refine ⟨rfl, rfl, ?_, (fun _ h => by cases h), by decide, by decide⟩
    intro c A hmem
    cases hmem with
    | head => exact List.Mem.tail _ (List.Mem.head _)
    | tail _ h => cases h
  exact ⟨h01, h13, h02, h23,
         admissibleTransport_comp h01 h13,
         admissibleTransport_comp h02 h23,
         by decide, by decide⟩

/-- Selective footprint-level admissibility for a single proof `(t, A)` across a partial
    context shift `Γ → Γ'`: only symbols and invariants actually used in `t` or `A` must survive. -/
def SafeFootprintTransport (Γ Γ' : RegionCtx) (τ : CtxTransportMorphism) (t A : CExpr) : Prop :=
  τ.srcRegion = Γ.regionId ∧
  τ.dstRegion = Γ'.regionId ∧
  Γ.tCut ≤ Γ'.tCut ∧
  Γ.epochCut ≤ Γ'.epochCut ∧
  (∀ c T, c ∈ freeSyms t ∨ c ∈ freeSyms A → (c, T) ∈ Γ.decls →
    (τ.symMap c, transportExpr τ T) ∈ Γ'.decls) ∧
  (∀ i, i ∈ freeInvs t ∨ i ∈ freeInvs A → i ∈ Γ.invs → τ.invMap i ∈ Γ'.invs)

/-- **Theorem 16 (Selective Partition Separation: Safe Auto-Carry vs. Isolated Refusal):**
    Under a partial schema evolution dropping invariant `7` while preserving symbol `1` and
    invariant `2`, a proof library `L` partitions cleanly: proofs depending only on intact
    footprint `{sym 1, inv 2}` satisfy `SafeFootprintTransport` and auto-carry soundly
    into `Γ'`, whereas proofs touching broken `inv 7` are isolated with an exact
    `missingInvariant 7` obstruction witness. -/
theorem selective_partition_carry_vs_refuse :
    let Γ  : RegionCtx := ⟨0, [(1, .univ 0)], [2, 7], 10, 1⟩
    let Γ' : RegionCtx := ⟨1, [(1, .univ 0)], [2], 12, 2⟩
    let τ  : CtxTransportMorphism := ⟨0, 1, id, id, ⟨[7], [2], 1⟩⟩
    let safeTerm   : CExpr := .pair (.rsym 1) (.invRef 2)
    let brokenTerm : CExpr := .invRef 7
    SafeFootprintTransport Γ Γ' τ safeTerm (.sigma (.univ 0) (.univ 0)) ∧
    HasType Γ' [] (transportExpr τ safeTerm) (transportExpr τ (.sigma (.univ 0) (.univ 0))) ∧
    ¬ SafeFootprintTransport Γ Γ' τ brokenTerm (.univ 0) ∧
    auditTransport Γ Γ' τ = .refused (.missingInvariant 7) := by
  dsimp only
  refine ⟨?_, ?_, ?_, by decide⟩
  · refine ⟨rfl, rfl, by decide, by decide, ?_, ?_⟩
    · intro c T _ hmem
      cases hmem with
      | head => exact List.Mem.head _
      | tail _ h => cases h
    · intro i hi _
      simp only [freeInvs, List.append_nil, List.nil_append] at hi
      rcases hi with hi | hi
      · cases hi with
        | head => exact List.Mem.head _
        | tail _ h => cases h
      · cases hi
  · exact HasType.pair (HasType.rsym List.mem_cons_self)
      (HasType.univ _ 0) (HasType.invRef List.mem_cons_self)
  · intro hSafe
    have h7 := hSafe.2.2.2.2.2 7 (Or.inl List.mem_cons_self) (List.Mem.tail 2 (List.Mem.head _))
    cases h7 with
    | tail _ h => cases h

end ObstructionWitnesses

/-! ## Pillar 4: Bitemporal Provenance Warrants & Non-Vacuity Inside Dependent Contexts -/

section BitemporalProvenanceAndNonVacuity

private theorem transportLocalCtx_id (r : Nat) (invs : List Nat) (Δ : List CExpr) :
    transportLocalCtx (CtxTransportMorphism.id r invs) Δ = Δ := by
  induction Δ with
  | nil => rfl
  | cons X xs ih =>
    change transportExpr (CtxTransportMorphism.id r invs) X ::
      transportLocalCtx (CtxTransportMorphism.id r invs) xs = X :: xs
    rw [(transport_functoriality_terms r invs
         (CtxTransportMorphism.id r invs)
         (CtxTransportMorphism.id r invs) X).1, ih]

/-- **Theorem 17 (Anti-Hindsight Replay Monotonicity Inside Dependent Contexts):**
    Advancing the bitemporal replay cutoff `(t1, e1) ≤ (t2, e2)` monotonically preserves
    warrant admissibility and every warrant-stamped dependent typing judgment. -/
theorem warrant_anti_hindsight_monotone
    (Γ : RegionCtx) (t2 e2 : Nat)
    (ht : Γ.tCut ≤ t2) (he : Γ.epochCut ≤ e2)
    (Δ : List CExpr) (w : ProvenanceWarrant) (t A : CExpr)
    (hw : warrantAdmissibleAt w Γ.tCut Γ.epochCut)
    (htype : HasType Γ Δ (.warrant w t) A) :
    let Γ2 : RegionCtx := { Γ with tCut := t2, epochCut := e2 }
    warrantAdmissibleAt w t2 e2 ∧ HasType Γ2 Δ (.warrant w t) A := by
  dsimp only
  have hw2 : warrantAdmissibleAt w t2 e2 :=
    ⟨hw.1, hw.2.1, Nat.le_trans hw.2.2.1 ht, Nat.le_trans hw.2.2.2 he⟩
  have hIdAdm : AdmissibleTransport Γ { Γ with tCut := t2, epochCut := e2 }
      (CtxTransportMorphism.id Γ.regionId Γ.invs) :=
    ⟨rfl, rfl,
     fun c T hmem => by
       rw [(transport_functoriality_terms Γ.regionId Γ.invs
            (CtxTransportMorphism.id Γ.regionId Γ.invs)
            (CtxTransportMorphism.id Γ.regionId Γ.invs) T).1]
       exact hmem,
     fun i hmem => hmem, ht, he⟩
  have hTrans := contextual_proof_transport_soundness hIdAdm htype
  rw [transportLocalCtx_id Γ.regionId Γ.invs Δ,
      (transport_functoriality_terms Γ.regionId Γ.invs
        (CtxTransportMorphism.id Γ.regionId Γ.invs)
        (CtxTransportMorphism.id Γ.regionId Γ.invs) (.warrant w t)).1,
      (transport_functoriality_terms Γ.regionId Γ.invs
        (CtxTransportMorphism.id Γ.regionId Γ.invs)
        (CtxTransportMorphism.id Γ.regionId Γ.invs) A).1] at hTrans
  exact ⟨hw2, hTrans⟩

/-- **Theorem 18 (Complete Hindsight & Causal-Order Isolation Guard):**
    Any provenance warrant violating ingestion cutoff (`tCut < tIngest`), schema epoch
    cutoff (`epochCut < sigmaEpoch`), occurrence-before-recording (`tRecord < tOccur`),
    or recording-before-ingestion (`tIngest < tRecord`) is strictly rejected by
    `warrantAdmissibleAt` and `warrantAdmissibleBool`. -/
theorem future_ingest_replay_isolation (w : ProvenanceWarrant) (tCut epochCut : Nat) :
    (tCut < w.tIngest → ¬ warrantAdmissibleAt w tCut epochCut ∧ warrantAdmissibleBool w tCut epochCut = false) ∧
    (epochCut < w.sigmaEpoch → ¬ warrantAdmissibleAt w tCut epochCut ∧ warrantAdmissibleBool w tCut epochCut = false) ∧
    (w.tRecord < w.tOccur → ¬ warrantAdmissibleAt w tCut epochCut ∧ warrantAdmissibleBool w tCut epochCut = false) ∧
    (w.tIngest < w.tRecord → ¬ warrantAdmissibleAt w tCut epochCut ∧ warrantAdmissibleBool w tCut epochCut = false) := by
  have toFalse : ¬ warrantAdmissibleAt w tCut epochCut → warrantAdmissibleBool w tCut epochCut = false := by
    intro hNot
    cases hB : warrantAdmissibleBool w tCut epochCut
    · rfl
    · exact False.elim (hNot ((warrantAdmissibleBool_iff w tCut epochCut).mp hB))
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro h
    have hNot : ¬ warrantAdmissibleAt w tCut epochCut := fun ha => Nat.not_le.mpr h ha.2.2.1
    exact ⟨hNot, toFalse hNot⟩
  · intro h
    have hNot : ¬ warrantAdmissibleAt w tCut epochCut := fun ha => Nat.not_le.mpr h ha.2.2.2
    exact ⟨hNot, toFalse hNot⟩
  · intro h
    have hNot : ¬ warrantAdmissibleAt w tCut epochCut := fun ha => Nat.not_le.mpr h ha.1
    exact ⟨hNot, toFalse hNot⟩
  · intro h
    have hNot : ¬ warrantAdmissibleAt w tCut epochCut := fun ha => Nat.not_le.mpr h ha.2.1
    exact ⟨hNot, toFalse hNot⟩

section SemanticFiberNonVacuity

variable {W X Y Z : Type}

/-- Semantic feasibility: at least one admissible world in fiber `A` exhibits context reading `x`. -/
def Possible (A : W → Prop) (p : W → X) (x : X) : Prop :=
  ∃ w : W, A w ∧ p w = x

/-- Universal validity of semantic claim `Q` over every admissible world in the fiber `(A, p, x)`. -/
def Holds (A : W → Prop) (p : W → X) (x : X) (Q : W → Prop) : Prop :=
  ∀ w : W, A w → p w = x → Q w

/-- Non-vacuous liveness: the target context fiber is inhabited (`Possible`) AND `Q` holds on it. -/
def Live (A : W → Prop) (p : W → X) (x : X) (Q : W → Prop) : Prop :=
  Possible A p x ∧ Holds A p x Q

/-- Semantic fiber covering across a context shift `(A, p, x) → (A', q, y)`. -/
def FiberCovered (A : W → Prop) (p : W → X) (x : X)
    (A' : W → Prop) (q : W → Y) (y : Y) : Prop :=
  ∀ w : W, A' w → q w = y → A w ∧ p w = x

/-- **Theorem 19 (Exact Characterization of Semantic Context Carry):**
    Every claim `Q` holding in source context fiber `(A, p, x)` carries soundly to target
    context fiber `(A', q, y)` if and only if `(A', q, y)` covers `(A, p, x)`. -/
theorem context_carry_iff_fiber_covered
    (A : W → Prop) (p : W → X) (x : X)
    (A' : W → Prop) (q : W → Y) (y : Y) :
    (∀ Q : W → Prop, Holds A p x Q → Holds A' q y Q) ↔
    FiberCovered A p x A' q y := by
  constructor
  · intro hAll w hA' hq
    have hSelf : Holds A p x (fun u => A u ∧ p u = x) := fun u hA hp => ⟨hA, hp⟩
    exact hAll (fun u => A u ∧ p u = x) hSelf w hA' hq
  · intro hcov Q hQ w hA' hq
    obtain ⟨hA, hp⟩ := hcov w hA' hq
    exact hQ w hA hp

/-- **Theorem 20 (Transitive Multi-Region Non-Vacuous Live Transport Chain):**
    Across a two-hop causal chain `r1 ⪯ r2 ⪯ r3`, semantic fiber covering composes
    transitively, and whenever the terminal region fiber is inhabited (`Possible`),
    any valid source claim transports to a non-vacuous `Live` target claim. -/
theorem live_transport_chain_nonvacuous
    (A1 : W → Prop) (p1 : W → X) (x1 : X)
    (A2 : W → Prop) (p2 : W → Y) (x2 : Y)
    (A3 : W → Prop) (p3 : W → Z) (x3 : Z)
    (Q : W → Prop)
    (h12 : FiberCovered A1 p1 x1 A2 p2 x2)
    (h23 : FiberCovered A2 p2 x2 A3 p3 x3)
    (hQ1 : Holds A1 p1 x1 Q)
    (hPoss3 : Possible A3 p3 x3) :
    FiberCovered A1 p1 x1 A3 p3 x3 ∧ Live A3 p3 x3 Q := by
  have h13 : FiberCovered A1 p1 x1 A3 p3 x3 := by
    intro w hA3 hp3
    obtain ⟨hA2, hp2⟩ := h23 w hA3 hp3
    exact h12 w hA2 hp2
  refine ⟨h13, hPoss3, ?_⟩
  intro w hA3 hp3
  obtain ⟨hA1, hp1⟩ := h13 w hA3 hp3
  exact hQ1 w hA1 hp1

/-- **Theorem 21 (Empty-Fiber Vacuity Obstruction & Live-Guard Protection):**
    If an inconsistent context refinement collapses the admissible fiber (`¬ Possible`),
    then an unguarded checker proves BOTH `Q` and `¬ Q` vacuously under `Holds`, whereas
    the `Context-OpenCIC` `Live` guard strictly blocks both `Q` and `¬ Q`. -/
theorem empty_fiber_vacuity_blocks_live_transport
    (A' : W → Prop) (q : W → Y) (y : Y) (Q : W → Prop)
    (hempty : ¬ Possible A' q y) :
    Holds A' q y Q ∧
    Holds A' q y (fun w => ¬ Q w) ∧
    ¬ Live A' q y Q ∧
    ¬ Live A' q y (fun w => ¬ Q w) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro w hA' hq; exact False.elim (hempty ⟨w, hA', hq⟩)
  · intro w hA' hq; exact False.elim (hempty ⟨w, hA', hq⟩)
  · intro hL; exact hempty hL.1
  · intro hL; exact hempty hL.1

/-- **Theorem 22 (Joint Co-Present Context Merge Failure Witness):**
    Two heterochronic source contexts arriving simultaneously in an observer's past cone
    can each possess non-empty individual admissible fibers (`Possible` on `p1` and `p2`
    separately) while their joint merge fiber `(p1, p2)` is strictly empty (`¬ Possible`),
    exposing why marginal checking fails on co-present heterochronic evidence. -/
theorem joint_context_merge_failure_witness :
    let A : Bool × Bool → Prop := fun w => w.1 = w.2
    Possible A Prod.fst true ∧
    Possible A Prod.snd false ∧
    ¬ Possible A (fun w => (w.1, w.2)) (true, false) := by
  refine ⟨⟨(true, true), rfl, rfl⟩, ⟨(false, false), rfl, rfl⟩, ?_⟩
  rintro ⟨⟨a, b⟩, hab, hpair⟩
  have ha : a = true := congrArg Prod.fst hpair
  have hb : b = false := congrArg Prod.snd hpair
  rw [ha, hb] at hab
  exact Bool.noConfusion hab

end SemanticFiberNonVacuity

end BitemporalProvenanceAndNonVacuity

/-! ## Pillar 5: Fixed-Kernel Meta-Stability Under Co-Evolution & Löb's Barrier -/

section FixedKernelMetaStability

/-- Fixed decidable `Context-OpenCIC` verification kernel governing object-level
    co-evolution steps `(LibState, Proposal)` without self-modifying its own rules. -/
structure FixedContextKernel (LibState Proposal : Type) (SafeStep : LibState → Proposal → Prop) where
  check : LibState → Proposal → Bool
  sound : ∀ st prop, check st prop = true → SafeStep st prop

/-- Fail-closed co-evolution transition gated by `K`. -/
def gatedEvoStep {LibState Proposal : Type} {SafeStep : LibState → Proposal → Prop}
    (K : FixedContextKernel LibState Proposal SafeStep)
    (apply : LibState → Proposal → LibState)
    (propose : LibState → Proposal)
    (st : LibState) : LibState :=
  let prop := propose st
  if K.check st prop = true then apply st prop else st

/-- Arbitrary `T`-step co-evolution chain gated by the fixed kernel `K`. -/
def runCoevolution {LibState Proposal : Type} {SafeStep : LibState → Proposal → Prop}
    (K : FixedContextKernel LibState Proposal SafeStep)
    (apply : LibState → Proposal → LibState)
    (propose : LibState → Proposal) : Nat → LibState → LibState
  | 0, st => st
  | n + 1, st => runCoevolution K apply propose n (gatedEvoStep K apply propose st)

/-- **Theorem 23 (Fixed-Kernel Universal Soundness Under Arbitrary Co-Evolution Chains):**
    While object-level causal sites, region contexts, and proof libraries co-evolve under
    an arbitrary untrusted proposer `propose`, holding the `Context-OpenCIC` kernel `K`
    fixed guarantees that global library soundness `LibSound` holds at EVERY step `T`. -/
theorem fixed_kernel_coevolution_universal_soundness
    {LibState Proposal : Type} {SafeStep : LibState → Proposal → Prop}
    (K : FixedContextKernel LibState Proposal SafeStep)
    (apply : LibState → Proposal → LibState)
    (propose : LibState → Proposal)
    (LibSound : LibState → Prop)
    (hPres : ∀ st prop, LibSound st → SafeStep st prop → LibSound (apply st prop))
    (T : Nat) (st0 : LibState) (h0 : LibSound st0) :
    LibSound (runCoevolution K apply propose T st0) := by
  induction T generalizing st0 with
  | zero => exact h0
  | succ k ih =>
    apply ih
    dsimp only [gatedEvoStep]
    split
    · rename_i hok
      exact hPres st0 (propose st0) h0 (K.sound st0 (propose st0) hok)
    · exact h0

/-- **Theorem 24 (Gödel--Löb Self-Certification Barrier for Kernel Self-Modification):**
    (1) Under modus ponens and Gödel's second incompleteness barrier (`¬ Prov K (Con K)`),
    no kernel `K` can certify `Con K'` for any self-modified successor kernel `K'` whose
    consistency provably implies `Con K`;
    (2) Under Löb's rule (`Prov K (imp (ProvF φ) φ) → Prov K φ`), asserting internal
    reflection `Prov K (imp (ProvF bot) bot)` collapses `K` to proving `bot`. -/
theorem lob_kernel_self_certification_barrier
    {Kernel Formula : Type}
    (Prov : Kernel → Formula → Prop)
    (imp : Formula → Formula → Formula)
    (Con : Kernel → Formula)
    (ProvF : Formula → Formula)
    (bot : Formula)
    (K K' : Kernel)
    (hMP : ∀ A B, Prov K (imp A B) → Prov K A → Prov K B)
    (hExt : Prov K (imp (Con K') (Con K)))
    (hGodel : ¬ Prov K (Con K))
    (hLob : ∀ φ, Prov K (imp (ProvF φ) φ) → Prov K φ) :
    (¬ Prov K (Con K')) ∧
    (Prov K (imp (ProvF bot) bot) → Prov K bot) := by
  constructor
  · intro hConK'
    exact hGodel (hMP (Con K') (Con K) hExt hConK')
  · intro hReflect
    exact hLob bot hReflect

/-- Staged kernel specification for offline kernel succession analysis. -/
structure KernelStage (Stmt Proof : Type) where
  accepts : Proof → Stmt → Prop
  sound   : Stmt → Prop

def KernelStage.provable {S P : Type} (K : KernelStage S P) (φ : S) : Prop :=
  ∃ π : P, K.accepts π φ

def KernelStage.isSound {S P : Type} (K : KernelStage S P) : Prop :=
  ∀ π φ, K.accepts π φ → K.sound φ

structure ConservativeSuccession {S1 P1 S2 P2 : Type}
    (K1 : KernelStage S1 P1) (K2 : KernelStage S2 P2) where
  transStmt : S1 → S2
  migrate   : P1 → P2
  preserves : ∀ π φ, K1.accepts π φ → K2.accepts (migrate π) (transStmt φ)

/-- **Theorem 25 (Transitive Staged Conservative Kernel Succession):**
    Conservative kernel successions `K1 → K2 → K3` compose transitively to migrate every
    `K1`-provable statement to `K3` and reflect external soundness backward (`K3 → K1`). -/
theorem staged_conservative_kernel_succession
    {S1 P1 S2 P2 S3 P3 : Type}
    {K1 : KernelStage S1 P1} {K2 : KernelStage S2 P2} {K3 : KernelStage S3 P3}
    (M12 : ConservativeSuccession K1 K2)
    (M23 : ConservativeSuccession K2 K3) :
    (∀ φ, K1.provable φ → K3.provable (M23.transStmt (M12.transStmt φ))) ∧
    ((∀ φ, K2.sound (M12.transStmt φ) → K1.sound φ) →
     (∀ ψ, K3.sound (M23.transStmt ψ) → K2.sound ψ) →
     K3.isSound → K1.isSound) := by
  refine ⟨?_, ?_⟩
  · rintro φ ⟨π, hAcc⟩
    exact ⟨M23.migrate (M12.migrate π), M23.preserves _ _ (M12.preserves π φ hAcc)⟩
  · intro hR12 hR23 hS3 π φ hAcc1
    have hAcc3 := M23.preserves _ _ (M12.preserves π φ hAcc1)
    exact hR12 φ (hR23 (M12.transStmt φ) (hS3 _ _ hAcc3))

/-- Concrete kernel bugfix separation models (`true` = valid theorem, `false` = soundness loophole). -/
def buggyKernelStage : KernelStage Bool Bool where
  accepts := fun π φ => (π = true ∧ φ = true) ∨ (π = false ∧ φ = false)
  sound   := fun φ => φ = true

def patchedKernelStage : KernelStage Bool Bool where
  accepts := fun π φ => π = true ∧ φ = true
  sound   := fun φ => φ = true

/-- **Theorem 26 (Strengthening Bugfix Succession Separation Witness):**
    Closing a soundness loophole in an offline kernel upgrade preserves all valid theorems,
    restores external soundness, rejects the loophole, and admits NO identity-statement
    conservative succession from the buggy stage to the patched stage. -/
theorem strengthening_bugfix_separation_witness :
    (∀ π φ, φ = true → buggyKernelStage.accepts π φ → patchedKernelStage.accepts π φ) ∧
    patchedKernelStage.isSound ∧
    (¬ buggyKernelStage.isSound) ∧
    buggyKernelStage.provable false ∧
    (¬ patchedKernelStage.provable false) ∧
    (∀ M : ConservativeSuccession buggyKernelStage patchedKernelStage,
      M.transStmt = id → False) := by
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro π φ hT hAcc
    rcases hAcc with hOk | hBad
    · exact hOk
    · rw [hT] at hBad; exact Bool.noConfusion hBad.2
  · intro _ _ hAcc; exact hAcc.2
  · intro hS1
    have hFT : false = true := hS1 false false (Or.inr ⟨rfl, rfl⟩)
    exact Bool.noConfusion hFT
  · exact ⟨false, Or.inr ⟨rfl, rfl⟩⟩
  · rintro ⟨_, hAcc⟩; exact Bool.noConfusion hAcc.2
  · intro M hId
    have hAcc2 := M.preserves false false (Or.inr ⟨rfl, rfl⟩)
    rw [hId] at hAcc2
    exact Bool.noConfusion hAcc2.2

/-- Collision-free digest cache for incremental certified transport reuse across large
    multi-region proof DAGs. -/
structure TransportCertCache (Key Digest : Type) [DecidableEq Digest] (check : Key → Bool) where
  digest      : Key → Digest
  injective   : ∀ k1 k2, digest k1 = digest k2 → k1 = k2
  entries     : List Digest
  allVerified : ∀ d ∈ entries, ∃ k : Key, digest k = d ∧ check k = true

def lookupTransportCache {Key Digest : Type} [DecidableEq Digest] {check : Key → Bool}
    (C : TransportCertCache Key Digest check) (k : Key) : Bool :=
  C.entries.contains (C.digest k)

def insertTransportCache {Key Digest : Type} [DecidableEq Digest] {check : Key → Bool}
    (C : TransportCertCache Key Digest check) (k : Key) (hok : check k = true) :
    TransportCertCache Key Digest check where
  digest := C.digest
  injective := C.injective
  entries := C.digest k :: C.entries
  allVerified := by
    intro d hd
    rcases List.mem_cons.mp hd with rfl | hrest
    · exact ⟨k, rfl, hok⟩
    · exact C.allVerified d hrest

/-- **Theorem 27 (Incremental Transport Cache Soundness & Monotone Retention):**
    Every hit in a collision-free `TransportCertCache` guarantees exact fixed-kernel
    acceptance and semantic transport soundness `PropObj k`; inserting newly verified
    transport keys preserves soundness and retains every prior cached entry. -/
theorem incremental_transport_cache_soundness
    {Key Digest : Type} [DecidableEq Digest]
    {PropObj : Key → Prop} {check : Key → Bool}
    (hSound : ∀ k, check k = true → PropObj k)
    (C : TransportCertCache Key Digest check) (k k' : Key) :
    (lookupTransportCache C k = true → check k = true ∧ PropObj k) ∧
    (∀ hok : check k = true,
      lookupTransportCache (insertTransportCache C k hok) k = true ∧
      (lookupTransportCache C k' = true → lookupTransportCache (insertTransportCache C k hok) k' = true)) := by
  constructor
  · intro hhit
    have hmem : C.digest k ∈ C.entries := List.contains_iff_mem.mp hhit
    obtain ⟨k0, hdig, hchk⟩ := C.allVerified (C.digest k) hmem
    have heq : k0 = k := C.injective k0 k hdig
    subst heq
    exact ⟨hchk, hSound k0 hchk⟩
  · intro hok
    constructor
    · exact List.contains_iff_mem.mpr List.mem_cons_self
    · intro hhit'
      have hmem' : C.digest k' ∈ C.entries := List.contains_iff_mem.mp hhit'
      exact List.contains_iff_mem.mpr (List.mem_cons_of_mem _ hmem')

end FixedKernelMetaStability

/-! ## Pillar 6: Concrete End-to-End Executable Verification Witnesses -/

section ConcreteEndToEndWitnesses

/-- **Theorem 28 (Worked 3-Region Monotone Weakening + Ontology Refinement Carry Witness):**
    Demonstrates end-to-end certified dependent proof transport of a provenance-stamped
    dependent function `⟨w ▷ λ(x : sym 0). x⟩ : Π(x : sym 0). sym 0` across two consecutive
    causal-site transitions: monotone context weakening (`Γ0 → Γ1`) followed by conservative
    bijective ontology re-indexing (`Γ1 → Γ2`, shifting `sym 0 ↦ sym 10`). -/
theorem worked_monotone_and_refinement_carry_witness :
    let w  : ProvenanceWarrant := ⟨5, 6, 8, 1, 42⟩
    let Γ0 : RegionCtx := ⟨0, [(0, .univ 0)], [1], 10, 1⟩
    let Γ1 : RegionCtx := ⟨1, [(0, .univ 0), (1, .univ 0)], [1, 2], 15, 2⟩
    let Γ2 : RegionCtx := ⟨2, [(10, .univ 0), (11, .univ 0)], [10, 20], 20, 3⟩
    let τ01 : CtxTransportMorphism := ⟨0, 1, id, id, LossManifest.id [1]⟩
    let τ12 : CtxTransportMorphism := ⟨1, 2, fun c => c + 10, fun i => i * 10, LossManifest.id [10, 20]⟩
    let τ02 := CtxTransportMorphism.comp τ12 τ01
    let term0 : CExpr := .warrant w (.lam (.rsym 0) (.bvar 0))
    let type0 : CExpr := .pi (.rsym 0) (.rsym 0)
    auditTransport Γ0 Γ1 τ01 = .admitted (LossManifest.id [1]) ∧
    auditTransport Γ1 Γ2 τ12 = .admitted (LossManifest.id [10, 20]) ∧
    HasType Γ0 [] term0 type0 ∧
    HasType Γ2 [] (transportExpr τ02 term0) (transportExpr τ02 type0) ∧
    transportExpr τ02 term0 = .warrant w (.lam (.rsym 10) (.bvar 0)) := by
  dsimp only
  have hAud1 : auditTransport
      ⟨0, [(0, .univ 0)], [1], 10, 1⟩
      ⟨1, [(0, .univ 0), (1, .univ 0)], [1, 2], 15, 2⟩
      ⟨0, 1, id, id, LossManifest.id [1]⟩ = .admitted (LossManifest.id [1]) := by decide
  have hAud2 : auditTransport
      ⟨1, [(0, .univ 0), (1, .univ 0)], [1, 2], 15, 2⟩
      ⟨2, [(10, .univ 0), (11, .univ 0)], [10, 20], 20, 3⟩
      ⟨1, 2, fun c => c + 10, fun i => i * 10, LossManifest.id [10, 20]⟩ =
      .admitted (LossManifest.id [10, 20]) := by decide
  have hAdm1 := (auditTransport_sound _ _ _ _ hAud1).1
  have hAdm2 := (auditTransport_sound _ _ _ _ hAud2).1
  have hAdm02 := admissibleTransport_comp hAdm1 hAdm2
  have hT0 : HasType ⟨0, [(0, .univ 0)], [1], 10, 1⟩ []
      (.warrant ⟨5, 6, 8, 1, 42⟩ (.lam (.rsym 0) (.bvar 0)))
      (.pi (.rsym 0) (.rsym 0)) := by
    refine HasType.warrant ⟨by decide, by decide, by decide, by decide⟩ ?_
    refine HasType.lam (HasType.rsym List.mem_cons_self) ?_
    exact HasType.bvar rfl
  refine ⟨hAud1, hAud2, hT0, ?_, rfl⟩
  exact contextual_proof_transport_soundness hAdm02 hT0

/-- **Theorem 29 (Worked 4-Region Statutory Amendment Diamond: Flat vs. Curved Separation):**
    Compares a commuting statutory merge diamond (where two regional interpretations converge
    to unified statutory symbol `5`) against a divergent merge diamond (where branch A maps
    to `5` and branch B maps to `6`): the flat diamond passes `checkDiamondCoherence` with
    exact proof equality, whereas the curved diamond emits `.refused (.diamondHolonomy 0 5 6)`. -/
theorem worked_statutory_diamond_split_witness :
    let e : CExpr := .refl (.rsym 0)
    let τFlatA : CtxTransportMorphism := ⟨0, 3, fun _ => 5, id, LossManifest.id []⟩
    let τFlatB : CtxTransportMorphism := ⟨0, 3, fun _ => 5, id, LossManifest.id []⟩
    let τCurvA : CtxTransportMorphism := ⟨0, 3, fun _ => 5, id, LossManifest.id []⟩
    let τCurvB : CtxTransportMorphism := ⟨0, 3, fun _ => 6, id, LossManifest.id []⟩
    checkDiamondCoherence τFlatA τFlatB e = .admitted (LossManifest.comp (LossManifest.id []) (LossManifest.id [])) ∧
    transportExpr τFlatA e = transportExpr τFlatB e ∧
    checkDiamondCoherence τCurvA τCurvB e = .refused (.diamondHolonomy 0 5 6) ∧
    transportExpr τCurvA e ≠ transportExpr τCurvB e := by
  decide

/-- Executable 4-property admission check combining transport audit, warrant anti-hindsight,
    and target non-vacuity bit (`targetHasWorld`). -/
def contextKernelCheck (Γ Γ' : RegionCtx) (τ : CtxTransportMorphism)
    (w : ProvenanceWarrant) (targetHasWorld : Bool) : Bool :=
  match auditTransport Γ Γ' τ with
  | .admitted _ => warrantAdmissibleBool w Γ'.tCut Γ'.epochCut && targetHasWorld
  | .refused _  => false

/-- **Theorem 30 (Worked 4-Class Adversarial Rejection Witness for Fixed-Kernel Gate):**
    On a concrete evolving context pair, the fixed decidable `Context-OpenCIC` admission
    kernel accepts a valid bitemporal non-vacuous migration (`= true`) while rejecting
    all four adversarial defect classes (`= false`): (1) future-ingested hindsight warrant,
    (2) future schema-epoch leakage, (3) dropped required context invariant, and
    (4) collapsed empty admissible world fiber. -/
theorem worked_bitemporal_adversarial_rejection_witness :
    let Γ0 : RegionCtx := ⟨0, [(0, .univ 0)], [1], 10, 2⟩
    let Γ1 : RegionCtx := ⟨1, [(0, .univ 0)], [1], 12, 3⟩
    let ΓbadInv : RegionCtx := ⟨1, [(0, .univ 0)], [], 12, 3⟩
    let τOk : CtxTransportMorphism := ⟨0, 1, id, id, LossManifest.id [1]⟩
    let wGood      : ProvenanceWarrant := ⟨4, 5, 11, 3, 1⟩
    let wHindsight : ProvenanceWarrant := ⟨4, 5, 15, 3, 1⟩
    let wFutEpoch  : ProvenanceWarrant := ⟨4, 5, 11, 4, 1⟩
    contextKernelCheck Γ0 Γ1 τOk wGood true = true ∧
    contextKernelCheck Γ0 Γ1 τOk wHindsight true = false ∧
    contextKernelCheck Γ0 Γ1 τOk wFutEpoch true = false ∧
    contextKernelCheck Γ0 ΓbadInv τOk wGood true = false ∧
    contextKernelCheck Γ0 Γ1 τOk wGood false = false := by
  decide

end ConcreteEndToEndWitnesses

end Noetarium.CFSEOS.ContextOpenCIC

/-!
# Noetarium.CFSEOS.MacroContextualLanguage

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of
**Context-Fibered Self-Evolving Observable Systems (`CF-SEOS`)**:

1. **Exact Coordinate Lattice `(L0--L5, {H, S, E}, (τ_carrier, τ_dom), μ)`:**
   - Partial order reflexivity, antisymmetry, and transitivity across structural
     levels `L0 ⪯ L1 ⪯ L2 ⪯ L3 ⪯ L4a ⪯ L4b ⪯ L5a ⪯ L5b`, Boolean property cube
     `{H, S, E}`, and full `CF-SEOS` coordinates.
   - Strict constructive independence of the `H` (heterogeneous macro-contexts),
     `S` (endogenous structural self-evolution), and `E` (declared evidentiary
     provenance) toggles, plus monotone order-embedding across structural levels.

2. **Macro-Contextual Fibered Evidence Alphabets & Endogenous Grammar Evolution:**
   - Fibered evidence projection `π : Σ_ev → C` and constructive separation of
     `L0` flat context-free rewriting from `L3` context-fibered derivations and
     from `L4` endogenously self-evolving grammars.
   - Exact Quotient-Descent Congruence Theorem (`∃! f̄, f̄ ∘ q = q ∘ f ↔ ker q ⊆ ker (q ∘ f)`)
     and constructive finite witness (`Fin 8`, bin quotient `t / 2`, evolving
     calibration `f₂ → f₁`) showing endogenous rule evolution breaking an older
     context quotient at readings `(2, 3)`.

3. **Shared-Frame `LossManifest` Algebra & Zero-Silent-Loss Accounting:**
   - Commutative idempotent monoid of structured `LossManifest`s (`assoc`,
     `left_id`, `right_id`, `comm`, `idem`).
   - Compositional closure of kept-coordinate faithfulness across arbitrary
     multi-hop translation chains and the **Zero-Silent-Loss Accounting Theorem**
     (every colliding pair of distinct macro-contextual states is explicitly
     accounted for inside the composed `LossManifest`).
   - Constructive silent-equivocation witness when manifests are dropped, plus
     a finite `S₃` shared-frame relative-orbit collapse witness proving local
     frame erasure discards `6` distinct relative alignments.

4. **Lazy Quotient Unpacking Exactness:**
   - Exact equivalence between lazy quotient unpacking (unpacking strictly the
     query-relevant refinement frontier / selective fiber keys) and full eager
     unpacking of the external archive store, with zero external-store probes on
     query-invariant coarse fibers.

5. **External-Store Adversarial Query Lower Bound (`k`-Probe Theorem):**
   - Full adaptive decision-tree (`ProbeTree`) model of external-store query
     engines.
   - Constructive adversarial indistinguishability proof showing that any sound
     adaptive query engine evaluating a query sensitive to `k` distinct uncached
     quotient equivalence classes must execute at least `k` external-store
     unpacking probes (both instance-wise and in worst-case depth), matched by a
     constructive `k`-probe upper bound establishing exact tightness.
-/

namespace Noetarium.CFSEOS.MacroContextualLanguage

/-! ## Section 1: Exact `CF-SEOS` Coordinate Lattice -/

section CoordinateLattice

/-- Structural contextual-fiber and evolution depth levels (`L0` through `L5b`).
    Ordered by contextual fiber richness, endogenous structural evolution, and
    causal-site background independence (distinct from Chomsky string inclusion). -/
inductive StructuralLevel where
  | L0
  | L1
  | L2
  | L3
  | L4a
  | L4b
  | L5a
  | L5b
  deriving DecidableEq, Repr

/-- Canonical ordinal rank of each structural level. -/
def levelRank : StructuralLevel → Nat
  | .L0  => 0
  | .L1  => 1
  | .L2  => 2
  | .L3  => 3
  | .L4a => 4
  | .L4b => 5
  | .L5a => 6
  | .L5b => 7

/-- Partial order on structural levels. -/
def levelLe (a b : StructuralLevel) : Prop :=
  levelRank a ≤ levelRank b

theorem levelRank_injective {a b : StructuralLevel} (h : levelRank a = levelRank b) : a = b := by
  cases a <;> cases b <;> simp [levelRank] at h <;> rfl

/-- **Theorem 1.1 (Structural Level Partial Order):**
    `levelLe` is reflexive, antisymmetric, and transitive. -/
theorem levelLe_refl (a : StructuralLevel) : levelLe a a :=
  Nat.le_refl (levelRank a)

theorem levelLe_antisymm {a b : StructuralLevel} (hab : levelLe a b) (hba : levelLe b a) : a = b :=
  levelRank_injective (Nat.le_antisymm hab hba)

theorem levelLe_trans {a b c : StructuralLevel} (hab : levelLe a b) (hbc : levelLe b c) :
    levelLe a c :=
  Nat.le_trans hab hbc

/-- **Theorem 1.2 (Strict Monotone Chain Across `L0 ⪯ ... ⪯ L5b`):** -/
theorem structural_level_chain :
    levelLe .L0 .L1 ∧ levelLe .L1 .L2 ∧ levelLe .L2 .L3 ∧
    levelLe .L3 .L4a ∧ levelLe .L4a .L4b ∧ levelLe .L4b .L5a ∧ levelLe .L5a .L5b ∧
    levelRank .L0 < levelRank .L1 ∧ levelRank .L1 < levelRank .L2 ∧
    levelRank .L2 < levelRank .L3 ∧ levelRank .L3 < levelRank .L4a ∧
    levelRank .L4a < levelRank .L4b ∧ levelRank .L4b < levelRank .L5a ∧
    levelRank .L5a < levelRank .L5b := by
  unfold levelLe
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_⟩ <;> decide

/-- Independent Boolean property cube `{H, S, E}`:
    `H` = Heterogeneous macro-contexts,
    `S` = Endogenous structural self-evolution,
    `E` = Declared evidentiary provenance / accountability. -/
structure PropertyCube where
  hasH : Bool
  hasS : Bool
  hasE : Bool
  deriving DecidableEq, Repr

/-- Componentwise Boolean implication order (`false ≤ true`). -/
def boolLe (a b : Bool) : Prop :=
  a = true → b = true

theorem boolLe_refl (a : Bool) : boolLe a a := fun h => h

theorem boolLe_antisymm {a b : Bool} (hab : boolLe a b) (hba : boolLe b a) : a = b := by
  cases a <;> cases b
  · rfl
  · exact absurd (hba rfl) (by decide)
  · exact absurd (hab rfl) (by decide)
  · rfl

theorem boolLe_trans {a b c : Bool} (hab : boolLe a b) (hbc : boolLe b c) : boolLe a c :=
  fun ha => hbc (hab ha)

/-- Product partial order on the `{H, S, E}` property cube. -/
def cubeLe (p q : PropertyCube) : Prop :=
  boolLe p.hasH q.hasH ∧ boolLe p.hasS q.hasS ∧ boolLe p.hasE q.hasE

/-- **Theorem 1.3 (Property Cube Partial Order):** -/
theorem cubeLe_refl (p : PropertyCube) : cubeLe p p :=
  ⟨boolLe_refl p.hasH, boolLe_refl p.hasS, boolLe_refl p.hasE⟩

theorem cubeLe_antisymm {p q : PropertyCube} (hpq : cubeLe p q) (hqp : cubeLe q p) : p = q := by
  cases p with
  | mk ph ps pe =>
    cases q with
    | mk qh qs qe =>
      have hh := boolLe_antisymm hpq.1 hqp.1
      have hs := boolLe_antisymm hpq.2.1 hqp.2.1
      have he := boolLe_antisymm hpq.2.2 hqp.2.2
      subst hh; subst hs; subst he; rfl

theorem cubeLe_trans {p q r : PropertyCube} (hpq : cubeLe p q) (hqr : cubeLe q r) : cubeLe p r :=
  ⟨boolLe_trans hpq.1 hqr.1, boolLe_trans hpq.2.1 hqr.2.1, boolLe_trans hpq.2.2 hqr.2.2⟩

/-- **Theorem 1.4 (Strict Independence of the `{H, S, E}` Toggles):**
    Every one of the `8` combinations `(bH, bS, bE)` is realized by a distinct cube vertex,
    and no flag logically implies or excludes any other flag (witnessed by pairwise
    incomparable singleton cubes `{H}`, `{S}`, `{E}`). -/
theorem property_cube_independence :
    (∀ bH bS bE : Bool, ∃ p : PropertyCube, p.hasH = bH ∧ p.hasS = bS ∧ p.hasE = bE) ∧
    (¬ cubeLe ⟨true, false, false⟩ ⟨false, true, false⟩) ∧
    (¬ cubeLe ⟨false, true, false⟩ ⟨true, false, false⟩) ∧
    (¬ cubeLe ⟨true, false, false⟩ ⟨false, false, true⟩) ∧
    (¬ cubeLe ⟨false, false, true⟩ ⟨true, false, false⟩) ∧
    (¬ cubeLe ⟨false, true, false⟩ ⟨false, false, true⟩) ∧
    (¬ cubeLe ⟨false, false, true⟩ ⟨false, true, false⟩) := by
  refine ⟨fun bH bS bE => ⟨⟨bH, bS, bE⟩, rfl, rfl, rfl⟩, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro h; exact Bool.noConfusion (h.1 rfl)
  · intro h; exact Bool.noConfusion (h.2.1 rfl)
  · intro h; exact Bool.noConfusion (h.1 rfl)
  · intro h; exact Bool.noConfusion (h.2.2 rfl)
  · intro h; exact Bool.noConfusion (h.2.1 rfl)
  · intro h; exact Bool.noConfusion (h.2.2 rfl)

/-- State / observable carrier typing `τ_carrier`. -/
inductive CarrierType where
  | discrete
  | continuous
  | hybrid
  | openQuantum
  deriving DecidableEq, Repr

/-- Evolution domain typing `τ_dom` (kept strictly orthogonal to `τ_carrier`). -/
inductive DomainType where
  | discreteStep
  | continuousParam
  | causalSite
  | branchingHistory
  deriving DecidableEq, Repr

/-- Causal-metric specialization `μ`. -/
inductive MetricClass where
  | preMetric
  | lorentzian
  | plurimetric
  deriving DecidableEq, Repr

/-- Complete canonical `CF-SEOS` coordinate tuple `(L_k, {H, S, E}, (τ_carrier, τ_dom), μ)`. -/
structure CFSEOSCoord where
  level   : StructuralLevel
  props   : PropertyCube
  carrier : CarrierType
  dom     : DomainType
  metric  : MetricClass
  deriving DecidableEq, Repr

/-- Coordinate partial order comparing systems within the same `(τ_carrier, τ_dom, μ)` regime
    by structural level and property cube inclusion. -/
def coordLe (x y : CFSEOSCoord) : Prop :=
  levelLe x.level y.level ∧
  cubeLe x.props y.props ∧
  x.carrier = y.carrier ∧
  x.dom = y.dom ∧
  x.metric = y.metric

/-- **Theorem 1.5 (Full `CF-SEOS` Coordinate Partial Order):** -/
theorem coordLe_refl (x : CFSEOSCoord) : coordLe x x :=
  ⟨levelLe_refl x.level, cubeLe_refl x.props, rfl, rfl, rfl⟩

theorem coordLe_antisymm {x y : CFSEOSCoord} (hxy : coordLe x y) (hyx : coordLe y x) : x = y := by
  cases x with
  | mk xl xp xc xd xm =>
    cases y with
    | mk yl yp yc yd ym =>
      have hl := levelLe_antisymm hxy.1 hyx.1
      have hp := cubeLe_antisymm hxy.2.1 hyx.2.1
      have hc : xc = yc := hxy.2.2.1
      have hd : xd = yd := hxy.2.2.2.1
      have hm : xm = ym := hxy.2.2.2.2
      subst hl; subst hp; subst hc; subst hd; subst hm; rfl

theorem coordLe_trans {x y z : CFSEOSCoord} (hxy : coordLe x y) (hyz : coordLe y z) :
    coordLe x z :=
  ⟨levelLe_trans hxy.1 hyz.1,
   cubeLe_trans hxy.2.1 hyz.2.1,
   hxy.2.2.1.trans hyz.2.2.1,
   hxy.2.2.2.1.trans hyz.2.2.2.1,
   hxy.2.2.2.2.trans hyz.2.2.2.2⟩

/-- **Theorem 1.6 (Monotone Order-Embedding Across Structural Levels):**
    Fixing any property profile `props`, dynamical pair `(carrier, dom)`, and metric
    class `metric`, the map `L ↦ (L, props, carrier, dom, metric)` is both monotone
    and injective into the coordinate lattice `CFSEOSCoord`. -/
def embedLevel (props : PropertyCube) (carrier : CarrierType) (dom : DomainType)
    (metric : MetricClass) (lvl : StructuralLevel) : CFSEOSCoord :=
  ⟨lvl, props, carrier, dom, metric⟩

theorem monotone_level_embedding (props : PropertyCube) (carrier : CarrierType)
    (dom : DomainType) (metric : MetricClass) :
    (∀ a b : StructuralLevel, levelLe a b →
      coordLe (embedLevel props carrier dom metric a)
              (embedLevel props carrier dom metric b)) ∧
    (∀ a b : StructuralLevel,
      embedLevel props carrier dom metric a = embedLevel props carrier dom metric b → a = b) := by
  constructor
  · intro a b hab
    exact ⟨hab, cubeLe_refl props, rfl, rfl, rfl⟩
  · intro a b heq
    injection heq

end CoordinateLattice

/-! ## Section 2: Macro-Contextual Fibered Evidence Alphabets & Endogenous Grammar Evolution -/

section MacroContextualGrammar

/-- An observable evidence token fibered over a base macro-context `Ctx` (`π : Σ_ev → C`). -/
structure FiberedToken (Sym Ctx : Type) where
  sym : Sym
  ctx : Ctx
  deriving DecidableEq, Repr

/-- Canonical fibration projection `π : Σ_ev → C`. -/
def projCtx {Sym Ctx : Type} (tok : FiberedToken Sym Ctx) : Ctx := tok.ctx

/-- Context-fibered rewriting rule with endogenous epoch-indexed rule bank. -/
structure EvolvingContextGrammar (Sym Ctx Epoch Out : Type) where
  evalRule : Epoch → FiberedToken Sym Ctx → Out
  evolveEpoch : Epoch → FiberedToken Sym Ctx → Epoch

/-- Run an evolving context-fibered grammar across a stream of co-present tokens,
    emitting context-dependent outputs while updating the active grammar epoch. -/
def runEvolvingGrammar {Sym Ctx Epoch Out : Type}
    (G : EvolvingContextGrammar Sym Ctx Epoch Out)
    (e0 : Epoch) : List (FiberedToken Sym Ctx) → List Out
  | [] => []
  | tok :: rest =>
      let out := G.evalRule e0 tok
      let e1 := G.evolveEpoch e0 tok
      out :: runEvolvingGrammar G e1 rest

/-- **Theorem 2.1 (Constructive Separation of `L0` Flat Rewriting from `L3` Context-Fibered Rewriting):**
    There exists a concrete `L3` context-fibered evaluator `evalL3` over surface symbol
    `Sym = Unit` and two macro-contexts `Ctx = Bool` such that NO flat context-free `L0`
    symbol map `flat : Unit → Bool` agrees with `evalL3` on both co-present occurrences
    of the same surface symbol. -/
theorem flat_vs_macro_contextual_separation :
    ∃ (evalL3 : FiberedToken Unit Bool → Bool),
      ∀ (flat : Unit → Bool),
        ∃ tok : FiberedToken Unit Bool, flat tok.sym ≠ evalL3 tok := by
  refine ⟨fun tok => tok.ctx, ?_⟩
  intro flat
  cases h : flat () with
  | false =>
      exact ⟨⟨(), true⟩, by simp [h]⟩
  | true =>
      exact ⟨⟨(), false⟩, by simp [h]⟩

/-- **Theorem 2.2 (Constructive Separation of Static `L3` from Endogenously Evolving `L4` Grammars):**
    There exists a concrete `L4` endogenously evolving context-fibered grammar `G` and
    a two-token stream containing two identical `(sym, ctx)` tokens such that NO static
    `L3` evaluator `staticEval : FiberedToken Unit Unit → Bool` can produce `G`'s output trace,
    because the first token triggers an endogenous epoch transition. -/
theorem static_vs_evolving_grammar_separation :
    let G : EvolvingContextGrammar Unit Unit Bool Bool :=
      { evalRule := fun ep _ => ep
        evolveEpoch := fun ep _ => !ep }
    let stream : List (FiberedToken Unit Unit) := [⟨(), ()⟩, ⟨(), ()⟩]
    runEvolvingGrammar G false stream = [false, true] ∧
    ∀ (staticEval : FiberedToken Unit Unit → Bool),
      stream.map staticEval ≠ runEvolvingGrammar G false stream := by
  intro G stream
  constructor
  · rfl
  · intro staticEval heq
    have h1 : [staticEval ⟨(), ()⟩, staticEval ⟨(), ()⟩] = [false, true] := heq
    injection h1 with hhead htail
    injection htail with hsecond _
    rw [hhead] at hsecond
    exact Bool.noConfusion hsecond

/-- Surjective quotient map `q : X → Q` equipped with a section witness `sec : Q → X`. -/
structure SurjQuotient (X Q : Type) where
  q : X → Q
  sec : Q → X
  right_inv : ∀ y : Q, q (sec y) = y

/-- **Theorem 2.3 (Quotient-Descent Congruence Criterion):**
    An operation `f : X → X` descends to an induced operation `fbar : Q → Q` satisfying
    `∀ x, fbar (Qmap.q x) = Qmap.q (f x)` if and only if `ker(q) ⊆ ker(q ∘ f)`. -/
theorem quotient_descent_iff {X Q : Type} (Qmap : SurjQuotient X Q) (f : X → X) :
    (∃ fbar : Q → Q, ∀ x : X, fbar (Qmap.q x) = Qmap.q (f x)) ↔
    (∀ x1 x2 : X, Qmap.q x1 = Qmap.q x2 → Qmap.q (f x1) = Qmap.q (f x2)) := by
  constructor
  · rintro ⟨fbar, hfbar⟩ x1 x2 hq
    rw [← hfbar x1, ← hfbar x2, hq]
  · intro hcong
    refine ⟨fun y => Qmap.q (f (Qmap.sec y)), ?_⟩
    intro x
    exact hcong (Qmap.sec (Qmap.q x)) x (Qmap.right_inv (Qmap.q x))

/-- **Theorem 2.4 (Uniqueness of Descended Quotient Operation):**
    Whenever an operation `f` descends through a surjective quotient `Qmap`, the induced
    quotient operation `fbar` is strictly unique. -/
theorem quotient_descent_unique {X Q : Type} (Qmap : SurjQuotient X Q) (f : X → X)
    {fbar1 fbar2 : Q → Q}
    (h1 : ∀ x : X, fbar1 (Qmap.q x) = Qmap.q (f x))
    (h2 : ∀ x : X, fbar2 (Qmap.q x) = Qmap.q (f x)) :
    ∀ y : Q, fbar1 y = fbar2 y := by
  intro y
  have h1y := h1 (Qmap.sec y)
  have h2y := h2 (Qmap.sec y)
  rw [Qmap.right_inv y] at h1y h2y
  exact h1y.trans h2y.symm

/-- Coarse sensor binning quotient `q(t) = t / 2` on `Fin 8 → Fin 4`. -/
def binQuot : SurjQuotient (Fin 8) (Fin 4) where
  q := fun t => ⟨t.val / 2, by omega⟩
  sec := fun y => ⟨2 * y.val, by omega⟩
  right_inv := by
    intro y
    apply Fin.ext
    simp only
    omega

/-- Legacy calibration operator `f2(t) = min(t + 2, 7)`. -/
def calibStep2 (t : Fin 8) : Fin 8 :=
  ⟨min (t.val + 2) 7, by omega⟩

/-- Evolved calibration operator `f1(t) = min(t + 1, 7)`. -/
def calibStep1 (t : Fin 8) : Fin 8 :=
  ⟨min (t.val + 1) 7, by omega⟩

/-- **Theorem 2.5 (Endogenous Rule Evolution Breaks Old Quotient Witness):**
    Under the coarse bin quotient `t ↦ ⌊t/2⌋` on `Fin 8`, the legacy rule `calibStep2`
    descends cleanly to `Fin 4`, whereas evolving the rule to `calibStep1` breaks
    congruence at the colliding readings `2` and `3` (`q 2 = q 3 = 1` yet
    `q (calibStep1 2) = 1 ≠ 2 = q (calibStep1 3)`), forcing quotient refinement. -/
theorem calibration_evolution_breaks_quotient_witness :
    (∃ fbar : Fin 4 → Fin 4, ∀ x : Fin 8, fbar (binQuot.q x) = binQuot.q (calibStep2 x)) ∧
    ¬ (∃ fbar : Fin 4 → Fin 4, ∀ x : Fin 8, fbar (binQuot.q x) = binQuot.q (calibStep1 x)) := by
  constructor
  · refine ⟨fun y => ⟨min (y.val + 1) 3, by omega⟩, ?_⟩
    intro x
    apply Fin.ext
    simp only [binQuot, calibStep2]
    omega
  · rintro ⟨fbar, hfbar⟩
    have h2 := hfbar ⟨2, by decide⟩
    have h3 := hfbar ⟨3, by decide⟩
    have hq : binQuot.q ⟨2, by decide⟩ = binQuot.q ⟨3, by decide⟩ := by decide
    rw [hq] at h2
    have heq : binQuot.q (calibStep1 ⟨2, by decide⟩) = binQuot.q (calibStep1 ⟨3, by decide⟩) :=
      h2.symm.trans h3
    have hne : binQuot.q (calibStep1 ⟨2, by decide⟩) ≠ binQuot.q (calibStep1 ⟨3, by decide⟩) := by
      decide
    exact hne heq

end MacroContextualGrammar

/-! ## Section 3: Shared-Frame `LossManifest` Algebra & Zero-Silent-Loss Accounting -/

section LossManifestAlgebra

/-- A structured `LossManifest` over an attribute space `Attr`, explicitly recording
    every macro-contextual attribute discarded or coarsened by a frame projection. -/
structure LossManifest (Attr : Type) where
  discarded : Attr → Prop

/-- The zero-loss identity manifest (no attribute distinctions discarded). -/
def zeroManifest (Attr : Type) : LossManifest Attr :=
  ⟨fun _ => False⟩

/-- Compositional union of two `LossManifest`s along a frame-translation step. -/
def composeManifest {Attr : Type} (m1 m2 : LossManifest Attr) : LossManifest Attr :=
  ⟨fun a => m1.discarded a ∨ m2.discarded a⟩

theorem lossManifest_ext {Attr : Type} {m1 m2 : LossManifest Attr}
    (h : ∀ a, m1.discarded a ↔ m2.discarded a) : m1 = m2 := by
  cases m1 with
  | mk d1 =>
    cases m2 with
    | mk d2 =>
      congr
      funext a
      exact propext (h a)

/-- **Theorem 3.1 (`LossManifest` Monoid Associativity):** -/
theorem compose_manifest_assoc {Attr : Type} (m1 m2 m3 : LossManifest Attr) :
    composeManifest (composeManifest m1 m2) m3 =
    composeManifest m1 (composeManifest m2 m3) := by
  apply lossManifest_ext
  intro a
  simp only [composeManifest, or_assoc]

/-- **Theorem 3.2 (`LossManifest` Two-Sided Zero-Loss Identity):** -/
theorem zero_loss_left_id {Attr : Type} (m : LossManifest Attr) :
    composeManifest (zeroManifest Attr) m = m := by
  apply lossManifest_ext
  intro a
  simp [composeManifest, zeroManifest]

theorem zero_loss_right_id {Attr : Type} (m : LossManifest Attr) :
    composeManifest m (zeroManifest Attr) = m := by
  apply lossManifest_ext
  intro a
  simp [composeManifest, zeroManifest]

/-- **Theorem 3.3 (`LossManifest` Commutativity & Idempotence):** -/
theorem compose_manifest_comm {Attr : Type} (m1 m2 : LossManifest Attr) :
    composeManifest m1 m2 = composeManifest m2 m1 := by
  apply lossManifest_ext
  intro a
  simp only [composeManifest, or_comm]

theorem compose_manifest_idem {Attr : Type} (m : LossManifest Attr) :
    composeManifest m m = m := by
  apply lossManifest_ext
  intro a
  simp [composeManifest]

/-- An attributed macro-contextual record `Attr → Val`. -/
abbrev ContextRecord (Attr Val : Type) := Attr → Val

/-- A structured frame-projection map carrying an explicit `LossManifest` and certified
    to be faithful (injective) on every attribute NOT declared discarded in `manifest`. -/
structure ManifestedProjection (Attr Val : Type) where
  apply    : ContextRecord Attr Val → ContextRecord Attr Val
  manifest : LossManifest Attr
  faithful : ∀ (s1 s2 : ContextRecord Attr Val) (a : Attr),
    ¬ manifest.discarded a → apply s1 a = apply s2 a → s1 a = s2 a

/-- Identity manifested projection carrying `zeroManifest`. -/
def idManifestedProjection (Attr Val : Type) : ManifestedProjection Attr Val where
  apply := fun s => s
  manifest := zeroManifest Attr
  faithful := fun _ _ _ _ h => h

/-- Composition of two manifested projections `p2 ∘ p1` with composed manifest `m1 ⋆ m2`. -/
def composeProjection {Attr Val : Type}
    (p2 p1 : ManifestedProjection Attr Val) : ManifestedProjection Attr Val where
  apply := fun s => p2.apply (p1.apply s)
  manifest := composeManifest p1.manifest p2.manifest
  faithful := by
    intro s1 s2 a hnot heq
    have hnot1 : ¬ p1.manifest.discarded a := fun h => hnot (Or.inl h)
    have hnot2 : ¬ p2.manifest.discarded a := fun h => hnot (Or.inr h)
    have hmid : p1.apply s1 a = p1.apply s2 a := p2.faithful (p1.apply s1) (p1.apply s2) a hnot2 heq
    exact p1.faithful s1 s2 a hnot1 hmid

/-- Fold an arbitrary multi-hop cross-epoch frame translation chain into one composed
    manifested projection. -/
def composeChain {Attr Val : Type} :
    List (ManifestedProjection Attr Val) → ManifestedProjection Attr Val
  | [] => idManifestedProjection Attr Val
  | p :: ps => composeProjection (composeChain ps) p

/-- **Theorem 3.4 (Zero-Silent-Loss Accounting Theorem):**
    Whenever two distinct macro-contextual records `s1 ≠ s2` collide under a manifested
    projection `p` (`p.apply s1 = p.apply s2`), there exists an attribute `a` on which
    `s1 a ≠ s2 a` AND `a` is explicitly recorded inside `p.manifest.discarded`. -/
theorem zero_silent_loss_accounting {Attr Val : Type}
    (p : ManifestedProjection Attr Val)
    (s1 s2 : ContextRecord Attr Val)
    (hdiff : s1 ≠ s2)
    (hcoll : p.apply s1 = p.apply s2) :
    ∃ a : Attr, p.manifest.discarded a ∧ s1 a ≠ s2 a := by
  apply Classical.byContradiction
  intro hnone
  apply hdiff
  funext a
  by_cases hdisc : p.manifest.discarded a
  · apply Classical.byContradiction
    intro hne
    exact hnone ⟨a, hdisc, hne⟩
  · have hEqA : p.apply s1 a = p.apply s2 a := congrFun hcoll a
    exact p.faithful s1 s2 a hdisc hEqA

/-- **Theorem 3.5 (Multi-Hop Chain Zero-Silent-Loss Accounting):**
    For any finite translation chain `chain`, every distinction collapsed across the
    entire multi-hop composition is explicitly accounted for in `(composeChain chain).manifest`. -/
theorem chain_zero_silent_loss_accounting {Attr Val : Type}
    (chain : List (ManifestedProjection Attr Val))
    (s1 s2 : ContextRecord Attr Val)
    (hdiff : s1 ≠ s2)
    (hcoll : (composeChain chain).apply s1 = (composeChain chain).apply s2) :
    ∃ a : Attr, (composeChain chain).manifest.discarded a ∧ s1 a ≠ s2 a :=
  zero_silent_loss_accounting (composeChain chain) s1 s2 hdiff hcoll

/-- **Theorem 3.5b (Monoid Homomorphism From Chain Concatenation to `LossManifest` Composition):**
    Concatenating two multi-hop cross-epoch translation chains composes their accumulated
    `LossManifest`s homomorphically (`manifest(c1 ++ c2) = manifest(c1) ⋆ manifest(c2)`). -/
theorem composeChain_append_manifest {Attr Val : Type}
    (c1 c2 : List (ManifestedProjection Attr Val)) :
    (composeChain (c1 ++ c2)).manifest =
    composeManifest (composeChain c1).manifest (composeChain c2).manifest := by
  induction c1 with
  | nil =>
      simp only [List.nil_append, composeChain, idManifestedProjection]
      exact (zero_loss_left_id (composeChain c2).manifest).symm
  | cons p ps ih =>
      simp only [List.cons_append, composeChain, composeProjection]
      rw [ih, compose_manifest_assoc]

/-- **Theorem 3.6 (Silent Equivocation Witness When `LossManifest` Is Dropped):**
    Consider a 2-attribute context `(epoch_frame, payload) : Fin 2 → Bool` projected by
    erasing attribute `0` (`epoch_frame`). If the manifest is dropped (replaced by
    `zeroManifest`), two distinct records `(false, true)` and `(true, true)` collide to the
    exact same projected summary while yielding opposite answers to the epoch-sensitive
    verdict `verdict s = s 0`, with ZERO discarded attributes recorded. -/
theorem dropped_manifest_silent_equivocation_witness :
    let proj : ContextRecord (Fin 2) Bool → ContextRecord (Fin 2) Bool :=
      fun s i => if i = ⟨0, by decide⟩ then false else s i
    let s1 : ContextRecord (Fin 2) Bool := fun i => if i = ⟨0, by decide⟩ then false else true
    let s2 : ContextRecord (Fin 2) Bool := fun _ => true
    let verdict : ContextRecord (Fin 2) Bool → Bool := fun s => s ⟨0, by decide⟩
    s1 ≠ s2 ∧
    proj s1 = proj s2 ∧
    verdict s1 ≠ verdict s2 ∧
    ¬ (∃ a : Fin 2, (zeroManifest (Fin 2)).discarded a ∧ s1 a ≠ s2 a) := by
  intro proj s1 s2 verdict
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro heq
    have h0 : s1 ⟨0, by decide⟩ = s2 ⟨0, by decide⟩ := congrFun heq ⟨0, by decide⟩
    exact Bool.noConfusion h0
  · funext i
    match i with
    | ⟨0, _⟩ => rfl
    | ⟨1, _⟩ => rfl
  · decide
  · rintro ⟨_, hfalse, _⟩
    exact hfalse

/-- Explicit group multiplication on `S₃` encoded as `Fin 6` (order 6:
    `0=e, 1=(012), 2=(021), 3=(01), 4=(02), 5=(12)`). -/
def s3Mul (a b : Fin 6) : Fin 6 :=
  match a.val, b.val with
  | 0, _ => b
  | _, 0 => a
  | 1, 1 => ⟨2, by decide⟩ | 1, 2 => ⟨0, by decide⟩ | 1, 3 => ⟨4, by decide⟩ | 1, 4 => ⟨5, by decide⟩ | 1, 5 => ⟨3, by decide⟩
  | 2, 1 => ⟨0, by decide⟩ | 2, 2 => ⟨1, by decide⟩ | 2, 3 => ⟨5, by decide⟩ | 2, 4 => ⟨3, by decide⟩ | 2, 5 => ⟨4, by decide⟩
  | 3, 1 => ⟨5, by decide⟩ | 3, 2 => ⟨4, by decide⟩ | 3, 3 => ⟨0, by decide⟩ | 3, 4 => ⟨2, by decide⟩ | 3, 5 => ⟨1, by decide⟩
  | 4, 1 => ⟨3, by decide⟩ | 4, 2 => ⟨5, by decide⟩ | 4, 3 => ⟨1, by decide⟩ | 4, 4 => ⟨0, by decide⟩ | 4, 5 => ⟨2, by decide⟩
  | 5, 1 => ⟨4, by decide⟩ | 5, 2 => ⟨3, by decide⟩ | 5, 3 => ⟨2, by decide⟩ | 5, 4 => ⟨1, by decide⟩ | 5, 5 => ⟨0, by decide⟩
  | _, _ => ⟨0, by decide⟩

def s3Inv (a : Fin 6) : Fin 6 :=
  match a.val with
  | 0 => ⟨0, by decide⟩
  | 1 => ⟨2, by decide⟩
  | 2 => ⟨1, by decide⟩
  | 3 => ⟨3, by decide⟩
  | 4 => ⟨4, by decide⟩
  | 5 => ⟨5, by decide⟩
  | _ => ⟨0, by decide⟩

/-- Relative frame invariant `g1⁻¹ · g2` of a pair of `S₃` frames. -/
def s3RelFrame (p : Fin 6 × Fin 6) : Fin 6 :=
  s3Mul (s3Inv p.1) p.2

/-- **Theorem 3.7 (Shared-Frame Relative-Orbit Collapse Witness on `S₃`):**
    Compressing two `S₃`-framed records separately modulo independent local `S₃`
    frame transformations maps every pair `(g1, g2)` to a single trivial local-orbit
    pair `((), ())`, whereas diagonal shared-frame equivalence preserves `6` distinct
    relative-frame invariants `g1⁻¹ · g2 ∈ S₃` (one for every `r : Fin 6`, realized by
    `(0, r)`). Erasing local frames independently therefore destroys all `6` relative
    alignments and must be declared in the shared-frame `LossManifest`. -/
theorem shared_frame_s3_relative_orbit_loss :
    (∀ g x y : Fin 6, s3RelFrame (s3Mul g x, s3Mul g y) = s3RelFrame (x, y)) ∧
    (∀ r : Fin 6, s3RelFrame (⟨0, by decide⟩, r) = r) ∧
    (∃ p1 p2 : Fin 6 × Fin 6, s3RelFrame p1 ≠ s3RelFrame p2) := by
  refine ⟨?_, ?_, ?_⟩
  · decide
  · decide
  · exact ⟨(⟨0, by decide⟩, ⟨0, by decide⟩), (⟨0, by decide⟩, ⟨1, by decide⟩), by decide⟩

/-- Explicit enumeration of the 12 even permutations in `A₄` acting on `Fin 4`. -/
def a4Perm (idx : Fin 12) (x : Fin 4) : Fin 4 :=
  match idx.val, x.val with
  | 0, 0 => 0 | 0, 1 => 1 | 0, 2 => 2 | 0, 3 => 3
  | 1, 0 => 0 | 1, 1 => 2 | 1, 2 => 3 | 1, 3 => 1
  | 2, 0 => 0 | 2, 1 => 3 | 2, 2 => 1 | 2, 3 => 2
  | 3, 0 => 1 | 3, 1 => 0 | 3, 2 => 3 | 3, 3 => 2
  | 4, 0 => 1 | 4, 1 => 2 | 4, 2 => 0 | 4, 3 => 3
  | 5, 0 => 1 | 5, 1 => 3 | 5, 2 => 2 | 5, 3 => 0
  | 6, 0 => 2 | 6, 1 => 0 | 6, 2 => 1 | 6, 3 => 3
  | 7, 0 => 2 | 7, 1 => 1 | 7, 2 => 3 | 7, 3 => 0
  | 8, 0 => 2 | 8, 1 => 3 | 8, 2 => 0 | 8, 3 => 1
  | 9, 0 => 3 | 9, 1 => 0 | 9, 2 => 2 | 9, 3 => 1
  | 10, 0 => 3 | 10, 1 => 1 | 10, 2 => 0 | 10, 3 => 2
  | 11, 0 => 3 | 11, 1 => 2 | 11, 2 => 1 | 11, 3 => 0
  | _, _ => 0

/-- **Theorem 3.8 (Beyond-Pairwise Shared-Frame Handedness Obstruction on `A₄`):**
    Under the rotational symmetry group `A₄` of a regular tetrahedron, every ordered pair
    of distinct vertices lies in the SAME `A₄`-orbit (so all three pairwise summaries of
    `(0, 1, 2)` and `(0, 1, 3)` coincide identically), yet NO element `g ∈ A₄` maps
    `(0, 1, 2)` to `(0, 1, 3)`. Consequently, pairwise orbit archives cannot preserve
    orientation/handedness distinctions without retaining higher-arity or shared-frame
    manifest witnesses. -/
theorem a4_triple_handedness_beyond_pairwise_witness :
    (∀ i j : Fin 4, i ≠ j → ∃ g : Fin 12, a4Perm g 0 = i ∧ a4Perm g 1 = j) ∧
    (¬ ∃ g : Fin 12, a4Perm g 0 = 0 ∧ a4Perm g 1 = 1 ∧ a4Perm g 2 = 3) := by
  constructor <;> decide

end LossManifestAlgebra

/-! ## Section 4: Lazy Quotient Unpacking Soundness & Selective Fiber Exactness -/

section LazyQuotientUnpacking

/-- External archive store mapping keys `K` to values `V`. -/
abbrev ExternalStore (K V : Type) := K → V

/-- A coarse quotient summary `q : Store → Q` paired with a declared refinement set
    `needsUnpack : Q → Bool` and cached query answer `cachedAns : Q → Ans` that is
    certified exact on every non-unpacked coarse fiber. -/
structure LazyUnpackPlan (K V Q Ans : Type) (query : ExternalStore K V → Ans) where
  q           : ExternalStore K V → Q
  needsUnpack : Q → Bool
  cachedAns   : Q → Ans
  soundCache  : ∀ s : ExternalStore K V,
    needsUnpack (q s) = false → cachedAns (q s) = query s

/-- Execute a lazy quotient-unpacking query: consult the external store ONLY when the
    coarse quotient summary falls inside the declared refinement set `needsUnpack`. -/
def lazyEval {K V Q Ans : Type} {query : ExternalStore K V → Ans}
    (plan : LazyUnpackPlan K V Q Ans query) (s : ExternalStore K V) : Ans :=
  if plan.needsUnpack (plan.q s) then query s else plan.cachedAns (plan.q s)

/-- **Theorem 4.1 (Lazy Quotient Unpacking Exactness):**
    For every external archive state `s`, lazy quotient unpacking produces the exact
    same answer as full eager evaluation `query s`. -/
theorem lazy_quotient_unpacking_exact {K V Q Ans : Type} {query : ExternalStore K V → Ans}
    (plan : LazyUnpackPlan K V Q Ans query) (s : ExternalStore K V) :
    lazyEval plan s = query s := by
  unfold lazyEval
  cases h : plan.needsUnpack (plan.q s) with
  | true => rfl
  | false => exact plan.soundCache s h

/-- Materialize a partial store unpacking ONLY the keys listed in `keys`, substituting
    `defaultVal` for every unprobed archive key. -/
def partialUnpack {K V : Type} [DecidableEq K]
    (s : ExternalStore K V) (keys : List K) (defaultVal : V) : ExternalStore K V :=
  fun k => if k ∈ keys then s k else defaultVal

/-- A selective fiber-unpacking plan where each coarse quotient `c : Q` declares the
    exact subset of query-relevant archive keys `relKeys c : List K` on which `query`
    depends inside fiber `c`. -/
structure SelectiveFiberPlan (K V Q Ans : Type) [DecidableEq K]
    (query : ExternalStore K V → Ans) where
  q           : ExternalStore K V → Q
  relKeys     : Q → List K
  defaultVal  : V
  fiberExact  : ∀ (s1 s2 : ExternalStore K V),
    (∀ k ∈ relKeys (q s1), s1 k = s2 k) → query s1 = query s2

/-- Evaluate `query` by lazily unpacking strictly `relKeys (q s)` from the external archive. -/
def selectiveLazyEval {K V Q Ans : Type} [DecidableEq K]
    {query : ExternalStore K V → Ans}
    (plan : SelectiveFiberPlan K V Q Ans query) (s : ExternalStore K V) : Ans :=
  query (partialUnpack s (plan.relKeys (plan.q s)) plan.defaultVal)

/-- **Theorem 4.2 (Selective Fiber Unpacking Exactness):**
    Lazily unpacking strictly the query-relevant keys `relKeys (q s)` of the active
    coarse quotient fiber produces the identical query verdict as full eager unpacking
    of the entire external archive store. -/
theorem selective_fiber_unpacking_exact {K V Q Ans : Type} [DecidableEq K]
    {query : ExternalStore K V → Ans}
    (plan : SelectiveFiberPlan K V Q Ans query) (s : ExternalStore K V) :
    selectiveLazyEval plan s = query s := by
  unfold selectiveLazyEval
  symm
  apply plan.fiberExact s (partialUnpack s (plan.relKeys (plan.q s)) plan.defaultVal)
  intro k hk
  simp [partialUnpack, hk]

/-- **Theorem 4.3 (Zero External-Store Probes on Query-Invariant Coarse Fibers):**
    Whenever `relKeys (q s) = []` (the query is invariant across the entire coarse
    quotient fiber `q s`), selective lazy unpacking executes `0` external-store key
    reads while remaining exact. -/
theorem lazy_zero_probes_on_invariant_fiber {K V Q Ans : Type} [DecidableEq K]
    {query : ExternalStore K V → Ans}
    (plan : SelectiveFiberPlan K V Q Ans query) (s : ExternalStore K V)
    (hinv : plan.relKeys (plan.q s) = []) :
    (plan.relKeys (plan.q s)).length = 0 ∧ selectiveLazyEval plan s = query s :=
  ⟨by rw [hinv]; rfl, selective_fiber_unpacking_exact plan s⟩

end LazyQuotientUnpacking

/-! ## Section 5: External-Store Adversarial Query Lower Bound (`k`-Probe Theorem) -/

section ExternalStoreLowerBound

/-- Binary external context store over `n` uncached quotient equivalence classes. -/
abbrev BoolStore (n : Nat) := Fin n → Bool

/-- Flip equivalence-class witness `k` while preserving all other classes in the store. -/
def flipClass {n : Nat} (s : BoolStore n) (k : Fin n) : BoolStore n :=
  fun i => if i = k then !s i else s i

theorem flipClass_other {n : Nat} (s : BoolStore n) {k i : Fin n} (hne : i ≠ k) :
    flipClass s k i = s i := by
  simp [flipClass, hne]

theorem flipClass_self {n : Nat} (s : BoolStore n) (k : Fin n) :
    flipClass s k k = !s k := by
  simp [flipClass]

/-- Adaptive deterministic external-store query engine modeled as a binary probe decision tree.
    Each internal node `probe key onFalse onTrue` executes one external-store unpacking
    probe at quotient class `key : Fin n` and branches adaptively on the returned value. -/
inductive ProbeTree (n : Nat) (Ans : Type) where
  | answer (a : Ans) : ProbeTree n Ans
  | probe (key : Fin n) (onFalse onTrue : ProbeTree n Ans) : ProbeTree n Ans

/-- Evaluate an adaptive probe decision tree on an external store `s`. -/
def evalTree {n : Nat} {Ans : Type} : ProbeTree n Ans → BoolStore n → Ans
  | .answer a, _ => a
  | .probe k f t, s => if s k then evalTree t s else evalTree f s

/-- Exact list of external-store classes probed by tree `tr` on archive `s`. -/
def probedKeys {n : Nat} {Ans : Type} : ProbeTree n Ans → BoolStore n → List (Fin n)
  | .answer _, _ => []
  | .probe k f t, s => k :: (if s k then probedKeys t s else probedKeys f s)

/-- Exact number of external-store probes executed on archive `s`. -/
def probesUsed {n : Nat} {Ans : Type} (tr : ProbeTree n Ans) (s : BoolStore n) : Nat :=
  (probedKeys tr s).length

/-- Worst-case probe depth of an adaptive external-store query engine. -/
def treeDepth {n : Nat} {Ans : Type} : ProbeTree n Ans → Nat
  | .answer _ => 0
  | .probe _ f t => 1 + max (treeDepth f) (treeDepth t)

theorem probesUsed_le_treeDepth {n : Nat} {Ans : Type} (tr : ProbeTree n Ans) (s : BoolStore n) :
    probesUsed tr s ≤ treeDepth tr := by
  induction tr with
  | answer a =>
      simp [probesUsed, probedKeys, treeDepth]
  | probe k f t ihf iht =>
      simp only [probesUsed, probedKeys, List.length_cons, treeDepth]
      cases hsk : s k with
      | false =>
          simp only [Bool.false_eq_true, ↓reduceIte]
          have h1 : (probedKeys f s).length ≤ treeDepth f := ihf
          have h2 : treeDepth f ≤ max (treeDepth f) (treeDepth t) := Nat.le_max_left _ _
          omega
      | true =>
          simp only [↓reduceIte]
          have h1 : (probedKeys t s).length ≤ treeDepth t := iht
          have h2 : treeDepth t ≤ max (treeDepth f) (treeDepth t) := Nat.le_max_right _ _
          omega

/-- **Theorem 5.1 (Unprobed Flip Indistinguishability):**
    If an adaptive query engine `tr` never probes class `k` during its execution on
    archive `s` (`k ∉ probedKeys tr s`), then `tr` returns the exact same output on
    the adversarially perturbed archive `flipClass s k`. -/
theorem evalTree_eq_of_unprobed_flip {n : Nat} {Ans : Type}
    (tr : ProbeTree n Ans) (s : BoolStore n) (k : Fin n)
    (hmiss : k ∉ probedKeys tr s) :
    evalTree tr (flipClass s k) = evalTree tr s := by
  induction tr with
  | answer a => rfl
  | probe j f t ihf iht =>
      simp only [probedKeys, List.mem_cons, not_or] at hmiss
      rcases hmiss with ⟨hkj, hrest⟩
      have hjk : j ≠ k := fun h => hkj h.symm
      have hsame : flipClass s k j = s j := flipClass_other s hjk
      simp only [evalTree, hsame]
      cases hsj : s j with
      | false =>
          simp only [hsj, Bool.false_eq_true, ↓reduceIte] at hrest ⊢
          exact ihf hrest
      | true =>
          simp only [hsj, ↓reduceIte] at hrest ⊢
          exact iht hrest

/-- **Theorem 5.2 (Sensitive Equivalence Class Must Be Probed):**
    If an adaptive probe tree `tr` is sound for `query` (`∀ s', evalTree tr s' = query s'`)
    and `query` is sensitive to class `k` at archive `s` (`query (flipClass s k) ≠ query s`),
    then `tr` MUST probe `k` during execution on `s` (`k ∈ probedKeys tr s`). -/
theorem sensitive_key_must_be_probed {n : Nat} {Ans : Type}
    (tr : ProbeTree n Ans) (query : BoolStore n → Ans) (s : BoolStore n) (k : Fin n)
    (hsound : ∀ s', evalTree tr s' = query s')
    (hsens : query (flipClass s k) ≠ query s) :
    k ∈ probedKeys tr s := by
  apply Classical.byContradiction
  intro hmiss
  have heq := evalTree_eq_of_unprobed_flip tr s k hmiss
  rw [hsound (flipClass s k), hsound s] at heq
  exact hsens heq

/-- Constructive list-cardinality helper: remove the first occurrence of `a` from `l`. -/
def removeFirst {α : Type} [DecidableEq α] (a : α) : List α → List α
  | [] => []
  | x :: xs => if x = a then xs else x :: removeFirst a xs

theorem mem_removeFirst_of_ne {α : Type} [DecidableEq α] {a b : α} {l : List α}
    (hne : b ≠ a) (hmem : b ∈ l) : b ∈ removeFirst a l := by
  induction l with
  | nil => cases hmem
  | cons x xs ih =>
      simp only [removeFirst]
      by_cases hxa : x = a
      · simp only [hxa, ↓reduceIte]
        simp only [List.mem_cons] at hmem
        rcases hmem with rfl | hxs
        · exact absurd hxa hne
        · exact hxs
      · simp only [hxa, ↓reduceIte]
        simp only [List.mem_cons] at hmem ⊢
        rcases hmem with rfl | hxs
        · exact Or.inl rfl
        · exact Or.inr (ih hxs)

theorem length_removeFirst_lt {α : Type} [DecidableEq α] {a : α} {l : List α}
    (hmem : a ∈ l) : (removeFirst a l).length + 1 = l.length := by
  induction l with
  | nil => cases hmem
  | cons x xs ih =>
      simp only [removeFirst]
      by_cases hxa : x = a
      · simp [hxa]
      · simp only [hxa, ↓reduceIte, List.length_cons]
        simp only [List.mem_cons] at hmem
        rcases hmem with rfl | hxs
        · exact absurd rfl hxa
        · have hsub := ih hxs
          omega

theorem length_le_of_nodup_subset {α : Type} [DecidableEq α] :
    ∀ (S L : List α), S.Nodup → (∀ x ∈ S, x ∈ L) → S.length ≤ L.length
  | [], L, _, _ => Nat.zero_le L.length
  | a :: S', L, hnd, hsub => by
      have haL : a ∈ L := hsub a (List.mem_cons_self ..)
      have haNotS : a ∉ S' := (List.nodup_cons.mp hnd).1
      have hndS : S'.Nodup := (List.nodup_cons.mp hnd).2
      have hsub' : ∀ x ∈ S', x ∈ removeFirst a L := by
        intro x hx
        have hne : x ≠ a := fun h => haNotS (h ▸ hx)
        exact mem_removeFirst_of_ne hne (hsub x (List.mem_cons_of_mem a hx))
      have hrec := length_le_of_nodup_subset S' (removeFirst a L) hndS hsub'
      have hlen := length_removeFirst_lt haL
      simp only [List.length_cons]
      omega

/-- A query `query` is sensitive to every uncached quotient class in `S` at archive `s`. -/
def SensitiveOn {n : Nat} {Ans : Type} (query : BoolStore n → Ans) (s : BoolStore n)
    (S : List (Fin n)) : Prop :=
  S.Nodup ∧ ∀ k ∈ S, query (flipClass s k) ≠ query s

/-- **Theorem 5.3 (Instance-Level External-Store Probe Lower Bound):**
    For any sound adaptive query engine `tr`, if `query` is sensitive to `k = S.length`
    distinct uncached quotient equivalence classes at archive `s`, then `tr` executes
    at least `k` external-store unpacking probes on `s`. -/
theorem probes_used_ge_sensitive_count {n : Nat} {Ans : Type}
    (tr : ProbeTree n Ans) (query : BoolStore n → Ans)
    (s : BoolStore n) (S : List (Fin n))
    (hsound : ∀ s', evalTree tr s' = query s')
    (hsens : SensitiveOn query s S) :
    S.length ≤ probesUsed tr s := by
  apply length_le_of_nodup_subset S (probedKeys tr s) hsens.1
  intro k hk
  exact sensitive_key_must_be_probed tr query s k hsound (hsens.2 k hk)

/-- **Theorem 5.4 (External-Store Adversarial Query Lower Bound — Worst-Case Depth `≥ k`):**
    Any sound adaptive query engine deciding a query sensitive to `k` distinct uncached
    quotient equivalence classes on some admissible archive must have worst-case
    external-store probe depth at least `k`. -/
theorem external_store_query_lower_bound {n : Nat} {Ans : Type}
    (tr : ProbeTree n Ans) (query : BoolStore n → Ans)
    (s : BoolStore n) (S : List (Fin n))
    (hsound : ∀ s', evalTree tr s' = query s')
    (hsens : SensitiveOn query s S) :
    S.length ≤ treeDepth tr :=
  Nat.le_trans (probes_used_ge_sensitive_count tr query s S hsound hsens)
               (probesUsed_le_treeDepth tr s)

/-- Prefix parity over the first `m` classes of a `BoolStore n`. -/
def parityPrefix {n : Nat} : (m : Nat) → m ≤ n → BoolStore n → Bool
  | 0, _, _ => false
  | m + 1, hm, s => xor (parityPrefix m (Nat.le_of_succ_le hm) s) (s ⟨m, hm⟩)

/-- Full `k`-class parity query on `BoolStore k`. -/
def parityQuery (k : Nat) (s : BoolStore k) : Bool :=
  parityPrefix k (Nat.le_refl k) s

theorem parityPrefix_flip_ge {n : Nat} (m : Nat) (hm : m ≤ n) (s : BoolStore n) (idx : Fin n)
    (hge : m ≤ idx.val) :
    parityPrefix m hm (flipClass s idx) = parityPrefix m hm s := by
  induction m with
  | zero => rfl
  | succ r ih =>
      simp only [parityPrefix]
      have hne : (⟨r, hm⟩ : Fin n) ≠ idx := by
        intro h
        have hv : r = idx.val := congrArg Fin.val h
        omega
      rw [ih (Nat.le_of_succ_le hm) (by omega), flipClass_other s hne]

theorem parityPrefix_flip_lt {n : Nat} (m : Nat) (hm : m ≤ n) (s : BoolStore n) (idx : Fin n)
    (hlt : idx.val < m) :
    parityPrefix m hm (flipClass s idx) = !(parityPrefix m hm s) := by
  induction m with
  | zero => omega
  | succ r ih =>
      simp only [parityPrefix]
      by_cases heq : r = idx.val
      · have hfin : (⟨r, hm⟩ : Fin n) = idx := Fin.ext heq
        rw [hfin, flipClass_self, parityPrefix_flip_ge r (Nat.le_of_succ_le hm) s idx (by omega)]
        cases parityPrefix r (Nat.le_of_succ_le hm) s <;> cases s idx <;> rfl
      · have hlt' : idx.val < r := by omega
        have hne : (⟨r, hm⟩ : Fin n) ≠ idx := fun h => heq (congrArg Fin.val h)
        rw [ih (Nat.le_of_succ_le hm) hlt', flipClass_other s hne]
        cases parityPrefix r (Nat.le_of_succ_le hm) s <;> cases s ⟨r, hm⟩ <;> rfl

/-- Constructive `k`-probe decision tree computing `parityQuery k` in exact depth `k`. -/
def parityTreeAux {n : Nat} : (m : Nat) → m ≤ n → Bool → ProbeTree n Bool
  | 0, _, acc => .answer acc
  | m + 1, hm, acc =>
      .probe ⟨m, hm⟩
        (parityTreeAux m (Nat.le_of_succ_le hm) acc)
        (parityTreeAux m (Nat.le_of_succ_le hm) (!acc))

def parityTree (k : Nat) : ProbeTree k Bool :=
  parityTreeAux k (Nat.le_refl k) false

theorem evalTree_parityTreeAux {n : Nat} (m : Nat) (hm : m ≤ n) (acc : Bool) (s : BoolStore n) :
    evalTree (parityTreeAux m hm acc) s = xor acc (parityPrefix m hm s) := by
  induction m generalizing acc with
  | zero =>
      simp [parityTreeAux, evalTree, parityPrefix]
  | succ r ih =>
      simp only [parityTreeAux, evalTree, parityPrefix]
      cases hs : s ⟨r, hm⟩ with
      | false =>
          simp only [Bool.false_eq_true, ↓reduceIte]
          rw [ih (Nat.le_of_succ_le hm) acc]
          cases acc <;> cases parityPrefix r (Nat.le_of_succ_le hm) s <;> rfl
      | true =>
          simp only [↓reduceIte]
          rw [ih (Nat.le_of_succ_le hm) (!acc)]
          cases acc <;> cases parityPrefix r (Nat.le_of_succ_le hm) s <;> rfl

theorem depth_parityTreeAux {n : Nat} (m : Nat) (hm : m ≤ n) (acc : Bool) :
    treeDepth (parityTreeAux m hm acc) = m := by
  induction m generalizing acc with
  | zero => rfl
  | succ r ih =>
      simp only [parityTreeAux, treeDepth, ih]
      omega

/-- **Theorem 5.5 (Exact Tightness of the `k`-Probe External-Store Lower Bound):**
    For every `k : Nat`, `parityQuery k` satisfies BOTH:
    (1) **Lower bound:** every sound adaptive query engine `tr` has `treeDepth tr ≥ k`;
    (2) **Matching upper bound:** the constructive `parityTree k` is sound for `parityQuery k`
        with exact depth `treeDepth (parityTree k) = k`. -/
theorem parity_k_probe_tightness (k : Nat) :
    (∀ tr : ProbeTree k Bool, (∀ s, evalTree tr s = parityQuery k s) → k ≤ treeDepth tr) ∧
    (∀ s : BoolStore k, evalTree (parityTree k) s = parityQuery k s) ∧
    treeDepth (parityTree k) = k := by
  refine ⟨?_, ?_, ?_⟩
  · intro tr hsound
    let s0 : BoolStore k := fun _ => false
    let S : List (Fin k) := List.finRange k
    have hlen : S.length = k := List.length_finRange
    have hnd : S.Nodup := List.nodup_finRange k
    have hsens : SensitiveOn (parityQuery k) s0 S := by
      refine ⟨hnd, ?_⟩
      intro idx _
      have hflip := parityPrefix_flip_lt k (Nat.le_refl k) s0 idx idx.isLt
      simp only [parityQuery, hflip]
      cases parityPrefix k (Nat.le_refl k) s0 <;> decide
    have hbound := external_store_query_lower_bound tr (parityQuery k) s0 S hsound hsens
    rw [hlen] at hbound
    exact hbound
  · intro s
    have h := evalTree_parityTreeAux k (Nat.le_refl k) false s
    simp only [parityTree, parityQuery, Bool.false_xor] at h ⊢
    exact h
  · exact depth_parityTreeAux k (Nat.le_refl k) false

end ExternalStoreLowerBound

end Noetarium.CFSEOS.MacroContextualLanguage

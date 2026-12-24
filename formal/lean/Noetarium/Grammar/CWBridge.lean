/-!
# Noetarium.Grammar.CWBridge

Bidirectional formal bridge between dependent inductive type signatures and
CW-complex cell grammars (`CF-CBRG` and `CS-CW-AGG`), plus Protected
Forman-Morse unimodular collapse invariants (ADR 0219):
1. `InductiveSpec` and `CWCellSkeleton` with bidirectional compilers
   `compileToCW` / `realizeFromCW` and exact round-trip skeleton invariance.
2. `CWComplexState`, `eulerCharacteristic`, and `ProtectedCollapsePair`
   (unimodular Forman-Morse collapses respecting a protected witness set `P`),
   proving Euler-characteristic invariance and protection invariance across
   single and iterated collapse chains.
3. `CFCBRGGrammar` vs. `CSCWAGGGrammar` (with Negative Application Conditions /
   silence guards), proving exact embedding `CF-CBRG ⊆ CS-CW-AGG` and strict
   expressivity separation via a concrete silence-guarded witness.
-/

universe u

namespace Noetarium.Grammar

/-! ## 1. Dependent Inductive Type Signatures ↔ CW Cell Grammar Skeletons -/

/-- Constructor signature inside a dependent inductive specification. -/
structure CtorSpec where
  ctorName : String
  premiseCount : Nat
  targetIndex : Nat
  recEquations : Nat
  deriving DecidableEq, Repr

/-- Dependent inductive type specification with index strata and constructors. -/
structure InductiveSpec where
  typeName : String
  indexArity : Nat
  constructors : List CtorSpec
  deriving DecidableEq, Repr

/-- Attaching-cell specification inside a compiled CW cell grammar skeleton. -/
structure CWCellSpec where
  cellLabel : String
  boundaryDim : Nat
  codomainStratum : Nat
  coherenceTwoCells : Nat
  deriving DecidableEq, Repr

/-- CW-complex cell grammar skeleton corresponding to an inductive signature. -/
structure CWCellSkeleton where
  complexName : String
  zeroCellStrata : Nat
  attachingCells : List CWCellSpec
  deriving DecidableEq, Repr

private def compileCtors : List CtorSpec → List CWCellSpec
  | [] => []
  | c :: cs =>
      { cellLabel := c.ctorName
        boundaryDim := c.premiseCount
        codomainStratum := c.targetIndex
        coherenceTwoCells := c.recEquations } :: compileCtors cs

private def realizeCells : List CWCellSpec → List CtorSpec
  | [] => []
  | c :: cs =>
      { ctorName := c.cellLabel
        premiseCount := c.boundaryDim
        targetIndex := c.codomainStratum
        recEquations := c.coherenceTwoCells } :: realizeCells cs

/-- Compile a dependent `InductiveSpec` to its `CWCellSkeleton`. -/
def compileToCW (spec : InductiveSpec) : CWCellSkeleton where
  complexName := spec.typeName
  zeroCellStrata := spec.indexArity
  attachingCells := compileCtors spec.constructors

/-- Realize a `CWCellSkeleton` back into a dependent `InductiveSpec`. -/
def realizeFromCW (cw : CWCellSkeleton) : InductiveSpec where
  typeName := cw.complexName
  indexArity := cw.zeroCellStrata
  constructors := realizeCells cw.attachingCells

private theorem realizeCells_compileCtors (cs : List CtorSpec) :
    realizeCells (compileCtors cs) = cs := by
  induction cs with
  | nil => rfl
  | cons c rest ih =>
    simp only [compileCtors, realizeCells, ih]

private theorem compileCtors_realizeCells (cells : List CWCellSpec) :
    compileCtors (realizeCells cells) = cells := by
  induction cells with
  | nil => rfl
  | cons c rest ih =>
    simp only [realizeCells, compileCtors, ih]

private theorem compileCtors_length (cs : List CtorSpec) :
    (compileCtors cs).length = cs.length := by
  induction cs with
  | nil => rfl
  | cons _ rest ih =>
    simp only [compileCtors, List.length_cons, ih]

/-- **Exact Round-Trip Skeleton Invariance (Inductive → CW → Inductive):**
    compiling any `InductiveSpec` to a CW skeleton and realizing it back
    recovers the exact original signature. -/
theorem realizeFromCW_compileToCW (spec : InductiveSpec) :
    realizeFromCW (compileToCW spec) = spec := by
  cases spec with
  | mk name arity ctors =>
    simp only [compileToCW, realizeFromCW, realizeCells_compileCtors]

/-- **Exact Round-Trip Skeleton Invariance (CW → Inductive → CW):**
    realizing any `CWCellSkeleton` and recompiling recovers the exact skeleton. -/
theorem compileToCW_realizeFromCW (cw : CWCellSkeleton) :
    compileToCW (realizeFromCW cw) = cw := by
  cases cw with
  | mk name strata cells =>
    simp only [realizeFromCW, compileToCW, compileCtors_realizeCells]

/-- **Cell-Count Preservation:** compilation preserves exact constructor-to-cell
    cardinality. -/
theorem compileToCW_cell_count (spec : InductiveSpec) :
    (compileToCW spec).attachingCells.length = spec.constructors.length :=
  compileCtors_length spec.constructors

/-! ## 2. Protected Forman-Morse Unimodular Collapses & Euler Characteristic -/

/-- Remove the first occurrence of `target` from a finite cell list. -/
def removeFirst {α : Type u} [DecidableEq α] (target : α) : List α → List α
  | [] => []
  | x :: xs => if x = target then xs else x :: removeFirst target xs

theorem length_removeFirst_of_mem {α : Type u} [DecidableEq α]
    (target : α) (xs : List α) (hMem : target ∈ xs) :
    (removeFirst target xs).length + 1 = xs.length := by
  induction xs with
  | nil => cases hMem
  | cons x rest ih =>
    unfold removeFirst
    by_cases hEq : x = target
    · rw [ite_eq_left hEq]
      rfl
    · rw [ite_eq_right hEq]
      simp only [List.length_cons]
      have hRest : target ∈ rest := by
        cases hMem with
        | head => exact absurd rfl hEq
        | tail _ h => exact h
      have hLen := ih hRest
      omega

theorem mem_removeFirst_of_ne {α : Type u} [DecidableEq α]
    (target y : α) (xs : List α) (hNe : y ≠ target) (hMem : y ∈ xs) :
    y ∈ removeFirst target xs := by
  induction xs with
  | nil => cases hMem
  | cons x rest ih =>
    unfold removeFirst
    by_cases hEq : x = target
    · rw [ite_eq_left hEq]
      cases hMem with
      | head => exact absurd hEq hNe
      | tail _ h => exact h
    · rw [ite_eq_right hEq]
      cases hMem with
      | head => exact List.Mem.head _
      | tail _ h => exact List.Mem.tail x (ih h)

/-- Finite 2-dimensional CW complex state storing its 0-, 1-, and 2-cells. -/
structure CWComplexState (CellId : Type u) where
  cells0 : List CellId
  cells1 : List CellId
  cells2 : List CellId

/-- Exact integer Euler characteristic `χ(X) = |C₀| - |C₁| + |C₂|`. -/
def EulerCharacteristic {CellId : Type u}
    (X : CWComplexState CellId) : Int :=
  (X.cells0.length : Int) - (X.cells1.length : Int) + (X.cells2.length : Int)

/-- Alias projection for dot-notation access to `EulerCharacteristic`. -/
def CWComplexState.eulerCharacteristic {CellId : Type u}
    (X : CWComplexState CellId) : Int :=
  EulerCharacteristic X

/-- Predicate stating that cell `c` is present in some dimension of `X`. -/
def CWComplexState.containsCell {CellId : Type u}
    (X : CWComplexState CellId) (c : CellId) : Prop :=
  c ∈ X.cells0 ∨ c ∈ X.cells1 ∨ c ∈ X.cells2

/-- Elementary collapse pair type inside a 2-complex. -/
inductive CollapseKind : Type where
  | edgeVertex
  | faceEdge
  deriving DecidableEq, Repr

/-- **Protected Forman-Morse Unimodular Collapse Pair:** an adjacent `(d, d+1)`
    pair with unimodular incidence `±1` that is strictly disjoint from the
    protected witness set `protectedSet`. -/
structure ProtectedCollapsePair {CellId : Type u}
    (X : CWComplexState CellId) (protectedSet : CellId → Prop) where
  kind : CollapseKind
  lowerCell : CellId
  upperCell : CellId
  incidence : Int
  is_unimodular : incidence = 1 ∨ incidence = -1
  lower_unprotected : ¬ protectedSet lowerCell
  upper_unprotected : ¬ protectedSet upperCell
  cells_present :
    match kind with
    | .edgeVertex => lowerCell ∈ X.cells0 ∧ upperCell ∈ X.cells1
    | .faceEdge => lowerCell ∈ X.cells1 ∧ upperCell ∈ X.cells2

/-- Apply one Protected Forman-Morse unimodular collapse to `X`. -/
def applyProtectedCollapse {CellId : Type u} [DecidableEq CellId]
    (X : CWComplexState CellId) {protectedSet : CellId → Prop}
    (p : ProtectedCollapsePair X protectedSet) : CWComplexState CellId :=
  match p.kind with
  | .edgeVertex =>
      { cells0 := removeFirst p.lowerCell X.cells0
        cells1 := removeFirst p.upperCell X.cells1
        cells2 := X.cells2 }
  | .faceEdge =>
      { cells0 := X.cells0
        cells1 := removeFirst p.lowerCell X.cells1
        cells2 := removeFirst p.upperCell X.cells2 }

/-- **Single-Step Euler Characteristic Invariance:** every Protected
    Forman-Morse unimodular collapse preserves `χ(X) = |C₀| - |C₁| + |C₂|`. -/
theorem protectedCollapse_preserves_euler {CellId : Type u} [DecidableEq CellId]
    (X : CWComplexState CellId) {protectedSet : CellId → Prop}
    (p : ProtectedCollapsePair X protectedSet) :
    (applyProtectedCollapse X p).eulerCharacteristic = X.eulerCharacteristic := by
  cases p with
  | mk kind low up inc hUni hLowUnp hUpUnp hPres =>
    cases kind with
    | edgeVertex =>
      simp only [applyProtectedCollapse, CWComplexState.eulerCharacteristic, EulerCharacteristic]
      have h0 : (removeFirst low X.cells0).length + 1 = X.cells0.length :=
        length_removeFirst_of_mem low X.cells0 hPres.1
      have h1 : (removeFirst up X.cells1).length + 1 = X.cells1.length :=
        length_removeFirst_of_mem up X.cells1 hPres.2
      rw [← h0, ← h1]
      omega
    | faceEdge =>
      simp only [applyProtectedCollapse, CWComplexState.eulerCharacteristic, EulerCharacteristic]
      have h1 : (removeFirst low X.cells1).length + 1 = X.cells1.length :=
        length_removeFirst_of_mem low X.cells1 hPres.1
      have h2 : (removeFirst up X.cells2).length + 1 = X.cells2.length :=
        length_removeFirst_of_mem up X.cells2 hPres.2
      rw [← h1, ← h2]
      omega

/-- **Single-Step Protection Invariance:** a Protected Forman-Morse collapse
    NEVER deletes any cell belonging to `protectedSet`. -/
theorem protectedCollapse_preserves_protected {CellId : Type u} [DecidableEq CellId]
    (X : CWComplexState CellId) {protectedSet : CellId → Prop}
    (p : ProtectedCollapsePair X protectedSet)
    (c : CellId) (hProt : protectedSet c) (hIn : X.containsCell c) :
    (applyProtectedCollapse X p).containsCell c := by
  cases p with
  | mk kind low up inc hUni hLowUnp hUpUnp hPres =>
    have hNeLow : c ≠ low := fun hEq => hLowUnp (hEq ▸ hProt)
    have hNeUp : c ≠ up := fun hEq => hUpUnp (hEq ▸ hProt)
    cases kind with
    | edgeVertex =>
      simp only [applyProtectedCollapse, CWComplexState.containsCell] at *
      cases hIn with
      | inl h0 => exact Or.inl (mem_removeFirst_of_ne low c X.cells0 hNeLow h0)
      | inr h12 =>
        cases h12 with
        | inl h1 => exact Or.inr (Or.inl (mem_removeFirst_of_ne up c X.cells1 hNeUp h1))
        | inr h2 => exact Or.inr (Or.inr h2)
    | faceEdge =>
      simp only [applyProtectedCollapse, CWComplexState.containsCell] at *
      cases hIn with
      | inl h0 => exact Or.inl h0
      | inr h12 =>
        cases h12 with
        | inl h1 => exact Or.inr (Or.inl (mem_removeFirst_of_ne low c X.cells1 hNeLow h1))
        | inr h2 => exact Or.inr (Or.inr (mem_removeFirst_of_ne up c X.cells2 hNeUp h2))

/-- Finite sequence (chain) of Protected Forman-Morse collapses. -/
inductive ProtectedCollapseChain {CellId : Type u} [DecidableEq CellId]
    (protectedSet : CellId → Prop) :
    CWComplexState CellId → CWComplexState CellId → Prop where
  | refl (X : CWComplexState CellId) : ProtectedCollapseChain protectedSet X X
  | step {X Y Z : CWComplexState CellId}
      (p : ProtectedCollapsePair X protectedSet)
      (hEq : Y = applyProtectedCollapse X p)
      (hRest : ProtectedCollapseChain protectedSet Y Z) :
      ProtectedCollapseChain protectedSet X Z

/-- **Iterated Euler Characteristic Invariance:** any finite chain of Protected
    Forman-Morse collapses preserves `χ(X)` exactly. -/
theorem iterated_protectedCollapse_preserves_euler {CellId : Type u} [DecidableEq CellId]
    {protectedSet : CellId → Prop} {X Z : CWComplexState CellId}
    (hChain : ProtectedCollapseChain protectedSet X Z) :
    Z.eulerCharacteristic = X.eulerCharacteristic := by
  induction hChain with
  | refl _ => rfl
  | step p hEq _ ih =>
    rw [ih, hEq, protectedCollapse_preserves_euler]

/-- **Iterated Protection Invariance:** no cell in `protectedSet` is ever
    deleted along any finite sequence of Protected Forman-Morse collapses. -/
theorem iterated_protectedCollapse_preserves_protected {CellId : Type u} [DecidableEq CellId]
    {protectedSet : CellId → Prop} {X Z : CWComplexState CellId}
    (hChain : ProtectedCollapseChain protectedSet X Z)
    (c : CellId) (hProt : protectedSet c) (hIn : X.containsCell c) :
    Z.containsCell c := by
  induction hChain with
  | refl _ => exact hIn
  | step p hEq _ ih =>
    apply ih
    rw [hEq]
    exact protectedCollapse_preserves_protected _ p c hProt hIn

/-! ## 3. `CF-CBRG` vs. `CS-CW-AGG` (Silence Guards / Negative Application Conditions) -/

/-- Context-Free Cell-Boundary Replacement Grammar (`CF-CBRG`) production rule:
    unconditionally enables attaching `produced` whenever `trigger` is active. -/
structure CFCBRGRule (Tag : Type u) where
  trigger : Tag
  produced : Tag
  deriving DecidableEq, Repr

/-- Context-Sensitive Attributed CW-Graph Grammar (`CS-CW-AGG`) production rule
    carrying a Negative Application Condition (`forbidden` silence guard). -/
structure CSCWAGGRule (Tag : Type u) where
  trigger : Tag
  produced : Tag
  forbidden : List Tag
  deriving DecidableEq, Repr

/-- A `CF-CBRG` grammar over cell tags `Tag`. -/
structure CFCBRGGrammar (Tag : Type u) where
  rules : List (CFCBRGRule Tag)

/-- A `CS-CW-AGG` grammar over cell tags `Tag`. -/
structure CSCWAGGGrammar (Tag : Type u) where
  rules : List (CSCWAGGRule Tag)

/-- Unified CW cell grammar sum type separating context-free (`CF-CBRG`) from
    context-sensitive silence-guarded (`CS-CW-AGG`) grammars. -/
inductive CWCellGrammar (Tag : Type u) : Type u where
  | cfCBRG (grammar : CFCBRGGrammar Tag) : CWCellGrammar Tag
  | csCWAGG (grammar : CSCWAGGGrammar Tag) : CWCellGrammar Tag

/-- Active-cell configuration over cell tags `Tag`. -/
abbrev CWConfig (Tag : Type u) := Tag → Bool

/-- Whether a `CF-CBRG` rule is enabled on configuration `cfg` to produce `t`. -/
def CFCBRGRule.enabled {Tag : Type u} (r : CFCBRGRule Tag)
    (cfg : CWConfig Tag) (t : Tag) : Prop :=
  cfg r.trigger = true ∧ r.produced = t

/-- Whether a `CS-CW-AGG` rule is enabled on configuration `cfg` to produce `t`:
    requires `trigger` active AND every forbidden silence-guard tag absent. -/
def CSCWAGGRule.enabled {Tag : Type u} (r : CSCWAGGRule Tag)
    (cfg : CWConfig Tag) (t : Tag) : Prop :=
  cfg r.trigger = true ∧ (∀ f : Tag, f ∈ r.forbidden → cfg f = false) ∧ r.produced = t

/-- Production relation enabled by a `CF-CBRG` grammar. -/
def CFCBRGGrammar.enabled {Tag : Type u} (G : CFCBRGGrammar Tag)
    (cfg : CWConfig Tag) (t : Tag) : Prop :=
  ∃ r : CFCBRGRule Tag, r ∈ G.rules ∧ r.enabled cfg t

/-- Production relation enabled by a `CS-CW-AGG` grammar. -/
def CSCWAGGGrammar.enabled {Tag : Type u} (G : CSCWAGGGrammar Tag)
    (cfg : CWConfig Tag) (t : Tag) : Prop :=
  ∃ r : CSCWAGGRule Tag, r ∈ G.rules ∧ r.enabled cfg t

/-- Faithful embedding of a `CF-CBRG` rule into `CS-CW-AGG` with empty NAC. -/
def embedRuleCFtoCS {Tag : Type u} (r : CFCBRGRule Tag) : CSCWAGGRule Tag where
  trigger := r.trigger
  produced := r.produced
  forbidden := []

private def embedRuleList {Tag : Type u} : List (CFCBRGRule Tag) → List (CSCWAGGRule Tag)
  | [] => []
  | r :: rs => embedRuleCFtoCS r :: embedRuleList rs

/-- Faithful embedding `CF-CBRG ↪ CS-CW-AGG`. -/
def embedCFtoCS {Tag : Type u} (G : CFCBRGGrammar Tag) : CSCWAGGGrammar Tag where
  rules := embedRuleList G.rules

private theorem mem_embedRuleList_iff {Tag : Type u}
    (rs : List (CFCBRGRule Tag)) (csRule : CSCWAGGRule Tag) :
    csRule ∈ embedRuleList rs ↔ ∃ r : CFCBRGRule Tag, r ∈ rs ∧ embedRuleCFtoCS r = csRule := by
  induction rs with
  | nil =>
    constructor
    · intro h; cases h
    · intro ⟨_, hIn, _⟩; cases hIn
  | cons r rest ih =>
    constructor
    · intro hMem
      cases hMem with
      | head => exact ⟨r, List.Mem.head rest, rfl⟩
      | tail _ hTail =>
        have ⟨r', hr', hEq⟩ := ih.mp hTail
        exact ⟨r', List.Mem.tail r hr', hEq⟩
    · intro ⟨r', hIn, hEq⟩
      cases hIn with
      | head =>
        rw [← hEq]
        exact List.Mem.head _
      | tail _ hTail =>
        exact List.Mem.tail _ (ih.mpr ⟨r', hTail, hEq⟩)

/-- **Expressivity Containment (`CF-CBRG ⊆ CS-CW-AGG`):** every `CF-CBRG`
    grammar embeds faithfully into `CS-CW-AGG` with identical enabled
    productions on every configuration. -/
theorem cf_cbrg_contained_in_cs_cw_agg {Tag : Type u}
    (G : CFCBRGGrammar Tag) (cfg : CWConfig Tag) (t : Tag) :
    G.enabled cfg t ↔ (embedCFtoCS G).enabled cfg t := by
  constructor
  · intro ⟨r, hrMem, hEn⟩
    refine ⟨embedRuleCFtoCS r, (mem_embedRuleList_iff G.rules _).mpr ⟨r, hrMem, rfl⟩, ?_⟩
    refine ⟨hEn.1, ?_, hEn.2⟩
    intro _ hF
    cases hF
  · intro ⟨csRule, hMem, hEn⟩
    have ⟨r, hrMem, hEq⟩ := (mem_embedRuleList_iff G.rules csRule).mp hMem
    have hTrig : cfg csRule.trigger = true := hEn.1
    have hProd : csRule.produced = t := hEn.2.2
    rw [← hEq] at hTrig hProd
    exact ⟨r, hrMem, hTrig, hProd⟩

/-- **Context-Free Monotonicity Lemma:** enlarging a configuration never
    disables an already-enabled `CF-CBRG` production. -/
theorem cf_cbrg_enabled_monotone {Tag : Type u}
    (G : CFCBRGGrammar Tag) {cfg₁ cfg₂ : CWConfig Tag}
    (hSub : ∀ x : Tag, cfg₁ x = true → cfg₂ x = true) {t : Tag}
    (hEn : G.enabled cfg₁ t) :
    G.enabled cfg₂ t := by
  have ⟨r, hrMem, hR⟩ := hEn
  exact ⟨r, hrMem, hSub r.trigger hR.1, hR.2⟩

/-! ### Concrete Witness of Strict Expressivity Containment (`CF-CBRG ⊂ CS-CW-AGG`) -/

inductive GuardedTag : Type where
  | seed
  | silenceBlocker
  | target
  deriving DecidableEq, Repr

/-- Concrete `CS-CW-AGG` grammar attaching `target` from `seed` ONLY when
    `silenceBlocker` is absent (Negative Application Condition). -/
def silenceGuardedGrammar : CSCWAGGGrammar GuardedTag where
  rules := [{ trigger := .seed, produced := .target, forbidden := [.silenceBlocker] }]

def cleanConfig : CWConfig GuardedTag
  | .seed => true
  | .silenceBlocker => false
  | .target => false

def silencedConfig : CWConfig GuardedTag
  | .seed => true
  | .silenceBlocker => true
  | .target => false

/-- **Strict Expressivity Separation Theorem (`CF-CBRG ⊊ CS-CW-AGG`):**
    `silenceGuardedGrammar` enables `target` on `cleanConfig` and blocks it on
    `silencedConfig`, so NO `CF-CBRG` grammar can realize the same production
    relation. -/
theorem strict_expressivity_cs_over_cf :
    silenceGuardedGrammar.enabled cleanConfig .target ∧
    ¬ silenceGuardedGrammar.enabled silencedConfig .target ∧
    ¬ ∃ G : CFCBRGGrammar GuardedTag,
        ∀ (cfg : CWConfig GuardedTag) (t : GuardedTag),
          G.enabled cfg t ↔ silenceGuardedGrammar.enabled cfg t := by
  have hClean : silenceGuardedGrammar.enabled cleanConfig .target := by
    refine ⟨{ trigger := .seed, produced := .target, forbidden := [.silenceBlocker] },
      List.Mem.head _, rfl, ?_, rfl⟩
    intro f hf
    cases hf with
    | head => rfl
    | tail _ hNil => cases hNil
  have hBlocked : ¬ silenceGuardedGrammar.enabled silencedConfig .target := by
    intro ⟨r, hrMem, hEn⟩
    cases hrMem with
    | head =>
      have hFalse : silencedConfig .silenceBlocker = false :=
        hEn.2.1 .silenceBlocker (List.Mem.head _)
      exact Bool.noConfusion hFalse
    | tail _ hNil => cases hNil
  refine ⟨hClean, hBlocked, ?_⟩
  intro ⟨G, hEquiv⟩
  have hSub : ∀ x : GuardedTag, cleanConfig x = true → silencedConfig x = true := by
    intro x hx
    cases x <;> simp [cleanConfig, silencedConfig] at hx ⊢
  have hGClean : G.enabled cleanConfig .target := (hEquiv cleanConfig .target).mpr hClean
  have hGSil : G.enabled silencedConfig .target := cf_cbrg_enabled_monotone G hSub hGClean
  exact hBlocked ((hEquiv silencedConfig .target).mp hGSil)

end Noetarium.Grammar

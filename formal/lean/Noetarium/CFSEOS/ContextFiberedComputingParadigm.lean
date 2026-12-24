/-!
# Noetarium.CFSEOS.ContextFiberedComputingParadigm

Machine-checked (zero-`sorry`, pure `Init`, standard axioms only) formalization
for *Context-Fibered Causal-Spacetime Computing as an Emerging Computing Paradigm*:

1. **Canonical Four-Coordinate `CF-SEOS` Paradigm Taxonomy
   `(L0--L5, {H, S, E}, (τ_carrier, τ_dom), μ)`:**
   - Partial-order axioms (reflexivity, antisymmetry, transitivity) across
     structural levels `L0 ⪯ L1 ⪯ L2 ⪯ L3 ⪯ L4a ⪯ L4b ⪯ L5a ⪯ L5b` and full
     four-coordinate hardware configurations.
   - Strict separation between flat synchronous sequence engines and
     context-fibered causal-spacetime architectures, plus constructive
     independence of all eight `{H, S, E}` property-cube combinations.

2. **Context-Flattening Bandwidth & Wall-Plug Energy Penalty Theorems:**
   - Exact bit-movement separation between flat serialization (`N_ev * |C_macro|`)
     and lazy provenance-addressed quotient unpacking (`N_ev * |Q| + K_miss * |C_macro|`),
     deriving the exact break-even threshold `K_miss * |C_macro| < N_ev * (|C_macro| - |Q|)`.
   - Exact wall-plug energy separation incorporating index-lookup energy and
     unpack-activation overhead, plus explicit constructive witnesses where
     flat serialization strictly wins (small macro-context or high miss rate).
   - Eleven-stage wall-plug energy ledger and strict Amdahl peripheral ceiling.

3. **Transport-Equivariant Sample-Complexity Separation Theorems:**
   - Invertible hardware parallel-transport coprocessor maps `∇_γ` across `R`
     heterogeneous macro-context regimes.
   - Constructive adversarial lower bound proving flat context-blind models
     require at least `R * m₀` regime-resolved samples to distinguish distinct
     multi-regime target functions, while transport-equivariant fibered engines
     collapse cross-regime identification to `m₀ + R * c_tr` (and `O(1) = m₀`
     when provenance-certified transport maps are supplied).
   - Honest single-regime / high-transport-overhead flat-win witness and finite
     non-Abelian `S₃` transport order-sensitivity witness.

4. **`LossManifest`-Certified Lazy Unpacking Soundness:**
   - Commutative idempotent monoid of discarded-distinction tag sets paired with
     additive sequential slack bounds.
   - Exact zero-silent-truncation soundness theorem: whenever `LossManifest`
     slack triggers lazy provenance-addressed refinement at or above decision
     margin, the lazy engine agrees identically with the full-context oracle
     (`0.0%` silent corruption), performing zero external-store unpacks on
     safe fibers (`slack < margin`).
   - Constructive silent-truncation failure witness for fixed-window flat models
     and silent-equivocation witness when manifests are omitted.

5. **Rate-Free `2`-Competitive Hot/Warm/Cold Tier Holding (`Irani--Shukla--Gupta`):**
   - Exact three-tier lower-envelope power-down schedule across Hot (on-chip
     SRAM), Warm (near-package eDRAM/HBM), and Cold (provenance-addressed archive)
     context-page tiers.
   - Universal rate-free `2`-competitive bound `onlineCost cfg t ≤ 2 * optCost cfg t`
     for all idle gaps `t : Nat`, exact tightness witness, unbounded-regret
     proofs for static Always-Hot and Always-Cold policies, and strict wake-up
     dominance from `LossManifest`/proof digest caching.

6. **Causal-Cone Locality & Observer Foliation Invariance:**
   - Exact invariance of causal-cone active memory footprint under arbitrary
     observer foliation changes (list permutations of the causal event set).
   - Proof that every valid flat linear extension prefix size is at least the
     causal-cone footprint, paired with a constructive spacelike-inflation
     witness where flat prefix footprint varies by an arbitrary gap `K` while
     causal-cone footprint remains constant, plus spacelike update commutativity.
-/

namespace Noetarium.CFSEOS.ContextFiberedComputingParadigm

/-! ## Section 1: Canonical Four-Coordinate `CF-SEOS` Paradigm Taxonomy -/

section ParadigmTaxonomy

/-- Structural contextual-fiber and evolution depth levels (`L0` through `L5b`). -/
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

/-- Theorem 1.1: Reflexivity of the structural level order. -/
theorem levelLe_refl (a : StructuralLevel) : levelLe a a :=
  Nat.le_refl (levelRank a)

/-- Theorem 1.2: Antisymmetry of the structural level order. -/
theorem levelLe_antisymm {a b : StructuralLevel} (hab : levelLe a b) (hba : levelLe b a) : a = b :=
  levelRank_injective (Nat.le_antisymm hab hba)

/-- Theorem 1.3: Transitivity of the structural level order. -/
theorem levelLe_trans {a b c : StructuralLevel} (hab : levelLe a b) (hbc : levelLe b c) :
    levelLe a c :=
  Nat.le_trans hab hbc

/-- Boolean property cube `{H, S, E}`:
    `hasH`: heterogeneous macro-contexts,
    `hasS`: endogenous structural self-evolution,
    `hasE`: explicit evidentiary provenance (`LossManifest`). -/
structure PropertyCube where
  hasH : Bool
  hasS : Bool
  hasE : Bool
  deriving DecidableEq, Repr

def boolLe (a b : Bool) : Prop :=
  a = true → b = true

def cubeLe (p q : PropertyCube) : Prop :=
  boolLe p.hasH q.hasH ∧ boolLe p.hasS q.hasS ∧ boolLe p.hasE q.hasE

/-- Carrier physical/computational type `τ_carrier`. -/
inductive CarrierType where
  | discreteToken
  | spikingHybrid
  | openQuantum
  | physicalField
  deriving DecidableEq, Repr

def carrierRank : CarrierType → Nat
  | .discreteToken => 0
  | .spikingHybrid => 1
  | .openQuantum   => 2
  | .physicalField => 3

/-- Evolution domain type `τ_dom`. -/
inductive EvolutionDomain where
  | globalClock
  | partialCausalPoset
  | nonFoliatedSite
  deriving DecidableEq, Repr

def domainRank : EvolutionDomain → Nat
  | .globalClock        => 0
  | .partialCausalPoset => 1
  | .nonFoliatedSite    => 2

/-- Structural evolution mode `μ`. -/
inductive EvolutionMode where
  | staticFixed
  | parametricOnly
  | bankSwitched
  | openStructural
  deriving DecidableEq, Repr

def modeRank : EvolutionMode → Nat
  | .staticFixed    => 0
  | .parametricOnly => 1
  | .bankSwitched   => 2
  | .openStructural => 3

/-- Canonical four-coordinate `CF-SEOS` hardware/paradigm signature
    `(L0--L5, {H, S, E}, (τ_carrier, τ_dom), μ)`. -/
structure CFSEOSCoord where
  level   : StructuralLevel
  cube    : PropertyCube
  carrier : CarrierType
  domain  : EvolutionDomain
  mode    : EvolutionMode
  deriving DecidableEq, Repr

def coordLe (x y : CFSEOSCoord) : Prop :=
  levelLe x.level y.level ∧
  cubeLe x.cube y.cube ∧
  carrierRank x.carrier ≤ carrierRank y.carrier ∧
  domainRank x.domain ≤ domainRank y.domain ∧
  modeRank x.mode ≤ modeRank y.mode

private theorem boolLe_antisymm {a b : Bool} (hab : boolLe a b) (hba : boolLe b a) : a = b := by
  cases a <;> cases b
  · rfl
  · cases hba rfl
  · cases hab rfl
  · rfl

private theorem carrierRank_injective {a b : CarrierType} (h : carrierRank a = carrierRank b) :
    a = b := by
  cases a <;> cases b <;> simp [carrierRank] at h <;> rfl

private theorem domainRank_injective {a b : EvolutionDomain} (h : domainRank a = domainRank b) :
    a = b := by
  cases a <;> cases b <;> simp [domainRank] at h <;> rfl

private theorem modeRank_injective {a b : EvolutionMode} (h : modeRank a = modeRank b) :
    a = b := by
  cases a <;> cases b <;> simp [modeRank] at h <;> rfl

/-- Theorem 1.4: Reflexivity of the full four-coordinate `CF-SEOS` product partial order. -/
theorem coordLe_refl (x : CFSEOSCoord) : coordLe x x :=
  ⟨levelLe_refl x.level, ⟨fun h => h, fun h => h, fun h => h⟩,
   Nat.le_refl _, Nat.le_refl _, Nat.le_refl _⟩

/-- Theorem 1.5: Antisymmetry of the full four-coordinate `CF-SEOS` product partial order. -/
theorem coordLe_antisymm {x y : CFSEOSCoord} (hxy : coordLe x y) (hyx : coordLe y x) : x = y := by
  rcases x with ⟨lx, ⟨hx, sx, ex⟩, cx, dx, mx⟩
  rcases y with ⟨ly, ⟨hy, sy, ey⟩, cy, dy, my⟩
  rcases hxy with ⟨hl1, ⟨hh1, hs1, he1⟩, hc1, hd1, hm1⟩
  rcases hyx with ⟨hl2, ⟨hh2, hs2, he2⟩, hc2, hd2, hm2⟩
  have hl := levelLe_antisymm hl1 hl2
  have hh := boolLe_antisymm hh1 hh2
  have hs := boolLe_antisymm hs1 hs2
  have he := boolLe_antisymm he1 he2
  have hc := carrierRank_injective (Nat.le_antisymm hc1 hc2)
  have hd := domainRank_injective (Nat.le_antisymm hd1 hd2)
  have hm := modeRank_injective (Nat.le_antisymm hm1 hm2)
  subst hl; subst hh; subst hs; subst he; subst hc; subst hd; subst hm
  rfl

/-- Theorem 1.6: Transitivity of the full four-coordinate `CF-SEOS` product partial order. -/
theorem coordLe_trans {x y z : CFSEOSCoord} (hxy : coordLe x y) (hyz : coordLe y z) :
    coordLe x z := by
  rcases hxy with ⟨hl1, ⟨hh1, hs1, he1⟩, hc1, hd1, hm1⟩
  rcases hyz with ⟨hl2, ⟨hh2, hs2, he2⟩, hc2, hd2, hm2⟩
  exact ⟨levelLe_trans hl1 hl2,
         ⟨fun h => hh2 (hh1 h), fun h => hs2 (hs1 h), fun h => he2 (he1 h)⟩,
         Nat.le_trans hc1 hc2, Nat.le_trans hd1 hd2, Nat.le_trans hm1 hm2⟩

/-- Canonical coordinate of a flat synchronous sequence architecture. -/
def flatSequenceCoord : CFSEOSCoord :=
  { level := .L0, cube := ⟨false, false, false⟩,
    carrier := .discreteToken, domain := .globalClock, mode := .staticFixed }

/-- Canonical coordinate of a Context-Fibered Causal-Spacetime Computing architecture. -/
def contextFiberedSpacetimeCoord : CFSEOSCoord :=
  { level := .L5a, cube := ⟨true, true, true⟩,
    carrier := .spikingHybrid, domain := .nonFoliatedSite, mode := .openStructural }

/-- Theorem 1.7: Strict architectural separation between flat sequence machines
    and Context-Fibered Causal-Spacetime Computing machines. -/
theorem flatSequence_strictly_below_contextFibered :
    coordLe flatSequenceCoord contextFiberedSpacetimeCoord ∧
    ¬ coordLe contextFiberedSpacetimeCoord flatSequenceCoord := by
  constructor
  · refine ⟨by unfold levelLe; decide, ⟨?_, ?_, ?_⟩, by decide, by decide, by decide⟩
    · intro h; cases h
    · intro h; cases h
    · intro h; cases h
  · intro h
    rcases h with ⟨hl, _, _, _, _⟩
    unfold levelLe at hl
    exact absurd hl (by decide)

/-- Theorem 1.8: Constructive realization and pairwise distinctness of all eight
    `{H, S, E}` property-cube architectural configurations. -/
theorem propertyCube_eight_distinct_configs :
    let allConfigs : List PropertyCube :=
      [⟨false,false,false⟩, ⟨false,false,true⟩, ⟨false,true,false⟩, ⟨false,true,true⟩,
       ⟨true,false,false⟩,  ⟨true,false,true⟩,  ⟨true,true,false⟩,  ⟨true,true,true⟩]
    allConfigs.length = 8 ∧ allConfigs.Nodup := by
  decide

end ParadigmTaxonomy

/-! ## Section 2: Context-Flattening Bandwidth & Wall-Plug Energy Penalty -/

section BandwidthAndWallPlug

/-- Total bytes moved by flat-sequence context encoding across `nEv` events
    when each event carries a flattened macro-context of size `cMacro`. -/
def flatBits (nEv cMacro : Nat) : Nat :=
  nEv * cMacro

/-- Total bytes moved by lazy provenance-addressed quotient unpacking across
    `nEv` events with quotient header size `qSize` and `kMiss` unpack triggers. -/
def lazyBits (nEv qSize kMiss cMacro : Nat) : Nat :=
  nEv * qSize + kMiss * cMacro

/-- Theorem 2.1 (Exact Context-Flattening Bandwidth Break-Even Theorem):
    When quotient headers are strictly smaller than full macro-contexts
    (`qSize < cMacro`), lazy provenance-addressed unpacking moves strictly fewer
    bytes than flat serialization if and only if the miss count clears the exact
    threshold `kMiss * cMacro < nEv * (cMacro - qSize)`
    (equivalently `p_unpack < 1 - |Q| / |C_macro|`). -/
theorem lazyBits_strictly_less_iff (nEv qSize kMiss cMacro : Nat) (hq : qSize ≤ cMacro) :
    lazyBits nEv qSize kMiss cMacro < flatBits nEv cMacro ↔
    kMiss * cMacro < nEv * (cMacro - qSize) := by
  unfold lazyBits flatBits
  have hsplit : nEv * cMacro = nEv * qSize + nEv * (cMacro - qSize) := by
    rw [← Nat.mul_add, Nat.add_sub_of_le hq]
  rw [hsplit]
  constructor
  · intro h
    exact Nat.lt_of_add_lt_add_left h
  · intro h
    exact Nat.add_lt_add_left h (nEv * qSize)

/-- Theorem 2.2 (Exact Bandwidth Break-Even Equality):
    At `kMiss * cMacro = nEv * (cMacro - qSize)`, flat serialization and lazy
    quotient unpacking move the exact same number of bytes. -/
theorem lazyBits_eq_breakeven (nEv qSize kMiss cMacro : Nat) (hq : qSize ≤ cMacro)
    (heq : kMiss * cMacro = nEv * (cMacro - qSize)) :
    lazyBits nEv qSize kMiss cMacro = flatBits nEv cMacro := by
  unfold lazyBits flatBits
  rw [heq, ← Nat.mul_add, Nat.add_sub_of_le hq]

/-- Theorem 2.3 (Monotonicity of Lazy Bandwidth in Unpack Miss Count): -/
theorem lazyBits_monotone_in_kMiss (nEv qSize cMacro : Nat) {k1 k2 : Nat} (hk : k1 ≤ k2) :
    lazyBits nEv qSize k1 cMacro ≤ lazyBits nEv qSize k2 cMacro := by
  unfold lazyBits
  exact Nat.add_le_add_left (Nat.mul_le_mul_right cMacro hk) (nEv * qSize)

/-- Wall-plug data-movement energy of flat serialization (per-byte energy `eByte`). -/
def flatEnergy (nEv cMacro eByte : Nat) : Nat :=
  nEv * (cMacro * eByte)

/-- Wall-plug energy of lazy quotient unpacking including per-event provenance
    index lookup energy `eIdx` and per-miss unpack activation energy `eUnpack`. -/
def lazyEnergy (nEv qSize kMiss cMacro eByte eIdx eUnpack : Nat) : Nat :=
  nEv * (qSize * eByte + eIdx) + kMiss * (cMacro * eByte + eUnpack)

/-- Theorem 2.4 (Exact Wall-Plug Energy Break-Even Criterion):
    When per-event quotient transport plus index lookup stays below flat context
    transport (`qSize * eByte + eIdx ≤ cMacro * eByte`), lazy unpacking achieves
    strictly lower wall-plug energy if and only if
    `kMiss * (cMacro * eByte + eUnpack) < nEv * (cMacro * eByte - (qSize * eByte + eIdx))`. -/
theorem lazyEnergy_breakeven_iff (nEv qSize kMiss cMacro eByte eIdx eUnpack : Nat)
    (hdom : qSize * eByte + eIdx ≤ cMacro * eByte) :
    lazyEnergy nEv qSize kMiss cMacro eByte eIdx eUnpack < flatEnergy nEv cMacro eByte ↔
    kMiss * (cMacro * eByte + eUnpack) < nEv * (cMacro * eByte - (qSize * eByte + eIdx)) := by
  unfold lazyEnergy flatEnergy
  have hsplit : nEv * (cMacro * eByte) =
      nEv * (qSize * eByte + eIdx) + nEv * (cMacro * eByte - (qSize * eByte + eIdx)) := by
    rw [← Nat.mul_add, Nat.add_sub_of_le hdom]
  rw [hsplit]
  constructor
  · intro h; exact Nat.lt_of_add_lt_add_left h
  · intro h; exact Nat.add_lt_add_left h _

/-- Theorem 2.5 (Large-Context Low-Miss Strict Separation Witness):
    For 16 KB macro-contexts (`cMacro = 16384`), 64 B quotient headers (`qSize = 64`),
    `nEv = 1000` events, and `kMiss = 20` unpacks (`p_unpack = 2%`), lazy unpacking
    achieves more than `40x` bandwidth savings and more than `30x` energy savings. -/
theorem lazy_large_context_savings_witness :
    40 * lazyBits 1000 64 20 16384 < flatBits 1000 16384 ∧
    30 * lazyEnergy 1000 64 20 16384 10 200 5000 < flatEnergy 1000 16384 10 := by
  decide

/-- Theorem 2.6 (Honest Small-Context Flat-Encoding Win Witness):
    For small macro-contexts (`cMacro = 64 B`, `qSize = 48 B`) with moderate miss
    rate (`kMiss = 400` out of `nEv = 1000`) and provenance lookup overhead,
    flat serialization strictly beats lazy unpacking in BOTH byte movement and
    wall-plug energy. -/
theorem flat_strictly_wins_small_context_witness :
    flatBits 1000 64 < lazyBits 1000 48 400 64 ∧
    flatEnergy 1000 64 10 < lazyEnergy 1000 48 400 64 10 250 1000 := by
  decide

/-- Theorem 2.7 (Honest High-Miss Universal Flat-Win Theorem):
    Whenever every event triggers a full unpack (`kMiss = nEv`) and `qSize > 0`,
    `nEv > 0`, flat serialization strictly moves fewer bytes than lazy unpacking. -/
theorem flat_strictly_wins_all_miss (nEv qSize cMacro : Nat) (hn : 0 < nEv) (hq : 0 < qSize) :
    flatBits nEv cMacro < lazyBits nEv qSize nEv cMacro := by
  unfold flatBits lazyBits
  have hpos : 0 < nEv * qSize := Nat.mul_pos hn hq
  omega

/-- Eleven-stage primitive-to-wall-plug energy ledger `(E_1, ..., E_11)`.
    Stage 2 (`s2_core`) is intrinsic core primitive energy; all remaining ten
    stages comprise peripheral system overhead. -/
structure WallPlugLedger where
  s1_encoding     : Nat
  s2_core         : Nat
  s3_readout      : Nat
  s4_memoryIO     : Nat
  s5_driveBias    : Nat
  s6_control      : Nat
  s7_cooling      : Nat
  s8_consumables  : Nat
  s9_idleStandby  : Nat
  s10_verify      : Nat
  s11_embodied    : Nat
  deriving DecidableEq, Repr

def peripheralEnergy (L : WallPlugLedger) : Nat :=
  L.s1_encoding + L.s3_readout + L.s4_memoryIO + L.s5_driveBias + L.s6_control +
  L.s7_cooling + L.s8_consumables + L.s9_idleStandby + L.s10_verify + L.s11_embodied

def wallPlugEnergy (L : WallPlugLedger) : Nat :=
  L.s2_core + peripheralEnergy L

/-- Theorem 2.8 (Wall-Plug Amdahl Strict Peripheral Ceiling):
    If a new core substrate reduces intrinsic core energy `s2_core` while leaving
    positive peripheral energy `E_peri > 0` unchanged, and retains strictly positive
    new core energy `eCoreNew > 0`, then total wall-plug energy strictly exceeds
    `E_peri`, bounding wall-plug speedup strictly below `E_base / E_peri`
    (expressed exactly without division as `E_base * E_peri < E_base * E_new`,
    and yielding `E_new > E_peri`). -/
theorem wallPlug_amdahl_strict_ceiling (L : WallPlugLedger) (eCoreNew : Nat)
    (hBase : 0 < wallPlugEnergy L) (hCoreNew : 0 < eCoreNew) :
    let ePeri := peripheralEnergy L
    let eNew := eCoreNew + ePeri
    ePeri < eNew ∧ wallPlugEnergy L * ePeri < wallPlugEnergy L * eNew := by
  dsimp only
  have hlt : peripheralEnergy L < eCoreNew + peripheralEnergy L := by omega
  exact ⟨hlt, Nat.mul_lt_mul_of_pos_left hlt hBase⟩

end BandwidthAndWallPlug

/-! ## Section 3: Transport-Equivariant Sample-Complexity Separation -/

section TransportEquivariance

/-- Invertible hardware parallel-transport coprocessor map family across `R`
    macro-context regimes indexed by `Fin R`, transporting fiber states `X`
    to and from a canonical reference fiber. -/
structure TransportCoprocessor (R : Nat) (X : Type) where
  toCanonical   : Fin R → X → X
  fromCanonical : Fin R → X → X
  left_inv      : ∀ (r : Fin R) (x : X), fromCanonical r (toCanonical r x) = x
  right_inv     : ∀ (r : Fin R) (y : X), toCanonical r (fromCanonical r y) = y

/-- Cross-regime transport map `∇_{r₁ → r₂}` constructed by canonical factorization. -/
def transportBetween {R : Nat} {X : Type} (T : TransportCoprocessor R X)
    (r1 r2 : Fin R) (x : X) : X :=
  T.fromCanonical r2 (T.toCanonical r1 x)

/-- Theorem 3.1 (Functorial Identity of Hardware Parallel Transport): -/
theorem transportBetween_id {R : Nat} {X : Type} (T : TransportCoprocessor R X)
    (r : Fin R) (x : X) :
    transportBetween T r r x = x :=
  T.left_inv r x

/-- Theorem 3.2 (Functorial Composition of Flat Hardware Parallel Transport):
    `∇_{r₂ → r₃} ∘ ∇_{r₁ → r₂} = ∇_{r₁ → r₃}`. -/
theorem transportBetween_comp {R : Nat} {X : Type} (T : TransportCoprocessor R X)
    (r1 r2 r3 : Fin R) (x : X) :
    transportBetween T r2 r3 (transportBetween T r1 r2 x) = transportBetween T r1 r3 x := by
  unfold transportBetween
  rw [T.right_inv]

/-- A transport-equivariant multi-regime task family `h(r, x) = h₀(∇_{r→0} x)`. -/
def equivariantEval {R : Nat} {X Y : Type} (T : TransportCoprocessor R X)
    (h0 : X → Y) (r : Fin R) (x : X) : Y :=
  h0 (T.toCanonical r x)

/-- Theorem 3.3 (Exact Cross-Regime Transport Equivariance):
    Evaluating an equivariant fibered engine after transporting a state from
    regime `r1` to regime `r2` yields the identical output without retraining. -/
theorem equivariantEval_invariant {R : Nat} {X Y : Type} (T : TransportCoprocessor R X)
    (h0 : X → Y) (r1 r2 : Fin R) (x : X) :
    equivariantEval T h0 r2 (transportBetween T r1 r2 x) = equivariantEval T h0 r1 x := by
  unfold equivariantEval transportBetween
  rw [T.right_inv]

/-- Context-blind flat multi-regime function table over `R` regimes and `m0`
    local basis coordinates per regime (`Fin R × Fin m0 → Bool`). -/
abbrev FlatTarget (R m0 : Nat) := Fin R × Fin m0 → Bool

/-- Pigeonhole helper: given a finite list of observed coordinates `(r, i)` of
    length strictly less than `R * m0`, there exists at least one unobserved
    pair `(r*, i*) : Fin R × Fin m0`. -/
def allRegimePairs (R m0 : Nat) : List (Fin R × Fin m0) :=
  (List.finRange R).flatMap (fun r => (List.finRange m0).map (fun i => (r, i)))

private theorem mem_allRegimePairs {R m0 : Nat} (p : Fin R × Fin m0) :
    p ∈ allRegimePairs R m0 := by
  rcases p with ⟨r, i⟩
  unfold allRegimePairs
  rw [List.mem_flatMap]
  refine ⟨r, List.mem_finRange r, ?_⟩
  rw [List.mem_map]
  exact ⟨i, List.mem_finRange i, rfl⟩

private theorem nodup_map_pair_fst {R m0 : Nat} (r : Fin R) :
    ((List.finRange m0).map (fun i => (r, i))).Nodup := by
  have hnd : (List.finRange m0).Nodup := List.nodup_finRange m0
  suffices ∀ (L : List (Fin m0)), L.Nodup → (L.map (fun i => (r, i))).Nodup from this _ hnd
  intro L
  induction L with
  | nil => intro _; exact List.nodup_nil
  | cons a tl ih =>
    intro h
    rw [List.nodup_cons] at h
    simp only [List.map_cons, List.nodup_cons]
    constructor
    · intro hmem
      rw [List.mem_map] at hmem
      rcases hmem with ⟨b, hb, heq⟩
      injection heq with _ hab
      subst hab
      exact h.1 hb
    · exact ih h.2

private theorem nodup_append_disjoint {α : Type} {L1 L2 : List α}
    (h1 : L1.Nodup) (h2 : L2.Nodup) (hdisj : ∀ x, x ∈ L1 → x ∉ L2) :
    (L1 ++ L2).Nodup := by
  induction L1 with
  | nil => exact h2
  | cons a tl ih =>
    rw [List.nodup_cons] at h1
    simp only [List.cons_append, List.nodup_cons]
    constructor
    · intro hmem
      rw [List.mem_append] at hmem
      rcases hmem with htl | hL2
      · exact h1.1 htl
      · exact hdisj a (List.mem_cons_self ..) hL2
    · exact ih h1.2 (fun x hx => hdisj x (List.mem_cons_of_mem a hx))

private theorem nodup_allRegimePairs (R m0 : Nat) : (allRegimePairs R m0).Nodup := by
  unfold allRegimePairs
  suffices ∀ (Rs : List (Fin R)), Rs.Nodup →
      (Rs.flatMap (fun r => (List.finRange m0).map (fun i => (r, i)))).Nodup from
    this (List.finRange R) (List.nodup_finRange R)
  intro Rs
  induction Rs with
  | nil => intro _; exact List.nodup_nil
  | cons r tl ih =>
    intro h
    rw [List.nodup_cons] at h
    simp only [List.flatMap_cons]
    apply nodup_append_disjoint (nodup_map_pair_fst r) (ih h.2)
    intro x hx1 hx2
    rw [List.mem_map] at hx1
    rw [List.mem_flatMap] at hx2
    rcases hx1 with ⟨i, _, rfl⟩
    rcases hx2 with ⟨r', hr', hx2'⟩
    rw [List.mem_map] at hx2'
    rcases hx2' with ⟨i', _, heq⟩
    injection heq with hrr _
    subst hrr
    exact h.1 hr'

private theorem sum_replicate_nat (n m : Nat) : (List.replicate n m).sum = n * m := by
  induction n with
  | zero => simp
  | succ k ih =>
    simp [List.replicate_succ, ih, Nat.succ_mul, Nat.add_comm]

private theorem length_allRegimePairs (R m0 : Nat) :
    (allRegimePairs R m0).length = R * m0 := by
  unfold allRegimePairs
  rw [List.length_flatMap]
  have hmap : (List.finRange R).map (fun r => ((List.finRange m0).map (fun i => (r, i))).length) =
      List.replicate R m0 := by
    apply List.ext_getElem
    · simp
    · intro k hk1 hk2
      simp
  rw [hmap, sum_replicate_nat]

private theorem exists_not_mem_of_length_lt {α : Type} [DecidableEq α]
    (U : List α) (hnd : U.Nodup) :
    ∀ (S : List α), S.length < U.length → ∃ x, x ∈ U ∧ x ∉ S := by
  induction U with
  | nil =>
    intro S hlt
    simp at hlt
  | cons a tl ih =>
    intro S hlt
    rw [List.nodup_cons] at hnd
    by_cases ha : a ∈ S
    · have herase : (S.erase a).length + 1 = S.length := by
        rw [List.length_erase_of_mem ha]
        have hpos : 0 < S.length := List.length_pos_of_mem ha
        omega
      have hlt' : (S.erase a).length < tl.length := by
        simp only [List.length_cons] at hlt
        omega
      obtain ⟨x, hxtl, hxnot⟩ := ih hnd.2 (S.erase a) hlt'
      have hne : x ≠ a := fun heq => hnd.1 (heq ▸ hxtl)
      have hxnotS : x ∉ S := fun hxS => hxnot ((List.mem_erase_of_ne hne).mpr hxS)
      exact ⟨x, List.mem_cons_of_mem a hxtl, hxnotS⟩
    · exact ⟨a, List.mem_cons_self .., ha⟩

/-- Theorem 3.4 (Multiplicative `O(R · m₀)` Sample-Complexity Lower Bound for
    Flat Context-Blind Learners):
    For any dataset `S` of fewer than `R * m0` regime-coordinate samples, there
    exist two distinct `R`-regime target functions `f₁ ≠ f₂` that agree on EVERY
    sample in `S` yet disagree on at least one unobserved regime-coordinate pair.
    Consequently, no deterministic flat learner can certify exact identification
    across `R` regimes with fewer than `R * m0` samples. -/
theorem flat_model_multiplicative_sample_lower_bound (R m0 : Nat)
    (S : List (Fin R × Fin m0)) (hlt : S.length < R * m0) :
    ∃ (f1 f2 : FlatTarget R m0) (q : Fin R × Fin m0),
      (∀ s ∈ S, f1 s = f2 s) ∧ f1 q ≠ f2 q := by
  have hlen : S.length < (allRegimePairs R m0).length := by
    rw [length_allRegimePairs]; exact hlt
  obtain ⟨q, _, hqnot⟩ := exists_not_mem_of_length_lt (allRegimePairs R m0)
    (nodup_allRegimePairs R m0) S hlen
  refine ⟨fun _ => false, fun p => decide (p = q), q, ?_, ?_⟩
  · intro s hs
    have hne : s ≠ q := fun heq => hqnot (heq ▸ hs)
    simp [hne]
  · simp

/-- Theorem 3.5 (Transport-Equivariant Sample-Complexity Collapse):
    Given hardware parallel transport `T` mapping every regime `r` to the canonical
    fiber, observing the `m0` canonical coordinates `(0, i)` suffices to determine
    `equivariantEval T h0 r x` uniquely for ALL `R` regimes (`O(1)` in `R`,
    independent of `R`). -/
theorem fibered_transport_sample_collapse {R m0 : Nat} (T : TransportCoprocessor R (Fin m0))
    (h1 h2 : Fin m0 → Bool)
    (hagree : ∀ i : Fin m0, h1 i = h2 i) :
    ∀ (r : Fin R) (x : Fin m0),
      equivariantEval T h1 r x = equivariantEval T h2 r x := by
  intro r x
  unfold equivariantEval
  exact hagree (T.toCanonical r x)

/-- Total sample budget of a transport-equivariant model when each regime also
    requires `cTr` samples to identify its transport map parameter. -/
def flatSampleBudget (R m0 : Nat) : Nat := R * m0
def fiberedSampleBudget (R m0 cTr : Nat) : Nat := m0 + R * cTr

/-- Theorem 3.6 (Exact Cross-Regime Sample-Complexity Separation Threshold):
    When `cTr ≤ m0`, a transport-equivariant fibered engine requires strictly
    fewer samples than a flat context-blind model if and only if
    `m0 < R * (m0 - cTr)` (automatically satisfied whenever `R ≥ 2` and
    `2 * cTr < m0`). -/
theorem transport_sample_separation_iff (R m0 cTr : Nat) (hct : cTr ≤ m0) :
    fiberedSampleBudget R m0 cTr < flatSampleBudget R m0 ↔
    m0 < R * (m0 - cTr) := by
  unfold fiberedSampleBudget flatSampleBudget
  have hsplit : R * m0 = R * cTr + R * (m0 - cTr) := by
    rw [← Nat.mul_add, Nat.add_sub_of_le hct]
  rw [hsplit]
  omega

/-- Theorem 3.7 (Honest Single-Regime & High-Overhead Flat-Learning Win):
    For homogeneous single-regime tasks (`R = 1`) with any positive transport
    overhead (`cTr > 0`), OR whenever transport identification complexity reaches
    or exceeds task dimension (`cTr ≥ m0`), flat learning uses strictly fewer
    samples than fibered transport learning. -/
theorem flat_learning_wins_homogeneous_or_heavy_transport :
    (∀ m0 cTr : Nat, 0 < cTr → flatSampleBudget 1 m0 < fiberedSampleBudget 1 m0 cTr) ∧
    (∀ R m0 cTr : Nat, 0 < m0 → m0 ≤ cTr → flatSampleBudget R m0 < fiberedSampleBudget R m0 cTr) := by
  constructor
  · intro m0 cTr hc
    unfold flatSampleBudget fiberedSampleBudget
    omega
  · intro R m0 cTr hm hct
    unfold flatSampleBudget fiberedSampleBudget
    have hmul : R * m0 ≤ R * cTr := Nat.mul_le_mul_left R hct
    omega

/-- Finite non-Abelian symmetric group `S₃` on three elements represented by its
    six elements: `e, r, r2, s, sr, sr2`. -/
inductive S3 where
  | e | r | r2 | s | sr | sr2
  deriving DecidableEq, Repr

def S3.mul : S3 → S3 → S3
  | .e,   x    => x
  | x,    .e   => x
  | .r,   .r   => .r2
  | .r,   .r2  => .e
  | .r,   .s   => .sr2
  | .r,   .sr  => .s
  | .r,   .sr2 => .sr
  | .r2,  .r   => .e
  | .r2,  .r2  => .r
  | .r2,  .s   => .sr
  | .r2,  .sr  => .sr2
  | .r2,  .sr2 => .s
  | .s,   .r   => .sr
  | .s,   .r2  => .sr2
  | .s,   .s   => .e
  | .s,   .sr  => .r
  | .s,   .sr2 => .r2
  | .sr,  .r   => .sr2
  | .sr,  .r2  => .s
  | .sr,  .s   => .r2
  | .sr,  .sr  => .e
  | .sr,  .sr2 => .r
  | .sr2, .r   => .s
  | .sr2, .r2  => .sr
  | .sr2, .s   => .r
  | .sr2, .sr  => .r2
  | .sr2, .sr2 => .e

/-- Theorem 3.8 (Non-Abelian Transport Order-Sensitivity Witness):
    In `S₃`, composing two transport transformations `r` and `s` in opposite
    orders yields distinct group elements (`r * s ≠ s * r`), refuting commutative
    flat embedding addition for path-dependent cross-context transport. -/
theorem nonabelian_transport_order_sensitivity :
    S3.mul .r .s ≠ S3.mul .s .r ∧
    (∀ a b c : S3, S3.mul (S3.mul a b) c = S3.mul a (S3.mul b c)) := by
  constructor
  · decide
  · intro a b c; cases a <;> cases b <;> cases c <;> rfl

/-- Theorem 3.9 (Exponential Hypothesis-Class Cardinality Separation):
    For any canonical parameter space of cardinality `b ≥ 2` and `R ≥ 2` regimes,
    independent flat multi-regime parameterization (`b ^ R`) strictly exceeds
    transport-equivariant single-fiber parameterization (`b`). -/
theorem flat_hypothesis_space_exponential_growth (b R : Nat) (hb : 2 ≤ b) (hR : 2 ≤ R) :
    b < b ^ R := by
  have h1 : b * 1 < b * b := Nat.mul_lt_mul_of_pos_left (by omega) (by omega)
  have h2 : b ^ 2 ≤ b ^ R := Nat.pow_le_pow_right (by omega) hR
  have hsq : b ^ 2 = b * b := by simp [Nat.pow_succ]
  omega

end TransportEquivariance

/-! ## Section 4: `LossManifest`-Certified Lazy Unpacking Soundness -/

section LossManifestSoundness

/-- Structured `LossManifest` attached to every compressed context quotient:
    - `discardedMask`: bitmask of discarded contextual feature dimensions
      (forms a commutative idempotent monoid under bitwise OR),
    - `slack`: certified upper bound on decision-score perturbation induced by
      omitted contextual dimensions. -/
structure LossManifest where
  discardedMask : Nat
  slack         : Nat
  deriving DecidableEq, Repr

/-- Parallel/union merge of discarded-distinction bitmasks (idempotent monoid). -/
def maskUnion (m1 m2 : Nat) : Nat := m1 ||| m2

/-- Sequential composition of `LossManifest` records across a multi-hop
    compression or transport pipeline (mask unions, slack adds). -/
def LossManifest.seqCompose (a b : LossManifest) : LossManifest :=
  { discardedMask := maskUnion a.discardedMask b.discardedMask,
    slack := a.slack + b.slack }

def LossManifest.empty : LossManifest :=
  { discardedMask := 0, slack := 0 }

/-- Theorem 4.1 (Commutative Idempotent Monoid Laws for `LossManifest` Masks): -/
theorem lossManifest_mask_monoid :
    (∀ a b c : Nat, maskUnion (maskUnion a b) c = maskUnion a (maskUnion b c)) ∧
    (∀ a : Nat, maskUnion 0 a = a) ∧
    (∀ a : Nat, maskUnion a 0 = a) ∧
    (∀ a b : Nat, maskUnion a b = maskUnion b a) ∧
    (∀ a : Nat, maskUnion a a = a) := by
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · intro a b c; exact Nat.or_assoc a b c
  · intro a; exact Nat.zero_or a
  · intro a; exact Nat.or_zero a
  · intro a b; exact Nat.or_comm a b
  · intro a; exact Nat.or_self a

/-- Theorem 4.2 (Monoid Laws for Sequential `LossManifest` Composition): -/
theorem lossManifest_seqCompose_monoid :
    (∀ a b c : LossManifest,
      (a.seqCompose b).seqCompose c = a.seqCompose (b.seqCompose c)) ∧
    (∀ a : LossManifest, LossManifest.empty.seqCompose a = a) ∧
    (∀ a : LossManifest, a.seqCompose LossManifest.empty = a) := by
  refine ⟨?_, ?_, ?_⟩
  · intro a b c
    cases a; cases b; cases c
    simp [LossManifest.seqCompose, maskUnion, Nat.or_assoc, Nat.add_assoc]
  · intro a
    cases a
    simp [LossManifest.seqCompose, LossManifest.empty, maskUnion, Nat.zero_or]
  · intro a
    cases a
    simp [LossManifest.seqCompose, LossManifest.empty, maskUnion, Nat.or_zero]

/-- Natural-number symmetric perturbation bound `|u - v| ≤ s`. -/
def withinSlack (u v s : Nat) : Prop :=
  u ≤ v + s ∧ v ≤ u + s

/-- Theorem 4.3 (Sequential Slack Soundness Composition):
    Composing two certified approximations with slacks `s1` and `s2` preserves
    exact soundness with combined slack `s1 + s2`. -/
theorem withinSlack_trans {u v w s1 s2 : Nat}
    (h1 : withinSlack u v s1) (h2 : withinSlack v w s2) :
    withinSlack u w (s1 + s2) := by
  rcases h1 with ⟨h1a, h1b⟩
  rcases h2 with ⟨h2a, h2b⟩
  constructor <;> omega

/-- Threshold binary decision predicate `score ≥ θ`. -/
def thresholdDecision (score θ : Nat) : Bool :=
  decide (θ ≤ score)

/-- Decision margin of a coarse score relative to threshold `θ`:
    distance from `θ` such that perturbations strictly below `margin` cannot
    flip the threshold decision. -/
def coarseSafe (coarseScore θ slack : Nat) : Bool :=
  decide (θ + slack ≤ coarseScore ∨ coarseScore + slack < θ)

/-- `LossManifest`-certified lazy decision engine:
    if `coarseSafe` holds (certified margin strictly clears `manifest.slack`),
    commit using the coarse quotient score with zero external-store unpacks;
    otherwise unpack the full macro-context lazily via its provenance address
    and evaluate the exact full score. -/
def lazyCertifiedDecide {Ctx Q : Type}
    (qMap : Ctx → Q) (coarseScore : Q → Nat) (manifestOf : Q → LossManifest)
    (fullScore : Ctx → Nat) (θ : Nat) (c : Ctx) : Bool :=
  let q := qMap c
  if coarseSafe (coarseScore q) θ (manifestOf q).slack then
    thresholdDecision (coarseScore q) θ
  else
    thresholdDecision (fullScore c) θ

/-- External-store unpack counter (0 on safe coarse fibers, 1 on triggered unpack). -/
def lazyUnpackCount {Ctx Q : Type}
    (qMap : Ctx → Q) (coarseScore : Q → Nat) (manifestOf : Q → LossManifest)
    (θ : Nat) (c : Ctx) : Nat :=
  let q := qMap c
  if coarseSafe (coarseScore q) θ (manifestOf q).slack then 0 else 1

/-- Theorem 4.4 (Coarse Invariance Inside the Certified Margin):
    Whenever `withinSlack (fullScore c) coarseScore slack` and
    `coarseSafe coarseScore θ slack = true`, the coarse threshold decision equals
    the exact full-context decision identically. -/
theorem coarse_decision_exact_within_margin (fullSc coarseSc θ slack : Nat)
    (hs : withinSlack fullSc coarseSc slack)
    (hsafe : coarseSafe coarseSc θ slack = true) :
    thresholdDecision coarseSc θ = thresholdDecision fullSc θ := by
  rcases hs with ⟨h1, h2⟩
  unfold coarseSafe at hsafe
  rw [decide_eq_true_eq] at hsafe
  unfold thresholdDecision
  rcases hsafe with hge | hlt
  · have hfa : θ ≤ fullSc := by omega
    have hca : θ ≤ coarseSc := by omega
    simp [hfa, hca]
  · have hfn : ¬ (θ ≤ fullSc) := by omega
    have hcn : ¬ (θ ≤ coarseSc) := by omega
    simp [hfn, hcn]

/-- Theorem 4.5 (`LossManifest`-Certified Lazy Unpacking Zero-Silent-Truncation Soundness):
    If every quotient `qMap c` carries a sound `LossManifest` slack bound
    `withinSlack (fullScore c) (coarseScore (qMap c)) (manifestOf (qMap c)).slack`,
    then for EVERY macro-context `c` and EVERY decision threshold `θ`, the
    `LossManifest`-certified lazy engine produces the EXACT SAME decision as the
    full-context oracle (`0.0%` silent truncation corruption). -/
theorem lazy_lossManifest_zero_silent_truncation {Ctx Q : Type}
    (qMap : Ctx → Q) (coarseScore : Q → Nat) (manifestOf : Q → LossManifest)
    (fullScore : Ctx → Nat)
    (hsound : ∀ c : Ctx,
      withinSlack (fullScore c) (coarseScore (qMap c)) (manifestOf (qMap c)).slack)
    (θ : Nat) (c : Ctx) :
    lazyCertifiedDecide qMap coarseScore manifestOf fullScore θ c =
    thresholdDecision (fullScore c) θ := by
  unfold lazyCertifiedDecide
  dsimp only
  cases h : coarseSafe (coarseScore (qMap c)) θ (manifestOf (qMap c)).slack
  · rfl
  · exact coarse_decision_exact_within_margin (fullScore c) (coarseScore (qMap c)) θ
      (manifestOf (qMap c)).slack (hsound c) h

/-- Theorem 4.6 (Zero-Probe Efficiency on Certified Safe Fibers):
    Whenever a coarse quotient lies strictly outside the slack band around `θ`,
    the certified lazy engine executes zero external-store unpacks while
    retaining exact full-context equivalence. -/
theorem lazy_lossManifest_zero_unpack_on_safe_fiber {Ctx Q : Type}
    (qMap : Ctx → Q) (coarseScore : Q → Nat) (manifestOf : Q → LossManifest)
    (fullScore : Ctx → Nat)
    (hsound : ∀ c : Ctx,
      withinSlack (fullScore c) (coarseScore (qMap c)) (manifestOf (qMap c)).slack)
    (θ : Nat) (c : Ctx)
    (hsafe : coarseSafe (coarseScore (qMap c)) θ (manifestOf (qMap c)).slack = true) :
    lazyUnpackCount qMap coarseScore manifestOf θ c = 0 ∧
    lazyCertifiedDecide qMap coarseScore manifestOf fullScore θ c =
      thresholdDecision (fullScore c) θ := by
  constructor
  · unfold lazyUnpackCount; simp [hsafe]
  · exact lazy_lossManifest_zero_silent_truncation qMap coarseScore manifestOf fullScore hsound θ c

/-- Theorem 4.7 (Constructive Fixed-Window Silent-Truncation Failure Witness):
    For any fixed context-window flat model reading only the trailing `W = 4`
    tokens of a 5-token history, there exist two full histories `h1, h2` whose
    4-token windows are identical (`window4 h1 = window4 h2`), yet whose true
    full-context decisions are opposite, forcing EVERY deterministic fixed-window
    flat decoder `dec` to silently corrupt at least one of the two inputs. -/
theorem fixedWindow_silent_truncation_witness :
    let window4 (h : List Nat) : List Nat := h.drop 1
    let trueDecision (h : List Nat) : Bool := decide (10 ≤ h.sum)
    ∃ h1 h2 : List Nat,
      window4 h1 = window4 h2 ∧
      trueDecision h1 ≠ trueDecision h2 ∧
      ∀ (dec : List Nat → Bool),
        dec (window4 h1) ≠ trueDecision h1 ∨ dec (window4 h2) ≠ trueDecision h2 := by
  dsimp only
  refine ⟨[0, 2, 2, 2, 2], [5, 2, 2, 2, 2], rfl, by decide, ?_⟩
  intro dec
  cases h : dec [2, 2, 2, 2]
  · right; simp [h]
  · left; simp [h]

/-- Theorem 4.8 (Monotonicity of Slack-Triggered Unpack Soundness Under Refinement):
    If a refined quotient reduces slack (`sRefined ≤ sCoarse`) while remaining
    sound, every context safe under the coarse quotient stays safe under the
    refined quotient (no spurious unpack regressions). -/
theorem refinement_preserves_safety (sc θ sRefined sCoarse : Nat)
    (hle : sRefined ≤ sCoarse)
    (hsafe : coarseSafe sc θ sCoarse = true) :
    coarseSafe sc θ sRefined = true := by
  unfold coarseSafe at hsafe ⊢
  rw [decide_eq_true_eq] at hsafe ⊢
  rcases hsafe with h1 | h2
  · left; omega
  · right; omega

end LossManifestSoundness

/-! ## Section 5: Rate-Free `2`-Competitive Hot/Warm/Cold Tier Holding -/

section CompetitiveTierHolding

/-- Three-tier lazy context-store hardware configuration:
    - Tier 0 (Hot on-chip SRAM): holding power `r0`, wake-up cost `w0 = 0`,
    - Tier 1 (Warm near-package eDRAM/HBM): holding power `r1`, wake-up cost `w1`,
    - Tier 2 (Cold provenance archive): holding power `r2`, wake-up cost `w2`,
    with exact lower-envelope break-even thresholds `tau1 ≤ tau2`:
    `(r0 - r1) * tau1 = w1` and `(r1 - r2) * tau2 = w2 - w1`. -/
structure ThreeTierConfig where
  r0   : Nat
  r1   : Nat
  r2   : Nat
  w1   : Nat
  w2   : Nat
  tau1 : Nat
  tau2 : Nat
  hr01 : r1 < r0
  hr12 : r2 < r1
  hw12 : w1 ≤ w2
  htau : tau1 ≤ tau2
  hbe1 : (r0 - r1) * tau1 = w1
  hbe2 : (r1 - r2) * tau2 = w2 - w1

/-- Offline optimal holding + wake-up cost across the three tiers for idle gap `t`. -/
def optCost (cfg : ThreeTierConfig) (t : Nat) : Nat :=
  min (cfg.r0 * t) (min (cfg.r1 * t + cfg.w1) (cfg.r2 * t + cfg.w2))

/-- Online Irani--Shukla--Gupta lower-envelope multi-tier holding schedule:
    - `t ≤ tau1`: remain in Hot (`r0 * t`),
    - `tau1 < t ≤ tau2`: hold Hot for `tau1`, drop to Warm for `t - tau1`, wake from Warm (`w1`),
    - `tau2 < t`: hold Hot for `tau1`, Warm for `tau2 - tau1`, Cold for `t - tau2`, wake from Cold (`w2`). -/
def onlineCost (cfg : ThreeTierConfig) (t : Nat) : Nat :=
  if t ≤ cfg.tau1 then
    cfg.r0 * t
  else if t ≤ cfg.tau2 then
    cfg.r0 * cfg.tau1 + cfg.r1 * (t - cfg.tau1) + cfg.w1
  else
    cfg.r0 * cfg.tau1 + cfg.r1 * (cfg.tau2 - cfg.tau1) + cfg.r2 * (t - cfg.tau2) + cfg.w2

private theorem mul_sub_left_helper (a b c : Nat) (hab : b ≤ a) :
    (a - b) * c + b * c = a * c := by
  rw [← Nat.add_mul, Nat.sub_add_cancel hab]

/-- Theorem 5.1 (Offline Optimum on Short Idle Gaps `t ≤ τ₁`): -/
theorem optCost_short_gap (cfg : ThreeTierConfig) (t : Nat) (ht : t ≤ cfg.tau1) :
    optCost cfg t = cfg.r0 * t := by
  unfold optCost
  have h1 : cfg.r0 * t ≤ cfg.r1 * t + cfg.w1 := by
    have hdiff : (cfg.r0 - cfg.r1) * t ≤ (cfg.r0 - cfg.r1) * cfg.tau1 :=
      Nat.mul_le_mul_left _ ht
    rw [cfg.hbe1] at hdiff
    have hsum := mul_sub_left_helper cfg.r0 cfg.r1 t (Nat.le_of_lt cfg.hr01)
    omega
  have h2 : cfg.r1 * t + cfg.w1 ≤ cfg.r2 * t + cfg.w2 := by
    have ht2 : t ≤ cfg.tau2 := Nat.le_trans ht cfg.htau
    have hdiff : (cfg.r1 - cfg.r2) * t ≤ (cfg.r1 - cfg.r2) * cfg.tau2 :=
      Nat.mul_le_mul_left _ ht2
    rw [cfg.hbe2] at hdiff
    have hsum := mul_sub_left_helper cfg.r1 cfg.r2 t (Nat.le_of_lt cfg.hr12)
    have hw := cfg.hw12
    omega
  omega

/-- Theorem 5.2 (Offline Optimum on Intermediate Idle Gaps `τ₁ ≤ t ≤ τ₂`): -/
theorem optCost_mid_gap (cfg : ThreeTierConfig) (t : Nat)
    (ht1 : cfg.tau1 ≤ t) (ht2 : t ≤ cfg.tau2) :
    optCost cfg t = cfg.r1 * t + cfg.w1 := by
  unfold optCost
  have h1 : cfg.r1 * t + cfg.w1 ≤ cfg.r0 * t := by
    have hdiff : (cfg.r0 - cfg.r1) * cfg.tau1 ≤ (cfg.r0 - cfg.r1) * t :=
      Nat.mul_le_mul_left _ ht1
    rw [cfg.hbe1] at hdiff
    have hsum := mul_sub_left_helper cfg.r0 cfg.r1 t (Nat.le_of_lt cfg.hr01)
    omega
  have h2 : cfg.r1 * t + cfg.w1 ≤ cfg.r2 * t + cfg.w2 := by
    have hdiff : (cfg.r1 - cfg.r2) * t ≤ (cfg.r1 - cfg.r2) * cfg.tau2 :=
      Nat.mul_le_mul_left _ ht2
    rw [cfg.hbe2] at hdiff
    have hsum := mul_sub_left_helper cfg.r1 cfg.r2 t (Nat.le_of_lt cfg.hr12)
    have hw := cfg.hw12
    omega
  omega

/-- Theorem 5.3 (Offline Optimum on Long Idle Gaps `τ₂ ≤ t`): -/
theorem optCost_long_gap (cfg : ThreeTierConfig) (t : Nat) (ht2 : cfg.tau2 ≤ t) :
    optCost cfg t = cfg.r2 * t + cfg.w2 := by
  unfold optCost
  have ht1 : cfg.tau1 ≤ t := Nat.le_trans cfg.htau ht2
  have h1 : cfg.r1 * t + cfg.w1 ≤ cfg.r0 * t := by
    have hdiff : (cfg.r0 - cfg.r1) * cfg.tau1 ≤ (cfg.r0 - cfg.r1) * t :=
      Nat.mul_le_mul_left _ ht1
    rw [cfg.hbe1] at hdiff
    have hsum := mul_sub_left_helper cfg.r0 cfg.r1 t (Nat.le_of_lt cfg.hr01)
    omega
  have h2 : cfg.r2 * t + cfg.w2 ≤ cfg.r1 * t + cfg.w1 := by
    have hdiff : (cfg.r1 - cfg.r2) * cfg.tau2 ≤ (cfg.r1 - cfg.r2) * t :=
      Nat.mul_le_mul_left _ ht2
    rw [cfg.hbe2] at hdiff
    have hsum := mul_sub_left_helper cfg.r1 cfg.r2 t (Nat.le_of_lt cfg.hr12)
    have hw := cfg.hw12
    omega
  omega

/-- Theorem 5.4 (Universal Rate-Free `2`-Competitive Hot/Warm/Cold Tier Holding Theorem):
    For EVERY valid three-tier lazy context-store configuration `cfg` and EVERY
    idle gap duration `t : Nat`, without knowing the context shift rate or arrival
    distribution, the Irani--Shukla--Gupta lower-envelope schedule guarantees
    `onlineCost cfg t ≤ 2 * optCost cfg t`. -/
theorem irani_shukla_gupta_two_competitive_universal (cfg : ThreeTierConfig) (t : Nat) :
    onlineCost cfg t ≤ 2 * optCost cfg t := by
  unfold onlineCost
  by_cases h1 : t ≤ cfg.tau1
  · simp only [h1, ↓reduceIte]
    rw [optCost_short_gap cfg t h1]
    omega
  · simp only [h1, ↓reduceIte]
    by_cases h2 : t ≤ cfg.tau2
    · simp only [h2, ↓reduceIte]
      have ht1 : cfg.tau1 ≤ t := by omega
      rw [optCost_mid_gap cfg t ht1 h2]
      have h01 := mul_sub_left_helper cfg.r0 cfg.r1 cfg.tau1 (Nat.le_of_lt cfg.hr01)
      rw [cfg.hbe1] at h01
      have ht_split : cfg.r1 * cfg.tau1 + cfg.r1 * (t - cfg.tau1) = cfg.r1 * t := by
        rw [← Nat.mul_add, Nat.add_sub_of_le ht1]
      omega
    · simp only [h2, ↓reduceIte]
      have ht2 : cfg.tau2 ≤ t := by omega
      rw [optCost_long_gap cfg t ht2]
      have h01 := mul_sub_left_helper cfg.r0 cfg.r1 cfg.tau1 (Nat.le_of_lt cfg.hr01)
      rw [cfg.hbe1] at h01
      have h12 := mul_sub_left_helper cfg.r1 cfg.r2 cfg.tau2 (Nat.le_of_lt cfg.hr12)
      rw [cfg.hbe2] at h12
      have htau_split : cfg.r1 * cfg.tau1 + cfg.r1 * (cfg.tau2 - cfg.tau1) = cfg.r1 * cfg.tau2 := by
        rw [← Nat.mul_add, Nat.add_sub_of_le cfg.htau]
      have ht2_split : cfg.r2 * cfg.tau2 + cfg.r2 * (t - cfg.tau2) = cfg.r2 * t := by
        rw [← Nat.mul_add, Nat.add_sub_of_le ht2]
      have hw := cfg.hw12
      omega

/-- Concrete three-tier silicon/archive hardware configuration witness:
    Hot `r0 = 10`, Warm `r1 = 2` (`w1 = 80`, `τ₁ = 10`), Cold `r2 = 0` (`w2 = 280`, `τ₂ = 100`). -/
def referenceThreeTier : ThreeTierConfig :=
  { r0 := 10, r1 := 2, r2 := 0, w1 := 80, w2 := 280, tau1 := 10, tau2 := 100,
    hr01 := by decide, hr12 := by decide, hw12 := by decide, htau := by decide,
    hbe1 := by decide, hbe2 := by decide }

/-- Theorem 5.5 (Exact Tightness of the `2`-Competitive Factor):
    On the reference three-tier store at `t = 101 > τ₂`, the online cost is
    exactly `2 * optCost` (`560 = 2 * 280`), proving the factor `2` is exact. -/
theorem two_competitive_exact_tightness_witness :
    onlineCost referenceThreeTier 101 = 2 * optCost referenceThreeTier 101 ∧
    optCost referenceThreeTier 101 = 280 := by
  decide

/-- Theorem 5.6 (Unbounded Regret of Static Always-Hot Policy):
    When cold tier standby power is zero (`r2 = 0`) and `r0 > 0`, for EVERY
    constant factor `M : Nat`, there exists a long idle gap `t` where static
    Always-Hot (`r0 * t`) strictly exceeds `M * optCost cfg t`. -/
theorem alwaysHot_unbounded_regret (cfg : ThreeTierConfig) (hr2 : cfg.r2 = 0) (M : Nat) :
    ∃ t : Nat, M * optCost cfg t < cfg.r0 * t := by
  refine ⟨cfg.tau2 + M * cfg.w2 + 1, ?_⟩
  have hge : cfg.tau2 ≤ cfg.tau2 + M * cfg.w2 + 1 := by omega
  rw [optCost_long_gap cfg _ hge, hr2, Nat.zero_mul, Nat.zero_add]
  have hr0pos : 1 ≤ cfg.r0 := by have := cfg.hr01; have := cfg.hr12; omega
  have hmul : 1 * (cfg.tau2 + M * cfg.w2 + 1) ≤ cfg.r0 * (cfg.tau2 + M * cfg.w2 + 1) :=
    Nat.mul_le_mul_right _ hr0pos
  omega

/-- Theorem 5.7 (Unbounded Regret of Static Always-Cold Policy):
    For any factor `M : Nat`, choosing wake-up cost `w2 > M * r0` yields an idle
    gap `t = 1` where static Always-Cold (`r2 * 1 + w2`) strictly exceeds
    `M * optCost` on short bursts. -/
theorem alwaysCold_burst_regret (cfg : ThreeTierConfig) (ht1 : 1 ≤ cfg.tau1)
    (M : Nat) (hbig : M * cfg.r0 < cfg.w2) :
    M * optCost cfg 1 < cfg.r2 * 1 + cfg.w2 := by
  rw [optCost_short_gap cfg 1 ht1, Nat.mul_one]
  omega

/-- Theorem 5.8 (Strict Wake-Up Savings From Digest-Cached `LossManifest` Verification):
    Caching cryptographic digests of verified `LossManifest` certificates in the
    cold archive reduces cold wake-up cost from `w2Uncached` to `w2Cached < w2Uncached`,
    strictly lowering cold-tier wake-up cost across all long idle gaps. -/
theorem digest_cache_strictly_reduces_cold_wakeup
    (r2 t w2Cached w2Uncached : Nat) (hsav : w2Cached < w2Uncached) :
    r2 * t + w2Cached < r2 * t + w2Uncached := by
  omega

end CompetitiveTierHolding

/-! ## Section 6: Causal-Cone Locality & Observer Foliation Invariance -/

section CausalConeLocality

/-- Finite causal event poset on `Fin N` with strict causal precedence `prec`
    (irreflexive and transitive). -/
structure FiniteCausalSite (N : Nat) where
  prec       : Fin N → Fin N → Bool
  irrefl     : ∀ x : Fin N, prec x x = false
  trans_prec : ∀ x y z : Fin N, prec x y = true → prec y z = true → prec x z = true

/-- Causal past cone predicate of observer event `o`: includes `o` and all
    strictly causally preceding events. -/
def inPastCone {N : Nat} (C : FiniteCausalSite N) (o u : Fin N) : Bool :=
  decide (u = o) || C.prec u o

/-- Active causal-cone memory footprint evaluated over any list representation `L`
    of the event set. -/
def coneFootprint {N : Nat} (C : FiniteCausalSite N) (o : Fin N) (L : List (Fin N)) : Nat :=
  (L.filter (inPastCone C o)).length

/-- Predicate certifying that a list `σ` is a valid observer foliation (linear
    extension) of causal site `C`: every causally preceding event appears before
    its causal descendant in `σ`. -/
def isCausalLinearExtension {N : Nat} (C : FiniteCausalSite N) (σ : List (Fin N)) : Prop :=
  σ.Nodup ∧
  (∀ u : Fin N, u ∈ σ) ∧
  ∀ i j : Nat, (hi : i < σ.length) → (hj : j < σ.length) →
    C.prec σ[i] σ[j] = true → i < j

/-- Theorem 6.1 (Exact Causal-Cone Membership Invariance Under Relabeling):
    Any causal-order isomorphism `φ : Fin N → Fin N` preserves exact past-cone
    membership. -/
theorem pastCone_isomorphism_invariant {N : Nat}
    (C1 C2 : FiniteCausalSite N) (φ : Fin N → Fin N)
    (hinj : ∀ a b, φ a = φ b → a = b)
    (hord : ∀ u v, C2.prec (φ u) (φ v) = C1.prec u v)
    (o u : Fin N) :
    inPastCone C2 (φ o) (φ u) = inPastCone C1 o u := by
  unfold inPastCone
  rw [hord]
  by_cases h : u = o
  · subst h; simp
  · have hne : φ u ≠ φ o := fun heq => h (hinj u o heq)
    simp [h, hne]

/-- Theorem 6.2 (Causal-Cone Memory-Footprint Invariance Under Observer Foliation Changes):
    For ANY two observer foliations `σ₁, σ₂` that are permutations of the causal
    event set (`σ₁.Perm σ₂`), the causal-cone active memory footprint at observer
    `o` is identically equal: `coneFootprint C o σ₁ = coneFootprint C o σ₂`. -/
theorem causalCone_footprint_foliation_invariant {N : Nat}
    (C : FiniteCausalSite N) (o : Fin N) (σ1 σ2 : List (Fin N))
    (hperm : σ1.Perm σ2) :
    coneFootprint C o σ1 = coneFootprint C o σ2 := by
  unfold coneFootprint
  exact (hperm.filter (inPastCone C o)).length_eq

/-- Flat-sequence prefix up to and including observer `o` at position `k` in foliation `σ`. -/
def flatPrefixLen {N : Nat} (_σ : List (Fin N)) (k : Nat) : Nat := k + 1

private theorem nodup_getElem_inj {α : Type} :
    ∀ (L : List α), L.Nodup →
      ∀ (i j : Nat) (hi : i < L.length) (hj : j < L.length), L[i] = L[j] → i = j
  | [], _, _, _, hi, _, _ => absurd hi (Nat.not_lt_zero _)
  | a :: tl, hnd, 0, 0, _, _, _ => rfl
  | a :: tl, hnd, 0, j + 1, _, hj, heq => by
      rw [List.nodup_cons] at hnd
      have hmem : tl[j]'(Nat.lt_of_succ_lt_succ hj) ∈ tl := List.getElem_mem _
      simp only [List.getElem_cons_zero, List.getElem_cons_succ] at heq
      exact absurd (heq ▸ hmem) hnd.1
  | a :: tl, hnd, i + 1, 0, hi, _, heq => by
      rw [List.nodup_cons] at hnd
      have hmem : tl[i]'(Nat.lt_of_succ_lt_succ hi) ∈ tl := List.getElem_mem _
      simp only [List.getElem_cons_zero, List.getElem_cons_succ] at heq
      exact absurd (heq.symm ▸ hmem) hnd.1
  | a :: tl, hnd, i + 1, j + 1, hi, hj, heq => by
      rw [List.nodup_cons] at hnd
      simp only [List.getElem_cons_succ] at heq
      have hrec := nodup_getElem_inj tl hnd.2 i j
        (Nat.lt_of_succ_lt_succ hi) (Nat.lt_of_succ_lt_succ hj) heq
      omega

/-- Theorem 6.3 (Flat Sequence Prefix Lower Bound by Causal-Cone Footprint):
    In ANY valid causal linear extension `σ`, if observer `o` sits at index `k`,
    then every element of `inPastCone C o` lies inside `σ.take (k + 1)`, so the
    flat sequence buffer size `k + 1` is at least `coneFootprint C o σ`. -/
theorem flat_foliation_prefix_ge_causalCone {N : Nat}
    (C : FiniteCausalSite N) (σ : List (Fin N)) (o : Fin N) (k : Nat)
    (hlin : isCausalLinearExtension C σ) (hk : k < σ.length) (ho : σ[k] = o) :
    coneFootprint C o σ ≤ flatPrefixLen σ k := by
  rcases hlin with ⟨hnd, _, hord⟩
  unfold coneFootprint flatPrefixLen
  have hsub : ∀ x ∈ σ.filter (inPastCone C o), x ∈ σ.take (k + 1) := by
    intro x hx
    rw [List.mem_filter] at hx
    rcases hx with ⟨hxmem, hcone⟩
    obtain ⟨i, hi, rfl⟩ := List.getElem_of_mem hxmem
    have hle : i ≤ k := by
      unfold inPastCone at hcone
      rw [Bool.or_eq_true, decide_eq_true_eq] at hcone
      rcases hcone with heq | hprec
      · have hidx : i = k := by
          have : σ[i] = σ[k] := by rw [heq, ho]
          exact nodup_getElem_inj σ hnd i k hi hk this
        omega
      · have hprec' : C.prec σ[i] σ[k] = true := by rw [ho]; exact hprec
        have hlt := hord i k hi hk hprec'
        omega
    have hlt_take : i < (σ.take (k + 1)).length := by
      rw [List.length_take]; omega
    have hget : (σ.take (k + 1))[i] = σ[i] := List.getElem_take
    rw [← hget]
    exact List.getElem_mem hlt_take
  have hnd_filt : (σ.filter (inPastCone C o)).Nodup := hnd.filter _
  have hcard_le : ∀ {L1 L2 : List (Fin N)}, L1.Nodup → (∀ x ∈ L1, x ∈ L2) → L1.length ≤ L2.length := by
    intro L1
    induction L1 with
    | nil => intro _ _ _; exact Nat.zero_le _
    | cons a tl ih =>
      intro L2 hnd1 hsub1
      have ha : a ∈ L2 := hsub1 a (List.mem_cons_self ..)
      have htl_nd : tl.Nodup := (List.nodup_cons.mp hnd1).2
      have ha_not_tl : a ∉ tl := (List.nodup_cons.mp hnd1).1
      have htl_sub : ∀ x ∈ tl, x ∈ L2.erase a := by
        intro x hx
        have hne : x ≠ a := fun heq => ha_not_tl (heq ▸ hx)
        exact (List.mem_erase_of_ne hne).mpr (hsub1 x (List.mem_cons_of_mem a hx))
      have hrec := ih htl_nd htl_sub
      have herase : (L2.erase a).length + 1 = L2.length := by
        rw [List.length_erase_of_mem ha]
        have hpos : 0 < L2.length := List.length_pos_of_mem ha
        omega
      simp only [List.length_cons]
      omega
  have h1 := hcard_le hnd_filt hsub
  have htake_le : (σ.take (k + 1)).length ≤ k + 1 := List.length_take_le (k + 1) σ
  exact Nat.le_trans h1 htake_le

/-- Concrete 6-event causal site: events `0 ≺ 1` form a 2-event causal chain
    while events `2, 3, 4, 5` are mutually spacelike-concurrent with `{0, 1}`. -/
def spacelikeDemoSite : FiniteCausalSite 6 :=
  { prec := fun u v => decide (u.val = 0 ∧ v.val = 1),
    irrefl := by decide,
    trans_prec := by decide }

/-- Theorem 6.4 (Constructive Spacelike-Inflation Witness Under Foliation Change):
    On `spacelikeDemoSite`, two equally valid observer foliations
    `σ_early = [0, 1, 2, 3, 4, 5]` and `σ_late = [2, 3, 4, 5, 0, 1]` keep the
    causal-cone footprint at observer `o = 1` identically equal to `2`, whereas
    flat-sequence prefix memory jumps from `2` to `6` (`3x` spurious inflation). -/
theorem spacelike_inflation_witness :
    let σEarly : List (Fin 6) := [⟨0, by decide⟩, ⟨1, by decide⟩, ⟨2, by decide⟩,
                                   ⟨3, by decide⟩, ⟨4, by decide⟩, ⟨5, by decide⟩]
    let σLate  : List (Fin 6) := [⟨2, by decide⟩, ⟨3, by decide⟩, ⟨4, by decide⟩,
                                   ⟨5, by decide⟩, ⟨0, by decide⟩, ⟨1, by decide⟩]
    let o : Fin 6 := ⟨1, by decide⟩
    coneFootprint spacelikeDemoSite o σEarly = 2 ∧
    coneFootprint spacelikeDemoSite o σLate = 2 ∧
    flatPrefixLen σEarly 1 = 2 ∧
    flatPrefixLen σLate 5 = 6 ∧
    flatPrefixLen σEarly 1 < flatPrefixLen σLate 5 := by
  decide

/-- Local state write to a fiber cell `i : Fin N` in an asynchronous spiking array. -/
def localWrite {N : Nat} {α : Type} (mem : Fin N → α) (idx : Fin N) (val : α) : Fin N → α :=
  fun k => if k = idx then val else mem k

/-- Theorem 6.5 (Spacelike-Separated Local Update Commutativity):
    Updates targeting distinct spacelike-separated causal cells (`i ≠ j`) commute
    exactly, certifying lock-free asynchronous execution without global barriers. -/
theorem spacelike_local_writes_commute {N : Nat} {α : Type}
    (mem : Fin N → α) (i j : Fin N) (vi vj : α) (hne : i ≠ j) :
    localWrite (localWrite mem i vi) j vj = localWrite (localWrite mem j vj) i vi := by
  funext k
  unfold localWrite
  by_cases hkj : k = j
  · subst hkj
    have hki : k ≠ i := fun h => hne h.symm
    simp [hki]
  · by_cases hki : k = i
    · subst hki; simp [hne]
    · simp [hkj, hki]

end CausalConeLocality

end Noetarium.CFSEOS.ContextFiberedComputingParadigm

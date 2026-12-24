import Noetarium.Field.VerificationInvariants

/-!
# Noetarium.Field.DeformationModuli

Batalin-Vilkovisky deformation theory, Maurer-Cartan moduli spaces, and
perturbation-resilient invariants of evolving formalisms (ADR 0222):
1. Four-tier perturbation survival hierarchy (`PerturbationTier`,
   `InvariantKind`, `survives`): exact nesting `I₄ ⊊ I₃ ⊊ I₂ ⊊ I₁` and
   universal cobordism Euler-Poincare invariance.
2. Barnich-Henneaux BV deformation classes (`DeformationStep`): coboundary
   macro triviality, genuine `H⁰` open deformations, `H¹` obstructions,
   mutual exclusivity, and first-order cocycle insufficiency.
3. `L_∞` Maurer-Cartan moduli closure (`LInftyDeformState`,
   `onMaurerCartanModuli`) and ternary Massey `ℓ₃` obstruction witness.
4. Kato-Rellich / Witten-index spectral gap protection (`GappedSpectrum`,
   `observedKernelDim`, `GappedPath`) vs. gap-closing kernel-dimension jumps.
5. Simultaneous `(Φ, g, S)` co-evolution soundness (`CoevolvingSystem`,
   `mcCoevolveStep`, `mcCoevolveFlow`), discrete 't Hooft anomaly matching,
   and ADR 0220 `bvQuantumSound` bridge.
6. Quantum BV 1-loop counterterm repair vs. irreparable Fujikawa anomalies
   (`QuantumDeform`, `irreducibleAnomaly`, `qmeRestored`).
7. Topology-changing cobordism surgery and exact integer Euler-Poincare
   conservation (`CellCounts`, `eulerBalanced`, `CobordismOp`).
-/

namespace Noetarium.Field

/-! ## 1. Four-Tier Perturbation Survival Hierarchy -/

/-- Four-tier taxonomy of evolutionary perturbations (`δΦ`, `δg`, `δS`, `δK`; ADR 0222 DM1). -/
inductive PerturbationTier : Type where
  | fieldPerturb : PerturbationTier
  | couplingPerturb : PerturbationTier
  | actionDeform : PerturbationTier
  | topologySurgery : PerturbationTier
  deriving DecidableEq, Repr

/-- Six structural invariants tested across the four perturbation tiers. -/
inductive InvariantKind : Type where
  | bpsGroundZero : InvariantKind
  | noetherWardCharge : InvariantKind
  | wittenIndex : InvariantKind
  | snfTorsionWilson : InvariantKind
  | bvCmeSoundness : InvariantKind
  | cobordismEulerBalance : InvariantKind
  deriving DecidableEq, Repr

/-- Exact survival matrix encoding the nested lattice `I₄ ⊊ I₃ ⊊ I₂ ⊊ I₁`. -/
def survives : PerturbationTier → InvariantKind → Bool
  | .fieldPerturb,    _                      => true
  | .couplingPerturb, .bpsGroundZero         => false
  | .couplingPerturb, _                      => true
  | .actionDeform,    .bpsGroundZero         => false
  | .actionDeform,    .noetherWardCharge     => false
  | .actionDeform,    .wittenIndex           => false
  | .actionDeform,    .snfTorsionWilson      => true
  | .actionDeform,    .bvCmeSoundness        => true
  | .actionDeform,    .cobordismEulerBalance => true
  | .topologySurgery, .cobordismEulerBalance => true
  | .topologySurgery, _                      => false

/-- **Tier Nesting (`I₂ ⊆ I₁`):** coupling-perturbation survival implies field-perturbation survival. -/
theorem tier_nesting_field_to_coupling (k : InvariantKind)
    (_h : survives .couplingPerturb k = true) :
    survives .fieldPerturb k = true := by
  cases k <;> rfl

/-- **Tier Nesting (`I₃ ⊆ I₂`):** BV action-deformation survival implies coupling-perturbation survival. -/
theorem tier_nesting_coupling_to_action (k : InvariantKind)
    (h : survives .actionDeform k = true) :
    survives .couplingPerturb k = true := by
  cases k with
  | bpsGroundZero         => exact Bool.noConfusion (h : false = true)
  | noetherWardCharge     => exact Bool.noConfusion (h : false = true)
  | wittenIndex           => exact Bool.noConfusion (h : false = true)
  | snfTorsionWilson      => rfl
  | bvCmeSoundness        => rfl
  | cobordismEulerBalance => rfl

/-- **Tier Nesting (`I₄ ⊆ I₃`):** cobordism-surgery survival implies BV action-deformation survival. -/
theorem tier_nesting_action_to_topology (k : InvariantKind)
    (h : survives .topologySurgery k = true) :
    survives .actionDeform k = true := by
  cases k with
  | bpsGroundZero         => exact Bool.noConfusion (h : false = true)
  | noetherWardCharge     => exact Bool.noConfusion (h : false = true)
  | wittenIndex           => exact Bool.noConfusion (h : false = true)
  | snfTorsionWilson      => exact Bool.noConfusion (h : false = true)
  | bvCmeSoundness        => exact Bool.noConfusion (h : false = true)
  | cobordismEulerBalance => rfl

/-- **Transitive Tier Nesting (`I₄ ⊆ I₁`):** topology-surgery survival implies field-perturbation survival. -/
theorem tier_nesting_field_to_topology (k : InvariantKind)
    (h : survives .topologySurgery k = true) :
    survives .fieldPerturb k = true :=
  tier_nesting_field_to_coupling k
    (tier_nesting_coupling_to_action k (tier_nesting_action_to_topology k h))

/-- **Strict Separation (`I₂ ⊊ I₁`):** `bpsGroundZero` survives Tier 1 but fails Tier 2. -/
theorem strict_separation_tier1_tier2 :
    ∃ k : InvariantKind,
      survives .fieldPerturb k = true ∧ survives .couplingPerturb k = false :=
  ⟨InvariantKind.bpsGroundZero, rfl, rfl⟩

/-- **Strict Separation (`I₃ ⊊ I₂`):** `noetherWardCharge` survives Tier 2 but fails Tier 3. -/
theorem strict_separation_tier2_tier3 :
    ∃ k : InvariantKind,
      survives .couplingPerturb k = true ∧ survives .actionDeform k = false :=
  ⟨InvariantKind.noetherWardCharge, rfl, rfl⟩

/-- **Strict Separation (`I₄ ⊊ I₃`):** `snfTorsionWilson` survives Tier 3 but fails Tier 4. -/
theorem strict_separation_tier3_tier4 :
    ∃ k : InvariantKind,
      survives .actionDeform k = true ∧ survives .topologySurgery k = false :=
  ⟨InvariantKind.snfTorsionWilson, rfl, rfl⟩

/-- **Universal Cobordism Invariance:** Euler-Poincare balance survives all four perturbation tiers. -/
theorem universal_cobordism_invariance (t : PerturbationTier) :
    survives t .cobordismEulerBalance = true := by
  cases t <;> rfl

/-- **Unique Tier-4 Survivor:** `cobordismEulerBalance` is the unique invariant surviving topology surgery. -/
theorem topology_surgery_unique_survivor (k : InvariantKind) :
    survives .topologySurgery k = true ↔ k = .cobordismEulerBalance := by
  constructor
  · intro h
    cases k with
    | bpsGroundZero         => exact Bool.noConfusion (h : false = true)
    | noetherWardCharge     => exact Bool.noConfusion (h : false = true)
    | wittenIndex           => exact Bool.noConfusion (h : false = true)
    | snfTorsionWilson      => exact Bool.noConfusion (h : false = true)
    | bvCmeSoundness        => exact Bool.noConfusion (h : false = true)
    | cobordismEulerBalance => rfl
  · intro hEq
    cases hEq
    rfl

/-! ## 2. BV Deformation Classes: Coboundary vs. Genuine `H⁰` Cocycle vs. `H¹` Obstruction -/

/-- Barnich-Henneaux BV deformation step recording cohomological and CME data (ADR 0222 DM2). -/
structure DeformationStep where
  isCocycle : Bool
  isCoboundary : Bool
  h1Obstruction : Nat
  cmeAfter : Nat
  obsShift : Nat
  deriving DecidableEq, Repr

/-- Observable readout after applying deformation step `d` to baseline `obs0`. -/
def applyDeformObs (obs0 : Nat) (d : DeformationStep) : Nat := obs0 + d.obsShift

/-- Trivial coboundary / conservative Lean macro deformation (`S₁ = s_BV Ψ`). -/
def isTrivialMacroDeform (d : DeformationStep) : Prop :=
  d.isCocycle = true ∧ d.isCoboundary = true ∧
  d.h1Obstruction = 0 ∧ d.cmeAfter = 0 ∧ d.obsShift = 0

/-- Unobstructed genuine `H⁰(s_BV)` open-evolution deformation shifting observables while closing CME. -/
def isGenuineOpenDeform (d : DeformationStep) : Prop :=
  d.isCocycle = true ∧ d.isCoboundary = false ∧
  d.h1Obstruction = 0 ∧ d.cmeAfter = 0 ∧ 0 < d.obsShift

/-- `H¹(s_BV)`-obstructed deformation passing first-order cocycle check with non-zero second-order defect. -/
def isObstructedDeform (d : DeformationStep) : Prop :=
  d.isCocycle = true ∧ 0 < d.h1Obstruction ∧ d.h1Obstruction ≤ d.cmeAfter

/-- **Coboundary Observable Triviality:** trivial macro deformations preserve every observable and CME. -/
theorem trivial_deform_preserves_all_observables (obs0 : Nat) (d : DeformationStep)
    (hTriv : isTrivialMacroDeform d) :
    applyDeformObs obs0 d = obs0 ∧ d.cmeAfter = 0 := by
  unfold applyDeformObs
  have hCme : d.cmeAfter = 0 := hTriv.2.2.2.1
  have hObs : d.obsShift = 0 := hTriv.2.2.2.2
  exact ⟨by omega, hCme⟩

/-- **Mutual Exclusivity (Trivial vs. Genuine):** coboundaries and genuine `H⁰` deformations are disjoint. -/
theorem genuine_deform_mutually_exclusive_with_trivial (d : DeformationStep) :
    ¬ (isTrivialMacroDeform d ∧ isGenuineOpenDeform d) := by
  intro ⟨hTriv, hGen⟩
  have hT : d.isCoboundary = true := hTriv.2.1
  have hF : d.isCoboundary = false := hGen.2.1
  rw [hT] at hF
  exact Bool.noConfusion hF

/-- **Mutual Exclusivity (Genuine vs. Obstructed):** unobstructed `H⁰` and `H¹`-obstructed steps are disjoint. -/
theorem genuine_deform_mutually_exclusive_with_obstructed (d : DeformationStep) :
    ¬ (isGenuineOpenDeform d ∧ isObstructedDeform d) := by
  intro ⟨hGen, hObs⟩
  have hZero : d.h1Obstruction = 0 := hGen.2.2.1
  have hPos : 0 < d.h1Obstruction := hObs.2.1
  omega

/-- **Second-Order `H¹` Obstruction Impossibility:** every `H¹`-obstructed step breaks CME (`cmeAfter > 0`). -/
theorem obstructed_deform_breaks_second_order_cme (d : DeformationStep)
    (hObs : isObstructedDeform d) :
    0 < d.cmeAfter ∧ d.cmeAfter ≠ 0 := by
  have hPos : 0 < d.h1Obstruction := hObs.2.1
  have hLe : d.h1Obstruction ≤ d.cmeAfter := hObs.2.2
  constructor <;> omega

/-- Explicit `H¹`-obstructed cocycle witness (`isCocycle = true`, `h1Obstruction = 1`). -/
def witnessObstructedCocycle : DeformationStep := ⟨true, false, 1, 1, 0⟩

/-- **First-Order Cocycle Insufficiency:** `isCocycle = true` fails to imply `cmeAfter = 0` when `h1Obstruction > 0`. -/
theorem first_order_cocycle_not_sufficient_for_cme :
    ∃ d : DeformationStep,
      d.isCocycle = true ∧ 0 < d.h1Obstruction ∧
      isObstructedDeform d ∧ d.cmeAfter ≠ 0 := by
  have hObs : isObstructedDeform witnessObstructedCocycle :=
    ⟨rfl, (by decide), (by decide)⟩
  exact ⟨witnessObstructedCocycle, rfl, (by decide), hObs,
    (obstructed_deform_breaks_second_order_cme witnessObstructedCocycle hObs).2⟩

/-! ## 3. Maurer-Cartan Moduli Closure & Ternary `L_∞` Massey Obstruction -/

/-- Discrete `L_∞` Maurer-Cartan residual record separating unary (`ℓ₁`), binary (`ℓ₂`), and ternary (`ℓ₃`) terms (ADR 0222 DM3). -/
structure LInftyDeformState where
  l1Residual : Nat
  l2Residual : Nat
  l3MasseyObstruction : Nat
  deriving DecidableEq, Repr

/-- Total discrete Maurer-Cartan residual `l1Residual + l2Residual + l3MasseyObstruction`. -/
def mcTotalResidual (s : LInftyDeformState) : Nat :=
  s.l1Residual + s.l2Residual + s.l3MasseyObstruction

/-- Exact membership on the `L_∞` Maurer-Cartan moduli locus `M_MC`. -/
def onMaurerCartanModuli (s : LInftyDeformState) : Prop :=
  s.l1Residual = 0 ∧ s.l2Residual = 0 ∧ s.l3MasseyObstruction = 0

/-- Binary DGLA truncation predicate checking only `ℓ₁ = 0` and `ℓ₂ = 0`. -/
def binaryDglaZero (s : LInftyDeformState) : Prop :=
  s.l1Residual = 0 ∧ s.l2Residual = 0

/-- **Maurer-Cartan Zero-Total Equivalence:** `onMaurerCartanModuli s` holds iff `mcTotalResidual s = 0`. -/
theorem mc_moduli_iff_zero_total (s : LInftyDeformState) :
    onMaurerCartanModuli s ↔ mcTotalResidual s = 0 := by
  unfold onMaurerCartanModuli mcTotalResidual
  constructor
  · intro h
    have h1 : s.l1Residual = 0 := h.1
    have h2 : s.l2Residual = 0 := h.2.1
    have h3 : s.l3MasseyObstruction = 0 := h.2.2
    omega
  · intro hTot
    refine ⟨?_, ?_, ?_⟩ <;> omega

/-- **Off-Moduli Residual Gap:** every state outside `M_MC` carries total residual `≥ 1`. -/
theorem off_mc_moduli_has_positive_residual (s : LInftyDeformState)
    (hOff : ¬ onMaurerCartanModuli s) : 1 ≤ mcTotalResidual s := by
  have hNe : mcTotalResidual s ≠ 0 := by
    intro hZero
    exact hOff ((mc_moduli_iff_zero_total s).mpr hZero)
  omega

/-- Concrete `L_∞` state with `ℓ₁ = 0`, `ℓ₂ = 0`, and non-zero ternary Massey obstruction `ℓ₃ = 1`. -/
def witnessMasseyObstruction : LInftyDeformState := ⟨0, 0, 1⟩

/-- **Ternary `L_∞` Massey Obstruction Separation:** vanishing `l1` and `l2` alone are insufficient for `M_MC`. -/
theorem ternary_massey_obstruction_witness :
    ∃ s : LInftyDeformState,
      s.l1Residual = 0 ∧ s.l2Residual = 0 ∧ 0 < s.l3MasseyObstruction ∧
      binaryDglaZero s ∧ ¬ onMaurerCartanModuli s ∧ 1 ≤ mcTotalResidual s := by
  have hOff : ¬ onMaurerCartanModuli witnessMasseyObstruction := by
    intro h
    unfold onMaurerCartanModuli at h
    have h3 : (1 : Nat) = 0 := h.2.2
    omega
  exact ⟨witnessMasseyObstruction, rfl, rfl, (by decide), ⟨rfl, rfl⟩, hOff,
    off_mc_moduli_has_positive_residual witnessMasseyObstruction hOff⟩

/-! ## 4. Witten-Index & Gap-Closing Stability -/

/-- Gapped verification spectrum tracking topological `validDim`, `softGap`, and `extraZeroModes` (ADR 0222 DM4). -/
structure GappedSpectrum where
  validDim : Nat
  softGap : Nat
  extraZeroModes : Nat
  deriving DecidableEq, Repr

/-- Observed zero-mode kernel dimension: `validDim` while gapped, `validDim + extraZeroModes` at gap closure. -/
def observedKernelDim (g : GappedSpectrum) : Nat :=
  if g.softGap = 0 then g.validDim + g.extraZeroModes else g.validDim

/-- Single coupling perturbation updating `softGap` and `extraZeroModes` while fixing `validDim`. -/
structure CouplingDeformStep where
  nextGap : Nat → Nat
  nextExtra : Nat → Nat

/-- Apply one coupling perturbation to a `GappedSpectrum`. -/
def applyCouplingStep (c : CouplingDeformStep) (g : GappedSpectrum) : GappedSpectrum :=
  ⟨g.validDim, c.nextGap g.softGap, c.nextExtra g.extraZeroModes⟩

/-- Fold a finite coupling path onto a `GappedSpectrum`. -/
def applyCouplingPath : List CouplingDeformStep → GappedSpectrum → GappedSpectrum
  | [], g => g
  | c :: cs, g => applyCouplingPath cs (applyCouplingStep c g)

/-- Inductive certificate that a coupling path maintains `0 < softGap` at every step. -/
inductive GappedPath : List CouplingDeformStep → GappedSpectrum → Prop where
  | nil (g : GappedSpectrum) (hPos : 0 < g.softGap) : GappedPath [] g
  | cons (c : CouplingDeformStep) (cs : List CouplingDeformStep) (g : GappedSpectrum)
      (hPos : 0 < g.softGap) (hRest : GappedPath cs (applyCouplingStep c g)) :
      GappedPath (c :: cs) g

/-- **Kato-Rellich Gap Protection:** `0 < g.softGap` preserves `observedKernelDim g = g.validDim`. -/
theorem positive_gap_preserves_witten_kernel (g : GappedSpectrum) (hGap : 0 < g.softGap) :
    observedKernelDim g = g.validDim := by
  unfold observedKernelDim
  have hNe : g.softGap ≠ 0 := by omega
  exact ite_eq_right hNe

/-- **Critical Gap-Closing Jump:** `g.softGap = 0` with `0 < g.extraZeroModes` strictly raises kernel dimension. -/
theorem gap_closing_jumps_kernel_dim (g : GappedSpectrum)
    (hZero : g.softGap = 0) (hExtra : 0 < g.extraZeroModes) :
    g.validDim < observedKernelDim g := by
  unfold observedKernelDim
  rw [ite_eq_left hZero]
  omega

/-- **Witten-Index Lower Bound:** `observedKernelDim g` is always bounded below by `g.validDim`. -/
theorem observedKernelDim_ge_validDim (g : GappedSpectrum) :
    g.validDim ≤ observedKernelDim g := by
  unfold observedKernelDim
  by_cases h : g.softGap = 0
  · rw [ite_eq_left h]; omega
  · rw [ite_eq_right h]; exact Nat.le_refl _

/-- **Coupling-Path Witten-Index Invariance:** induction along any gapped coupling path preserves the index. -/
theorem coupling_path_preserves_index (path : List CouplingDeformStep)
    (g : GappedSpectrum) (hPath : GappedPath path g) :
    observedKernelDim (applyCouplingPath path g) = observedKernelDim g ∧
    observedKernelDim (applyCouplingPath path g) = g.validDim := by
  induction hPath with
  | nil g0 hPos =>
    have hEq : observedKernelDim g0 = g0.validDim :=
      positive_gap_preserves_witten_kernel g0 hPos
    exact ⟨rfl, hEq⟩
  | cons c cs g0 hPos _ ih =>
    have hStart : observedKernelDim g0 = g0.validDim :=
      positive_gap_preserves_witten_kernel g0 hPos
    have hEnd : observedKernelDim (applyCouplingPath cs (applyCouplingStep c g0)) =
        g0.validDim := ih.2
    exact ⟨hEnd.trans hStart.symm, hEnd⟩

/-! ## 5. Simultaneous `(Φ, g, S)` Co-Evolution Soundness -/

/-- Joint co-evolving formalism state pairing `(Φ, g, S)` coordinates with four moduli defects (ADR 0222 DM5). -/
structure CoevolvingSystem where
  fieldState : Nat
  macroCoupling : Nat
  actionParam : Nat
  cmeDefect : Nat
  quantumAnomaly : Nat
  diracDefect : Nat
  wardDefect : Nat
  deriving DecidableEq, Repr

/-- Joint moduli soundness predicate requiring all four defects to vanish. -/
def onSoundModuli (s : CoevolvingSystem) : Prop :=
  s.cmeDefect = 0 ∧ s.quantumAnomaly = 0 ∧ s.diracDefect = 0 ∧ s.wardDefect = 0

/-- Coupled Maurer-Cartan co-evolution step shifting `(fieldState, macroCoupling, actionParam)` while conserving all four defects. -/
def mcCoevolveStep (dField dCoupling dAction : Nat) (s : CoevolvingSystem) : CoevolvingSystem :=
  ⟨s.fieldState + dField, s.macroCoupling + dCoupling, s.actionParam + dAction,
   s.cmeDefect, s.quantumAnomaly, s.diracDefect, s.wardDefect⟩

/-- Iterated `n`-step simultaneous `(Φ, g, S)` co-evolution trajectory. -/
def mcCoevolveFlow (dField dCoupling dAction : Nat) :
    Nat → CoevolvingSystem → CoevolvingSystem
  | 0, s => s
  | n + 1, s => mcCoevolveStep dField dCoupling dAction
      (mcCoevolveFlow dField dCoupling dAction n s)

/-- Projection from `CoevolvingSystem` onto ADR 0220 `BvActionState`. -/
def CoevolvingSystem.toBvActionState (s : CoevolvingSystem) : BvActionState :=
  ⟨s.cmeDefect, s.quantumAnomaly, s.actionParam⟩

/-- **Exact Simultaneous Coordinate Evolution:** after `n` steps, fields, couplings, and action advance by `dF * n`, `dG * n`, `dS * n`. -/
theorem mcCoevolveFlow_coordinates (dF dG dS n : Nat) (s : CoevolvingSystem) :
    (mcCoevolveFlow dF dG dS n s).fieldState = s.fieldState + dF * n ∧
    (mcCoevolveFlow dF dG dS n s).macroCoupling = s.macroCoupling + dG * n ∧
    (mcCoevolveFlow dF dG dS n s).actionParam = s.actionParam + dS * n := by
  induction n with
  | zero => exact ⟨rfl, rfl, rfl⟩
  | succ k ih =>
    change (mcCoevolveFlow dF dG dS k s).fieldState + dF = s.fieldState + (dF * k + dF) ∧
      (mcCoevolveFlow dF dG dS k s).macroCoupling + dG = s.macroCoupling + (dG * k + dG) ∧
      (mcCoevolveFlow dF dG dS k s).actionParam + dS = s.actionParam + (dS * k + dS)
    refine ⟨?_, ?_, ?_⟩
    · rw [ih.1]; exact Nat.add_assoc _ _ _
    · rw [ih.2.1]; exact Nat.add_assoc _ _ _
    · rw [ih.2.2]; exact Nat.add_assoc _ _ _

/-- **Iterated Simultaneous `(Φ, g, S)` Co-Evolution Soundness:** `onSoundModuli` persists across `n` steps as all three layers evolve. -/
theorem simultaneous_coevolution_preserves_soundness_iterated
    (dF dG dS n : Nat) (s : CoevolvingSystem) (hSound : onSoundModuli s) :
    onSoundModuli (mcCoevolveFlow dF dG dS n s) ∧
    (mcCoevolveFlow dF dG dS n s).fieldState = s.fieldState + dF * n ∧
    (mcCoevolveFlow dF dG dS n s).macroCoupling = s.macroCoupling + dG * n ∧
    (mcCoevolveFlow dF dG dS n s).actionParam = s.actionParam + dS * n := by
  have hSoundN : onSoundModuli (mcCoevolveFlow dF dG dS n s) := by
    induction n with
    | zero => exact hSound
    | succ _ ih =>
      unfold onSoundModuli at ih ⊢
      simp only [mcCoevolveFlow, mcCoevolveStep]
      exact ih
  have hCoords := mcCoevolveFlow_coordinates dF dG dS n s
  exact ⟨hSoundN, hCoords.1, hCoords.2.1, hCoords.2.2⟩

/-- **Simultaneous Co-Evolution 't Hooft Anomaly Matching:** `quantumAnomaly` matches UV across all `n` steps. -/
theorem simultaneous_coevolution_thooft_matching
    (dF dG dS n : Nat) (s : CoevolvingSystem) :
    (mcCoevolveFlow dF dG dS n s).quantumAnomaly = s.quantumAnomaly := by
  induction n with
  | zero => rfl
  | succ _ ih =>
    simp only [mcCoevolveFlow, mcCoevolveStep]
    exact ih

/-- **ADR 0220 Quantum BV Soundness Bridge:** sound simultaneous co-evolution preserves `bvQuantumSound` for all `n`. -/
theorem coevolving_sound_implies_bvQuantumSound
    (dF dG dS n : Nat) (s : CoevolvingSystem) (hSound : onSoundModuli s) :
    bvQuantumSound (mcCoevolveFlow dF dG dS n s).toBvActionState := by
  have hN :=
    (simultaneous_coevolution_preserves_soundness_iterated dF dG dS n s hSound).1
  exact ⟨hN.1, hN.2.1⟩

/-! ## 6. Quantum BV Counterterm Repair vs. Irreparable Anomaly -/

/-- Quantum BV 1-loop deformation comparing raw anomaly against exact counterterm capacity (ADR 0222 DM6). -/
structure QuantumDeform where
  rawLoopAnomaly : Nat
  exactCountertermCapacity : Nat
  deriving DecidableEq, Repr

/-- Irreducible cohomological anomaly `[Δ_BV S₁] ∈ H¹(s_BV)` remaining after optimal counterterm subtraction. -/
def irreducibleAnomaly (q : QuantumDeform) : Nat :=
  q.rawLoopAnomaly - q.exactCountertermCapacity

/-- Quantum Master Equation restoration predicate (`irreducibleAnomaly q = 0`). -/
def qmeRestored (q : QuantumDeform) : Prop := irreducibleAnomaly q = 0

/-- **Exact Counterterm QME Restoration:** sufficient counterterm capacity cancels the raw 1-loop anomaly. -/
theorem exact_counterterm_restores_qme (q : QuantumDeform)
    (hCap : q.rawLoopAnomaly ≤ q.exactCountertermCapacity) :
    irreducibleAnomaly q = 0 := by
  unfold irreducibleAnomaly
  omega

/-- **Irreparable Non-Exact Fujikawa Anomaly:** excess raw anomaly leaves a strictly positive irreducible class. -/
theorem nonexact_anomaly_irreparable (q : QuantumDeform)
    (hExceed : q.exactCountertermCapacity < q.rawLoopAnomaly) :
    0 < irreducibleAnomaly q := by
  unfold irreducibleAnomaly
  omega

/-- **QME Restoration Characterization:** `qmeRestored q` holds iff `rawLoopAnomaly ≤ exactCountertermCapacity`. -/
theorem qme_restored_iff_counterterm_sufficient (q : QuantumDeform) :
    qmeRestored q ↔ q.rawLoopAnomaly ≤ q.exactCountertermCapacity := by
  unfold qmeRestored irreducibleAnomaly
  constructor <;> intro h <;> omega

/-- Concrete witnesses separating exact counterterm repair from irreparable Fujikawa anomaly. -/
def witnessRepairedQme : QuantumDeform := ⟨1, 1⟩
def witnessIrreparableAnomaly : QuantumDeform := ⟨2, 1⟩

/-- **Counterterm Repair vs. Irreparable Anomaly Separation:** both regimes are strictly inhabited. -/
theorem counterterm_repair_vs_fujikawa_separation :
    (∃ q : QuantumDeform, 0 < q.rawLoopAnomaly ∧ qmeRestored q) ∧
    (∃ q : QuantumDeform, 0 < irreducibleAnomaly q ∧ ¬ qmeRestored q) := by
  have hPos : 0 < irreducibleAnomaly witnessIrreparableAnomaly :=
    nonexact_anomaly_irreparable witnessIrreparableAnomaly (by decide)
  have hNot : ¬ qmeRestored witnessIrreparableAnomaly := by
    intro hZero
    unfold qmeRestored at hZero
    omega
  exact ⟨⟨witnessRepairedQme, (by decide),
      exact_counterterm_restores_qme witnessRepairedQme (by decide)⟩,
    ⟨witnessIrreparableAnomaly, hPos, hNot⟩⟩

/-! ## 7. Cobordism Surgery & Exact Euler-Poincare Balance (`Int`) -/

/-- Cellular and rational-Betti rank counts `(V, E, F, b₀, b₁, b₂)` under cobordism surgery (ADR 0222 DM7). -/
structure CellCounts where
  V : Int
  E : Int
  F : Int
  b0 : Int
  b1 : Int
  b2 : Int
  deriving DecidableEq, Repr

/-- Exact integer Euler-Poincare balance `V - E + F = b₀ - b₁ + b₂`. -/
def eulerBalanced (c : CellCounts) : Prop :=
  c.V - c.E + c.F = c.b0 - c.b1 + c.b2

/-- Instanton bridge surgery (`E + 1`, `b₀ - 1`). -/
def bridgeSurgery (c : CellCounts) : CellCounts :=
  ⟨c.V, c.E + 1, c.F, c.b0 - 1, c.b1, c.b2⟩

/-- Dual-route loop surgery (`E + 1`, `b₁ + 1`). -/
def loopSurgery (c : CellCounts) : CellCounts :=
  ⟨c.V, c.E + 1, c.F, c.b0, c.b1 + 1, c.b2⟩

/-- 2-cell reconciliation surgery (`F + 1`, `b₁ - 1`). -/
def twocellReconcileSurgery (c : CellCounts) : CellCounts :=
  ⟨c.V, c.E, c.F + 1, c.b0, c.b1 - 1, c.b2⟩

/-- `RP²` torsion-attachment surgery adding Euler-balanced cells `(dV, dE, dF)` with unchanged rational Betti ranks. -/
def rp2TorsionSurgery (dV dE dF : Int) (c : CellCounts) : CellCounts :=
  ⟨c.V + dV, c.E + dE, c.F + dF, c.b0, c.b1, c.b2⟩

/-- Elementary topology-changing cobordism surgery operation on `CellCounts`. -/
inductive CobordismOp : Type where
  | bridge : CobordismOp
  | loop : CobordismOp
  | twocell : CobordismOp
  | rp2Torsion (dV dE dF : Int) (hBalanced : dV - dE + dF = 0) : CobordismOp

/-- Apply a single cobordism surgery operation to `CellCounts`. -/
def applyCobordismOp : CobordismOp → CellCounts → CellCounts
  | .bridge, c => bridgeSurgery c
  | .loop, c => loopSurgery c
  | .twocell, c => twocellReconcileSurgery c
  | .rp2Torsion dV dE dF _, c => rp2TorsionSurgery dV dE dF c

/-- Fold a finite sequence of cobordism surgeries onto `CellCounts`. -/
def applyCobordismChain : List CobordismOp → CellCounts → CellCounts
  | [], c => c
  | op :: ops, c => applyCobordismChain ops (applyCobordismOp op c)

/-- **Instanton Bridge Conservation:** `E + 1`, `b₀ - 1` preserves `eulerBalanced`. -/
theorem bridge_surgery_preserves_euler_balance (c : CellCounts) (hBal : eulerBalanced c) :
    eulerBalanced (bridgeSurgery c) := by
  unfold eulerBalanced at hBal ⊢
  unfold bridgeSurgery
  dsimp only
  omega

/-- **Dual-Route Loop Conservation:** `E + 1`, `b₁ + 1` preserves `eulerBalanced`. -/
theorem loop_surgery_preserves_euler_balance (c : CellCounts) (hBal : eulerBalanced c) :
    eulerBalanced (loopSurgery c) := by
  unfold eulerBalanced at hBal ⊢
  unfold loopSurgery
  dsimp only
  omega

/-- **2-Cell Reconciliation Conservation:** `F + 1`, `b₁ - 1` preserves `eulerBalanced`. -/
theorem twocell_reconcile_preserves_euler_balance (c : CellCounts) (hBal : eulerBalanced c) :
    eulerBalanced (twocellReconcileSurgery c) := by
  unfold eulerBalanced at hBal ⊢
  unfold twocellReconcileSurgery
  dsimp only
  omega

/-- **`RP²` Torsion-Surgery Conservation:** balanced cells (`dV - dE + dF = 0`) with unchanged rational Betti ranks preserve `eulerBalanced`. -/
theorem rp2_torsion_surgery_preserves_euler_balance (dV dE dF : Int)
    (hZero : dV - dE + dF = 0) (c : CellCounts) (hBal : eulerBalanced c) :
    eulerBalanced (rp2TorsionSurgery dV dE dF c) := by
  unfold eulerBalanced at hBal ⊢
  unfold rp2TorsionSurgery
  dsimp only
  omega

/-- **Iterated Cobordism-Chain Conservation:** any finite sequence of surgeries preserves `eulerBalanced`. -/
theorem cobordism_chain_preserves_euler_balance (ops : List CobordismOp) :
    ∀ c : CellCounts, eulerBalanced c →
      eulerBalanced (applyCobordismChain ops c) := by
  induction ops with
  | nil =>
    intro c hBal
    exact hBal
  | cons op rest ih =>
    intro c hBal
    change eulerBalanced (applyCobordismChain rest (applyCobordismOp op c))
    apply ih (applyCobordismOp op c)
    cases op with
    | bridge => exact bridge_surgery_preserves_euler_balance c hBal
    | loop => exact loop_surgery_preserves_euler_balance c hBal
    | twocell => exact twocell_reconcile_preserves_euler_balance c hBal
    | rp2Torsion dV dE dF hZero =>
      exact rp2_torsion_surgery_preserves_euler_balance dV dE dF hZero c hBal

end Noetarium.Field

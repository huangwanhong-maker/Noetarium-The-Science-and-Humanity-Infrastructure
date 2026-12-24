import Noetarium.Field.VerificationInvariants

/-!
# Noetarium.Field.PhysicalProofEngines

Formalisation of dynamical systems as physical proof assistants, substrate
obstructions, dissipative Lindblad DFS attraction, hybrid kernel soundness, and
multi-objective Pareto frontiers (ADR 0221):
1. Eight-class dynamical substrate capability profile (`SubstrateClass`,
   `SubstrateCapabilities`, `profileOf`, `DynamicalProofRealizer`) proving no
   single standalone substrate satisfies all six axes (`no_single_substrate_all_six`).
2. Well-mixed bosonic order-loss obstruction (`OrderedArgPair`, `MultisetArgPair`,
   `toMultiset`, `WellMixedOrderObstruction`) vs. injective 1D polymer tethering
   (`polymer_tethered_order_faithful`).
3. Linear-optics superposition obstruction (`IsLinearOp`, `depSwitch`) proving
   passive linear interferometers cannot compute field-dependent bilinear switching.
4. Dissipative GKSL/Lindblad DFS mass contraction (`DfsState`, `dfsPurifyStep`,
   `dfsFlow`): trace conservation, monotonicity, pure-valid absorbing fixed point,
   finite-time attraction (`lindblad_dfs_attraction`), and finite-`T` bath leakage
   (`thermal_soundness_lower_bound`).
5. **Flagship Hybrid Physical-Discovery + de Bruijn Kernel Zero-Leakage Soundness**
   (`CandidateTrace`, `hybridAccept`, `hybridAdmitted`) for single traces and
   inductive batches, completeness on proposed valid traces, and strict dominance
   over raw noisy physical engines.
6. Three-axis `(energy, latency, error)` strict Pareto order (`PerfVector`,
   `paretoDom`, `paretoIncomparable`), proving strict partial-order laws and
   Pareto non-collapse between digital kernels, analog relaxers, and hybrids.
-/

universe u

namespace Noetarium.Field

/-! ## 1. Eight-Class Dynamical Substrate Capability Profile -/

/-- Canonical eight-class taxonomy of physical proof-engine substrates (ADR 0221 DP1). -/
inductive SubstrateClass : Type where
  | discreteAutomaton : SubstrateClass
  | analogThermodynamic : SubstrateClass
  | molecularCRNPolymer : SubstrateClass
  | photonicInterferometer : SubstrateClass
  | fluidMorphological : SubstrateClass
  | neuromorphicSpiking : SubstrateClass
  | adiabaticQuantum : SubstrateClass
  | openQuantumLindbladDFS : SubstrateClass
  deriving DecidableEq, Repr

/-- Six structural verification and discovery axes evaluated across physical substrates. -/
structure SubstrateCapabilities where
  diracCoupling : Bool
  noncommBinding : Bool
  wardConservation : Bool
  wilsonHolonomy : Bool
  autoRelaxSearch : Bool
  zeroErrorT0 : Bool
  deriving DecidableEq, Repr

/-- Conjunction of all six structural capability axes. -/
def SubstrateCapabilities.allSix (cap : SubstrateCapabilities) : Bool :=
  cap.diracCoupling && cap.noncommBinding && cap.wardConservation &&
  cap.wilsonHolonomy && cap.autoRelaxSearch && cap.zeroErrorT0

/-- Structural capability matrix across the eight physical substrate classes
    (`dirac, noncomm, ward, wilson, autoRelax, zeroErrorT0`). -/
def profileOf : SubstrateClass → SubstrateCapabilities
  | .discreteAutomaton      => ⟨true,  true,  true,  false, false, true⟩
  | .analogThermodynamic    => ⟨true,  false, false, false, true,  false⟩
  | .molecularCRNPolymer    => ⟨true,  true,  true,  false, true,  false⟩
  | .photonicInterferometer => ⟨false, true,  true,  true,  true,  false⟩
  | .fluidMorphological     => ⟨true,  true,  true,  false, true,  false⟩
  | .neuromorphicSpiking    => ⟨true,  true,  false, false, true,  false⟩
  | .adiabaticQuantum       => ⟨true,  true,  true,  true,  false, false⟩
  | .openQuantumLindbladDFS => ⟨true,  true,  true,  true,  true,  false⟩

/-- Distinguishes the seven non-discrete physical substrates from discrete automata. -/
def isContinuousSubstrate : SubstrateClass → Bool
  | .discreteAutomaton => false
  | _ => true

/-- Abstract dynamical proof realizer pairing a substrate class with state space
    `S`, transition map `step`, defect readout `defect`, and validity `valid`. -/
structure DynamicalProofRealizer (S : Type u) where
  substrate : SubstrateClass
  step : S → S
  defect : S → Nat
  valid : S → Prop
  zeroDefectSound : ∀ x : S, defect x = 0 → valid x

/-- Discrete-automaton realization of the ADR 0220 four-locus BPS Hamiltonian. -/
def fourLocusRealizer : DynamicalProofRealizer FourLocusState where
  substrate := .discreteAutomaton
  step := fun s => s
  defect := totalDefectEnergy
  valid := fourLocusVerified
  zeroDefectSound := fun s hZero => (fourLocus_iff_totalEnergyZero s).mpr hZero

/-- Every standalone substrate class evaluates `allSix` to `false`. -/
theorem profileOf_allSix_false (s : SubstrateClass) :
    (profileOf s).allSix = false := by
  cases s <;> rfl

/-- **No Single Substrate Satisfies All Six Axes:** exact case exhaustion over
    all eight canonical classes proves the architectural necessity of hybridization. -/
theorem no_single_substrate_all_six (s : SubstrateClass) :
    ¬ ((profileOf s).diracCoupling = true ∧
       (profileOf s).noncommBinding = true ∧
       (profileOf s).wardConservation = true ∧
       (profileOf s).wilsonHolonomy = true ∧
       (profileOf s).autoRelaxSearch = true ∧
       (profileOf s).zeroErrorT0 = true) := by
  intro h
  cases s with
  | discreteAutomaton      => exact Bool.noConfusion (h.2.2.2.2.1 : false = true)
  | analogThermodynamic    => exact Bool.noConfusion (h.2.2.2.2.2 : false = true)
  | molecularCRNPolymer    => exact Bool.noConfusion (h.2.2.2.2.2 : false = true)
  | photonicInterferometer => exact Bool.noConfusion (h.2.2.2.2.2 : false = true)
  | fluidMorphological     => exact Bool.noConfusion (h.2.2.2.2.2 : false = true)
  | neuromorphicSpiking    => exact Bool.noConfusion (h.2.2.2.2.2 : false = true)
  | adiabaticQuantum       => exact Bool.noConfusion (h.2.2.2.2.2 : false = true)
  | openQuantumLindbladDFS => exact Bool.noConfusion (h.2.2.2.2.2 : false = true)

/-- **Discrete Automaton Tradeoff:** achieves `zeroErrorT0 = true` without
    autonomous physical relaxation (`autoRelaxSearch = false`). -/
theorem discrete_automaton_zero_error_no_relax :
    (profileOf .discreteAutomaton).zeroErrorT0 = true ∧
    (profileOf .discreteAutomaton).autoRelaxSearch = false :=
  ⟨rfl, rfl⟩

/-- **Continuous Substrates Require Kernel Guard:** every non-discrete physical
    substrate fails standalone zero-error `T = 0` soundness. -/
theorem continuous_substrates_need_kernel_guard (s : SubstrateClass)
    (hCont : isContinuousSubstrate s = true) :
    (profileOf s).zeroErrorT0 = false := by
  cases s with
  | discreteAutomaton      => exact Bool.noConfusion (hCont : false = true)
  | analogThermodynamic    => rfl
  | molecularCRNPolymer    => rfl
  | photonicInterferometer => rfl
  | fluidMorphological     => rfl
  | neuromorphicSpiking    => rfl
  | adiabaticQuantum       => rfl
  | openQuantumLindbladDFS => rfl

/-- **Hybrid Substrate Complementarity:** pairing a discrete automaton kernel
    with an open-quantum Lindblad DFS engine jointly covers all six axes. -/
theorem hybrid_pair_covers_all_six :
    let d := profileOf .discreteAutomaton
    let q := profileOf .openQuantumLindbladDFS
    (d.diracCoupling || q.diracCoupling) = true ∧
    (d.noncommBinding || q.noncommBinding) = true ∧
    (d.wardConservation || q.wardConservation) = true ∧
    (d.wilsonHolonomy || q.wilsonHolonomy) = true ∧
    (d.autoRelaxSearch || q.autoRelaxSearch) = true ∧
    (d.zeroErrorT0 || q.zeroErrorT0) = true :=
  ⟨rfl, rfl, rfl, rfl, rfl, rfl⟩

/-- **Four-Locus Realizer Ground-State Equivalence:** vanishing defect of
    `fourLocusRealizer` is equivalent to `fourLocusVerified`. -/
theorem fourLocusRealizer_zero_iff_verified (s : FourLocusState) :
    fourLocusRealizer.defect s = 0 ↔ fourLocusRealizer.valid s :=
  (fourLocus_iff_totalEnergyZero s).symm

/-! ## 2. Well-Mixed Bosonic Order-Loss Obstruction vs. 1D Polymer Tethering -/

/-- Ordered binary application pair `(first, second)` for non-commutative `f(a, b)`. -/
structure OrderedArgPair where
  first : Nat
  second : Nat
  deriving DecidableEq, Repr

/-- Commutative well-mixed multiset projection `(lo, hi)` erasing argument order. -/
structure MultisetArgPair where
  lo : Nat
  hi : Nat
  deriving DecidableEq, Repr

/-- Project ordered pair `(a, b)` onto its unordered multiset `(min a b, max a b)`. -/
def toMultiset (p : OrderedArgPair) : MultisetArgPair :=
  if p.first ≤ p.second then ⟨p.first, p.second⟩ else ⟨p.second, p.first⟩

/-- Argument swap `(a, b) ↦ (b, a)`. -/
def swapArgs (p : OrderedArgPair) : OrderedArgPair := ⟨p.second, p.first⟩

/-- 1D polymer-tethered sequence encoding preserving Cuntz-Toeplitz binding order. -/
def polymerEncode (p : OrderedArgPair) : List Nat := [p.first, p.second]

/-- First-monomer readout on a 1D polymer chain. -/
def polymerFirst : List Nat → Nat
  | a :: _ => a
  | [] => 0

/-- Second-monomer readout on a 1D polymer chain. -/
def polymerSecond : List Nat → Nat
  | _ :: b :: _ => b
  | _ => 0

/-- Certified witness of a well-mixed bosonic order-loss collision. -/
structure WellMixedOrderObstruction where
  lhs : OrderedArgPair
  rhs : OrderedArgPair
  distinct : lhs ≠ rhs
  sameMultiset : toMultiset lhs = toMultiset rhs

/-- The multiset projection always returns a sorted pair `lo ≤ hi`. -/
theorem toMultiset_sorted (p : OrderedArgPair) :
    (toMultiset p).lo ≤ (toMultiset p).hi := by
  cases p with
  | mk a b =>
    change (if a ≤ b then MultisetArgPair.mk a b else MultisetArgPair.mk b a).lo ≤
      (if a ≤ b then MultisetArgPair.mk a b else MultisetArgPair.mk b a).hi
    by_cases h : a ≤ b
    · rw [ite_eq_left h]; exact h
    · rw [ite_eq_right h]; dsimp only; omega

/-- **Well-Mixed Swap Collision:** commutative mass-action projection collides
    every `(a, b)` with its swapped counterpart `(b, a)`. -/
theorem well_mixed_collides_swapped_args (a b : Nat) :
    toMultiset ⟨a, b⟩ = toMultiset ⟨b, a⟩ := by
  change (if a ≤ b then MultisetArgPair.mk a b else MultisetArgPair.mk b a) =
    (if b ≤ a then MultisetArgPair.mk b a else MultisetArgPair.mk a b)
  by_cases h1 : a ≤ b
  · by_cases h2 : b ≤ a
    · rw [ite_eq_left h1, ite_eq_left h2]
      have hEq : a = b := by omega
      rw [hEq]
    · rw [ite_eq_left h1, ite_eq_right h2]
  · have h2 : b ≤ a := by omega
    rw [ite_eq_right h1, ite_eq_left h2]

/-- Canonical non-Weyl well-mixed CRN collision witness separating `⟨0, 1⟩` and `⟨1, 0⟩`. -/
def canonicalOrderObstruction : WellMixedOrderObstruction where
  lhs := ⟨0, 1⟩
  rhs := ⟨1, 0⟩
  distinct := by
    intro hEq
    have hFirst : (0 : Nat) = 1 := congrArg OrderedArgPair.first hEq
    omega
  sameMultiset := well_mixed_collides_swapped_args 0 1

/-- **Well-Mixed Bosonic Order-Loss Obstruction:** distinct ordered applications
    `p ≠ q` project to identical well-mixed multisets, obstructing faithful
    non-commutative de Bruijn binding in well-mixed CRNs. -/
theorem well_mixed_order_obstruction :
    ∃ p q : OrderedArgPair, p ≠ q ∧ toMultiset p = toMultiset q :=
  ⟨canonicalOrderObstruction.lhs, canonicalOrderObstruction.rhs,
    canonicalOrderObstruction.distinct, canonicalOrderObstruction.sameMultiset⟩

/-- **1D Polymer-Tethered Order Faithfulness:** polymer sequence encoding is
    strictly injective (`p = q ↔ polymerEncode p = polymerEncode q`). -/
theorem polymer_tethered_order_faithful (p q : OrderedArgPair) :
    p = q ↔ polymerEncode p = polymerEncode q := by
  constructor
  · intro h; rw [h]
  · intro h
    cases p with
    | mk a b =>
      cases q with
      | mk c d =>
        have hFirst : a = c := congrArg polymerFirst h
        have hSecond : b = d := congrArg polymerSecond h
        rw [hFirst, hSecond]

/-- **Polymer Separation of Swapped Arguments:** whenever `a ≠ b`, 1D polymer
    tethering distinguishes `(a, b)` from `(b, a)`. -/
theorem polymer_distinguishes_swapped_distinct (a b : Nat) (hNe : a ≠ b) :
    polymerEncode ⟨a, b⟩ ≠ polymerEncode ⟨b, a⟩ := by
  intro hEq
  have hPair : (⟨a, b⟩ : OrderedArgPair) = ⟨b, a⟩ :=
    (polymer_tethered_order_faithful ⟨a, b⟩ ⟨b, a⟩).mpr hEq
  exact hNe (congrArg OrderedArgPair.first hPair)

/-! ## 3. Linear-Optics Superposition Obstruction to Dependent Switching -/

/-- Additive superposition property of passive linear optical operators on `Nat`. -/
def IsLinearOp (f : Nat → Nat) : Prop :=
  ∀ x y : Nat, f (x + y) = f x + f y

/-- Dependent bilinear switching readout `depSwitch x y = x * y` (Kerr coupling). -/
def depSwitch (x y : Nat) : Nat := x * y

/-- **Vacuum Preservation:** every additive linear operator satisfies `f 0 = 0`. -/
theorem linear_op_preserves_zero (f : Nat → Nat) (hLin : IsLinearOp f) :
    f 0 = 0 := by
  have h0 : f (0 + 0) = f 0 + f 0 := hLin 0 0
  change f 0 = f 0 + f 0 at h0
  omega

/-- **Homogeneous Scaling:** every additive linear operator scales right factors. -/
theorem linear_op_scales_right (f : Nat → Nat) (hLin : IsLinearOp f) (x n : Nat) :
    f (x * n) = f x * n := by
  induction n with
  | zero =>
    change f 0 = 0
    exact linear_op_preserves_zero f hLin
  | succ k ih =>
    change f (x * k + x) = f x * k + f x
    rw [hLin (x * k) x, ih]

/-- **Linear-Optics Obstruction to Dependent Switching:** no additive linear
    operator satisfies `∀ x, f x = depSwitch x x = x * x`, formalizing why
    linear interferometers require Kerr `χ⁽³⁾` nonlinearity for Dirac coupling. -/
theorem linear_optics_cannot_compute_dependent_switch :
    ¬ ∃ f : Nat → Nat, IsLinearOp f ∧ ∀ x : Nat, f x = depSwitch x x := by
  intro ⟨f, hLin, hSq⟩
  have h1 : f 1 = 1 := hSq 1
  have h2 : f 2 = 4 := hSq 2
  have hAdd : f (1 + 1) = f 1 + f 1 := hLin 1 1
  change f 2 = f 1 + f 1 at hAdd
  omega

/-- **Bilinear Cross-Term Obstruction:** `depSwitch` violates joint additivity. -/
theorem depSwitch_violates_joint_superposition :
    depSwitch (1 + 1) (1 + 1) ≠ depSwitch 1 1 + depSwitch 1 1 := by
  unfold depSwitch
  omega

/-! ## 4. Dissipative Lindblad DFS Attraction & Thermal Soundness Bound -/

/-- Discrete Lindblad mass partition between valid DFS (`validMass`) and error
    subspace (`invalidMass`), with conserved trace `validMass + invalidMass`. -/
structure DfsState where
  validMass : Nat
  invalidMass : Nat
  deriving DecidableEq, Repr

/-- Discrete trace `Tr(ρ) = validMass + invalidMass`. -/
def DfsState.totalTrace (s : DfsState) : Nat := s.validMass + s.invalidMass

/-- Pure valid-proof DFS condition (`invalidMass = 0`). -/
def DfsState.isPureValid (s : DfsState) : Prop := s.invalidMass = 0

/-- Single trace-preserving Lindblad purification step pumping up to `pump` units
    of invalid defect mass into the valid DFS. -/
def dfsPurifyStep (pump : Nat) (s : DfsState) : DfsState :=
  if pump ≤ s.invalidMass then
    { validMass := s.validMass + pump, invalidMass := s.invalidMass - pump }
  else
    { validMass := s.validMass + s.invalidMass, invalidMass := 0 }

/-- Iterated `n`-step dissipative Lindblad DFS evolution. -/
def dfsFlow (pump : Nat) : Nat → DfsState → DfsState
  | 0, s => s
  | n + 1, s => dfsPurifyStep pump (dfsFlow pump n s)

/-- Single finite-temperature thermal-bath excitation step moving up to `bathExcite`
    units of valid DFS mass into the invalid error subspace. -/
def thermalBathStep (bathExcite : Nat) (s : DfsState) : DfsState :=
  if bathExcite ≤ s.validMass then
    { validMass := s.validMass - bathExcite, invalidMass := s.invalidMass + bathExcite }
  else
    { validMass := 0, invalidMass := s.invalidMass + s.validMass }

private theorem dfsPurifyStep_trace (pump : Nat) (s : DfsState) :
    (dfsPurifyStep pump s).totalTrace = s.totalTrace := by
  unfold dfsPurifyStep DfsState.totalTrace
  by_cases h : pump ≤ s.invalidMass
  · rw [ite_eq_left h]; dsimp only; omega
  · rw [ite_eq_right h]; dsimp only; omega

private theorem dfsPurifyStep_invalid_le (pump : Nat) (s : DfsState) :
    (dfsPurifyStep pump s).invalidMass ≤ s.invalidMass := by
  unfold dfsPurifyStep
  by_cases h : pump ≤ s.invalidMass
  · rw [ite_eq_left h]; dsimp only; omega
  · rw [ite_eq_right h]; dsimp only; omega

private theorem dfsPurifyStep_valid_ge (pump : Nat) (s : DfsState) :
    s.validMass ≤ (dfsPurifyStep pump s).validMass := by
  unfold dfsPurifyStep
  by_cases h : pump ≤ s.invalidMass
  · rw [ite_eq_left h]; dsimp only; omega
  · rw [ite_eq_right h]; dsimp only; omega

private theorem dfs_invalid_bound (pump n : Nat) (hPump : 0 < pump) (s : DfsState) :
    (dfsFlow pump n s).invalidMass ≤ s.invalidMass - n := by
  induction n with
  | zero =>
    change s.invalidMass ≤ s.invalidMass - 0
    omega
  | succ k ih =>
    change (dfsPurifyStep pump (dfsFlow pump k s)).invalidMass ≤ s.invalidMass - (k + 1)
    unfold dfsPurifyStep
    by_cases h : pump ≤ (dfsFlow pump k s).invalidMass
    · rw [ite_eq_left h]; dsimp only; omega
    · rw [ite_eq_right h]; dsimp only; omega

/-- **Iterated Trace Conservation (`Tr(ρ(n)) = Tr(ρ(0))`):** Lindblad DFS
    purification conserves total probability mass across all step counts `n`. -/
theorem dfs_trace_conserved (pump n : Nat) (s : DfsState) :
    (dfsFlow pump n s).totalTrace = s.totalTrace := by
  induction n with
  | zero => rfl
  | succ k ih =>
    change (dfsPurifyStep pump (dfsFlow pump k s)).totalTrace = s.totalTrace
    rw [dfsPurifyStep_trace pump (dfsFlow pump k s), ih]

/-- **Monotone Invalid-Mass Contraction:** invalid-subspace mass is monotone
    non-increasing along Lindblad DFS evolution (`m ≤ n`). -/
theorem dfs_invalid_monotone_nonincreasing (pump m n : Nat) (s : DfsState) :
    m ≤ n → (dfsFlow pump n s).invalidMass ≤ (dfsFlow pump m s).invalidMass := by
  induction n with
  | zero =>
    intro hLe; have hM : m = 0 := by omega
    rw [hM]; exact Nat.le_refl _
  | succ k ih =>
    intro hLe
    by_cases hEq : m = k + 1
    · rw [hEq]; exact Nat.le_refl _
    · have hMk : m ≤ k := by omega
      have hPrev := ih hMk
      have hStep := dfsPurifyStep_invalid_le pump (dfsFlow pump k s)
      change (dfsPurifyStep pump (dfsFlow pump k s)).invalidMass ≤ (dfsFlow pump m s).invalidMass
      omega

/-- **Monotone Valid-DFS Growth:** valid-DFS probability mass is monotone
    non-decreasing along Lindblad DFS evolution (`m ≤ n`). -/
theorem dfs_valid_monotone_nondecreasing (pump m n : Nat) (s : DfsState) :
    m ≤ n → (dfsFlow pump m s).validMass ≤ (dfsFlow pump n s).validMass := by
  induction n with
  | zero =>
    intro hLe; have hM : m = 0 := by omega
    rw [hM]; exact Nat.le_refl _
  | succ k ih =>
    intro hLe
    by_cases hEq : m = k + 1
    · rw [hEq]; exact Nat.le_refl _
    · have hMk : m ≤ k := by omega
      have hPrev := ih hMk
      have hStep := dfsPurifyStep_valid_ge pump (dfsFlow pump k s)
      change (dfsFlow pump m s).validMass ≤ (dfsPurifyStep pump (dfsFlow pump k s)).validMass
      omega

/-- **Absorbing Pure-Valid DFS Fixed Point:** for `0 < pump`, `s` is a fixed
    point of `dfsPurifyStep pump` iff `s` lies strictly in the valid DFS. -/
theorem dfs_fixed_point_is_pure_valid (pump : Nat) (hPump : 0 < pump) (s : DfsState) :
    dfsPurifyStep pump s = s ↔ s.isPureValid := by
  constructor
  · intro hFix
    unfold DfsState.isPureValid
    have hInv : (dfsPurifyStep pump s).invalidMass = s.invalidMass :=
      congrArg DfsState.invalidMass hFix
    unfold dfsPurifyStep at hInv
    by_cases h : pump ≤ s.invalidMass
    · rw [ite_eq_left h] at hInv; dsimp only at hInv; omega
    · rw [ite_eq_right h] at hInv; dsimp only at hInv; omega
  · intro hPure
    unfold DfsState.isPureValid at hPure
    cases s with
    | mk v inv =>
      dsimp only at hPure; rw [hPure]
      unfold dfsPurifyStep; dsimp only
      have hNot : ¬ pump ≤ 0 := by omega
      rw [ite_eq_right hNot]; rfl

/-- **Lindblad DFS Finite-Time Attraction:** any positive pumping `0 < pump`
    drives every state into the pure valid DFS within `n ≥ s.invalidMass` steps. -/
theorem lindblad_dfs_attraction (pump n : Nat) (hPump : 0 < pump)
    (s : DfsState) (hSteps : s.invalidMass ≤ n) :
    (dfsFlow pump n s).isPureValid ∧
    (dfsFlow pump n s).validMass = s.totalTrace := by
  have hBound := dfs_invalid_bound pump n hPump s
  have hTrace := dfs_trace_conserved pump n s
  unfold DfsState.isPureValid
  unfold DfsState.totalTrace at hTrace ⊢
  constructor <;> omega

/-- **Thermal Soundness Lower Bound:** coupling any non-trivial valid state
    (`0 < s.validMass`) to a finite-temperature bath (`0 < bathExcite`) conserves
    trace yet injects strictly positive error mass, breaking standalone DFS purity. -/
theorem thermal_soundness_lower_bound (bathExcite : Nat) (s : DfsState)
    (hBath : 0 < bathExcite) (hMass : 0 < s.validMass) :
    (thermalBathStep bathExcite s).totalTrace = s.totalTrace ∧
    0 < (thermalBathStep bathExcite s).invalidMass ∧
    ¬ (thermalBathStep bathExcite s).isPureValid := by
  unfold thermalBathStep DfsState.totalTrace DfsState.isPureValid
  by_cases h : bathExcite ≤ s.validMass
  · rw [ite_eq_left h]; dsimp only; refine ⟨?_, ?_, ?_⟩ <;> omega
  · rw [ite_eq_right h]; dsimp only; refine ⟨?_, ?_, ?_⟩ <;> omega

/-! ## 5. Hybrid Physical-Discovery + de Bruijn Kernel Zero-Leakage Soundness -/

/-- Candidate trace emitted by an arbitrary (possibly noisy) physical engine. -/
structure CandidateTrace where
  valid : Bool
  physAccepted : Bool
  cost : Nat
  deriving DecidableEq, Repr

/-- Soundness predicate for a deterministic de Bruijn kernel verifier. -/
def KernelSound (kernelCheck : CandidateTrace → Bool) : Prop :=
  ∀ c : CandidateTrace, kernelCheck c = true → c.valid = true

/-- Completeness predicate for a deterministic de Bruijn kernel verifier. -/
def KernelComplete (kernelCheck : CandidateTrace → Bool) : Prop :=
  ∀ c : CandidateTrace, c.valid = true → kernelCheck c = true

/-- **Hybrid Physical-Discovery + de Bruijn Kernel Gate:** admits a trace iff
    the physical engine proposes/accepts it AND the exact kernel verifies it. -/
def hybridAccept (kernelCheck : CandidateTrace → Bool) (c : CandidateTrace) : Bool :=
  c.physAccepted && kernelCheck c

/-- Batch filter retaining only traces admitted by `hybridAccept`. -/
def hybridAdmitted (kernelCheck : CandidateTrace → Bool) :
    List CandidateTrace → List CandidateTrace
  | [] => []
  | c :: cs =>
      if hybridAccept kernelCheck c = true then c :: hybridAdmitted kernelCheck cs
      else hybridAdmitted kernelCheck cs

/-- **Flagship Hybrid Zero-Leakage Soundness Theorem (ADR 0221 DP8):** if
    `kernelCheck` is sound, `hybridAccept kernelCheck c = true` implies
    `c.valid = true` unconditionally for any arbitrary noisy physical generator. -/
theorem hybrid_zero_soundness_leakage (kernelCheck : CandidateTrace → Bool)
    (hSound : KernelSound kernelCheck) (c : CandidateTrace) :
    hybridAccept kernelCheck c = true → c.valid = true := by
  unfold hybridAccept
  cases c.physAccepted with
  | false =>
    cases kernelCheck c with
    | false => intro hAcc; exact Bool.noConfusion (hAcc : false = true)
    | true  => intro hAcc; exact Bool.noConfusion (hAcc : false = true)
  | true =>
    cases hKer : kernelCheck c with
    | false => intro hAcc; exact Bool.noConfusion (hAcc : false = true)
    | true  => intro _; exact hSound c hKer

/-- **Hybrid Completeness on Physically Proposed Valid Traces:** if `kernelCheck`
    is complete on valid traces and the physical engine proposes a valid trace,
    the hybrid pipeline accepts it. -/
theorem hybrid_complete_on_phys_proposed (kernelCheck : CandidateTrace → Bool)
    (hComp : KernelComplete kernelCheck) (c : CandidateTrace)
    (hValid : c.valid = true) (hPhys : c.physAccepted = true) :
    hybridAccept kernelCheck c = true := by
  unfold hybridAccept
  have hKer : kernelCheck c = true := hComp c hValid
  rw [hPhys, hKer]; rfl

/-- **Batch Zero-Leakage Soundness (Structural Induction):** every candidate
    trace admitted in `hybridAdmitted kernelCheck batch` is strictly valid. -/
theorem hybrid_list_all_accepted_valid (kernelCheck : CandidateTrace → Bool)
    (hSound : KernelSound kernelCheck) (batch : List CandidateTrace) :
    ∀ c : CandidateTrace, c ∈ hybridAdmitted kernelCheck batch → c.valid = true := by
  induction batch with
  | nil => intro c hMem; cases hMem
  | cons x rest ih =>
    intro c hMem
    unfold hybridAdmitted at hMem
    by_cases hAcc : hybridAccept kernelCheck x = true
    · rw [ite_eq_left hAcc] at hMem
      cases hMem with
      | head => exact hybrid_zero_soundness_leakage kernelCheck hSound x hAcc
      | tail _ hTail => exact ih c hTail
    · rw [ite_eq_right hAcc] at hMem
      exact ih c hMem

/-- **Strict Soundness Dominance Over Raw Noisy Physical Engines:** whenever a
    noisy engine falsely accepts an invalid trace (`valid = false`, `physAccepted = true`),
    raw physical acceptance leaks soundness while the hybrid gate rejects it. -/
theorem hybrid_strictly_dominates_raw_noisy_engine
    (kernelCheck : CandidateTrace → Bool) (hSound : KernelSound kernelCheck)
    (c : CandidateTrace) (hInvalid : c.valid = false) (hFalsePos : c.physAccepted = true) :
    (c.physAccepted = true ∧ c.valid = false) ∧ hybridAccept kernelCheck c = false := by
  refine ⟨⟨hFalsePos, hInvalid⟩, ?_⟩
  cases hHyb : hybridAccept kernelCheck c with
  | false => rfl
  | true =>
    have hVal : c.valid = true := hybrid_zero_soundness_leakage kernelCheck hSound c hHyb
    rw [hInvalid] at hVal
    exact Bool.noConfusion hVal

/-- **Admitted-Batch Cardinality Bound:** `hybridAdmitted` never increases batch length. -/
theorem hybridAdmitted_length_le (kernelCheck : CandidateTrace → Bool)
    (batch : List CandidateTrace) :
    (hybridAdmitted kernelCheck batch).length ≤ batch.length := by
  induction batch with
  | nil => exact Nat.le_refl 0
  | cons x rest ih =>
    unfold hybridAdmitted
    by_cases hAcc : hybridAccept kernelCheck x = true
    · rw [ite_eq_left hAcc]; simp only [List.length_cons]; omega
    · rw [ite_eq_right hAcc]; simp only [List.length_cons]; omega

/-! ## 6. Pareto Non-Collapse Across Energy / Latency / Soundness -/

/-- Three-axis physical proof-engine cost vector `(energy, latency, error)`
    (lower is strictly better on every axis, ADR 0221 DP7). -/
structure PerfVector where
  energy : Nat
  latency : Nat
  error : Nat
  deriving DecidableEq, Repr

/-- **Strict Pareto Dominance:** no worse on all axes and strictly better on at least one. -/
def paretoDom (a b : PerfVector) : Prop :=
  (a.energy ≤ b.energy ∧ a.latency ≤ b.latency ∧ a.error ≤ b.error) ∧
  (a.energy < b.energy ∨ a.latency < b.latency ∨ a.error < b.error)

/-- Mutual Pareto incomparability: neither performance vector dominates the other. -/
def paretoIncomparable (a b : PerfVector) : Prop :=
  ¬ paretoDom a b ∧ ¬ paretoDom b a

/-- **Strict Partial Order (Irreflexivity):** no performance vector dominates itself. -/
theorem pareto_irreflexive (a : PerfVector) : ¬ paretoDom a a := by
  intro h
  cases h.2 with
  | inl hE => omega
  | inr hRest =>
    cases hRest with
    | inl hL => omega
    | inr hErr => omega

/-- **Strict Partial Order (Asymmetry):** `paretoDom a b → ¬ paretoDom b a`. -/
theorem pareto_asymmetric {a b : PerfVector} (hab : paretoDom a b) :
    ¬ paretoDom b a := by
  intro hba
  have hLe2 := hba.1
  cases hab.2 with
  | inl hE => have hE2 : b.energy ≤ a.energy := hLe2.1; omega
  | inr hRest =>
    cases hRest with
    | inl hL => have hL2 : b.latency ≤ a.latency := hLe2.2.1; omega
    | inr hErr => have hErr2 : b.error ≤ a.error := hLe2.2.2; omega

/-- **Strict Partial Order (Transitivity):** strict Pareto dominance is transitive. -/
theorem pareto_transitive {a b c : PerfVector}
    (hab : paretoDom a b) (hbc : paretoDom b c) : paretoDom a c := by
  have hEab : a.energy ≤ b.energy := hab.1.1
  have hLab : a.latency ≤ b.latency := hab.1.2.1
  have hErrab : a.error ≤ b.error := hab.1.2.2
  have hEbc : b.energy ≤ c.energy := hbc.1.1
  have hLbc : b.latency ≤ c.latency := hbc.1.2.1
  have hErrbc : b.error ≤ c.error := hbc.1.2.2
  refine ⟨⟨?_, ?_, ?_⟩, ?_⟩
  · omega
  · omega
  · omega
  · cases hab.2 with
    | inl hE => exact Or.inl (by omega)
    | inr hRest =>
      cases hRest with
      | inl hL => exact Or.inr (Or.inl (by omega))
      | inr hErr => exact Or.inr (Or.inr (by omega))

/-- Representative standalone digital CMOS verifier, raw analog relaxer, and hybrid profiles. -/
def digitalKernelPerf : PerfVector := ⟨100, 50, 0⟩
def analogRelaxerPerf : PerfVector := ⟨10, 5, 5⟩
def hybridEnginePerf  : PerfVector := ⟨25, 15, 0⟩

/-- **Pareto Non-Collapse (Digital Kernel vs. Analog Relaxer):** low-energy/fast
    noisy analog search and higher-energy zero-error digital verification are
    strictly Pareto-incomparable. -/
theorem digital_vs_analog_pareto_incomparable :
    paretoIncomparable digitalKernelPerf analogRelaxerPerf := by
  constructor
  · intro hDA; have hEnergy : (100 : Nat) ≤ 10 := hDA.1.1; omega
  · intro hAD; have hError : (5 : Nat) ≤ 0 := hAD.1.2.2; omega

/-- **Hybrid Strict Pareto Dominance Over Unassisted Digital Search:** fast
    physical discovery plus exact kernel checking lowers energy and latency
    while preserving exact `error = 0`. -/
theorem hybrid_pareto_dominates_digital :
    paretoDom hybridEnginePerf digitalKernelPerf := by
  unfold paretoDom hybridEnginePerf digitalKernelPerf
  dsimp only
  refine ⟨⟨?_, ?_, ?_⟩, Or.inl ?_⟩ <;> omega

/-- **Hybrid vs. Raw Analog Pareto Incomparability:** kernel checking trades
    positive verification energy (`25 > 10`) for exact zero error (`0 < 5`). -/
theorem hybrid_vs_analog_pareto_incomparable :
    paretoIncomparable hybridEnginePerf analogRelaxerPerf := by
  constructor
  · intro hHA; have hEnergy : (25 : Nat) ≤ 10 := hHA.1.1; omega
  · intro hAH; have hError : (5 : Nat) ≤ 0 := hAH.1.2.2; omega

end Noetarium.Field

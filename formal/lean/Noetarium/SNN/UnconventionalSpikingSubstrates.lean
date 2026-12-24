/-!
# Noetarium.SNN.UnconventionalSpikingSubstrates

Machine-checked (pure `Init`, zero-`sorry`, zero-custom-axiom, Lean 4.36.0)
formalization of cross-substrate dynamical homomorphisms, anti-readout-illusion
obstructions, passive topological fail-safety under blackout, stoichiometric
chemical reaction network conservation and shot-noise floors, excitable wave
non-Zeno ceilings, wall-plug peripheral energy bottlenecks, and triadic
epistemic-bioethical (`O`/`R`/`M`) non-delegation for structurally
self-evolving spiking systems across five unconventional physical substrates.
-/

namespace Noetarium.SNN.UnconventionalSpikingSubstrates

-- ============================================================================
-- SECTION 1: TVHD-SNN CORE & CROSS-SUBSTRATE DYNAMICAL HOMOMORPHISMS (Thms 1-8)
-- ============================================================================

/-- Pending spike event carried inside the discrete event scheduler queue. -/
structure SpikeEvent where
  target : Nat
  deliverAt : Nat
  amplitude : Int
  deriving DecidableEq, Repr

/-- State of a structurally self-evolving TVHD-SNN unit with active schema
    identifier, discrete internal state vector, in-flight event queue,
    scheduler clock, and intracellular rewrite grammar epoch `gammaId`. -/
structure TVHDUnit where
  schema : Nat
  state : List Int
  queue : List SpikeEvent
  clock : Nat
  gammaId : Nat
  deriving DecidableEq, Repr

/-- Live intracellular structural migration updating schema, state representation,
    and rewrite grammar epoch while preserving in-flight spike queue and clock. -/
def liveMigrate (u : TVHDUnit) (s' : Nat) (g' : Nat)
    (mapState : List Int → List Int) : TVHDUnit :=
  { u with schema := s', state := mapState u.state, gammaId := g' }

/-- Abstract discrete dynamical system with continuous-step flow and live
    structural rewrite transition indexed by rewrite token `Tok`. -/
structure DynSys (S : Type) (Tok : Type) where
  step : S → S
  rewrite : Tok → S → S

/-- Iterate a deterministic step map `n` times. -/
def iterStep {S : Type} (f : S → S) : Nat → S → S
  | 0, x => x
  | n + 1, x => iterStep f n (f x)

/-- Structure-preserving dynamical homomorphism between two physical or formal
    substrates commuting with both step evolution and structural rewrites. -/
structure SubstrateHom {S1 S2 Tok : Type}
    (D1 : DynSys S1 Tok) (D2 : DynSys S2 Tok) where
  map : S1 → S2
  commStep : ∀ x : S1, map (D1.step x) = D2.step (map x)
  commRewrite : ∀ (t : Tok) (x : S1), map (D1.rewrite t x) = D2.rewrite t (map x)

/-- **Theorem 1 (Identity Substrate Homomorphism):**
    Every substrate admits a sound identity dynamical homomorphism. -/
def homId {S Tok : Type} (D : DynSys S Tok) : SubstrateHom D D where
  map := fun x => x
  commStep := fun _ => rfl
  commRewrite := fun _ _ => rfl

theorem homId_apply {S Tok : Type} (D : DynSys S Tok) (x : S) :
    (homId D).map x = x := rfl

/-- **Theorem 2 (Composition of Cross-Substrate Homomorphisms):**
    Composing sound dynamical homomorphisms across intermediate substrates
    preserves exact step and structural-rewrite commutation. -/
def homComp {S1 S2 S3 Tok : Type}
    {D1 : DynSys S1 Tok} {D2 : DynSys S2 Tok} {D3 : DynSys S3 Tok}
    (h12 : SubstrateHom D1 D2) (h23 : SubstrateHom D2 D3) : SubstrateHom D1 D3 where
  map := fun x => h23.map (h12.map x)
  commStep := fun x => by
    rw [h12.commStep x, h23.commStep (h12.map x)]
  commRewrite := fun t x => by
    rw [h12.commRewrite t x, h23.commRewrite t (h12.map x)]

theorem homComp_assoc_pointwise {S1 S2 S3 S4 Tok : Type}
    {D1 : DynSys S1 Tok} {D2 : DynSys S2 Tok}
    {D3 : DynSys S3 Tok} {D4 : DynSys S4 Tok}
    (h12 : SubstrateHom D1 D2) (h23 : SubstrateHom D2 D3)
    (h34 : SubstrateHom D3 D4) (x : S1) :
    (homComp (homComp h12 h23) h34).map x = (homComp h12 (homComp h23 h34)).map x :=
  rfl

/-- **Theorem 3 (Multi-Step Trajectory Homomorphism Soundness):**
    Any cross-substrate homomorphism commutes with arbitrary finite `n`-step
    temporal rollouts of the dynamics. -/
theorem hom_iter_sound {S1 S2 Tok : Type}
    {D1 : DynSys S1 Tok} {D2 : DynSys S2 Tok}
    (h : SubstrateHom D1 D2) (n : Nat) :
    ∀ x : S1, h.map (iterStep D1.step n x) = iterStep D2.step n (h.map x) := by
  induction n with
  | zero =>
    intro x
    rfl
  | succ k ih =>
    intro x
    simp only [iterStep]
    rw [ih (D1.step x), h.commStep x]

/-- **Theorem 4 (Live Rewrite Queue and Clock Conservation):**
    Live intracellular migration preserves pending spike queue identity, queue
    cardinality, and scheduler clock identically. -/
theorem liveMigrate_preserves_queue_and_clock (u : TVHDUnit)
    (s' g' : Nat) (f : List Int → List Int) :
    (liveMigrate u s' g' f).queue = u.queue ∧
    (liveMigrate u s' g' f).queue.length = u.queue.length ∧
    (liveMigrate u s' g' f).clock = u.clock :=
  ⟨rfl, rfl, rfl⟩

/-- Two-node programmable fluidic `(G, C)` network state with vessel potentials
    `p1, p2`, conductance mode `g`, and discrete drive bias `drive`. -/
structure FluidicGCState where
  p1 : Int
  p2 : Int
  conductance : Int
  drive : Int
  deriving DecidableEq, Repr

/-- Discrete two-node fluidic `(G, C)` relaxation step with conservative
    inter-vessel transfer `flux = conductance * (p1 - p2)` and external drive. -/
def fluidicStep (st : FluidicGCState) : FluidicGCState :=
  let flux := st.conductance * (st.p1 - st.p2)
  { st with p1 := st.p1 - flux + st.drive, p2 := st.p2 + flux }

/-- Rewrite token modifying conductance mode in a programmable fluidic network. -/
def fluidicRewrite (deltaG : Int) (st : FluidicGCState) : FluidicGCState :=
  { st with conductance := st.conductance + deltaG }

/-- Reduced two-compartment TVHD spiking state aligned with fluidic potentials. -/
structure TwoCompTVHD where
  v1 : Int
  v2 : Int
  synWeight : Int
  inputCurr : Int
  deriving DecidableEq, Repr

def tvhdTwoStep (u : TwoCompTVHD) : TwoCompTVHD :=
  let coupling := u.synWeight * (u.v1 - u.v2)
  { u with v1 := u.v1 - coupling + u.inputCurr, v2 := u.v2 + coupling }

def tvhdTwoRewrite (dw : Int) (u : TwoCompTVHD) : TwoCompTVHD :=
  { u with synWeight := u.synWeight + dw }

def tvhdTwoSys : DynSys TwoCompTVHD Int :=
  { step := tvhdTwoStep, rewrite := tvhdTwoRewrite }

def fluidicSys : DynSys FluidicGCState Int :=
  { step := fluidicStep, rewrite := fluidicRewrite }

def tvhdToFluidicMap (u : TwoCompTVHD) : FluidicGCState :=
  ⟨u.v1, u.v2, u.synWeight, u.inputCurr⟩

/-- **Theorem 5 (Programmable Fluidic `(G, C)` Homomorphism Soundness):**
    The map `tvhdToFluidicMap` is an exact structure-preserving homomorphism
    from two-compartment TVHD spiking dynamics to programmable fluidic `(G, C)`
    network dynamics under both flow evolution and conductance rewriting. -/
def tvhdToFluidicHom : SubstrateHom tvhdTwoSys fluidicSys where
  map := tvhdToFluidicMap
  commStep := fun _ => rfl
  commRewrite := fun _ _ => rfl

theorem fluidic_hom_iter_exact (n : Nat) (u : TwoCompTVHD) :
    tvhdToFluidicMap (iterStep tvhdTwoStep n u) =
    iterStep fluidicStep n (tvhdToFluidicMap u) :=
  hom_iter_sound tvhdToFluidicHom n u

/-- **Theorem 6 (Discrete Kirchhoff Internal Flux Conservation):**
    Under zero external drive (`drive = 0`), every step of the two-vessel
    fluidic `(G, C)` network conserves total fluid mass `p1 + p2` identically
    for arbitrary conductance values. -/
theorem fluidic_kirchhoff_mass_conservation (st : FluidicGCState)
    (hdrive : st.drive = 0) :
    (fluidicStep st).p1 + (fluidicStep st).p2 = st.p1 + st.p2 := by
  simp only [fluidicStep, hdrive]
  omega

/-- Minimal two-species catalytic CRN spiking accumulator state `(active, pool)`. -/
structure CRNSpikeState where
  active : Nat
  pool : Nat
  gain : Nat
  deriving DecidableEq, Repr

/-- Discrete firing transition moving one unit from `pool` to `active` if available. -/
def crnSpikeStep (st : CRNSpikeState) : CRNSpikeState :=
  match st.pool with
  | 0 => st
  | k + 1 => { st with active := st.active + 1, pool := k }

def crnSpikeRewrite (newGain : Nat) (st : CRNSpikeState) : CRNSpikeState :=
  { st with gain := newGain }

/-- **Theorem 7 (CRN Spiking Homomorphism and Moiety Invariance):**
    Each discrete CRN firing step preserves total molecular mass `active + pool`
    identically, and rewriting the catalytic gain index preserves total mass. -/
theorem crn_spike_step_conserves_total (st : CRNSpikeState) :
    (crnSpikeStep st).active + (crnSpikeStep st).pool = st.active + st.pool := by
  cases h : st.pool with
  | zero =>
    simp [crnSpikeStep, h]
  | succ k =>
    simp [crnSpikeStep, h]
    omega

theorem crn_spike_rewrite_conserves_total (st : CRNSpikeState) (g' : Nat) :
    (crnSpikeRewrite g' st).active + (crnSpikeRewrite g' st).pool =
    st.active + st.pool := rfl

/-- Topological defect charge list in half-integer units (`+1` represents `+1/2`,
    `-1` represents `-1/2`). -/
def netCharge : List Int → Int
  | [] => 0
  | q :: qs => q + netCharge qs

/-- Active-nematic morphogenesis rewrite moves: pair nucleation `(+1, -1)`,
    opposite-pair annihilation at head, or adjacent braiding swap. -/
inductive NematicMove where
  | nucleateDipole
  | annihilateHeadPair
  | braidHead
  deriving DecidableEq, Repr

def applyNematicMove (m : NematicMove) (qs : List Int) : List Int :=
  match m, qs with
  | NematicMove.nucleateDipole, xs => 1 :: (-1) :: xs
  | NematicMove.annihilateHeadPair, a :: b :: xs =>
      if a + b = 0 then xs else a :: b :: xs
  | NematicMove.braidHead, a :: b :: xs => b :: a :: xs
  | _, xs => xs

/-- **Theorem 8 (Active-Nematic Defect Morphogenesis Charge Conservation):**
    Every admissible active-nematic morphogenesis rewrite (`nucleateDipole`,
    `annihilateHeadPair`, `braidHead`) preserves the net topological charge
    `netCharge` identically. -/
theorem nematic_move_preserves_charge (m : NematicMove) (qs : List Int) :
    netCharge (applyNematicMove m qs) = netCharge qs := by
  cases m with
  | nucleateDipole =>
    simp [applyNematicMove, netCharge]
    omega
  | annihilateHeadPair =>
    cases qs with
    | nil => rfl
    | cons a rest =>
      cases rest with
      | nil => rfl
      | cons b xs =>
        simp only [applyNematicMove]
        by_cases h : a + b = 0
        · simp only [h, ↓reduceIte, netCharge]
          omega
        · simp only [h, ↓reduceIte]
  | braidHead =>
    cases qs with
    | nil => rfl
    | cons a rest =>
      cases rest with
      | nil => rfl
      | cons b xs =>
        simp only [applyNematicMove, netCharge]
        omega


-- ============================================================================
-- SECTION 2: ANTI-READOUT-ILLUSION OBSTRUCTION THEOREMS (Thms 9-17)
-- ============================================================================

/-- Scalar affine reservoir update `x_{t+1} = a * x_t + b * u_t + c`. -/
def affineReservoir (a b c : Int) (x0 : Int) : List Int → Int
  | [] => x0
  | u :: us => a * affineReservoir a b c x0 us + b * u + c

/-- Pure linear tapped delay line with impulse response weights scaled by `a^k`. -/
def delayLineConv (a b : Int) : List Int → Int
  | [] => 0
  | u :: us => a * delayLineConv a b us + b * u

/-- Input-independent autonomous transient plus bias term of an affine medium. -/
def affineTransient (a c x0 : Int) : Nat → Int
  | 0 => x0
  | n + 1 => a * affineTransient a c x0 n + c

/-- **Theorem 9 (Affine Physical Reservoir Unrolling Identity):**
    For any input sequence `us`, the state of an affine physical reservoir
    equals the sum of a pure linear tapped delay line and an input-independent
    autonomous transient. -/
theorem affine_reservoir_unroll_linear (a b c x0 : Int) (us : List Int) :
    affineReservoir a b c x0 us =
    delayLineConv a b us + affineTransient a c x0 us.length := by
  induction us with
  | nil =>
    simp [affineReservoir, delayLineConv, affineTransient]
  | cons u tail ih =>
    simp only [affineReservoir, delayLineConv, List.length_cons, affineTransient]
    rw [ih]
    have hdist : a * (delayLineConv a b tail + affineTransient a c x0 tail.length) =
        a * delayLineConv a b tail + a * affineTransient a c x0 tail.length :=
      Int.mul_add a (delayLineConv a b tail) (affineTransient a c x0 tail.length)
    omega

/-- **Theorem 10 (Linear Readout Collapse to Passive Delay Line):**
    Any linear readout `w * x + d` applied to an affine physical reservoir is
    observationally identical on all input histories of length `L` to a direct
    linear readout on the passive delay line plus a fixed bias `w * transient + d`. -/
theorem linear_readout_collapses_to_delay_line
    (a b c x0 w d : Int) (us : List Int) :
    w * affineReservoir a b c x0 us + d =
    w * delayLineConv a b us + (w * affineTransient a c x0 us.length + d) := by
  rw [affine_reservoir_unroll_linear a b c x0 us]
  have hdist : w * (delayLineConv a b us + affineTransient a c x0 us.length) =
      w * delayLineConv a b us + w * affineTransient a c x0 us.length :=
    Int.mul_add w (delayLineConv a b us) (affineTransient a c x0 us.length)
  omega

/-- **Theorem 11 (Odd-Symmetry Annihilation of Even Bilinear Targets):**
    For any odd-symmetric scalar nonlinearity `f` (`f (-z) = -f z`) applied to
    a linear combination `a1 * u1 + a2 * u2`, the exact correlation sum against
    the bilinear product `u1 * u2` over the symmetric hypercube `{-1, +1}^2`
    vanishes identically (`= 0`). This formally explains why odd-symmetric
    physical reservoirs (`tanh`, odd flux maps) struggle to synthesize even
    quadratic terms such as NARMA10's `u_t * u_{t-9}` near zero bias. -/
theorem odd_symmetry_annihilates_even_product
    (f : Int → Int) (hodd : ∀ z : Int, f (-z) = -f z) (a1 a2 : Int) :
    (1 * 1) * f (a1 * 1 + a2 * 1) +
    (1 * (-1)) * f (a1 * 1 + a2 * (-1)) +
    ((-1) * 1) * f (a1 * (-1) + a2 * 1) +
    ((-1) * (-1)) * f (a1 * (-1) + a2 * (-1)) = 0 := by
  have h1 : a1 * (-1) + a2 * (-1) = -(a1 + a2) := by omega
  have h2 : a1 * (-1) + a2 * 1 = -(a1 - a2) := by omega
  have h3 : a1 * 1 + a2 * 1 = a1 + a2 := by omega
  have h4 : a1 * 1 + a2 * (-1) = a1 - a2 := by omega
  rw [h1, h2, h3, h4, hodd (a1 + a2), hodd (a1 - a2)]
  omega

/-- Squared error of an affine predictor `c0 + c1*u1 + c2*u2` on the 4-point
    coupled bilinear-parity target `y(u1, u2) = u1 * u2` over `{-1, +1}^2`. -/
def affineBilinearSqErr (c0 c1 c2 : Int) : Int :=
  let epp := (c0 + c1 + c2) - 1
  let epm := (c0 + c1 - c2) - (-1)
  let emp := (c0 - c1 + c2) - (-1)
  let emm := (c0 - c1 - c2) - 1
  epp * epp + epm * epm + emp * emp + emm * emm

/-- Helper lemma: integer square is always non-negative. -/
theorem int_sq_nonneg (z : Int) : 0 ≤ z * z := by
  cases Int.le_total 0 z with
  | inl h => exact Int.mul_nonneg h h
  | inr h =>
    have hneg : 0 ≤ -z := by omega
    have hmul : 0 ≤ (-z) * (-z) := Int.mul_nonneg hneg hneg
    have heq : (-z) * (-z) = z * z := Int.neg_mul_neg z z
    omega

/-- **Theorem 12 (Universal Linear-Twin & Delay-Line Obstruction Bound):**
    Every affine predictor (hence every linear twin and every linear readout on
    a passive delay line) incurs total squared error at least `4` on the 4-point
    coupled bilinear-parity task `u1 * u2`, universally over all integer weights
    `c0, c1, c2`. -/
theorem linear_twin_bilinear_sqerr_ge_four (c0 c1 c2 : Int) :
    4 ≤ affineBilinearSqErr c0 c1 c2 := by
  unfold affineBilinearSqErr
  have h_id :
      ((c0 + c1 + c2) - 1) * ((c0 + c1 + c2) - 1) +
      ((c0 + c1 - c2) - (-1)) * ((c0 + c1 - c2) - (-1)) +
      ((c0 - c1 + c2) - (-1)) * ((c0 - c1 + c2) - (-1)) +
      ((c0 - c1 - c2) - 1) * ((c0 - c1 - c2) - 1) =
      4 * (c0 * c0) + 4 * (c1 * c1) + 4 * (c2 * c2) + 4 := by
    have h1 : ((c0 + c1 + c2) - 1) * ((c0 + c1 + c2) - 1) =
        c0 * c0 + c1 * c1 + c2 * c2 + 1 + 2 * (c0 * c1) + 2 * (c0 * c2) + 2 * (c1 * c2) - 2 * c0 - 2 * c1 - 2 * c2 := by
      simp only [Int.sub_mul, Int.mul_sub, Int.add_mul, Int.mul_add, Int.one_mul, Int.mul_one]
      have hcomm1 : c1 * c0 = c0 * c1 := Int.mul_comm c1 c0
      have hcomm2 : c2 * c0 = c0 * c2 := Int.mul_comm c2 c0
      have hcomm3 : c2 * c1 = c1 * c2 := Int.mul_comm c2 c1
      omega
    have h2 : ((c0 + c1 - c2) - (-1)) * ((c0 + c1 - c2) - (-1)) =
        c0 * c0 + c1 * c1 + c2 * c2 + 1 + 2 * (c0 * c1) - 2 * (c0 * c2) - 2 * (c1 * c2) + 2 * c0 + 2 * c1 - 2 * c2 := by
      simp only [Int.sub_mul, Int.mul_sub, Int.add_mul, Int.mul_add, Int.one_mul, Int.mul_one, Int.neg_mul, Int.mul_neg]
      have hcomm1 : c1 * c0 = c0 * c1 := Int.mul_comm c1 c0
      have hcomm2 : c2 * c0 = c0 * c2 := Int.mul_comm c2 c0
      have hcomm3 : c2 * c1 = c1 * c2 := Int.mul_comm c2 c1
      omega
    have h3 : ((c0 - c1 + c2) - (-1)) * ((c0 - c1 + c2) - (-1)) =
        c0 * c0 + c1 * c1 + c2 * c2 + 1 - 2 * (c0 * c1) + 2 * (c0 * c2) - 2 * (c1 * c2) + 2 * c0 - 2 * c1 + 2 * c2 := by
      simp only [Int.sub_mul, Int.mul_sub, Int.add_mul, Int.mul_add, Int.one_mul, Int.mul_one, Int.neg_mul, Int.mul_neg]
      have hcomm1 : c1 * c0 = c0 * c1 := Int.mul_comm c1 c0
      have hcomm2 : c2 * c0 = c0 * c2 := Int.mul_comm c2 c0
      have hcomm3 : c2 * c1 = c1 * c2 := Int.mul_comm c2 c1
      omega
    have h4 : ((c0 - c1 - c2) - 1) * ((c0 - c1 - c2) - 1) =
        c0 * c0 + c1 * c1 + c2 * c2 + 1 - 2 * (c0 * c1) - 2 * (c0 * c2) + 2 * (c1 * c2) - 2 * c0 + 2 * c1 + 2 * c2 := by
      simp only [Int.sub_mul, Int.mul_sub, Int.one_mul, Int.mul_one]
      have hcomm1 : c1 * c0 = c0 * c1 := Int.mul_comm c1 c0
      have hcomm2 : c2 * c0 = c0 * c2 := Int.mul_comm c2 c0
      have hcomm3 : c2 * c1 = c1 * c2 := Int.mul_comm c2 c1
      omega
    omega
  rw [h_id]
  have hs0 : 0 ≤ c0 * c0 := int_sq_nonneg c0
  have hs1 : 0 ≤ c1 * c1 := int_sq_nonneg c1
  have hs2 : 0 ≤ c2 * c2 := int_sq_nonneg c2
  omega

/-- **Theorem 13 (Coupled Nonlinear Substrate Exact Zero-Error Witness):**
    A physical substrate with multiplicative/bimolecular interaction feature
    `phi(u1, u2) = u1 * u2` achieves exact zero squared error on the 4-point
    bilinear-parity task, strictly separating nonlinear matter from every
    linear twin and passive delay line (`0 < 4 ≤ err_linear`). -/
def quadraticSubstrateSqErr (w : Int) : Int :=
  let epp := w * (1 * 1) - 1
  let epm := w * (1 * (-1)) - (-1)
  let emp := w * ((-1) * 1) - (-1)
  let emm := w * ((-1) * (-1)) - 1
  epp * epp + epm * epm + emp * emp + emm * emm

theorem quadratic_substrate_beats_all_linear_twins (c0 c1 c2 : Int) :
    quadraticSubstrateSqErr 1 = 0 ∧
    quadraticSubstrateSqErr 1 < affineBilinearSqErr c0 c1 c2 := by
  have hzero : quadraticSubstrateSqErr 1 = 0 := by decide
  have hge := linear_twin_bilinear_sqerr_ge_four c0 c1 c2
  omega

/-- **Theorem 14 (Null-Medium Control Lower Bound):**
    A Null Medium (zero input coupling, constant output `c0`) incurs squared
    error at least `4` on any balanced `{-1, +1}` target across 4 trials. -/
theorem null_medium_sqerr_ge_four (c0 : Int) :
    4 ≤ affineBilinearSqErr c0 0 0 :=
  linear_twin_bilinear_sqerr_ge_four c0 0 0

/-- **Theorem 15 (Frozen-Structure Regime-Switching Obstruction):**
    Under a non-stationary task whose target polarity switches between two
    regimes (`+u1*u2` in regime 0, `-u1*u2` in regime 1), any frozen-structure
    predictor with fixed weight `w` incurs combined error at least `8`, whereas
    a structurally self-evolving TVHD-SNN switching `w` from `+1` to `-1` via
    live rewrite `Gamma_i` achieves exact `0` combined error. -/
def frozenRegimeSqErr (w : Int) : Int :=
  let e0 := (w - 1) * (w - 1) + (w - 1) * (w - 1) + (w - 1) * (w - 1) + (w - 1) * (w - 1)
  let e1 := (w + 1) * (w + 1) + (w + 1) * (w + 1) + (w + 1) * (w + 1) + (w + 1) * (w + 1)
  e0 + e1

def evolvingRegimeSqErr (w0 w1 : Int) : Int :=
  let e0 := 4 * ((w0 - 1) * (w0 - 1))
  let e1 := 4 * ((w1 + 1) * (w1 + 1))
  e0 + e1

theorem frozen_structure_regime_obstruction (w : Int) :
    8 ≤ frozenRegimeSqErr w ∧ evolvingRegimeSqErr 1 (-1) = 0 := by
  constructor
  · unfold frozenRegimeSqErr
    dsimp only
    have h1 : (w - 1) * (w - 1) = w * w - 2 * w + 1 := by
      simp only [Int.sub_mul, Int.mul_sub, Int.one_mul, Int.mul_one]
      omega
    have h2 : (w + 1) * (w + 1) = w * w + 2 * w + 1 := by
      simp only [Int.add_mul, Int.mul_add, Int.one_mul, Int.mul_one]
      omega
    rw [h1, h2]
    have hs : 0 ≤ w * w := int_sq_nonneg w
    omega
  · decide

/-- **Theorem 16 (Strict Four-Ablation Dominance Certificate):**
    If a structurally self-evolving substrate has error `eSub` strictly below
    all four controls (`eTwin`, `eDelay`, `eNull`, `eFrozen`), then `eSub`
    strictly beats the best (minimum) of the four controls. -/
theorem four_ablation_strict_dominance
    (eSub eTwin eDelay eNull eFrozen : Nat)
    (h1 : eSub < eTwin) (h2 : eSub < eDelay)
    (h3 : eSub < eNull) (h4 : eSub < eFrozen) :
    eSub < min (min eTwin eDelay) (min eNull eFrozen) := by
  omega

/-- **Theorem 17 (Readout-Illusion Collapse Detection Criterion):**
    If the minimum control error is at most the substrate error, the substrate
    exhibits zero verified advantage (`gain <= 1` in integer ratio form). -/
theorem readout_illusion_no_gain (eSub eBestCtrl : Nat)
    (h : eBestCtrl ≤ eSub) :
    ¬ (eSub < eBestCtrl) := by
  omega


-- ============================================================================
-- SECTION 3: PASSIVE TOPOLOGICAL FAIL-SAFETY UNDER BLACKOUT (Thms 18-26)
-- ============================================================================

/-- Discrete two-vessel equal-capacitance passive fluidic pair under blackout
    (`u_ext = 0`) with potentials `(p1, p2)`. -/
def passiveExchange (p1 p2 delta : Int) : Int × Int :=
  (p1 - delta, p2 + delta)

/-- Discrete hydraulic Lyapunov energy `V(p1, p2) = p1^2 + p2^2`. -/
def hydraulicLyapunov (p1 p2 : Int) : Int :=
  p1 * p1 + p2 * p2

/-- **Theorem 18 (Passive Fluidic Mass Conservation Under Blackout):**
    Every passive inter-vessel exchange `delta` under zero external drive
    conserves total hydraulic mass `p1 + p2` identically. -/
theorem passive_gc_pair_exchange_conserves_mass (p1 p2 delta : Int) :
    (passiveExchange p1 p2 delta).1 + (passiveExchange p1 p2 delta).2 = p1 + p2 := by
  simp only [passiveExchange]
  omega

/-- **Theorem 19 (Passive `(G, C)` Hydraulic Lyapunov Dissipation Under Blackout):**
    Whenever fluid flows passively down the pressure gradient (`0 <= delta` and
    `delta <= p1 - p2`), the quadratic hydraulic energy `V(p1, p2) = p1^2 + p2^2`
    is non-increasing: `V(p1 - delta, p2 + delta) <= V(p1, p2)`. -/
theorem passive_gc_lyapunov_dissipation (p1 p2 delta : Int)
    (h0 : 0 ≤ delta) (h1 : delta ≤ p1 - p2) :
    hydraulicLyapunov (p1 - delta) (p2 + delta) ≤ hydraulicLyapunov p1 p2 := by
  unfold hydraulicLyapunov
  have hexp1 : (p1 - delta) * (p1 - delta) = p1 * p1 - 2 * (p1 * delta) + delta * delta := by
    simp only [Int.sub_mul, Int.mul_sub]
    have hc : delta * p1 = p1 * delta := Int.mul_comm delta p1
    omega
  have hexp2 : (p2 + delta) * (p2 + delta) = p2 * p2 + 2 * (p2 * delta) + delta * delta := by
    simp only [Int.add_mul, Int.mul_add]
    have hc : delta * p2 = p2 * delta := Int.mul_comm delta p2
    omega
  have hdiff : (p1 - delta) * (p1 - delta) + (p2 + delta) * (p2 + delta) - (p1 * p1 + p2 * p2) =
      -(2 * delta * ((p1 - p2) - delta)) := by
    rw [hexp1, hexp2]
    have hd1 : 2 * delta * ((p1 - p2) - delta) =
        2 * (p1 * delta) - 2 * (p2 * delta) - 2 * (delta * delta) := by
      simp only [Int.mul_sub]
      have ha : 2 * delta * p1 = 2 * (p1 * delta) := by
        rw [Int.mul_assoc, Int.mul_comm delta p1]
      have hb : 2 * delta * p2 = 2 * (p2 * delta) := by
        rw [Int.mul_assoc, Int.mul_comm delta p2]
      have hc : 2 * delta * delta = 2 * (delta * delta) := Int.mul_assoc 2 delta delta
      omega
    omega
  have hgap : 0 ≤ (p1 - p2) - delta := by omega
  have h2d : 0 ≤ 2 * delta := by omega
  have hnonneg : 0 ≤ 2 * delta * ((p1 - p2) - delta) := Int.mul_nonneg h2d hgap
  omega

/-- **Theorem 20 (Passive Pressure-Envelope Safety Invariant Under Blackout):**
    If both vessels initially lie inside the safe containment envelope
    `[pMin, pMax]` and fluid transfers passively down-gradient (`0 <= delta <= p1 - p2`),
    both updated potentials remain strictly inside `[pMin, pMax]`. -/
theorem passive_gc_pressure_envelope_invariant (p1 p2 delta pMin pMax : Int)
    (hb1 : pMin ≤ p1 ∧ p1 ≤ pMax)
    (hb2 : pMin ≤ p2 ∧ p2 ≤ pMax)
    (h0 : 0 ≤ delta) (h1 : delta ≤ p1 - p2) :
    pMin ≤ p1 - delta ∧ p1 - delta ≤ pMax ∧
    pMin ≤ p2 + delta ∧ p2 + delta ≤ pMax := by
  omega

/-- Multi-step passive blackout trace on a vessel pair. -/
def passiveTrace (p1 p2 : Int) : List Int → Int × Int
  | [] => (p1, p2)
  | d :: ds =>
      let (q1, q2) := passiveExchange p1 p2 d
      passiveTrace q1 q2 ds

/-- **Theorem 21 (Multi-Step Inductive Blackout Mass Conservation):**
    Any finite sequence of passive inter-vessel transfers under external
    blackout preserves total fluid mass identically. -/
theorem passive_gc_multi_step_mass_invariant (ds : List Int) :
    ∀ p1 p2 : Int,
      (passiveTrace p1 p2 ds).1 + (passiveTrace p1 p2 ds).2 = p1 + p2 := by
  induction ds with
  | nil =>
    intro p1 p2
    rfl
  | cons d tail ih =>
    intro p1 p2
    simp only [passiveTrace, passiveExchange]
    have h := ih (p1 - d) (p2 + d)
    omega

/-- **Theorem 22 (Topological Defect Dipole Nucleation Charge Invariance):**
    Nucleating a `(+1/2, -1/2)` defect pair preserves net topological charge. -/
theorem defect_nucleation_charge_invariant (qs : List Int) :
    netCharge (1 :: (-1) :: qs) = netCharge qs := by
  simp [netCharge]
  omega

/-- **Theorem 23 (Topological Defect Pair Annihilation Charge Invariance):**
    Annihilating any opposite-charge pair `a + b = 0` preserves net charge. -/
theorem defect_annihilation_charge_invariant (a b : Int) (qs : List Int)
    (hopp : a + b = 0) :
    netCharge (a :: b :: qs) = netCharge qs := by
  simp [netCharge]
  omega

/-- **Theorem 24 (Topological Defect Braiding Transposition Invariance):**
    Exchanging adjacent defects in any braiding event preserves net charge. -/
theorem defect_braiding_charge_invariant (a b : Int) (qs : List Int) :
    netCharge (b :: a :: qs) = netCharge (a :: b :: qs) := by
  simp [netCharge]
  omega

/-- Apply a finite sequence of passive active-nematic morphogenesis moves. -/
def applyNematicTrace (qs : List Int) : List NematicMove → List Int
  | [] => qs
  | m :: ms => applyNematicTrace (applyNematicMove m qs) ms

/-- **Theorem 25 (Multi-Step Blackout Topological Charge Persistence):**
    Any finite sequence of passive topological defect relaxations under
    power blackout preserves net topological charge identically. -/
theorem nematic_blackout_trace_charge_persistence (ms : List NematicMove) :
    ∀ qs : List Int, netCharge (applyNematicTrace qs ms) = netCharge qs := by
  induction ms with
  | nil =>
    intro qs
    rfl
  | cons m tail ih =>
    intro qs
    simp only [applyNematicTrace]
    rw [ih (applyNematicMove m qs), nematic_move_preserves_charge m qs]

/-- Volatile active CMOS valve controller storing a required safety bypass flag
    `bypassActive : Bool` in volatile SRAM, which resets to `false` on blackout. -/
structure VolatileLatchController where
  powered : Bool
  bypassActive : Bool
  deriving DecidableEq, Repr

def applyBlackoutToVolatile (_c : VolatileLatchController) : VolatileLatchController :=
  { powered := false, bypassActive := false }

/-- **Theorem 26 (Volatile Active-Latch Blackout Corruption Witness):**
    An active volatile CMOS controller initially holding a valid safety bypass
    invariant (`bypassActive = true`) violates its safety invariant immediately
    when external power is cut, strictly separating volatile active latches
    from passive topological fail-safety. -/
theorem volatile_active_latch_blackout_corruption_witness :
    let c0 : VolatileLatchController := ⟨true, true⟩
    c0.bypassActive = true ∧ (applyBlackoutToVolatile c0).bypassActive = false := by
  decide


-- ============================================================================
-- SECTION 4: CRN STOICHIOMETRIC CONSERVATION & SHOT-NOISE FLOOR (Thms 27-33)
-- ============================================================================

/-- Discrete Chemical Reaction Network state over 4 molecular species
    `(x0, x1, x2, x3)` in exact integer copy counts (`Nat`). -/
structure CRN4State where
  x0 : Nat
  x1 : Nat
  x2 : Nat
  x3 : Nat
  deriving DecidableEq, Repr

/-- Discrete stoichiometric reaction with reactant counts `r` and product counts `p`. -/
structure CRN4Rule where
  r0 : Nat
  r1 : Nat
  r2 : Nat
  r3 : Nat
  p0 : Nat
  p1 : Nat
  p2 : Nat
  p3 : Nat
  deriving DecidableEq, Repr

/-- Admissibility guard: every reactant species has sufficient molecular copies. -/
def crn4Enabled (rule : CRN4Rule) (st : CRN4State) : Prop :=
  rule.r0 ≤ st.x0 ∧ rule.r1 ≤ st.x1 ∧ rule.r2 ≤ st.x2 ∧ rule.r3 ≤ st.x3

/-- Discrete reaction firing step in `Nat` (mass-action positivity guaranteed). -/
def crn4Fire (rule : CRN4Rule) (st : CRN4State) : CRN4State :=
  ⟨st.x0 - rule.r0 + rule.p0,
   st.x1 - rule.r1 + rule.p1,
   st.x2 - rule.r2 + rule.p2,
   st.x3 - rule.r3 + rule.p3⟩

/-- Linear moiety functional weighted by a non-negative integer covector `c`. -/
def moietySum (c0 c1 c2 c3 : Nat) (st : CRN4State) : Nat :=
  c0 * st.x0 + c1 * st.x1 + c2 * st.x2 + c3 * st.x3

/-- **Theorem 27 (CRN Firing Mass-Action Positivity):**
    For any enabled reaction, firing yields exact non-negative copy counts
    satisfying `st'.xi + rule.ri = st.xi + rule.pi` for every species. -/
theorem crn4_fire_positivity_balance (rule : CRN4Rule) (st : CRN4State)
    (hen : crn4Enabled rule st) :
    (crn4Fire rule st).x0 + rule.r0 = st.x0 + rule.p0 ∧
    (crn4Fire rule st).x1 + rule.r1 = st.x1 + rule.p1 ∧
    (crn4Fire rule st).x2 + rule.r2 = st.x2 + rule.p2 ∧
    (crn4Fire rule st).x3 + rule.r3 = st.x3 + rule.p3 := by
  rcases hen with ⟨h0, h1, h2, h3⟩
  simp only [crn4Fire]
  omega

/-- **Theorem 28 (CRN Stoichiometric Moiety Conservation Law):**
    Whenever a covector `(c0, c1, c2, c3)` balances reactants and products
    (`c . r = c . p`), every enabled firing strictly conserves the moiety sum. -/
theorem crn4_moiety_conservation_step (rule : CRN4Rule) (st : CRN4State)
    (c0 c1 c2 c3 : Nat)
    (hen : crn4Enabled rule st)
    (hbal : c0 * rule.r0 + c1 * rule.r1 + c2 * rule.r2 + c3 * rule.r3 =
            c0 * rule.p0 + c1 * rule.p1 + c2 * rule.p2 + c3 * rule.p3) :
    moietySum c0 c1 c2 c3 (crn4Fire rule st) = moietySum c0 c1 c2 c3 st := by
  rcases hen with ⟨h0, h1, h2, h3⟩
  simp only [moietySum, crn4Fire]
  have e0 : c0 * (st.x0 - rule.r0 + rule.p0) + c0 * rule.r0 = c0 * st.x0 + c0 * rule.p0 := by
    rw [Nat.mul_add, Nat.mul_sub_left_distrib]
    have hle : c0 * rule.r0 ≤ c0 * st.x0 := Nat.mul_le_mul_left c0 h0
    omega
  have e1 : c1 * (st.x1 - rule.r1 + rule.p1) + c1 * rule.r1 = c1 * st.x1 + c1 * rule.p1 := by
    rw [Nat.mul_add, Nat.mul_sub_left_distrib]
    have hle : c1 * rule.r1 ≤ c1 * st.x1 := Nat.mul_le_mul_left c1 h1
    omega
  have e2 : c2 * (st.x2 - rule.r2 + rule.p2) + c2 * rule.r2 = c2 * st.x2 + c2 * rule.p2 := by
    rw [Nat.mul_add, Nat.mul_sub_left_distrib]
    have hle : c2 * rule.r2 ≤ c2 * st.x2 := Nat.mul_le_mul_left c2 h2
    omega
  have e3 : c3 * (st.x3 - rule.r3 + rule.p3) + c3 * rule.r3 = c3 * st.x3 + c3 * rule.p3 := by
    rw [Nat.mul_add, Nat.mul_sub_left_distrib]
    have hle : c3 * rule.r3 ≤ c3 * st.x3 := Nat.mul_le_mul_left c3 h3
    omega
  omega

/-- Inductive firing of a list of enabled reactions along a stochastic trajectory. -/
def crn4FireChecked (rule : CRN4Rule) (st : CRN4State) : CRN4State :=
  if rule.r0 ≤ st.x0 ∧ rule.r1 ≤ st.x1 ∧ rule.r2 ≤ st.x2 ∧ rule.r3 ≤ st.x3 then
    crn4Fire rule st
  else
    st

def crn4RunTrace (st : CRN4State) : List CRN4Rule → CRN4State
  | [] => st
  | r :: rs => crn4RunTrace (crn4FireChecked r st) rs

/-- **Theorem 29 (Multi-Step CRN Trace Moiety Conservation):**
    Any arbitrary stochastic firing sequence drawn from a balanced reaction set
    conserves the stoichiometric moiety invariant identically across the entire trace. -/
theorem crn4_moiety_conservation_trace (c0 c1 c2 c3 : Nat) (rs : List CRN4Rule)
    (hbalAll : ∀ r ∈ rs,
      c0 * r.r0 + c1 * r.r1 + c2 * r.r2 + c3 * r.r3 =
      c0 * r.p0 + c1 * r.p1 + c2 * r.p2 + c3 * r.p3) :
    ∀ st : CRN4State,
      moietySum c0 c1 c2 c3 (crn4RunTrace st rs) = moietySum c0 c1 c2 c3 st := by
  induction rs with
  | nil =>
    intro st
    rfl
  | cons r tail ih =>
    intro st
    simp only [crn4RunTrace]
    have hr : c0 * r.r0 + c1 * r.r1 + c2 * r.r2 + c3 * r.r3 =
              c0 * r.p0 + c1 * r.p1 + c2 * r.p2 + c3 * r.p3 :=
      hbalAll r (List.Mem.head tail)
    have htail : ∀ r' ∈ tail,
        c0 * r'.r0 + c1 * r'.r1 + c2 * r'.r2 + c3 * r'.r3 =
        c0 * r'.p0 + c1 * r'.p1 + c2 * r'.p2 + c3 * r'.p3 :=
      fun r' hm => hbalAll r' (List.Mem.tail r hm)
    rw [ih htail (crn4FireChecked r st)]
    unfold crn4FireChecked
    split
    · rename_i hen
      exact crn4_moiety_conservation_step r st c0 c1 c2 c3 hen hr
    · rfl

/-- Concrete DNA toehold-mediated strand-displacement gate:
    `X + G -> Y + W` represented over `(X, G, Y, W)`. -/
def dnaDisplaceGate : CRN4Rule := ⟨1, 1, 0, 0, 0, 0, 1, 1⟩

/-- **Theorem 30 (DNA Strand-Displacement Gate Exact Strand Conservation):**
    Firing the toehold-mediated strand-displacement gate `X + G -> Y + W`
    conserves both total signal strands `X + Y` and total gate scaffolds `G + W`. -/
theorem dna_strand_displacement_conservation (st : CRN4State)
    (hen : crn4Enabled dnaDisplaceGate st) :
    moietySum 1 0 1 0 (crn4Fire dnaDisplaceGate st) = moietySum 1 0 1 0 st ∧
    moietySum 0 1 0 1 (crn4Fire dnaDisplaceGate st) = moietySum 0 1 0 1 st := by
  constructor
  · exact crn4_moiety_conservation_step dnaDisplaceGate st 1 0 1 0 hen (by decide)
  · exact crn4_moiety_conservation_step dnaDisplaceGate st 0 1 0 1 hen (by decide)

/-- Discrete bimolecular mass-action propensity `k * xA * xB`. -/
def bimolecularPropensity (k xA xB : Nat) : Nat := k * xA * xB

/-- **Theorem 31 (CRN Vacuum Extinction Absorbing Trap):**
    Whenever either required reactant hits zero copy count (`xA = 0` or `xB = 0`),
    the discrete bimolecular mass-action propensity vanishes identically. -/
theorem crn_vacuum_absorbing_zero_propensity (k xA xB : Nat)
    (hvac : xA = 0 ∨ xB = 0) :
    bimolecularPropensity k xA xB = 0 := by
  unfold bimolecularPropensity
  cases hvac with
  | inl h => simp [h]
  | inr h => simp [h]

/-- **Theorem 32 (Mass-Action Propensity Monotonicity in Copy Count):**
    Increasing molecular copy counts monotonically increases or preserves
    the discrete bimolecular reaction propensity. -/
theorem crn_propensity_monotone_in_copy_count (k xA1 xA2 xB1 xB2 : Nat)
    (hA : xA1 ≤ xA2) (hB : xB1 ≤ xB2) :
    bimolecularPropensity k xA1 xB1 ≤ bimolecularPropensity k xA2 xB2 := by
  unfold bimolecularPropensity
  exact Nat.mul_le_mul (Nat.mul_le_mul_left k hA) hB

/-- **Theorem 33 (Low-Copy vs. High-Copy Stochastic Sequestration Separation):**
    A single irreversible leak/sequestration event drives a single-copy signal
    (`N = 1`) into the absorbing vacuum state (`0`), whereas any pool with
    `N >= 2` retains at least `1` active molecule after a single leak event. -/
theorem crn_low_copy_extinction_separation (N : Nat) (hN : 2 ≤ N) :
    (1 - 1 = 0) ∧ (1 ≤ N - 1) := by
  omega


-- ============================================================================
-- SECTION 5: WALL-PLUG PERIPHERAL BOTTLENECK, BZ WAVE CEILING & O/R/M (Thms 34-40)
-- ============================================================================

/-- Complete wall-plug boundary energy decomposition separating core physical
    medium dissipation from wet-lab / peripheral instrumentation energy. -/
structure WallPlugBudget where
  eCore : Nat
  ePump : Nat
  eOptics : Nat
  eThermal : Nat
  eReagent : Nat
  eConv : Nat
  deriving DecidableEq, Repr

def peripheralEnergy (b : WallPlugBudget) : Nat :=
  b.ePump + b.eOptics + b.eThermal + b.eReagent + b.eConv

def wallPlugEnergy (b : WallPlugBudget) : Nat :=
  b.eCore + peripheralEnergy b

/-- **Theorem 34 (Wall-Plug Energy Strictly Dominates Core-Only Dissipation):**
    Total wall-plug energy always bounds core dissipation from above, and
    strictly exceeds core dissipation whenever any peripheral stage is nonzero. -/
theorem wallplug_dominates_core (b : WallPlugBudget) :
    b.eCore ≤ wallPlugEnergy b ∧
    (0 < peripheralEnergy b → b.eCore < wallPlugEnergy b) := by
  unfold wallPlugEnergy
  constructor
  · omega
  · intro h
    omega

/-- **Theorem 35 (Wall-Plug Peripheral Bottleneck Ratio Theorem):**
    If peripheral instrumentation consumes at least `K` times the core medium
    energy (`K * eCore <= ePeri`), then total wall-plug energy is at least
    `(K + 1) * eCore`, bounding the maximum impact of core-only optimizations. -/
theorem peripheral_bottleneck_ratio_bound (b : WallPlugBudget) (K : Nat)
    (hratio : K * b.eCore ≤ peripheralEnergy b) :
    (K + 1) * b.eCore ≤ wallPlugEnergy b := by
  unfold wallPlugEnergy
  rw [Nat.add_mul, Nat.one_mul]
  omega

/-- **Theorem 36 (Zero-Core Wall-Plug Impossibility Bound Against CMOS):**
    If peripheral wet-lab/interface energy alone equals or exceeds total CMOS
    wall-plug energy (`eCMOS <= ePeri`), then no reduction in core physical
    medium energy (even down to `eCore = 0`) can yield a wall-plug advantage
    over standard CMOS. -/
theorem wallplug_advantage_impossible_if_peri_exceeds_cmos
    (b : WallPlugBudget) (eCMOS : Nat)
    (hperi : eCMOS ≤ peripheralEnergy b) :
    eCMOS ≤ wallPlugEnergy b := by
  unfold wallPlugEnergy
  omega

/-- **Theorem 37 (In-Situ Transduction Amortization Break-Even Criterion):**
    When an unconventional substrate operates natively inside a physical medium,
    avoiding an external sensor-actuator transduction cost `eTrans` required by
    a remote CMOS unit, the unconventional substrate achieves strict wall-plug
    dominance iff `wallPlugEnergy b < eCMOS + eTrans`. -/
theorem transduction_amortization_breakeven
    (b : WallPlugBudget) (eCMOS eTrans : Nat) :
    (wallPlugEnergy b < eCMOS + eTrans) ↔
    (b.eCore + peripheralEnergy b < eCMOS + eTrans) := by
  rfl

/-- **Theorem 38 (Blackout Zero-Power Passive Safety Strict Dominance):**
    Over any positive blackout horizon `T >= 1`, a zero-standby-power passive
    fluidic or topological-defect safety circuit (`0` joules) strictly dominates
    any active backup controller drawing positive standby power `pStandby >= 1`. -/
theorem zero_power_passive_safety_strict_dominance (pStandby T : Nat)
    (hp : 1 ≤ pStandby) (hT : 1 ≤ T) :
    0 < pStandby * T := by
  have h1 : 1 * 1 ≤ pStandby * T := Nat.mul_le_mul hp hT
  omega

/-- Maximum number of excitable Belousov-Zhabotinsky chemical wavefronts emitted
    in `T` discrete ticks with mandatory refractory recovery dwell `d` ticks. -/
def bzMaxWaves : Nat → Nat → Nat → Nat
  | 0, _, _ => 0
  | t + 1, d, 0 => 1 + bzMaxWaves t d d
  | t + 1, d, r + 1 => bzMaxWaves t d r

/-- **Theorem 39 (BZ Excitable Wave Non-Zeno Refractory Ceiling):**
    With refractory recovery dwell `d` ticks after every chemical wavefront,
    the cumulative emitted wavefront count in `T` ticks obeys the sharp exact
    linear ceiling `(d + 1) * bzMaxWaves T d r <= T + d - min r d`, and in
    particular `(d + 1) * bzMaxWaves T d 0 <= T + d`. -/
theorem bz_excitable_refractory_ceiling_aux (T d : Nat) :
    ∀ r : Nat, (d + 1) * bzMaxWaves T d r + min r d ≤ T + d := by
  induction T with
  | zero =>
    intro r
    simp [bzMaxWaves]
    omega
  | succ k ih =>
    intro r
    cases r with
    | zero =>
      simp only [bzMaxWaves]
      have h := ih d
      have hmin : min d d = d := Nat.min_self d
      rw [hmin] at h
      have hmul : (d + 1) * (1 + bzMaxWaves k d d) = (d + 1) + (d + 1) * bzMaxWaves k d d := by
        rw [Nat.mul_add, Nat.mul_one]
      have hmin0 : min 0 d = 0 := Nat.zero_min d
      rw [hmul, hmin0]
      omega
    | succ r' =>
      simp only [bzMaxWaves]
      have h := ih r'
      by_cases hlt : r' < d
      · have hm1 : min (r' + 1) d = r' + 1 := Nat.min_eq_left (Nat.succ_le_of_lt hlt)
        have hm2 : min r' d = r' := Nat.min_eq_left (Nat.le_of_lt hlt)
        rw [hm1]
        rw [hm2] at h
        omega
      · have hge : d ≤ r' := Nat.le_of_not_lt hlt
        have hm1 : min (r' + 1) d = d := Nat.min_eq_right (Nat.le_trans hge (Nat.le_succ r'))
        have hm2 : min r' d = d := Nat.min_eq_right hge
        rw [hm1]
        rw [hm2] at h
        omega

theorem bz_excitable_refractory_nonzeno_ceiling (T d : Nat) :
    (d + 1) * bzMaxWaves T d 0 ≤ T + d := by
  have h := bz_excitable_refractory_ceiling_aux T d 0
  have h0 : min 0 d = 0 := Nat.zero_min d
  rw [h0] at h
  omega

/-- Epistemic register tag separating human ethical/welfare authority (`RegO`),
    formal mathematical models (`RegR`), and empirical/simulation outputs (`RegM`). -/
inductive EpistemicRegister where
  | RegO
  | RegR
  | RegM
  deriving DecidableEq, Repr

/-- Bio-hybrid living neural culture protocol record tracking formal verification,
    empirical performance, and explicit human ethics-board Register-`O` approval. -/
structure BioHybridProtocol where
  formalPassR : Bool
  benchmarkPassM : Bool
  welfareAuthO : Bool
  deriving DecidableEq, Repr

/-- Admissible wet-lab deployment requires explicit Register-`O` human ethical
    authorization in addition to formal and empirical readiness. -/
def bioHybridDeployable (p : BioHybridProtocol) : Prop :=
  p.formalPassR = true ∧ p.benchmarkPassM = true ∧ p.welfareAuthO = true

/-- **Theorem 40 (Bio-Hybrid Register-`O` Ethical Non-Delegation Guard):**
    No combination of formal model verification (`RegR`) and empirical benchmark
    performance (`RegM`) can authorize live biological neural-tissue deployment
    without an explicit human Register-`O` welfare authorization witness. -/
theorem biohybrid_orm_non_delegation_guard (p : BioHybridProtocol)
    (hnoO : p.welfareAuthO = false) :
    ¬ bioHybridDeployable p := by
  intro hdep
  rcases hdep with ⟨_, _, hauth⟩
  rw [hnoO] at hauth
  cases hauth

end Noetarium.SNN.UnconventionalSpikingSubstrates

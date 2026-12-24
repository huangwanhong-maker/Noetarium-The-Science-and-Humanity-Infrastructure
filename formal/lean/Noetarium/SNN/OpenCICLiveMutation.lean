/-!
# Noetarium.SNN.OpenCICLiveMutation

Self-contained, machine-checked (`F2`, zero-`sorry`, standard axioms only) formal
verification kernel for live mutating spiking neural networks under `OpenCIC`
revision-safe claim carry, exact integer/scaled-rational interval enclosures,
fixed-kernel admission respecting Löb's self-reference boundary, digest-cached
certificates, and composite heterogeneous non-Zeno dwell bounds.

Verified directly under Lean `v4.36.0` with
`-D autoImplicit=false -D relaxedAutoImplicit=false`.
-/

namespace Noetarium.SNN.OpenCICLiveMutation

/-! ## Pillar 1: Multi-Unit Delayed SNN State & Queue-Preserving Live Migration -/

section DelayedNetworkMigration

/-- An in-flight synaptic spike packet scheduled inside the global delay queue `Q_c`. -/
structure SpikePacket where
  src : Nat
  target : Nat
  deliverAt : Nat
  weight : Int
  deriving DecidableEq, Repr

/-- Per-unit state inside a heterogeneous, structurally mutating spiking network. -/
structure UnitState where
  uid : Nat
  schema : Nat
  state : List Int
  refrac : Nat
  dwell : Nat
  deriving DecidableEq, Repr

/-- Directed delayed synaptic edge connecting presynaptic unit `pre` to postsynaptic `post`. -/
structure Synapse where
  pre : Nat
  post : Nat
  delay : Nat
  weight : Int
  deriving DecidableEq, Repr

/-- Global configuration of a live multi-unit delayed spiking network. -/
structure DelayedSNN where
  units : List UnitState
  edges : List Synapse
  queue : List SpikePacket
  clock : Nat
  epoch : Nat
  deriving DecidableEq, Repr

/-- Exact multiset multiplicity of spike packet `pkt` in pending queue `q`. -/
def queueCount (q : List SpikePacket) (pkt : SpikePacket) : Nat :=
  match q with
  | [] => 0
  | p :: ps => (if p = pkt then 1 else 0) + queueCount ps pkt

/-- Total signed synaptic charge currently in flight inside pending queue `q`. -/
def queueWeightSum : List SpikePacket → Int
  | [] => 0
  | p :: ps => p.weight + queueWeightSum ps

/-- Live per-unit schema migration rewriting only unit `targetUid` via `mapState`
    and setting its admitted refractory dwell `newDwell`, while strictly conserving
    `edges`, `queue`, and `clock` and advancing the schema `epoch`. -/
def migrateUnit (net : DelayedSNN) (targetUid : Nat) (newSchema : Nat)
    (mapState : List Int → List Int) (newDwell : Nat) : DelayedSNN :=
  { net with
    units := net.units.map (fun u =>
      if u.uid = targetUid then
        { u with schema := newSchema, state := mapState u.state, dwell := newDwell }
      else u)
    epoch := net.epoch + 1 }

/-- Live synaptic topology rewiring replacing `edges` while strictly conserving
    every unit state, every in-flight spike packet, and scheduler `clock`. -/
def rewireTopology (net : DelayedSNN) (newEdges : List Synapse) : DelayedSNN :=
  { net with
    edges := newEdges
    epoch := net.epoch + 1 }

/-- Naive queue-flushing migration baseline that clears `queue` upon schema edit. -/
def flushMigrateUnit (net : DelayedSNN) (targetUid : Nat) (newSchema : Nat)
    (mapState : List Int → List Int) (newDwell : Nat) : DelayedSNN :=
  { migrateUnit net targetUid newSchema mapState newDwell with queue := [] }

/-- **Theorem 1 (Queue Multiset Conservation Under Live Unit Migration):**
    Migrating any individual unit's schema and internal state preserves the pending
    spike queue identically and conserves the exact multiplicity of every packet. -/
theorem migrateUnit_preserves_queue_multiset
    (net : DelayedSNN) (uid s' d' : Nat) (f : List Int → List Int) (pkt : SpikePacket) :
    (migrateUnit net uid s' f d').queue = net.queue ∧
    queueCount (migrateUnit net uid s' f d').queue pkt = queueCount net.queue pkt :=
  ⟨rfl, rfl⟩

/-- **Theorem 2 (In-Flight Charge, Clock Preservation, and Epoch Advancement):**
    Live per-unit migration conserves total in-flight synaptic charge and scheduler
    clock identically while strictly advancing the schema epoch counter. -/
theorem migrateUnit_preserves_inflight_charge_and_clock
    (net : DelayedSNN) (uid s' d' : Nat) (f : List Int → List Int) :
    queueWeightSum (migrateUnit net uid s' f d').queue = queueWeightSum net.queue ∧
    (migrateUnit net uid s' f d').clock = net.clock ∧
    net.epoch < (migrateUnit net uid s' f d').epoch :=
  ⟨rfl, rfl, Nat.lt_succ_self net.epoch⟩

/-- **Theorem 3 (Frame Isolation of Non-Target Units Under Live Migration):**
    Every unit `u` whose identifier differs from `uid` survives `migrateUnit`
    bit-for-bit unchanged inside the post-migration unit list. -/
theorem migrateUnit_preserves_other_units
    (net : DelayedSNN) (uid s' d' : Nat) (f : List Int → List Int)
    (u : UnitState) (hmem : u ∈ net.units) (hne : u.uid ≠ uid) :
    u ∈ (migrateUnit net uid s' f d').units := by
  simp only [migrateUnit]
  refine List.mem_map.mpr ?_
  refine ⟨u, hmem, ?_⟩
  simp [hne]

/-- **Theorem 4 (Queue and Unit Conservation Under Live Topology Rewiring):**
    Rewiring synaptic edges conserves the pending queue multiset, total in-flight
    charge, every unit state, and scheduler clock while strictly advancing `epoch`. -/
theorem rewire_preserves_queue_and_units
    (net : DelayedSNN) (newEdges : List Synapse) (pkt : SpikePacket) :
    (rewireTopology net newEdges).units = net.units ∧
    queueCount (rewireTopology net newEdges).queue pkt = queueCount net.queue pkt ∧
    queueWeightSum (rewireTopology net newEdges).queue = queueWeightSum net.queue ∧
    (rewireTopology net newEdges).clock = net.clock ∧
    net.epoch < (rewireTopology net newEdges).epoch :=
  ⟨rfl, rfl, rfl, rfl, Nat.lt_succ_self net.epoch⟩

/-- **Theorem 5 (Naive Queue-Flushing Violates Conservation — Explicit Witness):**
    Flushing the pending queue during a live migration strictly drops an in-flight
    spike packet and destroys nonzero synaptic charge. -/
theorem naive_flush_violates_conservation_witness :
    let pkt : SpikePacket := ⟨0, 1, 5, 12⟩
    let net : DelayedSNN := ⟨[⟨0, 0, [3], 0, 2⟩], [], [pkt], 4, 0⟩
    let flushed := flushMigrateUnit net 0 1 (fun xs => xs) 2
    queueCount flushed.queue pkt < queueCount net.queue pkt ∧
    queueWeightSum flushed.queue ≠ queueWeightSum net.queue := by
  decide

end DelayedNetworkMigration

/-! ## Pillar 2: Exact Interval-Enclosure Soundness, Typed Embeddings & Guard Separation -/

section IntervalSoundness

/-- Closed exact integer (fixed-point scaled) interval `[lo, hi]` with proof `lo ≤ hi`. -/
structure IntBox where
  lo : Int
  hi : Int
  valid : lo ≤ hi
  deriving DecidableEq, Repr

/-- Membership of an exact integer state `x` inside interval enclosure `b`. -/
def IntBox.contains (b : IntBox) (x : Int) : Prop :=
  b.lo ≤ x ∧ x ≤ b.hi

/-- Exact width `hi - lo` of an interval enclosure. -/
def IntBox.width (b : IntBox) : Int :=
  b.hi - b.lo

/-- Point interval `[c, c]`. -/
def intBoxPoint (c : Int) : IntBox :=
  ⟨c, c, Int.le_refl c⟩

/-- Interval addition `[l₁, h₁] + [l₂, h₂] = [l₁ + l₂, h₁ + h₂]`. -/
def intBoxAdd (b1 b2 : IntBox) : IntBox where
  lo := b1.lo + b2.lo
  hi := b1.hi + b2.hi
  valid := Int.add_le_add b1.valid b2.valid

/-- Interval multiplication by an exact signed integer `a : Int`, reversing endpoints
    when `a < 0`. -/
def intBoxScale (a : Int) (b : IntBox) : IntBox :=
  if h : 0 ≤ a then
    ⟨a * b.lo, a * b.hi, Int.mul_le_mul_of_nonneg_left b.valid h⟩
  else
    ⟨a * b.hi, a * b.lo, Int.mul_le_mul_of_nonpos_left (by omega) b.valid⟩

/-- Interval 1D affine flow step `x ↦ a * x + c + u` for enclosed state `bx` and input `bu`. -/
def affineStep1D (a c : Int) (bx bu : IntBox) : IntBox :=
  intBoxAdd (intBoxAdd (intBoxScale a bx) (intBoxPoint c)) bu

/-- 2D product interval box `[v_lo, v_hi] × [w_lo, w_hi]` for 2D neuron schemas. -/
structure Box2 where
  vBox : IntBox
  wBox : IntBox
  deriving DecidableEq, Repr

/-- Membership of a 2D state pair `(v, w)` inside `Box2`. -/
def Box2.contains (B : Box2) (p : Int × Int) : Prop :=
  B.vBox.contains p.1 ∧ B.wBox.contains p.2

/-- Typed 1D-to-2D interval embedding `ι_{1→2}` pairing voltage enclosure `bv` with
    auxiliary variable enclosure `bw0`. -/
def iotaBox1to2 (bv bw0 : IntBox) : Box2 :=
  ⟨bv, bw0⟩

/-- Typed 2D-to-1D interval projection `π_{2→1}` retaining the voltage enclosure. -/
def piBox2to1 (B : Box2) : IntBox :=
  B.vBox

/-- **Theorem 6 (Interval Addition Soundness & Additive Width Law):**
    Interval addition encloses exact sums and adds interval widths exactly. -/
theorem intBox_add_sound (b1 b2 : IntBox) (x y : Int)
    (hx : b1.contains x) (hy : b2.contains y) :
    (intBoxAdd b1 b2).contains (x + y) ∧
    (intBoxAdd b1 b2).width = b1.width + b2.width := by
  refine ⟨⟨Int.add_le_add hx.1 hy.1, Int.add_le_add hx.2 hy.2⟩, ?_⟩
  simp only [IntBox.width, intBoxAdd]
  omega

/-- **Theorem 7 (Signed Integer Scaling Soundness):**
    For any signed integer factor `a` (positive, zero, or negative), `intBoxScale a b`
    soundly encloses `a * x` for every `x ∈ b`. -/
theorem intBox_scale_sound (a : Int) (b : IntBox) (x : Int) (hx : b.contains x) :
    (intBoxScale a b).contains (a * x) := by
  unfold intBoxScale IntBox.contains
  split
  · rename_i hpos
    exact ⟨Int.mul_le_mul_of_nonneg_left hx.1 hpos,
           Int.mul_le_mul_of_nonneg_left hx.2 hpos⟩
  · rename_i hneg
    have hle : a ≤ 0 := by omega
    exact ⟨Int.mul_le_mul_of_nonpos_left hle hx.2,
           Int.mul_le_mul_of_nonpos_left hle hx.1⟩

/-- **Theorem 8 (1D Affine Flow Step Enclosure Soundness):**
    One discrete affine neural update `a * x + c + u` stays strictly inside the
    certified interval image `affineStep1D a c bx bu`. -/
theorem affineStep1D_enclosure_sound (a c : Int) (bx bu : IntBox) (x u : Int)
    (hx : bx.contains x) (hu : bu.contains u) :
    (affineStep1D a c bx bu).contains (a * x + c + u) := by
  have h1 : (intBoxScale a bx).contains (a * x) := intBox_scale_sound a bx x hx
  have h2 : (intBoxPoint c).contains c := ⟨Int.le_refl c, Int.le_refl c⟩
  have h12 : (intBoxAdd (intBoxScale a bx) (intBoxPoint c)).contains (a * x + c) :=
    (intBox_add_sound _ _ _ _ h1 h2).1
  exact (intBox_add_sound _ _ _ _ h12 hu).1

/-- **Theorem 9 (Mixed-Dimension Typed Interval Embedding Soundness & Retraction):**
    Lifting a 1D interval enclosure to 2D via `iotaBox1to2` and projecting via `piBox2to1`
    preserves containment in both directions and satisfies exact retraction
    `piBox2to1 (iotaBox1to2 bv bw0) = bv`. -/
theorem embed1to2_box_sound_and_retract (bv bw0 : IntBox) (v w0 : Int)
    (hv : bv.contains v) (hw : bw0.contains w0) :
    (iotaBox1to2 bv bw0).contains (v, w0) ∧
    piBox2to1 (iotaBox1to2 bv bw0) = bv ∧
    (∀ (B : Box2) (p : Int × Int), B.contains p → (piBox2to1 B).contains p.1) := by
  refine ⟨⟨hv, hw⟩, rfl, ?_⟩
  intro B p hp
  exact hp.1

/-- **Theorem 10 (Threshold Guard Separation — Zero Spurious and Zero Missed Spikes):**
    If the enclosed upper bound satisfies `bv.hi < theta`, no concrete state in `bv`
    can emit a spurious spike; symmetrically, if `theta ≤ bv.lo`, every concrete state
    in `bv` fires without missed spikes. -/
theorem subthreshold_guard_separation (bv : IntBox) (theta : Int) :
    (bv.hi < theta → ∀ v : Int, bv.contains v → v < theta) ∧
    (theta ≤ bv.lo → ∀ v : Int, bv.contains v → theta ≤ v) := by
  refine ⟨?_, ?_⟩
  · intro hlt v hv
    exact Int.lt_of_le_of_lt hv.2 hlt
  · intro hle v hv
    exact Int.le_trans hle hv.1

/-- **Theorem 11 (Quantitative Guard-Margin Separation & Sharp Crossing Witness):**
    If nominal voltage `vNom` lies below threshold `theta` by margin `m = theta - vNom`
    and perturbation satisfies `|v - vNom| ≤ eps < m`, then `v < theta` strictly;
    conversely, whenever `m ≤ eps` and `0 ≤ m`, there exists a perturbed state within
    `eps` of `vNom` that crosses threshold (`theta ≤ v`). -/
theorem guard_margin_perturbation_safety (vNom theta eps : Int) (hm : 0 ≤ theta - vNom) :
    (eps < theta - vNom →
      ∀ v : Int, vNom - eps ≤ v → v ≤ vNom + eps → v < theta) ∧
    (theta - vNom ≤ eps →
      ∃ v : Int, vNom - eps ≤ v ∧ v ≤ vNom + eps ∧ theta ≤ v) := by
  constructor
  · intro hlt v _ hup
    omega
  · intro hge
    refine ⟨theta, ?_, ?_, Int.le_refl theta⟩ <;> omega

/-- Coupled 2D resonator step `(v, w) ↦ (v + w, -v + w)` (exact scaled 45-degree rotation). -/
def rotStepExact (p : Int × Int) : Int × Int :=
  (p.1 + p.2, (-p.1) + p.2)

/-- Stepwise axis-aligned box interval evaluation of `rotStepExact`. -/
def rotStepBox (B : Box2) : Box2 :=
  ⟨intBoxAdd B.vBox B.wBox, intBoxAdd (intBoxScale (-1) B.vBox) B.wBox⟩

/-- **Theorem 12 (2D Interval Wrapping-Effect Over-Approximation Witness):**
    Under two steps of `rotStepExact`, every point in `[-1, 1] × [-1, 1]` lands inside
    `[-2, 2] × [-2, 2]` (exact width 4), whereas stepwise axis-aligned interval arithmetic
    expands to `[-4, 4] × [-4, 4]` (width 8, a strict factor-of-2 wrapping blowup),
    while remaining sound for every concrete state. -/
theorem wrapping_effect_growth_witness :
    let unitBox : IntBox := ⟨-1, 1, by decide⟩
    let B0 : Box2 := ⟨unitBox, unitBox⟩
    let B2 := rotStepBox (rotStepBox B0)
    (∀ v w : Int, -1 ≤ v → v ≤ 1 → -1 ≤ w → w ≤ 1 →
      let p2 := rotStepExact (rotStepExact (v, w))
      (-2 ≤ p2.1 ∧ p2.1 ≤ 2) ∧ (-2 ≤ p2.2 ∧ p2.2 ≤ 2) ∧ B2.contains p2) ∧
    B2.vBox.width = 8 ∧
    B2.wBox.width = 8 := by
  dsimp only
  have hvLo : (rotStepBox (rotStepBox ⟨⟨-1, 1, by decide⟩, ⟨-1, 1, by decide⟩⟩)).vBox.lo = -4 := by decide
  have hvHi : (rotStepBox (rotStepBox ⟨⟨-1, 1, by decide⟩, ⟨-1, 1, by decide⟩⟩)).vBox.hi = 4 := by decide
  have hwLo : (rotStepBox (rotStepBox ⟨⟨-1, 1, by decide⟩, ⟨-1, 1, by decide⟩⟩)).wBox.lo = -4 := by decide
  have hwHi : (rotStepBox (rotStepBox ⟨⟨-1, 1, by decide⟩, ⟨-1, 1, by decide⟩⟩)).wBox.hi = 4 := by decide
  refine ⟨?_, by decide, by decide⟩
  intro v w hv1 hv2 hw1 hw2
  refine ⟨⟨?_, ?_⟩, ⟨?_, ?_⟩, ⟨⟨?_, ?_⟩, ⟨?_, ?_⟩⟩⟩
  · simp only [rotStepExact]; omega
  · simp only [rotStepExact]; omega
  · simp only [rotStepExact]; omega
  · simp only [rotStepExact]; omega
  · simp only [rotStepExact]; rw [hvLo]; omega
  · simp only [rotStepExact]; rw [hvHi]; omega
  · simp only [rotStepExact]; rw [hwLo]; omega
  · simp only [rotStepExact]; rw [hwHi]; omega

end IntervalSoundness

/-! ## Pillar 3: Live `OpenCIC` Revision-Safe Claim Carry & Joint-Panel Soundness -/

section OpenCICRevisionCarry

/-- Five-Tuple Dynamical Provenance Warrant binding occurrence, recording, and
    ingestion timestamps to schema epoch `sigmaEpoch` and recording kernel `kappaRec`. -/
structure EpochWarrant where
  tOccur : Nat
  tRecord : Nat
  tIngest : Nat
  sigmaEpoch : Nat
  kappaRec : Nat
  deriving DecidableEq, Repr

/-- Anti-hindsight admissibility predicate at replay cutoff `(tCut, epochCut)`. -/
def warrantAdmissibleAt (w : EpochWarrant) (tCut epochCut : Nat) : Prop :=
  w.tOccur ≤ w.tRecord ∧
  w.tRecord ≤ w.tIngest ∧
  w.tIngest ≤ tCut ∧
  w.sigmaEpoch ≤ epochCut

/-- **Theorem 13 (Anti-Hindsight Provenance Monotonicity & Future-Ingest Isolation):**
    Advancing the replay cutoff `(t1, e1) ≤ (t2, e2)` preserves every admitted warrant
    monotonically, while any future ingestion `tCut < w.tIngest` is provably excluded. -/
theorem warrant_anti_hindsight_and_isolation (w : EpochWarrant)
    (t1 t2 e1 e2 : Nat) (ht : t1 ≤ t2) (he : e1 ≤ e2) :
    (warrantAdmissibleAt w t1 e1 → warrantAdmissibleAt w t2 e2) ∧
    (t1 < w.tIngest → ¬ warrantAdmissibleAt w t1 e1) := by
  constructor
  · intro h
    exact ⟨h.1, h.2.1, Nat.le_trans h.2.2.1 ht, Nat.le_trans h.2.2.2 he⟩
  · intro hfut hadm
    exact Nat.not_le.mpr hfut hadm.2.2.1

section EpochClaimLattice

variable {W X Y Z : Type}

/-- Feasibility witness: at least one admissible world in `A` produces panel reading `x`. -/
def Possible (A : W → Prop) (p : W → X) (x : X) : Prop :=
  ∃ w : W, A w ∧ p w = x

/-- Universal validity of claim `Q` across all admissible worlds matching reading `x`. -/
def Holds (A : W → Prop) (p : W → X) (x : X) (Q : W → Prop) : Prop :=
  ∀ w : W, A w → p w = x → Q w

/-- Non-vacuous live claim: reading `x` is realized by an admissible world and every
    such world satisfies `Q`. -/
def Live (A : W → Prop) (p : W → X) (x : X) (Q : W → Prop) : Prop :=
  Possible A p x ∧ Holds A p x Q

/-- Epoch covering relation: every admissible world matching revised reading `(A', q, y)`
    also satisfies the prior epoch `(A, p, x)`. -/
def Covered (A : W → Prop) (p : W → X) (x : X)
    (A' : W → Prop) (q : W → Y) (y : Y) : Prop :=
  ∀ w : W, A' w → q w = y → A w ∧ p w = x

/-- **Theorem 14 (Exact Characterization of Revision-Safe Claim Carry):**
    Every claim `Q` valid at epoch `(A, p, x)` carries soundly to `(A', q, y)`
    if and only if `(A', q, y)` covers `(A, p, x)`. -/
theorem revision_carry_iff_covered
    (A : W → Prop) (p : W → X) (x : X)
    (A' : W → Prop) (q : W → Y) (y : Y) :
    (∀ Q : W → Prop, Holds A p x Q → Holds A' q y Q) ↔
    Covered A p x A' q y := by
  constructor
  · intro hAll w hA' hq
    have hSelf : Holds A p x (fun u => A u ∧ p u = x) := fun u hA hp => ⟨hA, hp⟩
    exact hAll (fun u => A u ∧ p u = x) hSelf w hA' hq
  · intro hcov Q hQ w hA' hq
    obtain ⟨hA, hp⟩ := hcov w hA' hq
    exact hQ w hA hp

/-- **Theorem 15 (Transitive Multi-Epoch Carry & Non-Vacuous Liveness Preservation):**
    `Covered` composes transitively across consecutive schema migrations, and when the
    target epoch remains feasible (`Possible A3 p3 x3`), any claim valid at epoch 1
    carries to a `Live` (non-vacuous) claim at epoch 3. -/
theorem revision_carry_chain_sound_and_live
    (A1 : W → Prop) (p1 : W → X) (x1 : X)
    (A2 : W → Prop) (p2 : W → Y) (x2 : Y)
    (A3 : W → Prop) (p3 : W → Z) (x3 : Z)
    (Q : W → Prop)
    (h12 : Covered A1 p1 x1 A2 p2 x2)
    (h23 : Covered A2 p2 x2 A3 p3 x3)
    (hQ1 : Holds A1 p1 x1 Q)
    (hPoss3 : Possible A3 p3 x3) :
    Covered A1 p1 x1 A3 p3 x3 ∧ Live A3 p3 x3 Q := by
  have h13 : Covered A1 p1 x1 A3 p3 x3 := by
    intro w hA3 hp3
    obtain ⟨hA2, hp2⟩ := h23 w hA3 hp3
    exact h12 w hA2 hp2
  refine ⟨h13, hPoss3, ?_⟩
  intro w hA3 hp3
  obtain ⟨hA1, hp1⟩ := h13 w hA3 hp3
  exact hQ1 w hA1 hp1

/-- **Theorem 16 (Empty-Fiber Vacuity Obstruction):**
    Whenever a schema migration collapses the feasible world fiber (`¬ Possible A' q y`),
    both `Q` and `¬ Q` hold vacuously under `Holds`, while `Live` strictly rejects both. -/
theorem empty_fiber_vacuity_obstruction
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

/-- **Theorem 17 (Joint-Panel Coverage Failure Witness vs. Joint-Panel Sufficiency):**
    (1) Marginal feasibility of panels `p1` and `p2` separately does NOT imply joint
    coverage or joint feasibility on correlated state spaces;
    (2) Joint covering `Covered A (p1, p2) (x1, x2) A' (q1, q2) (y1, y2)` is strictly
    sufficient to carry every joint-panel conclusion soundly. -/
theorem joint_panel_failure_vs_joint_coverage_sufficiency
    {X1 X2 Y1 Y2 : Type}
    (A A' : W → Prop)
    (p1 : W → X1) (p2 : W → X2) (x1 : X1) (x2 : X2)
    (q1 : W → Y1) (q2 : W → Y2) (y1 : Y1) (y2 : Y2)
    (Q : W → Prop) :
    (let B : Bool × Bool → Prop := fun w => w.1 = w.2
     Possible B Prod.fst true ∧
     Possible B Prod.snd false ∧
     ¬ Possible B (fun w => (w.1, w.2)) (true, false)) ∧
    (Covered A (fun w => (p1 w, p2 w)) (x1, x2) A' (fun w => (q1 w, q2 w)) (y1, y2) →
     Holds A (fun w => (p1 w, p2 w)) (x1, x2) Q →
     Holds A' (fun w => (q1 w, q2 w)) (y1, y2) Q) := by
  constructor
  · refine ⟨⟨(true, true), rfl, rfl⟩, ⟨(false, false), rfl, rfl⟩, ?_⟩
    rintro ⟨⟨a, b⟩, hab, hpair⟩
    have ha : a = true := congrArg Prod.fst hpair
    have hb : b = false := congrArg Prod.snd hpair
    rw [ha, hb] at hab
    exact Bool.noConfusion hab
  · intro hcov hQ w hA' hq
    obtain ⟨hA, hp⟩ := hcov w hA' hq
    exact hQ w hA hp

end EpochClaimLattice

end OpenCICRevisionCarry

/-! ## Pillar 4: Fixed-Kernel Admission, Löb's Self-Reference Boundary & Digest Cache -/

section FixedKernelAndLob

/-- Generic fixed, decidable verification kernel certifying an object-level predicate
    `PropObj` on `(State, Proposal)` pairs without modifying its own inference rules. -/
structure FixedKernel (State Proposal : Type) (PropObj : State → Proposal → Prop) where
  check : State → Proposal → Bool
  sound : ∀ st prop, check st prop = true → PropObj st prop

/-- Guarded execution step: applies `apply` only when `K.check st prop = true`,
    otherwise leaves `st` unchanged (fail-closed safety gate). -/
def guardedStep {State Proposal : Type} {PropObj : State → Proposal → Prop}
    (K : FixedKernel State Proposal PropObj)
    (apply : State → Proposal → State)
    (propose : State → Proposal)
    (st : State) : State :=
  let prop := propose st
  if K.check st prop = true then apply st prop else st

/-- Iterate `guardedStep` for `n` arbitrary live migration rounds. -/
def runGuarded {State Proposal : Type} {PropObj : State → Proposal → Prop}
    (K : FixedKernel State Proposal PropObj)
    (apply : State → Proposal → State)
    (propose : State → Proposal) : Nat → State → State
  | 0, st => st
  | n + 1, st => runGuarded K apply propose n (guardedStep K apply propose st)

/-- **Theorem 18 (Fixed-Kernel Universal Invariant Preservation Across `T` Live Steps):**
    Regardless of how an untrusted proposer `propose` generates candidate mutations
    (evolutionary, gradient, neural, or adversarial), if `Inv` holds initially and every
    kernel-admitted proposal preserves `Inv`, then `Inv` holds after ALL `T` steps. -/
theorem fixed_kernel_universal_invariant_preservation
    {State Proposal : Type} {PropObj : State → Proposal → Prop}
    (K : FixedKernel State Proposal PropObj)
    (apply : State → Proposal → State)
    (propose : State → Proposal)
    (Inv : State → Prop)
    (hPres : ∀ st prop, Inv st → PropObj st prop → Inv (apply st prop))
    (T : Nat) (st0 : State) (h0 : Inv st0) :
    Inv (runGuarded K apply propose T st0) := by
  induction T generalizing st0 with
  | zero => exact h0
  | succ k ih =>
    apply ih
    dsimp only [guardedStep]
    split
    · rename_i hok
      exact hPres st0 (propose st0) h0 (K.sound st0 (propose st0) hok)
    · exact h0

/-- **Theorem 19 (Löb's Self-Reference Boundary for Kernel Self-Modification):**
    (1) Under modus ponens and Gödel's second incompleteness barrier (`¬ Prov K (Con K)`),
    no kernel `K` can prove `Con K'` for any self-modified successor `K'` whose consistency
    provably entails `Con K`.
    (2) Under Löb's rule (`Prov K (imp (ProvF φ) φ) → Prov K φ`), if `K` asserts its own
    soundness reflection `Prov K (imp (ProvF bot) bot)`, then `K` proves `bot` (collapsing
    to inconsistency). Hence certified live evolution separates an untrusted object-level
    proposer from a fixed kernel `K`. -/
theorem lob_self_certification_barrier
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

/-- Content-addressed certificate cache storing digests of previously verified object keys. -/
structure CertCache (Key Digest : Type) [DecidableEq Digest] (check : Key → Bool) where
  digest : Key → Digest
  injective : ∀ k1 k2, digest k1 = digest k2 → k1 = k2
  entries : List Digest
  allVerified : ∀ d ∈ entries, ∃ k : Key, digest k = d ∧ check k = true

/-- Fast cache lookup by digest. -/
def lookupCache {Key Digest : Type} [DecidableEq Digest] {check : Key → Bool}
    (C : CertCache Key Digest check) (k : Key) : Bool :=
  C.entries.contains (C.digest k)

/-- Monotone insertion of a newly verified key into the certificate cache. -/
def insertCache {Key Digest : Type} [DecidableEq Digest] {check : Key → Bool}
    (C : CertCache Key Digest check) (k : Key) (hok : check k = true) :
    CertCache Key Digest check where
  digest := C.digest
  injective := C.injective
  entries := C.digest k :: C.entries
  allVerified := by
    intro d hd
    rcases List.mem_cons.mp hd with rfl | hrest
    · exact ⟨k, rfl, hok⟩
    · exact C.allVerified d hrest

/-- **Theorem 20 (Digest-Cached Certificate Soundness & Monotonicity):**
    (1) Every digest cache hit on a collision-free canonical key guarantees full kernel
    acceptance (`check k = true`) and thus object-level safety `PropObj k`;
    (2) Inserting a kernel-verified key preserves cache soundness and guarantees a hit on
    subsequent lookup while retaining all prior cache hits. -/
theorem digest_cache_admission_soundness
    {Key Digest : Type} [DecidableEq Digest]
    {PropObj : Key → Prop} {check : Key → Bool}
    (hSound : ∀ k, check k = true → PropObj k)
    (C : CertCache Key Digest check) (k k' : Key) :
    (lookupCache C k = true → check k = true ∧ PropObj k) ∧
    (∀ hok : check k = true,
      lookupCache (insertCache C k hok) k = true ∧
      (lookupCache C k' = true → lookupCache (insertCache C k hok) k' = true)) := by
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

/-- Concrete live SNN migration proposal submitted by an untrusted proposer. -/
structure SNNMigrationProposal where
  targetUid : Nat
  newSchema : Nat
  newDwell : Nat
  clockAfter : Nat
  queueAfter : List SpikePacket
  stateLo : Int
  stateHi : Int
  theta : Int
  deriving DecidableEq, Repr

/-- Object-level five-property safety specification for a live SNN migration proposal. -/
def SNNProposalSafe (net : DelayedSNN) (p : SNNMigrationProposal) : Prop :=
  p.queueAfter = net.queue ∧
  p.clockAfter = net.clock ∧
  1 ≤ p.newDwell ∧
  p.stateLo ≤ p.stateHi ∧
  p.stateHi < p.theta

/-- Decidable executable admission kernel checking all five safety conditions. -/
def snnKernelCheck (net : DelayedSNN) (p : SNNMigrationProposal) : Bool :=
  decide (p.queueAfter = net.queue) &&
  decide (p.clockAfter = net.clock) &&
  decide (1 ≤ p.newDwell) &&
  decide (p.stateLo ≤ p.stateHi) &&
  decide (p.stateHi < p.theta)

/-- **Theorem 21 (Concrete SNN Kernel Soundness & Four-Class Adversarial Rejection):**
    (1) Whenever `snnKernelCheck net p = true`, all five safety properties hold;
    (2) Concrete adversarial proposals exhibiting queue drop, clock rewind, zero dwell,
    or threshold violation are each provably rejected (`= false`). -/
theorem concrete_snn_kernel_soundness :
    (∀ net p, snnKernelCheck net p = true → SNNProposalSafe net p) ∧
    (let pkt : SpikePacket := ⟨0, 1, 10, 5⟩
     let net : DelayedSNN := ⟨[⟨0, 0, [2], 0, 2⟩], [], [pkt], 7, 1⟩
     let badQueue : SNNMigrationProposal := ⟨0, 1, 2, 7, [], 0, 5, 10⟩
     let badClock : SNNMigrationProposal := ⟨0, 1, 2, 6, [pkt], 0, 5, 10⟩
     let badDwell : SNNMigrationProposal := ⟨0, 1, 0, 7, [pkt], 0, 5, 10⟩
     let badGuard : SNNMigrationProposal := ⟨0, 1, 2, 7, [pkt], 0, 11, 10⟩
     snnKernelCheck net badQueue = false ∧
     snnKernelCheck net badClock = false ∧
     snnKernelCheck net badDwell = false ∧
     snnKernelCheck net badGuard = false) := by
  constructor
  · intro net p hok
    unfold snnKernelCheck at hok
    simp only [Bool.and_eq_true, decide_eq_true_eq] at hok
    rcases hok with ⟨⟨⟨⟨hq, hc⟩, hd⟩, hbox⟩, hth⟩
    exact ⟨hq, hc, hd, hbox, hth⟩
  · decide

end FixedKernelAndLob

/-! ## Pillar 5: Composite Non-Zeno Dwell Bounds Across Heterogeneous Schemas -/

section CompositeNonZeno

/-- Maximum spikes emitted by a single unit across a live heterogeneous sequence of
    per-step active schema dwells `ds`, starting from refractory counter `r`. -/
def heteroSpikes : List Nat → Nat → Nat
  | [], _ => 0
  | d :: rest, 0 => 1 + heteroSpikes rest d
  | _ :: rest, r + 1 => heteroSpikes rest r

/-- Strengthened inductive invariant for heterogeneous non-Zeno counting. -/
private theorem heteroSpikes_inv (dMin : Nat) (ds : List Nat)
    (hd : ∀ d ∈ ds, dMin ≤ d) (r : Nat) :
    (dMin + 1) * heteroSpikes ds r + min r dMin ≤ ds.length + dMin := by
  induction ds generalizing r with
  | nil =>
    simp only [heteroSpikes, List.length_nil]
    omega
  | cons d rest ih =>
    have hdHead : dMin ≤ d := hd d List.mem_cons_self
    have hdRest : ∀ x ∈ rest, dMin ≤ x := fun x hx => hd x (List.mem_cons_of_mem d hx)
    cases r with
    | zero =>
      simp only [heteroSpikes, List.length_cons]
      have hrec := ih hdRest d
      have hmin : min d dMin = dMin := Nat.min_eq_right hdHead
      rw [hmin] at hrec
      rw [Nat.mul_add, Nat.mul_one]
      omega
    | succ r' =>
      simp only [heteroSpikes, List.length_cons]
      have hrec := ih hdRest r'
      omega

/-- **Theorem 22 (Universal Heterogeneous Non-Zeno Dwell Ceiling):**
    For ANY minimum admitted refractory dwell `dMin` and ANY arbitrary sequence of
    heterogeneous schema switches `ds` whose dwells all satisfy `dMin ≤ d`, the total
    spike count obeys `(dMin + 1) * heteroSpikes ds r ≤ ds.length + dMin` from every
    initial refractory state `r`, and `(dMin + 1) * heteroSpikes ds r ≤ ds.length`
    whenever `dMin ≤ r`. -/
theorem hetero_non_zeno_general_dwell_bound (dMin : Nat) (ds : List Nat)
    (hd : ∀ d ∈ ds, dMin ≤ d) (r : Nat) :
    (dMin + 1) * heteroSpikes ds r ≤ ds.length + dMin ∧
    (dMin ≤ r → (dMin + 1) * heteroSpikes ds r ≤ ds.length) := by
  have hinv := heteroSpikes_inv dMin ds hd r
  constructor
  · omega
  · intro hr
    have hmin : min r dMin = dMin := Nat.min_eq_right hr
    rw [hmin] at hinv
    omega

/-- Total spikes summed across a list of heterogeneous units, each specified by its
    `(dwellSchedule, initialRefrac)` pair. -/
def networkHeteroSpikes : List (List Nat × Nat) → Nat
  | [] => 0
  | (ds, r) :: rest => heteroSpikes ds r + networkHeteroSpikes rest

/-- **Theorem 23 (Composite Network-Wide Non-Zeno Spike Ceiling):**
    Across an `N`-unit mutating network in which every unit executes `T` steps under
    kernel-admitted schemas with dwell `≥ dMin`, the total network spike count satisfies
    `(dMin + 1) * networkHeteroSpikes netSched ≤ netSched.length * (T + dMin)`. -/
theorem composite_network_spike_ceiling (dMin T : Nat) (netSched : List (List Nat × Nat))
    (hLen : ∀ item ∈ netSched, item.1.length = T)
    (hDwell : ∀ item ∈ netSched, ∀ d ∈ item.1, dMin ≤ d) :
    (dMin + 1) * networkHeteroSpikes netSched ≤ netSched.length * (T + dMin) := by
  induction netSched with
  | nil =>
    simp [networkHeteroSpikes]
  | cons head tail ih =>
    rcases head with ⟨ds, r⟩
    have hdsLen : ds.length = T := hLen (ds, r) List.mem_cons_self
    have hdsDwell : ∀ d ∈ ds, dMin ≤ d := hDwell (ds, r) List.mem_cons_self
    have hUnit := (hetero_non_zeno_general_dwell_bound dMin ds hdsDwell r).1
    rw [hdsLen] at hUnit
    have hTail := ih
      (fun item hm => hLen item (List.mem_cons_of_mem _ hm))
      (fun item hm => hDwell item (List.mem_cons_of_mem _ hm))
    simp only [networkHeteroSpikes, List.length_cons]
    have hDist : (dMin + 1) * (heteroSpikes ds r + networkHeteroSpikes tail) =
        (dMin + 1) * heteroSpikes ds r + (dMin + 1) * networkHeteroSpikes tail :=
      Nat.mul_add _ _ _
    have hRhs : (tail.length + 1) * (T + dMin) =
        (T + dMin) + tail.length * (T + dMin) := by
      rw [Nat.add_mul, Nat.one_mul, Nat.add_comm]
    rw [hDist, hRhs]
    exact Nat.add_le_add hUnit hTail

/-- **Theorem 24 (Zero-Dwell Zeno Saturation Witness):**
    If an unverified schema permits `dwell = 0`, a unit emits `T` spikes in `T` steps,
    strictly breaching the non-Zeno ceiling for every `dMin ≥ 1` and `T ≥ 2`. -/
theorem zero_dwell_zeno_explosion_witness (T : Nat) :
    heteroSpikes (List.replicate T 0) 0 = T ∧
    (∀ dMin : Nat, 1 ≤ dMin → 2 ≤ T →
      T + dMin < (dMin + 1) * heteroSpikes (List.replicate T 0) 0) := by
  have hEq : heteroSpikes (List.replicate T 0) 0 = T := by
    induction T with
    | zero => rfl
    | succ k ih =>
      simp only [List.replicate_succ, heteroSpikes, ih]
      omega
  refine ⟨hEq, ?_⟩
  intro dMin hd hT
  rw [hEq]
  have h1 : 1 * T ≤ dMin * T := Nat.mul_le_mul_right T hd
  have h2 : dMin + 1 ≤ dMin * T := by
    have hm : dMin * 2 ≤ dMin * T := Nat.mul_le_mul_left dMin hT
    omega
  have hmul : (dMin + 1) * T = dMin * T + T := by
    rw [Nat.add_mul, Nat.one_mul]
  omega

end CompositeNonZeno

end Noetarium.SNN.OpenCICLiveMutation

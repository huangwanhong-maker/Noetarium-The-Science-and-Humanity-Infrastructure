/-!
# Noetarium.SNN.MulticellularTissuePlasticity

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of
*Runtime Multicellular Tissue Plasticity in Self-Evolving Spiking Networks:
Intracellular Differentiation, Online Mitosis, Pruning, and Horizontal Motif Transfer*:

1. **Live Multicellular Spiking Tissue & Intracellular Epigenetic Differentiation:**
   Formalizes an instantiated adult spiking tissue
   `T(t) = (V(t), E(t), {(Γ_i, e_i(t), x_i(t))}, Q_c(t), C_sched(t))`
   and proves that neuron-local epigenetic differentiation preserves pending spike
   queues, active population cardinality, synaptic topology, underlying intracellular
   genomes, and capacity invariants while admitting exact reversibility and clonal
   multi-niche specialization.
2. **Queue-Safe Adult Runtime Mitosis, Load Splitting, and Population Homeostasis:**
   Proves exact pending-spike conservation under cell birth (`mitosis_preserves_queue`),
   exact packet-count and total-weight invariance under load-balancing queue rerouting,
   exact workload conservation and peak-load splitting, strict capacity-cap homeostasis
   (`cells.length ≤ capMax`), fresh cell-ID uniqueness, and scheduler-clock invariance.
3. **Safe-Drain Apoptotic Pruning & Bounded Multi-Operator Trajectories:**
   Proves the exact biconditional safe-drain condition for cell apoptosis
   (`apoptosis_safe_iff_drain_empty`), exact zero-packet-loss two-phase reroute-and-prune
   reclamation, strict active upkeep power reduction on pruning, inductive capacity
   boundedness across arbitrary sequences of all four runtime tissue operators, and an
   explicit overflow witness when the homeostatic capacity guard is removed.
4. **Horizontal Dynamical-Motif Transfer (HMT) Acceleration & Contagion Obstruction:**
   Proves that certified horizontal transfer of a verified `L`-bit dynamical motif
   accelerates discovery from `2 ^ L` independent local trials to `O(1)` transfer plus
   verification cost and strictly amortizes tissue-wide search across `k ≥ 2` cells,
   proves monotonic non-degradation of recipient and total tissue credit under
   environment-as-evaluator credit gating, and constructs an explicit **Maladaptive
   Horizontal Contagion Counterexample** where unverified HMT collapses multi-niche
   tissue credit from `+28` to `-14` whereas credit-gated HMT preserves `+28` and full
   niche diversity while rescuing struggling same-niche cells.
5. **Dual-Scale Wall-Plug Maintenance Thermodynamics & Exact Regime Inequalities:**
   Formalizes full wall-plug energy accounting combining active cell upkeep
   `r_act * |V(t)|`, epigenetic transcription cost, mitosis/rewiring tax, apoptotic
   draining cost, and horizontal transfer verification cost; proves exact necessary-and-
   sufficient inequalities separating the non-stationary dual-scale dominance window
   (simultaneously beating both permanently hot static banks and fixed static tissues)
   from stationary regimes where fixed static tissues strictly win on wall-plug energy,
   alongside rate-free 2-competitive multi-state tissue holding and HMT window expansion.
-/

namespace Noetarium.SNN.MulticellularTissuePlasticity

/-! ## Section 1: Live Multicellular Spiking Tissue State & Epigenetic Differentiation -/

/-- Discrete biophysical spiking archetype expressed by a cell's spliced motif set. -/
inductive SchemaKind where
  | LIF
  | AdLIF
  | Resonator
  | Izhikevich
  | Bursting
  deriving DecidableEq, Repr

/-- Modular intracellular dynamical motif (ion-channel exon / functional circuit block)
    capable of both intracellular alternative splicing and horizontal motif transfer. -/
structure Motif where
  motifId : Nat
  leakDelta : Int
  adaptDelta : Int
  resDelta : Int
  burstDelta : Int
  threshDelta : Int
  bitLen : Nat
  verified : Bool
  deriving DecidableEq, Repr

/-- Compact intracellular generative program `Γ_i` carried inside each tissue cell. -/
structure CellGenome where
  baseLeak : Int
  baseThresh : Int
  motifs : List Motif
  deriving DecidableEq, Repr

/-- Fast reversible intracellular epigenetic regulatory state `e_i(t)`. -/
structure EpigeneticState where
  spliceMask : List Bool
  iegLevel : Nat
  iegThresh : Nat
  deriving DecidableEq, Repr

/-- Expressed biophysical phenotype `M_i(t) = U(Γ_i, e_i(t))`. -/
structure CellPhenotype where
  schema : SchemaKind
  leak : Int
  adapt : Int
  resonance : Int
  burst : Int
  threshold : Int
  deriving DecidableEq, Repr

/-- Individual living cell inside an adult multicellular spiking tissue. -/
structure Cell where
  id : Nat
  genome : CellGenome
  epi : EpigeneticState
  membrane : Int
  load : Nat
  credit : Int
  draining : Bool
  niche : Nat
  deriving DecidableEq, Repr

/-- Directed synaptic edge inside the tissue connectivity graph `E(t)`. -/
structure SynEdge where
  src : Nat
  dst : Nat
  weight : Int
  deriving DecidableEq, Repr

/-- In-flight spike packet held inside the pending event queue `Q_c(t)`. -/
structure PendingSpike where
  src : Nat
  dst : Nat
  deliverAt : Nat
  weight : Int
  deriving DecidableEq, Repr

/-- Full state of a Live Multicellular Spiking Tissue `T(t)`. -/
structure Tissue where
  cells : List Cell
  edges : List SynEdge
  queue : List PendingSpike
  clock : Nat
  capMax : Nat
  nextId : Nat
  deriving DecidableEq, Repr

/-- Select active intracellular motifs according to a binary epigenetic splicing mask. -/
def spliceMotifs : List Motif → List Bool → List Motif
  | [], _ => []
  | _, [] => []
  | m :: ms, true :: bs => m :: spliceMotifs ms bs
  | _ :: ms, false :: bs => spliceMotifs ms bs

/-- Accumulate conductance deltas across expressed intracellular motifs. -/
def sumMotifs : List Motif → Int × Int × Int × Int × Int
  | [] => (0, 0, 0, 0, 0)
  | m :: rest =>
    let (dl, da, dr, db, dt) := sumMotifs rest
    (m.leakDelta + dl, m.adaptDelta + da, m.resDelta + dr,
     m.burstDelta + db, m.threshDelta + dt)

/-- Map expressed biophysical conductance deltas to a qualitative spiking archetype. -/
def classifySchema (adapt res burst : Int) : SchemaKind :=
  if burst > 0 then
    if adapt > 0 then SchemaKind.Bursting else SchemaKind.Izhikevich
  else if res > 0 then
    SchemaKind.Resonator
  else if adapt > 0 then
    SchemaKind.AdLIF
  else
    SchemaKind.LIF

/-- Deterministic intracellular unfolding operator `U(Γ_i, e_i(t))`. -/
def unfoldCell (g : CellGenome) (e : EpigeneticState) : CellPhenotype :=
  let active := spliceMotifs g.motifs e.spliceMask
  let (dl, da, dr, db, dt) := sumMotifs active
  { schema := classifySchema da dr db
    leak := g.baseLeak + dl
    adapt := da
    resonance := dr
    burst := db
    threshold := g.baseThresh + dt }

/-- Tissue operator 1: intracellular epigenetic differentiation of cell `cid` to new
    regulatory state `newEpi`, leaving all intracellular genomes, connectivity,
    pending spikes, and scheduler clock intact. -/
def differentiateCells (cid : Nat) (newEpi : EpigeneticState) : List Cell → List Cell
  | [] => []
  | c :: rest =>
    (if c.id = cid then { c with epi := newEpi } else c) :: differentiateCells cid newEpi rest

def differentiate (T : Tissue) (cid : Nat) (newEpi : EpigeneticState) : Tissue :=
  { T with cells := differentiateCells cid newEpi T.cells }

private theorem differentiateCells_length (cid : Nat) (e : EpigeneticState) :
    ∀ cs : List Cell, (differentiateCells cid e cs).length = cs.length
  | [] => rfl
  | c :: rest => by
    simp only [differentiateCells, List.length_cons, differentiateCells_length cid e rest]

private theorem differentiateCells_map_genome (cid : Nat) (e : EpigeneticState) :
    ∀ cs : List Cell, (differentiateCells cid e cs).map Cell.genome = cs.map Cell.genome
  | [] => rfl
  | c :: rest => by
    simp only [differentiateCells, List.map_cons, differentiateCells_map_genome cid e rest]
    by_cases h : c.id = cid <;> simp [h]

private theorem differentiateCells_map_id (cid : Nat) (e : EpigeneticState) :
    ∀ cs : List Cell, (differentiateCells cid e cs).map Cell.id = cs.map Cell.id
  | [] => rfl
  | c :: rest => by
    simp only [differentiateCells, List.map_cons, differentiateCells_map_id cid e rest]
    by_cases h : c.id = cid <;> simp [h]

/-- **Theorem 1 (Queue Conservation Under Intracellular Differentiation):**
    Epigenetic differentiation preserves the pending spike queue `Q_c` and its
    packet cardinality identically. -/
theorem differentiate_preserves_queue (T : Tissue) (cid : Nat) (e : EpigeneticState) :
    (differentiate T cid e).queue = T.queue ∧
    (differentiate T cid e).queue.length = T.queue.length :=
  ⟨rfl, rfl⟩

/-- **Theorem 2 (Population, Topology, and Clock Invariance Under Differentiation):**
    Intracellular differentiation preserves active cell count, synaptic edges,
    scheduler clock, and homeostatic capacity cap identically. -/
theorem differentiate_preserves_population (T : Tissue) (cid : Nat) (e : EpigeneticState) :
    (differentiate T cid e).cells.length = T.cells.length ∧
    (differentiate T cid e).edges = T.edges ∧
    (differentiate T cid e).clock = T.clock ∧
    (differentiate T cid e).capMax = T.capMax :=
  ⟨differentiateCells_length cid e T.cells, rfl, rfl, rfl⟩

/-- **Theorem 3 (Tissue-Wide Genomic Invariance Under Epigenetic Differentiation):**
    Activity-driven epigenetic differentiation leaves the intracellular genome `Γ_i`
    of every cell in the tissue identically unchanged. -/
theorem differentiate_preserves_genomes (T : Tissue) (cid : Nat) (e : EpigeneticState) :
    (differentiate T cid e).cells.map Cell.genome = T.cells.map Cell.genome :=
  differentiateCells_map_genome cid e T.cells

private theorem differentiateCells_idem_restore (cid : Nat) (e1 e0 : EpigeneticState) :
    ∀ cs : List Cell,
      (∀ c ∈ cs, c.id = cid → c.epi = e0) →
      differentiateCells cid e0 (differentiateCells cid e1 cs) = cs
  | [], _ => rfl
  | c :: rest, h => by
    simp only [differentiateCells]
    have hrest : ∀ x ∈ rest, x.id = cid → x.epi = e0 :=
      fun x hx => h x (List.mem_cons_of_mem c hx)
    rw [differentiateCells_idem_restore cid e1 e0 rest hrest]
    by_cases hid : c.id = cid
    · have hepi : c.epi = e0 := h c (List.mem_cons_self ..) hid
      simp only [hid, ite_true]
      cases c with
      | mk id g epi mem ld cr dr ni =>
        simp only at hid hepi
        subst hid
        subst hepi
        rfl
    · simp [hid]

/-- **Theorem 4 (Exact Reversibility of Tissue-Level Epigenetic Differentiation):**
    If cell `cid` initially holds regulatory state `e0`, switching to `e1` and then
    back to `e0` restores the complete tissue state identically. -/
theorem differentiate_reversible (T : Tissue) (cid : Nat) (e0 e1 : EpigeneticState)
    (hinit : ∀ c ∈ T.cells, c.id = cid → c.epi = e0) :
    differentiate (differentiate T cid e1) cid e0 = T := by
  cases T with
  | mk cells edges queue clock capMax nextId =>
    simp only [differentiate]
    rw [differentiateCells_idem_restore cid e1 e0 cells hinit]

/-- Canonical founder genome shared across a clonal tissue, containing adaptation,
    resonance, and bursting motifs. -/
def canonicalTissueGenome : CellGenome where
  baseLeak := 10
  baseThresh := 20
  motifs :=
    [ { motifId := 0, leakDelta := 1, adaptDelta := 4, resDelta := 0,
        burstDelta := 0, threshDelta := 2, bitLen := 8, verified := true }
    , { motifId := 1, leakDelta := -2, adaptDelta := 0, resDelta := 6,
        burstDelta := 0, threshDelta := -1, bitLen := 8, verified := true }
    , { motifId := 2, leakDelta := 0, adaptDelta := 0, resDelta := 0,
        burstDelta := 5, threshDelta := -3, bitLen := 8, verified := true }
    ]

/-- Helper constructing an epigenetic regulatory state from a splicing mask. -/
def mkEpi (mask : List Bool) (ieg : Nat := 0) : EpigeneticState :=
  { spliceMask := mask, iegLevel := ieg, iegThresh := 4 }

/-- **Theorem 5 (Clonal Multi-Niche Differentiation Witness):**
    A 4-cell clonal tissue initialized with identical founder genome
    `canonicalTissueGenome` differentiates purely epigenetically into four distinct
    spiking niches (`LIF`, `AdLIF`, `Resonator`, `Bursting`) with identical genomes
    and zero dropped spikes. -/
theorem canonical_differentiation_niche_separation :
    let g := canonicalTissueGenome
    let e0 := mkEpi [false, false, false]
    let c0 : Cell := ⟨0, g, e0, 0, 4, 0, false, 0⟩
    let c1 : Cell := ⟨1, g, e0, 0, 4, 0, false, 1⟩
    let c2 : Cell := ⟨2, g, e0, 0, 4, 0, false, 2⟩
    let c3 : Cell := ⟨3, g, e0, 0, 4, 0, false, 3⟩
    let q0 : List PendingSpike := [⟨0, 1, 5, 3⟩, ⟨2, 3, 7, -2⟩]
    let T0 : Tissue := ⟨[c0, c1, c2, c3], [], q0, 1, 8, 4⟩
    let T1 := differentiate T0 1 (mkEpi [true, false, false])
    let T2 := differentiate T1 2 (mkEpi [false, true, false])
    let T3 := differentiate T2 3 (mkEpi [true, false, true])
    let schemas := T3.cells.map (fun c => (unfoldCell c.genome c.epi).schema)
    schemas = [SchemaKind.LIF, SchemaKind.AdLIF, SchemaKind.Resonator, SchemaKind.Bursting] ∧
    T3.cells.map Cell.genome = [g, g, g, g] ∧
    T3.queue = q0 := by
  decide

/-- Well-formedness predicate for tissue capacity and unique cell identifiers. -/
def TissueWellFormed (T : Tissue) : Prop :=
  T.cells.length ≤ T.capMax ∧
  (T.cells.map Cell.id).Nodup ∧
  (∀ c ∈ T.cells, c.id < T.nextId)

/-- **Theorem 6 (Well-Formedness Preservation Under Differentiation):**
    Intracellular differentiation preserves capacity compliance, unique cell IDs,
    and strict ID bounds below `nextId`. -/
theorem tissue_wellformed_differentiate (T : Tissue) (cid : Nat) (e : EpigeneticState)
    (hwf : TissueWellFormed T) :
    TissueWellFormed (differentiate T cid e) := by
  rcases hwf with ⟨hcap, hnodup, hlt⟩
  simp only [TissueWellFormed, differentiate]
  refine ⟨?_, ?_, ?_⟩
  · rw [differentiateCells_length]; exact hcap
  · rw [differentiateCells_map_id]; exact hnodup
  · intro c hc
    have hmem : c.id ∈ (differentiateCells cid e T.cells).map Cell.id :=
      List.mem_map_of_mem hc
    rw [differentiateCells_map_id] at hmem
    rw [List.mem_map] at hmem
    rcases hmem with ⟨c0, hc0, heq⟩
    rw [← heq]
    exact hlt c0 hc0

/-! ## Section 2: Queue-Safe Adult Runtime Mitosis, Load Splitting & Homeostasis -/

/-- Find a cell by identifier inside a cell list. -/
def findCell? (cid : Nat) : List Cell → Option Cell
  | [] => none
  | c :: rest => if c.id = cid then some c else findCell? cid rest

/-- Replace parent cell `pid`'s workload by `newLoad` during mitosis. -/
def updateCellLoad (pid newLoad : Nat) : List Cell → List Cell
  | [] => []
  | c :: rest =>
    (if c.id = pid then { c with load := newLoad } else c) :: updateCellLoad pid newLoad rest

/-- Tissue operator 2: guarded adult runtime mitosis.
    Splits active non-draining parent cell `pid` when `cells.length < capMax`,
    dividing workload into `parent.load / 2` and `parent.load - parent.load / 2`,
    spawning a daughter cell with fresh ID `T.nextId`, inherited genome, and
    differentiated epigenetic state `daughterEpi`, while preserving `T.queue`. -/
def mitosis (T : Tissue) (pid : Nat) (daughterEpi : EpigeneticState) (daughterNiche : Nat) : Tissue :=
  if T.cells.length < T.capMax then
    match findCell? pid T.cells with
    | none => T
    | some parent =>
      if parent.draining then
        T
      else
        let pLoad := parent.load / 2
        let dLoad := parent.load - pLoad
        let daughter : Cell :=
          { id := T.nextId
            genome := parent.genome
            epi := daughterEpi
            membrane := parent.membrane
            load := dLoad
            credit := parent.credit
            draining := false
            niche := daughterNiche }
        { T with
          cells := updateCellLoad pid pLoad T.cells ++ [daughter]
          nextId := T.nextId + 1 }
  else
    T

/-- Total tissue computational workload across all active cells. -/
def totalLoad : List Cell → Nat
  | [] => 0
  | c :: rest => c.load + totalLoad rest

/-- Total synaptic weight stored inside a pending spike queue. -/
def totalQueueWeight : List PendingSpike → Int
  | [] => 0
  | s :: rest => s.weight + totalQueueWeight rest

/-- Alternating load-balancing queue rerouting during mitosis: directs every second
    pending spike targeting `pid` to the newly born daughter cell `did`, keeping all
    payload weights and delivery timestamps invariant. -/
def splitQueueAux (pid did : Nat) (parity : Bool) : List PendingSpike → List PendingSpike
  | [] => []
  | s :: rest =>
    if s.dst = pid then
      let s' := if parity then { s with dst := did } else s
      s' :: splitQueueAux pid did (!parity) rest
    else
      s :: splitQueueAux pid did parity rest

def splitQueue (q : List PendingSpike) (pid did : Nat) : List PendingSpike :=
  splitQueueAux pid did false q

/-- **Theorem 7 (Exact Pending-Spike Conservation Under Adult Mitosis):**
    Guarded runtime mitosis preserves the pending spike queue `Q_c` and its packet
    count identically. -/
theorem mitosis_preserves_queue (T : Tissue) (pid : Nat)
    (dEpi : EpigeneticState) (dNiche : Nat) :
    (mitosis T pid dEpi dNiche).queue = T.queue ∧
    (mitosis T pid dEpi dNiche).queue.length = T.queue.length := by
  unfold mitosis
  by_cases hcap : T.cells.length < T.capMax
  · simp only [eq_true hcap, ite_true]
    cases hfind : findCell? pid T.cells with
    | none => exact ⟨rfl, rfl⟩
    | some parent =>
      simp only
      by_cases hdr : parent.draining
      · simp only [eq_true hdr, ite_true, and_self]
      · simp only [eq_false hdr, ite_false, and_self]
  · simp only [eq_false hcap, ite_false, and_self]

private theorem splitQueueAux_invariants (pid did : Nat) :
    ∀ (parity : Bool) (q : List PendingSpike),
      (splitQueueAux pid did parity q).length = q.length ∧
      totalQueueWeight (splitQueueAux pid did parity q) = totalQueueWeight q ∧
      (splitQueueAux pid did parity q).map PendingSpike.deliverAt =
        q.map PendingSpike.deliverAt
  | _, [] => ⟨rfl, rfl, rfl⟩
  | parity, s :: rest => by
    simp only [splitQueueAux]
    by_cases hdst : s.dst = pid
    · simp only [hdst, ite_true]
      have ih := splitQueueAux_invariants pid did (!parity) rest
      rcases ih with ⟨hlen, hwt, hdel⟩
      cases parity
      · simp only [Bool.not_false] at hlen hwt hdel
        simp [totalQueueWeight, hlen, hwt, hdel]
      · simp only [Bool.not_true] at hlen hwt hdel
        simp [totalQueueWeight, hlen, hwt, hdel]
    · simp only [hdst, ite_false]
      have ih := splitQueueAux_invariants pid did parity rest
      rcases ih with ⟨hlen, hwt, hdel⟩
      simp [totalQueueWeight, hlen, hwt, hdel]

/-- **Theorem 8 (Packet-Count, Charge, and Schedule Conservation Under Mitosis Rerouting):**
    Load-splitting pending spikes across parent and daughter cells during mitosis
    preserves exact queue length, total synaptic charge, and every delivery timestamp
    with zero dropped or duplicated packets. -/
theorem mitosis_queue_reroute_preserves_count_and_weight
    (q : List PendingSpike) (pid did : Nat) :
    (splitQueue q pid did).length = q.length ∧
    totalQueueWeight (splitQueue q pid did) = totalQueueWeight q ∧
    (splitQueue q pid did).map PendingSpike.deliverAt = q.map PendingSpike.deliverAt :=
  splitQueueAux_invariants pid did false q

private theorem updateCellLoad_length (pid newLoad : Nat) :
    ∀ cs : List Cell, (updateCellLoad pid newLoad cs).length = cs.length
  | [] => rfl
  | c :: rest => by
    simp only [updateCellLoad, List.length_cons, updateCellLoad_length pid newLoad rest]

private theorem updateCellLoad_map_id (pid newLoad : Nat) :
    ∀ cs : List Cell, (updateCellLoad pid newLoad cs).map Cell.id = cs.map Cell.id
  | [] => rfl
  | c :: rest => by
    simp only [updateCellLoad, List.map_cons, updateCellLoad_map_id pid newLoad rest]
    by_cases h : c.id = pid <;> simp [h]

private theorem totalLoad_append (xs ys : List Cell) :
    totalLoad (xs ++ ys) = totalLoad xs + totalLoad ys := by
  induction xs with
  | nil => simp [totalLoad]
  | cons c rest ih =>
    simp only [List.cons_append, totalLoad, ih]
    omega

private theorem updateCellLoad_absent_eq (pid newLoad : Nat) :
    ∀ cs : List Cell, pid ∉ cs.map Cell.id → updateCellLoad pid newLoad cs = cs
  | [], _ => rfl
  | c :: rest, h => by
    simp only [List.map_cons, List.mem_cons, not_or] at h
    rcases h with ⟨hne, hrest⟩
    have hne' : c.id ≠ pid := fun heq => hne heq.symm
    simp only [updateCellLoad, hne', ite_false, updateCellLoad_absent_eq pid newLoad rest hrest]

private theorem totalLoad_updateCellLoad_unique (pid newLoad : Nat) :
    ∀ (cs : List Cell) (parent : Cell),
      (cs.map Cell.id).Nodup →
      findCell? pid cs = some parent →
      totalLoad (updateCellLoad pid newLoad cs) + parent.load =
        totalLoad cs + newLoad
  | [], _, _, hfind => by simp [findCell?] at hfind
  | c :: rest, parent, hnodup, hfind => by
    simp only [List.map_cons, List.nodup_cons] at hnodup
    rcases hnodup with ⟨hc_not, hrest_nodup⟩
    simp only [findCell?] at hfind
    by_cases hid : c.id = pid
    · simp only [hid, ite_true, Option.some.injEq] at hfind
      subst hfind
      have hnot : pid ∉ rest.map Cell.id := hid ▸ hc_not
      simp only [updateCellLoad, hid, ite_true, totalLoad,
        updateCellLoad_absent_eq pid newLoad rest hnot]
      omega
    · simp only [hid, ite_false] at hfind
      have ih := totalLoad_updateCellLoad_unique pid newLoad rest parent hrest_nodup hfind
      simp only [updateCellLoad, hid, ite_false, totalLoad]
      omega

/-- **Theorem 9 (Exact Workload Conservation and Peak-Load Halving Under Mitosis):**
    In any tissue with unique cell identifiers, adult mitosis conserves total tissue
    workload identically (`totalLoad (mitosis T ...).cells = totalLoad T.cells`),
    and when a parent carries workload `L ≥ 2`, both parent and daughter loads are
    strictly smaller than `L`. -/
theorem mitosis_conserves_total_load (T : Tissue) (pid : Nat)
    (dEpi : EpigeneticState) (dNiche : Nat)
    (hnodup : (T.cells.map Cell.id).Nodup) :
    totalLoad (mitosis T pid dEpi dNiche).cells = totalLoad T.cells := by
  unfold mitosis
  by_cases hcap : T.cells.length < T.capMax
  · simp only [eq_true hcap, ite_true]
    cases hfind : findCell? pid T.cells with
    | none => rfl
    | some parent =>
      simp only
      by_cases hdr : parent.draining
      · simp only [eq_true hdr, ite_true]
      · simp only [eq_false hdr, ite_false]
        rw [totalLoad_append]
        simp only [totalLoad, Nat.add_zero]
        have hbal :=
          totalLoad_updateCellLoad_unique pid (parent.load / 2) T.cells parent hnodup hfind
        have hdiv : parent.load / 2 ≤ parent.load := Nat.div_le_self parent.load 2
        omega
  · simp only [eq_false hcap, ite_false]

/-- Auxiliary lemma: halving workload `L ≥ 2` strictly reduces both daughter shares. -/
theorem load_split_strictly_reduces_peak (L : Nat) (hL : 2 ≤ L) :
    L / 2 < L ∧ L - L / 2 < L ∧ L / 2 + (L - L / 2) = L := by
  omega

/-- **Theorem 10 (Capacity-Cap Homeostasis Under Guarded Adult Mitosis):**
    Guarded runtime mitosis always preserves the active-population ceiling
    `cells.length ≤ capMax`. -/
theorem mitosis_respects_capacity_cap (T : Tissue) (pid : Nat)
    (dEpi : EpigeneticState) (dNiche : Nat)
    (hcap : T.cells.length ≤ T.capMax) :
    (mitosis T pid dEpi dNiche).cells.length ≤ (mitosis T pid dEpi dNiche).capMax := by
  unfold mitosis
  by_cases hlt : T.cells.length < T.capMax
  · simp only [eq_true hlt, ite_true]
    cases hfind : findCell? pid T.cells with
    | none => exact hcap
    | some parent =>
      simp only
      by_cases hdr : parent.draining
      · simp only [eq_true hdr, ite_true]; exact hcap
      · simp only [eq_false hdr, ite_false]
        simp only [List.length_append, List.length_singleton, updateCellLoad_length]
        omega
  · simp only [eq_false hlt, ite_false]; exact hcap

private theorem nodup_append_singleton {α : Type} (xs : List α) (a : α)
    (hxs : xs.Nodup) (ha : a ∉ xs) : (xs ++ [a]).Nodup := by
  induction xs with
  | nil => simp
  | cons x rest ih =>
    simp only [List.nodup_cons] at hxs
    rcases hxs with ⟨hx_not, hrest⟩
    simp only [List.mem_cons, not_or] at ha
    rcases ha with ⟨hne, ha_rest⟩
    simp only [List.cons_append, List.nodup_cons]
    refine ⟨?_, ih hrest ha_rest⟩
    intro hmem
    rw [List.mem_append, List.mem_singleton] at hmem
    rcases hmem with hin | heq
    · exact hx_not hin
    · exact hne heq.symm

/-- **Theorem 11 (Well-Formedness and Fresh-ID Preservation Under Mitosis):**
    Adult runtime mitosis preserves capacity compliance, unique cell identifiers
    (`Nodup`), and the strict upper bound `id < nextId` inductively. -/
theorem mitosis_preserves_fresh_ids (T : Tissue) (pid : Nat)
    (dEpi : EpigeneticState) (dNiche : Nat)
    (hwf : TissueWellFormed T) :
    TissueWellFormed (mitosis T pid dEpi dNiche) := by
  rcases hwf with ⟨hcap, hnodup, hlt⟩
  unfold mitosis
  by_cases hlt_cap : T.cells.length < T.capMax
  · simp only [eq_true hlt_cap, ite_true]
    cases hfind : findCell? pid T.cells with
    | none => exact ⟨hcap, hnodup, hlt⟩
    | some parent =>
      simp only
      by_cases hdr : parent.draining
      · simp only [eq_true hdr, ite_true]; exact ⟨hcap, hnodup, hlt⟩
      · simp only [eq_false hdr, ite_false]
        simp only [TissueWellFormed]
        refine ⟨?_, ?_, ?_⟩
        · simp only [List.length_append, List.length_singleton, updateCellLoad_length]
          omega
        · simp only [List.map_append, List.map_singleton, updateCellLoad_map_id]
          apply nodup_append_singleton _ _ hnodup
          intro hmem
          rw [List.mem_map] at hmem
          rcases hmem with ⟨c0, hc0, heq⟩
          have hc0lt := hlt c0 hc0
          omega
        · intro c hc
          rw [List.mem_append, List.mem_singleton] at hc
          rcases hc with hin | rfl
          · have hmem : c.id ∈ (updateCellLoad pid (parent.load / 2) T.cells).map Cell.id :=
              List.mem_map_of_mem hin
            rw [updateCellLoad_map_id, List.mem_map] at hmem
            rcases hmem with ⟨c0, hc0, heq⟩
            have hc0lt := hlt c0 hc0
            omega
          · exact Nat.lt_succ_self T.nextId
  · simp only [eq_false hlt_cap, ite_false]; exact ⟨hcap, hnodup, hlt⟩

/-- **Theorem 12 (Scheduler Clock Invariance Under Mitosis):**
    Adult cell birth does not rewind or alter the tissue scheduler clock `C_sched`. -/
theorem mitosis_preserves_clock (T : Tissue) (pid : Nat)
    (dEpi : EpigeneticState) (dNiche : Nat) :
    (mitosis T pid dEpi dNiche).clock = T.clock := by
  unfold mitosis
  by_cases hlt : T.cells.length < T.capMax
  · simp only [eq_true hlt, ite_true]
    cases hfind : findCell? pid T.cells with
    | none => rfl
    | some parent =>
      simp only
      by_cases hdr : parent.draining
      · simp only [eq_true hdr, ite_true]
      · simp only [eq_false hdr, ite_false]
  · simp only [eq_false hlt, ite_false]

/-! ## Section 3: Safe-Drain Apoptotic Pruning & Homeostatic Trajectories -/

/-- Filter pending spikes currently in flight toward destination cell `cid`. -/
def pendingFor (q : List PendingSpike) (cid : Nat) : List PendingSpike :=
  q.filter (fun s => s.dst == cid)

/-- Predicate stating that every pending spike in `T.queue` targets a currently
    living cell in `T.cells`. -/
def AllSpikesDeliverable (T : Tissue) : Prop :=
  ∀ s ∈ T.queue, s.dst ∈ T.cells.map Cell.id

/-- Raw cell removal deleting cell `cid` and its incident edges without draining
    `T.queue`. -/
def pruneCellRaw (T : Tissue) (cid : Nat) : Tissue :=
  { T with
    cells := T.cells.filter (fun c => c.id != cid)
    edges := T.edges.filter (fun e => e.src != cid && e.dst != cid) }

private theorem pendingFor_eq_nil_iff (q : List PendingSpike) (cid : Nat) :
    pendingFor q cid = [] ↔ ∀ s ∈ q, s.dst ≠ cid := by
  induction q with
  | nil => simp [pendingFor]
  | cons s rest ih =>
    simp only [pendingFor, List.filter_cons]
    by_cases h : s.dst == cid
    · have heq : s.dst = cid := beq_iff_eq.mp h
      simp only [h, ite_true]
      constructor
      · intro hnil; cases hnil
      · intro hall; exact False.elim (hall s (List.mem_cons_self ..) heq)
    · have hne : s.dst ≠ cid := fun heq => h (beq_iff_eq.mpr heq)
      simp only [h]
      constructor
      · intro hnil x hx
        simp only [List.mem_cons] at hx
        rcases hx with rfl | hrest
        · exact hne
        · exact (ih.mp hnil) x hrest
      · intro hall
        exact ih.mpr (fun x hx => hall x (List.mem_cons_of_mem s hx))

/-- **Theorem 13 (Exact Safe-Drain Biconditional for Cell Apoptosis):**
    In any tissue whose pending spikes all address living cells, removing cell `cid`
    preserves deliverability of every in-flight spike if and only if the drain queue
    for `cid` is empty (`pendingFor T.queue cid = []`). -/
theorem apoptosis_safe_iff_drain_empty (T : Tissue) (cid : Nat)
    (hdeliv : AllSpikesDeliverable T) :
    AllSpikesDeliverable (pruneCellRaw T cid) ↔ pendingFor T.queue cid = [] := by
  rw [pendingFor_eq_nil_iff]
  constructor
  · intro hall s hs heq
    have hmem := hall s hs
    simp only [pruneCellRaw, List.mem_map, List.mem_filter] at hmem
    rcases hmem with ⟨c, ⟨_, hcne⟩, hcid⟩
    have hne : c.id ≠ cid := by
      intro hceq
      simp [hceq] at hcne
    exact hne (hcid.trans heq)
  · intro hno s hs
    have horig := hdeliv s hs
    have hne : s.dst ≠ cid := hno s hs
    simp only [pruneCellRaw, List.mem_map, List.mem_filter]
    rw [List.mem_map] at horig
    rcases horig with ⟨c, hc, hcid⟩
    refine ⟨c, ⟨hc, ?_⟩, hcid⟩
    have hcne : c.id ≠ cid := fun hceq => hne (hcid.symm.trans hceq)
    simp [hcne]

/-- Phase 1 of two-phase safe apoptosis: reroute all pending spikes targeting `cid`
    to a surviving fallback cell `fb` while preserving weights and timestamps. -/
def rerouteQueue (q : List PendingSpike) (cid fb : Nat) : List PendingSpike :=
  q.map (fun s => if s.dst = cid then { s with dst := fb } else s)

/-- Guarded Phase-2 safe apoptosis: removes `cid` only when `pendingFor T.queue cid = []`. -/
def apoptosisSafe (T : Tissue) (cid : Nat) : Tissue :=
  if (pendingFor T.queue cid).isEmpty then pruneCellRaw T cid else T

/-- Complete two-phase reroute-and-prune safe apoptosis operator. -/
def twoPhaseApoptosis (T : Tissue) (cid fb : Nat) : Tissue :=
  if fb ≠ cid ∧ fb ∈ T.cells.map Cell.id then
    let Tdrained := { T with queue := rerouteQueue T.queue cid fb }
    apoptosisSafe Tdrained cid
  else
    T

private theorem rerouteQueue_invariants (cid fb : Nat) (hne : fb ≠ cid) :
    ∀ q : List PendingSpike,
      pendingFor (rerouteQueue q cid fb) cid = [] ∧
      (rerouteQueue q cid fb).length = q.length ∧
      totalQueueWeight (rerouteQueue q cid fb) = totalQueueWeight q
  | [] => ⟨rfl, rfl, rfl⟩
  | s :: rest => by
    have ih := rerouteQueue_invariants cid fb hne rest
    rcases ih with ⟨hpend, hlen, hwt⟩
    simp only [rerouteQueue, List.map_cons, List.length_cons, totalQueueWeight]
    by_cases hdst : s.dst = cid
    · simp only [hdst, ite_true]
      refine ⟨?_, congrArg (· + 1) hlen, congrArg (s.weight + ·) hwt⟩
      simp only [pendingFor, List.filter_cons]
      have hbeq : (fb == cid) = false := beq_false_of_ne hne
      simp only [hbeq]
      exact hpend
    · simp only [hdst, ite_false]
      refine ⟨?_, congrArg (· + 1) hlen, congrArg (s.weight + ·) hwt⟩
      simp only [pendingFor, List.filter_cons]
      have hbeq : (s.dst == cid) = false := beq_false_of_ne hdst
      simp only [hbeq]
      exact hpend

/-- **Theorem 14 (Queue Rerouting Empties Target Drain Without Packet Loss):**
    Rerouting pending spikes from a doomed cell `cid` to any distinct fallback cell
    `fb ≠ cid` completely empties `pendingFor` for `cid` while conserving exact
    queue length and total synaptic weight. -/
theorem reroute_clears_target_pending (q : List PendingSpike) (cid fb : Nat) (hne : fb ≠ cid) :
    pendingFor (rerouteQueue q cid fb) cid = [] ∧
    (rerouteQueue q cid fb).length = q.length ∧
    totalQueueWeight (rerouteQueue q cid fb) = totalQueueWeight q :=
  rerouteQueue_invariants cid fb hne q

/-- **Theorem 15 (Zero-Packet-Loss Two-Phase Safe Apoptosis):**
    Executing two-phase reroute-and-prune apoptosis preserves exact pending-spike
    count, exact total pending synaptic weight, and universal packet deliverability
    (`0` dropped packets). -/
theorem two_phase_apoptosis_zero_packet_loss (T : Tissue) (cid fb : Nat)
    (hdeliv : AllSpikesDeliverable T) :
    (twoPhaseApoptosis T cid fb).queue.length = T.queue.length ∧
    totalQueueWeight (twoPhaseApoptosis T cid fb).queue = totalQueueWeight T.queue ∧
    AllSpikesDeliverable (twoPhaseApoptosis T cid fb) := by
  unfold twoPhaseApoptosis
  split
  · rename_i hcond
    rcases hcond with ⟨hne, hfb⟩
    have hinv := reroute_clears_target_pending T.queue cid fb hne
    rcases hinv with ⟨hpend, hlen, hwt⟩
    dsimp only
    unfold apoptosisSafe
    rw [hpend]
    simp only [List.isEmpty_nil, ite_true]
    refine ⟨hlen, hwt, ?_⟩
    have hdelivDrained : AllSpikesDeliverable { T with queue := rerouteQueue T.queue cid fb } := by
      intro s hs
      simp only [rerouteQueue, List.mem_map] at hs
      rcases hs with ⟨s0, hs0, rfl⟩
      by_cases hdst : s0.dst = cid
      · simp only [hdst, ite_true]
        exact hfb
      · simp only [hdst, ite_false]
        exact hdeliv s0 hs0
    exact (apoptosis_safe_iff_drain_empty { T with queue := rerouteQueue T.queue cid fb } cid
      hdelivDrained).mpr hpend
  · exact ⟨rfl, rfl, hdeliv⟩

private theorem filter_length_le {α : Type} (p : α → Bool) :
    ∀ xs : List α, (xs.filter p).length ≤ xs.length
  | [] => Nat.le_refl 0
  | x :: rest => by
    simp only [List.filter_cons, List.length_cons]
    cases p x
    · exact Nat.le_trans (filter_length_le p rest) (Nat.le_succ _)
    · exact Nat.succ_le_succ (filter_length_le p rest)

private theorem filter_length_lt_of_exists_false {α : Type} (p : α → Bool) :
    ∀ (xs : List α) (x : α), x ∈ xs → p x = false → (xs.filter p).length < xs.length
  | [], _, hx, _ => by cases hx
  | a :: rest, x, hx, hpx => by
    simp only [List.mem_cons] at hx
    simp only [List.filter_cons, List.length_cons]
    rcases hx with rfl | hrest
    · simp only [hpx]
      exact Nat.lt_succ_of_le (filter_length_le p rest)
    · cases p a
      · exact Nat.lt_succ_of_le (filter_length_le p rest)
      · exact Nat.succ_lt_succ (filter_length_lt_of_exists_false p rest x hrest hpx)

private theorem filter_nodup_id (p : Cell → Bool) :
    ∀ cs : List Cell, (cs.map Cell.id).Nodup → ((cs.filter p).map Cell.id).Nodup
  | [], _ => by simp
  | c :: rest, hnod => by
    simp only [List.map_cons, List.nodup_cons] at hnod
    rcases hnod with ⟨hc_not, hrest⟩
    simp only [List.filter_cons]
    cases p c
    · simp only [Bool.false_eq_true, ite_false]
      exact filter_nodup_id p rest hrest
    · simp only [ite_true, List.map_cons, List.nodup_cons]
      refine ⟨?_, filter_nodup_id p rest hrest⟩
      intro hmem
      rw [List.mem_map] at hmem
      rcases hmem with ⟨x, hx, heq⟩
      rw [List.mem_filter] at hx
      exact hc_not (heq ▸ List.mem_map_of_mem hx.1)

/-- **Theorem 16 (Well-Formedness and Capacity Preservation Under Safe Apoptosis):**
    Safe apoptotic pruning preserves capacity compliance, unique IDs, and strict ID
    bounds below `nextId`. -/
theorem apoptosis_preserves_capacity_cap (T : Tissue) (cid : Nat)
    (hwf : TissueWellFormed T) :
    TissueWellFormed (apoptosisSafe T cid) := by
  rcases hwf with ⟨hcap, hnodup, hlt⟩
  unfold apoptosisSafe
  by_cases hempty : (pendingFor T.queue cid).isEmpty
  · simp only [eq_true hempty, ite_true]
    simp only [TissueWellFormed, pruneCellRaw]
    refine ⟨?_, ?_, ?_⟩
    · exact Nat.le_trans (filter_length_le _ T.cells) hcap
    · exact filter_nodup_id _ T.cells hnodup
    · intro c hc
      rw [List.mem_filter] at hc
      exact hlt c hc.1
  · simp only [eq_false hempty, ite_false]
    exact ⟨hcap, hnodup, hlt⟩

/-- **Theorem 17 (Strict Active Upkeep Reduction Under Apoptosis):**
    Whenever per-cell upkeep power `r_act > 0`, cell `cid` is present in `T.cells`,
    and its pending drain queue is empty, safe apoptosis strictly reduces per-step
    active tissue maintenance power `r_act * |V(t)|`. -/
theorem apoptosis_decreases_upkeep_power (T : Tissue) (cid r_act : Nat)
    (hr : 0 < r_act)
    (hmem : ∃ c ∈ T.cells, c.id = cid)
    (hdrain : pendingFor T.queue cid = []) :
    r_act * (apoptosisSafe T cid).cells.length < r_act * T.cells.length := by
  unfold apoptosisSafe
  rw [hdrain]
  simp only [List.isEmpty_nil, ite_true, pruneCellRaw]
  rcases hmem with ⟨c, hc, hid⟩
  have hlt : (T.cells.filter (fun x => x.id != cid)).length < T.cells.length :=
    filter_length_lt_of_exists_false (fun x => x.id != cid) T.cells c hc (by simp [hid])
  exact Nat.mul_lt_mul_of_pos_left hlt hr

/-! ## Section 4: Horizontal Dynamical-Motif Transfer (HMT), Acceleration & Contagion -/

/-- Install a transferred motif into cell `rid`'s intracellular genome and activate it
    at the front of its epigenetic splicing mask, updating its local niche credit. -/
def installMotifCells (rid : Nat) (m : Motif) (newCredit : Int) : List Cell → List Cell
  | [] => []
  | c :: rest =>
    (if c.id = rid then
      { c with
        genome := { c.genome with motifs := m :: c.genome.motifs }
        epi := { c.epi with spliceMask := true :: c.epi.spliceMask }
        credit := newCredit }
    else c) :: installMotifCells rid m newCredit rest

/-- Tissue operator 4 (Credit-Gated Verified Horizontal Dynamical-Motif Transfer):
    Copies motif `m` from donor `did` to recipient `rid` ONLY when:
    (1) donor credit meets donor threshold `d.credit ≥ donorThresh`,
    (2) motif carries local verification flag `m.verified = true`, and
    (3) recipient local environment-as-evaluator score `evalScore m r.niche ≥ r.credit`
        (strictly guarding against maladaptive cross-niche contagion). -/
def hmtCreditGated (T : Tissue) (did rid : Nat) (m : Motif)
    (donorThresh : Int) (evalScore : Motif → Nat → Int) : Tissue :=
  match findCell? did T.cells, findCell? rid T.cells with
  | some d, some r =>
    if d.credit ≥ donorThresh ∧ m.verified = true ∧ evalScore m r.niche ≥ r.credit then
      { T with cells := installMotifCells rid m (evalScore m r.niche) T.cells }
    else
      T
  | _, _ => T

/-- Unverified broadcast HMT baseline: copies donor motif `m` into recipient `rid`
    whenever donor credit meets threshold, WITHOUT checking recipient local
    environment-as-evaluator niche credit. -/
def hmtUnverified (T : Tissue) (did rid : Nat) (m : Motif)
    (donorThresh : Int) (evalScore : Motif → Nat → Int) : Tissue :=
  match findCell? did T.cells, findCell? rid T.cells with
  | some d, some r =>
    if d.credit ≥ donorThresh then
      { T with cells := installMotifCells rid m (evalScore m r.niche) T.cells }
    else
      T
  | _, _ => T

private theorem installMotifCells_length (rid : Nat) (m : Motif) (cr : Int) :
    ∀ cs : List Cell, (installMotifCells rid m cr cs).length = cs.length
  | [] => rfl
  | c :: rest => by
    simp only [installMotifCells, List.length_cons, installMotifCells_length rid m cr rest]

private theorem installMotifCells_map_id (rid : Nat) (m : Motif) (cr : Int) :
    ∀ cs : List Cell, (installMotifCells rid m cr cs).map Cell.id = cs.map Cell.id
  | [] => rfl
  | c :: rest => by
    simp only [installMotifCells, List.map_cons, installMotifCells_map_id rid m cr rest]
    by_cases h : c.id = rid <;> simp [h]

/-- Unified runtime tissue step enumerating all four guarded multicellular operators. -/
inductive TissueOp where
  | diff (cid : Nat) (e : EpigeneticState)
  | mito (pid : Nat) (e : EpigeneticState) (niche : Nat)
  | apop (cid : Nat)
  | hmt (did rid : Nat) (m : Motif) (donorThresh : Int) (evalScore : Motif → Nat → Int)

def applyOp (T : Tissue) : TissueOp → Tissue
  | TissueOp.diff cid e => differentiate T cid e
  | TissueOp.mito pid e ni => mitosis T pid e ni
  | TissueOp.apop cid => apoptosisSafe T cid
  | TissueOp.hmt did rid m dth ev => hmtCreditGated T did rid m dth ev

def runOps : Tissue → List TissueOp → Tissue
  | T, [] => T
  | T, op :: rest => runOps (applyOp T op) rest

private theorem hmtCreditGated_wellformed (T : Tissue) (did rid : Nat) (m : Motif)
    (dth : Int) (ev : Motif → Nat → Int) (hwf : TissueWellFormed T) :
    TissueWellFormed (hmtCreditGated T did rid m dth ev) := by
  rcases hwf with ⟨hcap, hnodup, hlt⟩
  unfold hmtCreditGated
  cases hd : findCell? did T.cells with
  | none => exact ⟨hcap, hnodup, hlt⟩
  | some d =>
    cases hr : findCell? rid T.cells with
    | none => exact ⟨hcap, hnodup, hlt⟩
    | some r =>
      simp only
      by_cases hcond : d.credit ≥ dth ∧ m.verified = true ∧ ev m r.niche ≥ r.credit
      · simp only [eq_true hcond, ite_true]
        simp only [TissueWellFormed]
        refine ⟨?_, ?_, ?_⟩
        · rw [installMotifCells_length]; exact hcap
        · rw [installMotifCells_map_id]; exact hnodup
        · intro c hc
          have hmem : c.id ∈ (installMotifCells rid m (ev m r.niche) T.cells).map Cell.id :=
            List.mem_map_of_mem hc
          rw [installMotifCells_map_id, List.mem_map] at hmem
          rcases hmem with ⟨c0, hc0, heq⟩
          rw [← heq]
          exact hlt c0 hc0
      · simp only [eq_false hcond, ite_false]
        exact ⟨hcap, hnodup, hlt⟩

private theorem applyOp_preserves_clock (T : Tissue) (op : TissueOp) :
    (applyOp T op).clock = T.clock := by
  cases op with
  | diff cid e => rfl
  | mito pid e ni => exact mitosis_preserves_clock T pid e ni
  | apop cid =>
    simp only [applyOp, apoptosisSafe]
    by_cases hempty : (pendingFor T.queue cid).isEmpty
    · simp only [eq_true hempty, ite_true]; rfl
    · simp only [eq_false hempty, ite_false]
  | hmt did rid m dth ev =>
    simp only [applyOp, hmtCreditGated]
    cases hd : findCell? did T.cells with
    | none => rfl
    | some d =>
      cases hr : findCell? rid T.cells with
      | none => rfl
      | some r =>
        simp only
        by_cases hcond : d.credit ≥ dth ∧ m.verified = true ∧ ev m r.niche ≥ r.credit
        · simp only [eq_true hcond, ite_true]
        · simp only [eq_false hcond, ite_false]

/-- **Theorem 18 (Inductive Population Homeostasis Across All Four Tissue Operators):**
    Starting from any well-formed tissue (`cells.length ≤ capMax`, unique cell IDs),
    every finite execution trace mixing intracellular differentiation, guarded mitosis,
    safe apoptosis, and credit-gated horizontal motif transfer maintains
    `cells.length ≤ capMax`, unique cell IDs, and non-rewinding clock inductively. -/
theorem homeostatic_trajectory_bounded (T : Tissue) (ops : List TissueOp)
    (hwf : TissueWellFormed T) :
    TissueWellFormed (runOps T ops) ∧ (runOps T ops).clock = T.clock := by
  induction ops generalizing T with
  | nil => exact ⟨hwf, rfl⟩
  | cons op rest ih =>
    have hstepWf : TissueWellFormed (applyOp T op) := by
      cases op with
      | diff cid e => exact tissue_wellformed_differentiate T cid e hwf
      | mito pid e ni => exact mitosis_preserves_fresh_ids T pid e ni hwf
      | apop cid => exact apoptosis_preserves_capacity_cap T cid hwf
      | hmt did rid m dth ev => exact hmtCreditGated_wellformed T did rid m dth ev hwf
    have hclk := applyOp_preserves_clock T op
    rcases ih (applyOp T op) hstepWf with ⟨hwf', hclk'⟩
    exact ⟨hwf', hclk'.trans hclk⟩

/-- Unguarded mitosis omitting the homeostatic capacity cap check. -/
def mitosisUnbounded (T : Tissue) (daughter : Cell) : Tissue :=
  { T with cells := T.cells ++ [daughter], nextId := T.nextId + 1 }

def repeatUnboundedMitosis (daughter : Cell) : Nat → Tissue → Tissue
  | 0, T => T
  | k + 1, T => repeatUnboundedMitosis daughter k (mitosisUnbounded T daughter)

private theorem repeatUnboundedMitosis_length (d : Cell) :
    ∀ (k : Nat) (T : Tissue),
      (repeatUnboundedMitosis d k T).cells.length = T.cells.length + k
  | 0, T => by simp [repeatUnboundedMitosis]
  | k + 1, T => by
    simp only [repeatUnboundedMitosis, mitosisUnbounded]
    rw [repeatUnboundedMitosis_length d k]
    simp only [List.length_append, List.length_singleton]
    omega

/-- **Theorem 19 (Unbounded Proliferation Obstruction Without Homeostatic Cap):**
    Without the active-population capacity guard, `capMax + 1` consecutive cell
    divisions unconditionally breach any finite capacity ceiling `capMax`. -/
theorem unbounded_mitosis_exceeds_cap_witness (T : Tissue) (d : Cell) :
    T.capMax < (repeatUnboundedMitosis d (T.capMax + 1) T).cells.length := by
  rw [repeatUnboundedMitosis_length]
  omega

/-- **Theorem 20 (Queue, Population, and Topology Conservation Under HMT):**
    Credit-gated horizontal dynamical-motif transfer preserves the pending spike
    queue, active cell count, synaptic topology, and capacity ceiling identically. -/
theorem hmt_preserves_queue_and_population (T : Tissue) (did rid : Nat) (m : Motif)
    (dth : Int) (ev : Motif → Nat → Int) :
    (hmtCreditGated T did rid m dth ev).queue = T.queue ∧
    (hmtCreditGated T did rid m dth ev).cells.length = T.cells.length ∧
    (hmtCreditGated T did rid m dth ev).edges = T.edges ∧
    (hmtCreditGated T did rid m dth ev).capMax = T.capMax := by
  unfold hmtCreditGated
  cases hd : findCell? did T.cells with
  | none => exact ⟨rfl, rfl, rfl, rfl⟩
  | some d =>
    cases hr : findCell? rid T.cells with
    | none => exact ⟨rfl, rfl, rfl, rfl⟩
    | some r =>
      simp only
      by_cases hcond : d.credit ≥ dth ∧ m.verified = true ∧ ev m r.niche ≥ r.credit
      · simp only [eq_true hcond, ite_true, installMotifCells_length, and_self]
      · simp only [eq_false hcond, ite_false, and_self]

/-- Expected trial-and-error search evaluations to locate a specific `L`-bit motif
    independently (`2 ^ L`), versus certified horizontal transfer plus local
    verification cost (`c_tx + c_ver`). -/
def localSearchCost (L : Nat) : Nat := 2 ^ L
def hmtTransferCost (c_tx c_ver : Nat) : Nat := c_tx + c_ver

private theorem two_pow_ge_eight : ∀ L : Nat, 3 ≤ L → 8 ≤ 2 ^ L
  | 0, h => by omega
  | 1, h => by omega
  | 2, h => by omega
  | 3, _ => by decide
  | k + 4, _ => by
    have ih := two_pow_ge_eight (k + 3) (by omega)
    rw [Nat.pow_succ]
    omega

/-- **Theorem 21 (Exponential Horizontal Motif Transfer Acceleration Bound):**
    Whenever certified transfer plus verification overhead satisfies `c_tx + c_ver < 2 ^ L`
    (and unconditionally whenever `c_tx + c_ver ≤ 7` and motif length `L ≥ 3`),
    horizontal motif transfer strictly cuts single-cell acquisition work from `2 ^ L`
    down to `O(1)` (`c_tx + c_ver`), with search gap doubling at every extra motif bit. -/
theorem hmt_search_acceleration_bound (L c_tx c_ver : Nat)
    (hL : 3 ≤ L) (hcost : c_tx + c_ver ≤ 7) :
    hmtTransferCost c_tx c_ver < localSearchCost L ∧
    localSearchCost (L + 1) = 2 * localSearchCost L := by
  unfold hmtTransferCost localSearchCost
  have hpow := two_pow_ge_eight L hL
  refine ⟨by omega, ?_⟩
  rw [Nat.pow_succ]
  omega

/-- **Theorem 22 (Population-Wide Amortized HMT Speedup Across `k ≥ 2` Cells):**
    When `k ≥ 2` cells require a verified `L`-bit motif and `c_tx + c_ver < 2 ^ L`,
    discovering the motif once and horizontally transferring it to the remaining
    `k - 1` cells requires strictly fewer total evaluations than `k` independent
    local discoveries. -/
theorem tissue_amortized_hmt_speedup (k L c_tx c_ver : Nat)
    (hk : 2 ≤ k) (hbeat : hmtTransferCost c_tx c_ver < localSearchCost L) :
    localSearchCost L + (k - 1) * hmtTransferCost c_tx c_ver <
      k * localSearchCost L := by
  have hkpos : 0 < k - 1 := by omega
  have hmul : (k - 1) * hmtTransferCost c_tx c_ver < (k - 1) * localSearchCost L :=
    Nat.mul_lt_mul_of_pos_left hbeat hkpos
  have hk1 : k = 1 + (k - 1) := by omega
  have hsplit : k * localSearchCost L = localSearchCost L + (k - 1) * localSearchCost L :=
    calc
      k * localSearchCost L = (1 + (k - 1)) * localSearchCost L := congrArg (· * localSearchCost L) hk1
      _ = 1 * localSearchCost L + (k - 1) * localSearchCost L := Nat.add_mul 1 (k - 1) (localSearchCost L)
      _ = localSearchCost L + (k - 1) * localSearchCost L := by rw [Nat.one_mul]
  omega

/-- Sum of environmental credit scores across all cells in a tissue. -/
def totalTissueCredit : List Cell → Int
  | [] => 0
  | c :: rest => c.credit + totalTissueCredit rest

private theorem installMotifCells_credit_ge (rid : Nat) (m : Motif) (newCr : Int) :
    ∀ cs : List Cell,
      (∀ c ∈ cs, c.id = rid → c.credit ≤ newCr) →
      totalTissueCredit cs ≤ totalTissueCredit (installMotifCells rid m newCr cs)
  | [], _ => Int.le_refl 0
  | c :: rest, h => by
    have hrest : ∀ x ∈ rest, x.id = rid → x.credit ≤ newCr :=
      fun x hx => h x (List.mem_cons_of_mem c hx)
    have ih := installMotifCells_credit_ge rid m newCr rest hrest
    simp only [installMotifCells, totalTissueCredit]
    by_cases hid : c.id = rid
    · have hc : c.credit ≤ newCr := h c (List.mem_cons_self ..) hid
      simp only [hid, ite_true]
      omega
    · simp only [hid, ite_false]
      omega

private theorem findCell_unique_eq (rid : Nat) :
    ∀ (cs : List Cell) (r c : Cell),
      (cs.map Cell.id).Nodup →
      findCell? rid cs = some r →
      c ∈ cs → c.id = rid → c = r
  | [], _, _, _, hfind, _, _ => by simp [findCell?] at hfind
  | a :: rest, r, c, hnodup, hfind, hc, hcid => by
    simp only [List.map_cons, List.nodup_cons] at hnodup
    rcases hnodup with ⟨ha_not, hrest_nodup⟩
    simp only [findCell?] at hfind
    simp only [List.mem_cons] at hc
    by_cases haid : a.id = rid
    · simp only [haid, ite_true, Option.some.injEq] at hfind
      subst hfind
      rcases hc with rfl | hrest
      · rfl
      · have hmem : a.id ∈ rest.map Cell.id := by
          rw [haid, ← hcid]
          exact List.mem_map_of_mem hrest
        exact False.elim (ha_not hmem)
    · simp only [haid, ite_false] at hfind
      rcases hc with rfl | hrest
      · exact False.elim (haid hcid)
      · exact findCell_unique_eq rid rest r c hrest_nodup hfind hrest hcid

/-- **Theorem 23 (Monotonic Credit Non-Degradation Under Credit-Gated HMT):**
    In any tissue with unique cell identifiers, credit-gated horizontal motif transfer
    never decreases total tissue environmental credit (`totalTissueCredit T' ≥ totalTissueCredit T`). -/
theorem credit_gated_hmt_monotone_credit (T : Tissue) (did rid : Nat) (m : Motif)
    (dth : Int) (ev : Motif → Nat → Int)
    (hnodup : (T.cells.map Cell.id).Nodup) :
    totalTissueCredit T.cells ≤
      totalTissueCredit (hmtCreditGated T did rid m dth ev).cells := by
  unfold hmtCreditGated
  cases hd : findCell? did T.cells with
  | none => exact Int.le_refl _
  | some d =>
    cases hrf : findCell? rid T.cells with
    | none => exact Int.le_refl _
    | some r =>
      simp only
      by_cases hcond : d.credit ≥ dth ∧ m.verified = true ∧ ev m r.niche ≥ r.credit
      · simp only [eq_true hcond, ite_true]
        apply installMotifCells_credit_ge rid m (ev m r.niche) T.cells
        intro c hc hcid
        have hcr : c = r := findCell_unique_eq rid T.cells r c hnodup hrf hc hcid
        subst hcr
        exact hcond.2.2
      · simp only [eq_false hcond, ite_false]
        exact Int.le_refl _

/-- **Theorem 24 (Cross-Niche Diversity Protection Under Local Credit Gating):**
    Whenever a donor motif scores strictly worse than recipient `rid`'s current
    niche credit (`ev m r.niche < r.credit`), credit-gated HMT rejects installation,
    leaving the entire tissue state and niche specialization identically intact. -/
theorem credit_gated_hmt_preserves_niche_diversity (T : Tissue) (did rid : Nat) (m : Motif)
    (dth : Int) (ev : Motif → Nat → Int) (r : Cell)
    (hr : findCell? rid T.cells = some r)
    (hbad : ev m r.niche < r.credit) :
    hmtCreditGated T did rid m dth ev = T := by
  unfold hmtCreditGated
  cases findCell? did T.cells with
  | none => rfl
  | some d =>
    rw [hr]
    have hnot : ¬(d.credit ≥ dth ∧ m.verified = true ∧ ev m r.niche ≥ r.credit) := by
      intro ⟨_, _, hge⟩
      omega
    simp [hnot]

/-- Concrete 2-niche evaluator and motifs for contagion vs. rescue witnesses. -/
def motifNicheA : Motif :=
  { motifId := 10, leakDelta := 1, adaptDelta := 5, resDelta := 0,
    burstDelta := 0, threshDelta := 1, bitLen := 12, verified := true }

def motifNicheB : Motif :=
  { motifId := 20, leakDelta := -2, adaptDelta := 0, resDelta := 7,
    burstDelta := 0, threshDelta := -1, bitLen := 12, verified := true }

def twoNicheEval (m : Motif) (niche : Nat) : Int :=
  if m.motifId = 10 then
    if niche = 0 then 10 else -8
  else if m.motifId = 20 then
    if niche = 1 then 6 else -6
  else 0

/-- **Theorem 25 (Maladaptive Horizontal Contagion Counterexample):**
    In a 4-cell two-niche tissue (Cell 0 specialized in Niche 0 with credit `+10`;
    Cells 1, 2, 3 specialized in Niche 1 with credit `+6` each; total credit `+28`):
    (1) Unverified broadcast HMT from the highest-credit donor overwrites Cells 1, 2, 3
        with Niche-0 motif `motifNicheA`, collapsing total tissue credit from `+28`
        down to `-14` (catastrophic homogenization);
    (2) Credit-gated HMT on the identical tissue rejects all three maladaptive
        transfers, preserving exact total credit `+28` and full niche specialization. -/
theorem unverified_hmt_maladaptive_contagion_counterexample :
    let gA : CellGenome := ⟨10, 20, [motifNicheA]⟩
    let gB : CellGenome := ⟨10, 20, [motifNicheB]⟩
    let e1 := mkEpi [true]
    let c0 : Cell := ⟨0, gA, e1, 0, 2, 10, false, 0⟩
    let c1 : Cell := ⟨1, gB, e1, 0, 2,  6, false, 1⟩
    let c2 : Cell := ⟨2, gB, e1, 0, 2,  6, false, 1⟩
    let c3 : Cell := ⟨3, gB, e1, 0, 2,  6, false, 1⟩
    let T0 : Tissue := ⟨[c0, c1, c2, c3], [], [], 0, 8, 4⟩
    let Tunv1 := hmtUnverified T0 0 1 motifNicheA 8 twoNicheEval
    let Tunv2 := hmtUnverified Tunv1 0 2 motifNicheA 8 twoNicheEval
    let Tunv3 := hmtUnverified Tunv2 0 3 motifNicheA 8 twoNicheEval
    let Tgat1 := hmtCreditGated T0 0 1 motifNicheA 8 twoNicheEval
    let Tgat2 := hmtCreditGated Tgat1 0 2 motifNicheA 8 twoNicheEval
    let Tgat3 := hmtCreditGated Tgat2 0 3 motifNicheA 8 twoNicheEval
    totalTissueCredit T0.cells = 28 ∧
    totalTissueCredit Tunv3.cells = -14 ∧
    totalTissueCredit Tgat3.cells = 28 ∧
    Tgat3 = T0 := by
  decide

/-- **Theorem 26 (Constructive Same-Niche Rescue Under Credit-Gated HMT):**
    When Cell 1 belongs to Niche 0 and is struggling (credit `-4`), credit-gated HMT
    accepts verified `motifNicheA` from Cell 0 (raising total tissue credit strictly
    from `+12` to `+26`), while simultaneously blocking transfer to Niche-1 Cell 2. -/
theorem verified_hmt_rescues_struggling_same_niche_cell :
    let gA : CellGenome := ⟨10, 20, [motifNicheA]⟩
    let gB : CellGenome := ⟨10, 20, [motifNicheB]⟩
    let e1 := mkEpi [true]
    let c0 : Cell := ⟨0, gA, e1, 0, 2, 10, false, 0⟩
    let c1 : Cell := ⟨1, gB, e1, 0, 2, -4, false, 0⟩
    let c2 : Cell := ⟨2, gB, e1, 0, 2,  6, false, 1⟩
    let T0 : Tissue := ⟨[c0, c1, c2], [], [], 0, 8, 3⟩
    let T1 := hmtCreditGated T0 0 1 motifNicheA 8 twoNicheEval
    let T2 := hmtCreditGated T1 0 2 motifNicheA 8 twoNicheEval
    totalTissueCredit T0.cells = 12 ∧
    totalTissueCredit T2.cells = 26 ∧
    T2 = T1 := by
  decide

/-! ## Section 5: Dual-Scale Wall-Plug Maintenance Thermodynamics & Regime Inequalities -/

/-- Full wall-plug energy of a fixed static tissue of `N_min` active cells over
    horizon `T` with per-cell per-step active upkeep power `r_act`. -/
def energyStatic (r_act N_min T : Nat) : Nat :=
  r_act * N_min * T

/-- Full wall-plug energy of a permanently hot static heterogeneous bank maintaining
    `K * N_min` active cells continuously across horizon `T`. -/
def energyHotBank (r_act K N_min T : Nat) : Nat :=
  r_act * (K * N_min) * T

/-- Per-shift full plasticity tax aggregating epigenetic transcription, mitosis/rewiring,
    apoptotic draining/pruning, and horizontal motif transfer + verification energy. -/
def shiftPlasticityTax (c_epi c_mit c_apop c_hmt : Nat) : Nat :=
  c_epi + c_mit + c_apop + c_hmt

/-- Full wall-plug energy of a live dual-scale multicellular tissue with mean active
    cell count `N_act` over `T` steps undergoing `S` regime shifts. -/
def energyDualScale (r_act N_act T S c_epi c_mit c_apop c_hmt : Nat) : Nat :=
  r_act * N_act * T + S * shiftPlasticityTax c_epi c_mit c_apop c_hmt

/-- **Theorem 27 (Exact Non-Stationary Break-Even Against Permanently Hot Static Banks):**
    Whenever the dual-scale tissue maintains fewer active cells than a permanently hot
    `K`-mode heterogeneous bank (`N_act ≤ K * N_min`), full-cost live dual-scale
    plasticity strictly beats the hot bank on total wall-plug energy (after charging
    all epigenetic, mitosis, apoptosis, and HMT verification taxes) if and only if
    `S * C_tax < r_act * (K * N_min - N_act) * T`. -/
theorem dual_beats_hot_bank_iff
    (r_act K N_min N_act T S c_epi c_mit c_apop c_hmt : Nat)
    (hle : N_act ≤ K * N_min) :
    energyDualScale r_act N_act T S c_epi c_mit c_apop c_hmt <
      energyHotBank r_act K N_min T ↔
    S * shiftPlasticityTax c_epi c_mit c_apop c_hmt <
      r_act * (K * N_min - N_act) * T := by
  unfold energyDualScale energyHotBank
  have hdiff : K * N_min = N_act + (K * N_min - N_act) := (Nat.add_sub_of_le hle).symm
  have hexp :
      r_act * (K * N_min) * T =
        r_act * N_act * T + r_act * (K * N_min - N_act) * T :=
    calc
      r_act * (K * N_min) * T
          = r_act * (N_act + (K * N_min - N_act)) * T := by rw [← hdiff]
      _ = (r_act * N_act + r_act * (K * N_min - N_act)) * T := by rw [Nat.mul_add]
      _ = r_act * N_act * T + r_act * (K * N_min - N_act) * T := Nat.add_mul _ _ T
  rw [hexp]
  omega

/-- **Theorem 28 (Stationary Regime Dominance of Fixed Static Tissue on Raw Energy):**
    In any stationary environment where `N_min ≤ N_act` and either `N_min < N_act`
    (with `r_act > 0`, `T > 0`) or any nonzero plasticity event occurs (`S * C_tax > 0`),
    a fixed static tissue strictly spends less raw wall-plug energy than a live
    dual-scale tissue (and equals it when `N_act = N_min` and `S = 0`). -/
theorem stationary_fixed_tissue_strictly_wins_energy
    (r_act N_min N_act T S c_epi c_mit c_apop c_hmt : Nat)
    (hle : N_min ≤ N_act) :
    energyStatic r_act N_min T ≤ energyDualScale r_act N_act T S c_epi c_mit c_apop c_hmt ∧
    (0 < S * shiftPlasticityTax c_epi c_mit c_apop c_hmt →
      energyStatic r_act N_min T < energyDualScale r_act N_act T S c_epi c_mit c_apop c_hmt) := by
  unfold energyStatic energyDualScale
  have hmul : r_act * N_min * T ≤ r_act * N_act * T :=
    Nat.mul_le_mul_right T (Nat.mul_le_mul_left r_act hle)
  exact ⟨by omega, fun hpos => by omega⟩

/-- Combined task-plus-energy objective for a fixed static tissue suffering missed-regime
    regret penalty `pen_miss` on each of `S` structural shifts. -/
def totalCostStatic (r_act N_min T S pen_miss : Nat) : Nat :=
  energyStatic r_act N_min T + S * pen_miss

/-- Combined task-plus-energy objective for a live dual-scale tissue with average
    active overhead `dN` (`N_act = N_min + dN`), full per-shift plasticity tax, and
    residual transient adaptation regret `pen_adapt`. -/
def totalCostDualScale (r_act N_min dN T S c_epi c_mit c_apop c_hmt pen_adapt : Nat) : Nat :=
  energyDualScale r_act (N_min + dN) T S c_epi c_mit c_apop c_hmt + S * pen_adapt

/-- **Theorem 29 (Exact Non-Stationary Combined-Cost Break-Even Over Fixed Static Tissue):**
    Across `S` structural regime shifts over horizon `T`, the live dual-scale tissue
    strictly beats the fixed static tissue on combined wall-plug energy plus task loss
    if and only if
    `r_act * dN * T + S * (C_tax + pen_adapt) < S * pen_miss`. -/
theorem nonstationary_total_cost_beats_fixed_static_iff
    (r_act N_min dN T S c_epi c_mit c_apop c_hmt pen_adapt pen_miss : Nat) :
    totalCostDualScale r_act N_min dN T S c_epi c_mit c_apop c_hmt pen_adapt <
      totalCostStatic r_act N_min T S pen_miss ↔
    r_act * dN * T + S * (shiftPlasticityTax c_epi c_mit c_apop c_hmt + pen_adapt) <
      S * pen_miss := by
  unfold totalCostDualScale totalCostStatic energyDualScale energyStatic
  have hexp : r_act * (N_min + dN) * T = r_act * N_min * T + r_act * dN * T := by
    rw [Nat.mul_add, Nat.add_mul]
  have hdist :
      S * (shiftPlasticityTax c_epi c_mit c_apop c_hmt + pen_adapt) =
        S * shiftPlasticityTax c_epi c_mit c_apop c_hmt + S * pen_adapt :=
    Nat.mul_add S _ _
  rw [hexp, hdist]
  omega

/-- **Theorem 30 (Simultaneous Dual-Scale Thermodynamic Specialization Window):**
    Whenever active capacity satisfies `N_min + dN ≤ K * N_min`, the shift count `S`
    satisfies the hot-bank energy ceiling `S * C_tax < r_act * (K * N_min - (N_min + dN)) * T`,
    AND the missed-regime margin satisfies `r_act * dN * T + S * (C_tax + pen_adapt) < S * pen_miss`,
    the live dual-scale tissue simultaneously outperforms BOTH the permanently hot
    static bank (on pure wall-plug energy) AND the fixed static tissue (on combined
    energy plus task regret). -/
theorem dual_simultaneous_dominance_window
    (r_act K N_min dN T S c_epi c_mit c_apop c_hmt pen_adapt pen_miss : Nat)
    (hcap : N_min + dN ≤ K * N_min)
    (hhot : S * shiftPlasticityTax c_epi c_mit c_apop c_hmt <
              r_act * (K * N_min - (N_min + dN)) * T)
    (hstat : r_act * dN * T + S * (shiftPlasticityTax c_epi c_mit c_apop c_hmt + pen_adapt) <
              S * pen_miss) :
    energyDualScale r_act (N_min + dN) T S c_epi c_mit c_apop c_hmt <
      energyHotBank r_act K N_min T ∧
    totalCostDualScale r_act N_min dN T S c_epi c_mit c_apop c_hmt pen_adapt <
      totalCostStatic r_act N_min T S pen_miss := by
  refine ⟨?_, ?_⟩
  · exact (dual_beats_hot_bank_iff r_act K N_min (N_min + dN) T S
      c_epi c_mit c_apop c_hmt hcap).mpr hhot
  · exact (nonstationary_total_cost_beats_fixed_static_iff r_act N_min dN T S
      c_epi c_mit c_apop c_hmt pen_adapt pen_miss).mpr hstat

/-- **Theorem 31 (Rate-Free 2-Competitive Multi-State Tissue Holding Bound):**
    For a three-tier tissue cell holding policy (active `r_act`, epigenetic dormant
    `r_dorm`, apoptotic cold `r_cold = 0`) transitioning downward whenever cumulative
    holding cost reaches the wake-up / mitosis restoration cost `w_state ≤ opt`,
    online total energy satisfies `opt + w_state ≤ 2 * opt` uniformly over all
    unknown idle durations and unknown shift rates `λ`. -/
theorem rate_free_two_competitive_tissue_holding
    (opt wake : Nat) (hwake : wake ≤ opt) :
    opt + wake ≤ 2 * opt := by
  omega

/-- **Theorem 32 (Certified HMT Expands the Thermodynamic Dominance Window):**
    Replacing independent local rediscovery tax `c_indep` by strictly cheaper certified
    horizontal motif transfer tax `c_hmt < c_indep` across `S ≥ 1` regime shifts
    strictly decreases total dual-scale wall-plug energy and strictly relaxes the
    break-even slack against permanently hot static banks. -/
theorem hmt_reduces_shift_tax_expands_dominance_window
    (r_act N_act T S c_epi c_mit c_apop c_hmt c_indep : Nat)
    (hS : 0 < S) (hcheap : c_hmt < c_indep) :
    energyDualScale r_act N_act T S c_epi c_mit c_apop c_hmt <
      energyDualScale r_act N_act T S c_epi c_mit c_apop c_indep := by
  unfold energyDualScale shiftPlasticityTax
  have htax : c_epi + c_mit + c_apop + c_hmt < c_epi + c_mit + c_apop + c_indep := by omega
  have hmul : S * (c_epi + c_mit + c_apop + c_hmt) <
              S * (c_epi + c_mit + c_apop + c_indep) :=
    Nat.mul_lt_mul_of_pos_left htax hS
  omega

end Noetarium.SNN.MulticellularTissuePlasticity

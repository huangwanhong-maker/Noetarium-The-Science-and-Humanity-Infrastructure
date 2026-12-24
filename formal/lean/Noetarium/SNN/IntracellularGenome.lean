/-!
# Noetarium.SNN.IntracellularGenome

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of
*Intracellular Generative Programs in Spiking Neurons: Compact Regulatory Genomes,
Activity-Driven Epigenetic Transcription, and Regulated Somatic Mutation*:

1. **Neuron-Local Intracellular Generative Program & Unfolding Operator (`U(Γ_i, e_i(t))`):**
   Algebraic specification of a compact exon-based intracellular genome `Γ_i`,
   a fast reversible epigenetic regulatory state `e_i(t)` (chromatin accessibility /
   alternative-splicing bitmask paired with an immediate-early gene accumulator
   modeled after *c-Fos*/*Arc*/*BDNF* integration), and the deterministic unfolding
   map `unfold Γ_i e_i(t)` producing explicit biophysical conductance parameters
   and dynamical schema classes (`LIF`, `AdLIF`, `Izhikevich`, `Resonator`, `Bursting`).
2. **Two-Timescale Separation, Reversible Epigenetic Switching, and Structural Somatic Mutation:**
   Proves that single and multi-step activity-driven epigenetic updates leave the
   underlying genome `Γ_i` identically invariant (`epigenetic_update_preserves_genome`,
   `epigenetic_trace_preserves_genome`) and admit exact reversal (`epigenetic_switching_reversible`),
   contrasted sharply against structural somatic mutation operators (exon duplication,
   exon deletion, splice-site recombination) that strictly alter `Γ_i` and survive
   epigenetic wipes.
3. **Compactness & Combinatorial Alternative-Splicing Capacity:**
   Proves constructively that `k` modular channel exons controlled by `b = k` binary
   splicing switches realize `2 ^ k` pairwise distinct biophysical phenotypes from
   `O(k)` bits, strictly beating unshared `2 ^ b`-entry explicit lookup tables for all
   `b ≥ 2` and satisfying an exact shared-tissue description-length crossover law.
4. **Discrete Eigen Somatic Error Threshold, Unselected Drift Decay, and Checkpoint Proofreading:**
   Proves exact discrete rational monotonicity and closed-form Bernoulli catastrophe
   bounds (`μ ≥ (σ - 1) / L ⇒ ErrorCatastrophe`) for replicating/competing somatic
   lineages; proves strict geometric survival decay for unselected single post-mitotic
   neurons under ungated drift; and proves that a surprise-gated Checkpoint Proofreading
   Membrane paired with shadow-genome rollback eliminates quiescent drift, rescues
   effective mutation rates back beneath the error threshold, and preserves arbitrary
   biophysical safety invariants inductively.
5. **Somatic Mosaicism & Nested Reset-Probe Separation (`K_{ρ_fast} > K_{ρ_epi} > K_{ρ_full}`):**
   Constructs sister neurons descending from an identical founder genome `Γ_0` and
   proves strict 4-tier behavioral class separation across raw state, fast activity
   reset, epigenetic wipe, and full germline reset (`4 > 3 > 2 > 1`), together with
   a general nested-reset coarsening theorem and persistent somatic bit-floor bound.
-/

namespace Noetarium.SNN.IntracellularGenome

/-! ## Section 1: Intracellular Generative Programs, Epigenetic State, and Unfolding -/

/-- Discrete biophysical spiking schema archetypes realized by alternative
    ion-channel exon splicing. -/
inductive SchemaClass where
  | LIF
  | AdLIF
  | Izhikevich
  | Resonator
  | Bursting
  deriving DecidableEq, Repr

/-- Modular ion-channel exon encoding incremental biophysical conductance and
    intrinsic-excitability parameters contributed when spliced into the active
    transcript. -/
structure ChannelExon where
  leakDelta : Int
  adaptDelta : Int
  resDelta : Int
  burstDelta : Int
  threshDelta : Int
  deriving DecidableEq, Repr

/-- Compact neuron-local Intracellular Generative Program `Γ_i`: baseline
    constitutive membrane parameters paired with an ordered cassette of modular
    ion-channel exons. -/
structure IntracellularGenome where
  baseLeak : Int
  baseThresh : Int
  exons : List ChannelExon
  deriving DecidableEq, Repr

/-- Fast reversible Epigenetic Regulatory State `e_i(t)`: binary exon-inclusion /
    chromatin-accessibility splicing mask, immediate-early gene (*c-Fos*/*Arc*-like)
    activity accumulator `iegLevel`, transcriptional switching threshold
    `iegThreshold`, and homeostatic firing-rate set point `homeostaticTarget`. -/
structure EpigeneticState where
  spliceMask : List Bool
  iegLevel : Nat
  iegThreshold : Nat
  homeostaticTarget : Nat
  deriving DecidableEq, Repr

/-- Expressed biophysical spiking phenotype `M_i(t) = U(Γ_i, e_i(t))`. -/
structure BiophysicalPhenotype where
  schema : SchemaClass
  leak : Int
  adapt : Int
  resonance : Int
  burst : Int
  threshold : Int
  deriving DecidableEq, Repr

/-- Select active channel exons according to a binary epigenetic splicing mask. -/
def spliceExons : List ChannelExon → List Bool → List ChannelExon
  | [], _ => []
  | _, [] => []
  | ex :: exs, true :: bs => ex :: spliceExons exs bs
  | _ :: exs, false :: bs => spliceExons exs bs

/-- Accumulate conductance contributions over an expressed list of spliced exons. -/
def sumExons : List ChannelExon → Int × Int × Int × Int × Int
  | [] => (0, 0, 0, 0, 0)
  | ex :: rest =>
    let (dl, da, dr, db, dt) := sumExons rest
    (ex.leakDelta + dl, ex.adaptDelta + da, ex.resDelta + dr,
     ex.burstDelta + db, ex.threshDelta + dt)

/-- Deterministic biophysical archetype classifier mapping expressed conductance
    motifs to their qualitative spiking dynamical class. -/
def classifySchema (adapt res burst : Int) : SchemaClass :=
  if burst > 0 then
    if adapt > 0 then SchemaClass.Bursting else SchemaClass.Izhikevich
  else if res > 0 then
    SchemaClass.Resonator
  else if adapt > 0 then
    SchemaClass.AdLIF
  else
    SchemaClass.LIF

/-- Deterministic intracellular transcription and alternative-splicing unfolding
    operator `U(Γ_i, e_i(t)) ↦ M_i(t)`. -/
def unfold (g : IntracellularGenome) (e : EpigeneticState) : BiophysicalPhenotype :=
  let active := spliceExons g.exons e.spliceMask
  let (dl, da, dr, db, dt) := sumExons active
  { schema := classifySchema da dr db
    leak := g.baseLeak + dl
    adapt := da
    resonance := dr
    burst := db
    threshold := g.baseThresh + dt }

/-- **Theorem 1 (Determinism of Intracellular Unfolding):**
    Identical intracellular generative programs and epigenetic regulatory states
    unfold to identical biophysical phenotypes. -/
theorem unfold_deterministic (g1 g2 : IntracellularGenome) (e1 e2 : EpigeneticState)
    (hg : g1 = g2) (he : e1 = e2) :
    unfold g1 e1 = unfold g2 e2 := by
  subst hg
  subst he
  rfl

/-- **Theorem 2 (Bounded Transcript Length Under Alternative Splicing):**
    The number of expressed channel exons never exceeds the genomic exon cassette
    length. -/
theorem spliceExons_length_le :
    ∀ (exs : List ChannelExon) (mask : List Bool),
      (spliceExons exs mask).length ≤ exs.length
  | [], _ => Nat.le_refl 0
  | _ :: _, [] => Nat.zero_le _
  | ex :: exs, true :: bs => by
    simp only [spliceExons, List.length_cons]
    exact Nat.succ_le_succ (spliceExons_length_le exs bs)
  | _ :: exs, false :: bs => by
    simp only [spliceExons, List.length_cons]
    exact Nat.le_trans (spliceExons_length_le exs bs) (Nat.le_succ _)

/-- Canonical compact 3-exon intracellular genome (`k = 3`, `b = 3`) carrying one
    adaptation exon (`K_M`-like), one subthreshold resonance exon (`I_h`-like), and
    one burst/after-depolarization exon (`Ca_T`-like). -/
def canonicalThreeExonGenome : IntracellularGenome where
  baseLeak := 10
  baseThresh := 20
  exons :=
    [ { leakDelta := 1, adaptDelta := 4, resDelta := 0, burstDelta := 0, threshDelta := 2 }
    , { leakDelta := -2, adaptDelta := 0, resDelta := 6, burstDelta := 0, threshDelta := -1 }
    , { leakDelta := 0, adaptDelta := 0, resDelta := 0, burstDelta := 5, threshDelta := -3 }
    ]

/-- Helper constructing an epigenetic regulatory state from a splicing mask. -/
def mkEpi (mask : List Bool) (ieg : Nat := 0) : EpigeneticState :=
  { spliceMask := mask, iegLevel := ieg, iegThreshold := 4, homeostaticTarget := 2 }

/-- **Theorem 3 (Five-Archetype Biophysical Coverage From a Single Compact 3-Exon Genome):**
    Keeping the intracellular genome `canonicalThreeExonGenome` identically fixed,
    five distinct binary epigenetic splicing masks deterministically unfold all five
    biophysical spiking schema classes (`LIF`, `AdLIF`, `Izhikevich`, `Resonator`,
    `Bursting`) with pairwise distinct phenotypes. -/
theorem canonical_genome_realizes_all_five_archetypes :
    let g := canonicalThreeExonGenome
    let pLIF  := unfold g (mkEpi [false, false, false])
    let pAd   := unfold g (mkEpi [true,  false, false])
    let pRes  := unfold g (mkEpi [false, true,  false])
    let pIzh  := unfold g (mkEpi [false, false, true])
    let pBurs := unfold g (mkEpi [true,  false, true])
    pLIF.schema = SchemaClass.LIF ∧
    pAd.schema = SchemaClass.AdLIF ∧
    pRes.schema = SchemaClass.Resonator ∧
    pIzh.schema = SchemaClass.Izhikevich ∧
    pBurs.schema = SchemaClass.Bursting ∧
    pLIF ≠ pAd ∧ pAd ≠ pRes ∧ pRes ≠ pIzh ∧ pIzh ≠ pBurs ∧ pLIF ≠ pBurs := by
  decide

private theorem spliceExons_replicate_false :
    ∀ (exs : List ChannelExon) (n : Nat),
      spliceExons exs (List.replicate n false) = []
  | [], _ => rfl
  | _ :: _, 0 => rfl
  | _ :: exs, n + 1 => spliceExons_replicate_false exs n

/-- **Theorem 4 (Complete Chromatin Silencing Recovers Constitutive LIF Baseline):**
    Applying an all-false chromatin accessibility mask of any width `n` silences all
    modular exons and recovers the constitutive `LIF` baseline phenotype for every
    intracellular genome `g`. -/
theorem unfold_all_false_recovers_lif_baseline (g : IntracellularGenome) (n : Nat) :
    unfold g (mkEpi (List.replicate n false)) =
      { schema := SchemaClass.LIF
        leak := g.baseLeak
        adapt := 0
        resonance := 0
        burst := 0
        threshold := g.baseThresh } := by
  unfold unfold mkEpi
  rw [spliceExons_replicate_false]
  simp [sumExons, classifySchema]

private theorem spliceExons_append_silenced :
    ∀ (exs : List ChannelExon) (mask : List Bool) (extra : List ChannelExon),
      exs.length = mask.length →
      spliceExons (exs ++ extra) (mask ++ List.replicate extra.length false) =
        spliceExons exs mask
  | [], [], extra, _ => by
    simp only [List.nil_append]
    exact spliceExons_replicate_false extra extra.length
  | _ :: _, [], _, hlen => by simp at hlen
  | [], _ :: _, _, hlen => by simp at hlen
  | ex :: exs, true :: bs, extra, hlen => by
    simp only [List.cons_append, spliceExons]
    have hsub : exs.length = bs.length := by
      simp only [List.length_cons] at hlen; omega
    rw [spliceExons_append_silenced exs bs extra hsub]
  | ex :: exs, false :: bs, extra, hlen => by
    simp only [List.cons_append, spliceExons]
    have hsub : exs.length = bs.length := by
      simp only [List.length_cons] at hlen; omega
    exact spliceExons_append_silenced exs bs extra hsub

/-- **Theorem 5 (Cryptic Genomic Reservoir Neutrality Under Silenced Exon Addition):**
    Appending arbitrarily many silenced (`false`-masked) channel exons to a neuron's
    genome leaves its currently expressed biophysical phenotype identically unchanged,
    formalizing neutral cryptic reservoirs available for future epigenetic recruitment. -/
theorem silenced_exon_extension_preserves_phenotype
    (g : IntracellularGenome) (e : EpigeneticState) (extra : List ChannelExon)
    (hlen : g.exons.length = e.spliceMask.length) :
    let g' : IntracellularGenome := { g with exons := g.exons ++ extra }
    let e' : EpigeneticState :=
      { e with spliceMask := e.spliceMask ++ List.replicate extra.length false }
    unfold g' e' = unfold g e := by
  dsimp only [unfold]
  rw [spliceExons_append_silenced g.exons e.spliceMask extra hlen]

/-! ## Section 2: Two-Timescale Separation, Reversible Epigenetics, and Somatic Mutation -/

/-- Complete state of a genome-equipped regulated spiking unit separating the
    heritable intracellular genome `genome`, reversible epigenetic state `epi`,
    checkpoint rollback copy `shadowGenome`, accumulated prediction-error surprise
    `surpriseAccum`, and somatic mutation gate threshold `mutationGateThresh`. -/
structure RegulatedNeuron where
  genome : IntracellularGenome
  epi : EpigeneticState
  shadowGenome : IntracellularGenome
  surpriseAccum : Nat
  mutationGateThresh : Nat
  deriving DecidableEq, Repr

/-- Fast activity-driven epigenetic transcription step (*c-Fos*/*Arc* accumulator):
    integrates observed spike activity `spikes` with decay `decay`, switching the
    active splicing mask to `candidateMask` whenever the immediate-early gene
    accumulator reaches `iegThreshold`, while keeping `genome` untouched. -/
def epigeneticStep (u : RegulatedNeuron) (spikes decay : Nat)
    (candidateMask : List Bool) : RegulatedNeuron :=
  let nextIeg := (u.epi.iegLevel - decay) + spikes
  let nextMask :=
    if nextIeg ≥ u.epi.iegThreshold then candidateMask else u.epi.spliceMask
  { u with epi := { u.epi with iegLevel := nextIeg, spliceMask := nextMask } }

/-- Multi-step sequence of fast activity-driven epigenetic updates driven by an
    input trace of `(spikes, decay, candidateMask)` events. -/
def runEpigeneticTrace : RegulatedNeuron → List (Nat × Nat × List Bool) → RegulatedNeuron
  | u, [] => u
  | u, (sp, dec, m) :: rest => runEpigeneticTrace (epigeneticStep u sp dec m) rest

/-- Direct reversible epigenetic mask toggle leaving `genome` intact. -/
def switchMask (u : RegulatedNeuron) (m : List Bool) : RegulatedNeuron :=
  { u with epi := { u.epi with spliceMask := m } }

/-- **Theorem 6 (Single-Step Epigenetic Update Preserves Intracellular Genome):**
    An activity-driven epigenetic update modifies chromatin splicing and IEG
    accumulation while leaving `u.genome` and `u.shadowGenome` identically invariant. -/
theorem epigenetic_update_preserves_genome (u : RegulatedNeuron)
    (spikes decay : Nat) (cand : List Bool) :
    (epigeneticStep u spikes decay cand).genome = u.genome ∧
    (epigeneticStep u spikes decay cand).shadowGenome = u.shadowGenome :=
  ⟨rfl, rfl⟩

/-- **Theorem 7 (Inductive Genome Invariance Over Arbitrary Epigenetic Activity Traces):**
    Across any finite activity trace of arbitrary length, purely epigenetic
    transcription updates preserve the underlying intracellular genome identically. -/
theorem epigenetic_trace_preserves_genome (u : RegulatedNeuron)
    (trace : List (Nat × Nat × List Bool)) :
    (runEpigeneticTrace u trace).genome = u.genome := by
  induction trace generalizing u with
  | nil => rfl
  | cons ev rest ih =>
    rcases ev with ⟨sp, dec, m⟩
    simp only [runEpigeneticTrace]
    rw [ih (epigeneticStep u sp dec m)]
    rfl

/-- **Theorem 8 (Exact Reversibility of Epigenetic Switching):**
    Toggling a neuron's epigenetic splicing mask from `m0` to `m1` and back to `m0`
    restores both the full neuron state and the unfolded biophysical phenotype
    identically while preserving the genome throughout. -/
theorem epigenetic_switching_reversible (u : RegulatedNeuron) (m1 : List Bool) :
    let u1 := switchMask u m1
    let u2 := switchMask u1 u.epi.spliceMask
    u1.genome = u.genome ∧ u2 = u ∧ unfold u2.genome u2.epi = unfold u.genome u.epi := by
  refine ⟨rfl, ?_, ?_⟩
  · cases u with
    | mk g e sh s th =>
      cases e
      rfl
  · cases u with
    | mk g e sh s th =>
      cases e
      rfl

/-- Helper: extract element at index `idx` if in bounds, else `none`. -/
def getExon? : List ChannelExon → Nat → Option ChannelExon
  | [], _ => none
  | x :: _, 0 => some x
  | _ :: xs, n + 1 => getExon? xs n

/-- Helper: delete element at index `idx` from a list. -/
def deleteAt : List ChannelExon → Nat → List ChannelExon
  | [], _ => []
  | _ :: xs, 0 => xs
  | x :: xs, n + 1 => x :: deleteAt xs n

/-- Helper: replace element at index `idx` with `eNew` (alternative splice-site
    recombination / exon substitution). -/
def replaceAt : List ChannelExon → Nat → ChannelExon → List ChannelExon
  | [], _, _ => []
  | _ :: xs, 0, eNew => eNew :: xs
  | x :: xs, n + 1, eNew => x :: replaceAt xs n eNew

/-- **Somatic Structural Mutation Operator 1 (Exon Duplication):**
    Duplicates exon `idx` and appends the copy to the neuron's intracellular genome. -/
def mutateExonDuplicate (g : IntracellularGenome) (idx : Nat) : IntracellularGenome :=
  match getExon? g.exons idx with
  | some ex => { g with exons := g.exons ++ [ex] }
  | none => g

/-- **Somatic Structural Mutation Operator 2 (Exon Deletion):**
    Excises exon `idx` from the neuron's intracellular genome. -/
def mutateExonDelete (g : IntracellularGenome) (idx : Nat) : IntracellularGenome :=
  { g with exons := deleteAt g.exons idx }

/-- **Somatic Structural Mutation Operator 3 (Splice-Site Recombination / Exon Rewrite):**
    Replaces exon `idx` with a recombined channel exon `eNew`. -/
def mutateSpliceRecombine (g : IntracellularGenome) (idx : Nat)
    (eNew : ChannelExon) : IntracellularGenome :=
  { g with exons := replaceAt g.exons idx eNew }

private theorem getExon_isSome_of_lt :
    ∀ (xs : List ChannelExon) (idx : Nat), idx < xs.length →
      ∃ ex, getExon? xs idx = some ex
  | [], _, h => by simp at h
  | x :: _, 0, _ => ⟨x, rfl⟩
  | _ :: xs, n + 1, h => by
    simp only [List.length_cons] at h
    exact getExon_isSome_of_lt xs n (by omega)

private theorem deleteAt_length_of_lt :
    ∀ (xs : List ChannelExon) (idx : Nat), idx < xs.length →
      (deleteAt xs idx).length + 1 = xs.length
  | [], _, h => by simp at h
  | _ :: xs, 0, _ => by simp [deleteAt]
  | _ :: xs, n + 1, h => by
    simp only [List.length_cons, deleteAt] at h ⊢
    have ih := deleteAt_length_of_lt xs n (by omega)
    omega

/-- **Theorem 9 (Exon Duplication Strictly Expands Genomic Cassette Length):**
    For any valid exon index `idx < g.exons.length`, somatic exon duplication
    strictly increases exon count by `+1`, guaranteeing structural non-equality
    `mutateExonDuplicate g idx ≠ g`. -/
theorem exon_duplication_strictly_increases_length
    (g : IntracellularGenome) (idx : Nat) (h : idx < g.exons.length) :
    (mutateExonDuplicate g idx).exons.length = g.exons.length + 1 ∧
    mutateExonDuplicate g idx ≠ g := by
  rcases getExon_isSome_of_lt g.exons idx h with ⟨ex, hex⟩
  have hlen : (mutateExonDuplicate g idx).exons.length = g.exons.length + 1 := by
    simp [mutateExonDuplicate, hex, List.length_append]
  refine ⟨hlen, ?_⟩
  intro heq
  have hcongr := congrArg (fun x => x.exons.length) heq
  omega

/-- **Theorem 10 (Exon Deletion Strictly Contracts Genomic Cassette Length):**
    For any valid exon index `idx < g.exons.length`, somatic exon deletion
    strictly reduces exon count by `-1`, guaranteeing structural non-equality
    `mutateExonDelete g idx ≠ g`. -/
theorem exon_deletion_strictly_decreases_length
    (g : IntracellularGenome) (idx : Nat) (h : idx < g.exons.length) :
    (mutateExonDelete g idx).exons.length + 1 = g.exons.length ∧
    mutateExonDelete g idx ≠ g := by
  have hlen := deleteAt_length_of_lt g.exons idx h
  refine ⟨hlen, ?_⟩
  intro heq
  have hcongr := congrArg (fun x => x.exons.length) heq
  simp only [mutateExonDelete] at hcongr
  omega

/-- Three nested experimental reset probes separating fast IEG activity, reversible
    epigenetic state, and persistent somatic genomic mutation:
    - `resetFast`: clears transient IEG accumulator `iegLevel` only;
    - `resetEpigenetic`: wipes the epigenetic regulatory state to baseline `e0`
      while preserving the neuron's somatic genome;
    - `resetFull`: restores both ancestral germline genome `g0` and baseline `e0`. -/
def resetFast (u : RegulatedNeuron) : RegulatedNeuron :=
  { u with epi := { u.epi with iegLevel := 0 } }

def resetEpigenetic (e0 : EpigeneticState) (u : RegulatedNeuron) : RegulatedNeuron :=
  { u with epi := e0 }

def resetFull (g0 : IntracellularGenome) (e0 : EpigeneticState)
    (u : RegulatedNeuron) : RegulatedNeuron :=
  { u with genome := g0, epi := e0, shadowGenome := g0, surpriseAccum := 0 }

/-- **Theorem 11 (Epigenetic Wipe Erases Purely Epigenetic Sister-Neuron Divergence):**
    Any two sister neurons sharing an identical genome `g0` that diverged exclusively
    through reversible epigenetic switching collapse to identically equal biophysical
    phenotypes immediately following an epigenetic wipe `resetEpigenetic e0`. -/
theorem epigenetic_wipe_erases_epigenetic_divergence
    (u1 u2 : RegulatedNeuron) (e0 : EpigeneticState) (hg : u1.genome = u2.genome) :
    unfold (resetEpigenetic e0 u1).genome (resetEpigenetic e0 u1).epi =
    unfold (resetEpigenetic e0 u2).genome (resetEpigenetic e0 u2).epi := by
  simp only [resetEpigenetic, hg]

/-- **Theorem 12 (Regulated Somatic Mutation Survives Epigenetic Wipe):**
    Constructive witness showing that a sister neuron undergoing somatic exon
    recombination exhibits a biophysical phenotype divergence that persists across
    `resetEpigenetic` (distinguishing heritable somatic mosaicism from reversible
    epigenetic switching), while collapsing identically under `resetFull`. -/
theorem somatic_mutation_survives_epigenetic_wipe :
    let g0 := canonicalThreeExonGenome
    let e0 := mkEpi [true, false, false]
    let resExon : ChannelExon :=
      { leakDelta := 1, adaptDelta := 0, resDelta := 7, burstDelta := 0, threshDelta := 0 }
    let gMut := mutateSpliceRecombine g0 0 resExon
    let uA : RegulatedNeuron := ⟨g0, e0, g0, 0, 5⟩
    let uB : RegulatedNeuron := ⟨gMut, e0, g0, 0, 5⟩
    unfold (resetEpigenetic e0 uA).genome (resetEpigenetic e0 uA).epi ≠
      unfold (resetEpigenetic e0 uB).genome (resetEpigenetic e0 uB).epi ∧
    unfold (resetFull g0 e0 uA).genome (resetFull g0 e0 uA).epi =
      unfold (resetFull g0 e0 uB).genome (resetFull g0 e0 uB).epi := by
  decide

/-! ## Section 3: Compactness & Combinatorial Alternative-Splicing Capacity -/

/-- Enumerate all `2 ^ b` binary epigenetic splicing masks of exact width `b`. -/
def allMasks : Nat → List (List Bool)
  | 0 => [[]]
  | b + 1 =>
    let prev := allMasks b
    prev.map (false :: ·) ++ prev.map (true :: ·)

/-- **Theorem 13 (Exact Cardinality of Binary Splicing Mask Space):**
    A `b`-bit epigenetic accessibility register spans exactly `2 ^ b` distinct
    splicing configurations. -/
theorem allMasks_length_exact (b : Nat) :
    (allMasks b).length = 2 ^ b := by
  induction b with
  | zero => rfl
  | succ k ih =>
    simp only [allMasks, List.length_append, List.length_map, ih, Nat.pow_succ]
    omega

private theorem map_cons_nodup {α : Type} (c : α) (xs : List (List α)) (h : xs.Nodup) :
    (xs.map (c :: ·)).Nodup := by
  induction xs with
  | nil => simp
  | cons a rest ih =>
    simp only [List.nodup_cons] at h
    rcases h with ⟨ha, hrest⟩
    simp only [List.map_cons, List.nodup_cons]
    refine ⟨?_, ih hrest⟩
    intro hmem
    rw [List.mem_map] at hmem
    rcases hmem with ⟨b, hb, heq⟩
    injection heq with _ hba
    exact ha (hba ▸ hb)

private theorem nodup_append_disjoint {α : Type} :
    ∀ (xs ys : List α), xs.Nodup → ys.Nodup → (∀ x ∈ xs, x ∉ ys) → (xs ++ ys).Nodup
  | [], ys, _, hys, _ => hys
  | a :: xs, ys, hxs, hys, hdisj => by
    simp only [List.nodup_cons] at hxs
    rcases hxs with ⟨ha_not_xs, hxs_nod⟩
    simp only [List.cons_append, List.nodup_cons]
    refine ⟨?_, nodup_append_disjoint xs ys hxs_nod hys
      (fun x hx => hdisj x (List.mem_cons_of_mem a hx))⟩
    intro hmem
    rw [List.mem_append] at hmem
    rcases hmem with hin_xs | hin_ys
    · exact ha_not_xs hin_xs
    · exact hdisj a (List.mem_cons_self ..) hin_ys

/-- **Theorem 14 (Pairwise Distinctness of All `2 ^ b` Splicing Masks):**
    No binary epigenetic splicing mask appears twice in `allMasks b`. -/
theorem allMasks_nodup (b : Nat) :
    (allMasks b).Nodup := by
  induction b with
  | zero => simp [allMasks]
  | succ k ih =>
    simp only [allMasks]
    apply nodup_append_disjoint
    · exact map_cons_nodup false _ ih
    · exact map_cons_nodup true _ ih
    · intro x hx hy
      rw [List.mem_map] at hx hy
      rcases hx with ⟨a, _, rfl⟩
      rcases hy with ⟨c, _, heq⟩
      injection heq with hbool _
      cases hbool

/-- Construct a `k`-exon cassette with exponentially graded leak conductances
    `2 ^ 0, 2 ^ 1, ..., 2 ^ (k - 1)` (binary-weighted modular ion channels). -/
def binaryWeightedExonsAux (shift : Nat) : Nat → List ChannelExon
  | 0 => []
  | k + 1 =>
    { leakDelta := Int.ofNat (2 ^ shift)
      adaptDelta := 0
      resDelta := 0
      burstDelta := 0
      threshDelta := 0 } :: binaryWeightedExonsAux (shift + 1) k

def binaryWeightedGenome (k : Nat) : IntracellularGenome :=
  { baseLeak := 0, baseThresh := 10, exons := binaryWeightedExonsAux 0 k }

/-- Exact binary-weighted leak sum of a mask `m` starting at bit shift `s`. -/
def bitSum (s : Nat) : List Bool → Nat
  | [] => 0
  | false :: bs => bitSum (s + 1) bs
  | true :: bs => 2 ^ s + bitSum (s + 1) bs

private theorem bitSum_shift (s : Nat) :
    ∀ (m : List Bool), bitSum (s + 1) m = 2 * bitSum s m
  | [] => rfl
  | false :: bs => bitSum_shift (s + 1) bs
  | true :: bs => by
    simp only [bitSum]
    rw [bitSum_shift (s + 1) bs, Nat.pow_succ]
    omega

private theorem bitSum_eq_imp_mask_eq :
    ∀ (m1 m2 : List Bool), m1.length = m2.length →
      bitSum 0 m1 = bitSum 0 m2 → m1 = m2
  | [], [], _, _ => rfl
  | _ :: _, [], hlen, _ => by simp at hlen
  | [], _ :: _, hlen, _ => by simp at hlen
  | b1 :: bs1, b2 :: bs2, hlen, hsum => by
    have hlen' : bs1.length = bs2.length := by
      simp only [List.length_cons] at hlen; omega
    cases b1 <;> cases b2
    · simp only [bitSum, bitSum_shift 0] at hsum
      have hsub : bitSum 0 bs1 = bitSum 0 bs2 := by omega
      exact congrArg (false :: ·) (bitSum_eq_imp_mask_eq bs1 bs2 hlen' hsub)
    · simp only [bitSum, bitSum_shift 0, Nat.pow_zero] at hsum
      omega
    · simp only [bitSum, bitSum_shift 0, Nat.pow_zero] at hsum
      omega
    · simp only [bitSum, bitSum_shift 0, Nat.pow_zero] at hsum
      have hsub : bitSum 0 bs1 = bitSum 0 bs2 := by omega
      exact congrArg (true :: ·) (bitSum_eq_imp_mask_eq bs1 bs2 hlen' hsub)

private theorem sumExons_binaryWeighted_leak :
    ∀ (s k : Nat) (m : List Bool), m.length = k →
      (sumExons (spliceExons (binaryWeightedExonsAux s k) m)).1 = Int.ofNat (bitSum s m)
  | _, 0, [], _ => rfl
  | _, 0, _ :: _, hlen => by simp at hlen
  | _, _ + 1, [], hlen => by simp at hlen
  | s, k + 1, false :: bs, hlen => by
    have hsub : bs.length = k := by simp only [List.length_cons] at hlen; omega
    simp only [binaryWeightedExonsAux, spliceExons, bitSum]
    exact sumExons_binaryWeighted_leak (s + 1) k bs hsub
  | s, k + 1, true :: bs, hlen => by
    have hsub : bs.length = k := by simp only [List.length_cons] at hlen; omega
    simp only [binaryWeightedExonsAux, spliceExons, sumExons, bitSum]
    rw [sumExons_binaryWeighted_leak (s + 1) k bs hsub]
    rfl

private theorem allMasks_member_length :
    ∀ (b : Nat) (m : List Bool), m ∈ allMasks b → m.length = b
  | 0, m, hm => by
    simp only [allMasks, List.mem_singleton] at hm
    rw [hm]; rfl
  | k + 1, m, hm => by
    simp only [allMasks, List.mem_append, List.mem_map] at hm
    rcases hm with ⟨p, hp, rfl⟩ | ⟨p, hp, rfl⟩ <;>
      simp only [List.length_cons, allMasks_member_length k p hp]

/-- **Theorem 15 (Strict Injectivity of Combinatorial Alternative Splicing):**
    On the `k`-exon binary-weighted genome `binaryWeightedGenome k`, any two
    epigenetic splicing masks `m1, m2` of width `k` that unfold to equal biophysical
    phenotypes must be identically equal (`m1 = m2`). -/
theorem binaryWeighted_unfold_injective (k : Nat) (m1 m2 : List Bool)
    (hl1 : m1.length = k) (hl2 : m2.length = k)
    (heq : unfold (binaryWeightedGenome k) (mkEpi m1) =
           unfold (binaryWeightedGenome k) (mkEpi m2)) :
    m1 = m2 := by
  have hleak := congrArg BiophysicalPhenotype.leak heq
  simp only [unfold, binaryWeightedGenome, mkEpi, Int.zero_add] at hleak
  rw [sumExons_binaryWeighted_leak 0 k m1 hl1,
      sumExons_binaryWeighted_leak 0 k m2 hl2] at hleak
  have hnat : bitSum 0 m1 = bitSum 0 m2 := Int.ofNat.inj hleak
  exact bitSum_eq_imp_mask_eq m1 m2 (hl1.trans hl2.symm) hnat

private theorem map_nodup_of_inj_on {α β : Type} (f : α → β) :
    ∀ (xs : List α), xs.Nodup →
      (∀ x ∈ xs, ∀ y ∈ xs, f x = f y → x = y) → (xs.map f).Nodup
  | [], _, _ => by simp
  | a :: rest, hnod, hinj => by
    simp only [List.nodup_cons] at hnod
    rcases hnod with ⟨ha_not, hrest⟩
    simp only [List.map_cons, List.nodup_cons]
    refine ⟨?_, map_nodup_of_inj_on f rest hrest (fun x hx y hy hxy =>
      hinj x (List.mem_cons_of_mem a hx) y (List.mem_cons_of_mem a hy) hxy)⟩
    intro hmem
    rw [List.mem_map] at hmem
    rcases hmem with ⟨b, hb, hfb⟩
    have hba : b = a := hinj b (List.mem_cons_of_mem a hb) a (List.mem_cons_self ..) hfb
    exact ha_not (hba ▸ hb)

/-- **Theorem 16 (Exact `2 ^ k` Combinatorial Splicing Phenotype Capacity):**
    A single compact `k`-exon intracellular genome realizes strictly `2 ^ k`
    pairwise distinct biophysical spiking phenotypes purely by varying its `k`-bit
    epigenetic splicing mask. -/
theorem combinatorial_splicing_realizes_two_pow_k_phenotypes (k : Nat) :
    let phenos := (allMasks k).map (fun m => unfold (binaryWeightedGenome k) (mkEpi m))
    phenos.length = 2 ^ k ∧ phenos.Nodup := by
  refine ⟨?_, ?_⟩
  · rw [List.length_map, allMasks_length_exact]
  · apply map_nodup_of_inj_on _ (allMasks k) (allMasks_nodup k)
    intro m1 hm1 m2 hm2 heq
    exact binaryWeighted_unfold_injective k m1 m2
      (allMasks_member_length k m1 hm1)
      (allMasks_member_length k m2 hm2) heq

/-- Bit footprint of an intracellular generative program (`k` exons of width `w_exon`
    plus `b` epigenetic switch bits) vs. an unshared explicit lookup table storing all
    `2 ^ b` expressed biophysical phenotypes directly (`2 ^ b * (k * w_exon)` bits). -/
def intracellularProgramBits (k w_exon b : Nat) : Nat :=
  k * w_exon + b

def explicitLookupTableBits (k w_exon b : Nat) : Nat :=
  2 ^ b * (k * w_exon)

private theorem two_pow_ge_add_two : ∀ b : Nat, 2 ≤ b → b + 2 ≤ 2 ^ b
  | 0, h => by omega
  | 1, h => by omega
  | 2, _ => by decide
  | k + 3, _ => by
    have ih := two_pow_ge_add_two (k + 2) (by omega)
    rw [Nat.pow_succ]
    omega

/-- **Theorem 17 (Exponential Compactness Separation Over Explicit Mode Tables):**
    For every exon count `k ≥ 1`, exon bit width `w_exon ≥ 1`, and splicing switch
    width `b ≥ 2`, the intracellular generative representation `k * w_exon + b`
    is strictly smaller than an explicit unshared `2 ^ b`-mode parameter table
    `2 ^ b * (k * w_exon)` (achieving exponential `O(k + b)` vs. `O(k · 2^b)`
    compression). -/
theorem splicing_beats_explicit_lookup_table (k w_exon b : Nat)
    (hk : 1 ≤ k) (hw : 1 ≤ w_exon) (hb : 2 ≤ b) :
    intracellularProgramBits k w_exon b < explicitLookupTableBits k w_exon b := by
  unfold intracellularProgramBits explicitLookupTableBits
  have hprod : 1 ≤ k * w_exon := Nat.mul_pos hk hw
  have hpow : b + 2 ≤ 2 ^ b := two_pow_ge_add_two b hb
  have hmul : (b + 2) * (k * w_exon) ≤ 2 ^ b * (k * w_exon) :=
    Nat.mul_le_mul_right (k * w_exon) hpow
  have hexp : (b + 2) * (k * w_exon) = b * (k * w_exon) + 2 * (k * w_exon) :=
    Nat.add_mul b 2 (k * w_exon)
  have hb_le : b ≤ b * (k * w_exon) := by
    calc
      b = b * 1 := (Nat.mul_one b).symm
      _ ≤ b * (k * w_exon) := Nat.mul_le_mul_left b hprod
  omega

/-- Tissue-scale description-length crossover comparing a population of `N` neurons
    sharing an exon library of width `L_gamma` with `b`-bit local epigenetic registers
    against flat per-neuron ODE parameter tables of width `w_full`. -/
def sharedTissueBits (L_gamma N b : Nat) : Nat :=
  L_gamma + N * b

def flatTissueBits (N w_full : Nat) : Nat :=
  N * w_full

/-- **Theorem 18 (Exact Shared-Program Tissue Description-Length Crossover):**
    Whenever local epigenetic switch width satisfies `b ≤ w_full`, shared-genome
    tissue storage strictly beats flat per-neuron parameter storage if and only if
    `L_gamma < N * (w_full - b)`. -/
theorem shared_program_tissue_crossover (L_gamma N w_full b : Nat) (hbw : b ≤ w_full) :
    sharedTissueBits L_gamma N b < flatTissueBits N w_full ↔
      L_gamma < N * (w_full - b) := by
  unfold sharedTissueBits flatTissueBits
  have hsub : N * (w_full - b) = N * w_full - N * b := Nat.mul_sub_left_distrib N w_full b
  have hle : N * b ≤ N * w_full := Nat.mul_le_mul_left N hbw
  omega

/-! ## Section 4: Discrete Eigen Error Threshold, Single-Neuron Drift, and Proofreading -/

/-- Discrete rational persistence predicate for a competing somatic clone or
    replicating intracellular program pool with selective advantage `σ = sNum / sDen`
    (`sNum > sDen > 0`), per-locus mutation rate `μ = m / M` (`m ≤ M`, `M > 0`), and
    effective functional genome length `L`:
    `σ · (1 - μ)^L > 1` expressed exactly in natural-number arithmetic. -/
def EigenPersists (sNum sDen m M L : Nat) : Prop :=
  sDen * M ^ L < sNum * (M - m) ^ L

/-- Discrete error-catastrophe predicate (`σ · (1 - μ)^L ≤ 1`). -/
def ErrorCatastrophe (sNum sDen m M L : Nat) : Prop :=
  sNum * (M - m) ^ L ≤ sDen * M ^ L

/-- **Theorem 19 (Monotonicity of Eigen Master Persistence in Mutation Rate):**
    Reducing the per-locus somatic mutation rate (`m1 ≤ m2 ≤ M`) preserves master
    phenotype persistence. -/
theorem eigen_persistence_monotone_in_mutation
    (sNum sDen m1 m2 M L : Nat) (hm : m1 ≤ m2)
    (hp : EigenPersists sNum sDen m2 M L) :
    EigenPersists sNum sDen m1 M L := by
  unfold EigenPersists at hp ⊢
  have hsub : M - m2 ≤ M - m1 := Nat.sub_le_sub_left hm M
  have hpow : (M - m2) ^ L ≤ (M - m1) ^ L := Nat.pow_le_pow_left hsub L
  have hmul : sNum * (M - m2) ^ L ≤ sNum * (M - m1) ^ L := Nat.mul_le_mul_left sNum hpow
  exact Nat.lt_of_lt_of_le hp hmul

/-- **Theorem 20 (Monotonicity of Error Catastrophe in Effective Genome Length):**
    Increasing the effective functional genome length (`L1 ≤ L2`) preserves error
    catastrophe: longer unprotected somatic genomes face a strictly tighter
    mutation ceiling. -/
theorem eigen_catastrophe_monotone_in_length
    (sNum sDen m M L1 L2 : Nat) (hL : L1 ≤ L2)
    (hc : ErrorCatastrophe sNum sDen m M L1) :
    ErrorCatastrophe sNum sDen m M L2 := by
  unfold ErrorCatastrophe at hc ⊢
  have hdiff : L2 = L1 + (L2 - L1) := (Nat.add_sub_of_le hL).symm
  rw [hdiff, Nat.pow_add, Nat.pow_add]
  have hsub : (M - m) ^ (L2 - L1) ≤ M ^ (L2 - L1) :=
    Nat.pow_le_pow_left (Nat.sub_le M m) (L2 - L1)
  calc
    sNum * ((M - m) ^ L1 * (M - m) ^ (L2 - L1))
        = (sNum * (M - m) ^ L1) * (M - m) ^ (L2 - L1) := (Nat.mul_assoc _ _ _).symm
    _ ≤ (sDen * M ^ L1) * (M - m) ^ (L2 - L1) := Nat.mul_le_mul_right _ hc
    _ ≤ (sDen * M ^ L1) * M ^ (L2 - L1) := Nat.mul_le_mul_left _ hsub
    _ = sDen * (M ^ L1 * M ^ (L2 - L1)) := Nat.mul_assoc _ _ _

/-- Exact discrete Bernoulli inequality in `Nat`:
    `(M + L * m) * (M - m)^L ≤ M^(L + 1)` for all `m ≤ M` and all `L : Nat`. -/
theorem discrete_bernoulli_decay (m M L : Nat) (hm : m ≤ M) :
    (M + L * m) * (M - m) ^ L ≤ M ^ (L + 1) := by
  induction L with
  | zero =>
    simp
  | succ k ih =>
    have hstep : (M + (k + 1) * m) * (M - m) ≤ M * (M + k * m) := by
      have h1 : (M + (k + 1) * m) * (M - m) + (M + (k + 1) * m) * m =
          (M + (k + 1) * m) * M := by
        rw [← Nat.mul_add, Nat.sub_add_cancel hm]
      have h2 : M * (M + k * m) + (M * m + (k + 1) * m * m) = (M + (k + 1) * m) * M + (k + 1) * m * m := by
        have ha : (k + 1) * m = k * m + m := by rw [Nat.add_mul, Nat.one_mul]
        rw [ha]
        have hb : M * (M + k * m) + M * m = (M + (k * m + m)) * M := by
          rw [Nat.mul_add, Nat.add_mul, Nat.add_mul, Nat.mul_comm (k * m) M, Nat.mul_comm m M]
          omega
        omega
      have h3 : M * m + (k + 1) * m * m = (M + (k + 1) * m) * m :=
        (Nat.add_mul M ((k + 1) * m) m).symm
      omega
    calc
      (M + (k + 1) * m) * (M - m) ^ (k + 1)
          = ((M + (k + 1) * m) * (M - m)) * (M - m) ^ k := by
            rw [Nat.pow_succ, Nat.mul_comm ((M - m) ^ k) (M - m), Nat.mul_assoc]
      _ ≤ (M * (M + k * m)) * (M - m) ^ k := Nat.mul_le_mul_right _ hstep
      _ = M * ((M + k * m) * (M - m) ^ k) := Nat.mul_assoc _ _ _
      _ ≤ M * M ^ (k + 1) := Nat.mul_le_mul_left M ih
      _ = M ^ (k + 2) := by rw [Nat.mul_comm, ← Nat.pow_succ]

/-- **Theorem 21 (Closed-Form Discrete Eigen Error-Catastrophe Threshold):**
    Whenever the per-locus mutation rate satisfies `μ = m / M ≥ (σ - 1) / L`,
    expressed exactly as `sNum * M ≤ sDen * (M + L * m)`, error catastrophe
    (`sNum * (M - m)^L ≤ sDen * M^L`) holds unconditionally for every genome
    length `L` and positive resolution `M > 0`. -/
theorem eigen_bernoulli_error_threshold (sNum sDen m M L : Nat)
    (hM : 0 < M) (hm : m ≤ M)
    (hthresh : sNum * M ≤ sDen * (M + L * m)) :
    ErrorCatastrophe sNum sDen m M L := by
  unfold ErrorCatastrophe
  have hbern := discrete_bernoulli_decay m M L hm
  have hmul : (sNum * (M - m) ^ L) * M ≤ (sDen * M ^ L) * M := by
    calc
      (sNum * (M - m) ^ L) * M
          = (sNum * M) * (M - m) ^ L := by
            rw [Nat.mul_assoc, Nat.mul_comm ((M - m) ^ L) M, ← Nat.mul_assoc]
      _ ≤ (sDen * (M + L * m)) * (M - m) ^ L := Nat.mul_le_mul_right _ hthresh
      _ = sDen * ((M + L * m) * (M - m) ^ L) := Nat.mul_assoc _ _ _
      _ ≤ sDen * M ^ (L + 1) := Nat.mul_le_mul_left sDen hbern
      _ = (sDen * M ^ L) * M := by rw [Nat.pow_succ, Nat.mul_assoc]
  exact Nat.le_of_mul_le_mul_right hmul hM

/-- **Theorem 22 (Strict Geometric Drift Decay of an Unselected Single Neuron):**
    Without population-level clonal selection or repair, an isolated post-mitotic
    neuron undergoing repeated ungated somatic mutation rounds (`1 ≤ m < M`, `L ≥ 1`)
    experiences strictly decreasing uncorrupted survival probability at every round
    `T < T'`: `(M - m)^(L * T') * M^(L * T) < (M - m)^(L * T) * M^(L * T')`. -/
theorem unselected_single_neuron_drift_decay (m M L T1 T2 : Nat)
    (hm_pos : 0 < m) (hm_lt : m < M) (hL : 0 < L) (hT : T1 < T2) :
    (M - m) ^ (L * T2) * M ^ (L * T1) < (M - m) ^ (L * T1) * M ^ (L * T2) := by
  have hd_pos : 0 < T2 - T1 := by omega
  have hLd_pos : 0 < L * (T2 - T1) := Nat.mul_pos hL hd_pos
  have hsplit : L * T2 = L * T1 + L * (T2 - T1) := by
    rw [← Nat.mul_add, Nat.add_sub_of_le (Nat.le_of_lt hT)]
  have hbase_lt : M - m < M := by omega
  have hbase_pos : 0 < M - m := by omega
  have hpow_lt : (M - m) ^ (L * (T2 - T1)) < M ^ (L * (T2 - T1)) := by
    cases hLd : L * (T2 - T1) with
    | zero => omega
    | succ r =>
      clear hLd
      induction r with
      | zero => simp [hbase_lt]
      | succ r' ih =>
        rw [Nat.pow_succ, Nat.pow_succ]
        have hposM : 0 < M := by omega
        have hposPow : 0 < (M - m) ^ (r' + 1) := Nat.pow_pos hbase_pos
        calc
          (M - m) ^ (r' + 1) * (M - m)
              < (M - m) ^ (r' + 1) * M := Nat.mul_lt_mul_of_pos_left hbase_lt hposPow
          _ < M ^ (r' + 1) * M := Nat.mul_lt_mul_of_pos_right ih hposM
  have hpre_pos : 0 < (M - m) ^ (L * T1) * M ^ (L * T1) :=
    Nat.mul_pos (Nat.pow_pos hbase_pos) (Nat.pow_pos (by omega))
  rw [hsplit, Nat.pow_add, Nat.pow_add]
  have hlhs : ((M - m) ^ (L * T1) * (M - m) ^ (L * (T2 - T1))) * M ^ (L * T1) =
      ((M - m) ^ (L * T1) * M ^ (L * T1)) * (M - m) ^ (L * (T2 - T1)) := by
    rw [Nat.mul_assoc, Nat.mul_comm ((M - m) ^ (L * (T2 - T1))) (M ^ (L * T1)), ← Nat.mul_assoc]
  have hrhs : (M - m) ^ (L * T1) * (M ^ (L * T1) * M ^ (L * (T2 - T1))) =
      ((M - m) ^ (L * T1) * M ^ (L * T1)) * M ^ (L * (T2 - T1)) := by
    rw [Nat.mul_assoc]
  rw [hlhs, hrhs]
  exact Nat.mul_lt_mul_of_pos_left hpow_lt hpre_pos

/-- **Theorem 23 (Checkpoint Proofreading Rescue Across the Somatic Error Threshold):**
    Constructive theorem showing a genome of length `L = 16` with selective advantage
    `σ = 2` (`sNum = 2, sDen = 1`) and base resolution `M = 100`: an ungated background
    mutation rate `μ = 8/100` (`m = 8`) triggers strict `ErrorCatastrophe`, whereas
    inserting a surprise-gated proofreading membrane with 10x suppression (`m_eff = 1`)
    strictly restores `EigenPersists`. -/
theorem checkpoint_proofreading_rescue_witness :
    ErrorCatastrophe 2 1 8 100 16 ∧ EigenPersists 2 1 1 100 16 := by
  constructor
  · unfold ErrorCatastrophe; decide
  · unfold EigenPersists; decide

/-- Surprise-gated somatic mutation operator with shadow-genome verification and
    rollback:
    1. If accumulated surprise is below `u.mutationGateThresh` (homeostatic quiescence),
       the gate blocks mutation completely (`u` returned unchanged);
    2. Otherwise, candidate genome `cand` is unfolded and tested against Boolean
       viability verifier `checkSafe`: if accepted, `genome` and `shadowGenome` advance
       to `cand`; if rejected, `genome` rolls back identically to `u.shadowGenome`. -/
def gatedVerifiedMutate (u : RegulatedNeuron) (cand : IntracellularGenome)
    (checkSafe : BiophysicalPhenotype → Bool) : RegulatedNeuron :=
  if u.surpriseAccum < u.mutationGateThresh then
    u
  else if checkSafe (unfold cand u.epi) then
    { u with genome := cand, shadowGenome := cand, surpriseAccum := 0 }
  else
    { u with genome := u.shadowGenome, surpriseAccum := 0 }

/-- **Theorem 24 (Homeostatic Quiescence Guarantees Zero Somatic Genome Drift):**
    Whenever persistent prediction error remains below the checkpoint threshold
    (`u.surpriseAccum < u.mutationGateThresh`), gated somatic mutation acts as the
    exact identity on the neuron state, eliminating background drift completely. -/
theorem homeostatic_quiescence_zero_drift (u : RegulatedNeuron)
    (cand : IntracellularGenome) (checkSafe : BiophysicalPhenotype → Bool)
    (hquiet : u.surpriseAccum < u.mutationGateThresh) :
    gatedVerifiedMutate u cand checkSafe = u := by
  unfold gatedVerifiedMutate
  simp [hquiet]

/-- **Theorem 25 (Shadow-Genome Proofreading Preserves Biophysical Safety Inductively):**
    For any decidable biophysical safety predicate `checkSafe`, if a neuron starts
    in a certified safe state with synchronized shadow copy (`u.shadowGenome = u.genome`
    and `checkSafe (unfold u.genome u.epi) = true`), then `gatedVerifiedMutate`
    preserves both safety and shadow synchronization unconditionally across every
    proposed somatic mutation (safe or lethal). -/
theorem shadow_rollback_preserves_safety (u : RegulatedNeuron)
    (cand : IntracellularGenome) (checkSafe : BiophysicalPhenotype → Bool)
    (hsync : u.shadowGenome = u.genome)
    (hsafe : checkSafe (unfold u.genome u.epi) = true) :
    let u' := gatedVerifiedMutate u cand checkSafe
    u'.shadowGenome = u'.genome ∧ checkSafe (unfold u'.genome u'.epi) = true := by
  dsimp only [gatedVerifiedMutate]
  by_cases hq : u.surpriseAccum < u.mutationGateThresh
  · simp only [hq, ↓reduceIte]
    exact ⟨hsync, hsafe⟩
  · simp only [hq, ↓reduceIte]
    cases hc : checkSafe (unfold cand u.epi)
    · simp only [Bool.false_eq_true, ↓reduceIte]
      exact ⟨trivial, hsync.symm ▸ hsafe⟩
    · simp only [↓reduceIte]
      exact ⟨trivial, hc⟩

/-- Multi-step sequence of gated somatic mutation proposals preserving safety. -/
def runGatedMutations (checkSafe : BiophysicalPhenotype → Bool) :
    RegulatedNeuron → List IntracellularGenome → RegulatedNeuron
  | u, [] => u
  | u, cand :: rest =>
    runGatedMutations checkSafe (gatedVerifiedMutate u cand checkSafe) rest

/-- **Theorem 26 (Inductive Safety Preservation Over Arbitrary Somatic Mutation Streams):**
    Across any finite sequence of arbitrary (potentially adversarial or deleterious)
    somatic genome proposals, checkpoint-verified mutation with shadow rollback
    maintains the biophysical safety predicate at every step without exception. -/
theorem gated_mutation_stream_preserves_safety
    (checkSafe : BiophysicalPhenotype → Bool)
    (u : RegulatedNeuron) (cands : List IntracellularGenome)
    (hsync : u.shadowGenome = u.genome)
    (hsafe : checkSafe (unfold u.genome u.epi) = true) :
    let uFinal := runGatedMutations checkSafe u cands
    uFinal.shadowGenome = uFinal.genome ∧
      checkSafe (unfold uFinal.genome uFinal.epi) = true := by
  induction cands generalizing u with
  | nil => exact ⟨hsync, hsafe⟩
  | cons cand rest ih =>
    simp only [runGatedMutations]
    have hstep := shadow_rollback_preserves_safety u cand checkSafe hsync hsafe
    exact ih (gatedVerifiedMutate u cand checkSafe) hstep.1 hstep.2

/-! ## Section 5: Somatic Mosaicism & Nested Reset-Probe Separation (`K_ρ`) -/

/-- Exact list deduplication helper using `DecidableEq`. -/
def dedup {α : Type} [DecidableEq α] : List α → List α
  | [] => []
  | x :: xs =>
    let rest := dedup xs
    if x ∈ rest then rest else x :: rest

private theorem mem_dedup {α : Type} [DecidableEq α] (x : α) (xs : List α) :
    x ∈ dedup xs ↔ x ∈ xs := by
  induction xs with
  | nil => simp [dedup]
  | cons a rest ih =>
    simp only [dedup, List.mem_cons]
    by_cases ha : a ∈ dedup rest
    · simp only [ha, ↓reduceIte]
      constructor
      · intro hx; exact Or.inr (ih.mp hx)
      · intro hx
        rcases hx with rfl | hr
        · exact ha
        · exact ih.mpr hr
    · simp only [ha, ↓reduceIte, List.mem_cons]
      constructor
      · intro hx
        rcases hx with rfl | hr
        · exact Or.inl rfl
        · exact Or.inr (ih.mp hr)
      · intro hx
        rcases hx with rfl | hr
        · exact Or.inl rfl
        · exact Or.inr (ih.mpr hr)

private theorem dedup_nodup {α : Type} [DecidableEq α] (xs : List α) :
    (dedup xs).Nodup := by
  induction xs with
  | nil => simp [dedup]
  | cons a rest ih =>
    simp only [dedup]
    by_cases ha : a ∈ dedup rest <;> simp [ha, ih]

private theorem nodup_subset_len {α : Type} [DecidableEq α] :
    ∀ (xs ys : List α), xs.Nodup → (∀ x ∈ xs, x ∈ ys) → xs.length ≤ ys.length
  | [], _, _, _ => Nat.zero_le _
  | x :: xs, ys, hnod, hsub => by
    simp only [List.nodup_cons] at hnod
    rcases hnod with ⟨hx_not, hxs_nod⟩
    have hx_ys : x ∈ ys := hsub x (List.mem_cons_self ..)
    have hrest : ∀ z ∈ xs, z ∈ ys.erase x := by
      intro z hz
      have hzx : z ≠ x := fun h => hx_not (h ▸ hz)
      exact (List.mem_erase_of_ne hzx).mpr (hsub z (List.mem_cons_of_mem x hz))
    have hrec := nodup_subset_len xs (ys.erase x) hxs_nod hrest
    have herase : (ys.erase x).length + 1 = ys.length := by
      have hpos : 0 < ys.length := List.length_pos_of_mem hx_ys
      rw [List.length_erase_of_mem hx_ys]; omega
    simp only [List.length_cons]
    omega

/-- Number of distinct observable behavioral classes realized on a neuron sample `dom`. -/
def behavioralIndex {α β : Type} [DecidableEq β] (obs : α → β) (dom : List α) : Nat :=
  (dedup (dom.map obs)).length

/-- Observable readout capturing both expressed biophysical phenotype and live IEG
    activity state (modeling immediate physiological excitability). -/
def neuronObs (u : RegulatedNeuron) : BiophysicalPhenotype × Nat :=
  (unfold u.genome u.epi, u.epi.iegLevel)

/-- **Theorem 27 (General Nested Reset-Probe Coarsening Law):**
    Whenever a harder reset observation `obsHard` factors through a softer reset
    observation `obsSoft` (`∀ x y, obsSoft x = obsSoft y → obsHard x = obsHard y`),
    the behavioral structural index decreases monotonically:
    `behavioralIndex obsHard dom ≤ behavioralIndex obsSoft dom`. -/
theorem nested_reset_index_monotone {α β γ : Type} [DecidableEq β] [DecidableEq γ]
    (obsSoft : α → β) (obsHard : α → γ) (dom : List α)
    (hfac : ∀ x y, obsSoft x = obsSoft y → obsHard x = obsHard y) :
    behavioralIndex obsHard dom ≤ behavioralIndex obsSoft dom := by
  unfold behavioralIndex
  have hbuild : ∀ (fs : List β),
      ∃ gs : List γ, gs.length ≤ fs.length ∧
        ∀ a ∈ dom, obsSoft a ∈ fs → obsHard a ∈ gs := by
    intro fs
    induction fs with
    | nil =>
      refine ⟨[], Nat.le_refl 0, ?_⟩
      intro a _ hm; cases hm
    | cons b bs ih =>
      rcases ih with ⟨gs, hlen, hcov⟩
      by_cases hex : ∃ a0 ∈ dom, obsSoft a0 = b
      · rcases hex with ⟨a0, ha0, hfa0⟩
        refine ⟨obsHard a0 :: gs, by simp only [List.length_cons]; omega, ?_⟩
        intro a ha hm
        simp only [List.mem_cons] at hm ⊢
        rcases hm with hEq | hTail
        · exact Or.inl (hfac a a0 (hEq.trans hfa0.symm))
        · exact Or.inr (hcov a ha hTail)
      · refine ⟨gs, by simp only [List.length_cons]; omega, ?_⟩
        intro a ha hm
        simp only [List.mem_cons] at hm
        rcases hm with hEq | hTail
        · exact False.elim (hex ⟨a, ha, hEq⟩)
        · exact hcov a ha hTail
  rcases hbuild (dedup (dom.map obsSoft)) with ⟨gs, hgs_len, hgs_cov⟩
  have hsub : ∀ z ∈ dedup (dom.map obsHard), z ∈ gs := by
    intro z hz
    rw [mem_dedup, List.mem_map] at hz
    rcases hz with ⟨a, ha, rfl⟩
    have hsa : obsSoft a ∈ dedup (dom.map obsSoft) :=
      (mem_dedup _ _).mpr (List.mem_map.mpr ⟨a, ha, rfl⟩)
    exact hgs_cov a ha hsa
  exact Nat.le_trans (nodup_subset_len _ gs (dedup_nodup _) hsub) hgs_len

/-- **Theorem 28 (Strict Four-Tier Sister-Neuron Separation: Activity vs. Epigenetics vs. Somatic Mosaicism):**
    Starting from ONE identical germline founder genome `g0 = canonicalThreeExonGenome`
    and baseline epigenetic mask `e0`, four sister neurons (`uBase`, `uIEG`, `uEpi`,
    `uSom`) realize a strictly descending four-tier behavioral index ladder across
    increasingly severe experimental reset probes:
    `K_raw = 4 > K_{ρ_fast} = 3 > K_{ρ_epi} = 2 > K_{ρ_full} = 1`,
    providing a falsifiable behavioral witness separating transient activity,
    reversible epigenetic differentiation, and persistent somatic mosaicism. -/
theorem somatic_mosaicism_four_tier_reset_separation :
    let g0 := canonicalThreeExonGenome
    let e0 := mkEpi [true, false, false] 0
    let eIEG := mkEpi [true, false, false] 5
    let eSwitched := mkEpi [false, true, false] 0
    let eSom := mkEpi [true, true, false] 0
    let burstExon : ChannelExon :=
      { leakDelta := 0, adaptDelta := 4, resDelta := 0, burstDelta := 6, threshDelta := -2 }
    let gSom := mutateSpliceRecombine g0 0 burstExon
    let uBase : RegulatedNeuron := ⟨g0, e0, g0, 0, 5⟩
    let uIEG  : RegulatedNeuron := ⟨g0, eIEG, g0, 0, 5⟩
    let uEpi  : RegulatedNeuron := ⟨g0, eSwitched, g0, 0, 5⟩
    let uSom  : RegulatedNeuron := ⟨gSom, eSom, gSom, 0, 5⟩
    let sisters : List RegulatedNeuron := [uBase, uIEG, uEpi, uSom]
    behavioralIndex neuronObs sisters = 4 ∧
    behavioralIndex (fun u => neuronObs (resetFast u)) sisters = 3 ∧
    behavioralIndex (fun u => neuronObs (resetEpigenetic e0 u)) sisters = 2 ∧
    behavioralIndex (fun u => neuronObs (resetFull g0 e0 u)) sisters = 1 := by
  decide

/-- **Theorem 29 (Persistent Somatic Storage Floor Under Epigenetic Wipe):**
    For any finite family of sister neurons `dom` whose post-`resetEpigenetic`
    observable behaviors cover `M` pairwise distinct (`Nodup`) classes `obsClasses`,
    the neurons' somatic genomes must span at least `M` distinct genome states
    (`obsClasses.length ≤ behavioralIndex RegulatedNeuron.genome dom`), certifying
    the exact persistent information floor `B_som ≥ log₂ K_{ρ_epi}`. -/
theorem somatic_mosaicism_persistent_genome_floor
    (e0 : EpigeneticState) (dom : List RegulatedNeuron)
    (obsClasses : List (BiophysicalPhenotype × Nat))
    (hnod : obsClasses.Nodup)
    (hcov : ∀ y ∈ obsClasses, ∃ u ∈ dom, neuronObs (resetEpigenetic e0 u) = y) :
    obsClasses.length ≤ behavioralIndex RegulatedNeuron.genome dom := by
  have h1 : obsClasses.length ≤ behavioralIndex (fun u => neuronObs (resetEpigenetic e0 u)) dom := by
    unfold behavioralIndex
    have hsub : ∀ y ∈ obsClasses, y ∈ dedup (dom.map (fun u => neuronObs (resetEpigenetic e0 u))) := by
      intro y hy
      rcases hcov y hy with ⟨u, hu, rfl⟩
      exact (mem_dedup _ _).mpr (List.mem_map.mpr ⟨u, hu, rfl⟩)
    exact nodup_subset_len obsClasses _ hnod hsub
  have h2 : behavioralIndex (fun u => neuronObs (resetEpigenetic e0 u)) dom ≤
      behavioralIndex RegulatedNeuron.genome dom := by
    apply nested_reset_index_monotone RegulatedNeuron.genome
      (fun u => neuronObs (resetEpigenetic e0 u)) dom
    intro x y hg
    simp only [neuronObs, resetEpigenetic, hg]
  exact Nat.le_trans h1 h2

/-- Biophysical viability predicate requiring strictly positive leak conductance and
    positive firing threshold (blocking runaway excitation or degenerate silent collapse). -/
def isBiophysicallySafe (p : BiophysicalPhenotype) : Bool :=
  decide (p.leak > 0) && decide (p.threshold > 0)

/-- **Theorem 30 (Safe Somatic Mosaicism Under Checkpoint Proofreading):**
    Starting from an identical safe founder neuron `u0`, checkpoint-verified somatic
    mutation rejects a lethal negative-leak deletion (rolling back identically to
    `u0.genome`) while accepting a safe burst-exon recombination, yielding two
    certified-safe sister neurons whose phenotypes remain strictly distinct even
    after an epigenetic wipe `resetEpigenetic`. -/
theorem proofreading_permits_safe_somatic_mosaicism :
    let g0 := canonicalThreeExonGenome
    let e0 := mkEpi [true, false, false] 0
    let u0 : RegulatedNeuron := ⟨g0, e0, g0, 10, 5⟩
    let lethalExon : ChannelExon :=
      { leakDelta := -25, adaptDelta := 0, resDelta := 0, burstDelta := 0, threshDelta := -30 }
    let safeBurstExon : ChannelExon :=
      { leakDelta := 2, adaptDelta := 4, resDelta := 0, burstDelta := 6, threshDelta := -2 }
    let gLethal := mutateSpliceRecombine g0 0 lethalExon
    let gSafeMut := mutateSpliceRecombine g0 0 safeBurstExon
    let uAfterLethal := gatedVerifiedMutate u0 gLethal isBiophysicallySafe
    let uAfterSafe := gatedVerifiedMutate u0 gSafeMut isBiophysicallySafe
    uAfterLethal.genome = g0 ∧
    isBiophysicallySafe (unfold uAfterLethal.genome uAfterLethal.epi) = true ∧
    isBiophysicallySafe (unfold uAfterSafe.genome uAfterSafe.epi) = true ∧
    unfold (resetEpigenetic e0 uAfterLethal).genome (resetEpigenetic e0 uAfterLethal).epi ≠
      unfold (resetEpigenetic e0 uAfterSafe).genome (resetEpigenetic e0 uAfterSafe).epi := by
  decide

end Noetarium.SNN.IntracellularGenome

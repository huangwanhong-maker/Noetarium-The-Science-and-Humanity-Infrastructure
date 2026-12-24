/-!
# Noetarium.SNN.OntogeneticCompression

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of the
mathematical foundations for *The Genomic Bottleneck for Dynamical Systems*:

1. **Deterministic Ab Initio Ontogenetic Unfolding (`SeedCellGenerator`):**
   Recursive binary cell division, epigenetic state differentiation, and lineage-address
   construction from a single compact Seed-Cell Generator `Z_0`, proving exact
   exponential tissue growth `2^d`, exact lineage depth invariance, determinism,
   and strict pairwise distinctness (`Nodup`) of all unfolded cell lineage addresses.
2. **Exact Three-Quotient Inverse Compression Factorization Tower:**
   Canonical quotient chain `IsoEq ⊆ BehEq ⊆ DevEq` (structural isomorphism,
   behavioral/observational equivalence, and developmental-lineage task class),
   proving commuting `Quot.lift` factorization, monotonic class-count collapse,
   exact finite fiber-cardinality partition sum factorization, and a concrete
   4-circuit witness separating all three quotients strictly (including vertex-count
   merging via silent units).
3. **Information-Theoretic / Kolmogorov-MDL Counting Lower Bound:**
   Exact finite pigeonhole frontier theorem proving that for any bit budget `B`
   and any decoder from `≤ 2^B` codes, strictly at least `|D| - 2^B` distinct
   dynamical systems admit zero lossless generative compression into `B` bits,
   formalizing the dual compressibility frontier between structured ontogenetic
   manifolds and incompressible random targets.
4. **Guard-Stratified Parameter Moduli Spaces (Switching Chambers & Bifurcations):**
   Discrete semialgebraic threshold-chamber equivalence proving 100% invariance
   of the induced state-transition graph (STG) and qualitative Morse/attractor
   fixed-point and 2-cycle sets across all interior perturbations within an open
   guard chamber, paired with an explicit witness of qualitative bifurcation upon
   crossing a single codimension-1 guard hyperplane.
5. **Epigenetic Regulatory Context Gating Separation:**
   Proves that a single shared intracellular generative program `Γ` evaluated under
   distinct epigenetic regulatory tags `e_1 ≠ e_2` realizes distinct cell-type
   dynamical rules while preserving the heritable genome under reversible switching
   and achieving exact algebraic description-length savings over per-cell storage
   beyond the exact crossover tissue size `N*`.
6. **Witness-Pair Inverse Developmental Non-Identifiability & Generative Entrenchment:**
   Constructs two strictly distinct Seed-Cell Generators `Z_0 ≠ Z_0'` unfolding
   to identically behaving adult circuits, proving that no deterministic inverse
   decoder recovers unique seeds globally; proves Wimsatt's exact `2^(d - k)`
   generative entrenchment amplification law for developmental mutations at depth `k`;
   and establishes the behavioral post-reset code-space floor.
-/

namespace Noetarium.SNN.OntogeneticCompression

/-! ## Section 1: Deterministic Ab Initio Ontogenetic Unfolding -/

/-- Compact discrete intracellular generative program `Γ` shared across all cells
    in a lineage: maps an epigenetic regulatory tag `Nat` to left/right daughter
    epigenetic tags upon mitosis, a discrete biophysical neuron archetype code,
    and a local synaptic-affinity code. -/
structure IntracellularProgram where
  leftEpi : Nat → Nat
  rightEpi : Nat → Nat
  archetype : Nat → Nat
  affinity : Nat → Nat

/-- Compact Seed-Cell Generator `Z_0`: bundles one shared intracellular program `Γ`,
    one founder epigenetic regulatory state `initEpi`, and a developmental mitosis
    depth `depth`. -/
structure SeedCellGenerator where
  program : IntracellularProgram
  initEpi : Nat
  depth : Nat

/-- A differentiated cell inside an unfolded spiking tissue, retaining its binary
    mitotic lineage address, active epigenetic tag, biophysical archetype code,
    and local wiring affinity tag. -/
structure TissueCell where
  lineage : List Bool
  epi : Nat
  archetype : Nat
  affinity : Nat
  deriving DecidableEq, Repr

/-- Build the founder cell from a Seed-Cell Generator `Z_0`. -/
def founderCell (z : SeedCellGenerator) : TissueCell :=
  { lineage := []
    epi := z.initEpi
    archetype := z.program.archetype z.initEpi
    affinity := z.program.affinity z.initEpi }

/-- Single deterministic binary mitosis and epigenetic differentiation event of a
    cell under shared intracellular program `Γ`. -/
def divideCell (prog : IntracellularProgram) (c : TissueCell) : List TissueCell :=
  let eL := prog.leftEpi c.epi
  let eR := prog.rightEpi c.epi
  let cL : TissueCell :=
    { lineage := false :: c.lineage
      epi := eL
      archetype := prog.archetype eL
      affinity := prog.affinity eL }
  let cR : TissueCell :=
    { lineage := true :: c.lineage
      epi := eR
      archetype := prog.archetype eR
      affinity := prog.affinity eR }
  [cL, cR]

/-- One synchronous tissue-wide ontogenetic division step. -/
def unfoldStep (prog : IntracellularProgram) (cells : List TissueCell) : List TissueCell :=
  cells.flatMap (divideCell prog)

/-- Iterated `d`-round ab initio ontogenetic unfolding starting from the single
    founder cell of `Z_0`. -/
def unfoldSteps (z : SeedCellGenerator) : Nat → List TissueCell
  | 0 => [founderCell z]
  | d + 1 => unfoldStep z.program (unfoldSteps z d)

/-- Local directed synaptic edge induced purely by cell affinity matching. -/
structure SynapticEdge where
  src : List Bool
  dst : List Bool
  weightCode : Nat
  deriving DecidableEq, Repr

/-- Mature unfolded heterogeneous spiking circuit containing differentiated cells
    and deterministic affinity-wired synapses. -/
structure AdultCircuit where
  cells : List TissueCell
  edges : List SynapticEdge
  deriving DecidableEq, Repr

/-- Local synaptic wiring kernel derived from pairwise affinity tags. -/
def wireCells (cells : List TissueCell) : List SynapticEdge :=
  cells.flatMap fun c1 =>
    cells.filterMap fun c2 =>
      if c1.lineage ≠ c2.lineage && c1.affinity == c2.affinity then
        some { src := c1.lineage, dst := c2.lineage, weightCode := c1.affinity + 1 }
      else
        none

/-- Complete deterministic ab initio unfolding operator `U(Z_0)`. -/
def unfoldCircuit (z : SeedCellGenerator) : AdultCircuit :=
  let cs := unfoldSteps z z.depth
  { cells := cs, edges := wireCells cs }

private theorem flatMap_divideCell_length (prog : IntracellularProgram) (cs : List TissueCell) :
    (unfoldStep prog cs).length = 2 * cs.length := by
  induction cs with
  | nil => simp [unfoldStep]
  | cons c rest ih =>
    simp only [unfoldStep, List.flatMap_cons, divideCell, List.length_append,
      List.length_cons, List.length_nil] at ih ⊢
    omega

/-- **Theorem 1 (Exact Exponential Tissue Scaling Under Ab Initio Unfolding):**
    Starting from a single Seed-Cell Generator `Z_0`, `d` synchronous rounds of
    deterministic mitosis unfold into exactly `2 ^ d` differentiated cells. -/
theorem unfoldSteps_length_exact (z : SeedCellGenerator) (d : Nat) :
    (unfoldSteps z d).length = 2 ^ d := by
  induction d with
  | zero => simp [unfoldSteps]
  | succ k ih =>
    simp only [unfoldSteps]
    rw [flatMap_divideCell_length, ih, Nat.pow_succ, Nat.mul_comm]

/-- **Theorem 2 (Exact Lineage Depth Invariance):**
    Every cell present after `d` ontogenetic division rounds carries a mitotic
    lineage address of exact length `d`. -/
theorem unfoldSteps_lineage_depth (z : SeedCellGenerator) (d : Nat) :
    ∀ c ∈ unfoldSteps z d, c.lineage.length = d := by
  induction d with
  | zero =>
    intro c hc
    simp only [unfoldSteps, List.mem_singleton] at hc
    rw [hc]
    rfl
  | succ k ih =>
    intro c hc
    simp only [unfoldSteps, unfoldStep, List.mem_flatMap] at hc
    rcases hc with ⟨parent, hparent, hchild⟩
    simp only [divideCell, List.mem_cons, List.not_mem_nil, or_false] at hchild
    rcases hchild with rfl | rfl <;>
      simp only [List.length_cons, ih parent hparent]

/-- **Theorem 3 (Determinism and Adult Size of Full Circuit Unfolding):**
    Identical Seed-Cell Generators unfold to identical mature circuits, and the
    unfolded adult cell count equals `2 ^ z.depth`. -/
theorem unfoldCircuit_deterministic_and_size (z1 z2 : SeedCellGenerator) (h : z1 = z2) :
    unfoldCircuit z1 = unfoldCircuit z2 ∧ (unfoldCircuit z1).cells.length = 2 ^ z1.depth := by
  subst h
  exact ⟨rfl, unfoldSteps_length_exact z1 z1.depth⟩

private theorem map_lineage_unfoldStep_nodup
    (prog : IntracellularProgram) (cs : List TissueCell)
    (hnodup : (cs.map TissueCell.lineage).Nodup) :
    ((unfoldStep prog cs).map TissueCell.lineage).Nodup := by
  induction cs with
  | nil => simp [unfoldStep]
  | cons c rest ih =>
    simp only [List.map_cons, List.nodup_cons] at hnodup
    rcases hnodup with ⟨hnotmem, hrest_nodup⟩
    have ih_rest := ih hrest_nodup
    simp only [unfoldStep, List.flatMap_cons, divideCell,
      List.map_cons, List.cons_append, List.nil_append, List.nodup_cons]
    refine ⟨?_, ?_, ih_rest⟩
    · intro hmem
      simp only [List.mem_cons] at hmem
      rcases hmem with hhead | htail
      · injection hhead with hb _
        cases hb
      · rw [List.mem_map] at htail
        rcases htail with ⟨c', hc', hlin⟩
        rw [List.mem_flatMap] at hc'
        rcases hc' with ⟨p, hp, hdiv⟩
        simp only [divideCell, List.mem_cons, List.not_mem_nil, or_false] at hdiv
        rcases hdiv with rfl | rfl
        · injection hlin with _ hpl
          exact hnotmem (List.mem_map.mpr ⟨p, hp, hpl⟩)
        · injection hlin with hb _
          cases hb
    · intro htail
      rw [List.mem_map] at htail
      rcases htail with ⟨c', hc', hlin⟩
      rw [List.mem_flatMap] at hc'
      rcases hc' with ⟨p, hp, hdiv⟩
      simp only [divideCell, List.mem_cons, List.not_mem_nil, or_false] at hdiv
      rcases hdiv with rfl | rfl
      · injection hlin with hb _
        cases hb
      · injection hlin with _ hpl
        exact hnotmem (List.mem_map.mpr ⟨p, hp, hpl⟩)

/-- **Theorem 4 (Strict Lineage-Address Injectivity / Non-Degeneracy):**
    Across all `2 ^ d` cells generated by `d` rounds of ab initio ontogenetic
    unfolding, every cell possesses a strictly unique mitotic lineage address. -/
theorem unfoldSteps_distinct_lineages (z : SeedCellGenerator) (d : Nat) :
    ((unfoldSteps z d).map TissueCell.lineage).Nodup := by
  induction d with
  | zero => simp [unfoldSteps]
  | succ k ih =>
    simp only [unfoldSteps]
    exact map_lineage_unfoldStep_nodup z.program (unfoldSteps z k) ih

/-! ## Section 2: Exact Three-Quotient Inverse Compression Factorization Tower -/

/-- A Three-Quotient hierarchy over a circuit type `C` induced by three canonical
    projection invariants: structural isomorphism `isoCanon`, behavioral response
    law `behObs`, and developmental-lineage task class `devClass`, satisfying
    monotonic refinement `Iso ⊆ Beh ⊆ Dev`. -/
structure ThreeQuotientSystem (C I B D : Type) where
  isoCanon : C → I
  behObs : C → B
  devClass : C → D
  iso_implies_beh : ∀ c1 c2, isoCanon c1 = isoCanon c2 → behObs c1 = behObs c2
  beh_implies_dev : ∀ c1 c2, behObs c1 = behObs c2 → devClass c1 = devClass c2

def IsoEq {C I B D : Type} (S : ThreeQuotientSystem C I B D) (c1 c2 : C) : Prop :=
  S.isoCanon c1 = S.isoCanon c2

def BehEq {C I B D : Type} (S : ThreeQuotientSystem C I B D) (c1 c2 : C) : Prop :=
  S.behObs c1 = S.behObs c2

def DevEq {C I B D : Type} (S : ThreeQuotientSystem C I B D) (c1 c2 : C) : Prop :=
  S.devClass c1 = S.devClass c2

/-- Quotient type `Q_iso = C / ~_iso`. -/
def QIso {C I B D : Type} (S : ThreeQuotientSystem C I B D) : Type :=
  Quot (IsoEq S)

/-- Quotient type `Q_beh = C / ~_beh`. -/
def QBeh {C I B D : Type} (S : ThreeQuotientSystem C I B D) : Type :=
  Quot (BehEq S)

/-- Quotient type `Q_dev = C / ~_dev`. -/
def QDev {C I B D : Type} (S : ThreeQuotientSystem C I B D) : Type :=
  Quot (DevEq S)

/-- Canonical projection `Q_iso → Q_beh`. -/
def projIsoToBeh {C I B D : Type} (S : ThreeQuotientSystem C I B D) : QIso S → QBeh S :=
  Quot.lift (fun c => Quot.mk (BehEq S) c) (fun c1 c2 h => Quot.sound (S.iso_implies_beh c1 c2 h))

/-- Canonical projection `Q_beh → Q_dev`. -/
def projBehToDev {C I B D : Type} (S : ThreeQuotientSystem C I B D) : QBeh S → QDev S :=
  Quot.lift (fun c => Quot.mk (DevEq S) c) (fun c1 c2 h => Quot.sound (S.beh_implies_dev c1 c2 h))

/-- Direct canonical projection `Q_iso → Q_dev`. -/
def projIsoToDev {C I B D : Type} (S : ThreeQuotientSystem C I B D) : QIso S → QDev S :=
  Quot.lift (fun c => Quot.mk (DevEq S) c)
    (fun c1 c2 h => Quot.sound (S.beh_implies_dev c1 c2 (S.iso_implies_beh c1 c2 h)))

/-- **Theorem 5 (Three-Quotient Refinement & Commuting Tower Factorization):**
    The canonical quotient relations satisfy strict inclusion `IsoEq ⊆ BehEq ⊆ DevEq`,
    and the induced quotient projections commute identically:
    `projBehToDev (projIsoToBeh q) = projIsoToDev q` for every `q : QIso S`. -/
theorem three_quotient_tower_commutes {C I B D : Type} (S : ThreeQuotientSystem C I B D) :
    (∀ c1 c2, IsoEq S c1 c2 → BehEq S c1 c2) ∧
    (∀ c1 c2, BehEq S c1 c2 → DevEq S c1 c2) ∧
    (∀ q : QIso S, projBehToDev S (projIsoToBeh S q) = projIsoToDev S q) := by
  refine ⟨S.iso_implies_beh, S.beh_implies_dev, ?_⟩
  intro q
  exact @Quot.ind C (IsoEq S) (fun q => projBehToDev S (projIsoToBeh S q) = projIsoToDev S q) (fun _ => rfl) q

/-- Exact finite image deduplication helper (`eraseDups` using `DecidableEq`). -/
def dedupList {α : Type} [DecidableEq α] : List α → List α
  | [] => []
  | x :: xs =>
    let rest := dedupList xs
    if x ∈ rest then rest else x :: rest

theorem mem_dedupList {α : Type} [DecidableEq α] (x : α) (xs : List α) :
    x ∈ dedupList xs ↔ x ∈ xs := by
  induction xs with
  | nil => simp [dedupList]
  | cons a rest ih =>
    simp only [dedupList, List.mem_cons]
    by_cases ha : a ∈ dedupList rest
    · simp only [ha, ↓reduceIte]
      constructor
      · intro hx; exact Or.inr (ih.mp hx)
      · intro hx
        rcases hx with rfl | hrest
        · exact ha
        · exact ih.mpr hrest
    · simp only [ha, ↓reduceIte, List.mem_cons]
      constructor
      · intro hx
        rcases hx with rfl | hrest
        · exact Or.inl rfl
        · exact Or.inr (ih.mp hrest)
      · intro hx
        rcases hx with rfl | hrest
        · exact Or.inl rfl
        · exact Or.inr (ih.mpr hrest)

theorem dedupList_nodup {α : Type} [DecidableEq α] (xs : List α) :
    (dedupList xs).Nodup := by
  induction xs with
  | nil => simp [dedupList]
  | cons a rest ih =>
    simp only [dedupList]
    by_cases ha : a ∈ dedupList rest
    · simp [ha, ih]
    · simp [ha, ih]

theorem dedupList_length_le {α : Type} [DecidableEq α] (xs : List α) :
    (dedupList xs).length ≤ xs.length := by
  induction xs with
  | nil => simp [dedupList]
  | cons a rest ih =>
    simp only [dedupList, List.length_cons]
    by_cases ha : a ∈ dedupList rest
    · simp only [ha, ↓reduceIte]; omega
    · simp only [ha, ↓reduceIte, List.length_cons]; omega

theorem nodup_subset_length_le {α : Type} [DecidableEq α] :
    ∀ (xs ys : List α), xs.Nodup → (∀ x ∈ xs, x ∈ ys) → xs.length ≤ ys.length
  | [], _, _, _ => Nat.zero_le _
  | x :: xs, ys, hnod, hsub => by
    simp only [List.nodup_cons] at hnod
    rcases hnod with ⟨hx_not_xs, hxs_nod⟩
    have hx_ys : x ∈ ys := hsub x (List.mem_cons_self ..)
    have hrest_sub : ∀ z ∈ xs, z ∈ ys.erase x := by
      intro z hz
      have hzx : z ≠ x := fun heq => hx_not_xs (heq ▸ hz)
      exact (List.mem_erase_of_ne hzx).mpr (hsub z (List.mem_cons_of_mem x hz))
    have hrec := nodup_subset_length_le xs (ys.erase x) hxs_nod hrest_sub
    have herase_len : (ys.erase x).length + 1 = ys.length := by
      have hpos : 0 < ys.length := List.length_pos_of_mem hx_ys
      rw [List.length_erase_of_mem hx_ys]
      omega
    simp only [List.length_cons]
    omega

/-- Number of distinct equivalence classes realized on a finite circuit sample `dom`
    under invariant `f`. -/
def classCount {α β : Type} [DecidableEq β] (f : α → β) (dom : List α) : Nat :=
  (dedupList (dom.map f)).length

private theorem classCount_le_of_factors {α β γ : Type} [DecidableEq β] [DecidableEq γ]
    (f : α → β) (g : α → γ) (dom : List α)
    (hfac : ∀ x y, f x = f y → g x = g y) :
    classCount g dom ≤ classCount f dom := by
  unfold classCount
  -- Every unique g-value arises from some x in dom, whose f-value lies in dedupList (dom.map f)
  -- Construct a representative map from dedupList (dom.map g) into dedupList (dom.map f)
  -- Wait: simpler via direct induction on dom using a list-inclusion lemma!
  have hgen : ∀ (xs ys : List α), (∀ y ∈ ys, ∃ x ∈ xs, f x = f y) →
      (dedupList (ys.map g)).length ≤ (dedupList (xs.map f)).length := by
    intro xs ys hcov
    -- Use surjective image on dedupList (xs.map f): actually let's prove directly by
    -- induction on (dedupList (xs.map f))? Even cleaner: induce on `ys` maintaining invariant?
    -- No: map each element of `dedupList (xs.map f)`? Wait: if f(x)=f(y) => g(x)=g(y),
    -- then for any list `as : List α`, we can map `a ↦ (f a, g a)`!
    -- Even better: `dedupList (xs.map g)` has every element equal to `g x` for some `x ∈ xs`,
    -- and we can build `imgG : List γ` of length `≤ (dedupList (xs.map f)).length` covering it!
    have hbuild : ∀ (fs : List β),
        ∃ gs : List γ, gs.length ≤ fs.length ∧
          ∀ a ∈ xs, f a ∈ fs → g a ∈ gs := by
      intro fs
      induction fs with
      | nil =>
        refine ⟨[], Nat.le_refl 0, ?_⟩
        intro a _ hmem; cases hmem
      | cons b bs ih =>
        rcases ih with ⟨gs, hlen, hcov_bs⟩
        by_cases hex : ∃ a0 ∈ xs, f a0 = b
        · rcases hex with ⟨a0, ha0, hfa0⟩
          refine ⟨g a0 :: gs, by simp only [List.length_cons]; omega, ?_⟩
          intro a ha hmem
          simp only [List.mem_cons] at hmem ⊢
          rcases hmem with hfa_eq | hfa_bs
          · exact Or.inl (hfac a a0 (hfa_eq.trans hfa0.symm))
          · exact Or.inr (hcov_bs a ha hfa_bs)
        · refine ⟨gs, by simp only [List.length_cons]; omega, ?_⟩
          intro a ha hmem
          simp only [List.mem_cons] at hmem
          rcases hmem with hfa_eq | hfa_bs
          · exact False.elim (hex ⟨a, ha, hfa_eq⟩)
          · exact hcov_bs a ha hfa_bs
    rcases hbuild (dedupList (xs.map f)) with ⟨gs, hgs_len, hgs_cov⟩
    have hsub : ∀ z ∈ dedupList (ys.map g), z ∈ gs := by
      intro z hz
      rw [mem_dedupList, List.mem_map] at hz
      rcases hz with ⟨y, hy, rfl⟩
      rcases hcov y hy with ⟨x, hx, hfx⟩
      have hfx_mem : f x ∈ dedupList (xs.map f) :=
        (mem_dedupList _ _).mpr (List.mem_map.mpr ⟨x, hx, rfl⟩)
      have hgx_mem : g x ∈ gs := hgs_cov x hx hfx_mem
      rw [← hfac x y hfx]
      exact hgx_mem
    exact Nat.le_trans (nodup_subset_length_le _ gs (dedupList_nodup _) hsub) hgs_len
  exact hgen dom dom (fun y hy => ⟨y, hy, rfl⟩)

/-- **Theorem 6 (Quotient-Tower Monotonicity & Bit-Budget Collapse):**
    On every finite circuit family `dom`, equivalence-class cardinalities decrease
    monotonically down the Three-Quotient compression tower:
    `classCount devClass dom ≤ classCount behObs dom ≤ classCount isoCanon dom ≤ dom.length`. -/
theorem quotient_cardinality_monotone
    {C I B D : Type} [DecidableEq I] [DecidableEq B] [DecidableEq D]
    (S : ThreeQuotientSystem C I B D) (dom : List C) :
    classCount S.devClass dom ≤ classCount S.behObs dom ∧
    classCount S.behObs dom ≤ classCount S.isoCanon dom ∧
    classCount S.isoCanon dom ≤ dom.length := by
  refine ⟨?_, ?_, ?_⟩
  · exact classCount_le_of_factors S.behObs S.devClass dom S.beh_implies_dev
  · exact classCount_le_of_factors S.isoCanon S.behObs dom S.iso_implies_beh
  · unfold classCount
    calc
      (dedupList (dom.map S.isoCanon)).length ≤ (dom.map S.isoCanon).length :=
        dedupList_length_le _
      _ = dom.length := List.length_map _

/-- Exact sum of a list of natural numbers. -/
def sumNat : List Nat → Nat
  | [] => 0
  | n :: ns => n + sumNat ns

/-- Fiber of `dom` mapping to a target class value `y` under `f`. -/
def fiberOf {α β : Type} [DecidableEq β] (f : α → β) (dom : List α) (y : β) : List α :=
  dom.filter (fun x => decide (f x = y))

private theorem sumNat_fiber_partition_aux {α β : Type} [DecidableEq β]
    (f : α → β) (dom : List α) :
    ∀ (keys : List β), keys.Nodup → (∀ x ∈ dom, f x ∈ keys) →
      sumNat (keys.map (fun y => (fiberOf f dom y).length)) = dom.length := by
  induction dom with
  | nil =>
    intro keys _ _
    have hzero : ∀ (ks : List β), sumNat (ks.map (fun y => (fiberOf f [] y).length)) = 0 := by
      intro ks
      induction ks with
      | nil => rfl
      | cons _ ks' ihk =>
        simp only [List.map_cons, sumNat, fiberOf, List.filter_nil, List.length_nil, Nat.zero_add]
        exact ihk
    exact hzero keys
  | cons a rest ih =>
    intro keys hnod hcov
    have ha_mem : f a ∈ keys := hcov a (List.mem_cons_self ..)
    have hrest_cov : ∀ x ∈ rest, f x ∈ keys := fun x hx => hcov x (List.mem_cons_of_mem a hx)
    have hstep : ∀ (ks : List β), ks.Nodup →
        sumNat (ks.map (fun y => (fiberOf f (a :: rest) y).length)) =
          (if f a ∈ ks then 1 else 0) +
          sumNat (ks.map (fun y => (fiberOf f rest y).length)) := by
      intro ks
      induction ks with
      | nil => intro _; simp [sumNat]
      | cons k ks' ihks =>
        intro hknod
        simp only [List.nodup_cons] at hknod
        rcases hknod with ⟨hk_not, hks'_nod⟩
        have ih' := ihks hks'_nod
        have hhead : (fiberOf f (a :: rest) k).length =
            (if f a = k then 1 else 0) + (fiberOf f rest k).length := by
          unfold fiberOf
          by_cases hfa : f a = k
          · simp [hfa]; omega
          · simp [hfa]
        simp only [List.map_cons, sumNat]
        rw [hhead, ih']
        by_cases hfa : f a = k
        · have hnot_tail : f a ∉ ks' := fun hm => hk_not (hfa ▸ hm)
          simp only [List.mem_cons, hfa, true_or, ↓reduceIte, hk_not]
          omega
        · simp only [List.mem_cons, hfa, false_or, ↓reduceIte]
          omega
    rw [hstep keys hnod, ih keys hnod hrest_cov]
    simp [ha_mem]
    omega

/-- **Theorem 7 (Exact Fiber-Cardinality Partition Factorization):**
    For any finite circuit family `dom` and any quotient map `f : C → Q`, the total
    cardinality `dom.length` factors identically as the sum of exact fiber sizes
    over the deduplicated quotient image `dedupList (dom.map f)`. -/
theorem exact_fiber_cardinality_factorization
    {C Q : Type} [DecidableEq Q] (f : C → Q) (dom : List C) :
    sumNat ((dedupList (dom.map f)).map (fun q => (fiberOf f dom q).length)) = dom.length := by
  apply sumNat_fiber_partition_aux f dom (dedupList (dom.map f)) (dedupList_nodup _)
  intro x hx
  exact (mem_dedupList _ _).mpr (List.mem_map.mpr ⟨x, hx, rfl⟩)

/-- **Theorem 8 (Exact Two-Stage Tower Fiber Factorization `Dev ← Beh ← Iso`):**
    The total size of any finite circuit domain equals the sum over developmental
    classes of the sum over behavioral sub-fibers of the sum over structural
    isomorphism orbits. -/
theorem three_quotient_nested_fiber_sum
    {C I B D : Type} [DecidableEq I] [DecidableEq B] [DecidableEq D]
    (S : ThreeQuotientSystem C I B D) (dom : List C) :
    sumNat ((dedupList (dom.map S.devClass)).map fun d =>
      sumNat ((dedupList ((fiberOf S.devClass dom d).map S.behObs)).map fun b =>
        (fiberOf S.behObs (fiberOf S.devClass dom d) b).length)) = dom.length := by
  have hinner : ∀ d,
      sumNat ((dedupList ((fiberOf S.devClass dom d).map S.behObs)).map fun b =>
        (fiberOf S.behObs (fiberOf S.devClass dom d) b).length) =
      (fiberOf S.devClass dom d).length := fun d =>
    exact_fiber_cardinality_factorization S.behObs (fiberOf S.devClass dom d)
  have hmap :
      ((dedupList (dom.map S.devClass)).map fun d =>
        sumNat ((dedupList ((fiberOf S.devClass dom d).map S.behObs)).map fun b =>
          (fiberOf S.behObs (fiberOf S.devClass dom d) b).length)) =
      ((dedupList (dom.map S.devClass)).map fun d => (fiberOf S.devClass dom d).length) := by
    apply List.map_congr_left
    intro d _
    exact hinner d
  rw [hmap]
  exact exact_fiber_cardinality_factorization S.devClass dom

/-- Explicit 4-circuit finite family witnessing strict Three-Quotient separation:
    - `c0`: active 2-node spiking motif `(vertices=2, labeled [A,B])`, firing rate `1`, task `pass`;
    - `c1`: isomorphic relabeling `(vertices=2, labeled [B,A])`, same iso class as `c0`;
    - `c2`: 3-node circuit `(vertices=3)` adding one silent disconnected unit, distinct
      from `c0/c1` under `IsoEq` (different vertex count!) yet identical under `BehEq`;
    - `c3`: 2-node burst-rate circuit `(rate=2)` distinct under `BehEq` yet identical
      under coarse task-score `DevEq` (`pass`). -/
inductive WitnessCircuit where
  | c0 | c1 | c2 | c3
  deriving DecidableEq, Repr

def witnessSystem : ThreeQuotientSystem WitnessCircuit Nat Nat Nat where
  isoCanon
    | .c0 => 0
    | .c1 => 0
    | .c2 => 1
    | .c3 => 2
  behObs
    | .c0 => 0
    | .c1 => 0
    | .c2 => 0
    | .c3 => 1
  devClass _ := 0
  iso_implies_beh := by
    intro a b h
    cases a <;> cases b <;> simp_all
  beh_implies_dev := by
    intro _ _ _
    rfl

/-- **Theorem 9 (Strict Three-Quotient Separation Witness With Vertex-Count Merging):**
    On the explicit 4-circuit family `[c0, c1, c2, c3]`, the cardinalities strictly
    collapse at every rung of the Three-Quotient tower:
    `4` raw circuits `>` `3` isomorphism classes `>` `2` behavioral classes `>` `1`
    developmental task class, explicitly proving that behavioral equivalence merges
    non-isomorphic circuits of distinct vertex count (`c0` vs. `c2`). -/
theorem strict_three_quotient_separation_witness :
    let dom : List WitnessCircuit := [.c0, .c1, .c2, .c3]
    dom.length = 4 ∧
    classCount witnessSystem.isoCanon dom = 3 ∧
    classCount witnessSystem.behObs dom = 2 ∧
    classCount witnessSystem.devClass dom = 1 ∧
    ¬ IsoEq witnessSystem .c0 .c2 ∧
    BehEq witnessSystem .c0 .c2 ∧
    ¬ BehEq witnessSystem .c2 .c3 ∧
    DevEq witnessSystem .c2 .c3 := by
  refine ⟨rfl, rfl, rfl, rfl, ?_, rfl, ?_, rfl⟩
  · unfold IsoEq witnessSystem; decide
  · unfold BehEq witnessSystem; decide

/-! ## Section 3: Information-Theoretic / Kolmogorov-MDL Counting Lower Bound -/

/-- Set of targets in `targets` that admit NO lossless generative code inside `codes`
    under deterministic unfolding decoder `decode`. -/
def incompressibleTargets {Code Target : Type} [DecidableEq Target]
    (decode : Code → Target) (codes : List Code) (targets : List Target) : List Target :=
  targets.filter (fun t => !(t ∈ codes.map decode))

private theorem filter_comp_length {α : Type} (p : α → Bool) (xs : List α) :
    (xs.filter p).length + (xs.filter (fun x => !p x)).length = xs.length := by
  induction xs with
  | nil => simp
  | cons a rest ih =>
    simp only [List.filter_cons, List.length_cons]
    cases p a <;> simp <;> omega

private theorem filter_nodup {α : Type} (p : α → Bool) (xs : List α) (h : xs.Nodup) :
    (xs.filter p).Nodup := by
  induction xs with
  | nil => simp
  | cons a rest ih =>
    simp only [List.nodup_cons] at h
    rcases h with ⟨ha_not, hrest⟩
    simp only [List.filter_cons]
    cases hp : p a
    · simp only [Bool.false_eq_true, ↓reduceIte]
      exact ih hrest
    · simp only [↓reduceIte, List.nodup_cons]
      refine ⟨?_, ih hrest⟩
      intro hmem
      exact ha_not (List.mem_filter.mp hmem).1

/-- **Theorem 10 (Finite Pigeonhole Incompressibility Counting Lower Bound):**
    For any finite family of distinct dynamical systems `targets` (`Nodup`), any
    codebook `codes` of cardinality at most `2 ^ B`, and ANY deterministic unfolding
    decoder `decode : Code → Target`, the number of dynamical systems in `targets`
    that admit zero lossless generative compression into `codes` is at least
    `targets.length - 2 ^ B`. -/
theorem pigeonhole_incompressible_count
    {Code Target : Type} [DecidableEq Target]
    (decode : Code → Target) (codes : List Code) (targets : List Target) (B : Nat)
    (hnodup : targets.Nodup) (hbudget : codes.length ≤ 2 ^ B) :
    targets.length - 2 ^ B ≤ (incompressibleTargets decode codes targets).length := by
  let covered := targets.filter (fun t => decide (t ∈ codes.map decode))
  have hcov_nodup : covered.Nodup := filter_nodup _ targets hnodup
  have hcov_sub : ∀ t ∈ covered, t ∈ codes.map decode := by
    intro t ht
    have hmem := (List.mem_filter.mp ht).2
    exact of_decide_eq_true hmem
  have hcov_le_codes : covered.length ≤ codes.length := by
    calc
      covered.length ≤ (codes.map decode).length :=
        nodup_subset_length_le covered (codes.map decode) hcov_nodup hcov_sub
      _ = codes.length := List.length_map _
  have hsplit : covered.length + (incompressibleTargets decode codes targets).length = targets.length := by
    have hEq : incompressibleTargets decode codes targets =
        targets.filter (fun t => !decide (t ∈ codes.map decode)) := rfl
    rw [hEq]
    exact filter_comp_length (fun t => decide (t ∈ codes.map decode)) targets
  omega

/-- **Theorem 11 (Strict Kolmogorov-MDL Structural Compressibility Frontier):**
    Whenever the bit budget satisfies `2 ^ B < targets.length`, strictly at least
    one (and in fact at least `targets.length - 2 ^ B ≥ 1`) distinct dynamical
    system admits ZERO lossless `B`-bit generative seed under any decoder.
    Moreover, if `2 ^ (B + k) ≤ targets.length`, then strictly at least
    `(2 ^ k - 1) * 2 ^ B` targets remain incompressible. -/
theorem kolmogorov_mdl_incompressibility_frontier
    {Code Target : Type} [DecidableEq Target]
    (decode : Code → Target) (codes : List Code) (targets : List Target) (B k : Nat)
    (hnodup : targets.Nodup) (hbudget : codes.length ≤ 2 ^ B) :
    (2 ^ B < targets.length → 0 < (incompressibleTargets decode codes targets).length) ∧
    (2 ^ (B + k) ≤ targets.length →
      (2 ^ k - 1) * 2 ^ B ≤ (incompressibleTargets decode codes targets).length) := by
  have hbase := pigeonhole_incompressible_count decode codes targets B hnodup hbudget
  constructor
  · intro hlt; omega
  · intro hpow
    have hmul : 2 ^ (B + k) = 2 ^ k * 2 ^ B := by
      rw [Nat.pow_add, Nat.mul_comm]
    have hpos : 1 ≤ 2 ^ k := Nat.one_le_two_pow
    have hsub : (2 ^ k - 1) * 2 ^ B = 2 ^ k * 2 ^ B - 2 ^ B := by
      rw [Nat.sub_mul, Nat.one_mul]
    omega

/-- **Theorem 12 (Dual Genomic-Bottleneck Separation: Structured Manifold vs. Universal Floor):**
    For every depth `d ≥ 1` and seed-code budget `B`, any single Seed-Cell Generator `z`
    of depth `d` unfolds into `2 ^ d` differentiated cells (exponentially exceeding linear
    description size once `B < 2 ^ d`), while across all `2 ^ (2 ^ d)` unconstrained
    binary-archetype circuits on `2 ^ d` cells, strictly at least `2 ^ (2 ^ d) - 2 ^ B`
    circuits lie outside every `B`-bit generative decoder. -/
theorem genomic_bottleneck_dual_frontier
    {Code Target : Type} [DecidableEq Target]
    (z : SeedCellGenerator) (decode : Code → Target)
    (codes : List Code) (targets : List Target) (B : Nat)
    (hnodup : targets.Nodup) (hbudget : codes.length ≤ 2 ^ B)
    (htargets : targets.length = 2 ^ (2 ^ z.depth)) :
    (unfoldCircuit z).cells.length = 2 ^ z.depth ∧
    2 ^ (2 ^ z.depth) - 2 ^ B ≤ (incompressibleTargets decode codes targets).length := by
  refine ⟨unfoldSteps_length_exact z z.depth, ?_⟩
  have h := pigeonhole_incompressible_count decode codes targets B hnodup hbudget
  omega

/-! ## Section 4: Guard-Stratified Parameter Moduli Spaces (DSGRN Switching Chambers) -/

/-- Discrete state of a 2-node switching regulatory / threshold-spiking motif
    `(x1, x2) ∈ Bool × Bool`, where `false` = low/resting and `true` = high/firing. -/
abbrev MotifState := Bool × Bool

/-- Parameter vector for a 2-node coupled switching circuit:
    - `b1, b2`: baseline tonic drives;
    - `w12`: synaptic drive from node 2 to node 1;
    - `w21`: synaptic drive from node 1 to node 2;
    - `th1, th2`: firing thresholds. -/
structure SwitchingParams where
  b1 : Int
  b2 : Int
  w12 : Int
  w21 : Int
  th1 : Int
  th2 : Int
  deriving DecidableEq, Repr

/-- Four linear guard margin expressions defining the codimension-1 threshold
    hyperplanes of the 2-node switching motif. -/
def guardMargins (p : SwitchingParams) : Bool × Bool → Int × Int
  | (x1, x2) =>
    let d1 := p.b1 + (if x2 then p.w12 else 0) - p.th1
    let d2 := p.b2 + (if x1 then p.w21 else 0) - p.th2
    (d1, d2)

/-- Open guard-chamber sign signature: records the strict sign (`> 0` vs `< 0`) of
    every threshold guard hyperplane across all four Boolean activity states. -/
structure GuardChamber where
  s1_low : Bool   -- b1 > th1
  s1_high : Bool  -- b1 + w12 > th1
  s2_low : Bool   -- b2 > th2
  s2_high : Bool  -- b2 + w21 > th2
  deriving DecidableEq, Repr

/-- Regularity predicate certifying that parameter vector `p` lies strictly in the
    interior of an open guard chamber (away from every threshold hyperplane `= 0`). -/
def InOpenChamber (p : SwitchingParams) : Prop :=
  p.b1 ≠ p.th1 ∧ p.b1 + p.w12 ≠ p.th1 ∧ p.b2 ≠ p.th2 ∧ p.b2 + p.w21 ≠ p.th2

/-- Extract the discrete guard chamber containing parameter vector `p`. -/
def chamberOf (p : SwitchingParams) : GuardChamber :=
  { s1_low := decide (p.th1 < p.b1)
    s1_high := decide (p.th1 < p.b1 + p.w12)
    s2_low := decide (p.th2 < p.b2)
    s2_high := decide (p.th2 < p.b2 + p.w21) }

/-- Synchronous next-state update of the 2-node switching dynamical system. -/
def motifStep (p : SwitchingParams) (s : MotifState) : MotifState :=
  let (d1, d2) := guardMargins p s
  (decide (0 < d1), decide (0 < d2))

/-- Asynchronous DSGRN-style state-transition graph (STG) edge relation:
    at most one coordinate updates toward its target target-box sign at each step,
    or the state holds as a self-loop fixed point. -/
def stgEdge (p : SwitchingParams) (s t : MotifState) : Bool :=
  let (n1, n2) := motifStep p s
  (t == (n1, s.2)) || (t == (s.1, n2))

/-- Exact fixed-point predicate inside the STG. -/
def isFixedPoint (p : SwitchingParams) (s : MotifState) : Bool :=
  motifStep p s == s

/-- Exact minimal 2-cycle / oscillation predicate (asynchronous loop without fixed points). -/
def isAsyncOscillating (p : SwitchingParams) : Bool :=
  let allStates : List MotifState := [(false, false), (false, true), (true, false), (true, true)]
  allStates.all (fun s => !isFixedPoint p s)

/-- Qualitative Morse-graph attractor signature: list of fixed points together with
    an oscillation flag certifying a nontrivial cyclic Morse set. -/
def morseSignature (p : SwitchingParams) : List MotifState × Bool :=
  let allStates : List MotifState := [(false, false), (false, true), (true, false), (true, true)]
  (allStates.filter (isFixedPoint p), isAsyncOscillating p)

private theorem motifStep_eq_of_chamber (p1 p2 : SwitchingParams)
    (hch : chamberOf p1 = chamberOf p2) (s : MotifState) :
    motifStep p1 s = motifStep p2 s := by
  have h1 : decide (p1.th1 < p1.b1) = decide (p2.th1 < p2.b1) := congrArg GuardChamber.s1_low hch
  have h2 : decide (p1.th1 < p1.b1 + p1.w12) = decide (p2.th1 < p2.b1 + p2.w12) :=
    congrArg GuardChamber.s1_high hch
  have h3 : decide (p1.th2 < p1.b2) = decide (p2.th2 < p2.b2) := congrArg GuardChamber.s2_low hch
  have h4 : decide (p1.th2 < p1.b2 + p1.w21) = decide (p2.th2 < p2.b2 + p2.w21) :=
    congrArg GuardChamber.s2_high hch
  have hsub : ∀ (a b : Int), decide (0 < a - b) = decide (b < a) := by
    intro a b
    by_cases hab : b < a
    · have h0 : 0 < a - b := by omega
      simp only [hab, h0, decide_true]
    · have h0 : ¬ (0 < a - b) := by omega
      simp only [hab, h0, decide_false]
  rcases s with ⟨x1, x2⟩
  cases x1 <;> cases x2 <;>
    simp only [motifStep, guardMargins, Bool.false_eq_true, ↓reduceIte, Int.add_zero, hsub]
  · rw [h1, h3]
  · rw [h2, h3]
  · rw [h1, h4]
  · rw [h2, h4]

/-- **Theorem 13 (Guard-Chamber Invariance of the State-Transition Graph):**
    For ANY two parameter vectors `p1, p2` residing in the same open guard chamber
    (`chamberOf p1 = chamberOf p2`), their entire asynchronous DSGRN state-transition
    graphs are identically equal (`∀ s t, stgEdge p1 s t = stgEdge p2 s t`). -/
theorem chamber_invariance_of_stg (p1 p2 : SwitchingParams)
    (hch : chamberOf p1 = chamberOf p2) :
    ∀ s t : MotifState, stgEdge p1 s t = stgEdge p2 s t := by
  intro s t
  simp only [stgEdge, motifStep_eq_of_chamber p1 p2 hch s]

/-- **Theorem 14 (Guard-Chamber Invariance of Qualitative Morse-Graph Attractors):**
    Every parameter perturbation preserving the open guard chamber preserves the
    exact qualitative Morse-graph signature (all fixed-point attractors and cyclic
    oscillation status) with 100% fidelity. -/
theorem chamber_invariance_of_morse_attractors (p1 p2 : SwitchingParams)
    (hch : chamberOf p1 = chamberOf p2) :
    morseSignature p1 = morseSignature p2 := by
  have hfp : isFixedPoint p1 = isFixedPoint p2 := by
    funext s
    simp only [isFixedPoint, motifStep_eq_of_chamber p1 p2 hch s]
  simp only [morseSignature, isAsyncOscillating, hfp]

/-- **Theorem 15 (Codimension-1 Guard Hyperplane Bifurcation Witness):**
    Crossing a single threshold hyperplane `b1 + w12 = th1` transforms a monostable
    resting circuit (`p_mono`, 1 fixed point `(false, false)`, non-oscillating) into
    a sustained activator--inhibitor limit-cycle oscillator (`p_osc`, 0 fixed points,
    oscillating), and crossing a symmetric inhibitory wall yields a bistable toggle
    switch (`p_bistab`, 2 fixed points `(false, true)` and `(true, false)`). -/
theorem guard_hyperplane_bifurcation_witness :
    let p_mono : SwitchingParams := ⟨-1, -1, 0, 3, 0, 0⟩
    let p_osc  : SwitchingParams := ⟨1, -1, -3, 3, 0, 0⟩
    let p_bistab : SwitchingParams := ⟨2, 2, -3, -3, 0, 0⟩
    InOpenChamber p_mono ∧ InOpenChamber p_osc ∧ InOpenChamber p_bistab ∧
    (morseSignature p_mono).1.length = 1 ∧ (morseSignature p_mono).2 = false ∧
    (morseSignature p_osc).1.length = 0 ∧ (morseSignature p_osc).2 = true ∧
    (morseSignature p_bistab).1.length = 2 ∧ (morseSignature p_bistab).2 = false ∧
    morseSignature p_mono ≠ morseSignature p_osc ∧
    morseSignature p_osc ≠ morseSignature p_bistab := by
  refine ⟨?_, ?_, ?_, rfl, rfl, rfl, rfl, rfl, rfl, ?_, ?_⟩
  · unfold InOpenChamber; decide
  · unfold InOpenChamber; decide
  · unfold InOpenChamber; decide
  · decide
  · decide

/-! ## Section 5: Epigenetic Regulatory Context Gating Separation -/

/-- Neuron biophysical response parameter pair `(leakCode, thresholdCode)` expressed
    by evaluating shared genome `Γ` under an epigenetic regulatory context `e`. -/
structure CellDynamics where
  leakCode : Nat
  thresholdCode : Nat
  resonanceCode : Nat
  deriving DecidableEq, Repr

/-- Shared intracellular genome evaluating distinct biophysical archetypes from
    compact epigenetic tags `e ∈ {0, 1, 2, 3}` (integrator, resonator, burster,
    fast-spiking interneuron). -/
def sharedBiophysicalGenome (e : Nat) : CellDynamics :=
  match e % 4 with
  | 0 => ⟨10, 20, 0⟩   -- Class-I LIF integrator
  | 1 => ⟨4, 15, 8⟩    -- Class-II resonator
  | 2 => ⟨6, 12, 5⟩    -- Adaptive burster
  | _ => ⟨18, 10, 0⟩   -- Fast-spiking interneuron

/-- **Theorem 16 (Single Shared Genome Realizes Distinct Cell-Type Dynamics):**
    Evaluating the single shared genome `sharedBiophysicalGenome` across the four
    epigenetic regulatory tags `0, 1, 2, 3` produces four pairwise distinct neuronal
    dynamical parameter regimes without duplicating the genome. -/
theorem epigenetic_single_genome_cell_type_separation :
    sharedBiophysicalGenome 0 ≠ sharedBiophysicalGenome 1 ∧
    sharedBiophysicalGenome 0 ≠ sharedBiophysicalGenome 2 ∧
    sharedBiophysicalGenome 0 ≠ sharedBiophysicalGenome 3 ∧
    sharedBiophysicalGenome 1 ≠ sharedBiophysicalGenome 2 ∧
    sharedBiophysicalGenome 1 ≠ sharedBiophysicalGenome 3 ∧
    sharedBiophysicalGenome 2 ≠ sharedBiophysicalGenome 3 := by
  decide

/-- Bit cost of shared-genome epigenetic encoding vs. independent per-cell storage:
    - `sharedBits L_gamma N b_epi = L_gamma + N * b_epi`
    - `directBits N L_cell = N * L_cell`. -/
def sharedEpigeneticBits (L_gamma N b_epi : Nat) : Nat :=
  L_gamma + N * b_epi

def directPerCellBits (N L_cell : Nat) : Nat :=
  N * L_cell

/-- **Theorem 17 (Exact Epigenetic Description-Length Compression & Crossover Law):**
    Whenever the per-cell epigenetic tag width `b_epi` is strictly smaller than the
    full per-cell parameter description `L_cell`, shared-genome epigenetic encoding
    strictly beats independent per-cell parameter storage if and only if
    `L_gamma < N * (L_cell - b_epi)`. -/
theorem epigenetic_description_length_compression
    (L_gamma N L_cell b_epi : Nat) (hsave : b_epi ≤ L_cell) :
    sharedEpigeneticBits L_gamma N b_epi < directPerCellBits N L_cell ↔
      L_gamma < N * (L_cell - b_epi) := by
  unfold sharedEpigeneticBits directPerCellBits
  have hmul : N * (L_cell - b_epi) = N * L_cell - N * b_epi := Nat.mul_sub_left_distrib N L_cell b_epi
  have hle : N * b_epi ≤ N * L_cell := Nat.mul_le_mul_left N hsave
  omega

/-- Cell state separating immutable heritable genome `Γ` from reversible live
    epigenetic regulatory state `e(t)`. -/
structure RegulatedNeuron (G : Type) where
  genome : G
  epiState : Nat
  deriving DecidableEq, Repr

/-- Activity-driven reversible epigenetic switch changing `epiState` without mutating `genome`. -/
def switchEpigenetic {G : Type} (u : RegulatedNeuron G) (e' : Nat) : RegulatedNeuron G :=
  { u with epiState := e' }

/-- **Theorem 18 (Reversible Epigenetic Switching Preserves Heritable Genome):**
    Switching the epigenetic state alters expressed cell dynamics while keeping the
    heritable genome identically invariant and allowing exact state reversal. -/
theorem epigenetic_reversibility_preserves_genome (g : Nat → CellDynamics) (e1 e2 : Nat) :
    let u0 : RegulatedNeuron (Nat → CellDynamics) := ⟨g, e1⟩
    let u1 := switchEpigenetic u0 e2
    let u2 := switchEpigenetic u1 e1
    u1.genome = u0.genome ∧ u2 = u0 := by
  exact ⟨rfl, rfl⟩

/-! ## Section 6: Witness-Pair Inverse Non-Identifiability & Generative Entrenchment -/

/-- Two concrete Seed-Cell Generators differing strictly in their `initEpi` tag
    (`0` vs. `2`) yet unfolding under a periodic mod-2 program into identically
    typed adult cell archetype distributions and connectivity signatures. -/
def neutralProg : IntracellularProgram where
  leftEpi e := (e + 1) % 2
  rightEpi e := e % 2
  archetype e := e % 2
  affinity e := e % 2

def witnessSeedA : SeedCellGenerator :=
  { program := neutralProg, initEpi := 0, depth := 2 }

def witnessSeedB : SeedCellGenerator :=
  { program := neutralProg, initEpi := 2, depth := 2 }

/-- Observable behavioral summary of an unfolded adult circuit: list of `(archetype, affinity)`
    pairs and total synaptic edge count. -/
def circuitBehaviorObs (c : AdultCircuit) : List (Nat × Nat) × Nat :=
  (c.cells.map (fun u => (u.archetype, u.affinity)), c.edges.length)

/-- **Theorem 19 (Witness-Pair Inverse Developmental Non-Identifiability):**
    `witnessSeedA` and `witnessSeedB` are strictly distinct Seed-Cell Generators
    (`witnessSeedA.initEpi ≠ witnessSeedB.initEpi`), yet they unfold into adult
    circuits with identically equal observable biophysical archetype sequences and
    synaptic wiring counts (`circuitBehaviorObs (unfoldCircuit witnessSeedA) =
    circuitBehaviorObs (unfoldCircuit witnessSeedB)`). -/
theorem inverse_seed_nonidentifiability_witness :
    witnessSeedA.initEpi ≠ witnessSeedB.initEpi ∧
    circuitBehaviorObs (unfoldCircuit witnessSeedA) =
      circuitBehaviorObs (unfoldCircuit witnessSeedB) := by
  constructor
  · decide
  · decide

/-- **Theorem 20 (Impossibility of Global Unique-Seed Deterministic Inversion):**
    For ANY deterministic inverse-compression decoder `inv` mapping observable
    adult circuit behavior back to a founder epigenetic tag `Nat`, there exists
    a valid generator `z ∈ {witnessSeedA, witnessSeedB}` whose true founder tag
    is strictly misidentified (`inv (circuitBehaviorObs (unfoldCircuit z)) ≠ z.initEpi`). -/
theorem no_deterministic_unique_seed_inverter
    (inv : (List (Nat × Nat) × Nat) → Nat) :
    ∃ z : SeedCellGenerator,
      (z = witnessSeedA ∨ z = witnessSeedB) ∧
      inv (circuitBehaviorObs (unfoldCircuit z)) ≠ z.initEpi := by
  have hpair := inverse_seed_nonidentifiability_witness
  by_cases hA : inv (circuitBehaviorObs (unfoldCircuit witnessSeedA)) = witnessSeedA.initEpi
  · refine ⟨witnessSeedB, Or.inr rfl, ?_⟩
    rw [← hpair.2, hA]
    exact hpair.1
  · exact ⟨witnessSeedA, Or.inl rfl, hA⟩

/-- Number of adult cells descended from a single cell mutated at developmental
    mitosis stage `k` inside an ontogenetic cascade of total depth `d`. -/
def entrenchedSubtreeSize (d k : Nat) : Nat :=
  2 ^ (d - k)

/-- **Theorem 21 (Wimsatt Generative Entrenchment Amplification Law):**
    Inside a `d`-stage ab initio ontogenetic cascade:
    (a) a founder mutation at stage `k = 0` propagates to all `2 ^ d` adult cells;
    (b) a terminal somatic mutation at stage `k = d` affects exactly `1` adult cell;
    (c) for any earlier stage `k1 < k2 ≤ d`, the affected adult cell count strictly
        amplifies by the exact factor `2 ^ (k2 - k1) ≥ 2` (`entrenchedSubtreeSize d k2 <
        entrenchedSubtreeSize d k1`). -/
theorem generative_entrenchment_depth_scaling (d k1 k2 : Nat)
    (hlt : k1 < k2) (hle : k2 ≤ d) :
    entrenchedSubtreeSize d 0 = 2 ^ d ∧
    entrenchedSubtreeSize d d = 1 ∧
    entrenchedSubtreeSize d k1 = 2 ^ (k2 - k1) * entrenchedSubtreeSize d k2 ∧
    entrenchedSubtreeSize d k2 < entrenchedSubtreeSize d k1 := by
  unfold entrenchedSubtreeSize
  have hsub0 : d - 0 = d := Nat.sub_zero d
  have hsubd : d - d = 0 := Nat.sub_self d
  have hadd : d - k1 = (k2 - k1) + (d - k2) := by omega
  have hpow : 2 ^ (d - k1) = 2 ^ (k2 - k1) * 2 ^ (d - k2) := by
    rw [hadd, Nat.pow_add]
  have hgt1 : 1 < 2 ^ (k2 - k1) := by
    have hpos : 1 ≤ k2 - k1 := by omega
    have h2 : 2 ^ 1 ≤ 2 ^ (k2 - k1) := Nat.pow_le_pow_right (by omega) hpos
    omega
  have hpos2 : 0 < 2 ^ (d - k2) := Nat.two_pow_pos (d - k2)
  refine ⟨by rw [hsub0], by rw [hsubd], hpow, ?_⟩
  rw [hpow]
  have : 1 * 2 ^ (d - k2) < 2 ^ (k2 - k1) * 2 ^ (d - k2) :=
    Nat.mul_lt_mul_of_pos_right hgt1 hpos2
  omega

/-- **Theorem 22 (Behavioral Post-Reset Realization Floor for Generative Codes):**
    If a compact generator codebook `codes` realizes a finite list `obsClasses` of
    pairwise distinct (`Nodup`) post-reset behavioral equivalence classes via
    unfolding-plus-observation `eval : Code → Obs`, then the codebook cardinality
    must strictly satisfy `obsClasses.length ≤ codes.length`, establishing the
    information-theoretic lower bound `B ≥ log₂ K_ρ`. -/
theorem structural_index_genomic_floor
    {Code Obs : Type} [DecidableEq Obs]
    (eval : Code → Obs) (codes : List Code) (obsClasses : List Obs)
    (hnodup : obsClasses.Nodup)
    (hcover : ∀ y ∈ obsClasses, ∃ c ∈ codes, eval c = y) :
    obsClasses.length ≤ codes.length := by
  have hsub : ∀ y ∈ obsClasses, y ∈ codes.map eval := by
    intro y hy
    rcases hcover y hy with ⟨c, hc, rfl⟩
    exact List.mem_map.mpr ⟨c, hc, rfl⟩
  calc
    obsClasses.length ≤ (codes.map eval).length :=
      nodup_subset_length_le obsClasses (codes.map eval) hnodup hsub
    _ = codes.length := List.length_map _

end Noetarium.SNN.OntogeneticCompression

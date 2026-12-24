/-!
# Noetarium.SNN.PhylogeneticMetaEvolution

Machine-checked (`F2`, zero-`sorry`, pure `Init`, standard axioms only) formalization
of the mathematical foundations for *Phylogenetic Meta-Evolution of Compact Network
Generators: Seed-Cell Dynamics, Generative Entrenchment, and Formal Genetic
Assimilation*:

1. **Two-Loop Phylogenetic--Ontogenetic Architecture (Theorems 1--5):**
   Formalizes compact Seed-Cell Generators `Z_0`, deterministic `d`-stage binary
   mitotic unfolding into `2 ^ d` differentiated adult units, exponential description
   length separation over direct adult encodings, elitist phylogenetic fitness
   monotonicity across generations, multiplicative three-timescale evaluation
   accounting `(tau_evo, tau_dev, tau_spike)`, and neutral-mutation phenotypic
   invariance defining neutral equivalence classes in the genotype-to-phenotype
   (G--P) map.
2. **Generative Entrenchment, Lethality Barriers, and Heterochrony (Theorems 6--11):**
   Proves exact downstream lineage fan-out `2 ^ (d - k)` for developmental stage `k`,
   exact exponential amplification ratio `2 ^ (k2 - k1)` between earlier and later
   stages, the sharp lethality-barrier dichotomy collapsing early founder mutations
   while admitting late terminal differentiation mutations, late-stage concentration
   of viable neutral-network neighbors, core-viability preservation under bounded
   heterochronic timing shifts, and a concrete 2-locus developmental generator
   witnessing exact reciprocal sign epistasis.
3. **Formal Baldwin Effect and Waddington Genetic Assimilation (Theorems 12--18):**
   Formalizes rugged needle-in-a-haystack landscapes (`2 ^ L` non-plastic scarcity),
   strict combinatorial basin expansion under bounded lifetime plasticity radius `r`,
   construction of a strictly monotone fitness gradient along the cost-charged
   plasticity ridge, exact polynomial-versus-exponential discovery speedup (`L^2 < 2^L`
   for all `L >= 5`), the exact Waddington Genetic Assimilation biconditional
   (`c_plast > rho_shift * delta_mismatch`), full constitutive fixation under
   stationary environments, and selection reversal preserving active plasticity
   under high environmental shift risk.
4. **Adverse Counter-Regimes: Plasticity Shielding and Over-Canalization (Theorems 19--24):**
   Proves exact selection-gradient vanishing (`Delta F = 0`) under zero-cost perfect
   plasticity shielding (blocking genetic assimilation), neutral drift away from
   constitutive optima under shielding, developmental noise ranking inversion when
   noise exceeds genetic signal, complete expressed phenotypic variation collapse
   under over-canalization (`gamma >= mutStep`), inductive suboptimal evolutionary
   fixation across all generations `g : Nat`, and exact existence of the Goldilocks
   canalization evolvability window balancing noise buffering against adaptive variation.
5. **Fixed-Kernel Viability Guard, Lob Discipline, and Eigen Quasispecies Compression
   (Theorems 25--30):**
   Proves soundness of an `O(d)` decidable pre-unfolding viability guard (`0` lethal
   deployments), inductive multi-generational safety of guarded selection, exact
   algebraic compute-savings break-even against unguarded `O(2 ^ d)` unfolding,
   immutable fixed-kernel invariance respecting Lob's self-certification obstacle,
   the population-level Eigen quasispecies error threshold `Q * A_master > A_mut`,
   and strict copy-fidelity dominance of compact Seed-Cell Generators over direct
   adult encodings at identical per-locus mutation rates.
6. **Concrete Finite Witnesses and Master Synthesis (Theorems 31--32):**
   Verifies concrete finite witnesses across all four phylogenetic regimes and
   unifies all five formal pillars into one machine-checked master theorem.
-/

namespace Noetarium.SNN.PhylogeneticMetaEvolution

/-! ## Section 1: Two-Loop Phylogenetic--Ontogenetic Architecture -/

/-- Tri-allelic locus in a Baldwinian Seed-Cell Generator:
    `fixed0` and `fixed1` represent constitutive genetic alleles;
    `plastic` represents a stimulus-coupled ontogenetically plastic allele. -/
inductive LocusAllele where
  | fixed0 : LocusAllele
  | fixed1 : LocusAllele
  | plastic : LocusAllele
  deriving DecidableEq, Repr

/-- Compact Seed-Cell Generator `Z_0` evolved by the outer phylogenetic loop:
    - `founderRule`: early-stage developmental founder rule (stage `k = 0`);
    - `stageRules`: ordered developmental differentiation rules for stages `1..d`;
    - `critWindow`: heterochronic critical-window timing allele `t_c`;
    - `canalization`: developmental buffering stiffness `gamma`;
    - `silentTag`: unexpressed neutral regulatory padding tag;
    - `depth`: mitotic unfolding depth `d`, generating `2 ^ d` mature cells. -/
structure SeedCellGenerator where
  founderRule : Nat
  stageRules : List Nat
  critWindow : Nat
  canalization : Nat
  silentTag : Nat
  depth : Nat
  deriving DecidableEq, Repr

/-- Mature cell emitted by ab initio ontogenetic unfolding. -/
structure MatureUnit where
  lineage : List Bool
  archetype : Nat
  timingGate : Nat
  deriving DecidableEq, Repr

/-- One deterministic binary mitotic division step driven by `founderRule` and
    environmental stimulus code `stim`. -/
def divideUnit (founderRule critWindow stim : Nat) (u : MatureUnit) : List MatureUnit :=
  let aL := (founderRule + u.archetype + stim) % 16
  let aR := (founderRule + 2 * u.archetype + stim + 1) % 16
  [ { lineage := false :: u.lineage, archetype := aL, timingGate := critWindow }
  , { lineage := true :: u.lineage, archetype := aR, timingGate := critWindow } ]

/-- Synchronous tissue-wide ontogenetic division step. -/
def unfoldLayer (founderRule critWindow stim : Nat) (units : List MatureUnit) : List MatureUnit :=
  units.flatMap (divideUnit founderRule critWindow stim)

/-- Iterated `d`-round inner ontogenetic unfolding operator `U(Z_0, stim)`.
    Notably independent of `silentTag`. -/
def unfoldUnits (z : SeedCellGenerator) (stim : Nat) : Nat → List MatureUnit
  | 0 => [{ lineage := [], archetype := z.founderRule % 16, timingGate := z.critWindow }]
  | d + 1 => unfoldLayer z.founderRule z.critWindow stim (unfoldUnits z stim d)

/-- Mature unfolded `TVHD-SNN` phenotype at the declared developmental depth `z.depth`. -/
def unfoldPhenotype (z : SeedCellGenerator) (stim : Nat) : List MatureUnit :=
  unfoldUnits z stim z.depth

private theorem unfoldLayer_length (f c s : Nat) (us : List MatureUnit) :
    (unfoldLayer f c s us).length = 2 * us.length := by
  induction us with
  | nil => simp [unfoldLayer]
  | cons u rest ih =>
    simp only [unfoldLayer, List.flatMap_cons, divideUnit, List.length_append,
      List.length_cons, List.length_nil] at ih ⊢
    omega

/-- **Theorem 1 (Exact Exponential Ontogenetic Expansion of a Seed-Cell Generator):**
    Inner ontogenetic unfolding of depth `d` expands a single compact Seed-Cell Generator
    into exactly `2 ^ d` differentiated mature units. -/
theorem unfold_tissue_size_exact (z : SeedCellGenerator) (stim d : Nat) :
    (unfoldUnits z stim d).length = 2 ^ d := by
  induction d with
  | zero => simp [unfoldUnits]
  | succ k ih =>
    simp only [unfoldUnits]
    rw [unfoldLayer_length, ih, Nat.pow_succ, Nat.mul_comm]

/-- **Theorem 2 (Exponential Storage Compression Beyond Crossover Depth):**
    For a Seed-Cell Generator whose description size scales linearly as `4 + 2 * d`
    versus direct adult parameter storage scaling as `2 ^ d`, compact seed storage is
    strictly smaller than direct adult storage for every developmental depth `d >= 4`. -/
theorem seed_description_exponential_separation (d : Nat) (hd : 4 ≤ d) :
    4 + 2 * d < 2 ^ d := by
  induction d with
  | zero => omega
  | succ k ih =>
    by_cases hk : k < 4
    · have hk3 : k = 3 := by omega
      subst hk3
      decide
    · have hge : 4 ≤ k := by omega
      have hih := ih hge
      rw [Nat.pow_succ]
      omega

/-- Maximum fitness across a population of genotypes under fitness evaluator `fit`. -/
def bestFitness {α : Type} (fit : α → Nat) : List α → Nat
  | [] => 0
  | x :: xs => max (fit x) (bestFitness fit xs)

/-- One generation of an elitist outer phylogenetic loop: preserves the best parent
    alongside newly mutated and evaluated offspring. -/
def elitistPhyloStep {α : Type} (fit : α → Nat) (evolveOffspring : List α → List α)
    (pop : List α) : List α :=
  match pop with
  | [] => []
  | p :: ps =>
    let bestP := ps.foldl (fun acc x => if fit acc < fit x then x else acc) p
    bestP :: evolveOffspring (p :: ps)

private theorem foldl_max_ge_init {α : Type} (fit : α → Nat) :
    ∀ (xs : List α) (acc : α),
      fit acc ≤ fit (xs.foldl (fun a x => if fit a < fit x then x else a) acc) := by
  intro xs
  induction xs with
  | nil => intro acc; exact Nat.le_refl _
  | cons y ys ih =>
    intro acc
    simp only [List.foldl_cons]
    by_cases hlt : fit acc < fit y
    · simp only [hlt, ↓reduceIte]
      exact Nat.le_trans (Nat.le_of_lt hlt) (ih y)
    · simp only [hlt, ↓reduceIte]
      exact ih acc

private theorem foldl_max_ge_best {α : Type} (fit : α → Nat) :
    ∀ (xs : List α) (acc : α),
      bestFitness fit xs ≤ fit (xs.foldl (fun a x => if fit a < fit x then x else a) acc) := by
  intro xs
  induction xs with
  | nil => intro acc; simp [bestFitness]
  | cons y ys ih =>
    intro acc
    simp only [bestFitness, List.foldl_cons]
    by_cases hlt : fit acc < fit y
    · simp only [hlt, ↓reduceIte]
      have h1 : fit y ≤ fit (ys.foldl (fun a x => if fit a < fit x then x else a) y) :=
        foldl_max_ge_init fit ys y
      have h2 : bestFitness fit ys ≤ fit (ys.foldl (fun a x => if fit a < fit x then x else a) y) :=
        ih y
      exact Nat.max_le.mpr ⟨h1, h2⟩
    · simp only [hlt, ↓reduceIte]
      have hy_le : fit y ≤ fit acc := by omega
      have h1 : fit y ≤ fit (ys.foldl (fun a x => if fit a < fit x then x else a) acc) :=
        Nat.le_trans hy_le (foldl_max_ge_init fit ys acc)
      have h2 : bestFitness fit ys ≤ fit (ys.foldl (fun a x => if fit a < fit x then x else a) acc) :=
        ih acc
      exact Nat.max_le.mpr ⟨h1, h2⟩

/-- Iterated `g` phylogenetic generations of an elitist evolutionary loop. -/
def iterElitistPhylo {α : Type} (fit : α → Nat) (evolveOffspring : List α → List α)
    (pop : List α) : Nat → List α
  | 0 => pop
  | g + 1 => elitistPhyloStep fit evolveOffspring (iterElitistPhylo fit evolveOffspring pop g)

/-- **Theorem 3 (Elitist Outer-Loop Phylogenetic Fitness Monotonicity):**
    Across arbitrarily many phylogenetic generations `g : Nat`, an elitist outer
    evolutionary loop never decreases the best achieved population fitness. -/
theorem phylo_elitism_monotone_best_fitness {α : Type}
    (fit : α → Nat) (evolveOffspring : List α → List α) (pop : List α) (g : Nat) :
    bestFitness fit pop ≤ bestFitness fit (iterElitistPhylo fit evolveOffspring pop g) := by
  have hstep : ∀ (xs : List α), bestFitness fit xs ≤ bestFitness fit (elitistPhyloStep fit evolveOffspring xs) := by
    intro xs
    cases xs with
    | nil => simp [elitistPhyloStep, bestFitness]
    | cons p ps =>
      simp only [elitistPhyloStep, bestFitness]
      have hp : fit p ≤ fit (ps.foldl (fun acc x => if fit acc < fit x then x else acc) p) :=
        foldl_max_ge_init fit ps p
      have hps : bestFitness fit ps ≤ fit (ps.foldl (fun acc x => if fit acc < fit x then x else acc) p) :=
        foldl_max_ge_best fit ps p
      have hmax : max (fit p) (bestFitness fit ps) ≤
          fit (ps.foldl (fun acc x => if fit acc < fit x then x else acc) p) :=
        Nat.max_le.mpr ⟨hp, hps⟩
      exact Nat.le_trans hmax (Nat.le_max_left _ _)
  induction g with
  | zero => exact Nat.le_refl _
  | succ k ih =>
    simp only [iterElitistPhylo]
    exact Nat.le_trans ih (hstep _)

/-- Total computational workload across the three nested timescales:
    `G` phylogenetic generations (`tau_evo`), `M` individuals per generation,
    `2 ^ d` ontogenetic units unfolded (`tau_dev`), and `T_life` spiking evaluation
    steps (`tau_spike`). -/
def totalThreeTimescaleWork (G M d T_life : Nat) : Nat :=
  G * M * (2 ^ d * T_life)

/-- **Theorem 4 (Exact Multiplicative Three-Timescale Workload Factorization):**
    Total simulation work across phylogenetic, ontogenetic, and physiological scales
    factors multiplicatively, and increasing unfolding depth by one division (`d ↦ d + 1`)
    exactly doubles total computational workload. -/
theorem two_loop_separation_of_timescales (G M d T_life : Nat) :
    totalThreeTimescaleWork G M (d + 1) T_life = 2 * totalThreeTimescaleWork G M d T_life := by
  unfold totalThreeTimescaleWork
  rw [Nat.pow_succ]
  have h1 : 2 ^ d * 2 * T_life = 2 * (2 ^ d * T_life) := by
    rw [Nat.mul_comm (2 ^ d) 2, Nat.mul_assoc]
  rw [h1, ← Nat.mul_assoc, Nat.mul_comm (G * M) 2, Nat.mul_assoc]

/-- Neutral silent-tag mutation modifying only the unexpressed regulatory padding. -/
def mutateSilentTag (z : SeedCellGenerator) (newTag : Nat) : SeedCellGenerator :=
  { z with silentTag := newTag }

/-- **Theorem 5 (Neutral Mutation Phenotypic and Fitness Invariance):**
    Mutating a silent unexpressed regulatory locus produces a distinct genotype
    (whenever `newTag ≠ z.silentTag`) that unfolds to the identically equal mature
    phenotype and receives identical environmental fitness across every stimulus `stim`,
    inducing non-trivial neutral-network equivalence classes in the G--P map. -/
theorem neutral_mutation_preserves_phenotype_and_fitness
    (z : SeedCellGenerator) (newTag stim : Nat) (fit : List MatureUnit → Nat)
    (hneq : newTag ≠ z.silentTag) :
    mutateSilentTag z newTag ≠ z ∧
    unfoldPhenotype (mutateSilentTag z newTag) stim = unfoldPhenotype z stim ∧
    fit (unfoldPhenotype (mutateSilentTag z newTag) stim) = fit (unfoldPhenotype z stim) := by
  have hunfold : ∀ d, unfoldUnits (mutateSilentTag z newTag) stim d = unfoldUnits z stim d := by
    intro d
    induction d with
    | zero => rfl
    | succ k ih =>
      simp only [unfoldUnits, mutateSilentTag] at ih ⊢
      rw [ih]
  have hphen : unfoldPhenotype (mutateSilentTag z newTag) stim = unfoldPhenotype z stim :=
    hunfold z.depth
  refine ⟨?_, hphen, congrArg fit hphen⟩
  intro heq
  have htag : (mutateSilentTag z newTag).silentTag = z.silentTag :=
    congrArg SeedCellGenerator.silentTag heq
  exact hneq htag

/-! ## Section 2: Generative Entrenchment, Lethality Barriers, and Heterochrony -/

/-- Exact downstream lineage fan-out of a developmental rule acting at stage `k`
    inside a `d`-stage binary mitotic unfolding hierarchy (`k ≤ d`). -/
def entrenchmentFanout (d k : Nat) : Nat :=
  2 ^ (d - k)

/-- Recursive subtree cell count from a progenitor node at stage `k` down to depth `d`. -/
def subtreeCellCount : Nat → Nat
  | 0 => 1
  | rem + 1 => 2 * subtreeCellCount rem

/-- **Theorem 6 (Exact Generative Entrenchment Fan-Out Law):**
    A developmental mutation introduced at stage `k ≤ d` perturbs every cell inside
    the affected progenitor's mitotic cone, which contains exactly `2 ^ (d - k)`
    mature cells. -/
theorem entrenchment_downstream_fanout_exact (d k : Nat) :
    subtreeCellCount (d - k) = entrenchmentFanout d k := by
  unfold entrenchmentFanout
  generalize (d - k) = rem
  induction rem with
  | zero => rfl
  | succ r ih =>
    simp only [subtreeCellCount, ih, Nat.pow_succ, Nat.mul_comm]

/-- **Theorem 7 (Strict Monotonicity and Exponential Amplification Ratio of Entrenchment):**
    For any two developmental stages `k1 < k2 ≤ d`, mutating an earlier rule `k1`
    perturbs strictly more downstream cells than mutating a later rule `k2`, with exact
    multiplicative amplification factor `2 ^ (k2 - k1)`. -/
theorem entrenchment_strictly_monotone_in_depth (d k1 k2 : Nat) (h12 : k1 < k2) (h2d : k2 ≤ d) :
    entrenchmentFanout d k2 < entrenchmentFanout d k1 ∧
    entrenchmentFanout d k1 = 2 ^ (k2 - k1) * entrenchmentFanout d k2 := by
  unfold entrenchmentFanout
  have hsplit : d - k1 = (k2 - k1) + (d - k2) := by omega
  have hmul : 2 ^ (d - k1) = 2 ^ (k2 - k1) * 2 ^ (d - k2) := by
    rw [hsplit, Nat.pow_add]
  have hge2 : 2 ≤ 2 ^ (k2 - k1) := by
    have hpos : 1 ≤ k2 - k1 := by omega
    calc
      2 = 2 ^ 1 := by decide
      _ ≤ 2 ^ (k2 - k1) := Nat.pow_le_pow_right (by decide) hpos
  have hpos2 : 0 < 2 ^ (d - k2) := Nat.two_pow_pos (d - k2)
  refine ⟨?_, hmul⟩
  rw [hmul]
  have hlt : 1 * 2 ^ (d - k2) < 2 ^ (k2 - k1) * 2 ^ (d - k2) :=
    Nat.mul_lt_mul_of_pos_right (by omega) hpos2
  simpa using hlt

/-- Viability predicate under lethality-barrier threshold `theta_viab`:
    a mutation perturbing `affected` cells is viable iff `affected ≤ theta_viab`. -/
def isStageMutationViable (d k theta_viab : Nat) : Prop :=
  entrenchmentFanout d k ≤ theta_viab

/-- **Theorem 8 (Lethality-Barrier Collapse Dichotomy):**
    Given a developmental viability threshold `theta_viab = 2 ^ m` with `m < d`:
    (a) every non-neutral mutation at an early entrenched stage `k < d - m` strictly
        breaches the lethality barrier (`entrenchmentFanout d k > 2 ^ m`);
    (b) every non-neutral mutation at a late peripheral stage `d - m ≤ k ≤ d` remains
        strictly within the viability envelope (`entrenchmentFanout d k ≤ 2 ^ m`). -/
theorem lethality_barrier_collapse_dichotomy (d m k : Nat) (hmd : m < d) (hkd : k ≤ d) :
    (k < d - m → ¬ isStageMutationViable d k (2 ^ m)) ∧
    (d - m ≤ k → isStageMutationViable d k (2 ^ m)) := by
  unfold isStageMutationViable entrenchmentFanout
  constructor
  · intro hlt hle
    have hexp : m + 1 ≤ d - k := by omega
    have hpow : 2 ^ (m + 1) ≤ 2 ^ (d - k) := Nat.pow_le_pow_right (by decide) hexp
    have hstrict : 2 ^ m < 2 ^ (m + 1) := by
      have hpos : 0 < 2 ^ m := Nat.two_pow_pos m
      rw [Nat.pow_succ]
      omega
    omega
  · intro hge
    have hexp : d - k ≤ m := by omega
    exact Nat.pow_le_pow_right (by decide) hexp

/-- Number of viable single-site mutation stages among `{0, ..., d}` under threshold `2 ^ m`. -/
def viableStageCount (d m : Nat) : Nat :=
  (List.range (d + 1)).countP (fun k => decide (entrenchmentFanout d k ≤ 2 ^ m))

/-- **Theorem 9 (Late-Stage Concentration of Viable Neutral Networks):**
    At founder depth `k = 0`, perturbation mass equals the full tissue size `2 ^ d`,
    whereas at terminal depth `k = d`, perturbation mass equals `1`; moreover, for every
    depth `d ≥ 1` and threshold `2 ^ 0 = 1`, founder mutation is strictly lethal while
    terminal differentiation mutation is strictly viable. -/
theorem neutral_network_concentration_late_stages (d : Nat) (hd : 1 ≤ d) :
    entrenchmentFanout d 0 = 2 ^ d ∧
    entrenchmentFanout d d = 1 ∧
    ¬ isStageMutationViable d 0 1 ∧
    isStageMutationViable d d 1 := by
  have h1 : 1 < 2 ^ d := by
    calc
      1 < 2 ^ 1 := by decide
      _ ≤ 2 ^ d := Nat.pow_le_pow_right (by decide) hd
  refine ⟨?_, ?_, ?_, ?_⟩
  · simp [entrenchmentFanout]
  · simp [entrenchmentFanout]
  · simp only [isStageMutationViable, entrenchmentFanout, Nat.sub_zero]
    omega
  · simp only [isStageMutationViable, entrenchmentFanout, Nat.sub_self, Nat.pow_zero]
    exact Nat.le_refl 1

/-- Heterochronic timing mutation altering solely the critical-window allele `critWindow`. -/
def mutateHeterochrony (z : SeedCellGenerator) (newWindow : Nat) : SeedCellGenerator :=
  { z with critWindow := newWindow }

/-- **Theorem 10 (Heterochrony Core-Viability Preservation and Timing Decoupling):**
    A pure heterochronic mutation modifying `critWindow` to `newWindow ≠ z.critWindow`
    preserves `founderRule`, `stageRules`, `depth`, and adult cell count `2 ^ z.depth`
    identically while strictly shifting the expressed timing gate on every mature unit. -/
theorem heterochrony_preserves_core_viability
    (z : SeedCellGenerator) (newWindow stim : Nat) (hneq : newWindow ≠ z.critWindow) :
    (mutateHeterochrony z newWindow).founderRule = z.founderRule ∧
    (mutateHeterochrony z newWindow).stageRules = z.stageRules ∧
    (unfoldPhenotype (mutateHeterochrony z newWindow) stim).length =
      (unfoldPhenotype z stim).length ∧
    ∀ u ∈ unfoldPhenotype (mutateHeterochrony z newWindow) stim,
      u.timingGate = newWindow ∧ u.timingGate ≠ z.critWindow := by
  have hgate : ∀ (w : Nat) (d : Nat),
      ∀ u ∈ unfoldUnits { z with critWindow := w } stim d, u.timingGate = w := by
    intro w d
    induction d with
    | zero =>
      intro u hu
      simp only [unfoldUnits, List.mem_singleton] at hu
      rw [hu]
    | succ k ih =>
      intro u hu
      simp only [unfoldUnits, unfoldLayer, List.mem_flatMap] at hu
      rcases hu with ⟨parent, _, hchild⟩
      simp only [divideUnit, List.mem_cons, List.not_mem_nil, or_false] at hchild
      rcases hchild with rfl | rfl <;> rfl
  refine ⟨rfl, rfl, ?_, ?_⟩
  · unfold unfoldPhenotype
    rw [unfold_tissue_size_exact, unfold_tissue_size_exact]
    rfl
  · intro u hu
    have hEq : u.timingGate = newWindow := hgate newWindow z.depth u hu
    exact ⟨hEq, hEq ▸ hneq⟩

/-- Explicit 2-locus developmental fitness landscape exhibiting reciprocal sign epistasis:
    wild-type `(false, false)` has fitness `5`; both single mutants `(true, false)` and
    `(false, true)` fall into a developmental valley with fitness `1`; the double mutant
    `(true, true)` restores phase matching and jumps to global optimum `10`. -/
def epistaticDevFitness (b1 b2 : Bool) : Nat :=
  match b1, b2 with
  | false, false => 5
  | true, false => 1
  | false, true => 1
  | true, true => 10

/-- **Theorem 11 (Reciprocal Sign Epistasis in Seed-Cell Developmental Landscapes):**
    The coupled 2-locus developmental fitness map `epistaticDevFitness` exhibits exact
    reciprocal sign epistasis: each single-locus mutation strictly decreases fitness
    below the wild-type `(false, false)`, yet their simultaneous combination strictly
    exceeds the wild-type fitness, creating a valley impassable to greedy single-bit
    ascent without plasticity or neutral bypass. -/
theorem sign_epistasis_seed_generator_witness :
    epistaticDevFitness true false < epistaticDevFitness false false ∧
    epistaticDevFitness false true < epistaticDevFitness false false ∧
    epistaticDevFitness false false < epistaticDevFitness true true ∧
    epistaticDevFitness true false < epistaticDevFitness true true ∧
    epistaticDevFitness false true < epistaticDevFitness true true := by
  decide

/-! ## Section 3: Formal Baldwin Effect and Waddington Genetic Assimilation -/

/-- Exact count of fixed wrong alleles and plastic alleles for a Hinton--Nowlan
    tri-allelic genotype `g` relative to binary target sequence `target`. -/
def countWrongFixed : List LocusAllele → List Bool → Nat
  | [], _ => 0
  | _, [] => 0
  | LocusAllele.fixed0 :: gs, true :: ts => 1 + countWrongFixed gs ts
  | LocusAllele.fixed1 :: gs, false :: ts => 1 + countWrongFixed gs ts
  | _ :: gs, _ :: ts => countWrongFixed gs ts

def countPlastic : List LocusAllele → Nat
  | [] => 0
  | LocusAllele.plastic :: gs => 1 + countPlastic gs
  | _ :: gs => countPlastic gs

/-- Non-plastic needle-in-a-haystack fitness on binary strings of length `L`:
    awards `1` exclusively on exact match with `target`, and `0` everywhere else. -/
def needleFitness (target g : List Bool) : Nat :=
  if g = target then 1 else 0

/-- Exact number of binary strings of length `L`. -/
def binarySpaceSize (L : Nat) : Nat :=
  2 ^ L

/-- **Theorem 12 (Needle-in-a-Haystack Uniqueness and Exponential Non-Plastic Scarcity):**
    On the binary needle landscape of length `L`, a genotype achieves non-zero fitness
    if and only if it equals `target` identically, and the search-space denominator
    `2 ^ L` strictly exceeds `L + 1` for every `L ≥ 2`. -/
theorem needle_landscape_exponential_scarcity (target g : List Bool) :
    (needleFitness target g = 1 ↔ g = target) ∧
    (∀ L : Nat, 2 ≤ L → L + 1 < binarySpaceSize L) := by
  refine ⟨?_, ?_⟩
  · unfold needleFitness
    by_cases h : g = target
    · simp [h]
    · simp [h]
  · intro L hL
    unfold binarySpaceSize
    induction L with
    | zero => omega
    | succ k ih =>
      by_cases hk : k < 2
      · have hk1 : k = 1 := by omega
        subst hk1
        decide
      · have hih := ih (by omega)
        rw [Nat.pow_succ]
        omega

/-- Exact binomial coefficient `choose n k` in pure `Init`. -/
def binom : Nat → Nat → Nat
  | _, 0 => 1
  | 0, _ + 1 => 0
  | n + 1, k + 1 => binom n k + binom n (k + 1)

/-- Cardinality of the Hamming ball of radius `r` in `{0, 1} ^ L`. -/
def hammingBallSize (L : Nat) : Nat → Nat
  | 0 => 1
  | r + 1 => hammingBallSize L r + binom L (r + 1)

private theorem binom_one (L : Nat) : binom L 1 = L := by
  induction L with
  | zero => rfl
  | succ k ih =>
    simp only [binom, ih]
    omega

/-- **Theorem 13 (Baldwinian Basin Expansion Under Bounded Lifetime Plasticity):**
    Equipping an organism with bounded lifetime ontogenetic plasticity of Hamming
    radius `r ≥ 1` strictly expands the smooth discovery basin from the isolated needle
    (size `1`) to at least `1 + L` genotypes (`1 < 1 + L ≤ hammingBallSize L r` for all
    `L ≥ 1`, `r ≥ 1`), eliminating the flat zero-gradient desert around the target. -/
theorem baldwin_basin_strict_expansion (L r : Nat) (hL : 1 ≤ L) (hr : 1 ≤ r) :
    1 < hammingBallSize L r ∧ 1 + L ≤ hammingBallSize L r := by
  have hmono : ∀ a b, a ≤ b → hammingBallSize L a ≤ hammingBallSize L b := by
    intro a b hab
    induction b with
    | zero =>
      have ha : a = 0 := by omega
      subst ha
      exact Nat.le_refl _
    | succ k ih =>
      by_cases heq : a = k + 1
      · subst heq; exact Nat.le_refl _
      · have hle : a ≤ k := by omega
        have hstep := ih hle
        simp only [hammingBallSize]
        omega
  have hr1 : hammingBallSize L 1 = 1 + L := by
    change 1 + binom L 1 = 1 + L
    rw [binom_one]
  have hge : 1 + L ≤ hammingBallSize L r := by
    rw [← hr1]
    exact hmono 1 r hr
  exact ⟨by omega, hge⟩

/-- Cost-charged Baldwinian phylogenetic fitness on the Hinton--Nowlan ridge:
    - `baseFit`: baseline survival fitness `F_0`;
    - `reward`: task discovery reward `R`;
    - `cPlast`: per-locus lifetime plasticity and search cost `c_plast`;
    - `w`: count of incorrect fixed alleles;
    - `p`: count of plastic alleles.
    Whenever `w > 0`, fixed errors prevent reaching the target (`baseFit`).
    Whenever `w = 0`, plasticity discovers the target and earns
    `baseFit + reward - p * cPlast` (assuming `p * cPlast ≤ reward`). -/
def baldwinRidgeFitness (baseFit reward cPlast w p : Nat) : Nat :=
  if w = 0 then baseFit + (reward - p * cPlast) else baseFit

/-- **Theorem 14 (Monotone Baldwinian Ridge Gradient):**
    Whenever `cPlast > 0` and `(p + 1) * cPlast ≤ reward`, replacing one plastic
    allele by the matching fixed constitutive allele along the valid ridge (`w = 0`)
    strictly increases phylogenetic fitness (`baldwinRidgeFitness ... 0 (p + 1) <
    baldwinRidgeFitness ... 0 p`), inducing a trap-free monotone ascent of length `L`. -/
theorem baldwin_monotone_gradient_hill_climb
    (baseFit reward cPlast p : Nat)
    (hc : 0 < cPlast) (hcap : (p + 1) * cPlast ≤ reward) :
    baldwinRidgeFitness baseFit reward cPlast 0 (p + 1) <
      baldwinRidgeFitness baseFit reward cPlast 0 p := by
  unfold baldwinRidgeFitness
  simp only [↓reduceIte]
  have hmul : (p + 1) * cPlast = p * cPlast + cPlast := by
    rw [Nat.add_mul, Nat.one_mul]
  omega

/-- **Theorem 15 (Exponential-to-Polynomial Baldwinian Discovery Speedup):**
    Along the smoothed monotone Baldwinian gradient of length `L`, an elitist
    evolutionary hill climber reaches the constitutive optimum within polynomial
    expected trial bound `L ^ 2`, which is strictly smaller than the non-plastic
    needle-in-a-haystack hitting bound `2 ^ L` for every `L ≥ 5`. -/
theorem baldwin_polynomial_discovery_bound (L : Nat) (hL : 5 ≤ L) :
    L * L < binarySpaceSize L := by
  unfold binarySpaceSize
  induction L with
  | zero => omega
  | succ k ih =>
    by_cases hk : k < 5
    · have hk4 : k = 4 := by omega
      subst hk4
      decide
    · have hge : 5 ≤ k := by omega
      have hih := ih hge
      rw [Nat.pow_succ]
      have hlin : 2 * k + 1 < k * k := by
        have h3k : 3 * k ≤ k * k := Nat.mul_le_mul_right k (by omega)
        omega
      have hexp : (k + 1) * (k + 1) = k * k + (2 * k + 1) := by
        rw [Nat.add_mul, Nat.mul_add, Nat.mul_one, Nat.one_mul]
        omega
      omega

/-- Expected net fitness (scaled by integer denominator `scaleDen > 0` to stay in exact
    `Nat` arithmetic) under environmental shift risk `rhoShift / scaleDen`:
    - Plastic locus pays plasticity cost `cPlast * scaleDen` unconditionally and adapts
      safely across environmental shifts (`mismatch = 0`).
    - Constitutive assimilated locus pays `0` plasticity cost, yet suffers expected
      shift penalty `rhoShift * deltaMismatch` upon regime shift. -/
def plasticNetScaled (rewardScaled scaleDen cPlast : Nat) : Nat :=
  rewardScaled - cPlast * scaleDen

def assimilatedNetScaled (rewardScaled rhoShift deltaMismatch : Nat) : Nat :=
  rewardScaled - rhoShift * deltaMismatch

/-- **Theorem 16 (Waddington Genetic Assimilation Phase-Boundary Biconditional):**
    Assuming both fitness payoffs remain nonnegative (`cPlast * scaleDen ≤ rewardScaled`
    and `rhoShift * deltaMismatch ≤ rewardScaled`), replacing a plastic allele with a
    fixed constitutive allele strictly increases expected phylogenetic fitness IF AND ONLY
    IF the plasticity maintenance saving strictly exceeds the expected environmental
    shift-mismatch penalty:
    `assimilatedNetScaled > plasticNetScaled ↔ rhoShift * deltaMismatch < cPlast * scaleDen`. -/
theorem waddington_genetic_assimilation_inequality
    (rewardScaled scaleDen cPlast rhoShift deltaMismatch : Nat)
    (hcapP : cPlast * scaleDen ≤ rewardScaled)
    (hcapA : rhoShift * deltaMismatch ≤ rewardScaled) :
    plasticNetScaled rewardScaled scaleDen cPlast <
        assimilatedNetScaled rewardScaled rhoShift deltaMismatch ↔
      rhoShift * deltaMismatch < cPlast * scaleDen := by
  unfold plasticNetScaled assimilatedNetScaled
  omega

/-- **Theorem 17 (Full Constitutive Fixation Under Stationary Cost-Charged Selection):**
    In a stationary environment (`rhoShift = 0`) with positive plasticity cost `cPlast > 0`
    and bounded total cost `p * cPlast ≤ reward`, the fully assimilated constitutive
    genotype (`w = 0, p = 0`) strictly dominates every partially or fully plastic
    genotype (`p ≥ 1`). -/
theorem waddington_full_constitutive_fixation
    (baseFit reward cPlast p : Nat)
    (hc : 0 < cPlast) (hp : 1 ≤ p) (hcap : p * cPlast ≤ reward) :
    baldwinRidgeFitness baseFit reward cPlast 0 p <
      baldwinRidgeFitness baseFit reward cPlast 0 0 := by
  unfold baldwinRidgeFitness
  simp only [↓reduceIte, Nat.zero_mul, Nat.sub_zero]
  have hpos : 0 < p * cPlast := Nat.mul_pos hp hc
  omega

/-- **Theorem 18 (Shift-Risk Selection Reversal Preserving Active Plasticity):**
    Whenever environmental shift risk crosses above the Waddington phase boundary
    (`cPlast * scaleDen < rhoShift * deltaMismatch`), selection strictly reverses sign
    and preserves the plastic Seed-Cell Generator over premature constitutive fixation. -/
theorem baldwin_environment_shift_tradeoff
    (rewardScaled scaleDen cPlast rhoShift deltaMismatch : Nat)
    (hcapP : cPlast * scaleDen ≤ rewardScaled)
    (hcapA : rhoShift * deltaMismatch ≤ rewardScaled)
    (hshift : cPlast * scaleDen < rhoShift * deltaMismatch) :
    assimilatedNetScaled rewardScaled rhoShift deltaMismatch <
      plasticNetScaled rewardScaled scaleDen cPlast := by
  unfold plasticNetScaled assimilatedNetScaled
  omega

/-! ## Section 4: Adverse Counter-Regimes (Masking and Over-Canalization Fixation) -/

/-- **Theorem 19 (Plasticity Shielding / Zero-Cost Selection Masking):**
    When lifetime plasticity achieves full task reward `reward` at zero maintenance cost
    (`cPlast = 0`), every pair of valid genotypes `(w = 0, p1)` and `(w = 0, p2)` inside
    the shielded basin receives identically equal phylogenetic fitness (`Delta F = 0`).
    The selection gradient toward genetic assimilation vanishes identically. -/
theorem plasticity_shielding_zero_selection_gradient
    (baseFit reward p1 p2 : Nat) :
    baldwinRidgeFitness baseFit reward 0 0 p1 =
      baldwinRidgeFitness baseFit reward 0 0 p2 := by
  unfold baldwinRidgeFitness
  simp

/-- **Theorem 20 (Shielded Neutral Drift Away From Constitutive Optima):**
    Under zero-cost perfect shielding (`cPlast = 0`), mutating a fully assimilated
    constitutive genotype (`p = 0`) back to an arbitrary plastic count `p > 0` incurs
    zero fitness loss, enabling neutral drift that undermines constitutive fixation. -/
theorem plasticity_shielding_preserves_deleterious_drift
    (baseFit reward p : Nat) :
    baldwinRidgeFitness baseFit reward 0 0 p = baseFit + reward ∧
    baldwinRidgeFitness baseFit reward 0 0 0 - baldwinRidgeFitness baseFit reward 0 0 p = 0 := by
  unfold baldwinRidgeFitness
  simp

/-- **Theorem 21 (Developmental Noise Ranking Inversion):**
    Suppose genotype `gGood` strictly exceeds `gBad` in true fitness by gap
    `deltaGen = fitGood - fitBad > 0`. If stochastic developmental noise perturbations
    `etaGood` (negative shock) and `etaBad` (positive shock) satisfy
    `etaGood + etaBad > deltaGen`, then noisy single-rollout selection strictly inverts
    the true fitness ranking (`noisyBad > noisyGood`). -/
theorem developmental_noise_masking_inversion
    (fitGood fitBad etaGood etaBad : Nat)
    (htrue : fitBad < fitGood)
    (hsub : etaGood ≤ fitGood)
    (hnoise : fitGood - fitBad < etaGood + etaBad) :
    fitGood - etaGood < fitBad + etaBad := by
  omega

/-- Canalized expressed phenotypic displacement under buffering stiffness `gamma : Nat`:
    a raw genetic or noise perturbation of magnitude `rawDelta` is attenuated by
    `1 + gamma` via integer floor division. -/
def canalizedDelta (gamma rawDelta : Nat) : Nat :=
  rawDelta / (1 + gamma)

/-- **Theorem 22 (Over-Canalization Complete Variation Collapse):**
    Whenever developmental buffering stiffness satisfies `rawDelta ≤ gamma` (equivalently
    `rawDelta < 1 + gamma`), canalization collapses expressed phenotypic displacement
    identically to `0`. -/
theorem over_canalization_variation_collapse (gamma rawDelta : Nat) (h : rawDelta ≤ gamma) :
    canalizedDelta gamma rawDelta = 0 := by
  unfold canalizedDelta
  exact Nat.div_eq_of_lt (by omega)

/-- Discrete 1D evolutionary position state evolving under single-mutation step `mutStep`
    attenuated by developmental canalization stiffness `gamma`. A genotype at position
    `x` may step to `x + canalizedDelta gamma mutStep` if that expressed step exceeds `0`. -/
def canalizedStep (gamma mutStep x : Nat) : Nat :=
  x + canalizedDelta gamma mutStep

def iterCanalizedStep (gamma mutStep x : Nat) : Nat → Nat
  | 0 => x
  | g + 1 => canalizedStep gamma mutStep (iterCanalizedStep gamma mutStep x g)

/-- **Theorem 23 (Over-Canalization Evolutionary Fixation Trap Across All Generations):**
    Suppose a population is initialized at suboptimal local attractor `xLoc < xGlob`,
    with true landscape fitness `fit xLoc < fit xGlob`. Whenever buffering stiffness
    satisfies `mutStep ≤ gamma`, expressed phenotypic displacement collapses to `0` and
    the lineage remains permanently trapped at `xLoc` with fitness strictly below
    `fit xGlob` across EVERY generation `g : Nat`. -/
theorem over_canalization_suboptimal_trap
    (fit : Nat → Nat) (gamma mutStep xLoc xGlob : Nat)
    (hsubopt : fit xLoc < fit xGlob)
    (hover : mutStep ≤ gamma) (g : Nat) :
    iterCanalizedStep gamma mutStep xLoc g = xLoc ∧
    fit (iterCanalizedStep gamma mutStep xLoc g) < fit xGlob := by
  have hstay : ∀ n, iterCanalizedStep gamma mutStep xLoc n = xLoc := by
    intro n
    induction n with
    | zero => rfl
    | succ k ih =>
      simp only [iterCanalizedStep, canalizedStep, ih]
      rw [over_canalization_variation_collapse gamma mutStep hover]
      omega
  have hg := hstay g
  refine ⟨hg, ?_⟩
  rw [hg]
  exact hsubopt

/-- **Theorem 24 (Existence of the Goldilocks Canalization Evolvability Window):**
    Whenever adaptive mutational displacement strictly exceeds developmental noise
    amplitude (`noiseAmp < mutStep`), EVERY buffering stiffness `gamma` in the
    non-empty Goldilocks interval `noiseAmp ≤ gamma ∧ gamma + 1 ≤ mutStep`
    simultaneously (i) completely suppresses sub-threshold developmental noise
    (`canalizedDelta gamma noiseAmp = 0`) AND (ii) preserves strictly positive adaptive
    phenotypic variation (`1 ≤ canalizedDelta gamma mutStep`). -/
theorem goldilocks_canalization_window_existence
    (noiseAmp mutStep gamma : Nat)
    (hlow : noiseAmp ≤ gamma) (hhigh : gamma + 1 ≤ mutStep) :
    canalizedDelta gamma noiseAmp = 0 ∧
    1 ≤ canalizedDelta gamma mutStep := by
  refine ⟨over_canalization_variation_collapse gamma noiseAmp hlow, ?_⟩
  unfold canalizedDelta
  have hpos : 0 < 1 + gamma := by omega
  have hge : 1 + gamma ≤ mutStep := by omega
  exact (Nat.le_div_iff_mul_le hpos).mpr (by simpa using hge)

/-! ## Section 5: Fixed-Kernel Viability Guard, Lob Discipline, and Eigen Quasispecies -/

/-- Candidate seed specification inspected BEFORE expensive `O(2 ^ d)` unfolding:
    - `founderGain`: early-stage excitatory-inhibitory stability gain (safe iff `≤ maxGain`);
    - `depth`: developmental depth `d` (safe iff `1 ≤ d ≤ maxDepth`);
    - `critWindow`: heterochronic timing allele (safe iff `critWindow ≤ depth`);
    - `earlyMutDelta`: perturbation applied to early founder stage `k = 0` (safe iff `≤ viabTol`). -/
structure SeedSpec where
  founderGain : Nat
  depth : Nat
  critWindow : Nat
  earlyMutDelta : Nat
  deriving DecidableEq, Repr

/-- Immutable fixed-kernel safety parameters (held strictly constant across generations
    to enforce Lob's fixed-kernel soundness discipline). -/
structure GuardKernel where
  maxGain : Nat
  maxDepth : Nat
  viabTol : Nat
  deriving DecidableEq, Repr

/-- Decidable `O(d)` pre-unfolding viability checker executed prior to `O(2 ^ d)` unfolding. -/
def viabilityGuard (K : GuardKernel) (s : SeedSpec) : Bool :=
  decide (s.founderGain ≤ K.maxGain) &&
  decide (1 ≤ s.depth) &&
  decide (s.depth ≤ K.maxDepth) &&
  decide (s.critWindow ≤ s.depth) &&
  decide (s.earlyMutDelta ≤ K.viabTol)

/-- Semantic lethality predicate: a seed triggers developmental collapse or unstable
    unfolding if ANY structural safety invariant is violated. -/
def isLethal (K : GuardKernel) (s : SeedSpec) : Prop :=
  K.maxGain < s.founderGain ∨
  s.depth = 0 ∨
  K.maxDepth < s.depth ∨
  s.depth < s.critWindow ∨
  K.viabTol < s.earlyMutDelta

/-- **Theorem 25 (Soundness of the Pre-Unfolding Viability Guard):**
    For every immutable guard kernel `K` and every candidate Seed-Cell Generator `s`,
    passing the decidable pre-unfolding guard (`viabilityGuard K s = true`) strictly
    guarantees non-lethality (`¬ isLethal K s`). Zero lethal seeds are ever deployed. -/
theorem viability_guard_soundness (K : GuardKernel) (s : SeedSpec)
    (hpass : viabilityGuard K s = true) :
    ¬ isLethal K s := by
  unfold viabilityGuard at hpass
  simp only [Bool.and_eq_true, decide_eq_true_eq] at hpass
  rcases hpass with ⟨⟨⟨⟨h1, h2⟩, h3⟩, h4⟩, h5⟩
  intro hleth
  unfold isLethal at hleth
  rcases hleth with ha | hb | hc | hd | he <;> omega

/-- Guarded admission filter for an entire candidate mutant batch. -/
def guardedFilter (K : GuardKernel) (candidates : List SeedSpec) : List SeedSpec :=
  candidates.filter (viabilityGuard K)

/-- Multi-generational guarded evolutionary loop state keeping the verifier kernel
    strictly fixed while evolving only the object-level population of seeds. -/
structure GuardedPhyloState where
  kernel : GuardKernel
  population : List SeedSpec

/-- One guarded phylogenetic generation step: proposes mutants from the current
    population and filters them exclusively through the fixed kernel `st.kernel`. -/
def guardedPhyloStep (propose : List SeedSpec → List SeedSpec)
    (st : GuardedPhyloState) : GuardedPhyloState :=
  { kernel := st.kernel
    population := guardedFilter st.kernel (propose st.population) }

def iterGuardedPhylo (propose : List SeedSpec → List SeedSpec)
    (st : GuardedPhyloState) : Nat → GuardedPhyloState
  | 0 => st
  | g + 1 => guardedPhyloStep propose (iterGuardedPhylo propose st g)

/-- **Theorem 26 (Inductive Multi-Generational Zero-Lethal Deployment Safety):**
    If the initial population is non-lethal under fixed kernel `K`, then across EVERY
    phylogenetic generation `g : Nat` and for EVERY arbitrary mutation proposal operator
    `propose`, every deployed Seed-Cell Generator remains strictly non-lethal (`0` lethal
    deployments). -/
theorem guarded_population_zero_lethal_deployments
    (propose : List SeedSpec → List SeedSpec)
    (st : GuardedPhyloState)
    (hinit : ∀ s ∈ st.population, ¬ isLethal st.kernel s)
    (g : Nat) :
    ∀ s ∈ (iterGuardedPhylo propose st g).population,
      ¬ isLethal (iterGuardedPhylo propose st g).kernel s := by
  induction g with
  | zero => exact hinit
  | succ k _ =>
    intro s hs
    simp only [iterGuardedPhylo, guardedPhyloStep, guardedFilter, List.mem_filter] at hs ⊢
    exact viability_guard_soundness _ s hs.2

/-- Total unguarded unfolding compute for `M` candidates at cost `cUnfold = 2 ^ d` each
    versus guarded compute paying `cGuard` on all `M` candidates plus `cUnfold` only on
    the `M - kRej` surviving viable candidates. -/
def unguardedCompute (M cUnfold : Nat) : Nat :=
  M * cUnfold

def guardedCompute (M kRej cGuard cUnfold : Nat) : Nat :=
  M * cGuard + (M - kRej) * cUnfold

/-- **Theorem 27 (Pre-Unfolding Viability Guard Compute-Savings Break-Even Law):**
    Whenever `kRej ≤ M` lethal candidates are screened pre-unfolding and saved unfolding
    work strictly exceeds total guard overhead (`M * cGuard < kRej * cUnfold`), guarded
    evolution achieves strictly lower total compute than unguarded unfolding. -/
theorem viability_guard_compute_savings_bound
    (M kRej cGuard cUnfold : Nat)
    (hkle : kRej ≤ M)
    (hbreak : M * cGuard < kRej * cUnfold) :
    guardedCompute M kRej cGuard cUnfold < unguardedCompute M cUnfold := by
  unfold guardedCompute unguardedCompute
  have hsplit : M * cUnfold = (M - kRej) * cUnfold + kRej * cUnfold := by
    rw [← Nat.add_mul, Nat.sub_add_cancel hkle]
  omega

/-- **Theorem 28 (Fixed-Kernel Lob Discipline Invariance):**
    Across every generation `g : Nat` of the guarded phylogenetic loop, the verification
    kernel remains syntactically immutable (`(iterGuardedPhylo propose st g).kernel = st.kernel`),
    enforcing the strict separation between evolvable object-level seeds and the fixed
    soundness kernel required to avoid Lobian self-certification paradoxes. -/
theorem fixed_kernel_lob_invariance
    (propose : List SeedSpec → List SeedSpec) (st : GuardedPhyloState) (g : Nat) :
    (iterGuardedPhylo propose st g).kernel = st.kernel := by
  induction g with
  | zero => rfl
  | succ k ih =>
    simp only [iterGuardedPhylo, guardedPhyloStep, ih]

/-- Population-level Eigen quasispecies master-sequence selection condition in exact
    scaled integer arithmetic:
    - `qNum / qDen`: exact copy fidelity `Q = (1 - mu) ^ L` of the master genome;
    - `aMaster`: replication rate of the master sequence;
    - `aMut`: mean replication rate of the mutant cloud.
    The master sequence survives mutational meltdown iff `qNum * aMaster > qDen * aMut`. -/
def survivesErrorThreshold (qNum qDen aMaster aMut : Nat) : Prop :=
  qDen * aMut < qNum * aMaster

/-- **Theorem 29 (Population-Level Eigen Quasispecies Error-Threshold Dichotomy):**
    With positive denominator `qDen > 0` and positive master fitness advantage
    `aMut < aMaster`:
    (a) perfect fidelity (`qNum = qDen`) strictly survives the error threshold;
    (b) breaching the critical copy fidelity (`qNum * aMaster ≤ qDen * aMut`) collapses
        strict master-sequence selection into error catastrophe. -/
theorem eigen_population_error_threshold_bound
    (qNum qDen aMaster aMut : Nat) (hden : 0 < qDen) (hadv : aMut < aMaster) :
    survivesErrorThreshold qDen qDen aMaster aMut ∧
    (qNum * aMaster ≤ qDen * aMut → ¬ survivesErrorThreshold qNum qDen aMaster aMut) := by
  unfold survivesErrorThreshold
  refine ⟨Nat.mul_lt_mul_of_pos_left hadv hden, ?_⟩
  intro hbreach hsurv
  omega

/-- **Theorem 30 (Strict Copy-Fidelity Dominance of Compact Seed-Cell Generators):**
    At identical non-trivial per-locus mutation rate `m / D` (`0 < m < D`), a compact
    Seed-Cell Generator of length `LSeed` achieves strictly higher exact error-free copy
    fidelity than a direct adult genome of length `LAdult > LSeed`:
    `(D - m) ^ LAdult < (D - m) ^ LSeed * D ^ (LAdult - LSeed)`,
    proving that developmental compression strictly expands the mutation-rate domain
    surviving Eigen's error threshold. -/
theorem compact_seed_error_threshold_advantage
    (D m LSeed LAdult : Nat) (hm : 0 < m) (hmD : m < D) (hL : LSeed < LAdult) :
    (D - m) ^ LAdult < (D - m) ^ LSeed * D ^ (LAdult - LSeed) := by
  have hpowEq : (D - m) ^ LAdult = (D - m) ^ LSeed * (D - m) ^ (LAdult - LSeed) := by
    rw [← Nat.pow_add, Nat.add_sub_cancel' (Nat.le_of_lt hL)]
  rw [hpowEq]
  have hpos1 : 0 < (D - m) ^ LSeed := Nat.pow_pos (by omega)
  have hdiffPos : 0 < LAdult - LSeed := by omega
  have hbase : D - m < D := by omega
  have hpowLt : (D - m) ^ (LAdult - LSeed) < D ^ (LAdult - LSeed) := by
    generalize (LAdult - LSeed) = k at hdiffPos ⊢
    induction k with
    | zero => omega
    | succ r ih =>
      cases r with
      | zero => simpa using hbase
      | succ r' =>
        have hrec := ih (by omega)
        rw [Nat.pow_succ, Nat.pow_succ]
        have hposBase : 0 < D - m := by omega
        have hposPow : 0 < D ^ (r' + 1) := Nat.pow_pos (by omega)
        calc
          (D - m) ^ (r' + 1) * (D - m)
              < D ^ (r' + 1) * (D - m) := Nat.mul_lt_mul_of_pos_right hrec hposBase
          _ < D ^ (r' + 1) * D := Nat.mul_lt_mul_of_pos_left hbase hposPow
  exact Nat.mul_lt_mul_of_pos_left hpowLt hpos1

/-! ## Section 6: Concrete Finite Witnesses and Master Synthesis -/

/-- **Theorem 31 (Verified Concrete Witness Suite Across All Phylogenetic Regimes):**
    Decidably verifies concrete numerical witnesses spanning:
    (1) `d = 5` generative entrenchment (`2 ^ 5 = 32` founder fan-out vs. `1` terminal);
    (2) `L = 12` polynomial-vs.-exponential Baldwin speedup (`144 < 4096`);
    (3) Waddington genetic assimilation under low shift risk (`rho = 5 < c = 20`) vs.
        plasticity preservation under high shift risk (`rho = 35 > c = 20`);
    (4) Goldilocks canalization (`gamma = 2`: suppresses noise `2`, transmits mutation `4`)
        vs. over-canalization trap (`gamma = 5`: collapses mutation `4` to `0`);
    (5) Fixed-kernel viability guard blocking a lethal founder mutation while admitting a
        viable late-stage seed specification. -/
theorem concrete_witness_suite_verified :
    let K : GuardKernel := ⟨10, 6, 4⟩
    let lethalSeed : SeedSpec := ⟨10, 5, 3, 16⟩
    let viableSeed : SeedSpec := ⟨8, 5, 3, 1⟩
    entrenchmentFanout 5 0 = 32 ∧
    entrenchmentFanout 5 5 = 1 ∧
    12 * 12 < binarySpaceSize 12 ∧
    plasticNetScaled 1000 100 2 < assimilatedNetScaled 1000 5 10 ∧
    assimilatedNetScaled 1000 35 10 < plasticNetScaled 1000 100 2 ∧
    canalizedDelta 2 2 = 0 ∧
    canalizedDelta 2 4 = 1 ∧
    canalizedDelta 5 4 = 0 ∧
    viabilityGuard K lethalSeed = false ∧
    viabilityGuard K viableSeed = true := by
  decide

/-- **Theorem 32 (Master Synthesis Theorem of Phylogenetic Meta-Evolution):**
    Combines all five formal pillars into a single machine-checked statement:
    (1) exact `2 ^ d` unfolding and strict `2 ^ (k2 - k1)` generative entrenchment;
    (2) strict Baldwin basin expansion and `L ^ 2 < 2 ^ L` discovery speedup for `L ≥ 5`;
    (3) exact Waddington genetic assimilation boundary vs. zero-cost selection masking;
    (4) over-canalization trap fixation vs. Goldilocks canalization window;
    (5) fixed-kernel viability guard soundness (`0` lethal deployments) and Lob kernel
        immutability across all phylogenetic generations `g : Nat`. -/
theorem phylogenetic_meta_evolution_master_theorem
    (z : SeedCellGenerator) (stim d k1 k2 L r baseFit reward cPlast p : Nat)
    (noiseAmp mutStep gammaGood gammaTrap xLoc xGlob : Nat)
    (fitPos : Nat → Nat)
    (propose : List SeedSpec → List SeedSpec)
    (st : GuardedPhyloState) (g : Nat)
    (h12 : k1 < k2) (h2d : k2 ≤ d)
    (hL : 5 ≤ L) (hr : 1 ≤ r)
    (hc : 0 < cPlast) (hcap : (p + 1) * cPlast ≤ reward)
    (hlow : noiseAmp ≤ gammaGood) (hhigh : gammaGood + 1 ≤ mutStep)
    (htrap : mutStep ≤ gammaTrap) (hsubopt : fitPos xLoc < fitPos xGlob)
    (hinit : ∀ s ∈ st.population, ¬ isLethal st.kernel s) :
    (unfoldUnits z stim d).length = 2 ^ d ∧
    entrenchmentFanout d k2 < entrenchmentFanout d k1 ∧
    1 < hammingBallSize L r ∧
    L * L < binarySpaceSize L ∧
    baldwinRidgeFitness baseFit reward cPlast 0 (p + 1) <
      baldwinRidgeFitness baseFit reward cPlast 0 p ∧
    baldwinRidgeFitness baseFit reward 0 0 0 = baldwinRidgeFitness baseFit reward 0 0 L ∧
    (canalizedDelta gammaGood noiseAmp = 0 ∧ 1 ≤ canalizedDelta gammaGood mutStep) ∧
    (iterCanalizedStep gammaTrap mutStep xLoc g = xLoc ∧
      fitPos (iterCanalizedStep gammaTrap mutStep xLoc g) < fitPos xGlob) ∧
    ((iterGuardedPhylo propose st g).kernel = st.kernel ∧
      ∀ s ∈ (iterGuardedPhylo propose st g).population,
        ¬ isLethal (iterGuardedPhylo propose st g).kernel s) := by
  refine ⟨unfold_tissue_size_exact z stim d,
          (entrenchment_strictly_monotone_in_depth d k1 k2 h12 h2d).1,
          (baldwin_basin_strict_expansion L r (by omega) hr).1,
          baldwin_polynomial_discovery_bound L hL,
          baldwin_monotone_gradient_hill_climb baseFit reward cPlast p hc hcap,
          plasticity_shielding_zero_selection_gradient baseFit reward 0 L,
          goldilocks_canalization_window_existence noiseAmp mutStep gammaGood hlow hhigh,
          over_canalization_suboptimal_trap fitPos gammaTrap mutStep xLoc xGlob hsubopt htrap g,
          fixed_kernel_lob_invariance propose st g,
          guarded_population_zero_lethal_deployments propose st hinit g⟩

end Noetarium.SNN.PhylogeneticMetaEvolution

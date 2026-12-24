import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Combinatorics.SimpleGraph.CycleGraph
import Mathlib.Combinatorics.SimpleGraph.DegreeSum
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Matrix.Basic
import Mathlib.Data.Rat.Defs
import Mathlib.Data.ZMod.Basic
import Mathlib.LinearAlgebra.FiniteDimensional.Lemmas
import Mathlib.LinearAlgebra.Matrix.Determinant.Basic
import Mathlib.LinearAlgebra.Matrix.Trace
import Mathlib.Tactic

/-!
# Noetarium.Category.MorphogeneticCultivation

Faithful (`F2`) algebraic, coalgebraic, homological, and control-geometric formalization
for Paper P20: *Morphogenetic Compression and Open-System Cultivation of Evolving
Projects: Algebraic, Control-Geometric, and Formal-Language Foundations of
High-Generative Seed Cells* (ADR 0246).

1. **Kraft Seed-Compression Bounds & Conditional Regeneration Threshold:**
   Proves the bounded-fanout seed-coverage bound `M * (1 - alpha) <= s * 2^b`
   (`kraft_seed_compression_bound`), the probabilistic disjoint-class transmission bound
   with an `s`-valued environmental side channel (`kraft_disjoint_class_transmission_bound`),
   the strengthened low-error bound `M <= s * 2^b` for `alpha < 1/2`
   (`kraft_low_error_injective_bound`), and the exact break-even threshold and adverse
   control for seed regeneration versus direct maintenance (`seed_regeneration_advantage_iff`,
   `seed_regeneration_adverse_control_loss`).
2. **Giry Open Coalgebra: Arrest vs. Malformation, Kozen Duality & Marked-Circle Survival:**
   Over finite sub-probability transition kernels `K : X -> Y -> Rat`, defines exact
   arrest mass, malformation mass, and viable mass; proves three-way conservation
   `arrest + malformation + viable = 1` (`coalgebra_three_way_mass_conservation`);
   separates pure arrest from pure malformation at equal viable mass
   (`arrest_vs_malformation_separation_witness`); proves exact Kozen forward-measure vs.
   backward-observable duality (`kozen_forward_backward_duality`) and its sequential
   composition (`composeKernel_subprob`, `kozen_compose_duality`); proves exact
   marked-circle `(1 - u)^n` original-generator survival decay alongside constant
   expected first Betti number (`marked_circle_survival_exact`,
   `marked_circle_betti_constant_vs_decay`); and proves the exact absorbing 3-tick survival
   probability `20/27` under mixed teratogenesis (`mixed_absorbing_survival_three_steps`).
3. **Exact Schur-Complement Transferred Differential & Symmetry-Protected Homology (`Prop 15`):**
   Formalizes a `2 x 2` block perturbed developmental differential `[[d_AA, x], [y, E]]`
   with invertible acyclic block `E != 0`, proving exact block elimination
   `D_eff = d_AA - x * E^-1 * y` (`schur_complement_transferred_diff`), exact `2 x 2`
   block LDU diagonalization (`schur_block_diagonalization`), determinant canalization
   characterization (`schur_canalization_iff_zero_transferred_diff`), the explicit mixed
   teratogenesis witness `S = -x * y != 0` (`mixed_teratogenesis_witness`), and `Prop 15`
   Schur-lemma symmetry-protected homology under `ZMod 2` parity actions for perturbations
   of arbitrary norm (`schur_equivariant_cross_zero`,
   `symmetry_protected_homology_norm_independent`,
   `prop15_adjacent_degree_irrep_protection`).
4. **Lie-Bracket Stimulus Order & Timing Sensitivity (`Prop 16`):**
   Over `2 x 2` rational linear developmental and stimulus generators `R_dev, E_stim`,
   proves the exact commutator law `step(dt, R) * step(dt, E) - step(dt, E) * step(dt, R)
   = dt^2 * [R, E]` (`step_order_commutator_exact`), the exact sensitivity equivalence
   (`step_order_sensitivity_iff`), the second-order truncated flow expansion
   (`flow2_order_commutator_expansion`), commuting order invariance
   (`commuting_generators_order_invariant`), and an explicit non-commuting developmental
   witness (`lie_bracket_order_sensitivity_witness`).
5. **Higher `A_infinity` / Triple Massey Obstruction Algebra:**
   Constructs an explicit 3-block developmental chain complex whose resolvent
   `(I + h * delta)` terminates exactly via nilpotency `(h * delta)^3 = 0`
   (`massey3_nilpotent_resolvent_exact`), where first-order and second-order transferred
   differentials vanish identically (`m_1 = m_2 = 0`) while the triple Massey obstruction
   `m_3 = alpha * beta * gamma = det(d_0 + delta)` collapses homology
   (`triple_massey_transfer_vanishes_below_order_three`), escapes all single and pairwise
   safety tests (`triple_massey_escapes_all_pairwise_tests`), and is protected by `ZMod 2`
   parity equivariance (`triple_massey_parity_symmetry_protection`).
6. **Discrete Turing Instability & Reaction-Diffusion Dispersion Criterion:**
   Formalizes the 2-species activator-inhibitor dispersion matrix `M(lam) = J - lam * diag(Du, Dv)`,
   proving equal-diffusion impossibility (`turing_equal_diffusion_impossible`), the exact
   differential-diffusion destabilization equivalence
   (`turing_instability_iff_differential_diffusion`), and a concrete activator-inhibitor
   witness paired with its matched equal-diffusion control
   (`turing_activator_inhibitor_witness`).
7. **Multi-Stage Giry Conservation, Dobrushin Contraction, Lie Identities & Invariant Birth:**
   Proves exact multi-step sub-probability mass conservation and monotone arrest accumulation
   (`multi_step_coalgebra_mass_conservation`), one-step and `k`-step exponential Dobrushin
   contraction (`dobrushin_one_step_oscillation_contraction`,
   `dobrushin_multi_step_exponential_contraction`), general `n x n` stimulus-order
   non-commutativity equivalence and the Lie-algebraic Jacobi identity
   (`stimulus_order_noncommutativity_iff_bracket`, `lie_bracket_jacobi_identity`), and the
   exact carrier-enlarging invariant birth rank balance and inequality
   `dim coker(f) >= dim W - dim V` (`carrier_enlarging_invariant_birth_rank_inequality`).
-/

open scoped BigOperators Matrix

namespace Noetarium.Category.MorphogeneticCultivation

/-! ## Section 1: Kraft Seed-Compression Bounds & Regeneration Crossover -/

/-- Theorem 1 (`kraft_seed_compression_bound`):
If a finite seed library `seeds` of at most `2^b` seeds generates at most `s` distinct
mature phenotypes per seed, and the union of cultivated phenotypes covers at least a
`(1 - alpha)` fraction of `M` distinct target phenotypes, then
`M * (1 - alpha) <= s * 2^b`. -/
theorem kraft_seed_compression_bound
    {Z P : Type*} [DecidableEq P]
    (targets : Finset P) (seeds : Finset Z) (gen : Z → Finset P)
    (M b s : ℕ) (alpha : ℚ)
    (hM : targets.card = M)
    (hSeeds : seeds.card ≤ 2 ^ b)
    (hFanout : ∀ z ∈ seeds, (gen z).card ≤ s)
    (hCover : (targets.card : ℚ) * (1 - alpha) ≤ ((targets ∩ seeds.biUnion gen).card : ℚ)) :
    (M : ℚ) * (1 - alpha) ≤ (s : ℚ) * ((2 ^ b : ℕ) : ℚ) := by
  rw [← hM]
  have hInter : (targets ∩ seeds.biUnion gen).card ≤ (seeds.biUnion gen).card :=
    Finset.card_le_card Finset.inter_subset_right
  have hUnion : (seeds.biUnion gen).card ≤ ∑ z ∈ seeds, (gen z).card :=
    Finset.card_biUnion_le
  have hSum : ∑ z ∈ seeds, (gen z).card ≤ ∑ _z ∈ seeds, s :=
    Finset.sum_le_sum (fun z hz => hFanout z hz)
  have hSumConst : (∑ _z ∈ seeds, s) = seeds.card * s := by
    simp
  have hMul : seeds.card * s ≤ 2 ^ b * s := Nat.mul_le_mul_right s hSeeds
  have hCardNat : (targets ∩ seeds.biUnion gen).card ≤ s * 2 ^ b := by
    calc
      (targets ∩ seeds.biUnion gen).card ≤ (seeds.biUnion gen).card := hInter
      _ ≤ ∑ z ∈ seeds, (gen z).card := hUnion
      _ ≤ ∑ _z ∈ seeds, s := hSum
      _ = seeds.card * s := hSumConst
      _ ≤ 2 ^ b * s := hMul
      _ = s * 2 ^ b := Nat.mul_comm _ _
  have hCardQ : ((targets ∩ seeds.biUnion gen).card : ℚ) ≤ ((s * 2 ^ b : ℕ) : ℚ) := by
    exact_mod_cast hCardNat
  have hCast : ((s * 2 ^ b : ℕ) : ℚ) = (s : ℚ) * ((2 ^ b : ℕ) : ℚ) := by
    push_cast
    rfl
  exact le_trans hCover (hCast ▸ hCardQ)

/-- Theorem 2 (`kraft_disjoint_class_transmission_bound`):
Probabilistic Kraft bound with an `s`-valued environmental side channel.
Suppose `M` distinct parent phenotypes have pairwise disjoint acceptable output classes
`good i`, each assigned a seed-environment pair `(seedOf i, envOf i)` from `seeds x envs`
with `seeds.card <= 2^b` and `envs.card <= s`, achieving success probability at least
`1 - alpha` under sub-probability kernel `P`. Then `M * (1 - alpha) <= s * 2^b`. -/
theorem kraft_disjoint_class_transmission_bound
    {Z E Y : Type*} [DecidableEq Z] [DecidableEq E] [DecidableEq Y] [Fintype Y]
    (M b s : ℕ) (alpha : ℚ)
    (seeds : Finset Z) (envs : Finset E)
    (hSeeds : seeds.card ≤ 2 ^ b)
    (hEnvs : envs.card ≤ s)
    (good : Fin M → Finset Y)
    (hDisj : ∀ i j : Fin M, i ≠ j → Disjoint (good i) (good j))
    (P : Z → E → Y → ℚ)
    (hNonneg : ∀ z e y, 0 ≤ P z e y)
    (hSubprob : ∀ z e, ∑ y : Y, P z e y ≤ 1)
    (seedOf : Fin M → Z) (envOf : Fin M → E)
    (hSeedMem : ∀ i, seedOf i ∈ seeds)
    (hEnvMem : ∀ i, envOf i ∈ envs)
    (hSucc : ∀ i : Fin M, 1 - alpha ≤ ∑ y ∈ good i, P (seedOf i) (envOf i) y) :
    (M : ℚ) * (1 - alpha) ≤ (s : ℚ) * ((2 ^ b : ℕ) : ℚ) := by
  let pairs : Finset (Z × E) := seeds ×ˢ envs
  let assign : Fin M → Z × E := fun i => (seedOf i, envOf i)
  have hAssignMem : ∀ i ∈ (Finset.univ : Finset (Fin M)), assign i ∈ pairs := by
    intro i _
    exact Finset.mem_product.mpr ⟨hSeedMem i, hEnvMem i⟩
  have hSumLower :
      (M : ℚ) * (1 - alpha) ≤ ∑ i : Fin M, ∑ y ∈ good i, P (seedOf i) (envOf i) y := by
    calc
      (M : ℚ) * (1 - alpha) = ∑ _i : Fin M, (1 - alpha) := by
        simp
        ring
      _ ≤ ∑ i : Fin M, ∑ y ∈ good i, P (seedOf i) (envOf i) y :=
        Finset.sum_le_sum (fun i _ => hSucc i)
  have hFiberLeOne :
      ∀ ze ∈ pairs,
        ∑ i ∈ (Finset.univ : Finset (Fin M)).filter (fun i => assign i = ze),
          ∑ y ∈ good i, P (seedOf i) (envOf i) y ≤ 1 := by
    intro ze _
    let fiber := (Finset.univ : Finset (Fin M)).filter (fun i => assign i = ze)
    have hEqFiber :
        ∑ i ∈ fiber, ∑ y ∈ good i, P (seedOf i) (envOf i) y =
          ∑ i ∈ fiber, ∑ y ∈ good i, P ze.1 ze.2 y := by
      refine Finset.sum_congr rfl ?_
      intro i hi
      have hEq : assign i = ze := (Finset.mem_filter.mp hi).2
      have h1 : seedOf i = ze.1 := congrArg Prod.fst hEq
      have h2 : envOf i = ze.2 := congrArg Prod.snd hEq
      simp [h1, h2]
    rw [hEqFiber]
    have hPairwise : (fiber : Set (Fin M)).PairwiseDisjoint good := by
      intro i _ j _ hij
      exact hDisj i j hij
    rw [← Finset.sum_biUnion hPairwise]
    have hSub : ∑ y ∈ fiber.biUnion good, P ze.1 ze.2 y ≤ ∑ y : Y, P ze.1 ze.2 y :=
      Finset.sum_le_univ_sum_of_nonneg (fun y => hNonneg ze.1 ze.2 y)
    exact le_trans hSub (hSubprob ze.1 ze.2)
  have hGroup :
      ∑ i : Fin M, ∑ y ∈ good i, P (seedOf i) (envOf i) y =
        ∑ ze ∈ pairs,
          ∑ i ∈ (Finset.univ : Finset (Fin M)).filter (fun i => assign i = ze),
            ∑ y ∈ good i, P (seedOf i) (envOf i) y := by
    symm
    exact Finset.sum_fiberwise_of_maps_to hAssignMem
      (fun i => ∑ y ∈ good i, P (seedOf i) (envOf i) y)
  have hSumUpper :
      ∑ i : Fin M, ∑ y ∈ good i, P (seedOf i) (envOf i) y ≤ (pairs.card : ℚ) := by
    rw [hGroup]
    calc
      ∑ ze ∈ pairs,
          ∑ i ∈ (Finset.univ : Finset (Fin M)).filter (fun i => assign i = ze),
            ∑ y ∈ good i, P (seedOf i) (envOf i) y
          ≤ ∑ _ze ∈ pairs, (1 : ℚ) := Finset.sum_le_sum hFiberLeOne
      _ = (pairs.card : ℚ) := by simp
  have hPairsCard : pairs.card ≤ s * 2 ^ b := by
    calc
      pairs.card = seeds.card * envs.card := Finset.card_product seeds envs
      _ ≤ 2 ^ b * s := Nat.mul_le_mul hSeeds hEnvs
      _ = s * 2 ^ b := Nat.mul_comm _ _
  have hPairsQ : (pairs.card : ℚ) ≤ (s : ℚ) * ((2 ^ b : ℕ) : ℚ) := by
    have hNat : (pairs.card : ℚ) ≤ ((s * 2 ^ b : ℕ) : ℚ) := by exact_mod_cast hPairsCard
    simpa [Nat.cast_mul] using hNat
  exact le_trans hSumLower (le_trans hSumUpper hPairsQ)

/-- Theorem 3 (`kraft_low_error_injective_bound`):
When the failure tolerance satisfies `alpha < 1/2`, no two parents with pairwise disjoint
output classes can share the same `(seed, env)` pair, strengthening the integer bound to
`M <= s * 2^b`. -/
theorem kraft_low_error_injective_bound
    {Z E Y : Type*} [DecidableEq Z] [DecidableEq E] [DecidableEq Y] [Fintype Y]
    (M b s : ℕ) (alpha : ℚ)
    (hAlpha : alpha < 1 / 2)
    (seeds : Finset Z) (envs : Finset E)
    (hSeeds : seeds.card ≤ 2 ^ b)
    (hEnvs : envs.card ≤ s)
    (good : Fin M → Finset Y)
    (hDisj : ∀ i j : Fin M, i ≠ j → Disjoint (good i) (good j))
    (P : Z → E → Y → ℚ)
    (hNonneg : ∀ z e y, 0 ≤ P z e y)
    (hSubprob : ∀ z e, ∑ y : Y, P z e y ≤ 1)
    (seedOf : Fin M → Z) (envOf : Fin M → E)
    (hSeedMem : ∀ i, seedOf i ∈ seeds)
    (hEnvMem : ∀ i, envOf i ∈ envs)
    (hSucc : ∀ i : Fin M, 1 - alpha ≤ ∑ y ∈ good i, P (seedOf i) (envOf i) y) :
    M ≤ s * 2 ^ b := by
  let assign : Fin M → Z × E := fun i => (seedOf i, envOf i)
  have hInj : Function.Injective assign := by
    intro i j hEq
    by_contra hij
    have h1 : seedOf i = seedOf j := congrArg Prod.fst hEq
    have h2 : envOf i = envOf j := congrArg Prod.snd hEq
    have hSi : 1 - alpha ≤ ∑ y ∈ good i, P (seedOf j) (envOf j) y := by
      simpa [h1, h2] using hSucc i
    have hSj : 1 - alpha ≤ ∑ y ∈ good j, P (seedOf j) (envOf j) y := hSucc j
    have hUnion :
        ∑ y ∈ good i ∪ good j, P (seedOf j) (envOf j) y =
          (∑ y ∈ good i, P (seedOf j) (envOf j) y) +
          (∑ y ∈ good j, P (seedOf j) (envOf j) y) :=
      Finset.sum_union (hDisj i j hij)
    have hUnionLe : ∑ y ∈ good i ∪ good j, P (seedOf j) (envOf j) y ≤ 1 := by
      exact le_trans
        (Finset.sum_le_univ_sum_of_nonneg (fun y => hNonneg (seedOf j) (envOf j) y))
        (hSubprob (seedOf j) (envOf j))
    linarith
  have hCardLe : (Finset.univ : Finset (Fin M)).card ≤ (seeds ×ˢ envs).card := by
    refine Finset.card_le_card_of_injOn assign ?_ ?_
    · intro i _
      exact Finset.mem_product.mpr ⟨hSeedMem i, hEnvMem i⟩
    · intro i _ j _ hEq
      exact hInj hEq
  calc
    M = (Finset.univ : Finset (Fin M)).card := by simp
    _ ≤ (seeds ×ˢ envs).card := hCardLe
    _ = seeds.card * envs.card := Finset.card_product seeds envs
    _ ≤ 2 ^ b * s := Nat.mul_le_mul hSeeds hEnvs
    _ = s * 2 ^ b := Nat.mul_comm _ _

/-- Theorem 4 (`seed_regeneration_advantage_iff`):
Conditional germline bottleneck advantage across `m` future uses: paying one-time
reduction cost `c_r` and per-use regeneration cost `c_g + l_g` strictly beats direct
maintenance cost `c_p + l_p` per use if and only if
`m * ((c_p + l_p) - (c_g + l_g)) > c_r`. -/
theorem seed_regeneration_advantage_iff
    (m : ℕ) (c_r c_p l_p c_g l_g : ℚ) :
    c_r + (m : ℚ) * (c_g + l_g) < (m : ℚ) * (c_p + l_p) ↔
      c_r < (m : ℚ) * ((c_p + l_p) - (c_g + l_g)) := by
  constructor <;> intro h <;> linarith

/-- Theorem 5 (`seed_regeneration_adverse_control_loss`):
Honest adverse control: whenever seed reduction carries positive overhead `c_r > 0`
and either no per-use regeneration savings exist (`c_p + l_p <= c_g + l_g`) or
amortization stays at or below break-even (`m * ((c_p + l_p) - (c_g + l_g)) <= c_r`),
seed cultivation never beats direct maintenance (and strictly loses when per-use
savings are non-positive). -/
theorem seed_regeneration_adverse_control_loss
    (m : ℕ) (c_r c_p l_p c_g l_g : ℚ)
    (hCr : 0 < c_r)
    (hNoMargin : c_p + l_p ≤ c_g + l_g) :
    (m : ℚ) * (c_p + l_p) < c_r + (m : ℚ) * (c_g + l_g) := by
  have hm : (0 : ℚ) ≤ (m : ℚ) := Nat.cast_nonneg m
  have hMul : (m : ℚ) * (c_p + l_p) ≤ (m : ℚ) * (c_g + l_g) :=
    mul_le_mul_of_nonneg_left hNoMargin hm
  linarith

/-! ## Section 2: Giry Open Coalgebra, Kozen Duality & Marked-Circle Survival -/

/-- A finite sub-probability transition kernel modeling one open developmental step
in the finite Giry monad. Missing row mass represents developmental arrest. -/
structure SubProbKernel (X Y : Type*) [Fintype Y] where
  K : X → Y → ℚ
  nonneg : ∀ x y, 0 ≤ K x y
  row_sum_le_one : ∀ x, ∑ y : Y, K x y ≤ 1

/-- Arrest mass lost at state `x` (`1 - sum_y K x y`). -/
def arrestMass {X Y : Type*} [Fintype Y] (T : SubProbKernel X Y) (x : X) : ℚ :=
  1 - ∑ y : Y, T.K x y

/-- Viable mass landing inside the declared admissible phenotype subset `good`. -/
def viableMass {X Y : Type*} [Fintype Y] (T : SubProbKernel X Y)
    (good : Finset Y) (x : X) : ℚ :=
  ∑ y ∈ good, T.K x y

/-- Malformation mass completing into malformed outcomes `good^c`. -/
def malformationMass {X Y : Type*} [Fintype Y] [DecidableEq Y] (T : SubProbKernel X Y)
    (good : Finset Y) (x : X) : ℚ :=
  ∑ y ∈ goodᶜ, T.K x y

/-- Theorem 6 (`coalgebra_three_way_mass_conservation`):
For every finite sub-probability kernel `T`, admissible phenotype class `good`, and
state `x`, arrest mass, malformation mass, and viable mass are each nonnegative and
conserve total probability mass identically:
`arrestMass + malformationMass + viableMass = 1`. -/
theorem coalgebra_three_way_mass_conservation
    {X Y : Type*} [Fintype Y] [DecidableEq Y]
    (T : SubProbKernel X Y) (good : Finset Y) (x : X) :
    0 ≤ arrestMass T x ∧
    0 ≤ malformationMass T good x ∧
    0 ≤ viableMass T good x ∧
    arrestMass T x + malformationMass T good x + viableMass T good x = 1 := by
  have hArrest : 0 ≤ arrestMass T x := by
    unfold arrestMass
    linarith [T.row_sum_le_one x]
  have hMal : 0 ≤ malformationMass T good x :=
    Finset.sum_nonneg (fun y _ => T.nonneg x y)
  have hViab : 0 ≤ viableMass T good x :=
    Finset.sum_nonneg (fun y _ => T.nonneg x y)
  have hSplit :
      (∑ y ∈ good, T.K x y) + (∑ y ∈ goodᶜ, T.K x y) = ∑ y : Y, T.K x y :=
    Finset.sum_add_sum_compl good (fun y => T.K x y)
  refine ⟨hArrest, hMal, hViab, ?_⟩
  unfold arrestMass malformationMass viableMass
  linarith

/-- Theorem 7 (`arrest_vs_malformation_separation_witness`):
Two concrete finite Giry kernels over `Y = Fin 2` with `good = {0}` share identical
viable mass `1/2`, yet one loses mass purely to developmental arrest (`arrest = 1/2`,
`malformation = 0`) while the other completes with total mass `1` into pure teratogenic
malformation (`arrest = 0`, `malformation = 1/2`). -/
theorem arrest_vs_malformation_separation_witness :
    ∃ (T_arrest T_malform : SubProbKernel (Fin 1) (Fin 2)),
      let good : Finset (Fin 2) := {0}
      viableMass T_arrest good 0 = 1 / 2 ∧
      viableMass T_malform good 0 = 1 / 2 ∧
      arrestMass T_arrest 0 = 1 / 2 ∧
      malformationMass T_arrest good 0 = 0 ∧
      arrestMass T_malform 0 = 0 ∧
      malformationMass T_malform good 0 = 1 / 2 := by
  let T_arrest : SubProbKernel (Fin 1) (Fin 2) := {
    K := fun _ y => if y = 0 then (1 / 2 : ℚ) else 0
    nonneg := by
      intro _ y
      fin_cases y <;> norm_num
    row_sum_le_one := by
      intro _
      simp
      norm_num
  }
  let T_malform : SubProbKernel (Fin 1) (Fin 2) := {
    K := fun _ y => if y = 0 then (1 / 2 : ℚ) else (1 / 2 : ℚ)
    nonneg := by
      intro _ y
      fin_cases y <;> norm_num
    row_sum_le_one := by
      intro _
      simp
  }
  refine ⟨T_arrest, T_malform, ?_⟩
  have hCompl : ({0} : Finset (Fin 2))ᶜ = {1} := by decide
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
  · simp [viableMass, T_arrest]
  · simp [viableMass, T_malform]
  · simp [arrestMass, T_arrest]; norm_num
  · simp [malformationMass, hCompl, T_arrest]
  · simp [arrestMass, T_malform]
  · simp [malformationMass, hCompl, T_malform]

/-- Forward measure pushforward `mu K` along a transition kernel `K`. -/
def forwardPush {X Y : Type*} [Fintype X] (K : X → Y → ℚ) (mu : X → ℚ) (y : Y) : ℚ :=
  ∑ x : X, mu x * K x y

/-- Backward observable pullback `K f` along a transition kernel `K`. -/
def backwardPull {X Y : Type*} [Fintype Y] (K : X → Y → ℚ) (f : Y → ℚ) (x : X) : ℚ :=
  ∑ y : Y, K x y * f y

/-- Bilinear expectation pairing `<mu, f> = sum_x mu(x) * f(x)`. -/
def expect {X : Type*} [Fintype X] (mu : X → ℚ) (f : X → ℚ) : ℚ :=
  ∑ x : X, mu x * f x

/-- Theorem 8 (`kozen_forward_backward_duality`):
Exact Kozen duality between forward measure semantics (`mu K`) and backward
observable / predicate-transformer semantics (`K f`): `<mu K, f> = <mu, K f>`. -/
theorem kozen_forward_backward_duality
    {X Y : Type*} [Fintype X] [Fintype Y]
    (K : X → Y → ℚ) (mu : X → ℚ) (f : Y → ℚ) :
    expect (forwardPush K mu) f = expect mu (backwardPull K f) := by
  unfold expect forwardPush backwardPull
  calc
    ∑ y : Y, (∑ x : X, mu x * K x y) * f y
        = ∑ y : Y, ∑ x : X, (mu x * K x y) * f y := by
            refine Finset.sum_congr rfl (fun y _ => Finset.sum_mul _ _ _)
    _ = ∑ x : X, ∑ y : Y, (mu x * K x y) * f y := Finset.sum_comm
    _ = ∑ x : X, ∑ y : Y, mu x * (K x y * f y) := by
            refine Finset.sum_congr rfl (fun x _ => Finset.sum_congr rfl (fun y _ => mul_assoc _ _ _))
    _ = ∑ x : X, mu x * ∑ y : Y, K x y * f y := by
            refine Finset.sum_congr rfl (fun x _ => (Finset.mul_sum _ _ _).symm)

/-- Chapman-Kolmogorov sequential composition of two finite transition kernels. -/
def composeKernel {X Y Z : Type*} [Fintype Y]
    (K1 : X → Y → ℚ) (K2 : Y → Z → ℚ) (x : X) (z : Z) : ℚ :=
  ∑ y : Y, K1 x y * K2 y z

/-- Theorem 9 (`composeKernel_subprob`):
Sequential composition of finite sub-probability kernels preserves nonnegativity and
row-sum sub-probability (`sum_z (K1 * K2)(x, z) <= 1`). -/
theorem composeKernel_subprob
    {X Y Z : Type*} [Fintype Y] [Fintype Z]
    (T1 : SubProbKernel X Y) (T2 : SubProbKernel Y Z) :
    (∀ x z, 0 ≤ composeKernel T1.K T2.K x z) ∧
    (∀ x, ∑ z : Z, composeKernel T1.K T2.K x z ≤ 1) := by
  constructor
  · intro x z
    exact Finset.sum_nonneg (fun y _ => mul_nonneg (T1.nonneg x y) (T2.nonneg y z))
  · intro x
    unfold composeKernel
    calc
      ∑ z : Z, ∑ y : Y, T1.K x y * T2.K y z
          = ∑ y : Y, ∑ z : Z, T1.K x y * T2.K y z := Finset.sum_comm
      _ = ∑ y : Y, T1.K x y * ∑ z : Z, T2.K y z := by
            refine Finset.sum_congr rfl (fun y _ => (Finset.mul_sum _ _ _).symm)
      _ ≤ ∑ y : Y, T1.K x y * 1 := by
            refine Finset.sum_le_sum (fun y _ =>
              mul_le_mul_of_nonneg_left (T2.row_sum_le_one y) (T1.nonneg x y))
      _ = ∑ y : Y, T1.K x y := by simp
      _ ≤ 1 := T1.row_sum_le_one x

/-- Theorem 10 (`kozen_compose_duality`):
Functorial multi-step Kozen duality: two-step forward pushforward equals composed kernel
pairing and two-step backward observable pullback. -/
theorem kozen_compose_duality
    {X Y Z : Type*} [Fintype X] [Fintype Y] [Fintype Z]
    (K1 : X → Y → ℚ) (K2 : Y → Z → ℚ) (mu : X → ℚ) (f : Z → ℚ) :
    expect (forwardPush K2 (forwardPush K1 mu)) f =
      expect mu (backwardPull K1 (backwardPull K2 f)) := by
  rw [kozen_forward_backward_duality K2 (forwardPush K1 mu) f]
  rw [kozen_forward_backward_duality K1 mu (backwardPull K2 f)]

/-- Marked-circle replacement transition kernel on `Fin 2`:
state `0` retains the original marked 1-cycle generator; state `1` has filled the
original circle and replaced it by a new loop (absorbing loss of original generator
identity, while keeping first Betti number `beta_1 = 1` in both states). -/
def markedCircleKernel (u : ℚ) (x y : Fin 2) : ℚ :=
  if x = 0 then (if y = 0 then 1 - u else u)
  else (if y = 0 then 0 else 1)

/-- `n`-step forward distribution of the marked-circle replacement chain starting at
state `0` (original marked generator intact). -/
def markedCircleDist (u : ℚ) : ℕ → Fin 2 → ℚ
  | 0 => fun x => if x = 0 then 1 else 0
  | n + 1 => forwardPush (markedCircleKernel u) (markedCircleDist u n)

/-- Theorem 11 (`marked_circle_survival_exact`):
At every developmental step `n`, the exact probability that the original marked circle
generator survives unreplaced is `(1 - u)^n`, and the replaced-state probability is
`1 - (1 - u)^n`. -/
theorem marked_circle_survival_exact (u : ℚ) (n : ℕ) :
    markedCircleDist u n 0 = (1 - u) ^ n ∧
    markedCircleDist u n 1 = 1 - (1 - u) ^ n := by
  induction n with
  | zero =>
      simp [markedCircleDist]
  | succ k ih =>
      rcases ih with ⟨ih0, ih1⟩
      constructor
      · simp [markedCircleDist, forwardPush, markedCircleKernel, ih0, pow_succ]
      · simp [markedCircleDist, forwardPush, markedCircleKernel, Fin.sum_univ_two, ih0, ih1, pow_succ]
        ring

/-- Theorem 12 (`marked_circle_betti_constant_vs_decay`):
Scalar corollary of `marked_circle_graph_betti_vs_lineage_decay` below once the cycle
first Betti number `β₁(C_k) = 1` is substituted: for every replacement rate `u ∈ (0, 1]`
and every step `n ≥ 1`, the expected constant-`1` Betti readout stays `1`, while
original-generator survival strictly drops below `1` (`(1 - u)^n < 1`). -/
theorem marked_circle_betti_constant_vs_decay
    (u : ℚ) (n : ℕ) (hu0 : 0 < u) (hu1 : u ≤ 1) (hn : 1 ≤ n) :
    expect (markedCircleDist u n) (fun _ => (1 : ℚ)) = 1 ∧
    markedCircleDist u n 0 < 1 := by
  rcases marked_circle_survival_exact u n with ⟨h0, h1⟩
  constructor
  · simp [expect, Fin.sum_univ_two, h0, h1]
  · rw [h0]
    have hbase_nonneg : 0 ≤ 1 - u := by linarith
    have hbase_lt_one : 1 - u < 1 := by linarith
    exact pow_lt_one₀ hbase_nonneg hbase_lt_one (by omega)

/-- Arithmetic summary record `(V, E, C)` storing vertex count, edge count, and
    connected-component count (lightweight arithmetic helper; for the genuine graph-theoretic
    formalization directly on Mathlib's `SimpleGraph.cycleGraph k`, see
    `simpleGraphFirstBetti` and `simpleGraph_cycleGraph_vertex_edge_connected_betti` below). -/
structure CycleGraph where
  vertices : ℕ
  edges : ℕ
  components : ℕ
  deriving DecidableEq, Repr

/-- Arithmetic Euler-Poincaré first Betti formula `E - V + C` on a `(V, E, C)` count record. -/
def CycleGraph.firstBetti (G : CycleGraph) : ℤ :=
  (G.edges : ℤ) - (G.vertices : ℤ) + (G.components : ℤ)

/-- Arithmetic count triple `(k, k, 1)` corresponding to a connected `k`-cycle graph
    (verified from Mathlib's genuine `SimpleGraph.cycleGraph k` for every `k ≥ 3` in
    `simpleGraph_cycleGraph_vertex_edge_connected_betti`). -/
def kCycleGraph (k : ℕ) : CycleGraph :=
  { vertices := k, edges := k, components := 1 }

/-- Record-level developmental state map along the marked-circle replacement chain. -/
def markedCircleGraph (k₀ k₁ : ℕ) : Fin 2 → CycleGraph
  | 0 => kCycleGraph k₀
  | 1 => kCycleGraph k₁

/-- Arithmetic helper: the `(k, k, 1)` count record satisfies `k - k + 1 = 1`.
    For the genuine graph-theoretic proof on Mathlib's `SimpleGraph.cycleGraph k` (`k ≥ 3`),
    see `simpleGraph_cycleGraph_vertex_edge_connected_betti`. -/
theorem kCycleGraph_firstBetti_eq_one (k : ℕ) :
    (kCycleGraph k).firstBetti = 1 := by
  simp [CycleGraph.firstBetti, kCycleGraph]

/-- **Arithmetic-Record Marked-Circle Corollary (`marked_circle_graph_betti_vs_lineage_decay`):**
    Evaluates the `(V, E, C)` Euler-Poincaré formula on `kCycleGraph k₀` and `kCycleGraph k₁`
    along the marked-circle replacement chain. For the full graph-theoretic version directly on
    Mathlib's concrete `SimpleGraph.cycleGraph k₀` and `SimpleGraph.cycleGraph k₁` (`k₀, k₁ ≥ 3`),
    see `marked_circle_simpleGraph_betti_vs_lineage_decay` immediately below. -/
theorem marked_circle_graph_betti_vs_lineage_decay
    (k₀ k₁ : ℕ) (u : ℚ) (n : ℕ) (hu0 : 0 < u) (hu1 : u ≤ 1) (hn : 1 ≤ n) :
    (kCycleGraph k₀).firstBetti = 1 ∧
    (kCycleGraph k₁).firstBetti = 1 ∧
    expect (markedCircleDist u n) (fun x => ((markedCircleGraph k₀ k₁ x).firstBetti : ℚ)) = 1 ∧
    markedCircleDist u n 0 = (1 - u) ^ n ∧
    markedCircleDist u n 0 < 1 := by
  have hb0 : (kCycleGraph k₀).firstBetti = 1 := kCycleGraph_firstBetti_eq_one k₀
  have hb1 : (kCycleGraph k₁).firstBetti = 1 := kCycleGraph_firstBetti_eq_one k₁
  have hFn : (fun x : Fin 2 => ((markedCircleGraph k₀ k₁ x).firstBetti : ℚ)) = fun _ => (1 : ℚ) := by
    funext x
    fin_cases x
    · simp [markedCircleGraph, hb0]
    · simp [markedCircleGraph, hb1]
  rcases marked_circle_survival_exact u n with ⟨hSurv, _⟩
  rcases marked_circle_betti_constant_vs_decay u n hu0 hu1 hn with ⟨hExp, hLt⟩
  refine ⟨hb0, hb1, ?_, hSurv, hLt⟩
  rw [hFn]
  exact hExp

/-- Exact Euler-Poincaré first Betti number (cyclomatic number)
    `β₁(G) = |E(G)| - |V(G)| + b₀(G)` defined directly on any finite Mathlib `SimpleGraph V`
    from its actual edge cardinality `G.edgeFinset.card`, vertex cardinality `Fintype.card V`,
    and connected-component count `Nat.card G.ConnectedComponent`. -/
noncomputable def simpleGraphFirstBetti {V : Type*} [Fintype V] [DecidableEq V]
    (G : SimpleGraph V) [DecidableRel G.Adj] : ℤ :=
  (G.edgeFinset.card : ℤ) - (Fintype.card V : ℤ) + (Nat.card G.ConnectedComponent : ℤ)

/-- Genuine Mathlib `SimpleGraph.cycleGraph`-valued first Betti readout along the two states
    of the marked-circle replacement chain: state `0` carries `SimpleGraph.cycleGraph k₀` and
    state `1` carries `SimpleGraph.cycleGraph k₁`. -/
noncomputable def markedCircleSimpleGraphBetti (k₀ k₁ : ℕ) : Fin 2 → ℤ
  | 0 => simpleGraphFirstBetti (SimpleGraph.cycleGraph k₀)
  | 1 => simpleGraphFirstBetti (SimpleGraph.cycleGraph k₁)

/-- **Phase VII Genuine `SimpleGraph` Cycle Betti Theorem (`simpleGraph_cycleGraph_vertex_edge_connected_betti`):**
    Directly on Mathlib's concrete cycle graph `SimpleGraph.cycleGraph k : SimpleGraph (Fin k)`
    (whose vertex type `Fin k` is canonically identical to `ZMod k` for `k ≥ 1`), proves for
    every `k ≥ 3`:
    (a) `Fintype.card (Fin k) = k`,
    (b) `(SimpleGraph.cycleGraph k).edgeFinset.card = k` (derived via the handshaking lemma
        from 2-regularity `cycleGraph_degree_three_le`),
    (c) `(SimpleGraph.cycleGraph k).Connected`,
    (d) `Nat.card (SimpleGraph.cycleGraph k).ConnectedComponent = 1`,
    (e) `simpleGraphFirstBetti (SimpleGraph.cycleGraph k) = 1`, and
    (f) `((SimpleGraph.cycleGraph k).edgeFinset.card : ℤ) - (Fintype.card (Fin k) : ℤ) + 1 = 1`. -/
theorem simpleGraph_cycleGraph_vertex_edge_connected_betti
    (k : ℕ) (hk : 3 ≤ k) :
    Fintype.card (Fin k) = k ∧
    (SimpleGraph.cycleGraph k).edgeFinset.card = k ∧
    (SimpleGraph.cycleGraph k).Connected ∧
    Nat.card (SimpleGraph.cycleGraph k).ConnectedComponent = 1 ∧
    simpleGraphFirstBetti (SimpleGraph.cycleGraph k) = 1 ∧
    ((SimpleGraph.cycleGraph k).edgeFinset.card : ℤ) - (Fintype.card (Fin k) : ℤ) + 1 = 1 := by
  obtain ⟨m, rfl⟩ := Nat.exists_eq_add_of_le' hk
  have hVert : Fintype.card (Fin (m + 3)) = m + 3 := Fintype.card_fin (m + 3)
  have hHand := SimpleGraph.sum_degrees_eq_twice_card_edges (G := SimpleGraph.cycleGraph (m + 3))
  have hDegSum : ∑ v : Fin (m + 3), (SimpleGraph.cycleGraph (m + 3)).degree v = 2 * (m + 3) := by
    have hDeg : ∀ v : Fin (m + 3), (SimpleGraph.cycleGraph (m + 3)).degree v = 2 :=
      fun _ => SimpleGraph.cycleGraph_degree_three_le
    simp [hDeg, mul_comm]
  have hEdge : (SimpleGraph.cycleGraph (m + 3)).edgeFinset.card = m + 3 := by
    omega
  have hConn : (SimpleGraph.cycleGraph (m + 3)).Connected := by
    change (SimpleGraph.cycleGraph ((m + 2) + 1)).Connected
    exact SimpleGraph.connected_cycleGraph_add_one
  have hComp : Nat.card (SimpleGraph.cycleGraph (m + 3)).ConnectedComponent = 1 :=
    SimpleGraph.card_connectedComponent_eq_one_iff.mpr hConn
  have hBettiArith :
      ((SimpleGraph.cycleGraph (m + 3)).edgeFinset.card : ℤ) -
        (Fintype.card (Fin (m + 3)) : ℤ) + 1 = 1 := by
    rw [hEdge, hVert]
    ring
  have hBetti : simpleGraphFirstBetti (SimpleGraph.cycleGraph (m + 3)) = 1 := by
    unfold simpleGraphFirstBetti
    rw [hComp]
    exact hBettiArith
  exact ⟨hVert, hEdge, hConn, hComp, hBetti, hBettiArith⟩

/-- **Phase VII Genuine `SimpleGraph` Marked-Circle Invariance vs. Lineage Decay
    (`marked_circle_simpleGraph_betti_vs_lineage_decay`):**
    Along the marked-circle replacement chain where state `0` carries Mathlib's concrete
    `SimpleGraph.cycleGraph k₀` and state `1` carries `SimpleGraph.cycleGraph k₁`
    (`k₀ ≥ 3`, `k₁ ≥ 3`), both graphs are proved connected with `|E| = |V| = kᵢ` and actual
    first Betti number `simpleGraphFirstBetti = 1`; the expected actual `SimpleGraph` first
    Betti number stays identically `1` for every replacement rate `u ∈ (0, 1]` and step
    `n ≥ 1`, while original marked-generator survival strictly decays as `(1 - u)^n < 1`. -/
theorem marked_circle_simpleGraph_betti_vs_lineage_decay
    (k₀ k₁ : ℕ) (hk₀ : 3 ≤ k₀) (hk₁ : 3 ≤ k₁)
    (u : ℚ) (n : ℕ) (hu0 : 0 < u) (hu1 : u ≤ 1) (hn : 1 ≤ n) :
    (SimpleGraph.cycleGraph k₀).Connected ∧
    (SimpleGraph.cycleGraph k₁).Connected ∧
    simpleGraphFirstBetti (SimpleGraph.cycleGraph k₀) = 1 ∧
    simpleGraphFirstBetti (SimpleGraph.cycleGraph k₁) = 1 ∧
    expect (markedCircleDist u n) (fun x => (markedCircleSimpleGraphBetti k₀ k₁ x : ℚ)) = 1 ∧
    markedCircleDist u n 0 = (1 - u) ^ n ∧
    markedCircleDist u n 0 < 1 := by
  have h0 := simpleGraph_cycleGraph_vertex_edge_connected_betti k₀ hk₀
  have h1 := simpleGraph_cycleGraph_vertex_edge_connected_betti k₁ hk₁
  have hFn : (fun x : Fin 2 => (markedCircleSimpleGraphBetti k₀ k₁ x : ℚ)) = fun _ => (1 : ℚ) := by
    funext x
    fin_cases x
    · simp [markedCircleSimpleGraphBetti, h0.2.2.2.2.1]
    · simp [markedCircleSimpleGraphBetti, h1.2.2.2.2.1]
  rcases marked_circle_survival_exact u n with ⟨hSurv, _⟩
  rcases marked_circle_betti_constant_vs_decay u n hu0 hu1 hn with ⟨hExp, hLt⟩
  refine ⟨h0.2.2.1, h1.2.2.1, h0.2.2.2.2.1, h1.2.2.2.2.1, ?_, hSurv, hLt⟩
  rw [hFn]
  exact hExp

/-- Absorbing mixed-teratogenesis 2-state survival kernel `K = [[1 - r, r], [0, 1 - s]]`
from P20 Foundations: state `0` (clean), state `1` (persistent `X` set; a subsequent `Y`
with probability `s` absorbs into teratogenic failure). -/
def mixedAbsorbingKernel (r s : ℚ) (x y : Fin 2) : ℚ :=
  if x = 0 then (if y = 0 then 1 - r else r)
  else (if y = 0 then 0 else 1 - s)

/-- `n`-step sub-probability survival vector of the absorbing mixed-teratogenesis chain. -/
def mixedAbsorbingDist (r s : ℚ) : ℕ → Fin 2 → ℚ
  | 0 => fun x => if x = 0 then 1 else 0
  | n + 1 => forwardPush (mixedAbsorbingKernel r s) (mixedAbsorbingDist r s n)

/-- Theorem 13 (`mixed_absorbing_survival_three_steps`):
Exact 3-tick survival probability of the absorbing mixed-teratogenesis chain at
`r = s = 1/3` equals `20/27`. -/
theorem mixed_absorbing_survival_three_steps :
    expect (mixedAbsorbingDist (1 / 3) (1 / 3) 3) (fun _ => (1 : ℚ)) = 20 / 27 := by
  simp [expect, mixedAbsorbingDist, forwardPush, mixedAbsorbingKernel, Fin.sum_univ_two]
  norm_num

/-! ## Section 3: Exact Schur-Complement Transferred Differential & Symmetry Protection (`Prop 15`) -/

/-- Exact Schur-complement transferred differential `D_eff = d_AA - x * E^-1 * y`
obtained by eliminating an invertible high-frequency / acyclic block `E != 0` from the
`2 x 2` block perturbed developmental differential `[[d_AA, x], [y, E]]`. -/
def schurDiff {F : Type*} [Field F] (d_AA x y E : F) : F :=
  d_AA - x * E⁻¹ * y

/-- `2 x 2` block developmental differential matrix `[[d_AA, x], [y, E]]`. -/
def blockDiff {F : Type*} (d_AA x y E : F) : Matrix (Fin 2) (Fin 2) F :=
  !![d_AA, x; y, E]

/-- Lifted inclusion vector `I(u) = (u, -E^-1 * y * u)` mapping `H_1` into `H_1 (+) L_1`. -/
def schurLift {F : Type*} [Field F] (y E u : F) : Fin 2 → F :=
  ![u, -(E⁻¹ * y * u)]

/-- Theorem 14 (`schur_complement_transferred_diff`):
Eliminating the invertible acyclic block `E != 0` via the lifted inclusion `schurLift`
annihilates the `B_0` component identically and restricts the perturbed differential
exactly to `D_eff = d_AA - x * E^-1 * y` on `H_0`. -/
theorem schur_complement_transferred_diff
    {F : Type*} [Field F] (d_AA x y E u : F) (hE : E ≠ 0) :
    blockDiff d_AA x y E *ᵥ schurLift y E u = ![schurDiff d_AA x y E * u, 0] := by
  ext i
  fin_cases i
  · simp [blockDiff, schurLift, schurDiff, Matrix.mulVec, dotProduct, Fin.sum_univ_two]
    ring
  · simp [blockDiff, schurLift, Matrix.mulVec, dotProduct, Fin.sum_univ_two]
    field_simp [hE]
    ring

/-- Theorem 15 (`schur_block_diagonalization`):
Exact `2 x 2` LDU block diagonalization reducing `[[d_AA, x], [y, E]]` to
`diag(D_eff, E)` for every invertible block `E != 0`. -/
theorem schur_block_diagonalization
    {F : Type*} [Field F] (d_AA x y E : F) (hE : E ≠ 0) :
    (!![(1 : F), -(x * E⁻¹); 0, 1]) * blockDiff d_AA x y E * (!![(1 : F), 0; -(E⁻¹ * y), 1]) =
      !![schurDiff d_AA x y E, 0; 0, E] := by
  ext i j
  fin_cases i <;> fin_cases j <;>
    simp [blockDiff, schurDiff, Matrix.mul_apply, Fin.sum_univ_two] <;>
    field_simp [hE] <;>
    ring

/-- Theorem 16 (`schur_canalization_iff_zero_transferred_diff`):
For any invertible acyclic block `E != 0`, `det(blockDiff d_AA x y E) = E * D_eff`, so
exact canalization (kernel preservation `det = 0`) holds if and only if the exact
Schur-complement transferred differential vanishes (`D_eff = 0`), independent of any
norm bound on `x` or `y`. -/
theorem schur_canalization_iff_zero_transferred_diff
    {F : Type*} [Field F] (d_AA x y E : F) (hE : E ≠ 0) :
    (blockDiff d_AA x y E).det = E * schurDiff d_AA x y E ∧
    ((blockDiff d_AA x y E).det = 0 ↔ schurDiff d_AA x y E = 0) := by
  have hDet : (blockDiff d_AA x y E).det = E * schurDiff d_AA x y E := by
    simp [blockDiff, schurDiff, Matrix.det_fin_two]
    have h2 : E * E⁻¹ = 1 := mul_inv_cancel₀ hE
    calc
      d_AA * E - x * y = E * d_AA - (E * E⁻¹) * (x * y) := by rw [h2]; ring
      _ = E * (d_AA - x * E⁻¹ * y) := by ring
  refine ⟨hDet, ?_⟩
  rw [hDet]
  constructor
  · intro h
    rcases mul_eq_zero.mp h with hE0 | hS0
    · exact absurd hE0 hE
    · exact hS0
  · intro hS0
    rw [hS0, mul_zero]

/-- Theorem 17 (`mixed_teratogenesis_witness`):
On the developmental complex `D(x, y) = [[0, x], [y, 1]]`, the exact transferred
differential is `S = -x * y`: either cross-coupling acting alone (`y = 0` or `x = 0`)
preserves canalization (`S = 0`) at arbitrary magnitude, yet any pair of nonzero
cross-couplings `x != 0, y != 0` composes through the acyclic pivot `E = 1` to yield
`S = -(x * y) != 0`, breaking canalization at second order even while `d_AA = 0`. -/
theorem mixed_teratogenesis_witness {F : Type*} [Field F] (x y : F) :
    schurDiff (0 : F) x y 1 = -(x * y) ∧
    schurDiff (0 : F) x 0 1 = 0 ∧
    schurDiff (0 : F) 0 y 1 = 0 ∧
    (x ≠ 0 → y ≠ 0 → schurDiff (0 : F) x y 1 ≠ 0) := by
  have hS : schurDiff (0 : F) x y 1 = -(x * y) := by
    simp [schurDiff]
  refine ⟨hS, by simp [schurDiff], by simp [schurDiff], ?_⟩
  intro hx hy
  rw [hS]
  exact neg_ne_zero.mpr (mul_ne_zero hx hy)

/-- `ZMod 2` parity representation action on a rational vector space:
`parity = 1` gives the trivial irrep; `parity = -1` gives the sign irrep. -/
def parityAct (sign : ℚ) (g : ZMod 2) (v : ℚ) : ℚ :=
  if g = 0 then v else sign * v

/-- Equivariance of a rational linear map `f` between parity irreps `signDom` and
`signCod`: `f(g . v) = g . f(v)` for every `g : ZMod 2` and `v : ℚ`. -/
def IsParityEquivariant (signDom signCod : ℚ) (f : ℚ →ₗ[ℚ] ℚ) : Prop :=
  ∀ (g : ZMod 2) (v : ℚ), f (parityAct signDom g v) = parityAct signCod g (f v)

/-- Theorem 18 (`schur_equivariant_cross_zero`):
Schur's lemma for `ZMod 2` parity irreps: ANY `ZMod 2`-equivariant rational linear map
between the trivial irrep `A` (`+1`) and the sign irrep `B` (`-1`) in either direction
is identically zero, regardless of its norm. -/
theorem schur_equivariant_cross_zero :
    (∀ f : ℚ →ₗ[ℚ] ℚ, IsParityEquivariant 1 (-1) f → f = 0) ∧
    (∀ g : ℚ →ₗ[ℚ] ℚ, IsParityEquivariant (-1) 1 g → g = 0) := by
  constructor
  · intro f hf
    apply LinearMap.ext
    intro v
    have h1 := hf 1 v
    have hne : (1 : ZMod 2) ≠ 0 := by decide
    simp [parityAct, hne] at h1
    simp only [LinearMap.zero_apply]
    linarith
  · intro g hg
    apply LinearMap.ext
    intro v
    have h1 := hg 1 v
    have hne : (1 : ZMod 2) ≠ 0 := by decide
    simp [parityAct, hne, map_neg] at h1
    simp only [LinearMap.zero_apply]
    linarith

/-- Theorem 19 (`symmetry_protected_homology_norm_independent`):
Norm-independent symmetry protection (`Prop 15` block form): when the core homology block
`A` carries the trivial `ZMod 2` irrep (`+1`) and the auxiliary block `B` carries the
sign irrep (`-1`), EVERY equivariant perturbed differential `[[d_AA, x], [y, E]]` with
`E != 0` has vanishing cross-couplings (`x = 0`, `y = 0`), unchanged transferred
differential `D_eff = d_AA`, and preserved canalization criterion `det D = 0 <-> d_AA = 0`,
regardless of the norms of `d_AA`, `E`, `x`, or `y`. -/
theorem symmetry_protected_homology_norm_independent
    (d_AA x y E : ℚ) (hE : E ≠ 0)
    (hx : IsParityEquivariant (-1) 1 (LinearMap.mulLeft ℚ x))
    (hy : IsParityEquivariant 1 (-1) (LinearMap.mulLeft ℚ y)) :
    x = 0 ∧ y = 0 ∧ schurDiff d_AA x y E = d_AA ∧
      ((blockDiff d_AA x y E).det = 0 ↔ d_AA = 0) := by
  have hx0 : LinearMap.mulLeft ℚ x = 0 := schur_equivariant_cross_zero.2 _ hx
  have hy0 : LinearMap.mulLeft ℚ y = 0 := schur_equivariant_cross_zero.1 _ hy
  have hxv : x = 0 := by
    have := LinearMap.congr_fun hx0 1
    simpa using this
  have hyv : y = 0 := by
    have := LinearMap.congr_fun hy0 1
    simpa using this
  have hSchur : schurDiff d_AA x y E = d_AA := by
    simp [schurDiff, hxv, hyv]
  have hCan := (schur_canalization_iff_zero_transferred_diff d_AA x y E hE).2
  rw [hSchur] at hCan
  exact ⟨hxv, hyv, hSchur, hCan⟩

/-- Theorem 20 (`prop15_adjacent_degree_irrep_protection`):
Adjacent-degree `Prop 15` Schur-lemma protection: if `H_1` carries irrep `s1 in {+1, -1}`,
`H_0` carries the opposite irrep `-s1`, and the acyclic pair `(L_1, B_0)` carries any
shared irrep `eps in {+1, -1}` (allowing arbitrarily large equivariant `E != 0` and
arbitrarily large equivariant coupling on the matching sector), then EVERY equivariant
perturbation `(d_AA, x, y, E)` has `D_eff = 0` identically, independent of norm. -/
theorem prop15_adjacent_degree_irrep_protection
    (s1 eps d_AA x y E : ℚ)
    (hs1 : s1 = 1 ∨ s1 = -1)
    (heps : eps = 1 ∨ eps = -1)
    (hd : IsParityEquivariant s1 (-s1) (LinearMap.mulLeft ℚ d_AA))
    (hx : IsParityEquivariant eps (-s1) (LinearMap.mulLeft ℚ x))
    (hy : IsParityEquivariant s1 eps (LinearMap.mulLeft ℚ y)) :
    d_AA = 0 ∧ schurDiff d_AA x y E = 0 := by
  have hne : (1 : ZMod 2) ≠ 0 := by decide
  have hd1 := hd 1 1
  have hx1 := hx 1 1
  have hy1 := hy 1 1
  simp [parityAct, hne] at hd1 hx1 hy1
  rcases hs1 with rfl | rfl <;> rcases heps with rfl | rfl
  · have hd0 : d_AA = 0 := by linarith
    have hx0 : x = 0 := by linarith
    exact ⟨hd0, by simp [schurDiff, hd0, hx0]⟩
  · have hd0 : d_AA = 0 := by linarith
    have hy0 : y = 0 := by linarith
    exact ⟨hd0, by simp [schurDiff, hd0, hy0]⟩
  · have hd0 : d_AA = 0 := by linarith
    have hy0 : y = 0 := by linarith
    exact ⟨hd0, by simp [schurDiff, hd0, hy0]⟩
  · have hd0 : d_AA = 0 := by linarith
    have hx0 : x = 0 := by linarith
    exact ⟨hd0, by simp [schurDiff, hd0, hx0]⟩

/-! ## Section 4: Lie-Bracket Stimulus Order & Timing Sensitivity (`Prop 16`) -/

/-- Matrix Lie bracket (commutator) `[A, B] = A * B - B * A` on `2 x 2` rational matrices. -/
def lieBracket (A B : Matrix (Fin 2) (Fin 2) ℚ) : Matrix (Fin 2) (Fin 2) ℚ :=
  A * B - B * A

/-- First-order linearized developmental step `I + dt * G`. -/
def devStep (dt : ℚ) (G : Matrix (Fin 2) (Fin 2) ℚ) : Matrix (Fin 2) (Fin 2) ℚ :=
  1 + dt • G

/-- Second-order truncated exponential flow `I + dt * G + (dt^2 / 2) * G^2`. -/
def devFlow2 (dt : ℚ) (G : Matrix (Fin 2) (Fin 2) ℚ) : Matrix (Fin 2) (Fin 2) ℚ :=
  1 + dt • G + (dt ^ 2 / 2) • (G * G)

/-- Theorem 21 (`step_order_commutator_exact`):
Exact algebraic commutator identity for sequential developmental and stimulus steps:
`step(dt, R) * step(dt, E) - step(dt, E) * step(dt, R) = dt^2 * [R, E]`. -/
theorem step_order_commutator_exact
    (dt : ℚ) (R_dev E_stim : Matrix (Fin 2) (Fin 2) ℚ) :
    devStep dt R_dev * devStep dt E_stim - devStep dt E_stim * devStep dt R_dev =
      (dt ^ 2) • lieBracket R_dev E_stim := by
  ext i j
  fin_cases i <;> fin_cases j <;>
    simp [devStep, lieBracket, Matrix.mul_apply, Matrix.one_apply, Fin.sum_univ_two] <;>
    ring

/-- Theorem 22 (`step_order_sensitivity_iff`):
For every nonzero step size `dt != 0`, reversing the order of `R_dev` and `E_stim` alters
the composite developmental operator if and only if their Lie bracket `[R_dev, E_stim]`
is nonzero. -/
theorem step_order_sensitivity_iff
    (dt : ℚ) (hdt : dt ≠ 0) (R_dev E_stim : Matrix (Fin 2) (Fin 2) ℚ) :
    devStep dt R_dev * devStep dt E_stim ≠ devStep dt E_stim * devStep dt R_dev ↔
      lieBracket R_dev E_stim ≠ 0 := by
  have hDiff := step_order_commutator_exact dt R_dev E_stim
  constructor
  · intro hNe hBr
    apply hNe
    have hZero : devStep dt R_dev * devStep dt E_stim - devStep dt E_stim * devStep dt R_dev = 0 := by
      rw [hDiff, hBr, smul_zero]
    exact sub_eq_zero.mp hZero
  · intro hBr hEq
    apply hBr
    have hZero : (dt ^ 2) • lieBracket R_dev E_stim = 0 := by
      rw [← hDiff, hEq, sub_self]
    ext i j
    have hij := congrFun (congrFun hZero i) j
    simp at hij
    exact hij.resolve_left hdt

/-- Theorem 23 (`flow2_order_commutator_expansion` and commuting invariance):
For the second-order truncated matrix exponential `devFlow2`, the order-swap operator
difference expands identically with leading term `dt^2 * [R, E]`. -/
theorem flow2_order_commutator_expansion
    (dt : ℚ) (R E : Matrix (Fin 2) (Fin 2) ℚ) :
    devFlow2 dt R * devFlow2 dt E - devFlow2 dt E * devFlow2 dt R =
      (dt ^ 2) • lieBracket R E +
      (dt ^ 3 / 2) • (R * R * E + R * E * E - E * E * R - E * R * R) +
      (dt ^ 4 / 4) • lieBracket (R * R) (E * E) := by
  ext i j
  fin_cases i <;> fin_cases j <;>
    simp [devFlow2, lieBracket, Matrix.mul_apply, Matrix.one_apply, Fin.sum_univ_two] <;>
    ring

/-- Theorem 24 (`lie_bracket_order_sensitivity_witness`):
Explicit `2 x 2` rational developmental generator `R_dev` and stimulus generator `E_stim`
whose Lie bracket is nonzero, proving that for EVERY nonzero duration `dt != 0`, applying
`E_stim` before `R_dev` yields a strictly different mature phenotype vector than applying
`R_dev` before `E_stim` from initial seed state `x0 = (0, 1)`. -/
theorem lie_bracket_order_sensitivity_witness :
    let R_dev : Matrix (Fin 2) (Fin 2) ℚ := !![0, 1; 0, 0]
    let E_stim : Matrix (Fin 2) (Fin 2) ℚ := !![1, 0; 0, -1]
    let x0 : Fin 2 → ℚ := ![0, 1]
    lieBracket R_dev E_stim ≠ 0 ∧
    ∀ dt : ℚ, dt ≠ 0 →
      (devStep dt R_dev * devStep dt E_stim) *ᵥ x0 ≠
        (devStep dt E_stim * devStep dt R_dev) *ᵥ x0 := by
  dsimp only
  constructor
  · intro h
    have h01 := congrFun (congrFun h 0) 1
    simp [lieBracket] at h01
    norm_num at h01
  · intro dt hdt hEq
    have h0 := congrFun hEq 0
    simp [devStep, Matrix.mulVec, Matrix.mul_apply, dotProduct, Fin.sum_univ_two] at h0
    have hdt2 : dt ^ 2 = 0 := by linarith
    exact pow_ne_zero 2 hdt hdt2

/-! ## Section 5: Higher `A_infinity` / Triple Massey Obstruction Algebra -/

/-- Unperturbed `3 x 3` block developmental differential `diag(0, 1, 1)` separating the
1-dimensional core homology sector `H` (index `0`) from two coupled acyclic auxiliary
sectors `A_1, A_2` (indices `1, 2`). -/
def masseyBaseDiff {F : Type*} [Zero F] [One F] : Matrix (Fin 3) (Fin 3) F :=
  !![0, 0, 0; 0, 1, 0; 0, 0, 1]

/-- Contracting homotopy `h = diag(0, 1, 1)` inverting `masseyBaseDiff` on `A_1 (+) A_2`
and vanishing on core homology `H`. -/
def masseyHomotopy {F : Type*} [Zero F] [One F] : Matrix (Fin 3) (Fin 3) F :=
  !![0, 0, 0; 0, 1, 0; 0, 0, 1]

/-- Three-channel developmental perturbation `delta(alpha, beta, gamma)` coupling
`H -> A_1` (`alpha`), `A_1 -> A_2` (`beta`), and `A_2 -> H` (`gamma`). -/
def masseyPerturb {F : Type*} [Zero F] (alpha beta gamma : F) : Matrix (Fin 3) (Fin 3) F :=
  !![0, 0, gamma; alpha, 0, 0; 0, beta, 0]

/-- Canonical core homology generator inclusion `i(1) = (1, 0, 0)`. -/
def masseyIncl {F : Type*} [Zero F] [One F] : Fin 3 → F :=
  ![1, 0, 0]

/-- Canonical core homology projection `p(v) = v_0`. -/
def masseyProj {F : Type*} (v : Fin 3 → F) : F :=
  v 0

/-- First-order HPL transferred differential `m_1 = p * delta * i`. -/
def masseyOrder1 {F : Type*} [Field F] (alpha beta gamma : F) : F :=
  masseyProj (masseyPerturb alpha beta gamma *ᵥ masseyIncl)

/-- Second-order HPL transferred differential `m_2 = -p * delta * h * delta * i`. -/
def masseyOrder2 {F : Type*} [Field F] (alpha beta gamma : F) : F :=
  -(masseyProj (masseyPerturb alpha beta gamma *ᵥ
    (masseyHomotopy *ᵥ (masseyPerturb alpha beta gamma *ᵥ masseyIncl))))

/-- Third-order (triple Massey) HPL transferred differential `m_3 = p * delta * h * delta * h * delta * i`. -/
def masseyOrder3 {F : Type*} [Field F] (alpha beta gamma : F) : F :=
  masseyProj (masseyPerturb alpha beta gamma *ᵥ
    (masseyHomotopy *ᵥ (masseyPerturb alpha beta gamma *ᵥ
      (masseyHomotopy *ᵥ (masseyPerturb alpha beta gamma *ᵥ masseyIncl)))))

/-- Exact finite-resolvent transferred differential `S = p * delta * (I - h*delta + (h*delta)^2) * i`. -/
def masseyExactTransfer {F : Type*} [Field F] (alpha beta gamma : F) : F :=
  let hd := (masseyHomotopy : Matrix (Fin 3) (Fin 3) F) * masseyPerturb alpha beta gamma
  masseyProj (masseyPerturb alpha beta gamma *ᵥ ((1 - hd + hd * hd) *ᵥ masseyIncl))

/-- Theorem 25 (`massey3_nilpotent_resolvent_exact`):
In the 3-block triple-Massey developmental complex over ANY field `F`, the operator
`h * delta` is strictly nilpotent at order 3 (`(h * delta)^3 = 0`), so the HPL resolvent
`1 + h * delta` is unconditionally invertible with exact finite inverse
`1 - h * delta + (h * delta)^2`, requiring zero norm bound on `alpha, beta, gamma`. -/
theorem massey3_nilpotent_resolvent_exact
    {F : Type*} [Field F] (alpha beta gamma : F) :
    let hd : Matrix (Fin 3) (Fin 3) F := masseyHomotopy * masseyPerturb alpha beta gamma
    hd * hd * hd = 0 ∧
    (1 + hd) * (1 - hd + hd * hd) = 1 ∧
    (1 - hd + hd * hd) * (1 + hd) = 1 := by
  dsimp only
  refine ⟨?_, ?_, ?_⟩
  · ext i j
    fin_cases i <;> fin_cases j <;>
      simp [masseyHomotopy, masseyPerturb, Matrix.mul_apply, Fin.sum_univ_three]
  · ext i j
    fin_cases i <;> fin_cases j <;>
      simp [masseyHomotopy, masseyPerturb, Matrix.mul_apply, Matrix.one_apply, Fin.sum_univ_three]
  · ext i j
    fin_cases i <;> fin_cases j <;>
      simp [masseyHomotopy, masseyPerturb, Matrix.mul_apply, Matrix.one_apply, Fin.sum_univ_three]

/-- Theorem 26 (`triple_massey_transfer_vanishes_below_order_three`):
In the 3-block developmental complex over any field `F`, both the first-order (`m_1`) and
second-order (`m_2`) transferred differentials vanish identically, while the triple Massey
higher-order differential `m_3` equals the exact transferred differential and the full
block determinant `alpha * beta * gamma`. -/
theorem triple_massey_transfer_vanishes_below_order_three
    {F : Type*} [Field F] (alpha beta gamma : F) :
    masseyOrder1 alpha beta gamma = 0 ∧
    masseyOrder2 alpha beta gamma = 0 ∧
    masseyOrder3 alpha beta gamma = alpha * beta * gamma ∧
    masseyExactTransfer alpha beta gamma = alpha * beta * gamma ∧
    (masseyBaseDiff + masseyPerturb alpha beta gamma).det = alpha * beta * gamma := by
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · simp [masseyOrder1, masseyProj, masseyPerturb, masseyIncl, Matrix.mulVec, dotProduct, Fin.sum_univ_three]
  · simp [masseyOrder2, masseyProj, masseyPerturb, masseyHomotopy, masseyIncl,
      Matrix.mulVec, dotProduct, Fin.sum_univ_three]
  · simp [masseyOrder3, masseyProj, masseyPerturb, masseyHomotopy, masseyIncl,
      Matrix.mulVec, dotProduct, Fin.sum_univ_three]
    ring
  · simp [masseyExactTransfer, masseyProj, masseyPerturb, masseyHomotopy, masseyIncl,
      Matrix.mulVec, Matrix.one_apply, dotProduct, Fin.sum_univ_three]
    ring
  · simp [masseyBaseDiff, masseyPerturb, Matrix.det_fin_three]
    ring

/-- Theorem 27 (`triple_massey_escapes_all_pairwise_tests`):
Formal proof that third-order Massey teratogenesis escapes EVERY single-factor and EVERY
pairwise safety test: suppressing any one of the three channels (`alpha`, `beta`, or `gamma`)
yields identically zero transferred differential and zero determinant (full homology survival),
whereas simultaneously activating all three channels (`alpha != 0`, `beta != 0`, `gamma != 0`)
forces nonzero `m_3` and invertible full differential (complete homology collapse). -/
theorem triple_massey_escapes_all_pairwise_tests
    {F : Type*} [Field F] (alpha beta gamma : F) :
    (masseyOrder3 alpha beta 0 = 0 ∧ (masseyBaseDiff + masseyPerturb alpha beta 0).det = 0) ∧
    (masseyOrder3 alpha 0 gamma = 0 ∧ (masseyBaseDiff + masseyPerturb alpha 0 gamma).det = 0) ∧
    (masseyOrder3 0 beta gamma = 0 ∧ (masseyBaseDiff + masseyPerturb 0 beta gamma).det = 0) ∧
    (alpha ≠ 0 → beta ≠ 0 → gamma ≠ 0 →
      masseyOrder3 alpha beta gamma ≠ 0 ∧
      (masseyBaseDiff + masseyPerturb alpha beta gamma).det ≠ 0) := by
  have h00 := triple_massey_transfer_vanishes_below_order_three alpha beta (0 : F)
  have h01 := triple_massey_transfer_vanishes_below_order_three alpha (0 : F) gamma
  have h02 := triple_massey_transfer_vanishes_below_order_three (0 : F) beta gamma
  have hAll := triple_massey_transfer_vanishes_below_order_three alpha beta gamma
  refine ⟨⟨by simp [h00.2.2.1], by simp [h00.2.2.2.2]⟩,
          ⟨by simp [h01.2.2.1], by simp [h01.2.2.2.2]⟩,
          ⟨by simp [h02.2.2.1], by simp [h02.2.2.2.2]⟩, ?_⟩
  intro ha hb hc
  have hProd : alpha * beta * gamma ≠ 0 := mul_ne_zero (mul_ne_zero ha hb) hc
  exact ⟨by rw [hAll.2.2.1]; exact hProd, by rw [hAll.2.2.2.2]; exact hProd⟩

/-- Theorem 28 (`triple_massey_parity_symmetry_protection`):
Equivariant selection rule for third-order Massey transfer: if `H_1` carries `ZMod 2` irrep
`s1 in {+1, -1}`, `H_0` carries the opposite irrep `-s1`, and the two intermediate acyclic
sectors `A_1, A_2` carry arbitrary parity irreps `e1, e2 in {+1, -1}`, then EVERY
`ZMod 2`-equivariant triple `(alpha, beta, gamma)` forces `m_3 = 0` and
`det(d_0 + delta) = 0` identically, independent of perturbation magnitudes. -/
theorem triple_massey_parity_symmetry_protection
    (s1 e1 e2 alpha beta gamma : ℚ)
    (hs1 : s1 = 1 ∨ s1 = -1)
    (he1 : e1 = 1 ∨ e1 = -1)
    (he2 : e2 = 1 ∨ e2 = -1)
    (hAlpha : IsParityEquivariant s1 e1 (LinearMap.mulLeft ℚ alpha))
    (hBeta : IsParityEquivariant e1 e2 (LinearMap.mulLeft ℚ beta))
    (hGamma : IsParityEquivariant e2 (-s1) (LinearMap.mulLeft ℚ gamma)) :
    masseyOrder3 alpha beta gamma = 0 ∧
    (masseyBaseDiff + masseyPerturb alpha beta gamma).det = 0 := by
  have hne : (1 : ZMod 2) ≠ 0 := by decide
  have ha1 := hAlpha 1 1
  have hb1 := hBeta 1 1
  have hc1 := hGamma 1 1
  simp [parityAct, hne] at ha1 hb1 hc1
  have hAll := triple_massey_transfer_vanishes_below_order_three alpha beta gamma
  rw [hAll.2.2.1, hAll.2.2.2.2]
  rcases hs1 with rfl | rfl <;> rcases he1 with rfl | rfl <;> rcases he2 with rfl | rfl
  · have hc0 : gamma = 0 := by linarith
    simp [hc0]
  · have hb0 : beta = 0 := by linarith
    simp [hb0]
  · have ha0 : alpha = 0 := by linarith
    simp [ha0]
  · have ha0 : alpha = 0 := by linarith
    simp [ha0]
  · have ha0 : alpha = 0 := by linarith
    simp [ha0]
  · have ha0 : alpha = 0 := by linarith
    simp [ha0]
  · have hb0 : beta = 0 := by linarith
    simp [hb0]
  · have hc0 : gamma = 0 := by linarith
    simp [hc0]

/-! ## Section 6: Discrete Turing Instability & Reaction-Diffusion Dispersion Criterion -/

/-- Dispersion matrix `M(lam) = J - lam * diag(Du, Dv)` for a 2-species activator-inhibitor
reaction-diffusion system with Jacobian `J = [[a, b], [c, d]]`, diffusion coefficients
`Du, Dv`, and spatial Laplacian eigenvalue `lam = k^2 >= 0`. -/
def turingDispMatrix (a b c d Du Dv lam : ℚ) : Matrix (Fin 2) (Fin 2) ℚ :=
  !![a - lam * Du, b; c, d - lam * Dv]

/-- Theorem 29 (`turing_equal_diffusion_impossible`):
Matched equal-diffusion impossibility theorem: whenever the homogeneous equilibrium is
stable (`Tr(J) = a + d < 0` and `det(J) = a * d - b * c > 0`) and both species diffuse at
the same positive rate (`Du = Dv > 0`), EVERY spatial wavenumber `lam >= 0` stays strictly
damped (`Tr(M(lam)) < 0` and `det(M(lam)) > 0`). Equal diffusion cannot create Turing patterns. -/
theorem turing_equal_diffusion_impossible
    (a b c d D lam : ℚ)
    (hTr : a + d < 0)
    (hDet : 0 < a * d - b * c)
    (hD : 0 < D)
    (hLam : 0 ≤ lam) :
    (turingDispMatrix a b c d D D lam).trace < 0 ∧
    0 < (turingDispMatrix a b c d D D lam).det := by
  constructor
  · simp [turingDispMatrix, Matrix.trace, Fin.sum_univ_two]
    nlinarith
  · simp [turingDispMatrix, Matrix.det_fin_two]
    have hPos1 : 0 ≤ (-(a + d)) * (lam * D) :=
      mul_nonneg (by linarith) (mul_nonneg hLam (le_of_lt hD))
    have hPos2 : 0 ≤ (lam * D) ^ 2 := sq_nonneg (lam * D)
    have hQuad : (a - lam * D) * (d - lam * D) - b * c =
        (a * d - b * c) + (-(a + d)) * (lam * D) + (lam * D) ^ 2 := by ring
    linarith

/-- Theorem 30 (`turing_instability_iff_differential_diffusion`):
Exact algebraic Turing-instability criterion for a homogeneously stable 2-species
activator-inhibitor system (`a + d < 0`, `a * d - b * c > 0`) with positive diffusivities
`Du, Dv > 0`: there exists a destabilizing spatial wavenumber `lam > 0` with
`det(M(lam)) < 0` if and only if `Dv * a + Du * d > 0` and
`(Dv * a + Du * d)^2 > 4 * Du * Dv * (a * d - b * c)`
(the exact rational form of `Dv * J_11 + Du * J_22 > 2 * sqrt(Du * Dv * det(J))`). -/
theorem turing_instability_iff_differential_diffusion
    (a b c d Du Dv : ℚ)
    (hDet : 0 < a * d - b * c)
    (hDu : 0 < Du)
    (hDv : 0 < Dv) :
    (∃ lam : ℚ, 0 < lam ∧ (turingDispMatrix a b c d Du Dv lam).det < 0) ↔
      (0 < Dv * a + Du * d ∧ 4 * Du * Dv * (a * d - b * c) < (Dv * a + Du * d) ^ 2) := by
  have hDetExpr : ∀ lam : ℚ,
      (turingDispMatrix a b c d Du Dv lam).det =
        Du * Dv * lam ^ 2 - (Dv * a + Du * d) * lam + (a * d - b * c) := by
    intro lam
    simp [turingDispMatrix, Matrix.det_fin_two]
    ring
  constructor
  · rintro ⟨lam, hLam, hNeg⟩
    rw [hDetExpr lam] at hNeg
    have hLinPos : 0 < (Dv * a + Du * d) * lam := by
      have hSq : 0 < Du * Dv * lam ^ 2 := mul_pos (mul_pos hDu hDv) (sq_pos_of_pos hLam)
      linarith
    have hSumPos : 0 < Dv * a + Du * d := by
      by_contra hNotPos
      have hLe : Dv * a + Du * d ≤ 0 := le_of_not_gt hNotPos
      have : (Dv * a + Du * d) * lam ≤ 0 := mul_nonpos_of_nonpos_of_nonneg hLe (le_of_lt hLam)
      linarith
    have hComp : 4 * Du * Dv * (Du * Dv * lam ^ 2 - (Dv * a + Du * d) * lam + (a * d - b * c)) =
        (2 * Du * Dv * lam - (Dv * a + Du * d)) ^ 2 +
        (4 * Du * Dv * (a * d - b * c) - (Dv * a + Du * d) ^ 2) := by ring
    have h4Pos : 0 < 4 * Du * Dv := by positivity
    have hNeg4 : 4 * Du * Dv * (Du * Dv * lam ^ 2 - (Dv * a + Du * d) * lam + (a * d - b * c)) < 0 :=
      mul_neg_of_pos_of_neg h4Pos hNeg
    rw [hComp] at hNeg4
    have hSqNonneg : 0 ≤ (2 * Du * Dv * lam - (Dv * a + Du * d)) ^ 2 := sq_nonneg _
    exact ⟨hSumPos, by linarith⟩
  · rintro ⟨hSumPos, hDisc⟩
    let lamStar : ℚ := (Dv * a + Du * d) / (2 * Du * Dv)
    have hDenPos : 0 < 2 * Du * Dv := by positivity
    refine ⟨lamStar, div_pos hSumPos hDenPos, ?_⟩
    rw [hDetExpr lamStar]
    have hDenNe : 2 * Du * Dv ≠ 0 := ne_of_gt hDenPos
    have hVal : Du * Dv * lamStar ^ 2 - (Dv * a + Du * d) * lamStar + (a * d - b * c) =
        (4 * Du * Dv * (a * d - b * c) - (Dv * a + Du * d) ^ 2) / (4 * Du * Dv) := by
      dsimp only [lamStar]
      field_simp [hDenNe]
      ring
    rw [hVal]
    exact div_neg_of_neg_of_pos (by linarith) (by positivity)

/-- Theorem 31 (`turing_activator_inhibitor_witness`):
Concrete rational activator-inhibitor system `J = [[1, -2], [2, -3]]` proving simultaneous
homogeneous stability (`Tr(J) = -2 < 0`, `det(J) = 1 > 0`), differential-diffusion Turing
pattern genesis at `Du = 1, Dv = 10, lam* = 7/20` (`det M(7/20) = -9/40 < 0`), and strict
stability across all spatial modes `lam >= 0` under matched equal diffusion `Du = Dv = 1`. -/
theorem turing_activator_inhibitor_witness :
    let J : Matrix (Fin 2) (Fin 2) ℚ := !![1, -2; 2, -3]
    J.trace < 0 ∧ 0 < J.det ∧
    (turingDispMatrix 1 (-2) 2 (-3) 1 10 (7 / 20)).det = -(9 / 40) ∧
    (turingDispMatrix 1 (-2) 2 (-3) 1 10 (7 / 20)).det < 0 ∧
    ∀ lam : ℚ, 0 ≤ lam → 0 < (turingDispMatrix 1 (-2) 2 (-3) 1 1 lam).det := by
  dsimp only
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · simp [Matrix.trace, Fin.sum_univ_two]
  · simp [Matrix.det_fin_two]; norm_num
  · simp [turingDispMatrix, Matrix.det_fin_two]; norm_num
  · simp [turingDispMatrix, Matrix.det_fin_two]; norm_num
  · intro lam hLam
    exact (turing_equal_diffusion_impossible 1 (-2) 2 (-3) 1 lam
      (by norm_num) (by norm_num) (by norm_num) hLam).2

/-! ## Section 7: Multi-Stage Giry Conservation, Dobrushin Contraction, Lie Identities & Invariant Birth -/

/-- Identity sub-probability kernel on a finite state space `X`. -/
def idSubProbKernel (X : Type*) [Fintype X] [DecidableEq X] : SubProbKernel X X where
  K := fun x y => if x = y then 1 else 0
  nonneg := by
    intro x y
    split_ifs <;> norm_num
  row_sum_le_one := by
    intro x
    simp

/-- Sequential composition of two `SubProbKernel` records packaged as a `SubProbKernel`. -/
def composeSubProb {X Y Z : Type*} [Fintype Y] [Fintype Z]
    (T1 : SubProbKernel X Y) (T2 : SubProbKernel Y Z) : SubProbKernel X Z where
  K := composeKernel T1.K T2.K
  nonneg := (composeKernel_subprob T1 T2).1
  row_sum_le_one := (composeKernel_subprob T1 T2).2

/-- `k`-step iterated open developmental sub-probability kernel `T^k`. -/
def iterSubProbKernel {X : Type*} [Fintype X] [DecidableEq X]
    (T : SubProbKernel X X) : ℕ → SubProbKernel X X
  | 0 => idSubProbKernel X
  | k + 1 => composeSubProb (iterSubProbKernel T k) T

/-- Theorem 32 (`multi_step_coalgebra_mass_conservation`):
For every finite sub-probability developmental kernel `T : X ~> X`, every step `k : Nat`,
admissible phenotype class `good`, and initial state `x : X`:
1. Exact three-way conservation holds at every step `k`:
   `arrest_k + malformation_k + viable_k = 1` with all three terms nonnegative.
2. Developmental arrest mass accumulates monotonically: `arrest_k <= arrest_{k+1}`. -/
theorem multi_step_coalgebra_mass_conservation
    {X : Type*} [Fintype X] [DecidableEq X]
    (T : SubProbKernel X X) (good : Finset X) (x : X) (k : ℕ) :
    0 ≤ arrestMass (iterSubProbKernel T k) x ∧
    0 ≤ malformationMass (iterSubProbKernel T k) good x ∧
    0 ≤ viableMass (iterSubProbKernel T k) good x ∧
    arrestMass (iterSubProbKernel T k) x +
      malformationMass (iterSubProbKernel T k) good x +
      viableMass (iterSubProbKernel T k) good x = 1 ∧
    arrestMass (iterSubProbKernel T k) x ≤ arrestMass (iterSubProbKernel T (k + 1)) x := by
  rcases coalgebra_three_way_mass_conservation (iterSubProbKernel T k) good x with
    ⟨hA, hM, hV, hSum⟩
  refine ⟨hA, hM, hV, hSum, ?_⟩
  have hLe : ∑ z : X, ∑ y : X, (iterSubProbKernel T k).K x y * T.K y z ≤
      ∑ y : X, (iterSubProbKernel T k).K x y := by
    calc
      ∑ z : X, ∑ y : X, (iterSubProbKernel T k).K x y * T.K y z
          = ∑ y : X, ∑ z : X, (iterSubProbKernel T k).K x y * T.K y z := Finset.sum_comm
      _ = ∑ y : X, (iterSubProbKernel T k).K x y * ∑ z : X, T.K y z := by
            refine Finset.sum_congr rfl (fun y _ => (Finset.mul_sum _ _ _).symm)
      _ ≤ ∑ y : X, (iterSubProbKernel T k).K x y * 1 := by
            refine Finset.sum_le_sum (fun y _ =>
              mul_le_mul_of_nonneg_left (T.row_sum_le_one y) ((iterSubProbKernel T k).nonneg x y))
      _ = ∑ y : X, (iterSubProbKernel T k).K x y := by simp
  change 1 - ∑ y : X, (iterSubProbKernel T k).K x y ≤
      1 - ∑ z : X, ∑ y : X, (iterSubProbKernel T k).K x y * T.K y z
  linarith

/-- Theorem 33 (`dobrushin_one_step_oscillation_contraction`):
Exact one-step Dobrushin contraction for a finite row-stochastic developmental kernel `K`:
if `sum_y |K(x, y) - K(x', y)| <= 2 * beta` for all `x, x'` and observable `f` lies in
`[lo, hi]`, then `|(K f)(x) - (K f)(x')| <= beta * (hi - lo)`. -/
theorem dobrushin_one_step_oscillation_contraction
    {X : Type*} [Fintype X]
    (K : X → X → ℚ) (f : X → ℚ) (lo hi beta : ℚ)
    (hRowSum : ∀ x, ∑ y : X, K x y = 1)
    (hDobr : ∀ x x', ∑ y : X, |K x y - K x' y| ≤ 2 * beta)
    (hBounds : ∀ y, lo ≤ f y ∧ f y ≤ hi)
    (x x' : X) :
    |backwardPull K f x - backwardPull K f x'| ≤ beta * (hi - lo) := by
  let c : ℚ := (hi + lo) / 2
  have hShift : backwardPull K f x - backwardPull K f x' =
      ∑ y : X, (K x y - K x' y) * (f y - c) := by
    unfold backwardPull
    have hDiff : (∑ y : X, K x y * f y) - (∑ y : X, K x' y * f y) =
        ∑ y : X, (K x y - K x' y) * f y := by
      rw [← Finset.sum_sub_distrib]
      refine Finset.sum_congr rfl (fun y _ => by ring)
    have hZero : ∑ y : X, (K x y - K x' y) * c = 0 := by
      rw [← Finset.sum_mul, Finset.sum_sub_distrib, hRowSum x, hRowSum x']
      ring
    calc
      (∑ y : X, K x y * f y) - (∑ y : X, K x' y * f y)
          = (∑ y : X, (K x y - K x' y) * f y) - (∑ y : X, (K x y - K x' y) * c) := by
              rw [hDiff, hZero, sub_zero]
      _ = ∑ y : X, (K x y - K x' y) * (f y - c) := by
              rw [← Finset.sum_sub_distrib]
              refine Finset.sum_congr rfl (fun y _ => by ring)
  have hHalfNonneg : 0 ≤ (hi - lo) / 2 := by
    have h := hBounds x
    linarith
  have hAbsF : ∀ y : X, |f y - c| ≤ (hi - lo) / 2 := by
    intro y
    rcases hBounds y with ⟨hLo, hHi⟩
    rw [abs_le]
    constructor <;> dsimp only [c] <;> linarith
  rw [hShift]
  calc
    |∑ y : X, (K x y - K x' y) * (f y - c)|
        ≤ ∑ y : X, |(K x y - K x' y) * (f y - c)| := Finset.abs_sum_le_sum_abs _ _
    _ = ∑ y : X, |K x y - K x' y| * |f y - c| := by
          refine Finset.sum_congr rfl (fun y _ => abs_mul _ _)
    _ ≤ ∑ y : X, |K x y - K x' y| * ((hi - lo) / 2) := by
          refine Finset.sum_le_sum (fun y _ =>
            mul_le_mul_of_nonneg_left (hAbsF y) (abs_nonneg _))
    _ = (∑ y : X, |K x y - K x' y|) * ((hi - lo) / 2) := (Finset.sum_mul _ _ _).symm
    _ ≤ (2 * beta) * ((hi - lo) / 2) := mul_le_mul_of_nonneg_right (hDobr x x') hHalfNonneg
    _ = beta * (hi - lo) := by ring

/-- `k`-step iterated backward observable pullback `K^k f`. -/
def iterBackward {X : Type*} [Fintype X] (K : X → X → ℚ) : ℕ → (X → ℚ) → (X → ℚ)
  | 0, f => f
  | k + 1, f => backwardPull K (iterBackward K k f)

/-- Theorem 34 (`dobrushin_multi_step_exponential_contraction`):
Exact `k`-step exponential Dobrushin contraction under a contractive developmental kernel:
iterating a row-stochastic kernel `K` with Dobrushin coefficient `beta >= 0` `k` times
contracts observable oscillation by at least `beta^k`:
`|(K^k f)(x) - (K^k f)(x')| <= beta^k * (hi - lo)` for every `k : Nat` and `x, x' : X`. -/
theorem dobrushin_multi_step_exponential_contraction
    {X : Type*} [Fintype X] [Nonempty X]
    (K : X → X → ℚ) (f : X → ℚ) (lo hi beta : ℚ)
    (hBeta : 0 ≤ beta)
    (hRowSum : ∀ x, ∑ y : X, K x y = 1)
    (hDobr : ∀ x x', ∑ y : X, |K x y - K x' y| ≤ 2 * beta)
    (hBounds : ∀ y, lo ≤ f y ∧ f y ≤ hi)
    (k : ℕ) (x x' : X) :
    |iterBackward K k f x - iterBackward K k f x'| ≤ beta ^ k * (hi - lo) := by
  have hMain : ∀ n : ℕ, ∀ a b : X,
      |iterBackward K n f a - iterBackward K n f b| ≤ beta ^ n * (hi - lo) := by
    intro n
    induction n with
    | zero =>
        intro a b
        simp only [iterBackward, pow_zero, one_mul]
        rcases hBounds a with ⟨haLo, haHi⟩
        rcases hBounds b with ⟨hbLo, hbHi⟩
        rw [abs_le]
        constructor <;> linarith
    | succ m ih =>
        intro a b
        let g : X → ℚ := iterBackward K m f
        have hUniv : (Finset.univ : Finset X).Nonempty := Finset.univ_nonempty
        let lo_g : ℚ := Finset.univ.inf' hUniv g
        let hi_g : ℚ := Finset.univ.sup' hUniv g
        have hgBounds : ∀ y : X, lo_g ≤ g y ∧ g y ≤ hi_g := fun y =>
          ⟨Finset.inf'_le g (Finset.mem_univ y), Finset.le_sup' g (Finset.mem_univ y)⟩
        obtain ⟨yLo, _, hyLo⟩ := Finset.exists_mem_eq_inf' hUniv g
        obtain ⟨yHi, _, hyHi⟩ := Finset.exists_mem_eq_sup' hUniv g
        have hSpan : hi_g - lo_g ≤ beta ^ m * (hi - lo) := by
          have hDiff : hi_g - lo_g = g yHi - g yLo := by rw [← hyHi, ← hyLo]
          rw [hDiff]
          exact le_trans (le_abs_self _) (ih yHi yLo)
        have hStep := dobrushin_one_step_oscillation_contraction
          K g lo_g hi_g beta hRowSum hDobr hgBounds a b
        calc
          |iterBackward K (m + 1) f a - iterBackward K (m + 1) f b|
              = |backwardPull K g a - backwardPull K g b| := rfl
          _ ≤ beta * (hi_g - lo_g) := hStep
          _ ≤ beta * (beta ^ m * (hi - lo)) := mul_le_mul_of_nonneg_left hSpan hBeta
          _ = beta ^ (m + 1) * (hi - lo) := by rw [pow_succ']; ring
  exact hMain k x x'

/-- General `n x n` matrix Lie bracket (commutator) `[A, B] = A * B - B * A`. -/
def lieBracketN {n : ℕ} (A B : Matrix (Fin n) (Fin n) ℚ) : Matrix (Fin n) (Fin n) ℚ :=
  A * B - B * A

/-- Theorem 35 (`stimulus_order_noncommutativity_iff_bracket`):
Exact non-commutativity characterization for `n x n` rational stimulus-order operators:
`A * B = B * A` if and only if `[A, B] = 0`, and equivalently `A * B != B * A` if and only
if `[A, B] != 0`. -/
theorem stimulus_order_noncommutativity_iff_bracket
    {n : ℕ} (A B : Matrix (Fin n) (Fin n) ℚ) :
    (A * B = B * A ↔ lieBracketN A B = 0) ∧
    (A * B ≠ B * A ↔ lieBracketN A B ≠ 0) := by
  have hEq : A * B = B * A ↔ lieBracketN A B = 0 := by
    unfold lieBracketN
    exact sub_eq_zero.symm
  exact ⟨hEq, not_congr hEq⟩

/-- Theorem 36 (`lie_bracket_jacobi_identity`):
Exact skew-symmetry and Lie-algebraic Jacobi identity for `n x n` developmental and
stimulus operators `[A, B] = A * B - B * A`, guaranteeing closure of iterated stimulus
commutators under the Lie algebra structure of control geometry. -/
theorem lie_bracket_jacobi_identity
    {n : ℕ} (A B C : Matrix (Fin n) (Fin n) ℚ) :
    lieBracketN A B = -lieBracketN B A ∧
    lieBracketN A (lieBracketN B C) +
      lieBracketN B (lieBracketN C A) +
      lieBracketN C (lieBracketN A B) = 0 := by
  constructor
  · unfold lieBracketN
    abel
  · unfold lieBracketN
    noncomm_ring

/-- Theorem 37 (`carrier_enlarging_invariant_birth_rank_inequality`):
Exact finite-dimensional birth-death balance and carrier-enlarging invariant birth rank
inequality for any induced homology map `f : V ->_F W` (`H_k(f) : H_k(C) -> H_k(C')`):
1. Exact balance: `dim coker(f) + dim V = dim W + dim ker(f)`.
2. Carrier-enlarging birth lower bound: `dim W <= dim V + dim coker(f)`
   (equivalently `dim coker(f) >= dim W - dim V` in natural-number subtraction). -/
theorem carrier_enlarging_invariant_birth_rank_inequality
    {F V W : Type*} [Field F]
    [AddCommGroup V] [Module F V] [Module.Finite F V]
    [AddCommGroup W] [Module F W] [Module.Finite F W]
    (f : V →ₗ[F] W) :
    Module.finrank F (W ⧸ LinearMap.range f) + Module.finrank F V =
      Module.finrank F W + Module.finrank F (LinearMap.ker f) ∧
    Module.finrank F W ≤ Module.finrank F V + Module.finrank F (W ⧸ LinearMap.range f) ∧
    Module.finrank F W - Module.finrank F V ≤ Module.finrank F (W ⧸ LinearMap.range f) := by
  have hRankNull : Module.finrank F (LinearMap.range f) + Module.finrank F (LinearMap.ker f) =
      Module.finrank F V := LinearMap.finrank_range_add_finrank_ker f
  have hQuot : Module.finrank F (W ⧸ LinearMap.range f) + Module.finrank F (LinearMap.range f) =
      Module.finrank F W := Submodule.finrank_quotient_add_finrank (LinearMap.range f)
  refine ⟨by omega, by omega, by omega⟩

end Noetarium.Category.MorphogeneticCultivation

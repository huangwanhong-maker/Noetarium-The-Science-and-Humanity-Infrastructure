import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Matrix.Basic
import Mathlib.Data.Rat.Defs
import Mathlib.Data.ZMod.Basic
import Mathlib.GroupTheory.Perm.Fin
import Mathlib.GroupTheory.QuotientGroup.Basic
import Mathlib.GroupTheory.SpecificGroups.Alternating
import Mathlib.LinearAlgebra.Dimension.Finrank
import Mathlib.LinearAlgebra.Prod
import Mathlib.Logic.Relation
import Mathlib.Order.FixedPoints
import Mathlib.Tactic

/-!
# Noetarium.Category.GenerativeInvariantTaxonomy

Faithful (`F2`) algebraic, categorical, operator-theoretic, and branching-process
formalization of the Generative Taxonomy of Constraints and Invariants (Wave 6 Paper P24;
ADR 0245):

1. **Constraint-Structure Non-Dualism & Dual-Number Infinitesimal Probe `R[eps]/(eps^2)`:**
   Constructs the commutative dual-number ring `DualNum R` over any commutative ring `R`,
   proves `epsUnit ^ 2 = 0` while `epsUnit ≠ 0` (`dual_eps_sq_zero`, `dual_eps_ne_zero`),
   proves that the reduced constraint `x = 0` and the thickened constraint `x^2 = 0` cut out
   the exact same point locus over every integral domain (`real_locus_indistinguishable`),
   and proves that evaluating constraints on the dual-number probe `DualNum R` strictly
   separates `x = 0` from `x^2 = 0` (`dual_probe_separates_thickened_constraint`).
2. **Purpose-Typed Opposing Universal Constructions (The Core Triad):**
   - *Conserved Coequalizer Merging:* Enabling additional transitions `T₁ ≤ T₂` weakly
     merges conserved coequalizer classes `Relation.EqvGen T₁ ≤ Relation.EqvGen T₂` and
     shrinks the space of conserved invariants (`conserved_enabling_merges_classes`).
   - *Predictive Labeled-Test Splitting & Renormalization Countermodel:* Over any finite state
     space with labeled kernels `K : L → S → S → ℚ` and observable `obs`, adding new labeled
     tests while retaining all prior kernels weakly refines the coarsest strongly lumpable
     predictive equivalence (`predictive_new_test_refines_classes`), contrasted against an
     explicit `Fin 3` witness where enlarging transition support and renormalizing a single
     kernel merges predictive classes (`predictive_renormalization_can_merge`).
   - *Controlled Viability Monotonicity:* Characterizes the controlled viability kernel
     `W = gfp Φ` as the greatest controlled-invariant subset (`viability_kernel_is_greatest_invariant`)
     and proves that enlarging controller moves enlarges `W` while enlarging adversarial
     transitions shrinks `W` (`viability_controller_mono_adversary_anti`).
3. **Open Invariant Generation (`Vol V Thm 6.1`: `D f = B w`):**
   Over arbitrary finite-dimensional `ℚ`-vector spaces with linear maps `D : V →ₗ[ℚ] Z` and
   `B : W →ₗ[ℚ] Z`, proves the exact coupled fiber-product dimension formula
   `finrank ℚ (ker (D, -B)) = finrank ℚ V + finrank ℚ W - finrank ℚ (range D ⊔ range B)`
   (`open_invariant_kernel_dim_exact`), the exact intersection/recoverable-reading identity
   `finrank ℚ (range D ⊓ range B) = finrank ℚ (range D) + finrank ℚ (range B) - finrank ℚ (range D ⊔ range B)`
   and kernel decomposition (`open_invariant_recoverable_dim_exact`), the left-kernel
   obstruction certificate (`open_invariant_obstruction_witness`), and the formal collapse of
   tautological bookkeeping `B = D` (`tautological_bookkeeping_trivializes_generation`).
4. **Weyl-Heisenberg Shift-and-Clock Descent (`V U = zeta U V`) & Infinite-Dimensional
   Unilateral Shift (`Seq := Nat -> Rat`):**
   Proves exact anti-commutation `Z * X = -(X * Z)` for the `2 x 2` rational Pauli shift and
   clock operators (`weyl_pauli_anticommute`), proves the general root-of-unity common
   eigenvector obstruction (`weyl_shift_clock_no_common_eigenvector`) and its rational Pauli
   instantiation (`weyl_shift_clock_no_common_eigenbasis`). On the infinite-dimensional
   sequence space `Seq := ℕ → ℚ`, constructs the unilateral shift `shiftS` and adjoint
   `shiftAdj`, proving `S* ∘ S = id` (`unilateral_shift_isometry`), `S ∘ S* = id - P₀`
   (`unilateral_shift_coisometry_defect`), strict injectivity without surjectivity
   (`unilateral_shift_not_unitary`), and the exact operator separation between the non-unital
   channel `X ↦ S X S*` (unique fixed operator `0`, annihilating every finite-support
   coordinate after finitely many steps) and the unital channel `X ↦ S* X S` (fixing scalar
   and Toeplitz operators identically, `unital_vs_nonunital_shift_separation`).
5. **Kesten-Stigum Tree Copy-Path (`p > 1/2`) vs. Ancestral Reconstruction (`p > 1/sqrt(2)`):**
   Proves the exact Galton-Watson copy-path survival fixed-point equation on the binary tree
   (`kesten_stigum_copy_survival_fixed_point`), the exact algebraic threshold separation
   `(1/2)^2 < (3/5)^2 < 1/2` (`kesten_stigum_threshold_separation`), and strict positive
   provenance-archiving inference gain across the entire intermediate window `p ∈ (1/2, 1/sqrt(2))`
   with exact values `s(3/5) = 5/9` and marked accuracy `7/9`
   (`kesten_stigum_intermediate_provenance_gain`).
6. **Koszul Duality Hilbert-Series Inversion & Non-Koszul Obstructions:**
   Proves exact Cauchy-product inversion `H_{Sym(K^n)}(t) * H_{Λ((K^n)*)}(-t) = 1` for all
   dimensions `n` and degrees `k` (`koszul_hilbert_sym_exterior_inversion`) and proves the
   general negative-reciprocal non-Koszul obstruction together with the explicit degree-4
   counterexample `NK1 = Q<x,y>/(x^2 + y^2, xy)` attaining `c_4 = -4 < 0`
   (`koszul_non_koszul_negative_coeff_obstruction`).
7. **Non-Symmorphic 2D Wallpaper Glide Non-Splitting (`pg` and `p4g`):**
   Proves exact glide-square primitive translation, `H^2` coboundary non-membership, and
   origin-shift impossibility for both `pg` (`wallpaper_pg_glide_nonsplitting`) and `p4g`
   (`wallpaper_p4g_nonsplitting_obstruction`).
8. **Coburn-Toeplitz Fredholm Index Additivity & Compact Perturbation Stability:**
   Proves shift-power composition, isometry/defect identities, exact cokernel rank `a`, and
   index additivity `ind(S^{a+b}) = ind(S^a) + ind(S^b)` (`shift_power_fredholm_index_additive`),
   paired with finite-dimensional index invariance and an explicit infinite-dimensional rank-1
   boundary perturbation `S + K_1` on `Seq` raising `dim ker` (`0 -> 1`) and `dim coker` (`1 -> 2`)
   identically while locking `ind = -1` (`coburn_finite_rank_index_stability`).
9. **Normal-Subgroup Chain Equivariant Invariance & Purpose Non-Interchangeability:**
   Proves inner-automorphism preservation and canonical surjective quotient factorization for
   arbitrary nested normal chains `N_2 ≤ N_1 ≤ G` (`normal_subgroup_chain_equivariant_invariance`),
   and proves pairwise non-interchangeability of conserved, predictive, and viable invariant
   purposes on `Fin 3` (`purpose_types_non_interchangeable_witness`).
-/

namespace Noetarium.Category.GenerativeInvariantTaxonomy

open scoped BigOperators

/-! ## 1. Constraint-Structure Non-Dualism & Dual-Number Infinitesimal Probe `R[eps]/(eps^2)` -/

section DualNumberProbe

/-- The ring of dual numbers `R[eps]/(eps^2)` represented as pairs `(re, eps) : R × R`
with multiplication `(a₁, b₁) * (a₂, b₂) = (a₁ * a₂, a₁ * b₂ + b₁ * a₂)`. -/
@[ext]
structure DualNum (R : Type*) where
  re : R
  eps : R
  deriving DecidableEq, Repr

namespace DualNum

variable {R : Type*}

/-- The infinitesimal generator `eps = (0, 1)` of `DualNum R`. -/
def epsUnit [Zero R] [One R] : DualNum R := ⟨0, 1⟩

instance [Zero R] : Zero (DualNum R) := ⟨⟨0, 0⟩⟩
instance [Zero R] [One R] : One (DualNum R) := ⟨⟨1, 0⟩⟩
instance [Add R] : Add (DualNum R) := ⟨fun x y => ⟨x.re + y.re, x.eps + y.eps⟩⟩
instance [Neg R] : Neg (DualNum R) := ⟨fun x => ⟨-x.re, -x.eps⟩⟩
instance [Sub R] : Sub (DualNum R) := ⟨fun x y => ⟨x.re - y.re, x.eps - y.eps⟩⟩
instance [Add R] [Mul R] : Mul (DualNum R) :=
  ⟨fun x y => ⟨x.re * y.re, x.re * y.eps + x.eps * y.re⟩⟩

@[simp] theorem zero_re [Zero R] : (0 : DualNum R).re = 0 := rfl
@[simp] theorem zero_eps [Zero R] : (0 : DualNum R).eps = 0 := rfl
@[simp] theorem one_re [Zero R] [One R] : (1 : DualNum R).re = 1 := rfl
@[simp] theorem one_eps [Zero R] [One R] : (1 : DualNum R).eps = 0 := rfl
@[simp] theorem add_re [Add R] (x y : DualNum R) : (x + y).re = x.re + y.re := rfl
@[simp] theorem add_eps [Add R] (x y : DualNum R) : (x + y).eps = x.eps + y.eps := rfl
@[simp] theorem neg_re [Neg R] (x : DualNum R) : (-x).re = -x.re := rfl
@[simp] theorem neg_eps [Neg R] (x : DualNum R) : (-x).eps = -x.eps := rfl
@[simp] theorem sub_re [Sub R] (x y : DualNum R) : (x - y).re = x.re - y.re := rfl
@[simp] theorem sub_eps [Sub R] (x y : DualNum R) : (x - y).eps = x.eps - y.eps := rfl
@[simp] theorem mul_re [Add R] [Mul R] (x y : DualNum R) : (x * y).re = x.re * y.re := rfl
@[simp] theorem mul_eps [Add R] [Mul R] (x y : DualNum R) :
    (x * y).eps = x.re * y.eps + x.eps * y.re := rfl
@[simp] theorem epsUnit_re [Zero R] [One R] : (epsUnit : DualNum R).re = 0 := rfl
@[simp] theorem epsUnit_eps [Zero R] [One R] : (epsUnit : DualNum R).eps = 1 := rfl

instance [CommRing R] : CommRing (DualNum R) where
  add_assoc a b c := by ext <;> simp [add_assoc]
  zero_add a := by ext <;> simp
  add_zero a := by ext <;> simp
  nsmul := nsmulRec
  add_comm a b := by ext <;> simp [add_comm]
  zsmul := zsmulRec
  neg_add_cancel a := by ext <;> simp
  sub_eq_add_neg a b := by ext <;> simp [sub_eq_add_neg]
  mul_assoc a b c := by
    ext
    · simp [mul_assoc]
    · simp
      ring
  one_mul a := by ext <;> simp
  mul_one a := by ext <;> simp
  left_distrib a b c := by
    ext
    · simp [mul_add]
    · simp
      ring
  right_distrib a b c := by
    ext
    · simp [add_mul]
    · simp
      ring
  zero_mul a := by ext <;> simp
  mul_zero a := by ext <;> simp
  mul_comm a b := by
    ext
    · simp [mul_comm]
    · simp
      ring

end DualNum

/-- The infinitesimal element `eps` in `DualNum R` is nilpotent of order 2: `eps^2 = 0`. -/
theorem dual_eps_sq_zero {R : Type*} [CommRing R] :
    (DualNum.epsUnit : DualNum R) ^ 2 = 0 := by
  rw [sq]
  ext <;> simp

/-- Over any nontrivial commutative ring `R`, `eps` is nonzero in `DualNum R`. -/
theorem dual_eps_ne_zero {R : Type*} [CommRing R] [Nontrivial R] :
    (DualNum.epsUnit : DualNum R) ≠ 0 := by
  intro h
  have h1 : (1 : R) = 0 := congrArg DualNum.eps h
  exact one_ne_zero h1

/-- Over any integral domain `R` (in particular `ℚ` or `ℝ`), the reduced constraint `x = 0`
and the thickened constraint `x^2 = 0` cut out the exact same point locus `{0}`. -/
theorem real_locus_indistinguishable {R : Type*} [CommRing R] [IsDomain R] :
    {x : R | x = 0} = {x : R | x ^ 2 = 0} := by
  ext x
  simp

/-- Evaluating the constraints `x = 0` and `x^2 = 0` on the dual-number probe `DualNum R`
strictly separates them: `eps` satisfies `x^2 = 0` while violating `x = 0`, even though
their ordinary point loci over any integral domain coincide. -/
theorem dual_probe_separates_thickened_constraint {R : Type*} [CommRing R] [IsDomain R] :
    {x : R | x = 0} = {x : R | x ^ 2 = 0} ∧
    {d : DualNum R | d = 0} ≠ {d : DualNum R | d ^ 2 = 0} ∧
    ∃ d : DualNum R, d ^ 2 = 0 ∧ d ≠ 0 := by
  refine ⟨real_locus_indistinguishable, ?_, DualNum.epsUnit, dual_eps_sq_zero, dual_eps_ne_zero⟩
  intro hEq
  have hMem : (DualNum.epsUnit : DualNum R) ∈ {d : DualNum R | d = 0} := by
    rw [hEq]
    exact dual_eps_sq_zero
  exact dual_eps_ne_zero hMem

end DualNumberProbe

/-! ## 2. Purpose-Typed Opposing Universal Constructions (The Core Triad) -/

section PurposeTypedTriad

/-- A function `f : S → α` is conserved under transition relation `T` if it is constant
along every permitted transition. -/
def IsConserved {S α : Type*} (T : S → S → Prop) (f : S → α) : Prop :=
  ∀ x y, T x y → f x = f y

/-- Conserved Coequalizer Merging: enabling additional transitions (`T₁ ≤ T₂`) weakly merges
conserved coequalizer classes (`Relation.EqvGen T₁ ≤ Relation.EqvGen T₂`), shrinks the set of
conserved observables, and factors the coarser coequalizer uniquely through the finer one. -/
theorem conserved_enabling_merges_classes {S : Type*} (T₁ T₂ : S → S → Prop)
    (hSub : ∀ x y, T₁ x y → T₂ x y) :
    (∀ x y, Relation.EqvGen T₁ x y → Relation.EqvGen T₂ x y) ∧
    (∀ {α : Type*} (f : S → α), IsConserved T₂ f → IsConserved T₁ f) ∧
    (∃ φ : Quot (Relation.EqvGen T₁) → Quot (Relation.EqvGen T₂),
      ∀ x : S, φ (Quot.mk (Relation.EqvGen T₁) x) = Quot.mk (Relation.EqvGen T₂) x) := by
  have hMerge : ∀ x y, Relation.EqvGen T₁ x y → Relation.EqvGen T₂ x y := by
    intro x y h
    induction h with
    | rel a b hab => exact Relation.EqvGen.rel a b (hSub a b hab)
    | refl a => exact Relation.EqvGen.refl a
    | symm a b _ ih => exact Relation.EqvGen.symm a b ih
    | trans a b c _ _ ih1 ih2 => exact Relation.EqvGen.trans a b c ih1 ih2
  refine ⟨hMerge, ?_, ?_⟩
  · intro α f hf x y hxy
    exact hf x y (hSub x y hxy)
  · refine ⟨Quot.lift (fun x => Quot.mk (Relation.EqvGen T₂) x) ?_, fun _ => rfl⟩
    intro x y hxy
    exact Quot.sound (hMerge x y hxy)

/-- An equivalence relation `R` on a finite state space `S` is strongly lumpable (a
probabilistic bisimulation) with respect to readout `obs`, labeled transition kernels `K`,
and active test set `A` if equivalent states share identical immediate readouts and assign
identical total transition weight to every `R`-saturated event `C`. -/
def IsStrongLump {S L O : Type*} [Fintype S]
    (K : L → S → S → ℚ) (obs : S → O) (A : Set L) (R : S → S → Prop) : Prop :=
  Equivalence R ∧
  (∀ x y, R x y → obs x = obs y) ∧
  (∀ a ∈ A, ∀ (C : S → Prop) [DecidablePred C],
    (∀ u v, R u v → (C u ↔ C v)) →
    ∀ x y, R x y →
      ∑ z ∈ Finset.univ.filter C, K a x z = ∑ z ∈ Finset.univ.filter C, K a y z)

/-- The coarsest strongly lumpable predictive equivalence generated by test family `A`:
two states are predictively equivalent if some `A`-strongly-lumpable equivalence relates them. -/
def CoarsestPredEq {S L O : Type*} [Fintype S]
    (K : L → S → S → ℚ) (obs : S → O) (A : Set L) (x y : S) : Prop :=
  ∃ R, IsStrongLump K obs A R ∧ R x y

/-- Predictive Labeled-Test Splitting: adding new labeled tests (`A₁ ⊆ A₂`) while retaining
all prior labeled kernels weakly refines (splits) the coarsest predictive equivalence
classes. -/
theorem predictive_new_test_refines_classes {S L O : Type*} [Fintype S]
    (K : L → S → S → ℚ) (obs : S → O) {A₁ A₂ : Set L} (hSub : A₁ ⊆ A₂) :
    ∀ x y, CoarsestPredEq K obs A₂ x y → CoarsestPredEq K obs A₁ x y := by
  intro x y ⟨R, ⟨hEqv, hObs, hLump⟩, hRxy⟩
  exact ⟨R, ⟨hEqv, hObs, fun a ha => hLump a (hSub ha)⟩, hRxy⟩

/-- Observable on `Fin 3` pairing states `0` and `1` (`true`) against state `2` (`false`). -/
private def renormObs : Fin 3 → Bool
  | 0 => true
  | 1 => true
  | 2 => false

/-- Initial single-label kernel on `Fin 3`: `0 -> 0` (prob 1), `1 -> 2` (prob 1),
`2 -> 2` (prob 1). States `0` and `1` are predictively separated. -/
private def renormKernelInit : Unit → Fin 3 → Fin 3 → ℚ
  | (), 0, 0 => 1
  | (), 1, 2 => 1
  | (), 2, 2 => 1
  | (), _, _ => 0

/-- Support-enlarged renormalized kernel on `Fin 3`: `0 -> {0, 2}` uniformly (`1/2, 1/2`),
`1 -> {1, 2}` uniformly (`1/2, 1/2`), `2 -> 2` (prob 1). Every previously positive transition
remains positive, yet states `0` and `1` become predictively merged. -/
private def renormKernelEnlarged : Unit → Fin 3 → Fin 3 → ℚ
  | (), 0, 0 => 1 / 2
  | (), 0, 2 => 1 / 2
  | (), 1, 1 => 1 / 2
  | (), 1, 2 => 1 / 2
  | (), 2, 2 => 1
  | (), _, _ => 0

/-- Explicit witness that enlarging the support of a single transition kernel and
renormalizing its weights can merge previously separated predictive equivalence classes
(explaining why `predictive_new_test_refines_classes` requires retaining prior kernels). -/
theorem predictive_renormalization_can_merge :
    (∀ x y : Fin 3, renormKernelInit () x y ≠ 0 → renormKernelEnlarged () x y ≠ 0) ∧
    (∀ x : Fin 3, ∑ y : Fin 3, renormKernelInit () x y = 1) ∧
    (∀ x : Fin 3, ∑ y : Fin 3, renormKernelEnlarged () x y = 1) ∧
    ¬ CoarsestPredEq renormKernelInit renormObs Set.univ (0 : Fin 3) (1 : Fin 3) ∧
    CoarsestPredEq renormKernelEnlarged renormObs Set.univ (0 : Fin 3) (1 : Fin 3) := by
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · intro x y h
    fin_cases x <;> fin_cases y <;> simp [renormKernelInit, renormKernelEnlarged] at h ⊢
  · intro x
    fin_cases x <;> simp [Fin.sum_univ_three, renormKernelInit]
  · intro x
    fin_cases x <;> simp [Fin.sum_univ_three, renormKernelEnlarged] <;> norm_num
  · rintro ⟨R, ⟨_, hObs, hLump⟩, hR01⟩
    let C : Fin 3 → Prop := fun z => renormObs z = false
    have hSat : ∀ u v : Fin 3, R u v → (C u ↔ C v) := by
      intro u v huv
      simp [C, hObs u v huv]
    have hEq := hLump () (Set.mem_univ ()) C hSat 0 1 hR01
    have hLhs : ∑ z ∈ Finset.univ.filter C, renormKernelInit () 0 z = 0 := by
      rw [Finset.sum_filter, Fin.sum_univ_three]
      simp [renormObs, renormKernelInit]
    have hRhs : ∑ z ∈ Finset.univ.filter C, renormKernelInit () 1 z = 1 := by
      rw [Finset.sum_filter, Fin.sum_univ_three]
      simp [renormObs, renormKernelInit]
    rw [hLhs, hRhs] at hEq
    norm_num at hEq
  · refine ⟨fun x y => renormObs x = renormObs y, ⟨?_, fun _ _ h => h, ?_⟩, rfl⟩
    · exact ⟨fun _ => rfl, fun h => h.symm, fun h1 h2 => h1.trans h2⟩
    · intro a _ C instDec hSat x y hObsXY
      cases a
      have hC01 : C 0 ↔ C 1 := hSat 0 1 rfl
      have h01Eq : ∑ z ∈ Finset.univ.filter C, renormKernelEnlarged () 0 z =
          ∑ z ∈ Finset.univ.filter C, renormKernelEnlarged () 1 z := by
        simp only [Finset.sum_filter, Fin.sum_univ_three, renormKernelEnlarged, Fin.isValue]
        by_cases hC0 : C 0
        · have hC1 : C 1 := hC01.mp hC0
          simp [hC0, hC1]
        · have hC1 : ¬ C 1 := fun h => hC0 (hC01.mpr h)
          simp [hC0, hC1]
      fin_cases x <;> fin_cases y
      · rfl
      · exact h01Eq
      · simp [renormObs] at hObsXY
      · exact h01Eq.symm
      · rfl
      · simp [renormObs] at hObsXY
      · simp [renormObs] at hObsXY
      · simp [renormObs] at hObsXY
      · rfl

/-- Controlled viability step operator `Phi(W)`: states in the permitted region `K` admitting
at least one controller action `u ∈ U` whose adversarial next-state set `F x u` is nonempty
and contained inside `W`. -/
def viabOp {S U : Type*} (K : Set S) (ctrl : Set U) (F : S → U → Set S) (W : Set S) : Set S :=
  {x ∈ K | ∃ u ∈ ctrl, (F x u).Nonempty ∧ F x u ⊆ W}

/-- Order-homomorphism wrapper for `viabOp`, certifying monotonicity in `W`. -/
def viabHom {S U : Type*} (K : Set S) (ctrl : Set U) (F : S → U → Set S) : Set S →o Set S where
  toFun := viabOp K ctrl F
  monotone' := by
    intro W₁ W₂ hW x ⟨hxK, u, hu, hNe, hSub⟩
    exact ⟨hxK, u, hu, hNe, Set.Subset.trans hSub hW⟩

/-- The controlled viability kernel `W = gfp(Phi)` as the greatest fixed point of `viabHom`. -/
def viabilityKernel {S U : Type*} (K : Set S) (ctrl : Set U) (F : S → U → Set S) : Set S :=
  OrderHom.gfp (viabHom K ctrl F)

/-- `viabilityKernel K ctrl F` is a fixed point of `viabOp` contained in `K` and contains
every controlled-invariant subset `Z ⊆ viabOp K ctrl F Z`. -/
theorem viability_kernel_is_greatest_invariant {S U : Type*}
    (K : Set S) (ctrl : Set U) (F : S → U → Set S) :
    viabOp K ctrl F (viabilityKernel K ctrl F) = viabilityKernel K ctrl F ∧
    viabilityKernel K ctrl F ⊆ K ∧
    (∀ Z : Set S, Z ⊆ viabOp K ctrl F Z → Z ⊆ viabilityKernel K ctrl F) := by
  refine ⟨OrderHom.map_gfp (viabHom K ctrl F), ?_, ?_⟩
  · intro x hx
    unfold viabilityKernel at hx
    rw [← OrderHom.map_gfp (viabHom K ctrl F)] at hx
    exact hx.1
  · intro Z hZ
    exact OrderHom.le_gfp (viabHom K ctrl F) hZ

/-- Controlled Viability Monotonicity: enlarging controller actions (`ctrl₁ ⊆ ctrl₂`)
enlarges the viability kernel `W = gfp(Phi)`, while enlarging adversarial outcome sets
(`F₁ x u ⊆ F₂ x u`, with total `F₁` on `K × ctrl`) shrinks `W = gfp(Phi)`. -/
theorem viability_controller_mono_adversary_anti {S U : Type*} (K : Set S)
    {ctrl₁ ctrl₂ : Set U} (hCtrl : ctrl₁ ⊆ ctrl₂)
    (F₁ F₂ : S → U → Set S)
    (hAdv : ∀ x ∈ K, ∀ u ∈ ctrl₁, F₁ x u ⊆ F₂ x u)
    (hTot : ∀ x ∈ K, ∀ u ∈ ctrl₁, (F₁ x u).Nonempty) :
    viabilityKernel K ctrl₁ F₁ ⊆ viabilityKernel K ctrl₂ F₁ ∧
    viabilityKernel K ctrl₁ F₂ ⊆ viabilityKernel K ctrl₁ F₁ := by
  constructor
  · apply OrderHom.le_gfp (viabHom K ctrl₂ F₁)
    intro x hx
    unfold viabilityKernel at hx
    rw [← OrderHom.map_gfp (viabHom K ctrl₁ F₁)] at hx
    rcases hx with ⟨hxK, u, hu, hNe, hSub⟩
    exact ⟨hxK, u, hCtrl hu, hNe, hSub⟩
  · apply OrderHom.le_gfp (viabHom K ctrl₁ F₁)
    intro x hx
    unfold viabilityKernel at hx
    rw [← OrderHom.map_gfp (viabHom K ctrl₁ F₂)] at hx
    rcases hx with ⟨hxK, u, hu, _, hSub⟩
    exact ⟨hxK, u, hu, hTot x hxK u hu, Set.Subset.trans (hAdv x hxK u hu) hSub⟩

end PurposeTypedTriad

/-! ## 3. Open Invariant Generation (`Vol V Thm 6.1`: `D f = B w`) -/

section OpenInvariantGeneration

variable {V W Z : Type*}
  [AddCommGroup V] [Module ℚ V]
  [AddCommGroup W] [Module ℚ W]
  [AddCommGroup Z] [Module ℚ Z]

/-- The open coupling operator `(f, w) ↦ D f - B w` whose kernel consists of all coupled
open invariants `{(f, w) | D f = B w}` (`Vol V Thm 6.1`). -/
def openCouplingMap (D : V →ₗ[ℚ] Z) (B : W →ₗ[ℚ] Z) : V × W →ₗ[ℚ] Z :=
  D.coprod (-B)

@[simp]
theorem openCouplingMap_apply (D : V →ₗ[ℚ] Z) (B : W →ₗ[ℚ] Z) (p : V × W) :
    openCouplingMap D B p = D p.1 - B p.2 := by
  simp [openCouplingMap, sub_eq_add_neg]

theorem mem_ker_openCouplingMap_iff (D : V →ₗ[ℚ] Z) (B : W →ₗ[ℚ] Z) (p : V × W) :
    p ∈ LinearMap.ker (openCouplingMap D B) ↔ D p.1 = B p.2 := by
  simp [LinearMap.mem_ker, sub_eq_zero]

theorem range_openCouplingMap (D : V →ₗ[ℚ] Z) (B : W →ₗ[ℚ] Z) :
    LinearMap.range (openCouplingMap D B) = LinearMap.range D ⊔ LinearMap.range B := by
  have hNeg : LinearMap.range (-B) = LinearMap.range B := by
    ext z
    constructor
    · rintro ⟨w, hw⟩
      exact ⟨-w, by simpa using hw⟩
    · rintro ⟨w, hw⟩
      exact ⟨-w, by simpa using hw⟩
  simpa [openCouplingMap, hNeg] using LinearMap.range_coprod D (-B)

/-- Exact Open Invariant Kernel Dimension Formula (`Vol V Thm 6.1`): over arbitrary
finite-dimensional `ℚ`-vector spaces, the subspace `{(f, w) | D f = B w}` has exact
dimension `dim V + dim W - dim (range D ⊔ range B)`. -/
theorem open_invariant_kernel_dim_exact
    [FiniteDimensional ℚ V] [FiniteDimensional ℚ W]
    (D : V →ₗ[ℚ] Z) (B : W →ₗ[ℚ] Z) :
    Module.finrank ℚ (LinearMap.ker (openCouplingMap D B)) =
      Module.finrank ℚ V + Module.finrank ℚ W -
        Module.finrank ℚ (↥(LinearMap.range D ⊔ LinearMap.range B)) := by
  have hRN := LinearMap.finrank_range_add_finrank_ker (openCouplingMap D B)
  rw [range_openCouplingMap, Module.finrank_prod] at hRN
  omega

/-- Exact Recoverable-Reading Dimension Identity (`Vol V Eq. 6.2`) and Kernel Decomposition:
`dim(range D ⊓ range B) = dim(range D) + dim(range B) - dim(range D ⊔ range B)` and
`dim ker(D, -B) = dim ker D + dim ker B + dim(range D ⊓ range B)`. -/
theorem open_invariant_recoverable_dim_exact
    [FiniteDimensional ℚ V] [FiniteDimensional ℚ W]
    (D : V →ₗ[ℚ] Z) (B : W →ₗ[ℚ] Z) :
    Module.finrank ℚ (↥(LinearMap.range D ⊓ LinearMap.range B)) =
      Module.finrank ℚ (LinearMap.range D) + Module.finrank ℚ (LinearMap.range B) -
        Module.finrank ℚ (↥(LinearMap.range D ⊔ LinearMap.range B)) ∧
    Module.finrank ℚ (LinearMap.ker (openCouplingMap D B)) =
      Module.finrank ℚ (LinearMap.ker D) + Module.finrank ℚ (LinearMap.ker B) +
        Module.finrank ℚ (↥(LinearMap.range D ⊓ LinearMap.range B)) := by
  have hGrass := Submodule.finrank_sup_add_finrank_inf_eq (LinearMap.range D) (LinearMap.range B)
  have hRND := LinearMap.finrank_range_add_finrank_ker D
  have hRNB := LinearMap.finrank_range_add_finrank_ker B
  have hKer := open_invariant_kernel_dim_exact D B
  constructor <;> omega

/-- Left-Kernel Obstruction Certificate (`Vol V Thm 6.1`): any covector `u : Z →ₗ[ℚ] ℚ` in
the left kernel of `B` (`∀ w, u (B w) = 0`) satisfying `u (D f) ≠ 0` certifies that no
boundary weight vector `w` can satisfy `D f = B w`. -/
theorem open_invariant_obstruction_witness
    (D : V →ₗ[ℚ] Z) (B : W →ₗ[ℚ] Z) (f : V) (u : Z →ₗ[ℚ] ℚ)
    (hLeftKer : ∀ w : W, u (B w) = 0) (hNonZero : u (D f) ≠ 0) :
    ¬ ∃ w : W, D f = B w := by
  rintro ⟨w, hw⟩
  apply hNonZero
  rw [hw]
  exact hLeftKer w

/-- Tautological Bookkeeping Trivialization: when the boundary meter channel is copied
tautologically from the system difference operator (`B = D`), every vertex reading `f`
satisfies `D f = B w` trivially with `w = f`, and the recoverable intersection collapses to
the full `range D`, confirming why pre-registered meters and held-out edges are required. -/
theorem tautological_bookkeeping_trivializes_generation
    [FiniteDimensional ℚ V] (D : V →ₗ[ℚ] Z) :
    (∀ f : V, (f, f) ∈ LinearMap.ker (openCouplingMap D D)) ∧
    (LinearMap.range D ⊓ LinearMap.range D : Submodule ℚ Z) = LinearMap.range D ∧
    Module.finrank ℚ (LinearMap.ker (openCouplingMap D D)) =
      Module.finrank ℚ V + Module.finrank ℚ (LinearMap.ker D) := by
  refine ⟨?_, inf_idem _, ?_⟩
  · intro f
    rw [mem_ker_openCouplingMap_iff]
  · have hKer := open_invariant_kernel_dim_exact D D
    have hRND := LinearMap.finrank_range_add_finrank_ker D
    rw [sup_idem] at hKer
    omega

end OpenInvariantGeneration

/-! ## 4. Weyl-Heisenberg Shift-and-Clock Descent & Infinite-Dimensional Unilateral Shift -/

section WeylAndUnilateralShift

/-- The `2 × 2` rational Pauli shift operator `X = [[0, 1], [1, 0]]`. -/
def pauliX : Matrix (Fin 2) (Fin 2) ℚ := !![0, 1; 1, 0]

/-- The `2 × 2` rational Pauli clock operator `Z = [[1, 0], [0, -1]]`. -/
def pauliZ : Matrix (Fin 2) (Fin 2) ℚ := !![1, 0; 0, -1]

/-- Exact Weyl-Heisenberg shift-and-clock anti-commutation `Z * X = -(X * Z)` (`zeta = -1`)
together with unitarity/involution identities `X^2 = I` and `Z^2 = I`. -/
theorem weyl_pauli_anticommute :
    pauliZ * pauliX = -(pauliX * pauliZ) ∧
    pauliX * pauliX = (1 : Matrix (Fin 2) (Fin 2) ℚ) ∧
    pauliZ * pauliZ = (1 : Matrix (Fin 2) (Fin 2) ℚ) := by
  refine ⟨?_, ?_, ?_⟩
  · ext i j
    fin_cases i <;> fin_cases j <;>
      simp [pauliX, pauliZ, Matrix.mul_apply, Fin.sum_univ_two]
  · ext i j
    fin_cases i <;> fin_cases j <;>
      simp [pauliX, Matrix.mul_apply, Fin.sum_univ_two]
  · ext i j
    fin_cases i <;> fin_cases j <;>
      simp [pauliZ, Matrix.mul_apply, Fin.sum_univ_two]

/-- General Weyl-Heisenberg common-eigenvector obstruction: over any field `K`, if two
injective linear operators `U, V` satisfy `V ∘ U = zeta • (U ∘ V)` with nontrivial phase
`zeta ≠ 1`, then `U` and `V` admit no nonzero simultaneous eigenvector. -/
theorem weyl_shift_clock_no_common_eigenvector {K E : Type*} [Field K]
    [AddCommGroup E] [Module K E]
    (U V : E →ₗ[K] E) (zeta : K) (hZeta : zeta ≠ 1)
    (hRel : ∀ v, V (U v) = zeta • U (V v))
    (hUInj : Function.Injective U) (hVInj : Function.Injective V)
    (v : E) (lam mu : K) (hU : U v = lam • v) (hV : V v = mu • v) :
    v = 0 := by
  by_contra hv
  have hLam : lam ≠ 0 := by
    intro h0
    apply hv
    apply hUInj
    rw [hU, h0, zero_smul, map_zero]
  have hMu : mu ≠ 0 := by
    intro h0
    apply hv
    apply hVInj
    rw [hV, h0, zero_smul, map_zero]
  have h1 : V (U v) = (lam * mu) • v := by
    rw [hU, map_smul, hV, smul_smul]
  have h2 : zeta • U (V v) = (zeta * (mu * lam)) • v := by
    rw [hV, map_smul, hU, smul_smul, smul_smul, mul_assoc]
  have hEq : (lam * mu) • v = (zeta * (lam * mu)) • v := by
    have h := hRel v
    rw [h1, h2, mul_comm mu lam] at h
    exact h
  have hZero : ((1 - zeta) * (lam * mu)) • v = 0 := by
    have hSub : (lam * mu) • v - (zeta * (lam * mu)) • v = 0 := sub_eq_zero.mpr hEq
    rw [← sub_smul] at hSub
    have hFac : lam * mu - zeta * (lam * mu) = (1 - zeta) * (lam * mu) := by ring
    rwa [hFac] at hSub
  rcases smul_eq_zero.mp hZero with hScalar | hv0
  · have h1m : (1 - zeta) ≠ 0 := sub_ne_zero.mpr (Ne.symm hZeta)
    have hProd : lam * mu ≠ 0 := mul_ne_zero hLam hMu
    exact mul_ne_zero h1m hProd hScalar
  · exact hv hv0

/-- Rational Pauli instantiation of the Weyl-Heisenberg descent obstruction: `pauliX` and
`pauliZ` admit no nonzero simultaneous eigenvector (and hence no common eigenbasis) on
`Fin 2 → ℚ`. -/
theorem weyl_shift_clock_no_common_eigenbasis
    (v : Fin 2 → ℚ) (lam mu : ℚ)
    (hX : pauliX.mulVec v = lam • v) (hZ : pauliZ.mulVec v = mu • v) :
    v = 0 := by
  let U : (Fin 2 → ℚ) →ₗ[ℚ] (Fin 2 → ℚ) := Matrix.toLin' pauliX
  let V : (Fin 2 → ℚ) →ₗ[ℚ] (Fin 2 → ℚ) := Matrix.toLin' pauliZ
  have hAnti := weyl_pauli_anticommute
  have hRel : ∀ w, V (U w) = (-1 : ℚ) • U (V w) := by
    intro w
    change pauliZ.mulVec (pauliX.mulVec w) = (-1 : ℚ) • pauliX.mulVec (pauliZ.mulVec w)
    rw [Matrix.mulVec_mulVec, Matrix.mulVec_mulVec, hAnti.1, Matrix.neg_mulVec, neg_one_smul]
  have hUInj : Function.Injective U := by
    intro a b hab
    have h : pauliX.mulVec (pauliX.mulVec a) = pauliX.mulVec (pauliX.mulVec b) :=
      congrArg pauliX.mulVec hab
    rw [Matrix.mulVec_mulVec, Matrix.mulVec_mulVec, hAnti.2.1, Matrix.one_mulVec,
      Matrix.one_mulVec] at h
    exact h
  have hVInj : Function.Injective V := by
    intro a b hab
    have h : pauliZ.mulVec (pauliZ.mulVec a) = pauliZ.mulVec (pauliZ.mulVec b) :=
      congrArg pauliZ.mulVec hab
    rw [Matrix.mulVec_mulVec, Matrix.mulVec_mulVec, hAnti.2.2, Matrix.one_mulVec,
      Matrix.one_mulVec] at h
    exact h
  exact weyl_shift_clock_no_common_eigenvector U V (-1 : ℚ) (by norm_num)
    hRel hUInj hVInj v lam mu hX hZ

/-- Infinite-dimensional rational sequence space modeling unilateral boundary shifts. -/
abbrev Seq := ℕ → ℚ

/-- The right unilateral shift `S` on `Seq`: `(S f)(0) = 0`, `(S f)(n + 1) = f n`. -/
def shiftS : Seq →ₗ[ℚ] Seq where
  toFun f := fun n => match n with | 0 => 0 | n + 1 => f n
  map_add' f g := by
    funext n
    cases n <;> simp
  map_smul' c f := by
    funext n
    cases n <;> simp

/-- The left shift adjoint `S*` on `Seq`: `(S* f)(n) = f (n + 1)`. -/
def shiftAdj : Seq →ₗ[ℚ] Seq where
  toFun f := fun n => f (n + 1)
  map_add' f g := by funext n; rfl
  map_smul' c f := by funext n; rfl

/-- The rank-1 boundary coordinate projection `P₀` on `Seq`: `(P₀ f)(0) = f 0`,
`(P₀ f)(n + 1) = 0`. -/
def proj0 : Seq →ₗ[ℚ] Seq where
  toFun f := fun n => match n with | 0 => f 0 | _ + 1 => 0
  map_add' f g := by
    funext n
    cases n <;> simp
  map_smul' c f := by
    funext n
    cases n <;> simp

/-- Exact Toeplitz isometry identity `S* ∘ S = id`. -/
theorem unilateral_shift_isometry :
    shiftAdj.comp shiftS = LinearMap.id := by
  ext f n
  rfl

/-- Exact Toeplitz co-isometry defect identity `S ∘ S* = id - P₀`. -/
theorem unilateral_shift_coisometry_defect :
    shiftS.comp shiftAdj = LinearMap.id - proj0 := by
  ext f n
  cases n <;> simp [shiftS, shiftAdj, proj0]

/-- Strict infinite-dimensional non-unitarity: `S` is injective yet non-surjective
(no sequence maps to the boundary impulse `e₀`). -/
theorem unilateral_shift_not_unitary :
    Function.Injective shiftS ∧ ¬ Function.Surjective shiftS := by
  constructor
  · intro f g h
    have hAdj := congrArg shiftAdj h
    simpa [shiftAdj, shiftS] using hAdj
  · intro hSurj
    let e0 : Seq := fun n => if n = 0 then 1 else 0
    rcases hSurj e0 with ⟨f, hf⟩
    have h0 : shiftS f 0 = e0 0 := congrFun hf 0
    simp [shiftS, e0] at h0

/-- Non-unital CP channel `X ↦ S ∘ X ∘ S*` on `End(Seq)`. -/
def phiNonUnital (X : Seq →ₗ[ℚ] Seq) : Seq →ₗ[ℚ] Seq :=
  shiftS.comp (X.comp shiftAdj)

/-- Unital CP channel `X ↦ S* ∘ X ∘ S` on `End(Seq)`. -/
def phiUnital (X : Seq →ₗ[ℚ] Seq) : Seq →ₗ[ℚ] Seq :=
  shiftAdj.comp (X.comp shiftS)

private theorem phiNonUnital_iterate_vanish (X : Seq →ₗ[ℚ] Seq) :
    ∀ k (f : Seq) i, i < k → (phiNonUnital^[k] X) f i = 0 := by
  intro k
  induction k with
  | zero =>
      intro f i hi
      omega
  | succ k ih =>
      intro f i hi
      rw [Function.iterate_succ_apply']
      cases i with
      | zero =>
          simp [phiNonUnital, shiftS]
      | succ j =>
          simp only [phiNonUnital, LinearMap.comp_apply, shiftS, LinearMap.coe_mk,
            AddHom.coe_mk]
          exact ih (shiftAdj f) j (Nat.lt_of_succ_lt_succ hi)

/-- Exact separation between the non-unital shift channel `X ↦ S X S*` and the unital
shift channel `X ↦ S* X S`:
1. `phiUnital` fixes every scalar operator `c • id` (hence all iterates fix `id`);
2. `phiNonUnital` does not fix `id` (`phiNonUnital id = id - P₀`);
3. Every `k`-th iterate `phiNonUnital^[k] X` annihilates all coordinates `i < k`, forcing
   the fixed-point space of `phiNonUnital` to collapse strictly to `{0}`. -/
theorem unital_vs_nonunital_shift_separation :
    (∀ c : ℚ, phiUnital (c • LinearMap.id) = c • LinearMap.id) ∧
    (∀ k : ℕ, (phiUnital^[k] LinearMap.id) = LinearMap.id) ∧
    (phiNonUnital LinearMap.id = LinearMap.id - proj0) ∧
    (∀ (X : Seq →ₗ[ℚ] Seq) (k : ℕ) (f : Seq) (i : ℕ),
      i < k → (phiNonUnital^[k] X) f i = 0) ∧
    (∀ X : Seq →ₗ[ℚ] Seq, phiNonUnital X = X → X = 0) := by
  have hUnitalScalar : ∀ c : ℚ, phiUnital (c • LinearMap.id) = c • LinearMap.id := by
    intro c
    ext f n
    simp [phiUnital, shiftAdj, shiftS]
  have hUnitalId : phiUnital LinearMap.id = LinearMap.id := by
    simpa using hUnitalScalar 1
  refine ⟨hUnitalScalar, ?_, ?_, phiNonUnital_iterate_vanish, ?_⟩
  · intro k
    induction k with
    | zero => rfl
    | succ k ih =>
        rw [Function.iterate_succ_apply', ih, hUnitalId]
  · ext f n
    cases n <;> simp [phiNonUnital, shiftS, shiftAdj, proj0]
  · intro X hFix
    have hIter : ∀ k : ℕ, (phiNonUnital^[k] X) = X := by
      intro k
      induction k with
      | zero => rfl
      | succ k ih => rw [Function.iterate_succ_apply', ih, hFix]
    ext f i
    have h0 := phiNonUnital_iterate_vanish X (i + 1) f i (Nat.lt_succ_self i)
    rw [hIter (i + 1)] at h0
    exact h0

end WeylAndUnilateralShift

/-! ## 5. Kesten-Stigum Tree Copy-Path (`p > 1/2`) vs. Ancestral Reconstruction (`p > 1/sqrt(2)`) -/

section KestenStigumWindow

/-- One-step Galton-Watson copy-path survival recursion `s ↦ 1 - (1 - p s)^2` on a binary
broadcasting tree with independent faithful copy probability `p`. -/
def copySurvivalStep (p s : ℚ) : ℚ :=
  1 - (1 - p * s) ^ 2

/-- Closed-form infinite-tree copy-path survival probability `s(p) = (2p - 1) / p^2` for
`p > 1/2`. -/
def copySurvivalProb (p : ℚ) : ℚ :=
  (2 * p - 1) / p ^ 2

/-- Optimal archived-provenance root-bit inference accuracy `(1 + s(p)) / 2` when edge copy
marks are retained. -/
def archivedInferenceAcc (p : ℚ) : ℚ :=
  (1 + copySurvivalProb p) / 2

/-- Exact Galton-Watson fixed-point dichotomy for binary-tree copy-path persistence:
for `p ∈ (1/2, 1]`, `s(p) = (2p - 1) / p^2` is a strictly positive fixed point in `(0, 1]`,
whereas for `p ≤ 1/2` (with `p ≥ 0`), `s = 0` is the unique nonnegative fixed point. -/
theorem kesten_stigum_copy_survival_fixed_point :
    (∀ p : ℚ, 1 / 2 < p → p ≤ 1 →
      0 < copySurvivalProb p ∧ copySurvivalProb p ≤ 1 ∧
      copySurvivalStep p (copySurvivalProb p) = copySurvivalProb p) ∧
    (∀ p s : ℚ, 0 ≤ p → p ≤ 1 / 2 → 0 ≤ s →
      copySurvivalStep p s = s → s = 0) := by
  constructor
  · intro p hp1 hp2
    have hpPos : 0 < p := by linarith
    have hpNe : p ≠ 0 := ne_of_gt hpPos
    have hpSqPos : 0 < p ^ 2 := sq_pos_of_pos hpPos
    refine ⟨?_, ?_, ?_⟩
    · unfold copySurvivalProb
      exact div_pos (by linarith) hpSqPos
    · unfold copySurvivalProb
      rw [div_le_one hpSqPos]
      nlinarith [sq_nonneg (p - 1)]
    · unfold copySurvivalStep copySurvivalProb
      field_simp [hpNe]
      ring
  · intro p s hp0 hpHalf hs hFix
    unfold copySurvivalStep at hFix
    have hFac : s * ((1 - 2 * p) + p ^ 2 * s) = 0 := by linarith
    rcases mul_eq_zero.mp hFac with hs0 | hPos
    · exact hs0
    · by_cases hEqHalf : p = 1 / 2
      · subst hEqHalf
        nlinarith
      · have hLt : p < 1 / 2 := lt_of_le_of_ne hpHalf hEqHalf
        have hStrict : 0 < 1 - 2 * p := by linarith
        have hTerm : 0 ≤ p ^ 2 * s := mul_nonneg (sq_nonneg p) hs
        linarith

/-- Exact algebraic Kesten-Stigum threshold separation:
`1/2 < 3/5` and `(1/2)^2 < (3/5)^2 < 1/2` (equivalently `2 * (3/5) > 1` while
`2 * (3/5)^2 < 1`), certifying that the intermediate window `p ∈ (1/2, 1/sqrt(2))` between
causal copy-path survival (`p > 1/2`) and unmarked statistical ancestral reconstruction
(`p > 1/sqrt(2)`) is strictly nonempty. -/
theorem kesten_stigum_threshold_separation :
    (1 / 2 : ℚ) < (3 / 5 : ℚ) ∧
    (1 / 2 : ℚ) ^ 2 < (3 / 5 : ℚ) ^ 2 ∧
    (3 / 5 : ℚ) ^ 2 < (1 / 2 : ℚ) ∧
    1 < 2 * (3 / 5 : ℚ) ∧
    2 * (3 / 5 : ℚ) ^ 2 < 1 := by
  norm_num

/-- Provenance-archiving gain across the entire Kesten-Stigum intermediate window
`p ∈ (1/2, 1/sqrt(2))`: for every `p` with `1/2 < p` and `2 p^2 < 1`, causal copy-path
survival is strictly positive and archiving edge marks achieves accuracy strictly above
the `1/2` unmarked reconstruction floor, attaining exact values `s(3/5) = 5/9` and
archived accuracy `7/9` at `p = 3/5`. -/
theorem kesten_stigum_intermediate_provenance_gain :
    (∀ p : ℚ, 1 / 2 < p → 2 * p ^ 2 < 1 →
      0 < copySurvivalProb p ∧ (1 / 2 : ℚ) < archivedInferenceAcc p) ∧
    copySurvivalProb (3 / 5 : ℚ) = (5 / 9 : ℚ) ∧
    archivedInferenceAcc (3 / 5 : ℚ) = (7 / 9 : ℚ) := by
  refine ⟨?_, ?_, ?_⟩
  · intro p hp1 _
    have hpPos : 0 < p := by linarith
    have hSurv : 0 < copySurvivalProb p := by
      unfold copySurvivalProb
      exact div_pos (by linarith) (sq_pos_of_pos hpPos)
    refine ⟨hSurv, ?_⟩
    unfold archivedInferenceAcc
    linarith
  · unfold copySurvivalProb
    norm_num
  · unfold archivedInferenceAcc copySurvivalProb
    norm_num

end KestenStigumWindow

/-! ## 6. Koszul Duality Hilbert-Series Inversion & Non-Koszul Obstructions -/

section KoszulConstraintDuality

/-- Discrete Cauchy convolution `(a * b)_k = ∑_{j=0}^k a(j) * b(k - j)` on formal integer
Hilbert-series coefficient sequences `ℕ → ℤ`. -/
def cauchyProd (a b : ℕ → ℤ) (k : ℕ) : ℤ :=
  ∑ j ∈ Finset.range (k + 1), a j * b (k - j)

/-- Unit series `1 = (1, 0, 0, ...)` for Cauchy convolution. -/
def deltaZero (k : ℕ) : ℤ :=
  if k = 0 then 1 else 0

private theorem cauchyProd_comm (a b : ℕ → ℤ) (k : ℕ) :
    cauchyProd a b k = cauchyProd b a k := by
  unfold cauchyProd
  rw [← Finset.sum_range_reflect (fun j => b j * a (k - j)) (k + 1)]
  apply Finset.sum_congr rfl
  intro j hj
  have hjk : j ≤ k := Nat.lt_succ_iff.mp (Finset.mem_range.mp hj)
  have h1 : k + 1 - 1 - j = k - j := by omega
  have h2 : k - (k - j) = j := by omega
  rw [h1, h2, mul_comm]

private theorem cauchyProd_assoc (a b c : ℕ → ℤ) (k : ℕ) :
    cauchyProd (cauchyProd a b) c k = cauchyProd a (cauchyProd b c) k := by
  unfold cauchyProd
  simp_rw [Finset.sum_mul, Finset.mul_sum]
  rw [Finset.sum_sigma', Finset.sum_sigma']
  refine Finset.sum_bij (fun p _ => ⟨p.2, p.1 - p.2⟩) ?_ ?_ ?_ ?_
  · intro ⟨i, j⟩ hp
    simp only [Finset.mem_sigma, Finset.mem_range] at hp ⊢
    omega
  · intro ⟨i₁, j₁⟩ hp₁ ⟨i₂, j₂⟩ hp₂ hEq
    simp only [Finset.mem_sigma, Finset.mem_range] at hp₁ hp₂
    simp only [Sigma.mk.inj_iff, heq_eq_eq] at hEq
    rcases hEq with ⟨hj, hsub⟩
    have hi : i₁ = i₂ := by omega
    subst hi
    subst hj
    rfl
  · intro ⟨j, m⟩ hjm
    simp only [Finset.mem_sigma, Finset.mem_range] at hjm
    refine ⟨⟨j + m, j⟩, ?_, ?_⟩
    · simp only [Finset.mem_sigma, Finset.mem_range]
      omega
    · simp
  · intro ⟨i, j⟩ hp
    simp only [Finset.mem_sigma, Finset.mem_range] at hp
    have hSub : k - j - (i - j) = k - i := by omega
    rw [hSub, mul_assoc]

private theorem cauchyProd_deltaZero_left (a : ℕ → ℤ) (k : ℕ) :
    cauchyProd deltaZero a k = a k := by
  unfold cauchyProd deltaZero
  rw [Finset.sum_eq_single 0]
  · simp
  · intro j _ hj0
    simp [hj0]
  · intro h0
    exfalso
    exact h0 (Finset.mem_range.mpr (Nat.succ_pos k))

private theorem cauchyProd_deltaZero_right (a : ℕ → ℤ) (k : ℕ) :
    cauchyProd a deltaZero k = a k := by
  rw [cauchyProd_comm, cauchyProd_deltaZero_left]

private theorem cauchyProd_one_inv (k : ℕ) :
    cauchyProd (fun _ => (1 : ℤ)) (fun j => if j = 0 then 1 else if j = 1 then -1 else 0) k =
      deltaZero k := by
  cases k with
  | zero =>
      simp [cauchyProd, deltaZero]
  | succ m =>
      unfold cauchyProd deltaZero
      simp only [Nat.succ_ne_zero, ↓reduceIte, one_mul]
      rw [Finset.sum_range_succ, Finset.sum_range_succ]
      have hPrev :
          ∑ j ∈ Finset.range m,
            (if m + 1 - j = 0 then (1 : ℤ) else if m + 1 - j = 1 then -1 else 0) = 0 := by
        apply Finset.sum_eq_zero
        intro j hj
        have hjm : j < m := Finset.mem_range.mp hj
        have h1 : m + 1 - j ≠ 0 := by omega
        have h2 : m + 1 - j ≠ 1 := by omega
        simp [h1, h2]
      rw [hPrev]
      have hSub1 : m + 1 - m = 1 := by omega
      simp [hSub1]

/-- Homogeneous degree-`k` Hilbert dimension of the `n`-variable symmetric algebra
`Sym(K^n)`: `h_Sym(0, k) = δ_{k,0}` and `h_Sym(n, k) = C(n + k - 1, k)` for `n ≥ 1`. -/
def symHilbCoeff (n k : ℕ) : ℤ :=
  match n with
  | 0 => deltaZero k
  | m + 1 => (Nat.choose (m + k) k : ℤ)

/-- Alternating degree-`k` Hilbert coefficient `(-1)^k * dim Λ^k(K^n) = (-1)^k * C(n, k)`
for the Koszul dual exterior algebra `Λ((K^n)*)`. -/
def extAltHilbCoeff (n k : ℕ) : ℤ :=
  ((-1 : ℤ) ^ k) * (Nat.choose n k : ℤ)

private theorem symHilbCoeff_succ (n k : ℕ) :
    symHilbCoeff (n + 1) k = cauchyProd (symHilbCoeff n) (fun _ => 1) k := by
  cases n with
  | zero =>
      have h0 : symHilbCoeff 0 = deltaZero := rfl
      rw [h0, cauchyProd_deltaZero_left]
      simp [symHilbCoeff]
  | succ m =>
      unfold cauchyProd symHilbCoeff
      simp only [mul_one]
      induction k with
      | zero => simp
      | succ k ih =>
          rw [Finset.sum_range_succ, ← ih]
          norm_cast
          have hStep : m + 1 + (k + 1) = (m + 1 + k) + 1 := by omega
          rw [hStep, Nat.choose_succ_succ]
          have hL : m + (k + 1) = m + 1 + k := by omega
          rw [hL, add_comm]

private theorem extAltHilbCoeff_succ (n k : ℕ) :
    extAltHilbCoeff (n + 1) k =
      cauchyProd (extAltHilbCoeff n) (fun j => if j = 0 then 1 else if j = 1 then -1 else 0) k := by
  cases k with
  | zero =>
      simp [cauchyProd, extAltHilbCoeff]
  | succ m =>
      unfold cauchyProd
      rw [Finset.sum_range_succ, Finset.sum_range_succ]
      have hPrev :
          ∑ j ∈ Finset.range m,
            extAltHilbCoeff n j *
              (if m + 1 - j = 0 then (1 : ℤ) else if m + 1 - j = 1 then -1 else 0) = 0 := by
        apply Finset.sum_eq_zero
        intro j hj
        have hjm : j < m := Finset.mem_range.mp hj
        have h1 : m + 1 - j ≠ 0 := by omega
        have h2 : m + 1 - j ≠ 1 := by omega
        simp [h1, h2]
      rw [hPrev, zero_add]
      have hSub1 : m + 1 - m = 1 := by omega
      have hSub2 : m + 1 - (m + 1) = 0 := by omega
      simp only [hSub1, hSub2, Nat.one_ne_zero, ↓reduceIte, mul_one, mul_neg_one]
      unfold extAltHilbCoeff
      rw [Nat.choose_succ_succ, Nat.cast_add, pow_succ]
      ring

/-- Koszul Hilbert-Series Inversion Identity for `(Sym(K^n), Λ((K^n)*))`: for EVERY dimension
`n : ℕ` and EVERY homogeneous degree `k : ℕ`, the formal Cauchy product of `H_{Sym(K^n)}(t)`
and `H_{Λ((K^n)*)}(-t)` equals the exact identity series `1` (`δ_{k, 0}`). -/
theorem koszul_hilbert_sym_exterior_inversion (n k : ℕ) :
    cauchyProd (symHilbCoeff n) (extAltHilbCoeff n) k = deltaZero k := by
  induction n generalizing k with
  | zero =>
      unfold cauchyProd symHilbCoeff extAltHilbCoeff deltaZero
      cases k with
      | zero => simp
      | succ m =>
          rw [Finset.sum_eq_single 0]
          · simp
          · intro j _ hj0; simp [hj0]
          · intro h0; exfalso; exact h0 (Finset.mem_range.mpr (Nat.succ_pos (m + 1)))
  | succ n ih =>
      have hSym : symHilbCoeff (n + 1) = cauchyProd (symHilbCoeff n) (fun _ => 1) := by
        funext j; exact symHilbCoeff_succ n j
      have hExt : extAltHilbCoeff (n + 1) =
          cauchyProd (extAltHilbCoeff n) (fun j => if j = 0 then 1 else if j = 1 then -1 else 0) := by
        funext j; exact extAltHilbCoeff_succ n j
      rw [hSym, hExt, cauchyProd_assoc]
      have hComm :
          cauchyProd (fun _ => (1 : ℤ)) (extAltHilbCoeff n) =
          cauchyProd (extAltHilbCoeff n) (fun _ => (1 : ℤ)) :=
        funext (cauchyProd_comm _ _)
      have hSwap :
          cauchyProd (fun _ => (1 : ℤ))
            (cauchyProd (extAltHilbCoeff n)
              (fun j => if j = 0 then 1 else if j = 1 then -1 else 0)) =
          cauchyProd (extAltHilbCoeff n) deltaZero := by
        funext j
        rw [← cauchyProd_assoc, hComm, cauchyProd_assoc]
        congr 1
        funext r
        exact cauchyProd_one_inv r
      rw [hSwap]
      have hR : cauchyProd (extAltHilbCoeff n) deltaZero = extAltHilbCoeff n := by
        funext j; exact cauchyProd_deltaZero_right _ j
      rw [hR]
      exact ih k

/-- Alternating Hilbert series `H_{NK1}(-t) = 1 - 2t + 2t^2` of the 2-generator quadratic
non-Koszul presentation `NK1 = Q<x,y> / (x^2 + y^2, xy)`. -/
def nk1AltHilb (k : ℕ) : ℤ :=
  match k with
  | 0 => 1
  | 1 => -2
  | 2 => 2
  | _ => 0

/-- Exact reciprocal series `1 / (1 - 2t + 2t^2)` truncated cleanly as a recursive sequence
`c 0 = 1`, `c 1 = 2`, `c (m + 2) = 2 * c (m + 1) - 2 * c m`. -/
def nk1Recip : ℕ → ℤ
  | 0 => 1
  | 1 => 2
  | m + 2 => 2 * nk1Recip (m + 1) - 2 * nk1Recip m

private theorem cauchyProd_unique_right_inv {a b c : ℕ → ℤ}
    (ha0 : a 0 = 1)
    (hb : ∀ k, cauchyProd a b k = deltaZero k)
    (hc : ∀ k, cauchyProd a c k = deltaZero k) :
    ∀ k, b k = c k := by
  intro k
  induction k using Nat.strong_induction_on with
  | ind k ih =>
      have hEq : cauchyProd a b k = cauchyProd a c k := by rw [hb k, hc k]
      unfold cauchyProd at hEq
      rw [Finset.sum_range_succ'] at hEq
      rw [Finset.sum_range_succ'] at hEq
      have hTail :
          ∑ j ∈ Finset.range k, a (j + 1) * b (k - (j + 1)) =
          ∑ j ∈ Finset.range k, a (j + 1) * c (k - (j + 1)) := by
        apply Finset.sum_congr rfl
        intro j hj
        have hlt : k - (j + 1) < k := by
          have := Finset.mem_range.mp hj
          omega
        rw [ih (k - (j + 1)) hlt]
      simp only [Nat.sub_zero, ha0, one_mul] at hEq
      linarith

/-- Non-Koszul Negative-Coefficient Obstruction Theorem:
1. If an alternating Hilbert series `a` (`a 0 = 1`) has a formal Cauchy inverse `c` with
   some strictly negative coefficient `c k₀ < 0`, then NO graded dual algebra with
   nonnegative dimensions `b : ℕ → ℕ` can satisfy `H_A(-t) * H_{A!}(t) = 1`;
2. For the explicit 2-variable quadratic presentation `NK1 = Q<x,y>/(x^2 + y^2, xy)` with
   `H_{NK1}(t) = 1 + 2t + 2t^2`, its exact inverse `nk1Recip` satisfies
   `c_0 = 1, c_1 = 2, c_2 = 2, c_3 = 0, c_4 = -4 < 0`, certifying Koszul obstruction at the
   sharp minimal degree `d = 4`. -/
theorem koszul_non_koszul_negative_coeff_obstruction :
    (∀ (a c : ℕ → ℤ), a 0 = 1 → (∀ k, cauchyProd a c k = deltaZero k) → (∃ k₀, c k₀ < 0) →
      ¬ ∃ b : ℕ → ℕ, ∀ k, cauchyProd a (fun j => (b j : ℤ)) k = deltaZero k) ∧
    (∀ k, cauchyProd nk1AltHilb nk1Recip k = deltaZero k) ∧
    nk1Recip 4 = -4 ∧
    (¬ ∃ b : ℕ → ℕ, ∀ k, cauchyProd nk1AltHilb (fun j => (b j : ℤ)) k = deltaZero k) := by
  have hGeneral :
      ∀ (a c : ℕ → ℤ), a 0 = 1 → (∀ k, cauchyProd a c k = deltaZero k) → (∃ k₀, c k₀ < 0) →
        ¬ ∃ b : ℕ → ℕ, ∀ k, cauchyProd a (fun j => (b j : ℤ)) k = deltaZero k := by
    intro a c ha0 hc ⟨k₀, hk₀⟩ ⟨b, hb⟩
    have hEq := cauchyProd_unique_right_inv ha0 hc hb k₀
    have hNonneg : (0 : ℤ) ≤ (b k₀ : ℤ) := Int.natCast_nonneg (b k₀)
    omega
  have hNK1Inv : ∀ k, cauchyProd nk1AltHilb nk1Recip k = deltaZero k := by
    intro k
    match k with
    | 0 => simp [cauchyProd, nk1AltHilb, nk1Recip, deltaZero]
    | 1 => simp [cauchyProd, Finset.sum_range_succ, nk1AltHilb, nk1Recip, deltaZero]
    | m + 2 =>
        unfold cauchyProd deltaZero
        simp only [Nat.succ_ne_zero, ↓reduceIte]
        rw [Finset.sum_range_succ', Finset.sum_range_succ', Finset.sum_range_succ']
        have hZero :
            ∑ j ∈ Finset.range m, nk1AltHilb (j + 3) * nk1Recip (m + 2 - (j + 3)) = 0 := by
          apply Finset.sum_eq_zero
          intro j _
          simp [nk1AltHilb]
        rw [hZero, zero_add]
        have h1 : m + 2 - 2 = m := by omega
        have h2 : m + 2 - 1 = m + 1 := by omega
        simp only [h1, h2, Nat.sub_zero, nk1AltHilb, nk1Recip]
        ring
  have hC4 : nk1Recip 4 = -4 := by decide
  refine ⟨hGeneral, hNK1Inv, hC4, ?_⟩
  exact hGeneral nk1AltHilb nk1Recip rfl hNK1Inv ⟨4, by omega⟩

end KoszulConstraintDuality

/-! ## 7. Non-Symmorphic 2D Wallpaper Glide Non-Splitting (`pg` and `p4g`) -/

section WallpaperCohomologyObstructions

/-- The 2D non-symmorphic `pg` glide reflection `(x, y) ↦ (-x, y + 1/2)` on `ℚ × ℚ`. -/
def pgGlide (p : ℚ × ℚ) : ℚ × ℚ :=
  (-p.1, p.2 + 1 / 2)

/-- Non-Symmorphic Wallpaper `pg` Glide Non-Splitting Witness:
1. Squaring the glide yields a pure nonzero primitive lattice translation
   `pgGlide (pgGlide (x, y)) = (x, y + 1)`;
2. The resulting 2-cocycle `(0, 1)` does not lie in the coboundary lattice
   `(I + diag(-1, 1)) ℤ^2 = {(0, 2b_2) | b_2 ∈ ℤ}` (certifying `[α] ≠ 0 ∈ H^2(Z_2, Z^2)`);
3. Geometrically, `pgGlide` admits no fixed point `u ∈ ℚ × ℚ` and no origin shift `u ∈ ℚ × ℚ`
   reducing its translation part into `ℤ × ℤ`. -/
theorem wallpaper_pg_glide_nonsplitting :
    (∀ p : ℚ × ℚ, pgGlide (pgGlide p) = (p.1, p.2 + 1)) ∧
    (¬ ∃ b : ℤ × ℤ, (0, 2 * b.2) = (0, (1 : ℤ))) ∧
    (¬ ∃ u : ℚ × ℚ, pgGlide u = u) ∧
    (¬ ∃ (u : ℚ × ℚ) (m n : ℤ), pgGlide u - u = ((m : ℚ), (n : ℚ))) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro ⟨x, y⟩
    simp [pgGlide]
    ring
  · rintro ⟨⟨_, b₂⟩, h⟩
    have h2 : 2 * b₂ = 1 := congrArg Prod.snd h
    omega
  · rintro ⟨⟨u₁, u₂⟩, h⟩
    have h2 : u₂ + 1 / 2 = u₂ := congrArg Prod.snd h
    linarith
  · rintro ⟨⟨u₁, u₂⟩, m, n, h⟩
    have h2 : (u₂ + 1 / 2) - u₂ = (n : ℚ) := congrArg Prod.snd h
    have hHalf : (1 / 2 : ℚ) = (n : ℚ) := by linarith
    have hInt : (1 : ℚ) = (2 * n : ℤ) := by push_cast; linarith
    have hZ : (1 : ℤ) = 2 * n := by exact_mod_cast hInt
    omega

/-- The 4-fold square rotation `R_90(x, y) = (-y, x)` of `D_4` on `ℚ × ℚ`. -/
def rot90 (p : ℚ × ℚ) : ℚ × ℚ :=
  (-p.2, p.1)

/-- The 2D non-symmorphic `p4g` glide generator `(x, y) ↦ (-x + 1/2, y + 1/2)` on `ℚ × ℚ`. -/
def p4gGlide (p : ℚ × ℚ) : ℚ × ℚ :=
  (-p.1 + 1 / 2, p.2 + 1 / 2)

/-- Non-Symmorphic Wallpaper `p4g` Extension Obstruction:
1. `rot90` has order 4 (`rot90^[4] = id`);
2. `p4gGlide` squares to `(x, y + 1)` and `(rot90 ∘ p4gGlide)` squares to the pure integer
   lattice translation `(x - 1, y + 1)`, certifying closure as a `D_4`-extension by `ℤ^2`;
3. No origin shift `u ∈ ℚ × ℚ` reduces `p4gGlide` to an integer lattice shift, proving
   `p4g` is strictly non-symmorphic (`[α] ≠ 0 ∈ H^2(D_4, ℤ^2) = ℤ/2ℤ`). -/
theorem wallpaper_p4g_nonsplitting_obstruction :
    (∀ p : ℚ × ℚ, rot90 (rot90 (rot90 (rot90 p))) = p) ∧
    (∀ p : ℚ × ℚ, p4gGlide (p4gGlide p) = (p.1, p.2 + 1)) ∧
    (∀ p : ℚ × ℚ, rot90 (p4gGlide (rot90 (p4gGlide p))) = (p.1 - 1, p.2 + 1)) ∧
    (¬ ∃ (u : ℚ × ℚ) (m n : ℤ), p4gGlide u - u = ((m : ℚ), (n : ℚ))) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro ⟨x, y⟩; simp [rot90]
  · intro ⟨x, y⟩; simp [p4gGlide]; ring
  · intro ⟨x, y⟩; simp [rot90, p4gGlide]; constructor <;> ring
  · rintro ⟨⟨u₁, u₂⟩, m, n, h⟩
    have h2 : (u₂ + 1 / 2) - u₂ = (n : ℚ) := congrArg Prod.snd h
    have hInt : (1 : ℚ) = (2 * n : ℤ) := by push_cast; linarith
    have hZ : (1 : ℤ) = 2 * n := by exact_mod_cast hInt
    omega

end WallpaperCohomologyObstructions

/-! ## 8. Coburn-Toeplitz Fredholm Index Additivity & Compact Perturbation Stability -/

section CoburnFredholmStability

/-- Iterated right unilateral shift `S^a` on `Seq = ℕ → ℚ`:
`(S^a f)(n) = 0` for `n < a` and `f (n - a)` for `n ≥ a`. -/
def shiftPow (a : ℕ) : Seq →ₗ[ℚ] Seq where
  toFun f := fun n => if n < a then 0 else f (n - a)
  map_add' f g := by
    funext n
    by_cases h : n < a <;> simp [h]
  map_smul' c f := by
    funext n
    by_cases h : n < a <;> simp [h]

/-- Iterated left shift adjoint `(S*)^a` on `Seq`: `((S*)^a f)(n) = f (n + a)`. -/
def shiftAdjPow (a : ℕ) : Seq →ₗ[ℚ] Seq where
  toFun f := fun n => f (n + a)
  map_add' _ _ := rfl
  map_smul' _ _ := rfl

/-- Finite-rank boundary prefix projection `P_{<a}` onto coordinates `{0, ..., a - 1}`. -/
def projPrefix (a : ℕ) : Seq →ₗ[ℚ] Seq where
  toFun f := fun n => if n < a then f n else 0
  map_add' f g := by
    funext n
    by_cases h : n < a <;> simp [h]
  map_smul' c f := by
    funext n
    by_cases h : n < a <;> simp [h]

/-- Exact algebraic Fredholm index `ind(S^a) = dim ker(S^a) - dim coker(S^a) = 0 - a = -a`. -/
def shiftFredholmIndex (a : ℕ) : ℤ :=
  -(a : ℤ)

/-- Exact Fredholm Index Additivity and Cokernel-Defect Rank on `Seq = ℕ → ℚ`:
1. `S^a ∘ S^b = S^{a + b}`;
2. `(S*)^a ∘ S^a = id` and `S^a ∘ (S*)^a = id - P_{<a}`;
3. `S^a` is injective (`ker S^a = ⊥`);
4. The boundary defect subspace `range P_{<a}` is linearly isomorphic to `Fin a → ℚ`
   (certifying exact cokernel dimension `a`);
5. Exact Fredholm index additivity `ind(S^{a + b}) = ind(S^a) + ind(S^b) = -(a + b)`. -/
theorem shift_power_fredholm_index_additive (a b : ℕ) :
    (shiftPow a).comp (shiftPow b) = shiftPow (a + b) ∧
    (shiftAdjPow a).comp (shiftPow a) = LinearMap.id ∧
    (shiftPow a).comp (shiftAdjPow a) = LinearMap.id - projPrefix a ∧
    Function.Injective (shiftPow a) ∧
    Nonempty (LinearMap.range (projPrefix a) ≃ₗ[ℚ] (Fin a → ℚ)) ∧
    shiftFredholmIndex (a + b) = shiftFredholmIndex a + shiftFredholmIndex b := by
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
  · ext f n
    simp only [LinearMap.comp_apply, shiftPow, LinearMap.coe_mk, AddHom.coe_mk]
    by_cases h1 : n < a
    · have h2 : n < a + b := by omega
      simp [h1, h2]
    · by_cases h2 : n - a < b
      · have h3 : n < a + b := by omega
        simp [h1, h2, h3]
      · have h3 : ¬ n < a + b := by omega
        have hSub : n - a - b = n - (a + b) := by omega
        simp [h1, h2, h3, hSub]
  · ext f n
    simp only [LinearMap.comp_apply, shiftAdjPow, shiftPow, LinearMap.coe_mk, AddHom.coe_mk,
      LinearMap.id_apply]
    have h : ¬ n + a < a := by omega
    simp [h]
  · ext f n
    simp only [LinearMap.comp_apply, shiftPow, shiftAdjPow, projPrefix, LinearMap.sub_apply,
      LinearMap.id_apply, LinearMap.coe_mk, AddHom.coe_mk, Pi.sub_apply]
    by_cases h : n < a
    · simp [h]
    · have hAdd : n - a + a = n := by omega
      simp [h, hAdd]
  · intro f g hEq
    have hAdj := congrArg (shiftAdjPow a) hEq
    funext n
    have h1 := congrFun hAdj n
    simp only [shiftAdjPow, shiftPow, LinearMap.coe_mk, AddHom.coe_mk] at h1
    have hNot : ¬ n + a < a := by omega
    simpa [hNot] using h1
  · refine ⟨{
      toFun := fun x i => x.1 i.1
      map_add' := fun x y => rfl
      map_smul' := fun c x => rfl
      invFun := fun v =>
        ⟨fun n => if h : n < a then v ⟨n, h⟩ else 0,
         ⟨fun n => if h : n < a then v ⟨n, h⟩ else 0, by
            funext n
            by_cases h : n < a <;> simp [projPrefix, h]⟩⟩
      left_inv := by
        rintro ⟨_, ⟨f, rfl⟩⟩
        apply Subtype.ext
        funext n
        by_cases h : n < a <;> simp [projPrefix, h]
      right_inv := by
        intro v
        funext ⟨i, hi⟩
        simp [hi]
    }⟩
  · unfold shiftFredholmIndex
    omega

/-- Explicit rank-1 boundary perturbation `K₁(f)(n) = -f(0)` at `n = 1` (zero elsewhere)
on `Seq = ℕ → ℚ`, whose sum `S + K₁` annihilates `e₀` while expanding the cokernel from
dimension `1` to dimension `2`. -/
def boundaryPertK1 : Seq →ₗ[ℚ] Seq where
  toFun f := fun n => if n = 1 then -(f 0) else 0
  map_add' f g := by
    funext n
    by_cases h : n = 1 <;> simp [h]
    ring
  map_smul' c f := by
    funext n
    by_cases h : n = 1 <;> simp [h]

/-- Coburn-Toeplitz Fredholm Index Stability Under Compact/Finite-Rank Perturbations:
1. Over any finite-dimensional `ℚ`-vector spaces `V, W`, the Fredholm index
   `dim ker T - dim (W ⧸ range T)` equals `dim V - dim W` identically and is strictly
   invariant under every linear perturbation `T ↦ T + K`;
2. On the infinite-dimensional sequence space `Seq = ℕ → ℚ`, adding the rank-1 boundary
   perturbation `K₁` to `shiftS` creates a 1-dimensional kernel (`ker (S + K₁) ≃ₗ ℚ`) while
   simultaneously enlarging the cokernel complement `range (projPrefix 2)` to dimension `2`
   (matching `range (S + K₁) = {g | g 0 = 0 ∧ g 1 = 0}`), preserving the exact Fredholm
   index `1 - 2 = -1 = ind(S)`. -/
theorem coburn_finite_rank_index_stability :
    (∀ {V W : Type} [AddCommGroup V] [Module ℚ V] [FiniteDimensional ℚ V]
      [AddCommGroup W] [Module ℚ W] [FiniteDimensional ℚ W]
      (T K : V →ₗ[ℚ] W),
      (Module.finrank ℚ (LinearMap.ker (T + K)) : ℤ) -
        (Module.finrank ℚ (W ⧸ LinearMap.range (T + K)) : ℤ) =
      (Module.finrank ℚ (LinearMap.ker T) : ℤ) -
        (Module.finrank ℚ (W ⧸ LinearMap.range T) : ℤ)) ∧
    Nonempty (LinearMap.ker (shiftS + boundaryPertK1) ≃ₗ[ℚ] ℚ) ∧
    (∀ g : Seq, g ∈ LinearMap.range (shiftS + boundaryPertK1) ↔ g 0 = 0 ∧ g 1 = 0) ∧
    ((1 : ℤ) - 2 = shiftFredholmIndex 1) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro V W _ _ _ _ _ _ T K
    have hT1 := LinearMap.finrank_range_add_finrank_ker T
    have hT2 := Submodule.finrank_quotient_add_finrank (LinearMap.range T)
    have hTK1 := LinearMap.finrank_range_add_finrank_ker (T + K)
    have hTK2 := Submodule.finrank_quotient_add_finrank (LinearMap.range (T + K))
    omega
  · refine ⟨{
      toFun := fun x => x.1 0
      map_add' := fun _ _ => rfl
      map_smul' := fun _ _ => rfl
      invFun := fun c =>
        ⟨fun n => if n = 0 then c else 0, by
          rw [LinearMap.mem_ker]
          funext n
          cases n with
          | zero => simp [shiftS, boundaryPertK1]
          | succ m =>
              cases m with
              | zero => simp [shiftS, boundaryPertK1]
              | succ k => simp [shiftS, boundaryPertK1]⟩
      left_inv := by
        rintro ⟨f, hf⟩
        apply Subtype.ext
        funext n
        rw [LinearMap.mem_ker] at hf
        cases n with
        | zero => simp
        | succ m =>
            have hm := congrFun hf (m + 2)
            simp [shiftS, boundaryPertK1] at hm
            simp [hm]
      right_inv := fun c => by simp
    }⟩
  · intro g
    constructor
    · rintro ⟨f, rfl⟩
      simp [shiftS, boundaryPertK1]
    · rintro ⟨hg0, hg1⟩
      refine ⟨fun n => match n with | 0 => 0 | k + 1 => g (k + 2), ?_⟩
      funext n
      cases n with
      | zero => simp [shiftS, boundaryPertK1, hg0]
      | succ m =>
          cases m with
          | zero => simp [shiftS, boundaryPertK1, hg1]
          | succ k => simp [shiftS, boundaryPertK1]
  · unfold shiftFredholmIndex
    norm_num

end CoburnFredholmStability

/-! ## 9. Normal-Subgroup Chain Equivariant Invariance & Purpose Non-Interchangeability -/

section NormalChainAndPurposeWitness

/-- Normal-Subgroup Chain Equivariant Invariance: for any group `G` and nested normal
subgroup chain `N₂ ≤ N₁ ≤ G` (modelling hierarchical cascades such as
`{e} ◁ V₄ ◁ A₄ ◁ S₄`),
1. Inner automorphisms preserve membership in both `N₁` and `N₂`;
2. The image of `N₁` in `G ⧸ N₂` remains a normal subgroup;
3. The quotient projection `G →* G ⧸ N₁` factors canonically and surjectively through
   `G ⧸ N₂`, preserving normal-series structure under equivariant coarse-graining. -/
theorem normal_subgroup_chain_equivariant_invariance {G : Type*} [Group G]
    (N₁ N₂ : Subgroup G) [N₁.Normal] [N₂.Normal] (hSub : N₂ ≤ N₁) :
    (∀ g x : G, (g * x * g⁻¹ ∈ N₁ ↔ x ∈ N₁) ∧ (g * x * g⁻¹ ∈ N₂ ↔ x ∈ N₂)) ∧
    (N₁.map (QuotientGroup.mk' N₂)).Normal ∧
    ∃ ψ : (G ⧸ N₂) →* (G ⧸ N₁),
      Function.Surjective ψ ∧
      ∀ x : G, ψ (QuotientGroup.mk' N₂ x) = QuotientGroup.mk' N₁ x := by
  refine ⟨?_, ?_, ?_⟩
  · intro g x
    constructor
    · exact ⟨fun h => by
        have h' := ‹N₁.Normal›.conj_mem (g * x * g⁻¹) h g⁻¹
        simpa [mul_assoc] using h',
        fun h => ‹N₁.Normal›.conj_mem x h g⟩
    · exact ⟨fun h => by
        have h' := ‹N₂.Normal›.conj_mem (g * x * g⁻¹) h g⁻¹
        simpa [mul_assoc] using h',
        fun h => ‹N₂.Normal›.conj_mem x h g⟩
  · exact Subgroup.Normal.map ‹N₁.Normal› (QuotientGroup.mk' N₂) (QuotientGroup.mk'_surjective N₂)
  · refine ⟨QuotientGroup.map N₂ N₁ (MonoidHom.id G) hSub, ?_, ?_⟩
    · intro q
      rcases QuotientGroup.mk'_surjective N₁ q with ⟨x, rfl⟩
      exact ⟨QuotientGroup.mk' N₂ x, rfl⟩
    · intro x
      rfl

/-- Transition relation `T_conn` connecting `0 -> 1` while leaving `2` isolated on `Fin 3`. -/
private def purposeRelConn (x y : Fin 3) : Prop :=
  x = 0 ∧ y = 1

/-- Readout separating state `0` (`true`) from `{1, 2}` (`false`). -/
private def purposeObs0 : Fin 3 → Bool
  | 0 => true
  | 1 => false
  | 2 => false

/-- Row-stochastic Markov kernel supported on `T_conn` (plus self-loops): `0 -> 1`, `1 -> 1`,
`2 -> 2`. -/
private def purposeKernelConn : Unit → Fin 3 → Fin 3 → ℚ
  | (), 0, 1 => 1
  | (), 1, 1 => 1
  | (), 2, 2 => 1
  | (), _, _ => 0

/-- Trivial (identity-only) transition relation `T_disc` where `0` and `1` lie in distinct
conserved components. -/
private def purposeRelDisc (x y : Fin 3) : Prop :=
  x = y

/-- Row-stochastic kernel where `0 -> 2` and `1 -> 2` deterministically (predictively
merging `0` and `1` under `renormObs`). -/
private def purposeKernelMerge : Unit → Fin 3 → Fin 3 → ℚ
  | (), 0, 2 => 1
  | (), 1, 2 => 1
  | (), 2, 2 => 1
  | (), _, _ => 0

/-- Safety region `{0, 1}` on `Fin 3`. -/
private def purposeSafeSet : Set (Fin 3) :=
  {x | x = 0 ∨ x = 1}

/-- Adversarial transition map where `0` remains inside `purposeSafeSet` (`0 -> {0}`) while
`1` is forced out into unsafe state `2` (`1 -> {2}`). -/
private def purposeAdvMap : Fin 3 → Unit → Set (Fin 3)
  | 0, () => {0}
  | 1, () => {2}
  | 2, () => {2}

/-- Purpose-Type Non-Interchangeability Witness on `Fin 3`:
1. On `(purposeRelConn, purposeKernelConn, purposeObs0)`, states `0` and `1` are
   *conserved-equivalent* (`EqvGen T 0 1`) yet *predictively separated*
   (`¬ CoarsestPredEq K obs univ 0 1`);
2. On `(purposeRelDisc, purposeKernelMerge, renormObs, purposeSafeSet, purposeAdvMap)`,
   states `0` and `1` are *predictively equivalent* (`CoarsestPredEq K' obs' univ 0 1`), yet
   *conserved-separated* (`¬ EqvGen T' 0 1`) and *viability-separated*
   (`0 ∈ W*` while `1 ∉ W*`), proving that conserved, predictive, and viable invariant types
   are pairwise non-interchangeable. -/
theorem purpose_types_non_interchangeable_witness :
    Relation.EqvGen purposeRelConn (0 : Fin 3) (1 : Fin 3) ∧
    ¬ CoarsestPredEq purposeKernelConn purposeObs0 Set.univ (0 : Fin 3) (1 : Fin 3) ∧
    CoarsestPredEq purposeKernelMerge renormObs Set.univ (0 : Fin 3) (1 : Fin 3) ∧
    ¬ Relation.EqvGen purposeRelDisc (0 : Fin 3) (1 : Fin 3) ∧
    (0 : Fin 3) ∈ viabilityKernel purposeSafeSet Set.univ purposeAdvMap ∧
    (1 : Fin 3) ∉ viabilityKernel purposeSafeSet Set.univ purposeAdvMap := by
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
  · exact Relation.EqvGen.rel 0 1 ⟨rfl, rfl⟩
  · rintro ⟨R, ⟨_, hObs, _⟩, hR01⟩
    have hEq := hObs 0 1 hR01
    simp [purposeObs0] at hEq
  · refine ⟨fun x y => renormObs x = renormObs y, ⟨?_, fun _ _ h => h, ?_⟩, rfl⟩
    · exact ⟨fun _ => rfl, fun h => h.symm, fun h1 h2 => h1.trans h2⟩
    · intro a _ C _ _ x y hObsXY
      cases a
      fin_cases x <;> fin_cases y
      · rfl
      · simp [Finset.sum_filter, Fin.sum_univ_three, purposeKernelMerge]
      · simp [renormObs] at hObsXY
      · simp [Finset.sum_filter, Fin.sum_univ_three, purposeKernelMerge]
      · rfl
      · simp [renormObs] at hObsXY
      · simp [renormObs] at hObsXY
      · simp [renormObs] at hObsXY
      · rfl
  · intro h
    have hEq : ∀ a b : Fin 3, Relation.EqvGen purposeRelDisc a b → a = b := by
      intro a b hab
      induction hab with
      | rel x y hxy => exact hxy
      | refl x => rfl
      | symm x y _ ih => exact ih.symm
      | trans x y z _ _ ih1 ih2 => exact ih1.trans ih2
    have h01 := hEq 0 1 h
    simp at h01
  · have hSub : ({(0 : Fin 3)} : Set (Fin 3)) ⊆
        viabilityKernel purposeSafeSet Set.univ purposeAdvMap := by
      apply (viability_kernel_is_greatest_invariant purposeSafeSet Set.univ purposeAdvMap).2.2
      intro x hx
      rw [Set.mem_singleton_iff] at hx
      subst hx
      refine ⟨Or.inl rfl, (), Set.mem_univ (), ⟨0, rfl⟩, ?_⟩
      intro y hy
      exact hy
    exact hSub rfl
  · intro hMem
    have hFix := (viability_kernel_is_greatest_invariant purposeSafeSet Set.univ purposeAdvMap).1
    have hInOp : (1 : Fin 3) ∈
        viabOp purposeSafeSet Set.univ purposeAdvMap
          (viabilityKernel purposeSafeSet Set.univ purposeAdvMap) := by
      rwa [hFix]
    rcases hInOp with ⟨_, u, _, _, hSub⟩
    cases u
    have h2InW : (2 : Fin 3) ∈ viabilityKernel purposeSafeSet Set.univ purposeAdvMap :=
      hSub (by simp [purposeAdvMap])
    have h2InSafe : (2 : Fin 3) ∈ purposeSafeSet :=
      (viability_kernel_is_greatest_invariant purposeSafeSet Set.univ purposeAdvMap).2.1 h2InW
    simp [purposeSafeSet] at h2InSafe

end NormalChainAndPurposeWitness

/-! ## Phase V Lazy Simple-Group Absolute Spectral Gap Repair (R55) -/

section PhaseVLazySimpleGapRepair

/-- **Phase V Theorem (Non-Lazy `C_2` Oscillatory Counterexample, R55):**
    On the simple group `C_2`, a non-lazy random walk placing move probability `r_1 = 1 - ε`
    on the nontrivial element has nontrivial eigenvalue `λ = 1 - 2*r_1 = -1 + 2*ε`.
    Although `1 - λ = 2 - 2*ε > 1` is bounded away from `0`, the absolute eigenvalue
    `|λ| = 1 - 2*ε` approaches `1` as `ε → 0`, causing `O(1/ε)` oscillatory mixing delay. -/
theorem c2_nonlazy_alternating_walk_slow_oscillation (ε : ℚ) (_h0 : 0 < ε) (hHalf : ε < 1 / 2) :
    let r1 : ℚ := 1 - ε
    let lam : ℚ := 1 - 2 * r1
    1 < 1 - lam ∧ |lam| = 1 - 2 * ε ∧ 0 < |lam| := by
  dsimp only
  have hNeg : 1 - 2 * (1 - ε) = -(1 - 2 * ε) := by ring
  have hPos : 0 < 1 - 2 * ε := by linarith
  refine ⟨by linarith, ?_, ?_⟩
  · rw [hNeg, abs_neg, abs_of_pos hPos]
  · rw [hNeg, abs_neg, abs_of_pos hPos]; exact hPos

/-- **Phase V Theorem (Lazy Walk Nonnegative Spectrum and Absolute Spectral Gap, R55):**
    For a lazy class-function walk (`r_0 ≥ 1/2`, total move mass `1 - r_0 ≤ 1/2`) placing
    weight `r_1 > 0` on a generating conjugacy class whose normalized real character satisfies
    `c_1 ≤ 1 - γ` (`γ > 0`) and remaining move weight `r_rem = 1 - r_0 - r_1 ≥ 0` with
    character average `c_rem ∈ [-1, 1]`, every nontrivial real eigenvalue
    `λ = r_0 + r_1 * c_1 + r_rem * c_rem` satisfies `0 ≤ λ ≤ 1 - r_1 * γ`, hence
    `|λ| ≤ 1 - r_1 * γ` (ruling out oscillatory `-1` modes). -/
theorem lazy_walk_nonnegative_spectrum_and_abs_gap
    (r0 r1 rrem c1 crem γ : ℚ)
    (hLazy : (1 : ℚ) / 2 ≤ r0)
    (hSum : r0 + r1 + rrem = 1)
    (hr1 : 0 ≤ r1) (hrrem : 0 ≤ rrem)
    (hc1Lo : -1 ≤ c1) (hc1Hi : c1 ≤ 1 - γ)
    (hcremLo : -1 ≤ crem) (hcremHi : crem ≤ 1) :
    let lam : ℚ := r0 + r1 * c1 + rrem * crem
    0 ≤ lam ∧ lam ≤ 1 - r1 * γ ∧ |lam| ≤ 1 - r1 * γ := by
  dsimp only
  have hLo1 : -r1 ≤ r1 * c1 := by nlinarith
  have hLo2 : -rrem ≤ rrem * crem := by nlinarith
  have hNonneg : 0 ≤ r0 + r1 * c1 + rrem * crem := by linarith
  have hHi1 : r1 * c1 ≤ r1 * (1 - γ) := by nlinarith
  have hHi2 : rrem * crem ≤ rrem := by nlinarith
  have hUpper : r0 + r1 * c1 + rrem * crem ≤ 1 - r1 * γ := by linarith
  refine ⟨hNonneg, hUpper, ?_⟩
  rw [abs_of_nonneg hNonneg]
  exact hUpper

end PhaseVLazySimpleGapRepair

/-! ## Phase VI Closure: Exact `S_3` Conjugation Trajectory & Order-Only Shell-Walk Spectrum -/

section PhaseVIConjugationAndShellSpectrum

/-- Explicit elements of `S₃ = Equiv.Perm (Fin 3)`. -/
def s3Swap01 : Equiv.Perm (Fin 3) := Equiv.swap 0 1
private def s3Swap02 : Equiv.Perm (Fin 3) := Equiv.swap 0 2
private def s3Swap12 : Equiv.Perm (Fin 3) := Equiv.swap 1 2
private def s3Cyc012 : Equiv.Perm (Fin 3) := Equiv.swap 0 1 * Equiv.swap 1 2
private def s3Cyc021 : Equiv.Perm (Fin 3) := Equiv.swap 1 2 * Equiv.swap 0 1

private lemma s3_cases (x : Equiv.Perm (Fin 3)) :
    x = 1 ∨ x = s3Swap01 ∨ x = s3Swap02 ∨ x = s3Swap12 ∨ x = s3Cyc012 ∨ x = s3Cyc021 := by
  have h01 : x 0 ≠ x 1 := fun h => by have := x.injective h; simp at this
  have h02 : x 0 ≠ x 2 := fun h => by have := x.injective h; simp at this
  have h12 : x 1 ≠ x 2 := fun h => by have := x.injective h; simp at this
  generalize hx0 : x 0 = a at h01 h02
  generalize hx1 : x 1 = b at h01 h12
  generalize hx2 : x 2 = c at h02 h12
  fin_cases a <;> fin_cases b <;> fin_cases c <;>
    (try exact absurd rfl h01) <;>
    (try exact absurd rfl h02) <;>
    (try exact absurd rfl h12)
  · left; exact Equiv.ext fun | 0 => hx0.trans (by decide) | 1 => hx1.trans (by decide) | 2 => hx2.trans (by decide)
  · right; right; right; left; exact Equiv.ext fun | 0 => hx0.trans (by decide) | 1 => hx1.trans (by decide) | 2 => hx2.trans (by decide)
  · right; left; exact Equiv.ext fun | 0 => hx0.trans (by decide) | 1 => hx1.trans (by decide) | 2 => hx2.trans (by decide)
  · right; right; right; right; left; exact Equiv.ext fun | 0 => hx0.trans (by decide) | 1 => hx1.trans (by decide) | 2 => hx2.trans (by decide)
  · right; right; right; right; right; exact Equiv.ext fun | 0 => hx0.trans (by decide) | 1 => hx1.trans (by decide) | 2 => hx2.trans (by decide)
  · right; right; left; exact Equiv.ext fun | 0 => hx0.trans (by decide) | 1 => hx1.trans (by decide) | 2 => hx2.trans (by decide)

private lemma s3_univ_eq :
    (Finset.univ : Finset (Equiv.Perm (Fin 3))) =
      {1, s3Swap01, s3Swap02, s3Swap12, s3Cyc012, s3Cyc021} := by
  ext x
  simp only [Finset.mem_univ, Finset.mem_insert, Finset.mem_singleton, true_iff]
  exact s3_cases x

private lemma s3_sum_eq (f : Equiv.Perm (Fin 3) → ℚ) :
    ∑ x : Equiv.Perm (Fin 3), f x =
      f 1 + f s3Swap01 + f s3Swap02 + f s3Swap12 + f s3Cyc012 + f s3Cyc021 := by
  rw [s3_univ_eq]
  have h1 : (1 : Equiv.Perm (Fin 3)) ∉ ({s3Swap01, s3Swap02, s3Swap12, s3Cyc012, s3Cyc021} :
      Finset (Equiv.Perm (Fin 3))) := by decide
  have h2 : s3Swap01 ∉ ({s3Swap02, s3Swap12, s3Cyc012, s3Cyc021} :
      Finset (Equiv.Perm (Fin 3))) := by decide
  have h3 : s3Swap02 ∉ ({s3Swap12, s3Cyc012, s3Cyc021} :
      Finset (Equiv.Perm (Fin 3))) := by decide
  have h4 : s3Swap12 ∉ ({s3Cyc012, s3Cyc021} :
      Finset (Equiv.Perm (Fin 3))) := by decide
  have h5 : s3Cyc012 ∉ ({s3Cyc021} :
      Finset (Equiv.Perm (Fin 3))) := by decide
  rw [Finset.sum_insert h1, Finset.sum_insert h2, Finset.sum_insert h3,
    Finset.sum_insert h4, Finset.sum_insert h5, Finset.sum_singleton]
  ring

/-- Uniform `S₃`-conjugation Markov kernel:
    `C(x, y) = |{g ∈ S₃ : g * x * g⁻¹ = y}| / 6`. -/
def s3ConjKernel (x y : Equiv.Perm (Fin 3)) : ℚ :=
  ((Finset.univ.filter (fun g : Equiv.Perm (Fin 3) => g * x * g⁻¹ = y)).card : ℚ) / 6

/-- `S₃` gauge-conjugation plus uniform erasure Markov transition kernel at conjugation rate `c`
    and erasure rate `ε`:
    `T(x, y) = (1 - ε) * ((1 - c) * δ_{x, y} + c * C(x, y)) + ε / 6`. -/
def s3GaugeKernel (c ε : ℚ) (x y : Equiv.Perm (Fin 3)) : ℚ :=
  (1 - ε) * ((if x = y then 1 - c else 0) + c * s3ConjKernel x y) + ε / 6

/-- `t`-step state distribution of the `S₃` gauge-conjugation + erasure chain initialized
    uniformly on `C₂ = {1, (0 1)}`. -/
def s3C2Dist (c ε : ℚ) : ℕ → Equiv.Perm (Fin 3) → ℚ
  | 0 => fun x => if x = 1 ∨ x = s3Swap01 then (1 : ℚ) / 2 else 0
  | t + 1 => fun y => ∑ x : Equiv.Perm (Fin 3), s3C2Dist c ε t x * s3GaugeKernel c ε x y

/-- Normalized excess retention of `C₂ = {1, (0 1)}` (stationary mass `f = 2/6 = 1/3`):
    `R_t(C₂) = (P_t(C₂) - 1/3) / (2/3)`. -/
def c2ExcessRetention (c ε : ℚ) (t : ℕ) : ℚ :=
  ((s3C2Dist c ε t 1 + s3C2Dist c ε t s3Swap01) - 1 / 3) / (2 / 3)

/-- Conjugacy-class eigenvector `w₁` of `s3GaugeKernel` (eigenvalue `1 - ε`):
    `1/3` on `{1}`, `0` on transpositions, `-1/6` on 3-cycles. -/
private def s3Eig1 (x : Equiv.Perm (Fin 3)) : ℚ :=
  if x = 1 then 1 / 3
  else if x = s3Swap01 ∨ x = s3Swap02 ∨ x = s3Swap12 then 0
  else -(1 / 6)

/-- Transposition-breaking eigenvector `w₂` of `s3GaugeKernel` (eigenvalue `(1 - ε)(1 - c)`):
    `1/3` on `(0 1)`, `-1/6` on `(0 2)` and `(1 2)`, `0` elsewhere. -/
private def s3Eig2 (x : Equiv.Perm (Fin 3)) : ℚ :=
  if x = s3Swap01 then 1 / 3
  else if x = s3Swap02 ∨ x = s3Swap12 then -(1 / 6)
  else 0

private lemma s3ConjCount_eval (x y : Equiv.Perm (Fin 3)) :
    (Finset.univ.filter (fun g : Equiv.Perm (Fin 3) => g * x * g⁻¹ = y)).card =
      if x = 1 then (if y = 1 then 6 else 0)
      else if x = s3Swap01 ∨ x = s3Swap02 ∨ x = s3Swap12 then
        (if y = s3Swap01 ∨ y = s3Swap02 ∨ y = s3Swap12 then 2 else 0)
      else (if y = s3Cyc012 ∨ y = s3Cyc021 then 3 else 0) := by
  rw [s3_univ_eq]
  rcases s3_cases x with rfl | rfl | rfl | rfl | rfl | rfl <;>
    rcases s3_cases y with rfl | rfl | rfl | rfl | rfl | rfl <;>
    decide

private lemma s3ConjKernel_eval (x y : Equiv.Perm (Fin 3)) :
    s3ConjKernel x y =
      if x = 1 then (if y = 1 then 1 else 0)
      else if x = s3Swap01 ∨ x = s3Swap02 ∨ x = s3Swap12 then
        (if y = s3Swap01 ∨ y = s3Swap02 ∨ y = s3Swap12 then (1 : ℚ) / 3 else 0)
      else (if y = s3Cyc012 ∨ y = s3Cyc021 then (1 : ℚ) / 2 else 0) := by
  unfold s3ConjKernel
  rw [s3ConjCount_eval]
  split_ifs <;> norm_num

private lemma s3Conj_col_sum :
    ∀ y : Equiv.Perm (Fin 3), ∑ x : Equiv.Perm (Fin 3), s3ConjKernel x y = 1 := by
  intro y
  rw [s3_sum_eq]
  simp_rw [s3ConjKernel_eval]
  rcases s3_cases y with rfl | rfl | rfl | rfl | rfl | rfl <;>
    simp [show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap01 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap02 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap12 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Cyc012 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Cyc021 by decide,
          show s3Swap01 ≠ 1 by decide, show s3Swap02 ≠ 1 by decide, show s3Swap12 ≠ 1 by decide,
          show s3Swap01 ≠ s3Cyc012 by decide, show s3Swap01 ≠ s3Cyc021 by decide,
          show s3Swap02 ≠ s3Cyc012 by decide, show s3Swap02 ≠ s3Cyc021 by decide,
          show s3Swap12 ≠ s3Cyc012 by decide, show s3Swap12 ≠ s3Cyc021 by decide,
          show s3Cyc012 ≠ 1 by decide, show s3Cyc021 ≠ 1 by decide,
          show s3Cyc012 ≠ s3Swap01 by decide, show s3Cyc012 ≠ s3Swap02 by decide,
          show s3Cyc012 ≠ s3Swap12 by decide,
          show s3Cyc021 ≠ s3Swap01 by decide, show s3Cyc021 ≠ s3Swap02 by decide,
          show s3Cyc021 ≠ s3Swap12 by decide] <;> norm_num

private lemma s3Eig1_conj_fixed :
    ∀ y : Equiv.Perm (Fin 3), ∑ x : Equiv.Perm (Fin 3), s3Eig1 x * s3ConjKernel x y = s3Eig1 y := by
  intro y
  rw [s3_sum_eq]
  simp_rw [s3ConjKernel_eval, s3Eig1]
  rcases s3_cases y with rfl | rfl | rfl | rfl | rfl | rfl <;>
    simp [show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap01 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap02 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap12 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Cyc012 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Cyc021 by decide,
          show s3Swap01 ≠ 1 by decide, show s3Swap02 ≠ 1 by decide, show s3Swap12 ≠ 1 by decide,
          show s3Swap01 ≠ s3Cyc012 by decide, show s3Swap01 ≠ s3Cyc021 by decide,
          show s3Swap02 ≠ s3Cyc012 by decide, show s3Swap02 ≠ s3Cyc021 by decide,
          show s3Swap12 ≠ s3Cyc012 by decide, show s3Swap12 ≠ s3Cyc021 by decide,
          show s3Cyc012 ≠ 1 by decide, show s3Cyc021 ≠ 1 by decide,
          show s3Cyc012 ≠ s3Swap01 by decide, show s3Cyc012 ≠ s3Swap02 by decide,
          show s3Cyc012 ≠ s3Swap12 by decide,
          show s3Cyc021 ≠ s3Swap01 by decide, show s3Cyc021 ≠ s3Swap02 by decide,
          show s3Cyc021 ≠ s3Swap12 by decide] <;> norm_num

private lemma s3Eig2_conj_zero :
    ∀ y : Equiv.Perm (Fin 3), ∑ x : Equiv.Perm (Fin 3), s3Eig2 x * s3ConjKernel x y = 0 := by
  intro y
  rw [s3_sum_eq]
  simp_rw [s3ConjKernel_eval, s3Eig2]
  rcases s3_cases y with rfl | rfl | rfl | rfl | rfl | rfl <;>
    simp [show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap01 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap02 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap12 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Cyc012 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Cyc021 by decide,
          show s3Swap01 ≠ 1 by decide, show s3Swap02 ≠ 1 by decide, show s3Swap12 ≠ 1 by decide,
          show s3Swap02 ≠ s3Swap01 by decide, show s3Swap12 ≠ s3Swap01 by decide,
          show s3Cyc012 ≠ 1 by decide, show s3Cyc021 ≠ 1 by decide,
          show s3Cyc012 ≠ s3Swap01 by decide, show s3Cyc012 ≠ s3Swap02 by decide,
          show s3Cyc012 ≠ s3Swap12 by decide,
          show s3Cyc021 ≠ s3Swap01 by decide, show s3Cyc021 ≠ s3Swap02 by decide,
          show s3Cyc021 ≠ s3Swap12 by decide] <;> norm_num

private lemma s3Eig1_sum_zero : ∑ x : Equiv.Perm (Fin 3), s3Eig1 x = 0 := by
  rw [s3_sum_eq]
  simp [s3Eig1, show s3Swap01 ≠ 1 by decide, show s3Swap02 ≠ 1 by decide,
        show s3Swap12 ≠ 1 by decide, show s3Cyc012 ≠ 1 by decide, show s3Cyc021 ≠ 1 by decide,
        show s3Cyc012 ≠ s3Swap01 by decide, show s3Cyc012 ≠ s3Swap02 by decide,
        show s3Cyc012 ≠ s3Swap12 by decide, show s3Cyc021 ≠ s3Swap01 by decide,
        show s3Cyc021 ≠ s3Swap02 by decide, show s3Cyc021 ≠ s3Swap12 by decide]
  norm_num

private lemma s3Eig2_sum_zero : ∑ x : Equiv.Perm (Fin 3), s3Eig2 x = 0 := by
  rw [s3_sum_eq]
  simp [s3Eig2, show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap01 by decide,
        show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap02 by decide,
        show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap12 by decide,
        show s3Swap02 ≠ s3Swap01 by decide, show s3Swap12 ≠ s3Swap01 by decide,
        show s3Cyc012 ≠ s3Swap01 by decide, show s3Cyc012 ≠ s3Swap02 by decide,
        show s3Cyc012 ≠ s3Swap12 by decide, show s3Cyc021 ≠ s3Swap01 by decide,
        show s3Cyc021 ≠ s3Swap02 by decide, show s3Cyc021 ≠ s3Swap12 by decide]
  norm_num

private lemma s3C2Init_decomp :
    ∀ x : Equiv.Perm (Fin 3),
      (if x = 1 ∨ x = s3Swap01 then (1 : ℚ) / 2 else 0) =
        1 / 6 + s3Eig1 x + s3Eig2 x := by
  intro x
  rcases s3_cases x with rfl | rfl | rfl | rfl | rfl | rfl <;>
    simp [s3Eig1, s3Eig2, show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap01 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap02 by decide,
          show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap12 by decide,
          show s3Swap01 ≠ 1 by decide, show s3Swap02 ≠ 1 by decide, show s3Swap12 ≠ 1 by decide,
          show s3Swap02 ≠ s3Swap01 by decide, show s3Swap12 ≠ s3Swap01 by decide,
          show s3Cyc012 ≠ 1 by decide, show s3Cyc021 ≠ 1 by decide,
          show s3Cyc012 ≠ s3Swap01 by decide, show s3Cyc012 ≠ s3Swap02 by decide,
          show s3Cyc012 ≠ s3Swap12 by decide, show s3Cyc021 ≠ s3Swap01 by decide,
          show s3Cyc021 ≠ s3Swap02 by decide, show s3Cyc021 ≠ s3Swap12 by decide] <;> norm_num

private lemma s3GaugeKernel_apply (c ε : ℚ) (f : Equiv.Perm (Fin 3) → ℚ)
    (y : Equiv.Perm (Fin 3)) :
    ∑ x : Equiv.Perm (Fin 3), f x * s3GaugeKernel c ε x y =
      (1 - ε) * (1 - c) * f y +
      (1 - ε) * c * (∑ x : Equiv.Perm (Fin 3), f x * s3ConjKernel x y) +
      (ε / 6) * (∑ x : Equiv.Perm (Fin 3), f x) := by
  have hPoint : ∀ x : Equiv.Perm (Fin 3),
      f x * s3GaugeKernel c ε x y =
        (if x = y then (1 - ε) * (1 - c) * f x else 0) +
        (1 - ε) * c * (f x * s3ConjKernel x y) +
        (ε / 6) * f x := by
    intro x
    unfold s3GaugeKernel
    split_ifs <;> ring
  simp_rw [hPoint]
  rw [Finset.sum_add_distrib, Finset.sum_add_distrib,
    Finset.sum_ite_eq' Finset.univ y, ite_eq_left (Finset.mem_univ y),
    ← Finset.mul_sum, ← Finset.mul_sum]

private lemma s3C2Dist_exact (c ε : ℚ) (t : ℕ) :
    ∀ x : Equiv.Perm (Fin 3),
      s3C2Dist c ε t x =
        1 / 6 + (1 - ε) ^ t * s3Eig1 x + ((1 - ε) * (1 - c)) ^ t * s3Eig2 x := by
  induction t with
  | zero =>
      intro x
      simpa [s3C2Dist] using s3C2Init_decomp x
  | succ k ih =>
      intro y
      simp only [s3C2Dist]
      rw [s3GaugeKernel_apply]
      have hSum1 : ∑ x : Equiv.Perm (Fin 3), s3C2Dist c ε k x * s3ConjKernel x y =
          1 / 6 + (1 - ε) ^ k * s3Eig1 y := by
        simp_rw [ih]
        have hSplit : ∀ x : Equiv.Perm (Fin 3),
            (1 / 6 + (1 - ε) ^ k * s3Eig1 x + ((1 - ε) * (1 - c)) ^ k * s3Eig2 x) *
              s3ConjKernel x y =
            (1 / 6) * s3ConjKernel x y +
            (1 - ε) ^ k * (s3Eig1 x * s3ConjKernel x y) +
            ((1 - ε) * (1 - c)) ^ k * (s3Eig2 x * s3ConjKernel x y) := fun _ => by ring
        simp_rw [hSplit]
        rw [Finset.sum_add_distrib, Finset.sum_add_distrib,
          ← Finset.mul_sum, ← Finset.mul_sum, ← Finset.mul_sum,
          s3Conj_col_sum y, s3Eig1_conj_fixed y, s3Eig2_conj_zero y]
        ring
      have hSum0 : ∑ x : Equiv.Perm (Fin 3), s3C2Dist c ε k x = 1 := by
        simp_rw [ih]
        rw [Finset.sum_add_distrib, Finset.sum_add_distrib,
          ← Finset.mul_sum, ← Finset.mul_sum,
          s3Eig1_sum_zero, s3Eig2_sum_zero]
        have hCard : ∑ _x : Equiv.Perm (Fin 3), (1 : ℚ) / 6 = 1 := by
          rw [s3_sum_eq]
          norm_num
        rw [hCard]
        ring
      rw [hSum1, hSum0, ih y]
      ring

/-- **Phase VI Closure Theorem (`c2_conjugation_exact_trajectory`):**
    Fixes the `t = 1`-only approximation of P24 Prop 4.2(2) (Report B, P24-2):
    Directly on the 6-element symmetric group `S₃ = Equiv.Perm (Fin 3)` under uniform
    conjugation rate `c` and erasure rate `ε`:
    (1) For EVERY step `t : ℕ`, the exact normalized excess retention of `C₂ = {1, (0 1)}` is
        `c2ExcessRetention c ε t = (1 - ε)^t * (1/2 + 1/2 * (1 - c)^t)`;
    (2) Consequently, at `t = 2` for every `0 < c` and `ε < 1`, the exact `C₂` retention
        strictly exceeds BOTH naïve geometric-power extrapolations `((1 - ε) * (1 - c / 2))^2`
        and `((1 - ε) * (1 - 2 * c / 3))^2` (the latter from Prop 4.2(2)). -/
theorem c2_conjugation_exact_trajectory (c ε : ℚ) :
    (∀ t : ℕ,
      c2ExcessRetention c ε t = (1 - ε) ^ t * (1 / 2 + 1 / 2 * (1 - c) ^ t)) ∧
    (0 < c → ε < 1 →
      ((1 - ε) * (1 - c / 2)) ^ 2 < c2ExcessRetention c ε 2 ∧
      ((1 - ε) * (1 - 2 * c / 3)) ^ 2 < c2ExcessRetention c ε 2) := by
  have hTraj : ∀ t : ℕ,
      c2ExcessRetention c ε t = (1 - ε) ^ t * (1 / 2 + 1 / 2 * (1 - c) ^ t) := by
    intro t
    unfold c2ExcessRetention
    rw [s3C2Dist_exact c ε t 1, s3C2Dist_exact c ε t s3Swap01]
    have he1 : s3Eig1 1 = 1 / 3 := by simp [s3Eig1]
    have he2 : s3Eig2 1 = 0 := by
      simp [s3Eig2, show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap01 by decide,
            show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap02 by decide,
            show (1 : Equiv.Perm (Fin 3)) ≠ s3Swap12 by decide]
    have hs1 : s3Eig1 s3Swap01 = 0 := by
      simp [s3Eig1, show s3Swap01 ≠ 1 by decide]
    have hs2 : s3Eig2 s3Swap01 = 1 / 3 := by simp [s3Eig2]
    rw [he1, he2, hs1, hs2, mul_pow]
    ring
  refine ⟨hTraj, ?_⟩
  intro hc hε
  rw [hTraj 2]
  have h1εPos : 0 < (1 - ε) ^ 2 := sq_pos_of_pos (sub_pos.mpr hε)
  have hcSqPos : 0 < c ^ 2 := sq_pos_of_pos hc
  constructor
  · have hDiff :
        (1 - ε) ^ 2 * (1 / 2 + 1 / 2 * (1 - c) ^ 2) - ((1 - ε) * (1 - c / 2)) ^ 2 =
          (1 - ε) ^ 2 * (c ^ 2 / 4) := by ring
    have hPos : 0 < (1 - ε) ^ 2 * (c ^ 2 / 4) := by positivity
    linarith
  · have hDiff :
        (1 - ε) ^ 2 * (1 / 2 + 1 / 2 * (1 - c) ^ 2) - ((1 - ε) * (1 - 2 * c / 3)) ^ 2 =
          (1 - ε) ^ 2 * (c / 3 + c ^ 2 / 18) := by ring
    have hPos : 0 < (1 - ε) ^ 2 * (c / 3 + c ^ 2 / 18) := by positivity
    linarith

/-! ### Order-Only Nested-Subgroup Shell-Walk Spectrum (`C_24` vs `S_4`) -/

section NestedSubgroupShellWalk

open scoped Classical in
/-- Right-averaging Markov projection `P_H f x = (1 / |H|) * ∑ h : H, f (x * h)` onto
    left-coset-constant functions `G ⧸ H → ℚ` for ANY subgroup `H ≤ G` (not required to be
    normal or Abelian). -/
noncomputable def subgroupAvg {G : Type*} [Group G] [Fintype G]
    (H : Subgroup G) : (G → ℚ) →ₗ[ℚ] (G → ℚ) where
  toFun f := fun x => (1 / (Fintype.card H : ℚ)) * ∑ h : H, f (x * h.1)
  map_add' f g := by
    funext x
    simp [Finset.sum_add_distrib, mul_add]
  map_smul' c f := by
    funext x
    simp only [Pi.smul_apply, smul_eq_mul, RingHom.id_apply, ← Finset.mul_sum]
    ring

open scoped Classical in
/-- Difference projection `Q_{H, K} = P_H - P_K` isolating the shell eigenspace between
    nested subgroups `H ≤ K`. -/
noncomputable def shellProj {G : Type*} [Group G] [Fintype G]
    (H K : Subgroup G) : (G → ℚ) →ₗ[ℚ] (G → ℚ) :=
  subgroupAvg H - subgroupAvg K

open scoped Classical in
/-- Uniform shell-averaging linear operator over `K \ H` for nested subgroups `H < K`:
    `S_{H,K} = (|K| / (|K| - |H|)) P_K - (|H| / (|K| - |H|)) P_H`. -/
noncomputable def shellAvg {G : Type*} [Group G] [Fintype G]
    (H K : Subgroup G) : (G → ℚ) →ₗ[ℚ] (G → ℚ) :=
  (((Fintype.card K : ℚ) / ((Fintype.card K : ℚ) - (Fintype.card H : ℚ))) • subgroupAvg K) -
  (((Fintype.card H : ℚ) / ((Fintype.card K : ℚ) - (Fintype.card H : ℚ))) • subgroupAvg H)

open scoped Classical in
/-- Shell random-walk Markov operator on any finite group `G` along ANY nested subgroup chain
    `⊥ = N 0 < N 1 < ... < N m = ⊤` with shell move weights `r : Fin m → ℚ` and stay weight
    `1 - ∑ k, r k` at `1 ∈ G`. -/
noncomputable def shellWalkOp {G : Type*} [Group G] [Fintype G] {m : ℕ}
    (N : Fin (m + 1) → Subgroup G) (r : Fin m → ℚ) : (G → ℚ) →ₗ[ℚ] (G → ℚ) :=
  (1 - ∑ k : Fin m, r k) • LinearMap.id +
    ∑ k : Fin m, r k • shellAvg (N k.castSucc) (N k.succ)

/-- Closed-form shell-walk eigenvalue depending STRICTLY on the subgroup order chain
    `ord : Fin (m + 1) → ℕ` and rate vector `r : Fin m → ℚ` (independent of normality or
    commutativity). -/
def shellOrderEigenvalue {m : ℕ} (ord : Fin (m + 1) → ℕ) (r : Fin m → ℚ) (j : Fin m) : ℚ :=
  1 - r j * ((ord j.succ : ℚ) / ((ord j.succ : ℚ) - (ord j.castSucc : ℚ))) -
    ∑ s ∈ Finset.univ.filter (fun s : Fin m => j < s), r s

/-- Closed-form shell-walk multiplicity depending STRICTLY on the subgroup order chain
    `ord : Fin (m + 1) → ℕ`: `|G| / |N_j| - |G| / |N_{j+1}|`. -/
def shellOrderMultiplicity {m : ℕ} (ord : Fin (m + 1) → ℕ) (j : Fin m) : ℕ :=
  ord (Fin.last m) / ord j.castSucc - ord (Fin.last m) / ord j.succ

open scoped Classical in
private lemma card_subgroup_pos {G : Type*} [Group G] [Fintype G] (H : Subgroup G) :
    0 < Fintype.card H :=
  Fintype.card_pos_iff.mpr ⟨⟨1, H.one_mem⟩⟩

open scoped Classical in
private lemma subgroupAvg_apply_comp_of_le {G : Type*} [Group G] [Fintype G]
    {H K : Subgroup G} (hLe : H ≤ K) (f : G → ℚ) :
    subgroupAvg H (subgroupAvg K f) = subgroupAvg K f ∧
    subgroupAvg K (subgroupAvg H f) = subgroupAvg K f := by
  have hHne : (Fintype.card H : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr (Nat.ne_of_gt (card_subgroup_pos H))
  constructor
  · funext x
    simp only [subgroupAvg, LinearMap.coe_mk, AddHom.coe_mk]
    have hInner : ∀ h : H, ∑ k : K, f (x * h.1 * k.1) = ∑ k : K, f (x * k.1) := by
      intro h
      let e : K ≃ K :=
        { toFun := fun k => ⟨h.1 * k.1, K.mul_mem (hLe h.2) k.2⟩
          invFun := fun k => ⟨h.1⁻¹ * k.1, K.mul_mem (K.inv_mem (hLe h.2)) k.2⟩
          left_inv := fun k => by ext; simp
          right_inv := fun k => by ext; simp }
      have hEq : (fun k : K => f (x * h.1 * k.1)) = (fun k : K => f (x * (e k).1)) := by
        funext k
        simp [e, mul_assoc]
      rw [hEq]
      exact Equiv.sum_comp e (fun k : K => f (x * k.1))
    simp_rw [hInner]
    rw [Finset.sum_const, Finset.card_univ, nsmul_eq_mul]
    field_simp [hHne]
  · funext x
    simp only [subgroupAvg, LinearMap.coe_mk, AddHom.coe_mk]
    rw [← Finset.mul_sum, Finset.sum_comm]
    have hInner : ∀ h : H, ∑ k : K, f (x * k.1 * h.1) = ∑ k : K, f (x * k.1) := by
      intro h
      let e : K ≃ K :=
        { toFun := fun k => ⟨k.1 * h.1, K.mul_mem k.2 (hLe h.2)⟩
          invFun := fun k => ⟨k.1 * h.1⁻¹, K.mul_mem k.2 (K.inv_mem (hLe h.2))⟩
          left_inv := fun k => by ext; simp
          right_inv := fun k => by ext; simp }
      have hEq : (fun k : K => f (x * k.1 * h.1)) = (fun k : K => f (x * (e k).1)) := by
        funext k
        simp [e, mul_assoc]
      rw [hEq]
      exact Equiv.sum_comp e (fun k : K => f (x * k.1))
    simp_rw [hInner]
    rw [Finset.sum_const, Finset.card_univ, nsmul_eq_mul]
    field_simp [hHne]

open scoped Classical in
private lemma shellAvg_eq_setdiff_avg {G : Type*} [Group G] [Fintype G]
    {H K : Subgroup G} (hLt : H < K) (f : G → ℚ) (x : G) :
    shellAvg H K f x =
      (1 / ((Finset.univ.filter (fun g : G => g ∈ K ∧ g ∉ H)).card : ℚ)) *
        ∑ g ∈ Finset.univ.filter (fun g : G => g ∈ K ∧ g ∉ H), f (x * g) := by
  have hLe : H ≤ K := le_of_lt hLt
  let sH : Finset G := Finset.univ.filter (fun g : G => g ∈ H)
  let sK : Finset G := Finset.univ.filter (fun g : G => g ∈ K)
  have hSub : sH ⊆ sK := fun g hg =>
    Finset.mem_filter.mpr ⟨Finset.mem_univ g, hLe (Finset.mem_filter.mp hg).2⟩
  have hCardH : sH.card = Fintype.card H := by
    simpa [sH] using (Fintype.card_subtype (fun g : G => g ∈ H)).symm
  have hCardK : sK.card = Fintype.card K := by
    simpa [sK] using (Fintype.card_subtype (fun g : G => g ∈ K)).symm
  have hSdiffEq : Finset.univ.filter (fun g : G => g ∈ K ∧ g ∉ H) = sK \ sH := by
    ext g
    simp [sK, sH]
  have hCardSdiff : (sK \ sH).card = Fintype.card K - Fintype.card H := by
    rw [Finset.card_sdiff, Finset.inter_eq_left.mpr hSub, hCardK, hCardH]
  have hCardLe : Fintype.card H ≤ Fintype.card K := by
    rw [← hCardH, ← hCardK]
    exact Finset.card_le_card hSub
  have hSumH : ∑ h : H, f (x * h.1) = ∑ g ∈ sH, f (x * g) := by
    simpa [sH] using (Finset.sum_subtype sH (fun g => by simp [sH]) (fun g => f (x * g))).symm
  have hSumK : ∑ k : K, f (x * k.1) = ∑ g ∈ sK, f (x * g) := by
    simpa [sK] using (Finset.sum_subtype sK (fun g => by simp [sK]) (fun g => f (x * g))).symm
  have hSumSdiff : ∑ g ∈ sK \ sH, f (x * g) = (∑ g ∈ sK, f (x * g)) - (∑ g ∈ sH, f (x * g)) :=
    Finset.sum_sdiff_eq_sub hSub
  have hHne : (Fintype.card H : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr (Nat.ne_of_gt (card_subgroup_pos H))
  have hKne : (Fintype.card K : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr (Nat.ne_of_gt (card_subgroup_pos K))
  have hCastSub : (((Fintype.card K - Fintype.card H : ℕ) : ℚ)) =
      (Fintype.card K : ℚ) - (Fintype.card H : ℚ) := Nat.cast_sub hCardLe
  rw [hSdiffEq, hCardSdiff, hCastSub, hSumSdiff]
  simp only [shellAvg, subgroupAvg, LinearMap.sub_apply, LinearMap.smul_apply,
    LinearMap.coe_mk, AddHom.coe_mk, Pi.sub_apply, Pi.smul_apply, smul_eq_mul]
  rw [hSumH, hSumK]
  field_simp [hHne, hKne]

open scoped Classical in
private lemma mem_range_subgroupAvg_iff {G : Type*} [Group G] [Fintype G]
    (H : Subgroup G) (f : G → ℚ) :
    f ∈ LinearMap.range (subgroupAvg H) ↔ ∀ (x : G) (h : H), f (x * h.1) = f x := by
  have hHne : (Fintype.card H : ℚ) ≠ 0 := Nat.cast_ne_zero.mpr (Nat.ne_of_gt (card_subgroup_pos H))
  constructor
  · rintro ⟨g, rfl⟩ x h
    simp only [subgroupAvg, LinearMap.coe_mk, AddHom.coe_mk]
    let e : H ≃ H :=
      { toFun := fun h' => ⟨h.1 * h'.1, H.mul_mem h.2 h'.2⟩
        invFun := fun h' => ⟨h.1⁻¹ * h'.1, H.mul_mem (H.inv_mem h.2) h'.2⟩
        left_inv := fun h' => by ext; simp
        right_inv := fun h' => by ext; simp }
    have hEq : (fun h' : H => g (x * h.1 * h'.1)) = (fun h' : H => g (x * (e h').1)) := by
      funext h'
      simp [e, mul_assoc]
    rw [hEq, Equiv.sum_comp e (fun h' : H => g (x * h'.1))]
  · intro hInv
    refine ⟨f, ?_⟩
    funext x
    simp only [subgroupAvg, LinearMap.coe_mk, AddHom.coe_mk]
    have hEach : ∀ h : H, f (x * h.1) = f x := fun h => hInv x h
    simp_rw [hEach]
    rw [Finset.sum_const, Finset.card_univ, nsmul_eq_mul]
    field_simp [hHne]

open scoped Classical in
private lemma finrank_range_subgroupAvg {G : Type*} [Group G] [Fintype G]
    (H : Subgroup G) :
    Module.finrank ℚ (LinearMap.range (subgroupAvg H)) = Fintype.card G / Fintype.card H := by
  let e : (G ⧸ H → ℚ) ≃ₗ[ℚ] LinearMap.range (subgroupAvg H) :=
    { toFun := fun φ =>
        ⟨fun x => φ (QuotientGroup.mk x), (mem_range_subgroupAvg_iff H _).mpr (fun x h => by
          congr 1
          exact QuotientGroup.eq.mpr (by simp [mul_assoc, H.inv_mem h.2]))⟩
      map_add' := fun _ _ => rfl
      map_smul' := fun _ _ => rfl
      invFun := fun f =>
        Quotient.lift f.1 (fun a b hab => by
          have hMem : a⁻¹ * b ∈ H := QuotientGroup.leftRel_apply.mp hab
          have hInv := (mem_range_subgroupAvg_iff H f.1).mp f.2 a ⟨a⁻¹ * b, hMem⟩
          simpa [mul_assoc] using hInv.symm)
      left_inv := fun φ => by
        funext q
        refine Quotient.inductionOn' q (fun x => rfl)
      right_inv := fun f => by
        apply Subtype.ext
        funext x
        rfl }
  have hRank : Module.finrank ℚ (LinearMap.range (subgroupAvg H)) = Fintype.card (G ⧸ H) := by
    rw [← e.finrank_eq, Module.finrank_fintype_fun_eq_card]
  have hLag := Subgroup.card_eq_card_quotient_mul_card_subgroup H
  rw [Nat.card_eq_fintype_card, Nat.card_eq_fintype_card, Nat.card_eq_fintype_card] at hLag
  rw [hRank, hLag, Nat.mul_div_cancel _ (card_subgroup_pos H)]

open scoped Classical in
private lemma finrank_range_shellProj {G : Type*} [Group G] [Fintype G]
    {H K : Subgroup G} (hLe : H ≤ K) :
    Module.finrank ℚ (LinearMap.range (shellProj H K)) =
      Fintype.card G / Fintype.card H - Fintype.card G / Fintype.card K := by
  have hSup : LinearMap.range (shellProj H K) ⊔ LinearMap.range (subgroupAvg K) =
      LinearMap.range (subgroupAvg H) := by
    apply le_antisymm
    · refine sup_le ?_ ?_
      · rintro _ ⟨g, rfl⟩
        refine ⟨g - subgroupAvg K g, ?_⟩
        simp only [shellProj, LinearMap.sub_apply, map_sub]
        rw [(subgroupAvg_apply_comp_of_le hLe g).1]
      · rintro _ ⟨g, rfl⟩
        refine ⟨subgroupAvg K g, ?_⟩
        exact (subgroupAvg_apply_comp_of_le hLe g).1
    · rintro _ ⟨g, rfl⟩
      have hSplit : subgroupAvg H g = shellProj H K g + subgroupAvg K g := by
        simp [shellProj]
      rw [hSplit]
      exact Submodule.add_mem_sup ⟨g, rfl⟩ ⟨g, rfl⟩
  have hInf : LinearMap.range (shellProj H K) ⊓ LinearMap.range (subgroupAvg K) = ⊥ := by
    rw [eq_bot_iff]
    rintro f ⟨⟨g₁, hg₁⟩, ⟨g₂, hg₂⟩⟩
    rw [Submodule.mem_bot]
    have hK1 : subgroupAvg K f = 0 := by
      rw [← hg₁]
      simp only [shellProj, LinearMap.sub_apply, map_sub]
      rw [(subgroupAvg_apply_comp_of_le hLe g₁).2,
        (subgroupAvg_apply_comp_of_le (le_refl K) g₁).1, sub_self]
    have hK2 : subgroupAvg K f = f := by
      rw [← hg₂]
      exact (subgroupAvg_apply_comp_of_le (le_refl K) g₂).1
    rw [← hK2, hK1]
  have hDim := Submodule.finrank_sup_add_finrank_inf_eq
    (LinearMap.range (shellProj H K)) (LinearMap.range (subgroupAvg K))
  rw [hSup, hInf, finrank_bot, add_zero, finrank_range_subgroupAvg H,
    finrank_range_subgroupAvg K] at hDim
  omega

open scoped Classical in
private lemma shellWalkOp_eigenvector {G : Type*} [Group G] [Fintype G] {m : ℕ}
    (N : Fin (m + 1) → Subgroup G) (hMono : StrictMono N)
    (r : Fin m → ℚ) (j : Fin m) (f : G → ℚ)
    (hf : f ∈ LinearMap.range (shellProj (N j.castSucc) (N j.succ))) :
    shellWalkOp N r f =
      shellOrderEigenvalue (fun i => Fintype.card (N i)) r j • f := by
  rcases hf with ⟨g, rfl⟩
  have hApply : ∀ i : Fin (m + 1),
      subgroupAvg (N i) (shellProj (N j.castSucc) (N j.succ) g) =
        if i ≤ j.castSucc then shellProj (N j.castSucc) (N j.succ) g else 0 := by
    intro i
    simp only [shellProj, LinearMap.sub_apply, map_sub]
    by_cases hle : i ≤ j.castSucc
    · have h1 : N i ≤ N j.castSucc := hMono.monotone hle
      have h2 : N i ≤ N j.succ := hMono.monotone (by rw [Fin.le_def] at hle ⊢; simp at hle ⊢; omega)
      rw [ite_eq_left hle, (subgroupAvg_apply_comp_of_le h1 g).1,
        (subgroupAvg_apply_comp_of_le h2 g).1]
    · have hge : j.succ ≤ i := by
        rw [Fin.le_def] at hle ⊢
        simp at hle ⊢
        omega
      have h1 : N j.castSucc ≤ N i := hMono.monotone (by rw [Fin.le_def] at hge ⊢; simp at hge ⊢; omega)
      have h2 : N j.succ ≤ N i := hMono.monotone hge
      rw [ite_eq_right hle, (subgroupAvg_apply_comp_of_le h1 g).2,
        (subgroupAvg_apply_comp_of_le h2 g).2, sub_self]
  let v := shellProj (N j.castSucc) (N j.succ) g
  have hCardStrict : ∀ k : Fin m, Fintype.card (N k.castSucc) < Fintype.card (N k.succ) := by
    intro k
    have hkLt : k.castSucc < k.succ := by rw [Fin.lt_def]; simp
    have hStrict : N k.castSucc < N k.succ := hMono hkLt
    have hLe : N k.castSucc ≤ N k.succ := le_of_lt hStrict
    have hSub : (Finset.univ.filter (fun x : G => x ∈ N k.castSucc)) ⊂
        (Finset.univ.filter (fun x : G => x ∈ N k.succ)) := by
      rw [Finset.ssubset_iff_subset_ne]
      refine ⟨fun x hx => Finset.mem_filter.mpr ⟨Finset.mem_univ x, hLe (Finset.mem_filter.mp hx).2⟩, ?_⟩
      intro hEq
      apply ne_of_lt hStrict
      ext x
      have hMem := Finset.ext_iff.mp hEq x
      simpa using hMem
    have hC := Finset.card_lt_card hSub
    simpa only [Fintype.card_subtype] using hC
  have hTerm : ∀ k : Fin m,
      r k • shellAvg (N k.castSucc) (N k.succ) v =
        (if k < j then r k
         else if k = j then
           -(r j * ((Fintype.card (N j.castSucc) : ℚ) /
             ((Fintype.card (N j.succ) : ℚ) - (Fintype.card (N j.castSucc) : ℚ))))
         else 0) • v := by
    intro k
    have hDenNe : (Fintype.card (N k.succ) : ℚ) - (Fintype.card (N k.castSucc) : ℚ) ≠ 0 := by
      have hLtQ : (Fintype.card (N k.castSucc) : ℚ) < (Fintype.card (N k.succ) : ℚ) :=
        Nat.cast_lt.mpr (hCardStrict k)
      linarith
    simp only [shellAvg, LinearMap.sub_apply, LinearMap.smul_apply]
    rw [hApply k.succ, hApply k.castSucc]
    by_cases hlt : k < j
    · have h1 : k.succ ≤ j.castSucc := by rw [Fin.le_def]; rw [Fin.lt_def] at hlt; simp; omega
      have h2 : k.castSucc ≤ j.castSucc := by rw [Fin.le_def]; rw [Fin.lt_def] at hlt; simp; omega
      rw [ite_eq_left h1, ite_eq_left h2, ite_eq_left hlt]
      rw [← sub_smul, smul_smul]
      congr 1
      field_simp [hDenNe]
    · by_cases heq : k = j
      · subst heq
        have h1 : ¬ k.succ ≤ k.castSucc := by rw [Fin.le_def]; simp
        have h2 : k.castSucc ≤ k.castSucc := le_rfl
        rw [ite_eq_right h1, ite_eq_left h2, ite_eq_right hlt, ite_eq_left rfl, smul_zero, zero_sub,
          smul_neg, smul_smul, neg_smul]
      · have hgt : j < k := lt_of_le_of_ne (not_lt.mp hlt) (Ne.symm heq)
        have h1 : ¬ k.succ ≤ j.castSucc := by rw [Fin.le_def]; rw [Fin.lt_def] at hgt; simp; omega
        have h2 : ¬ k.castSucc ≤ j.castSucc := by rw [Fin.le_def]; rw [Fin.lt_def] at hgt; simp; omega
        rw [ite_eq_right h1, ite_eq_right h2, ite_eq_right hlt, ite_eq_right heq]
        simp
  have hDenJNe : (Fintype.card (N j.succ) : ℚ) - (Fintype.card (N j.castSucc) : ℚ) ≠ 0 := by
    have hLtQ : (Fintype.card (N j.castSucc) : ℚ) < (Fintype.card (N j.succ) : ℚ) :=
      Nat.cast_lt.mpr (hCardStrict j)
    linarith
  simp only [shellWalkOp, LinearMap.add_apply, LinearMap.smul_apply, LinearMap.id_apply,
    LinearMap.sum_apply]
  change (1 - ∑ k : Fin m, r k) • v + ∑ k : Fin m, r k • shellAvg (N k.castSucc) (N k.succ) v = _
  simp_rw [hTerm]
  rw [← Finset.sum_smul, ← add_smul]
  congr 1
  unfold shellOrderEigenvalue
  have hPart :
      ∑ k : Fin m, r k =
        (∑ k ∈ Finset.univ.filter (fun k : Fin m => k < j), r k) +
        r j +
        (∑ k ∈ Finset.univ.filter (fun k : Fin m => j < k), r k) := by
    have h1 :
        ∑ k : Fin m, r k =
          (∑ k ∈ Finset.univ.filter (fun k : Fin m => k < j), r k) +
          (∑ k ∈ Finset.univ.filter (fun k : Fin m => ¬ k < j), r k) :=
      (Finset.sum_filter_add_sum_filter_not Finset.univ (fun k : Fin m => k < j) r).symm
    have h2 :
        ∑ k ∈ Finset.univ.filter (fun k : Fin m => ¬ k < j), r k =
          r j + ∑ k ∈ Finset.univ.filter (fun k : Fin m => j < k), r k := by
      have hMem : j ∈ Finset.univ.filter (fun k : Fin m => ¬ k < j) := by simp
      rw [← Finset.add_sum_erase _ r hMem]
      congr 1
      apply Finset.sum_congr
      · ext k
        simp only [Finset.mem_erase, Finset.mem_filter, Finset.mem_univ, true_and]
        constructor
        · rintro ⟨hne, hge⟩
          exact lt_of_le_of_ne (not_lt.mp hge) (Ne.symm hne)
        · intro hlt
          exact ⟨ne_of_gt hlt, not_lt.mpr (le_of_lt hlt)⟩
      · intro _ _; rfl
    rw [h1, h2, add_assoc]
  have hSumCoeff :
      ∑ k : Fin m,
        (if k < j then r k
         else if k = j then
           -(r j * ((Fintype.card (N j.castSucc) : ℚ) /
             ((Fintype.card (N j.succ) : ℚ) - (Fintype.card (N j.castSucc) : ℚ))))
         else 0) =
      (∑ k ∈ Finset.univ.filter (fun k : Fin m => k < j), r k) -
        r j * ((Fintype.card (N j.castSucc) : ℚ) /
          ((Fintype.card (N j.succ) : ℚ) - (Fintype.card (N j.castSucc) : ℚ))) := by
    rw [Finset.sum_ite, Finset.sum_ite]
    have hEqFilt : (Finset.univ.filter (fun k : Fin m => ¬ k < j)).filter (fun k => k = j) = {j} := by
      ext k
      simp only [Finset.mem_filter, Finset.mem_univ, true_and, Finset.mem_singleton]
      exact ⟨fun h => h.2, fun h => ⟨by simp [h], h⟩⟩
    rw [hEqFilt, Finset.sum_singleton, Finset.sum_const_zero, add_zero]
    ring
  rw [hSumCoeff, hPart]
  field_simp [hDenJNe]
  ring

/-- Concrete order-4 subgroup `{0, 6, 12, 18}` of the cyclic group `C₂₄ = Multiplicative (ZMod 24)`. -/
def c24Sub4 : Subgroup (Multiplicative (ZMod 24)) where
  carrier := {x | (4 : ZMod 24) * Multiplicative.toAdd x = 0}
  mul_mem' := by
    intro a b ha hb
    change (4 : ZMod 24) * (Multiplicative.toAdd a + Multiplicative.toAdd b) = 0
    rw [mul_add, ha, hb, add_zero]
  one_mem' := by
    change (4 : ZMod 24) * 0 = 0
    simp
  inv_mem' := by
    intro a ha
    change (4 : ZMod 24) * -(Multiplicative.toAdd a) = 0
    rw [mul_neg, ha, neg_zero]

/-- Concrete order-12 subgroup `2 * ZMod 24` of the cyclic group `C₂₄ = Multiplicative (ZMod 24)`. -/
def c24Sub12 : Subgroup (Multiplicative (ZMod 24)) where
  carrier := {x | (12 : ZMod 24) * Multiplicative.toAdd x = 0}
  mul_mem' := by
    intro a b ha hb
    change (12 : ZMod 24) * (Multiplicative.toAdd a + Multiplicative.toAdd b) = 0
    rw [mul_add, ha, hb, add_zero]
  one_mem' := by
    change (12 : ZMod 24) * 0 = 0
    simp
  inv_mem' := by
    intro a ha
    change (12 : ZMod 24) * -(Multiplicative.toAdd a) = 0
    rw [mul_neg, ha, neg_zero]

/-- Nested subgroup chain `⊥ < C₄ < C₁₂ < C₂₄` inside the cyclic Abelian group `C₂₄`. -/
def c24Chain : Fin 4 → Subgroup (Multiplicative (ZMod 24))
  | 0 => ⊥
  | 1 => c24Sub4
  | 2 => c24Sub12
  | 3 => ⊤

/-- Explicit Klein four-group `V₄ ≤ S₄ = Equiv.Perm (Fin 4)` of order `4`. -/
def s4KleinV4 : Subgroup (Equiv.Perm (Fin 4)) where
  carrier := {σ | σ = 1 ∨
    σ = Equiv.swap 0 1 * Equiv.swap 2 3 ∨
    σ = Equiv.swap 0 2 * Equiv.swap 1 3 ∨
    σ = Equiv.swap 0 3 * Equiv.swap 1 2}
  mul_mem' := by
    have hMul : ∀ a b : Equiv.Perm (Fin 4),
        (a = 1 ∨ a = Equiv.swap 0 1 * Equiv.swap 2 3 ∨
          a = Equiv.swap 0 2 * Equiv.swap 1 3 ∨ a = Equiv.swap 0 3 * Equiv.swap 1 2) →
        (b = 1 ∨ b = Equiv.swap 0 1 * Equiv.swap 2 3 ∨
          b = Equiv.swap 0 2 * Equiv.swap 1 3 ∨ b = Equiv.swap 0 3 * Equiv.swap 1 2) →
        (a * b = 1 ∨ a * b = Equiv.swap 0 1 * Equiv.swap 2 3 ∨
          a * b = Equiv.swap 0 2 * Equiv.swap 1 3 ∨ a * b = Equiv.swap 0 3 * Equiv.swap 1 2) := by
      decide
    exact fun {a b} ha hb => hMul a b ha hb
  one_mem' := Or.inl rfl
  inv_mem' := by
    have hInv : ∀ a : Equiv.Perm (Fin 4),
        (a = 1 ∨ a = Equiv.swap 0 1 * Equiv.swap 2 3 ∨
          a = Equiv.swap 0 2 * Equiv.swap 1 3 ∨ a = Equiv.swap 0 3 * Equiv.swap 1 2) →
        (a⁻¹ = 1 ∨ a⁻¹ = Equiv.swap 0 1 * Equiv.swap 2 3 ∨
          a⁻¹ = Equiv.swap 0 2 * Equiv.swap 1 3 ∨ a⁻¹ = Equiv.swap 0 3 * Equiv.swap 1 2) := by
      decide
    exact fun {a} ha => hInv a ha

/-- Nested subgroup chain `⊥ < V₄ < A₄ < S₄` inside the non-Abelian group `S₄ = Equiv.Perm (Fin 4)`. -/
def s4Chain : Fin 4 → Subgroup (Equiv.Perm (Fin 4))
  | 0 => ⊥
  | 1 => s4KleinV4
  | 2 => alternatingGroup (Fin 4)
  | 3 => ⊤

private lemma c24Chain_strictMono : StrictMono c24Chain := by
  have h01 : c24Chain 0 < c24Chain 1 := by
    refine lt_of_le_of_ne bot_le ?_
    intro hEq
    have hMem : Multiplicative.ofAdd (6 : ZMod 24) ∈ c24Chain 1 := by
      change (4 : ZMod 24) * 6 = 0
      decide
    rw [← hEq] at hMem
    have hZero : (6 : ZMod 24) = 0 := hMem
    exact absurd hZero (by decide)
  have h12 : c24Chain 1 < c24Chain 2 := by
    refine lt_of_le_of_ne ?_ ?_
    · intro x hx
      change (12 : ZMod 24) * Multiplicative.toAdd x = 0
      have h4 : (4 : ZMod 24) * Multiplicative.toAdd x = 0 := hx
      calc (12 : ZMod 24) * Multiplicative.toAdd x
          = 3 * ((4 : ZMod 24) * Multiplicative.toAdd x) := by ring
        _ = 3 * 0 := by rw [h4]
        _ = 0 := by ring
    · intro hEq
      have hMem : Multiplicative.ofAdd (2 : ZMod 24) ∈ c24Chain 2 := by
        change (12 : ZMod 24) * 2 = 0
        decide
      rw [← hEq] at hMem
      have hBad : (4 : ZMod 24) * 2 = 0 := hMem
      exact absurd hBad (by decide)
  have h23 : c24Chain 2 < c24Chain 3 := by
    refine lt_of_le_of_ne le_top ?_
    intro hEq
    have hMem : Multiplicative.ofAdd (1 : ZMod 24) ∈ c24Chain 2 := by
      rw [hEq]
      trivial
    have hBad : (12 : ZMod 24) * 1 = 0 := hMem
    exact absurd hBad (by decide)
  intro i j hij
  fin_cases i <;> fin_cases j <;> simp at hij
  · exact h01
  · exact lt_trans h01 h12
  · exact lt_trans h01 (lt_trans h12 h23)
  · exact h12
  · exact lt_trans h12 h23
  · exact h23

private lemma s4Chain_strictMono : StrictMono s4Chain := by
  have h01 : s4Chain 0 < s4Chain 1 := by
    refine lt_of_le_of_ne bot_le ?_
    intro hEq
    have hMem : Equiv.swap (0 : Fin 4) 1 * Equiv.swap 2 3 ∈ s4Chain 1 :=
      Or.inr (Or.inl rfl)
    rw [← hEq] at hMem
    have hOne : Equiv.swap (0 : Fin 4) 1 * Equiv.swap 2 3 = 1 := hMem
    exact absurd hOne (by decide)
  have h12 : s4Chain 1 < s4Chain 2 := by
    refine lt_of_le_of_ne ?_ ?_
    · intro σ hσ
      change σ ∈ alternatingGroup (Fin 4)
      rw [Equiv.Perm.mem_alternatingGroup]
      rcases hσ with rfl | rfl | rfl | rfl <;> decide
    · intro hEq
      have hMem : Equiv.swap (0 : Fin 4) 1 * Equiv.swap 1 2 ∈ s4Chain 2 := by
        change Equiv.swap (0 : Fin 4) 1 * Equiv.swap 1 2 ∈ alternatingGroup (Fin 4)
        rw [Equiv.Perm.mem_alternatingGroup]
        decide
      rw [← hEq] at hMem
      have hBad : ¬ (Equiv.swap (0 : Fin 4) 1 * Equiv.swap 1 2 = 1 ∨
          Equiv.swap (0 : Fin 4) 1 * Equiv.swap 1 2 = Equiv.swap 0 1 * Equiv.swap 2 3 ∨
          Equiv.swap (0 : Fin 4) 1 * Equiv.swap 1 2 = Equiv.swap 0 2 * Equiv.swap 1 3 ∨
          Equiv.swap (0 : Fin 4) 1 * Equiv.swap 1 2 = Equiv.swap 0 3 * Equiv.swap 1 2) := by
        decide
      exact hBad hMem
  have h23 : s4Chain 2 < s4Chain 3 := by
    refine lt_of_le_of_ne le_top ?_
    intro hEq
    have hMem : Equiv.swap (0 : Fin 4) 1 ∈ alternatingGroup (Fin 4) := by
      change Equiv.swap (0 : Fin 4) 1 ∈ s4Chain 2
      rw [hEq]
      trivial
    rw [Equiv.Perm.mem_alternatingGroup] at hMem
    exact absurd hMem (by decide)
  intro i j hij
  fin_cases i <;> fin_cases j <;> simp at hij
  · exact h01
  · exact lt_trans h01 h12
  · exact lt_trans h01 (lt_trans h12 h23)
  · exact h12
  · exact lt_trans h12 h23
  · exact h23

open scoped Classical in
private lemma c24Chain_cards :
    Fintype.card (c24Chain 0) = 1 ∧
    Fintype.card (c24Chain 1) = 4 ∧
    Fintype.card (c24Chain 2) = 12 ∧
    Fintype.card (c24Chain 3) = 24 := by
  have h0 : Fintype.card (c24Chain 0) = 1 := by
    simp [c24Chain]
  have h1 : Fintype.card (c24Chain 1) = 4 := by
    have hEq : Fintype.card (c24Chain 1) =
        (Finset.univ.filter (fun x : ZMod 24 => (4 : ZMod 24) * x = 0)).card := by
      rw [Fintype.card_subtype]
      refine Finset.card_bij (fun x _ => Multiplicative.toAdd x) ?_ ?_ ?_
      · intro x hx
        simp only [Finset.mem_filter, Finset.mem_univ, true_and] at hx ⊢
        exact hx
      · intro x₁ _ x₂ _ hEq
        exact Multiplicative.toAdd.injective hEq
      · intro y hy
        simp only [Finset.mem_filter, Finset.mem_univ, true_and] at hy
        exact ⟨Multiplicative.ofAdd y, by simpa [c24Chain, c24Sub4] using hy, rfl⟩
    rw [hEq]
    decide
  have h2 : Fintype.card (c24Chain 2) = 12 := by
    have hEq : Fintype.card (c24Chain 2) =
        (Finset.univ.filter (fun x : ZMod 24 => (12 : ZMod 24) * x = 0)).card := by
      rw [Fintype.card_subtype]
      refine Finset.card_bij (fun x _ => Multiplicative.toAdd x) ?_ ?_ ?_
      · intro x hx
        simp only [Finset.mem_filter, Finset.mem_univ, true_and] at hx ⊢
        exact hx
      · intro x₁ _ x₂ _ hEq
        exact Multiplicative.toAdd.injective hEq
      · intro y hy
        simp only [Finset.mem_filter, Finset.mem_univ, true_and] at hy
        exact ⟨Multiplicative.ofAdd y, by simpa [c24Chain, c24Sub12] using hy, rfl⟩
    rw [hEq]
    decide
  have h3 : Fintype.card (c24Chain 3) = 24 := by
    have hTop : Fintype.card (⊤ : Subgroup (Multiplicative (ZMod 24))) =
        Fintype.card (Multiplicative (ZMod 24)) :=
      Fintype.card_congr Subgroup.topEquiv.toEquiv
    rw [show c24Chain 3 = ⊤ from rfl, hTop]
    exact ZMod.card 24
  exact ⟨h0, h1, h2, h3⟩

private lemma s4V4_filter_card :
    (Finset.univ.filter (fun σ : Equiv.Perm (Fin 4) =>
      σ = 1 ∨ σ = Equiv.swap 0 1 * Equiv.swap 2 3 ∨
      σ = Equiv.swap 0 2 * Equiv.swap 1 3 ∨ σ = Equiv.swap 0 3 * Equiv.swap 1 2)).card = 4 := by
  decide

private lemma s4A4_filter_card :
    (Finset.univ.filter (fun σ : Equiv.Perm (Fin 4) => Equiv.Perm.sign σ = 1)).card = 12 := by
  decide

open scoped Classical in
private lemma s4Chain_cards :
    Fintype.card (s4Chain 0) = 1 ∧
    Fintype.card (s4Chain 1) = 4 ∧
    Fintype.card (s4Chain 2) = 12 ∧
    Fintype.card (s4Chain 3) = 24 := by
  have h0 : Fintype.card (s4Chain 0) = 1 := by
    simp [s4Chain]
  have h1 : Fintype.card (s4Chain 1) = 4 := by
    rw [Fintype.card_subtype]
    have hEq : Finset.univ.filter (fun σ : Equiv.Perm (Fin 4) => σ ∈ s4Chain 1) =
        Finset.univ.filter (fun σ : Equiv.Perm (Fin 4) =>
          σ = 1 ∨ σ = Equiv.swap 0 1 * Equiv.swap 2 3 ∨
          σ = Equiv.swap 0 2 * Equiv.swap 1 3 ∨ σ = Equiv.swap 0 3 * Equiv.swap 1 2) := by
      ext σ
      simp [s4Chain, s4KleinV4]
    rw [hEq]
    exact s4V4_filter_card
  have h2 : Fintype.card (s4Chain 2) = 12 := by
    rw [Fintype.card_subtype]
    have hEq : Finset.univ.filter (fun σ : Equiv.Perm (Fin 4) => σ ∈ s4Chain 2) =
        Finset.univ.filter (fun σ : Equiv.Perm (Fin 4) => Equiv.Perm.sign σ = 1) := by
      ext σ
      simp [s4Chain, Equiv.Perm.mem_alternatingGroup]
    rw [hEq]
    exact s4A4_filter_card
  have h3 : Fintype.card (s4Chain 3) = 24 := by
    have hTop : Fintype.card (⊤ : Subgroup (Equiv.Perm (Fin 4))) =
        Fintype.card (Equiv.Perm (Fin 4)) :=
      Fintype.card_congr Subgroup.topEquiv.toEquiv
    rw [show s4Chain 3 = ⊤ from rfl, hTop, Fintype.card_perm, Fintype.card_fin]
    decide
  exact ⟨h0, h1, h2, h3⟩

open scoped Classical in
/-- **Phase VI Closure Theorem (`nested_subgroup_shell_spectrum_order_only`):**
    Closes the §5 "non-Abelian cascade" overstatement in P24 (Report B, P24-1):
    (1) *Universal order-only shell-walk spectrum (no normality or non-Abelianness required):*
        For ANY finite group `G`, ANY strictly nested subgroup chain `N : Fin (m + 1) → Subgroup G`
        with `N (Fin.last m) = ⊤`, and ANY shell rates `r : Fin m → ℚ`, the ACTUAL shell-walk
        Markov operator `shellWalkOp N r` acts on each shell eigenspace
        `W_j = range (shellProj (N j.castSucc) (N j.succ))` with exact eigenvalue
        `shellOrderEigenvalue (fun i => |N i|) r j` and exact dimension
        `Module.finrank ℚ W_j = shellOrderMultiplicity (fun i => |N i|) j = |G|/|N_j| - |G|/|N_{j+1}|`,
        both depending STRICTLY on the subgroup order chain `(1, |N_1|, ..., |G|)`;
    (2) *Explicit Abelian `C₂₄` vs. Non-Abelian `S₄` Isospectrality Corollary:*
        The cyclic Abelian group `C₂₄` (`1 < 4 < 12 < 24`) and the non-Abelian symmetric
        group `S₄` (`1 < 4 < 12 < 24`) have IDENTICAL shell-walk eigenvalues for every rate
        triple `r : Fin 3 → ℚ` AND IDENTICAL eigenspace multiplicities `(18, 4, 1)` on their
        respective shell subspaces. -/
theorem nested_subgroup_shell_spectrum_order_only :
    (∀ {G : Type} [Group G] [Fintype G] {m : ℕ}
        (N : Fin (m + 1) → Subgroup G), StrictMono N → N (Fin.last m) = ⊤ →
        ∀ (r : Fin m → ℚ) (j : Fin m),
        (∀ f ∈ LinearMap.range (shellProj (N j.castSucc) (N j.succ)),
          shellWalkOp N r f = shellOrderEigenvalue (fun i => Fintype.card (N i)) r j • f) ∧
        Module.finrank ℚ (LinearMap.range (shellProj (N j.castSucc) (N j.succ))) =
          shellOrderMultiplicity (fun i => Fintype.card (N i)) j) ∧
    ((∀ i : Fin 4, Fintype.card (c24Chain i) = Fintype.card (s4Chain i)) ∧
     (∀ (r : Fin 3 → ℚ) (j : Fin 3),
        shellOrderEigenvalue (fun i => Fintype.card (c24Chain i)) r j =
          shellOrderEigenvalue (fun i => Fintype.card (s4Chain i)) r j) ∧
     (Module.finrank ℚ (LinearMap.range (shellProj (c24Chain 0) (c24Chain 1))) = 18 ∧
      Module.finrank ℚ (LinearMap.range (shellProj (c24Chain 1) (c24Chain 2))) = 4 ∧
      Module.finrank ℚ (LinearMap.range (shellProj (c24Chain 2) (c24Chain 3))) = 1) ∧
     (Module.finrank ℚ (LinearMap.range (shellProj (s4Chain 0) (s4Chain 1))) = 18 ∧
      Module.finrank ℚ (LinearMap.range (shellProj (s4Chain 1) (s4Chain 2))) = 4 ∧
      Module.finrank ℚ (LinearMap.range (shellProj (s4Chain 2) (s4Chain 3))) = 1)) := by
  have hGeneral :
      ∀ {G : Type} [Group G] [Fintype G] {m : ℕ}
        (N : Fin (m + 1) → Subgroup G) (hMono : StrictMono N) (hTop : N (Fin.last m) = ⊤)
        (r : Fin m → ℚ) (j : Fin m),
        (∀ f ∈ LinearMap.range (shellProj (N j.castSucc) (N j.succ)),
          shellWalkOp N r f = shellOrderEigenvalue (fun i => Fintype.card (N i)) r j • f) ∧
        Module.finrank ℚ (LinearMap.range (shellProj (N j.castSucc) (N j.succ))) =
          shellOrderMultiplicity (fun i => Fintype.card (N i)) j := by
    intro G _ _ m N hMono hTop r j
    refine ⟨shellWalkOp_eigenvector N hMono r j, ?_⟩
    have hjLe : j.castSucc ≤ j.succ := by rw [Fin.le_def]; simp
    rw [finrank_range_shellProj (hMono.monotone hjLe)]
    unfold shellOrderMultiplicity
    have hTopCard : Fintype.card (N (Fin.last m)) = Fintype.card G := by
      rw [hTop]
      exact Fintype.card_congr Subgroup.topEquiv.toEquiv
    dsimp only
    rw [hTopCard]
  have hOrdEq : ∀ i : Fin 4, Fintype.card (c24Chain i) = Fintype.card (s4Chain i) := by
    intro i
    rcases c24Chain_cards with ⟨hc0, hc1, hc2, hc3⟩
    rcases s4Chain_cards with ⟨hs0, hs1, hs2, hs3⟩
    fin_cases i
    · change Fintype.card (c24Chain 0) = Fintype.card (s4Chain 0); rw [hc0, hs0]
    · change Fintype.card (c24Chain 1) = Fintype.card (s4Chain 1); rw [hc1, hs1]
    · change Fintype.card (c24Chain 2) = Fintype.card (s4Chain 2); rw [hc2, hs2]
    · change Fintype.card (c24Chain 3) = Fintype.card (s4Chain 3); rw [hc3, hs3]
  have hEigEq : ∀ (r : Fin 3 → ℚ) (j : Fin 3),
      shellOrderEigenvalue (fun i => Fintype.card (c24Chain i)) r j =
        shellOrderEigenvalue (fun i => Fintype.card (s4Chain i)) r j := by
    intro r j
    have hFun : (fun i => Fintype.card (c24Chain i)) = (fun i => Fintype.card (s4Chain i)) :=
      funext hOrdEq
    rw [hFun]
  rcases c24Chain_cards with ⟨hc0, hc1, hc2, hc3⟩
  rcases s4Chain_cards with ⟨hs0, hs1, hs2, hs3⟩
  have hcDim0 := (hGeneral c24Chain c24Chain_strictMono rfl (fun _ => 0) 0).2
  have hcDim1 := (hGeneral c24Chain c24Chain_strictMono rfl (fun _ => 0) 1).2
  have hcDim2 := (hGeneral c24Chain c24Chain_strictMono rfl (fun _ => 0) 2).2
  have hsDim0 := (hGeneral s4Chain s4Chain_strictMono rfl (fun _ => 0) 0).2
  have hsDim1 := (hGeneral s4Chain s4Chain_strictMono rfl (fun _ => 0) 1).2
  have hsDim2 := (hGeneral s4Chain s4Chain_strictMono rfl (fun _ => 0) 2).2
  refine ⟨hGeneral, hOrdEq, hEigEq, ⟨?_, ?_, ?_⟩, ⟨?_, ?_, ?_⟩⟩
  · simpa [shellOrderMultiplicity, hc0, hc1, hc3] using hcDim0
  · simpa [shellOrderMultiplicity, hc1, hc2, hc3] using hcDim1
  · simpa [shellOrderMultiplicity, hc2, hc3] using hcDim2
  · simpa [shellOrderMultiplicity, hs0, hs1, hs3] using hsDim0
  · simpa [shellOrderMultiplicity, hs1, hs2, hs3] using hsDim1
  · simpa [shellOrderMultiplicity, hs2, hs3] using hsDim2

end NestedSubgroupShellWalk

end PhaseVIConjugationAndShellSpectrum

end Noetarium.Category.GenerativeInvariantTaxonomy

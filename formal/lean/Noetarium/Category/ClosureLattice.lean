import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Finset.Lattice.Fold
import Mathlib.Data.Rat.Defs
import Mathlib.LinearAlgebra.Dimension.Finrank
import Mathlib.Order.BoundedOrder.Basic
import Mathlib.Order.Lattice
import Mathlib.Tactic

/-!
# Noetarium.Category.ClosureLattice

Faithful (`F2`) order-theoretic, combinatorial, operator-algebraic, and Markov-channel
formalization of the Five-Axis Closure Lattice and Invariant Migration across open formal
systems (P02; ADR 0229):

1. **Five-Axis Closure Poset & Single-Antecedent Horn Sublattices (`Prop 1`):**
   Formalizes the ordered closure regimes `C < B < O` on `Fin n → ClosureRegime` (with
   `FiveAxisProfile := Fin 5 → ClosureRegime`), proves that any family of single-antecedent
   Horn implications `(minSrc ≤ x i → minTgt ≤ x j)` cuts out a sublattice closed under
   all finite nonempty meets and joins (`hornClosed_inf`, `hornClosed_sup`,
   `hornClosed_finset_inf'`, `hornClosed_finset_sup'`), and proves explicit `F2`
   counterexamples showing that top-exclusion (`topExclusion_breaks_joinClosure`),
   disjunctive constraints (`disjunctiveConstraint_breaks_meetClosure`), and antitone
   couplings (`antitoneCoupling_breaks_joinClosure`) break lattice closure.
2. **Simon Stable-Subassembly Exponential Acceleration (`Prop 2`, Simon 1962):**
   Defines exact rational expected assembly effort `simonEffort s m` under per-step
   retention probability `0 < s < 1`, proves the exact closed form
   `(1 - s) * simonEffort s m = (s⁻¹)^m - 1`, proves the exact monolithic factorization
   `simonEffort s (k * m) = (∑ j ∈ range k, (s⁻¹)^(j * m)) * simonEffort s m`, and proves
   both flat-stage (`subassembly_dominates_monolithic`) and full internal-node hierarchical
   (`hierarchical_subassembly_dominates_monolithic`) dominance bounds.
3. **Faithful-State Symmetry-Conservation Rigidity (`Vol VI Prop 5.1`, Gough--Ratiu--Smolyanov
   2015 `arXiv:1410.7711` / Frigerio--Verri 1982):**
   Over finite discrete state spaces with nonnegative transition rates `W : Fin n → Fin n → ℚ`
   and observables `Q : Fin n → ℚ`, proves the exact pointwise carré-du-champ / Dirichlet
   identity (`dirichlet_pointwise_identity`), the stationary Dirichlet identity
   (`stationary_dirichlet_identity`), the quantitative rigidity inequality
   `m * ∑_i ∑_j W i j * (Q i - Q j)^2 ≤ 2 * qBound * eBound` (`dirichlet_rigidity_bound`),
   exact `E = 0` commutator vanishing along every active transition under faithful stationary
   states (`faithful_conserved_forces_pathwise_invariance`), and an explicit 3-state
   non-faithful transient-drain counterexample where mean conservation holds while pathwise
   invariance and second-moment conservation fail (`nonfaithful_conserved_breaks_invariance`).
4. **Early-History Retention Monotonicity & `Prop 29` `r - w` Fate Accounting:**
   Proves exact data-processing monotonicity of distinguishable initial-state pairs under
   arbitrary readout post-processing (`retention_mono_under_postprocessing`), characterizes
   lossless migration via injectivity on the intermediate readout image
   (`retention_eq_iff_injOn_image`), constructs the `ℚ`-submodules of pathwise-conserved and
   mean-conserved observables (`pathInvSubmodule W ≤ meanInvSubmodule W`), proves zero fate
   surplus (`r - w = 0`) under faithful stationary states (`faithful_fate_surplus_zero`),
   witnesses strict positive fate surplus (`r > w`) on the 3-state branching drain
   (`drain_has_positive_fate_surplus`), and proves exact 3-way invariant fate accounting
   (`migration_fate_accounting`).
-/

namespace Noetarium.Category.ClosureLattice

open scoped BigOperators

/-! ## 1. Five-Axis Closure Poset & Single-Antecedent Horn Sublattices (`Prop 1`) -/

section ClosurePoset

/-- Three ordered closure regimes along each axis: Closed (`C`), Bounded (`B`), Open (`O`). -/
inductive ClosureRegime where
  | C : ClosureRegime
  | B : ClosureRegime
  | O : ClosureRegime
  deriving DecidableEq, Repr

/-- Rank embedding `C ↦ 0`, `B ↦ 1`, `O ↦ 2` fixing the linear chain `C < B < O`. -/
def ClosureRegime.toNat : ClosureRegime → Nat
  | .C => 0
  | .B => 1
  | .O => 2

theorem ClosureRegime.toNat_injective : Function.Injective ClosureRegime.toNat := by
  intro a b h
  cases a <;> cases b <;> simp [ClosureRegime.toNat] at h <;> rfl

instance : LinearOrder ClosureRegime :=
  LinearOrder.lift' ClosureRegime.toNat ClosureRegime.toNat_injective

instance : OrderBot ClosureRegime where
  bot := .C
  bot_le a := by
    change ClosureRegime.toNat .C ≤ ClosureRegime.toNat a
    cases a <;> decide

instance : OrderTop ClosureRegime where
  top := .O
  le_top a := by
    change ClosureRegime.toNat a ≤ ClosureRegime.toNat .O
    cases a <;> decide

/-- An `n`-axis closure profile equipped with the pointwise product lattice structure. -/
abbrev ClosureProfile (n : Nat) := Fin n → ClosureRegime

/-- The Five-Axis Closure Lattice (`generative, semantic, epistemic, boundary, operational`). -/
abbrev FiveAxisProfile := ClosureProfile 5

/-- A single-antecedent monotone Horn implication `minSrc ≤ x src → minTgt ≤ x tgt`. -/
structure HornRule (n : Nat) where
  src : Fin n
  minSrc : ClosureRegime
  tgt : Fin n
  minTgt : ClosureRegime

/-- Satisfaction of a single Horn implication by profile `x`. -/
def SatisfiesHorn {n : Nat} (r : HornRule n) (x : ClosureProfile n) : Prop :=
  r.minSrc ≤ x r.src → r.minTgt ≤ x r.tgt

/-- Satisfaction of an arbitrary family `R` of Horn implications by profile `x`. -/
def SatisfiesFamily {n : Nat} (R : Set (HornRule n)) (x : ClosureProfile n) : Prop :=
  ∀ r ∈ R, SatisfiesHorn r x

/-- The top profile `⊤ = (O, ..., O)` satisfies every single-antecedent Horn family. -/
theorem hornSatisfies_top {n : Nat} (R : Set (HornRule n)) :
    SatisfiesFamily R (⊤ : ClosureProfile n) := by
  intro r _ _
  exact le_top

/-- **Horn Meet-Closure (`Prop 1`, Part 1a):** any family of single-antecedent Horn rules is
    closed under pairwise meets in the product closure lattice. -/
theorem hornClosed_inf {n : Nat} (R : Set (HornRule n)) {x y : ClosureProfile n}
    (hx : SatisfiesFamily R x) (hy : SatisfiesFamily R y) :
    SatisfiesFamily R (x ⊓ y) := by
  intro r hr hMin
  have h1 : r.minSrc ≤ x r.src := le_trans hMin (inf_le_left : (x ⊓ y) r.src ≤ x r.src)
  have h2 : r.minSrc ≤ y r.src := le_trans hMin (inf_le_right : (x ⊓ y) r.src ≤ y r.src)
  exact le_inf (hx r hr h1) (hy r hr h2)

/-- **Horn Join-Closure (`Prop 1`, Part 1b):** any family of single-antecedent Horn rules is
    closed under pairwise joins in the product closure lattice. -/
theorem hornClosed_sup {n : Nat} (R : Set (HornRule n)) {x y : ClosureProfile n}
    (hx : SatisfiesFamily R x) (hy : SatisfiesFamily R y) :
    SatisfiesFamily R (x ⊔ y) := by
  intro r hr hMax
  have hDisj : r.minSrc ≤ x r.src ∨ r.minSrc ≤ y r.src := le_sup_iff.mp hMax
  rcases hDisj with h1 | h2
  · exact le_trans (hx r hr h1) le_sup_left
  · exact le_trans (hy r hr h2) le_sup_right

/-- **Finite Nonempty Meet-Closure (`Prop 1`, Part 2a):** every Horn-defined subset is closed
    under arbitrary finite nonempty lattice meets `Finset.inf'`. -/
theorem hornClosed_finset_inf' {n : Nat} (R : Set (HornRule n))
    (S : Finset (ClosureProfile n)) (hne : S.Nonempty)
    (hS : ∀ x ∈ S, SatisfiesFamily R x) :
    SatisfiesFamily R (S.inf' hne id) := by
  induction hne using Finset.Nonempty.cons_induction with
  | singleton a =>
      simpa using hS a (Finset.mem_singleton_self a)
  | cons a s ha hs ih =>
      rw [Finset.inf'_cons]
      refine hornClosed_inf R (hS a (Finset.mem_cons_self a s)) ?_
      exact ih (fun x hx => hS x (Finset.mem_cons_of_mem hx))

/-- **Finite Nonempty Join-Closure (`Prop 1`, Part 2b):** every Horn-defined subset is closed
    under arbitrary finite nonempty lattice joins `Finset.sup'`. -/
theorem hornClosed_finset_sup' {n : Nat} (R : Set (HornRule n))
    (S : Finset (ClosureProfile n)) (hne : S.Nonempty)
    (hS : ∀ x ∈ S, SatisfiesFamily R x) :
    SatisfiesFamily R (S.sup' hne id) := by
  induction hne using Finset.Nonempty.cons_induction with
  | singleton a =>
      simpa using hS a (Finset.mem_singleton_self a)
  | cons a s ha hs ih =>
      rw [Finset.sup'_cons]
      refine hornClosed_sup R (hS a (Finset.mem_cons_self a s)) ?_
      exact ih (fun x hx => hS x (Finset.mem_cons_of_mem hx))

/-- Canonical Rule R1 (`boundary = O → operational ≥ B`) on `FiveAxisProfile`. -/
def ruleR1 : HornRule 5 := ⟨3, .O, 4, .B⟩

/-- Canonical Rule R2 (`generative = O → semantic = O`) on `FiveAxisProfile`. -/
def ruleR2 : HornRule 5 := ⟨0, .O, 1, .O⟩

/-- **Top-Exclusion Breaks Join-Closure (`Prop 1`, Part 3 witness):**
    On the five-axis lattice constrained by `{R1, R2}`, excluding the top signature
    `⊤ = (O, O, O, O, O)` destroys join-closure: two non-top feasible profiles join to `⊤`. -/
theorem topExclusion_breaks_joinClosure :
    ∃ x y : FiveAxisProfile,
      SatisfiesFamily ({ruleR1, ruleR2} : Set (HornRule 5)) x ∧
      SatisfiesFamily ({ruleR1, ruleR2} : Set (HornRule 5)) y ∧
      x ≠ ⊤ ∧ y ≠ ⊤ ∧ x ⊔ y = ⊤ := by
  let x : FiveAxisProfile := ![.B, .C, .O, .C, .B]
  let y : FiveAxisProfile := ![.O, .O, .B, .O, .O]
  refine ⟨x, y, ?_, ?_, ?_, ?_, ?_⟩
  · intro r hr hsrc
    rcases hr with rfl | rfl
    · change ClosureRegime.toNat .O ≤ ClosureRegime.toNat (x 3) at hsrc
      simp [x, ClosureRegime.toNat] at hsrc
    · change ClosureRegime.toNat .O ≤ ClosureRegime.toNat (x 0) at hsrc
      simp [x, ClosureRegime.toNat] at hsrc
  · intro r hr _
    rcases hr with rfl | rfl
    · change ClosureRegime.toNat .B ≤ ClosureRegime.toNat (y 4)
      decide
    · change ClosureRegime.toNat .O ≤ ClosureRegime.toNat (y 1)
      decide
  · intro hEq
    have h0 := congrFun hEq 0
    change ClosureRegime.B = ClosureRegime.O at h0
    cases h0
  · intro hEq
    have h2 := congrFun hEq 2
    change ClosureRegime.B = ClosureRegime.O at h2
    cases h2
  · funext i
    fin_cases i <;> rfl

/-- **Disjunctive Constraint Breaks Meet-Closure:**
    The disjunctive requirement `B ≤ x 0 ∨ B ≤ x 1` is satisfied by `(B, C, C, C, C)` and
    `(C, B, C, C, C)` yet violated by their meet `(C, C, C, C, C)`. -/
theorem disjunctiveConstraint_breaks_meetClosure :
    let P : FiveAxisProfile → Prop := fun x => ClosureRegime.B ≤ x 0 ∨ ClosureRegime.B ≤ x 1
    ∃ x y : FiveAxisProfile, P x ∧ P y ∧ ¬ P (x ⊓ y) := by
  intro P
  let x : FiveAxisProfile := ![.B, .C, .C, .C, .C]
  let y : FiveAxisProfile := ![.C, .B, .C, .C, .C]
  refine ⟨x, y, Or.inl le_rfl, Or.inr le_rfl, ?_⟩
  rintro (h0 | h1)
  · change ClosureRegime.toNat .B ≤ ClosureRegime.toNat ((x ⊓ y) 0) at h0
    have hEq : (x ⊓ y) 0 = ClosureRegime.C := rfl
    rw [hEq] at h0
    simp [ClosureRegime.toNat] at h0
  · change ClosureRegime.toNat .B ≤ ClosureRegime.toNat ((x ⊓ y) 1) at h1
    have hEq : (x ⊓ y) 1 = ClosureRegime.C := rfl
    rw [hEq] at h1
    simp [ClosureRegime.toNat] at h1

/-- **Antitone Coupling Breaks Join-Closure:**
    An exclusion rule `B ≤ x 0 → x 1 ≤ C` is satisfied by `(B, C, C, C, C)` and
    `(C, O, C, C, C)` yet violated by their join `(B, O, C, C, C)`. -/
theorem antitoneCoupling_breaks_joinClosure :
    let P : FiveAxisProfile → Prop := fun x => ClosureRegime.B ≤ x 0 → x 1 ≤ ClosureRegime.C
    ∃ x y : FiveAxisProfile, P x ∧ P y ∧ ¬ P (x ⊔ y) := by
  intro P
  let x : FiveAxisProfile := ![.B, .C, .C, .C, .C]
  let y : FiveAxisProfile := ![.C, .O, .C, .C, .C]
  refine ⟨x, y, fun _ => le_rfl, ?_, ?_⟩
  · intro h0
    change ClosureRegime.toNat .B ≤ ClosureRegime.toNat (y 0) at h0
    simp [y, ClosureRegime.toNat] at h0
  · intro hJoin
    have h0 : ClosureRegime.B ≤ (x ⊔ y) 0 := by
      have hEq : (x ⊔ y) 0 = ClosureRegime.B := rfl
      rw [hEq]
    have h1 := hJoin h0
    have hEq1 : (x ⊔ y) 1 = ClosureRegime.O := rfl
    rw [hEq1] at h1
    change ClosureRegime.toNat .O ≤ ClosureRegime.toNat .C at h1
    simp [ClosureRegime.toNat] at h1

end ClosurePoset

/-! ## 2. Simon Stable-Subassembly Exponential Acceleration (`Prop 2`, Simon 1962) -/

section SimonSubassembly

/-- Expected number of part additions required to assemble `m` consecutive steps without
    interruption, when each step survives with probability `s ∈ (0, 1)`.
    Satisfies `E(s, 0) = 0` and `E(s, m + 1) = (E(s, m) + 1) / s`. -/
def simonEffort (s : ℚ) : Nat → ℚ
  | 0 => 0
  | m + 1 => (simonEffort s m + 1) / s

/-- **Closed-Form Simon Effort Identity (`Prop 2`, Lemma):**
    For any nonzero retention probability `s ≠ 0`, `(1 - s) * simonEffort s m = (s⁻¹)^m - 1`. -/
theorem simonEffort_closed_form (s : ℚ) (hs : s ≠ 0) (m : Nat) :
    (1 - s) * simonEffort s m = (s⁻¹) ^ m - 1 := by
  induction m with
  | zero =>
      simp [simonEffort]
  | succ m ih =>
      simp only [simonEffort, pow_succ]
      have h1 : (1 - s) * ((simonEffort s m + 1) / s)
          = ((1 - s) * simonEffort s m + (1 - s)) * s⁻¹ := by
        field_simp [hs]
      rw [h1, ih]
      field_simp [hs]
      ring

/-- Positivity of `simonEffort s m` for `0 < s` and `1 ≤ m`. -/
theorem simonEffort_pos (s : ℚ) (hs : 0 < s) (m : Nat) (hm : 1 ≤ m) :
    0 < simonEffort s m := by
  cases m with
  | zero => omega
  | succ n =>
      induction n with
      | zero =>
          simp only [simonEffort, zero_add]
          exact div_pos one_pos hs
      | succ n ih =>
          simp only [simonEffort]
          exact div_pos (add_pos (ih (Nat.succ_le_succ (Nat.zero_le n))) one_pos) hs

/-- **Exact Monolithic Effort Factorization:**
    Assembling `k * m` parts monolithically multiplies single-module effort `simonEffort s m`
    by the geometric amplification sum `∑ j ∈ range k, (s⁻¹)^(j * m)`. -/
theorem simonEffort_monolithic_factorization (s : ℚ) (hs0 : 0 < s) (hs1 : s < 1) (k m : Nat) :
    simonEffort s (k * m) =
      (∑ j ∈ Finset.range k, (s⁻¹) ^ (j * m)) * simonEffort s m := by
  have h1s : (1 : ℚ) - s ≠ 0 := sub_ne_zero.mpr (ne_of_gt hs1)
  have hsne : s ≠ 0 := ne_of_gt hs0
  apply mul_left_cancel₀ h1s
  calc
    (1 - s) * simonEffort s (k * m)
        = (s⁻¹) ^ (k * m) - 1 := simonEffort_closed_form s hsne (k * m)
    _   = ((s⁻¹) ^ m) ^ k - 1 := by rw [pow_mul']
    _   = (∑ j ∈ Finset.range k, ((s⁻¹) ^ m) ^ j) * ((s⁻¹) ^ m - 1) := by
            rw [geom_sum_mul]
    _   = (∑ j ∈ Finset.range k, (s⁻¹) ^ (j * m)) * ((1 - s) * simonEffort s m) := by
            rw [simonEffort_closed_form s hsne m]
            congr 1
            refine Finset.sum_congr rfl (fun j _ => ?_)
            rw [← pow_mul, Nat.mul_comm]
    _   = (1 - s) * ((∑ j ∈ Finset.range k, (s⁻¹) ^ (j * m)) * simonEffort s m) := by
            ring

/-- **Stable-Subassembly Strict Dominance (`Prop 2`, Flat Modular Bound):**
    For any retention probability `0 < s < 1`, `k ≥ 2` modules, and module size `m ≥ 1`,
    stabilizing after each `m`-part module strictly beats monolithic `k * m` assembly:
    `k * simonEffort s m < simonEffort s (k * m)`. -/
theorem subassembly_dominates_monolithic (s : ℚ) (hs0 : 0 < s) (hs1 : s < 1)
    (k m : Nat) (hk : 2 ≤ k) (hm : 1 ≤ m) :
    (k : ℚ) * simonEffort s m < simonEffort s (k * m) := by
  rw [simonEffort_monolithic_factorization s hs0 hs1 k m]
  have hEffPos : 0 < simonEffort s m := simonEffort_pos s hs0 m hm
  apply mul_lt_mul_of_pos_right _ hEffPos
  have hr : (1 : ℚ) < s⁻¹ := one_lt_inv₀ hs0 |>.mpr hs1
  have hCard : (k : ℚ) = ∑ _j ∈ Finset.range k, (1 : ℚ) := by simp
  rw [hCard]
  apply Finset.sum_lt_sum
  · intro j _
    exact one_le_pow₀ (le_of_lt hr)
  · refine ⟨1, Finset.mem_range.mpr (by omega), ?_⟩
    simpa [Nat.one_mul] using one_lt_pow₀ hr (Nat.ne_of_gt hm)

/-- **Full Hierarchical `k`-ary Watchmaker Dominance (`Prop 2`, Simon 1962 Internal-Node Bound):**
    A `k`-ary hierarchy of depth `d ≥ 2` assembling `n = k^d` parts uses `(k^d - 1)/(k - 1)`
    internal assemblies of `k` stable subassemblies each. Whenever `(s⁻¹)^(k^d - k) ≥ k^d`
    (which holds for every fixed `0 < s < 1` at moderate depth `d`), full hierarchical assembly
    including all internal glue stages strictly dominates monolithic `k^d` assembly. -/
theorem hierarchical_subassembly_dominates_monolithic (s : ℚ) (hs0 : 0 < s) (hs1 : s < 1)
    (k d : Nat) (hk : 2 ≤ k) (hd : 2 ≤ d)
    (hCross : ((k ^ d : Nat) : ℚ) ≤ (s⁻¹) ^ (k ^ d - k)) :
    (((k ^ d - 1 : Nat) : ℚ) / ((k - 1 : Nat) : ℚ)) * simonEffort s k < simonEffort s (k ^ d) := by
  have h1sPos : 0 < (1 : ℚ) - s := sub_pos.mpr hs1
  have hsne : s ≠ 0 := ne_of_gt hs0
  have hr : (1 : ℚ) < s⁻¹ := (one_lt_inv₀ hs0).mpr hs1
  have hkLePow : k ≤ k ^ d := by
    calc k = k ^ 1 := (pow_one k).symm
      _ ≤ k ^ d := Nat.pow_le_pow_right (by omega) (by omega)
  have hkLtPow : k < k ^ d := by
    calc k = k ^ 1 := (pow_one k).symm
      _ < k ^ d := Nat.pow_lt_pow_right (by omega) (by omega)
  have hNodesLe : (((k ^ d - 1 : Nat) : ℚ) / ((k - 1 : Nat) : ℚ)) ≤ ((k ^ d : Nat) : ℚ) := by
    have hk1Pos : (1 : ℚ) ≤ ((k - 1 : Nat) : ℚ) := by
      have : 1 ≤ k - 1 := by omega
      exact_mod_cast this
    have hk1Pos' : (0 : ℚ) < ((k - 1 : Nat) : ℚ) := lt_of_lt_of_le zero_lt_one hk1Pos
    rw [div_le_iff₀ hk1Pos']
    have hsub : ((k ^ d - 1 : Nat) : ℚ) ≤ ((k ^ d : Nat) : ℚ) := by
      exact_mod_cast Nat.sub_le (k ^ d) 1
    calc ((k ^ d - 1 : Nat) : ℚ) ≤ ((k ^ d : Nat) : ℚ) := hsub
      _ = ((k ^ d : Nat) : ℚ) * 1 := (mul_one _).symm
      _ ≤ ((k ^ d : Nat) : ℚ) * ((k - 1 : Nat) : ℚ) :=
            mul_le_mul_of_nonneg_left hk1Pos (Nat.cast_nonneg _)
  have hEffPos : 0 < simonEffort s k := simonEffort_pos s hs0 k (by omega)
  have hPowSubPos : 0 < k ^ d - k := Nat.sub_pos_of_lt hkLtPow
  have hTailGt : (1 : ℚ) < (s⁻¹) ^ (k ^ d - k) := one_lt_pow₀ hr (Nat.ne_of_gt hPowSubPos)
  have hStep : (1 - s) * ((((k ^ d - 1 : Nat) : ℚ) / ((k - 1 : Nat) : ℚ)) * simonEffort s k)
      < (1 - s) * simonEffort s (k ^ d) := by
    rw [simonEffort_closed_form s hsne (k ^ d)]
    have hLhs : (1 - s) * ((((k ^ d - 1 : Nat) : ℚ) / ((k - 1 : Nat) : ℚ)) * simonEffort s k)
        = (((k ^ d - 1 : Nat) : ℚ) / ((k - 1 : Nat) : ℚ)) * ((s⁻¹) ^ k - 1) := by
      rw [← simonEffort_closed_form s hsne k]
      ring
    rw [hLhs]
    have hRkSubPos : 0 < (s⁻¹) ^ k - 1 := sub_pos.mpr (one_lt_pow₀ hr (by omega))
    have h1 : (((k ^ d - 1 : Nat) : ℚ) / ((k - 1 : Nat) : ℚ)) * ((s⁻¹) ^ k - 1)
        ≤ (s⁻¹) ^ (k ^ d - k) * ((s⁻¹) ^ k - 1) :=
      mul_le_mul_of_nonneg_right (le_trans hNodesLe hCross) (le_of_lt hRkSubPos)
    have h2 : (s⁻¹) ^ (k ^ d - k) * ((s⁻¹) ^ k - 1) < (s⁻¹) ^ (k ^ d) - 1 := by
      have hMul : (s⁻¹) ^ (k ^ d - k) * (s⁻¹) ^ k = (s⁻¹) ^ (k ^ d) := by
        rw [← pow_add, Nat.sub_add_cancel hkLePow]
      linarith
    exact lt_of_le_of_lt h1 h2
  exact lt_of_mul_lt_mul_left hStep (le_of_lt h1sPos)

end SimonSubassembly

/-! ## 3. Faithful-State Symmetry-Conservation Rigidity (`Vol VI Prop 5.1`) -/

section DirichletRigidity

/-- Discrete Heisenberg / adjoint generator `(L* f)(i) = ∑ j, W i j * (f j - f i)` for a
    finite-state Markov/diagonal-Lindblad jump kernel `W : Fin n → Fin n → ℚ`. -/
def genApply {n : Nat} (W : Fin n → Fin n → ℚ) (f : Fin n → ℚ) (i : Fin n) : ℚ :=
  ∑ j : Fin n, W i j * (f j - f i)

/-- Stationarity of a weight vector `σ : Fin n → ℚ` under transition rates `W`:
    inflow into every state `j` equals outflow from `j`. -/
def IsStationary {n : Nat} (W : Fin n → Fin n → ℚ) (σ : Fin n → ℚ) : Prop :=
  ∀ j : Fin n, ∑ i : Fin n, σ i * W i j = σ j * ∑ k : Fin n, W j k

/-- **Stationary Generator Annihilation:** for any stationary `σ` and any observable `f`,
    the stationary expectation of `L*(f)` vanishes identically. -/
theorem stationary_expectation_gen_zero {n : Nat} (W : Fin n → Fin n → ℚ)
    (σ : Fin n → ℚ) (hStat : IsStationary W σ) (f : Fin n → ℚ) :
    ∑ i : Fin n, σ i * genApply W f i = 0 := by
  simp only [genApply, Finset.mul_sum]
  have hSplit :
      ∑ i : Fin n, ∑ j : Fin n, σ i * (W i j * (f j - f i)) =
      (∑ i : Fin n, ∑ j : Fin n, (σ i * W i j) * f j) -
      (∑ i : Fin n, ∑ j : Fin n, (σ i * W i j) * f i) := by
    rw [← Finset.sum_sub_distrib]
    refine Finset.sum_congr rfl (fun i _ => ?_)
    rw [← Finset.sum_sub_distrib]
    refine Finset.sum_congr rfl (fun j _ => ?_)
    ring
  have hSwap :
      (∑ i : Fin n, ∑ j : Fin n, (σ i * W i j) * f j) =
      (∑ j : Fin n, ∑ i : Fin n, (σ i * W i j) * f j) := Finset.sum_comm
  rw [hSplit, hSwap]
  have hEq :
      (∑ j : Fin n, ∑ i : Fin n, (σ i * W i j) * f j) =
      (∑ i : Fin n, ∑ j : Fin n, (σ i * W i j) * f i) := by
    refine Finset.sum_congr rfl (fun j _ => ?_)
    rw [← Finset.sum_mul, hStat j, Finset.mul_sum, Finset.sum_mul]
  rw [hEq, sub_self]

/-- **Exact Pointwise Carré-du-Champ / Dirichlet Commutator Identity (`Vol VI Eq. 5.3`):**
    For every transition kernel `W`, observable `Q`, and state `i`:
    `L*(Q^2)(i) - 2 Q(i) L*(Q)(i) = ∑ j, W i j * (Q i - Q j)^2`. -/
theorem dirichlet_pointwise_identity {n : Nat} (W : Fin n → Fin n → ℚ)
    (Q : Fin n → ℚ) (i : Fin n) :
    genApply W (fun k => Q k ^ 2) i - 2 * Q i * genApply W Q i =
      ∑ j : Fin n, W i j * (Q i - Q j) ^ 2 := by
  simp only [genApply, Finset.mul_sum]
  rw [← Finset.sum_sub_distrib]
  refine Finset.sum_congr rfl (fun j _ => ?_)
  ring

/-- **Exact Stationary Dirichlet Identity:**
    For any stationary `σ`, the `σ`-weighted Dirichlet commutator energy equals
    `-2 * ∑ i, σ i * Q i * (L* Q)(i)`. -/
theorem stationary_dirichlet_identity {n : Nat} (W : Fin n → Fin n → ℚ)
    (σ : Fin n → ℚ) (hStat : IsStationary W σ) (Q : Fin n → ℚ) :
    ∑ i : Fin n, σ i * ∑ j : Fin n, W i j * (Q i - Q j) ^ 2 =
      -2 * ∑ i : Fin n, σ i * Q i * genApply W Q i := by
  have hPoint :
      ∑ i : Fin n, σ i * ∑ j : Fin n, W i j * (Q i - Q j) ^ 2 =
      (∑ i : Fin n, σ i * genApply W (fun k => Q k ^ 2) i) -
      2 * (∑ i : Fin n, σ i * Q i * genApply W Q i) := by
    calc
      ∑ i : Fin n, σ i * ∑ j : Fin n, W i j * (Q i - Q j) ^ 2
          = ∑ i : Fin n, σ i * (genApply W (fun k => Q k ^ 2) i - 2 * Q i * genApply W Q i) := by
              refine Finset.sum_congr rfl (fun i _ => ?_)
              rw [dirichlet_pointwise_identity]
      _   = (∑ i : Fin n, σ i * genApply W (fun k => Q k ^ 2) i) -
            ∑ i : Fin n, 2 * (σ i * Q i * genApply W Q i) := by
              rw [← Finset.sum_sub_distrib]
              refine Finset.sum_congr rfl (fun i _ => by ring)
      _   = (∑ i : Fin n, σ i * genApply W (fun k => Q k ^ 2) i) -
            2 * (∑ i : Fin n, σ i * Q i * genApply W Q i) := by
              rw [← Finset.mul_sum]
  rw [hPoint, stationary_expectation_gen_zero W σ hStat (fun k => Q k ^ 2)]
  ring

/-- **Quantitative Faithful-State Rigidity Bound (`Vol VI Prop 5.1`, Eq. 5.2):**
    If `W i j ≥ 0` and `σ` is a faithful stationary probability distribution with
    `0 < m ≤ σ i` and `∑ i, σ i = 1`, while `|Q i| ≤ qBound` and `|(L* Q) i| ≤ eBound`,
    then:
    `m * ∑_i ∑_j W i j * (Q i - Q j)^2 ≤ 2 * qBound * eBound`. -/
theorem dirichlet_rigidity_bound {n : Nat} (W : Fin n → Fin n → ℚ)
    (σ Q : Fin n → ℚ) (m qBound eBound : ℚ)
    (hW : ∀ i j, 0 ≤ W i j)
    (hStat : IsStationary W σ)
    (hm : 0 < m)
    (hFaith : ∀ i, m ≤ σ i)
    (hSum : ∑ i : Fin n, σ i = 1)
    (hQ : ∀ i, |Q i| ≤ qBound)
    (hE : ∀ i, |genApply W Q i| ≤ eBound) :
    m * ∑ i : Fin n, ∑ j : Fin n, W i j * (Q i - Q j) ^ 2 ≤ 2 * qBound * eBound := by
  have hLower :
      m * ∑ i : Fin n, ∑ j : Fin n, W i j * (Q i - Q j) ^ 2 ≤
      ∑ i : Fin n, σ i * ∑ j : Fin n, W i j * (Q i - Q j) ^ 2 := by
    rw [Finset.mul_sum]
    refine Finset.sum_le_sum (fun i _ => ?_)
    have hNonneg : 0 ≤ ∑ j : Fin n, W i j * (Q i - Q j) ^ 2 :=
      Finset.sum_nonneg (fun j _ => mul_nonneg (hW i j) (sq_nonneg _))
    exact mul_le_mul_of_nonneg_right (hFaith i) hNonneg
  have hUpper :
      -2 * ∑ i : Fin n, σ i * Q i * genApply W Q i ≤ 2 * qBound * eBound := by
    have hTerm : ∀ i : Fin n, -(σ i * Q i * genApply W Q i) ≤ σ i * (qBound * eBound) := by
      intro i
      have hSigNonneg : 0 ≤ σ i := le_trans (le_of_lt hm) (hFaith i)
      have hQNonneg : 0 ≤ qBound := le_trans (abs_nonneg (Q i)) (hQ i)
      have hAbs : -(Q i * genApply W Q i) ≤ qBound * eBound := by
        calc
          -(Q i * genApply W Q i) ≤ |Q i * genApply W Q i| := neg_le_abs _
          _ = |Q i| * |genApply W Q i| := abs_mul _ _
          _ ≤ qBound * eBound :=
                mul_le_mul (hQ i) (hE i) (abs_nonneg _) hQNonneg
      calc
        -(σ i * Q i * genApply W Q i) = σ i * (-(Q i * genApply W Q i)) := by ring
        _ ≤ σ i * (qBound * eBound) := mul_le_mul_of_nonneg_left hAbs hSigNonneg
    have hSumLe :
        ∑ i : Fin n, -(σ i * Q i * genApply W Q i) ≤
        ∑ i : Fin n, σ i * (qBound * eBound) :=
      Finset.sum_le_sum (fun i _ => hTerm i)
    have hEqL : -2 * ∑ i : Fin n, σ i * Q i * genApply W Q i =
        2 * ∑ i : Fin n, -(σ i * Q i * genApply W Q i) := by
      rw [Finset.sum_neg_distrib]
      ring
    have hEqR : 2 * ∑ i : Fin n, σ i * (qBound * eBound) = 2 * qBound * eBound := by
      rw [← Finset.sum_mul, hSum]
      ring
    rw [hEqL, ← hEqR]
    exact mul_le_mul_of_nonneg_left hSumLe (by norm_num)
  rw [stationary_dirichlet_identity W σ hStat Q] at hLower
  exact le_trans hLower hUpper

/-- **Quantitative Ratio Form (`Vol VI Prop 5.1`, divided by `m > 0`):**
    `∑_i ∑_j W i j * (Q i - Q j)^2 ≤ (2 / m) * qBound * eBound`. -/
theorem dirichlet_rigidity_ratio_bound {n : Nat} (W : Fin n → Fin n → ℚ)
    (σ Q : Fin n → ℚ) (m qBound eBound : ℚ)
    (hW : ∀ i j, 0 ≤ W i j)
    (hStat : IsStationary W σ)
    (hm : 0 < m)
    (hFaith : ∀ i, m ≤ σ i)
    (hSum : ∑ i : Fin n, σ i = 1)
    (hQ : ∀ i, |Q i| ≤ qBound)
    (hE : ∀ i, |genApply W Q i| ≤ eBound) :
    ∑ i : Fin n, ∑ j : Fin n, W i j * (Q i - Q j) ^ 2 ≤ (2 / m) * qBound * eBound := by
  have h := dirichlet_rigidity_bound W σ Q m qBound eBound hW hStat hm hFaith hSum hQ hE
  have hDiv : (2 / m) * qBound * eBound = (2 * qBound * eBound) / m := by ring
  rw [hDiv, le_div_iff₀ hm]
  linarith

/-- **Exact `E = 0` Gough--Ratiu--Smolyanov (2015) / Frigerio--Verri (1982) Rigidity:**
    Under a strictly positive stationary state (`∀ i, 0 < σ i`), exact mean conservation
    (`∀ i, L*(Q) i = 0`) forces exact pathwise/commutator invariance `Q i = Q j` along
    every active transition `W i j > 0`. -/
theorem faithful_conserved_forces_pathwise_invariance {n : Nat} (W : Fin n → Fin n → ℚ)
    (σ Q : Fin n → ℚ)
    (hW : ∀ i j, 0 ≤ W i j)
    (hStat : IsStationary W σ)
    (hFaith : ∀ i, 0 < σ i)
    (hCons : ∀ i, genApply W Q i = 0) :
    ∀ i j : Fin n, 0 < W i j → Q i = Q j := by
  have hZeroSum : ∑ i : Fin n, σ i * ∑ j : Fin n, W i j * (Q i - Q j) ^ 2 = 0 := by
    rw [stationary_dirichlet_identity W σ hStat Q]
    simp [hCons]
  intro i j hWij
  have hOuterZero : σ i * ∑ k : Fin n, W i k * (Q i - Q k) ^ 2 = 0 := by
    have hAll := (Finset.sum_eq_zero_iff_of_nonneg (fun a _ =>
      mul_nonneg (le_of_lt (hFaith a))
        (Finset.sum_nonneg (fun b _ => mul_nonneg (hW a b) (sq_nonneg _))))).mp hZeroSum
    exact hAll i (Finset.mem_univ i)
  have hInnerSumZero : ∑ k : Fin n, W i k * (Q i - Q k) ^ 2 = 0 :=
    (mul_eq_zero.mp hOuterZero).resolve_left (ne_of_gt (hFaith i))
  have hTermZero : W i j * (Q i - Q j) ^ 2 = 0 := by
    have hAll := (Finset.sum_eq_zero_iff_of_nonneg (fun b _ =>
      mul_nonneg (hW i b) (sq_nonneg _))).mp hInnerSumZero
    exact hAll j (Finset.mem_univ j)
  have hSqZero : (Q i - Q j) ^ 2 = 0 :=
    (mul_eq_zero.mp hTermZero).resolve_left (ne_of_gt hWij)
  exact sub_eq_zero.mp (sq_eq_zero_iff.mp hSqZero)

/-- 3-state symmetric transient-to-absorbing drain kernel matching Vol VI `{A, B}` / Baez--Fong (2013):
    state `1` (`|0⟩`) drains at rate `1` to `0` (`|-⟩`) and rate `1` to `2` (`|+⟩`). -/
def drainKernel : Fin 3 → Fin 3 → ℚ :=
  fun i j => if i = 1 ∧ (j = 0 ∨ j = 2) then 1 else 0

/-- Charge observable `Q = diag(-1, 0, 1)` on states `|-⟩, |0⟩, |+⟩`. -/
def chargeObs : Fin 3 → ℚ := ![-1, 0, 1]

/-- Non-faithful stationary distribution `σ = (1/2, 0, 1/2)` with drained middle state `σ 1 = 0`. -/
def drainedStationary : Fin 3 → ℚ := ![(1 : ℚ) / 2, 0, (1 : ℚ) / 2]

/-- **Non-Faithful Transient-Drain Counterexample (Baez--Fong 2013 / Vol VI `{A, B}`):**
    With non-faithful stationary state `σ = (1/2, 0, 1/2)`, `chargeObs` is conserved in the
    mean (`∀ i, L*(Q) i = 0`), YET active transition `1 → 0` violates pathwise invariance
    (`Q 1 ≠ Q 0`) and second-moment conservation fails (`L*(Q^2)(1) = 2 ≠ 0`). -/
theorem nonfaithful_conserved_breaks_invariance :
    IsStationary drainKernel drainedStationary ∧
    (∑ i : Fin 3, drainedStationary i = 1) ∧
    (∀ i : Fin 3, genApply drainKernel chargeObs i = 0) ∧
    (0 < drainKernel 1 0 ∧ chargeObs 1 ≠ chargeObs 0) ∧
    genApply drainKernel (fun k => chargeObs k ^ 2) 1 = 2 := by
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · intro j
    fin_cases j <;> simp [drainKernel, drainedStationary]
  · simp [drainedStationary, Fin.sum_univ_three]
    norm_num
  · intro i
    fin_cases i <;> simp [genApply, drainKernel, chargeObs, Fin.sum_univ_three]
  · constructor
    · simp [drainKernel]
    · simp [chargeObs]
  · simp [genApply, drainKernel, chargeObs, Fin.sum_univ_three]
    norm_num

end DirichletRigidity

/-! ## 4. Early-History Retention Monotonicity & `Prop 29` `r - w` Fate Accounting -/

section RetentionAndFates

/-- Set of ordered initial-state pairs `(x₁, x₂)` distinguished by a channel readout `f`. -/
def distinguishablePairs {n : Nat} {Y : Type*} [DecidableEq Y]
    (f : Fin n → Y) : Finset (Fin n × Fin n) :=
  Finset.univ.filter (fun p => f p.1 ≠ f p.2)

/-- **Data-Processing Monotonicity of Early-History Distinguishability:**
    Post-processing a readout `f` by any coarse-graining channel `g` can never increase
    the number of distinguishable initial-history pairs. -/
theorem retention_mono_under_postprocessing {n : Nat} {Y Z : Type*}
    [DecidableEq Y] [DecidableEq Z] (f : Fin n → Y) (g : Y → Z) :
    (distinguishablePairs (g ∘ f)).card ≤ (distinguishablePairs f).card := by
  apply Finset.card_le_card
  intro p hp
  simp only [distinguishablePairs, Finset.mem_filter, Finset.mem_univ, true_and,
    Function.comp_apply] at hp ⊢
  intro hEq
  exact hp (congrArg g hEq)

/-- **Lossless vs. Lossy Invariant Migration Criterion:**
    Post-processing preserves all early-history distinctions iff `g` is injective on the
    reachable readout image of `f`. -/
theorem retention_eq_iff_injOn_image {n : Nat} {Y Z : Type*}
    [DecidableEq Y] [DecidableEq Z] (f : Fin n → Y) (g : Y → Z) :
    (distinguishablePairs (g ∘ f)).card = (distinguishablePairs f).card ↔
      ∀ x₁ x₂ : Fin n, f x₁ ≠ f x₂ → g (f x₁) ≠ g (f x₂) := by
  have hSub : distinguishablePairs (g ∘ f) ⊆ distinguishablePairs f := by
    intro p hp
    simp only [distinguishablePairs, Finset.mem_filter, Finset.mem_univ, true_and,
      Function.comp_apply] at hp ⊢
    intro hEq
    exact hp (congrArg g hEq)
  constructor
  · intro hCard x₁ x₂ hNe
    have hSetEq : distinguishablePairs (g ∘ f) = distinguishablePairs f :=
      Finset.eq_of_subset_of_card_le hSub (le_of_eq hCard.symm)
    have hMem : (x₁, x₂) ∈ distinguishablePairs f := by
      simp [distinguishablePairs, hNe]
    rw [← hSetEq] at hMem
    simpa [distinguishablePairs] using hMem
  · intro hInj
    have hSetEq : distinguishablePairs (g ∘ f) = distinguishablePairs f := by
      apply Finset.Subset.antisymm hSub
      intro p hp
      simp only [distinguishablePairs, Finset.mem_filter, Finset.mem_univ, true_and,
        Function.comp_apply] at hp ⊢
      exact hInj p.1 p.2 hp
    rw [hSetEq]

/-- Pathwise-conserved observable predicate: constant across every active transition `W i j > 0`. -/
def IsPathwiseInvariant {n : Nat} (W : Fin n → Fin n → ℚ) (Q : Fin n → ℚ) : Prop :=
  ∀ i j : Fin n, 0 < W i j → Q i = Q j

/-- Mean-conserved (harmonic) observable predicate: `L*(Q) = 0` everywhere. -/
def IsMeanConserved {n : Nat} (W : Fin n → Fin n → ℚ) (Q : Fin n → ℚ) : Prop :=
  ∀ i : Fin n, genApply W Q i = 0

/-- Every pathwise-conserved observable is automatically mean-conserved (for nonnegative `W`). -/
theorem pathwiseInvariant_implies_meanConserved {n : Nat} (W : Fin n → Fin n → ℚ)
    (hW : ∀ i j, 0 ≤ W i j) (Q : Fin n → ℚ) (hPath : IsPathwiseInvariant W Q) :
    IsMeanConserved W Q := by
  intro i
  simp only [genApply]
  refine Finset.sum_eq_zero (fun j _ => ?_)
  by_cases hPos : 0 < W i j
  · rw [hPath i j hPos, sub_self, mul_zero]
  · have hZero : W i j = 0 := le_antisymm (not_lt.mp hPos) (hW i j)
    rw [hZero, zero_mul]

/-- The `ℚ`-vector subspace of pathwise-conserved observables (dimension `w`). -/
def pathInvSubmodule {n : Nat} (W : Fin n → Fin n → ℚ) : Submodule ℚ (Fin n → ℚ) where
  carrier := { Q | IsPathwiseInvariant W Q }
  zero_mem' := fun _ _ _ => rfl
  add_mem' := by
    intro a b ha hb i j hPos
    simp [ha i j hPos, hb i j hPos]
  smul_mem' := by
    intro c a ha i j hPos
    simp [ha i j hPos]

/-- The `ℚ`-vector subspace of mean-conserved (harmonic) observables (dimension `r`). -/
def meanInvSubmodule {n : Nat} (W : Fin n → Fin n → ℚ) : Submodule ℚ (Fin n → ℚ) where
  carrier := { Q | IsMeanConserved W Q }
  zero_mem' := fun i => by simp [genApply]
  add_mem' := by
    intro a b ha hb i
    have hAdd : genApply W (a + b) i = genApply W a i + genApply W b i := by
      simp only [genApply, Pi.add_apply, ← Finset.sum_add_distrib]
      refine Finset.sum_congr rfl (fun j _ => by ring)
    rw [hAdd, ha i, hb i, add_zero]
  smul_mem' := by
    intro c a ha i
    have hSmul : genApply W (c • a) i = c * genApply W a i := by
      simp only [genApply, Pi.smul_apply, smul_eq_mul, Finset.mul_sum]
      refine Finset.sum_congr rfl (fun j _ => by ring)
    rw [hSmul, ha i, mul_zero]

/-- **`Prop 29` Subspace Inclusion (`w ≤ r`):** pathwise invariants form a linear subspace
    of mean-conserved invariants. -/
theorem pathInv_le_meanInv {n : Nat} (W : Fin n → Fin n → ℚ) (hW : ∀ i j, 0 ≤ W i j) :
    pathInvSubmodule W ≤ meanInvSubmodule W :=
  fun Q hQ => pathwiseInvariant_implies_meanConserved W hW Q hQ

/-- **`Prop 29` Faithful Fate-Surplus Collapse (`r - w = 0`):**
    Under a faithful stationary state `σ > 0`, mean-conserved and pathwise-conserved
    subspaces coincide identically, forcing zero fate surplus `r - w = 0`. -/
theorem faithful_fate_surplus_zero {n : Nat} (W : Fin n → Fin n → ℚ) (σ : Fin n → ℚ)
    (hW : ∀ i j, 0 ≤ W i j) (hStat : IsStationary W σ) (hFaith : ∀ i, 0 < σ i) :
    pathInvSubmodule W = meanInvSubmodule W ∧
    Module.finrank ℚ (meanInvSubmodule W) - Module.finrank ℚ (pathInvSubmodule W) = 0 := by
  have hEq : pathInvSubmodule W = meanInvSubmodule W := by
    apply le_antisymm (pathInv_le_meanInv W hW)
    intro Q hQ
    exact faithful_conserved_forces_pathwise_invariance W σ Q hW hStat hFaith hQ
  exact ⟨hEq, by rw [hEq, Nat.sub_self]⟩

/-- **`Prop 29` Strict Positive Fate Surplus Witness (`r - w > 0`):**
    On the 3-state symmetric drain `drainKernel`, `chargeObs` is mean-conserved yet not
    pathwise-conserved, strictly separating `pathInvSubmodule` from `meanInvSubmodule`
    and proving `finrank (pathInvSubmodule) < finrank (meanInvSubmodule)` (`r > w`). -/
theorem drain_has_positive_fate_surplus :
    Module.finrank ℚ (pathInvSubmodule drainKernel) <
      Module.finrank ℚ (meanInvSubmodule drainKernel) := by
  have hW : ∀ i j : Fin 3, 0 ≤ drainKernel i j := by
    intro i j
    fin_cases i <;> fin_cases j <;> simp [drainKernel]
  have hLe : pathInvSubmodule drainKernel ≤ meanInvSubmodule drainKernel :=
    pathInv_le_meanInv drainKernel hW
  have hLt : pathInvSubmodule drainKernel < meanInvSubmodule drainKernel := by
    refine lt_of_le_of_ne hLe ?_
    intro hEq
    have hMem : chargeObs ∈ meanInvSubmodule drainKernel :=
      nonfaithful_conserved_breaks_invariance.2.2.1
    rw [← hEq] at hMem
    have hContra := hMem 1 0 nonfaithful_conserved_breaks_invariance.2.2.2.1.1
    exact nonfaithful_conserved_breaks_invariance.2.2.2.1.2 hContra
  exact Submodule.finrank_lt_finrank_of_lt hLt

/-- **Exact Three-Way Invariant Migration Fate Accounting:**
    For any finite observable catalog `Obs` under an opening kernel `W`, observables
    partition disjointly into pathwise-preserved (`w`-type), mean-only migrated fate
    (`r - w`-type), and destroyed observables, with exact cardinality conservation. -/
theorem migration_fate_accounting {n : Nat} {α : Type*} [DecidableEq α]
    (W : Fin n → Fin n → ℚ) (hW : ∀ i j, 0 ≤ W i j)
    (obsMap : α → (Fin n → ℚ)) (Obs : Finset α)
    [DecidablePred fun a => IsPathwiseInvariant W (obsMap a)]
    [DecidablePred fun a => IsMeanConserved W (obsMap a)] :
    (Obs.filter fun a => IsPathwiseInvariant W (obsMap a)).card +
    (Obs.filter fun a => IsMeanConserved W (obsMap a) ∧ ¬ IsPathwiseInvariant W (obsMap a)).card +
    (Obs.filter fun a => ¬ IsMeanConserved W (obsMap a)).card = Obs.card := by
  have h1 :
      (Obs.filter fun a => IsPathwiseInvariant W (obsMap a)).card +
      (Obs.filter fun a => IsMeanConserved W (obsMap a) ∧ ¬ IsPathwiseInvariant W (obsMap a)).card =
      (Obs.filter fun a => IsMeanConserved W (obsMap a)).card := by
    rw [← Finset.card_union_of_disjoint]
    · congr 1
      ext a
      simp only [Finset.mem_union, Finset.mem_filter]
      constructor
      · rintro (⟨ha, hP⟩ | ⟨ha, hM, _⟩)
        · exact ⟨ha, pathwiseInvariant_implies_meanConserved W hW (obsMap a) hP⟩
        · exact ⟨ha, hM⟩
      · rintro ⟨ha, hM⟩
        by_cases hP : IsPathwiseInvariant W (obsMap a)
        · exact Or.inl ⟨ha, hP⟩
        · exact Or.inr ⟨ha, hM, hP⟩
    · rw [Finset.disjoint_filter]
      intro a _ hP hNotP
      exact hNotP.2 hP
  rw [h1]
  rw [← Finset.card_union_of_disjoint]
  · congr 1
    ext a
    simp only [Finset.mem_union, Finset.mem_filter]
    constructor
    · rintro (⟨ha, _⟩ | ⟨ha, _⟩) <;> exact ha
    · intro ha
      by_cases hM : IsMeanConserved W (obsMap a)
      · exact Or.inl ⟨ha, hM⟩
      · exact Or.inr ⟨ha, hM⟩
  · rw [Finset.disjoint_filter]
    intro a _ hM hNotM
    exact hNotM hM

end RetentionAndFates

/-! ## 5. Deepening: Galois Closure Homomorphisms, Dark-Subspace Blowup, and Retention Dichotomy -/

section DeepeningMonograph

/-- Exact 3-element `Fintype` instance on `ClosureRegime = {C, B, O}`. -/
instance : Fintype ClosureRegime where
  elems := {.C, .B, .O}
  complete := fun x => by cases x <;> simp

/-- **Horn Galois Closure Operator:** maps any profile `x ∈ {C, B, O}^n` to the least
    Horn-feasible upper bound `y ≥ x` satisfying every rule in `R`. -/
noncomputable def hornClosure {n : Nat} (R : Set (HornRule n))
    (x : ClosureProfile n) : ClosureProfile n := by
  classical
  exact (Finset.univ.filter (fun y : ClosureProfile n => x ≤ y ∧ SatisfiesFamily R y)).inf'
    ⟨⊤, by simp [le_top, hornSatisfies_top]⟩ id

/-- **Galois Adjunction of Single-Antecedent Horn Closure (`Thm 29`):**
    `hornClosure R x` satisfies `R`, dominates `x`, and is the exact left adjoint to the
    inclusion of the Horn sublattice `F(R)` into `{C, B, O}^n`. -/
theorem hornClosure_galois_adjunction {n : Nat} (R : Set (HornRule n))
    (x : ClosureProfile n) :
    SatisfiesFamily R (hornClosure R x) ∧
    x ≤ hornClosure R x ∧
    ∀ y : ClosureProfile n, SatisfiesFamily R y → (hornClosure R x ≤ y ↔ x ≤ y) := by
  classical
  let S : Finset (ClosureProfile n) :=
    Finset.univ.filter (fun y : ClosureProfile n => x ≤ y ∧ SatisfiesFamily R y)
  have hne : S.Nonempty := ⟨⊤, by simp [S, le_top, hornSatisfies_top]⟩
  have hDef : hornClosure R x = S.inf' hne id := by
    unfold hornClosure
    rfl
  have hSat : SatisfiesFamily R (hornClosure R x) := by
    rw [hDef]
    refine hornClosed_finset_inf' R S hne (fun y hy => ?_)
    exact (Finset.mem_filter.mp hy).2.2
  have hExt : x ≤ hornClosure R x := by
    rw [hDef]
    refine Finset.le_inf' hne id (fun y hy => ?_)
    exact (Finset.mem_filter.mp hy).2.1
  refine ⟨hSat, hExt, ?_⟩
  intro y hy
  constructor
  · intro hle
    exact le_trans hExt hle
  · intro hxy
    rw [hDef]
    have hyMem : y ∈ S := by
      simp [S, hxy, hy]
    exact Finset.inf'_le id hyMem

/-- **Monotonicity and Idempotence of Horn Closure (`Thm 30`):**
    `hornClosure R` is an order-preserving, idempotent closure operator on `{C, B, O}^n`. -/
theorem hornClosure_mono_and_idempotent {n : Nat} (R : Set (HornRule n)) :
    (∀ x y : ClosureProfile n, x ≤ y → hornClosure R x ≤ hornClosure R y) ∧
    (∀ x : ClosureProfile n, hornClosure R (hornClosure R x) = hornClosure R x) := by
  constructor
  · intro x y hxy
    have hy := hornClosure_galois_adjunction R y
    have hx := hornClosure_galois_adjunction R x
    exact (hx.2.2 (hornClosure R y) hy.1).mpr (le_trans hxy hy.2.1)
  · intro x
    have hx := hornClosure_galois_adjunction R x
    have hcx := hornClosure_galois_adjunction R (hornClosure R x)
    exact le_antisymm ((hcx.2.2 (hornClosure R x) hx.1).mpr le_rfl) hcx.2.1

/-- **Join-Homomorphism Property of Single-Antecedent Horn Closure (`Thm 31`):**
    Because single-antecedent Horn sublattices are closed under joins as well as meets,
    `hornClosure R` preserves pairwise joins identically:
    `hornClosure R (x ⊔ y) = hornClosure R x ⊔ hornClosure R y`. -/
theorem hornClosure_preserves_sup {n : Nat} (R : Set (HornRule n))
    (x y : ClosureProfile n) :
    hornClosure R (x ⊔ y) = hornClosure R x ⊔ hornClosure R y := by
  have hx := hornClosure_galois_adjunction R x
  have hy := hornClosure_galois_adjunction R y
  have hxy := hornClosure_galois_adjunction R (x ⊔ y)
  have hMono := (hornClosure_mono_and_idempotent R).1
  apply le_antisymm
  · have hSatJoin : SatisfiesFamily R (hornClosure R x ⊔ hornClosure R y) :=
      hornClosed_sup R hx.1 hy.1
    have hLeJoin : x ⊔ y ≤ hornClosure R x ⊔ hornClosure R y :=
      sup_le_sup hx.2.1 hy.2.1
    exact (hxy.2.2 _ hSatJoin).mpr hLeJoin
  · exact sup_le (hMono x (x ⊔ y) le_sup_left) (hMono y (x ⊔ y) le_sup_right)

/-- **Multi-Antecedent Horn Obstruction (`Thm 32`):**
    A two-antecedent monotone Horn rule `(B ≤ x 0 ∧ B ≤ x 1 → O ≤ x 2)` remains closed
    under pairwise meets (forming a Moore closure system) yet breaks join-closure, sharply
    separating single-antecedent Horn sublattices from general multi-antecedent Horn rules. -/
theorem multiAntecedent_horn_breaks_joinClosure :
    let P : FiveAxisProfile → Prop :=
      fun x => (ClosureRegime.B ≤ x 0 ∧ ClosureRegime.B ≤ x 1) → ClosureRegime.O ≤ x 2
    (∀ x y : FiveAxisProfile, P x → P y → P (x ⊓ y)) ∧
    (∃ x y : FiveAxisProfile, P x ∧ P y ∧ ¬ P (x ⊔ y)) := by
  intro P
  constructor
  · intro x y hx hy hAnt
    have hx0 : ClosureRegime.B ≤ x 0 := le_trans hAnt.1 (inf_le_left : (x ⊓ y) 0 ≤ x 0)
    have hx1 : ClosureRegime.B ≤ x 1 := le_trans hAnt.2 (inf_le_left : (x ⊓ y) 1 ≤ x 1)
    have hy0 : ClosureRegime.B ≤ y 0 := le_trans hAnt.1 (inf_le_right : (x ⊓ y) 0 ≤ y 0)
    have hy1 : ClosureRegime.B ≤ y 1 := le_trans hAnt.2 (inf_le_right : (x ⊓ y) 1 ≤ y 1)
    exact le_inf (hx ⟨hx0, hx1⟩) (hy ⟨hy0, hy1⟩)
  · let x : FiveAxisProfile := ![.B, .C, .C, .C, .C]
    let y : FiveAxisProfile := ![.C, .B, .C, .C, .C]
    refine ⟨x, y, ?_, ?_, ?_⟩
    · intro hAnt
      have h1 := hAnt.2
      change ClosureRegime.toNat .B ≤ ClosureRegime.toNat (x 1) at h1
      simp [x, ClosureRegime.toNat] at h1
    · intro hAnt
      have h0 := hAnt.1
      change ClosureRegime.toNat .B ≤ ClosureRegime.toNat (y 0) at h0
      simp [y, ClosureRegime.toNat] at h0
    · intro hJoin
      have h0 : ClosureRegime.B ≤ (x ⊔ y) 0 := by
        have hEq : (x ⊔ y) 0 = ClosureRegime.B := rfl
        rw [hEq]
      have h1 : ClosureRegime.B ≤ (x ⊔ y) 1 := by
        have hEq : (x ⊔ y) 1 = ClosureRegime.B := rfl
        rw [hEq]
      have h2 := hJoin ⟨h0, h1⟩
      have hEq2 : (x ⊔ y) 2 = ClosureRegime.C := rfl
      rw [hEq2] at h2
      change ClosureRegime.toNat .O ≤ ClosureRegime.toNat .C at h2
      simp [ClosureRegime.toNat] at h2

/-- **Monotonicity of the Faithful Rigidity Constant in `m` (`Thm 33`):**
    Raising the stationary faithfulness floor `0 < m₁ ≤ m₂` monotonically tightens the
    commutator upper bound `(2 / m) * qBound * eBound`, with strict tightening whenever
    `m₁ < m₂` and `qBound, eBound > 0`. -/
theorem dirichlet_rigidity_monotone_in_floor (m₁ m₂ qBound eBound : ℚ)
    (hm₁ : 0 < m₁) (hm₁₂ : m₁ ≤ m₂) (hq : 0 ≤ qBound) (he : 0 ≤ eBound) :
    (2 / m₂) * qBound * eBound ≤ (2 / m₁) * qBound * eBound ∧
    (m₁ < m₂ → 0 < qBound → 0 < eBound →
      (2 / m₂) * qBound * eBound < (2 / m₁) * qBound * eBound) := by
  have hm₂ : 0 < m₂ := lt_of_lt_of_le hm₁ hm₁₂
  constructor
  · have hDiv : 2 / m₂ ≤ 2 / m₁ :=
      div_le_div_of_nonneg_left (by norm_num) hm₁ hm₁₂
    have hProd : 0 ≤ qBound * eBound := mul_nonneg hq he
    have hStep : (2 / m₂) * (qBound * eBound) ≤ (2 / m₁) * (qBound * eBound) :=
      mul_le_mul_of_nonneg_right hDiv hProd
    linarith
  · intro hLt hqPos hePos
    have hDivLt : 2 / m₂ < 2 / m₁ := by
      rw [div_lt_div_iff₀ hm₂ hm₁]
      linarith
    have hProdPos : 0 < qBound * eBound := mul_pos hqPos hePos
    have hStep : (2 / m₂) * (qBound * eBound) < (2 / m₁) * (qBound * eBound) :=
      mul_lt_mul_of_pos_right hDivLt hProdPos
    linarith

/-- Scaled 3-state non-faithful dark-subspace drain kernel with symmetric drain rate `g`. -/
def scaledDrainKernel (g : ℚ) : Fin 3 → Fin 3 → ℚ :=
  fun i j => if i = 1 ∧ (j = 0 ∨ j = 2) then g else 0

/-- **Unbounded Dark-Subspace Commutator Witness at Exact Zero Mean Drift (`Thm 34`):**
    When faithfulness fails (`σ 1 = 0`), for every target threshold `M : ℚ` there exists a
    nonnegative transition kernel `W` admitting `drainedStationary` such that `chargeObs`
    is exactly mean-conserved everywhere (`L*(Q) = 0`) while its unweighted Dirichlet
    commutator energy strictly exceeds `M`. -/
theorem dark_subspace_unbounded_commutator_at_zero_drift (M : ℚ) :
    ∃ W : Fin 3 → Fin 3 → ℚ,
      (∀ i j, 0 ≤ W i j) ∧
      IsStationary W drainedStationary ∧
      (∑ i : Fin 3, drainedStationary i = 1) ∧
      drainedStationary 1 = 0 ∧
      (∀ i : Fin 3, genApply W chargeObs i = 0) ∧
      M < ∑ i : Fin 3, ∑ j : Fin 3, W i j * (chargeObs i - chargeObs j) ^ 2 := by
  let g : ℚ := max 1 (M + 1)
  have hgPos : 0 < g := lt_of_lt_of_le zero_lt_one (le_max_left 1 (M + 1))
  have hgNonneg : 0 ≤ g := le_of_lt hgPos
  have hMlt : M < 2 * g := by
    have h1 : 1 ≤ g := le_max_left 1 (M + 1)
    have h2 : M + 1 ≤ g := le_max_right 1 (M + 1)
    linarith
  refine ⟨scaledDrainKernel g, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro i j
    fin_cases i <;> fin_cases j <;> simp [scaledDrainKernel, hgNonneg]
  · intro j
    fin_cases j <;> simp [scaledDrainKernel, drainedStationary]
  · simp [drainedStationary, Fin.sum_univ_three]
    norm_num
  · simp [drainedStationary]
  · intro i
    fin_cases i <;> simp [genApply, scaledDrainKernel, chargeObs, Fin.sum_univ_three]
  · have hEval :
        ∑ i : Fin 3, ∑ j : Fin 3,
          scaledDrainKernel g i j * (chargeObs i - chargeObs j) ^ 2 = 2 * g := by
      simp [scaledDrainKernel, chargeObs, Fin.sum_univ_three]
      ring
    rw [hEval]
    exact hMlt

/-- Exact `ε`-return faithful-to-dark-subspace homotopy kernel on `Fin 3`. -/
def homotopyKernel (ε : ℚ) : Fin 3 → Fin 3 → ℚ :=
  fun i j =>
    if i = 1 ∧ (j = 0 ∨ j = 2) then 1
    else if (i = 0 ∨ i = 2) ∧ j = 1 then ε
    else 0

/-- Exact stationary distribution `σ_ε = (1/(2+ε), ε/(2+ε), 1/(2+ε))` of `homotopyKernel ε`. -/
def homotopyStationary (ε : ℚ) : Fin 3 → ℚ :=
  ![1 / (2 + ε), ε / (2 + ε), 1 / (2 + ε)]

/-- **Exact Rational `ε → 0⁺` Inverse-Floor Blowup Homotopy (`Thm 35`):**
    Along the faithful-to-drainage homotopy `homotopyKernel ε` (`ε > 0`), the stationary
    floor is `m(ε) = ε / (2 + ε) > 0`, mean drift equals `(ε, 0, -ε)`, unweighted Dirichlet
    commutator energy equals `2 + 2ε`, the weighted rigidity tightness ratio equals
    `(1 + ε) / (2 + ε)` (converging to `1/2` as `ε → 0⁺`), and the unweighted
    commutator-to-drift ratio blows up exactly as `2 / ε + 2 = Θ(1 / m)`. -/
theorem homotopy_inverse_floor_blowup (ε : ℚ) (hε : 0 < ε) :
    IsStationary (homotopyKernel ε) (homotopyStationary ε) ∧
    (∑ i : Fin 3, homotopyStationary ε i = 1) ∧
    (∀ i : Fin 3, 0 < homotopyStationary ε i) ∧
    (genApply (homotopyKernel ε) chargeObs 0 = ε ∧
     genApply (homotopyKernel ε) chargeObs 1 = 0 ∧
     genApply (homotopyKernel ε) chargeObs 2 = -ε) ∧
    (∑ i : Fin 3, ∑ j : Fin 3,
        homotopyKernel ε i j * (chargeObs i - chargeObs j) ^ 2 = 2 + 2 * ε) ∧
    (homotopyStationary ε 1 *
        (∑ i : Fin 3, ∑ j : Fin 3,
          homotopyKernel ε i j * (chargeObs i - chargeObs j) ^ 2) / (2 * ε)
      = (1 + ε) / (2 + ε)) ∧
    ((∑ i : Fin 3, ∑ j : Fin 3,
        homotopyKernel ε i j * (chargeObs i - chargeObs j) ^ 2) / ε
      = 2 / ε + 2) := by
  have hDenPos : 0 < 2 + ε := by linarith
  have hDenNe : 2 + ε ≠ 0 := ne_of_gt hDenPos
  have hEpsNe : ε ≠ 0 := ne_of_gt hε
  have hComm :
      ∑ i : Fin 3, ∑ j : Fin 3,
        homotopyKernel ε i j * (chargeObs i - chargeObs j) ^ 2 = 2 + 2 * ε := by
    simp [homotopyKernel, chargeObs, Fin.sum_univ_three]
    ring
  refine ⟨?_, ?_, ?_, ?_, hComm, ?_, ?_⟩
  · intro j
    fin_cases j <;> rw [Fin.sum_univ_three, Fin.sum_univ_three] <;>
      simp [homotopyKernel, homotopyStationary] <;>
      field_simp [hDenNe]
  · simp [homotopyStationary, Fin.sum_univ_three]
    field_simp [hDenNe]
    ring
  · intro i
    fin_cases i
    · simp [homotopyStationary]
      exact hDenPos
    · simp [homotopyStationary]
      exact div_pos hε hDenPos
    · simp [homotopyStationary]
      exact hDenPos
  · refine ⟨?_, ?_, ?_⟩
    · simp [genApply, homotopyKernel, chargeObs]
    · simp [genApply, homotopyKernel, chargeObs, Fin.sum_univ_three]
    · simp [genApply, homotopyKernel, chargeObs]
  · rw [hComm]
    have hSig1 : homotopyStationary ε 1 = ε / (2 + ε) := rfl
    rw [hSig1]
    field_simp [hDenNe, hEpsNe]
  · rw [hComm]
    field_simp [hEpsNe]

/-- **Bijective Retention Invariance vs. Strict Coarse-Graining Contraction (`Thm 36`):**
    (1) Any reversible permutation `π : Equiv.Perm (Fin n)` preserves exact maximum
    early-history distinguishability `n * (n - 1)` for all horizons `t : Nat` (formalizing
    the reversible-bijection adverse control).
    (2) Any coarse-graining `g` that collides even one reachable pair `(f x₁, f x₂)` strictly
    contracts distinguishable pairs by at least `2`. -/
theorem retention_bijection_invariance_and_strict_contraction
    {n : Nat} {Y Z : Type*} [DecidableEq Y] [DecidableEq Z] :
    (∀ (π : Equiv.Perm (Fin n)) (t : Nat),
      (distinguishablePairs (π^[t])).card = n * (n - 1)) ∧
    (∀ (f : Fin n → Y) (g : Y → Z),
      (∃ x₁ x₂ : Fin n, f x₁ ≠ f x₂ ∧ g (f x₁) = g (f x₂)) →
      (distinguishablePairs (g ∘ f)).card + 2 ≤ (distinguishablePairs f).card) := by
  constructor
  · intro π t
    have hInj : Function.Injective (π^[t]) := π.injective.iterate t
    have hSet : distinguishablePairs (π^[t]) = (Finset.univ : Finset (Fin n)).offDiag := by
      ext p
      simp only [distinguishablePairs, Finset.mem_filter, Finset.mem_univ, true_and,
        Finset.mem_offDiag]
      exact ⟨fun h hEq => h (congrArg _ hEq), fun h hEq => h (hInj hEq)⟩
    rw [hSet, Finset.offDiag_card, Finset.card_univ, Fintype.card_fin]
    cases n with
    | zero => simp
    | succ m =>
        simp only [Nat.add_sub_cancel]
        ring_nf
        omega
  · intro f g ⟨x₁, x₂, hNe, hColl⟩
    have hxNe : x₁ ≠ x₂ := fun h => hNe (congrArg f h)
    let lost : Finset (Fin n × Fin n) := {(x₁, x₂), (x₂, x₁)}
    have hPairNe : (x₁, x₂) ≠ (x₂, x₁) := by
      intro h
      exact hxNe (congrArg Prod.fst h)
    have hLostCard : lost.card = 2 := Finset.card_pair hPairNe
    have hSub1 : distinguishablePairs (g ∘ f) ⊆ distinguishablePairs f := by
      intro p hp
      simp only [distinguishablePairs, Finset.mem_filter, Finset.mem_univ, true_and,
        Function.comp_apply] at hp ⊢
      intro hEq
      exact hp (congrArg g hEq)
    have hSub2 : lost ⊆ distinguishablePairs f := by
      intro p hp
      simp only [lost, Finset.mem_insert, Finset.mem_singleton] at hp
      rcases hp with rfl | rfl
      · simp [distinguishablePairs, hNe]
      · simp [distinguishablePairs, Ne.symm hNe]
    have hDisj : Disjoint (distinguishablePairs (g ∘ f)) lost := by
      rw [Finset.disjoint_right]
      intro p hp hIn
      simp only [lost, Finset.mem_insert, Finset.mem_singleton] at hp
      simp only [distinguishablePairs, Finset.mem_filter, Finset.mem_univ, true_and,
        Function.comp_apply] at hIn
      rcases hp with rfl | rfl
      · exact hIn hColl
      · exact hIn hColl.symm
    have hUnionSub : distinguishablePairs (g ∘ f) ∪ lost ⊆ distinguishablePairs f :=
      Finset.union_subset hSub1 hSub2
    have hCardLe := Finset.card_le_card hUnionSub
    rw [Finset.card_union_of_disjoint hDisj, hLostCard] at hCardLe
    exact hCardLe

end DeepeningMonograph

/-! ## Phase VI Closure: 5-State Faithful Markov Counterexample Refuting the `5/6` Odd-Dimension Ceiling -/

section PhaseVIOddDimFiveCounterexample

/-- Stationary distribution `π = (97/200, 1/100, 1/100, 1/100, 97/200)` on `Fin 5`
    from Report B (`p02_gap.py` / `p02_parity.py`, parameters `δ = 1/10`, `m = 1/100`). -/
def counterexample5Pi : Fin 5 → ℚ :=
  ![(97 : ℚ) / 200, (1 : ℚ) / 100, (1 : ℚ) / 100, (1 : ℚ) / 100, (97 : ℚ) / 200]

/-- Bounded observable `Q = (-1, -9/10, 0, 9/10, 1)` on `Fin 5` (`|Q i| ≤ 1`). -/
def counterexample5Q : Fin 5 → ℚ :=
  ![-1, -((9 : ℚ) / 10), 0, (9 : ℚ) / 10, 1]

/-- 5-state continuous-time Markov / diagonal-GKSL jump rate matrix `W_η` parametrized by
    the middle-state coupling `η ≥ 0` (`η = 0` yields exact ratio `369/400 = 0.9225`;
    `η = 1/1000` makes the 5-state chain strictly irreducible while remaining `> 369/400 > 5/6`). -/
def counterexample5W (eta : ℚ) (i j : Fin 5) : ℚ :=
  match i.val, j.val with
  | 0, 1 => 10
  | 4, 3 => 10
  | 1, 0 => (1843 : ℚ) / 4
  | 1, 4 => (97 : ℚ) / 4
  | 3, 4 => (1843 : ℚ) / 4
  | 3, 0 => (97 : ℚ) / 4
  | 2, 1 => eta
  | 1, 2 => eta
  | 2, 3 => eta
  | 3, 2 => eta
  | _, _ => 0

/-- Dimensionless Dirichlet rigidity / persistence ratio
    `Θ(W, Q, m, qBound, eBound) = (m * ∑ i j, W i j * (Q i - Q j)^2) / (2 * qBound * eBound)`. -/
def dirichletRigidityRatio {n : Nat} (W : Fin n → Fin n → ℚ) (Q : Fin n → ℚ)
    (m qBound eBound : ℚ) : ℚ :=
  (m * ∑ i : Fin n, ∑ j : Fin n, W i j * (Q i - Q j) ^ 2) / (2 * qBound * eBound)

/-- **Phase VI Closure Theorem (`odd_dim_five_exceeds_five_sixths`):**
    Closes the §5 false odd-dimension parity-gap conjecture in P02 (Report B, P02-1):
    There exists an explicit 5-state faithful stationary Markov generator
    (`counterexample5W`, with stationary distribution `π = counterexample5Pi`,
    `∀ i, 1/100 ≤ π i`, `∑ i, π i = 1`, and bounded observable `|Q i| ≤ 1`, `|L*(Q) i| ≤ 1`):
    (1) At `η = 0`, its exact rigidity ratio equals `369/400 = 0.9225`, strictly exceeding
        both `9/10` and the conjectured odd-dimension ceiling `5/6`;
    (2) At `η = 1/1000`, the generator is strictly irreducible (every adjacent pair
        `0 ↔ 1 ↔ 2 ↔ 3 ↔ 4` has positive transition rate in both directions), remains
        stationary for the exact same faithful `π` with `|L*(Q) i| ≤ 1`, and achieves a
        rigidity ratio strictly exceeding `369/400 > 9/10 > 5/6` while obeying the global
        upper bound `≤ 1` of `dirichlet_rigidity_bound`. -/
theorem odd_dim_five_exceeds_five_sixths :
    (∀ i : Fin 5, (0 : ℚ) < counterexample5Pi i ∧ (1 : ℚ) / 100 ≤ counterexample5Pi i) ∧
    (∑ i : Fin 5, counterexample5Pi i = 1) ∧
    (∀ i : Fin 5, |counterexample5Q i| ≤ 1) ∧
    (∀ eta : ℚ, 0 ≤ eta → ∀ i j : Fin 5, 0 ≤ counterexample5W eta i j) ∧
    (∀ eta : ℚ, IsStationary (counterexample5W eta) counterexample5Pi) ∧
    (∀ i : Fin 5, |genApply (counterexample5W 0) counterexample5Q i| ≤ 1) ∧
    (dirichletRigidityRatio (counterexample5W 0) counterexample5Q ((1 : ℚ) / 100) 1 1 =
      (369 : ℚ) / 400 ∧
     (5 : ℚ) / 6 < (369 : ℚ) / 400 ∧
     (9 : ℚ) / 10 < (369 : ℚ) / 400) ∧
    (∀ i : Fin 5, |genApply (counterexample5W ((1 : ℚ) / 1000)) counterexample5Q i| ≤ 1) ∧
    ((369 : ℚ) / 400 <
        dirichletRigidityRatio (counterexample5W ((1 : ℚ) / 1000)) counterexample5Q
          ((1 : ℚ) / 100) 1 1 ∧
     dirichletRigidityRatio (counterexample5W ((1 : ℚ) / 1000)) counterexample5Q
          ((1 : ℚ) / 100) 1 1 ≤ 1 ∧
     0 < counterexample5W ((1 : ℚ) / 1000) 0 1 ∧
     0 < counterexample5W ((1 : ℚ) / 1000) 1 0 ∧
     0 < counterexample5W ((1 : ℚ) / 1000) 1 2 ∧
     0 < counterexample5W ((1 : ℚ) / 1000) 2 1 ∧
     0 < counterexample5W ((1 : ℚ) / 1000) 2 3 ∧
     0 < counterexample5W ((1 : ℚ) / 1000) 3 2 ∧
     0 < counterexample5W ((1 : ℚ) / 1000) 3 4 ∧
     0 < counterexample5W ((1 : ℚ) / 1000) 4 3) := by
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro i
    fin_cases i <;> norm_num [counterexample5Pi]
  · simp [Fin.sum_univ_five, counterexample5Pi]
    norm_num
  · intro i
    fin_cases i <;> norm_num [counterexample5Q]
  · intro eta heta i j
    fin_cases i <;> fin_cases j <;> simp [counterexample5W] <;> linarith
  · intro eta j
    fin_cases j <;> simp [Fin.sum_univ_five, counterexample5Pi, counterexample5W] <;> ring
  · intro i
    fin_cases i <;> simp [genApply, Fin.sum_univ_five, counterexample5W, counterexample5Q] <;> norm_num
  · refine ⟨?_, by norm_num, by norm_num⟩
    simp [dirichletRigidityRatio, Fin.sum_univ_five, counterexample5W, counterexample5Q]
    norm_num
  · intro i
    fin_cases i <;> simp [genApply, Fin.sum_univ_five, counterexample5W, counterexample5Q] <;> norm_num
  · refine ⟨?_, ?_, by norm_num [counterexample5W], by norm_num [counterexample5W],
      by norm_num [counterexample5W], by norm_num [counterexample5W],
      by norm_num [counterexample5W], by norm_num [counterexample5W],
      by norm_num [counterexample5W], by norm_num [counterexample5W]⟩
    · simp [dirichletRigidityRatio, Fin.sum_univ_five, counterexample5W, counterexample5Q]
      norm_num
    · simp [dirichletRigidityRatio, Fin.sum_univ_five, counterexample5W, counterexample5Q]
      norm_num

end PhaseVIOddDimFiveCounterexample

end Noetarium.Category.ClosureLattice

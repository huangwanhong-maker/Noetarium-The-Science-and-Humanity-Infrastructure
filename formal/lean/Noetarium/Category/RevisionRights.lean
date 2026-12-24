import Mathlib.Algebra.Group.Subgroup.Lattice
import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Rat.Defs
import Mathlib.Data.ZMod.Basic
import Mathlib.Data.Nat.Fib.Basic
import Mathlib.GroupTheory.SpecificGroups.Dihedral
import Mathlib.GroupTheory.SpecificGroups.Quaternion
import Mathlib.Tactic

/-!
# Noetarium.Category.RevisionRights

Faithful (`F2`) algebraic and graph-theoretic formalization of revision rights,
signed-graph balance, symmetry-induced authority, and cycle-space fault localization
for evolving formal systems (P08; ADR 0225):

1. **Additive / Linear Interface Revision Rights (`Vol VI Thms 1.1--1.2`):**
   Over arbitrary abelian groups `K, U, Z` and homomorphisms `B : K →+ Z`, `C : U →+ Z`,
   separates full compatibility (`z ∈ B.range ⊔ C.range`), frozen-choice compatibility
   (`z - B k₀ ∈ C.range`), dual infeasibility certificates (`ℓ ∘ B = 0 ∧ ℓ ∘ C = 0 ∧ ℓ z ≠ 0`),
   and fixed revision-subgroup adequacy (`R.map B ⊔ C.range = B.range ⊔ C.range`).
2. **Signed-Graph Balance & Odd-Triangle Symmetry-Authority Theorem (`Claude Prop 31`):**
   Proves that a vertex potential enforces even parity around every closed walk, that the
   all-reversal triangle `K₃⁻` admits no vertex potential while any 1-edge revision restores
   balance, and that **no `C₃`-rotation-equivariant rule can select a unique minimal revision**
   (`oddTriangle_no_c3_equivariant_selector`).
3. **Cycle-Space Fault Visibility & 2-Edge-Cut Localization (`Claude Prop 32`):**
   Over arbitrary edge sets and abelian groups `G`, proves that coboundaries have zero closed-walk
   holonomy, that a single-edge fault `δ ≠ 0` is visible on any cycle traversing `e₀` once,
   that edges sharing identical cut/cycle incidence produce **indistinguishable** holonomy on
   every closed walk (`two_edge_cut_indistinguishable`), and that any separating cycle
   distinguishes faults uniquely (`separating_cycle_distinguishes`).
4. **Discrete 2-Complex Cochain Exactness & Hodge Orthogonality (`Hodge2Complex`):**
   Proves `d₁ ∘ d₀ = 0` (`cochain_d1_comp_d0_eq_zero`), discrete integration by parts
   (`cochainDot_coboundary_eq_div`), orthogonality of gradients against divergence-free cochains
   (`hodge_grad_perp_divFree`) and against cocurls (`hodge_grad_perp_cocurl`), and Pythagorean
   three-way conflict energy conservation (`hodge_pythagorean_energy`).
5. **Dedekind--Hamiltonian Order-Symmetry Theorem & `D₄`/`Q₈` Twins (`DedekindCompatibility`):**
   Proves over arbitrary groups that Dedekind normality implies `Stab_L(N) = Stab_R(N)` and
   universal message-alphabet symmetry (`dedekind_profile_eq_iff`), proves the non-normal
   converse witness (`nonnormal_subgroup_breaks_order_symmetry`), and certifies concrete
   Mathlib separation on `QuaternionGroup 2` (`q8_is_nonabelian_dedekind`) versus
   `DihedralGroup 4` (`d4_has_nonnormal_subgroup`).
6. **Checked-Cell Monotonicity, Fibonacci Hijack Law & Frustration Bounds:**
   Proves check-density antitone monotonicity (`checked_cell_ambiguous_antitone_in_f`), exact
   fail-open Fibonacci hijack costs (`fibHijack_eq_fib`, `fibHijack_lt_pow_two`), and
   signed-graph frustration XOR subadditivity plus edge-union superadditivity
   (`violatedCount_append_eq`, `frustration_xor_subadditive`, `frustration_edge_union_superadditive`).
-/

universe u v w

namespace Noetarium.Category.RevisionRights

/-! ## 1. Additive / Linear Interface Revision Rights -/

section LinearInterface

variable {K : Type u} {U : Type v} {Z : Type w}
variable [AddCommGroup K] [AddCommGroup U] [AddCommGroup Z]

/-- Full compatibility with unrestricted revision of `k ∈ K`: `∃ k u, B k + C u = z`. -/
def FullCompatible (B : K →+ Z) (C : U →+ Z) (z : Z) : Prop :=
  ∃ k : K, ∃ u : U, B k + C u = z

/-- Frozen compatibility holding the old choice fixed at `k₀`: `∃ u, B k₀ + C u = z`. -/
def FrozenCompatible (B : K →+ Z) (C : U →+ Z) (k₀ : K) (z : Z) : Prop :=
  ∃ u : U, B k₀ + C u = z

/-- Policy-restricted compatibility permitting revisions strictly inside a subgroup `R ≤ K`. -/
def PolicyCompatible (B : K →+ Z) (C : U →+ Z) (R : AddSubgroup K) (z : Z) : Prop :=
  ∃ k : K, k ∈ R ∧ ∃ u : U, B k + C u = z

/-- **Full Compatibility Characterization:** `Bk + Cu = z` is solvable iff `z ∈ im B ⊔ im C`. -/
theorem fullCompatible_iff_mem_sup (B : K →+ Z) (C : U →+ Z) (z : Z) :
    FullCompatible B C z ↔ z ∈ B.range ⊔ C.range := by
  rw [AddSubgroup.mem_sup]
  constructor
  · rintro ⟨k, u, rfl⟩
    exact ⟨B k, ⟨k, rfl⟩, C u, ⟨u, rfl⟩, rfl⟩
  · rintro ⟨_, ⟨k, rfl⟩, _, ⟨u, rfl⟩, rfl⟩
    exact ⟨k, u, rfl⟩

/-- **Frozen Compatibility Characterization:** with `k₀` frozen, `z` is locally completable iff
    `z - B k₀ ∈ im C`. -/
theorem frozenCompatible_iff_sub_mem (B : K →+ Z) (C : U →+ Z) (k₀ : K) (z : Z) :
    FrozenCompatible B C k₀ z ↔ z - B k₀ ∈ C.range := by
  constructor
  · rintro ⟨u, hu⟩
    refine ⟨u, ?_⟩
    rw [← hu]
    abel
  · rintro ⟨u, hu⟩
    refine ⟨u, ?_⟩
    have h := congrArg (fun x => B k₀ + x) hu
    simpa [add_sub_cancel] using h

/-- **Dual Infeasibility Certificate (`Vol VI Prop 1.1`):** any additive functional `ℓ : Z →+ A`
    annihilating both `B` and `C` with `ℓ z ≠ 0` certifies that no revision can satisfy `z`. -/
theorem dual_certificate_refutes {A : Type*} [AddCommGroup A]
    (B : K →+ Z) (C : U →+ Z) (z : Z) (ℓ : Z →+ A)
    (hB : ∀ k, ℓ (B k) = 0) (hC : ∀ u, ℓ (C u) = 0) (hz : ℓ z ≠ 0) :
    ¬ FullCompatible B C z := by
  rintro ⟨k, u, hku⟩
  apply hz
  rw [← hku, map_add, hB k, hC u, add_zero]

/-- **Revision-Subgroup Adequacy (`Vol VI Thm 1.2` algebraic core):** a preselected revision
    subgroup `R ≤ K` handles every compatible demand iff `R.map B ⊔ C.range = B.range ⊔ C.range`. -/
theorem revision_policy_adequate_iff (B : K →+ Z) (C : U →+ Z) (R : AddSubgroup K) :
    (∀ z, FullCompatible B C z → PolicyCompatible B C R z) ↔
      R.map B ⊔ C.range = B.range ⊔ C.range := by
  constructor
  · intro hAd
    apply le_antisymm
    · exact sup_le (le_sup_of_le_left (AddSubgroup.map_le_range B R)) le_sup_right
    · intro z hz
      have hFull : FullCompatible B C z := (fullCompatible_iff_mem_sup B C z).mpr hz
      rcases hAd z hFull with ⟨k, hkR, u, hku⟩
      rw [AddSubgroup.mem_sup]
      exact ⟨B k, ⟨k, hkR, rfl⟩, C u, ⟨u, rfl⟩, hku⟩
  · intro hEq z hFull
    have hz : z ∈ R.map B ⊔ C.range := by
      rw [hEq]
      exact (fullCompatible_iff_mem_sup B C z).mp hFull
    rw [AddSubgroup.mem_sup] at hz
    rcases hz with ⟨_, ⟨k, hkR, rfl⟩, _, ⟨u, rfl⟩, rfl⟩
    exact ⟨k, hkR, u, rfl⟩

/-- **Recoverable Frozen Failure:** if `B k₁ ∉ im C` while `k₀ = 0`, then demand `z = B k₁` is
    globally compatible yet fails when `k` is frozen at `0`. -/
theorem recoverable_frozen_failure_witness (B : K →+ Z) (C : U →+ Z) (k₁ : K)
    (hNot : B k₁ ∉ C.range) :
    FullCompatible B C (B k₁) ∧ ¬ FrozenCompatible B C 0 (B k₁) := by
  constructor
  · exact ⟨k₁, 0, by simp⟩
  · rw [frozenCompatible_iff_sub_mem]
    simpa using hNot

end LinearInterface

/-! ## 2. Signed-Graph Balance & Odd-Triangle Symmetry-Authority Theorem (`Prop 31`) -/

section SignedTriangle

/-- A signed convention assignment on the 3 edges of a triangle (`0` = edge 0-1, `1` = 1-2, `2` = 2-0),
    where `false` = preserve convention and `true` = reverse convention. -/
abbrev SignedTriangle := Fin 3 → Bool

/-- Cyclic rotation `i ↦ i + 1` acting on vertices and edges of `K₃`. -/
def rot3 (i : Fin 3) : Fin 3 := i + 1

/-- Induced cyclic rotation action on signed triangles. -/
def rotTriangle (s : SignedTriangle) : SignedTriangle := fun e => s (rot3 e)

/-- A vertex convention `pot : Fin 3 → Bool` satisfies edge `e` of `s`. -/
def EdgeSatisfied (s : SignedTriangle) (pot : Fin 3 → Bool) (e : Fin 3) : Prop :=
  xor (pot e) (pot (rot3 e)) = s e

/-- Global balance of a signed triangle: one vertex convention satisfies all 3 edges. -/
def TriangleBalanced (s : SignedTriangle) : Prop :=
  ∃ pot : Fin 3 → Bool, ∀ e : Fin 3, EdgeSatisfied s pot e

/-- The all-reversal odd triangle `K₃⁻`: every seam asks for a convention flip (`true`). -/
def oddTriangle : SignedTriangle := fun _ => true

/-- **Triangle Balance Criterion:** a signed triangle is balanced iff the XOR of its 3 edge signs is `false`. -/
theorem triangleBalanced_iff_xor_false (s : SignedTriangle) :
    TriangleBalanced s ↔ xor (xor (s 0) (s 1)) (s 2) = false := by
  constructor
  · rintro ⟨pot, hpot⟩
    have h0 := hpot 0
    have h1 := hpot 1
    have h2 := hpot 2
    dsimp [EdgeSatisfied, rot3] at h0 h1 h2
    rw [← h0, ← h1, ← h2]
    cases pot 0 <;> cases pot 1 <;> cases pot 2 <;> rfl
  · intro hxor
    refine ⟨fun v => match v with | 0 => false | 1 => s 0 | 2 => xor (s 0) (s 1), ?_⟩
    intro e
    fin_cases e
    · simp [EdgeSatisfied, rot3]
    · simp [EdgeSatisfied, rot3]
    · simp [EdgeSatisfied, rot3]
      cases h0 : s 0 <;> cases h1 : s 1 <;> cases h2 : s 2 <;> simp_all

/-- **Odd-Triangle Unbalance:** the all-reversal triangle `K₃⁻` admits no global convention. -/
theorem oddTriangle_not_balanced : ¬ TriangleBalanced oddTriangle := by
  rw [triangleBalanced_iff_xor_false]
  decide

/-- Flipping edge `e_rev` of a signed triangle (revising one seam). -/
def reviseEdge (s : SignedTriangle) (e_rev : Fin 3) : SignedTriangle :=
  fun e => if e = e_rev then !s e else s e

/-- **Frustration Index 1 on `K₃⁻`:** revising ANY single edge of `oddTriangle` restores balance. -/
theorem oddTriangle_every_single_revision_balances (e_rev : Fin 3) :
    TriangleBalanced (reviseEdge oddTriangle e_rev) := by
  rw [triangleBalanced_iff_xor_false]
  fin_cases e_rev <;> decide

/-- `oddTriangle` is fixed identically by cyclic rotation `rotTriangle`. -/
theorem rotTriangle_oddTriangle : rotTriangle oddTriangle = oddTriangle := rfl

/-- Cyclic rotation `rot3` has no fixed point on `Fin 3`. -/
theorem rot3_no_fixed_point (e : Fin 3) : rot3 e ≠ e := by
  fin_cases e <;> decide

/-- **Deterministic Symmetry-Obstruction Theorem (`Claude Prop 31`):**
    No *deterministic* revision-selection function `select : SignedTriangle → Fin 3` that is
    equivariant under cyclic relabeling (`select (rotTriangle s) = rot3 (select s)`) can
    exist. As `fair_lottery_is_c3_equivariant` below proves, a randomized fair lottery IS
    `C₃`-equivariant and restores balance with probability 1; thus symmetry excludes only
    *deterministic* symmetric selectors, and preferring institutional authority over
    randomization is a normative design choice (`P13`/`P18`), not forced by symmetry alone. -/
theorem oddTriangle_no_c3_equivariant_selector :
    ¬ ∃ select : SignedTriangle → Fin 3,
        ∀ s : SignedTriangle, select (rotTriangle s) = rot3 (select s) := by
  rintro ⟨select, hEq⟩
  have hFix := hEq oddTriangle
  rw [rotTriangle_oddTriangle] at hFix
  exact rot3_no_fixed_point (select oddTriangle) hFix.symm

/-- Uniform fair lottery over the three edges of `K₃`, assigning probability `1/3` to each
    single-seam revision. -/
def fairLottery3 : SignedTriangle → Fin 3 → ℚ :=
  fun _ _ => (1 : ℚ) / 3

/-- **Phase VI Closure Theorem (`fair_lottery_is_c3_equivariant`):**
    Closes the §5 overstatement in P08/P22 (Report D, P08-4): the uniform randomized fair
    lottery `(1/3, 1/3, 1/3)` over `Fin 3` is a valid probability distribution on every
    signing of `K₃`, commutes with cyclic rotation `rot3` under BOTH pushforward and pullback
    equivariance conventions, and every edge in its support restores balance on `oddTriangle`.
    Therefore symmetry excludes ONLY *deterministic* symmetric selectors, never fair lotteries. -/
theorem fair_lottery_is_c3_equivariant :
    (∀ (s : SignedTriangle) (e : Fin 3), 0 ≤ fairLottery3 s e) ∧
    (∀ s : SignedTriangle, ∑ e : Fin 3, fairLottery3 s e = 1) ∧
    (∀ (s : SignedTriangle) (e : Fin 3),
      fairLottery3 (rotTriangle s) (rot3 e) = fairLottery3 s e) ∧
    (∀ (s : SignedTriangle) (e : Fin 3),
      fairLottery3 (rotTriangle s) e = fairLottery3 s (rot3 e)) ∧
    (∀ e : Fin 3, 0 < fairLottery3 oddTriangle e →
      TriangleBalanced (reviseEdge oddTriangle e)) := by
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · intro _ _
    unfold fairLottery3
    norm_num
  · intro _
    simp [fairLottery3]
  · intro _ _
    rfl
  · intro _ _
    rfl
  · intro e _
    exact oddTriangle_every_single_revision_balances e

end SignedTriangle

/-! ## 3. Cycle-Space Fault Visibility & 2-Edge-Cut Localization (`Prop 32`) -/

section CycleLocalization

variable {V : Type u} {E : Type v} {G : Type w}
variable [DecidableEq E] [AddCommGroup G]

/-- Directed incidence graph with endpoint maps `src, tgt : E → V`. -/
structure DirectedGraph (V : Type u) (E : Type v) where
  src : E → V
  tgt : E → V

/-- A finite formal 1-chain represented as an oriented list of signed edges `(e, +1 / -1)`. -/
abbrev Chain1 (E : Type v) := List (E × Bool)

/-- Signed evaluation of an edge-label map `ω : E → G` along a formal 1-chain:
    `true` adds `+ω(e)`, `false` adds `-ω(e)`. -/
def evalChain (ω : E → G) : Chain1 E → G
  | [] => 0
  | (e, true) :: rest => ω e + evalChain ω rest
  | (e, false) :: rest => -(ω e) + evalChain ω rest

/-- Integer net multiplicity of edge `e` in a 1-chain `c`. -/
def edgeMult (e : E) : Chain1 E → Int
  | [] => 0
  | (e', true) :: rest => (if e' = e then 1 else 0) + edgeMult e rest
  | (e', false) :: rest => (if e' = e then -1 else 0) + edgeMult e rest

/-- Closed-walk predicate: sequential head-to-tail matching returning to start vertex `v₀`. -/
def IsClosedWalkFrom (Γ : DirectedGraph V E) (v₀ : V) : V → Chain1 E → Prop
  | cur, [] => cur = v₀
  | cur, (e, true) :: rest => Γ.src e = cur ∧ IsClosedWalkFrom Γ v₀ (Γ.tgt e) rest
  | cur, (e, false) :: rest => Γ.tgt e = cur ∧ IsClosedWalkFrom Γ v₀ (Γ.src e) rest

/-- Coboundary (potential-induced consistent edge labeling) `d₀(pot)(e) = pot(tgt e) - pot(src e)`. -/
def coboundary (Γ : DirectedGraph V E) (pot : V → G) (e : E) : G :=
  pot (Γ.tgt e) - pot (Γ.src e)

omit [DecidableEq E] in
/-- Helper telescoping lemma for any walk from `cur` to `v₀`. -/
private theorem evalChain_coboundary_aux (Γ : DirectedGraph V E) (pot : V → G) (v₀ : V) :
    ∀ (cur : V) (c : Chain1 E),
      IsClosedWalkFrom Γ v₀ cur c → evalChain (coboundary Γ pot) c = pot v₀ - pot cur
  | cur, [], h => by
      subst h
      simp [evalChain]
  | cur, (e, true) :: rest, ⟨hsrc, hrest⟩ => by
      have ih := evalChain_coboundary_aux Γ pot v₀ (Γ.tgt e) rest hrest
      simp [evalChain, coboundary, ih, hsrc]
  | cur, (e, false) :: rest, ⟨htgt, hrest⟩ => by
      have ih := evalChain_coboundary_aux Γ pot v₀ (Γ.src e) rest hrest
      simp [evalChain, coboundary, ih, htgt]

omit [DecidableEq E] in
/-- **Exact Coboundary Vanishing on Every Closed Walk:** any globally consistent edge labeling
    has identically zero holonomy around every closed walk. -/
theorem evalChain_coboundary_eq_zero (Γ : DirectedGraph V E) (pot : V → G) (v₀ : V) (c : Chain1 E)
    (hc : IsClosedWalkFrom Γ v₀ v₀ c) :
    evalChain (coboundary Γ pot) c = 0 := by
  have h := evalChain_coboundary_aux Γ pot v₀ v₀ c hc
  simpa using h

omit [DecidableEq E] in
/-- Additivity of `evalChain` in the edge-label map. -/
theorem evalChain_add (ω₁ ω₂ : E → G) (c : Chain1 E) :
    evalChain (fun e => ω₁ e + ω₂ e) c = evalChain ω₁ c + evalChain ω₂ c := by
  induction c with
  | nil => simp [evalChain]
  | cons hd tl ih =>
    rcases hd with ⟨e, dir⟩
    cases dir <;> simp [evalChain, ih] <;> abel

/-- Single-edge point fault `δ` injected on edge `e₀`. -/
def singleFault (e₀ : E) (δ : G) (e : E) : G :=
  if e = e₀ then δ else 0

/-- **Exact Single-Edge Fault Holonomy Formula:** injecting fault `δ` on edge `e₀` evaluates on
    any chain `c` to `edgeMult e₀ c • δ`. -/
theorem evalChain_singleFault (e₀ : E) (δ : G) (c : Chain1 E) :
    evalChain (singleFault e₀ δ) c = edgeMult e₀ c • δ := by
  induction c with
  | nil => simp [evalChain, edgeMult]
  | cons hd tl ih =>
    rcases hd with ⟨e, dir⟩
    cases dir
    · by_cases h : e = e₀
      · subst h
        simp [evalChain, edgeMult, singleFault, ih, add_zsmul]
      · simp [evalChain, edgeMult, singleFault, h, ih]
    · by_cases h : e = e₀
      · subst h
        simp [evalChain, edgeMult, singleFault, ih, add_zsmul]
      · simp [evalChain, edgeMult, singleFault, h, ih]

/-- **Fault Visibility on Simple Cycles (`Prop 32`, Part 1):**
    Injecting a nonzero fault `δ ≠ 0` on edge `e₀` into a consistent labeling `coboundary Γ pot`
    changes the holonomy of any closed walk traversing `e₀` with multiplicity `1` to `δ ≠ 0`. -/
theorem single_fault_visible_on_unit_cycle (Γ : DirectedGraph V E) (pot : V → G) (v₀ : V)
    (c : Chain1 E) (hc : IsClosedWalkFrom Γ v₀ v₀ c) (e₀ : E) (δ : G)
    (hMult : edgeMult e₀ c = 1) (hNe : δ ≠ 0) :
    evalChain (fun e => coboundary Γ pot e + singleFault e₀ δ e) c ≠ 0 := by
  rw [evalChain_add, evalChain_coboundary_eq_zero Γ pot v₀ c hc, zero_add,
      evalChain_singleFault, hMult, one_zsmul]
  exact hNe

/-- **Silent Bridge Fault (`Prop 32`, Converse):** if edge `e₀` has zero net multiplicity on
    every closed walk (e.g., `e₀` is a bridge), then every fault `δ` on `e₀` leaves all
    closed-walk holonomies identically `0`. -/
theorem bridge_fault_silent (Γ : DirectedGraph V E) (pot : V → G) (e₀ : E) (δ : G)
    (hZero : ∀ (v₀ : V) (c : Chain1 E), IsClosedWalkFrom Γ v₀ v₀ c → edgeMult e₀ c = 0)
    (v₀ : V) (c : Chain1 E) (hc : IsClosedWalkFrom Γ v₀ v₀ c) :
    evalChain (fun e => coboundary Γ pot e + singleFault e₀ δ e) c = 0 := by
  rw [evalChain_add, evalChain_coboundary_eq_zero Γ pot v₀ c hc, zero_add,
      evalChain_singleFault, hZero v₀ c hc, zero_zsmul]

/-- **2-Edge-Cut Fault Indistinguishability (`Prop 32`, Part 2):**
    If two edges `e₁, e₂` have equal multiplicity on every closed walk (equivalently, `{e₁, e₂}`
    forms a 2-edge cut with aligned orientation), then a fault `δ` on `e₁` and a fault `δ` on `e₂`
    produce IDENTICAL holonomy on every closed walk of the graph. -/
theorem two_edge_cut_indistinguishable (Γ : DirectedGraph V E) (pot : V → G) (e₁ e₂ : E) (δ : G)
    (hCut : ∀ (v₀ : V) (c : Chain1 E), IsClosedWalkFrom Γ v₀ v₀ c → edgeMult e₁ c = edgeMult e₂ c)
    (v₀ : V) (c : Chain1 E) (hc : IsClosedWalkFrom Γ v₀ v₀ c) :
    evalChain (fun e => coboundary Γ pot e + singleFault e₁ δ e) c =
    evalChain (fun e => coboundary Γ pot e + singleFault e₂ δ e) c := by
  rw [evalChain_add, evalChain_add, evalChain_coboundary_eq_zero Γ pot v₀ c hc, zero_add, zero_add,
      evalChain_singleFault, evalChain_singleFault, hCut v₀ c hc]

/-- **Unique Localization via Separating Cycle (`Prop 32`, Part 3):**
    If there exists a closed walk traversing `e₁` once and avoiding `e₂` (multiplicity `0`),
    then any nonzero fault `δ₁ ≠ 0` on `e₁` produces a strictly distinct cycle holonomy from
    any fault `δ₂` on `e₂`. -/
theorem separating_cycle_distinguishes (Γ : DirectedGraph V E) (pot : V → G) (v₀ : V)
    (c : Chain1 E) (hc : IsClosedWalkFrom Γ v₀ v₀ c) (e₁ e₂ : E) (δ₁ δ₂ : G)
    (h1 : edgeMult e₁ c = 1) (h2 : edgeMult e₂ c = 0) (hNe : δ₁ ≠ 0) :
    evalChain (fun e => coboundary Γ pot e + singleFault e₁ δ₁ e) c ≠
    evalChain (fun e => coboundary Γ pot e + singleFault e₂ δ₂ e) c := by
  rw [evalChain_add, evalChain_add, evalChain_coboundary_eq_zero Γ pot v₀ c hc, zero_add, zero_add,
      evalChain_singleFault, evalChain_singleFault, h1, h2, one_zsmul, zero_zsmul]
  exact hNe

end CycleLocalization

/-! ## 4. Discrete 2-Complex Cochain Exactness & Hodge Orthogonality -/

section Hodge2Complex

variable {V : Type u} {E : Type v} {F : Type w}

/-- Discrete curl (`d₁`) evaluating an edge cochain around every oriented 2-cell boundary walk. -/
def curl2 {G : Type*} [AddCommGroup G] (faceBoundary : F → Chain1 E) (ω : E → G) (τ : F) : G :=
  evalChain ω (faceBoundary τ)

/-- **Cochain Exactness (`d₁ ∘ d₀ = 0`):** on any directed 2-complex whose 2-cell boundaries
    are closed walks, every coboundary `d₀ φ` has identically zero 2-cell curl. -/
theorem cochain_d1_comp_d0_eq_zero {G : Type*} [AddCommGroup G]
    (Γ : DirectedGraph V E) (faceRoot : F → V) (faceBoundary : F → Chain1 E)
    (hClosed : ∀ τ : F, IsClosedWalkFrom Γ (faceRoot τ) (faceRoot τ) (faceBoundary τ))
    (pot : V → G) (τ : F) :
    curl2 faceBoundary (coboundary Γ pot) τ = 0 :=
  evalChain_coboundary_eq_zero Γ pot (faceRoot τ) (faceBoundary τ) (hClosed τ)

section FiniteInnerProduct

variable [Fintype V] [DecidableEq V] [Fintype E]
variable {R : Type*} [CommRing R]

/-- Standard Euclidean inner product on 1-cochains `C¹(K; R)`. -/
def cochainDot (c₁ c₂ : E → R) : R :=
  ∑ e : E, c₁ e * c₂ e

/-- Squared conflict energy `‖c‖₂² = ⟨c, c⟩` on 1-cochains. -/
def cochainEnergy (c : E → R) : R :=
  cochainDot c c

/-- Discrete divergence (`d₀* : C¹ → C⁰`) adjoint to the coboundary `d₀`. -/
def cochainDiv (Γ : DirectedGraph V E) (c : E → R) (v : V) : R :=
  (∑ e : E, if Γ.tgt e = v then c e else 0) - (∑ e : E, if Γ.src e = v then c e else 0)

/-- Discrete cocurl (`d₁* : C² → C¹`) induced by a 2-cell boundary incidence matrix `inc`. -/
def cocurl [Fintype F] (inc : F → E → R) (ψ : F → R) (e : E) : R :=
  ∑ τ : F, inc τ e * ψ τ

/-- **Discrete Integration by Parts (`⟨d₀ φ, c⟩ = ⟨φ, d₀* c⟩`):** exact adjoint identity
    between coboundary `d₀` and divergence `d₀*` on any finite directed graph. -/
theorem cochainDot_coboundary_eq_div (Γ : DirectedGraph V E) (φ : V → R) (c : E → R) :
    cochainDot (coboundary Γ φ) c = ∑ v : V, φ v * cochainDiv Γ c v := by
  unfold cochainDot coboundary cochainDiv
  have hL :
      ∑ e : E, (φ (Γ.tgt e) - φ (Γ.src e)) * c e =
        (∑ e : E, φ (Γ.tgt e) * c e) - ∑ e : E, φ (Γ.src e) * c e := by
    rw [← Finset.sum_sub_distrib]
    refine Finset.sum_congr rfl ?_
    intro e _
    ring
  have hR :
      ∑ v : V, φ v * ((∑ e : E, if Γ.tgt e = v then c e else 0) -
          ∑ e : E, if Γ.src e = v then c e else 0) =
        (∑ v : V, ∑ e : E, if Γ.tgt e = v then φ v * c e else 0) -
        (∑ v : V, ∑ e : E, if Γ.src e = v then φ v * c e else 0) := by
    rw [← Finset.sum_sub_distrib]
    refine Finset.sum_congr rfl ?_
    intro v _
    rw [mul_sub, Finset.mul_sum, Finset.mul_sum]
    congr 1 <;> refine Finset.sum_congr rfl (fun e _ => ?_) <;> split_ifs <;> ring
  have hTgt :
      (∑ v : V, ∑ e : E, if Γ.tgt e = v then φ v * c e else 0) =
        ∑ e : E, φ (Γ.tgt e) * c e := by
    rw [Finset.sum_comm]
    refine Finset.sum_congr rfl ?_
    intro e _
    simp
  have hSrc :
      (∑ v : V, ∑ e : E, if Γ.src e = v then φ v * c e else 0) =
        ∑ e : E, φ (Γ.src e) * c e := by
    rw [Finset.sum_comm]
    refine Finset.sum_congr rfl ?_
    intro e _
    simp
  rw [hL, hR, hTgt, hSrc]

/-- **Discrete Hodge Orthogonality (`im d₀ ⊥ ker d₀*`):** every gaugeable gradient `d₀ φ`
    is strictly orthogonal to every divergence-free cochain `c` (including all harmonic forms). -/
theorem hodge_grad_perp_divFree (Γ : DirectedGraph V E) (φ : V → R) (c : E → R)
    (hDiv : ∀ v : V, cochainDiv Γ c v = 0) :
    cochainDot (coboundary Γ φ) c = 0 := by
  rw [cochainDot_coboundary_eq_div]
  simp [hDiv]

/-- **Discrete Hodge Orthogonality (`im d₀ ⊥ im d₁*`):** whenever every 2-cell boundary row
    is divergence-free (`d₀* ∘ d₁* = 0`), every gaugeable gradient is strictly orthogonal
    to every locally detectable cocurl `d₁* ψ`. -/
theorem hodge_grad_perp_cocurl [Fintype F] (Γ : DirectedGraph V E)
    (inc : F → E → R) (hCycle : ∀ (τ : F) (v : V), cochainDiv Γ (inc τ) v = 0)
    (φ : V → R) (ψ : F → R) :
    cochainDot (coboundary Γ φ) (cocurl inc ψ) = 0 := by
  have hDiv : ∀ v : V, cochainDiv Γ (cocurl inc ψ) v = 0 := by
    intro v
    unfold cochainDiv cocurl
    have h1 :
        (∑ e : E, if Γ.tgt e = v then ∑ τ : F, inc τ e * ψ τ else 0) =
          ∑ τ : F, (∑ e : E, if Γ.tgt e = v then inc τ e else 0) * ψ τ := by
      calc
        (∑ e : E, if Γ.tgt e = v then ∑ τ : F, inc τ e * ψ τ else 0)
            = ∑ e : E, ∑ τ : F, (if Γ.tgt e = v then inc τ e else 0) * ψ τ := by
              refine Finset.sum_congr rfl ?_
              intro e _
              split_ifs <;> simp
        _ = ∑ τ : F, ∑ e : E, (if Γ.tgt e = v then inc τ e else 0) * ψ τ := Finset.sum_comm
        _ = ∑ τ : F, (∑ e : E, if Γ.tgt e = v then inc τ e else 0) * ψ τ := by
              refine Finset.sum_congr rfl ?_
              intro τ _
              rw [Finset.sum_mul]
    have h2 :
        (∑ e : E, if Γ.src e = v then ∑ τ : F, inc τ e * ψ τ else 0) =
          ∑ τ : F, (∑ e : E, if Γ.src e = v then inc τ e else 0) * ψ τ := by
      calc
        (∑ e : E, if Γ.src e = v then ∑ τ : F, inc τ e * ψ τ else 0)
            = ∑ e : E, ∑ τ : F, (if Γ.src e = v then inc τ e else 0) * ψ τ := by
              refine Finset.sum_congr rfl ?_
              intro e _
              split_ifs <;> simp
        _ = ∑ τ : F, ∑ e : E, (if Γ.src e = v then inc τ e else 0) * ψ τ := Finset.sum_comm
        _ = ∑ τ : F, (∑ e : E, if Γ.src e = v then inc τ e else 0) * ψ τ := by
              refine Finset.sum_congr rfl ?_
              intro τ _
              rw [Finset.sum_mul]
    rw [h1, h2, ← Finset.sum_sub_distrib]
    have hzero : ∀ τ : F,
        (∑ e : E, if Γ.tgt e = v then inc τ e else 0) * ψ τ -
        (∑ e : E, if Γ.src e = v then inc τ e else 0) * ψ τ = 0 := by
      intro τ
      rw [← sub_mul]
      have hc := hCycle τ v
      unfold cochainDiv at hc
      rw [hc, zero_mul]
    simp [hzero]
  exact hodge_grad_perp_divFree Γ φ (cocurl inc ψ) hDiv

/-- **Pythagorean Three-Way Conflict Energy Conservation:** any mutually orthogonal
    Hodge triple `(g, u, h)` (gradient, cocurl, harmonic) conserves squared conflict energy
    additively: `‖g + u + h‖₂² = ‖g‖₂² + ‖u‖₂² + ‖h‖₂²`. -/
theorem hodge_pythagorean_energy (g u h : E → R)
    (hgu : cochainDot g u = 0) (hgh : cochainDot g h = 0) (huh : cochainDot u h = 0) :
    cochainEnergy (fun e => g e + u e + h e) =
      cochainEnergy g + cochainEnergy u + cochainEnergy h := by
  unfold cochainEnergy cochainDot at *
  have hexp :
      ∑ e : E, (g e + u e + h e) * (g e + u e + h e) =
        (∑ e : E, g e * g e) + (∑ e : E, u e * u e) + (∑ e : E, h e * h e) +
        2 * (∑ e : E, g e * u e) + 2 * (∑ e : E, g e * h e) + 2 * (∑ e : E, u e * h e) := by
    simp only [Finset.mul_sum, ← Finset.sum_add_distrib]
    refine Finset.sum_congr rfl ?_
    intro e _
    ring
  rw [hexp, hgu, hgh, huh]
  ring

end FiniteInnerProduct

end Hodge2Complex

/-! ## 5. Dedekind--Hamiltonian Order-Symmetry Theorem & Isospectral `D₄` / `Q₈` Twins -/

section DedekindCompatibility

section GeneralGroup

variable {G : Type u} [Group G]

/-- Left stabilizer subgroup `Stab_L(N) = {g ∈ G | g N = N}` of an arbitrary subset `N ⊆ G`. -/
def leftStabSubgroup (N : Set G) : Subgroup G where
  carrier := {g : G | ∀ x : G, g * x ∈ N ↔ x ∈ N}
  mul_mem' := by
    intro a b ha hb x
    rw [mul_assoc, ha (b * x), hb x]
  one_mem' := by
    intro x
    simp
  inv_mem' := by
    intro a ha x
    have h := ha (a⁻¹ * x)
    simpa [mul_inv_cancel_left] using h.symm

/-- Right stabilizer subgroup `Stab_R(N) = {g ∈ G | N g = N}` of an arbitrary subset `N ⊆ G`. -/
def rightStabSubgroup (N : Set G) : Subgroup G where
  carrier := {g : G | ∀ x : G, x * g ∈ N ↔ x ∈ N}
  mul_mem' := by
    intro a b ha hb x
    rw [← mul_assoc, hb (x * a), ha x]
  one_mem' := by
    intro x
    simp
  inv_mem' := by
    intro a ha x
    have h := ha (x * a⁻¹)
    simpa [inv_mul_cancel_right] using h.symm

/-- Left translate `p • N = {p u | u ∈ N}` written via group inverse `p⁻¹ * z ∈ N`. -/
def leftTranslate (p : G) (N : Set G) : Set G :=
  {z : G | p⁻¹ * z ∈ N}

/-- Right translate `N • p = {u p | u ∈ N}` written via group inverse `z * p⁻¹ ∈ N`. -/
def rightTranslate (p : G) (N : Set G) : Set G :=
  {z : G | z * p⁻¹ ∈ N}

/-- Right coset `H g = {h g | h ∈ H}` of a subgroup `H ≤ G`. -/
def rightCosetSet (H : Subgroup G) (g : G) : Set G :=
  {z : G | z * g⁻¹ ∈ (H : Set G)}

/-- **Dedekind Universal Stabilizer Symmetry:** in any Dedekind group (every subgroup normal),
    every arbitrary subset `N ⊆ G` has identical left and right stabilizer subgroups:
    `Stab_L(N) = Stab_R(N)`. -/
theorem dedekind_leftStab_eq_rightStab (hDed : ∀ H : Subgroup G, H.Normal) (N : Set G) :
    leftStabSubgroup N = rightStabSubgroup N := by
  ext g
  constructor
  · intro hg x
    have hNorm : (leftStabSubgroup N).Normal := hDed (leftStabSubgroup N)
    have hConj : x * g * x⁻¹ ∈ leftStabSubgroup N := hNorm.conj_mem g hg x
    have hApp := hConj x
    simpa [mul_assoc, inv_mul_cancel, mul_one] using hApp
  · intro hg x
    have hNorm : (rightStabSubgroup N).Normal := hDed (rightStabSubgroup N)
    have hConj : x⁻¹ * g * x ∈ rightStabSubgroup N := by
      simpa using hNorm.conj_mem g hg x⁻¹
    have hApp := hConj x
    simpa [mul_assoc, mul_inv_cancel_left] using hApp

/-- **Dedekind Universal Message-Alphabet Order Symmetry:** in any Dedekind group, left and
    right translate profiles induce identical equivalence relations on every subset pair
    `(P, N)`, forcing `M_L(P, N) = M_R(P, N)` identically. -/
theorem dedekind_profile_eq_iff (hDed : ∀ H : Subgroup G, H.Normal) (N : Set G) (p₁ p₂ : G) :
    leftTranslate p₁ N = leftTranslate p₂ N ↔ rightTranslate p₁ N = rightTranslate p₂ N := by
  have hL : leftTranslate p₁ N = leftTranslate p₂ N ↔ p₂⁻¹ * p₁ ∈ leftStabSubgroup N := by
    constructor
    · intro hEq x
      have hx := Set.ext_iff.mp hEq (p₁ * x)
      simpa [leftTranslate, mul_assoc] using hx.symm
    · intro hMem
      ext z
      have hz := hMem (p₁⁻¹ * z)
      simpa [leftTranslate, mul_assoc] using hz.symm
  have hR : rightTranslate p₁ N = rightTranslate p₂ N ↔ p₁ * p₂⁻¹ ∈ rightStabSubgroup N := by
    constructor
    · intro hEq x
      have hx := Set.ext_iff.mp hEq (x * p₁)
      simpa [rightTranslate, mul_assoc] using hx.symm
    · intro hMem
      ext z
      have hz := hMem (z * p₁⁻¹)
      simpa [rightTranslate, mul_assoc] using hz.symm
  rw [hL, hR, ← dedekind_leftStab_eq_rightStab hDed N]
  have hNorm : (leftStabSubgroup N).Normal := hDed (leftStabSubgroup N)
  constructor
  · intro hMem
    have hConj := hNorm.conj_mem (p₂⁻¹ * p₁) hMem p₁
    simpa [mul_assoc] using hConj
  · intro hMem
    have hConj := hNorm.conj_mem (p₁ * p₂⁻¹) hMem p₁⁻¹
    simpa [mul_assoc] using hConj

/-- **Non-Normal Subgroup Asymmetry Witness (Converse):** whenever a group `G` contains a
    non-normal subgroup `H`, there exist `g ∈ G` and `h ∈ H` such that left multiplication
    by `h` fixes `N = H g` (`M_L(H, H g) = 1`) while right multiplication moves `H g`
    (`M_R(H, H g) ≥ 2`). -/
theorem nonnormal_subgroup_breaks_order_symmetry (H : Subgroup G) (hNotNorm : ¬ H.Normal) :
    ∃ g h : G, h ∈ H ∧
      leftTranslate h (rightCosetSet H g) = rightCosetSet H g ∧
      rightTranslate h (rightCosetSet H g) ≠ rightCosetSet H g := by
  have hEx : ∃ h ∈ H, ∃ k : G, k * h * k⁻¹ ∉ H := by
    by_contra hAll
    push Not at hAll
    exact hNotNorm ⟨fun n hn k => hAll n hn k⟩
  rcases hEx with ⟨h, hhH, k, hkNot⟩
  refine ⟨k, h, hhH, ?_, ?_⟩
  · ext z
    simp only [leftTranslate, rightCosetSet, Set.mem_ofPred_eq, SetLike.mem_coe]
    rw [mul_assoc]
    exact H.mul_mem_cancel_left (H.inv_mem hhH)
  · intro hEq
    have hz := Set.ext_iff.mp hEq (k * h)
    simp only [rightTranslate, rightCosetSet, Set.mem_ofPred_eq, SetLike.mem_coe] at hz
    have hLhs : k * h * h⁻¹ * k⁻¹ ∈ H := by
      simp [mul_assoc]
    have hRhs : k * h * k⁻¹ ∈ H := hz.mp hLhs
    exact hkNot hRhs

end GeneralGroup

/-- **Quaternion Group `Q₈` Is a Non-Abelian Dedekind (Hamiltonian) Group:**
    `QuaternionGroup 2` is genuinely non-abelian yet every subgroup of `Q₈` is normal,
    extinguishing both subgroup-product asymmetry and subset message-alphabet asymmetry. -/
theorem q8_is_nonabelian_dedekind :
    (∃ a b : QuaternionGroup 2, a * b ≠ b * a) ∧
      (∀ H : Subgroup (QuaternionGroup 2), H.Normal) := by
  constructor
  · refine ⟨QuaternionGroup.a 1, QuaternionGroup.xa 0, ?_⟩
    decide
  · intro H
    constructor
    intro n hn g
    have hConj : g * n * g⁻¹ = n ∨ g * n * g⁻¹ = n⁻¹ := by
      cases g with
      | a i =>
        cases n with
        | a j => left; fin_cases i <;> fin_cases j <;> decide
        | xa j =>
          fin_cases i <;> fin_cases j <;> first | (left; decide) | (right; decide)
      | xa i =>
        cases n with
        | a j =>
          fin_cases i <;> fin_cases j <;> first | (left; decide) | (right; decide)
        | xa j =>
          fin_cases i <;> fin_cases j <;> first | (left; decide) | (right; decide)
    rcases hConj with h1 | h2
    · rw [h1]; exact hn
    · rw [h2]; exact H.inv_mem hn

/-- **Dihedral Group `D₄` Has a Non-Normal Subgroup:**
    despite sharing the exact order (`8`), character table, and complex algebra of `Q₈`,
    `DihedralGroup 4` contains a non-normal reflection subgroup `⟨sr⁰⟩`, triggering
    strict order asymmetry via `nonnormal_subgroup_breaks_order_symmetry`. -/
theorem d4_has_nonnormal_subgroup :
    (∃ a b : DihedralGroup 4, a * b ≠ b * a) ∧
      (∃ H : Subgroup (DihedralGroup 4), ¬ H.Normal) := by
  constructor
  · refine ⟨DihedralGroup.r 1, DihedralGroup.sr 0, ?_⟩
    decide
  · refine ⟨Subgroup.zpowers (DihedralGroup.sr 0), ?_⟩
    intro hNorm
    have hMem : DihedralGroup.sr (0 : ZMod 4) ∈ Subgroup.zpowers (DihedralGroup.sr (0 : ZMod 4)) :=
      Subgroup.mem_zpowers (DihedralGroup.sr (0 : ZMod 4))
    have hConj := hNorm.conj_mem (DihedralGroup.sr (0 : ZMod 4)) hMem (DihedralGroup.r (1 : ZMod 4))
    rcases Subgroup.mem_zpowers_iff.mp hConj with ⟨k, hk⟩
    have hPow : ∀ m : ℤ, (DihedralGroup.sr (0 : ZMod 4)) ^ m = DihedralGroup.r 0 ∨
        (DihedralGroup.sr (0 : ZMod 4)) ^ m = DihedralGroup.sr 0 := by
      intro m
      have hSq : (DihedralGroup.sr (0 : ZMod 4)) ^ (2 : ℤ) = 1 := by decide
      have hMod := Int.emod_add_mul_ediv m 2
      have hRewrite : (DihedralGroup.sr (0 : ZMod 4)) ^ m =
          (DihedralGroup.sr (0 : ZMod 4)) ^ (m % 2) *
          ((DihedralGroup.sr (0 : ZMod 4)) ^ (2 : ℤ)) ^ (m / 2) := by
        rw [← zpow_mul, ← zpow_add, hMod]
      rw [hRewrite, hSq, one_zpow, mul_one]
      have hCases : m % 2 = 0 ∨ m % 2 = 1 := Int.emod_two_eq_zero_or_one m
      rcases hCases with h0 | h1
      · left; rw [h0]; rfl
      · right; rw [h1]; simp
    rcases hPow k with h0 | h1
    · rw [h0] at hk
      have hNe : DihedralGroup.r (0 : ZMod 4) ≠
          DihedralGroup.r 1 * DihedralGroup.sr 0 * (DihedralGroup.r 1)⁻¹ := by decide
      exact hNe hk
    · rw [h1] at hk
      have hNe : DihedralGroup.sr (0 : ZMod 4) ≠
          DihedralGroup.r 1 * DihedralGroup.sr 0 * (DihedralGroup.r 1)⁻¹ := by decide
      exact hNe hk

end DedekindCompatibility

/-! ## 6. Checked-Cell Monotonicity, Fibonacci Hijack Law & Frustration Bounds -/

section PercolationAndFrustration

/-- One-generation ambiguous-error map `(1 - f)(1 - (1 - s)^b) + f s^b` over `ℚ`. -/
def ambCellStep (b : ℕ) (s f : ℚ) : ℚ :=
  (1 - f) * (1 - (1 - s) ^ b) + f * s ^ b

/-- **Checked-Cell Monotonicity in Check Density `f`:** for every branching factor `b ≥ 1`
    and branch error probability `0 ≤ s ≤ 1`, raising check density (`f₁ ≤ f₂`) monotonically
    decreases next-generation ambiguous error probability. -/
theorem checked_cell_ambiguous_antitone_in_f (b : ℕ) (hb : 1 ≤ b) (s f₁ f₂ : ℚ)
    (hs0 : 0 ≤ s) (hs1 : s ≤ 1) (hf : f₁ ≤ f₂) :
    ambCellStep b s f₂ ≤ ambCellStep b s f₁ := by
  have hDiff : ambCellStep b s f₁ - ambCellStep b s f₂ =
      (f₂ - f₁) * (1 - (1 - s) ^ b - s ^ b) := by
    unfold ambCellStep
    ring
  have h1 : s ^ b ≤ s := by
    have hpow : s ^ b ≤ s ^ 1 := pow_le_pow_of_le_one hs0 hs1 hb
    simpa using hpow
  have h2 : (1 - s) ^ b ≤ 1 - s := by
    have hpow : (1 - s) ^ b ≤ (1 - s) ^ 1 :=
      pow_le_pow_of_le_one (by linarith) (by linarith) hb
    simpa using hpow
  have hNonneg : 0 ≤ 1 - (1 - s) ^ b - s ^ b := by linarith
  have hProd : 0 ≤ (f₂ - f₁) * (1 - (1 - s) ^ b - s ^ b) :=
    mul_nonneg (by linarith) hNonneg
  linarith

/-- Exact minimum microscopic flip costs `(erasureCost, silentHijackCost)` on a 100%-checked
    fail-open recursive `(2, 2)` diamond complex of depth `k ≥ 1`. -/
def failOpenHijackCosts : ℕ → ℕ × ℕ
  | 0 => (0, 1)
  | 1 => (1, 2)
  | k + 2 =>
      let (e, w) := failOpenHijackCosts (k + 1)
      (min (2 * e) w, min (2 * w) (w + e))

/-- **Fibonacci Erasure-Assisted Hijack Law:** at 100% checking (`f = 1`) on a fail-open
    recursive `(2, 2)` diamond of depth `k ≥ 1`, the minimum adversarial erasure cost equals
    `F_{k+1}` and the minimum silent-hijack cost equals `F_{k+2}`. -/
theorem fibHijack_eq_fib : ∀ k : ℕ, 1 ≤ k →
    failOpenHijackCosts k = (Nat.fib (k + 1), Nat.fib (k + 2))
  | 0, hk => by omega
  | 1, _ => by rfl
  | k + 2, _ => by
      have ih := fibHijack_eq_fib (k + 1) (by omega)
      simp only [failOpenHijackCosts, ih]
      have hMono : Nat.fib (k + 2) ≤ Nat.fib (k + 3) := Nat.fib_mono (by omega)
      have hFibStep : Nat.fib (k + 3) = Nat.fib (k + 1) + Nat.fib (k + 2) := by
        rw [show k + 3 = (k + 1) + 2 by omega, Nat.fib_add_two]
      have hFibNext : Nat.fib (k + 4) = Nat.fib (k + 2) + Nat.fib (k + 3) := by
        rw [show k + 4 = (k + 2) + 2 by omega, Nat.fib_add_two]
      have hLe1 : Nat.fib (k + 3) ≤ 2 * Nat.fib (k + 2) := by
        have hPrev : Nat.fib (k + 1) ≤ Nat.fib (k + 2) := Nat.fib_mono (by omega)
        omega
      have hLe2 : Nat.fib (k + 3) + Nat.fib (k + 2) ≤ 2 * Nat.fib (k + 3) := by omega
      ext
      · simp only [Nat.min_eq_right hLe1]
      · simp only [Nat.min_eq_right hLe2]
        rw [show k + 2 + 2 = k + 4 by omega, hFibNext]
        omega

/-- **Exponential Soundness Gap of Fail-Open Checking:** for every depth `k ≥ 2`, the optimal
    fail-open adversarial silent-hijack cost `F_{k+2}` is strictly smaller than the fail-closed
    quorum cost `2^k`. -/
theorem fibHijack_lt_pow_two : ∀ k : ℕ, 2 ≤ k → (failOpenHijackCosts k).2 < 2 ^ k := by
  intro k hk
  rw [(fibHijack_eq_fib k (by omega))]
  dsimp only
  have hBound : ∀ m : ℕ, 2 ≤ m → Nat.fib (m + 2) < 2 ^ m := by
    intro m
    induction m using Nat.strong_induction_on with
    | ind m ih =>
      intro hm
      match m with
      | 0 | 1 => omega
      | 2 => decide
      | 3 => decide
      | n + 4 =>
        have h1 : Nat.fib (n + 4) < 2 ^ (n + 2) := ih (n + 2) (by omega) (by omega)
        have h2 : Nat.fib (n + 5) < 2 ^ (n + 3) := ih (n + 3) (by omega) (by omega)
        have hStep : Nat.fib (n + 4 + 2) = Nat.fib (n + 4) + Nat.fib (n + 5) := by
          rw [Nat.fib_add_two]
        have hPow : 2 ^ (n + 4) = 2 ^ (n + 3) + 2 ^ (n + 3) := by ring
        have hPow2 : 2 ^ (n + 2) ≤ 2 ^ (n + 3) := Nat.pow_le_pow_right (by omega) (by omega)
        omega
  exact hBound k hk

section SignedGraphFrustrationBounds

variable {V : Type u}

/-- Number of edges in a signed edge list violated by a vertex potential `pot : V → Bool`. -/
def violatedCount (pot : V → Bool) : List (V × V × Bool) → ℕ
  | [] => 0
  | (u, v, s) :: rest =>
      (if xor (pot u) (pot v) != s then 1 else 0) + violatedCount pot rest

/-- **Violation Additivity Across Edge-Disjoint Graph Unions:** for any vertex potential `pot`,
    edge violations add strictly across concatenated edge lists `E₁ ++ E₂`. -/
theorem violatedCount_append_eq (pot : V → Bool) (E₁ E₂ : List (V × V × Bool)) :
    violatedCount pot (E₁ ++ E₂) = violatedCount pot E₁ + violatedCount pot E₂ := by
  induction E₁ with
  | nil => simp [violatedCount]
  | cons hd tl ih =>
    rcases hd with ⟨u, v, s⟩
    simp [violatedCount, ih, Nat.add_assoc]

/-- **Signing-XOR Subadditivity of Edge Violations (Frustration Triangle Inequality):**
    combining two signed graphs on the same underlying edge list `E` by XORing their signings
    satisfies `V(pot₁ ⊕ pot₂, σ₁ ⊕ σ₂) ≤ V(pot₁, σ₁) + V(pot₂, σ₂)`, proving that the
    frustration index obeys subadditivity `L(Γ, σ₁ ⊕ σ₂) ≤ L(Γ, σ₁) + L(Γ, σ₂)`. -/
theorem frustration_xor_subadditive (pot₁ pot₂ : V → Bool) (σ₁ σ₂ : V × V → Bool)
    (E : List (V × V)) :
    violatedCount (fun v => xor (pot₁ v) (pot₂ v))
        (E.map fun p => (p.1, p.2, xor (σ₁ p) (σ₂ p))) ≤
      violatedCount pot₁ (E.map fun p => (p.1, p.2, σ₁ p)) +
      violatedCount pot₂ (E.map fun p => (p.1, p.2, σ₂ p)) := by
  induction E with
  | nil => simp [violatedCount]
  | cons hd tl ih =>
    rcases hd with ⟨u, v⟩
    simp only [List.map_cons, violatedCount]
    have hStep :
        (if (xor (xor (pot₁ u) (pot₂ u)) (xor (pot₁ v) (pot₂ v)) != xor (σ₁ (u, v)) (σ₂ (u, v)))
            then 1 else 0) ≤
        (if (xor (pot₁ u) (pot₁ v) != σ₁ (u, v)) then 1 else 0) +
        (if (xor (pot₂ u) (pot₂ v) != σ₂ (u, v)) then 1 else 0) := by
      cases pot₁ u <;> cases pot₁ v <;> cases pot₂ u <;> cases pot₂ v <;>
        cases σ₁ (u, v) <;> cases σ₂ (u, v) <;> decide
    omega

/-- **Frustration Superadditivity Under Edge-Disjoint Graph Mergers:** if `L₁` lower-bounds
    violations on `E₁` and `L₂` lower-bounds violations on `E₂` across all potentials,
    then `L₁ + L₂` lower-bounds violations on the merged graph `E₁ ++ E₂`. -/
theorem frustration_edge_union_superadditive (E₁ E₂ : List (V × V × Bool)) (L₁ L₂ : ℕ)
    (h1 : ∀ pot : V → Bool, L₁ ≤ violatedCount pot E₁)
    (h2 : ∀ pot : V → Bool, L₂ ≤ violatedCount pot E₂) :
    ∀ pot : V → Bool, L₁ + L₂ ≤ violatedCount pot (E₁ ++ E₂) := by
  intro pot
  rw [violatedCount_append_eq]
  exact Nat.add_le_add (h1 pot) (h2 pot)

end SignedGraphFrustrationBounds

end PercolationAndFrustration

end Noetarium.Category.RevisionRights

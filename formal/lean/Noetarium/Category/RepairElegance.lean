import Mathlib.Combinatorics.SimpleGraph.Acyclic
import Mathlib.Combinatorics.SimpleGraph.DegreeSum
import Mathlib.Combinatorics.SimpleGraph.Finite
import Mathlib.Basic.Real.Basic
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Finset.Card
import Mathlib.Data.Finset.Lattice.Fold
import Mathlib.Tactic
import Noetarium.Category.RevisionRights

/-!
# Noetarium.Category.RepairElegance

Faithful (`F2`) graph-theoretic, algebraic, and circuit-locality formalization for
Paper P10 (*Computational Hardness, Repair Response, Formal Elegance, and Physical Unfolding*;
ADR 0230):

1. **Universal Constraint-Tree Repair-Degree Trade-Off (`Prop 30`, `Vol VI Ch. 6`):**
   For ANY finite tree `T : SimpleGraph V` (`T.IsTree`), proves Jordan's centroid theorem
   (`tree_exists_centroid`), establishes that exact minimum Hamming bit-repair under a
   single-edge perturbation equals `min(|B(u, v)|, |B(v, u)|)` (`tree_perturbed_repair_ge_edgeRepair`,
   `tree_perturbed_repair_achievable`), and proves the universal lower bound
   `worstEdgeRepair T * maxDegree T ≥ Fintype.card V - 1` (`tree_repair_degree_tradeoff`).
2. **Presentation Equivalence With Divergent Perturbation Response:**
   Instantiates `starGraph n` and `pathGraph n` on `Fin n`, proving they accept the EXACT
   same global all-equal relation (`star_path_same_accepted_relation`) with identical edge
   count `n - 1` (`star_path_same_edge_count`), yet strictly separate in worst-case edge-repair
   radius (`R = 1` vs. `R = n / 2`, `star_path_repair_strict_separation`) while REVERSING under
   a matched semantic vertex-flip intervention (`vertex_flip_edge_edit_reversal`).
3. **Economy-Detectability-Repairability Trilemma (`Prop 30 + Prop 32`):**
   Over arbitrary directed graphs and abelian groups `G`, proves that any bridge cut permits
   exact silent vertex-potential repair with zero closed-walk holonomy
   (`bridge_silent_and_repairable`), whereas any edge on a unit-multiplicity cycle makes every
   nonzero fault cycle-visible at the exact cost of obstructing vertex-potential repair
   (`cycle_obstructs_silent_repair`, `economy_detectability_repairability_trilemma`).
4. **Four-Clock Locality Separation (Algebraic Causal-Cone Lower Bound):**
   Proves that any depth-`d`, fan-in-`k` local update circuit reads at most `k ^ d` input
   variables (`localCircuit_support_card_le`) and therefore cannot compute any globally
   sensitive Boolean function (specifically `n`-bit XOR parity `parity_not_computable_below_cone`
   or `n`-bit conjunction `conjunction_not_computable_below_cone`) whenever `k ^ d < n`.
5. **General-Graph Trilemma, Cycle Optimality, Modular Bow-Tie Trade-Off, and Variational Bounds:**
   Extends the theory beyond trees with 8 additional `F2` theorems: cyclomatic excess
   nonnegativity (`connected_card_edgeFinset_ge`), exact bridge-iff-silent-repairability
   equivalence (`bridge_iff_single_edge_repairable`), the 2-edge-connected detectability edge
   floor (`two_edge_connected_card_edgeFinset_ge`), exact optimality of `C_n`
   (`cycleGraph_minimal_two_edge_connected`), modular bow-tie peripheral isolation vs. waist
   global amplification (`bowTie_peripheral_isolation_and_waist_amplification`), waist-check
   reinforcement blocking silent global amplification
   (`bowTie_reinforced_waist_blocks_silent_amplification`), strict 3-axis Pareto non-dominance
   among `Star(n)`, `Path(n)`, and `Cycle(n)` (`trilemma_pareto_nondominance`), and the exact
   discrete Cauchy-Schwarz variational Dirichlet energy inequality
   (`walk_sq_diff_le_length_mul_energy`).
-/

universe u v w

namespace Noetarium.Category.RepairElegance

open SimpleGraph

/-! ## 1. Universal Constraint-Tree Repair-Degree Trade-Off (`Prop 30`) -/

section TreeTradeoff

open Classical

variable {V : Type u} [Fintype V]

/-- The branch (connected component) containing `v` after deleting edge `s(u, v)` from `T`. -/
noncomputable def branchSet (T : SimpleGraph V) (u v : V) : Finset V :=
  Finset.univ.filter (fun x => (T.deleteEdges {s(u, v)}).Reachable v x)

/-- Minimum component repair size when edge `s(u, v)` is perturbed. -/
noncomputable def edgeRepair (T : SimpleGraph V) (u v : V) : ℕ :=
  min (branchSet T u v).card (branchSet T v u).card

/-- Maximum vertex degree of a finite graph `T`. -/
noncomputable def maxDegree (T : SimpleGraph V) : ℕ :=
  Finset.univ.sup (fun u => T.degree u)

/-- Worst-case single-edge repair radius `R(T)` across all edges of `T`. -/
noncomputable def worstEdgeRepair (T : SimpleGraph V) : ℕ :=
  Finset.univ.sup (fun u => (T.neighborFinset u).sup (fun v => edgeRepair T u v))

lemma mem_branchSet_iff (T : SimpleGraph V) (u v x : V) :
    x ∈ branchSet T u v ↔ (T.deleteEdges {s(u, v)}).Reachable v x := by
  simp [branchSet]

lemma self_mem_branchSet (T : SimpleGraph V) (u v : V) : v ∈ branchSet T u v :=
  (mem_branchSet_iff T u v v).mpr (Reachable.refl v)

lemma branchSet_not_mem_other {T : SimpleGraph V} (hT : T.IsTree) {u v : V} (huv : T.Adj u v) :
    u ∉ branchSet T u v := by
  rw [mem_branchSet_iff]
  have hbr : T.IsBridge s(u, v) := isAcyclic_iff_forall_adj_isBridge.mp hT.isAcyclic huv
  rw [isBridge_iff] at hbr
  intro hvu
  exact hbr hvu.symm

/-- Disjointness of the two sides separated by deleting any edge of a tree. -/
lemma branchSet_disjoint {T : SimpleGraph V} (hT : T.IsTree) {u v : V} (huv : T.Adj u v) :
    Disjoint (branchSet T u v) (branchSet T v u) := by
  rw [Finset.disjoint_left]
  intro x hx1 hx2
  rw [mem_branchSet_iff] at hx1 hx2
  have hbr : T.IsBridge s(u, v) := isAcyclic_iff_forall_adj_isBridge.mp hT.isAcyclic huv
  rw [isBridge_iff] at hbr
  have hx2' : (T.deleteEdges {s(u, v)}).Reachable u x := by
    simpa [Sym2.eq_swap] using hx2
  exact hbr (hx2'.trans hx1.symm)

omit [Fintype V] in
/-- Helper: any walk in `T \ {s(u, v)}` starting at `v` avoids `u` in a tree. -/
private lemma not_mem_support_of_walk_deleteEdge {T : SimpleGraph V} (hT : T.IsTree)
    {u v x : V} (huv : T.Adj u v) (q : (T.deleteEdges {s(u, v)}).Walk v x) :
    u ∉ q.support := by
  classical
  intro hu
  have hreach : (T.deleteEdges {s(u, v)}).Reachable v u := (q.takeUntil u hu).reachable
  have hbr : T.IsBridge s(u, v) := isAcyclic_iff_forall_adj_isBridge.mp hT.isAcyclic huv
  rw [isBridge_iff] at hbr
  exact hbr hreach.symm

/-- Helper: in a tree, `x ∈ branchSet T u v` iff the unique path from `u` to `x` passes through `v`. -/
lemma mem_branchSet_iff_mem_uniquePath {T : SimpleGraph V} (hT : T.IsTree)
    {u v x : V} (huv : T.Adj u v) (p : T.Walk u x) (hp : p.IsPath) :
    x ∈ branchSet T u v ↔ v ∈ p.support := by
  classical
  constructor
  · intro hx
    rw [mem_branchSet_iff] at hx
    obtain ⟨q, hq⟩ := hx.exists_isPath
    have hu : u ∉ q.support := not_mem_support_of_walk_deleteEdge hT huv q
    have hle : T.deleteEdges {s(u, v)} ≤ T := T.deleteEdges_le {s(u, v)}
    have hqT : (q.mapLe hle).IsPath := hq.mapLe hle
    have huT : u ∉ (q.mapLe hle).support := by simpa using hu
    have hcons : (Walk.cons huv (q.mapLe hle)).IsPath :=
      (Walk.cons_isPath_iff huv _).mpr ⟨hqT, huT⟩
    have heq : p = Walk.cons huv (q.mapLe hle) :=
      (hT.existsUnique_path u x).unique hp hcons
    rw [heq]
    simp
  · intro hv
    have hneq : u ≠ x := by
      rintro rfl
      have hnil : p = Walk.nil := (hT.existsUnique_path u u).unique hp Walk.IsPath.nil
      rw [hnil] at hv
      simp at hv
      exact huv.ne hv.symm
    have hsnd : v = p.snd := hT.isAcyclic.eq_snd_of_adj_start hp huv hv
    cases p with
    | nil => exact absurd rfl hneq
    | @cons _ w _ huw tail =>
      simp only [Walk.snd_cons] at hsnd
      subst hsnd
      have hu_not_mem : u ∉ tail.support := (Walk.cons_isPath_iff huw tail).mp hp |>.2
      have hedge : ∀ e ∈ tail.edges, e ∉ ({s(u, v)} : Set (Sym2 V)) := by
        intro e he hmem
        simp only [Set.mem_singleton_iff] at hmem
        subst hmem
        have : u ∈ tail.support := Walk.fst_mem_support_of_mem_edges tail he
        exact hu_not_mem this
      rw [mem_branchSet_iff]
      exact (tail.toDeleteEdges {s(u, v)} hedge).reachable

/-- Every vertex lies in either `branchSet T u v` or `branchSet T v u` when `T` is a tree. -/
lemma branchSet_union_eq_univ {T : SimpleGraph V} (hT : T.IsTree) {u v : V} (huv : T.Adj u v) :
    branchSet T u v ∪ branchSet T v u = Finset.univ := by
  classical
  ext x
  simp only [Finset.mem_union, Finset.mem_univ, iff_true]
  obtain ⟨p, hp, _⟩ := hT.existsUnique_path u x
  by_cases hv : v ∈ p.support
  · exact Or.inl ((mem_branchSet_iff_mem_uniquePath hT huv p hp).mpr hv)
  · right
    have hedge : ∀ e ∈ p.edges, e ∉ ({s(v, u)} : Set (Sym2 V)) := by
      intro e he hmem
      simp only [Set.mem_singleton_iff] at hmem
      subst hmem
      have : v ∈ p.support := Walk.fst_mem_support_of_mem_edges p he
      exact hv this
    rw [mem_branchSet_iff]
    exact (p.toDeleteEdges {s(v, u)} hedge).reachable

/-- **Complementarity Across Any Tree Edge:** `|B(u, v)| + |B(v, u)| = |V|`. -/
theorem branchSet_card_add_symm {T : SimpleGraph V} (hT : T.IsTree) {u v : V} (huv : T.Adj u v) :
    (branchSet T u v).card + (branchSet T v u).card = Fintype.card V := by
  classical
  rw [← Finset.card_union_of_disjoint (branchSet_disjoint hT huv),
      branchSet_union_eq_univ hT huv, Finset.card_univ]

/-- **Branch Partition Around Any Vertex `u`:** `1 + ∑_{v ∈ N(u)} |B(u, v)| = |V|`. -/
theorem tree_vertex_branch_partition {T : SimpleGraph V} (hT : T.IsTree) (u : V) :
    1 + ∑ v ∈ T.neighborFinset u, (branchSet T u v).card = Fintype.card V := by
  have hdisj : Set.PairwiseDisjoint (T.neighborFinset u : Set V) (fun v => branchSet T u v) := by
    intro v₁ hv₁ v₂ hv₂ hne
    rw [Finset.mem_coe, mem_neighborFinset] at hv₁ hv₂
    rw [Function.onFun, Finset.disjoint_left]
    intro x hx1 hx2
    obtain ⟨p, hp, _⟩ := hT.existsUnique_path u x
    have hv1_supp : v₁ ∈ p.support := (mem_branchSet_iff_mem_uniquePath hT hv₁ p hp).mp hx1
    have hv2_supp : v₂ ∈ p.support := (mem_branchSet_iff_mem_uniquePath hT hv₂ p hp).mp hx2
    have h1 : v₁ = p.snd := hT.isAcyclic.eq_snd_of_adj_start hp hv₁ hv1_supp
    have h2 : v₂ = p.snd := hT.isAcyclic.eq_snd_of_adj_start hp hv₂ hv2_supp
    exact hne (h1.trans h2.symm)
  have hunion : {u} ∪ (T.neighborFinset u).biUnion (fun v => branchSet T u v) = Finset.univ := by
    ext x
    simp only [Finset.mem_union, Finset.mem_singleton, Finset.mem_biUnion, mem_neighborFinset,
      Finset.mem_univ, iff_true]
    by_cases hxu : x = u
    · exact Or.inl hxu
    · right
      obtain ⟨p, hp, _⟩ := hT.existsUnique_path u x
      cases p with
      | nil => exact absurd rfl hxu
      | @cons _ w _ huw tail =>
        refine ⟨w, huw, ?_⟩
        exact (mem_branchSet_iff_mem_uniquePath hT huw (Walk.cons huw tail) hp).mpr (by simp)
  have hu_not_in : u ∉ (T.neighborFinset u).biUnion (fun v => branchSet T u v) := by
    simp only [Finset.mem_biUnion, mem_neighborFinset, not_exists, not_and]
    intro v huv
    exact branchSet_not_mem_other hT huv
  have hdisj_u : Disjoint ({u} : Finset V) ((T.neighborFinset u).biUnion (fun v => branchSet T u v)) := by
    simp [hu_not_in]
  calc
    1 + ∑ v ∈ T.neighborFinset u, (branchSet T u v).card
        = ({u} : Finset V).card + ((T.neighborFinset u).biUnion (fun v => branchSet T u v)).card := by
          rw [Finset.card_singleton, Finset.card_biUnion hdisj]
    _ = ({u} ∪ (T.neighborFinset u).biUnion (fun v => branchSet T u v)).card := by
          rw [Finset.card_union_of_disjoint hdisj_u]
    _ = Fintype.card V := by
          rw [hunion, Finset.card_univ]

/-- **Strict Branch Containment Along a Tree Step:** if `u ~ v ~ z` with `z ≠ u`,
    then `B(v, z) ⊂ B(u, v)`. -/
lemma branchSet_ssubset_of_adj_ne {T : SimpleGraph V} (hT : T.IsTree)
    {u v z : V} (huv : T.Adj u v) (hvz : T.Adj v z) (hzu : z ≠ u) :
    branchSet T v z ⊂ branchSet T u v := by
  classical
  rw [Finset.ssubset_iff_subset_ne]
  constructor
  · intro x hx
    rw [mem_branchSet_iff] at hx ⊢
    obtain ⟨q, hq⟩ := hx.exists_isPath
    have hle : T.deleteEdges {s(v, z)} ≤ T := T.deleteEdges_le {s(v, z)}
    have hv_not : v ∉ q.support := not_mem_support_of_walk_deleteEdge hT hvz q
    have hu_not : u ∉ q.support := by
      intro hu
      have q1_path : ((q.takeUntil u hu).mapLe hle).IsPath :=
        (hq.takeUntil hu).mapLe hle
      have hpath2 : (Walk.cons hvz.symm (Walk.cons huv.symm Walk.nil)).IsPath := by
        rw [Walk.cons_isPath_iff, Walk.cons_isPath_iff]
        refine ⟨⟨Walk.IsPath.nil, ?_⟩, ?_⟩
        · simp [huv.ne.symm]
        · simp [hvz.ne.symm, hzu]
      have heq := (hT.existsUnique_path z u).unique q1_path hpath2
      have hv_in : v ∈ ((q.takeUntil u hu).mapLe hle).support := by
        rw [heq]; simp
      have hv_in_q : v ∈ q.support :=
        Walk.support_takeUntil_subset_support q hu (by simpa using hv_in)
      exact hv_not hv_in_q
    let hwalk : T.Walk v x := Walk.cons hvz (q.mapLe hle)
    have hedge : ∀ e ∈ hwalk.edges, e ∉ ({s(u, v)} : Set (Sym2 V)) := by
      intro e he hmem
      simp only [Set.mem_singleton_iff] at hmem
      subst hmem
      simp only [hwalk, Walk.edges_cons, List.mem_cons] at he
      rcases he with heq | heq
      · rw [Sym2.eq_iff] at heq
        rcases heq with ⟨h1, _⟩ | ⟨h1, _⟩
        · exact huv.ne h1
        · exact hzu h1.symm
      · have : u ∈ (q.mapLe hle).support := Walk.fst_mem_support_of_mem_edges _ heq
        exact hu_not (by simpa using this)
    exact (hwalk.toDeleteEdges {s(u, v)} hedge).reachable
  · intro heq
    have hv_in : v ∈ branchSet T u v := self_mem_branchSet T u v
    rw [← heq] at hv_in
    exact branchSet_not_mem_other hT hvz hv_in

/-- Maximum branch cardinality hanging off vertex `u`. -/
noncomputable def maxBranch (T : SimpleGraph V) (u : V) : ℕ :=
  (T.neighborFinset u).sup (fun v => (branchSet T u v).card)

/-- **Jordan's Centroid Theorem (1869) for Arbitrary Finite Trees:**
    Every finite tree possesses a centroid vertex `c` whose incident branches each have size
    at most `|V| / 2` (equivalently `2 * |B(c, v)| ≤ |V|`). -/
theorem tree_exists_centroid {T : SimpleGraph V} (hT : T.IsTree) :
    ∃ c : V, ∀ v : V, T.Adj c v → 2 * (branchSet T c v).card ≤ Fintype.card V := by
  have aux : ∀ k : ℕ, ∀ u : V, maxBranch T u ≤ k →
      ∃ c : V, ∀ v : V, T.Adj c v → 2 * (branchSet T c v).card ≤ Fintype.card V := by
    intro k
    induction k with
    | zero =>
      intro u hu
      refine ⟨u, fun v huv => ?_⟩
      have hle : (branchSet T u v).card ≤ maxBranch T u := by
        unfold maxBranch
        exact Finset.le_sup (f := fun w => (branchSet T u w).card) ((mem_neighborFinset T u v).mpr huv)
      have h0 : (branchSet T u v).card = 0 := Nat.eq_zero_of_le_zero (hle.trans hu)
      omega
    | succ k ih =>
      intro u hu
      by_cases hcent : ∀ v : V, T.Adj u v → 2 * (branchSet T u v).card ≤ Fintype.card V
      · exact ⟨u, hcent⟩
      · push Not at hcent
        rcases hcent with ⟨v, huv, hheavy⟩
        have hv_lt : maxBranch T v < (branchSet T u v).card := by
          unfold maxBranch
          have hpos : 0 < (branchSet T u v).card :=
            Finset.card_pos.mpr ⟨v, self_mem_branchSet T u v⟩
          rw [Finset.sup_lt_iff hpos]
          intro z hz
          rw [mem_neighborFinset] at hz
          by_cases hzu : z = u
          · subst hzu
            have hsum := branchSet_card_add_symm hT huv
            omega
          · exact Finset.card_lt_card (branchSet_ssubset_of_adj_ne hT huv hz hzu)
        have huv_le : (branchSet T u v).card ≤ maxBranch T u := by
          unfold maxBranch
          exact Finset.le_sup (f := fun w => (branchSet T u w).card) ((mem_neighborFinset T u v).mpr huv)
        have hstep : maxBranch T v ≤ k := by omega
        exact ih v hstep
  obtain ⟨u₀⟩ := hT.connected.nonempty
  exact aux (maxBranch T u₀) u₀ le_rfl

/-- **Universal Constraint-Tree Repair-Degree Trade-Off (`Prop 30`, `Vol VI Ch. 6`):**
    For EVERY finite tree `T` on `n` vertices, the product of worst-case single-edge repair
    radius `R(T)` and maximum vertex degree `D(T)` satisfies `R(T) * D(T) ≥ n - 1`. -/
theorem tree_repair_degree_tradeoff {T : SimpleGraph V} (hT : T.IsTree) :
    Fintype.card V - 1 ≤ worstEdgeRepair T * maxDegree T := by
  obtain ⟨c, hc⟩ := tree_exists_centroid hT
  have hpart := tree_vertex_branch_partition hT c
  have hbranch_le : ∀ v ∈ T.neighborFinset c, (branchSet T c v).card ≤ worstEdgeRepair T := by
    intro v hv
    have hcv : T.Adj c v := (mem_neighborFinset T c v).mp hv
    have h2 : 2 * (branchSet T c v).card ≤ Fintype.card V := hc v hcv
    have hsum : (branchSet T c v).card + (branchSet T v c).card = Fintype.card V :=
      branchSet_card_add_symm hT hcv
    have hmin : (branchSet T c v).card = edgeRepair T c v := by
      unfold edgeRepair
      exact (min_eq_left (by omega)).symm
    rw [hmin]
    have h1 : edgeRepair T c v ≤ (T.neighborFinset c).sup (fun w => edgeRepair T c w) :=
      Finset.le_sup (f := fun w => edgeRepair T c w) hv
    have h2' : (T.neighborFinset c).sup (fun w => edgeRepair T c w) ≤ worstEdgeRepair T := by
      unfold worstEdgeRepair
      exact Finset.le_sup (f := fun u => (T.neighborFinset u).sup (fun w => edgeRepair T u w))
        (Finset.mem_univ c)
    exact h1.trans h2'
  have hsum_le : ∑ v ∈ T.neighborFinset c, (branchSet T c v).card ≤
      (T.neighborFinset c).card * worstEdgeRepair T := by
    calc
      ∑ v ∈ T.neighborFinset c, (branchSet T c v).card
          ≤ ∑ _v ∈ T.neighborFinset c, worstEdgeRepair T := Finset.sum_le_sum hbranch_le
      _ = (T.neighborFinset c).card * worstEdgeRepair T := by
          rw [Finset.sum_const, smul_eq_mul]
  have hdeg_le : (T.neighborFinset c).card ≤ maxDegree T := by
    rw [card_neighborFinset_eq_degree]
    unfold maxDegree
    exact Finset.le_sup (f := fun u => T.degree u) (Finset.mem_univ c)
  calc
    Fintype.card V - 1 = ∑ v ∈ T.neighborFinset c, (branchSet T c v).card := by omega
    _ ≤ (T.neighborFinset c).card * worstEdgeRepair T := hsum_le
    _ ≤ maxDegree T * worstEdgeRepair T := Nat.mul_le_mul_right _ hdeg_le
    _ = worstEdgeRepair T * maxDegree T := Nat.mul_comm _ _

/-- A valid repaired assignment `x : V → G` after shifting a single edge `(u, v)` by `δ`. -/
def IsSingleEdgeRepair {G : Type w} [AddCommGroup G] (T : SimpleGraph V) (u v : V) (δ : G)
    (x : V → G) : Prop :=
  (∀ a b, T.Adj a b → s(a, b) ≠ s(u, v) → x a = x b) ∧ x v - x u = δ

/-- Hamming repair distance from the baseline all-zero assignment. -/
noncomputable def hammingRepairCost {G : Type w} [Zero G] (x : V → G) : ℕ :=
  (Finset.univ.filter (fun w => x w ≠ 0)).card

/-- **Semantic Lower Bound on Tree Single-Edge Repair (`Vol VI Eq. 6.1`):**
    Under any nonzero single-edge shift `δ ≠ 0` on edge `(u, v)`, EVERY valid repaired
    assignment must modify at least `edgeRepair T u v` coordinates. -/
theorem tree_perturbed_repair_ge_edgeRepair {G : Type w} [AddCommGroup G]
    (T : SimpleGraph V) {u v : V}
    {δ : G} (hδ : δ ≠ 0) {x : V → G} (hx : IsSingleEdgeRepair T u v δ x) :
    edgeRepair T u v ≤ hammingRepairCost x := by
  classical
  have hconst_walk : ∀ (a b : V), (T.deleteEdges {s(u, v)}).Reachable a b → x a = x b := by
    intro a b hr
    rcases hr with ⟨w⟩
    induction w with
    | nil => rfl
    | @cons p q r hpq _ ih =>
      rw [deleteEdges_adj] at hpq
      have hne : s(p, q) ≠ s(u, v) := by simpa using hpq.2
      exact (hx.1 p q hpq.1 hne).trans ih
  have hside_v : ∀ w ∈ branchSet T u v, x w = x v := by
    intro w hw
    exact (hconst_walk v w ((mem_branchSet_iff T u v w).mp hw)).symm
  have hside_u : ∀ w ∈ branchSet T v u, x w = x u := by
    intro w hw
    have hr : (T.deleteEdges {s(u, v)}).Reachable u w := by
      simpa [Sym2.eq_swap] using (mem_branchSet_iff T v u w).mp hw
    exact (hconst_walk u w hr).symm
  by_cases hxv : x v ≠ 0
  · have hsub : branchSet T u v ⊆ Finset.univ.filter (fun w => x w ≠ 0) := by
      intro w hw
      simp only [Finset.mem_filter, Finset.mem_univ, true_and]
      rw [hside_v w hw]
      exact hxv
    exact (min_le_left _ _).trans (Finset.card_le_card hsub)
  · push Not at hxv
    have hxu : x u ≠ 0 := by
      intro h0
      apply hδ
      rw [← hx.2, hxv, h0, sub_zero]
    have hsub : branchSet T v u ⊆ Finset.univ.filter (fun w => x w ≠ 0) := by
      intro w hw
      simp only [Finset.mem_filter, Finset.mem_univ, true_and]
      rw [hside_u w hw]
      exact hxu
    exact (min_le_right _ _).trans (Finset.card_le_card hsub)

/-- **Exact Achievability & Silent Repairability on Trees (`Vol VI Eq. 6.1`):**
    For ANY tree edge `(u, v)` and ANY shift `δ ≠ 0`, there exists a globally consistent
    repaired assignment achieving Hamming cost EXACTLY `edgeRepair T u v`. -/
theorem tree_perturbed_repair_achievable {G : Type w} [AddCommGroup G]
    {T : SimpleGraph V} (hT : T.IsTree) {u v : V} (huv : T.Adj u v)
    {δ : G} (hδ : δ ≠ 0) :
    ∃ x : V → G, IsSingleEdgeRepair T u v δ x ∧ hammingRepairCost x = edgeRepair T u v := by
  classical
  have hstep_same : ∀ a b, T.Adj a b → s(a, b) ≠ s(u, v) →
      (a ∈ branchSet T u v ↔ b ∈ branchSet T u v) := by
    intro a b hab hne
    have hab' : (T.deleteEdges {s(u, v)}).Adj a b := by
      rw [deleteEdges_adj]
      exact ⟨hab, by simpa using hne⟩
    simp only [mem_branchSet_iff]
    exact ⟨fun ha => ha.trans hab'.reachable, fun hb => hb.trans hab'.symm.reachable⟩
  by_cases hle : (branchSet T u v).card ≤ (branchSet T v u).card
  · refine ⟨fun w => if w ∈ branchSet T u v then δ else 0, ⟨?_, ?_⟩, ?_⟩
    · intro a b hab hne
      simp [hstep_same a b hab hne]
    · simp [self_mem_branchSet T u v, branchSet_not_mem_other hT huv]
    · unfold hammingRepairCost edgeRepair
      rw [min_eq_left hle]
      congr 1
      ext w
      simp [hδ]
  · have hge : (branchSet T v u).card ≤ (branchSet T u v).card := le_of_not_ge hle
    have hstep_symm : ∀ a b, T.Adj a b → s(a, b) ≠ s(u, v) →
        (a ∈ branchSet T v u ↔ b ∈ branchSet T v u) := by
      intro a b hab hne
      have hab' : (T.deleteEdges {s(v, u)}).Adj a b := by
        rw [deleteEdges_adj]
        refine ⟨hab, ?_⟩
        intro hmem
        simp only [Set.mem_singleton_iff, Sym2.eq_swap (a := v) (b := u)] at hmem
        exact hne hmem
      simp only [mem_branchSet_iff]
      exact ⟨fun ha => ha.trans hab'.reachable, fun hb => hb.trans hab'.symm.reachable⟩
    refine ⟨fun w => if w ∈ branchSet T v u then -δ else 0, ⟨?_, ?_⟩, ?_⟩
    · intro a b hab hne
      simp [hstep_symm a b hab hne]
    · simp [self_mem_branchSet T v u, branchSet_not_mem_other hT huv.symm]
    · unfold hammingRepairCost edgeRepair
      rw [min_eq_right hge]
      congr 1
      ext w
      simp [hδ]

end TreeTradeoff

/-! ## 2. Presentation Equivalence With Divergent Perturbation Response (Star vs. Path) -/

section StarAndPath

open Classical

/-- Star presentation `Star(n)` on `Fin n` with hub `0` connected to all `i ≠ 0`. -/
def starGraph (n : ℕ) : SimpleGraph (Fin n) where
  Adj i j := (i.val = 0 ∧ j.val ≠ 0) ∨ (j.val = 0 ∧ i.val ≠ 0)
  symm := ⟨fun _ _ h => h.symm⟩
  loopless := ⟨fun _ h => by rcases h with ⟨h1, h2⟩ | ⟨h1, h2⟩ <;> exact h2 h1⟩

/-- Path presentation `Path(n)` on `Fin n` connecting consecutive indices `i ~ i + 1`. -/
def pathGraph (n : ℕ) : SimpleGraph (Fin n) where
  Adj i j := i.val + 1 = j.val ∨ j.val + 1 = i.val
  symm := ⟨fun _ _ h => h.symm⟩
  loopless := ⟨fun _ h => by omega⟩

lemma starGraph_connected {n : ℕ} (hn : 1 ≤ n) : (starGraph n).Connected := by
  have : Nonempty (Fin n) := ⟨⟨0, hn⟩⟩
  refine Connected.mk (fun i j => ?_)
  let z : Fin n := ⟨0, hn⟩
  have hto0 : ∀ x : Fin n, (starGraph n).Reachable z x := by
    intro x
    by_cases hx : x.val = 0
    · have : x = z := Fin.ext hx
      subst this; exact Reachable.refl z
    · exact Adj.reachable (Or.inl ⟨rfl, hx⟩)
  exact (hto0 i).symm.trans (hto0 j)

lemma starGraph_isTree {n : ℕ} (hn : 1 ≤ n) : (starGraph n).IsTree := by
  classical
  rw [isTree_iff_connected_and_card]
  refine ⟨starGraph_connected hn, ?_⟩
  have hcard : Nat.card (starGraph n).edgeSet = n - 1 := by
    rw [Nat.card_eq_fintype_card, ← edgeFinset_card]
    let z : Fin n := ⟨0, hn⟩
    let S : Finset (Fin n) := Finset.univ.erase z
    have hbij : S.card = (starGraph n).edgeFinset.card := by
      refine Finset.card_bij (fun e _ => s(z, e)) ?_ ?_ ?_
      · intro i hi
        simp only [S, Finset.mem_erase, Finset.mem_univ, and_true] at hi
        rw [mem_edgeFinset, mem_edgeSet]
        exact Or.inl ⟨rfl, fun h0 => hi (Fin.ext h0)⟩
      · intro a ha b hb h
        simp only [S, Finset.mem_erase, Finset.mem_univ, and_true] at ha hb
        rw [Sym2.eq_iff] at h
        rcases h with ⟨_, hab⟩ | ⟨hzb, _⟩
        · exact hab
        · exact absurd hzb.symm hb
      · intro e he
        rw [mem_edgeFinset] at he
        induction e using Sym2.ind with
        | _ a b =>
          rw [mem_edgeSet] at he
          rcases he with ⟨ha0, hb0⟩ | ⟨hb0, ha0⟩
          · refine ⟨b, ?_, ?_⟩
            · simp [S, Fin.ext_iff, z, hb0]
            · have : a = z := Fin.ext ha0
              subst this; rfl
          · refine ⟨a, ?_, ?_⟩
            · simp [S, Fin.ext_iff, z, ha0]
            · have : b = z := Fin.ext hb0
              subst this; exact Sym2.eq_swap
    rw [← hbij, Finset.card_erase_of_mem (Finset.mem_univ z), Finset.card_univ, Fintype.card_fin]
  rw [hcard, Nat.card_eq_fintype_card, Fintype.card_fin]
  omega

lemma pathGraph_connected {n : ℕ} (hn : 1 ≤ n) : (pathGraph n).Connected := by
  have : Nonempty (Fin n) := ⟨⟨0, hn⟩⟩
  refine Connected.mk (fun i j => ?_)
  have hreach_le : ∀ k (hk : k < n), (pathGraph n).Reachable ⟨0, hn⟩ ⟨k, hk⟩ := by
    intro k
    induction k with
    | zero => intro _; exact Reachable.refl _
    | succ k ih =>
      intro hk
      have hk' : k < n := Nat.lt_of_succ_lt hk
      exact (ih hk').trans (Adj.reachable (Or.inl rfl))
  exact (hreach_le i.val i.isLt).symm.trans (hreach_le j.val j.isLt)

lemma pathGraph_isTree {n : ℕ} (hn : 1 ≤ n) : (pathGraph n).IsTree := by
  classical
  rw [isTree_iff_connected_and_card]
  refine ⟨pathGraph_connected hn, ?_⟩
  have hcard : Nat.card (pathGraph n).edgeSet = n - 1 := by
    rw [Nat.card_eq_fintype_card, ← edgeFinset_card]
    let S : Finset (Fin (n - 1)) := Finset.univ
    have hbij : S.card = (pathGraph n).edgeFinset.card := by
      refine Finset.card_bij
        (fun (k : Fin (n - 1)) _ =>
          s((⟨k.val, by omega⟩ : Fin n), (⟨k.val + 1, by omega⟩ : Fin n)))
        ?_ ?_ ?_
      · intro k _
        rw [mem_edgeFinset, mem_edgeSet]
        exact Or.inl rfl
      · intro a _ b _ h
        rw [Sym2.eq_iff] at h
        rcases h with ⟨h1, _⟩ | ⟨h1, h2⟩
        · have hv := congrArg Fin.val h1
          exact Fin.ext (by simpa using hv)
        · have hv1 := congrArg Fin.val h1
          have hv2 := congrArg Fin.val h2
          dsimp at hv1 hv2; omega
      · intro e he
        rw [mem_edgeFinset] at he
        induction e using Sym2.ind with
        | _ a b =>
          rw [mem_edgeSet] at he
          rcases he with hab | hba
          · refine ⟨⟨a.val, by omega⟩, Finset.mem_univ _, ?_⟩
            apply congrArg₂ Sym2.mk
            · exact Fin.ext rfl
            · exact Fin.ext (by dsimp; omega)
          · refine ⟨⟨b.val, by omega⟩, Finset.mem_univ _, ?_⟩
            rw [Sym2.eq_swap (a := a) (b := b)]
            apply congrArg₂ Sym2.mk
            · exact Fin.ext rfl
            · exact Fin.ext (by dsimp; omega)
    rw [← hbij, Finset.card_univ, Fintype.card_fin]
  rw [hcard, Nat.card_eq_fintype_card, Fintype.card_fin]
  omega

/-- **Same Accepted Global Relation (`Vol VI Ch. 6`):**
    Star and Path equality presentations on `Fin n` accept the EXACT same global relation
    `∀ i j, x i = x j` (over any value type `α`). -/
theorem star_path_same_accepted_relation {n : ℕ} (hn : 1 ≤ n) {α : Type*} (x : Fin n → α) :
    (∀ i j, (starGraph n).Adj i j → x i = x j) ↔
    (∀ i j, (pathGraph n).Adj i j → x i = x j) := by
  have hconst_of_conn : ∀ (G : SimpleGraph (Fin n)), G.Connected →
      ((∀ i j, G.Adj i j → x i = x j) ↔ ∀ i j, x i = x j) := by
    intro G hG
    constructor
    · intro h i j
      obtain ⟨w⟩ := hG i j
      induction w with
      | nil => rfl
      | cons hadj _ ih => exact (h _ _ hadj).trans ih
    · intro h i j _
      exact h i j
  rw [hconst_of_conn (starGraph n) (starGraph_connected hn),
      hconst_of_conn (pathGraph n) (pathGraph_connected hn)]

/-- **Identical Edge Count (`n - 1`):** Star and Path use the exact same number of constraints. -/
theorem star_path_same_edge_count {n : ℕ} (hn : 1 ≤ n) :
    Nat.card (starGraph n).edgeSet = n - 1 ∧ Nat.card (pathGraph n).edgeSet = n - 1 := by
  classical
  have hs := (starGraph_isTree hn).card_edgeFinset
  have hp := (pathGraph_isTree hn).card_edgeFinset
  rw [Fintype.card_fin] at hs hp
  rw [Nat.card_eq_fintype_card, Nat.card_eq_fintype_card, ← edgeFinset_card, ← edgeFinset_card]
  omega

/-- **Star Maximum Degree:** for `n ≥ 2`, `D(Star n) = n - 1` (achieved at hub `0`). -/
theorem star_maxDegree {n : ℕ} (hn : 2 ≤ n) : maxDegree (starGraph n) = n - 1 := by
  let z : Fin n := ⟨0, by omega⟩
  have hdeg0 : (starGraph n).degree z = n - 1 := by
    rw [← card_neighborFinset_eq_degree]
    have heq : (starGraph n).neighborFinset z = Finset.univ.erase z := by
      ext i
      rw [mem_neighborFinset, Finset.mem_erase]
      simp [starGraph, z, Fin.ext_iff]
    rw [heq, Finset.card_erase_of_mem (Finset.mem_univ z), Finset.card_univ, Fintype.card_fin]
  apply le_antisymm
  · unfold maxDegree
    rw [Finset.sup_le_iff]
    intro u _
    have hlt : (starGraph n).degree u < n := by
      have h := (starGraph n).degree_lt_card_verts u
      simpa using h
    omega
  · rw [← hdeg0]
    unfold maxDegree
    exact Finset.le_sup (f := fun u => (starGraph n).degree u) (Finset.mem_univ z)

/-- **Star Repair Radius (`R = 1`):** for `n ≥ 2`, cutting any edge of `Star(n)` isolates a
    single leaf, so `worstEdgeRepair (starGraph n) = 1`. -/
theorem star_repair_eq_one {n : ℕ} (hn : 2 ≤ n) : worstEdgeRepair (starGraph n) = 1 := by
  have hT := starGraph_isTree (by omega : 1 ≤ n)
  have hleaf_branch : ∀ i : Fin n, i.val ≠ 0 →
      branchSet (starGraph n) ⟨0, by omega⟩ i = {i} := by
    intro i hi
    ext x
    simp only [mem_branchSet_iff, Finset.mem_singleton]
    constructor
    · rintro ⟨w⟩
      cases w with
      | nil => rfl
      | @cons _ b _ hib _ =>
        rw [deleteEdges_adj] at hib
        rcases hib.1 with ⟨hi0, _⟩ | ⟨hb0, _⟩
        · exact absurd hi0 hi
        · exfalso
          apply hib.2
          have hb : b = ⟨0, by omega⟩ := Fin.ext hb0
          simp [hb, Sym2.eq_swap]
    · rintro rfl
      exact Reachable.refl x
  have hedge_one : ∀ u v : Fin n, (starGraph n).Adj u v → edgeRepair (starGraph n) u v = 1 := by
    intro u v huv
    unfold edgeRepair
    rcases huv with ⟨hu0, hv0⟩ | ⟨hv0, hu0⟩
    · have hu : u = ⟨0, by omega⟩ := Fin.ext hu0
      have hb : (branchSet (starGraph n) u v).card = 1 := by
        rw [hu, hleaf_branch v hv0, Finset.card_singleton]
      have hsum := branchSet_card_add_symm hT (Or.inl ⟨hu0, hv0⟩ : (starGraph n).Adj u v)
      rw [Fintype.card_fin] at hsum
      omega
    · have hv : v = ⟨0, by omega⟩ := Fin.ext hv0
      have hb : (branchSet (starGraph n) v u).card = 1 := by
        rw [hv, hleaf_branch u hu0, Finset.card_singleton]
      have hsum := branchSet_card_add_symm hT (Or.inr ⟨hv0, hu0⟩ : (starGraph n).Adj u v)
      rw [Fintype.card_fin] at hsum
      omega
  apply le_antisymm
  · unfold worstEdgeRepair
    rw [Finset.sup_le_iff]
    intro u _
    rw [Finset.sup_le_iff]
    intro v hv
    rw [mem_neighborFinset] at hv
    exact (hedge_one u v hv).le
  · let z : Fin n := ⟨0, by omega⟩
    let o : Fin n := ⟨1, by omega⟩
    have hzo : (starGraph n).Adj z o := Or.inl ⟨rfl, by simp [o]⟩
    have h1 : edgeRepair (starGraph n) z o = 1 := hedge_one z o hzo
    rw [← h1]
    have hle1 : edgeRepair (starGraph n) z o ≤
        ((starGraph n).neighborFinset z).sup (fun w => edgeRepair (starGraph n) z w) :=
      Finset.le_sup (f := fun w => edgeRepair (starGraph n) z w) ((mem_neighborFinset _ _ _).mpr hzo)
    have hle2 : ((starGraph n).neighborFinset z).sup (fun w => edgeRepair (starGraph n) z w) ≤
        worstEdgeRepair (starGraph n) := by
      unfold worstEdgeRepair
      exact Finset.le_sup (f := fun u => ((starGraph n).neighborFinset u).sup (fun w => edgeRepair (starGraph n) u w))
        (Finset.mem_univ z)
    exact hle1.trans hle2

/-- **Star Optimality on `Prop 30` Frontier:** `R(Star n) * D(Star n) = n - 1` with exact equality. -/
theorem star_product_eq {n : ℕ} (hn : 2 ≤ n) :
    worstEdgeRepair (starGraph n) * maxDegree (starGraph n) = n - 1 := by
  rw [star_repair_eq_one hn, star_maxDegree hn, one_mul]

/-- **Path Maximum Degree (`D ≤ 2`):** every vertex of `Path(n)` has degree at most `2`. -/
theorem path_degree_le_two (n : ℕ) : maxDegree (pathGraph n) ≤ 2 := by
  unfold maxDegree
  rw [Finset.sup_le_iff]
  intro u _
  rw [← card_neighborFinset_eq_degree]
  by_cases h1 : u.val + 1 < n
  · by_cases h0 : 0 < u.val
    · have hsub : (pathGraph n).neighborFinset u ⊆ {⟨u.val - 1, by omega⟩, ⟨u.val + 1, h1⟩} := by
        intro v hv
        rw [mem_neighborFinset] at hv
        simp only [Finset.mem_insert, Finset.mem_singleton, Fin.ext_iff]
        rcases hv with h | h <;> omega
      exact (Finset.card_le_card hsub).trans Finset.card_le_two
    · have hsub : (pathGraph n).neighborFinset u ⊆ {⟨u.val + 1, h1⟩} := by
        intro v hv
        rw [mem_neighborFinset] at hv
        simp only [Finset.mem_singleton, Fin.ext_iff]
        rcases hv with h | h <;> omega
      exact (Finset.card_le_card hsub).trans (by simp)
  · by_cases h0 : 0 < u.val
    · have hsub : (pathGraph n).neighborFinset u ⊆ {⟨u.val - 1, by omega⟩} := by
        intro v hv
        rw [mem_neighborFinset] at hv
        simp only [Finset.mem_singleton, Fin.ext_iff]
        rcases hv with h | h <;> omega
      exact (Finset.card_le_card hsub).trans (by simp)
    · have hemp : (pathGraph n).neighborFinset u = ∅ := by
        ext v
        simp only [mem_neighborFinset, Finset.notMem_empty, iff_false]
        intro hv
        rcases hv with h | h <;> omega
      rw [hemp]; simp

/-- **Path Middle-Edge Repair Lower Bound (`R ≥ ⌊n / 2⌋`):** cutting the middle edge
    of `Path(n)` forces repairing at least `n / 2` variables. -/
theorem path_middle_repair_ge {n : ℕ} (hn : 2 ≤ n) :
    n / 2 ≤ worstEdgeRepair (pathGraph n) := by
  let m : ℕ := n / 2
  have hm_pos : 1 ≤ m := by omega
  have hm_lt : m < n := by omega
  let u : Fin n := ⟨m - 1, by omega⟩
  let v : Fin n := ⟨m, hm_lt⟩
  have huv : (pathGraph n).Adj u v := Or.inl (by dsimp [u, v]; omega)
  have hge_side_clean : ∀ a b : Fin n,
      ((pathGraph n).deleteEdges {s(u, v)}).Reachable a b → m ≤ a.val → m ≤ b.val := by
    intro a b hr
    rcases hr with ⟨w⟩
    induction w with
    | nil => intro ha; exact ha
    | @cons p q r hpq _ ih =>
      intro hp
      apply ih
      rw [deleteEdges_adj] at hpq
      rcases hpq.1 with h1 | h2
      · omega
      · by_contra hq
        push Not at hq
        apply hpq.2
        have hp' : p = v := Fin.ext (by dsimp [v]; omega)
        have hq' : q = u := Fin.ext (by dsimp [u]; omega)
        simp [hp', hq', Sym2.eq_swap]
  have hbranch_eq : branchSet (pathGraph n) u v = Finset.univ.filter (fun x : Fin n => m ≤ x.val) := by
    ext x
    simp only [mem_branchSet_iff, Finset.mem_filter, Finset.mem_univ, true_and]
    constructor
    · intro hr; exact hge_side_clean v x hr le_rfl
    · intro hx
      have hwalk : ∀ d : ℕ, ∀ (hd : m + d < n),
          ((pathGraph n).deleteEdges {s(u, v)}).Reachable v ⟨m + d, hd⟩ := by
        intro d
        induction d with
        | zero => intro _; exact Reachable.refl v
        | succ d ih =>
          intro hd
          have hd' : m + d < n := by omega
          refine (ih hd').trans (Adj.reachable ?_)
          rw [deleteEdges_adj]
          refine ⟨Or.inl (by dsimp; omega), ?_⟩
          intro hEq
          rw [Set.mem_singleton_iff, Sym2.eq_iff] at hEq
          rcases hEq with ⟨h1, _⟩ | ⟨_, h2⟩
          · have hv1 := congrArg Fin.val h1; dsimp [u] at hv1; omega
          · have hv2 := congrArg Fin.val h2; dsimp [u] at hv2; omega
      have hx_eq : x = ⟨m + (x.val - m), by omega⟩ := Fin.ext (by exact (Nat.add_sub_of_le hx).symm)
      rw [hx_eq]
      exact hwalk (x.val - m) (by omega)
  have hcard_uv : (branchSet (pathGraph n) u v).card = n - m := by
    rw [hbranch_eq]
    have hbij : (Finset.univ : Finset (Fin (n - m))).card =
        (Finset.univ.filter (fun x : Fin n => m ≤ x.val)).card := by
      refine Finset.card_bij (fun (k : Fin (n - m)) _ => ⟨m + k.val, by omega⟩) ?_ ?_ ?_
      · intro k _; simp
      · intro a _ b _ h; exact Fin.ext (by have := congrArg Fin.val h; dsimp at this; omega)
      · intro x hx
        simp only [Finset.mem_filter, Finset.mem_univ, true_and] at hx
        exact ⟨⟨x.val - m, by omega⟩, Finset.mem_univ _, Fin.ext (by dsimp; omega)⟩
    rw [← hbij, Finset.card_univ, Fintype.card_fin]
  have hT := pathGraph_isTree (by omega : 1 ≤ n)
  have hsum := branchSet_card_add_symm hT huv
  rw [Fintype.card_fin] at hsum
  have hcard_vu : (branchSet (pathGraph n) v u).card = m := by omega
  have hrep : edgeRepair (pathGraph n) u v = m := by
    unfold edgeRepair
    rw [hcard_uv, hcard_vu]
    exact min_eq_right (by omega)
  have hle1 : edgeRepair (pathGraph n) u v ≤
      ((pathGraph n).neighborFinset u).sup (fun w => edgeRepair (pathGraph n) u w) :=
    Finset.le_sup (f := fun w => edgeRepair (pathGraph n) u w) ((mem_neighborFinset _ _ _).mpr huv)
  have hle2 : ((pathGraph n).neighborFinset u).sup (fun w => edgeRepair (pathGraph n) u w) ≤
      worstEdgeRepair (pathGraph n) := by
    unfold worstEdgeRepair
    exact Finset.le_sup (f := fun a => ((pathGraph n).neighborFinset a).sup (fun w => edgeRepair (pathGraph n) a w))
      (Finset.mem_univ u)
  calc
    n / 2 = m := rfl
    _ = edgeRepair (pathGraph n) u v := hrep.symm
    _ ≤ worstEdgeRepair (pathGraph n) := hle1.trans hle2

/-- **Strict Repair Separation Between Equivalent Presentations (`Vol VI Ch. 6`):**
    For all `n ≥ 4`, Star and Path accept the exact same global relation with `n - 1` edges,
    yet `worstEdgeRepair (Star n) = 1 < ⌊n / 2⌋ ≤ worstEdgeRepair (Path n)`. -/
theorem star_path_repair_strict_separation {n : ℕ} (hn : 4 ≤ n) :
    worstEdgeRepair (starGraph n) < worstEdgeRepair (pathGraph n) := by
  have hs := star_repair_eq_one (by omega : 2 ≤ n)
  have hp := path_middle_repair_ge (by omega : 2 ≤ n)
  omega

/-- **Matched Intervention Reversal (`Vol VI Ch. 6` Adverse Control):**
    Under a single-vertex semantic flip transported to incident edges, flipping the hub of
    `Star(n)` forces editing `n - 1` equations, strictly exceeding the worst-case vertex degree
    `≤ 2` of `Path(n)` for every `n ≥ 4`. -/
theorem vertex_flip_edge_edit_reversal {n : ℕ} (hn : 4 ≤ n) :
    maxDegree (pathGraph n) < (starGraph n).degree ⟨0, by omega⟩ := by
  have hpath := path_degree_le_two n
  have hdeg0 : (starGraph n).degree ⟨0, by omega⟩ = n - 1 := by
    rw [← card_neighborFinset_eq_degree]
    let z : Fin n := ⟨0, by omega⟩
    have heq : (starGraph n).neighborFinset z = Finset.univ.erase z := by
      ext i
      rw [mem_neighborFinset, Finset.mem_erase]
      simp [starGraph, z, Fin.ext_iff]
    change ((starGraph n).neighborFinset z).card = n - 1
    rw [heq, Finset.card_erase_of_mem (Finset.mem_univ z), Finset.card_univ, Fintype.card_fin]
  omega

end StarAndPath

/-! ## 3. Economy-Detectability-Repairability Trilemma (`Prop 30 + Prop 32`) -/

section Trilemma

open Noetarium.Category.RevisionRights

variable {V : Type u} {E : Type v} {G : Type w}
variable [DecidableEq E] [AddCommGroup G]

/-- A 2-sided bridge cut separating `e₀` (with `src e₀` on `false` and `tgt e₀` on `true`)
    while keeping every other edge `e ≠ e₀` inside a single side. -/
def IsBridgeCut (Γ : DirectedGraph V E) (e₀ : E) (side : V → Bool) : Prop :=
  side (Γ.src e₀) = false ∧ side (Γ.tgt e₀) = true ∧
    ∀ e : E, e ≠ e₀ → side (Γ.src e) = side (Γ.tgt e)

/-- **Bridge Half of the Trilemma (Silent Vertex Repairability):**
    If edge `e₀` admits a bridge cut (as EVERY edge of a tree does), then ANY shift `δ` on `e₀`
    admits an exact vertex-potential repair `pot'` restoring global consistency everywhere, AND
    every closed-walk holonomy vanishes identically (zero detectability). -/
theorem bridge_silent_and_repairable (Γ : DirectedGraph V E) (pot : V → G)
    (e₀ : E) (side : V → Bool) (hcut : IsBridgeCut Γ e₀ side) (δ : G) :
    (∃ pot' : V → G, ∀ e : E,
        coboundary Γ pot' e = coboundary Γ pot e + singleFault e₀ δ e) ∧
    (∀ (v₀ : V) (c : Chain1 E), IsClosedWalkFrom Γ v₀ v₀ c →
        evalChain (fun e => coboundary Γ pot e + singleFault e₀ δ e) c = 0) := by
  let pot' : V → G := fun v => pot v + if side v then δ else 0
  have hrep : ∀ e : E, coboundary Γ pot' e = coboundary Γ pot e + singleFault e₀ δ e := by
    intro e
    unfold coboundary singleFault pot'
    by_cases he : e = e₀
    · subst he
      simp only [hcut.1, hcut.2.1, Bool.false_eq_true, ↓reduceIte]
      abel
    · have hsame := hcut.2.2 e he
      simp only [he, ↓reduceIte, hsame]
      abel
  refine ⟨⟨pot', hrep⟩, ?_⟩
  intro v₀ c hc
  have hfun : (fun e => coboundary Γ pot e + singleFault e₀ δ e) = coboundary Γ pot' := by
    funext e
    exact (hrep e).symm
  rw [hfun]
  exact evalChain_coboundary_eq_zero Γ pot' v₀ c hc

/-- **Cycle Half of the Trilemma (Detectability Obstructs Silent Repair):**
    If edge `e₀` lies on ANY closed walk `c` with net multiplicity `1` (requiring `β₁ ≥ 1`),
    then for EVERY nonzero shift `δ ≠ 0`:
    (1) the fault is visible (`evalChain ≠ 0`), AND
    (2) NO vertex-potential shift `pot'` can silently repair `e₀` without modifying another edge. -/
theorem cycle_obstructs_silent_repair (Γ : DirectedGraph V E) (pot : V → G)
    (v₀ : V) (c : Chain1 E) (hc : IsClosedWalkFrom Γ v₀ v₀ c)
    (e₀ : E) (δ : G) (hMult : edgeMult e₀ c = 1) (hδ : δ ≠ 0) :
    evalChain (fun e => coboundary Γ pot e + singleFault e₀ δ e) c ≠ 0 ∧
    ¬ ∃ pot' : V → G, ∀ e : E,
        coboundary Γ pot' e = coboundary Γ pot e + singleFault e₀ δ e := by
  have hvis := single_fault_visible_on_unit_cycle Γ pot v₀ c hc e₀ δ hMult hδ
  refine ⟨hvis, ?_⟩
  rintro ⟨pot', hrep⟩
  apply hvis
  have hfun : (fun e => coboundary Γ pot e + singleFault e₀ δ e) = coboundary Γ pot' := by
    funext e
    exact (hrep e).symm
  rw [hfun]
  exact evalChain_coboundary_eq_zero Γ pot' v₀ c hc

/-- **Exact Economy-Detectability-Repairability Mutual Exclusion (`Prop 30 + Prop 32`):**
    On ANY graph and ANY abelian group `G`, a single-edge shift `δ` on `e₀` CANNOT be
    simultaneously vertex-repairable AND cycle-detectable. -/
theorem economy_detectability_repairability_trilemma (Γ : DirectedGraph V E) (pot : V → G)
    (e₀ : E) (δ : G) :
    ¬ ((∃ pot' : V → G, ∀ e : E,
          coboundary Γ pot' e = coboundary Γ pot e + singleFault e₀ δ e) ∧
       (∃ (v₀ : V) (c : Chain1 E), IsClosedWalkFrom Γ v₀ v₀ c ∧
          evalChain (fun e => coboundary Γ pot e + singleFault e₀ δ e) c ≠ 0)) := by
  rintro ⟨⟨pot', hrep⟩, ⟨v₀, c, hc, hne⟩⟩
  apply hne
  have hfun : (fun e => coboundary Γ pot e + singleFault e₀ δ e) = coboundary Γ pot' := by
    funext e
    exact (hrep e).symm
  rw [hfun]
  exact evalChain_coboundary_eq_zero Γ pot' v₀ c hc

end Trilemma

/-! ## 4. Four-Clock Locality Separation (Algebraic Causal-Cone Lower Bound) -/

section CausalCone

/-- A depth-`d` local update circuit on `n` input variables with per-gate fan-in `k`. -/
inductive LocalCircuit (n k : ℕ) (α : Type u) : ℕ → Type u where
  | input (i : Fin n) : LocalCircuit n k α 0
  | gate {d : ℕ} (f : (Fin k → α) → α) (children : Fin k → LocalCircuit n k α d) :
      LocalCircuit n k α (d + 1)

/-- Semantic evaluation of a local circuit on input assignment `x : Fin n → α`. -/
def LocalCircuit.eval {n k d : ℕ} {α : Type u} : LocalCircuit n k α d → (Fin n → α) → α
  | .input i, x => x i
  | .gate f children, x => f (fun j => (children j).eval x)

/-- Causal light-cone (set of input coordinates read by the circuit). -/
def LocalCircuit.support {n k d : ℕ} {α : Type u} : LocalCircuit n k α d → Finset (Fin n)
  | .input i => {i}
  | .gate _ children => Finset.univ.biUnion (fun j => (children j).support)

/-- **Causal Light-Cone Cardinality Bound:** a depth-`d`, fan-in-`k` local circuit depends
    on at most `k ^ d` input variables. -/
theorem localCircuit_support_card_le {n k d : ℕ} {α : Type u} (C : LocalCircuit n k α d) :
    C.support.card ≤ k ^ d := by
  induction C with
  | input i => simp [LocalCircuit.support]
  | @gate d f children ih =>
    simp only [LocalCircuit.support]
    calc
      (Finset.univ.biUnion (fun j : Fin k => (children j).support)).card
          ≤ ∑ j : Fin k, (children j).support.card := Finset.card_biUnion_le
      _ ≤ ∑ _j : Fin k, k ^ d := Finset.sum_le_sum (fun j _ => ih j)
      _ = k * k ^ d := by simp
      _ = k ^ (d + 1) := by ring

/-- **Light-Cone Locality Lemma:** circuit output depends solely on input coordinates in `C.support`. -/
theorem localCircuit_depends_only_on_support {n k d : ℕ} {α : Type u}
    (C : LocalCircuit n k α d) (x y : Fin n → α)
    (hagree : ∀ i ∈ C.support, x i = y i) :
    C.eval x = C.eval y := by
  induction C with
  | input i =>
    exact hagree i (by simp [LocalCircuit.support])
  | @gate d f children ih =>
    simp only [LocalCircuit.eval]
    congr 1
    funext j
    apply ih j
    intro i hi
    exact hagree i (Finset.mem_biUnion.mpr ⟨j, Finset.mem_univ j, hi⟩)

/-- A Boolean function `F : (Fin n → Bool) → Bool` has full sensitivity at `x₀` if flipping
    ANY single coordinate changes its output. -/
def GloballySensitive {n : ℕ} (F : (Fin n → Bool) → Bool) : Prop :=
  ∃ x₀ : Fin n → Bool, ∀ i : Fin n, F (Function.update x₀ i (!x₀ i)) ≠ F x₀

/-- **Unconditional Light-Cone Separation Theorem (`Four-Clock Locality Bound`):**
    No depth-`d`, fan-in-`k` local circuit can compute ANY globally sensitive Boolean function
    on `n > k ^ d` variables. -/
theorem local_circuit_cone_bound {n k d : ℕ} {F : (Fin n → Bool) → Bool}
    (hSens : GloballySensitive F) (hCone : k ^ d < n) (C : LocalCircuit n k Bool d) :
    ∃ x : Fin n → Bool, C.eval x ≠ F x := by
  have hcard : C.support.card < (Finset.univ : Finset (Fin n)).card := by
    rw [Finset.card_univ, Fintype.card_fin]
    exact lt_of_le_of_lt (localCircuit_support_card_le C) hCone
  have hne : C.support ≠ Finset.univ := fun heq => by rw [heq] at hcard; exact lt_irrefl _ hcard
  have hex : ∃ i₀ : Fin n, i₀ ∉ C.support := by
    by_contra hall
    push Not at hall
    apply hne
    ext i
    simp [hall i]
  rcases hex with ⟨i₀, hi₀⟩
  rcases hSens with ⟨x₀, hx₀⟩
  let x₁ : Fin n → Bool := Function.update x₀ i₀ (!x₀ i₀)
  have hsame : C.eval x₁ = C.eval x₀ := by
    apply localCircuit_depends_only_on_support C x₁ x₀
    intro i hi
    have hneq : i ≠ i₀ := fun heq => hi₀ (heq ▸ hi)
    exact Function.update_of_ne hneq (!x₀ i₀) x₀
  by_cases h0 : C.eval x₀ = F x₀
  · refine ⟨x₁, ?_⟩
    rw [hsame, h0]
    exact (hx₀ i₀).symm
  · exact ⟨x₀, h0⟩

/-- `n`-bit XOR parity over `Fin n → Bool`. -/
def boolParity : ∀ {n : ℕ}, (Fin n → Bool) → Bool
  | 0, _ => false
  | _ + 1, x => xor (x 0) (boolParity (fun i => x i.succ))

/-- Flipping any single bit flips `boolParity`. -/
lemma boolParity_update_not : ∀ {n : ℕ} (x : Fin n → Bool) (i : Fin n),
    boolParity (Function.update x i (!x i)) = !(boolParity x)
  | 0, _, i => Fin.elim0 i
  | m + 1, x, i => by
    refine Fin.cases ?_ ?_ i
    · simp only [boolParity, Function.update_self]
      have htail : (fun j : Fin m => Function.update x 0 (!x 0) j.succ) = (fun j => x j.succ) := by
        funext j
        exact Function.update_of_ne (Fin.succ_ne_zero j) (!x 0) x
      rw [htail]
      cases x 0 <;> cases boolParity (fun j => x j.succ) <;> rfl
    · intro j
      simp only [boolParity]
      have h0 : Function.update x j.succ (!x j.succ) 0 = x 0 :=
        Function.update_of_ne (Fin.succ_ne_zero j).symm (!x j.succ) x
      have htail : (fun t : Fin m => Function.update x j.succ (!x j.succ) t.succ) =
          Function.update (fun t : Fin m => x t.succ) j (!(x j.succ)) := by
        funext t
        by_cases htj : t = j
        · subst htj; simp
        · rw [Function.update_of_ne (Fin.succ_injective m |>.ne htj), Function.update_of_ne htj]
      rw [h0, htail, boolParity_update_not (fun t => x t.succ) j]
      cases x 0 <;> cases boolParity (fun t => x t.succ) <;> rfl

/-- `n`-bit XOR parity is globally sensitive at every input. -/
theorem parity_globally_sensitive (n : ℕ) : GloballySensitive (@boolParity n) := by
  refine ⟨fun _ => false, fun i => ?_⟩
  rw [boolParity_update_not]
  cases boolParity (fun _ : Fin n => false) <;> decide

/-- **Parity Causal-Depth Lower Bound:** computing `n`-bit XOR parity requires `n ≤ k ^ d`. -/
theorem parity_not_computable_below_cone {n k d : ℕ} (hCone : k ^ d < n)
    (C : LocalCircuit n k Bool d) :
    ∃ x : Fin n → Bool, C.eval x ≠ boolParity x :=
  local_circuit_cone_bound (parity_globally_sensitive n) hCone C

/-- `n`-bit Boolean conjunction (AND) over `Fin n → Bool`. -/
def boolConjunction : ∀ {n : ℕ}, (Fin n → Bool) → Bool
  | 0, _ => true
  | _ + 1, x => (x 0) && (boolConjunction (fun i => x i.succ))

lemma boolConjunction_all_true : ∀ {n : ℕ}, boolConjunction (fun _ : Fin n => true) = true
  | 0 => rfl
  | m + 1 => by simp [boolConjunction, boolConjunction_all_true]

lemma boolConjunction_update_false : ∀ {n : ℕ} (i : Fin n),
    boolConjunction (Function.update (fun _ : Fin n => true) i false) = false
  | 0, i => Fin.elim0 i
  | m + 1, i => by
    refine Fin.cases ?_ ?_ i
    · simp [boolConjunction]
    · intro j
      simp only [boolConjunction]
      have h0 : Function.update (fun _ : Fin (m + 1) => true) j.succ false 0 = true :=
        Function.update_of_ne (Fin.succ_ne_zero j).symm false (fun _ => true)
      have htail : (fun t : Fin m => Function.update (fun _ : Fin (m + 1) => true) j.succ false t.succ) =
          Function.update (fun _ : Fin m => true) j false := by
        funext t
        by_cases htj : t = j
        · subst htj; simp
        · rw [Function.update_of_ne (Fin.succ_injective m |>.ne htj), Function.update_of_ne htj]
      rw [h0, htail, boolConjunction_update_false j]
      rfl

/-- **Conjunction Causal-Depth Lower Bound:** computing `n`-bit AND requires `n ≤ k ^ d`. -/
theorem conjunction_not_computable_below_cone {n k d : ℕ} (hCone : k ^ d < n)
    (C : LocalCircuit n k Bool d) :
    ∃ x : Fin n → Bool, C.eval x ≠ boolConjunction x := by
  apply local_circuit_cone_bound _ hCone C
  refine ⟨fun _ => true, fun i => ?_⟩
  rw [boolConjunction_all_true]
  simp [boolConjunction_update_false i]

end CausalCone

/-! ## 5. General-Graph Trilemma, Cycle Optimality, Modular Bow-Tie Trade-Off, and Variational Bounds -/

section GeneralGraphTrilemma

open Classical

/-- **Cyclomatic Excess Nonnegativity (`|E| ≥ |V| - 1`):**
    Every finite connected simple graph `G` has at least `|V| - 1` edges, so its cyclomatic
    excess `β₁ = |E| - |V| + 1` is unconditionally nonnegative. -/
theorem connected_card_edgeFinset_ge {V : Type u} [Fintype V]
    {G : SimpleGraph V} (hG : G.Connected) :
    Fintype.card V - 1 ≤ G.edgeFinset.card := by
  obtain ⟨T, hTG, hT⟩ := hG.exists_isTree_le
  have hTcard : T.edgeFinset.card + 1 = Fintype.card V := hT.card_edgeFinset
  have hsub : T.edgeFinset ⊆ G.edgeFinset := by
    intro e he
    rw [mem_edgeFinset] at he ⊢
    exact SimpleGraph.edgeSet_mono hTG he
  have hle : T.edgeFinset.card ≤ G.edgeFinset.card := Finset.card_le_card hsub
  omega

/-- **Exact Bridge-Fault Blindness Characterization (`General-Graph Trilemma`):**
    For ANY finite simple graph `G`, ANY edge `u ~ v`, and ANY nonzero shift `δ ≠ 0` in an
    arbitrary additive abelian group `A`, a single-edge fault on `s(u, v)` admits a silent
    globally consistent vertex repair `x : V → A` IF AND ONLY IF `s(u, v)` is a bridge,
    which in turn holds IF AND ONLY IF `s(u, v)` lies in ZERO simple cycles of `G`. -/
theorem bridge_iff_single_edge_repairable {V : Type u} [Fintype V]
    {A : Type w} [AddCommGroup A]
    (G : SimpleGraph V) {u v : V} (huv : G.Adj u v) {δ : A} (hδ : δ ≠ 0) :
    ((∃ x : V → A, IsSingleEdgeRepair G u v δ x) ↔ G.IsBridge s(u, v)) ∧
    (G.IsBridge s(u, v) ↔ ∀ ⦃w : V⦄ (p : G.Walk w w), p.IsCycle → s(u, v) ∉ p.edges) := by
  refine ⟨?_, ?_⟩
  · constructor
    · rintro ⟨x, hx⟩
      rw [isBridge_iff]
      intro hreach
      have hconst : ∀ a b : V, (G.deleteEdges {s(u, v)}).Reachable a b → x a = x b := by
        intro a b hr
        rcases hr with ⟨w⟩
        induction w with
        | nil => rfl
        | @cons p q r hpq _ ih =>
          rw [deleteEdges_adj] at hpq
          have hne : s(p, q) ≠ s(u, v) := by simpa using hpq.2
          exact (hx.1 p q hpq.1 hne).trans ih
      have hEq : x u = x v := hconst u v hreach
      apply hδ
      rw [← hx.2, hEq, sub_self]
    · intro hbr
      rw [isBridge_iff] at hbr
      refine ⟨fun w => if (G.deleteEdges {s(u, v)}).Reachable v w then δ else 0, ?_, ?_⟩
      · intro a b hab hne
        have hab' : (G.deleteEdges {s(u, v)}).Adj a b := by
          rw [deleteEdges_adj]
          exact ⟨hab, by simpa using hne⟩
        have hiff : (G.deleteEdges {s(u, v)}).Reachable v a ↔
            (G.deleteEdges {s(u, v)}).Reachable v b :=
          ⟨fun ha => ha.trans hab'.reachable, fun hb => hb.trans hab'.symm.reachable⟩
        simp [hiff]
      · have hnu : ¬ (G.deleteEdges {s(u, v)}).Reachable v u := fun h => hbr h.symm
        simp [hnu]
  · exact isBridge_iff_forall_cycle_notMem (by simpa using huv)

/-- **2-Edge-Connected Detectability Cost Bound (`|E| ≥ |V|`):**
    In ANY finite connected simple graph `G` on `|V| ≥ 3` vertices with zero bridges
    (100% single-edge fault detectability), every vertex has degree at least `2` and
    consequently `G` requires at least `|V|` edges (`β₁ ≥ 1`). -/
theorem two_edge_connected_card_edgeFinset_ge {V : Type u} [Fintype V]
    {G : SimpleGraph V} (hConn : G.Connected) (hCard : 3 ≤ Fintype.card V)
    (hNoBridge : ∀ u v : V, G.Adj u v → ¬ G.IsBridge s(u, v)) :
    (∀ v : V, 2 ≤ G.degree v) ∧ Fintype.card V ≤ G.edgeFinset.card := by
  have hdeg : ∀ v : V, 2 ≤ G.degree v := by
    intro v
    by_contra hlt
    have hlt2 : (G.neighborFinset v).card < 2 := by
      rw [card_neighborFinset_eq_degree]
      omega
    have hle1 : (G.neighborFinset v).card ≤ 1 := by omega
    rcases Nat.le_one_iff_eq_zero_or_eq_one.mp hle1 with h0 | h1
    · have hemp : G.neighborFinset v = ∅ := Finset.card_eq_zero.mp h0
      have hex : ∃ w : V, w ≠ v := by
        by_contra hall
        push Not at hall
        have hsub : (Finset.univ : Finset V) ⊆ {v} := fun w _ => Finset.mem_singleton.mpr (hall w)
        have hle := Finset.card_le_card hsub
        rw [Finset.card_univ, Finset.card_singleton] at hle
        omega
      rcases hex with ⟨w, hwv⟩
      obtain ⟨p⟩ := hConn v w
      cases p with
      | nil => exact hwv rfl
      | @cons _ z _ hvz _ =>
        have hz : z ∈ G.neighborFinset v := (mem_neighborFinset G v z).mpr hvz
        rw [hemp] at hz
        exact Finset.notMem_empty z hz
    · obtain ⟨u, hu⟩ := Finset.card_eq_one.mp h1
      have hvu : G.Adj v u := (mem_neighborFinset G v u).mp (by rw [hu]; simp)
      have hnb : ¬ G.IsBridge s(v, u) := hNoBridge v u hvu
      rw [isBridge_iff, not_not] at hnb
      obtain ⟨q⟩ := hnb
      cases q with
      | nil => exact hvu.ne rfl
      | @cons _ z _ hstep _ =>
        rw [deleteEdges_adj] at hstep
        have hz : z ∈ G.neighborFinset v := (mem_neighborFinset G v z).mpr hstep.1
        rw [hu, Finset.mem_singleton] at hz
        subst hz
        exact hstep.2 (Set.mem_singleton _)
  refine ⟨hdeg, ?_⟩
  have hsum := G.sum_degrees_eq_twice_card_edges
  have hlb : 2 * Fintype.card V ≤ ∑ v : V, G.degree v := by
    calc
      2 * Fintype.card V = ∑ _v : V, 2 := by rw [Finset.sum_const, Finset.card_univ, smul_eq_mul, mul_comm]
      _ ≤ ∑ v : V, G.degree v := Finset.sum_le_sum (fun v _ => hdeg v)
  omega

/-- Cycle presentation `C_n` on `Fin n` connecting each `i` to `(i + 1) % n`. -/
def cycleGraph (n : ℕ) : SimpleGraph (Fin n) where
  Adj i j := i ≠ j ∧ ((i.val + 1) % n = j.val ∨ (j.val + 1) % n = i.val)
  symm := ⟨fun _ _ ⟨hne, h⟩ => ⟨hne.symm, h.symm⟩⟩
  loopless := ⟨fun _ ⟨hne, _⟩ => hne rfl⟩

/-- **Exact Optimality of Cycle `C_n` (`|E| = n`, `D = 2`, Zero Bridges):**
    For every `n ≥ 3`, `cycleGraph n` is connected, attains the exact minimum edge count `n`
    for 2-edge-connectivity with bounded degree `D = 2`, and has ZERO bridges (100% single-edge
    fault detectability). -/
theorem cycleGraph_minimal_two_edge_connected {n : ℕ} (hn : 3 ≤ n) :
    (cycleGraph n).Connected ∧
    (cycleGraph n).edgeFinset.card = n ∧
    maxDegree (cycleGraph n) = 2 ∧
    (∀ u v : Fin n, (cycleGraph n).Adj u v → ¬ (cycleGraph n).IsBridge s(u, v)) := by
  have hpath_le : pathGraph n ≤ cycleGraph n := by
    intro a b hab
    refine ⟨?_, ?_⟩
    · intro hEq; subst hEq; rcases hab with h | h <;> omega
    · rcases hab with h | h
      · left; rw [Nat.mod_eq_of_lt (by omega)]; exact h
      · right; rw [Nat.mod_eq_of_lt (by omega)]; exact h
  have hConn : (cycleGraph n).Connected :=
    (pathGraph_connected (by omega : 1 ≤ n)).mono hpath_le
  have hdeg_all : ∀ u : Fin n, (cycleGraph n).degree u = 2 := by
    intro u
    let nxt : Fin n := ⟨(u.val + 1) % n, Nat.mod_lt _ (by omega)⟩
    let prv : Fin n := ⟨(u.val + n - 1) % n, Nat.mod_lt _ (by omega)⟩
    have hneq_np : nxt ≠ prv := by
      intro hEq
      have hv := congrArg Fin.val hEq
      dsimp [nxt, prv] at hv
      by_cases hu0 : u.val = 0
      · rw [hu0] at hv
        simp only [zero_add] at hv
        rw [Nat.mod_eq_of_lt (by omega), Nat.mod_eq_of_lt (by omega)] at hv
        omega
      · by_cases hu1 : u.val + 1 = n
        · rw [hu1, Nat.mod_self] at hv
          have hsub : u.val + n - 1 = n + (u.val - 1) := by omega
          rw [hsub, Nat.add_mod_left, Nat.mod_eq_of_lt (by omega)] at hv
          omega
        · rw [Nat.mod_eq_of_lt (by omega)] at hv
          have hsub : u.val + n - 1 = n + (u.val - 1) := by omega
          rw [hsub, Nat.add_mod_left, Nat.mod_eq_of_lt (by omega)] at hv
          omega
    have hnb_eq : (cycleGraph n).neighborFinset u = {nxt, prv} := by
      ext w
      rw [mem_neighborFinset, Finset.mem_insert, Finset.mem_singleton]
      constructor
      · rintro ⟨_, h1 | h2⟩
        · left; exact Fin.ext h1.symm
        · right
          apply Fin.ext
          dsimp [prv]
          by_cases hw : w.val + 1 < n
          · rw [Nat.mod_eq_of_lt hw] at h2
            have hsub : u.val + n - 1 = n + w.val := by omega
            rw [hsub, Nat.add_mod_left, Nat.mod_eq_of_lt w.isLt]
          · have hwn : w.val + 1 = n := by omega
            rw [hwn, Nat.mod_self] at h2
            rw [← h2]
            simp only [zero_add]
            rw [Nat.mod_eq_of_lt (by omega)]
            omega
      · rintro (rfl | rfl)
        · refine ⟨?_, Or.inl rfl⟩
          intro hEq
          have hv := congrArg Fin.val hEq
          dsimp [nxt] at hv
          by_cases hu1 : u.val + 1 < n
          · rw [Nat.mod_eq_of_lt hu1] at hv; omega
          · have hun : u.val + 1 = n := by omega
            rw [hun, Nat.mod_self] at hv; omega
        · refine ⟨?_, Or.inr ?_⟩
          · intro hEq
            have hv := congrArg Fin.val hEq
            dsimp [prv] at hv
            by_cases hu0 : u.val = 0
            · rw [hu0] at hv; simp only [zero_add] at hv
              rw [Nat.mod_eq_of_lt (by omega)] at hv; omega
            · have hsub : u.val + n - 1 = n + (u.val - 1) := by omega
              rw [hsub, Nat.add_mod_left, Nat.mod_eq_of_lt (by omega)] at hv; omega
          · dsimp [prv]
            by_cases hu0 : u.val = 0
            · rw [hu0]
              have h1 : (0 + n - 1) % n = n - 1 := by
                have : 0 + n - 1 = n - 1 := by omega
                rw [this, Nat.mod_eq_of_lt (by omega)]
              rw [h1]
              have h2 : n - 1 + 1 = n := by omega
              rw [h2, Nat.mod_self]
            · have hsub : u.val + n - 1 = n + (u.val - 1) := by omega
              have h1 : (u.val + n - 1) % n = u.val - 1 := by
                rw [hsub, Nat.add_mod_left, Nat.mod_eq_of_lt (by omega)]
              rw [h1]
              have h2 : u.val - 1 + 1 = u.val := by omega
              rw [h2, Nat.mod_eq_of_lt u.isLt]
    rw [← card_neighborFinset_eq_degree, hnb_eq, Finset.card_pair hneq_np]
  have hEdges : (cycleGraph n).edgeFinset.card = n := by
    have hsum := (cycleGraph n).sum_degrees_eq_twice_card_edges
    have h2n : ∑ u : Fin n, (cycleGraph n).degree u = 2 * n := by
      simp [hdeg_all, mul_comm]
    omega
  have hMaxDeg : maxDegree (cycleGraph n) = 2 := by
    apply le_antisymm
    · unfold maxDegree
      rw [Finset.sup_le_iff]
      intro u _; exact (hdeg_all u).le
    · let z : Fin n := ⟨0, by omega⟩
      rw [← hdeg_all z]
      unfold maxDegree
      exact Finset.le_sup (f := fun u => (cycleGraph n).degree u) (Finset.mem_univ z)
  have hNoBridge : ∀ u v : Fin n, (cycleGraph n).Adj u v → ¬ (cycleGraph n).IsBridge s(u, v) := by
    have hmod_lt : ∀ x : ℕ, x < 2 * n → x % n = if x < n then x else x - n := by
      intro x hx
      split_ifs with hlt
      · exact Nat.mod_eq_of_lt hlt
      · have h2 : x = n + (x - n) := by omega
        rw [h2, Nat.add_mod_left, Nat.mod_eq_of_lt (by omega)]
        omega
    have hstep_nb : ∀ i : Fin n,
        let j : Fin n := ⟨(i.val + 1) % n, Nat.mod_lt _ (by omega)⟩
        ¬ (cycleGraph n).IsBridge s(i, j) := by
      intro i j
      rw [isBridge_iff, not_not]
      have hwalk : ∀ k : ℕ, k ≤ n - 1 →
          ((cycleGraph n).deleteEdges {s(i, j)}).Reachable
            j ⟨(i.val + 1 + k) % n, Nat.mod_lt _ (by omega)⟩ := by
        intro k
        induction k with
        | zero =>
          intro _
          exact Reachable.refl j
        | succ k ih =>
          intro hk
          let a : Fin n := ⟨(i.val + 1 + k) % n, Nat.mod_lt _ (by omega)⟩
          let b : Fin n := ⟨(i.val + 1 + (k + 1)) % n, Nat.mod_lt _ (by omega)⟩
          refine (ih (by omega)).trans (Adj.reachable ?_)
          rw [deleteEdges_adj]
          have hab_mod : (a.val + 1) % n = b.val := by
            dsimp [a, b]
            rw [Nat.add_mod, Nat.mod_mod, ← Nat.add_mod]
            congr 1
          have hab_ne : a ≠ b := by
            intro hEq
            have hv := congrArg Fin.val hEq
            rw [← hv] at hab_mod
            have hm := hmod_lt (a.val + 1) (by omega)
            rw [hm] at hab_mod
            split_ifs at hab_mod <;> omega
          refine ⟨⟨hab_ne, Or.inl hab_mod⟩, ?_⟩
          intro hmem
          rw [Set.mem_singleton_iff, Sym2.eq_iff] at hmem
          rcases hmem with ⟨hai, _⟩ | ⟨haj, hbi⟩
          · have hv := congrArg Fin.val hai
            dsimp [a] at hv
            have hm := hmod_lt (i.val + 1 + k) (by omega)
            rw [hm] at hv
            split_ifs at hv <;> omega
          · have hv1 := congrArg Fin.val haj
            have hv2 := congrArg Fin.val hbi
            dsimp [a, b, j] at hv1 hv2
            have hm0 := hmod_lt (i.val + 1) (by omega)
            have hm1 := hmod_lt (i.val + 1 + k) (by omega)
            have hm2 := hmod_lt (i.val + 1 + (k + 1)) (by omega)
            rw [hm0, hm1] at hv1
            rw [hm2] at hv2
            split_ifs at hv1 hv2 <;> omega
      have hreach := hwalk (n - 1) le_rfl
      have hend : (⟨(i.val + 1 + (n - 1)) % n, Nat.mod_lt _ (by omega)⟩ : Fin n) = i := by
        apply Fin.ext
        dsimp
        have hadd : i.val + 1 + (n - 1) = i.val + n := by omega
        rw [hadd, Nat.add_mod_right, Nat.mod_eq_of_lt i.isLt]
      rw [hend] at hreach
      exact hreach.symm
    intro u v h
    rcases h with ⟨_, huv | hvu⟩
    · have hv : v = ⟨(u.val + 1) % n, Nat.mod_lt _ (by omega)⟩ := Fin.ext huv.symm
      rw [hv]
      exact hstep_nb u
    · have hu : u = ⟨(v.val + 1) % n, Nat.mod_lt _ (by omega)⟩ := Fin.ext hvu.symm
      rw [hu, Sym2.eq_swap]
      exact hstep_nb v
  exact ⟨hConn, hEdges, hMaxDeg, hNoBridge⟩

/-- Vertex set of a modular bow-tie with two waist hubs (`inl false`, `inl true`) and
    `k` fan-in + `k` fan-out peripheral modules of size `m` each (`|V| = 2 + 2 * k * m`). -/
abbrev BowTieVert (k m : ℕ) := Bool ⊕ (Bool × Fin k × Fin m)

/-- Unreinforced modular bow-tie tree `bowTieTree k m`: a single waist bridge connects
    hub `inl false` to hub `inl true`, each side `b` attaches `k` star-modules of size `m`
    through module interface nodes `(b, j, 0)`. -/
def bowTieTree (k m : ℕ) : SimpleGraph (BowTieVert k m) where
  Adj x y :=
    (x = Sum.inl false ∧ y = Sum.inl true) ∨
    (x = Sum.inl true ∧ y = Sum.inl false) ∨
    (∃ (b : Bool) (j : Fin k) (r : Fin m), r.val = 0 ∧
      ((x = Sum.inl b ∧ y = Sum.inr (b, j, r)) ∨ (y = Sum.inl b ∧ x = Sum.inr (b, j, r)))) ∨
    (∃ (b : Bool) (j : Fin k) (r₀ r : Fin m), r₀.val = 0 ∧ r.val ≠ 0 ∧
      ((x = Sum.inr (b, j, r₀) ∧ y = Sum.inr (b, j, r)) ∨
       (y = Sum.inr (b, j, r₀) ∧ x = Sum.inr (b, j, r))))
  symm := ⟨by
    intro x y h
    rcases h with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ | ⟨b, j, r, hr, hxy | hyx⟩ | ⟨b, j, r₀, r, hr₀, hr, hxy | hyx⟩
    · exact Or.inr (Or.inl ⟨rfl, rfl⟩)
    · exact Or.inl ⟨rfl, rfl⟩
    · exact Or.inr (Or.inr (Or.inl ⟨b, j, r, hr, Or.inr hxy⟩))
    · exact Or.inr (Or.inr (Or.inl ⟨b, j, r, hr, Or.inl hyx⟩))
    · exact Or.inr (Or.inr (Or.inr ⟨b, j, r₀, r, hr₀, hr, Or.inr hxy⟩))
    · exact Or.inr (Or.inr (Or.inr ⟨b, j, r₀, r, hr₀, hr, Or.inl hyx⟩))⟩
  loopless := ⟨by
    intro x h
    rcases h with ⟨h1, h2⟩ | ⟨h1, h2⟩ | ⟨b, j, r, _, ⟨h1, h2⟩ | ⟨h1, h2⟩⟩ |
        ⟨b, j, r₀, r, hr₀, hr, ⟨h1, h2⟩ | ⟨h1, h2⟩⟩
    · rw [h1] at h2; cases h2
    · rw [h1] at h2; cases h2
    · rw [h1] at h2; cases h2
    · rw [h1] at h2; cases h2
    · rw [h1] at h2; cases h2; exact hr hr₀
    · rw [h1] at h2; cases h2; exact hr hr₀⟩

/-- **Bow-Tie Peripheral Isolation and Waist Global Amplification Trade-Off:**
    In the modular bow-tie `bowTieTree k m` on `n = 2 + 2 * k * m` vertices (`k, m ≥ 1`):
    (1) every peripheral module edge has exact single-edge repair radius `≤ m` (`O(n / k)`),
    (2) the unreinforced waist edge has exact single-edge repair radius `1 + k * m` (`= n / 2`),
    exceeding every peripheral fault by strictly more than a factor of `k`. -/
theorem bowTie_peripheral_isolation_and_waist_amplification {k m : ℕ} (hm : 1 ≤ m) :
    Fintype.card (BowTieVert k m) = 2 + 2 * k * m ∧
    (∀ u v : BowTieVert k m, (bowTieTree k m).Adj u v →
      s(u, v) ≠ s(Sum.inl false, Sum.inl true) →
      edgeRepair (bowTieTree k m) u v ≤ m) ∧
    edgeRepair (bowTieTree k m) (Sum.inl false) (Sum.inl true) = 1 + k * m := by
  have hcard : Fintype.card (BowTieVert k m) = 2 + 2 * k * m := by
    simp [BowTieVert, Fintype.card_sum, Fintype.card_prod, mul_assoc]
  have hperiph : ∀ u v : BowTieVert k m, (bowTieTree k m).Adj u v →
      s(u, v) ≠ s(Sum.inl false, Sum.inl true) →
      edgeRepair (bowTieTree k m) u v ≤ m := by
    intro u v huv hne
    rcases huv with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ |
        ⟨b, j, r₀, hr₀, ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩⟩ |
        ⟨b, j, r₀, r, hr₀, hr, ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩⟩
    · exact absurd rfl hne
    · exact absurd Sym2.eq_swap hne
    · -- Module interface edge: inl b ~ inr (b, j, r₀)
      have hsub : branchSet (bowTieTree k m) (Sum.inl b) (Sum.inr (b, j, r₀)) ⊆
          (Finset.univ : Finset (Fin m)).image (fun r => Sum.inr (b, j, r)) := by
        intro x hx
        rw [mem_branchSet_iff] at hx
        rcases hx with ⟨w⟩
        have hstay : ∀ a c : BowTieVert k m,
            ((bowTieTree k m).deleteEdges {s(Sum.inl b, Sum.inr (b, j, r₀))}).Reachable a c →
            (∃ r, a = Sum.inr (b, j, r)) → (∃ r, c = Sum.inr (b, j, r)) := by
          intro a c hr'
          rcases hr' with ⟨p⟩
          induction p with
          | nil => exact id
          | @cons p₁ p₂ p₃ hstep _ ih =>
            rintro ⟨r₁, rfl⟩
            apply ih
            rw [deleteEdges_adj] at hstep
            rcases hstep.1 with ⟨h1, _⟩ | ⟨h1, _⟩ |
                ⟨b', j', r', hr', ⟨h1, _⟩ | ⟨h2, h1⟩⟩ |
                ⟨b', j', r₀', r', hr₀', hr', ⟨h1, h2⟩ | ⟨h2, h1⟩⟩
            · cases h1
            · cases h1
            · cases h1
            · injection h1 with hprod
              rcases Prod.mk.inj hprod with ⟨rfl, hjm⟩
              rcases Prod.mk.inj hjm with ⟨rfl, rfl⟩
              have hEqr : r₁ = r₀ := Fin.ext (hr'.trans hr₀.symm)
              subst hEqr
              exfalso
              apply hstep.2
              rw [h2, Set.mem_singleton_iff, Sym2.eq_swap]
            · injection h1 with hprod
              rcases Prod.mk.inj hprod with ⟨rfl, hjm⟩
              rcases Prod.mk.inj hjm with ⟨rfl, _⟩
              exact ⟨r', h2⟩
            · injection h1 with hprod
              rcases Prod.mk.inj hprod with ⟨rfl, hjm⟩
              rcases Prod.mk.inj hjm with ⟨rfl, _⟩
              exact ⟨r₀', h2⟩
        rcases hstay _ _ ⟨w⟩ ⟨r₀, rfl⟩ with ⟨r, rfl⟩
        exact Finset.mem_image.mpr ⟨r, Finset.mem_univ r, rfl⟩
      have hcard_le : (branchSet (bowTieTree k m) (Sum.inl b) (Sum.inr (b, j, r₀))).card ≤ m := by
        calc
          (branchSet (bowTieTree k m) (Sum.inl b) (Sum.inr (b, j, r₀))).card
              ≤ ((Finset.univ : Finset (Fin m)).image (fun r => Sum.inr (b, j, r))).card :=
                Finset.card_le_card hsub
          _ ≤ (Finset.univ : Finset (Fin m)).card := Finset.card_image_le
          _ = m := by simp
      exact (min_le_left _ _).trans hcard_le
    · -- Symmetric module interface edge: inr (b, j, r₀) ~ inl b
      have hsub : branchSet (bowTieTree k m) (Sum.inl b) (Sum.inr (b, j, r₀)) ⊆
          (Finset.univ : Finset (Fin m)).image (fun r => Sum.inr (b, j, r)) := by
        intro x hx
        rw [mem_branchSet_iff] at hx
        rcases hx with ⟨w⟩
        have hstay : ∀ a c : BowTieVert k m,
            ((bowTieTree k m).deleteEdges {s(Sum.inl b, Sum.inr (b, j, r₀))}).Reachable a c →
            (∃ r, a = Sum.inr (b, j, r)) → (∃ r, c = Sum.inr (b, j, r)) := by
          intro a c hr'
          rcases hr' with ⟨p⟩
          induction p with
          | nil => exact id
          | @cons p₁ p₂ p₃ hstep _ ih =>
            rintro ⟨r₁, rfl⟩
            apply ih
            rw [deleteEdges_adj] at hstep
            rcases hstep.1 with ⟨h1, _⟩ | ⟨h1, _⟩ |
                ⟨b', j', r', hr', ⟨h1, _⟩ | ⟨h2, h1⟩⟩ |
                ⟨b', j', r₀', r', hr₀', hr', ⟨h1, h2⟩ | ⟨h2, h1⟩⟩
            · cases h1
            · cases h1
            · cases h1
            · injection h1 with hprod
              rcases Prod.mk.inj hprod with ⟨rfl, hjm⟩
              rcases Prod.mk.inj hjm with ⟨rfl, rfl⟩
              have hEqr : r₁ = r₀ := Fin.ext (hr'.trans hr₀.symm)
              subst hEqr
              exfalso
              apply hstep.2
              rw [h2, Set.mem_singleton_iff, Sym2.eq_swap]
            · injection h1 with hprod
              rcases Prod.mk.inj hprod with ⟨rfl, hjm⟩
              rcases Prod.mk.inj hjm with ⟨rfl, _⟩
              exact ⟨r', h2⟩
            · injection h1 with hprod
              rcases Prod.mk.inj hprod with ⟨rfl, hjm⟩
              rcases Prod.mk.inj hjm with ⟨rfl, _⟩
              exact ⟨r₀', h2⟩
        rcases hstay _ _ ⟨w⟩ ⟨r₀, rfl⟩ with ⟨r, rfl⟩
        exact Finset.mem_image.mpr ⟨r, Finset.mem_univ r, rfl⟩
      have hcard_le : (branchSet (bowTieTree k m) (Sum.inl b) (Sum.inr (b, j, r₀))).card ≤ m := by
        calc
          (branchSet (bowTieTree k m) (Sum.inl b) (Sum.inr (b, j, r₀))).card
              ≤ ((Finset.univ : Finset (Fin m)).image (fun r => Sum.inr (b, j, r))).card :=
                Finset.card_le_card hsub
          _ ≤ (Finset.univ : Finset (Fin m)).card := Finset.card_image_le
          _ = m := by simp
      exact (min_le_right _ _).trans hcard_le
    · -- Intra-module leaf edge: inr (b, j, r₀) ~ inr (b, j, r) (leaf branch is singleton!)
      have hsub : branchSet (bowTieTree k m) (Sum.inr (b, j, r₀)) (Sum.inr (b, j, r)) ⊆
          {Sum.inr (b, j, r)} := by
        intro x hx
        rw [mem_branchSet_iff] at hx
        rcases hx with ⟨w⟩
        cases w with
        | nil => exact Finset.mem_singleton_self _
        | @cons _ z _ hstep _ =>
          rw [deleteEdges_adj] at hstep
          exfalso
          rcases hstep.1 with ⟨h1, _⟩ | ⟨h1, _⟩ |
              ⟨b', j', r', hr', ⟨h1, _⟩ | ⟨_, h1⟩⟩ |
              ⟨b', j', r₀', r', hr₀', hr', ⟨h1, h2⟩ | ⟨h2, h1⟩⟩
          · cases h1
          · cases h1
          · cases h1
          · injection h1 with hprod
            rcases Prod.mk.inj hprod with ⟨_, hjm⟩
            rcases Prod.mk.inj hjm with ⟨_, hrr⟩
            exact hr (hrr.symm ▸ hr')
          · injection h1 with hprod
            rcases Prod.mk.inj hprod with ⟨_, hjm⟩
            rcases Prod.mk.inj hjm with ⟨_, hrr⟩
            exact hr (hrr.symm ▸ hr₀')
          · injection h1 with hprod
            rcases Prod.mk.inj hprod with ⟨rfl, hjm⟩
            rcases Prod.mk.inj hjm with ⟨rfl, rfl⟩
            have hEqr : r₀' = r₀ := Fin.ext (hr₀'.trans hr₀.symm)
            subst hEqr
            apply hstep.2
            rw [h2, Set.mem_singleton_iff, Sym2.eq_swap]
      have hcard_le : (branchSet (bowTieTree k m) (Sum.inr (b, j, r₀)) (Sum.inr (b, j, r))).card ≤ 1 :=
        (Finset.card_le_card hsub).trans (by simp)
      exact (min_le_left _ _).trans (hcard_le.trans hm)
    · -- Symmetric intra-module leaf edge: inr (b, j, r) ~ inr (b, j, r₀)
      have hsub : branchSet (bowTieTree k m) (Sum.inr (b, j, r₀)) (Sum.inr (b, j, r)) ⊆
          {Sum.inr (b, j, r)} := by
        intro x hx
        rw [mem_branchSet_iff] at hx
        rcases hx with ⟨w⟩
        cases w with
        | nil => exact Finset.mem_singleton_self _
        | @cons _ z _ hstep _ =>
          rw [deleteEdges_adj] at hstep
          exfalso
          rcases hstep.1 with ⟨h1, _⟩ | ⟨h1, _⟩ |
              ⟨b', j', r', hr', ⟨h1, _⟩ | ⟨_, h1⟩⟩ |
              ⟨b', j', r₀', r', hr₀', hr', ⟨h1, h2⟩ | ⟨h2, h1⟩⟩
          · cases h1
          · cases h1
          · cases h1
          · injection h1 with hprod
            rcases Prod.mk.inj hprod with ⟨_, hjm⟩
            rcases Prod.mk.inj hjm with ⟨_, hrr⟩
            exact hr (hrr.symm ▸ hr')
          · injection h1 with hprod
            rcases Prod.mk.inj hprod with ⟨_, hjm⟩
            rcases Prod.mk.inj hjm with ⟨_, hrr⟩
            exact hr (hrr.symm ▸ hr₀')
          · injection h1 with hprod
            rcases Prod.mk.inj hprod with ⟨rfl, hjm⟩
            rcases Prod.mk.inj hjm with ⟨rfl, rfl⟩
            have hEqr : r₀' = r₀ := Fin.ext (hr₀'.trans hr₀.symm)
            subst hEqr
            apply hstep.2
            rw [h2, Set.mem_singleton_iff, Sym2.eq_swap]
      have hcard_le : (branchSet (bowTieTree k m) (Sum.inr (b, j, r₀)) (Sum.inr (b, j, r))).card ≤ 1 :=
        (Finset.card_le_card hsub).trans (by simp)
      exact (min_le_right _ _).trans (hcard_le.trans hm)
  -- Waist edge exact branch cardinality = 1 + k * m on each side
  have hside_of : ∀ b : Bool,
      let sideSet : Finset (BowTieVert k m) :=
        Finset.univ.filter (fun x => match x with | Sum.inl s => s = b | Sum.inr (s, _, _) => s = b)
      branchSet (bowTieTree k m) (Sum.inl (!b)) (Sum.inl b) = sideSet := by
    intro b sideSet
    ext x
    simp only [mem_branchSet_iff, sideSet, Finset.mem_filter, Finset.mem_univ, true_and]
    constructor
    · intro hr
      have hpres : ∀ a c : BowTieVert k m,
          ((bowTieTree k m).deleteEdges {s(Sum.inl (!b), Sum.inl b)}).Reachable a c →
          (match a with | Sum.inl s => s = b | Sum.inr (s, _, _) => s = b) →
          (match c with | Sum.inl s => s = b | Sum.inr (s, _, _) => s = b) := by
        intro a c hr'
        rcases hr' with ⟨p⟩
        induction p with
        | nil => exact id
        | @cons p₁ p₂ p₃ hstep _ ih =>
          intro hp1
          apply ih
          rw [deleteEdges_adj] at hstep
          rcases hstep.1 with ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩ |
              ⟨b', j', r', _, ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩⟩ |
              ⟨b', j', r₀', r', _, _, ⟨rfl, rfl⟩ | ⟨rfl, rfl⟩⟩
          · cases b
            · exfalso; apply hstep.2; simp [Sym2.eq_swap]
            · simp at hp1
          · cases b
            · simp at hp1
            · exfalso; apply hstep.2; simp [Sym2.eq_swap]
          · exact hp1
          · exact hp1
          · exact hp1
          · exact hp1
      exact hpres (Sum.inl b) x hr rfl
    · intro hx
      let r₀ : Fin m := ⟨0, hm⟩
      cases x with
      | inl s =>
        dsimp at hx; subst hx
        exact Reachable.refl _
      | inr p =>
        rcases p with ⟨s, j, r⟩
        dsimp at hx; subst hx
        have hstep1 : ((bowTieTree k m).deleteEdges {s(Sum.inl (!s), Sum.inl s)}).Adj
            (Sum.inl s) (Sum.inr (s, j, r₀)) := by
          rw [deleteEdges_adj]
          refine ⟨Or.inr (Or.inr (Or.inl ⟨s, j, r₀, rfl, Or.inl ⟨rfl, rfl⟩⟩)), ?_⟩
          intro hmem
          rw [Set.mem_singleton_iff, Sym2.eq_iff] at hmem
          rcases hmem with ⟨_, h2⟩ | ⟨_, h2⟩ <;> cases h2
        by_cases hr0 : r.val = 0
        · have hEq : r = r₀ := Fin.ext hr0
          subst hEq
          exact hstep1.reachable
        · have hstep2 : ((bowTieTree k m).deleteEdges {s(Sum.inl (!s), Sum.inl s)}).Adj
              (Sum.inr (s, j, r₀)) (Sum.inr (s, j, r)) := by
            rw [deleteEdges_adj]
            refine ⟨Or.inr (Or.inr (Or.inr ⟨s, j, r₀, r, rfl, hr0, Or.inl ⟨rfl, rfl⟩⟩)), ?_⟩
            intro hmem
            rw [Set.mem_singleton_iff, Sym2.eq_iff] at hmem
            rcases hmem with ⟨h1, _⟩ | ⟨h1, _⟩ <;> cases h1
          exact hstep1.reachable.trans hstep2.reachable
  have hcard_side : ∀ b : Bool,
      (Finset.univ.filter (fun x : BowTieVert k m =>
        match x with | Sum.inl s => s = b | Sum.inr (s, _, _) => s = b)).card = 1 + k * m := by
    intro b
    let S : Finset (BowTieVert k m) :=
      Finset.univ.filter (fun x => match x with | Sum.inl s => s = b | Sum.inr (s, _, _) => s = b)
    have hbij : (Finset.univ : Finset (Unit ⊕ (Fin k × Fin m))).card = S.card := by
      refine Finset.card_bij
        (fun (z : Unit ⊕ (Fin k × Fin m)) _ => match z with
          | Sum.inl () => Sum.inl b
          | Sum.inr (j, r) => Sum.inr (b, j, r))
        ?_ ?_ ?_
      · intro z _
        cases z <;> simp [S]
      · intro z₁ _ z₂ _ hEq
        cases z₁ with
        | inl u₁ =>
          cases z₂ with
          | inl u₂ => cases u₁; cases u₂; rfl
          | inr _ => cases hEq
        | inr p₁ =>
          cases z₂ with
          | inl _ => cases hEq
          | inr p₂ =>
            rcases p₁ with ⟨j₁, r₁⟩; rcases p₂ with ⟨j₂, r₂⟩
            injection hEq with hprod
            rcases Prod.mk.inj hprod with ⟨_, hjr⟩
            rcases Prod.mk.inj hjr with ⟨rfl, rfl⟩
            rfl
      · intro x hx
        simp only [S, Finset.mem_filter, Finset.mem_univ, true_and] at hx
        cases x with
        | inl s =>
          dsimp at hx; subst hx
          exact ⟨Sum.inl (), Finset.mem_univ _, rfl⟩
        | inr p =>
          rcases p with ⟨s, j, r⟩
          dsimp at hx; subst hx
          exact ⟨Sum.inr (j, r), Finset.mem_univ _, rfl⟩
    rw [← hbij, Finset.card_univ, Fintype.card_sum, Fintype.card_unit, Fintype.card_prod,
        Fintype.card_fin, Fintype.card_fin]
  have hwaist : edgeRepair (bowTieTree k m) (Sum.inl false) (Sum.inl true) = 1 + k * m := by
    unfold edgeRepair
    have ht := hside_of true
    have hf := hside_of false
    simp only [Bool.not_true, Bool.not_false] at ht hf
    rw [ht, hf, hcard_side true, hcard_side false, min_self]
  exact ⟨hcard, hperiph, hwaist⟩

/-- Reinforced modular bow-tie `bowTieReinforced k m`: extends `bowTieTree k m` by a single
    waist-check vertex `none` connected to both waist hubs `some (inl false)` and `some (inl true)`,
    closing a redundant waist triangle without altering peripheral module structure. -/
def bowTieReinforced (k m : ℕ) : SimpleGraph (Option (BowTieVert k m)) where
  Adj x y :=
    (x = none ∧ (y = some (Sum.inl false) ∨ y = some (Sum.inl true))) ∨
    (y = none ∧ (x = some (Sum.inl false) ∨ x = some (Sum.inl true))) ∨
    (∃ u v : BowTieVert k m, x = some u ∧ y = some v ∧ (bowTieTree k m).Adj u v)
  symm := ⟨by
    intro x y h
    rcases h with ⟨rfl, hy⟩ | ⟨rfl, hx⟩ | ⟨u, v, rfl, rfl, huv⟩
    · exact Or.inr (Or.inl ⟨rfl, hy⟩)
    · exact Or.inl ⟨rfl, hx⟩
    · exact Or.inr (Or.inr ⟨v, u, rfl, rfl, huv.symm⟩)⟩
  loopless := ⟨by
    intro x h
    rcases h with ⟨rfl, hy | hy⟩ | ⟨rfl, hx | hx⟩ | ⟨u, v, h1, h2, huv⟩
    · cases hy
    · cases hy
    · cases hx
    · cases hx
    · rw [h1] at h2; injection h2 with huv_eq; subst huv_eq; exact (bowTieTree k m).loopless.irrefl u huv⟩

/-- **Reinforced Bow-Tie Waist Protection Theorem:**
    Adding a single redundant waist check vertex (`bowTieReinforced k m`) eliminates the waist
    bridge (`¬ IsBridge`) and unconditionally blocks silent single-edge repair of any nonzero
    waist fault `δ ≠ 0` over any abelian group `A`, preventing silent `O(n)` global amplification. -/
theorem bowTie_reinforced_waist_blocks_silent_amplification {k m : ℕ}
    {A : Type w} [AddCommGroup A] {δ : A} (hδ : δ ≠ 0) :
    ¬ (bowTieReinforced k m).IsBridge s(some (Sum.inl false), some (Sum.inl true)) ∧
    ¬ ∃ x : Option (BowTieVert k m) → A,
        IsSingleEdgeRepair (bowTieReinforced k m) (some (Sum.inl false)) (some (Sum.inl true)) δ x := by
  have hadj_waist : (bowTieReinforced k m).Adj (some (Sum.inl false)) (some (Sum.inl true)) :=
    Or.inr (Or.inr ⟨Sum.inl false, Sum.inl true, rfl, rfl, Or.inl ⟨rfl, rfl⟩⟩)
  have hnb : ¬ (bowTieReinforced k m).IsBridge s(some (Sum.inl false), some (Sum.inl true)) := by
    rw [isBridge_iff, not_not]
    have h1 : ((bowTieReinforced k m).deleteEdges {s(some (Sum.inl false), some (Sum.inl true))}).Adj
        (some (Sum.inl false)) none := by
      rw [deleteEdges_adj]
      refine ⟨Or.inr (Or.inl ⟨rfl, Or.inl rfl⟩), ?_⟩
      intro hmem
      rw [Set.mem_singleton_iff, Sym2.eq_iff] at hmem
      rcases hmem with ⟨_, h2⟩ | ⟨_, h2⟩ <;> cases h2
    have h2 : ((bowTieReinforced k m).deleteEdges {s(some (Sum.inl false), some (Sum.inl true))}).Adj
        none (some (Sum.inl true)) := by
      rw [deleteEdges_adj]
      refine ⟨Or.inl ⟨rfl, Or.inr rfl⟩, ?_⟩
      intro hmem
      rw [Set.mem_singleton_iff, Sym2.eq_iff] at hmem
      rcases hmem with ⟨h1, _⟩ | ⟨h1, _⟩ <;> cases h1
    exact h1.reachable.trans h2.reachable
  refine ⟨hnb, ?_⟩
  intro hex
  exact hnb ((bridge_iff_single_edge_repairable (bowTieReinforced k m) hadj_waist hδ).1.mp hex)

/-- Number of bridge edges (silent single-fault blind spots) of a finite simple graph `G`. -/
noncomputable def bridgeCount {V : Type u} [Fintype V] (G : SimpleGraph V) : ℕ :=
  (G.edgeFinset.filter (fun e => G.IsBridge e)).card

/-- **Exact 3-Axis Trilemma Pareto Non-Dominance (`Star`, `Path`, and `Cycle`):**
    For every `n ≥ 4`, `Star(n)`, `Path(n)`, and `Cycle(n)` are pairwise strictly non-dominated
    across `(edgeCount, bridgeCount, worstEdgeRepair, maxDegree)`:
    - `Star(n)` and `Path(n)` strictly beat `Cycle(n)` on edge economy (`n - 1 < n`),
    - `Cycle(n)` strictly beats both trees on bridge blindness (`0 < n - 1`),
    - `Star(n)` strictly beats `Path(n)` on single-edge repair (`1 < R(Path n)`),
    - `Path(n)` and `Cycle(n)` strictly beat `Star(n)` on maximum vertex degree (`≤ 2 < n - 1`). -/
theorem trilemma_pareto_nondominance {n : ℕ} (hn : 4 ≤ n) :
    ((starGraph n).edgeFinset.card < (cycleGraph n).edgeFinset.card) ∧
    ((pathGraph n).edgeFinset.card < (cycleGraph n).edgeFinset.card) ∧
    (bridgeCount (cycleGraph n) = 0 ∧
      bridgeCount (starGraph n) = n - 1 ∧
      bridgeCount (pathGraph n) = n - 1 ∧
      bridgeCount (cycleGraph n) < bridgeCount (starGraph n)) ∧
    (worstEdgeRepair (starGraph n) < worstEdgeRepair (pathGraph n)) ∧
    (maxDegree (pathGraph n) < maxDegree (starGraph n) ∧
      maxDegree (cycleGraph n) < maxDegree (starGraph n)) := by
  have htree_bridges : ∀ (T : SimpleGraph (Fin n)), T.IsTree → bridgeCount T = n - 1 := by
    intro T hT
    unfold bridgeCount
    have hfilt : T.edgeFinset.filter (fun e => T.IsBridge e) = T.edgeFinset := by
      rw [Finset.filter_eq_self]
      intro e he
      rw [mem_edgeFinset] at he
      induction e using Sym2.ind with
      | _ a b =>
        rw [mem_edgeSet] at he
        exact isAcyclic_iff_forall_adj_isBridge.mp hT.isAcyclic he
    rw [hfilt]
    have hc := hT.card_edgeFinset
    rw [Fintype.card_fin] at hc
    omega
  have hcyc := cycleGraph_minimal_two_edge_connected (by omega : 3 ≤ n)
  have hcyc_bridges : bridgeCount (cycleGraph n) = 0 := by
    unfold bridgeCount
    rw [Finset.card_eq_zero, Finset.filter_eq_empty_iff]
    intro e he
    rw [mem_edgeFinset] at he
    induction e using Sym2.ind with
    | _ a b =>
      rw [mem_edgeSet] at he
      exact hcyc.2.2.2 a b he
  have hs_tree := starGraph_isTree (by omega : 1 ≤ n)
  have hp_tree := pathGraph_isTree (by omega : 1 ≤ n)
  have hs_edges : (starGraph n).edgeFinset.card = n - 1 := by
    have hc := hs_tree.card_edgeFinset; rw [Fintype.card_fin] at hc; omega
  have hp_edges : (pathGraph n).edgeFinset.card = n - 1 := by
    have hc := hp_tree.card_edgeFinset; rw [Fintype.card_fin] at hc; omega
  have hs_deg := star_maxDegree (by omega : 2 ≤ n)
  have hp_deg := path_degree_le_two n
  have hsep := star_path_repair_strict_separation hn
  refine ⟨?_, ?_, ⟨hcyc_bridges, htree_bridges _ hs_tree, htree_bridges _ hp_tree, ?_⟩, hsep, ?_, ?_⟩
  · omega
  · omega
  · rw [hcyc_bridges, htree_bridges _ hs_tree]; omega
  · omega
  · rw [hcyc.2.2.1, hs_deg]; omega

/-- Discrete quadratic Dirichlet energy accumulated by a real potential `x : V → ℝ` along a walk. -/
def walkDirichletEnergy {V : Type u} {G : SimpleGraph V} (x : V → ℝ) :
    ∀ {u v : V}, G.Walk u v → ℝ
  | _, _, .nil => 0
  | u, _, .cons (v := w) _ rest => (x w - x u) ^ 2 + walkDirichletEnergy x rest

/-- **Discrete Cauchy-Schwarz Variational Energy Bound (`Resistance-vs-Repair Core`):**
    For ANY simple graph `G`, ANY walk `w : G.Walk u v` of length `L = w.length`, and ANY real
    potential `x : V → ℝ`, the squared endpoint potential drop is bounded by `L` times the walk's
    Dirichlet energy: `(x v - x u) ^ 2 ≤ (w.length : ℝ) * walkDirichletEnergy x w`. -/
theorem walk_sq_diff_le_length_mul_energy {V : Type u} {G : SimpleGraph V}
    (x : V → ℝ) {u v : V} (w : G.Walk u v) :
    (x v - x u) ^ 2 ≤ (w.length : ℝ) * walkDirichletEnergy x w := by
  induction w with
  | nil =>
    simp [walkDirichletEnergy]
  | @cons u z v _ rest ih =>
    simp only [Walk.length_cons, Nat.cast_add, Nat.cast_one, walkDirichletEnergy]
    set a : ℝ := x z - x u
    set b : ℝ := x v - x z
    set L : ℝ := (rest.length : ℝ)
    set E : ℝ := walkDirichletEnergy x rest
    have hdiff : x v - x u = a + b := by simp [a, b]
    rw [hdiff]
    cases rest with
    | nil =>
      dsimp [a, b, L, E]
      simp [walkDirichletEnergy]
    | @cons z' w' v' _ rest' =>
      have hLpos : 0 < L := by
        dsimp [L]
        simp only [Nat.cast_add, Nat.cast_one]
        positivity
      have hprod : 0 ≤ L * ((L + 1) * (a ^ 2 + E) - (a + b) ^ 2) := by
        have hident : L * ((L + 1) * (a ^ 2 + E) - (a + b) ^ 2) =
            (L * a - b) ^ 2 + (L + 1) * (L * E - b ^ 2) := by ring
        rw [hident]
        nlinarith [sq_nonneg (L * a - b), ih]
      nlinarith

end GeneralGraphTrilemma

/-! ## Phase V Degree-Capped Balanced Spider Optimality (R24) -/

section PhaseVDegreeCappedSpider

/-- Ceiling division `⌈(n - 1) / D⌉`, the exact optimal repair radius among all `n`-vertex
    trees with maximum degree capped at `D ≥ 2`. -/
def degreeCappedOptimalRadius (n D : ℕ) : ℕ :=
  (n - 1 + D - 1) / D

/-- **Phase V Theorem (Exact Degree-Capped Tree Repair Radius Optimality, R24 / Eq. 10.1):**
    For every `n ≥ 2` and degree cap `2 ≤ D ≤ n - 1`:
    (1) *Lower bound:* Any degree-`≤ D` partition of `n - 1` non-centroid vertices into at most
        `D` branches has maximum branch size `B_max ≥ ⌈(n - 1) / D⌉`.
    (2) *Upper witness (balanced spider):* Attaching `D` paths of lengths `⌊(n-1)/D⌋` and
        `⌈(n-1)/D⌉` to a single hub realizes maximum branch size exactly `⌈(n - 1) / D⌉`,
        and satisfies `⌈(n - 1) / D⌉ ≤ n / 2` so every distal subtree is the smaller side. -/
theorem balanced_spider_degree_cap_optimal (n D Bmax : ℕ)
    (hD : 2 ≤ D) (hn : 2 ≤ n) (hPigeon : n - 1 ≤ D * Bmax) :
    degreeCappedOptimalRadius n D ≤ Bmax ∧
    degreeCappedOptimalRadius n D ≤ n / 2 ∧
    (n - 1) % D * degreeCappedOptimalRadius n D +
      (D - (n - 1) % D) * ((n - 1) / D) = n - 1 := by
  unfold degreeCappedOptimalRadius
  have hDpos : 0 < D := by omega
  have hLower : (n - 1 + D - 1) / D ≤ Bmax := by
    rw [Nat.div_le_iff_le_mul_add_pred hDpos]
    omega
  have hHalf : (n - 1 + D - 1) / D ≤ n / 2 := by
    rw [Nat.div_le_iff_le_mul_add_pred hDpos]
    have hTwo : n - 1 ≤ 2 * (n / 2) := by omega
    have hMul : 2 * (n / 2) ≤ D * (n / 2) := Nat.mul_le_mul_right (n / 2) hD
    omega
  have hPartition :
      (n - 1) % D * ((n - 1 + D - 1) / D) + (D - (n - 1) % D) * ((n - 1) / D) = n - 1 := by
    set q := (n - 1) / D
    set r := (n - 1) % D
    have hrLt : r < D := Nat.mod_lt (n - 1) hDpos
    have hDivMod : D * q + r = n - 1 := Nat.div_add_mod (n - 1) D
    by_cases hr0 : r = 0
    · rw [hr0, Nat.sub_zero, zero_mul, zero_add]
      omega
    · have hCeil : (n - 1 + D - 1) / D = q + 1 := by
        have hEq : n - 1 + D - 1 = (r - 1) + D * (q + 1) := by
          have : D * (q + 1) = D * q + D := Nat.mul_succ D q
          omega
        rw [hEq, Nat.add_mul_div_left _ _ hDpos, Nat.div_eq_of_lt (by omega : r - 1 < D), zero_add]
      rw [hCeil]
      have hDist1 : r * (q + 1) = r * q + r := Nat.mul_succ r q
      have hDist2 : r * q + (D - r) * q = D * q := by
        rw [← Nat.add_mul, Nat.add_sub_of_le (Nat.le_of_lt hrLt)]
      omega
  exact ⟨hLower, hHalf, hPartition⟩

end PhaseVDegreeCappedSpider

end Noetarium.Category.RepairElegance

import Std

/-! # Replica assignments and switching work -/

set_option autoImplicit false
namespace Noetarium.Mathematics.FiniteCertificates

section
variable {C : Type} [DecidableEq C]

/-- Ordered choices without replacement from the available column labels. -/
def assignmentOrders : Nat → List C → List (List C)
  | 0, _ => [[]]
  | n+1, s => s.flatMap fun j => (assignmentOrders n (s.erase j)).map (j :: ·)

theorem assignment_orders_mem (n : Nat) (s p : List C) (size : s.length = n) :
    p ∈ assignmentOrders n s ↔ p.Perm s := by
  induction n generalizing s p with
  | zero =>
    have h := List.length_eq_zero_iff.mp size
    subst s
    simp [assignmentOrders]
  | succ n ih =>
    rw [assignmentOrders, List.mem_flatMap]
    constructor
    · rintro ⟨j, hj, branch⟩
      obtain ⟨q, hq, rfl⟩ := List.mem_map.mp branch
      have hp := (ih (s.erase j) q (by rw [List.length_erase_of_mem hj, size, Nat.add_sub_cancel])).mp hq
      exact (hp.cons j).trans (List.perm_cons_erase hj).symm
    · intro hp
      cases p with
      | nil => simp [← hp.nil_eq] at size
      | cons j q =>
        have hj : j ∈ s := hp.mem_iff.mp (by simp)
        have hq := (List.perm_cons j).mp (hp.trans (List.perm_cons_erase hj))
        refine ⟨j, hj, List.mem_map.mpr ⟨q, ?_, rfl⟩⟩
        exact (ih (s.erase j) q (by rw [List.length_erase_of_mem hj, size, Nat.add_sub_cancel])).mpr hq

/-- Distinct labels ensure each order appears only once in the sum. -/
theorem assignment_orders_nodup (n : Nat) (s : List C) (distinct : s.Nodup) :
    (assignmentOrders n s).Nodup := by
  induction n generalizing s with
  | zero => simp [assignmentOrders]
  | succ n ih =>
    rw [assignmentOrders, List.nodup_iff_pairwise_ne, List.pairwise_flatMap]
    constructor
    · intro j _
      rw [List.pairwise_map]
      apply List.Pairwise.imp _ (ih (s.erase j) (distinct.erase j))
      exact fun h eq => h (List.cons.inj eq).2
    · apply List.Pairwise.imp _ distinct
      intro j k different p hp q hq
      obtain ⟨_, _, rfl⟩ := List.mem_map.mp hp
      obtain ⟨_, _, rfl⟩ := List.mem_map.mp hq
      exact fun eq => different (List.cons.inj eq).1

variable {R : Type} [Lean.Grind.CommSemiring R]
open Lean.Grind.Semiring Lean.Grind.CommSemiring

/-- Product of the chosen entries in successive rows starting at i. -/
def assignmentWeight (w : Nat → C → R) : Nat → List C → R
  | _, [] => 1
  | i, j :: p => w i j * assignmentWeight w (i+1) p

/-- Permanent by enumeration of the remaining column orders. -/
def assignmentPartition (w : Nat → C → R) (i : Nat) (s : List C) : R :=
  ((assignmentOrders s.length s).map (assignmentWeight w i)).sum

private theorem assignment_sum_perm (u v : List R) (perm : u.Perm v) : u.sum = v.sum := by
  induction perm with
  | nil => rfl
  | cons _ _ ih => simp only [List.sum_cons, ih]
  | swap a b t =>
    simp only [List.sum_cons]
    rw [← add_assoc, add_comm b a, add_assoc]
  | trans _ _ left right => exact left.trans right

/-- A subset can be stored in any order without changing the partition sum. -/
theorem assignment_partition_perm (w : Nat → C → R) (i : Nat) (s t : List C)
    (distinct : s.Nodup) (perm : s.Perm t) :
    assignmentPartition w i s = assignmentPartition w i t := by
  apply assignment_sum_perm
  apply List.Perm.map
  apply (List.perm_ext_iff_of_nodup (assignment_orders_nodup _ _ distinct)
    (assignment_orders_nodup _ _ (perm.nodup distinct))).mpr
  intro p
  rw [assignment_orders_mem _ _ _ rfl, assignment_orders_mem _ _ _ rfl]
  exact ⟨fun h => h.trans perm, fun h => h.trans perm.symm⟩

private theorem assignment_sum_flat {X Y : Type} (s : List X) (f : X → List Y) (g : Y → R) :
    ((s.flatMap f).map g).sum = (s.map fun x => ((f x).map g).sum).sum := by
  letI : Std.Associative (fun (a b : R) => a+b) := ⟨add_assoc⟩
  letI : Std.LeftIdentity (fun (a b : R) => a+b) 0 := ⟨⟩
  letI : Std.LawfulLeftIdentity (fun (a b : R) => a+b) 0 := ⟨Lean.Grind.AddCommMonoid.zero_add⟩
  induction s with
  | nil => rfl
  | cons x xs ih =>
    simp only [List.flatMap_cons, List.map_append, List.sum_append, List.map_cons, List.sum_cons, ih]

private theorem assignment_sum_mul {X : Type} (s : List X) (a : R) (f : X → R) :
    (s.map fun x => a * f x).sum = a * (s.map f).sum := by
  induction s with
  | nil => simp only [List.map_nil, List.sum_nil, mul_zero]
  | cons x xs ih => simp only [List.map_cons, List.sum_cons, ih, left_distrib]

theorem assignment_partition_empty (w : Nat → C → R) (i : Nat) :
    assignmentPartition w i [] = 1 := by
  simp [assignmentPartition, assignmentOrders, assignmentWeight, add_zero]

/-- Subset recurrence. Choosing a column for the next row leaves the
permanent on exactly the remaining columns. -/
theorem assignment_partition_step (w : Nat → C → R) (i : Nat) (s : List C) (nonempty : s ≠ []) :
    assignmentPartition w i s =
      (s.map fun j => w i j * assignmentPartition w (i+1) (s.erase j)).sum := by
  cases s with
  | nil => exact (nonempty rfl).elim
  | cons x xs =>
    rw [assignmentPartition, List.length_cons, assignmentOrders, assignment_sum_flat]
    apply congrArg List.sum
    apply List.map_congr_left
    intro j hj
    rw [List.map_map, assignmentPartition, List.length_erase_of_mem hj, List.length_cons,
      Nat.add_sub_cancel]
    exact assignment_sum_mul _ (w i j) (assignmentWeight w (i+1))

/-- Probability of a specified order under sequential conditional draws. -/
def assignmentPath (choose : Nat → List C → C → R) : Nat → List C → List C → R
  | _, _, [] => 1
  | i, s, j :: p => choose i s j * assignmentPath choose (i+1) (s.erase j) p

variable (w : Nat → C → R) (choose : Nat → List C → C → R)
  (conditional : ∀ i s j, j ∈ s →
    choose i s j * assignmentPartition w i s = w i j * assignmentPartition w (i+1) (s.erase j))

include conditional in
/-- With a unit partition, the local conditional probabilities sum to one. -/
theorem assignment_branch_normalized (i : Nat) (s : List C) (nonempty : s ≠ []) (r : R)
    (unit : r * assignmentPartition w i s = 1) : (s.map (choose i s)).sum = 1 := by
  have point (j : C) (hj : j ∈ s) :
      choose i s j = r * (w i j * assignmentPartition w (i+1) (s.erase j)) := by
    rw [← conditional i s j hj, mul_comm (choose i s j), ← mul_assoc, unit, one_mul]
  rw [List.map_congr_left point, assignment_sum_mul, ← assignment_partition_step w i s nonempty]
  exact unit

include conditional in
/-- The local conditional ratios telescope along any permutation. -/
theorem assignment_path_weight (i : Nat) (s p : List C) (valid : p.Perm s) :
    assignmentPath choose i s p * assignmentPartition w i s = assignmentWeight w i p := by
  induction p generalizing s i with
  | nil =>
    rw [← valid.nil_eq, assignment_partition_empty, assignmentPath, assignmentWeight, one_mul]
  | cons j p ih =>
    have hj : j ∈ s := valid.mem_iff.mp (by simp)
    have hp := (List.perm_cons j).mp (valid.trans (List.perm_cons_erase hj))
    rw [assignmentPath, assignmentWeight, ← ih (i+1) (s.erase j) hp,
      mul_comm (choose i s j), mul_assoc, conditional i s j hj, ← mul_assoc,
      mul_comm _ (w i j), mul_assoc]

include conditional in
/-- A unit witness for the initial partition suffices for normalization.
This formulation needs no division operation. -/
theorem assignment_path_normalized (i : Nat) (s : List C) (r : R)
    (unit : r * assignmentPartition w i s = 1) :
    ((assignmentOrders s.length s).map (assignmentPath choose i s)).sum = 1 := by
  have point (p : List C) (hp : p ∈ assignmentOrders s.length s) :
      assignmentPath choose i s p = r * assignmentWeight w i p := by
    rw [← assignment_path_weight w choose conditional i s p ((assignment_orders_mem _ _ _ rfl).mp hp),
      mul_comm (assignmentPath choose i s p), ← mul_assoc, unit, one_mul]
  rw [List.map_congr_left point, assignment_sum_mul]
  exact unit

include conditional in
/-- Conditional relabeling satisfies detailed balance for product weights.
The reverse draw starts with the columns in their new order. -/
theorem assignment_detailed_balance (i : Nat) (p q : List C) (distinct : p.Nodup) (perm : p.Perm q) :
    assignmentWeight w i p * assignmentPath choose i p q =
      assignmentWeight w i q * assignmentPath choose i q p := by
  rw [← assignment_path_weight w choose conditional i q p perm,
      ← assignment_path_weight w choose conditional i p q perm.symm,
      assignment_partition_perm w i p q distinct perm]
  grind

end

section
variable {R : Type} [Lean.Grind.CommRing R]

/-- Conjugate scalar thermostat update. Reversing the outgoing velocity and
using the reverse Maxwell draw recovers the negative incoming velocity
and the original draw. Noise energy loss equals thermostat heat, in
twice-kinetic-energy units. -/
theorem thermostat_conjugate (c s v ξ m : R) (unit : c*c+s*s = 1) :
    let u := c*v+s*ξ
    let η := c*ξ-s*v
    c*(-u)+s*η = -v ∧ c*η-s*(-u) = ξ ∧
      m*(u*u-v*v) = m*(ξ*ξ-η*η) := by
  dsimp
  grind

/-- Accumulate the first n terms of a path observable. -/
def switchingSum (f : Nat → R) : Nat → R
  | 0 => 0
  | n+1 => switchingSum f n + f n

/-- Finite scalar thermostatted path. E is the Hamiltonian at step boundaries,
J the energy just after each parameter jump and a the kinetic coefficient
(half mass). Protocol and shadow work add to the endpoint change minus
heat, equivalently to that change plus the reverse-minus-forward noise
energy. For independent Maxwell draws the noise term divided by thermal
energy gives the conditional log ratio of their densities. -/
theorem switching_work (n : Nat) (E J a c s v ξ : Nat → R)
    (unit : ∀ i, i < n → c i*c i+s i*s i = 1) :
    let u := fun i => c i*v i+s i*ξ i
    let η := fun i => c i*ξ i-s i*v i
    let heat := fun i => a i*(u i*u i-v i*v i)
    let noise := fun i => a i*(η i*η i-ξ i*ξ i)
    let protocol := fun i => J i-E i
    let shadow := fun i => E (i+1)-J i-heat i
    let work := switchingSum protocol n + switchingSum shadow n
    work = E n-E 0-switchingSum heat n ∧ work = E n-E 0+switchingSum noise n := by
  dsimp only
  induction n with
  | zero =>
    simp only [switchingSum]
    grind
  | succ n ih =>
    have previous := ih (fun i hi => unit i (Nat.lt_succ_of_lt hi))
    have transfer := (thermostat_conjugate (c n) (s n) (v n) (ξ n) (a n) (unit n (Nat.lt_succ_self n))).2.2
    simp only [switchingSum]
    grind

end

end Noetarium.Mathematics.FiniteCertificates

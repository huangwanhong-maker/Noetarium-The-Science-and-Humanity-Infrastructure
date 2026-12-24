/-!
# Noetarium.CFSEOS.RevisionCarry

Shared machine-checked (`F2`, zero-`sorry`, standard axioms only) certificate of
revision-safe carry, Five-Tuple Dynamical Provenance Warrants, joint-panel
coverage failure, empty-feasible vacuity guards, and Löb-respecting fixed-kernel
object certification — proved once and reused across `S05`, `S37`, `S44`, and `S53`.
-/

namespace Noetarium.CFSEOS.RevisionCarry

/-- Five-Tuple Dynamical Provenance Warrant (`S37`): binds an observed event trace
    simultaneously to occurrence time, recording time, ingestion time, active
    dynamical schema epoch `σ_epoch`, and recording kernel identifier `κ_rec`. -/
structure ProvenanceWarrant where
  tOccur : Nat
  tRecord : Nat
  tIngest : Nat
  sigmaEpoch : Nat
  kappaRec : Nat
  deriving DecidableEq, Repr

/-- Anti-hindsight admissibility predicate at replay cutoff `(t_cut, epoch_cut)`:
    only events already recorded and ingested on or before `t_cut` under a schema
    epoch `≤ epoch_cut` may enter historical reconstruction. -/
def admissibleAt (w : ProvenanceWarrant) (tCut epochCut : Nat) : Prop :=
  w.tOccur ≤ w.tRecord ∧
  w.tRecord ≤ w.tIngest ∧
  w.tIngest ≤ tCut ∧
  w.sigmaEpoch ≤ epochCut

/-- **Theorem 1 (Anti-Hindsight Replay Monotonicity):**
    Advancing the replay cutoff `(t_cut, epoch_cut)` monotonically preserves
    every previously admitted trace without retroactively invalidating past history. -/
theorem admissibleAt_monotone (w : ProvenanceWarrant)
    {t1 t2 e1 e2 : Nat} (ht : t1 ≤ t2) (he : e1 ≤ e2)
    (h : admissibleAt w t1 e1) : admissibleAt w t2 e2 :=
  ⟨h.1, h.2.1, Nat.le_trans h.2.2.1 ht, Nat.le_trans h.2.2.2 he⟩

/-- **Theorem 2 (Hindsight Isolation Guard):**
    Any record ingested strictly after `tCut` is provably excluded from replay at `tCut`. -/
theorem future_ingest_excluded (w : ProvenanceWarrant) (tCut epochCut : Nat)
    (hfut : tCut < w.tIngest) : ¬ admissibleAt w tCut epochCut := by
  intro hadm
  exact Nat.not_le.mpr hfut hadm.2.2.1

/-! ## Shared Revision-Safe Carry Certificate (Upgraded From `EventRevision`) -/

section CarryCore

variable {W X Y : Type}

/-- An observation or archive panel `p : W → X` evaluated on admissible worlds `A`. -/
def Possible (A : W → Prop) (p : W → X) (x : X) : Prop :=
  ∃ w, A w ∧ p w = x

/-- A universal conclusion `Q` holds on every admissible world consistent with reading `x`. -/
def Holds (A : W → Prop) (p : W → X) (x : X) (Q : W → Prop) : Prop :=
  ∀ w, A w → p w = x → Q w

/-- A conclusion `Q` is *live* on reading `x` if at least one admissible world witnesses `x`
    AND every such world satisfies `Q` (blocking vacuous truth on empty fibers!). -/
def Live (A : W → Prop) (p : W → X) (x : X) (Q : W → Prop) : Prop :=
  Possible A p x ∧ Holds A p x Q

/-- A revised archive `(A', q)` covers an earlier archive `(A, p)` at readings `(x, y)`
    iff every world compatible with `(A', q, y)` is also compatible with `(A, p, x)`. -/
def Covered (A : W → Prop) (p : W → X) (x : X)
    (A' : W → Prop) (q : W → Y) (y : Y) : Prop :=
  ∀ w, A' w → q w = y → A w ∧ p w = x

/-- **Theorem 3 (Revision-Safe Carry Soundness):**
    If `(A', q, y)` covers `(A, p, x)`, every conclusion holding under `(A, p, x)`
    carries soundly to `(A', q, y)`. -/
theorem carry (A : W → Prop) (p : W → X) (x : X)
    (A' : W → Prop) (q : W → Y) (y : Y) (Q : W → Prop)
    (hcov : Covered A p x A' q y) (hQ : Holds A p x Q) :
    Holds A' q y Q := by
  intro w hA' hq
  obtain ⟨hA, hp⟩ := hcov w hA' hq
  exact hQ w hA hp

/-- **Theorem 4 (Exact Carry Characterization Criterion):**
    Every conclusion `Q` carries from `(A, p, x)` to `(A', q, y)` if and only if
    `(A', q, y)` covers `(A, p, x)`. -/
theorem carry_criterion (A : W → Prop) (p : W → X) (x : X)
    (A' : W → Prop) (q : W → Y) (y : Y) :
    (∀ Q : W → Prop, Holds A p x Q → Holds A' q y Q) ↔
    Covered A p x A' q y := by
  constructor
  · intro hAll w hA' hq
    have hSelf : Holds A p x (fun u => A u ∧ p u = x) := fun u hA hp => ⟨hA, hp⟩
    exact hAll (fun u => A u ∧ p u = x) hSelf w hA' hq
  · intro hcov Q hQ
    exact carry A p x A' q y Q hcov hQ

/-- **Theorem 5 (Transitive Revision Chains):** -/
theorem covered_trans {Z : Type}
    (A1 : W → Prop) (p1 : W → X) (x1 : X)
    (A2 : W → Prop) (p2 : W → Y) (x2 : Y)
    (A3 : W → Prop) (p3 : W → Z) (x3 : Z)
    (h12 : Covered A1 p1 x1 A2 p2 x2)
    (h23 : Covered A2 p2 x2 A3 p3 x3) :
    Covered A1 p1 x1 A3 p3 x3 := by
  intro w hA3 hp3
  obtain ⟨hA2, hp2⟩ := h23 w hA3 hp3
  exact h12 w hA2 hp2

/-- **Theorem 6 (Vacuity Guard on Empty Feasible Fibers):**
    If no admissible world witnesses `x`, every conclusion holds vacuously
    yet NO conclusion is `Live`. -/
theorem empty_fiber_vacuous_not_live (A : W → Prop) (p : W → X) (x : X) (Q : W → Prop)
    (hempty : ¬ Possible A p x) :
    Holds A p x Q ∧ ¬ Live A p x Q := by
  constructor
  · intro w hA hp
    exact False.elim (hempty ⟨w, hA, hp⟩)
  · intro hlive
    exact hempty hlive.1

/-- **Theorem 7 (Joint-Panel Coverage Failure Witness):**
    Separate coverage of two marginal panels `p1` and `p2` does NOT guarantee
    coverage of the joint panel `(p1, p2)`. -/
theorem joint_panel_coverage_failure_witness :
    let A : Bool × Bool → Prop := fun w => w.1 = w.2
    let A' : Bool × Bool → Prop := fun _ => True
    let p1 : Bool × Bool → Bool := Prod.fst
    let p2 : Bool × Bool → Bool := Prod.snd
    (∀ w, A' w → p1 w = true → ∃ u, A u ∧ p1 u = true) ∧
    (∀ w, A' w → p2 w = false → ∃ u, A u ∧ p2 u = false) ∧
    ¬ (∃ u, A u ∧ p1 u = true ∧ p2 u = false) := by
  refine ⟨?_, ?_, ?_⟩
  · intro _ _ _; exact ⟨(true, true), rfl, rfl⟩
  · intro _ _ _; exact ⟨(false, false), rfl, rfl⟩
  · rintro ⟨⟨a, b⟩, hab, ha, hb⟩
    simp only at hab ha hb
    rw [ha, hb] at hab
    exact Bool.noConfusion hab

end CarryCore

/-! ## Löb-Respecting Fixed-Kernel Object Certification (`S05`, `S44`) -/

/-- A fixed proof kernel `K` checking object-level predicates on mutable unit schemas
    without attempting self-certification of its own soundness (`Löb's obstacle`). -/
structure FixedKernel (Schema : Type) (PropObj : Schema → Prop) where
  check : Schema → Bool
  sound : ∀ s, check s = true → PropObj s

/-- **Theorem 8 (Object-Level Migration Admission Soundness):**
    If a fixed kernel `K` accepts a mutated schema `s'`, then `PropObj s'` holds
    regardless of how `s'` was proposed (by evolutionary search, neural heuristic, or external tool). -/
theorem fixed_kernel_admits_only_sound {Schema : Type} {PropObj : Schema → Prop}
    (K : FixedKernel Schema PropObj) (propose : Schema → Schema) (s : Schema)
    (hok : K.check (propose s) = true) :
    PropObj (propose s) :=
  K.sound (propose s) hok

end Noetarium.CFSEOS.RevisionCarry

/-!
# Noetarium.CFSEOS.SpinfoamEpistemology

Machine-checked (`F2`, zero-`sorry`, pure `Init`, standard axioms only) formalization
of **Spinfoam Epistemology and the Critique of the Spin-Network Illusion**:

1. **The Spin-Network Illusion — Foliation-Projection Information Loss & False-Certainty Injection:**
   - Formalizes non-foliated general boundary dossiers with cross-epoch transport and
     2-cell framing holonomy over both `Bool` (`Z/2`) and the non-Abelian symmetric
     group `S₃`.
   - Proves that collapsing a general boundary onto a single equal-time spatial slice
     (`Π_slice`) destroys cross-epoch holonomy, refutes every snapshot decoder, and
     injects false certainty into previously identifiable or properly ambiguous fibers.
   - Proves that chronological flattening via any injective scalar timestamp injects
     spurious causal order on every concurrent (spacelike) pair, breaks non-Abelian
     product order invariance on `S₃`, and distinguishes flat-loop path anachronism
     (substituting identity for nontrivial transport `∇_γ ≠ id`) from loop curvature.
   - Distinguishes past-cone co-present receipt (`J⁻(o)`) from synchronic simultaneity.

2. **Epistemic Covariance Principle — Gauge & Frame Invariance as Objectivity:**
   - Formalizes admissible gauge/frame group actions on bulk worlds and boundary records
     with equivariant recording and gauge-invariant target queries.
   - Proves universally that covariant fiber images and computable tripartite epistemic
     verdicts are strictly invariant under every admissible gauge/frame transformation.
   - Proves exact conjugacy-class and flatness invariance under non-Abelian `S₃` vertex
     re-gauging, contrasted with an explicit frame-bias witness where a non-covariant
     coordinate estimator flips verdicts under pure re-gauging.
   - Proves relabeling covariance closure and shared-convention quotient identifiability.

3. **Horizon-Modesty & Tripartite Epistemic Verdict Soundness:**
   - Formalizes the tripartite epistemic protocol (`uniqueCertified | localizedConflict |
     horizonRefusal`) over arbitrary finite admissible world classes.
   - Proves universally that every forced-choice point estimator violates epistemic
     soundness whenever a witness-pair bulk equivalence fiber exists, whereas the
     computable tripartite evaluator satisfies universal zero false certainty, conflict
     soundness, witness-pair refusal soundness, completeness on unique fibers, and full
     gauge covariance.
   - Proves algebraic Duhem--Quine underdetermination (`O(T, A) = T ⊕ A`), silent
     flat-face open-cylinder (`β₂ = 0`) horizon refusal, and monotone refinement under
     additional boundary observation channels.

4. **Three-Register (`O`/`R`/`M`) Non-Delegation & Epistemic Boundary Theorem:**
   - Formalizes formal-relational consistency (`R`), empirical model fit (`M`), and
     normative/institutional value weighting (`O`).
   - Proves constructive separation witnesses: `R`-consistency does not entail `M`-truth;
     `M`-fit does not entail `R`-identifiability; joint `R × M` closure does not uniquely
     determine or authorize automated closure in `O`.
   - Proves the universal Pareto Non-Dominance Neutrality Theorem: every two
     Pareto-incomparable multi-criteria profiles admit strictly positive linear
     scalarizations reversing their rank order, forbidding neutral scalar collapse.
   - Formalizes `RegisterOGuard` and standing-to-contest refutation via witness pairs.

5. **Cross-Domain Structural Equivalence of Boundary-to-Bulk Obstructions:**
   - Proves explicit finite boundary-to-bulk obstruction theorems for (i) cosmological
     past-light-cone horizons (Malament--Manchak finite analog), (ii) Cartwright--Hardie
     social-policy support-factor transport, and (iii) heterochronic judicial admissibility.
   - Proves the functorial Pullback Theorem transporting `WitnessPair` obstructions
     across domain simulations and embeds one canonical obstruction kernel simultaneously
     into all three domains.
-/

namespace Noetarium.CFSEOS.SpinfoamEpistemology

/-! ## Shared Algebraic Primitives: Non-Abelian Group `S₃` and Witness Pairs -/

/-- Exact 6-element non-Abelian symmetric group `S₃ = ⟨r, s | r³ = s² = 1, srs = r⁻¹⟩`. -/
inductive S3 where
  | e   : S3
  | r   : S3
  | r2  : S3
  | s   : S3
  | sr  : S3
  | sr2 : S3
  deriving DecidableEq, Repr

/-- Exact multiplication table of `S₃`. -/
def S3.mul : S3 → S3 → S3
  | .e,   x    => x
  | x,    .e   => x
  | .r,   .r   => .r2
  | .r,   .r2  => .e
  | .r,   .s   => .sr2
  | .r,   .sr  => .s
  | .r,   .sr2 => .sr
  | .r2,  .r   => .e
  | .r2,  .r2  => .r
  | .r2,  .s   => .sr
  | .r2,  .sr  => .sr2
  | .r2,  .sr2 => .s
  | .s,   .r   => .sr
  | .s,   .r2  => .sr2
  | .s,   .s   => .e
  | .s,   .sr  => .r
  | .s,   .sr2 => .r2
  | .sr,  .r   => .sr2
  | .sr,  .r2  => .s
  | .sr,  .s   => .r2
  | .sr,  .sr  => .e
  | .sr,  .sr2 => .r
  | .sr2, .r   => .s
  | .sr2, .r2  => .sr
  | .sr2, .s   => .r
  | .sr2, .sr  => .r2
  | .sr2, .sr2 => .e

/-- Exact group inverse in `S₃`. -/
def S3.inv : S3 → S3
  | .e   => .e
  | .r   => .r2
  | .r2  => .r
  | .s   => .s
  | .sr  => .sr
  | .sr2 => .sr2

theorem S3.mul_assoc (a b c : S3) : S3.mul (S3.mul a b) c = S3.mul a (S3.mul b c) := by
  cases a <;> cases b <;> cases c <;> rfl

theorem S3.mul_e (a : S3) : S3.mul a .e = a := by
  cases a <;> rfl

theorem S3.e_mul (a : S3) : S3.mul .e a = a := by
  cases a <;> rfl

theorem S3.mul_inv_self (a : S3) : S3.mul a (S3.inv a) = .e := by
  cases a <;> rfl

theorem S3.inv_mul_self (a : S3) : S3.mul (S3.inv a) a = .e := by
  cases a <;> rfl

theorem S3.inv_mul (a b : S3) : S3.inv (S3.mul a b) = S3.mul (S3.inv b) (S3.inv a) := by
  cases a <;> cases b <;> rfl

/-- Exact witness-pair certificate proving a target query `q` is non-identifiable within
    an admissible model class `Adm` given identical boundary record `rec`. -/
structure WitnessPair {W R T : Type} (Adm : W → Prop) (rec : W → R) (q : W → T) where
  w1         : W
  w2         : W
  adm1       : Adm w1
  adm2       : Adm w2
  sameRecord : rec w1 = rec w2
  diffTarget : q w1 ≠ q w2

/-! ## Section 1: The Spin-Network Illusion — Foliation-Projection Information Loss & False Certainty -/

section SpinNetworkIllusion

/-- A heterochronic two-epoch general-boundary dossier with a present-epoch spatial slice
    `presentVal : Bool`, a past-epoch observation `pastVal : Bool`, and two parallel
    cross-epoch transport paths `(gLeft, gRight) : Bool × Bool` forming a 2-cell face
    whose framing holonomy is `xor gLeft gRight`. -/
structure GeneralBoundaryDossier where
  presentVal : Bool
  pastVal    : Bool
  gLeft      : Bool
  gRight     : Bool
  deriving DecidableEq, Repr

/-- Framing holonomy of the cross-epoch 2-cell in `Z/2` (`false` = flat/consistent,
    `true` = curved/obstructed framing holonomy). -/
def dossierHolonomy (d : GeneralBoundaryDossier) : Bool :=
  xor d.gLeft d.gRight

/-- Equal-time spatial slice projection `Π_slice` implementing the Spin-Network Illusion:
    retains only the synchronous present-epoch vertex snapshot and discards past-epoch
    observations and cross-epoch 2-cell transport connections. -/
def sliceProject (d : GeneralBoundaryDossier) : Bool :=
  d.presentVal

/-- Flat general-boundary dossier (`holonomy = false`). -/
def flatDossier : GeneralBoundaryDossier := ⟨true, true, false, false⟩

/-- Curved general-boundary dossier (`holonomy = true`) sharing the identical
    present-epoch spatial snapshot `presentVal = true`. -/
def curvedDossier : GeneralBoundaryDossier := ⟨true, true, false, true⟩

/-- **Theorem 1.1 (Foliation-Projection Holonomy Destruction):**
    Collapsing a non-foliated general boundary via the equal-time slice projection
    `Π_slice` maps a globally consistent flat dossier and a genuinely curved,
    holonomy-obstructed dossier to the exact same synchronous snapshot. -/
theorem slice_projection_destroys_holonomy :
    sliceProject flatDossier = sliceProject curvedDossier ∧
    dossierHolonomy flatDossier = false ∧
    dossierHolonomy curvedDossier = true := by
  decide

/-- **Theorem 1.2 (Universal Impossibility of Snapshot Decoders):**
    No deterministic estimator `E_snap : Bool → Bool` operating solely on single-slice
    spin-network snapshots can faithfully detect cross-epoch framing holonomy across
    general-boundary dossiers. -/
theorem slice_projection_refutes_all_snapshot_decoders (E : Bool → Bool) :
    ¬ (∀ d : GeneralBoundaryDossier, E (sliceProject d) = dossierHolonomy d) := by
  intro hall
  have h1 := hall flatDossier
  have h2 := hall curvedDossier
  have hproj : sliceProject flatDossier = sliceProject curvedDossier := rfl
  rw [hproj] at h1
  have heq : dossierHolonomy flatDossier = dossierHolonomy curvedDossier := h1.symm.trans h2
  exact Bool.noConfusion heq

/-- **Theorem 1.3 (Slice Projection Injects False Certainty):**
    On the full general-boundary dossier, `dossierHolonomy` is uniquely determined by the
    boundary data (`rec = id`), yet after applying `Π_slice` a nontrivial `WitnessPair`
    emerges, forcing every point estimator on the projected slice into false certainty. -/
def sliceFalseCertaintyWitness :
    WitnessPair (fun _ : GeneralBoundaryDossier => True) sliceProject dossierHolonomy where
  w1 := flatDossier
  w2 := curvedDossier
  adm1 := trivial
  adm2 := trivial
  sameRecord := rfl
  diffTarget := by decide

theorem slice_projection_injects_false_certainty :
    (∀ d1 d2 : GeneralBoundaryDossier, d1 = d2 → dossierHolonomy d1 = dossierHolonomy d2) ∧
    (∀ E : Bool → Bool,
      E (sliceProject sliceFalseCertaintyWitness.w1) ≠ dossierHolonomy sliceFalseCertaintyWitness.w1 ∨
      E (sliceProject sliceFalseCertaintyWitness.w2) ≠ dossierHolonomy sliceFalseCertaintyWitness.w2) := by
  refine ⟨fun _ _ h => h ▸ rfl, fun E => ?_⟩
  cases hE : E true
  · right
    simp [sliceFalseCertaintyWitness, curvedDossier, sliceProject, dossierHolonomy, hE]
  · left
    simp [sliceFalseCertaintyWitness, flatDossier, sliceProject, dossierHolonomy, hE]

/-- Minimal finite causal site poset on `Fin n` with strict irreflexive transitive `lt`. -/
structure CausalPoset (n : Nat) where
  lt        : Fin n → Fin n → Bool
  lt_irrefl : ∀ x : Fin n, lt x x = false
  lt_trans  : ∀ {x y z : Fin n}, lt x y = true → lt y z = true → lt x z = true

/-- Two distinct events are spacelike concurrent iff neither causally precedes the other. -/
def spacelikeConcurrent {n : Nat} (P : CausalPoset n) (a b : Fin n) : Prop :=
  a ≠ b ∧ P.lt a b = false ∧ P.lt b a = false

/-- Canonical 4-event causal diamond: `0 ≺ 1`, `0 ≺ 2`, `1 ≺ 3`, `2 ≺ 3`, `0 ≺ 3`,
    with `1` and `2` spacelike concurrent. -/
def diamondPoset : CausalPoset 4 where
  lt := fun x y =>
    (x.val == 0 && (y.val == 1 || y.val == 2 || y.val == 3)) ||
    ((x.val == 1 || x.val == 2) && y.val == 3)
  lt_irrefl := by
    intro ⟨v, hv⟩
    match v, hv with
    | 0, _ | 1, _ | 2, _ | 3, _ => rfl
  lt_trans := by
    intro ⟨vx, hx⟩ ⟨vy, hy⟩ ⟨vz, hz⟩ hxy hyz
    match vx, hx, vy, hy, vz, hz with
    | 0, _, 0, _, _, _ | 0, _, 1, _, 0, _ | 0, _, 1, _, 1, _ | 0, _, 1, _, 2, _
    | 0, _, 2, _, 0, _ | 0, _, 2, _, 1, _ | 0, _, 2, _, 2, _ | 0, _, 3, _, _, _
    | 1, _, 0, _, _, _ | 1, _, 1, _, _, _ | 1, _, 2, _, _, _ | 1, _, 3, _, _, _
    | 2, _, 0, _, _, _ | 2, _, 1, _, _, _ | 2, _, 2, _, _, _ | 2, _, 3, _, _, _
    | 3, _, _, _, _, _ => simp_all
    | 0, _, 1, _, 3, _ | 0, _, 2, _, 3, _ => rfl

/-- **Theorem 1.4 (Scalar Clock Flattening Injects Spurious Causal Order):**
    For EVERY finite causal poset containing a spacelike concurrent pair `(a, b)`, EVERY
    injective scalar timestamp function `τ : Fin n → Nat` (chronological flattening)
    strictly orders `a` and `b`, fabricating a temporal precedence absent from the causal site. -/
theorem scalar_clock_flattening_injects_spurious_order {n : Nat}
    (P : CausalPoset n) (a b : Fin n) (hconc : spacelikeConcurrent P a b)
    (tau : Fin n → Nat) (hinj : ∀ x y, tau x = tau y → x = y) :
    (tau a < tau b ∨ tau b < tau a) ∧ P.lt a b = false ∧ P.lt b a = false := by
  refine ⟨?_, hconc.2.1, hconc.2.2⟩
  have hne : tau a ≠ tau b := fun heq => hconc.1 (hinj a b heq)
  omega

/-- Concrete corollary on the 4-event diamond poset (`1 ∥ 2`). -/
theorem diamond_has_concurrent_pair :
    spacelikeConcurrent diamondPoset ⟨1, by decide⟩ ⟨2, by decide⟩ := by
  refine ⟨by decide, by decide, by decide⟩

/-- **Theorem 1.5 (Non-Abelian `S₃` Chronological-Flattening Non-Commutativity):**
    When two concurrent boundary channels carry non-Abelian `S₃` transport elements
    `g_a = r` and `g_b = s`, opposite chronological flattenings compute strictly distinct
    composites `r · s ≠ s · r`, proving that sequential flattening is foliation-dependent. -/
theorem nonabelian_S3_slice_order_noncommutativity :
    S3.mul S3.r S3.s ≠ S3.mul S3.s S3.r := by
  decide

/-- Action of `S₃` by permutation on `Fin 3` (modelling a 3-state categorical observable
    subject to cross-epoch frame/unit/norm transport). -/
def S3.act3 : S3 → Fin 3 → Fin 3
  | .e,   x => x
  | .r,   ⟨0, _⟩ => ⟨1, by decide⟩
  | .r,   ⟨1, _⟩ => ⟨2, by decide⟩
  | .r,   ⟨2, _⟩ => ⟨0, by decide⟩
  | .r2,  ⟨0, _⟩ => ⟨2, by decide⟩
  | .r2,  ⟨1, _⟩ => ⟨0, by decide⟩
  | .r2,  ⟨2, _⟩ => ⟨1, by decide⟩
  | .s,   ⟨0, _⟩ => ⟨1, by decide⟩
  | .s,   ⟨1, _⟩ => ⟨0, by decide⟩
  | .s,   ⟨2, _⟩ => ⟨2, by decide⟩
  | .sr,  ⟨0, _⟩ => ⟨0, by decide⟩
  | .sr,  ⟨1, _⟩ => ⟨2, by decide⟩
  | .sr,  ⟨2, _⟩ => ⟨1, by decide⟩
  | .sr2, ⟨0, _⟩ => ⟨2, by decide⟩
  | .sr2, ⟨1, _⟩ => ⟨1, by decide⟩
  | .sr2, ⟨2, _⟩ => ⟨0, by decide⟩

theorem S3.act3_mul (g h : S3) (x : Fin 3) :
    S3.act3 (S3.mul g h) x = S3.act3 g (S3.act3 h x) := by
  rcases x with ⟨v, hv⟩
  match v, hv with
  | 0, _ => cases g <;> cases h <;> rfl
  | 1, _ => cases g <;> cases h <;> rfl
  | 2, _ => cases g <;> cases h <;> rfl

/-- **Theorem 1.6 (Flat-Loop Path Anachronism Theorem):**
    Even when a 3-epoch transport triangle `(g01, g12, g20)` is completely FLAT
    (`g20 · g12 · g01 = e`, zero loop holonomy!), reading an epoch-0 observable directly at
    epoch-2 via the identity map (anachronistic slice flattening) strictly disagrees with
    covariant parallel transport `g12 · g01` whenever the path transport is nontrivial. -/
theorem anachronism_is_identity_substitution_on_flat_loop :
    let g01 : S3 := .r
    let g12 : S3 := .r
    let g20 : S3 := .r
    let x0  : Fin 3 := ⟨0, by decide⟩
    S3.mul g20 (S3.mul g12 g01) = .e ∧
    S3.act3 g12 (S3.act3 g01 x0) ≠ x0 := by
  decide

/-- **Theorem 1.7 (Monotone Information Loss Under Arbitrary Boundary Projections):**
    For any coarse-graining or slice projection `Π : R → S`, every `WitnessPair`
    obstruction present in the raw boundary record `rec` persists unchanged under `Π ∘ rec`,
    meaning projection can never repair bulk non-identifiability and can only worsen it. -/
def projection_preserves_witness_pair {W R S T : Type}
    {Adm : W → Prop} {rec : W → R} {q : W → T}
    (Pi : R → S) (wp : WitnessPair Adm rec q) :
    WitnessPair Adm (fun w => Pi (rec w)) q where
  w1 := wp.w1
  w2 := wp.w2
  adm1 := wp.adm1
  adm2 := wp.adm2
  sameRecord := congrArg Pi wp.sameRecord
  diffTarget := wp.diffTarget

theorem slice_collapse_monotone_information_loss {W R S T : Type}
    {Adm : W → Prop} {rec : W → R} {q : W → T} (Pi : R → S) :
    (∀ w1 w2, rec w1 = rec w2 → Pi (rec w1) = Pi (rec w2)) ∧
    (Nonempty (WitnessPair Adm rec q) → Nonempty (WitnessPair Adm (fun w => Pi (rec w)) q)) := by
  refine ⟨fun _ _ h => congrArg Pi h, ?_⟩
  rintro ⟨wp⟩
  exact ⟨projection_preserves_witness_pair Pi wp⟩

/-- 3-event causal chain `e0 ≺ e1 ≺ o` modelling heterochronic messengers received
    simultaneously at observer event `o`. -/
def chain3Poset : CausalPoset 3 where
  lt := fun x y => decide (x.val < y.val)
  lt_irrefl := by intro x; simp
  lt_trans := by
    intro x y z hxy hyz
    simp only [decide_eq_true_eq] at hxy hyz ⊢
    omega

/-- Closed past cone membership `y ∈ J⁻(o)`. -/
def inPastCone {n : Nat} (P : CausalPoset n) (o y : Fin n) : Prop :=
  y = o ∨ P.lt y o = true

/-- **Theorem 1.8 (Past-Cone Co-Presence Is Distinct From Synchronic Simultaneity):**
    In `chain3Poset`, distinct historical events `e0` and `e1` are BOTH co-present inside
    the observer's past cone `J⁻(o)` while remaining strictly causally separated (`e0 ≺ e1`),
    formally separating co-present receipt from synchronic simultaneity. -/
theorem receipt_copresence_not_simultaneity :
    let e0 : Fin 3 := ⟨0, by decide⟩
    let e1 : Fin 3 := ⟨1, by decide⟩
    let o  : Fin 3 := ⟨2, by decide⟩
    inPastCone chain3Poset o e0 ∧
    inPastCone chain3Poset o e1 ∧
    chain3Poset.lt e0 e1 = true ∧
    ¬ spacelikeConcurrent chain3Poset e0 e1 := by
  refine ⟨Or.inr rfl, Or.inr rfl, rfl, ?_⟩
  intro hconc
  unfold spacelikeConcurrent at hconc
  have hlt : chain3Poset.lt ⟨0, by decide⟩ ⟨1, by decide⟩ = true := rfl
  rw [hlt] at hconc
  exact Bool.noConfusion hconc.2.1

end SpinNetworkIllusion

/-! ## Section 2: Epistemic Covariance Principle — Gauge & Frame Invariance as Objectivity -/

section EpistemicCovariance

/-- An admissible gauge/frame symmetry system over a bulk world space `W`, boundary
    record space `R`, and target space `T`, where gauge elements `γ ∈ Γ` act invertibly
    on `W` and `R`, preserve admissibility, commute with recording, and leave target
    observables strictly invariant. -/
structure GaugeEpistemicSystem (Γ W R T : Type) where
  Adm        : W → Prop
  obsRec     : W → R
  q          : W → T
  invG       : Γ → Γ
  actW       : Γ → W → W
  actR       : Γ → R → R
  actW_inv_l : ∀ g w, actW (invG g) (actW g w) = w
  actW_inv_r : ∀ g w, actW g (actW (invG g) w) = w
  actR_inv_l : ∀ g r, actR (invG g) (actR g r) = r
  actR_inv_r : ∀ g r, actR g (actR (invG g) r) = r
  adm_inv    : ∀ g w, Adm w → Adm (actW g w)
  rec_equiv  : ∀ g w, obsRec (actW g w) = actR g (obsRec w)
  q_inv      : ∀ g w, q (actW g w) = q w

/-- Covariant fiber image: the set of target values `t : T` compatible with at least one
    admissible bulk world matching boundary record `y`. -/
def covariantFiberImage {Γ W R T : Type} (sys : GaugeEpistemicSystem Γ W R T)
    (y : R) (t : T) : Prop :=
  ∃ w : W, sys.Adm w ∧ sys.obsRec w = y ∧ sys.q w = t

/-- **Theorem 2.1 (Epistemic Covariance of Fiber Inferences):**
    For EVERY admissible gauge/frame transformation `γ ∈ Γ`, boundary record `y`, and
    candidate target value `t`, `t` belongs to the covariant fiber image of the re-gauged
    record `γ ·_R y` if and only if `t` belongs to the covariant fiber image of `y`. -/
theorem covariant_verdict_invariant_under_gauge {Γ W R T : Type}
    (sys : GaugeEpistemicSystem Γ W R T) (g : Γ) (y : R) (t : T) :
    covariantFiberImage sys (sys.actR g y) t ↔ covariantFiberImage sys y t := by
  constructor
  · rintro ⟨w, hadm, hrec, hq⟩
    refine ⟨sys.actW (sys.invG g) w, sys.adm_inv (sys.invG g) w hadm, ?_, ?_⟩
    · rw [sys.rec_equiv, hrec, sys.actR_inv_l]
    · rw [sys.q_inv, hq]
  · rintro ⟨w, hadm, hrec, hq⟩
    refine ⟨sys.actW g w, sys.adm_inv g w hadm, ?_, ?_⟩
    · rw [sys.rec_equiv, hrec]
    · rw [sys.q_inv, hq]

/-- Propositional tripartite epistemic verdict derived directly from `covariantFiberImage`. -/
def CovariantUnique {Γ W R T : Type} (sys : GaugeEpistemicSystem Γ W R T) (y : R) (t : T) : Prop :=
  covariantFiberImage sys y t ∧ ∀ t', covariantFiberImage sys y t' → t' = t

def CovariantConflict {Γ W R T : Type} (sys : GaugeEpistemicSystem Γ W R T) (y : R) : Prop :=
  ∀ t, ¬ covariantFiberImage sys y t

def CovariantRefusal {Γ W R T : Type} (sys : GaugeEpistemicSystem Γ W R T) (y : R) : Prop :=
  ∃ t1 t2, covariantFiberImage sys y t1 ∧ covariantFiberImage sys y t2 ∧ t1 ≠ t2

/-- **Theorem 2.2 (Full Tripartite Verdict Gauge Covariance):**
    All three epistemic verdict predicates (`UniqueCertified`, `LocalizedConflict`,
    `HorizonRefusal`) are strictly invariant under every admissible gauge/frame action. -/
theorem covariant_tripartite_verdict_invariant {Γ W R T : Type}
    (sys : GaugeEpistemicSystem Γ W R T) (g : Γ) (y : R) :
    (∀ t, CovariantUnique sys (sys.actR g y) t ↔ CovariantUnique sys y t) ∧
    (CovariantConflict sys (sys.actR g y) ↔ CovariantConflict sys y) ∧
    (CovariantRefusal sys (sys.actR g y) ↔ CovariantRefusal sys y) := by
  refine ⟨?_, ?_, ?_⟩
  · intro t
    unfold CovariantUnique
    constructor
    · rintro ⟨ht, hall⟩
      refine ⟨(covariant_verdict_invariant_under_gauge sys g y t).mp ht, fun t' ht' => ?_⟩
      exact hall t' ((covariant_verdict_invariant_under_gauge sys g y t').mpr ht')
    · rintro ⟨ht, hall⟩
      refine ⟨(covariant_verdict_invariant_under_gauge sys g y t).mpr ht, fun t' ht' => ?_⟩
      exact hall t' ((covariant_verdict_invariant_under_gauge sys g y t').mp ht')
  · unfold CovariantConflict
    constructor
    · intro h t ht
      exact h t ((covariant_verdict_invariant_under_gauge sys g y t).mpr ht)
    · intro h t ht
      exact h t ((covariant_verdict_invariant_under_gauge sys g y t).mp ht)
  · unfold CovariantRefusal
    constructor
    · rintro ⟨t1, t2, h1, h2, hne⟩
      exact ⟨t1, t2,
        (covariant_verdict_invariant_under_gauge sys g y t1).mp h1,
        (covariant_verdict_invariant_under_gauge sys g y t2).mp h2, hne⟩
    · rintro ⟨t1, t2, h1, h2, hne⟩
      exact ⟨t1, t2,
        (covariant_verdict_invariant_under_gauge sys g y t1).mpr h1,
        (covariant_verdict_invariant_under_gauge sys g y t2).mpr h2, hne⟩

/-- Gauge-orbit equivalence under the left action of `S₃`. -/
def S3OrbitEquiv (w1 w2 : S3) : Prop :=
  ∃ g : S3, S3.mul g w1 = w2

/-- **Theorem 2.3 (Gauge-Orbit Equivalence Relation):**
    Gauge-orbit relation `S3OrbitEquiv` is reflexive, symmetric, and transitive. -/
theorem gauge_orbit_equivalences_form_equivalence_relation :
    (∀ w, S3OrbitEquiv w w) ∧
    (∀ w1 w2, S3OrbitEquiv w1 w2 → S3OrbitEquiv w2 w1) ∧
    (∀ w1 w2 w3, S3OrbitEquiv w1 w2 → S3OrbitEquiv w2 w3 → S3OrbitEquiv w1 w3) := by
  refine ⟨fun w => ⟨.e, S3.e_mul w⟩, ?_, ?_⟩
  · rintro w1 w2 ⟨g, h⟩
    refine ⟨S3.inv g, ?_⟩
    rw [← h, ← S3.mul_assoc, S3.inv_mul_self, S3.e_mul]
  · rintro w1 w2 w3 ⟨g1, h1⟩ ⟨g2, h2⟩
    refine ⟨S3.mul g2 g1, ?_⟩
    rw [S3.mul_assoc, h1, h2]

/-- A non-Abelian `S₃` 1-connection on an oriented boundary triangle `(g01, g12, g20)`. -/
structure S3Triangle where
  g01 : S3
  g12 : S3
  g20 : S3
  deriving DecidableEq, Repr

/-- Vertex re-gauging `(v0, v1, v2) ∈ S₃³` acting on triangle edge connections:
    `g_ij' = v_i · g_ij · v_j⁻¹`. -/
def regaugeTriangle (v0 v1 v2 : S3) (tr : S3Triangle) : S3Triangle where
  g01 := S3.mul v0 (S3.mul tr.g01 (S3.inv v1))
  g12 := S3.mul v1 (S3.mul tr.g12 (S3.inv v2))
  g20 := S3.mul v2 (S3.mul tr.g20 (S3.inv v0))

/-- Closed loop holonomy around the triangle starting at vertex `0`: `g01 · g12 · g20`. -/
def triangleHolonomy (tr : S3Triangle) : S3 :=
  S3.mul tr.g01 (S3.mul tr.g12 tr.g20)

/-- **Theorem 2.4 (Non-Abelian Vertex Re-Gauging Preserves Holonomy Conjugacy and Flatness):**
    Under every vertex re-gauging `(v0, v1, v2) ∈ S₃³`, the triangle loop holonomy
    transforms strictly by conjugation `v0 · hol · v0⁻¹`, so flatness (`hol = e`) is
    an exact non-Abelian gauge invariant. -/
theorem vertex_gauge_preserves_holonomy_conjugacy_S3 (v0 v1 v2 : S3) (tr : S3Triangle) :
    triangleHolonomy (regaugeTriangle v0 v1 v2 tr) =
      S3.mul v0 (S3.mul (triangleHolonomy tr) (S3.inv v0)) ∧
    (triangleHolonomy (regaugeTriangle v0 v1 v2 tr) = .e ↔ triangleHolonomy tr = .e) := by
  have hconj :
      triangleHolonomy (regaugeTriangle v0 v1 v2 tr) =
        S3.mul v0 (S3.mul (triangleHolonomy tr) (S3.inv v0)) := by
    unfold triangleHolonomy regaugeTriangle
    dsimp only
    calc
      S3.mul (S3.mul v0 (S3.mul tr.g01 (S3.inv v1)))
             (S3.mul (S3.mul v1 (S3.mul tr.g12 (S3.inv v2)))
                     (S3.mul v2 (S3.mul tr.g20 (S3.inv v0))))
        = S3.mul v0 (S3.mul tr.g01 (S3.mul (S3.inv v1)
            (S3.mul v1 (S3.mul tr.g12 (S3.mul (S3.inv v2)
              (S3.mul v2 (S3.mul tr.g20 (S3.inv v0)))))))) := by
          simp only [S3.mul_assoc]
      _ = S3.mul v0 (S3.mul tr.g01 (S3.mul (S3.mul (S3.inv v1) v1)
            (S3.mul tr.g12 (S3.mul (S3.mul (S3.inv v2) v2)
              (S3.mul tr.g20 (S3.inv v0)))))) := by
          simp only [S3.mul_assoc]
      _ = S3.mul v0 (S3.mul tr.g01 (S3.mul tr.g12 (S3.mul tr.g20 (S3.inv v0)))) := by
          rw [S3.inv_mul_self, S3.e_mul, S3.inv_mul_self, S3.e_mul]
      _ = S3.mul v0 (S3.mul (S3.mul tr.g01 (S3.mul tr.g12 tr.g20)) (S3.inv v0)) := by
          simp only [S3.mul_assoc]
  refine ⟨hconj, ?_⟩
  rw [hconj]
  constructor
  · intro h
    have h1 := congrArg (fun x => S3.mul (S3.inv v0) (S3.mul x v0)) h
    rw [S3.mul_assoc, ← S3.mul_assoc (S3.inv v0) v0, S3.inv_mul_self, S3.e_mul] at h1
    rw [S3.mul_assoc, S3.inv_mul_self, S3.mul_e] at h1
    rw [S3.e_mul, S3.inv_mul_self] at h1
    exact h1
  · intro h
    rw [h, S3.e_mul, S3.mul_inv_self]

/-- Naive non-covariant coordinate estimator inspecting only raw edge `g01 == e`. -/
def nonCovariantEdgeEstimator (tr : S3Triangle) : Bool :=
  tr.g01 == S3.e

/-- Covariant flatness verdict inspecting the gauge-invariant loop holonomy `hol == e`. -/
def covariantFlatnessVerdict (tr : S3Triangle) : Bool :=
  triangleHolonomy tr == S3.e

/-- **Theorem 2.5 (Non-Covariant Estimator Frame-Bias Witness):**
    Under the pure vertex convention re-gauging `(r, e, e)` applied to the trivial flat
    triangle `(e, e, e)`, the naive coordinate estimator flips its scientific/policy verdict
    (`true ≠ false`), while the covariant holonomy verdict remains strictly invariant (`true = true`). -/
theorem noncovariant_estimator_frame_bias_witness :
    let tr0 : S3Triangle := ⟨.e, .e, .e⟩
    let tr1 : S3Triangle := regaugeTriangle .r .e .e tr0
    nonCovariantEdgeEstimator tr0 = true ∧
    nonCovariantEdgeEstimator tr1 = false ∧
    covariantFlatnessVerdict tr0 = covariantFlatnessVerdict tr1 := by
  decide

/-- **Theorem 2.6 (Boundary Relabeling Covariance vs. Streaming Order Sensitivity):**
    A symmetric parity summary over a binary boundary triple is strictly invariant under
    swapping boundary labels `(0 ↔ 1)`, whereas a sequential non-Abelian `S₃` arrival-order
    fold changes its output under the exact same label transposition. -/
def symmetricXor3 (a b c : Bool) : Bool := xor (xor a b) c

def arrivalFoldS3 (a b c : S3) : S3 := S3.mul (S3.mul a b) c

theorem relabeling_covariance_closure :
    (∀ a b c : Bool, symmetricXor3 b a c = symmetricXor3 a b c) ∧
    arrivalFoldS3 .r .s .e ≠ arrivalFoldS3 .s .r .e := by
  refine ⟨?_, by decide⟩
  intro a b c
  cases a <;> cases b <;> cases c <;> rfl

/-- **Theorem 2.7 (Shared-Convention Quotient Identifiability):**
    When two measurements `(x1, x2) ∈ S₃ × S₃` are subject to an unknown global left
    reference-frame offset `γ ∈ S₃` (`rec_frame(γ, x1, x2) = (γ·x1, γ·x2)`), the raw
    first coordinate `x1` is non-identifiable (witness pair), whereas the relative
    convention-invariant ratio `x1⁻¹ · x2` is uniquely recovered from the record! -/
theorem shared_convention_quotient_identifiability :
    (∀ g x1 x2 : S3,
      S3.mul (S3.inv (S3.mul g x1)) (S3.mul g x2) = S3.mul (S3.inv x1) x2) ∧
    Nonempty (WitnessPair
      (fun _ : S3 × S3 × S3 => True)
      (fun w : S3 × S3 × S3 => (S3.mul w.1 w.2.1, S3.mul w.1 w.2.2))
      (fun w : S3 × S3 × S3 => w.2.1)) := by
  constructor
  · intro g x1 x2
    rw [S3.inv_mul, S3.mul_assoc, ← S3.mul_assoc (S3.inv g) g, S3.inv_mul_self, S3.e_mul]
  · refine ⟨{
      w1 := (.e, .e, .r)
      w2 := (.r2, .r, .r2)
      adm1 := trivial
      adm2 := trivial
      sameRecord := by decide
      diffTarget := by decide
    }⟩

end EpistemicCovariance

/-! ## Section 3: Horizon-Modesty & Tripartite Epistemic Verdict Soundness -/

section HorizonModesty

/-- Tripartite epistemic verdict emitted by a horizon-modest covariant inference protocol. -/
inductive EpistemicVerdict (T : Type) where
  | uniqueCertified (val : T)
  | localizedConflict
  | horizonRefusal
  deriving DecidableEq, Repr

/-- **Theorem 3.1 (Forced-Choice Point Estimator Soundness Impossibility):**
    Whenever an admissible model class admits a `WitnessPair` `(w1, w2)` sharing boundary
    record `y` with opposing target values `q(w1) ≠ q(w2)`, EVERY deterministic point
    estimator `f : R → T` commits false certainty on at least one admissible world. -/
theorem forced_point_estimator_violates_soundness {W R T : Type}
    {Adm : W → Prop} {rec : W → R} {q : W → T}
    (wp : WitnessPair Adm rec q) (f : R → T) :
    ¬ (∀ w, Adm w → f (rec w) = q w) := by
  intro hall
  have h1 := hall wp.w1 wp.adm1
  have h2 := hall wp.w2 wp.adm2
  rw [wp.sameRecord] at h1
  exact wp.diffTarget (h1.symm.trans h2)

/-- Computable helper checking whether all worlds in a filtered list agree on target `t0`. -/
def allAgreeOn {W T : Type} [DecidableEq T] (q : W → T) (t0 : T) : List W → Bool
  | [] => true
  | w :: ws => decide (q w = t0) && allAgreeOn q t0 ws

theorem allAgreeOn_eq_true_iff {W T : Type} [DecidableEq T] (q : W → T) (t0 : T) :
    ∀ L : List W, allAgreeOn q t0 L = true ↔ ∀ w, w ∈ L → q w = t0 := by
  intro L
  induction L with
  | nil =>
      simp [allAgreeOn]
  | cons a rest ih =>
      simp only [allAgreeOn, Bool.and_eq_true, decide_eq_true_eq, ih]
      constructor
      · rintro ⟨ha, hrest⟩ w hw
        cases hw with
        | head => exact ha
        | tail _ hmem => exact hrest w hmem
      · intro hall
        exact ⟨hall a (List.Mem.head _), fun w hw => hall w (List.Mem.tail _ hw)⟩

theorem exists_disagree_of_allAgreeOn_false {W T : Type} [DecidableEq T] (q : W → T) (t0 : T) :
    ∀ L : List W, allAgreeOn q t0 L = false → ∃ w, w ∈ L ∧ q w ≠ t0 := by
  intro L
  induction L with
  | nil =>
      intro h; simp [allAgreeOn] at h
  | cons a rest ih =>
      intro h
      unfold allAgreeOn at h
      cases hdec : decide (q a = t0)
      · refine ⟨a, List.Mem.head _, ?_⟩
        intro heq
        rw [heq] at hdec
        simp at hdec
      · rw [hdec, Bool.true_and] at h
        obtain ⟨w, hw, hne⟩ := ih h
        exact ⟨w, List.Mem.tail _ hw, hne⟩

/-- Computable Tripartite Covariant Inference Evaluator over any finite list of admissible
    worlds `admWorlds : List W`. -/
def evalTripartite {W R T : Type} [DecidableEq R] [DecidableEq T]
    (admWorlds : List W) (rec : W → R) (q : W → T) (y : R) : EpistemicVerdict T :=
  match admWorlds.filter (fun w => decide (rec w = y)) with
  | [] => .localizedConflict
  | w0 :: rest =>
      if allAgreeOn q (q w0) rest then
        .uniqueCertified (q w0)
      else
        .horizonRefusal

/-- **Theorem 3.2 (Universal Soundness of the Tripartite Epistemic Protocol — Zero False Certainty):**
    For EVERY finite admissible world class `admWorlds`, boundary observation map `rec`,
    target query `q`, and received record `y`:
    1. If `evalTripartite = uniqueCertified t`, then there exists `w ∈ admWorlds` matching `y`,
       AND every `w ∈ admWorlds` matching `y` satisfies `q(w) = t` (ZERO false certainty!);
    2. If `evalTripartite = localizedConflict`, then NO `w ∈ admWorlds` matches `y`;
    3. If `evalTripartite = horizonRefusal`, then there exists an explicit `WitnessPair`
       `(w1, w2)` in `admWorlds` matching `y` with `q(w1) ≠ q(w2)`. -/
theorem tripartite_protocol_universal_soundness {W R T : Type} [DecidableEq R] [DecidableEq T]
    (admWorlds : List W) (rec : W → R) (q : W → T) (y : R) :
    (∀ t, evalTripartite admWorlds rec q y = .uniqueCertified t →
      (∃ w, w ∈ admWorlds ∧ rec w = y) ∧ (∀ w, w ∈ admWorlds → rec w = y → q w = t)) ∧
    (evalTripartite admWorlds rec q y = .localizedConflict →
      ∀ w, w ∈ admWorlds → rec w ≠ y) ∧
    (evalTripartite admWorlds rec q y = .horizonRefusal →
      Nonempty (WitnessPair (fun w => w ∈ admWorlds) rec q)) := by
  unfold evalTripartite
  generalize hF : admWorlds.filter (fun w => decide (rec w = y)) = F
  have hmem : ∀ w, w ∈ F ↔ w ∈ admWorlds ∧ rec w = y := by
    intro w
    rw [← hF, List.mem_filter, decide_eq_true_eq]
  cases F with
  | nil =>
      refine ⟨fun t h => (by cases h), ?_, fun h => (by cases h)⟩
      intro _ w hw hrec
      have hnil : w ∈ ([] : List W) := (hmem w).mpr ⟨hw, hrec⟩
      cases hnil
  | cons w0 rest =>
      dsimp only
      cases hag : allAgreeOn q (q w0) rest
      · simp only [Bool.false_eq_true, ↓reduceIte]
        refine ⟨fun t h => (by cases h), fun h => (by cases h), ?_⟩
        intro _
        obtain ⟨w2, hw2_rest, hne⟩ := exists_disagree_of_allAgreeOn_false q (q w0) rest hag
        have hw0_in := (hmem w0).mp (List.Mem.head _)
        have hw2_in := (hmem w2).mp (List.Mem.tail _ hw2_rest)
        exact ⟨{
          w1 := w0
          w2 := w2
          adm1 := hw0_in.1
          adm2 := hw2_in.1
          sameRecord := hw0_in.2.trans hw2_in.2.symm
          diffTarget := Ne.symm hne
        }⟩
      · simp only [↓reduceIte]
        refine ⟨?_, fun h => (by cases h), fun h => (by cases h)⟩
        intro t ht
        injection ht with hteq
        subst hteq
        have hw0_in := (hmem w0).mp (List.Mem.head _)
        have hall_rest := (allAgreeOn_eq_true_iff q (q w0) rest).mp hag
        refine ⟨⟨w0, hw0_in⟩, fun w hw hrec => ?_⟩
        have hwF : w ∈ (w0 :: rest) := (hmem w).mpr ⟨hw, hrec⟩
        cases hwF with
        | head => rfl
        | tail _ hrest => exact hall_rest w hrest

/-- **Theorem 3.3 (Completeness on Identifiable Fibers — Zero Unnecessary Refusal):**
    Whenever a boundary record `y` admits at least one admissible world and every admissible
    world matching `y` agrees on target value `t`, `evalTripartite` is guaranteed to return
    `uniqueCertified t`. -/
theorem tripartite_protocol_completeness_on_unique_fibers {W R T : Type}
    [DecidableEq R] [DecidableEq T]
    (admWorlds : List W) (rec : W → R) (q : W → T) (y : R) (t : T)
    (hex : ∃ w, w ∈ admWorlds ∧ rec w = y)
    (huniq : ∀ w, w ∈ admWorlds → rec w = y → q w = t) :
    evalTripartite admWorlds rec q y = .uniqueCertified t := by
  unfold evalTripartite
  generalize hF : admWorlds.filter (fun w => decide (rec w = y)) = F
  have hmem : ∀ w, w ∈ F ↔ w ∈ admWorlds ∧ rec w = y := by
    intro w
    rw [← hF, List.mem_filter, decide_eq_true_eq]
  cases F with
  | nil =>
      obtain ⟨w, hw, hrec⟩ := hex
      have hnil : w ∈ ([] : List W) := (hmem w).mpr ⟨hw, hrec⟩
      cases hnil
  | cons w0 rest =>
      dsimp only
      have hw0_in := (hmem w0).mp (List.Mem.head _)
      have hqw0 : q w0 = t := huniq w0 hw0_in.1 hw0_in.2
      have hag : allAgreeOn q (q w0) rest = true := by
        rw [allAgreeOn_eq_true_iff]
        intro w hw
        have hwin := (hmem w).mp (List.Mem.tail _ hw)
        rw [huniq w hwin.1 hwin.2, hqw0]
      rw [hag, hqw0]
      rfl

/-- **Theorem 3.4 (Simultaneous Soundness and Gauge Covariance of `evalTripartite`):**
    If a finite admissible world list `admWorlds` is closed under a gauge action `sys`,
    then `evalTripartite` produces the exact same verdict on `γ ·_R y` and `y` for every
    gauge element `γ ∈ Γ`. -/
theorem tripartite_protocol_covariant_soundness {Γ W R T : Type}
    [DecidableEq R] [DecidableEq T]
    (sys : GaugeEpistemicSystem Γ W R T) (admWorlds : List W)
    (hlist_iff : ∀ w, w ∈ admWorlds ↔ sys.Adm w) (g : Γ) (y : R) :
    evalTripartite admWorlds sys.obsRec sys.q (sys.actR g y) =
      evalTripartite admWorlds sys.obsRec sys.q y := by
  have hsnd_gy := tripartite_protocol_universal_soundness admWorlds sys.obsRec sys.q (sys.actR g y)
  have hsnd_y  := tripartite_protocol_universal_soundness admWorlds sys.obsRec sys.q y
  have hfib : ∀ t, covariantFiberImage sys (sys.actR g y) t ↔ covariantFiberImage sys y t :=
    covariant_verdict_invariant_under_gauge sys g y
  cases hv : evalTripartite admWorlds sys.obsRec sys.q y with
  | localizedConflict =>
      have hno_y := hsnd_y.2.1 hv
      cases hv2 : evalTripartite admWorlds sys.obsRec sys.q (sys.actR g y) with
      | localizedConflict => rfl
      | uniqueCertified t =>
          obtain ⟨⟨w, hwm, hrec⟩, _⟩ := hsnd_gy.1 t hv2
          have hcf : covariantFiberImage sys (sys.actR g y) (sys.q w) :=
            ⟨w, (hlist_iff w).mp hwm, hrec, rfl⟩
          obtain ⟨w', hw'a, hw'r, _⟩ := (hfib (sys.q w)).mp hcf
          exact absurd hw'r (hno_y w' ((hlist_iff w').mpr hw'a))
      | horizonRefusal =>
          unfold evalTripartite at hv2
          generalize hF2 : admWorlds.filter (fun w => decide (sys.obsRec w = sys.actR g y)) = F2 at hv2
          cases F2 with
          | nil => cases hv2
          | cons w0 _ =>
              have hw0 : w0 ∈ admWorlds ∧ sys.obsRec w0 = sys.actR g y := by
                have := (List.mem_filter.mp (hF2 ▸ List.Mem.head _))
                exact ⟨this.1, decide_eq_true_eq.mp this.2⟩
              have hcf : covariantFiberImage sys (sys.actR g y) (sys.q w0) :=
                ⟨w0, (hlist_iff w0).mp hw0.1, hw0.2, rfl⟩
              obtain ⟨w', hw'a, hw'r, _⟩ := (hfib (sys.q w0)).mp hcf
              exact absurd hw'r (hno_y w' ((hlist_iff w').mpr hw'a))
  | uniqueCertified t =>
      obtain ⟨⟨w0, hw0m, hw0r⟩, hall_y⟩ := hsnd_y.1 t hv
      have hex_gy : ∃ w, w ∈ admWorlds ∧ sys.obsRec w = sys.actR g y := by
        refine ⟨sys.actW g w0, (hlist_iff _).mpr (sys.adm_inv g w0 ((hlist_iff w0).mp hw0m)), ?_⟩
        rw [sys.rec_equiv, hw0r]
      have huniq_gy : ∀ w, w ∈ admWorlds → sys.obsRec w = sys.actR g y → sys.q w = t := by
        intro w hwm hrec
        have hcf : covariantFiberImage sys (sys.actR g y) (sys.q w) :=
          ⟨w, (hlist_iff w).mp hwm, hrec, rfl⟩
        obtain ⟨w', hw'a, hw'r, hw'q⟩ := (hfib (sys.q w)).mp hcf
        rw [← hw'q]
        exact hall_y w' ((hlist_iff w').mpr hw'a) hw'r
      exact tripartite_protocol_completeness_on_unique_fibers admWorlds sys.obsRec sys.q (sys.actR g y) t hex_gy huniq_gy
  | horizonRefusal =>
      unfold evalTripartite at hv
      generalize hF : admWorlds.filter (fun w => decide (sys.obsRec w = y)) = F at hv
      cases F with
      | nil => cases hv
      | cons w0 rest =>
          dsimp only at hv
          cases hag : allAgreeOn sys.q (sys.q w0) rest
          · obtain ⟨w2, hw2_rest, hne⟩ := exists_disagree_of_allAgreeOn_false sys.q (sys.q w0) rest hag
            have hw0_in : w0 ∈ admWorlds ∧ sys.obsRec w0 = y := by
              have h := List.mem_filter.mp (hF ▸ List.Mem.head _)
              exact ⟨h.1, decide_eq_true_eq.mp h.2⟩
            have hw2_in : w2 ∈ admWorlds ∧ sys.obsRec w2 = y := by
              have h := List.mem_filter.mp (hF ▸ List.Mem.tail _ hw2_rest)
              exact ⟨h.1, decide_eq_true_eq.mp h.2⟩
            have hw0g_m : sys.actW g w0 ∈ admWorlds :=
              (hlist_iff _).mpr (sys.adm_inv g w0 ((hlist_iff w0).mp hw0_in.1))
            have hw2g_m : sys.actW g w2 ∈ admWorlds :=
              (hlist_iff _).mpr (sys.adm_inv g w2 ((hlist_iff w2).mp hw2_in.1))
            have hw0g_r : sys.obsRec (sys.actW g w0) = sys.actR g y := by
              rw [sys.rec_equiv, hw0_in.2]
            have hw2g_r : sys.obsRec (sys.actW g w2) = sys.actR g y := by
              rw [sys.rec_equiv, hw2_in.2]
            cases hv2 : evalTripartite admWorlds sys.obsRec sys.q (sys.actR g y) with
            | horizonRefusal => rfl
            | localizedConflict =>
                exact absurd hw0g_r (hsnd_gy.2.1 hv2 (sys.actW g w0) hw0g_m)
            | uniqueCertified t =>
                have hall2 := (hsnd_gy.1 t hv2).2
                have hq0 := hall2 (sys.actW g w0) hw0g_m hw0g_r
                have hq2 := hall2 (sys.actW g w2) hw2g_m hw2g_r
                rw [sys.q_inv] at hq0 hq2
                exact absurd (hq2.trans hq0.symm) hne
          · rw [hag] at hv; cases hv

/-- **Theorem 3.5 (Algebraic Duhem--Quine Underdetermination Witness Pair):**
    For a coupled hypothesis-and-auxiliary pair `(T, A) ∈ Bool × Bool` predicting
    observable `O(T, A) = xor T A`, EVERY observable record `y : Bool` triggers
    `evalTripartite = horizonRefusal` and produces an explicit witness pair differing on `T`. -/
def duhemWorlds : List (Bool × Bool) :=
  [(false, false), (false, true), (true, false), (true, true)]

theorem duhem_quine_algebraic_witness_pair (y : Bool) :
    evalTripartite duhemWorlds (fun p => xor p.1 p.2) (fun p => p.1) y = .horizonRefusal := by
  cases y <;> decide

/-- **Theorem 3.6 (Silent Flat-Face Open-Cylinder `β₂ = 0` Horizon Refusal):**
    On the 3-rung open cylinder (`β₂ = 0`), restricting exclusively to worlds satisfying
    every local plaquette flatness equation `(x0 = x1 ∧ x1 = x2 ∧ x2 = x0)` still yields
    `evalTripartite = horizonRefusal` for target `q(x) = x0`, proving local face flatness
    never guarantees global bulk identifiability. -/
def flatCylinderWorlds : List (Bool × Bool × Bool) :=
  [(false, false, false), (true, true, true)]

theorem beta2_zero_relative_torsor_horizon_refusal :
    evalTripartite flatCylinderWorlds (fun _ => ()) (fun x => x.1) () = .horizonRefusal := by
  decide

/-- **Theorem 3.7 (Monotone Observation Refinement Reduces Horizon Refusal):**
    Augmenting a boundary record `rec1` with an additional channel `obs2` never breaks a
    certified unique verdict, AND adding an auxiliary calibration channel to the Duhem--Quine
    system strictly resolves `horizonRefusal` into `uniqueCertified`. -/
theorem monotone_observation_refinement_reduces_refusal {W R1 R2 T : Type}
    [DecidableEq R1] [DecidableEq R2] [DecidableEq T]
    (admWorlds : List W) (rec1 : W → R1) (obs2 : W → R2) (q : W → T) (w0 : W) (t : T)
    (hw0 : w0 ∈ admWorlds)
    (hcert : evalTripartite admWorlds rec1 q (rec1 w0) = .uniqueCertified t) :
    evalTripartite admWorlds (fun w => (rec1 w, obs2 w)) q (rec1 w0, obs2 w0) = .uniqueCertified t := by
  have hsnd := (tripartite_protocol_universal_soundness admWorlds rec1 q (rec1 w0)).1 t hcert
  apply tripartite_protocol_completeness_on_unique_fibers
  · exact ⟨w0, hw0, rfl⟩
  · intro w hw hpair
    have hr1 : rec1 w = rec1 w0 := congrArg Prod.fst hpair
    exact hsnd.2 w hw hr1

theorem duhem_quine_resolved_by_auxiliary_calibration (y a : Bool) :
    evalTripartite duhemWorlds (fun p => (xor p.1 p.2, p.2)) (fun p => p.1) (y, a) =
      .uniqueCertified (xor y a) := by
  cases y <;> cases a <;> decide

end HorizonModesty

/-! ## Section 4: Three-Register (`O`/`R`/`M`) Non-Delegation & Epistemic Boundary Theorem -/

section ThreeRegisterNonDelegation

/-- A finite scientific-institutional model audited simultaneously across Register `R`
    (formal-relational consistency), Register `M` (empirical boundary fit), and held-out
    bulk intervention accuracy (`externalTruth`). -/
structure RMModel where
  formalConsistent : Bool   -- Register R
  boundaryFit      : Bool   -- Register M (observed boundary)
  bulkIntervention : Bool   -- Held-out external target
  deriving DecidableEq, Repr

/-- **Theorem 4.1 (Register `R` Consistency Does Not Entail Register `M` Empirical Truth):**
    Constructive separation witness of a formally consistent theory (`R = true`) that
    fails empirical fit (`M = false`), refuting any universal `R → M` implication. -/
theorem regR_consistency_does_not_entail_regM_truth :
    ¬ (∀ m : RMModel, m.formalConsistent = true → m.boundaryFit = true) := by
  intro hall
  have h := hall ⟨true, false, false⟩ rfl
  exact Bool.noConfusion h

/-- **Theorem 4.2 (Register `M` Empirical Fit Does Not Entail Register `R` Identifiability):**
    Two formally consistent models can both achieve exact empirical boundary fit
    (`M = true`) while predicting opposite held-out bulk interventions (`true ≠ false`). -/
theorem regM_empirical_fit_does_not_entail_regR_identifiability :
    ∃ m1 m2 : RMModel,
      m1.formalConsistent = true ∧ m2.formalConsistent = true ∧
      m1.boundaryFit = true ∧ m2.boundaryFit = true ∧
      m1.bulkIntervention ≠ m2.bulkIntervention := by
  exact ⟨⟨true, true, true⟩, ⟨true, true, false⟩, rfl, rfl, rfl, rfl, by decide⟩

/-- A bi-criteria Pareto outcome profile `(u1, u2) ∈ Nat × Nat` representing two
    incommensurable public/scientific criteria (e.g., resilience vs. transition cost). -/
structure BiCriteriaProfile where
  u1 : Nat
  u2 : Nat
  deriving DecidableEq, Repr

/-- Strict Pareto incomparability: `a` strictly exceeds `b` on criterion 1 while `b`
    strictly exceeds `a` on criterion 2. -/
def paretoIncomparable (a b : BiCriteriaProfile) : Prop :=
  b.u1 < a.u1 ∧ a.u2 < b.u2

/-- Strictly positive linear scalarization `w1 · u1 + w2 · u2` (`w1, w2 ≥ 1`) modelling
    an explicit Register-`O` normative value weighting. -/
def scalarScore (w1 w2 : Nat) (p : BiCriteriaProfile) : Nat :=
  w1 * p.u1 + w2 * p.u2

/-- **Theorem 4.3 (Joint `R × M` Closure Does Not Authorize Register-`O` Automation):**
    On an identical, completely verified `R × M` outcome pair `pA = (9, 3)` and
    `pB = (4, 8)`, two strictly positive human normative weightings in Register `O`
    select strictly opposite optimal policies, proving `R × M` closure leaves normative
    choice open to human Register-`O` stewardship. -/
theorem regRM_closure_does_not_authorize_regO_delegation :
    let pA : BiCriteriaProfile := ⟨9, 3⟩
    let pB : BiCriteriaProfile := ⟨4, 8⟩
    paretoIncomparable pA pB ∧
    scalarScore 2 1 pB < scalarScore 2 1 pA ∧
    scalarScore 1 2 pA < scalarScore 1 2 pB := by
  refine ⟨⟨by decide, by decide⟩, by decide, by decide⟩

/-- **Theorem 4.4 (Universal Pareto Non-Dominance Neutrality Theorem):**
    For EVERY pair of Pareto-incomparable profiles `a, b : BiCriteriaProfile`, there exist
    strictly positive linear scalarizations `(w1, w2)` and `(v1, v2)` (`≥ 1`) that strictly
    reverse the scalar ranking of `a` and `b`. Consequently, NO scalar ranking over
    Pareto-incomparable units can be value-neutral! -/
theorem pareto_nondominance_forbids_neutral_scalar_collapse (a b : BiCriteriaProfile)
    (hinc : paretoIncomparable a b) :
    (∃ w1 w2 : Nat, w1 ≥ 1 ∧ w2 ≥ 1 ∧ scalarScore w1 w2 b < scalarScore w1 w2 a) ∧
    (∃ v1 v2 : Nat, v1 ≥ 1 ∧ v2 ≥ 1 ∧ scalarScore v1 v2 a < scalarScore v1 v2 b) := by
  obtain ⟨h1, h2⟩ := hinc
  constructor
  · refine ⟨b.u2 + 1, 1, by omega, by omega, ?_⟩
    unfold scalarScore
    -- (b.u2 + 1) * b.u1 + 1 * b.u2 < (b.u2 + 1) * a.u1 + 1 * a.u2
    -- Since a.u1 ≥ b.u1 + 1, (b.u2 + 1) * a.u1 ≥ (b.u2 + 1) * b.u1 + b.u2 + 1 > (b.u2 + 1) * b.u1 + b.u2
    have hstep : (b.u2 + 1) * (b.u1 + 1) ≤ (b.u2 + 1) * a.u1 :=
      Nat.mul_le_mul_left (b.u2 + 1) h1
    rw [Nat.mul_add, Nat.mul_one] at hstep
    omega
  · refine ⟨1, a.u1 + 1, by omega, by omega, ?_⟩
    unfold scalarScore
    have hstep : (a.u1 + 1) * (a.u2 + 1) ≤ (a.u1 + 1) * b.u2 :=
      Nat.mul_le_mul_left (a.u1 + 1) h2
    rw [Nat.mul_add, Nat.mul_one] at hstep
    omega

/-- Output of a Register-`O`-preserving advisory system versus an automated closure mandate. -/
inductive AdvisoryOutput (T : Type) where
  | certifiedFact (val : T)
  | deferToHumanRegisterO (reason : String)
  deriving DecidableEq, Repr

/-- Register-`O` Non-Delegation Guard: permits a single factual certification ONLY when
    the covariant tripartite verdict is `uniqueCertified` AND there is no Pareto-incomparable
    normative tradeoff; otherwise explicitly defers closure to human Register-`O` judgment. -/
def registerOGuard {T : Type} (v : EpistemicVerdict T) (hasParetoConflict : Bool) :
    AdvisoryOutput T :=
  match v, hasParetoConflict with
  | .uniqueCertified t, false => .certifiedFact t
  | .uniqueCertified _, true  => .deferToHumanRegisterO "Pareto-incomparable normative tradeoff"
  | .localizedConflict, _     => .deferToHumanRegisterO "Localized dossier conflict"
  | .horizonRefusal, _        => .deferToHumanRegisterO "Boundary-to-bulk horizon refusal"

/-- **Theorem 4.5 (Register-`O` Non-Delegation Soundness Theorem):**
    Under `registerOGuard`, whenever an epistemic verdict is `horizonRefusal` OR a
    Pareto-incomparable normative conflict is present, the system NEVER emits an automated
    single-value closure (`certifiedFact`). -/
theorem register_O_nondelegation_audit_theorem {T : Type}
    (v : EpistemicVerdict T) (hasPareto : Bool) :
    (v = .horizonRefusal → ∀ t, registerOGuard v hasPareto ≠ .certifiedFact t) ∧
    (hasPareto = true → ∀ t, registerOGuard v hasPareto ≠ .certifiedFact t) := by
  constructor
  · intro hv t
    rw [hv]
    cases hasPareto <;> simp [registerOGuard]
  · intro hp t
    rw [hp]
    cases v <;> simp [registerOGuard]

/-- **Theorem 4.6 (Epistemic Modesty Preserves Standing to Contest):**
    Whenever a human stakeholder exhibits an admissible world `w_alt ∈ admWorlds` matching
    the official dossier record `rec w_alt = y` with an alternative target `q w_alt ≠ t`,
    any premature claim `evalTripartite = uniqueCertified t` is formally refuted. -/
theorem epistemic_modesty_preserves_contestability {W R T : Type}
    [DecidableEq R] [DecidableEq T]
    (admWorlds : List W) (rec : W → R) (q : W → T) (y : R) (t : T)
    (w_alt : W) (hadm : w_alt ∈ admWorlds) (hrec : rec w_alt = y) (hne : q w_alt ≠ t) :
    evalTripartite admWorlds rec q y ≠ .uniqueCertified t := by
  intro hcert
  have hall := ((tripartite_protocol_universal_soundness admWorlds rec q y).1 t hcert).2
  exact hne (hall w_alt hadm hrec)

end ThreeRegisterNonDelegation

/-! ## Section 5: Cross-Domain Structural Equivalence of Boundary-to-Bulk Obstructions -/

section CrossDomainEquivalence

/-- Abstract structure-preserving embedding (epistemic simulation morphism) between two
    boundary-to-bulk inference domains preserving admissibility, record equality, and
    target distinctness. -/
structure EpistemicDomainMorphism
    {W1 R1 T1 W2 R2 T2 : Type}
    (Adm1 : W1 → Prop) (rec1 : W1 → R1) (q1 : W1 → T1)
    (Adm2 : W2 → Prop) (rec2 : W2 → R2) (q2 : W2 → T2) where
  mapW      : W1 → W2
  presAdm   : ∀ w, Adm1 w → Adm2 (mapW w)
  presRecEq : ∀ w1 w2, rec1 w1 = rec1 w2 → rec2 (mapW w1) = rec2 (mapW w2)
  presQNeq  : ∀ w1 w2, q1 w1 ≠ q1 w2 → q2 (mapW w1) ≠ q2 (mapW w2)

/-- **Theorem 5.4 (Functorial Pullback/Pushforward of Boundary-to-Bulk Obstructions):**
    Every epistemic domain morphism transports a `WitnessPair` obstruction certificate
    from Domain 1 directly into Domain 2 without loss of validity. -/
def transportWitnessPair
    {W1 R1 T1 W2 R2 T2 : Type}
    {Adm1 : W1 → Prop} {rec1 : W1 → R1} {q1 : W1 → T1}
    {Adm2 : W2 → Prop} {rec2 : W2 → R2} {q2 : W2 → T2}
    (phi : EpistemicDomainMorphism Adm1 rec1 q1 Adm2 rec2 q2)
    (wp : WitnessPair Adm1 rec1 q1) :
    WitnessPair Adm2 rec2 q2 where
  w1 := phi.mapW wp.w1
  w2 := phi.mapW wp.w2
  adm1 := phi.presAdm wp.w1 wp.adm1
  adm2 := phi.presAdm wp.w2 wp.adm2
  sameRecord := phi.presRecEq wp.w1 wp.w2 wp.sameRecord
  diffTarget := phi.presQNeq wp.w1 wp.w2 wp.diffTarget

theorem cross_domain_obstruction_transport_equivalence
    {W1 R1 T1 W2 R2 T2 : Type}
    {Adm1 : W1 → Prop} {rec1 : W1 → R1} {q1 : W1 → T1}
    {Adm2 : W2 → Prop} {rec2 : W2 → R2} {q2 : W2 → T2}
    (phi : EpistemicDomainMorphism Adm1 rec1 q1 Adm2 rec2 q2)
    (wp : WitnessPair Adm1 rec1 q1) (f2 : R2 → T2) :
    ¬ (∀ w, Adm2 w → f2 (rec2 w) = q2 w) :=
  forced_point_estimator_violates_soundness (transportWitnessPair phi wp) f2

/-! ### Domain 1: Cosmological Past-Light-Cone Horizon (Finite Malament--Manchak Analog) -/

/-- A cosmological bulk spacetime state split into past-light-cone observables `pastConeObs`
    and an unobservable super-horizon global spatial topology bit `globalTopology`. -/
structure CosmoBulkState where
  pastConeObs    : Bool
  globalTopology : Bool
  deriving DecidableEq, Repr

def cosmoRec (c : CosmoBulkState) : Bool := c.pastConeObs
def cosmoTarget (c : CosmoBulkState) : Bool := c.globalTopology
def cosmoWorlds : List CosmoBulkState :=
  [⟨false, false⟩, ⟨false, true⟩, ⟨true, false⟩, ⟨true, true⟩]

/-- **Theorem 5.1 (Cosmological Past-Light-Cone Horizon Obstruction):**
    Two globally distinct cosmological spacetimes sharing identical past-light-cone
    observables `J⁻(o)` form an exact `WitnessPair` forcing universal point-estimator
    failure and `evalTripartite = horizonRefusal` for every past-cone catalog `y`. -/
theorem cosmology_lightcone_horizon_obstruction (y : Bool) :
    evalTripartite cosmoWorlds cosmoRec cosmoTarget y = .horizonRefusal ∧
    ∀ f : Bool → Bool, ¬ (∀ c : CosmoBulkState, f (cosmoRec c) = cosmoTarget c) := by
  constructor
  · cases y <;> decide
  · intro f
    let wp : WitnessPair (fun _ : CosmoBulkState => True) cosmoRec cosmoTarget := {
      w1 := ⟨y, false⟩
      w2 := ⟨y, true⟩
      adm1 := trivial
      adm2 := trivial
      sameRecord := rfl
      diffTarget := fun h => Bool.noConfusion h
    }
    intro hall
    exact forced_point_estimator_violates_soundness wp f (fun w _ => hall w)

/-! ### Domain 2: Cartwright--Hardie Social-Policy Support-Factor Transport -/

/-- Two-site policy regime with treatment indicator `treatA` and local support factors
    `(suppA, suppB)`; Site A RCT observes `(treatA, treatA && suppA)` while target query
    asks whether treatment works at Site B (`suppB`). -/
structure PolicyRegimeState where
  treatA : Bool
  suppA  : Bool
  suppB  : Bool
  deriving DecidableEq, Repr

def policySiteARec (p : PolicyRegimeState) : Bool × Bool :=
  (p.treatA, p.treatA && p.suppA)

def policySiteBWorks (p : PolicyRegimeState) : Bool :=
  p.suppB

def policyWorldsSiteAEffective : List PolicyRegimeState :=
  [⟨true, true, false⟩, ⟨true, true, true⟩]

/-- **Theorem 5.2 (Cartwright--Hardie Support-Factor Transport Obstruction):**
    Even when a Site-A randomized trial certifies exact positive treatment efficacy
    `(treatA = true, outcomeA = true)`, Site-B effectiveness remains non-identifiable
    without a Site-B support-factor certificate, yielding `horizonRefusal` and refuting
    every naive pooled point transport rule. -/
theorem social_policy_support_factor_transport_obstruction :
    evalTripartite policyWorldsSiteAEffective policySiteARec policySiteBWorks (true, true) =
      .horizonRefusal ∧
    ∀ f : (Bool × Bool) → Bool,
      ¬ (∀ p, p ∈ policyWorldsSiteAEffective → f (policySiteARec p) = policySiteBWorks p) := by
  constructor
  · decide
  · intro f
    let wp : WitnessPair (fun p => p ∈ policyWorldsSiteAEffective) policySiteARec policySiteBWorks := {
      w1 := ⟨true, true, false⟩
      w2 := ⟨true, true, true⟩
      adm1 := List.Mem.head _
      adm2 := List.Mem.tail _ (List.Mem.head _)
      sameRecord := rfl
      diffTarget := fun h => Bool.noConfusion h
    }
    exact forced_point_estimator_violates_soundness wp f

/-! ### Domain 3: Heterochronic Judicial Admissibility & Evidentiary Underdetermination -/

/-- A heterochronic legal dossier pairing an admissible trial exhibit `exhibitHash`, an
    epoch-transported norm operator `normShift : S3`, and a latent factual predicate
    `latentAct : Bool` that is consistent with the recorded exhibit under two competing
    contextual reconstructions. -/
structure JuridicalWorld where
  exhibitVal : Bool
  normShift  : S3
  latentAct  : Bool
  deriving DecidableEq, Repr

def juridicalRec (j : JuridicalWorld) : Bool × S3 := (j.exhibitVal, j.normShift)
def juridicalTarget (j : JuridicalWorld) : Bool := j.latentAct
def juridicalWorlds : List JuridicalWorld :=
  [⟨true, .r, false⟩, ⟨true, .r, true⟩]

/-- **Theorem 5.3 (Heterochronic Judicial Admissibility & Path-Anachronism Obstruction):**
    In a multi-epoch judicial dossier, (a) substituting identity for a nontrivial
    statutory/unit transport `normShift = r` misclassifies an epoch-0 category `⟨0⟩`, AND
    (b) when two admissible factual reconstructions match the identical exhibit bundle,
    `evalTripartite` issues `horizonRefusal`, preserving human judicial standing in `O`. -/
theorem juridical_heterochronic_anachronism_and_underdetermination :
    S3.act3 .r ⟨0, by decide⟩ ≠ ⟨0, by decide⟩ ∧
    evalTripartite juridicalWorlds juridicalRec juridicalTarget (true, .r) = .horizonRefusal := by
  decide

/-! ### Canonical 2-World Kernel Embedded Into All Three Domains Simultaneously -/

/-- Canonical minimal 2-world obstruction kernel (`Bool` worlds, constant `Unit` record,
    identity target). -/
def canonicalKernelWP :
    WitnessPair (fun _ : Bool => True) (fun _ : Bool => ()) (fun b : Bool => b) where
  w1 := false
  w2 := true
  adm1 := trivial
  adm2 := trivial
  sameRecord := rfl
  diffTarget := by decide

def embedToCosmo :
    EpistemicDomainMorphism
      (fun _ : Bool => True) (fun _ : Bool => ()) (fun b : Bool => b)
      (fun _ : CosmoBulkState => True) cosmoRec cosmoTarget where
  mapW := fun b => ⟨true, b⟩
  presAdm := fun _ _ => trivial
  presRecEq := fun _ _ _ => rfl
  presQNeq := fun _ _ h => h

def embedToPolicy :
    EpistemicDomainMorphism
      (fun _ : Bool => True) (fun _ : Bool => ()) (fun b : Bool => b)
      (fun p => p ∈ policyWorldsSiteAEffective) policySiteARec policySiteBWorks where
  mapW := fun b => ⟨true, true, b⟩
  presAdm := fun b _ => by
    cases b
    · exact List.Mem.head _
    · exact List.Mem.tail _ (List.Mem.head _)
  presRecEq := fun _ _ _ => rfl
  presQNeq := fun _ _ h => h

def embedToLaw :
    EpistemicDomainMorphism
      (fun _ : Bool => True) (fun _ : Bool => ()) (fun b : Bool => b)
      (fun j => j ∈ juridicalWorlds) juridicalRec juridicalTarget where
  mapW := fun b => ⟨true, .r, b⟩
  presAdm := fun b _ => by
    cases b
    · exact List.Mem.head _
    · exact List.Mem.tail _ (List.Mem.head _)
  presRecEq := fun _ _ _ => rfl
  presQNeq := fun _ _ h => h

/-- **Theorem 5.5 (Unified Tri-Domain Boundary-to-Bulk Obstruction Equivalence):**
    The single canonical 2-world obstruction kernel embeds via structure-preserving
    epistemic domain morphisms simultaneously into Cosmology (`embedToCosmo`),
    Social Policy (`embedToPolicy`), and Heterochronic Law (`embedToLaw`), proving that
    cosmological past-light-cone horizons, Cartwright--Hardie support-factor transport,
    and judicial evidentiary underdetermination instantiate one identical boundary-to-bulk
    obstruction algebra. -/
theorem tri_domain_unified_obstruction_witness :
    Nonempty (WitnessPair (fun _ : CosmoBulkState => True) cosmoRec cosmoTarget) ∧
    Nonempty (WitnessPair (fun p => p ∈ policyWorldsSiteAEffective) policySiteARec policySiteBWorks) ∧
    Nonempty (WitnessPair (fun j => j ∈ juridicalWorlds) juridicalRec juridicalTarget) :=
  ⟨⟨transportWitnessPair embedToCosmo canonicalKernelWP⟩,
   ⟨transportWitnessPair embedToPolicy canonicalKernelWP⟩,
   ⟨transportWitnessPair embedToLaw canonicalKernelWP⟩⟩

end CrossDomainEquivalence

end Noetarium.CFSEOS.SpinfoamEpistemology

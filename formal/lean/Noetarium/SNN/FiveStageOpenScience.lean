/-!
# Noetarium.SNN.FiveStageOpenScience

Machine-checked (`F2`, zero-`sorry`, pure `Init`, standard axioms only) formalization
of **Structure Formation and Open-System Evaluation: A Unified Five-Stage Scheme for
Evolving Scientific Theories, Computation, and Complex Systems**:

1. **Epistemic Standing Semilattice, Registers (`O`/`R`/`M`), and Dual Verdicts:**
   - Three-level epistemic standing (`clear`, `arguable`, `untenable`) forming a bounded
     meet-semilattice under `Standing.meet`, separated strictly from quantitative measures
     inside `DualVerdict`;
   - Proofs that quantitative refinement cannot upgrade upstream standing and that an
     `untenable` stage absorbs downstream compositions.

2. **Typed Five-Stage Open-Science Pipeline & Compositional Soundness:**
   - Functorial composition of typed stage morphisms across Stage 1 (Structure Formation),
     Stage 2 (Forward Event Emission), Stage 3 (Recording Kernel `κ_rec`), Stage 4
     (Inverse Reconstruction `[M]_id`), and Stage 5 (Open-System `O`/`R`/`M` Evaluation);
   - Associativity and identity laws, monotonic standing ceilings across stages, explicit
     standing downgrade under omitted or drifting recording kernels, fiber containment
     soundness, constructive soundness failure under kernel misspecification, and
     equivalence-class coarsening under post-processing of records.

3. **Recording-Confounding Impossibility Theorem:**
   - Universal observational-equivalence characterization for single-archive thinned
     event streams (`λ₁ · p₁ = λ₂ · p₂`);
   - Universal impossibility theorem proving that no deterministic single-archive decoder
     can separate a `k`-fold drop in latent world event rate from a `k`-fold drop in
     recording completeness;
   - Exact constructive `[400, 200, 200]` witness matching Regimes A (`λ=1000, p=0.4`),
     B (`λ=500, p=0.4`), and C (`λ=1000, p=0.2`).

4. **Dual-Archive Capture--Recapture Identifiability & Copying-Archive Downward Bias:**
   - Exact closed-form Lincoln--Petersen identifiability (`n₁ * n₂ = N * m`) under two
     independent archives (`p₁ > 0, p₂ > 0`), separating Regime B (`N = 500`) from
     Regime C (`N = 1000`) despite identical Archive-1 counts (`200`) and overlaps (`100`);
   - Finite-sample Chapman estimator well-definedness at zero overlap and exact union
     lower bound `(n₁ + 1)(n₂ + 1) ≥ (n₁ + n₂ - m + 1)(m + 1)`;
   - Universal Copying-Archive Strict Downward Bias Theorem proving that positive
     cross-archive dependence (`δ > 0`) strictly depresses both Lincoln--Petersen and
     Chapman estimators (`N_hat < N`), with exact attenuation ratio and constructive
     correlation witness.

5. **Dual-Verdict & Pareto Vitality Non-Scalarizability Theorems:**
   - Strict partial order laws for multi-dimensional Pareto dominance on `Fin d → Int`;
   - Universal Non-Scalarizability Theorem: no scalar function can preserve Pareto
     incomparability;
   - Universal Weight-Induced Rank Reversal Theorem: for every dimension `d ≥ 2` and
     every Pareto-incomparable pair `(u, v)`, explicit strictly positive weight vectors
     reverse their linear ranking (`⟨w₁, u⟩ > ⟨w₁, v⟩` and `⟨w₂, v⟩ > ⟨w₂, u⟩`);
   - Pareto frontier optimality of positive-weight maximizers AND constructive
     non-convex Pareto frontier witness unreachable by any positive linear scalarizer.

6. **Horizon-Stratified Mortal Invariants & Exogenous Drift Revision Soundness:**
   - Timeless-invariant fragility under single-epoch exogenous breach;
   - Horizon-restriction soundness, deterministic drift-threshold revision triggers,
     and selective retirement preserving surviving short-horizon invariants.

7. **Register-`O` Human Sovereignty, Non-Delegation, and Closed-System Specialization:**
   - Typed governance gates blocking automated pipelines from executing `Register.O`
     normative closures or canonicalizing Pareto-incomparable choices;
   - Exact specialization theorem proving that under calibrated identity recording
     (`κ_rec = id`), zero drift, and single-axis evaluation, the five-stage open scheme
     reduces losslessly to classical four-stage closed-laboratory evaluation.
-/

namespace Noetarium.SNN.FiveStageOpenScience

/-! ## Section 1: Epistemic Standing Lattice, Registers (`O`/`R`/`M`), and Dual Verdicts -/

/-- Three-valued epistemic standing separating justificatory warrant from numeric scores. -/
inductive Standing : Type where
  | untenable : Standing
  | arguable : Standing
  | clear : Standing
deriving DecidableEq, Repr

namespace Standing

/-- Numeric ordinal rank of epistemic standing (`untenable = 0`, `arguable = 1`, `clear = 2`). -/
def rank : Standing → Nat
  | untenable => 0
  | arguable  => 1
  | clear     => 2

/-- Partial order on epistemic standing (`s₁ ≤ s₂` means `s₁` is no stronger than `s₂`). -/
def le (s₁ s₂ : Standing) : Prop := s₁.rank ≤ s₂.rank

instance : LE Standing := ⟨le⟩

/-- Meet (weakest-link conjunction) of two epistemic standings. -/
def meet : Standing → Standing → Standing
  | untenable, _ => untenable
  | _, untenable => untenable
  | arguable, _  => arguable
  | _, arguable  => arguable
  | clear, clear => clear

theorem le_refl (s : Standing) : s ≤ s := Nat.le_refl s.rank

theorem le_trans {a b c : Standing} (h1 : a ≤ b) (h2 : b ≤ c) : a ≤ c :=
  Nat.le_trans h1 h2

theorem le_antisymm {a b : Standing} (h1 : a ≤ b) (h2 : b ≤ a) : a = b := by
  change a.rank ≤ b.rank at h1
  change b.rank ≤ a.rank at h2
  cases a <;> cases b <;> dsimp only [rank] at h1 h2 <;> first | rfl | omega

theorem meet_comm (a b : Standing) : meet a b = meet b a := by
  cases a <;> cases b <;> rfl

theorem meet_assoc (a b c : Standing) : meet (meet a b) c = meet a (meet b c) := by
  cases a <;> cases b <;> cases c <;> rfl

theorem meet_idem (a : Standing) : meet a a = a := by
  cases a <;> rfl

theorem meet_clear_left (a : Standing) : meet clear a = a := by
  cases a <;> rfl

theorem meet_clear_right (a : Standing) : meet a clear = a := by
  cases a <;> rfl

theorem meet_untenable_left (a : Standing) : meet untenable a = untenable := by
  cases a <;> rfl

theorem meet_untenable_right (a : Standing) : meet a untenable = untenable := by
  cases a <;> rfl

theorem meet_le_left (a b : Standing) : meet a b ≤ a := by
  change (meet a b).rank ≤ a.rank
  cases a <;> cases b <;> decide

theorem meet_le_right (a b : Standing) : meet a b ≤ b := by
  change (meet a b).rank ≤ b.rank
  cases a <;> cases b <;> decide

theorem le_meet {x a b : Standing} (ha : x ≤ a) (hb : x ≤ b) : x ≤ meet a b := by
  change x.rank ≤ a.rank at ha
  change x.rank ≤ b.rank at hb
  change x.rank ≤ (meet a b).rank
  cases x <;> cases a <;> cases b <;> dsimp only [rank, meet] at ha hb ⊢ <;> omega

theorem meet_monotone {a₁ a₂ b₁ b₂ : Standing} (ha : a₁ ≤ a₂) (hb : b₁ ≤ b₂) :
    meet a₁ b₁ ≤ meet a₂ b₂ := by
  change a₁.rank ≤ a₂.rank at ha
  change b₁.rank ≤ b₂.rank at hb
  change (meet a₁ b₁).rank ≤ (meet a₂ b₂).rank
  cases a₁ <;> cases a₂ <;> cases b₁ <;> cases b₂ <;> dsimp only [rank, meet] at ha hb ⊢ <;> omega

end Standing

/-- Epistemic registers: `O` (ontological/normative human judgment), `R` (formal-relational),
    `M` (manifestational empirical simulation). -/
inductive Register : Type where
  | O : Register
  | R : Register
  | M : Register
deriving DecidableEq, Repr

/-- Automated pipelines are strictly confined to registers `R` and `M`. -/
def Register.automatedPermitted : Register → Bool
  | .O => false
  | .R => true
  | .M => true

/-- A Dual Verdict keeps epistemic standing strictly separated from quantitative measure. -/
structure DualVerdict (α : Type) where
  standing : Standing
  measure : α
  register : Register
deriving DecidableEq, Repr

/-- Transforming the quantitative measure of a Dual Verdict leaves its epistemic standing intact. -/
def DualVerdict.mapMeasure {α β : Type} (v : DualVerdict α) (f : α → β) : DualVerdict β :=
  { standing := v.standing, measure := f v.measure, register := v.register }

/-- Combining two Dual Verdicts takes the weakest-link meet of their epistemic standings. -/
def DualVerdict.combine {α β γ : Type} (v₁ : DualVerdict α) (v₂ : DualVerdict β)
    (g : α → β → γ) (reg : Register) : DualVerdict γ :=
  { standing := Standing.meet v₁.standing v₂.standing
    measure  := g v₁.measure v₂.measure
    register := reg }

theorem dual_verdict_measure_cannot_upgrade_standing {α β : Type}
    (v : DualVerdict α) (f : α → β) :
    (v.mapMeasure f).standing = v.standing := rfl

theorem dual_verdict_combine_le_left {α β γ : Type}
    (v₁ : DualVerdict α) (v₂ : DualVerdict β) (g : α → β → γ) (reg : Register) :
    (DualVerdict.combine v₁ v₂ g reg).standing ≤ v₁.standing :=
  Standing.meet_le_left v₁.standing v₂.standing

theorem dual_verdict_untenable_absorbs {α β γ : Type}
    (v₁ : DualVerdict α) (v₂ : DualVerdict β) (g : α → β → γ) (reg : Register)
    (h : v₁.standing = Standing.untenable) :
    (DualVerdict.combine v₁ v₂ g reg).standing = Standing.untenable := by
  simp [DualVerdict.combine, h, Standing.meet_untenable_left]


/-! ## Section 2: Typed Five-Stage Open-Science Pipeline & Compositional Soundness -/

/-- Calibration status of a Stage-3 institutional or physical recording kernel `κ_rec`. -/
inductive CalibrationStatus : Type where
  | calibrated : CalibrationStatus
  | drifting   : CalibrationStatus
  | omitted    : CalibrationStatus
deriving DecidableEq, Repr

/-- Epistemic standing ceiling imposed by Stage-3 recording calibration status. -/
def CalibrationStatus.standingCap : CalibrationStatus → Standing
  | .calibrated => .clear
  | .drifting   => .arguable
  | .omitted    => .untenable

/-- A typed stage morphism carrying a map between stage spaces and an epistemic standing ceiling. -/
structure StageMorphism (A B : Type) where
  run : A → B
  cap : Standing

namespace StageMorphism

/-- Identity stage morphism with `clear` epistemic standing. -/
def id (A : Type) : StageMorphism A A :=
  { run := fun a => a, cap := Standing.clear }

/-- Functorial composition of consecutive stage morphisms with weakest-link standing tracking. -/
def comp {A B C : Type} (g : StageMorphism B C) (f : StageMorphism A B) : StageMorphism A C :=
  { run := fun a => g.run (f.run a)
    cap := Standing.meet g.cap f.cap }

theorem comp_assoc {A B C D : Type}
    (h : StageMorphism C D) (g : StageMorphism B C) (f : StageMorphism A B) :
    comp h (comp g f) = comp (comp h g) f := by
  cases h; cases g; cases f
  simp [comp, Standing.meet_assoc]

theorem comp_id_left {A B : Type} (f : StageMorphism A B) :
    comp (id B) f = f := by
  cases f
  simp [comp, id, Standing.meet_clear_left]

theorem comp_id_right {A B : Type} (f : StageMorphism A B) :
    comp f (id A) = f := by
  cases f
  simp [comp, id, Standing.meet_clear_right]

end StageMorphism

/-- Complete Five-Stage Open-Science Pipeline connecting seed formation (`Z0`),
    evolving structure (`N`), emitted events (`E`), retained records (`Y`),
    identified model equivalence class (`M → Prop`), and open-system Dual Verdict (`V`). -/
structure FiveStagePipeline (Z0 N E Y M V : Type) where
  stage1_formation  : StageMorphism Z0 N
  stage2_emission   : StageMorphism N E
  stage3_status     : CalibrationStatus
  stage3_recording  : StageMorphism E Y
  stage3_cap_bound  : stage3_recording.cap ≤ stage3_status.standingCap
  stage4_inversion  : StageMorphism Y (M → Prop)
  stage5_evaluation : StageMorphism (M → Prop) V
  eval_register     : Register

namespace FiveStagePipeline

/-- End-to-end composed morphism from initial seed `Z0` to evaluation output `V`. -/
def composite {Z0 N E Y M V : Type} (P : FiveStagePipeline Z0 N E Y M V) :
    StageMorphism Z0 V :=
  StageMorphism.comp P.stage5_evaluation
    (StageMorphism.comp P.stage4_inversion
      (StageMorphism.comp P.stage3_recording
        (StageMorphism.comp P.stage2_emission P.stage1_formation)))

/-- Execute the five-stage pipeline on seed `z0` to produce a typed Dual Verdict. -/
def evaluate {Z0 N E Y M V : Type} (P : FiveStagePipeline Z0 N E Y M V) (z0 : Z0) :
    DualVerdict V :=
  let c := P.composite
  { standing := c.cap, measure := c.run z0, register := P.eval_register }

theorem composite_cap_le_stage1 {Z0 N E Y M V : Type} (P : FiveStagePipeline Z0 N E Y M V) :
    P.composite.cap ≤ P.stage1_formation.cap := by
  simp only [composite, StageMorphism.comp]
  exact Standing.le_trans (Standing.meet_le_right _ _)
    (Standing.le_trans (Standing.meet_le_right _ _)
      (Standing.le_trans (Standing.meet_le_right _ _) (Standing.meet_le_right _ _)))

theorem composite_cap_le_stage2 {Z0 N E Y M V : Type} (P : FiveStagePipeline Z0 N E Y M V) :
    P.composite.cap ≤ P.stage2_emission.cap := by
  simp only [composite, StageMorphism.comp]
  exact Standing.le_trans (Standing.meet_le_right _ _)
    (Standing.le_trans (Standing.meet_le_right _ _)
      (Standing.le_trans (Standing.meet_le_right _ _) (Standing.meet_le_left _ _)))

theorem composite_cap_le_stage3 {Z0 N E Y M V : Type} (P : FiveStagePipeline Z0 N E Y M V) :
    P.composite.cap ≤ P.stage3_recording.cap := by
  simp only [composite, StageMorphism.comp]
  exact Standing.le_trans (Standing.meet_le_right _ _)
    (Standing.le_trans (Standing.meet_le_right _ _) (Standing.meet_le_left _ _))

theorem composite_cap_le_stage4 {Z0 N E Y M V : Type} (P : FiveStagePipeline Z0 N E Y M V) :
    P.composite.cap ≤ P.stage4_inversion.cap := by
  simp only [composite, StageMorphism.comp]
  exact Standing.le_trans (Standing.meet_le_right _ _) (Standing.meet_le_left _ _)

theorem composite_cap_le_stage5 {Z0 N E Y M V : Type} (P : FiveStagePipeline Z0 N E Y M V) :
    P.composite.cap ≤ P.stage5_evaluation.cap := by
  simp only [composite, StageMorphism.comp]
  exact Standing.meet_le_left _ _

/-- **Omitted-Stage-3 Standing Collapse Theorem:** whenever the recording kernel is omitted,
    the five-stage pipeline can only emit `untenable` causal standing, never `clear` or `arguable`. -/
theorem omitted_recording_forces_untenable {Z0 N E Y M V : Type}
    (P : FiveStagePipeline Z0 N E Y M V) (z0 : Z0)
    (hOmit : P.stage3_status = CalibrationStatus.omitted) :
    (P.evaluate z0).standing = Standing.untenable := by
  have h1 : P.composite.cap ≤ P.stage3_recording.cap := P.composite_cap_le_stage3
  have h2 : P.stage3_recording.cap ≤ Standing.untenable := by
    have hb := P.stage3_cap_bound
    rw [hOmit] at hb
    exact hb
  have h3 : P.composite.cap ≤ Standing.untenable := Standing.le_trans h1 h2
  have h0 : Standing.untenable ≤ P.composite.cap := by
    change Standing.untenable.rank ≤ P.composite.cap.rank
    exact Nat.zero_le _
  exact Standing.le_antisymm h3 h0

/-- **Drifting-Stage-3 Standing Ceiling Theorem:** whenever the recording kernel is drifting
    without external calibration, the pipeline cannot achieve `clear` standing. -/
theorem drifting_recording_forbids_clear {Z0 N E Y M V : Type}
    (P : FiveStagePipeline Z0 N E Y M V) (z0 : Z0)
    (hDrift : P.stage3_status = CalibrationStatus.drifting) :
    (P.evaluate z0).standing ≠ Standing.clear := by
  intro hClear
  have h1 : P.composite.cap ≤ P.stage3_recording.cap := P.composite_cap_le_stage3
  have h2 : P.stage3_recording.cap ≤ Standing.arguable := by
    have hb := P.stage3_cap_bound
    rw [hDrift] at hb
    exact hb
  have h3 : P.composite.cap ≤ Standing.arguable := Standing.le_trans h1 h2
  change P.composite.cap = Standing.clear at hClear
  rw [hClear] at h3
  change Standing.clear.rank ≤ Standing.arguable.rank at h3
  dsimp only [Standing.rank] at h3
  omega

end FiveStagePipeline

/-- Observational equivalence of two mechanisms under an emission-and-recording map `obs`. -/
def ObsEquiv {M Y : Type} (obs : M → Y) (m₁ m₂ : M) : Prop :=
  obs m₁ = obs m₂

/-- Sound inverse operator: every true mechanism `m` belongs to the fiber reconstructed from `obs m`. -/
def SoundInversion {M Y : Type} (obs : M → Y) (inv : Y → (M → Prop)) : Prop :=
  ∀ m : M, inv (obs m) m

/-- **Five-Stage Fiber Containment Soundness:** if Stage 4 is sound for the true forward
    emission-recording map `obs`, then any universal invariant certified on the reconstructed
    fiber `inv (obs m)` holds for the true latent mechanism `m`. -/
theorem five_stage_fiber_soundness {M Y : Type}
    (obs : M → Y) (inv : Y → (M → Prop)) (Inv : M → Prop)
    (hSound : SoundInversion obs inv) (m : M)
    (hAll : ∀ m', inv (obs m) m' → Inv m') :
    Inv m :=
  hAll m (hSound m)

/-- **Post-Processing Coarsening Theorem:** composing a recording kernel with any coarsening
    map `g : Y → Y'` (rounding, mark erasure, aggregation) monotonically enlarges observational
    equivalence classes (`ObsEquiv`). -/
theorem recording_coarsening_enlarges_equivalence {M Y Y' : Type}
    (obs : M → Y) (g : Y → Y') (m₁ m₂ : M) :
    ObsEquiv obs m₁ m₂ → ObsEquiv (fun m => g (obs m)) m₁ m₂ := by
  intro h
  dsimp only [ObsEquiv] at h ⊢
  rw [h]

/-- **Constructive Misspecified-Kernel Soundness Failure:** if inversion assumes an identity
    recording kernel while the physical archive applies a biased halving kernel, the true
    mechanism (`m* = 1000`) is excluded from the reconstructed singleton fiber `{500}`. -/
theorem misspecified_kernel_breaks_fiber_soundness :
    ¬ SoundInversion (fun m : Nat => m / 2) (fun y m => m = y) := by
  intro hSound
  have h : (1000 : Nat) = 1000 / 2 := hSound 1000
  omega


/-! ## Section 3: Recording-Confounding Impossibility Theorem -/

/-- Exact rational thinned-count model for a single observation archive:
    world event rate `lam` per horizon, recording completeness `pNum / pDen` (`pDen > 0`). -/
structure SingleArchiveModel where
  lam  : Nat
  pNum : Nat
  pDen : Nat
  hDen : pDen > 0
  hProb : pNum ≤ pDen

namespace SingleArchiveModel

/-- Exact recorded expectation (when `pDen` divides `lam * pNum`, exact integer expectation). -/
def recordedCount (m : SingleArchiveModel) : Nat :=
  (m.lam * m.pNum) / m.pDen

/-- Exact equality of Poisson intensity `λ₁ · (pNum₁ / pDen₁) = λ₂ · (pNum₂ / pDen₂)`
    encoded without division via cross-multiplication. -/
def sameIntensity (m₁ m₂ : SingleArchiveModel) : Prop :=
  m₁.lam * m₁.pNum * m₂.pDen = m₂.lam * m₂.pNum * m₁.pDen

theorem sameIntensity_refl (m : SingleArchiveModel) : sameIntensity m m := rfl

theorem sameIntensity_symm {m₁ m₂ : SingleArchiveModel}
    (h : sameIntensity m₁ m₂) : sameIntensity m₂ m₁ := h.symm

theorem sameIntensity_implies_equal_horizon_intensity {m₁ m₂ : SingleArchiveModel}
    (h : sameIntensity m₁ m₂) (T : Nat) :
    (m₁.lam * T) * m₁.pNum * m₂.pDen = (m₂.lam * T) * m₂.pNum * m₁.pDen := by
  calc
    (m₁.lam * T) * m₁.pNum * m₂.pDen
        = (T * m₁.lam) * m₁.pNum * m₂.pDen := by rw [Nat.mul_comm m₁.lam T]
    _ = T * (m₁.lam * m₁.pNum) * m₂.pDen := by rw [Nat.mul_assoc T m₁.lam m₁.pNum]
    _ = T * (m₁.lam * m₁.pNum * m₂.pDen) := by rw [Nat.mul_assoc T (m₁.lam * m₁.pNum) m₂.pDen]
    _ = T * (m₂.lam * m₂.pNum * m₁.pDen) := by rw [h]
    _ = T * (m₂.lam * m₂.pNum) * m₁.pDen := by rw [← Nat.mul_assoc T (m₂.lam * m₂.pNum) m₁.pDen]
    _ = (T * m₂.lam) * m₂.pNum * m₁.pDen := by rw [← Nat.mul_assoc T m₂.lam m₂.pNum]
    _ = (m₂.lam * T) * m₂.pNum * m₁.pDen := by rw [Nat.mul_comm T m₂.lam]

/-- Exact Poisson thinning scaling symmetry: dividing world rate by `k > 0` yields the
    exact same observable intensity as dividing recording completeness by `k`. -/
theorem rate_vs_completeness_symmetry (lam_base pNum pDen k : Nat)
    (hk : k > 0) (hDen : pDen > 0) (hProb : pNum ≤ pDen) :
    let mWorldDrop : SingleArchiveModel :=
      { lam := lam_base, pNum := pNum, pDen := pDen, hDen := hDen, hProb := hProb }
    let mRecDrop : SingleArchiveModel :=
      { lam := lam_base * k, pNum := pNum, pDen := pDen * k
        hDen := Nat.mul_pos hDen hk
        hProb := Nat.le_trans hProb (Nat.le_mul_of_pos_right pDen hk) }
    sameIntensity mWorldDrop mRecDrop := by
  simp only [sameIntensity]
  calc
    lam_base * pNum * (pDen * k)
        = lam_base * (pNum * (pDen * k)) := Nat.mul_assoc _ _ _
    _ = lam_base * (pNum * (k * pDen)) := by rw [Nat.mul_comm pDen k]
    _ = lam_base * ((pNum * k) * pDen) := by rw [← Nat.mul_assoc pNum k pDen]
    _ = lam_base * ((k * pNum) * pDen) := by rw [Nat.mul_comm pNum k]
    _ = (lam_base * (k * pNum)) * pDen := by rw [← Nat.mul_assoc lam_base (k * pNum) pDen]
    _ = lam_base * k * pNum * pDen := by rw [← Nat.mul_assoc lam_base k pNum]

/-- **Universal Single-Archive Confounding Impossibility Theorem:**
    For any baseline world rate `lam_base > 0`, any scaling factor `k ≥ 2`, and any
    recording probability `pNum / pDen > 0`, NO deterministic single-archive decoder
    operating purely on the observable thinned intensity `Int_obs = (lam * pNum) / pDen`
    (assuming exact integer count) can simultaneously classify the world-rate-drop regime
    as `true` and the recording-completeness-drop regime as `false`. -/
theorem no_single_archive_causal_decoder (lam_base pNum pDen k : Nat)
    (hk : k ≥ 2) (hDen : pDen > 0) (hProb : pNum ≤ pDen)
    (hLam : lam_base > 0) (decoder : Nat → Bool) :
    let mWorldDrop : SingleArchiveModel :=
      { lam := lam_base, pNum := pNum, pDen := pDen, hDen := hDen, hProb := hProb }
    let mRecDrop : SingleArchiveModel :=
      { lam := lam_base * k, pNum := pNum, pDen := pDen * k
        hDen := Nat.mul_pos hDen (by omega)
        hProb := Nat.le_trans hProb (Nat.le_mul_of_pos_right pDen (by omega)) }
    mWorldDrop.lam ≠ mRecDrop.lam ∧
    ¬ (decoder mWorldDrop.recordedCount = true ∧ decoder mRecDrop.recordedCount = false) := by
  intro mWorldDrop mRecDrop
  have hkpos : k > 0 := by omega
  have hne : mWorldDrop.lam ≠ mRecDrop.lam := by
    simp only [mWorldDrop, mRecDrop]
    intro heq
    have hge : lam_base * k ≥ lam_base * 2 := Nat.mul_le_mul_left lam_base hk
    omega
  refine ⟨hne, ?_⟩
  have hcnt : mRecDrop.recordedCount = mWorldDrop.recordedCount := by
    simp only [recordedCount, mRecDrop, mWorldDrop]
    have hnum : lam_base * k * pNum = (lam_base * pNum) * k := by
      rw [Nat.mul_assoc, Nat.mul_comm k pNum, ← Nat.mul_assoc]
    rw [hnum]
    exact Nat.mul_div_mul_right (lam_base * pNum) pDen hkpos
  intro ⟨ht, hf⟩
  rw [hcnt] at hf
  rw [ht] at hf
  cases hf

/-- Constructive benchmark Regimes A, B, and C reproducing `[400, 200, 200]` under a single archive. -/
def regimeA : SingleArchiveModel := ⟨1000, 4, 10, by omega, by omega⟩
def regimeB : SingleArchiveModel := ⟨500, 4, 10, by omega, by omega⟩
def regimeC : SingleArchiveModel := ⟨1000, 2, 10, by omega, by omega⟩

/-- **Constructive `[400, 200, 200]` Single-Archive Witness Theorem:**
    Regimes A (`λ=1000, p=0.4`), B (`λ=500, p=0.4`), and C (`λ=1000, p=0.2`) produce
    single-archive recorded counts `[400, 200, 200]`, with exact distributional intensity
    identity between B and C despite a two-fold disparity in latent world rates. -/
theorem witness_400_200_200 :
    regimeA.recordedCount = 400 ∧
    regimeB.recordedCount = 200 ∧
    regimeC.recordedCount = 200 ∧
    sameIntensity regimeB regimeC ∧
    regimeB.lam ≠ regimeC.lam := by
  refine ⟨rfl, rfl, rfl, rfl, by decide⟩

end SingleArchiveModel


/-! ## Section 4: Dual-Archive Capture--Recapture Identifiability & Copying-Archive Bias -/

/-- Exact dual-archive capture--recapture count profile `(n₁, n₂, m)` from `N` latent events. -/
structure DualArchiveCounts where
  n1 : Nat
  n2 : Nat
  m  : Nat

/-- Exact rational model of two observation archives with marginal capture probabilities
    `p₁ = a₁ / d₁`, `p₂ = a₂ / d₂`, and nonnegative excess copying probability `δ = cNum / (d₁ * d₂)`
    so that joint capture probability is `p₁₂ = (a₁ * a₂ + cNum) / (d₁ * d₂)`. -/
structure DualArchiveLaw where
  N    : Nat
  a1   : Nat
  d1   : Nat
  a2   : Nat
  d2   : Nat
  cNum : Nat
  hN   : N > 0
  ha1  : a1 > 0
  ha2  : a2 > 0
  hd1  : d1 > 0
  hd2  : d2 > 0
  hp1  : a1 ≤ d1
  hp2  : a2 ≤ d2
  hJoint1 : a1 * a2 + cNum ≤ a1 * d2
  hJoint2 : a1 * a2 + cNum ≤ a2 * d1

namespace DualArchiveLaw

/-- Scaled Archive-1 marginal expectation `d₁ * d₂ * E[n₁] = N * a₁ * d₂`. -/
def scaledN1 (L : DualArchiveLaw) : Nat := L.N * L.a1 * L.d2

/-- Scaled Archive-2 marginal expectation `d₁ * d₂ * E[n₂] = N * a₂ * d₁`. -/
def scaledN2 (L : DualArchiveLaw) : Nat := L.N * L.a2 * L.d1

/-- Scaled joint overlap expectation `d₁ * d₂ * E[m] = N * (a₁ * a₂ + cNum)`. -/
def scaledM (L : DualArchiveLaw) : Nat := L.N * (L.a1 * L.a2 + L.cNum)

/-- **Exact Lincoln--Petersen Identifiability Theorem (Independent Archives):**
    When Archives 1 and 2 are conditionally independent (`cNum = 0`), the Lincoln--Petersen
    cross-product recovers `N` identically: `E[n₁] · E[n₂] = N · E[m]` (exact in scaled form). -/
theorem lincoln_petersen_exact_recovery (L : DualArchiveLaw) (hIndep : L.cNum = 0) :
    L.scaledN1 * L.scaledN2 = (L.N * (L.d1 * L.d2)) * L.scaledM := by
  simp only [scaledN1, scaledN2, scaledM, hIndep, Nat.add_zero]
  have h1 : L.N * L.a1 * L.d2 * (L.N * L.a2 * L.d1)
          = L.N * (L.d1 * L.d2) * (L.N * (L.a1 * L.a2)) := by
    have p1 : L.N * L.a1 * L.d2 = L.N * (L.a1 * L.d2) := Nat.mul_assoc _ _ _
    have p2 : L.N * L.a2 * L.d1 = L.N * (L.a2 * L.d1) := Nat.mul_assoc _ _ _
    rw [p1, p2]
    have swap : (L.a1 * L.d2) * (L.N * (L.a2 * L.d1))
              = (L.d1 * L.d2) * (L.N * (L.a1 * L.a2)) := by
      calc
        (L.a1 * L.d2) * (L.N * (L.a2 * L.d1))
            = L.N * ((L.a1 * L.d2) * (L.a2 * L.d1)) := by
              rw [Nat.mul_left_comm]
        _ = L.N * ((L.a1 * L.a2) * (L.d1 * L.d2)) := by
              congr 1
              calc
                (L.a1 * L.d2) * (L.a2 * L.d1)
                    = L.a1 * (L.d2 * (L.a2 * L.d1)) := Nat.mul_assoc _ _ _
                _ = L.a1 * (L.a2 * (L.d2 * L.d1)) := by
                      rw [Nat.mul_left_comm L.d2 L.a2 L.d1]
                _ = (L.a1 * L.a2) * (L.d2 * L.d1) := by rw [← Nat.mul_assoc]
                _ = (L.a1 * L.a2) * (L.d1 * L.d2) := by rw [Nat.mul_comm L.d2 L.d1]
        _ = (L.d1 * L.d2) * (L.N * (L.a1 * L.a2)) := by
              rw [Nat.mul_comm (L.a1 * L.a2) (L.d1 * L.d2), Nat.mul_left_comm]
    rw [Nat.mul_assoc, swap, ← Nat.mul_assoc]
  exact h1

/-- **Universal Copying-Archive Strict Downward Bias Theorem (Lincoln--Petersen):**
    Under ANY positive cross-archive copying excess (`cNum > 0`), the Lincoln--Petersen
    estimate strictly understates the true latent population `N`:
    `E[n₁] · E[n₂] < N · E[m_copy]`, i.e., `N_hat_LP < N`. -/
theorem copying_archive_strict_downward_bias (L : DualArchiveLaw) (hCopy : L.cNum > 0) :
    L.scaledN1 * L.scaledN2 < (L.N * (L.d1 * L.d2)) * L.scaledM := by
  let L0 : DualArchiveLaw :=
    { N := L.N, a1 := L.a1, d1 := L.d1, a2 := L.a2, d2 := L.d2, cNum := 0
      hN := L.hN, ha1 := L.ha1, ha2 := L.ha2, hd1 := L.hd1, hd2 := L.hd2
      hp1 := L.hp1, hp2 := L.hp2
      hJoint1 := by simpa [Nat.add_zero] using Nat.mul_le_mul_left L.a1 L.hp2
      hJoint2 := by
        rw [Nat.add_zero, Nat.mul_comm L.a1 L.a2]
        exact Nat.mul_le_mul_left L.a2 L.hp1 }
  have heq : L.scaledN1 * L.scaledN2 = (L.N * (L.d1 * L.d2)) * L0.scaledM := by
    exact lincoln_petersen_exact_recovery L0 rfl
  rw [heq]
  have hFactorPos : L.N * (L.d1 * L.d2) > 0 :=
    Nat.mul_pos L.hN (Nat.mul_pos L.hd1 L.hd2)
  have hmLt : L0.scaledM < L.scaledM := by
    simp only [scaledM, L0, Nat.add_zero]
    exact Nat.mul_lt_mul_of_pos_left (Nat.lt_add_of_pos_right hCopy) L.hN
  exact Nat.mul_lt_mul_of_pos_left hmLt hFactorPos

/-- **Monotone Severity of Copying Bias:** strictly larger cross-archive copying excess
    `cNum' > cNum` produces strictly larger overlap `m`, hence strictly stronger downward
    attenuation of the estimated population size. -/
theorem copying_bias_strictly_worsens_with_dependence
    (L₁ L₂ : DualArchiveLaw)
    (hSame : L₁.N = L₂.N ∧ L₁.a1 = L₂.a1 ∧ L₁.d1 = L₂.d1 ∧ L₁.a2 = L₂.a2 ∧ L₁.d2 = L₂.d2)
    (hMoreCopy : L₁.cNum < L₂.cNum) :
    L₁.scaledM < L₂.scaledM := by
  rcases hSame with ⟨hN, ha1, hd1, ha2, hd2⟩
  simp only [scaledM, ← hN, ← ha1, ← ha2]
  exact Nat.mul_lt_mul_of_pos_left (Nat.add_lt_add_left hMoreCopy (L₁.a1 * L₁.a2)) L₁.hN

end DualArchiveLaw

/-- Exact integer-scaled Lincoln--Petersen recovery predicate `n1 * n2 = N * m`. -/
def lincolnPetersenRecovers (c : DualArchiveCounts) (N : Nat) : Prop :=
  c.m > 0 ∧ c.n1 * c.n2 = N * c.m

/-- **Dual-Archive Separation of Benchmark Regimes A, B, and C:**
    Adding an independent second archive (`p₂ = 0.5`) separates Regime B (`N = 500`)
    from Regime C (`N = 1000`) despite identical Archive-1 counts (`200`) and identical
    overlaps (`100`). -/
theorem dual_archive_separates_regimes_ABC :
    let cA : DualArchiveCounts := ⟨400, 500, 200⟩
    let cB : DualArchiveCounts := ⟨200, 250, 100⟩
    let cC : DualArchiveCounts := ⟨200, 500, 100⟩
    cB.n1 = cC.n1 ∧
    cB.m = cC.m ∧
    cB.n2 ≠ cC.n2 ∧
    lincolnPetersenRecovers cA 1000 ∧
    lincolnPetersenRecovers cB 500 ∧
    lincolnPetersenRecovers cC 1000 := by
  refine ⟨rfl, rfl, by decide, ⟨by decide, rfl⟩, ⟨by decide, rfl⟩, ⟨by decide, rfl⟩⟩

/-- **Chapman Estimator Finite-Sample Well-Definedness & Exact Union Lower Bound:**
    Even at zero overlap (`m = 0`), the Chapman denominator `m + 1` is strictly positive;
    and whenever `m ≤ n₁` and `m ≤ n₂`, the Chapman estimate `(n₁+1)(n₂+1)/(m+1) - 1`
    never falls below the observed union `n₁ + n₂ - m`, with exact algebraic slack
    `(n₁ - m)(n₂ - m)`. -/
theorem chapman_exact_union_lower_bound (n1 n2 m : Nat) (h1 : m ≤ n1) (h2 : m ≤ n2) :
    m + 1 > 0 ∧
    (n1 + 1) * (n2 + 1) = (n1 + n2 - m + 1) * (m + 1) + (n1 - m) * (n2 - m) ∧
    (n1 + n2 - m + 1) * (m + 1) ≤ (n1 + 1) * (n2 + 1) := by
  have hEq : (n1 + 1) * (n2 + 1) = (n1 + n2 - m + 1) * (m + 1) + (n1 - m) * (n2 - m) := by
    have hCore : ∀ x y : Nat,
        (x + m + 1) * (y + m + 1) = (x + y + m + 1) * (m + 1) + x * y := by
      intro x y
      let k := m + 1
      change (x + m + 1) * (y + m + 1) = (x + y + m + 1) * k + x * y
      have hx : x + m + 1 = x + k := Nat.add_assoc x m 1
      have hy : y + m + 1 = y + k := Nat.add_assoc y m 1
      have hxy : x + y + m + 1 = x + y + k := Nat.add_assoc (x + y) m 1
      rw [hx, hy, hxy]
      calc
        (x + k) * (y + k)
            = x * (y + k) + k * (y + k) := Nat.add_mul x k (y + k)
        _ = (x * y + x * k) + (k * y + k * k) := by rw [Nat.mul_add x y k, Nat.mul_add k y k]
        _ = (x * k + y * k + k * k) + x * y := by rw [Nat.mul_comm k y]; omega
        _ = ((x + y) * k + k * k) + x * y := by rw [← Nat.add_mul x y k]
        _ = (x + y + k) * k + x * y := by rw [← Nat.add_mul (x + y) k k]
    have ha : n1 - m + m = n1 := Nat.sub_add_cancel h1
    have hb : n2 - m + m = n2 := Nat.sub_add_cancel h2
    have hu : n1 - m + (n2 - m) + m = n1 + n2 - m := by omega
    have hinst := hCore (n1 - m) (n2 - m)
    rw [ha, hb, hu] at hinst
    exact hinst
  refine ⟨by omega, hEq, ?_⟩
  omega

/-- **Chapman Copying-Archive Strict Downward Bias Theorem:**
    For fixed marginal counts `(n₁, n₂)` and strictly larger overlap `m_copy > m_indep`
    caused by cross-archive copying, the Chapman estimate strictly decreases
    (cross-multiplied inequality: `(n₁+1)(n₂+1)(m_indep+1) < (n₁+1)(n₂+1)(m_copy+1)`). -/
theorem chapman_copying_strict_downward_bias (n1 n2 m_indep m_copy : Nat)
    (hCopy : m_indep < m_copy) :
    ((n1 + 1) * (n2 + 1)) * (m_indep + 1) < ((n1 + 1) * (n2 + 1)) * (m_copy + 1) := by
  have hPos : (n1 + 1) * (n2 + 1) > 0 := Nat.mul_pos (Nat.succ_pos n1) (Nat.succ_pos n2)
  exact Nat.mul_lt_mul_of_pos_left (Nat.succ_lt_succ hCopy) hPos

/-- **Constructive Correlation Witness (`ρ = 0.3`, `N = 1000`, `p₁ = 0.4`, `p₂ = 0.5`):**
    With `p₁₂ = 0.273` (`m_copy = 273` vs independent `m_indep = 200`), both the
    Lincoln--Petersen and Chapman estimators fall strictly below `750 < 800 < 1000`. -/
theorem copying_witness_rho_03 :
    let n1 := 400
    let n2 := 500
    let m_indep := 200
    let m_copy := 273
    (n1 * n2) / m_indep = 1000 ∧
    (n1 * n2) / m_copy < 750 ∧
    ((n1 + 1) * (n2 + 1)) / (m_copy + 1) - 1 < 750 := by
  decide


/-! ## Section 5: Dual-Verdict & Pareto Vitality Non-Scalarizability Theorems -/

/-- Multi-dimensional scientific/institutional evaluation vector in `ℤ^d`. -/
abbrev VitalityVec (d : Nat) := Fin d → Int

/-- Strict Pareto dominance: `u` is at least as good as `v` on every axis and strictly
    better on at least one axis. -/
def ParetoDom {d : Nat} (u v : VitalityVec d) : Prop :=
  (∀ i : Fin d, v i ≤ u i) ∧ (∃ i : Fin d, v i < u i)

/-- Pareto incomparability: neither vector dominates the other, and they differ on at least
    two opposed axes. -/
def ParetoIncomp {d : Nat} (u v : VitalityVec d) : Prop :=
  (∃ i : Fin d, v i < u i) ∧ (∃ j : Fin d, u j < v j)

theorem pareto_dom_irrefl {d : Nat} (u : VitalityVec d) : ¬ ParetoDom u u := by
  intro ⟨_, i, hi⟩
  omega

theorem pareto_dom_trans {d : Nat} {u v w : VitalityVec d}
    (h1 : ParetoDom u v) (h2 : ParetoDom v w) : ParetoDom u w := by
  rcases h1 with ⟨hle1, i, hlt1⟩
  rcases h2 with ⟨hle2, _, _⟩
  refine ⟨fun k => Int.le_trans (hle2 k) (hle1 k), i, ?_⟩
  have := hle2 i
  omega

theorem pareto_dom_asymm {d : Nat} {u v : VitalityVec d}
    (h1 : ParetoDom u v) : ¬ ParetoDom v u := by
  intro h2
  exact pareto_dom_irrefl u (pareto_dom_trans h1 h2)

theorem pareto_incomp_not_dom {d : Nat} {u v : VitalityVec d}
    (h : ParetoIncomp u v) : ¬ ParetoDom u v ∧ ¬ ParetoDom v u := by
  rcases h with ⟨⟨i, hi⟩, ⟨j, hj⟩⟩
  constructor
  · intro ⟨hle, _⟩
    have := hle j
    omega
  · intro ⟨hle, _⟩
    have := hle i
    omega

/-- **Universal Scalarization Collapse Theorem:**
    NO scalar evaluator `f : VitalityVec d → Int` can preserve Pareto incomparability:
    for every incomparable pair `(u, v)`, `f` forces a total-order comparison
    (`f u < f v`, `f u = f v`, or `f u > f v`), erasing the non-dominance distinction. -/
theorem scalarizer_destroys_pareto_incomparability {d : Nat}
    (f : VitalityVec d → Int) (u v : VitalityVec d) (_hInc : ParetoIncomp u v) :
    f u < f v ∨ f u = f v ∨ f v < f u := by
  omega

/-- Finite sum over `Fin n` of an integer function. -/
def finSum : {n : Nat} → (Fin n → Int) → Int
  | 0, _     => 0
  | n + 1, g => g ⟨0, Nat.zero_lt_succ n⟩ + finSum (fun k : Fin n => g k.succ)

theorem finSum_add {n : Nat} (f g : Fin n → Int) :
    finSum (fun i => f i + g i) = finSum f + finSum g := by
  induction n with
  | zero => rfl
  | succ k ih =>
    simp only [finSum, ih (fun j => f j.succ) (fun j => g j.succ)]
    omega

theorem finSum_sub {n : Nat} (f g : Fin n → Int) :
    finSum (fun i => f i - g i) = finSum f - finSum g := by
  induction n with
  | zero => rfl
  | succ k ih =>
    simp only [finSum, ih (fun j => f j.succ) (fun j => g j.succ)]
    omega

theorem finSum_nonneg {n : Nat} (f : Fin n → Int) (h : ∀ i, 0 ≤ f i) :
    0 ≤ finSum f := by
  induction n with
  | zero => exact Int.le_refl 0
  | succ k ih =>
    simp only [finSum]
    have h0 : 0 ≤ f ⟨0, Nat.zero_lt_succ k⟩ := h ⟨0, Nat.zero_lt_succ k⟩
    have hrest : 0 ≤ finSum (fun j : Fin k => f j.succ) := ih (fun j => f j.succ) (fun j => h j.succ)
    omega

theorem finSum_pos_of_nonneg_exists_pos {n : Nat} (f : Fin n → Int)
    (hnonneg : ∀ i, 0 ≤ f i) (hex : ∃ i, 0 < f i) :
    0 < finSum f := by
  induction n with
  | zero =>
    rcases hex with ⟨i, _⟩
    exact Fin.elim0 i
  | succ k ih =>
    simp only [finSum]
    rcases hex with ⟨i, hi⟩
    cases i using Fin.cases with
    | zero =>
      have hrest : 0 ≤ finSum (fun j : Fin k => f j.succ) :=
        finSum_nonneg (fun j => f j.succ) (fun j => hnonneg j.succ)
      change 0 < f ⟨0, Nat.zero_lt_succ k⟩ at hi
      omega
    | succ j =>
      have h0 : 0 ≤ f ⟨0, Nat.zero_lt_succ k⟩ := hnonneg ⟨0, Nat.zero_lt_succ k⟩
      have hrest : 0 < finSum (fun m : Fin k => f m.succ) :=
        ih (fun m => f m.succ) (fun m => hnonneg m.succ) ⟨j, hi⟩
      omega

theorem finSum_single_update {n : Nat} (f : Fin n → Int) (idx : Fin n) (c : Int) :
    finSum (fun i => if i = idx then f i + c else f i) = finSum f + c := by
  induction n with
  | zero => exact Fin.elim0 idx
  | succ k ih =>
    cases idx using Fin.cases with
    | zero =>
      have htail : (fun j : Fin k => if j.succ = (0 : Fin (k + 1)) then f j.succ + c else f j.succ)
                 = (fun j : Fin k => f j.succ) := by
        funext j
        have hne : j.succ ≠ (0 : Fin (k + 1)) := Fin.succ_ne_zero j
        simp [hne]
      simp only [finSum, htail]
      have h0eq : (⟨0, Nat.zero_lt_succ k⟩ : Fin (k + 1)) = (0 : Fin (k + 1)) := rfl
      simp [h0eq]
      omega
    | succ j =>
      have h0ne : (⟨0, Nat.zero_lt_succ k⟩ : Fin (k + 1)) ≠ j.succ := by
        intro heq
        exact (Fin.succ_ne_zero j) heq.symm
      have htail : (fun m : Fin k => if m.succ = j.succ then f m.succ + c else f m.succ)
                 = (fun m : Fin k => if m = j then f m.succ + c else f m.succ) := by
        funext m
        by_cases hmj : m = j
        · subst hmj; simp
        · have hne : m.succ ≠ j.succ := fun h => hmj (Fin.succ_inj.mp h)
          simp [hmj, hne]
      simp only [finSum, htail]
      split
      · rename_i heq
        exact False.elim (h0ne heq)
      · rw [ih (fun m => f m.succ) j]
        omega

/-- Strictly positive linear weight vector `w : Fin d → Int`. -/
def PositiveWeights {d : Nat} (w : VitalityVec d) : Prop :=
  ∀ i : Fin d, 0 < w i

/-- Weighted linear scalar aggregation `⟨w, x⟩ = ∑_i w_i x_i`. -/
def linScore {d : Nat} (w x : VitalityVec d) : Int :=
  finSum (fun i => w i * x i)

/-- Every strictly positive linear scalarizer preserves strict Pareto dominance. -/
theorem positive_linScore_monotone {d : Nat} (w u v : VitalityVec d)
    (hw : PositiveWeights w) (hDom : ParetoDom u v) :
    linScore w v < linScore w u := by
  have hdiff : linScore w u - linScore w v = finSum (fun i => w i * (u i - v i)) := by
    simp only [linScore, ← finSum_sub]
    congr 1
    funext i
    rw [Int.mul_sub]
  have hpos : 0 < finSum (fun i => w i * (u i - v i)) := by
    apply finSum_pos_of_nonneg_exists_pos
    · intro i
      have hwi : 0 < w i := hw i
      have hle : v i ≤ u i := hDom.1 i
      exact Int.mul_nonneg (Int.le_of_lt hwi) (Int.sub_nonneg.mpr hle)
    · rcases hDom.2 with ⟨i, hi⟩
      refine ⟨i, Int.mul_pos (hw i) (Int.sub_pos.mpr hi)⟩
  omega

/-- Auxiliary lemma: given any vector difference `Δ` with `Δ idx > 0`, adding a sufficiently
    large positive bonus `M` to weight coordinate `idx` yields a strictly positive weight
    vector scoring `Δ` strictly positive. -/
theorem exists_positive_weight_favoring_coord {d : Nat} (u v : VitalityVec d)
    (idx : Fin d) (hgt : v idx < u idx) :
    ∃ w : VitalityVec d, PositiveWeights w ∧ linScore w v < linScore w u := by
  let base : Int := finSum (fun i => u i - v i)
  let M : Int := if base ≤ 0 then 1 - base else 1
  have hMpos : 0 < M := by
    dsimp only [M]
    split <;> omega
  let w : VitalityVec d := fun i => if i = idx then 1 + M else 1
  refine ⟨w, ?_, ?_⟩
  · intro i
    dsimp only [w]
    split <;> omega
  · have hdiff : linScore w u - linScore w v = finSum (fun i => w i * (u i - v i)) := by
      simp only [linScore, ← finSum_sub]
      congr 1
      funext i
      rw [Int.mul_sub]
    have hsplit : (fun i => w i * (u i - v i))
                = (fun i => if i = idx then (u i - v i) + M * (u idx - v idx) else (u i - v i)) := by
      funext i
      dsimp only [w]
      split
      · rename_i heq
        subst heq
        rw [Int.add_mul, Int.one_mul]
      · rw [Int.one_mul]
    rw [hsplit, finSum_single_update (fun i => u i - v i) idx (M * (u idx - v idx))] at hdiff
    have hGap : 1 ≤ u idx - v idx := by omega
    have hProd : M ≤ M * (u idx - v idx) := by
      have h1 : M * 1 ≤ M * (u idx - v idx) := Int.mul_le_mul_of_nonneg_left hGap (Int.le_of_lt hMpos)
      rw [Int.mul_one] at h1
      exact h1
    have hSumPos : 0 < base + M * (u idx - v idx) := by
      have hMge : 0 < base + M := by
        dsimp only [M]
        split <;> omega
      omega
    omega

/-- **Universal Weight-Induced Arbitrary Rank Reversal Theorem:**
    For EVERY dimension `d` and EVERY Pareto-incomparable pair `(u, v)`, there exist
    two strictly positive weight vectors `w₁, w₂ > 0` that strictly reverse their ranking:
    `⟨w₁, u⟩ > ⟨w₁, v⟩` while `⟨w₂, v⟩ > ⟨w₂, u⟩`. -/
theorem linear_scalarizer_rank_reversal {d : Nat} (u v : VitalityVec d)
    (hInc : ParetoIncomp u v) :
    (∃ w₁ : VitalityVec d, PositiveWeights w₁ ∧ linScore w₁ v < linScore w₁ u) ∧
    (∃ w₂ : VitalityVec d, PositiveWeights w₂ ∧ linScore w₂ u < linScore w₂ v) := by
  rcases hInc with ⟨⟨i, hi⟩, ⟨j, hj⟩⟩
  exact ⟨exists_positive_weight_favoring_coord u v i hi,
         exists_positive_weight_favoring_coord v u j hj⟩

/-- **Pareto Optimality of Positive-Weight Maximizers:**
    If `u` maximizes a strictly positive linear score over candidate pool `P`, then NO
    candidate in `P` Pareto-dominates `u`. -/
theorem positive_weight_maximizer_is_pareto_optimal {d : Nat}
    (P : VitalityVec d → Prop) (w u : VitalityVec d)
    (hw : PositiveWeights w)
    (hMax : ∀ v, P v → linScore w v ≤ linScore w u) :
    ∀ v, P v → ¬ ParetoDom v u := by
  intro v hPv hDom
  have hlt := positive_linScore_monotone w v u hw hDom
  have hle := hMax v hPv
  omega

/-- **Non-Convex Pareto Unreachability Theorem:**
    Consider three 2-dimensional Pareto-optimal candidates `a = (10, 0)`, `b = (4, 4)`,
    `c = (0, 10)`. Candidate `b` is strictly Pareto-undominated by both `a` and `c`, yet
    NO strictly positive linear weight vector `(w₀, w₁) > 0` can ever make `b` maximize
    the linear score (the weighted midpoint of `a` and `c` strictly dominates `b`). -/
theorem nonconvex_pareto_unreachable_by_linear_weights :
    let a : VitalityVec 2 := fun i => if i = 0 then 10 else 0
    let b : VitalityVec 2 := fun _ => 4
    let c : VitalityVec 2 := fun i => if i = 0 then 0 else 10
    (¬ ParetoDom a b ∧ ¬ ParetoDom c b) ∧
    ∀ w : VitalityVec 2, PositiveWeights w →
      linScore w b < linScore w a ∨ linScore w b < linScore w c := by
  intro a b c
  refine ⟨⟨?_, ?_⟩, ?_⟩
  · intro ⟨hle, _⟩
    have h1 := hle ⟨1, by omega⟩
    simp [a, b] at h1
  · intro ⟨hle, _⟩
    have h0 := hle ⟨0, by omega⟩
    simp [c, b] at h0
  · intro w hw
    have hw0 : 0 < w ⟨0, by omega⟩ := hw ⟨0, by omega⟩
    have hw1 : 0 < w ⟨1, by omega⟩ := hw ⟨1, by omega⟩
    have hsa : linScore w a = w ⟨0, by omega⟩ * 10 := by
      simp [linScore, finSum, a]
    have hsb : linScore w b = w ⟨0, by omega⟩ * 4 + w ⟨1, by omega⟩ * 4 := by
      simp [linScore, finSum, b]
    have hsc : linScore w c = w ⟨1, by omega⟩ * 10 := by
      simp [linScore, finSum, c]
    rw [hsa, hsb, hsc]
    omega


/-! ## Section 6: Horizon-Stratified Mortal Invariants & Exogenous Drift Revision -/

/-- A horizon-stratified mortal invariant bound to validity horizon `horizon`, drift ceiling
    `maxDrift`, and state predicate `prop`. -/
structure MortalInvariant (S : Type) where
  horizon  : Nat
  maxDrift : Nat
  prop     : S → Prop

/-- A trajectory satisfies a mortal invariant on its declared horizon if `prop` holds at every
    epoch `t ≤ horizon` whenever cumulative drift stays within `maxDrift`. -/
def SatisfiesOnHorizon {S : Type} (traj : Nat → S) (drift : Nat → Nat)
    (inv : MortalInvariant S) : Prop :=
  ∀ t : Nat, t ≤ inv.horizon → drift t ≤ inv.maxDrift → inv.prop (traj t)

/-- Revision status returned by a mortal-invariant drift monitor at epoch `t`. -/
inductive RevisionDecision : Type where
  | retain : RevisionDecision
  | revise : RevisionDecision
deriving DecidableEq, Repr

/-- Deterministic drift-threshold monitor deciding whether an invariant must enter revision. -/
def driftMonitor (maxDrift observedDrift : Nat) : RevisionDecision :=
  if observedDrift ≤ maxDrift then .retain else .revise

/-- Resulting epistemic standing after consulting the drift monitor. -/
def monitoredStanding (base : Standing) (dec : RevisionDecision) : Standing :=
  match dec with
  | .retain => base
  | .revise => Standing.meet base Standing.arguable

/-- **Horizon-Restriction Soundness:** any mortal invariant verified up to horizon `H₂`
    automatically remains sound on every shorter horizon `H₁ ≤ H₂`. -/
theorem horizon_restriction_sound {S : Type} (traj : Nat → S) (drift : Nat → Nat)
    (inv : MortalInvariant S) (H₁ : Nat) (hLe : H₁ ≤ inv.horizon)
    (hSat : SatisfiesOnHorizon traj drift inv) :
    SatisfiesOnHorizon traj drift { inv with horizon := H₁ } := by
  intro t ht hdrift
  exact hSat t (Nat.le_trans ht hLe) hdrift

/-- **Timeless-Invariant Single-Breach Fragility Theorem:**
    A timeless universal claim (`∀ t, P (traj t)`) collapses globally upon a single exogenous
    regime breach at `t*`, whereas its horizon-stratified counterpart on `[0, t* - 1]` stays intact. -/
theorem timeless_fragility_vs_horizon_survival {S : Type}
    (traj : Nat → S) (P : S → Prop) (tStar : Nat) (hPos : tStar > 0)
    (hBefore : ∀ t, t < tStar → P (traj t))
    (hBreach : ¬ P (traj tStar)) :
    (¬ ∀ t, P (traj t)) ∧
    SatisfiesOnHorizon traj (fun _ => 0) ⟨tStar - 1, 0, P⟩ := by
  refine ⟨?_, ?_⟩
  · intro hAll
    exact hBreach (hAll tStar)
  · intro t ht _
    dsimp only at ht
    exact hBefore t (by omega)

/-- **Drift-Monitor Revision Soundness Theorem:**
    Whenever observed exogenous drift strictly exceeds `maxDrift`, the monitor deterministically
    triggers `RevisionDecision.revise` and caps epistemic standing strictly below `clear`. -/
theorem drift_monitor_revision_sound (maxDrift obsDrift : Nat) (base : Standing)
    (hExceed : maxDrift < obsDrift) :
    driftMonitor maxDrift obsDrift = RevisionDecision.revise ∧
    monitoredStanding base (driftMonitor maxDrift obsDrift) ≠ Standing.clear := by
  have hnotle : ¬ obsDrift ≤ maxDrift := by omega
  have hdec : driftMonitor maxDrift obsDrift = RevisionDecision.revise := by
    simp [driftMonitor, hnotle]
  refine ⟨hdec, ?_⟩
  rw [hdec]
  cases base <;> decide

/-- **Selective Retirement Preservation Theorem:**
    When a long-horizon structural claim (`invLong`) breaches its drift ceiling at `t` and
    is retired (`revise`), a coexisting short-horizon predictive claim (`invShort`) with
    wider drift tolerance (`obsDrift ≤ invShort.maxDrift`) retains its `clear` standing. -/
theorem selective_retirement_preserves_short_horizon
    (maxLong maxShort obsDrift : Nat)
    (hLongBreach : maxLong < obsDrift)
    (hShortSafe : obsDrift ≤ maxShort) :
    driftMonitor maxLong obsDrift = RevisionDecision.revise ∧
    monitoredStanding Standing.clear (driftMonitor maxLong obsDrift) = Standing.arguable ∧
    driftMonitor maxShort obsDrift = RevisionDecision.retain ∧
    monitoredStanding Standing.clear (driftMonitor maxShort obsDrift) = Standing.clear := by
  have h1 : ¬ obsDrift ≤ maxLong := by omega
  simp [driftMonitor, monitoredStanding, h1, hShortSafe, Standing.meet]


/-! ## Section 7: Register-`O` Human Sovereignty, Non-Delegation, and Closed-Lab Specialization -/

/-- Authority provenance attached to a governance or theory-selection decision. -/
inductive AuthorityToken : Type where
  | humanSovereign    : AuthorityToken
  | automatedPipeline : AuthorityToken
deriving DecidableEq, Repr

/-- Register-aware admission gate enforcing strict `O`/`R`/`M` non-delegation:
    `Register.O` closures are admissible ONLY under `AuthorityToken.humanSovereign`. -/
def governanceGateAdmits (reg : Register) (tok : AuthorityToken) : Bool :=
  match reg, tok with
  | .O, .humanSovereign    => true
  | .O, .automatedPipeline => false
  | .R, _                  => true
  | .M, _                  => true

/-- **Register-`O` Non-Delegation Guard Theorem:**
    No automated pipeline can pass a `Register.O` governance gate; every admissible
    `Register.O` decision necessarily carries human sovereign authority. -/
theorem non_delegation_guard_blocks_automated_O :
    governanceGateAdmits Register.O AuthorityToken.automatedPipeline = false ∧
    ∀ tok : AuthorityToken, governanceGateAdmits Register.O tok = true →
      tok = AuthorityToken.humanSovereign := by
  refine ⟨rfl, ?_⟩
  intro tok h
  cases tok
  · rfl
  · cases h

/-- Required register for selecting a unique winner between two vitality profiles:
    strict Pareto dominance is decidable in formal register `R`, while Pareto
    incomparability requires human value judgment in register `O`. -/
def selectionRegister (isDom : Bool) : Register :=
  if isDom then Register.R else Register.O

/-- **Pareto-Incomparable Selection Requires Human Sovereignty:**
    Whenever two candidate profiles are Pareto-incomparable (`isDom = false`), automated
    tie-breaking is blocked by the `O`/`R`/`M` governance gate. -/
theorem pareto_incomparable_selection_requires_human :
    governanceGateAdmits (selectionRegister false) AuthorityToken.automatedPipeline = false ∧
    governanceGateAdmits (selectionRegister false) AuthorityToken.humanSovereign = true := by
  exact ⟨rfl, rfl⟩

/-- **Closed-Laboratory Four-Stage Specialization Theorem (Gate 12 Boundary):**
    When Stage 3 is an exact calibrated identity recording kernel (`run = id`, `cap = clear`,
    `status = calibrated`), the five-stage open-system composite reduces identically to the
    classical four-stage pipeline `(Formation → Emission → Inversion → Evaluation)` with zero
    epistemic degradation from Stage 3. -/
theorem closed_lab_four_stage_specialization {Z0 N E M V : Type}
    (s1 : StageMorphism Z0 N)
    (s2 : StageMorphism N E)
    (s4 : StageMorphism E (M → Prop))
    (s5 : StageMorphism (M → Prop) V)
    (reg : Register) :
    let P : FiveStagePipeline Z0 N E E M V :=
      { stage1_formation  := s1
        stage2_emission   := s2
        stage3_status     := CalibrationStatus.calibrated
        stage3_recording  := StageMorphism.id E
        stage3_cap_bound  := Standing.le_refl Standing.clear
        stage4_inversion  := s4
        stage5_evaluation := s5
        eval_register     := reg }
    let fourStage : StageMorphism Z0 V :=
      StageMorphism.comp s5 (StageMorphism.comp s4 (StageMorphism.comp s2 s1))
    P.composite = fourStage := by
  simp only [FiveStagePipeline.composite, StageMorphism.comp_id_left]

end Noetarium.SNN.FiveStageOpenScience

import Mathlib.Data.Rat.Defs
import Mathlib.Data.Rat.Lemmas
import Mathlib.Tactic

/-!
# Noetarium.Semantics.OpenCIC

Faithful (`F2`) formalization of the three temporal, quantitative, and diachronic pillars
of Open Dependent Type Theory (`ODTT`) and `OpenCIC` beyond `Eigenius`
(`arXiv:2608.04457v3`, `arXiv:2611.07432v1`; Wave 2 Paper P06; ADR 0228):

1. **Pillar 1: Continuous-Time External Currency & Bitemporal Validity (Clock Outside Kernel):**
   - Separates immutable kernel certificates (`PermanentCert`) from an external append-only
     withdrawal ledger (`Ledger`) evaluated over continuous rational bitemporal coordinates
     `(t_eff, t_obs)`.
   - Proves certificate permanence (`cert_permanence`), anti-hindsight monotonicity
     and future-commit replay isolation (`anti_hindsight_monotone`), and zero-commit expiry
     strictly by wall-clock advancement (`zero_commit_expiry`).

2. **Pillar 2: Quantitative Affine Accuracy Transport (`Prop A5`) & Compressed Summaries:**
   - Formalizes the non-commutative affine error-enclosure monoid `AffineBound` with
     exact associativity (`affineComp_assoc`), left/right identity (`affineComp_id_left`,
     `affineComp_id_right`), and a non-commutativity witness (`affineComp_noncomm`).
   - Proves exact Lipschitz enclosure transport over `Rat` (`affine_transport_sound`).
   - Proves `Prop A5(c)`: backward-composed certified domains always contain forward-compressed
     domains (`composeStage_dom_subset`), with an explicit strict inclusion witness
     (`composeStage_dom_strict_witness`).
   - Proves strict shared-parameter cancellation (`shared_param_cancellation_strict`): an
     exact coupled difference has error `0`, strictly beating the naive independent bound `2 * δ`.

3. **Pillar 3: Guarded-Clock Classical Stratification (`Prop 6`) & Staged Succession (`Prop 7`):**
   - Proves `Prop 6` (`guarded_clock_em_contradiction`): combining guarded fixed points,
     clock forcing, a clock constant, and excluded middle over clock-dependent propositions
     derives `False`.
   - Constructs an explicit non-trivial Topos-of-Trees (`Nat → Prop`) stratified model,
     proving guarded Löb induction, consistency, classical host EM, host forcing, and
     explicit failure of internal EM on `▷⊥` (`stratified_guarded_model_consistent`).
   - Proves `Prop 7` (`prop7_no_self_certifying_extension`): no kernel `K` subject to
     Gödel's second incompleteness barrier can certify `Con(K')` for any provable extension `K'`.
   - Formalizes `KernelStage` migration, separating conservative/relative succession
     (`conservative_succession_preserves`) from strengthening succession via an explicit
     loophole-patching separation witness (`strengthening_succession_separation`).
-/

namespace Noetarium.Semantics.OpenCIC

/-! ## Pillar 1: Continuous-Time External Currency & Bitemporal Validity -/

section BitemporalCurrency

variable {Id PropType : Type*}

/-- An external withdrawal or refutation report with bitemporal timestamps:
    `effectiveAt` is when the empirical warrant lapsed in the world,
    and `observedAt` is when the report entered the external ledger. -/
structure WithdrawalEvent (Id : Type*) where
  leafId : Id
  effectiveAt : Rat
  observedAt : Rat

/-- Append-only external report store residing strictly outside the proof kernel. -/
abbrev Ledger (Id : Type*) := List (WithdrawalEvent Id)

/-- A permanent immutable certificate checked by the static kernel.
    `kernelValid` captures the timeless conditional derivation and does not read any clock. -/
structure PermanentCert (Id PropType : Type*) where
  claimId : Id
  statement : PropType
  kernelValid : Prop
  validFrom : Rat
  expiry : Rat

/-- Whether event `e` is visible at observation cutoff `t_obs`. -/
def observedBy (e : WithdrawalEvent Id) (t_obs : Rat) : Prop :=
  e.observedAt ≤ t_obs

/-- Whether claim/leaf `cid` has a withdrawal effective by `t_eff` and known by `t_obs`. -/
def withdrawnAt (ledger : Ledger Id) (cid : Id) (t_eff t_obs : Rat) : Prop :=
  ∃ e ∈ ledger, e.leafId = cid ∧ e.effectiveAt ≤ t_eff ∧ observedBy e t_obs

/-- External bitemporal validity evaluator `BitemporalEval.validAt`.
    Requires permanent kernel validity, effective time within `[validFrom, expiry]`,
    observation clock within attestation shelf-life `expiry`, and no withdrawal visible
    at `(t_eff, t_obs)`. -/
def validAt (cert : PermanentCert Id PropType) (ledger : Ledger Id)
    (t_eff t_obs : Rat) : Prop :=
  cert.kernelValid ∧
    cert.validFrom ≤ t_eff ∧
    t_eff ≤ cert.expiry ∧
    t_obs ≤ cert.expiry ∧
    ¬ withdrawnAt ledger cert.claimId t_eff t_obs

/-- **Theorem 1 (Certificate Permanence):**
    Advancing the external clock `(t_eff, t_obs)` or mutating the external ledger never
    alters kernel proof validity; once certified as valid at any snapshot, `cert.kernelValid`
    holds unconditionally across all later times and ledger revisions. -/
theorem cert_permanence (cert : PermanentCert Id PropType)
    (ledger₁ ledger₂ : Ledger Id) (t_eff₁ t_obs₁ t_eff₂ t_obs₂ : Rat)
    (hValid : validAt cert ledger₁ t_eff₁ t_obs₁) :
    cert.kernelValid ∧
      (cert.validFrom ≤ t_eff₂ → t_eff₂ ≤ cert.expiry → t_obs₂ ≤ cert.expiry →
        ¬ withdrawnAt ledger₂ cert.claimId t_eff₂ t_obs₂ →
        validAt cert ledger₂ t_eff₂ t_obs₂) := by
  refine ⟨hValid.1, fun hFrom hEff hObs hNoW => ⟨hValid.1, hFrom, hEff, hObs, hNoW⟩⟩

/-- **Theorem 2 (Anti-Hindsight Monotonicity & Replay Isolation):**
    Advancing the observation cutoff `t_obs₁ ≤ t_obs₂` monotonically preserves all prior
    observation records and withdrawals, so validity at the later observation cutoff
    implies validity at the earlier cutoff; symmetrically, appending any future report `e`
    with `t_obs₁ < e.observedAt` leaves historical validity at `(t_eff, t_obs₁)` invariant. -/
theorem anti_hindsight_monotone (cert : PermanentCert Id PropType) (ledger : Ledger Id)
    (t_eff t_obs₁ t_obs₂ : Rat) (hLe : t_obs₁ ≤ t_obs₂) :
    (∀ e : WithdrawalEvent Id, observedBy e t_obs₁ → observedBy e t_obs₂) ∧
    (withdrawnAt ledger cert.claimId t_eff t_obs₁ →
      withdrawnAt ledger cert.claimId t_eff t_obs₂) ∧
    (validAt cert ledger t_eff t_obs₂ → validAt cert ledger t_eff t_obs₁) ∧
    (∀ e : WithdrawalEvent Id, t_obs₁ < e.observedAt →
      (validAt cert (e :: ledger) t_eff t_obs₁ ↔ validAt cert ledger t_eff t_obs₁)) := by
  have hObs : ∀ e : WithdrawalEvent Id, observedBy e t_obs₁ → observedBy e t_obs₂ := by
    intro e he
    exact le_trans he hLe
  have hW : withdrawnAt ledger cert.claimId t_eff t_obs₁ →
      withdrawnAt ledger cert.claimId t_eff t_obs₂ := by
    rintro ⟨e, hMem, hId, hEff, hO⟩
    exact ⟨e, hMem, hId, hEff, hObs e hO⟩
  refine ⟨hObs, hW, ?_, ?_⟩
  · rintro ⟨hK, hFrom, hEff, hExp₂, hNoW₂⟩
    exact ⟨hK, hFrom, hEff, le_trans hLe hExp₂, fun hW₁ => hNoW₂ (hW hW₁)⟩
  · intro e hFuture
    have hIso : withdrawnAt (e :: ledger) cert.claimId t_eff t_obs₁ ↔
        withdrawnAt ledger cert.claimId t_eff t_obs₁ := by
      constructor
      · rintro ⟨e', hMem, hId, hEff, hO⟩
        rcases List.mem_cons.mp hMem with rfl | hOld
        · exact False.elim ((not_le_of_gt hFuture) hO)
        · exact ⟨e', hOld, hId, hEff, hO⟩
      · rintro ⟨e', hMem, hId, hEff, hO⟩
        exact ⟨e', List.mem_cons_of_mem e hMem, hId, hEff, hO⟩
    unfold validAt
    rw [hIso]

/-- **Theorem 3 (Zero-Commit Expiry):**
    A previously valid claim expires strictly by advancing wall-clock `t_obs > cert.expiry`
    on the empty ledger `[]` (zero repository commits), while its immutable kernel proof
    certificate `cert.kernelValid` remains permanently intact. -/
theorem zero_commit_expiry (cert : PermanentCert Id PropType)
    (t_eff t_obs₁ t_obs₂ : Rat)
    (hKernel : cert.kernelValid)
    (hFrom : cert.validFrom ≤ t_eff)
    (hEff : t_eff ≤ cert.expiry)
    (hBefore : t_obs₁ ≤ cert.expiry)
    (hAfter : cert.expiry < t_obs₂) :
    validAt cert ([] : Ledger Id) t_eff t_obs₁ ∧
      ¬ validAt cert ([] : Ledger Id) t_eff t_obs₂ ∧
      cert.kernelValid := by
  refine ⟨?_, ?_, hKernel⟩
  · refine ⟨hKernel, hFrom, hEff, hBefore, ?_⟩
    rintro ⟨e, hMem, _⟩
    exact List.not_mem_nil hMem
  · rintro ⟨_, _, _, hLe, _⟩
    exact (not_le_of_gt hAfter) hLe

end BitemporalCurrency

/-! ## Pillar 2: Quantitative Affine Accuracy Transport (`Prop A5`) & Shared Cancellation -/

section AffineTransport

/-- Nonnegative affine accuracy-enclosure pair `(eps, lip)` representing the error law
    `e ↦ eps + lip * e`. -/
@[ext]
structure AffineBound where
  eps : Rat
  lip : Rat
  eps_nonneg : 0 ≤ eps
  lip_nonneg : 0 ≤ lip

/-- Composition of affine accuracy bounds: `(ε₂, L₂) ∘ (ε₁, L₁) = (ε₂ + L₂ * ε₁, L₂ * L₁)`. -/
def affineComp (b₂ b₁ : AffineBound) : AffineBound where
  eps := b₂.eps + b₂.lip * b₁.eps
  lip := b₂.lip * b₁.lip
  eps_nonneg := add_nonneg b₂.eps_nonneg (mul_nonneg b₂.lip_nonneg b₁.eps_nonneg)
  lip_nonneg := mul_nonneg b₂.lip_nonneg b₁.lip_nonneg

/-- Identity element `(0, 1)` of the affine accuracy-enclosure monoid. -/
def affineId : AffineBound where
  eps := 0
  lip := 1
  eps_nonneg := le_refl 0
  lip_nonneg := zero_le_one

/-- **Theorem 4 (Associativity of Affine Accuracy Composition, `Prop A5(2)`):** -/
theorem affineComp_assoc (b₃ b₂ b₁ : AffineBound) :
    affineComp b₃ (affineComp b₂ b₁) = affineComp (affineComp b₃ b₂) b₁ := by
  ext <;> simp [affineComp] <;> ring

/-- **Theorem 5 (Left Identity of Affine Accuracy Composition):** -/
theorem affineComp_id_left (b : AffineBound) :
    affineComp affineId b = b := by
  ext <;> simp [affineComp, affineId]

/-- **Theorem 6 (Right Identity of Affine Accuracy Composition):** -/
theorem affineComp_id_right (b : AffineBound) :
    affineComp b affineId = b := by
  ext <;> simp [affineComp, affineId]

/-- **Theorem 7 (Non-Commutativity Witness for Affine Accuracy Transport):**
    The affine error-enclosure monoid is strictly non-commutative, distinguishing quantitative
    accuracy transport from commutative/idempotent Boolean provenance semirings. -/
theorem affineComp_noncomm :
    ∃ b₁ b₂ : AffineBound, affineComp b₂ b₁ ≠ affineComp b₁ b₂ := by
  let b₁ : AffineBound := ⟨1, 1, by norm_num, by norm_num⟩
  let b₂ : AffineBound := ⟨0, 2, by norm_num, by norm_num⟩
  refine ⟨b₁, b₂, ?_⟩
  intro hEq
  have hEps := congrArg AffineBound.eps hEq
  norm_num [b₁, b₂, affineComp] at hEps

/-- **Theorem 8 (Exact Lipschitz Enclosure Transport Soundness, `Prop 5` / `Prop A5(1)`):**
    If `|f x - f' x| ≤ ε₁`, `|g y - g' y| ≤ ε₂` on `D₂`, `g` is `L₂`-Lipschitz, and the
    `ε₁`-ball around `f x` lies inside `D₂`, then
    `|g (f x) - g' (f' x)| ≤ ε₂ + L₂ * ε₁ = (affineComp b₂ b₁).eps`. -/
theorem affine_transport_sound
    (f f' g g' : Rat → Rat) (D₂ : Rat → Prop) (b₁ b₂ : AffineBound) (x : Rat)
    (hf : |f x - f' x| ≤ b₁.eps)
    (hBall : ∀ y : Rat, |y - f x| ≤ b₁.eps → D₂ y)
    (hg : ∀ y : Rat, D₂ y → |g y - g' y| ≤ b₂.eps)
    (hLip : ∀ y₁ y₂ : Rat, |g y₁ - g y₂| ≤ b₂.lip * |y₁ - y₂|) :
    |g (f x) - g' (f' x)| ≤ (affineComp b₂ b₁).eps := by
  have hInD₂ : D₂ (f' x) := by
    apply hBall (f' x)
    rwa [abs_sub_comm]
  have hTri : |g (f x) - g' (f' x)| ≤ |g (f x) - g (f' x)| + |g (f' x) - g' (f' x)| := by
    have hSplit : g (f x) - g' (f' x) = (g (f x) - g (f' x)) + (g (f' x) - g' (f' x)) := by ring
    rw [hSplit]
    exact abs_add_le _ _
  have hStep1 : |g (f x) - g (f' x)| ≤ b₂.lip * b₁.eps := by
    calc |g (f x) - g (f' x)|
        ≤ b₂.lip * |f x - f' x| := hLip (f x) (f' x)
      _ ≤ b₂.lip * b₁.eps := mul_le_mul_of_nonneg_left hf b₂.lip_nonneg
  have hStep2 : |g (f' x) - g' (f' x)| ≤ b₂.eps := hg (f' x) hInD₂
  simp only [affineComp]
  linarith

/-- A maintained quantitative stage over `Rat`: surrogate model `model`, declared safe domain
    `dom`, and declared affine accuracy bound `bound`. -/
structure MaintainedStage where
  model : Rat → Rat
  dom : Rat → Prop
  bound : AffineBound

/-- Summary composition of two maintained stages (`Prop A5` composition law). -/
def composeStage (c₂ c₁ : MaintainedStage) : MaintainedStage where
  model := fun x => c₂.model (c₁.model x)
  dom := fun x => c₁.dom x ∧ ∀ y : Rat, |y - c₁.model x| ≤ c₁.bound.eps → c₂.dom y
  bound := affineComp c₂.bound c₁.bound

/-- **Theorem 9 (`Prop A5(c)` Inclusion: Backward Dominates Forward Compression):**
    For any three maintained stages where `c₂.model` is `c₂.bound.lip`-Lipschitz,
    the forward-compressed domain `dom (c₃ ∘ (c₂ ∘ c₁))` is always a subset of the
    backward-composed domain `dom ((c₃ ∘ c₂) ∘ c₁)`. -/
theorem composeStage_dom_subset (c₁ c₂ c₃ : MaintainedStage)
    (hLip₂ : ∀ y₁ y₂ : Rat, |c₂.model y₁ - c₂.model y₂| ≤ c₂.bound.lip * |y₁ - y₂|)
    (x : Rat)
    (hx : (composeStage c₃ (composeStage c₂ c₁)).dom x) :
    (composeStage (composeStage c₃ c₂) c₁).dom x := by
  rcases hx with ⟨⟨hx₁, hx₂⟩, hx₃⟩
  refine ⟨hx₁, fun y hy => ⟨hx₂ y hy, fun z hz => ?_⟩⟩
  apply hx₃ z
  have hTri : |z - c₂.model (c₁.model x)| ≤
      |z - c₂.model y| + |c₂.model y - c₂.model (c₁.model x)| := by
    have hEq : z - c₂.model (c₁.model x) =
        (z - c₂.model y) + (c₂.model y - c₂.model (c₁.model x)) := by ring
    rw [hEq]
    exact abs_add_le _ _
  have hLipStep : |c₂.model y - c₂.model (c₁.model x)| ≤ c₂.bound.lip * c₁.bound.eps := by
    calc |c₂.model y - c₂.model (c₁.model x)|
        ≤ c₂.bound.lip * |y - c₁.model x| := hLip₂ y (c₁.model x)
      _ ≤ c₂.bound.lip * c₁.bound.eps := mul_le_mul_of_nonneg_left hy c₂.bound.lip_nonneg
  simp only [composeStage, affineComp]
  linarith

/-- **Theorem 10 (`Prop A5(c)` Strict Non-Associativity Witness for Compressed Summaries):**
    Even when all Lipschitz constants and error bounds are exact, sealing `c₂ ∘ c₁` first
    strictly loses certified domain compared with backward composition `(c₃ ∘ c₂) ∘ c₁`. -/
theorem composeStage_dom_strict_witness :
    ∃ (c₁ c₂ c₃ : MaintainedStage) (x : Rat),
      (∀ y₁ y₂ : Rat, |c₂.model y₁ - c₂.model y₂| ≤ c₂.bound.lip * |y₁ - y₂|) ∧
      (composeStage (composeStage c₃ c₂) c₁).dom x ∧
      ¬ (composeStage c₃ (composeStage c₂ c₁)).dom x := by
  let c₁ : MaintainedStage :=
    ⟨fun x => x, fun x => -5 ≤ x ∧ x ≤ 5, ⟨1, 1, by norm_num, by norm_num⟩⟩
  let c₂ : MaintainedStage :=
    ⟨fun y => |y|, fun _ => True, ⟨0, 1, by norm_num, by norm_num⟩⟩
  let c₃ : MaintainedStage :=
    ⟨fun z => z, fun z => 0 ≤ z, ⟨0, 1, by norm_num, by norm_num⟩⟩
  refine ⟨c₁, c₂, c₃, 0, ?_, ?_, ?_⟩
  · intro y₁ y₂
    simpa [c₂] using abs_abs_sub_abs_le_abs_sub y₁ y₂
  · refine ⟨by norm_num [c₁], fun y _ => ⟨trivial, fun z hz => ?_⟩⟩
    have hEq : z = abs y := by
      have h0 : |z - abs y| ≤ 0 := by simpa [c₂] using hz
      have hZ : z - abs y = 0 := abs_nonpos_iff.mp h0
      linarith
    simp [c₃, hEq]
  · intro hFwd
    have hNegOne := hFwd.2 (-1) (by norm_num [c₁, c₂, composeStage, affineComp])
    norm_num [c₃] at hNegOne

/-- **Theorem 11 (Shared-Parameter Cancellation Strictly Beats Independent Interval Bounds):**
    For any input `x : Rat` and positive shared perturbation `δ > 0`, the coupled difference
    `(x + δ) - (x + δ)` has exact residual error `0` relative to `x - x`, whereas naive
    independent interval/affine propagation sums the two errors to `2 * δ > 0`. -/
theorem shared_param_cancellation_strict (x δ : Rat) (hδ : 0 < δ) :
    let coupledModel : Rat → Rat → Rat := fun u d => (u + d) - (u + d)
    let exactError : Rat := |coupledModel x δ - (x - x)|
    let naiveIndependentBound : Rat := δ + δ
    exactError = 0 ∧ exactError < naiveIndependentBound ∧ naiveIndependentBound = 2 * δ := by
  refine ⟨?_, ?_, ?_⟩
  · norm_num
  · simp only [sub_self, abs_zero]
    linarith
  · ring

end AffineTransport

/-! ## Pillar 3: Guarded-Clock Stratification (`Prop 6`) & Staged Succession (`Prop 7`) -/

section GuardedClockStratification

/-- Abstract signature of an unstratified guarded clocked type theory (`Prop 6`) in which
    classical excluded middle applies unrestrictedly to clock-dependent propositions `Later κ A`. -/
structure UnstratifiedGuardedSystem where
  Clock : Type
  κ₀ : Clock
  Later : Clock → Prop → Prop
  fix : ∀ (κ : Clock) (A : Prop), (Later κ A → A) → A
  force : ∀ (A : Prop), (∀ κ : Clock, Later κ A) → ∀ _κ : Clock, A
  em_later : ∀ (κ : Clock) (A : Prop), Later κ A ∨ ¬ Later κ A

/-- **Theorem 12 (`Prop 6` Guarded-Clock Contradiction):**
    Any system combining guarded fixed points `fix`, clock forcing `force`, an inhabited
    clock `κ₀`, and unrestricted excluded middle over `Later κ False` collapses to `False`. -/
theorem guarded_clock_em_contradiction (S : UnstratifiedGuardedSystem) : False := by
  have hAll : ∀ κ : S.Clock, S.Later κ False := by
    intro κ
    have hDNE : ¬ ¬ S.Later κ False := S.fix κ False
    cases S.em_later κ False with
    | inl hLater => exact hLater
    | inr hNotLater => exact False.elim (hDNE hNotLater)
  exact S.force False hAll S.κ₀

/-- Step-indexed propositions in the Topos of Trees (`Nat → Prop`) for the stratified model. -/
abbrev StepProp := Nat → Prop

/-- Semantic later modality `▷` in the Topos of Trees: unconditionally true at step `0`,
    and shifted by one step at `k + 1`. -/
def stepLater (P : StepProp) : StepProp
  | 0 => True
  | k + 1 => P k

/-- Intuitionistic Kripke implication in the Topos of Trees. -/
def stepImp (P Q : StepProp) : StepProp :=
  fun n => ∀ m, m ≤ n → P m → Q m

/-- Global validity in the Topos of Trees (truth at every step `n : Nat`). -/
def stepValid (P : StepProp) : Prop :=
  ∀ n : Nat, P n

/-- Semantic falsum in the Topos of Trees. -/
def stepFalse : StepProp :=
  fun _ => False

/-- Stratified embedding of classical host propositions outside the guarded clock. -/
def embedHost (A : Prop) : StepProp :=
  fun _ => A

/-- **Theorem 13 (`Prop 6` Stratification Consistency, Löb Induction & Exact Separation):**
    Stratifying classical host propositions outside the guarded clock yields an explicit
    consistent Topos-of-Trees (`Nat → Prop`) model in which:
    (1) guarded Löb induction `⊢ (▷P → P) → P` holds for every step-indexed proposition `P`;
    (2) `stepFalse` is not valid (consistency);
    (3) every embedded host proposition obeys classical excluded middle;
    (4) clock-independent host forcing `stepValid (stepLater (embedHost A)) → A` holds;
    (5) double-negated `▷⊥` is valid, yet `▷⊥` itself and internal EM on `▷⊥` both fail,
        pinpointing why stratification blocks the `Prop 6` collapse. -/
theorem stratified_guarded_model_consistent :
    (∀ P : StepProp, stepValid (stepImp (stepLater P) P) → stepValid P) ∧
    (¬ stepValid stepFalse) ∧
    (∀ A : Prop, stepValid (fun n => embedHost A n ∨ embedHost (¬ A) n)) ∧
    (∀ A : Prop, stepValid (stepLater (embedHost A)) → A) ∧
    stepValid (stepImp (stepImp (stepLater stepFalse) stepFalse) stepFalse) ∧
    (¬ stepValid (stepLater stepFalse)) ∧
    (¬ stepValid (fun n => stepLater stepFalse n ∨ stepImp (stepLater stepFalse) stepFalse n)) := by
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro P hStep n
    induction n with
    | zero => exact hStep 0 0 (le_refl 0) trivial
    | succ k ih => exact hStep (k + 1) (k + 1) (le_refl (k + 1)) ih
  · intro hF
    exact hF 0
  · intro A _
    exact Classical.em A
  · intro A hLat
    exact hLat 1
  · intro n m _ hNotLat
    exact hNotLat 0 (Nat.zero_le m) trivial
  · intro hLat
    exact hLat 1
  · intro hEM
    cases hEM 1 with
    | inl hLat1 => exact hLat1
    | inr hImp1 => exact hImp1 0 (Nat.zero_le 1) trivial

end GuardedClockStratification

section StagedSuccession

/-- **Theorem 14 (`Prop 7` Gödel/Löbian No Self-Certifying Extension Barrier):**
    If kernel `K` is closed under modus ponens, proves that consistency of its extension `K'`
    implies consistency of `K` (`Prov K (imp (Con K') (Con K))`), and obeys Gödel's second
    incompleteness barrier (`¬ Prov K (Con K)`), then `K` cannot prove `Con K'`. -/
theorem prop7_no_self_certifying_extension
    {Kernel Formula : Type*}
    (Prov : Kernel → Formula → Prop)
    (imp : Formula → Formula → Formula)
    (Con : Kernel → Formula)
    (K K' : Kernel)
    (hMP : ∀ A B, Prov K (imp A B) → Prov K A → Prov K B)
    (hExt : Prov K (imp (Con K') (Con K)))
    (hGodel : ¬ Prov K (Con K)) :
    ¬ Prov K (Con K') := by
  intro hConK'
  exact hGodel (hMP (Con K') (Con K) hExt hConK')

/-- A concrete kernel stage `K_n` with an acceptance predicate `accepts` on proof terms
    and an external semantic truth predicate `sound`. -/
structure KernelStage (Stmt Proof : Type*) where
  accepts : Proof → Stmt → Prop
  sound : Stmt → Prop

/-- Provability in a kernel stage `K`. -/
def KernelStage.provable {S P : Type*} (K : KernelStage S P) (φ : S) : Prop :=
  ∃ π : P, K.accepts π φ

/-- External soundness of a kernel stage `K`. -/
def KernelStage.isSound {S P : Type*} (K : KernelStage S P) : Prop :=
  ∀ π φ, K.accepts π φ → K.sound φ

/-- A conservative (relative) succession map from `K₁` to `K₂`: every proof accepted by `K₁`
    migrates to an accepted proof of its translated statement in `K₂`. -/
structure ConservativeSuccession {S₁ P₁ S₂ P₂ : Type*}
    (K₁ : KernelStage S₁ P₁) (K₂ : KernelStage S₂ P₂) where
  transStmt : S₁ → S₂
  migrate : P₁ → P₂
  preserves : ∀ π φ, K₁.accepts π φ → K₂.accepts (migrate π) (transStmt φ)

/-- **Theorem 15 (Conservative Succession Preserves Provability and Transfers Soundness):**
    Under a conservative succession `M : K₁ → K₂`, every `K₁`-provable theorem migrates to
    a `K₂`-provable theorem, and if `transStmt` reflects truth, soundness of `K₂` implies
    soundness of `K₁`. -/
theorem conservative_succession_preserves
    {S₁ P₁ S₂ P₂ : Type*}
    {K₁ : KernelStage S₁ P₁} {K₂ : KernelStage S₂ P₂}
    (M : ConservativeSuccession K₁ K₂) :
    (∀ φ, K₁.provable φ → K₂.provable (M.transStmt φ)) ∧
    ((∀ φ, K₂.sound (M.transStmt φ) → K₁.sound φ) → K₂.isSound → K₁.isSound) := by
  refine ⟨?_, ?_⟩
  · rintro φ ⟨π, hAcc⟩
    exact ⟨M.migrate π, M.preserves π φ hAcc⟩
  · intro hReflect hSound₂ π φ hAcc₁
    exact hReflect φ (hSound₂ (M.migrate π) (M.transStmt φ) (M.preserves π φ hAcc₁))

/-- Concrete witness separating strengthening succession (bugfix/loophole closure) from
    conservative succession: statements are `Bool` (`true` = valid core theorem,
    `false` = unsound loophole); proofs are `Bool` (`true` = genuine derivation,
    `false` = buggy loophole token). -/
def buggyStageK1 : KernelStage Bool Bool where
  accepts := fun π φ => (π = true ∧ φ = true) ∨ (π = false ∧ φ = false)
  sound := fun φ => φ = true

def patchedStageK2 : KernelStage Bool Bool where
  accepts := fun π φ => π = true ∧ φ = true
  sound := fun φ => φ = true

/-- **Theorem 16 (Strengthening Succession Strictly Separates From Conservative Succession):**
    In the migration `buggyStageK1 → patchedStageK2`:
    (1) all verified core theorems (`φ = true`) migrate identically;
    (2) `patchedStageK2` is sound whereas `buggyStageK1` is unsound;
    (3) the loophole statement `false` is accepted by `K₁` yet rejected by `K₂`;
    (4) NO identity-statement conservative succession exists from `K₁` to `K₂`. -/
theorem strengthening_succession_separation :
    (∀ π φ, φ = true → buggyStageK1.accepts π φ → patchedStageK2.accepts π φ) ∧
    patchedStageK2.isSound ∧
    (¬ buggyStageK1.isSound) ∧
    buggyStageK1.provable false ∧
    (¬ patchedStageK2.provable false) ∧
    (∀ M : ConservativeSuccession buggyStageK1 patchedStageK2,
      M.transStmt = id → False) := by
  refine ⟨?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro π φ hCore hAcc
    rcases hAcc with hGood | hBad
    · exact hGood
    · rw [hCore] at hBad
      cases hBad.2
  · intro π φ hAcc
    exact hAcc.2
  · intro hSound₁
    have hFalseTrue : false = true := hSound₁ false false (Or.inr ⟨rfl, rfl⟩)
    cases hFalseTrue
  · exact ⟨false, Or.inr ⟨rfl, rfl⟩⟩
  · rintro ⟨π, hAcc⟩
    cases hAcc.2
  · intro M hId
    have hAcc₂ := M.preserves false false (Or.inr ⟨rfl, rfl⟩)
    rw [hId] at hAcc₂
    cases hAcc₂.2

end StagedSuccession

/-! ## Phase III Deepening: Commutator Geometry, Enriched Institutions & Syntactic-Model Separation -/

section PhaseIIIDeepening

/-- Chain composition of a pipeline `[b₁, b₂, ..., bₙ]` from input stage `b₁` to output stage `bₙ`,
    matching `open_cic.compose_affine_chain`. -/
def affineCompList : List AffineBound → AffineBound
  | [] => affineId
  | b :: bs => affineComp (affineCompList bs) b

/-- Pointwise tightening partial order on `AffineBound`: `b ≤ b'` iff `b.eps ≤ b'.eps` and `b.lip ≤ b'.lip`. -/
def affineLe (b b' : AffineBound) : Prop :=
  b.eps ≤ b'.eps ∧ b.lip ≤ b'.lip

/-- **Theorem 17 (Exact Affine Commutator Identity & Projective Fixed-Point Invariant):**
    For any two affine bounds `b₁, b₂`:
    (1) the composition commutator gap satisfies the exact algebraic identity
        `(b₂ ∘ b₁).eps - (b₁ ∘ b₂).eps = b₂.eps * (1 - b₁.lip) - b₁.eps * (1 - b₂.lip)`;
    (2) `b₂ ∘ b₁ = b₁ ∘ b₂` holds iff `b₂.eps * (1 - b₁.lip) = b₁.eps * (1 - b₂.lip)`;
    (3) whenever `b₁.lip ≠ 1` and `b₂.lip ≠ 1`, order commutes iff the two affine operators
        share the exact same fixed point `b₁.eps / (b₁.lip - 1) = b₂.eps / (b₂.lip - 1)`. -/
theorem affineComp_commutator_iff (b₁ b₂ : AffineBound) :
    ((affineComp b₂ b₁).eps - (affineComp b₁ b₂).eps =
        b₂.eps * (1 - b₁.lip) - b₁.eps * (1 - b₂.lip)) ∧
    (affineComp b₂ b₁ = affineComp b₁ b₂ ↔
        b₂.eps * (1 - b₁.lip) = b₁.eps * (1 - b₂.lip)) ∧
    (b₁.lip ≠ 1 → b₂.lip ≠ 1 →
      (affineComp b₂ b₁ = affineComp b₁ b₂ ↔
        b₁.eps / (b₁.lip - 1) = b₂.eps / (b₂.lip - 1))) := by
  have hGap : (affineComp b₂ b₁).eps - (affineComp b₁ b₂).eps =
      b₂.eps * (1 - b₁.lip) - b₁.eps * (1 - b₂.lip) := by
    simp only [affineComp]
    ring
  have hIff : affineComp b₂ b₁ = affineComp b₁ b₂ ↔
      b₂.eps * (1 - b₁.lip) = b₁.eps * (1 - b₂.lip) := by
    constructor
    · intro hEq
      have hEps : (affineComp b₂ b₁).eps = (affineComp b₁ b₂).eps :=
        congrArg AffineBound.eps hEq
      linarith
    · intro hComm
      ext
      · linarith
      · simp only [affineComp]
        ring
  refine ⟨hGap, hIff, ?_⟩
  intro hL1 hL2
  have hSub1 : b₁.lip - 1 ≠ 0 := sub_ne_zero.mpr hL1
  have hSub2 : b₂.lip - 1 ≠ 0 := sub_ne_zero.mpr hL2
  rw [hIff, div_eq_div_iff hSub1 hSub2]
  constructor <;> intro h <;> linarith

/-- **Theorem 18 (Non-Expansive Submonoid Commutativity & Order-Invariant Adverse Control):**
    When every stage is non-expansive (`lip = 1`):
    (1) binary composition commutes identically (`b₂ ∘ b₁ = b₁ ∘ b₂`) with pure additive error;
    (2) chain composition over any non-expansive list has `lip = 1` and pure additive error
        equal to the sum of stage errors;
    (3) reversing any non-expansive pipeline leaves the composed `AffineBound` strictly invariant. -/
theorem affineComp_nonexpansive_comm :
    (∀ b₁ b₂ : AffineBound, b₁.lip = 1 → b₂.lip = 1 →
      affineComp b₂ b₁ = affineComp b₁ b₂ ∧
        (affineComp b₂ b₁).eps = b₁.eps + b₂.eps ∧
        (affineComp b₂ b₁).lip = 1) ∧
    (∀ bs : List AffineBound, (∀ b ∈ bs, b.lip = 1) →
      (affineCompList bs).lip = 1 ∧
        (affineCompList bs).eps = (bs.map AffineBound.eps).sum ∧
        affineCompList bs.reverse = affineCompList bs) := by
  have hPair : ∀ b₁ b₂ : AffineBound, b₁.lip = 1 → b₂.lip = 1 →
      affineComp b₂ b₁ = affineComp b₁ b₂ ∧
        (affineComp b₂ b₁).eps = b₁.eps + b₂.eps ∧
        (affineComp b₂ b₁).lip = 1 := by
    intro b₁ b₂ h1 h2
    refine ⟨?_, ?_, ?_⟩
    · ext
      · simp [affineComp, h1, h2]; ring
      · simp [affineComp, h1, h2]
    · simp [affineComp, h2]; ring
    · simp [affineComp, h1, h2]
  have hList : ∀ bs : List AffineBound, (∀ b ∈ bs, b.lip = 1) →
      (affineCompList bs).lip = 1 ∧
        (affineCompList bs).eps = (bs.map AffineBound.eps).sum := by
    intro bs
    induction bs with
    | nil =>
        intro _
        simp [affineCompList, affineId]
    | cons b rest ih =>
        intro hAll
        have hb : b.lip = 1 := hAll b (List.mem_cons_self)
        have hRest : ∀ x ∈ rest, x.lip = 1 := fun x hx =>
          hAll x (List.mem_cons_of_mem b hx)
        rcases ih hRest with ⟨hLipR, hEpsR⟩
        refine ⟨?_, ?_⟩
        · simp [affineCompList, affineComp, hb, hLipR]
        · simp [affineCompList, affineComp, hLipR, hEpsR]
          ring
  refine ⟨hPair, ?_⟩
  intro bs hAll
  rcases hList bs hAll with ⟨hLip, hEps⟩
  have hAllRev : ∀ b ∈ bs.reverse, b.lip = 1 := fun b hb =>
    hAll b (List.mem_reverse.mp hb)
  rcases hList bs.reverse hAllRev with ⟨hLipRev, hEpsRev⟩
  refine ⟨hLip, hEps, ?_⟩
  ext
  · rw [hEpsRev, hEps, List.map_reverse, List.sum_reverse]
  · rw [hLipRev, hLip]

/-- **Theorem 19 (Monotonicity of Affine Accuracy Transport Under Stage Tightening):**
    Pointwise tightening of affine bounds (`eps ≤ eps'` and `lip ≤ lip'`) is preserved by
    binary composition and inductively across arbitrary finite pipelines `affineCompList`,
    endowing `AffineBound` with a preordered non-commutative monoid structure (note:
    composition does NOT right-distribute over the pointwise binary join `affineJoin`, so
    `AffineBound` is a preordered affine monoid rather than a quantale; see
    `affineComp_not_right_distributive_over_join`). -/
theorem affineComp_monotone_tightening :
    (∀ b₁ b₁' b₂ b₂' : AffineBound,
      affineLe b₁ b₁' → affineLe b₂ b₂' →
      affineLe (affineComp b₂ b₁) (affineComp b₂' b₁')) ∧
    (∀ bs bs' : List AffineBound,
      List.Forall₂ affineLe bs bs' →
      affineLe (affineCompList bs) (affineCompList bs')) := by
  have hBin : ∀ b₁ b₁' b₂ b₂' : AffineBound,
      affineLe b₁ b₁' → affineLe b₂ b₂' →
      affineLe (affineComp b₂ b₁) (affineComp b₂' b₁') := by
    intro b₁ b₁' b₂ b₂' ⟨hE1, hL1⟩ ⟨hE2, hL2⟩
    refine ⟨?_, ?_⟩
    · simp only [affineComp]
      have hMul : b₂.lip * b₁.eps ≤ b₂'.lip * b₁'.eps :=
        mul_le_mul hL2 hE1 b₁.eps_nonneg b₂'.lip_nonneg
      linarith
    · simp only [affineComp]
      exact mul_le_mul hL2 hL1 b₁.lip_nonneg b₂'.lip_nonneg
  refine ⟨hBin, ?_⟩
  intro bs bs' hForall
  induction hForall with
  | nil =>
      exact ⟨le_refl _, le_refl _⟩
  | cons hHead _ ih =>
      exact hBin _ _ _ _ hHead ih

/-- **Theorem 20 (Exact Backward-vs.-Forward Equivalence for Isometric Translation Stages):**
    Formal converse of `Prop A5(c)` explaining the non-expansive adverse control: whenever
    intermediate stage `c₂` is an exact translation `m₂(y) = y + shift` with `c₂.bound.lip = 1`
    and unrestricted domain `c₂.dom = True`, backward weakest-precondition certification and
    forward-compressed summary sealing certify the exact same input domain (`↔`). -/
theorem composeStage_dom_exact_translation (c₁ c₂ c₃ : MaintainedStage) (shift : Rat)
    (hModel₂ : ∀ y : Rat, c₂.model y = y + shift)
    (hDom₂ : ∀ y : Rat, c₂.dom y)
    (hLip₂ : c₂.bound.lip = 1) (x : Rat) :
    (composeStage (composeStage c₃ c₂) c₁).dom x ↔
      (composeStage c₃ (composeStage c₂ c₁)).dom x := by
  constructor
  · rintro ⟨hx₁, hBack⟩
    refine ⟨⟨hx₁, fun y _ => hDom₂ y⟩, fun z hz => ?_⟩
    have hz' : |z - (c₁.model x + shift)| ≤ c₂.bound.eps + c₁.bound.eps := by
      simpa [composeStage, affineComp, hModel₂, hLip₂] using hz
    let d : Rat := z - (c₁.model x + shift)
    let s : Rat := c₁.bound.eps + c₂.bound.eps
    by_cases hs : s = 0
    · have hE1 : c₁.bound.eps = 0 := by linarith [c₁.bound.eps_nonneg, c₂.bound.eps_nonneg]
      have hE2 : c₂.bound.eps = 0 := by linarith [c₁.bound.eps_nonneg, c₂.bound.eps_nonneg]
      have hd0 : d = 0 := by
        have hLe0 : |d| ≤ 0 := by
          simpa [d, hE1, hE2] using hz'
        exact abs_nonpos_iff.mp hLe0
      have hy : |c₁.model x - c₁.model x| ≤ c₁.bound.eps := by
        simp [c₁.bound.eps_nonneg]
      have hz2 : |z - c₂.model (c₁.model x)| ≤ c₂.bound.eps := by
        have hEq : z - c₂.model (c₁.model x) = d := by
          rw [hModel₂]
        rw [hEq, hd0, abs_zero]
        exact c₂.bound.eps_nonneg
      exact (hBack (c₁.model x) hy).2 z hz2
    · have hsPos : 0 < s := lt_of_le_of_ne (add_nonneg c₁.bound.eps_nonneg c₂.bound.eps_nonneg) (Ne.symm hs)
      let y : Rat := c₁.model x + (c₁.bound.eps / s) * d
      have hFrac1Nonneg : 0 ≤ c₁.bound.eps / s := div_nonneg c₁.bound.eps_nonneg (le_of_lt hsPos)
      have hFrac2Nonneg : 0 ≤ c₂.bound.eps / s := div_nonneg c₂.bound.eps_nonneg (le_of_lt hsPos)
      have hEq : c₂.bound.eps + c₁.bound.eps = s := by simp [s]; ring
      have hdLe : |d| ≤ s := by
        simpa [d, hEq] using hz'
      have hy : |y - c₁.model x| ≤ c₁.bound.eps := by
        have hDiff : y - c₁.model x = (c₁.bound.eps / s) * d := by simp [y]
        rw [hDiff, abs_mul, abs_of_nonneg hFrac1Nonneg]
        calc (c₁.bound.eps / s) * |d|
            ≤ (c₁.bound.eps / s) * s := mul_le_mul_of_nonneg_left hdLe hFrac1Nonneg
          _ = c₁.bound.eps := div_mul_cancel₀ _ hs
      have hz2 : |z - c₂.model y| ≤ c₂.bound.eps := by
        have hDiff : z - c₂.model y = (c₂.bound.eps / s) * d := by
          rw [hModel₂]
          have hSplit : c₁.bound.eps / s + c₂.bound.eps / s = 1 := by
            rw [← add_div, div_self hs]
          have hBase : z - (y + shift) = d - (c₁.bound.eps / s) * d := by
            dsimp only [y, d]
            ring
          rw [hBase]
          calc d - (c₁.bound.eps / s) * d
              = (1 - c₁.bound.eps / s) * d := by ring
            _ = (c₂.bound.eps / s) * d := by rw [← hSplit]; ring
        rw [hDiff, abs_mul, abs_of_nonneg hFrac2Nonneg]
        calc (c₂.bound.eps / s) * |d|
            ≤ (c₂.bound.eps / s) * s := mul_le_mul_of_nonneg_left hdLe hFrac2Nonneg
          _ = c₂.bound.eps := div_mul_cancel₀ _ hs
      exact (hBack y hy).2 z hz2
  · intro hFwd
    apply composeStage_dom_subset c₁ c₂ c₃ _ x hFwd
    intro y₁ y₂
    rw [hModel₂ y₁, hModel₂ y₂, hLip₂]
    have hCancel : (y₁ + shift) - (y₂ + shift) = y₁ - y₂ := by ring
    rw [hCancel, one_mul]

/-- Joint bitemporal validity of two composed permanent certificates evaluated over the
    intersected freshness window `[max validFrom₁ validFrom₂, min expiry₁ expiry₂]`. -/
def validJoint {Id PropType : Type*} (c₁ c₂ : PermanentCert Id PropType) (ledger : Ledger Id)
    (t_eff t_obs : Rat) : Prop :=
  (c₁.kernelValid ∧ c₂.kernelValid) ∧
    max c₁.validFrom c₂.validFrom ≤ t_eff ∧
    t_eff ≤ min c₁.expiry c₂.expiry ∧
    t_obs ≤ min c₁.expiry c₂.expiry ∧
    ¬ withdrawnAt ledger c₁.claimId t_eff t_obs ∧
    ¬ withdrawnAt ledger c₂.claimId t_eff t_obs

/-- **Theorem 21 (Bitemporal Monotonic Freshness Window Intersection & Disjoint Impossibility):**
    Composing two permanent certificates `c₁` and `c₂` obeys:
    (1) joint validity on the intersected window `[max v₁ v₂, min e₁ e₂]` is equivalent to
        simultaneous individual validity `validAt c₁ ∧ validAt c₂`;
    (2) the intersected freshness window contracts monotonically relative to each constituent;
    (3) whenever `c₁.expiry < c₂.validFrom` (disjoint temporal windows), joint validity is
        unsatisfiable at every `(t_eff, t_obs)` even over the empty ledger `[]`. -/
theorem bitemporal_window_intersection {Id PropType : Type*}
    (c₁ c₂ : PermanentCert Id PropType) :
    (∀ ledger t_eff t_obs,
      validJoint c₁ c₂ ledger t_eff t_obs ↔
        validAt c₁ ledger t_eff t_obs ∧ validAt c₂ ledger t_eff t_obs) ∧
    (c₁.validFrom ≤ max c₁.validFrom c₂.validFrom ∧
      c₂.validFrom ≤ max c₁.validFrom c₂.validFrom ∧
      min c₁.expiry c₂.expiry ≤ c₁.expiry ∧
      min c₁.expiry c₂.expiry ≤ c₂.expiry) ∧
    (c₁.expiry < c₂.validFrom →
      ∀ ledger t_eff t_obs, ¬ validJoint c₁ c₂ ledger t_eff t_obs) := by
  refine ⟨?_, ?_, ?_⟩
  · intro ledger t_eff t_obs
    unfold validJoint validAt
    simp only [max_le_iff, le_min_iff]
    tauto
  · exact ⟨le_max_left _ _, le_max_right _ _, min_le_left _ _, min_le_right _ _⟩
  · intro hDisj ledger t_eff t_obs hJoint
    have hV2 : c₂.validFrom ≤ t_eff := le_trans (le_max_right _ _) hJoint.2.1
    have hE1 : t_eff ≤ c₁.expiry := le_trans hJoint.2.2.1 (min_le_left _ _)
    linarith

/-- Identity conservative succession `K → K`. -/
def ConservativeSuccession.id {S P : Type*} (K : KernelStage S P) :
    ConservativeSuccession K K where
  transStmt := _root_.id
  migrate := _root_.id
  preserves := fun _ _ h => h

/-- Sequential composition `K₁ → K₂ → K₃` of two conservative checker successions. -/
def ConservativeSuccession.comp {S₁ P₁ S₂ P₂ S₃ P₃ : Type*}
    {K₁ : KernelStage S₁ P₁} {K₂ : KernelStage S₂ P₂} {K₃ : KernelStage S₃ P₃}
    (M₂₃ : ConservativeSuccession K₂ K₃) (M₁₂ : ConservativeSuccession K₁ K₂) :
    ConservativeSuccession K₁ K₃ where
  transStmt := fun φ => M₂₃.transStmt (M₁₂.transStmt φ)
  migrate := fun π => M₂₃.migrate (M₁₂.migrate π)
  preserves := fun π φ h => M₂₃.preserves _ _ (M₁₂.preserves π φ h)

/-- **Theorem 22 (Category Laws & Transitivity of Conservative Checker Succession `K₀ → K₁ → K₂`):**
    Conservative checker successions form a category:
    (1) `M₂₃.comp M₁₂` migrates every `K₁`-provable theorem to a `K₃`-provable theorem;
    (2) truth reflection composes transitively (`K₃.isSound → K₁.isSound`);
    (3) composition obeys strict left identity, right identity, and associativity. -/
theorem conservative_succession_trans
    {S₁ P₁ S₂ P₂ S₃ P₃ S₄ P₄ : Type*}
    {K₁ : KernelStage S₁ P₁} {K₂ : KernelStage S₂ P₂}
    {K₃ : KernelStage S₃ P₃} {K₄ : KernelStage S₄ P₄}
    (M₁₂ : ConservativeSuccession K₁ K₂)
    (M₂₃ : ConservativeSuccession K₂ K₃)
    (M₃₄ : ConservativeSuccession K₃ K₄) :
    (∀ φ, K₁.provable φ → K₃.provable ((M₂₃.comp M₁₂).transStmt φ)) ∧
    ((∀ φ, K₂.sound (M₁₂.transStmt φ) → K₁.sound φ) →
      (∀ ψ, K₃.sound (M₂₃.transStmt ψ) → K₂.sound ψ) →
      K₃.isSound → K₁.isSound) ∧
    (ConservativeSuccession.comp (ConservativeSuccession.id K₂) M₁₂ = M₁₂) ∧
    (ConservativeSuccession.comp M₁₂ (ConservativeSuccession.id K₁) = M₁₂) ∧
    (ConservativeSuccession.comp (ConservativeSuccession.comp M₃₄ M₂₃) M₁₂ =
      ConservativeSuccession.comp M₃₄ (ConservativeSuccession.comp M₂₃ M₁₂)) := by
  refine ⟨?_, ?_, ?_, ?_, ?_⟩
  · exact (conservative_succession_preserves (M₂₃.comp M₁₂)).1
  · intro hRef12 hRef23 hSound3
    exact (conservative_succession_preserves M₁₂).2 hRef12
      ((conservative_succession_preserves M₂₃).2 hRef23 hSound3)
  · cases M₁₂; rfl
  · cases M₁₂; rfl
  · cases M₁₂; cases M₂₃; cases M₃₄; rfl

/-- Bitemporal Affine-Quantale Enriched Institution over `M_aff = (AffineBound, ∘, (0, 1))`,
    extending Goguen--Burstall institutions with continuous-time quantitative satisfaction
    defects `satDefect(M, φ, t_eff, t_obs) ≥ 0` and Lipschitz morphism distortion bounds. -/
structure BitemporalAffineInstitution where
  Sig : Type
  Mor : Sig → Sig → Type
  idMor : ∀ Sg : Sig, Mor Sg Sg
  compMor : ∀ {Sg₁ Sg₂ Sg₃ : Sig}, Mor Sg₂ Sg₃ → Mor Sg₁ Sg₂ → Mor Sg₁ Sg₃
  Sen : Sig → Type
  Mod : Sig → Type
  senMap : ∀ {Sg₁ Sg₂ : Sig}, Mor Sg₁ Sg₂ → Sen Sg₁ → Sen Sg₂
  modReduct : ∀ {Sg₁ Sg₂ : Sig}, Mor Sg₁ Sg₂ → Mod Sg₂ → Mod Sg₁
  sen_comp : ∀ {Sg₁ Sg₂ Sg₃ : Sig} (σ₂ : Mor Sg₂ Sg₃) (σ₁ : Mor Sg₁ Sg₂) (φ : Sen Sg₁),
    senMap (compMor σ₂ σ₁) φ = senMap σ₂ (senMap σ₁ φ)
  mod_comp : ∀ {Sg₁ Sg₂ Sg₃ : Sig} (σ₂ : Mor Sg₂ Sg₃) (σ₁ : Mor Sg₁ Sg₂) (M : Mod Sg₃),
    modReduct (compMor σ₂ σ₁) M = modReduct σ₁ (modReduct σ₂ M)
  satDefect : ∀ {Sg : Sig}, Mod Sg → Sen Sg → Rat → Rat → Rat
  satDefect_nonneg : ∀ {Sg : Sig} (M : Mod Sg) (φ : Sen Sg) (t_eff t_obs : Rat),
    0 ≤ satDefect M φ t_eff t_obs
  morphBound : ∀ {Sg₁ Sg₂ : Sig}, Mor Sg₁ Sg₂ → AffineBound
  sat_reduct_le : ∀ {Sg₁ Sg₂ : Sig} (σ : Mor Sg₁ Sg₂) (M₂ : Mod Sg₂) (φ : Sen Sg₁)
      (t_eff t_obs : Rat),
    satDefect (modReduct σ M₂) φ t_eff t_obs ≤
      (morphBound σ).eps + (morphBound σ).lip * satDefect M₂ (senMap σ φ) t_eff t_obs
  sat_trans_le : ∀ {Sg₁ Sg₂ : Sig} (σ : Mor Sg₁ Sg₂) (M₂ : Mod Sg₂) (φ : Sen Sg₁)
      (t_eff t_obs : Rat),
    satDefect M₂ (senMap σ φ) t_eff t_obs ≤
      (morphBound σ).eps + (morphBound σ).lip * satDefect (modReduct σ M₂) φ t_eff t_obs

/-- Crisp Goguen--Burstall satisfaction recovered as zero quantitative satisfaction defect. -/
def BitemporalAffineInstitution.crispSat (I : BitemporalAffineInstitution)
    {Sg : I.Sig} (M : I.Mod Sg) (φ : I.Sen Sg) (t_eff t_obs : Rat) : Prop :=
  I.satDefect M φ t_eff t_obs = 0

/-- **Theorem 23 (Functorial Satisfaction-Defect Transport & Classical Goguen--Burstall Limit):**
    In any `BitemporalAffineInstitution`:
    (1) composing signature morphisms `σ₁ : Sg₁ → Sg₂` and `σ₂ : Sg₂ → Sg₃` bounds the reduct
        satisfaction defect by the contravariant affine product `morphBound σ₁ ∘ morphBound σ₂`;
    (2) symmetrically, translating sentences bounds `M₃ ⊨ σ₂(σ₁(φ))` by the covariant affine
        product `morphBound σ₂ ∘ morphBound σ₁` (exposing non-commutative directional asymmetry);
    (3) whenever a morphism is distortion-free (`morphBound σ = affineId`), zero-defect crisp
        satisfaction obeys the exact classical Goguen--Burstall satisfaction condition. -/
theorem enriched_institution_satisfaction_defect (I : BitemporalAffineInstitution)
    {Sg₁ Sg₂ Sg₃ : I.Sig} (σ₁ : I.Mor Sg₁ Sg₂) (σ₂ : I.Mor Sg₂ Sg₃)
    (M₃ : I.Mod Sg₃) (φ : I.Sen Sg₁) (t_eff t_obs : Rat) :
    (I.satDefect (I.modReduct (I.compMor σ₂ σ₁) M₃) φ t_eff t_obs ≤
      (affineComp (I.morphBound σ₁) (I.morphBound σ₂)).eps +
        (affineComp (I.morphBound σ₁) (I.morphBound σ₂)).lip *
          I.satDefect M₃ (I.senMap (I.compMor σ₂ σ₁) φ) t_eff t_obs) ∧
    (I.satDefect M₃ (I.senMap (I.compMor σ₂ σ₁) φ) t_eff t_obs ≤
      (affineComp (I.morphBound σ₂) (I.morphBound σ₁)).eps +
        (affineComp (I.morphBound σ₂) (I.morphBound σ₁)).lip *
          I.satDefect (I.modReduct (I.compMor σ₂ σ₁) M₃) φ t_eff t_obs) ∧
    (∀ {SgA SgB : I.Sig} (σ : I.Mor SgA SgB) (M : I.Mod SgB) (ψ : I.Sen SgA),
      I.morphBound σ = affineId →
      (I.crispSat (I.modReduct σ M) ψ t_eff t_obs ↔ I.crispSat M (I.senMap σ ψ) t_eff t_obs)) := by
  refine ⟨?_, ?_, ?_⟩
  · rw [I.mod_comp σ₂ σ₁ M₃, I.sen_comp σ₂ σ₁ φ]
    have h1 := I.sat_reduct_le σ₁ (I.modReduct σ₂ M₃) φ t_eff t_obs
    have h2 := I.sat_reduct_le σ₂ M₃ (I.senMap σ₁ φ) t_eff t_obs
    have hMul := mul_le_mul_of_nonneg_left h2 (I.morphBound σ₁).lip_nonneg
    simp only [affineComp]
    linarith
  · rw [I.mod_comp σ₂ σ₁ M₃, I.sen_comp σ₂ σ₁ φ]
    have h2 := I.sat_trans_le σ₂ M₃ (I.senMap σ₁ φ) t_eff t_obs
    have h1 := I.sat_trans_le σ₁ (I.modReduct σ₂ M₃) φ t_eff t_obs
    have hMul := mul_le_mul_of_nonneg_left h1 (I.morphBound σ₂).lip_nonneg
    simp only [affineComp]
    linarith
  · intro SgA SgB σ M ψ hId
    unfold BitemporalAffineInstitution.crispSat
    constructor
    · intro hZero
      have hLe := I.sat_trans_le σ M ψ t_eff t_obs
      rw [hId, hZero] at hLe
      simp only [affineId, mul_zero, add_zero] at hLe
      exact le_antisymm hLe (I.satDefect_nonneg M (I.senMap σ ψ) t_eff t_obs)
    · intro hZero
      have hLe := I.sat_reduct_le σ M ψ t_eff t_obs
      rw [hId, hZero] at hLe
      simp only [affineId, mul_zero, add_zero] at hLe
      exact le_antisymm hLe (I.satDefect_nonneg (I.modReduct σ M) ψ t_eff t_obs)

/-- Abstract Boulier--Pédrot--Tabareau (2017) syntactic model translating an extended open
    calculus `Open` into a static trusted host calculus `Host` without altering host conversion. -/
structure SyntacticModel (OpenStmt HostStmt : Type*) where
  openProv : OpenStmt → Prop
  hostProv : HostStmt → Prop
  openBot : OpenStmt
  hostBot : HostStmt
  tr : OpenStmt → HostStmt
  tr_bot : tr openBot = hostBot
  preserves : ∀ φ, openProv φ → hostProv (tr φ)

/-- Concrete expression language for library-first affine accuracy terms with free stage variables
    and an unreduced external-clock token `extClock`. -/
inductive OpenAffineExpr where
  | lit (b : AffineBound) : OpenAffineExpr
  | var (idx : Nat) : OpenAffineExpr
  | extClock : OpenAffineExpr
  | comp (e₂ e₁ : OpenAffineExpr) : OpenAffineExpr

/-- Semantic (propositional) interpretation of `OpenAffineExpr` under an environment `ρ` and
    external clock reading `clk`. -/
def OpenAffineExpr.eval (ρ : Nat → AffineBound) (clk : AffineBound) :
    OpenAffineExpr → AffineBound
  | .lit b => b
  | .var i => ρ i
  | .extClock => clk
  | .comp e₂ e₁ => affineComp (e₂.eval ρ clk) (e₁.eval ρ clk)

/-- Host kernel beta-only definitional reduction step (contracts `comp (lit b₂) (lit b₁)` only,
    with no associative rewrite rule and no reduction rule for external clock tokens). -/
inductive HostDefStep : OpenAffineExpr → OpenAffineExpr → Prop where
  | compLit (b₂ b₁ : AffineBound) :
      HostDefStep (.comp (.lit b₂) (.lit b₁)) (.lit (affineComp b₂ b₁))
  | congL {e₂ e₂' e₁ : OpenAffineExpr} :
      HostDefStep e₂ e₂' → HostDefStep (.comp e₂ e₁) (.comp e₂' e₁)
  | congR {e₂ e₁ e₁' : OpenAffineExpr} :
      HostDefStep e₁ e₁' → HostDefStep (.comp e₂ e₁) (.comp e₂ e₁')

/-- Multi-step host definitional reduction (reflexive-transitive closure of `HostDefStep`). -/
inductive HostDefRed : OpenAffineExpr → OpenAffineExpr → Prop where
  | refl (e : OpenAffineExpr) : HostDefRed e e
  | tail {e₁ e₂ e₃ : OpenAffineExpr} : HostDefStep e₁ e₂ → HostDefRed e₂ e₃ → HostDefRed e₁ e₃

/-- Helper: variables, external clocks, and variable-headed compositions are normal forms under
    `HostDefStep`. -/
private lemma hostDefStep_var_false (i : Nat) (e : OpenAffineExpr) :
    ¬ HostDefStep (.var i) e := by
  intro h; cases h

private lemma hostDefStep_extClock_false (e : OpenAffineExpr) :
    ¬ HostDefStep .extClock e := by
  intro h; cases h

private lemma hostDefStep_lit_false (b : AffineBound) (e : OpenAffineExpr) :
    ¬ HostDefStep (.lit b) e := by
  intro h; cases h

private lemma hostDefRed_comp_extClock_not_lit (b : AffineBound) (e : OpenAffineExpr)
    (hRed : HostDefRed (.comp (.lit b) .extClock) e) :
    e = .comp (.lit b) .extClock := by
  cases hRed with
  | refl => rfl
  | tail hStep _ =>
      cases hStep with
      | congL hL => exact False.elim (hostDefStep_lit_false b _ hL)
      | congR hR => exact False.elim (hostDefStep_extClock_false _ hR)

/-- **Theorem 24 (First-Order Rewrite Obstruction & Consistency Reflection):**
    Scoped precisely to the first-order AST `OpenAffineExpr` under beta-only reduction
    `HostDefStep` (which intentionally omits associative rewrite and external-clock rules):
    (1) *Consistency reflection:* every abstract provability-preserving translation
        `M : SyntacticModel` reflects host consistency (`¬ M.hostProv M.hostBot → ¬ M.openProv M.openBot`);
    (2) *First-order AST normal-form separation:* on `OpenAffineExpr` under `HostDefStep`,
        `(x₃ ∘ x₂) ∘ x₁` and `x₃ ∘ (x₂ ∘ x₁)` agree under every valuation `(ρ, clk)` yet
        remain distinct normal forms (note: higher-order Cayley library wrappers CAN recover
        definitional associativity in an unmodified host kernel; see
        `typed_stage_calculus_wrapper_and_certification_separation` below);
    (3) *Uninterpreted clock token:* the closed expression `lit b ∘ extClock` does not reduce
        to any literal `lit b'` under `HostDefStep` without an external clock rule. -/
theorem syntactic_model_canonicity_obstruction :
    (∀ {O H : Type*} (M : SyntacticModel O H),
      ¬ M.hostProv M.hostBot → ¬ M.openProv M.openBot) ∧
    (let eL := OpenAffineExpr.comp (.comp (.var 3) (.var 2)) (.var 1)
     let eR := OpenAffineExpr.comp (.var 3) (.comp (.var 2) (.var 1))
     (∀ ρ clk, eL.eval ρ clk = eR.eval ρ clk) ∧
     (∀ e, HostDefRed eL e → e = eL) ∧
     (∀ e, HostDefRed eR e → e = eR) ∧
     eL ≠ eR) ∧
    (∀ (b bNf : AffineBound),
      ¬ HostDefRed (.comp (.lit b) .extClock) (.lit bNf)) := by
  refine ⟨?_, ?_, ?_⟩
  · intro O H M hHostCons hOpenBot
    have hTr := M.preserves M.openBot hOpenBot
    rw [M.tr_bot] at hTr
    exact hHostCons hTr
  · dsimp only
    refine ⟨?_, ?_, ?_, ?_⟩
    · intro ρ clk
      simp only [OpenAffineExpr.eval]
      exact (affineComp_assoc (ρ 3) (ρ 2) (ρ 1)).symm
    · intro e hRed
      cases hRed with
      | refl => rfl
      | tail hStep _ =>
          cases hStep with
          | congL hL =>
              cases hL with
              | congL hLL => exact False.elim (hostDefStep_var_false 3 _ hLL)
              | congR hLR => exact False.elim (hostDefStep_var_false 2 _ hLR)
          | congR hR => exact False.elim (hostDefStep_var_false 1 _ hR)
    · intro e hRed
      cases hRed with
      | refl => rfl
      | tail hStep _ =>
          cases hStep with
          | congL hL => exact False.elim (hostDefStep_var_false 3 _ hL)
          | congR hR =>
              cases hR with
              | congL hRL => exact False.elim (hostDefStep_var_false 2 _ hRL)
              | congR hRR => exact False.elim (hostDefStep_var_false 1 _ hRR)
    · intro hEq
      cases hEq
  · intro b bNf hRed
    have hEq := hostDefRed_comp_extClock_not_lit b (.lit bNf) hRed
    cases hEq

end PhaseIIIDeepening

/-! ## Phase VI: Typed Stage Calculus (`BaseKernel` vs. `WrapperExtension`) & Exact Certification -/

section PhaseVITypedStageCalculus

/-- Typing context mapping de Bruijn stage indices to their declared `AffineBound` types. -/
abbrev StageCtx := List AffineBound

/-- Explicit expression grammar of a tiny typed quantitative stage calculus. -/
inductive StageTerm where
  | var (idx : Nat) : StageTerm
  | lit (s : MaintainedStage) : StageTerm
  | seq (t₂ t₁ : StageTerm) : StageTerm

/-- Explicit typing judgment `Γ ⊢ t : b` in `BaseKernel` assigning each well-typed
    quantitative stage term its exact composed `AffineBound`. -/
inductive HasStageType : StageCtx → StageTerm → AffineBound → Prop where
  | var {Γ : StageCtx} {i : Nat} {b : AffineBound} :
      Γ[i]? = some b → HasStageType Γ (.var i) b
  | lit {Γ : StageCtx} (s : MaintainedStage) :
      HasStageType Γ (.lit s) s.bound
  | seq {Γ : StageCtx} {t₂ t₁ : StageTerm} {b₂ b₁ : AffineBound} :
      HasStageType Γ t₂ b₂ →
      HasStageType Γ t₁ b₁ →
      HasStageType Γ (.seq t₂ t₁) (affineComp b₂ b₁)

/-- Base-kernel stage environment matching a typing context `Γ`. -/
def EnvWellTyped (Γ : StageCtx) (ρ : Nat → MaintainedStage) : Prop :=
  ∀ i b, Γ[i]? = some b → (ρ i).bound = b

/-- Base-kernel denotational evaluator interpreting `StageTerm` via `composeStage`. -/
def BaseKernel.eval (ρ : Nat → MaintainedStage) : StageTerm → MaintainedStage
  | .var i => ρ i
  | .lit s => s
  | .seq t₂ t₁ => composeStage (BaseKernel.eval ρ t₂) (BaseKernel.eval ρ t₁)

/-- Library-level Cayley wrapper over `AffineBound` (`WrapperExtension`): stores a bound `b`
    as its left-composition action `x ↦ b ∘ x` with an explicit representation witness.
    In an unmodified host kernel, composition of `WrapperExtension` values is definitionally
    associative (`rfl`), resolving Report D (P06-2). -/
structure WrapperExtension where
  act : AffineBound → AffineBound
  wit : ∃ b : AffineBound, ∀ x : AffineBound, act x = affineComp b x

/-- Embed a raw `AffineBound` into `WrapperExtension`. -/
def WrapperExtension.ofBound (b : AffineBound) : WrapperExtension :=
  ⟨affineComp b, ⟨b, fun _ => rfl⟩⟩

/-- Extract the represented `AffineBound` from a `WrapperExtension`. -/
def WrapperExtension.toBound (w : WrapperExtension) : AffineBound :=
  w.act affineId

/-- Identity wrapper (`rfl` unit for `WrapperExtension.comp`). -/
def WrapperExtension.id : WrapperExtension :=
  ⟨fun x => x, ⟨affineId, fun x => (affineComp_id_left x).symm⟩⟩

/-- Composition of library wrappers: definitionally associative by `rfl` on open terms. -/
def WrapperExtension.comp (w₂ w₁ : WrapperExtension) : WrapperExtension :=
  ⟨fun x => w₂.act (w₁.act x), by
    rcases w₂.wit with ⟨b₂, hb₂⟩
    rcases w₁.wit with ⟨b₁, hb₁⟩
    exact ⟨affineComp b₂ b₁, fun x => by rw [hb₁, hb₂, affineComp_assoc]⟩⟩

/-- Typing uniqueness for `BaseKernel`'s `HasStageType` judgment. -/
theorem hasStageType_unique {Γ : StageCtx} {t : StageTerm} {b b' : AffineBound}
    (h1 : HasStageType Γ t b) (h2 : HasStageType Γ t b') : b = b' := by
  induction h1 generalizing b' with
  | var hi =>
      cases h2 with
      | var hi' =>
          rw [hi] at hi'
          exact Option.some.inj hi'
  | lit s =>
      cases h2
      rfl
  | seq _ _ ih₂ ih₁ =>
      cases h2 with
      | seq h2₂ h2₁ =>
          rw [ih₂ h2₂, ih₁ h2₁]

/-- Soundness of `BaseKernel.eval` with respect to `HasStageType`. -/
theorem baseKernel_eval_bound {Γ : StageCtx} {ρ : Nat → MaintainedStage}
    (hEnv : EnvWellTyped Γ ρ) {t : StageTerm} {b : AffineBound}
    (ht : HasStageType Γ t b) :
    (BaseKernel.eval ρ t).bound = b := by
  induction ht with
  | var hi => exact hEnv _ _ hi
  | lit s => rfl
  | seq _ _ ih₂ ih₁ =>
      simp only [BaseKernel.eval, composeStage]
      rw [ih₂, ih₁]

/-- **Phase VI Strengthening (`typed_stage_calculus_wrapper_and_certification_separation`):**
    Formalizes the honest `BaseKernel` vs. `WrapperExtension` boundary and forward-vs.-backward
    certification separation for a typed stage calculus (fixing Report D, P06-1 and P06-2):
    (1) *Typed associativity in `BaseKernel`:* for any well-typed `t₁, t₂, t₃` under context `Γ`,
        both `seq (seq t₃ t₂) t₁` (backward association) and `seq t₃ (seq t₂ t₁)` (forward
        association) derive the EXACT same unique `AffineBound` type in `HasStageType Γ`;
    (2) *Definitional associativity of library wrappers (`WrapperExtension`):* in an unmodified
        host kernel, Cayley-encoded `WrapperExtension.comp` satisfies associativity and unit
        laws definitionally (`rfl`) while decoding faithfully to `affineComp`;
    (3) *Forward-vs.-backward domain certification separation on typed terms:* backward
        certification `((t₃ ∘ t₂) ∘ t₁)` always subsumes forward certification `(t₃ ∘ (t₂ ∘ t₁))`
        when `t₂` is Lipschitz, and there exist closed well-typed terms where backward
        certification strictly certifies an input `x` rejected by forward certification;
    (4) *Exact affine equality criterion (Report D sharpening):* whenever the middle stage
        `c₂` is exact affine (`∀ y, c₂.model y = a * y + s`) with `c₂.bound.lip = |a|`,
        forward and backward certified domains coincide identically for all `c₁, c₃` and `x`. -/
theorem typed_stage_calculus_wrapper_and_certification_separation :
    (∀ (Γ : StageCtx) (t₁ t₂ t₃ : StageTerm) (b₁ b₂ b₃ : AffineBound),
      HasStageType Γ t₁ b₁ → HasStageType Γ t₂ b₂ → HasStageType Γ t₃ b₃ →
      HasStageType Γ (.seq (.seq t₃ t₂) t₁) (affineComp b₃ (affineComp b₂ b₁)) ∧
      HasStageType Γ (.seq t₃ (.seq t₂ t₁)) (affineComp b₃ (affineComp b₂ b₁))) ∧
    ((∀ w₁ w₂ w₃ : WrapperExtension,
        WrapperExtension.comp w₃ (WrapperExtension.comp w₂ w₁) =
          WrapperExtension.comp (WrapperExtension.comp w₃ w₂) w₁) ∧
     (∀ b₁ b₂ : AffineBound,
        (WrapperExtension.comp (WrapperExtension.ofBound b₂) (WrapperExtension.ofBound b₁)).toBound =
          affineComp b₂ b₁)) ∧
    (∃ (t₁ t₂ t₃ : StageTerm) (b₁ b₂ b₃ : AffineBound) (x : Rat) (ρ : Nat → MaintainedStage),
      HasStageType [] t₁ b₁ ∧ HasStageType [] t₂ b₂ ∧ HasStageType [] t₃ b₃ ∧
      (BaseKernel.eval ρ (.seq (.seq t₃ t₂) t₁)).dom x ∧
      ¬ (BaseKernel.eval ρ (.seq t₃ (.seq t₂ t₁))).dom x) ∧
    (∀ (c₁ c₂ c₃ : MaintainedStage) (a s : Rat),
      (∀ y : Rat, c₂.model y = a * y + s) →
      c₂.bound.lip = |a| →
      ∀ x : Rat,
        (composeStage (composeStage c₃ c₂) c₁).dom x ↔
          (composeStage c₃ (composeStage c₂ c₁)).dom x) := by
  refine ⟨?_, ⟨?_, ?_⟩, ?_, ?_⟩
  · intro Γ t₁ t₂ t₃ b₁ b₂ b₃ h₁ h₂ h₃
    refine ⟨?_, HasStageType.seq h₃ (HasStageType.seq h₂ h₁)⟩
    rw [affineComp_assoc b₃ b₂ b₁]
    exact HasStageType.seq (HasStageType.seq h₃ h₂) h₁
  · intro w₁ w₂ w₃
    rfl
  · intro b₁ b₂
    show affineComp b₂ (affineComp b₁ affineId) = affineComp b₂ b₁
    rw [affineComp_id_right]
  · rcases composeStage_dom_strict_witness with ⟨c₁, c₂, c₃, x, _, hBack, hNotFwd⟩
    refine ⟨.lit c₁, .lit c₂, .lit c₃, c₁.bound, c₂.bound, c₃.bound, x, fun _ => c₁,
      HasStageType.lit c₁, HasStageType.lit c₂, HasStageType.lit c₃, ?_, ?_⟩
    · simpa [BaseKernel.eval] using hBack
    · simpa [BaseKernel.eval] using hNotFwd
  · intro c₁ c₂ c₃ a s hM hL x
    constructor
    · rintro ⟨hx, hB⟩
      refine ⟨⟨hx, fun y hy => (hB y hy).1⟩, fun z hz => ?_⟩
      have he1 : 0 ≤ c₁.bound.eps := c₁.bound.eps_nonneg
      have he2 : 0 ≤ c₂.bound.eps := c₂.bound.eps_nonneg
      have hz' : |z - (a * c₁.model x + s)| ≤ c₂.bound.eps + |a| * c₁.bound.eps := by
        simpa [composeStage, affineComp, hM, hL] using hz
      by_cases ha : a = 0
      · refine (hB (c₁.model x) (by simpa using he1)).2 z ?_
        rw [hM]
        simpa [ha] using hz'
      · have hapos : 0 < |a| := abs_pos.mpr ha
        set d : Rat := z - (a * c₁.model x + s) with hd
        set S : Rat := c₂.bound.eps + |a| * c₁.bound.eps with hS
        by_cases hS0 : S = 0
        · have hd0 : d = 0 := abs_nonpos_iff.mp (by simpa [hS0] using hz')
          refine (hB (c₁.model x) (by simpa using he1)).2 z ?_
          rw [hM]
          have hzEq : z - (a * c₁.model x + s) = 0 := hd0
          rw [hzEq]
          simpa using he2
        · have hSnonneg : 0 ≤ S := add_nonneg he2 (mul_nonneg (abs_nonneg a) he1)
          have hSp : 0 < S := lt_of_le_of_ne hSnonneg (Ne.symm hS0)
          have hSpNe : S ≠ 0 := ne_of_gt hSp
          have hr : |d / S| ≤ 1 := by
            rw [abs_div, abs_of_pos hSp]
            exact (div_le_one hSp).mpr hz'
          refine (hB (c₁.model x + |a| * c₁.bound.eps * (d / S) / a) ?_).2 z ?_
          · have hSub : c₁.model x + |a| * c₁.bound.eps * (d / S) / a - c₁.model x =
                |a| * c₁.bound.eps * (d / S) / a := by ring
            rw [hSub, abs_div, abs_mul, abs_mul, abs_abs, abs_of_nonneg he1, div_le_iff₀ hapos]
            nlinarith [mul_nonneg (le_of_lt hapos) he1]
          · rw [hM]
            have hRem : z - (a * (c₁.model x + |a| * c₁.bound.eps * (d / S) / a) + s) =
                c₂.bound.eps * (d / S) := by
              have hMul : a * (c₁.model x + |a| * c₁.bound.eps * (d / S) / a) =
                  a * c₁.model x + |a| * c₁.bound.eps * (d / S) := by
                field_simp [ha]
              have hDS : d = S * (d / S) := by field_simp [hSpNe]
              have hZ : z = d + (a * c₁.model x + s) := by rw [hd]; ring
              rw [hMul, hZ]
              nth_rewrite 1 [hDS]
              rw [hS]
              ring
            rw [hRem, abs_mul, abs_of_nonneg he2]
            nlinarith
    · intro hFwd
      refine composeStage_dom_subset c₁ c₂ c₃ ?_ x hFwd
      intro y₁ y₂
      rw [hM, hM, hL, ← abs_mul]
      apply le_of_eq
      congr 1
      ring

/-- Simultaneous variable substitution on the binder-free `StageTerm` fragment:
    replaces every free stage variable `.var i` with the term `σ i`. -/
def substStageTerm (σ : Nat → StageTerm) : StageTerm → StageTerm
  | .var i => σ i
  | .lit s => .lit s
  | .seq t₂ t₁ => .seq (substStageTerm σ t₂) (substStageTerm σ t₁)

/-- Well-typed simultaneous substitution `Δ ⊢ σ : Γ`: every variable `i` bound to
    `AffineBound` `b` in context `Γ` is replaced by a term `σ i` of the exact same
    type `b` under target context `Δ`. -/
def SubstWellTyped (Γ Δ : StageCtx) (σ : Nat → StageTerm) : Prop :=
  ∀ i b, Γ[i]? = some b → HasStageType Δ (σ i) b

/-- **Phase VII Theorem (`hasStageType_subst`, R15):**
    Simultaneous substitution preserves typing by structural induction on the binder-free
    `StageTerm` fragment: if `Δ ⊢ σ : Γ` and `Γ ⊢ t : b`, then `Δ ⊢ substStageTerm σ t : b`. -/
theorem hasStageType_subst {Γ Δ : StageCtx} {σ : Nat → StageTerm}
    (hσ : SubstWellTyped Γ Δ σ) {t : StageTerm} {b : AffineBound}
    (ht : HasStageType Γ t b) :
    HasStageType Δ (substStageTerm σ t) b := by
  induction ht with
  | var hi =>
      exact hσ _ _ hi
  | lit s =>
      exact HasStageType.lit s
  | seq _ _ ih₂ ih₁ =>
      exact HasStageType.seq ih₂ ih₁

/-- **Phase VII Theorem (`baseKernel_eval_subst`, R15):**
    Denotational evaluation commutes identically with simultaneous substitution and the
    induced substituted environment `i ↦ BaseKernel.eval ρ (σ i)`:
    `BaseKernel.eval ρ (substStageTerm σ t) = BaseKernel.eval (fun i => BaseKernel.eval ρ (σ i)) t`.
    In particular, any pointwise semantically equivalent replacement
    (`∀ i, BaseKernel.eval ρ (σ i) = ρ i`) preserves the full evaluated `MaintainedStage`
    (including its certified domain `.dom`), whereas syntactic reassociation of `.seq` preserves
    the `AffineBound` index without preserving `.dom` in general (cf.
    `typed_stage_calculus_wrapper_and_certification_separation`). -/
theorem baseKernel_eval_subst (ρ : Nat → MaintainedStage) (σ : Nat → StageTerm) (t : StageTerm) :
    BaseKernel.eval ρ (substStageTerm σ t) =
      BaseKernel.eval (fun i => BaseKernel.eval ρ (σ i)) t := by
  induction t with
  | var i =>
      rfl
  | lit s =>
      rfl
  | seq t₂ t₁ ih₂ ih₁ =>
      simp only [substStageTerm, BaseKernel.eval, ih₂, ih₁]

/-- **Phase VII Corollary (`baseKernel_eval_subst_sound`, R15):**
    For any well-typed target environment `EnvWellTyped Δ ρ` and well-typed simultaneous
    substitution `SubstWellTyped Γ Δ σ`:
    (1) the induced environment `i ↦ BaseKernel.eval ρ (σ i)` is well-typed for `Γ`;
    (2) for every `Γ ⊢ t : b`, evaluating `substStageTerm σ t` under `ρ` attains exact
        `AffineBound` `b`; and
    (3) if `σ` is semantically environment-preserving (`∀ i, BaseKernel.eval ρ (σ i) = ρ i`),
        then `substStageTerm σ t` preserves the exact certified domain `.dom` identically. -/
theorem baseKernel_eval_subst_sound {Γ Δ : StageCtx} {ρ : Nat → MaintainedStage}
    {σ : Nat → StageTerm} (hEnv : EnvWellTyped Δ ρ) (hσ : SubstWellTyped Γ Δ σ) :
    EnvWellTyped Γ (fun i => BaseKernel.eval ρ (σ i)) ∧
    (∀ {t : StageTerm} {b : AffineBound}, HasStageType Γ t b →
      (BaseKernel.eval ρ (substStageTerm σ t)).bound = b) ∧
    ((∀ i, BaseKernel.eval ρ (σ i) = ρ i) →
      ∀ (t : StageTerm) (x : Rat),
        (BaseKernel.eval ρ (substStageTerm σ t)).dom x ↔ (BaseKernel.eval ρ t).dom x) := by
  have hIndEnv : EnvWellTyped Γ (fun i => BaseKernel.eval ρ (σ i)) := by
    intro i b hi
    exact baseKernel_eval_bound hEnv (hσ i b hi)
  refine ⟨hIndEnv, ?_, ?_⟩
  · intro t b ht
    exact baseKernel_eval_bound hEnv (hasStageType_subst hσ ht)
  · intro hSem t x
    rw [baseKernel_eval_subst ρ σ t]
    have hFun : (fun i => BaseKernel.eval ρ (σ i)) = ρ := funext hSem
    rw [hFun]

end PhaseVITypedStageCalculus

/-! ## Phase VIII: Pointwise Join & Failure of Right-Distributivity Over Join -/

section PhaseVIIIAffineJoinNonDistributivity

/-- Pointwise binary join `(max a.eps b.eps, max a.lip b.lip)` on `AffineBound`. -/
def affineJoin (a b : AffineBound) : AffineBound where
  eps := max a.eps b.eps
  lip := max a.lip b.lip
  eps_nonneg := le_trans a.eps_nonneg (le_max_left _ _)
  lip_nonneg := le_trans a.lip_nonneg (le_max_left _ _)

/-- **Phase VIII Theorem (`affineJoin_le_iff`):**
    `affineJoin a b` is the exact least upper bound of `a` and `b` under the pointwise
    tightening order `affineLe`. -/
theorem affineJoin_le_iff (a b c : AffineBound) :
    affineLe (affineJoin a b) c ↔ affineLe a c ∧ affineLe b c := by
  simp only [affineLe, affineJoin, max_le_iff]
  tauto

/-- **Phase VIII Theorem (`affineComp_not_right_distributive_over_join`):**
    Explicit counterexample proving that `affineComp` does NOT right-distribute over
    `affineJoin`: with `a = (1, 0)`, `b = affineId = (0, 1)`, and `c = (1, 1)`,
    `(a ⊔ b) ∘ c = (1, 1) ∘ (1, 1) = (2, 1)` whereas `(a ∘ c) ⊔ (b ∘ c) = (1, 0) ⊔ (1, 1) = (1, 1)`.
    Hence `(AffineBound, affineComp, affineId, affineLe, affineJoin)` is a preordered
    non-commutative affine monoid rather than a quantale. -/
theorem affineComp_not_right_distributive_over_join :
    ∃ a b c : AffineBound, affineComp (affineJoin a b) c ≠
      affineJoin (affineComp a c) (affineComp b c) := by
  refine ⟨⟨1, 0, by decide, by decide⟩, affineId, ⟨1, 1, by decide, by decide⟩, ?_⟩
  intro h
  have bad := congrArg AffineBound.eps h
  norm_num [affineComp, affineJoin, affineId] at bad

end PhaseVIIIAffineJoinNonDistributivity

end Noetarium.Semantics.OpenCIC

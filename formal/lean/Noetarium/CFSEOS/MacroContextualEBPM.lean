/-!
# Noetarium.CFSEOS.MacroContextualEBPM

Machine-checked (`F2`, pure `Init`, zero-`sorry`, zero custom axioms) formalization of
**Macro-Contextual Evidence-Based Policy Making (`EBPM`)** inside
**Context-Fibered Self-Evolving Observable Systems (`CF-SEOS`)**:

1. **Cartwright--Hardie Support-Factor Fibrations & External-Validity Failure:**
   - Finite causal-cake support profiles `SupportProfile K`, required-ingredient masks,
     INUS disjunctive equifinality across multiple causal cakes, and exact monotonicity.
   - Proof that perfect internal RCT validity (`ATE_src > 0`) yields zero or sign-reversed
     target efficacy (`ATE_tgt <= 0` or `ATE_tgt < 0`) whenever a required support factor
     is missing in the target fiber, paired with exact positive transport when support
     factors align.

2. **Population-Support vs. Administrative Recording-Kernel (`kappa_R`) Separation:**
   - Affine administrative recording kernels with exact left-inverse pullback calibration.
   - Proof that recording-kernel drift induces spurious cross-site heterogeneity even when
     underlying causal-cake efficacy is identical across sites.
   - Proof of Silent Compensation Masking: an offsetting recording-kernel bias completely
     conceals a target sign reversal until inverse calibration pullback is applied.

3. **Cellular-Sheaf Connecting Class (`delta`) & Robinson Consistency Radius:**
   - Cellular-sheaf assignments over policy-context graphs, coboundary operator `delta`,
     calibrated Robinson consistency radius `robinsonRadius`, and sheaf energy.
   - Proof of global-section exactness (`robinsonRadius = 0 <-> forall e, delta e = 0`),
     triangle stability, minimum repair distortion lower bound, and Scalar Pooling
     Masking (inverse-variance averaging collapses mutually contradictory local fibers
     into a falsely benign scalar average).

4. **Dual-Verdict Warrant Algebra & Horizon-Stratified Mortal Warrants:**
   - Strict separation between epistemic standing (`clear`, `arguable`, `untenable`) and
     partial-identification quantitative effect intervals.
   - Monotone downgrade soundness under missing support factors or elevated Robinson
     consistency radius, interval soundness covering true target efficacy, and automatic
     expiry of mortal warrants under post-deployment drift.

5. **Scale-Up General-Equilibrium Feedback & Homogeneous Classical Reduction:**
   - Lipschitz scale-up error bounds, constructive sign reversal under macro crowding-out,
     scale validity ceiling preserving target positivity, and exact algebraic reduction to
     homogeneous stationary pooling when support, recording, and scale shifts vanish.

6. **Permanent Political Neutrality (Pareto Non-Scalarizability) & Blackwell Pilot `VoI`:**
   - Strict Pareto dominance irreflexivity and transitivity, universal positive-weight
     scalar rank-reversal theorem on arbitrary Pareto-incomparable policy pairs, and
     positive-rescaling invariance of the non-dominated Pareto frontier.
   - Exact finite-state Bayes Value of Information (`VoI`) non-negativity, strict
     positivity whenever a diagnostic pilot flips optimal action across branches, and
     monotonicity under Blackwell partition refinement.

7. **Register-`O` Democratic Sovereignty & Non-Delegation Firewall:**
   - Formal separation of normative Register-`O`, formal-relational Register-`R`, and
     empirical Register-`M`.
   - Proof that purely Register-`R`/`M` evidence transport cannot authorize normative
     selection between Pareto-incomparable policies without an explicit Register-`O`
     democratic mandate, plus an end-to-end certified warrant theorem.
-/

namespace Noetarium.CFSEOS.MacroContextualEBPM

/-! ## Auxiliary Integer & List Lemmas -/

section AuxLemmas

def intAbs (x : Int) : Int :=
  if 0 ≤ x then x else -x

theorem intAbs_nonneg (x : Int) : 0 ≤ intAbs x := by
  unfold intAbs
  split <;> omega

theorem intAbs_zero : intAbs 0 = 0 := by
  decide

theorem intAbs_eq_zero_iff (x : Int) : intAbs x = 0 ↔ x = 0 := by
  unfold intAbs
  split <;> omega

theorem intAbs_neg (x : Int) : intAbs (-x) = intAbs x := by
  unfold intAbs
  split <;> split <;> omega

theorem intAbs_add_le (x y : Int) : intAbs (x + y) ≤ intAbs x + intAbs y := by
  unfold intAbs
  split <;> split <;> split <;> omega

theorem intAbs_sub_symm (x y : Int) : intAbs (x - y) = intAbs (y - x) := by
  unfold intAbs
  split <;> split <;> omega

def intMax (a b : Int) : Int :=
  if a ≤ b then b else a

theorem intMax_ge_left (a b : Int) : a ≤ intMax a b := by
  unfold intMax
  split <;> omega

theorem intMax_ge_right (a b : Int) : b ≤ intMax a b := by
  unfold intMax
  split <;> omega

theorem intMax_le_iff (a b c : Int) : intMax a b ≤ c ↔ a ≤ c ∧ b ≤ c := by
  unfold intMax
  split <;> omega

def listMaxNonneg : List Int → Int
  | [] => 0
  | x :: xs => intMax x (listMaxNonneg xs)

theorem listMaxNonneg_nonneg (xs : List Int) : 0 ≤ listMaxNonneg xs := by
  induction xs with
  | nil =>
      simp [listMaxNonneg]
  | cons x tl ih =>
      simp only [listMaxNonneg]
      have h : listMaxNonneg tl ≤ intMax x (listMaxNonneg tl) := intMax_ge_right x _
      omega

theorem listMaxNonneg_ge_mem {xs : List Int} {x : Int} (h : x ∈ xs) :
    x ≤ listMaxNonneg xs := by
  induction xs with
  | nil =>
      cases h
  | cons y tl ih =>
      simp only [listMaxNonneg]
      cases h with
      | head =>
          exact intMax_ge_left _ _
      | tail _ htl =>
          have h1 := ih htl
          have h2 := intMax_ge_right y (listMaxNonneg tl)
          omega

theorem listMaxNonneg_le_of_forall {xs : List Int} {c : Int}
    (hc : 0 ≤ c) (h : ∀ x ∈ xs, x ≤ c) : listMaxNonneg xs ≤ c := by
  induction xs with
  | nil =>
      simpa [listMaxNonneg] using hc
  | cons y tl ih =>
      simp only [listMaxNonneg]
      rw [intMax_le_iff]
      refine ⟨h y (List.Mem.head tl), ih (fun z hz => h z (List.Mem.tail y hz))⟩

def listSum : List Int → Int
  | [] => 0
  | x :: xs => x + listSum xs

theorem listSum_nonneg {xs : List Int} (h : ∀ x ∈ xs, 0 ≤ x) : 0 ≤ listSum xs := by
  induction xs with
  | nil =>
      simp [listSum]
  | cons y tl ih =>
      simp only [listSum]
      have hy : 0 ≤ y := h y (List.Mem.head tl)
      have htl : 0 ≤ listSum tl := ih (fun z hz => h z (List.Mem.tail y hz))
      omega

theorem listSum_eq_zero_iff_of_nonneg {xs : List Int} (h : ∀ x ∈ xs, 0 ≤ x) :
    listSum xs = 0 ↔ ∀ x ∈ xs, x = 0 := by
  induction xs with
  | nil =>
      simp [listSum]
  | cons y tl ih =>
      simp only [listSum]
      have hy : 0 ≤ y := h y (List.Mem.head tl)
      have htl_nn : ∀ z ∈ tl, 0 ≤ z := fun z hz => h z (List.Mem.tail y hz)
      have hsum_nn : 0 ≤ listSum tl := listSum_nonneg htl_nn
      constructor
      · intro hzero z hz
        have hy0 : y = 0 := by omega
        have htl0 : listSum tl = 0 := by omega
        cases hz with
        | head => exact hy0
        | tail _ hmem => exact (ih htl_nn).mp htl0 z hmem
      · intro hall
        have hy0 : y = 0 := hall y (List.Mem.head tl)
        have htl0 : listSum tl = 0 :=
          (ih htl_nn).mpr (fun z hz => hall z (List.Mem.tail y hz))
        omega

theorem listSum_le_of_pointwise {α : Type} (xs : List α) (f g : α → Int)
    (h : ∀ a ∈ xs, f a ≤ g a) :
    listSum (xs.map f) ≤ listSum (xs.map g) := by
  induction xs with
  | nil =>
      simp [listSum]
  | cons a tl ih =>
      simp only [List.map, listSum]
      have ha : f a ≤ g a := h a (List.Mem.head tl)
      have htl := ih (fun z hz => h z (List.Mem.tail a hz))
      omega

theorem listSum_add_map {α : Type} (xs : List α) (f g : α → Int) :
    listSum (xs.map (fun a => f a + g a)) = listSum (xs.map f) + listSum (xs.map g) := by
  induction xs with
  | nil =>
      simp [listSum]
  | cons a tl ih =>
      simp only [List.map, listSum, ih]
      omega

theorem listSum_scale_map {α : Type} (xs : List α) (c : Int) (f : α → Int) :
    listSum (xs.map (fun a => c * f a)) = c * listSum (xs.map f) := by
  induction xs with
  | nil =>
      simp [listSum]
  | cons a tl ih =>
      simp only [List.map, listSum, ih, Int.mul_add]

theorem int_mul_nonneg_of_nonneg {a b : Int} (ha : 0 ≤ a) (hb : 0 ≤ b) : 0 ≤ a * b :=
  Int.mul_nonneg ha hb

theorem int_mul_pos_of_pos {a b : Int} (ha : 0 < a) (hb : 0 < b) : 0 < a * b :=
  Int.mul_pos ha hb

end AuxLemmas

/-! ## Section 1: Cartwright--Hardie Support-Factor Fibrations & External Validity -/

section SupportFactorFibration

/-- A binary support-factor profile over `K` contextual ingredients in a policy fiber. -/
abbrev SupportProfile (K : Nat) := Fin K → Bool

/-- Pointwise inclusion order on support-factor profiles (`s₁ ⊆ s₂`). -/
def supportLe {K : Nat} (s₁ s₂ : SupportProfile K) : Prop :=
  ∀ k : Fin K, s₁ k = true → s₂ k = true

/-- A Cartwright--Hardie causal cake specifies required support factors, positive core
    mechanism gain (`betaCore > 0`), and non-negative implementation disruption or
    crowding-out harm (`deltaHarm >= 0`) incurred when required support is absent. -/
structure CausalCake (K : Nat) where
  required : SupportProfile K
  betaCore : Int
  deltaHarm : Int
  betaCore_pos : 0 < betaCore
  deltaHarm_nonneg : 0 ≤ deltaHarm

/-- Decidable check that a context fiber `s` supplies every required support factor. -/
def hasAllSupport {K : Nat} (req s : SupportProfile K) : Bool :=
  (List.finRange K).all (fun k => !req k || s k)

theorem mem_finRange_all {K : Nat} (k : Fin K) : k ∈ List.finRange K :=
  List.mem_finRange k

/-- **Theorem 1.1 (Support-Satisfaction Characterization):**
    `hasAllSupport req s = true` if and only if `supportLe req s`. -/
theorem hasAllSupport_iff {K : Nat} (req s : SupportProfile K) :
    hasAllSupport req s = true ↔ supportLe req s := by
  unfold hasAllSupport supportLe
  rw [List.all_eq_true]
  constructor
  · intro h k hreq
    have hk := h k (mem_finRange_all k)
    cases hr : req k <;> cases hs : s k <;> simp_all
  · intro h k _
    cases hr : req k
    · simp
    · have hs := h k hr
      simp [hs]

/-- Exact mechanistic Average Treatment Effect (`ATE`) realized by causal cake `C`
    in a context fiber with support profile `s`. -/
def cakeATE {K : Nat} (C : CausalCake K) (s : SupportProfile K) : Int :=
  if hasAllSupport C.required s then C.betaCore else -C.deltaHarm

/-- **Theorem 1.2 (Causal-Cake Activation Characterization):**
    The mechanistic ATE equals `C.betaCore` iff every required support factor is present. -/
theorem causalCake_active_iff {K : Nat} (C : CausalCake K) (s : SupportProfile K) :
    cakeATE C s = C.betaCore ↔ supportLe C.required s := by
  unfold cakeATE
  have hpos := C.betaCore_pos
  have hharm := C.deltaHarm_nonneg
  cases h : hasAllSupport C.required s
  · simp only [Bool.false_eq_true, ↓reduceIte]
    constructor
    · intro heq; omega
    · intro hsup
      have ht := (hasAllSupport_iff C.required s).mpr hsup
      simp [h] at ht
  · simp only [↓reduceIte, true_iff]
    exact (hasAllSupport_iff C.required s).mp h

/-- **Theorem 1.3 (External-Validity Non-Positivity Failure):**
    Even when a source RCT enjoys perfect internal validity (`cakeATE C s_src > 0`),
    missing any single required support factor `k` at target site `s_tgt` forces
    non-positive target efficacy (`cakeATE C s_tgt <= 0`). -/
theorem external_validity_zero_efficacy {K : Nat} (C : CausalCake K)
    (s_src s_tgt : SupportProfile K)
    (_hsrc : supportLe C.required s_src)
    (hmiss : ∃ k : Fin K, C.required k = true ∧ s_tgt k = false) :
    0 < cakeATE C s_src ∧ cakeATE C s_tgt ≤ 0 := by
  have hsrc_true : hasAllSupport C.required s_src = true :=
    (hasAllSupport_iff C.required s_src).mpr _hsrc
  have htgt_false : hasAllSupport C.required s_tgt = false := by
    cases h : hasAllSupport C.required s_tgt
    · rfl
    · exfalso
      have hall := (hasAllSupport_iff C.required s_tgt).mp h
      rcases hmiss with ⟨k, hreq, hsf⟩
      have hst := hall k hreq
      rw [hsf] at hst
      cases hst
  unfold cakeATE
  rw [hsrc_true, htgt_false]
  simp only [↓reduceIte, Bool.false_eq_true]
  exact ⟨C.betaCore_pos, by have := C.deltaHarm_nonneg; omega⟩

/-- **Theorem 1.4 (External-Validity Strict Sign Reversal):**
    When implementation disruption or opportunity harm is strictly positive
    (`C.deltaHarm > 0`), missing a required support factor strictly reverses the sign
    of the treatment effect from `ATE_src > 0` to `ATE_tgt < 0`. -/
theorem external_validity_sign_reversal {K : Nat} (C : CausalCake K)
    (s_src s_tgt : SupportProfile K)
    (hsrc : supportLe C.required s_src)
    (hmiss : ∃ k : Fin K, C.required k = true ∧ s_tgt k = false)
    (hharm_pos : 0 < C.deltaHarm) :
    0 < cakeATE C s_src ∧ cakeATE C s_tgt < 0 := by
  have hsrc_true : hasAllSupport C.required s_src = true :=
    (hasAllSupport_iff C.required s_src).mpr hsrc
  have htgt_false : hasAllSupport C.required s_tgt = false := by
    cases h : hasAllSupport C.required s_tgt
    · rfl
    · exfalso
      have hall := (hasAllSupport_iff C.required s_tgt).mp h
      rcases hmiss with ⟨k, hreq, hsf⟩
      have hst := hall k hreq
      rw [hsf] at hst
      cases hst
  unfold cakeATE
  rw [hsrc_true, htgt_false]
  simp only [↓reduceIte, Bool.false_eq_true]
  exact ⟨C.betaCore_pos, by omega⟩

/-- **Theorem 1.5 (Exact Support-Alignment Positive Transport):**
    Whenever both source and target fibers contain all required ingredients of cake `C`,
    mechanistic transport is exact (`cakeATE C s_tgt = cakeATE C s_src > 0`). -/
theorem exact_support_alignment_transport {K : Nat} (C : CausalCake K)
    (s_src s_tgt : SupportProfile K)
    (hsrc : supportLe C.required s_src)
    (htgt : supportLe C.required s_tgt) :
    cakeATE C s_tgt = cakeATE C s_src ∧ 0 < cakeATE C s_tgt := by
  have h1 := (hasAllSupport_iff C.required s_src).mpr hsrc
  have h2 := (hasAllSupport_iff C.required s_tgt).mpr htgt
  unfold cakeATE
  rw [h1, h2]
  simp only [↓reduceIte]
  exact ⟨trivial, C.betaCore_pos⟩

/-- **Theorem 1.6 (Support-Profile Monotonicity):**
    Adding support factors (`s₁ ⊆ s₂`) monotonically preserves or improves mechanistic ATE. -/
theorem support_monotone_effect {K : Nat} (C : CausalCake K)
    (s₁ s₂ : SupportProfile K) (hle : supportLe s₁ s₂) :
    cakeATE C s₁ ≤ cakeATE C s₂ := by
  unfold cakeATE
  cases h1 : hasAllSupport C.required s₁
  · cases h2 : hasAllSupport C.required s₂
    · simp only [Bool.false_eq_true, ↓reduceIte]; omega
    · simp only [Bool.false_eq_true, ↓reduceIte]
      have hp := C.betaCore_pos
      have hh := C.deltaHarm_nonneg
      omega
  · have hreq1 : supportLe C.required s₁ := (hasAllSupport_iff C.required s₁).mp h1
    have hreq2 : supportLe C.required s₂ := fun k hk => hle k (hreq1 k hk)
    have h2 : hasAllSupport C.required s₂ = true :=
      (hasAllSupport_iff C.required s₂).mpr hreq2
    rw [h2]
    simp only [↓reduceIte]
    omega

/-- **Theorem 1.7 (Subset Transport Soundness):**
    If a source site has active support (`cakeATE C s_src > 0`) and `s_src ⊆ s_tgt`,
    then positive efficacy transports automatically to `s_tgt`. -/
theorem support_subset_transport_sound {K : Nat} (C : CausalCake K)
    (s_src s_tgt : SupportProfile K)
    (hpos : 0 < cakeATE C s_src) (hsub : supportLe s_src s_tgt) :
    cakeATE C s_tgt = cakeATE C s_src := by
  have hle := support_monotone_effect C s_src s_tgt hsub
  unfold cakeATE at hpos ⊢
  cases h1 : hasAllSupport C.required s_src
  · rw [h1] at hpos
    simp only [Bool.false_eq_true, ↓reduceIte] at hpos
    have hh := C.deltaHarm_nonneg
    omega
  · have hreq1 := (hasAllSupport_iff C.required s_src).mp h1
    have hreq2 : supportLe C.required s_tgt := fun k hk => hsub k (hreq1 k hk)
    have h2 := (hasAllSupport_iff C.required s_tgt).mpr hreq2
    rw [h2]

/-- Equifinal disjunctive causal-cake family (Mackie/Cartwright INUS disjunction):
    policy efficacy activates if ANY alternative cake in `cakes` is fully supported. -/
def disjunctiveCakeATE {K : Nat} (cakes : List (CausalCake K)) (s : SupportProfile K) : Int :=
  listMaxNonneg (cakes.map (fun C => if hasAllSupport C.required s then C.betaCore else 0))

/-- **Theorem 1.8 (Equifinal Disjunctive INUS Activation):**
    If any cake `C ∈ cakes` has all required support factors satisfied in `s`, then the
    disjunctive causal-cake system yields at least `C.betaCore > 0`. -/
theorem equifinal_disjunctive_cake_activation {K : Nat} (cakes : List (CausalCake K))
    (C : CausalCake K) (s : SupportProfile K)
    (hmem : C ∈ cakes) (hsup : supportLe C.required s) :
    C.betaCore ≤ disjunctiveCakeATE cakes s := by
  unfold disjunctiveCakeATE
  have ht := (hasAllSupport_iff C.required s).mpr hsup
  have hmap : C.betaCore ∈ cakes.map (fun D => if hasAllSupport D.required s then D.betaCore else 0) := by
    have hm := List.mem_map_of_mem (f := fun D : CausalCake K =>
      if hasAllSupport D.required s then D.betaCore else 0) hmem
    simpa [ht] using hm
  exact listMaxNonneg_ge_mem hmap

/-- **Theorem 1.9 (Disjunctive Zero-Efficacy Under Universal Support Absence):**
    If every alternative causal cake in `cakes` is missing at least one required factor
    in `s`, then `disjunctiveCakeATE cakes s = 0`. -/
theorem disjunctive_cake_zero_when_all_missing {K : Nat} (cakes : List (CausalCake K))
    (s : SupportProfile K)
    (hnone : ∀ C ∈ cakes, ¬ supportLe C.required s) :
    disjunctiveCakeATE cakes s = 0 := by
  unfold disjunctiveCakeATE
  have hge := listMaxNonneg_nonneg (cakes.map (fun D => if hasAllSupport D.required s then D.betaCore else 0))
  have hle : listMaxNonneg (cakes.map (fun D => if hasAllSupport D.required s then D.betaCore else 0)) ≤ 0 := by
    apply listMaxNonneg_le_of_forall (by omega)
    intro v hv
    rw [List.mem_map] at hv
    rcases hv with ⟨D, hDmem, rfl⟩
    cases h : hasAllSupport D.required s
    · simp
    · exfalso
      exact hnone D hDmem ((hasAllSupport_iff D.required s).mp h)
  omega

/-- **Theorem 1.10 (Concrete Finite Witness of Perfect-RCT External-Validity Failure):**
    On a 3-factor institutional cake (`betaCore = 12`, `deltaHarm = 4`), a source RCT
    with all three factors achieves `ATE_src = +12`, whereas a target site missing
    factor 2 suffers strict sign reversal `ATE_tgt = -4`. -/
theorem finite_witness_perfect_rct_fails_target :
    ∃ (C : CausalCake 3) (s_src s_tgt : SupportProfile 3),
      cakeATE C s_src = 12 ∧ cakeATE C s_tgt = -4 := by
  let req : SupportProfile 3 := fun _ => true
  let C : CausalCake 3 := {
    required := req
    betaCore := 12
    deltaHarm := 4
    betaCore_pos := by omega
    deltaHarm_nonneg := by omega
  }
  let s_src : SupportProfile 3 := fun _ => true
  let s_tgt : SupportProfile 3 := fun k => k.val != 2
  refine ⟨C, s_src, s_tgt, ?_, ?_⟩
  · decide
  · decide

end SupportFactorFibration

/-! ## Section 2: Population-Support vs. Administrative Recording-Kernel (`kappa_R`) Separation -/

section RecordingKernelSeparation

/-- An affine administrative recording kernel `kappa_R(y) = scale * y + bias`
    mapping true latent policy effect `y` into an era-specific administrative measure. -/
structure RecordingKernel where
  scale : Int
  bias : Int
  scale_pos : 0 < scale

def RecordingKernel.apply (κ : RecordingKernel) (y : Int) : Int :=
  κ.scale * y + κ.bias

def RecordingKernel.id : RecordingKernel :=
  { scale := 1, bias := 0, scale_pos := by omega }

def RecordingKernel.comp (κ₂ κ₁ : RecordingKernel) : RecordingKernel :=
  { scale := κ₂.scale * κ₁.scale
    bias := κ₂.scale * κ₁.bias + κ₂.bias
    scale_pos := int_mul_pos_of_pos κ₂.scale_pos κ₁.scale_pos }

/-- **Theorem 2.1 (Recording-Kernel Composition Law):**
    Applying `κ₁` followed by `κ₂` equals applying the composite kernel `κ₂.comp κ₁`. -/
theorem recording_kernel_compose (κ₂ κ₁ : RecordingKernel) (y : Int) :
    κ₂.apply (κ₁.apply y) = (κ₂.comp κ₁).apply y := by
  unfold RecordingKernel.apply RecordingKernel.comp
  simp only [Int.mul_add, Int.mul_assoc, Int.add_assoc]

/-- Exact integer-scaled pullback relation: `(κ.apply y - κ.bias) = κ.scale * y`. -/
def calibratedPullbackScaled (κ : RecordingKernel) (y_obs : Int) : Int :=
  y_obs - κ.bias

/-- **Theorem 2.2 (Exact Recording-Kernel Left-Inverse Pullback):**
    Pulling back an observed reading `κ.apply y` recovers `κ.scale * y`, uniquely
    identifying latent `y` because `κ.scale > 0`. -/
theorem recording_kernel_left_inv (κ : RecordingKernel) (y₁ y₂ : Int)
    (h : calibratedPullbackScaled κ (κ.apply y₁) = calibratedPullbackScaled κ (κ.apply y₂)) :
    y₁ = y₂ := by
  unfold calibratedPullbackScaled RecordingKernel.apply at h
  have hmul : κ.scale * y₁ = κ.scale * y₂ := by omega
  have hne : κ.scale ≠ 0 := by have := κ.scale_pos; omega
  exact Int.eq_of_mul_eq_mul_left hne hmul

/-- **Theorem 2.3 (Recording-Kernel Drift Induces Spurious Heterogeneity):**
    Two sites with identical true mechanistic efficacy (`y_u = y_v = tau > 0`) under
    different recording kernels (`κ_u.bias ≠ κ_v.bias` with unit scale) display
    nonzero raw observed discrepancy, fooling naive pooling into diagnosing spurious
    treatment-effect heterogeneity. -/
theorem recording_drift_induces_spurious_heterogeneity
    (tau : Int) (κ_u κ_v : RecordingKernel)
    (hscale_u : κ_u.scale = 1) (hscale_v : κ_v.scale = 1)
    (hbias_neq : κ_u.bias ≠ κ_v.bias) :
    κ_u.apply tau ≠ κ_v.apply tau ∧
    intAbs (κ_u.apply tau - κ_v.apply tau) = intAbs (κ_u.bias - κ_v.bias) := by
  unfold RecordingKernel.apply
  rw [hscale_u, hscale_v]
  simp only [Int.one_mul]
  constructor
  · omega
  · have heq : tau + κ_u.bias - (tau + κ_v.bias) = κ_u.bias - κ_v.bias := by omega
    rw [heq]

/-- **Theorem 2.4 (Silent Compensation Masking of Support-Factor Failure):**
    A genuine support-factor sign reversal (`y_src > 0` while `y_tgt < 0`) is
    completely masked in raw observations whenever an administrative recording shift
    `b_tgt = y_src - y_tgt` offsets the missing-support drop, producing identical
    observed readings `κ_tgt.apply y_tgt = κ_src.apply y_src`. -/
theorem recording_bias_masks_support_failure (y_src y_tgt : Int)
    (hsrc : 0 < y_src) (htgt : y_tgt < 0) :
    ∃ (κ_src κ_tgt : RecordingKernel),
      κ_src.apply y_src = κ_tgt.apply y_tgt ∧
      0 < κ_tgt.apply y_tgt ∧
      y_tgt < 0 := by
  let κ_src : RecordingKernel := RecordingKernel.id
  let κ_tgt : RecordingKernel := {
    scale := 1
    bias := y_src - y_tgt
    scale_pos := by omega
  }
  refine ⟨κ_src, κ_tgt, ?_, ?_, htgt⟩
  · dsimp only [κ_src, κ_tgt, RecordingKernel.apply, RecordingKernel.id]
    simp only [Int.one_mul]; omega
  · dsimp only [κ_tgt, RecordingKernel.apply]
    simp only [Int.one_mul]; omega

/-- **Theorem 2.5 (Exact De-Conflation Pullback Invariance):**
    Cross-comparing two sites via calibrated cross-pullback `κ_v.scale * (obs_u - b_u)`
    versus `κ_u.scale * (obs_v - b_v)` holds with equality if and only if the underlying
    mechanistic causal effects coincide (`y_u = y_v`), independently of recording drift. -/
theorem deconflation_pullback_invariance (κ_u κ_v : RecordingKernel) (y_u y_v : Int) :
    κ_v.scale * calibratedPullbackScaled κ_u (κ_u.apply y_u) =
      κ_u.scale * calibratedPullbackScaled κ_v (κ_v.apply y_v) ↔
    y_u = y_v := by
  unfold calibratedPullbackScaled RecordingKernel.apply
  have hs1 : κ_u.scale * y_u + κ_u.bias - κ_u.bias = κ_u.scale * y_u := by omega
  have hs2 : κ_v.scale * y_v + κ_v.bias - κ_v.bias = κ_v.scale * y_v := by omega
  rw [hs1, hs2]
  have hprod_pos : 0 < κ_v.scale * κ_u.scale := int_mul_pos_of_pos κ_v.scale_pos κ_u.scale_pos
  have hprod_ne : κ_v.scale * κ_u.scale ≠ 0 := by omega
  constructor
  · intro heq
    have hcomm : κ_u.scale * (κ_v.scale * y_v) = (κ_v.scale * κ_u.scale) * y_v := by
      rw [← Int.mul_assoc, Int.mul_comm κ_u.scale κ_v.scale]
    have hlhs : κ_v.scale * (κ_u.scale * y_u) = (κ_v.scale * κ_u.scale) * y_u := by
      rw [← Int.mul_assoc]
    rw [hlhs, hcomm] at heq
    exact Int.eq_of_mul_eq_mul_left hprod_ne heq
  · intro hy
    subst hy
    rw [← Int.mul_assoc, ← Int.mul_assoc, Int.mul_comm κ_v.scale κ_u.scale]

/-- **Theorem 2.6 (Three-Factor Orthogonality Witness):**
    Constructive 4-cell witness `(support × kernel)` separating:
    (0,0) aligned & calibrated, (0,1) aligned & drifted, (1,0) missing-support & calibrated,
    (1,1) missing-support & adversarially compensated. -/
theorem three_factor_orthogonality_witness :
    ∃ (C : CausalCake 2) (s_full s_miss : SupportProfile 2)
      (κ_cal κ_drift κ_mask : RecordingKernel),
      cakeATE C s_full = 10 ∧
      cakeATE C s_miss = -5 ∧
      κ_cal.apply (cakeATE C s_full) = 10 ∧
      κ_drift.apply (cakeATE C s_full) = 18 ∧
      κ_cal.apply (cakeATE C s_miss) = -5 ∧
      κ_mask.apply (cakeATE C s_miss) = 10 := by
  let C : CausalCake 2 := {
    required := fun _ => true
    betaCore := 10
    deltaHarm := 5
    betaCore_pos := by omega
    deltaHarm_nonneg := by omega
  }
  let s_full : SupportProfile 2 := fun _ => true
  let s_miss : SupportProfile 2 := fun k => k.val == 0
  let κ_cal : RecordingKernel := RecordingKernel.id
  let κ_drift : RecordingKernel := { scale := 1, bias := 8, scale_pos := by omega }
  let κ_mask : RecordingKernel := { scale := 1, bias := 15, scale_pos := by omega }
  refine ⟨C, s_full, s_miss, κ_cal, κ_drift, κ_mask, ?_, ?_, ?_, ?_, ?_, ?_⟩ <;> decide

/-- **Theorem 2.7 (Identical Latent Mechanism Implies Observed Discrepancy Equals Kernel Mismatch):**
    Under identical latent policy effect `y`, observed raw difference vanishes iff
    the two recording kernels evaluate identically at `y`. -/
theorem identical_mech_different_obs_iff_kernel_mismatch
    (κ_u κ_v : RecordingKernel) (y : Int) :
    κ_u.apply y - κ_v.apply y = 0 ↔ (κ_u.scale - κ_v.scale) * y + (κ_u.bias - κ_v.bias) = 0 := by
  unfold RecordingKernel.apply
  rw [Int.sub_mul]
  omega

/-- **Theorem 2.8 (Scale-Only Drift Multiplies Observed Magnitude):**
    With zero additive bias, doubling the administrative scale doubles the apparent
    raw treatment effect without altering the underlying policy mechanism. -/
theorem scale_drift_amplifies_raw_effect (y : Int) (κ : RecordingKernel)
    (hbias : κ.bias = 0) :
    κ.apply y = κ.scale * y := by
  unfold RecordingKernel.apply
  rw [hbias]
  omega

end RecordingKernelSeparation

/-! ## Section 3: Cellular-Sheaf Connecting Class (`delta`) & Robinson Consistency Radius -/

section CellularSheafFusion

/-- A cellular-sheaf bridge edge between two policy contexts `u` and `v`, carrying
    linear restriction weights `rho_u`, `rho_v` (modeling crosswalk/transport bridges)
    and a strictly positive calibration tolerance `tol > 0`. -/
structure SheafEdge (V : Type) where
  src : V
  tgt : V
  rhoSrc : Int
  rhoTgt : Int
  tol : Int
  tol_pos : 0 < tol

/-- A 0-cochain assignment `x : V → Int` assigns a local effect-size or state reading
    to every context vertex `v`. -/
abbrev Assignment (V : Type) := V → Int

/-- Coboundary (connecting-class) discrepancy along bridge edge `e`. -/
def coboundary {V : Type} (e : SheafEdge V) (x : Assignment V) : Int :=
  e.rhoTgt * x e.tgt - e.rhoSrc * x e.src

/-- Unnormalized absolute edge discrepancy `|delta(x)_e|`. -/
def edgeDiscrepancy {V : Type} (e : SheafEdge V) (x : Assignment V) : Int :=
  intAbs (coboundary e x)

/-- Calibrated integer Robinson consistency radius (numerator-scaled by edge tolerance):
    `max_{e ∈ edges} |delta(x)_e|`. -/
def robinsonRadius {V : Type} (edges : List (SheafEdge V)) (x : Assignment V) : Int :=
  listMaxNonneg (edges.map (fun e => edgeDiscrepancy e x))

/-- Quadratic cellular-sheaf harmonic energy `sum_{e ∈ edges} (delta(x)_e)^2`. -/
def sheafEnergy {V : Type} (edges : List (SheafEdge V)) (x : Assignment V) : Int :=
  listSum (edges.map (fun e => coboundary e x * coboundary e x))

/-- Predicate asserting that assignment `x` is a global section (`x ∈ H⁰(G; F) = ker delta`). -/
def isGlobalSection {V : Type} (edges : List (SheafEdge V)) (x : Assignment V) : Prop :=
  ∀ e ∈ edges, coboundary e x = 0

/-- **Theorem 3.1 (Robinson Consistency Radius Non-Negativity):** -/
theorem robinson_radius_nonneg {V : Type} (edges : List (SheafEdge V)) (x : Assignment V) :
    0 ≤ robinsonRadius edges x :=
  listMaxNonneg_nonneg _

/-- **Theorem 3.2 (Global-Section Exactness):**
    The Robinson consistency radius vanishes if and only if `x` is a globally consistent
    sheaf section (`delta(x)_e = 0` on every evidence bridge). -/
theorem robinson_radius_zero_iff_global_section {V : Type}
    (edges : List (SheafEdge V)) (x : Assignment V) :
    robinsonRadius edges x = 0 ↔ isGlobalSection edges x := by
  unfold robinsonRadius isGlobalSection
  constructor
  · intro hzero e he
    have hmem : edgeDiscrepancy e x ∈ edges.map (fun d => edgeDiscrepancy d x) :=
      List.mem_map_of_mem he
    have hle : edgeDiscrepancy e x ≤ 0 := by
      have h1 := listMaxNonneg_ge_mem hmem
      omega
    have hnn : 0 ≤ edgeDiscrepancy e x := intAbs_nonneg _
    have habs0 : edgeDiscrepancy e x = 0 := by omega
    exact (intAbs_eq_zero_iff (coboundary e x)).mp habs0
  · intro hsec
    have hnn := listMaxNonneg_nonneg (edges.map (fun e => edgeDiscrepancy e x))
    have hle : listMaxNonneg (edges.map (fun e => edgeDiscrepancy e x)) ≤ 0 := by
      apply listMaxNonneg_le_of_forall (by omega)
      intro v hv
      rw [List.mem_map] at hv
      rcases hv with ⟨e, he, rfl⟩
      unfold edgeDiscrepancy
      rw [hsec e he, intAbs_zero]
      omega
    omega

/-- **Theorem 3.3 (Sheaf Energy Vanishing Equivalence):**
    The quadratic sheaf Laplacian energy vanishes iff `x` is a global section. -/
theorem sheaf_energy_zero_iff_coboundary_zero {V : Type}
    (edges : List (SheafEdge V)) (x : Assignment V) :
    sheafEnergy edges x = 0 ↔ isGlobalSection edges x := by
  unfold sheafEnergy isGlobalSection
  have hsq_nn : ∀ v ∈ edges.map (fun e => coboundary e x * coboundary e x), 0 ≤ v := by
    intro v hv
    rw [List.mem_map] at hv
    rcases hv with ⟨e, _, rfl⟩
    by_cases hc : 0 ≤ coboundary e x
    · exact Int.mul_nonneg hc hc
    · have hneg : 0 ≤ -coboundary e x := by omega
      have hsq : (-coboundary e x) * (-coboundary e x) = coboundary e x * coboundary e x := by
        simp [Int.neg_mul, Int.mul_neg]
      rw [← hsq]
      exact Int.mul_nonneg hneg hneg
  rw [listSum_eq_zero_iff_of_nonneg hsq_nn]
  constructor
  · intro hall e he
    have h0 := hall (coboundary e x * coboundary e x) (List.mem_map_of_mem he)
    rcases Int.mul_eq_zero.mp h0 with h | h <;> exact h
  · intro hsec v hv
    rw [List.mem_map] at hv
    rcases hv with ⟨e, he, rfl⟩
    rw [hsec e he]
    simp

/-- **Theorem 3.4 (Coboundary Linearity & Sub-Additivity):**
    Edge discrepancy satisfies the triangle inequality under assignment perturbation. -/
theorem robinson_radius_triangle_bound {V : Type} (e : SheafEdge V)
    (x y : Assignment V) :
    edgeDiscrepancy e (fun v => x v + y v) ≤ edgeDiscrepancy e x + edgeDiscrepancy e y := by
  unfold edgeDiscrepancy coboundary
  have hlin : e.rhoTgt * (x e.tgt + y e.tgt) - e.rhoSrc * (x e.src + y e.src) =
      (e.rhoTgt * x e.tgt - e.rhoSrc * x e.src) + (e.rhoTgt * y e.tgt - e.rhoSrc * y e.src) := by
    rw [Int.mul_add, Int.mul_add]
    omega
  rw [hlin]
  exact intAbs_add_le _ _

/-- **Theorem 3.5 (Robinson Minimum Repair Distortion Lower Bound):**
    On any unit-restriction bridge (`rhoSrc = 1, rhoTgt = 1`), forcing a globally
    consistent section `y` (`coboundary e y = 0`) from an inconsistent assignment `x`
    requires distortion `|x(src) - y(src)| + |x(tgt) - y(tgt)| >= |delta(x)_e|`. -/
theorem robinson_distortion_lower_bound {V : Type} (e : SheafEdge V)
    (hsrc : e.rhoSrc = 1) (htgt : e.rhoTgt = 1)
    (x y : Assignment V) (hy : coboundary e y = 0) :
    edgeDiscrepancy e x ≤ intAbs (x e.tgt - y e.tgt) + intAbs (x e.src - y e.src) := by
  unfold edgeDiscrepancy
  unfold coboundary at hy ⊢
  rw [hsrc, htgt] at hy ⊢
  simp only [Int.one_mul] at hy ⊢
  have hdecomp : x e.tgt - x e.src = (x e.tgt - y e.tgt) + (y e.src - x e.src) := by omega
  rw [hdecomp]
  have htri := intAbs_add_le (x e.tgt - y e.tgt) (y e.src - x e.src)
  rw [intAbs_sub_symm (y e.src) (x e.src)] at htri
  exact htri

/-- Weighted scalar pooling numerator for two local context estimates `(x_u, x_v)`
    with positive inverse-variance weights `(w_u, w_v)`. -/
def twoSitePoolNum (w_u w_v x_u x_v : Int) : Int :=
  w_u * x_u + w_v * x_v

/-- **Theorem 3.6 (Scalar Pooling Contradiction Masking):**
    Equal-weight scalar pooling maps two strongly contradictory local context fibers
    `(+Delta, -Delta)` with `Delta > 0` to an exact zero pooled effect (`0`), completely
    discarding the nonzero connecting-class obstruction `|delta(x)| = 2 * Delta`. -/
theorem pooled_average_masks_contradiction (w Delta : Int) (_hw : 0 < w) (hD : 0 < Delta) :
    twoSitePoolNum w w Delta (-Delta) = 0 ∧
    intAbs (Delta - (-Delta)) = 2 * Delta ∧
    0 < intAbs (Delta - (-Delta)) := by
  unfold twoSitePoolNum intAbs
  have hzero : w * Delta + w * (-Delta) = 0 := by
    rw [Int.mul_neg]; omega
  refine ⟨hzero, ?_, ?_⟩
  · split <;> omega
  · split <;> omega

/-- **Theorem 3.7 (Weighted-Pool False Positivity Witness):**
    When a high-precision source RCT (`w_u = 9, x_u = +10`) is pooled with a smaller
    contradictory target observational panel (`w_v = 1, x_v = -10`), scalar pooling
    yields a strongly positive composite numerator (`+80 > 0`) despite a massive
    sheaf obstruction (`|delta| = 20`) and strictly negative target efficacy! -/
theorem weighted_pool_false_positivity_witness :
    twoSitePoolNum 9 1 10 (-10) = 80 ∧
    0 < twoSitePoolNum 9 1 10 (-10) ∧
    intAbs (10 - (-10)) = 20 := by
  decide

/-- **Theorem 3.8 (Single-Edge Obstruction Witness Forces Positive Robinson Radius):**
    If any bridge edge in an evidence graph has nonzero coboundary, the global
    Robinson consistency radius is strictly positive. -/
theorem nonzero_edge_forces_positive_robinson_radius {V : Type}
    (edges : List (SheafEdge V)) (x : Assignment V)
    (e : SheafEdge V) (he : e ∈ edges) (hne : coboundary e x ≠ 0) :
    0 < robinsonRadius edges x := by
  have hpos : 0 < edgeDiscrepancy e x := by
    unfold edgeDiscrepancy intAbs
    split <;> omega
  have hge : edgeDiscrepancy e x ≤ robinsonRadius edges x :=
    listMaxNonneg_ge_mem (List.mem_map_of_mem he)
  omega

end CellularSheafFusion

/-! ## Section 4: Dual-Verdict Warrant Algebra & Horizon-Stratified Mortal Warrants -/

section DualVerdictWarrants

/-- Qualitative epistemic standing strictly decoupled from effect-size magnitude. -/
inductive EpistemicStanding where
  | untenable
  | arguable
  | clear
  deriving DecidableEq, Repr

def standingRank : EpistemicStanding → Nat
  | .untenable => 0
  | .arguable  => 1
  | .clear     => 2

def standingLe (a b : EpistemicStanding) : Prop :=
  standingRank a ≤ standingRank b

/-- **Theorem 4.1 (Epistemic Standing Linear Order):**
    `standingLe` is reflexive, antisymmetric, transitive, and total. -/
theorem dual_verdict_standing_total_order :
    (∀ a, standingLe a a) ∧
    (∀ a b, standingLe a b → standingLe b a → a = b) ∧
    (∀ a b c, standingLe a b → standingLe b c → standingLe a c) ∧
    (∀ a b, standingLe a b ∨ standingLe b a) := by
  refine ⟨?_, ?_, ?_, ?_⟩
  · intro a; unfold standingLe; omega
  · intro a b h1 h2; cases a <;> cases b <;> simp [standingLe, standingRank] at h1 h2 <;> rfl
  · intro a b c h1 h2; unfold standingLe at *; omega
  · intro a b; unfold standingLe; omega

/-- Quantitative partial-identification effect interval `[lo, hi]`. -/
structure EffectInterval where
  lo : Int
  hi : Int
  valid : lo ≤ hi

/-- A Dual-Verdict contextual transport warrant separates qualitative epistemic standing,
    quantitative Manski-style effect bounds, and validity expiry metadata. -/
structure DualVerdictWarrant where
  standing : EpistemicStanding
  interval : EffectInterval
  scaleCeiling : Int
  horizonQuarters : Nat

/-- Calibrated standing classifier combining support-factor verification, recording-kernel
    calibration status, and Robinson consistency radius against thresholds `tauClear < tauArg`. -/
def classifyStanding (supportVerified kernelCalibrated : Bool)
    (robRadius tauClear tauArg : Int) : EpistemicStanding :=
  if !supportVerified then
    .untenable
  else if !kernelCalibrated then
    if robRadius ≤ tauArg then .arguable else .untenable
  else if robRadius ≤ tauClear then
    .clear
  else if robRadius ≤ tauArg then
    .arguable
  else
    .untenable

/-- **Theorem 4.2 (Monotone Downgrade Under Missing Support Factors):**
    Whenever target support factors fail verification (`supportVerified = false`),
    epistemic standing is forced unconditionally to `untenable` regardless of how small
    the Robinson radius or how large the source RCT estimate is. -/
theorem downgrade_on_missing_support (kernelCalibrated : Bool)
    (robRadius tauClear tauArg : Int) :
    classifyStanding false kernelCalibrated robRadius tauClear tauArg = .untenable := by
  simp [classifyStanding]

/-- **Theorem 4.3 (Monotone Downgrade Under High Robinson Consistency Radius):**
    Whenever the cross-modality Robinson consistency radius exceeds `tauArg`,
    epistemic standing is forced to `untenable` regardless of support verification. -/
theorem downgrade_on_high_robinson_radius (supportVerified kernelCalibrated : Bool)
    (robRadius tauClear tauArg : Int) (htau : tauClear ≤ tauArg) (hhigh : tauArg < robRadius) :
    classifyStanding supportVerified kernelCalibrated robRadius tauClear tauArg = .untenable := by
  unfold classifyStanding
  cases supportVerified
  · simp
  · cases kernelCalibrated
    · have hnot : ¬ robRadius ≤ tauArg := by omega
      simp [hnot]
    · have hnot1 : ¬ robRadius ≤ tauClear := by omega
      have hnot2 : ¬ robRadius ≤ tauArg := by omega
      simp [hnot1, hnot2]

/-- **Theorem 4.4 (Clear Standing Certifies Full Alignment & Calibrated Consistency):**
    A `clear` epistemic verdict entails verified target support factors, calibrated
    recording kernels, and Robinson radius bounded by `tauClear`. -/
theorem clear_verdict_implies_full_alignment (supportVerified kernelCalibrated : Bool)
    (robRadius tauClear tauArg : Int)
    (hclear : classifyStanding supportVerified kernelCalibrated robRadius tauClear tauArg = .clear) :
    supportVerified = true ∧ kernelCalibrated = true ∧ robRadius ≤ tauClear := by
  unfold classifyStanding at hclear
  cases supportVerified
  · simp at hclear
  · cases kernelCalibrated
    · simp only [Bool.not_true, Bool.false_eq_true, ↓reduceIte, Bool.not_false] at hclear
      split at hclear <;> cases hclear
    · simp only [Bool.not_true, Bool.false_eq_true, ↓reduceIte] at hclear
      by_cases hle : robRadius ≤ tauClear
      · exact ⟨rfl, rfl, hle⟩
      · simp only [hle, ↓reduceIte] at hclear
        split at hclear <;> cases hclear

/-- Manski-style partial-identification interval constructed around source estimate
    `tauSrc` with support-uncertainty lower floor `-harmBound` and drift margin `margin`. -/
def transportInterval (supportVerified : Bool) (tauSrc harmBound margin : Int)
    (hm : 0 ≤ margin) (hord : -harmBound ≤ tauSrc) : EffectInterval :=
  if supportVerified then
    { lo := tauSrc - margin, hi := tauSrc + margin, valid := by omega }
  else
    { lo := -harmBound - margin, hi := tauSrc + margin, valid := by omega }

/-- **Theorem 4.5 (Partial-Identification Interval Soundness):**
    For any causal cake `C`, whenever `tauSrc = C.betaCore` and `harmBound ≥ C.deltaHarm`,
    the emitted `transportInterval` provably contains the true target `cakeATE C s_tgt`
    both when support is verified (`supportLe C.required s_tgt`) and when support is
    unverified! -/
theorem verdict_interval_soundness_contains_true_target {K : Nat}
    (C : CausalCake K) (s_tgt : SupportProfile K)
    (supportVerified : Bool) (harmBound margin : Int)
    (hm : 0 ≤ margin)
    (hhb : C.deltaHarm ≤ harmBound)
    (hver : supportVerified = true → supportLe C.required s_tgt) :
    let hord : -harmBound ≤ C.betaCore := by
      have hp := C.betaCore_pos; have hd := C.deltaHarm_nonneg; omega
    let I := transportInterval supportVerified C.betaCore harmBound margin hm hord
    I.lo ≤ cakeATE C s_tgt ∧ cakeATE C s_tgt ≤ I.hi := by
  intro hord I
  unfold I transportInterval cakeATE
  cases supportVerified
  · simp only [Bool.false_eq_true, ↓reduceIte]
    have hp := C.betaCore_pos
    have hd := C.deltaHarm_nonneg
    cases hasAllSupport C.required s_tgt <;> simp <;> omega
  · simp only [↓reduceIte]
    have hsup := hver rfl
    have ht := (hasAllSupport_iff C.required s_tgt).mpr hsup
    rw [ht]
    simp only [↓reduceIte]
    omega

/-- **Theorem 4.6 (Mortal-Warrant Expiry on Live Telemetry Drift or Horizon Lapse):**
    A horizon-stratified mortal warrant expires (dropping from `clear` to `arguable`
    or `untenable`) whenever elapsed time exceeds `horizonQuarters` or live telemetry
    drift exceeds `tauClear`. -/
def liveWarrantStanding (w : DualVerdictWarrant) (elapsedQuarters : Nat)
    (liveDrift tauClear tauArg : Int) : EpistemicStanding :=
  if w.horizonQuarters < elapsedQuarters then
    if liveDrift ≤ tauArg then .arguable else .untenable
  else if liveDrift ≤ tauClear then
    w.standing
  else if liveDrift ≤ tauArg then
    .arguable
  else
    .untenable

theorem mortal_warrant_expiry_on_drift (w : DualVerdictWarrant)
    (elapsedQuarters : Nat) (liveDrift tauClear tauArg : Int)
    (h_expired : w.horizonQuarters < elapsedQuarters ∨ tauClear < liveDrift) :
    liveWarrantStanding w elapsedQuarters liveDrift tauClear tauArg ≠ .clear := by
  unfold liveWarrantStanding
  rcases h_expired with htime | hdrift
  · simp only [htime, ↓reduceIte]
    split <;> decide
  · by_cases ht : w.horizonQuarters < elapsedQuarters
    · simp only [ht, ↓reduceIte]; split <;> decide
    · have hnot : ¬ liveDrift ≤ tauClear := by omega
      simp only [ht, hnot, ↓reduceIte]
      split <;> decide

end DualVerdictWarrants

/-! ## Section 5: Scale-Up General-Equilibrium Feedback & Homogeneous Classical Reduction -/

section ScaleUpAndClassicalReduction

/-- Linearized scale-up general-equilibrium treatment effect at integer scale level
    `phi >= 0` (e.g. percentage points `0..100`) with crowding-out slope `gammaGE >= 0`. -/
def scaleUpATE (betaCore gammaGE phi : Int) : Int :=
  betaCore - gammaGE * phi

/-- **Theorem 5.1 (Scale-Up Lipschitz Deviation Bound):**
    The deviation between pilot scale `phi0` and deployment scale `phi` is bounded
    by `gammaGE * |phi - phi0|`. -/
theorem scale_up_lipschitz_error_bound (betaCore gammaGE phi0 phi : Int)
    (hgam : 0 ≤ gammaGE) :
    intAbs (scaleUpATE betaCore gammaGE phi - scaleUpATE betaCore gammaGE phi0) =
      gammaGE * intAbs (phi - phi0) := by
  unfold scaleUpATE intAbs
  have hdiff : betaCore - gammaGE * phi - (betaCore - gammaGE * phi0) =
      -(gammaGE * (phi - phi0)) := by
    rw [Int.mul_sub]; omega
  rw [hdiff]
  by_cases hp : 0 ≤ phi - phi0
  · have hmul : 0 ≤ gammaGE * (phi - phi0) := Int.mul_nonneg hgam hp
    simp only [hp, ↓reduceIte]
    split <;> omega
  · have hneg : 0 ≤ -(phi - phi0) := by omega
    have hmul : 0 ≤ gammaGE * -(phi - phi0) := Int.mul_nonneg hgam hneg
    have hrew : -(gammaGE * (phi - phi0)) = gammaGE * -(phi - phi0) := by
      rw [Int.mul_neg]
    rw [hrew]
    simp only [hp, ↓reduceIte]
    split <;> omega

/-- **Theorem 5.2 (Scale-Up Crowding-Out Sign-Reversal Witness):**
    A pilot policy positive at small scale (`phi = 2`, `ATE = +18`) reverses strictly
    negative at full scale (`phi = 80`, `ATE = -60`) under crowding-out slope `gammaGE = 1`. -/
theorem scale_up_sign_reversal_witness :
    scaleUpATE 20 1 2 = 18 ∧
    0 < scaleUpATE 20 1 2 ∧
    scaleUpATE 20 1 80 = -60 ∧
    scaleUpATE 20 1 80 < 0 := by
  decide

/-- **Theorem 5.3 (Scale Validity Ceiling Preserves Positive Target Efficacy):**
    Whenever deployment scale `phi` stays strictly below `phiMax` satisfying
    `gammaGE * phiMax < betaCore`, target efficacy remains strictly positive. -/
theorem validity_ceiling_preserves_positivity (betaCore gammaGE phi phiMax : Int)
    (hgam : 0 ≤ gammaGE) (hphi : phi ≤ phiMax) (hceil : gammaGE * phiMax < betaCore) :
    0 < scaleUpATE betaCore gammaGE phi := by
  unfold scaleUpATE
  have hsub : 0 ≤ phiMax - phi := by omega
  have hmul : 0 ≤ gammaGE * (phiMax - phi) := Int.mul_nonneg hgam hsub
  rw [Int.mul_sub] at hmul
  omega

/-- **Theorem 5.4 (Horizon-Stratified Revalidation Safety):**
    If post-deployment drift after `t` quarters is bounded by `lambda * t` and
    `betaCore > gammaGE * phi + lambda * h`, then the policy remains strictly positive
    throughout the declared validity horizon `t <= h`. -/
theorem horizon_stratified_revalidation_sound (betaCore gammaGE phi lam t h : Int)
    (hlam : 0 ≤ lam) (ht : t ≤ h) (hsafe : gammaGE * phi + lam * h < betaCore) :
    0 < betaCore - gammaGE * phi - lam * t := by
  have hsub : 0 ≤ h - t := by omega
  have hmul : 0 ≤ lam * (h - t) := Int.mul_nonneg hlam hsub
  rw [Int.mul_sub] at hmul
  omega

/-- **Theorem 5.5 (Homogeneous Stationary Classical Reduction):**
    When all sites satisfy required support factors, recording kernels are identity
    (`scale = 1, bias = 0`), and general-equilibrium scale-up distortion vanishes
    (`gammaGE = 0`), every site observes identical true efficacy `C.betaCore`, so
    the cellular-sheaf coboundary vanishes identically (`robinsonRadius = 0`) and
    classical fixed-effects pooling is algebraically exact. -/
theorem homogeneous_stationary_reduction_exact {K : Nat} (C : CausalCake K)
    (sites : Nat → SupportProfile K)
    (edges : List (SheafEdge Nat))
    (hall_sup : ∀ v, supportLe C.required (sites v))
    (hunit_edges : ∀ e ∈ edges, e.rhoSrc = 1 ∧ e.rhoTgt = 1) :
    let obs : Assignment Nat := fun v =>
      RecordingKernel.id.apply (scaleUpATE (cakeATE C (sites v)) 0 100)
    (∀ v, obs v = C.betaCore) ∧ robinsonRadius edges obs = 0 := by
  intro obs
  have hconst : ∀ v, obs v = C.betaCore := by
    intro v
    unfold obs RecordingKernel.apply RecordingKernel.id scaleUpATE cakeATE
    have ht := (hasAllSupport_iff C.required (sites v)).mpr (hall_sup v)
    rw [ht]
    simp
  refine ⟨hconst, ?_⟩
  rw [robinson_radius_zero_iff_global_section]
  intro e he
  rcases hunit_edges e he with ⟨hs, ht⟩
  unfold coboundary
  rw [hs, ht, hconst e.tgt, hconst e.src]
  omega

end ScaleUpAndClassicalReduction

/-! ## Section 6: Permanent Political Neutrality (Pareto Non-Scalarizability) & Blackwell Pilot `VoI` -/

section PoliticalNeutralityAndVoI

/-- Multi-dimensional welfare outcome vector across `d` neutral criteria
    (e.g., mean gain, subgroup equity floor, fiscal efficiency, variance resilience). -/
abbrev PolicyVector (d : Nat) := Fin d → Int

/-- Weak Pareto dominance (`p >= q` in every criterion). -/
def paretoGe {d : Nat} (p q : PolicyVector d) : Prop :=
  ∀ i : Fin d, q i ≤ p i

/-- Strict Pareto dominance (`p >= q` everywhere and `p > q` in at least one criterion). -/
def paretoDominates {d : Nat} (p q : PolicyVector d) : Prop :=
  paretoGe p q ∧ ∃ i : Fin d, q i < p i

/-- Two policies are strictly Pareto-incomparable when `p` beats `q` on some criterion `i`
    and `q` beats `p` on another criterion `j`. -/
def paretoIncomparable {d : Nat} (p q : PolicyVector d) : Prop :=
  (∃ i : Fin d, q i < p i) ∧ (∃ j : Fin d, p j < q j)

/-- **Theorem 6.1 (Strict Pareto Dominance Irreflexivity):** -/
theorem pareto_dominance_irrefl {d : Nat} (p : PolicyVector d) :
    ¬ paretoDominates p p := by
  intro h
  rcases h.2 with ⟨i, hi⟩
  omega

/-- **Theorem 6.2 (Strict Pareto Dominance Transitivity):** -/
theorem pareto_dominance_trans {d : Nat} (p q r : PolicyVector d)
    (hpq : paretoDominates p q) (hqr : paretoDominates q r) :
    paretoDominates p r := by
  refine ⟨fun i => Int.le_trans (hqr.1 i) (hpq.1 i), ?_⟩
  rcases hpq.2 with ⟨i, hi⟩
  have hri : r i ≤ q i := hqr.1 i
  exact ⟨i, by omega⟩

/-- Linear scalar composite score under weight vector `w : Fin d → Int`. -/
def scalarScore {d : Nat} (w : PolicyVector d) (p : PolicyVector d) : Int :=
  listSum ((List.finRange d).map (fun i => w i * p i))

theorem listSum_finRange_single_bump {d : Nat} (k : Fin d) (M : Int) (f : Fin d → Int) :
    listSum ((List.finRange d).map (fun i => (if i = k then M + 1 else 1) * f i)) =
      M * f k + listSum ((List.finRange d).map f) := by
  have hrew : ∀ i : Fin d, (if i = k then M + 1 else 1) * f i =
      (if i = k then M * f k else 0) + f i := by
    intro i
    by_cases h : i = k
    · subst h; simp only [↓reduceIte, Int.add_mul, Int.one_mul]
    · simp only [h, ↓reduceIte, Int.one_mul]; omega
  have hmap : (List.finRange d).map (fun i => (if i = k then M + 1 else 1) * f i) =
      (List.finRange d).map (fun i => (if i = k then M * f k else 0) + f i) := by
    apply List.map_congr_left
    intro i _
    exact hrew i
  rw [hmap, listSum_add_map]
  suffices hdelta : listSum ((List.finRange d).map (fun i => if i = k then M * f k else 0)) = M * f k by
    omega
  have hnodup : (List.finRange d).Nodup := List.nodup_finRange d
  have hmem : k ∈ List.finRange d := List.mem_finRange k
  clear hrew hmap
  generalize hL : List.finRange d = L at hnodup hmem
  clear hL
  induction L with
  | nil =>
      cases hmem
  | cons a tl ih =>
      simp only [List.map, listSum]
      rw [List.nodup_cons] at hnodup
      rcases hnodup with ⟨ha_not, htl_nodup⟩
      cases hmem with
      | head =>
          simp only [↓reduceIte]
          have htl_zero : listSum (tl.map (fun i => if i = k then M * f k else 0)) = 0 := by
            have hall0 : ∀ v ∈ tl.map (fun i => if i = k then M * f k else 0), v = 0 := by
              intro v hv
              rw [List.mem_map] at hv
              rcases hv with ⟨x, hx, rfl⟩
              have hne : x ≠ k := fun heq => ha_not (heq ▸ hx)
              simp [hne]
            have hnn : ∀ v ∈ tl.map (fun i => if i = k then M * f k else 0), 0 ≤ v := by
              intro v hv; rw [hall0 v hv]; omega
            exact (listSum_eq_zero_iff_of_nonneg hnn).mpr hall0
          omega
      | tail _ hmem_tl =>
          have hne : a ≠ k := fun heq => ha_not (heq ▸ hmem_tl)
          simp only [hne, ↓reduceIte]
          have hrec := ih htl_nodup hmem_tl
          omega

/-- **Theorem 6.3 (Universal Positive-Weight Scalar Rank-Reversal Theorem):**
    For ANY two Pareto-incomparable policy vectors `p, q : PolicyVector d`, there exist
    strictly positive weight vectors `w₁, w₂` (`∀ k, 0 < w₁ k` and `∀ k, 0 < w₂ k`)
    such that `scalarScore w₁ p > scalarScore w₁ q` AND `scalarScore w₂ p < scalarScore w₂ q`!
    Thus every scalar policy leaderboard embeds a covert normative weight choice that
    can flip rankings arbitrarily across legitimate positive value weights. -/
theorem pareto_incomparable_weight_reversal {d : Nat} (p q : PolicyVector d)
    (hinc : paretoIncomparable p q) :
    ∃ (w₁ w₂ : PolicyVector d),
      (∀ k : Fin d, 0 < w₁ k) ∧
      (∀ k : Fin d, 0 < w₂ k) ∧
      scalarScore w₁ q < scalarScore w₁ p ∧
      scalarScore w₂ p < scalarScore w₂ q := by
  rcases hinc with ⟨⟨i, hi⟩, ⟨j, hj⟩⟩
  let diffSum : Int := listSum ((List.finRange d).map (fun k => p k - q k))
  let M : Int := intAbs diffSum + 1
  have hMpos : 0 < M := by
    have hnn := intAbs_nonneg diffSum
    omega
  let w₁ : PolicyVector d := fun k => if k = i then M + 1 else 1
  let w₂ : PolicyVector d := fun k => if k = j then M + 1 else 1
  refine ⟨w₁, w₂, ?_, ?_, ?_, ?_⟩
  · intro k; unfold w₁; split <;> omega
  · intro k; unfold w₂; split <;> omega
  · have hsub : scalarScore w₁ p - scalarScore w₁ q =
        listSum ((List.finRange d).map (fun k => w₁ k * (p k - q k))) := by
      unfold scalarScore
      have hrew : ∀ k : Fin d, w₁ k * p k = w₁ k * (p k - q k) + w₁ k * q k := by
        intro k; rw [Int.mul_sub]; omega
      have hmap : (List.finRange d).map (fun k => w₁ k * p k) =
          (List.finRange d).map (fun k => w₁ k * (p k - q k) + w₁ k * q k) :=
        List.map_congr_left (fun k _ => hrew k)
      rw [hmap, listSum_add_map]; omega
    rw [show scalarScore w₁ q < scalarScore w₁ p ↔ 0 < scalarScore w₁ p - scalarScore w₁ q by omega]
    rw [hsub]
    unfold w₁
    rw [listSum_finRange_single_bump i M (fun k => p k - q k)]
    have hpi : 1 ≤ p i - q i := by omega
    have hmul : M ≤ M * (p i - q i) := by
      have h1 : 0 ≤ M * (p i - q i - 1) := Int.mul_nonneg (by omega) (by omega)
      rw [Int.mul_sub, Int.mul_one] at h1
      omega
    have hbound : -intAbs diffSum ≤ diffSum := by
      unfold intAbs; split <;> omega
    change 0 < M * (p i - q i) + diffSum
    omega
  · have hsub : scalarScore w₂ q - scalarScore w₂ p =
        listSum ((List.finRange d).map (fun k => w₂ k * (q k - p k))) := by
      unfold scalarScore
      have hrew : ∀ k : Fin d, w₂ k * q k = w₂ k * (q k - p k) + w₂ k * p k := by
        intro k; rw [Int.mul_sub]; omega
      have hmap : (List.finRange d).map (fun k => w₂ k * q k) =
          (List.finRange d).map (fun k => w₂ k * (q k - p k) + w₂ k * p k) :=
        List.map_congr_left (fun k _ => hrew k)
      rw [hmap, listSum_add_map]; omega
    rw [show scalarScore w₂ p < scalarScore w₂ q ↔ 0 < scalarScore w₂ q - scalarScore w₂ p by omega]
    rw [hsub]
    unfold w₂
    rw [listSum_finRange_single_bump j M (fun k => q k - p k)]
    have hqj : 1 ≤ q j - p j := by omega
    have hmul : M ≤ M * (q j - p j) := by
      have h1 : 0 ≤ M * (q j - p j - 1) := Int.mul_nonneg (by omega) (by omega)
      rw [Int.mul_sub, Int.mul_one] at h1
      omega
    have hneg_sum : listSum ((List.finRange d).map (fun k => q k - p k)) = -diffSum := by
      have h0 : listSum ((List.finRange d).map (fun k => (q k - p k) + (p k - q k))) = 0 := by
        have hmap0 : (List.finRange d).map (fun k => (q k - p k) + (p k - q k)) =
            (List.finRange d).map (fun _ => (0 : Int)) :=
          List.map_congr_left (fun k _ => by omega)
        rw [hmap0]
        have hnn : ∀ v ∈ (List.finRange d).map (fun _ => (0 : Int)), 0 ≤ v := by
          intro v hv; rw [List.mem_map] at hv; rcases hv with ⟨_, _, rfl⟩; omega
        exact (listSum_eq_zero_iff_of_nonneg hnn).mpr (by
          intro v hv; rw [List.mem_map] at hv; rcases hv with ⟨_, _, rfl⟩; rfl)
      rw [listSum_add_map] at h0
      change listSum ((List.finRange d).map (fun k => q k - p k)) + diffSum = 0 at h0
      omega
    rw [hneg_sum]
    have hbound : diffSum ≤ intAbs diffSum := by
      unfold intAbs; split <;> omega
    omega

/-- **Theorem 6.4 (Pareto Frontier Positive-Rescaling Invariance):**
    Strictly positive coordinate rescaling `s_i > 0` leaves strict Pareto dominance
    identically invariant (`0.0%` reversal on the Pareto frontier). -/
theorem pareto_frontier_scale_invariance {d : Nat} (s p q : PolicyVector d)
    (hs : ∀ i : Fin d, 0 < s i) :
    paretoDominates (fun i => s i * p i) (fun i => s i * q i) ↔ paretoDominates p q := by
  unfold paretoDominates paretoGe
  constructor
  · rintro ⟨hge, ⟨i, hi⟩⟩
    refine ⟨?_, ⟨i, ?_⟩⟩
    · intro k
      have hk := hge k
      have hsk := hs k
      by_cases hle : q k ≤ p k
      · exact hle
      · exfalso
        have hgt : p k < q k := by omega
        have hmul : 0 < s k * (q k - p k) := Int.mul_pos hsk (by omega)
        rw [Int.mul_sub] at hmul
        dsimp only at hk
        omega
    · have hsi := hs i
      by_cases hlt : q i < p i
      · exact hlt
      · exfalso
        have hgei : p i ≤ q i := by omega
        have hmul : 0 ≤ s i * (q i - p i) := Int.mul_nonneg (by omega) (by omega)
        rw [Int.mul_sub] at hmul
        dsimp only at hi
        omega
  · rintro ⟨hge, ⟨i, hi⟩⟩
    refine ⟨?_, ⟨i, ?_⟩⟩
    · intro k
      have hmul : 0 ≤ s k * (p k - q k) := Int.mul_nonneg (by have := hs k; omega) (by have := hge k; omega)
      rw [Int.mul_sub] at hmul
      dsimp only
      omega
    · have hmul : 0 < s i * (p i - q i) := Int.mul_pos (hs i) (by omega)
      rw [Int.mul_sub] at hmul
      dsimp only
      omega

/-- Exact unnormalized Bayes Value of Information (`VoI`) for a binary policy decision
    (`deploy` vs `status quo = 0`) over a finite state list `states` with non-negative
    prior weights `prior : S → Int`, state-dependent utility `util : S → Int`, and a
    diagnostic pilot revealing signal partition `sig : S → Bool`. -/
def priorBestValue {S : Type} (states : List S) (prior util : S → Int) : Int :=
  intMax 0 (listSum (states.map (fun s => prior s * util s)))

def postBranchValue {S : Type} (states : List S) (prior util : S → Int)
    (sig : S → Bool) (b : Bool) : Int :=
  intMax 0 (listSum (states.map (fun s => if sig s = b then prior s * util s else 0)))

def blackwellVoI {S : Type} (states : List S) (prior util : S → Int)
    (sig : S → Bool) : Int :=
  (postBranchValue states prior util sig true + postBranchValue states prior util sig false) -
    priorBestValue states prior util

theorem listSum_partition_bool {S : Type} (states : List S) (f : S → Int) (sig : S → Bool) :
    listSum (states.map (fun s => if sig s = true then f s else 0)) +
      listSum (states.map (fun s => if sig s = false then f s else 0)) =
    listSum (states.map f) := by
  rw [← listSum_add_map]
  have hcongr : states.map (fun s => (if sig s = true then f s else 0) +
      (if sig s = false then f s else 0)) = states.map f := by
    apply List.map_congr_left
    intro s _
    cases sig s <;> simp
  rw [hcongr]

/-- **Theorem 6.5 (Blackwell Value of Information Non-Negativity):**
    For every finite context state space, prior, utility, and diagnostic pilot signal,
    the expected Value of Information is guaranteed non-negative (`blackwellVoI >= 0`). -/
theorem blackwell_voi_nonneg {S : Type} (states : List S) (prior util : S → Int)
    (sig : S → Bool) :
    0 ≤ blackwellVoI states prior util sig := by
  unfold blackwellVoI priorBestValue postBranchValue
  rw [← listSum_partition_bool states (fun s => prior s * util s) sig]
  unfold intMax
  split <;> split <;> split <;> omega

/-- **Theorem 6.6 (Strict Positivity of Pilot `VoI` Upon Action Flip):**
    Whenever the `true` diagnostic branch implies strictly positive posterior utility
    and the `false` diagnostic branch implies strictly negative posterior utility,
    the pilot experiment achieves strictly positive `VoI` (`0 < blackwellVoI`). -/
theorem blackwell_voi_strictly_pos_on_action_flip {S : Type} (states : List S)
    (prior util : S → Int) (sig : S → Bool)
    (hpos : 0 < listSum (states.map (fun s => if sig s = true then prior s * util s else 0)))
    (hneg : listSum (states.map (fun s => if sig s = false then prior s * util s else 0)) < 0) :
    0 < blackwellVoI states prior util sig := by
  unfold blackwellVoI priorBestValue postBranchValue
  rw [← listSum_partition_bool states (fun s => prior s * util s) sig]
  unfold intMax
  split <;> split <;> split <;> omega

/-- Value of Information for a two-bit refined diagnostic pilot `(sig₁, sig₂)` revealing
    four finer posterior cells `(b₁, b₂) ∈ Bool × Bool`. -/
def postPairBranchValue {S : Type} (states : List S) (prior util : S → Int)
    (sig₁ sig₂ : S → Bool) (b₁ b₂ : Bool) : Int :=
  intMax 0 (listSum (states.map (fun s =>
    if sig₁ s = b₁ ∧ sig₂ s = b₂ then prior s * util s else 0)))

def blackwellVoIRefined {S : Type} (states : List S) (prior util : S → Int)
    (sig₁ sig₂ : S → Bool) : Int :=
  (postPairBranchValue states prior util sig₁ sig₂ true true +
   postPairBranchValue states prior util sig₁ sig₂ true false +
   postPairBranchValue states prior util sig₁ sig₂ false true +
   postPairBranchValue states prior util sig₁ sig₂ false false) -
  priorBestValue states prior util

/-- **Theorem 6.7 (Blackwell Partition-Refinement Monotonicity):**
    Adding an extra support-factor diagnostic signal `sig₂` to an existing pilot `sig₁`
    monotonically increases or preserves expected Value of Information. -/
theorem blackwell_refinement_monotone {S : Type} (states : List S)
    (prior util : S → Int) (sig₁ sig₂ : S → Bool) :
    blackwellVoI states prior util sig₁ ≤ blackwellVoIRefined states prior util sig₁ sig₂ := by
  unfold blackwellVoI blackwellVoIRefined postBranchValue postPairBranchValue
  have hsplit : ∀ b : Bool,
      listSum (states.map (fun s => if sig₁ s = b ∧ sig₂ s = true then prior s * util s else 0)) +
      listSum (states.map (fun s => if sig₁ s = b ∧ sig₂ s = false then prior s * util s else 0)) =
      listSum (states.map (fun s => if sig₁ s = b then prior s * util s else 0)) := by
    intro b
    rw [← listSum_add_map]
    have hcongr : states.map (fun s =>
        (if sig₁ s = b ∧ sig₂ s = true then prior s * util s else 0) +
        (if sig₁ s = b ∧ sig₂ s = false then prior s * util s else 0)) =
      states.map (fun s => if sig₁ s = b then prior s * util s else 0) := by
      apply List.map_congr_left
      intro s _
      cases h1 : sig₁ s <;> cases h2 : sig₂ s <;> cases b <;> simp
    rw [hcongr]
  have hT := hsplit true
  have hF := hsplit false
  have hsubadd : ∀ a b : Int, intMax 0 (a + b) ≤ intMax 0 a + intMax 0 b := by
    intro a b; unfold intMax; split <;> split <;> split <;> omega
  have h1 := hsubadd
    (listSum (states.map (fun s => if sig₁ s = true ∧ sig₂ s = true then prior s * util s else 0)))
    (listSum (states.map (fun s => if sig₁ s = true ∧ sig₂ s = false then prior s * util s else 0)))
  have h2 := hsubadd
    (listSum (states.map (fun s => if sig₁ s = false ∧ sig₂ s = true then prior s * util s else 0)))
    (listSum (states.map (fun s => if sig₁ s = false ∧ sig₂ s = false then prior s * util s else 0)))
  rw [hT] at h1
  rw [hF] at h2
  omega

/-- **Theorem 6.8 (Zero `VoI` of Uninformative Constant Pilot):**
    A completely uninformative pilot emitting a constant signal yields zero `VoI`. -/
theorem blackwell_voi_zero_of_uninformative {S : Type} (states : List S)
    (prior util : S → Int) :
    blackwellVoI states prior util (fun _ => true) = 0 := by
  unfold blackwellVoI priorBestValue postBranchValue
  have hfalse0 : listSum (states.map (fun _ => (0 : Int))) = 0 := by
    induction states with
    | nil => simp [listSum]
    | cons _ tl ih => simp [listSum, ih]
  have hmapT : states.map (fun s => if (true : Bool) = true then prior s * util s else 0) =
      states.map (fun s => prior s * util s) :=
    List.map_congr_left (fun _ _ => by simp)
  have hmapF : states.map (fun s => if (true : Bool) = false then prior s * util s else 0) =
      states.map (fun _ => (0 : Int)) :=
    List.map_congr_left (fun _ _ => by simp)
  rw [hmapT, hmapF, hfalse0]
  unfold intMax
  split <;> omega

end PoliticalNeutralityAndVoI

/-! ## Section 7: Register-`O` Democratic Sovereignty & Non-Delegation Firewall -/

section DemocraticSovereigntyFirewall

/-- The three strictly separated epistemic registers:
    `regO` (normative democratic values & legislation),
    `regR` (formal-relational proofs, fibrations & cellular-sheaf invariants),
    `regM` (empirical data, measurements & simulated posteriors). -/
inductive EpistemicRegister where
  | regO
  | regR
  | regM
  deriving DecidableEq, Repr

/-- **Theorem 7.1 (Distinctness of Epistemic Registers):** -/
theorem epistemic_register_separation :
    EpistemicRegister.regO ≠ EpistemicRegister.regR ∧
    EpistemicRegister.regO ≠ EpistemicRegister.regM ∧
    EpistemicRegister.regR ≠ EpistemicRegister.regM := by
  decide

/-- A formal/empirical transport dossier (`Register-R/M`) produces an evidence profile
    of two policy vectors `p, q` plus their Dual-Verdict warrants, carrying NO Register-`O`
    normative weight mandate. -/
structure EvidenceProfile (d : Nat) where
  policyA : PolicyVector d
  policyB : PolicyVector d
  warrantA : DualVerdictWarrant
  warrantB : DualVerdictWarrant
  registerTag : EpistemicRegister
  isNonNormative : registerTag ≠ .regO

/-- A Register-`O` democratic mandate supplies explicit positive normative weights. -/
structure DemocraticMandate (d : Nat) where
  weights : PolicyVector d
  weights_pos : ∀ i : Fin d, 0 < weights i
  registerTag : EpistemicRegister
  isNormative : registerTag = .regO

/-- Normative choice induced by applying a democratic mandate `M` to two policies. -/
def mandatePrefersA {d : Nat} (M : DemocraticMandate d) (p q : PolicyVector d) : Prop :=
  scalarScore M.weights q < scalarScore M.weights p

/-- **Theorem 7.2 (Register-`R`/`M` Cannot Uniquely Authorize Choice Among Pareto-Incomparable Options):**
    For any non-normative Register-`R`/`M` evidence profile containing two Pareto-incomparable
    policies `p` and `q`, there exist two valid Register-`O` democratic mandates `M₁, M₂`
    consistent with the identical Register-`R`/`M` evidence that select opposite winners! -/
theorem register_R_cannot_authorize_normative_choice {d : Nat}
    (E : EvidenceProfile d)
    (hinc : paretoIncomparable E.policyA E.policyB) :
    ∃ (M₁ M₂ : DemocraticMandate d),
      mandatePrefersA M₁ E.policyA E.policyB ∧
      mandatePrefersA M₂ E.policyB E.policyA := by
  rcases pareto_incomparable_weight_reversal E.policyA E.policyB hinc with
    ⟨w₁, w₂, hw₁, hw₂, h1, h2⟩
  refine ⟨
    { weights := w₁, weights_pos := hw₁, registerTag := .regO, isNormative := rfl },
    { weights := w₂, weights_pos := hw₂, registerTag := .regO, isNormative := rfl },
    h1, h2⟩

/-- **Theorem 7.3 (Non-Delegation Theorem: No Register-`R` Function Agrees With All Valid Mandates):**
    No automated Register-`R`/`M` selector `choice : Bool` can agree simultaneously with
    every valid positive Register-`O` democratic mandate whenever `policyA` and `policyB`
    are Pareto-incomparable. -/
theorem non_delegation_requires_O_mandate {d : Nat}
    (E : EvidenceProfile d)
    (hinc : paretoIncomparable E.policyA E.policyB)
    (automatedChoiceA : Bool) :
    ∃ (M : DemocraticMandate d),
      (automatedChoiceA = true → mandatePrefersA M E.policyB E.policyA) ∧
      (automatedChoiceA = false → mandatePrefersA M E.policyA E.policyB) := by
  rcases register_R_cannot_authorize_normative_choice E hinc with ⟨M₁, M₂, hA, hB⟩
  cases automatedChoiceA
  · exact ⟨M₁, fun h => Bool.noConfusion h, fun _ => hA⟩
  · exact ⟨M₂, fun _ => hB, fun h => Bool.noConfusion h⟩

/-- **Theorem 7.4 (Pareto-Dominated Options Are Unanimously Rejected by Every Valid Mandate):**
    Whenever policy `p` strictly Pareto-dominates `q`, EVERY valid positive Register-`O`
    mandate strictly prefers `p` over `q` (technical dominance needs zero covert weights). -/
theorem pareto_dominated_unanimously_rejected {d : Nat}
    (M : DemocraticMandate d) (p q : PolicyVector d)
    (hdom : paretoDominates p q) :
    mandatePrefersA M p q := by
  unfold mandatePrefersA scalarScore
  rcases hdom with ⟨hge, ⟨i, hi⟩⟩
  have hsub : listSum ((List.finRange d).map (fun k => M.weights k * p k)) -
      listSum ((List.finRange d).map (fun k => M.weights k * q k)) =
      listSum ((List.finRange d).map (fun k => M.weights k * (p k - q k))) := by
    have hrew : ∀ k : Fin d, M.weights k * p k = M.weights k * (p k - q k) + M.weights k * q k := by
      intro k; rw [Int.mul_sub]; omega
    have hmap : (List.finRange d).map (fun k => M.weights k * p k) =
        (List.finRange d).map (fun k => M.weights k * (p k - q k) + M.weights k * q k) :=
      List.map_congr_left (fun k _ => hrew k)
    rw [hmap, listSum_add_map]; omega
  rw [show listSum ((List.finRange d).map (fun k => M.weights k * q k)) <
      listSum ((List.finRange d).map (fun k => M.weights k * p k)) ↔
      0 < listSum ((List.finRange d).map (fun k => M.weights k * p k)) -
          listSum ((List.finRange d).map (fun k => M.weights k * q k)) by omega]
  rw [hsub]
  have hterm_nn : ∀ k : Fin d, 0 ≤ M.weights k * (p k - q k) := fun k =>
    Int.mul_nonneg (by have := M.weights_pos k; omega) (by have := hge k; omega)
  have hterm_pos : 0 < M.weights i * (p i - q i) :=
    Int.mul_pos (M.weights_pos i) (by omega)
  have hmem : i ∈ List.finRange d := List.mem_finRange i
  generalize hL : List.finRange d = L at hmem
  clear hL hsub
  induction L with
  | nil => cases hmem
  | cons a tl ih =>
      simp only [List.map, listSum]
      have ha_nn : 0 ≤ M.weights a * (p a - q a) := hterm_nn a
      have htl_nn : 0 ≤ listSum (tl.map (fun k => M.weights k * (p k - q k))) := by
        apply listSum_nonneg
        intro v hv
        rw [List.mem_map] at hv
        rcases hv with ⟨k, _, rfl⟩
        exact hterm_nn k
      cases hmem with
      | head => omega
      | tail _ htl =>
          have hrec := ih htl
          omega

/-- **Theorem 7.5 (End-to-End Certified Macro-Contextual EBPM Warrant Certificate):**
    Combining all pillars: given (1) verified support-factor alignment `s_src, s_tgt`
    for cake `C`, (2) calibrated recording kernels yielding a globally consistent
    cellular-sheaf assignment (`robinsonRadius <= tauClear`), and (3) deployment scale
    within the general-equilibrium ceiling `gammaGE * phi < C.betaCore`, the system emits
    a `clear` epistemic warrant whose partial-identification interval contains the
    exact positive scaled target efficacy! -/
theorem end_to_end_ebpm_warrant_certificate {K : Nat} {V : Type}
    (C : CausalCake K) (s_tgt : SupportProfile K)
    (edges : List (SheafEdge V)) (x : Assignment V)
    (tauClear tauArg gammaGE phi : Int)
    (hsup : supportLe C.required s_tgt)
    (hsec : isGlobalSection edges x)
    (htau_nn : 0 ≤ tauClear)
    (hgam : 0 ≤ gammaGE)
    (hphi : 0 ≤ phi)
    (hceil : gammaGE * phi < C.betaCore) :
    classifyStanding true true (robinsonRadius edges x) tauClear tauArg = .clear ∧
    0 < scaleUpATE (cakeATE C s_tgt) gammaGE phi ∧
    let hord : -C.deltaHarm ≤ C.betaCore := by
      have hp := C.betaCore_pos; have hd := C.deltaHarm_nonneg; omega
    let I := transportInterval true C.betaCore C.deltaHarm (gammaGE * phi)
      (Int.mul_nonneg hgam hphi) hord
    I.lo ≤ scaleUpATE (cakeATE C s_tgt) gammaGE phi ∧
    scaleUpATE (cakeATE C s_tgt) gammaGE phi ≤ I.hi := by
  have hrob0 : robinsonRadius edges x = 0 :=
    (robinson_radius_zero_iff_global_section edges x).mpr hsec
  have hcake : cakeATE C s_tgt = C.betaCore :=
    (causalCake_active_iff C s_tgt).mpr hsup
  refine ⟨?_, ?_, ?_, ?_⟩
  · rw [hrob0]
    unfold classifyStanding
    simp [htau_nn]
  · rw [hcake]
    exact validity_ceiling_preserves_positivity C.betaCore gammaGE phi phi hgam (by omega) hceil
  · rw [hcake]
    unfold transportInterval scaleUpATE
    simp only [↓reduceIte]
    omega
  · rw [hcake]
    unfold transportInterval scaleUpATE
    simp only [↓reduceIte]
    have hprod := Int.mul_nonneg hgam hphi
    omega

end DemocraticSovereigntyFirewall

end Noetarium.CFSEOS.MacroContextualEBPM

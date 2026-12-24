import Noetarium.Kernel.Verdict
import Noetarium.Social.SocialFact

/-!
# Noetarium.Social.RelationalJusticeAndGRMTE

Shared Kernel K2 (ADR 0259): Mechanized core theorems for Relational Justice,
Fibre Factorization, Non-Invertible Erasure versus Gauge Transport (Firewall I8),
Conformal Causal-Cone Invariance versus Survival-Floor Breakdown (Firewalls H2/O1),
Nonlinear Reserve Cliffs (Rec 30), Hidden Fallback Masking (Rec 53), Minority
Reserve Floors (Rec 35), Optimization Power & Tie Defaults (AL1/AL2),
Representation Collapse Defeating Reweighting (AL4), Four-Arm Co-Experience
Separation (AL5-AL8), and Constitutional Non-Self-Certification (AJ8/AK10/M3).

Zero `sorry`, zero extra axioms beyond standard Lean 4 core.
-/

namespace Noetarium.Social.RelationalJusticeAndGRMTE

/-! ## 1. Fibre-Factorization Criterion -/

/-- A downstream query `q : H → Q` factors through a projection `P : H → Y`
    (assuming `Nonempty Q`) if and only if `P`-equivalent histories always
    produce identical query values. -/
theorem fibre_factorization_iff {H Y Q : Type} [Nonempty Q] (P : H → Y) (q : H → Q) :
    (∃ qbar : Y → Q, ∀ h : H, q h = qbar (P h)) ↔
    (∀ h₁ h₂ : H, P h₁ = P h₂ → q h₁ = q h₂) := by
  constructor
  · rintro ⟨qbar, hq⟩ h₁ h₂ hP
    rw [hq h₁, hq h₂, hP]
  · intro hcompat
    classical
    refine ⟨fun y => if h : ∃ x : H, P x = y then q (Classical.choose h) else Classical.choice ‹Nonempty Q›, ?_⟩
    intro h
    dsimp only
    split
    · rename_i hx
      exact hcompat h (Classical.choose hx) (Classical.choose_spec hx).symm
    · rename_i hneg
      exact absurd ⟨h, rfl⟩ hneg

/-! ## 2. Firewall I8: Non-Invertible Erasure Is Never a Gauge Transformation -/

/-- Any non-injective map `E : X → Y` admits no left inverse, establishing
    Firewall I8: rank-collapsing erasure can never be an invertible gauge
    frame transformation. -/
theorem non_invertible_erasure_not_gauge {X Y : Type} (E : X → Y)
    (h_erase : ∃ x₁ x₂ : X, x₁ ≠ x₂ ∧ E x₁ = E x₂) :
    ¬ ∃ G : Y → X, ∀ x : X, G (E x) = x := by
  rintro ⟨G, hG⟩
  rcases h_erase with ⟨x₁, x₂, hne, hEq⟩
  have h1 : G (E x₁) = x₁ := hG x₁
  have h2 : G (E x₂) = x₂ := hG x₂
  rw [hEq] at h1
  exact hne (h1.symm.trans h2)

/-! ## 3. Conformal Local-Clock Notice Invariance vs. Survival-Floor Breakdown -/

/-- Positive integer conformal rescaling `Ω > 0` preserves local-clock notice
    reachability (`n ≥ r ↔ Ω * n ≥ Ω * r`, Seed AM6). -/
theorem conformal_notice_invariance (Ω n r : Nat) (hΩ : 0 < Ω) :
    Ω * n ≥ Ω * r ↔ n ≥ r := by
  constructor
  · intro h
    exact Nat.le_of_mul_le_mul_left h hΩ
  · intro h
    exact Nat.mul_le_mul_left Ω h

/-- Positive conformal contraction (`Ω = 1` vs. baseline scale `2`) breaks an
    absolute non-scalable survival floor `τ_min > 0` even when pre-scaling
    resource `x` clears `τ_min` (Firewalls O1/S4/AM4). -/
theorem survival_floor_breaks_conformal :
    ∃ (x τ_min : Nat), x ≥ τ_min ∧ τ_min > 0 ∧ x / 2 < τ_min := by
  refine ⟨10, 10, by omega, by omega, by omega⟩

/-! ## 4. Nonlinear Threshold Reserve Cliffs (Last Ten Dollars, Rec 30) -/

/-- Two sequential allocations can share identical positive total net wealth
    (`10 + 10 - 15 = 5` vs. `10 - 15` cliff then `+ 10`) while one stays above
    a zero reserve cliff at every step and the other hits bankruptcy mid-path. -/
theorem nonlinear_cliff_order_separation :
    ∃ (b₀ d₁ d₂ : Int),
      b₀ + d₁ ≥ 0 ∧ b₀ + d₁ + d₂ ≥ 0 ∧
      b₀ + d₂ < 0 ∧ b₀ + d₂ + d₁ = b₀ + d₁ + d₂ := by
  refine ⟨10, 10, -15, by omega, by omega, by omega, by omega⟩

/-! ## 5. Hidden Fallback Masking (Y = max(S, F), Rec 53) -/

/-- Whenever primary service `s` clears both intact fallback `f₁` and eroded
    fallback `f₂`, observed outcome `max s f` is identical across both worlds,
    making fallback erosion strictly invisible during normal uptime. -/
theorem hidden_fallback_masking (s f₁ f₂ : Nat) (h1 : f₁ ≤ s) (h2 : f₂ ≤ s) :
    max s f₁ = max s f₂ := by
  rw [Nat.max_eq_left h1, Nat.max_eq_left h2]

/-- Constructive separation: once primary service fails (`s' = 0`), worlds that
    were observationally identical under `s = 10` diverge maximally (`9 ≠ 0`). -/
theorem hidden_fallback_collapse_witness :
    ∃ (s s' f₁ f₂ : Nat),
      max s f₁ = max s f₂ ∧ max s' f₁ ≠ max s' f₂ := by
  refine ⟨10, 0, 9, 0, by decide, by decide⟩

/-! ## 6. Minority Continuity Reserve Floor (Rec 35) -/

/-- In integer-scaled simplex shares of denominator `S`, a minority continuity
    reserve `e` protects a minority facing majority share `lam` iff `2*e + lam ≥ S`,
    matching `ε ≥ (1 - λ) / 2`. -/
theorem minority_reserve_floor_iff (S lam e : Nat) :
    2 * e + lam ≥ S ↔ e + e ≥ S - lam := by
  omega

/-! ## 7. Hidden Social Power in Quadratic-Loss Consensus (AL1) & Tie Defaults (AL2) -/

/-- Under integer-weighted squared error `w₁ (x - a)² + w₂ (x - b)²` with
    `a = 0` and `b = 10`, shifting power weight `w₁` strictly moves the unique
    minimizer toward `a`, showing scalar consensus embeds hidden power weights. -/
theorem quadratic_consensus_embeds_power :
    let loss (w₁ w₂ x : Int) : Int := w₁ * (x - 0) ^ 2 + w₂ * (x - 10) ^ 2
    loss 4 1 2 < loss 4 1 8 ∧ loss 1 4 8 < loss 1 4 2 := by
  decide

/-- When two candidate actions tie under score `s`, any fixed tie-breaking
    default deterministically locks the status quo action regardless of
    tie-neutral perturbations. -/
def tieBreakDefault {A : Type} (defaultAct altAct : A) (scoreDefault scoreAlt : Int) : A :=
  if scoreAlt > scoreDefault then altAct else defaultAct

theorem tie_default_locks_status_quo {A : Type} (d a : A) (s : Int) :
    tieBreakDefault d a s s = d := by
  simp [tieBreakDefault]

/-! ## 8. Representation Collapse Defeats All Sample Reweighting (AL4) -/

/-- If a classifier `f` observes histories strictly through a lossy
    representation `P : H → Y`, then no sample-weighting scheme `W` (producing
    any downstream decision head `g_W : Y → Q`) can separate two histories
    `h₁, h₂` sharing `P h₁ = P h₂`. -/
theorem representation_collapse_defeats_reweighting
    {H Y Q W : Type} (P : H → Y) (trainHead : W → Y → Q)
    (h₁ h₂ : H) (hcol : P h₁ = P h₂) :
    ∀ w : W, trainHead w (P h₁) = trainHead w (P h₂) := by
  intro w
  rw [hcol]

/-! ## 9. Four-Arm Co-Experience Separation (AL5-AL8) -/

inductive Arm where
  | Summary
  | Replay
  | Participation
  | Control
  deriving DecidableEq, Repr

/-- Live interaction capability strictly separates `Participation` and `Control`
    from static `Summary` and `Replay`, while governance veto capability strictly
    separates `Control` from `Participation`. -/
def hasLiveFeedback : Arm → Bool
  | .Summary       => false
  | .Replay        => false
  | .Participation => true
  | .Control       => true

def hasCriteriaControl : Arm → Bool
  | .Summary       => false
  | .Replay        => false
  | .Participation => false
  | .Control       => true

theorem four_arm_pairwise_separability :
    hasLiveFeedback .Replay ≠ hasLiveFeedback .Participation ∧
    hasCriteriaControl .Participation ≠ hasCriteriaControl .Control ∧
    hasLiveFeedback .Summary = hasLiveFeedback .Replay := by
  decide

/-! ## 10. GR-MTE Constitutional Boundary Non-Self-Certification (AJ8/AK10/M3) -/

structure ConstitutionalState where
  boundaryVersion : Nat
  proposedByMetaTrainer : Bool
  ratifiedExternally : Bool
  deriving DecidableEq, Repr

/-- A boundary amendment takes effect strictly when externally ratified;
    unilateral proposal generation by the meta-trainer never alters the active
    constitutional boundary version. -/
def applyConstitutionalGate (curr : ConstitutionalState)
    (proposalVersion : Nat) (externalRatification : Bool) : ConstitutionalState :=
  if externalRatification then
    { boundaryVersion := proposalVersion,
      proposedByMetaTrainer := true,
      ratifiedExternally := true }
  else
    curr

theorem constitutional_non_self_certification (curr : ConstitutionalState)
    (propVer : Nat) :
    (applyConstitutionalGate curr propVer false).boundaryVersion = curr.boundaryVersion := by
  rfl

end Noetarium.Social.RelationalJusticeAndGRMTE

import Mathlib.Data.Rat.Defs
import Mathlib.Data.Rat.Lemmas
import Mathlib.Data.Fintype.Pi
import Mathlib.Tactic

/-!
# Noetarium.Semantics.AIScienceVerification

Faithful (`F2`) formalization of the four verification foundations for AI-evolved science
beyond closed-equilibrium type-primacy (Wave 3 Paper P01; ADR 0231):

1. **Four-Pillar Verification Separation (Theorems 1–5):**
   - Formalizes an operational scientific pipeline with four mathematically distinct
     pillars: `DeductiveValid`, `EmpiricalFalsifiable`, `RegimeStable`, and
     `ProvenanceSound`.
   - Constructs concrete separating witnesses proving that satisfying any three pillars
     does not imply the fourth (`three_pillars_not_imply_regime`,
     `three_pillars_not_imply_empirical`, `three_pillars_not_imply_deductive`,
     `three_pillars_not_imply_provenance`), and proves all-time rollout boundedness under
     full four-pillar soundness (`four_pillar_iterated_safety`).

2. **Robust-Inclusion Compositional Contracts & Coupled-Feedback Instability (Theorems 6–9):**
   - Proves exact two-stage error transport `d_Z ≤ ε_g + L_g * ε_f` (`robust_contract_comp`)
     and arbitrary-depth multi-stage chain transport (`robust_contract_chain`).
   - Proves small-gain stability (`small_gain_loop_stable`) when `L_f * L_g ≤ 1`.
   - Proves **Coupled-Feedback Instability Beyond Local Bounds** (`feedback_loop_diverges`):
     constructs two explicit `2 × 2` rational linear maps `mapA` and `mapB` that are each
     strict contractions (factor `2/3 < 1`) in their own weighted norms, yet whose closed-loop
     composition `mapB ∘ mapA` has exact rational eigenvalue `9/4 > 1` on `(1, 3)` and
     diverges exponentially.

3. **Adaptive-Experiment Error Amplification & Exact Recursion (Theorems 10–14):**
   - Proves exact amplification-factor bounds `1 ≤ C_π ≤ min(|A|, |Y|)^{H-1}`
     (`adaptive_amplification_factor_bounds`) and transcript TV bound
     `TV(P^π, Q^π) ≤ ∑_a c_a δ_a ≤ C_π δ_*` (`adaptive_transcript_tv_bound`).
   - Formalizes deterministic adaptive decision trees and the exact unnormalized DP
     recursion `D_H(u, v)`, proving exact minimax attainment (`adaptive_dp_exact`) and
     exact per-step additive recursion `D_H(p, p) ≤ ∑_{t < H} δ_t` (`adaptive_tv_recursion`).
   - Constructs an explicit witness for every alphabet size `k ≥ 2` where every open-loop
     sequence has TV `1/k` while an adaptive policy achieves TV `1` with `C_π = k`
     (`adaptive_amplifies_shift`).

4. **Conditional Scientific Release Bound & Sharpness (Theorems 15–18):**
   - Proves event-level TV inequality (`tv_event_bound`), exact conditional-event release
     amplification `|P(E|S) - Q(E|S)| ≤ min(1, δ / max(P(S), Q(S)))`
     (`conditional_release_event_bound`), full conditional total-variation amplification
     `tvCond P Q S ≤ min(1, δ / max(P(S), Q(S)))` (`conditional_release_tv_bound`), and
     an explicit sharpness family attaining equality for every `0 ≤ δ ≤ γ ≤ 1`
     (`conditional_release_sharpness`).

5. **Adaptive Channel Separation, Mixture Interpolation & Compounded Release (Theorems 19–22):**
   - Proves zero amplification for non-adaptive schedules (`non_adaptive_schedule_no_amplification`),
     exact continuum interpolation `C_π = λ k + (1 - λ)` across partial adaptivity
     (`adaptive_mixture_exact_amplification`), compounded adaptive-plus-release conditional TV
     amplification (`adaptive_conditional_release_compounded_bound`), and the pseudometric
     surrogate triangle inequality `D_h(M, N) ≤ D_h(M, L) + D_h(L, N)` for minimax DP
     (`adaptive_dp_triangle_inequality`).

6. **Nonlinear ISS Small-Gain, Exact Bifurcation & Conservatism Gap (Theorems 23–25):**
   - Proves nonlinear Input-to-State Stability (ISS) small-gain contraction with explicit
     ultimate disturbance bounds (`nonlinear_iss_small_gain_contraction`), the exact critical
     bifurcation cliff at `c = 3/4` separating global contraction (`0 ≤ c ≤ 3/4`) from
     exponential divergence (`c > 3/4`) despite universal `2/3` local contraction
     (`coupled_feedback_exact_bifurcation`), and the exact shared-`ℓ₁` small-gain conservatism
     gap `g > 1/2` on globally Lyapunov-stable phase-damped nonlinear loops
     (`small_gain_conservatism_gap_witness`).

7. **Architectural Incompleteness of 3-Pillar Verifiers & Chain Depth Regimes (Theorems 26–28):**
   - Proves universal structural incompleteness of every 3-pillar verifier architecture
     (`three_pillar_ablation_incompleteness`), proves structural rejection of tautological
     specification gaming (`tautological_oracle_gaming_blocked`), and proves exact append
     decomposition and contractive/neutral/expansive depth error regimes for multi-stage
     robust-contract chains (`robust_chain_append_and_depth_regime`).
-/

namespace Noetarium.Semantics.AIScienceVerification

open scoped BigOperators

/-! ## Section 1: Four-Pillar Verification Separation -/

section FourPillars

/-- Concrete operational model of an AI-synthesized scientific pipeline combining a
    formal specification, an empirical test protocol, a discrete-time dynamical update
    over a declared operating radius, and a provenance dependency graph. -/
structure ScientificPipeline where
  /-- Formal premise predicate defining the declared mathematical input domain. -/
  premises : Rat → Prop
  /-- Synthesized scientific model map. -/
  model : Rat → Rat
  /-- Formal claim relation relating input `x` and predicted output `y`. -/
  spec : Rat → Rat → Prop
  /-- Empirical test input chosen inside the declared domain. -/
  probe : Rat
  /-- External physical-world observation map. -/
  world : Rat → Rat
  /-- Empirical corroboration tolerance (`0 ≤ tol`). -/
  tol : Rat
  /-- Discrete-time closed-loop or dynamical evolution step. -/
  step : Rat → Rat
  /-- Safe operating regime half-width (`0 < radius`). -/
  radius : Rat
  /-- Grounded empirical/axiomatic seed identifiers. -/
  seeds : List Nat
  /-- Authorized entity identifiers permitted in the provenance graph. -/
  authorized : List Nat
  /-- Directed derivation edges `(src, dst)` in the provenance graph. -/
  edges : List (Nat × Nat)
  /-- Target claim node identifier. -/
  claimNode : Nat

/-- Pillar 1 (Deductive Validity): the formal specification holds for the model across
    every input satisfying the declared premises. -/
def DeductiveValid (P : ScientificPipeline) : Prop :=
  ∀ x : Rat, P.premises x → P.spec x (P.model x)

/-- Pillar 2 (Empirical Falsifiability & Corroboration): the probe lies in the declared
    domain, the tolerance is non-negative, the specification admits at least one
    falsifying observation (ruling out tautological oracle assertions), and the physical
    world observation agrees with the model within `tol`. -/
def EmpiricalFalsifiable (P : ScientificPipeline) : Prop :=
  P.premises P.probe ∧
    0 ≤ P.tol ∧
    (∃ y : Rat, ¬ P.spec P.probe y) ∧
    |P.world P.probe - P.model P.probe| ≤ P.tol

/-- Pillar 3 (Regime Stability): the operating radius is strictly positive and the
    dynamical step leaves the safe operating ball `[-radius, radius]` forward invariant. -/
def RegimeStable (P : ScientificPipeline) : Prop :=
  0 < P.radius ∧ ∀ x : Rat, |x| ≤ P.radius → |P.step x| ≤ P.radius

/-- Pillar 4 (Evaluative Provenance Soundness): the provenance graph admits a strict
    topological ranking (certifying acyclicity and ruling out circular self-citation),
    all edge endpoints belong to authorized entities, and `claimNode` is anchored in a
    grounded seed directly or via a recorded edge. -/
def ProvenanceSound (P : ScientificPipeline) : Prop :=
  (∃ rank : Nat → Nat, ∀ e ∈ P.edges, rank e.1 < rank e.2) ∧
    (∀ e ∈ P.edges, e.1 ∈ P.authorized ∧ e.2 ∈ P.authorized) ∧
    (∃ s ∈ P.seeds, s ∈ P.authorized ∧ (s = P.claimNode ∨ (s, P.claimNode) ∈ P.edges))

/-- Full four-pillar soundness requires all four independent operational pillars. -/
def FourPillarSound (P : ScientificPipeline) : Prop :=
  DeductiveValid P ∧ EmpiricalFalsifiable P ∧ RegimeStable P ∧ ProvenanceSound P

/-- Concrete witness satisfying Deductive, Empirical, and Provenance pillars while
    violating Regime Stability (`step x = 2 * x` escapes `[-1, 1]`). -/
def witnessUnstableRegime : ScientificPipeline where
  premises := fun x => |x| ≤ 1
  model := fun x => x
  spec := fun x y => |y - x| ≤ (1 : Rat) / 10
  probe := 0
  world := fun x => x
  tol := (1 : Rat) / 10
  step := fun x => 2 * x
  radius := 1
  seeds := [0]
  authorized := [0, 1]
  edges := [(0, 1)]
  claimNode := 1

/-- **Theorem 1 (Three Pillars Do Not Imply Regime Stability):**
    There exists a scientific pipeline that is deductively valid, empirically falsifiable
    and corroborated, and provenance-sound, yet fails operating-regime stability. -/
theorem three_pillars_not_imply_regime :
    ∃ P : ScientificPipeline,
      DeductiveValid P ∧ EmpiricalFalsifiable P ∧ ProvenanceSound P ∧ ¬ RegimeStable P := by
  refine ⟨witnessUnstableRegime, ?_, ?_, ?_, ?_⟩
  · intro x _
    simp [witnessUnstableRegime]
  · refine ⟨by simp [witnessUnstableRegime], by norm_num [witnessUnstableRegime],
      ⟨1, by norm_num [witnessUnstableRegime]⟩, by norm_num [witnessUnstableRegime]⟩
  · refine ⟨⟨id, ?_⟩, ?_, ?_⟩
    · intro e he
      simp [witnessUnstableRegime] at he
      rcases he with rfl
      simp
    · intro e he
      simp [witnessUnstableRegime] at he
      rcases he with rfl
      simp [witnessUnstableRegime]
    · exact ⟨0, by simp [witnessUnstableRegime], by simp [witnessUnstableRegime],
        by simp [witnessUnstableRegime]⟩
  · intro hReg
    have h1 : |witnessUnstableRegime.step 1| ≤ witnessUnstableRegime.radius :=
      hReg.2 1 (by norm_num [witnessUnstableRegime])
    norm_num [witnessUnstableRegime] at h1

/-- Concrete witness satisfying Deductive, Regime, and Provenance pillars while
    failing Empirical Corroboration (`world` systematically biased by `+1`). -/
def witnessEmpiricallyRefuted : ScientificPipeline where
  premises := fun x => |x| ≤ 1
  model := fun x => x
  spec := fun x y => |y - x| ≤ (1 : Rat) / 10
  probe := 0
  world := fun x => x + 1
  tol := (1 : Rat) / 10
  step := fun x => ((1 : Rat) / 2) * x
  radius := 1
  seeds := [0]
  authorized := [0, 1]
  edges := [(0, 1)]
  claimNode := 1

/-- **Theorem 2 (Three Pillars Do Not Imply Empirical Falsifiability/Corroboration):**
    There exists a deductively valid, regime-stable, provenance-sound pipeline that is
    empirically refuted at its test probe. -/
theorem three_pillars_not_imply_empirical :
    ∃ P : ScientificPipeline,
      DeductiveValid P ∧ RegimeStable P ∧ ProvenanceSound P ∧ ¬ EmpiricalFalsifiable P := by
  refine ⟨witnessEmpiricallyRefuted, ?_, ?_, ?_, ?_⟩
  · intro x _
    simp [witnessEmpiricallyRefuted]
  · refine ⟨by norm_num [witnessEmpiricallyRefuted], ?_⟩
    intro x hx
    simp only [witnessEmpiricallyRefuted] at hx ⊢
    rw [abs_mul, abs_of_nonneg (by norm_num : (0 : Rat) ≤ (1 : Rat) / 2)]
    linarith
  · refine ⟨⟨id, ?_⟩, ?_, ?_⟩
    · intro e he
      simp [witnessEmpiricallyRefuted] at he
      rcases he with rfl
      simp
    · intro e he
      simp [witnessEmpiricallyRefuted] at he
      rcases he with rfl
      simp [witnessEmpiricallyRefuted]
    · exact ⟨0, by simp [witnessEmpiricallyRefuted], by simp [witnessEmpiricallyRefuted],
        by simp [witnessEmpiricallyRefuted]⟩
  · intro hEmp
    have hDist := hEmp.2.2.2
    norm_num [witnessEmpiricallyRefuted] at hDist

/-- Concrete witness passing Empirical Corroboration at `probe = 0`, Regime Stability,
    and Provenance Soundness while violating Deductive Validity across `[-1, 1]`. -/
def witnessDeductivelyUnsound : ScientificPipeline where
  premises := fun x => |x| ≤ 1
  model := fun x => x
  spec := fun _ y => y = 0
  probe := 0
  world := fun _ => 0
  tol := (1 : Rat) / 10
  step := fun x => ((1 : Rat) / 2) * x
  radius := 1
  seeds := [0]
  authorized := [0, 1]
  edges := [(0, 1)]
  claimNode := 1

/-- **Theorem 3 (Three Pillars Do Not Imply Deductive Validity):**
    There exists an empirically corroborated, regime-stable, provenance-sound pipeline
    whose formal claim fails on unprobed inputs within its declared domain. -/
theorem three_pillars_not_imply_deductive :
    ∃ P : ScientificPipeline,
      EmpiricalFalsifiable P ∧ RegimeStable P ∧ ProvenanceSound P ∧ ¬ DeductiveValid P := by
  refine ⟨witnessDeductivelyUnsound, ?_, ?_, ?_, ?_⟩
  · refine ⟨by simp [witnessDeductivelyUnsound], by norm_num [witnessDeductivelyUnsound],
      ⟨1, by norm_num [witnessDeductivelyUnsound]⟩, by norm_num [witnessDeductivelyUnsound]⟩
  · refine ⟨by norm_num [witnessDeductivelyUnsound], ?_⟩
    intro x hx
    simp only [witnessDeductivelyUnsound] at hx ⊢
    rw [abs_mul, abs_of_nonneg (by norm_num : (0 : Rat) ≤ (1 : Rat) / 2)]
    linarith
  · refine ⟨⟨id, ?_⟩, ?_, ?_⟩
    · intro e he
      simp [witnessDeductivelyUnsound] at he
      rcases he with rfl
      simp
    · intro e he
      simp [witnessDeductivelyUnsound] at he
      rcases he with rfl
      simp [witnessDeductivelyUnsound]
    · exact ⟨0, by simp [witnessDeductivelyUnsound], by simp [witnessDeductivelyUnsound],
        by simp [witnessDeductivelyUnsound]⟩
  · intro hDed
    have h1 := hDed 1 (by norm_num [witnessDeductivelyUnsound])
    norm_num [witnessDeductivelyUnsound] at h1

/-- Concrete witness satisfying Deductive, Empirical, and Regime pillars while embedding
    a circular provenance cycle `0 → 1 → 0`. -/
def witnessCircularProvenance : ScientificPipeline where
  premises := fun x => |x| ≤ 1
  model := fun x => x
  spec := fun x y => |y - x| ≤ (1 : Rat) / 10
  probe := 0
  world := fun x => x
  tol := (1 : Rat) / 10
  step := fun x => ((1 : Rat) / 2) * x
  radius := 1
  seeds := [0]
  authorized := [0, 1]
  edges := [(0, 1), (1, 0)]
  claimNode := 1

/-- **Theorem 4 (Three Pillars Do Not Imply Provenance Soundness):**
    There exists a deductively valid, empirically corroborated, regime-stable pipeline
    whose provenance graph is circular and therefore admits no acyclic ranking. -/
theorem three_pillars_not_imply_provenance :
    ∃ P : ScientificPipeline,
      DeductiveValid P ∧ EmpiricalFalsifiable P ∧ RegimeStable P ∧ ¬ ProvenanceSound P := by
  refine ⟨witnessCircularProvenance, ?_, ?_, ?_, ?_⟩
  · intro x _
    simp [witnessCircularProvenance]
  · refine ⟨by simp [witnessCircularProvenance], by norm_num [witnessCircularProvenance],
      ⟨1, by norm_num [witnessCircularProvenance]⟩, by norm_num [witnessCircularProvenance]⟩
  · refine ⟨by norm_num [witnessCircularProvenance], ?_⟩
    intro x hx
    simp only [witnessCircularProvenance] at hx ⊢
    rw [abs_mul, abs_of_nonneg (by norm_num : (0 : Rat) ≤ (1 : Rat) / 2)]
    linarith
  · intro hProv
    rcases hProv.1 with ⟨rank, hRank⟩
    have h01 : rank 0 < rank 1 := hRank (0, 1) (by simp [witnessCircularProvenance])
    have h10 : rank 1 < rank 0 := hRank (1, 0) (by simp [witnessCircularProvenance])
    omega

/-- **Theorem 5 (Four-Pillar Iterated Safety):**
    Any pipeline satisfying `FourPillarSound` remains strictly inside its declared safe
    operating ball `[-radius, radius]` across all finite rollout horizons `n : Nat`. -/
theorem four_pillar_iterated_safety (P : ScientificPipeline) (hSound : FourPillarSound P) :
    ∀ n : Nat, ∀ x : Rat, |x| ≤ P.radius → |(P.step^[n]) x| ≤ P.radius := by
  intro n
  induction n with
  | zero =>
    intro x hx
    simpa using hx
  | succ k ih =>
    intro x hx
    rw [Function.iterate_succ_apply']
    exact hSound.2.2.1.2 _ (ih x hx)

end FourPillars

/-! ## Section 2: Robust-Inclusion Compositional Contracts & Coupled-Feedback Instability -/

section RobustContracts

/-- A single-stage robust-inclusion contract relating a nominal formal model `nom` to a
    physical-world realization `real` over a certified operating domain `dom`. -/
structure RobustContract where
  dom : Rat → Prop
  nom : Rat → Rat
  real : Rat → Rat
  eps : Rat
  lip : Rat
  eps_nonneg : 0 ≤ eps
  lip_nonneg : 0 ≤ lip
  approx : ∀ x : Rat, dom x → |real x - nom x| ≤ eps
  lipschitz : ∀ x₁ x₂ : Rat, dom x₁ → dom x₂ → |nom x₁ - nom x₂| ≤ lip * |x₁ - x₂|

/-- Robust inclusion condition between stage `f` and stage `g`: both nominal and real
    outputs of `f` on `f.dom` remain inside the certified domain `g.dom`. -/
def RobustInclusion (f g : RobustContract) : Prop :=
  ∀ x : Rat, f.dom x → g.dom (f.nom x) ∧ g.dom (f.real x)

/-- Composed robust contract `g ∘ f` under `RobustInclusion f g`. -/
def composeContract (f g : RobustContract) (hInc : RobustInclusion f g) : RobustContract where
  dom := f.dom
  nom := fun x => g.nom (f.nom x)
  real := fun x => g.real (f.real x)
  eps := g.eps + g.lip * f.eps
  lip := g.lip * f.lip
  eps_nonneg := by
    have hMul : 0 ≤ g.lip * f.eps := mul_nonneg g.lip_nonneg f.eps_nonneg
    linarith [g.eps_nonneg]
  lip_nonneg := mul_nonneg g.lip_nonneg f.lip_nonneg
  approx := by
    intro x hx
    have hIn := hInc x hx
    have hTri :
        |g.real (f.real x) - g.nom (f.nom x)| ≤
          |g.real (f.real x) - g.nom (f.real x)| + |g.nom (f.real x) - g.nom (f.nom x)| := by
      have hEq :
          g.real (f.real x) - g.nom (f.nom x) =
            (g.real (f.real x) - g.nom (f.real x)) + (g.nom (f.real x) - g.nom (f.nom x)) := by
        ring
      rw [hEq]
      exact abs_add_le _ _
    have h1 : |g.real (f.real x) - g.nom (f.real x)| ≤ g.eps := g.approx (f.real x) hIn.2
    have h2 : |g.nom (f.real x) - g.nom (f.nom x)| ≤ g.lip * |f.real x - f.nom x| :=
      g.lipschitz (f.real x) (f.nom x) hIn.2 hIn.1
    have h3 : g.lip * |f.real x - f.nom x| ≤ g.lip * f.eps :=
      mul_le_mul_of_nonneg_left (f.approx x hx) g.lip_nonneg
    linarith
  lipschitz := by
    intro x₁ x₂ hx₁ hx₂
    have h1 := g.lipschitz (f.nom x₁) (f.nom x₂) (hInc x₁ hx₁).1 (hInc x₂ hx₂).1
    have h2 := f.lipschitz x₁ x₂ hx₁ hx₂
    have h3 : g.lip * |f.nom x₁ - f.nom x₂| ≤ g.lip * (f.lip * |x₁ - x₂|) :=
      mul_le_mul_of_nonneg_left h2 g.lip_nonneg
    calc
      |g.nom (f.nom x₁) - g.nom (f.nom x₂)| ≤ g.lip * |f.nom x₁ - f.nom x₂| := h1
      _ ≤ g.lip * (f.lip * |x₁ - x₂|) := h3
      _ = (g.lip * f.lip) * |x₁ - x₂| := by ring

/-- **Theorem 6 (Robust-Inclusion Compositional Contract Bound `d_Z ≤ ε_g + L_g * ε_f`):**
    Under robust domain inclusion, two-stage error obeys exact affine transport
    `|g_real(f_real(x)) - g_nom(f_nom(x))| ≤ g.eps + g.lip * f.eps`. -/
theorem robust_contract_comp (f g : RobustContract) (hInc : RobustInclusion f g)
    (x : Rat) (hx : f.dom x) :
    |g.real (f.real x) - g.nom (f.nom x)| ≤ g.eps + g.lip * f.eps :=
  (composeContract f g hInc).approx x hx

/-- Nominal evaluation of a list of stages applied in order (head first). -/
def chainNom : List RobustContract → Rat → Rat
  | [], x => x
  | c :: cs, x => chainNom cs (c.nom x)

/-- Real evaluation of a list of stages applied in order (head first). -/
def chainReal : List RobustContract → Rat → Rat
  | [], x => x
  | c :: cs, x => chainReal cs (c.real x)

/-- Exact Lipschitz gain product of a stage list. -/
def chainLip : List RobustContract → Rat
  | [] => 1
  | c :: cs => chainLip cs * c.lip

/-- Exact accumulated error bound of a stage list. -/
def chainErr : List RobustContract → Rat
  | [] => 0
  | c :: cs => chainErr cs + chainLip cs * c.eps

/-- Inductive robust-inclusion invariant along a chain starting from nominal state `x_nom`
    and real state `x_real`. -/
def ChainValid : List RobustContract → Rat → Rat → Prop
  | [], _, _ => True
  | c :: cs, x_nom, x_real =>
    c.dom x_nom ∧ c.dom x_real ∧ ChainValid cs (c.nom x_nom) (c.real x_real)

lemma chainLip_nonneg (stages : List RobustContract) : 0 ≤ chainLip stages := by
  induction stages with
  | nil => simp [chainLip]
  | cons c cs ih =>
    simp only [chainLip]
    exact mul_nonneg ih c.lip_nonneg

lemma robust_contract_chain_aux (stages : List RobustContract) :
    ∀ x_nom x_real : Rat, ChainValid stages x_nom x_real →
      |chainReal stages x_real - chainNom stages x_nom| ≤
        chainErr stages + chainLip stages * |x_real - x_nom| := by
  induction stages with
  | nil =>
    intro x_nom x_real _
    simp [chainReal, chainNom, chainErr, chainLip]
  | cons c cs ih =>
    intro x_nom x_real hValid
    rcases hValid with ⟨hDomNom, hDomReal, hTail⟩
    have hStep := ih (c.nom x_nom) (c.real x_real) hTail
    have hStageTri :
        |c.real x_real - c.nom x_nom| ≤
          |c.real x_real - c.nom x_real| + |c.nom x_real - c.nom x_nom| := by
      have hEq :
          c.real x_real - c.nom x_nom =
            (c.real x_real - c.nom x_real) + (c.nom x_real - c.nom x_nom) := by
        ring
      rw [hEq]
      exact abs_add_le _ _
    have hStage : |c.real x_real - c.nom x_nom| ≤ c.eps + c.lip * |x_real - x_nom| := by
      have h1 := c.approx x_real hDomReal
      have h2 := c.lipschitz x_real x_nom hDomReal hDomNom
      linarith
    have hMul :
        chainLip cs * |c.real x_real - c.nom x_nom| ≤
          chainLip cs * (c.eps + c.lip * |x_real - x_nom|) :=
      mul_le_mul_of_nonneg_left hStage (chainLip_nonneg cs)
    simp only [chainReal, chainNom, chainErr, chainLip]
    calc
      |chainReal cs (c.real x_real) - chainNom cs (c.nom x_nom)|
          ≤ chainErr cs + chainLip cs * |c.real x_real - c.nom x_nom| := hStep
      _ ≤ chainErr cs + chainLip cs * (c.eps + c.lip * |x_real - x_nom|) := by linarith
      _ = (chainErr cs + chainLip cs * c.eps) + (chainLip cs * c.lip) * |x_real - x_nom| := by
        ring

/-- **Theorem 7 (Multi-Stage Robust-Inclusion Chain Propagation):**
    For any finite pipeline `stages` satisfying trajectory-level robust inclusion from `x`,
    the accumulated physical-vs-nominal discrepancy is bounded by `chainErr stages`. -/
theorem robust_contract_chain (stages : List RobustContract) (x : Rat)
    (hValid : ChainValid stages x x) :
    |chainReal stages x - chainNom stages x| ≤ chainErr stages := by
  have h := robust_contract_chain_aux stages x x hValid
  simpa using h

/-- Standard `ℓ₁` norm on `Rat × Rat`. -/
def norm1 (v : Rat × Rat) : Rat :=
  |v.1| + |v.2|

lemma norm1_nonneg (v : Rat × Rat) : 0 ≤ norm1 v := by
  unfold norm1
  positivity

/-- **Theorem 8 (Small-Gain Closed-Loop Stability):**
    If two feedback stages `F, G : Rat × Rat → Rat × Rat` satisfy a shared norm gain
    product `L_f * L_g ≤ 1`, then the coupled closed-loop iterates `(G ∘ F)^[n]` obey the
    geometric bound `‖(G ∘ F)^[n] v‖₁ ≤ (L_f * L_g)^n * ‖v‖₁ ≤ ‖v‖₁`. -/
theorem small_gain_loop_stable (F G : Rat × Rat → Rat × Rat) (L_f L_g : Rat)
    (hLf : 0 ≤ L_f) (hLg : 0 ≤ L_g) (hSG : L_f * L_g ≤ 1)
    (hF : ∀ v, norm1 (F v) ≤ L_f * norm1 v)
    (hG : ∀ v, norm1 (G v) ≤ L_g * norm1 v) :
    ∀ n : Nat, ∀ v : Rat × Rat,
      norm1 (((fun w => G (F w))^[n]) v) ≤ (L_f * L_g) ^ n * norm1 v ∧
      norm1 (((fun w => G (F w))^[n]) v) ≤ norm1 v := by
  have hOneStep : ∀ w, norm1 (G (F w)) ≤ (L_f * L_g) * norm1 w := by
    intro w
    have h1 := hG (F w)
    have h2 : L_g * norm1 (F w) ≤ L_g * (L_f * norm1 w) :=
      mul_le_mul_of_nonneg_left (hF w) hLg
    calc
      norm1 (G (F w)) ≤ L_g * norm1 (F w) := h1
      _ ≤ L_g * (L_f * norm1 w) := h2
      _ = (L_f * L_g) * norm1 w := by ring
  have hProdNonneg : 0 ≤ L_f * L_g := mul_nonneg hLf hLg
  intro n
  induction n with
  | zero =>
    intro v
    simp
  | succ k ih =>
    intro v
    rw [Function.iterate_succ_apply']
    have hPrev := (ih v).1
    have hStep := hOneStep (((fun w => G (F w))^[k]) v)
    have hMul :
        (L_f * L_g) * norm1 (((fun w => G (F w))^[k]) v) ≤
          (L_f * L_g) * ((L_f * L_g) ^ k * norm1 v) :=
      mul_le_mul_of_nonneg_left hPrev hProdNonneg
    have hGeom :
        norm1 (G (F (((fun w => G (F w))^[k]) v))) ≤ (L_f * L_g) ^ (k + 1) * norm1 v := by
      calc
        norm1 (G (F (((fun w => G (F w))^[k]) v)))
            ≤ (L_f * L_g) * norm1 (((fun w => G (F w))^[k]) v) := hStep
        _ ≤ (L_f * L_g) * ((L_f * L_g) ^ k * norm1 v) := hMul
        _ = (L_f * L_g) ^ (k + 1) * norm1 v := by ring
    have hPowLe : (L_f * L_g) ^ (k + 1) ≤ 1 := pow_le_one₀ hProdNonneg hSG
    have hBound : (L_f * L_g) ^ (k + 1) * norm1 v ≤ 1 * norm1 v :=
      mul_le_mul_of_nonneg_right hPowLe (norm1_nonneg v)
    exact ⟨hGeom, by linarith⟩

/-- First `2 × 2` rational stage `A = [[1/2, 4/3], [0, 1/2]]`, strictly contracting in `normA`. -/
def mapA (v : Rat × Rat) : Rat × Rat :=
  (((1 : Rat) / 2) * v.1 + ((4 : Rat) / 3) * v.2, ((1 : Rat) / 2) * v.2)

/-- Second `2 × 2` rational stage `B = [[1/2, 0], [4/3, 1/2]]`, strictly contracting in `normB`. -/
def mapB (v : Rat × Rat) : Rat × Rat :=
  (((1 : Rat) / 2) * v.1, ((4 : Rat) / 3) * v.1 + ((1 : Rat) / 2) * v.2)

/-- Local weighted Lyapunov norm certifying strict contraction of `mapA` (`factor = 2/3 < 1`). -/
def normA (v : Rat × Rat) : Rat :=
  |v.1| + 8 * |v.2|

/-- Local weighted Lyapunov norm certifying strict contraction of `mapB` (`factor = 2/3 < 1`). -/
def normB (v : Rat × Rat) : Rat :=
  8 * |v.1| + |v.2|

lemma pow_nine_fourths_ge_linear (n : Nat) : (1 : Rat) + (n : Rat) ≤ ((9 : Rat) / 4) ^ n := by
  induction n with
  | zero => norm_num
  | succ k ih =>
    have h1 : ((9 : Rat) / 4) ^ (k + 1) = ((9 : Rat) / 4) * ((9 : Rat) / 4) ^ k := by ring
    have h2 : ((9 : Rat) / 4) * ((1 : Rat) + (k : Rat)) ≤ ((9 : Rat) / 4) * ((9 : Rat) / 4) ^ k :=
      mul_le_mul_of_nonneg_left ih (by norm_num)
    have hk : (0 : Rat) ≤ (k : Rat) := Nat.cast_nonneg k
    push_cast
    linarith

/-- **Theorem 9 (Coupled-Feedback Instability Beyond Local Bounds):**
    The two explicit `2 × 2` rational linear stages `mapA` and `mapB` are each individually
    strict contractions (contraction factor `2/3 < 1` in their own local norms `normA`,
    `normB`), yet their coupled closed-loop composition `mapB ∘ mapA` has exact rational
    eigenvalue `9/4 > 1` on `(1, 3)` and diverges exponentially beyond any bound `M`. -/
theorem feedback_loop_diverges :
    (∀ v : Rat × Rat, normA (mapA v) ≤ ((2 : Rat) / 3) * normA v) ∧
    (∀ v : Rat × Rat, normB (mapB v) ≤ ((2 : Rat) / 3) * normB v) ∧
    (∀ n : Nat,
      ((fun w => mapB (mapA w))^[n]) (1, 3) =
        (((9 : Rat) / 4) ^ n, 3 * ((9 : Rat) / 4) ^ n)) ∧
    (∀ M : Rat, ∃ n : Nat, M < norm1 (((fun w => mapB (mapA w))^[n]) (1, 3))) := by
  have hA : ∀ v : Rat × Rat, normA (mapA v) ≤ ((2 : Rat) / 3) * normA v := by
    intro v
    unfold normA mapA
    have hTri :
        |((1 : Rat) / 2) * v.1 + ((4 : Rat) / 3) * v.2| ≤
          |((1 : Rat) / 2) * v.1| + |((4 : Rat) / 3) * v.2| := abs_add_le _ _
    have h1 : |((1 : Rat) / 2) * v.1| = ((1 : Rat) / 2) * |v.1| := by
      rw [abs_mul, abs_of_nonneg (by norm_num)]
    have h2 : |((4 : Rat) / 3) * v.2| = ((4 : Rat) / 3) * |v.2| := by
      rw [abs_mul, abs_of_nonneg (by norm_num)]
    have h3 : |((1 : Rat) / 2) * v.2| = ((1 : Rat) / 2) * |v.2| := by
      rw [abs_mul, abs_of_nonneg (by norm_num)]
    have hv1 : 0 ≤ |v.1| := abs_nonneg v.1
    linarith
  have hB : ∀ v : Rat × Rat, normB (mapB v) ≤ ((2 : Rat) / 3) * normB v := by
    intro v
    unfold normB mapB
    have hTri :
        |((4 : Rat) / 3) * v.1 + ((1 : Rat) / 2) * v.2| ≤
          |((4 : Rat) / 3) * v.1| + |((1 : Rat) / 2) * v.2| := abs_add_le _ _
    have h1 : |((1 : Rat) / 2) * v.1| = ((1 : Rat) / 2) * |v.1| := by
      rw [abs_mul, abs_of_nonneg (by norm_num)]
    have h2 : |((4 : Rat) / 3) * v.1| = ((4 : Rat) / 3) * |v.1| := by
      rw [abs_mul, abs_of_nonneg (by norm_num)]
    have h3 : |((1 : Rat) / 2) * v.2| = ((1 : Rat) / 2) * |v.2| := by
      rw [abs_mul, abs_of_nonneg (by norm_num)]
    have hv2 : 0 ≤ |v.2| := abs_nonneg v.2
    linarith
  have hEig : ∀ n : Nat,
      ((fun w => mapB (mapA w))^[n]) (1, 3) =
        (((9 : Rat) / 4) ^ n, 3 * ((9 : Rat) / 4) ^ n) := by
    intro n
    induction n with
    | zero => simp
    | succ k ih =>
      rw [Function.iterate_succ_apply', ih]
      unfold mapA mapB
      ext <;> dsimp <;> ring
  have hDiv : ∀ M : Rat, ∃ n : Nat, M < norm1 (((fun w => mapB (mapA w))^[n]) (1, 3)) := by
    intro M
    obtain ⟨n, hn⟩ := exists_nat_gt M
    refine ⟨n, ?_⟩
    rw [hEig n]
    unfold norm1
    have hPowPos : (0 : Rat) ≤ ((9 : Rat) / 4) ^ n := by positivity
    rw [abs_of_nonneg hPowPos, abs_of_nonneg (by positivity : (0 : Rat) ≤ 3 * ((9 : Rat) / 4) ^ n)]
    have hLin := pow_nine_fourths_ge_linear n
    have hn0 : (0 : Rat) ≤ (n : Rat) := Nat.cast_nonneg n
    linarith
  exact ⟨hA, hB, hEig, hDiv⟩

end RobustContracts

/-! ## Section 3: Adaptive-Experiment Error Amplification & Exact Recursion -/

section AdaptiveExperiment

/-- Prefix projection removing the final outcome of a horizon `H + 1` report string. -/
def outcomePrefix {kY H : Nat} (y : Fin (H + 1) → Fin kY) : Fin H → Fin kY :=
  fun i => y i.castSucc

/-- Algebraic policy-weight envelope on action sequences `a` given an observable `H`-step
    report prefix `yPref`, together with its initial action distribution `p0`.
    **Scope note (R05):** this four-axiom envelope is sufficient for the algebraic weighted
    `L¹` inequality `adaptive_transcript_tv_bound`, but does NOT by itself enforce
    chronological measurability (cf. `anticipatory_causalPolicy_mass_two_counterexample`).
    For genuine probability-valued transcript laws, construct both sides chronologically via
    `SeqPolicy` and `SeqEnv` (`Section 12` below). -/
structure CausalPolicy (kA kY H : Nat) where
  w : (Fin (H + 1) → Fin kA) → (Fin H → Fin kY) → Rat
  p0 : Fin kA → Rat
  w_nonneg : ∀ a yPref, 0 ≤ w a yPref
  w_sum_one : ∀ yPref, ∑ a : Fin (H + 1) → Fin kA, w a yPref = 1
  p0_sum_one : ∑ a0 : Fin kA, p0 a0 = 1
  w_le_p0 : ∀ a yPref, w a yPref ≤ p0 (a 0)

/-- Maximum policy selection weight `c_a = max_y w_π(a, y)` for action sequence `a`. -/
def actionMaxWeight {kA kY H : Nat} (hkY : 0 < kY) (π : CausalPolicy kA kY H)
    (a : Fin (H + 1) → Fin kA) : Rat :=
  Finset.univ.sup'
    ⟨fun _ => ⟨0, hkY⟩, Finset.mem_univ _⟩
    (fun yPref : Fin H → Fin kY => π.w a yPref)

/-- Adaptive amplification factor `C_π = ∑_a c_a`. -/
def amplificationFactor {kA kY H : Nat} (hkY : 0 < kY) (π : CausalPolicy kA kY H) : Rat :=
  ∑ a : Fin (H + 1) → Fin kA, actionMaxWeight hkY π a

/-- **Theorem 10 (Adaptive Amplification Factor Bounds `1 ≤ C_π ≤ min(|A|, |Y|)^{H-1}`):**
    For any causal adaptive policy over `H + 1` rounds (`(H + 1) - 1 = H`) with finite
    alphabets `|A| = kA` and `|Y| = kY`, the amplification factor obeys
    `1 ≤ C_π ≤ min(kA, kY)^H`. -/
theorem adaptive_amplification_factor_bounds {kA kY H : Nat}
    (hkY : 0 < kY) (π : CausalPolicy kA kY H) :
    1 ≤ amplificationFactor hkY π ∧
      amplificationFactor hkY π ≤ (min (kA : Rat) (kY : Rat)) ^ H := by
  have hLower : 1 ≤ amplificationFactor hkY π := by
    let y0 : Fin H → Fin kY := fun _ => ⟨0, hkY⟩
    have hLe :
        ∑ a : Fin (H + 1) → Fin kA, π.w a y0 ≤
          ∑ a : Fin (H + 1) → Fin kA, actionMaxWeight hkY π a := by
      refine Finset.sum_le_sum ?_
      intro a _
      exact Finset.le_sup' (fun yPref => π.w a yPref) (Finset.mem_univ y0)
    rw [π.w_sum_one y0] at hLe
    exact hLe
  have hUpperY : amplificationFactor hkY π ≤ (kY : Rat) ^ H := by
    have hPoint : ∀ a : Fin (H + 1) → Fin kA,
        actionMaxWeight hkY π a ≤ ∑ yPref : Fin H → Fin kY, π.w a yPref := by
      intro a
      unfold actionMaxWeight
      refine Finset.sup'_le _ _ ?_
      intro yPref _
      exact Finset.single_le_sum (fun y' _ => π.w_nonneg a y') (Finset.mem_univ yPref)
    calc
      amplificationFactor hkY π
          ≤ ∑ a : Fin (H + 1) → Fin kA, ∑ yPref : Fin H → Fin kY, π.w a yPref :=
        Finset.sum_le_sum (fun a _ => hPoint a)
      _ = ∑ yPref : Fin H → Fin kY, ∑ a : Fin (H + 1) → Fin kA, π.w a yPref :=
        Finset.sum_comm
      _ = ∑ _yPref : Fin H → Fin kY, (1 : Rat) := by
        refine Finset.sum_congr rfl ?_
        intro yPref _
        exact π.w_sum_one yPref
      _ = (Fintype.card (Fin H → Fin kY) : Rat) := by simp
      _ = (kY : Rat) ^ H := by
        simp [Fintype.card_pi]
  have hUpperA : amplificationFactor hkY π ≤ (kA : Rat) ^ H := by
    have hPoint : ∀ a : Fin (H + 1) → Fin kA, actionMaxWeight hkY π a ≤ π.p0 (a 0) := by
      intro a
      unfold actionMaxWeight
      refine Finset.sup'_le _ _ ?_
      intro yPref _
      exact π.w_le_p0 a yPref
    let e : Fin kA × (Fin H → Fin kA) ≃ (Fin (H + 1) → Fin kA) :=
      Fin.consEquiv (fun _ : Fin (H + 1) => Fin kA)
    have hSum :
        ∑ a : Fin (H + 1) → Fin kA, π.p0 (a 0) = (kA : Rat) ^ H := by
      rw [← Fintype.sum_equiv e (fun p => π.p0 ((e p) 0)) (fun a => π.p0 (a 0)) (fun _ => rfl)]
      have hSimp :
          ∀ p : Fin kA × (Fin H → Fin kA), π.p0 ((e p) 0) = π.p0 p.1 := by
        intro p
        simp [e]
      simp_rw [hSimp]
      rw [Fintype.sum_prod_type]
      simp [Finset.sum_const, nsmul_eq_mul, Fintype.card_pi]
      rw [← Finset.mul_sum, π.p0_sum_one, mul_one]
    calc
      amplificationFactor hkY π
          ≤ ∑ a : Fin (H + 1) → Fin kA, π.p0 (a 0) :=
        Finset.sum_le_sum (fun a _ => hPoint a)
      _ = (kA : Rat) ^ H := hSum
  have hMin : amplificationFactor hkY π ≤ (min (kA : Rat) (kY : Rat)) ^ H := by
    rcases le_total (kA : Rat) (kY : Rat) with hLe | hLe
    · rw [min_eq_left hLe]
      exact hUpperA
    · rw [min_eq_right hLe]
      exact hUpperY
  exact ⟨hLower, hMin⟩

/-- Open-loop total variation distance for fixed action sequence `a`. -/
def openLoopTV {kA kY H : Nat}
    (P Q : (Fin (H + 1) → Fin kA) → (Fin (H + 1) → Fin kY) → Rat)
    (a : Fin (H + 1) → Fin kA) : Rat :=
  ((1 : Rat) / 2) * ∑ y : Fin (H + 1) → Fin kY, |P a y - Q a y|

/-- Weighted `L¹` discrepancy functional over action-observation transcripts under a
    `CausalPolicy` envelope `π` and arbitrary row arrays `P, Q`.
    **Scope note (R05):** this double sum represents a genuine probability-law total variation
    distance when `(π, P)` and `(π, Q)` arise from chronological sequential kernels
    (`SeqPolicy` and `SeqEnv`); see `sequential_transcript_flattening_and_unit_mass` and
    `sequential_transcript_tv_probability_bound` in Section 12. -/
def transcriptTV {kA kY H : Nat} (π : CausalPolicy kA kY H)
    (P Q : (Fin (H + 1) → Fin kA) → (Fin (H + 1) → Fin kY) → Rat) : Rat :=
  ((1 : Rat) / 2) *
    ∑ a : Fin (H + 1) → Fin kA,
      ∑ y : Fin (H + 1) → Fin kY,
        |π.w a (outcomePrefix y) * P a y - π.w a (outcomePrefix y) * Q a y|

/-- **Theorem 11 (Algebraic Weighted Transcript Inequality `transcriptTV π P Q ≤ ∑_a c_a δ_a ≤ C_π δ_*`):**
    Holds algebraically for any `CausalPolicy` envelope `π` and arbitrary arrays `P, Q`.
    When `π = π_seq.toCausalPolicy` and `P = P_seq.prob`, `Q = Q_seq.prob` come from
    chronological sequential kernels (`SeqPolicy` and `SeqEnv`), the left-hand side is
    proved to be the exact total variation distance between two unit-mass probability
    distributions (`sequential_transcript_tv_probability_bound`). -/
theorem adaptive_transcript_tv_bound {kA kY H : Nat} (hkY : 0 < kY)
    (π : CausalPolicy kA kY H)
    (P Q : (Fin (H + 1) → Fin kA) → (Fin (H + 1) → Fin kY) → Rat)
    (δStar : Rat) (hDelta : ∀ a, openLoopTV P Q a ≤ δStar) :
    transcriptTV π P Q ≤
      ∑ a : Fin (H + 1) → Fin kA, actionMaxWeight hkY π a * openLoopTV P Q a ∧
    transcriptTV π P Q ≤ amplificationFactor hkY π * δStar := by
  have h1 :
      transcriptTV π P Q ≤
        ∑ a : Fin (H + 1) → Fin kA, actionMaxWeight hkY π a * openLoopTV P Q a := by
    unfold transcriptTV openLoopTV
    rw [Finset.mul_sum]
    refine Finset.sum_le_sum ?_
    intro a _
    have hInner :
        ∑ y : Fin (H + 1) → Fin kY,
            |π.w a (outcomePrefix y) * P a y - π.w a (outcomePrefix y) * Q a y| ≤
          actionMaxWeight hkY π a *
            ∑ y : Fin (H + 1) → Fin kY, |P a y - Q a y| := by
      rw [Finset.mul_sum]
      refine Finset.sum_le_sum ?_
      intro y _
      have hFac :
          |π.w a (outcomePrefix y) * P a y - π.w a (outcomePrefix y) * Q a y| =
            π.w a (outcomePrefix y) * |P a y - Q a y| := by
        rw [← mul_sub, abs_mul, abs_of_nonneg (π.w_nonneg a (outcomePrefix y))]
      rw [hFac]
      have hLe : π.w a (outcomePrefix y) ≤ actionMaxWeight hkY π a :=
        Finset.le_sup' (fun yPref => π.w a yPref) (Finset.mem_univ (outcomePrefix y))
      exact mul_le_mul_of_nonneg_right hLe (abs_nonneg _)
    have hHalf : (0 : Rat) ≤ (1 : Rat) / 2 := by norm_num
    calc
      ((1 : Rat) / 2) *
          ∑ y : Fin (H + 1) → Fin kY,
            |π.w a (outcomePrefix y) * P a y - π.w a (outcomePrefix y) * Q a y|
          ≤ ((1 : Rat) / 2) *
              (actionMaxWeight hkY π a * ∑ y : Fin (H + 1) → Fin kY, |P a y - Q a y|) :=
        mul_le_mul_of_nonneg_left hInner hHalf
      _ = actionMaxWeight hkY π a *
            (((1 : Rat) / 2) * ∑ y : Fin (H + 1) → Fin kY, |P a y - Q a y|) := by ring
  have h2 :
      ∑ a : Fin (H + 1) → Fin kA, actionMaxWeight hkY π a * openLoopTV P Q a ≤
        amplificationFactor hkY π * δStar := by
    unfold amplificationFactor
    rw [Finset.sum_mul]
    refine Finset.sum_le_sum ?_
    intro a _
    have hca : 0 ≤ actionMaxWeight hkY π a := by
      let y0 : Fin H → Fin kY := fun _ => ⟨0, hkY⟩
      exact le_trans (π.w_nonneg a y0)
        (Finset.le_sup' (fun yPref => π.w a yPref) (Finset.mem_univ y0))
    exact mul_le_mul_of_nonneg_left (hDelta a) hca
  exact ⟨h1, le_trans h1 h2⟩

/-- One-step unnormalized belief pushforward `u ↦ u M_{a, y}`. -/
def pushState {n kA kY : Nat} (u : Fin n → Rat)
    (M : Fin n → Fin kA → Fin kY → Fin n → Rat) (a : Fin kA) (y : Fin kY) : Fin n → Rat :=
  fun j => ∑ i : Fin n, u i * M i a y j

/-- Deterministic adaptive decision tree of horizon `h`. -/
inductive PolicyTree (kA kY : Nat) : Nat → Type
  | leaf : PolicyTree kA kY 0
  | node : {h : Nat} → Fin kA → (Fin kY → PolicyTree kA kY h) → PolicyTree kA kY (h + 1)

/-- Exact transcript TV induced by deterministic adaptive decision tree `π` between two
    hidden-state models `(M, u)` and `(N, v)`. -/
def treeTV {n m kA kY : Nat}
    (M : Fin n → Fin kA → Fin kY → Fin n → Rat)
    (N : Fin m → Fin kA → Fin kY → Fin m → Rat) :
    {h : Nat} → PolicyTree kA kY h → (Fin n → Rat) → (Fin m → Rat) → Rat
  | 0, .leaf, u, v => ((1 : Rat) / 2) * |∑ i : Fin n, u i - ∑ j : Fin m, v j|
  | _ + 1, .node a next, u, v =>
    ∑ y : Fin kY, treeTV M N (next y) (pushState u M a y) (pushState v N a y)

/-- Exact unnormalized minimax dynamic-programming recursion `D_h(u, v)`. -/
def dpTV {n m kA kY : Nat} (hkA : 0 < kA)
    (M : Fin n → Fin kA → Fin kY → Fin n → Rat)
    (N : Fin m → Fin kA → Fin kY → Fin m → Rat) :
    Nat → (Fin n → Rat) → (Fin m → Rat) → Rat
  | 0, u, v => ((1 : Rat) / 2) * |∑ i : Fin n, u i - ∑ j : Fin m, v j|
  | h + 1, u, v =>
    Finset.univ.sup' ⟨⟨0, hkA⟩, Finset.mem_univ _⟩
      (fun a : Fin kA => ∑ y : Fin kY, dpTV hkA M N h (pushState u M a y) (pushState v N a y))

/-- **Theorem 12 (Exact Adaptive Minimax DP `Δ_H = D_H(p, q)`):**
    Every horizon-`h` adaptive decision tree achieves transcript TV at most `dpTV h u v`,
    and there exists an optimal deterministic decision tree attaining `dpTV h u v` exactly. -/
theorem adaptive_dp_exact {n m kA kY : Nat} (hkA : 0 < kA)
    (M : Fin n → Fin kA → Fin kY → Fin n → Rat)
    (N : Fin m → Fin kA → Fin kY → Fin m → Rat) :
    ∀ (h : Nat) (u : Fin n → Rat) (v : Fin m → Rat),
      (∀ π : PolicyTree kA kY h, treeTV M N π u v ≤ dpTV hkA M N h u v) ∧
      (∃ πStar : PolicyTree kA kY h, treeTV M N πStar u v = dpTV hkA M N h u v) := by
  intro h
  induction h with
  | zero =>
    intro u v
    refine ⟨?_, ⟨.leaf, rfl⟩⟩
    intro π
    cases π
    exact le_rfl
  | succ k ih =>
    intro u v
    constructor
    · intro π
      cases π with
      | node a next =>
        simp only [treeTV, dpTV]
        have hBranch :
            ∑ y : Fin kY, treeTV M N (next y) (pushState u M a y) (pushState v N a y) ≤
              ∑ y : Fin kY, dpTV hkA M N k (pushState u M a y) (pushState v N a y) := by
          refine Finset.sum_le_sum ?_
          intro y _
          exact (ih (pushState u M a y) (pushState v N a y)).1 (next y)
        exact le_trans hBranch
          (Finset.le_sup'
            (fun a' : Fin kA =>
              ∑ y : Fin kY, dpTV hkA M N k (pushState u M a' y) (pushState v N a' y))
            (Finset.mem_univ a))
    · have hMax :=
        Finset.exists_mem_eq_sup' (s := (Finset.univ : Finset (Fin kA)))
          ⟨⟨0, hkA⟩, Finset.mem_univ _⟩
          (fun a : Fin kA =>
            ∑ y : Fin kY, dpTV hkA M N k (pushState u M a y) (pushState v N a y))
      rcases hMax with ⟨aStar, _, hEq⟩
      let nextStar : Fin kY → PolicyTree kA kY k := fun y =>
        Classical.choose (ih (pushState u M aStar y) (pushState v N aStar y)).2
      refine ⟨.node aStar nextStar, ?_⟩
      simp only [treeTV, dpTV]
      rw [hEq]
      refine Finset.sum_congr rfl ?_
      intro y _
      exact Classical.choose_spec (ih (pushState u M aStar y) (pushState v N aStar y)).2

/-- Time-indexed adaptive minimax DP recursion with per-step kernels `M_t, N_t`. -/
def dpTVTime {n kA kY : Nat} (hkA : 0 < kA)
    (M N : Nat → Fin n → Fin kA → Fin kY → Fin n → Rat) :
    Nat → (Fin n → Rat) → (Fin n → Rat) → Rat
  | 0, u, v => ((1 : Rat) / 2) * |∑ i : Fin n, u i - ∑ i : Fin n, v i|
  | h + 1, u, v =>
    Finset.univ.sup' ⟨⟨0, hkA⟩, Finset.mem_univ _⟩
      (fun a : Fin kA =>
        ∑ y : Fin kY, dpTVTime hkA M N h (pushState u (M h) a y) (pushState v (N h) a y))

lemma pushState_nonneg {n kA kY : Nat} (v : Fin n → Rat)
    (N : Fin n → Fin kA → Fin kY → Fin n → Rat) (a : Fin kA) (y : Fin kY)
    (hv : ∀ i, 0 ≤ v i) (hN : ∀ i a y j, 0 ≤ N i a y j) :
    ∀ j, 0 ≤ pushState v N a y j := by
  intro j
  unfold pushState
  exact Finset.sum_nonneg (fun i _ => mul_nonneg (hv i) (hN i a y j))

lemma adaptive_tv_recursion_aux {n kA kY : Nat} (hkA : 0 < kA)
    (M N : Nat → Fin n → Fin kA → Fin kY → Fin n → Rat)
    (δ : Nat → Rat)
    (hM_nonneg : ∀ t i a y j, 0 ≤ M t i a y j)
    (hN_nonneg : ∀ t i a y j, 0 ≤ N t i a y j)
    (hM_stoch : ∀ t i a, ∑ y : Fin kY, ∑ j : Fin n, M t i a y j = 1)
    (hN_stoch : ∀ t i a, ∑ y : Fin kY, ∑ j : Fin n, N t i a y j = 1)
    (hStep : ∀ t i a, ((1 : Rat) / 2) * ∑ y : Fin kY, ∑ j : Fin n, |M t i a y j - N t i a y j| ≤ δ t) :
    ∀ (h : Nat) (u v : Fin n → Rat), (∀ i, 0 ≤ v i) →
      dpTVTime hkA M N h u v ≤
        ((1 : Rat) / 2) * (∑ i : Fin n, |u i - v i|) +
          (∑ i : Fin n, v i) * (∑ t ∈ Finset.range h, δ t) := by
  intro h
  induction h with
  | zero =>
    intro u v _
    simp only [dpTVTime, Finset.range_zero, Finset.sum_empty, mul_zero, add_zero]
    have hAbs : |∑ i : Fin n, u i - ∑ i : Fin n, v i| ≤ ∑ i : Fin n, |u i - v i| := by
      rw [← Finset.sum_sub_distrib]
      exact Finset.abs_sum_le_sum_abs _ _
    linarith
  | succ k ih =>
    intro u v hv
    simp only [dpTVTime]
    refine Finset.sup'_le _ _ ?_
    intro a _
    have hIH :
        ∑ y : Fin kY, dpTVTime hkA M N k (pushState u (M k) a y) (pushState v (N k) a y) ≤
          ∑ y : Fin kY,
            (((1 : Rat) / 2) * (∑ j : Fin n, |pushState u (M k) a y j - pushState v (N k) a y j|) +
              (∑ j : Fin n, pushState v (N k) a y j) * (∑ t ∈ Finset.range k, δ t)) := by
      refine Finset.sum_le_sum ?_
      intro y _
      exact ih (pushState u (M k) a y) (pushState v (N k) a y)
        (pushState_nonneg v (N k) a y hv (hN_nonneg k))
    rw [Finset.sum_add_distrib] at hIH
    -- Mass conservation for the second sum: ∑_y ∑_j (v N_{k,a,y})_j = ∑_i v_i
    have hMass :
        ∑ y : Fin kY, ∑ j : Fin n, pushState v (N k) a y j = ∑ i : Fin n, v i := by
      unfold pushState
      calc
        ∑ y : Fin kY, ∑ j : Fin n, ∑ i : Fin n, v i * N k i a y j
            = ∑ y : Fin kY, ∑ i : Fin n, ∑ j : Fin n, v i * N k i a y j := by
          refine Finset.sum_congr rfl (fun y _ => Finset.sum_comm)
        _ = ∑ i : Fin n, ∑ y : Fin kY, ∑ j : Fin n, v i * N k i a y j := Finset.sum_comm
        _ = ∑ i : Fin n, v i * (∑ y : Fin kY, ∑ j : Fin n, N k i a y j) := by
          refine Finset.sum_congr rfl ?_
          intro i _
          simp_rw [← Finset.mul_sum]
        _ = ∑ i : Fin n, v i := by
          refine Finset.sum_congr rfl ?_
          intro i _
          rw [hN_stoch k i a, mul_one]
    have hSecond :
        ∑ y : Fin kY, (∑ j : Fin n, pushState v (N k) a y j) * (∑ t ∈ Finset.range k, δ t) =
          (∑ i : Fin n, v i) * (∑ t ∈ Finset.range k, δ t) := by
      rw [← Finset.sum_mul, hMass]
    -- One-step L1 contraction + kernel perturbation bound for the first sum
    have hFirst :
        ∑ y : Fin kY,
            ((1 : Rat) / 2) * (∑ j : Fin n, |pushState u (M k) a y j - pushState v (N k) a y j|) ≤
          ((1 : Rat) / 2) * (∑ i : Fin n, |u i - v i|) + (∑ i : Fin n, v i) * δ k := by
      have hPoint : ∀ y j,
          |pushState u (M k) a y j - pushState v (N k) a y j| ≤
            (∑ i : Fin n, |u i - v i| * M k i a y j) +
              (∑ i : Fin n, v i * |M k i a y j - N k i a y j|) := by
        intro y j
        unfold pushState
        rw [← Finset.sum_sub_distrib]
        have hSplit :
            ∑ i : Fin n, (u i * M k i a y j - v i * N k i a y j) =
              ∑ i : Fin n, ((u i - v i) * M k i a y j + v i * (M k i a y j - N k i a y j)) := by
          refine Finset.sum_congr rfl (fun i _ => by ring)
        rw [hSplit, ← Finset.sum_add_distrib]
        calc
          |∑ i : Fin n, ((u i - v i) * M k i a y j + v i * (M k i a y j - N k i a y j))|
              ≤ ∑ i : Fin n, |(u i - v i) * M k i a y j + v i * (M k i a y j - N k i a y j)| :=
            Finset.abs_sum_le_sum_abs _ _
          _ ≤ ∑ i : Fin n,
                (|(u i - v i) * M k i a y j| + |v i * (M k i a y j - N k i a y j)|) :=
            Finset.sum_le_sum (fun i _ => abs_add_le _ _)
          _ = ∑ i : Fin n,
                (|u i - v i| * M k i a y j + v i * |M k i a y j - N k i a y j|) := by
            refine Finset.sum_congr rfl ?_
            intro i _
            rw [abs_mul, abs_of_nonneg (hM_nonneg k i a y j), abs_mul, abs_of_nonneg (hv i)]
      have hSumYJ :
          ∑ y : Fin kY, ∑ j : Fin n, |pushState u (M k) a y j - pushState v (N k) a y j| ≤
            (∑ y : Fin kY, ∑ j : Fin n, ∑ i : Fin n, |u i - v i| * M k i a y j) +
              (∑ y : Fin kY, ∑ j : Fin n, ∑ i : Fin n, v i * |M k i a y j - N k i a y j|) := by
        rw [← Finset.sum_add_distrib]
        refine Finset.sum_le_sum ?_
        intro y _
        rw [← Finset.sum_add_distrib]
        exact Finset.sum_le_sum (fun j _ => hPoint y j)
      have hTermA :
          ∑ y : Fin kY, ∑ j : Fin n, ∑ i : Fin n, |u i - v i| * M k i a y j =
            ∑ i : Fin n, |u i - v i| := by
        calc
          ∑ y : Fin kY, ∑ j : Fin n, ∑ i : Fin n, |u i - v i| * M k i a y j
              = ∑ y : Fin kY, ∑ i : Fin n, ∑ j : Fin n, |u i - v i| * M k i a y j :=
            Finset.sum_congr rfl (fun y _ => Finset.sum_comm)
          _ = ∑ i : Fin n, ∑ y : Fin kY, ∑ j : Fin n, |u i - v i| * M k i a y j :=
            Finset.sum_comm
          _ = ∑ i : Fin n, |u i - v i| * (∑ y : Fin kY, ∑ j : Fin n, M k i a y j) := by
            refine Finset.sum_congr rfl (fun i _ => by simp_rw [← Finset.mul_sum])
          _ = ∑ i : Fin n, |u i - v i| := by
            refine Finset.sum_congr rfl (fun i _ => by rw [hM_stoch k i a, mul_one])
      have hTermB :
          ((1 : Rat) / 2) *
              (∑ y : Fin kY, ∑ j : Fin n, ∑ i : Fin n, v i * |M k i a y j - N k i a y j|) ≤
            (∑ i : Fin n, v i) * δ k := by
        have hSwap :
            ∑ y : Fin kY, ∑ j : Fin n, ∑ i : Fin n, v i * |M k i a y j - N k i a y j| =
              ∑ i : Fin n, v i * (∑ y : Fin kY, ∑ j : Fin n, |M k i a y j - N k i a y j|) := by
          calc
            ∑ y : Fin kY, ∑ j : Fin n, ∑ i : Fin n, v i * |M k i a y j - N k i a y j|
                = ∑ y : Fin kY, ∑ i : Fin n, ∑ j : Fin n, v i * |M k i a y j - N k i a y j| :=
              Finset.sum_congr rfl (fun y _ => Finset.sum_comm)
            _ = ∑ i : Fin n, ∑ y : Fin kY, ∑ j : Fin n, v i * |M k i a y j - N k i a y j| :=
              Finset.sum_comm
            _ = ∑ i : Fin n, v i * (∑ y : Fin kY, ∑ j : Fin n, |M k i a y j - N k i a y j|) := by
              refine Finset.sum_congr rfl (fun i _ => by simp_rw [← Finset.mul_sum])
        rw [hSwap, Finset.mul_sum, Finset.sum_mul]
        refine Finset.sum_le_sum ?_
        intro i _
        have hEq :
            ((1 : Rat) / 2) * (v i * ∑ y : Fin kY, ∑ j : Fin n, |M k i a y j - N k i a y j|) =
              v i * (((1 : Rat) / 2) * ∑ y : Fin kY, ∑ j : Fin n, |M k i a y j - N k i a y j|) := by
          ring
        rw [hEq]
        exact mul_le_mul_of_nonneg_left (hStep k i a) (hv i)
      rw [← Finset.mul_sum]
      have hScaled :
          ((1 : Rat) / 2) *
              (∑ y : Fin kY, ∑ j : Fin n, |pushState u (M k) a y j - pushState v (N k) a y j|) ≤
            ((1 : Rat) / 2) * (∑ i : Fin n, |u i - v i|) +
              ((1 : Rat) / 2) *
                (∑ y : Fin kY, ∑ j : Fin n, ∑ i : Fin n, v i * |M k i a y j - N k i a y j|) := by
        have hHalf : (0 : Rat) ≤ (1 : Rat) / 2 := by norm_num
        have hM := mul_le_mul_of_nonneg_left hSumYJ hHalf
        rw [hTermA, mul_add] at hM
        exact hM
      linarith
    rw [Finset.sum_range_succ, mul_add]
    linarith

/-- **Theorem 13 (Adaptive TV Recursion Upper Bound `D_H ≤ ∑_{t < H} δ_t`):**
    When two stochastic reactive models share an initial state distribution `p` and obey
    per-step kernel total-variation bounds `δ_t`, the exact adaptive minimax TV over
    horizon `H` satisfies `D_H(p, p) ≤ ∑_{t < H} δ_t`. -/
theorem adaptive_tv_recursion {n kA kY : Nat} (hkA : 0 < kA)
    (M N : Nat → Fin n → Fin kA → Fin kY → Fin n → Rat)
    (δ : Nat → Rat) (p : Fin n → Rat)
    (hp_nonneg : ∀ i, 0 ≤ p i) (hp_sum : ∑ i : Fin n, p i = 1)
    (hM_nonneg : ∀ t i a y j, 0 ≤ M t i a y j)
    (hN_nonneg : ∀ t i a y j, 0 ≤ N t i a y j)
    (hM_stoch : ∀ t i a, ∑ y : Fin kY, ∑ j : Fin n, M t i a y j = 1)
    (hN_stoch : ∀ t i a, ∑ y : Fin kY, ∑ j : Fin n, N t i a y j = 1)
    (hStep : ∀ t i a, ((1 : Rat) / 2) * ∑ y : Fin kY, ∑ j : Fin n, |M t i a y j - N t i a y j| ≤ δ t)
    (H : Nat) :
    dpTVTime hkA M N H p p ≤ ∑ t ∈ Finset.range H, δ t := by
  have h :=
    adaptive_tv_recursion_aux hkA M N δ hM_nonneg hN_nonneg hM_stoch hN_stoch hStep H p p hp_nonneg
  have hZero : ∑ i : Fin n, |p i - p i| = 0 := by simp
  rw [hZero, hp_sum] at h
  linarith

/-- Explicit 2-round witness model `P` returning uniform `y₀` and constant `y₁ = 0`. -/
def shiftModelP (k : Nat) (hk : 0 < k) :
    (Fin 2 → Fin k) → (Fin 2 → Fin k) → Rat :=
  fun _ y => if y 1 = ⟨0, hk⟩ then (1 : Rat) / k else 0

/-- Explicit 2-round witness model `Q` returning uniform `y₀`, then `y₁ = 1` iff `a₁ = y₀`. -/
def shiftModelQ (k : Nat) (hk2 : 2 ≤ k) :
    (Fin 2 → Fin k) → (Fin 2 → Fin k) → Rat :=
  fun a y =>
    if (a 1 = y 0 ∧ y 1 = ⟨1, by omega⟩) ∨ (a 1 ≠ y 0 ∧ y 1 = ⟨0, by omega⟩)
    then (1 : Rat) / k
    else 0

/-- Explicit adaptive policy choosing `a₀ = 0` and mirroring the first report `a₁ = y₀`. -/
def mirrorPolicy (k : Nat) (hk : 0 < k) : CausalPolicy k k 1 where
  w := fun a yPref => if a 0 = ⟨0, hk⟩ ∧ a 1 = yPref 0 then 1 else 0
  p0 := fun a0 => if a0 = ⟨0, hk⟩ then 1 else 0
  w_nonneg := by
    intro a yPref
    split_ifs <;> norm_num
  w_sum_one := by
    intro yPref
    let aStar : Fin 2 → Fin k := Fin.cons ⟨0, hk⟩ (fun _ => yPref 0)
    have hUnique :
        ∀ a : Fin 2 → Fin k,
          (if a 0 = ⟨0, hk⟩ ∧ a 1 = yPref 0 then (1 : Rat) else 0) =
            if a = aStar then 1 else 0 := by
      intro a
      by_cases h : a = aStar
      · subst h
        simp [aStar]
      · have hNot : ¬ (a 0 = ⟨0, hk⟩ ∧ a 1 = yPref 0) := by
          intro ⟨h0, h1⟩
          apply h
          funext i
          fin_cases i
          · simpa [aStar] using h0
          · simpa [aStar] using h1
        simp [h, hNot]
    simp_rw [hUnique]
    simp
  p0_sum_one := by
    simp
  w_le_p0 := by
    intro a yPref
    by_cases h0 : a 0 = ⟨0, hk⟩
    · by_cases h1 : a 1 = yPref 0 <;> simp [h0, h1]
    · simp [h0]

/-- **Theorem 14 (Adaptive Querying Strictly Amplifies Shift & Attains `C_π = k`):**
    For every alphabet size `k ≥ 2` at horizon `H = 2`, every fixed open-loop action
    sequence has discrepancy `1 / k`, whereas the adaptive mirror policy attains
    transcript TV `1` with amplification factor `C_π = k = min(k, k)^{2-1}`, strictly
    exceeding the open-loop discrepancy `1 / k < 1`. -/
theorem adaptive_amplifies_shift (k : Nat) (hk2 : 2 ≤ k) :
    let hk : 0 < k := by omega
    let π := mirrorPolicy k hk
    (∀ a : Fin 2 → Fin k, openLoopTV (shiftModelP k hk) (shiftModelQ k hk2) a = (1 : Rat) / k) ∧
    transcriptTV π (shiftModelP k hk) (shiftModelQ k hk2) = 1 ∧
    amplificationFactor hk π = (k : Rat) ∧
    (∀ a : Fin 2 → Fin k,
      openLoopTV (shiftModelP k hk) (shiftModelQ k hk2) a <
        transcriptTV π (shiftModelP k hk) (shiftModelQ k hk2)) := by
  intro hk π
  have hkPos : (0 : Rat) < (k : Rat) := by exact_mod_cast hk
  have hkNe : (k : Rat) ≠ 0 := ne_of_gt hkPos
  have h01Ne : (⟨0, hk⟩ : Fin k) ≠ ⟨1, by omega⟩ := by
    intro h
    have hv := congrArg Fin.val h
    simp at hv
  -- Equiv splitting Fin 2 → Fin k into (y0, y1)
  let ePair : Fin k × Fin k ≃ (Fin 2 → Fin k) :=
    { toFun := fun p => Fin.cons p.1 (fun _ => p.2)
      invFun := fun f => (f 0, f 1)
      left_inv := by intro ⟨a, b⟩; rfl
      right_inv := by
        intro f
        funext i
        fin_cases i <;> rfl }
  have hRowDiff : ∀ (a1 y0 : Fin k),
      ∑ y1 : Fin k,
        |shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1)) -
          shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1))| =
        if a1 = y0 then (2 : Rat) / k else 0 := by
    intro a1 y0
    by_cases hEq : a1 = y0
    · have hTerm : ∀ y1 : Fin k,
          |shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1)) -
            shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1))| =
            (if y1 = ⟨0, hk⟩ then (1 : Rat) / k else 0) +
              (if y1 = ⟨1, by omega⟩ then (1 : Rat) / k else 0) := by
        intro y1
        unfold shiftModelP shiftModelQ
        simp only [ePair, Equiv.coe_fn_mk, Fin.cons_zero, hEq]
        by_cases hy0 : y1 = ⟨0, hk⟩
        · subst hy0
          simp [h01Ne]
        · by_cases hy1 : y1 = ⟨1, by omega⟩
          · subst hy1
            simp [hy0]
          · simp [hy0, hy1]
      simp_rw [hTerm, Finset.sum_add_distrib]
      simp [hEq]
      ring
    · have hTerm : ∀ y1 : Fin k,
          |shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1)) -
            shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1))| = 0 := by
        intro y1
        unfold shiftModelP shiftModelQ
        simp [ePair, hEq]
      simp [hTerm, hEq]
  have hOpen : ∀ a : Fin 2 → Fin k,
      openLoopTV (shiftModelP k hk) (shiftModelQ k hk2) a = (1 : Rat) / k := by
    intro a
    unfold openLoopTV
    have hIndep : ∀ y : Fin 2 → Fin k,
        |shiftModelP k hk a y - shiftModelQ k hk2 a y| =
          |shiftModelP k hk (ePair (⟨0, hk⟩, a 1)) y -
            shiftModelQ k hk2 (ePair (⟨0, hk⟩, a 1)) y| := by
      intro y
      unfold shiftModelP shiftModelQ
      simp [ePair]
    simp_rw [hIndep]
    rw [← Fintype.sum_equiv ePair
      (fun p =>
        |shiftModelP k hk (ePair (⟨0, hk⟩, a 1)) (ePair p) -
          shiftModelQ k hk2 (ePair (⟨0, hk⟩, a 1)) (ePair p)|)
      (fun y =>
        |shiftModelP k hk (ePair (⟨0, hk⟩, a 1)) y -
          shiftModelQ k hk2 (ePair (⟨0, hk⟩, a 1)) y|)
      (fun _ => rfl)]
    rw [Fintype.sum_prod_type]
    simp_rw [hRowDiff (a 1)]
    have hSingle : ∑ y0 : Fin k, (if a 1 = y0 then (2 : Rat) / k else 0) = (2 : Rat) / k := by
      simp
    rw [hSingle]
    ring
  have hTrans : transcriptTV π (shiftModelP k hk) (shiftModelQ k hk2) = 1 := by
    unfold transcriptTV
    rw [Finset.sum_comm]
    have hInnerY : ∀ y : Fin 2 → Fin k,
        ∑ a : Fin 2 → Fin k,
          |π.w a (outcomePrefix y) * shiftModelP k hk a y -
            π.w a (outcomePrefix y) * shiftModelQ k hk2 a y| =
          |shiftModelP k hk (ePair (⟨0, hk⟩, y 0)) y -
            shiftModelQ k hk2 (ePair (⟨0, hk⟩, y 0)) y| := by
      intro y
      let aY : Fin 2 → Fin k := ePair (⟨0, hk⟩, y 0)
      have hTerm : ∀ a : Fin 2 → Fin k,
          |π.w a (outcomePrefix y) * shiftModelP k hk a y -
            π.w a (outcomePrefix y) * shiftModelQ k hk2 a y| =
            if a = aY then |shiftModelP k hk aY y - shiftModelQ k hk2 aY y| else 0 := by
        intro a
        by_cases ha : a = aY
        · subst ha
          have hw : π.w aY (outcomePrefix y) = 1 := by
            simp [π, mirrorPolicy, aY, ePair, outcomePrefix]
          simp [hw]
        · have hNot : ¬ (a 0 = ⟨0, hk⟩ ∧ a 1 = y 0) := by
            intro ⟨h0, h1⟩
            apply ha
            funext i
            fin_cases i
            · simpa [aY, ePair] using h0
            · simpa [aY, ePair] using h1
          have hw : π.w a (outcomePrefix y) = 0 := by
            simp [π, mirrorPolicy, outcomePrefix, hNot]
          simp [ha, hw]
      simp_rw [hTerm]
      simp [aY]
    simp_rw [hInnerY]
    rw [← Fintype.sum_equiv ePair
      (fun p =>
        |shiftModelP k hk (ePair (⟨0, hk⟩, (ePair p) 0)) (ePair p) -
          shiftModelQ k hk2 (ePair (⟨0, hk⟩, (ePair p) 0)) (ePair p)|)
      (fun y =>
        |shiftModelP k hk (ePair (⟨0, hk⟩, y 0)) y -
          shiftModelQ k hk2 (ePair (⟨0, hk⟩, y 0)) y|)
      (fun _ => rfl)]
    rw [Fintype.sum_prod_type]
    have hRow : ∀ y0 : Fin k,
        ∑ y1 : Fin k,
          |shiftModelP k hk (ePair (⟨0, hk⟩, (ePair (y0, y1)) 0)) (ePair (y0, y1)) -
            shiftModelQ k hk2 (ePair (⟨0, hk⟩, (ePair (y0, y1)) 0)) (ePair (y0, y1))| =
          (2 : Rat) / k := by
      intro y0
      have h0 : ∀ y1 : Fin k, (ePair (y0, y1)) 0 = y0 := fun _ => rfl
      simp_rw [h0]
      rw [hRowDiff y0 y0]
      simp
    simp_rw [hRow]
    simp only [Finset.sum_const, Finset.card_univ, Fintype.card_fin, nsmul_eq_mul]
    field_simp [hkNe]
  have hAmp : amplificationFactor hk π = (k : Rat) := by
    unfold amplificationFactor actionMaxWeight
    have hVal : ∀ a : Fin 2 → Fin k,
        Finset.univ.sup' ⟨fun _ => ⟨0, hk⟩, Finset.mem_univ _⟩ (fun yPref : Fin 1 → Fin k => π.w a yPref) =
          if a 0 = ⟨0, hk⟩ then (1 : Rat) else 0 := by
      intro a
      by_cases h0 : a 0 = ⟨0, hk⟩
      · apply le_antisymm
        · refine Finset.sup'_le _ _ ?_
          intro yPref _
          by_cases h1 : a 1 = yPref 0 <;> simp [π, mirrorPolicy, h0, h1]
        · let yHit : Fin 1 → Fin k := fun _ => a 1
          have hHit : π.w a yHit = 1 := by simp [π, mirrorPolicy, h0, yHit]
          have hLe := Finset.le_sup' (fun yPref : Fin 1 → Fin k => π.w a yPref) (Finset.mem_univ yHit)
          simpa [h0, hHit] using hLe
      · apply le_antisymm
        · refine Finset.sup'_le _ _ ?_
          intro yPref _
          simp [π, mirrorPolicy, h0]
        · let y0 : Fin 1 → Fin k := fun _ => ⟨0, hk⟩
          have hZero : π.w a y0 = 0 := by simp [π, mirrorPolicy, h0]
          have hLe := Finset.le_sup' (fun yPref : Fin 1 → Fin k => π.w a yPref) (Finset.mem_univ y0)
          simpa [h0, hZero] using hLe
    simp_rw [hVal]
    rw [← Fintype.sum_equiv ePair
      (fun p => if (ePair p) 0 = ⟨0, hk⟩ then (1 : Rat) else 0)
      (fun a => if a 0 = ⟨0, hk⟩ then (1 : Rat) else 0)
      (fun _ => rfl)]
    rw [Fintype.sum_prod_type]
    have h0 : ∀ p : Fin k × Fin k, (ePair p) 0 = p.1 := fun _ => rfl
    simp_rw [h0]
    simp [Finset.sum_const, nsmul_eq_mul]
  have hStrict : ∀ a : Fin 2 → Fin k,
      openLoopTV (shiftModelP k hk) (shiftModelQ k hk2) a <
        transcriptTV π (shiftModelP k hk) (shiftModelQ k hk2) := by
    intro a
    rw [hOpen a, hTrans]
    have h2k : (2 : Rat) ≤ (k : Rat) := by exact_mod_cast hk2
    rw [div_lt_one hkPos]
    linarith
  exact ⟨hOpen, hTrans, hAmp, hStrict⟩

end AdaptiveExperiment

/-! ## Section 4: Conditional Scientific Release Bound & Sharpness -/

section ConditionalRelease

/-- Probability of event `A` under a finite distribution `P : Fin n → Rat`. -/
def prob {n : Nat} (P : Fin n → Rat) (A : Finset (Fin n)) : Rat :=
  ∑ i ∈ A, P i

/-- Total variation distance between two finite probability distributions `P, Q : Fin n → Rat`. -/
def tvDist {n : Nat} (P Q : Fin n → Rat) : Rat :=
  ((1 : Rat) / 2) * ∑ i : Fin n, |P i - Q i|

/-- Conditional probability `P(E | S) = P(E ∩ S) / P(S)`. -/
def condProb {n : Nat} (P : Fin n → Rat) (E S : Finset (Fin n)) : Rat :=
  prob P (E ∩ S) / prob P S

/-- Full conditional total variation distance between `P(· | S)` and `Q(· | S)`. -/
def tvCond {n : Nat} (P Q : Fin n → Rat) (S : Finset (Fin n)) : Rat :=
  ((1 : Rat) / 2) * ∑ i ∈ S, |P i / prob P S - Q i / prob Q S|

/-- **Theorem 15 (Event-Level TV Bound):**
    For any finite probability distributions `P, Q : Fin n → Rat` summing to `1` and any
    measurable event `A : Finset (Fin n)`, `|P(A) - Q(A)| ≤ TV(P, Q)`. -/
theorem tv_event_bound {n : Nat} (P Q : Fin n → Rat)
    (hPsum : ∑ i : Fin n, P i = 1) (hQsum : ∑ i : Fin n, Q i = 1)
    (A : Finset (Fin n)) :
    |prob P A - prob Q A| ≤ tvDist P Q := by
  have hSplit : ∀ f : Fin n → Rat,
      ∑ i ∈ A, f i + ∑ i ∈ Aᶜ, f i = ∑ i : Fin n, f i := by
    intro f
    rw [Finset.sum_add_sum_compl]
  have hZero :
      (∑ i ∈ A, (P i - Q i)) + (∑ i ∈ Aᶜ, (P i - Q i)) = 0 := by
    rw [hSplit (fun i => P i - Q i), Finset.sum_sub_distrib, hPsum, hQsum, sub_self]
  have hComp : ∑ i ∈ Aᶜ, (P i - Q i) = -(∑ i ∈ A, (P i - Q i)) := by linarith
  have hAbs1 : |∑ i ∈ A, (P i - Q i)| ≤ ∑ i ∈ A, |P i - Q i| :=
    Finset.abs_sum_le_sum_abs _ _
  have hAbs2 : |∑ i ∈ Aᶜ, (P i - Q i)| ≤ ∑ i ∈ Aᶜ, |P i - Q i| :=
    Finset.abs_sum_le_sum_abs _ _
  rw [hComp, abs_neg] at hAbs2
  have hSumAbs : ∑ i ∈ A, |P i - Q i| + ∑ i ∈ Aᶜ, |P i - Q i| = ∑ i : Fin n, |P i - Q i| :=
    hSplit (fun i => |P i - Q i|)
  have hDiff : prob P A - prob Q A = ∑ i ∈ A, (P i - Q i) := by
    unfold prob
    rw [Finset.sum_sub_distrib]
  unfold tvDist
  rw [hDiff]
  linarith

lemma prob_nonneg {n : Nat} (P : Fin n → Rat) (hP : ∀ i, 0 ≤ P i) (A : Finset (Fin n)) :
    0 ≤ prob P A :=
  Finset.sum_nonneg (fun i _ => hP i)

lemma prob_mono {n : Nat} (P : Fin n → Rat) (hP : ∀ i, 0 ≤ P i)
    {A B : Finset (Fin n)} (hAB : A ⊆ B) :
    prob P A ≤ prob P B :=
  Finset.sum_le_sum_of_subset_of_nonneg hAB (fun i _ _ => hP i)

lemma condProb_bound_one_side {n : Nat} (P Q : Fin n → Rat)
    (hQ_nonneg : ∀ i, 0 ≤ Q i)
    (hP_sum : ∑ i : Fin n, P i = 1) (hQ_sum : ∑ i : Fin n, Q i = 1)
    (E S : Finset (Fin n)) (hPS : 0 < prob P S) (hQS : 0 < prob Q S)
    (hGe : prob Q S ≤ prob P S) (δ : Rat) (hTV : tvDist P Q ≤ δ) :
    |condProb P E S - condProb Q E S| ≤ δ / prob P S := by
  set p := prob P S
  set q := prob Q S
  set a := prob P (E ∩ S)
  set b := prob Q (E ∩ S)
  have hRatioGe : (1 : Rat) ≤ p / q := (one_le_div hQS).2 hGe
  have hb0 : 0 ≤ b := prob_nonneg Q hQ_nonneg (E ∩ S)
  have hpNe : p ≠ 0 := ne_of_gt hPS
  have hqNe : q ≠ 0 := ne_of_gt hQS
  rw [abs_le]
  constructor
  · -- Show -(δ / p) ≤ a / p - b / q, i.e., b / q - a / p ≤ δ / p
    set a' := prob P (S \ E)
    set b' := prob Q (S \ E)
    have hPartP : a + a' = p := by
      unfold a a' p prob
      have hDisj : Disjoint (E ∩ S) (S \ E) := by
        rw [Finset.disjoint_left]
        intro x hx1 hx2
        exact (Finset.mem_sdiff.1 hx2).2 (Finset.mem_inter.1 hx1).1
      have hUnion : (E ∩ S) ∪ (S \ E) = S := by
        ext x
        simp only [Finset.mem_union, Finset.mem_inter, Finset.mem_sdiff]
        tauto
      rw [← Finset.sum_union hDisj, hUnion]
    have hPartQ : b + b' = q := by
      unfold b b' q prob
      have hDisj : Disjoint (E ∩ S) (S \ E) := by
        rw [Finset.disjoint_left]
        intro x hx1 hx2
        exact (Finset.mem_sdiff.1 hx2).2 (Finset.mem_inter.1 hx1).1
      have hUnion : (E ∩ S) ∪ (S \ E) = S := by
        ext x
        simp only [Finset.mem_union, Finset.mem_inter, Finset.mem_sdiff]
        tauto
      rw [← Finset.sum_union hDisj, hUnion]
    have hb'0 : 0 ≤ b' := prob_nonneg Q hQ_nonneg (S \ E)
    have hSwap : b / q - a / p = a' / p - b' / q := by
      have ha' : a' = p - a := by linarith
      have hb' : b' = q - b := by linarith
      rw [ha', hb']
      field_simp [hpNe, hqNe]
      ring
    have hMul : p * (a' / p - b' / q) = a' - (p / q) * b' := by
      field_simp [hpNe, hqNe]
    have hStep1 : a' - (p / q) * b' ≤ a' - b' := by
      have : b' ≤ (p / q) * b' := by nlinarith
      linarith
    have hEvent : a' - b' ≤ δ := by
      have hEv := tv_event_bound P Q hP_sum hQ_sum (S \ E)
      have hLe : a' - b' ≤ |a' - b'| := le_abs_self _
      linarith
    have hProd : p * (b / q - a / p) ≤ δ := by
      rw [hSwap, hMul]
      linarith
    have hDiv : b / q - a / p ≤ δ / p := (le_div_iff₀' hPS).2 hProd
    unfold condProb
    linarith
  · -- Show a / p - b / q ≤ δ / p
    have hMul : p * (a / p - b / q) = a - (p / q) * b := by
      field_simp [hpNe, hqNe]
    have hStep1 : a - (p / q) * b ≤ a - b := by
      have : b ≤ (p / q) * b := by nlinarith
      linarith
    have hEvent : a - b ≤ δ := by
      have hEv := tv_event_bound P Q hP_sum hQ_sum (E ∩ S)
      have hLe : a - b ≤ |a - b| := le_abs_self _
      linarith
    have hProd : p * (a / p - b / q) ≤ δ := by
      rw [hMul]
      linarith
    have hDiv : a / p - b / q ≤ δ / p := (le_div_iff₀' hPS).2 hProd
    unfold condProb
    exact hDiv

/-- **Theorem 16 (Conditional Scientific Release Event Bound):**
    If two transcript laws `P, Q` satisfy `TV(P, Q) ≤ δ` and release event `S` has positive
    probability under both laws, then for every downstream failure event `E`:
    `|P(E | S) - Q(E | S)| ≤ min(1, δ / max(P(S), Q(S)))`. -/
theorem conditional_release_event_bound {n : Nat} (P Q : Fin n → Rat)
    (hP_nonneg : ∀ i, 0 ≤ P i) (hQ_nonneg : ∀ i, 0 ≤ Q i)
    (hP_sum : ∑ i : Fin n, P i = 1) (hQ_sum : ∑ i : Fin n, Q i = 1)
    (E S : Finset (Fin n)) (hPS : 0 < prob P S) (hQS : 0 < prob Q S)
    (δ : Rat) (hTV : tvDist P Q ≤ δ) :
    |condProb P E S - condProb Q E S| ≤ min 1 (δ / max (prob P S) (prob Q S)) := by
  have hLeOne : |condProb P E S - condProb Q E S| ≤ 1 := by
    unfold condProb
    have hP0 : 0 ≤ prob P (E ∩ S) / prob P S :=
      div_nonneg (prob_nonneg P hP_nonneg (E ∩ S)) (le_of_lt hPS)
    have hP1 : prob P (E ∩ S) / prob P S ≤ 1 :=
      (div_le_one hPS).2 (prob_mono P hP_nonneg Finset.inter_subset_right)
    have hQ0 : 0 ≤ prob Q (E ∩ S) / prob Q S :=
      div_nonneg (prob_nonneg Q hQ_nonneg (E ∩ S)) (le_of_lt hQS)
    have hQ1 : prob Q (E ∩ S) / prob Q S ≤ 1 :=
      (div_le_one hQS).2 (prob_mono Q hQ_nonneg Finset.inter_subset_right)
    rw [abs_le]
    constructor <;> linarith
  have hLeRatio : |condProb P E S - condProb Q E S| ≤ δ / max (prob P S) (prob Q S) := by
    rcases le_total (prob Q S) (prob P S) with hGe | hLe
    · rw [max_eq_left hGe]
      exact condProb_bound_one_side P Q hQ_nonneg hP_sum hQ_sum E S hPS hQS hGe δ hTV
    · rw [max_eq_right hLe, abs_sub_comm]
      have hTVsym : tvDist Q P ≤ δ := by
        have hEq : tvDist Q P = tvDist P Q := by
          unfold tvDist
          congr 1
          refine Finset.sum_congr rfl (fun i _ => abs_sub_comm _ _)
        linarith
      exact condProb_bound_one_side Q P hP_nonneg hQ_sum hP_sum E S hQS hPS hLe δ hTVsym
  exact le_min hLeOne hLeRatio

/-- **Theorem 17 (Full Conditional Total-Variation Release Bound):**
    Conditioning a `δ`-close pair `(P, Q)` on a positive-probability release event `S`
    inflates the full conditional total-variation distance by at most
    `min(1, δ / max(P(S), Q(S)))`. -/
theorem conditional_release_tv_bound {n : Nat} (P Q : Fin n → Rat)
    (hP_nonneg : ∀ i, 0 ≤ P i) (hQ_nonneg : ∀ i, 0 ≤ Q i)
    (hP_sum : ∑ i : Fin n, P i = 1) (hQ_sum : ∑ i : Fin n, Q i = 1)
    (S : Finset (Fin n)) (hPS : 0 < prob P S) (hQS : 0 < prob Q S)
    (δ : Rat) (hTV : tvDist P Q ≤ δ) :
    tvCond P Q S ≤ min 1 (δ / max (prob P S) (prob Q S)) := by
  let μ : Fin n → Rat := fun i => P i / prob P S
  let ν : Fin n → Rat := fun i => Q i / prob Q S
  let E : Finset (Fin n) := S.filter (fun i => ν i ≤ μ i)
  have hEsub : E ⊆ S := Finset.filter_subset _ _
  have hSumMu : ∑ i ∈ S, μ i = 1 := by
    unfold μ
    rw [← Finset.sum_div]
    exact div_self (ne_of_gt hPS)
  have hSumNu : ∑ i ∈ S, ν i = 1 := by
    unfold ν
    rw [← Finset.sum_div]
    exact div_self (ne_of_gt hQS)
  have hSplit : ∀ f : Fin n → Rat,
      ∑ i ∈ S, f i = ∑ i ∈ E, f i + ∑ i ∈ S \ E, f i := by
    intro f
    have hDisj : Disjoint E (S \ E) := Finset.disjoint_sdiff
    have hUnion : E ∪ (S \ E) = S := Finset.union_sdiff_of_subset hEsub
    rw [← Finset.sum_union hDisj, hUnion]
  have hBal : ∑ i ∈ E, (μ i - ν i) + ∑ i ∈ S \ E, (μ i - ν i) = 0 := by
    rw [← hSplit (fun i => μ i - ν i), Finset.sum_sub_distrib, hSumMu, hSumNu, sub_self]
  have hPos : ∑ i ∈ E, |μ i - ν i| = ∑ i ∈ E, (μ i - ν i) := by
    refine Finset.sum_congr rfl ?_
    intro i hi
    have hGe : ν i ≤ μ i := (Finset.mem_filter.1 hi).2
    exact abs_of_nonneg (sub_nonneg.2 hGe)
  have hNeg : ∑ i ∈ S \ E, |μ i - ν i| = -(∑ i ∈ S \ E, (μ i - ν i)) := by
    rw [← Finset.sum_neg_distrib]
    refine Finset.sum_congr rfl ?_
    intro i hi
    have hMemS : i ∈ S := (Finset.mem_sdiff.1 hi).1
    have hNotE : i ∉ E := (Finset.mem_sdiff.1 hi).2
    have hLt : μ i < ν i := by
      by_contra hNotLt
      have hGe : ν i ≤ μ i := le_of_not_gt hNotLt
      exact hNotE (Finset.mem_filter.2 ⟨hMemS, hGe⟩)
    rw [abs_of_neg (sub_neg.2 hLt)]
  have hTvEq : tvCond P Q S = condProb P E S - condProb Q E S := by
    have hSumAbs : ∑ i ∈ S, |μ i - ν i| = 2 * ∑ i ∈ E, (μ i - ν i) := by
      rw [hSplit (fun i => |μ i - ν i|), hPos, hNeg]
      linarith
    have hCondEq : ∑ i ∈ E, (μ i - ν i) = condProb P E S - condProb Q E S := by
      unfold condProb μ ν
      rw [Finset.sum_sub_distrib, ← Finset.sum_div, ← Finset.sum_div, Finset.inter_eq_left.2 hEsub]
      rfl
    unfold tvCond
    change ((1 : Rat) / 2) * ∑ i ∈ S, |μ i - ν i| = condProb P E S - condProb Q E S
    rw [hSumAbs, hCondEq]
    ring
  have hEv := conditional_release_event_bound P Q hP_nonneg hQ_nonneg hP_sum hQ_sum E S hPS hQS δ hTV
  have hLeAbs : condProb P E S - condProb Q E S ≤ |condProb P E S - condProb Q E S| :=
    le_abs_self _
  linarith

/-- Sharpness witness distribution `P` on `Fin 3` (`0` = released-fail, `1` = released-pass,
    `2` = rejected) with release probability `γ` and unconditional TV shift `δ`. -/
def sharpP (γ δ : Rat) : Fin 3 → Rat :=
  ![δ, γ - δ, 1 - γ]

/-- Sharpness witness distribution `Q` on `Fin 3` with zero release failure mass. -/
def sharpQ (γ : Rat) : Fin 3 → Rat :=
  ![0, γ, 1 - γ]

/-- **Theorem 18 (Exact Sharpness of the Conditional Release Bound):**
    For every release probability `0 < γ ≤ 1` and shift `0 ≤ δ ≤ γ`, the 3-outcome pair
    `(sharpP γ δ, sharpQ γ)` satisfies `TV(P, Q) = δ`, `P(S) = Q(S) = γ`, and attains exact
    equality in both event-level and full conditional-TV release amplification:
    `|P(E|S) - Q(E|S)| = tvCond P Q S = δ / max(P(S), Q(S))`. -/
theorem conditional_release_sharpness (γ δ : Rat)
    (hγPos : 0 < γ) (hγLe : γ ≤ 1) (hδNonneg : 0 ≤ δ) (hδLe : δ ≤ γ) :
    let P := sharpP γ δ
    let Q := sharpQ γ
    let S : Finset (Fin 3) := {0, 1}
    let E : Finset (Fin 3) := {0}
    (∀ i, 0 ≤ P i) ∧ (∑ i : Fin 3, P i = 1) ∧
    (∀ i, 0 ≤ Q i) ∧ (∑ i : Fin 3, Q i = 1) ∧
    tvDist P Q = δ ∧
    prob P S = γ ∧ prob Q S = γ ∧
    |condProb P E S - condProb Q E S| = δ / max (prob P S) (prob Q S) ∧
    tvCond P Q S = δ / max (prob P S) (prob Q S) := by
  intro P Q S E
  have hγNe : γ ≠ 0 := ne_of_gt hγPos
  have hP0 : ∀ i : Fin 3, 0 ≤ P i := by
    intro i
    fin_cases i <;> simp [P, sharpP] <;> linarith
  have hPsum : ∑ i : Fin 3, P i = 1 := by
    simp [Fin.sum_univ_three, P, sharpP]
  have hQ0 : ∀ i : Fin 3, 0 ≤ Q i := by
    intro i
    fin_cases i <;> simp [Q, sharpQ] <;> linarith
  have hQsum : ∑ i : Fin 3, Q i = 1 := by
    simp [Fin.sum_univ_three, Q, sharpQ]
  have hTV : tvDist P Q = δ := by
    unfold tvDist
    simp [Fin.sum_univ_three, P, Q, sharpP, sharpQ, abs_of_nonneg hδNonneg]
    ring
  have hPS : prob P S = γ := by
    unfold prob
    simp [S, P, sharpP]
  have hQS : prob Q S = γ := by
    unfold prob
    simp [S, Q, sharpQ]
  have hCondEv : |condProb P E S - condProb Q E S| = δ / max (prob P S) (prob Q S) := by
    rw [hPS, hQS, max_self]
    unfold condProb
    have hES : E ∩ S = {0} := by decide
    rw [hES, hPS, hQS]
    unfold prob
    simp only [Finset.sum_singleton, P, Q, sharpP, sharpQ, Matrix.cons_val_zero,
      zero_div, sub_zero]
    exact abs_of_nonneg (div_nonneg hδNonneg (le_of_lt hγPos))
  have hTvC : tvCond P Q S = δ / max (prob P S) (prob Q S) := by
    rw [hPS, hQS, max_self]
    unfold tvCond
    rw [hPS, hQS]
    have h01 : (0 : Fin 3) ≠ 1 := by decide
    rw [Finset.sum_pair h01]
    simp only [P, Q, sharpP, sharpQ, Matrix.cons_val_zero, Matrix.cons_val_one,
      zero_div, sub_zero]
    have h1 : |δ / γ| = δ / γ := abs_of_nonneg (div_nonneg hδNonneg (le_of_lt hγPos))
    have h2 : |(γ - δ) / γ - γ / γ| = δ / γ := by
      have hEq : (γ - δ) / γ - γ / γ = -(δ / γ) := by
        field_simp [hγNe]
        ring
      rw [hEq, abs_neg, abs_of_nonneg (div_nonneg hδNonneg (le_of_lt hγPos))]
    rw [h1, h2]
    ring
  exact ⟨hP0, hPsum, hQ0, hQsum, hTV, hPS, hQS, hCondEv, hTvC⟩

end ConditionalRelease

/-! ## Section 5: Adaptive Channel Separation, Mixture Interpolation & Compounded Release -/

section AdaptiveDeepening

/-- **Theorem 19 (Non-Adaptive Open-Loop Schedules Incur Zero Amplification):**
    If a causal policy `π` is non-adaptive (its action weights do not depend on observed
    outcome prefixes), then `C_π = 1` identically and the adaptive transcript total-variation
    distance obeys `TV(P^π, Q^π) ≤ δ_*` with zero horizon amplification. -/
theorem non_adaptive_schedule_no_amplification {kA kY H : Nat} (hkY : 0 < kY)
    (π : CausalPolicy kA kY H)
    (hNonAdapt : ∀ a yPref₁ yPref₂, π.w a yPref₁ = π.w a yPref₂)
    (P Q : (Fin (H + 1) → Fin kA) → (Fin (H + 1) → Fin kY) → Rat)
    (δStar : Rat) (hDelta : ∀ a, openLoopTV P Q a ≤ δStar) :
    amplificationFactor hkY π = 1 ∧ transcriptTV π P Q ≤ δStar := by
  let y0 : Fin H → Fin kY := fun _ => ⟨0, hkY⟩
  have hMaxEq : ∀ a : Fin (H + 1) → Fin kA, actionMaxWeight hkY π a = π.w a y0 := by
    intro a
    unfold actionMaxWeight
    apply le_antisymm
    · refine Finset.sup'_le _ _ ?_
      intro yPref _
      exact le_of_eq (hNonAdapt a yPref y0)
    · exact Finset.le_sup' (fun yPref => π.w a yPref) (Finset.mem_univ y0)
  have hAmp : amplificationFactor hkY π = 1 := by
    unfold amplificationFactor
    simp_rw [hMaxEq]
    exact π.w_sum_one y0
  have hBound := (adaptive_transcript_tv_bound hkY π P Q δStar hDelta).2
  rw [hAmp, one_mul] at hBound
  exact ⟨hAmp, hBound⟩

/-- Parameterized mixture policy interpolating between the adaptive mirror policy (weight `lam`)
    and a uniform open-loop policy on round `1` (weight `1 - lam`) at horizon `H = 2`. -/
def mixMirrorPolicy (k : Nat) (hk : 0 < k) (lam : Rat)
    (h0 : 0 ≤ lam) (h1 : lam ≤ 1) : CausalPolicy k k 1 where
  w := fun a yPref =>
    if a 0 = ⟨0, hk⟩ then
      (if a 1 = yPref 0 then lam else 0) + (1 - lam) / (k : Rat)
    else
      0
  p0 := fun a0 => if a0 = ⟨0, hk⟩ then 1 else 0
  w_nonneg := by
    intro a yPref
    have hkPos : (0 : Rat) < (k : Rat) := by exact_mod_cast hk
    have hDiv : (0 : Rat) ≤ (1 - lam) / (k : Rat) :=
      div_nonneg (sub_nonneg.2 h1) (le_of_lt hkPos)
    by_cases h0a : a 0 = ⟨0, hk⟩
    · by_cases h1a : a 1 = yPref 0
      · simp only [h0a, h1a, ↓reduceIte]
        linarith
      · simp only [h0a, h1a, ↓reduceIte, zero_add]
        exact hDiv
    · simp [h0a]
  w_sum_one := by
    intro yPref
    have hkPos : (0 : Rat) < (k : Rat) := by exact_mod_cast hk
    have hkNe : (k : Rat) ≠ 0 := ne_of_gt hkPos
    let ePair : Fin k × Fin k ≃ (Fin 2 → Fin k) :=
      { toFun := fun p => Fin.cons p.1 (fun _ => p.2)
        invFun := fun f => (f 0, f 1)
        left_inv := by intro ⟨a, b⟩; rfl
        right_inv := by
          intro f
          funext i
          fin_cases i <;> rfl }
    rw [← Fintype.sum_equiv ePair
      (fun p =>
        if (ePair p) 0 = ⟨0, hk⟩ then
          (if (ePair p) 1 = yPref 0 then lam else 0) + (1 - lam) / (k : Rat)
        else 0)
      (fun a =>
        if a 0 = ⟨0, hk⟩ then
          (if a 1 = yPref 0 then lam else 0) + (1 - lam) / (k : Rat)
        else 0)
      (fun _ => rfl)]
    rw [Fintype.sum_prod_type]
    have h0e : ∀ p : Fin k × Fin k, (ePair p) 0 = p.1 := fun _ => rfl
    have h1e : ∀ p : Fin k × Fin k, (ePair p) 1 = p.2 := fun _ => rfl
    simp_rw [h0e, h1e]
    have hOuter :
        ∑ x : Fin k, ∑ y : Fin k,
          (if x = ⟨0, hk⟩ then (if y = yPref 0 then lam else 0) + (1 - lam) / (k : Rat) else 0) =
        ∑ y : Fin k, ((if y = yPref 0 then lam else 0) + (1 - lam) / (k : Rat)) := by
      have hSplit : ∀ x : Fin k,
          (∑ y : Fin k,
            if x = ⟨0, hk⟩ then (if y = yPref 0 then lam else 0) + (1 - lam) / (k : Rat) else 0) =
          if x = ⟨0, hk⟩ then
            ∑ y : Fin k, ((if y = yPref 0 then lam else 0) + (1 - lam) / (k : Rat))
          else 0 := by
        intro x
        by_cases hx : x = ⟨0, hk⟩ <;> simp [hx]
      simp_rw [hSplit]
      simp
    rw [hOuter, Finset.sum_add_distrib]
    simp only [Finset.sum_ite_eq', Finset.mem_univ, ↓reduceIte, Finset.sum_const,
      Finset.card_univ, Fintype.card_fin, nsmul_eq_mul]
    field_simp [hkNe]
    ring
  p0_sum_one := by simp
  w_le_p0 := by
    intro a yPref
    have hkGe1 : (1 : Rat) ≤ (k : Rat) := by
      exact_mod_cast (Nat.succ_le_of_lt hk)
    have hkPos : (0 : Rat) < (k : Rat) := by exact_mod_cast hk
    have hRem : (1 - lam) / (k : Rat) ≤ 1 - lam := by
      rw [div_le_iff₀ hkPos]
      nlinarith
    by_cases h0a : a 0 = ⟨0, hk⟩
    · by_cases h1a : a 1 = yPref 0
      · simp only [h0a, h1a, ↓reduceIte]
        linarith
      · simp only [h0a, h1a, ↓reduceIte, zero_add]
        linarith
    · simp [h0a]

/-- **Theorem 20 (Exact Continuum Interpolation of Partial Adaptivity):**
    For every alphabet size `k ≥ 2` and every mixture weight `lam ∈ [0, 1]`, the partially
    adaptive policy `mixMirrorPolicy k hk lam` interpolates linearly between open-loop
    (`C_π = 1`) and full mirror adaptivity (`C_π = k`) and attains the transcript TV bound
    with exact equality across the entire continuum:
    `C_π = lam * k + (1 - lam)` and `TV(P^π, Q^π) = C_π * (1 / k) = lam + (1 - lam) / k`. -/
theorem adaptive_mixture_exact_amplification (k : Nat) (hk2 : 2 ≤ k)
    (lam : Rat) (h0 : 0 ≤ lam) (h1 : lam ≤ 1) :
    let hk : 0 < k := by omega
    let π := mixMirrorPolicy k hk lam h0 h1
    amplificationFactor hk π = lam * (k : Rat) + (1 - lam) ∧
    transcriptTV π (shiftModelP k hk) (shiftModelQ k hk2) =
      amplificationFactor hk π * ((1 : Rat) / (k : Rat)) := by
  intro hk π
  have hkPos : (0 : Rat) < (k : Rat) := by exact_mod_cast hk
  have hkNe : (k : Rat) ≠ 0 := ne_of_gt hkPos
  have h01Ne : (⟨0, hk⟩ : Fin k) ≠ ⟨1, by omega⟩ := by
    intro h
    have hv := congrArg Fin.val h
    simp at hv
  let ePair : Fin k × Fin k ≃ (Fin 2 → Fin k) :=
    { toFun := fun p => Fin.cons p.1 (fun _ => p.2)
      invFun := fun f => (f 0, f 1)
      left_inv := by intro ⟨a, b⟩; rfl
      right_inv := by
        intro f
        funext i
        fin_cases i <;> rfl }
  have hMaxVal : ∀ a : Fin 2 → Fin k,
      actionMaxWeight hk π a =
        if a 0 = ⟨0, hk⟩ then lam + (1 - lam) / (k : Rat) else 0 := by
    intro a
    unfold actionMaxWeight
    by_cases h0a : a 0 = ⟨0, hk⟩
    · apply le_antisymm
      · refine Finset.sup'_le _ _ ?_
        intro yPref _
        by_cases h1a : a 1 = yPref 0
        · simp [π, mixMirrorPolicy, h0a, h1a]
        · simp only [π, mixMirrorPolicy, h0a, h1a, ↓reduceIte, zero_add]
          linarith
      · let yHit : Fin 1 → Fin k := fun _ => a 1
        have hHit : π.w a yHit = lam + (1 - lam) / (k : Rat) := by
          simp [π, mixMirrorPolicy, h0a, yHit]
        have hLe := Finset.le_sup' (fun yPref : Fin 1 → Fin k => π.w a yPref) (Finset.mem_univ yHit)
        simpa [h0a, hHit] using hLe
    · apply le_antisymm
      · refine Finset.sup'_le _ _ ?_
        intro yPref _
        simp [π, mixMirrorPolicy, h0a]
      · let y0 : Fin 1 → Fin k := fun _ => ⟨0, hk⟩
        have hZ : π.w a y0 = 0 := by simp [π, mixMirrorPolicy, h0a]
        have hLe := Finset.le_sup' (fun yPref : Fin 1 → Fin k => π.w a yPref) (Finset.mem_univ y0)
        simpa [h0a, hZ] using hLe
  have hAmp : amplificationFactor hk π = lam * (k : Rat) + (1 - lam) := by
    unfold amplificationFactor
    simp_rw [hMaxVal]
    rw [← Fintype.sum_equiv ePair
      (fun p => if (ePair p) 0 = ⟨0, hk⟩ then lam + (1 - lam) / (k : Rat) else 0)
      (fun a => if a 0 = ⟨0, hk⟩ then lam + (1 - lam) / (k : Rat) else 0)
      (fun _ => rfl)]
    rw [Fintype.sum_prod_type]
    have h0e : ∀ p : Fin k × Fin k, (ePair p) 0 = p.1 := fun _ => rfl
    simp_rw [h0e]
    simp only [Finset.sum_const, Finset.card_univ, Fintype.card_fin, nsmul_eq_mul]
    rw [← Finset.mul_sum]
    simp only [Finset.sum_ite_eq', Finset.mem_univ, ↓reduceIte]
    field_simp [hkNe]
  have hRowDiff : ∀ (a1 y0 : Fin k),
      ∑ y1 : Fin k,
        |shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1)) -
          shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1))| =
        if a1 = y0 then (2 : Rat) / k else 0 := by
    intro a1 y0
    by_cases hEq : a1 = y0
    · have hTerm : ∀ y1 : Fin k,
          |shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1)) -
            shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1))| =
            (if y1 = ⟨0, hk⟩ then (1 : Rat) / k else 0) +
              (if y1 = ⟨1, by omega⟩ then (1 : Rat) / k else 0) := by
        intro y1
        unfold shiftModelP shiftModelQ
        simp only [ePair, Equiv.coe_fn_mk, Fin.cons_zero, hEq]
        by_cases hy0 : y1 = ⟨0, hk⟩
        · subst hy0; simp [h01Ne]
        · by_cases hy1 : y1 = ⟨1, by omega⟩
          · subst hy1; simp [hy0]
          · simp [hy0, hy1]
      simp_rw [hTerm, Finset.sum_add_distrib]
      simp [hEq]
      ring
    · have hTerm : ∀ y1 : Fin k,
          |shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1)) -
            shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1))| = 0 := by
        intro y1
        unfold shiftModelP shiftModelQ
        simp [ePair, hEq]
      simp [hTerm, hEq]
  have hTrans :
      transcriptTV π (shiftModelP k hk) (shiftModelQ k hk2) =
        amplificationFactor hk π * ((1 : Rat) / (k : Rat)) := by
    rw [hAmp]
    unfold transcriptTV
    rw [← Fintype.sum_equiv ePair
      (fun pa => ∑ y : Fin 2 → Fin k,
        |π.w (ePair pa) (outcomePrefix y) * shiftModelP k hk (ePair pa) y -
          π.w (ePair pa) (outcomePrefix y) * shiftModelQ k hk2 (ePair pa) y|)
      (fun a => ∑ y : Fin 2 → Fin k,
        |π.w a (outcomePrefix y) * shiftModelP k hk a y -
          π.w a (outcomePrefix y) * shiftModelQ k hk2 a y|)
      (fun _ => rfl)]
    rw [Fintype.sum_prod_type]
    have hOnlyZero : ∀ a0 : Fin k,
        (∑ a1 : Fin k, ∑ y : Fin 2 → Fin k,
          |π.w (ePair (a0, a1)) (outcomePrefix y) * shiftModelP k hk (ePair (a0, a1)) y -
            π.w (ePair (a0, a1)) (outcomePrefix y) * shiftModelQ k hk2 (ePair (a0, a1)) y|) =
        if a0 = ⟨0, hk⟩ then
          ∑ a1 : Fin k, ∑ y : Fin 2 → Fin k,
            |π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix y) * shiftModelP k hk (ePair (⟨0, hk⟩, a1)) y -
              π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix y) * shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) y|
        else 0 := by
      intro a0
      by_cases h0a : a0 = ⟨0, hk⟩
      · subst h0a; simp
      · simp only [h0a, ↓reduceIte]
        have hZeroTerm : ∀ (a1 : Fin k) (y : Fin 2 → Fin k),
            |π.w (ePair (a0, a1)) (outcomePrefix y) * shiftModelP k hk (ePair (a0, a1)) y -
              π.w (ePair (a0, a1)) (outcomePrefix y) * shiftModelQ k hk2 (ePair (a0, a1)) y| = 0 := by
          intro a1 y
          have hw : π.w (ePair (a0, a1)) (outcomePrefix y) = 0 := by
            simp [π, mixMirrorPolicy, ePair, h0a]
          simp [hw]
        simp_rw [hZeroTerm]
        simp
    rw [Finset.sum_congr rfl (fun a0 _ => hOnlyZero a0)]
    simp only [Finset.sum_ite_eq', Finset.mem_univ, ↓reduceIte]
    have hPerA1 : ∀ a1 : Fin k,
        (∑ y : Fin 2 → Fin k,
          |π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix y) * shiftModelP k hk (ePair (⟨0, hk⟩, a1)) y -
            π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix y) * shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) y|) =
          (lam + (1 - lam) / (k : Rat)) * ((2 : Rat) / (k : Rat)) := by
      intro a1
      rw [← Fintype.sum_equiv ePair
        (fun py =>
          |π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix (ePair py)) * shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair py) -
            π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix (ePair py)) * shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair py)|)
        (fun y =>
          |π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix y) * shiftModelP k hk (ePair (⟨0, hk⟩, a1)) y -
            π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix y) * shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) y|)
        (fun _ => rfl)]
      rw [Fintype.sum_prod_type]
      have hInner : ∀ y0 : Fin k,
          (∑ y1 : Fin k,
            |π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix (ePair (y0, y1))) *
                shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1)) -
              π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix (ePair (y0, y1))) *
                shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1))|) =
          if a1 = y0 then (lam + (1 - lam) / (k : Rat)) * ((2 : Rat) / (k : Rat)) else 0 := by
        intro y0
        have hFac : ∀ y1 : Fin k,
            |π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix (ePair (y0, y1))) *
                shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1)) -
              π.w (ePair (⟨0, hk⟩, a1)) (outcomePrefix (ePair (y0, y1))) *
                shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1))| =
            π.w (ePair (⟨0, hk⟩, a1)) (fun _ => y0) *
              |shiftModelP k hk (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1)) -
                shiftModelQ k hk2 (ePair (⟨0, hk⟩, a1)) (ePair (y0, y1))| := by
          intro y1
          have hPref : outcomePrefix (ePair (y0, y1)) = (fun _ : Fin 1 => y0) := by
            funext i
            fin_cases i
            rfl
          rw [hPref, ← mul_sub, abs_mul, abs_of_nonneg (π.w_nonneg _ _)]
        simp_rw [hFac, ← Finset.mul_sum, hRowDiff a1 y0]
        by_cases hEq : a1 = y0
        · subst hEq
          simp [π, mixMirrorPolicy, ePair]
        · simp [hEq]
      simp_rw [hInner]
      simp
    simp_rw [hPerA1]
    simp only [Finset.sum_const, Finset.card_univ, Fintype.card_fin, nsmul_eq_mul]
    field_simp [hkNe]
  exact ⟨hAmp, hTrans⟩

/-- Induced joint transcript distribution over `Fin n` under causal policy `π`, reactive
    kernel `P`, and explicit transcript enumeration equivalence `e`. -/
def inducedTranscriptLaw {kA kY H n : Nat}
    (π : CausalPolicy kA kY H)
    (P : (Fin (H + 1) → Fin kA) → (Fin (H + 1) → Fin kY) → Rat)
    (e : ((Fin (H + 1) → Fin kA) × (Fin (H + 1) → Fin kY)) ≃ Fin n) : Fin n → Rat :=
  fun i => π.w (e.symm i).1 (outcomePrefix (e.symm i).2) * P (e.symm i).1 (e.symm i).2

lemma inducedTranscriptLaw_tv {kA kY H n : Nat}
    (π : CausalPolicy kA kY H)
    (P Q : (Fin (H + 1) → Fin kA) → (Fin (H + 1) → Fin kY) → Rat)
    (e : ((Fin (H + 1) → Fin kA) × (Fin (H + 1) → Fin kY)) ≃ Fin n) :
    tvDist (inducedTranscriptLaw π P e) (inducedTranscriptLaw π Q e) = transcriptTV π P Q := by
  unfold tvDist transcriptTV inducedTranscriptLaw
  congr 1
  rw [← Fintype.sum_equiv e
    (fun p =>
      |π.w (e.symm (e p)).1 (outcomePrefix (e.symm (e p)).2) * P (e.symm (e p)).1 (e.symm (e p)).2 -
        π.w (e.symm (e p)).1 (outcomePrefix (e.symm (e p)).2) * Q (e.symm (e p)).1 (e.symm (e p)).2|)
    (fun i =>
      |π.w (e.symm i).1 (outcomePrefix (e.symm i).2) * P (e.symm i).1 (e.symm i).2 -
        π.w (e.symm i).1 (outcomePrefix (e.symm i).2) * Q (e.symm i).1 (e.symm i).2|)
    (fun _ => rfl)]
  simp only [Equiv.symm_apply_apply]
  rw [Fintype.sum_prod_type]

/-- **Theorem 21 (Compounded Adaptive-Querying and Conditional-Release Distortion Bound):**
    When an AI scientist executes a causal adaptive policy `π` over horizon `H + 1` on models
    with open-loop discrepancy `≤ δ_*` (`0 ≤ δ_*`) and subsequently filters transcripts onto a
    selective release event `S`, post-selection conditional TV amplification compounds both
    multiplicative hazards simultaneously:
    `tvCond P^π Q^π S ≤ min(1, C_π δ_* / max(P^π(S), Q^π(S))) ≤ min(1, min(kA, kY)^H δ_* / max(P^π(S), Q^π(S)))`. -/
theorem adaptive_conditional_release_compounded_bound {kA kY H n : Nat} (hkY : 0 < kY)
    (π : CausalPolicy kA kY H)
    (P Q : (Fin (H + 1) → Fin kA) → (Fin (H + 1) → Fin kY) → Rat)
    (e : ((Fin (H + 1) → Fin kA) × (Fin (H + 1) → Fin kY)) ≃ Fin n)
    (hP_nonneg : ∀ a y, 0 ≤ P a y) (hQ_nonneg : ∀ a y, 0 ≤ Q a y)
    (hP_sum : ∑ i : Fin n, inducedTranscriptLaw π P e i = 1)
    (hQ_sum : ∑ i : Fin n, inducedTranscriptLaw π Q e i = 1)
    (S : Finset (Fin n))
    (hPS : 0 < prob (inducedTranscriptLaw π P e) S)
    (hQS : 0 < prob (inducedTranscriptLaw π Q e) S)
    (δStar : Rat) (hDeltaNonneg : 0 ≤ δStar)
    (hDelta : ∀ a, openLoopTV P Q a ≤ δStar) :
    tvCond (inducedTranscriptLaw π P e) (inducedTranscriptLaw π Q e) S ≤
      min 1 ((amplificationFactor hkY π * δStar) /
        max (prob (inducedTranscriptLaw π P e) S) (prob (inducedTranscriptLaw π Q e) S)) ∧
    tvCond (inducedTranscriptLaw π P e) (inducedTranscriptLaw π Q e) S ≤
      min 1 (((min (kA : Rat) (kY : Rat)) ^ H * δStar) /
        max (prob (inducedTranscriptLaw π P e) S) (prob (inducedTranscriptLaw π Q e) S)) := by
  have hP0 : ∀ i : Fin n, 0 ≤ inducedTranscriptLaw π P e i := by
    intro i
    unfold inducedTranscriptLaw
    exact mul_nonneg (π.w_nonneg _ _) (hP_nonneg _ _)
  have hQ0 : ∀ i : Fin n, 0 ≤ inducedTranscriptLaw π Q e i := by
    intro i
    unfold inducedTranscriptLaw
    exact mul_nonneg (π.w_nonneg _ _) (hQ_nonneg _ _)
  have hTV1 :
      tvDist (inducedTranscriptLaw π P e) (inducedTranscriptLaw π Q e) ≤
        amplificationFactor hkY π * δStar := by
    rw [inducedTranscriptLaw_tv]
    exact (adaptive_transcript_tv_bound hkY π P Q δStar hDelta).2
  have hCLe := (adaptive_amplification_factor_bounds hkY π).2
  have hTV2 :
      tvDist (inducedTranscriptLaw π P e) (inducedTranscriptLaw π Q e) ≤
        (min (kA : Rat) (kY : Rat)) ^ H * δStar :=
    le_trans hTV1 (mul_le_mul_of_nonneg_right hCLe hDeltaNonneg)
  exact ⟨
    conditional_release_tv_bound _ _ hP0 hQ0 hP_sum hQ_sum S hPS hQS _ hTV1,
    conditional_release_tv_bound _ _ hP0 hQ0 hP_sum hQ_sum S hPS hQS _ hTV2
  ⟩

/-- **Theorem 22 (Pseudometric Structure and Surrogate Triangle Inequality for Minimax DP):**
    Across arbitrary hidden-state reactive models `(M, u)`, `(L, w)`, `(N, v)` (even with
    different latent state dimensions `n, r, m`), the exact adaptive minimax value `dpTV` is
    non-negative, symmetric, and obeys the compositional surrogate triangle inequality
    `D_h(M, N) ≤ D_h(M, L) + D_h(L, N)`. -/
theorem adaptive_dp_triangle_inequality {n r m kA kY : Nat} (hkA : 0 < kA)
    (M : Fin n → Fin kA → Fin kY → Fin n → Rat)
    (L : Fin r → Fin kA → Fin kY → Fin r → Rat)
    (N : Fin m → Fin kA → Fin kY → Fin m → Rat) :
    ∀ (h : Nat) (u : Fin n → Rat) (w : Fin r → Rat) (v : Fin m → Rat),
      0 ≤ dpTV hkA M N h u v ∧
      dpTV hkA M N h u v = dpTV hkA N M h v u ∧
      dpTV hkA M N h u v ≤ dpTV hkA M L h u w + dpTV hkA L N h w v := by
  intro h
  induction h with
  | zero =>
    intro u w v
    refine ⟨?_, ?_, ?_⟩
    · unfold dpTV
      positivity
    · unfold dpTV
      rw [abs_sub_comm]
    · unfold dpTV
      have hTri :
          |∑ i : Fin n, u i - ∑ j : Fin m, v j| ≤
            |∑ i : Fin n, u i - ∑ l : Fin r, w l| + |∑ l : Fin r, w l - ∑ j : Fin m, v j| := by
        have hEq :
            ∑ i : Fin n, u i - ∑ j : Fin m, v j =
              (∑ i : Fin n, u i - ∑ l : Fin r, w l) + (∑ l : Fin r, w l - ∑ j : Fin m, v j) := by
          ring
        rw [hEq]
        exact abs_add_le _ _
      linarith
  | succ k ih =>
    intro u w v
    refine ⟨?_, ?_, ?_⟩
    · simp only [dpTV]
      let a0 : Fin kA := ⟨0, hkA⟩
      have hSumNonneg :
          0 ≤ ∑ y : Fin kY, dpTV hkA M N k (pushState u M a0 y) (pushState v N a0 y) :=
        Finset.sum_nonneg (fun y _ => (ih (pushState u M a0 y) (pushState w L a0 y) (pushState v N a0 y)).1)
      exact le_trans hSumNonneg
        (Finset.le_sup'
          (fun a : Fin kA => ∑ y : Fin kY, dpTV hkA M N k (pushState u M a y) (pushState v N a y))
          (Finset.mem_univ a0))
    · simp only [dpTV]
      refine Finset.sup'_congr _ rfl ?_
      intro a _
      refine Finset.sum_congr rfl ?_
      intro y _
      exact (ih (pushState u M a y) (pushState w L a y) (pushState v N a y)).2.1
    · simp only [dpTV]
      refine Finset.sup'_le _ _ ?_
      intro a _
      have hSum :
          ∑ y : Fin kY, dpTV hkA M N k (pushState u M a y) (pushState v N a y) ≤
            (∑ y : Fin kY, dpTV hkA M L k (pushState u M a y) (pushState w L a y)) +
              (∑ y : Fin kY, dpTV hkA L N k (pushState w L a y) (pushState v N a y)) := by
        rw [← Finset.sum_add_distrib]
        refine Finset.sum_le_sum ?_
        intro y _
        exact (ih (pushState u M a y) (pushState w L a y) (pushState v N a y)).2.2
      have hLeft :=
        Finset.le_sup'
          (fun a' : Fin kA => ∑ y : Fin kY, dpTV hkA M L k (pushState u M a' y) (pushState w L a' y))
          (Finset.mem_univ a)
      have hRight :=
        Finset.le_sup'
          (fun a' : Fin kA => ∑ y : Fin kY, dpTV hkA L N k (pushState w L a' y) (pushState v N a' y))
          (Finset.mem_univ a)
      linarith

end AdaptiveDeepening

/-! ## Section 6: Nonlinear ISS Small-Gain, Exact Bifurcation & Conservatism Gap -/

section NonlinearISSAndBifurcation

/-- Synchronous coupled nonlinear feedback map `(x, y) ↦ (F(x, y), G(x, y))`. -/
def coupledNonlinearStep (F G : Rat → Rat → Rat) (v : Rat × Rat) : Rat × Rat :=
  (F v.1 v.2, G v.1 v.2)

/-- **Theorem 23 (Nonlinear ISS Small-Gain Contraction and Ultimate Disturbance Bound):**
    If two coupled nonlinear subsystems `F, G` obey Input-to-State Stability (ISS) gain bounds
    `|F(x, y)| ≤ γ₁(|y|) + d₁` and `|G(x, y)| ≤ γ₂(|x|) + d₂` for monotone subadditive
    non-negative nonlinear gains `γ₁, γ₂` satisfying the strict nonlinear small-gain contraction
    `γ₁(γ₂(r)) ≤ κ r` and `γ₂(γ₁(r)) ≤ κ r` with `0 ≤ κ < 1`, then every even iterate obeys
    exact geometric decay toward the ISS ultimate disturbance ball:
    `|x_{2n}| ≤ κ^n |x₀| + ((1 - κ^n)/(1 - κ)) (d₁ + γ₁(d₂)) ≤ κ^n |x₀| + (d₁ + γ₁(d₂))/(1 - κ)`
    and symmetrically for `y_{2n}`. -/
theorem nonlinear_iss_small_gain_contraction
    (F G : Rat → Rat → Rat) (γ₁ γ₂ : Rat → Rat) (d₁ d₂ κ : Rat)
    (hd₁ : 0 ≤ d₁) (hd₂ : 0 ≤ d₂) (hκ0 : 0 ≤ κ) (hκ1 : κ < 1)
    (hγ₁_nonneg : ∀ r, 0 ≤ r → 0 ≤ γ₁ r)
    (hγ₂_nonneg : ∀ r, 0 ≤ r → 0 ≤ γ₂ r)
    (hγ₁_mono : ∀ a b, 0 ≤ a → a ≤ b → γ₁ a ≤ γ₁ b)
    (hγ₂_mono : ∀ a b, 0 ≤ a → a ≤ b → γ₂ a ≤ γ₂ b)
    (hγ₁_sub : ∀ a b, 0 ≤ a → 0 ≤ b → γ₁ (a + b) ≤ γ₁ a + γ₁ b)
    (hγ₂_sub : ∀ a b, 0 ≤ a → 0 ≤ b → γ₂ (a + b) ≤ γ₂ a + γ₂ b)
    (hSG₁ : ∀ r, 0 ≤ r → γ₁ (γ₂ r) ≤ κ * r)
    (hSG₂ : ∀ r, 0 ≤ r → γ₂ (γ₁ r) ≤ κ * r)
    (hF : ∀ x y, |F x y| ≤ γ₁ |y| + d₁)
    (hG : ∀ x y, |G x y| ≤ γ₂ |x| + d₂) :
    let b₁ := d₁ + γ₁ d₂
    let b₂ := d₂ + γ₂ d₁
    ∀ (n : Nat) (v : Rat × Rat),
      |((coupledNonlinearStep F G)^[2 * n] v).1| ≤
        κ ^ n * |v.1| + ((1 - κ ^ n) / (1 - κ)) * b₁ ∧
      |((coupledNonlinearStep F G)^[2 * n] v).2| ≤
        κ ^ n * |v.2| + ((1 - κ ^ n) / (1 - κ)) * b₂ ∧
      |((coupledNonlinearStep F G)^[2 * n] v).1| ≤ κ ^ n * |v.1| + b₁ / (1 - κ) ∧
      |((coupledNonlinearStep F G)^[2 * n] v).2| ≤ κ ^ n * |v.2| + b₂ / (1 - κ) := by
  intro b₁ b₂
  have h1mκPos : 0 < 1 - κ := sub_pos.2 hκ1
  have h1mκNe : 1 - κ ≠ 0 := ne_of_gt h1mκPos
  have hb₁ : 0 ≤ b₁ := add_nonneg hd₁ (hγ₁_nonneg d₂ hd₂)
  have hb₂ : 0 ≤ b₂ := add_nonneg hd₂ (hγ₂_nonneg d₁ hd₁)
  have hTwoStep : ∀ w : Rat × Rat,
      |((coupledNonlinearStep F G)^[2] w).1| ≤ κ * |w.1| + b₁ ∧
      |((coupledNonlinearStep F G)^[2] w).2| ≤ κ * |w.2| + b₂ := by
    intro w
    change |F (F w.1 w.2) (G w.1 w.2)| ≤ κ * |w.1| + b₁ ∧
      |G (F w.1 w.2) (G w.1 w.2)| ≤ κ * |w.2| + b₂
    constructor
    · have h1 := hF (F w.1 w.2) (G w.1 w.2)
      have h2 := hγ₁_mono |G w.1 w.2| (γ₂ |w.1| + d₂) (abs_nonneg _) (hG w.1 w.2)
      have h3 := hγ₁_sub (γ₂ |w.1|) d₂ (hγ₂_nonneg |w.1| (abs_nonneg _)) hd₂
      have h4 := hSG₁ |w.1| (abs_nonneg _)
      dsimp only [b₁]
      linarith
    · have h1 := hG (F w.1 w.2) (G w.1 w.2)
      have h2 := hγ₂_mono |F w.1 w.2| (γ₁ |w.2| + d₁) (abs_nonneg _) (hF w.1 w.2)
      have h3 := hγ₂_sub (γ₁ |w.2|) d₁ (hγ₁_nonneg |w.2| (abs_nonneg _)) hd₁
      have h4 := hSG₂ |w.2| (abs_nonneg _)
      dsimp only [b₂]
      linarith
  have hExact : ∀ (n : Nat) (v : Rat × Rat),
      |((coupledNonlinearStep F G)^[2 * n] v).1| ≤
        κ ^ n * |v.1| + ((1 - κ ^ n) / (1 - κ)) * b₁ ∧
      |((coupledNonlinearStep F G)^[2 * n] v).2| ≤
        κ ^ n * |v.2| + ((1 - κ ^ n) / (1 - κ)) * b₂ := by
    intro n
    induction n with
    | zero =>
      intro v
      simp
    | succ k ih =>
      intro v
      have hIter :
          (coupledNonlinearStep F G)^[2 * (k + 1)] v =
            (coupledNonlinearStep F G)^[2] ((coupledNonlinearStep F G)^[2 * k] v) := by
        have hAdd : 2 * (k + 1) = 2 + 2 * k := by omega
        rw [hAdd, Function.iterate_add_apply]
      rw [hIter]
      have hStep := hTwoStep ((coupledNonlinearStep F G)^[2 * k] v)
      have hPrev := ih v
      have hGeomAlg :
          κ * ((1 - κ ^ k) / (1 - κ)) + 1 = (1 - κ ^ (k + 1)) / (1 - κ) := by
        field_simp [h1mκNe]
        ring
      constructor
      · have hMul := mul_le_mul_of_nonneg_left hPrev.1 hκ0
        calc
          |((coupledNonlinearStep F G)^[2] ((coupledNonlinearStep F G)^[2 * k] v)).1|
              ≤ κ * |((coupledNonlinearStep F G)^[2 * k] v).1| + b₁ := hStep.1
          _ ≤ κ * (κ ^ k * |v.1| + ((1 - κ ^ k) / (1 - κ)) * b₁) + b₁ := by linarith
          _ = κ ^ (k + 1) * |v.1| + (κ * ((1 - κ ^ k) / (1 - κ)) + 1) * b₁ := by ring
          _ = κ ^ (k + 1) * |v.1| + ((1 - κ ^ (k + 1)) / (1 - κ)) * b₁ := by rw [hGeomAlg]
      · have hMul := mul_le_mul_of_nonneg_left hPrev.2 hκ0
        calc
          |((coupledNonlinearStep F G)^[2] ((coupledNonlinearStep F G)^[2 * k] v)).2|
              ≤ κ * |((coupledNonlinearStep F G)^[2 * k] v).2| + b₂ := hStep.2
          _ ≤ κ * (κ ^ k * |v.2| + ((1 - κ ^ k) / (1 - κ)) * b₂) + b₂ := by linarith
          _ = κ ^ (k + 1) * |v.2| + (κ * ((1 - κ ^ k) / (1 - κ)) + 1) * b₂ := by ring
          _ = κ ^ (k + 1) * |v.2| + ((1 - κ ^ (k + 1)) / (1 - κ)) * b₂ := by rw [hGeomAlg]
  intro n v
  have hE := hExact n v
  have hPowNonneg : 0 ≤ κ ^ n := pow_nonneg hκ0 n
  have hFracLe : (1 - κ ^ n) / (1 - κ) ≤ 1 / (1 - κ) :=
    div_le_div_of_nonneg_right (by linarith) (le_of_lt h1mκPos)
  have hUlt1 : ((1 - κ ^ n) / (1 - κ)) * b₁ ≤ b₁ / (1 - κ) := by
    have hM := mul_le_mul_of_nonneg_right hFracLe hb₁
    simpa [one_div, div_eq_mul_inv, mul_comm] using hM
  have hUlt2 : ((1 - κ ^ n) / (1 - κ)) * b₂ ≤ b₂ / (1 - κ) := by
    have hM := mul_le_mul_of_nonneg_right hFracLe hb₂
    simpa [one_div, div_eq_mul_inv, mul_comm] using hM
  exact ⟨hE.1, hE.2, le_trans hE.1 (by linarith), le_trans hE.2 (by linarith)⟩

/-- Parameterized locally contracting `2 × 2` stage `A(c) = [[1/2, c], [0, 1/2]]`. -/
def mapAc (c : Rat) (v : Rat × Rat) : Rat × Rat :=
  (((1 : Rat) / 2) * v.1 + c * v.2, ((1 : Rat) / 2) * v.2)

/-- Parameterized locally contracting `2 × 2` stage `B(c) = [[1/2, 0], [c, 1/2]]`. -/
def mapBc (c : Rat) (v : Rat × Rat) : Rat × Rat :=
  (((1 : Rat) / 2) * v.1, c * v.1 + ((1 : Rat) / 2) * v.2)

/-- Local weighted Lyapunov norm certifying `2/3`-contraction of `A(c)` for any `c > 0`. -/
def normAc (c : Rat) (v : Rat × Rat) : Rat :=
  |v.1| + (6 * c) * |v.2|

/-- Local weighted Lyapunov norm certifying `2/3`-contraction of `B(c)` for any `c > 0`. -/
def normBc (c : Rat) (v : Rat × Rat) : Rat :=
  (6 * c) * |v.1| + |v.2|

/-- Global weighted Lyapunov norm `|v₁| + 2|v₂|` certifying exact sub-critical contraction. -/
def lyapBif (v : Rat × Rat) : Rat :=
  |v.1| + 2 * |v.2|

lemma bernoulli_rat_lower (δ : Rat) (hδ : 0 ≤ δ) (n : Nat) :
    1 + (n : Rat) * δ ≤ (1 + δ) ^ n := by
  induction n with
  | zero => simp
  | succ k ih =>
    have h1 : (1 + δ) ^ (k + 1) = (1 + δ) * (1 + δ) ^ k := by ring
    have h2 : (1 + δ) * (1 + (k : Rat) * δ) ≤ (1 + δ) * (1 + δ) ^ k :=
      mul_le_mul_of_nonneg_left ih (by linarith)
    have h3 : 0 ≤ (k : Rat) * (δ * δ) := mul_nonneg (Nat.cast_nonneg k) (mul_nonneg hδ hδ)
    push_cast
    nlinarith

/-- **Theorem 24 (Exact Small-Gain Critical Bifurcation Cliff at `c = 3/4`):**
    Across the entire coupled family `(A(c), B(c))`:
    (1) For EVERY `c > 0`, both `A(c)` and `B(c)` are individually strict `2/3`-contractions
        in their respective local norms `normAc c` and `normBc c`.
    (2) For EVERY sub-critical coupling `0 ≤ c ≤ 3/4`, the closed-loop iterates `(B(c) ∘ A(c))^[n]`
        satisfy global Lyapunov decay `lyapBif((B(c) ∘ A(c))^[n] v) ≤ (c + 1/4)^n * lyapBif v`
        (strict exponential contraction whenever `c < 3/4`).
    (3) For EVERY super-critical coupling `c > 3/4`, the trajectory from `(1, 2)` grows
        exponentially (`≥ (c + 1/4)^n` with `c + 1/4 > 1`) and escapes every finite bound `M`. -/
theorem coupled_feedback_exact_bifurcation :
    (∀ c : Rat, 0 < c →
      (∀ v : Rat × Rat, normAc c (mapAc c v) ≤ ((2 : Rat) / 3) * normAc c v) ∧
      (∀ v : Rat × Rat, normBc c (mapBc c v) ≤ ((2 : Rat) / 3) * normBc c v)) ∧
    (∀ c : Rat, 0 ≤ c → c ≤ (3 : Rat) / 4 →
      ∀ (n : Nat) (v : Rat × Rat),
        lyapBif (((fun w => mapBc c (mapAc c w))^[n]) v) ≤ (c + (1 : Rat) / 4) ^ n * lyapBif v) ∧
    (∀ c : Rat, (3 : Rat) / 4 < c →
      (∀ n : Nat,
        (c + (1 : Rat) / 4) ^ n ≤ (((fun w => mapBc c (mapAc c w))^[n]) (1, 2)).1 ∧
        2 * (c + (1 : Rat) / 4) ^ n ≤ (((fun w => mapBc c (mapAc c w))^[n]) (1, 2)).2) ∧
      (∀ M : Rat, ∃ n : Nat, M < norm1 (((fun w => mapBc c (mapAc c w))^[n]) (1, 2)))) := by
  refine ⟨?_, ?_, ?_⟩
  · -- Part 1: Universal local 2/3-contraction for every c > 0
    intro c hc
    have hc0 : 0 ≤ c := le_of_lt hc
    constructor
    · intro v
      unfold normAc mapAc
      have hTri := abs_add_le (((1 : Rat) / 2) * v.1) (c * v.2)
      have h1 : |((1 : Rat) / 2) * v.1| = ((1 : Rat) / 2) * |v.1| := by
        rw [abs_mul, abs_of_nonneg (by norm_num)]
      have h2 : |c * v.2| = c * |v.2| := by rw [abs_mul, abs_of_nonneg hc0]
      have h3 : |((1 : Rat) / 2) * v.2| = ((1 : Rat) / 2) * |v.2| := by
        rw [abs_mul, abs_of_nonneg (by norm_num)]
      have hv1 : 0 ≤ |v.1| := abs_nonneg v.1
      nlinarith
    · intro v
      unfold normBc mapBc
      have hTri := abs_add_le (c * v.1) (((1 : Rat) / 2) * v.2)
      have h1 : |((1 : Rat) / 2) * v.1| = ((1 : Rat) / 2) * |v.1| := by
        rw [abs_mul, abs_of_nonneg (by norm_num)]
      have h2 : |c * v.1| = c * |v.1| := by rw [abs_mul, abs_of_nonneg hc0]
      have h3 : |((1 : Rat) / 2) * v.2| = ((1 : Rat) / 2) * |v.2| := by
        rw [abs_mul, abs_of_nonneg (by norm_num)]
      have hv2 : 0 ≤ |v.2| := abs_nonneg v.2
      nlinarith
  · -- Part 2: Sub-critical global Lyapunov contraction for all 0 ≤ c ≤ 3/4
    intro c hc0 hcLe
    have hOneStep : ∀ v : Rat × Rat,
        lyapBif (mapBc c (mapAc c v)) ≤ (c + (1 : Rat) / 4) * lyapBif v := by
      intro v
      unfold lyapBif mapBc mapAc
      have h1Eq :
          ((1 : Rat) / 2) * (((1 : Rat) / 2) * v.1 + c * v.2) =
            ((1 : Rat) / 4) * v.1 + (c / 2) * v.2 := by ring
      have h2Eq :
          c * (((1 : Rat) / 2) * v.1 + c * v.2) + ((1 : Rat) / 2) * (((1 : Rat) / 2) * v.2) =
            (c / 2) * v.1 + (c * c + (1 : Rat) / 4) * v.2 := by ring
      rw [h1Eq, h2Eq]
      have hT1 := abs_add_le (((1 : Rat) / 4) * v.1) ((c / 2) * v.2)
      have hT2 := abs_add_le ((c / 2) * v.1) ((c * c + (1 : Rat) / 4) * v.2)
      have ha1 : |((1 : Rat) / 4) * v.1| = ((1 : Rat) / 4) * |v.1| := by
        rw [abs_mul, abs_of_nonneg (by norm_num)]
      have ha2 : |(c / 2) * v.2| = (c / 2) * |v.2| := by
        rw [abs_mul, abs_of_nonneg (by linarith)]
      have ha3 : |(c / 2) * v.1| = (c / 2) * |v.1| := by
        rw [abs_mul, abs_of_nonneg (by linarith)]
      have ha4 : |(c * c + (1 : Rat) / 4) * v.2| = (c * c + (1 : Rat) / 4) * |v.2| := by
        rw [abs_mul, abs_of_nonneg (by nlinarith)]
      have hCoeff2 : c / 2 + 2 * (c * c + (1 : Rat) / 4) ≤ 2 * (c + (1 : Rat) / 4) := by
        nlinarith
      have hv2 : 0 ≤ |v.2| := abs_nonneg v.2
      nlinarith
    intro n
    induction n with
    | zero =>
      intro v; simp
    | succ k ih =>
      intro v
      rw [Function.iterate_succ_apply']
      have hS := hOneStep (((fun w => mapBc c (mapAc c w))^[k]) v)
      have hP := ih v
      have hMul := mul_le_mul_of_nonneg_left hP (by linarith : 0 ≤ c + (1 : Rat) / 4)
      calc
        lyapBif (mapBc c (mapAc c (((fun w => mapBc c (mapAc c w))^[k]) v)))
            ≤ (c + (1 : Rat) / 4) * lyapBif (((fun w => mapBc c (mapAc c w))^[k]) v) := hS
        _ ≤ (c + (1 : Rat) / 4) * ((c + (1 : Rat) / 4) ^ k * lyapBif v) := hMul
        _ = (c + (1 : Rat) / 4) ^ (k + 1) * lyapBif v := by ring
  · -- Part 3: Super-critical exponential blowup for every c > 3/4
    intro c hcGt
    have hcPos : 0 < c := by linarith
    have hμPos : 0 < c + (1 : Rat) / 4 := by linarith
    have hGrowth : ∀ n : Nat,
        (c + (1 : Rat) / 4) ^ n ≤ (((fun w => mapBc c (mapAc c w))^[n]) (1, 2)).1 ∧
        2 * (c + (1 : Rat) / 4) ^ n ≤ (((fun w => mapBc c (mapAc c w))^[n]) (1, 2)).2 := by
      intro n
      induction n with
      | zero => simp
      | succ k ih =>
        rw [Function.iterate_succ_apply']
        set w := ((fun u => mapBc c (mapAc c u))^[k]) (1, 2)
        have hPowNonneg : 0 ≤ (c + (1 : Rat) / 4) ^ k := pow_nonneg (le_of_lt hμPos) k
        unfold mapBc mapAc
        dsimp only
        constructor
        · have h1Eq :
              ((1 : Rat) / 2) * (((1 : Rat) / 2) * w.1 + c * w.2) =
                ((1 : Rat) / 4) * w.1 + (c / 2) * w.2 := by ring
          rw [h1Eq]
          have hGoal : (c + (1 : Rat) / 4) ^ (k + 1) =
              ((1 : Rat) / 4) * (c + (1 : Rat) / 4) ^ k +
                (c / 2) * (2 * (c + (1 : Rat) / 4) ^ k) := by ring
          rw [hGoal]
          nlinarith [ih.1, ih.2]
        · have h2Eq :
              c * (((1 : Rat) / 2) * w.1 + c * w.2) + ((1 : Rat) / 2) * (((1 : Rat) / 2) * w.2) =
                (c / 2) * w.1 + (c * c + (1 : Rat) / 4) * w.2 := by ring
          rw [h2Eq]
          have hQuad : 2 * (c + (1 : Rat) / 4) ≤ c / 2 + 2 * (c * c + (1 : Rat) / 4) := by
            nlinarith
          have hPowStep : (c + (1 : Rat) / 4) ^ (k + 1) =
              (c + (1 : Rat) / 4) * (c + (1 : Rat) / 4) ^ k := by ring
          rw [hPowStep]
          nlinarith [ih.1, ih.2]
    refine ⟨hGrowth, ?_⟩
    intro M
    let δ : Rat := c - (3 : Rat) / 4
    have hδPos : 0 < δ := sub_pos.2 hcGt
    have hμEq : c + (1 : Rat) / 4 = 1 + δ := by dsimp [δ]; ring
    obtain ⟨n, hn⟩ := exists_nat_gt (M / δ)
    refine ⟨n, ?_⟩
    have hG := hGrowth n
    have hPowPos : 0 ≤ (c + (1 : Rat) / 4) ^ n := pow_nonneg (le_of_lt hμPos) n
    have hBern := bernoulli_rat_lower δ (le_of_lt hδPos) n
    rw [← hμEq] at hBern
    have hNorm : 3 * (c + (1 : Rat) / 4) ^ n ≤ norm1 (((fun w => mapBc c (mapAc c w))^[n]) (1, 2)) := by
      unfold norm1
      have hw1 : 0 ≤ (((fun w => mapBc c (mapAc c w))^[n]) (1, 2)).1 := le_trans hPowPos hG.1
      have hw2 : 0 ≤ (((fun w => mapBc c (mapAc c w))^[n]) (1, 2)).2 :=
        le_trans (by linarith) hG.2
      rw [abs_of_nonneg hw1, abs_of_nonneg hw2]
      linarith [hG.1, hG.2]
    have hMlt : M < (n : Rat) * δ := (div_lt_iff₀ hδPos).1 hn
    linarith

/-- Radial phase-damped nonlinear skew-symmetric coupled map over `Q × Q`. -/
def radialPhaseMap (g : Rat) (v : Rat × Rat) : Rat × Rat :=
  let d := 1 + v.1 ^ 2 + v.2 ^ 2
  (((1 : Rat) / 2) * v.1 + g * v.2 / d, ((1 : Rat) / 2) * v.2 - g * v.1 / d)

/-- Exact quadratic Lyapunov energy `V(x, y) = x² + y²`. -/
def lyapQuad (v : Rat × Rat) : Rat :=
  v.1 ^ 2 + v.2 ^ 2

/-- **Theorem 25 (Exact Small-Gain Conservatism Gap on Phase-Damped Nonlinear Loops):**
    For every coupling parameter `g ∈ (1/2, 4/5]`, the radial phase-damped nonlinear coupled
    system `radialPhaseMap g` satisfies all four properties simultaneously:
    (1) Its shared-`ℓ₁` origin-Jacobian small-gain product `(1/2 + g)² > 1` strictly exceeds
        the small-gain stability threshold (causing conservative small-gain rejection).
    (2) Its exact quadratic Lyapunov contraction rate `1/4 + g² < 1` is strictly contractive.
    (3) The exact conservatism gap between the small-gain product and true quadratic Lyapunov
        decay rate equals `g > 1/2`.
    (4) Every global nonlinear trajectory from any `v ∈ Q × Q` decays exponentially:
        `V((radialPhaseMap g)^[n] v) ≤ (1/4 + g²)^n * V(v)`. -/
theorem small_gain_conservatism_gap_witness (g : Rat)
    (hgLo : (1 : Rat) / 2 < g) (hgHi : g ≤ (4 : Rat) / 5) :
    1 < ((1 : Rat) / 2 + g) ^ 2 ∧
    ((1 : Rat) / 4 + g ^ 2) < 1 ∧
    ((1 : Rat) / 2 + g) ^ 2 - ((1 : Rat) / 4 + g ^ 2) = g ∧
    (∀ n : Nat, ∀ v : Rat × Rat,
      lyapQuad (((radialPhaseMap g)^[n]) v) ≤ ((1 : Rat) / 4 + g ^ 2) ^ n * lyapQuad v) := by
  have hSG : 1 < ((1 : Rat) / 2 + g) ^ 2 := by nlinarith
  have hContr : (1 : Rat) / 4 + g ^ 2 < 1 := by nlinarith
  have hGap : ((1 : Rat) / 2 + g) ^ 2 - ((1 : Rat) / 4 + g ^ 2) = g := by ring
  have hOneStep : ∀ v : Rat × Rat,
      lyapQuad (radialPhaseMap g v) ≤ ((1 : Rat) / 4 + g ^ 2) * lyapQuad v := by
    intro v
    unfold lyapQuad radialPhaseMap
    dsimp only
    set d : Rat := 1 + v.1 ^ 2 + v.2 ^ 2
    have hVnonneg : 0 ≤ v.1 ^ 2 + v.2 ^ 2 := by positivity
    have hdGe1 : 1 ≤ d := by dsimp [d]; linarith
    have hdPos : 0 < d := by linarith
    have hdNe : d ≠ 0 := ne_of_gt hdPos
    have hExact :
        (((1 : Rat) / 2) * v.1 + g * v.2 / d) ^ 2 +
          (((1 : Rat) / 2) * v.2 - g * v.1 / d) ^ 2 =
        ((1 : Rat) / 4 + g ^ 2 / d ^ 2) * (v.1 ^ 2 + v.2 ^ 2) := by
      field_simp [hdNe]
      ring
    rw [hExact]
    have hd2Ge1 : 1 ≤ d ^ 2 := by nlinarith
    have hDivLe : g ^ 2 / d ^ 2 ≤ g ^ 2 := by
      rw [div_le_iff₀ (by positivity : (0 : Rat) < d ^ 2)]
      nlinarith [sq_nonneg g]
    have hRateLe : (1 : Rat) / 4 + g ^ 2 / d ^ 2 ≤ (1 : Rat) / 4 + g ^ 2 := by linarith
    exact mul_le_mul_of_nonneg_right hRateLe hVnonneg
  have hIter : ∀ (n : Nat) (v : Rat × Rat),
      lyapQuad (((radialPhaseMap g)^[n]) v) ≤ ((1 : Rat) / 4 + g ^ 2) ^ n * lyapQuad v := by
    intro n
    induction n with
    | zero => intro v; simp
    | succ k ih =>
      intro v
      rw [Function.iterate_succ_apply']
      have hS := hOneStep (((radialPhaseMap g)^[k]) v)
      have hP := ih v
      have hMul := mul_le_mul_of_nonneg_left hP (by positivity : (0 : Rat) ≤ (1 : Rat) / 4 + g ^ 2)
      calc
        lyapQuad (radialPhaseMap g (((radialPhaseMap g)^[k]) v))
            ≤ ((1 : Rat) / 4 + g ^ 2) * lyapQuad (((radialPhaseMap g)^[k]) v) := hS
        _ ≤ ((1 : Rat) / 4 + g ^ 2) * (((1 : Rat) / 4 + g ^ 2) ^ k * lyapQuad v) := hMul
        _ = ((1 : Rat) / 4 + g ^ 2) ^ (k + 1) * lyapQuad v := by ring
  exact ⟨hSG, hContr, hGap, hIter⟩

end NonlinearISSAndBifurcation

/-! ## Section 7: Architectural Incompleteness of 3-Pillar Verifiers & Chain Depth Regimes -/

section ArchitecturalIncompleteness

/-- Enumeration of the four possible single-pillar omissions from a verification architecture. -/
inductive OmittedPillar
  | omitDeductive
  | omitEmpirical
  | omitRegime
  | omitProvenance

/-- Acceptance predicate of an idealized 3-pillar verifier omitting `om`. -/
def threePillarAccept : OmittedPillar → ScientificPipeline → Prop
  | .omitDeductive, P  => EmpiricalFalsifiable P ∧ RegimeStable P ∧ ProvenanceSound P
  | .omitEmpirical, P  => DeductiveValid P ∧ RegimeStable P ∧ ProvenanceSound P
  | .omitRegime, P     => DeductiveValid P ∧ EmpiricalFalsifiable P ∧ ProvenanceSound P
  | .omitProvenance, P => DeductiveValid P ∧ EmpiricalFalsifiable P ∧ RegimeStable P

/-- **Theorem 26 (Structural Incompleteness of Every 3-Pillar Verifier Architecture):**
    Any verifier architecture `V` (whether classical static type-checking, local V&V, Safe-RL
    dynamical shielding without provenance/falsifiability, or empirical benchmarking without
    regime certification) that omits enforcing at least one of the four pillars admits an
    explicit dangerous scientific pipeline `P` accepted by `V` yet violating `FourPillarSound P`. -/
theorem three_pillar_ablation_incompleteness (om : OmittedPillar)
    (V : ScientificPipeline → Prop)
    (hAcceptsThree : ∀ P, threePillarAccept om P → V P) :
    ∃ P : ScientificPipeline, V P ∧ ¬ FourPillarSound P := by
  cases om with
  | omitDeductive =>
    rcases three_pillars_not_imply_deductive with ⟨P, hEmp, hReg, hProv, hNotDed⟩
    exact ⟨P, hAcceptsThree P ⟨hEmp, hReg, hProv⟩, fun hSound => hNotDed hSound.1⟩
  | omitEmpirical =>
    rcases three_pillars_not_imply_empirical with ⟨P, hDed, hReg, hProv, hNotEmp⟩
    exact ⟨P, hAcceptsThree P ⟨hDed, hReg, hProv⟩, fun hSound => hNotEmp hSound.2.1⟩
  | omitRegime =>
    rcases three_pillars_not_imply_regime with ⟨P, hDed, hEmp, hProv, hNotReg⟩
    exact ⟨P, hAcceptsThree P ⟨hDed, hEmp, hProv⟩, fun hSound => hNotReg hSound.2.2.1⟩
  | omitProvenance =>
    rcases three_pillars_not_imply_provenance with ⟨P, hDed, hEmp, hReg, hNotProv⟩
    exact ⟨P, hAcceptsThree P ⟨hDed, hEmp, hReg⟩, fun hSound => hNotProv hSound.2.2.2⟩

/-- Explicit tautological specification-gaming pipeline (`spec := fun _ _ => True`) passing
    deductive validity, numeric probe matching, regime stability, and provenance soundness. -/
def witnessTautologicalOracle : ScientificPipeline where
  premises := fun x => |x| ≤ 1
  model := fun x => x
  spec := fun _ _ => True
  probe := 0
  world := fun x => x
  tol := (1 : Rat) / 10
  step := fun x => ((1 : Rat) / 2) * x
  radius := 1
  seeds := [0]
  authorized := [0, 1]
  edges := [(0, 1)]
  claimNode := 1

/-- **Theorem 27 (Tautological Oracle Specification Is Blocked by Pillar 2):**
    There exists a concrete pipeline with vacuous specification `Φ(x, y) ≡ True` that passes
    deductive validity, probe-domain membership, numeric world-model matching within `tol`,
    regime stability, and provenance soundness, yet is rejected by Pillar~2
    (`EmpiricalFalsifiable`) and therefore by `FourPillarSound`.
    See `constant_true_and_unfalsifiable_spec_blocked` below for the universal form over ANY
    codomain-unfalsifiable specification together with the explicit near-vacuous dummy-exclusion
    counterexample (Report A, P01-6). -/
theorem tautological_oracle_gaming_blocked :
    ∃ P : ScientificPipeline,
      DeductiveValid P ∧
      P.premises P.probe ∧
      0 ≤ P.tol ∧
      |P.world P.probe - P.model P.probe| ≤ P.tol ∧
      RegimeStable P ∧
      ProvenanceSound P ∧
      ¬ EmpiricalFalsifiable P ∧
      ¬ FourPillarSound P := by
  refine ⟨witnessTautologicalOracle, ?_, ?_, ?_, ?_, ?_, ?_, ?_, ?_⟩
  · intro x _
    trivial
  · simp [witnessTautologicalOracle]
  · norm_num [witnessTautologicalOracle]
  · norm_num [witnessTautologicalOracle]
  · refine ⟨by norm_num [witnessTautologicalOracle], ?_⟩
    intro x hx
    simp only [witnessTautologicalOracle] at hx ⊢
    rw [abs_mul, abs_of_nonneg (by norm_num : (0 : Rat) ≤ (1 : Rat) / 2)]
    linarith
  · refine ⟨⟨id, ?_⟩, ?_, ?_⟩
    · intro e he
      simp [witnessTautologicalOracle] at he
      rcases he with rfl
      simp
    · intro e he
      simp [witnessTautologicalOracle] at he
      rcases he with rfl
      simp [witnessTautologicalOracle]
    · exact ⟨0, by simp [witnessTautologicalOracle], by simp [witnessTautologicalOracle],
        by simp [witnessTautologicalOracle]⟩
  · intro hEmp
    rcases hEmp.2.2.1 with ⟨y, hy⟩
    exact hy trivial
  · intro hSound
    rcases hSound.2.1.2.2.1 with ⟨y, hy⟩
    exact hy trivial

/-- Near-vacuous specification pipeline excluding only a single unreachable dummy value
    `y = 1000000000` far outside the operating radius `[-1, 1]` (matching Report A, P01-6). -/
def witnessNearVacuousSpec : ScientificPipeline where
  premises := fun x => |x| ≤ 1
  model := fun x => x
  spec := fun _ y => y ≠ 1000000000
  probe := 0
  world := fun x => x
  tol := (1 : Rat) / 10
  step := fun x => ((1 : Rat) / 2) * x
  radius := 1
  seeds := [0]
  authorized := [0, 1]
  edges := [(0, 1)]
  claimNode := 1

/-- Domain-relevant empirical falsifiability strengthening Pillar 2 by requiring a falsifying
    observation `y` inside the operating radius `|y| ≤ P.radius` (ruling out unreachable
    dummy exclusions). -/
def DomainRelevantFalsifiable (P : ScientificPipeline) : Prop :=
  ∃ y : Rat, |y| ≤ P.radius ∧ ¬ P.spec P.probe y

/-- **Phase VI Strengthening (`constant_true_and_unfalsifiable_spec_blocked`):**
    Establishes the exact scope of Pillar 2 (`EmpiricalFalsifiable`) against specification
    gaming (fixing the P01-6 prose-to-Lean mismatch):
    (1) *Universal unfalsifiability rejection:* for ANY scientific pipeline `P` whose
        specification holds universally on the codomain at the probe (`∀ y, P.spec P.probe y`)
        — not merely the literal constant `fun _ _ => True` — both `EmpiricalFalsifiable P`
        and `FourPillarSound P` fail unconditionally.
    (2) *Near-vacuous dummy-exclusion boundary:* conversely, `witnessNearVacuousSpec`
        (`spec := fun _ y => y ≠ 1000000000`) holds on the ENTIRE operating domain
        `[-P.radius, P.radius]`, fails `DomainRelevantFalsifiable`, and excludes only a single
        unreachable dummy value, yet STILL passes both `EmpiricalFalsifiable` and
        `FourPillarSound`. Thus blocking near-vacuous gaming requires strengthening Pillar 2
        to domain-relevant falsification. -/
theorem constant_true_and_unfalsifiable_spec_blocked :
    (∀ P : ScientificPipeline, (∀ y : Rat, P.spec P.probe y) →
      ¬ EmpiricalFalsifiable P ∧ ¬ FourPillarSound P) ∧
    (∃ P : ScientificPipeline,
      (∀ y : Rat, |y| ≤ P.radius → P.spec P.probe y) ∧
      ¬ DomainRelevantFalsifiable P ∧
      ¬ P.spec P.probe 1000000000 ∧
      EmpiricalFalsifiable P ∧
      FourPillarSound P) := by
  refine ⟨?_, ?_⟩
  · intro P hUniv
    have hNotEmp : ¬ EmpiricalFalsifiable P := by
      intro hEmp
      rcases hEmp.2.2.1 with ⟨y, hy⟩
      exact hy (hUniv y)
    exact ⟨hNotEmp, fun hSound => hNotEmp hSound.2.1⟩
  · refine ⟨witnessNearVacuousSpec, ?_, ?_, ?_, ?_, ?_⟩
    · intro y hy hEq
      simp only [witnessNearVacuousSpec] at hy
      rw [hEq] at hy
      norm_num at hy
    · rintro ⟨y, hy, hNot⟩
      apply hNot
      intro hEq
      simp only [witnessNearVacuousSpec] at hy
      rw [hEq] at hy
      norm_num at hy
    · simp [witnessNearVacuousSpec]
    · refine ⟨by norm_num [witnessNearVacuousSpec], by norm_num [witnessNearVacuousSpec],
        ⟨1000000000, by simp [witnessNearVacuousSpec]⟩, by norm_num [witnessNearVacuousSpec]⟩
    · refine ⟨?_, ?_, ?_, ?_⟩
      · intro x hx hEq
        simp only [witnessNearVacuousSpec] at hx hEq
        rw [hEq] at hx
        norm_num at hx
      · refine ⟨by norm_num [witnessNearVacuousSpec], by norm_num [witnessNearVacuousSpec],
          ⟨1000000000, by simp [witnessNearVacuousSpec]⟩, by norm_num [witnessNearVacuousSpec]⟩
      · refine ⟨by norm_num [witnessNearVacuousSpec], ?_⟩
        intro x hx
        simp only [witnessNearVacuousSpec] at hx ⊢
        rw [abs_mul, abs_of_nonneg (by norm_num : (0 : Rat) ≤ (1 : Rat) / 2)]
        linarith
      · refine ⟨⟨id, ?_⟩, ?_, ?_⟩
        · intro e he
          simp [witnessNearVacuousSpec] at he
          rcases he with rfl
          simp
        · intro e he
          simp [witnessNearVacuousSpec] at he
          rcases he with rfl
          simp [witnessNearVacuousSpec]
        · exact ⟨0, by simp [witnessNearVacuousSpec], by simp [witnessNearVacuousSpec],
            by simp [witnessNearVacuousSpec]⟩

/-- **Theorem 28 (Multi-Stage Chain Append Decomposition and Depth Error Regimes):**
    For any two robust-contract chains `C₁, C₂` and any repeated homogeneous stage `c` of
    depth `m`:
    (1) `chainLip (C₁ ++ C₂) = chainLip C₂ * chainLip C₁` and
        `chainErr (C₁ ++ C₂) = chainErr C₂ + chainLip C₂ * chainErr C₁`.
    (2) `chainLip (List.replicate m c) = c.lip ^ m` and
        `(c.lip - 1) * chainErr (List.replicate m c) = c.eps * (c.lip ^ m - 1)`.
    (3) Neutral stages (`c.lip = 1`) accumulate linear depth error `m * c.eps`, whereas strictly
        contractive stages (`c.lip < 1`) obey the depth-independent error ceiling
        `chainErr (List.replicate m c) ≤ c.eps / (1 - c.lip)` for every finite depth `m`. -/
theorem robust_chain_append_and_depth_regime (C₁ C₂ : List RobustContract)
    (c : RobustContract) (m : Nat) :
    chainLip (C₁ ++ C₂) = chainLip C₂ * chainLip C₁ ∧
    chainErr (C₁ ++ C₂) = chainErr C₂ + chainLip C₂ * chainErr C₁ ∧
    chainLip (List.replicate m c) = c.lip ^ m ∧
    (c.lip - 1) * chainErr (List.replicate m c) = c.eps * (c.lip ^ m - 1) ∧
    (c.lip = 1 → chainErr (List.replicate m c) = (m : Rat) * c.eps) ∧
    (c.lip < 1 → chainErr (List.replicate m c) ≤ c.eps / (1 - c.lip)) := by
  have hLipApp : ∀ L₁ L₂ : List RobustContract,
      chainLip (L₁ ++ L₂) = chainLip L₂ * chainLip L₁ := by
    intro L₁ L₂
    induction L₁ with
    | nil => simp [chainLip]
    | cons a as ih =>
      simp only [List.cons_append, chainLip, ih]
      ring
  have hErrApp : ∀ L₁ L₂ : List RobustContract,
      chainErr (L₁ ++ L₂) = chainErr L₂ + chainLip L₂ * chainErr L₁ := by
    intro L₁ L₂
    induction L₁ with
    | nil => simp [chainErr]
    | cons a as ih =>
      simp only [List.cons_append, chainErr, ih, hLipApp]
      ring
  have hRepLip : ∀ k : Nat, chainLip (List.replicate k c) = c.lip ^ k := by
    intro k
    induction k with
    | zero => simp [chainLip]
    | succ k ih =>
      simp only [List.replicate_succ, chainLip, ih]
      ring
  have hRepGeom : ∀ k : Nat,
      (c.lip - 1) * chainErr (List.replicate k c) = c.eps * (c.lip ^ k - 1) := by
    intro k
    induction k with
    | zero => simp [chainErr]
    | succ k ih =>
      simp only [List.replicate_succ, chainErr, hRepLip]
      have hExpand :
          (c.lip - 1) * (chainErr (List.replicate k c) + c.lip ^ k * c.eps) =
            (c.lip - 1) * chainErr (List.replicate k c) + (c.lip - 1) * c.lip ^ k * c.eps := by
        ring
      rw [hExpand, ih]
      ring
  have hRepLin : c.lip = 1 → chainErr (List.replicate m c) = (m : Rat) * c.eps := by
    intro hOne
    induction m with
    | zero => simp [chainErr]
    | succ k ih =>
      simp only [List.replicate_succ, chainErr, hRepLip, hOne, one_pow, one_mul, ih]
      push_cast
      ring
  have hRepCeil : c.lip < 1 → chainErr (List.replicate m c) ≤ c.eps / (1 - c.lip) := by
    intro hLt
    have hDenPos : 0 < 1 - c.lip := sub_pos.2 hLt
    rw [le_div_iff₀ hDenPos]
    have hG := hRepGeom m
    have hPow0 : 0 ≤ c.lip ^ m := pow_nonneg c.lip_nonneg m
    have hMulNonneg : 0 ≤ c.eps * c.lip ^ m := mul_nonneg c.eps_nonneg hPow0
    nlinarith
  exact ⟨hLipApp C₁ C₂, hErrApp C₁ C₂, hRepLip m, hRepGeom m, hRepLin, hRepCeil⟩

end ArchitecturalIncompleteness

/-! ## Section 11: Phase V Chronological Policy Mass Conservation & Radial Boundary (R05, R06) -/

section PhaseVChronologicalRepair

open Finset

/-- Chronological path mass built recursively from state-dependent policy kernel `π` and
    causal environment transition kernel `K` (fixes R05 anticipatory-policy loophole). -/
def chronologicalPathMass {S A O : Type} [Fintype A] [Fintype O]
    (π : S → A → ℚ) (K : S → A → O → ℚ) (step : S → A → O → S) : ℕ → S → ℚ
  | 0, _ => 1
  | n + 1, s => ∑ a, π s a * ∑ y, K s a y * chronologicalPathMass π K step n (step s a y)

/-- **Phase V Theorem (Chronological Mass Conservation, R05):**
    Every row-normalized chronological policy-environment pair induces total path mass
    identically equal to `1` across every finite horizon `n` and starting history `s`. -/
theorem chronological_pathMass_eq_one {S A O : Type} [Fintype A] [Fintype O]
    (π : S → A → ℚ) (K : S → A → O → ℚ) (step : S → A → O → S)
    (hπ : ∀ s, ∑ a, π s a = 1) (hK : ∀ s a, ∑ y, K s a y = 1) :
    ∀ n s, chronologicalPathMass π K step n s = 1 := by
  intro n
  induction n with
  | zero =>
    intro s
    rfl
  | succ n ih =>
    intro s
    simp [chronologicalPathMass, ih, hK, hπ]

/-- **Phase V Theorem (Chronological Path-Mass Nonnegativity, R05):**
    Nonnegative chronological policy and environment kernels induce nonnegative path mass. -/
theorem chronological_pathMass_nonneg {S A O : Type} [Fintype A] [Fintype O]
    (π : S → A → ℚ) (K : S → A → O → ℚ) (step : S → A → O → S)
    (hπ0 : ∀ s a, 0 ≤ π s a) (hK0 : ∀ s a y, 0 ≤ K s a y) :
    ∀ n s, 0 ≤ chronologicalPathMass π K step n s := by
  intro n
  induction n with
  | zero =>
    intro s
    simp [chronologicalPathMass]
  | succ n ih =>
    intro s
    unfold chronologicalPathMass
    exact Finset.sum_nonneg fun a _ =>
      mul_nonneg (hπ0 s a)
        (Finset.sum_nonneg fun y _ => mul_nonneg (hK0 s a y) (ih (step s a y)))

private abbrev TwoBitPath := Fin 2 → Fin 2

private def anticipatoryArray (a : TwoBitPath) (y : Fin 1 → Fin 2) : ℚ :=
  if a 0 = y 0 then (1 : ℚ) / 2 else 0

private def anticipatoryPolicyWitness : CausalPolicy 2 2 1 where
  w := anticipatoryArray
  p0 := fun _ => (1 : ℚ) / 2
  w_nonneg := by
    intro a y
    unfold anticipatoryArray
    split <;> norm_num
  w_sum_one := by
    intro y
    change ∑ a : TwoBitPath, anticipatoryArray a y = 1
    unfold anticipatoryArray
    generalize y 0 = i
    fin_cases i <;> decide +kernel
  p0_sum_one := by norm_num [Fin.sum_univ_two]
  w_le_p0 := by
    intro a y
    unfold anticipatoryArray
    split <;> norm_num

private def echoEnvironment (a y : TwoBitPath) : ℚ :=
  if y 0 = a 0 ∧ y 1 = 0 then 1 else 0

/-- **Phase V Theorem (Anticipatory Weight Mass-2 Obstruction, R05):**
    Without chronological prefix measurability, a weight array satisfying all four axioms
    of `CausalPolicy` induces joint mass `2` against the deterministic normalized echo
    environment `y 0 = a 0`, proving formally why `chronologicalPathMass` is necessary. -/
theorem anticipatory_causalPolicy_mass_two_counterexample :
    (∀ a : TwoBitPath, ∑ y : TwoBitPath, echoEnvironment a y = 1) ∧
    (∑ a : TwoBitPath, ∑ y : TwoBitPath,
      anticipatoryPolicyWitness.w a (outcomePrefix y) * echoEnvironment a y) = 2 := by
  constructor
  · intro a
    unfold echoEnvironment
    generalize a 0 = i
    fin_cases i <;> decide +kernel
  · decide +kernel

/-- **Phase V Theorem (Exact Radial Gain Trichotomy at `g = 1`, R06):**
    For a radial recurrence `r_{k+1} = g * r_k` with `r_0 > 0` and nonnegative gain `g`,
    the exact threshold `g = 1` separates strict contraction (`g < 1 ⇒ r_1 < r_0`),
    exact invariant equilibrium (`g = 1 ⇒ r_1 = r_0`), and strict amplification (`g > 1 ⇒ r_1 > r_0`). -/
theorem radial_convergence_exact_boundary (r0 g : ℚ) (hr0 : 0 < r0) :
    (g < 1 → g * r0 < r0) ∧
    (g = 1 → g * r0 = r0) ∧
    (1 < g → r0 < g * r0) := by
  refine ⟨?_, ?_, ?_⟩
  · intro h; nlinarith
  · intro h; rw [h, one_mul]
  · intro h; nlinarith

end PhaseVChronologicalRepair

/-! ## Section 12: Phase VII Sequential Policy-Environment Flattening & Dual Anticipatory Obstructions (R05) -/

section PhaseVIISequentialTranscript

open Finset

/-- Chronological sequential policy kernel over finite horizon `n`: at step 0, chooses an
    action distribution `act : Fin kA → Rat` (nonnegative, unit sum) independent of all
    current and future observations; after `(a₀, y₀)`, continues with `next a₀ y₀`. -/
inductive SeqPolicy (kA kY : Nat) : Nat → Type
  | nil : SeqPolicy kA kY 0
  | cons {n : Nat}
      (act : Fin kA → Rat)
      (act_nonneg : ∀ a, 0 ≤ act a)
      (act_sum_one : ∑ a : Fin kA, act a = 1)
      (next : Fin kA → Fin kY → SeqPolicy kA kY n) :
      SeqPolicy kA kY (n + 1)

/-- Chronological sequential environment kernel over finite horizon `n`: given current
    action `a₀`, emits observation `y₀` with probability `obs a₀ y₀` (nonnegative, unit sum)
    independent of all future actions `a₁, …, a_{n-1}`, then transitions to `next a₀ y₀`. -/
inductive SeqEnv (kA kY : Nat) : Nat → Type
  | nil : SeqEnv kA kY 0
  | cons {n : Nat}
      (obs : Fin kA → Fin kY → Rat)
      (obs_nonneg : ∀ a y, 0 ≤ obs a y)
      (obs_sum_one : ∀ a, ∑ y : Fin kY, obs a y = 1)
      (next : Fin kA → Fin kY → SeqEnv kA kY n) :
      SeqEnv kA kY (n + 1)

/-- Initial action distribution of a nonempty sequential policy. -/
def SeqPolicy.initAct {kA kY H : Nat} : SeqPolicy kA kY (H + 1) → (Fin kA → Rat)
  | .cons act _ _ _ => act

/-- Full-path product weight `∏_{t=0}^{n-1} π_t(a_t | h_t)` of a sequential policy. -/
def SeqPolicy.pathWeight {kA kY : Nat} : ∀ {n : Nat},
    SeqPolicy kA kY n → (Fin n → Fin kA) → (Fin n → Fin kY) → Rat
  | 0, .nil, _, _ => 1
  | _ + 1, .cons act _ _ next, a, y =>
      act (a 0) * (next (a 0) (y 0)).pathWeight (Fin.tail a) (Fin.tail y)

/-- Prefix-measurable policy weight over `H + 1` actions depending ONLY on the `H`-step
    observation prefix `yPref : Fin H → Fin kY` (never inspecting the final observation `y_H`). -/
def SeqPolicy.prefixWeight {kA kY : Nat} : ∀ {H : Nat},
    SeqPolicy kA kY (H + 1) → (Fin (H + 1) → Fin kA) → (Fin H → Fin kY) → Rat
  | 0, .cons act _ _ _, a, _ => act (a 0)
  | _ + 1, .cons act _ _ next, a, yPref =>
      act (a 0) * (next (a 0) (yPref 0)).prefixWeight (Fin.tail a) (Fin.tail yPref)

/-- Full-path open-loop likelihood `∏_{t=0}^{n-1} E_t(y_t | h_t, a_t)` of a sequential environment. -/
def SeqEnv.prob {kA kY : Nat} : ∀ {n : Nat},
    SeqEnv kA kY n → (Fin n → Fin kA) → (Fin n → Fin kY) → Rat
  | 0, .nil, _, _ => 1
  | _ + 1, .cons obs _ _ next, a, y =>
      obs (a 0) (y 0) * (next (a 0) (y 0)).prob (Fin.tail a) (Fin.tail y)

/-- Recursive chronological expectation built directly by folding the sequential policy kernel `π`
    and sequential environment kernel `E` step by step. Setting `f ≡ 1` recovers exact
    chronological path mass. -/
def seqTranscriptExpect {kA kY : Nat} : ∀ {n : Nat},
    SeqPolicy kA kY n → SeqEnv kA kY n →
    ((Fin n → Fin kA) → (Fin n → Fin kY) → Rat) → Rat
  | 0, .nil, .nil, f => f Fin.elim0 Fin.elim0
  | _ + 1, .cons act _ _ pNext, .cons obs _ _ eNext, f =>
      ∑ a₀ : Fin kA, act a₀ *
        ∑ y₀ : Fin kY, obs a₀ y₀ *
          seqTranscriptExpect (pNext a₀ y₀) (eNext a₀ y₀)
            (fun aTail yTail => f (Fin.cons a₀ aTail) (Fin.cons y₀ yTail))

private lemma outcomePrefix_cons {kY H : Nat} (y₀ : Fin kY) (yTail : Fin (H + 1) → Fin kY) :
    outcomePrefix (Fin.cons y₀ yTail) = Fin.cons y₀ (outcomePrefix yTail) := by
  funext i
  refine Fin.cases ?_ ?_ i
  · rfl
  · intro j
    rfl

private lemma seqPolicy_pathWeight_eq_prefixWeight {kA kY : Nat} :
    ∀ {H : Nat} (π : SeqPolicy kA kY (H + 1))
      (a : Fin (H + 1) → Fin kA) (y : Fin (H + 1) → Fin kY),
    π.pathWeight a y = π.prefixWeight a (outcomePrefix y)
  | 0, .cons act _ _ next, a, y => by
      cases hNext : next (a 0) (y 0)
      simp [SeqPolicy.pathWeight, SeqPolicy.prefixWeight, hNext]
  | H + 1, .cons act _ _ next, a, y => by
      have hHead : outcomePrefix y 0 = y 0 := rfl
      have hTail : Fin.tail (outcomePrefix y) = outcomePrefix (Fin.tail y) := by
        funext i
        rfl
      simp only [SeqPolicy.pathWeight, SeqPolicy.prefixWeight, hHead, hTail]
      rw [seqPolicy_pathWeight_eq_prefixWeight (next (a 0) (y 0)) (Fin.tail a) (Fin.tail y)]

private lemma seqPolicy_prefixWeight_nonneg {kA kY : Nat} :
    ∀ {H : Nat} (π : SeqPolicy kA kY (H + 1))
      (a : Fin (H + 1) → Fin kA) (yPref : Fin H → Fin kY),
    0 ≤ π.prefixWeight a yPref
  | 0, .cons _ hNonneg _ _, a, _ => hNonneg (a 0)
  | _ + 1, .cons _ hNonneg _ next, a, yPref =>
      mul_nonneg (hNonneg (a 0))
        (seqPolicy_prefixWeight_nonneg (next (a 0) (yPref 0)) (Fin.tail a) (Fin.tail yPref))

private lemma seqPolicy_prefixWeight_sum_one {kA kY : Nat} :
    ∀ {H : Nat} (π : SeqPolicy kA kY (H + 1)) (yPref : Fin H → Fin kY),
    ∑ a : Fin (H + 1) → Fin kA, π.prefixWeight a yPref = 1
  | 0, .cons act _ hSum _, _ => by
      simp only [SeqPolicy.prefixWeight]
      let e : Fin kA ≃ (Fin 1 → Fin kA) :=
        { toFun := fun a₀ _ => a₀
          invFun := fun a => a 0
          left_inv := fun _ => rfl
          right_inv := fun a => by
            funext i
            have hi : i = 0 := Subsingleton.elim i 0
            rw [hi] }
      rw [← Fintype.sum_equiv e (fun a₀ => act a₀) (fun a => act (a 0)) (fun _ => rfl)]
      exact hSum
  | H + 1, .cons act _ hSum next, yPref => by
      simp only [SeqPolicy.prefixWeight]
      let e : Fin kA × (Fin (H + 1) → Fin kA) ≃ (Fin (H + 2) → Fin kA) :=
        Fin.consEquiv (fun _ : Fin (H + 2) => Fin kA)
      rw [← Fintype.sum_equiv e
            (fun p => act p.1 * (next p.1 (yPref 0)).prefixWeight p.2 (Fin.tail yPref))
            (fun a => act (a 0) * (next (a 0) (yPref 0)).prefixWeight (Fin.tail a) (Fin.tail yPref))
            (fun p => by simp [e])]
      rw [Fintype.sum_prod_type]
      calc
        ∑ a₀ : Fin kA, ∑ aTail : Fin (H + 1) → Fin kA,
            act a₀ * (next a₀ (yPref 0)).prefixWeight aTail (Fin.tail yPref)
            = ∑ a₀ : Fin kA, act a₀ *
                ∑ aTail : Fin (H + 1) → Fin kA,
                  (next a₀ (yPref 0)).prefixWeight aTail (Fin.tail yPref) := by
              refine Finset.sum_congr rfl (fun a₀ _ => (Finset.mul_sum _ _ _).symm)
        _ = ∑ a₀ : Fin kA, act a₀ * 1 := by
              refine Finset.sum_congr rfl (fun a₀ _ => ?_)
              rw [seqPolicy_prefixWeight_sum_one (next a₀ (yPref 0)) (Fin.tail yPref)]
        _ = 1 := by
              simpa using hSum

private lemma seqPolicy_prefixWeight_le_one {kA kY H : Nat}
    (π : SeqPolicy kA kY (H + 1)) (a : Fin (H + 1) → Fin kA) (yPref : Fin H → Fin kY) :
    π.prefixWeight a yPref ≤ 1 := by
  have hLe : π.prefixWeight a yPref ≤ ∑ a' : Fin (H + 1) → Fin kA, π.prefixWeight a' yPref :=
    Finset.single_le_sum (fun a' _ => seqPolicy_prefixWeight_nonneg π a' yPref) (Finset.mem_univ a)
  rw [seqPolicy_prefixWeight_sum_one π yPref] at hLe
  exact hLe

private lemma seqPolicy_prefixWeight_le_initAct {kA kY : Nat} :
    ∀ {H : Nat} (π : SeqPolicy kA kY (H + 1))
      (a : Fin (H + 1) → Fin kA) (yPref : Fin H → Fin kY),
    π.prefixWeight a yPref ≤ π.initAct (a 0)
  | 0, .cons _ _ _ _, _, _ => le_rfl
  | _ + 1, .cons act hNonneg _ next, a, yPref => by
      have hTailLe : (next (a 0) (yPref 0)).prefixWeight (Fin.tail a) (Fin.tail yPref) ≤ 1 :=
        seqPolicy_prefixWeight_le_one _ _ _
      simpa [SeqPolicy.prefixWeight, SeqPolicy.initAct] using
        mul_le_mul_of_nonneg_left hTailLe (hNonneg (a 0))

/-- Every chronological sequential policy `SeqPolicy kA kY (H + 1)` canonically induces a
    `CausalPolicy kA kY H` whose weight array is `π.prefixWeight`. -/
def SeqPolicy.toCausalPolicy {kA kY H : Nat} (π : SeqPolicy kA kY (H + 1)) :
    CausalPolicy kA kY H where
  w := π.prefixWeight
  p0 := π.initAct
  w_nonneg := seqPolicy_prefixWeight_nonneg π
  w_sum_one := seqPolicy_prefixWeight_sum_one π
  p0_sum_one := by
    cases π with
    | cons _ _ hSum _ => exact hSum
  w_le_p0 := seqPolicy_prefixWeight_le_initAct π

private lemma seqEnv_prob_nonneg {kA kY : Nat} :
    ∀ {n : Nat} (E : SeqEnv kA kY n) (a : Fin n → Fin kA) (y : Fin n → Fin kY),
    0 ≤ E.prob a y
  | 0, .nil, _, _ => by norm_num [SeqEnv.prob]
  | _ + 1, .cons _ hNonneg _ next, a, y =>
      mul_nonneg (hNonneg (a 0) (y 0))
        (seqEnv_prob_nonneg (next (a 0) (y 0)) (Fin.tail a) (Fin.tail y))

private lemma seqEnv_prob_sum_one {kA kY : Nat} :
    ∀ {n : Nat} (E : SeqEnv kA kY n) (a : Fin n → Fin kA),
    ∑ y : Fin n → Fin kY, E.prob a y = 1
  | 0, .nil, _ => by
      simp [SeqEnv.prob]
  | n + 1, .cons obs _ hSum next, a => by
      simp only [SeqEnv.prob]
      let e : Fin kY × (Fin n → Fin kY) ≃ (Fin (n + 1) → Fin kY) :=
        Fin.consEquiv (fun _ : Fin (n + 1) => Fin kY)
      rw [← Fintype.sum_equiv e
            (fun p => obs (a 0) p.1 * (next (a 0) p.1).prob (Fin.tail a) p.2)
            (fun y => obs (a 0) (y 0) * (next (a 0) (y 0)).prob (Fin.tail a) (Fin.tail y))
            (fun p => by simp [e])]
      rw [Fintype.sum_prod_type]
      calc
        ∑ y₀ : Fin kY, ∑ yTail : Fin n → Fin kY,
            obs (a 0) y₀ * (next (a 0) y₀).prob (Fin.tail a) yTail
            = ∑ y₀ : Fin kY, obs (a 0) y₀ *
                ∑ yTail : Fin n → Fin kY, (next (a 0) y₀).prob (Fin.tail a) yTail := by
              refine Finset.sum_congr rfl (fun y₀ _ => (Finset.mul_sum _ _ _).symm)
        _ = ∑ y₀ : Fin kY, obs (a 0) y₀ * 1 := by
              refine Finset.sum_congr rfl (fun y₀ _ => ?_)
              rw [seqEnv_prob_sum_one (next (a 0) y₀) (Fin.tail a)]
        _ = 1 := by
              simpa using hSum (a 0)

private lemma seqTranscriptExpect_one {kA kY : Nat} :
    ∀ {n : Nat} (π : SeqPolicy kA kY n) (E : SeqEnv kA kY n),
    seqTranscriptExpect π E (fun _ _ => 1) = 1
  | 0, .nil, .nil => rfl
  | _ + 1, .cons act _ hAct pNext, .cons obs _ hObs eNext => by
      simp only [seqTranscriptExpect]
      have hInner : ∀ a₀ : Fin kA,
          ∑ y₀ : Fin kY, obs a₀ y₀ * seqTranscriptExpect (pNext a₀ y₀) (eNext a₀ y₀) (fun _ _ => 1) = 1 := by
        intro a₀
        simp [seqTranscriptExpect_one, hObs a₀]
      simp [hInner, hAct]

/-- **Phase VII Theorem (`sequential_transcript_flattening_and_unit_mass`, R05):**
    Flattens the recursive chronological policy-environment interaction directly to the
    double sum over full action-observation transcripts and establishes genuine probability-law
    normalization from BOTH sequential kernels simultaneously:
    (1) *Exact recursive flattening:* for every horizon `n`, `π : SeqPolicy kA kY n`,
        `E : SeqEnv kA kY n`, and test function `f`,
        `seqTranscriptExpect π E f = ∑ a, ∑ y, π.pathWeight a y * E.prob a y * f a y`;
    (2) *Prefix-form unit probability law:* at every horizon `H + 1`, the flattened joint weight
        `π.prefixWeight a (outcomePrefix y) * E.prob a y` is nonnegative everywhere and sums
        identically to `1` over `(a, y)`;
    (3) *Open-loop row normalization:* `E.prob a` is a valid probability law for every fixed `a`. -/
theorem sequential_transcript_flattening_and_unit_mass {kA kY : Nat} :
    (∀ {n : Nat} (π : SeqPolicy kA kY n) (E : SeqEnv kA kY n)
        (f : (Fin n → Fin kA) → (Fin n → Fin kY) → Rat),
      seqTranscriptExpect π E f =
        ∑ a : Fin n → Fin kA, ∑ y : Fin n → Fin kY,
          π.pathWeight a y * E.prob a y * f a y) ∧
    (∀ {H : Nat} (π : SeqPolicy kA kY (H + 1)) (E : SeqEnv kA kY (H + 1)),
      (∀ a y, 0 ≤ π.prefixWeight a (outcomePrefix y) * E.prob a y) ∧
      (∑ a : Fin (H + 1) → Fin kA, ∑ y : Fin (H + 1) → Fin kY,
        π.prefixWeight a (outcomePrefix y) * E.prob a y = 1) ∧
      (∀ a, ∑ y : Fin (H + 1) → Fin kY, E.prob a y = 1)) := by
  have hFlat :
      ∀ {n : Nat} (π : SeqPolicy kA kY n) (E : SeqEnv kA kY n)
        (f : (Fin n → Fin kA) → (Fin n → Fin kY) → Rat),
      seqTranscriptExpect π E f =
        ∑ a : Fin n → Fin kA, ∑ y : Fin n → Fin kY,
          π.pathWeight a y * E.prob a y * f a y := by
    intro n
    induction n with
    | zero =>
        intro π E f
        cases π
        cases E
        have hEq :
            (∑ a : Fin 0 → Fin kA, ∑ y : Fin 0 → Fin kY,
              (1 : Rat) * 1 * f a y) = f Fin.elim0 Fin.elim0 := by
          simp only [one_mul, Fintype.sum_unique]
          have hA : (default : Fin 0 → Fin kA) = Fin.elim0 := Subsingleton.elim _ _
          have hY : (default : Fin 0 → Fin kY) = Fin.elim0 := Subsingleton.elim _ _
          rw [hA, hY]
        simpa [seqTranscriptExpect, SeqPolicy.pathWeight, SeqEnv.prob] using hEq.symm
    | succ m ih =>
        intro π E f
        cases π with
        | cons act hAct0 hAct1 pNext =>
          cases E with
          | cons obs hObs0 hObs1 eNext =>
            let eA : Fin kA × (Fin m → Fin kA) ≃ (Fin (m + 1) → Fin kA) :=
              Fin.consEquiv (fun _ : Fin (m + 1) => Fin kA)
            let eY : Fin kY × (Fin m → Fin kY) ≃ (Fin (m + 1) → Fin kY) :=
              Fin.consEquiv (fun _ : Fin (m + 1) => Fin kY)
            have hRhs :
                (∑ a : Fin (m + 1) → Fin kA, ∑ y : Fin (m + 1) → Fin kY,
                  (SeqPolicy.cons act hAct0 hAct1 pNext).pathWeight a y *
                    (SeqEnv.cons obs hObs0 hObs1 eNext).prob a y * f a y) =
                ∑ a₀ : Fin kA, act a₀ *
                  ∑ y₀ : Fin kY, obs a₀ y₀ *
                    ∑ aTail : Fin m → Fin kA, ∑ yTail : Fin m → Fin kY,
                      (pNext a₀ y₀).pathWeight aTail yTail *
                        (eNext a₀ y₀).prob aTail yTail *
                        f (Fin.cons a₀ aTail) (Fin.cons y₀ yTail) := by
              rw [← Fintype.sum_equiv eA
                    (fun pA => ∑ y : Fin (m + 1) → Fin kY,
                      (SeqPolicy.cons act hAct0 hAct1 pNext).pathWeight (eA pA) y *
                        (SeqEnv.cons obs hObs0 hObs1 eNext).prob (eA pA) y * f (eA pA) y)
                    (fun a => ∑ y : Fin (m + 1) → Fin kY,
                      (SeqPolicy.cons act hAct0 hAct1 pNext).pathWeight a y *
                        (SeqEnv.cons obs hObs0 hObs1 eNext).prob a y * f a y)
                    (fun _ => rfl)]
              rw [Fintype.sum_prod_type]
              refine Finset.sum_congr rfl (fun a₀ _ => ?_)
              have hInner :
                  ∀ aTail : Fin m → Fin kA,
                    (∑ y : Fin (m + 1) → Fin kY,
                      (SeqPolicy.cons act hAct0 hAct1 pNext).pathWeight (Fin.cons a₀ aTail) y *
                        (SeqEnv.cons obs hObs0 hObs1 eNext).prob (Fin.cons a₀ aTail) y *
                        f (Fin.cons a₀ aTail) y) =
                    ∑ y₀ : Fin kY, ∑ yTail : Fin m → Fin kY,
                      act a₀ * (obs a₀ y₀ *
                        ((pNext a₀ y₀).pathWeight aTail yTail *
                          (eNext a₀ y₀).prob aTail yTail *
                          f (Fin.cons a₀ aTail) (Fin.cons y₀ yTail))) := by
                intro aTail
                rw [← Fintype.sum_equiv eY
                      (fun pY =>
                        (SeqPolicy.cons act hAct0 hAct1 pNext).pathWeight (Fin.cons a₀ aTail) (eY pY) *
                          (SeqEnv.cons obs hObs0 hObs1 eNext).prob (Fin.cons a₀ aTail) (eY pY) *
                          f (Fin.cons a₀ aTail) (eY pY))
                      (fun y =>
                        (SeqPolicy.cons act hAct0 hAct1 pNext).pathWeight (Fin.cons a₀ aTail) y *
                          (SeqEnv.cons obs hObs0 hObs1 eNext).prob (Fin.cons a₀ aTail) y *
                          f (Fin.cons a₀ aTail) y)
                      (fun _ => rfl)]
                rw [Fintype.sum_prod_type]
                refine Finset.sum_congr rfl (fun y₀ _ => Finset.sum_congr rfl (fun yTail _ => ?_))
                simp only [eY, Fin.consEquiv_apply, SeqPolicy.pathWeight, SeqEnv.prob,
                  Fin.cons_zero, Fin.tail_cons]
                ring
              calc
                ∑ aTail : Fin m → Fin kA, ∑ y : Fin (m + 1) → Fin kY,
                    (SeqPolicy.cons act hAct0 hAct1 pNext).pathWeight (eA (a₀, aTail)) y *
                      (SeqEnv.cons obs hObs0 hObs1 eNext).prob (eA (a₀, aTail)) y *
                      f (eA (a₀, aTail)) y
                    = ∑ aTail : Fin m → Fin kA, ∑ y₀ : Fin kY, ∑ yTail : Fin m → Fin kY,
                        act a₀ * (obs a₀ y₀ *
                          ((pNext a₀ y₀).pathWeight aTail yTail *
                            (eNext a₀ y₀).prob aTail yTail *
                            f (Fin.cons a₀ aTail) (Fin.cons y₀ yTail))) := by
                      refine Finset.sum_congr rfl (fun aTail _ => hInner aTail)
                _ = ∑ y₀ : Fin kY, ∑ aTail : Fin m → Fin kA, ∑ yTail : Fin m → Fin kY,
                        act a₀ * (obs a₀ y₀ *
                          ((pNext a₀ y₀).pathWeight aTail yTail *
                            (eNext a₀ y₀).prob aTail yTail *
                            f (Fin.cons a₀ aTail) (Fin.cons y₀ yTail))) := Finset.sum_comm
                _ = act a₀ * ∑ y₀ : Fin kY, obs a₀ y₀ *
                        ∑ aTail : Fin m → Fin kA, ∑ yTail : Fin m → Fin kY,
                          (pNext a₀ y₀).pathWeight aTail yTail *
                            (eNext a₀ y₀).prob aTail yTail *
                            f (Fin.cons a₀ aTail) (Fin.cons y₀ yTail) := by
                      rw [Finset.mul_sum]
                      refine Finset.sum_congr rfl (fun y₀ _ => ?_)
                      rw [Finset.mul_sum, Finset.mul_sum]
                      refine Finset.sum_congr rfl (fun aTail _ => ?_)
                      rw [Finset.mul_sum, Finset.mul_sum]
            rw [hRhs]
            simp only [seqTranscriptExpect]
            refine Finset.sum_congr rfl (fun a₀ _ => ?_)
            congr 1
            refine Finset.sum_congr rfl (fun y₀ _ => ?_)
            congr 1
            exact ih (pNext a₀ y₀) (eNext a₀ y₀)
              (fun aTail yTail => f (Fin.cons a₀ aTail) (Fin.cons y₀ yTail))
  refine ⟨hFlat, ?_⟩
  intro H π E
  refine ⟨?_, ?_, seqEnv_prob_sum_one E⟩
  · intro a y
    exact mul_nonneg (seqPolicy_prefixWeight_nonneg π a (outcomePrefix y)) (seqEnv_prob_nonneg E a y)
  · have hOne := seqTranscriptExpect_one π E
    rw [hFlat π E (fun _ _ => 1)] at hOne
    calc
      ∑ a : Fin (H + 1) → Fin kA, ∑ y : Fin (H + 1) → Fin kY,
          π.prefixWeight a (outcomePrefix y) * E.prob a y
          = ∑ a : Fin (H + 1) → Fin kA, ∑ y : Fin (H + 1) → Fin kY,
              π.pathWeight a y * E.prob a y * 1 := by
            refine Finset.sum_congr rfl (fun a _ => Finset.sum_congr rfl (fun y _ => ?_))
            rw [seqPolicy_pathWeight_eq_prefixWeight π a y, mul_one]
      _ = 1 := hOne

/-- **Phase VII Theorem (`sequential_transcript_tv_probability_bound`, R05):**
    Probabilistic corollary reserved strictly for chronological sequential inputs
    `π : SeqPolicy kA kY (H + 1)` and `P, Q : SeqEnv kA kY (H + 1)`:
    both induced transcript laws `inducedTranscriptLaw π.toCausalPolicy P.prob e` and
    `inducedTranscriptLaw π.toCausalPolicy Q.prob e` are verified nonnegative unit-mass
    probability distributions whose exact total variation distance satisfies
    `tvDist ≤ amplificationFactor hkY π.toCausalPolicy * δStar ≤ min(kA, kY)^H * δStar`. -/
theorem sequential_transcript_tv_probability_bound {kA kY H n : Nat}
    (hkY : 0 < kY)
    (π : SeqPolicy kA kY (H + 1))
    (P Q : SeqEnv kA kY (H + 1))
    (e : ((Fin (H + 1) → Fin kA) × (Fin (H + 1) → Fin kY)) ≃ Fin n)
    (δStar : Rat) (hDeltaNonneg : 0 ≤ δStar)
    (hDelta : ∀ a, openLoopTV P.prob Q.prob a ≤ δStar) :
    (∀ i : Fin n, 0 ≤ inducedTranscriptLaw π.toCausalPolicy P.prob e i) ∧
    (∑ i : Fin n, inducedTranscriptLaw π.toCausalPolicy P.prob e i = 1) ∧
    (∀ i : Fin n, 0 ≤ inducedTranscriptLaw π.toCausalPolicy Q.prob e i) ∧
    (∑ i : Fin n, inducedTranscriptLaw π.toCausalPolicy Q.prob e i = 1) ∧
    tvDist (inducedTranscriptLaw π.toCausalPolicy P.prob e)
           (inducedTranscriptLaw π.toCausalPolicy Q.prob e) ≤
      amplificationFactor hkY π.toCausalPolicy * δStar ∧
    tvDist (inducedTranscriptLaw π.toCausalPolicy P.prob e)
           (inducedTranscriptLaw π.toCausalPolicy Q.prob e) ≤
      (min (kA : Rat) (kY : Rat)) ^ H * δStar := by
  have hP := sequential_transcript_flattening_and_unit_mass.2 π P
  have hQ := sequential_transcript_flattening_and_unit_mass.2 π Q
  have hSumP : ∑ i : Fin n, inducedTranscriptLaw π.toCausalPolicy P.prob e i = 1 := by
    rw [← Fintype.sum_equiv e
          (fun p => π.prefixWeight p.1 (outcomePrefix p.2) * P.prob p.1 p.2)
          (fun i => inducedTranscriptLaw π.toCausalPolicy P.prob e i)
          (fun p => by simp [inducedTranscriptLaw, SeqPolicy.toCausalPolicy])]
    rw [Fintype.sum_prod_type]
    exact hP.2.1
  have hSumQ : ∑ i : Fin n, inducedTranscriptLaw π.toCausalPolicy Q.prob e i = 1 := by
    rw [← Fintype.sum_equiv e
          (fun p => π.prefixWeight p.1 (outcomePrefix p.2) * Q.prob p.1 p.2)
          (fun i => inducedTranscriptLaw π.toCausalPolicy Q.prob e i)
          (fun p => by simp [inducedTranscriptLaw, SeqPolicy.toCausalPolicy])]
    rw [Fintype.sum_prod_type]
    exact hQ.2.1
  have hTV1 :
      tvDist (inducedTranscriptLaw π.toCausalPolicy P.prob e)
             (inducedTranscriptLaw π.toCausalPolicy Q.prob e) ≤
        amplificationFactor hkY π.toCausalPolicy * δStar := by
    rw [inducedTranscriptLaw_tv]
    exact (adaptive_transcript_tv_bound hkY π.toCausalPolicy P.prob Q.prob δStar hDelta).2
  have hTV2 :
      tvDist (inducedTranscriptLaw π.toCausalPolicy P.prob e)
             (inducedTranscriptLaw π.toCausalPolicy Q.prob e) ≤
        (min (kA : Rat) (kY : Rat)) ^ H * δStar :=
    le_trans hTV1 (mul_le_mul_of_nonneg_right (adaptive_amplification_factor_bounds hkY _).2 hDeltaNonneg)
  refine ⟨fun i => hP.1 _ _, hSumP, fun i => hQ.1 _ _, hSumQ, hTV1, hTV2⟩

private def lawfulCopyPolicy : SeqPolicy 2 2 2 :=
  SeqPolicy.cons
    (fun a₀ => if a₀ = 0 then 1 else 0)
    (fun a₀ => by fin_cases a₀ <;> norm_num)
    (by decide +kernel)
    (fun _ y₀ =>
      SeqPolicy.cons
        (fun a₁ => if a₁ = y₀ then 1 else 0)
        (fun a₁ => by fin_cases a₁ <;> fin_cases y₀ <;> norm_num)
        (by fin_cases y₀ <;> decide +kernel)
        (fun _ _ => SeqPolicy.nil))

private def lawfulEchoEnv : SeqEnv 2 2 2 :=
  SeqEnv.cons
    (fun a₀ y₀ => if y₀ = a₀ then 1 else 0)
    (fun a₀ y₀ => by fin_cases a₀ <;> fin_cases y₀ <;> norm_num)
    (fun a₀ => by fin_cases a₀ <;> decide +kernel)
    (fun _ _ =>
      SeqEnv.cons
        (fun _ y₁ => if y₁ = 0 then 1 else 0)
        (fun _ y₁ => by fin_cases y₁ <;> norm_num)
        (fun _ => by decide +kernel)
        (fun _ _ => SeqEnv.nil))

private def anticipatoryEnvEcho (a y : TwoBitPath) : ℚ :=
  if y 0 = a 1 ∧ y 1 = 0 then 1 else 0

private def anticipatoryEnvAnti (a y : TwoBitPath) : ℚ :=
  if y 0 = 1 - a 1 ∧ y 1 = 0 then 1 else 0

/-- **Phase VII Theorem (`anticipatory_policy_and_env_dual_obstruction`, R05):**
    Proves that chronological causality is strictly required on BOTH sides of the interaction:
    (1) *Anticipatory policy rejected:* `anticipatoryPolicyWitness` satisfies all four `CausalPolicy`
        axioms yet produces mass `2` against `lawfulEchoEnv.prob`, so NO `SeqPolicy 2 2 2` can
        implement its weight array;
    (2) *Anticipatory environments rejected (ChatGPT R05 two-sided witness):* paired with the
        lawful sequential policy `lawfulCopyPolicy` (`a₀ = 0, a₁ = y₀`), the row-normalized
        anticipatory environments `(y₀, y₁) = (a₁, 0)` and `(y₀, y₁) = (1 - a₁, 0)` (each summing
        to `1` on every action string `a`) yield joint masses `2` and `0` respectively, proving
        that NEITHER can arise from ANY chronological `SeqEnv 2 2 2`. -/
theorem anticipatory_policy_and_env_dual_obstruction :
    (¬ ∃ π : SeqPolicy 2 2 2, ∀ a yPref, π.prefixWeight a yPref = anticipatoryPolicyWitness.w a yPref) ∧
    (∀ a : TwoBitPath, ∑ y : TwoBitPath, anticipatoryEnvEcho a y = 1) ∧
    (∀ a : TwoBitPath, ∑ y : TwoBitPath, anticipatoryEnvAnti a y = 1) ∧
    (∑ a : TwoBitPath, ∑ y : TwoBitPath,
      lawfulCopyPolicy.prefixWeight a (outcomePrefix y) * anticipatoryEnvEcho a y = 2) ∧
    (∑ a : TwoBitPath, ∑ y : TwoBitPath,
      lawfulCopyPolicy.prefixWeight a (outcomePrefix y) * anticipatoryEnvAnti a y = 0) ∧
    (¬ ∃ E : SeqEnv 2 2 2, ∀ a y, E.prob a y = anticipatoryEnvEcho a y) ∧
    (¬ ∃ E : SeqEnv 2 2 2, ∀ a y, E.prob a y = anticipatoryEnvAnti a y) := by
  have hLawfulEchoEq : ∀ a y : TwoBitPath, lawfulEchoEnv.prob a y = echoEnvironment a y := by
    intro a y
    change (if y 0 = a 0 then (1 : ℚ) else 0) * ((if y 1 = 0 then (1 : ℚ) else 0) * 1) =
      if y 0 = a 0 ∧ y 1 = 0 then 1 else 0
    generalize a 0 = x
    generalize y 0 = u
    generalize y 1 = v
    fin_cases x <;> fin_cases u <;> fin_cases v <;> decide +kernel
  have hNoPol : ¬ ∃ π : SeqPolicy 2 2 2, ∀ a yPref,
      π.prefixWeight a yPref = anticipatoryPolicyWitness.w a yPref := by
    rintro ⟨π, hπ⟩
    have hMass1 := (sequential_transcript_flattening_and_unit_mass.2 π lawfulEchoEnv).2.1
    have hMass2 := anticipatory_causalPolicy_mass_two_counterexample.2
    have hSame :
        (∑ a : TwoBitPath, ∑ y : TwoBitPath,
          π.prefixWeight a (outcomePrefix y) * lawfulEchoEnv.prob a y) =
        (∑ a : TwoBitPath, ∑ y : TwoBitPath,
          anticipatoryPolicyWitness.w a (outcomePrefix y) * echoEnvironment a y) := by
      refine Finset.sum_congr rfl (fun a _ => Finset.sum_congr rfl (fun y _ => ?_))
      rw [hπ a (outcomePrefix y), hLawfulEchoEq a y]
    rw [hMass1, hMass2] at hSame
    norm_num at hSame
  have hEchoRow : ∀ a : TwoBitPath, ∑ y : TwoBitPath, anticipatoryEnvEcho a y = 1 := by
    intro a
    unfold anticipatoryEnvEcho
    generalize a 1 = i
    fin_cases i <;> decide +kernel
  have hAntiRow : ∀ a : TwoBitPath, ∑ y : TwoBitPath, anticipatoryEnvAnti a y = 1 := by
    intro a
    unfold anticipatoryEnvAnti
    generalize a 1 = i
    fin_cases i <;> decide +kernel
  have hMassEcho :
      (∑ a : TwoBitPath, ∑ y : TwoBitPath,
        lawfulCopyPolicy.prefixWeight a (outcomePrefix y) * anticipatoryEnvEcho a y) = 2 := by
    decide +kernel
  have hMassAnti :
      (∑ a : TwoBitPath, ∑ y : TwoBitPath,
        lawfulCopyPolicy.prefixWeight a (outcomePrefix y) * anticipatoryEnvAnti a y) = 0 := by
    decide +kernel
  have hNoEnvEcho : ¬ ∃ E : SeqEnv 2 2 2, ∀ a y, E.prob a y = anticipatoryEnvEcho a y := by
    rintro ⟨E, hE⟩
    have hMass1 := (sequential_transcript_flattening_and_unit_mass.2 lawfulCopyPolicy E).2.1
    have hSame :
        (∑ a : TwoBitPath, ∑ y : TwoBitPath,
          lawfulCopyPolicy.prefixWeight a (outcomePrefix y) * E.prob a y) = 2 := by
      rw [← hMassEcho]
      refine Finset.sum_congr rfl (fun a _ => Finset.sum_congr rfl (fun y _ => ?_))
      rw [hE a y]
    rw [hMass1] at hSame
    norm_num at hSame
  have hNoEnvAnti : ¬ ∃ E : SeqEnv 2 2 2, ∀ a y, E.prob a y = anticipatoryEnvAnti a y := by
    rintro ⟨E, hE⟩
    have hMass1 := (sequential_transcript_flattening_and_unit_mass.2 lawfulCopyPolicy E).2.1
    have hSame :
        (∑ a : TwoBitPath, ∑ y : TwoBitPath,
          lawfulCopyPolicy.prefixWeight a (outcomePrefix y) * E.prob a y) = 0 := by
      rw [← hMassAnti]
      refine Finset.sum_congr rfl (fun a _ => Finset.sum_congr rfl (fun y _ => ?_))
      rw [hE a y]
    rw [hMass1] at hSame
    norm_num at hSame
  exact ⟨hNoPol, hEchoRow, hAntiRow, hMassEcho, hMassAnti, hNoEnvEcho, hNoEnvAnti⟩

end PhaseVIISequentialTranscript

end Noetarium.Semantics.AIScienceVerification

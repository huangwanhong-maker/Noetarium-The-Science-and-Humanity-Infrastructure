import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.BigOperators.Ring.Finset
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Data.Fin.Basic
import Mathlib.Data.Fintype.Prod
import Mathlib.Data.Rat.Defs
import Mathlib.Basic.Real.Basic
import Mathlib.Analysis.Real.Sqrt
import Mathlib.Tactic

/-!
# Noetarium.Social.CoemergentEvaluation

Faithful (`F2`) algebraic, dynamical, information-theoretic, and sequential-testing
formalization for Wave 4 Paper P12 (*Environment-as-Evaluator: Endogenous Versus
Trans-Boundary Co-Emergent Evaluation in Open Scientific Ecologies*; ADR 0237):

1. **Scoped Endogenous Closure Obstruction (`Prop 8` Zero-Channel DPI) and Pure-Math
   Carve-Out:**
   Over finite discrete probability distributions `p, q : Fin m → ℚ` and stochastic Markov
   kernels `K : Fin m → Fin n → ℚ`, proves probability preservation
   (`pushforward_isProbDist`), exact discrete total-variation data-processing inequality
   (`tv_data_processing_inequality`), complete blindness of zero-external-channel
   endogenous evaluators (`endogenous_zero_channel_blind`), the exact `1/2` Bayes error
   floor for randomized tests under zero external coupling
   (`endogenous_zero_channel_power_bound`), and an explicit pure-mathematics syntactic
   proof-checker carve-out proving internal decidable separation without any external world
   channel (`closed_math_internal_decidable_carveout`).
2. **Exact Bistable Consensus-Audit Threshold for Quadratic Majority (`q_c = 3 - 2√2`):**
   For `Φ_q(z) = (1 - q) * z² / (z² + (1 - z)²) + q` on `[0, 1]`, proves exact rational
   factorization (`quadMap_diff_factor`), exact discriminant sign equivalence
   (`quadCriticalQ_bounds_and_discriminant`), unique global truth fixed point `z = 1` with
   strict upward drift above `q_c = 3 - 2√2`
   (`quadMap_above_critical_unique_truth_fixed_point`), two interior fixed points
   `0 < z₋ < z₊ < 1/2` below `q_c` (`quadMap_below_critical_two_interior_fixed_points`),
   and monotonicity plus eternal basin trapping proving initial-condition dependence below
   `q_c` (`quadMap_monotone_and_basin_trapping`).
3. **Exact Bistable Consensus-Audit Threshold for Cubic Smoothstep (`q_c = 1/9`):**
   For `Ψ_q(z) = (1 - q) * z² (3 - 2z) + q`, proves exact factorization
   (`cubicMap_diff_factor`), unique truth fixed point above `q_c = 1/9`
   (`cubicMap_above_critical_unique_truth_fixed_point`), two interior fixed points
   `0 < z₋ < 1/4 < z₊ < 1/2` below `1/9`
   (`cubicMap_below_critical_two_interior_fixed_points`), monotonicity and eternal basin
   trapping (`cubicMap_monotone_and_basin_trapping`), and strict separation of critical
   thresholds across response laws (`response_law_threshold_separation`).
4. **Time-Uniform Supermartingale, Discrete Ville's Inequality, and Revisable-Standard
   Hellinger Bounds (`g_t`):**
   Proves discrete optional stopping for nonnegative supermartingales
   (`optional_stopping_supermartingale_discrete`), discrete Ville's maximal inequality
   (`ville_maximal_inequality_discrete`), the Hellinger affinity bound `H(P, Q) ≤ 1`
   (`hellinger_affinity_le_one`), time-uniform Type-I error control `≤ α` for adaptive
   Hellinger martingales under `F_{t-1}`-predictable revisable evaluation standards `g_t`
   (`revisable_standard_hellinger_ville_bound`), and the unrestricted-novelty obstruction
   showing that admitting all point-mass null laws forces every e-variable to satisfy
   `f ≤ 1` (`unrestricted_novelty_point_mass_forces_trivial_evalue`).
5. **Universal Hill-`p` Consensus Ceiling and Asymmetric Confirmation-Bias Divergence:**
   Generalizes `F₂` to `F_{p, β}(z) = z^p / (z^p + β (1 - z)^p)` (`p ≥ 1, β > 0`),
   proving well-posedness and compatibility (`hillBias_denom_pos_and_unit_endpoints`),
   strict monotonicity of `F_{p, β}` and `requiredAuditQ` in both `p` and `β`
   (`hillBias_strict_monotonicity_in_p_and_beta`), exact symmetric Hill-`3` threshold
   `q_c = 1/4` at `z_fold = 1/3` plus strict Hill-`4` lift witness
   (`hillCubic_exact_critical_threshold_one_quarter`), the exact symmetric hyper-conformity
   ceiling `sup_p q_c^{(p,1)} = 1/2` (`hillSymmetric_half_ceiling_and_approach`), and the
   exact asymmetric confirmation-bias threshold `q_c^{(2, β)} = (√(β + 1) - 1)/(√(β + 1) + 1)`
   diverging to `1` as `β → ∞` (`asymmetricBias_quad_exact_critical_threshold`).
6. **Performative Prediction Stability Versus Optimality and RRM Contraction/Oscillation:**
   Formalizes decoupled vs. true performative risk (`DPR(θ, φ)` vs. `PR(θ)`), proving exact
   closed-form separation between performatively stable equilibria `θ_PS` and performatively
   optimal solutions `θ_PO` (`performative_stability_vs_optimality_gap`) alongside exact
   geometric RRM contraction convergence for `|ε| L / γ < 1` and an explicit alternating
   unbounded oscillation witness for `|ε| L / γ > 1`
   (`performative_rrm_contraction_and_oscillation_witness`).
7. **FCA Galois Polarity, Dynamic Chu-Space Duality, and Multi-Layer Pipeline DPI:**
   Proves the antitone Galois adjunction and closure idempotence of artifact-evaluator
   incidence spaces (`fca_galois_polarity_and_closure_idempotence`), exact concept-lattice
   invariance under redundant internal probe conjunctions versus strict refinement under a
   single discriminating external empirical probe
   (`fca_external_probe_strict_refinement_and_internal_invariance`), and arbitrary finite-depth
   Markov pipeline post-processing invariance under zero external channel
   (`zero_channel_pipeline_postprocessing_invariance`).
-/

namespace Noetarium.Social.CoemergentEvaluation

open scoped BigOperators

/-! ## 1. Scoped Endogenous Closure Obstruction (`Prop 8` Zero-Channel DPI) & Carve-Out -/

/-- A finite discrete probability distribution on `Fin n` over `ℚ`. -/
def IsProbDist {n : Nat} (p : Fin n → ℚ) : Prop :=
  (∀ i : Fin n, 0 ≤ p i) ∧ (∑ i : Fin n, p i = 1)

/-- A finite Markov kernel `K : Fin m → Fin n → ℚ` whose rows are probability distributions. -/
def IsMarkovKernel {m n : Nat} (K : Fin m → Fin n → ℚ) : Prop :=
  ∀ i : Fin m, IsProbDist (K i)

/-- Pushforward distribution `(p K)(j) = ∑_i p(i) K(i, j)`. -/
def pushforward {m n : Nat} (K : Fin m → Fin n → ℚ) (p : Fin m → ℚ) : Fin n → ℚ :=
  fun j => ∑ i : Fin m, p i * K i j

/-- Discrete total variation distance `TV(p, q) = (1/2) ∑_i |p(i) - q(i)|`. -/
def tvDist {n : Nat} (p q : Fin n → ℚ) : ℚ :=
  (1 / 2) * ∑ i : Fin n, |p i - q i|

/-- **Theorem 1 (Pushforward Preserves Probability Distributions):** Applying any finite
    Markov kernel `K` to a valid distribution `p` yields a valid distribution `pushforward K p`. -/
theorem pushforward_isProbDist {m n : Nat} (K : Fin m → Fin n → ℚ) (p : Fin m → ℚ)
    (hK : IsMarkovKernel K) (hp : IsProbDist p) :
    IsProbDist (pushforward K p) := by
  constructor
  · intro j
    unfold pushforward
    exact Finset.sum_nonneg fun i _ => mul_nonneg (hp.1 i) ((hK i).1 j)
  · unfold pushforward
    rw [Finset.sum_comm]
    calc
      ∑ i : Fin m, ∑ j : Fin n, p i * K i j
          = ∑ i : Fin m, p i * ∑ j : Fin n, K i j := by
              refine Finset.sum_congr rfl fun i _ => ?_
              rw [← Finset.mul_sum]
      _ = ∑ i : Fin m, p i * 1 := by
              refine Finset.sum_congr rfl fun i _ => ?_
              rw [(hK i).2]
      _ = ∑ i : Fin m, p i := by simp
      _ = 1 := hp.2

/-- **Theorem 2 (Exact Discrete TV Data-Processing Inequality):** Post-processing any two
    distributions `p, q` through a Markov kernel `K` cannot increase total variation distance. -/
theorem tv_data_processing_inequality {m n : Nat} (K : Fin m → Fin n → ℚ)
    (p q : Fin m → ℚ) (hK : IsMarkovKernel K) :
    tvDist (pushforward K p) (pushforward K q) ≤ tvDist p q := by
  unfold tvDist pushforward
  have hsum :
      ∑ j : Fin n, |∑ i : Fin m, p i * K i j - ∑ i : Fin m, q i * K i j|
        ≤ ∑ i : Fin m, |p i - q i| := by
    calc
      ∑ j : Fin n, |∑ i : Fin m, p i * K i j - ∑ i : Fin m, q i * K i j|
          = ∑ j : Fin n, |∑ i : Fin m, (p i - q i) * K i j| := by
              refine Finset.sum_congr rfl fun j _ => ?_
              rw [← Finset.sum_sub_distrib]
              congr 1
              refine Finset.sum_congr rfl fun i _ => ?_
              ring
      _ ≤ ∑ j : Fin n, ∑ i : Fin m, |(p i - q i) * K i j| := by
              exact Finset.sum_le_sum fun j _ => Finset.abs_sum_le_sum_abs _ _
      _ = ∑ j : Fin n, ∑ i : Fin m, |p i - q i| * K i j := by
              refine Finset.sum_congr rfl fun j _ => Finset.sum_congr rfl fun i _ => ?_
              rw [abs_mul, abs_of_nonneg ((hK i).1 j)]
      _ = ∑ i : Fin m, ∑ j : Fin n, |p i - q i| * K i j := Finset.sum_comm
      _ = ∑ i : Fin m, |p i - q i| * ∑ j : Fin n, K i j := by
              refine Finset.sum_congr rfl fun i _ => (Finset.mul_sum _ _ _).symm
      _ = ∑ i : Fin m, |p i - q i| := by
              refine Finset.sum_congr rfl fun i _ => ?_
              rw [(hK i).2, mul_one]
  linarith

/-- **Theorem 3 (`Prop 8` Zero-Channel Endogenous Closure Blindness):** If an endogenous
    evaluator depends exclusively on internal state with zero external-world mutual coupling
    (`∀ w₁ w₂, obs w₁ = obs w₂` and `∀ w₁ w₂, K w₁ = K w₂`), then its output distributions
    under any two external world states `w₁, w₂` are identically equal with zero TV distance. -/
theorem endogenous_zero_channel_blind {W : Type} {m n : Nat}
    (obs : W → Fin m → ℚ) (K : W → Fin m → Fin n → ℚ)
    (hObs : ∀ w₁ w₂ : W, obs w₁ = obs w₂)
    (hK : ∀ w₁ w₂ : W, K w₁ = K w₂)
    (w₁ w₂ : W) :
    pushforward (K w₁) (obs w₁) = pushforward (K w₂) (obs w₂) ∧
      tvDist (pushforward (K w₁) (obs w₁)) (pushforward (K w₂) (obs w₂)) = 0 := by
  have heq : pushforward (K w₁) (obs w₁) = pushforward (K w₂) (obs w₂) := by
    rw [hObs w₁ w₂, hK w₁ w₂]
  refine ⟨heq, ?_⟩
  rw [heq]
  unfold tvDist
  simp

/-- **Theorem 4 (`Prop 8` Exact `1/2` Bayes Error Floor Under Zero External Channel):**
    For any randomized decision rule `δ : Fin n → ℚ` applied to the output of a zero-channel
    endogenous evaluator, the sum of false-positive error under `w₁` and false-negative error
    under `w₂` equals `1`, forcing an exact `1/2` average error floor regardless of internal
    complexity. -/
theorem endogenous_zero_channel_power_bound {W : Type} {m n : Nat}
    (obs : W → Fin m → ℚ) (K : W → Fin m → Fin n → ℚ)
    (hObs : ∀ w₁ w₂ : W, obs w₁ = obs w₂)
    (hK : ∀ w₁ w₂ : W, K w₁ = K w₂)
    (hDist : ∀ w, IsProbDist (pushforward (K w) (obs w)))
    (δ : Fin n → ℚ) (w₁ w₂ : W) :
    (∑ j : Fin n, pushforward (K w₁) (obs w₁) j * δ j) +
      (∑ j : Fin n, pushforward (K w₂) (obs w₂) j * (1 - δ j)) = 1 := by
  have heq : pushforward (K w₁) (obs w₁) = pushforward (K w₂) (obs w₂) :=
    (endogenous_zero_channel_blind obs K hObs hK w₁ w₂).1
  rw [← heq, ← Finset.sum_add_distrib]
  have hterm :
      ∀ j : Fin n,
        pushforward (K w₁) (obs w₁) j * δ j +
          pushforward (K w₁) (obs w₁) j * (1 - δ j) =
        pushforward (K w₁) (obs w₁) j := by
    intro j
    ring
  simp_rw [hterm]
  exact (hDist w₁).2

/-- Closed formal arithmetic expressions for the pure-mathematics carve-out theorem. -/
inductive ClosedExpr where
  | lit : Nat → ClosedExpr
  | add : ClosedExpr → ClosedExpr → ClosedExpr
  deriving DecidableEq, Repr

/-- Purely internal syntactic evaluation of a closed expression. -/
def ClosedExpr.eval : ClosedExpr → Nat
  | .lit n => n
  | .add a b => a.eval + b.eval

/-- Closed equality claim `lhs = rhs` in a pure formal system. -/
structure ClosedEqClaim where
  lhs : ClosedExpr
  rhs : ClosedExpr
  deriving DecidableEq, Repr

/-- Purely internal syntactic validity predicate (independent of any external world state). -/
def ClosedEqClaim.Valid (c : ClosedEqClaim) : Prop :=
  c.lhs.eval = c.rhs.eval

/-- World-independent internal decision kernel outputting a 2-point distribution on `Fin 2`
    (`0` = reject, `1` = accept). -/
def internalProofChecker {W : Type} (_w : W) (c : ClosedEqClaim) : Fin 2 → ℚ :=
  if c.lhs.eval == c.rhs.eval then ![0, 1] else ![1, 0]

/-- **Theorem 5 (Pure-Math Arithmetic Carve-Out Specialization):**
    Concrete closed-arithmetic specialization of `closed_decidable_predicate_zero_drift_carveout`
    below: a closed formal arithmetic checker is strictly world-independent
    (`∀ w₁ w₂, checker w₁ = checker w₂`, zero cross-world TV drift), sound and complete for
    validity, and separates valid from invalid claims with claim-level `TV = 1`. -/
theorem closed_math_internal_decidable_carveout {W : Type} (w₁ w₂ : W) :
    (∀ c : ClosedEqClaim, internalProofChecker w₁ c = internalProofChecker w₂ c) ∧
    (∀ c : ClosedEqClaim,
      (internalProofChecker w₁ c 1 = 1 ↔ c.Valid) ∧
      (internalProofChecker w₁ c 0 = 1 ↔ ¬ c.Valid)) ∧
    (∃ cValid cInvalid : ClosedEqClaim,
      cValid.Valid ∧ ¬ cInvalid.Valid ∧
      tvDist (internalProofChecker w₁ cValid) (internalProofChecker w₁ cInvalid) = 1) := by
  refine ⟨fun _ => rfl, ?_, ?_⟩
  · intro c
    unfold internalProofChecker ClosedEqClaim.Valid
    by_cases h : c.lhs.eval = c.rhs.eval
    · simp [h]
    · simp [h]
  · refine ⟨⟨.add (.lit 2) (.lit 2), .lit 4⟩, ⟨.add (.lit 2) (.lit 2), .lit 5⟩, ?_, ?_, ?_⟩
    · rfl
    · unfold ClosedEqClaim.Valid ClosedExpr.eval
      decide
    · unfold tvDist internalProofChecker
      norm_num [Fin.sum_univ_two, ClosedExpr.eval]

/-- World-independent internal decision kernel for ANY decidable predicate `P : α → Prop`,
    outputting a deterministic distribution on `Fin 2` (`0` = reject, `1` = accept). -/
def decidableInternalChecker {W α : Type*} (P : α → Prop) [DecidablePred P]
    (_w : W) (x : α) : Fin 2 → ℚ :=
  if decide (P x) then ![0, 1] else ![1, 0]

/-- World-independent Boolean internal checker for ANY decidable predicate `P : α → Prop`. -/
def decidableCheckerBool {W α : Type*} (P : α → Prop) [DecidablePred P]
    (_w : W) (x : α) : Bool :=
  decide (P x)

/-- Ground-truth Boolean indicator of a closed decidable predicate `P : α → Prop`
    (independent of any external world state `w : W`). -/
def decidableTruthBool {α : Type*} (P : α → Prop) [DecidablePred P] (x : α) : Bool :=
  decide (P x)

/-- **Phase VI Strengthening (`closed_decidable_predicate_zero_drift_carveout`):**
    Generalizes the closed-mathematics / fixed-rule-game carve-out (fixing Report A, P12-6)
    from sums of naturals to ANY type `α`, ANY world-state type `W`, and ANY decidable
    predicate `P : α → Prop` (`[DecidablePred P]`):
    (1) *Zero cross-world drift:* for fixed `x : α`, the checker is invariant across worlds
        `w₁, w₂ : W` with cross-world `tvDist = 0` (consistent with the zero-channel DPI);
    (2) *Exact zero external mismatch:* `∀ w x, decidableCheckerBool P w x = decidableTruthBool P x`
        and both the Boolean and distributional outputs reflect `P x` iff;
    (3) *Exact claim-level separation:* between any valid `x₁` (`P x₁`) and invalid `x₂`
        (`¬ P x₂`) in the same world `w`, claim-level `tvDist = 1` (explicitly distinguishing
        within-world claim separation from cross-world distinguishability). -/
theorem closed_decidable_predicate_zero_drift_carveout {W α : Type*}
    (P : α → Prop) [DecidablePred P] :
    (∀ (w₁ w₂ : W) (x : α),
      decidableInternalChecker P w₁ x = decidableInternalChecker P w₂ x ∧
      tvDist (decidableInternalChecker P w₁ x) (decidableInternalChecker P w₂ x) = 0) ∧
    (∀ (w : W) (x : α),
      decidableCheckerBool P w x = decidableTruthBool P x ∧
      (decidableCheckerBool P w x = true ↔ P x) ∧
      (decidableInternalChecker P w x 1 = 1 ↔ P x) ∧
      (decidableInternalChecker P w x 0 = 1 ↔ ¬ P x)) ∧
    (∀ (w : W) (x₁ x₂ : α), P x₁ → ¬ P x₂ →
      tvDist (decidableInternalChecker P w x₁) (decidableInternalChecker P w x₂) = 1) := by
  refine ⟨?_, ?_, ?_⟩
  · intro w₁ w₂ x
    refine ⟨rfl, ?_⟩
    unfold tvDist decidableInternalChecker
    simp
  · intro w x
    refine ⟨rfl, decide_eq_true_iff, ?_, ?_⟩
    · unfold decidableInternalChecker
      by_cases h : P x
      · simp [h]
      · simp [h]
    · unfold decidableInternalChecker
      by_cases h : P x
      · simp [h]
      · simp [h]
  · intro w x₁ x₂ h1 h2
    unfold tvDist decidableInternalChecker
    simp [h1, h2, Fin.sum_univ_two]
    norm_num

/-! ## 2. Bistable Consensus-Audit Threshold: Quadratic Majority (`q_c = 3 - 2√2`) -/

/-- Quadratic majority social aggregation law `F₂(z) = z² / (z² + (1 - z)²)`. -/
noncomputable def quadMajority (z : ℝ) : ℝ :=
  z ^ 2 / (z ^ 2 + (1 - z) ^ 2)

/-- Consensus-audit update map `Φ_q(z) = (1 - q) F₂(z) + q` (truth = `1`, outside check `q`). -/
noncomputable def quadMap (q z : ℝ) : ℝ :=
  (1 - q) * quadMajority z + q

/-- Exact critical outside-check threshold `q_c = 3 - 2√2 ≈ 0.171572875` for `F₂`. -/
noncomputable def quadCriticalQ : ℝ :=
  3 - 2 * Real.sqrt 2

/-- Lower interior fixed point (false-consensus attractor) of `Φ_q` for `0 < q < 3 - 2√2`. -/
noncomputable def quadZMinus (q : ℝ) : ℝ :=
  ((1 + q) - Real.sqrt (q ^ 2 - 6 * q + 1)) / 4

/-- Upper interior fixed point (unstable separatrix) of `Φ_q` for `0 < q < 3 - 2√2`. -/
noncomputable def quadZPlus (q : ℝ) : ℝ :=
  ((1 + q) + Real.sqrt (q ^ 2 - 6 * q + 1)) / 4

/-- **Theorem 6 (Positive Denominator & Truth Fixed Point of `Φ_q`):**
    The quadratic majority denominator satisfies `z² + (1 - z)² ≥ 1/2 > 0` for all `z : ℝ`,
    and full truth `z = 1` is always a fixed point of `Φ_q`. -/
theorem quadMap_denom_pos_and_one_fixed (q z : ℝ) :
    0 < z ^ 2 + (1 - z) ^ 2 ∧ quadMap q 1 = 1 := by
  constructor
  · nlinarith [sq_nonneg (2 * z - 1)]
  · unfold quadMap quadMajority
    norm_num

/-- **Theorem 7 (Exact Fixed-Point Factorization for Quadratic Majority):**
    For all `q, z : ℝ`,
    `Φ_q(z) - z = (1 - z) * (2 z² - (1 + q) z + q) / (z² + (1 - z)²)`. -/
theorem quadMap_diff_factor (q z : ℝ) :
    quadMap q z - z =
      (1 - z) * (2 * z ^ 2 - (1 + q) * z + q) / (z ^ 2 + (1 - z) ^ 2) := by
  have hden : z ^ 2 + (1 - z) ^ 2 ≠ 0 := ne_of_gt (quadMap_denom_pos_and_one_fixed q z).1
  unfold quadMap quadMajority
  field_simp [hden]
  ring

/-- **Theorem 8 (Exact Critical Constant `q_c = 3 - 2√2` and Discriminant Sign):**
    `0 < quadCriticalQ < 1`, and for all `q ∈ [0, 1]`, the quadratic discriminant
    `Δ₂(q) = q² - 6q + 1` is strictly negative iff `q > 3 - 2√2` and strictly positive
    iff `q < 3 - 2√2`. -/
theorem quadCriticalQ_bounds_and_discriminant (q : ℝ) (_hq0 : 0 ≤ q) (hq1 : q ≤ 1) :
    (0 < quadCriticalQ ∧ quadCriticalQ < 1) ∧
    (q ^ 2 - 6 * q + 1 < 0 ↔ quadCriticalQ < q) ∧
    (0 < q ^ 2 - 6 * q + 1 ↔ q < quadCriticalQ) := by
  have hsq : Real.sqrt 2 ^ 2 = 2 := Real.sq_sqrt (by norm_num)
  have hs_pos : 0 < Real.sqrt 2 := Real.sqrt_pos.mpr (by norm_num)
  have hs_lo : (1 : ℝ) < Real.sqrt 2 := by nlinarith
  have hs_hi : Real.sqrt 2 < (3 / 2 : ℝ) := by nlinarith
  have hfac : q ^ 2 - 6 * q + 1 = (q - quadCriticalQ) * (q - (3 + 2 * Real.sqrt 2)) := by
    unfold quadCriticalQ
    nlinarith [hsq]
  have hother : q - (3 + 2 * Real.sqrt 2) < 0 := by linarith
  refine ⟨⟨?_, ?_⟩, ?_, ?_⟩
  · unfold quadCriticalQ; linarith
  · unfold quadCriticalQ; linarith
  · rw [hfac]
    constructor
    · intro hneg
      by_contra hle
      push Not at hle
      have : 0 ≤ (q - quadCriticalQ) * (q - (3 + 2 * Real.sqrt 2)) :=
        mul_nonneg_of_nonpos_of_nonpos (by linarith) (le_of_lt hother)
      linarith
    · intro hgt
      exact mul_neg_of_pos_of_neg (by linarith) hother
  · rw [hfac]
    constructor
    · intro hpos
      by_contra hge
      push Not at hge
      have : (q - quadCriticalQ) * (q - (3 + 2 * Real.sqrt 2)) ≤ 0 :=
        mul_nonpos_of_nonneg_of_nonpos (by linarith) (le_of_lt hother)
      linarith
    · intro hlt
      exact mul_pos_of_neg_of_neg (by linarith) hother

/-- **Theorem 9 (Global Recovery Above `q_c = 3 - 2√2`):**
    Whenever `3 - 2√2 < q ≤ 1`, every state `z ∈ [0, 1)` experiences strict upward drift
    `Φ_q(z) > z`, and truth `z = 1` is the unique fixed point on `[0, 1]`. -/
theorem quadMap_above_critical_unique_truth_fixed_point (q : ℝ)
    (hqlo : quadCriticalQ < q) (hqhi : q ≤ 1) :
    (∀ z : ℝ, 0 ≤ z → z < 1 → z < quadMap q z) ∧
    (∀ z : ℝ, 0 ≤ z → z ≤ 1 → (quadMap q z = z ↔ z = 1)) := by
  have hq0 : 0 ≤ q := by
    have hb := (quadCriticalQ_bounds_and_discriminant 0 (le_refl 0) (by norm_num)).1.1
    linarith
  have hdisc : q ^ 2 - 6 * q + 1 < 0 :=
    ((quadCriticalQ_bounds_and_discriminant q hq0 hqhi).2.1).mpr hqlo
  have hquad_pos : ∀ z : ℝ, 0 < 2 * z ^ 2 - (1 + q) * z + q := by
    intro z
    have hcomp :
        8 * (2 * z ^ 2 - (1 + q) * z + q) = (4 * z - (1 + q)) ^ 2 - (q ^ 2 - 6 * q + 1) := by
      ring
    nlinarith [sq_nonneg (4 * z - (1 + q))]
  have hdrift : ∀ z : ℝ, 0 ≤ z → z < 1 → z < quadMap q z := by
    intro z _ hz1
    have hdiff := quadMap_diff_factor q z
    have hden : 0 < z ^ 2 + (1 - z) ^ 2 := (quadMap_denom_pos_and_one_fixed q z).1
    have hnum : 0 < (1 - z) * (2 * z ^ 2 - (1 + q) * z + q) :=
      mul_pos (by linarith) (hquad_pos z)
    have hpos : 0 < quadMap q z - z := by
      rw [hdiff]
      exact div_pos hnum hden
    linarith
  refine ⟨hdrift, ?_⟩
  intro z hz0 hz1
  constructor
  · intro hfix
    by_contra hne
    have hlt : z < 1 := lt_of_le_of_ne hz1 hne
    have hup := hdrift z hz0 hlt
    linarith
  · intro h1
    rw [h1]
    exact (quadMap_denom_pos_and_one_fixed q 1).2

/-- **Theorem 10 (Bistability & Dual Interior Fixed Points Below `q_c = 3 - 2√2`):**
    Whenever `0 < q < 3 - 2√2`, `Φ_q` admits two distinct interior fixed points
    `0 < quadZMinus q < quadZPlus q < 1/2`, with downward drift back to `quadZMinus q` on
    `(quadZMinus q, quadZPlus q)` and upward drift toward truth `1` on `(quadZPlus q, 1)`. -/
theorem quadMap_below_critical_two_interior_fixed_points (q : ℝ)
    (hq0 : 0 < q) (hqhi : q < quadCriticalQ) :
    (0 < quadZMinus q ∧ quadZMinus q < quadZPlus q ∧ quadZPlus q < 1 / 2) ∧
    (quadMap q (quadZMinus q) = quadZMinus q ∧ quadMap q (quadZPlus q) = quadZPlus q) ∧
    (∀ z : ℝ, quadZMinus q < z → z < quadZPlus q → quadMap q z < z) ∧
    (∀ z : ℝ, quadZPlus q < z → z < 1 → z < quadMap q z) := by
  have hqc1 : quadCriticalQ < 1 :=
    (quadCriticalQ_bounds_and_discriminant 0 (le_refl 0) (by norm_num)).1.2
  have hq1 : q ≤ 1 := le_of_lt (lt_trans hqhi hqc1)
  have hdisc : 0 < q ^ 2 - 6 * q + 1 :=
    ((quadCriticalQ_bounds_and_discriminant q (le_of_lt hq0) hq1).2.2).mpr hqhi
  set s := Real.sqrt (q ^ 2 - 6 * q + 1)
  have hs_pos : 0 < s := Real.sqrt_pos.mpr hdisc
  have hs_sq : s ^ 2 = q ^ 2 - 6 * q + 1 := Real.sq_sqrt (le_of_lt hdisc)
  have hs_lt_sub : s < 1 - q := by
    have h1 : s ^ 2 < (1 - q) ^ 2 := by nlinarith [hs_sq]
    nlinarith [hs_pos]
  have hs_lt_add : s < 1 + q := by linarith
  have hfact_poly :
      ∀ z : ℝ, 2 * z ^ 2 - (1 + q) * z + q = 2 * (z - quadZMinus q) * (z - quadZPlus q) := by
    intro z
    unfold quadZMinus quadZPlus
    change 2 * z ^ 2 - (1 + q) * z + q = 2 * (z - ((1 + q) - s) / 4) * (z - ((1 + q) + s) / 4)
    nlinarith [hs_sq]
  refine ⟨⟨?_, ?_, ?_⟩, ⟨?_, ?_⟩, ?_, ?_⟩
  · unfold quadZMinus; change 0 < ((1 + q) - s) / 4; linarith
  · unfold quadZMinus quadZPlus; change ((1 + q) - s) / 4 < ((1 + q) + s) / 4; linarith
  · unfold quadZPlus; change ((1 + q) + s) / 4 < 1 / 2; linarith
  · have hdiff := quadMap_diff_factor q (quadZMinus q)
    rw [hfact_poly] at hdiff
    simp at hdiff
    linarith
  · have hdiff := quadMap_diff_factor q (quadZPlus q)
    rw [hfact_poly] at hdiff
    simp at hdiff
    linarith
  · intro z hzlo hzhi
    have hdiff := quadMap_diff_factor q z
    rw [hfact_poly] at hdiff
    have hz1 : z < 1 := by
      have : quadZPlus q < 1 / 2 := by unfold quadZPlus; change ((1 + q) + s) / 4 < 1 / 2; linarith
      linarith
    have hden : 0 < z ^ 2 + (1 - z) ^ 2 := (quadMap_denom_pos_and_one_fixed q z).1
    have hpoly_neg : 2 * (z - quadZMinus q) * (z - quadZPlus q) < 0 := by
      have h1 : 0 < 2 * (z - quadZMinus q) := by linarith
      have h2 : z - quadZPlus q < 0 := by linarith
      exact mul_neg_of_pos_of_neg h1 h2
    have hnum_neg : (1 - z) * (2 * (z - quadZMinus q) * (z - quadZPlus q)) < 0 :=
      mul_neg_of_pos_of_neg (by linarith) hpoly_neg
    have hlt : quadMap q z - z < 0 := by
      rw [hdiff]
      exact div_neg_of_neg_of_pos hnum_neg hden
    linarith
  · intro z hzlo hz1
    have hdiff := quadMap_diff_factor q z
    rw [hfact_poly] at hdiff
    have hden : 0 < z ^ 2 + (1 - z) ^ 2 := (quadMap_denom_pos_and_one_fixed q z).1
    have hz_gt_minus : quadZMinus q < z := by
      have : quadZMinus q < quadZPlus q := by
        unfold quadZMinus quadZPlus; change ((1 + q) - s) / 4 < ((1 + q) + s) / 4; linarith
      linarith
    have hpoly_pos : 0 < 2 * (z - quadZMinus q) * (z - quadZPlus q) :=
      mul_pos (by linarith) (by linarith)
    have hnum_pos : 0 < (1 - z) * (2 * (z - quadZMinus q) * (z - quadZPlus q)) :=
      mul_pos (by linarith) hpoly_pos
    have hgt : 0 < quadMap q z - z := by
      rw [hdiff]
      exact div_pos hnum_pos hden
    linarith

/-- Helper: strict monotonicity of `F₂` on `[0, 1]`. -/
private lemma quadMajority_strictMono_on_unit {z₁ z₂ : ℝ}
    (h0 : 0 ≤ z₁) (hlt : z₁ < z₂) (h1 : z₂ ≤ 1) :
    quadMajority z₁ < quadMajority z₂ := by
  have hd1 : 0 < z₁ ^ 2 + (1 - z₁) ^ 2 := (quadMap_denom_pos_and_one_fixed 0 z₁).1
  have hd2 : 0 < z₂ ^ 2 + (1 - z₂) ^ 2 := (quadMap_denom_pos_and_one_fixed 0 z₂).1
  unfold quadMajority
  rw [div_lt_div_iff₀ hd1 hd2]
  have hfac :
      z₂ ^ 2 * (z₁ ^ 2 + (1 - z₁) ^ 2) - z₁ ^ 2 * (z₂ ^ 2 + (1 - z₂) ^ 2) =
        (z₂ - z₁) * (z₂ + z₁ - 2 * z₁ * z₂) := by
    ring
  have hpos_factor : 0 < z₂ + z₁ - 2 * z₁ * z₂ := by
    have hrewrite : z₂ + z₁ - 2 * z₁ * z₂ = z₁ * (1 - z₂) + z₂ * (1 - z₁) := by ring
    rw [hrewrite]
    have hterm1 : 0 ≤ z₁ * (1 - z₂) := mul_nonneg h0 (by linarith)
    have hterm2 : 0 < z₂ * (1 - z₁) := mul_pos (by linarith) (by linarith)
    linarith
  have hprod : 0 < (z₂ - z₁) * (z₂ + z₁ - 2 * z₁ * z₂) := mul_pos (by linarith) hpos_factor
  linarith

/-- Helper: `Φ_q` maps `[0, 1]` into `[0, 1]`. -/
private lemma quadMap_mem_unit {q z : ℝ} (hq0 : 0 ≤ q) (hq1 : q ≤ 1)
    (_hz0 : 0 ≤ z) (_hz1 : z ≤ 1) :
    0 ≤ quadMap q z ∧ quadMap q z ≤ 1 := by
  have hden : 0 < z ^ 2 + (1 - z) ^ 2 := (quadMap_denom_pos_and_one_fixed q z).1
  have hF0 : 0 ≤ quadMajority z := div_nonneg (sq_nonneg z) (le_of_lt hden)
  have hF1 : quadMajority z ≤ 1 := by
    unfold quadMajority
    rw [div_le_one hden]
    nlinarith [sq_nonneg (1 - z)]
  unfold quadMap
  constructor <;> nlinarith

/-- **Theorem 11 (Monotonicity & Eternal Basin Trapping Below `q_c = 3 - 2√2`):**
    For `q ∈ [0, 1]`, `Φ_q` is monotone nondecreasing on `[0, 1]`. Below `q_c = 3 - 2√2`,
    trajectories exhibit strict initial-condition dependence: every iterate starting below
    the separatrix `z₀ ∈ [0, quadZPlus q)` stays strictly below `quadZPlus q` forever
    (trapped in the false-consensus basin), whereas every iterate starting above
    `z₀ ∈ (quadZPlus q, 1]` stays strictly above `quadZPlus q` forever. -/
theorem quadMap_monotone_and_basin_trapping (q : ℝ) (hq0 : 0 < q) (hqhi : q < quadCriticalQ) :
    (∀ z₁ z₂ : ℝ, 0 ≤ z₁ → z₁ ≤ z₂ → z₂ ≤ 1 → quadMap q z₁ ≤ quadMap q z₂) ∧
    (∀ z₀ : ℝ, 0 ≤ z₀ → z₀ < quadZPlus q → ∀ n : Nat, (quadMap q)^[n] z₀ < quadZPlus q) ∧
    (∀ z₀ : ℝ, quadZPlus q < z₀ → z₀ ≤ 1 → ∀ n : Nat, quadZPlus q < (quadMap q)^[n] z₀) := by
  have hqc1 : quadCriticalQ < 1 :=
    (quadCriticalQ_bounds_and_discriminant 0 (le_refl 0) (by norm_num)).1.2
  have hq1 : q < 1 := lt_trans hqhi hqc1
  have hbelow := quadMap_below_critical_two_interior_fixed_points q hq0 hqhi
  have hzP_pos : 0 < quadZPlus q := lt_trans hbelow.1.1 hbelow.1.2.1
  have hzP_lt1 : quadZPlus q < 1 := by linarith [hbelow.1.2.2]
  have hfixP : quadMap q (quadZPlus q) = quadZPlus q := hbelow.2.1.2
  have hstrict : ∀ z₁ z₂ : ℝ, 0 ≤ z₁ → z₁ < z₂ → z₂ ≤ 1 → quadMap q z₁ < quadMap q z₂ := by
    intro z₁ z₂ h0 hlt h1
    have hF := quadMajority_strictMono_on_unit h0 hlt h1
    unfold quadMap
    nlinarith
  have hmono : ∀ z₁ z₂ : ℝ, 0 ≤ z₁ → z₁ ≤ z₂ → z₂ ≤ 1 → quadMap q z₁ ≤ quadMap q z₂ := by
    intro z₁ z₂ h0 hle h1
    rcases eq_or_lt_of_le hle with rfl | hlt
    · exact le_refl _
    · exact le_of_lt (hstrict z₁ z₂ h0 hlt h1)
  refine ⟨hmono, ?_, ?_⟩
  · intro z₀ hz0 hlt n
    have hinv : ∀ k : Nat, 0 ≤ (quadMap q)^[k] z₀ ∧ (quadMap q)^[k] z₀ < quadZPlus q := by
      intro k
      induction k with
      | zero => exact ⟨hz0, hlt⟩
      | succ k ih =>
        rw [Function.iterate_succ_apply']
        have hmem := quadMap_mem_unit (le_of_lt hq0) (le_of_lt hq1) ih.1 (le_of_lt (lt_trans ih.2 hzP_lt1))
        refine ⟨hmem.1, ?_⟩
        calc
          quadMap q ((quadMap q)^[k] z₀) < quadMap q (quadZPlus q) :=
            hstrict _ _ ih.1 ih.2 (le_of_lt hzP_lt1)
          _ = quadZPlus q := hfixP
    exact (hinv n).2
  · intro z₀ hgt hz1 n
    have hinv : ∀ k : Nat, quadZPlus q < (quadMap q)^[k] z₀ ∧ (quadMap q)^[k] z₀ ≤ 1 := by
      intro k
      induction k with
      | zero => exact ⟨hgt, hz1⟩
      | succ k ih =>
        rw [Function.iterate_succ_apply']
        have hmem := quadMap_mem_unit (le_of_lt hq0) (le_of_lt hq1) (le_of_lt (lt_trans hzP_pos ih.1)) ih.2
        refine ⟨?_, hmem.2⟩
        calc
          quadZPlus q = quadMap q (quadZPlus q) := hfixP.symm
          _ < quadMap q ((quadMap q)^[k] z₀) :=
            hstrict _ _ (le_of_lt hzP_pos) ih.1 ih.2
    exact (hinv n).1

/-! ## 3. Bistable Consensus-Audit Threshold: Cubic Smoothstep (`q_c = 1/9`) -/

/-- Cubic smoothstep social aggregation law `F₃(z) = z² (3 - 2z)`. -/
def cubicMajority (z : ℝ) : ℝ :=
  z ^ 2 * (3 - 2 * z)

/-- Consensus-audit update map `Ψ_q(z) = (1 - q) F₃(z) + q`. -/
def cubicMap (q z : ℝ) : ℝ :=
  (1 - q) * cubicMajority z + q

/-- Exact critical outside-check threshold `q_c = 1/9` for `F₃`. -/
noncomputable def cubicCriticalQ : ℝ :=
  1 / 9

/-- Lower interior fixed point (false-consensus attractor) of `Ψ_q` for `0 < q < 1/9`. -/
noncomputable def cubicZMinus (q : ℝ) : ℝ :=
  ((1 - q) - Real.sqrt ((1 - q) * (1 - 9 * q))) / (4 * (1 - q))

/-- Upper interior fixed point (unstable separatrix) of `Ψ_q` for `0 < q < 1/9`. -/
noncomputable def cubicZPlus (q : ℝ) : ℝ :=
  ((1 - q) + Real.sqrt ((1 - q) * (1 - 9 * q))) / (4 * (1 - q))

/-- **Theorem 12 (Exact Fixed-Point Factorization for Cubic Smoothstep):**
    Full truth `z = 1` is always a fixed point of `Ψ_q`, and for all `q, z : ℝ`,
    `Ψ_q(z) - z = (1 - z) * (2 (1 - q) z² - (1 - q) z + q)`. -/
theorem cubicMap_diff_factor (q z : ℝ) :
    cubicMap q 1 = 1 ∧
    cubicMap q z - z = (1 - z) * (2 * (1 - q) * z ^ 2 - (1 - q) * z + q) := by
  unfold cubicMap cubicMajority
  constructor <;> ring

/-- **Theorem 13 (Global Recovery Above `q_c = 1/9` for Cubic Smoothstep):**
    Whenever `1/9 < q ≤ 1`, every state `z ∈ [0, 1)` satisfies `Ψ_q(z) > z`, and truth
    `z = 1` is the unique fixed point of `Ψ_q` on `[0, 1]`. -/
theorem cubicMap_above_critical_unique_truth_fixed_point (q : ℝ)
    (hqlo : cubicCriticalQ < q) (hqhi : q ≤ 1) :
    (∀ z : ℝ, 0 ≤ z → z < 1 → z < cubicMap q z) ∧
    (∀ z : ℝ, 0 ≤ z → z ≤ 1 → (cubicMap q z = z ↔ z = 1)) := by
  unfold cubicCriticalQ at hqlo
  have hpoly_pos : ∀ z : ℝ, 0 < 2 * (1 - q) * z ^ 2 - (1 - q) * z + q := by
    intro z
    rcases eq_or_lt_of_le hqhi with rfl | hqlt
    · norm_num
    · have h1q : 0 < 1 - q := by linarith
      have hcomp :
          8 * (1 - q) * (2 * (1 - q) * z ^ 2 - (1 - q) * z + q) =
            (4 * (1 - q) * z - (1 - q)) ^ 2 + (1 - q) * (9 * q - 1) := by
        ring
      have hpos_rhs : 0 < (4 * (1 - q) * z - (1 - q)) ^ 2 + (1 - q) * (9 * q - 1) := by
        have h1 : 0 ≤ (4 * (1 - q) * z - (1 - q)) ^ 2 := sq_nonneg _
        have h2 : 0 < (1 - q) * (9 * q - 1) := mul_pos h1q (by linarith)
        linarith
      nlinarith
  have hdrift : ∀ z : ℝ, 0 ≤ z → z < 1 → z < cubicMap q z := by
    intro z _ hz1
    have hdiff := (cubicMap_diff_factor q z).2
    have hpos : 0 < cubicMap q z - z := by
      rw [hdiff]
      exact mul_pos (by linarith) (hpoly_pos z)
    linarith
  refine ⟨hdrift, ?_⟩
  intro z hz0 hz1
  constructor
  · intro hfix
    by_contra hne
    have hlt : z < 1 := lt_of_le_of_ne hz1 hne
    have hup := hdrift z hz0 hlt
    linarith
  · intro h1
    rw [h1]
    exact (cubicMap_diff_factor q 1).1

/-- **Theorem 14 (Bistability & Dual Interior Fixed Points Below `q_c = 1/9`):**
    Whenever `0 < q < 1/9`, `Ψ_q` admits two distinct interior fixed points
    `0 < cubicZMinus q < 1/4 < cubicZPlus q < 1/2`, with downward drift on
    `(cubicZMinus q, cubicZPlus q)` and upward drift toward truth `1` on
    `(cubicZPlus q, 1)`. -/
theorem cubicMap_below_critical_two_interior_fixed_points (q : ℝ)
    (hq0 : 0 < q) (hqhi : q < cubicCriticalQ) :
    (0 < cubicZMinus q ∧ cubicZMinus q < 1 / 4 ∧ 1 / 4 < cubicZPlus q ∧ cubicZPlus q < 1 / 2) ∧
    (cubicMap q (cubicZMinus q) = cubicZMinus q ∧ cubicMap q (cubicZPlus q) = cubicZPlus q) ∧
    (∀ z : ℝ, cubicZMinus q < z → z < cubicZPlus q → cubicMap q z < z) ∧
    (∀ z : ℝ, cubicZPlus q < z → z < 1 → z < cubicMap q z) := by
  unfold cubicCriticalQ at hqhi
  have h1q : 0 < 1 - q := by linarith
  have hdisc : 0 < (1 - q) * (1 - 9 * q) := mul_pos h1q (by linarith)
  set s := Real.sqrt ((1 - q) * (1 - 9 * q))
  have hs_pos : 0 < s := Real.sqrt_pos.mpr hdisc
  have hs_sq : s ^ 2 = (1 - q) * (1 - 9 * q) := Real.sq_sqrt (le_of_lt hdisc)
  have hs_lt : s < 1 - q := by
    have h1 : s ^ 2 < (1 - q) ^ 2 := by nlinarith [hs_sq]
    nlinarith [hs_pos]
  have hden_pos : 0 < 4 * (1 - q) := by linarith
  have hfact_poly :
      ∀ z : ℝ,
        2 * (1 - q) * z ^ 2 - (1 - q) * z + q =
          2 * (1 - q) * (z - cubicZMinus q) * (z - cubicZPlus q) := by
    intro z
    unfold cubicZMinus cubicZPlus
    change 2 * (1 - q) * z ^ 2 - (1 - q) * z + q =
      2 * (1 - q) * (z - ((1 - q) - s) / (4 * (1 - q))) *
        (z - ((1 - q) + s) / (4 * (1 - q)))
    have hne : 1 - q ≠ 0 := ne_of_gt h1q
    field_simp [hne]
    nlinarith [hs_sq]
  have hbounds :
      0 < cubicZMinus q ∧ cubicZMinus q < 1 / 4 ∧ 1 / 4 < cubicZPlus q ∧ cubicZPlus q < 1 / 2 := by
    refine ⟨?_, ?_, ?_, ?_⟩
    · unfold cubicZMinus
      change 0 < ((1 - q) - s) / (4 * (1 - q))
      exact div_pos (by linarith) hden_pos
    · unfold cubicZMinus
      change ((1 - q) - s) / (4 * (1 - q)) < 1 / 4
      rw [div_lt_div_iff₀ hden_pos (by norm_num)]
      linarith
    · unfold cubicZPlus
      change 1 / 4 < ((1 - q) + s) / (4 * (1 - q))
      rw [div_lt_div_iff₀ (by norm_num) hden_pos]
      linarith
    · unfold cubicZPlus
      change ((1 - q) + s) / (4 * (1 - q)) < 1 / 2
      rw [div_lt_div_iff₀ hden_pos (by norm_num)]
      linarith
  refine ⟨hbounds, ⟨?_, ?_⟩, ?_, ?_⟩
  · have hdiff := (cubicMap_diff_factor q (cubicZMinus q)).2
    rw [hfact_poly] at hdiff
    simp at hdiff
    linarith
  · have hdiff := (cubicMap_diff_factor q (cubicZPlus q)).2
    rw [hfact_poly] at hdiff
    simp at hdiff
    linarith
  · intro z hzlo hzhi
    have hdiff := (cubicMap_diff_factor q z).2
    rw [hfact_poly] at hdiff
    have hz1 : z < 1 := by linarith [hbounds.2.2.2]
    have hpoly_neg : 2 * (1 - q) * (z - cubicZMinus q) * (z - cubicZPlus q) < 0 := by
      have h1 : 0 < 2 * (1 - q) * (z - cubicZMinus q) := mul_pos (by linarith) (by linarith)
      exact mul_neg_of_pos_of_neg h1 (by linarith)
    have hneg : cubicMap q z - z < 0 := by
      rw [hdiff]
      exact mul_neg_of_pos_of_neg (by linarith) hpoly_neg
    linarith
  · intro z hzlo hz1
    have hdiff := (cubicMap_diff_factor q z).2
    rw [hfact_poly] at hdiff
    have hz_gt_m : cubicZMinus q < z := by linarith [hbounds.2.1, hbounds.2.2.1]
    have hpoly_pos : 0 < 2 * (1 - q) * (z - cubicZMinus q) * (z - cubicZPlus q) :=
      mul_pos (mul_pos (by linarith) (by linarith)) (by linarith)
    have hpos : 0 < cubicMap q z - z := by
      rw [hdiff]
      exact mul_pos (by linarith) hpoly_pos
    linarith

/-- Helper: strict monotonicity of `F₃(z) = z² (3 - 2z)` on `[0, 1]`. -/
private lemma cubicMajority_strictMono_on_unit {z₁ z₂ : ℝ}
    (h0 : 0 ≤ z₁) (hlt : z₁ < z₂) (h1 : z₂ ≤ 1) :
    cubicMajority z₁ < cubicMajority z₂ := by
  unfold cubicMajority
  have hfac :
      z₂ ^ 2 * (3 - 2 * z₂) - z₁ ^ 2 * (3 - 2 * z₁) =
        (z₂ - z₁) * (3 * (z₂ + z₁) - 2 * (z₂ ^ 2 + z₂ * z₁ + z₁ ^ 2)) := by
    ring
  have hquad :
      3 * (z₂ + z₁) - 2 * (z₂ ^ 2 + z₂ * z₁ + z₁ ^ 2) =
        z₁ * (1 - z₁) + z₂ * (1 - z₂) + (z₁ + z₂) * (1 - z₂) +
          (z₁ + z₂) * (1 - z₁) + z₁ * (z₂ - z₁) + (z₂ - z₁) * (1 - z₂) + z₂ * z₁ -
          (z₁ * (z₂ - z₁) + (z₂ - z₁) * (1 - z₂) + z₂ * z₁) := by
    ring
  -- Cleaner direct positivity decomposition on 0 ≤ z₁ < z₂ ≤ 1:
  have hpos_mid : 0 < 3 * (z₂ + z₁) - 2 * (z₂ ^ 2 + z₂ * z₁ + z₁ ^ 2) := by
    have hdecomp :
        3 * (z₂ + z₁) - 2 * (z₂ ^ 2 + z₂ * z₁ + z₁ ^ 2) =
          2 * z₁ * (1 - z₁) + 2 * z₂ * (1 - z₂) + z₁ * (1 - z₂) + z₂ * (1 - z₁) := by
      ring
    rw [hdecomp]
    have t1 : 0 ≤ 2 * z₁ * (1 - z₁) := by nlinarith
    have t2 : 0 ≤ 2 * z₂ * (1 - z₂) := by nlinarith
    have t3 : 0 ≤ z₁ * (1 - z₂) := by nlinarith
    have t4 : 0 < z₂ * (1 - z₁) := mul_pos (by linarith) (by linarith)
    linarith
  have hprod : 0 < (z₂ - z₁) * (3 * (z₂ + z₁) - 2 * (z₂ ^ 2 + z₂ * z₁ + z₁ ^ 2)) :=
    mul_pos (by linarith) hpos_mid
  linarith

/-- Helper: `Ψ_q` maps `[0, 1]` into `[0, 1]`. -/
private lemma cubicMap_mem_unit {q z : ℝ} (hq0 : 0 ≤ q) (hq1 : q ≤ 1) (hz0 : 0 ≤ z) (hz1 : z ≤ 1) :
    0 ≤ cubicMap q z ∧ cubicMap q z ≤ 1 := by
  have hF0 : 0 ≤ cubicMajority z := by
    unfold cubicMajority
    nlinarith [sq_nonneg z]
  have hF1 : cubicMajority z ≤ 1 := by
    unfold cubicMajority
    have : 1 - z ^ 2 * (3 - 2 * z) = (1 - z) ^ 2 * (1 + 2 * z) := by ring
    nlinarith [sq_nonneg (1 - z)]
  unfold cubicMap
  constructor <;> nlinarith

/-- **Theorem 15 (Monotonicity & Eternal Basin Trapping Below `q_c = 1/9`):**
    For `0 < q < 1/9`, `Ψ_q` is monotone nondecreasing on `[0, 1]`, traps every iterate
    starting in `[0, cubicZPlus q)` strictly below `cubicZPlus q`, and keeps every iterate
    starting in `(cubicZPlus q, 1]` strictly above `cubicZPlus q`. -/
theorem cubicMap_monotone_and_basin_trapping (q : ℝ) (hq0 : 0 < q) (hqhi : q < cubicCriticalQ) :
    (∀ z₁ z₂ : ℝ, 0 ≤ z₁ → z₁ ≤ z₂ → z₂ ≤ 1 → cubicMap q z₁ ≤ cubicMap q z₂) ∧
    (∀ z₀ : ℝ, 0 ≤ z₀ → z₀ < cubicZPlus q → ∀ n : Nat, (cubicMap q)^[n] z₀ < cubicZPlus q) ∧
    (∀ z₀ : ℝ, cubicZPlus q < z₀ → z₀ ≤ 1 → ∀ n : Nat, cubicZPlus q < (cubicMap q)^[n] z₀) := by
  have hq1 : q < 1 := by unfold cubicCriticalQ at hqhi; linarith
  have hbelow := cubicMap_below_critical_two_interior_fixed_points q hq0 hqhi
  have hzP_pos : 0 < cubicZPlus q := by linarith [hbelow.1.2.2.1]
  have hzP_lt1 : cubicZPlus q < 1 := by linarith [hbelow.1.2.2.2]
  have hfixP : cubicMap q (cubicZPlus q) = cubicZPlus q := hbelow.2.1.2
  have hstrict : ∀ z₁ z₂ : ℝ, 0 ≤ z₁ → z₁ < z₂ → z₂ ≤ 1 → cubicMap q z₁ < cubicMap q z₂ := by
    intro z₁ z₂ h0 hlt h1
    have hF := cubicMajority_strictMono_on_unit h0 hlt h1
    unfold cubicMap
    nlinarith
  have hmono : ∀ z₁ z₂ : ℝ, 0 ≤ z₁ → z₁ ≤ z₂ → z₂ ≤ 1 → cubicMap q z₁ ≤ cubicMap q z₂ := by
    intro z₁ z₂ h0 hle h1
    rcases eq_or_lt_of_le hle with rfl | hlt
    · exact le_refl _
    · exact le_of_lt (hstrict z₁ z₂ h0 hlt h1)
  refine ⟨hmono, ?_, ?_⟩
  · intro z₀ hz0 hlt n
    have hinv : ∀ k : Nat, 0 ≤ (cubicMap q)^[k] z₀ ∧ (cubicMap q)^[k] z₀ < cubicZPlus q := by
      intro k
      induction k with
      | zero => exact ⟨hz0, hlt⟩
      | succ k ih =>
        rw [Function.iterate_succ_apply']
        have hmem := cubicMap_mem_unit (le_of_lt hq0) (le_of_lt hq1) ih.1 (le_of_lt (lt_trans ih.2 hzP_lt1))
        refine ⟨hmem.1, ?_⟩
        calc
          cubicMap q ((cubicMap q)^[k] z₀) < cubicMap q (cubicZPlus q) :=
            hstrict _ _ ih.1 ih.2 (le_of_lt hzP_lt1)
          _ = cubicZPlus q := hfixP
    exact (hinv n).2
  · intro z₀ hgt hz1 n
    have hinv : ∀ k : Nat, cubicZPlus q < (cubicMap q)^[k] z₀ ∧ (cubicMap q)^[k] z₀ ≤ 1 := by
      intro k
      induction k with
      | zero => exact ⟨hgt, hz1⟩
      | succ k ih =>
        rw [Function.iterate_succ_apply']
        have hmem := cubicMap_mem_unit (le_of_lt hq0) (le_of_lt hq1) (le_of_lt (lt_trans hzP_pos ih.1)) ih.2
        refine ⟨?_, hmem.2⟩
        calc
          cubicZPlus q = cubicMap q (cubicZPlus q) := hfixP.symm
          _ < cubicMap q ((cubicMap q)^[k] z₀) :=
            hstrict _ _ (le_of_lt hzP_pos) ih.1 ih.2
    exact (hinv n).1

/-- **Theorem 16 (Strict Model-Dependence of Critical Threshold `1/9 < 3 - 2√2`):**
    The critical outside-check rate depends strictly on the aggregation response law:
    `cubicCriticalQ < quadCriticalQ`, and at intermediate audit rate `q = 7/50 = 0.14`,
    `Ψ_q` recovers globally to truth while `Φ_q` remains bistable with a false-consensus
    attractor. -/
theorem response_law_threshold_separation :
    cubicCriticalQ < quadCriticalQ ∧
    (cubicCriticalQ < (7 / 50 : ℝ) ∧ (7 / 50 : ℝ) < quadCriticalQ) := by
  have hsq : Real.sqrt 2 ^ 2 = 2 := Real.sq_sqrt (by norm_num)
  have hs_pos : 0 < Real.sqrt 2 := Real.sqrt_pos.mpr (by norm_num)
  have hs_hi : Real.sqrt 2 < (143 / 100 : ℝ) := by nlinarith
  unfold cubicCriticalQ quadCriticalQ
  constructor
  · linarith
  · constructor <;> linarith

/-! ## 4. Discrete Ville's Maximal Inequality & Revisable-Standard Hellinger Bounds (`g_t`) -/

/-- **Theorem 17 (Discrete Optional Stopping for Nonnegative Supermartingales):**
    Over any finite probability space `(Ω, μ)`, if a bounded stopping time `τ ≤ T` and
    process `M` satisfy the continuation supermartingale inequality at every step `t < T`,
    then `E[M_τ] ≤ E[M_0]`. -/
theorem optional_stopping_supermartingale_discrete {Ω : Type} [Fintype Ω] [DecidableEq Ω]
    (μ : Ω → ℝ) (M : Nat → Ω → ℝ) (τ : Ω → Nat) (T : Nat)
    (hτ : ∀ ω, τ ω ≤ T)
    (hSuper : ∀ t : Nat, t < T →
      (∑ ω ∈ Finset.univ.filter (fun ω => t < τ ω), μ ω * M (t + 1) ω) ≤
      (∑ ω ∈ Finset.univ.filter (fun ω => t < τ ω), μ ω * M t ω)) :
    (∑ ω : Ω, μ ω * M (τ ω) ω) ≤ (∑ ω : Ω, μ ω * M 0 ω) := by
  have hstep : ∀ t : Nat, t < T →
      (∑ ω : Ω, μ ω * M (min (t + 1) (τ ω)) ω) ≤
      (∑ ω : Ω, μ ω * M (min t (τ ω)) ω) := by
    intro t ht
    have hdiff :
        (∑ ω : Ω, μ ω * M (min (t + 1) (τ ω)) ω) -
        (∑ ω : Ω, μ ω * M (min t (τ ω)) ω) =
        (∑ ω ∈ Finset.univ.filter (fun ω => t < τ ω), μ ω * M (t + 1) ω) -
        (∑ ω ∈ Finset.univ.filter (fun ω => t < τ ω), μ ω * M t ω) := by
      rw [← Finset.sum_sub_distrib, ← Finset.sum_sub_distrib]
      rw [← Finset.sum_filter_add_sum_filter_not Finset.univ (fun ω => t < τ ω)]
      have hzero :
          ∑ ω ∈ Finset.univ.filter (fun ω => ¬ t < τ ω),
            (μ ω * M (min (t + 1) (τ ω)) ω - μ ω * M (min t (τ ω)) ω) = 0 := by
        refine Finset.sum_eq_zero fun ω hω => ?_
        have hle : τ ω ≤ t := Nat.not_lt.mp (Finset.mem_filter.mp hω).2
        have hm1 : min (t + 1) (τ ω) = τ ω := min_eq_right (Nat.le_succ_of_le hle)
        have hm0 : min t (τ ω) = τ ω := min_eq_right hle
        rw [hm1, hm0, sub_self]
      rw [hzero, add_zero]
      refine Finset.sum_congr rfl fun ω hω => ?_
      have hlt : t < τ ω := (Finset.mem_filter.mp hω).2
      have hm1 : min (t + 1) (τ ω) = t + 1 := min_eq_left hlt
      have hm0 : min t (τ ω) = t := min_eq_left (Nat.le_of_lt hlt)
      rw [hm1, hm0]
    linarith [hSuper t ht]
  have hind : ∀ k : Nat, k ≤ T →
      (∑ ω : Ω, μ ω * M (min k (τ ω)) ω) ≤ (∑ ω : Ω, μ ω * M 0 ω) := by
    intro k hk
    induction k with
    | zero => simp
    | succ k ih =>
      exact le_trans (hstep k (Nat.lt_of_succ_le hk)) (ih (Nat.le_of_succ_le hk))
  have hfinal := hind T (le_refl T)
  have heq : (∑ ω : Ω, μ ω * M (min T (τ ω)) ω) = (∑ ω : Ω, μ ω * M (τ ω) ω) := by
    refine Finset.sum_congr rfl fun ω _ => ?_
    rw [min_eq_right (hτ ω)]
  linarith

/-- First-hitting time of threshold `c` up to horizon `T` (returns `T` if never hit). -/
noncomputable def firstHit {Ω : Type} (M : Nat → Ω → ℝ) (c : ℝ) : Nat → Ω → Nat
  | 0, _ => 0
  | k + 1, ω =>
      let prev := firstHit M c k ω
      if c ≤ M prev ω then prev else k + 1

private lemma firstHit_le {Ω : Type} (M : Nat → Ω → ℝ) (c : ℝ) (T : Nat) (ω : Ω) :
    firstHit M c T ω ≤ T := by
  induction T with
  | zero => exact le_refl 0
  | succ k ih =>
    unfold firstHit
    dsimp only
    split_ifs
    · exact Nat.le_succ_of_le ih
    · exact le_refl (k + 1)

private lemma firstHit_lt_iff_never_hit {Ω : Type} (M : Nat → Ω → ℝ) (c : ℝ)
    (T t : Nat) (ht : t < T) (ω : Ω) :
    (t < firstHit M c T ω) ↔ (∀ s : Nat, s ≤ t → M s ω < c) := by
  induction T with
  | zero => omega
  | succ k ih =>
    unfold firstHit
    dsimp only
    by_cases htk : t < k
    · have ih' := ih htk
      split_ifs with hhit
      · exact ih'
      · constructor
        · intro _ s hs
          by_contra hge
          push Not at hge
          have hnot : ¬ t < firstHit M c k ω := by
            rw [ih']
            push Not
            exact ⟨s, hs, hge⟩
          -- If some s ≤ t < k hit c, then by induction firstHit k ω hits c too!
          -- Wait: prove helper firstHit_hits_of_exists below!
          exfalso
          have hex : ∃ r ≤ k, c ≤ M r ω := ⟨s, by omega, hge⟩
          clear ih' hnot
          -- Prove by inner induction on k that ∃ r ≤ k, c ≤ M r ω → c ≤ M (firstHit M c k ω) ω
          have hcore : ∀ m : Nat, (∃ r ≤ m, c ≤ M r ω) → c ≤ M (firstHit M c m ω) ω := by
            intro m
            induction m with
            | zero =>
              rintro ⟨r, hr, hMr⟩
              have hr0 : r = 0 := Nat.le_zero.mp hr
              subst hr0
              exact hMr
            | succ m ihm =>
              rintro ⟨r, hr, hMr⟩
              unfold firstHit
              dsimp only
              split_ifs with hprev
              · exact hprev
              · rcases Nat.eq_or_lt_of_le hr with rfl | hlt
                · exact hMr
                · exact False.elim (hprev (ihm ⟨r, Nat.lt_succ_iff.mp hlt, hMr⟩))
          exact hhit (hcore k hex)
        · intro _; omega
    · have hteq : t = k := by omega
      subst hteq
      have hcore : ∀ m : Nat, (∃ r ≤ m, c ≤ M r ω) → c ≤ M (firstHit M c m ω) ω := by
        intro m
        induction m with
        | zero =>
          rintro ⟨r, hr, hMr⟩
          have hr0 : r = 0 := Nat.le_zero.mp hr
          subst hr0
          exact hMr
        | succ m ihm =>
          rintro ⟨r, hr, hMr⟩
          unfold firstHit
          dsimp only
          split_ifs with hprev
          · exact hprev
          · rcases Nat.eq_or_lt_of_le hr with rfl | hlt
            · exact hMr
            · exact False.elim (hprev (ihm ⟨r, Nat.lt_succ_iff.mp hlt, hMr⟩))
      split_ifs with hhit
      · constructor
        · intro hlt
          have hle := firstHit_le M c t ω
          omega
        · intro hall
          have hle := firstHit_le M c t ω
          have hlt := hall (firstHit M c t ω) hle
          linarith
      · constructor
        · intro _ s hs
          by_contra hge
          push Not at hge
          exact hhit (hcore t ⟨s, hs, hge⟩)
        · intro _; omega

private lemma firstHit_ge_of_exists {Ω : Type} (M : Nat → Ω → ℝ) (c : ℝ) (T : Nat) (ω : Ω)
    (hex : ∃ s ≤ T, c ≤ M s ω) : c ≤ M (firstHit M c T ω) ω := by
  induction T with
  | zero =>
    rcases hex with ⟨s, hs, hMs⟩
    have hs0 : s = 0 := Nat.le_zero.mp hs
    subst hs0
    exact hMs
  | succ k ih =>
    unfold firstHit
    dsimp only
    split_ifs with hprev
    · exact hprev
    · rcases hex with ⟨s, hs, hMs⟩
      rcases Nat.eq_or_lt_of_le hs with rfl | hlt
      · exact hMs
      · exact False.elim (hprev (ih ⟨s, Nat.lt_succ_iff.mp hlt, hMs⟩))

/-- **Theorem 18 (Discrete Ville's Maximal Inequality):**
    For any finite nonnegative measure `μ`, nonnegative adapted process `M`, horizon `T`,
    and threshold `c > 0`, if `M` satisfies the supermartingale continuation inequality on
    the `F_t`-measurable pre-crossing events `{ω | ∀ s ≤ t, M s ω < c}`, then
    `c * μ({ω | ∃ t ≤ T, M t ω ≥ c}) ≤ E[M_0]` (hence `P(max_{t ≤ T} M_t ≥ c) ≤ E[M_0] / c`). -/
theorem ville_maximal_inequality_discrete {Ω : Type} [Fintype Ω] [DecidableEq Ω]
    (μ : Ω → ℝ) (hμ : ∀ ω, 0 ≤ μ ω)
    (M : Nat → Ω → ℝ) (hM : ∀ t ω, 0 ≤ M t ω)
    (T : Nat) (c : ℝ) (hc : 0 < c)
    (hSuper : ∀ t : Nat, t < T →
      (∑ ω ∈ Finset.univ.filter (fun ω => ∀ s ≤ t, M s ω < c), μ ω * M (t + 1) ω) ≤
      (∑ ω ∈ Finset.univ.filter (fun ω => ∀ s ≤ t, M s ω < c), μ ω * M t ω)) :
    (∑ ω ∈ Finset.univ.filter (fun ω => ∃ t ≤ T, c ≤ M t ω), μ ω) ≤
      (∑ ω : Ω, μ ω * M 0 ω) / c := by
  classical
  have hSuperTau : ∀ t : Nat, t < T →
      (∑ ω ∈ Finset.univ.filter (fun ω => t < firstHit M c T ω), μ ω * M (t + 1) ω) ≤
      (∑ ω ∈ Finset.univ.filter (fun ω => t < firstHit M c T ω), μ ω * M t ω) := by
    intro t ht
    have hset :
        Finset.univ.filter (fun ω => t < firstHit M c T ω) =
        Finset.univ.filter (fun ω => ∀ s ≤ t, M s ω < c) := by
      ext ω
      simp [firstHit_lt_iff_never_hit M c T t ht ω]
    rw [hset]
    exact hSuper t ht
  have host :=
    optional_stopping_supermartingale_discrete μ M (firstHit M c T) T
      (firstHit_le M c T) hSuperTau
  have hmarkov :
      c * (∑ ω ∈ Finset.univ.filter (fun ω => ∃ t ≤ T, c ≤ M t ω), μ ω) ≤
        ∑ ω : Ω, μ ω * M (firstHit M c T ω) ω := by
    rw [Finset.mul_sum]
    calc
      ∑ ω ∈ Finset.univ.filter (fun ω => ∃ t ≤ T, c ≤ M t ω), c * μ ω
          ≤ ∑ ω ∈ Finset.univ.filter (fun ω => ∃ t ≤ T, c ≤ M t ω),
              μ ω * M (firstHit M c T ω) ω := by
            refine Finset.sum_le_sum fun ω hω => ?_
            have hge := firstHit_ge_of_exists M c T ω (Finset.mem_filter.mp hω).2
            nlinarith [hμ ω]
      _ ≤ ∑ ω : Ω, μ ω * M (firstHit M c T ω) ω := by
            refine Finset.sum_le_univ_sum_of_nonneg fun ω => ?_
            exact mul_nonneg (hμ ω) (hM _ ω)
  rw [le_div_iff₀ hc]
  linarith

/-- Hellinger step multiplier `√(q(x) / p(x))` (`0` when `p(x) = 0`). -/
noncomputable def hellingerFactor {k : Nat} (p q : Fin k → ℝ) (x : Fin k) : ℝ :=
  if p x = 0 then 0 else Real.sqrt (q x / p x)

/-- **Theorem 19 (Hellinger Affinity `H(P, Q) ≤ 1` and Valid E-Variable Factor):**
    For any two finite probability distributions `p, q : Fin k → ℝ`, the Hellinger affinity
    satisfies `∑ x, √(p x * q x) ≤ 1`, and the Hellinger likelihood-root multiplier
    `hellingerFactor p q` is nonnegative with `E_p[hellingerFactor p q] ≤ 1`. -/
theorem hellinger_affinity_le_one {k : Nat} (p q : Fin k → ℝ)
    (hp0 : ∀ x, 0 ≤ p x) (hp1 : ∑ x : Fin k, p x = 1)
    (hq0 : ∀ x, 0 ≤ q x) (hq1 : ∑ x : Fin k, q x = 1) :
    (∑ x : Fin k, Real.sqrt (p x * q x) ≤ 1) ∧
    (∀ x : Fin k, 0 ≤ hellingerFactor p q x) ∧
    (∑ x : Fin k, p x * hellingerFactor p q x ≤ 1) := by
  have hamgm : ∀ x : Fin k, Real.sqrt (p x * q x) ≤ (p x + q x) / 2 := by
    intro x
    have hnn : 0 ≤ p x * q x := mul_nonneg (hp0 x) (hq0 x)
    have hsq : Real.sqrt (p x * q x) ^ 2 = p x * q x := Real.sq_sqrt hnn
    have hsum_nn : 0 ≤ (p x + q x) / 2 := by linarith [hp0 x, hq0 x]
    have hdiff : ((p x + q x) / 2) ^ 2 - Real.sqrt (p x * q x) ^ 2 = ((p x - q x) / 2) ^ 2 := by
      rw [hsq]; ring
    nlinarith [sq_nonneg ((p x - q x) / 2), Real.sqrt_nonneg (p x * q x)]
  have hH : ∑ x : Fin k, Real.sqrt (p x * q x) ≤ 1 := by
    calc
      ∑ x : Fin k, Real.sqrt (p x * q x)
          ≤ ∑ x : Fin k, (p x + q x) / 2 := Finset.sum_le_sum fun x _ => hamgm x
      _ = (∑ x : Fin k, p x + ∑ x : Fin k, q x) / 2 := by
            rw [← Finset.sum_div, Finset.sum_add_distrib]
      _ = 1 := by rw [hp1, hq1]; norm_num
  refine ⟨hH, ?_, ?_⟩
  · intro x
    unfold hellingerFactor
    split_ifs
    · exact le_refl 0
    · exact Real.sqrt_nonneg _
  · have hle : ∀ x : Fin k, p x * hellingerFactor p q x ≤ Real.sqrt (p x * q x) := by
      intro x
      unfold hellingerFactor
      split_ifs with hpz
      · rw [hpz, zero_mul]
        exact Real.sqrt_nonneg _
      · have heq : p x * Real.sqrt (q x / p x) = Real.sqrt (p x * q x) := by
          calc
            p x * Real.sqrt (q x / p x)
                = Real.sqrt (p x ^ 2) * Real.sqrt (q x / p x) := by rw [Real.sqrt_sq (hp0 x)]
            _ = Real.sqrt (p x ^ 2 * (q x / p x)) :=
                  (Real.sqrt_mul (sq_nonneg (p x)) (q x / p x)).symm
            _ = Real.sqrt (p x * q x) := by
                  congr 1
                  field_simp [hpz]
        rw [heq]
    exact le_trans (Finset.sum_le_sum fun x _ => hle x) hH

/-- Finite trajectory history type `Hist k t` of length `t` over alphabet `Fin k`. -/
def Hist (k : Nat) : Nat → Type
  | 0 => Unit
  | t + 1 => Hist k t × Fin k

instance instFintypeHist (k : Nat) : ∀ t : Nat, Fintype (Hist k t)
  | 0 => inferInstanceAs (Fintype Unit)
  | t + 1 => @instFintypeProd (Hist k t) (Fin k) (instFintypeHist k t) inferInstance

/-- Joint path probability induced by a history-dependent revisable null standard `P`. -/
def pathProb {k : Nat} (P : ∀ t, Hist k t → Fin k → ℝ) : ∀ t, Hist k t → ℝ
  | 0, _ => 1
  | t + 1, (h, x) => pathProb P t h * P t h x

/-- Multiplicative wealth process under predictable step multipliers `f`. -/
def wealth {k : Nat} (f : ∀ t, Hist k t → Fin k → ℝ) : ∀ t, Hist k t → ℝ
  | 0, _ => 1
  | t + 1, (h, x) => wealth f t h * f t h x

/-- Frozen stopped wealth process that freezes once `c` is reached. -/
noncomputable def stoppedWealth {k : Nat} (f : ∀ t, Hist k t → Fin k → ℝ) (c : ℝ) :
    ∀ t, Hist k t → ℝ
  | 0, _ => 1
  | t + 1, (h, x) =>
      let prev := stoppedWealth f c t h
      if c ≤ prev then prev else prev * f t h x

/-- Predicate recording whether the wealth process crossed `c` at any prefix step `s ≤ t`. -/
def crossedThreshold {k : Nat} (f : ∀ t, Hist k t → Fin k → ℝ) (c : ℝ) :
    ∀ t, Hist k t → Prop
  | 0, _ => c ≤ 1
  | t + 1, (h, x) => crossedThreshold f c t h ∨ c ≤ wealth f (t + 1) (h, x)

private lemma pathProb_nonneg {k : Nat} (P : ∀ t, Hist k t → Fin k → ℝ)
    (hP0 : ∀ t h x, 0 ≤ P t h x) : ∀ t (h : Hist k t), 0 ≤ pathProb P t h
  | 0, _ => by unfold pathProb; norm_num
  | t + 1, (h, x) => mul_nonneg (pathProb_nonneg P hP0 t h) (hP0 t h x)

private lemma stoppedWealth_nonneg {k : Nat} (f : ∀ t, Hist k t → Fin k → ℝ) (c : ℝ)
    (hf0 : ∀ t h x, 0 ≤ f t h x) : ∀ t (h : Hist k t), 0 ≤ stoppedWealth f c t h
  | 0, _ => by simp only [stoppedWealth]; norm_num
  | t + 1, (h, x) => by
    simp only [stoppedWealth]
    split_ifs
    · exact stoppedWealth_nonneg f c hf0 t h
    · exact mul_nonneg (stoppedWealth_nonneg f c hf0 t h) (hf0 t h x)

private lemma stoppedWealth_eq_wealth_of_not_crossed {k : Nat}
    (f : ∀ t, Hist k t → Fin k → ℝ) (c : ℝ) :
    ∀ t (h : Hist k t), ¬ crossedThreshold f c t h → stoppedWealth f c t h = wealth f t h
  | 0, _, _ => rfl
  | t + 1, (h, x), hnc => by
    have hnc_prev : ¬ crossedThreshold f c t h := fun hc' => hnc (Or.inl hc')
    have hprev_eq := stoppedWealth_eq_wealth_of_not_crossed f c t h hnc_prev
    have hlt_prev : ¬ (c ≤ stoppedWealth f c t h) := by
      intro hge
      have hge_w : c ≤ wealth f t h := hprev_eq ▸ hge
      have hcross : ∀ s (u : Hist k s), c ≤ wealth f s u → crossedThreshold f c s u := by
        intro s u hcu
        cases s with
        | zero => exact hcu
        | succ s' => exact Or.inr hcu
      exact hnc_prev (hcross t h hge_w)
    simp only [stoppedWealth, wealth]
    split_ifs
    rw [hprev_eq]

private lemma stoppedWealth_ge_of_crossed {k : Nat}
    (f : ∀ t, Hist k t → Fin k → ℝ) (c : ℝ) :
    ∀ t (h : Hist k t), crossedThreshold f c t h → c ≤ stoppedWealth f c t h
  | 0, _, hc0 => hc0
  | t + 1, (h, x), hcr => by
    simp only [stoppedWealth]
    by_cases hprev_cr : crossedThreshold f c t h
    · have hge := stoppedWealth_ge_of_crossed f c t h hprev_cr
      split_ifs
      exact hge
    · rcases hcr with h1 | h2
      · exact False.elim (hprev_cr h1)
      · have hpeq := stoppedWealth_eq_wealth_of_not_crossed f c t h hprev_cr
        split_ifs with hge
        · exact hge
        · rw [hpeq]
          exact h2

private lemma expected_stoppedWealth_le_one {k : Nat}
    (P : ∀ t, Hist k t → Fin k → ℝ)
    (hP0 : ∀ t h x, 0 ≤ P t h x)
    (hP1 : ∀ t h, ∑ x : Fin k, P t h x = 1)
    (f : ∀ t, Hist k t → Fin k → ℝ)
    (hf0 : ∀ t h x, 0 ≤ f t h x)
    (hSuper : ∀ t h, ∑ x : Fin k, P t h x * f t h x ≤ 1) (c : ℝ) :
    ∀ T : Nat, ∑ h : Hist k T, pathProb P T h * stoppedWealth f c T h ≤ 1
  | 0 => by
    change ∑ _ : Unit, (1 : ℝ) * 1 ≤ 1
    simp
  | t + 1 => by
    have ih := expected_stoppedWealth_le_one P hP0 hP1 f hf0 hSuper c t
    change ∑ p : Hist k t × Fin k,
      (pathProb P t p.1 * P t p.1 p.2) * stoppedWealth f c (t + 1) p ≤ 1
    rw [Fintype.sum_prod_type]
    have hinner : ∀ h : Hist k t,
        ∑ x : Fin k, (pathProb P t h * P t h x) * stoppedWealth f c (t + 1) (h, x) ≤
          pathProb P t h * stoppedWealth f c t h := by
      intro h
      have hpp := pathProb_nonneg P hP0 t h
      have hsw := stoppedWealth_nonneg f c hf0 t h
      by_cases hge : c ≤ stoppedWealth f c t h
      · have hstep_eq : ∀ x : Fin k,
            stoppedWealth f c (t + 1) (h, x) = stoppedWealth f c t h := by
          intro x; simp only [stoppedWealth, hge, ↓reduceIte]
        simp_rw [hstep_eq]
        calc
          ∑ x : Fin k, (pathProb P t h * P t h x) * stoppedWealth f c t h
              = pathProb P t h * stoppedWealth f c t h * ∑ x : Fin k, P t h x := by
                  rw [Finset.mul_sum]
                  refine Finset.sum_congr rfl fun x _ => ?_
                  ring
          _ = pathProb P t h * stoppedWealth f c t h := by rw [hP1 t h, mul_one]
          _ ≤ pathProb P t h * stoppedWealth f c t h := le_refl _
      · have hstep_eq : ∀ x : Fin k,
            stoppedWealth f c (t + 1) (h, x) = stoppedWealth f c t h * f t h x := by
          intro x; simp only [stoppedWealth, hge, ↓reduceIte]
        simp_rw [hstep_eq]
        calc
          ∑ x : Fin k, (pathProb P t h * P t h x) * (stoppedWealth f c t h * f t h x)
              = pathProb P t h * stoppedWealth f c t h * ∑ x : Fin k, P t h x * f t h x := by
                  rw [Finset.mul_sum]
                  refine Finset.sum_congr rfl fun x _ => ?_
                  ring
          _ ≤ pathProb P t h * stoppedWealth f c t h * 1 :=
                mul_le_mul_of_nonneg_left (hSuper t h) (mul_nonneg hpp hsw)
          _ = pathProb P t h * stoppedWealth f c t h := mul_one _
    exact le_trans (Finset.sum_le_sum fun h _ => hinner h) ih

section RevisableHellinger
open Classical

/-- **Theorem 20 (Time-Uniform Hellinger Martingale Bound Under Revisable Standards `g_t`):**
    For any horizon `T`, any `F_{t-1}`-predictable revisable null evaluation standards
    `P t h` and predictable alternatives `Q t h`, the adaptive Hellinger wealth process
    `W_t = ∏_{s < t} √(Q_s(X_s) / P_s(X_s))` guarantees time-uniform Type-I false-alarm
    control `P(∃ s ≤ T, W_s ≥ 1 / α) ≤ α` for every `α > 0`. -/
theorem revisable_standard_hellinger_ville_bound {k : Nat} (T : Nat) (α : ℝ) (hα : 0 < α)
    (P Q : ∀ t, Hist k t → Fin k → ℝ)
    (hP0 : ∀ t h x, 0 ≤ P t h x)
    (hP1 : ∀ t h, ∑ x : Fin k, P t h x = 1)
    (hQ0 : ∀ t h x, 0 ≤ Q t h x)
    (hQ1 : ∀ t h, ∑ x : Fin k, Q t h x = 1) :
    let f : ∀ t, Hist k t → Fin k → ℝ := fun t h => hellingerFactor (P t h) (Q t h)
    (∑ h ∈ Finset.univ.filter (fun h : Hist k T => crossedThreshold f (1 / α) T h),
      pathProb P T h) ≤ α := by
  intro f
  have hf0 : ∀ t h x, 0 ≤ f t h x := fun t h x =>
    (hellinger_affinity_le_one (P t h) (Q t h) (hP0 t h) (hP1 t h) (hQ0 t h) (hQ1 t h)).2.1 x
  have hSuper : ∀ t h, ∑ x : Fin k, P t h x * f t h x ≤ 1 := fun t h =>
    (hellinger_affinity_le_one (P t h) (Q t h) (hP0 t h) (hP1 t h) (hQ0 t h) (hQ1 t h)).2.2
  have hexp := expected_stoppedWealth_le_one P hP0 hP1 f hf0 hSuper (1 / α) T
  have hmarkov :
      (1 / α) * (∑ h ∈ Finset.univ.filter (fun h : Hist k T => crossedThreshold f (1 / α) T h),
          pathProb P T h) ≤
        ∑ h : Hist k T, pathProb P T h * stoppedWealth f (1 / α) T h := by
    rw [Finset.mul_sum]
    calc
      ∑ h ∈ Finset.univ.filter (fun h : Hist k T => crossedThreshold f (1 / α) T h),
          (1 / α) * pathProb P T h
          ≤ ∑ h ∈ Finset.univ.filter (fun h : Hist k T => crossedThreshold f (1 / α) T h),
              pathProb P T h * stoppedWealth f (1 / α) T h := by
            refine Finset.sum_le_sum fun h hh => ?_
            have hge := stoppedWealth_ge_of_crossed f (1 / α) T h (Finset.mem_filter.mp hh).2
            nlinarith [pathProb_nonneg P hP0 T h]
      _ ≤ ∑ h : Hist k T, pathProb P T h * stoppedWealth f (1 / α) T h := by
            refine Finset.sum_le_univ_sum_of_nonneg fun h => ?_
            exact mul_nonneg (pathProb_nonneg P hP0 T h) (stoppedWealth_nonneg f (1 / α) hf0 T h)
  have hle1 :
      (1 / α) * (∑ h ∈ Finset.univ.filter (fun h : Hist k T => crossedThreshold f (1 / α) T h),
          pathProb P T h) ≤ 1 := le_trans hmarkov hexp
  have h1 : α * ((1 / α) *
      ∑ h ∈ Finset.univ.filter (fun h : Hist k T => crossedThreshold f (1 / α) T h),
        pathProb P T h) ≤ α * 1 :=
    mul_le_mul_of_nonneg_left hle1 (le_of_lt hα)
  have hne : α ≠ 0 := ne_of_gt hα
  have hsimp : α * (1 / α) = 1 := by field_simp [hne]
  have hcancel :
      α * ((1 / α) *
        ∑ h ∈ Finset.univ.filter (fun h : Hist k T => crossedThreshold f (1 / α) T h),
          pathProb P T h) =
      ∑ h ∈ Finset.univ.filter (fun h : Hist k T => crossedThreshold f (1 / α) T h),
        pathProb P T h := by
    rw [← mul_assoc, hsimp, one_mul]
  linarith

/-- Point-mass distribution `δ_{x₀}` concentrated on a single outcome `x₀ : Fin k`. -/
def pointMass {k : Nat} (x₀ : Fin k) : Fin k → ℝ :=
  fun x => if x = x₀ then 1 else 0

/-- **Theorem 21 (Price of Unrestricted Novelty: Point-Mass Collapse):**
    If an evaluation standard admits every point-mass law `δ_{x₀}` inside its null class,
    then any valid e-variable `f : Fin k → ℝ` (`∀ P ∈ Null, E_P[f] ≤ 1`) must satisfy
    `∀ x, f x ≤ 1`, leaving zero power to ever cross any alarm threshold `c > 1`. -/
theorem unrestricted_novelty_point_mass_forces_trivial_evalue {k : Nat}
    (f : Fin k → ℝ)
    (hValid : ∀ x₀ : Fin k, ∑ x : Fin k, pointMass x₀ x * f x ≤ 1) :
    ∀ x₀ : Fin k, f x₀ ≤ 1 := by
  intro x₀
  have h := hValid x₀
  unfold pointMass at h
  simp at h
  exact h

end RevisableHellinger

/-! ## 5. Universal Hill-`p` Consensus Ceiling & Asymmetric Confirmation-Bias Divergence -/

/-- Generalized Hill-`p` consensus response law with asymmetric legacy confirmation bias `β > 0`:
    `F_{p, β}(z) = z^p / (z^p + β (1 - z)^p)`. Setting `β = 1` recovers symmetric Hill-`p`;
    setting `p = 2, β = 1` recovers `quadMajority`. -/
noncomputable def hillBiasMajority (p : Nat) (β z : ℝ) : ℝ :=
  z ^ p / (z ^ p + β * (1 - z) ^ p)

/-- Generalized consensus-audit update map `Φ^{(p, β)}_q(z) = (1 - q) F_{p, β}(z) + q`. -/
noncomputable def hillBiasMap (p : Nat) (β q z : ℝ) : ℝ :=
  (1 - q) * hillBiasMajority p β z + q

/-- Exact local outside-check rate required to eliminate downward drift at state `z`:
    `requiredAuditQ p β z = (z - F_{p, β}(z)) / (1 - F_{p, β}(z))`. -/
noncomputable def requiredAuditQ (p : Nat) (β z : ℝ) : ℝ :=
  (z - hillBiasMajority p β z) / (1 - hillBiasMajority p β z)

/-- Exact closed-form critical outside-check threshold for asymmetric quadratic majority
    `F_{2, β}`: `q_c^{(2, β)} = (√(β + 1) - 1) / (√(β + 1) + 1)`. -/
noncomputable def asymQuadCriticalQ (β : ℝ) : ℝ :=
  (Real.sqrt (β + 1) - 1) / (Real.sqrt (β + 1) + 1)

/-- **Theorem 22 (Well-Posedness, Endpoints, and Compatibility of Hill-`p` Confirmation-Bias Maps):**
    For any conformity exponent `p ≥ 1`, legacy bias `β > 0`, outside-check rate `q ∈ [0, 1]`,
    and `z ∈ [0, 1]`, the denominator `z^p + β(1 - z)^p` is strictly positive,
    `F_{p,β}(0) = 0`, `F_{p,β}(1) = 1`, `Φ^{(p,β)}_q(1) = 1`, both `F_{p,β}(z)` and
    `Φ^{(p,β)}_q(z)` remain in `[0, 1]`, and `F_{2,1}(z) = F₂(z)`. -/
theorem hillBias_denom_pos_and_unit_endpoints (p : Nat) (hp : 1 ≤ p) (β q z : ℝ)
    (hβ : 0 < β) (hq0 : 0 ≤ q) (hq1 : q ≤ 1) (hz0 : 0 ≤ z) (hz1 : z ≤ 1) :
    0 < z ^ p + β * (1 - z) ^ p ∧
    hillBiasMajority p β 0 = 0 ∧
    hillBiasMajority p β 1 = 1 ∧
    hillBiasMap p β q 1 = 1 ∧
    (0 ≤ hillBiasMajority p β z ∧ hillBiasMajority p β z ≤ 1) ∧
    (0 ≤ hillBiasMap p β q z ∧ hillBiasMap p β q z ≤ 1) ∧
    hillBiasMajority 2 1 z = quadMajority z := by
  have hp0 : p ≠ 0 := by omega
  have hden : 0 < z ^ p + β * (1 - z) ^ p := by
    rcases eq_or_lt_of_le hz0 with rfl | hzpos
    · simp [zero_pow hp0, hβ]
    · have h1 : 0 < z ^ p := pow_pos hzpos p
      have h2 : 0 ≤ β * (1 - z) ^ p := mul_nonneg (le_of_lt hβ) (pow_nonneg (by linarith) p)
      linarith
  have hF0 : hillBiasMajority p β 0 = 0 := by
    unfold hillBiasMajority
    simp [zero_pow hp0]
  have hF1 : hillBiasMajority p β 1 = 1 := by
    unfold hillBiasMajority
    simp [zero_pow hp0]
  have hM1 : hillBiasMap p β q 1 = 1 := by
    unfold hillBiasMap
    rw [hF1]
    ring
  have hF_nonneg : 0 ≤ hillBiasMajority p β z := by
    unfold hillBiasMajority
    exact div_nonneg (pow_nonneg hz0 p) (le_of_lt hden)
  have hF_le1 : hillBiasMajority p β z ≤ 1 := by
    unfold hillBiasMajority
    rw [div_le_one hden]
    have h2 : 0 ≤ β * (1 - z) ^ p := mul_nonneg (le_of_lt hβ) (pow_nonneg (by linarith) p)
    linarith
  have hM_nonneg : 0 ≤ hillBiasMap p β q z := by
    unfold hillBiasMap
    nlinarith
  have hM_le1 : hillBiasMap p β q z ≤ 1 := by
    unfold hillBiasMap
    nlinarith
  have hcompat : hillBiasMajority 2 1 z = quadMajority z := by
    unfold hillBiasMajority quadMajority
    ring_nf
  exact ⟨hden, hF0, hF1, hM1, ⟨hF_nonneg, hF_le1⟩, ⟨hM_nonneg, hM_le1⟩, hcompat⟩

private lemma requiredAuditQ_eq_odds {p : Nat} (hp : 1 ≤ p) {β z : ℝ}
    (hβ : 0 < β) (hz0 : 0 < z) (hz1 : z < 1) :
    requiredAuditQ p β z = z * (1 - (z / (1 - z)) ^ (p - 1) / β) := by
  have h1z : 0 < 1 - z := by linarith
  have hden : 0 < z ^ p + β * (1 - z) ^ p :=
    (hillBias_denom_pos_and_unit_endpoints p hp β 0 z hβ (le_refl 0) (by norm_num)
      (le_of_lt hz0) (le_of_lt hz1)).1
  have h1F : 1 - hillBiasMajority p β z = β * (1 - z) ^ p / (z ^ p + β * (1 - z) ^ p) := by
    unfold hillBiasMajority
    have hdne : z ^ p + β * (1 - z) ^ p ≠ 0 := ne_of_gt hden
    field_simp [hdne]
    ring
  have hzF : z - hillBiasMajority p β z =
      (z * (β * (1 - z) ^ p) - z ^ p * (1 - z)) / (z ^ p + β * (1 - z) ^ p) := by
    unfold hillBiasMajority
    have hdne : z ^ p + β * (1 - z) ^ p ≠ 0 := ne_of_gt hden
    field_simp [hdne]
    ring
  have hpow_split_z : z ^ p = z * z ^ (p - 1) := by
    cases p with
    | zero => omega
    | succ k => simp [pow_succ']
  have hpow_split_1z : (1 - z) ^ p = (1 - z) * (1 - z) ^ (p - 1) := by
    cases p with
    | zero => omega
    | succ k => simp [pow_succ']
  have h1z_pow_ne : (1 - z) ^ (p - 1) ≠ 0 := ne_of_gt (pow_pos h1z (p - 1))
  have h1z_ne : 1 - z ≠ 0 := ne_of_gt h1z
  have hβ_ne : β ≠ 0 := ne_of_gt hβ
  have hdne : z ^ p + β * (1 - z) ^ p ≠ 0 := ne_of_gt hden
  unfold requiredAuditQ
  rw [hzF, h1F, div_div_div_cancel_right₀ hdne, div_pow, hpow_split_z, hpow_split_1z]
  field_simp [hβ_ne, h1z_ne, h1z_pow_ne]

private lemma hillBiasMap_le_iff_le_requiredAuditQ {p : Nat} (hp : 1 ≤ p) {β q z : ℝ}
    (hβ : 0 < β) (hz0 : 0 < z) (hz1 : z < 1) :
    (hillBiasMap p β q z ≤ z ↔ q ≤ requiredAuditQ p β z) ∧
    (z < hillBiasMap p β q z ↔ requiredAuditQ p β z < q) := by
  have h1z : 0 < 1 - z := by linarith
  have hden : 0 < z ^ p + β * (1 - z) ^ p :=
    (hillBias_denom_pos_and_unit_endpoints p hp β 0 z hβ (le_refl 0) (by norm_num)
      (le_of_lt hz0) (le_of_lt hz1)).1
  have h1F_pos : 0 < 1 - hillBiasMajority p β z := by
    unfold hillBiasMajority
    have : 1 - z ^ p / (z ^ p + β * (1 - z) ^ p) = β * (1 - z) ^ p / (z ^ p + β * (1 - z) ^ p) := by
      have hdne : z ^ p + β * (1 - z) ^ p ≠ 0 := ne_of_gt hden
      field_simp [hdne]; ring
    rw [this]
    exact div_pos (mul_pos hβ (pow_pos h1z p)) hden
  have hrewrite :
      hillBiasMap p β q z - z =
        (1 - hillBiasMajority p β z) * (q - requiredAuditQ p β z) := by
    unfold hillBiasMap requiredAuditQ
    have hne : 1 - hillBiasMajority p β z ≠ 0 := ne_of_gt h1F_pos
    field_simp [hne]
    ring
  constructor
  · constructor
    · intro hle
      have hprod : (1 - hillBiasMajority p β z) * (q - requiredAuditQ p β z) ≤ 0 := by linarith
      nlinarith
    · intro hle
      have hprod : (1 - hillBiasMajority p β z) * (q - requiredAuditQ p β z) ≤ 0 :=
        mul_nonpos_of_nonneg_of_nonpos (le_of_lt h1F_pos) (by linarith)
      linarith
  · constructor
    · intro hlt
      have hprod : 0 < (1 - hillBiasMajority p β z) * (q - requiredAuditQ p β z) := by linarith
      nlinarith
    · intro hlt
      have hprod : 0 < (1 - hillBiasMajority p β z) * (q - requiredAuditQ p β z) :=
        mul_pos h1F_pos (by linarith)
      linarith

/-- **Theorem 23 (Universal Conformity & Confirmation-Bias Monotonicity Law):**
    Raising either the conformity exponent `p₁ < p₂` on the minority region `z ∈ (0, 1/2)`
    or the legacy confirmation bias `0 < β₁ < β₂` on `z ∈ (0, 1)` strictly depresses the
    social truth response `F_{p,β}(z)` and strictly raises the local outside-check rate
    `requiredAuditQ p β z` needed to overcome false consensus. -/
theorem hillBias_strict_monotonicity_in_p_and_beta :
    (∀ (p₁ p₂ : Nat), 1 ≤ p₁ → p₁ < p₂ → ∀ (β z : ℝ), 0 < β → 0 < z → z < 1 / 2 →
      hillBiasMajority p₂ β z < hillBiasMajority p₁ β z ∧
      requiredAuditQ p₁ β z < requiredAuditQ p₂ β z) ∧
    (∀ (p : Nat), 1 ≤ p → ∀ (β₁ β₂ z : ℝ), 0 < β₁ → β₁ < β₂ → 0 < z → z < 1 →
      hillBiasMajority p β₂ z < hillBiasMajority p β₁ z ∧
      requiredAuditQ p β₁ z < requiredAuditQ p β₂ z) := by
  constructor
  · intro p₁ p₂ hp₁ hlt β z hβ hz0 hzhalf
    have hz1 : z < 1 := by linarith
    have h1z : 0 < 1 - z := by linarith
    have hp₂ : 1 ≤ p₂ := le_trans hp₁ (le_of_lt hlt)
    have hr_pos : 0 < z / (1 - z) := div_pos hz0 h1z
    have hr_lt1 : z / (1 - z) < 1 := by rw [div_lt_one h1z]; linarith
    have hpow_lt : (z / (1 - z)) ^ (p₂ - 1) < (z / (1 - z)) ^ (p₁ - 1) :=
      pow_lt_pow_right_of_lt_one₀ hr_pos hr_lt1 (by omega)
    have hreq : requiredAuditQ p₁ β z < requiredAuditQ p₂ β z := by
      rw [requiredAuditQ_eq_odds hp₁ hβ hz0 hz1, requiredAuditQ_eq_odds hp₂ hβ hz0 hz1]
      have hdiv : (z / (1 - z)) ^ (p₂ - 1) / β < (z / (1 - z)) ^ (p₁ - 1) / β :=
        div_lt_div_of_pos_right hpow_lt hβ
      nlinarith
    have hF : hillBiasMajority p₂ β z < hillBiasMajority p₁ β z := by
      have hd1 := (hillBias_denom_pos_and_unit_endpoints p₁ hp₁ β 0 z hβ (le_refl 0)
        (by norm_num) (le_of_lt hz0) (le_of_lt hz1)).1
      have hd2 := (hillBias_denom_pos_and_unit_endpoints p₂ hp₂ β 0 z hβ (le_refl 0)
        (by norm_num) (le_of_lt hz0) (le_of_lt hz1)).1
      unfold hillBiasMajority
      rw [div_lt_div_iff₀ hd2 hd1]
      have hpow_strict : (z / (1 - z)) ^ p₂ < (z / (1 - z)) ^ p₁ :=
        pow_lt_pow_right_of_lt_one₀ hr_pos hr_lt1 hlt
      rw [div_pow, div_pow, div_lt_div_iff₀ (pow_pos h1z p₂) (pow_pos h1z p₁)] at hpow_strict
      nlinarith
    exact ⟨hF, hreq⟩
  · intro p hp β₁ β₂ z hβ₁ hβlt hz0 hz1
    have hβ₂ : 0 < β₂ := lt_trans hβ₁ hβlt
    have h1z : 0 < 1 - z := by linarith
    have hr_pos : 0 < z / (1 - z) := div_pos hz0 h1z
    have hreq : requiredAuditQ p β₁ z < requiredAuditQ p β₂ z := by
      rw [requiredAuditQ_eq_odds hp hβ₁ hz0 hz1, requiredAuditQ_eq_odds hp hβ₂ hz0 hz1]
      have hpow_pos : 0 < (z / (1 - z)) ^ (p - 1) := pow_pos hr_pos (p - 1)
      have hdiv : (z / (1 - z)) ^ (p - 1) / β₂ < (z / (1 - z)) ^ (p - 1) / β₁ :=
        div_lt_div_of_pos_left hpow_pos hβ₁ hβlt
      nlinarith
    have hF : hillBiasMajority p β₂ z < hillBiasMajority p β₁ z := by
      have hd1 := (hillBias_denom_pos_and_unit_endpoints p hp β₁ 0 z hβ₁ (le_refl 0)
        (by norm_num) (le_of_lt hz0) (le_of_lt hz1)).1
      have hd2 := (hillBias_denom_pos_and_unit_endpoints p hp β₂ 0 z hβ₂ (le_refl 0)
        (by norm_num) (le_of_lt hz0) (le_of_lt hz1)).1
      unfold hillBiasMajority
      rw [div_lt_div_iff₀ hd2 hd1]
      have hzp : 0 < z ^ p := pow_pos hz0 p
      have h1zp : 0 < (1 - z) ^ p := pow_pos h1z p
      have hprod : 0 < z ^ p * (1 - z) ^ p := mul_pos hzp h1zp
      nlinarith
    exact ⟨hF, hreq⟩

/-- **Theorem 24 (Exact Symmetric Hill-3 Threshold `q_c = 1/4` at `z_fold = 1/3` and Hill-4 Lift):**
    For symmetric Hill-`3` consensus `F_{3,1}(z) = z³ / (z³ + (1 - z)³)`:
    (1) `requiredAuditQ 3 1 (1/3) = 1/4` and `Φ^{(3,1)}_{1/4}(1/3) = 1/3`;
    (2) `requiredAuditQ 3 1 z ≤ 1/4` for every `z ∈ (0, 1)`;
    (3) for every `q ∈ (1/4, 1]`, `Φ^{(3,1)}_q(z) > z` on `[0, 1)` so truth `z = 1` is the
        unique fixed point on `[0, 1]`;
    (4) for every `q ∈ [0, 1/4)`, `Φ^{(3,1)}_q(1/3) < 1/3` (sub-critical false-consensus
        barrier); and
    (5) at `p = 4`, `1/4 < requiredAuditQ 4 1 (5/14)` and `Φ^{(4,1)}_{1/4}(5/14) < 5/14`,
        certifying strict threshold lift `q_c^{(2)} < q_c^{(3)} = 1/4 < q_c^{(4)}`. -/
theorem hillCubic_exact_critical_threshold_one_quarter :
    (requiredAuditQ 3 1 (1 / 3) = 1 / 4 ∧ hillBiasMap 3 1 (1 / 4) (1 / 3) = 1 / 3) ∧
    (∀ z : ℝ, 0 < z → z < 1 → requiredAuditQ 3 1 z ≤ 1 / 4) ∧
    (∀ q : ℝ, 1 / 4 < q → q ≤ 1 →
      (∀ z : ℝ, 0 ≤ z → z < 1 → z < hillBiasMap 3 1 q z) ∧
      (∀ z : ℝ, 0 ≤ z → z ≤ 1 → (hillBiasMap 3 1 q z = z ↔ z = 1))) ∧
    (∀ q : ℝ, 0 ≤ q → q < 1 / 4 → hillBiasMap 3 1 q (1 / 3) < 1 / 3) ∧
    (1 / 4 < requiredAuditQ 4 1 (5 / 14) ∧ hillBiasMap 4 1 (1 / 4) (5 / 14) < 5 / 14) := by
  have hreq3 : ∀ z : ℝ, 0 < z → z < 1 →
      1 / 4 - requiredAuditQ 3 1 z = (3 * z - 1) ^ 2 / (4 * (1 - z) ^ 2) := by
    intro z hz0 hz1
    rw [requiredAuditQ_eq_odds (by norm_num) (by norm_num) hz0 hz1]
    have h1z : 1 - z ≠ 0 := by linarith
    simp only [Nat.reduceSub, div_pow, div_one]
    field_simp [h1z]
    ring
  have hfold_req : requiredAuditQ 3 1 (1 / 3) = 1 / 4 := by
    have h := hreq3 (1 / 3) (by norm_num) (by norm_num)
    norm_num at h
    linarith
  have hfold_fix : hillBiasMap 3 1 (1 / 4) (1 / 3) = 1 / 3 := by
    unfold hillBiasMap hillBiasMajority
    norm_num
  have hle_quarter : ∀ z : ℝ, 0 < z → z < 1 → requiredAuditQ 3 1 z ≤ 1 / 4 := by
    intro z hz0 hz1
    have h := hreq3 z hz0 hz1
    have hnn : 0 ≤ (3 * z - 1) ^ 2 / (4 * (1 - z) ^ 2) :=
      div_nonneg (sq_nonneg _) (mul_nonneg (by norm_num) (sq_nonneg _))
    linarith
  have habove : ∀ q : ℝ, 1 / 4 < q → q ≤ 1 →
      (∀ z : ℝ, 0 ≤ z → z < 1 → z < hillBiasMap 3 1 q z) ∧
      (∀ z : ℝ, 0 ≤ z → z ≤ 1 → (hillBiasMap 3 1 q z = z ↔ z = 1)) := by
    intro q hqlo hqhi
    have hdrift : ∀ z : ℝ, 0 ≤ z → z < 1 → z < hillBiasMap 3 1 q z := by
      intro z hz0 hz1
      rcases eq_or_lt_of_le hz0 with rfl | hzpos
      · unfold hillBiasMap hillBiasMajority
        norm_num
        linarith
      · have hreq_lt : requiredAuditQ 3 1 z < q := lt_of_le_of_lt (hle_quarter z hzpos hz1) hqlo
        exact ((hillBiasMap_le_iff_le_requiredAuditQ (by norm_num) (by norm_num) hzpos hz1).2).mpr
          hreq_lt
    refine ⟨hdrift, ?_⟩
    intro z hz0 hz1
    constructor
    · intro hfix
      by_contra hne
      have hup := hdrift z hz0 (lt_of_le_of_ne hz1 hne)
      linarith
    · intro h1
      rw [h1]
      exact (hillBias_denom_pos_and_unit_endpoints 3 (by norm_num) 1 q 1 (by norm_num)
        (by linarith) hqhi (by norm_num) (le_refl 1)).2.2.2.1
  have hbelow : ∀ q : ℝ, 0 ≤ q → q < 1 / 4 → hillBiasMap 3 1 q (1 / 3) < 1 / 3 := by
    intro q _ hqlt
    unfold hillBiasMap hillBiasMajority
    norm_num
    linarith
  have h4_req : 1 / 4 < requiredAuditQ 4 1 (5 / 14) := by
    rw [requiredAuditQ_eq_odds (by norm_num) (by norm_num) (by norm_num) (by norm_num)]
    norm_num
  have h4_map : hillBiasMap 4 1 (1 / 4) (5 / 14) < 5 / 14 := by
    unfold hillBiasMap hillBiasMajority
    norm_num
  exact ⟨⟨hfold_req, hfold_fix⟩, hle_quarter, habove, hbelow, ⟨h4_req, h4_map⟩⟩

/-- **Theorem 25 (Symmetric Hyper-Conformity Exact Ceiling `sup_p q_c^{(p,1)} = 1/2`):**
    Under symmetric Hill-`p` consensus (`β = 1`, `p ≥ 2`), an outside-check rate exceeding
    `1/2` guarantees global truth recovery regardless of how high the conformity exponent `p`
    grows (`∀ p ≥ 2, ∀ q ∈ (1/2, 1], ∀ z ∈ [0, 1), Φ^{(p,1)}_q(z) > z`). Conversely, `1/2`
    is the exact tight supremum: for every `ε > 0`, there exist `p ≥ 2` and `z₀ ∈ (0, 1/2)`
    such that `1/2 - ε < requiredAuditQ p 1 z₀` (hence `Φ^{(p,1)}_q(z₀) < z₀` for any
    `q ≤ 1/2 - ε`). -/
theorem hillSymmetric_half_ceiling_and_approach :
    (∀ (p : Nat), 2 ≤ p → ∀ (q : ℝ), 1 / 2 < q → q ≤ 1 →
      ∀ z : ℝ, 0 ≤ z → z < 1 → z < hillBiasMap p 1 q z) ∧
    (∀ ε : ℝ, 0 < ε → ∃ (p : Nat), 2 ≤ p ∧ ∃ z₀ : ℝ, 0 < z₀ ∧ z₀ < 1 / 2 ∧
      1 / 2 - ε < requiredAuditQ p 1 z₀) := by
  constructor
  · intro p hp q hqlo hqhi z hz0 hz1
    have hp1 : 1 ≤ p := by omega
    by_cases hzhalf : z ≤ 1 / 2
    · have hF0 : 0 ≤ hillBiasMajority p 1 z :=
        (hillBias_denom_pos_and_unit_endpoints p hp1 1 q z (by norm_num)
          (by linarith) hqhi hz0 (le_of_lt hz1)).2.2.2.2.1.1
      unfold hillBiasMap
      nlinarith
    · push Not at hzhalf
      have hzpos : 0 < z := by linarith
      have h1z : 0 < 1 - z := by linarith
      have hr_gt1 : 1 < z / (1 - z) := by rw [one_lt_div h1z]; linarith
      have hpow_gt1 : 1 ≤ (z / (1 - z)) ^ (p - 1) := one_le_pow₀ (le_of_lt hr_gt1)
      have hreq_nonpos : requiredAuditQ p 1 z ≤ 0 := by
        rw [requiredAuditQ_eq_odds hp1 (by norm_num) hzpos hz1]
        nlinarith
      have hreq_lt : requiredAuditQ p 1 z < q := by linarith
      exact ((hillBiasMap_le_iff_le_requiredAuditQ hp1 (by norm_num) hzpos hz1).2).mpr hreq_lt
  · intro ε hε
    by_cases hεbig : 1 / 2 ≤ ε
    · refine ⟨2, le_refl 2, 1 / 4, by norm_num, by norm_num, ?_⟩
      rw [requiredAuditQ_eq_odds (by norm_num) (by norm_num) (by norm_num) (by norm_num)]
      norm_num
      linarith
    · push Not at hεbig
      set z₀ : ℝ := 1 / 2 - ε / 2
      have hz0 : 0 < z₀ := by unfold z₀; linarith
      have hzhalf : z₀ < 1 / 2 := by unfold z₀; linarith
      have hz1 : z₀ < 1 := by linarith
      have h1z : 0 < 1 - z₀ := by linarith
      set r : ℝ := z₀ / (1 - z₀)
      have hr_pos : 0 < r := div_pos hz0 h1z
      have hr_lt1 : r < 1 := by unfold r; rw [div_lt_one h1z]; linarith
      set d : ℝ := (1 - r) / r
      have hd_pos : 0 < d := div_pos (by linarith) hr_pos
      obtain ⟨n, hn⟩ := exists_nat_gt (1 / (ε * d))
      have hn_pos : 1 / (ε * d) < (n : ℝ) := hn
      have h1plus : 1 + (n : ℝ) * d ≤ (1 + d) ^ n := one_add_mul_le_pow (by linarith) n
      have hinv : 1 + d = r⁻¹ := by
        unfold d
        have hrne : r ≠ 0 := ne_of_gt hr_pos
        field_simp [hrne]
        ring
      have hr_pow_lt : r ^ n < ε := by
        have hpos_den : 0 < ε * d := mul_pos hε hd_pos
        have hmul : 1 < (n : ℝ) * (ε * d) := (div_lt_iff₀ hpos_den).mp hn_pos
        have hgt : 1 / ε < 1 + (n : ℝ) * d := by
          rw [div_lt_iff₀ hε]
          linarith
        have hgt_pow : 1 / ε < (r⁻¹) ^ n := by
          rw [← hinv]
          exact lt_of_lt_of_le hgt h1plus
        rw [inv_pow] at hgt_pow
        have hrn_pos : 0 < r ^ n := pow_pos hr_pos n
        have h1 : 1 / ε * r ^ n < (r ^ n)⁻¹ * r ^ n := mul_lt_mul_of_pos_right hgt_pow hrn_pos
        rw [inv_mul_cancel₀ (ne_of_gt hrn_pos)] at h1
        have h2 : ε * (1 / ε * r ^ n) < ε * 1 := mul_lt_mul_of_pos_left h1 hε
        have hεne : ε ≠ 0 := ne_of_gt hε
        have hsimp : ε * (1 / ε * r ^ n) = r ^ n := by field_simp [hεne]
        linarith
      refine ⟨n + 2, by omega, z₀, hz0, hzhalf, ?_⟩
      rw [requiredAuditQ_eq_odds (by omega) (by norm_num) hz0 hz1]
      have hsub : n + 2 - 1 = n + 1 := by omega
      rw [hsub]
      have hpow_le : r ^ (n + 1) ≤ r ^ n := by
        rw [pow_succ]
        nlinarith [pow_nonneg (le_of_lt hr_pos) n]
      have hpow_lt' : (z₀ / (1 - z₀)) ^ (n + 1) < ε := lt_of_le_of_lt hpow_le hr_pow_lt
      have hstep : z₀ * (1 - (z₀ / (1 - z₀)) ^ (n + 1) / 1) > z₀ * (1 - ε) := by
        have : 1 - ε < 1 - (z₀ / (1 - z₀)) ^ (n + 1) / 1 := by linarith
        exact mul_lt_mul_of_pos_left this hz0
      have hbound : 1 / 2 - ε < z₀ * (1 - ε) := by
        unfold z₀
        nlinarith
      linarith

/-- **Theorem 26 (Asymmetric Confirmation-Bias Exact Threshold `q_c^{(2,β)}` and Divergence to `1`):**
    For asymmetric quadratic majority `F_{2,β}(z) = z² / (z² + β(1 - z)²)` (`β > 0`):
    (1) `0 < asymQuadCriticalQ β < 1`, specializing cleanly to `q_c^{(2,1)} = 3 - 2√2`,
        `q_c^{(2,3)} = 1/3`, and `q_c^{(2,8)} = 1/2`;
    (2) `asymQuadCriticalQ` is strictly increasing in `β`;
    (3) `requiredAuditQ 2 β z ≤ asymQuadCriticalQ β` for all `z ∈ (0, 1)`, attained exactly at
        `z_fold(β) = (√(β + 1) - 1) / √(β + 1)`;
    (4) above `asymQuadCriticalQ β`, every `z ∈ [0, 1)` drifts strictly upward (`z < Φ^{(2,β)}_q(z)`);
    (5) **Entrenched Orthodoxy Divergence Law:** for every `ε > 0`, there exists `β > 0`
        satisfying `1 - ε < asymQuadCriticalQ β`, proving `lim_{β → ∞} q_c^{(2,β)} = 1`. -/
theorem asymmetricBias_quad_exact_critical_threshold :
    (∀ β : ℝ, 0 < β → 0 < asymQuadCriticalQ β ∧ asymQuadCriticalQ β < 1) ∧
    (asymQuadCriticalQ 1 = quadCriticalQ ∧
     asymQuadCriticalQ 3 = 1 / 3 ∧
     asymQuadCriticalQ 8 = 1 / 2) ∧
    (∀ β₁ β₂ : ℝ, 0 < β₁ → β₁ < β₂ → asymQuadCriticalQ β₁ < asymQuadCriticalQ β₂) ∧
    (∀ β : ℝ, 0 < β →
      (∀ z : ℝ, 0 < z → z < 1 → requiredAuditQ 2 β z ≤ asymQuadCriticalQ β) ∧
      (let zf := (Real.sqrt (β + 1) - 1) / Real.sqrt (β + 1)
       0 < zf ∧ zf < 1 ∧ requiredAuditQ 2 β zf = asymQuadCriticalQ β)) ∧
    (∀ β q : ℝ, 0 < β → asymQuadCriticalQ β < q → q ≤ 1 →
      ∀ z : ℝ, 0 ≤ z → z < 1 → z < hillBiasMap 2 β q z) ∧
    (∀ ε : ℝ, 0 < ε → ∃ β : ℝ, 0 < β ∧ 1 - ε < asymQuadCriticalQ β) := by
  have hsqrt_gt1 : ∀ β : ℝ, 0 < β → 1 < Real.sqrt (β + 1) := by
    intro β hβ
    have hsq : Real.sqrt (β + 1) ^ 2 = β + 1 := Real.sq_sqrt (by linarith)
    nlinarith [Real.sqrt_nonneg (β + 1)]
  have hbounds : ∀ β : ℝ, 0 < β → 0 < asymQuadCriticalQ β ∧ asymQuadCriticalQ β < 1 := by
    intro β hβ
    have hs := hsqrt_gt1 β hβ
    unfold asymQuadCriticalQ
    constructor
    · exact div_pos (by linarith) (by linarith)
    · rw [div_lt_one (by linarith)]; linarith
  have hspec : asymQuadCriticalQ 1 = quadCriticalQ ∧
      asymQuadCriticalQ 3 = 1 / 3 ∧ asymQuadCriticalQ 8 = 1 / 2 := by
    refine ⟨?_, ?_, ?_⟩
    · unfold asymQuadCriticalQ quadCriticalQ
      have h2 : (1 : ℝ) + 1 = 2 := by norm_num
      rw [h2]
      have hsq : Real.sqrt 2 ^ 2 = 2 := Real.sq_sqrt (by norm_num)
      have hden : Real.sqrt 2 + 1 ≠ 0 := by linarith [Real.sqrt_nonneg 2]
      rw [div_eq_iff hden]
      nlinarith [hsq]
    · unfold asymQuadCriticalQ
      have h4 : (3 : ℝ) + 1 = 2 ^ 2 := by norm_num
      rw [h4, Real.sqrt_sq (by norm_num)]
      norm_num
    · unfold asymQuadCriticalQ
      have h9 : (8 : ℝ) + 1 = 3 ^ 2 := by norm_num
      rw [h9, Real.sqrt_sq (by norm_num)]
      norm_num
  have hmono : ∀ β₁ β₂ : ℝ, 0 < β₁ → β₁ < β₂ → asymQuadCriticalQ β₁ < asymQuadCriticalQ β₂ := by
    intro β₁ β₂ hβ₁ hlt
    have hβ₂ : 0 < β₂ := lt_trans hβ₁ hlt
    have hs1 := hsqrt_gt1 β₁ hβ₁
    have hs2 := hsqrt_gt1 β₂ hβ₂
    have hslt : Real.sqrt (β₁ + 1) < Real.sqrt (β₂ + 1) :=
      Real.sqrt_lt_sqrt (by linarith) (by linarith)
    unfold asymQuadCriticalQ
    rw [div_lt_div_iff₀ (by linarith) (by linarith)]
    nlinarith
  have hfold : ∀ β : ℝ, 0 < β →
      (∀ z : ℝ, 0 < z → z < 1 → requiredAuditQ 2 β z ≤ asymQuadCriticalQ β) ∧
      (let zf := (Real.sqrt (β + 1) - 1) / Real.sqrt (β + 1)
       0 < zf ∧ zf < 1 ∧ requiredAuditQ 2 β zf = asymQuadCriticalQ β) := by
    intro β hβ
    set s := Real.sqrt (β + 1)
    have hs_gt1 : 1 < s := hsqrt_gt1 β hβ
    have hs_pos : 0 < s := by linarith
    have hs_sq : s ^ 2 = β + 1 := Real.sq_sqrt (by linarith)
    have hasym_eq : asymQuadCriticalQ β = (β + 2 - 2 * s) / β := by
      unfold asymQuadCriticalQ
      change (s - 1) / (s + 1) = (β + 2 - 2 * s) / β
      have hd1 : s + 1 ≠ 0 := by linarith
      have hd2 : β ≠ 0 := ne_of_gt hβ
      rw [div_eq_div_iff hd1 hd2]
      nlinarith [hs_sq]
    constructor
    · intro z hz0 hz1
      rw [requiredAuditQ_eq_odds (by norm_num) hβ hz0 hz1, hasym_eq]
      have h1z : 0 < 1 - z := by linarith
      have h1z_ne : 1 - z ≠ 0 := ne_of_gt h1z
      have hβ_ne : β ≠ 0 := ne_of_gt hβ
      have hdiff :
          (β + 2 - 2 * s) / β - z * (1 - (z / (1 - z)) ^ (2 - 1) / β) =
            (1 - s * (1 - z)) ^ 2 / (β * (1 - z)) := by
        simp only [Nat.reduceSub, pow_one]
        field_simp [hβ_ne, h1z_ne]
        have hβ_eq : β = s ^ 2 - 1 := by linarith
        rw [hβ_eq]
        ring
      have hnn : 0 ≤ (1 - s * (1 - z)) ^ 2 / (β * (1 - z)) :=
        div_nonneg (sq_nonneg _) (mul_nonneg (le_of_lt hβ) (le_of_lt h1z))
      linarith
    · dsimp only
      set zf := (s - 1) / s
      have hzf0 : 0 < zf := div_pos (by linarith) hs_pos
      have hzf1 : zf < 1 := by unfold zf; rw [div_lt_one hs_pos]; linarith
      refine ⟨hzf0, hzf1, ?_⟩
      rw [requiredAuditQ_eq_odds (by norm_num) hβ hzf0 hzf1, hasym_eq]
      have hs_ne : s ≠ 0 := ne_of_gt hs_pos
      have h1zf : 1 - zf = 1 / s := by unfold zf; field_simp [hs_ne]; ring
      have hβ_ne : β ≠ 0 := ne_of_gt hβ
      rw [h1zf]
      unfold zf
      simp only [Nat.reduceSub, pow_one]
      field_simp [hs_ne, hβ_ne]
      nlinarith [hs_sq]
  have habove : ∀ β q : ℝ, 0 < β → asymQuadCriticalQ β < q → q ≤ 1 →
      ∀ z : ℝ, 0 ≤ z → z < 1 → z < hillBiasMap 2 β q z := by
    intro β q hβ hqlo hqhi z hz0 hz1
    rcases eq_or_lt_of_le hz0 with rfl | hzpos
    · have hqpos : 0 < q := lt_trans (hbounds β hβ).1 hqlo
      unfold hillBiasMap hillBiasMajority
      norm_num
      linarith
    · have hreq_lt : requiredAuditQ 2 β z < q :=
        lt_of_le_of_lt ((hfold β hβ).1 z hzpos hz1) hqlo
      exact ((hillBiasMap_le_iff_le_requiredAuditQ (by norm_num) hβ hzpos hz1).2).mpr hreq_lt
  have hdiv : ∀ ε : ℝ, 0 < ε → ∃ β : ℝ, 0 < β ∧ 1 - ε < asymQuadCriticalQ β := by
    intro ε hε
    set β : ℝ := (2 / ε) ^ 2
    have hβ : 0 < β := sq_pos_of_pos (div_pos (by norm_num) hε)
    refine ⟨β, hβ, ?_⟩
    have hs_gt : 2 / ε < Real.sqrt (β + 1) := by
      have hsq : Real.sqrt (β + 1) ^ 2 = β + 1 := Real.sq_sqrt (by linarith)
      have hpos : 0 < 2 / ε := div_pos (by norm_num) hε
      have hβ_eq : β = (2 / ε) ^ 2 := rfl
      nlinarith [Real.sqrt_nonneg (β + 1)]
    have hden_pos : 0 < Real.sqrt (β + 1) + 1 := by linarith [Real.sqrt_nonneg (β + 1)]
    have hεne : ε ≠ 0 := ne_of_gt hε
    have h2 : 2 / (Real.sqrt (β + 1) + 1) < ε := by
      rw [div_lt_iff₀ hden_pos]
      have hmul : 2 / ε * ε < Real.sqrt (β + 1) * ε := mul_lt_mul_of_pos_right hs_gt hε
      have hsimp : 2 / ε * ε = 2 := by field_simp [hεne]
      linarith
    have hrewrite : asymQuadCriticalQ β = 1 - 2 / (Real.sqrt (β + 1) + 1) := by
      unfold asymQuadCriticalQ
      have hdne : Real.sqrt (β + 1) + 1 ≠ 0 := ne_of_gt hden_pos
      field_simp [hdne]
      ring
    linarith
  exact ⟨hbounds, hspec, hmono, hfold, habove, hdiv⟩

/-! ## 6. Performative Prediction (Perdomo et al. 2020): Stability vs. Optimality & RRM Dynamics -/

/-- Decoupled performative risk `DPR(θ, φ) = (L/2)(θ - (y₀ + ε φ))² + (μ/2) θ²`
    evaluating candidate model `θ` under the distribution induced by deployed policy `φ`. -/
noncomputable def decoupledPerfRisk (L μ ε y₀ θ φ : ℝ) : ℝ :=
  (L / 2) * (θ - (y₀ + ε * φ)) ^ 2 + (μ / 2) * θ ^ 2

/-- True performative risk `PR(θ) = DPR(θ, θ)` under self-induced distribution shift. -/
noncomputable def truePerfRisk (L μ ε y₀ θ : ℝ) : ℝ :=
  decoupledPerfRisk L μ ε y₀ θ θ

/-- Repeated Risk Minimization (RRM) best-response map `G(φ) = argmin_θ DPR(θ, φ)`. -/
noncomputable def rrmMap (L μ ε y₀ φ : ℝ) : ℝ :=
  L * (y₀ + ε * φ) / (L + μ)

/-- Performatively stable equilibrium `θ_PS = L y₀ / (L + μ - ε L)` satisfying `G(θ_PS) = θ_PS`. -/
noncomputable def thetaPS (L μ ε y₀ : ℝ) : ℝ :=
  L * y₀ / (L + μ - ε * L)

/-- Performatively optimal solution `θ_PO = L (1 - ε) y₀ / (L (1 - ε)² + μ)` minimizing `PR(θ)`. -/
noncomputable def thetaPO (L μ ε y₀ : ℝ) : ℝ :=
  L * (1 - ε) * y₀ / (L * (1 - ε) ^ 2 + μ)

/-- **Theorem 27 (Perdomo Performative Stability Versus Optimality Separation):**
    For curvature `L > 0`, regularization `μ > 0`, performative sensitivity `ε` with
    `ε * L < L + μ`, and baseline target `y₀`:
    (1) `θ_PS` is the fixed point of RRM and uniquely minimizes decoupled risk against its
        own induced distribution `DPR(·, θ_PS)`;
    (2) `θ_PO` uniquely minimizes true performative risk `PR(·)` via exact quadratic excess;
    (3) the exact parameter separation is
        `θ_PS - θ_PO = ε L μ y₀ / ((L + μ - ε L)(L(1 - ε)² + μ))`; and
    (4) whenever `ε ≠ 0` and `y₀ ≠ 0`, performative stability is strictly suboptimal:
        `θ_PS ≠ θ_PO` and `PR(θ_PO) < PR(θ_PS)`. -/
theorem performative_stability_vs_optimality_gap (L μ ε y₀ : ℝ)
    (hL : 0 < L) (hμ : 0 < μ) (hstab : ε * L < L + μ) :
    (rrmMap L μ ε y₀ (thetaPS L μ ε y₀) = thetaPS L μ ε y₀ ∧
     ∀ θ : ℝ,
       decoupledPerfRisk L μ ε y₀ θ (thetaPS L μ ε y₀) -
         decoupledPerfRisk L μ ε y₀ (thetaPS L μ ε y₀) (thetaPS L μ ε y₀) =
       ((L + μ) / 2) * (θ - thetaPS L μ ε y₀) ^ 2) ∧
    (∀ θ : ℝ,
      truePerfRisk L μ ε y₀ θ - truePerfRisk L μ ε y₀ (thetaPO L μ ε y₀) =
        ((L * (1 - ε) ^ 2 + μ) / 2) * (θ - thetaPO L μ ε y₀) ^ 2) ∧
    (thetaPS L μ ε y₀ - thetaPO L μ ε y₀ =
      (ε * L * μ * y₀) / ((L + μ - ε * L) * (L * (1 - ε) ^ 2 + μ))) ∧
    (ε ≠ 0 → y₀ ≠ 0 →
      thetaPS L μ ε y₀ ≠ thetaPO L μ ε y₀ ∧
      truePerfRisk L μ ε y₀ (thetaPO L μ ε y₀) < truePerfRisk L μ ε y₀ (thetaPS L μ ε y₀)) := by
  have hγ_pos : 0 < L + μ := by linarith
  have hγ_ne : L + μ ≠ 0 := ne_of_gt hγ_pos
  have hdenPS_pos : 0 < L + μ - ε * L := by linarith
  have hdenPS_ne : L + μ - ε * L ≠ 0 := ne_of_gt hdenPS_pos
  have hdenPO_pos : 0 < L * (1 - ε) ^ 2 + μ := by nlinarith [sq_nonneg (1 - ε)]
  have hdenPO_ne : L * (1 - ε) ^ 2 + μ ≠ 0 := ne_of_gt hdenPO_pos
  have hfix : rrmMap L μ ε y₀ (thetaPS L μ ε y₀) = thetaPS L μ ε y₀ := by
    set tps := thetaPS L μ ε y₀
    have htps : (L + μ - ε * L) * tps = L * y₀ := by
      unfold tps thetaPS
      exact mul_div_cancel₀ (L * y₀) hdenPS_ne
    unfold rrmMap
    rw [div_eq_iff hγ_ne]
    linarith
  have hdpr_quad : ∀ θ : ℝ,
      decoupledPerfRisk L μ ε y₀ θ (thetaPS L μ ε y₀) -
        decoupledPerfRisk L μ ε y₀ (thetaPS L μ ε y₀) (thetaPS L μ ε y₀) =
      ((L + μ) / 2) * (θ - thetaPS L μ ε y₀) ^ 2 := by
    intro θ
    set tps := thetaPS L μ ε y₀
    have htps : (L + μ - ε * L) * tps = L * y₀ := by
      unfold tps thetaPS
      exact mul_div_cancel₀ (L * y₀) hdenPS_ne
    have hgrad : L * (tps - (y₀ + ε * tps)) + μ * tps = 0 := by linarith
    unfold decoupledPerfRisk
    have hident :
        L / 2 * (θ - (y₀ + ε * tps)) ^ 2 + μ / 2 * θ ^ 2 -
          (L / 2 * (tps - (y₀ + ε * tps)) ^ 2 + μ / 2 * tps ^ 2) -
          (L + μ) / 2 * (θ - tps) ^ 2 =
        (θ - tps) * (L * (tps - (y₀ + ε * tps)) + μ * tps) := by
      ring
    rw [hgrad, mul_zero] at hident
    linarith
  have hpr_quad : ∀ θ : ℝ,
      truePerfRisk L μ ε y₀ θ - truePerfRisk L μ ε y₀ (thetaPO L μ ε y₀) =
        ((L * (1 - ε) ^ 2 + μ) / 2) * (θ - thetaPO L μ ε y₀) ^ 2 := by
    intro θ
    set tpo := thetaPO L μ ε y₀
    have htpo : (L * (1 - ε) ^ 2 + μ) * tpo = L * (1 - ε) * y₀ := by
      unfold tpo thetaPO
      exact mul_div_cancel₀ (L * (1 - ε) * y₀) hdenPO_ne
    have hgrad : (L * (1 - ε) ^ 2 + μ) * tpo - L * (1 - ε) * y₀ = 0 := by linarith
    unfold truePerfRisk decoupledPerfRisk
    have hident :
        L / 2 * (θ - (y₀ + ε * θ)) ^ 2 + μ / 2 * θ ^ 2 -
          (L / 2 * (tpo - (y₀ + ε * tpo)) ^ 2 + μ / 2 * tpo ^ 2) -
          (L * (1 - ε) ^ 2 + μ) / 2 * (θ - tpo) ^ 2 =
        (θ - tpo) * ((L * (1 - ε) ^ 2 + μ) * tpo - L * (1 - ε) * y₀) := by
      ring
    rw [hgrad, mul_zero] at hident
    linarith
  have hgap :
      thetaPS L μ ε y₀ - thetaPO L μ ε y₀ =
        (ε * L * μ * y₀) / ((L + μ - ε * L) * (L * (1 - ε) ^ 2 + μ)) := by
    unfold thetaPS thetaPO
    rw [div_sub_div _ _ hdenPS_ne hdenPO_ne]
    congr 1
    ring
  refine ⟨⟨hfix, hdpr_quad⟩, hpr_quad, hgap, ?_⟩
  intro hε hy₀
  have hnum_ne : ε * L * μ * y₀ ≠ 0 :=
    mul_ne_zero (mul_ne_zero (mul_ne_zero hε (ne_of_gt hL)) (ne_of_gt hμ)) hy₀
  have hgap_ne : thetaPS L μ ε y₀ - thetaPO L μ ε y₀ ≠ 0 := by
    rw [hgap]
    exact div_ne_zero hnum_ne (mul_ne_zero hdenPS_ne hdenPO_ne)
  have hne : thetaPS L μ ε y₀ ≠ thetaPO L μ ε y₀ := sub_ne_zero.mp hgap_ne
  have hstrict :
      truePerfRisk L μ ε y₀ (thetaPO L μ ε y₀) < truePerfRisk L μ ε y₀ (thetaPS L μ ε y₀) := by
    have hq := hpr_quad (thetaPS L μ ε y₀)
    have hsq_pos : 0 < (thetaPS L μ ε y₀ - thetaPO L μ ε y₀) ^ 2 := sq_pos_of_ne_zero hgap_ne
    have hcoeff_pos : 0 < (L * (1 - ε) ^ 2 + μ) / 2 := by linarith
    have hdiff_pos : 0 < ((L * (1 - ε) ^ 2 + μ) / 2) * (thetaPS L μ ε y₀ - thetaPO L μ ε y₀) ^ 2 :=
      mul_pos hcoeff_pos hsq_pos
    linarith
  exact ⟨hne, hstrict⟩

/-- **Theorem 28 (RRM Contraction Convergence for `|ε| L / γ < 1` and Oscillation Witness for `> 1`):**
    Let `γ = L + μ > 0` and `ε * L ≠ γ`.
    (1) Repeated Risk Minimization obeys the exact geometric law
        `|G^[n](θ₀) - θ_PS| = (|ε| L / γ)^n |θ₀ - θ_PS|`;
    (2) whenever `|ε| L / γ < 1`, RRM converges globally to `θ_PS` from any initial `θ₀`; and
    (3) when `|ε| L / γ > 1`, the explicit witness `(L = 1, μ = 1/2, ε = -2, y₀ = 0, θ₀ = 1)`
        with ratio `4/3 > 1` yields `G^[n](1) = (-4/3)^n`, strictly alternating sign every step
        and growing unboundedly in magnitude. -/
theorem performative_rrm_contraction_and_oscillation_witness :
    (∀ (L μ ε y₀ θ₀ : ℝ), 0 < L → 0 ≤ μ → ε * L ≠ L + μ → ∀ n : Nat,
      ((rrmMap L μ ε y₀)^[n] θ₀) - thetaPS L μ ε y₀ =
        (ε * L / (L + μ)) ^ n * (θ₀ - thetaPS L μ ε y₀) ∧
      |((rrmMap L μ ε y₀)^[n] θ₀) - thetaPS L μ ε y₀| =
        (|ε| * L / (L + μ)) ^ n * |θ₀ - thetaPS L μ ε y₀|) ∧
    (∀ (L μ ε y₀ θ₀ δ : ℝ), 0 < L → 0 ≤ μ → |ε| * L / (L + μ) < 1 → 0 < δ →
      ∃ N : Nat, ∀ n : Nat, N ≤ n → |((rrmMap L μ ε y₀)^[n] θ₀) - thetaPS L μ ε y₀| < δ) ∧
    ((∀ n : Nat, (rrmMap 1 (1 / 2) (-2) 0)^[n] 1 = (-(4 / 3 : ℝ)) ^ n) ∧
     (∀ n : Nat, ((rrmMap 1 (1 / 2) (-2) 0)^[n] 1) * ((rrmMap 1 (1 / 2) (-2) 0)^[n + 1] 1) < 0) ∧
     (∀ B : ℝ, ∃ n : Nat, B < |(rrmMap 1 (1 / 2) (-2) 0)^[n] 1|)) := by
  have hgeom : ∀ (L μ ε y₀ θ₀ : ℝ), 0 < L → 0 ≤ μ → ε * L ≠ L + μ → ∀ n : Nat,
      ((rrmMap L μ ε y₀)^[n] θ₀) - thetaPS L μ ε y₀ =
        (ε * L / (L + μ)) ^ n * (θ₀ - thetaPS L μ ε y₀) ∧
      |((rrmMap L μ ε y₀)^[n] θ₀) - thetaPS L μ ε y₀| =
        (|ε| * L / (L + μ)) ^ n * |θ₀ - thetaPS L μ ε y₀| := by
    intro L μ ε y₀ θ₀ hL hμ hne n
    have hγ_pos : 0 < L + μ := by linarith
    have hγ_ne : L + μ ≠ 0 := ne_of_gt hγ_pos
    have hden_ne : L + μ - ε * L ≠ 0 := sub_ne_zero.mpr hne.symm
    have hstep : ∀ φ : ℝ,
        rrmMap L μ ε y₀ φ - thetaPS L μ ε y₀ = (ε * L / (L + μ)) * (φ - thetaPS L μ ε y₀) := by
      intro φ
      set tps := thetaPS L μ ε y₀
      have htps : (L + μ - ε * L) * tps = L * y₀ := by
        unfold tps thetaPS
        exact mul_div_cancel₀ (L * y₀) hden_ne
      unfold rrmMap
      have hnum : L * (y₀ + ε * φ) - (L + μ) * tps = ε * L * (φ - tps) := by linarith
      rw [div_sub' hγ_ne, hnum]
      ring
    have hexact : ((rrmMap L μ ε y₀)^[n] θ₀) - thetaPS L μ ε y₀ =
        (ε * L / (L + μ)) ^ n * (θ₀ - thetaPS L μ ε y₀) := by
      induction n with
      | zero => simp
      | succ k ih =>
        rw [Function.iterate_succ_apply', hstep, ih, pow_succ']
        ring
    refine ⟨hexact, ?_⟩
    rw [hexact, abs_mul, abs_pow, abs_div, abs_mul, abs_of_pos hL, abs_of_pos hγ_pos]
  have hconv : ∀ (L μ ε y₀ θ₀ δ : ℝ), 0 < L → 0 ≤ μ → |ε| * L / (L + μ) < 1 → 0 < δ →
      ∃ N : Nat, ∀ n : Nat, N ≤ n → |((rrmMap L μ ε y₀)^[n] θ₀) - thetaPS L μ ε y₀| < δ := by
    intro L μ ε y₀ θ₀ δ hL hμ hrho hδ
    have hγ_pos : 0 < L + μ := by linarith
    have hne : ε * L ≠ L + μ := by
      intro heq
      have h1 : |ε| * L = L + μ := by
        have hle : ε * L ≤ |ε| * L := mul_le_mul_of_nonneg_right (le_abs_self ε) (le_of_lt hL)
        have hlt : |ε| * L < L + μ := (div_lt_one hγ_pos).mp hrho
        linarith
      have hlt : |ε| * L < L + μ := (div_lt_one hγ_pos).mp hrho
      linarith
    set ρ : ℝ := |ε| * L / (L + μ)
    have hρ_nn : 0 ≤ ρ := div_nonneg (mul_nonneg (abs_nonneg ε) (le_of_lt hL)) (le_of_lt hγ_pos)
    by_cases hρ0 : ρ = 0
    · refine ⟨1, ?_⟩
      intro n hn
      rw [(hgeom L μ ε y₀ θ₀ hL hμ hne n).2]
      have hpow0 : ρ ^ n = 0 := by rw [hρ0]; exact zero_pow (by omega)
      change ρ ^ n * |θ₀ - thetaPS L μ ε y₀| < δ
      rw [hpow0, zero_mul]
      exact hδ
    · have hρ_pos : 0 < ρ := lt_of_le_of_ne hρ_nn (Ne.symm hρ0)
      set d : ℝ := (1 - ρ) / ρ
      have hd_pos : 0 < d := div_pos (by linarith) hρ_pos
      set M : ℝ := |θ₀ - thetaPS L μ ε y₀| + 1
      have hM_pos : 0 < M := by positivity
      obtain ⟨N, hN⟩ := exists_nat_gt (M / (δ * d))
      refine ⟨N, ?_⟩
      intro n hn
      rw [(hgeom L μ ε y₀ θ₀ hL hμ hne n).2]
      change ρ ^ n * |θ₀ - thetaPS L μ ε y₀| < δ
      have hn_real : M / (δ * d) < (n : ℝ) := lt_of_lt_of_le hN (Nat.cast_le.mpr hn)
      have h1plus : 1 + (n : ℝ) * d ≤ (1 + d) ^ n := one_add_mul_le_pow (by linarith) n
      have hinv : 1 + d = ρ⁻¹ := by
        unfold d
        field_simp [hρ0]
        ring
      have hpos_den : 0 < δ * d := mul_pos hδ hd_pos
      have hmul : M < (n : ℝ) * (δ * d) := (div_lt_iff₀ hpos_den).mp hn_real
      have hgt : M / δ < (ρ⁻¹) ^ n := by
        rw [← hinv]
        have h1 : M / δ < (n : ℝ) * d := by rw [div_lt_iff₀ hδ]; linarith
        linarith
      rw [inv_pow] at hgt
      have hρn_pos : 0 < ρ ^ n := pow_pos hρ_pos n
      have hstep : M / δ * ρ ^ n < (ρ ^ n)⁻¹ * ρ ^ n := mul_lt_mul_of_pos_right hgt hρn_pos
      rw [inv_mul_cancel₀ (ne_of_gt hρn_pos)] at hstep
      have hstep2 : δ * (M / δ * ρ ^ n) < δ * 1 := mul_lt_mul_of_pos_left hstep hδ
      have hδne : δ ≠ 0 := ne_of_gt hδ
      have hsimp : δ * (M / δ * ρ ^ n) = ρ ^ n * M := by field_simp [hδne]
      have hle_M : ρ ^ n * |θ₀ - thetaPS L μ ε y₀| ≤ ρ ^ n * M := by
        unfold M
        nlinarith [le_of_lt hρn_pos]
      linarith
  have hwit_eq : ∀ n : Nat, (rrmMap 1 (1 / 2) (-2) 0)^[n] 1 = (-(4 / 3 : ℝ)) ^ n := by
    intro n
    have hg := (hgeom 1 (1 / 2) (-2) 0 1 (by norm_num) (by norm_num) (by norm_num) n).1
    have hps0 : thetaPS 1 (1 / 2) (-2) 0 = 0 := by unfold thetaPS; norm_num
    rw [hps0] at hg
    norm_num at hg
    exact hg
  have hwit_alt : ∀ n : Nat,
      ((rrmMap 1 (1 / 2) (-2) 0)^[n] 1) * ((rrmMap 1 (1 / 2) (-2) 0)^[n + 1] 1) < 0 := by
    intro n
    rw [hwit_eq n, hwit_eq (n + 1), pow_succ]
    have hsq_pos : 0 < ((-(4 / 3 : ℝ)) ^ n) ^ 2 :=
      sq_pos_of_ne_zero (pow_ne_zero n (by norm_num))
    nlinarith
  have hwit_unb : ∀ B : ℝ, ∃ n : Nat, B < |(rrmMap 1 (1 / 2) (-2) 0)^[n] 1| := by
    intro B
    obtain ⟨n, hn⟩ := exists_nat_gt (3 * max B 0)
    refine ⟨n, ?_⟩
    rw [hwit_eq n, abs_pow, abs_neg, abs_of_pos (by norm_num : (0 : ℝ) < 4 / 3)]
    have hbern : 1 + (n : ℝ) * (1 / 3 : ℝ) ≤ (1 + (1 / 3 : ℝ)) ^ n :=
      one_add_mul_le_pow (by norm_num) n
    have h43 : (1 : ℝ) + 1 / 3 = 4 / 3 := by norm_num
    rw [h43] at hbern
    have hB : B ≤ max B 0 := le_max_left B 0
    linarith
  exact ⟨hgeom, hconv, ⟨hwit_eq, hwit_alt, hwit_unb⟩⟩

/-! ## 7. FCA Galois Polarity, Chu-Space Artifact–Evaluator Duality & Pipeline DPI -/

/-- Formal Concept Analysis / Chu-space intent operator `A↑`: probes satisfied by all `a ∈ A`. -/
def evalIntent {α β : Type} (I : α → β → Prop) (A : Set α) : Set β :=
  {e | ∀ a ∈ A, I a e}

/-- Formal Concept Analysis / Chu-space extent operator `E↓`: artifacts satisfying all `e ∈ E`. -/
def evalExtent {α β : Type} (I : α → β → Prop) (E : Set β) : Set α :=
  {a | ∀ e ∈ E, I a e}

/-- Closed artifact concept extent `A↑↓`. -/
def artifactClosure {α β : Type} (I : α → β → Prop) (A : Set α) : Set α :=
  evalExtent I (evalIntent I A)

/-- Closed evaluator probe intent `E↓↑`. -/
def probeClosure {α β : Type} (I : α → β → Prop) (E : Set β) : Set β :=
  evalIntent I (evalExtent I E)

/-- Concept-extent lattice generated by an available probe family `E₀`. -/
def generatedExtents {α β : Type} (I : α → β → Prop) (E₀ : Set β) : Set (Set α) :=
  {A | ∃ S : Set β, S ⊆ E₀ ∧ A = evalExtent I S}

/-- **Theorem 29 (FCA Antitone Galois Polarity & Chu-Space Closure Idempotence):**
    For any artifact–evaluator evaluation incidence relation `I : α → β → Prop`,
    `(evalIntent I, evalExtent I)` forms an antitone Galois connection, both `artifactClosure I`
    and `probeClosure I` are extensive, monotone, and idempotent closure operators, and every
    closed extent `(artifactClosure I A, evalIntent I A)` is a formal concept fixed point. -/
theorem fca_galois_polarity_and_closure_idempotence {α β : Type} (I : α → β → Prop) :
    (∀ (A : Set α) (E : Set β), A ⊆ evalExtent I E ↔ E ⊆ evalIntent I A) ∧
    (∀ A₁ A₂ : Set α, A₁ ⊆ A₂ → evalIntent I A₂ ⊆ evalIntent I A₁) ∧
    (∀ E₁ E₂ : Set β, E₁ ⊆ E₂ → evalExtent I E₂ ⊆ evalExtent I E₁) ∧
    (∀ A : Set α, A ⊆ artifactClosure I A) ∧
    (∀ A₁ A₂ : Set α, A₁ ⊆ A₂ → artifactClosure I A₁ ⊆ artifactClosure I A₂) ∧
    (∀ A : Set α, artifactClosure I (artifactClosure I A) = artifactClosure I A) ∧
    (∀ E : Set β, probeClosure I (probeClosure I E) = probeClosure I E) ∧
    (∀ A : Set α, evalIntent I (artifactClosure I A) = evalIntent I A) := by
  have hadj : ∀ (A : Set α) (E : Set β), A ⊆ evalExtent I E ↔ E ⊆ evalIntent I A := by
    intro A E
    constructor
    · intro h e he a ha; exact h ha e he
    · intro h a ha e he; exact h he a ha
  have hantiA : ∀ A₁ A₂ : Set α, A₁ ⊆ A₂ → evalIntent I A₂ ⊆ evalIntent I A₁ :=
    fun _ _ h _ he a ha => he a (h ha)
  have hantiE : ∀ E₁ E₂ : Set β, E₁ ⊆ E₂ → evalExtent I E₂ ⊆ evalExtent I E₁ :=
    fun _ _ h _ ha e he => ha e (h he)
  have hextA : ∀ A : Set α, A ⊆ artifactClosure I A :=
    fun A => (hadj A (evalIntent I A)).mpr (Set.Subset.refl _)
  have hextE : ∀ E : Set β, E ⊆ probeClosure I E :=
    fun E => (hadj (evalExtent I E) E).mp (Set.Subset.refl _)
  have hmonoA : ∀ A₁ A₂ : Set α, A₁ ⊆ A₂ → artifactClosure I A₁ ⊆ artifactClosure I A₂ :=
    fun A₁ A₂ h => hantiE _ _ (hantiA A₁ A₂ h)
  have hfixIntent : ∀ A : Set α, evalIntent I (artifactClosure I A) = evalIntent I A := by
    intro A
    apply Set.Subset.antisymm
    · exact hantiA A (artifactClosure I A) (hextA A)
    · exact hextE (evalIntent I A)
  have hidemA : ∀ A : Set α, artifactClosure I (artifactClosure I A) = artifactClosure I A := by
    intro A
    unfold artifactClosure
    rw [show evalIntent I (evalExtent I (evalIntent I A)) = evalIntent I A from hfixIntent A]
  have hidemE : ∀ E : Set β, probeClosure I (probeClosure I E) = probeClosure I E := by
    intro E
    apply Set.Subset.antisymm
    · have hsub : evalExtent I E ⊆ evalExtent I (probeClosure I E) :=
        (hadj (evalExtent I E) (probeClosure I E)).mpr (Set.Subset.refl _)
      have hsub2 : evalExtent I (probeClosure I E) ⊆ evalExtent I E :=
        hantiE E (probeClosure I E) (hextE E)
      have heq : evalExtent I (probeClosure I E) = evalExtent I E :=
        Set.Subset.antisymm hsub2 hsub
      change evalIntent I (evalExtent I (probeClosure I E)) ⊆ evalIntent I (evalExtent I E)
      rw [heq]
    · exact hextE (probeClosure I E)
  exact ⟨hadj, hantiA, hantiE, hextA, hmonoA, hidemA, hidemE, hfixIntent⟩

/-- **Theorem 30 (External Empirical Probe Strict Lattice Refinement vs. Internal Probe Invariance):**
    Given an evaluation Chu space `I : α → β → Prop` and existing probe set `E₀`:
    (1) **Redundant Internal Probe Invariance:** If a new internal probe `e_int` is logically
        equivalent over all artifacts to a conjunction of existing probes `S₀ ⊆ E₀`, then adding
        `e_int` leaves the entire generated concept-extent lattice identically unchanged; and
    (2) **External Probe Strict Refinement:** If an external probe `e_ext` separates two
        artifacts `a₁, a₂` that are indistinguishable across all probes in `E₀`, then adding
        `e_ext` strictly enlarges the concept-extent lattice with witness `evalExtent I {e_ext}`. -/
theorem fca_external_probe_strict_refinement_and_internal_invariance {α β : Type}
    (I : α → β → Prop) (E₀ : Set β) :
    (∀ (e_int : β) (S₀ : Set β), S₀ ⊆ E₀ → (∀ a : α, I a e_int ↔ ∀ e ∈ S₀, I a e) →
      generatedExtents I (E₀ ∪ {e_int}) = generatedExtents I E₀) ∧
    (∀ (e_ext : β) (a₁ a₂ : α),
      (∀ e ∈ E₀, I a₁ e ↔ I a₂ e) → I a₁ e_ext → ¬ I a₂ e_ext →
      generatedExtents I E₀ ⊆ generatedExtents I (E₀ ∪ {e_ext}) ∧
      evalExtent I {e_ext} ∈ generatedExtents I (E₀ ∪ {e_ext}) ∧
      evalExtent I {e_ext} ∉ generatedExtents I E₀) := by
  constructor
  · intro e_int S₀ hS₀ hent
    apply Set.Subset.antisymm
    · rintro A ⟨S, hSsub, rfl⟩
      by_cases hmem : e_int ∈ S
      · refine ⟨(S \ {e_int}) ∪ S₀, ?_, ?_⟩
        · intro e he
          rcases he with ⟨heS, hene⟩ | heS₀
          · rcases hSsub heS with heE₀ | heeq
            · exact heE₀
            · exact False.elim (hene heeq)
          · exact hS₀ heS₀
        · ext a
          simp only [evalExtent, Set.mem_ofPred_eq, Set.mem_union, Set.mem_sdiff, Set.mem_singleton_iff]
          constructor
          · intro ha e he
            rcases he with ⟨heS, _⟩ | heS₀
            · exact ha e heS
            · exact (hent a).mp (ha e_int hmem) e heS₀
          · intro ha e heS
            by_cases heq : e = e_int
            · subst heq
              exact (hent a).mpr fun e' he' => ha e' (Or.inr he')
            · exact ha e (Or.inl ⟨heS, heq⟩)
      · refine ⟨S, ?_, rfl⟩
        intro e heS
        rcases hSsub heS with heE₀ | heeq
        · exact heE₀
        · exact False.elim (hmem (heeq ▸ heS))
    · rintro A ⟨S, hSsub, rfl⟩
      exact ⟨S, Set.Subset.trans hSsub Set.subset_union_left, rfl⟩
  · intro e_ext a₁ a₂ hind h1 h2
    refine ⟨?_, ?_, ?_⟩
    · rintro A ⟨S, hSsub, rfl⟩
      exact ⟨S, Set.Subset.trans hSsub Set.subset_union_left, rfl⟩
    · refine ⟨{e_ext}, ?_, rfl⟩
      intro e he
      exact Or.inr he
    · rintro ⟨S, hSsub, hEq⟩
      have ha₁ : a₁ ∈ evalExtent I {e_ext} := by
        intro e he
        rw [Set.mem_singleton_iff] at he
        subst he
        exact h1
      have ha₁S : a₁ ∈ evalExtent I S := hEq ▸ ha₁
      have ha₂S : a₂ ∈ evalExtent I S := by
        intro e heS
        exact (hind e (hSsub heS)).mp (ha₁S e heS)
      have ha₂ : a₂ ∈ evalExtent I {e_ext} := hEq.symm ▸ ha₂S
      exact h2 (ha₂ e_ext (Set.mem_singleton e_ext))

/-- Finite-depth multi-layer Markov post-processing pipeline (arbitrary recursive internal
    self-play, critique, or judge composition). -/
def pipelinePushforward {n : Nat} : List (Fin n → Fin n → ℚ) → (Fin n → ℚ) → (Fin n → ℚ)
  | [], p => p
  | K :: Ks, p => pipelinePushforward Ks (pushforward K p)

/-- **Theorem 31 (Zero-Channel Arbitrary Post-Processing Pipeline Invariance):**
    For any finite list `Ks` of Markov kernels on `Fin n`:
    (1) `pipelinePushforward Ks` preserves discrete probability distributions;
    (2) total variation distance contracts monotonically across the entire pipeline
        `TV(p · Ks, q · Ks) ≤ TV(p, q)`; and
    (3) if an external world observation channel is zero-channel (`∀ w₁ w₂, obs w₁ = obs w₂`),
        then any finite-depth internal post-processing pipeline yields identically equal output
        distributions and `TV = 0` across all world states `w₁, w₂`. -/
theorem zero_channel_pipeline_postprocessing_invariance {W : Type} {n : Nat}
    (Ks : List (Fin n → Fin n → ℚ)) (hKs : ∀ K ∈ Ks, IsMarkovKernel K) :
    (∀ p : Fin n → ℚ, IsProbDist p → IsProbDist (pipelinePushforward Ks p)) ∧
    (∀ p q : Fin n → ℚ, tvDist (pipelinePushforward Ks p) (pipelinePushforward Ks q) ≤ tvDist p q) ∧
    (∀ (obs : W → Fin n → ℚ), (∀ w₁ w₂ : W, obs w₁ = obs w₂) → ∀ w₁ w₂ : W,
      pipelinePushforward Ks (obs w₁) = pipelinePushforward Ks (obs w₂) ∧
      tvDist (pipelinePushforward Ks (obs w₁)) (pipelinePushforward Ks (obs w₂)) = 0) := by
  have hprob : ∀ (L : List (Fin n → Fin n → ℚ)), (∀ K ∈ L, IsMarkovKernel K) →
      ∀ p : Fin n → ℚ, IsProbDist p → IsProbDist (pipelinePushforward L p) := by
    intro L
    induction L with
    | nil => intro _ p hp; exact hp
    | cons K rest ih =>
      intro hL p hp
      have hK : IsMarkovKernel K := hL K (by simp)
      have hrest : ∀ K' ∈ rest, IsMarkovKernel K' := fun K' h' => hL K' (by simp [h'])
      exact ih hrest (pushforward K p) (pushforward_isProbDist K p hK hp)
  have htv : ∀ (L : List (Fin n → Fin n → ℚ)), (∀ K ∈ L, IsMarkovKernel K) →
      ∀ p q : Fin n → ℚ,
        tvDist (pipelinePushforward L p) (pipelinePushforward L q) ≤ tvDist p q := by
    intro L
    induction L with
    | nil => intro _ p q; exact le_refl _
    | cons K rest ih =>
      intro hL p q
      have hK : IsMarkovKernel K := hL K (by simp)
      have hrest : ∀ K' ∈ rest, IsMarkovKernel K' := fun K' h' => hL K' (by simp [h'])
      exact le_trans (ih hrest (pushforward K p) (pushforward K q))
        (tv_data_processing_inequality K p q hK)
  refine ⟨hprob Ks hKs, htv Ks hKs, ?_⟩
  intro obs hObs w₁ w₂
  have heq : pipelinePushforward Ks (obs w₁) = pipelinePushforward Ks (obs w₂) := by
    rw [hObs w₁ w₂]
  refine ⟨heq, ?_⟩
  rw [heq]
  unfold tvDist
  simp

/-! ## Phase V Finite-Steepness Supermajority Clarification (R28) -/

section PhaseVFiniteSteepnessRepair

/-- **Phase V Theorem (Finite-`p` Audit Threshold Strictly Below Asymptote `θ`, R28):**
    At supermajority midpoint `θ = 3/4` and quadratic conformity steepness `p = 2`
    (`β = (θ / (1 - θ))^2 = 9`), the external audit fraction `q = 3/5 < 3/4` already
    induces strict global upward drift `q + (1 - q) * z^2 / (z^2 + 9*(1 - z)^2) > z`
    for every `z ∈ [0, 1)`. Thus `θ = 3/4` is the `p → ∞` limit, not a finite-`p` floor. -/
theorem supermajority_finite_p2_strictly_below_asymptote (z : ℚ) (_hz0 : 0 ≤ z) (hz1 : z < 1) :
    let q : ℚ := 3 / 5
    let F : ℚ := z ^ 2 / (z ^ 2 + 9 * (1 - z) ^ 2)
    z < q + (1 - q) * F := by
  dsimp only
  have hDenPos : 0 < z ^ 2 + 9 * (1 - z) ^ 2 := by nlinarith [sq_nonneg z, sq_nonneg (1 - z)]
  have hOneMinus : 0 < 1 - z := sub_pos.2 hz1
  have hQuadPos : 0 < 50 * z ^ 2 - 72 * z + 27 := by
    have hSq : 0 ≤ (5 * z - 18 / 5) ^ 2 := sq_nonneg _
    nlinarith
  have hNumPos : 0 < (3 / 5 - z) * (z ^ 2 + 9 * (1 - z) ^ 2) + (2 / 5) * z ^ 2 := by
    have hFactor :
        (3 / 5 - z) * (z ^ 2 + 9 * (1 - z) ^ 2) + (2 / 5) * z ^ 2 =
          (1 / 5) * (1 - z) * (50 * z ^ 2 - 72 * z + 27) := by ring
    rw [hFactor]
    positivity
  have hDiv : z - 3 / 5 < (2 / 5) * z ^ 2 / (z ^ 2 + 9 * (1 - z) ^ 2) := by
    rw [lt_div_iff₀ hDenPos]
    linarith
  have hRewrite : (1 - (3 : ℚ) / 5) * (z ^ 2 / (z ^ 2 + 9 * (1 - z) ^ 2)) =
      (2 / 5) * z ^ 2 / (z ^ 2 + 9 * (1 - z) ^ 2) := by ring
  linarith

end PhaseVFiniteSteepnessRepair

end Noetarium.Social.CoemergentEvaluation

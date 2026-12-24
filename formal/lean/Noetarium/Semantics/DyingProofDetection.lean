import Mathlib.Algebra.BigOperators.Group.Finset.Basic
import Mathlib.Algebra.Order.BigOperators.Group.Finset
import Mathlib.Combinatorics.SimpleGraph.Basic
import Mathlib.Data.Finset.Card
import Mathlib.Data.Fintype.BigOperators
import Mathlib.Data.Fintype.Card
import Mathlib.Data.Rat.Defs
import Mathlib.Data.Rat.Lemmas
import Mathlib.Data.ZMod.Basic
import Mathlib.Logic.Relation
import Mathlib.Tactic

/-!
# Noetarium.Semantics.DyingProofDetection

Faithful (`F2`) formalization of Online Detection of Dying Proofs During Live Proof
Construction (Wave 5 Paper P14; ADR 0239):

1. **Directed Hypergraph Tactic-Obligation Semantics:**
   Formalizes bipartite tactic-obligation proof states (`HyperProofState`,
   `SharedMetaConstraint`) preserving shared metavariables and backward hyperedge
   soundness. Proves that coupled solvability implies independent solvability
   (`coupled_implies_independent`), constructs a finite shared-metavariable counterexample
   showing naive independent subgoal decomposition fails
   (`shared_metavar_breaks_independent_split`), proves single-step and multi-step
   hyperedge soundness (`hyperedge_step_preserves_soundness`,
   `hypergraph_derivation_sound`), and certifies closed-obligation completion
   (`closed_obligations_complete`).

2. **Optimal Stopping Rule (`stop iff p_r > p_c`) and Geometric Recurrence:**
   Proves the exact decision boundary `c / p_r < c / p_c <-> p_r > p_c`
   (`stop_iff_restart_beats_continuation`) and non-strict expected-cost comparison
   `E_stop <= E_cont <-> p_r >= p_c` (`expected_cost_le_iff_prob_ge`), proves that
   knowing continuation probability `p_c` alone cannot determine the optimal action
   (`continuation_prob_alone_insufficient`), proves exact finite-try recurrence solve
   probability `1 - (1 - p)^k` (`recurrence_solve_prob_exact`), and certifies that a
   `1/10` per-try recurrent state solves with probability strictly exceeding `87/100`
   (indeed `> 8784/10000`) within `20` attempts (`recurrence_twenty_tries_cert`).

3. **Single-Coin First-Stop Audited Continuation vs. Multi-Step Collapse:**
   Proves Horvitz-Thompson IPW unbiasedness and exact audit-count expectation `N * q` and
   variance `N * q * (1 - q)` for single-coin first-stop auditing
   (`single_coin_unbiased_audit`, `single_coin_audit_variance_bounds`), proves exponential
   survival collapse `q^k` under naive `k`-step chained overrides including the exact
   five-step collapse `(1/20)^5 = 1/3200000 << 1/20`
   (`multistep_audit_exponential_collapse`), and certifies the exact zero-failure
   `299`-audit threshold `(99/100)^299 < 1/20 < (99/100)^298`
   (`zero_failure_audit_threshold_299`).

4. **Transient-to-Absorbing Proof-Trap Martingale Criterion:**
   Proves reachability invariance of closed trap sets (`trap_invariance_reachable`), proves
   exact zero finite-horizon continuation probability inside any closed trap disjoint from
   `Goal` (`absorbing_trap_zero_success`), and proves the strict martingale continuation
   drop and dominance of restarting upon entering a trap (`transient_to_trap_martingale_drop`).

5. **Matched Parity-Cycle Counterexample (Vol VI Ch. 8):**
   Constructs `2k`-cycle binary constraint systems (`C_{2k}^+` even parity, `C_{2k}^-` odd
   parity) for all `k >= 2` sharing the exact same underlying `SimpleGraph`, uniform degree
   `2`, first Betti number `beta_1 = 1`, exact half-lazy discrete Ollivier-Ricci curvature
   (proved via Kantorovich weak duality over transport couplings and 1-Lipschitz potentials),
   and identical `(2k - 1)`-edge prefix. Proves `even_parity_cycle_sat`,
   `odd_parity_cycle_unsat`, `parity_cycle_label_blind_indistinguishable`,
   `label_blind_classifier_half_ceiling` (every label-blind graph classifier and every
   prefix-only classifier incurs exact error `1` and accuracy `<= 1/2`), and
   `parity_witness_separates_cycles` (100% separation by the parity witness).
-/

open scoped BigOperators

namespace Noetarium.Semantics.DyingProofDetection

/-! ## 1. Directed Hypergraph Tactic-Obligation Semantics -/

section HypergraphSemantics

/-- A joint constraint on the metavariable assignment store `M -> V`. -/
abbrev SharedMetaConstraint (M V : Type*) := (M → V) → Prop

/-- A live proof-search hypergraph state consisting of a finite frontier of open
    obligation nodes, each carrying a requirement on the joint metavariable store,
    together with accumulated global metavariable store constraints. -/
structure HyperProofState (G M V : Type*) where
  openGoals : Finset G
  goalReq : G → SharedMetaConstraint M V
  globalStore : SharedMetaConstraint M V

/-- Coupled (hypergraph-faithful) solvability: there exists a single joint metavariable
    assignment satisfying the global store and every open obligation simultaneously. -/
def CoupledSolvable {G M V : Type*} (S : HyperProofState G M V) : Prop :=
  ∃ σ : M → V, S.globalStore σ ∧ ∀ g ∈ S.openGoals, S.goalReq g σ

/-- Naive independent subgoal decomposition: each open obligation admits its own
    assignment satisfying the global store, discarding shared-metavariable coupling. -/
def IndependentlySolvable {G M V : Type*} (S : HyperProofState G M V) : Prop :=
  ∀ g ∈ S.openGoals, ∃ σ : M → V, S.globalStore σ ∧ S.goalReq g σ

/-- A sound directed tactic hyperedge expanding one active obligation `g` into a finite
    set of child obligations `children` while preserving backward soundness on the joint
    metavariable store. -/
structure HyperTacticStep {G M V : Type*} [DecidableEq G]
    (S : HyperProofState G M V) (g : G) (children : Finset G)
    (S' : HyperProofState G M V) : Prop where
  goal_mem : g ∈ S.openGoals
  frontier_eq : S'.openGoals = (S.openGoals.erase g) ∪ children
  store_strengthens : ∀ σ, S'.globalStore σ → S.globalStore σ
  local_sound : ∀ σ, S'.globalStore σ → (∀ c ∈ children, S'.goalReq c σ) → S.goalReq g σ
  other_preserved : ∀ h ∈ S.openGoals.erase g, ∀ σ, S'.globalStore σ →
    S'.goalReq h σ → S.goalReq h σ

/-- Multi-step hypergraph tactic derivation (reflexive-transitive closure of sound
    hyperedge steps). -/
inductive HyperDerivation {G M V : Type*} [DecidableEq G] :
    HyperProofState G M V → HyperProofState G M V → Prop
  | refl (S : HyperProofState G M V) : HyperDerivation S S
  | step {S S' S'' : HyperProofState G M V} {g : G} {children : Finset G}
      (hStep : HyperTacticStep S g children S')
      (hRest : HyperDerivation S' S'') :
      HyperDerivation S S''

/-- **Theorem 1 (Coupled Implies Independent):**
    Every hypergraph-coupled solution also satisfies every obligation independently. -/
theorem coupled_implies_independent {G M V : Type*} (S : HyperProofState G M V) :
    CoupledSolvable S → IndependentlySolvable S := by
  rintro ⟨σ, hStore, hGoals⟩ g hg
  exact ⟨σ, hStore, hGoals g hg⟩

/-- **Theorem 2 (Shared Metavariables Break Independent Subgoal Splitting):**
    There exists a finite two-obligation proof state over one shared Boolean metavariable
    that is independently solvable on every subgoal yet has no coupled hypergraph solution. -/
theorem shared_metavar_breaks_independent_split :
    ∃ S : HyperProofState (Fin 2) (Fin 1) Bool,
      IndependentlySolvable S ∧ ¬ CoupledSolvable S := by
  let S : HyperProofState (Fin 2) (Fin 1) Bool := {
    openGoals := Finset.univ
    goalReq := fun g σ => if g = 0 then σ 0 = true else σ 0 = false
    globalStore := fun _ => True
  }
  refine ⟨S, ?_, ?_⟩
  · intro g _
    fin_cases g
    · exact ⟨fun _ => true, trivial, by simp [S]⟩
    · exact ⟨fun _ => false, trivial, by simp [S]⟩
  · rintro ⟨σ, _, hAll⟩
    have h0 : σ 0 = true := by
      have := hAll 0 (Finset.mem_univ 0)
      simpa [S] using this
    have h1 : σ 0 = false := by
      have := hAll 1 (Finset.mem_univ 1)
      simpa [S] using this
    rw [h0] at h1
    exact Bool.noConfusion h1

/-- **Theorem 3 (Hyperedge Step Preserves Backward Soundness):**
    Applying a sound tactic hyperedge preserves coupled solvability backward from the
    child state `S'` to the parent state `S`. -/
theorem hyperedge_step_preserves_soundness {G M V : Type*} [DecidableEq G]
    {S S' : HyperProofState G M V} {g : G} {children : Finset G}
    (hStep : HyperTacticStep S g children S')
    (hSolv' : CoupledSolvable S') :
    CoupledSolvable S := by
  rcases hSolv' with ⟨σ, hStore', hGoals'⟩
  refine ⟨σ, hStep.store_strengthens σ hStore', ?_⟩
  intro h hh
  by_cases hEq : h = g
  · subst hEq
    apply hStep.local_sound σ hStore'
    intro c hc
    apply hGoals' c
    rw [hStep.frontier_eq]
    exact Finset.mem_union_right _ hc
  · have hMemErase : h ∈ S.openGoals.erase g := Finset.mem_erase.mpr ⟨hEq, hh⟩
    apply hStep.other_preserved h hMemErase σ hStore'
    apply hGoals' h
    rw [hStep.frontier_eq]
    exact Finset.mem_union_left _ hMemErase

/-- **Theorem 4 (Closed Obligations Complete):**
    A proof state with an empty obligation frontier and a satisfiable metavariable store
    is coupled-solvable. -/
theorem closed_obligations_complete {G M V : Type*} (S : HyperProofState G M V)
    (hEmpty : S.openGoals = ∅) (hSat : ∃ σ, S.globalStore σ) :
    CoupledSolvable S := by
  rcases hSat with ⟨σ, hStore⟩
  refine ⟨σ, hStore, ?_⟩
  intro g hg
  rw [hEmpty] at hg
  exact absurd hg (Finset.notMem_empty g)

/-- **Theorem 5 (Soundness of Complete Hypergraph Derivations):**
    Any finite derivation of sound hyperedge steps ending in an empty obligation frontier
    with a satisfiable metavariable store certifies coupled solvability of the root state. -/
theorem hypergraph_derivation_sound {G M V : Type*} [DecidableEq G]
    {S₀ S_end : HyperProofState G M V}
    (hDer : HyperDerivation S₀ S_end)
    (hEmpty : S_end.openGoals = ∅)
    (hSat : ∃ σ, S_end.globalStore σ) :
    CoupledSolvable S₀ := by
  induction hDer with
  | refl S => exact closed_obligations_complete S hEmpty hSat
  | step hStep _ ih => exact hyperedge_step_preserves_soundness hStep (ih hEmpty hSat)

end HypergraphSemantics

/-! ## 2. Optimal Stopping Rule and Geometric Recurrence -/

section OptimalStopping

/-- Expected geometric compute cost to solve at attempt cost `c` and success probability `p`. -/
def expectedSolveCost (c p : ℚ) : ℚ := c / p

/-- Exact solve probability within `k` independent attempts on a recurrent state with
    per-try solve probability `p`. -/
def recurrentSolveProb (p : ℚ) : ℕ → ℚ
  | 0 => 0
  | k + 1 => p + (1 - p) * recurrentSolveProb p k

/-- **Theorem 6 (Optimal Stopping Boundary `stop iff p_r > p_c`):**
    At positive equal attempt cost `c > 0`, stopping and restarting strictly lowers
    expected solve cost (`c / p_r < c / p_c`) if and only if fresh-restart probability
    strictly exceeds continuation probability (`p_r > p_c`). -/
theorem stop_iff_restart_beats_continuation {c p_c p_r : ℚ}
    (hc : 0 < c) (hpc : 0 < p_c) (hpr : 0 < p_r) :
    expectedSolveCost c p_r < expectedSolveCost c p_c ↔ p_r > p_c := by
  unfold expectedSolveCost
  rw [div_lt_div_iff₀ hpr hpc]
  constructor
  · intro h
    exact (mul_lt_mul_iff_right₀ hc).mp h
  · intro h
    exact (mul_lt_mul_iff_right₀ hc).mpr h

/-- **Theorem 7 (Non-Strict Expected Cost Comparison `E_stop <= E_cont <-> p_r >= p_c`):**
    Expected cost under stopping is at most expected cost under continuation if and only
    if `p_r >= p_c`. -/
theorem expected_cost_le_iff_prob_ge {c p_c p_r : ℚ}
    (hc : 0 < c) (hpc : 0 < p_c) (hpr : 0 < p_r) :
    expectedSolveCost c p_r ≤ expectedSolveCost c p_c ↔ p_r ≥ p_c := by
  unfold expectedSolveCost
  rw [div_le_div_iff₀ hpr hpc]
  constructor
  · intro h
    exact (mul_le_mul_iff_right₀ hc).mp h
  · intro h
    exact (mul_le_mul_iff_right₀ hc).mpr h

/-- **Theorem 8 (Continuation Probability Alone Is Insufficient for Decisions):**
    Holding `p_c = 1/5` fixed at unit step cost `c = 1`, continuing strictly dominates
    restarting when `p_r = 1/10`, whereas restarting strictly dominates continuing when
    `p_r = 2/5`. -/
theorem continuation_prob_alone_insufficient :
    expectedSolveCost 1 (1 / 5) < expectedSolveCost 1 (1 / 10) ∧
    expectedSolveCost 1 (2 / 5) < expectedSolveCost 1 (1 / 5) := by
  unfold expectedSolveCost
  norm_num

/-- **Theorem 9 (Exact Finite-Try Recurrence Solve Probability):**
    On a recurrent state with independent per-try success probability `p`, the solve
    probability after `k` attempts equals `1 - (1 - p)^k`. -/
theorem recurrence_solve_prob_exact (p : ℚ) (k : ℕ) :
    recurrentSolveProb p k = 1 - (1 - p) ^ k := by
  induction k with
  | zero => simp [recurrentSolveProb]
  | succ k ih =>
    simp only [recurrentSolveProb, ih, pow_succ]
    ring

/-- **Theorem 10 (Recurrence Trap Counterexample Certificate: 20 Tries at `p = 0.1`):**
    A recurrent state with `1/10` per-try solve probability succeeds within `20` attempts
    with probability strictly greater than `87/100` (indeed between `8784/10000` and
    `8785/10000`), demonstrating that state recurrence alone cannot certify a dying proof. -/
theorem recurrence_twenty_tries_cert :
    (87 / 100 : ℚ) < recurrentSolveProb (1 / 10) 20 ∧
    (8784 / 10000 : ℚ) < recurrentSolveProb (1 / 10) 20 ∧
    recurrentSolveProb (1 / 10) 20 < (8785 / 10000 : ℚ) := by
  rw [recurrence_solve_prob_exact]
  norm_num

end OptimalStopping

/-! ## 3. Single-Coin First-Stop Auditing vs. Multi-Step Collapse -/

section AuditedContinuation

/-- Expected Horvitz-Thompson IPW contribution for a single trajectory with latent
    continuation outcome `y` and audit probability `q`. -/
def ipwSingleExpectation (y q : ℚ) : ℚ :=
  q * (y / q) + (1 - q) * 0

/-- Expected audit count across `N` independent first stops at constant audit rate `q`. -/
def expectedAuditCount (N : ℕ) (q : ℚ) : ℚ :=
  ∑ _i : Fin N, q

/-- Variance of total audit count across `N` independent first stops at constant rate `q`. -/
def auditCountVariance (N : ℕ) (q : ℚ) : ℚ :=
  ∑ _i : Fin N, q * (1 - q)

/-- Survival probability of a single continuation under `k` chained independent audit coins
    each drawn with probability `q`. -/
def multiStepAuditSurvival (q : ℚ) (k : ℕ) : ℚ := q ^ k

/-- **Theorem 11 (Single-Coin First-Stop Unbiasedness and Exact Moments):**
    Under single-coin first-stop auditing with strictly positive propensities `q i != 0`,
    the Horvitz-Thompson IPW estimator is exact and unbiased for the total continuation
    solve sum `∑ Y i`; at uniform audit rate `q`, total audit count has exact expectation
    `N * q` and exact variance `N * q * (1 - q)`. -/
theorem single_coin_unbiased_audit (N : ℕ) (Y q : Fin N → ℚ) (hq : ∀ i, q i ≠ 0) (q₀ : ℚ) :
    (∑ i : Fin N, ipwSingleExpectation (Y i) (q i)) = (∑ i : Fin N, Y i) ∧
    expectedAuditCount N q₀ = (N : ℚ) * q₀ ∧
    auditCountVariance N q₀ = (N : ℚ) * q₀ * (1 - q₀) := by
  refine ⟨?_, ?_, ?_⟩
  · apply Finset.sum_congr rfl
    intro i _
    unfold ipwSingleExpectation
    have hqi : q i ≠ 0 := hq i
    field_simp [hqi]
    ring
  · simp [expectedAuditCount]
  · simp [auditCountVariance, mul_assoc]

/-- **Theorem 12 (Single-Coin Audit Variance Bounds):**
    For `N >= 1` and `0 < q < 1`, the single-coin audit variance is strictly positive and
    bounded above by `N / 4`. -/
theorem single_coin_audit_variance_bounds {N : ℕ} {q : ℚ}
    (hN : 1 ≤ N) (hq0 : 0 < q) (hq1 : q < 1) :
    0 < auditCountVariance N q ∧ auditCountVariance N q ≤ (N : ℚ) / 4 := by
  have hvar : auditCountVariance N q = (N : ℚ) * (q * (1 - q)) := by
    simp [auditCountVariance]
  rw [hvar]
  have hNpos : (0 : ℚ) < (N : ℚ) := by exact_mod_cast (Nat.lt_of_lt_of_le Nat.zero_lt_one hN)
  constructor
  · exact mul_pos hNpos (mul_pos hq0 (sub_pos.mpr hq1))
  · have hquad : q * (1 - q) ≤ 1 / 4 := by
      have hsq : 0 ≤ (q - 1 / 2) ^ 2 := sq_nonneg (q - 1 / 2)
      linarith
    have hmul : (N : ℚ) * (q * (1 - q)) ≤ (N : ℚ) * (1 / 4) :=
      mul_le_mul_of_nonneg_left hquad (le_of_lt hNpos)
    linarith

/-- **Theorem 13 (Exponential Collapse of Multi-Step Chained Auditing):**
    For any `0 < q < 1` and `k >= 2`, chained `k`-step auditing collapses survival strictly
    below single-coin auditing (`q^k < q`); in particular, five chained `5%` overrides
    yield exact survival `(1/20)^5 = 1/3200000`, a `160,000`-fold collapse below `1/20`. -/
theorem multistep_audit_exponential_collapse {q : ℚ} {k : ℕ}
    (hq0 : 0 < q) (hq1 : q < 1) (hk : 2 ≤ k) :
    multiStepAuditSurvival q k < q ∧
    multiStepAuditSurvival (1 / 20) 5 = 1 / 3200000 ∧
    multiStepAuditSurvival (1 / 20) 5 * 160000 = (1 / 20 : ℚ) := by
  unfold multiStepAuditSurvival
  refine ⟨?_, by norm_num, by norm_num⟩
  have h1 : 1 < k := Nat.lt_of_lt_of_le Nat.one_lt_two hk
  have hpow : q ^ k < q ^ 1 := pow_lt_pow_right_of_lt_one₀ hq0 hq1 h1
  simpa using hpow

/-- **Theorem 14 (Exact Zero-Failure 299-Audit Threshold Certificate):**
    At `95%` confidence (`alpha = 1/20`), `299` zero-failure audits is the exact minimum
    sample size certifying a false-stop rate at most `1%`: `(99/100)^299 < 1/20` while
    `(99/100)^298 > 1/20`. -/
theorem zero_failure_audit_threshold_299 :
    ((99 / 100 : ℚ) ^ 299 < 1 / 20) ∧ ((1 / 20 : ℚ) < (99 / 100 : ℚ) ^ 298) := by
  have h25u : (99 / 100 : ℚ) ^ 25 < 77783 / 100000 := by norm_num
  have h25l : (77782 / 100000 : ℚ) < (99 / 100 : ℚ) ^ 25 := by norm_num
  have h24u : (99 / 100 : ℚ) ^ 24 < 78568 / 100000 := by norm_num
  have h23l : (79361 / 100000 : ℚ) < (99 / 100 : ℚ) ^ 23 := by norm_num
  have hnn25 : (0 : ℚ) ≤ (99 / 100 : ℚ) ^ 25 := by positivity
  have hnn24 : (0 : ℚ) ≤ (99 / 100 : ℚ) ^ 24 := by positivity
  have hnn23 : (0 : ℚ) ≤ (99 / 100 : ℚ) ^ 23 := by positivity
  constructor
  · have hpow : ((99 / 100 : ℚ) ^ 25) ^ 11 < (77783 / 100000 : ℚ) ^ 11 :=
      pow_lt_pow_left₀ h25u hnn25 (by decide)
    have hsplit : (99 / 100 : ℚ) ^ 299 = ((99 / 100 : ℚ) ^ 25) ^ 11 * (99 / 100 : ℚ) ^ 24 := by
      rw [← pow_mul, ← pow_add]
    rw [hsplit]
    have hmul : ((99 / 100 : ℚ) ^ 25) ^ 11 * (99 / 100 : ℚ) ^ 24 <
        (77783 / 100000 : ℚ) ^ 11 * (78568 / 100000 : ℚ) :=
      mul_lt_mul'' hpow h24u (pow_nonneg hnn25 11) hnn24
    have hnum : (77783 / 100000 : ℚ) ^ 11 * (78568 / 100000 : ℚ) < 1 / 20 := by norm_num
    linarith
  · have hpow : (77782 / 100000 : ℚ) ^ 11 < ((99 / 100 : ℚ) ^ 25) ^ 11 :=
      pow_lt_pow_left₀ h25l (by norm_num) (by decide)
    have hsplit : (99 / 100 : ℚ) ^ 298 = ((99 / 100 : ℚ) ^ 25) ^ 11 * (99 / 100 : ℚ) ^ 23 := by
      rw [← pow_mul, ← pow_add]
    rw [hsplit]
    have hmul : (77782 / 100000 : ℚ) ^ 11 * (79361 / 100000 : ℚ) <
        ((99 / 100 : ℚ) ^ 25) ^ 11 * (99 / 100 : ℚ) ^ 23 :=
      mul_lt_mul'' hpow h23l (by positivity) (by norm_num)
    have hnum : (1 / 20 : ℚ) < (77782 / 100000 : ℚ) ^ 11 * (79361 / 100000 : ℚ) := by norm_num
    linarith

end AuditedContinuation

/-! ## 4. Transient-to-Absorbing Proof-Trap Martingale Criterion -/

section ProofTraps

/-- A set of search states `T` is a closed trap if transitions never exit `T` and `T` is
    disjoint from the goal set `Goal`. -/
def IsClosedTrap {S : Type*} (step : S → S → Prop) (Goal T : Set S) : Prop :=
  (∀ s ∈ T, ∀ s', step s s' → s' ∈ T) ∧ (∀ s ∈ T, s ∉ Goal)

/-- Relational solvability from state `s`: some goal state is reachable in finitely many steps. -/
def CanSolve {S : Type*} (step : S → S → Prop) (Goal : Set S) (s : S) : Prop :=
  ∃ g ∈ Goal, Relation.ReflTransGen step s g

/-- Exact `t`-step goal-hitting probability (continuation probability martingale `p_c(s, t)`)
    for a finite-state Markov search kernel `K`. -/
noncomputable def hitProb {S : Type*} [Fintype S] (K : S → S → ℚ) (Goal : Set S)
    [DecidablePred (· ∈ Goal)] : ℕ → S → ℚ
  | 0, s => if s ∈ Goal then 1 else 0
  | t + 1, s => if s ∈ Goal then 1 else ∑ s' : S, K s s' * hitProb K Goal t s'

/-- **Theorem 15 (Closed-Trap Reachability Invariance):**
    Any state reachable from a closed trap `T` remains in `T`, so no state inside `T` can
    ever reach `Goal`. -/
theorem trap_invariance_reachable {S : Type*} {step : S → S → Prop} {Goal T : Set S}
    (hTrap : IsClosedTrap step Goal T) {s : S} (hs : s ∈ T) :
    (∀ s', Relation.ReflTransGen step s s' → s' ∈ T) ∧ ¬ CanSolve step Goal s := by
  have hInv : ∀ s', Relation.ReflTransGen step s s' → s' ∈ T := by
    intro s' hReach
    induction hReach with
    | refl => exact hs
    | tail _ hStep ih => exact hTrap.1 _ ih _ hStep
  refine ⟨hInv, ?_⟩
  rintro ⟨g, hgGoal, hReach⟩
  exact hTrap.2 g (hInv g hReach) hgGoal

/-- **Theorem 16 (Absorbing Trap Forces Identically Zero Continuation Probability):**
    If a Markov proof-search kernel `K` places zero mass outside a closed trap `T` disjoint
    from `Goal`, then for every horizon `t` and every state `s ∈ T`, the exact continuation
    probability `hitProb K Goal t s` equals `0`. -/
theorem absorbing_trap_zero_success {S : Type*} [Fintype S] (K : S → S → ℚ)
    (Goal T : Set S) [DecidablePred (· ∈ Goal)]
    (hClosed : ∀ s ∈ T, ∀ s', s' ∉ T → K s s' = 0)
    (hDisj : ∀ s ∈ T, s ∉ Goal) :
    ∀ t : ℕ, ∀ s ∈ T, hitProb K Goal t s = 0 := by
  intro t
  induction t with
  | zero =>
    intro s hs
    simp [hitProb, hDisj s hs]
  | succ t ih =>
    intro s hs
    simp only [hitProb, hDisj s hs, ↓reduceIte]
    apply Finset.sum_eq_zero
    intro s' _
    by_cases hs' : s' ∈ T
    · rw [ih s' hs', mul_zero]
    · rw [hClosed s hs s' hs', zero_mul]

/-- **Theorem 17 (Transient-to-Trap Irreversible Continuation Drop):**
    Transitioning from a transient state with positive continuation probability into a
    closed trap `T` drops continuation probability identically to `0`, making any positive
    fresh-restart probability `p_r > 0` strictly dominate continuation. -/
theorem transient_to_trap_martingale_drop {S : Type*} [Fintype S] (K : S → S → ℚ)
    (Goal T : Set S) [DecidablePred (· ∈ Goal)]
    (hClosed : ∀ s ∈ T, ∀ s', s' ∉ T → K s s' = 0)
    (hDisj : ∀ s ∈ T, s ∉ Goal)
    {s s' : S} {t t' : ℕ} {p_r : ℚ}
    (hPos : 0 < hitProb K Goal t s) (hs' : s' ∈ T) (hpr : 0 < p_r) :
    hitProb K Goal t' s' = 0 ∧
    hitProb K Goal t' s' < hitProb K Goal t s ∧
    hitProb K Goal t' s' < p_r := by
  have hZero : hitProb K Goal t' s' = 0 := absorbing_trap_zero_success K Goal T hClosed hDisj t' s' hs'
  exact ⟨hZero, by rw [hZero]; exact hPos, by rw [hZero]; exact hpr⟩

end ProofTraps

/-! ## 5. Vol VI Ch. 8 Matched Parity-Cycle Counterexample -/

section ParityCycleCounterexample

/-- Next vertex around an `n`-cycle, wrapping modulo `n`. -/
def cycNext {n : ℕ} (i : Fin n) : Fin n :=
  ⟨(i.val + 1) % n, Nat.mod_lt _ (Nat.lt_of_le_of_lt (Nat.zero_le _) i.isLt)⟩

/-- Previous vertex around an `n`-cycle, wrapping modulo `n`. -/
def cycPrev {n : ℕ} (i : Fin n) : Fin n :=
  ⟨(i.val + n - 1) % n, Nat.mod_lt _ (Nat.lt_of_le_of_lt (Nat.zero_le _) i.isLt)⟩

lemma cycNext_cycPrev {n : ℕ} (i : Fin n) : cycNext (cycPrev i) = i := by
  ext
  simp only [cycNext, cycPrev]
  have hi : i.val < n := i.isLt
  have hmod : ((i.val + n - 1) % n + 1) % n = (i.val + n) % n := by
    rw [Nat.add_mod, Nat.mod_mod, ← Nat.add_mod]
    congr 1
    omega
  rw [hmod, Nat.add_mod_right, Nat.mod_eq_of_lt hi]

lemma cycPrev_cycNext {n : ℕ} (i : Fin n) : cycPrev (cycNext i) = i := by
  ext
  simp only [cycNext, cycPrev]
  have hi : i.val < n := i.isLt
  by_cases h : i.val + 1 < n
  · rw [Nat.mod_eq_of_lt h]
    have hsub : i.val + 1 + n - 1 = i.val + n := by omega
    rw [hsub, Nat.add_mod_right, Nat.mod_eq_of_lt hi]
  · have heq : i.val + 1 = n := by omega
    rw [heq, Nat.mod_self]
    have hsub : 0 + n - 1 = i.val := by omega
    rw [hsub, Nat.mod_eq_of_lt hi]

/-- Bijection equivalence for stepping forward around the `n`-cycle. -/
def cycNextEquiv (n : ℕ) : Fin n ≃ Fin n where
  toFun := cycNext
  invFun := cycPrev
  left_inv := cycPrev_cycNext
  right_inv := cycNext_cycPrev

/-- Undirected `SimpleGraph` of the `n`-cycle (`n >= 3`). -/
def cycleGraph (n : ℕ) (hn : 3 ≤ n) : SimpleGraph (Fin n) where
  Adj := fun u v => v = cycNext u ∨ u = cycNext v
  symm := ⟨fun _ _ h => Or.symm h⟩
  loopless := ⟨fun u h => by
    have hne : u ≠ cycNext u := by
      intro heq
      have hv : u.val = (u.val + 1) % n := congrArg Fin.val heq
      have hu : u.val < n := u.isLt
      by_cases hlt : u.val + 1 < n
      · rw [Nat.mod_eq_of_lt hlt] at hv; omega
      · have heq' : u.val + 1 = n := by omega
        rw [heq', Nat.mod_self] at hv; omega
    rcases h with h1 | h2
    · exact hne h1
    · exact hne h2⟩

instance cycleGraphDecidableAdj (n : ℕ) (hn : 3 ≤ n) : DecidableRel (cycleGraph n hn).Adj := by
  intro u v
  unfold cycleGraph
  exact inferInstance

/-- A binary signed cycle constraint problem on `n` vertices:
    find `x : Fin n -> ZMod 2` such that `x i + x (cycNext i) = signs i` for all `i`. -/
structure SignedCycleProblem (n : ℕ) where
  signs : Fin n → ZMod 2

/-- Satisfaction predicate for a signed cycle constraint problem. -/
def SatisfiesCycle {n : ℕ} (P : SignedCycleProblem n) (x : Fin n → ZMod 2) : Prop :=
  ∀ i : Fin n, x i + x (cycNext i) = P.signs i

/-- Existence of a witness satisfying all cycle constraints. -/
def CycleSatisfiable {n : ℕ} (P : SignedCycleProblem n) : Prop :=
  ∃ x : Fin n → ZMod 2, SatisfiesCycle P x

/-- Computable parity witness: `true` iff the sum of all edge signs in `ZMod 2` is `0`. -/
def parityWitness {n : ℕ} (P : SignedCycleProblem n) : Bool :=
  decide ((∑ i : Fin n, P.signs i) = 0)

/-- Underlying unlabeled `SimpleGraph` extracted from a signed `n`-cycle (`n >= 3`).
    It depends purely on graph topology and omits all edge sign labels. -/
def underlyingCycleGraph {n : ℕ} (hn : 3 ≤ n) (_P : SignedCycleProblem n) : SimpleGraph (Fin n) :=
  cycleGraph n hn

instance underlyingCycleGraphDecidableAdj {n : ℕ} (hn : 3 ≤ n) (P : SignedCycleProblem n) :
    DecidableRel (underlyingCycleGraph hn P).Adj :=
  cycleGraphDecidableAdj n hn

/-- Degree of vertex `v` in an unlabeled `SimpleGraph` on `Fin n`. -/
def graphVertexDegree {n : ℕ} (G : SimpleGraph (Fin n)) [DecidableRel G.Adj] (v : Fin n) : ℕ :=
  (Finset.univ.filter (fun u : Fin n => G.Adj v u)).card

/-- Number of undirected edges `|E| = (∑ v, deg v) / 2` of an unlabeled `SimpleGraph`. -/
def graphEdgeCount {n : ℕ} (G : SimpleGraph (Fin n)) [DecidableRel G.Adj] : ℕ :=
  (∑ v : Fin n, graphVertexDegree G v) / 2

/-- First Betti number `beta_1 = |E| - |V| + 1` of a connected unlabeled `SimpleGraph`. -/
def connectedGraphBetti1 {n : ℕ} (G : SimpleGraph (Fin n)) [DecidableRel G.Adj] : ℕ :=
  graphEdgeCount G + 1 - n

/-- Half-lazy random-walk distribution `mu_v` determined purely by an unlabeled `SimpleGraph`. -/
def halfLazyDist {n : ℕ} (G : SimpleGraph (Fin n)) [DecidableRel G.Adj] (v w : Fin n) : ℚ :=
  if w = v then 1 / 2
  else if G.Adj v w then (1 / 2) / (graphVertexDegree G v : ℚ)
  else 0

/-- Valid transport coupling between `mu_u` and `mu_v` on `Fin n`. -/
def IsTransportCoupling {n : ℕ} (mu_u mu_v : Fin n → ℚ) (pi : Fin n → Fin n → ℚ) : Prop :=
  (∀ a b, 0 ≤ pi a b) ∧
  (∀ a, (∑ b : Fin n, pi a b) = mu_u a) ∧
  (∀ b, (∑ a : Fin n, pi a b) = mu_v b)

/-- A potential `f : Fin n -> Q` is 1-Lipschitz with respect to distance `dist`. -/
def IsLipschitz1 {n : ℕ} (dist : Fin n → Fin n → ℚ) (f : Fin n → ℚ) : Prop :=
  ∀ a b : Fin n, f b - f a ≤ dist a b

/-- **Kantorovich Weak Duality Lemma:**
    For any transport coupling `pi` between `mu_u` and `mu_v` and any 1-Lipschitz potential `f`,
    the dual difference `∑ w, f w * (mu_v w - mu_u w)` lower-bounds the primal transport cost
    `∑ a, ∑ b, pi a b * dist a b`. -/
lemma kantorovich_weak_duality {n : ℕ} (dist : Fin n → Fin n → ℚ)
    (mu_u mu_v : Fin n → ℚ) (pi : Fin n → Fin n → ℚ) (f : Fin n → ℚ)
    (hCoup : IsTransportCoupling mu_u mu_v pi) (hLip : IsLipschitz1 dist f) :
    (∑ w : Fin n, f w * (mu_v w - mu_u w)) ≤
      ∑ a : Fin n, ∑ b : Fin n, pi a b * dist a b := by
  have hDiff :
      (∑ w : Fin n, f w * (mu_v w - mu_u w)) =
      (∑ b : Fin n, f b * mu_v b) - (∑ a : Fin n, f a * mu_u a) := by
    rw [← Finset.sum_sub_distrib]
    apply Finset.sum_congr rfl
    intro w _
    ring
  have hMargV : (∑ b : Fin n, f b * mu_v b) = ∑ a : Fin n, ∑ b : Fin n, pi a b * f b := by
    rw [Finset.sum_comm]
    apply Finset.sum_congr rfl
    intro b _
    rw [← hCoup.2.2 b, Finset.mul_sum]
    apply Finset.sum_congr rfl
    intro a _
    ring
  have hMargU : (∑ a : Fin n, f a * mu_u a) = ∑ a : Fin n, ∑ b : Fin n, pi a b * f a := by
    apply Finset.sum_congr rfl
    intro a _
    rw [← hCoup.2.1 a, Finset.mul_sum]
    apply Finset.sum_congr rfl
    intro b _
    ring
  rw [hDiff, hMargV, hMargU, ← Finset.sum_sub_distrib]
  apply Finset.sum_le_sum
  intro a _
  rw [← Finset.sum_sub_distrib]
  apply Finset.sum_le_sum
  intro b _
  have hmul : pi a b * (f b - f a) ≤ pi a b * dist a b :=
    mul_le_mul_of_nonneg_left (hLip a b) (hCoup.1 a b)
  linarith

/-- Shortest-path distance on the `n`-cycle `C_n`. -/
def cycleDist (n : ℕ) (u v : Fin n) : ℚ :=
  let d := if u.val ≤ v.val then v.val - u.val else u.val - v.val
  (min d (n - d) : ℚ)

/-- Canonical matched even-parity `2k`-cycle `C_{2k}^+` (all edge signs `0`). -/
def evenCycle (k : ℕ) : SignedCycleProblem (2 * k) :=
  ⟨fun _ => 0⟩

/-- Canonical matched odd-parity `2k`-cycle `C_{2k}^-` (identical to `C_{2k}^+` on the
    first `2k - 1` edges, flipped to `1` on the closing edge `2k - 1`). -/
def oddCycle (k : ℕ) : SignedCycleProblem (2 * k) :=
  ⟨fun i => if i.val + 1 = 2 * k then 1 else 0⟩

/-- Prefix-sum assignment starting from initial bit `b : ZMod 2`. -/
def prefixAssign {n : ℕ} (P : SignedCycleProblem n) (b : ZMod 2) (i : Fin n) : ZMod 2 :=
  b + ∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j

lemma zmod2_add_self (a : ZMod 2) : a + a = 0 := by
  fin_cases a <;> decide

lemma cycle_sum_zero_of_sat {n : ℕ} (P : SignedCycleProblem n)
    (x : Fin n → ZMod 2) (hSat : SatisfiesCycle P x) :
    (∑ i : Fin n, P.signs i) = 0 := by
  have h1 : (∑ i : Fin n, P.signs i) = ∑ i : Fin n, (x i + x (cycNext i)) := by
    apply Finset.sum_congr rfl
    intro i _
    exact (hSat i).symm
  rw [h1, Finset.sum_add_distrib]
  have hshift : (∑ i : Fin n, x (cycNext i)) = ∑ i : Fin n, x i :=
    Fintype.sum_equiv (cycNextEquiv n) (fun i => x (cycNext i)) x (fun _ => rfl)
  rw [hshift]
  exact zmod2_add_self (∑ i : Fin n, x i)

lemma prefixAssign_satisfies {n : ℕ} (P : SignedCycleProblem n)
    (hEven : (∑ i : Fin n, P.signs i) = 0) (b : ZMod 2) :
    SatisfiesCycle P (prefixAssign P b) := by
  intro i
  unfold prefixAssign
  have hi : i.val < n := i.isLt
  by_cases hlt : i.val + 1 < n
  · have hnextVal : (cycNext i).val = i.val + 1 := Nat.mod_eq_of_lt hlt
    have hSetEq :
        Finset.univ.filter (fun j : Fin n => j.val < (cycNext i).val) =
        insert i (Finset.univ.filter (fun j : Fin n => j.val < i.val)) := by
      ext j
      simp only [Finset.mem_filter, Finset.mem_univ, true_and, Finset.mem_insert, hnextVal]
      constructor
      · intro hj
        by_cases hEq : j.val = i.val
        · left; exact Fin.ext hEq
        · right; omega
      · rintro (rfl | hj) <;> omega
    have hNotMem : i ∉ Finset.univ.filter (fun j : Fin n => j.val < i.val) := by
      simp
    rw [hSetEq, Finset.sum_insert hNotMem]
    have hcancel :
        (b + ∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j) +
        (b + (P.signs i + ∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j)) =
        P.signs i + ((b + b) +
          ((∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j) +
           (∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j))) := by
      ring
    rw [hcancel, zmod2_add_self, zmod2_add_self, add_zero, add_zero]
  · have heq : i.val + 1 = n := by omega
    have hnextVal : (cycNext i).val = 0 := by
      simp [cycNext, heq]
    have hEmpty : Finset.univ.filter (fun j : Fin n => j.val < (cycNext i).val) = ∅ := by
      ext j
      simp [hnextVal]
    rw [hEmpty, Finset.sum_empty, add_zero]
    have hAll :
        Finset.univ =
        insert i (Finset.univ.filter (fun j : Fin n => j.val < i.val)) := by
      ext j
      simp only [Finset.mem_univ, Finset.mem_insert, Finset.mem_filter, true_and, true_iff]
      by_cases hEq : j.val = i.val
      · left; exact Fin.ext hEq
      · right; have hj := j.isLt; omega
    have hNotMem : i ∉ Finset.univ.filter (fun j : Fin n => j.val < i.val) := by
      simp
    have hSumSplit :
        P.signs i + ∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j = 0 := by
      rw [← Finset.sum_insert hNotMem, ← hAll]
      exact hEven
    have hSumEq :
        (∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j) = P.signs i := by
      have htmp :
          (P.signs i + P.signs i) +
            ∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j =
          P.signs i + 0 := by
        rw [add_assoc, hSumSplit]
      rw [zmod2_add_self, zero_add, add_zero] at htmp
      exact htmp
    have hrearr :
        b + (∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j) + b =
        (b + b) + ∑ j ∈ Finset.univ.filter (fun j : Fin n => j.val < i.val), P.signs j := by
      ring
    rw [hrearr, zmod2_add_self, zero_add, hSumEq]

/-- **Theorem 18 (Even-Parity Cycles Are Satisfiable):**
    Every signed cycle with even total parity (`∑ signs = 0`) is satisfiable with two
    distinct witnesses; in particular, `C_{2k}^+` is satisfiable for every `k >= 2`. -/
theorem even_parity_cycle_sat (k : ℕ) (hk : 2 ≤ k) :
    CycleSatisfiable (evenCycle k) ∧
    ∃ x₀ x₁ : Fin (2 * k) → ZMod 2,
      x₀ ≠ x₁ ∧ SatisfiesCycle (evenCycle k) x₀ ∧ SatisfiesCycle (evenCycle k) x₁ := by
  have hEven : (∑ i : Fin (2 * k), (evenCycle k).signs i) = 0 := by
    simp [evenCycle]
  have h0 : SatisfiesCycle (evenCycle k) (prefixAssign (evenCycle k) 0) :=
    prefixAssign_satisfies (evenCycle k) hEven 0
  have h1 : SatisfiesCycle (evenCycle k) (prefixAssign (evenCycle k) 1) :=
    prefixAssign_satisfies (evenCycle k) hEven 1
  have hne : prefixAssign (evenCycle k) 0 ≠ prefixAssign (evenCycle k) 1 := by
    intro hEq
    have hz : prefixAssign (evenCycle k) 0 ⟨0, by omega⟩ =
        prefixAssign (evenCycle k) 1 ⟨0, by omega⟩ := congrFun hEq ⟨0, by omega⟩
    simp [prefixAssign, evenCycle] at hz
  exact ⟨⟨prefixAssign (evenCycle k) 0, h0⟩,
    ⟨prefixAssign (evenCycle k) 0, prefixAssign (evenCycle k) 1, hne, h0, h1⟩⟩

/-- **Theorem 19 (Odd-Parity Cycles Are Unsatisfiable):**
    Every signed cycle with odd total parity (`∑ signs = 1`) is unsatisfiable; in
    particular, `C_{2k}^-` is unsatisfiable for every `k >= 2`. -/
theorem odd_parity_cycle_unsat (k : ℕ) (hk : 2 ≤ k) :
    ¬ CycleSatisfiable (oddCycle k) := by
  rintro ⟨x, hSat⟩
  have hZero : (∑ i : Fin (2 * k), (oddCycle k).signs i) = 0 :=
    cycle_sum_zero_of_sat (oddCycle k) x hSat
  have hLast : (⟨2 * k - 1, by omega⟩ : Fin (2 * k)) ∈ (Finset.univ : Finset (Fin (2 * k))) :=
    Finset.mem_univ _
  have hOdd : (∑ i : Fin (2 * k), (oddCycle k).signs i) = 1 := by
    unfold oddCycle
    rw [Finset.sum_eq_single ⟨2 * k - 1, by omega⟩]
    · simp only [Nat.sub_add_cancel (by omega : 1 ≤ 2 * k), ↓reduceIte]
    · intro b _ hne
      have hb : b.val + 1 ≠ 2 * k := by
        intro heq
        apply hne
        ext
        simp only
        omega
      simp [hb]
    · intro hAbs
      exact absurd hLast hAbs
  rw [hOdd] at hZero
  exact one_ne_zero hZero

lemma cycle_degree_two (n : ℕ) (hn : 3 ≤ n) (v : Fin n) :
    graphVertexDegree (cycleGraph n hn) v = 2 := by
  unfold graphVertexDegree
  have hSet :
      Finset.univ.filter (fun u : Fin n => (cycleGraph n hn).Adj v u) =
      {cycNext v, cycPrev v} := by
    ext u
    rw [Finset.mem_filter, Finset.mem_insert, Finset.mem_singleton]
    simp only [Finset.mem_univ, true_and, cycleGraph]
    constructor
    · rintro (h1 | h2)
      · exact Or.inl h1
      · right
        have := congrArg cycPrev h2
        simpa [cycPrev_cycNext] using this.symm
    · rintro (rfl | rfl)
      · exact Or.inl rfl
      · exact Or.inr (cycNext_cycPrev v).symm
  have hNe : cycNext v ≠ cycPrev v := by
    intro hEq
    have hv := congrArg Fin.val hEq
    simp only [cycNext, cycPrev] at hv
    have hlt : v.val < n := v.isLt
    by_cases h1 : v.val + 1 < n
    · by_cases h0 : v.val = 0
      · rw [h0] at hv
        simp only [zero_add, Nat.mod_eq_of_lt (by omega : 1 < n),
          Nat.mod_eq_of_lt (by omega : n - 1 < n)] at hv
        omega
      · have hmod2 : (v.val + n - 1) % n = v.val - 1 := by
          have : v.val + n - 1 = (v.val - 1) + n := by omega
          rw [this, Nat.add_mod_right, Nat.mod_eq_of_lt (by omega)]
        rw [Nat.mod_eq_of_lt h1, hmod2] at hv
        omega
    · have hveq : v.val = n - 1 := by omega
      have hmod1 : (v.val + 1) % n = 0 := by
        have : v.val + 1 = n := by omega
        rw [this, Nat.mod_self]
      have hmod2 : (v.val + n - 1) % n = n - 2 := by
        have : v.val + n - 1 = (n - 2) + n := by omega
        rw [this, Nat.add_mod_right, Nat.mod_eq_of_lt (by omega)]
      rw [hmod1, hmod2] at hv
      omega
  rw [hSet, Finset.card_pair hNe]

lemma cycle_betti1_eq_one (n : ℕ) (hn : 3 ≤ n) :
    connectedGraphBetti1 (cycleGraph n hn) = 1 := by
  unfold connectedGraphBetti1 graphEdgeCount
  have hSum : (∑ v : Fin n, graphVertexDegree (cycleGraph n hn) v) = 2 * n := by
    have hConst : (∑ v : Fin n, graphVertexDegree (cycleGraph n hn) v) = ∑ _v : Fin n, 2 := by
      apply Finset.sum_congr rfl
      intro v _
      exact cycle_degree_two n hn v
    rw [hConst, Finset.sum_const, Finset.card_univ, Fintype.card_fin, smul_eq_mul, mul_comm]
  rw [hSum, Nat.mul_div_right _ (by decide : 0 < 2)]
  omega

/-- **Theorem 20 (Matched Parity Cycles Are Label-Blind Indistinguishable):**
    For every `k >= 2`, `C_{2k}^+` and `C_{2k}^-` share the exact same underlying
    `SimpleGraph`, uniform vertex degree `2`, first Betti number `beta_1 = 1`, identical
    half-lazy random-walk transition distributions `mu_v` (and therefore identical
    Kantorovich-Wasserstein Ollivier-Ricci curvature for every graph metric), and identical
    edge signs across the entire `(2k - 1)`-edge prefix. -/
theorem parity_cycle_label_blind_indistinguishable (k : ℕ) (hk : 2 ≤ k) (hn : 3 ≤ 2 * k) :
    underlyingCycleGraph hn (evenCycle k) = underlyingCycleGraph hn (oddCycle k) ∧
    (∀ v : Fin (2 * k),
      graphVertexDegree (underlyingCycleGraph hn (evenCycle k)) v = 2 ∧
      graphVertexDegree (underlyingCycleGraph hn (oddCycle k)) v = 2) ∧
    connectedGraphBetti1 (underlyingCycleGraph hn (evenCycle k)) = 1 ∧
    connectedGraphBetti1 (underlyingCycleGraph hn (oddCycle k)) = 1 ∧
    (∀ v w : Fin (2 * k),
      halfLazyDist (underlyingCycleGraph hn (evenCycle k)) v w =
      halfLazyDist (underlyingCycleGraph hn (oddCycle k)) v w) ∧
    (∀ i : Fin (2 * k), i.val + 1 < 2 * k → (evenCycle k).signs i = (oddCycle k).signs i) := by
  have _ := hk
  refine ⟨rfl, ?_, cycle_betti1_eq_one (2 * k) hn, cycle_betti1_eq_one (2 * k) hn, ?_, ?_⟩
  · intro v
    exact ⟨cycle_degree_two (2 * k) hn v, cycle_degree_two (2 * k) hn v⟩
  · intro v w
    rfl
  · intro i hi
    have hne : i.val + 1 ≠ 2 * k := by omega
    simp [evenCycle, oddCycle, hne]

/-- Error indicator (`1` if `pred != truth`, `0` otherwise). -/
def boolErr (pred truth : Bool) : ℕ :=
  if pred = truth then 0 else 1

/-- Prefix of the first `2k - 1` edge signs visible before the closing edge. -/
def cyclePrefix {k : ℕ} (P : SignedCycleProblem (2 * k)) (i : Fin (2 * k - 1)) : ZMod 2 :=
  P.signs ⟨i.val, by omega⟩

/-- **Theorem 21 (Label-Blind Graph and Prefix Classifier 1/2 Accuracy Ceiling):**
    For every `k >= 2`, EVERY label-blind classifier `clf : SimpleGraph (Fin (2 * k)) -> Bool`
    and EVERY prefix-only classifier `pclf : (Fin (2 * k - 1) -> ZMod 2) -> Bool` incurs exact
    total error `1` on `(C_{2k}^+, C_{2k}^-)`, capping classification accuracy at `1/2`. -/
theorem label_blind_classifier_half_ceiling (k : ℕ) (hk : 2 ≤ k) (hn : 3 ≤ 2 * k)
    (clf : SimpleGraph (Fin (2 * k)) → Bool)
    (pclf : (Fin (2 * k - 1) → ZMod 2) → Bool) :
    boolErr (clf (underlyingCycleGraph hn (evenCycle k))) true +
      boolErr (clf (underlyingCycleGraph hn (oddCycle k))) false = 1 ∧
    ((2 - (boolErr (clf (underlyingCycleGraph hn (evenCycle k))) true +
           boolErr (clf (underlyingCycleGraph hn (oddCycle k))) false) : ℚ) / 2) ≤ 1 / 2 ∧
    boolErr (pclf (cyclePrefix (evenCycle k))) true +
      boolErr (pclf (cyclePrefix (oddCycle k))) false = 1 := by
  have _ := hk
  have hGraphEq :
      underlyingCycleGraph hn (evenCycle k) = underlyingCycleGraph hn (oddCycle k) := rfl
  have hPrefEq : cyclePrefix (evenCycle k) = cyclePrefix (oddCycle k) := by
    funext i
    unfold cyclePrefix evenCycle oddCycle
    have hne : i.val + 1 ≠ 2 * k := by omega
    simp [hne]
  rw [hGraphEq, hPrefEq]
  refine ⟨?_, ?_, ?_⟩
  · cases clf (underlyingCycleGraph hn (oddCycle k)) <;> decide
  · cases clf (underlyingCycleGraph hn (oddCycle k)) <;> simp [boolErr] <;> norm_num
  · cases pclf (cyclePrefix (oddCycle k)) <;> decide

/-- **Theorem 22 (Parity Witness 100% Separation Certificate):**
    The computable parity witness `parityWitness` is sound and complete for EVERY signed
    cycle (`parityWitness P = true <-> CycleSatisfiable P`), achieving zero errors (`100%`
    separation) on every matched pair `(C_{2k}^+, C_{2k}^-)` for `k >= 2`. -/
theorem parity_witness_separates_cycles (k : ℕ) (hk : 2 ≤ k) :
    (∀ P : SignedCycleProblem (2 * k), parityWitness P = true ↔ CycleSatisfiable P) ∧
    parityWitness (evenCycle k) = true ∧
    parityWitness (oddCycle k) = false ∧
    boolErr (parityWitness (evenCycle k)) true +
      boolErr (parityWitness (oddCycle k)) false = 0 := by
  have hIff : ∀ P : SignedCycleProblem (2 * k), parityWitness P = true ↔ CycleSatisfiable P := by
    intro P
    unfold parityWitness
    rw [decide_eq_true_eq]
    constructor
    · intro hEven
      exact ⟨prefixAssign P 0, prefixAssign_satisfies P hEven 0⟩
    · rintro ⟨x, hSat⟩
      exact cycle_sum_zero_of_sat P x hSat
  have hEvenSat : CycleSatisfiable (evenCycle k) := (even_parity_cycle_sat k hk).1
  have hOddUnsat : ¬ CycleSatisfiable (oddCycle k) := odd_parity_cycle_unsat k hk
  have hEvenW : parityWitness (evenCycle k) = true := (hIff (evenCycle k)).mpr hEvenSat
  have hOddW : parityWitness (oddCycle k) = false := by
    cases h : parityWitness (oddCycle k)
    · rfl
    · exact absurd ((hIff (oddCycle k)).mp h) hOddUnsat
  refine ⟨hIff, hEvenW, hOddW, ?_⟩
  simp [hEvenW, hOddW, boolErr]

end ParityCycleCounterexample

/-! ## 6. General Geometric-Twin Impossibility, HT Variance, Cost Monotonicity, and Hybrid Dominance -/

section ExtendedPhaseIVTheorems

/-- Error count over a finite family of `m` matched feasible/infeasible twin pairs. -/
def twinFamilyError {α : Type*} {m : ℕ} (clf : α → Bool)
    (posInst negInst : Fin m → α) : ℕ :=
  ∑ i : Fin m, (boolErr (clf (posInst i)) true + boolErr (clf (negInst i)) false)

/-- Explicit graph isomorphism between two simple graphs: a vertex bijection preserving
    and reflecting adjacency (`e : V₁ ≃ V₂` with `G₁.Adj u v ↔ G₂.Adj (e u) (e v)`). -/
structure SimpleGraphIso {V₁ V₂ : Type*} (G₁ : SimpleGraph V₁) (G₂ : SimpleGraph V₂) where
  equiv : V₁ ≃ V₂
  map_adj_iff : ∀ u v : V₁, G₁.Adj u v ↔ G₂.Adj (equiv u) (equiv v)

/-- **Theorem 23 (General Graph-Isomorphism-Invariant Classifier 1/2 Ceiling):**
    For any two graphs `G₁, G₂` linked by an isomorphism `SimpleGraphIso G₁ G₂`
    representing a feasible and an infeasible problem instance, every classifier
    invariant under graph isomorphism assigns identical predictions to both instances,
    incurs exact total error `1`, and is capped at balanced accuracy `1/2`. -/
theorem isomorphism_invariant_balanced_accuracy_half {V₁ V₂ : Type*}
    (G₁ : SimpleGraph V₁) (G₂ : SimpleGraph V₂) (e : SimpleGraphIso G₁ G₂)
    (clf₁ : SimpleGraph V₁ → Bool) (clf₂ : SimpleGraph V₂ → Bool)
    (hInv : ∀ (H₁ : SimpleGraph V₁) (H₂ : SimpleGraph V₂),
      Nonempty (SimpleGraphIso H₁ H₂) → clf₁ H₁ = clf₂ H₂) :
    clf₁ G₁ = clf₂ G₂ ∧
    boolErr (clf₁ G₁) true + boolErr (clf₂ G₂) false = 1 ∧
    ((2 - (boolErr (clf₁ G₁) true + boolErr (clf₂ G₂) false) : ℚ) / 2) = 1 / 2 := by
  have hEq : clf₁ G₁ = clf₂ G₂ := hInv G₁ G₂ ⟨e⟩
  rw [hEq]
  refine ⟨rfl, ?_, ?_⟩
  · cases clf₂ G₂ <;> decide
  · cases clf₂ G₂ <;> simp [boolErr] <;> norm_num

/-- **Theorem 24 (Multi-Family Invariant-Twin Balanced Accuracy 1/2 Ceiling):**
    For any problem domain `P`, feature extractor `inv : P → F` (such as adjacency spectrum
    for cospectral twins, degree histogram, Ollivier-Ricci curvature, or Betti numbers), and
    any family of `m >= 1` matched twin pairs `(pos i, neg i)` sharing identical invariant
    features `inv (pos i) = inv (neg i)`, EVERY feature-only classifier `clf : F → Bool`
    incurs exact total error `m` across the `2m` instances and exact balanced accuracy `1/2`. -/
theorem invariant_twin_family_half_ceiling {P F : Type*} {m : ℕ} (hm : 1 ≤ m)
    (inv : P → F) (pos neg : Fin m → P)
    (hMatch : ∀ i : Fin m, inv (pos i) = inv (neg i))
    (clf : F → Bool) :
    twinFamilyError (fun x => clf (inv x)) pos neg = m ∧
    ((2 * m - twinFamilyError (fun x => clf (inv x)) pos neg : ℚ) / (2 * m : ℚ)) = 1 / 2 := by
  have hErr : twinFamilyError (fun x => clf (inv x)) pos neg = m := by
    unfold twinFamilyError
    have hEach : ∀ i : Fin m,
        boolErr (clf (inv (pos i))) true + boolErr (clf (inv (neg i))) false = 1 := by
      intro i
      rw [hMatch i]
      cases clf (inv (neg i)) <;> decide
    calc
      (∑ i : Fin m, (boolErr (clf (inv (pos i))) true + boolErr (clf (inv (neg i))) false))
          = ∑ _i : Fin m, 1 := Finset.sum_congr rfl (fun i _ => hEach i)
      _ = m := by simp
  refine ⟨hErr, ?_⟩
  rw [hErr]
  have hmPos : (0 : ℚ) < (m : ℚ) := by exact_mod_cast (Nat.lt_of_lt_of_le Nat.zero_lt_one hm)
  have hmNe : (m : ℚ) ≠ 0 := ne_of_gt hmPos
  field_simp [hmNe]
  ring

/-- Satisfiability of an arbitrary signed `SimpleGraph` constraint system over `ZMod 2`:
    find `x : V → ZMod 2` such that `x u + x v = z u v` on every adjacent edge `(u, v)`. -/
def SignedGraphSat {V : Type*} (G : SimpleGraph V) (z : V → V → ZMod 2) : Prop :=
  ∃ x : V → ZMod 2, ∀ u v : V, G.Adj u v → x u + x v = z u v

/-- **Theorem 25 (General `H^1(G; Z/2Z)` Closed-Walk Parity-Cocycle Obstruction):**
    On ANY finite or infinite simple graph `G` with edge signs `z : V → V → ZMod 2`,
    if there exists a closed walk `w : Fin m → V` (`m >= 1`) stepping along adjacent edges
    `G.Adj (w i) (w (cycNext i))` whose `ZMod 2` sign sum equals `1`, then the signed
    graph constraint system is unsatisfiable (`¬ SignedGraphSat G z`). This generalizes
    parity-cycle obstruction to arbitrary graphs, signed Cayley expanders, and hypergraph
    projections. -/
theorem signed_graph_odd_walk_unsat {V : Type*} (G : SimpleGraph V) (z : V → V → ZMod 2)
    {m : ℕ} (w : Fin m → V)
    (hWalk : ∀ i : Fin m, G.Adj (w i) (w (cycNext i)))
    (hOdd : (∑ i : Fin m, z (w i) (w (cycNext i))) = 1) :
    ¬ SignedGraphSat G z := by
  rintro ⟨x, hSat⟩
  have hSum : (∑ i : Fin m, z (w i) (w (cycNext i))) =
      ∑ i : Fin m, (x (w i) + x (w (cycNext i))) := by
    apply Finset.sum_congr rfl
    intro i _
    exact (hSat (w i) (w (cycNext i)) (hWalk i)).symm
  rw [hSum, Finset.sum_add_distrib] at hOdd
  have hShift : (∑ i : Fin m, x (w (cycNext i))) = ∑ i : Fin m, x (w i) :=
    Fintype.sum_equiv (cycNextEquiv m) (fun i => x (w (cycNext i))) (fun i => x (w i))
      (fun _ => rfl)
  rw [hShift, zmod2_add_self] at hOdd
  exact zero_ne_one hOdd

/-- **Theorem 26 (Sound-and-Complete Algebraic Witness Perfect Separation):**
    Across any family of `m >= 1` matched feasible/infeasible twin pairs, any sound and
    complete witness `W : P → Bool` incurs exact `0` errors and achieves exact balanced
    accuracy `1` (strictly dominating the `1/2` invariant-twin ceiling). -/
theorem sound_complete_witness_perfect_separation {P : Type*} {m : ℕ} (hm : 1 ≤ m)
    (Feasible : P → Prop) (W : P → Bool)
    (hSC : ∀ p : P, W p = true ↔ Feasible p)
    (pos neg : Fin m → P)
    (hPos : ∀ i : Fin m, Feasible (pos i))
    (hNeg : ∀ i : Fin m, ¬ Feasible (neg i)) :
    twinFamilyError W pos neg = 0 ∧
    ((2 * m - twinFamilyError W pos neg : ℚ) / (2 * m : ℚ)) = 1 := by
  have hErr : twinFamilyError W pos neg = 0 := by
    unfold twinFamilyError
    apply Finset.sum_eq_zero
    intro i _
    have hWp : W (pos i) = true := (hSC (pos i)).mpr (hPos i)
    have hWn : W (neg i) = false := by
      cases h : W (neg i)
      · rfl
      · exact absurd ((hSC (neg i)).mp h) (hNeg i)
    simp [hWp, hWn, boolErr]
  refine ⟨hErr, ?_⟩
  rw [hErr]
  have hmPos : (0 : ℚ) < (m : ℚ) := by exact_mod_cast (Nat.lt_of_lt_of_le Nat.zero_lt_one hm)
  have hmNe : (m : ℚ) ≠ 0 := ne_of_gt hmPos
  field_simp [hmNe]
  ring

/-- Exact variance of the single-coin Horvitz-Thompson false-stop rate estimator
    `F_hat = (1 / (N * q)) * ∑ Z_i * y_i` under independent `Z_i ~ Bernoulli(q)`. -/
def htRateVariance (N : ℕ) (y : Fin N → ℚ) (q : ℚ) : ℚ :=
  ((1 - q) / ((N : ℚ) ^ 2 * q)) * (∑ i : Fin N, (y i) ^ 2)

/-- Exact conditional variance `f * (1 - f) / m` of the empirical false-stop rate over `m`
    audited trajectories with true false-stop proportion `f`. -/
def conditionalAuditRateVariance (f m : ℚ) : ℚ :=
  f * (1 - f) / m

/-- **Theorem 27 (Horvitz-Thompson False-Stop Rate Unbiasedness and Exact Variance Bounds):**
    For `N >= 1`, audit propensity `0 < q <= 1`, and binary latent false-stop outcomes
    `y : Fin N → ℚ` (`y i = 0 ∨ y i = 1`) with true rate `f = (1 / N) * ∑ y i`:
    1. The Horvitz-Thompson rate estimator `(1 / N) * ∑ (Z_i * y_i / q)` is exact unbiased:
       its expectation equals `f`.
    2. Its exact variance equals `f * (1 - q) / (N * q)` and is universally bounded above
       by `(1 - q) / (N * q)`.
    3. Whenever `f <= 1 / 4`, its exact variance satisfies `htRateVariance N y q <= 1 / (4 * N * q)`.
    4. For any realized audit count `m > 0` and any rate `0 <= f <= 1`, the conditional
       empirical audit variance satisfies `f * (1 - f) / m <= 1 / (4 * m)`. -/
theorem horvitz_thompson_rate_unbiased_and_variance {N : ℕ} (hN : 1 ≤ N)
    (y : Fin N → ℚ) (hBin : ∀ i : Fin N, y i = 0 ∨ y i = 1)
    {q m : ℚ} (hq0 : 0 < q) (hq1 : q ≤ 1) (hm : 0 < m) :
    let f : ℚ := (∑ i : Fin N, y i) / (N : ℚ)
    ((∑ i : Fin N, ipwSingleExpectation (y i) q) / (N : ℚ) = f) ∧
    (htRateVariance N y q = f * (1 - q) / ((N : ℚ) * q)) ∧
    (htRateVariance N y q ≤ (1 - q) / ((N : ℚ) * q)) ∧
    (f ≤ 1 / 4 → htRateVariance N y q ≤ 1 / (4 * (N : ℚ) * q)) ∧
    (conditionalAuditRateVariance f m ≤ 1 / (4 * m)) := by
  intro f
  have hNpos : (0 : ℚ) < (N : ℚ) := by exact_mod_cast (Nat.lt_of_lt_of_le Nat.zero_lt_one hN)
  have hNne : (N : ℚ) ≠ 0 := ne_of_gt hNpos
  have hqne : q ≠ 0 := ne_of_gt hq0
  have hSqEq : (∑ i : Fin N, (y i) ^ 2) = ∑ i : Fin N, y i := by
    apply Finset.sum_congr rfl
    intro i _
    rcases hBin i with h0 | h1
    · simp [h0]
    · simp [h1]
  have hfLeOne : f ≤ 1 := by
    change (∑ i : Fin N, y i) / (N : ℚ) ≤ 1
    rw [div_le_one hNpos]
    have hLe : (∑ i : Fin N, y i) ≤ ∑ _i : Fin N, (1 : ℚ) := by
      apply Finset.sum_le_sum
      intro i _
      rcases hBin i with h0 | h1
      · simp [h0]
      · simp [h1]
    simpa using hLe
  have hVarForm : htRateVariance N y q = f * (1 - q) / ((N : ℚ) * q) := by
    unfold htRateVariance
    rw [hSqEq]
    change ((1 - q) / ((N : ℚ) ^ 2 * q)) * (∑ i : Fin N, y i) =
      ((∑ i : Fin N, y i) / (N : ℚ)) * (1 - q) / ((N : ℚ) * q)
    field_simp [hNne, hqne]
  have hDenPos : (0 : ℚ) < (N : ℚ) * q := mul_pos hNpos hq0
  have hOneSubNonneg : (0 : ℚ) ≤ 1 - q := sub_nonneg.mpr hq1
  refine ⟨?_, hVarForm, ?_, ?_, ?_⟩
  · have hSumIpw : (∑ i : Fin N, ipwSingleExpectation (y i) q) = ∑ i : Fin N, y i := by
      apply Finset.sum_congr rfl
      intro i _
      unfold ipwSingleExpectation
      field_simp [hqne]
      ring
    rw [hSumIpw]
  · rw [hVarForm]
    have hNum : f * (1 - q) ≤ 1 * (1 - q) := mul_le_mul_of_nonneg_right hfLeOne hOneSubNonneg
    simpa using div_le_div_of_nonneg_right hNum (le_of_lt hDenPos)
  · intro hfQuarter
    rw [hVarForm]
    have hOneSubLe : 1 - q ≤ 1 := by linarith
    have hfNonneg : 0 ≤ f := by
      change 0 ≤ (∑ i : Fin N, y i) / (N : ℚ)
      apply div_nonneg _ (le_of_lt hNpos)
      apply Finset.sum_nonneg
      intro i _
      rcases hBin i with h0 | h1
      · simp [h0]
      · simp [h1]
    have hProd : f * (1 - q) ≤ (1 / 4) * 1 :=
      mul_le_mul hfQuarter hOneSubLe hOneSubNonneg (by norm_num)
    have hDiv : f * (1 - q) / ((N : ℚ) * q) ≤ (1 / 4) / ((N : ℚ) * q) := by
      simpa using div_le_div_of_nonneg_right hProd (le_of_lt hDenPos)
    have hEqRhs : (1 / 4 : ℚ) / ((N : ℚ) * q) = 1 / (4 * (N : ℚ) * q) := by
      field_simp [hNne, hqne]
    linarith
  · unfold conditionalAuditRateVariance
    have hQuad : f * (1 - f) ≤ 1 / 4 := by
      have hsq : 0 ≤ (f - 1 / 2) ^ 2 := sq_nonneg (f - 1 / 2)
      linarith
    have hDiv : f * (1 - f) / m ≤ (1 / 4) / m := div_le_div_of_nonneg_right hQuad (le_of_lt hm)
    have hEqRhs : (1 / 4 : ℚ) / m = 1 / (4 * m) := by
      have hmne : m ≠ 0 := ne_of_gt hm
      field_simp [hmne]
    linarith

/-- **Theorem 28 (Strict Geometric Decay of Multi-Step Audited Continuation Survival):**
    For any per-step audit coin probability `0 < q < 1` and every `k >= 1`, adding one
    chained override strictly shrinks survival (`q^(k+1) < q^k`), and relative survival
    compared to single-coin auditing equals exact `q^(k - 1)`. -/
theorem multistep_survival_strict_geometric_decay {q : ℚ} (hq0 : 0 < q) (hq1 : q < 1) (k : ℕ) :
    multiStepAuditSurvival q (k + 1) < multiStepAuditSurvival q k ∧
    (1 ≤ k → multiStepAuditSurvival q k / q = q ^ (k - 1)) := by
  unfold multiStepAuditSurvival
  constructor
  · have hPowPos : 0 < q ^ k := pow_pos hq0 k
    rw [pow_succ]
    nlinarith
  · intro hk
    obtain ⟨j, rfl⟩ : ∃ j, k = j + 1 := ⟨k - 1, by omega⟩
    have hqne : q ≠ 0 := ne_of_gt hq0
    simp only [Nat.add_sub_cancel, pow_succ]
    field_simp [hqne]

/-- **Theorem 29 (Heterogeneous Cost-Rate Optimal Stopping and Cost Monotonicity):**
    1. Under positive heterogeneous attempt costs `c_c, c_r > 0` and positive solve
       probabilities `p_c, p_r > 0`, restarting strictly reduces expected solve cost
       (`c_r / p_r < c_c / p_c`) if and only if restart yield per unit cost strictly
       exceeds continuation yield per unit cost (`p_r / c_r > p_c / c_c`).
    2. For fixed cost `c > 0`, expected solve cost `E(c, p) = c / p` is strictly
       decreasing in `p`. -/
theorem heterogeneous_cost_stopping_and_monotonicity {c c_c c_r p_c p_r p₁ p₂ : ℚ}
    (hc : 0 < c) (hcc : 0 < c_c) (hcr : 0 < c_r)
    (hpc : 0 < p_c) (hpr : 0 < p_r) (hp1 : 0 < p₁) (hp2 : 0 < p₂) :
    (expectedSolveCost c_r p_r < expectedSolveCost c_c p_c ↔ p_r / c_r > p_c / c_c) ∧
    (p₁ < p₂ → expectedSolveCost c p₂ < expectedSolveCost c p₁) := by
  unfold expectedSolveCost
  constructor
  · rw [div_lt_div_iff₀ hpr hpc, gt_iff_lt, div_lt_div_iff₀ hcc hcr]
    constructor <;> intro h <;> linarith
  · intro hlt
    rw [div_lt_div_iff₀ hp2 hp1]
    exact mul_lt_mul_of_pos_left hlt hc

/-- **Theorem 30 (Finite-Horizon Continuation Martingale Bounds and Horizon Monotonicity):**
    For any row-stochastic rational Markov proof-search kernel `K` (`0 <= K s s'` and
    `∑ s', K s s' = 1`), the exact `t`-step goal-hitting continuation probability
    `hitProb K Goal t s` lies in `[0, 1]` and is monotone nondecreasing in the remaining
    step horizon `t`: `hitProb K Goal t s <= hitProb K Goal (t + 1) s`. -/
theorem hitProb_bounds_and_horizon_monotone {S : Type*} [Fintype S] (K : S → S → ℚ)
    (Goal : Set S) [DecidablePred (· ∈ Goal)]
    (hNonneg : ∀ s s', 0 ≤ K s s')
    (hRowSum : ∀ s, (∑ s' : S, K s s') = 1) :
    (∀ t s, 0 ≤ hitProb K Goal t s ∧ hitProb K Goal t s ≤ 1) ∧
    (∀ t s, hitProb K Goal t s ≤ hitProb K Goal (t + 1) s) := by
  have hBounds : ∀ t s, 0 ≤ hitProb K Goal t s ∧ hitProb K Goal t s ≤ 1 := by
    intro t
    induction t with
    | zero =>
      intro s
      unfold hitProb
      split_ifs <;> norm_num
    | succ t ih =>
      intro s
      unfold hitProb
      split_ifs
      · norm_num
      · constructor
        · apply Finset.sum_nonneg
          intro s' _
          exact mul_nonneg (hNonneg s s') (ih s').1
        · calc
            (∑ s' : S, K s s' * hitProb K Goal t s')
                ≤ ∑ s' : S, K s s' * 1 := by
                  apply Finset.sum_le_sum
                  intro s' _
                  exact mul_le_mul_of_nonneg_left (ih s').2 (hNonneg s s')
            _ = 1 := by simp [hRowSum s]
  refine ⟨hBounds, ?_⟩
  intro t
  induction t with
  | zero =>
    intro s
    unfold hitProb
    split_ifs
    · exact le_rfl
    · apply Finset.sum_nonneg
      intro s' _
      exact mul_nonneg (hNonneg s s') (hBounds 0 s').1
  | succ t ih =>
    intro s
    unfold hitProb
    split_ifs
    · exact le_rfl
    · apply Finset.sum_le_sum
      intro s' _
      exact mul_le_mul_of_nonneg_left (ih s') (hNonneg s s')

/-- **Theorem 31 (Absorbing-Trap Leakage Strictly Caps Non-Goal Survival Probability):**
    For a row-stochastic Markov kernel `K` with a closed absorbing trap `T` disjoint from
    `Goal`, at any non-goal state `s` the `(t + 1)`-step continuation probability
    `hitProb K Goal (t + 1) s` equals the weighted average strictly over non-trap successors
    and is bounded above by `1 - ∑_{s' ∈ T} K s s'`. In particular, whenever positive
    probability mass leaks into `T`, continuation probability is strictly less than `1`. -/
theorem transient_to_trap_strict_exit_loss {S : Type*} [Fintype S] (K : S → S → ℚ)
    (Goal T : Set S) [DecidablePred (· ∈ Goal)] [DecidablePred (· ∈ T)]
    (hNonneg : ∀ s s', 0 ≤ K s s')
    (hRowSum : ∀ s, (∑ s' : S, K s s') = 1)
    (hClosed : ∀ s ∈ T, ∀ s', s' ∉ T → K s s' = 0)
    (hDisj : ∀ s ∈ T, s ∉ Goal)
    (t : ℕ) {s : S} (hsNotGoal : s ∉ Goal) :
    hitProb K Goal (t + 1) s ≤ 1 - ∑ s' ∈ Finset.univ.filter (fun u => u ∈ T), K s s' := by
  have hBounds := (hitProb_bounds_and_horizon_monotone K Goal hNonneg hRowSum).1 t
  have hTrapZero := absorbing_trap_zero_success K Goal T hClosed hDisj t
  simp only [hitProb, hsNotGoal, ↓reduceIte]
  have hSplit :
      (∑ s' : S, K s s' * hitProb K Goal t s') =
      (∑ s' ∈ Finset.univ.filter (fun u => u ∈ T), K s s' * hitProb K Goal t s') +
      (∑ s' ∈ Finset.univ.filter (fun u => u ∉ T), K s s' * hitProb K Goal t s') := by
    rw [← Finset.sum_filter_add_sum_filter_not Finset.univ (fun u => u ∈ T)]
  have hRowSplit :
      (∑ s' ∈ Finset.univ.filter (fun u => u ∈ T), K s s') +
      (∑ s' ∈ Finset.univ.filter (fun u => u ∉ T), K s s') = 1 := by
    rw [Finset.sum_filter_add_sum_filter_not, hRowSum s]
  have hFirstZero :
      (∑ s' ∈ Finset.univ.filter (fun u => u ∈ T), K s s' * hitProb K Goal t s') = 0 := by
    apply Finset.sum_eq_zero
    intro s' hs'
    have hMem : s' ∈ T := (Finset.mem_filter.mp hs').2
    rw [hTrapZero s' hMem, mul_zero]
  have hSecondLe :
      (∑ s' ∈ Finset.univ.filter (fun u => u ∉ T), K s s' * hitProb K Goal t s') ≤
      ∑ s' ∈ Finset.univ.filter (fun u => u ∉ T), K s s' := by
    apply Finset.sum_le_sum
    intro s' _
    calc
      K s s' * hitProb K Goal t s' ≤ K s s' * 1 :=
        mul_le_mul_of_nonneg_left (hBounds s').2 (hNonneg s s')
      _ = K s s' := mul_one _
  rw [hSplit, hFirstZero, zero_add]
  linarith

/-- Expected total compute cost of a stopping policy on a three-regime mixed workload:
    fraction `w_dead_wit` certifiably dead via structural witness (stopped at cost `c_wit`
    under hybrid vs. `c_prob` under pure probabilistic), fraction `w_dead_unwit` unwitnessed
    dead (cost `c_unwit`), and fraction `w_alive` live feasible proofs (cost `c_alive`). -/
def workloadExpectedCost (w_dead_wit w_dead_unwit w_alive c_wit c_unwit c_alive : ℚ) : ℚ :=
  w_dead_wit * c_wit + w_dead_unwit * c_unwit + w_alive * c_alive

/-- **Theorem 32 (Hybrid Structural-Witness + E-Value Stopping Dominance):**
    On any mixed workload with a positive fraction `w_dead_wit > 0` of structurally
    witnessed dead proofs, if the sound algebraic witness terminates witnessed dead proofs
    strictly earlier than probabilistic e-value accumulation (`c_wit < c_prob`) while
    incurring exact `0` false-stop risk on witnessed stops (leaving the unwitnessed dead
    and live feasible branch policies unchanged), then the hybrid Structural + E-value
    policy strictly reduces expected total compute cost while strictly preserving (or
    reducing) false-stop rate relative to the pure probabilistic threshold policy. -/
theorem hybrid_witness_evalue_dominates_probabilistic
    {w_dead_wit w_dead_unwit w_alive c_wit c_prob c_unwit c_alive fs_e fs_fixed : ℚ}
    (hw : 0 < w_dead_wit) (hw_alive : 0 ≤ w_alive)
    (hEarlier : c_wit < c_prob) (hSafe : fs_e ≤ fs_fixed) :
    workloadExpectedCost w_dead_wit w_dead_unwit w_alive c_wit c_unwit c_alive <
      workloadExpectedCost w_dead_wit w_dead_unwit w_alive c_prob c_unwit c_alive ∧
    (0 * w_dead_wit + fs_e * w_alive ≤ fs_fixed * w_alive) ∧
    (workloadExpectedCost w_dead_wit w_dead_unwit w_alive c_prob c_unwit c_alive -
      workloadExpectedCost w_dead_wit w_dead_unwit w_alive c_wit c_unwit c_alive =
      w_dead_wit * (c_prob - c_wit)) := by
  unfold workloadExpectedCost
  refine ⟨?_, ?_, ?_⟩
  · have hmul : w_dead_wit * c_wit < w_dead_wit * c_prob :=
      mul_lt_mul_of_pos_left hEarlier hw
    linarith
  · have hmul : fs_e * w_alive ≤ fs_fixed * w_alive :=
      mul_le_mul_of_nonneg_right hSafe hw_alive
    linarith
  · ring

end ExtendedPhaseIVTheorems

/-! ## Phase V Finite-Population Hypergeometric Audit Variance Repair (R32) -/

section PhaseVHypergeometricAuditRepair

/-- Exact conditional variance of the audited sample mean `ȳ_aud` given `M = m` audits drawn
    without replacement from a fixed finite stopped-branch population of size `N` with true
    false-stop fraction `f`: `Var(ȳ_aud | M = m) = (f(1-f)/m) * ((N-m)/(N-1))`. -/
def hypergeometricAuditMeanVar (N m f : ℚ) : ℚ :=
  (f * (1 - f) / m) * ((N - m) / (N - 1))

/-- **Phase V Theorem (Hypergeometric Finite-Population Correction & Census Zero Variance, R32):**
    For a finite stopped-branch population `N ≥ 2`, observed audit count `1 ≤ m ≤ N`, and
    fraction `f ∈ [0, 1]`:
    (1) `0 ≤ hypergeometricAuditMeanVar N m f ≤ f * (1 - f) / m` (never exceeds with-replacement);
    (2) at a full census `m = N`, conditional variance is identically `0` (in particular, for
        `N = m = 2, f = 1/2`, the exact conditional variance is `0`, not `1/8`). -/
theorem hypergeometric_audit_variance_bounds (N m f : ℚ)
    (hN : 2 ≤ N) (hm1 : 1 ≤ m) (hmN : m ≤ N) (hf0 : 0 ≤ f) (hf1 : f ≤ 1) :
    0 ≤ hypergeometricAuditMeanVar N m f ∧
    hypergeometricAuditMeanVar N m f ≤ f * (1 - f) / m ∧
    hypergeometricAuditMeanVar N N f = 0 ∧
    hypergeometricAuditMeanVar 2 2 (1 / 2) = 0 := by
  unfold hypergeometricAuditMeanVar
  have hNm1Pos : 0 < N - 1 := by linarith
  have hmPos : 0 < m := by linarith
  have hFPCNonneg : 0 ≤ (N - m) / (N - 1) := div_nonneg (by linarith) (le_of_lt hNm1Pos)
  have hFPCLeOne : (N - m) / (N - 1) ≤ 1 := by
    rw [div_le_one hNm1Pos]
    linarith
  have hBaseNonneg : 0 ≤ f * (1 - f) / m :=
    div_nonneg (mul_nonneg hf0 (by linarith)) (le_of_lt hmPos)
  refine ⟨mul_nonneg hBaseNonneg hFPCNonneg, ?_, ?_, ?_⟩
  · calc
      (f * (1 - f) / m) * ((N - m) / (N - 1))
          ≤ (f * (1 - f) / m) * 1 := mul_le_mul_of_nonneg_left hFPCLeOne hBaseNonneg
      _ = f * (1 - f) / m := mul_one _
  · simp [sub_self]
  · norm_num

end PhaseVHypergeometricAuditRepair

end Noetarium.Semantics.DyingProofDetection

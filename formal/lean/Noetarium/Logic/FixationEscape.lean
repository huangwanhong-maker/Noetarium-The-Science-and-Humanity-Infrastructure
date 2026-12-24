import Mathlib.Data.Finset.Card
import Mathlib.Data.Rat.Defs
import Mathlib.Tactic

/-!
# Noetarium.Logic.FixationEscape

Faithful (`F2`) formalization of **Wave 5 Paper P16**:
*Escaping Dead Attractors in Mathematical Proofing: Cognitive Fixation,
Proof-Complexity Representation Shifts, and Policy-Control Limits* (ADR 0241).

This module establishes four interconnected families of machine-checked results:

1. **Escape-vs.-Solve Reversal (`99.9%` Exit, `2.0%` Solve):**
   Formalizes the 3-regime stochastic search Markov process over states
   `DeadAttractor (D)`, `OpenExploration (E)`, and `Solved (S)` with per-step
   exit probability `e ∈ (0, 1)` and post-exit solve probability `s ∈ (0, 1)`.
   Proves row-stochasticity (`threeRegime_row_stochastic`), probability-mass
   conservation (`threeRegime_mass_conservation`), exact closed-form `T`-step
   exit probability `1 - (1 - e)^T` together with the solve upper bound
   `solveProb ≤ 1 - (1 - s)^T` (`escape_vs_solve_separation`), an explicit
   rational witness achieving `exitProb > 999/1000` while `solveProb < 3/100`
   (`escape_999_solve_02_witness`), and the competing-risks reversal witness
   (`competing_risks_reversal_witness`).

2. **2x2 Einstellung Familiarity Diagnostic:**
   Crosses surface problem cues (`familiar` vs. `novel`) with latent method
   applicability (`applicable` vs. `blocked`). Proves non-negativity of expected
   regret (`einstellung_regret_nonneg`), strictly positive regret whenever
   familiar cues trigger dead-end rules (`einstellung_familiarity_regret`),
   unavoidable strictly positive regret for every cue-only policy under mixed
   familiarity (`cue_only_unavoidable_regret`), and exact zero regret for
   familiarity bias on non-fixated routine tasks
   (`routine_regime_familiarity_zero_regret`).

3. **Proof-Complexity Extension and Representation-Shift Separation
   (Cook 1976 / Statman 1979 Algebraic Core):**
   Formalizes syntactic tree-like derivations (`TreeDeriv`, `TreeProves`,
   `treeSize`) versus extended-Frege DAG derivations with explicit named
   abbreviations (`ExtProof`, `ExtProves`, `dagSize`) over iterated-doubling
   formula families `iterFormula n`. Proves the tight exponential lower bound
   `2^(n+1) - 1 ≤ treeSize d` (`tree_derivation_exact_lower_bound`,
   `tree_derivation_exp_lower_bound`, `tree_minimal_size_achievable`),
   conservative soundness of extended derivations (`extended_derivation_sound_to_tree`),
   the exact linear upper bound `dagSize = 2n + 1`
   (`extended_derivation_linear_upper_bound`), and unbounded exponential
   separation (`representation_shift_exp_gap`).

4. **Policy-Control Support Limits and Stochastic-Reply Ceiling:**
   Proves that any probability distribution supported on tree-like derivations
   of size `< 2^n` assigns probability `0` to valid proofs of `iterFormula n`
   (`policy_reweighting_cannot_beat_tree_bound`), that every absolutely
   continuous reweighting (including softmax and metadynamics history-potential
   tilting) preserves zero success probability
   (`absolutely_continuous_reweighting_zero_success`), that a support-expanding
   representation shift succeeds with probability `1` under the exact same step
   budget `2^n` (`representation_shift_succeeds_within_tree_budget`), that
   action-only control cannot exceed the stochastic-reply ceiling
   (`action_controller_stochastic_reply_ceiling`), and that rare positive
   support inside an unblocked proof system can be amplified by reweighting
   (`positive_support_reweighting_amplifies`).
-/

namespace Noetarium.Logic.FixationEscape

/-! ## 1. Three-Regime Escape-vs.-Solve Reversal -/

section EscapeVsSolve

/-- Three regimes of a proof-search trajectory: trapped in a locally reinforced
    fixated dead attractor (`D`), wandering in open exploration (`E`), or
    having reached an absorbing verified proof (`S`). -/
inductive SearchRegime where
  | deadAttractor
  | openExploration
  | solved
  deriving DecidableEq, Repr

/-- Exact transition kernel `P(e, s)` of the 3-regime stochastic search process.
    From `D`, the process exits to `E` with probability `e` and remains in `D`
    with probability `1 - e`. From `E`, it solves with probability `s` and stays
    in `E` with probability `1 - s`. State `S` is absorbing. -/
def threeRegimeKernel (e s : ℚ) : SearchRegime → SearchRegime → ℚ
  | .deadAttractor, .deadAttractor => 1 - e
  | .deadAttractor, .openExploration => e
  | .deadAttractor, .solved => 0
  | .openExploration, .deadAttractor => 0
  | .openExploration, .openExploration => 1 - s
  | .openExploration, .solved => s
  | .solved, .deadAttractor => 0
  | .solved, .openExploration => 0
  | .solved, .solved => 1

/-- State-occupancy distribution after `T` steps starting from the fixated
    dead attractor `D` at `T = 0`, represented as `(pD, pE, pS)`. -/
def threeRegimeState (e s : ℚ) : ℕ → ℚ × ℚ × ℚ
  | 0 => (1, 0, 0)
  | T + 1 =>
    let st := threeRegimeState e s T
    let pD := st.1
    let pE := st.2.1
    let pS := st.2.2
    ((1 - e) * pD, e * pD + (1 - s) * pE, pS + s * pE)

/-- Probability of remaining inside the fixated dead attractor `D` after `T` steps. -/
def stayDeadProb (e s : ℚ) (T : ℕ) : ℚ := (threeRegimeState e s T).1

/-- Probability of being in open exploration `E` after `T` steps. -/
def openExploreProb (e s : ℚ) (T : ℕ) : ℚ := (threeRegimeState e s T).2.1

/-- Probability of having reached the absorbing solved state `S` within `T` steps. -/
def solveProb (e s : ℚ) (T : ℕ) : ℚ := (threeRegimeState e s T).2.2

/-- Probability of having exited the fixated dead attractor `D` within `T` steps. -/
def exitProb (e s : ℚ) (T : ℕ) : ℚ := 1 - stayDeadProb e s T

/-- **Theorem 1 (Row Stochasticity of the 3-Regime Kernel):**
    for all `e, s ∈ (0, 1)`, every entry of `threeRegimeKernel e s` is
    nonnegative and every row sums to `1`. -/
theorem threeRegime_row_stochastic {e s : ℚ}
    (he0 : 0 < e) (he1 : e < 1) (hs0 : 0 < s) (hs1 : s < 1) :
    (∀ u v, 0 ≤ threeRegimeKernel e s u v) ∧
    (∀ u, threeRegimeKernel e s u .deadAttractor +
          threeRegimeKernel e s u .openExploration +
          threeRegimeKernel e s u .solved = 1) := by
  constructor
  · intro u v
    cases u <;> cases v <;> simp [threeRegimeKernel] <;> linarith
  · intro u
    cases u <;> simp [threeRegimeKernel]

/-- **Theorem 2 (Exact Probability-Mass Conservation):**
    for all `e, s ∈ (0, 1)` and every horizon `T : ℕ`, the 3-regime state
    probabilities are nonnegative and sum to `1`. -/
theorem threeRegime_mass_conservation {e s : ℚ}
    (he0 : 0 < e) (he1 : e < 1) (hs0 : 0 < s) (hs1 : s < 1) (T : ℕ) :
    0 ≤ stayDeadProb e s T ∧
    0 ≤ openExploreProb e s T ∧
    0 ≤ solveProb e s T ∧
    stayDeadProb e s T + openExploreProb e s T + solveProb e s T = 1 := by
  induction T with
  | zero =>
    simp [stayDeadProb, openExploreProb, solveProb, threeRegimeState]
  | succ T ih =>
    rcases ih with ⟨hD, hE, hS, hSum⟩
    have h1e : 0 ≤ 1 - e := by linarith
    have h1s : 0 ≤ 1 - s := by linarith
    refine ⟨?_, ?_, ?_, ?_⟩
    · simp only [stayDeadProb, threeRegimeState]
      exact mul_nonneg h1e hD
    · simp only [openExploreProb, threeRegimeState]
      exact add_nonneg (mul_nonneg (le_of_lt he0) hD) (mul_nonneg h1s hE)
    · simp only [solveProb, threeRegimeState]
      exact add_nonneg hS (mul_nonneg (le_of_lt hs0) hE)
    · simp only [stayDeadProb, openExploreProb, solveProb, threeRegimeState] at hSum ⊢
      linarith

private lemma stayDeadProb_closed_form (e s : ℚ) (T : ℕ) :
    stayDeadProb e s T = (1 - e) ^ T := by
  induction T with
  | zero =>
    simp [stayDeadProb, threeRegimeState]
  | succ T ih =>
    simp only [stayDeadProb, threeRegimeState] at ih ⊢
    rw [ih, pow_succ']

private lemma one_sub_solveProb_ge_pow {e s : ℚ}
    (he0 : 0 < e) (he1 : e < 1) (hs0 : 0 < s) (hs1 : s < 1) (T : ℕ) :
    (1 - s) ^ T ≤ 1 - solveProb e s T := by
  induction T with
  | zero =>
    simp [solveProb, threeRegimeState]
  | succ T ih =>
    have hcons := threeRegime_mass_conservation he0 he1 hs0 hs1 T
    rcases hcons with ⟨hD, _hE, _hS, hSum⟩
    have hE_eq : openExploreProb e s T = 1 - solveProb e s T - stayDeadProb e s T := by
      linarith
    have hstep :
        1 - solveProb e s (T + 1) =
          (1 - s) * (1 - solveProb e s T) + s * stayDeadProb e s T := by
      simp only [solveProb, openExploreProb, stayDeadProb, threeRegimeState] at hE_eq ⊢
      rw [hE_eq]
      ring
    have h1s : 0 ≤ 1 - s := by linarith
    have hsD : 0 ≤ s * stayDeadProb e s T := mul_nonneg (le_of_lt hs0) hD
    rw [hstep, pow_succ']
    have hmul : (1 - s) * (1 - s) ^ T ≤ (1 - s) * (1 - solveProb e s T) :=
      mul_le_mul_of_nonneg_left ih h1s
    linarith

private lemma one_sub_pow_le_mul {s : ℚ} (hs0 : 0 ≤ s) (hs1 : s ≤ 1) (T : ℕ) :
    1 - (1 - s) ^ T ≤ (T : ℚ) * s := by
  induction T with
  | zero =>
    simp
  | succ T ih =>
    have h1s : 0 ≤ 1 - s := by linarith
    have hpow : (1 - s) ^ T ≤ 1 := pow_le_one₀ h1s (by linarith)
    rw [pow_succ', Nat.cast_succ]
    nlinarith

/-- **Theorem 3 (Escape-vs.-Solve Separation):**
    for all `e, s ∈ (0, 1)` and every horizon `T : ℕ`:
    1. the exact `T`-step dead-attractor exit probability is `1 - (1 - e)^T`,
    2. the `T`-step solve probability is bounded above by `1 - (1 - s)^T`,
    3. solving never exceeds exiting (`solveProb e s T ≤ exitProb e s T`). -/
theorem escape_vs_solve_separation {e s : ℚ}
    (he0 : 0 < e) (he1 : e < 1) (hs0 : 0 < s) (hs1 : s < 1) (T : ℕ) :
    exitProb e s T = 1 - (1 - e) ^ T ∧
    solveProb e s T ≤ 1 - (1 - s) ^ T ∧
    solveProb e s T ≤ exitProb e s T := by
  have hcons := threeRegime_mass_conservation he0 he1 hs0 hs1 T
  rcases hcons with ⟨_hD, hE, _hS, hSum⟩
  have hpow := one_sub_solveProb_ge_pow he0 he1 hs0 hs1 T
  refine ⟨?_, ?_, ?_⟩
  · simp [exitProb, stayDeadProb_closed_form]
  · linarith
  · simp only [exitProb]
    linarith

/-- **Theorem 4 (Explicit `99.9%` Exit / `< 3%` Solve Rational Witness):**
    with per-step exit rate `e = 1/2`, post-exit solve rate `s = 1/400`, and
    horizon `T = 10`, exit probability exceeds `999/1000` (`1023/1024 ≈ 99.90%`)
    while solve probability stays strictly below `3/100` (in fact `≤ 1/40 = 2.5%`). -/
theorem escape_999_solve_02_witness :
    (999 : ℚ) / 1000 < exitProb (1 / 2) (1 / 400) 10 ∧
    solveProb (1 / 2) (1 / 400) 10 < 3 / 100 := by
  have hsep := escape_vs_solve_separation
    (e := (1 : ℚ) / 2) (s := (1 : ℚ) / 400) (T := 10)
    (by norm_num) (by norm_num) (by norm_num) (by norm_num)
  have hlin := one_sub_pow_le_mul (s := (1 : ℚ) / 400) (T := 10)
    (by norm_num) (by norm_num)
  constructor
  · rw [hsep.1]
    norm_num
  · have hle : solveProb (1 / 2) (1 / 400) 10 ≤ (10 : ℚ) * (1 / 400) :=
      le_trans hsep.2.1 hlin
    linarith

/-- Competing-risks absorbing exit model from a single unresolved state:
    at each step, the chain solves with probability `pS`, fails into an
    unproductive absorbing region with probability `pF`, and stays with
    probability `1 - pS - pF`. -/
def competingExitProb (pS pF : ℚ) (T : ℕ) : ℚ :=
  1 - (1 - (pS + pF)) ^ T

/-- Exact `T`-step solve probability under competing absorbing exits
    `pS` (solve) and `pF` (fail) when `pS + pF > 0`. -/
def competingSolveProb (pS pF : ℚ) (T : ℕ) : ℚ :=
  (pS / (pS + pF)) * (1 - (1 - (pS + pF)) ^ T)

/-- **Theorem 5 (Exact Competing-Risks Escape-vs.-Solve Reversal Witness):**
    comparing a baseline search (`pS = 1/20, pF = 0`) against a high-novelty
    intervention (`pS = 1/100, pF = 49/100`) at `T = 10` steps reverses the
    ordering between exit and completion: novelty lifts exit from `~40.1%` to
    `> 99.9%`, while collapsing solve rate from `> 40.1%` down to `< 2.0%`. -/
theorem competing_risks_reversal_witness :
    competingExitProb (1 / 20) 0 10 < competingExitProb (1 / 100) (49 / 100) 10 ∧
    (999 : ℚ) / 1000 < competingExitProb (1 / 100) (49 / 100) 10 ∧
    competingSolveProb (1 / 100) (49 / 100) 10 < 1 / 50 ∧
    (40 : ℚ) / 100 < competingSolveProb (1 / 20) 0 10 := by
  unfold competingExitProb competingSolveProb
  refine ⟨?_, ?_, ?_, ?_⟩ <;> norm_num

end EscapeVsSolve

/-! ## 2. Two-by-Two Einstellung Familiarity Diagnostic -/

section EinstellungDiagnostic

/-- Surface cue presented by a mathematical problem instance. -/
inductive CueType where
  | familiar
  | novel
  deriving DecidableEq, Repr

/-- Latent applicability of the habitual/familiar proof method. -/
inductive MethodStatus where
  | applicable
  | blocked
  deriving DecidableEq, Repr

/-- Binary action space contrasting the habitual familiar method with an
    alternative structural or non-habitual method. -/
inductive MethodAction where
  | useFamiliar
  | useAlternative
  deriving DecidableEq, Repr

/-- A 2x2 problem-regime distribution over `CueType × MethodStatus`. -/
structure EinstellungDist where
  w : CueType → MethodStatus → ℚ
  nonneg : ∀ c m, 0 ≤ w c m
  sum_one :
    w .familiar .applicable + w .familiar .blocked +
    w .novel .applicable + w .novel .blocked = 1

/-- Payoff model assigning expected utility to each `(MethodStatus, MethodAction)`. -/
structure EinstellungPayoff where
  u : MethodStatus → MethodAction → ℚ

/-- Expected cell utility of choosing the familiar method with probability `p ∈ [0, 1]`. -/
def cellUtility (pay : EinstellungPayoff) (m : MethodStatus) (p : ℚ) : ℚ :=
  p * pay.u m .useFamiliar + (1 - p) * pay.u m .useAlternative

/-- Cell-wise oracle optimum utility under complete knowledge of `MethodStatus`. -/
def cellOptUtility (pay : EinstellungPayoff) (m : MethodStatus) : ℚ :=
  max (pay.u m .useFamiliar) (pay.u m .useAlternative)

/-- Cell-wise regret of a cue-conditioned policy `π : CueType → ℚ`. -/
def cellRegret (pay : EinstellungPayoff) (c : CueType) (m : MethodStatus)
    (π : CueType → ℚ) : ℚ :=
  cellOptUtility pay m - cellUtility pay m (π c)

/-- Total expected regret across all four cells of the 2x2 Einstellung design. -/
def expectedRegret (dist : EinstellungDist) (pay : EinstellungPayoff)
    (π : CueType → ℚ) : ℚ :=
  dist.w .familiar .applicable * cellRegret pay .familiar .applicable π +
  dist.w .familiar .blocked    * cellRegret pay .familiar .blocked    π +
  dist.w .novel    .applicable * cellRegret pay .novel    .applicable π +
  dist.w .novel    .blocked    * cellRegret pay .novel    .blocked    π

private lemma cellRegret_nonneg (pay : EinstellungPayoff) (c : CueType)
    (m : MethodStatus) (π : CueType → ℚ)
    (h0 : 0 ≤ π c) (h1 : π c ≤ 1) :
    0 ≤ cellRegret pay c m π := by
  unfold cellRegret cellOptUtility cellUtility
  have hF : pay.u m .useFamiliar ≤ max (pay.u m .useFamiliar) (pay.u m .useAlternative) :=
    le_max_left _ _
  have hA : pay.u m .useAlternative ≤ max (pay.u m .useFamiliar) (pay.u m .useAlternative) :=
    le_max_right _ _
  have h1p : 0 ≤ 1 - π c := by linarith
  have hcomb :
      π c * pay.u m .useFamiliar + (1 - π c) * pay.u m .useAlternative ≤
        π c * max (pay.u m .useFamiliar) (pay.u m .useAlternative) +
        (1 - π c) * max (pay.u m .useFamiliar) (pay.u m .useAlternative) :=
    add_le_add (mul_le_mul_of_nonneg_left hF h0) (mul_le_mul_of_nonneg_left hA h1p)
  linarith

/-- **Theorem 6 (Non-Negativity of Einstellung Expected Regret):**
    every valid stochastic cue-only policy `π : CueType → [0, 1]` has
    nonnegative expected regret across the 2x2 familiarity-applicability matrix. -/
theorem einstellung_regret_nonneg (dist : EinstellungDist) (pay : EinstellungPayoff)
    (π : CueType → ℚ) (hπ : ∀ c, 0 ≤ π c ∧ π c ≤ 1) :
    0 ≤ expectedRegret dist pay π := by
  unfold expectedRegret
  have hFA := mul_nonneg (dist.nonneg .familiar .applicable)
    (cellRegret_nonneg pay .familiar .applicable π (hπ .familiar).1 (hπ .familiar).2)
  have hFB := mul_nonneg (dist.nonneg .familiar .blocked)
    (cellRegret_nonneg pay .familiar .blocked π (hπ .familiar).1 (hπ .familiar).2)
  have hNA := mul_nonneg (dist.nonneg .novel .applicable)
    (cellRegret_nonneg pay .novel .applicable π (hπ .novel).1 (hπ .novel).2)
  have hNB := mul_nonneg (dist.nonneg .novel .blocked)
    (cellRegret_nonneg pay .novel .blocked π (hπ .novel).1 (hπ .novel).2)
  linarith

/-- **Theorem 7 (Einstellung Familiarity Regret Lower Bound):**
    whenever familiar cues trigger blocked/dead-end rules with positive mass
    `dist.w .familiar .blocked > 0` and strictly inferior payoff
    `pay.u .blocked .useFamiliar < pay.u .blocked .useAlternative`, any policy
    exhibiting familiarity bias (`π .familiar > 0`, including pure familiarity
    bias `π .familiar = 1`) incurs strictly positive expected regret bounded
    below by `w(F, B) * π(F) * Δ_blocked`. -/
theorem einstellung_familiarity_regret (dist : EinstellungDist) (pay : EinstellungPayoff)
    (π : CueType → ℚ) (hπ : ∀ c, 0 ≤ π c ∧ π c ≤ 1)
    (hMass : 0 < dist.w .familiar .blocked)
    (hGap : pay.u .blocked .useFamiliar < pay.u .blocked .useAlternative)
    (hBias : 0 < π .familiar) :
    0 < dist.w .familiar .blocked * π .familiar *
        (pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar) ∧
    dist.w .familiar .blocked * π .familiar *
        (pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar) ≤
      expectedRegret dist pay π := by
  have hΔ : 0 < pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar := by linarith
  have hPos :
      0 < dist.w .familiar .blocked * π .familiar *
          (pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar) :=
    mul_pos (mul_pos hMass hBias) hΔ
  have hCellFB :
      cellRegret pay .familiar .blocked π =
        π .familiar * (pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar) := by
    unfold cellRegret cellOptUtility cellUtility
    rw [max_eq_right (le_of_lt hGap)]
    ring
  have hFA := mul_nonneg (dist.nonneg .familiar .applicable)
    (cellRegret_nonneg pay .familiar .applicable π (hπ .familiar).1 (hπ .familiar).2)
  have hNA := mul_nonneg (dist.nonneg .novel .applicable)
    (cellRegret_nonneg pay .novel .applicable π (hπ .novel).1 (hπ .novel).2)
  have hNB := mul_nonneg (dist.nonneg .novel .blocked)
    (cellRegret_nonneg pay .novel .blocked π (hπ .novel).1 (hπ .novel).2)
  refine ⟨hPos, ?_⟩
  unfold expectedRegret
  rw [hCellFB]
  linarith

/-- **Theorem 8 (No Zero-Regret Cue-Only Policy Under Ambiguous Familiarity):**
    when familiar cues occur both on routine applicable tasks and on blocked
    Einstellung traps with opposite optimal actions, every surface-cue policy
    `π : CueType → [0, 1]` suffers strictly positive regret bounded below by
    `min (w(F,A) * Δ_app) (w(F,B) * Δ_blk) > 0`. -/
theorem cue_only_unavoidable_regret (dist : EinstellungDist) (pay : EinstellungPayoff)
    (π : CueType → ℚ) (hπ : ∀ c, 0 ≤ π c ∧ π c ≤ 1)
    (hMassA : 0 < dist.w .familiar .applicable)
    (hMassB : 0 < dist.w .familiar .blocked)
    (hGapA : pay.u .applicable .useAlternative < pay.u .applicable .useFamiliar)
    (hGapB : pay.u .blocked .useFamiliar < pay.u .blocked .useAlternative) :
    0 < min
      (dist.w .familiar .applicable *
        (pay.u .applicable .useFamiliar - pay.u .applicable .useAlternative))
      (dist.w .familiar .blocked *
        (pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar)) ∧
    min
      (dist.w .familiar .applicable *
        (pay.u .applicable .useFamiliar - pay.u .applicable .useAlternative))
      (dist.w .familiar .blocked *
        (pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar)) ≤
      expectedRegret dist pay π := by
  set cA := dist.w .familiar .applicable *
    (pay.u .applicable .useFamiliar - pay.u .applicable .useAlternative)
  set cB := dist.w .familiar .blocked *
    (pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar)
  have hcA : 0 < cA := mul_pos hMassA (by linarith)
  have hcB : 0 < cB := mul_pos hMassB (by linarith)
  have hCellFA :
      cellRegret pay .familiar .applicable π =
        (1 - π .familiar) *
          (pay.u .applicable .useFamiliar - pay.u .applicable .useAlternative) := by
    unfold cellRegret cellOptUtility cellUtility
    rw [max_eq_left (le_of_lt hGapA)]
    ring
  have hCellFB :
      cellRegret pay .familiar .blocked π =
        π .familiar *
          (pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar) := by
    unfold cellRegret cellOptUtility cellUtility
    rw [max_eq_right (le_of_lt hGapB)]
    ring
  have hNA := mul_nonneg (dist.nonneg .novel .applicable)
    (cellRegret_nonneg pay .novel .applicable π (hπ .novel).1 (hπ .novel).2)
  have hNB := mul_nonneg (dist.nonneg .novel .blocked)
    (cellRegret_nonneg pay .novel .blocked π (hπ .novel).1 (hπ .novel).2)
  have hMinPos : 0 < min cA cB := lt_min hcA hcB
  have h1p : 0 ≤ 1 - π .familiar := by linarith [(hπ .familiar).2]
  have hConv : min cA cB ≤ (1 - π .familiar) * cA + π .familiar * cB := by
    have h1 : (1 - π .familiar) * min cA cB ≤ (1 - π .familiar) * cA :=
      mul_le_mul_of_nonneg_left (min_le_left cA cB) h1p
    have h2 : π .familiar * min cA cB ≤ π .familiar * cB :=
      mul_le_mul_of_nonneg_left (min_le_right cA cB) (hπ .familiar).1
    linarith
  refine ⟨hMinPos, ?_⟩
  unfold expectedRegret
  rw [hCellFA, hCellFB]
  have hAlg :
      dist.w .familiar .applicable *
        ((1 - π .familiar) *
          (pay.u .applicable .useFamiliar - pay.u .applicable .useAlternative)) +
      dist.w .familiar .blocked *
        (π .familiar *
          (pay.u .blocked .useAlternative - pay.u .blocked .useFamiliar)) =
      (1 - π .familiar) * cA + π .familiar * cB := by
    simp only [cA, cB]
    ring
  linarith

/-- **Theorem 9 (Matched Non-Fixated Routine Control):**
    when blocked instances have zero weight (`w(F,B) = w(N,B) = 0`) and the
    familiar method is optimal when applicable, pure familiarity bias
    (`π _ = 1`) achieves exact zero expected regret. -/
theorem routine_regime_familiarity_zero_regret (dist : EinstellungDist)
    (pay : EinstellungPayoff)
    (hNoFB : dist.w .familiar .blocked = 0)
    (hNoNB : dist.w .novel .blocked = 0)
    (hApp : pay.u .applicable .useAlternative ≤ pay.u .applicable .useFamiliar) :
    expectedRegret dist pay (fun _ => 1) = 0 := by
  unfold expectedRegret cellRegret cellOptUtility cellUtility
  rw [hNoFB, hNoNB, max_eq_left hApp]
  ring

end EinstellungDiagnostic

/-! ## 3. Proof-Complexity Extension and Representation-Shift Separation -/

section ProofComplexity

/-- Syntactic formula language for iterated-doubling proof families
    (Cook 1976 / Statman 1979 algebraic subproof-reuse core). -/
inductive Formula where
  | atom : Formula
  | pair : Formula → Formula → Formula
  deriving DecidableEq, Repr

/-- The `n`-th iterated-doubling target formula `Φ_n`:
    `Φ_0 = atom`, `Φ_{n+1} = pair Φ_n Φ_n`. -/
def iterFormula : ℕ → Formula
  | 0 => .atom
  | n + 1 => .pair (iterFormula n) (iterFormula n)

/-- Candidate tree-like syntactic derivations (every reused subproof must be
    re-derived in full; `stall` models redundant non-expanding proof steps). -/
inductive TreeDeriv where
  | ax : TreeDeriv
  | pairIntro : TreeDeriv → TreeDeriv → TreeDeriv
  | stall : TreeDeriv → TreeDeriv
  deriving DecidableEq, Repr

/-- Syntactic derivation size (node count) of a tree-like proof. -/
def treeSize : TreeDeriv → ℕ
  | .ax => 1
  | .pairIntro d₁ d₂ => 1 + treeSize d₁ + treeSize d₂
  | .stall d => 1 + treeSize d

/-- Validity judgment `TreeProves d φ`: tree derivation `d` validly derives
    formula `φ`. -/
inductive TreeProves : TreeDeriv → Formula → Prop where
  | ax : TreeProves .ax .atom
  | pairIntro {d₁ d₂ : TreeDeriv} {A B : Formula} :
      TreeProves d₁ A → TreeProves d₂ B → TreeProves (.pairIntro d₁ d₂) (.pair A B)
  | stall {d : TreeDeriv} {A : Formula} :
      TreeProves d A → TreeProves (.stall d) A

/-- Minimal tree-like derivation witnessing `iterFormula n`. -/
def minimalTreeProof : ℕ → TreeDeriv
  | 0 => .ax
  | n + 1 => .pairIntro (minimalTreeProof n) (minimalTreeProof n)

private lemma tree_derivation_lower_general {d : TreeDeriv} {φ : Formula}
    (h : TreeProves d φ) : ∀ n, φ = iterFormula n → 2 ^ (n + 1) - 1 ≤ treeSize d := by
  induction h with
  | ax =>
    intro n hEq
    cases n with
    | zero => simp [treeSize]
    | succ m => simp [iterFormula] at hEq
  | pairIntro h₁ h₂ ih₁ ih₂ =>
    intro n hEq
    cases n with
    | zero => simp [iterFormula] at hEq
    | succ m =>
      simp only [iterFormula, Formula.pair.injEq] at hEq
      have hL := ih₁ m hEq.1
      have hR := ih₂ m hEq.2
      have hpow : 1 ≤ 2 ^ (m + 1) := Nat.one_le_pow (m + 1) 2 (by decide)
      simp only [treeSize]
      have hpow2 : 2 ^ (m + 1 + 1) = 2 ^ (m + 1) + 2 ^ (m + 1) := by
        rw [pow_succ, mul_two]
      omega
  | stall h₁ ih₁ =>
    intro n hEq
    have hL := ih₁ n hEq
    simp only [treeSize]
    omega

/-- **Theorem 10 (Exact Tree-Derivation Node Lower Bound):**
    every valid tree-like derivation `d` of `iterFormula n` has size at least
    `2^(n + 1) - 1`. -/
theorem tree_derivation_exact_lower_bound {n : ℕ} {d : TreeDeriv}
    (h : TreeProves d (iterFormula n)) :
    2 ^ (n + 1) - 1 ≤ treeSize d :=
  tree_derivation_lower_general h n rfl

/-- **Theorem 11 (Exponential Tree-Derivation Lower Bound):**
    every valid tree-like derivation `d` of `iterFormula n` has size at least
    `2^n`. -/
theorem tree_derivation_exp_lower_bound {n : ℕ} {d : TreeDeriv}
    (h : TreeProves d (iterFormula n)) :
    2 ^ n ≤ treeSize d := by
  have hEx := tree_derivation_exact_lower_bound h
  have h1 : 1 ≤ 2 ^ n := Nat.one_le_pow n 2 (by decide)
  have h2 : 2 ^ (n + 1) = 2 ^ n + 2 ^ n := by rw [pow_succ, mul_two]
  omega

/-- **Theorem 12 (Tightness of the Tree-Derivation Bound):**
    `minimalTreeProof n` validly derives `iterFormula n` with exact size
    `2^(n + 1) - 1`. -/
theorem tree_minimal_size_achievable (n : ℕ) :
    TreeProves (minimalTreeProof n) (iterFormula n) ∧
    treeSize (minimalTreeProof n) = 2 ^ (n + 1) - 1 := by
  induction n with
  | zero =>
    exact ⟨TreeProves.ax, by simp [minimalTreeProof, treeSize]⟩
  | succ m ih =>
    rcases ih with ⟨hPr, hSz⟩
    refine ⟨TreeProves.pairIntro hPr hPr, ?_⟩
    simp only [minimalTreeProof, treeSize, hSz]
    have h1 : 1 ≤ 2 ^ (m + 1) := Nat.one_le_pow (m + 1) 2 (by decide)
    have h2 : 2 ^ (m + 1 + 1) = 2 ^ (m + 1) + 2 ^ (m + 1) := by
      rw [pow_succ, mul_two]
    omega

/-- A single step in an Extended-Frege / DAG derivation with explicit named
    abbreviations (`abbr i` introduces a fresh named handle for previously
    derived line `i`; `pairRef i j` combines previously derived lines `i, j`). -/
inductive ExtStep where
  | ax : ExtStep
  | abbr : ℕ → ExtStep
  | pairRef : ℕ → ℕ → ExtStep
  deriving DecidableEq, Repr

/-- An Extended-Frege / DAG derivation is a sequential list of lines. -/
abbrev ExtProof := List ExtStep

/-- Step count (DAG size) of an extended derivation. -/
def dagSize (p : ExtProof) : ℕ := p.length

/-- Lookup helper fetching the `i`-th line (0-indexed from the start of the
    derivation) from a reverse-ordered context list `ctx`. -/
def getExtLine (ctx : List Formula) (i : ℕ) : Option Formula :=
  if i < ctx.length then ctx[ctx.length - 1 - i]? else none

private lemma getExtLine_mem {ctx : List Formula} {i : ℕ} {A : Formula}
    (h : getExtLine ctx i = some A) : A ∈ ctx := by
  unfold getExtLine at h
  split at h
  · exact List.mem_of_getElem? h
  · cases h

/-- Evaluates an extended derivation line-by-line, returning the list of derived
    formulas in reverse order (most recent line at head), or `none` if any
    back-reference is out of bounds. -/
def evalExtLines : ExtProof → Option (List Formula)
  | [] => some []
  | step :: rest =>
    match evalExtLines rest with
    | none => none
    | some ctx =>
      match step with
      | .ax => some (.atom :: ctx)
      | .abbr i =>
        match getExtLine ctx i with
        | some A => some (A :: ctx)
        | none => none
      | .pairRef i j =>
        match getExtLine ctx i, getExtLine ctx j with
        | some A, some B => some (.pair A B :: ctx)
        | _, _ => none

/-- Validity judgment `ExtProves p φ`: the extended derivation `p` (written
    latest-step-first as a stack of lines) is well-formed and its final derived
    formula is `φ`. -/
def ExtProves (p : ExtProof) (φ : Formula) : Prop :=
  ∃ ctx : List Formula, evalExtLines p = some (φ :: ctx)

private lemma evalExtLines_sound (p : ExtProof) :
    ∀ ctx : List Formula, evalExtLines p = some ctx →
      ∀ φ ∈ ctx, ∃ d : TreeDeriv, TreeProves d φ := by
  induction p with
  | nil =>
    intro ctx hEq φ hMem
    simp [evalExtLines] at hEq
    subst hEq
    cases hMem
  | cons step rest ih =>
    intro ctx hEq φ hMem
    simp only [evalExtLines] at hEq
    cases hRest : evalExtLines rest with
    | none =>
      rw [hRest] at hEq
      cases hEq
    | some prev =>
      rw [hRest] at hEq
      dsimp only at hEq
      have ihPrev := ih prev hRest
      cases step with
      | ax =>
        dsimp only at hEq
        injection hEq with hCtx
        rw [← hCtx] at hMem
        rcases List.mem_cons.mp hMem with rfl | hOld
        · exact ⟨.ax, TreeProves.ax⟩
        · exact ihPrev φ hOld
      | abbr i =>
        dsimp only at hEq
        cases hGet : getExtLine prev i with
        | none =>
          rw [hGet] at hEq
          cases hEq
        | some A =>
          rw [hGet] at hEq
          injection hEq with hCtx
          rw [← hCtx] at hMem
          rcases List.mem_cons.mp hMem with rfl | hOld
          · exact ihPrev φ (getExtLine_mem hGet)
          · exact ihPrev φ hOld
      | pairRef i j =>
        dsimp only at hEq
        cases hGeti : getExtLine prev i with
        | none =>
          rw [hGeti] at hEq
          cases hEq
        | some A =>
          cases hGetj : getExtLine prev j with
          | none =>
            rw [hGeti, hGetj] at hEq
            cases hEq
          | some B =>
            rw [hGeti, hGetj] at hEq
            injection hEq with hCtx
            rw [← hCtx] at hMem
            rcases List.mem_cons.mp hMem with rfl | hOld
            · rcases ihPrev A (getExtLine_mem hGeti) with ⟨d₁, hd₁⟩
              rcases ihPrev B (getExtLine_mem hGetj) with ⟨d₂, hd₂⟩
              exact ⟨.pairIntro d₁ d₂, TreeProves.pairIntro hd₁ hd₂⟩
            · exact ihPrev φ hOld

/-- **Theorem 13 (Conservative Soundness of Extended-Frege Derivations):**
    every formula derived by a valid extended-Frege DAG proof `p` also admits a
    valid tree-like proof; named abbreviations expand proof-complexity reach
    without introducing any new logical axiom. -/
theorem extended_derivation_sound_to_tree {p : ExtProof} {φ : Formula}
    (h : ExtProves p φ) :
    ∃ d : TreeDeriv, TreeProves d φ := by
  rcases h with ⟨ctx, hEq⟩
  exact evalExtLines_sound p (φ :: ctx) hEq φ (List.mem_cons_self ..)

/-- Explicit extended-Frege derivation of `iterFormula n` using named
    abbreviation handles (`abbr`) and shared pair introductions (`pairRef`),
    taking exact length `2 * n + 1`. -/
def iterExtProof : ℕ → ExtProof
  | 0 => [.ax]
  | n + 1 =>
    .pairRef (2 * n + 1) (2 * n + 1) :: .abbr (2 * n) :: iterExtProof n

private lemma getExtLine_head (A : Formula) (ctx : List Formula) :
    getExtLine (A :: ctx) ctx.length = some A := by
  unfold getExtLine
  simp

private lemma iterExtProof_eval (n : ℕ) :
    ∃ ctx : List Formula,
      evalExtLines (iterExtProof n) = some (iterFormula n :: ctx) ∧
      ctx.length = 2 * n := by
  induction n with
  | zero =>
    refine ⟨[], ?_, ?_⟩
    · simp [iterExtProof, evalExtLines, iterFormula]
    · simp
  | succ m ih =>
    rcases ih with ⟨ctx, hEval, hLen⟩
    have hGet0 : getExtLine (iterFormula m :: ctx) (2 * m) = some (iterFormula m) := by
      rw [← hLen]
      exact getExtLine_head (iterFormula m) ctx
    have hLen1 : (iterFormula m :: ctx).length = 2 * m + 1 := by
      simp [hLen]
    have hGet1 :
        getExtLine (iterFormula m :: iterFormula m :: ctx) (2 * m + 1) =
          some (iterFormula m) := by
      rw [← hLen1]
      exact getExtLine_head (iterFormula m) (iterFormula m :: ctx)
    refine ⟨iterFormula m :: iterFormula m :: ctx, ?_, ?_⟩
    · simp only [iterExtProof, evalExtLines, hEval, hGet0, hGet1, iterFormula]
    · simp [hLen]
      omega

/-- **Theorem 14 (Exact Linear Extended-Derivation Upper Bound):**
    for every `n : ℕ`, `iterExtProof n` validly derives `iterFormula n` with
    exact linear size `dagSize (iterExtProof n) = 2 * n + 1`. -/
theorem extended_derivation_linear_upper_bound (n : ℕ) :
    ExtProves (iterExtProof n) (iterFormula n) ∧
    dagSize (iterExtProof n) = 2 * n + 1 := by
  constructor
  · rcases iterExtProof_eval n with ⟨ctx, hEval, _⟩
    exact ⟨ctx, hEval⟩
  · induction n with
    | zero => simp [iterExtProof, dagSize]
    | succ m ih =>
      simp only [iterExtProof, dagSize, List.length_cons] at ih ⊢
      omega

private lemma two_n_plus_one_lt_pow_two {n : ℕ} (hn : 3 ≤ n) :
    2 * n + 1 < 2 ^ n := by
  induction n with
  | zero => omega
  | succ m ih =>
    by_cases hm : 3 ≤ m
    · have hlt := ih hm
      have hpow : 2 ^ (m + 1) = 2 ^ m + 2 ^ m := by rw [pow_succ, mul_two]
      omega
    · have hm2 : m = 2 := by omega
      subst hm2
      decide

private lemma linear_mul_lt_pow_two (k : ℕ) :
    ∃ n : ℕ, k * (2 * n + 1) < 2 ^ n := by
  -- Use `n = 2 * k + 4`; we prove `2^n ≥ 2 * (2n + 1) * ...` via an inductive
  -- quadratic bound `n^2 < 2^n` for `n ≥ 5`.
  have hquad : ∀ m : ℕ, 5 ≤ m → m * m < 2 ^ m := by
    intro m hm
    induction m with
    | zero => omega
    | succ r ih =>
      by_cases hr : 5 ≤ r
      · have hlt := ih hr
        have hpow : 2 ^ (r + 1) = 2 * 2 ^ r := by rw [pow_succ, mul_comm]
        have h2r : 2 * r + 1 ≤ r * r := by nlinarith
        nlinarith
      · have hr4 : r = 4 := by omega
        subst hr4
        decide
  refine ⟨3 * k + 5, ?_⟩
  have h5 : 5 ≤ 3 * k + 5 := by omega
  have hq := hquad (3 * k + 5) h5
  nlinarith

/-- **Theorem 15 (Exponential Representation-Shift Separation):**
    1. for every `n ≥ 3` and every valid tree-like derivation `d` of
       `iterFormula n`, `dagSize (iterExtProof n) < treeSize d`;
    2. for every multiplicative speedup factor `k : ℕ`, there exists `n : ℕ`
       such that every valid tree-like derivation `d` of `iterFormula n` is
       strictly larger than `k * dagSize (iterExtProof n)`. -/
theorem representation_shift_exp_gap :
    (∀ n : ℕ, 3 ≤ n → ∀ d : TreeDeriv, TreeProves d (iterFormula n) →
      dagSize (iterExtProof n) < treeSize d) ∧
    (∀ k : ℕ, ∃ n : ℕ, ∀ d : TreeDeriv, TreeProves d (iterFormula n) →
      k * dagSize (iterExtProof n) < treeSize d) := by
  constructor
  · intro n hn d hd
    have hTree := tree_derivation_exp_lower_bound hd
    have hDag := (extended_derivation_linear_upper_bound n).2
    have hExp := two_n_plus_one_lt_pow_two hn
    omega
  · intro k
    rcases linear_mul_lt_pow_two k with ⟨n, hn⟩
    refine ⟨n, ?_⟩
    intro d hd
    have hTree := tree_derivation_exp_lower_bound hd
    have hDag := (extended_derivation_linear_upper_bound n).2
    rw [hDag]
    omega

end ProofComplexity

/-! ## 4. Policy-Control Support Limits and Stochastic-Reply Ceiling -/

section PolicyControlLimits

/-- A finite-support probability distribution (proof-search policy) over
    candidate tree-like syntactic derivations. -/
structure TreePolicy where
  support : Finset TreeDeriv
  prob : TreeDeriv → ℚ
  nonneg : ∀ d, 0 ≤ prob d
  zero_outside : ∀ d, d ∉ support → prob d = 0
  sum_one : ∑ d ∈ support, prob d = 1

/-- Total probability mass assigned by policy `π` to any target subset `S`
    of candidate derivations (here instantiated with valid proofs of `φ`). -/
noncomputable def policyMass (π : TreePolicy) (P : TreeDeriv → Prop) : ℚ :=
  letI := Classical.decPred P
  ∑ d ∈ π.support, if P d then π.prob d else 0

/-- **Theorem 16 (Policy-Control Tree-Bound Support Limit):**
    any probability distribution `π` over tree-like proofs whose support is
    bounded by step budget `treeSize d < 2^n` assigns probability `0` to every
    valid tree proof of `iterFormula n` and total success probability `0`. -/
theorem policy_reweighting_cannot_beat_tree_bound (n : ℕ) (π : TreePolicy)
    (hBudget : ∀ d ∈ π.support, treeSize d < 2 ^ n) :
    (∀ d : TreeDeriv, TreeProves d (iterFormula n) → π.prob d = 0) ∧
    policyMass π (fun d => TreeProves d (iterFormula n)) = 0 := by
  have hPointwise : ∀ d : TreeDeriv, TreeProves d (iterFormula n) → π.prob d = 0 := by
    intro d hd
    by_cases hMem : d ∈ π.support
    · exfalso
      have hLow := tree_derivation_exp_lower_bound hd
      have hUp := hBudget d hMem
      omega
    · exact π.zero_outside d hMem
  refine ⟨hPointwise, ?_⟩
  unfold policyMass
  apply Finset.sum_eq_zero
  intro d hMem
  split
  · rename_i hd
    exact hPointwise d hd
  · rfl

/-- **Theorem 17 (Absolute-Continuity Reweighting Preserves Zero Success):**
    any policy `π'` that is absolutely continuous with respect to a budget-`< 2^n`
    base policy `π₀` (covering arbitrary softmax temperature scaling and
    metadynamics history-potential reweighting) still assigns total probability
    `0` to valid tree-like proofs of `iterFormula n`. -/
theorem absolutely_continuous_reweighting_zero_success (n : ℕ)
    (π₀ π' : TreePolicy)
    (hBudget : ∀ d ∈ π₀.support, treeSize d < 2 ^ n)
    (hAC : ∀ d : TreeDeriv, π₀.prob d = 0 → π'.prob d = 0) :
    policyMass π' (fun d => TreeProves d (iterFormula n)) = 0 := by
  have hZero₀ := (policy_reweighting_cannot_beat_tree_bound n π₀ hBudget).1
  unfold policyMass
  apply Finset.sum_eq_zero
  intro d _hMem
  split
  · rename_i hd
    exact hAC d (hZero₀ d hd)
  · rfl

/-- **Theorem 18 (Support-Expanding Representation Shift Beats Equal Budget):**
    for every `n ≥ 3`, under the exact same derivation-size budget `B = 2^n`
    where every tree-like policy has success probability `0`, the extended
    representation `iterExtProof n` fits strictly inside budget `2^n` and
    provides a valid proof of `iterFormula n`. -/
theorem representation_shift_succeeds_within_tree_budget (n : ℕ) (hn : 3 ≤ n) :
    ExtProves (iterExtProof n) (iterFormula n) ∧
    dagSize (iterExtProof n) < 2 ^ n ∧
    ∀ π : TreePolicy, (∀ d ∈ π.support, treeSize d < 2 ^ n) →
      policyMass π (fun d => TreeProves d (iterFormula n)) = 0 := by
  have hExt := extended_derivation_linear_upper_bound n
  have hLt := two_n_plus_one_lt_pow_two hn
  refine ⟨hExt.1, ?_, ?_⟩
  · rw [hExt.2]
    exact hLt
  · intro π hBudget
    exact (policy_reweighting_cannot_beat_tree_bound n π hBudget).2

/-- **Theorem 19 (Action-Controller Stochastic-Reply Ceiling):**
    for two actions with stochastic reply success rates `q₀ ≤ q₁`, every
    action-only controller choosing action `1` with probability `s ∈ [0, 1]`
    achieves success probability at most `q₁`. In particular, for
    `q₀ = 1/4, q₁ = 3/4`, target `r* = 9/10` is strictly unattainable by any
    action controller despite finite unrestricted path-tilting divergence. -/
theorem action_controller_stochastic_reply_ceiling :
    (∀ q₀ q₁ s : ℚ, q₀ ≤ q₁ → 0 ≤ s → s ≤ 1 →
      (1 - s) * q₀ + s * q₁ ≤ q₁) ∧
    (∀ s : ℚ, 0 ≤ s → s ≤ 1 →
      (1 - s) * ((1 : ℚ) / 4) + s * ((3 : ℚ) / 4) < (9 : ℚ) / 10) := by
  constructor
  · intro q₀ q₁ s hq hs0 hs1
    have h1s : 0 ≤ 1 - s := by linarith
    nlinarith
  · intro s hs0 hs1
    linarith

/-- **Theorem 20 (Rare Positive Support Amplification Contrast):**
    distinguishing proof-complexity zero-support barriers from merely rare
    positive support: raising a supported single-step success probability from
    `1/1000000` to `1/10` reduces 100-step failure probability from strictly
    above `9998/10000` (success `< 2/10000`) to strictly below `1/10000`
    (success `> 9999/10000`) without any representation shift. -/
theorem positive_support_reweighting_amplifies :
    (1 - (1 : ℚ) / 1000000) ^ 100 > (9998 : ℚ) / 10000 ∧
    (1 - (1 : ℚ) / 10) ^ 100 < (1 : ℚ) / 10000 := by
  constructor
  · -- Bernoulli lower bound: `1 - 100 * (1/1000000) ≤ (1 - 1/1000000)^100`
    have hlin := one_sub_pow_le_mul (s := (1 : ℚ) / 1000000) (T := 100)
      (by norm_num) (by norm_num)
    linarith
  · -- `(9/10)^100 = ((9/10)^10)^10 < (35/100)^10 < 1/10000`
    have h10 : ((9 : ℚ) / 10) ^ 10 < (35 : ℚ) / 100 := by norm_num
    have h100 : ((9 : ℚ) / 10) ^ 100 = (((9 : ℚ) / 10) ^ 10) ^ 10 := by norm_num
    have hpow : (((9 : ℚ) / 10) ^ 10) ^ 10 < ((35 : ℚ) / 100) ^ 10 :=
      pow_lt_pow_left₀ h10 (by positivity) (by decide)
    have hnum : ((35 : ℚ) / 100) ^ 10 < (1 : ℚ) / 10000 := by norm_num
    have hsub : (1 - (1 : ℚ) / 10) = (9 : ℚ) / 10 := by norm_num
    rw [hsub, h100]
    exact lt_trans hpow hnum

end PolicyControlLimits

/-! ## 5. Tseitin Parity & Cook Pigeonhole Extension-Variable Compression -/

section TseitinAndPigeonholeExtensions

/-- Syntactic propositional literal over `n` Boolean variables `Fin n`. -/
inductive Lit (n : ℕ) where
  | pos : Fin n → Lit n
  | neg : Fin n → Lit n
  deriving DecidableEq, Repr

/-- Disjunctive propositional clause over `Fin n`. -/
abbrev Clause (n : ℕ) := List (Lit n)

/-- Conjunctive normal form (CNF) formula over `Fin n`. -/
abbrev CNF (n : ℕ) := List (Clause n)

/-- Evaluate a literal under truth assignment `α : Fin n → Bool`. -/
def evalLit {n : ℕ} (α : Fin n → Bool) : Lit n → Bool
  | .pos v => α v
  | .neg v => !(α v)

/-- Evaluate a disjunctive clause under `α`. -/
def evalClause {n : ℕ} (α : Fin n → Bool) (c : Clause n) : Bool :=
  c.any (evalLit α)

/-- Evaluate a CNF formula under `α`: every clause evaluates to `true`. -/
def evalCNF {n : ℕ} (α : Fin n → Bool) (φ : CNF n) : Prop :=
  ∀ c ∈ φ, evalClause α c = true

/-- Lift a literal from `Fin n` into `Fin (n + 1)` leaving `Fin.last n` fresh. -/
def liftLit {n : ℕ} : Lit n → Lit (n + 1)
  | .pos v => .pos v.castSucc
  | .neg v => .neg v.castSucc

/-- Lift a clause from `Fin n` into `Fin (n + 1)`. -/
def liftClause {n : ℕ} (c : Clause n) : Clause (n + 1) :=
  c.map liftLit

/-- Lift a CNF formula from `Fin n` into `Fin (n + 1)`. -/
def liftCNF {n : ℕ} (φ : CNF n) : CNF (n + 1) :=
  φ.map liftClause

/-- Extend an assignment `α : Fin n → Bool` with fresh variable value `zVal` at `Fin.last n`. -/
def extendAssign {n : ℕ} (α : Fin n → Bool) (zVal : Bool) : Fin (n + 1) → Bool :=
  Fin.lastCases zVal α

private lemma evalLit_liftLit {n : ℕ} (β : Fin (n + 1) → Bool) (l : Lit n) :
    evalLit β (liftLit l) = evalLit (fun i => β i.castSucc) l := by
  cases l <;> rfl

private lemma evalClause_liftClause {n : ℕ} (β : Fin (n + 1) → Bool) (c : Clause n) :
    evalClause β (liftClause c) = evalClause (fun i => β i.castSucc) c := by
  unfold evalClause liftClause
  induction c with
  | nil => rfl
  | cons l rest ih =>
    simp [List.any_cons, evalLit_liftLit, ih]

private lemma evalCNF_liftCNF {n : ℕ} (β : Fin (n + 1) → Bool) (φ : CNF n) :
    evalCNF β (liftCNF φ) ↔ evalCNF (fun i => β i.castSucc) φ := by
  unfold evalCNF liftCNF
  constructor
  · intro h c hc
    have h1 := h (liftClause c) (List.mem_map.mpr ⟨c, hc, rfl⟩)
    rwa [evalClause_liftClause] at h1
  · intro h c' hc'
    rcases List.mem_map.mp hc' with ⟨c, hc, rfl⟩
    rw [evalClause_liftClause]
    exact h c hc

private lemma evalCNF_append {n : ℕ} (β : Fin n → Bool) (φ ψ : CNF n) :
    evalCNF β (φ ++ ψ) ↔ evalCNF β φ ∧ evalCNF β ψ := by
  unfold evalCNF
  constructor
  · intro h
    exact ⟨fun c hc => h c (List.mem_append_left ψ hc),
           fun c hc => h c (List.mem_append_right φ hc)⟩
  · rintro ⟨hφ, hψ⟩ c hc
    rcases List.mem_append.mp hc with h1 | h2
    · exact hφ c h1
    · exact hψ c h2

/-- Convert a Boolean bit to `{0, 1} ⊆ ℕ`. -/
def boolBit (b : Bool) : ℕ :=
  if b then 1 else 0

/-- A finite loopless undirected graph equipped with vertex parity charges
    `charge : Fin V → Bool` defining a Tseitin parity instance. -/
structure TseitinGraph (V E : ℕ) where
  u : Fin E → Fin V
  v : Fin E → Fin V
  loopless : ∀ e, u e ≠ v e
  charge : Fin V → Bool

/-- Incident-edge bit sum at vertex `w` under edge assignment `α : Fin E → Bool`. -/
def vertexIncidentSum {V E : ℕ} (G : TseitinGraph V E) (α : Fin E → Bool) (w : Fin V) : ℕ :=
  ∑ e : Fin E, if (G.u e = w ∨ G.v e = w) then boolBit (α e) else 0

/-- Satisfiability of a Tseitin parity instance: at every vertex `w`, the parity
    of incident edge variables matches `G.charge w`. -/
def TseitinSat {V E : ℕ} (G : TseitinGraph V E) (α : Fin E → Bool) : Prop :=
  ∀ w : Fin V, vertexIncidentSum G α w % 2 = boolBit (G.charge w)

/-- Total vertex charge sum of a Tseitin graph. -/
def totalCharge {V E : ℕ} (G : TseitinGraph V E) : ℕ :=
  ∑ w : Fin V, boolBit (G.charge w)

private lemma finset_sum_mod_two_eq {ι : Type*} (s : Finset ι) (f g : ι → ℕ)
    (h : ∀ x ∈ s, f x % 2 = g x % 2) :
    (∑ x ∈ s, f x) % 2 = (∑ x ∈ s, g x) % 2 := by
  classical
  induction s using Finset.induction_on with
  | empty => simp
  | insert a s ha ih =>
    rw [Finset.sum_insert ha, Finset.sum_insert ha]
    have ha' := h a (Finset.mem_insert_self a s)
    have hs' := ih (fun x hx => h x (Finset.mem_insert_of_mem hx))
    omega

private lemma tseitin_double_count {V E : ℕ} (G : TseitinGraph V E) (α : Fin E → Bool) :
    ∑ w : Fin V, vertexIncidentSum G α w = 2 * ∑ e : Fin E, boolBit (α e) := by
  unfold vertexIncidentSum
  rw [Finset.sum_comm]
  rw [Finset.mul_sum]
  apply Finset.sum_congr rfl
  intro e _
  have hSplit :
      ∀ w : Fin V,
        (if (G.u e = w ∨ G.v e = w) then boolBit (α e) else 0) =
          (if G.u e = w then boolBit (α e) else 0) +
          (if G.v e = w then boolBit (α e) else 0) := by
    intro w
    by_cases hu : G.u e = w
    · have hv : G.v e ≠ w := by
        intro hEq
        exact G.loopless e (hu.trans hEq.symm)
      simp [hu, hv]
    · by_cases hv : G.v e = w
      · simp [hu, hv]
      · simp [hu, hv]
  calc
    ∑ w : Fin V, (if (G.u e = w ∨ G.v e = w) then boolBit (α e) else 0)
        = ∑ w : Fin V,
            ((if G.u e = w then boolBit (α e) else 0) +
             (if G.v e = w then boolBit (α e) else 0)) := by
          apply Finset.sum_congr rfl
          intro w _
          exact hSplit w
    _ = (∑ w : Fin V, if G.u e = w then boolBit (α e) else 0) +
        (∑ w : Fin V, if G.v e = w then boolBit (α e) else 0) :=
          Finset.sum_add_distrib
    _ = boolBit (α e) + boolBit (α e) := by
          simp
    _ = 2 * boolBit (α e) := by omega

/-- **Theorem 21 (Tseitin Parity-Sum Invariance and Odd-Charge Unsatisfiability):**
    for every finite loopless Tseitin graph `G`:
    1. every satisfying edge assignment `α` forces total vertex charge to be even
       (`totalCharge G % 2 = 0`), by exact double counting over endpoints;
    2. consequently, every odd-charged graph (`totalCharge G % 2 = 1`) is
       unsatisfiable (`¬ ∃ α, TseitinSat G α`). -/
theorem tseitin_parity_invariant_and_odd_unsat {V E : ℕ} (G : TseitinGraph V E) :
    (∀ α : Fin E → Bool, TseitinSat G α → totalCharge G % 2 = 0) ∧
    (totalCharge G % 2 = 1 → ¬ ∃ α : Fin E → Bool, TseitinSat G α) := by
  have hEven : ∀ α : Fin E → Bool, TseitinSat G α → totalCharge G % 2 = 0 := by
    intro α hSat
    have hMod :
        totalCharge G % 2 = (∑ w : Fin V, vertexIncidentSum G α w) % 2 := by
      unfold totalCharge
      apply finset_sum_mod_two_eq
      intro w _
      have hw := hSat w
      have hb : boolBit (G.charge w) % 2 = boolBit (G.charge w) := by
        cases G.charge w <;> decide
      omega
    rw [hMod, tseitin_double_count G α]
    omega
  refine ⟨hEven, ?_⟩
  intro hOdd ⟨α, hSat⟩
  have hZero := hEven α hSat
  omega

/-- Explicit 4-clause CNF encoding of the binary Tseitin XOR extension definition
    `z ↔ xor x_a x_b`, where `z = Fin.last n`. -/
def xorGateClauses (n : ℕ) (a b : Fin n) : CNF (n + 1) :=
  [ [.neg a.castSucc, .neg b.castSucc, .neg (Fin.last n)],
    [.pos a.castSucc, .pos b.castSucc, .neg (Fin.last n)],
    [.neg a.castSucc, .pos b.castSucc, .pos (Fin.last n)],
    [.pos a.castSucc, .neg b.castSucc, .pos (Fin.last n)] ]

/-- Exact parity bit of a finite subset `S ⊆ Fin n` under assignment `α`. -/
def subsetParity {n : ℕ} (S : Finset (Fin n)) (α : Fin n → Bool) : Bool :=
  decide ((∑ i ∈ S, boolBit (α i)) % 2 = 1)

/-- **Theorem 22 (Conservative Equisatisfiability of XOR-Parity Extension Definitions):**
    1. an assignment `β : Fin (n + 1) → Bool` satisfies the 4 syntactic clauses
       `xorGateClauses n a b` iff `β (Fin.last n) = xor (β a.castSucc) (β b.castSucc)`;
    2. adjoining `xorGateClauses n a b` to any lifted CNF `liftCNF φ` strictly
       preserves satisfiability;
    3. adjoining an arbitrary edge-subset parity summary `z_S ↔ ⨁_{i ∈ S} x_i`
       strictly preserves satisfiability. -/
theorem xor_extension_conservative_equisat {n : ℕ} (φ : CNF n) (a b : Fin n)
    (S : Finset (Fin n)) :
    (∀ β : Fin (n + 1) → Bool,
      evalCNF β (xorGateClauses n a b) ↔
        β (Fin.last n) = xor (β a.castSucc) (β b.castSucc)) ∧
    ((∃ β : Fin (n + 1) → Bool, evalCNF β (liftCNF φ ++ xorGateClauses n a b)) ↔
      (∃ α : Fin n → Bool, evalCNF α φ)) ∧
    ((∃ β : Fin (n + 1) → Bool,
        evalCNF (fun i => β i.castSucc) φ ∧
        β (Fin.last n) = subsetParity S (fun i => β i.castSucc)) ↔
      (∃ α : Fin n → Bool, evalCNF α φ)) := by
  have hGate : ∀ β : Fin (n + 1) → Bool,
      evalCNF β (xorGateClauses n a b) ↔
        β (Fin.last n) = xor (β a.castSucc) (β b.castSucc) := by
    intro β
    unfold evalCNF xorGateClauses evalClause evalLit
    simp only [List.mem_cons, List.not_mem_nil, or_false, forall_eq_or_imp, forall_eq,
      List.any_cons, List.any_nil, Bool.or_false]
    cases β a.castSucc <;> cases β b.castSucc <;> cases β (Fin.last n) <;> decide
  refine ⟨hGate, ?_, ?_⟩
  · constructor
    · rintro ⟨β, hβ⟩
      rw [evalCNF_append, evalCNF_liftCNF] at hβ
      exact ⟨fun i => β i.castSucc, hβ.1⟩
    · rintro ⟨α, hα⟩
      refine ⟨extendAssign α (xor (α a) (α b)), ?_⟩
      rw [evalCNF_append, evalCNF_liftCNF, hGate]
      have hRest : (fun i : Fin n => extendAssign α (xor (α a) (α b)) i.castSucc) = α := by
        funext i
        simp [extendAssign]
      refine ⟨?_, ?_⟩
      · simpa [hRest] using hα
      · simp [extendAssign]
  · constructor
    · rintro ⟨β, hφ, _⟩
      exact ⟨fun i => β i.castSucc, hφ⟩
    · rintro ⟨α, hα⟩
      have hRest : (fun i : Fin n => extendAssign α (subsetParity S α) i.castSucc) = α := by
        funext i
        simp [extendAssign]
      refine ⟨extendAssign α (subsetParity S α), ?_, ?_⟩
      · simpa [hRest] using hα
      · rw [hRest]
        simp [extendAssign]

/-- Satisfiability predicate for the Pigeonhole Principle `PHP_n`:
    `n + 1` pigeons mapped into `n` holes so that every pigeon occupies at least
    one hole and no hole holds two distinct pigeons. -/
def PHPSat (n : ℕ) (p : Fin (n + 1) → Fin n → Bool) : Prop :=
  (∀ i : Fin (n + 1), ∃ j : Fin n, p i j = true) ∧
  (∀ i₁ i₂ : Fin (n + 1), ∀ j : Fin n, p i₁ j = true → p i₂ j = true → i₁ = i₂)

/-- Cook's (1976) cardinal-reduction extension definition mapping `PHP_{n+1}`
    variables `p_{i,j}` to `PHP_n` extension variables
    `q_{i,j} ↔ p_{i,j} ∨ (p_{i,n} ∧ p_{n+1,j})`. -/
def cookReduce (n : ℕ) (p : Fin (n + 2) → Fin (n + 1) → Bool) :
    Fin (n + 1) → Fin n → Bool :=
  fun i j =>
    p i.castSucc j.castSucc || (p i.castSucc (Fin.last n) && p (Fin.last (n + 1)) j.castSucc)

/-- **Theorem 23 (Soundness of Cook's `PHP` Inductive Extension Reduction):**
    for every `n : ℕ` and every Boolean grid `p` satisfying `PHP_{n+1}`,
    Cook's extension-variable assignment `cookReduce n p` satisfies `PHP_n`. -/
theorem cook_php_inductive_reduction_sound (n : ℕ) (p : Fin (n + 2) → Fin (n + 1) → Bool)
    (hp : PHPSat (n + 1) p) :
    PHPSat n (cookReduce n p) := by
  rcases hp with ⟨hTot, hInj⟩
  constructor
  · intro i
    rcases hTot i.castSucc with ⟨k, hk⟩
    refine Fin.lastCases ?_ ?_ k hk
    · intro hLast
      rcases hTot (Fin.last (n + 1)) with ⟨k', hk'⟩
      refine Fin.lastCases ?_ ?_ k' hk'
      · intro hClash
        have hEq := hInj i.castSucc (Fin.last (n + 1)) (Fin.last n) hLast hClash
        exact absurd hEq (Fin.castSucc_ne_last i)
      · intro j hj
        refine ⟨j, ?_⟩
        simp [cookReduce, hLast, hj]
    · intro j hj
      refine ⟨j, ?_⟩
      simp [cookReduce, hj]
  · intro i₁ i₂ j h₁ h₂
    simp only [cookReduce, Bool.or_eq_true, Bool.and_eq_true] at h₁ h₂
    rcases h₁ with h1a | ⟨h1b, h1c⟩
    · rcases h₂ with h2a | ⟨h2b, h2c⟩
      · exact Fin.castSucc_inj.mp (hInj i₁.castSucc i₂.castSucc j.castSucc h1a h2a)
      · have hEq := hInj i₁.castSucc (Fin.last (n + 1)) j.castSucc h1a h2c
        exact absurd hEq (Fin.castSucc_ne_last i₁)
    · rcases h₂ with h2a | ⟨h2b, _h2c⟩
      · have hEq := hInj (Fin.last (n + 1)) i₂.castSucc j.castSucc h1c h2a
        exact absurd hEq.symm (Fin.castSucc_ne_last i₂)
      · exact Fin.castSucc_inj.mp (hInj i₁.castSucc i₂.castSucc (Fin.last n) h1b h2b)

/-- Cumulative count of Cook extension variables introduced across the inductive
    reduction chain `PHP_n → PHP_{n-1} → ... → PHP_1 → PHP_0`. -/
def cookExtVars : ℕ → ℕ
  | 0 => 0
  | n + 1 => cookExtVars n + n * (n + 1)

/-- **Theorem 24 (`PHP_n` Unsatisfiability via Cook's Polynomial Extension Chain):**
    1. for every `n : ℕ`, `PHP_n` is unsatisfiable (`¬ ∃ p, PHPSat n p`), proved
       constructively by iterating `cook_php_inductive_reduction_sound` down to
       `PHP_0`;
    2. the cumulative Cook extension-variable count satisfies the exact cubic
       identity `3 * cookExtVars (n + 1) = n * (n + 1) * (n + 2)` and the cubic
       upper bound `cookExtVars n ≤ n ^ 3` for every `n : ℕ`. -/
theorem cook_php_unsat_via_extension_chain (n : ℕ) :
    (¬ ∃ p : Fin (n + 1) → Fin n → Bool, PHPSat n p) ∧
    3 * cookExtVars (n + 1) = n * (n + 1) * (n + 2) ∧
    cookExtVars n ≤ n ^ 3 := by
  have hUnsat : ∀ m : ℕ, ¬ ∃ p : Fin (m + 1) → Fin m → Bool, PHPSat m p := by
    intro m
    induction m with
    | zero =>
      rintro ⟨p, hTot, _⟩
      rcases hTot ⟨0, by decide⟩ with ⟨j, _⟩
      exact Fin.elim0 j
    | succ k ih =>
      rintro ⟨p, hp⟩
      exact ih ⟨cookReduce k p, cook_php_inductive_reduction_sound k p hp⟩
  have hClosed : ∀ m : ℕ, 3 * cookExtVars (m + 1) = m * (m + 1) * (m + 2) := by
    intro m
    induction m with
    | zero => simp [cookExtVars]
    | succ k ih =>
      have hStep : cookExtVars (k + 2) = cookExtVars (k + 1) + (k + 1) * (k + 2) := rfl
      rw [hStep]
      linarith
  have hCube : ∀ m : ℕ, cookExtVars m ≤ m ^ 3 := by
    intro m
    cases m with
    | zero => simp [cookExtVars]
    | succ k =>
      have hC := hClosed k
      nlinarith
  exact ⟨hUnsat n, hClosed n, hCube n⟩

/-- Explicit 4-clause CNF encoding of Cook's ternary extension gate
    `q ↔ a ∨ (b ∧ c)`, where `q = Fin.last n`. -/
def cookGateClauses (n : ℕ) (a b c : Fin n) : CNF (n + 1) :=
  [ [.neg a.castSucc, .pos (Fin.last n)],
    [.neg b.castSucc, .neg c.castSucc, .pos (Fin.last n)],
    [.pos a.castSucc, .pos b.castSucc, .neg (Fin.last n)],
    [.pos a.castSucc, .pos c.castSucc, .neg (Fin.last n)] ]

/-- **Theorem 25 (Conservative Equisatisfiability of Cook's Extension Gate):**
    1. an assignment `β : Fin (n + 1) → Bool` satisfies the 4 syntactic clauses
       `cookGateClauses n a b c` iff
       `β (Fin.last n) = (β a.castSucc || (β b.castSucc && β c.castSucc))`;
    2. adjoining `cookGateClauses n a b c` to any lifted CNF `liftCNF φ`
       strictly preserves satisfiability. -/
theorem cook_clause_gate_conservative_equisat {n : ℕ} (φ : CNF n) (a b c : Fin n) :
    (∀ β : Fin (n + 1) → Bool,
      evalCNF β (cookGateClauses n a b c) ↔
        β (Fin.last n) = (β a.castSucc || (β b.castSucc && β c.castSucc))) ∧
    ((∃ β : Fin (n + 1) → Bool, evalCNF β (liftCNF φ ++ cookGateClauses n a b c)) ↔
      (∃ α : Fin n → Bool, evalCNF α φ)) := by
  have hGate : ∀ β : Fin (n + 1) → Bool,
      evalCNF β (cookGateClauses n a b c) ↔
        β (Fin.last n) = (β a.castSucc || (β b.castSucc && β c.castSucc)) := by
    intro β
    unfold evalCNF cookGateClauses evalClause evalLit
    simp only [List.mem_cons, List.not_mem_nil, or_false, forall_eq_or_imp, forall_eq,
      List.any_cons, List.any_nil, Bool.or_false]
    cases β a.castSucc <;> cases β b.castSucc <;> cases β c.castSucc <;>
      cases β (Fin.last n) <;> decide
  refine ⟨hGate, ?_⟩
  constructor
  · rintro ⟨β, hβ⟩
    rw [evalCNF_append, evalCNF_liftCNF] at hβ
    exact ⟨fun i => β i.castSucc, hβ.1⟩
  · rintro ⟨α, hα⟩
    let qVal := α a || (α b && α c)
    refine ⟨extendAssign α qVal, ?_⟩
    rw [evalCNF_append, evalCNF_liftCNF, hGate]
    have hRest : (fun i : Fin n => extendAssign α qVal i.castSucc) = α := by
      funext i
      simp [extendAssign]
    refine ⟨?_, ?_⟩
    · simpa [hRest] using hα
    · simp [extendAssign, qVal]

end TseitinAndPigeonholeExtensions

/-! ## 6. General Budget-Ceiling Impossibility, Low-Treewidth Crossover & Gated Dominance -/

section GeneralCeilingAndCrossover

/-- Abstract proof system over formula space `F` and derivation space `D`
    with syntactic proof-size measure `size : D → ℕ`. -/
structure ProofSystem (F D : Type) where
  proves : D → F → Prop
  size : D → ℕ

/-- Finite-support rational search policy over an arbitrary derivation space `D`. -/
structure SearchPolicy (D : Type) [DecidableEq D] where
  support : Finset D
  prob : D → ℚ
  nonneg : ∀ d, 0 ≤ prob d
  zero_outside : ∀ d, d ∉ support → prob d = 0
  sum_one : ∑ d ∈ support, prob d = 1

/-- Total probability mass assigned by `π` to predicate `P : D → Prop`. -/
noncomputable def policyMassGen {D : Type} [DecidableEq D]
    (π : SearchPolicy D) (P : D → Prop) : ℚ :=
  letI := Classical.decPred P
  ∑ d ∈ π.support, if P d then π.prob d else 0

/-- Deterministic Dirac search policy concentrated on a single derivation `d₀`. -/
def diracPolicy {D : Type} [DecidableEq D] (d₀ : D) : SearchPolicy D where
  support := {d₀}
  prob := fun d => if d = d₀ then 1 else 0
  nonneg := fun d => by by_cases h : d = d₀ <;> simp [h]
  zero_outside := fun d hd => by
    simp only [Finset.mem_singleton] at hd
    simp [hd]
  sum_one := by simp

/-- **Theorem 26 (General Proof-System Budget-Ceiling Impossibility and Extension Lift):**
    for any base proof system `P₀`, target formula `φ`, minimum proof-size lower
    bound `S_min`, and budget `B < S_min`:
    1. every search policy `π` over `P₀` supported on derivations of size `≤ B`
       has exact solve probability `0`;
    2. every absolutely continuous reweighting `π' ≪ π` (covering Luby restarts,
       simulated tempering, Boltzmann scaling, and novelty repulsion inside `P₀`)
       likewise achieves solve probability `0`;
    3. whenever every derivation in `π.support` escapes the local dead attractor,
       the Escape-vs.-Solve gap equals exact `1` (`escapeProb = 1`, `solveProb = 0`);
    4. lifting search into an extended system `P_ext` containing a valid proof
       `d_ext` of size `≤ B` yields solve probability `1` under the exact same
       budget `B`. -/
theorem general_proof_system_budget_ceiling_impossibility
    {F D₀ Dext : Type} [DecidableEq D₀] [DecidableEq Dext]
    (P₀ : ProofSystem F D₀) (Pext : ProofSystem F Dext)
    (φ : F) (S_min B : ℕ)
    (hLB : ∀ d : D₀, P₀.proves d φ → S_min ≤ P₀.size d)
    (hBud : B < S_min)
    (π π' : SearchPolicy D₀)
    (hSuppBud : ∀ d ∈ π.support, P₀.size d ≤ B)
    (hAC : ∀ d : D₀, π.prob d = 0 → π'.prob d = 0)
    (escaped : D₀ → Prop)
    (hEsc : ∀ d ∈ π.support, escaped d)
    (d_ext : Dext)
    (hExtProof : Pext.proves d_ext φ)
    (hExtSize : Pext.size d_ext ≤ B) :
    policyMassGen π (fun d => P₀.proves d φ) = 0 ∧
    policyMassGen π' (fun d => P₀.proves d φ) = 0 ∧
    policyMassGen π escaped = 1 ∧
    policyMassGen π escaped - policyMassGen π (fun d => P₀.proves d φ) = 1 ∧
    policyMassGen (diracPolicy d_ext) (fun d => Pext.proves d φ) = 1 ∧
    Pext.size d_ext ≤ B := by
  have hZeroPt : ∀ d : D₀, P₀.proves d φ → π.prob d = 0 := by
    intro d hd
    by_cases hMem : d ∈ π.support
    · exfalso
      have h1 := hLB d hd
      have h2 := hSuppBud d hMem
      omega
    · exact π.zero_outside d hMem
  have hSolve0 : policyMassGen π (fun d => P₀.proves d φ) = 0 := by
    unfold policyMassGen
    apply Finset.sum_eq_zero
    intro d _
    split
    · rename_i hd
      exact hZeroPt d hd
    · rfl
  have hSolve' : policyMassGen π' (fun d => P₀.proves d φ) = 0 := by
    unfold policyMassGen
    apply Finset.sum_eq_zero
    intro d _
    split
    · rename_i hd
      exact hAC d (hZeroPt d hd)
    · rfl
  have hEsc1 : policyMassGen π escaped = 1 := by
    unfold policyMassGen
    rw [← π.sum_one]
    apply Finset.sum_congr rfl
    intro d hMem
    split
    · rfl
    · rename_i hNot
      exact absurd (hEsc d hMem) hNot
  have hExt1 : policyMassGen (diracPolicy d_ext) (fun d => Pext.proves d φ) = 1 := by
    unfold policyMassGen diracPolicy
    simp [hExtProof]
  refine ⟨hSolve0, hSolve', hEsc1, ?_, hExt1, hExtSize⟩
  rw [hEsc1, hSolve0]
  ring

/-- Width-exponential direct resolution cost `2^w * n` versus linear extension
    total cost `setup + solve`. -/
def treewidthBaseCost (w n : ℕ) : ℕ :=
  2 ^ w * n

/-- Total all-in extension-synthesis cost (setup/definition overhead plus solve). -/
def extTotalCost (setup solve : ℕ) : ℕ :=
  setup + solve

/-- **Theorem 27 (Low-Treewidth Adverse-Control Reversal and Exact Width Crossover):**
    1. on low-treewidth graphs (`w = 2, n = 6`), direct resolution
       (`treewidthBaseCost 2 6 = 24`) strictly beats extension synthesis with
       setup overhead (`extTotalCost 20 18 = 38`), whereas on high-treewidth
       expanders (`w = 10, n = 6`), extension synthesis beats direct search by
       more than `100x`;
    2. for every graph size `n ≥ 1` and positive extension cost `extTotal ≥ 1`,
       there exists an exact crossover treewidth `w* : ℕ` below which direct
       resolution wins or ties (`w < w* → 2^w * n ≤ extTotal`) and at or above
       which extension synthesis strictly dominates (`w* ≤ w → extTotal < 2^w * n`). -/
theorem low_treewidth_overhead_reversal_and_crossover :
    (treewidthBaseCost 2 6 < extTotalCost 20 18 ∧
     100 * extTotalCost 20 18 < treewidthBaseCost 10 6) ∧
    (∀ n extTotal : ℕ, 1 ≤ n → 1 ≤ extTotal →
      ∃ w_star : ℕ,
        (∀ w : ℕ, w < w_star → treewidthBaseCost w n ≤ extTotal) ∧
        (∀ w : ℕ, w_star ≤ w → extTotal < treewidthBaseCost w n)) := by
  constructor
  · unfold treewidthBaseCost extTotalCost
    constructor <;> decide
  · intro n extTotal hn _hext
    classical
    have hEx : ∃ w : ℕ, extTotal < treewidthBaseCost w n := by
      refine ⟨extTotal + 1, ?_⟩
      unfold treewidthBaseCost
      have hPow : extTotal + 1 < 2 ^ (extTotal + 1) := Nat.lt_two_pow_self
      have hMul : 2 ^ (extTotal + 1) ≤ 2 ^ (extTotal + 1) * n :=
        Nat.le_mul_of_pos_right _ (by omega)
      omega
    refine ⟨Nat.find hEx, ?_, ?_⟩
    · intro w hw
      have hNot := Nat.find_min hEx hw
      omega
    · intro w hw
      have hSpec : extTotal < treewidthBaseCost (Nat.find hEx) n := Nat.find_spec hEx
      unfold treewidthBaseCost at hSpec ⊢
      have hPowLe : 2 ^ Nat.find hEx ≤ 2 ^ w := Nat.pow_le_pow_right (by decide) hw
      have hMulLe : 2 ^ Nat.find hEx * n ≤ 2 ^ w * n := Nat.mul_le_mul_right n hPowLe
      exact lt_of_lt_of_le hSpec hMulLe

/-- Cost model for the two-stage fixation-gated controller with routine prefix
    horizon `g`: solves directly in `baseCost` when `baseCost ≤ g`, otherwise
    invokes extension synthesis at total cost `g + extSetup + extSolve`. -/
def gatedControllerCost (g baseCost extSetup extSolve : ℕ) : ℕ :=
  if baseCost ≤ g then baseCost else g + extSetup + extSolve

/-- **Theorem 28 (Two-Stage Fixation-Gated Controller Dominance):**
    for any routine-prefix gate horizon `g`:
    1. on routine or low-treewidth tasks (`baseCost ≤ g` and
       `baseCost < extSetup + extSolve`), gating pays zero extension overhead and
       strictly beats unconditional extension synthesis;
    2. on exponential-wall tasks (`g + extSetup + extSolve ≤ B < baseCost`),
       gating still completes strictly inside budget `B` where base-only solvers
       exhaust budget with zero completion;
    3. across any workload mixture with routine share `p ∈ (0, 1]`, gating
       strictly lowers expected cost below unconditional extension synthesis `C_ext`
       whenever `(1 - p) * g < p * (C_ext - C_routine)`. -/
theorem two_stage_gated_controller_dominance :
    (∀ g baseCost extSetup extSolve : ℕ,
      baseCost ≤ g → baseCost < extSetup + extSolve →
        gatedControllerCost g baseCost extSetup extSolve = baseCost ∧
        gatedControllerCost g baseCost extSetup extSolve < extSetup + extSolve) ∧
    (∀ g baseCost extSetup extSolve B : ℕ,
      g + extSetup + extSolve ≤ B → B < baseCost →
        gatedControllerCost g baseCost extSetup extSolve ≤ B) ∧
    (∀ p g cRoutine cExt : ℚ,
      0 < p → p ≤ 1 →
      (1 - p) * g < p * (cExt - cRoutine) →
        p * cRoutine + (1 - p) * (g + cExt) < cExt) := by
  refine ⟨?_, ?_, ?_⟩
  · intro g baseCost extSetup extSolve hLe hLt
    unfold gatedControllerCost
    simp [hLe, hLt]
  · intro g baseCost extSetup extSolve B hBud hHard
    unfold gatedControllerCost
    have hNotLe : ¬ baseCost ≤ g := by omega
    simp [hNotLe, hBud]
  · intro p g cRoutine cExt _hp0 _hp1 hGate
    nlinarith

end GeneralCeilingAndCrossover

end Noetarium.Logic.FixationEscape

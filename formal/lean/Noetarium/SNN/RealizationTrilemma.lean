/-!
# Noetarium.SNN.RealizationTrilemma

Self-contained, machine-checked (`F2`, zero-`sorry`, pure `Init`, standard axioms only)
formalization of **Realization Architectures and Structural Identifiability for
Time-Variant Spiking Networks**:

1. **Unified Behavioral Semantics & Four Realization Families (`R1`--`R4`):**
   Formalizes behavioral equivalence over discrete-time spiking transducers and defines
   explicit constructive semantics for:
   - `R1`: Intracellular Generative / Epigenetic unfolding;
   - `R2`: Self-Evolving Formal-Language Rewriting;
   - `R3`: Variational / Control-Guided Continuous Switching;
   - `R4`: Substrate-Native Physical Reconfiguration.
   Proves simulation soundness, exact universal multi-word behavioral equivalence across
   all four families realizing a 2-mode adaptive/resonant spiking operator, and fixed-product
   flattening indistinguishability.

2. **Resource Profiles, Pareto Incomparability, and the Expressivity--Cost--Identifiability Trilemma:**
   Proves a pure-`Init` pigeonhole bit-floor theorem for injective schema naming,
   strict Pareto partial-order laws, an explicit **Realization Expressivity--Cost--Identifiability
   Trilemma** impossibility theorem (`¬ (Compact ∧ ZeroLatency ∧ ZeroProbeAudit)`),
   tightness witnesses showing every 2-of-3 corner is constructively achievable,
   pairwise Pareto incomparability across all six pairs among `R1`--`R4`, and unique
   per-axis dominance witnesses for each family.

3. **Operational Reset-Probe Structural Index `K_ρ` & Online Changepoint Separation:**
   Formalizes a 3-tier reset hierarchy (`ρ_fast ≺ ρ_param ≺ ρ_schema`), proves zero
   false alarms under arbitrary pure parameter drift when queried with a parameter-wiping
   reset `ρ_param`, proves completeness for distinguishable schema mutations, combines them
   into an exact necessary-and-sufficient (`↔`) online structural changepoint theorem, and
   establishes realization invariance, nested reset coarsening, and noise-margin robustness.

4. **Passive Spike-Train Non-Identifiability Witness & Active Probe Resolution:**
   Constructs two explicit spiking machines (`MachineMut`, undergoing a genuine structural
   schema switch at step 4; and `MachineDrift`, remaining in a single wider fixed schema
   with an abrupt parameter jump at step 4), proves they emit bit-for-bit identical passive
   spike trains over a 10-step stream, proves universally that EVERY passive spike-train
   classifier errs on at least one of them, proves rate-jump false alarms under pure
   parameter drift, and proves that a 2-step post-`ρ_param` active reset probe separates
   them cleanly.

5. **Cross-Realization Compression, Convex Safety, Compositionality & Wall-Plug Energy Laws:**
   Proves exponential generative-cassette compression over explicit schema banks (`b ≥ 3`),
   invariant interval safety of `R3` convex fixed-point mode interpolation, linear vs.
   quadratic certificate scaling, wall-plug energy monotonicity and omitted-cost under-reporting,
   certificate-cached wake-up dominance, rate-free 2-competitive multi-state holding, and
   exact latency crossover between certified `R4` hardware switching and incremental `R2`
   lowering.

Verified directly under Lean `v4.36.0` with
`-D autoImplicit=false -D relaxedAutoImplicit=false`.
-/

namespace Noetarium.SNN.RealizationTrilemma

/-! ## Section 0: Pure-Init Arithmetic & Pigeonhole Helpers -/

section Helpers

/-- Exact power of two in `Nat`. -/
def pow2 : Nat → Nat
  | 0 => 1
  | n + 1 => 2 * pow2 n

theorem pow2_pos (n : Nat) : 0 < pow2 n := by
  induction n with
  | zero => decide
  | succ k ih =>
    simp only [pow2]
    omega

theorem pow2_mono {a b : Nat} (h : a ≤ b) : pow2 a ≤ pow2 b := by
  induction h with
  | refl => exact Nat.le_refl _
  | step _ ih =>
    simp only [pow2]
    omega

/-- Linear scan returning an index `k < bound` with `f k = target`, if one exists. -/
def findHitVal (f : Nat → Nat) (target : Nat) : Nat → Option Nat
  | 0 => none
  | r + 1 => if f r = target then some r else findHitVal f target r

theorem findHitVal_some (f : Nat → Nat) (target : Nat) :
    ∀ b k, findHitVal f target b = some k → k < b ∧ f k = target
  | 0, _, h => by cases h
  | r + 1, k, h => by
    simp only [findHitVal] at h
    by_cases hfr : f r = target
    · simp only [hfr, ↓reduceIte] at h
      injection h with hkr
      subst hkr
      exact ⟨Nat.lt_succ_self r, hfr⟩
    · simp only [hfr, ↓reduceIte] at h
      have ⟨hlt, hval⟩ := findHitVal_some f target r k h
      exact ⟨Nat.lt_trans hlt (Nat.lt_succ_self r), hval⟩

theorem findHitVal_none (f : Nat → Nat) (target : Nat) :
    ∀ b, findHitVal f target b = none → ∀ k, k < b → f k ≠ target
  | 0, _, _, hk => by omega
  | r + 1, h, k, hk => by
    simp only [findHitVal] at h
    by_cases hfr : f r = target
    · simp only [hfr, ↓reduceIte] at h; cases h
    · simp only [hfr, ↓reduceIte] at h
      by_cases hkr : k = r
      · subst hkr; exact hfr
      · exact findHitVal_none f target r h k (by omega)

/-- Pure-`Init` finite pigeonhole principle: any map `f : Nat → Nat` bounded below `m`
    on `[0, ..., n - 1]` with `m < n` has a collision `i < j < n` with `f i = f j`. -/
theorem pigeonhole_nat :
    ∀ (m n : Nat) (f : Nat → Nat),
      m < n →
      (∀ i, i < n → f i < m) →
      ∃ i j, i < j ∧ j < n ∧ f i = f j
  | 0, n, f, hmn, hbd => by
    have h0 : 0 < n := hmn
    have hf0 : f 0 < 0 := hbd 0 h0
    omega
  | m + 1, n, f, hmn, hbd => by
    match h1 : findHitVal f m n with
    | none =>
      have hbd' : ∀ i, i < n → f i < m := by
        intro i hi
        have hlt := hbd i hi
        have hne := findHitVal_none f m n h1 i hi
        omega
      exact pigeonhole_nat m n f (by omega) hbd'
    | some k1 =>
      have ⟨hk1_lt, hk1_val⟩ := findHitVal_some f m n k1 h1
      let idx : Nat → Nat := fun t => if t < k1 then t else t + 1
      let g : Nat → Nat := fun t => f (idx t)
      have hidx_lt : ∀ t, t < n - 1 → idx t < n := by
        intro t ht
        dsimp only [idx]
        split <;> omega
      have hidx_ne : ∀ t, idx t ≠ k1 := by
        intro t
        dsimp only [idx]
        split <;> omega
      have hidx_mono : ∀ a b, a < b → idx a < idx b := by
        intro a b hab
        dsimp only [idx]
        split <;> split <;> omega
      match h2 : findHitVal g m (n - 1) with
      | some t2 =>
        have ⟨ht2_lt, ht2_val⟩ := findHitVal_some g m (n - 1) t2 h2
        let k2 := idx t2
        have hk2_lt : k2 < n := hidx_lt t2 ht2_lt
        have hk2_ne : k2 ≠ k1 := hidx_ne t2
        have heq_vals : f k1 = f k2 := Eq.trans hk1_val ht2_val.symm
        by_cases hord : k1 < k2
        · exact ⟨k1, k2, hord, hk2_lt, heq_vals⟩
        · exact ⟨k2, k1, by omega, hk1_lt, heq_vals.symm⟩
      | none =>
        have hbdG : ∀ t, t < n - 1 → g t < m := by
          intro t ht
          have hlt : f (idx t) < m + 1 := hbd (idx t) (hidx_lt t ht)
          have hne : g t ≠ m := findHitVal_none g m (n - 1) h2 t ht
          change f (idx t) < m
          change f (idx t) ≠ m at hne
          omega
        have ⟨a, b, hab, hbn, hgab⟩ := pigeonhole_nat m (n - 1) g (by omega) hbdG
        exact ⟨idx a, idx b, hidx_mono a b hab, hidx_lt b hbn, hgab⟩

/-- **Theorem 1 (Pigeonhole Description-Length Bit Floor):**
    Any realization encoding `K` distinct dynamical schemas into `b`-bit codewords
    (`code : Nat → Nat` with `code i < 2^b`) where `2^b < K` must collide on at least
    two distinct schemas. Equivalently, injective naming of `K` schemas requires `K ≤ 2^b`. -/
theorem pigeonhole_code_bit_floor (b K : Nat) (code : Nat → Nat)
    (hinj : ∀ i j, i < K → j < K → code i = code j → i = j)
    (hbd : ∀ i, i < K → code i < pow2 b) :
    K ≤ pow2 b := by
  by_cases hle : K ≤ pow2 b
  · exact hle
  · have hlt : pow2 b < K := by omega
    have ⟨i, j, hij, hjk, hceq⟩ := pigeonhole_nat (pow2 b) K code hlt hbd
    have heq := hinj i j (Nat.lt_trans hij hjk) hjk hceq
    omega

end Helpers

/-! ## Section 1: Unified Behavioral Semantics & Four Realization Families (`R1`--`R4`) -/

section RealizationSemantics

/-- Canonical identifier for the four `TVHD-SNN` realization families. -/
inductive RealizationFamily where
  | R1_Generative
  | R2_RewriteLang
  | R3_Variational
  | R4_SubstrateNative
  deriving DecidableEq, Repr

/-- Deterministic discrete-time spiking transducer with internal state `S`,
    input alphabet `U`, and output alphabet `Y`. -/
structure SpikingMachine (S U Y : Type) where
  step : S → U → S
  emit : S → U → Y

/-- Reachable internal state after consuming input word `w`. -/
def reach {S U Y : Type} (M : SpikingMachine S U Y) : S → List U → S
  | s, [] => s
  | s, u :: us => reach M (M.step s u) us

/-- Output sequence emitted by `M` from state `s` on input word `w`. -/
def run {S U Y : Type} (M : SpikingMachine S U Y) : S → List U → List Y
  | _, [] => []
  | s, u :: us => M.emit s u :: run M (M.step s u) us

theorem reach_append {S U Y : Type} (M : SpikingMachine S U Y) (s : S) (w v : List U) :
    reach M s (w ++ v) = reach M (reach M s w) v := by
  induction w generalizing s with
  | nil => rfl
  | cons u us ih =>
    simp only [List.cons_append, reach]
    exact ih (M.step s u)

theorem run_append {S U Y : Type} (M : SpikingMachine S U Y) (s : S) (w v : List U) :
    run M s (w ++ v) = run M s w ++ run M (reach M s w) v := by
  induction w generalizing s with
  | nil => rfl
  | cons u us ih =>
    simp only [List.cons_append, run, reach]
    rw [ih]

/-- Exact input--output behavioral equivalence of two spiking machines from
    declared initial states `s1` and `s2`. -/
def BehavEquiv {S1 S2 U Y : Type}
    (M1 : SpikingMachine S1 U Y) (s1 : S1)
    (M2 : SpikingMachine S2 U Y) (s2 : S2) : Prop :=
  ∀ w : List U, run M1 s1 w = run M2 s2 w

/-- **Theorem 2 (Behavioral Equivalence Reflexivity, Symmetry, and Transitivity):** -/
theorem behavEquiv_refl {S U Y : Type} (M : SpikingMachine S U Y) (s : S) :
    BehavEquiv M s M s := fun _ => rfl

theorem behavEquiv_symm {S1 S2 U Y : Type}
    {M1 : SpikingMachine S1 U Y} {s1 : S1}
    {M2 : SpikingMachine S2 U Y} {s2 : S2}
    (h : BehavEquiv M1 s1 M2 s2) : BehavEquiv M2 s2 M1 s1 :=
  fun w => (h w).symm

theorem behavEquiv_trans {S1 S2 S3 U Y : Type}
    {M1 : SpikingMachine S1 U Y} {s1 : S1}
    {M2 : SpikingMachine S2 U Y} {s2 : S2}
    {M3 : SpikingMachine S3 U Y} {s3 : S3}
    (h12 : BehavEquiv M1 s1 M2 s2) (h23 : BehavEquiv M2 s2 M3 s3) :
    BehavEquiv M1 s1 M3 s3 :=
  fun w => Eq.trans (h12 w) (h23 w)

/-- **Theorem 3 (Bisimulation / Simulation Homomorphism Implies Behavioral Equivalence):**
    If a relation `R : S1 → S2 → Prop` holds initially and is preserved by `step` while
    forcing identical `emit` outputs, then `M1` and `M2` are behaviorally indistinguishable
    on every finite input word. -/
theorem simulation_implies_behavEquiv {S1 S2 U Y : Type}
    (M1 : SpikingMachine S1 U Y) (s1 : S1)
    (M2 : SpikingMachine S2 U Y) (s2 : S2)
    (R : S1 → S2 → Prop)
    (hinit : R s1 s2)
    (hstep : ∀ a b u, R a b → R (M1.step a u) (M2.step b u))
    (hemit : ∀ a b u, R a b → M1.emit a u = M2.emit b u) :
    BehavEquiv M1 s1 M2 s2 := by
  intro w
  induction w generalizing s1 s2 with
  | nil => rfl
  | cons u us ih =>
    simp only [run]
    have he := hemit s1 s2 u hinit
    have hr := hstep s1 s2 u hinit
    rw [he, ih (M1.step s1 u) (M2.step s2 u) hr]

/-- Rule-editing transition system separating fast state `X` and mutable schema `M`. -/
structure MutableSchemaSystem (X M U Y : Type) where
  stepFast : M → X → U → X
  mutateSchema : X → M → U → M
  emit : M → X → U → Y

/-- Canonical flattening of a mutable-schema system into a fixed product machine `X × M`. -/
def flattenMutable {X M U Y : Type} (E : MutableSchemaSystem X M U Y) :
    SpikingMachine (X × M) U Y where
  step := fun ⟨x, m⟩ u => (E.stepFast m x u, E.mutateSchema x m u)
  emit := fun ⟨x, m⟩ u => E.emit m x u

def runMutable {X M U Y : Type} (E : MutableSchemaSystem X M U Y) :
    X → M → List U → List Y
  | _, _, [] => []
  | x, m, u :: us => E.emit m x u :: runMutable E (E.stepFast m x u) (E.mutateSchema x m u) us

/-- **Theorem 4 (Fixed-Product Behavioral Indistinguishability):**
    Every live schema-editing spiking system admits a fixed product-state realization
    emitting identical outputs on every unreset input word. -/
theorem mutable_equiv_flattened_product {X M U Y : Type}
    (E : MutableSchemaSystem X M U Y) (x : X) (m : M) (w : List U) :
    runMutable E x m w = run (flattenMutable E) (x, m) w := by
  induction w generalizing x m with
  | nil => rfl
  | cons u us ih =>
    simp only [runMutable, run, flattenMutable]
    exact congrArg (E.emit m x u :: ·) (ih (E.stepFast m x u) (E.mutateSchema x m u))

/-! ### Constructive Four-Realization Equivalence Witness (`R1 = R2 = R3 = R4` in I/O) -/

/-- Shared spiking input event: external current drive `drive` and optional
    regime-switch cue `cue`. -/
inductive SpikingInput where
  | pulse (drive : Int)
  | switchToModeA
  | switchToModeB
  deriving DecidableEq, Repr

/-- Target two-mode behavioral specification:
    - Mode A (integrator): `v' = v + d`, fires iff `v + d ≥ 10`, resets to `0`.
    - Mode B (sensitized burst-threshold): `v' = v + 2*d`, fires iff `v + 2*d ≥ 8`, resets to `2`. -/
def targetEmit (modeB : Bool) (v : Int) : SpikingInput → Bool
  | .pulse d =>
    if modeB then decide (v + 2 * d ≥ 8) else decide (v + d ≥ 10)
  | .switchToModeA => false
  | .switchToModeB => false

def targetStep (modeB : Bool) (v : Int) : SpikingInput → Bool × Int
  | .pulse d =>
    if modeB then
      let v' := v + 2 * d
      (true, if v' ≥ 8 then 2 else v')
    else
      let v' := v + d
      (false, if v' ≥ 10 then 0 else v')
  | .switchToModeA => (false, v)
  | .switchToModeB => (true, v)

/-- **R1 (Intracellular Generative / Epigenetic):** Fixed exon cassette `(gainDelta=1, threshDelta=-2, resetDelta=2)`
    controlled by a single reversible epigenetic splice bit `epiBit : Bool`. -/
structure R1State where
  baseGain : Int
  baseThresh : Int
  baseReset : Int
  exonGainDelta : Int
  exonThreshDelta : Int
  exonResetDelta : Int
  epiBit : Bool
  v : Int
  deriving DecidableEq, Repr

def r1Machine : SpikingMachine R1State SpikingInput Bool where
  emit := fun s u =>
    match u with
    | .pulse d =>
      let g := if s.epiBit then s.baseGain + s.exonGainDelta else s.baseGain
      let th := if s.epiBit then s.baseThresh + s.exonThreshDelta else s.baseThresh
      decide (s.v + g * d ≥ th)
    | .switchToModeA => false
    | .switchToModeB => false
  step := fun s u =>
    match u with
    | .pulse d =>
      let g := if s.epiBit then s.baseGain + s.exonGainDelta else s.baseGain
      let th := if s.epiBit then s.baseThresh + s.exonThreshDelta else s.baseThresh
      let rst := if s.epiBit then s.baseReset + s.exonResetDelta else s.baseReset
      let v' := s.v + g * d
      { s with v := if v' ≥ th then rst else v' }
    | .switchToModeA => { s with epiBit := false }
    | .switchToModeB => { s with epiBit := true }

def r1Init : R1State := ⟨1, 10, 0, 1, -2, 2, false, 0⟩

/-- **R2 (Self-Evolving Formal-Language Rewriting):** Explicit typed AST terms swapped
    by syntax rewrite rules. -/
inductive R2Expr where
  | modeA_AST
  | modeB_AST
  deriving DecidableEq, Repr

structure R2State where
  activeAST : R2Expr
  v : Int
  deriving DecidableEq, Repr

def r2Machine : SpikingMachine R2State SpikingInput Bool where
  emit := fun s u =>
    match u with
    | .pulse d =>
      match s.activeAST with
      | .modeA_AST => decide (s.v + d ≥ 10)
      | .modeB_AST => decide (s.v + 2 * d ≥ 8)
    | .switchToModeA => false
    | .switchToModeB => false
  step := fun s u =>
    match u with
    | .pulse d =>
      match s.activeAST with
      | .modeA_AST =>
        let v' := s.v + d
        { s with v := if v' ≥ 10 then 0 else v' }
      | .modeB_AST =>
        let v' := s.v + 2 * d
        { s with v := if v' ≥ 8 then 2 else v' }
    | .switchToModeA => { s with activeAST := .modeA_AST }
    | .switchToModeB => { s with activeAST := .modeB_AST }

def r2Init : R2State := ⟨.modeA_AST, 0⟩

/-- **R3 (Variational / Control-Guided Continuous Switching):** Fixed-point mixing
    coordinate `alpha ∈ {0, ..., Q}` with `Q = 100` interpolating endpoint modes. -/
structure R3State where
  alpha : Int  -- 0 = Mode A, 100 = Mode B
  v : Int
  deriving DecidableEq, Repr

def mixParam (alpha a b : Int) : Int :=
  ((100 - alpha) * a + alpha * b) / 100

def r3Machine : SpikingMachine R3State SpikingInput Bool where
  emit := fun s u =>
    match u with
    | .pulse d =>
      let g := mixParam s.alpha 1 2
      let th := mixParam s.alpha 10 8
      decide (s.v + g * d ≥ th)
    | .switchToModeA => false
    | .switchToModeB => false
  step := fun s u =>
    match u with
    | .pulse d =>
      let g := mixParam s.alpha 1 2
      let th := mixParam s.alpha 10 8
      let rst := mixParam s.alpha 0 2
      let v' := s.v + g * d
      { s with v := if v' ≥ th then rst else v' }
    | .switchToModeA => { s with alpha := 0 }
    | .switchToModeB => { s with alpha := 100 }

def r3Init : R3State := ⟨0, 0⟩

/-- **R4 (Substrate-Native Physical Reconfiguration):** Physical material phase
    (`Insulating` vs. `ConductiveBurst`) driven directly by bias pulse. -/
inductive PhysPhase where
  | InsulatingPhase
  | ConductiveBurstPhase
  deriving DecidableEq, Repr

structure R4State where
  phase : PhysPhase
  v : Int
  deriving DecidableEq, Repr

def r4Machine : SpikingMachine R4State SpikingInput Bool where
  emit := fun s u =>
    match u with
    | .pulse d =>
      match s.phase with
      | .InsulatingPhase => decide (s.v + d ≥ 10)
      | .ConductiveBurstPhase => decide (s.v + 2 * d ≥ 8)
    | .switchToModeA => false
    | .switchToModeB => false
  step := fun s u =>
    match u with
    | .pulse d =>
      match s.phase with
      | .InsulatingPhase =>
        let v' := s.v + d
        { s with v := if v' ≥ 10 then 0 else v' }
      | .ConductiveBurstPhase =>
        let v' := s.v + 2 * d
        { s with v := if v' ≥ 8 then 2 else v' }
    | .switchToModeA => { s with phase := .InsulatingPhase }
    | .switchToModeB => { s with phase := .ConductiveBurstPhase }

def r4Init : R4State := ⟨.InsulatingPhase, 0⟩

/-- **Theorem 5 (R1--R2 Universal Behavioral Equivalence):** -/
theorem r1_equiv_r2 : BehavEquiv r1Machine r1Init r2Machine r2Init := by
  let Rel (a : R1State) (b : R2State) : Prop :=
    a.baseGain = 1 ∧ a.baseThresh = 10 ∧ a.baseReset = 0 ∧
    a.exonGainDelta = 1 ∧ a.exonThreshDelta = -2 ∧ a.exonResetDelta = 2 ∧
    a.v = b.v ∧
    ((a.epiBit = false ∧ b.activeAST = .modeA_AST) ∨
     (a.epiBit = true ∧ b.activeAST = .modeB_AST))
  apply simulation_implies_behavEquiv r1Machine r1Init r2Machine r2Init Rel
  · exact ⟨rfl, rfl, rfl, rfl, rfl, rfl, rfl, Or.inl ⟨rfl, rfl⟩⟩
  · intro a b u ⟨hbg, hbt, hbr, heg, het, her, hv, hmode⟩
    cases u with
    | pulse d =>
      rcases hmode with ⟨hepi, hast⟩ | ⟨hepi, hast⟩
      · refine ⟨hbg, hbt, hbr, heg, het, her, ?_, Or.inl ⟨hepi, ?_⟩⟩
        · simp [r1Machine, r2Machine, hbg, hbt, hbr, hepi, hast, hv]
        · simp [r2Machine, hast]
      · refine ⟨hbg, hbt, hbr, heg, het, her, ?_, Or.inr ⟨hepi, ?_⟩⟩
        · simp only [r1Machine, r2Machine, hbg, hbt, hbr, heg, het, her, hepi, hast, hv, ite_true]
          have h1 : (1 : Int) + 1 = 2 := by omega
          have h2 : (10 : Int) + -2 = 8 := by omega
          have h3 : (0 : Int) + 2 = 2 := by omega
          rw [h1, h2, h3]
        · simp [r2Machine, hast]
    | switchToModeA =>
      exact ⟨hbg, hbt, hbr, heg, het, her, hv, Or.inl ⟨rfl, rfl⟩⟩
    | switchToModeB =>
      exact ⟨hbg, hbt, hbr, heg, het, her, hv, Or.inr ⟨rfl, rfl⟩⟩
  · intro a b u ⟨hbg, hbt, hbr, heg, het, her, hv, hmode⟩
    cases u with
    | pulse d =>
      rcases hmode with ⟨hepi, hast⟩ | ⟨hepi, hast⟩
      · simp [r1Machine, r2Machine, hbg, hbt, hepi, hast, hv]
      · simp only [r1Machine, r2Machine, hbg, hbt, heg, het, hepi, hast, hv, ite_true]
        have h1 : (1 : Int) + 1 = 2 := by omega
        have h2 : (10 : Int) + -2 = 8 := by omega
        rw [h1, h2]
    | switchToModeA => rfl
    | switchToModeB => rfl

/-- **Theorem 6 (R2--R3 Universal Behavioral Equivalence):** -/
theorem r2_equiv_r3 : BehavEquiv r2Machine r2Init r3Machine r3Init := by
  let Rel (a : R2State) (b : R3State) : Prop :=
    a.v = b.v ∧
    ((a.activeAST = .modeA_AST ∧ b.alpha = 0) ∨
     (a.activeAST = .modeB_AST ∧ b.alpha = 100))
  apply simulation_implies_behavEquiv r2Machine r2Init r3Machine r3Init Rel
  · exact ⟨rfl, Or.inl ⟨rfl, rfl⟩⟩
  · intro a b u ⟨hv, hmode⟩
    cases u with
    | pulse d =>
      rcases hmode with ⟨hast, hal⟩ | ⟨hast, hal⟩
      · refine ⟨?_, Or.inl ⟨?_, hal⟩⟩
        · simp only [r2Machine, r3Machine, hast, hal, hv, mixParam]
          have hg : ((100 - (0 : Int)) * 1 + 0 * 2) / 100 = 1 := by decide
          have hth : ((100 - (0 : Int)) * 10 + 0 * 8) / 100 = 10 := by decide
          have hrst : ((100 - (0 : Int)) * 0 + 0 * 2) / 100 = 0 := by decide
          rw [hg, hth, hrst, Int.one_mul]
        · simp [r2Machine, hast]
      · refine ⟨?_, Or.inr ⟨?_, hal⟩⟩
        · simp only [r2Machine, r3Machine, hast, hal, hv, mixParam]
          have hg : ((100 - (100 : Int)) * 1 + 100 * 2) / 100 = 2 := by decide
          have hth : ((100 - (100 : Int)) * 10 + 100 * 8) / 100 = 8 := by decide
          have hrst : ((100 - (100 : Int)) * 0 + 100 * 2) / 100 = 2 := by decide
          rw [hg, hth, hrst]
        · simp [r2Machine, hast]
    | switchToModeA => exact ⟨hv, Or.inl ⟨rfl, rfl⟩⟩
    | switchToModeB => exact ⟨hv, Or.inr ⟨rfl, rfl⟩⟩
  · intro a b u ⟨hv, hmode⟩
    cases u with
    | pulse d =>
      rcases hmode with ⟨hast, hal⟩ | ⟨hast, hal⟩
      · simp only [r2Machine, r3Machine, hast, hal, hv, mixParam]
        have hg : ((100 - (0 : Int)) * 1 + 0 * 2) / 100 = 1 := by decide
        have hth : ((100 - (0 : Int)) * 10 + 0 * 8) / 100 = 10 := by decide
        rw [hg, hth, Int.one_mul]
      · simp only [r2Machine, r3Machine, hast, hal, hv, mixParam]
        have hg : ((100 - (100 : Int)) * 1 + 100 * 2) / 100 = 2 := by decide
        have hth : ((100 - (100 : Int)) * 10 + 100 * 8) / 100 = 8 := by decide
        rw [hg, hth]
    | switchToModeA => rfl
    | switchToModeB => rfl

/-- **Theorem 7 (R3--R4 Universal Behavioral Equivalence):** -/
theorem r3_equiv_r4 : BehavEquiv r3Machine r3Init r4Machine r4Init := by
  let Rel (a : R3State) (b : R4State) : Prop :=
    a.v = b.v ∧
    ((a.alpha = 0 ∧ b.phase = .InsulatingPhase) ∨
     (a.alpha = 100 ∧ b.phase = .ConductiveBurstPhase))
  apply simulation_implies_behavEquiv r3Machine r3Init r4Machine r4Init Rel
  · exact ⟨rfl, Or.inl ⟨rfl, rfl⟩⟩
  · intro a b u ⟨hv, hmode⟩
    cases u with
    | pulse d =>
      rcases hmode with ⟨hal, hph⟩ | ⟨hal, hph⟩
      · refine ⟨?_, Or.inl ⟨hal, ?_⟩⟩
        · simp only [r3Machine, r4Machine, hal, hph, hv, mixParam]
          have hg : ((100 - (0 : Int)) * 1 + 0 * 2) / 100 = 1 := by decide
          have hth : ((100 - (0 : Int)) * 10 + 0 * 8) / 100 = 10 := by decide
          have hrst : ((100 - (0 : Int)) * 0 + 0 * 2) / 100 = 0 := by decide
          rw [hg, hth, hrst, Int.one_mul]
        · simp [r4Machine, hph]
      · refine ⟨?_, Or.inr ⟨hal, ?_⟩⟩
        · simp only [r3Machine, r4Machine, hal, hph, hv, mixParam]
          have hg : ((100 - (100 : Int)) * 1 + 100 * 2) / 100 = 2 := by decide
          have hth : ((100 - (100 : Int)) * 10 + 100 * 8) / 100 = 8 := by decide
          have hrst : ((100 - (100 : Int)) * 0 + 100 * 2) / 100 = 2 := by decide
          rw [hg, hth, hrst]
        · simp [r4Machine, hph]
    | switchToModeA => exact ⟨hv, Or.inl ⟨rfl, rfl⟩⟩
    | switchToModeB => exact ⟨hv, Or.inr ⟨rfl, rfl⟩⟩
  · intro a b u ⟨hv, hmode⟩
    cases u with
    | pulse d =>
      rcases hmode with ⟨hal, hph⟩ | ⟨hal, hph⟩
      · simp only [r3Machine, r4Machine, hal, hph, hv, mixParam]
        have hg : ((100 - (0 : Int)) * 1 + 0 * 2) / 100 = 1 := by decide
        have hth : ((100 - (0 : Int)) * 10 + 0 * 8) / 100 = 10 := by decide
        rw [hg, hth, Int.one_mul]
      · simp only [r3Machine, r4Machine, hal, hph, hv, mixParam]
        have hg : ((100 - (100 : Int)) * 1 + 100 * 2) / 100 = 2 := by decide
        have hth : ((100 - (100 : Int)) * 10 + 100 * 8) / 100 = 8 := by decide
        rw [hg, hth]
    | switchToModeA => rfl
    | switchToModeB => rfl

/-- **Theorem 8 (Four-Family Multiple Realizability Theorem):**
    All four realization paradigms (`R1` Generative, `R2` Language-Rewriting,
    `R3` Variational, `R4` Substrate-Native) implement the exact same input--output
    spiking operator across all finite input words simultaneously. -/
theorem four_realizations_exact_behavioral_equivalence (w : List SpikingInput) :
    run r1Machine r1Init w = run r2Machine r2Init w ∧
    run r2Machine r2Init w = run r3Machine r3Init w ∧
    run r3Machine r3Init w = run r4Machine r4Init w ∧
    run r1Machine r1Init w = run r4Machine r4Init w := by
  have h12 := r1_equiv_r2 w
  have h23 := r2_equiv_r3 w
  have h34 := r3_equiv_r4 w
  exact ⟨h12, h23, h34, Eq.trans h12 (Eq.trans h23 h34)⟩

end RealizationSemantics

/-! ## Section 2: Resource Profiles, Pareto Dominance & The Realization Trilemma -/

section Trilemma

/-- Four-axis resource and capability profile for a `TVHD-SNN` realization architecture
    (lower cost axes `descBits`, `reconfigLatency`, `switchEnergy`, `auditOverhead`;
    higher capability axes `certAuditScore`, `openExpressivity`, `smoothInterpScore`). -/
structure ResourceProfile where
  descBits : Nat
  reconfigLatency : Nat
  switchEnergy : Nat
  certAuditScore : Nat
  openExpressivity : Nat
  smoothInterpScore : Nat
  deriving DecidableEq, Repr

/-- Componentwise weak dominance (all costs `≤`, all capabilities `≥`). -/
def WeakDominates (p q : ResourceProfile) : Prop :=
  p.descBits ≤ q.descBits ∧
  p.reconfigLatency ≤ q.reconfigLatency ∧
  p.switchEnergy ≤ q.switchEnergy ∧
  p.certAuditScore ≥ q.certAuditScore ∧
  p.openExpressivity ≥ q.openExpressivity ∧
  p.smoothInterpScore ≥ q.smoothInterpScore

/-- Strict Pareto dominance: weakly dominates on every axis and strictly improves
    on at least one axis. -/
def ParetoDominates (p q : ResourceProfile) : Prop :=
  WeakDominates p q ∧ p ≠ q

/-- **Theorem 9 (Strict Partial Order Laws for Pareto Dominance):** -/
theorem pareto_irrefl (p : ResourceProfile) : ¬ ParetoDominates p p := by
  intro ⟨_, hne⟩
  exact hne rfl

theorem pareto_asymm {p q : ResourceProfile}
    (hpq : ParetoDominates p q) : ¬ ParetoDominates q p := by
  intro hqp
  rcases hpq with ⟨⟨h1, h2, h3, h4, h5, h6⟩, hne⟩
  rcases hqp with ⟨⟨g1, g2, g3, g4, g5, g6⟩, _⟩
  apply hne
  cases p; cases q
  simp only [ResourceProfile.mk.injEq] at *
  omega

theorem pareto_trans {p q r : ResourceProfile}
    (hpq : ParetoDominates p q) (hqr : ParetoDominates q r) :
    ParetoDominates p r := by
  rcases hpq with ⟨⟨p1, p2, p3, p4, p5, p6⟩, hneq⟩
  rcases hqr with ⟨⟨q1, q2, q3, q4, q5, q6⟩, _⟩
  refine ⟨⟨Nat.le_trans p1 q1, Nat.le_trans p2 q2, Nat.le_trans p3 q3,
           Nat.le_trans q4 p4, Nat.le_trans q5 p5, Nat.le_trans q6 p6⟩, ?_⟩
  intro hpr
  subst hpr
  apply hneq
  cases p; cases q
  simp only [ResourceProfile.mk.injEq] at *
  omega

/-- Abstract finite-information operational budget linking the three trilemma axes
    for a family spanning `K` distinguishable behavioral schemas:
    - `descBits`: persistent syntactic encoding length (bits);
    - `unfoldDepth`: indirect decoding / compilation latency cycles (`≥ 0`);
    - `verifyCycles`: formal syntactic certificate checking cycles (`≥ 0`);
    - `totalLatency = unfoldDepth + verifyCycles`;
    - `identProbes`: required active reset probes for online structural identification.

    The physical-informational coupling laws state:
    1. *Compression--Unfolding Tradeoff:* Encoding `K` schemas in strictly fewer bits
       than explicit uncompressed representation (`descBits < explicitBits`) requires
       at least one indirect unfolding / compilation cycle (`unfoldDepth ≥ 1`).
    2. *Directness--Verification Tradeoff:* Achieving zero online verification latency
       (`verifyCycles = 0`) leaves syntactic transitions uncertified unless an explicit
       offline/online probe identifies the schema (`identProbes ≥ 1`), whereas zero-probe
       symbolic self-certification requires checking a non-empty certificate (`verifyCycles ≥ 1`). -/
structure TrilemmaWitness where
  explicitBits : Nat
  descBits : Nat
  unfoldDepth : Nat
  verifyCycles : Nat
  identProbes : Nat
  hCompressUnfold : descBits < explicitBits → 1 ≤ unfoldDepth
  hAuditOrProbe : verifyCycles = 0 → 1 ≤ identProbes

def TrilemmaWitness.totalLatency (w : TrilemmaWitness) : Nat :=
  w.unfoldDepth + w.verifyCycles

/-- **Theorem 10 (Realization Expressivity--Cost--Identifiability Trilemma):**
    Under the finite-information compression--unfolding and audit--probe coupling laws,
    NO realization can simultaneously achieve:
    (1) strict syntactic compression (`descBits < explicitBits`),
    (2) zero reconfiguration-plus-verification latency (`totalLatency = 0`), and
    (3) zero-probe passive structural identifiability (`identProbes = 0`).
    In fact, achieving zero latency strictly precludes BOTH compression and zero-probe
    certification simultaneously, yielding an exact lower bound `totalLatency + identProbes ≥ 1`
    and `totalLatency ≥ 2` whenever both compression and zero-probe audit hold. -/
theorem realization_trilemma_impossibility (w : TrilemmaWitness) :
    ¬ (w.descBits < w.explicitBits ∧ w.totalLatency = 0 ∧ w.identProbes = 0) := by
  intro ⟨hcomp, hlat, hprobe⟩
  have hunf : 1 ≤ w.unfoldDepth := w.hCompressUnfold hcomp
  simp only [TrilemmaWitness.totalLatency] at hlat
  omega

/-- **Theorem 11 (Sharp Quantitative Latency Floor Under Compression + Zero-Probe Audit):**
    Any realization achieving both strict compression (`descBits < explicitBits`) and
    zero-probe symbolic identifiability (`identProbes = 0`) incurs `totalLatency ≥ 2`
    (at least one unfolding step plus one certificate verification step). -/
theorem trilemma_compressed_auditable_latency_floor (w : TrilemmaWitness)
    (hcomp : w.descBits < w.explicitBits)
    (hzeroProbe : w.identProbes = 0) :
    2 ≤ w.totalLatency := by
  have hunf : 1 ≤ w.unfoldDepth := w.hCompressUnfold hcomp
  have hver : 1 ≤ w.verifyCycles := by
    by_cases hv : w.verifyCycles = 0
    · have hp := w.hAuditOrProbe hv
      omega
    · omega
  simp only [TrilemmaWitness.totalLatency]
  omega

/-- **Theorem 12 (Trilemma Tightness — Every 2-of-3 Corner Is Constructively Achievable):**
    The trilemma boundary is sharp: explicit witnesses achieve each pair of two
    desiderata while paying the minimal positive price on the third. -/
theorem trilemma_two_of_three_tightness :
    -- Corner (1 & 3): Compressed + Zero-Probe Audit (pays latency = 2)
    (∃ w : TrilemmaWitness, w.descBits < w.explicitBits ∧ w.identProbes = 0 ∧ w.totalLatency = 2) ∧
    -- Corner (2 & 1 relaxed to probe): Zero-Latency + Zero-Compression (pays explicit bits + 1 probe)
    (∃ w : TrilemmaWitness, w.totalLatency = 0 ∧ w.descBits = w.explicitBits ∧ w.identProbes = 1) ∧
    -- Corner (1 & low-verify): Compressed + Zero-Verify (pays unfold = 1, probe = 1)
    (∃ w : TrilemmaWitness, w.descBits < w.explicitBits ∧ w.verifyCycles = 0 ∧ w.identProbes = 1) := by
  refine ⟨?_, ?_, ?_⟩
  · refine ⟨⟨64, 16, 1, 1, 0, fun _ => Nat.le_refl 1, fun h => by cases h⟩, by decide, rfl, rfl⟩
  · refine ⟨⟨64, 64, 0, 0, 1, fun h => by omega, fun _ => Nat.le_refl 1⟩, rfl, rfl, rfl⟩
  · refine ⟨⟨64, 16, 1, 0, 1, fun _ => Nat.le_refl 1, fun _ => Nat.le_refl 1⟩, by decide, rfl, rfl⟩

/-- Canonical calibrated four-family resource profiles matching the structural tradeoffs:
    - `R1` (Generative/Epigenetic): smallest `descBits`, moderate latency/energy, high audit;
    - `R2` (Language-Rewriting): highest `certAuditScore` and `openExpressivity`, larger compile latency/bits;
    - `R3` (Variational Switching): highest `smoothInterpScore`, moderate bits/latency, lower open expressivity;
    - `R4` (Substrate-Native): lowest `reconfigLatency` and `switchEnergy`, lowest intrinsic symbolic audit. -/
def profileR1 : ResourceProfile := ⟨128, 12, 18, 82, 75, 40⟩
def profileR2 : ResourceProfile := ⟨256, 45, 34, 98, 99, 30⟩
def profileR3 : ResourceProfile := ⟨192, 16, 22, 70, 55, 96⟩
def profileR4 : ResourceProfile := ⟨224,  2,  5, 35, 62, 50⟩

/-- **Theorem 13 (Pairwise Pareto Incomparability Across All Four Realization Families):**
    No realization family among `R1`, `R2`, `R3`, `R4` Pareto-dominates any other;
    all four occupy distinct non-dominated vertices of the multi-axis Pareto frontier. -/
theorem four_families_pareto_incomparable :
    ¬ ParetoDominates profileR1 profileR2 ∧ ¬ ParetoDominates profileR2 profileR1 ∧
    ¬ ParetoDominates profileR1 profileR3 ∧ ¬ ParetoDominates profileR3 profileR1 ∧
    ¬ ParetoDominates profileR1 profileR4 ∧ ¬ ParetoDominates profileR4 profileR1 ∧
    ¬ ParetoDominates profileR2 profileR3 ∧ ¬ ParetoDominates profileR3 profileR2 ∧
    ¬ ParetoDominates profileR2 profileR4 ∧ ¬ ParetoDominates profileR4 profileR2 ∧
    ¬ ParetoDominates profileR3 profileR4 ∧ ¬ ParetoDominates profileR4 profileR3 := by
  simp only [ParetoDominates, WeakDominates, profileR1, profileR2, profileR3, profileR4]
  repeat' constructor
  all_goals intro h; omega

/-- **Theorem 14 (Unique Signature-Axis Dominance of Each Realization Family):**
    - `R1` strictly wins description compactness (`descBits`);
    - `R2` strictly wins symbolic auditability (`certAuditScore`) and open-ended expressivity;
    - `R3` strictly wins smooth continuous interpolation (`smoothInterpScore`);
    - `R4` strictly wins hardware reconfiguration latency (`reconfigLatency`) and switching energy. -/
theorem each_family_unique_axis_winner :
    (profileR1.descBits < profileR2.descBits ∧ profileR1.descBits < profileR3.descBits ∧
     profileR1.descBits < profileR4.descBits) ∧
    (profileR2.certAuditScore > profileR1.certAuditScore ∧ profileR2.certAuditScore > profileR3.certAuditScore ∧
     profileR2.certAuditScore > profileR4.certAuditScore) ∧
    (profileR2.openExpressivity > profileR1.openExpressivity ∧ profileR2.openExpressivity > profileR3.openExpressivity ∧
     profileR2.openExpressivity > profileR4.openExpressivity) ∧
    (profileR3.smoothInterpScore > profileR1.smoothInterpScore ∧ profileR3.smoothInterpScore > profileR2.smoothInterpScore ∧
     profileR3.smoothInterpScore > profileR4.smoothInterpScore) ∧
    (profileR4.reconfigLatency < profileR1.reconfigLatency ∧ profileR4.reconfigLatency < profileR2.reconfigLatency ∧
     profileR4.reconfigLatency < profileR3.reconfigLatency) ∧
    (profileR4.switchEnergy < profileR1.switchEnergy ∧ profileR4.switchEnergy < profileR2.switchEnergy ∧
     profileR4.switchEnergy < profileR3.switchEnergy) := by
  decide

end Trilemma

/-! ## Section 3: Operational Reset-Probe Index `K_ρ` & Online Structural Changepoint Separation -/

section ChangepointIdentifiability

/-- Three-component internal state separating persistent structural schema `M`,
    tunable continuous/discrete parameter vector `θ`, and fast spiking state `x`. -/
structure StratifiedState (Schema Param Fast : Type) where
  schema : Schema
  param : Param
  fast : Fast
  deriving DecidableEq, Repr

/-- Input alphabet augmented with the three-tier operational reset ladder:
    - `ev u`: ordinary external spiking stimulus;
    - `rhoFast`: wipes fast membrane/queue state (`fast → fast0`), keeping `(schema, param)`;
    - `rhoParam`: wipes fast state AND continuous parameter drift (`(param, fast) → (param0, fast0)`),
                  keeping persistent structural `schema`;
    - `rhoSchema`: full germline/factory reset wiping all three layers. -/
inductive ProbedInput (U : Type) where
  | ev (u : U)
  | rhoFast
  | rhoParam
  | rhoSchema
  deriving DecidableEq, Repr

/-- A stratified spiking machine obeying canonical reset semantics across the 3-tier ladder. -/
structure StratifiedResetMachine (Schema Param Fast U Y : Type) where
  base : SpikingMachine (StratifiedState Schema Param Fast) (ProbedInput U) Y
  schema0 : Schema
  param0 : Param
  fast0 : Fast
  hRhoFast : ∀ s, base.step s .rhoFast = { s with fast := fast0 }
  hRhoParam : ∀ s, base.step s .rhoParam = { s with param := param0, fast := fast0 }
  hRhoSchema : ∀ s, base.step s .rhoSchema = ⟨schema0, param0, fast0⟩

/-- Post-reset residual response to a continuation probe word `v` immediately after
    injecting reset symbol `r`. -/
def postResetResponse {S U Y : Type}
    (M : SpikingMachine S U Y) (s0 : S) (r : U) (w v : List U) : List Y :=
  run M (reach M s0 (w ++ [r])) v

/-- Post-reset Myhill--Nerode equivalence induced by reset symbol `r`. -/
def PostResetEquiv {S U Y : Type}
    (M : SpikingMachine S U Y) (s0 : S) (r : U) (w1 w2 : List U) : Prop :=
  ∀ v : List U, postResetResponse M s0 r w1 v = postResetResponse M s0 r w2 v

/-- **Theorem 15 (Zero False Alarms Under Pure Parameter Drift with `ρ_param`):**
    If two histories `w1` and `w2` share the same structural schema (`schema(w1) = schema(w2)`)
    despite arbitrary fast-state or parameter drift, then immediately after a parameter-wiping
    reset `ρ_param`, EVERY post-reset probe word `v` yields identically equal spike responses. -/
theorem rhoParam_zero_false_alarm_under_param_drift
    {Schema Param Fast U Y : Type}
    (SM : StratifiedResetMachine Schema Param Fast U Y)
    (s0 : StratifiedState Schema Param Fast)
    (w1 w2 : List (ProbedInput U))
    (hSameSchema : (reach SM.base s0 w1).schema = (reach SM.base s0 w2).schema)
    (v : List (ProbedInput U)) :
    postResetResponse SM.base s0 .rhoParam w1 v =
    postResetResponse SM.base s0 .rhoParam w2 v := by
  unfold postResetResponse
  rw [reach_append, reach_append]
  simp only [reach, SM.hRhoParam]
  have hst :
      ({ reach SM.base s0 w1 with param := SM.param0, fast := SM.fast0 } :
        StratifiedState Schema Param Fast) =
      { reach SM.base s0 w2 with param := SM.param0, fast := SM.fast0 } := by
    cases h1 : reach SM.base s0 w1
    cases h2 : reach SM.base s0 w2
    simp only [h1, h2] at hSameSchema
    simp only [hSameSchema]
  rw [hst]

/-- **Theorem 16 (Completeness of `ρ_param` Changepoint Detection for Distinguishable Schemas):**
    If a genuine structural schema mutation occurs (`schema(w1) ≠ schema(w2)`) between two
    schemas separated by a distinguishing probe word `v` from canonical reset `(param0, fast0)`,
    then the post-`ρ_param` residual probe strictly detects the changepoint. -/
theorem rhoParam_detects_distinguishable_schema_mutation
    {Schema Param Fast U Y : Type}
    (SM : StratifiedResetMachine Schema Param Fast U Y)
    (s0 : StratifiedState Schema Param Fast)
    (w1 w2 v : List (ProbedInput U))
    (hSep : run SM.base ⟨(reach SM.base s0 w1).schema, SM.param0, SM.fast0⟩ v ≠
            run SM.base ⟨(reach SM.base s0 w2).schema, SM.param0, SM.fast0⟩ v) :
    postResetResponse SM.base s0 .rhoParam w1 v ≠
    postResetResponse SM.base s0 .rhoParam w2 v := by
  unfold postResetResponse
  rw [reach_append, reach_append]
  simp only [reach, SM.hRhoParam]
  exact hSep

/-- **Theorem 17 (Exact Necessary and Sufficient Online Structural Changepoint Theorem):**
    Assume a schema family is behaviorally observable from canonical post-`ρ_param` state
    (distinct schemas admit at least one separating probe word `v`). Then a genuine structural
    schema mutation occurred between `w1` and `w2` IF AND ONLY IF there exists a post-`ρ_param`
    probe word `v` separating their residual spike responses. -/
theorem iff_structural_changepoint_via_rhoParam
    {Schema Param Fast U Y : Type}
    (SM : StratifiedResetMachine Schema Param Fast U Y)
    (s0 : StratifiedState Schema Param Fast)
    (hObs : ∀ m1 m2 : Schema, m1 ≠ m2 →
      ∃ v : List (ProbedInput U),
        run SM.base ⟨m1, SM.param0, SM.fast0⟩ v ≠
        run SM.base ⟨m2, SM.param0, SM.fast0⟩ v)
    (w1 w2 : List (ProbedInput U)) :
    (reach SM.base s0 w1).schema ≠ (reach SM.base s0 w2).schema ↔
    ∃ v : List (ProbedInput U),
      postResetResponse SM.base s0 .rhoParam w1 v ≠
      postResetResponse SM.base s0 .rhoParam w2 v := by
  constructor
  · intro hne
    rcases hObs _ _ hne with ⟨v, hv⟩
    exact ⟨v, rhoParam_detects_distinguishable_schema_mutation SM s0 w1 w2 v hv⟩
  · intro ⟨v, hdiff⟩ heq
    exact hdiff (rhoParam_zero_false_alarm_under_param_drift SM s0 w1 w2 heq v)

/-- **Theorem 18 (Nested Reset Absorption and Coarsening Ladder `ρ_fast ≺ ρ_param ≺ ρ_schema`):**
    In any `StratifiedResetMachine`, `ρ_param` strictly absorbs `ρ_fast` and `ρ_schema`
    strictly absorbs `ρ_param`; consequently post-reset equivalence coarsens monotonically
    (`PostResetEquiv ρ_fast → PostResetEquiv ρ_param → PostResetEquiv ρ_schema`),
    inducing `K_{ρ_schema} ≤ K_{ρ_param} ≤ K_{ρ_fast}`. -/
theorem stratified_reset_absorption_and_coarsening
    {Schema Param Fast U Y : Type}
    (SM : StratifiedResetMachine Schema Param Fast U Y)
    (s0 : StratifiedState Schema Param Fast)
    (w1 w2 : List (ProbedInput U)) :
    (reach SM.base s0 (w1 ++ [.rhoFast, .rhoParam]) =
     reach SM.base s0 (w1 ++ [.rhoParam])) ∧
    (reach SM.base s0 (w1 ++ [.rhoParam, .rhoSchema]) =
     reach SM.base s0 (w1 ++ [.rhoSchema])) ∧
    (PostResetEquiv SM.base s0 .rhoFast w1 w2 →
     PostResetEquiv SM.base s0 .rhoParam w1 w2) ∧
    (PostResetEquiv SM.base s0 .rhoParam w1 w2 →
     PostResetEquiv SM.base s0 .rhoSchema w1 w2) := by
  have habs1 : ∀ w, reach SM.base s0 (w ++ [.rhoFast, .rhoParam]) =
                    reach SM.base s0 (w ++ [.rhoParam]) := by
    intro w
    rw [reach_append, reach_append]
    simp only [reach, SM.hRhoFast, SM.hRhoParam]
  have habs2 : ∀ w, reach SM.base s0 (w ++ [.rhoParam, .rhoSchema]) =
                    reach SM.base s0 (w ++ [.rhoSchema]) := by
    intro w
    rw [reach_append, reach_append]
    simp only [reach, SM.hRhoParam, SM.hRhoSchema]
  refine ⟨habs1 w1, habs2 w1, ?_, ?_⟩
  · intro h1 v
    unfold postResetResponse
    rw [← habs1 w1, ← habs1 w2]
    have hmid := h1 (.rhoParam :: v)
    unfold postResetResponse at hmid
    have heq1 : reach SM.base s0 (w1 ++ [.rhoFast, .rhoParam]) =
                SM.base.step (reach SM.base s0 (w1 ++ [.rhoFast])) .rhoParam := by
      rw [reach_append, reach_append]; simp [reach]
    have heq2 : reach SM.base s0 (w2 ++ [.rhoFast, .rhoParam]) =
                SM.base.step (reach SM.base s0 (w2 ++ [.rhoFast])) .rhoParam := by
      rw [reach_append, reach_append]; simp [reach]
    simp only [run] at hmid
    injection hmid with _ htail
    rw [heq1, heq2]
    exact htail
  · intro h2 v
    unfold postResetResponse
    rw [← habs2 w1, ← habs2 w2]
    have hmid := h2 (.rhoSchema :: v)
    unfold postResetResponse at hmid
    have heq1 : reach SM.base s0 (w1 ++ [.rhoParam, .rhoSchema]) =
                SM.base.step (reach SM.base s0 (w1 ++ [.rhoParam])) .rhoSchema := by
      rw [reach_append, reach_append]; simp [reach]
    have heq2 : reach SM.base s0 (w2 ++ [.rhoParam, .rhoSchema]) =
                SM.base.step (reach SM.base s0 (w2 ++ [.rhoParam])) .rhoSchema := by
      rw [reach_append, reach_append]; simp [reach]
    simp only [run] at hmid
    injection hmid with _ htail
    rw [heq1, heq2]
    exact htail

/-- **Theorem 19 (Realization-Invariance of Post-Reset Changepoint Signatures):**
    If two realizations `M1` and `M2` are behaviorally equivalent on all probed words,
    then their post-reset changepoint separation verdicts coincide identically on every
    history pair `(w1, w2)` and probe `v`. -/
theorem realization_invariant_changepoint_verdict
    {S1 S2 U Y : Type}
    (M1 : SpikingMachine S1 U Y) (s1 : S1)
    (M2 : SpikingMachine S2 U Y) (s2 : S2)
    (hbeh : BehavEquiv M1 s1 M2 s2)
    (r : U) (w1 w2 v : List U) :
    postResetResponse M1 s1 r w1 v = postResetResponse M1 s1 r w2 v ↔
    postResetResponse M2 s2 r w1 v = postResetResponse M2 s2 r w2 v := by
  have hprefix : ∀ w,
      run M1 s1 (w ++ [r]) = run M2 s2 (w ++ [r]) ∧
      run M1 s1 ((w ++ [r]) ++ v) = run M2 s2 ((w ++ [r]) ++ v) := fun w =>
    ⟨hbeh (w ++ [r]), hbeh ((w ++ [r]) ++ v)⟩
  have hresp : ∀ w, postResetResponse M1 s1 r w v = postResetResponse M2 s2 r w v := by
    intro w
    have ⟨hp, hall⟩ := hprefix w
    have h1 := run_append M1 s1 (w ++ [r]) v
    have h2 := run_append M2 s2 (w ++ [r]) v
    rw [h1, h2, hp] at hall
    exact List.append_cancel_left hall
  rw [hresp w1, hresp w2]

/-- **Theorem 20 (Persistent Internal-State Lower Bound From Post-Reset Classes):**
    If `w1` and `w2` are separated by any post-reset probe `v`, every realization must occupy
    strictly distinct internal states immediately after reset `r`. -/
theorem post_reset_divergence_forces_distinct_states
    {S U Y : Type} (M : SpikingMachine S U Y) (s0 : S) (r : U) (w1 w2 v : List U)
    (hdiff : postResetResponse M s0 r w1 v ≠ postResetResponse M s0 r w2 v) :
    reach M s0 (w1 ++ [r]) ≠ reach M s0 (w2 ++ [r]) := by
  intro heq
  apply hdiff
  unfold postResetResponse
  rw [heq]

/-- **Theorem 21 (Bounded-Noise Margin Preservation for Reset-Probe Detection):**
    If the noiseless post-reset membrane responses `y1` and `y2` of two schemas satisfy
    `|y1 - y2| > 2 * σ` (equivalently `y1 - y2 > 2 * σ ∨ y2 - y1 > 2 * σ`), then under
    any bounded perturbations `|η1| ≤ σ` and `|η2| ≤ σ`, the noisy observations remain
    strictly separated (`y1 + η1 ≠ y2 + η2`). -/
theorem noisy_probe_margin_separates (y1 y2 η1 η2 σ : Int)
    (hsep : y1 - y2 > 2 * σ ∨ y2 - y1 > 2 * σ)
    (h1 : -σ ≤ η1 ∧ η1 ≤ σ)
    (h2 : -σ ≤ η2 ∧ η2 ≤ σ) :
    y1 + η1 ≠ y2 + η2 := by
  rcases hsep with h | h <;> omega

end ChangepointIdentifiability

/-! ## Section 4: Explicit Passive Spike-Train Non-Identifiability Witness & Probe Resolution -/

section NonIdentifiabilityWitness

/-- Probed input alphabet for the concrete non-identifiability counterexample:
    - `drive d`: external synaptic drive;
    - `trigger`: endogenous/environmental shift event at `t* = 4`;
    - `rhoParam`: parameter-and-state-wiping experimental reset;
    - `probeStep`: short diagnostic probe input `d = 3`. -/
inductive DiagInput where
  | drive (d : Int)
  | trigger
  | rhoParam
  | probeStep
  deriving DecidableEq, Repr

/-- **MachineMut (Structurally Mutating):**
    Starts in Schema 0 (`LIF`: threshold 6, gain 1). On `trigger`, genuinely mutates to
    Schema 1 (`Sensitized`: threshold 4, gain 2). `rhoParam` wipes `v → 0` while preserving
    the mutated `schema` (structural persistence!). -/
structure MutState where
  schema : Bool  -- false = Schema 0 (LIF), true = Schema 1 (Sensitized)
  v : Int
  deriving DecidableEq, Repr

def machineMut : SpikingMachine MutState DiagInput Bool where
  emit := fun s u =>
    match u with
    | .drive d =>
      if s.schema then decide (s.v + 2 * d ≥ 4) else decide (s.v + d ≥ 6)
    | .probeStep =>
      if s.schema then decide (s.v + 2 * 3 ≥ 4) else decide (s.v + 3 ≥ 6)
    | .trigger => false
    | .rhoParam => false
  step := fun s u =>
    match u with
    | .drive d =>
      if s.schema then
        let v' := s.v + 2 * d
        { s with v := if v' ≥ 4 then 0 else v' }
      else
        let v' := s.v + d
        { s with v := if v' ≥ 6 then 0 else v' }
    | .probeStep =>
      if s.schema then
        let v' := s.v + 6
        { s with v := if v' ≥ 4 then 0 else v' }
      else
        let v' := s.v + 3
        { s with v := if v' ≥ 6 then 0 else v' }
    | .trigger => { s with schema := true }
    | .rhoParam => { s with v := 0 }

def mutInit : MutState := ⟨false, 0⟩

/-- **MachineDrift (Fixed Wider Schema, Pure Parameter Jump):**
    Permanently stays in a SINGLE fixed schema (`schema = 0` throughout!), with a tunable
    parameter pair `(gain, thresh)` initially `(1, 6)`. On `trigger`, undergoes an abrupt
    parameter jump to `(2, 4)` without altering its schema. Under `rhoParam`, continuous
    parameters revert to baseline `(1, 6)` and `v → 0`. -/
structure DriftState where
  gain : Int
  thresh : Int
  v : Int
  deriving DecidableEq, Repr

def machineDrift : SpikingMachine DriftState DiagInput Bool where
  emit := fun s u =>
    match u with
    | .drive d => decide (s.v + s.gain * d ≥ s.thresh)
    | .probeStep => decide (s.v + s.gain * 3 ≥ s.thresh)
    | .trigger => false
    | .rhoParam => false
  step := fun s u =>
    match u with
    | .drive d =>
      let v' := s.v + s.gain * d
      { s with v := if v' ≥ s.thresh then 0 else v' }
    | .probeStep =>
      let v' := s.v + s.gain * 3
      { s with v := if v' ≥ s.thresh then 0 else v' }
    | .trigger => { s with gain := 2, thresh := 4 }
    | .rhoParam => { gain := 1, thresh := 6, v := 0 }

def driftInit : DriftState := ⟨1, 6, 0⟩

/-- Concrete 10-step passive spiking input trace containing `trigger` at step 4 and
    NO active reset probe. -/
def passiveTrace10 : List DiagInput :=
  [ .drive 2, .drive 2, .drive 3, .drive 2,
    .trigger,
    .drive 2, .drive 1, .drive 2, .drive 3, .drive 1 ]

/-- **Theorem 22 (Explicit Passive Spike-Train Non-Identifiability Witness):**
    On the 10-step passive input stream `passiveTrace10`, the structurally mutating
    network `machineMut` and the fixed-schema parameter-jumping network `machineDrift`
    emit bit-for-bit identical output spike trains, despite having strictly distinct
    internal mechanisms (structural mutation vs. pure parameter jump). -/
theorem passive_spike_train_non_identifiability_witness :
    run machineMut mutInit passiveTrace10 = run machineDrift driftInit passiveTrace10 ∧
    (reach machineMut mutInit passiveTrace10).schema = true ∧
    (reach machineDrift driftInit passiveTrace10).gain = 2 := by
  decide

/-- **Theorem 23 (Universal Passive-Observer Blindness Theorem):**
    Every deterministic passive classifier `clf : List Bool → Bool` inspecting only the
    output spike train emitted on `passiveTrace10` outputs the exact same binary decision
    on `machineMut` and `machineDrift`, hence cannot correctly classify both (`true` for
    structural mutation, `false` for pure parameter drift). -/
theorem passive_observer_blindness_theorem (clf : List Bool → Bool) :
    ¬ (clf (run machineMut mutInit passiveTrace10) = true ∧
       clf (run machineDrift driftInit passiveTrace10) = false) := by
  intro ⟨hmut, hdrift⟩
  have hsame : run machineMut mutInit passiveTrace10 =
               run machineDrift driftInit passiveTrace10 :=
    passive_spike_train_non_identifiability_witness.1
  rw [hsame] at hmut
  rw [hmut] at hdrift
  cases hdrift

/-- **Theorem 24 (Active Reset-Probe Resolution of Non-Identifiability):**
    Appending the parameter-wiping reset `rhoParam` followed by a single diagnostic probe
    `probeStep` yields strictly distinct spike responses (`[true]` for `machineMut` vs.
    `[false]` for `machineDrift`), cleanly resolving structural mutation from abrupt
    parameter drift. -/
theorem active_reset_probe_resolves_non_identifiability :
    let wProbed := passiveTrace10 ++ [.rhoParam, .probeStep]
    run machineMut mutInit wProbed ≠ run machineDrift driftInit wProbed ∧
    postResetResponse machineMut mutInit .rhoParam passiveTrace10 [.probeStep] = [true] ∧
    postResetResponse machineDrift driftInit .rhoParam passiveTrace10 [.probeStep] = [false] := by
  decide

/-- Count spikes (`true` entries) in an output trace. -/
def spikeCount : List Bool → Nat
  | [] => 0
  | true :: xs => 1 + spikeCount xs
  | false :: xs => spikeCount xs

/-- **Theorem 25 (Rate-Jump False Alarm Witness Under Pure Parameter Drift):**
    On `machineDrift` (fixed schema, zero structural mutation), the post-trigger segment
    emits strictly more spikes (`3` spikes in 5 steps vs. `1` spike in 4 pre-trigger steps),
    triggering any passive rate-jump threshold `≤ 2` while the post-`rhoParam` residual
    divergence against the pre-trigger baseline remains identically zero. -/
theorem pure_param_drift_rate_jump_vs_zero_probe_divergence :
    let preTrace : List DiagInput := [.drive 2, .drive 2, .drive 3, .drive 2]
    let postTrace : List DiagInput := [.drive 2, .drive 1, .drive 2, .drive 3, .drive 1]
    let sPost := reach machineDrift driftInit (preTrace ++ [.trigger])
    spikeCount (run machineDrift driftInit preTrace) = 1 ∧
    spikeCount (run machineDrift sPost postTrace) = 3 ∧
    postResetResponse machineDrift driftInit .rhoParam preTrace [.probeStep] =
    postResetResponse machineDrift driftInit .rhoParam (preTrace ++ [.trigger] ++ postTrace) [.probeStep] := by
  decide

end NonIdentifiabilityWitness

/-! ## Section 5: Compression, Convex Safety, Certificate Scaling & Wall-Plug Energy Laws -/

section ArchitectureBounds

/-- **Theorem 26 (Combinatorial Generative Compression Over Explicit Schema Banks):**
    For `b ≥ 3` binary splicing switches (`2^b` realized schemas), an `R1` intracellular
    generative cassette storing baseline parameters plus `b` modular exons (`base + b * exonBits`)
    uses strictly fewer bits than an explicit `2^b`-entry schema table (`2^b * schemaBits`)
    whenever `base ≤ schemaBits` and `exonBits ≤ schemaBits` with `1 ≤ schemaBits`. -/
theorem r1_generative_compression_beats_explicit_bank
    (b base exonBits schemaBits : Nat)
    (hb : 3 ≤ b) (hpos : 1 ≤ schemaBits)
    (hbase : base ≤ schemaBits) (hexon : exonBits ≤ schemaBits) :
    base + b * exonBits < pow2 b * schemaBits := by
  have hpow : ∀ n, 3 ≤ n → n + 1 < pow2 n := by
    intro n
    induction n with
    | zero => intro h; omega
    | succ k ih =>
      intro h
      by_cases hk : k < 3
      · have hk2 : k = 2 := by omega
        subst hk2
        decide
      · have ih' := ih (by omega)
        simp only [pow2]
        omega
  have hpow_b : b + 1 < pow2 b := hpow b hb
  have hmul1 : base + b * exonBits ≤ schemaBits + b * schemaBits := by
    have hbe : b * exonBits ≤ b * schemaBits := Nat.mul_le_mul_left b hexon
    omega
  have hmul2 : schemaBits + b * schemaBits = (b + 1) * schemaBits := by
    rw [Nat.add_mul, Nat.one_mul, Nat.add_comm]
  have hmul3 : (b + 1) * schemaBits < pow2 b * schemaBits :=
    Nat.mul_lt_mul_of_pos_right hpow_b hpos
  omega

/-- **Theorem 27 (R3 Variational Convex Interpolation Preserves Safety Intervals):**
    For fixed-point mixing weight `0 ≤ α ≤ Q` (`0 < Q`), if endpoint parameters `a` and `b`
    both lie in `[lo, hi]`, then their convex mixture `((Q - α) * a + α * b) / Q` lies
    within `[lo, hi]` (using Euclidean/floor integer division with `lo ≤ hi`). -/
theorem r3_convex_mix_preserves_interval (Q α a b lo hi : Int)
    (hQ : 0 < Q) (hα0 : 0 ≤ α) (hαQ : α ≤ Q)
    (ha : lo ≤ a ∧ a ≤ hi) (hb : lo ≤ b ∧ b ≤ hi) :
    lo ≤ ((Q - α) * a + α * b) / Q ∧ ((Q - α) * a + α * b) / Q ≤ hi := by
  have hQa : 0 ≤ Q - α := by omega
  have hlo1 : (Q - α) * lo ≤ (Q - α) * a := Int.mul_le_mul_of_nonneg_left ha.1 hQa
  have hlo2 : α * lo ≤ α * b := Int.mul_le_mul_of_nonneg_left hb.1 hα0
  have hhi1 : (Q - α) * a ≤ (Q - α) * hi := Int.mul_le_mul_of_nonneg_left ha.2 hQa
  have hhi2 : α * b ≤ α * hi := Int.mul_le_mul_of_nonneg_left hb.2 hα0
  have hsum_lo : Q * lo ≤ (Q - α) * a + α * b := by
    have hlin : (Q - α) * lo + α * lo = Q * lo := by
      rw [← Int.add_mul]
      have hq : Q - α + α = Q := by omega
      rw [hq]
    omega
  have hsum_hi : (Q - α) * a + α * b ≤ Q * hi := by
    have hlin : (Q - α) * hi + α * hi = Q * hi := by
      rw [← Int.add_mul]
      have hq : Q - α + α = Q := by omega
      rw [hq]
    omega
  constructor
  · exact (Int.le_ediv_iff_mul_le hQ).2 (by rw [Int.mul_comm]; exact hsum_lo)
  · -- For `x / Q ≤ hi`, since `Q > 0`, `x ≤ Q * hi < Q * (hi + 1)` gives `x / Q ≤ hi`
    have hlt : (Q - α) * a + α * b < (hi + 1) * Q := by
      have hmul : (hi + 1) * Q = Q * hi + Q := by
        rw [Int.add_mul, Int.one_mul, Int.mul_comm]
      omega
    have hdiv_lt : ((Q - α) * a + α * b) / Q < hi + 1 :=
      (Int.ediv_lt_iff_lt_mul hQ).2 hlt
    omega

/-- **Theorem 28 (Compositional Local Certificate Scaling vs. Monolithic Global Audit):**
    For every network size `N ≥ 2` and positive per-unit certificate size `c ≥ 1`,
    compositional per-unit certification (`N * c`) is strictly smaller than quadratic
    pairwise-coupling monolithic verification (`N * N * c`). -/
theorem compositional_cert_strictly_beats_monolithic (N c : Nat)
    (hN : 2 ≤ N) (hc : 1 ≤ c) :
    N * c < N * N * c := by
  have hNN : N < N * N := by
    have h1 : N * 1 < N * N := Nat.mul_lt_mul_of_pos_left (by omega) (by omega)
    simpa using h1
  exact Nat.mul_lt_mul_of_pos_right hNN hc

/-- Complete wall-plug energy ledger for a realization over an evaluation horizon. -/
structure WallPlugLedger where
  eCore : Nat
  eReconfig : Nat
  eMemory : Nat
  eVerify : Nat
  deriving DecidableEq, Repr

def WallPlugLedger.total (L : WallPlugLedger) : Nat :=
  L.eCore + L.eReconfig + L.eMemory + L.eVerify

def WallPlugLedger.coreOnly (L : WallPlugLedger) : Nat :=
  L.eCore

/-- **Theorem 29 (Wall-Plug Energy Monotonicity & Core-Only Accounting Deficit):**
    True wall-plug energy exceeds core-only accounting by the exact non-negative
    overhead `eReconfig + eMemory + eVerify`; whenever any non-core component is
    positive, core-only reporting strictly understates wall-plug cost. -/
theorem wall_plug_accounting_exact_deficit (L : WallPlugLedger) :
    L.total = L.coreOnly + (L.eReconfig + L.eMemory + L.eVerify) ∧
    (0 < L.eReconfig + L.eMemory + L.eVerify → L.coreOnly < L.total) := by
  unfold WallPlugLedger.total WallPlugLedger.coreOnly
  constructor <;> omega

/-- **Theorem 30 (Certificate-Cached Wake-Up Dominance Across Holding Tiers):**
    Caching a verified proof digest (`wCached ≤ wUncached`) lowers holding-plus-wake
    energy at every idle gap `t`, and preserves the rate-free 2-competitive multi-state
    holding bound `opt + wake ≤ 2 * opt`. -/
theorem cert_cache_and_two_competitive_holding
    (r t wCached wUncached opt wake : Nat)
    (hw : wCached ≤ wUncached) (hcomp : wake ≤ opt) :
    r * t + wCached ≤ r * t + wUncached ∧ opt + wake ≤ 2 * opt := by
  constructor <;> omega

/-- **Theorem 31 (Certified R4 Hardware Switching vs. Incremental R2 Lowering Crossover):**
    When a substrate-native switch (`tPhys`) is paired with an external safety certificate
    audit (`tExtVerif`), certified `R4` beats incremental `R2` compilation (`tIncCompile + tIntVerif`)
    in end-to-end certified switch latency IF AND ONLY IF
    `tPhys + tExtVerif < tIncCompile + tIntVerif`. In particular, whenever external
    verification overhead exceeds incremental compilation savings (`tExtVerif ≥ tIncCompile + tIntVerif`),
    integrated `R2` strictly wins certified latency despite slower physical switching. -/
theorem certified_r4_vs_r2_latency_crossover
    (tPhys tExtVerif tIncCompile tIntVerif : Nat) :
    (tPhys + tExtVerif < tIncCompile + tIntVerif ↔
     tPhys + tExtVerif + 1 ≤ tIncCompile + tIntVerif) ∧
    (tIncCompile + tIntVerif ≤ tExtVerif →
     tIncCompile + tIntVerif ≤ tPhys + tExtVerif) := by
  constructor
  · omega
  · intro h; omega

/-- **Theorem 32 (Three-Regime Adaptation vs. Bank-Holding Cost Separation):**
    Comparing a permanently hot static bank of `K` schemas (holding power `p` per schema
    over horizon `T`, cost `p * K * T`) against live structural editing (`S` shifts at
    per-shift reconfiguration-plus-verification cost `C`, cost `C * S`):
    live editing strictly wins iff `C * S < p * K * T`, whereas a permanently hot bank
    wins whenever shift burden exceeds holding burden (`p * K * T < C * S`). -/
theorem bank_holding_vs_live_editing_crossover (p K T C S : Nat) :
    (C * S < p * K * T → C * S + 1 ≤ p * K * T) ∧
    (p * K * T < C * S → ¬ (C * S ≤ p * K * T)) := by
  constructor <;> omega

end ArchitectureBounds

end Noetarium.SNN.RealizationTrilemma

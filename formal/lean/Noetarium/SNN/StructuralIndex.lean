/-!
# Noetarium.SNN.StructuralIndex

Machine-checked (`F2`, zero-`sorry`, standard axioms only) formalization of:
1. **Proposition 1 (Fixed-Product Simulation):** Every rule-editing system `(x, L)`
   with update `(f_L(x, u), E(x, L, u))` has identical input--output behavior to
   a single fixed transition machine on product state `X × L`.
2. **Proposition 2 (Behavioural Structural Index `K_ρ`):** Myhill--Nerode equivalence
   classes surviving a declared experimental reset `ρ` depend strictly on observable
   behavior and yield an exact realization-independent state lower bound.
3. **Nested Reset Monotonicity Ladder:** Harder resets (`[w ρ₁ ρ₂] = [w ρ₂]`)
   induce a surjection on post-reset behavioral classes.
4. **Ontogenetic Quotient Factorization & Class-Naming Floor (`S11`).**
-/

namespace Noetarium.SNN.StructuralIndex

section FixedSimulation

variable {X L U Y : Type}

/-- Rule-editing transition system with state `x : X` and mutable law `l : L`. -/
structure RuleEditingSystem (X L U Y : Type) where
  stepState : L → X → U → X
  editLaw : X → L → U → L
  emit : L → X → U → Y

/-- Fixed transition machine whose state is the product `X × L`. -/
structure FixedMachine (S U Y : Type) where
  step : S → U → S
  out : S → U → Y

/-- Canonical flattening of a rule-editing system into a single fixed machine. -/
def flatten (E : RuleEditingSystem X L U Y) : FixedMachine (X × L) U Y where
  step := fun ⟨x, l⟩ u => (E.stepState l x u, E.editLaw x l u)
  out := fun ⟨x, l⟩ u => E.emit l x u

/-- Run a rule-editing system over an input word `ws : List U`. -/
def runEditing (E : RuleEditingSystem X L U Y) : X → L → List U → List Y
  | _, _, [] => []
  | x, l, u :: us =>
      E.emit l x u :: runEditing E (E.stepState l x u) (E.editLaw x l u) us

/-- Run a fixed machine over an input word `ws : List U`. -/
def runFixed {S : Type} (M : FixedMachine S U Y) : S → List U → List Y
  | _, [] => []
  | s, u :: us => M.out s u :: runFixed M (M.step s u) us

/-- **Theorem 1 (Proposition 1 — Behavioral Equivalence With Fixed Product Machine):**
    On every input word `ws`, a rule-editing system and its flattened fixed machine
    emit the exact same output sequence. Hence unreset input--output syntax alone
    cannot separate rule editing from a fixed product machine. -/
theorem ruleEditing_equiv_fixedProductMachine
    (E : RuleEditingSystem X L U Y) (x : X) (l : L) (ws : List U) :
    runEditing E x l ws = runFixed (flatten E) (x, l) ws := by
  induction ws generalizing x l with
  | nil => rfl
  | cons u us ih =>
    simp only [runEditing, runFixed]
    exact congrArg (E.emit l x u :: ·) (ih (E.stepState l x u) (E.editLaw x l u))

end FixedSimulation

section BehavioralReset

variable {S S' U Y : Type}

/-- Behavior map induced by a fixed machine from an initial state `s0`. -/
def behavior (M : FixedMachine S U Y) (s0 : S) (w : List U) : List Y :=
  runFixed M s0 w

/-- Myhill--Nerode behavioral equivalence of two input histories `w₁, w₂`
    under observable behavior `B : List U → List Y`. -/
def NerodeEq (B : List U → List Y) (w1 w2 : List U) : Prop :=
  ∀ v : List U, B (w1 ++ v) = B (w2 ++ v)

theorem nerodeEq_refl (B : List U → List Y) (w : List U) : NerodeEq B w w :=
  fun _ => rfl

theorem nerodeEq_symm (B : List U → List Y) {w1 w2 : List U}
    (h : NerodeEq B w1 w2) : NerodeEq B w2 w1 :=
  fun v => (h v).symm

theorem nerodeEq_trans (B : List U → List Y) {w1 w2 w3 : List U}
    (h12 : NerodeEq B w1 w2) (h23 : NerodeEq B w2 w3) : NerodeEq B w1 w3 :=
  fun v => Eq.trans (h12 v) (h23 v)

/-- Reachable state after feeding a word `w` into machine `M` from `s0`. -/
def reach (M : FixedMachine S U Y) : S → List U → S
  | s, [] => s
  | s, u :: us => reach M (M.step s u) us

theorem runFixed_append (M : FixedMachine S U Y) (s : S) (w v : List U) :
    runFixed M s (w ++ v) = runFixed M s w ++ runFixed M (reach M s w) v := by
  induction w generalizing s with
  | nil => rfl
  | cons u us ih =>
    simp only [List.cons_append, runFixed, reach]
    rw [ih]

/-- **Theorem 2 (Same Reached State Implies Nerode Equivalence on Continuations):**
    In any realization `M`, if two histories `w₁, w₂` reach the same internal state,
    then every continuation `v` produces identical suffix outputs. -/
theorem same_state_implies_suffix_eq (M : FixedMachine S U Y) (s0 : S)
    {w1 w2 : List U} (hs : reach M s0 w1 = reach M s0 w2) (v : List U) :
    runFixed M (reach M s0 w1) v = runFixed M (reach M s0 w2) v := by
  rw [hs]

/-- **Theorem 3 (Proposition 2 — Post-Reset Realization Lower Bound):**
    If two histories `w₁, w₂` remain behaviorally distinguishable after a declared
    reset symbol `ρ` (i.e. some probe `v` produces distinct post-reset outputs),
    then ANY realization `M` of that behavior MUST occupy two distinct internal
    states immediately after `ρ`. -/
theorem post_reset_distinguishable_forces_distinct_states
    (M : FixedMachine S U Y) (s0 : S) (rho : U) (w1 w2 v : List U)
    (hdiff : runFixed M (reach M s0 (w1 ++ [rho])) v ≠
             runFixed M (reach M s0 (w2 ++ [rho])) v) :
    reach M s0 (w1 ++ [rho]) ≠ reach M s0 (w2 ++ [rho]) := by
  intro heq
  exact hdiff (congrArg (fun s => runFixed M s v) heq)

/-- **Theorem 4 (Realization-Invariance of Post-Reset Distinguishability):**
    If two realizations `M` and `M'` have identical behavior on all words
    (`∀ w, runFixed M s0 w = runFixed M' s0' w`), then they have identical
    Nerode classes after every reset `ρ`. -/
theorem post_reset_nerode_realization_invariant
    (M : FixedMachine S U Y) (s0 : S)
    (M' : FixedMachine S' U Y) (s0' : S')
    (hbeh : ∀ w, behavior M s0 w = behavior M' s0' w)
    (rho : U) (w1 w2 : List U) :
    NerodeEq (behavior M s0) (w1 ++ [rho]) (w2 ++ [rho]) ↔
    NerodeEq (behavior M' s0') (w1 ++ [rho]) (w2 ++ [rho]) := by
  constructor
  · intro h v
    rw [← hbeh, ← hbeh]
    exact h v
  · intro h v
    rw [hbeh, hbeh]
    exact h v

/-- **Theorem 5 (Nested Reset Monotonicity Lemma):**
    If a harder reset `ρ₂` absorbs a softer reset `ρ₁` in the sense that
    `NerodeEq B (w ++ [ρ₁, ρ₂]) (w ++ [ρ₂])` for every history `w`, then
    two histories equivalent after `ρ₁` remain equivalent after `ρ₂`
    (yielding `K_{ρ₂} ≤ K_{ρ₁}` on finite class quotients). -/
theorem harder_reset_coarsens_nerode
    (B : List U → List Y) (rho1 rho2 : U)
    (habsorb : ∀ w : List U, NerodeEq B (w ++ [rho1, rho2]) (w ++ [rho2]))
    {w1 w2 : List U}
    (heq1 : NerodeEq B (w1 ++ [rho1]) (w2 ++ [rho1])) :
    NerodeEq B (w1 ++ [rho2]) (w2 ++ [rho2]) := by
  intro v
  have h1 := habsorb w1 v
  have h2 := habsorb w2 v
  have hmid : B ((w1 ++ [rho1]) ++ (rho2 :: v)) = B ((w2 ++ [rho1]) ++ (rho2 :: v)) :=
    heq1 (rho2 :: v)
  have assoc1 : (w1 ++ [rho1]) ++ (rho2 :: v) = (w1 ++ [rho1, rho2]) ++ v := by
    simp [List.append_assoc]
  have assoc2 : (w2 ++ [rho1]) ++ (rho2 :: v) = (w2 ++ [rho1, rho2]) ++ v := by
    simp [List.append_assoc]
  rw [assoc1, assoc2] at hmid
  exact Eq.trans h1.symm (Eq.trans hmid h2)

end BehavioralReset

section OntogeneticQuotient

/-- **Theorem 6 (Ontogenetic Quotient Factorization — `S11`):**
    If an unfolding map `unfold : Seed → Net` agrees up to a declared dynamical
    equivalence relation `Equiv` on every seed with the same compact code `code : Seed → Code`,
    then any observable invariant `inv : Net → Obs` respecting `Equiv` factors
    cleanly through the compact code space. -/
theorem ontogenetic_unfolding_factors_through_code
    {Seed Code Net Obs : Type}
    (code : Seed → Code) (unfold : Seed → Net)
    (Equiv : Net → Net → Prop) (inv : Net → Obs)
    (h_code : ∀ z1 z2, code z1 = code z2 → Equiv (unfold z1) (unfold z2))
    (h_inv : ∀ n1 n2, Equiv n1 n2 → inv n1 = inv n2) :
    ∀ z1 z2, code z1 = code z2 → inv (unfold z1) = inv (unfold z2) := by
  intro z1 z2 hc
  exact h_inv _ _ (h_code z1 z2 hc)

/-- **Theorem 7 (Concrete Pigeonhole Floor Witness for `S06`/`S11`):**
    Naming 6 distinct dynamical families (as verified in the Track S pilot:
    `K_{ρ_wipe} = 6`) strictly exceeds 2-bit codes (`2^2 = 4 < 6`), requiring
    at least 3 bits (`2^3 = 8 ≥ 6`). -/
theorem six_families_require_three_bits :
    (2 ^ 2 < 6) ∧ (6 ≤ 2 ^ 3) := by
  decide

end OntogeneticQuotient

end Noetarium.SNN.StructuralIndex

/-!
# Noetarium.Social.EcosystemBowTie

Formal dynamical model of Bow-Tie Evolutionary Architectures and Digital
Community Governance (ADR 0219):
1. `BowTieState` and `BowTieSystem`: conserved core invariant `I₀`, plastic
   surface layer `G_t`, and middle constraint layer `C_t`.
2. `LeanConservativeRegime` (fixed middle constraint layer, zero neutral
   slack `ε = 0`) vs. `OpenEcosystemRegime` (niche construction updating
   `C_t → C_{t+1}` and neutral drift within tolerance `ε` preserving `I₀`).
3. Strict reachability separation theorem proving that zero-slack binary
   filtering blocks exaptation across a fitness/cost valley, whereas neutral
   drift plus niche construction reaches the exapted state while strictly
   conserving `I₀`.
4. `DigitalCommunityForkMerge`: branching protocol evolution with explicit
   compatibility predicate and machine-checked core-invariant preservation
   across independent forks and compatible merges.
-/

universe u v w

namespace Noetarium.Social

/-! ## 1. Bow-Tie Architecture: Core Invariant, Plastic Surface, Middle Constraint -/

/-- State `S_t = (G_t, C_t)` of a bow-tie system pairing plastic surface
    configuration `surface : G` with middle constraint layer `middle : C`. -/
structure BowTieState (G : Type u) (C : Type v) where
  surface : G
  middle : C
  deriving DecidableEq, Repr

/-- Bow-tie evolutionary architecture preserving a core invariant `core = i0`
    across both surface-plasticity moves (`surfaceStep`) and middle-layer
    niche-construction moves (`nicheStep`). -/
structure BowTieSystem (G : Type u) (C : Type v) (I : Type w) where
  core : BowTieState G C → I
  i0 : I
  fitness : BowTieState G C → Nat
  surfaceStep : BowTieState G C → BowTieState G C → Prop
  nicheStep : BowTieState G C → BowTieState G C → Prop
  surface_preserves_core :
    ∀ s₁ s₂ : BowTieState G C, surfaceStep s₁ s₂ → core s₂ = core s₁
  niche_preserves_core :
    ∀ s₁ s₂ : BowTieState G C, nicheStep s₁ s₂ → core s₂ = core s₁

namespace BowTieSystem

/-- Membership in the conserved bow-tie core knot `I⁻¹(I₀)`. -/
def InCore {G : Type u} {C : Type v} {I : Type w}
    (sys : BowTieSystem G C I) (s : BowTieState G C) : Prop :=
  sys.core s = sys.i0

/-- **Lean Conservative Regime Step:** restricts evolution to surface moves
    that keep the middle constraint layer fixed (`s₂.middle = s₁.middle`) and
    enforce zero neutral slack (`fitness s₁ ≤ fitness s₂`). -/
def LeanConservativeStep {G : Type u} {C : Type v} {I : Type w}
    (sys : BowTieSystem G C I) (s₁ s₂ : BowTieState G C) : Prop :=
  sys.surfaceStep s₁ s₂ ∧ s₂.middle = s₁.middle ∧ sys.fitness s₁ ≤ sys.fitness s₂

/-- **Open Ecosystem Regime Step (Slack `ε`):** permits both surface plasticity
    and middle-layer niche construction (`C_t → C_{t+1}`), allowing neutral
    drift within tolerance `ε` (`fitness s₁ ≤ fitness s₂ + ε`). -/
def OpenEcosystemStep {G : Type u} {C : Type v} {I : Type w}
    (sys : BowTieSystem G C I) (eps : Nat) (s₁ s₂ : BowTieState G C) : Prop :=
  (sys.surfaceStep s₁ s₂ ∨ sys.nicheStep s₁ s₂) ∧ sys.fitness s₁ ≤ sys.fitness s₂ + eps

/-- Multi-step reachability under `LeanConservativeRegime`. -/
inductive LeanConservativeRegime {G : Type u} {C : Type v} {I : Type w}
    (sys : BowTieSystem G C I) (s₀ : BowTieState G C) : BowTieState G C → Prop where
  | refl : LeanConservativeRegime sys s₀ s₀
  | step {s₁ s₂ : BowTieState G C} :
      LeanConservativeRegime sys s₀ s₁ →
      sys.LeanConservativeStep s₁ s₂ →
      LeanConservativeRegime sys s₀ s₂

/-- Multi-step reachability under `OpenEcosystemRegime` with neutral slack `ε`. -/
inductive OpenEcosystemRegime {G : Type u} {C : Type v} {I : Type w}
    (sys : BowTieSystem G C I) (eps : Nat) (s₀ : BowTieState G C) : BowTieState G C → Prop where
  | refl : OpenEcosystemRegime sys eps s₀ s₀
  | step {s₁ s₂ : BowTieState G C} :
      OpenEcosystemRegime sys eps s₀ s₁ →
      sys.OpenEcosystemStep eps s₁ s₂ →
      OpenEcosystemRegime sys eps s₀ s₂

/-- **Bow-Tie Core Invariance Under Arbitrary Plasticity and Niche Construction:**
    every state reachable in `OpenEcosystemRegime` from a core-valid seed
    preserves `core s = i0` regardless of surface plasticity or middle-layer drift. -/
theorem bowTie_core_invariant_open {G : Type u} {C : Type v} {I : Type w}
    (sys : BowTieSystem G C I) (eps : Nat) {s₀ s : BowTieState G C}
    (h0 : sys.InCore s₀) (hReach : sys.OpenEcosystemRegime eps s₀ s) :
    sys.InCore s := by
  induction hReach with
  | refl => exact h0
  | step _ hStep ih =>
    unfold InCore at *
    cases hStep.1 with
    | inl hSurf => exact (sys.surface_preserves_core _ _ hSurf).trans ih
    | inr hNiche => exact (sys.niche_preserves_core _ _ hNiche).trans ih

/-- **Conservative Regime Core & Middle-Layer Rigidity:** every state reachable
    under `LeanConservativeRegime` preserves `core = i0`, freezes the middle
    constraint layer (`s.middle = s₀.middle`), and never drops below initial fitness. -/
theorem leanConservative_preserves_core_middle_fitness {G : Type u} {C : Type v} {I : Type w}
    (sys : BowTieSystem G C I) {s₀ s : BowTieState G C}
    (h0 : sys.InCore s₀) (hReach : sys.LeanConservativeRegime s₀ s) :
    sys.InCore s ∧ s.middle = s₀.middle ∧ sys.fitness s₀ ≤ sys.fitness s := by
  induction hReach with
  | refl => exact ⟨h0, rfl, Nat.le_refl _⟩
  | step _ hStep ih =>
    refine ⟨?_, ?_, ?_⟩
    · unfold InCore at *
      exact (sys.surface_preserves_core _ _ hStep.1).trans ih.1
    · exact hStep.2.1.trans ih.2.1
    · have hFit := hStep.2.2
      have hPrev := ih.2.2
      omega

/-- **Regime Containment (`LeanConservative ⊆ OpenEcosystem`):** every
    conservative trajectory is admitted inside `OpenEcosystemRegime` for any `ε`. -/
theorem leanConservative_embeds_in_open {G : Type u} {C : Type v} {I : Type w}
    (sys : BowTieSystem G C I) (eps : Nat) {s₀ s : BowTieState G C}
    (hReach : sys.LeanConservativeRegime s₀ s) :
    sys.OpenEcosystemRegime eps s₀ s := by
  induction hReach with
  | refl => exact OpenEcosystemRegime.refl
  | step _ hStep ih =>
    apply OpenEcosystemRegime.step ih
    refine ⟨Or.inl hStep.1, ?_⟩
    have hFit := hStep.2.2
    omega

/-- **Monotonicity in Neutral Slack `ε`:** enlarging neutral drift tolerance
    `ε₁ ≤ ε₂` monotonically preserves all reachable bow-tie states. -/
theorem openEcosystem_mono_slack {G : Type u} {C : Type v} {I : Type w}
    (sys : BowTieSystem G C I) {eps₁ eps₂ : Nat} (hEps : eps₁ ≤ eps₂)
    {s₀ s : BowTieState G C} (hReach : sys.OpenEcosystemRegime eps₁ s₀ s) :
    sys.OpenEcosystemRegime eps₂ s₀ s := by
  induction hReach with
  | refl => exact OpenEcosystemRegime.refl
  | step _ hStep ih =>
    apply OpenEcosystemRegime.step ih
    refine ⟨hStep.1, ?_⟩
    have hFit := hStep.2
    omega

end BowTieSystem

/-! ## 2. Strict Reachability Separation: Zero-Slack Filtering vs. Neutral-Drift Exaptation -/

def sAncestral : BowTieState (Nat × Bool) Nat := ⟨(0, true), 0⟩
def sBridge : BowTieState (Nat × Bool) Nat := ⟨(1, true), 1⟩
def sExapted : BowTieState (Nat × Bool) Nat := ⟨(2, true), 1⟩

/-- Concrete bow-tie exaptation landscape:
    - `sAncestral = ⟨(0, true), 0⟩` has fitness `2` on middle constraint `0`;
    - `sBridge    = ⟨(1, true), 1⟩` has fitness `1` (neutral drift dip of `1`,
      niche-constructing middle constraint `0 → 1`);
    - `sExapted   = ⟨(2, true), 1⟩` has fitness `4` (unlocked via surface
      plasticity once middle constraint `1` is established). -/
def exaptationBowTie : BowTieSystem (Nat × Bool) Nat Bool where
  core := fun s => s.surface.2
  i0 := true
  fitness := fun s =>
    if s = sAncestral then 2
    else if s = sBridge then 1
    else if s = sExapted then 4
    else 0
  surfaceStep := fun s₁ s₂ => s₁ = sBridge ∧ s₂ = sExapted
  nicheStep := fun s₁ s₂ => s₁ = sAncestral ∧ s₂ = sBridge
  surface_preserves_core := by
    intro s₁ s₂ ⟨h1, h2⟩
    subst h1
    subst h2
    rfl
  niche_preserves_core := by
    intro s₁ s₂ ⟨h1, h2⟩
    subst h1
    subst h2
    rfl

private theorem exaptation_zero_slack_trapped {s : BowTieState (Nat × Bool) Nat}
    (hReach : exaptationBowTie.OpenEcosystemRegime 0 sAncestral s) :
    s = sAncestral := by
  induction hReach with
  | refl => rfl
  | step _ hStep ih =>
    rw [ih] at hStep
    cases hStep.1 with
    | inl hSurf =>
      exact absurd hSurf.1 (by decide)
    | inr hNiche =>
      have hFit := hStep.2
      rw [hNiche.2] at hFit
      exact absurd hFit (by decide)

/-- **Strict Reachability Separation Theorem (Zero-Slack Binary Filtering vs.
    Neutral-Drift Exaptation):**
    1. `sExapted` is unreachable under `LeanConservativeRegime` (fixed middle layer);
    2. `sExapted` is ALSO unreachable under `OpenEcosystemRegime` with zero
       neutral slack (`ε = 0`);
    3. `sExapted` IS reachable under `OpenEcosystemRegime` with neutral slack
       `ε = 1`, while strictly preserving the bow-tie core invariant `I₀ = true`. -/
theorem strict_separation_zero_slack_vs_exaptation :
    ¬ exaptationBowTie.LeanConservativeRegime sAncestral sExapted ∧
    ¬ exaptationBowTie.OpenEcosystemRegime 0 sAncestral sExapted ∧
    exaptationBowTie.OpenEcosystemRegime 1 sAncestral sExapted ∧
    exaptationBowTie.InCore sExapted := by
  have hStep1 : exaptationBowTie.OpenEcosystemStep 1 sAncestral sBridge :=
    ⟨Or.inr ⟨rfl, rfl⟩, by decide⟩
  have hStep2 : exaptationBowTie.OpenEcosystemStep 1 sBridge sExapted :=
    ⟨Or.inl ⟨rfl, rfl⟩, by decide⟩
  have hOpen1 : exaptationBowTie.OpenEcosystemRegime 1 sAncestral sExapted :=
    BowTieSystem.OpenEcosystemRegime.step
      (BowTieSystem.OpenEcosystemRegime.step BowTieSystem.OpenEcosystemRegime.refl hStep1)
      hStep2
  refine ⟨?_, ?_, hOpen1, rfl⟩
  · intro hCons
    have hMid := (exaptationBowTie.leanConservative_preserves_core_middle_fitness
      (by rfl : exaptationBowTie.InCore sAncestral) hCons).2.1
    exact absurd hMid (by decide)
  · intro hZero
    have hEq := exaptation_zero_slack_trapped hZero
    exact absurd hEq (by decide)

/-! ## 3. Digital Community Fork-Merge Protocol Evolution -/

/-- Branching protocol evolution and compatibility-guarded merge operator over
    a `BowTieSystem`. -/
structure DigitalCommunityForkMerge (G : Type u) (C : Type v) (I : Type w) where
  system : BowTieSystem G C I
  compatible : BowTieState G C → BowTieState G C → Prop
  merge : BowTieState G C → BowTieState G C → BowTieState G C
  merge_preserves_core :
    ∀ a b : BowTieState G C,
      system.InCore a → system.InCore b → compatible a b → system.InCore (merge a b)

/-- **Fork-Merge Invariant Preservation Theorem:** if two community protocol
    branches `branchA` and `branchB` fork from a core-valid ancestor `base`,
    evolve independently inside `OpenEcosystemRegime` (with potentially
    different neutral slacks `epsA`, `epsB`), and satisfy `compatible`, then
    BOTH branches AND their merged protocol state preserve the conserved
    bow-tie core invariant `I₀`. -/
theorem DigitalCommunityForkMerge.forkMerge_preserves_core_invariant
    {G : Type u} {C : Type v} {I : Type w}
    (fm : DigitalCommunityForkMerge G C I)
    {base branchA branchB : BowTieState G C}
    {epsA epsB : Nat}
    (hBase : fm.system.InCore base)
    (hForkA : fm.system.OpenEcosystemRegime epsA base branchA)
    (hForkB : fm.system.OpenEcosystemRegime epsB base branchB)
    (hCompat : fm.compatible branchA branchB) :
    fm.system.InCore branchA ∧
    fm.system.InCore branchB ∧
    fm.system.InCore (fm.merge branchA branchB) := by
  have hCoreA : fm.system.InCore branchA := fm.system.bowTie_core_invariant_open epsA hBase hForkA
  have hCoreB : fm.system.InCore branchB := fm.system.bowTie_core_invariant_open epsB hBase hForkB
  exact ⟨hCoreA, hCoreB, fm.merge_preserves_core branchA branchB hCoreA hCoreB hCompat⟩

/-- Concrete community fork-merge operator combining surface version (max) and
    middle protocol version (max) whenever both branches preserve `core = true`. -/
def exaptationForkMerge : DigitalCommunityForkMerge (Nat × Bool) Nat Bool where
  system := exaptationBowTie
  compatible := fun a b => a.surface.2 = true ∧ b.surface.2 = true
  merge := fun a b =>
    ⟨(if a.surface.1 ≤ b.surface.1 then b.surface.1 else a.surface.1,
      a.surface.2 && b.surface.2),
     if a.middle ≤ b.middle then b.middle else a.middle⟩
  merge_preserves_core := by
    intro a b hA hB _
    change (a.surface.2 && b.surface.2) = true
    have ha : a.surface.2 = true := hA
    have hb : b.surface.2 = true := hB
    rw [ha, hb]
    rfl

/-- Concrete verified fork-merge witness on `exaptationBowTie`: an unchanged
    conservative branch (`sAncestral`) and an exapted open-ecosystem branch
    (`sExapted`) merge compatibly while preserving `core = true`. -/
theorem community_forkMerge_verified_witness :
    exaptationForkMerge.system.InCore (exaptationForkMerge.merge sAncestral sExapted) ∧
    (exaptationForkMerge.merge sAncestral sExapted) = sExapted := by
  have hStep1 : exaptationBowTie.OpenEcosystemStep 1 sAncestral sBridge :=
    ⟨Or.inr ⟨rfl, rfl⟩, by decide⟩
  have hStep2 : exaptationBowTie.OpenEcosystemStep 1 sBridge sExapted :=
    ⟨Or.inl ⟨rfl, rfl⟩, by decide⟩
  have hForkB : exaptationBowTie.OpenEcosystemRegime 1 sAncestral sExapted :=
    BowTieSystem.OpenEcosystemRegime.step
      (BowTieSystem.OpenEcosystemRegime.step BowTieSystem.OpenEcosystemRegime.refl hStep1)
      hStep2
  have hPres := exaptationForkMerge.forkMerge_preserves_core_invariant
    (base := sAncestral) (branchA := sAncestral) (branchB := sExapted)
    (epsA := 0) (epsB := 1)
    rfl BowTieSystem.OpenEcosystemRegime.refl hForkB ⟨rfl, rfl⟩
  exact ⟨hPres.2.2, by decide⟩

end Noetarium.Social

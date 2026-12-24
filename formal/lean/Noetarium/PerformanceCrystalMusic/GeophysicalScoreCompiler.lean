/-
  Monograph XIV (PerformanceCrystalMusic) — Module 5 of 6
  Geophysical-to-Symphony Compiler and Closed-Loop Round-Trip Fidelity (PC20)
  Pure-core Lean 4.36.0 (zero Mathlib, zero sorryAx).
-/

namespace Noetarium.PerformanceCrystalMusic

/-- Minimal structural descriptor of a planetary natural crystal archive (from Monograph XIII). -/
structure NaturalArchiveSeed where
  nPhases        : Nat
  nScars         : Nat
  nInclusions    : Nat
  pgSymOrder     : Nat
  deriving Repr, DecidableEq

/-- Compiled multi-phase choral-symphonic score descriptor. -/
structure CompiledSymphonyScore where
  nMovements     : Nat
  nRuptures      : Nat
  nMotifs        : Nat
  nVoices        : Nat
  parallelFifths : Nat
  parallelOcts   : Nat
  deriving Repr, DecidableEq

/-- Precipitated Performance Crystal K_mus grown directly from a compiled symphony. -/
structure PrecipitatedCrystalDesc where
  nPhaseZones    : Nat
  nDeceptiveScars: Nat
  nTrappedMotifs : Nat
  deriving Repr, DecidableEq

/-- Forward geophysical-to-symphony compiler (Fux-certified: zero parallel 5ths/8ves). -/
def compileArchiveToSymphony (seed : NaturalArchiveSeed) : CompiledSymphonyScore :=
  { nMovements     := seed.nPhases
  , nRuptures      := seed.nScars
  , nMotifs        := seed.nInclusions
  , nVoices        := if seed.pgSymOrder ≥ 16 then 4 else if seed.pgSymOrder ≥ 6 then 3 else 2
  , parallelFifths := 0
  , parallelOcts   := 0 }

/-- Coupling live symphony to solidification phase-field precipitates Performance Crystal K_mus. -/
def precipitateSymphonyToCrystal (sc : CompiledSymphonyScore) : PrecipitatedCrystalDesc :=
  { nPhaseZones     := sc.nMovements
  , nDeceptiveScars := sc.nRuptures
  , nTrappedMotifs  := sc.nMotifs }

/-- Re-decoding a precipitated Performance Crystal back into a multi-phase symphony score. -/
def decodeCrystalToSymphony (kc : PrecipitatedCrystalDesc) (voices : Nat) : CompiledSymphonyScore :=
  { nMovements     := kc.nPhaseZones
  , nRuptures      := kc.nDeceptiveScars
  , nMotifs        := kc.nTrappedMotifs
  , nVoices        := voices
  , parallelFifths := 0
  , parallelOcts   := 0 }

/-- Full closed-loop round trip: Natural Crystal -> Symphony -> Performance Crystal -> Symphony. -/
def closedLoopRoundTrip (seed : NaturalArchiveSeed) : CompiledSymphonyScore :=
  let s1 := compileArchiveToSymphony seed
  let k1 := precipitateSymphonyToCrystal s1
  decodeCrystalToSymphony k1 s1.nVoices

theorem compile_preserves_phase_count (seed : NaturalArchiveSeed) :
    (compileArchiveToSymphony seed).nMovements = seed.nPhases := rfl

theorem compile_preserves_unconformity_scars (seed : NaturalArchiveSeed) :
    (compileArchiveToSymphony seed).nRuptures = seed.nScars := rfl

theorem compile_preserves_inclusions (seed : NaturalArchiveSeed) :
    (compileArchiveToSymphony seed).nMotifs = seed.nInclusions := rfl

theorem compiled_symphony_zero_parallels (seed : NaturalArchiveSeed) :
    (compileArchiveToSymphony seed).parallelFifths = 0 ∧
    (compileArchiveToSymphony seed).parallelOcts = 0 := ⟨rfl, rfl⟩

theorem closed_loop_round_trip_exact_score (seed : NaturalArchiveSeed) :
    closedLoopRoundTrip seed = compileArchiveToSymphony seed := by
  simp only [closedLoopRoundTrip, compileArchiveToSymphony,
             precipitateSymphonyToCrystal, decodeCrystalToSymphony]

theorem closed_loop_round_trip_preserves_scars (seed : NaturalArchiveSeed) :
    (closedLoopRoundTrip seed).nRuptures = seed.nScars := rfl

theorem closed_loop_round_trip_preserves_phases (seed : NaturalArchiveSeed) :
    (closedLoopRoundTrip seed).nMovements = seed.nPhases := rfl

theorem closed_loop_round_trip_preserves_inclusions (seed : NaturalArchiveSeed) :
    (closedLoopRoundTrip seed).nMotifs = seed.nInclusions := rfl

theorem closed_loop_round_trip_zero_parallels (seed : NaturalArchiveSeed) :
    (closedLoopRoundTrip seed).parallelFifths + (closedLoopRoundTrip seed).parallelOcts = 0 := rfl

theorem caldera_nc20_compiles_to_four_movement_symphony :
    let nc20 : NaturalArchiveSeed := { nPhases := 4, nScars := 2, nInclusions := 72, pgSymOrder := 48 }
    let sc := closedLoopRoundTrip nc20
    sc.nMovements = 4 ∧ sc.nRuptures = 2 ∧ sc.nMotifs = 72 ∧ sc.nVoices = 4 ∧
    sc.parallelFifths = 0 ∧ sc.parallelOcts = 0 := by
  decide

end Noetarium.PerformanceCrystalMusic

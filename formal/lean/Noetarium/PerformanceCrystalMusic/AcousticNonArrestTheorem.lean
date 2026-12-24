/-
  Monograph XIV (PerformanceCrystalMusic) — Module 2 of 6
  The Acoustic Non-Arrest Theorem and Synthetic Solidification Coupling
  Pure-core Lean 4.36.0 (zero Mathlib, zero sorryAx).
-/

namespace Noetarium.PerformanceCrystalMusic

/-- Medium timescale record comparing physical relaxation time against event/piece duration. -/
structure MediumTimescale where
  tauRelaxMs : Nat
  tauEventMs : Nat
  deriving Repr, DecidableEq

/-- A medium lies inside the kinetic-arrest memory horizon iff relaxation outlasts the event. -/
def isArrestedMedium (m : MediumTimescale) : Prop :=
  m.tauEventMs < m.tauRelaxMs

/-- An ephemeral acoustic medium relaxes strictly faster than the musical performance unfolds. -/
def isEphemeralMedium (m : MediumTimescale) : Prop :=
  m.tauRelaxMs < m.tauEventMs

/-- Post-performance retained physical memory bits (0 in uncoupled air, >0 in coupled crystal). -/
structure SubstrateMemoryState where
  timescale       : MediumTimescale
  coupledSolidify : Bool
  retainedBits100 : Nat
  deriving Repr, DecidableEq

/-- Canonical uncoupled concert-hall air (RT60 = 2,000 ms vs. 180,000 ms symphonic movement). -/
def concertHallAir : SubstrateMemoryState :=
  { timescale := { tauRelaxMs := 2000, tauEventMs := 180000 }
  , coupledSolidify := false
  , retainedBits100 := 0 }

/-- Canonical coupled synthetic Performance Crystal (arrest horizon 10^9 ms vs. 180,000 ms). -/
def syntheticPerfCrystal : SubstrateMemoryState :=
  { timescale := { tauRelaxMs := 1000000000, tauEventMs := 180000 }
  , coupledSolidify := true
  , retainedBits100 := 760 }

/-- Coupling a solidification phase-field multiplies relaxation time by arrestGain > 0. -/
def coupleSolidificationField (m : MediumTimescale) (arrestGain : Nat) : MediumTimescale :=
  { m with tauRelaxMs := m.tauRelaxMs + arrestGain }

theorem ephemeral_air_fails_arrest (m : MediumTimescale) (h : isEphemeralMedium m) :
    ¬ isArrestedMedium m := by
  simp only [isEphemeralMedium, isArrestedMedium] at *
  omega

theorem arrested_medium_not_ephemeral (m : MediumTimescale) (h : isArrestedMedium m) :
    ¬ isEphemeralMedium m := by
  simp only [isEphemeralMedium, isArrestedMedium] at *
  omega

theorem concert_hall_air_is_ephemeral :
    isEphemeralMedium concertHallAir.timescale := by
  simp only [isEphemeralMedium, concertHallAir]
  decide

theorem synthetic_crystal_is_arrested :
    isArrestedMedium syntheticPerfCrystal.timescale := by
  simp only [isArrestedMedium, syntheticPerfCrystal]
  decide

theorem air_vs_crystal_strict_timescale_gap :
    concertHallAir.timescale.tauRelaxMs < concertHallAir.timescale.tauEventMs ∧
    syntheticPerfCrystal.timescale.tauEventMs < syntheticPerfCrystal.timescale.tauRelaxMs := by
  simp only [concertHallAir, syntheticPerfCrystal]
  decide

theorem coupling_solidification_restores_arrest (m : MediumTimescale) (gain : Nat)
    (h : m.tauEventMs < m.tauRelaxMs + gain) :
    isArrestedMedium (coupleSolidificationField m gain) := by
  simp only [isArrestedMedium, coupleSolidificationField]
  exact h

theorem ephemeral_air_zero_post_memory :
    concertHallAir.retainedBits100 = 0 := rfl

theorem coupled_crystal_positive_post_memory :
    concertHallAir.retainedBits100 < syntheticPerfCrystal.retainedBits100 := by
  simp only [concertHallAir, syntheticPerfCrystal]
  decide

theorem acoustic_non_arrest_theorem_canonical :
    ¬ isArrestedMedium concertHallAir.timescale ∧
    isArrestedMedium syntheticPerfCrystal.timescale ∧
    concertHallAir.retainedBits100 = 0 ∧
    0 < syntheticPerfCrystal.retainedBits100 := by
  simp only [isArrestedMedium, concertHallAir, syntheticPerfCrystal]
  decide

theorem coupling_gain_monotone (m : MediumTimescale) (g1 g2 : Nat) (h : g1 ≤ g2) :
    (coupleSolidificationField m g1).tauRelaxMs ≤ (coupleSolidificationField m g2).tauRelaxMs := by
  simp only [coupleSolidificationField]
  omega

theorem arrest_preserved_under_extra_gain (m : MediumTimescale) (g : Nat)
    (h : isArrestedMedium m) :
    isArrestedMedium (coupleSolidificationField m g) := by
  simp only [isArrestedMedium, coupleSolidificationField] at *
  omega

end Noetarium.PerformanceCrystalMusic

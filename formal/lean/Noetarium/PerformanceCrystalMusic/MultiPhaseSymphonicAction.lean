/-
  Monograph XIV (PerformanceCrystalMusic) — Module 1 of 6
  Multi-Phase Choral-Symphonic Group-Field Actions and Harmonic Gauge Switching
  Pure-core Lean 4.36.0 (zero Mathlib, zero sorryAx).
-/

namespace Noetarium.PerformanceCrystalMusic

/-- Four coupled ensemble choirs inside a multi-phase choral-symphonic GFT action. -/
structure SymphonicAction where
  sStrings : Int
  sWinds   : Int
  sBrass   : Int
  sChorus  : Int
  sInt     : Int
  deriving Repr, DecidableEq

/-- Total coupled choral-symphonic action functional. -/
def totalSymphonicAction (a : SymphonicAction) : Int :=
  a.sStrings + a.sWinds + a.sBrass + a.sChorus + a.sInt

/-- Additive reference pitch/transposition gauge shift on the string/orchestral floor. -/
def shiftSymphonicGauge (c : Int) (a : SymphonicAction) : SymphonicAction :=
  { a with sStrings := a.sStrings + c }

/-- Four harmonic modal gauges aligned one-to-one with Monograph XIII's volcanic phases. -/
inductive MultiPhaseGauge
  | plutonicDorian
  | rechargePhrygian
  | eruptiveOctatonic
  | quenchLydian
  deriving Repr, DecidableEq

def gaugePhaseRank : MultiPhaseGauge -> Nat
  | .plutonicDorian    => 0
  | .rechargePhrygian  => 1
  | .eruptiveOctatonic => 2
  | .quenchLydian      => 3

def nextPhaseGauge : MultiPhaseGauge -> MultiPhaseGauge
  | .plutonicDorian    => .rechargePhrygian
  | .rechargePhrygian  => .eruptiveOctatonic
  | .eruptiveOctatonic => .quenchLydian
  | .quenchLydian      => .quenchLydian

def gaugeOfRank : Nat -> MultiPhaseGauge
  | 0 => .plutonicDorian
  | 1 => .rechargePhrygian
  | 2 => .eruptiveOctatonic
  | _ => .quenchLydian

/-- Directed pitch interval modulo octave equivalence (12 semitones). -/
def intervalMod12 (p1 p2 : Nat) : Nat :=
  if p2 >= p1 then (p2 - p1) % 12 else (p1 - p2) % 12

theorem symphonic_action_decomposes (a : SymphonicAction) :
    totalSymphonicAction a - (a.sStrings + a.sWinds + a.sBrass + a.sChorus) = a.sInt := by
  simp only [totalSymphonicAction]
  omega

theorem nonzero_choir_coupling_breaks_factorization (a : SymphonicAction) (h : a.sInt ≠ 0) :
    totalSymphonicAction a ≠ a.sStrings + a.sWinds + a.sBrass + a.sChorus := by
  simp only [totalSymphonicAction]
  omega

theorem symphonic_gauge_shift_preserves_gap (a1 a2 : SymphonicAction) (c : Int) :
    totalSymphonicAction (shiftSymphonicGauge c a1) -
      totalSymphonicAction (shiftSymphonicGauge c a2) =
    totalSymphonicAction a1 - totalSymphonicAction a2 := by
  simp only [totalSymphonicAction, shiftSymphonicGauge]
  omega

theorem phase_gauge_rank_monotone (g : MultiPhaseGauge) :
    gaugePhaseRank g ≤ gaugePhaseRank (nextPhaseGauge g) := by
  cases g <;> decide

theorem phase_gauge_quench_fixed_point :
    nextPhaseGauge .quenchLydian = .quenchLydian := rfl

theorem four_phase_symphony_reaches_quench (g : MultiPhaseGauge) :
    nextPhaseGauge (nextPhaseGauge (nextPhaseGauge g)) = .quenchLydian := by
  cases g <;> rfl

theorem gauge_rank_left_inverse (g : MultiPhaseGauge) :
    gaugeOfRank (gaugePhaseRank g) = g := by
  cases g <;> rfl

theorem octave_transposition_invariant_interval (p1 p2 k : Nat) :
    intervalMod12 (p1 + 12 * k) (p2 + 12 * k) = intervalMod12 p1 p2 := by
  simp only [intervalMod12]
  split <;> split <;> omega

theorem fux_firewall_zero_parallels_additive (p1 p2 : Nat) (h1 : p1 = 0) (h2 : p2 = 0) :
    p1 + p2 = 0 := by
  omega

theorem polyphonic_four_choir_positive : (4 : Nat) > 0 := by decide

theorem symphonic_gauge_shift_compose (a : SymphonicAction) (c1 c2 : Int) :
    shiftSymphonicGauge c2 (shiftSymphonicGauge c1 a) = shiftSymphonicGauge (c1 + c2) a := by
  simp only [shiftSymphonicGauge]
  congr 1
  omega

end Noetarium.PerformanceCrystalMusic

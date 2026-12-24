/-!
# Monograph XIII, Module 1: Multi-Heterogeneous Earth-System Coupled GFT/QFT Actions
Pure-core, zero-Mathlib Lean 4.36.0 formalization of five coupled planetary
dynamical sectors (Thermal, Mechanical/Baric, Chemical, Volatile/Atmospheric,
and Crystallographic Phase-Field) united in a single non-equilibrium action S.
-/

namespace Noetarium.NaturalCrystalMemory

/-- Five-sector heterogeneous Earth-system action plus cross-sector coupling. -/
structure EarthSystemAction where
  sTherm : Int
  sMech  : Int
  sChem  : Int
  sVol   : Int
  sCryst : Int
  sInt   : Int
  deriving DecidableEq, Repr

/-- Total integrated non-equilibrium action S = sum_i S_i + S_int. -/
def totalEarthAction (a : EarthSystemAction) : Int :=
  a.sTherm + a.sMech + a.sChem + a.sVol + a.sCryst + a.sInt

/-- Additive uncoupled sector sum sum_i S_i. -/
def uncoupledSectorSum (a : EarthSystemAction) : Int :=
  a.sTherm + a.sMech + a.sChem + a.sVol + a.sCryst

/-- Boundary gauge shift on the thermal-reference zero point. -/
def shiftEarthGauge (c : Int) (a : EarthSystemAction) : EarthSystemAction :=
  ⟨a.sTherm + c, a.sMech, a.sChem, a.sVol, a.sCryst, a.sInt⟩

/-- Relative action gap governing path-probability ratios across volcanic trajectories. -/
def earthActionGap (a1 a2 : EarthSystemAction) : Int :=
  totalEarthAction a1 - totalEarthAction a2

/-- Volcanic phase transition regime labels. -/
inductive MultiPhaseRegime where
  | plutonicCooling  : MultiPhaseRegime
  | magmaRecharge    : MultiPhaseRegime
  | explosiveDegas   : MultiPhaseRegime
  | quenchingArrest  : MultiPhaseRegime
  deriving DecidableEq, Repr

/-- Canonical chronological volcanic phase transition step. -/
def nextVolcanicPhase : MultiPhaseRegime → MultiPhaseRegime
  | .plutonicCooling => .magmaRecharge
  | .magmaRecharge   => .explosiveDegas
  | .explosiveDegas  => .quenchingArrest
  | .quenchingArrest => .quenchingArrest

/-- Phase index (0..3) measuring progression toward kinetic arrest. -/
def phaseRank : MultiPhaseRegime → Nat
  | .plutonicCooling => 0
  | .magmaRecharge   => 1
  | .explosiveDegas  => 2
  | .quenchingArrest => 3

theorem earth_action_interaction_residual (a : EarthSystemAction) :
    totalEarthAction a - uncoupledSectorSum a = a.sInt := by
  simp [totalEarthAction, uncoupledSectorSum]
  omega

theorem uncoupled_earth_action_exact (t m ch v cr : Int) :
    totalEarthAction ⟨t, m, ch, v, cr, 0⟩ = uncoupledSectorSum ⟨t, m, ch, v, cr, 0⟩ := by
  simp [totalEarthAction, uncoupledSectorSum]

theorem earth_gauge_shift_preserves_gap (c : Int) (a1 a2 : EarthSystemAction) :
    earthActionGap (shiftEarthGauge c a1) (shiftEarthGauge c a2) = earthActionGap a1 a2 := by
  simp [earthActionGap, shiftEarthGauge, totalEarthAction]
  omega

theorem earth_gauge_compose (c1 c2 : Int) (a : EarthSystemAction) :
    shiftEarthGauge c2 (shiftEarthGauge c1 a) = shiftEarthGauge (c1 + c2) a := by
  cases a
  simp [shiftEarthGauge]
  omega

theorem earth_gauge_inverse (c : Int) (a : EarthSystemAction) :
    shiftEarthGauge (-c) (shiftEarthGauge c a) = a := by
  cases a
  simp [shiftEarthGauge]
  omega

theorem volcanic_phase_monotone (p : MultiPhaseRegime) :
    phaseRank p ≤ phaseRank (nextVolcanicPhase p) := by
  cases p <;> decide

theorem volcanic_phase_arrest_fixed_point :
    nextVolcanicPhase .quenchingArrest = .quenchingArrest := rfl

theorem volcanic_four_step_reaches_arrest (p : MultiPhaseRegime) :
    nextVolcanicPhase (nextVolcanicPhase (nextVolcanicPhase p)) = .quenchingArrest := by
  cases p <;> rfl

theorem earth_action_gap_antisymmetric (a1 a2 : EarthSystemAction) :
    earthActionGap a1 a2 + earthActionGap a2 a1 = 0 := by
  simp [earthActionGap]
  omega

theorem earth_action_gap_transitive (a1 a2 a3 : EarthSystemAction) :
    earthActionGap a1 a2 + earthActionGap a2 a3 = earthActionGap a1 a3 := by
  simp [earthActionGap]
  omega

theorem coupled_action_nonzero_interaction_breaks_factorization (a : EarthSystemAction)
    (h : a.sInt ≠ 0) : totalEarthAction a ≠ uncoupledSectorSum a := by
  simp [totalEarthAction, uncoupledSectorSum]
  omega

end Noetarium.NaturalCrystalMemory

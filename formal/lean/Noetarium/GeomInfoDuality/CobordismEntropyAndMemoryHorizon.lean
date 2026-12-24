/-!
# Monograph XII, Module 5: Cobordism Entropy Production and Kinetic-Arrest Horizons
Pure-core, zero-Mathlib Lean 4.36.0 formalization of the Stochastic Second
Law with Information Flow, Landauer thermodynamic memory-write budgets,
Stefan growth vs. resorption cobordism monotonicity, and kinetic-arrest
timescale-separation horizons.
-/

namespace Noetarium.GeomInfoDuality

/-- Non-equilibrium entropy budget of a coupled environment + stabilizer system. -/
structure EntropyMemoryBudget where
  sigmaEnv   : Int  -- Environment entropy production (scaled units)
  deltaSK    : Int  -- Stabilizer entropy change (typically negative when ordered)
  infoLocked : Nat  -- Mutual information locked into stabilizer K
  deriving DecidableEq, Repr

/-- Generalized Second Law holds when Sigma_env + Delta S_K >= 0. -/
def satisfiesSecondLaw (b : EntropyMemoryBudget) : Prop :=
  0 ≤ b.sigmaEnv + b.deltaSK

/-- Landauer memory-write budget holds when Sigma_env >= infoLocked. -/
def satisfiesLandauerWrite (b : EntropyMemoryBudget) : Prop :=
  (b.infoLocked : Int) ≤ b.sigmaEnv

/-- Timescale-separation triple (tau_melt, tau_event, tau_solid) certifying kinetic arrest. -/
structure KineticArrestRegime where
  tauMelt  : Nat
  tauEvent : Nat
  tauSolid : Nat
  deriving DecidableEq, Repr

/-- Strictly arrested memory horizon: tau_melt < tau_event < tau_solid. -/
def isArrestedHorizon (r : KineticArrestRegime) : Prop :=
  r.tauMelt < r.tauEvent ∧ r.tauEvent < r.tauSolid

/-- Discrete Stefan interface steps: positive = growth, negative = resorption shock. -/
def netCrystalRadius : List Int → Int
  | []     => 0
  | v :: r => v + netCrystalRadius r

/-- Cumulative non-erasing interface activity sum |v_t|. -/
def totalInterfaceAction : List Int → Nat
  | []     => 0
  | v :: r => v.natAbs + totalInterfaceAction r

/-- Resorption shock count (number of steps with v_t < 0). -/
def resorptionCount : List Int → Nat
  | []     => 0
  | v :: r => (if v < 0 then 1 else 0) + resorptionCount r

theorem ordering_requires_env_dissipation (b : EntropyMemoryBudget)
    (h2 : satisfiesSecondLaw b) (hOrd : b.deltaSK < 0) :
    0 < b.sigmaEnv := by
  unfold satisfiesSecondLaw at h2
  omega

theorem landauer_write_implies_nonneg_dissipation (b : EntropyMemoryBudget)
    (hL : satisfiesLandauerWrite b) : 0 ≤ b.sigmaEnv := by
  unfold satisfiesLandauerWrite at hL
  omega

theorem pure_growth_preserves_radius_action_equality (vs : List Nat) :
    netCrystalRadius (vs.map Int.ofNat) = (totalInterfaceAction (vs.map Int.ofNat) : Int) := by
  induction vs with
  | nil => rfl
  | cons n tl ih =>
    simp [netCrystalRadius, totalInterfaceAction, ih]

theorem pure_growth_zero_resorptions (vs : List Nat) :
    resorptionCount (vs.map Int.ofNat) = 0 := by
  induction vs with
  | nil => rfl
  | cons n tl ih =>
    simp [resorptionCount, ih]

theorem resorption_strictly_below_total_action (g s : Nat) (hs : 0 < s) :
    netCrystalRadius [(g : Int), -(s : Int)] < (totalInterfaceAction [(g : Int), -(s : Int)] : Int) := by
  simp [netCrystalRadius, totalInterfaceAction]
  omega

theorem exact_resorption_cancels_radius_keeps_history (g : Nat) (hg : 0 < g) :
    netCrystalRadius [(g : Int), -(g : Int)] = 0 ∧
    totalInterfaceAction [(g : Int), -(g : Int)] = 2 * g ∧
    resorptionCount [(g : Int), -(g : Int)] = 1 := by
  refine ⟨?_, ?_, ?_⟩
  · simp [netCrystalRadius]; omega
  · simp [totalInterfaceAction]; omega
  · simp only [resorptionCount]
    have h1 : ¬ ((g : Int) < 0) := by omega
    simp [h1]; omega

theorem arrested_horizon_strict_separation (r : KineticArrestRegime)
    (h : isArrestedHorizon r) : r.tauMelt < r.tauSolid := by
  exact Nat.lt_trans h.1 h.2

theorem volcanic_plagioclase_arrest_witness :
    isArrestedHorizon ⟨1, 1000, 100000000⟩ := by
  unfold isArrestedHorizon
  decide

theorem acoustic_air_non_arrest_witness :
    ¬ isArrestedHorizon ⟨10, 1000, 1⟩ := by
  unfold isArrestedHorizon
  decide

theorem handle_surgery_reduces_genus (g : Nat) (hg : 0 < g) :
    2 * (g - 1) + 2 = 2 * g := by
  omega

theorem composed_second_law_additive (b1 b2 : EntropyMemoryBudget)
    (h1 : satisfiesSecondLaw b1) (h2 : satisfiesSecondLaw b2) :
    satisfiesSecondLaw ⟨b1.sigmaEnv + b2.sigmaEnv, b1.deltaSK + b2.deltaSK, b1.infoLocked + b2.infoLocked⟩ := by
  simp only [satisfiesSecondLaw] at *
  omega

end Noetarium.GeomInfoDuality

/-!
# Monograph XIII, Module 4: Diffusion Chronometry and Edge-of-Arrest Frontier
Pure-core, zero-Mathlib Lean 4.36.0 formalization of solid-state diffusion
clocks (ell_D^2 = 4 D dt), kinetic-arrest timescales, and the Edge-of-Arrest
Pareto separation distinguishing zoned volcanic phenocrysts from annealed
equilibrium granite and disordered obsidian glass.
-/

namespace Noetarium.NaturalCrystalMemory

/-- Squared diffusion length ell_D^2 = 4 * D * dt (scaled integer units). -/
def diffLenSq (D dt : Nat) : Nat := 4 * D * dt

/-- Three-regime geological archival quality tuple (latticeOrder, historyLocked). -/
structure ArchiveParetoPoint where
  latticeOrder  : Nat  -- 0..1000
  historyLocked : Nat  -- 0..1000
  deriving DecidableEq, Repr

/-- Pareto score combining structural legibility and retained historical memory. -/
def paretoProduct (p : ArchiveParetoPoint) : Nat := p.latticeOrder * p.historyLocked

/-- Representative archival regimes: annealed granite, obsidian glass, zoned plagioclase. -/
def annealedGranite : ArchiveParetoPoint := ⟨960, 40⟩
def obsidianGlass   : ArchiveParetoPoint := ⟨90, 620⟩
def zonedPhenocryst : ArchiveParetoPoint := ⟨920, 880⟩

/-- Timescale triple (tau_melt, tau_erupt, tau_solid) in normalized seconds. -/
structure GeospeedometerRegime where
  tauMelt  : Nat
  tauErupt : Nat
  tauSolid : Nat
  deriving DecidableEq, Repr

def isValidCrystalClock (g : GeospeedometerRegime) : Prop :=
  g.tauMelt < g.tauErupt ∧ g.tauErupt < g.tauSolid

theorem diffLenSq_monotone_time (D t1 t2 : Nat) (h : t1 ≤ t2) :
    diffLenSq D t1 ≤ diffLenSq D t2 := by
  unfold diffLenSq
  exact Nat.mul_le_mul_left (4 * D) h

theorem diffLenSq_monotone_diffusivity (D1 D2 t : Nat) (h : D1 ≤ D2) :
    diffLenSq D1 t ≤ diffLenSq D2 t := by
  unfold diffLenSq
  have h1 : 4 * D1 ≤ 4 * D2 := Nat.mul_le_mul_left 4 h
  exact Nat.mul_le_mul_right t h1

theorem diffLenSq_zero_time (D : Nat) :
    diffLenSq D 0 = 0 := by
  simp [diffLenSq]

theorem diffLenSq_additive_time (D t1 t2 : Nat) :
    diffLenSq D (t1 + t2) = diffLenSq D t1 + diffLenSq D t2 := by
  unfold diffLenSq
  rw [Nat.mul_add]

theorem diffLenSq_strict_clock_injective (D t1 t2 : Nat) (hD : 0 < D) (ht : t1 < t2) :
    diffLenSq D t1 < diffLenSq D t2 := by
  unfold diffLenSq
  have h4D : 0 < 4 * D := by omega
  exact Nat.mul_lt_mul_of_pos_left ht h4D

theorem zoned_phenocryst_beats_annealed_granite :
    paretoProduct annealedGranite < paretoProduct zonedPhenocryst := by decide

theorem zoned_phenocryst_beats_obsidian_glass :
    paretoProduct obsidianGlass < paretoProduct zonedPhenocryst := by decide

theorem edge_of_arrest_dominates_both_poles :
    paretoProduct annealedGranite + paretoProduct obsidianGlass < paretoProduct zonedPhenocryst := by decide

theorem olivine_ascent_clock_valid :
    isValidCrystalClock ⟨10, 86400, 100000000⟩ := by
  unfold isValidCrystalClock
  decide

theorem zircon_deep_time_clock_valid :
    isValidCrystalClock ⟨100, 1000000, 1000000000000⟩ := by
  unfold isValidCrystalClock
  decide

theorem valid_clock_implies_melt_lt_solid (g : GeospeedometerRegime)
    (h : isValidCrystalClock g) : g.tauMelt < g.tauSolid :=
  Nat.lt_trans h.1 h.2

end Noetarium.NaturalCrystalMemory

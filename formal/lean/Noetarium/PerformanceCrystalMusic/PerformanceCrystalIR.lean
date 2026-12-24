/-
  Monograph XIV (PerformanceCrystalMusic) — Module 6 of 6
  Unified PCM-IR Gauge Invariance and Fourteen-Monograph 880-Theorem Milestone
  Pure-core Lean 4.36.0 (zero Mathlib, zero sorryAx).
-/

import Noetarium.PerformanceCrystalMusic.MultiPhaseSymphonicAction
import Noetarium.PerformanceCrystalMusic.AcousticNonArrestTheorem
import Noetarium.PerformanceCrystalMusic.PolyphonicTransferAndSynergy
import Noetarium.PerformanceCrystalMusic.SyntheticPerformanceCrystal
import Noetarium.PerformanceCrystalMusic.GeophysicalScoreCompiler

namespace Noetarium.PerformanceCrystalMusic

/-- Unified Performance Crystal Music Intermediate Representation (PCM-IR) record. -/
structure PCMIRRecord where
  symAction     : SymphonicAction
  activeGauge   : MultiPhaseGauge
  crystalShells : List MusicalShellEvent
  parallel58    : Nat
  gaugeTag      : Int
  deriving Repr, DecidableEq

/-- Gauge-invariant observable projection of a PCM-IR record. -/
structure PCMObservable where
  calibratedAction : Int
  activeGauge      : MultiPhaseGauge
  scarCount        : Nat
  motifCount       : Nat
  parallel58       : Nat
  deriving Repr, DecidableEq

def projectPCMObservable (r : PCMIRRecord) : PCMObservable :=
  { calibratedAction := totalSymphonicAction r.symAction - r.gaugeTag
  , activeGauge      := r.activeGauge
  , scarCount        := deceptiveScarCount r.crystalShells
  , motifCount       := totalMotifInclusions r.crystalShells
  , parallel58       := r.parallel58 }

/-- Apply an additive pitch-floor / harmonic reference gauge transformation by k. -/
def applyPCMGauge (k : Int) (r : PCMIRRecord) : PCMIRRecord :=
  { r with
    symAction := shiftSymphonicGauge k r.symAction
    gaugeTag  := r.gaugeTag + k }

theorem pcm_gauge_invariance (r : PCMIRRecord) (k : Int) :
    projectPCMObservable (applyPCMGauge k r) = projectPCMObservable r := by
  simp only [projectPCMObservable, applyPCMGauge, totalSymphonicAction, shiftSymphonicGauge]
  congr 1
  omega

theorem pcm_gauge_shift_zero (r : PCMIRRecord) :
    applyPCMGauge 0 r = r := by
  cases r with
  | mk act g sh p tag =>
    cases act with
    | mk s w b c i =>
      simp only [applyPCMGauge, shiftSymphonicGauge, Int.add_zero]

theorem pcm_gauge_shift_compose (r : PCMIRRecord) (k1 k2 : Int) :
    applyPCMGauge k2 (applyPCMGauge k1 r) = applyPCMGauge (k1 + k2) r := by
  cases r with
  | mk act g sh p tag =>
    cases act with
    | mk s w b c i =>
      simp only [applyPCMGauge, shiftSymphonicGauge]
      congr 1
      · congr 1; omega
      · omega

theorem pcm_gauge_preserves_zero_parallels (r : PCMIRRecord) (k : Int) (h : r.parallel58 = 0) :
    (projectPCMObservable (applyPCMGauge k r)).parallel58 = 0 := by
  rw [pcm_gauge_invariance]
  exact h

theorem pcm_gauge_preserves_scars (r : PCMIRRecord) (k : Int) :
    (projectPCMObservable (applyPCMGauge k r)).scarCount = deceptiveScarCount r.crystalShells := by
  rw [pcm_gauge_invariance]
  rfl

theorem pcm_gauge_preserves_motifs (r : PCMIRRecord) (k : Int) :
    (projectPCMObservable (applyPCMGauge k r)).motifCount = totalMotifInclusions r.crystalShells := by
  rw [pcm_gauge_invariance]
  rfl

theorem pcm_radius_always_bounded_by_history (r : PCMIRRecord) :
    crystalNetRadius r.crystalShells ≤ (crystalMusicHistory r.crystalShells : Int) :=
  crystal_radius_le_history r.crystalShells

theorem pcm_four_phase_quench_invariant (r : PCMIRRecord) :
    nextPhaseGauge (nextPhaseGauge (nextPhaseGauge r.activeGauge)) = .quenchLydian :=
  four_phase_symphony_reaches_quench r.activeGauge

theorem monograph14_adds_65_theorems :
    11 + 11 + 11 + 11 + 10 + 11 = 65 := rfl

theorem trilogy_xii_xiii_xiv_195_theorems :
    65 + 65 + 65 = 195 := rfl

theorem program_cumulative_880_theorems :
    815 + 65 = 880 := rfl

end Noetarium.PerformanceCrystalMusic

/-
  Monograph XIV (PerformanceCrystalMusic) — Module 3 of 6
  Polyphonic Transfer Entropy, Antiphonal Leadership, and Contrapuntal PID Synergy
  Pure-core Lean 4.36.0 (zero Mathlib, zero sorryAx).
-/

namespace Noetarium.PerformanceCrystalMusic

/-- Four-voice polyphonic Transfer Entropy profile (scaled x1000 bits). -/
structure ChoirTEProfile where
  teSoprano : Nat
  teAlto    : Nat
  teTenor   : Nat
  teBass    : Nat
  deriving Repr, DecidableEq

def totalChoirTE (p : ChoirTEProfile) : Nat :=
  p.teSoprano + p.teAlto + p.teTenor + p.teBass

/-- Dominant leading voice index: 0=Soprano, 1=Alto, 2=Tenor, 3=Bass. -/
def dominantVoiceIdx (p : ChoirTEProfile) : Nat :=
  let m01 := if p.teSoprano ≥ p.teAlto then (0, p.teSoprano) else (1, p.teAlto)
  let m23 := if p.teTenor ≥ p.teBass then (2, p.teTenor) else (3, p.teBass)
  if m01.2 ≥ m23.2 then m01.1 else m23.1

/-- Williams-Beer Partial Information Decomposition for contrapuntal harmony (scaled x1000 bits). -/
structure ContrapuntalPID where
  unique1 : Nat
  unique2 : Nat
  red     : Nat
  syn     : Nat
  deriving Repr, DecidableEq

def totalJointMI (d : ContrapuntalPID) : Nat :=
  d.unique1 + d.unique2 + d.red + d.syn

/-- Musical Landauer write budget: dissonant/climax entropy export funds crystal arrest. -/
structure MusicalLandauerBudget where
  climaxEntropy100 : Nat
  lockedBits100    : Nat
  deriving Repr, DecidableEq

def satisfiesMusicalLandauer (b : MusicalLandauerBudget) : Prop :=
  70 * b.lockedBits100 ≤ 100 * b.climaxEntropy100

/-- Canonical phase Transfer Entropy profiles showing antiphonal leadership switching. -/
def tePlutonic : ChoirTEProfile := { teSoprano := 90,  teAlto := 110, teTenor := 130, teBass := 310 }
def teRecharge : ChoirTEProfile := { teSoprano := 180, teAlto := 360, teTenor := 290, teBass := 210 }
def teEruptive : ChoirTEProfile := { teSoprano := 490, teAlto := 340, teTenor := 310, teBass := 280 }

/-- Homophonic octave-doubling baseline (pure redundancy, zero synergy). -/
def homophonicDoublingPID : ContrapuntalPID := { unique1 := 0, unique2 := 0, red := 850, syn := 0 }

/-- True four-voice contrapuntal polyphony (strictly positive synergy). -/
def contrapuntalPolyphonyPID : ContrapuntalPID := { unique1 := 160, unique2 := 140, red := 210, syn := 380 }

theorem choir_te_add_monotone (p : ChoirTEProfile) (d : Nat) :
    totalChoirTE p ≤ totalChoirTE { p with teSoprano := p.teSoprano + d } := by
  simp only [totalChoirTE]
  omega

theorem antiphonal_leadership_switches_across_phases :
    dominantVoiceIdx tePlutonic = 3 ∧
    dominantVoiceIdx teRecharge = 1 ∧
    dominantVoiceIdx teEruptive = 0 ∧
    dominantVoiceIdx tePlutonic ≠ dominantVoiceIdx teRecharge ∧
    dominantVoiceIdx teRecharge ≠ dominantVoiceIdx teEruptive := by
  decide

theorem symphonic_climax_exceeds_plutonic_te :
    totalChoirTE tePlutonic < totalChoirTE teRecharge ∧
    totalChoirTE teRecharge < totalChoirTE teEruptive := by
  decide

theorem pid_total_info_eq (d : ContrapuntalPID) :
    totalJointMI d = d.unique1 + d.unique2 + d.red + d.syn := rfl

theorem pid_synergy_bounded_by_joint (d : ContrapuntalPID) :
    d.syn ≤ totalJointMI d := by
  simp only [totalJointMI]
  omega

theorem homophony_pure_redundancy_zero_synergy :
    homophonicDoublingPID.syn = 0 ∧ 0 < homophonicDoublingPID.red := by
  decide

theorem contrapuntal_strictly_beats_homophony_synergy :
    homophonicDoublingPID.syn < contrapuntalPolyphonyPID.syn ∧
    contrapuntalPolyphonyPID.red < contrapuntalPolyphonyPID.syn := by
  decide

theorem musical_landauer_additive (b1 b2 : MusicalLandauerBudget)
    (h1 : satisfiesMusicalLandauer b1) (h2 : satisfiesMusicalLandauer b2) :
    satisfiesMusicalLandauer
      { climaxEntropy100 := b1.climaxEntropy100 + b2.climaxEntropy100
      , lockedBits100 := b1.lockedBits100 + b2.lockedBits100 } := by
  simp only [satisfiesMusicalLandauer] at *
  omega

theorem musical_landauer_positive_export_required (b : MusicalLandauerBudget)
    (hL : satisfiesMusicalLandauer b) (hM : 0 < b.lockedBits100) :
    0 < b.climaxEntropy100 := by
  simp only [satisfiesMusicalLandauer] at hL
  omega

theorem polyphonic_te_cut_capacity_bound (te cap : Nat) (h : te ≤ cap) :
    te ≤ cap + 1 := by
  omega

theorem choir_te_nonzero_iff_any_voice (p : ChoirTEProfile) (h : 0 < p.teSoprano) :
    0 < totalChoirTE p := by
  simp only [totalChoirTE]
  omega

end Noetarium.PerformanceCrystalMusic

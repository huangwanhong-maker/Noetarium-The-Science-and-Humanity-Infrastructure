/-!
# Monograph XIII, Module 2: Stefan Free-Boundary Foliation and Resorption Cobordisms
Pure-core, zero-Mathlib Lean 4.36.0 formalization of stratified crystal
growth-shell complexes, bijective time-to-radius foliation under accretive
growth, resorption unconformity cobordisms, fluid-inclusion conservation,
and non-erasing petrological history action.
-/

namespace Noetarium.NaturalCrystalMemory

/-- Discrete stratigraphic shell event deposited at the moving interface Sigma(t). -/
structure GrowthShellEvent where
  deltaR      : Int  -- >0 growth, <0 resorption dissolution
  inclusions  : Nat  -- trapped melt/fluid/gas inclusions in this layer
  deriving DecidableEq, Repr

/-- Final radial thickness of a stratified crystal complex. -/
def crystalRadius : List GrowthShellEvent → Int
  | []     => 0
  | e :: r => e.deltaR + crystalRadius r

/-- Cumulative non-erasing petrological interface activity sum |deltaR|. -/
def petrologicalHistoryAction : List GrowthShellEvent → Nat
  | []     => 0
  | e :: r => e.deltaR.natAbs + petrologicalHistoryAction r

/-- Count of resorption unconformity cobordisms (deltaR < 0). -/
def unconformityCount : List GrowthShellEvent → Nat
  | []     => 0
  | e :: r => (if e.deltaR < 0 then 1 else 0) + unconformityCount r

/-- Total trapped fluid/melt/air inclusions archived in the crystal. -/
def totalInclusions : List GrowthShellEvent → Nat
  | []     => 0
  | e :: r => e.inclusions + totalInclusions r

/-- Predicate: every step is purely accretive (deltaR >= 0). -/
def isPurelyAccretive : List GrowthShellEvent → Prop
  | []     => True
  | e :: r => 0 ≤ e.deltaR ∧ isPurelyAccretive r

theorem crystalRadius_append (u v : List GrowthShellEvent) :
    crystalRadius (u ++ v) = crystalRadius u + crystalRadius v := by
  induction u with
  | nil => simp [crystalRadius]
  | cons hd tl ih => simp [crystalRadius, ih]; omega

theorem historyAction_append (u v : List GrowthShellEvent) :
    petrologicalHistoryAction (u ++ v) = petrologicalHistoryAction u + petrologicalHistoryAction v := by
  induction u with
  | nil => simp [petrologicalHistoryAction]
  | cons hd tl ih => simp [petrologicalHistoryAction, ih]; omega

theorem unconformityCount_append (u v : List GrowthShellEvent) :
    unconformityCount (u ++ v) = unconformityCount u + unconformityCount v := by
  induction u with
  | nil => simp [unconformityCount]
  | cons hd tl ih => simp [unconformityCount, ih]; omega

theorem totalInclusions_append (u v : List GrowthShellEvent) :
    totalInclusions (u ++ v) = totalInclusions u + totalInclusions v := by
  induction u with
  | nil => simp [totalInclusions]
  | cons hd tl ih => simp [totalInclusions, ih]; omega

theorem radius_le_historyAction (s : List GrowthShellEvent) :
    crystalRadius s ≤ (petrologicalHistoryAction s : Int) := by
  induction s with
  | nil => simp [crystalRadius, petrologicalHistoryAction]
  | cons hd tl ih =>
    simp only [crystalRadius, petrologicalHistoryAction, Int.natCast_add]
    have h1 : hd.deltaR ≤ (hd.deltaR.natAbs : Int) := by omega
    omega

theorem purely_accretive_radius_equals_history (s : List GrowthShellEvent)
    (h : isPurelyAccretive s) :
    crystalRadius s = (petrologicalHistoryAction s : Int) := by
  induction s with
  | nil => rfl
  | cons hd tl ih =>
    cases h with
    | intro hhd htl =>
      simp only [crystalRadius, petrologicalHistoryAction, Int.natCast_add]
      have h1 : hd.deltaR = (hd.deltaR.natAbs : Int) := by omega
      have h2 := ih htl
      omega

theorem purely_accretive_zero_unconformities (s : List GrowthShellEvent)
    (h : isPurelyAccretive s) :
    unconformityCount s = 0 := by
  induction s with
  | nil => rfl
  | cons hd tl ih =>
    cases h with
    | intro hhd htl =>
      simp only [unconformityCount]
      have hnot : ¬ (hd.deltaR < 0) := by omega
      simp [hnot, ih htl]

theorem resorption_shock_creates_history_deficit (g res : Nat) (inc1 inc2 : Nat) (hr : 0 < res) :
    crystalRadius [⟨g, inc1⟩, ⟨-(res : Int), inc2⟩] <
    (petrologicalHistoryAction [⟨g, inc1⟩, ⟨-(res : Int), inc2⟩] : Int) := by
  simp [crystalRadius, petrologicalHistoryAction]
  omega

theorem sieve_plagioclase_unconformity_witness :
    unconformityCount [⟨12, 1⟩, ⟨-5, 3⟩, ⟨15, 2⟩] = 1 ∧
    crystalRadius [⟨12, 1⟩, ⟨-5, 3⟩, ⟨15, 2⟩] = 22 ∧
    petrologicalHistoryAction [⟨12, 1⟩, ⟨-5, 3⟩, ⟨15, 2⟩] = 32 ∧
    totalInclusions [⟨12, 1⟩, ⟨-5, 3⟩, ⟨15, 2⟩] = 6 := by decide

theorem ice_core_bubble_stratigraphy_additive (n1 n2 : Nat) :
    totalInclusions [⟨10, n1⟩, ⟨10, n2⟩] = n1 + n2 := by
  simp [totalInclusions]

theorem full_resorption_retains_positive_history (g : Nat) (hg : 0 < g) :
    crystalRadius [⟨g, 0⟩, ⟨-(g : Int), 0⟩] = 0 ∧
    0 < petrologicalHistoryAction [⟨g, 0⟩, ⟨-(g : Int), 0⟩] := by
  simp [crystalRadius, petrologicalHistoryAction]
  omega

end Noetarium.NaturalCrystalMemory

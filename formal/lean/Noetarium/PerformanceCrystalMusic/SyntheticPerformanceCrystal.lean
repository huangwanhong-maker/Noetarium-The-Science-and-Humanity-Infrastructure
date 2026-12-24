/-
  Monograph XIV (PerformanceCrystalMusic) — Module 4 of 6
  Synthetic Precipitated 3D Performance Crystals (K_mus), Deceptive Scars, and Motif Inclusions
  Pure-core Lean 4.36.0 (zero Mathlib, zero sorryAx).
-/

namespace Noetarium.PerformanceCrystalMusic

/-- One precipitated musical shell ring inside a synthetic Performance Crystal K_mus. -/
structure MusicalShellEvent where
  deltaRad    : Int   -- positive on consonant accretion, negative on deceptive chromatic resorption
  motifIncls  : Nat   -- trapped melodic motif inclusions sealed along the shell
  deriving Repr, DecidableEq

/-- Signed net radius of the precipitated Performance Crystal. -/
def crystalNetRadius : List MusicalShellEvent -> Int
  | []      => 0
  | e :: es => e.deltaRad + crystalNetRadius es

/-- Unsigned cumulative musical history action (never erased by deceptive ruptures). -/
def crystalMusicHistory : List MusicalShellEvent -> Nat
  | []      => 0
  | e :: es => e.deltaRad.natAbs + crystalMusicHistory es

/-- Number of deceptive chromatic modulation resorption scars. -/
def deceptiveScarCount : List MusicalShellEvent -> Nat
  | []      => 0
  | e :: es => (if e.deltaRad < 0 then 1 else 0) + deceptiveScarCount es

/-- Total melodic motif inclusions trapped inside K_mus. -/
def totalMotifInclusions : List MusicalShellEvent -> Nat
  | []      => 0
  | e :: es => e.motifIncls + totalMotifInclusions es

/-- Performance Crystal archival Pareto score (symmetryOrder * lockedMemory). -/
def perfCrystalPareto (order1000 locked1000 : Nat) : Nat :=
  order1000 * locked1000

/-- Hexachordal six-fold symmetry rotation on Nakaya-music Performance Crystal. -/
def hexachordRotate (k : Nat) : Nat := (k + 1) % 6

theorem crystal_radius_le_history (s : List MusicalShellEvent) :
    crystalNetRadius s ≤ (crystalMusicHistory s : Int) := by
  induction s with
  | nil => simp [crystalNetRadius, crystalMusicHistory]
  | cons e es ih =>
    simp only [crystalNetRadius, crystalMusicHistory, Int.natCast_add]
    omega

theorem consonant_accretion_bijective_radius (s : List MusicalShellEvent)
    (hpos : ∀ e ∈ s, 0 ≤ e.deltaRad) :
    crystalNetRadius s = (crystalMusicHistory s : Int) := by
  induction s with
  | nil => rfl
  | cons e es ih =>
    simp only [crystalNetRadius, crystalMusicHistory, Int.natCast_add]
    have he : 0 ≤ e.deltaRad := hpos e (List.Mem.head es)
    have hes : ∀ x ∈ es, 0 ≤ x.deltaRad := fun x hx => hpos x (List.Mem.tail e hx)
    have hrec := ih hes
    omega

theorem consonant_accretion_zero_scars (s : List MusicalShellEvent)
    (hpos : ∀ e ∈ s, 0 ≤ e.deltaRad) :
    deceptiveScarCount s = 0 := by
  induction s with
  | nil => rfl
  | cons e es ih =>
    simp only [deceptiveScarCount]
    have he : 0 ≤ e.deltaRad := hpos e (List.Mem.head es)
    have hnot : ¬ (e.deltaRad < 0) := by omega
    have hes : ∀ x ∈ es, 0 ≤ x.deltaRad := fun x hx => hpos x (List.Mem.tail e hx)
    simp only [hnot, ite_false, Nat.zero_add]
    exact ih hes

theorem deceptive_modulation_creates_scar_deficit (g r m1 m2 : Nat) (hr : 0 < r) :
    let s : List MusicalShellEvent := [{ deltaRad := (g : Int), motifIncls := m1 },
                                       { deltaRad := -(r : Int), motifIncls := m2 }]
    crystalNetRadius s < (crystalMusicHistory s : Int) ∧ deceptiveScarCount s = 1 := by
  simp only [crystalNetRadius, crystalMusicHistory, deceptiveScarCount, Int.natCast_add]
  constructor
  · omega
  · split <;> split <;> omega

theorem deceptive_cancels_radius_keeps_history (g : Nat) :
    let s : List MusicalShellEvent := [{ deltaRad := (g : Int), motifIncls := 4 },
                                       { deltaRad := -(g : Int), motifIncls := 6 }]
    crystalNetRadius s = 0 ∧ crystalMusicHistory s = 2 * g := by
  simp only [crystalNetRadius, crystalMusicHistory]
  omega

theorem totalMotifInclusions_append (s1 s2 : List MusicalShellEvent) :
    totalMotifInclusions (s1 ++ s2) = totalMotifInclusions s1 + totalMotifInclusions s2 := by
  induction s1 with
  | nil => simp [totalMotifInclusions]
  | cons e es ih =>
    simp only [List.cons_append, totalMotifInclusions, ih]
    omega

theorem deceptiveScarCount_append (s1 s2 : List MusicalShellEvent) :
    deceptiveScarCount (s1 ++ s2) = deceptiveScarCount s1 + deceptiveScarCount s2 := by
  induction s1 with
  | nil => simp [deceptiveScarCount]
  | cons e es ih =>
    simp only [List.cons_append, deceptiveScarCount, ih]
    omega

theorem hexachord_sixfold_crystal_backup (k : Nat) (hk : k < 6) :
    hexachordRotate (hexachordRotate (hexachordRotate
      (hexachordRotate (hexachordRotate (hexachordRotate k))))) = k := by
  simp only [hexachordRotate]
  omega

theorem performance_crystal_dominates_uncoupled_air :
    perfCrystalPareto 0 0 < perfCrystalPareto 935 760 := by
  simp only [perfCrystalPareto]
  decide

theorem performance_crystal_pareto_monotone (o l1 l2 : Nat) (h : l1 ≤ l2) :
    perfCrystalPareto o l1 ≤ perfCrystalPareto o l2 := by
  simp only [perfCrystalPareto]
  exact Nat.mul_le_mul_left o h

theorem grand_caldera_crystal_witness :
    let s : List MusicalShellEvent :=
      [{ deltaRad := 32, motifIncls := 16 },
       { deltaRad := -14, motifIncls := 24 },
       { deltaRad := 44, motifIncls := 22 },
       { deltaRad := -10, motifIncls := 10 }]
    deceptiveScarCount s = 2 ∧ totalMotifInclusions s = 72 ∧ crystalNetRadius s = 52 := by
  decide

end Noetarium.PerformanceCrystalMusic

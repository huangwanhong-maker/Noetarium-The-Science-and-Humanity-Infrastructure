/-!
# Monograph XIII, Module 3: Crystallographic Space Groups and Sector Zoning
Pure-core, zero-Mathlib Lean 4.36.0 formalization of the eight planetary
crystal systems / space groups realized across Monograph XIII's twenty
natural archives, point-group order hierarchy, anisotropic sector-zoning
velocity splitting, and hexagonal Nakaya snow-dendrite symmetry.
-/

namespace Noetarium.NaturalCrystalMemory

/-- Canonical crystal space-group classes appearing in Monograph XIII. -/
inductive MineralSpaceGroup where
  | triclinicP1bar   : MineralSpaceGroup  -- Plagioclase (P-1, |G|=2)
  | monoclinicC2c    : MineralSpaceGroup  -- Clinopyroxene (C2/c, |G|=4)
  | orthorhombicPmcn : MineralSpaceGroup  -- Coral Aragonite (Pmcn, |G|=8)
  | trigonalP3121    : MineralSpaceGroup  -- Alpha-Quartz (P3_1 2 1, |G|=6)
  | trigonalR3barc   : MineralSpaceGroup  -- Speleothem Calcite (R-3c, |G|=12)
  | tetragonalI41amd : MineralSpaceGroup  -- Magmatic Zircon (I4_1/amd, |G|=16)
  | hexagonalP63mmc  : MineralSpaceGroup  -- Snow Ice Ih (P6_3/mmc, |G|=24)
  | cubicIa3d        : MineralSpaceGroup  -- Rotated Garnet (Ia-3d, |G|=48)
  deriving DecidableEq, Repr

/-- Exact point-group symmetry order |G_pt| of each mineral class. -/
def pointGroupOrder : MineralSpaceGroup → Nat
  | .triclinicP1bar   => 2
  | .monoclinicC2c    => 4
  | .trigonalP3121    => 6
  | .orthorhombicPmcn => 8
  | .trigonalR3barc   => 12
  | .tetragonalI41amd => 16
  | .hexagonalP63mmc  => 24
  | .cubicIa3d        => 48

/-- Number of equivalent symmetry-related crystal faces on a general form. -/
def generalFormMultiplicity (g : MineralSpaceGroup) : Nat := pointGroupOrder g

/-- Anisotropic growth velocities on two inequivalent crystallographic faces (hkl) vs (h'k'l'). -/
structure SectorZoningPair where
  vPrism : Nat
  vBasal : Nat
  deriving DecidableEq, Repr

/-- Aspect-ratio anisotropy gap |v_prism - v_basal|. -/
def anisotropyGap (s : SectorZoningPair) : Nat :=
  if s.vPrism ≥ s.vBasal then s.vPrism - s.vBasal else s.vBasal - s.vPrism

/-- Hexagonal Z_6 rotational index on a Nakaya snow dendrite. -/
def rot6 (k step : Nat) : Nat := (k + step) % 6

theorem pointGroupOrder_pos (g : MineralSpaceGroup) :
    0 < pointGroupOrder g := by
  cases g <;> decide

theorem pointGroupOrder_even (g : MineralSpaceGroup) :
    pointGroupOrder g % 2 = 0 := by
  cases g <;> decide

theorem mineral_symmetry_hierarchy :
    pointGroupOrder .triclinicP1bar < pointGroupOrder .monoclinicC2c ∧
    pointGroupOrder .monoclinicC2c < pointGroupOrder .trigonalP3121 ∧
    pointGroupOrder .trigonalP3121 < pointGroupOrder .orthorhombicPmcn ∧
    pointGroupOrder .orthorhombicPmcn < pointGroupOrder .trigonalR3barc ∧
    pointGroupOrder .trigonalR3barc < pointGroupOrder .tetragonalI41amd ∧
    pointGroupOrder .tetragonalI41amd < pointGroupOrder .hexagonalP63mmc ∧
    pointGroupOrder .hexagonalP63mmc < pointGroupOrder .cubicIa3d := by decide

theorem garnet_highest_symmetry_48 :
    pointGroupOrder .cubicIa3d = 48 := rfl

theorem ice_ih_sixfold_multiplicity :
    generalFormMultiplicity .hexagonalP63mmc = 24 := rfl

theorem nakaya_sixfold_rotation_period (k : Nat) (hk : k < 6) :
    rot6 k 6 = k := by
  unfold rot6
  omega

theorem nakaya_rotation_compose (k a b : Nat) :
    rot6 (rot6 k a) b = rot6 k (a + b) := by
  unfold rot6
  omega

theorem isotropic_growth_zero_anisotropy (v : Nat) :
    anisotropyGap ⟨v, v⟩ = 0 := by
  simp [anisotropyGap]

theorem sector_zoned_clinopyroxene_positive_anisotropy :
    0 < anisotropyGap ⟨14, 6⟩ := by decide

theorem anisotropyGap_symmetric (a b : Nat) :
    anisotropyGap ⟨a, b⟩ = anisotropyGap ⟨b, a⟩ := by
  simp only [anisotropyGap]
  split <;> split <;> omega

theorem cubic_divides_hexagonal_double :
    pointGroupOrder .cubicIa3d = 2 * pointGroupOrder .hexagonalP63mmc := rfl

end Noetarium.NaturalCrystalMemory

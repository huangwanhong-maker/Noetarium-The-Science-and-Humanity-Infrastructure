/-!
# Monograph XII, Module 1: Metaphysical Epoché and Four-Primitive Translation
Pure-core, zero-Mathlib Lean 4.36.0 formalization suspending ontic priority
between Dynamics/Geometry and Information/Entropy while certifying exact
bidirectional translation across the four primitives: Difference, Structure,
Constraint, and Change.
-/

namespace Noetarium.GeomInfoDuality

/-- The four ontological-dynamical primitives shared across both languages. -/
inductive DynamicsPrimitive where
  | difference : DynamicsPrimitive
  | structure  : DynamicsPrimitive
  | constraint : DynamicsPrimitive
  | change     : DynamicsPrimitive
  deriving DecidableEq, Repr

/-- The four conjugate information-entropic primitives. -/
inductive InfoPrimitive where
  | distinguishability : InfoPrimitive
  | entropyComplexity  : InfoPrimitive
  | maxCalSynergy      : InfoPrimitive
  | causalDissipation  : InfoPrimitive
  deriving DecidableEq, Repr

/-- Forward primitive translation functor Phi : GeomDyn -> InfoEnt. -/
def phiPrimitive : DynamicsPrimitive → InfoPrimitive
  | .difference => .distinguishability
  | .structure  => .entropyComplexity
  | .constraint => .maxCalSynergy
  | .change     => .causalDissipation

/-- Inverse primitive translation functor Psi : InfoEnt -> GeomDyn. -/
def psiPrimitive : InfoPrimitive → DynamicsPrimitive
  | .distinguishability => .difference
  | .entropyComplexity  => .structure
  | .maxCalSynergy      => .constraint
  | .causalDissipation  => .change

/-- Metaphysical priority stances suspended by epoché. -/
inductive OnticStance where
  | dynamicsFirst    : OnticStance
  | informationFirst : OnticStance
  | suspendedEpoche  : OnticStance
  deriving DecidableEq, Repr

/-- Observable signature preserved across both metaphysical stances. -/
structure DualObservable where
  fisherDifference   : Nat
  topologicalEntropy : Nat
  actionConstraint   : Nat
  transferFlux       : Nat
  deriving DecidableEq, Repr

/-- Gauge-tagged geometric state (observable core + unobservable gauge shift). -/
structure GaugedGeomState where
  core       : DualObservable
  gaugeShift : Int
  deriving DecidableEq, Repr

/-- Forward gauge-quotienting translation Phi_obs : GaugedGeom -> Info. -/
def phiGeomToInfo (g : GaugedGeomState) : DualObservable := g.core

/-- Canonical gauge-fixed lift Psi_obs : Info -> GaugedGeom (zero gauge section). -/
def psiInfoToGeom (o : DualObservable) : GaugedGeomState := ⟨o, 0⟩

/-- Equivalence relation identifying geometric states up to gauge shift. -/
def GeomGaugeEquiv (g1 g2 : GaugedGeomState) : Prop := g1.core = g2.core

/-- Flip between dynamics-first and information-first readings. -/
def dualStance : OnticStance → OnticStance
  | .dynamicsFirst    => .informationFirst
  | .informationFirst => .dynamicsFirst
  | .suspendedEpoche  => .suspendedEpoche

theorem phi_psi_primitive_left_inv (p : DynamicsPrimitive) :
    psiPrimitive (phiPrimitive p) = p := by
  cases p <;> rfl

theorem phi_psi_primitive_right_inv (q : InfoPrimitive) :
    phiPrimitive (psiPrimitive q) = q := by
  cases q <;> rfl

theorem phi_primitive_injective (p1 p2 : DynamicsPrimitive)
    (h : phiPrimitive p1 = phiPrimitive p2) : p1 = p2 := by
  cases p1 <;> cases p2 <;> simp [phiPrimitive] at h <;> rfl

theorem psi_primitive_injective (q1 q2 : InfoPrimitive)
    (h : psiPrimitive q1 = psiPrimitive q2) : q1 = q2 := by
  cases q1 <;> cases q2 <;> simp [psiPrimitive] at h <;> rfl

theorem dualStance_involutive (s : OnticStance) :
    dualStance (dualStance s) = s := by
  cases s <;> rfl

theorem epoche_fixed_under_dualStance :
    dualStance .suspendedEpoche = .suspendedEpoche := rfl

theorem phi_psi_observable_exact (o : DualObservable) :
    phiGeomToInfo (psiInfoToGeom o) = o := rfl

theorem psi_phi_gauge_equiv (g : GaugedGeomState) :
    GeomGaugeEquiv (psiInfoToGeom (phiGeomToInfo g)) g := rfl

theorem gauge_shift_invisible_to_info (o : DualObservable) (k1 k2 : Int) :
    phiGeomToInfo ⟨o, k1⟩ = phiGeomToInfo ⟨o, k2⟩ := rfl

theorem geomGaugeEquiv_equivalence (g1 g2 g3 : GaugedGeomState)
    (h12 : GeomGaugeEquiv g1 g2) (h23 : GeomGaugeEquiv g2 g3) :
    GeomGaugeEquiv g1 g3 := by
  exact Eq.trans h12 h23

theorem gauge_nonuniqueness_fiber_distinct (o : DualObservable) (k1 k2 : Int)
    (hne : k1 ≠ k2) : (⟨o, k1⟩ : GaugedGeomState) ≠ ⟨o, k2⟩ := by
  intro h
  cases h
  exact hne rfl

end Noetarium.GeomInfoDuality

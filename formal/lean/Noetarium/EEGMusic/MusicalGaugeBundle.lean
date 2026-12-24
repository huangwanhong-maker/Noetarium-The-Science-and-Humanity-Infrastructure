/-
  Noetarium.EEGMusic.MusicalGaugeBundle
  Pure-core Lean 4.36.0 formalization (zero Mathlib, zero sorryAx) of the
  Musical Gauge Group G_mus = Z_oct x Z_12 x Z_2^inv acting on musical scores:
  exact octave (8va/8vb) and chromatic transposition invariance of relative intervals,
  pitch-class sets, melodic contours, L1 voice-leading metrics, local covariant
  derivatives, and non-uniqueness of gauge orbits prior to symmetry breaking.
-/
namespace Noetarium.EEGMusic.MusicalGaugeBundle

/-- Combined musical gauge element (octave shift m in Z, chromatic shift k in Z). -/
structure PitchGauge where
  oct : Int
  semi : Int
deriving Repr, DecidableEq

/-- Affine action of PitchGauge on signed MIDI pitch height p in Z. -/
def actPitch (g : PitchGauge) (p : Int) : Int := p + 12 * g.oct + g.semi

/-- Group composition on PitchGauge. -/
def compGauge (g2 g1 : PitchGauge) : PitchGauge :=
  { oct := g2.oct + g1.oct, semi := g2.semi + g1.semi }

/-- Identity element of PitchGauge. -/
def idGauge : PitchGauge := { oct := 0, semi := 0 }

/-- Exact inverse element of PitchGauge. -/
def invGauge (g : PitchGauge) : PitchGauge := { oct := -g.oct, semi := -g.semi }

/-- Theorem 1: Musical gauge transformations satisfy exact group action associativity. -/
theorem actPitch_comp (g2 g1 : PitchGauge) (p : Int) :
    actPitch g2 (actPitch g1 p) = actPitch (compGauge g2 g1) p := by
  simp only [actPitch, compGauge]
  omega

/-- Theorem 2: Exact identity and inverse laws of the musical pitch gauge group. -/
theorem actPitch_id_and_inv (g : PitchGauge) (p : Int) :
    actPitch idGauge p = p ∧ actPitch (invGauge g) (actPitch g p) = p := by
  simp only [actPitch, idGauge, invGauge]
  omega

/-- Theorem 3: Pure octave shift (8va or 8vb, plus or minus 12m semitones) leaves Euclidean
    mod-12 pitch class identically invariant for every pitch p and integer octave shift m. -/
theorem octave_shift_preserves_pitch_class (m p : Int) :
    (p + 12 * m) % 12 = p % 12 := by
  omega

/-- Theorem 4: Any global musical gauge transformation (octave + chromatic transposition)
    preserves every signed vertical or melodic interval identically. -/
theorem gauge_preserves_signed_interval (g : PitchGauge) (p1 p2 : Int) :
    actPitch g p2 - actPitch g p1 = p2 - p1 := by
  unfold actPitch
  omega

/-- Four-voice polyphonic chord in signed semitone height. -/
structure Chord4 where
  b : Int
  t : Int
  a : Int
  s : Int
deriving Repr, DecidableEq

/-- Uniform musical gauge action on a four-voice chord. -/
def actChord (g : PitchGauge) (c : Chord4) : Chord4 :=
  { b := actPitch g c.b, t := actPitch g c.t, a := actPitch g c.a, s := actPitch g c.s }

/-- Theorem 5: Simultaneous octave and chromatic gauge shifting preserves all three
    internal harmonic intervals and the outer soprano-bass span of a 4-voice chord. -/
theorem gauge_preserves_chord_structure (g : PitchGauge) (c : Chord4) :
    (actChord g c).t - (actChord g c).b = c.t - c.b ∧
    (actChord g c).a - (actChord g c).t = c.a - c.t ∧
    (actChord g c).s - (actChord g c).a = c.s - c.a ∧
    (actChord g c).s - (actChord g c).b = c.s - c.b := by
  simp only [actChord, actPitch]
  omega

/-- Theorem 6: Global musical gauge action preserves discrete melodic velocity (first
    difference) and melodic curvature/acceleration (second difference) identically. -/
theorem gauge_preserves_melodic_contour (g : PitchGauge) (p0 p1 p2 : Int) :
    (actPitch g p1 - actPitch g p0 = p1 - p0) ∧
    ((actPitch g p2 - actPitch g p1) - (actPitch g p1 - actPitch g p0) =
     (p2 - p1) - (p1 - p0)) := by
  unfold actPitch
  omega

/-- Discrete L1 voice-leading distance between two 4-voice chords. -/
def vlDistL1 (c1 c2 : Chord4) : Nat :=
  (c2.b - c1.b).natAbs + (c2.t - c1.t).natAbs + (c2.a - c1.a).natAbs + (c2.s - c1.s).natAbs

/-- Theorem 7: Exact L1 Tymoczko voice-leading distance is strictly invariant under
    arbitrary simultaneous octave and chromatic gauge transformations. -/
theorem gauge_preserves_vlDistL1 (g : PitchGauge) (c1 c2 : Chord4) :
    vlDistL1 (actChord g c1) (actChord g c2) = vlDistL1 c1 c2 := by
  unfold vlDistL1 actChord actPitch
  have hb : c2.b + 12 * g.oct + g.semi - (c1.b + 12 * g.oct + g.semi) = c2.b - c1.b := by omega
  have ht : c2.t + 12 * g.oct + g.semi - (c1.t + 12 * g.oct + g.semi) = c2.t - c1.t := by omega
  have ha : c2.a + 12 * g.oct + g.semi - (c1.a + 12 * g.oct + g.semi) = c2.a - c1.a := by omega
  have hs : c2.s + 12 * g.oct + g.semi - (c1.s + 12 * g.oct + g.semi) = c2.s - c1.s := by omega
  rw [hb, ht, ha, hs]

/-- Chromatic inversion gauge about axis c: I_c(p) = c - p. -/
def invertPitch (axis p : Int) : Int := axis - p

/-- Theorem 8: Chromatic inversion is an exact involution preserving unsigned interval magnitudes. -/
theorem invertPitch_involution_and_isometry (axis p1 p2 : Int) :
    invertPitch axis (invertPitch axis p1) = p1 ∧
    (invertPitch axis p2 - invertPitch axis p1).natAbs = (p2 - p1).natAbs := by
  unfold invertPitch
  constructor
  · omega
  · have h : axis - p2 - (axis - p1) = -(p2 - p1) := by omega
    rw [h, Int.natAbs_neg]

/-- Local covariant melodic derivative D_t p = (p_{t+1} - p_t) - A_t. -/
def covDeriv (p0 p1 A : Int) : Int := (p1 - p0) - A

/-- Theorem 9: Exact local time-dependent gauge invariance: transforming p_t -> p_t + theta_t
    and musical gauge connection A_t -> A_t + theta_{t+1} - theta_t preserves D_t p identically. -/
theorem local_covDeriv_gauge_invariant (p0 p1 A th0 th1 : Int) :
    covDeriv (p0 + th0) (p1 + th1) (A + th1 - th0) = covDeriv p0 p1 A := by
  unfold covDeriv
  omega

/-- Theorem 10: Distinct octave lifts m1 != m2 produce strictly distinct concrete scores
    while preserving identical pitch classes and intervals (non-uniqueness of octave gauge). -/
theorem octave_orbit_nonuniqueness (m1 m2 p : Int) (hne : m1 ≠ m2) :
    actPitch { oct := m1, semi := 0 } p ≠ actPitch { oct := m2, semi := 0 } p ∧
    actPitch { oct := m1, semi := 0 } p % 12 = actPitch { oct := m2, semi := 0 } p % 12 := by
  simp only [actPitch]
  omega

/-- Theorem 11: Distinct chromatic keys k1 != k2 in [0, 11] generate 12 distinct
    pitch-class-shifted realizations inside every musical gauge orbit. -/
theorem chromatic_orbit_distinct (k1 k2 p : Int)
    (h1 : 0 ≤ k1 ∧ k1 < 12) (h2 : 0 ≤ k2 ∧ k2 < 12) (hne : k1 ≠ k2) :
    (p + k1) % 12 ≠ (p + k2) % 12 := by
  omega

end Noetarium.EEGMusic.MusicalGaugeBundle

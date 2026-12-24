/-!
# Noetarium.SymphonicDress.SymphonicCounterpoint

Zero-dependency, zero-`sorry` Lean 4 formalization of multi-staff orchestral
polyphony (Strings, Woodwinds, Brass, Harp/Percussion), Tymoczko voice-leading
metric invariants, transposition invariance of harmonic curvature, and monotonic
crescendo threshold crossing across the Spontaneous Symmetry Breaking (SSB) boundary.
-/

namespace Noetarium.SymphonicDress.SymphonicCounterpoint

/-! ## 1. Four-Choir Symphonic Score Tensor and Amplitude Energy -/

/-- Instantaneous amplitude state of four simultaneous orchestral choirs
    (Strings -> silhouette/skirt, Woodwinds -> sleeves/lace, Brass -> corset/boning,
     Harp/Percussion -> beadwork/veil). -/
structure ChoirState where
  strings   : Int
  woodwinds : Int
  brass     : Int
  harp      : Int
  deriving DecidableEq, Repr

/-- Total squared orchestral amplitude energy `A^2` driving the Higgs mass parameter `mu^2(A)`. -/
def choirEnergySq (s : ChoirState) : Int :=
  s.strings * s.strings + s.woodwinds * s.woodwinds +
  s.brass * s.brass + s.harp * s.harp

private theorem int_sq_nonneg (a : Int) : a * a ≥ 0 := by
  by_cases h : a ≥ 0
  · exact Int.mul_nonneg h h
  · have hn : -a ≥ 0 := by omega
    have hp := Int.mul_nonneg hn hn
    have heq : (-a) * (-a) = a * a := by grind
    omega

/-- **Orchestral Energy Non-Negativity:** `A^2 >= 0` for every symphonic state. -/
theorem choirEnergySq_nonneg (s : ChoirState) : choirEnergySq s ≥ 0 := by
  cases s with
  | mk a b c d =>
    simp only [choirEnergySq]
    have ha := int_sq_nonneg a
    have hb := int_sq_nonneg b
    have hc := int_sq_nonneg c
    have hd := int_sq_nonneg d
    omega

/-- **Orchestral Silence Characterization:** Zero total squared energy implies
    all four choirs rest simultaneously (`strings = woodwinds = brass = harp = 0`). -/
theorem choirEnergySq_zero_iff (s : ChoirState) :
    choirEnergySq s = 0 ↔
    s.strings = 0 ∧ s.woodwinds = 0 ∧ s.brass = 0 ∧ s.harp = 0 := by
  cases s with
  | mk a b c d =>
    simp only [choirEnergySq]
    constructor
    · intro h
      have ha := int_sq_nonneg a
      have hb := int_sq_nonneg b
      have hc := int_sq_nonneg c
      have hd := int_sq_nonneg d
      have ha0 : a * a = 0 := by omega
      have hb0 : b * b = 0 := by omega
      have hc0 : c * c = 0 := by omega
      have hd0 : d * d = 0 := by omega
      exact ⟨Int.mul_eq_zero.mp ha0 |>.elim id id,
             Int.mul_eq_zero.mp hb0 |>.elim id id,
             Int.mul_eq_zero.mp hc0 |>.elim id id,
             Int.mul_eq_zero.mp hd0 |>.elim id id⟩
    · rintro ⟨rfl, rfl, rfl, rfl⟩
      rfl

/-- Amplitude-driven Higgs mass parameter `mu^2(A) = A^2 - A_crit^2`. -/
def higgsMassParam (s : ChoirState) (aCritSq : Int) : Int :=
  choirEnergySq s - aCritSq

/-- **Crescendo SSB Phase-Transition Theorem:** A pianissimo passage below threshold
    (`A1^2 < A_crit^2`) lies strictly in the unbroken ivory vacuum (`mu^2 < 0`), while
    a fortissimo crescendo above threshold (`A2^2 > A_crit^2`) crosses strictly into
    the spontaneously broken saturated chromatic phase (`mu^2 > 0`). -/
theorem crescendo_crosses_ssb_threshold (sQuiet sLoud : ChoirState) (aCritSq : Int)
    (hQ : choirEnergySq sQuiet < aCritSq)
    (hL : choirEnergySq sLoud > aCritSq) :
    higgsMassParam sQuiet aCritSq < 0 ∧ higgsMassParam sLoud aCritSq > 0 := by
  simp only [higgsMassParam]
  omega

/-- **Tutti Orchestral Superposition Monotonicity:** Adding a nonzero brass or
    percussion entrance to a solo string passage strictly increases total amplitude
    energy, pushing the dress closer to or deeper inside the broken chromatic phase. -/
theorem tutti_entrance_increases_energy (str br : Int) (hBr : br ≠ 0) :
    choirEnergySq ⟨str, 0, br, 0⟩ > choirEnergySq ⟨str, 0, 0, 0⟩ := by
  simp only [choirEnergySq]
  have hpos : br * br > 0 := by
    by_cases h : br > 0
    · exact Int.mul_pos h h
    · have hn : -br > 0 := by omega
      have hp := Int.mul_pos hn hn
      have heq : (-br) * (-br) = br * br := by grind
      omega
  omega

/-! ## 2. Polyphonic Four-Voice Chords and Tymoczko Voice-Leading Metrics -/

/-- A 4-voice symphonic vertical sonority `(v1, v2, v3, v4)` in integer pitch units. -/
structure Chord4 where
  v1 : Int
  v2 : Int
  v3 : Int
  v4 : Int
  deriving DecidableEq, Repr

/-- Uniform pitch transposition `T_k` acting across all four symphonic voices. -/
def transposeChord4 (k : Int) (c : Chord4) : Chord4 :=
  ⟨c.v1 + k, c.v2 + k, c.v3 + k, c.v4 + k⟩

/-- Tymoczko `L_1` voice-leading distance between two four-voice chords. -/
def voiceLeadingL1 (a b : Chord4) : Nat :=
  (a.v1 - b.v1).natAbs + (a.v2 - b.v2).natAbs +
  (a.v3 - b.v3).natAbs + (a.v4 - b.v4).natAbs

/-- **Transposition Group Action Law:** `T_k1 (T_k2 c) = T_(k1 + k2) c`. -/
theorem transposeChord4_add (k1 k2 : Int) (c : Chord4) :
    transposeChord4 k1 (transposeChord4 k2 c) = transposeChord4 (k1 + k2) c := by
  cases c
  simp only [transposeChord4]
  grind

private theorem natAbs_sub_symm (x y : Int) : (x - y).natAbs = (y - x).natAbs := by omega
private theorem natAbs_sub_triangle (x y z : Int) :
    (x - z).natAbs ≤ (x - y).natAbs + (y - z).natAbs := by omega

/-- **Voice-Leading Symmetry:** `d_VL(a, b) = d_VL(b, a)`. -/
theorem voiceLeadingL1_symm (a b : Chord4) :
    voiceLeadingL1 a b = voiceLeadingL1 b a := by
  rcases a with ⟨a1, a2, a3, a4⟩
  rcases b with ⟨b1, b2, b3, b4⟩
  simp only [voiceLeadingL1]
  rw [natAbs_sub_symm a1 b1, natAbs_sub_symm a2 b2, natAbs_sub_symm a3 b3, natAbs_sub_symm a4 b4]

/-- **Transposition Invariance of Voice-Leading Distance:** Transposing an entire
    symphonic progression by `k` semitones preserves all inter-chord voice-leading
    distances identically (global tonal gauge symmetry). -/
theorem voiceLeadingL1_transpose_invariant (k : Int) (a b : Chord4) :
    voiceLeadingL1 (transposeChord4 k a) (transposeChord4 k b) = voiceLeadingL1 a b := by
  rcases a with ⟨a1, a2, a3, a4⟩
  rcases b with ⟨b1, b2, b3, b4⟩
  have hk : ∀ x y : Int, (x + k - (y + k)) = x - y := by intro x y; omega
  simp only [voiceLeadingL1, transposeChord4, hk]

/-- **Triangle Inequality for Symphonic Voice-Leading:** Direct voice leading
    never exceeds a two-step harmonic progression (`d_VL(a, c) <= d_VL(a, b) + d_VL(b, c)`). -/
theorem voiceLeadingL1_triangle (a b c : Chord4) :
    voiceLeadingL1 a c ≤ voiceLeadingL1 a b + voiceLeadingL1 b c := by
  rcases a with ⟨a1, a2, a3, a4⟩
  rcases b with ⟨b1, b2, b3, b4⟩
  rcases c with ⟨c1, c2, c3, c4⟩
  simp only [voiceLeadingL1]
  have h1 := natAbs_sub_triangle a1 b1 c1
  have h2 := natAbs_sub_triangle a2 b2 c2
  have h3 := natAbs_sub_triangle a3 b3 c3
  have h4 := natAbs_sub_triangle a4 b4 c4
  omega

/-- **Pitch-Interval Curvature Invariance Under Transposition:** The vertical harmonic
    spread (`v4 - v1`) and inner chord spacing (`(v3 - v2)`) driving bodice-to-skirt
    ratio are strictly invariant under global orchestral transposition. -/
theorem chord_spread_transpose_invariant (k : Int) (c : Chord4) :
    let tc := transposeChord4 k c
    (tc.v4 - tc.v1 = c.v4 - c.v1) ∧ (tc.v3 - tc.v2 = c.v3 - c.v2) := by
  cases c
  simp only [transposeChord4]
  omega

/-- **Parallel-Voice Contrapuntal Conservation:** Uniformly shifting a chord across
    time preserves zero net voice-crossing parity (`sum (b_i - a_i) = 4*k`). -/
theorem parallel_motion_net_shift (k : Int) (c : Chord4) :
    let tc := transposeChord4 k c
    (tc.v1 - c.v1) + (tc.v2 - c.v2) + (tc.v3 - c.v3) + (tc.v4 - c.v4) = 4 * k := by
  cases c
  simp only [transposeChord4]
  omega

end Noetarium.SymphonicDress.SymphonicCounterpoint

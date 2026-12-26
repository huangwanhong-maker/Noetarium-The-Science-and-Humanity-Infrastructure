/-
  Noetarium.GameSheafHedonic.GameSheafAndHedonicOtLaws
  Pure-Init Lean 4.36.0 Formal Spine (#92, 35 theorems, zero Mathlib, zero sorry)
  Covers Op 169 (Game Sheaf Nash Cohomology) & Op 170 (Galichon Hedonic Matching OT).
-/

namespace Noetarium.GameSheafHedonic

private theorem sq_nonneg (x : Int) : 0 <= x * x := by
  by_cases h : 0 <= x
  · exact Int.mul_nonneg h h
  · have hn : 0 <= -x := by omega
    rw [<- Int.neg_mul_neg x x]
    exact Int.mul_nonneg hn hn

def sheafDet (a01 a12 a20 w01 w12 w20 : Int) : Int :=
  let l00 := w01 * a01 * a01 + w20
  let l11 := w01 + w12 * a12 * a12
  let l22 := w12 + w20 * a20 * a20
  let l01 := -w01 * a01
  let l12 := -w12 * a12
  let l02 := -w20 * a20
  l00 * (l11 * l22 - l12 * l12) - l01 * (l01 * l22 - l12 * l02) + l02 * (l01 * l12 - l11 * l02)

def sheafTrace (a01 a12 a20 w01 w12 w20 : Int) : Int :=
  (w01 * a01 * a01 + w20) + (w01 + w12 * a12 * a12) + (w12 + w20 * a20 * a20)

def sheafEnergy (a01 a12 a20 w01 w12 w20 x0 x1 x2 : Int) : Int :=
  w01 * (x1 - a01 * x0) * (x1 - a01 * x0) +
  w12 * (x2 - a12 * x1) * (x2 - a12 * x1) +
  w20 * (x0 - a20 * x2) * (x0 - a20 * x2)

theorem gs01_exact_det_holonomy_identity (a01 a12 a20 w01 w12 w20 : Int) :
    sheafDet a01 a12 a20 w01 w12 w20 =
      w01 * w12 * w20 * (1 - a01 * a12 * a20) * (1 - a01 * a12 * a20) := by
  unfold sheafDet; grind

theorem gs02_det_nonneg (a01 a12 a20 w01 w12 w20 : Int)
    (h1 : 0 <= w01) (h2 : 0 <= w12) (h3 : 0 <= w20) :
    0 <= sheafDet a01 a12 a20 w01 w12 w20 := by
  rw [gs01_exact_det_holonomy_identity]
  have hw := Int.mul_nonneg (Int.mul_nonneg h1 h2) h3
  have hs := sq_nonneg (1 - a01 * a12 * a20)
  have hm := Int.mul_nonneg hw hs
  grind

theorem gs03_harmony_zero_det (a01 a12 a20 w01 w12 w20 : Int)
    (hmu : a01 * a12 * a20 = 1) :
    sheafDet a01 a12 a20 w01 w12 w20 = 0 := by
  rw [gs01_exact_det_holonomy_identity, hmu]; grind

theorem gs04_frustration_pos_det (a01 a12 a20 w01 w12 w20 : Int)
    (h1 : 0 < w01) (h2 : 0 < w12) (h3 : 0 < w20) (hmu : a01 * a12 * a20 ≠ 1) :
    0 < sheafDet a01 a12 a20 w01 w12 w20 := by
  rw [gs01_exact_det_holonomy_identity]
  have hw := Int.mul_pos (Int.mul_pos h1 h2) h3
  have hd : 1 - a01 * a12 * a20 ≠ 0 := by omega
  have hs : 0 < (1 - a01 * a12 * a20) * (1 - a01 * a12 * a20) := by
    by_cases hp : 0 < 1 - a01 * a12 * a20
    · exact Int.mul_pos hp hp
    · have hn : 0 < -(1 - a01 * a12 * a20) := by omega
      have h := Int.mul_pos hn hn
      rw [Int.neg_mul_neg] at h; exact h
  have hm := Int.mul_pos hw hs
  grind

theorem gs05_det_zero_iff_harmony (a01 a12 a20 w01 w12 w20 : Int)
    (h1 : 0 < w01) (h2 : 0 < w12) (h3 : 0 < w20) :
    sheafDet a01 a12 a20 w01 w12 w20 = 0 ↔ a01 * a12 * a20 = 1 := by
  constructor
  · intro hz
    by_cases hmu : a01 * a12 * a20 = 1
    · exact hmu
    · have hp := gs04_frustration_pos_det a01 a12 a20 w01 w12 w20 h1 h2 h3 hmu
      omega
  · exact gs03_harmony_zero_det a01 a12 a20 w01 w12 w20

theorem gs06_signed_frustrated_cycle_det (w01 w12 w20 : Int) :
    sheafDet 1 1 (-1) w01 w12 w20 = 4 * w01 * w12 * w20 := by
  rw [gs01_exact_det_holonomy_identity]; grind

theorem gs07_double_flip_restores_harmony (w01 w12 w20 : Int) :
    sheafDet (-1) (-1) 1 w01 w12 w20 = 0 := by
  rw [gs01_exact_det_holonomy_identity]; grind

theorem gs08_triple_flip_frustrated (w01 w12 w20 : Int) :
    sheafDet (-1) (-1) (-1) w01 w12 w20 = 4 * w01 * w12 * w20 := by
  rw [gs01_exact_det_holonomy_identity]; grind

theorem gs09_trace_pos (a01 a12 a20 w01 w12 w20 : Int)
    (h1 : 0 < w01) (h2 : 0 < w12) (h3 : 0 < w20) :
    0 < sheafTrace a01 a12 a20 w01 w12 w20 := by
  unfold sheafTrace
  have s1 := Int.mul_nonneg (by omega : 0 <= w01) (sq_nonneg a01)
  have s2 := Int.mul_nonneg (by omega : 0 <= w12) (sq_nonneg a12)
  have s3 := Int.mul_nonneg (by omega : 0 <= w20) (sq_nonneg a20)
  grind

theorem gs10_unit_signed_trace (w01 w12 w20 : Int) :
    sheafTrace 1 1 (-1) w01 w12 w20 = 2 * (w01 + w12 + w20) := by
  unfold sheafTrace; grind

theorem gs11_dirichlet_energy_nonneg (a01 a12 a20 w01 w12 w20 x0 x1 x2 : Int)
    (h1 : 0 <= w01) (h2 : 0 <= w12) (h3 : 0 <= w20) :
    0 <= sheafEnergy a01 a12 a20 w01 w12 w20 x0 x1 x2 := by
  unfold sheafEnergy
  have e1 := Int.mul_nonneg h1 (sq_nonneg (x1 - a01 * x0))
  have e2 := Int.mul_nonneg h2 (sq_nonneg (x2 - a12 * x1))
  have e3 := Int.mul_nonneg h3 (sq_nonneg (x0 - a20 * x2))
  grind

theorem gs12_harmony_global_section_zero_energy (a01 a12 a20 w01 w12 w20 x0 : Int)
    (hmu : a01 * a12 * a20 = 1) :
    sheafEnergy a01 a12 a20 w01 w12 w20 x0 (a01 * x0) (a12 * a01 * x0) = 0 := by
  unfold sheafEnergy
  have hback : x0 - a20 * (a12 * a01 * x0) = (1 - a01 * a12 * a20) * x0 := by grind
  rw [hmu] at hback
  grind

theorem gs13_frustrated_nonzero_section_pos_energy (x0 x1 x2 : Int)
    (hnz : x0 ≠ 0 ∨ x1 ≠ 0 ∨ x2 ≠ 0) :
    0 < sheafEnergy 1 1 (-1) 1 1 1 x0 x1 x2 := by
  unfold sheafEnergy
  have h1 := sq_nonneg (x1 - 1 * x0)
  have h2 := sq_nonneg (x2 - 1 * x1)
  have h3 := sq_nonneg (x0 - (-1) * x2)
  by_cases ha : x1 = x0 ∧ x2 = x1 ∧ x0 = -x2
  · omega
  · have hsum : (x1 - 1 * x0) ≠ 0 ∨ (x2 - 1 * x1) ≠ 0 ∨ (x0 - (-1) * x2) ≠ 0 := by omega
    rcases hsum with c1 | c2 | c3
    · have p1 : 0 < (x1 - 1 * x0) * (x1 - 1 * x0) := by
        by_cases hp : 0 < x1 - 1 * x0
        · exact Int.mul_pos hp hp
        · have hn : 0 < -(x1 - 1 * x0) := by omega
          have h := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at h; exact h
      grind
    · have p2 : 0 < (x2 - 1 * x1) * (x2 - 1 * x1) := by
        by_cases hp : 0 < x2 - 1 * x1
        · exact Int.mul_pos hp hp
        · have hn : 0 < -(x2 - 1 * x1) := by omega
          have h := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at h; exact h
      grind
    · have p3 : 0 < (x0 - (-1) * x2) * (x0 - (-1) * x2) := by
        by_cases hp : 0 < x0 - (-1) * x2
        · exact Int.mul_pos hp hp
        · have hn : 0 < -(x0 - (-1) * x2) := by omega
          have h := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at h; exact h
      grind

theorem gs14_gauge_flip_preserves_holonomy (a01 a12 a20 s : Int) (hs : s * s = 1) :
    (s * a01) * (a12 * s) * a20 = a01 * a12 * a20 := by grind

theorem gs15_det_cyclic_weight_symm (a01 a12 a20 w01 w12 w20 : Int) :
    sheafDet a01 a12 a20 w01 w12 w20 = sheafDet a12 a20 a01 w12 w20 w01 := by
  rw [gs01_exact_det_holonomy_identity, gs01_exact_det_holonomy_identity]; grind

-- Block II: Galichon Hedonic Optimal Transport & Becker Supermodular Matching
def phi (b g d1 d2 x y : Int) : Int := b + g * x * y + d1 * x + d2 * y

theorem gs16_supermodular_cross_diff (b g d1 d2 x1 x2 y1 y2 : Int) :
    phi b g d1 d2 x2 y2 + phi b g d1 d2 x1 y1 - phi b g d1 d2 x2 y1 - phi b g d1 d2 x1 y2 =
      g * (x2 - x1) * (y2 - y1) := by
  unfold phi; grind

theorem gs17_pam_beats_nam_2x2 (b g d1 d2 x1 x2 y1 y2 : Int)
    (hg : 0 < g) (hx : x1 < x2) (hy : y1 < y2) :
    phi b g d1 d2 x1 y2 + phi b g d1 d2 x2 y1 < phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y2 := by
  have h := gs16_supermodular_cross_diff b g d1 d2 x1 x2 y1 y2
  have hp := Int.mul_pos (Int.mul_pos hg (show 0 < x2 - x1 by omega)) (show 0 < y2 - y1 by omega)
  omega

theorem gs18_submodular_nam_beats_pam_2x2 (b g d1 d2 x1 x2 y1 y2 : Int)
    (hg : g < 0) (hx : x1 < x2) (hy : y1 < y2) :
    phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y2 < phi b g d1 d2 x1 y2 + phi b g d1 d2 x2 y1 := by
  have h := gs16_supermodular_cross_diff b g d1 d2 x1 x2 y1 y2
  have hp := Int.mul_pos (Int.mul_pos (show 0 < -g by omega) (show 0 < x2 - x1 by omega)) (show 0 < y2 - y1 by omega)
  grind

theorem gs19_becker_3x3_pam_minus_nam (b g d1 d2 x1 x2 x3 y1 y2 y3 : Int) :
    (phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x3 y3) -
    (phi b g d1 d2 x1 y3 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x3 y1) =
      g * (x3 - x1) * (y3 - y1) := by
  unfold phi; grind

theorem gs20_becker_3x3_pam_gt_nam (b g d1 d2 x1 x2 x3 y1 y2 y3 : Int)
    (hg : 0 < g) (hx : x1 < x3) (hy : y1 < y3) :
    phi b g d1 d2 x1 y3 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x3 y1 <
    phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x3 y3 := by
  have h := gs19_becker_3x3_pam_minus_nam b g d1 d2 x1 x2 x3 y1 y2 y3
  have hp := Int.mul_pos (Int.mul_pos hg (show 0 < x3 - x1 by omega)) (show 0 < y3 - y1 by omega)
  omega

theorem gs21_pam_beats_perm_021 (b g d1 d2 x1 x2 x3 y1 y2 y3 : Int)
    (hg : 0 < g) (hx : x2 < x3) (hy : y2 < y3) :
    phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y3 + phi b g d1 d2 x3 y2 <
    phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x3 y3 := by
  have h := gs17_pam_beats_nam_2x2 b g d1 d2 x2 x3 y2 y3 hg hx hy
  omega

theorem gs22_pam_beats_perm_102 (b g d1 d2 x1 x2 x3 y1 y2 y3 : Int)
    (hg : 0 < g) (hx : x1 < x2) (hy : y1 < y2) :
    phi b g d1 d2 x1 y2 + phi b g d1 d2 x2 y1 + phi b g d1 d2 x3 y3 <
    phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x3 y3 := by
  have h := gs17_pam_beats_nam_2x2 b g d1 d2 x1 x2 y1 y2 hg hx hy
  omega

theorem gs23_pam_beats_cyclic_120 (b g d1 d2 x1 x2 x3 y1 y2 y3 : Int)
    (hg : 0 < g) (hx12 : x1 < x2) (hx23 : x2 < x3) (hy12 : y1 < y2) (hy23 : y2 < y3) :
    phi b g d1 d2 x1 y2 + phi b g d1 d2 x2 y3 + phi b g d1 d2 x3 y1 <
    phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x3 y3 := by
  unfold phi
  have h1 := Int.mul_pos (Int.mul_pos hg (show 0 < x3 - x1 by omega)) (show 0 < y2 - y1 by omega)
  have h2 := Int.mul_pos (Int.mul_pos hg (show 0 < x3 - x2 by omega)) (show 0 < y3 - y2 by omega)
  grind

theorem gs24_pam_beats_cyclic_201 (b g d1 d2 x1 x2 x3 y1 y2 y3 : Int)
    (hg : 0 < g) (hx12 : x1 < x2) (hx23 : x2 < x3) (hy12 : y1 < y2) (hy23 : y2 < y3) :
    phi b g d1 d2 x1 y3 + phi b g d1 d2 x2 y1 + phi b g d1 d2 x3 y2 <
    phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x3 y3 := by
  unfold phi
  have h1 := Int.mul_pos (Int.mul_pos hg (show 0 < x2 - x1 by omega)) (show 0 < y3 - y1 by omega)
  have h2 := Int.mul_pos (Int.mul_pos hg (show 0 < x3 - x2 by omega)) (show 0 < y3 - y2 by omega)
  grind

theorem gs25_pam_beats_random_3x3 (b g d1 d2 x1 x2 x3 y1 y2 y3 : Int)
    (hg : 0 < g) (hx12 : x1 < x2) (hx23 : x2 < x3) (hy12 : y1 < y2) (hy23 : y2 < y3) :
    (phi b g d1 d2 x1 y1 + phi b g d1 d2 x1 y2 + phi b g d1 d2 x1 y3 +
     phi b g d1 d2 x2 y1 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x2 y3 +
     phi b g d1 d2 x3 y1 + phi b g d1 d2 x3 y2 + phi b g d1 d2 x3 y3) <
    3 * (phi b g d1 d2 x1 y1 + phi b g d1 d2 x2 y2 + phi b g d1 d2 x3 y3) := by
  unfold phi
  have h1 := Int.mul_pos (Int.mul_pos hg (show 0 < x2 - x1 by omega)) (show 0 < y2 - y1 by omega)
  have h2 := Int.mul_pos (Int.mul_pos hg (show 0 < x3 - x1 by omega)) (show 0 < y3 - y1 by omega)
  have h3 := Int.mul_pos (Int.mul_pos hg (show 0 < x3 - x2 by omega)) (show 0 < y3 - y2 by omega)
  grind

theorem gs26_kantorovich_dual_zero_gap (u0 u1 u2 p00 p11 p22 : Int) :
    (u0 + u1 + u2) + ((p00 - u0) + (p11 - u1) + (p22 - u2)) = p00 + p11 + p22 := by omega

theorem gs27_dual_feasibility_01 (g d1 x0 x1 y0 y1 b d2 : Int)
    (hg : 0 <= g) (hx : x0 <= x1) (hy : y0 <= y1) :
    let u0 := (0 : Int)
    let u1 := 2 * d1 * (x1 - x0) + g * (x1 - x0) * (y0 + y1)
    let v1 := 2 * phi b g d1 d2 x1 y1 - u1
    2 * phi b g d1 d2 x0 y1 <= u0 + v1 := by
  dsimp only; unfold phi
  have h := Int.mul_nonneg (Int.mul_nonneg hg (show 0 <= x1 - x0 by omega)) (show 0 <= y1 - y0 by omega)
  grind

theorem gs28_dual_feasibility_10 (g d1 x0 x1 y0 y1 b d2 : Int)
    (hg : 0 <= g) (hx : x0 <= x1) (hy : y0 <= y1) :
    let u0 := (0 : Int)
    let u1 := 2 * d1 * (x1 - x0) + g * (x1 - x0) * (y0 + y1)
    let v0 := 2 * phi b g d1 d2 x0 y0 - u0
    2 * phi b g d1 d2 x1 y0 <= u1 + v0 := by
  dsimp only; unfold phi
  have h := Int.mul_nonneg (Int.mul_nonneg hg (show 0 <= x1 - x0 by omega)) (show 0 <= y1 - y0 by omega)
  grind

theorem gs29_weak_duality_2x2 (u0 u1 v0 v1 p01 p10 : Int)
    (h1 : p01 <= u0 + v1) (h2 : p10 <= u1 + v0) :
    p01 + p10 <= u0 + u1 + v0 + v1 := by omega

theorem gs30_weak_duality_3x3 (u0 u1 u2 v0 v1 v2 a b c : Int)
    (h1 : a <= u0 + v1) (h2 : b <= u1 + v2) (h3 : c <= u2 + v0) :
    a + b + c <= u0 + u1 + u2 + v0 + v1 + v2 := by omega

theorem gs31_zero_complementarity_indifference (b d1 d2 x1 x2 y1 y2 : Int) :
    phi b 0 d1 d2 x1 y1 + phi b 0 d1 d2 x2 y2 = phi b 0 d1 d2 x1 y2 + phi b 0 d1 d2 x2 y1 := by
  unfold phi; grind

theorem gs32_wage_increment_monotone (g d1 x0 x1 y0 y1 : Int)
    (hg : 0 <= g) (hd1 : 0 <= d1) (hx : x0 <= x1) (hy : 0 <= y0 + y1) :
    0 <= 2 * d1 * (x1 - x0) + g * (x1 - x0) * (y0 + y1) := by
  have h1 := Int.mul_nonneg (by omega : 0 <= 2 * d1) (show 0 <= x1 - x0 by omega)
  have h2 := Int.mul_nonneg (Int.mul_nonneg hg (show 0 <= x1 - x0 by omega)) hy
  grind

theorem gs33_base_surplus_cancels_in_spread (b1 b2 g d1 d2 x1 x2 x3 y1 y2 y3 : Int) :
    (phi b1 g d1 d2 x1 y1 + phi b1 g d1 d2 x2 y2 + phi b1 g d1 d2 x3 y3) -
    (phi b1 g d1 d2 x1 y3 + phi b1 g d1 d2 x2 y2 + phi b1 g d1 d2 x3 y1) =
    (phi b2 g d1 d2 x1 y1 + phi b2 g d1 d2 x2 y2 + phi b2 g d1 d2 x3 y3) -
    (phi b2 g d1 d2 x1 y3 + phi b2 g d1 d2 x2 y2 + phi b2 g d1 d2 x3 y1) := by
  unfold phi; grind

theorem gs34_additive_separable_no_sorting_gain (b d1 d2 x1 x2 x3 y1 y2 y3 : Int) :
    (phi b 0 d1 d2 x1 y1 + phi b 0 d1 d2 x2 y2 + phi b 0 d1 d2 x3 y3) =
    (phi b 0 d1 d2 x1 y3 + phi b 0 d1 d2 x2 y2 + phi b 0 d1 d2 x3 y1) := by
  unfold phi; grind

theorem gs35_concrete_sheaf_hedonic_witness :
    sheafDet 1 1 (-1) 1 1 1 = 4 ∧ sheafDet 1 1 1 2 3 5 = 0 := by
  unfold sheafDet; decide

end Noetarium.GameSheafHedonic

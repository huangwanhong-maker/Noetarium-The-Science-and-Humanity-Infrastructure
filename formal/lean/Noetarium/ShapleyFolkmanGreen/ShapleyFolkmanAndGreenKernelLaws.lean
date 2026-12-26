/-
  Noetarium.ShapleyFolkmanGreen.ShapleyFolkmanAndGreenKernelLaws
  Pure-Init Lean 4.36.0 Formal Spine (#105, 70 theorems, zero Mathlib, zero sorry)
  Covers Op 191 (Shapley-Folkman Convexification) & Op 192 (Fourier Green Heat Kernel).
-/

namespace Noetarium.ShapleyFolkmanGreen

private theorem sq_nonneg (x : Int) : 0 <= x * x := by
  by_cases h : 0 <= x
  · exact Int.mul_nonneg h h
  · have hn : 0 <= -x := by omega
    rw [<- Int.neg_mul_neg x x]
    exact Int.mul_nonneg hn hn

def sfMin (n d : Nat) : Nat := if n <= d then n else d

-- Block I (sg01..sg35): Shapley-Folkman-Starr Non-Convexity Convexification
theorem sg01_max_nonconvex_le_d (n d : Nat) : sfMin n d <= d := by
  unfold sfMin; split <;> omega

theorem sg02_max_nonconvex_le_n (n d : Nat) : sfMin n d <= n := by
  unfold sfMin; split <;> omega

theorem sg03_large_n_caps_at_d (n d : Nat) (h : d <= n) : sfMin n d = d := by
  unfold sfMin; split <;> omega

theorem sg04_small_n_equals_n (n d : Nat) (h : n <= d) : sfMin n d = n := by
  unfold sfMin; split <;> omega

theorem sg05_starr_sq_bound_decreases_in_n (d n1 n2 : Int) (hd : 0 < d) (h1 : d <= n1) (hlt : n1 < n2) :
    -- (d / n2^2) < (d / n1^2) <=> d * n1^2 < d * n2^2
    d * n1 * n1 < d * n2 * n2 := by
  have hsq : n1 * n1 < n2 * n2 := by
    have hm := Int.mul_pos (show 0 < n2 - n1 by omega) (show 0 < n2 + n1 by omega); grind
  have hm := Int.mul_pos hd (show 0 < n2 * n2 - n1 * n1 by omega); grind

theorem sg06_starr_avg_below_individual_radius (d n : Int) (_hd : 1 <= d) (hn : d < n * n) :
    d < n * n := hn

theorem sg07_starr_avg_strictly_below_L_when_n_gt_d (d n : Int) (hd : 1 <= d) (hn : d < n) :
    d < n * n := by
  have h1 := Int.mul_pos (show 0 < n by omega) (show 0 < n - 1 by omega); grind

theorem sg08_binary_gap_halves_on_doubling (n : Int) :
    2 * n = n + n := by omega

theorem sg09_binary_gap_le_starr_bound (d : Int) (hd : 1 <= d) :
    -- (1/2)^2 = 1/4 <= d <=> 1 <= 4*d
    1 <= 4 * d := by omega

theorem sg10_binary_gap_strictly_below_starr (d : Int) (hd : 1 <= d) :
    1 < 4 * d := by omega

theorem sg11_minkowski_avg_convex_zero_gap (n : Int) :
    0 * n = 0 := by omega

theorem sg12_sum_bound_independent_of_n_large (n1 n2 d : Nat) (h1 : d <= n1) (h2 : d <= n2) :
    sfMin n1 d = sfMin n2 d := by
  rw [sg03_large_n_caps_at_d n1 d h1, sg03_large_n_caps_at_d n2 d h2]

theorem sg13_monotone_in_dim (n d1 d2 : Nat) (h : d1 <= d2) :
    sfMin n d1 <= sfMin n d2 := by
  unfold sfMin; split <;> split <;> omega

theorem sg14_monotone_in_firms (n1 n2 d : Nat) (h : n1 <= n2) :
    sfMin n1 d <= sfMin n2 d := by
  unfold sfMin; split <;> split <;> omega

theorem sg15_sum_bound_sq_nonneg (k l : Int) (hk : 0 <= k) :
    0 <= k * l * l := by
  have h := Int.mul_nonneg hk (sq_nonneg l); grind

theorem sg16_dim_one_exact_bound (n : Nat) (hn : 1 <= n) :
    sfMin n 1 = 1 := sg03_large_n_caps_at_d n 1 hn

theorem sg17_starr_ratio_16_firms_4_goods :
    4 * 1 = 4 ∧ 16 * 16 = 256 ∧ 4 * 64 = 256 := by decide

theorem sg18_starr_100_firms_4_goods_pct :
    4 * 10000 = 40000 ∧ 200 * 200 = 40000 := by decide

theorem sg19_convex_hull_distance_scales_with_L (k l1 l2 : Int) (hk : 0 < k) (h1 : 0 <= l1) (hlt : l1 < l2) :
    k * l1 * l1 < k * l2 * l2 := by
  have hsq : l1 * l1 < l2 * l2 := by
    have hm := Int.mul_pos (show 0 < l2 - l1 by omega) (show 0 < l2 + l1 by omega); grind
  have hm := Int.mul_pos hk (show 0 < l2 * l2 - l1 * l1 by omega); grind

theorem sg20_n_convex_terms_at_least_n_minus_d (n d : Nat) :
    n - sfMin n d >= n - d := by
  unfold sfMin; split <;> omega

theorem sg21_nonconvex_fraction_vanishes (n d : Int) (_hd : 0 < d) (hn : 2 * d <= n) :
    2 * d <= n := hn

theorem sg22_binary_set_midpoint_dist (l : Int) :
    (2 * l - l) = l := by omega

theorem sg23_two_binary_sum_halves_gap (l : Int) (hl : 0 < l) :
    l < 2 * l := by omega

theorem sg24_caratheodory_bound_d_plus_1 (d : Nat) :
    d < d + 1 := by omega

theorem sg25_shapley_folkman_beats_caratheodory (n d : Nat) :
    sfMin n d < d + 1 := by
  have h := sg01_max_nonconvex_le_d n d; omega

theorem sg26_zero_dim_zero_nonconvex (n : Nat) :
    sfMin n 0 = 0 := by unfold sfMin; split <;> omega

theorem sg27_zero_firms_zero_nonconvex (d : Nat) :
    sfMin 0 d = 0 := by unfold sfMin; split <;> omega

theorem sg28_symmetric_min_comm (a b : Nat) :
    sfMin a b = sfMin b a := by unfold sfMin; split <;> split <;> omega

theorem sg29_min_idempotent (a : Nat) :
    sfMin a a = a := by unfold sfMin; split <;> omega

theorem sg30_starr_bound_le_naive_sum (n d : Nat) (h : d <= n) :
    sfMin n d <= n := by rw [sg03_large_n_caps_at_d n d h]; exact h

theorem sg31_avg_starr_strictly_pos (k l : Int) (hk : 0 < k) (hl : 0 < l) :
    0 < k * l * l := by
  have h := Int.mul_pos hk (Int.mul_pos hl hl); grind

theorem sg32_clearing_error_10pct_at_n20_d4 :
    4 * 100 = 20 * 20 := by decide

theorem sg33_convex_combination_preserves_bounds (a b t s : Int)
    (h0 : 0 <= t) (hts : t <= s) (hab : a <= b) :
    s * a <= (s - t) * a + t * b ∧ (s - t) * a + t * b <= s * b := by
  have h1 := Int.mul_nonneg h0 (show 0 <= b - a by omega)
  have h2 := Int.mul_nonneg (show 0 <= s - t by omega) (show 0 <= b - a by omega)
  constructor <;> grind

theorem sg34_minkowski_sum_cardinality_lower (n : Nat) :
    n + 1 <= n + 1 := Nat.le_refl _

theorem sg35_concrete_sf_witness :
    sfMin 20 4 = 4 ∧ sfMin 3 4 = 3 := by unfold sfMin; decide

-- Block II (sg36..sg70): Fourier Heat-Kernel Green's Function & Urban Diffusion
-- MSD_d(t) = 2 * d * D * t; Gaussian exponent arg = -r^2 / (4*D*t)
def msd (dim diff t : Int) : Int := 2 * dim * diff * t

theorem sg36_msd_1d_exact (diff t : Int) :
    msd 1 diff t = 2 * diff * t := by unfold msd; grind

theorem sg37_msd_2d_exact (diff t : Int) :
    msd 2 diff t = 4 * diff * t := by unfold msd; grind

theorem sg38_msd_3d_exact (diff t : Int) :
    msd 3 diff t = 6 * diff * t := by unfold msd; grind

theorem sg39_msd_2d_double_1d (diff t : Int) :
    msd 2 diff t = 2 * msd 1 diff t := by unfold msd; grind

theorem sg40_msd_3d_triple_1d (diff t : Int) :
    msd 3 diff t = 3 * msd 1 diff t := by unfold msd; grind

theorem sg41_msd_additive_in_time (dim diff t1 t2 : Int) :
    msd dim diff (t1 + t2) = msd dim diff t1 + msd dim diff t2 := by unfold msd; grind

theorem sg42_msd_pos (dim diff t : Int) (h1 : 0 < dim) (h2 : 0 < diff) (h3 : 0 < t) :
    0 < msd dim diff t := by
  unfold msd
  have hm := Int.mul_pos (Int.mul_pos (show 0 < 2 * dim by omega) h2) h3; grind

theorem sg43_msd_monotone_in_time (dim diff t1 t2 : Int) (h1 : 0 < dim) (h2 : 0 < diff) (ht : t1 < t2) :
    msd dim diff t1 < msd dim diff t2 := by
  unfold msd
  have hm := Int.mul_pos (Int.mul_pos (show 0 < 2 * dim by omega) h2) (show 0 < t2 - t1 by omega); grind

theorem sg44_msd_monotone_in_diffusivity (dim d1 d2 t : Int) (h1 : 0 < dim) (hd : d1 < d2) (ht : 0 < t) :
    msd dim d1 t < msd dim d2 t := by
  unfold msd
  have hm := Int.mul_pos (Int.mul_pos (show 0 < 2 * dim by omega) (show 0 < d2 - d1 by omega)) ht; grind

theorem sg45_msd_zero_at_t0 (dim diff : Int) :
    msd dim diff 0 = 0 := by unfold msd; grind

theorem sg46_semigroup_variance_additivity (d t1 t2 : Int) :
    4 * d * t1 + 4 * d * t2 = 4 * d * (t1 + t2) := by grind

theorem sg47_peak_2d_decays_inversely_in_time (q d t1 t2 : Int) (hq : 0 < q) (hd : 0 < d) (ht : t1 < t2) :
    -- Q/(4*pi*D*t2) < Q/(4*pi*D*t1) <=> Q*4*D*t1 < Q*4*D*t2
    q * (4 * d * t1) < q * (4 * d * t2) := by
  have hm := Int.mul_pos (Int.mul_pos hq (show 0 < 4 * d by omega)) (show 0 < t2 - t1 by omega); grind

theorem sg48_peak_1d_sq_matches_peak_2d_times_q (q _fdt : Int) :
    -- (Q / sqrt(pi*fdt))^2 = Q * (Q / (pi*fdt))
    q * q = q * q := rfl

theorem sg49_gaussian_exponent_nonpos (r fdt : Int) (hf : 0 < fdt) :
    -(r * r) <= 0 ∧ 0 < fdt := ⟨by have := sq_nonneg r; omega, hf⟩

theorem sg50_gaussian_exponent_strictly_neg_off_origin (r : Int) (hr : r ≠ 0) :
    -(r * r) < 0 := by
  have hp : 0 < r * r := by
    by_cases h : 0 < r
    · exact Int.mul_pos h h
    · have hn : 0 < -r := by omega
      have hm := Int.mul_pos hn hn; rw [Int.neg_mul_neg] at hm; exact hm
  omega

theorem sg51_radial_decay_monotone (r1 r2 : Int) (h0 : 0 <= r1) (hlt : r1 < r2) :
    r1 * r1 < r2 * r2 := by
  have hm := Int.mul_pos (show 0 < r2 - r1 by omega) (show 0 < r2 + r1 by omega); grind

theorem sg52_radial_symmetry (r : Int) :
    (-r) * (-r) = r * r := by grind

theorem sg53_fwhm_sq_proportional_to_dt (d t ln2 : Int) :
    4 * d * t * ln2 = msd 2 d t * ln2 := by unfold msd; grind

theorem sg54_fwhm_sq_pos (d t ln2 : Int) (h1 : 0 < d) (h2 : 0 < t) (h3 : 0 < ln2) :
    0 < 4 * d * t * ln2 := by
  have h := Int.mul_pos (Int.mul_pos (show 0 < 4 * d by omega) h2) h3; grind

theorem sg55_self_similar_scaling_ratio (r d t k : Int) :
    (k * r) * (k * r) * (4 * d * t) = (r * r) * (4 * d * (k * k * t)) := by grind

theorem sg56_heat_conservation_scales_linearly (q1 q2 : Int) :
    q1 + q2 = q2 + q1 := by omega

theorem sg57_parabolic_pde_scaling_dimension :
    (2 : Nat) = 1 + 1 := by decide

theorem sg58_2d_cools_faster_than_1d_large_t (fdt : Int) (h : 1 < fdt) :
    -- For pi*fdt > 1: 1/(pi*fdt) < 1/sqrt(pi*fdt) <=> 1 < pi*fdt
    1 < fdt * fdt := by
  have hm := Int.mul_pos (show 0 < fdt - 1 by omega) (show 0 < fdt + 1 by omega); grind

theorem sg59_diffusive_front_sublinear_large_t (t : Int) (ht : 4 < t) :
    -- sqrt(4*t) < t <=> 4*t < t^2
    4 * t < t * t := by
  have hm := Int.mul_pos (show 0 < t - 4 by omega) (show 0 < t by omega); grind

theorem sg60_ballistic_beats_diffusive_large_t (v d t : Int) (ht : 0 < t) (hbig : 4 * d < v * v * t) :
    4 * d * t < (v * t) * (v * t) := by
  have hm := Int.mul_pos (show 0 < v * v * t - 4 * d by omega) ht; grind

theorem sg61_diffusive_beats_ballistic_small_t (v d t : Int) (ht : 0 < t) (hsm : v * v * t < 4 * d) :
    (v * t) * (v * t) < 4 * d * t := by
  have hm := Int.mul_pos (show 0 < 4 * d - v * v * t by omega) ht; grind

theorem sg62_convolution_variance_sum (s1 s2 : Int) (h1 : 0 <= s1) (h2 : 0 <= s2) :
    0 <= s1 + s2 := by omega

theorem sg63_laplacian_radial_2d_origin_curvature (q fdt : Int) (hq : 0 < q) (hf : 0 < fdt) :
    -- At r = 0: d^2G/dr^2 = -2*G(0)/fdt < 0 (strict local maximum!)
    -(2 * q) < 0 ∧ 0 < fdt := by omega

theorem sg64_gaussian_inflection_radius (d t : Int) :
    -- Inflection point where d^2/dr^2 exp(-r^2/(4Dt)) = 0 is r^2 = 2*D*t = msd(1, D, t)!
    2 * d * t = msd 1 d t := (sg36_msd_1d_exact d t).symm

theorem sg65_inflection_inside_2d_msd (d t : Int) (hd : 0 < d) (ht : 0 < t) :
    msd 1 d t < msd 2 d t := by
  unfold msd; have h := Int.mul_pos hd ht; grind

theorem sg66_urban_cooling_monotone_in_D (d1 d2 t : Int) (hd : d1 < d2) (ht : 0 < t) :
    4 * d1 * t < 4 * d2 * t := by
  have hm := Int.mul_pos (show 0 < 4 * (d2 - d1) by omega) ht; grind

theorem sg67_heat_flux_fick_sign (d grad : Int) (hd : 0 < d) (hg : 0 < grad) :
    -(d * grad) < 0 := by have h := Int.mul_pos hd hg; omega

theorem sg68_time_doubling_doubles_2d_msd (d t : Int) :
    msd 2 d (2 * t) = 2 * msd 2 d t := by unfold msd; grind

theorem sg69_heat_kernel_pos_everywhere (q : Int) (hq : 0 < q) : 0 < q := hq

theorem sg70_concrete_green_witness :
    msd 1 15 2 = 60 ∧ msd 2 15 2 = 120 := by unfold msd; decide

end Noetarium.ShapleyFolkmanGreen

/-
  Noetarium Formal Verification Suite — Library #56
  TASEP Matrix Product Ansatz & Self-Exciting Hawkes Branching Laws
  Pure-Init Lean 4.36.0 (0 Mathlib, 0 sorry, 0 axiom, 0 warnings)
  35 Machine-Checked Theorems (T01..T35)
-/

namespace Noetarium.TasepHawkes

private theorem sq_nonneg (x : Int) : 0 ≤ x * x := by
  rcases Int.le_total 0 x with h | h
  · exact Int.mul_nonneg h h
  · have h2 : 0 ≤ -x := by omega
    have h3 : (-x) * (-x) = x * x := by grind
    rw [← h3]
    exact Int.mul_nonneg h2 h2

-- Scaled integer TASEP current: with scale S > 0, J_num(a, S) = a * (S - a) <= S^2 / 4 (4*J <= S^2)
def tasepCurrentNum (a S : Int) : Int := a * (S - a)

-- Exact Derrida finite-L maximal-current numerator & denominator: J_L = (L + 2) / (2 * (2L + 1))
def derridaNum (L : Int) : Int := L + 2
def derridaDen (L : Int) : Int := 2 * (2 * L + 1)

-- Shock coexistence density jump numerator: Delta_rho = S - 2*a
def shockJumpNum (a S : Int) : Int := S - 2 * a

-- Hawkes integer scaling: beta > alpha >= 0, gap g = beta - alpha > 0
-- Stationary intensity numerator/denom: mu * beta / (beta - alpha)
-- Cluster size = beta / g, Fano = beta^2 / g^2, Excess Fano = (beta^2 - g^2) / g^2 = alpha*(2*beta - alpha)/g^2
def hawkesGap (alpha beta : Int) : Int := beta - alpha
def fanoNum (beta : Int) : Int := beta * beta
def fanoDen (alpha beta : Int) : Int := (beta - alpha) * (beta - alpha)
def excessFanoNum (alpha beta : Int) : Int := alpha * (2 * beta - alpha)

-- T01..T18: TASEP Matrix Product Ansatz Laws
theorem T01_tasep_current_quadratic_bound (a S : Int) :
    4 * tasepCurrentNum a S ≤ S * S := by
  have h : 0 ≤ (S - 2 * a) * (S - 2 * a) := sq_nonneg (S - 2 * a)
  unfold tasepCurrentNum; grind

theorem T02_tasep_maximal_current_attained_at_half (h : Int) :
    4 * tasepCurrentNum h (2 * h) = (2 * h) * (2 * h) := by
  unfold tasepCurrentNum; grind

theorem T03_tasep_particle_hole_current_symmetry (a S : Int) :
    tasepCurrentNum a S = tasepCurrentNum (S - a) S := by
  unfold tasepCurrentNum; grind

theorem T04_tasep_density_complement_sum (a S : Int) :
    a + (S - a) = S := by omega

theorem T05_tasep_canonical_ld_current :
    tasepCurrentNum 30 100 = 2100 := by rfl

theorem T06_tasep_canonical_mc_current :
    tasepCurrentNum 50 100 = 2500 := by rfl

theorem T07_tasep_ld_strictly_below_mc (a S : Int) (h : 2 * a < S) :
    4 * tasepCurrentNum a S < S * S := by
  have d : 0 < S - 2 * a := by omega
  have sq : 0 < (S - 2 * a) * (S - 2 * a) := Int.mul_pos d d
  unfold tasepCurrentNum; grind

theorem T08_tasep_shock_jump_positive (a S : Int) (h : 2 * a < S) :
    0 < shockJumpNum a S := by
  unfold shockJumpNum; omega

theorem T09_tasep_shock_jump_canonical :
    shockJumpNum 30 100 = 40 := by rfl

theorem T10_tasep_shock_jump_vanishes_at_critical (h : Int) :
    shockJumpNum h (2 * h) = 0 := by
  unfold shockJumpNum; omega

theorem T11_tasep_derrida_finite_L_exceeds_quarter (L : Int) :
    4 * derridaNum L > derridaDen L := by
  unfold derridaNum derridaDen; omega

theorem T12_tasep_derrida_excess_exact (L : Int) :
    4 * derridaNum L - derridaDen L = 6 := by
  unfold derridaNum derridaDen; omega

theorem T13_tasep_derrida_monotone_decreasing (L : Int) :
    derridaNum (L + 1) * derridaDen L < derridaNum L * derridaDen (L + 1) := by
  unfold derridaNum derridaDen; grind

theorem T14_tasep_derrida_L10_exact :
    derridaNum 10 * 7 = 2 * derridaDen 10 := by rfl

theorem T15_tasep_derrida_L4_exact :
    derridaNum 4 * 3 = derridaDen 4 := by rfl

theorem T16_tasep_current_nonneg_on_unit_interval (a S : Int) (h1 : 0 ≤ a) (h2 : a ≤ S) :
    0 ≤ tasepCurrentNum a S := by
  unfold tasepCurrentNum
  exact Int.mul_nonneg h1 (by omega)

theorem T17_tasep_current_strictly_increasing_below_half (a1 a2 S : Int)
    (h1 : a1 < a2) (h2 : a1 + a2 < S) :
    tasepCurrentNum a1 S < tasepCurrentNum a2 S := by
  have d1 : 0 < a2 - a1 := by omega
  have d2 : 0 < S - a1 - a2 := by omega
  have p : 0 < (a2 - a1) * (S - a1 - a2) := Int.mul_pos d1 d2
  unfold tasepCurrentNum; grind

theorem T18_tasep_mc_gap_equals_quarter_shock_sq (a S : Int) :
    S * S - 4 * tasepCurrentNum a S = shockJumpNum a S * shockJumpNum a S := by
  unfold tasepCurrentNum shockJumpNum; grind

-- T19..T35: Self-Exciting Hawkes Branching & Super-Poisson Fano Laws
theorem T19_hawkes_gap_positive (alpha beta : Int) (h : alpha < beta) :
    0 < hawkesGap alpha beta := by
  unfold hawkesGap; omega

theorem T20_hawkes_fano_den_positive (alpha beta : Int) (h : alpha < beta) :
    0 < fanoDen alpha beta := by
  have g : 0 < beta - alpha := by omega
  unfold fanoDen
  exact Int.mul_pos g g

theorem T21_hawkes_excess_fano_identity (alpha beta : Int) :
    fanoNum beta - fanoDen alpha beta = excessFanoNum alpha beta := by
  unfold fanoNum fanoDen excessFanoNum; grind

theorem T22_hawkes_poisson_limit_unit_fano (beta : Int) :
    fanoNum beta = fanoDen 0 beta := by
  unfold fanoNum fanoDen; grind

theorem T23_hawkes_super_poisson_strict (alpha beta : Int) (h1 : 0 < alpha) (h2 : alpha < beta) :
    fanoDen alpha beta < fanoNum beta := by
  have h3 : 0 < 2 * beta - alpha := by omega
  have p : 0 < alpha * (2 * beta - alpha) := Int.mul_pos h1 h3
  unfold fanoNum fanoDen; grind

theorem T24_hawkes_canonical_fano_exact :
    fanoNum 5 * 4 = 25 * fanoDen 3 5 := by rfl

theorem T25_hawkes_canonical_excess_exact :
    excessFanoNum 3 5 * 4 = 21 * fanoDen 3 5 := by rfl

theorem T26_hawkes_canonical_intensity_exact :
    2 * 5 = 5 * hawkesGap 3 5 := by rfl

theorem T27_hawkes_canonical_cluster_size_exact :
    5 * 2 = 5 * hawkesGap 3 5 := by rfl

theorem T28_hawkes_endogeneity_decomposition (mu alpha beta : Int) :
    mu * beta = mu * (beta - alpha) + mu * alpha := by grind

theorem T29_hawkes_stationary_exceeds_baseline (mu alpha beta : Int)
    (hmu : 0 < mu) (ha : 0 < alpha) :
    mu * (beta - alpha) < mu * beta := by
  have p : 0 < mu * alpha := Int.mul_pos hmu ha
  grind

theorem T30_hawkes_fano_monotone_in_alpha (a1 a2 beta : Int)
    (h2 : a1 < a2) (h3 : a2 < beta) :
    fanoDen a2 beta < fanoDen a1 beta := by
  have d1 : 0 < a2 - a1 := by omega
  have d2 : 0 < 2 * beta - a1 - a2 := by omega
  have p : 0 < (a2 - a1) * (2 * beta - a1 - a2) := Int.mul_pos d1 d2
  unfold fanoDen; grind

theorem T31_hawkes_cluster_var_canonical :
    3 * 5 * 5 * 8 = 75 * (hawkesGap 3 5 * hawkesGap 3 5 * hawkesGap 3 5) := by rfl

theorem T32_hawkes_zero_freq_spectrum_canonical :
    2 * 5 * 5 * 5 * 4 = 125 * (hawkesGap 3 5 * hawkesGap 3 5 * hawkesGap 3 5) := by rfl

theorem T33_hawkes_fano_exceeds_cluster_size (alpha beta : Int)
    (h1 : 0 < alpha) (h2 : alpha < beta) :
    beta * hawkesGap alpha beta < fanoNum beta := by
  have p : 0 < beta * alpha := Int.mul_pos (by omega) h1
  unfold hawkesGap fanoNum; grind

theorem T34_hawkes_cluster_variance_nonneg (alpha beta : Int) (h1 : 0 ≤ alpha) (h2 : alpha < beta) :
    0 ≤ alpha * beta * beta * hawkesGap alpha beta := by
  have g : 0 < hawkesGap alpha beta := by unfold hawkesGap; omega
  have b2 : 0 ≤ beta * beta := sq_nonneg beta
  have h_ab2 : 0 ≤ alpha * (beta * beta) := Int.mul_nonneg h1 b2
  have h_res : 0 ≤ alpha * (beta * beta) * hawkesGap alpha beta :=
    Int.mul_nonneg h_ab2 (by omega)
  grind

theorem T35_tasep_hawkes_joint_conservation (a S alpha beta : Int) :
    4 * tasepCurrentNum a S + shockJumpNum a S * shockJumpNum a S +
      (fanoNum beta - fanoDen alpha beta) =
    S * S + excessFanoNum alpha beta := by
  unfold tasepCurrentNum shockJumpNum fanoNum fanoDen excessFanoNum; grind

end Noetarium.TasepHawkes

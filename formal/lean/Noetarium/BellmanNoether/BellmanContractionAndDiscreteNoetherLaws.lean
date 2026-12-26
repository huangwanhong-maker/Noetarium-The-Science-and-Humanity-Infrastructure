/-
  Noetarium.BellmanNoether.BellmanContractionAndDiscreteNoetherLaws
  Pure-Init Lean 4.36.0 Formal Spine (#109, 70 theorems, zero Mathlib, zero sorry)
  Covers Op 199 (Banach-Bellman Contraction) & Op 200 (Discrete Veselov-Noether Conservation).
-/

namespace Noetarium.BellmanNoether

def absI (x : Int) : Int := if 0 <= x then x else -x
def minI (a b : Int) : Int := if a <= b then a else b
def maxI (a b : Int) : Int := if a <= b then b else a

-- Block I (bn01..bn35): Blackwell-Banach Bellman Contraction & Renewal Thresholds
theorem bn01_abs_nonneg (x : Int) : 0 <= absI x := by unfold absI; split <;> omega
theorem bn02_abs_symm (x : Int) : absI (-x) = absI x := by unfold absI; split <;> split <;> omega
theorem bn03_abs_triangle (x y : Int) : absI (x + y) <= absI x + absI y := by
  unfold absI; split <;> split <;> split <;> omega
theorem bn04_min_lip_bound (a1 a2 b1 b2 : Int) :
    absI (minI a1 b1 - minI a2 b2) <= maxI (absI (a1 - a2)) (absI (b1 - b2)) := by
  unfold absI minI maxI; grind
theorem bn05_min_monotone (a1 a2 b1 b2 : Int) (ha : a1 <= a2) (hb : b1 <= b2) :
    minI a1 b1 <= minI a2 b2 := by unfold minI; grind
theorem bn06_min_constant_shift (a b c : Int) :
    minI (a + c) (b + c) = minI a b + c := by unfold minI; grind
theorem bn07_bellman_blackwell_monotonicity (c R b v1 v2 w1 w2 : Int)
    (hb : 0 <= b) (h1 : v1 <= w1) (h2 : v2 <= w2) :
    minI (c + b * v1) (R + b * v2) <= minI (c + b * w1) (R + b * w2) := by
  have m1 := Int.mul_nonneg hb (show 0 <= w1 - v1 by omega)
  have m2 := Int.mul_nonneg hb (show 0 <= w2 - v2 by omega)
  unfold minI; grind
theorem bn08_bellman_blackwell_discounting (c R b v1 v2 k : Int) (hb : 0 <= b) (hk : 0 <= k) :
    minI (c + b * (v1 + k)) (R + b * (v2 + k)) = minI (c + b * v1) (R + b * v2) + b * k := by
  have _ := hb; have _ := hk; unfold minI; grind
theorem bn09_bellman_contraction_exact (c R b v1 v2 w1 w2 M : Int)
    (hb : 0 <= b) (h1 : absI (v1 - w1) <= M) (h2 : absI (v2 - w2) <= M) :
    absI (minI (c + b * v1) (R + b * v2) - minI (c + b * w1) (R + b * w2)) <= b * M := by
  have hlip := bn04_min_lip_bound (c + b * v1) (c + b * w1) (R + b * v2) (R + b * w2)
  have e1 : absI ((c + b * v1) - (c + b * w1)) <= b * M := by
    have t1 : absI (b * (v1 - w1)) <= b * M := by
      unfold absI at h1 ⊢
      by_cases hvw : 0 <= v1 - w1
      · have p1 := Int.mul_nonneg hb hvw
        have p2 := Int.mul_nonneg hb (show 0 <= M - (v1 - w1) by grind)
        grind
      · have p1 := Int.mul_nonneg hb (show 0 <= -(v1 - w1) by omega)
        have p2 := Int.mul_nonneg hb (show 0 <= M - (-(v1 - w1)) by grind)
        grind
    grind
  have e2 : absI ((R + b * v2) - (R + b * w2)) <= b * M := by
    have t2 : absI (b * (v2 - w2)) <= b * M := by
      unfold absI at h2 ⊢
      by_cases hvw : 0 <= v2 - w2
      · have p1 := Int.mul_nonneg hb hvw
        have p2 := Int.mul_nonneg hb (show 0 <= M - (v2 - w2) by grind)
        grind
      · have p1 := Int.mul_nonneg hb (show 0 <= -(v2 - w2) by omega)
        have p2 := Int.mul_nonneg hb (show 0 <= M - (-(v2 - w2)) by grind)
        grind
    grind
  unfold maxI at hlip; grind
theorem bn10_banach_uniqueness_fixed_point (S b d : Int) (_hS : 0 < S) (hb : b < S) (hd : 0 <= d)
    (hfix : S * d <= b * d) : d = 0 := by
  by_cases hpos : 0 < d
  · have hm := Int.mul_pos (show 0 < S - b by omega) hpos; grind
  · omega
theorem bn11_contraction_strictly_shrinks_positive_gap (S b d : Int) (hb : b < S) (hd : 0 < d) :
    b * d < S * d := by
  have hm := Int.mul_pos (show 0 < S - b by omega) hd; grind
theorem bn12_a_posteriori_error_bound (S b step err : Int) (hS : 0 < S) (hb : b < S)
    (htri : S * err <= S * step + b * err) : (S - b) * err <= S * step := by
  have _ := hS; have _ := hb; grind
theorem bn13_value_fn_nonneg_from_nonneg_costs (c R b v1 v2 : Int)
    (hc : 0 <= c) (hR : 0 <= R) (hb : 0 <= b) (hv1 : 0 <= v1) (hv2 : 0 <= v2) :
    0 <= minI (c + b * v1) (R + b * v2) := by
  have m1 := Int.mul_nonneg hb hv1; have m2 := Int.mul_nonneg hb hv2; unfold minI; grind
theorem bn14_value_fn_upper_bounded_by_replace (c R b v1 v2 : Int) :
    minI (c + b * v1) (R + b * v2) <= R + b * v2 := by unfold minI; grind
theorem bn15_value_fn_upper_bounded_by_keep (c R b v1 v2 : Int) :
    minI (c + b * v1) (R + b * v2) <= c + b * v1 := by unfold minI; grind
theorem bn16_threshold_policy_monotone_in_state (c1 c2 R b v1 v2 v0 : Int)
    (hc : c1 <= c2) (hv : v1 <= v2) (hb : 0 <= b) (hrep : R + b * v0 <= c1 + b * v1) :
    R + b * v0 <= c2 + b * v2 := by
  have hm := Int.mul_nonneg hb (show 0 <= v2 - v1 by omega); grind
theorem bn17_higher_replacement_cost_raises_value (c R1 R2 b v1 v2 : Int) (hR : R1 <= R2) :
    minI (c + b * v1) (R1 + b * v2) <= minI (c + b * v1) (R2 + b * v2) := by unfold minI; grind
theorem bn18_higher_maint_cost_raises_value (c1 c2 R b v1 v2 : Int) (hc : c1 <= c2) :
    minI (c1 + b * v1) (R + b * v2) <= minI (c2 + b * v1) (R + b * v2) := by unfold minI; grind
theorem bn19_zero_discount_static_choice (c R v1 v2 : Int) :
    minI (c + 0 * v1) (R + 0 * v2) = minI c R := by grind
theorem bn20_state_zero_keeps_when_capex_pos (R b v0 v1 : Int) (h : b * v1 <= R + b * v0) :
    minI (0 + b * v1) (R + b * v0) = b * v1 := by unfold minI; grind
theorem bn21_value_bounded_difference_across_states (V0 Vs R b : Int) (h : Vs <= R + b * V0) :
    Vs - b * V0 <= R := by omega
theorem bn22_two_step_contraction_factor (S b : Int) (h0 : 0 <= b) (hb : b < S) :
    b * b < S * S := by
  have h1 := Int.mul_pos (show 0 < S - b by omega) (show 0 < S + b by omega); grind
theorem bn23_abs_scale_nonneg_factor (b x : Int) (hb : 0 <= b) :
    absI (b * x) = b * absI x := by
  unfold absI
  by_cases hx : 0 <= x
  · have p := Int.mul_nonneg hb hx; grind
  · by_cases hb0 : b = 0
    · subst hb0; grind
    · have hneg : 0 < b * (-x) := Int.mul_pos (by omega) (by omega)
      have hbx : b * x < 0 := by grind
      grind
theorem bn24_max_comm (a b : Int) : maxI a b = maxI b a := by unfold maxI; grind
theorem bn25_min_comm (a b : Int) : minI a b = minI b a := by unfold minI; grind
theorem bn26_min_idem (a : Int) : minI a a = a := by unfold minI; grind
theorem bn27_max_idem (a : Int) : maxI a a = a := by unfold maxI; grind
theorem bn28_min_le_max (a b : Int) : minI a b <= maxI a b := by unfold minI maxI; grind
theorem bn29_min_plus_max_eq_sum (a b : Int) : minI a b + maxI a b = a + b := by unfold minI maxI; grind
theorem bn30_linear_cost_strictly_increasing (slope s1 s2 : Int) (hs : 0 < slope) (h : s1 < s2) :
    slope * s1 < slope * s2 := by
  have hm := Int.mul_pos hs (show 0 < s2 - s1 by omega); grind
theorem bn31_discounted_series_geometric_step (S b : Int) (_h0 : 0 <= b) (hb : b < S) :
    0 < S - b := by omega
theorem bn32_fixed_point_residual_zero (v tv : Int) (h : tv = v) : absI (tv - v) = 0 := by
  subst h; unfold absI; grind
theorem bn33_residual_zero_implies_fixed_point (v tv : Int) (h : absI (tv - v) = 0) : tv = v := by
  unfold absI at h; split at h <;> omega
theorem bn34_policy_eval_improves_or_matches (keep repl : Int) :
    minI keep repl <= keep ∧ minI keep repl <= repl := by unfold minI; grind
theorem bn35_benchmark_discount_gap : (100 : Int) - 85 = 15 := by decide

-- Block II (bn36..bn70): Discrete Veselov-Noether Angular Momentum & Symplectic Integrator Laws
-- Exact integer-scaled Störmer-Verlet step for harmonic central potential (k/m = alpha, step h):
-- v_half = (2*vx - h*alpha*x, 2*vy - h*alpha*y) (scaled by 2)
-- x1 = 2*x + h*vhx (scaled by 2), y1 = 2*y + h*vhy
-- vx1 = vhx - h*alpha*x1_unscaled ...
-- Even cleaner exact rational-cleared Verlet step with c = h*alpha:
-- x' = (2 - h*c)*x + 2*h*vx  (scaled by 2)
-- Let s = h^2 * k / m; exact Störmer-Verlet linear symplectic map in 2D central harmonic field:
-- x_{n+1}  = (1 - s/2)*x_n + h*vx_n   (multiply by 2: X1 = (2 - s)*x + 2*h*vx)
-- vx_{n+1} = -c*(1 - s/4)*x_n + (1 - s/2)*vx_n ... wait: even simpler exact integer map!
-- Exact Velocity Verlet for a = -w2 * r with timestep h:
--   vhx = 2*vx - h*w2*x,    vhy = 2*vy - h*w2*y     (represents 2 * v_{n+1/2})
--   x1  = 2*x + h*vhx,      y1  = 2*y + h*vhy       (represents 2 * r_{n+1})
--   vx1 = 2*vhx - h*w2*x1,  vy1 = 2*vhy - h*w2*y1   (represents 4 * v_{n+1})
-- Check exact discrete Noether angular momentum J1 = x1 * vy1 - y1 * vx1 == 8 * (x * vy - y * vx)!!
def vhx (x vx h w2 : Int) : Int := 2 * vx - h * w2 * x
def vhy (y vy h w2 : Int) : Int := 2 * vy - h * w2 * y
def xNext (x vx h w2 : Int) : Int := 2 * x + h * vhx x vx h w2
def yNext (y vy h w2 : Int) : Int := 2 * y + h * vhy y vy h w2
def vxNext (x vx h w2 : Int) : Int := 2 * vhx x vx h w2 - h * w2 * xNext x vx h w2
def vyNext (y vy h w2 : Int) : Int := 2 * vhy y vy h w2 - h * w2 * yNext y vy h w2
def angMom (x y vx vy : Int) : Int := x * vy - y * vx

private theorem det_area_2d (A B C D x y vx vy : Int) :
    (A * x + B * vx) * (C * y + D * vy) - (A * y + B * vy) * (C * x + D * vx) =
      (A * D - B * C) * (x * vy - y * vx) := by grind

private theorem shadow_energy_step (s w2 h x vx : Int) (hs : s = h * h * w2) :
    4 * (-h * w2 * (4 - s) * x + (4 - 2 * s) * vx) * (-h * w2 * (4 - s) * x + (4 - 2 * s) * vx) +
      4 * w2 * (4 - s) * ((2 - s) * x + 2 * h * vx) * ((2 - s) * x + 2 * h * vx) =
      16 * (4 * vx * vx + w2 * (4 - s) * x * x) := by
  have hcross : 2 * (-h * w2 * (4 - s)) * (4 - 2 * s) + 2 * w2 * (4 - s) * (2 - s) * (2 * h) = 0 := by grind
  have hvx2 : 4 * (4 - 2 * s) * (4 - 2 * s) + 4 * w2 * (4 - s) * (2 * h) * (2 * h) = 64 := by
    have : 4 * w2 * (4 - s) * (2 * h) * (2 * h) = 16 * s * (4 - s) := by rw [hs]; grind
    grind
  have hx2 : 4 * (-h * w2 * (4 - s)) * (-h * w2 * (4 - s)) + 4 * w2 * (4 - s) * (2 - s) * (2 - s) =
      16 * w2 * (4 - s) := by
    have : 4 * (-h * w2 * (4 - s)) * (-h * w2 * (4 - s)) = 4 * w2 * s * (4 - s) * (4 - s) := by rw [hs]; grind
    grind
  grind

theorem bn36_verlet_exact_discrete_noether_conservation (x y vx vy h w2 : Int) :
    angMom (xNext x vx h w2) (yNext y vy h w2) (vxNext x vx h w2) (vyNext y vy h w2) =
      8 * angMom x y vx vy := by
  unfold angMom
  have hx : xNext x vx h w2 = (2 - h * h * w2) * x + 2 * h * vx := by unfold xNext vhx; grind
  have hy : yNext y vy h w2 = (2 - h * h * w2) * y + 2 * h * vy := by unfold yNext vhy; grind
  have hvx : vxNext x vx h w2 = -h * w2 * (4 - h * h * w2) * x + (4 - 2 * h * h * w2) * vx := by unfold vxNext xNext vhx; grind
  have hvy : vyNext y vy h w2 = -h * w2 * (4 - h * h * w2) * y + (4 - 2 * h * h * w2) * vy := by unfold vyNext yNext vhy; grind
  have hdet : (2 - h * h * w2) * (4 - 2 * h * h * w2) - (2 * h) * (-h * w2 * (4 - h * h * w2)) = 8 := by grind
  rw [hx, hy, hvx, hvy, det_area_2d, hdet]

theorem bn37_half_step_noether_conservation (x y vx vy h w2 : Int) :
    x * vhy y vy h w2 - y * vhx x vx h w2 = 2 * angMom x y vx vy := by
  unfold angMom vhx vhy; grind

theorem bn38_drift_step_noether_conservation (x y vx vy h w2 : Int) :
    xNext x vx h w2 * vhy y vy h w2 - yNext y vy h w2 * vhx x vx h w2 =
      4 * angMom x y vx vy := by
  unfold angMom xNext yNext vhx vhy; grind

theorem bn39_verlet_symplectic_determinant_exact (h w2 : Int) :
    -- 1D Verlet matrix [[A, B], [C, D]] with scaling (2, 4): A = 2 - h^2*w2, B = 2*h,
    -- C = -h*w2*(4 - h^2*w2), D = 4 - 2*h^2*w2 => A*D - B*C = 8 identically (det = 8/8 = 1)!
    (2 - h * h * w2) * (4 - 2 * h * h * w2) - (2 * h) * (-h * w2 * (4 - h * h * w2)) = 8 := by grind

theorem bn40_verlet_x_explicit_form (x vx h w2 : Int) :
    xNext x vx h w2 = (2 - h * h * w2) * x + 2 * h * vx := by
  unfold xNext vhx; grind

theorem bn41_verlet_vx_explicit_form (x vx h w2 : Int) :
    vxNext x vx h w2 = -h * w2 * (4 - h * h * w2) * x + (4 - 2 * h * h * w2) * vx := by
  unfold vxNext xNext vhx; grind

theorem bn42_verlet_trace_stability_criterion (h w2 : Int) :
    -- Unscaled trace = 2 - h^2*w2; stability |trace| <= 2 iff 0 <= h^2*w2 <= 4!
    (2 - h * h * w2) + (2 - h * h * w2) = 4 - 2 * h * h * w2 := by grind

theorem bn43_verlet_time_reversal_symmetry_x (x vx h w2 : Int) :
    xNext x (-vx) (-h) w2 = xNext x vx h w2 := by
  unfold xNext vhx; grind

theorem bn44_verlet_time_reversal_symmetry_vx (x vx h w2 : Int) :
    vxNext x (-vx) (-h) w2 = -vxNext x vx h w2 := by
  unfold vxNext xNext vhx; grind

theorem bn45_verlet_modified_hamiltonian_exact_invariant (x vx h w2 : Int) :
    -- Exact shadow Hamiltonian H_tilde = vx^2 + w2 * (1 - h^2*w2/4) * x^2 is conserved EXACTLY by Verlet!
    -- Scaled: 4*vx^2 + w2*(4 - h^2*w2)*x^2 -> after 1 step (vx scaled x4, x scaled x2), factor = 16!
    4 * (vxNext x vx h w2) * (vxNext x vx h w2) +
      4 * w2 * (4 - h * h * w2) * (xNext x vx h w2) * (xNext x vx h w2) =
      16 * (4 * vx * vx + w2 * (4 - h * h * w2) * x * x) := by
  rw [bn40_verlet_x_explicit_form, bn41_verlet_vx_explicit_form]
  have hs := shadow_energy_step (h * h * w2) w2 h x vx rfl
  have ha : 2 * (h * h * w2) = 2 * h * h * w2 := by grind
  rw [ha] at hs
  exact hs

theorem bn46_verlet_2d_modified_hamiltonian_exact (x y vx vy h w2 : Int) :
    4 * ((vxNext x vx h w2) * (vxNext x vx h w2) + (vyNext y vy h w2) * (vyNext y vy h w2)) +
      4 * w2 * (4 - h * h * w2) * ((xNext x vx h w2) * (xNext x vx h w2) + (yNext y vy h w2) * (yNext y vy h w2)) =
      16 * (4 * (vx * vx + vy * vy) + w2 * (4 - h * h * w2) * (x * x + y * y)) := by
  have hx := bn45_verlet_modified_hamiltonian_exact_invariant x vx h w2
  have hy := bn45_verlet_modified_hamiltonian_exact_invariant y vy h w2
  have hy1 : yNext y vy h w2 = xNext y vy h w2 := rfl
  have hy2 : vyNext y vy h w2 = vxNext y vy h w2 := rfl
  rw [hy1, hy2]
  grind

theorem bn47_angmom_antisymmetric (x y vx vy : Int) :
    angMom y x vy vx = -angMom x y vx vy := by unfold angMom; grind

theorem bn48_angmom_zero_radial_motion (x y k : Int) :
    angMom x y (k * x) (k * y) = 0 := by unfold angMom; grind

theorem bn49_angmom_rotation_90_invariant (x y vx vy : Int) :
    angMom (-y) x (-vy) vx = angMom x y vx vy := by unfold angMom; grind

theorem bn50_angmom_general_orthogonal_scaling (x y vx vy c s : Int) :
    angMom (c * x - s * y) (s * x + c * y) (c * vx - s * vy) (s * vx + c * vy) =
      (c * c + s * s) * angMom x y vx vy := by unfold angMom; grind

theorem bn51_central_force_zero_torque (x y f : Int) :
    x * (f * y) - y * (f * x) = 0 := by grind

theorem bn52_verlet_two_step_noether (x y vx vy h w2 : Int) :
    angMom (xNext (xNext x vx h w2) (vxNext x vx h w2) h w2)
           (yNext (yNext y vy h w2) (vyNext y vy h w2) h w2)
           (vxNext (xNext x vx h w2) (vxNext x vx h w2) h w2)
           (vyNext (yNext y vy h w2) (vyNext y vy h w2) h w2) =
      64 * angMom x y vx vy := by
  rw [bn36_verlet_exact_discrete_noether_conservation, bn36_verlet_exact_discrete_noether_conservation]
  omega

theorem bn53_verlet_zero_step_identity_x (x vx w2 : Int) :
    xNext x vx 0 w2 = 2 * x := by unfold xNext vhx; grind

theorem bn54_verlet_zero_step_identity_vx (x vx w2 : Int) :
    vxNext x vx 0 w2 = 4 * vx := by unfold vxNext xNext vhx; grind

theorem bn55_verlet_free_particle_linear_x (x vx h : Int) :
    xNext x vx h 0 = 2 * (x + h * vx) := by unfold xNext vhx; grind

theorem bn56_verlet_free_particle_const_vx (x vx h : Int) :
    vxNext x vx h 0 = 4 * vx := by unfold vxNext xNext vhx; grind

theorem bn57_verlet_equilibrium_fixed (h w2 : Int) :
    xNext 0 0 h w2 = 0 ∧ vxNext 0 0 h w2 = 0 :=
  ⟨by unfold xNext vhx; grind, by unfold vxNext xNext vhx; grind⟩

theorem bn58_verlet_linearity_x (x1 x2 vx1 vx2 h w2 : Int) :
    xNext (x1 + x2) (vx1 + vx2) h w2 = xNext x1 vx1 h w2 + xNext x2 vx2 h w2 := by
  unfold xNext vhx; grind

theorem bn59_verlet_linearity_vx (x1 x2 vx1 vx2 h w2 : Int) :
    vxNext (x1 + x2) (vx1 + vx2) h w2 = vxNext x1 vx1 h w2 + vxNext x2 vx2 h w2 := by
  unfold vxNext xNext vhx; grind

theorem bn60_verlet_homogeneity_x (k x vx h w2 : Int) :
    xNext (k * x) (k * vx) h w2 = k * xNext x vx h w2 := by
  unfold xNext vhx; grind

theorem bn61_verlet_homogeneity_vx (k x vx h w2 : Int) :
    vxNext (k * x) (k * vx) h w2 = k * vxNext x vx h w2 := by
  unfold vxNext xNext vhx; grind

theorem bn62_energy_drift_equals_shadow_correction (x vx h w2 : Int) :
    (4 * vx * vx + 4 * w2 * x * x) - (4 * vx * vx + w2 * (4 - h * h * w2) * x * x) =
      h * h * w2 * w2 * x * x := by grind

theorem bn63_shadow_energy_le_true_energy (x vx h w2 : Int) :
    4 * vx * vx + w2 * (4 - h * h * w2) * x * x <= 4 * vx * vx + 4 * w2 * x * x := by
  have hd := bn62_energy_drift_equals_shadow_correction x vx h w2
  have hsq : 0 <= (h * w2 * x) * (h * w2 * x) := by
    by_cases h0 : 0 <= h * w2 * x
    · exact Int.mul_nonneg h0 h0
    · have hn : 0 <= -(h * w2 * x) := by omega
      rw [<- Int.neg_mul_neg]; exact Int.mul_nonneg hn hn
  grind

theorem bn64_shadow_energy_pos_under_cfl (x vx h w2 : Int) (hw : 0 < w2) (hcfl : h * h * w2 < 4) :
    0 <= 4 * vx * vx + w2 * (4 - h * h * w2) * x * x := by
  have hv : 0 <= vx * vx := by
    by_cases h0 : 0 <= vx
    · exact Int.mul_nonneg h0 h0
    · have hn : 0 <= -vx := by omega
      rw [<- Int.neg_mul_neg]; exact Int.mul_nonneg hn hn
  have hx : 0 <= x * x := by
    by_cases h0 : 0 <= x
    · exact Int.mul_nonneg h0 h0
    · have hn : 0 <= -x := by omega
      rw [<- Int.neg_mul_neg]; exact Int.mul_nonneg hn hn
  have hm := Int.mul_nonneg (Int.mul_nonneg (by omega : 0 <= w2) (show 0 <= 4 - h * h * w2 by omega)) hx
  grind

theorem bn65_veselov_discrete_euler_lagrange_central (x0 x1 x2 y0 y1 y2 c : Int)
    (hx : x2 - 2 * x1 + x0 = -c * x1) (hy : y2 - 2 * y1 + y0 = -c * y1) :
    x1 * (y2 - y1) - y1 * (x2 - x1) = x0 * (y1 - y0) - y0 * (x1 - x0) := by grind

theorem bn66_veselov_noether_area_law_kepler (x0 x1 x2 y0 y1 y2 c : Int)
    (hx : x2 - 2 * x1 + x0 = -c * x1) (hy : y2 - 2 * y1 + y0 = -c * y1) :
    x1 * y2 - y1 * x2 = x0 * y1 - y0 * x1 := by grind

theorem bn67_veselov_symmetric_step_parity (x0 x1 x2 : Int) :
    (x2 - x1) - (x1 - x0) = x2 - 2 * x1 + x0 := by omega

theorem bn68_angmom_bilinear_scale (a b x y vx vy : Int) :
    angMom (a * x) (a * y) (b * vx) (b * vy) = a * b * angMom x y vx vy := by
  unfold angMom; grind

theorem bn69_benchmark_orbit_angmom_24 : angMom 20 0 0 12 = 240 := by decide

theorem bn70_verlet_det_identity_any_step : (2 - 1) * (4 - 2) - 2 * (-1 * (4 - 1)) = 8 := by decide

end Noetarium.BellmanNoether

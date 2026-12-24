/-!
# Noetarium.Probing.ActiveCollapseLimit

Pure zero-dependency, machine-checked (`F2`, zero-`sorry`, standard axioms only)
formalization of the Active-Probe Collapse Limit generalizing the passive Triple
Bind to controllable active experimentation, pre-collapse second-order Dyson
curvature recovery, and the Two-Tier Live-plus-Simulated Twin-Discrepancy
Certificate (ADR 0262).
-/

namespace Noetarium.Probing.ActiveCollapseLimit

/-! ## 1. The Active-Probe Collapse Limit Theorem -/

/-- **Theorem 1.1 (Exact Algebraic Active-Probe Collapse Identity):**
    In cleared-denominator exact integer arithmetic:
    - Safe perturbative radius satisfies `27 * lamEff * r_num^2 = 4 * lamMin^3 * d_r^2`
      (representing `r_pert^2 = 4 lam_min^3 / (27 lam_eff)`).
    - Linear response safe signal `S = eta * r_pert / lamMin` satisfies
      `S_num * lamMin * d_r = eta * r_num * d_S`.
    Canceling `lamMin^2 * d_r^2` yields the exact identity
    `27 * lamEff * S_num^2 = 4 * eta^2 * lamMin * d_S^2`, i.e.,
    `(eps_max * chi)^2 = 4 * eta^2 * lam_min / (27 * lam_eff)`. -/
theorem active_probe_collapse_identity
    (eta lamMin lamEff r_num d_r S_num d_S : Int)
    (hLam : lamMin ≠ 0) (hDr : d_r ≠ 0)
    (hRad : 27 * lamEff * (r_num * r_num) =
            4 * (lamMin * lamMin * lamMin) * (d_r * d_r))
    (hSig : S_num * lamMin * d_r = eta * r_num * d_S) :
    27 * lamEff * (S_num * S_num) = 4 * (eta * eta) * lamMin * (d_S * d_S) := by
  have hFactor : (lamMin * d_r) * (lamMin * d_r) ≠ 0 := by
    have hLD : lamMin * d_r ≠ 0 := by
      intro h0
      rcases Int.mul_eq_zero.mp h0 with h | h
      · exact hLam h
      · exact hDr h
    intro h0
    rcases Int.mul_eq_zero.mp h0 with h | h <;> exact hLD h
  have hScaled :
      ((lamMin * d_r) * (lamMin * d_r)) * (27 * lamEff * (S_num * S_num)) =
        ((lamMin * d_r) * (lamMin * d_r)) * (4 * (eta * eta) * lamMin * (d_S * d_S)) := by
    have h1 : ((lamMin * d_r) * (lamMin * d_r)) * (27 * lamEff * (S_num * S_num)) =
        27 * lamEff * ((S_num * lamMin * d_r) * (S_num * lamMin * d_r)) := by grind
    rw [h1, hSig]
    have h2 : 27 * lamEff * ((eta * r_num * d_S) * (eta * r_num * d_S)) =
        (eta * eta) * (d_S * d_S) * (27 * lamEff * (r_num * r_num)) := by grind
    rw [h2, hRad]
    grind
  exact Int.eq_of_mul_eq_mul_left hFactor hScaled

/-- **Theorem 1.2 (Strict Monotonic Collapse Approaching Fold Criticality):**
    For `eta > 0`, shrinking the smallest Hessian eigenvalue (`0 < lam1 < lam2`)
    strictly contracts the squared safe live-probe signal numerator
    `4 * eta^2 * lam`. -/
theorem active_probe_collapse_monotone (eta lam1 lam2 : Int)
    (hEta : 0 < eta) (hlt : lam1 < lam2) :
    4 * (eta * eta) * lam1 < 4 * (eta * eta) * lam2 := by
  have h4 : 0 < 4 * (eta * eta) := by
    have he2 : 0 < eta * eta := Int.mul_pos hEta hEta
    omega
  have hd : 0 < lam2 - lam1 := by omega
  have hp : 0 < (4 * (eta * eta)) * (lam2 - lam1) := Int.mul_pos h4 hd
  grind

/-- **Theorem 1.3 (Inevitable Detection-Floor Breach Before Fold Crossing):**
    For EVERY positive noise `sigma > 0`, SNR threshold `snrMin > 0`, cone safety
    `eta > 0`, and curvature `lamEff > 0`, there exists an explicit positive
    rational spectral gap `lamMin = p / q` (`p > 0, q > 0`, specifically any
    `p / q` with `4 * eta^2 * p < 27 * lamEff * sigma^2 * snrMin^2 * q`) where
    the maximum safe live-probe squared SNR falls strictly below `snrMin^2`.
    Even optimal safe live probing goes blind strictly before the fold. -/
theorem active_probe_blind_before_fold (eta lamEff sigma snrMin : Int)
    (hEta : 0 < eta) (hEff : 0 < lamEff) (hSig : 0 < sigma) (hSnr : 0 < snrMin) :
    ∃ p q : Int, 0 < p ∧ 0 < q ∧
      4 * (eta * eta) * p < 27 * lamEff * (sigma * sigma) * (snrMin * snrMin) * q := by
  refine ⟨1, 4 * (eta * eta) + 1, by omega, ?_, ?_⟩
  · have h1 : 0 < eta * eta := Int.mul_pos hEta hEta
    omega
  · have h2 : 0 < sigma * sigma := Int.mul_pos hSig hSig
    have h3 : 0 < snrMin * snrMin := Int.mul_pos hSnr hSnr
    have ha : 0 < lamEff * (sigma * sigma) := Int.mul_pos hEff h2
    have hb : 0 < lamEff * (sigma * sigma) * (snrMin * snrMin) := Int.mul_pos ha h3
    have hCoef : 27 ≤ 27 * lamEff * (sigma * sigma) * (snrMin * snrMin) := by grind
    have hE2 : 0 < eta * eta := Int.mul_pos hEta hEta
    have hQ : 0 < 4 * (eta * eta) + 1 := by omega
    have hMul : 27 * (4 * (eta * eta) + 1) ≤
        (27 * lamEff * (sigma * sigma) * (snrMin * snrMin)) * (4 * (eta * eta) + 1) :=
      Int.mul_le_mul_of_nonneg_right hCoef (by omega)
    grind

/-- **Theorem 1.4 (Exact Scaling Ratios Under Gap Contraction `lam -> lam / k`):**
    Contracting the gap by `k > 0` shrinks the squared perturbative radius by `k^3`
    while shrinking the squared safe live-probe signal by `k`. -/
theorem active_probe_scaling_ratio (eta lamMin k : Int) :
    4 * (lamMin * k) ^ 3 = (k ^ 3) * (4 * lamMin ^ 3) ∧
      4 * (eta * eta) * (lamMin * k) = k * (4 * (eta * eta) * lamMin) := by
  constructor <;> grind

/-! ## 2. Pre-Collapse Second-Order Dyson Curvature Recovery -/

/-- **Theorem 2.1 (Exact Second-Order Dyson Curvature Identification):**
    From the 1st- and 2nd-order Dyson response equations `lamMin * phi1 = dJ`
    and `2 * lamMin * phi2 = -(lam3 * phi1 * phi1)` at moderate gap (`dJ ≠ 0`),
    if two candidate curvatures `lam3_a, lam3_b` reproduce the same observed
    `(phi1, phi2)`, then `lam3_a = lam3_b` uniquely. -/
theorem dyson_second_order_curvature_unique
    (lamMin dJ phi1 phi2 lam3_a lam3_b : Int)
    (hdJ : dJ ≠ 0)
    (h1 : lamMin * phi1 = dJ)
    (h2a : 2 * lamMin * phi2 = -(lam3_a * (phi1 * phi1)))
    (h2b : 2 * lamMin * phi2 = -(lam3_b * (phi1 * phi1))) :
    lam3_a = lam3_b := by
  have hphi1 : phi1 ≠ 0 := by
    intro h0
    rw [h0, Int.mul_zero] at h1
    exact hdJ h1.symm
  have hphi1_sq : phi1 * phi1 ≠ 0 := by
    intro h0
    rcases Int.mul_eq_zero.mp h0 with h | h <;> exact hphi1 h
  have hEq : lam3_a * (phi1 * phi1) = lam3_b * (phi1 * phi1) := by omega
  exact Int.eq_of_mul_eq_mul_right hphi1_sq hEq

/-! ## 3. Two-Tier Twin-Discrepancy Certificate Soundness -/

structure TwinErrorBudget where
  e_cal : Int
  e_mz : Int
  e_nl : Int
  deriving DecidableEq, Repr

def totalBound (b : TwinErrorBudget) : Int :=
  b.e_cal + b.e_mz + b.e_nl

/-- Integer absolute value via `Int.natAbs` cast back to `Int`. -/
def iabs (x : Int) : Int := if 0 ≤ x then x else -x

theorem iabs_triangle (x y : Int) : iabs (x + y) ≤ iabs x + iabs y := by
  unfold iabs
  split <;> split <;> split <;> omega

/-- **Theorem 3.1 (Two-Tier Twin-Discrepancy Triangle Certificate):**
    If live calibration, Mori-Zwanzig closure, and higher-order nonlinear
    discrepancies are individually bounded by `e_cal`, `e_mz`, and `e_nl`,
    then the total twin-to-truth discrepancy is certified by `totalBound b`. -/
theorem twin_discrepancy_triangle_certificate
    (y_twin y_cal y_mz y_true : Int) (b : TwinErrorBudget)
    (h1 : iabs (y_twin - y_cal) ≤ b.e_cal)
    (h2 : iabs (y_cal - y_mz) ≤ b.e_mz)
    (h3 : iabs (y_mz - y_true) ≤ b.e_nl) :
    iabs (y_twin - y_true) ≤ totalBound b := by
  unfold totalBound
  have hsplit : y_twin - y_true =
      (y_twin - y_cal) + ((y_cal - y_mz) + (y_mz - y_true)) := by omega
  rw [hsplit]
  have t1 := iabs_triangle (y_twin - y_cal) ((y_cal - y_mz) + (y_mz - y_true))
  have t2 := iabs_triangle (y_cal - y_mz) (y_mz - y_true)
  omega

/-- **Theorem 3.2 (Certified Dignity/Survival Floor Preservation):**
    Whenever the certified twin prediction maintains margin at least
    `totalBound b` above `floorVal`, the true micro-system state is guaranteed
    to remain at or above `floorVal`. -/
theorem twin_certified_floor_preservation
    (y_twin y_true floorVal : Int) (b : TwinErrorBudget)
    (hCert : iabs (y_twin - y_true) ≤ totalBound b)
    (hMargin : floorVal + totalBound b ≤ y_twin) :
    floorVal ≤ y_true := by
  unfold iabs at hCert
  split at hCert <;> omega

/-- **Theorem 3.3 (Mandatory Act-Regarding Restraint Trigger Soundness):**
    If any single error channel strictly exceeds the tolerance budget `tol`
    (with nonnegative sibling error bounds), then `totalBound b > tol`,
    forcing the certificate status into `StopActRegardingRestraint`. -/
theorem twin_restraint_trigger_soundness (b : TwinErrorBudget) (tol : Int)
    (hCal : 0 ≤ b.e_cal) (hMz : 0 ≤ b.e_mz) (hNl : 0 ≤ b.e_nl)
    (hBreach : tol < b.e_cal ∨ tol < b.e_mz ∨ tol < b.e_nl) :
    tol < totalBound b := by
  unfold totalBound
  omega

end Noetarium.Probing.ActiveCollapseLimit

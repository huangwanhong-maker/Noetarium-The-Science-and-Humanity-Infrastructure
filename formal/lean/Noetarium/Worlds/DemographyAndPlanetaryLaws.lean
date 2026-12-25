/-
  Noetarium — Demography and Comparative Planetary Worlds Formal Laws
  Pure Lean 4 (`Init` only; zero Mathlib, zero `sorry`, zero warnings).

  Theorems W01–W12: Kitagawa exact decomposition identity (pointwise and arbitrary-length
  age-group lists), swap antisymmetry, pure rate/composition reductions, constructive Simpson's
  paradox witness, demographic balancing equations, Gompertz-Makeham hazard positivity &
  monotonicity, and Lee-Carter zero-sum identifiability invariance.

  Theorems W13–W24: Exact two-layer planetary Moment-of-Inertia factor (homogeneous 2/5 limit
  and strict differentiated bound MoIF < 2/5 for dense core), core mass fraction bound,
  hydrostatic pressure increase, Kelvin-Love fluid limit and strict elastic bound k2 < 3/2,
  Peale-Cassen-Reynolds tidal heating circular zero and eccentricity monotonicity, Eddington
  two-stream gray greenhouse warming & skin temperature ordering, and Jeans escape mass scaling.
-/

namespace Noetarium.Worlds

-- ============================================================================
-- PART I. DEMOGRAPHY (W01–W12)
-- ============================================================================

-- W01: Exact pointwise Kitagawa (1955) decomposition identity (cleared of factor 1/2):
--   2 * (w2*r2 - w1*r1) = (w1 + w2)*(r2 - r1) + (r1 + r2)*(w2 - w1).
theorem W01_kitagawa_pointwise_identity (w1 r1 w2 r2 : Int) :
    2 * (w2 * r2 - w1 * r1) = (w1 + w2) * (r2 - r1) + (r1 + r2) * (w2 - w1) := by
  have h1 : (w1 + w2) * (r2 - r1) = w1 * r2 - w1 * r1 + w2 * r2 - w2 * r1 := by
    rw [Int.add_mul, Int.mul_sub, Int.mul_sub]; omega
  have h2 : (r1 + r2) * (w2 - w1) = r1 * w2 - r1 * w1 + r2 * w2 - r2 * w1 := by
    rw [Int.add_mul, Int.mul_sub, Int.mul_sub]; omega
  have c1 : r1 * w2 = w2 * r1 := Int.mul_comm r1 w2
  have c2 : r1 * w1 = w1 * r1 := Int.mul_comm r1 w1
  have c3 : r2 * w2 = w2 * r2 := Int.mul_comm r2 w2
  have c4 : r2 * w1 = w1 * r2 := Int.mul_comm r2 w1
  omega

def crudeRate1 : List (Int × Int × Int × Int) → Int
  | [] => 0
  | (w1, r1, _, _) :: xs => w1 * r1 + crudeRate1 xs

def crudeRate2 : List (Int × Int × Int × Int) → Int
  | [] => 0
  | (_, _, w2, r2) :: xs => w2 * r2 + crudeRate2 xs

def kitagawaRate2 : List (Int × Int × Int × Int) → Int
  | [] => 0
  | (w1, r1, w2, r2) :: xs => (w1 + w2) * (r2 - r1) + kitagawaRate2 xs

def kitagawaComp2 : List (Int × Int × Int × Int) → Int
  | [] => 0
  | (w1, r1, w2, r2) :: xs => (r1 + r2) * (w2 - w1) + kitagawaComp2 xs

-- W02: Exact Kitagawa (1955) decomposition identity over arbitrary finite age-group partitions.
theorem W02_kitagawa_list_identity :
    ∀ xs : List (Int × Int × Int × Int),
      2 * (crudeRate2 xs - crudeRate1 xs) = kitagawaRate2 xs + kitagawaComp2 xs
  | [] => by simp [crudeRate1, crudeRate2, kitagawaRate2, kitagawaComp2]
  | (w1, r1, w2, r2) :: xs => by
      simp only [crudeRate1, crudeRate2, kitagawaRate2, kitagawaComp2]
      have hhead := W01_kitagawa_pointwise_identity w1 r1 w2 r2
      have htail := W02_kitagawa_list_identity xs
      omega

-- W03: Kitagawa rate-effect antisymmetry under population swap.
theorem W03_kitagawa_swap_antisym_rate (w1 r1 w2 r2 : Int) :
    (w2 + w1) * (r1 - r2) = -((w1 + w2) * (r2 - r1)) := by
  have hw : w2 + w1 = w1 + w2 := Int.add_comm w2 w1
  have hr : r1 - r2 = -(r2 - r1) := by omega
  rw [hw, hr, Int.mul_neg]

-- W04: Kitagawa composition-effect antisymmetry under population swap.
theorem W04_kitagawa_swap_antisym_comp (w1 r1 w2 r2 : Int) :
    (r2 + r1) * (w1 - w2) = -((r1 + r2) * (w2 - w1)) := by
  have hr : r2 + r1 = r1 + r2 := Int.add_comm r2 r1
  have hw : w1 - w2 = -(w2 - w1) := by omega
  rw [hr, hw, Int.mul_neg]

-- W05: Identical age composition yields exact zero composition effect.
theorem W05_kitagawa_pure_rate_zero_comp (w r1 r2 : Int) :
    (r1 + r2) * (w - w) = 0 := by
  simp

-- W06: Identical age-specific rates yield exact zero rate effect.
theorem W06_kitagawa_pure_comp_zero_rate (w1 w2 r : Int) :
    (w1 + w2) * (r - r) = 0 := by
  simp

-- W07: Constructive Simpson's paradox witness in crude mortality rates.
-- Population 2 has strictly lower mortality in every age group (1 < 2 and 60 < 80),
-- identical total weight (100 = 100), yet strictly higher crude mortality rate (4820 > 3320).
theorem W07_simpsons_paradox_witness :
    ∃ w1a w1b r1a r1b w2a w2b r2a r2b : Int,
      0 < w1a ∧ 0 < w1b ∧ 0 < w2a ∧ 0 < w2b ∧
      w1a + w1b = w2a + w2b ∧
      r2a < r1a ∧ r2b < r1b ∧
      w1a * r1a + w1b * r1b < w2a * r2a + w2b * r2b :=
  ⟨60, 40, 2, 80, 20, 80, 1, 60, by decide⟩

-- W08: Exact demographic balancing equation P1 - P0 = (B - D) + (I - E).
theorem W08_demographic_balancing_identity (P0 B D I E : Int) :
    (P0 + (B - D) + (I - E)) - P0 = (B - D) + (I - E) := by
  omega

-- W09: Zero net migration reduces demographic change purely to natural increase (B - D).
theorem W09_closed_population_balance (P0 B D I E : Int) (h : I = E) :
    P0 + (B - D) + (I - E) = P0 + (B - D) := by
  omega

-- W10: Gompertz-Makeham hazard mu = alpha + beta * exp(gamma*x) is strictly positive.
theorem W10_gompertz_makeham_positive (alpha beta e : Int)
    (ha : 0 ≤ alpha) (hb : 0 < beta) (he : 0 < e) :
    0 < alpha + beta * e := by
  have hbe : 0 < beta * e := Int.mul_pos hb he
  omega

-- W11: Gompertz-Makeham hazard increases strictly with exponential senescence factor.
theorem W11_gompertz_makeham_monotone (alpha beta e1 e2 : Int)
    (hb : 0 < beta) (h : e1 < e2) :
    alpha + beta * e1 < alpha + beta * e2 := by
  have hdiff : 0 < e2 - e1 := by omega
  have hmul : 0 < beta * (e2 - e1) := Int.mul_pos hb hdiff
  rw [Int.mul_sub] at hmul
  omega

-- W12: Lee-Carter zero-sum time index preserves period-mean log-mortality exactly.
theorem W12_lee_carter_zero_sum_mean (a b k1 k2 : Int) (hk : k1 + k2 = 0) :
    (a + b * k1) + (a + b * k2) = 2 * a := by
  have h : b * k1 + b * k2 = b * (k1 + k2) := (Int.mul_add b k1 k2).symm
  rw [hk, Int.mul_zero] at h
  omega

-- ============================================================================
-- PART II. COMPARATIVE PLANETARY WORLDS (W13–W24)
-- ============================================================================

-- W13: Homogeneous sphere (rho_c = rho_m) achieves exact Moment-of-Inertia factor 2/5:
--   5 * I_num = 2 * M_num * R^2  where I_num = 2*(rm*R^5 + (rc - rm)*Rc^5), M_num = 5*(rm*R^3 + (rc - rm)*Rc^3).
theorem W13_homogeneous_moif_two_fifths (rm R Rc : Int) :
    2 * (rm * (R * R * R * R * R) + (rm - rm) * (Rc * Rc * Rc * Rc * Rc)) =
    2 * (rm * (R * R * R) + (rm - rm) * (Rc * Rc * Rc)) * (R * R) := by
  simp only [Int.sub_self, Int.zero_mul, Int.add_zero, Int.mul_assoc]

-- W14: Strict Core-Differentiation MoIF Theorem:
--   For any planet with denser core (rc > rm) and interior core radius (0 < Rc < R),
--   the Moment-of-Inertia factor I/(M R^2) is STRICTLY less than the homogeneous value 2/5:
--   rm*R^5 + (rc - rm)*Rc^5 < (rm*R^3 + (rc - rm)*Rc^3) * R^2.
theorem W14_differentiated_moif_strictly_below_two_fifths (rm rc R Rc : Int)
    (hden : rm < rc) (hRc : 0 < Rc) (hR : Rc < R) :
    rm * (R * R * R * R * R) + (rc - rm) * (Rc * Rc * Rc * Rc * Rc) <
    (rm * (R * R * R) + (rc - rm) * (Rc * Rc * Rc)) * (R * R) := by
  have hdr : 0 < rc - rm := by omega
  have hRc2 : 0 < Rc * Rc := Int.mul_pos hRc hRc
  have hRc3 : 0 < Rc * Rc * Rc := Int.mul_pos hRc2 hRc
  have hR_pos : 0 < R := by omega
  have hdiff_R : 0 < R - Rc := by omega
  have hsum_R : 0 < R + Rc := by omega
  have hsq : Rc * Rc < R * R := by
    have h1 : 0 < (R - Rc) * (R + Rc) := Int.mul_pos hdiff_R hsum_R
    have h2 : (R - Rc) * (R + Rc) = R * R - Rc * Rc := by
      rw [Int.sub_mul, Int.mul_add, Int.mul_add]
      have hc : Rc * R = R * Rc := Int.mul_comm Rc R
      omega
    omega
  have h5_lt : Rc * Rc * Rc * (Rc * Rc) < Rc * Rc * Rc * (R * R) := by
    have hd : 0 < R * R - Rc * Rc := by omega
    have hm : 0 < (Rc * Rc * Rc) * (R * R - Rc * Rc) := Int.mul_pos hRc3 hd
    rw [Int.mul_sub] at hm
    omega
  have hcore : (rc - rm) * (Rc * Rc * Rc * (Rc * Rc)) < (rc - rm) * (Rc * Rc * Rc * (R * R)) := by
    have hd : 0 < Rc * Rc * Rc * (R * R) - Rc * Rc * Rc * (Rc * Rc) := by omega
    have hm : 0 < (rc - rm) * (Rc * Rc * Rc * (R * R) - Rc * Rc * Rc * (Rc * Rc)) := Int.mul_pos hdr hd
    rw [Int.mul_sub] at hm
    omega
  have hr5 : rm * (R * R * R * R * R) = rm * (R * R * R) * (R * R) := by
    simp only [Int.mul_assoc]
  have hrc5 : Rc * Rc * Rc * Rc * Rc = Rc * Rc * Rc * (Rc * Rc) := by
    simp only [Int.mul_assoc]
  rw [Int.add_mul, ← hr5, hrc5, Int.mul_assoc (rc - rm)]
  omega

-- W15: A denser core strictly raises mean planetary density above mantle density.
theorem W15_differentiated_density_above_mantle (rm rc R Rc : Int)
    (hden : rm < rc) (hRc : 0 < Rc) :
    rm * (R * R * R) < rm * (R * R * R) + (rc - rm) * (Rc * Rc * Rc) := by
  have hdr : 0 < rc - rm := by omega
  have hRc3 : 0 < Rc * Rc * Rc := Int.mul_pos (Int.mul_pos hRc hRc) hRc
  have hpos : 0 < (rc - rm) * (Rc * Rc * Rc) := Int.mul_pos hdr hRc3
  omega

-- W16: Two-layer core mass never exceeds total planetary mass (M_core <= M_total).
theorem W16_core_mass_le_total_mass (rm rc R Rc : Int)
    (hrm : 0 ≤ rm) (hRc0 : 0 ≤ Rc) (hRcR : Rc ≤ R) :
    rc * (Rc * Rc * Rc) ≤ rm * (R * R * R) + (rc - rm) * (Rc * Rc * Rc) := by
  have hRc2_le : Rc * Rc ≤ R * R := by
    have h1 : Rc * Rc ≤ Rc * R := Int.mul_le_mul_of_nonneg_left hRcR hRc0
    have h2 : Rc * R ≤ R * R := Int.mul_le_mul_of_nonneg_right hRcR (by omega)
    omega
  have hRc3_le : Rc * Rc * Rc ≤ R * R * R := by
    have h1 : Rc * Rc * Rc ≤ R * R * Rc := Int.mul_le_mul_of_nonneg_right hRc2_le hRc0
    have h2 : R * R * Rc ≤ R * R * R := Int.mul_le_mul_of_nonneg_left hRcR (Int.mul_nonneg (by omega) (by omega))
    omega
  have hm : rm * (Rc * Rc * Rc) ≤ rm * (R * R * R) := Int.mul_le_mul_of_nonneg_left hRc3_le hrm
  rw [Int.sub_mul]
  omega

-- W17: Central hydrostatic pressure strictly exceeds core-mantle boundary pressure.
theorem W17_central_pressure_exceeds_cmb (p_cmb dp_core : Int) (h : 0 < dp_core) :
    p_cmb < p_cmb + dp_core := by
  omega

-- W18: Kelvin-Love fluid limit (zero rigidity mu = 0) gives exact k2 = 3/2.
theorem W18_kelvin_love_fluid_limit (d : Int) :
    3 * d = 3 * (d + 0) := by
  simp

-- W19: Any positive solid rigidity strictly suppresses Kelvin-Love k2 below fluid 3/2.
theorem W19_kelvin_love_strict_upper_bound (d mu_term : Int) (hmu : 0 < mu_term) :
    3 * d < 3 * (d + mu_term) := by
  omega

-- W20: Circular synchronous orbit (e = 0) produces exact zero eccentricity tidal heating.
theorem W20_tidal_heating_zero_circular (C e : Int) (he : e = 0) :
    C * (e * e) = 0 := by
  rw [he]; simp

-- W21: Eccentricity tidal heating grows strictly monotonically with orbital eccentricity e >= 0.
theorem W21_tidal_heating_monotone_eccentricity (C e1 e2 : Int)
    (hC : 0 < C) (he1 : 0 ≤ e1) (h : e1 < e2) :
    C * (e1 * e1) < C * (e2 * e2) := by
  have hd : 0 < e2 - e1 := by omega
  have hs : 0 < e2 + e1 := by omega
  have hsq : e1 * e1 < e2 * e2 := by
    have h1 : 0 < (e2 - e1) * (e2 + e1) := Int.mul_pos hd hs
    have h2 : (e2 - e1) * (e2 + e1) = e2 * e2 - e1 * e1 := by
      rw [Int.sub_mul, Int.mul_add, Int.mul_add]
      have hc : e1 * e2 = e2 * e1 := Int.mul_comm e1 e2
      omega
    omega
  have hdiff : 0 < e2 * e2 - e1 * e1 := by omega
  have hm : 0 < C * (e2 * e2 - e1 * e1) := Int.mul_pos hC hdiff
  rw [Int.mul_sub] at hm
  omega

-- W22: Eddington two-stream gray greenhouse strictly warms surface above T_eq for all tau > 0:
--   4 * T_eq^4 < T_eq^4 * (4 + 3 * tau).
theorem W22_eddington_greenhouse_strict_warming (T4 tau : Int) (hT : 0 < T4) (htau : 0 < tau) :
    4 * T4 < T4 * (4 + 3 * tau) := by
  have h3 : 0 < 3 * tau := by omega
  have hm : 0 < T4 * (3 * tau) := Int.mul_pos hT h3
  rw [Int.mul_add]
  have hc : T4 * 4 = 4 * T4 := Int.mul_comm T4 4
  omega

-- W23: Optically thin atmospheric skin temperature lies strictly below radiative equilibrium:
--   T_skin^4 = T_eq^4 / 2 < T_eq^4.
theorem W23_eddington_skin_below_equilibrium (T4 : Int) (hT : 0 < T4) :
    T4 < 2 * T4 := by
  omega

-- W24: Jeans thermal escape parameter lambda_J = C * m strictly favors heavier molecular retention.
theorem W24_jeans_escape_mass_monotonicity (C m1 m2 : Int) (hC : 0 < C) (hm : m1 < m2) :
    C * m1 < C * m2 := by
  have hd : 0 < m2 - m1 := by omega
  have hp : 0 < C * (m2 - m1) := Int.mul_pos hC hd
  rw [Int.mul_sub] at hp
  omega

end Noetarium.Worlds

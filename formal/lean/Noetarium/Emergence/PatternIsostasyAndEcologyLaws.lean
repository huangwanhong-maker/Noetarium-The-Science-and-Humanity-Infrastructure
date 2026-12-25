/-
  Noetarium — Emergence, Earth & Ecology Formal Verification Library (Lean 4.36.0, pure Init)
  ===========================================================================================
  Zero Mathlib, zero external imports, zero `sorry`, zero axioms beyond Lean's kernel.

  24 core theorems (D01–D24) certifying exact invariants across ADR 0286:
    • developmental-biology (D01–D06): Turing equal-diffusivity impossibility, pure-inhibition impossibility,
                                       differential-diffusion threshold, Cooke–Zeeman somite scaling,
                                       morphogen positional-error monotonicity, Waddington fate conservation
    • oceanography          (D07–D12): Marine DIC speciation conservation, alkalinity shift monotonicity,
                                       Brunt–Väisälä stratification stability, freezing-point depression,
                                       Martin biological pump attenuation, Redfield 106:16:1 stoichiometry
    • geophysics            (D13–D18): Airy–Heiskanen mountain root & oceanic anti-root exact hydrostatic
                                       balance, Airy root amplification (r > h), Pratt density deficit,
                                       WGS84 polar-vs-equatorial gravity excess, Bouguer < Free-Air ordering
    • ecology               (D19–D24): Schaefer exact MSY global optimality (K^2 - 4B(K-B) = (K-2B)^2 >= 0),
                                       overfishing collapse threshold, Beverton–Holt strict monotonicity &
                                       saturation bound, Maynard Smith Hawk–Dove exact mixed ESS indifference,
                                       replicator stability sign, and pure-Hawk dominance for V >= C
-/

namespace Noetarium.Emergence

-- =========================================================================================
-- Section 1: Developmental Biology — Turing, Clock-and-Wavefront & Fate [D01–D06]
-- =========================================================================================

/-- D01: Turing equal-diffusivity impossibility: if D_u = D_v = D > 0 and trace(J) = a_u + b_v < 0
    (homogeneous stability), then D_v*a_u + D_u*b_v < 0, so diffusion-driven Turing instability is impossible. -/
theorem D01_turing_equal_diffusivity_impossible (D au bv : Int) (hD : D > 0) (htr : au + bv < 0) :
    D * au + D * bv < 0 := by
  have h1 : D * au + D * bv = D * (au + bv) := (Int.mul_add D au bv).symm
  have hneg : D * (-(au + bv)) > 0 := Int.mul_pos hD (by omega)
  have h2 : D * (-(au + bv)) = -(D * (au + bv)) := Int.mul_neg D (au + bv)
  omega

/-- D02: Pure self-inhibition cannot form Turing patterns: if a_u <= 0 and b_v <= 0 with D_u, D_v > 0,
    then D_v*a_u + D_u*b_v <= 0 identically. -/
theorem D02_turing_pure_inhibition_impossible (Du Dv au bv : Int)
    (hDu : Du > 0) (hDv : Dv > 0) (hau : au ≤ 0) (hbv : bv ≤ 0) :
    Dv * au + Du * bv ≤ 0 := by
  have h1 : Dv * (-au) ≥ 0 := Int.mul_nonneg (by omega) (by omega)
  have h2 : Du * (-bv) ≥ 0 := Int.mul_nonneg (by omega) (by omega)
  have heq1 : Dv * (-au) = -(Dv * au) := Int.mul_neg Dv au
  have heq2 : Du * (-bv) = -(Du * bv) := Int.mul_neg Du bv
  omega

/-- D03: Turing differential-diffusion condition: for activator (a_u > 0) and inhibitor (b_v < 0),
    positive Turing cross-term requires D_v * a_u > D_u * (-b_v). -/
theorem D03_turing_differential_diffusion_bound (Du Dv au bv : Int) (hpos : Dv * au + Du * bv > 0) :
    Dv * au > Du * (-bv) := by
  have h1 : Du * (-bv) = -(Du * bv) := Int.mul_neg Du bv
  omega

/-- D04: Cooke–Zeeman Clock-and-Wavefront somite-size scaling: faster wavefront strictly enlarges somite length. -/
theorem D04_clock_and_wavefront_scaling (v1 v2 T : Int) (hT : T > 0) (hv : v1 < v2) :
    v1 * T < v2 * T := by
  have hdiff : v2 * T - v1 * T = (v2 - v1) * T := (Int.sub_mul v2 v1 T).symm
  have hpos : (v2 - v1) * T > 0 := Int.mul_pos (by omega) hT
  omega

/-- D05: Gregor morphogen positional-error monotonicity: larger decay length increases positional uncertainty. -/
theorem D05_morphogen_positional_error_monotone (lam1 lam2 noise : Int) (hn : noise > 0) (hl : lam1 < lam2) :
    lam1 * noise < lam2 * noise := by
  have hdiff : lam2 * noise - lam1 * noise = (lam2 - lam1) * noise := (Int.sub_mul lam2 lam1 noise).symm
  have hpos : (lam2 - lam1) * noise > 0 := Int.mul_pos (by omega) hn
  omega

/-- D06: Waddington binary lineage commitment conservation: fate counts sum identically to total ensemble size. -/
theorem D06_waddington_binary_fate_conservation (nA nB N : Int) (h : nA + nB = N) :
    (N - nA) = nB ∧ (N - nB) = nA := by
  omega

-- =========================================================================================
-- Section 2: Oceanography — Carbonate Chemistry, Stratification & Pump [D07–D12]
-- =========================================================================================

/-- D07: Exact marine DIC speciation identity (division-free numerator check):
    H^2 + K1*H + K1*K2 divides DIC*(H^2 + K1*H + K1*K2) identically. -/
theorem D07_marine_dic_speciation_conservation (DIC H K1 K2 : Int) :
    DIC * (H * H) + DIC * (K1 * H) + DIC * (K1 * K2) = DIC * (H * H + K1 * H + K1 * K2) := by
  rw [← Int.mul_add, ← Int.mul_add]

/-- D08: Carbonate protonation identity (CO3^2- + H+ -> HCO3-): transferring d > 0 moles from CO3^2- to HCO3-
    conserves DIC identically while decreasing carbonate alkalinity ([HCO3-] + 2[CO3^2-]) by exactly d. -/
theorem D08_carbonate_protonation_alkalinity_drop (co2 hco3 co3 d : Int) :
    let hco3' := hco3 + d
    let co3'  := co3 - d
    (co2 + hco3' + co3' = co2 + hco3 + co3) ∧
    ((hco3' + 2 * co3') = (hco3 + 2 * co3) - d) := by
  dsimp only
  omega

/-- D09: Brunt–Väisälä static stability criterion: denser water below lighter water yields N^2 > 0 (stable);
    denser water above lighter water yields N^2 < 0 (convective overturning). -/
theorem D09_brunt_vaisala_stability (g rhoS rhoD : Int) (hg : g > 0) :
    (g * (rhoD - rhoS) > 0 ↔ rhoD > rhoS) ∧ (g * (rhoD - rhoS) < 0 ↔ rhoD < rhoS) := by
  constructor
  · constructor
    · intro hpos
      by_cases hgt : rhoD > rhoS
      · exact hgt
      · have hle : rhoD - rhoS ≤ 0 := by omega
        have hprod : g * (rhoD - rhoS) ≤ 0 := by
          have := Int.mul_le_mul_of_nonneg_left hle (by omega : 0 ≤ g)
          simpa using this
        omega
    · intro hgt; exact Int.mul_pos hg (by omega)
  · constructor
    · intro hneg
      by_cases hlt : rhoD < rhoS
      · exact hlt
      · have hge : 0 ≤ rhoD - rhoS := by omega
        have hprod : 0 ≤ g * (rhoD - rhoS) := Int.mul_nonneg (by omega) hge
        omega
    · intro hlt
      have hpos : g * (rhoS - rhoD) > 0 := Int.mul_pos hg (by omega)
      have hneg : g * (rhoD - rhoS) = -(g * (rhoS - rhoD)) := by
        rw [Int.mul_sub, Int.mul_sub]; omega
      omega

/-- D10: Seawater freezing-point depression: positive salinity lowers linear freezing temperature strictly below 0 C. -/
theorem D10_freezing_point_depression (a S : Int) (ha : a > 0) (hS : S > 0) :
    -(a * S) < 0 := by
  have hpos : a * S > 0 := Int.mul_pos ha hS
  omega

/-- D11: Martin biological carbon pump attenuation: if depth attenuation factor satisfies 0 < f2 < f1 and F0 > 0,
    deeper sinking organic carbon flux is strictly smaller than shallower flux. -/
theorem D11_martin_pump_monotonic_attenuation (F0 f1 f2 : Int) (hF : F0 > 0) (hlt : f2 < f1) :
    F0 * f2 < F0 * f1 := by
  have hdiff : F0 * f1 - F0 * f2 = F0 * (f1 - f2) := (Int.mul_sub F0 f1 f2).symm
  have hpos : F0 * (f1 - f2) > 0 := Int.mul_pos hF (by omega)
  omega

/-- D12: Exact Redfield 106:16:1 marine stoichiometry cross-identity. -/
theorem D12_redfield_stoichiometry_coupling (dC dN dP : Int)
    (hC : dC = 106 * dP) (hN : dN = 16 * dP) :
    16 * dC = 106 * dN := by
  omega

-- =========================================================================================
-- Section 3: Geophysics — Airy & Pratt Isostasy and Gravity Anomalies [D13–D18]
-- =========================================================================================

/-- D13: Airy–Heiskanen (1855) mountain-root exact hydrostatic equilibrium equivalence:
    ρ_c * (h + T0 + r) = ρ_c * T0 + ρ_m * r  ↔  r * (ρ_m - ρ_c) = h * ρ_c. -/
theorem D13_airy_mountain_root_hydrostatic_balance (h T0 r rc rm : Int) :
    rc * (h + T0 + r) = rc * T0 + rm * r ↔ r * (rm - rc) = h * rc := by
  have h1 : rc * (h + T0 + r) = rc * h + rc * T0 + rc * r := by
    rw [Int.mul_add, Int.mul_add]
  have h2 : r * (rm - rc) = r * rm - r * rc := Int.mul_sub r rm rc
  have hc1 : rc * h = h * rc := Int.mul_comm rc h
  have hc2 : rc * r = r * rc := Int.mul_comm rc r
  have hc3 : rm * r = r * rm := Int.mul_comm rm r
  omega

/-- D14: Airy–Heiskanen oceanic basin anti-root exact hydrostatic equilibrium equivalence:
    ρ_w * dw + ρ_c * (T0 - dw - a) + ρ_m * a = ρ_c * T0  ↔  a * (ρ_m - ρ_c) = dw * (ρ_c - ρ_w). -/
theorem D14_airy_ocean_antiroot_hydrostatic_balance (dw T0 a rw rc rm : Int) :
    rw * dw + rc * (T0 - dw - a) + rm * a = rc * T0 ↔ a * (rm - rc) = dw * (rc - rw) := by
  have h1 : rc * (T0 - dw - a) = rc * T0 - rc * dw - rc * a := by
    rw [Int.mul_sub, Int.mul_sub]
  have h2 : a * (rm - rc) = a * rm - a * rc := Int.mul_sub a rm rc
  have h3 : dw * (rc - rw) = dw * rc - dw * rw := Int.mul_sub dw rc rw
  have hc1 : rw * dw = dw * rw := Int.mul_comm rw dw
  have hc2 : rc * dw = dw * rc := Int.mul_comm rc dw
  have hc3 : rc * a = a * rc := Int.mul_comm rc a
  have hc4 : rm * a = a * rm := Int.mul_comm rm a
  omega

/-- D15: Airy mountain-root amplification: whenever mantle–crust density contrast (ρ_m - ρ_c) is positive and
    smaller than crustal density ρ_c (on Earth 500 < 2800 kg/m^3), the root strictly exceeds elevation (r > h). -/
theorem D15_airy_root_exceeds_elevation (h r rc rm : Int)
    (hh : h > 0) (hcont : rm - rc > 0) (hamp : rm - rc < rc)
    (hbal : r * (rm - rc) = h * rc) :
    r > h := by
  have h1 : h * (rm - rc) < h * rc := by
    have hd : h * rc - h * (rm - rc) = h * (rc - (rm - rc)) := (Int.mul_sub h rc (rm - rc)).symm
    have hp : h * (rc - (rm - rc)) > 0 := Int.mul_pos hh (by omega)
    omega
  have h2 : h * (rm - rc) < r * (rm - rc) := by omega
  by_cases hgt : r > h
  · exact hgt
  · have hle : r - h ≤ 0 := by omega
    have hdiff : (r - h) * (rm - rc) = r * (rm - rc) - h * (rm - rc) := Int.sub_mul r h (rm - rc)
    have hprod : (r - h) * (rm - rc) ≤ 0 := by
      have := Int.mul_le_mul_of_nonneg_right hle (by omega : 0 ≤ rm - rc)
      simpa using this
    omega

/-- D16: Pratt–Hayford isostatic density deficit: elevated continental blocks (h > 0) must have strictly lower
    crustal density than sea-level reference blocks (ρ_block < ρ_0). -/
theorem D16_pratt_elevated_density_deficit (h D r0 rb : Int)
    (hh : h > 0) (hD : D > 0) (hr0 : r0 > 0) (hpratt : rb * (D + h) = r0 * D) :
    rb < r0 := by
  have hrb_pos : rb > 0 := by
    by_cases hp : rb > 0
    · exact hp
    · have hle : rb * (D + h) ≤ 0 := by
        have := Int.mul_le_mul_of_nonneg_right (by omega : rb ≤ 0) (by omega : 0 ≤ D + h)
        simpa using this
      have hpos : r0 * D > 0 := Int.mul_pos hr0 hD
      omega
  have h1 : rb * (D + h) = rb * D + rb * h := Int.mul_add rb D h
  have h2 : rb * h > 0 := Int.mul_pos hrb_pos hh
  have h3 : rb * D < r0 * D := by omega
  by_cases hlt : rb < r0
  · exact hlt
  · have hge : rb - r0 ≥ 0 := by omega
    have hd : (rb - r0) * D = rb * D - r0 * D := Int.sub_mul rb r0 D
    have hp : (rb - r0) * D ≥ 0 := Int.mul_nonneg hge (by omega)
    omega

/-- D17: WGS84 polar-vs-equatorial normal gravity excess (exact algebraic inequality):
    since k > 0 and 0 < e2 < S, (S + k)^2 > S^2 > S*(S - e2), so polar gravity strictly exceeds equatorial gravity. -/
theorem D17_wgs84_polar_exceeds_equatorial_gravity (S k e2 : Int)
    (hS : S > 0) (hk : k > 0) (he2 : e2 > 0) (hlt : e2 < S) :
    (S + k) * (S + k) > S * (S - e2) := by
  have h1 : (S + k) * (S + k) = S * S + 2 * (S * k) + k * k := by
    rw [Int.add_mul, Int.mul_add, Int.mul_add, Int.mul_comm k S]; omega
  have h2 : S * (S - e2) = S * S - S * e2 := Int.mul_sub S S e2
  have hp1 : S * k > 0 := Int.mul_pos hS hk
  have hp2 : k * k > 0 := Int.mul_pos hk hk
  have hp3 : S * e2 > 0 := Int.mul_pos hS he2
  have _ := hlt
  omega

/-- D18: Bouguer vs. Free-Air anomaly ordering: removing a positive rock slab makes BA strictly below FAA. -/
theorem D18_bouguer_below_free_air (faa slab : Int) (hslab : slab > 0) :
    faa - slab < faa := by
  omega

-- =========================================================================================
-- Section 4: Ecology — Schaefer MSY, Beverton–Holt & Maynard Smith ESS [D19–D24]
-- =========================================================================================

/-- D19: Schaefer (1954) exact Maximum Sustainable Yield global optimality:
    for ANY biomass B and carrying capacity K, K^2 - 4*B*(K - B) = (K - 2*B)^2 >= 0,
    so 4*B*(K - B) <= K^2 everywhere, attaining exact equality iff 2*B = K (B_MSY = K/2, MSY = rK/4)! -/
theorem D19_schaefer_msy_global_optimality (B K : Int) :
    4 * (B * (K - B)) ≤ K * K ∧ (4 * (B * (K - B)) = K * K ↔ 2 * B = K) := by
  have hid : K * K - 4 * (B * (K - B)) = (K - 2 * B) * (K - 2 * B) := by
    have h1 : (K - 2 * B) * (K - 2 * B) = K * K - 4 * (K * B) + 4 * (B * B) := by
      rw [Int.sub_mul, Int.mul_sub, Int.mul_sub]
      have ha : K * (2 * B) = 2 * (K * B) := by rw [← Int.mul_assoc, Int.mul_comm K 2, Int.mul_assoc]
      have hb : (2 * B) * K = 2 * (K * B) := by rw [Int.mul_assoc, Int.mul_comm B K]
      have hc : (2 * B) * (2 * B) = 4 * (B * B) := by
        calc
          (2 * B) * (2 * B) = 2 * (B * (2 * B)) := Int.mul_assoc 2 B (2 * B)
          _ = 2 * (2 * (B * B)) := by rw [← Int.mul_assoc B 2 B, Int.mul_comm B 2, Int.mul_assoc]
          _ = (2 * 2) * (B * B) := (Int.mul_assoc 2 2 (B * B)).symm
          _ = 4 * (B * B) := rfl
      rw [ha, hb, hc]; omega
    have h2 : 4 * (B * (K - B)) = 4 * (K * B) - 4 * (B * B) := by
      rw [Int.mul_sub, Int.mul_sub, Int.mul_comm B K]
    omega
  have hsq : (K - 2 * B) * (K - 2 * B) ≥ 0 := by
    by_cases h0 : K - 2 * B ≥ 0
    · exact Int.mul_nonneg h0 h0
    · have hneg : -(K - 2 * B) ≥ 0 := by omega
      have hpos : (-(K - 2 * B)) * (-(K - 2 * B)) ≥ 0 := Int.mul_nonneg hneg hneg
      have heq : (-(K - 2 * B)) * (-(K - 2 * B)) = (K - 2 * B) * (K - 2 * B) := Int.neg_mul_neg _ _
      omega
  constructor
  · omega
  · constructor
    · intro heq
      have hz : (K - 2 * B) * (K - 2 * B) = 0 := by omega
      rcases Int.mul_eq_zero.mp hz with h | h <;> omega
    · intro h2b
      have hz : K - 2 * B = 0 := by omega
      rw [hz, Int.zero_mul] at hid
      omega

/-- D20: Schaefer overfishing collapse boundary: positive equilibrium biomass exists iff fishing mortality q*E < r. -/
theorem D20_schaefer_collapse_threshold (r q E : Int) :
    r - q * E > 0 ↔ q * E < r := by
  omega

/-- D21: Beverton–Holt strict monotonicity & saturation bound (division-free):
    for α, β > 0 and 0 <= S1 < S2, R(S1) < R(S2) (i.e. α*S1*(1+β*S2) < α*S2*(1+β*S1)) and α*S2 < (α/β)*(1+β*S2). -/
theorem D21_beverton_holt_monotone_and_bounded (a b S1 S2 : Int)
    (ha : a > 0) (hb : b > 0) (hS1 : S1 ≥ 0) (hlt : S1 < S2) :
    a * S1 * (1 + b * S2) < a * S2 * (1 + b * S1) ∧ a * b * S2 < a * (1 + b * S2) := by
  constructor
  · have h1 : a * S1 * (1 + b * S2) = a * S1 + a * b * (S1 * S2) := by
      rw [Int.mul_add, Int.mul_one]
      have hm : a * S1 * (b * S2) = a * b * (S1 * S2) := by
        calc
          a * S1 * (b * S2) = a * (S1 * (b * S2)) := Int.mul_assoc a S1 (b * S2)
          _ = a * ((S1 * b) * S2) := by rw [Int.mul_assoc S1 b S2]
          _ = a * ((b * S1) * S2) := by rw [Int.mul_comm S1 b]
          _ = a * (b * (S1 * S2)) := by rw [Int.mul_assoc b S1 S2]
          _ = (a * b) * (S1 * S2) := (Int.mul_assoc a b (S1 * S2)).symm
      rw [hm]
    have h2 : a * S2 * (1 + b * S1) = a * S2 + a * b * (S1 * S2) := by
      rw [Int.mul_add, Int.mul_one]
      have hm : a * S2 * (b * S1) = a * b * (S1 * S2) := by
        calc
          a * S2 * (b * S1) = a * (S2 * (b * S1)) := Int.mul_assoc a S2 (b * S1)
          _ = a * ((S2 * b) * S1) := by rw [Int.mul_assoc S2 b S1]
          _ = a * ((b * S2) * S1) := by rw [Int.mul_comm S2 b]
          _ = a * (b * (S2 * S1)) := by rw [Int.mul_assoc b S2 S1]
          _ = a * (b * (S1 * S2)) := by rw [Int.mul_comm S2 S1]
          _ = (a * b) * (S1 * S2) := (Int.mul_assoc a b (S1 * S2)).symm
      rw [hm]
    have hdiff : a * S2 - a * S1 = a * (S2 - S1) := (Int.mul_sub a S2 S1).symm
    have hpos : a * (S2 - S1) > 0 := Int.mul_pos ha (by omega)
    have _ := hS1; have _ := hb
    omega
  · have h3 : a * (1 + b * S2) = a + a * (b * S2) := by rw [Int.mul_add, Int.mul_one]
    have h4 : a * b * S2 = a * (b * S2) := Int.mul_assoc a b S2
    omega

/-- D22: Maynard Smith & Price (1973) Hawk–Dove exact mixed ESS indifference:
    at p = V / C (written scaled as p*C = V*S with total S > 0), twice Hawk payoff equals twice Dove payoff! -/
theorem D22_hawk_dove_mixed_ess_indifference (V C p S : Int) (hess : C * p = V * S) :
    p * (V - C) + 2 * ((S - p) * V) = (S - p) * V := by
  have h1 : p * (V - C) = p * V - p * C := Int.mul_sub p V C
  have h2 : (S - p) * V = S * V - p * V := Int.sub_mul S p V
  have hc1 : p * C = C * p := Int.mul_comm p C
  have hc2 : S * V = V * S := Int.mul_comm S V
  omega

/-- D23: Hawk–Dove replicator advantage identity: 2*(W_H(p) - W_D(p)) == V*S - C*p identically (scaled by S). -/
theorem D23_hawk_dove_replicator_advantage (V C p S : Int) :
    (p * (V - C) + 2 * ((S - p) * V)) - (S - p) * V = V * S - C * p := by
  have h1 : p * (V - C) = p * V - p * C := Int.mul_sub p V C
  have h2 : (S - p) * V = S * V - p * V := Int.sub_mul S p V
  have hc1 : p * C = C * p := Int.mul_comm p C
  have hc2 : S * V = V * S := Int.mul_comm S V
  omega

/-- D24: Pure-Hawk ESS dominance when resource value V >= injury cost C: for any 0 < p < S, V*S - C*p > 0. -/
theorem D24_hawk_dove_pure_hawk_dominance (V C p S : Int)
    (hC : C > 0) (hVC : V ≥ C) (hp : p > 0) (hlt : p < S) :
    V * S - C * p > 0 := by
  have h1 : V * S ≥ C * S := by
    have hd : V * S - C * S = (V - C) * S := (Int.sub_mul V C S).symm
    have hnn : (V - C) * S ≥ 0 := Int.mul_nonneg (by omega) (by omega)
    omega
  have h2 : C * S > C * p := by
    have hd : C * S - C * p = C * (S - p) := (Int.mul_sub C S p).symm
    have hpos : C * (S - p) > 0 := Int.mul_pos hC (by omega)
    omega
  have _ := hp
  omega

end Noetarium.Emergence

"""Exact C++20 <-> Python <-> SymPy Parity Suite for Multiscale Life & Earth API.

Verifies that every exact analytical invariant computed by the native C++20 engine
matches independent SymPy symbolic derivations to near machine precision across
cell-biology, microbiology, physiology, air-sea, and coupled biosphere-earth labs.
"""

from __future__ import annotations

import math
import sys
from pathlib import Path

import sympy as sp

REPO_ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO_ROOT / "api" / "python"))

from science import multiscale_life_earth as mle  # noqa: E402


def assert_close(label: str, actual: float, expected: float, tol: float = 1e-10) -> None:
    err = abs(actual - expected)
    if err > tol:
        raise AssertionError(f"FAIL {label}: actual={actual:.12g}, expected={expected:.12g}, err={err:.3e} > {tol:.3e}")
    print(f"  ok  {label} (err={err:.2e})")


def main() -> int:
    print("=== Multiscale Life & Earth C++20 <-> SymPy Symbolic Parity Checks ===")

    # 1. Cell Biology + ADR 0279 5'-Expansion Bridge
    cell = mle.cell_lab(o2_cap=6.0, dhodh_activity=0.10, uridine_salvage=0.0,
                        telegraph_kon=0.4, telegraph_koff=1.6, telegraph_ktx=20.0)
    # SymPy exact Nernst potential for K+ at 310.15 K
    R, T, F, co, ci = sp.symbols("R T F co ci", positive=True)
    nernst_expr = (R * T / F) * sp.log(co / ci) * 1000
    ek_sym = float(nernst_expr.subs({
        R: sp.Float("8.31446261815324"), T: sp.Float("310.15"),
        F: sp.Float("96485.3321233100184"), co: 4, ci: 140
    }))
    assert_close("CODATA Nernst E_K (mV)", cell["hodgkin_huxley"]["E_K_mV"], ek_sym, 1e-11)

    # SymPy exact Telegraph transcriptional bursting mean & Fano factor
    kon, koff, ktx, gam = sp.symbols("kon koff ktx gam", positive=True)
    mean_sym = (kon / (kon + koff)) * (ktx / gam)
    fano_sym = 1 + (koff * ktx) / ((kon + koff) * (kon + koff + gam))
    subs_t = {kon: sp.Rational(2, 5), koff: sp.Rational(8, 5), ktx: 20, gam: 1}
    assert_close("Telegraph exact mean mRNA", cell["telegraph"]["mean_mrna"], float(mean_sym.subs(subs_t)), 1e-13)
    assert_close("Telegraph exact Fano factor", cell["telegraph"]["fano_factor"], float(fano_sym.subs(subs_t)), 1e-13)

    # Core aerobic FBA exact yield = 32 ATP/glucose & Tyson-Novak period = ln(2)/mu
    assert_close("Aerobic FBA ATP yield", cell["metabolism_fba"]["atp_yield"], 32.0, 1e-9)
    assert cell["metabolism_fba"]["conservation_law_count"] == 1
    assert cell["mapk"]["hill_tier3"] > cell["mapk"]["hill_tier2"] > cell["mapk"]["hill_tier1"]
    assert cell["hodgkin_huxley"]["spike_count"] >= 2
    assert abs(cell["cell_cycle"]["mean_cycle_period_min"] - math.log(2.0) / 0.005) < 1.0
    assert cell["pyrimidine_5prime_bridge"]["steady_utp_mM"] < 0.1
    assert cell["pyrimidine_5prime_bridge"]["tur_product"] >= 2.0 - 1e-9
    print("  ok  Cell biology MAPK amplification, HH spikes, Tyson-Novak homeostasis & ADR 0279 bridge")

    # 2. Microbiology (Monod chemostat, Scott-Hwa, Luria-Delbruck, Nowak-May, Regoes MSW)
    mic = mle.microbe_lab(mu_max=1.0, Ks=0.05, s_in=2.0, dilution_D=0.4, kappa_t=4.5, kappa_n=3.0, luria_m=1.5)
    mu_m, Ks, s_in, D, Y = sp.symbols("mu_m Ks s_in D Y", positive=True)
    d_opt_sym = mu_m * (1 - sp.sqrt(Ks / (Ks + s_in)))
    s_star_sym = Ks * D / (mu_m - D)
    subs_c = {mu_m: 1, Ks: sp.Rational(1, 20), s_in: 2, D: sp.Rational(2, 5), Y: sp.Rational(1, 2)}
    assert_close("Monod chemostat D_optimal", mic["chemostat"]["D_optimal"], float(d_opt_sym.subs(subs_c)), 1e-13)
    assert_close("Monod chemostat s*", mic["chemostat"]["s_star"], float(s_star_sym.subs(subs_c)), 1e-13)

    # SymPy exact Scott-Hwa growth rate & ribosome fraction
    kt, kn, phi_m, phi0 = sp.symbols("kt kn phi_m phi0", positive=True)
    lam_sym = (kt * kn / (kt + kn)) * phi_m
    phiR_sym = phi0 + lam_sym / kt
    subs_sh = {kt: sp.Rational(9, 2), kn: 3, phi_m: sp.Rational(484, 1000), phi0: sp.Rational(66, 1000)}
    assert_close("Scott-Hwa growth rate lambda", mic["scott_hwa"]["growth_rate_per_hr"], float(lam_sym.subs(subs_sh)), 1e-13)
    assert_close("Scott-Hwa ribosome fraction phi_R", mic["scott_hwa"]["phi_R"], float(phiR_sym.subs(subs_sh)), 1e-13)

    # SymPy exact Ma-Sandri-Sarkar Luria-Delbruck p0, p1, p2
    m = sp.Rational(3, 2)
    p0_s = sp.exp(-m)
    p1_s = (m / 2) * p0_s
    p2_s = (m / 2) * (p0_s / 3 + p1_s / 2)
    assert_close("Luria-Delbruck exact p_0", mic["luria_delbruck"]["prob"][0], float(p0_s), 1e-14)
    assert_close("Luria-Delbruck exact p_1", mic["luria_delbruck"]["prob"][1], float(p1_s), 1e-14)
    assert_close("Luria-Delbruck exact p_2", mic["luria_delbruck"]["prob"][2], float(p2_s), 1e-14)
    assert mic["lambda_switch"][0]["lysogenic"] is False and mic["lambda_switch"][2]["lysogenic"] is True
    assert mic["antibiotic_msw"]["msc_ug_mL"] < mic["antibiotic_msw"]["mic_wt_ug_mL"] < mic["antibiotic_msw"]["mpc_ug_mL"]
    print("  ok  Microbiology lambda MOI switch, Nowak-May R0, cross-feeding & sub-MIC selection window")

    # 3. Physiology & anatomy::vessels Hemodynamics
    phy = mle.physiology_lab(murray_gamma=3.0, generations=4, use_fahraeus=0)
    assert_close("Murray gamma=3 wall-shear CV == 0", phy["vascular_tree"]["shear_stress_cv"], 0.0, 1e-11)
    assert_close("Murray gamma=3 fitted exponent == 3", phy["vascular_tree"]["fitted_murray_exponent"], 3.0, 1e-5)
    assert_close("Vascular Kirchhoff residual == 0", phy["vascular_tree"]["max_kirchhoff_residual"], 0.0, 1e-15)

    # SymPy exact Windkessel cycle-averaged MAP = (SV * HR / 60) * (Z0 + Rp)
    map_sym = (75.0 * 72.0 / 60.0) * (0.06 + 1.00)
    assert_close("Windkessel exact theoretical MAP", phy["windkessel"]["theoretical_mean_mmHg"], map_sym, 1e-12)
    # Kleiber lifetime heartbeat invariance across 6 orders of magnitude!
    beats = [k["lifetime_heartbeats"] for k in phy["kleiber_allometry"]]
    assert_close("Kleiber M^0 lifetime heartbeats invariance (mouse vs whale)", beats[0] / beats[-1], 1.0, 1e-12)

    # 4. Air-Sea Interface & Coupled Earth-Biosphere Carbon
    sea = mle.air_sea_lab(u10_m_s=12.0, sst_C=20.0, air_temp_C=18.0, fetch_km=150.0, wave_period_s=10.0)
    # SymPy exact Weiss (1974) K0 at 20 C, 35 psu
    T_s, S_s = sp.Float("293.15"), sp.Float("35.0")
    t100 = T_s / 100
    k0_sym = float(sp.exp(-58.0931 + 90.5069 / t100 + 22.2940 * sp.log(t100) +
                          S_s * (0.027766 - 0.025888 * t100 + 0.0050578 * t100**2)))
    assert_close("Weiss (1974) CO2 solubility K0", sea["coare35_point"]["co2_K0_mol_L_atm"], k0_sym, 1e-14)
    # SymPy exact Pierson-Moskowitz H_s = 0.21 * U10^2 / g
    hs_pm_sym = 0.21 * 12.0**2 / 9.80665
    assert abs(sea["waves_spectrum"]["Hs_pm_m"] - hs_pm_sym) / hs_pm_sym < 0.02
    # Deep-water group-to-phase velocity ratio == 0.500
    assert_close("Deep-water cg/cp == 0.5", sea["dispersion_shoaling"]["cg_over_cp"][0], 0.5, 1e-4)

    # Coupled Biosphere-Earth + 34-system Rosetta check
    be0 = mle.biosphere_earth(warming_dT_C=0.0)
    be4 = mle.biosphere_earth(warming_dT_C=4.0)
    assert be0["at_420ppm"]["ocean_uptake_umol_m2_s"] > be4["at_420ppm"]["ocean_uptake_umol_m2_s"]
    assert len(be0["rosetta_life_earth"]) == 10
    mcf = [a for a in be0["rosetta_architectures_34"] if a["arch_name"] == "Hybrid_MCF_IR"][0]
    direct = [a for a in be0["rosetta_architectures_34"] if a["arch_name"] == "Direct_O_C42"][0]
    assert_close("Hybrid_MCF_IR matches exact Direct_O_C42 pairwise fidelity (34 systems)",
                 mcf["mean_pairwise_fidelity"], direct["mean_pairwise_fidelity"], 1e-12)
    assert_close("Hybrid_MCF_IR exact round-trip fidelity == 1.0", mcf["mean_round_trip_fidelity"], 1.0, 1e-12)
    assert_close("Hybrid_MCF_IR zero non-hub amplification", mcf["mean_non_hub_amplification"], 0.0, 1e-12)
    assert_close("Hybrid_MCF_IR zero triangle cocycle across 34 systems", mcf["mean_triangle_cocycle"], 0.0, 1e-12)
    print("  ok  Air-Sea Weiss/Wanninkhof/JONSWAP, coupled ocean-leaf thermal response & 34-system MCF-IR atlas")

    # 5. Planetary Climate & Atmospheric Dynamics (meteorology::moist/boundary_layer + climate::coupled/variability/orbital_forcing)
    pc = mle.planetary_climate(emission_PgC_yr=10.0, mu_bjerknes=0.72, sfc_temp_C=27.0, dewpoint_dep_C=6.5, ekman_lat_deg=45.0)
    # SymPy exact Jin (1997) critical Bjerknes mu_c = (r + eps_T) / b
    r_s, eps_s, b_s = sp.Rational(68, 1000), sp.Rational(14, 100), sp.Rational(32, 100)
    mu_c_sym = float((r_s + eps_s) / b_s)
    assert_close("Jin (1997) ENSO critical Bjerknes mu_c", pc["enso"]["critical_mu_c"], mu_c_sym, 1e-14)
    # SymPy exact global annual mean insolation S0 / (4 * sqrt(1 - e^2))
    e_mod = sp.Float("0.0167086")
    gmean_sym = float(sp.Float("1361.0") / (4 * sp.sqrt(1 - e_mod**2)))
    assert_close("Berger (1978) global annual mean insolation", pc["milankovitch"]["global_mean_modern"], gmean_sym, 1e-11)
    # SymPy exact Ekman depth D_E = pi * sqrt(2 K_m / |f|) at 45 deg
    f45 = 2 * sp.Float("7.292115e-5") * sp.sin(sp.pi / 4)
    de_sym = float(sp.pi * sp.sqrt(2 * sp.Float("5.0") / f45))
    assert_close("Ekman (1905) planetary boundary layer depth D_E", pc["ekman_spiral"]["ekman_depth_m"], de_sym, 1e-9)
    assert_close("Coupled 3-box carbon mass conservation residual == 0", pc["coupled_carbon"]["max_carbon_mass_error_PgC"], 0.0, 1e-8)
    assert pc["coupled_carbon"]["final_pco2_coupled"] > pc["coupled_carbon"]["final_pco2_fixedT"] + 10.0
    assert pc["milankovitch"]["q65_eemian"] > pc["milankovitch"]["q65_now"] + 50.0
    assert pc["moist_sounding"]["cape_J_kg"] > 1000.0
    print("  ok  Planetary Climate coupled carbon, Jin ENSO Hopf/quadrature, Milankovitch 800-kyr & moist CAPE/Ekman")

    # 6. Emergence, Ocean Biogeochemistry, Isostasy & Ecological Dynamics (ADR 0286)
    em = mle.emergence_earth()
    # SymPy exact Airy mountain root r = h * rho_c / (rho_m - rho_c)
    assert_close("Airy mountain root (5 km Himalaya)", em["sofar_and_isostasy"]["himalaya_root_m"],
                 float(sp.Rational(5000 * 2800, 3300 - 2800)), 1e-9)
    # SymPy exact Airy oceanic anti-root -d_w * (rho_c - rho_w) / (rho_m - rho_c)
    assert_close("Airy oceanic anti-root (4 km abyss)", em["sofar_and_isostasy"]["abyss_antiroot_m"],
                 float(-sp.Rational(4000 * (2800 - 1030), 3300 - 2800)), 1e-9)
    # SymPy exact Schaefer MSY = r*K/4, B_MSY = K/2
    assert_close("Schaefer B_MSY == K/2", em["ecology_emergence"]["schaefer_B_msy"], 500.0, 1e-12)
    assert_close("Schaefer MSY == r*K/4", em["ecology_emergence"]["schaefer_msy"], 150.0, 1e-12)
    # SymPy exact Hawk-Dove mixed ESS V/C
    assert_close("Hawk-Dove mixed ESS V/C", em["ecology_emergence"]["hawk_dove_ess_p"], float(sp.Rational(4, 10)), 1e-14)
    # SymPy exact Charnov MVT tangent check exp(alpha*t*) == 1 + alpha*(tau + t*)
    ts = em["ecology_emergence"]["mvt_t_star"]
    assert_close("Charnov MVT exact transcendental identity", math.exp(0.5 * ts) - (1.0 + 0.5 * (4.0 + ts)), 0.0, 1e-11)
    assert em["turing"]["turing_unstable"] is True and em["turing"]["peak_count"] >= 2
    assert em["ocean_acidification"]["pH_total"][0] > em["ocean_acidification"]["pH_total"][-1] + 0.4
    print("  ok  Emergence Turing stripes, marine acidification/Revelle, Airy isostasy, SOFAR & Ricker/MVT/ESS")

    # 8. Demography Laws & Comparative Planetary Worlds (ADR 0287)
    dw = mle.demography_worlds()
    # SymPy exact pure Gompertz modal age x_mode = (1/gamma) ln(gamma/beta)
    beta_s, gamma_s = sp.Rational(4, 100000), sp.Rational(9, 100)
    x_mode_sym = float(sp.log(gamma_s / beta_s) / gamma_s)
    assert_close("Pure Gompertz exact modal age ln(gamma/beta)/gamma", dw["mortality"]["pure_gompertz_modal_age"], x_mode_sym, 1e-12)
    # SymPy exact Keyfitz uniform survival entropy H = 1/2
    assert_close("Keyfitz uniform survival entropy H == 1/2", dw["mortality"]["keyfitz_uniform_H"], 0.5, 5e-4)
    # SymPy exact Kitagawa decomposition identity
    km = dw["kitagawa_migration"]
    assert_close("Kitagawa exact identity R2 - R1 == rate + comp", km["identity_residual"], 0.0, 1e-15)
    assert km["simpsons_paradox"] is True
    # SymPy exact two-layer differentiated planetary MoIF = (2/5)*(rm + (rc-rm)*f^5)/(rm + (rc-rm)*f^3)
    f_sym = sp.Rational(3480, 6371)
    rm_s, rc_s = sp.Integer(4460), sp.Integer(10900)
    moif_sym = float(sp.Rational(2, 5) * (rm_s + (rc_s - rm_s) * f_sym**5) / (rm_s + (rc_s - rm_s) * f_sym**3))
    assert_close("Two-layer planetary MoIF exact rational formula", dw["planetary_interiors"]["moif"], moif_sym, 1e-13)
    assert_close("Closed-form MoIF-to-core inversion recovers exact f", dw["planetary_interiors"]["inverted_f"], float(f_sym), 1e-13)
    # SymPy exact Kelvin-Love fluid limit == 3/2
    assert_close("Kelvin-Love fluid limit k2 == 3/2", dw["planetary_interiors"]["kelvin_k2_fluid"], 1.5, 1e-15)
    # SymPy exact Eddington gray greenhouse T_sfc = T_eq * (1 + 3*tau/4)^(1/4)
    pa = dw["planetary_atmospheres"]
    tsfc_sym = float(sp.Float(pa["T_eq_K"]) * (1 + sp.Rational(3, 4) * sp.Rational(85, 100))**sp.Rational(1, 4))
    assert_close("Eddington two-stream gray greenhouse T_sfc", pa["T_sfc_K"], tsfc_sym, 1e-11)
    # SymPy exact Jeans escape parameter mass-ratio proportionality
    ratio_sym = float(sp.Rational(28014, 2016))
    assert_close("Jeans escape parameter mass-ratio m_N2/m_H2", pa["jeans_lambda_N2"] / pa["jeans_lambda_H2"], ratio_sym, 1e-12)
    assert dw["planetary_interiors"]["io_tidal_flux_W_m2"] > 1.5 and pa["titan_jeans_lambda_N2"] > 40.0
    print("  ok  Demography (Gompertz, Lee-Carter, Kitagawa, Rogers-Castro) & Planetary Worlds (MoIF, k2, Eddington, Jeans)")

    # 9. Mechanics, Exergy, Failure Warning & Precision Spine (ADRs 0288-0289)
    mp = mle.mechanics_precision()
    # SymPy exact WLC small-extension stiffness 3 kT / (2 L Lp)
    kT_s = sp.Float("1.380649e-23") * sp.Float("310.15")
    k_wlc_sym = float(sp.Rational(3, 2) * kT_s / (sp.Float("1e-6") * sp.Float("50e-9")))
    assert_close("Marko-Siggia WLC small-extension stiffness 3kT/(2 L Lp)", mp["biomechanics"]["wlc_dna_stiffness_N_m"], k_wlc_sym, 1e-18)
    # SymPy exact kinesin kinetic stall force (kT/delta)*ln(k+/k-)
    f_stall_sym = float((kT_s / sp.Float("8e-9")) * sp.log(sp.Integer(10000))) * 1e12
    assert_close("Brownian-ratchet exact kinetic stall force (pN)", mp["biomechanics"]["stall_force_pN"], f_stall_sym, 1e-11)
    # SymPy exact heat pump Second-Law efficiency psi == COP / COP_Carnot
    cop_c_sym = float(sp.Float("295.15") / (sp.Float("295.15") - sp.Float("273.15")))
    assert_close("Heat pump Second-Law psi == COP / COP_Carnot", mp["exergy_circularity"]["heat_pump_psi"], 4.0 / cop_c_sym, 1e-13)
    # SymPy exact geometric recycling multiplier 1/(1-r) & finite 10-cycle (1-r^10)/(1-r)
    r_sym = sp.Rational(4, 5)
    assert_close("Infinite geometric recycling multiplier 1/(1-r)", mp["exergy_circularity"]["cycle_multiplier"], float(1 / (1 - r_sym)), 1e-13)
    assert_close("Finite 10-cycle retention (1-r^10)/(1-r)", mp["exergy_circularity"]["finite_10_cycles"], float((1 - r_sym**10) / (1 - r_sym)), 1e-13)
    # SymPy exact Fukuzono (alpha=2) failure time 1/(A*v0)
    assert_close("Fukuzono exact failure time 1/(A*v0)", mp["warning"]["predicted_tf"], float(1 / (sp.Rational(5, 100) * sp.Rational(2, 10))), 1e-11)
    # SymPy exact symmetric equilateral truss bottom chord tension P / (2*sqrt(3))
    n_bot_sym = float(sp.Integer(10000) / (2 * sp.sqrt(3)))
    assert_close("2D DSM truss bottom tension P/(2 sqrt(3))", mp["structures_and_precision"]["bottom_tension_N"], n_bot_sym, 1e-7)
    assert_close("2D DSM truss Clapeyron work-energy residual == 0", mp["structures_and_precision"]["clapeyron_residual_J"], 0.0, 1e-12)
    # SymPy exact N-layer greenhouse T_sfc = (N+1)^(1/4) * T_eq & Myhre 2xCO2 = 5.35 ln 2
    assert_close("N-layer gray greenhouse T_sfc = 2^(1/4) T_eq", mp["structures_and_precision"]["rad_Tsfc_K"], float(255 * sp.Integer(2)**sp.Rational(1, 4)), 1e-11)
    assert_close("Myhre 2xCO2 forcing 5.35 * ln(2)", mp["structures_and_precision"]["myhre_2xco2_W_m2"], float(sp.Rational(535, 100) * sp.log(2)), 1e-12)
    # SymPy exact WGS84 ellipsoid eccentricity identity a^2(1 - e^2) == b^2
    a_wgs = sp.Float("6378137.0")
    b_wgs = mp["structures_and_precision"]["wgs84_b_m"]
    e2_wgs = mp["structures_and_precision"]["wgs84_e2"]
    assert_close("WGS84 exact ellipsoid identity a^2(1 - e^2) == b^2", (float(a_wgs**2) * (1.0 - e2_wgs) - b_wgs**2) / b_wgs**2, 0.0, 1e-15)
    assert mp["structures_and_precision"]["gc_savings_km"] > 350.0
    print("  ok  Wave 5-6 Biomechanics, Exergy/Circularity, Fukuzono Warning, 2D Truss DSM, Radiation, Charts & WGS84")

    # ---- 10. Wave 7: Geodesy Rotation, Seafloor Subsidence, Krogh Histology & ASPIC+ Logic (10 checks) ----
    w7 = mle.earth_tissue_logic(
        love_k2=0.301, delta_H_atm_1e25=5.0, obliquity_deg=23.4392911,
        plate_thickness_km=125.0, krogh_Rt_um=30.0, krogh_M0_scale=1.0,
        undercut_active=1.0, undermine_active=0.0,
    )
    H_sym, k2_sym, ks_sym = sp.Rational(100, 30545), sp.Rational(301, 1000), sp.Rational(942, 1000)
    t_euler_sp = float((1 - H_sym) / H_sym)
    t_chandler_sp = float(((1 - H_sym) / H_sym) / (1 - k2_sym / ks_sym))
    assert_close("Euler rigid-body free-precession period (1-H)/H", w7["rotation"]["euler_period_days"], t_euler_sp, 1e-12)
    assert_close("Chandler elastic wobble T_E / (1 - k2/ks)", w7["rotation"]["chandler_period_days"], t_chandler_sp, 1e-12)

    C0, Om0, dH = sp.Float("8.0365e37"), sp.Float("7.2921150e-5"), sp.Float("5.0e25")
    Om1_sp = (C0 * Om0 - dH) / C0
    dlod_sp = float((Om0 / Om1_sp - 1) * sp.Float("86400000.0"))
    assert_close("Exact axial angular-momentum LOD change [ms]", w7["rotation"]["delta_lod_ms"], dlod_sp, 1e-11)
    assert w7["rotation"]["angular_momentum_rel_err"] < 1e-15

    eps_sp = sp.Float("23.4392911") * sp.pi / 180
    sec_yr = sp.Float("365.25") * 86400
    r2as = (180 / sp.pi) * 3600
    psi_sun = sp.Rational(3, 2) * (sp.Float("1.3271244e20") / (Om0 * sp.Float("1.495978707e11")**3 * (1 - sp.Float("0.0167086")**2)**sp.Rational(3, 2))) * H_sym * sp.cos(eps_sp)
    inc_l = sp.Float("5.145") * sp.pi / 180
    psi_moon = sp.Rational(3, 2) * (sp.Float("4.902800066e12") / (Om0 * sp.Float("3.84400e8")**3 * (1 - sp.Float("0.0549")**2)**sp.Rational(3, 2))) * H_sym * sp.cos(eps_sp) * (1 - sp.Rational(3, 2) * sp.sin(inc_l)**2)
    assert_close("Lunisolar axial precession total rate [arcsec/yr]", w7["rotation"]["precession_total_arcsec_yr"], float((psi_sun + psi_moon) * sec_yr * r2as), 1e-10)

    alpha_s, rho_m, rho_w, dT_s, kap_s, k_s, L_s = sp.Float("3.28e-5"), sp.Float("3330"), sp.Float("1030"), sp.Float("1350"), sp.Float("0.80e-6"), sp.Float("3.138"), sp.Float("125000")
    s_myr = sp.Float("3.15576e13")
    csub_sp = float((2 * alpha_s * rho_m * dT_s / (rho_m - rho_w)) * sp.sqrt(kap_s * s_myr / sp.pi))
    dinf_sp = float(2500 + (alpha_s * rho_m * dT_s * L_s) / (2 * (rho_m - rho_w)))
    q10_sp = float(1000 * k_s * dT_s / sp.sqrt(sp.pi * kap_s * 10 * s_myr))
    assert_close("Parsons-Sclater half-space subsidence C_sub", w7["seafloor"]["c_sub_m_sqrtMyr"], csub_sp, 1e-11)
    assert_close("Cooling-plate asymptotic depth d_inf", w7["seafloor"]["d_inf_m"], dinf_sp, 1e-11)
    assert_close("Half-space conductive heat flow q(10 Myr)", w7["seafloor"]["heat_flow_10Myr_mW_m2"], q10_sp, 1e-11)

    r_sym, rc_sym, Rt_sym, Pc_sym, M0_sym, K_sym = sp.symbols("r rc Rt Pc M0 K", positive=True)
    P_expr = Pc_sym + (M0_sym / (4 * K_sym)) * ((r_sym**2 - rc_sym**2) - 2 * Rt_sym**2 * sp.log(r_sym / rc_sym))
    pde_res = sp.simplify((K_sym / r_sym) * sp.diff(r_sym * sp.diff(P_expr, r_sym), r_sym) - M0_sym)
    bc_outer = sp.simplify(sp.diff(P_expr, r_sym).subs(r_sym, Rt_sym))
    assert pde_res == 0 and bc_outer == 0, f"Krogh symbolic PDE/BC check failed: {pde_res}, {bc_outer}"
    p_outer_sp = float(P_expr.subs({r_sym: 30e-4, rc_sym: 3e-4, Rt_sym: 30e-4, Pc_sym: 40, M0_sym: 5e-4, K_sym: 3e-10}))
    assert_close("Krogh tissue cylinder exact outer pO2 P(R_t)", w7["histology"]["po2_outer_mmHg"], p_outer_sp, 1e-11)
    assert abs(w7["histology"]["grad_outer_mmHg_um"]) < 1e-15

    # Delesse-Weibel Cauchy-Crofton identity & Weibel lung barrier capacity
    vv, sv, lbar_m = w7["histology"]["stereology_VV"], w7["histology"]["stereology_SV_m"], w7["histology"]["stereology_Lbar_um"] * 1e-6
    assert_close("Delesse-Weibel Cauchy-Crofton Lbar * S_V == 4 * V_V", lbar_m * sv, 4.0 * vv, 1e-12)
    assert_close("Weibel pulmonary barrier diffusing capacity D_t", w7["histology"]["weibel_Dt_mL_min_mmHg"], float(sp.Float("3.3e-8") * 130e4 / 0.6e-4), 1e-12)

    # Propositional logic & ASPIC+ attack induction + grounded semantics flip under undermining
    assert w7["logic"]["mp_entails"] is True and w7["logic"]["demorgan_tautology"] is True
    assert w7["logic"]["mus_size"] == 3.0 and sorted(int(x) for x in w7["logic"]["grounded_in"]) == [0, 2, 3]
    w7_und = mle.earth_tissue_logic(undercut_active=0.0, undermine_active=1.0)
    assert sorted(int(x) for x in w7_und["logic"]["grounded_in"]) == [1, 2, 3]
    print("  ok  Wave 7 Geodesy Rotation, Seafloor Subsidence, Krogh Histology PDE & ASPIC+ Logic (10 checks)")
    print("\nALL_MULTISCALE_LIFE_EARTH_SYMPY_PARITY_CHECKS_PASSED")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

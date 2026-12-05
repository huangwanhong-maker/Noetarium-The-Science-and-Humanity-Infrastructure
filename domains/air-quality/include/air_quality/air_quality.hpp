// Air Quality Bridge Domain (ADR 0213):
//   1. Exact Chapman stratospheric ozone steady state & Leighton photostationary
//      NO-NO2-O3 equilibrium, plus exact CH4-CO-OH feedback factor (Part 3 §1).
//   2. Urban Street-Canyon Chemistry-Ventilation Box coupling canyon geometry
//      (H/W aspect ratio, roof wind U) to ventilation timescale tau_vent,
//      chemical titration timescale tau_chem, Damkohler number Da = tau_vent/tau_chem,
//      and coupled canyon NO, NO2, O3 steady-state concentrations (Part 3 §11).
//   3. Credal Concentration-Response Health Burden Library (ADR 0149 pattern,
//      Part 3 §15): returns exact structural range [min, max] across WHO log-linear,
//      GBD IER-style saturating, and GEMM supra-linear curves, plus static baseline.
//
// Strictly pure header-only C++20: zero file/network/stdout I/O.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace air_quality {

// ============================================================================
// 1. Exact Closed-Form Atmospheric Chemistry Checks (Part 3 §1)
// ============================================================================

// Chapman stratospheric ozone steady state:
//   [O3]* = sqrt((J2 * k2 * [M]) / (J3 * k3)) * [O2]
//   (units: molecules cm^-3, s^-1, cm^6 molecule^-2 s^-1, cm^3 molecule^-1 s^-1)
inline double chapman_ozone_steady(double J2_s, double J3_s,
                                   double k2_cm6_s, double k3_cm3_s,
                                   double O2_conc, double M_conc) noexcept {
  if (J2_s <= 0.0 || J3_s <= 0.0 || k2_cm6_s <= 0.0 || k3_cm3_s <= 0.0 ||
      O2_conc <= 0.0 || M_conc <= 0.0) {
    return 0.0;
  }
  return std::sqrt((J2_s * k2_cm6_s * M_conc) / (J3_s * k3_cm3_s)) * O2_conc;
}

// Leighton photostationary state (PSS):
//   NO2 + hv -> NO + O (J_NO2),  O + O2 + M -> O3 + M (fast),  NO + O3 -> NO2 + O2 (k1)
//   Exact PSS: [O3]_PSS = J_NO2 * [NO2] / (k1 * [NO])
inline double leighton_pss_ozone_ppb(double J_NO2_s, double k1_ppb_s,
                                     double NO2_ppb, double NO_ppb) noexcept {
  if (J_NO2_s < 0.0 || k1_ppb_s <= 0.0 || NO2_ppb < 0.0 || NO_ppb <= 1e-12) return 0.0;
  return (J_NO2_s * NO2_ppb) / (k1_ppb_s * NO_ppb);
}

// Exact linear CH4-CO-OH feedback factor (Prather 1994 / Part 3 §1):
//   f = 1 / (1 - s), where s = -d ln[OH] / d ln[CH4] in (0, 1) is the OH sensitivity.
//   For standard tropospheric s in [0.25, 0.35], f in [1.33, 1.54] (typical f ~ 1.4).
inline double methane_oh_feedback_factor(double oh_sensitivity_s) noexcept {
  if (!std::isfinite(oh_sensitivity_s) || oh_sensitivity_s < 0.0 || oh_sensitivity_s >= 1.0) {
    return 0.0;
  }
  return 1.0 / (1.0 - oh_sensitivity_s);
}

// ============================================================================
// 2. Urban Street-Canyon Chemistry-Ventilation Box (Part 3 §11)
//    Couples urban-science canyon geometry (H, W) with Leighton NOx-O3 kinetics
// ============================================================================

struct StreetCanyonParams {
  double height_m = 20.0;           // Mean canyon building height H [m]
  double width_m = 16.0;            // Street width W [m] (aspect ratio H/W = 1.25)
  double roof_wind_ms = 2.5;        // Roof-level wind speed U_roof [m/s]
  double E_NOx_ppb_s = 0.08;        // Traffic NOx volume emission rate [ppb/s]
  double f_NO2_primary = 0.15;      // Primary NO2 tailpipe fraction in [0, 1]
  double bg_NO_ppb = 2.0;           // Roof-top background NO [ppb]
  double bg_NO2_ppb = 10.0;         // Roof-top background NO2 [ppb]
  double bg_O3_ppb = 40.0;          // Roof-top background O3 [ppb]
  double J_NO2_s = 0.006;           // Photolysis rate J_NO2 [s^-1] (midday clear sky)
  double k1_ppb_s = 4.4e-4;         // NO + O3 -> NO2 + O2 rate [ppb^-1 s^-1] at ~293 K
  double canopy_drag_factor = 1.0;  // Optional street-tree aerodynamic drag factor (>= 1 slows vent)
};

struct StreetCanyonState {
  double aspect_ratio = 0.0;        // H / W
  double exchange_vel_ms = 0.0;     // Roof-to-canyon exchange velocity u_e [m/s]
  double tau_vent_s = 0.0;          // Canyon ventilation residence time H / u_e [s]
  double tau_chem_s = 0.0;          // Chemical relaxation time 1 / (J_NO2 + k1*(NO + O3)) [s]
  double damkohler_Da = 0.0;        // Da = tau_vent / tau_chem
  double NO_ppb = 0.0;
  double NO2_ppb = 0.0;
  double O3_ppb = 0.0;
  double naive_inert_NO2_ppb = 0.0; // Naive baseline: pure ventilation (zero O3 titration chemistry)
  double chemical_NO2_excess_ppb = 0.0; // NO2 - naive_inert_NO2 (chemistry-driven NO2 amplification)
};

// Solves the exact steady-state coupled nonlinear street-canyon box:
//   0 = E_NO  - (NO  - bg_NO )/tau_v - k1*NO*O3 + J*NO2
//   0 = E_NO2 - (NO2 - bg_NO2)/tau_v + k1*NO*O3 - J*NO2
//   0 =       - (O3  - bg_O3 )/tau_v - k1*NO*O3 + J*NO2
// Exact conserved quantities at steady state:
//   NOx = NO + NO2 = bg_NO + bg_NO2 + (E_NO + E_NO2)*tau_v
//   Ox  = O3 + NO2 = bg_O3 + bg_NO2 + E_NO2*tau_v
// Substituting NO = NOx - NO2 and O3 = Ox - NO2 yields an exact quadratic in NO2!
inline StreetCanyonState solve_street_canyon_box(const StreetCanyonParams& p) noexcept {
  StreetCanyonState out;
  if (p.height_m <= 0.0 || p.width_m <= 0.0 || p.roof_wind_ms <= 0.0 || p.canopy_drag_factor <= 0.0) {
    return out;
  }
  out.aspect_ratio = p.height_m / p.width_m;
  // Standard OSPM/Soulhac-style canyon exchange velocity scaling u_e ~ 0.05 * U / (1 + 0.5*H/W)
  out.exchange_vel_ms = (0.05 * p.roof_wind_ms) / ((1.0 + 0.5 * out.aspect_ratio) * p.canopy_drag_factor);
  out.tau_vent_s = p.height_m / out.exchange_vel_ms;

  const double E_NO2 = p.f_NO2_primary * p.E_NOx_ppb_s;
  const double E_NO = (1.0 - p.f_NO2_primary) * p.E_NOx_ppb_s;

  // Conserved totals (exact!)
  const double NOx = p.bg_NO_ppb + p.bg_NO2_ppb + (E_NO + E_NO2) * out.tau_vent_s;
  const double Ox = p.bg_O3_ppb + p.bg_NO2_ppb + E_NO2 * out.tau_vent_s;
  const double inv_tv = 1.0 / out.tau_vent_s;

  // Naive baseline: inert ventilation without chemical reaction (k1 = J = 0)
  out.naive_inert_NO2_ppb = p.bg_NO2_ppb + E_NO2 * out.tau_vent_s;

  // Exact quadratic for y = NO2 in [0, min(NOx, Ox)]:
  //   k1 * (NOx - y) * (Ox - y) - (J + inv_tv) * y + (E_NO2 + bg_NO2 * inv_tv) = 0
  //   => k1 * y^2 - (k1*(NOx + Ox) + J + inv_tv) * y + (k1*NOx*Ox + E_NO2 + bg_NO2*inv_tv) = 0
  const double a = p.k1_ppb_s;
  const double b = -(p.k1_ppb_s * (NOx + Ox) + p.J_NO2_s + inv_tv);
  const double c = p.k1_ppb_s * NOx * Ox + E_NO2 + p.bg_NO2_ppb * inv_tv;
  const double disc = std::max(0.0, b * b - 4.0 * a * c);
  const double y = (a > 1e-15) ? ((-b - std::sqrt(disc)) / (2.0 * a)) : out.naive_inert_NO2_ppb;

  out.NO2_ppb = std::clamp(y, 0.0, std::min(NOx, Ox));
  out.NO_ppb = std::max(0.0, NOx - out.NO2_ppb);
  out.O3_ppb = std::max(0.0, Ox - out.NO2_ppb);
  out.tau_chem_s = 1.0 / std::max(1e-12, p.J_NO2_s + p.k1_ppb_s * (out.NO_ppb + out.O3_ppb));
  out.damkohler_Da = out.tau_vent_s / out.tau_chem_s;
  out.chemical_NO2_excess_ppb = out.NO2_ppb - out.naive_inert_NO2_ppb;
  return out;
}

// ============================================================================
// 3. Credal Concentration-Response Health Burden Library (ADR 0149 Pattern)
//    Explicitly reports structural range across WHO Log-Linear, IER, and GEMM
// ============================================================================

struct CredalBurdenEnvelope {
  double pm25_ug_m3 = 0.0;
  double rr_who_loglinear = 1.0;  // WHO (2021) HRAPIE log-linear relative risk
  double rr_ier_saturating = 1.0; // GBD IER-style saturating curve (Burnett et al. 2014 form)
  double rr_gemm_supralinear = 1.0; // GEMM-style supra-linear curve (Burnett et al. 2018 form)
  double paf_min = 0.0;           // Lower bound of Population Attributable Fraction (RR-1)/RR
  double paf_max = 0.0;           // Upper bound of PAF across declared structural family
  double structural_ratio = 1.0;  // paf_max / max(paf_min, eps)
};

inline CredalBurdenEnvelope evaluate_pm25_credal_burden(double pm25_ug_m3,
                                                        double tmrel_ug_m3 = 2.4) noexcept {
  CredalBurdenEnvelope out;
  out.pm25_ug_m3 = std::max(0.0, pm25_ug_m3);
  const double z = std::max(0.0, out.pm25_ug_m3 - std::max(0.0, tmrel_ug_m3));
  if (z <= 0.0) return out;

  // 1. WHO log-linear (beta ~ 0.0077 per ug/m^3 -> ~8% per 10 ug/m^3 all-cause)
  out.rr_who_loglinear = std::exp(0.0077 * z);

  // 2. GBD IER-style saturating curve: RR = 1 + alpha * (1 - exp(-gamma * z^delta))
  out.rr_ier_saturating = 1.0 + 0.55 * (1.0 - std::exp(-0.025 * std::pow(z, 0.78)));

  // 3. GEMM-style supra-linear curve: RR = exp(theta * log(1 + z/alpha) / (1 + exp(-(z - mu)/nu)))
  const double T_z = std::log(1.0 + z / 1.6) / (1.0 + std::exp(-(z - 15.5) / 36.8));
  out.rr_gemm_supralinear = std::exp(0.143 * T_z);

  auto paf = [](double rr) { return (rr > 1.0) ? ((rr - 1.0) / rr) : 0.0; };
  const double p1 = paf(out.rr_who_loglinear);
  const double p2 = paf(out.rr_ier_saturating);
  const double p3 = paf(out.rr_gemm_supralinear);
  out.paf_min = std::min({p1, p2, p3});
  out.paf_max = std::max({p1, p2, p3});
  out.structural_ratio = (out.paf_min > 1e-12) ? (out.paf_max / out.paf_min) : 1.0;
  return out;
}

}  // namespace air_quality

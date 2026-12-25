// Physiology — Plant Physiology: Farquhar-von Caemmerer-Berry (1980) biochemical C3 leaf photosynthesis with
// Bernacchi (2001) Arrhenius temperature scaling, coupled Ball-Berry (1987) stomatal conductance & Fick CO2 diffusion
// fixed-point solver, and Soil-Plant-Atmosphere Continuum (SPAC) hydraulic potential & xylem cavitation vulnerability.
//
// Pure header-only C++20, zero I/O. (ADR 0061, ADR 0284)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>

namespace physiology::plants {

inline constexpr double GAS_CONSTANT_R = 8.31446261815324;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("physiology::plants: ") + what);
}
inline double arrhenius(double val25, double Ea_J_mol, double temp_K) {
  return val25 * std::exp((Ea_J_mol * (temp_K - 298.15)) / (298.15 * GAS_CONSTANT_R * temp_K));
}
}  // namespace detail

// ---- 1. Farquhar-von Caemmerer-Berry (1980) C3 Photosynthesis + Ball-Berry (1987) Stomatal Coupling ------------------------

struct LeafParams {
  double Vcmax25 = 80.0;    // Maximum Rubisco carboxylation rate at 25 C (umol m^-2 s^-1)
  double Jmax25 = 140.0;    // Maximum electron transport rate at 25 C (umol m^-2 s^-1)
  double Rd25 = 1.2;        // Mitochondrial day respiration at 25 C (umol m^-2 s^-1)
  double alpha_q = 0.24;    // Effective quantum yield of electron transport (mol e- / mol photon)
  double theta_j = 0.70;    // Curvature of light-response hyperbola
  double g0 = 0.01;         // Residual minimum stomatal conductance (mol H2O m^-2 s^-1)
  double g1 = 9.0;          // Ball-Berry stomatal slope parameter (C3 species ~ 9)
};

struct LeafEnvironment {
  double ppfd_umol_m2_s = 1200.0;  // Incident photosynthetically active photon flux density
  double ca_ppm = 420.0;           // Ambient atmospheric CO2 mole fraction (umol/mol = ppm)
  double temp_C = 25.0;            // Leaf temperature (deg C)
  double rh = 0.65;                // Relative humidity in (0, 1]
  double o2_mmol_mol = 210.0;      // Ambient O2 concentration (mmol/mol)
  double patm_kPa = 101.325;       // Atmospheric pressure (kPa)
};

struct LeafGasExchange {
  double A_net = 0.0;       // Net CO2 assimilation (umol CO2 m^-2 s^-1)
  double W_c = 0.0;         // Rubisco-limited gross carboxylation rate
  double W_j = 0.0;         // RuBP-regeneration (light) limited rate
  double R_d = 0.0;         // Day respiration
  double C_i_ppm = 0.0;     // Intercellular CO2 concentration (ppm)
  double g_s = 0.0;         // Stomatal conductance to H2O (mol m^-2 s^-1)
  double E_mmol_m2_s = 0.0; // Transpiration flux (mmol H2O m^-2 s^-1)
  double iWUE = 0.0;        // Intrinsic water-use efficiency A_net / g_s (umol CO2 / mol H2O)
  std::string limiting_regime;  // "Rubisco" or "RuBP-light"
};

// Saturation vapor pressure of water (Tetens / Buck formula, kPa).
inline double sat_vapor_pressure_kPa(double temp_C) noexcept {
  return 0.61078 * std::exp((17.27 * temp_C) / (temp_C + 237.3));
}

// Solves coupled Farquhar-von Caemmerer-Berry (1980) photosynthesis + Ball-Berry (1987) stomatal conductance.
inline LeafGasExchange solve_c3_leaf(const LeafEnvironment& env, const LeafParams& p = {}) {
  detail::require(env.ppfd_umol_m2_s >= 0.0 && env.ca_ppm > 0.0 && env.rh > 0.0 && env.rh <= 1.0 && env.patm_kPa > 0.0,
                  "invalid leaf environment");
  const double T_K = env.temp_C + 273.15;

  // Bernacchi et al. (2001, Plant Cell Environ. 24, 253-259) temperature responses:
  const double Vcmax = detail::arrhenius(p.Vcmax25, 65330.0, T_K);
  const double Jmax  = detail::arrhenius(p.Jmax25,  43540.0, T_K);
  const double Rd    = detail::arrhenius(p.Rd25,    46390.0, T_K);
  const double Kc    = detail::arrhenius(404.9,     79430.0, T_K);  // umol/mol
  const double Ko    = detail::arrhenius(278.4,     36380.0, T_K);  // mmol/mol
  const double Gamma = detail::arrhenius(42.75,     37830.0, T_K);  // CO2 compensation point (umol/mol)

  // Non-rectangular hyperbola for electron transport rate J:
  const double I2 = p.alpha_q * env.ppfd_umol_m2_s;
  const double disc = std::max(0.0, (I2 + Jmax) * (I2 + Jmax) - 4.0 * p.theta_j * I2 * Jmax);
  const double J = (I2 + Jmax - std::sqrt(disc)) / (2.0 * p.theta_j);
  const double Km = Kc * (1.0 + env.o2_mmol_mol / Ko);

  auto eval_given_ci = [&](double ci) {
    const double wc = (ci > Gamma) ? Vcmax * (ci - Gamma) / (ci + Km) : Vcmax * (ci - Gamma) / (ci + Km);
    const double wj = J * (ci - Gamma) / (4.0 * ci + 8.0 * Gamma);
    const double an = std::min(wc, wj) - Rd;
    return std::tuple<double, double, double>{an, wc, wj};
  };

  // Damped fixed-point iteration coupling Ci <-> An <-> gs (Ball-Berry):
  double ci = 0.72 * env.ca_ppm;
  double an = 0.0, wc = 0.0, wj = 0.0, gs = p.g0;
  for (int iter = 0; iter < 120; ++iter) {
    std::tie(an, wc, wj) = eval_given_ci(ci);
    gs = std::max(p.g0, p.g0 + p.g1 * std::max(0.0, an) * env.rh / env.ca_ppm);
    // Fick's law across stomata (g_sc = g_s / 1.6): Ci = Ca - 1.6 * An / gs
    const double ci_new = std::clamp(env.ca_ppm - 1.6 * an / gs, 10.0, env.ca_ppm * 1.5);
    if (std::fabs(ci_new - ci) < 1e-8) { ci = ci_new; break; }
    ci = 0.5 * ci + 0.5 * ci_new;
  }
  std::tie(an, wc, wj) = eval_given_ci(ci);
  gs = std::max(p.g0, p.g0 + p.g1 * std::max(0.0, an) * env.rh / env.ca_ppm);

  const double vpd_kPa = sat_vapor_pressure_kPa(env.temp_C) * (1.0 - env.rh);
  const double E_mol = gs * (vpd_kPa / env.patm_kPa);

  LeafGasExchange out;
  out.A_net = an;
  out.W_c = wc;
  out.W_j = wj;
  out.R_d = Rd;
  out.C_i_ppm = ci;
  out.g_s = gs;
  out.E_mmol_m2_s = E_mol * 1000.0;
  out.iWUE = gs > 0.0 ? an / gs : 0.0;
  out.limiting_regime = (wc <= wj) ? "Rubisco" : "RuBP-light";
  return out;
}

// ---- 2. Soil-Plant-Atmosphere Continuum (SPAC) Hydraulic Potential & Xylem Cavitation --------------------------------------
// Leaf water potential: Psi_leaf = Psi_soil - E / K_plant - rho * g * height (MPa).
// Weibull xylem vulnerability curve: PLC = 1 - exp(-( -Psi_leaf / b )^c) in [0, 1].

struct SpacHydraulics {
  double psi_leaf_MPa = 0.0;
  double plc_fraction = 0.0;  // Percent loss of xylem conductivity in [0, 1]
};

inline SpacHydraulics evaluate_spac(double psi_soil_MPa = -0.3, double transpiration_mmol_m2_s = 3.0,
                                    double K_plant_mmol_m2_s_MPa = 4.0, double canopy_height_m = 15.0,
                                    double p50_MPa = -3.0, double weibull_c = 2.5) {
  detail::require(K_plant_mmol_m2_s_MPa > 0.0 && canopy_height_m >= 0.0 && p50_MPa < 0.0 && weibull_c > 0.0,
                  "invalid SPAC hydraulic parameters");
  const double gravity_MPa = (998.0 * 9.80665 * canopy_height_m) * 1e-6;
  const double psi_leaf = psi_soil_MPa - (transpiration_mmol_m2_s / K_plant_mmol_m2_s_MPa) - gravity_MPa;
  // Scale parameter b so PLC(p50_MPa) = 0.5 exactly: exp(-( |p50|/b )^c) = 0.5 => b = |p50| / (ln 2)^(1/c)
  const double b = std::fabs(p50_MPa) / std::pow(std::log(2.0), 1.0 / weibull_c);
  const double tension = std::max(0.0, -psi_leaf);
  const double plc = 1.0 - std::exp(-std::pow(tension / b, weibull_c));
  return SpacHydraulics{psi_leaf, std::clamp(plc, 0.0, 1.0)};
}

}  // namespace physiology::plants

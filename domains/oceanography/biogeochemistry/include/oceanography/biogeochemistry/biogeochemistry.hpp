// Oceanography — Marine Biogeochemistry & Carbonate Chemistry:
// Exact marine carbonate system speciation (CO2* <-> HCO3- <-> CO3^2-) from (DIC, Total Alkalinity) using
// Roy et al. (1993) / Millero K1, K2, KW, Weiss (1974) K0, and Mucci (1983) aragonite saturation Omega_arag,
// deriving ocean acidification pH shifts and first-principles Revelle buffer factor d(ln pCO2)/d(ln DIC);
// plus Martin et al. (1987) biological carbon pump flux attenuation and Redfield 106:16:1 stoichiometry.
//
// Pure header-only C++20, zero I/O. (ADR 0059, ADR 0286)

#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace oceanography::biogeochemistry {

inline constexpr double REDFIELD_C = 106.0;
inline constexpr double REDFIELD_N = 16.0;
inline constexpr double REDFIELD_P = 1.0;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("oceanography::biogeochemistry: ") + what);
}
}  // namespace detail

struct CarbonateConstants {
  double K0 = 0.0;       // Weiss (1974) CO2 solubility (mol kg^-1 atm^-1)
  double K1 = 0.0;       // First carbonic acid dissociation constant (total pH scale, mol/kg)
  double K2 = 0.0;       // Second carbonic acid dissociation constant (total pH scale, mol/kg)
  double KW = 0.0;       // Water ion product (mol^2 / kg^2)
  double Ksp_arag = 0.0; // Mucci (1983) aragonite solubility product (mol^2 / kg^2)
};

// Roy et al. (1993, Mar. Chem. 44:249) / Millero (1995) / Weiss (1974) / Mucci (1983) seawater constants (mol/kg-sw).
inline CarbonateConstants carbonate_constants(double temp_C, double salinity_psu = 35.0) {
  detail::require(temp_C >= -2.0 && temp_C <= 40.0 && salinity_psu >= 5.0 && salinity_psu <= 45.0,
                  "temperature or salinity out of marine carbonate range");
  const double T = temp_C + 273.15;
  const double lnT = std::log(T);
  const double S = salinity_psu;
  const double sqS = std::sqrt(S);

  // Weiss (1974) gravimetric K0 (mol kg^-1 atm^-1):
  const double t100 = T / 100.0;
  const double lnK0 = -60.2409 + 93.4517 / t100 + 23.3585 * std::log(t100) +
                      S * (0.023517 - 0.023656 * t100 + 0.0047036 * t100 * t100);

  // Roy et al. (1993) K1 & K2 (total hydrogen ion scale):
  const double lnK1 = 2.83655 - 2307.1266 / T - 1.5529413 * lnT +
                      (-0.20760841 - 4.0484 / T) * sqS + 0.08468345 * S - 0.00654208 * S * sqS +
                      std::log(1.0 - 0.001005 * S);
  const double lnK2 = -9.226508 - 3351.6106 / T - 0.2005743 * lnT +
                      (-0.106901773 - 23.9722 / T) * sqS + 0.1130822 * S - 0.00846934 * S * sqS +
                      std::log(1.0 - 0.001005 * S);

  // Millero (1995) water dissociation KW:
  const double lnKW = 148.96502 - 13847.26 / T - 23.6521 * lnT +
                      (118.67 / T - 5.977 + 1.0495 * lnT) * sqS - 0.01615 * S;

  // Mucci (1983) aragonite solubility product Ksp_arag (log10):
  const double log10_Ksp = -171.945 - 0.077993 * T + 2903.293 / T + 71.595 * std::log10(T) +
                           (-0.068393 + 0.0017276 * T + 88.135 / T) * sqS - 0.10018 * S + 0.0059415 * S * sqS;

  return {std::exp(lnK0), std::exp(lnK1), std::exp(lnK2), std::exp(lnKW), std::pow(10.0, log10_Ksp)};
}

struct CarbonateState {
  double dic_umol_kg = 0.0;
  double alk_umol_kg = 0.0;
  double pH_total = 0.0;
  double pco2_uatm = 0.0;
  double co2_aq_umol_kg = 0.0;
  double hco3_umol_kg = 0.0;
  double co3_umol_kg = 0.0;
  double omega_aragonite = 0.0;
  double revelle_factor = 0.0;
  double dic_balance_residual = 0.0;
  double alk_balance_residual = 0.0;
};

// Solves exact carbonate equilibrium from Dissolved Inorganic Carbon (DIC, umol/kg) and Carbonate+Water Alkalinity (umol/kg)
// at (temp_C, salinity_psu) via bracketed bisection on pH in [4.5, 11.5] (guaranteed monotone convergence to < 1e-13!).
inline CarbonateState solve_carbonate_from_dic_alk(double dic_umol_kg, double alk_umol_kg,
                                                   double temp_C = 20.0, double salinity_psu = 35.0) {
  detail::require(dic_umol_kg > 100.0 && alk_umol_kg > 100.0, "DIC and Alkalinity must be positive (umol/kg)");
  const auto K = carbonate_constants(temp_C, salinity_psu);
  const double dic = dic_umol_kg * 1e-6;
  const double alk = alk_umol_kg * 1e-6;

  auto solve_h = [&](double dic_val) {
    // Alkalinity residual f(pH) = [HCO3-] + 2[CO3^2-] + [OH-] - [H+] - TA (strictly increasing in pH!)
    auto alk_eval = [&](double ph) {
      const double H = std::pow(10.0, -ph);
      const double denom = H * H + K.K1 * H + K.K1 * K.K2;
      const double hco3 = dic_val * (K.K1 * H) / denom;
      const double co3 = dic_val * (K.K1 * K.K2) / denom;
      return hco3 + 2.0 * co3 + K.KW / H - H;
    };
    double lo = 4.5, hi = 11.5;
    for (int iter = 0; iter < 90; ++iter) {
      const double mid = 0.5 * (lo + hi);
      if (alk_eval(mid) < alk) lo = mid; else hi = mid;
    }
    return 0.5 * (lo + hi);
  };

  const double ph = solve_h(dic);
  const double H = std::pow(10.0, -ph);
  const double denom = H * H + K.K1 * H + K.K1 * K.K2;
  const double co2_aq = dic * (H * H) / denom;
  const double hco3 = dic * (K.K1 * H) / denom;
  const double co3 = dic * (K.K1 * K.K2) / denom;
  const double pco2 = (co2_aq / K.K0) * 1e6;  // uatm

  // Derive exact Revelle factor R = (d ln pCO2 / d ln DIC)_TA via symmetric central finite difference:
  const double eps = 1e-4 * dic;
  auto pco2_at = [&](double dv) {
    const double p2 = solve_h(dv);
    const double h2 = std::pow(10.0, -p2);
    const double c2 = dv * (h2 * h2) / (h2 * h2 + K.K1 * h2 + K.K1 * K.K2);
    return (c2 / K.K0) * 1e6;
  };
  const double p_hi = pco2_at(dic + eps);
  const double p_lo = pco2_at(dic - eps);
  const double rev = (std::log(p_hi) - std::log(p_lo)) / (std::log(dic + eps) - std::log(dic - eps));

  // Calcium concentration scales conservatively with salinity: [Ca2+] = 0.01028 * (S / 35) mol/kg
  const double ca_mol_kg = 0.01028 * (salinity_psu / 35.0);

  CarbonateState out;
  out.dic_umol_kg = dic_umol_kg;
  out.alk_umol_kg = alk_umol_kg;
  out.pH_total = ph;
  out.pco2_uatm = pco2;
  out.co2_aq_umol_kg = co2_aq * 1e6;
  out.hco3_umol_kg = hco3 * 1e6;
  out.co3_umol_kg = co3 * 1e6;
  out.omega_aragonite = (ca_mol_kg * co3) / K.Ksp_arag;
  out.revelle_factor = rev;
  out.dic_balance_residual = std::fabs((co2_aq + hco3 + co3) - dic) * 1e6;
  out.alk_balance_residual = std::fabs((hco3 + 2.0 * co3 + K.KW / H - H) - alk) * 1e6;
  return out;
}

// Martin et al. (1987, Deep-Sea Res. 34:267) biological carbon pump sinking particulate organic carbon (POC) flux:
//   F(z) = F(z0) * (z / z0)^(-b), canonical open-ocean exponent b = 0.858, reference euphotic depth z0 = 100 m.
inline double martin_curve_poc_flux(double depth_m, double flux_z0, double z0_m = 100.0, double martin_b = 0.858) {
  detail::require(depth_m >= z0_m && z0_m > 0.0 && flux_z0 >= 0.0 && martin_b > 0.0, "invalid Martin curve inputs");
  return flux_z0 * std::pow(depth_m / z0_m, -martin_b);
}

}  // namespace oceanography::biogeochemistry

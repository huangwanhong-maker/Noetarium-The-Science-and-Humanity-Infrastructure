// Climate — Coupled Ocean-Atmosphere Energy & Carbon-Cycle Box Model (standing directly on air_sea::fluxes!):
// Couples live COARE/Weiss/Wanninkhof air-sea CO2 transfer (`air_sea::fluxes::air_sea_co2_flux`), Revelle carbonate
// buffer seawater chemistry with Takahashi thermal pCO2 feedback (+4.23%/K), deep-ocean carbon ventilation, and a
// two-layer ocean-atmosphere energy balance model. Preserves total carbon mass identically to machine precision.
//
// Pure header-only C++20, zero I/O. (ADR 0007, ADR 0135, ADR 0285)

#pragma once

#include <air_sea/fluxes/fluxes.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace climate::coupled {

inline constexpr double PGC_PER_PPM = 2.124;          // 1 ppm CO2 = 2.124 PgC in global atmosphere
inline constexpr double GLOBAL_OCEAN_AREA_M2 = 3.619e14;
inline constexpr double GRAMS_C_PER_MOL = 12.011;
inline constexpr double TAKAHASHI_BETA_K = 0.0423;    // d ln(pCO2_sea) / dT (K^-1)

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("climate::coupled: ") + what);
}
}  // namespace detail

struct CoupledParams {
  double preind_pco2_ppm = 280.0;    // Preindustrial equilibrium pCO2 (ppm)
  double surface_ocean_C0_PgC = 900.0;  // Preindustrial mixed-layer DIC inventory (PgC)
  double deep_ocean_C0_PgC = 37100.0;   // Preindustrial deep-ocean DIC inventory (PgC)
  double revelle_factor = 10.0;      // Seawater Revelle buffer factor d(ln pCO2)/d(ln DIC)
  double deep_exchange_per_yr = 0.045; // Surface <-> deep ocean carbon ventilation rate (yr^-1, ~22 yr turnover)
  double mean_u10_m_s = 7.5;         // Global mean 10-m wind speed over ocean for Wanninkhof k_w (m/s)
  double base_sst_C = 17.5;          // Global mean preindustrial SST (C)
  double salinity_psu = 35.0;
  // Two-layer ocean-atmosphere thermal energy balance (Geoffroy 2013 canonical values):
  double forcing_2x_W_m2 = 3.71;     // Radiative forcing for CO2 doubling (W/m^2)
  double lambda_feedback = 1.13;     // Climate feedback parameter (W m^-2 K^-1 -> ECS ~ 3.28 K)
  double C_surface_Wyr_m2K = 7.3;    // Upper-ocean heat capacity (W yr m^-2 K^-1)
  double C_deep_Wyr_m2K = 106.0;     // Deep-ocean heat capacity (W yr m^-2 K^-1)
  double gamma_heat_W_m2K = 0.73;    // Surface-deep heat exchange coefficient (W m^-2 K^-1)
  bool enable_thermal_carbon_feedback = true;
};

struct CoupledState {
  double C_atm_PgC = 0.0;
  double C_sfc_PgC = 0.0;
  double C_deep_PgC = 0.0;
  double dT_sfc_K = 0.0;
  double dT_deep_K = 0.0;
};

struct CoupledRun {
  std::vector<double> year;
  std::vector<double> pco2_air_ppm;
  std::vector<double> pco2_sea_uatm;
  std::vector<double> dT_sfc_K;
  std::vector<double> ocean_uptake_PgC_yr;
  std::vector<double> cumulative_emissions_PgC;
  double max_carbon_mass_error_PgC = 0.0;  // Exact conservation check |C_tot(t) - (C_tot(0) + CumEmiss)|
  double final_airborne_fraction = 0.0;
  double final_dT_K = 0.0;
  double final_pco2_ppm = 0.0;
};

// Computes ocean surface pCO2 from DIC anomaly (Revelle buffer) and SST anomaly (Takahashi thermal effect).
inline double ocean_surface_pco2_uatm(double C_sfc_PgC, double dT_sfc_K, const CoupledParams& p) {
  const double rel_dic = (C_sfc_PgC - p.surface_ocean_C0_PgC) / p.surface_ocean_C0_PgC;
  const double chem = std::max(0.1, 1.0 + p.revelle_factor * rel_dic);
  const double therm = p.enable_thermal_carbon_feedback ? std::exp(TAKAHASHI_BETA_K * dT_sfc_K) : 1.0;
  return p.preind_pco2_ppm * chem * therm;
}

// Converts air_sea::fluxes::air_sea_co2_flux (mol m^-2 yr^-1) into global ocean CO2 uptake (PgC / yr, positive into ocean).
inline double global_ocean_co2_uptake_PgC_yr(double pco2_air_ppm, double pco2_sea_uatm, double dT_sfc_K,
                                             const CoupledParams& p) {
  const double sst = std::clamp(p.base_sst_C + dT_sfc_K, -1.8, 40.0);
  const auto fx = air_sea::fluxes::air_sea_co2_flux(p.mean_u10_m_s, sst, pco2_sea_uatm, pco2_air_ppm, p.salinity_psu);
  // flux_mol_m2_yr > 0 is outgassing, so uptake = -flux_mol_m2_yr * area * 12.011 g/mol * 1e-15 Pg/g
  return (-fx.flux_mol_m2_yr) * GLOBAL_OCEAN_AREA_M2 * GRAMS_C_PER_MOL * 1e-15;
}

// Integrates the coupled ocean-atmosphere energy & carbon system under a declared emission rate function E(year) (PgC/yr).
template <typename EmissionFn>
inline CoupledRun simulate_coupled_carbon_climate(const CoupledParams& p, EmissionFn&& emissions_PgC_yr,
                                                  double n_years = 200.0, double dt_yr = 0.1) {
  detail::require(n_years > 0.0 && dt_yr > 0.0 && p.preind_pco2_ppm > 50.0 && p.revelle_factor > 0.0,
                  "invalid coupled climate parameters");
  const std::size_t steps = static_cast<std::size_t>(std::ceil(n_years / dt_yr));
  const std::size_t stride = std::max<std::size_t>(1, steps / 250);

  CoupledState st{p.preind_pco2_ppm * PGC_PER_PPM, p.surface_ocean_C0_PgC, p.deep_ocean_C0_PgC, 0.0, 0.0};
  const double C_init_total = st.C_atm_PgC + st.C_sfc_PgC + st.C_deep_PgC;
  double cum_emiss = 0.0;

  auto rhs = [&](double t, const CoupledState& s, double& dCa, double& dCs, double& dCd, double& dTs, double& dTd) {
    const double E = std::max(0.0, static_cast<double>(emissions_PgC_yr(t)));
    const double pco2_a = std::max(10.0, s.C_atm_PgC / PGC_PER_PPM);
    const double pco2_s = ocean_surface_pco2_uatm(s.C_sfc_PgC, s.dT_sfc_K, p);
    const double F_as = global_ocean_co2_uptake_PgC_yr(pco2_a, pco2_s, s.dT_sfc_K, p);
    // Surface-deep exchange proportional to excess concentration difference (zero at preindustrial equilibrium!)
    const double F_sd = p.deep_exchange_per_yr *
                        ((s.C_sfc_PgC - p.surface_ocean_C0_PgC) -
                         (p.surface_ocean_C0_PgC / p.deep_ocean_C0_PgC) * (s.C_deep_PgC - p.deep_ocean_C0_PgC));
    dCa = E - F_as;
    dCs = F_as - F_sd;
    dCd = F_sd;

    const double F_rad = p.forcing_2x_W_m2 * std::log2(pco2_a / p.preind_pco2_ppm);
    dTs = (F_rad - p.lambda_feedback * s.dT_sfc_K - p.gamma_heat_W_m2K * (s.dT_sfc_K - s.dT_deep_K)) / p.C_surface_Wyr_m2K;
    dTd = (p.gamma_heat_W_m2K * (s.dT_sfc_K - s.dT_deep_K)) / p.C_deep_Wyr_m2K;
  };

  CoupledRun out;
  for (std::size_t k = 0; k <= steps; ++k) {
    const double t = static_cast<double>(k) * dt_yr;
    const double pco2_a = st.C_atm_PgC / PGC_PER_PPM;
    const double pco2_s = ocean_surface_pco2_uatm(st.C_sfc_PgC, st.dT_sfc_K, p);
    const double F_as = global_ocean_co2_uptake_PgC_yr(pco2_a, pco2_s, st.dT_sfc_K, p);
    const double c_tot = st.C_atm_PgC + st.C_sfc_PgC + st.C_deep_PgC;
    out.max_carbon_mass_error_PgC = std::max(out.max_carbon_mass_error_PgC, std::fabs(c_tot - (C_init_total + cum_emiss)));

    if (k % stride == 0 || k == steps) {
      out.year.push_back(t);
      out.pco2_air_ppm.push_back(pco2_a);
      out.pco2_sea_uatm.push_back(pco2_s);
      out.dT_sfc_K.push_back(st.dT_sfc_K);
      out.ocean_uptake_PgC_yr.push_back(F_as);
      out.cumulative_emissions_PgC.push_back(cum_emiss);
    }
    if (k == steps) break;

    // RK4 on coupled state + exact Simpson/RK4 quadrature of emissions for exact carbon mass conservation!
    const double e0 = std::max(0.0, static_cast<double>(emissions_PgC_yr(t)));
    const double em = std::max(0.0, static_cast<double>(emissions_PgC_yr(t + 0.5 * dt_yr)));
    const double e1 = std::max(0.0, static_cast<double>(emissions_PgC_yr(t + dt_yr)));
    cum_emiss += (dt_yr / 6.0) * (e0 + 4.0 * em + e1);

    double k1a, k1s, k1d, k1ts, k1td, k2a, k2s, k2d, k2ts, k2td, k3a, k3s, k3d, k3ts, k3td, k4a, k4s, k4d, k4ts, k4td;
    rhs(t, st, k1a, k1s, k1d, k1ts, k1td);
    CoupledState s2{st.C_atm_PgC + 0.5 * dt_yr * k1a, st.C_sfc_PgC + 0.5 * dt_yr * k1s,
                    st.C_deep_PgC + 0.5 * dt_yr * k1d, st.dT_sfc_K + 0.5 * dt_yr * k1ts, st.dT_deep_K + 0.5 * dt_yr * k1td};
    rhs(t + 0.5 * dt_yr, s2, k2a, k2s, k2d, k2ts, k2td);
    CoupledState s3{st.C_atm_PgC + 0.5 * dt_yr * k2a, st.C_sfc_PgC + 0.5 * dt_yr * k2s,
                    st.C_deep_PgC + 0.5 * dt_yr * k2d, st.dT_sfc_K + 0.5 * dt_yr * k2ts, st.dT_deep_K + 0.5 * dt_yr * k2td};
    rhs(t + 0.5 * dt_yr, s3, k3a, k3s, k3d, k3ts, k3td);
    CoupledState s4{st.C_atm_PgC + dt_yr * k3a, st.C_sfc_PgC + dt_yr * k3s,
                    st.C_deep_PgC + dt_yr * k3d, st.dT_sfc_K + dt_yr * k3ts, st.dT_deep_K + dt_yr * k3td};
    rhs(t + dt_yr, s4, k4a, k4s, k4d, k4ts, k4td);

    st.C_atm_PgC  += (dt_yr / 6.0) * (k1a + 2.0 * k2a + 2.0 * k3a + k4a);
    st.C_sfc_PgC  += (dt_yr / 6.0) * (k1s + 2.0 * k2s + 2.0 * k3s + k4s);
    st.C_deep_PgC += (dt_yr / 6.0) * (k1d + 2.0 * k2d + 2.0 * k3d + k4d);
    st.dT_sfc_K   += (dt_yr / 6.0) * (k1ts + 2.0 * k2ts + 2.0 * k3ts + k4ts);
    st.dT_deep_K  += (dt_yr / 6.0) * (k1td + 2.0 * k2td + 2.0 * k3td + k4td);
  }

  out.final_dT_K = st.dT_sfc_K;
  out.final_pco2_ppm = st.C_atm_PgC / PGC_PER_PPM;
  out.final_airborne_fraction = cum_emiss > 1e-6 ? (st.C_atm_PgC - p.preind_pco2_ppm * PGC_PER_PPM) / cum_emiss : 0.0;
  return out;
}

}  // namespace climate::coupled

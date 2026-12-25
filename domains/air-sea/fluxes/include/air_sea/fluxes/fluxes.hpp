// Air-Sea — Bulk Turbulent Fluxes & Air-Sea CO2 Gas Exchange: COARE 3.5 Monin-Obukhov similarity iterative bulk solver
// (Fairall et al. 2003; Edson et al. 2013), Charnock wind roughness, Weiss (1974) CO2 seawater solubility, and
// Wanninkhof (2014) air-sea CO2 transfer velocity & flux.
//
// Pure header-only C++20, zero I/O, exact SI conventions. (ADR 0007, ADR 0284)

#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>

namespace air_sea::fluxes {

inline constexpr double GRAVITY_G = 9.80665;        // m s^-2
inline constexpr double VON_KARMAN = 0.40;          // dimensionless
inline constexpr double CP_AIR = 1004.67;           // J kg^-1 K^-1
inline constexpr double R_DRY_AIR = 287.058;        // J kg^-1 K^-1
inline constexpr double RHO_SEAWATER = 1025.0;      // kg m^-3

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("air_sea::fluxes: ") + what);
}
}  // namespace detail

// ---- 1. Moist Air & Seawater Surface Thermodynamics -------------------------------------------------------------------------

// Buck (1981) saturation vapor pressure over pure liquid water (Pa).
inline double sat_vapor_pressure_Pa(double temp_C) noexcept {
  return 611.21 * std::exp((18.678 - temp_C / 234.5) * (temp_C / (257.14 + temp_C)));
}

// Specific humidity q (kg/kg) from vapor pressure e (Pa) and pressure p (Pa).
inline double specific_humidity(double e_Pa, double p_Pa) noexcept {
  constexpr double eps = 0.62198;
  return (eps * e_Pa) / std::max(1.0, p_Pa - (1.0 - eps) * e_Pa);
}

// Saturation specific humidity directly at the saline sea surface (Raoult factor 0.98 for S ~ 35 psu).
inline double sea_surface_qsat(double sst_C, double p_Pa = 101325.0, double salinity_psu = 35.0) noexcept {
  const double sal_factor = 1.0 - 0.000537 * salinity_psu;  // ~ 0.9812 at 35 psu
  return specific_humidity(sal_factor * sat_vapor_pressure_Pa(sst_C), p_Pa);
}

// Latent heat of vaporization of water (J / kg).
inline double latent_heat_vaporization(double temp_C) noexcept {
  return (2.501 - 0.00237 * temp_C) * 1e6;
}

// Monin-Obukhov stability profile functions (Fairall et al. 2003 / Grachev et al. 2000 / Beljaars-Holtslag 1991).
inline double psi_momentum(double zeta) noexcept {
  if (zeta >= 0.0) {
    // Stable Beljaars-Holtslag (1991)
    const double z = std::min(zeta, 50.0);
    return -(0.7 * z + 0.75 * (z - 14.28) * std::exp(-0.35 * z) + 10.71);
  }
  // Unstable Kansas + convective blend (Fairall et al. 2003)
  const double x = std::pow(1.0 - 15.0 * zeta, 0.25);
  const double psik = 2.0 * std::log(0.5 * (1.0 + x)) + std::log(0.5 * (1.0 + x * x)) - 2.0 * std::atan(x) + 0.5 * std::numbers::pi;
  const double y = std::cbrt(1.0 - 10.15 * zeta);
  const double psic = 1.5 * std::log((1.0 + y + y * y) / 3.0) - std::sqrt(3.0) * std::atan((1.0 + 2.0 * y) / std::sqrt(3.0)) + std::numbers::pi / std::sqrt(3.0);
  const double f = (zeta * zeta) / (1.0 + zeta * zeta);
  return (1.0 - f) * psik + f * psic;
}

inline double psi_scalar(double zeta) noexcept {
  if (zeta >= 0.0) {
    const double z = std::min(zeta, 50.0);
    return -(std::pow(1.0 + (2.0 / 3.0) * z, 1.5) + 0.6667 * (z - 14.28) * std::exp(-0.35 * z) + 8.525);
  }
  const double x = std::sqrt(1.0 - 15.0 * zeta);
  const double psik = 2.0 * std::log(0.5 * (1.0 + x));
  const double y = std::cbrt(1.0 - 34.15 * zeta);
  const double psic = 1.5 * std::log((1.0 + y + y * y) / 3.0) - std::sqrt(3.0) * std::atan((1.0 + 2.0 * y) / std::sqrt(3.0)) + std::numbers::pi / std::sqrt(3.0);
  const double f = (zeta * zeta) / (1.0 + zeta * zeta);
  return (1.0 - f) * psik + f * psic;
}

// ---- 2. COARE 3.5 Bulk Air-Sea Turbulent Flux Algorithm (Edson et al. 2013) -------------------------------------------------

struct BulkInputs {
  double wind_speed_m_s = 8.0;     // Wind speed U at height zu (m/s)
  double sst_C = 20.0;             // Sea surface skin temperature (deg C)
  double air_temp_C = 18.0;        // Air temperature at height zt (deg C)
  double rel_humidity = 0.78;      // Relative humidity in (0, 1] at height zq
  double pressure_Pa = 101325.0;   // Surface air pressure (Pa)
  double salinity_psu = 35.0;      // Sea surface salinity (psu)
  double z_wind_m = 10.0;          // Anemometer height (m)
  double z_temp_m = 10.0;          // Thermometer / hygrometer height (m)
};

struct BulkFluxes {
  double u_star_m_s = 0.0;         // Friction velocity u_* (m/s)
  double u10n_m_s = 0.0;           // Neutral 10-m wind speed (m/s)
  double wind_stress_N_m2 = 0.0;   // Surface momentum flux tau = rho_a * u_*^2 (Pa = N/m^2)
  double sensible_heat_W_m2 = 0.0; // Q_H (positive = ocean -> atmosphere)
  double latent_heat_W_m2 = 0.0;   // Q_E (positive = ocean -> atmosphere, evaporative cooling)
  double net_turbulent_W_m2 = 0.0; // Q_H + Q_E
  double evaporation_mm_day = 0.0; // Freshwater loss rate (mm/day)
  double cd10n = 0.0;              // Neutral 10-m drag coefficient
  double ch10n = 0.0;              // Neutral 10-m Stanton number
  double ce10n = 0.0;              // Neutral 10-m Dalton number
  double obukhov_L_m = 0.0;        // Monin-Obukhov stability length L (m)
  double zeta = 0.0;               // Dimensionless stability z_wind / L (<0 unstable, >0 stable)
  double air_density_kg_m3 = 0.0;
};

inline BulkFluxes coare35_bulk_fluxes(const BulkInputs& in) {
  detail::require(in.wind_speed_m_s >= 0.0 && in.rel_humidity > 0.0 && in.rel_humidity <= 1.0 &&
                      in.pressure_Pa > 10000.0 && in.z_wind_m > 0.2 && in.z_temp_m > 0.2,
                  "invalid COARE 3.5 bulk inputs");
  const double T_air_K = in.air_temp_C + 273.15;
  const double q_air = specific_humidity(in.rel_humidity * sat_vapor_pressure_Pa(in.air_temp_C), in.pressure_Pa);
  const double q_sea = sea_surface_qsat(in.sst_C, in.pressure_Pa, in.salinity_psu);
  const double rho_a = in.pressure_Pa / (R_DRY_AIR * T_air_K * (1.0 + 0.608 * q_air));
  const double Lv = latent_heat_vaporization(in.sst_C);
  const double nu_air = 1.326e-5 * (1.0 + 6.542e-3 * in.air_temp_C + 8.301e-6 * in.air_temp_C * in.air_temp_C);

  // Potential temperature difference (ocean minus air, including adiabatic lapse over z_temp)
  const double dT = in.sst_C - (in.air_temp_C + 0.0098 * in.z_temp_m);
  const double dq = q_sea - q_air;

  // First-guess neutral drag & friction velocity
  double u_gust = 0.5;
  double u_eff = std::sqrt(in.wind_speed_m_s * in.wind_speed_m_s + u_gust * u_gust);
  double u_star = 0.035 * u_eff;
  double t_star = -0.035 * dT;
  double q_star = -0.035 * dq;
  double z0 = 1e-4, z0t = 5.5e-5;
  double zeta_u = 0.0, zeta_t = 0.0, L = 1e6;

  // Iterate Monin-Obukhov similarity equations (COARE 3.5 converges to < 1e-10 in ~15 iterations)
  for (int iter = 0; iter < 30; ++iter) {
    // Wind-dependent Charnock coefficient (Edson et al. 2013, COARE 3.5):
    const double u10_est = std::clamp(in.wind_speed_m_s, 0.0, 25.0);
    const double charnock = std::clamp(0.0017 * u10_est - 0.005, 0.011, 0.028);
    z0 = charnock * u_star * u_star / GRAVITY_G + 0.11 * nu_air / std::max(u_star, 1e-4);
    const double R_r = z0 * u_star / nu_air;
    z0t = std::min(1.6e-4, 5.8e-5 * std::pow(std::max(R_r, 1e-4), -0.72));

    // Virtual temperature buoyancy flux scale
    const double tv_star = t_star * (1.0 + 0.61 * q_air) + 0.61 * T_air_K * q_star;
    const double inv_L = (VON_KARMAN * GRAVITY_G * tv_star) / (T_air_K * (1.0 + 0.61 * q_air) * std::max(u_star * u_star, 1e-8));
    L = std::fabs(inv_L) > 1e-9 ? (1.0 / inv_L) : (inv_L >= 0 ? 1e9 : -1e9);
    zeta_u = std::clamp(in.z_wind_m * inv_L, -50.0, 20.0);
    zeta_t = std::clamp(in.z_temp_m * inv_L, -50.0, 20.0);

    // Convective gustiness when unstable (ocean warmer than air)
    const double Bf = -GRAVITY_G / T_air_K * u_star * tv_star;
    u_gust = (Bf > 0.0) ? std::max(0.2, 1.2 * std::cbrt(Bf * 600.0)) : 0.2;
    u_eff = std::sqrt(in.wind_speed_m_s * in.wind_speed_m_s + u_gust * u_gust);

    const double den_u = std::max(1.0, std::log(in.z_wind_m / z0) - psi_momentum(zeta_u));
    const double den_t = std::max(1.0, std::log(in.z_temp_m / z0t) - psi_scalar(zeta_t));
    u_star = VON_KARMAN * u_eff / den_u;
    t_star = -VON_KARMAN * dT / den_t;
    q_star = -VON_KARMAN * dq / den_t;
  }

  BulkFluxes out;
  out.u_star_m_s = u_star;
  out.air_density_kg_m3 = rho_a;
  out.wind_stress_N_m2 = rho_a * u_star * u_star * (in.wind_speed_m_s / u_eff);
  out.sensible_heat_W_m2 = -rho_a * CP_AIR * u_star * t_star;
  out.latent_heat_W_m2 = -rho_a * Lv * u_star * q_star;
  out.net_turbulent_W_m2 = out.sensible_heat_W_m2 + out.latent_heat_W_m2;
  // 1 kg m^-2 s^-1 of freshwater = 1 mm s^-1 = 86400 mm day^-1
  out.evaporation_mm_day = (out.latent_heat_W_m2 / Lv) * 86400.0;
  out.obukhov_L_m = L;
  out.zeta = zeta_u;

  const double ln10_z0 = std::log(10.0 / z0);
  const double ln10_z0t = std::log(10.0 / z0t);
  out.cd10n = (VON_KARMAN / ln10_z0) * (VON_KARMAN / ln10_z0);
  out.ch10n = (VON_KARMAN / ln10_z0) * (VON_KARMAN / ln10_z0t);
  out.ce10n = out.ch10n;
  out.u10n_m_s = (u_star / VON_KARMAN) * ln10_z0;
  return out;
}

// ---- 3. Air-Sea CO2 Gas Exchange (Weiss 1974 Solubility + Wanninkhof 2014 Transfer Velocity) --------------------------------

// Weiss (1974, Mar. Chem. 2, 203-215) CO2 solubility K_0 in seawater (mol m^-3 uatm^-1 * 1e6 = mol L^-1 atm^-1).
inline double co2_solubility_mol_L_atm(double sst_C, double salinity_psu = 35.0) {
  detail::require(sst_C > -5.0 && sst_C < 45.0 && salinity_psu >= 0.0 && salinity_psu <= 45.0, "invalid SST or salinity");
  const double T = sst_C + 273.15;
  const double t100 = T / 100.0;
  const double lnK0 = -58.0931 + 90.5069 / t100 + 22.2940 * std::log(t100) +
                      salinity_psu * (0.027766 - 0.025888 * t100 + 0.0050578 * t100 * t100);
  return std::exp(lnK0);
}

// Wanninkhof (2014, Limnol. Oceanogr. Methods 12, 351-362) Schmidt number of CO2 in seawater (salinity 35 psu).
inline double co2_schmidt_number(double sst_C) noexcept {
  const double t = sst_C;
  return 2116.8 - 136.25 * t + 4.7353 * t * t - 0.092307 * t * t * t + 0.0007555 * t * t * t * t;
}

struct Co2FluxResult {
  double K0_mol_L_atm = 0.0;        // Weiss solubility
  double schmidt = 0.0;             // Wanninkhof Sc(T)
  double kw_cm_hr = 0.0;            // Gas transfer velocity k_w (cm/hr)
  double flux_mol_m2_yr = 0.0;      // Positive = ocean outgassing; negative = ocean CO2 uptake
  double uptake_umol_m2_s = 0.0;    // Positive = ocean CO2 uptake (same units & sign as C3 leaf assimilation A_net!)
};

inline Co2FluxResult air_sea_co2_flux(double u10_m_s, double sst_C, double pco2_sea_uatm,
                                      double pco2_air_uatm = 420.0, double salinity_psu = 35.0) {
  detail::require(u10_m_s >= 0.0 && pco2_sea_uatm >= 0.0 && pco2_air_uatm >= 0.0, "invalid CO2 flux inputs");
  Co2FluxResult out;
  out.K0_mol_L_atm = co2_solubility_mol_L_atm(sst_C, salinity_psu);
  out.schmidt = co2_schmidt_number(sst_C);
  out.kw_cm_hr = 0.251 * u10_m_s * u10_m_s * std::sqrt(660.0 / out.schmidt);
  // Convert kw from cm/hr to m/s: * 1e-2 / 3600; K0 from mol/(L atm) to mol/(m^3 uatm): * 1e3 * 1e-6 = * 1e-3.
  const double kw_m_s = out.kw_cm_hr * (1e-2 / 3600.0);
  const double K0_mol_m3_uatm = out.K0_mol_L_atm * 1e-3;
  const double flux_mol_m2_s = kw_m_s * K0_mol_m3_uatm * (pco2_sea_uatm - pco2_air_uatm);
  out.flux_mol_m2_yr = flux_mol_m2_s * 31557600.0;
  out.uptake_umol_m2_s = -flux_mol_m2_s * 1e6;
  return out;
}

}  // namespace air_sea::fluxes

// Meteorology — Moist Atmospheric Thermodynamics & Convective Instability:
// Bolton (1980) saturation vapor pressure, mixing ratio, dewpoint, virtual & equivalent potential temperature theta_e,
// Lifting Condensation Level (LCL), exact dry & pseudoadiabatic moist lapse rates (Gamma_m < Gamma_d), and exact
// vertical parcel ascent integrator computing LFC, EL, CAPE (J/kg), and CIN (J/kg) on arbitrary soundings.
//
// Pure header-only C++20, zero I/O, exact SI units. (ADR 0007, ADR 0285)

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace meteorology::moist {

inline constexpr double GRAVITY_G = 9.80665;    // m s^-2
inline constexpr double R_DRY = 287.058;        // J kg^-1 K^-1
inline constexpr double R_VAPOR = 461.50;       // J kg^-1 K^-1
inline constexpr double EPSILON = R_DRY / R_VAPOR;  // 0.62198
inline constexpr double CP_DRY = 1004.67;       // J kg^-1 K^-1
inline constexpr double KAPPA_DRY = R_DRY / CP_DRY;  // 0.28572
inline constexpr double LV_0C = 2.501e6;        // J kg^-1 latent heat of vaporization at 0 C
inline constexpr double P0_REF = 100000.0;      // Pa (1000 hPa reference)
inline constexpr double DRY_LAPSE_K_M = GRAVITY_G / CP_DRY;  // 0.009761 K/m = 9.761 K/km

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("meteorology::moist: ") + what);
}
}  // namespace detail

// Bolton (1980, Mon. Wea. Rev. 108:1046) Eq. (10): saturation vapor pressure over liquid water (Pa).
inline double sat_vapor_pressure_Pa(double temp_K) {
  detail::require(temp_K > 150.0 && temp_K < 380.0, "temperature out of tropospheric range");
  const double tc = temp_K - 273.15;
  return 611.2 * std::exp((17.67 * tc) / (tc + 243.5));
}

// Inverse of Bolton (1980) Eq. (10): dewpoint temperature (K) from vapor pressure e (Pa).
inline double dewpoint_K(double e_Pa) {
  detail::require(e_Pa > 1e-3, "vapor pressure must be positive");
  const double ln_ratio = std::log(e_Pa / 611.2);
  const double td_C = (243.5 * ln_ratio) / (17.67 - ln_ratio);
  return td_C + 273.15;
}

// Latent heat of vaporization Lv(T) (J / kg).
inline double latent_heat_J_kg(double temp_K) noexcept {
  return LV_0C - 2370.0 * (temp_K - 273.15);
}

// Water vapor mixing ratio r = eps * e / (p - e) (kg / kg).
inline double mixing_ratio(double e_Pa, double p_Pa) {
  detail::require(e_Pa >= 0.0 && p_Pa > e_Pa, "pressure must exceed vapor pressure");
  return EPSILON * e_Pa / (p_Pa - e_Pa);
}

inline double sat_mixing_ratio(double temp_K, double p_Pa) {
  const double es = sat_vapor_pressure_Pa(temp_K);
  if (es >= 0.99 * p_Pa) return EPSILON * 99.0;
  return mixing_ratio(es, p_Pa);
}

// Exact virtual temperature T_v = T * (1 + r / eps) / (1 + r) (K).
inline double virtual_temperature_K(double temp_K, double r_kg_kg) {
  detail::require(temp_K > 0.0 && r_kg_kg >= 0.0, "invalid virtual temperature inputs");
  return temp_K * (1.0 + r_kg_kg / EPSILON) / (1.0 + r_kg_kg);
}

// Dry potential temperature theta = T * (p0 / p)^(R_d / c_pd) (K).
inline double potential_temperature_K(double temp_K, double p_Pa) {
  detail::require(temp_K > 0.0 && p_Pa > 0.0, "invalid potential temperature inputs");
  return temp_K * std::pow(P0_REF / p_Pa, KAPPA_DRY);
}

struct LclState {
  double temp_K = 0.0;
  double pressure_Pa = 0.0;
};

// Bolton (1980) Eq. (15) & Poisson adiabatic ascent: Lifting Condensation Level (T_LCL, p_LCL).
inline LclState lifting_condensation_level(double temp_K, double dewpoint_in_K, double p_Pa) {
  detail::require(temp_K > 180.0 && dewpoint_in_K > 150.0 && dewpoint_in_K <= temp_K + 1e-9 && p_Pa > 1000.0,
                  "invalid LCL inputs (dewpoint must not exceed temperature)");
  const double td = std::min(dewpoint_in_K, temp_K);
  const double t_lcl = 56.0 + 1.0 / (1.0 / (td - 56.0) + std::log(temp_K / td) / 800.0);
  const double p_lcl = p_Pa * std::pow(t_lcl / temp_K, 1.0 / KAPPA_DRY);
  return {t_lcl, p_lcl};
}

// Bolton (1980) Eq. (43): equivalent potential temperature theta_e (K), accurate to ~0.02 K.
inline double equivalent_potential_temperature_K(double temp_K, double dewpoint_in_K, double p_Pa) {
  const double e = sat_vapor_pressure_Pa(std::min(dewpoint_in_K, temp_K));
  const double r = mixing_ratio(e, p_Pa);
  const auto lcl = lifting_condensation_level(temp_K, dewpoint_in_K, p_Pa);
  const double theta_dl = temp_K * std::pow(P0_REF / (p_Pa - e), KAPPA_DRY) *
                          std::pow(temp_K / lcl.temp_K, 0.28 * r);
  return theta_dl * std::exp(((3036.0 / lcl.temp_K) - 1.78) * r * (1.0 + 0.448 * r));
}

// Exact pseudoadiabatic saturated moist lapse rate Gamma_m = -dT/dz (K / m). Strictly 0 < Gamma_m < Gamma_d.
inline double moist_adiabatic_lapse_rate_K_m(double temp_K, double p_Pa) {
  const double rs = sat_mixing_ratio(temp_K, p_Pa);
  const double lv = latent_heat_J_kg(temp_K);
  const double num = 1.0 + (lv * rs) / (R_DRY * temp_K);
  const double den = 1.0 + (lv * lv * rs * EPSILON) / (CP_DRY * R_DRY * temp_K * temp_K);
  return DRY_LAPSE_K_M * (num / den);
}

// dT/d(ln p) along a saturated pseudoadiabat (K): positive (T drops as ln p decreases upward).
inline double dT_dlnp_moist(double temp_K, double p_Pa) {
  const double rs = sat_mixing_ratio(temp_K, p_Pa);
  const double lv = latent_heat_J_kg(temp_K);
  const double num = R_DRY * temp_K + lv * rs;
  const double den = CP_DRY + (lv * lv * rs * EPSILON) / (R_DRY * temp_K * temp_K);
  return num / den;
}

struct SoundingLevel {
  double pressure_Pa = 100000.0;
  double temp_K = 288.15;
  double dewpoint_K = 280.0;
};

struct ParcelProfileResult {
  double lcl_pressure_Pa = 0.0;
  double lcl_temp_K = 0.0;
  double theta_e_K = 0.0;
  double cape_J_kg = 0.0;      // Convective Available Potential Energy (>= 0)
  double cin_J_kg = 0.0;       // Convective Inhibition (<= 0)
  double lfc_pressure_Pa = 0.0; // Level of Free Convection (0 if none)
  double el_pressure_Pa = 0.0;  // Equilibrium Level (0 if none)
  std::vector<double> pressure_Pa;
  std::vector<double> env_Tv_K;
  std::vector<double> parcel_Tv_K;
};

// Integrates a surface parcel upward through a sounding sorted from high pressure (surface) to low pressure (aloft).
inline ParcelProfileResult compute_parcel_profile(const std::vector<SoundingLevel>& sounding) {
  detail::require(sounding.size() >= 3, "sounding requires at least 3 pressure levels");
  for (std::size_t i = 1; i < sounding.size(); ++i) {
    detail::require(sounding[i].pressure_Pa < sounding[i - 1].pressure_Pa && sounding[i].pressure_Pa > 1000.0,
                    "sounding pressures must strictly decrease with height");
  }

  const auto& sfc = sounding.front();
  const auto lcl = lifting_condensation_level(sfc.temp_K, sfc.dewpoint_K, sfc.pressure_Pa);
  const double r0 = mixing_ratio(sat_vapor_pressure_Pa(std::min(sfc.dewpoint_K, sfc.temp_K)), sfc.pressure_Pa);

  ParcelProfileResult out;
  out.lcl_pressure_Pa = lcl.pressure_Pa;
  out.lcl_temp_K = lcl.temp_K;
  out.theta_e_K = equivalent_potential_temperature_K(sfc.temp_K, sfc.dewpoint_K, sfc.pressure_Pa);

  // Interpolate environmental T and Td linearly in ln(p) onto a fine vertical grid (200 levels) for accurate CAPE/CIN.
  const std::size_t N = 200;
  const double lnp_bot = std::log(sounding.front().pressure_Pa);
  const double lnp_top = std::log(sounding.back().pressure_Pa);
  const double dlnp = (lnp_top - lnp_bot) / static_cast<double>(N - 1);  // negative upward

  auto interp_env = [&](double p) {
    const double lp = std::log(p);
    std::size_t hi = 1;
    while (hi + 1 < sounding.size() && sounding[hi].pressure_Pa > p) ++hi;
    const std::size_t lo = hi - 1;
    const double lp0 = std::log(sounding[lo].pressure_Pa);
    const double lp1 = std::log(sounding[hi].pressure_Pa);
    const double f = std::clamp((lp - lp0) / (lp1 - lp0), 0.0, 1.0);
    const double T = sounding[lo].temp_K + f * (sounding[hi].temp_K - sounding[lo].temp_K);
    const double Td = sounding[lo].dewpoint_K + f * (sounding[hi].dewpoint_K - sounding[lo].dewpoint_K);
    const double r = mixing_ratio(sat_vapor_pressure_Pa(std::min(Td, T)), p);
    return virtual_temperature_K(T, r);
  };

  double Tp = sfc.temp_K;
  double p_prev = sfc.pressure_Pa;
  out.pressure_Pa.reserve(N);
  out.env_Tv_K.reserve(N);
  out.parcel_Tv_K.reserve(N);

  for (std::size_t i = 0; i < N; ++i) {
    const double p = std::exp(lnp_bot + static_cast<double>(i) * dlnp);
    if (i > 0) {
      if (p >= lcl.pressure_Pa) {
        Tp = sfc.temp_K * std::pow(p / sfc.pressure_Pa, KAPPA_DRY);
      } else {
        // Handle exact crossing of LCL if previous step was below LCL
        double p_start = p_prev;
        if (p_prev > lcl.pressure_Pa) {
          Tp = lcl.temp_K;
          p_start = lcl.pressure_Pa;
        }
        const double dlp = std::log(p / p_start);  // negative
        const double k1 = dT_dlnp_moist(Tp, p_start);
        const double p_mid = std::sqrt(p_start * p);
        const double k2 = dT_dlnp_moist(Tp + 0.5 * dlp * k1, p_mid);
        const double k3 = dT_dlnp_moist(Tp + 0.5 * dlp * k2, p_mid);
        const double k4 = dT_dlnp_moist(Tp + dlp * k3, p);
        Tp = std::max(160.0, Tp + (dlp / 6.0) * (k1 + 2.0 * k2 + 2.0 * k3 + k4));
      }
      p_prev = p;
    }

    const double rp = (p >= lcl.pressure_Pa) ? r0 : sat_mixing_ratio(Tp, p);
    const double Tvp = virtual_temperature_K(Tp, rp);
    const double Tve = interp_env(p);
    out.pressure_Pa.push_back(p);
    out.env_Tv_K.push_back(Tve);
    out.parcel_Tv_K.push_back(Tvp);
  }

  // Integrate CAPE and CIN via trapezoid rule in ln(p): dE = R_d * (Tvp - Tve) * (-dlnp)
  double max_cape_seg = 0.0;
  bool seen_pos = false;
  for (std::size_t i = 1; i < N; ++i) {
    const double b0 = out.parcel_Tv_K[i - 1] - out.env_Tv_K[i - 1];
    const double b1 = out.parcel_Tv_K[i] - out.env_Tv_K[i];
    const double b_avg = 0.5 * (b0 + b1);
    const double dE = R_DRY * b_avg * (-dlnp);
    if (b_avg > 0.0) {
      if (!seen_pos) {
        out.lfc_pressure_Pa = out.pressure_Pa[i];
        seen_pos = true;
      }
      out.cape_J_kg += dE;
      out.el_pressure_Pa = out.pressure_Pa[i];
      max_cape_seg = std::max(max_cape_seg, out.cape_J_kg);
    } else if (!seen_pos) {
      out.cin_J_kg += dE;  // negative energy barrier below LFC
    }
  }
  if (!seen_pos) out.cin_J_kg = 0.0;
  return out;
}

}  // namespace meteorology::moist

// Atmospheric radiation budget & radiative transfer:
//   - Exact Planck blackbody spectral radiance B_lambda(T) & B_nu(T), Wien displacement law,
//     and Stefan-Boltzmann integrated exitance sigma T^4
//   - Schwarzschild isothermal slab radiative transfer (Kirchhoff emissivity eps = 1 - exp(-tau))
//   - Exact N-layer gray radiative-equilibrium greenhouse stack T_sfc = (N + 1)^(1/4) T_eq
//   - IPCC Myhre et al. (1998) logarithmic CO2 radiative forcing and Planck climate feedback
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact statistical-mechanics & radiative-transfer laws): Planck distribution, Wien
//     displacement constant, Stefan-Boltzmann law, Kirchhoff identity eps + trans = 1, Schwarzschild
//     isothermal slab solution, and exact N-layer radiative equilibrium T_sfc = (N + 1)^(1/4) T_eq.
//   - Grade B (standard empirical climate forcing): Myhre et al. (1998, GRL 25:2715) CO2 forcing
//     coefficient 5.35 W/m^2.

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace meteorology::radiation_budget {

inline constexpr double kPlanckH    = 6.62607015e-34;     // J s (exact SI 2019)
inline constexpr double kSpeedC     = 299792458.0;        // m s^-1 (exact SI)
inline constexpr double kBoltzmann  = 1.380649e-23;       // J K^-1 (exact SI 2019)
inline constexpr double kSigmaSB    = 5.670374419e-8;     // W m^-2 K^-4
inline constexpr double kWienB      = 2.897771955e-3;     // m K (exact CODATA)
inline constexpr double kPi         = 3.14159265358979323846;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("meteorology::radiation_budget: ") + what);
}
}  // namespace detail

// Planck spectral radiance per unit wavelength B_lambda(lambda, T) [W sr^-1 m^-3].
inline double planck_radiance_lambda(double wavelength_m, double temp_K) {
  detail::require(wavelength_m > 0.0 && temp_K > 0.0, "positive wavelength and temperature required");
  const double num = 2.0 * kPlanckH * kSpeedC * kSpeedC / std::pow(wavelength_m, 5);
  const double x = (kPlanckH * kSpeedC) / (wavelength_m * kBoltzmann * temp_K);
  if (x > 700.0) return 0.0;
  return num / std::expm1(x);
}

// Planck spectral radiance per unit frequency B_nu(nu, T) [W sr^-1 m^-2 Hz^-1].
inline double planck_radiance_nu(double freq_Hz, double temp_K) {
  detail::require(freq_Hz > 0.0 && temp_K > 0.0, "positive frequency and temperature required");
  const double num = 2.0 * kPlanckH * std::pow(freq_Hz, 3) / (kSpeedC * kSpeedC);
  const double x = (kPlanckH * freq_Hz) / (kBoltzmann * temp_K);
  if (x > 700.0) return 0.0;
  return num / std::expm1(x);
}

// Wien's displacement peak wavelength lambda_max = b / T [m].
inline double wien_peak_wavelength_m(double temp_K) {
  detail::require(temp_K > 0.0, "positive temperature required");
  return kWienB / temp_K;
}

// Stefan-Boltzmann hemispherical blackbody exitance F = pi * int B_lambda dlambda = sigma * T^4 [W/m^2].
inline double stefan_boltzmann_flux_W_m2(double temp_K, double emissivity = 1.0) {
  detail::require(temp_K >= 0.0 && emissivity >= 0.0 && emissivity <= 1.0,
                  "non-negative T and emissivity in [0, 1]");
  const double t2 = temp_K * temp_K;
  return emissivity * kSigmaSB * t2 * t2;
}

// ============================================================================================
// Schwarzschild Isothermal Slab & N-Layer Gray Greenhouse Stack
// ============================================================================================

struct SlabTransferResult {
  double transmissivity    = 0.0;  // exp(-tau / mu)
  double emissivity        = 0.0;  // 1 - exp(-tau / mu) (Kirchhoff == absorptivity)
  double outgoing_radiance = 0.0;  // I_in * trans + B_slab * eps
};

// Exact analytical solution of Schwarzschild equation dI/dtau = -I + B_slab along slant cosine mu in (0, 1].
inline SlabTransferResult schwarzschild_isothermal_slab(double I_in, double B_slab,
                                                        double optical_depth, double cos_zenith = 1.0) {
  detail::require(optical_depth >= 0.0 && cos_zenith > 0.0 && cos_zenith <= 1.0,
                  "non-negative optical depth and cos_zenith in (0, 1]");
  const double tau_eff = optical_depth / cos_zenith;
  const double trans = std::exp(-tau_eff);
  const double eps = -std::expm1(-tau_eff);
  return {trans, eps, I_in * trans + B_slab * eps};
}

// Exact N-layer transparent-shortwave, opaque-longwave radiative-equilibrium stack:
//   sigma T_sfc^4 = (N + 1) * sigma T_eq^4  =>  T_sfc = (N + 1)^(1/4) * T_eq,
//   layer k (from top k=1..N) satisfies T_k = k^(1/4) * T_eq.
inline double n_layer_surface_temp_K(double T_eq_K, int num_layers) {
  detail::require(T_eq_K > 0.0 && num_layers >= 0, "positive T_eq and non-negative layer count");
  return T_eq_K * std::pow(static_cast<double>(num_layers + 1), 0.25);
}

// ============================================================================================
// Global Top-of-Atmosphere Budget, Myhre CO2 Forcing & Planck Climate Feedback
// ============================================================================================

struct EarthBudgetSummary {
  double absorbed_shortwave_W_m2 = 0.0;  // (S0 / 4) * (1 - A)
  double outgoing_longwave_W_m2  = 0.0;  // eps_eff * sigma * T_sfc^4
  double net_imbalance_W_m2      = 0.0;  // ASR - OLR
  double effective_T_eq_K        = 0.0;  // (ASR / sigma)^(1/4)
  double planck_feedback_W_m2_K  = 0.0;  // d(OLR)/dT = -4 * eps_eff * sigma * T_sfc^3 (negative = stabilizing)
};

inline EarthBudgetSummary earth_toa_budget(double solar_constant_W_m2, double bond_albedo,
                                           double surface_temp_K, double effective_emissivity = 0.612) {
  detail::require(solar_constant_W_m2 > 0.0 && bond_albedo >= 0.0 && bond_albedo < 1.0 &&
                  surface_temp_K > 0.0 && effective_emissivity > 0.0 && effective_emissivity <= 1.0,
                  "valid radiative budget parameters required");
  const double asr = 0.25 * solar_constant_W_m2 * (1.0 - bond_albedo);
  const double olr = stefan_boltzmann_flux_W_m2(surface_temp_K, effective_emissivity);
  const double teq = std::pow(asr / kSigmaSB, 0.25);
  const double planck = -4.0 * effective_emissivity * kSigmaSB * std::pow(surface_temp_K, 3);
  return {asr, olr, asr - olr, teq, planck};
}

// Myhre et al. (1998) logarithmic CO2 radiative forcing: Delta F = 5.35 * ln(C / C0) [W/m^2].
inline double myhre_co2_forcing_W_m2(double co2_ppm, double ref_co2_ppm = 280.0) {
  detail::require(co2_ppm > 0.0 && ref_co2_ppm > 0.0, "positive CO2 concentrations required");
  return 5.35 * std::log(co2_ppm / ref_co2_ppm);
}

}  // namespace meteorology::radiation_budget

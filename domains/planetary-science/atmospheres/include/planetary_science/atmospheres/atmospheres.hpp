// Planetary atmospheres: stellar radiative equilibrium, Eddington two-stream gray greenhouse
// warming, hydrostatic scale height, dry adiabatic lapse rate, and Jeans thermal escape.
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact radiative/kinetic laws): Stefan-Boltzmann equilibrium T_eq, Eddington two-stream
//     gray radiative equilibrium T_sfc = T_eq (1 + 3*tau/4)^(1/4) and skin temperature T_eq / 2^(1/4),
//     hydrostatic scale height H = R_gas T / (M g), dry adiabat Gamma_d = g / c_p, and Jeans thermal
//     escape parameter lambda_J = G M m / (k_B T R_exo) with Maxwell-Boltzmann flux integral.
//   - Grade B (comparative planetology benchmarks): solar constant 1361 W/m^2 and canonical
//     terrestrial/outer-solar-system Bond albedos and IR optical depths (Earth, Mars, Venus, Titan).

#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace planetary_science::atmospheres {

inline constexpr double kG          = 6.67430e-11;       // m^3 kg^-1 s^-2
inline constexpr double kBoltzmann  = 1.380649e-23;      // J K^-1
inline constexpr double kAvogadro   = 6.02214076e23;     // mol^-1
inline constexpr double kRGas       = 8.31446261815324;  // J mol^-1 K^-1
inline constexpr double kSigmaSB    = 5.670374419e-8;    // W m^-2 K^-4
inline constexpr double kSolar1AU   = 1361.0;            // W m^-2 at 1 AU
inline constexpr double kPi         = 3.14159265358979323846;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("planetary_science::atmospheres: ") + what);
}
}  // namespace detail

// Stellar irradiance at orbital distance a_AU around a star of luminosity L_over_Lsun.
inline double stellar_irradiance_W_m2(double semi_major_axis_AU, double luminosity_Lsun = 1.0) {
  detail::require(semi_major_axis_AU > 0.0 && luminosity_Lsun > 0.0, "positive orbital distance and luminosity");
  return kSolar1AU * luminosity_Lsun / (semi_major_axis_AU * semi_major_axis_AU);
}

// Planetary radiative equilibrium temperature for a fast-rotating sphere:
//   T_eq = [ S * (1 - A) / (4 * sigma_SB) ]^(1/4).
inline double equilibrium_temperature_K(double irradiance_W_m2, double bond_albedo) {
  detail::require(irradiance_W_m2 > 0.0 && bond_albedo >= 0.0 && bond_albedo < 1.0,
                  "positive irradiance and bond albedo in [0, 1)");
  return std::pow(irradiance_W_m2 * (1.0 - bond_albedo) / (4.0 * kSigmaSB), 0.25);
}

struct GrayGreenhouseResult {
  double irradiance_W_m2     = 0.0;
  double equilibrium_temp_K  = 0.0;  // T_eq (tau = 0)
  double skin_temp_K         = 0.0;  // T_skin = T_eq / 2^(1/4) (top-of-atmosphere optically thin limit)
  double surface_temp_K      = 0.0;  // T_sfc = T_eq * (1 + 3*tau/4)^(1/4)
  double greenhouse_warming_K = 0.0; // T_sfc - T_eq
};

// Eddington two-stream gray radiative-equilibrium greenhouse model:
//   sigma T_sfc^4 = sigma T_eq^4 * (1 + 3 * tau_ir / 4).
inline GrayGreenhouseResult eddington_greenhouse(double semi_major_axis_AU,
                                                 double bond_albedo,
                                                 double ir_optical_depth,
                                                 double luminosity_Lsun = 1.0) {
  detail::require(ir_optical_depth >= 0.0, "non-negative IR optical depth required");
  const double S = stellar_irradiance_W_m2(semi_major_axis_AU, luminosity_Lsun);
  const double Teq = equilibrium_temperature_K(S, bond_albedo);
  const double Tskin = Teq / std::pow(2.0, 0.25);
  const double Tsfc = Teq * std::pow(1.0 + 0.75 * ir_optical_depth, 0.25);
  return {S, Teq, Tskin, Tsfc, Tsfc - Teq};
}

// Hydrostatic isothermal scale height H = R_gas * T / (M * g) [m].
inline double scale_height_m(double temp_K, double molar_mass_kg_mol, double gravity_m_s2) {
  detail::require(temp_K > 0.0 && molar_mass_kg_mol > 0.0 && gravity_m_s2 > 0.0,
                  "positive temperature, molar mass, and gravity required");
  return (kRGas * temp_K) / (molar_mass_kg_mol * gravity_m_s2);
}

// Dry adiabatic lapse rate Gamma_d = g / c_p [K/m].
inline double dry_adiabatic_lapse_K_m(double gravity_m_s2, double cp_J_kg_K) {
  detail::require(gravity_m_s2 > 0.0 && cp_J_kg_K > 0.0, "positive gravity and specific heat required");
  return gravity_m_s2 / cp_J_kg_K;
}

// ============================================================================================
// Jeans (1925) Thermal Atmospheric Escape
// ============================================================================================

struct JeansEscapeResult {
  double escape_speed_m_s     = 0.0;  // v_esc = sqrt(2 G M / R_exo)
  double thermal_speed_m_s    = 0.0;  // v_th  = sqrt(2 k_B T_exo / m)
  double lambda_jeans         = 0.0;  // (v_esc / v_th)^2 = G M m / (k_B T_exo R_exo)
  double escape_flux_m2_s     = 0.0;  // Phi_J = n_exo * v_th / (2 sqrt(pi)) * (1 + lambda) * exp(-lambda)
  bool   geologically_retained = false; // lambda_J >= 20 canonical retention heuristic
};

inline JeansEscapeResult jeans_escape(double body_mass_kg,
                                      double exobase_radius_m,
                                      double exobase_temp_K,
                                      double molar_mass_kg_mol,
                                      double exobase_density_m3 = 1.0e13) {
  detail::require(body_mass_kg > 0.0 && exobase_radius_m > 0.0 && exobase_temp_K > 0.0 &&
                  molar_mass_kg_mol > 0.0 && exobase_density_m3 >= 0.0,
                  "positive planetary/gas parameters required");
  const double m_mol = molar_mass_kg_mol / kAvogadro;
  const double v_esc = std::sqrt(2.0 * kG * body_mass_kg / exobase_radius_m);
  const double v_th = std::sqrt(2.0 * kBoltzmann * exobase_temp_K / m_mol);
  const double lam = (kG * body_mass_kg * m_mol) / (kBoltzmann * exobase_temp_K * exobase_radius_m);
  const double flux = (exobase_density_m3 * v_th / (2.0 * std::sqrt(kPi))) * (1.0 + lam) * std::exp(-lam);
  return {v_esc, v_th, lam, flux, lam >= 20.0};
}

}  // namespace planetary_science::atmospheres

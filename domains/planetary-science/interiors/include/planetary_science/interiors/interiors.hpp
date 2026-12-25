// Planetary interiors: exact two-layer differentiated Moment-of-Inertia factor (MoIF),
// hydrostatic central pressure integration, Kelvin-Love tidal number k2, and Peale-Cassen-Reynolds
// eccentricity tidal heating. Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact continuum/algebraic identities): homogeneous sphere MoIF = 2/5, differentiated
//     core-mantle MoIF < 2/5 for rho_c > rho_m, exact two-layer central hydrostatic pressure,
//     closed-form MoIF-to-core inversion, and Kelvin-Love bounds 0 < k2 < 3/2.
//   - Grade B (canonical planetary rheology & tidal dissipation): uniform-rigidity Kelvin k2 and
//     eccentricity tidal dissipation (Peale, Cassen and Reynolds 1979, Science 203:892-894).

#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace planetary_science::interiors {

inline constexpr double kG  = 6.67430e-11;           // m^3 kg^-1 s^-2 (CODATA 2018/2022)
inline constexpr double kPi = 3.14159265358979323846;

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("planetary_science::interiors: ") + what);
}
}  // namespace detail

struct TwoLayerBody {
  double radius_m             = 6.371e6;   // total planetary radius R (m)
  double core_radius_m        = 3.480e6;   // core radius R_c (m), 0 <= R_c <= R
  double core_density_kg_m3   = 10900.0;   // core bulk density (kg/m^3)
  double mantle_density_kg_m3 = 4460.0;    // mantle bulk density (kg/m^3)
};

struct TwoLayerSummary {
  double mass_kg               = 0.0;
  double mean_density_kg_m3    = 0.0;
  double surface_gravity_m_s2  = 0.0;
  double core_radius_fraction  = 0.0;  // f = R_c / R
  double core_mass_fraction    = 0.0;  // M_c / M
  double moif                  = 0.0;  // dimensionless I / (M R^2)
  double cmb_pressure_Pa       = 0.0;  // exact hydrostatic pressure at core-mantle boundary
  double central_pressure_Pa   = 0.0;  // exact hydrostatic pressure at r = 0
};

inline TwoLayerSummary solve_two_layer(const TwoLayerBody& b) {
  detail::require(b.radius_m > 0.0 && b.core_radius_m >= 0.0 && b.core_radius_m <= b.radius_m,
                  "0 <= R_c <= R and R > 0");
  detail::require(b.core_density_kg_m3 > 0.0 && b.mantle_density_kg_m3 > 0.0,
                  "positive densities required");
  const double R = b.radius_m;
  const double Rc = b.core_radius_m;
  const double f = Rc / R;
  const double f3 = f * f * f;
  const double f5 = f3 * f * f;
  const double rm = b.mantle_density_kg_m3;
  const double rc = b.core_density_kg_m3;
  const double dr = rc - rm;

  const double rho_bar = rm + dr * f3;
  const double vol = (4.0 / 3.0) * kPi * R * R * R;
  const double mass = rho_bar * vol;
  const double g_sfc = kG * mass / (R * R);
  const double core_mass = (4.0 / 3.0) * kPi * Rc * Rc * Rc * rc;
  const double moif = 0.4 * (rm + dr * f5) / rho_bar;

  // Exact hydrostatic pressure at CMB (r = Rc) and center (r = 0)
  double p_cmb = (2.0 / 3.0) * kPi * kG * rm * rm * (R * R - Rc * Rc);
  if (Rc > 0.0) {
    p_cmb += (4.0 / 3.0) * kPi * kG * rm * dr * Rc * Rc * Rc * (1.0 / Rc - 1.0 / R);
  }
  const double p_center = p_cmb + (2.0 / 3.0) * kPi * kG * rc * rc * Rc * Rc;

  return {mass, rho_bar, g_sfc, f, core_mass / mass, moif, p_cmb, p_center};
}

struct CoreInversion {
  double core_radius_fraction = 0.0;  // f = R_c / R
  double core_density_kg_m3   = 0.0;  // inferred rho_c
};

// Exact closed-form two-layer inversion of (mean_density, MoIF, mantle_density) -> (f = R_c/R, rho_c):
//   f^2 = (2.5 * rho_bar * moif - rho_m) / (rho_bar - rho_m),  rho_c = rho_m + (rho_bar - rho_m) / f^3.
inline CoreInversion invert_core_from_moif(double mean_density_kg_m3,
                                           double moif,
                                           double mantle_density_kg_m3) {
  detail::require(mean_density_kg_m3 > mantle_density_kg_m3 && mantle_density_kg_m3 > 0.0,
                  "differentiated body requires mean_density > mantle_density > 0");
  detail::require(moif > 0.0 && moif < 0.4, "differentiated body requires 0 < MoIF < 0.4");
  const double num = 2.5 * mean_density_kg_m3 * moif - mantle_density_kg_m3;
  const double den = mean_density_kg_m3 - mantle_density_kg_m3;
  detail::require(num > 0.0 && num < den, "MoIF outside physically realizable two-layer bounds");
  const double f = std::sqrt(num / den);
  const double rho_c = mantle_density_kg_m3 + den / (f * f * f);
  return {f, rho_c};
}

// Numerical spherical hydrostatic profile for arbitrary radial density function rho(r).
struct HydrostaticProfile {
  std::vector<double> r_m;
  std::vector<double> mass_enclosed_kg;
  std::vector<double> gravity_m_s2;
  std::vector<double> pressure_Pa;
  double moif = 0.0;
};

template <typename DensityFn>
inline HydrostaticProfile integrate_hydrostatic(double radius_m, DensityFn&& rho_fn, int shells = 2000) {
  detail::require(radius_m > 0.0 && shells >= 10, "positive radius and shells >= 10");
  const double dr = radius_m / static_cast<double>(shells);
  HydrostaticProfile out;
  out.r_m.resize(shells + 1);
  out.mass_enclosed_kg.resize(shells + 1, 0.0);
  out.gravity_m_s2.resize(shells + 1, 0.0);
  out.pressure_Pa.resize(shells + 1, 0.0);

  double M = 0.0;
  double I_sum = 0.0;
  out.r_m[0] = 0.0;
  for (int i = 0; i < shells; ++i) {
    const double r0 = dr * static_cast<double>(i);
    const double r1 = dr * static_cast<double>(i + 1);
    const double rm = 0.5 * (r0 + r1);
    const double rho = rho_fn(rm);
    detail::require(rho > 0.0, "positive radial density required");
    const double dM = (4.0 / 3.0) * kPi * rho * (r1 * r1 * r1 - r0 * r0 * r0);
    // Exact moment of inertia of uniform spherical shell [r0, r1]: (8/15)*pi*rho*(r1^5 - r0^5)
    const double dI = (8.0 / 15.0) * kPi * rho * (std::pow(r1, 5) - std::pow(r0, 5));
    M += dM;
    I_sum += dI;
    out.r_m[i + 1] = r1;
    out.mass_enclosed_kg[i + 1] = M;
    out.gravity_m_s2[i + 1] = kG * M / (r1 * r1);
  }
  // Integrate pressure inward from surface P(R) = 0
  for (int i = shells - 1; i >= 0; --i) {
    const double rm = 0.5 * (out.r_m[i] + out.r_m[i + 1]);
    const double rho = rho_fn(rm);
    const double gm = 0.5 * (out.gravity_m_s2[i] + out.gravity_m_s2[i + 1]);
    out.pressure_Pa[i] = out.pressure_Pa[i + 1] + rho * gm * dr;
  }
  out.moif = I_sum / (M * radius_m * radius_m);
  return out;
}

// ============================================================================================
// Solid-Body Tidal Deformation (Kelvin-Love k2) & Eccentricity Tidal Heating (Peale et al. 1979)
// ============================================================================================

// Homogeneous elastic sphere Love number: k2 = (3/2) / (1 + 19*mu / (2*rho*g*R)).
inline double kelvin_love_k2(double rigidity_Pa, double mean_density_kg_m3,
                             double surface_gravity_m_s2, double radius_m) {
  detail::require(rigidity_Pa >= 0.0 && mean_density_kg_m3 > 0.0 &&
                  surface_gravity_m_s2 > 0.0 && radius_m > 0.0,
                  "non-negative rigidity and positive bulk parameters required");
  const double mu_tilde = (19.0 * rigidity_Pa) / (2.0 * mean_density_kg_m3 * surface_gravity_m_s2 * radius_m);
  return 1.5 / (1.0 + mu_tilde);
}

struct TidalHeatingResult {
  double mean_motion_rad_s = 0.0;
  double power_W           = 0.0;  // total tidal power dissipated (W)
  double surface_flux_W_m2 = 0.0;  // power / (4 pi R^2)
};

// Peale-Cassen-Reynolds (1979) synchronous-satellite eccentricity tidal dissipation:
//   E_dot = (21/2) * (k2 / Q) * G * M_host^2 * R^5 * n * e^2 / a^6,   n = sqrt(G * M_host / a^3).
inline TidalHeatingResult eccentricity_tidal_heating(double host_mass_kg,
                                                     double semi_major_axis_m,
                                                     double eccentricity,
                                                     double body_radius_m,
                                                     double love_k2,
                                                     double quality_factor_Q) {
  detail::require(host_mass_kg > 0.0 && semi_major_axis_m > 0.0 && eccentricity >= 0.0 &&
                  body_radius_m > 0.0 && love_k2 >= 0.0 && quality_factor_Q > 0.0,
                  "positive orbital/body parameters and non-negative e, k2 required");
  const double n = std::sqrt(kG * host_mass_kg / std::pow(semi_major_axis_m, 3));
  const double power = 10.5 * (love_k2 / quality_factor_Q) * kG * host_mass_kg * host_mass_kg *
                       std::pow(body_radius_m, 5) * n * eccentricity * eccentricity /
                       std::pow(semi_major_axis_m, 6);
  const double flux = power / (4.0 * kPi * body_radius_m * body_radius_m);
  return {n, power, flux};
}

}  // namespace planetary_science::interiors

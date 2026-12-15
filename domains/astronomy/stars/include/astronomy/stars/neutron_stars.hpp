// Neutron stars: their matter as Read, Lackey, Owen and Friedman's piecewise polytropes, and their structure by
// physis's equilibria (physis/gravitation/equilibrium.hpp) in general relativity.
//
// Read et al. (2009, Phys. Rev. D 79, 124032, §III) represent the cold matter of a neutron star by a fixed crust
// and a core of three polytropes:
//
// - the crust: four polytropes fitted to the SLy equation of state below nuclear density (their Table II),
//   K_i = 6.80110e-9, 1.06186e-6, 5.32697e1, 3.99874e-8 and Γ_i = 1.58425, 1.28733, 0.62223, 1.35692, with dividing
//   densities 2.44034e7, 3.78358e11 and 2.62780e12 g cm⁻³;
// - the core: Γ₁ from where the crust's last piece meets it to ρ₁ = 10^14.7 g cm⁻³, Γ₂ to ρ₂ = 10^15 g cm⁻³, and
//   Γ₃ above, the pressure p₁ at ρ₁ fixing K₁ = p₁ / ρ₁^{Γ₁}, and continuity the rest;
// - the energy density continuous, by their eqs. 6–7 (physis's PiecewisePolytrope).
//
// Their Table III gives the four parameters (log₁₀ p₁ with p₁ in dyn cm⁻², Γ₁, Γ₂, Γ₃) that best fit each of 34
// equations of state from the literature; `read2009` holds them as printed.
//
// Caveat. Table II's caption gives K_i "in cgs units for which the corresponding value of p is in units of
// dyne/cm²", but its numbers are K/c²: p/c² = K_i ρ^{Γ_i} in g cm⁻³, as the paper's footnote 1 (§III) says
// equations are to be read when c is restored. Read as dyn cm⁻², the crust's pressure at 2.4 × 10⁷ g cm⁻³ would be
// 3.4 × 10³ dyn cm⁻²; read as g cm⁻³ and multiplied by c² it is 3.1 × 10²⁴ dyn cm⁻², the degenerate electrons'
// pressure there, and the last piece meets SLy's core at 1.5 × 10¹⁴ g cm⁻³. p₁ in Table III is in dyn cm⁻².
//
// Masses are given in kg; the Sun's mass is the IAU 2015 nominal solar mass parameter GM_☉ = 1.3271244 × 10²⁰
// m³ s⁻² (Resolution B3) divided by CODATA 2018's G.

#pragma once

#include <array>
#include <cmath>
#include <stdexcept>
#include <string_view>
#include <vector>

#include <physis/gravitation/equilibrium.hpp>
#include <physis/thermodynamics/barotropes.hpp>

namespace astronomy::stars {

inline constexpr double nominal_solar_mass_parameter = 1.3271244e20;  // GM_☉, m³ s⁻² (IAU 2015 Resolution B3)
inline constexpr double solar_mass = nominal_solar_mass_parameter / physis::spacetime::gravitational_constant;  // kg

// A core of three polytropes, as Read et al. (2009) parametrise it.
struct PiecewiseFit {
  std::string_view name;
  double log10_p1 = 0;  // log₁₀ of the pressure at ρ₁ = 10^14.7 g cm⁻³, in dyn cm⁻²
  double gamma1 = 0, gamma2 = 0, gamma3 = 0;
};

// Read et al. (2009), Table III: the best fits to 34 equations of state.
inline constexpr std::array<PiecewiseFit, 34> read2009{{
    {"PAL6", 34.380, 2.227, 2.189, 2.159},   {"SLy", 34.384, 3.005, 2.988, 2.851},    {"AP1", 33.943, 2.442, 3.256, 2.908},
    {"AP2", 34.126, 2.643, 3.014, 2.945},    {"AP3", 34.392, 3.166, 3.573, 3.281},    {"AP4", 34.269, 2.830, 3.445, 3.348},
    {"FPS", 34.283, 2.985, 2.863, 2.600},    {"WFF1", 34.031, 2.519, 3.791, 3.660},   {"WFF2", 34.233, 2.888, 3.475, 3.517},
    {"WFF3", 34.283, 3.329, 2.952, 2.589},   {"BBB2", 34.331, 3.418, 2.835, 2.832},   {"BPAL12", 34.358, 2.209, 2.201, 2.176},
    {"ENG", 34.437, 3.514, 3.130, 3.168},    {"MPA1", 34.495, 3.446, 3.572, 2.887},   {"MS1", 34.858, 3.224, 3.033, 1.325},
    {"MS2", 34.605, 2.447, 2.184, 1.855},    {"MS1b", 34.855, 3.456, 3.011, 1.425},   {"PS", 34.671, 2.216, 1.640, 2.365},
    {"GS1", 34.504, 2.350, 1.267, 2.421},    {"GS2", 34.642, 2.519, 1.571, 2.314},    {"BGN1H1", 34.623, 3.258, 1.472, 2.464},
    {"GNH3", 34.648, 2.664, 2.194, 2.304},   {"H1", 34.564, 2.595, 1.845, 1.897},     {"H2", 34.617, 2.775, 1.855, 1.858},
    {"H3", 34.646, 2.787, 1.951, 1.901},     {"H4", 34.669, 2.909, 2.246, 2.144},     {"H5", 34.609, 2.793, 1.974, 1.915},
    {"H6", 34.593, 2.637, 2.121, 2.064},     {"H7", 34.559, 2.621, 2.048, 2.006},     {"PCL2", 34.507, 2.554, 1.880, 1.977},
    {"ALF1", 34.055, 2.013, 3.389, 2.033},   {"ALF2", 34.616, 4.070, 2.411, 1.890},   {"ALF3", 34.283, 2.883, 2.653, 1.952},
    {"ALF4", 34.314, 3.009, 3.438, 1.803},
}};

inline const PiecewiseFit& fit(std::string_view name) {
  for (const PiecewiseFit& f : read2009)
    if (f.name == name) return f;
  throw std::invalid_argument("astronomy::stars::fit: no such equation of state in Read et al. (2009), Table III");
}

namespace detail {
inline constexpr double c = physis::spacetime::speed_of_light;
// K of p/c² = K ρ^Γ in g cm⁻³ to K of P = K ρ^Γ in SI: P = c² · 10³ · K (ρ/10³)^Γ.
inline double crust_constant(double k_cgs_over_c2, double gamma) { return c * c * std::pow(1e3, 1 - gamma) * k_cgs_over_c2; }
}  // namespace detail

// The density (kg m⁻³) at which Read et al.'s core begins, where the crust's last piece meets it.
inline double crust_core_density(const PiecewiseFit& f) {
  const double k_crust = detail::crust_constant(3.99874e-8, 1.35692);
  const double rho1 = std::pow(10.0, 14.7) * 1e3, p1 = std::pow(10.0, f.log10_p1) * 0.1;  // kg m⁻³, Pa
  return physis::thermodynamics::join_density(k_crust, 1.35692, p1 / std::pow(rho1, f.gamma1), f.gamma1);
}

// The piecewise polytrope (SI) of a fit: SLy's crust (Table II) under its core.
inline physis::thermodynamics::PiecewisePolytrope equation_of_state(const PiecewiseFit& f) {
  using Piece = physis::thermodynamics::PiecewisePolytrope::Piece;
  const double rho1 = std::pow(10.0, 14.7) * 1e3, rho2 = 1e15 * 1e3, p1 = std::pow(10.0, f.log10_p1) * 0.1;
  const double k1 = p1 / std::pow(rho1, f.gamma1), k2 = p1 / std::pow(rho1, f.gamma2), k3 = k2 * std::pow(rho2, f.gamma2 - f.gamma3);
  const double join = crust_core_density(f);
  if (!(join > 2.62780e12 * 1e3 && join < rho1))
    throw std::domain_error("astronomy::stars::equation_of_state: the crust does not meet the core between 2.6e12 g/cm³ and ρ₁");
  return physis::thermodynamics::PiecewisePolytrope(std::vector<Piece>{
      {detail::crust_constant(6.80110e-9, 1.58425), 1.58425, 0},
      {detail::crust_constant(1.06186e-6, 1.28733), 1.28733, 2.44034e7 * 1e3},
      {detail::crust_constant(5.32697e1, 0.62223), 0.62223, 3.78358e11 * 1e3},
      {detail::crust_constant(3.99874e-8, 1.35692), 1.35692, 2.62780e12 * 1e3},
      {k1, f.gamma1, join},
      {k2, f.gamma2, rho1},
      {k3, f.gamma3, rho2},
  });
}

// The heaviest non-rotating star of an equation of state: the end of the stable branch, sought between central
// densities of 2 × 10¹⁴ and 10¹⁶ g cm⁻³ (inside the interval for every fit of Table III).
inline physis::gravitation::HeaviestStar heaviest(const physis::thermodynamics::PiecewisePolytrope& eos) {
  return physis::gravitation::maximum_mass(eos, physis::gravitation::Gravity::relativistic, eos.enthalpy_at_density(2e17), eos.enthalpy_at_density(1e19));
}

// The star of a given mass (kg) on the stable branch, below the heaviest's central enthalpy.
inline physis::gravitation::Star of_mass(const physis::thermodynamics::PiecewisePolytrope& eos, double mass, double heaviest_central_enthalpy) {
  return physis::gravitation::star_of_mass(eos, physis::gravitation::Gravity::relativistic, mass, eos.enthalpy_at_density(1e17), heaviest_central_enthalpy);
}

}  // namespace astronomy::stars

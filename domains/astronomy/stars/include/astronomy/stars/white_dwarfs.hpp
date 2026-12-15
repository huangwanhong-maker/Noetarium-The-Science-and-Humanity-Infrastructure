// White dwarfs: stars held up by the pressure of their degenerate electrons, after Chandrasekhar (1931, ApJ 74,
// 81; 1939, An Introduction to the Study of Stellar Structure, ch. XI).
//
// Their matter is physis's DegenerateMatter: ions at rest carrying μ_e atomic mass units per electron, and the
// electrons a completely degenerate ideal Fermi gas, at zero temperature and without Coulomb, lattice or other
// corrections (Shapiro and Teukolsky 1983, ch. 3; the corrections of Salpeter 1961 are not made). The star is
// physis's equilibrium of it, Newtonian as in Chandrasekhar or general relativistic.
//
// As the central Fermi parameter x_c grows, the Newtonian mass rises to Chandrasekhar's
//
//   M_Ch = 4π (K₃ / (πG))^{3/2} ω₃,   K₃ = (ħc/4) (3π²)^{1/3} / (μ_e m_u)^{4/3},                            (1)
//
// the mass of the n = 3 polytrope of the ultrarelativistic gas, ω₃ = −ξ₁²θ′(ξ₁) its Lane–Emden constant
// (Chandrasekhar 1939, ch. XI; Shapiro and Teukolsky 1983, ch. 3). In general relativity the mass
// instead reaches a maximum at a finite central density and falls beyond it (Shapiro and Teukolsky 1983, ch. 6).
//
// μ_e of a pure composition is its atomic mass over its atomic number; the atomic masses are AME2020's (Wang et
// al. 2021, Chinese Physics C 45, 030003), ¹²C being 12 u by definition.

#pragma once

#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string_view>

#include <astronomy/stars/neutron_stars.hpp>
#include <physis/gravitation/equilibrium.hpp>
#include <physis/gravitation/lane_emden.hpp>
#include <physis/thermodynamics/barotropes.hpp>

namespace astronomy::stars {

struct Composition {
  std::string_view name;
  double mu_e = 2;  // atomic mass units per electron
};

inline constexpr Composition helium{"helium-4", 4.002603254 / 2};
inline constexpr Composition carbon{"carbon-12", 12.0 / 6};
inline constexpr Composition oxygen{"oxygen-16", 15.994914620 / 8};
inline constexpr Composition iron{"iron-56", 55.934936326 / 26};

// Chandrasekhar's mass (1), kg.
inline double chandrasekhar_mass(const Composition& c) {
  const physis::thermodynamics::DegenerateMatter m(c.mu_e);
  const double k3 = m.ultrarelativistic_constant(), G = physis::spacetime::gravitational_constant;
  return 4 * std::numbers::pi * std::pow(k3 / (std::numbers::pi * G), 1.5) * physis::gravitation::lane_emden(3).omega1;
}

// The white dwarf of central Fermi parameter x_c.
inline physis::gravitation::Star white_dwarf(const Composition& c, double central_fermi_parameter, physis::gravitation::Gravity g) {
  if (!(central_fermi_parameter > 0)) throw std::invalid_argument("astronomy::stars::white_dwarf: a central Fermi parameter x_c > 0");
  const physis::thermodynamics::DegenerateMatter m(c.mu_e);
  return physis::gravitation::equilibrium(m, m.enthalpy_at_fermi_parameter(central_fermi_parameter), g);
}

// The white dwarf of a given mass (kg), with 10⁻³ ≤ x_c ≤ x_max (Newtonian: the mass rises without end below M_Ch;
// relativistic: take x_max at or below the heaviest star's).
inline physis::gravitation::Star white_dwarf_of_mass(const Composition& c, double mass, physis::gravitation::Gravity g, double x_max = 1e3) {
  const physis::thermodynamics::DegenerateMatter m(c.mu_e);
  return physis::gravitation::star_of_mass(m, g, mass, m.enthalpy_at_fermi_parameter(1e-3), m.enthalpy_at_fermi_parameter(x_max));
}

// The heaviest relativistic white dwarf, sought between x_c = 1 and 10⁴.
inline physis::gravitation::HeaviestStar heaviest_white_dwarf(const Composition& c) {
  const physis::thermodynamics::DegenerateMatter m(c.mu_e);
  return physis::gravitation::maximum_mass(m, physis::gravitation::Gravity::relativistic, m.enthalpy_at_fermi_parameter(1), m.enthalpy_at_fermi_parameter(1e4));
}

}  // namespace astronomy::stars

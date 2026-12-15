// Checks of white dwarfs (white_dwarfs.hpp).
//
// - Chandrasekhar's mass against its closed form M_Ch = (√(3π)/2) ω₃ (ħc/G)^{3/2} / (μ_e m_u)² (eq. 1 of the
//   header written out), ω₃ = 2.01823595096622840 by mpmath at 30 digits (physis's Lane–Emden fixture), to
//   10⁻¹⁰; its scaling as μ_e⁻² across the four compositions, to 10⁻¹⁴.
// - The light white dwarfs: as x_c → 0 the matter is the n = 3/2 polytrope of the non-relativistic gas, whose
//   stars keep M R³ fixed (M ∝ ρ_c^{1/2}, R ∝ ρ_c^{−1/6}). M R³ against that polytrope's, at x_c = 10⁻³, to
//   10⁻⁵ (the gas departs from it by (5/14) x²), and R ∝ M^{−1/3} between x_c = 10⁻³ and 2 × 10⁻³.
// - The mass rising and the radius falling with x_c from 10⁻³ to 10² (Newtonian), and the Newtonian mass below
//   M_Ch throughout.
// - In general relativity: the heaviest white dwarf of each composition found inside the interval sought, below
//   M_Ch and above 0.97 M_Ch; the mass falling beyond it; at fixed mass the relativistic star smaller than the
//   Newtonian. (The heaviest carbon white dwarf of an ideal degenerate gas is 0.9728 M_Ch, at ρ_c = 2.31 × 10¹⁰
//   g cm⁻³; reported, not checked against a published value.)
// - white_dwarf_of_mass finding the mass asked for, in both theories.
// - Refusals.

#include <astronomy/stars/white_dwarfs.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <numbers>
#include <stdexcept>

namespace as = astronomy::stars;
namespace pg = physis::gravitation;
namespace pt = physis::thermodynamics;

int main() {
  calx::verification::Suite s;
  const double G = physis::spacetime::gravitational_constant, c = physis::spacetime::speed_of_light;
  const double hbar = pt::reduced_planck, mu = pt::codata2018::atomic_mass_constant;
  const double omega3 = 2.01823595096622840;

  {
    double closed = 0, scaling = 0;
    for (const as::Composition& comp : {as::helium, as::carbon, as::oxygen, as::iron}) {
      const double m = std::sqrt(3 * std::numbers::pi) / 2 * omega3 * std::pow(hbar * c / G, 1.5) / std::pow(comp.mu_e * mu, 2);
      closed = std::max(closed, std::fabs(as::chandrasekhar_mass(comp) / m - 1));
      scaling = std::max(scaling, std::fabs(as::chandrasekhar_mass(comp) / as::chandrasekhar_mass(as::carbon) - std::pow(2 / comp.mu_e, 2)));
    }
    s.check("M_Ch = (√(3π)/2) ω₃ (ħc/G)^{3/2}/(μ_e m_u)² for the four compositions (relative)", closed, 1e-10);
    s.check("M_Ch ∝ μ_e⁻² across the compositions", scaling, 1e-14);
    s.check("M_Ch of carbon (μ_e = 2) is 1.4563 M_☉ with CODATA 2018 and the nominal solar mass", as::chandrasekhar_mass(as::carbon) / as::solar_mass - 1.4563, 5e-5);
  }

  {  // The light white dwarfs: the n = 3/2 polytrope.
    const pt::DegenerateMatter carbon(2.0);
    const pt::Polytrope nr = carbon.nonrelativistic_limit();
    const auto a = as::white_dwarf(as::carbon, 1e-3, pg::Gravity::newtonian), b = as::white_dwarf(as::carbon, 2e-3, pg::Gravity::newtonian);
    const auto poly = pg::polytropic_star(pg::lane_emden(1.5), nr.K, a.centre.rest_density, G);
    s.check("x_c = 10⁻³: M R³ is the n = 3/2 polytrope's (relative)", a.mass * std::pow(a.radius, 3) / (poly.mass * std::pow(poly.radius, 3)) - 1, 1e-5);
    s.check("x_c = 10⁻³ to 2 × 10⁻³: R ∝ M^{−1/3} (the exponent)", std::log(b.radius / a.radius) / std::log(b.mass / a.mass) + 1.0 / 3, 1e-5);
  }

  {  // The Newtonian sequence.
    bool rising = true, below = true;
    double m_prev = 0, r_prev = INFINITY;
    for (double lx = -3; lx <= 2.001; lx += 0.25) {
      const auto st = as::white_dwarf(as::carbon, std::pow(10.0, lx), pg::Gravity::newtonian);
      rising = rising && st.mass > m_prev && st.radius < r_prev;
      below = below && st.mass < as::chandrasekhar_mass(as::carbon);
      m_prev = st.mass, r_prev = st.radius;
    }
    s.require("Newtonian: the mass rises and the radius falls as x_c goes from 10⁻³ to 10²", rising);
    s.require("Newtonian: the mass stays below M_Ch", below);
  }

  {  // General relativity.
    bool interior = true, bounded = true;
    for (const as::Composition& comp : {as::helium, as::carbon, as::oxygen, as::iron}) {
      const auto top = as::heaviest_white_dwarf(comp);
      const double r = top.star.mass / as::chandrasekhar_mass(comp);
      interior = interior && top.interior;
      bounded = bounded && r > 0.97 && r < 1;
    }
    s.require("relativistic: each composition's heaviest white dwarf inside x_c = 1 to 10⁴", interior);
    s.require("relativistic: the heaviest white dwarf between 0.97 M_Ch and M_Ch", bounded);

    const pt::DegenerateMatter carbon(2.0);
    const auto top = as::heaviest_white_dwarf(as::carbon);
    const double x_top = carbon.fermi_parameter_at(top.star.centre.enthalpy);
    const auto beyond = as::white_dwarf(as::carbon, 3 * x_top, pg::Gravity::relativistic);
    s.require("relativistic: beyond the heaviest the mass falls", beyond.mass < top.star.mass);

    bool smaller = true;
    double hit = 0;
    for (double m : {0.6, 1.0, 1.3}) {
      const auto n = as::white_dwarf_of_mass(as::carbon, m * as::solar_mass, pg::Gravity::newtonian);
      const auto g = as::white_dwarf_of_mass(as::carbon, m * as::solar_mass, pg::Gravity::relativistic, x_top);
      smaller = smaller && g.radius < n.radius;
      hit = std::max({hit, std::fabs(n.mass / (m * as::solar_mass) - 1), std::fabs(g.mass / (m * as::solar_mass) - 1)});
    }
    s.check("white_dwarf_of_mass: 0.6, 1.0 and 1.3 M_☉ found in both theories (relative)", hit, 1e-9);
    s.require("at 0.6, 1.0 and 1.3 M_☉ the relativistic white dwarf is smaller than the Newtonian", smaller);
  }

  {  // Refusals.
    int refused = 0;
    try {
      (void)as::white_dwarf(as::carbon, 0, pg::Gravity::newtonian);
    } catch (const std::invalid_argument&) {
      refused++;
    }
    try {
      (void)as::white_dwarf_of_mass(as::carbon, 1.5 * as::solar_mass, pg::Gravity::newtonian);
    } catch (const std::exception&) {
      refused++;
    }
    s.require("x_c = 0 refused, and a Newtonian white dwarf above M_Ch", refused == 2);
  }
  return s.done();
}

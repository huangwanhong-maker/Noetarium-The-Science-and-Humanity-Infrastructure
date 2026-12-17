// What our universe is made of, as the microwave background measures it, and the expansion that follows
// (Planck Collaboration 2020, A&A 641, A6, hereafter P18; Fixsen 2009, ApJ 707, 916, for the temperature).
//
// The contents are given as the physical densities ω = Ω h², which fix the densities in kg/m³ without H₀:
//
//   ω_b baryons, ω_c cold dark matter, light at T₀ (ω_γ = 2.4728 × 10⁻⁵ at 2.7255 K),
//   three neutrinos at T_ν = (4/11)^{1/3} (N_eff/3)^{1/4} T₀, of which `massive` have the mass given and the rest
//   none: relics with the momenta of their decoupling, light's fellows early and matter late (physis's relic);
//   with these, ω_ν = (N_eff/3)^{3/4} Σm/94.1 eV once they are slow;
//   dark energy with w = w₀ + w_a (1 − a), filling what the rest and the curvature leave.
//
// The perturbations of cosmology's other headers are those of scalar, adiabatic initial conditions with the
// spectrum of the comoving curvature P(k) = A_s (k/k₀)^{n_s − 1}, k₀ = 0.05/Mpc.
//
// The four sets below are columns of P18 (Tables 1 and 2) with the one massive neutrino of 0.06 eV its base
// model takes, and WMAP's nine years alone (Hinshaw et al. 2013, ApJS 208, 19, Table 2).
//
// Units: those named; `universe` is in SI.
//
// Checks: tests/check_contents.cpp.

#pragma once

#include <cmath>
#include <memory>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <calx/approximation/spline.hpp>
#include <physis/gravitation/universe.hpp>
#include <physis/radiation/planck.hpp>
#include <physis/thermodynamics/quantum_gas.hpp>

namespace astronomy::cosmology {

using physis::gravitation::megaparsec;

struct Contents {
  double h = 0.6736;             // H₀/(100 km/s/Mpc)
  double baryons = 0.02237;      // ω_b
  double cold_matter = 0.1200;   // ω_c
  double temperature = 2.7255;   // of the microwave background today, K
  double neutrinos = 3.046;      // N_eff
  double neutrino_mass = 0.06;   // of each massive one, eV
  int massive = 1;               // how many of the three are massive
  double helium = 0.2454;        // the mass of helium over that of all baryons, Y_P
  double curvature = 0;          // Ω_k
  double w0 = -1, wa = 0;        // dark energy
  double amplitude = 2.0989e-9;  // A_s, at 0.05/Mpc
  double tilt = 0.9649;          // n_s
  double optical_depth = 0.0544; // to the scattering by the reionised gas
};

inline constexpr double pivot_wavenumber = 0.05;  // 1/Mpc

// P18, Table 2: TT, TE, EE + lowE + lensing.
inline Contents planck_2018() { return {}; }
// with the baryon acoustic oscillations
inline Contents planck_2018_bao() {
  Contents c;
  c.h = 0.6766; c.baryons = 0.02242; c.cold_matter = 0.11933; c.amplitude = std::exp(3.047) * 1e-10; c.tilt = 0.9665; c.optical_depth = 0.0561;
  return c;
}
// P18, Table 1: the best fit of the likelihood Plik, whose spectra Planck publishes.
inline Contents planck_2018_best_fit() {
  Contents c;
  c.h = 0.6732; c.baryons = 0.022383; c.cold_matter = 0.12011; c.amplitude = std::exp(3.0448) * 1e-10; c.tilt = 0.96605; c.optical_depth = 0.0543;
  return c;
}
// Hinshaw et al. 2013, Table 2, WMAP alone, with massless neutrinos as it took them (A_s there is at 0.002/Mpc).
inline Contents wmap_nine_years() {
  Contents c;
  c.h = 0.700; c.baryons = 0.02264; c.cold_matter = 0.1138; c.tilt = 0.972; c.optical_depth = 0.089; c.neutrinos = 3.04; c.massive = 0; c.neutrino_mass = 0;
  c.amplitude = 2.41e-9 * std::pow(0.05 / 0.002, 0.972 - 1);
  return c;
}

// ρ_c h⁻² today in kg/m³: 3 (100 km/s/Mpc)²/(8πG).
inline double critical_density_per_h2() {
  const double H = physis::gravitation::hubble_rate(100);
  return 3 * H * H / (8 * std::numbers::pi * physis::spacetime::gravitational_constant);
}

inline double neutrino_temperature(const Contents& c) { return c.temperature * std::cbrt(4.0 / 11) * std::pow(c.neutrinos / 3, 0.25); }

// ω of light.
inline double photon_density_parameter(const Contents& c) {
  const double c2 = physis::units::si::speed_of_light * physis::units::si::speed_of_light;
  return physis::radiation::radiation_energy_density(c.temperature) / c2 / critical_density_per_h2();
}
// ω of one kind of neutrino without mass.
inline double massless_neutrino_density_parameter(const Contents& c) {
  return photon_density_parameter(c) * 7.0 / 8 * std::pow(neutrino_temperature(c) / c.temperature, 4);
}
// m c²/(k T_ν) today.
inline double neutrino_mass_ratio(const Contents& c) {
  return c.neutrino_mass * physis::units::si::elementary_charge / (physis::units::si::boltzmann * neutrino_temperature(c));
}

// The energy and pressure of a relic fermion of y = m c²/(kT) over the energy of a massless one, as splines: what
// the expansion asks for at every step.
class RelicTable {
 public:
  RelicTable() {
    const int n = 600;
    std::vector<double> x(n + 1), e(n + 1), w(n + 1);
    const double zero = physis::thermodynamics::relic(physis::thermodynamics::Statistics::fermi, 0).energy;
    for (int i = 0; i <= n; i++) {
      x[i] = last * i / n;
      const auto r = physis::thermodynamics::relic(physis::thermodynamics::Statistics::fermi, std::sinh(x[i]), 1e-12);
      e[i] = std::log(r.energy / zero);
      w[i] = r.pressure / r.energy;
    }
    energy_ = calx::approximation::Spline(x, e);
    state_ = calx::approximation::Spline(x, w);
  }
  double energy(double y) const { return y > limit ? std::exp(energy_(last)) * y / limit : std::exp(energy_(std::asinh(y))); }
  double state(double y) const { const double x = std::asinh(y); return y > limit ? state_(last) * (limit / y) * (limit / y) : state_(x); }
  static const RelicTable& shared() { static const RelicTable t; return t; }

 private:
  static constexpr double last = 16;
  inline static const double limit = std::sinh(last);
  calx::approximation::Spline energy_, state_;
};

// ω today of the massive neutrinos together.
inline double massive_neutrino_density_parameter(const Contents& c) {
  return c.massive * massless_neutrino_density_parameter(c) * RelicTable::shared().energy(neutrino_mass_ratio(c));
}
inline bool heavy_neutrinos(const Contents& c) { return c.massive > 0 && c.neutrino_mass > 0 && c.neutrinos > 0; }
inline double matter_density_parameter(const Contents& c) { return c.baryons + c.cold_matter + (heavy_neutrinos(c) ? massive_neutrino_density_parameter(c) : 0); }

// The fluids of the universe, in this order.
enum class Fluid { baryons, cold_matter, light, neutrinos, massive_neutrinos, dark_energy };

inline physis::gravitation::Universe universe(const Contents& c) {
  if (!(c.h > 0) || !(c.baryons > 0) || !(c.cold_matter >= 0) || !(c.temperature > 0) || !(c.neutrinos >= 0) || c.massive < 0 || c.massive > 3 || !(c.neutrino_mass >= 0))
    throw std::invalid_argument("cosmology::universe: contents that are not a universe's");
  const bool heavy = heavy_neutrinos(c);
  const double h2 = c.h * c.h, y = heavy ? neutrino_mass_ratio(c) : 0;
  const int massless = heavy ? 3 - c.massive : 3;
  std::vector<physis::gravitation::CosmicFluid> f{
      physis::gravitation::matter(c.baryons / h2), physis::gravitation::matter(c.cold_matter / h2), physis::gravitation::radiation(photon_density_parameter(c) / h2),
      physis::gravitation::radiation(massless * massless_neutrino_density_parameter(c) / h2)};
  const RelicTable& t = RelicTable::shared();
  const double today = t.energy(y);
  f.push_back({.omega = heavy ? massive_neutrino_density_parameter(c) / h2 : 0,
               .ratio = [&t, y, today](double a) { return t.energy(y * a) / today / (a * a * a * a); },
               .state = [&t, y](double a) { return t.state(y * a); }});
  double rest = 1 - c.curvature;
  for (const auto& i : f) rest -= i.omega;
  f.push_back({.omega = rest, .w0 = c.w0, .wa = c.wa});
  return physis::gravitation::Universe(physis::gravitation::hubble_rate(100 * c.h), std::move(f));
}

// The redshift at which light with the three neutrinos, still light then, weighed as much as the baryons and the
// cold matter.
inline double equality_redshift(const Contents& c) {
  const double light = photon_density_parameter(c) + 3 * massless_neutrino_density_parameter(c);
  return (c.baryons + c.cold_matter) / light - 1;
}

// The primordial spectrum of the comoving curvature, k in 1/Mpc.
inline double primordial(const Contents& c, double k) { return c.amplitude * std::pow(k / pivot_wavenumber, c.tilt - 1); }

}  // namespace astronomy::cosmology

// Neutral hydrogen at 21 cm. Local statistical equilibrium and finite
// optical-depth transfer through a homogeneous expanding patch.
// See hydrogen21.md for assumptions and numerical comparisons.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/cosmology/recombination.hpp>
#include <calx/approximation/spline.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/solvers/roots.hpp>

namespace astronomy::cosmology {

inline constexpr double frequency21_hz = 1420.40575177e6;
inline constexpr double spontaneous21 = 2.869e-15;  // A10, s^-1
inline constexpr double splitting21 = physis::units::si::planck * frequency21_hz / physis::units::si::boltzmann;

struct CollisionRates21 {
  double atom, electron, proton;  // downward spin-exchange coefficients in m³/s
};

namespace hydrogen_detail {
inline auto rate_table(std::vector<double> t, std::vector<double> values) {
  for (double& x : t) x = std::log(x);
  for (double& x : values) x = std::log(x);
  return calx::approximation::Spline(std::move(t),std::move(values));
}
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
}  // namespace hydrogen_detail

// Tabulated physical data. Zygelman (2005), Table 2, and higher
// temperatures from Allison & Dalgarno with the recommended 4/3 factor.
// Electron and proton rates from Furlanetto & Furlanetto (2007), Tables 1.
inline CollisionRates21 collision_rates21(double kelvin) {
  if (!(kelvin >= 1 && kelvin <= 10000)) throw std::out_of_range("21 cm: collision rates require 1 to 10000 K");
  using hydrogen_detail::rate_table;
  // Rates in 10^-9 cm³/s.
  static const auto atom = rate_table(
      {1,2,4,6,8,10,15,20,25,30,40,50,60,70,80,90,100,200,300,500,700,1000,2000,3000,5000,7000,10000},
      {.000138,.000143,.000271,.000660,.00147,.00288,.00910,.0178,.0273,.0367,.0538,.0686,
       .0814,.0925,.102,.111,.119,.175,.209,.256,.291,.331,.427,.497,.603,.687,.787});
  static const std::vector<double> t{1,2,5,10,20,50,100,200,500,1000,2000,3000,5000,7000,10000};
  static const auto electron = rate_table(t, {.239,.337,.530,.746,1.05,1.63,2.26,3.11,4.59,5.92,7.15,7.71,8.17,8.32,8.37});
  static const auto proton = rate_table(t, {.4028,.4517,.4301,.3699,.3172,.3047,.3379,.4043,.5471,.7051,.9167,1.070,1.301,1.480,1.695});
  const double x = std::log(kelvin);
  return {1e-15*std::exp(atom(x)), 1e-15*std::exp(electron(x)), 1e-15*std::exp(proton(x))};
}

struct Gas21 {
  // Defaults describe pre-stellar gas with neutral helium. The optional
  // fields replace the corresponding background values, all in the gas frame.
  std::optional<double> gas_temperature;
  std::optional<double> neutral_fraction;
  std::optional<double> electron_fraction;     // n_e/n_H
  std::optional<double> radiation_temperature; // blackbody temperature at the line
  std::optional<double> color_temperature;     // Ly-alpha, defaults to gas temperature
  double lyman_scattering = 0;                 // effective Ly-alpha scatterings per atom per second
  double overdensity = 0;                      // n_H / mean n_H - 1
  double velocity_gradient = 0;                // proper peculiar line-of-sight gradient divided by H
};

struct Line21 {
  double frequency_mhz;
  double gas_temperature, radiation_temperature, spin_temperature;  // K
  double neutral_density, collision_rate;                          // m^-3, s^-1
  double collisional_coupling, lyman_coupling, escape_probability;
  double optical_depth, brightness_mk;  // line of sight, observer-frame differential brightness
};

inline Line21 hydrogen21(const Recombination& history, double z, const Gas21& gas = {}) {
  using hydrogen_detail::positive;
  if (!(z >= 0 && z <= 500 && positive(1 + gas.overdensity) && positive(1 + gas.velocity_gradient) &&
        gas.lyman_scattering >= 0 && std::isfinite(gas.lyman_scattering)))
    throw std::invalid_argument("21 cm: invalid redshift, density, velocity gradient or scattering rate");
  const double u = 1 + z;
  const double tk = gas.gas_temperature.value_or(history.gas_temperature(z));
  const double tr = gas.radiation_temperature.value_or(history.contents().temperature*u);
  const double ta = gas.color_temperature.value_or(tk);
  const double neutral = gas.neutral_fraction.value_or(1 - history.recombined(z));
  const double protons = 1 - neutral, electrons = gas.electron_fraction.value_or(protons);
  if (!(positive(tk) && positive(tr) && positive(ta) && neutral >= 0 && neutral <= 1 &&
        electrons >= 0 && electrons >= protons-1e-12 && electrons <= protons + 2*history.helium_fraction()+1e-12))
    throw std::invalid_argument("21 cm: inconsistent temperatures or hydrogen and electron fractions");

  const double n = history.hydrogen_today()*u*u*u*(1 + gas.overdensity);
  const auto k = collision_rates21(tk);
  const double collisions = n*(neutral*k.atom + electrons*k.electron + protons*k.proton);
  const double pumping = (4./27)*gas.lyman_scattering;
  constexpr double wavelength = physis::units::si::speed_of_light / frequency21_hz;
  constexpr double cross = 3*spontaneous21*wavelength*wavelength*wavelength / (8*std::numbers::pi);
  const double opacity = cross*n*neutral/history.expansion().hubble(1/u);

  // Let y = 1 - exp(-T*/Ts). The singlet and triplet populations
  // have ratio 1 : 3(1-y). The CMB de-excitation rate includes
  // stimulated emission and the mean Sobolev escape probability.
  const auto gap = [](double t) { return -std::expm1(-splitting21/t); };
  const double yr = gap(tr), yk = gap(tk), ya = gap(ta);
  if (!(positive(yr) && positive(ya) && std::isfinite(opacity) && std::isfinite(collisions)))
    throw std::domain_error("21 cm: nonfinite optical depth or transition rates");
  const auto depth = [=](double y) { return opacity*y/(4-3*y); };
  const auto escape = [](double tau) { return tau == 0 ? 1. : -std::expm1(-tau)/tau; };
  const auto balance = [&](double y) {
    const double radiative = spontaneous21 * escape(depth(y)) / yr;
    return radiative*(y-yr) + collisions*(y-yk) + pumping*(y-ya);
  };
  const auto root = calx::solvers::brent(balance, 0., 1., 1e-19);
  const double y = root.x;
  if (!(root.converged && y > 0 && y < 1)) throw std::domain_error("21 cm: unresolved spin populations");
  const double ts = -splitting21 / std::log1p(-y);
  // Directional shear affects the emerging ray only. Isotropic line
  // trapping above uses the background expansion.
  const double tau = depth(y)/(1 + gas.velocity_gradient);
  const double contrast = splitting21 * (yr-y)/(yr*y);  // J(Ts)-J(Tr) in K
  const double brightness = 1000 * contrast * (-std::expm1(-tau)) / u;
  const double coupling = (splitting21/tr)/spontaneous21;
  if (!(std::isfinite(tau) && std::isfinite(brightness) && std::isfinite(ts) && std::isfinite(coupling*(collisions+pumping))))
    throw std::domain_error("21 cm: nonfinite line prediction");
  return {frequency21_hz/(1e6*u), tk, tr, ts, n*neutral, collisions, coupling*collisions,
          coupling*pumping, escape(depth(y)), tau, brightness};
}

// Average over a rectangular band in observed frequency, in mK.
// The optional history supplies a local gas model at each redshift.
inline double channel21(const Recombination& history, double lower_mhz, double upper_mhz,
                        const std::function<Gas21(double)>& patch = {}, std::size_t order = 16) {
  constexpr double rest = frequency21_hz/1e6;
  if (!(lower_mhz >= rest/501 && upper_mhz <= rest && lower_mhz < upper_mhz && order > 0))
    throw std::invalid_argument("21 cm: invalid observing band or quadrature order");
  const auto rule = calx::quadrature::gauss_legendre(order);
  return rule.on(lower_mhz, upper_mhz, [&](double mhz) {
    const double z = rest/mhz-1;
    return hydrogen21(history, z, patch ? patch(z) : Gas21{}).brightness_mk;
  }) / (upper_mhz-lower_mhz);
}

struct Response21 {
  double density, velocity;  // mK per unit density contrast and convergent velocity gradient
};

// Coherent, linear perturbations with fixed ionization and radiation fields.
// d ln Tgas / d delta is supplied by the caller (0 is isothermal).
inline Response21 response21(const Recombination& history, double z, const Gas21& gas = {},
                             double temperature_response = 0, double step = 1e-4) {
  if (gas.overdensity != 0 || gas.velocity_gradient != 0 || !std::isfinite(temperature_response) ||
      !(step > 0 && step < 1)) throw std::invalid_argument("21 cm: expected a homogeneous background and valid perturbations");
  const auto base = hydrogen21(history, z, gas);
  auto perturb = [&](double delta) {
    auto patch = gas;
    patch.overdensity = delta;
    patch.gas_temperature = base.gas_temperature*std::pow(1 + delta, temperature_response);
    return hydrogen21(history, z, patch).brightness_mk;
  };
  const double tau = base.optical_depth;
  const double velocity = tau == 0 || tau > 700 ? 0. : base.brightness_mk * (tau/std::expm1(tau));
  return {(perturb(step) - perturb(-step))/(2*step), velocity};
}

struct Power21 {
  double monopole, quadrupole, hexadecapole;  // mK² Mpc³

  double at(double mu) const {
    if (!(std::abs(mu) <= 1)) throw std::invalid_argument("21 cm: invalid line-of-sight cosine");
    const double x = mu*mu;
    return monopole + quadrupole*(3*x-1)/2 + hexadecapole*(35*x*x-30*x+3)/8;
  }

  double variance_per_log(double k) const {
    if (!hydrogen_detail::positive(k)) throw std::invalid_argument("21 cm: expected positive k in inverse Mpc");
    return k*k*k*monopole/(2*std::numbers::pi*std::numbers::pi);
  }
};

// Input P_m(k,z) in Mpc³ (e.g. from MatterPower). Both baryon and matter
// fluctuations trace the same growing mode with f = d ln D / d ln a.
inline Power21 power21(Response21 response, double matter_power, double growth_rate) {
  if (!(matter_power >= 0 && std::isfinite(matter_power) && std::isfinite(response.density) &&
        std::isfinite(response.velocity) && std::isfinite(growth_rate)))
    throw std::invalid_argument("21 cm: invalid matter spectrum, response or growth rate");
  const double d = response.density, v = response.velocity*growth_rate;
  return {matter_power*(d*d + 2*d*v/3 + v*v/5),
          matter_power*(4*d*v/3 + 4*v*v/7), matter_power*(8*v*v/35)};
}

}  // namespace astronomy::cosmology

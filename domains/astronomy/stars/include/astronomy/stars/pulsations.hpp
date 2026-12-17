// Linear radial adiabatic modes and high-order acoustic and buoyancy spacings in a
// nonrotating Newtonian star. See stars/pulsations.md for the equations and limits.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

#include <astronomy/stars/evolution.hpp>
#include <calx/quadrature/gauss.hpp>

namespace astronomy::stars {

struct PulsationPoint {
  double radius, mass, density, pressure, gamma1;  // m, kg enclosed, kg/m³, Pa, dimensionless
};

// The evolution grid begins at finite mass. Continue its first shell to r=0 as a
// constant-density core and integrate hydrostatic balance across that core.
inline std::vector<PulsationPoint> pulsation_profile(const Star& star) {
  std::vector<PulsationPoint> profile;
  profile.reserve(star.points().size() + 1);
  for (const auto& p : star.points()) {
    const double r = std::exp(p.lnr), rho = std::exp(p.lnrho);
    if (profile.empty()) {
      const double pc = p.P + 0.5 * physis::spacetime::gravitational_constant * p.m * rho / r;
      profile.push_back({0, 0, rho, pc, p.gamma1});
    }
    profile.push_back({r, p.m, rho, p.P, p.gamma1});
  }
  return profile;
}

namespace detail {
inline void check_pulsation_profile(std::span<const PulsationPoint> p) {
  if (p.size() < 3 || p.front().radius != 0 || p.front().mass != 0 || !(p.back().mass > 0))
    throw std::invalid_argument("pulsations: centre and at least two shells required");
  for (std::size_t i = 0; i < p.size(); ++i) {
    const auto& a = p[i];
    const bool surface = i + 1 == p.size();
    if (!(std::isfinite(a.radius) && std::isfinite(a.mass) && std::isfinite(a.density) &&
          std::isfinite(a.pressure) && std::isfinite(a.gamma1) && a.gamma1 > 0 &&
          ((a.density > 0 && a.pressure > 0) || (surface && a.density >= 0 && a.pressure == 0))))
      throw std::invalid_argument("pulsations: invalid matter profile");
    if (i && !(a.radius > p[i-1].radius && a.mass > 0 && a.mass >= p[i-1].mass && a.pressure <= p[i-1].pressure))
      throw std::invalid_argument("pulsations: unordered radial profile");
  }
}
}  // namespace detail

struct RadialMode {
  double omega_squared;  // s^-2, signed
  std::optional<double> frequency_hz() const {
    if (omega_squared < 0) return std::nullopt;
    return std::sqrt(omega_squared) / (2 * std::numbers::pi);
  }
  double growth_rate() const { return omega_squared < 0 ? std::sqrt(-omega_squared) : 0; }
};

// Solve for y = delta r/r. The self-adjoint equation is
//   -(Gamma1 P r^4 y')' - r^3 [(3 Gamma1 - 4)P]' y = omega² rho r^4 y.
// Continuous linear elements give a symmetric tridiagonal pair K, M. Retain the
// consistent mass matrix. Inertia of K - lambda M counts eigenvalues below lambda.
inline std::vector<RadialMode> radial_modes(std::span<const PulsationPoint> p, std::size_t count = 1) {
  detail::check_pulsation_profile(p);
  const std::size_t n = p.size() - 1;
  if (count == 0 || count > n) throw std::invalid_argument("pulsations: invalid mode count");

  // Units of R, central density and the gravitational frequency squared GM/R³.
  const long double R = p.back().radius, rho = p.front().density;
  const long double dyn = physis::spacetime::gravitational_constant * p.back().mass / R / R / R;
  const long double P = rho * dyn * R * R;
  if (!(P > 0 && std::isfinite(P))) throw std::domain_error("pulsations: invalid pressure scale");
  struct Entry { long double k = 0, m = 0; };
  std::vector<Entry> diag(n), off(n - 1);
  static const auto rule = calx::quadrature::gauss_legendre(4);
  for (std::size_t i = 0; i < n; ++i) {
    const auto& a = p[i];
    const auto& b = p[i+1];
    const long double h = (b.radius - a.radius) / R;
    const long double derivative = ((3 * b.gamma1 - 4) * b.pressure - (3 * a.gamma1 - 4) * a.pressure) / (h * P);
    for (std::size_t j = 0; j < rule.x.size(); ++j) {
      const long double t = (1 + rule.x[j]) / 2, u = 1 - t, x = a.radius / R + t * h;
      const long double w = rule.w[j] * h / 2 * x * x * x;
      const long double gradient = w * x * (u * a.gamma1 * a.pressure + t * b.gamma1 * b.pressure) / (P * h * h);
      const long double inertia = w * x * (u * a.density + t * b.density) / rho;
      auto add = [&](Entry& e, long double shape, long double slope) {
        e.k += slope * gradient - w * derivative * shape;
        e.m += inertia * shape;
      };
      if (i == 0) add(diag[0], 1, 0);  // regular centre, y_0 = y_1
      else {
        add(diag[i-1], u * u, 1);
        add(diag[i], t * t, 1);
        add(off[i-1], u * t, -1);
      }
    }
  }
  // Free surface: Lagrangian pressure perturbation -Gamma1 P(3 y + R y') = 0.
  diag.back().k += 3 * p.back().gamma1 * p.back().pressure / P;
  auto below = [&](long double lambda) {
    std::size_t negatives = 0;
    long double previous = 0;
    for (std::size_t i = 0; i < n; ++i) {
      long double pivot = diag[i].k - lambda * diag[i].m;
      if (i) {
        const long double coupling = off[i-1].k - lambda * off[i-1].m;
        pivot -= coupling * coupling / previous;
      }
      if (!std::isfinite(pivot)) throw std::runtime_error("pulsations: ill-conditioned profile");
      if (pivot == 0) pivot = -std::sqrt(std::numeric_limits<long double>::min());
      negatives += pivot < 0;
      previous = pivot;
    }
    return negatives;
  };
  long double low = -1, high = 1;
  while (below(low) > 0) low *= 2;
  while (below(high) < count) high *= 2;
  std::vector<RadialMode> modes;
  for (std::size_t k = 0; k < count; ++k) {
    long double a = low, b = high;
    for (int iteration = 0; iteration < 100; ++iteration) {
      const long double mid = (a + b) / 2;
      if (mid == a || mid == b) break;
      if (below(mid) <= k) a = mid;
      else b = mid;
    }
    modes.push_back({static_cast<double>(dyn * (a + b) / 2)});
  }
  return modes;
}

struct BuoyancyLayer {
  double inner, outer;
  std::optional<double> n_squared;  // signed Brunt-Väisälä frequency squared, s^-2
};

struct SeismicScales {
  double acoustic_radius = 0;  // seconds
  std::vector<BuoyancyLayer> layers;
  double large_separation_hz() const { return 0.5 / acoustic_radius; }

  // High-order g-mode spacing in seconds. Select a single cavity when several
  // are present. By default integrate over all resolved stably stratified layers.
  std::optional<double> gravity_period_spacing(unsigned degree, double inner = 0,
                                               double outer = std::numeric_limits<double>::infinity()) const {
    if (degree == 0 || !(inner >= 0 && outer > inner))
      throw std::invalid_argument("pulsations: positive angular degree and ordered cavity boundaries required");
    double integral = 0;
    for (const auto& layer : layers) {
      const double dr = std::min(outer, layer.outer) - std::max(inner, layer.inner);
      if (dr > 0 && layer.n_squared && *layer.n_squared > 0)
        integral += std::sqrt(*layer.n_squared) * dr / (0.5 * (layer.inner + layer.outer));
    }
    if (integral == 0) return std::nullopt;
    return 2 * std::numbers::pi * std::numbers::pi / (std::sqrt(degree * (degree + 1.0)) * integral);
  }
};

inline SeismicScales seismic_scales(std::span<const PulsationPoint> p) {
  detail::check_pulsation_profile(p);
  constexpr double G = physis::spacetime::gravitational_constant;
  const auto speed = [](const PulsationPoint& a) {
    return a.pressure == 0 ? 0.0 : std::sqrt(a.gamma1 * a.pressure / a.density);
  };
  const auto gravity_over_radius = [](const PulsationPoint& a) {
    return a.radius == 0 ? 4 * std::numbers::pi * G * a.density / 3 : G * a.mass / a.radius / a.radius / a.radius;
  };
  SeismicScales result;
  for (std::size_t i = 1; i < p.size(); ++i) {
    const auto& a = p[i-1];
    const auto& b = p[i];
    const double dr = b.radius - a.radius;
    // Integrate 1/c exactly for c² linear in each layer, including c(R)=0.
    result.acoustic_radius += 2 * dr / (speed(a) + speed(b));
    BuoyancyLayer layer{a.radius, b.radius, std::nullopt};
    if (b.pressure > 0) {
      const double g = (a.radius + b.radius) * (gravity_over_radius(a) + gravity_over_radius(b)) / 4;
      const double pressure = 2 * std::log(b.pressure / a.pressure) / (a.gamma1 + b.gamma1);
      const double density = std::log(b.density / a.density);
      // Rounding in the two ratios can otherwise create a spurious g-mode cavity
      // in exactly isentropic matter, even if both logarithms are very small.
      const double tol = 16 * std::numeric_limits<double>::epsilon() * std::max({1.0, std::abs(pressure), std::abs(density)});
      layer.n_squared = std::abs(pressure - density) <= tol ? 0 : g * (pressure - density) / dr;
    }
    result.layers.push_back(layer);
  }
  return result;
}

}  // namespace astronomy::stars

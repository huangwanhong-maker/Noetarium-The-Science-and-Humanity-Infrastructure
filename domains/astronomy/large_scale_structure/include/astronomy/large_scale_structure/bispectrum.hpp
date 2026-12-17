// Tree-level connected galaxy bispectrum in the plane-parallel approximation.
// Scoccimarro, Couchman & Frieman (1999), Byun & Krause (2022). Cartesian wavevectors
// in 1/Mpc with the line of sight along z. No shot noise or primordial bispectrum.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>

#include <astronomy/large_scale_structure/redshift_space.hpp>
#include <calx/quadrature/gauss.hpp>

namespace astronomy::large_scale_structure {

struct BispectrumModel {
  double bias = 1, growth = 0;        // b₁, f
  double quadratic = 0, tidal = 0;    // coefficients of δ²/2 and sᵢⱼsᵢⱼ respectively
  Dilation geometry{};
};

// Two sides fix the closing wavevector. Transform every vector to the true frame
// before computing its length, direction, linear power and coupling to the other legs.
template <class Power>
double tree_bispectrum(const Power& linear, std::array<double, 3> first, std::array<double, 3> second,
                       const BispectrumModel& model = {}) {
  const auto [qt, qr] = model.geometry;
  if (!(qt > 0 && qr > 0 && std::isfinite(qt) && std::isfinite(qr) && std::isfinite(model.bias)
        && std::isfinite(model.growth) && std::isfinite(model.quadratic) && std::isfinite(model.tidal)))
    throw std::invalid_argument("invalid bispectrum parameters");
  const double f = model.growth;
  struct Leg { double k, x, y, mu, z1, power; };
  const auto leg = [&](double x, double y, double z) {
    x /= qt;
    y /= qt;
    z /= qr;
    const double k = std::hypot(x, y, z);
    if (!(k > 0 && std::isfinite(k))) throw std::invalid_argument("each triangle side must be finite and nonzero");
    const double mu = z / k, power = linear(k);
    if (!(power >= 0 && std::isfinite(power))) throw std::domain_error("invalid linear power");
    return Leg{k, x / k, y / k, mu, model.bias + f * mu * mu, power};
  };
  const auto a = leg(first[0], first[1], first[2]), b = leg(second[0], second[1], second[2]);
  const auto c = leg(-first[0] - second[0], -first[1] - second[1], -first[2] - second[2]);
  const auto term = [&](const Leg& u, const Leg& v, const Leg& w) {
    const double cosine = u.x * v.x + u.y * v.y + u.mu * v.mu;
    const double t = cosine * cosine, advection = 0.5 * cosine * (u.k / v.k + v.k / u.k);
    const double density = (5 + 2 * t) / 7 + advection, velocity = (3 + 4 * t) / 7 + advection;
    // The pair sum is −w, so its radial component enters the displacement term with a minus sign.
    const double z2 = model.bias * density + f * w.mu * w.mu * velocity
                    - 0.5 * f * w.k * w.mu * (u.mu * v.z1 / u.k + v.mu * u.z1 / v.k)
                    + model.quadratic / 2 + model.tidal * (t - 1.0 / 3);
    return 2 * z2 * u.z1 * v.z1 * u.power * v.power;
  };
  const double volume = qt * qt * qr;
  const double result = (term(a, b, c) + term(b, c, a) + term(c, a, b)) / (volume * volume);
  if (!std::isfinite(result)) throw std::domain_error("nonfinite bispectrum");
  return result;
}

// Average over μ of k₁ and the azimuth of k₂ around k₁. Without anisotropic
// dilation the integrand contains at most eight powers of the line-of-sight cosines.
template <class Power>
double bispectrum_monopole(const Power& linear, double k1, double k2, double k3, const BispectrumModel& model = {},
                           std::size_t order = 12) {
  // Form the angle between the two shorter sides. This avoids subtracting two
  // nearly opposite long vectors to recover a short third side in squeezed triangles.
  std::array sides{k1, k2, k3};
  for (double k : sides) if (!(k > 0 && std::isfinite(k))) throw std::invalid_argument("invalid bispectrum triangle side");
  std::sort(sides.begin(), sides.end());
  k1 = sides[1];
  k2 = sides[0];
  k3 = sides[2];
  if (!(std::isfinite(k1 + k2 + k3) && k3 <= k1 + k2 && order >= 5))
    throw std::invalid_argument("expected three sides of a triangle and angular order at least 5");
  const double cosine = std::clamp(((k3 - k1) / k2 * ((k3 + k1) / k1) - k2 / k1) / 2, -1., 1.);
  const double sine = std::sqrt((1 - cosine) * (1 + cosine));
  const auto rule = calx::quadrature::gauss_legendre(order);
  return 0.5 * rule([&](double mu) {
    const double t = std::sqrt((1 - mu) * (1 + mu));
    double total = 0;
    for (std::size_t i = 0; i < 2 * order; ++i) {
      const double phi = std::numbers::pi * i / order, u = sine * std::cos(phi);
      total += tree_bispectrum(linear, {k1 * t, 0, k1 * mu},
                               {k2 * (cosine * t + u * mu), k2 * sine * std::sin(phi), k2 * (cosine * mu - u * t)}, model);
    }
    return total / (2 * order);
  });
}

}  // namespace astronomy::large_scale_structure

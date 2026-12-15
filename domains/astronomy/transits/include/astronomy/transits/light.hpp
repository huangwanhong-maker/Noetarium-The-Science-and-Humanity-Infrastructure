// The light of a star with a planet before it.
//
// The star's disc has the brightness I(μ)/I(1), μ = √(1 − r²) at r stellar radii from its centre, less toward
// the limb, where one looks along the surface into higher and cooler layers. The quadratic law is
//   I(μ)/I(1) = 1 − u₁(1 − μ) − u₂(1 − μ)²
// (Kopal 1950, Harvard Coll. Obs. Circ. 454, 1), physical (positive everywhere, never brighter toward the
// limb) when u₁ ≥ 0, u₁ + 2u₂ ≥ 0 and u₁ + u₂ ≤ 1 (Kipping 2013, MNRAS 435, 2152, eq. 8).
//
// The light lost. A dark disc of radius k whose centre stands z from the star's covers, of the circle of
// radius r, the arc of half-angle
//   κ(r) = π for r ≤ k − z;  acos((z² + r² − k²)/(2 z r)) for |z − k| < r < z + k;  0 otherwise,
// so the flux, the star's alone being 1, is
//   F(z) = 1 − ∫₀¹ I(√(1 − r²)) 2 κ(r) r dr / ∫₀¹ I(√(1 − r²)) 2π r dr,
// the closed form of which, for this law, is Mandel and Agol's (2002, ApJ 580, L171) in elliptic integrals.
// Here the integral itself is computed, for any law I: over r = m − h cos θ, which turns the square-root ends
// of κ and of μ at the limb into smooth ones, by Gauss and Kronrod's fifteen points on four panels. Its error
// is below 10⁻⁹ of the star's light for k between 0.005 and 0.3 (the checks, against 30-digit quadrature).
//
// An exposure lasts: Kepler's long cadence adds 29.4 minutes of light, in which a short transit's walls are
// smeared (Kipping 2010, MNRAS 408, 1758). flux() averages over the exposure by the midpoints of `samples`
// equal parts.

#pragma once

#include <astronomy/transits/geometry.hpp>

#include <calx/quadrature/gauss_kronrod.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <numbers>
#include <stdexcept>

namespace astronomy::transits {

struct QuadraticLimb {
  double u1 = 0, u2 = 0;
  double operator()(double mu) const { return 1 - (1 - mu) * (u1 + u2 * (1 - mu)); }
  // ∫₀¹ I 2π r dr = π (1 − u₁/3 − u₂/6).
  double total() const { return std::numbers::pi * (1 - u1 / 3 - u2 / 6); }
  bool physical() const { return u1 >= 0 && u1 + 2 * u2 >= 0 && u1 + u2 <= 1; }
};
// About the Sun's in Kepler's band (Claret and Bloemen 2011, A&A 529, A75, for 5750 K, log g 4.5, solar
// metals), rounded: a presumption wherever the star's own are not given.
inline constexpr QuadraticLimb SUNLIKE{0.40, 0.26};

// The fraction of the star's light that a dark disc of radius k at distance z takes away, for a limb law with
// operator()(μ) and total().
template <class Limb>
double light_lost(double z, double k, const Limb& limb) {
  if (!(k > 0) || !(z >= 0)) throw std::invalid_argument("astronomy::transits::light_lost: k > 0 and z ≥ 0");
  if (z >= 1 + k) return 0;
  const auto part = [&](double lo, double hi, auto&& f) {
    if (!(hi > lo)) return 0.0;
    const double m = 0.5 * (lo + hi), h = 0.5 * (hi - lo);
    double sum = 0;
    for (int p = 0; p < 4; p++)
      sum += calx::quadrature::gauss_kronrod_15([&](double a) { const double r = m - h * std::cos(a); return f(r) * h * std::sin(a); }, p * std::numbers::pi / 4, (p + 1) * std::numbers::pi / 4)[0];
    return sum;
  };
  const auto bright = [&](double r) { return limb(std::sqrt(std::max(0.0, 1 - r * r))) * 2 * r; };
  double lost = part(0.0, std::min(1.0, k - z), [&](double r) { return bright(r) * std::numbers::pi; });
  lost += part(std::fabs(z - k), std::min(1.0, z + k), [&](double r) { return bright(r) * std::acos(std::clamp((z * z + r * r - k * k) / (2 * z * r), -1.0, 1.0)); });
  return lost / limb.total();
}

// The star's light at time t (days), 1 outside transit, averaged over an exposure of so many days about t.
template <class Limb>
double flux(const Transit& p, double t, const Limb& limb, double exposure = 0, int samples = 7) {
  if (samples < 1) throw std::invalid_argument("astronomy::transits::flux: one sample or more");
  const int n = exposure > 0 ? samples : 1;
  double sum = 0;
  for (int i = 0; i < n; i++) {
    const double z = separation(p, t + exposure * ((i + 0.5) / n - 0.5));
    sum += z < 1 + p.ratio ? 1 - light_lost(z, p.ratio, limb) : 1;
  }
  return sum / n;
}

}  // namespace astronomy::transits

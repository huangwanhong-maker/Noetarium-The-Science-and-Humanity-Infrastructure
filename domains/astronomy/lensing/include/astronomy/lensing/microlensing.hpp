// A star brightened for some weeks by another that passes before it, and by a planet of that other for some hours (Paczyński 1986, ApJ 304, 1; Mao and
// Paczyński 1991, ApJ 374, L37; Gaudi 2012, ARA&A 50, 411).
//
// The lens, moving past the source by μ on the sky, comes within u₀ Einstein angles of it at t₀ and crosses one in t_E = θ_E/μ:
//
//   u(t)² = u₀² + ((t − t₀)/t_E)²,  F(t) = F_s A(u) + F_b,                                                       (1)
//
// F_b the light of whatever else stands there. A companion of the mass ratio q at s Einstein angles adds the caustics of physis's BinaryLens; the source's
// path crosses their axis at the angle α. The source's size ρ, in Einstein angles, is taken into account by rays near a caustic and left out elsewhere.
//
// OGLE 2003-BLG-235, the first planet found so (Bond et al. 2004, ApJ 606, L155): t₀ = 2848.06 (HJD − 2450000), t_E = 61.5 d, u₀ = 0.133, q = 0.0039,
// s = 1.120, α = 223.8°, ρ = 0.00096.
//
// Checks: tests/check_lensing.cpp.

#pragma once

#include <cmath>
#include <numbers>

#include <physis/gravitation/lensing.hpp>

namespace astronomy::lensing {

struct Passage { double closest = 0.1, middle = 0, crossing = 20, size = 0; };  // u₀, t₀ and t_E in days, ρ
struct Companion { double ratio = 1e-3, separation = 1.1, angle = 0; };          // q, s, α

inline double brightening(const Passage& p, double t) {
  const double u = std::hypot(p.closest, (t - p.middle) / p.crossing);
  return p.size > 0 ? physis::gravitation::disc_magnification(u, p.size) : physis::gravitation::point_magnification(u);
}
struct Place { double x, y; };
inline Place source_place(const Passage& p, const Companion& c, double t) {  // about the two masses' centre, the primary at −qs/(1 + q)
  const double a = (t - p.middle) / p.crossing;
  return {a * std::cos(c.angle) - p.closest * std::sin(c.angle), a * std::sin(c.angle) + p.closest * std::cos(c.angle)};
}
inline double brightening(const Passage& p, const Companion& c, double t) {
  const physis::gravitation::BinaryLens b(c.ratio, c.separation);
  const auto [x, y] = source_place(p, c, t);
  const double point = b.magnification(x, y);
  if (p.size <= 0) return point;
  // the magnification about the source's edge: level, it is a point's
  double least = point, most = point;
  for (int k = 0; k < 12; k++) { const double f = std::numbers::pi * k / 6, m = b.magnification(x + 1.5 * p.size * std::cos(f), y + 1.5 * p.size * std::sin(f)); least = std::min(least, m); most = std::max(most, m); }
  return most - least < 0.003 * point ? point : b.disc_magnification(x, y, p.size, 1000);
}

inline Passage ogle_2003_blg_235() { return {0.133, 2848.06, 61.5, 0.00096}; }
inline Companion ogle_2003_blg_235_planet() { return {0.0039, 1.120, 223.8 * std::numbers::pi / 180}; }

}  // namespace astronomy::lensing

// Bound test-particle orbits in a time-independent spherical field. See Bovy, section 4.4.
// Actions and angular momenta are per unit mass. Frequencies are angular frequencies.
#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>

#include <astronomy/stellar_dynamics/potentials.hpp>
#include <calx/quadrature/gauss.hpp>
#include <calx/solvers/roots.hpp>

namespace astronomy::stellar_dynamics {

struct SphericalActions {
  double jr, jtheta, jphi;        // Jr, L - |Lz|, signed Lz
  double omega_r, omega_plane;   // positive, within the orbital plane
  double pericentre, apocentre;
};

inline SphericalActions spherical_actions(const SphericalPotential& potential, const Vec3& x, const Vec3& v,
                                          std::size_t order = 48) {
  const double r0 = norm(x);
  const auto h = cross(x, v);
  const double L = norm(h);
  if (!(r0 > 0 && L > 0 && std::isfinite(L) && order >= 4))
    throw std::invalid_argument("stellar_dynamics: nonradial orbit and order >= 4 required");
  const auto field = potential(r0);
  const double E = field.phi + 0.5 * dot(v, v);
  if (!(E < 0 && std::isfinite(E))) throw std::domain_error("stellar_dynamics: orbit is unbound");
  const double vr = dot(x, v) / r0, vc2 = r0 * field.g;
  SphericalActions out{0, L - std::abs(h[2]), h[2], 0, 0, r0, r0};
  // q = log(r/r0). F is half the q derivative of the radial speed squared.
  auto radius = [&](double q) { return r0 * std::exp(q); };
  auto F = [&](double q) {
    const double r = radius(q), vt = L / r;
    return vt * vt - r * potential(r).g;
  };
  if (std::abs(vr) <= 1e-7 * std::sqrt(vc2) && std::abs(F(0)) <= 1e-7 * vc2) {
    // For tiny epicycles the two roots would be almost indistinguishable. Locate
    // the circular orbit of the same L to first order, then take its harmonic limit.
    const double offset = F(0) / (vc2 + r0 * r0 * field.four_pi_g_rho);
    const double guiding = r0 * (1 + offset);
    const auto centre = potential(guiding);
    out.omega_plane = std::sqrt(centre.g / guiding);
    out.omega_r = std::sqrt(centre.four_pi_g_rho + centre.g / guiding);
    const double amplitude = std::hypot(r0 * offset, vr / out.omega_r);
    out.jr = 0.5 * out.omega_r * amplitude * amplitude;
    out.pericentre = guiding - amplitude;
    out.apocentre = guiding + amplitude;
    return out;
  }

  // Short differences in the effective potential lose accuracy near circles and turning points.
  // Integrating its derivative locally also handles a state supplied exactly at either apsis.
  static const auto local = calx::quadrature::gauss_legendre(6);
  auto speed2 = [&](double q) {
    if (std::abs(q) < 0.05) return vr * vr + 2 * local.on(0, q, F);
    const double r = radius(q), vt = L / r;
    return 2 * (E - potential(r).phi) - vt * vt;
  };
  auto root = [](auto&& f, double lo, double hi) {
    const auto z = calx::solvers::brent(f, lo, hi, 1e-16);
    if (!z.converged) throw std::runtime_error("stellar_dynamics: unresolved turning point");
    return z.x;
  };
  double lo = -1, hi = 1;
  while (lo > -100 && speed2(lo) >= 0) --lo;
  while (hi < 100 && speed2(hi) >= 0) ++hi;
  if (!(speed2(lo) < 0 && speed2(hi) < 0)) throw std::runtime_error("stellar_dynamics: cannot bracket orbit");
  // The maximum of the radial speed lies strictly inside both roots for a non-circular orbit.
  const double peak = root(F, lo, hi);
  if (!(speed2(peak) > 0)) throw std::runtime_error("stellar_dynamics: unresolved radial excursion");
  const double a = root(speed2, lo, peak), b = root(speed2, peak, hi);
  out.pericentre = radius(a);
  out.apocentre = radius(b);

  // q = a + (b-a) sin²(t), 0 < t < pi/2. Both inverse square roots in dr/v_r disappear.
  const auto rule = calx::quadrature::gauss_legendre(order);
  double half_period = 0, angle = 0;
  for (std::size_t i = 0; i < order; ++i) {
    const double t = std::numbers::pi / 4 * (1 + rule.x[i]), s = std::sin(t), c = std::cos(t);
    const double q = a + (b - a) * s * s, r = radius(q), end = s < c ? a : b;
    const double w = std::abs(q - end) < 0.05 ? 2 * local.on(end, q, F) : speed2(q);
    if (!(w > 0 && std::isfinite(w))) throw std::runtime_error("stellar_dynamics: unresolved radial speed");
    const double dt = rule.w[i] * (std::numbers::pi / 2) * (b - a) * s * c * r / std::sqrt(w);
    half_period += dt;
    angle += L / r / r * dt;
    out.jr += w * dt / std::numbers::pi;
  }
  out.omega_r = std::numbers::pi / half_period;
  out.omega_plane = angle / half_period;
  return out;
}

}  // namespace astronomy::stellar_dynamics

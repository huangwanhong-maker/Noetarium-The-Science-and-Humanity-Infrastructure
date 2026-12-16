// Close approaches between two bodies in orbit, and the probability that they collide (decision 0254 of the infrastructure).
//
// A close approach is a least of the distance: a root of Δr·Δv where it grows, found between samples. When the relative velocity is kilometres a second the encounter is over in a moment; the relative motion is then a straight line and
// the errors of place do not change, so that the probability of collision is that of the relative position, normal with the sum of the two covariances, falling within the disc of the bodies' joined radii in the plane normal to the relative
// velocity (Foster and Estes 1992; Alfriend et al. 1999; Chan 2008). The two bodies' errors are taken as independent. A slow encounter, over a good part of an orbit, is refused.
//
// Two numbers stand beside it. The greatest probability over every scale of the covariance: a low probability that comes of large errors is no assurance, and the two together tell which it is. The distance in deviations.
//
// The least impulse that takes the encounter to a given distance in deviations: the displacement at the encounter is linear in an impulse given earlier, D = the plane's part of ∂r/∂v, and the least |Δv| with (m + DΔv)ᵀC⁻¹(m + DΔv) = k² is the root of a
// secular equation.
//
// Checks: tests/check_satellites.cpp.

#pragma once

#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/solvers/roots.hpp>
#include <physis/mechanics/two_body.hpp>
#include <tyche/probability/disc.hpp>

namespace navigation::satellites {

using Covariance3 = std::array<std::array<double, 3>, 3>;

struct Approach { double time = 0, distance = 0, speed = 0; std::array<double, 6> relative{}; };
// a(t), b(t): states (r, v) in one inertial frame; the approaches in [t0, t1] closer than `within`.
template <class A, class B>
inline std::vector<Approach> close_approaches(A&& a, B&& b, double t0, double t1, double step, double within) {
  auto d = [&](double t) {
    const auto x = a(t), y = b(t);
    std::array<double, 6> z;
    for (std::size_t i = 0; i < 6; i++) z[i] = y[i] - x[i];
    return z;
  };
  auto rate = [&](double t) { const auto z = d(t); return z[0] * z[3] + z[1] * z[4] + z[2] * z[5]; };
  std::vector<Approach> out;
  double t = t0, f = rate(t0);
  while (t < t1) {
    const double u = std::min(t + step, t1), g = rate(u);
    if (f < 0 && g >= 0) {
      const double x = calx::solvers::brent(rate, t, u, 1e-9).x;
      const auto z = d(x);
      const double l = std::hypot(z[0], z[1], z[2]);
      if (l <= within) out.push_back({x, l, std::hypot(z[3], z[4], z[5]), z});
    }
    t = u, f = g;
  }
  return out;
}

struct Encounter {
  std::array<double, 3> x{}, y{};               // the encounter plane's axes: x along the miss
  std::array<double, 2> miss{};                 // m
  std::array<std::array<double, 2>, 2> covariance{};
  double deviations = 0;                        // (mᵀC⁻¹m)^½
  double probability = 0, greatest = 0;         // greatest: over every scale of the covariance
  double duration = 0;                          // s, to cross the errors' width at 3σ
};
// relative: (r, v) of one from the other at the closest approach; covariances of position, independent; radius: the two bodies' together.
inline Encounter encounter(const std::array<double, 6>& relative, const Covariance3& first, const Covariance3& second, double radius, double longest = 60) {
  namespace me = physis::mechanics;
  const std::array<double, 3> r{relative[0], relative[1], relative[2]}, v{relative[3], relative[4], relative[5]};
  const double s = me::norm(v);
  if (!(s > 0)) throw std::invalid_argument("navigation::satellites::encounter: no relative velocity");
  Encounter e;
  const std::array<double, 3> w{v[0] / s, v[1] / s, v[2] / s};
  const double along = me::dot(r, w);
  std::array<double, 3> m{r[0] - along * w[0], r[1] - along * w[1], r[2] - along * w[2]};
  double l = me::norm(m);
  if (l < 1e-9 * s) m = std::fabs(w[0]) < 0.9 ? me::cross(w, {1, 0, 0}) : me::cross(w, {0, 1, 0});
  const double q = me::norm(m);
  e.x = {m[0] / q, m[1] / q, m[2] / q};
  e.y = me::cross(w, e.x);
  e.miss = {me::dot(r, e.x), me::dot(r, e.y)};
  Covariance3 C;
  for (std::size_t i = 0; i < 3; i++) for (std::size_t j = 0; j < 3; j++) C[i][j] = first[i][j] + second[i][j];
  auto form = [&](const std::array<double, 3>& a, const std::array<double, 3>& b) { double z = 0; for (std::size_t i = 0; i < 3; i++) for (std::size_t j = 0; j < 3; j++) z += a[i] * C[i][j] * b[j]; return z; };
  e.covariance = {{{form(e.x, e.x), form(e.x, e.y)}, {form(e.x, e.y), form(e.y, e.y)}}};
  e.duration = 6 * std::sqrt(form(w, w)) / s;
  if (e.duration > longest) throw std::domain_error("navigation::satellites::encounter: too slow an encounter for a straight line");
  const auto& K = e.covariance;
  const double det = K[0][0] * K[1][1] - K[0][1] * K[0][1];
  e.deviations = std::sqrt((K[1][1] * e.miss[0] * e.miss[0] - 2 * K[0][1] * e.miss[0] * e.miss[1] + K[0][0] * e.miss[1] * e.miss[1]) / det);
  e.probability = tyche::probability::disc_probability(e.miss, K, radius);
  e.greatest = tyche::probability::greatest_disc_probability(e.miss, K, radius).probability;
  return e;
}

// position_from_impulse: ∂r/∂v from the impulse to the encounter, of the body `second` whose position less the first's is the relative one.
inline std::array<double, 3> avoidance(const Encounter& e, const std::array<std::array<double, 3>, 3>& position_from_impulse, double deviations) {
  if (deviations <= e.deviations) return {0, 0, 0};
  const auto& K = e.covariance;
  const double det = K[0][0] * K[1][1] - K[0][1] * K[0][1];
  const double W[2][2] = {{K[1][1] / det, -K[0][1] / det}, {-K[0][1] / det, K[0][0] / det}};
  double D[2][3] = {};
  for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) D[0][j] += e.x[i] * position_from_impulse[i][j], D[1][j] += e.y[i] * position_from_impulse[i][j];
  calx::linalg::Matrix A(3);
  std::array<double, 3> g{};  // DᵀWm
  for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) for (int i = 0; i < 3; i++) {
    g[i] += D[a][i] * W[a][b] * e.miss[b];
    for (int j = 0; j < 3; j++) A(i, j) += D[a][i] * W[a][b] * D[b][j];
  }
  const auto q = calx::linalg::symmetric_eigen(A);
  // v = −λ(I + λA)⁻¹g, −1/σ < λ < 0, σ the greatest eigenvalue: from no change to any.
  std::array<double, 3> c{};
  for (int k = 0; k < 3; k++) for (int i = 0; i < 3; i++) c[k] += q.vectors(i, k) * g[i];
  if (std::fabs(c[2]) < 1e-12 * physis::mechanics::norm(g)) c[2] = 1e-12 * physis::mechanics::norm(g) + 1e-30;
  auto impulse = [&](double l) {
    std::array<double, 3> v{};
    for (int k = 0; k < 3; k++) for (int i = 0; i < 3; i++) v[i] -= l * c[k] / (1 + l * q.values[k]) * q.vectors(i, k);
    return v;
  };
  auto reached = [&](double l) {
    const auto v = impulse(l);
    double m[2] = {e.miss[0], e.miss[1]}, z = 0;
    for (int a = 0; a < 2; a++) for (int j = 0; j < 3; j++) m[a] += D[a][j] * v[j];
    for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) z += m[a] * W[a][b] * m[b];
    return std::sqrt(z) - deviations;
  };
  const double end = -1 / q.values[2];
  return impulse(calx::solvers::brent(reached, 0, end * (1 - 1e-12), 1e-16 * std::fabs(end)).x);
}

}  // namespace navigation::satellites

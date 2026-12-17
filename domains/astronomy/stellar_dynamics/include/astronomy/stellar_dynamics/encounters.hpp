// A close pair embedded in a finite Newtonian system. Integrate the pair in
// Kustaanheimo-Stiefel (KS) coordinates, its barycentre and all perturbers in
// Cartesian coordinates, all in the same fictitious time ds = dt / r_pair.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <utility>

#include <astronomy/stellar_dynamics/clusters.hpp>
#include <calx/integrators/dop853.hpp>
#include <physis/mechanics/regularisation.hpp>

namespace astronomy::stellar_dynamics {

struct Encounter {
  System stars;
  std::size_t accepted = 0, rejected = 0;
  double gauge_defect = 0;       // absolute KS bilinear constraint
  double energy_defect = 0;      // specific pair energy minus evolved KS energy
};

// Keep pair (i,j) fixed over this encounter. Other mutual approaches remain
// singular. The caller chooses the dominant pair and a finite encounter window.
template <std::size_t N>
inline Encounter regularized_encounter(const System& input, std::size_t i, std::size_t j, double duration,
                                      double tolerance = 1e-11) {
  static_assert(N >= 2);
  using namespace physis::geometry::operators;
  namespace pm = physis::mechanics;
  namespace ci = calx::integrators;
  using State = std::array<double, 6 * N + 4>;
  if (input.size() != N || i >= N || j >= N || i == j || !std::isfinite(duration) || !detail::positive(tolerance))
    throw std::invalid_argument("regularized_encounter: invalid system size, pair or integration parameters");
  for (const auto& star : input)
    if (!(detail::positive(star.gm) && std::isfinite(norm(star.r)) && std::isfinite(norm(star.v))))
      throw std::invalid_argument("regularized_encounter: invalid particle");

  // Slot zero denotes the centre of mass, slots 1..N-2 are perturbers. The KS
  // state occupies the first ten values, including the physical clock.
  std::array<std::size_t, N> ids{i, j};
  if constexpr (N > 2) {
    for (std::size_t k = 0, p = 2; k < N; ++k)
      if (k != i && k != j) ids.at(p++) = k;
  }
  const double mu = input[i].gm + input[j].gm, a = input[i].gm / mu, b = input[j].gm / mu;
  const Vec3 r0 = input[i].r - input[j].r, v0 = input[i].v - input[j].v;
  if (!detail::positive(norm(r0))) throw std::domain_error("regularized_encounter: initial collision");

  const auto read = [](const State& s, std::size_t slot, bool velocity = false) {
    const std::size_t p = 10 + 6 * slot + (velocity ? 3 : 0);
    return Vec3{s[p], s[p+1], s[p+2]};
  };
  const auto write = [](State& s, std::size_t slot, Vec3 x, Vec3 v) {
    const std::size_t p = 10 + 6 * slot;
    for (std::size_t k = 0; k < 3; ++k) { s[p+k] = x[k]; s[p+3+k] = v[k]; }
  };
  const auto ks_part = [](const State& s) {
    pm::KsState q{};
    std::copy_n(s.begin(), q.size(), q.begin());
    return q;
  };

  State state{};
  const auto ks0 = pm::to_ks(r0, v0, mu);
  std::copy(ks0.begin(), ks0.end(), state.begin());
  write(state, 0, a * input[i].r + b * input[j].r, a * input[i].v + b * input[j].v);
  for (std::size_t k = 2; k < N; ++k) write(state, k-1, input[ids[k]].r, input[ids[k]].v);

  auto rhs = [&](double s, const State& z, State& dz) {
    const auto q = ks_part(z);
    const auto dr = pm::ks::position(std::array{q[0], q[1], q[2], q[3]});
    std::array<Vec3, N> r{}, force{};
    r[0] = read(z, 0) + b * dr;
    r[1] = read(z, 0) - a * dr;
    for (std::size_t k = 2; k < N; ++k) {
      r[k] = read(z, k-1);
      for (std::size_t other = 0; other < k; ++other) {
        const Vec3 d = r[other] - r[k];
        const double length = norm(d);
        if (!detail::positive(length)) throw std::domain_error("regularized_encounter: collision outside selected pair");
        const Vec3 f = (1 / length / length / length) * d;
        force[k] = force[k] + input[ids[other]].gm * f;
        force[other] = force[other] - input[ids[k]].gm * f;
      }
    }
    // The difference perturbs the relative two-body oscillator. The weighted
    // sum accelerates the barycentre. No force from the pair on itself appears.
    const auto dq = pm::ks_field([&](double, const Vec3&, const Vec3&) { return force[0] - force[1]; })(s, q);
    std::copy(dq.begin(), dq.end(), dz.begin());
    const double dt = dq[9];
    write(dz, 0, dt * read(z, 0, true), dt * (a * force[0] + b * force[1]));
    for (std::size_t k = 2; k < N; ++k) write(dz, k-1, dt * read(z, k-1, true), dt * force[k]);
  };

  Encounter out{input};
  if (duration == 0) return out;
  // The physical clock is monotonic. Extend the fictitious-time horizon until
  // a dense-output root lands at the requested physical endpoint.
  const auto clock = [&](double, const State& z) { return z[9] - duration; };
  double span = std::copysign(std::min(std::abs(duration) / norm(r0), std::sqrt(norm(r0) / mu)), duration);
  for (int segment = 0; segment < 64; ++segment) {
    const auto step = ci::dop853_until<6 * N + 4>(rhs, 0, state, span, clock, ci::Crossing::either, {tolerance, tolerance});
    state = step.x;
    out.accepted += step.accepted;
    out.rejected += step.rejected;
    if (step.stopped || state[9] == duration) break;
    if (segment == 63) throw std::runtime_error("regularized_encounter: physical time out of range");
    span *= 2;
  }
  const auto q = ks_part(state);
  const auto rel = pm::from_ks(q);
  if (!detail::positive(norm(rel.r)) || !std::isfinite(norm(rel.v)))
    throw std::domain_error("regularized_encounter: unresolved endpoint");
  out.gauge_defect = std::abs(pm::ks_bilinear(q));
  out.energy_defect = 0.5 * dot(rel.v, rel.v) - mu / norm(rel.r) - q[8];
  out.stars[i] = {input[i].gm, read(state, 0) + b * rel.r, read(state, 0, true) + b * rel.v};
  out.stars[j] = {input[j].gm, read(state, 0) - a * rel.r, read(state, 0, true) - a * rel.v};
  for (std::size_t k = 2; k < N; ++k)
    out.stars[ids[k]] = {input[ids[k]].gm, read(state, k-1), read(state, k-1, true)};
  return out;
}

}  // namespace astronomy::stellar_dynamics

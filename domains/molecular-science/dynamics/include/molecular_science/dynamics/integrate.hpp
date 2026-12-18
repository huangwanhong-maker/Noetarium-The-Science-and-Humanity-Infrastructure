// Velocities at integer times. Positions remain unwrapped, including across a cell boundary.
#pragma once
#include <molecular_science/geometry/geometry.hpp>
#include <algorithm>
#include <random>
#include <set>
#include <utility>

namespace molecular_science::dynamics {
using geometry::Box;
using geometry::Evaluation;
using geometry::gas_constant;
using geometry::Positions;
using geometry::Vec3;
struct State {
  Positions x, v;
  std::vector<double> masses;
  double time = 0;
  void validate() const {
    geometry::validate(x, masses);
    geometry::validate(v, masses);
    if (!std::isfinite(time)) throw std::invalid_argument("nonfinite time");
  }
};
struct Constraint {
  std::size_t i, j;
  double length;
};
struct Step {
  double dt; // ps
  std::vector<Constraint> bonds{};
  double tolerance = 1e-11; // relative error in squared distance
  int iterations = 100;
};
struct Bath {
  double temperature; // kelvin
  double friction;    // 1/ps
  bool fix_momentum = false;
};
struct Energy {
  double potential, kinetic, virial;
  double total() const { return potential + kinetic; }
  double temperature(std::size_t dof) const {
    if (!dof) throw std::invalid_argument("zero degrees of freedom");
    return 2 * kinetic / (dof * gas_constant);
  }
  // Unconstrained atomic virial only. Constraint impulses need a separate contribution.
  double pressure(const Box& cell) const { return geometry::pressure_bar * (2 * kinetic + virial) / (3 * cell.volume()); }
};
inline double kinetic(const State& s) {
  s.validate();
  double k = 0;
  for (std::size_t i = 0; i < s.x.size(); ++i)
    k += s.masses[i] * norm2(s.v[i]);
  if (!std::isfinite(k)) throw std::overflow_error("kinetic energy overflow");
  return .5 * k;
}
inline Vec3 momentum(const State& s) {
  s.validate();
  Vec3 p;
  for (std::size_t i = 0; i < s.x.size(); ++i)
    p += s.masses[i] * s.v[i];
  return p;
}
inline void remove_drift(State& s) {
  auto p = momentum(s);
  double mass = 0;
  for (double m : s.masses)
    mass += m;
  for (auto& v : s.v)
    v -= p / mass;
}
template <class Rng>
Positions maxwell(std::span<const double> masses, double kelvin, Rng& rng, bool remove_translation = true) {
  if (!(kelvin >= 0 && std::isfinite(kelvin)) || masses.empty() || (remove_translation && masses.size() < 2))
    throw std::invalid_argument("invalid Maxwell initial conditions");
  Positions v(masses.size());
  std::normal_distribution<double> gaussian;
  Vec3 p;
  double total = 0;
  for (std::size_t i = 0; i < v.size(); ++i) {
    const auto m = masses[i];
    if (!(m > 0 && std::isfinite(m))) throw std::invalid_argument("invalid mass");
    for (int k = 0; k < 3; ++k)
      v[i][k] = std::sqrt(gas_constant * kelvin / m) * gaussian(rng);
    total += m;
    p += m * v[i];
  }
  if (remove_translation)
    for (auto& u : v)
      u -= p / total;
  return v;
}

namespace detail {
inline void validate_step(const State& s, const Step& h) {
  s.validate();
  if (!(h.dt > 0 && h.tolerance > 0 && h.tolerance < 1 && h.iterations > 0 && std::isfinite(h.dt)))
    throw std::invalid_argument("bad timestep or RATTLE options");
  std::set<std::pair<std::size_t, std::size_t>> pairs;
  for (auto [i, j, r] : h.bonds) {
    if (i >= s.x.size() || j >= s.x.size() || i == j || !(r > 0 && std::isfinite(r * r)) ||
        !pairs.insert(std::minmax(i, j)).second)
      throw std::invalid_argument("invalid or duplicate bond constraint");
    if (std::abs(norm2(s.x[i] - s.x[j]) / (r * r) - 1) > 2 * h.tolerance)
      throw std::invalid_argument("initial coordinates violate a constraint");
  }
}
inline void kick(State& s, const Evaluation& e, double dt) {
  for (std::size_t i = 0; i < s.v.size(); ++i)
    s.v[i] += e.forces[i] * (dt / s.masses[i]);
}
inline void drift(State& s, double dt) {
  for (std::size_t i = 0; i < s.x.size(); ++i)
    s.x[i] += dt * s.v[i];
}
// Sparse Gauss-Seidel solves. Use old bond gradients for the position impulse
// and the new gradients for tangent velocities at the end of the step.
inline void constrain(State& s, const Positions& old, const Step& h, bool tangent) {
  if (h.bonds.empty()) return;
  for (int k = 0; k <= h.iterations; ++k) {
    bool done = true;
    for (auto [i, j, r] : h.bonds) {
      const auto d = s.x[i] - s.x[j], g = tangent ? d : old[i] - old[j];
      const double residual = tangent ? dot(s.v[i] - s.v[j], d) : norm2(d) - r * r;
      const double denom = dot(g, d);
      if (!(denom > 0)) throw std::runtime_error("RATTLE rotation too large, reduce step");
      if (std::abs(residual) <= h.tolerance * r * r) continue;
      if (k == h.iterations) throw std::runtime_error("RATTLE iterations exhausted");
      done = false;
      const double a = 1 / s.masses[i], b = 1 / s.masses[j];
      const Vec3 correction = g * (-residual / ((a + b) * denom * (tangent ? 1. : 2.)));
      if (!tangent) {
        s.x[i] += a * correction;
        s.x[j] -= b * correction;
      }
      s.v[i] += a * correction / (tangent ? 1. : h.dt);
      s.v[j] -= b * correction / (tangent ? 1. : h.dt);
    }
    if (done) return;
  }
  throw std::runtime_error("RATTLE iterations exhausted");
}

template <class Force, class Middle, class Observer>
Energy run(State& s, Force& force, const Step& h, std::size_t count, Middle middle, Observer& observe,
           bool zero_momentum = false) {
  validate_step(s, h);
  auto eval = force(s.x);
  check(eval, s.x.size());
  State next = s;
  if (zero_momentum) {
    if (next.v.size() < 2) throw std::invalid_argument("need two atoms to fix momentum");
    remove_drift(next);
  }
  constrain(next, s.x, h, true);
  Energy e{eval.energy, kinetic(next), eval.virial};
  if (!std::isfinite(e.total())) throw std::overflow_error("initial energy overflow");
  s = next;
  observe(std::size_t(0), std::as_const(s), std::as_const(e));
  for (std::size_t i = 0; i < count; ++i) {
    next = s;
    kick(next, eval, h.dt / 2);
    middle(next);
    constrain(next, s.x, h, false);
    eval = force(next.x);
    check(eval, next.x.size());
    kick(next, eval, h.dt / 2);
    constrain(next, s.x, h, true);
    next.time += h.dt;
    e = {eval.energy, kinetic(next), eval.virial};
    if (!std::isfinite(e.total())) throw std::overflow_error("energy overflow during trajectory");
    std::swap(s, next);
    observe(i + 1, std::as_const(s), std::as_const(e));
  }
  return e;
}
struct Silent {
  void operator()(std::size_t, const State&, const Energy&) const {}
};
} // namespace detail

template <class Force, class Observer = detail::Silent>
Energy verlet(State& s, Force&& force, const Step& h, std::size_t steps, Observer&& observe = {}) {
  return detail::run(s, force, h, steps, [&](State& a) { detail::drift(a, h.dt); }, observe);
}

// BAOAB with an exact Ornstein-Uhlenbeck step. No hidden kinetic energy rescaling.
template <class Force, class Rng, class Observer = detail::Silent>
Energy langevin(State& s, Force&& force, double dt, std::size_t steps, Bath bath, Rng& rng, Observer&& observe = {}) {
  if (!(bath.friction >= 0 && bath.temperature >= 0 && std::isfinite(bath.friction + bath.temperature)))
    throw std::invalid_argument("invalid bath");
  const double decay = std::exp(-bath.friction * dt);
  const double variance = -std::expm1(-2 * bath.friction * dt);
  auto middle = [&](State& a) {
    detail::drift(a, dt / 2);
    auto noise = maxwell(a.masses, bath.temperature * variance, rng, bath.fix_momentum);
    for (std::size_t i = 0; i < a.v.size(); ++i)
      a.v[i] = decay * a.v[i] + noise[i];
    if (bath.fix_momentum) remove_drift(a);
    detail::drift(a, dt / 2);
  };
  return detail::run(s, force, Step{dt}, steps, middle, observe, bath.fix_momentum);
}

// Atomic isotropic Metropolis move for an unconstrained fluid. Propose log(V)
// symmetrically. Transformation of dV contributes one additional power of V.
template <class CellEnergy, class Rng>
bool volume_move(State& s, Box& cell, CellEnergy&& energy, double kelvin, double pressure_bar, double width, Rng& rng) {
  s.validate();
  if (!(kelvin > 0 && width > 0 && std::isfinite(kelvin + width) && std::isfinite(pressure_bar)))
    throw std::invalid_argument("invalid barostat");
  const auto v = cell.volume();
  const double log_ratio = std::uniform_real_distribution<double>(-width, width)(rng);
  const double scale = std::exp(log_ratio / 3);
  const Box trial{scale * cell.lengths};
  const auto dv = trial.volume() - v;
  Positions y = s.x;
  for (auto& p : y)
    p *= scale;
  const auto u0 = energy(std::as_const(s.x), std::as_const(cell));
  const auto u1 = energy(std::as_const(y), trial);
  if (!std::isfinite(u0) || std::isnan(u1) || u1 == -INFINITY) throw std::domain_error("invalid volume energy");
  const double log_accept =
      (s.x.size() + 1) * log_ratio - (u1 - u0 + pressure_bar * dv / geometry::pressure_bar) / (gas_constant * kelvin);
  if (std::log(std::uniform_real_distribution<double>(0, 1)(rng)) < log_accept) {
    s.x = std::move(y);
    cell = trial;
    return true;
  }
  return false;
}
} // namespace molecular_science::dynamics

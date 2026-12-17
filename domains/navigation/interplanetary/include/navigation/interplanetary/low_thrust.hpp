// Finite-thrust legs in heliocentric Cartesian coordinates. The force vector is constant in each
// segment, the mass decreases linearly, and the acceleration varies continuously within a segment.
// Match a forward and a backward arc, then check arrival by a separate forward replay.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/solvers/systems.hpp>
#include <navigation/interplanetary/transfers.hpp>
#include <physis/mechanics/low_thrust.hpp>
#include <physis/mechanics/perturbations.hpp>

namespace navigation::interplanetary {

struct ElectricPropulsion {
  double initial_mass, dry_mass;       // kg
  double max_thrust, exhaust_speed;    // N, m/s
};

struct PoweredLeg {
  double duration, exhaust_speed;      // seconds, m/s
  std::vector<Vec3> throttle;          // inertial force divided by maximum thrust
  std::vector<double> mass;            // at segment boundaries, including departure
  std::vector<Motion> path;            // all boundaries, propagated from departure
  Motion match_error, arrival_error;   // forward minus backward at the cut, then replay minus target
  double propellant() const { return mass.front() - mass.back(); }
  double delta_v() const { return exhaust_speed * std::log1p(propellant() / mass.back()); }
};

namespace thrust_detail {

inline void validate(const Motion& from, const Motion& to, double gm, double duration, const ElectricPropulsion& p) {
  if (!(gm > 0 && duration > 0 && p.initial_mass >= p.dry_mass && p.dry_mass > 0 &&
        p.max_thrust > 0 && p.exhaust_speed > 0 && std::isfinite(gm + duration + p.initial_mass + p.max_thrust + p.exhaust_speed)))
    throw std::invalid_argument("invalid low-thrust scales or mass budget");
  for (const auto& y : {from, to}) {
    const double radius = mechanics::norm(y.position);
    if (!(radius > 0 && std::isfinite(radius) && std::isfinite(mechanics::norm(y.velocity))))
      throw std::invalid_argument("invalid low-thrust endpoint");
  }
}

inline std::vector<double> masses(const ElectricPropulsion& p, double step, std::span<const Vec3> throttle) {
  std::vector<double> mass{p.initial_mass};
  long double used = 0;
  for (const auto& u : throttle) {
    const double length = mechanics::norm(u);
    if (!(length <= 1)) throw std::invalid_argument("throttle outside the unit ball");
    used += length * p.max_thrust * step / p.exhaust_speed;
    mass.push_back(static_cast<double>(p.initial_mass - used));
    if (!(mass.back() >= p.dry_mass)) throw std::invalid_argument("thrust schedule would consume dry mass");
  }
  return mass;
}

inline Motion arc(const Motion& start, double gm, double h, const Vec3& force, double m0, double m1, bool reverse) {
  auto field = [&](double t, const mechanics::State6& x) {
    const double m = std::lerp(m0, m1, t / h);
    const auto a = mechanics::central_acceleration(mechanics::position(x), gm) + (1 / m) * force;
    return mechanics::join(mechanics::velocity(x), a);
  };
  const auto z = physis::dynamics::flow<6>(field, reverse ? h : 0, mechanics::join(start.position, start.velocity),
                                         reverse ? 0 : h, {1e-10, 2e-13}).x;
  return {mechanics::position(z), mechanics::velocity(z)};
}

inline Motion difference(const Motion& a, const Motion& b) { return {a.position - b.position, a.velocity - b.velocity}; }

// The backward half uses the exact masses fixed by the controls, so no final-mass variable is needed.
inline Motion mismatch(Motion a, Motion b, double gm, double h, const ElectricPropulsion& p,
                       std::span<const Vec3> u, const std::vector<double>& mass) {
  const std::size_t cut = u.size() / 2;
  for (std::size_t k = 0; k < cut; ++k) a = arc(a, gm, h, p.max_thrust * u[k], mass[k], mass[k+1], false);
  for (std::size_t k = u.size(); k-- > cut;) b = arc(b, gm, h, p.max_thrust * u[k], mass[k], mass[k+1], true);
  return difference(a,b);
}

}  // namespace thrust_detail

// Evaluate any prescribed schedule, including coasts and full-throttle burns.
inline PoweredLeg powered_leg(const Motion& from, const Motion& to, double gm, double duration,
                              const ElectricPropulsion& p, const std::vector<Vec3>& throttle) {
  thrust_detail::validate(from, to, gm, duration, p);
  if (throttle.empty()) throw std::invalid_argument("empty thrust schedule");
  PoweredLeg out;
  out.duration = duration;
  out.exhaust_speed = p.exhaust_speed;
  out.throttle = throttle;
  const double h = duration / throttle.size();
  if (!(h > 0)) throw std::invalid_argument("low-thrust segment too short");
  out.mass = thrust_detail::masses(p, h, throttle);
  out.match_error = thrust_detail::mismatch(from, to, gm, h, p, throttle, out.mass);
  out.path.push_back(from);
  for (std::size_t k = 0; k < throttle.size(); ++k)
    out.path.push_back(thrust_detail::arc(out.path.back(), gm, h, p.max_thrust * throttle[k], out.mass[k], out.mass[k+1], false));
  out.arrival_error = thrust_detail::difference(out.path.back(), to);
  return out;
}

struct LowThrustOptions {
  std::size_t segments = 12;
  int corrections = 24;
  int fuel_steps = 0;             // optional local improvements after feasibility
  double tolerance = 1e-10;      // relative to departure radius and circular speed there
};

struct LowThrustSolution {
  PoweredLeg leg;
  bool converged = false;
  int improvements = 0;
  double initial_propellant = 0;  // before optional fuel reduction
};

// A fixed-duration rendezvous. The least-norm correction of all segment controls solves six
// matching equations. A failed local solve returns the candidate and both errors for inspection.
inline LowThrustSolution low_thrust(const Motion& from, const Motion& to, double gm, double duration,
                                    const ElectricPropulsion& p, const LowThrustOptions& o = {}) {
  thrust_detail::validate(from, to, gm, duration, p);
  if (o.segments < 2 || o.segments > std::vector<double>().max_size() / 3 || o.corrections < 1 ||
      o.fuel_steps < 0 || !(o.tolerance > 0 && o.tolerance < 1))
    throw std::invalid_argument("invalid low-thrust search parameters");
  const double length = mechanics::norm(from.position), speed = std::sqrt(gm / length), h = duration / o.segments;
  if (!(h > 0 && speed > 0 && std::isfinite(speed))) throw std::invalid_argument("invalid low-thrust numerical scales");
  const double budget = (p.initial_mass - p.dry_mass) * p.exhaust_speed / (p.max_thrust * h);
  using Controls = std::vector<double>;
  // Map each unconstrained 3-vector into the open unit ball, then impose the total propellant limit.
  auto schedule = [&](const Controls& x) {
    std::vector<Vec3> u(o.segments);
    double sum = 0;
    for (std::size_t k = 0; k < o.segments; ++k) {
      const Vec3 z{x[3*k], x[3*k+1], x[3*k+2]};
      const double scale = std::hypot(std::hypot(1.0, z[0]), std::hypot(z[1], z[2]));
      u[k] = ((1 - 1e-14) / scale) * z;
      sum += mechanics::norm(u[k]);
    }
    if (sum > budget * (1 - 1e-12))
      for (auto& v : u) v = (budget * (1 - 1e-12) / sum) * v;
    return u;
  };
  auto defect = [&](const Controls& x) {
    const auto u = schedule(x);
    const auto mass = thrust_detail::masses(p, h, u);
    const auto d = thrust_detail::mismatch(from, to, gm, h, p, u, mass);
    return Controls{d.position[0]/length, d.position[1]/length, d.position[2]/length,
                    d.velocity[0]/speed, d.velocity[1]/speed, d.velocity[2]/speed};
  };
  auto close = [&](Controls x) {
    calx::solvers::SystemOptions solver;
    solver.residual = 0.02 * o.tolerance;
    solver.maximum_iterations = o.corrections;
    return calx::solvers::newton_system(defect, std::move(x), solver);
  };
  auto small = [&](const Motion& d) {
    return mechanics::norm(d.position) <= o.tolerance * length && mechanics::norm(d.velocity) <= o.tolerance * speed;
  };
  auto x = close(Controls(3 * o.segments, 0.0));
  LowThrustSolution out;
  out.leg = powered_leg(from, to, gm, duration, p, schedule(x.x));
  out.converged = small(out.leg.match_error) && small(out.leg.arrival_error);
  out.initial_propellant = out.leg.propellant();
  if (!out.converged) return out;

  // Project the fuel gradient into the null space of the linearised matching equations.
  // Each trial is re-corrected and independently replayed before accepting a lower fuel cost.
  for (int pass = 0; pass < o.fuel_steps && out.leg.propellant() > 0; ++pass) {
    auto fuel = [&](const Controls& y) {
      double sum = 0;
      for (const auto& u : schedule(y)) sum += mechanics::norm(u);
      return Controls{sum};
    };
    const auto J = calx::solvers::jacobian_by_differences(defect, x.x);
    const auto g = calx::solvers::jacobian_by_differences(fuel, x.x).a;
    const auto normal = calx::solvers::least_norm(J, calx::linalg::multiply(J, g));
    bool improved = false;
    for (double step = 0.125; step >= 1e-4; step *= 0.5) {
      Controls trial = x.x;
      for (std::size_t j = 0; j < trial.size(); ++j) trial[j] += step * (normal[j] - g[j]);
      auto y = close(std::move(trial));
      if (!y.converged) continue;
      auto leg = powered_leg(from, to, gm, duration, p, schedule(y.x));
      if (leg.propellant() < out.leg.propellant() && small(leg.match_error) && small(leg.arrival_error)) {
        out.leg = std::move(leg);
        x = std::move(y);
        ++out.improvements;
        improved = true;
        break;
      }
    }
    if (!improved) break;
  }
  return out;
}

// Planetary velocities are matched exactly unless callers supply nonzero asymptotic offsets.
// Epochs are seconds of TDB past J2000.0, positions and velocities are heliocentric SI.
inline LowThrustSolution low_thrust(const Planets& planets, const Body& from, const Body& to,
                                    double depart, double arrive, const ElectricPropulsion& p,
                                    const LowThrustOptions& o = {}, Vec3 leaving = {}, Vec3 reaching = {}) {
  if (!(arrive > depart && std::isfinite(arrive) && std::isfinite(depart))) throw std::invalid_argument("invalid leg epochs");
  auto a = planets(from, depart), b = planets(to, arrive);
  a.velocity = a.velocity + leaving;
  b.velocity = b.velocity + reaching;
  return low_thrust(a, b, planets.sun(), arrive - depart, p, o);
}

}  // namespace navigation::interplanetary

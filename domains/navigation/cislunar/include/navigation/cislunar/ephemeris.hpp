// Motion among the Earth, the Moon, the Sun and the planets as they are, and the trajectories of simpler problems carried into it (decision 0254 of the infrastructure).
//
// The field: about a body taken as the centre, its own attraction as a point and the tide of each of the others, at the places DE440 gives them; light's pressure if asked. Axes ICRF, t in seconds from an epoch
// in TDB. Left out: the bodies' figures (the Moon's J₂ at 1,750 km over its surface, some 10⁻⁵ m/s²) and relativity. About the Earth, what lies low is satellites' (forces.hpp).
//
// The turning frame: x from the larger primary to the smaller, z along their angular momentum, the origin their barycentre, lengths in their distance at the instant, which pulsates; velocities in that length
// times the instant's angular rate. A state of the restricted problem is so laid on the true Earth and Moon, whose distance changes by a tenth in a month: what is a solution of one is a guess for the other.
//
// Multiple shooting: nodes at given instants, the arcs between them flown each from its own node, and the gaps at their ends closed by Newton's method with the arcs' transition matrices, the least change of all the
// nodes at each step, 6m equations in 6(m + 1) numbers. An orbit too unstable to be carried from one end to the other is so found at once over many revolutions; nothing holds it to be periodic, for in the true
// system nothing is (Ascher, Mattheij and Russell 1995, ch. 4; Gómez, Masdemont and Simó 1998, J. Astronaut. Sci. 46, 135; for the orbits here, Zimovan, Howell and Davis 2017).
//
// The least change holds nothing else: over months a near-rectilinear orbit so carried passes the Moon some hundreds of kilometres nearer or farther from one turn to the next, where a planned one is held to its
// height by a condition of its own, which would be a further row of the system.
//
// Aiming: the impulse at one end that brings a flight to a place at an instant, a patched conic's velocity corrected in the full field.
//
// Checks: tests/check_cislunar.cpp.

#pragma once

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <vector>

#include <astronomy/ephemerides/bodies.hpp>
#include <astronomy/ephemerides/spk.hpp>
#include <calx/solvers/systems.hpp>
#include <physis/dynamics/transition.hpp>
#include <physis/mechanics/perturbations.hpp>
#include <physis/mechanics/restricted_three_body.hpp>

namespace navigation::cislunar {

namespace mechanics = physis::mechanics;
namespace dynamics = physis::dynamics;
using astronomy::ephemerides::Body;
using astronomy::ephemerides::BODIES;
using mechanics::Vec3;
using State = std::array<double, 6>;
inline constexpr dynamics::FlowOptions PRECISION{1e-12, 1e-12};

struct AmongBodies {
  std::shared_ptr<const astronomy::ephemerides::Spk> ephemeris;
  double epoch = 0;             // s of TDB past J2000.0 at t = 0
  Body centre = BODIES[4];      // the Moon
  std::vector<Body> others{BODIES[3], BODIES[0], BODIES[6], BODIES[2]};  // the Earth, the Sun, Jupiter, Venus
  double radiation = 0;         // C_R A/m, m²/kg

  template <class T>
  std::array<T, 6> operator()(double t, const std::array<T, 6>& s) const {
    const std::array<T, 3> r{s[0], s[1], s[2]};
    auto a = mechanics::central_acceleration<T>(r, centre.gm);
    for (const auto& b : others) {
      const Vec3 at = ephemeris->state(b.ephemeris, centre.ephemeris, epoch + t).position;
      const auto d = mechanics::third_body_acceleration<T>(r, at, b.gm);
      for (std::size_t i = 0; i < 3; i++) a[i] = a[i] + d[i];
    }
    if (radiation > 0) {
      using std::sqrt;
      const Vec3 sun = ephemeris->state(10, centre.ephemeris, epoch + t).position;
      const std::array<T, 3> d{r[0] - sun[0], r[1] - sun[1], r[2] - sun[2]};
      const T n2 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2], k = 4.56e-6 * 149597870700.0 * 149597870700.0 * radiation / (n2 * sqrt(n2));
      for (std::size_t i = 0; i < 3; i++) a[i] = a[i] + k * d[i];
    }
    return {s[3], s[4], s[5], a[0], a[1], a[2]};
  }
};

// Two primaries as they go round each other.
struct TurningFrame {
  std::shared_ptr<const astronomy::ephemerides::Spk> ephemeris;
  Body larger = BODIES[3], smaller = BODIES[4];

  double mass_ratio() const { return smaller.gm / (smaller.gm + larger.gm); }
  // The unit of time for a mean distance: the clock of the restricted problem laid on this one.
  double unit_of_time(double mean_distance = 384400e3) const { return std::sqrt(mean_distance * mean_distance * mean_distance / (smaller.gm + larger.gm)); }

  struct Axes { Vec3 x{}, y{}, z{}; double distance = 0, closing = 0, rate = 0; };
  Axes axes(double et) const {
    using physis::geometry::operator*;
    const auto s = ephemeris->state(smaller.ephemeris, larger.ephemeris, et);
    const Vec3 h = mechanics::cross(s.position, s.velocity);
    Axes a;
    a.distance = mechanics::norm(s.position);
    a.closing = mechanics::dot(s.position, s.velocity) / a.distance;
    a.rate = mechanics::norm(h) / (a.distance * a.distance);
    a.x = (1 / a.distance) * s.position, a.z = (1 / mechanics::norm(h)) * h, a.y = mechanics::cross(a.z, a.x);
    return a;
  }
  // From the restricted problem's state to that about the smaller primary, along the ICRF's axes.
  State about_smaller(double et, const mechanics::RotatingState& q) const {
    const auto a = axes(et);
    const double x = q[0] - 1 + mass_ratio(), L = a.distance, w = a.rate;
    const double r[3] = {L * x, L * q[1], L * q[2]};
    const double v[3] = {a.closing * x + L * w * (q[3] - q[1]), a.closing * q[1] + L * w * (q[4] + x), a.closing * q[2] + L * w * q[5]};
    State s;
    for (std::size_t i = 0; i < 3; i++) s[i] = r[0] * a.x[i] + r[1] * a.y[i] + r[2] * a.z[i], s[i + 3] = v[0] * a.x[i] + v[1] * a.y[i] + v[2] * a.z[i];
    return s;
  }
  mechanics::RotatingState turning(double et, const State& s) const {
    const auto a = axes(et);
    const double L = a.distance, w = a.rate;
    double r[3], v[3];
    const Vec3* e[3] = {&a.x, &a.y, &a.z};
    for (int k = 0; k < 3; k++) r[k] = (s[0] * (*e[k])[0] + s[1] * (*e[k])[1] + s[2] * (*e[k])[2]) / L, v[k] = (s[3] * (*e[k])[0] + s[4] * (*e[k])[1] + s[5] * (*e[k])[2]) / L;
    const double c = a.closing / L;
    return {r[0] + 1 - mass_ratio(), r[1], r[2], (v[0] - c * r[0]) / w + r[1], (v[1] - c * r[1]) / w - r[0], (v[2] - c * r[2]) / w};
  }
};

// ---- multiple shooting --------------------------------------------------------------------------------------------------------------------------

struct Nodes {
  std::vector<double> times;
  std::vector<State> states;
  double position_gap = 0, velocity_gap = 0;  // the greatest left, m and m/s
  int iterations = 0;
  bool converged = false;
};
struct ShootingOptions {
  double length = 1e6, speed = 10;  // the sizes by which a change of position and one of velocity are weighed alike, m and m/s
  double gap = 1e-3;                // m, and as many parts of `speed` as it is of `length`
  int maximum_iterations = 30;
  dynamics::FlowOptions flow = PRECISION;
};
template <class Field>
inline Nodes close_gaps(const Field& field, const std::vector<double>& times, const std::vector<State>& guess, const ShootingOptions& o = {}) {
  if (times.size() < 2 || guess.size() != times.size()) throw std::invalid_argument("navigation::cislunar::close_gaps: two nodes or more, and a state for each");
  const std::size_t m = times.size() - 1;
  auto unit = [&](std::size_t i) { return i < 3 ? o.length : o.speed; };
  auto node = [&](const std::vector<double>& x, std::size_t k) { State s; for (std::size_t i = 0; i < 6; i++) s[i] = x[6 * k + i] * unit(i); return s; };
  std::vector<double> x0;
  for (const auto& s : guess) for (std::size_t i = 0; i < 6; i++) x0.push_back(s[i] / unit(i));
  auto gaps = [&](const std::vector<double>& x) {
    std::vector<double> g(6 * m);
    for (std::size_t k = 0; k < m; k++) {
      const auto e = dynamics::flow<6>(field, times[k], node(x, k), times[k + 1], o.flow).x;
      for (std::size_t i = 0; i < 6; i++) g[6 * k + i] = e[i] / unit(i) - x[6 * (k + 1) + i];
    }
    return g;
  };
  auto slope = [&](const std::vector<double>& x) {
    calx::linalg::Rectangular J(6 * m, 6 * (m + 1));
    for (std::size_t k = 0; k < m; k++) {
      const auto p = dynamics::transition<6>(field, times[k], node(x, k), times[k + 1], o.flow).phi;
      for (std::size_t i = 0; i < 6; i++) {
        for (std::size_t j = 0; j < 6; j++) J(6 * k + i, 6 * k + j) = p[i][j] * unit(j) / unit(i);
        J(6 * k + i, 6 * (k + 1) + i) = -1;
      }
    }
    return J;
  };
  calx::solvers::SystemOptions so;
  so.residual = o.gap / o.length;
  so.maximum_iterations = o.maximum_iterations;
  const auto s = calx::solvers::newton_system(gaps, slope, x0, so);
  Nodes n;
  n.times = times, n.converged = s.converged, n.iterations = s.iterations;
  for (std::size_t k = 0; k <= m; k++) n.states.push_back(node(s.x, k));
  for (std::size_t k = 0; k < s.residual.size(); k++) (k % 6 < 3 ? n.position_gap : n.velocity_gap) = std::max(k % 6 < 3 ? n.position_gap : n.velocity_gap, std::fabs(s.residual[k]) * unit(k % 6));
  return n;
}

// A periodic orbit of the restricted problem laid for so many turns from the instant t₀ on the true primaries, and its gaps closed.
// The orbit's time runs by the unit of a mean distance, or by what makes its period the one asked.
inline Nodes carry(const AmongBodies& field, const TurningFrame& frame, const mechanics::PeriodicOrbit& orbit, int turns, int nodes_per_turn, double t0 = 0, double period = 0, const ShootingOptions& o = {}) {
  if (field.centre.ephemeris != frame.smaller.ephemeris) throw std::invalid_argument("navigation::cislunar::carry: the field's centre must be the smaller primary");
  if (turns < 1 || nodes_per_turn < 1) throw std::invalid_argument("navigation::cislunar::carry: a turn and a node or more");
  const double P = period > 0 ? period : orbit.period * frame.unit_of_time();
  // Nodes at the middles of equal parts of the orbit's time, so that none lies at the crossing it is stated at, where a halo orbit is nearest the Moon and the arcs' derivatives are greatest.
  std::vector<mechanics::RotatingState> shape;
  std::vector<double> part;
  for (int k = 0; k < nodes_per_turn; k++) part.push_back(orbit.period * (k + 0.5) / nodes_per_turn);
  dynamics::flow_through<6>(mechanics::RestrictedThreeBody{frame.mass_ratio()}, 0, orbit.start, part, [&](std::size_t, double, const mechanics::RotatingState& q) { shape.push_back(q); }, {1e-13, 1e-13});
  std::vector<double> times;
  std::vector<State> guess;
  for (int k = 0; k <= turns * nodes_per_turn; k++) {
    const double t = t0 + P * (k + 0.5) / nodes_per_turn;
    times.push_back(t);
    guess.push_back(frame.about_smaller(field.epoch + t, shape[std::size_t(k % nodes_per_turn)]));
  }
  return close_gaps(field, times, guess, o);
}

// ---- aiming ----------------------------------------------------------------------------------------------------------------------------------------

struct Aim { Vec3 velocity{}; State arrival{}; double miss = 0; int iterations = 0; bool converged = false; };
// The velocity at (t₀, r₀) that brings a flight to r₁ at t₁, from a guess.
template <class Field>
inline Aim aim(const Field& field, double t0, const Vec3& r0, const Vec3& guess, double t1, const Vec3& r1, double within = 1e-2, const dynamics::FlowOptions& flow = PRECISION) {
  auto from = [&](const std::vector<double>& v) { return State{r0[0], r0[1], r0[2], v[0], v[1], v[2]}; };
  auto miss = [&](const std::vector<double>& v) {
    const auto e = dynamics::flow<6>(field, t0, from(v), t1, flow).x;
    return std::vector<double>{e[0] - r1[0], e[1] - r1[1], e[2] - r1[2]};
  };
  auto slope = [&](const std::vector<double>& v) {
    const auto p = dynamics::transition<6>(field, t0, from(v), t1, flow).phi;
    calx::linalg::Rectangular J(3, 3);
    for (std::size_t i = 0; i < 3; i++) for (std::size_t j = 0; j < 3; j++) J(i, j) = p[i][j + 3];
    return J;
  };
  calx::solvers::SystemOptions so;
  so.residual = within;
  const auto s = calx::solvers::newton_system(miss, slope, {guess[0], guess[1], guess[2]}, so);
  Aim a;
  a.velocity = {s.x[0], s.x[1], s.x[2]}, a.miss = s.norm, a.iterations = s.iterations, a.converged = s.converged;
  a.arrival = dynamics::flow<6>(field, t0, from(s.x), t1, flow).x;
  return a;
}

}  // namespace navigation::cislunar

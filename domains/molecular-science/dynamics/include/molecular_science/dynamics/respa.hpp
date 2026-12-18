// Unconstrained multiple time steps. Group fields depend on positions only.
// Frequencies count updates per outer step, ordered from slowest to fastest.
#pragma once
#include <molecular_science/dynamics/integrate.hpp>
#include <cmath>
#include <functional>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::dynamics {

struct ForceGroup {
  std::size_t frequency;
  std::function<Evaluation(const Positions&)> field;
  // Make this group's contribution the difference between its field and
  // the sum of all faster contributions at the same coordinates.
  bool subtract_faster = false;
};

struct RespaReport {
  Energy energy{};
  std::vector<std::size_t> calls;
  std::vector<double> potential; // effective contributions after subtraction
  double heat = 0;               // cumulative heat received by particles (kJ/mol)
  double effective_energy() const { return energy.total() - heat; }
};

struct Rescaling {
  double temperature; // kelvin
  double tau;         // kinetic relaxation time in ps
  bool fix_momentum = false;
};

struct ModeGroup {
  std::size_t frequency;
  double curvature; // effective signed k/m in ps^-2
};

// One outer step applied to a scalar (position, velocity) column.
struct HarmonicMap {
  double xx = 1, xv = 0, vx = 0, vv = 1;
  double half_trace() const { return .5 * xx + .5 * vv; }
  // Assumes the analytic unit determinant. A repeated root at +/-1 can
  // still have a Jordan block and linear growth.
  double spectral_radius() const {
    const double t = std::abs(half_trace());
    if (t <= 1) return 1;
    return t + std::sqrt(t - 1) * std::sqrt(t + 1);
  }
};

namespace detail {
template <class Groups>
void validate_schedule(const Groups& groups, double dt, std::size_t count) {
  if (groups.empty() || groups.front().frequency != 1 || !(dt > 0 && std::isfinite(dt)))
    throw std::invalid_argument("expected a positive outer step and first frequency one");
  std::size_t previous = 0;
  for (const auto& g : groups) {
    if (g.frequency <= previous || (previous && g.frequency % previous))
      throw std::invalid_argument("r-RESPA frequencies must be strictly increasing integer multiples");
    if (!(dt / g.frequency / 2 > 0)) throw std::invalid_argument("r-RESPA substep underflow");
    if (count > (std::numeric_limits<std::size_t>::max() - 1) / g.frequency)
      throw std::overflow_error("force evaluation count overflow");
    previous = g.frequency;
  }
}

inline HarmonicMap compose(HarmonicMap a, HarmonicMap b) {
  const HarmonicMap c{a.xx*b.xx + a.xv*b.vx, a.xx*b.xv + a.xv*b.vv,
                      a.vx*b.xx + a.vv*b.vx, a.vx*b.xv + a.vv*b.vv};
  if (!(std::isfinite(c.xx) && std::isfinite(c.xv) && std::isfinite(c.vx) && std::isfinite(c.vv)))
    throw std::overflow_error("unstable harmonic propagator");
  return c;
}

inline HarmonicMap repeat(HarmonicMap a, std::size_t count) {
  HarmonicMap result;
  while (count) {
    if (count % 2) result = compose(result, a);
    count /= 2;
    if (count) a = compose(a, a);
  }
  return result;
}

inline void validate_rescaling(double dt, Rescaling bath, std::size_t n) {
  if (!(dt > 0 && std::isfinite(dt) && bath.tau > 0 && std::isfinite(bath.tau)
        && bath.temperature > 0 && std::isfinite(bath.temperature)))
    throw std::invalid_argument("finite positive step, temperature and relaxation time required");
  if (bath.fix_momentum && n < 2) throw std::invalid_argument("need two atoms to fix momentum");
}

// Subtract the common velocity first so identical velocities give exactly
// zero, even with unequal masses. This case needs a fresh direction.
inline void project_translation(State& s) {
  const Vec3 reference = s.v.front();
  long double mass = 0, sum[3] = {};
  for (std::size_t i = 0; i < s.v.size(); ++i) {
    mass += s.masses[i];
    for (int k = 0; k < 3; ++k)
      sum[k] += (static_cast<long double>(s.v[i][k]) - reference[k]) * s.masses[i];
  }
  if (!std::isfinite(mass)) throw std::overflow_error("centre-of-mass projection overflow");
  for (auto& v : s.v)
    for (int k = 0; k < 3; ++k)
      v[k] = static_cast<double>((static_cast<long double>(v[k]) - reference[k]) - sum[k] / mass);
}

inline void check_internal_forces(const Positions& forces) {
  for (int k = 0; k < 3; ++k) {
    long double sum = 0, scale = 0;
    for (auto f : forces) {
      sum += f[k];
      scale += std::abs(f[k]);
    }
    if (std::abs(sum) > 1e-10L * scale)
      throw std::domain_error("fixed momentum requires translation-invariant force groups");
  }
}

// Bussi and Parrinello, Comput. Phys. Commun. 179 (2008), Eqs. 8-9.
// A single Gaussian fixes both the cross term in K' and the sign.
template <class Rng>
double rescale(State& s, double dt, Rescaling bath, Rng& rng) {
  const double before = kinetic(s);
  if (bath.fix_momentum) project_translation(s);
  const double k = bath.fix_momentum ? kinetic(s) : before;
  const double dof = 3. * (s.x.size() - std::size_t(bath.fix_momentum));
  const double ratio = dt / bath.tau;
  const double noise_temperature = -std::expm1(-ratio) * bath.temperature;
  if (k == 0) {
    s.v = maxwell(s.masses, noise_temperature, rng, false);
    if (bath.fix_momentum) project_translation(s);
  } else {
    const double scale = std::sqrt(.5 * gas_constant * noise_temperature);
    const double z = std::normal_distribution<double>{}(rng);
    const double chi = std::chi_squared_distribution<double>(dof - 1)(rng);
    const double parallel = std::exp(-.5 * ratio) * std::sqrt(k) + scale * z;
    const double radius = std::hypot(parallel, scale * std::sqrt(chi));
    const double alpha = std::copysign(radius / std::sqrt(k), parallel);
    for (auto& v : s.v) v *= alpha;
  }
  return kinetic(s) - before;
}

struct RespaSilent {
  void operator()(std::size_t, const State&, const RespaReport&) const {}
};

template <class Thermostat, class Observer>
RespaReport run_respa(State& s, const std::vector<ForceGroup>& groups, double dt, std::size_t count,
                      bool fix_momentum, Thermostat thermostat, Observer& observe) {
  validate_schedule(groups, dt, count);
  if (groups.back().subtract_faster) throw std::invalid_argument("no faster group to subtract");
  for (const auto& g : groups)
    if (!g.field) throw std::invalid_argument("empty force callback");
  s.validate();
  State next = s;
  if (fix_momentum) project_translation(next);

  std::vector<Evaluation> cache(groups.size());
  RespaReport report;
  report.calls.resize(groups.size());
  report.potential.resize(groups.size());

  // At either end of each group interval, all faster groups also end
  // an interval. Their cached evaluations have exactly the same x.
  auto refresh = [&](std::size_t i) {
    auto e = groups[i].field(std::as_const(next.x));
    geometry::check(e, next.x.size());
    if (fix_momentum) check_internal_forces(e.forces);
    if (groups[i].subtract_faster) {
      for (std::size_t j = i + 1; j < groups.size(); ++j) {
        e.energy -= cache[j].energy;
        e.virial -= cache[j].virial;
        for (std::size_t p = 0; p < next.x.size(); ++p) e.forces[p] -= cache[j].forces[p];
      }
      geometry::check(e, next.x.size());
    }
    ++report.calls[i];
    report.potential[i] = e.energy;
    cache[i] = std::move(e);
  };
  auto advance = [&](auto&& self, std::size_t i) -> void {
    const auto f = groups[i].frequency;
    const double h = dt / f;
    kick(next, cache[i], h / 2);
    if (i + 1 == groups.size()) {
      drift(next, h);
      next.validate();
    } else {
      const auto substeps = groups[i + 1].frequency / f;
      for (std::size_t j = 0; j < substeps; ++j) self(self, i + 1);
    }
    refresh(i);
    kick(next, cache[i], h / 2);
  };
  auto publish = [&](std::size_t step) {
    report.energy = {0, kinetic(next), 0};
    for (const auto& e : cache) {
      report.energy.potential += e.energy;
      report.energy.virial += e.virial;
    }
    if (!(std::isfinite(report.energy.total()) && std::isfinite(report.energy.virial)
          && std::isfinite(report.effective_energy())))
      throw std::overflow_error("r-RESPA energy overflow");
    std::swap(s, next);
    observe(step, std::as_const(s), std::as_const(report));
  };
  for (std::size_t i = groups.size(); i-- > 0;) refresh(i);
  publish(0);
  for (std::size_t i = 0; i < count; ++i) {
    next = s;
    next.time += dt;
    if (!std::isfinite(next.time) || !(next.time > s.time))
      throw std::overflow_error("outer step cannot advance the clock");
    report.heat += thermostat(next, dt / 2);
    advance(advance, 0);
    report.heat += thermostat(next, dt / 2);
    publish(i + 1);
  }
  return report;
}
} // namespace detail

// Independent linear stability diagnostic for a common scalar mode.
// A stable fast interval alone does not guarantee a stable outer step.
inline HarmonicMap harmonic_map(const std::vector<ModeGroup>& groups, double dt) {
  detail::validate_schedule(groups, dt, 1);
  HarmonicMap map{1, dt / groups.back().frequency, 0, 1};
  for (std::size_t i = groups.size(); i-- > 0;) {
    const auto [frequency, curvature] = groups[i];
    if (!std::isfinite(curvature)) throw std::invalid_argument("nonfinite mode curvature");
    const HarmonicMap impulse{1, 0, -(dt / frequency / 2) * curvature, 1};
    map = detail::compose(impulse, detail::compose(map, impulse));
    if (i) map = detail::repeat(map, frequency / groups[i - 1].frequency);
  }
  return map;
}

// One finite-time canonical stochastic velocity-rescaling transition.
// Time and positions are unchanged. Return heat delivered to the particles.
template <class Rng>
double velocity_rescale(State& s, double dt, Rescaling bath, Rng& rng) {
  detail::validate_rescaling(dt, bath, s.x.size());
  State next = s;
  const double heat = detail::rescale(next, dt, bath, rng);
  s.v.swap(next.v);
  return heat;
}

template <class Observer = detail::RespaSilent>
RespaReport respa(State& s, const std::vector<ForceGroup>& groups, double dt, std::size_t steps,
                  Observer&& observe = {}) {
  return detail::run_respa(s, groups, dt, steps, false, [](State&, double) { return 0.; }, observe);
}

template <class Rng, class Observer = detail::RespaSilent>
RespaReport thermal_respa(State& s, const std::vector<ForceGroup>& groups, double dt, std::size_t steps,
                          Rescaling bath, Rng& rng, Observer&& observe = {}) {
  detail::validate_rescaling(dt, bath, s.x.size());
  return detail::run_respa(s, groups, dt, steps, bath.fix_momentum,
                           [&](State& a, double h) { return detail::rescale(a, h, bath, rng); }, observe);
}
} // namespace molecular_science::dynamics

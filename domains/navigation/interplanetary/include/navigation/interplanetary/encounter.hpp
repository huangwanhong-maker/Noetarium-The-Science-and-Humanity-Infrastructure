// A massless body in a prescribed planetary ephemeris. Use Kepler drifts far from planets and
// full adaptive integrations for intervals flagged by a close-encounter screen. See encounter.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

#include <calx/integrators/dop853.hpp>
#include <calx/solvers/roots.hpp>
#include <navigation/interplanetary/transfers.hpp>
#include <physis/gravitation/post_newtonian.hpp>
#include <physis/mechanics/low_thrust.hpp>
#include <physis/mechanics/perturbations.hpp>

namespace navigation::interplanetary {

struct Perturber {
  Body body;
  double switch_radius;  // in the length units of the ephemeris
};

struct EncounterOptions {
  double step;  // maximum length of a regular interval (positive, even when going back)
  double beta = 0;  // fractional reduction of the inverse-square attraction by sunlight
  double light_speed = std::numeric_limits<double>::infinity();  // finite enables central Schwarzschild
  physis::dynamics::FlowOptions precision{1e-12, 1e-12};
};

struct Approach {
  double epoch = 0, distance = std::numeric_limits<double>::infinity(), speed = 0;
  bool refined = false;  // a zero of relative radial velocity on the adaptive dense interpolant
};

struct EncounterFlight {
  Motion end;
  std::vector<Approach> closest;  // in perturber order
  std::size_t regular = 0, adaptive = 0, adaptive_steps = 0, switches = 0;
};

inline EncounterFlight encounter_flight(const Planets& planets, const std::vector<Perturber>& bodies,
                                         Motion start, double t0, double t1, const EncounterOptions& o) {
  const double gm = planets.sun(), central = gm * (1 - o.beta);
  if (!(gm > 0 && std::isfinite(gm) && o.beta >= 0 && o.beta < 1 && o.light_speed > 0 && o.step > 0 &&
        std::isfinite(o.step) && std::isfinite(t1 - t0) && mechanics::norm(start.position) > 0 &&
        std::isfinite(mechanics::norm(start.position)) && std::isfinite(mechanics::norm(start.velocity)) &&
        o.precision.absolute > 0 && o.precision.relative >= 0 && o.precision.maximum_step > 0))
    throw std::invalid_argument("invalid encounter scales, field, epochs or initial state");
  for (const auto& b : bodies)
    if (!(b.body.gm > 0 && std::isfinite(b.body.gm) && b.switch_radius > 0 && std::isfinite(b.switch_radius)))
      throw std::invalid_argument("invalid encounter mass or switch radius");
  const double span = t1 - t0;
  const double count = std::ceil(std::abs(span) / o.step);
  if (count >= static_cast<double>(std::numeric_limits<std::size_t>::max()))
    throw std::invalid_argument("too many encounter steps");
  const auto intervals = static_cast<std::size_t>(count);
  EncounterFlight result{start, std::vector<Approach>(bodies.size())};
  auto relative = [&](std::size_t i, double t, const Motion& x) {
    const auto p = planets(bodies[i].body,t);
    return Motion{x.position - p.position, x.velocity - p.velocity};
  };
  auto record = [&](std::size_t i, double t, const Motion& x, bool refined) {
    const auto y = relative(i,t,x);
    const double distance = mechanics::norm(y.position);
    if (!(distance > 0 && std::isfinite(distance))) throw std::domain_error("singular planetary encounter");
    auto& best = result.closest[i];
    if (distance < best.distance) best = {t, distance, mechanics::norm(y.velocity), refined};
  };
  auto tide = [&](double t, const Vec3& r) {
    Vec3 a{};
    for (const auto& b : bodies) {
      const Vec3 p = planets(b.body,t).position, d = p - r;
      const double s = mechanics::norm(p), separation = mechanics::norm(d);
      if (!(s > 0 && separation > 0)) throw std::domain_error("coincident point masses");
      // The cancellation-safe tide for a distant perturber loses precision when the
      // spacecraft approaches that perturber. In that regime use the direct difference.
      if (separation < 0.1 * s)
        a = a + b.body.gm * ((1 / (separation*separation*separation)) * d - (1 / (s*s*s)) * p);
      else a = a + mechanics::third_body_acceleration(r,p,b.body.gm);
    }
    return a;
  };
  auto correction = [&](const Vec3& r, const Vec3& v) {
    return std::isfinite(o.light_speed) ? physis::gravitation::relativistic_acceleration(r,v,gm,o.light_speed) : Vec3{};
  };
  auto kick = [&](const Motion& x, double t, double dt) {
    const auto v = x.velocity + dt * tide(t,x.position);
    if (!std::isfinite(o.light_speed)) return v;
    // Implicit midpoint for the velocity-dependent weak-field kick.
    Vec3 y = v;
    for (int j = 0; j < 16; ++j) {
      const auto w = v + dt * correction(x.position, 0.5 * (x.velocity + y));
      if (mechanics::norm(w-y) <= 1e-14 * std::max(1.0, mechanics::norm(w))) return w;
      y = w;
    }
    throw std::runtime_error("relativistic kick did not converge");
  };
  auto sweeps = [](const Vec3& r, const Vec3& delta, double radius) {
    const double n = mechanics::dot(delta,delta);
    const double f = n == 0 ? 0 : std::clamp(-mechanics::dot(r,delta) / n, 0.0, 1.0);
    return mechanics::norm(r + f * delta) <= radius;
  };
  using State = mechanics::State6;
  auto motion = [](const State& x) { return Motion{mechanics::position(x),mechanics::velocity(x)}; };
  auto field = [&](double t, const State& x, State& dx) {
    const auto [r,v] = motion(x);
    dx = mechanics::join(v, mechanics::central_acceleration(r,central) + tide(t,r) + correction(r,v));
  };
  for (std::size_t i = 0; i < bodies.size(); ++i) record(i,t0,start,false);
  bool previous = false;
  double t = t0;
  for (std::size_t k = 0; k < intervals; ++k) {
    const double end = std::lerp(t0,t1,static_cast<double>(k+1) / intervals), h = end - t;
    if (h == 0) throw std::invalid_argument("step smaller than epoch resolution");
    const auto x = result.end;
    bool near = false;
    for (std::size_t i = 0; i < bodies.size(); ++i) {
      const auto y = relative(i,t,x);
      if (sweeps(y.position, h * y.velocity, bodies[i].switch_radius)) { near = true; break; }
    }
    if (!near) {
      // Check the candidate from both ends before committing either kick.
      const auto [r,v] = mechanics::propagate(x.position,kick(x,t,h/2),h,central);
      Motion next{r,v};
      for (std::size_t i = 0; i < bodies.size(); ++i) {
        const auto a = relative(i,t,x), b = relative(i,end,next);
        if (sweeps(a.position,b.position-a.position,bodies[i].switch_radius)) { near = true; break; }
      }
      if (!near) {
        next.velocity = kick(next,end,h/2);
        for (std::size_t i = 0; i < bodies.size(); ++i) {
          const auto y = relative(i,end,next);
          if (sweeps(y.position, -h * y.velocity, bodies[i].switch_radius)) { near = true; break; }
        }
        if (!near) result.end = next;
      }
    }
    if (k && near != previous) ++result.switches;
    previous = near;
    if (near) {
      ++result.adaptive;
      const auto solve = calx::integrators::dop853<6>(field,t,mechanics::join(x.position,x.velocity),end,o.precision,
        [&](const auto& step) {
          for (std::size_t i = 0; i < bodies.size(); ++i) {
            auto radial = [&](double time, const State& z) {
              const auto y = relative(i,time,motion(z));
              return mechanics::dot(y.position,y.velocity);
            };
            const double a = radial(step.t0,step.x0), b = radial(step.t1,step.x1);
            if (std::copysign(1.0,h) * a < 0 && std::copysign(1.0,h) * b >= 0) {
              const auto root = calx::solvers::brent([&](double time) { return radial(time,step.at(time)); },
                                      std::min(step.t0,step.t1),std::max(step.t0,step.t1));
              if (!root.converged) throw std::runtime_error("unresolved encounter minimum");
              record(i,root.x,motion(step.at(root.x)),true);
            }
            record(i,step.t1,motion(step.x1),false);
          }
          return true;
        });
      result.end = motion(solve.x);
      result.adaptive_steps += solve.accepted;
    } else {
      ++result.regular;
      for (std::size_t i = 0; i < bodies.size(); ++i) record(i,end,result.end,false);
    }
    t = end;
  }
  return result;
}

}  // namespace navigation::interplanetary

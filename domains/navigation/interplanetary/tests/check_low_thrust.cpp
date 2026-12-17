// Piecewise constant finite thrust, mass accounting, two-sided matching and independent replay.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/verification/check.hpp>
#include <metrology/time/scales.hpp>
#include <navigation/interplanetary/low_thrust.hpp>

using namespace navigation::interplanetary;
using astronomy::ephemerides::BODIES;
using mechanics::norm;
namespace mt = metrology::time;

static bool invalid(auto operation) {
  try { operation(); }
  catch (const std::invalid_argument&) { return true; }
  return false;
}

// Independent forward propagation in modified equinoctial elements using Gauss's equations.
// Integrate mass as a seventh state instead of reading the boundary masses of the Cartesian solver.
static Motion equinoctial_replay(const Motion& from, double gm, const ElectricPropulsion& p, const PoweredLeg& plan) {
  using State = std::array<double, 7>;
  const auto start = mechanics::equinoctial(from.position, from.velocity, gm);
  State x{start.p,start.f,start.g,start.h,start.k,start.L,p.initial_mass};
  auto orbit = [](const State& y) { return mechanics::Equinoctial{y[0],y[1],y[2],y[3],y[4],y[5]}; };
  for (const auto& u : plan.throttle) {
    auto field = [&](double, const State& y) {
      const auto q = orbit(y);
      const auto [r,v] = mechanics::state(q,gm);
      const auto axes = mechanics::orbit_frame(mechanics::OrbitFrame::rtn, r, v, gm).r;
      const auto a = physis::geometry::transpose(axes) * ((p.max_thrust / y[6]) * u);
      const auto d = mechanics::equinoctial_rates(q,a,gm);
      return State{d.p,d.f,d.g,d.h,d.k,d.L,-p.max_thrust * norm(u) / p.exhaust_speed};
    };
    x = physis::dynamics::flow<7>(field,0,x,plan.duration / plan.throttle.size(),{1e-14,1e-13}).x;
  }
  const auto [r,v] = mechanics::state(orbit(x),gm);
  return {r,v};
}

static void check_transfer(calx::verification::Suite& s, const Motion& start, const Motion& target, double gm,
                           const ElectricPropulsion& p, const LowThrustSolution& solution) {
  const auto& leg = solution.leg;
  s.require("two-sided solve converged", solution.converged);
  s.check("position gap at match", norm(leg.match_error.position), 0.5, "m");
  s.check("velocity gap at match", norm(leg.match_error.velocity), 1e-7, "m/s");
  s.check("position error at arrival", norm(leg.arrival_error.position), 1.5, "m");
  s.check("velocity error at arrival", norm(leg.arrival_error.velocity), 3e-7, "m/s");
  const auto replay = equinoctial_replay(start,gm,p,leg);
  s.check("arrival by Gauss's equations, position", norm(replay.position - target.position), 2.0, "m");
  s.check("arrival by Gauss's equations, velocity", norm(replay.velocity - target.velocity), 4e-7, "m/s");
  double peak = 0, impulse = 0;
  for (const auto& u : leg.throttle) {
    peak = std::max(peak, norm(u));
    impulse += norm(u) * p.max_thrust * leg.duration / leg.throttle.size();
  }
  s.check("propellant from the schedule's total impulse", impulse / p.exhaust_speed - leg.propellant(), 1e-9, "kg");
  s.require("throttle and mass limits respected at every segment", peak <= 1 && leg.mass.back() >= p.dry_mass &&
            std::is_sorted(leg.mass.rbegin(),leg.mass.rend()) && leg.path.size() == leg.throttle.size() + 1);
  s.require("projected correction reduces fuel while retaining closure",
            solution.improvements > 0 && leg.propellant() < solution.initial_propellant);
}

int main() {
  calx::verification::Suite s;
  const double gm = BODIES[0].gm, a = 149597870700.0, b = 1.524 * a, v = std::sqrt(gm/b);
  const Motion start{{a,0,0},{0,std::sqrt(gm/a),0}}, target{{-b,0,0},{0,-v*std::cos(0.025),v*std::sin(0.025)}};
  const ElectricPropulsion engine{1000,500,0.8,32000};
  {
    const double dt = 116 * DAY;
    const auto [r,w] = mechanics::propagate(start.position,start.velocity,dt,gm);
    const auto coast = powered_leg(start,{r,w},gm,dt,engine,std::vector<Vec3>(7));
    s.check("coast follows Kepler's conic", norm(coast.arrival_error.position), 0.25, "m");
    s.check("odd grid coasting velocity gap", norm(coast.match_error.velocity), 1e-7, "m/s");
    s.check("coast uses no fuel", coast.propellant(), 0);
    // Uniform thrust with negligible solar gravity. Integrate the rocket equation analytically.
    constexpr double t = 1e6;
    const double rate = engine.max_thrust / engine.exhaust_speed, left = engine.initial_mass - rate*t;
    const double dv = engine.exhaust_speed * std::log1p(rate * t / left);
    const double distance = engine.exhaust_speed * t - left / rate * dv;
    const auto run = powered_leg({{1e10,0,0},{}},{{1e10,distance,0},{0,dv,0}},1,t,engine,{{0,1,0}});
    s.check("constant force, displacement", norm(run.arrival_error.position), 1e-4, "m");
    s.check("constant force, velocity", norm(run.arrival_error.velocity), 1e-10, "m/s");
    s.check("integrated thrust acceleration", run.delta_v() - dv, 1e-10, "m/s");
    s.require("excess throttle rejected", invalid([&] { powered_leg(start,target,gm,dt,engine,{{1,0.01,0}}); }));
    s.require("dry mass protected", invalid([&] { powered_leg(start,target,gm,300*DAY,engine,{{1,0,0}}); }));
    s.require("nonpositive exhaust rejected", invalid([&] { low_thrust(start,target,gm,dt,{1000,500,0.8,0}); }));
    s.require("empty schedule rejected", invalid([&] { powered_leg(start,target,gm,dt,engine,{}); }));
    const auto fail = low_thrust(start,target,gm,dt,{1000,1000,0.8,32000});
    s.require("no available propellant, missed rendezvous reported", !fail.converged && fail.leg.propellant() == 0);
  }
  const LowThrustOptions o{12,16,2,1e-11};
  const auto trial = low_thrust(start,target,gm,280*DAY,engine,o);
  check_transfer(s,start,target,gm,engine,trial);
  const char* env = std::getenv("SCIENCE_CACHE");
  const std::string path = (env ? std::string(env) : std::string(NAVIGATION_ROOT "/../../data/cache")) + "/jpl-de440s/de440s.bsp";
  if (!std::filesystem::exists(path)) {
    s.skip("Earth–Mars rendezvous needs jpl-de440s in the data cache");
    return s.done();
  }
  const Planets planets(std::make_shared<const astronomy::ephemerides::Spk>(astronomy::ephemerides::Spk::read(path)));
  const mt::TimeScales ts(mt::LeapSeconds::built_in(), nullptr, mt::Ut1Policy::approximate);
  const double depart = ts.instant(mt::calendar_to_jd(2020,7,1), mt::Scale::UTC).ephemeris_seconds(), arrive = depart + 280*DAY;
  const auto& earth = BODIES[3];
  const auto& mars = BODIES[5];
  const ElectricPropulsion electric{1000,500,0.6,32000};
  const auto real = low_thrust(planets,earth,mars,depart,arrive,electric,o);
  s.require("DE440s Earth–Mars model, propellant below 220 kg", real.leg.propellant() > 0 && real.leg.propellant() < 220,
            std::to_string(real.leg.propellant()) + " kg");
  check_transfer(s,planets(earth,depart),planets(mars,arrive),gm,electric,real);
  s.require("out-of-order epochs rejected", invalid([&] { low_thrust(planets,earth,mars,arrive,depart,electric); }));
  return s.done();
}

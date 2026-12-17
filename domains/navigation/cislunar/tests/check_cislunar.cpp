// Checks of navigation/cislunar: the field about the Moon against the same flight about the Earth, and against the Moon's own motion; the turning frame there and back; the 9:2 near-rectilinear halo orbit carried for
// months on the true Earth, Moon and Sun, its gaps closed, its height over the Moon and its period as its planners give them; a flight to the Moon aimed from a patched conic.

#include <cstdlib>
#include <filesystem>

#include <calx/verification/check.hpp>
#include <metrology/time/scales.hpp>
#include <navigation/cislunar/ephemeris.hpp>
#include <navigation/cislunar/stationkeeping.hpp>
#include <navigation/interplanetary/transfers.hpp>

using namespace navigation::cislunar;
namespace mt = metrology::time;
using calx::verification::relative;
constexpr double DAY = 86400;

int main() {
  calx::verification::Suite s;
  const char* env = std::getenv("SCIENCE_CACHE");
  const std::string path = (env ? std::string(env) : std::string(NAVIGATION_ROOT "/../../data/cache")) + "/jpl-de440s/de440s.bsp";
  if (!std::filesystem::exists(path)) {
    s.skip("the JPL ephemeris DE440s is not in the data library's cache (python data/acquisition/fetch.py jpl-de440s)");
    return s.done();
  }
  const auto spk = std::make_shared<const astronomy::ephemerides::Spk>(astronomy::ephemerides::Spk::read(path));
  const mt::TimeScales ts(mt::LeapSeconds::built_in(), nullptr, mt::Ut1Policy::approximate);
  const double epoch = ts.instant(mt::calendar_to_jd(2027, 3, 1), mt::Scale::UTC).ephemeris_seconds();
  const std::vector<Body> all{BODIES[0], BODIES[1], BODIES[2], BODIES[5], BODIES[6], BODIES[7]};
  auto with = [&](const Body& centre, std::vector<Body> others) {
    AmongBodies f;
    f.ephemeris = spk, f.epoch = epoch, f.centre = centre, f.others = std::move(others);
    return f;
  };
  auto about = [&](int body, int centre, double t) { const auto q = spk->state(body, centre, epoch + t); return State{q.position[0], q.position[1], q.position[2], q.velocity[0], q.velocity[1], q.velocity[2]}; };
  auto apart = [](const State& a, const State& b) { return std::hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]); };
  {
    // The same flight from two centres, each carried as DE440 carries it: they differ by what the ephemeris's bodies feel and this field's do not (their figures, the tides, relativity).
    auto m = all, e = all;
    m.push_back(BODIES[3]), e.push_back(BODIES[4]);
    const State x{60e6, 10e6, -30e6, 120, 200, 50};
    const auto moon = about(301, 399, 0), later = about(301, 399, 5 * DAY);
    State y;
    for (std::size_t i = 0; i < 6; i++) y[i] = x[i] + moon[i];
    auto a = dynamics::flow<6>(with(BODIES[4], m), 0, x, 5 * DAY, PRECISION).x;
    const auto b = dynamics::flow<6>(with(BODIES[3], e), 0, y, 5 * DAY, PRECISION).x;
    for (std::size_t i = 0; i < 6; i++) a[i] += later[i];
    s.check("a flight near the Moon for five days, from two centres", apart(a, b), 300, "m");
    // The Moon's own motion is one of this field: a body with its mass added to the centre's.
    auto f = with(BODIES[3], all);
    f.centre.gm += BODIES[4].gm;
    s.check("  the Moon carried by it for a month, against DE440", apart(dynamics::flow<6>(f, 0, moon, 27 * DAY, PRECISION).x, about(301, 399, 27 * DAY)) / 1e3, 20, "km");
  }
  const TurningFrame frame{spk};
  {
    const mechanics::RotatingState q{1.02, 0.03, -0.18, 0.01, -0.1, 0.02};
    const auto b = frame.turning(epoch, frame.about_smaller(epoch, q));
    double d = 0;
    for (std::size_t i = 0; i < 6; i++) d = std::max(d, std::fabs(b[i] - q[i]));
    s.check("the turning frame, there and back", d, 1e-14);
    // Its velocities are derivatives: a place at rest in the frame, at two instants.
    const mechanics::RotatingState rest{1.02, 0.03, -0.18, 0, 0, 0};
    const auto u = frame.about_smaller(epoch - 30, rest), w = frame.about_smaller(epoch + 30, rest), v = frame.about_smaller(epoch, rest);
    s.check("  its velocities are the places' derivatives (but for the slow turning of the Moon's plane)", std::hypot((w[0] - u[0]) / 60 - v[3], (w[1] - u[1]) / 60 - v[4], (w[2] - u[2]) / 60 - v[5]), 1.0, "m/s");
  }
  {
    // The 9:2 orbit, nine turns in two synodic months, for 36 turns.
    const double mu = frame.mass_ratio(), period = 2 * 29.530589 * DAY / 9;
    const auto family = mechanics::halo_family(mu, 2, true, 400, 0.008, [](const mechanics::PeriodicOrbit& q) { return q.period < 1.45; });
    mechanics::Held h;
    h.kind = mechanics::Held::period, h.value = period / frame.unit_of_time();
    const auto orbit = mechanics::family_member(mu, family.orbits, h);
    s.require("the 9:2 orbit of the restricted problem", orbit.has_value());
    if (orbit) {
      const auto f = with(BODIES[4], {BODIES[3], BODIES[0], BODIES[6], BODIES[2]});
      const int turns = 36, each = 4;
      const auto n = carry(f, frame, *orbit, turns, each, 0, period);
      s.require("carried for 36 turns, 236 days, on the true Earth, Moon and Sun", n.converged, std::to_string(n.iterations) + " steps, gaps " + std::to_string(n.position_gap * 1e3) + " mm, " + std::to_string(n.velocity_gap * 1e6) + " µm/s");
      // Each passage by the Moon.
      std::vector<double> low, high, when;
      for (std::size_t k = 0; k + 1 < n.times.size(); k++) {
        std::vector<double> t;
        for (int q = 0; q <= 400; q++) t.push_back(n.times[k] + (n.times[k + 1] - n.times[k]) * q / 400);
        std::vector<double> r;
        dynamics::flow_through<6>(f, t[0], n.states[k], t, [&](std::size_t, double, const State& x) { r.push_back(std::hypot(x[0], x[1], x[2])); }, PRECISION);
        for (std::size_t q = 1; q + 1 < r.size(); q++) {
          if (r[q] < r[q - 1] && r[q] <= r[q + 1]) low.push_back(r[q] / 1e3), when.push_back(t[q]);
          if (r[q] > r[q - 1] && r[q] >= r[q + 1]) high.push_back(r[q] / 1e3);
        }
      }
      const auto [a, b] = std::minmax_element(low.begin(), low.end());
      const auto [c, d] = std::minmax_element(high.begin(), high.end());
      double mean = 0;
      for (double x : low) mean += x / double(low.size());
      s.check("  its perilunes 3,250 km from the Moon's centre in the mean, as the periodic orbit's", mean - 3250, 150, "km");
      s.require("  each a thousand kilometres clear of the ground, its apolunes between 69,000 and 73,000 km", *a > 2737 && *b < 4000 && *c > 69000 && *d < 73000,
                std::to_string(*a) + " to " + std::to_string(*b) + ", " + std::to_string(*c) + " to " + std::to_string(*d) + " km; " + std::to_string(low.size()) + " passages");
      s.check("  its turns last 6.562 days on the whole", (when.back() - when.front()) / double(when.size() - 1) / DAY - period / DAY, 0.01, "days");
      double off = 0;
      for (std::size_t k = 0; k < n.states.size(); k++) {
        const auto q = frame.turning(epoch + n.times[k], n.states[k]), p = frame.turning(epoch + n.times[k % each], n.states[k % each]);
        off = std::max(off, std::hypot(q[0] - p[0], q[1] - p[1], q[2] - p[2]));
      }
      s.require("  it keeps its shape in the turning frame, to a tenth of the distance", off < 0.1, std::to_string(off));
      // The periodic orbit's own state flown alone, from apolune to apolune.
      const auto far = dynamics::flow<6>(mechanics::RestrictedThreeBody{mu}, 0, orbit->start, orbit->period / 2).x;
      State x = frame.about_smaller(epoch, far);
      int kept = 0;
      for (; kept < turns; kept++) {
        x = dynamics::flow<6>(f, kept * period, x, (kept + 1) * period, PRECISION).x;
        const auto q = frame.turning(epoch + (kept + 1) * period, x);
        if (std::hypot(q[0] - far[0], q[1] - far[1], q[2] - far[2]) > 0.1) break;
      }
      s.require("  where the periodic orbit's own state, flown alone, leaves it within a few turns", kept < 8, "it keeps it for " + std::to_string(kept));
      // A quarter of a turn joined through two nodes is one flight.
      const auto e = dynamics::flow<6>(f, n.times[0], n.states[0], n.times[2], PRECISION).x;
      s.check("  and is one flight through its nodes", apart(e, n.states[2]), 2, "m");
      // Reuse the first four turns as a time-dependent tracking reference.
      // Fly an initial 100 m displacement twice, once with ideal state feedback.
      Nodes segment;
      segment.times.assign(n.times.begin(), n.times.begin() + 4 * each + 1);
      segment.states.assign(n.states.begin(), n.states.begin() + 4 * each + 1);
      const auto plan = stationkeeping(f, segment, {100, 0.002, 0.005});
      State controlled = segment.states.front();
      controlled[0] += 100;
      State drifting = controlled;
      double cost = 0;
      for (std::size_t k = 0; k < plan.corrections.size(); ++k) {
        const auto dv = plan.corrections[k].command(controlled);
        cost += mechanics::norm(dv);
        for (std::size_t i = 0; i < 3; ++i) controlled[i + 3] += dv[i];
        controlled = dynamics::flow<6>(f, plan.times[k], controlled, plan.times[k + 1], PRECISION).x;
        drifting = dynamics::flow<6>(f, plan.times[k], drifting, plan.times[k + 1], PRECISION).x;
      }
      const double miss = apart(controlled, segment.states.back()), free_miss = apart(drifting, segment.states.back());
      s.check("  DE440, final position error after feedback", miss, 1, "m");
      s.require("  feedback reduces final position error by at least two orders", 100 * miss < free_miss);
      s.check("  total impulse after a 100 m initial offset", cost, 0.05, "m/s");
    }
  }
  {
    // To the Moon in three and a half days: Lambert's velocity about the Earth, alone, misses; aimed in the field it arrives.
    const auto f = with(BODIES[3], {BODIES[4], BODIES[0]});
    const double T = 3.5 * DAY;
    const auto a = frame.axes(epoch + T);
    const auto moon = about(301, 399, T);
    // A place 6,000 km this side of the Moon's path, and a start 163° before it in the Moon's plane, 300 km up.
    Vec3 target, start;
    const double q = -163 * std::numbers::pi / 180, r = 6678e3;
    for (std::size_t i = 0; i < 3; i++) target[i] = moon[i] - 6000e3 * a.y[i], start[i] = r * (std::cos(q) * a.x[i] + std::sin(q) * a.y[i]);
    const auto l = mechanics::lambert(start, target, T, BODIES[3].gm, mechanics::Sense::prograde, a.z);
    const auto alone = dynamics::flow<6>(f, 0, {start[0], start[1], start[2], l.v1[0], l.v1[1], l.v1[2]}, T, PRECISION).x;
    const auto g = aim(f, 0, start, l.v1, T, target);
    s.require("a flight to the Moon, aimed", g.converged, std::to_string(g.iterations) + " steps; the conic alone missed by " + std::to_string(std::hypot(alone[0] - target[0], alone[1] - target[1], alone[2] - target[2]) / 1e3) + " km");
    const double circular = std::sqrt(BODIES[3].gm / r);
    const Vec3 turn = mechanics::cross(a.z, start);
    double dv = 0;
    for (std::size_t i = 0; i < 3; i++) dv += std::pow(g.velocity[i] - circular * turn[i] / r, 2);
    s.require("  leaving a parking orbit for some 3.1 to 3.4 km/s", std::sqrt(dv) > 3050 && std::sqrt(dv) < 3400, std::to_string(std::sqrt(dv)) + " m/s");
  }
  return s.done();
}

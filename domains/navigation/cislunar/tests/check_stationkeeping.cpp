#include <navigation/cislunar/stationkeeping.hpp>
#include <calx/verification/check.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

using namespace navigation::cislunar;
template<class F> bool refuses(F f) {
  try { f(); } catch (const std::invalid_argument&) { return true; }
  return false;
}

int main() {
  calx::verification::Suite s;
  auto coast = []<class T>(double, const std::array<T, 6>& x) {
    return std::array<T, 6>{x[3], x[4], x[5], T(0), T(0), T(0)};
  };
  Nodes path;
  path.times = {2, 4};
  path.states = {State{}, State{3, 0, 0, 1, 0, 0}};
  const auto plan = stationkeeping(coast, path, {1, 1, 1});
  const auto& first = plan.corrections.front();
  // min (x+2(v+u)-3)² + (v+u-1)² + u².
  s.check("one arc, feedforward", first.bias[0] - 7.0/6, 5e-14);
  s.check("one arc, position gain", first.gain[0][0] - 1.0/3, 5e-14);
  s.check("one arc, velocity gain", first.gain[0][3] - 5.0/6, 5e-14);
  s.check("command sign", first.command({1, 0, 0, 2, 0, 0})[0] + 5.0/6, 5e-14);

  TrackingNoise noise;
  noise.initial_sigma[0] = 3;
  noise.estimate_sigma[3] = 0.6;
  noise.execution_sigma[0] = 0.2;
  const auto p = tracking_covariance(plan, noise).back();
  // Final response to the three independent 1-sigma perturbations is
  // (1,-1), (-1,-0.5), (0.4,0.2) in the (x,vx) plane.
  s.check("variance after a burn", p[0][0] - 2.16, 5e-14);
  s.check("induced position-velocity covariance", p[0][3] + 0.42, 5e-14);
  s.check("velocity variance", p[3][3] - 1.29, 5e-14);
  s.require("cross-covariance symmetry", p[3][0] == p[0][3]);
  noise.execution_sigma[1] = -1;
  s.require("negative dispersion refused", refuses([&] { tracking_covariance(plan, noise); }));

  // Independently minimise the complete two-burn cost. With unit intervals
  // and unit weights the normal matrix is [[8,3],[3,3]].
  path.times = {0, 1, 2};
  path.states = {State{}, State{1, 0, 0, 2, 0, 0}, State{4, 0, 0, 3, 0, 0}};
  const auto two = stationkeeping(coast, path, {1, 1, 1});
  const double u = two.corrections[0].command({})[0];
  const double v = two.corrections[1].command({u, 0, 0, u, 0, 0})[0];
  s.check("joint optimum first component", 8 * u + 3 * v - 14, 2e-13);
  s.check("joint optimum second component", 3 * u + 3 * v - 7, 2e-13);
  s.require("invalid penalty refused", refuses([&] { stationkeeping(coast, path, {0, 1, 1}); }));
  path.times[1] = 0;
  s.require("repeated epoch refused", refuses([&] { stationkeeping(coast, path, {1, 1, 1}); }));
  path.times.pop_back();
  s.require("missing epoch refused", refuses([&] { stationkeeping(coast, path, {1, 1, 1}); }));

  // Two revolutions about Earth-Moon L1, tested by nonlinear propagation.
  const double mu = BODIES[4].gm / (BODIES[3].gm + BODIES[4].gm);
  const mechanics::RestrictedThreeBody field{mu};
  const auto family = mechanics::lyapunov_family(mu, 1, 1, 0.004);
  if (!s.require("periodic reference found", !family.empty())) return s.done();
  const auto& orbit = family.front();
  Nodes reference;
  constexpr int each = 16;
  for (int i = 0; i <= 2 * each; ++i) {
    reference.times.push_back(i * orbit.period / each);
    const int phase = i % each;
    reference.states.push_back(phase == 0 ? orbit.start :
        dynamics::flow<6>(field, 0, orbit.start, phase * orbit.period / each, PRECISION).x);
  }
  const auto control = stationkeeping(field, reference, {1e-6, 5e-6, 1e-5});
  State x = orbit.start;
  x[0] += 1e-7;
  x[2] -= 2e-8;
  const auto free = dynamics::flow<6>(field, 0, x, orbit.period, PRECISION).x;
  const auto distance = [](const State& a, const State& b) { return std::hypot(a[0]-b[0], a[1]-b[1], a[2]-b[2]); };
  double cost = 0, worst = 0;
  for (std::size_t k = 0; k < control.corrections.size(); ++k) {
    const auto dv = control.corrections[k].command(x);
    cost += mechanics::norm(dv);
    for (std::size_t j = 0; j < 3; ++j) x[3+j] += dv[j];
    x = dynamics::flow<6>(field, control.times[k], x, control.times[k+1], PRECISION).x;
    worst = std::max(worst, distance(x, reference.states[k+1]));
  }
  s.require("uncontrolled error grows by three orders in a turn", distance(free, orbit.start) > 1e-4);
  s.check("controlled maximum error at arrivals", worst, 1e-7);
  s.check("controlled final error after two turns", distance(x, orbit.start), 1e-10);
  s.check("sum of impulses in canonical speed units", cost, 3e-6);
  return s.done();
}

#include <hydrology/inflow/operation.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <numeric>

namespace {
using namespace hydrology::inflow;
using calx::verification::Suite;
using Series = std::vector<double>;
constexpr double bad = std::numeric_limits<double>::quiet_NaN();

template <class E = std::invalid_argument, class F> bool rejects(F f) {
  try {
    f();
  } catch (const E&) {
    return true;
  }
  return false;
}
void climatology(Suite& s) {
  constexpr std::array<double, 8> x{1, 100, 2, 80, 3, 90, 4, 60};
  auto model = fit(x, 2, 2, 0);
  s.require("dimensions", model.periods() == 2 && model.states() == 2);
  s.require("cuts", model.thresholds(0)[0] == 2 && model.thresholds(1)[0] == 80);
  s.require("right closed", model.previous(0, 80) == 0 && model.previous(0, 81) == 1);
  s.require("predecessor at seasonal seam", model.forecast(0, 81).size() == 2 && model.forecast(0, 81)[1].inflow_m3 == 4);
  s.require("first sample has no predecessor",
            model.forecast(0, 70).size() == 1 && model.forecast(0, 70)[0].inflow_m3 == 3);
  s.require("within season", model.forecast(1, 2)[1].inflow_m3 == 80);
  const auto smooth = fit(x, 2, 2, 1);
  s.check("shrink absent", smooth.row(0, 0)[0].probability - 1. / 6, 1e-14);
  s.check("shrink present", smooth.row(0, 0)[1].probability - 2. / 3, 1e-14);
  s.require("support includes all climatological branches", smooth.row(0, 1).size() == 3);
  s.check("unconditional mean", score(fit(x, 2, 1, 0).row(0, 0), 0).mean_m3 - 3, 1e-14);
  auto tied = fit(Series{3, 1, 3, 2, 3, 3, 3, 4}, 2, 3, 0);
  s.check("empty class reverts to marginal", score(tied.row(1, 1), 0).mean_m3 - 2.5, 1e-13);
  auto odd = fit(Series{9, 5, 3, 7, 2}, 1, 3, 0);
  s.require("nondivisible quantiles", odd.thresholds(0)[0] == 3 && odd.thresholds(0)[1] == 7);
}

void forecast_checks(Suite& s) {
  Forecast f{{10, .2, 0}, {1, .5, 0}, {4, .3, 0}, {99., 0., 0}};
  for (double y : {0., 1., 3., 4., 6., 10., 87., 120.}) {
    auto result = score(f, y);
    double brute = 0;
    for (auto a : f) {
      brute += a.probability * std::abs(a.inflow_m3 - y);
      for (auto b : f)
        brute -= .5 * a.probability * b.probability * std::abs(a.inflow_m3 - b.inflow_m3);
    }
    s.check("CRPS energy identity", result.crps_m3 - brute, 1e-12);
    s.check("forecast mean", result.mean_m3 - 3.7, 1e-13);
  }
  s.require("point mass absolute error", score(Forecast{{3., 1., 0}}, 5.).crps_m3 == 2);
  s.check("duplicated member", score(Forecast{{1, .25, 0}, {1, .25, 0}, {3, .5, 0}}, 2).crps_m3 - .5, 1e-15);
  const auto band = interval(f, 12., .6);
  s.require("left and right discrete quantiles", band.lower_m3 == 1 && band.upper_m3 == 4);
  s.require("coverage", !band.covered);
  s.check("attained forecast mass", band.forecast_mass - .8, 1e-14);
  s.check("miss penalty", band.score_m3 - 43, 1e-12);
  const auto inclusive = interval(f, 10., .8);
  s.require("ties covered", inclusive.covered && inclusive.upper_m3 == 10);
  s.check("width", inclusive.score_m3 - 9, 1e-13);
  const auto single = interval(Forecast{{0, 0, 0}, {4, 1, 0}, {10, 0, 0}}, 4, .9);
  s.require("no breadth from empty atoms", single.score_m3 == 0 && single.forecast_mass == 1);
  s.require("invalid nominal coverage", rejects([&] { interval(f, 1, 1); }));
  const Series values{10, 1, 4, 10000};
  s.check("mean", risk_value(f, values, {}) - 3.7, 1e-13);
  s.check("tail cuts an atom", risk_value(f, values, {1, .4}) - 7, 1e-13);
  s.check("mixture", risk_value(f, values, {.5, .4}) - 5.35, 1e-13);
  s.check("all probability", risk_value(f, values, {1, 1}) - 3.7, 1e-13);
  s.check("zero probability high loss", risk_value(f, values, {1, .01}) - 10, 1e-13);
  s.check("translation equivariance", risk_value(f, Series{-1, -10, -7, 9989}, {1, .4}) + 4, 1e-13);
  // Minimize eta + E[(loss-eta)+]/tail_mass over support knots.
  for (double p : {.05, .2, .23, .499, .55, .85, .99}) {
    double best = 1e6;
    for (double eta : values) {
      double val = eta;
      for (std::size_t j = 0; j < f.size(); j++)
        val += std::max(0., values[j] - eta) * f[j].probability / p;
      best = std::min(best, val);
    }
    s.check("variational tail identity", risk_value(f, values, {1, p}) - best, 1e-12);
  }
}
void control(Suite& s) {
  const Seasonal law({{}, {}}, {{Forecast{{0, .5, 0}, {2, .5, 0}}}, {Forecast{{0, 1, 0}}}});
  const Reservoir r{3, 1};
  const std::vector<Needs> requests{{1}, {1}};
  const Series fractions{0, 1. / 6, 1. / 3, .5, 2. / 3, 5. / 6, 1};
  const Policy mean(r, law, requests, fractions, 18);
  const Policy worst(r, law, requests, fractions, 18, {}, {1, .5});
  const Decision a = mean.choose(0, 1, 0), b = worst.choose(0, 1, 0);
  // Dry outcome costs (1-u)^2+u^2. Wet costs (1-u)^2.
  s.check("mean optimizer", a.fraction - 2. / 3, 1e-15);
  s.check("mean Bellman loss", a.value - 1. / 3, 1e-14);
  s.check("wait and see", a.preview - .25, 1e-14);
  s.check("positive value of revelation", a.value - a.preview - 1. / 12, 1e-14);
  s.check("upper tail optimizer", b.fraction - .5, 1e-14);
  s.check("upper tail loss", b.value - .5, 1e-14);
  s.check("upper tail preview", b.preview - .5, 1e-14);
  auto dry = replay(mean, 0, Series{0, 0});
  auto wet = replay(mean, 0, Series{2, 0});
  s.require("decision issued before first inflow", dry.records[0].decision.fraction == wet.records[0].decision.fraction);
  s.check("closed loop expectation", .5 * (dry.loss + wet.loss) - a.value, 1e-13);
  s.check("unrounded actual storage", dry.records[0].actual.end_m3 - 1. / 3, 1e-14);
  s.require("carryover changes delivery", dry.records[1].actual.delivered_m3 < wet.records[1].actual.delivered_m3);
  s.check("dry mass", dry.water_error_m3, 1e-15);
  s.check("wet mass", wet.water_error_m3, 1e-15);
  const Seasonal flat({{}}, {{Forecast{{0, 1, 0}}}});
  const Policy carry({2, 1}, flat, {{1}}, fractions, 3, {1, 1, 1});
  s.check("analytic final loss between grid nodes", carry.choose(0, 1, 0).fraction - .5, 1e-14);
  const auto split = replay(carry, 0, Series{0, 0});
  // The second available volume is 1/2. The admissible fractions
  // 1/6 and 1/3 tie at 41/36, either verifies the carried pool.
  s.check("no artificial refill", split.records[1].loss + split.records[1].terminal_loss - 41. / 36, 1e-14);
  s.check("first boundary penalty", split.records[0].terminal_loss - .25, 1e-14);
  s.check("consecutive annual balances", split.water_error_m3, 1e-14);
  const Policy emergency({3, 1}, flat, {{0, 2}}, {0, 1}, 3, {2});
  s.require("largest fraction on ties", emergency.choose(0, 1, 0).fraction == 1);
  s.check("priority penalty", emergency.choose(0, 1, 0).value - .5, 1e-12);
}

void mass(Suite& s) {
  using namespace hydrology::water_security;
  Reservoir r{14, 6, 3, .2, 4};
  const std::vector<Needs> needs(4, {5, 2, .3});
  auto law = fit(Series{0, 5, 2, 1, 9, 8, 7, 4, 3, 15, 6, 0}, 4, 2, 2);
  Series obs{0, 1, 2, 3, 4, 26, 6, 1, 9, 8, 20, 15};
  auto records = replay(Policy(r, law, needs, {1}, 30), 3, obs);
  std::vector<Period> baseline;
  for (double x : obs)
    baseline.push_back({x, 5, 2, .3});
  auto full = simulate(r, baseline);
  for (std::size_t i = 0; i < obs.size(); i++) {
    auto a = records.records[i].actual, b = full.series[i];
    s.check("ledger storage", a.end_m3 - b.end_m3, 1e-12);
    s.check("ledger delivery", a.delivered_m3 - b.delivered_m3, 1e-12);
    s.check("ledger environment", a.environmental_m3 - b.environmental_m3, 1e-12);
    s.check("ledger spill", a.spill_m3 - b.spill_m3, 1e-12);
    s.check("ledger loss", a.leakage_m3 - b.leakage_m3, 1e-12);
  }
  s.check("ledger residual", records.water_error_m3, 1e-12);
  s.require("matching failures", records.supply.failed_periods == full.supply.failed_periods);
  s.check("rationed", allocate(r, needs.front(), 10, 0, .25).rationed_m3 - (3.2 - 1.25), 1e-13);
  auto low = allocate(r, needs.front(), 1, 0, 1);
  s.check("priority uses reserve", low.environmental_m3 - .7, 1e-14);
  s.require("no delivery from reserve", low.delivered_m3 == 0);
  auto shifted = obs;
  shifted.back() = 100;
  auto policy = Policy(r, law, needs, {0, .4, .75, 1}, 10, {.5, 3, 2}, {.3, .2});
  auto x = replay(policy, 3, obs), y = replay(policy, 3, shifted);
  for (std::size_t i = 0; i < obs.size(); i++) {
    s.require("no future leakage", x.records[i].decision.fraction == y.records[i].decision.fraction);
    s.require("preview lower bound", x.records[i].decision.preview <= x.records[i].decision.value + 1e-13);
  }
}

void bad_inputs(Suite& s) {
  s.require("short history", rejects([] { fit(Series{1, 0}, 2, 1, 0); }));
  s.require("partial cycle", rejects([] { fit(Series{1, 0, 2, 3, 4}, 2, 1, 0); }));
  s.require("no periods", rejects([] { fit(Series{1, 0}, 0, 1, 0); }));
  s.require("too many states", rejects([] { fit(Series{1, 0}, 1, 3, 0); }));
  s.require("negative prior", rejects([] { fit(Series{1, 0}, 1, 1, -1); }));
  s.require("unobserved predictor", rejects([] { fit(Series{1, bad}, 1, 1, 0); }));
  s.require("bad cuts", rejects([] { Seasonal({{2., 1.}}, {{{}, {}, {}}}); }));
  s.require("state mismatch", rejects([] { Seasonal({{}}, {{Forecast{{1, 1, 1}}}}); }));
  s.require("unnormalized law", rejects([] { score(Forecast{{1, .2, 0}}, 0); }));
  s.require("negative weight", rejects([] { score(Forecast{{1, -1, 0}, {2, 2, 0}}, 0); }));
  s.require("missing observation", rejects([] { score(Forecast{{1, 1, 0}}, bad); }));
  s.require("tail undefined", rejects([] { risk_value(Forecast{{1, 1, 0}}, Series{2}, {1, 0}); }));
  s.require("request fraction", rejects([] { allocate({2, 1}, {3}, 1, 1, 1.1); }));
  s.require("negative inflow", rejects([] { allocate({2, 1}, {3}, 1, -1, .4); }));
  s.require("overflowing initial storage", rejects([] { allocate({2, 3}, {3}, 1, 1, .4); }));
  const auto law = fit(Series{1, 2, 3, 4}, 2, 1, 0);
  s.require("off-calendar", rejects([&] { Policy({2, 1}, law, {{1}}, {1}, 4); }));
  s.require("target above capacity", rejects([&] { Policy({2, 1}, law, {{1}, {1}}, {1}, 4, {1, 3, 1}); }));
  s.require("zero grid", rejects([&] { Policy({2, 1}, law, {{1}, {1}}, {1}, 0); }));
  s.require("empty action set", rejects([&] { Policy({2, 1}, law, {{1}, {1}}, {}, 4); }));
  const Policy p({2, 1}, law, {{1}, {1}}, {1}, 10);
  s.require("missing realization", rejects([&] { replay(p, 1, Series{0, bad}); }));
  s.require("incomplete evaluation cycle", rejects([&] { replay(p, 1, Series{0}); }));
  s.require("unknown phase", rejects<std::out_of_range>([&] { p.choose(2, 1, 1); }));
}
} // namespace
int main() {
  calx::verification::Suite s;
  climatology(s);
  forecast_checks(s);
  control(s);
  mass(s);
  bad_inputs(s);
  return s.done();
}

#include "oxygen_checks.hpp"
#include <hydrology/river_oxygen.hpp>
#include <limits>
#include <random>

namespace {
using namespace hydrology::oxygen;
void equilibrium(Suite& s) {
  // Standard pressure polynomial evaluated independently with 55 decimal digits.
  constexpr double tol = std::numeric_limits<long double>::digits > 53 ? 2e-14 : 3e-12;
  s.check("standard at 0 C", saturation_mg_l(0) - 14.620833700218102, tol);
  s.check("standard at 20 C", saturation_mg_l(20) - 9.092426042885877, tol);
  s.check("standard at 40 C", saturation_mg_l(40) - 6.412721786220670, tol);
  volatile double measured = 20;
  s.check("runtime and constant temperature", saturation_mg_l(measured) - saturation_mg_l(20), 1e-13);
  s.check("USGS saturation at freezing", saturation_mg_l(0) - 14.621, .0005);
  s.check("USGS saturation 20 Celsius", saturation_mg_l(20) - 9.092, .0005);
  s.check("saturation at 86 kPa", saturation_mg_l(20, 86) - 7.685584298495646, 2e-11);
  s.check("Schmidt number", schmidt(20) - 510.2472, 1e-10);
  s.check("gas transfer", exchange_per_day(4, 20) - 4.3375580637711, 1e-10);
  s.check("no Schmidt adjustment", exchange_per_day(4, 27, 0) - 4, 0);
  s.require("warmer water holds less oxygen", saturation_mg_l(15) > saturation_mg_l(16));
  s.require("pressure raises capacity", saturation_mg_l(20, 80) < saturation_mg_l(20, 95));
  s.require("invalid temperature", rejects([] { saturation_mg_l(-.1); }));
  s.require("invalid pressure", rejects([] { saturation_mg_l(2, 200); }));
  s.require("Schmidt extrapolation", rejects([] { exchange_per_day(1, 31); }));
  s.require("negative exchange", rejects([] { exchange_per_day(-1, 15); }));
  s.require("invalid exponent", rejects([] { exchange_per_day(1, 15, NAN); }));
}

void reference(Suite& s) {
  // DOP853 integration of the four coupled equations, including gas flux.
  const Water q{8, 12, 4};
  const Rates k{9, .5, .38, .2, -.13};
  const auto y = sag(q, k, 7, 5);
  s.check("endpoint DO", y.end.oxygen - 6.6300565319673, 2e-11);
  s.check("carbon remaining", y.end.carbon - .83937866093587, 2e-11);
  s.check("nitrogen remaining", y.end.nitrogen - .98638785576643, 2e-11);
  s.check("exchange integral", y.gas_gain - 13.714290015265, 2e-11);
  s.check("net background", y.background_gain + .91, 2e-14);
  s.check("minimum DO", y.minimum_mg_l - 3.841187847854488, 2e-11);
  s.check("critical time", y.critical_days - 2.2499854581649523, 1e-7);
  s.check("downward crossing", y.below.value().begin_days - .8890881574700631, 2e-12);
  s.check("upward crossing", y.below.value().end_days - 4.512209784716604, 2e-12);
  s.require("endpoint compliance can miss a violation", y.end.oxygen > 5 && y.minimum_mg_l < 5);
  s.require("strict threshold", !sag(q, k, 7, y.minimum_mg_l).below);
  const auto cut = sag(q, k, 2, 5);
  s.check("truncation at outlet", cut.below.value().end_days - 2, 0);
  const auto next = sag(cut.end, k, 5, 5);
  s.check("truncation at inlet", next.below.value().begin_days, 0);
  s.check("continued recovery", next.below.value().end_days + 2 - y.below->end_days, 1e-12);
  s.check("exchange composes", cut.gas_gain + next.gas_gain - y.gas_gain, 1e-12);
}

void analytic(Suite& s) {
  // At identical exchange and reaction rates the deficit is b*k*t*exp(-k*t).
  const Water inlet{10, 3, 2};
  const Rates k{10, .5, .5, .5};
  const auto a = sag(inlet, k, 100000);
  s.check("long reach critical time", a.critical_days - 2, 1e-13);
  s.check("equal rates", a.minimum_mg_l - 10 + 5 / std::exp(1.), 1e-13);
  s.check("long reach recovery", a.end.oxygen - 10, 1e-13);
  auto near = k;
  near.exchange = std::nextafter(.5, 1.);
  s.check("near equal rates", sag(inlet, near, 2).end.oxygen - a.minimum_mg_l, 1e-13);
  const auto pure = sag({10, 2}, {10, .7, .3}, 100);
  s.check("classical critical time", pure.critical_days - std::log(.7 / .3) / .4, 1e-13);
  const auto source = sag({7, 4, 2}, {9, 0, .5, 1, .1}, 2);
  s.check("sealed reach", source.end.oxygen - 7 - .2 + 4 * (1 - std::exp(-1.)) + 2 * (1 - std::exp(-2.)), 1e-13);
  s.check("no exchange", source.gas_gain, 0);
  const auto loss = sag({3}, {10, 0, 0, 0, -1}, 5, 1);
  s.check("oxygen starvation is visible", loss.minimum_mg_l + 2, 0);
  s.check("linear crossing", loss.below.value().begin_days - 2, 1e-14);
  const auto gain = sag({2}, {8, .5}, 4, 5);
  s.check("recovery without demand", gain.below.value().end_days - 2 * std::log(2.), 1e-13);
  s.check("inlet minimum", gain.critical_days, 0);
  const auto super = sag({12}, {9, .8}, 1);
  s.require("supersaturation loses gas", super.gas_gain < 0 && super.critical_days == 1);
  const auto instant = sag(inlet, k, 0, 11);
  s.require("zero travel", !instant.below && instant.end.oxygen == 10 && instant.gas_gain == 0);
  const auto slow = sag(inlet, {9, 1e-14, 1e-14}, 1e-12);
  s.check("tiny oxidation", slow.carbon_used / 3e-26 - 1, 1e-14);
  s.require("negative external concentration", rejects([] { sag({-1}, {}, 1); }));
  s.require("negative rate", rejects([] { sag({1}, {9, 1, -1}, 1); }));
  s.require("nonfinite forcing", rejects([] { sag({1}, {9, 1, 0, 0, NAN}, 1); }));
  s.require("nonfinite duration", rejects([] { sag({1}, {}, INFINITY); }));
}

void properties(Suite& s) {
  // Propagation over arbitrary partitions, flux closure and no minima
  // below the continuous minimum at any of 129 independently chosen times.
  std::mt19937 rng(3452);
  std::uniform_real_distribution<double> u(0, 1);
  double closure = 0, split = 0, bounds = 0, crossing = 0;
  for (int i = 0; i < 80; ++i) {
    const Water w{7 + 4 * u(rng), 3 * u(rng), 2 * u(rng)};
    const Rates k{8 + 2 * u(rng), 3 * u(rng), 2 * u(rng), u(rng), u(rng) - .5};
    const double t = .1 + 4 * u(rng), v = u(rng) * t, floor = 7 + 2 * u(rng);
    const auto y = sag(w, k, t, floor);
    const auto one = sag(w, k, v);
    const auto two = sag(one.end, k, t - v);
    closure = std::max(
        closure, std::abs(y.end.oxygen - w.oxygen + y.carbon_used + y.nitrogen_used - y.gas_gain - y.background_gain));
    split = std::max(split, std::abs(y.end.oxygen - two.end.oxygen));
    for (int j = 0; j <= 128; ++j) {
      const auto p = t * j / 128;
      // Evaluate the oxygen deficit using the conventional difference formula.
      auto depletion = [&](double r) { return r * (std::exp(-r * p) - std::exp(-k.exchange * p)) / (k.exchange - r); };
      const double level = k.saturation_mg_l + (w.oxygen - k.saturation_mg_l) * std::exp(-k.exchange * p) -
                           w.carbon * depletion(k.carbon) - w.nitrogen * depletion(k.nitrogen) +
                           k.background * (1 - std::exp(-k.exchange * p)) / k.exchange;
      bounds = std::max(bounds, y.minimum_mg_l - level);
      if (y.below && p >= y.below->begin_days && p <= y.below->end_days)
        crossing = std::max(crossing, level - floor);
      else
        crossing = std::max(crossing, floor - level);
    }
  }
  s.check("random closure", closure, 1e-13);
  s.check("random composition", split, 1e-13);
  s.check("sag envelope", bounds, 1e-10);
  s.check("threshold classification", crossing, 1e-10);
}

void junctions(Suite& s) {
  const auto added = mix(std::array{Flow{1, {2, 20}}, Flow{3, {10, 0, 4}}});
  s.check("flow balance", added.m3_s - 4, 0);
  s.check("oxygen dilution", added.water.oxygen - 8, 0);
  s.check("carbon dilution", added.water.carbon - 5, 0);
  s.check("nitrogen dilution", added.water.nitrogen - 3, 0);
  s.require("empty mixing junction", rejects([] { mix({}); }));
  Scenario model{{{{}, {{1, {8, 3, 1}}}, {10, 0, 0, 0, -2}, 2, 20},
                  {{}, {{2, {10, 1, 2}}}, {10, 1}, 1, 10},
                  {{0, 1}, {{1, {8}}}, {10, .1, .1, .2}, 1, 10}},
                 6};
  const auto r = route(model);
  s.check("critical distance", r.segments[0].critical_km - 20, 0);
  s.check("affected length", r.below_km - 10, 1e-12);
  s.check("network outlet flow", r.segments[2].inlet.m3_s - 4, 0);
  s.check("network junction", r.segments[2].inlet.water.oxygen - 8, 1e-14);
  s.check("incoming load", r.budget.incoming.oxygen - 86.4 * 36, 1e-10);
  s.check("oxygen closure", r.budget.residual.oxygen, 1e-10);
  s.check("carbon closure", r.budget.residual.carbon, 1e-10);
  s.check("nitrogen closure", r.budget.residual.nitrogen, 1e-10);
  model.reaches[0].rates.background = -7;
  s.require("flag negative minimum", route(model).oxygen_limited);
  model.reaches[2].upstream = {1, 1};
  s.require("duplicated flow", rejects([&] { route(model); }));
  model.reaches[2].upstream = {2};
  s.require("cycle", rejects([&] { route(model); }));
  model.reaches[2].upstream = {0, 1};
  model.reaches[0].local.clear();
  s.require("dry headwater", rejects([&] { route(model); }));
  s.require("missing reaches", rejects([] { route({}); }));
}
} // namespace
int main() {
  Suite s;
  equilibrium(s);
  reference(s);
  analytic(s);
  properties(s);
  junctions(s);
  return s.done();
}

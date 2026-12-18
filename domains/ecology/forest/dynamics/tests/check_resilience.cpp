#include <ecology/forest/resilience.hpp>
#include "common.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace {
using namespace ecology::forest;
using namespace ecology::forest::dynamics;

void paired(Suite& s) {
  Model m;
  m.allometry.carbon_fraction = .5;
  Group g;
  g.aboveground = Power{0, 1, 2};
  m.allometry.fallback = m.allometry.add(g); // 1 kg C per stem
  m.decay.durable = rate_from_half_life(2);
  Stand a{{{{}, 100, 1, {}}}, {}, 0};
  auto area = stock(m, a).basal_area;
  const Schedule thin{Thinning{area / 2, Order::proportional, 1}, std::nullopt};
  Period quiet{1, 0, 0, {}, {}, {}}, fire = quiet;
  fire.fire = {1, 1, 1, 1};
  Period next{2, 0, 0, {}, {}, {{{}, 30, 1, {}}}};
  std::array paths{Path{1, {quiet, next}}, Path{3, {fire, next}}};
  const auto r = compare_schedules(m, a, paths, {}, thin, 75, .4);
  // After two years, half of the 50 kg cut remains in durable goods.
  // No fire gives a loss of 25. Complete fire gives a gain of 25.
  s.check("no fire", r.paths.at(0).change() + 25, 1e-12);
  s.check("complete fire", r.paths.at(1).change() - 25, 1e-12);
  s.check("paired expected change", r.mean_change - 12.5, 1e-12);
  s.check("split lower atom", r.lower_tail_change + 6.25, 1e-12);
  s.check("reference live", r.reference.mean_final_live - 55, 1e-12);
  s.check("candidate live", r.candidate.mean_final_live - 42.5, 1e-12);
  s.check("retained products", r.candidate.mean_final_products - 25, 1e-12);
  s.check("on-site", r.candidate.mean_final_onsite - 42.5, 1e-12);
  s.check("releases", r.candidate.mean_released - 62.5, 1e-12);
  s.check("combustion", r.paths[1].candidate.burned - 50, 1e-12);
  s.check("harvest", r.paths[0].candidate.manufactured - 50, 1e-12);
  s.check("reference breach", r.reference.breach - .75, 0);
  s.check("candidate breach", r.candidate.breach - 1, 0);
  s.check("candidate recovery mass", r.candidate.return_observed - .25, 0);
  s.check("candidate terminal risk", r.candidate.below_at_end - .75, 0);
  s.require("first endpoint below", r.paths[0].candidate.first_below == 1);
  s.require("observed first return", r.paths[0].candidate.first_return == 3);
  s.require("right censored", !r.paths[1].candidate.first_return);
  s.require("never crossed", !r.paths[0].reference.first_below);
  std::reverse(paths.begin(), paths.end());
  auto all = compare_schedules(m, a, paths, {}, thin, 75, 1);
  s.check("all mass is mean", all.lower_tail_change - r.mean_change, 1e-12);
  auto low = compare_schedules(m, a, paths, {}, thin, 75, .01);
  s.check("partial atom", low.lower_tail_change + 25, 1e-12);
  auto equal = compare_schedules(m, a, paths, thin, thin, 75, .5);
  s.check("identical schedules", equal.lower_tail_change, 0);
  s.require("zero tail", rejected([&] { compare_schedules(m, a, paths, {}, thin, 75, 0); }));
  s.require("invalid floor", rejected([&] { compare_schedules(m, a, paths, {}, thin, -1, 1); }));
  s.require("empty ensemble", rejected([&] { compare_schedules(m, a, {}, {}, thin, 75, 1); }));
  s.require("short schedule", rejected([&] { compare_schedules(m, a, paths, {std::nullopt}, thin, 75, 1); }));
  paths[1].weight = 0;
  s.require("invalid mass", rejected([&] { compare_schedules(m, a, paths, {}, thin, 75, 1); }));
  paths[1].weight = 1;
  paths[1].periods[0].years = 4;
  s.require("inconsistent dates", rejected([&] { compare_schedules(m, a, paths, {}, thin, 75, 1); }));
  paths[1].periods[0].years = 1;
  paths[1].periods[0].thin = thin.front();
  s.require("unclear treatment", rejected([&] { compare_schedules(m, a, paths, {}, thin, 75, 1); }));
}
} // namespace

int main() {
  Suite s;
  paired(s);
  return s.done();
}

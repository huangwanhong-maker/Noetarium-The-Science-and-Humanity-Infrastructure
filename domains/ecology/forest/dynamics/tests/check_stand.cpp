#include <ecology/forest/stand.hpp>
#include "common.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace {
using namespace ecology::forest;
using namespace ecology::forest::dynamics;

Model model() {
  Model m;
  m.memory_years = 3;
  m.decay = {.03, .08, .07, .13, .02, .34, 2};
  m.allometry.carbon_fraction = .47;
  Group g;
  g.aboveground = Power{std::log(.11), 2.35};
  g.roots = Ratio{std::log(.21), .9};
  g.d_max = 80;
  g.d_min = 10;
  m.allometry.fallback = m.allometry.add(g);
  m.allometry.by_species["A"] = 0;
  return m;
}
Stand stand() {
  const Traits v{.9, 65, .012, .007, .021, .2, .0002, .0004, .018, .7, 1.4};
  return {{{{"A", "", ""}, 500, 16, v}, {{}, 100, 32, v}}, {500, 750, 350, 1100, 400}, .15};
}
void coupled(Suite& s) {
  const auto m = model();
  const auto a = stand();
  auto period = Period{6.5, .8, 3.7, {}, {}, {}};
  auto r = advance(m, a, period);
  s.check("smaller diameter", r.end.live.at(0).dbh - 18.861940740279394, 1e-11);
  s.check("larger diameter", r.end.live.at(1).dbh - 34.26959948025643, 1e-11);
  s.check("smaller survivors", r.end.live[0].stems - 415.5705504972664, 1e-10);
  s.check("larger survivors", r.end.live[1].stems - 84.87036076550777, 1e-10);
  s.check("turnover", r.flux.deaths + 415.5705504972664 + 84.87036076550777 - 600, 1e-10);
  s.check("snags at harvest", r.end.pools.snag - 3436.698945119591, 1e-8);
  s.check("downwood at harvest", r.end.pools.down - 2791.7044077045803, 1e-8);
  s.check("roots at harvest", r.end.pools.roots - 994.2139054675586, 1e-8);
  s.check("carbon uptake", r.flux.increment - 12613.431084356542, 1e-8);
  s.check("respiration", r.flux.respiration - 2332.2145459594626, 1e-8);
  s.check("product releases", r.flux.product_oxidation - 490.2147665811763, 1e-9);
  s.check("mortality carbon", r.flux.mortality_carbon - 7954.831804251192, 1e-8);
  s.check("fallen", r.flux.fallen - 1099.4766026787884, 1e-8);
  s.check("drought memory", r.end.legacy - (.8 - .65 * std::exp(-6.5 / 3)), 1e-14);
  s.check("closure before events", r.residual(), 1e-9);
  period.thin = Thinning{13, Order::smallest_first, .4, .2, .15};
  s.check("post-harvest area", advance(m, a, period).closing.basal_area - 13, 1e-12);
  period.fire = {.22, .3, .2, .4};
  period.ingrowth = {{{}, 55, 5, {}}};
  r = advance(m, a, period);
  s.check("cut", r.flux.cut - 230.48353670113633, 1e-10);
  s.check("fuel", r.flux.fuel - 1777.6640731729547, 1e-8);
  s.check("burned", r.flux.wildfire - 5392.674832479754, 1e-8);
  s.check("ingrowth", r.flux.ingrowth - 156.2551439711418, 1e-9);
  s.check("residual small", r.end.live[0].stems - 130.70987288843583, 1e-11);
  s.check("residual large", r.end.live[1].stems - 59.936101621231934, 1e-11);
  s.check("standing", r.end.pools.snag - 8357.628252032639, 1e-8);
  s.check("down", r.end.pools.down - 3452.6867177957033, 1e-8);
  s.check("dead roots", r.end.pools.roots - 5344.895351133498, 1e-8);
  s.check("durable", r.end.pools.durable - 5706.342502473831, 1e-8);
  s.check("short", r.end.pools.short_lived - 2414.099023636813, 1e-8);
  s.check("total", r.closing.total() - 48873.750989982174, 1e-8);
  s.check("stem balance", r.opening.stems - r.flux.cut - r.flux.deaths - r.flux.fire_killed + 55 - r.closing.stems, 1e-12);
  s.check("carbon balance", r.residual(), 1e-9);
  s.check("live balance",
          r.opening.live() + r.flux.increment + r.flux.ingrowth - r.flux.cut_carbon - r.flux.killed_carbon -
              r.flux.mortality_carbon - r.closing.live(),
          1e-9);
  s.check("product balance",
          r.opening.pools.products() + r.flux.manufactured - r.flux.product_oxidation - r.closing.pools.products(), 1e-9);
  s.check("outside range", r.closing.outside_range - 55, 0);
  s.check("fallback", r.closing.fallback - 55 - r.end.live[1].stems, 1e-12);
}

void properties(Suite& s) {
  auto m = model();
  auto a = stand();
  for (auto& c : a.live)
    c.traits = {1, {}, .02, 0, 0, 0, 0, 0, 0, .6};
  m.allometry.cap_beyond_range = true;
  m.allometry.groups[0].d_max = 18.45;
  const Period p{8, .3, -1, {}, {}, {}};
  const auto full = advance(m, a, p);
  auto first = p;
  first.years = 3;
  auto last = p;
  last.years = 5;
  const auto u = advance(m, a, first), v = advance(m, u.end, last);
  s.check("capped path semigroup", full.closing.total() - v.closing.total(), 1e-8);
  s.check("capped uptake", full.flux.increment - u.flux.increment - v.flux.increment, 1e-8);
  s.check("cap prevents later uptake", v.flux.increment, 1e-12);
  s.check("capped mortality", full.flux.mortality_carbon - u.flux.mortality_carbon - v.flux.mortality_carbon, 1e-8);
  s.check("legacy semigroup", full.end.legacy - v.end.legacy, 1e-12);
  s.check("respiration semigroup", full.flux.respiration - u.flux.respiration - v.flux.respiration, 1e-8);
  s.check("outside cap", full.closing.outside_range - full.closing.stems, 0);
  s.check("uncapped size", full.end.live[1].dbh - 40, 0);

  a = stand();
  m = model();
  const auto before = advance(m, a, p);
  auto split = a.live.front();
  a.live.front().stems = 200;
  split.stems = 300;
  a.live.push_back(split);
  const auto after = advance(m, a, p);
  s.check("tied BAL unchanged", after.end.live[2].dbh - before.end.live[0].dbh, 0);
  s.check("splitting cohorts", after.closing.total() - before.closing.total(), 1e-9);
  const double area = stock(m, a).basal_area;
  auto cut = cutting_fractions(a.live, {area - .5 * split.basal_area()});
  s.check("ties share", cut[0] - .3, 1e-14);
  s.check("ties order invariant", cut[2] - cut[0], 0);
  s.check("retained larger", cut[1], 0);
  cut = cutting_fractions(a.live, {area - .5 * a.live[1].basal_area(), Order::largest_first});
  s.check("from above", cut[1] - .5, 1e-14);
  s.require("small retained", cut[0] == 0 && cut[2] == 0);
  cut = cutting_fractions(a.live, {.5 * area, Order::proportional});
  s.require("all proportional", cut[0] == .5 && cut[1] == .5 && cut[2] == .5);
  s.require("insufficient stock", cutting_fractions(a.live, {area + 1}) == std::vector<double>(3));
  auto clear = p;
  clear.thin = Thinning{0, Order::largest_first, 1};
  const auto cleared = advance(m, a, clear);
  s.require("clear stand", cleared.end.live.empty());
  s.check("clear carbon", cleared.residual(), 1e-9);
  clear.thin.reset();
  clear.fire = {1, 1, 1, 1};
  const auto burned = advance(m, a, clear);
  s.require("full severity", burned.end.live.empty() && burned.end.pools.snag == 0 && burned.end.pools.down == 0);
  s.check("fire keeps roots", burned.end.pools.roots - (before.end.pools.roots + before.closing.roots), 1e-9);
  s.check("fire carbon", burned.residual(), 1e-9);
  a.live[1].traits.fire_susceptibility = 0;
  s.require("resistant cohort", advance(m, a, clear).end.live.size() == 1);
  auto current = stand();
  double worst = 0;
  for (int i = 0; i < 40; ++i) {
    Period step{1, .1 + .8 * (i % 2), .08 * i, {}, {}, {}};
    if (i % 5 == 0) step.thin = Thinning{10, Order::smallest_first, .4, .2, .1};
    if (i % 13 == 0) step.fire = {.3, .2, .1, .2};
    if (i % 3 == 0) step.ingrowth = {{{}, 50, 8, a.live.front().traits}};
    const auto z = advance(m, current, step);
    worst = std::max(worst, std::abs(z.residual()));
    current = z.end;
  }
  s.check("40 years worst carbon imbalance", worst, 1e-8);
}

void invalid(Suite& s) {
  auto test = [&](auto change) {
    auto m = model();
    auto a = stand();
    auto p = Period{1, 0, 0, {}, {}, {}};
    change(m, a, p);
    return rejected([&] { advance(m, a, p); });
  };
  s.require("bad assignment", test([](auto& m, auto&, auto&) { m.allometry.by_species["A"] = 5000; }));
  s.require("missing biomass", test([](auto& m, auto&, auto&) { m.allometry.groups[0].aboveground.reset(); }));
  s.require("invalid root slope", test([](auto& m, auto&, auto&) { m.allometry.groups[0].roots = Ratio{0, 100}; }));
  s.require("invalid fraction", test([](auto& m, auto&, auto&) { m.allometry.carbon_fraction = 1.1; }));
  s.require("bad memory", test([](auto& m, auto&, auto&) { m.memory_years = -1; }));
  s.require("bad count", test([](auto&, auto& a, auto&) { a.live[1].stems = -1; }));
  s.require("bad asymptote", test([](auto&, auto& a, auto&) { a.live[0].traits.asymptote = 0; }));
  s.require("bad hazard", test([](auto&, auto& a, auto&) { a.live[0].traits.death = -1; }));
  s.require("invalid stress", test([](auto&, auto&, auto& p) { p.drought = 1.3; }));
  s.require("bad fire", test([](auto&, auto&, auto& p) { p.fire.consume_down = NAN; }));
  s.require("excess cut allocation",
            test([](auto&, auto&, auto& p) { p.thin = Thinning{3, Order::smallest_first, .5, .4, .3}; }));
  s.require("nonphysical entry", test([](auto&, auto&, auto& p) { p.ingrowth = {{{}, 5, 0, {}}}; }));
  s.require("unresolved endpoint", test([](auto&, auto& a, auto&) { a.live[0].traits.death = 1e6; }));
}
} // namespace
int main() {
  Suite s;
  coupled(s);
  properties(s);
  invalid(s);
  return s.done();
}

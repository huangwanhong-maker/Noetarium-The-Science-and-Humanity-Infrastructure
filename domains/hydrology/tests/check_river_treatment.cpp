#include "oxygen_checks.hpp"
#include "../examples/tributaries.hpp"

namespace {
using namespace cases;
void references(Suite& s) {
  const std::array both{season(false), season(true)};
  // Independent DOP853 integration and 12,001 simultaneous checkpoints
  // along each reach in each case (tests/river_reference.py).
  const auto a = least_cost(std::array{both[0]}, options).value();
  const auto b = least_cost(std::array{both[1]}, options).value();
  const auto r = least_cost(both, options).value();
  s.check("cool cost", a.cost - 22.2673802571, 1e-6);
  s.check("warm cost", b.cost - 25.2645325496, 1e-6);
  s.check("common cost", r.cost - 25.7691490502, 1e-6);
  s.check("common west share", r.fractions.at(0) - .66530553396051, 1e-7);
  s.check("common east share", r.fractions.at(1) - .66320405169041, 1e-7);
  s.check("common main share", r.fractions.at(2) - .71153767781402, 1e-7);
  s.check("arithmetic cost", r.cost - 17 * r.fractions[0] - 10 * r.fractions[1] - 11 * r.fractions[2], 1e-12);
  s.require("neither season alone ensures the other",
            treated(both[0], options, b.fractions).below_km > 1 && treated(both[1], options, a.fractions).below_km > 1);
  s.require("robust premium", r.cost > std::max(a.cost, b.cost));
  s.require("scenario tradeoff", r.fractions[2] < a.fractions[2] && r.fractions[2] < b.fractions[2]);
  s.require("continuous check", r.worst_shortfall_mg_l <= 1e-8 && r.outcomes.size() == 2);
  s.check("west binds in cool case", r.outcomes.at(0).segments[0].profile.minimum_mg_l - 6, 1e-8);
  s.check("east binds in warm case", r.outcomes.at(1).segments[1].profile.minimum_mg_l - 6, 1e-8);
  s.check("main binds in warm case", r.outcomes[1].segments[2].profile.minimum_mg_l - 6, 1e-8);
  s.check("interior critical point", r.outcomes[1].segments[2].critical_km - 14.4350022588, 1e-5);
  s.check("treated closure", r.outcomes[0].budget.residual.oxygen, 1e-10);
  s.require("critical point moves", r.cuts.size() > 3);
  const auto swapped = least_cost(std::array{both[1], both[0]}, options).value();
  s.check("ordering", swapped.cost - r.cost, 1e-8);
  auto reversed = options;
  std::reverse(reversed.begin(), reversed.end());
  const auto x = least_cost(both, reversed).value();
  s.check("source permutation", x.cost - r.cost, 1e-8);
  s.check("load index", x.fractions[0] - r.fractions[2], 1e-8);
  const auto base = route(both[0]);
  s.check("untreated main minimum", base.segments[2].profile.minimum_mg_l - 3.4423059905448, 1e-11);
  s.check("untreated main km", base.segments[2].critical_km - 20.94986936153, 1e-6);
  s.check("untreated west minimum", base.segments[0].profile.minimum_mg_l - 2.829259630679256, 1e-11);
  s.check("untreated east minimum", base.segments[1].profile.minimum_mg_l - 6.5156131299055, 1e-11);
  const auto none = treated(both[0], options, std::array{0., 0., 0.});
  s.check("zero control baseline", none.below_km - base.below_km, 0);
  const auto half = treated(both[0], options, std::array{.5, .5, .5});
  const auto full = treated(both[0], options, std::array{1., 1., 1.});
  const auto outlet = [](const auto& n) { return n.segments.back().profile.end.oxygen; };
  s.check("fixed point superposition", outlet(half) - .5 * (outlet(base) + outlet(full)), 1e-13);
  s.require("full removes violations", full.below_km == 0 && !full.oxygen_limited);
}

void benchmark(Suite& s) {
  // Equal rates and initial saturation. The unconstrained outlet exceeds
  // 9, but the interior minimum is 10-5/e. Halving demand is necessary.
  const auto floor = 10 - 2.5 / std::exp(1.);
  Scenario x{{{{}, {{2, {10, 5}}}, {10, .5, .5}, 12, 12}}, floor};
  const std::array c{Control{0, 0, .8, 0, 8}};
  const auto raw = route(x);
  s.require("outlet alone misses sag", raw.segments[0].profile.end.oxygen > floor && raw.below_km > 0);
  const auto r = least_cost(std::array{x}, c).value();
  s.check("analytical share", r.fractions[0] - .625, 1e-12);
  s.check("analytical cost", r.cost - 5, 1e-12);
  s.require("one generated constraint", r.cuts.size() == 1 && r.cuts.front().reach == 0);
  s.check("analytical critical time", r.cuts.front().days - 2, 1e-12);
  x.floor_mg_l = 10 - 1 / std::exp(1.);
  s.check("binding capacity", least_cost(std::array{x}, c)->cost - 8, 1e-12);
  x.floor_mg_l = 10;
  s.require("physical infeasibility", !least_cost(std::array{x}, c));
  s.require("no available treatment", !least_cost(std::array{x}, {}));
  x.floor_mg_l = 5;
  s.check("already meeting target", least_cost(std::array{x}, c)->cost, 0);
  s.require("zero options feasible", least_cost(std::array{x}, {})->fractions.empty());
  x.floor_mg_l = 9;
  x.reaches.front().local.front().water.oxygen = 8;
  s.require("cannot raise inlet DO by removing demand", !least_cost(std::array{x}, c));
}

void validation(Suite& s) {
  const std::array scenarios{season(false), season(true)};
  auto trial = [&](Control c) { return rejects([&] { least_cost(scenarios, std::array{c}); }); };
  s.require("unknown reach", trial({3, 0, .9, .9, 1}));
  s.require("unknown source", trial({0, 2, .9, .9, 1}));
  s.require("negative cost", trial({0, 0, .9, .9, -1}));
  s.require("infinite cost", trial({0, 0, .9, .9, INFINITY}));
  s.require("bad removal", trial({0, 0, 1.1, .9, 1}));
  s.require("two interventions same source", rejects([&] { least_cost(scenarios, std::array{options[0], options[0]}); }));
  s.require("none supplied", rejects([&] { least_cost({}, options); }));
  s.require("zero tolerance", rejects([&] { least_cost(scenarios, options, 0); }));
  s.require("cut limit", rejects<std::length_error>([&] { least_cost(scenarios, options, 1e-8, 1); }));
  s.require("replay size", rejects([&] { treated(scenarios[0], options, {}); }));
  s.require("replay bounds", rejects([&] { treated(scenarios[0], options, std::array{0., 1.1, 0.}); }));
}
} // namespace

int main() {
  Suite s;
  references(s);
  benchmark(s);
  validation(s);
  return s.done();
}

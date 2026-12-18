#include <ecology/conservation/planning.hpp>
#include <ecology/connectivity/patches.hpp>
#include <ecology/ecosystems/services.hpp>
#include <ecology/occupancy/dynamic.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <random>
#include <span>
#include <stdexcept>
#include <vector>

namespace {
using namespace ecology::conservation;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

void examples(Suite& s) {
  // Two cheap overlapping patches look attractive individually. The best
  // affordable pair adds two distinct habitats.
  const Landscape overlap({{1}, {1}, {1}, {1}, {1}, {1}},
                          {{1, {{1, 1, 1, 1, 0, 0}}}, {1, {{1, 1, 0, 0, 1, 0}}}, {1, {{0, 0, 1, 1, 0, 1}}}});
  const auto greedy = overlap.greedy(2), exact = overlap.optimize(2);
  s.check("myopic coverage", greedy.mean - 5. / 6, 1e-15);
  s.require("complementary patches",
            exact.complete && exact.targets_met && exact.selected == std::vector<std::size_t>{1, 2});
  s.require("zero budget", overlap.optimize(0).selected.empty());
  s.require("incumbent when stopped early", !overlap.optimize(2, Criterion::worst, 1).complete);
  const Landscape locked(
      {{5., 1.}, {10., 3.}},
      {{1, {{2., 1.}}, Status::required}, {4, {{4., 9.}}}, {1, {{5., 10.}}, Status::excluded}, {0, {{1., 2.}}}});
  const auto result = locked.optimize(4);
  s.require("honor lock-in, lock-out and zero cost",
            result.selected == std::vector<std::size_t>{0, 3} && result.cost == 1);
  s.check("weighted coverage", result.mean - .375, 1e-15);
  s.check("raw shortfall", result.shortfall[0][1] - 7, 0);
  const auto full = locked.optimize(12);
  s.require("minimum cost at full coverage", full.targets_met && full.cost == 5 && full.complete);
  s.check("cap surplus credit", full.mean - 1., 1e-15);
  s.check("raw amounts preserved above target",
          locked.evaluate(std::array<std::size_t, 3>{1, 0, 3}).represented[0][0] - 7., 0);
  s.require("infeasible budget", rejects([&] { locked.optimize(0); }));
  s.require("excluded site", rejects([&] { locked.evaluate(std::array<std::size_t, 2>{0, 2}); }));
  s.require("required site", rejects([&] { locked.evaluate(std::array<std::size_t, 1>{1}); }));
  s.require("duplicate site", rejects([&] { locked.evaluate(std::array<std::size_t, 2>{0, 0}); }));
  const Landscape complements({{1}}, {{1, {{1}, {0}}}, {1, {{0}, {1}}}});
  s.require("zero first worst gain can lead to full coverage", complements.greedy(2, Criterion::worst).targets_met);
  const Landscape single({{10}}, {{1, {{2}}}, {10, {{10}}}});
  s.require("greedy single-site safeguard", single.greedy(10).targets_met);
  const auto high = std::numeric_limits<Cost>::max();
  const Landscape large({{3}}, {{high, {{2}}}, {1, {{1}}}});
  s.require("unsigned budget arithmetic", large.optimize(high).cost == high);
  bool overflow = false;
  try {
    large.evaluate(std::array<std::size_t, 2>{0, 1});
  } catch (const std::overflow_error&) {
    overflow = true;
  }
  s.require("overflowing plan rejected", overflow);
}

void reference(Suite& s) {
  const Landscape land({{12., 2.}, {8., 2.}, {15., 1.}},
                       {{4, {{10, 0, 9}, {5, 0, 7}, {2, 0, 5}}},
                        {5, {{7, 1, 8}, {7, 1, 8}, {6, 1, 7}}},
                        {4, {{2, 5, 3}, {0, 2, 1}, {1, 2, 2}}},
                        {3, {{0, 3, 4}, {0, 4, 3}, {0, 3, 4}}},
                        {2, {{3, 1, 1}, {4, 0, 1}, {5, 0, 1}}},
                        {5, {{1, 6, 2}, {1, 6, 2}, {1, 5, 2}}},
                        {3, {{2, 0, 6}, {2, 1, 6}, {1, 1, 6}}},
                        {2, {{2, 0, 1}, {3, 1, 2}, {0, 2, 1}}}},
                       {.6, .25, .15});
  // SciPy mixed-integer linear program from planning_reference.py.
  const std::array mean{.49866666666666665,
                        .5695,
                        .6233333333333333,
                        .7111666666666667,
                        .7571666666666667,
                        .8311666666666666,
                        .8971666666666678,
                        .8971666666666667,
                        .9613333333333333,
                        .9924999999999999,
                        1.};
  const std::array worst{.3666666666666667,
                         .5233333333333333,
                         .5466666666666666,
                         .6333333333333332,
                         .7266666666666667,
                         .7266666666666667,
                         .8366666666666667,
                         .8500000000000001,
                         .9466666666666668,
                         .9666666666666667,
                         1.};
  for (std::size_t i = 0; i < mean.size(); ++i) {
    const auto average = land.optimize(6 + i, Criterion::mean), robust = land.optimize(6 + i, Criterion::worst);
    s.check("MILP weighted mean", average.mean - mean[i], 5e-13);
    s.check("MILP worst case", robust.worst - worst[i], 5e-13);
    s.require("exact by search completion",
              average.complete && robust.complete && average.cost <= 6 + i && robust.cost <= 6 + i);
  }
  const auto a = land.optimize(8, Criterion::mean), b = land.optimize(8, Criterion::worst);
  s.check("mean-optimal plan under stress", a.worst - .2933333333333333, 2e-15);
  s.require("different portfolios",
            a.selected == std::vector<std::size_t>{0, 2} && b.selected == std::vector<std::size_t>{1, 3});
  s.require("worst-case benefit costs average performance", a.mean > b.mean && b.worst > a.worst);
  s.require("all targets at budget 16", land.optimize(16).targets_met && !land.optimize(15).targets_met);
}

void exhaustive(Suite& s) {
  // Independent subsets and direct uncapped totals. Include zero-cost sites.
  std::mt19937 rng(375);
  double err = 0, bound_gap = 0, no_worse = 0;
  bool complete = true, feasible = true;
  for (int r = 0; r < 100; ++r) {
    std::vector<Site> sites;
    for (std::size_t i = 0; i < 8; ++i) {
      Amounts a(3, std::vector<double>(3));
      for (auto& scenario : a)
        for (auto& x : scenario)
          x = rng() % 4;
      sites.push_back({rng() % 7, a});
    }
    const Landscape land({{5, 1}, {8, 3}, {7, 2}}, sites, {3., 2., 1.});
    const Cost budget = rng() % 18;
    double mean = 0, worst = 0;
    for (unsigned mask = 0; mask < 256; ++mask) {
      Cost total = 0;
      double sums[3][3] = {};
      for (std::size_t i = 0; i < 8; ++i)
        if (mask & (1u << i)) {
          total += sites[i].cost;
          for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k)
              sums[j][k] += sites[i].amount[j][k];
        }
      if (total > budget) continue;
      double value = 0, low = 1;
      for (int j = 0; j < 3; ++j) {
        double score =
            (std::min(5., sums[j][0]) / 5. + 3 * std::min(8., sums[j][1]) / 8. + 2 * std::min(7., sums[j][2]) / 7.) / 6;
        value += score * (3 - j) / 6;
        low = std::min(low, score);
      }
      mean = std::max(mean, value);
      worst = std::max(worst, low);
    }
    for (auto objective : {Criterion::mean, Criterion::worst}) {
      const auto exact = land.optimize(budget, objective), partial = land.optimize(budget, objective, 8);
      const auto best = objective == Criterion::mean ? mean : worst;
      const auto value = objective == Criterion::mean ? exact.mean : exact.worst;
      const auto first = objective == Criterion::mean ? partial.mean : partial.worst;
      err = std::max(err, std::abs(best - value));
      bound_gap = std::max(bound_gap, best - partial.upper_bound);
      no_worse = std::max(no_worse, first - value);
      complete &= exact.complete && exact.upper_bound == value;
      feasible &= exact.cost <= budget && partial.cost <= budget;
    }
  }
  s.check("200 objectives vs exhaustive subsets", err, 1e-14);
  s.check("valid bounds on interrupted searches", bound_gap, 1e-14);
  s.check("incumbents never exceed completed result", no_worse, 1e-14);
  s.require("certified complete searches", complete);
  s.require("all budgets respected", feasible);
}

void compose(Suite& s) {
  // Synthetic protected sites. These are potential representation amounts,
  // not intervention effects or forecasts of carbon additionality.
  using namespace ecology;
  const ecosystems::Grid grid{3, 1, 100, {1, 2, 1}};
  const auto stock = ecosystems::carbon(grid, {{1, {25, 5, 40, 0}}, {2, {15, 3, 35, 0}}});
  occupancy::SiteVisits a(3, 2), b(3, 2);
  a.y = {0, 0, 1, -1, 0, 0};
  b.y = {0, 0, 0, 1, 0, 0};
  const auto h = occupancy::Survey({a, b}).smooth(std::array{0., -1., -1., 0.});
  std::vector<Site> sites;
  for (std::size_t i = 0; i < 3; ++i)
    sites.push_back({1, {{h.back().smoothed[i] * grid.cell_ha(), stock.per_cell[i]}}});
  const Landscape land({{1.1, 2}, {100, 1}}, sites);
  const auto best = land.optimize(2);
  s.require("representation includes detected patch",
            best.selected.size() == 2 && std::find(best.selected.begin(), best.selected.end(), 1) != best.selected.end());
  s.check("selected carbon stock", best.represented[0][1] - 123., 1e-14);
  const auto access = connectivity::connectivity({1, 1}, {{0, 100}, {100, 0}}, 100, 100, 3);
  s.check("post-selection connectivity", access.eca - std::sqrt(3.), 1e-15);
}

void invalid(Suite& s) {
  s.require("missing goal", rejects([] { Landscape bad({}, {{1, {{1}}}}); }));
  s.require("zero target", rejects([] { Landscape bad({{0}}, {{1, {{1}}}}); }));
  s.require("invalid scenario weights", rejects([] { Landscape bad({{1}}, {{1, {{1}}}}, {0}); }));
  s.require("unknown contribution",
            rejects([] { Landscape bad({{1}}, {{1, {{std::numeric_limits<double>::quiet_NaN()}}}}); }));
  s.require("negative benefit", rejects([] { Landscape bad({{1}}, {{1, {{-1}}}}); }));
  s.require("missing scenario", rejects([] { Landscape bad({{1}}, {{1, {{1}, {2}}}, {1, {{1}}}}); }));
  s.require("wrong goal count", rejects([] { Landscape bad({{1}}, {{1, {{1, 2}}}}); }));
}
} // namespace

int main() {
  Suite s;
  examples(s);
  reference(s);
  exhaustive(s);
  compose(s);
  invalid(s);
  return s.done();
}

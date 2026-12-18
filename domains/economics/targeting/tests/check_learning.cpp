#include "common.hpp"
#include <economics/targeting/learning.hpp>
#include <calx/random/stream.hpp>

static void objectives(Suite& s) {
  Roster data{{0, {0}}, {1, {1}}};
  Constraints limits{data, {1, 1}, .5};
  Search split{{{0, .5}}};
  std::vector<Scenario> settings{{{10, 0}}, {{0, 2}}};
  auto nominal = learn(data, settings, limits, split);
  auto guarantee = learn(data, settings, limits, split, Criterion::maximin);
  auto regret = learn(data, settings, limits, split, Criterion::minimax_regret);
  s.check("nominal favors group one", nominal.rule.allocate(data)[0] - 1, 1.e-14);
  s.check("average gain", nominal.objective - 2.5, 1.e-14);
  s.check("equalize gains", guarantee.rule.allocate(data)[0] - 1. / 6, 1.e-14);
  s.check("maximin", guarantee.objective - 5. / 6, 1.e-14);
  s.check("equalize shortfalls", regret.rule.allocate(data)[0] - 5. / 6, 1.e-14);
  s.check("minimax regret", regret.objective - 5. / 6, 1.e-14);
  s.check("first benchmark", regret.benchmark[0] - 5, 1.e-14);
  s.check("second benchmark", regret.benchmark[1] - 1, 1.e-14);
  s.require("one threshold, two supported partitions",
            regret.supported_partitions == 2 && regret.feasible_partitions == 2);
  split.deterministic = true;
  auto det = learn(data, settings, limits, split, Criterion::minimax_regret);
  s.check("deterministic regret", det.objective - 1., 1.e-14);
  split.deterministic = false;
  settings[1].mass = 10;
  auto weighted = learn(data, settings, limits, split);
  s.check("scenario masses affect average", weighted.rule.allocate(data)[1] - 1., 1.e-14);
  settings[1].mass = 1;
  settings[0].tilt = {1., 10.};
  auto tilt = learn(data, settings, limits, split);
  s.check("composition affects first baseline", tilt.rule.allocate(data)[1] - 1., 1.e-14);
  for (double scale : {1.e-120, 1.e100}) {
    auto scaled = learn(data, {{{10 * scale, 0}}, {{0, 2 * scale}}}, limits, split, Criterion::minimax_regret);
    s.check("regret scaling", scaled.objective / scale - 5. / 6, 1.e-13);
  }
  limits.access = {{{1, 1}, .5, .5}};
  auto negative = learn(data, {{{-5, -2}}, {{-10, -4}}}, limits, split, Criterion::maximin);
  s.check("forced coverage permits negative optimum", negative.objective + 2., 1.e-14);
  split.depth = 0;
  auto constant = learn(data, settings, limits, split, Criterion::minimax_regret);
  s.check("constant under exact budget", constant.rule.rates.at(0) - .5, 1.e-14);
  s.check("benchmarks obey same class", constant.objective, 1.e-14);
  split.deterministic = true;
  rejects<std::domain_error>(s, "no feasible constant deterministic rule", [&] { learn(data, settings, limits, split); });
}

static void constraints(Suite& s) {
  Roster data{{1, {0}}, {2, {1}, 2.}, {3, {2}}};
  Scenario scores{{4, 6, -1}};
  Search grid{{{0, .5}, {0, 1.5}}};
  Constraints plan{data, {1, 3, 5}, 1.25, {{{0, 0, 1}, .4, .9}, {{0, 1, 1}, 0, .8}}};
  auto fit = learn(data, {scores}, plan, grid);
  auto p = fit.rule.allocate(data);
  s.check("benefit per unit cost", p[0] - 1, 1.e-13);
  s.check("interior residual", p[1] - 1. / 3, 1.e-13);
  s.check("group lower bound", p[2] - .4, 1.e-13);
  s.check("weighted cost", fit.cost - 1.25, 1.e-13);
  s.check("overlapping group", fit.access[1] - (2 * p[1] + p[2]) / 3, 1.e-13);
  s.check("weighted objective", fit.objective - 1.9, 1.e-13);
  s.check("left at threshold", fit.rule.allocate({{4, {.5}}})[0] - 1., 1.e-13);
  // Application roster differs from training roster.
  Constraints subset{{{4, {0}}, {5, {0}}, {6, {2}}}, {1, 1, 1}, 1. / 3};
  auto other = learn(data, {scores}, subset, grid);
  s.check("separate roster capacity", other.rule.allocate(subset.people)[0] - .5, 1.e-13);
  s.check("unconstrained missing type", other.rule.allocate(data)[1] - 1., 1.e-13);

  grid.minimum_clusters = 3;
  auto simple = learn(data, {scores}, plan, grid);
  s.require("minimum supported clusters", simple.rule.rates.size() == 1);
  data[1].cluster = 1;
  rejects<std::domain_error>(s, "do not count cluster members as replicates", [&] { learn(data, {scores}, plan, grid); });

  Roster binary{{1, {0, 0}}, {2, {0, 1}}, {3, {1, 0}}, {4, {1, 1}}};
  Scenario xor_gain{{-1, 1, 1, -1}};
  Constraints seats{binary, {1, 1, 1, 1}, .5};
  Search tree{{{0, .5}, {1, .5}}, 2, 1, true};
  auto interaction = learn(binary, {xor_gain}, seats, tree);
  s.check("globally optimized interaction", interaction.objective - .5, 1.e-13);
  s.require("non-greedy depth two", interaction.rule.allocate(binary) == Vector({0, 1, 1, 0}));
  tree.depth = 1;
  s.check("stump sees no signal", learn(binary, {xor_gain}, seats, tree).objective, 1.e-13);
}

static void fractional_oracle(Suite& s) {
  // With one resource and four ordered supported types, a depth-two
  // tree spans all fractional knapsack allocations.
  calx::random::Stream rng(123, 0, 0, 0);
  Roster data{{0, {0}}, {1, {1}}, {2, {2}}, {3, {3}}};
  Search search{{{0, 0}, {0, 1}, {0, 2}}};
  double max_error = 0, excess = 0;
  for (int repeat = 0; repeat < 50; ++repeat) {
    Vector gain, cost;
    double budget = rng.uniform(0., 5.);
    for (auto& r : data) {
      r.weight = rng.uniform(.2, 3.);
      cost.push_back(rng.uniform(.2, 10.));
      gain.push_back(rng.uniform(-3., 7.));
    }
    auto fit = learn(data, {{gain}}, {data, cost, budget}, search);
    Labels order{0, 1, 2, 3};
    std::sort(order.begin(), order.end(), [&](Index i, Index j) { return gain[i] * cost[j] > gain[j] * cost[i]; });
    double total = 0;
    for (auto& p : data)
      total += p.weight;
    double left = budget * total, value = 0;
    for (auto i : order)
      if (gain[i] > 0) {
        double used = std::min(left, data[i].weight * cost[i]);
        value += used * gain[i] / cost[i];
        left -= used;
      }
    max_error = std::max(max_error, std::abs(value / total - fit.objective));
    excess = std::max(excess, fit.cost - budget);
  }
  s.check("50 independent fractional knapsack optima", max_error, 1.e-12);
  s.check("budget residual", excess, 1.e-12);
}

static void errors(Suite& s) {
  Roster d{{0, {0}}, {1, {1}}};
  Scenario g{{1., 2.}};
  Constraints c{d, {1, 1}, .5};
  Search q{{{0, .3}}};
  rejects(s, "depth cap", [&] { learn(d, {g}, c, {{}, 3}); });
  rejects(s, "missing feature", [&] { learn(d, {g}, c, {{{1, .1}}}); });
  rejects(s, "duplicate cut", [&] { learn(d, {g}, c, {{{0, 1}, {0, 1}}}); });
  rejects(s, "empty scenarios", [&] { learn(d, {}, c, q); });
  rejects(s, "empty target scenario", [&] { learn(d, {{{1, 1}, {0, 0}}}, c, q); });
  rejects(s, "nonfinite score", [&] { learn(d, {{{NAN, 1}}}, c, q); });
  rejects(s, "negative cost", [&] { learn(d, {g}, {d, {-1, 2}, 1.}, q); });
  rejects(s, "negative capacity", [&] { learn(d, {g}, {d, {1, 2}, -1.}, q); });
  c.access = {{{0, 0}, 0, 1}};
  rejects(s, "empty group", [&] { learn(d, {g}, c, q); });
  c.access = {{{1, 1}, .8, 1}};
  rejects<std::domain_error>(s, "inconsistent access and capacity", [&] { learn(d, {g}, c, q); });
}

int main() {
  Suite s;
  objectives(s);
  constraints(s);
  fractional_oracle(s);
  errors(s);
  return s.done();
}

// Standard input is prepared by examples/jobs.py. Only aggregate results
// and fitted population-level rules are printed.
#include <economics/targeting/learning.hpp>
#include <economics/targeting/allocation.hpp>
#include <economics/targeting/randomization.hpp>
#include <iomanip>
#include <iostream>
#include <string>

using namespace economics::targeting;

namespace {
struct Data {
  Sample development, evaluation;
  Labels folds;
};
Data read() {
  Data d;
  for (Index i = 0; i < 445; ++i) {
    Index fold;
    int z;
    double education, before74, before75, no_degree, y;
    if (!(std::cin >> fold >> z >> education >> before74 >> before75 >> no_degree >> y) || fold > 5 || (z != 0 && z != 1))
      throw std::invalid_argument("expected the validated experimental panel from jobs.py");
    Observation row{{i, {education, before74, before75, no_degree}}, 0, z == 1, std::min(20000., y)};
    if (fold == 5)
      d.evaluation.push_back(row);
    else {
      d.development.push_back(row);
      d.folds.push_back(fold);
    }
  }
  if (d.development.size() != 267 || d.evaluation.size() != 178) throw std::invalid_argument("unexpected split");
  require_disjoint(d.development, d.evaluation);
  return d;
}
void print(const char* name, const Vector& x) {
  std::cout << name;
  for (auto v : x)
    std::cout << ' ' << v;
  std::cout << '\n';
}
} // namespace

int main() {
  auto data = read();
  auto scores = cross_fit(data.development, data.folds, .1).scores;
  auto train = roster(data.development), test = roster(data.evaluation);
  auto n = test.size();
  Vector group, tilt_a, tilt_b;
  for (auto& p : test)
    group.push_back(p.x[3]);
  for (auto& p : train) {
    bool earnings = p.x[1] > 0 || p.x[2] > 0;
    tilt_a.push_back(earnings ? 3. : 1.);
    tilt_b.push_back(earnings ? 1. : 3.);
  }
  double without_diploma = std::accumulate(group.begin(), group.end(), 0.);
  double floor = std::ceil(.35 * without_diploma) / without_diploma;
  double share = 71. / n;
  Constraints jobs{test, Vector(n, 1.), share, {{Vector(n, 1.), share, share}, {group, floor, 1.}}};
  Search search{{{0, 8}, {0, 9}, {0, 10}, {0, 11}, {1, 0}, {1, 1000}, {1, 3000}, {2, 0}, {2, 1000}, {2, 3000}}, 2, 20};
  Scenario main{scores.gains};
  std::vector<Scenario> settings{main, {scores.gains, tilt_a}, {scores.gains, tilt_b}};
  auto nominal = learn(train, {main}, jobs, search);
  auto robust = learn(train, settings, jobs, search, Criterion::minimax_regret);
  auto left = nominal.rule.allocate(test), right = robust.rule.allocate(test);
  Vector lottery(n, share);
  auto pred = OutcomeModel(data.development, .1).predict(test);

  // Only now use evaluation outcomes and assignments for estimates.
  auto q = gain(right, lottery);
  auto results = evaluate(data.evaluation, pred,
                          {value(lottery), value(left), value(right), gain(left, lottery), q, gain(right, left)},
                          FiniteSample{{0., 20000.}});
  auto evaluate_mix = [&] {
    Vector with, without;
    for (auto& p : test) {
      bool earnings = p.x[1] > 0 || p.x[2] > 0;
      with.push_back(earnings);
      without.push_back(!earnings);
    }
    auto groups =
        evaluate(data.evaluation, pred, {reweight(q, test, with), reweight(q, test, without)}, FiniteSample{{0., 20000.}});
    return composition(groups, {.2, .3}, {.7, .8});
  };
  auto mix = evaluate_mix();
  auto test_null = sharp_test(data.evaluation, pred, {q}, 0., {100000, 49999, 918});
  std::cout << std::setprecision(16);
  auto rule = [](auto& fit) {
    auto& tree = fit.rule.partition;
    Vector out;
    for (auto& split : {tree.root, tree.left, tree.right}) {
      out.push_back(split ? double(split->feature) : -1.);
      out.push_back(split ? split->threshold : 0.);
    }
    out.insert(out.end(), fit.rule.rates.begin(), fit.rule.rates.end());
    return out;
  };
  print("nominal", rule(nominal));
  print("robust", rule(robust));
  print("scores", {std::accumulate(scores.gains.begin(), scores.gains.end(), 0.) / scores.gains.size(), nominal.objective,
                   robust.objective});
  print("robust_gains", robust.gains);
  print("benchmarks", robust.benchmark);
  print("access", {nominal.cost, robust.cost, nominal.access[1], robust.access[1], floor});
  print("estimates", results.estimates);
  print("se", results.standard_errors);
  print("covariance", results.covariance.a);
  print("confidence", {results.bounds[4].simultaneous.low, results.bounds[4].simultaneous.high});
  print("identification", {results.bounds[4].identification.low, results.bounds[4].identification.high});
  print("sharp_null", {test_null.statistic[0], test_null.p[0]});
  print("composition", {mix.worst.value, mix.best.value, mix.simultaneous->low, mix.simultaneous->high});
}

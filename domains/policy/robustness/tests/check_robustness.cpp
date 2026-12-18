#include <policy/robustness/robustness.hpp>
#include <calx/verification/check.hpp>
#include <tyche/decision/choice.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace {
using namespace policy::robustness;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
double weighted(const Values& p, const Values& x) { return std::inner_product(p.begin(), p.end(), x.begin(), 0.); }
bool valid(const Weights& w, const Values& p) {
  if (p.size() != w.dimension || std::abs(std::accumulate(p.begin(), p.end(), 0.) - 1) > 1e-8 ||
      *std::min_element(p.begin(), p.end()) < 0)
    return false;
  for (const auto& b : w.constraints) {
    const double x = weighted(p, b.coefficients);
    if (!(x >= b.minimum - 1e-8 && x <= b.maximum + 1e-8)) return false;
  }
  if (w.variation) {
    double d = 0;
    for (std::size_t i = 0; i < p.size(); ++i)
      d += std::abs(p[i] - w.variation->reference[i]);
    if (d > 2 * w.variation->radius + 1e-8) return false;
  }
  return true;
}

void rankings(Suite& s) {
  const Scales scales({{10, 5, 0}, {0, 1, 3}, {0, 1}});
  s.require("monotone segment contributions", scales.encode(Values{5, 2, .5}) == Values{1, 0, 1, .5, .5});
  Weights w(scales.dimensions());
  w.constraints = {scales.swing(0, .25, .6), scales.swing(1, .25, .6), scales.swing(2, .1, .25),
                   scales.prefer(Values{5, 1, 0}, Values{10, 3, 0}, .05)};
  const auto u = scales.encode(Alternatives{{1, .3, .2}, {8, 2.6, .9}, {5, 1.6, .6}, {8, 1, .4}, {4, 1.2, .55}});
  const auto r = compare(w, u);
  const std::array low{.39, .405, .39, .18, .4675}, high{.71, .835, .96, .76, .955}, regret{.48, .33, .205, .47, .1025};
  s.require("unique robust choice", r.minimax_regret == std::vector<std::size_t>{4});
  for (std::size_t i = 0; i < u.size(); ++i) {
    const auto& a = r.options[i];
    s.check("HiGHS value minimum", a.value.lower.value - low[i], 2e-10);
    s.check("HiGHS value maximum", a.value.upper.value - high[i], 2e-10);
    s.check("HiGHS maximum regret", a.max_regret - regret[i], 2e-10);
    s.require("joint optimum possible", bool(a.best_weights) == (i != 3) && !a.necessarily_best);
    s.require("weight restrictions",
              valid(w, a.value.lower.weights) && valid(w, a.value.upper.weights) && valid(w, a.regret_weights));
    s.check("weights certify regret",
            weighted(a.regret_weights, u[a.competitor]) - weighted(a.regret_weights, u[i]) - a.max_regret, 1e-10);
    for (std::size_t j = 0; j < u.size(); ++j) {
      s.check("reversing a comparison", r.margins[i][j].lower.value + r.margins[j][i].upper.value, 1e-10);
      if (a.best_weights)
        s.require("one witness beats every comparator",
                  valid(w, *a.best_weights) &&
                      weighted(*a.best_weights, u[i]) >= weighted(*a.best_weights, u[j]) - 1.1e-9);
    }
  }
  // The middle alternative can beat each rival separately. There is no single
  // shared weight vector that beats both. It still minimizes worst regret.
  const auto joint = compare(Weights(2), {{1, 0}, {.4, .4}, {0, 1}});
  s.require("possible against each separately",
            joint.margins[1][0].upper.value > .39 && joint.margins[1][2].upper.value > .39);
  s.require("impossible joint winner", !joint.options[1].best_weights);
  s.require("minimax need not be a possible winner", joint.minimax_regret == std::vector<std::size_t>{1});
  const auto tied = compare(Weights(2), {{1, 1}, {1, 1}, {.5, .7}});
  s.require("retain all ties", tied.minimax_regret == std::vector<std::size_t>{0, 1} && tied.options[0].necessarily_best &&
                                   tied.options[1].necessarily_best);
}

void scenarios(Suite& s) {
  Weights w(4);
  w.variation = Variation{{.5, .25, .15, .1}, .2};
  w.constraints = {{{0, 0, 1, 1}, .15, .32}, {{0, 1, 2, 3}, 0, 1.2}};
  const std::array plans{Plan{{1, 3, 12, 29}, {false, false, true, true}},
                         Plan{{4, 6, 8, 10}, {false, false, false, false}},
                         Plan{{3, 4, 6, 15}, {false, false, false, true}}};
  const auto result = stress_test(w, plans, .4, .30);
  const std::array low{2.95, 4.9, 3.6}, high{10.12, 6.38, 6.91}, failure{.32, 0., .3}, regret{5.82, 2.85, 2.7},
      tails{22.95, 9.1, 12.35};
  s.require("oracle includes all policies", result.oracle_loss == Values{1, 3, 6, 10});
  for (std::size_t i = 0; i < plans.size(); ++i) {
    const auto& a = result.plans[i];
    s.check("HiGHS worst expected loss", a.expected_loss.upper.value - high[i], 1e-10);
    s.check("HiGHS best expected loss", a.expected_loss.lower.value - low[i], 1e-10);
    s.check("HiGHS probability of failure", a.worst_failure.value - failure[i], 1e-10);
    s.check("HiGHS oracle regret", a.regret.value - regret[i], 1e-10);
    s.check("tail threshold representation", a.tail.mean - tails[i], 1e-10);
    s.require("tail law satisfies moment and distance bounds", valid(w, a.tail.probabilities));
    s.require("tail weights form a law", valid(Weights(4), a.tail.tail_weights));
    for (std::size_t j = 0; j < 4; ++j)
      s.require("tail overlap including atoms", a.tail.tail_weights[j] * .4 <= a.tail.probabilities[j] + 1e-9);
    s.check("tail witness", weighted(a.tail.tail_weights, plans[i].loss) - a.tail.mean, 1e-10);
    s.require("feasible at boundary", a.feasible == (i != 0));
  }
  s.require("smallest worst expected loss", result.lowest_worst_mean == std::vector<std::size_t>{1});
  s.require("smallest tail", result.lowest_worst_tail == std::vector<std::size_t>{1});
  s.require("regret selects another plan", result.lowest_worst_regret == std::vector<std::size_t>{2});
  const auto none = stress_test(w, std::span(plans).first(1), .4, .2);
  s.require("no feasible plan",
            none.lowest_worst_mean.empty() && none.lowest_worst_regret.empty() && none.lowest_worst_tail.empty());
  s.check("unit tail equals worst mean", worst_tail(w, plans[0].loss, 1.).mean - high[0], 1e-10);

  Weights fixed(3);
  fixed.variation = Variation{{.2, .7, .1}, 0};
  const Values signed_loss{-5, 0, 10};
  s.check("split boundary atom", worst_tail(fixed, signed_loss, .25).mean - 4, 1e-11);
  s.check("fixed mean", attainable(fixed, signed_loss).lower.value, 1e-11);
  s.check("worst tail with unrestricted law", worst_tail(Weights(3), signed_loss, .25).mean - 10, 1e-11);
  fixed.limit(0, .3, .8);
  s.require("inconsistent probability and distance bounds", rejects([&] { attainable(fixed, signed_loss); }));
  Weights large(25);
  large.limit(0, 0, .4);
  Values amounts(25, 1e10);
  amounts[0] += 10;
  s.check("large common cost shift", attainable(large, amounts).upper.value - 1e10 - 4, 1e-5);
}

void cross_check(Suite& s) {
  // Small credal sets can also be tested by exhaustive vertex enumeration.
  double error = 0;
  bool accepted = true;
  for (int seed = 1; seed <= 80; ++seed) {
    const int n = 2 + seed % 5;
    Values lo(n), hi(n), value(n);
    Weights w(n);
    for (int j = 0; j < n; ++j) {
      lo[j] = (.01 + .04 * ((j + seed) % 3)) / n;
      hi[j] = std::min(1., (1.1 + .4 * ((j + seed * 7) % 5)) / n);
      value[j] = std::sin((seed + j) * 1.14);
      w.limit(j, lo[j], hi[j]);
    }
    const auto set = tyche::decision::credal_from_bounds(lo, hi);
    const auto r = attainable(w, value);
    error = std::max({error, std::abs(tyche::decision::lower_expectation(set, value) - r.lower.value),
                      std::abs(tyche::decision::upper_expectation(set, value) - r.upper.value)});
    accepted &= valid(w, r.lower.weights) && valid(w, r.upper.weights);
  }
  s.check("expectation extrema vs 80 sets of vertices", error, 3e-12);
  s.require("vertex feasibility", accepted);
}

void invalid(Suite& s) {
  s.require("unordered anchors", rejects([] { Scales({{5, 4, 6}}); }));
  s.require("repeated anchors", rejects([] { Scales({{5, 5}}); }));
  const Scales scale({{0, 5, 10}});
  s.require("no extrapolation", rejects([&] { scale.encode(Values{15}); }));
  s.require("wrong criterion count", rejects([&] { scale.encode(Values{5, 1}); }));
  s.require("no options", rejects([] { compare(Weights(2), {}); }));
  s.require("nonfinite performance", rejects([] { compare(Weights(2), {{1, NAN}}); }));
  s.require("no dimensions", rejects([] { Weights w(0); }));
  s.require("invalid radius", rejects([] {
              Weights w(1);
              w.variation = Variation{{1.}, -.2};
              attainable(w, Values{1});
            }));
  s.require("invalid reference weights", rejects([] {
              Weights w(2);
              w.variation = Variation{{1., 1.}, .2};
              attainable(w, Values{1, 2});
            }));
  s.require("invalid constraints", rejects([] {
              Weights w(2);
              w.limit(0, .8, .3);
              attainable(w, Values{1, 2});
            }));
  s.require("empty tail", rejects([] { worst_tail(Weights(2), Values{1, 2}, 0); }));
  s.require("failure support", rejects([] { stress_test(Weights(2), std::array{Plan{{1, 2}, {true}}}, .2, .8); }));
}
} // namespace
int main() {
  Suite s;
  rankings(s);
  scenarios(s);
  cross_check(s);
  invalid(s);
  return s.done();
}

#include "common.hpp"
#include <peira/quasi/difference_in_differences.hpp>
#include <random>

namespace {
void balances(Suite& s) {
  auto fit = balance({{0}, {2}}, Series{.2}, 0, false);
  s.check("linear interpolation", worst(fit.weights, {.9, .1}), 1e-12);
  const auto regular = balance({{0}, {2}}, Series{.2}, 1, false);
  s.check("regularized interpolation", regular.weights[1] - 1.4 / 6, 1e-12);
  fit = balance({{0}, {2}}, Series{4}, 0, false);
  s.check("hull edge", worst(fit.weights, {0, 1}), 0);
  s.check("gap between target and hull", fit.rms - 2, 0);
  const auto intercept = balance({{1, 2}, {3, 1}}, Series{13, 11}, 0, true);
  s.check("free intercept", intercept.intercept - 10, 1e-12);
  s.check("free intercept fit", intercept.rms, 1e-12);
  const auto flat = balance({{1, 1}, {3, 3}, {2, 2}}, Series{4, 4}, 0, true);
  s.check("uninformative uniform", flat.effective_size - 3, 1e-14);
  s.check("constant fit", flat.intercept - 2, 1e-14);
  const auto same = balance({{3, 4}, {3, 4}, {3, 4}}, Series{6, 5}, 0, false);
  s.check("exchangeable identical donors", worst(same.weights, Series(3, 1. / 3)), 1e-14);
  // A repeated history receives twice the mass of a single otherwise
  // identical donor in the ridge penalty.
  auto mixed = balance({{0}, {2}, {0}}, Series{.5}, 1, false);
  s.check("regularized duplicates", worst(mixed.weights, {4. / 11, 3. / 11, 4. / 11}), 1e-11);
  auto perm = balance({{2}, {0}, {0}}, Series{.5}, 1, false);
  s.check("duplicate group permutation", perm.weights[0] - mixed.weights[1], 0);
  auto tied = balance({{0, 1}, {5, 6}, {2, 0}}, Series{1, 2}, .5, true);
  s.check("same pre trend after intercept", tied.weights[0] - tied.weights[1], 0);
  const auto scale = balance({{0, .125}, {.625, .75}, {.25, 0}}, Series{.125, .25}, .0625, true);
  s.check("rescaled duplicate history", worst(tied.weights, scale.weights), 1e-12);
  s.check("rescaled intercept", tied.intercept - 8 * scale.intercept, 1e-12);
  s.require("negative zeta", rejected([] { balance({{1}}, Series{1}, -1, true); }));
  s.require("empty", rejected([] { balance({}, Series{1}, 0, true); }));
  s.require("ragged", rejected([] { balance({{1, 2}}, Series{1}, 0, true); }));
  s.require("nonfinite", rejected([] { balance({{1}}, Series{NAN}, 0, true); }));
  s.require("bad tolerance", rejected([] { balance({{1}}, Series{1}, 0, true, {0, 1}); }));
  bool failed = false;
  try {
    balance({{1}, {3}}, Series{5}, 0, false, {1e-10, 1});
  } catch (const std::runtime_error&) {
    failed = true;
  }
  s.require("no silent partial solution", failed);
}

void certify(Suite& s) {
  // Recompute the unscaled KKT certificate directly in outcome space.
  std::mt19937 rng(10429);
  std::normal_distribution<double> normal;
  for (std::size_t j = 0; j < 16; ++j) {
    const std::size_t n = 3 + j, k = 2 + j % 6;
    Rows donors(n, Series(k));
    Series target(k);
    for (auto& row : donors)
      for (double& x : row)
        x = normal(rng);
    for (double& y : target)
      y = 2 * normal(rng);
    const double z = j % 3 ? .02 : 0;
    const auto r = balance(donors, target, z, j % 2);
    s.require("weights nonnegative", *std::min_element(r.weights.begin(), r.weights.end()) >= 0);
    s.check("unit mass", std::accumulate(r.weights.begin(), r.weights.end(), 0.) - 1, 1e-13);
    Series residual(k, r.intercept);
    for (std::size_t t = 0; t < k; ++t) {
      for (std::size_t i = 0; i < n; ++i)
        residual[t] += r.weights[i] * donors[i][t];
      residual[t] -= target[t];
    }
    double weighted = 0, smallest = INFINITY;
    for (std::size_t i = 0; i < n; ++i) {
      const double gradient =
          2 * (std::inner_product(donors[i].begin(), donors[i].end(), residual.begin(), 0.) / k + z * z * r.weights[i]);
      weighted += gradient * r.weights[i];
      smallest = std::min(gradient, smallest);
    }
    s.check("direct dual gap", weighted - smallest - r.gap, 2e-13);
    s.require("gap tolerance met", r.gap <= 1e-11 * r.scale * r.scale);
  }
}

void effects(Suite& s) {
  auto p = sample();
  auto x = fit(p);
  s.check("SciPy contrast", x.effect.estimate - 3.2968945140925037, 2e-6);
  s.check("SciPy event effects", worst(x.effect.effects, {2.279078820424, 3.426341005709, 4.185263716145}), 2e-6);
  s.check("unit balance", worst(x.unit.weights, {.312362161216, .065877411672, .24477129452, .182693393533, .19429573906}),
          1e-6);
  s.check("time balance", worst(x.time.weights, {0, 0, 0, 0, 1. / 12, 11. / 12}), 1e-10);
  s.check("pre falsification", backtest(p, 2).effect.estimate - 1.14436361798836, 2e-6);
  s.check("constant weights DID", did(p).estimate - 5.61666666666666, 1e-12);
  std::vector<int> treated, post;
  Series outcomes;
  for (const auto* group : {&p.controls, &p.treated})
    for (const auto& row : *group)
      for (std::size_t t = 0; t < row.size(); ++t) {
        outcomes.push_back(row[t]);
        treated.push_back(group == &p.treated);
        post.push_back(t >= p.pre);
      }
  const auto peira = peira::quasi::difference_in_differences(outcomes, treated, post);
  s.check("Peira saturated regression", peira.estimate - did(p).estimate, 1e-12);
  for (auto& y : p.treated)
    for (std::size_t j = p.pre; j < y.size(); ++j)
      y[j] += 7;
  auto changed = fit(p);
  s.check("pre unit weights unaffected", worst(changed.unit.weights, x.unit.weights), 0);
  s.check("time fit uses controls", worst(changed.time.weights, x.time.weights), 0);
  s.check("event shift", changed.effect.estimate - x.effect.estimate - 7, 1e-12);
  p = sample();
  for (auto group : {&p.treated, &p.controls}) {
    std::size_t j = 0;
    for (auto& row : *group) {
      ++j;
      for (std::size_t t = 0; t < row.size(); ++t)
        row[t] += 3 * t * t + j * 17;
    }
  }
  changed = fit(p, Settings{x.unit_zeta, x.time_zeta});
  s.check("additive unit and time effects at fixed penalties", worst(x.effect.effects, changed.effect.effects), 1e-9);
  p = sample();
  for (auto group : {&p.treated, &p.controls})
    for (auto& row : *group)
      for (double& v : row)
        v *= .01;
  auto scaled = fit(p);
  s.check("outcome scaling", scaled.effect.estimate - .01 * x.effect.estimate, 1e-12);
  s.check("noise scaling", noise_level(p) - noise_level(sample()) * .01, 1e-12);
  Panel simple{{{10, 13}, {20, 23}}, {{9, 17}}, 1};
  s.check("one pre period known penalties", fit(simple, {1, 1}).effect.estimate - 5, 1e-12);
  s.require("no difference noise estimate", rejected([&] { fit(simple); }));
  s.require("negative weight", rejected([&] { contrast(simple, Series{-.1, 1.1}, Series{1}); }));
  s.require("wrong total", rejected([&] { contrast(simple, Series{.5, .4}, Series{1}); }));
  s.require("no pre observations", rejected([&] {
              simple.pre = 0;
              fit(simple);
            }));
  s.require("no holdout", rejected([&] { backtest(p, 0); }));
  s.require("no controls", rejected([] { fit({{}, {{1, 2}}, 1}); }));
  s.require("ragged panel", rejected([] { fit({{{1, 2}}, {{1}}, 1}); }));
  s.require("missing value", rejected([] { fit({{{1, 2}}, {{1, NAN}}, 1}); }));
}
} // namespace
int main() {
  Suite s;
  balances(s);
  certify(s);
  effects(s);
  return s.done();
}

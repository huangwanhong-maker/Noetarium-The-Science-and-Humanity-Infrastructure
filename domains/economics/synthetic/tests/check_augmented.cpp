#include "common.hpp"
#include <economics/synthetic/augmented.hpp>
#include <peira/quasi/synthetic.hpp>

namespace {
void examples(Suite& s) {
  const auto p = sample();
  const auto a = augment(p, 4);
  s.check("SCM boundary", worst(a.anchor.weights, {0, 0, 0, 1, 0}), 1e-10);
  s.check("SCM gap", worst(a.original.effects, {6.5, 8, 9.5}), 1e-10);
  s.check("outcome regression", worst(a.corrected.effects, {3.89498802884, 5.939139213337, 7.515675057468}), 1e-8);
  s.check("implicit ridge weights",
          worst(a.weights, {.485053671269, -.306499214428, -.506309585796, 1.093920742508, .233834386447}), 1e-8);
  s.check("negative mass", a.negative_mass - .812808800224, 1e-8);
  s.require("fit improves with extrapolation", a.corrected.pre_rms < a.original.pre_rms && a.squared_norm > 1);
  s.check("Peira anchor",
          worst(peira::quasi::synthetic_control(a.original.treated, p.controls, p.pre, false).weights, a.anchor.weights),
          1e-7);
  const auto limit = augment(p, 1e15);
  s.check("large ridge tends to anchor", worst(limit.weights, limit.anchor.weights), 1e-12);
  Panel small{{{1, 4}, {3, 10}}, {{4, 15}}, 1};
  const auto dual = augment(small, 2);
  // With centered pre values -1 and +1 and residual 1, corrections
  // are -1/4 and +1/4. The predicted control is 11.5.
  s.check("time-space correction", worst(dual.weights, {-.25, 1.25}), 1e-12);
  s.check("corrected effect", dual.corrected.estimate - 3.5, 1e-12);
  small.treated[0][0] = 2;
  const auto exact = augment(small, .1);
  s.check("perfect pre balance", exact.correction_norm, 1e-12);
  s.check("no negative mass", exact.negative_mass, 0);
  s.check("single donor remains sole donor", augment({{{1, 2}}, {{3, 4}}, 1}, 1).weights[0] - 1, 0);
}
void forecasts(Suite& s) {
  auto p = sample();
  const Series grid{.1, 1, 10, 100};
  const auto x = tune(p, grid, 3);
  s.check("rolling validation", worst(x.rms, {3.203274225895, 3.039128667722, 3.100103831971, 3.493031399191}), 2e-6);
  s.require("chosen ridge", x.selected == 1 && x.model.ridge == 1 && x.errors.at(0).size() == 3);
  for (auto group : {&p.controls, &p.treated})
    for (auto& row : *group)
      for (std::size_t t = p.pre; t < row.size(); ++t)
        row[t] = 10000 * t;
  const auto changed = tune(p, grid, 3);
  s.check("no post leakage", worst(x.rms, changed.rms), 0);
  s.check("no post outcomes in weights", worst(x.model.weights, changed.model.weights), 0);
  s.check("constant post outcome", changed.model.corrected.estimate, 1e-9);
  p = sample();
  p.treated[0][5] += 50;
  const auto later = tune(p, grid, 3);
  s.check("no future pre leakage", later.errors[0][0] - x.errors[0][0], 0);
  s.check("later forecast changes", later.errors[0][2] - x.errors[0][2] - 25, 1e-11);
  const auto flat = tune({{{0, 0, 0, 0}, {0, 0, 0, 0}}, {{1, 1, 1, 1}}, 3}, grid, 1);
  s.require("strongest penalty on equality", flat.selected == 3);
  s.require("no validation folds", rejected([&] { tune(p, grid, 6); }));
  s.require("missing grid", rejected([&] { tune(p, {}, 3); }));
  s.require("no initial observations", rejected([&] { tune(p, grid, 0); }));
  s.require("zero ridge", rejected([&] { augment(p, 0); }));
  s.require("negative anchor", rejected([&] { augment(p, 1, -.1); }));
  s.require("missing ridge", rejected([&] { augment(p, NAN); }));
}

void stationarity(Suite& s) {
  // For the penalized augmented objective the gradient must be constant
  // across donors because only the adding-up constraint remains.
  auto p = sample();
  for (std::size_t t = 1; t <= 7; ++t) {
    p.pre = t;
    const auto a = augment(p, 2.5, .4);
    Series gradient;
    for (std::size_t i = 0; i < p.controls.size(); ++i) {
      double g = 2.5 * (a.weights[i] - a.anchor.weights[i]);
      for (std::size_t j = 0; j < t; ++j)
        g -= p.controls[i][j] * a.corrected.gap[j];
      gradient.push_back(g);
    }
    s.check("KKT equality", worst(gradient, Series(gradient.size(), gradient[0])), 1e-8);
    s.check("affine sum", std::accumulate(a.weights.begin(), a.weights.end(), 0.) - 1, 1e-13);
    auto scale = p;
    for (auto group : {&scale.controls, &scale.treated})
      for (auto& row : *group)
        for (auto& x : row)
          x *= 7;
    s.check("ridge scales quadratically", worst(augment(scale, 2.5 * 49, .4 * 7).weights, a.weights), 1e-10);
  }
}
} // namespace
int main() {
  Suite s;
  examples(s);
  forecasts(s);
  stationarity(s);
  return s.done();
}

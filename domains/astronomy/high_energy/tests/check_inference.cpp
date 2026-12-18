#include "common.hpp"
namespace {
void study(Suite& s) {
  std::array data{mock(0), mock(1), mock(0)};
  Options options{true, {.06, .12}};
  auto fit1 = fit(data, {-1., 2.6, .03, 1.}, options);
  auto fit2 = fit(data, {.4, 2.1, .3, 1.}, options);
  s.check("multi-start", fit1.model.index - fit2.model.index, 1e-8);
  s.check("multi-start curvature", fit1.model.curvature - fit2.model.curvature, 1e-8);
  s.require("ordering", fit1.shifts[0] > fit1.shifts[1]);
  s.check("differential calibration", fit1.shifts[0] - fit1.shifts[1] - .08, .012);
  auto v = evaluate(data, fit1.model, options, fit1.shifts);
  for (int j = 0; j < 5; ++j) {
    s.check("stationarity", v.gradient[j], 2e-5);
    for (int k = 0; k < 5; ++k) {
      double product = 0;
      for (int i = 0; i < 5; ++i)
        product += v.information(j, i) * fit1.covariance(i, k);
      s.check("information inverse", product - (j == k), 1e-11);
    }
  }
  const auto law = fit(data, {0., 2., 0., 1.}, Options{false});
  auto curved = fit(data, law.model);
  s.require("penalized improvement", fit1.deviance + fit1.penalty < curved.deviance);
  s.require("nested models", curved.deviance < law.deviance);
  s.require("dimension", law.covariance.n == 2 && curved.covariance.n == 3 && fit1.covariance.n == 5);
  s.require("flux and uncertainty", flux(fit1, .1, 10).flux > 0 && flux(fit1, .1, 10).se > 0);
  auto repivot = fit(data, fit1.model.at_pivot(.38), options);
  for (bool energy : {false, true}) {
    auto a = flux(fit1, .2, 3., energy), b = flux(repivot, .2, 3., energy);
    s.check("pivot fit", a.flux / b.flux - 1, 2e-8);
    s.check("pivot uncertainty", a.se / b.se - 1, 2e-8);
  }
  auto fixed = data;
  for (auto& d : fixed)
    d.instrument = 0;
  auto shared = fit(fixed, {0., 2., 0., 1.}, Options{true, {.04}});
  s.check("a common shift is confounded", shared.shifts.at(0), 1e-8);
  s.check("no improvement", shared.deviance - curved.deviance, 1e-8);
  s.require("uncertainty includes confounding", flux(shared, .2, 3.).se > flux(curved, .2, 3.).se);
  s.require("undeclared instrument", rejects([&] { fit(data, fit2.model, Options{true, {.1}}); }));
  s.require("invalid width", rejects([&] { fit(data, fit2.model, Options{true, {0., .1}}); }));
  s.require("empty sample", rejects([&] { fit({}, fit2.model); }));
  s.require("insufficient iterations",
            rejects<std::runtime_error>([&] { fit(data, {0., 2., 0., 1.}, Options{true, {}, 1}); }));
  for (auto& b : fixed[0].bins)
    b.exposure = 0;
  s.require("no sensitivity", rejects<std::runtime_error>([&] { fit(std::span(fixed).first(1), fit2.model); }));
}
void derivatives(Suite& s) {
  std::array sample{mock(0), mock(1)};
  for (bool curved : {false, true}) {
    Options opt{curved, {.1, .2}};
    Vector z{.35, 2., .04, -.013};
    if (curved) z.insert(z.begin() + 2, .18);
    auto get = [&](const Vector& x) {
      return evaluate(sample, {x[0], x[1], curved ? x[2] : 0., 1.}, opt, std::span(x).last(2));
    };
    auto base = get(z);
    for (std::size_t j = 0; j < z.size(); ++j) {
      double h = 5e-6;
      auto p = z, m = z;
      p[j] += h;
      m[j] -= h;
      auto plus = get(p), minus = get(m);
      s.check("joint gradient", (plus.value() - minus.value()) / (2 * h) - base.gradient[j], 1e-6);
      for (std::size_t k = 0; k < z.size(); ++k)
        s.check("joint information", (plus.gradient[k] - minus.gradient[k]) / (2 * h) - base.information(j, k), 3e-6);
    }
  }
}
} // namespace
int main() {
  Suite s;
  study(s);
  derivatives(s);
  return s.done();
}

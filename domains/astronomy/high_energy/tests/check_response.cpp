#include "common.hpp"
namespace {
void integrals(Suite& s) {
  Spectrum power{std::log(3.), 2., 0., 1.};
  s.check("many decades", integrate(power, 1.e-18, 1.e12).value / 3.e18 - 1., 1e-13);
  const Spectrum peaked{0., 1., 25 * std::numbers::ln10, 1.};
  s.check("narrow peak in a wide range", integrate(peaked, 1e-5, 1e4).value - std::sqrt(std::numbers::pi) / 5, 1e-12);
  s.check("energy-weighted peak",
          integrate(peaked, 1e-5, 1e4, true).value - std::sqrt(std::numbers::pi) * std::exp(.01) / 5, 1e-12);
  s.require("extreme shape", rejects<std::overflow_error>([] { integrate({0., 1., 1e9, 1.}, .1, 1.); }));
  s.check("power law", integrate(power, .25, 4.).value - 11.25, 2e-13);
  s.check("energy", integrate(power, .25, 4., true).value - 3 * std::log(16.), 2e-13);
  s.check("log shift", integrate(power, .25, 4., false, std::log(2.)).value - 11.25 / 2, 1e-13);
  s.check("log integral invariant", integrate(power, .25, 4., true, .2).gradient[3], 1e-13);
  Spectrum curve{std::log(4.), 2.51, .23, 1.};
  auto shifted = curve.at_pivot(.09);
  for (double x : {.003, .09, 1., 33., 150.})
    s.check("reference invariance", shifted.density(x) / curve.density(x) - 1, 1e-14);
  s.check("curvature convention", curve.density(10.) / (4 * std::pow(10., -2.74)) - 1, 1e-13);
  s.require("empty bin", rejects([&] { integrate(curve, 1., 1.); }));
  s.require("invalid reference", rejects([&] { curve.at_pivot(-1); }));
  s.require("overflow", rejects<std::overflow_error>([] { integrate({1.e3, 2, 1, 1}, 1, 2); }));
}
void migration(Suite& s) {
  Observation obs{{{1, 0, .1}, {0, 2, .5}}, {{1, 2, 4, {.5, .25}}, {2, 4, 2, {0, .75}}}};
  const auto source = fold(obs, {0., 0., 0., 1.});
  s.check("leakage", source[0].value - 2, 1e-13);
  s.check("mixed", source[1].value - 4, 1e-13);
  auto bad = [&] { return rejects([&] { obs.validate(); }); };
  obs.bins[1].probability[0] = .4;
  s.require("probability created", bad());
  obs.bins[1].probability[0] = NAN;
  s.require("invalid probability", bad());
  obs.bins[1].probability[0] = .25;
  obs.bins[1].low = 1.9;
  s.require("overlap", bad());
  obs.bins[1].low = 2;
  obs.bins[1].exposure = -.01;
  s.require("negative area", bad());
  obs.bins[1].exposure = 1;
  obs.bins[1].probability.pop_back();
  s.require("invalid channel count", bad());
}
void derivatives(Suite& s) {
  auto response = mock();
  Vector z{std::log(.83), 2.45, .12, -.2};
  auto get = [&](Vector x) { return fold(response, {x[0], x[1], x[2], .8}, x[3]); };
  auto v = get(z);
  for (int j = 0; j < 4; ++j) {
    auto p = z, m = z;
    double h = 1e-5;
    p[j] += h;
    m[j] -= h;
    auto plus = get(p), minus = get(m);
    for (std::size_t i = 0; i < v.size(); ++i) {
      auto scale = std::max(1., v[i].value);
      s.check("source Jacobian", ((plus[i].value - minus[i].value) / (2 * h) - v[i].gradient[j]) / scale, 2e-9);
      for (int k = 0; k < 4; ++k)
        s.check("source Hessian", ((plus[i].gradient[k] - minus[i].gradient[k]) / (2 * h) - v[i].hessian[k][j]) / scale,
                6e-9);
    }
  }
}
} // namespace
int main() {
  Suite s;
  integrals(s);
  migration(s);
  derivatives(s);
  return s.done();
}

#include "cases.hpp"

namespace {
void location(Suite& s) {
  std::array<Reading, 5> v{{{{0}, 1}, {{1}, 2}, {{3}, 3}, {{3.5}, 2}, {{6}, 12}}};
  Model m{0, {}};
  auto x = fit(m, v);
  s.check("ordinary mean", x.coefficients[0] - 4, 3e-15);
  s.check("HC0", x.covariance(0, 0) - 82. / 25, 8e-15);
  x = fit(m, v, {0, 2});
  s.check("robust location", x.coefficients[0] - 2.5, 1e-10);
  s.check("derivative uses only inliers", x.covariance(0, 0) - 7. / 16, 1e-10);
  s.require("one clipped score", x.clipped == 1 && x.solves > 1);
  Options opt{0, 2};
  opt.iterations = 1;
  s.require("short budget throws", rejects<std::runtime_error>([&] { fit(m, v, opt); }));
  v[4].value = 1000;
  s.check("bounded response", fit(m, v, {0, 2}).coefficients[0] - 2.5, 1e-10);
  v[0].weight = 3;
  s.check("weighted Huber", fit(m, v, {0, 2}).coefficients[0] - 2., 1e-10);
  s.require("negative weight", rejects([&] {
              v[0].weight = -1;
              fit(m, v);
            }));
  v[0].weight = 1;
  s.require("no zero clip", rejects([&] { fit(m, v, {1, 0}); }));
  s.require("bad bandwidth", rejects([&] { fit(m, v, {-1}); }));
  s.require("duplicate time", rejects([&] {
              v[1].when.hour = 0;
              fit(m, v);
            }));
  const std::array<Reading, 4> empty{{{{0}, -5}, {{1}, -3}, {{2}, 3}, {{3}, 5}}};
  s.require("flat Huber optimum", rejects([&] { fit(m, empty, {0, 1}); }));
}
void covariance(Suite& s, double epoch) {
  Model m{epoch, {{28.984104}}, 1};
  std::vector<Reading> d;
  for (int i = 0; i < 65; ++i) {
    double hour = i + ((i * i) % 17) / 32. + (i > 28 ? 24 : 0);
    Window w{epoch + hour, .5, {(hour - 40) / 12}};
    double y = predict(m, Vector{1, .1, .38, -.21}, w);
    d.push_back({w, y + .07 * std::cos(i) + .08 * std::sin(i * .11) + (i % 7 == 2 ? .6 : 0), .5 + (i % 5) * .2});
  }
  for (double h : {0., .1, 1., 1.075, 5.3, 24., 101.})
    for (double c : {.15, 1.e4}) {
      Options options{h, {}};
      if (c < 1) options.clip = c;
      auto r = fit(m, d, options);
      Matrix lhs(4), meat(4);
      Vector normal(4);
      for (std::size_t i = 0; i < d.size(); ++i) {
        auto a = design(m, d[i].when);
        const auto g = d[i].weight * std::clamp(r.residual[i], -c, c);
        for (int k = 0; k < 4; ++k) {
          normal[k] += g * a[k];
          if (std::abs(r.residual[i]) < c)
            for (int l = 0; l < 4; ++l)
              lhs(k, l) += a[k] * a[l] * d[i].weight;
        }
        for (std::size_t j = 0; j < d.size(); ++j) {
          const auto dt = std::abs(d[i].when.hour - d[j].when.hour);
          if (i != j && dt >= h) continue;
          const auto weight = i == j ? 1. : 1. - dt / h;
          auto b = design(m, d[j].when);
          const auto scale = weight * g * d[j].weight * std::clamp(r.residual[j], -c, c);
          for (int k = 0; k < 4; ++k)
            for (int l = 0; l < 4; ++l)
              meat(k, l) += a[k] * b[l] * scale;
        }
      }
      for (double v : normal)
        s.check("estimating equations", v, 2e-9);
      auto diff = lhs * r.covariance * lhs - meat;
      for (auto v : diff.a)
        s.check("all pairs Bartlett oracle", v, 1e-12);
      const Window w{epoch + 123, .3, {4}};
      const auto direction = calx::linalg::solve(lhs, design(m, w));
      double variance = 0;
      for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
          variance += direction[i] * meat(i, j) * direction[j];
      auto z = mean(r, w);
      s.check("fitted mean error", z.standard_error * z.standard_error - variance, 1e-13);
      s.check("point prediction", z.value - r.predict(w), 0);
      auto line = harmonic(r, 0).value();
      s.require("positive polar errors", line.amplitude_se > 0 && line.lag_se > 0);
      double a = r.coefficients[2], b = r.coefficients[3];
      auto v = r.covariance;
      s.check("polar variance trace",
              line.amplitude_se * line.amplitude_se + (a * a + b * b) * line.lag_se * line.lag_se - v(2, 2) - v(3, 3),
              1e-15);
    }
}
} // namespace
int main() {
  Suite s;
  location(s);
  covariance(s, 0);
  covariance(s, 0x1p40);
  return s.done();
}

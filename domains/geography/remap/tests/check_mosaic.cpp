#include <geography/remap/mosaic.hpp>
#include <calx/verification/check.hpp>
#include <numeric>
#include <random>

namespace {
using namespace geography::swath;
using calx::verification::Suite;
constexpr double pi = std::numbers::pi;
Polygon wedge(double left, double right) { return Polygon({{left, 0}, {right, 0}, {0, 90}}); }
double sum(const Field& x) { return std::accumulate(x.begin(), x.end(), 0.); }
void thirds(Suite& s) {
  std::vector<Polygon> pixels{wedge(0, 60), wedge(30, 90)};
  Mosaic m(wedge(0, 90), pixels);
  Field x{1, 7};
  auto z = combine(m, x), w = combine(m, x, Field{3, 1}), both = combine(m, x, {}, 2);
  s.check("partition residual", double(m.residual()), 2e-15);
  s.require("distinct memberships", m.zones().size() == 3);
  s.check("unique area", double(z.area) - pi / 2, 1e-15);
  s.check("area with repeats", double(z.sampled) - 2 * pi / 3, 1e-15);
  s.check("no uncovered strip", double(z.multiplicity[0]), 1e-15);
  s.check("single", double(z.multiplicity[1]) - pi / 3, 1e-15);
  s.check("double", double(z.multiplicity[2]) - pi / 6, 1e-15);
  s.check("uniform", *z.mean - 4, 1e-15);
  s.check("weighted only where observed", *w.mean - 3.5, 1e-15);
  s.check("shared strip weighted", w.coefficients[0] - 7. / 12, 1e-15);
  s.check("sum of weights", sum(w.coefficients) - 1, 1e-15);
  s.check("depth selection", double(both.area) - pi / 6, 1e-15);
  s.check("depth mean", *both.mean - 4, 1e-15);
  s.require("unavailable depth", !combine(m, x, {}, 3).mean);
  auto a = combine(m, Field{1, NAN}, Field{1, 0});
  s.check("masked value", *a.mean - 1, 1e-15);
  s.check("masked gap", double(a.multiplicity[0]) - pi / 6, 1e-15);
}
void comparisons(Suite& s) {
  std::vector<Polygon> pixels{wedge(0, 30), wedge(30, 60), wedge(60, 90), wedge(20, 50), wedge(50, 80)};
  Mosaic m(wedge(0, 90), pixels);
  Field x{7, 1, 4, 2, 3}, a{1, 1, 1, 0, 0}, b{0, 0, 0, 1, 1};
  auto z = compare(m, x, a, b);
  s.check("joint support", double(z.first.area) - pi / 3, 1e-15);
  s.check("same support", double(z.first.area - z.second.area), 0);
  s.check("first restricted mean", *z.first.mean - 3, 1e-15);
  s.check("second restricted mean", *z.second.mean - 2.5, 1e-15);
  s.check("paired contrast", *z.change + .5, 1e-15);
  s.check("local rms", *z.rms - std::sqrt(33. / 6), 1e-15);
  s.check("separately averaged change", *combine(m, x, b).mean - *combine(m, x, a).mean + 1.5, 1e-15);
  s.check("contrast adjoint", std::inner_product(x.begin(), x.end(), z.coefficients.begin(), 0.) - *z.change, 1e-15);
  s.check("shift invariance", sum(z.coefficients), 1e-15);
  using geography::remap::covariance;
  s.check("shared calibration cancels",
          covariance(z.coefficients, z.coefficients, Field(5), std::vector<Field>{Field(5, 3)}), 1e-28);
  s.check("source variance", covariance(z.coefficients, z.coefficients, Field(5, 1)) - 32. / 36, 1e-15);
  auto reverse = compare(m, x, b, a);
  s.check("swapped days", *reverse.change + *z.change, 1e-15);
  s.check("identical days", *compare(m, x, a, a).rms, 0);
  auto empty = compare(m, x, Field{1, 0, 0, 0, 0}, Field{0, 1, 1, 0, 0});
  s.require("no area on common edge", !empty.first.mean && !empty.second.mean && !empty.change && !empty.rms);
}
void repeats(Suite& s) {
  auto window = wedge(161, 224);
  Polygon hole({{183, 30}, {190, 30}, {185, 50}});
  std::vector<Polygon> pixels(15, hole);
  pixels.push_back(wedge(0, 10));
  Mosaic m(window, pixels);
  auto x = combine(m, Field(16, -5));
  s.check("15-fold area", double(x.area - hole.solid_angle()), 1e-15);
  s.check("15-fold uncovered", double(x.multiplicity[0] - window.solid_angle() + hole.solid_angle()), 1e-15);
  s.check("15-fold common value", *x.mean + 5, 1e-15);
  s.check("far pixel", x.coefficients[15], 0);
  s.check("15-fold multiplicity", double(x.multiplicity[15] - x.area), 0);
  s.check("15 samples", double(x.sampled / x.area) - 15, 1e-14);
  Mosaic none(window, {});
  auto empty = combine(none, {});
  s.require("empty swath", !empty.mean && empty.multiplicity.size() == 1);
  s.check("entire gap", double(empty.multiplicity[0] - window.solid_angle()), 1e-15);
}
void omnibus(Suite& s) {
  // Independent enumeration of 90 one-degree sectors for each draw.
  std::mt19937 rng(38);
  double max_area = 0, max_mean = 0, max_sampling = 0;
  for (int rep = 0; rep < 100; ++rep) {
    std::vector<Polygon> polygons;
    Field v(12), w(12);
    std::vector<int> lo(12), hi(12);
    for (int k = 0; k < 12; ++k) {
      lo[k] = int(rng() % 100) - 20;
      hi[k] = lo[k] + 1 + int(rng() % 60);
      v[k] = int(rng() % 29) - 13;
      w[k] = rng() % 5;
      polygons.push_back(wedge(lo[k], hi[k]));
    }
    auto z = combine(Mosaic(wedge(0, 90), polygons), v, w, 2);
    int length = 0, samples = 0;
    double integral = 0;
    for (int c = 0; c < 90; ++c) {
      double mass = 0, y = 0;
      int count = 0;
      for (int k = 0; k < 12; ++k)
        if (lo[k] <= c && hi[k] > c && w[k] > 0) {
          mass += w[k];
          y += w[k] * v[k];
          ++count;
        }
      if (count >= 2) {
        ++length;
        samples += count;
        integral += y / mass;
      }
    }
    max_area = std::max(max_area, std::abs(double(z.area) * 180 / pi - length));
    max_sampling = std::max(max_sampling, std::abs(double(z.sampled) * 180 / pi - samples));
    max_mean = std::max(max_mean, std::abs(*z.mean - integral / length));
  }
  s.check("100 overlapping swaths by enumeration", max_area, 1e-12);
  s.check("enumerated repeats", max_sampling, 1e-12);
  s.check("enumerated local weighting", max_mean, 3e-14);
}
void invalid(Suite& s) {
  auto reject = [&](const char* name, auto f) {
    bool caught = false;
    try {
      f();
    } catch (const std::exception&) {
      caught = true;
    }
    s.require(name, caught);
  };
  auto a = wedge(0, 90);
  std::vector<Polygon> b{wedge(20, 60)};
  Mosaic m(a, b);
  reject("face limit", [&] { Mosaic x(a, b, 1); });
  reject("bad limit", [&] { Mosaic x(a, b, 0); });
  reject("wrong data size", [&] { combine(m, {}); });
  reject("wrong mask size", [&] { combine(m, Field{1}, Field{1, 2}); });
  reject("unobserved used", [&] { combine(m, Field{NAN}); });
  reject("negative weight", [&] { compare(m, Field{1}, Field{-1}, {}); });
  reject("nonfinite weight", [&] { combine(m, Field{1}, Field{INFINITY}); });
  reject("depth zero", [&] { combine(m, Field{2}, {}, 0); });
}
} // namespace
int main() {
  Suite s;
  thirds(s);
  comparisons(s);
  repeats(s);
  omnibus(s);
  invalid(s);
  return s.done();
}

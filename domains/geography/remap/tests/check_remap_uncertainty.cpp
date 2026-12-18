#include <geography/remap/uncertainty.hpp>
#include <calx/verification/check.hpp>

#include <numeric>

namespace {
using namespace geography::remap;
using calx::verification::Suite;
void derivatives(Suite& s, Quantity what) {
  Grid src({0, 80, 150, 280, 360}, {-75, -10, 68}), dst({-45, 102, 143, 230}, {-60, 30, 65});
  Plan p(src, dst, Ellipsoid::sphere("unit", 2));
  Field x{1, 3, 5, 2, -8, -2, 1, 7}, c{.3, .4, .7, .2, .1, .9, .5, .6};
  Field weights{.1, -.4, .8, .3, .6, -.2};
  auto objective = [&]() {
    auto t = what == Quantity::total ? totals(p, x, c) : means(p, x, c);
    double f = 0;
    for (std::size_t j = 0; j < weights.size(); ++j) {
      auto z = t.cells[j];
      f += weights[j] * (what == Quantity::observed_mean ? *z.mean()
                         : what == Quantity::per_area    ? z.per_area()
                                                         : z.integral);
    }
    return f;
  };
  auto t = sensitivity(p, x, weights, c, what);
  s.check("observable", objective() - t.estimate, 1e-14);
  auto fd = [&](double& input) {
    double a = input, h = 1e-5;
    input = a + h;
    double plus = objective();
    input = a - h;
    double minus = objective();
    input = a;
    return (plus - minus) / (2 * h);
  };
  for (std::size_t i = 0; i < x.size(); ++i) {
    s.check("value derivative", fd(x[i]) - t.value[i], 2e-9);
    s.check("coverage derivative", fd(c[i]) - t.coverage[i], 3e-8);
  }
  s.check("linear adjoint", std::inner_product(t.value.begin(), t.value.end(), x.begin(), 0.) - t.estimate, 1e-14);
}
void joint(Suite& s) {
  Grid src({0, 360}, {-90, 90}), dst({-60, 60, 300}, {-90, 90});
  Plan p(src, dst);
  auto m = sensitivity(p, Field{4}, Field{.5, .5}), d = sensitivity(p, Field{4}, Field{1, -1});
  s.check("split cell retains variance", covariance(m.value, m.value, Field{9}) - 9, 1e-14);
  s.check("split cell contrast", covariance(d.value, d.value, Field{9}), 1e-26);
  auto x = Field{.2, .3, .5}, y = Field{1, -.5, -.5};
  Field var{2, 1, 4};
  std::vector<Field> modes{{3, 3, 3}, {.5, -.5, .1}};
  s.check("common bias cancels", covariance(y, y, Field(3), std::span(modes).first(1)), 1e-15);
  double brute = 0;
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j) {
      double v = i == j ? var[i] : 0;
      for (auto& row : modes)
        v += row[i] * row[j];
      brute += x[i] * y[j] * v;
    }
  s.check("dense cross-covariance", covariance(x, y, var, modes) - brute, 3e-15);
  s.require("negative covariance", brute < 0);
  s.check("symmetry", covariance(y, x, var, modes) - brute, 3e-15);
}
template <class F> void rejects(Suite& s, const char* label, F f) {
  bool caught = false;
  try {
    f();
  } catch (const std::exception&) {
    caught = true;
  }
  s.require(label, caught);
}
void boundary(Suite& s) {
  Grid a({0, 90, 180}, {-10, 10});
  Plan p(a, a);
  Field data{3, NAN}, c{.25, 0};
  auto z = sensitivity(p, data, Field{2, 0}, c);
  s.check("zero weight ignores empty cell", z.estimate - 6, 1e-15);
  s.require("mask fixed", z.value[1] == 0 && z.coverage[1] == 0);
  s.require("per-area defined with no data", sensitivity(p, data, Field{0, 1}, c, Quantity::per_area).estimate == 0);
  rejects(s, "no support for mean", [&] { sensitivity(p, data, Field{0, 1}, c); });
  rejects(s, "weight length", [&] { sensitivity(p, data, Field{1}, c); });
  rejects(s, "bad weight", [&] { sensitivity(p, data, Field{NAN, 0}, c); });
  rejects(s, "negative variance", [&] { covariance(c, c, Field{1, -1}); });
  rejects(s, "covariance dimensions", [&] { covariance(c, c, Field{0}); });
  rejects(s, "invalid loading", [&] { covariance(c, c, c, std::vector<Field>{data}); });
  rejects(s, "loading dimensions", [&] { covariance(c, c, c, std::vector<Field>{{1}}); });
}
} // namespace
int main() {
  Suite s;
  for (auto what : {Quantity::observed_mean, Quantity::integral, Quantity::per_area, Quantity::total})
    derivatives(s, what);
  joint(s);
  boundary(s);
  return s.done();
}

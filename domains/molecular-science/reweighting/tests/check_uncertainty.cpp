#include "common.hpp"

#include <molecular_science/reweighting/uncertainty.hpp>

namespace {
// Direct lag matrix reference independent of the moving-sum algorithm.
double serial(View a, View b, std::size_t width) {
  const auto n = a.size();
  const double x = sum(a) / n, y = sum(b) / n;
  long double value = 0.;
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) {
      const auto lag = std::max(i, j) - std::min(i, j);
      if (lag < width) value += (a[i] - x) * (b[j] - y) * (1. - double(lag) / width);
    }
  return double(value) * n / (n - 1);
}
void matrix(Suite& s) {
  const Binary b;
  const Ensemble fit(b.energy(), b.runs);
  const auto f = fit.state(1), m = fit.mean(b.potential(2), b.y);
  const auto r = fit.target(b.potential(2)).free_energy;
  const std::array stats{f, m, r, difference(f, r)};
  const std::array<std::size_t, 2> widths{3, 5};
  const auto estimate = covariance(fit, stats, widths);
  for (std::size_t i = 0; i < stats.size(); ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      const auto& a = stats[i].influence;
      const auto& y = stats[j].influence;
      const auto v0 = serial(View(a).first(8), View(y).first(8), 3);
      const auto v1 = serial(View(a).last(12), View(y).last(12), 5);
      s.check("first run contribution", estimate.contributions[0](i, j) - v0, 1.e-14);
      s.check("second run contribution", estimate.contributions[1](i, j) - v1, 1.e-14);
      s.check("joint covariance", estimate.covariance(i, j) - v0 - v1, 1.e-14);
      s.check("matrix symmetry", estimate.covariance(i, j) - estimate.covariance(j, i), 0.);
    }
  const auto& c = estimate.covariance;
  s.check("difference covariance", c(3, 3) - c(0, 0) - c(2, 2) + 2 * c(0, 2), 1.e-14);
  s.require("semidefinite", calx::linalg::symmetric_eigen(c).values.front() > -1.e-14);
  s.check("temporal baseline", max_error(estimate.independent_frames.a, covariance(fit, stats, 1).covariance.a), 0.);
  s.check("variance ratio", estimate.variance_ratio(0).value() - c(0, 0) / estimate.independent_frames(0, 0), 1.e-14);
}

void pairing(Suite& s) {
  const Rows u(2, Values(8));
  const Ensemble together(u, {{4, {0, 1}}});
  const Ensemble apart(u, {{4, {0}}, {4, {1}}});
  const auto paired = together.mean(u[0], Values{-1, 1, -1, 1, 1, -1, 1, -1});
  const auto split = apart.mean(u[0], Values{-1, -1, 1, 1, 1, 1, -1, -1});
  const auto v = covariance(together, std::array{paired}, 1);
  s.check("same mean", paired.value - split.value, 0.);
  s.check("synchronous cancellation", v.standard_error(0), 0.);
  s.require("no ratio when baseline is zero", !v.variance_ratio(0));
  s.check("missing negative covariance if split", covariance(apart, std::array{split}, 1).covariance(0, 0) - 1. / 6,
          1.e-13);
  // Multiple independent chains at the SAME state. Offsets between
  // runs must not become a spurious temporal correlation.
  const Ensemble repeats({Values(8)}, {{4, {0}}, {4, {0}}});
  const auto est = repeats.mean(u[0], Values{1, 2, 3, 4, 101, 102, 103, 104});
  const auto expected = 2. * (5. / 3) * 4. / 64.;
  s.check("independent run centering", covariance(repeats, std::array{est}, 1).covariance(0, 0) - expected, 1.e-14);
}

void ar(Suite& s) {
  // For stationary AR(1) with variance one, summing the output
  // variances of the estimator on columns of a covariance square root
  // gives the exact finite-sample expectation. Compare to trace(K M C M)
  // where K is the Bartlett matrix and M removes the sample mean.
  const std::size_t n = 48;
  const Ensemble fit({Values(n)}, {{n, {0}}});
  for (double rho : {-.7, 0., .85}) {
    Matrix c(n), center = Matrix::identity(n);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j) {
        c(i, j) = std::pow(rho, std::max(i, j) - std::min(i, j));
        center(i, j) -= 1. / n;
      }
    const auto root = calx::linalg::cholesky(c).l;
    const auto projected = center * c * center;
    for (std::size_t width : {1, 4, 12, 24}) {
      double actual = 0., expect = 0.;
      for (std::size_t j = 0; j < n; ++j) {
        Values y;
        for (std::size_t i = 0; i < n; ++i) {
          y.push_back(root(i, j));
          const auto lag = std::max(i, j) - std::min(i, j);
          if (lag < width) expect += projected(i, j) * (1. - double(lag) / width) / n / (n - 1);
        }
        const auto m = fit.mean(Values(n), y);
        actual += covariance(fit, std::array{m}, width).covariance(0, 0);
      }
      s.check("finite-length AR expectation", actual - expect, 1.e-14);
    }
  }
}

void quadrature(Suite& s) {
  const Rows u(3, Values(12));
  const Ensemble fit(u, {{3, {0}}, {4, {1}}, {5, {2}}});
  const Values lambda{0., .2, 1.};
  const Values x{-1., 0., 1., 0., 1., 2., 1., 2., 3., 4., 5., 6.};
  const auto ti = integration(fit, lambda, x);
  s.check("irregular trapezoid", ti.value - (.5 * 1 + .4 * 4), 1.e-14);
  s.check("first weight", ti.influence[0] + .1 / 3, 1.e-14);
  s.check("middle weight", ti.influence[5] - .5 / 4, 1.e-14);
  s.check("last weight", ti.influence.back() - .8 / 5, 1.e-14);
  const auto v = covariance(fit, std::array{ti}, 1);
  s.check("analytic standard error", v.covariance(0, 0) - (.01 / 3 + .25 * (2. / 3) / 4 + .16 * 2.5 / 5), 1.e-14);
  s.require("unordered lambda", refused([&] { integration(fit, Values{0., 1., .5}, x); }));
  s.require("missing derivative", refused([&] { integration(fit, lambda, Values{1.}); }));
}
void errors(Suite& s) {
  const Binary b;
  const Ensemble fit(b.energy(), b.runs);
  const std::array stats{fit.state(0)};
  s.require("width zero", refused([&] { covariance(fit, stats, 0); }));
  s.require("width at shortest trajectory", refused([&] { covariance(fit, stats, 8); }));
  s.require("missing widths", refused([&] { covariance(fit, stats, std::array<std::size_t, 1>{1}); }));
  s.require("empty estimand set", refused([&] { covariance(fit, {}, 1); }));
  s.require("inconsistent scores", refused([&] { covariance(fit, std::array{Estimate{0., Values{1.}}}, 1); }));
  s.require("invalid index", refused([&] { covariance(fit, stats, 1).standard_error(1); }));
}
} // namespace
int main() {
  Suite s;
  matrix(s);
  pairing(s);
  ar(s);
  quadrature(s);
  errors(s);
  return s.done();
}

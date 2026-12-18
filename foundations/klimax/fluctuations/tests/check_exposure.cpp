#include "examples.hpp"

namespace {
using namespace examples;

Stationary ou(double rate, double sigma2) {
  return Stationary(Dynamics(Graph(1, {}), scalar(-rate), Vector{0}), {scalar(sigma2), Matrix(1), {}});
}

void averages(Suite& s) {
  auto x = ou(2., 4.);
  const Vector h{1};
  std::vector<Exposure> windows{{h},
                                {h, 0, 1},
                                {h, .2, .2},
                                {h, .2, 1.2},
                                {h, .5, .7},
                                {h, 2, 3},
                                {h, 0, 1, .05},
                                {h, -.7, -.7},
                                {h, .3, .3000000000001},
                                {h, 0, 500}};
  auto c = exposure_covariance(x, windows);
  auto mean = [](double t) { return -std::expm1(-2 * t) / (2 * t); };
  s.check("stationary zero-lag variance", c(0, 0) - 1, 1e-14);
  s.check("mean from the initial reading", c(0, 1) - mean(1.), 1e-14);
  s.check("variance of a unit exposure", c(1, 1) - (2 + std::expm1(-2.)) / 2, 1e-14);
  s.check("time average containing an instant", c(2, 1) - (.2 * mean(.2) + .8 * mean(.8)), 1e-14);
  s.check("later disjoint windows", c(5, 1) - std::exp(-2.) * mean(1.) * mean(1.), 1e-14);
  s.check("coincident averages", c(1, 6) - c(1, 1), 1e-14);
  s.check("independent reporting noise", c(6, 6) - c(1, 1) - .05, 1e-14);
  s.check("negative instant and later average", c(7, 1) - std::exp(-1.4) * mean(1.), 1e-14);
  s.check("near-instantaneous window", c(8, 8) - 1., 1e-12);
  s.check("long average", c(9, 9) - 2 * 999. / 1.e6, 1e-14);
  s.require("positive semidefinite for nested and partly overlapping observations",
            calx::linalg::symmetric_eigen(c).values.front() > -1.e-13);
  auto shifted = windows;
  for (auto& w : shifted) {
    w.start += 5;
    w.end += 5;
  }
  auto translated = exposure_covariance(x, shifted);
  s.check("translation leaves the stationary kernel unchanged", calx::linalg::norm1(translated - c), 1e-12);
}

void prediction(Suite& s) {
  auto x = ou(2, 4);
  auto joint = exposure_covariance(x, std::vector<Exposure>{{{1}, 0, 0, .25}, {{1}}, {{1}, 1, 1}});
  auto prior = condition(joint, Vector{});
  s.check("empty observations leave the prior", calx::linalg::norm1(prior.covariance - joint), 0);
  auto after = condition(joint, Vector{2});
  s.check("innovation scale", after.innovations[0] - 2 / std::sqrt(1.25), 1e-14);
  s.check("one-reading likelihood", after.log_likelihood + .5 * (std::log(2 * std::numbers::pi * 1.25) + 3.2), 1e-14);
  s.check("shrink to stationary mean", after.mean[0] - 1.6, 1e-14);
  s.check("prediction of a later reading", after.mean[1] - 1.6 * std::exp(-2.), 1e-14);
  s.check("conditional variance", after.covariance(0, 0) - .2, 1e-14);
  s.check("conditional cross covariance", after.covariance(0, 1) - .2 * std::exp(-2.), 1e-14);
  auto last = condition(joint, Vector{2, 1, .5});
  s.require("no queries leaves log likelihood and whitened residuals", last.innovations.size() == 3 &&
                                                                           last.covariance.n == 0 && last.mean.empty() &&
                                                                           std::isfinite(last.log_likelihood));
  auto f = field();
  auto schedule = examples::schedule();
  auto full = exposure_covariance(f, schedule);
  auto point = std::vector<Exposure>{{schedule[0].loading, .3, .3}, {schedule[1].loading, .2, .2}};
  auto pairwise = exposure_covariance(f, point);
  s.check("nonreversible time ordering", pairwise(0, 1) - f.covariance(point[0].loading, point[1].loading, .1), 1e-13);
  auto actual = condition(full, Vector{1, 2, 0, 0, -.5, -1, .5});
  s.require("conditional covariance stays positive", calx::linalg::symmetric_eigen(actual.covariance).values.front() > 0);
  std::reverse(schedule.begin(), schedule.end());
  auto permuted = exposure_covariance(f, schedule);
  double worst = 0;
  for (std::size_t i = 0; i < full.n; ++i)
    for (std::size_t j = 0; j < full.n; ++j)
      worst = std::max(worst, std::abs(full(i, j) - permuted(full.n - i - 1, full.n - j - 1)));
  s.check("arbitrary reporting order", worst, 1.e-13);
}

void invalid(Suite& s) {
  auto p = ou(1., 1.);
  auto kernel = [&](Exposure e) { return exposure_covariance(p, std::vector<Exposure>{e}); };
  rejected(s, "backward window", [&] { kernel({{1}, 2, 1}); });
  rejected(s, "nonfinite endpoint", [&] { kernel({{1}, 0, NAN}); });
  rejected(s, "illegal measurement variance", [&] { kernel({{1}, 0, 0, -.1}); });
  rejected(s, "missing loading", [&] { kernel({}); });
  rejected(s, "duplicated noiseless observations", [&] {
    auto c = exposure_covariance(p, std::vector<Exposure>{{{1}}, {{1}}});
    condition(c, Vector{0, 0});
  });
  rejected(s, "invalid joint covariance", [&] { condition(pair(1, 1, 1, .3), Vector{2}); });
  rejected(s, "nonfinite observation", [&] { condition(scalar(1), Vector{NAN}); });
  rejected(s, "too many data", [&] { condition(scalar(1), Vector{2, 3}); });
}

void oracle() {
  std::cout << std::setprecision(17);
  auto f = field();
  auto windows = schedule();
  auto moments = spatial_moments(f, Vector{.6, -1.2});
  std::cout << "moments " << moments.mean_variance << " " << moments.dispersion << " " << moments.roughness << "\n";
  for (const auto& m : f.dynamics().modes())
    std::cout << "mode " << m.lambda << " " << m.leading.real() << " " << m.reactivity << " " << m.gain(.7) << "\n";
  auto c = exposure_covariance(f, windows);
  auto prediction = condition(c, Vector{1, 2, 0, 0, -.5, -1, .5});
  auto emit = [](const char* name, const auto& v) {
    std::cout << name;
    for (double x : v)
      std::cout << ' ' << x;
    std::cout << '\n';
  };
  emit("kernel", c.a);
  emit("mean", prediction.mean);
  emit("covariance", prediction.covariance.a);
  emit("innovations", prediction.innovations);
  std::cout << "loglike " << prediction.log_likelihood << '\n';
  for (double t : {-1.2, -.1, 0., .4, 7.}) {
    for (std::size_t i = 0; i < 3; ++i) {
      const auto& x = windows[i].loading;
      const auto& y = windows[3 - i].loading;
      auto s = f.spectrum(x, y, t);
      std::cout << "pair " << f.covariance(x, y, t) << " " << s.real() << " " << s.imag() << '\n';
    }
  }
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--reference") {
    oracle();
    return 0;
  }
  calx::verification::Suite suite;
  averages(suite);
  prediction(suite);
  invalid(suite);
  return suite.done();
}

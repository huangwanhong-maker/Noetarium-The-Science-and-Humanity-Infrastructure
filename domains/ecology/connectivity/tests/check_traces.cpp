#include "passage_checks.hpp"
#include <ecology/connectivity/traces.hpp>
namespace {
void binary(Suite& s) {
  // Two labelled paths with successful odds 3 exp(-2 beta) in favour
  // of the more expensive one. Relative frequencies identify beta.
  Passage p{{1, 0}, {1}, {{0, 1, .2, 1}, {0, 1, .6, 3}}, 1};
  const Trace a{0, {0}}, b{0, {1}};
  for (int k = 0; k <= 12; ++k) {
    std::vector<Trace> sample(12, a);
    std::fill_n(sample.begin(), k, b);
    auto r = fit_passage(p, sample, 4., .5);
    const double beta = k == 0 ? 4. : std::max(0., .5 * std::log(3. * (12 - k) / k));
    auto ll = [&](double x) {
      double odds = 3 * std::exp(-2 * x);
      return k * std::log(odds) - 12 * std::log1p(odds);
    };
    near(s, "binomial optimum", r.beta, beta, 1e-9);
    near(s, "conditional log likelihood", r.log_likelihood, ll(beta));
    const double q = 3. / (3 + std::exp(2 * beta));
    near(s, "conditional information", r.information, 48 * q * (1 - q));
    s.require("connected support at constrained optimum", !r.flat && r.lower <= r.beta && r.upper >= r.beta);
    if (r.lower > 0) near(s, "lower endpoint", ll(r.lower), ll(beta) - .5);
    if (r.upper < 4) near(s, "upper endpoint", ll(r.upper), ll(beta) - .5);
    auto point = fit_passage(p, sample, 4., 0);
    near(s, "zero drop", point.upper - point.lower, 0);
  }
  p.moves[1].cost = 1;
  auto r = fit_passage(p, std::array{a, b}, 3., .5);
  s.require("equal costs uninformative", r.flat && r.lower == 0 && r.upper == 3);
  near(s, "no information", r.information, 0);
}

void origins(Suite& s) {
  Passage p{{.5, .5}, {1}, {{0, 1, 1, 2}, {1, 0, 1, 42}}, 2};
  const Trace a{1, {}}, b{0, {0}};
  auto r = fit_passage(p, std::array{a, a, a, b}, 2, 1);
  near(s, "selection of origins enters likelihood", r.beta, .5 * std::log(3.));
  p.deadline = 0;
  r = fit_passage(p, std::array{a}, 5., .5);
  s.require("instant successful starts only", r.flat);
  near(s, "conditioning on instant success", r.log_likelihood, 0);
}

void malformed(Suite& s) {
  auto p = loop();
  reject(s, "empty", [&] { fit_passage(p, {}, 5, 1); });
  auto bad = [&](Trace t) { reject(s, "invalid trace", [&] { fit_passage(p, std::array{t}, 5, 1); }); };
  bad({0, {1, 2, 1}});
  bad({0, {0, 0, 0, 0, 1}});
  bad({1, {}});
  bad({2, {}});
  bad({0, {0}});
  bad({0, {7}});
  bad({0, {2}});
  p.moves[0].probability = 0;
  bad({0, {0, 1}});
  auto x = std::array{Trace{0, {1}}};
  reject(s, "penalty cap", [&] { fit_passage(p, x, 0, 1); });
  reject(s, "bad drop", [&] { fit_passage(p, x, 1, -2); });
  reject(s, "NaN cap", [&] { fit_passage(p, x, invalid, 1); });
}
} // namespace
int main() {
  Suite s;
  binary(s);
  origins(s);
  malformed(s);
  return s.done();
}

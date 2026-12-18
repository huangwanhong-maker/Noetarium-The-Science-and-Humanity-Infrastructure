#include <molecular_science/kinetics/model.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <iomanip>
#include <iostream>
#include <string>
using namespace molecular_science::kinetics;

static double score(const Matrix& c, const Matrix& flow) {
  double value = 0;
  for (std::size_t i = 0; i < c.n; ++i) {
    double sum = 0;
    for (std::size_t j = 0; j < c.n; ++j)
      sum += flow(i, j);
    for (std::size_t j = 0; j < c.n; ++j)
      if (c(i, j) > 0) value += c(i, j) * std::log(flow(i, j) / sum);
  }
  return value;
}

int main() {
  calx::verification::Suite s;
  auto reject = [&](std::string name, auto f) {
    try {
      f();
      s.require(name, false);
    } catch (const std::invalid_argument&) {
      s.require(name, true);
    }
  };
  const std::vector<Trace> trajectories = {{0, 0, 1, 1, 0, -1, 1, 0, 1}, {1, 1, 0, 1}, {}};
  auto pairs = counts(2, trajectories, 2);
  s.require("no gaps or joined records", pairs.a == Vector{0, 2, 2, 2});
  s.require("restart after gap", counts(2, trajectories, 2, Sampling::disjoint).a == Vector{0, 1, 2, 1});
  s.require("no possible pairs", counts(2, trajectories, 12).a == Vector(4, 0.));
  Matrix simple(2);
  simple.a = {80, 20, 10, 90};
  auto two = fit(simple, 3.);
  const auto& model = two.model;
  s.check("two-state population", model.population()[0] - 1. / 3., 1e-12);
  s.check("complement", model.population()[1] - 2. / 3., 1e-12);
  s.check("two-state transition", model.transition()(1, 0) - .1, 1e-12);
  s.check("two-step transition", model.power(2)(0, 1) - .34, 1e-12);
  s.check("zero-step identity", model.power(0)(0, 0) - 1, 0);
  s.check("long limit", model.power(100)(0, 0) - 1. / 3., 1e-12);
  s.check("very long prediction", model.power(std::numeric_limits<std::size_t>::max())(0, 0) - 1. / 3., 1e-12);
  s.check("time reversal", model.reverse()(1, 0) - .1, 1e-12);
  s.check("two-state log likelihood", two.log_likelihood - score(simple, simple), 1e-12);
  auto modes = relaxation(model);
  s.require("omit stationary mode", modes.size() == 1);
  s.check("eigenvalue", modes[0].eigenvalue - .7, 1e-12);
  s.check("time scale", modes[0].decay_time + 3 / std::log(.7), 1e-10);

  Matrix c(4);
  c.a = {26, 9, 1, 0, 2, 5, 10, 0, 4, 0, 30, 7, 3, 0, 1, 8};
  auto unrestricted = fit(c, .5, Constraint::unrestricted);
  auto reversible = fit(c, .5);
  auto& p = reversible.model.transition();
  auto& pi = reversible.model.population();
  Matrix sym(4), flow(4);
  for (std::size_t i = 0; i < 4; ++i)
    for (std::size_t j = 0; j < 4; ++j) {
      sym(i, j) = .5 * (c(i, j) + c(j, i));
      flow(i, j) = pi[i] * p(i, j);
      s.check("detailed balance", flow(i, j) - pi[j] * p(j, i), 1e-14);
    }
  s.require("zero unsupported edge", p(1, 3) == 0 && p(3, 1) == 0);
  s.require("reverse edge gains support", p(2, 1) > 0);
  s.require("unrestricted upper bound", unrestricted.log_likelihood > reversible.log_likelihood);
  s.check("row likelihood", unrestricted.log_likelihood - score(c, c), 1e-11);
  s.require("beats naive symmetrization", reversible.log_likelihood > score(c, sym) + .01);
  s.require("Newton score", reversible.relative_score < 1e-10 && reversible.iterations > 1);
  s.check("fit objective", reversible.log_likelihood - score(c, flow), 1e-11);
  for (std::size_t i = 0; i < 4; ++i)
    for (std::size_t j = i; j < 4; ++j)
      if (flow(i, j)) {
        auto perturb = [&](double x) {
          auto q = flow;
          q(i, j) = q(j, i) = flow(i, j) * std::exp(x);
          return score(c, q);
        };
        s.check("log-flux likelihood gradient", (perturb(1e-5) - perturb(-1e-5)) / 2.e-5, 5e-8);
      }
  for (double scale : {1e-100, 1e100}) {
    auto scaled = fit(scale * c, .5);
    s.check("rescaled counts", calx::linalg::norm1(scaled.model.transition() - p), 1e-12);
    s.check("rescaled log likelihood", scaled.log_likelihood / scale - reversible.log_likelihood, 1e-11);
  }
  auto prediction = validate(model, 100. * model.power(4), 4);
  s.check("matched long lag", prediction.mean_total_variation, 1e-15);
  s.require("finite held-out likelihood", prediction.mean_log_probability.value() < 0);
  Matrix test(4);
  test(1, 3) = 3;
  test(1, 0) = 7;
  auto issue = validate(reversible.model, test);
  s.require("unsupported observations", !issue.mean_log_probability && issue.unsupported_fraction == .3);
  s.require("unobserved origin", !issue.by_origin[0] && issue.by_origin[1].has_value());
  s.require("support after two steps", validate(reversible.model, test, 2).mean_log_probability.has_value());

  Matrix rare(2);
  rare.a = {1e10, 1, 1e5, 2e10};
  auto metastable = fit(rare, 1.);
  s.check("rare exit relative accuracy", metastable.model.transition()(0, 1) * (1e10 + 1) - 1, 2e-10);
  s.check("unequal exits", metastable.model.population()[1] * (1 + 1e5 * (1e10 + 1) / (2e10 + 1e5)) - 1, 1e-10);
  Matrix flip(2);
  flip.a = {0, 1, 1, 0};
  auto alternating = relaxation(Model(flip, 1.));
  s.require("periodic mode", alternating[0].eigenvalue < 0 && std::isinf(alternating[0].decay_time));
  s.require("one state", relaxation(fit(Matrix::identity(1), 2.).model).empty());

  reject("negative state", [] { counts(3, std::array{Trace{0, -2, 1}}, 2); });
  reject("state overflow", [] { counts(1, std::array{Trace{0, 1}}, 2); });
  reject("lag zero", [&] { counts(2, trajectories, 0); });
  reject("empty", [&] { fit(Matrix(), 1.); });
  reject("single unvisited", [&] { fit(Matrix(1), 1.); });
  reject("disconnected", [&] { fit(Matrix::identity(2), 1.); });
  reject("directed cut", [&] {
    auto m = flip;
    m(0, 1) = 0;
    fit(m, 1.);
  });
  reject("invalid counts", [&] {
    auto m = c;
    m(2, 2) = NAN;
    fit(m, 1.);
  });
  reject("negative counts", [&] {
    auto m = c;
    m(2, 2) = -1;
    fit(m, 1.);
  });
  reject("duration", [&] { fit(c, 0); });
  reject("improper probability", [&] { Model x(simple, 2.); });
  reject("wrong population", [&] { Model x(flip, 1., {.4, .6}); });
  reject("truncated", [&] {
    auto m = c;
    m.a.pop_back();
    fit(m, 1.);
  });
  reject("irreversible spectrum", [&] { relaxation(unrestricted.model); });
  reject("empty validation", [&] { validate(model, Matrix(2)); });
  reject("wrong dimension", [&] { validate(model, test); });
  try {
    fit(c, 1., Constraint::detailed_balance, 1e-14, 1);
    s.require("iteration guard", false);
  } catch (const std::runtime_error&) {
    s.require("iteration guard", true);
  }
  return s.done();
}

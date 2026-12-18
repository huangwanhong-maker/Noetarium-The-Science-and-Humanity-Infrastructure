#include <hydrology/response_fit.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>

using namespace hydrology::response;
using calx::verification::max_difference;
using calx::verification::Suite;

namespace {
Experiment pulse(const Vector& y) {
  Experiment e{{1}, {}};
  for (auto v : y) {
    std::size_t j = e.readings.size();
    e.readings.push_back({j, j + 1, v});
  }
  return e;
}

void exact(Suite& s) {
  // Project y=(.8,.6,-.4) onto the unit simplex.
  auto e = pulse({.8, .6, -.4});
  Identification fit(std::array{e}, 3);
  auto f = fit.estimate();
  s.check("simplex projection", max_difference(f.kernel.fraction, Vector{.6, .4, 0}), 1e-15);
  s.check("excluded bin slack", max_difference(f.slack, Vector{0, 0, .6}), 1e-15);
  s.check("weighted residual", f.weighted_error - .24, 1e-15);
  s.check("unpenalised", f.penalty, 0);
  s.check("duality gap", f.gap, 1e-15);
  s.require("measured contrasts", f.rank == 2 && f.observations == 3);
  auto dy = fit.response(Vector{1, 0, 0});
  s.check("constrained perturbation", max_difference(dy.derivative, Vector{.5, -.5, 0}), 1e-15);
  s.check("lower breakpoint", dy.lower + 1.2, 2e-15);
  s.check("upper breakpoint", dy.upper - .8, 2e-15);
  auto excluded = fit.response(Vector{0, 0, 1});
  s.check("inactive bin perturbation", max_difference(excluded.derivative, Vector(3)), 0);
  s.check("entry breakpoint", excluded.upper - .6, 1e-15);
  s.require("unbounded negative shift", std::isinf(excluded.lower) && excluded.lower < 0);
  auto one = Identification(std::array{pulse({2})}, 1);
  s.check("only a single bin", one.estimate().kernel.fraction.front() - 1, 0);
  s.check("single-bin sensitivity", one.response(Vector{1}).derivative.front(), 0);
  // A first-difference penalty has a closed two-bin solution.
  auto two = Identification(std::array{pulse({1, 0})}, 2, 2.);
  s.check("two-bin regularized estimate", two.estimate().kernel.fraction[0] - .6, 1e-15);
  s.check("two-bin roughness", two.estimate().penalty - .08, 1e-15);
  s.check("two-bin weighted residual", two.estimate().weighted_error - .32, 1e-15);
}

void sampling(Suite& s) {
  // Two storms give complementary observation intervals. Missing
  // readings are not treated as measured zeros.
  Experiment a{{2.}, {{0, 2, .3, 2}, {2, 3, .6}}};
  Experiment b{{0., 4.}, {{1, 2, .4}, {3, 5, 1.4}}};
  Identification joint(std::array{a, b}, 4);
  s.check("recover a kernel from aggregated windows",
          max_difference(joint.estimate().kernel.fraction, Vector{.1, .2, .3, .4}), 1e-14);
  s.require("full joint rank", joint.estimate().rank == 3);
  Identification short_fit(std::array{a}, 4, .2);
  s.require("rank before smoothing", short_fit.estimate().rank == 2);
  auto q = pulse({1, 0});
  q.readings[0].weight = 3;
  q.readings[1].value = .4;
  auto weighted = Identification(std::array{q}, 2);
  s.check("precision-weighted reading", weighted.estimate().kernel.fraction[0] - .9, 1e-15);
  s.check("reading derivative changes with weight", weighted.response(Vector{1, 0}).derivative[0] - .75, 1e-15);
  q.source[0] *= 1e-9;
  for (auto& m : q.readings)
    m.value *= 1e-9;
  auto rescaled = Identification(std::array{q}, 2);
  s.check("small-unit rescaling", rescaled.estimate().kernel.fraction[0] - .9, 1e-15);
}

// Independent enumeration of every nonempty support. Use a Lagrange
// multiplier and a bordered system instead of column contrasts and QR.
Vector enumerate(const Experiment& e, double smooth, std::size_t n) {
  using calx::linalg::Matrix;
  Matrix gram(n);
  Vector linear(n);
  auto value = [&](std::size_t t, std::size_t lag) {
    return t < lag || t - lag >= e.source.size() ? 0 : e.source[t - lag];
  };
  for (const auto& q : e.readings)
    for (std::size_t j = 0; j < n; ++j) {
      double x = q.weight * value(q.first, j);
      linear[j] += x * q.value;
      for (std::size_t i = 0; i < n; ++i)
        gram(i, j) += x * value(q.first, i);
    }
  for (std::size_t j = 1; j < n; ++j) {
    gram(j, j) += smooth;
    gram(j - 1, j - 1) += smooth;
    gram(j, j - 1) -= smooth;
    gram(j - 1, j) -= smooth;
  }
  Vector best;
  double minimum = std::numeric_limits<double>::infinity();
  for (unsigned mask = 1; mask < (1u << n); ++mask) {
    std::vector<std::size_t> set;
    for (std::size_t i = 0; i < n; ++i)
      if (mask & (1u << i)) set.push_back(i);
    std::size_t m = set.size();
    Matrix system(m + 1);
    Vector rhs(m + 1, 1.);
    for (std::size_t i = 0; i < m; ++i) {
      rhs[i] = linear[set[i]];
      system(m, i) = system(i, m) = 1.;
      for (std::size_t j = 0; j < m; ++j)
        system(i, j) = gram(set[i], set[j]);
    }
    auto x = calx::linalg::solve(system, rhs);
    x.pop_back();
    if (*std::min_element(x.begin(), x.end()) < -1e-12) continue;
    Vector w(n);
    for (std::size_t i = 0; i < m; ++i)
      w[set[i]] = x[i];
    auto y = route(Kernel{w}, e.source, e.readings.size()).received;
    double loss = 0;
    for (auto q : e.readings)
      loss += q.weight * std::pow(q.value - y[q.first], 2);
    for (std::size_t j = 1; j < n; ++j)
      loss += smooth * std::pow(w[j] - w[j - 1], 2);
    if (loss < minimum) {
      minimum = loss;
      best = w;
    }
  }
  return best;
}

void random_cases(Suite& s) {
  std::mt19937 engine(17);
  std::uniform_real_distribution<double> u(0, 1);
  double error = 0, derivative = 0, endpoint = 0, gap = 0;
  unsigned outside = 0, finite = 0;
  for (int iter = 0; iter < 100; ++iter) {
    std::size_t n = 3 + iter % 5;
    Experiment e;
    Vector dir;
    for (int i = 0; i < 10; ++i)
      e.source.push_back(u(engine));
    for (std::size_t t = 0; t < 16; ++t) {
      e.readings.push_back({t, t + 1, u(engine) - .15, .05 + u(engine)});
      dir.push_back(u(engine) - .5);
    }
    double smooth = .01 + .5 * u(engine);
    Identification fit(std::array{e}, n, smooth);
    auto f = fit.estimate();
    error = std::max(error, max_difference(f.kernel.fraction, enumerate(e, smooth, n)));
    gap = std::max(gap, f.gap);
    auto delta = fit.response(dir);
    auto compare = [&](double t) {
      auto q = e;
      for (std::size_t i = 0; i < q.readings.size(); ++i)
        q.readings[i].value += t * dir[i];
      auto trial = Identification(std::array{q}, n, smooth).estimate();
      auto pred = f.kernel.fraction;
      for (std::size_t i = 0; i < n; ++i)
        pred[i] += t * delta.derivative[i];
      return max_difference(trial.kernel.fraction, pred);
    };
    for (double bound : {delta.lower, delta.upper}) {
      if (!std::isfinite(bound)) continue;
      ++finite;
      derivative = std::max(derivative, compare(.33 * bound));
      endpoint = std::max(endpoint, compare(bound));
      outside += compare(1.001 * bound) > 1.e-10;
    }
  }
  s.check("100 fits versus every support", error, 3e-13);
  s.check("maximum simplex duality gap", gap, 3e-14);
  s.check("inside each stability interval", derivative, 4e-13);
  s.check("refit at entry or exit", endpoint, 4e-13);
  s.require("continuation breaks beyond finite endpoints", finite >= 150 && outside == finite);
}

void errors(Suite& s) {
  auto bad = [&](const char* name, auto f) {
    bool caught = false;
    try {
      f();
    } catch (const std::invalid_argument&) {
      caught = true;
    }
    s.require(name, caught);
  };
  auto a = pulse({.2, .3, .5});
  bad("missing events", [] { Identification f({}, 1); });
  bad("zero bins", [&] { Identification f(std::array{a}, 0); });
  bad("negative regularization", [&] { Identification f(std::array{a}, 2, -1); });
  bad("ambiguous timing without penalty", [&] { Identification f(std::array{a}, 5); });
  bad("no contrast in all-event average", [] { Identification f(std::array{Experiment{{1}, {{0, 4, .25}}}}, 4); });
  bad("wrong perturbation length", [&] {
    auto f = Identification(std::array{a}, 3);
    (void)f.response(Vector{1});
  });
  a.readings[0].weight = 0;
  bad("zero precision", [&] { Identification f(std::array{a}, 2); });
  a.readings[0] = {2, 2, .6};
  bad("empty measurement interval", [&] { Identification f(std::array{a}, 2); });
  a.readings[0] = {1, 2, .6};
  a.source[0] = 0;
  bad("zero supply", [&] { Identification f(std::array{a}, 2, 1); });
  a.source[0] = -1;
  bad("negative supply", [&] { Identification f(std::array{a}, 2); });
  bool caught = false;
  try {
    Identification f(std::array{pulse({.8, .3, -.1})}, 3, 0., 1);
  } catch (const std::runtime_error&) {
    caught = true;
  }
  s.require("iteration budget respected", caught);
}
} // namespace

int main() {
  Suite s;
  exact(s);
  sampling(s);
  random_cases(s);
  errors(s);
  return s.done();
}

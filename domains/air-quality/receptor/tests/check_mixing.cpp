#include "common.hpp"
#include <air_quality/receptor/mixing.hpp>
#include <calx/random/stream.hpp>
#include <numeric>

namespace {
const auto identity = r({{1, 0}, {0, 1}});
const Panel data(r({{3, 4}, {.1, 4}, {-2, 2}}), r({{1, 1}, {1, 1}, {1, 1}}));

void analytic(Suite& s) {
  const Mixture model(identity, data, 0);
  const auto fit = model.fit();
  s.check("identity source solution", diff(fit.contributions, Values{3, 4}), 1e-13);
  s.require("identity full rank", fit.rank == 2);
  s.check("exact Q", fit.q, 1e-20);
  const auto simple = model.support(Values{1, 2}, 4);
  s.check("unconstrained linear lower", simple.lower.value - 11 + std::sqrt(20.), 1e-12);
  s.check("unconstrained linear upper", simple.upper->value - 11 - std::sqrt(20.), 1e-12);
  s.check("upper witness", diff(simple.upper->contributions, Values{3 + 2 / std::sqrt(5.), 4 + 4 / std::sqrt(5.)}), 1e-12);
  s.check("origin attained when budget large enough", model.support(Values{2, 1}, 26).lower.value, 1e-13);
  const auto edge = Mixture(identity, data, 1).support(Values{1, 1}, 1);
  s.check("nonnegative edge", edge.lower.value - 4 + std::sqrt(.99), 1e-12);
  s.check("empty coordinate at edge", edge.lower.contributions[0], 1e-13);
  const auto negative = Mixture(identity, data, 2);
  s.check("signed observation, positive fit", diff(negative.fit().contributions, Values{0, 2}), 1e-13);
  s.check("negative correction retained in Q", negative.fit().q - 4, 1e-13);
  const auto shifted = negative.support(Values{1, 0}, 5);
  s.check("budget around constrained optimum", shifted.upper->value - 1, 1e-13);
  s.check("negative baseline pins source at zero", shifted.lower.value, 1e-13);
}

void correlated(Suite& s) {
  Matrix c(2);
  c.a = {4, 1, 1, 1};
  Mixture m(identity, {6, 7}, c);
  const auto b = m.support(Values{1, 2}, 1);
  s.check("positive covariance lower", b.lower.value - 20 + std::sqrt(12.), 1e-12);
  s.check("positive covariance upper", b.upper->value - 20 - std::sqrt(12.), 1e-12);
  c.a = {1, .6, .6, 1};
  Mixture neg(identity, {-1, 3}, c);
  s.check("marginal residual", neg.fit().q - 1., 1e-13);
  s.check("same-sample error shifts second contribution", diff(neg.fit().contributions, Values{0, 3.6}), 1e-13);
  s.check("whitened support upper", neg.support(Values{1, 0}, 3).upper->value - 1., 1e-12);
  c.a = {1, 1, 1, 1};
  s.require("singular covariance", refused([&] { Mixture(identity, {1, 2}, c); }));
  c.a = {1, .5, .6, 1};
  s.require("asymmetric covariance", refused([&] { Mixture(identity, {1, 2}, c); }));
  c.a = {1, NAN, NAN, 1};
  s.require("nonfinite covariance", refused([&] { Mixture(identity, {1, 2}, c); }));
  s.require("wrong covariance size", refused([&] { Mixture(identity, {1, 2}, Matrix(3)); }));
}

void ambiguity(Suite& s) {
  Mixture m(r({{1, 2}, {2, 4}}), {3, 6}, Matrix::identity(2));
  s.require("collinear profiles", m.fit().rank == 1);
  const auto mass = m.support(Values{1, 1}, 0);
  s.check("optimal low total", mass.lower.value - 1.5, 1e-12);
  s.check("optimal high total", mass.upper->value - 3., 1e-12);
  const auto unique = m.support(Values{1, 2}, 0);
  s.check("identifiable functional lower", unique.lower.value - 3., 1e-12);
  s.check("identifiable functional upper", unique.upper->value - 3., 1e-12);
  const auto sparse = Mixture(r({{.1}, {.4}, {.6}}), {2}, Matrix::identity(1)).support(Values{1, 2, 4}, 1);
  s.check("one tracer three sources min", sparse.lower.value - 5, 1e-12);
  s.check("one tracer three sources max", sparse.upper->value - 30, 1e-12);
  const Panel masked(r({{1, NAN}}), r({{.1, NAN}}), {true, false});
  const Mixture missing(identity, masked, 0);
  s.require("unobserved tracer can leave an unbounded contribution", !missing.support(Values{1, 1}, 4).upper);
  s.check("unobserved lower", missing.support(Values{1, 1}, 4).lower.value - .8, 1e-13);
  s.check("identified part still bounded", missing.support(Values{1, 0}, 4).upper->value - 1.2, 1e-13);
  s.check("zero functional", missing.support(Values{0, 0}, 4).upper->value, 1e-13);
  const Mixture blind(Rectangular(2, 2), data, 0);
  s.check("no visible profile", blind.fit().q - 25., 1e-13);
  s.require("unbounded above despite a canonical zero fit", !blind.support(Values{0, 1}, 0).upper);
  const auto small = r({{1e-15, 0}, {0, 1e15}});
  const auto scaled = Mixture(small, data, 0).support(Values{1e-15, 1e15}, 1);
  s.check("source scales span 30 orders", scaled.lower.value - 7 + std::sqrt(2.), 1e-12);
  s.check("unit conversion", scaled.upper->value - 7 - std::sqrt(2.), 1e-12);
}

void randomized(Suite& s) {
  calx::random::Stream rng(88, 1, 2, 3);
  double error = 0, excess = 0;
  bool ordered = true;
  for (int seed = 0; seed < 160; ++seed) {
    const std::size_t k = 1 + rng.below(6), m = 1 + rng.below(8);
    Rectangular f(k, m);
    for (double& z : f.a)
      z = rng.uniform();
    Values y(m), c(k);
    for (double& z : c)
      z = rng.uniform();
    for (double& z : y)
      z = 4 * rng.uniform() - 1.;
    const Mixture mix(f, y, Matrix::identity(m));
    const auto base = mix.fit();
    auto verify = [&](const Endpoint& end, double budget) {
      const auto& x = end.contributions;
      long double q = 0;
      for (std::size_t j = 0; j < m; ++j) {
        double z = -y[j];
        for (std::size_t i = 0; i < k; ++i)
          z += x[i] * f(i, j);
        q += z * z;
      }
      excess = std::max(excess, static_cast<double>(q) - budget);
      error = std::max(error, std::abs(end.value - std::inner_product(x.begin(), x.end(), c.begin(), 0.)));
      ordered &= *std::min_element(x.begin(), x.end()) >= 0;
    };
    double low = std::inner_product(base.contributions.begin(), base.contributions.end(), c.begin(), 0.), high = low;
    for (double d : {.00001, .2, 2., 5.}) {
      const auto range = mix.support(c, d);
      verify(range.lower, base.q + d);
      verify(range.upper.value(), base.q + d);
      ordered &= low + 1.e-9 >= range.lower.value && high - 1.e-9 <= range.upper->value;
      low = range.lower.value;
      high = range.upper->value;
      // A permutation of the library must leave the same target range.
      std::reverse(c.begin(), c.end());
      for (std::size_t i = 0; i < k / 2; ++i)
        for (std::size_t j = 0; j < m; ++j)
          std::swap(f(i, j), f(k - 1 - i, j));
      const auto reversed = Mixture(f, y, Matrix::identity(m)).support(c, d);
      error = std::max({error, std::abs(low - reversed.lower.value), std::abs(high - reversed.upper->value)});
      std::reverse(c.begin(), c.end());
      for (std::size_t i = 0; i < k / 2; ++i)
        for (std::size_t j = 0; j < m; ++j)
          std::swap(f(i, j), f(k - 1 - i, j));
    }
  }
  s.require("640 nested ranges and nonnegative witnesses", ordered);
  s.check("witness residual exceeds budget", excess, 1e-10);
  s.check("attainment and permutation invariance", error, 1e-9);
}

void invalid(Suite& s) {
  s.require("missing sample", refused([] { Mixture(identity, data, 3); }));
  s.require("negative profile", refused([] { Mixture(r({{1, -2}}), data, 0); }));
  s.require("inconsistent tracer count", refused([] { Mixture(r({{1}}), data, 0); }));
  s.require("negative target", refused([] { Mixture(identity, data, 0).support(Values{1, -1}, 4); }));
  s.require("negative budget", refused([] { Mixture(identity, data, 0).support(Values{1, 1}, -1); }));
  s.require("infinite budget", refused([] { Mixture(identity, data, 0).support(Values{1, 1}, INFINITY); }));
  s.require("missing target coefficient", refused([] { Mixture(identity, data, 0).support(Values{1}, 4); }));
  s.require("face enumeration limit", refused([] { Mixture(Rectangular(13, 2), data, 0).support(Values(13), 1); }));
  s.require("malformed matrix", refused([] {
              auto a = identity;
              a.a.clear();
              Mixture(a, data, 0);
            }));
}
} // namespace
int main() {
  Suite s;
  analytic(s);
  correlated(s);
  ambiguity(s);
  randomized(s);
  invalid(s);
  return s.done();
}

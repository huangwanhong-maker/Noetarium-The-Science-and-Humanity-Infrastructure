#include <climate_risk/compound.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace {
using namespace climate_risk::compound;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

void blocks(Suite& s) {
  for (double a : {0., .01, .45, .99, 1.}) {
    const Logistic m{a};
    double error = 0;
    for (double p : {0., 1e-16, .02, .4, .9, 1.})
      for (double q : {0., 1e-9, .5, 1.}) {
        const auto r = m.joint(p, q);
        if (!(r.both >= p * q && r.both <= std::min(p, q))) throw std::runtime_error("positive dependence bounds");
        error = std::max({error, std::abs(r.either + r.neither - 1),
                          std::abs(r.first_only + r.second_only + r.both - r.either),
                          std::abs(r.first_only - m.joint(q, p).second_only)});
      }
    s.check("probability simplex", error, 3e-15);
    const double p = 1e-15;
    s.check("tail dependence at rare probabilities", m.joint(p, p).both / p - m.tail_dependence(), 2e-15);
  }
  const climate_risk::hazards::AnnualMax x{5, 2, .17}, y{50, 20, -.05};
  s.check("independent maxima", Logistic{1}.joint(x, y, x.level(50), y.level(100)).both - .0002, 1e-16);
  s.check("analytic Gumbel copula", Logistic{.5}.joint(.5, .5).both - std::pow(.5, std::sqrt(2.)), 1e-15);
  const std::array ranks{1., 2., 3., 4.};
  s.check("one discordance", from_ranks(ranks, std::array{11., 15., 13., 16.}).alpha - 1. / 3, 1e-15);
  s.require("unsupported direction", rejects([&] { from_ranks(ranks, std::array{11., 8., 4., 0.}); }));
  s.require("ties require different estimator", rejects([&] { from_ranks(ranks, std::array{11., 11., 14., 19.}); }));
  s.require("reject bad probability", rejects([] { Logistic{.6}.joint(-1, 1); }));
}

void matching(Suite& s) {
  // Nearest-first would pair 4 with 5 and leave 7 without a partner.
  const auto pairs = coincide(std::array{4., 7.}, std::array{1., 5.}, -3, 2);
  s.require("preserve cardinality", pairs.size() == 2 && pairs[0].lag == -3 && pairs[1].lag == -2);
  const auto close = coincide(std::array{1., 7.}, std::array{.5, 1., 5., 8.}, -2, 2);
  s.require("minimize total mismatch", close.size() == 2 && close[0].second == 1 && close[1].second == 3);
  s.require("forward lag only", coincide(std::array{2.}, std::array{1.}, 0, 2).empty());
  s.require("no duplicate time", rejects([] { coincide(std::array{1., 1.}, std::array{2.}, 0, 2); }));
  // Compare with unrestricted bipartite enumeration, including crossed assignments.
  int disagreements = 0;
  for (int k = 1; k < 32; ++k)
    for (int l = 1; l < 32; ++l) {
      std::vector<double> a, b;
      for (int i = 0; i < 5; ++i) {
        if (k & (1 << i)) a.push_back(i);
        if (l & (1 << i)) b.push_back(i + .25);
      }
      const auto result = coincide(a, b, -1., 2.);
      double cost = 0;
      for (const auto& r : result)
        cost += std::abs(r.lag);
      std::size_t n = 0;
      double best = 0;
      auto explore = [&](auto& self, std::size_t i, int used, std::size_t count, double value) -> void {
        if (i == a.size()) {
          if (count > n || (count == n && value < best)) {
            n = count;
            best = value;
          }
          return;
        }
        self(self, i + 1, used, count, value);
        for (std::size_t j = 0; j < b.size(); ++j)
          if (!(used & (1 << j)) && b[j] - a[i] >= -1 && b[j] - a[i] <= 2)
            self(self, i + 1, used | (1 << j), count + 1, value + std::abs(b[j] - a[i]));
      };
      explore(explore, 0, 0, 0, 0);
      disagreements += result.size() != n || cost != best;
    }
  s.require("all 961 pairs of event sets vs exhaustive matching", disagreements == 0);
}
} // namespace
int main() {
  Suite s;
  blocks(s);
  matching(s);
  return s.done();
}

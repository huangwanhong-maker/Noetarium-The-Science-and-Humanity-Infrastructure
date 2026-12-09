// Checks of the zero test of a stochastic reaction network (vacuum.hpp).
//
// - Presence only: on 200 random networks of three species and reactions of order up to three, adding a molecule
//   never lowers any propensity, at every state of the box {0..5}³ (brute force; the obstruction to a zero test).
// - The clocked zero test's false zero from the exact law of absorption equals (1 + γN)^(−m) exactly, in
//   rationals, for m = 1, 2, 3, γ = 10, 50 and N = 1, 5, 20.
// - At a fixed concentration N/Ω = 5 the exact false zero is the same for Ω = 1, 2, 4 (equal rationals).
// - With X absent the clock completes by t = 3 with the Erlang probability 1 − 4e⁻³ (m = 2): Gillespie's paths,
//   20 000 of them, within four binomial standard deviations.
// - The Chernoff time m + L + √(2mL + L²) bounds the exact Erlang quantile at δ = 10⁻³ for m = 1 … 4.
// - The doubler's exact law of the copies left at the halt equals the closed form Π-product exactly (N = 6).
// - Its probability of the right output, Π [1 − (1 + γn)^(−2)] for γ = 2, against 20 000 Gillespie paths, within
//   four binomial standard deviations (an independent method).
// - The truncated vacuum series on the Fock box {0..12}: its diagonal equals δ_{n0} for n ≤ M and
//   (−1)^M C(n − 1, M) for n > M (M = 0 … 5), and the operator is diagonal (to rounding).
// - Summed to the top of the box (M = 12) it is the projector |0⟩⟨0| on the box (to rounding).

#include <physical_computing/chemical/vacuum.hpp>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <cmath>

using namespace physical_computing;
using morphe::arithmetic::Rational;

namespace {

double binomial(long long n, long long k) {
  if (k < 0 || k > n) return 0;
  double c = 1;
  for (long long q = 0; q < k; q++) c = c * static_cast<double>(n - q) / static_cast<double>(q + 1);
  return c;
}

}  // namespace

int main() {
  calx::verification::Suite s;

  // Presence only, by brute force.
  {
    calx::random::Stream rng(20261209, 1, 0, 0);
    long long violations = 0, tested = 0;
    for (int net_index = 0; net_index < 200; net_index++) {
      physis::chemistry::Network net;
      net.species = {"A", "B", "C"};
      for (int r = 0; r < 6; r++) {
        std::vector<std::pair<std::string, unsigned>> lhs, rhs;
        for (const char* sp : {"A", "B", "C"}) {
          const auto a = static_cast<unsigned>(rng.below(4)), b = static_cast<unsigned>(rng.below(3));
          if (a) lhs.push_back({sp, a});
          if (b) rhs.push_back({sp, b});
        }
        net.add("r" + std::to_string(r), lhs, rhs, Rational(1 + static_cast<long long>(rng.below(5))));
      }
      for (long long x = 0; x <= 5; x++)
        for (long long y = 0; y <= 5; y++)
          for (long long z = 0; z <= 5; z++)
            for (std::size_t i = 0; i < 3; i++) {
              tested++;
              if (chemical::smallest_increment(net, {x, y, z}, i) < 0) violations++;
            }
    }
    s.require("presence only: no propensity falls when a molecule is added", violations == 0 && tested == 200LL * 216 * 3,
              std::to_string(violations) + " of " + std::to_string(tested));
  }

  // The clocked zero test, exactly.
  {
    int mismatches = 0;
    for (unsigned m : {1u, 2u, 3u})
      for (long long g : {10LL, 50LL})
        for (long long N : {1LL, 5LL, 20LL}) {
          chemical::ClockedZeroTest t{m, Rational(g)};
          if (!(t.exact_false_zero(N) == t.false_zero(N))) mismatches++;
        }
    s.require("zero test: exact absorption gives (1 + γN)^(−m) in rationals", mismatches == 0, std::to_string(mismatches) + " mismatches of 18");
  }
  {
    chemical::ClockedZeroTest t{2, Rational(50)};
    const Rational e1 = t.exact_false_zero(5, 1), e2 = t.exact_false_zero(10, 2), e4 = t.exact_false_zero(20, 4);
    s.require("zero test: the error depends on N/Ω, not on N (Ω = 1, 2, 4)", e1 == e2 && e2 == e4 && e1 == Rational(1, 251 * 251),
              std::to_string(e1.to_double()) + " " + std::to_string(e4.to_double()));
  }
  {
    chemical::ClockedZeroTest t{2, Rational(50)};
    const auto net = t.network();
    calx::random::Stream rng(20261209, 2, 0, 0);
    const int runs = 20000;
    int done = 0;
    for (int k = 0; k < runs; k++) {
      std::vector<double> times;
      std::vector<physis::chemistry::State> states;
      physis::chemistry::gillespie(net, t.start(0), 3.0, rng, times, states);
      if (states.back()[3] == 1) done++;
    }
    const double p = 1 - 4 * std::exp(-3.0), sd = std::sqrt(p * (1 - p) / runs);
    s.check("zero test: completion by t = 3 is Erlang(2) (4σ)", static_cast<double>(done) / runs - p, 4 * sd);
  }
  {
    bool bounded = true;
    std::string detail;
    for (unsigned m = 1; m <= 4; m++) {
      chemical::ClockedZeroTest t{m, Rational(50)};
      const double exact = t.decision_time(1e-3), bound = t.chernoff_time(1e-3);
      bounded = bounded && bound >= exact && std::fabs(t.completion_by(exact) - (1 - 1e-3)) < 1e-12;
      detail += std::to_string(exact) + "≤" + std::to_string(bound) + " ";
    }
    s.require("zero test: the Chernoff time bounds the Erlang quantile (δ = 1e-3, m = 1..4)", bounded, detail);
  }

  // The doubler.
  {
    chemical::ClockedDoubler d{2, Rational(50)};
    const auto law = d.exact_law(6);
    bool equal = law.size() == 7;
    for (long long k = 0; k <= 6 && equal; k++) equal = law.count(k) && law.at(k) == d.halt_with(6, k);
    s.require("doubler: the exact law of the halt equals the closed form (N = 6, γ = 50)", equal,
              "P(right) = " + std::to_string(d.correct(6).to_double()));
  }
  {
    chemical::ClockedDoubler d{2, Rational(2)};
    const auto net = d.network();
    calx::random::Stream rng(20261209, 3, 0, 0);
    const int runs = 20000;
    int right = 0;
    for (int k = 0; k < runs; k++) {
      std::vector<double> times;
      std::vector<physis::chemistry::State> states;
      physis::chemistry::gillespie(net, d.start(6), 1e9, rng, times, states);
      if (states.back()[0] == 0 && states.back()[1] == 12) right++;
    }
    const double p = d.correct(6).to_double(), sd = std::sqrt(p * (1 - p) / runs);
    s.check("doubler: P(Y = 2N) against Gillespie's paths (γ = 2, 4σ)", static_cast<double>(right) / runs - p, 4 * sd);
  }

  // The vacuum series.
  {
    const std::size_t cap = 12;
    double worst = 0, off = 0;
    for (unsigned M = 0; M <= 5; M++) {
      const auto S = chemical::vacuum_series(cap, M);
      for (std::size_t n = 0; n <= cap; n++) {
        const double expected = n <= M ? (n == 0 ? 1.0 : 0.0) : (M % 2 ? -1.0 : 1.0) * binomial(static_cast<long long>(n) - 1, M);
        worst = std::max({worst, std::fabs(S(n, n) - expected), std::fabs(chemical::vacuum_series_value(static_cast<long long>(n), M) - expected)});
        for (std::size_t j = 0; j <= cap; j++)
          if (j != n) off = std::max(off, std::fabs(S(n, j)));
      }
    }
    s.check("vacuum series: δ_{n0} up to M, (−1)^M C(n−1, M) beyond (M = 0..5)", worst, 1e-9);
    s.check("vacuum series: diagonal on the box", off, 1e-12);
    const auto P = chemical::vacuum_series(cap, cap);
    double err = 0;
    for (std::size_t i = 0; i <= cap; i++)
      for (std::size_t j = 0; j <= cap; j++) err = std::max(err, std::fabs(P(i, j) - (i == 0 && j == 0 ? 1.0 : 0.0)));
    s.check("vacuum series: to the top of the box it is |0⟩⟨0|", err, 1e-9);
  }
  return s.done();
}

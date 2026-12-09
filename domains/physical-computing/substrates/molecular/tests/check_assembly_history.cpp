// Checks of the history-dependent assembly (assembly_history.hpp).
//
// - Conservation: the totals of A and of B stay 1 over every protocol of the engine's sweep (within 5 × 10⁻¹⁴).
// - The monomers' closed forms: A alone, [A] = 1/(1 + 2k_aa t), [A₂] = (1 − [A])/2; mixed at once with k_aa = k_bb,
//   [A] = [B] = 1/(1 + (k_ab + 2k_aa)t) (within 10⁻¹⁰ relative at four times).
// - The engine's numbers: R, L and f for H1 and H2 at its six decimals (within 10⁻⁶), and its claim f(H1) > 0.65,
//   f(H2) < 0.10.
// - The engine's delay sweep: its eight selectivities (within 10⁻⁶), strictly decreasing with the delay.
// - The simultaneous protocol's limit is the branching ratio k_ab/(k_ab + 2k_aa) = 2/3, whatever k_rc and k_li: at
//   t = 10⁶ within 10⁻⁶ for the engine's closures and for k_rc = 0.5, k_li = 10; R + L → 1/2 likewise; the approach
//   is a 1/t law (t(f − 2/3) the same at 10⁵ and 10⁶ within 1%).
// - The history curve's limit: u₀(3 − u₀)/3 for r = 2 against history_limit() (within 10⁻¹⁰) and against the rate
//   equations run to 10⁶ (within 10⁻⁶) at four delays; for r = 3 (k_ab = 9) history_limit() against the rate
//   equations (within 10⁻⁶).
// - The exact chain: two of each monomer close into the ring with probability 4/5 exactly (in rationals); after the
//   delay 3, 0.8 e^{−4.5} (within 10⁻¹²); and the expected products R + L are ⌊N/2⌋ for N = 2..16 (within 10⁻¹⁰).
// - The exact chain at N = 16 lies within 1/N of the rate equations' limits, both protocols (the scale of an O(1/N)
//   correction, not a theorem); the values from N = 2 are reported.

#include <physical_computing/molecular/assembly_history.hpp>

#include <calx/verification/check.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

using physical_computing::molecular::HistoryAssembly;

int main() {
  calx::verification::Suite s;
  HistoryAssembly h;
  const std::vector<double> delays{0, 0.1, 0.25, 0.5, 1, 2, 3, 5};
  const std::vector<double> engine_f{0.676378, 0.581037, 0.470355, 0.351968, 0.231432, 0.135766, 0.0953, 0.058904};

  std::vector<HistoryAssembly::Outcome> sweep;
  double drift = 0;
  for (double tau : delays) {
    sweep.push_back(h.protocol(tau));
    drift = std::max({drift, std::fabs(HistoryAssembly::total_a(sweep.back().end) - 1),
                      std::fabs(HistoryAssembly::total_b(sweep.back().end) - 1)});
  }
  s.check("the totals of A and of B are conserved over the sweep", drift, 5e-14);

  {
    double worst = 0;
    for (double t : {0.1, 0.5, 2.0, 3.0}) {
      HistoryAssembly::State y{};
      y[HistoryAssembly::A] = 1;
      y = h.advance(y, t, 20000);
      worst = std::max({worst, std::fabs(y[HistoryAssembly::A] / h.alone(t) - 1),
                        std::fabs(y[HistoryAssembly::A2] - (1 - h.alone(t)) / 2) / ((1 - h.alone(t)) / 2)});
      const auto m = h.protocol(0, t);
      worst = std::max({worst, std::fabs(m.end[HistoryAssembly::A] / h.symmetric(t) - 1),
                        std::fabs(m.end[HistoryAssembly::B] / h.symmetric(t) - 1)});
    }
    s.check("the monomers follow their closed forms (A alone; A = B mixed at once)", worst, 1e-10);
  }

  {
    const auto& h1 = sweep[0];
    const auto& h2 = sweep[6];
    const double err = std::max({std::fabs(h1.end[HistoryAssembly::ring] - 0.329641), std::fabs(h1.end[HistoryAssembly::linear] - 0.157721),
                                 std::fabs(h1.selectivity() - 0.676378), std::fabs(h2.end[HistoryAssembly::ring] - 0.046283),
                                 std::fabs(h2.end[HistoryAssembly::linear] - 0.439378), std::fabs(h2.selectivity() - 0.0953)});
    const bool claim = h1.selectivity() > 0.65 && h2.selectivity() < 0.10;
    s.check("the engine's H1 and H2 (R, L, f) and its claim f(H1) > 0.65, f(H2) < 0.10", claim ? err : INFINITY, 1e-6);
  }

  {
    double err = 0;
    bool decreasing = true;
    for (std::size_t i = 0; i < delays.size(); i++) {
      err = std::max(err, std::fabs(sweep[i].selectivity() - engine_f[i]));
      if (i && !(sweep[i].selectivity() < sweep[i - 1].selectivity())) decreasing = false;
    }
    s.check("the engine's delay sweep, strictly decreasing", decreasing ? err : INFINITY, 1e-6);
  }

  {
    const auto far = h.protocol(0, 1e6, 40000), near = h.protocol(0, 1e5, 40000);
    HistoryAssembly g = h;
    g.k_rc = 0.5, g.k_li = 10;
    const auto other = g.protocol(0, 1e6, 40000);
    const double p = h.branching();
    const double err = std::max({std::fabs(far.selectivity() - p), std::fabs(other.selectivity() - p),
                                 std::fabs(far.end[HistoryAssembly::ring] + far.end[HistoryAssembly::linear] - 0.5),
                                 std::fabs(other.end[HistoryAssembly::ring] + other.end[HistoryAssembly::linear] - 0.5)});
    const double a = 1e6 * (far.selectivity() - p), b = 1e5 * (near.selectivity() - p);
    const bool law = std::fabs(a / b - 1) < 0.01;
    s.check("the simultaneous protocol tends to the branching ratio 2/3, whatever the closures (f(40) − 2/3 = " +
                std::to_string(sweep[0].selectivity() - p) + ", t(f − 2/3) → " + std::to_string(a) + ")",
            law ? err : INFINITY, 1e-6);
  }

  {
    double closed = 0, rates = 0;
    for (double tau : {0.1, 0.5, 1.0, 3.0}) {
      const double u = 1 / (1 + 2 * h.k_aa * tau), exact = u * (3 - u) / 3;
      closed = std::max(closed, std::fabs(h.history_limit(tau) - exact));
      rates = std::max(rates, std::fabs(h.protocol(tau, 1e6, 40000).selectivity() - exact));
    }
    HistoryAssembly g = h;
    g.k_ab = 9;  // r = 3
    double other = 0;
    for (double tau : {0.5, 3.0}) other = std::max(other, std::fabs(g.history_limit(tau) - g.protocol(tau, 1e6, 40000).selectivity()));
    s.check("the history curve's limit u0(3 - u0)/3 by quadrature and by the rate equations (r = 2, and r = 3); f(inf) at the engine's delay = " +
                std::to_string(h.history_limit(3)),
            closed < 1e-10 ? std::max(rates, other) : INFINITY, 1e-6);
  }

  {
    const bool four_fifths = h.ring_probability_two() == morphe::arithmetic::Rational(morphe::arithmetic::Integer(4), morphe::arithmetic::Integer(5));
    const double delayed_two = std::fabs(h.exact(2, 3).selectivity() - 0.8 * std::exp(-4.5));
    double products = 0;
    std::string reported;
    for (long long N = 2; N <= 16; N++) {
      const auto c = h.exact(N), d = h.exact(N, 3);
      products = std::max({products, std::fabs(c.ring + c.linear - static_cast<double>(N / 2)), std::fabs(d.ring + d.linear - static_cast<double>(N / 2))});
      if (N % 2 == 0) reported += " N=" + std::to_string(N) + ": " + std::to_string(c.selectivity()) + " / " + std::to_string(d.selectivity()) + ";";
    }
    s.check("the exact chain: P(ring | two of each) = 4/5, after the delay 0.8 e^-4.5, and R + L = floor(N/2)",
            four_fifths ? std::max(delayed_two, products) : INFINITY, 1e-10);

    const double n = 16, at_once = std::fabs(h.exact(16).selectivity() - h.branching()),
                 later = std::fabs(h.exact(16, 3).selectivity() - h.history_limit(3));
    s.check("the exact chain at N = 16 lies within 1/N of the rate equations' limits (f at once / after the delay:" + reported + ")",
            std::max(at_once, later), 1 / n);
  }

  return s.done();
}

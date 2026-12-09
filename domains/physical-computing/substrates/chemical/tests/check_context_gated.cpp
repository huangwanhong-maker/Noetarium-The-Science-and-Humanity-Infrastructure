// Checks of the context-gated enzyme (context_gated.hpp).
//
// - The active fraction of the binding polynomial equals the rate law Sⁿ/(K_aⁿ + Sⁿ) · K_i^m/(K_i^m + S^m) (to 1e−15)
//   over S ∈ [0, 3] in every context.
// - The truth tables over (u₁, u₂) = (0,0), (1,0), (0,1), (1,1): OR 0111, AND 0001, XOR 0110 (exact).
// - The engine's margin: in every context the lowest 1 exceeds the highest 0 by more than 0.55.
// - N independent two-state enzymes: the stationary law of their count (physis's GTH on the birth–death chain,
//   N = 12) is Binomial(N, p) (to 1e−12).
// - The gate's error with N copies, the exact binomial tail, lies below Chernoff's bound exp(−N D(½ ‖ p)) for
//   N = 1 … 200 at every input of every context; the copies needed for an error below 10⁻⁶ are reported.

#include <physical_computing/chemical/context_gated.hpp>

#include <physis/statistical_mechanics/master_equation.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <string>

using namespace physical_computing;

int main() {
  calx::verification::Suite s;
  const chemical::GatedEnzyme E;
  const auto contexts = chemical::GatedEnzyme::contexts();
  {
    double worst = 0;
    for (const auto& c : contexts)
      for (int i = 0; i <= 300; i++) {
        const double S = 0.01 * i;
        const double law = std::pow(S, 4) / (std::pow(c.K_a, 4) + std::pow(S, 4)) * std::pow(c.K_i, 6) / (std::pow(c.K_i, 6) + std::pow(S, 6));
        worst = std::max(worst, std::fabs(E.active_fraction(S, c) - law));
      }
    s.check("binding polynomial: the active fraction is the engine's rate law", worst, 1e-15);
  }
  {
    std::string tables;
    bool ok = true;
    const char* expected[] = {"0111", "0001", "0110"};
    double worst_margin = 1;
    for (std::size_t k = 0; k < contexts.size(); k++) {
      std::string row;
      double lowest_one = 2, highest_zero = -1;
      for (auto [u1, u2] : {std::pair{0, 0}, {1, 0}, {0, 1}, {1, 1}}) {
        const bool o = E.output(u1, u2, contexts[k]);
        row += o ? "1" : "0";
        const double p = E.active_fraction(u1 + u2, contexts[k]);
        o ? lowest_one = std::min(lowest_one, p) : highest_zero = std::max(highest_zero, p);
      }
      ok = ok && row == expected[k];
      worst_margin = std::min(worst_margin, lowest_one - highest_zero);
      tables += contexts[k].name + " " + row + " ";
    }
    s.require("truth tables: OR 0111, AND 0001, XOR 0110", ok, tables);
    s.require("margin: lowest 1 above highest 0 by more than 0.55 in every context", worst_margin > 0.55, "smallest margin " + std::to_string(worst_margin));
  }
  {
    const unsigned N = 12;
    const double on = 0.7, off = 0.3, p = on / (on + off);
    calx::linalg::Matrix k(N + 1);
    for (unsigned i = 0; i <= N; i++) {
      if (i < N) k(i, i + 1) = (N - i) * on;
      if (i > 0) k(i, i - 1) = i * off;
    }
    const auto pi = physis::statistical_mechanics::stationary(k);
    double worst = 0;
    for (unsigned i = 0; i <= N; i++) {
      const double b = std::exp(std::lgamma(N + 1.0) - std::lgamma(i + 1.0) - std::lgamma(N - i + 1.0) + i * std::log(p) + (N - i) * std::log(1 - p));
      worst = std::max(worst, std::fabs(pi[i] - b));
    }
    s.check("copies: the count of N independent enzymes is binomial (stationary law)", worst, 1e-12);
  }
  {
    bool bounded = true;
    std::string needed;
    for (const auto& c : contexts) {
      for (int S = 1; S <= 2; S++) {
        const double p = E.active_fraction(S, c);
        for (unsigned N = 1; N <= 200; N++) bounded = bounded && chemical::GatedEnzyme::error(p, N) <= chemical::GatedEnzyme::chernoff(p, N) * (1 + 1e-12);
      }
      needed += c.name + " " + std::to_string(E.minimum_copies(c, 1e-6)) + " ";
    }
    s.require("copies: the exact error lies below Chernoff's bound (N = 1..200)", bounded, "copies for error below 1e-6: " + needed);
  }
  return s.done();
}

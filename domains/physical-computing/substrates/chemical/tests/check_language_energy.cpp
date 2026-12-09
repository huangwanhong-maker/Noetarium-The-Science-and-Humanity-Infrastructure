// Checks of the energy of a word produced by chemistry (language_energy.hpp).
//
// - The grammar's closed forms (E[K], E[N_r], E|w|, H) equal their series summed to K = 600 (within 1e-12).
// - 200 000 sampled derivations have a mean length within four standard errors of (1 + p)/(1 − p).
// - Rings of M = 3, 5, 8 sub-steps at Δμ = 0.5, 6, 12: physis's exact entropy production per completed firing
//   is Δμ (within 1e-9 relative).
// - physis's current statistics on the same rings give the TUR ratio (Δμ/2M) coth(Δμ/2M) (within 1e-9), never
//   below 1.
// - The time to complete N = 5 firings of M = 4 sub-steps (Δμ = 6): physis's exact phase-type moments on a line
//   with a reflecting floor 40 sub-steps below give ε_T² = coth(Δμ/2M)/(N M) (within 1e-9 relative; the floor's
//   effect is of order e^{−60}).
// - The least dissipation W(M) = 2 N M arccoth(ε² N M) reaches precision ε exactly (physis's current statistics
//   at Δμ = W/N, within 1e-8), and falls toward the TUR floor 2/ε² as M grows, never below it.
// - The mismatch cost of a noisy channel lies in [0, D(p‖q)], is D(p‖q) for an erasure, and 0 when p = q.
// - The engine's three languages: the account's intrinsic energy is B ln 2 + D + max(N Δμ, 2/ε²) k_B T (within
//   1e-12 relative); its precision sweep at ε = 0.001 exceeds 1.9 × 10⁶ k_B T (the engine's own assertion).
// - The wall-plug account with the engine's peripheral figures (1e-18 J for a wet word; 6e-12 and 6e-3 J for a
//   microfluidic and a single-channel reading, split as its 1 mW pump and 5 mW LED): the core's share is
//   W/(W + W_peripheral) (within 1e-12), the reading dominates the last two, and five boundaries stay missing.

#include <physical_computing/chemical/language_energy.hpp>

#include <calx/verification/check.hpp>
#include <physis/statistical_mechanics/first_passage.hpp>

#include <cmath>
#include <string>
#include <vector>

using namespace physical_computing;
namespace sm = physis::statistical_mechanics;

int main() {
  calx::verification::Suite s;

  {
    chemical::PolymerGrammar G;
    double sumP = 0, EK = 0, H = 0;
    for (std::size_t k = 0; k <= 600; k++) {
      const double P = G.probability(k);
      sumP += P, EK += P * static_cast<double>(k), H -= P * std::log2(P);
    }
    const double worst = std::max({std::fabs(sumP - 1), std::fabs(EK - G.expected_recursions()), std::fabs(EK + 1 - G.expected_rules()),
                                   std::fabs(2 * EK + 1 - G.expected_length()), std::fabs(H - G.derivation_entropy_bits())});
    s.check("grammar: E[K] = 4, E[N_r] = 5, E|w| = 9 and H = H2(p)/(1-p) equal their series", worst, 1e-12);

    calx::random::Stream rng(20261209, 7, 0, 0);
    const std::size_t n = 200000;
    double mean = 0;
    for (std::size_t i = 0; i < n; i++) mean += 2.0 * static_cast<double>(G.sample(rng)) + 1;
    mean /= static_cast<double>(n);
    s.check("grammar: sampled mean length within four standard errors of 9", std::fabs(mean - G.expected_length()) / std::sqrt(G.length_variance() / n), 4.0);
  }

  {
    double worst_sigma = 0, worst_tur = 0, least = 1e300;
    for (std::size_t M : {3u, 5u, 8u})
      for (double dmu : {0.5, 6.0, 12.0}) {
        chemical::DrivenFiring F{dmu, 1.0, M};
        const auto k = F.ring();
        const auto irr = sm::irreversibility(k);
        const double rate = F.forward_rate - F.backward_rate();  // completed firings per unit time × M / M
        const double per_firing = irr.entropy_production / (rate / static_cast<double>(M));
        worst_sigma = std::max(worst_sigma, std::fabs(per_firing - dmu) / dmu);
        const auto cs = sm::current_statistics(k, F.increments());
        worst_tur = std::max(worst_tur, std::fabs(cs.tur_ratio - F.tur_ratio()) / F.tur_ratio());
        least = std::min(least, cs.tur_ratio);
      }
    s.check("driven ring: exact entropy production per firing equals the affinity", worst_sigma, 1e-9);
    s.check("driven ring: TUR ratio equals (dmu/2M) coth(dmu/2M), never below 1", least >= 1 ? worst_tur : INFINITY, 1e-9);
  }

  {
    chemical::DrivenFiring F{6.0, 1.0, 4};
    const std::size_t N = 5, floor = 40, level = N * F.substeps;
    const auto k = F.line(floor, level);
    std::vector<std::size_t> transient;
    for (std::size_t i = 0; i < floor + level; i++) transient.push_back(i);
    std::vector<double> alpha(transient.size(), 0.0);
    alpha[floor] = 1;
    const auto P = sm::phase_type(k, transient, alpha);
    const double m1 = P.moment(1), m2 = P.moment(2);
    const double eps2 = (m2 - m1 * m1) / (m1 * m1);
    const double want = F.precision_squared(static_cast<double>(N));
    s.check("first passage: epsilon_T^2 of N firings equals coth(dmu/2M)/(N M)", std::fabs(eps2 - want) / want, 1e-9);
  }

  {
    const double N = 5, eps = 0.05;
    double prev = 1e300, worst = 0;
    bool falling = true, above = true;
    for (std::size_t M : {100u, 200u, 400u, 1600u}) {
      const double W = chemical::least_dissipation(N, eps, static_cast<double>(M));
      chemical::DrivenFiring F{W / N, 1.0, M};
      const auto cs = sm::current_statistics(F.ring(), F.increments());
      const double eps2 = cs.variance_rate / (cs.mean_rate * N);  // ε² of the count after the time N/J
      worst = std::max(worst, std::fabs(eps2 - eps * eps) / (eps * eps));
      falling = falling && W < prev;
      above = above && W > 2 / (eps * eps);
      prev = W;
    }
    const bool shape = falling && above && prev < 1.001 * 2 / (eps * eps);
    s.check("least dissipation reaches the precision exactly, falling toward 2/eps^2 from above", shape ? worst : INFINITY, 1e-8);
  }

  {
    calx::random::Stream rng(20261209, 7, 1, 0);
    const auto simplex = [&](std::size_t n) {
      std::vector<double> v(n);
      double t = 0;
      for (auto& x : v) x = rng.exponential(), t += x;
      for (auto& x : v) x /= t;
      return v;
    };
    bool ok = true;
    for (int trial = 0; trial < 50; trial++) {
      const auto p = simplex(4), q = simplex(4);
      std::vector<std::vector<double>> G(4);
      for (auto& row : G) row = simplex(3);
      const double D = sm::relative_entropy(p, q), C = chemical::mismatch_cost(G, p, q);
      std::vector<std::vector<double>> E(4, std::vector<double>{1.0, 0.0, 0.0});
      ok = ok && C >= -1e-14 && C <= D + 1e-14 && std::fabs(chemical::mismatch_cost(E, p, q) - D) < 1e-14 && std::fabs(chemical::mismatch_cost(G, p, p)) < 1e-14;
    }
    s.require("mismatch cost in [0, D(p||q)], D for an erasure, 0 when p = q", ok, "50 random channels");
  }

  {
    const double Hbits = chemical::PolymerGrammar{}.derivation_entropy_bits();
    struct Row { double N, B, dmu, D, eps; };
    const std::vector<Row> rows = {{9, 0, 0.5, 0, 0.25}, {9, 1, 6, 0.693147, 0.10}, {5, Hbits, 12, 0.5, 0.05}};
    double worst = 0;
    for (const auto& r : rows) {
      chemical::LanguageEnergy L{300, r.N, r.B, r.dmu, r.D, r.eps};
      const double want = (r.B * std::numbers::ln2 + r.D + std::max(r.N * r.dmu, 2 / (r.eps * r.eps))) * L.kT();
      worst = std::max(worst, std::fabs(L.intrinsic() - want) / want);
    }
    chemical::LanguageEnergy sweep{300, 5, Hbits, 6, 0.5, 0.001};
    s.check("budget: intrinsic = B ln2 + D + max(N dmu, 2/eps^2) kT; above 1.9e6 kT at eps = 0.001", sweep.intrinsic() / sweep.kT() > 1.9e6 ? worst : INFINITY, 1e-12);

    chemical::LanguageEnergy cf{300, 5, Hbits, 12, 0.5, 0.05};
    const double W = cf.intrinsic();
    double worst_share = 0;
    bool reading_dominates = true, five_missing = true;
    for (double per : {1e-18, 6e-12, 6e-3}) {
      std::vector<computer::BoundaryTerm> peri;
      if (per == 1e-18)
        peri = {{"amortised mixing", computer::Boundary::drive, per, computer::Basis::declared, "engine CC7"}};
      else
        peri = {{"pump, 1 mW", computer::Boundary::drive, per / 6, computer::Basis::declared, "engine CC7"},
                {"LED optical reading, 5 mW", computer::Boundary::conversion, 5 * per / 6, computer::Basis::declared, "engine CC7"}};
      const auto A = cf.wall_plug(peri);
      worst_share = std::max(worst_share, std::fabs(A.core_share() - W / (W + per)) / (W / (W + per)));
      if (per > 1e-18) reading_dominates = reading_dominates && A.dominant() == computer::Boundary::conversion;
      five_missing = five_missing && A.missing().size() == (per == 1e-18 ? 5u : 4u);
    }
    s.check("wall plug: core share W/(W + W_peripheral); the reading dominates; omitted boundaries reported",
            reading_dominates && five_missing ? worst_share : INFINITY, 1e-12);
  }
  return s.done();
}

// The energy of producing a word of a language by chemistry: a polymer grammar, its rule firings as driven steps
// of a Markov chain, and the engine's five-term account (engine CC7 of the chemistry manuscripts, "the expected
// thermodynamic energy of a language"; the Brownian clock of CC15 is the same chain).
//
// The grammar. S → a S b with probability p, S → c with 1 − p. The number K of recursive firings is geometric,
// P(K = k) = p^k (1 − p), so that a derivation fires N_r = K + 1 rules and writes |w| = 2K + 1 symbols:
//
//   E[K] = p/(1 − p),   E[N_r] = 1/(1 − p),   E|w| = (1 + p)/(1 − p),   Var|w| = 4p/(1 − p)²,
//   H(derivation) = H₂(p)/(1 − p) bits
//
// (the last because H(K) = Σ_k P(k) log 1/P(k) and E[K] log 1/p + log 1/(1 − p) = H₂(p)/(1 − p)). The engine's
// p = 0.8 gives 4, 5, 9 and 3.61 bits.
//
// A rule firing as a driven step. Each firing is realised as M sub-steps of a unicyclic chain, forward at rate k₊
// and backward at k₋ = k₊ e^{−Δμ/M}, so that one firing dissipates the affinity Δμ (in k_B T): the entropy
// production per completed firing is Δμ exactly (Schnakenberg's σ = J A on the ring's one cycle,
// physis::statistical_mechanics::irreversibility). Counting completed firings, the current has
//
//   J = (k₊ − k₋)/M,   D₂ = (k₊ + k₋)/M²,   D₂σ/(2J²) = (Δμ/2M) coth(Δμ/2M) ≥ 1,
//
// the thermodynamic uncertainty relation (Barato and Seifert 2015) with equality only as Δμ/M → 0. A word of N
// firings is therefore known to a relative precision ε² = coth(Δμ/2M)/(N M): the same for the count after the
// mean time and, exactly for every N, for the time to complete them (the first passage of a biased walk to level
// N M has mean N M/(k₊ − k₋) and variance N M (k₊ + k₋)/(k₊ − k₋)³). Two consequences the engine's account does
// not state:
//
//   - at any affinity, ε² > 1/(N M): a precision ε needs at least 1/(N ε²) sub-steps in all, more internal states
//     than the grammar has, whatever is spent;
//   - with M sub-steps the least dissipation that reaches ε is W(M) = 2 N M arccoth(ε² N M) k_B T, which falls to
//     the TUR floor 2/ε² only as M → ∞.
//
// The five terms (the engine's): W = W_Landauer + W_affinity + W_mismatch + W_TUR,excess + W_peripheral, with
// W_Landauer = B k_B T ln 2 for B bits erased (Landauer 1961), W_affinity = N Δμ k_B T, W_mismatch = D k_B T for a
// declared D in nats, W_TUR,excess = max(0, 2 k_B T/ε² − W_affinity), and the peripheral energy declared per word.
// The engine charges the full D(p‖q) as the mismatch cost; the mismatch cost of a channel G proper is
// D(p‖q) − D(Gp‖Gq) (Kolchinsky and Wolpert 2017), at most D(p‖q) and equal to it only when the channel forgets
// everything (an erasure): mismatch_cost() computes it.
//
// State: none beyond the chains built for the checks; the account is closed-form. Noise: sampled derivations only,
// from calx's keyed stream. Limits: a firing is one cycle of a uniform ring (no branching inside a firing, no
// error); the Landauer term counts declared bits; the peripheral figures are the engine's declared numbers, put on
// the wall-plug account (computer/wallplug.hpp) with the boundaries they omit reported missing. Checks:
// tests/check_language_energy.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/random/stream.hpp>
#include <physis/statistical_mechanics/fluctuations.hpp>
#include <physis/statistical_mechanics/master_equation.hpp>
#include <physis/units/constants.hpp>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

// S → a S b (p) | c (1 − p).
struct PolymerGrammar {
  double p = 0.8;

  double probability(std::size_t k) const { return std::pow(p, static_cast<double>(k)) * (1 - p); }
  double expected_recursions() const { return p / (1 - p); }
  double expected_rules() const { return 1 / (1 - p); }
  double expected_length() const { return (1 + p) / (1 - p); }
  double length_variance() const { return 4 * p / ((1 - p) * (1 - p)); }
  double derivation_entropy_bits() const { return -(p * std::log2(p) + (1 - p) * std::log2(1 - p)) / (1 - p); }

  // One derivation's number of recursive firings K.
  std::size_t sample(calx::random::Stream& rng) const {
    std::size_t k = 0;
    while (rng.uniform() < p) k++;
    return k;
  }
  static std::string word(std::size_t k) { return std::string(k, 'a') + "c" + std::string(k, 'b'); }
};

// One rule firing as M sub-steps of a uniform unicyclic chain with affinity Δμ (k_B T) per firing.
struct DrivenFiring {
  double delta_mu = 6, forward_rate = 1;
  std::size_t substeps = 1;

  double backward_rate() const { return forward_rate * std::exp(-delta_mu / static_cast<double>(substeps)); }
  // The rates of a ring of `substeps` states (at least 3, so that forward and backward are distinct pairs).
  calx::linalg::Matrix ring() const {
    const std::size_t M = substeps;
    if (M < 3) throw std::invalid_argument("physical_computing::chemical::DrivenFiring::ring: at least three sub-steps");
    calx::linalg::Matrix k(M);
    for (std::size_t i = 0; i < M; i++) k(i, (i + 1) % M) = forward_rate, k((i + 1) % M, i) = backward_rate();
    return k;
  }
  // The counted current: 1/M per forward sub-step, so that its mean is the rate of completed firings.
  calx::linalg::Matrix increments() const {
    const std::size_t M = substeps;
    calx::linalg::Matrix d(M);
    for (std::size_t i = 0; i < M; i++) d(i, (i + 1) % M) = 1.0 / M, d((i + 1) % M, i) = -1.0 / M;
    return d;
  }
  // (Δμ/2M) coth(Δμ/2M).
  double tur_ratio() const {
    const double x = delta_mu / (2.0 * static_cast<double>(substeps));
    return x / std::tanh(x);
  }
  // ε² of N firings: coth(Δμ/2M)/(N M).
  double precision_squared(double firings) const {
    const double x = delta_mu / (2.0 * static_cast<double>(substeps));
    return 1 / (std::tanh(x) * firings * static_cast<double>(substeps));
  }
  // The rates of a line of sub-steps from a reflecting floor `floor` sub-steps below the start to an absorbing
  // level `level` above it: states 0 … floor + level, the last absorbing.
  calx::linalg::Matrix line(std::size_t floor, std::size_t level) const {
    const std::size_t n = floor + level + 1;
    calx::linalg::Matrix k(n);
    for (std::size_t i = 0; i + 1 < n; i++) {
      k(i, i + 1) = forward_rate;
      if (i + 1 < n - 1) k(i + 1, i) = backward_rate();
    }
    return k;
  }
};

// The least dissipation (k_B T) with which N firings of M sub-steps each reach relative precision ε:
// 2 N M arccoth(ε² N M); infinite when ε² N M ≤ 1.
inline double least_dissipation(double firings, double epsilon, double substeps) {
  const double y = epsilon * epsilon * firings * substeps;
  if (!(y > 1)) return std::numeric_limits<double>::infinity();
  return firings * substeps * std::log((y + 1) / (y - 1));
}

// The mismatch cost D(p‖q) − D(Gp‖Gq) (nats) of a channel G, G[i][j] = P(j | i).
inline double mismatch_cost(const std::vector<std::vector<double>>& G, std::span<const double> p, std::span<const double> q) {
  if (G.size() != p.size() || p.size() != q.size()) throw std::invalid_argument("physical_computing::chemical::mismatch_cost: one row of G per state");
  const std::size_t m = G.empty() ? 0 : G[0].size();
  std::vector<double> Gp(m, 0.0), Gq(m, 0.0);
  for (std::size_t i = 0; i < G.size(); i++)
    for (std::size_t j = 0; j < m; j++) Gp[j] += p[i] * G[i][j], Gq[j] += q[i] * G[i][j];
  return physis::statistical_mechanics::relative_entropy(p, q) - physis::statistical_mechanics::relative_entropy(Gp, Gq);
}

// The engine's five-term account of one word, in joules at temperature T.
struct LanguageEnergy {
  double temperature = 300;
  double firings = 5, bits_erased = 0, delta_mu = 6, mismatch_nats = 0, precision = 0.1;

  double kT() const { return physis::units::si::boltzmann * temperature; }
  double landauer() const { return bits_erased * physis::statistical_mechanics::landauer_bound(temperature); }
  double affinity() const { return firings * delta_mu * kT(); }
  double mismatch() const { return mismatch_nats * kT(); }
  double tur_floor() const { return physis::statistical_mechanics::precision_cost_bound(temperature, precision); }
  double tur_excess() const { return std::max(0.0, tur_floor() - affinity()); }
  double intrinsic() const { return landauer() + affinity() + mismatch() + tur_excess(); }
  // The fewest sub-steps in all (N M) with which a uniform chain can reach the precision at any affinity.
  double least_substeps() const { return 1 / (precision * precision); }

  // The word's wall-plug account: the four intrinsic terms at the core (derived), the peripheral terms as the
  // caller declares them; boundaries without a term are reported missing by the account.
  computer::WallPlugAccount wall_plug(const std::vector<computer::BoundaryTerm>& peripheral, double pue = 1.0, double reuse_runs = 1.0) const {
    computer::WallPlugAccount A(pue, reuse_runs);
    A.add({"Landauer, bits erased", computer::Boundary::core, landauer(), computer::Basis::derived, "Landauer 1961"});
    A.add({"affinity of the firings", computer::Boundary::core, affinity(), computer::Basis::derived, "N Δμ k_B T"});
    A.add({"mismatch", computer::Boundary::core, mismatch(), computer::Basis::declared, "engine CC7"});
    A.add({"precision beyond the affinity (TUR)", computer::Boundary::core, tur_excess(), computer::Basis::derived, "Barato and Seifert 2015"});
    for (const auto& t : peripheral) A.add(t);
    return A;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "chemical word assembler under a polymer grammar";
    d.accepts = {tasks::Kind::energy, tasks::Kind::function};
    d.inputs = {{"affinity per firing", "k_B T"}, {"precision", "1"}};
    d.outputs = {{"word", "symbols"}, {"energy per word", "J"}};
    d.time_scale = 1;
    d.materials.materials = {{"activated monomers a, b, c and their fuel", "the word and the driving"}};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "polymer grammar S → aSb | c; firings as unicyclic driven chains; the engine's five-term account on the wall-plug boundary";
    d.limits = {"a firing is one uniform cycle", "bits erased and peripheral energies declared"};
    return d;
  }
};

}  // namespace physical_computing::chemical

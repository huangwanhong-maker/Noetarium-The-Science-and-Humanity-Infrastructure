// Hierarchical chemical computation across scales: modules of fast-mixing microstates read as macrostates, exact
// when the chain lumps and with a leakage bound when it nearly does (scheme C6 of the heterogeneous-semantics
// manuscript, engines CC6 and CC14); and the elimination of a fast vibrational sector into an effective bond free
// energy, with the decimation of an Ising chain (engine CC12, "Hopf-algebraic renormalisation").
//
// The module (the manuscript's benchmark). Six microstates in three blocks {0, 1}, {2, 3}, {4, 5}, intra-block
// rate 5, and inter-block rates whose sums into each block agree within a block at δ = 0, so that the chain lumps
// strongly (Kemeny and Snell; physis::statistical_mechanics::strongly_lumpable) onto the macro generator with rates
// 0.8, 0.2; 0.4, 0.9; 0.5, 0.3. A defect δ moves rate between two targets of states 0 and 2 (and back on 1 and
// 3); the manuscript's original family stays a Markov generator only for δ ≤ 0.2, its re-balanced family for
// δ ≤ 0.5. The closure error e(t) = p₀ e^{tQ_δ} V − (p₀V) e^{tQ_M} obeys Duhamel's formula
// e(t) = ∫₀ᵗ p₀ e^{sQ_δ} (Q_δV − VQ_M) e^{(t−s)Q_M} ds. Each row of Q_δV − VQ_M sums to zero, and a zero-sum row
// vector x contracts under e^{τQ_M} as ‖x e^{τQ_M}‖₁ ≤ e^{−ατ}‖x‖₁ with α Dobrushin's coupling rate
// min_{a≠b}(q_ab + q_ba + Σ_{c∉{a,b}} min(q_ac, q_bc)) (two copies of the macro chain meet at least at that rate),
// whence, for every initial law,
//
//   ½‖e(t)‖₁ ≤ (‖Q_δV − VQ_M‖_row / 2α)(1 − e^{−αt}),
//
// which for the benchmark (‖·‖_row = 2δ, α = 1) is the manuscript's δ(1 − e^{−t}). The error is linear in p₀ and
// the norm convex, so the worst initial law is a vertex: the bound is checked on all six.
//
// Composition. A finer level whose every microstate splits into substates with rates to each target state split in
// declared proportions lumps onto the six microstates, and hence (V₁V₂) onto the three macrostates: closure under
// vertical composition is the product of collectors.
//
// The bond and its vibrations (the engine's CC12 model). A bond s ∈ {0, 1} carries a vibrational ladder v ∈ {0, 1, 2}
// with energies E(0, v) = vε_v and E(1, v) = E_b + v(ε_v − g). Integrating out v gives the effective bond free
// energy F = E_b − β⁻¹ ln(Z₁/Z₀), Z_s = Σ_v e^{−β(E(s,v) − E(s,0))}: an identity of equilibrium statistics. As a chain:
// vibrational hops v ↔ v ± 1 at rate e^{−βΔE/2}/ε, bond flips (0, v) ↔ (1, v) at rate e^{−βΔE/2}; aggregated with
// the stationary weights (physis's `aggregated`), the two-state bond chain has the equilibrium F exactly at every
// ε, and its relaxation rate approaches the full chain's slow eigenvalue only as ε → 0, to first order in ε: the
// reduction is exact for statics and approximate for dynamics. The engine's "counterterm" is defined as the
// negative of the term its naive promotion adds, so its zero error is an identity, not a test.
//
// The decimation of a ring of Ising spins: summing every other spin gives 2 cosh(K(s₁ + s₃)) = A e^{K′s₁s₃} with
// K′ = ½ ln cosh 2K and A = 2√(cosh 2K), so Z_{2N}(K) = A^N Z_N(K′), Z_N(K) = (2 cosh K)^N + (2 sinh K)^N.
//
// State: probability vectors on the microstates. Noise: none. Numerics: calx's expm and general eigenvalues.
// Limits: small chains, dense. Checks: tests/check_hierarchical.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigenvalues.hpp>
#include <calx/linalg/expm.hpp>
#include <physis/statistical_mechanics/lumping.hpp>
#include <physis/statistical_mechanics/master_equation.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

// The closure error p₀ e^{tQ} V − (p₀V) e^{tQ_M} for rates k (i → j) on a partition `block` and macro rates.
inline std::vector<double> closure_error(const calx::linalg::Matrix& k, std::span<const std::size_t> block, const calx::linalg::Matrix& macro, std::span<const double> p0, double t) {
  const auto Ef = calx::linalg::expm(t * physis::statistical_mechanics::generator(k));
  const auto Em = calx::linalg::expm(t * physis::statistical_mechanics::generator(macro));
  std::vector<double> fine(macro.n, 0.0), q0(macro.n, 0.0), coarse(macro.n, 0.0);
  for (std::size_t i = 0; i < k.n; i++) {
    q0[block[i]] += p0[i];
    for (std::size_t j = 0; j < k.n; j++) fine[block[j]] += p0[i] * Ef(i, j);
  }
  for (std::size_t A = 0; A < macro.n; A++)
    for (std::size_t B = 0; B < macro.n; B++) coarse[B] += q0[A] * Em(A, B);
  for (std::size_t B = 0; B < macro.n; B++) fine[B] -= coarse[B];
  return fine;
}

// Dobrushin's coupling rate of a chain: min over a ≠ b of q_ab + q_ba + Σ_{c ∉ {a,b}} min(q_ac, q_bc).
inline double dobrushin_rate(const calx::linalg::Matrix& k) {
  double best = INFINITY;
  for (std::size_t a = 0; a < k.n; a++)
    for (std::size_t b = a + 1; b < k.n; b++) {
      double r = k(a, b) + k(b, a);
      for (std::size_t c = 0; c < k.n; c++)
        if (c != a && c != b) r += std::min(k(a, c), k(b, c));
      best = std::min(best, r);
    }
  return best;
}

// ‖QV − VQ_M‖_row, the largest absolute row sum of the defect of the intertwining.
inline double defect_row_norm(const calx::linalg::Matrix& k, std::span<const std::size_t> block, const calx::linalg::Matrix& macro) {
  const auto Q = physis::statistical_mechanics::generator(k), Qm = physis::statistical_mechanics::generator(macro);
  double worst = 0;
  for (std::size_t i = 0; i < k.n; i++) {
    double row = 0;
    for (std::size_t B = 0; B < macro.n; B++) {
      double fine = 0;
      for (std::size_t j = 0; j < k.n; j++)
        if (block[j] == B) fine += Q(i, j);
      row += std::fabs(fine - Qm(block[i], B));
    }
    worst = std::max(worst, row);
  }
  return worst;
}

// The uniform-in-time bound on ½‖e(t)‖₁.
inline double leakage_bound(const calx::linalg::Matrix& k, std::span<const std::size_t> block, const calx::linalg::Matrix& macro, double t) {
  const double a = dobrushin_rate(macro), d = defect_row_norm(k, block, macro);
  return a > 0 ? d / (2 * a) * (1 - std::exp(-a * t)) : d / 2 * t;
}

// The manuscript's six-to-three benchmark.
struct HierarchicalModule {
  double delta = 0;
  bool rebalanced = false;  // the family that stays a generator to δ = 0.5

  calx::linalg::Matrix micro() const {
    const double d = delta;
    double r[6][6] = {{0, 5.0, 0.5 + d, 0.3, 0.1, 0.1},     {5.0, 0, 0.2 - d, 0.6, 0.15, 0.05}, {0.25, 0.15, 0, 5.0, 0.6 + d, 0.3},
                      {0.10, 0.30, 5.0, 0, 0.4 - d, 0.5}, {0.3, 0.2, 0.15, 0.15, 0, 5.0},     {0.2, 0.3, 0.20, 0.10, 5.0, 0}};
    if (rebalanced) r[1][2] = 0.5 - d, r[1][3] = 0.3, r[2][4] = 0.5 + d, r[2][5] = 0.4, r[3][4] = 0.5 - d, r[3][5] = 0.4;
    calx::linalg::Matrix k(6);
    for (std::size_t i = 0; i < 6; i++)
      for (std::size_t j = 0; j < 6; j++) {
        if (i != j && r[i][j] < 0) throw std::invalid_argument("physical_computing::chemical::HierarchicalModule: δ outside the family's generators");
        k(i, j) = r[i][j];
      }
    return k;
  }
  static std::vector<std::size_t> blocks() { return {0, 0, 1, 1, 2, 2}; }
  static calx::linalg::Matrix macro() {
    calx::linalg::Matrix m(3);
    m(0, 1) = 0.8, m(0, 2) = 0.2, m(1, 0) = 0.4, m(1, 2) = 0.9, m(2, 0) = 0.5, m(2, 1) = 0.3;
    return m;
  }
  // A finer level: each microstate i splits into (i, a) and (i, b) with internal swap rate `swap`; the rate from
  // (i, x) to (j, y) is k_ij w_y with w = (share, 1 − share). It lumps onto the microstates for any share.
  calx::linalg::Matrix finer(double share = 0.3, double swap = 20) const {
    const auto k = micro();
    calx::linalg::Matrix f(12);
    for (std::size_t i = 0; i < 6; i++) {
      f(2 * i, 2 * i + 1) = f(2 * i + 1, 2 * i) = swap;
      for (std::size_t j = 0; j < 6; j++)
        if (j != i)
          for (std::size_t x = 0; x < 2; x++) f(2 * i + x, 2 * j) = k(i, j) * share, f(2 * i + x, 2 * j + 1) = k(i, j) * (1 - share);
    }
    return f;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "hierarchical module of fast-mixing chemical microstates";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"initial microstate law", "1"}};
    d.outputs = {{"macrostate law", "1"}};
    d.time_scale = 1;
    d.materials.materials = {{"molecular modules with fast internal conformational exchange", "the microstates"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "continuous-time Markov chain lumped onto blocks; Duhamel leakage with Dobrushin's contraction";
    d.limits = {"the manuscript's rates", "dense, small chains"};
    return d;
  }
};

// The engine's bond with a vibrational ladder (CC12).
struct BondWithVibrations {
  double beta = 1, vib = 0.65, bond = 1.20, coupling = 0.45, epsilon = 0.01;

  double energy(std::size_t s, std::size_t v) const { return s == 0 ? v * vib : bond + v * (vib - coupling); }
  // The vibrational partition function of bond state s, its ground level as the reference (E_b left out).
  double partition(std::size_t s) const {
    double z = 0;
    for (std::size_t v = 0; v < 3; v++) z += std::exp(-beta * (energy(s, v) - energy(s, 0)));
    return z;
  }
  double effective_free_energy() const { return bond - std::log(partition(1) / partition(0)) / beta; }
  // States (s, v) as 3s + v.
  calx::linalg::Matrix rates() const {
    calx::linalg::Matrix k(6);
    const auto hop = [&](std::size_t a, std::size_t b, double scale) {
      const double dE = energy(b / 3, b % 3) - energy(a / 3, a % 3);
      k(a, b) = scale * std::exp(-beta * dE / 2), k(b, a) = scale * std::exp(beta * dE / 2);
    };
    for (std::size_t s = 0; s < 2; s++)
      for (std::size_t v = 0; v < 2; v++) hop(3 * s + v, 3 * s + v + 1, 1 / epsilon);
    for (std::size_t v = 0; v < 3; v++) hop(v, 3 + v, 1);
    return k;
  }
  static std::vector<std::size_t> blocks() { return {0, 0, 0, 1, 1, 1}; }
  // The two-state bond chain aggregated with the stationary weights.
  calx::linalg::Matrix bond_chain() const {
    const auto k = rates();
    const auto pi = physis::statistical_mechanics::stationary(k);
    const auto b = blocks();
    return physis::statistical_mechanics::aggregated(k, b, pi);
  }
  // The full chain's slowest relaxation rate (the least non-zero |eigenvalue| of its generator).
  double slow_rate() const {
    const auto ev = calx::linalg::eigenvalues(physis::statistical_mechanics::generator(rates()));
    double best = INFINITY;
    for (const auto& z : ev)
      if (std::abs(z) > 1e-9) best = std::min(best, std::abs(z.real()));
    return best;
  }
};

// The decimation of a ring of Ising spins.
struct IsingDecimation {
  static double next(double K) { return 0.5 * std::log(std::cosh(2 * K)); }
  static double ring_partition(std::size_t N, double K) {
    return std::pow(2 * std::cosh(K), static_cast<double>(N)) + std::pow(2 * std::sinh(K), static_cast<double>(N));
  }
  static double factor(double K) { return 2 * std::sqrt(std::cosh(2 * K)); }
};

}  // namespace physical_computing::chemical

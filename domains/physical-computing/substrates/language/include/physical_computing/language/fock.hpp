// The hard-core semantic Fock sector of ch. 62 of *Emerging Computing for Climate Changes* (Huang 2026) and its
// two-concept discourse chain (engine EC12, Part A): what the chapter's algebra is, exactly, and what its Markov
// chain does.
//
// The sector. K concepts, each present or absent: the basis states are the subsets S ⊆ {1, …, K}, the state of S at
// index Σ_{i∈S} 2^{i−1}, so that for K = 2 the order is the monograph's {|0⟩, |c₁⟩, |c₂⟩, |c₁c₂⟩}. On it:
//
//   C_i |S⟩ = |S ∪ {i}⟩ if i ∉ S, else 0  (creation; C_iᵀ annihilates),   N_i = C_i C_iᵀ  (the number of concept i),
//   P_{0,T} = Π_{i∈T} (1 − N_i)  (silence on T; P₀ = P_{0,{1..K}} = |0⟩⟨0|),
//   M_ij |S⟩ = |S − {i} ∪ {j}⟩ if i ∈ S ∌ j;  |S⟩ if i, j ∈ S;  0 otherwise  (the monograph's directional merge).
//
// For K = 2 these are the engine's matrices entry for entry. They are the operators of K two-level systems with no
// sign between modes (hard-core bosons, the spin-½ or Pauli operators): C_i C_j = C_j C_i, whereas fermions would
// anticommute; on one mode C_i² = 0, C_iᵀC_i + C_iC_iᵀ = 1 and C_iᵀC_i − C_iC_iᵀ = 1 − 2N_i, the relation [σ⁺, σ⁻] =
// σ_z of sl(2). No finite matrices satisfy the canonical relation [a, a†] = 1, since a commutator has trace 0 and the
// identity of order n has trace n: what the chapter calls the "non-Weyl" silence identity is simply the algebra of
// a truncated, exclusive occupation. The merge operators give, for each pair i ≠ j, E₊ = M_ji − D_ij, E₋ = E₊ᵀ,
// H = [E₊, E₋], with D_ij the projector on the states holding both i and j: Chevalley's relations [H, E±] = ±2E±
// hold on every doublet {S, S − {j} ∪ {i}}, each a spin ½.
//
// The discourse chain. The engine's generator Q_lang is written in the column convention (Q_ij the rate from state j
// to state i; columns sum to 0). The monograph writes it as a combination of the sector's operators (its eq. for
// L_lang), which discourse_generator_from_operators() builds; physis's master equation reads rates k_ij from i to j,
// so k = Qᵀ off the diagonal. What the chain gives, by physis's GTH algorithm: the stationary law (exactly
// (69, 115, 171, 320)/675), the stationary currents J_{i←j} = Q_ij π_j − Q_ji π_i, Kolmogorov's cycle ratios, and
// the characteristic polynomial of 100 Q in integers by Faddeev and LeVerrier's recursion (exact), whose roots are
// the relaxation rates. The edge 3 → 0 has no reverse (Q₀₃ > 0 = Q₃₀), so Schnakenberg's entropy production,
// Σ J ln(π_j Q_ij / π_i Q_ji), is infinite: the chain's "broken detailed balance" is topological, and it carries
// no finite thermodynamic cost until a reverse rate is declared.
//
// Sources: the operators as the monograph defines them (ch. 62, its proposition on the merge algebra and its
// theorem on the discourse generator); Schnakenberg (1976, Rev. Mod. Phys. 48, 571) for cycle affinities; Faddeev
// and LeVerrier's recursion as in Gantmacher (1959, The Theory of Matrices, vol. 1, ch. IV).
//
// State: none (operators and a generator). Parameters: the engine's rates (per unit time; the monograph declares no
// unit of time). Noise: none. Limits: a mathematical model of discourse among people, with no material substrate;
// K ≤ 12 (dense matrices of order 2^K); the rates are the engine's declared numbers, not fitted to any record.
// Checks: tests/check_fock.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <physis/statistical_mechanics/master_equation.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::language {

using calx::linalg::Matrix;

// [A, B] = AB − BA.
inline Matrix commutator(const Matrix& a, const Matrix& b) { return a * b - b * a; }

inline Matrix transpose(const Matrix& a) {
  Matrix t(a.n);
  for (std::size_t i = 0; i < a.n; i++)
    for (std::size_t j = 0; j < a.n; j++) t(j, i) = a(i, j);
  return t;
}

inline double frobenius(const Matrix& a) {
  double s = 0;
  for (double v : a.a) s += v * v;
  return std::sqrt(s);
}

inline double max_abs_difference(const Matrix& a, const Matrix& b) {
  if (a.n != b.n) throw std::invalid_argument("physical_computing::language::max_abs_difference: matrices of one order");
  double m = 0;
  for (std::size_t k = 0; k < a.a.size(); k++) m = std::max(m, std::fabs(a.a[k] - b.a[k]));
  return m;
}

inline double trace(const Matrix& a) {
  double s = 0;
  for (std::size_t i = 0; i < a.n; i++) s += a(i, i);
  return s;
}

// The hard-core sector of K concepts (indices 1 … K, as the monograph numbers them).
class HardCoreSector {
 public:
  explicit HardCoreSector(std::size_t concepts) : k_(concepts) {
    if (concepts < 1 || concepts > 12) throw std::invalid_argument("physical_computing::language::HardCoreSector: 1 to 12 concepts");
  }
  std::size_t concepts() const { return k_; }
  std::size_t dimension() const { return std::size_t{1} << k_; }
  static bool holds(std::size_t state, std::size_t i) { return (state >> (i - 1)) & 1u; }

  Matrix creation(std::size_t i) const {
    check(i);
    Matrix c(dimension());
    for (std::size_t s = 0; s < dimension(); s++)
      if (!holds(s, i)) c(s | bit(i), s) = 1;
    return c;
  }
  Matrix annihilation(std::size_t i) const { return language::transpose(creation(i)); }
  Matrix number(std::size_t i) const {
    check(i);
    Matrix n(dimension());
    for (std::size_t s = 0; s < dimension(); s++) n(s, s) = holds(s, i) ? 1 : 0;
    return n;
  }
  // P_{0,T}: the projector on the states holding no concept of T.
  Matrix silence(const std::vector<std::size_t>& on) const {
    std::size_t mask = 0;
    for (std::size_t i : on) check(i), mask |= bit(i);
    Matrix p(dimension());
    for (std::size_t s = 0; s < dimension(); s++) p(s, s) = (s & mask) == 0 ? 1 : 0;
    return p;
  }
  Matrix silence() const {
    Matrix p(dimension());
    p(0, 0) = 1;
    return p;
  }
  // The projector on one basis state.
  Matrix projector(std::size_t state) const {
    if (state >= dimension()) throw std::invalid_argument("physical_computing::language::HardCoreSector::projector: no such state");
    Matrix p(dimension());
    p(state, state) = 1;
    return p;
  }
  // D_ij: the projector on the states holding both i and j.
  Matrix both(std::size_t i, std::size_t j) const {
    check(i), check(j);
    Matrix p(dimension());
    for (std::size_t s = 0; s < dimension(); s++) p(s, s) = holds(s, i) && holds(s, j) ? 1 : 0;
    return p;
  }
  // M_ij, the monograph's merge of concept i into concept j.
  Matrix merge(std::size_t i, std::size_t j) const {
    check(i), check(j);
    if (i == j) throw std::invalid_argument("physical_computing::language::HardCoreSector::merge: two distinct concepts");
    Matrix m(dimension());
    for (std::size_t s = 0; s < dimension(); s++) {
      if (holds(s, i) && holds(s, j)) m(s, s) = 1;
      else if (holds(s, i)) m((s & ~bit(i)) | bit(j), s) = 1;
    }
    return m;
  }
  // The sl(2) triple of the pair (i, j): E₊ = M_ji − D_ij, E₋ = E₊ᵀ, H = [E₊, E₋].
  struct Sl2 {
    Matrix e_plus, e_minus, h;
  };
  Sl2 sl2(std::size_t i, std::size_t j) const {
    Sl2 t;
    t.e_plus = merge(j, i) - both(i, j);
    t.e_minus = language::transpose(t.e_plus);
    t.h = commutator(t.e_plus, t.e_minus);
    return t;
  }

 private:
  std::size_t k_;
  static std::size_t bit(std::size_t i) { return std::size_t{1} << (i - 1); }
  void check(std::size_t i) const {
    if (i < 1 || i > k_) throw std::invalid_argument("physical_computing::language::HardCoreSector: concepts are numbered 1 to K");
  }
};

// The engine's discourse generator Q_lang (EC12): columns are the states left, rows the states entered.
inline Matrix discourse_generator() {
  const double q[4][4] = {{-0.35, 0.08, 0.05, 0.02}, {0.20, -0.38, 0.10, 0.04}, {0.15, 0.18, -0.35, 0.09}, {0.00, 0.12, 0.20, -0.15}};
  Matrix Q(4);
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++) Q(i, j) = q[i][j];
  return Q;
}

// The same generator as the monograph writes it with the sector's operators (its decomposition of L_lang):
// (0.20 C₁ + 0.15 C₂ − 0.35)P₀ + 0.18(M₁₂ − P₃) + 0.10(M₂₁ − P₃) + 0.12 C₂P₁ + 0.20 C₁P₂ + 0.08 C₁ᵀP₁ + 0.05 C₂ᵀP₂
// + 0.04 C₂ᵀP₃ + 0.09 C₁ᵀP₃ + 0.02 P₀C₁ᵀC₂ᵀP₃ − (0.38 P₁ + 0.35 P₂ + 0.15 P₃).
inline Matrix discourse_generator_from_operators() {
  const HardCoreSector f(2);
  const Matrix I = Matrix::identity(4), P0 = f.silence(), P1 = f.projector(1), P2 = f.projector(2), P3 = f.projector(3);
  const Matrix C1 = f.creation(1), C2 = f.creation(2), A1 = f.annihilation(1), A2 = f.annihilation(2);
  Matrix L = (0.20 * C1 + 0.15 * C2 - 0.35 * I) * P0;
  L = L + 0.18 * (f.merge(1, 2) - P3) + 0.10 * (f.merge(2, 1) - P3);
  L = L + 0.12 * (C2 * P1) + 0.20 * (C1 * P2) + 0.08 * (A1 * P1) + 0.05 * (A2 * P2);
  L = L + 0.04 * (A2 * P3) + 0.09 * (A1 * P3) + 0.02 * (P0 * A1 * A2 * P3);
  L = L - (0.38 * P1 + 0.35 * P2 + 0.15 * P3);
  return L;
}

// Rates k_ij (from i to j) in physis's convention, from a generator in the column convention.
inline Matrix rates_from_generator(const Matrix& Q) {
  Matrix k(Q.n);
  for (std::size_t i = 0; i < Q.n; i++)
    for (std::size_t j = 0; j < Q.n; j++)
      if (i != j) k(i, j) = Q(j, i);
  return k;
}

// The Metzler property and conservation: off-diagonal entries ≥ 0 and every column summing to 0 (to tol).
inline bool metzler_conservative(const Matrix& Q, double tol = 1e-12) {
  for (std::size_t j = 0; j < Q.n; j++) {
    double s = 0;
    for (std::size_t i = 0; i < Q.n; i++) {
      if (i != j && Q(i, j) < 0) return false;
      s += Q(i, j);
    }
    if (std::fabs(s) > tol) return false;
  }
  return true;
}

// The stationary law, by physis's GTH algorithm.
inline std::vector<double> stationary(const Matrix& Q) { return physis::statistical_mechanics::stationary(rates_from_generator(Q)); }

// J_{i←j} = Q_ij π_j − Q_ji π_i, the net stationary current from j to i.
inline Matrix stationary_currents(const Matrix& Q, const std::vector<double>& pi) {
  Matrix J(Q.n);
  for (std::size_t i = 0; i < Q.n; i++)
    for (std::size_t j = 0; j < Q.n; j++)
      if (i != j) J(i, j) = Q(i, j) * pi[j] - Q(j, i) * pi[i];
  return J;
}

// ln Π (forward rate / backward rate) round the cycle c₀ → c₁ → … → c₀ (column convention).
inline double cycle_affinity(const Matrix& Q, const std::vector<std::size_t>& cycle) {
  double a = 0;
  for (std::size_t s = 0; s < cycle.size(); s++) {
    const std::size_t from = cycle[s], to = cycle[(s + 1) % cycle.size()];
    a += std::log(Q(to, from)) - std::log(Q(from, to));
  }
  return a;
}

// Schnakenberg's entropy production ½ Σ J ln(π_j Q_ij / π_i Q_ji); +∞ when an edge carries flow one way only.
inline double entropy_production(const Matrix& Q, const std::vector<double>& pi) {
  double s = 0;
  for (std::size_t i = 0; i < Q.n; i++)
    for (std::size_t j = i + 1; j < Q.n; j++) {
      const double fwd = Q(i, j) * pi[j], bwd = Q(j, i) * pi[i];
      if (fwd == 0 && bwd == 0) continue;
      if (fwd == 0 || bwd == 0) return std::numeric_limits<double>::infinity();
      s += (fwd - bwd) * std::log(fwd / bwd);
    }
  return s;
}

// det(λI − A) = Σ_k c_k λ^k for an integer matrix A (row-major, order n), by Faddeev and LeVerrier's recursion in
// exact integer arithmetic: M₁ = I, c_{n−k} = −tr(A M_k)/k, M_{k+1} = A M_k + c_{n−k} I. Returns c₀ … c_n.
inline std::vector<long long> characteristic_polynomial(const std::vector<long long>& A, std::size_t n) {
  if (A.size() != n * n) throw std::invalid_argument("physical_computing::language::characteristic_polynomial: an n × n matrix");
  std::vector<long long> c(n + 1, 0), M(n * n, 0), AM(n * n, 0);
  c[n] = 1;
  for (std::size_t i = 0; i < n; i++) M[i * n + i] = 1;
  for (std::size_t k = 1; k <= n; k++) {
    for (std::size_t i = 0; i < n; i++)
      for (std::size_t j = 0; j < n; j++) {
        long long s = 0;
        for (std::size_t l = 0; l < n; l++) s += A[i * n + l] * M[l * n + j];
        AM[i * n + j] = s;
      }
    long long tr = 0;
    for (std::size_t i = 0; i < n; i++) tr += AM[i * n + i];
    if (tr % static_cast<long long>(k) != 0) throw std::logic_error("physical_computing::language::characteristic_polynomial: inexact division");
    c[n - k] = -tr / static_cast<long long>(k);
    M = AM;
    for (std::size_t i = 0; i < n; i++) M[i * n + i] += c[n - k];
  }
  return c;
}

// The discourse chain as a substrate: its generator, what it is, and what it gives.
class DiscourseChain {
 public:
  explicit DiscourseChain(Matrix generator = discourse_generator()) : q_(std::move(generator)) {
    if (!metzler_conservative(q_)) throw std::invalid_argument("physical_computing::language::DiscourseChain: a Metzler generator whose columns sum to 0");
  }
  const Matrix& generator() const { return q_; }
  std::vector<double> stationary() const { return language::stationary(q_); }
  Matrix currents() const { return stationary_currents(q_, stationary()); }
  double entropy_production() const { return language::entropy_production(q_, stationary()); }
  // p(t) = exp(Qt) p(0), by physis's master equation.
  std::vector<double> evolve(const std::vector<double>& p0, double t) const {
    return physis::statistical_mechanics::evolve(rates_from_generator(q_), p0, t);
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "language", d.substrate = "hard-core semantic Fock sector and its discourse chain (a model; no material substrate)";
    d.accepts = {tasks::Kind::phenomenon};
    d.outputs = {{"occupation probabilities of the sector's states", "1"}};
    d.model = "K two-level occupations with the monograph's creation, silence and merge operators; a four-state Markov chain (Huang 2026, ch. 62; engine EC12)";
    d.limits = {"people, not matter: a model of discourse, with no device behind it", "rates declared by the engine, in no stated unit of time",
                "two concepts in the chain; exclusive occupation (no repetition of a concept)"};
    return d;
  }

 private:
  Matrix q_;
};

}  // namespace physical_computing::language

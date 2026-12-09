// The zero test of a stochastic reaction network: why mass action cannot ask "is X absent?", how a clock answers it
// with a one-sided error, a register-machine program that uses it, and the vacuum projector of the Doi–Peliti
// algebra truncated to finite order (class A of the chemistry manuscripts: *Chemistry Computing: A Survey and a
// Position*, the class of discrete chemical computation; engines CC1, CC10 and CC13).
//
// The substrate is a well-mixed volume Ω holding small numbers of molecules, its state the vector n of counts, its
// dynamics the continuous-time Markov chain of mass action (Gillespie 1977; physis::chemistry::kinetics), in which
// reaction r fires at the propensity a_r(n) = c_r Π_i C(n_i, α_ir).
//
// Presence only. Every propensity is non-decreasing in every count: C(n, α) ≤ C(n + 1, α) for α ≥ 0. So any rate
// that is positive when X is absent stays positive when X is present, and no reaction (nor any non-negative
// combination of reactions) fires only at n_X = 0. Mass action senses presence, never absence; a zero test must be
// approximated (Soloveichik, Cook, Winfree and Bruck 2008, *Natural Computing* 7, 615, who make the approximation
// by a clock and show that bounded-error stochastic networks are Turing universal). smallest_increment() measures
// the monotonicity on any network and state, so that the obstruction is checked rather than asserted.
//
// The clocked zero test. A clock molecule passes through stages C_0 → C_1 → … → C_m, each at the slow rate k_s,
// while any X present resets the test: X + C_j → X + R at k_f per pair (R: "X was present"). With N copies of X in
// volume Ω the reset at each stage wins with probability γN/Ω / (1 + γN/Ω), γ = k_f/k_s, so the test reports a
// false zero (the clock completes) with probability
//
//   ε(N, Ω) = (1 + γ N/Ω)^(−m),
//
// and never reports a false presence. With X absent the clock completes at the Erlang(m, k_s) time; the time by
// which it has completed with probability 1 − δ lies below m + L + √(2mL + L²) with L = ln(1/δ) (the lower-tail
// Chernoff bound of the Poisson count of clock steps). ClockedZeroTest builds the network on physis's kinetics and
// gives ε both in closed form and from the exact law of absorption (physis::chemistry::absorption, in rationals).
// The error depends on the concentration N/Ω and on γ, not on N alone: at a fixed concentration a larger volume
// does not lower it.
//
// A register machine. The program "while X > 0: X ← X − 1, Y ← Y + 2; halt" runs as a program-counter molecule
// P_0, …, P_m: P_j + X → P_0 + 2Y at k_f (decrement, restart the clock), P_j → P_{j+1} at k_s (the clock), P_m the
// halt. From N copies it halts with k copies of X left (output Y = 2(N − k)) with probability
//
//   P(k) = (1 + γk/Ω)^(−m) Π_{n=k+1..N} [1 − (1 + γn/Ω)^(−m)],
//
// so it returns the right answer with probability Π_{n=1..N} [1 − (1 + γn/Ω)^(−m)] and is wrong only by halting
// early. ClockedDoubler gives the law exactly and in closed form.
//
// The vacuum projector. In the Doi–Peliti algebra (physis::chemistry::doi_peliti) the projector on the empty state
// is the normal-ordered exponential |0⟩⟨0| = Σ_k (−1)^k (a†)^k a^k / k!, whose k-th term is the propensity
// operator of an order-k reaction. Truncated after order M it acts on |n⟩ as the partial alternating sum
// s_M(n) = Σ_{k=0..min(M,n)} (−1)^k C(n, k), which equals δ_{n0} for n ≤ M and (−1)^M C(n − 1, M) for n > M: exact up
// to M molecules, wrong by (−1)^M at M + 1, and growing as n^M beyond. A finite network of finite order realises the
// projector only on states with at most M molecules (and the signed coefficients need an inhibitory mechanism
// besides). vacuum_series() builds the truncated operator on the box; vacuum_series_value() is the closed form.
//
// State and parameters: counts (dimensionless), the volume Ω in units of the reference volume in which the rate
// constants are given, the slow rate k_s in s⁻¹ (the unit of time), γ dimensionless. Noise: the intrinsic noise of
// the Markov chain, sampled with calx's keyed streams through physis's Gillespie. Integrator: none; laws are exact
// (rational arithmetic) and paths are exact samples.
//
// Limits: the reactions are ideal (no leak C_j → C_{j+1} catalysed by nothing, no spurious resets); a molecule of R
// once made is never consumed (the test is used once); the clock's stages are distinct species; a physical
// threshold detector, the manuscripts' other route to absence, is not modelled. Checks: tests/check_vacuum.cpp.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <morphe/arithmetic/rational.hpp>
#include <physis/chemistry/doi_peliti.hpp>
#include <physis/chemistry/kinetics.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

using morphe::arithmetic::Rational;

// min over reactions r of a_r(n + e_i) − a_r(n): non-negative on every network, which is the obstruction.
inline double smallest_increment(const physis::chemistry::Network& net, const physis::chemistry::State& n, std::size_t i, long long volume = 1) {
  physis::chemistry::State m = n;
  m[i] += 1;
  double least = std::numeric_limits<double>::infinity();
  for (std::size_t r = 0; r < net.reactions.size(); r++)
    least = std::min(least, physis::chemistry::propensity<double>(net, r, m, volume) - physis::chemistry::propensity<double>(net, r, n, volume));
  return least;
}

namespace vacuum_detail {
inline Rational power(const Rational& x, unsigned k) {
  Rational p(1);
  for (unsigned q = 0; q < k; q++) p = p * x;
  return p;
}
// (1 + γ c)^(−m) with c = N/Ω.
inline Rational miss(const Rational& gamma, unsigned m, long long copies, long long volume) {
  return Rational(1) / power(Rational(1) + gamma * Rational(copies) / Rational(volume), m);
}
}  // namespace vacuum_detail

// The clocked zero test: species X, C_0 … C_m, R.
struct ClockedZeroTest {
  unsigned stages = 2;      // m
  Rational gamma = 50;      // k_f / k_s
  double slow_rate = 1;     // k_s, s⁻¹ (the unit of time of the network)

  physis::chemistry::Network network() const {
    if (stages < 1) throw std::invalid_argument("ClockedZeroTest: at least one stage");
    physis::chemistry::Network net;
    net.species.push_back("X");
    for (unsigned j = 0; j <= stages; j++) net.species.push_back("C" + std::to_string(j));
    net.species.push_back("R");
    for (unsigned j = 0; j < stages; j++) {
      const std::string c = "C" + std::to_string(j), next = "C" + std::to_string(j + 1);
      net.add("tick " + std::to_string(j), {{c, 1}}, {{next, 1}}, Rational(1));
      net.add("reset " + std::to_string(j), {{"X", 1}, {c, 1}}, {{"X", 1}, {"R", 1}}, gamma);
    }
    return net;
  }
  physis::chemistry::State start(long long copies) const {
    physis::chemistry::State n(stages + 3, 0);
    n[0] = copies, n[1] = 1;
    return n;
  }
  // ε(N, Ω) = (1 + γN/Ω)^(−m), in closed form.
  Rational false_zero(long long copies, long long volume = 1) const { return vacuum_detail::miss(gamma, stages, copies, volume); }
  // The same from the exact law of absorption of the chain.
  Rational exact_false_zero(long long copies, long long volume = 1) const {
    const auto net = network();
    const auto law = physis::chemistry::absorption<Rational>(net, start(copies), volume);
    Rational p(0);
    for (const auto& [n, q] : law)
      if (n[stages + 1] == 1) p = p + q;
    return p;
  }
  // P(T_m ≤ t) for X absent: the Erlang(m, k_s) distribution.
  double completion_by(double t) const {
    const double x = slow_rate * t;
    double term = 1, sum = 1;
    for (unsigned k = 1; k < stages; k++) term *= x / k, sum += term;
    return 1 - std::exp(-x) * sum;
  }
  // The time by which the clock has completed with probability 1 − δ (X absent), by bisection on the Erlang law.
  double decision_time(double delta) const {
    double lo = 0, hi = 1;
    while (completion_by(hi) < 1 - delta) hi *= 2;
    for (int k = 0; k < 200; k++) {
      const double mid = 0.5 * (lo + hi);
      (completion_by(mid) < 1 - delta ? lo : hi) = mid;
    }
    return 0.5 * (lo + hi);
  }
  // The Chernoff bound on it: (m + L + √(2mL + L²)) / k_s, L = ln(1/δ).
  double chernoff_time(double delta) const {
    const double L = std::log(1 / delta), m = stages;
    return (m + L + std::sqrt(2 * m * L + L * L)) / slow_rate;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "clocked zero test on a stochastic reaction network";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"copies of X", "1"}, {"volume", "reference volumes"}};
    d.outputs = {{"clock completed (reported absent) or R made (reported present)", "1"}};
    d.time_scale = 1 / slow_rate;
    d.materials.materials = {{"any species realising the clock and the reset", "abstract reaction network"}};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "mass-action Markov chain (Gillespie 1977); clocked zero test after Soloveichik, Cook, Winfree and Bruck (2008)";
    d.limits = {"ideal reactions without leaks", "one-sided error: false zero only", "error set by concentration and rate ratio, not by copies alone"};
    return d;
  }
};

// The program "while X > 0: X ← X − 1, Y ← Y + 2": species X, Y, P_0 … P_m.
struct ClockedDoubler {
  unsigned stages = 2;
  Rational gamma = 50;
  double slow_rate = 1;

  physis::chemistry::Network network() const {
    if (stages < 1) throw std::invalid_argument("ClockedDoubler: at least one stage");
    physis::chemistry::Network net;
    net.species = {"X", "Y"};
    for (unsigned j = 0; j <= stages; j++) net.species.push_back("P" + std::to_string(j));
    for (unsigned j = 0; j < stages; j++) {
      const std::string p = "P" + std::to_string(j), next = "P" + std::to_string(j + 1);
      net.add("decrement " + std::to_string(j), {{p, 1}, {"X", 1}}, {{"P0", 1}, {"Y", 2}}, gamma);
      net.add("tick " + std::to_string(j), {{p, 1}}, {{next, 1}}, Rational(1));
    }
    return net;
  }
  physis::chemistry::State start(long long copies) const {
    physis::chemistry::State n(stages + 3, 0);
    n[0] = copies, n[2] = 1;
    return n;
  }
  // P(halt with k copies of X left), in closed form.
  Rational halt_with(long long copies, long long left, long long volume = 1) const {
    if (left < 0 || left > copies) return Rational(0);
    Rational p = vacuum_detail::miss(gamma, stages, left, volume);
    for (long long n = left + 1; n <= copies; n++) p = p * (Rational(1) - vacuum_detail::miss(gamma, stages, n, volume));
    return p;
  }
  Rational correct(long long copies, long long volume = 1) const { return halt_with(copies, 0, volume); }
  // The exact law of the copies of X left at the halt, from the chain.
  std::map<long long, Rational> exact_law(long long copies, long long volume = 1) const {
    std::map<long long, Rational> out;
    for (const auto& [n, q] : physis::chemistry::absorption<Rational>(network(), start(copies), volume)) out[n[0]] = out[n[0]] + q;
    return out;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d = ClockedZeroTest{stages, gamma, slow_rate}.describe();
    d.substrate = "register machine with a clocked zero test (Y = 2X)";
    d.outputs = {{"copies of Y at the halt", "1"}};
    return d;
  }
};

// S_M = Σ_{k=0..M} (−1)^k (a†)^k a^k / k! on the box {0, …, cap} of one species.
inline calx::linalg::Matrix vacuum_series(std::size_t cap, unsigned order) {
  const physis::chemistry::Fock F{1, cap};
  const auto a = physis::chemistry::annihilation(F, 0), ad = physis::chemistry::creation(F, 0);
  calx::linalg::Matrix S(F.size());
  double factorial = 1;
  for (unsigned k = 0; k <= order; k++) {
    if (k > 0) factorial *= k;
    const auto term = physis::chemistry::power(ad, k) * physis::chemistry::power(a, k);
    const double sign = (k % 2 ? -1.0 : 1.0) / factorial;
    for (std::size_t i = 0; i < F.size(); i++)
      for (std::size_t j = 0; j < F.size(); j++) S(i, j) += sign * term(i, j);
  }
  return S;
}

// s_M(n) = Σ_{k=0..min(M,n)} (−1)^k C(n, k), the eigenvalue of S_M on |n⟩.
inline double vacuum_series_value(long long n, unsigned order) {
  double sum = 0, c = 1;
  for (long long k = 0; k <= std::min<long long>(order, n); k++) {
    sum += (k % 2 ? -c : c);
    c = c * static_cast<double>(n - k) / static_cast<double>(k + 1);
  }
  return sum;
}

}  // namespace physical_computing::chemical

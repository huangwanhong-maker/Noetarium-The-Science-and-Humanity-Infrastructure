// Self-assembly whose product remembers the order of addition (engine CC4, part 2, of the chemistry manuscripts:
// one stoichiometry A₂B₂, two products, a cyclic catalyst R or a linear trap L, chosen by the history of mixing).
//
// The network (the engine's). Two monomers A and B; a fast heterodimerisation and two slower homodimerisations, then
// two closures that conserve the stoichiometry A₂B₂:
//
//   A + B → AB (k_ab = 6),  2A → A₂ (k_aa = 1.5),  2B → B₂ (k_bb = 1.5),  2AB → R (k_rc = 3),  A₂ + B₂ → L (k_li = 3),
//
// by mass action with the rate of 2A → A₂ written k_aa[A]² (so d[A]/dt carries −2k_aa[A]²). Protocol H1 mixes
// A = B = 1 at t = 0; protocol H2 starts A = 1 alone, waits a delay τ (3 in the engine) and then adds B = 1. Both
// run 40 time units after the last addition. The engine's readout is the catalytic selectivity f = R/(R + L) at
// that time, and its claim is f(H1) > 0.65 and f(H2) < 0.10.
//
// Closed forms. With A alone, [A](t) = 1/(1 + 2k_aa t) and [A₂] = (1 − [A])/2. With A = B at the start and
// k_aa = k_bb the two monomers stay equal, [A](t) = 1/(1 + (k_ab + 2k_aa)t), and a monomer consumed goes to AB with
// probability p = k_ab/(k_ab + 2k_aa) whatever its time; every AB ends in R and every A₂, with its B₂, in L. Hence
// R(∞) = p/2, L(∞) = (1 − p)/2 and f(∞) = p = 2/3 for the engine's constants, independently of k_rc and k_li: the
// simultaneous protocol's selectivity is a branching ratio. The approach is O(1/t), the trap's second-order closure
// lagging the ring's, so f(40) = 0.676 lies above its limit. In every protocol R(∞) + L(∞) = 1/2 (both monomers
// are conserved, A = B in total, and every intermediate closes).
//
// The limit of the history curve (derived here). The monomers form a closed subsystem, and with k_aa = k_bb = k and
// r = k_ab/2k their ratio u = A/B obeys B du/dB = (r − 1)u(1 − u)/(ru + 1), separable: for r > 1 the minority
// monomer is depleted (u → 0 as B → 0) and B = C u^{1/(r−1)}(1 − u)^{−(r+1)/(r−1)}. The heterodimer formed obeys
// dX/dB = −ru/(ru + 1), so X = (r/(r − 1)) C ∫₀^{u₀} u^{1/(r−1)}(1 − u)^{−2r/(r−1)} du. Every AB closes into R and
// the A₂ and B₂ formed are equal, so R(∞) = X/2, L(∞) = (1 − X)/2 and f(∞) = X. After a delay τ, u₀ = 1/(1 + 2kτ)
// and B₀ = 1. For the engine's r = 2 the integral is elementary and f(∞) = u₀(3 − u₀)/3: 2/3 at u₀ = 1, 0.0967 for
// the engine's τ = 3. history_limit() evaluates the integral by Simpson's rule in v = √u for any r > 1.
//
// Integration. Classical Runge–Kutta in logarithmic time, s = ln(1 + t − t₀) from each addition t₀: second-order
// kinetics relax as 1/t, so equal steps in s are uniform in accuracy from the first instant to t = 10⁶. Being
// linear, the conservation of A and of B holds to rounding at every step.
//
// Small numbers. With N molecules of each monomer in a volume Ω = N (concentration 1), the reactions are
// physis::chemistry's Markov chain (Gillespie's propensities: k_ab n_A n_B/Ω for the heterodimer,
// k_aa n_A(n_A − 1)/Ω for 2A → A₂). Every reaction lowers the number of molecules, so the reachable states admit no
// cycle and absorption() gives the law of the end state exactly. The first event already shows the bias of small
// numbers: the heterodimer is chosen with probability 6N/(6N + 3(N − 1)), 4/5 at N = 2, falling to p = 2/3 as N
// grows. With a delay the A-only phase is a pure-death chain on n_A, solved by calx's exponential, and absorption
// is taken from each state it leaves.
//
// State: concentrations of A, B, AB, A₂, B₂, R, L (or their numbers in the chain). Noise: none in the rate equations;
// intrinsic noise only in the exact chain. Limits: the engine's constants, not a measured system; well mixed; an
// addition instantaneous; no reverse reactions (the trap is kinetic and permanent). Checks: tests/check_assembly_history.cpp.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/expm.hpp>
#include <morphe/arithmetic/rational.hpp>
#include <physis/chemistry/kinetics.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::molecular {

struct HistoryAssembly {
  enum Index : std::size_t { A, B, AB, A2, B2, ring, linear, count };
  using State = std::array<double, count>;

  double k_ab = 6, k_aa = 1.5, k_bb = 1.5, k_rc = 3, k_li = 3;

  State rhs(const State& y) const {
    const double r_ab = k_ab * y[A] * y[B], r_aa = k_aa * y[A] * y[A], r_bb = k_bb * y[B] * y[B];
    const double r_rc = k_rc * y[AB] * y[AB], r_li = k_li * y[A2] * y[B2];
    return {-r_ab - 2 * r_aa, -r_ab - 2 * r_bb, r_ab - 2 * r_rc, r_aa - r_li, r_bb - r_li, r_rc, r_li};
  }

  // Advances y by a duration after an addition, by RK4 in s = ln(1 + t − t₀) with the given number of steps.
  State advance(State y, double duration, std::size_t steps) const {
    if (duration <= 0) return y;
    const double S = std::log1p(duration), ds = S / static_cast<double>(steps);
    const auto f = [&](double s, const State& x) {
      State d = rhs(x);
      const double scale = std::exp(s);  // dt/ds = 1 + t − t₀
      for (double& v : d) v *= scale;
      return d;
    };
    const auto axpy = [](const State& x, double h, const State& d) {
      State z = x;
      for (std::size_t i = 0; i < count; i++) z[i] += h * d[i];
      return z;
    };
    for (std::size_t k = 0; k < steps; k++) {
      const double s = ds * static_cast<double>(k);
      const State k1 = f(s, y), k2 = f(s + ds / 2, axpy(y, ds / 2, k1)), k3 = f(s + ds / 2, axpy(y, ds / 2, k2)),
                  k4 = f(s + ds, axpy(y, ds, k3));
      for (std::size_t i = 0; i < count; i++) y[i] += ds / 6 * (k1[i] + 2 * k2[i] + 2 * k3[i] + k4[i]);
    }
    return y;
  }

  struct Outcome {
    State end{};
    double selectivity() const { return end[ring] / (end[ring] + end[linear]); }
  };
  // A = 1 at t = 0; B = 1 added after the delay (at once when the delay is 0); run for `run` after the addition.
  Outcome protocol(double delay, double run = 40, std::size_t steps = 20000) const {
    State y{};
    y[A] = 1;
    if (delay > 0) y = advance(y, delay, steps);
    y[B] += 1;
    return {advance(y, run, steps)};
  }
  // Totals of A and of B in every species (both 1 in every protocol).
  static double total_a(const State& y) { return y[A] + y[AB] + 2 * y[A2] + 2 * y[ring] + 2 * y[linear]; }
  static double total_b(const State& y) { return y[B] + y[AB] + 2 * y[B2] + 2 * y[ring] + 2 * y[linear]; }

  // Closed forms: A alone; A = B at the start with k_aa = k_bb; the limit of the simultaneous protocol's selectivity.
  double alone(double t) const { return 1 / (1 + 2 * k_aa * t); }
  double symmetric(double t) const { return 1 / (1 + (k_ab + 2 * k_aa) * t); }
  double branching() const { return k_ab / (k_ab + 2 * k_aa); }
  // f(∞) after a delay τ > 0 (k_aa = k_bb, k_ab > 2k_aa), by Simpson's rule on the reduction above.
  double history_limit(double delay, std::size_t intervals = 4000) const {
    if (k_aa != k_bb || k_ab <= 2 * k_aa || delay <= 0)
      throw std::invalid_argument("HistoryAssembly::history_limit: needs k_aa = k_bb, k_ab > 2 k_aa and a positive delay");
    const double r = k_ab / (2 * k_aa), u0 = 1 / (1 + 2 * k_aa * delay), e = 1 / (r - 1);
    const double C = std::pow(std::pow(1 - u0, r + 1) / u0, e);
    // u = v² removes the root of u^{1/(r−1)} at the origin when r > 2.
    const auto g = [&](double v) { return 2 * v * std::pow(v * v, e) * std::pow(1 - v * v, -2 * r * e); };
    const std::size_t n = intervals + intervals % 2;
    const double top = std::sqrt(u0), h = top / static_cast<double>(n);
    double sum = g(0) + g(top);
    for (std::size_t i = 1; i < n; i++) sum += (i % 2 ? 4 : 2) * g(h * static_cast<double>(i));
    return r * e * C * sum * h / 3;
  }

  // The network with exact rates (each constant read to three decimals).
  physis::chemistry::Network network() const {
    using morphe::arithmetic::Integer;
    using morphe::arithmetic::Rational;
    const auto q = [](double x) { return Rational(Integer(std::llround(x * 1000)), Integer(1000)); };
    physis::chemistry::Network net;
    net.species = {"A", "B", "AB", "A2", "B2", "R", "L"};
    net.add("hetero", {{"A", 1}, {"B", 1}}, {{"AB", 1}}, q(k_ab));
    net.add("homo A", {{"A", 2}}, {{"A2", 1}}, q(k_aa));
    net.add("homo B", {{"B", 2}}, {{"B2", 1}}, q(k_bb));
    net.add("ring", {{"AB", 2}}, {{"R", 1}}, q(k_rc));
    net.add("linear", {{"A2", 1}, {"B2", 1}}, {{"L", 1}}, q(k_li));
    return net;
  }

  struct Counts {
    double ring = 0, linear = 0;  // expected numbers at absorption
    double selectivity() const { return ring / (ring + linear); }
  };
  // N of each monomer in a volume N; B added after the delay (0: together). The law of the end state, exactly.
  Counts exact(long long N, double delay = 0) const {
    if (N < 1) throw std::invalid_argument("HistoryAssembly::exact: N must be positive");
    const auto net = network();
    // The A-only phase: n_A = N − 2j, j = 0..N/2, pure death at k_aa n(n − 1)/N.
    const std::size_t m = static_cast<std::size_t>(N / 2) + 1;
    std::vector<double> law(m, 0.0);
    law[0] = 1;
    if (delay > 0) {
      calx::linalg::Matrix Q(m);
      for (std::size_t j = 0; j + 1 < m; j++) {
        const double n = static_cast<double>(N - 2 * static_cast<long long>(j));
        const double rate = k_aa * n * (n - 1) / static_cast<double>(N);
        Q(j, j) = -rate, Q(j, j + 1) = rate;
      }
      const calx::linalg::Matrix P = calx::linalg::expm(delay * Q);
      for (std::size_t j = 0; j < m; j++) law[j] = P(0, j);
    }
    Counts c;
    for (std::size_t j = 0; j < m; j++) {
      if (law[j] == 0) continue;
      const long long a = N - 2 * static_cast<long long>(j);
      const physis::chemistry::State start{a, N, 0, static_cast<long long>(j), 0, 0, 0};
      for (const auto& [end, p] : physis::chemistry::absorption<double>(net, start, N)) {
        c.ring += law[j] * p * static_cast<double>(end[ring]);
        c.linear += law[j] * p * static_cast<double>(end[linear]);
      }
    }
    return c;
  }
  // The probability that two of each monomer close into the ring, exactly in rationals.
  morphe::arithmetic::Rational ring_probability_two() const {
    morphe::arithmetic::Rational p(0);
    for (const auto& [end, q] : physis::chemistry::absorption(network(), {2, 2, 0, 0, 0, 0, 0}, 2))
      if (end[ring] == 1) p = p + q;
    return p;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "molecular", d.substrate = "self-assembly of A2B2 whose product records the order of addition";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"delay between the additions of A and B", "s"}};
    d.outputs = {{"catalytic selectivity R/(R + L)", "1"}};
    d.time_scale = 40;
    d.materials.materials = {{"two monomers that hetero- and homodimerise", "the network"}};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "mass-action rate equations (the engine's constants), RK4 in logarithmic time; the exact absorbing chain";
    d.limits = {"the engine's constants, not a measured system", "well mixed, additions instantaneous, no reverse reactions"};
    return d;
  }
};

}  // namespace physical_computing::molecular

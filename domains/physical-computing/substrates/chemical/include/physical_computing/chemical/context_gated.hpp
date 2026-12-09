// One enzyme, three gates: the same molecule computes OR, AND or XOR of two ligand inputs according to its solution
// context, and the error of the gate when the activity is read from finitely many copies (class C4 of the chemistry
// manuscripts, context-gated polymorphic semantics; engine CC6, part C4).
//
// The substrate is an allosteric enzyme with a block of n activating sites and a block of m inhibitory sites for one
// ligand S, each block binding concertedly (all or none, the limit of strong cooperativity; Hill 1910; Monod, Wyman
// and Changeux 1965 for concerted transitions). Its binding polynomial is Z = (1 + (S/K_a)ⁿ)(1 + (S/K_i)^m), and the
// enzyme is active when the activating block is full and the inhibitory block empty, so the active fraction is
//
//   p(S) = [(S/K_a)ⁿ / Z] = Sⁿ/(K_aⁿ + Sⁿ) · K_i^m/(K_i^m + S^m),
//
// the engine's rate law, here derived as an occupation probability. Two inputs u₁, u₂ ∈ {0, 1} add ligand,
// S = u₁ + u₂, and the output is 1 when p > ½. The context (pH, ionic strength) shifts K_a and K_i: the engine's
// three contexts are declared here as they are, (K_a, K_i) = (0.5, 10) for OR, (1.45, 10) for AND and (0.5, 1.45)
// for XOR, in units of one input's ligand. XOR needs substrate inhibition (p falls at S = 2), as no monotone p can
// give it. *Caveat.* The engine labels the contexts pH 6.0, 7.2 and 8.4, which makes K_a rise and fall again with
// pH: one ionisable group (K_a ∝ 1 + 10^{pH − pK}) cannot do that, two with opposite effects (a bell, after Michaelis
// and Davidsohn) can; the simulator keeps the contexts as declared pairs and models no pH linkage.
//
// Finite copies. With N enzymes binding and releasing ligand fast and independently, the number active at a reading
// is Binomial(N, p) (the stationary law of N independent two-state chains), and the gate reads 1 when more than N/2
// are active. Its error is the binomial tail on the wrong side of N/2, bounded by Chernoff's exp(−N D(½ ‖ p)),
// D the binary relative entropy; minimum_copies() gives the N that holds the error below a target.
//
// State: the inputs, the ligand S (in units of one input's dose), the number active. Noise: the binomial count only.
// Limits: binding at equilibrium (fast against the reading); concerted blocks; the context's effect declared, not
// derived; the readout of activity (a product's rate) taken as the count active. Checks: tests/check_context_gated.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

struct GatedEnzyme {
  unsigned activating = 4, inhibitory = 6;  // n, m

  struct Context {
    std::string name;
    double K_a = 1, K_i = 1;
  };
  static std::vector<Context> contexts() { return {{"OR", 0.5, 10.0}, {"AND", 1.45, 10.0}, {"XOR", 0.5, 1.45}}; }

  // The binding polynomial's terms: (activating block empty or full) × (inhibitory block empty or full).
  double active_fraction(double S, const Context& c) const {
    const double a = std::pow(S / c.K_a, activating), i = std::pow(S / c.K_i, inhibitory);
    const double Z = (1 + a) * (1 + i);
    return a / Z;  // the state "activating full, inhibitory empty" has weight a · 1
  }
  bool output(int u1, int u2, const Context& c) const { return active_fraction(u1 + u2, c) > 0.5; }

  // P(gate wrong) with N copies: the binomial tail on the wrong side of N/2 (ties read as 0).
  static double error(double p, unsigned N) {
    const bool want = p > 0.5;
    double tail = 0;
    for (unsigned k = 0; k <= N; k++) {
      const bool reads = 2.0 * k > N;
      if (reads == want) continue;
      tail += std::exp(std::lgamma(N + 1.0) - std::lgamma(k + 1.0) - std::lgamma(N - k + 1.0) + (k ? k * std::log(p) : 0.0) +
                       (N - k ? (N - k) * std::log1p(-p) : 0.0));
    }
    return tail;
  }
  // Chernoff's bound exp(−N D(½ ‖ p)).
  static double chernoff(double p, unsigned N) {
    const double D = 0.5 * std::log(0.5 / p) + 0.5 * std::log(0.5 / (1 - p));
    return std::exp(-static_cast<double>(N) * D);
  }
  // The least N for which every input of the context is read with error below `target`.
  unsigned minimum_copies(const Context& c, double target, unsigned limit = 100000) const {
    for (unsigned N = 1; N <= limit; N++) {
      bool ok = true;
      for (int s = 0; s <= 2 && ok; s++) {
        const double p = active_fraction(s, c);
        if (p == 0 || p == 1) continue;
        ok = error(p, N) < target;
      }
      if (ok) return N;
    }
    throw std::runtime_error("GatedEnzyme::minimum_copies: beyond the limit");
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "context-gated allosteric enzyme (OR, AND, XOR by context)";
    d.accepts = {tasks::Kind::function};
    d.inputs = {{"ligand dose u1", "1"}, {"ligand dose u2", "1"}, {"context (K_a, K_i)", "doses"}};
    d.outputs = {{"activity above half", "1"}};
    d.materials.materials = {{"an allosteric enzyme with activating and inhibitory sites", "the gate"}, {"buffer salts", "the context"}};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.materials.end_of_life = computer::EndOfLife::biodegradable;
    d.model = "concerted binding blocks (Hill 1910; Monod, Wyman and Changeux 1965); binomial readout of N copies with Chernoff's bound";
    d.limits = {"equilibrium binding", "concerted blocks", "context declared, no pH linkage modelled"};
    return d;
  }
};

}  // namespace physical_computing::chemical

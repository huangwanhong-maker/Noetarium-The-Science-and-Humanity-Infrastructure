// A fast chemical oscillator and a slow library of molecules that write each other: a latch whose bit is whether the
// oscillator runs (class C1 of the chemistry manuscripts, the co-evolution of syntax and physical dynamics on two
// time scales; engine CC6, part C1).
//
// The fast part is the Brusselator (Prigogine and Lefever 1968): A → X, B + X → Y + D, 2X + Y → 3X, X → E, with the
// pools A and B held fixed, scaled to
//
//   x' = a − (b + 1) x + x² y,   y' = b x − x² y,
//
// whose steady state (a, b/a) loses stability at the Hopf point b = 1 + a² (the Jacobian's trace b − 1 − a² vanishes
// with determinant a² > 0) to a limit cycle. Two identities hold on every periodic orbit, from x' + y' = a − x and
// from y' = bx − x²y: the cycle averages ⟨x⟩ = a and ⟨x²y⟩ = ab, the values at the steady state. So neither the mean
// of X nor the flux through the autocatalytic step tells whether the oscillator runs; the mean of x², which a
// bimolecular step 2X → X₂ samples, does: ⟨x²⟩ = a² + var(x).
//
// The slow part is a dynamic combinatorial library (Corbett et al. 2006, *Chem. Rev.*) of two macrocycles M₁ and
// M₂ exchanging building blocks, s the fraction held as M₁. M₁ catalyses B + X → Y + D, raising the effective b:
// b(s) = b₀ + κ s, with b₀ < 1 + a² < b₀ + κ, so that the oscillator rests when M₂ dominates and runs when M₁ does.
// The library's composition is selected by the dimer X₂ that templates M₁, by a replicator law (declared, the
// least model of competing templated replicators):
//
//   s' = ε α s(1 − s) (x² − θ),
//
// with ε ≪ 1 the ratio of time scales and θ a threshold above a² (a² at rest). Averaged over the fast cycle
// (Tikhonov's and the averaging theorem's regime: the fast motion relaxes to its frozen attractor),
// s' = ε α s(1 − s)(⟨x²⟩(b(s)) − θ): negative at s near 0 (the oscillator rests, ⟨x²⟩ = a² < θ), positive at s near 1
// when the cycle's variance exceeds θ − a², so both ends are stable and the library is a one-bit memory written by
// the oscillator, which in turn it switches. An input u added to b (light or a feed of B) for long enough writes
// 1; an input that holds the oscillator at rest writes 0, the bit persisting after the input ends.
//
// State (x, y, s), dimensionless; parameters a, b₀, κ, ε, α, θ. Noise: none. Integrator: classical Runge–Kutta
// (physis::dynamics::rk4_step) at a declared step; cycle averages over whole periods between upward crossings of
// x = a, located by linear interpolation. Limits: the slow law is a declared replicator law, not a mechanism of
// exchange; the pools A and B are held fixed (an open reactor); the oscillator is the Brusselator, a model and not a
// recipe. Checks: tests/check_coevolution.cpp.
#pragma once

#include <cmath>
#include <cstddef>
#include <functional>
#include <stdexcept>
#include <vector>

#include <physis/dynamics/flows.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::chemical {

class Coevolution {
 public:
  double a = 1, b0 = 1.6, kappa = 0.8;           // the Brusselator, b(s) = b₀ + κ s
  double epsilon = 0.01, alpha = 5, threshold = 1.15;  // the slow law, θ
  double step = 0.01;

  double hopf_b() const { return 1 + a * a; }
  double b_of(double s) const { return b0 + kappa * s; }

  // z = (x, y, s); the input adds to b.
  void rate(const physis::dynamics::State& z, double input, physis::dynamics::State& dz) const {
    const double x = z[0], y = z[1], s = z[2], b = b_of(s) + input;
    dz[0] = a - (b + 1) * x + x * x * y;
    dz[1] = b * x - x * x * y;
    dz[2] = epsilon * alpha * s * (1 - s) * (x * x - threshold);
  }
  // Runs from z for `duration` with the input u(t), observing (t, z) after every step.
  void run(physis::dynamics::State& z, double duration, const std::function<double(double)>& input,
           const std::function<void(double, const physis::dynamics::State&)>& observe = {}) const {
    const auto f = [&](double t, const physis::dynamics::State& w, physis::dynamics::State& dw) { rate(w, input ? input(t) : 0.0, dw); };
    double t = 0;
    const auto steps = static_cast<std::size_t>(std::llround(duration / step));
    for (std::size_t k = 0; k < steps; k++) {
      physis::dynamics::rk4_step(f, t, z, step);
      t += step;
      if (observe) observe(t, z);
    }
  }

  // The fast oscillator with b frozen: its attractor's averages, over `periods` whole periods.
  struct CycleAverage {
    bool oscillating = false;
    double period = 0, mean_x = 0, mean_x2 = 0, mean_x2y = 0;
    double x = 0, y = 0;  // a point on the attractor
  };
  CycleAverage frozen(double b, double transient = 300, int periods = 20) const {
    CycleAverage c;
    if (b <= hopf_b()) {
      c.mean_x = a, c.mean_x2 = a * a, c.mean_x2y = a * b, c.x = a, c.y = b / a;
      return c;
    }
    const auto f = [&](double, const physis::dynamics::State& w, physis::dynamics::State& dw) {
      dw[0] = a - (b + 1) * w[0] + w[0] * w[0] * w[1];
      dw[1] = b * w[0] - w[0] * w[0] * w[1];
    };
    physis::dynamics::State w{a + 0.1, b / a};
    physis::dynamics::integrate(f, 0.0, transient, w, step);
    // Whole periods between upward crossings of x = a; the integrals by the trapezoid rule, the partial steps at
    // the crossings by linear interpolation.
    int crossings = 0;
    double t = 0, t_first = 0, t_last = 0, ix = 0, ix2 = 0, ix2y = 0;
    physis::dynamics::State prev = w;
    while (crossings <= periods) {
      physis::dynamics::rk4_step(f, t, w, step);
      t += step;
      const bool up = prev[0] < a && w[0] >= a;
      const double frac = up ? (a - prev[0]) / (w[0] - prev[0]) : 1.0;  // the share of the step before the crossing
      auto add = [&](double from, double to) {  // the trapezoid over the part [from, to] of the step
        const double xa = prev[0] + from * (w[0] - prev[0]), xb = prev[0] + to * (w[0] - prev[0]);
        const double ya = prev[1] + from * (w[1] - prev[1]), yb = prev[1] + to * (w[1] - prev[1]);
        const double dt = (to - from) * step;
        ix += 0.5 * dt * (xa + xb), ix2 += 0.5 * dt * (xa * xa + xb * xb), ix2y += 0.5 * dt * (xa * xa * ya + xb * xb * yb);
      };
      if (crossings > 0) add(0, up ? frac : 1.0);
      if (up) {
        if (crossings == 0) t_first = t - (1 - frac) * step;
        t_last = t - (1 - frac) * step;
        crossings++;
        if (crossings <= periods) add(frac, 1.0);
      }
      prev = w;
    }
    const double T = t_last - t_first;
    c.oscillating = true;
    c.period = T / periods;
    c.mean_x = ix / T, c.mean_x2 = ix2 / T, c.mean_x2y = ix2y / T;
    c.x = w[0], c.y = w[1];
    return c;
  }
  // The averaged slow drift ε α s(1 − s)(⟨x²⟩(b(s)) − θ) from a frozen average.
  double averaged_drift(double s, double mean_x2) const { return epsilon * alpha * s * (1 - s) * (mean_x2 - threshold); }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "chemical", d.substrate = "oscillator and dynamic library latch (two time scales)";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"addition to b (feed of B, or light)", "1"}};
    d.outputs = {{"fraction s of the library as M1 (the bit)", "1"}, {"activator x (oscillating or not)", "1"}};
    d.time_scale = 1 / (epsilon * alpha);
    d.materials.materials = {{"the oscillator's reagents (a Brusselator-type autocatalytic network)", "fast dynamics"},
                             {"dynamic covalent building blocks (disulfide or imine macrocycles)", "the slow library"}};
    d.materials.reuse = computer::Reuse::consumed_per_run;
    d.materials.end_of_life = computer::EndOfLife::unknown;
    d.model = "the Brusselator (Prigogine and Lefever 1968) with b set by a slow library under a declared replicator law; averaging over the cycle";
    d.limits = {"the slow law is declared, not a mechanism of exchange", "pools A and B fixed", "the Brusselator is a model, not a recipe"};
    return d;
  }
};

}  // namespace physical_computing::chemical

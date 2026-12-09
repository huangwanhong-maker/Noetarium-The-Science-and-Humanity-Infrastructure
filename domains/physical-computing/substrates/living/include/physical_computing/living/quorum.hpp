// Quorum sensing: a population that decides together, and averages its noise by diffusion
// (substrates/living/_additions-cellular.md).
//
// Three things, all of the monograph's ch48:
//
//   QuorumField   the homogeneous autoinducer state y = c/K_Q of eq. (ch48_quorum_scalar_pde), whose
//                 stationary states solve y = Λ(ε₀ + yⁿ/(1 + yⁿ)) for the control parameter
//                 Λ = ρ q_max/(γ_eff K_Q). The collective ON state appears at a saddle-node when
//                 Λ > Λ_crit(n) = n/(n−1)^{(n−1)/n} (Theorem thm:ch48_quorum_bifurcation, part 1), and the
//                 hysteresis survives a basal leak only while ε₀ < ε_cusp(n) = (n−1)²/(4n).
//   the Yukawa kernels of part 2 and the effective number of cells N_eff of part 3 (4ρℓ, 4πρℓ², 8πρℓ³ in one,
//                 two and three dimensions), by which a film averages the bursting of bursting.hpp.
//   Consensus     the approximate-majority consortium of eqs. (ch48_am_ode_a) to (ch48_am_ode_u): three
//                 states, two autoinducers, and ln(x_A/x_B) rising at exactly the majority's margin, so that
//                 the population reaches unanimity in logarithmic time with an error that falls exponentially
//                 in N_eff (Theorem thm:ch48_am_consensus).
//
// Remark. Λ_crit(n) is not the toggle's α̃_crit(n): the two fixed-point equations differ (y = Λ yⁿ/(1+yⁿ)
// against u = α̃/(1+vⁿ)), and the thresholds are n (n−1)^{−(n−1)/n} and n (n−1)^{−(n+1)/n}. They agree only
// at n = 2. ch46 prints the first for the toggle; the checks of toggle_switch.hpp and of this file hold both.
//
// Limits (declared): the field is homogeneous, so the kernels describe the averaging of fluctuations about a
// uniform state and not a front or a colony's edge; one autoinducer per state, no cross-talk; no advection
// (ch48's Péclet washout of Lemma lem:ch48_peclet_washout is not modelled); the consensus is the mean-field
// law, its finite-population error only the bound. Checks: tests/check_quorum.cpp.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <physis/dynamics/flows.hpp>

#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::living {

// The homogeneous quorum switch.
struct QuorumField {
  double lambda = 3;  // Λ = ρ q_max/(γ_eff K_Q)
  double leak = 0;    // ε₀ = q₀/q_max
  double hill = 2;    // n_H

  double production(double y) const {
    const double w = std::pow(std::max(y, 0.0), hill);
    return lambda * (leak + w / (1 + w));
  }
  double residual(double y) const { return production(y) - y; }
  // Every stationary state, in increasing y, by scanning and bisecting.
  std::vector<double> states(std::size_t samples = 8000) const {
    const double top = lambda * (1 + leak) + 1;
    const double step = top / static_cast<double>(samples);
    std::vector<double> out;
    // With no leak y = 0 is a stationary state exactly; the scan then starts one step in, so that the root
    // at the origin is not found twice.
    double a = 0, fa = residual(0);
    if (fa == 0) {
      out.push_back(0);
      a = step, fa = residual(a);
    }
    for (std::size_t i = (out.empty() ? 1 : 2); i <= samples; i++) {
      const double b = step * static_cast<double>(i), fb = residual(b);
      if ((fa < 0) != (fb < 0)) {
        double lo = a, hi = b;
        for (int k = 0; k < 200; k++) {
          const double m = 0.5 * (lo + hi);
          ((residual(m) < 0) == (fb < 0) ? hi : lo) = m;
        }
        out.push_back(0.5 * (lo + hi));
      }
      a = b, fa = fb;
    }
    return out;
  }
  // With no leak the OFF state is y = 0 and the ON states are the roots above it.
  bool switched() const { return states().size() >= (leak > 0 ? 3 : 2); }

  // ch48's threshold and its cusp in the leak.
  static double critical_lambda(double hill) {
    if (!(hill > 1)) throw std::invalid_argument("physical_computing::living::QuorumField::critical_lambda: n > 1");
    return hill * std::pow(hill - 1, -(hill - 1) / hill);
  }
  static double critical_state(double hill) {  // y at the saddle-node, (n−1)^{1/n}
    if (!(hill > 1)) throw std::invalid_argument("physical_computing::living::QuorumField::critical_state: n > 1");
    return std::pow(hill - 1, 1 / hill);
  }
  static double cusp_leak(double hill) {
    if (!(hill > 1)) throw std::invalid_argument("physical_computing::living::QuorumField::cusp_leak: n > 1");
    return (hill - 1) * (hill - 1) / (4 * hill);
  }
  // The cell density at which the switch turns on, ρ_crit = γ_eff K_Q Λ_crit/q_max (cells per unit volume).
  static double critical_density(double decay_rate, double threshold, double secretion, double hill) {
    if (!(secretion > 0)) throw std::invalid_argument("physical_computing::living::QuorumField::critical_density: q_max > 0");
    return decay_rate * threshold * critical_lambda(hill) / secretion;
  }
  // ℓ_Q = √(D/γ_eff), in metres for D in m²/s and γ_eff in 1/s.
  static double screening_length(double diffusivity, double decay_rate) {
    if (!(diffusivity > 0) || !(decay_rate > 0))
      throw std::invalid_argument("physical_computing::living::QuorumField::screening_length: D, γ > 0");
    return std::sqrt(diffusivity / decay_rate);
  }
};

// The screened kernel through which a population averages its own secretion.
struct QuorumAveraging {
  int dimension = 2;
  double length = 1;   // ℓ_Q, in the same units as the density's length
  double density = 1;  // ρ, cells per unit of length^dimension

  // G_Q(r) of ch48's eq. (yukawa_kernel). std::cyl_bessel_k is C++17's special function K_ν.
  double kernel(double r) const {
    if (!(r >= 0)) throw std::invalid_argument("physical_computing::living::QuorumAveraging::kernel: r ≥ 0");
    switch (dimension) {
      case 1: return std::exp(-r / length) / (2 * length);
      case 2: return std::cyl_bessel_k(0.0, r / length) / (2 * std::numbers::pi * length * length);
      case 3: return std::exp(-r / length) / (4 * std::numbers::pi * length * length * r);
      default: throw std::invalid_argument("physical_computing::living::QuorumAveraging::kernel: d in {1, 2, 3}");
    }
  }
  // N_eff of eq. (ch48_quorum_noise_law).
  double effective_cells() const {
    switch (dimension) {
      case 1: return 4 * density * length;
      case 2: return 4 * std::numbers::pi * density * length * length;
      case 3: return 8 * std::numbers::pi * density * length * length * length;
      default: throw std::invalid_argument("physical_computing::living::QuorumAveraging::effective_cells: d in {1, 2, 3}");
    }
  }
  // ∫G dV and ∫G² dV over the whole space, by the midpoint rule out to `reach` screening lengths: the first
  // is 1 for every dimension and the second is 1/(ρ N_eff), which is how N_eff is defined.
  double kernel_integral(bool squared, double reach = 60, std::size_t nodes = 400000) const {
    const double h = reach * length / static_cast<double>(nodes);
    double total = 0;
    for (std::size_t i = 0; i < nodes; i++) {
      const double r = (static_cast<double>(i) + 0.5) * h;
      const double g = kernel(r);
      const double weight = dimension == 1 ? 2.0 : (dimension == 2 ? 2 * std::numbers::pi * r : 4 * std::numbers::pi * r * r);
      total += (squared ? g * g : g) * weight * h;
    }
    return total;
  }
  // The collective noise of eq. (ch48_quorum_noise_law).
  double collective_noise(double single_cell_noise, double shared_noise = 0) const {
    return single_cell_noise / effective_cells() + shared_noise;
  }
};

// The approximate-majority consortium: three states broadcasting two autoinducers.
struct Consensus {
  // x = (x_A, x_B, x_U), the fractions of the population in each state.
  void operator()(double, const physis::dynamics::State& x, physis::dynamics::State& dx) const {
    dx[0] = x[0] * (x[2] - x[1]);
    dx[1] = x[1] * (x[2] - x[0]);
    dx[2] = 2 * x[0] * x[1] - x[2] * (x[0] + x[1]);
  }
  static std::array<double, 3> from_margin(double margin) {
    if (!(margin > -1 && margin < 1)) throw std::invalid_argument("physical_computing::living::Consensus::from_margin: |Δ₀| < 1");
    return {0.5 * (1 + margin), 0.5 * (1 - margin), 0.0};
  }
  // The state after `duration`, by Runge–Kutta (fourth order; the simplex is kept to the integrator's error).
  std::array<double, 3> run(std::array<double, 3> state, double duration, double step = 0.001) const {
    physis::dynamics::State x{state[0], state[1], state[2]};
    physis::dynamics::integrate(*this, 0.0, duration, x, step);
    return {x[0], x[1], x[2]};
  }
  // The time at which the minority falls below ε, by stepping and then bisecting within the step.
  double time_to(double margin, double epsilon, double step = 0.001, double longest = 200) const {
    if (!(epsilon > 0 && epsilon < 0.5)) throw std::invalid_argument("physical_computing::living::Consensus::time_to: 0 < ε < 1/2");
    physis::dynamics::State x{from_margin(margin)[0], from_margin(margin)[1], 0.0};
    const auto minority = [](const physis::dynamics::State& y) { return std::min(y[0], y[1]); };
    double t = 0;
    while (t < longest && minority(x) > epsilon) {
      physis::dynamics::integrate(*this, t, t + step, x, step);
      t += step;
    }
    return t;
  }
  // ch48's bound 4 ln(1/(2Δ₀)) + 2 ln(1/ε) + C₀, with C₀ the caller's slack.
  static double time_bound(double margin, double epsilon, double slack = 0) {
    if (!(margin > 0) || !(epsilon > 0)) throw std::invalid_argument("physical_computing::living::Consensus::time_bound: Δ₀, ε > 0");
    return 4 * std::log(1 / (2 * margin)) + 2 * std::log(1 / epsilon) + slack;
  }
  // The chance of the wrong consensus, eq. (ch48_am_error_bound), and its exponential relaxation.
  static double error_bound(double margin, double effective_cells, double jump_variance = 4.0 / 9) {
    const double z = effective_cells * margin * margin / (3 * jump_variance);
    return 0.5 * std::erfc(std::sqrt(z));
  }
  static double error_bound_exponential(double margin, double effective_cells, double jump_variance = 4.0 / 9) {
    return 0.5 * std::exp(-effective_cells * margin * margin / (3 * jump_variance));
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "living", d.substrate = "a quorum-sensing consortium in a film or a bead";
    d.accepts = {tasks::Kind::function, tasks::Kind::phenomenon};
    d.inputs = {{"each cell's initial vote, through its analyte", "dimensionless, a fraction of the population"}};
    d.outputs = {{"the population's decision", "bit"}, {"the time to unanimity", "1/k_c"}};
    d.materials.materials = {{"plasmid or chromosomal DNA", "the tristable switch and two synthases"},
                             {"growth medium", "carbon, nitrogen and salts"},
                             {"hydrogel", "the bead or film that holds the cells and screens the autoinducer"}};
    d.materials.hazards = {"engineered organism: containment, Tier I or II",
                           "autoinducers leave the cell: a boundary is part of the containment"};
    d.materials.reuse = computer::Reuse::degrades_with_use;
    d.model = "ch48's approximate-majority consortium with the quorum threshold and Yukawa averaging";
    d.limits = {"the field homogeneous", "no advection", "mean-field consensus with a bound on its error"};
    return d;
  }
};

}  // namespace physical_computing::living

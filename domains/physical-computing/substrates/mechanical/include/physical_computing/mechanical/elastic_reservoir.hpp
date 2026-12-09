// The elastic reservoir: a network of damped anharmonic mass–spring nodes driven by a force, whose node
// displacements and velocities are read out linearly (monograph ch. 26, nonlinear elastic wave reservoirs; after
// Hauser, Ijspeert, Füchslin, Pfeifer and Maass 2011 and Nakajima et al. 2013).
//
// The model is the monograph's reduced modal equation (ch. 26, the reservoir ODE and its nonlinear potential):
//
//   M q̈ + Γ q̇ + K q + ∇V_nl(q) = B u(t),   V_nl = Σ_r (β q_r⁴/4 + α q_r³/3 − κ q_r²/2) + ½ Σ_{r<s} χ_rs (q_r − q_s)⁴,
//
// with N nodes of mass m (kg), Γ = 2γM (γ in s⁻¹), K the stiffness of a chain of springs k_c between neighbours
// plus on-site springs k_r spread uniformly about k₀ by a declared fraction (distinct eigenfrequencies, as the
// monograph's separation property asks), χ_rs = χ between neighbours, B a fixed random vector of input gains
// (keyed stream). The input is a sequence u_t held for a sample interval Δt (zero-order hold); the state
// (q, q̇) is integrated by fourth-order Runge–Kutta with a fixed number of substeps and sampled at the end of
// each interval, so that a row of the reservoir's signals is (q₁ … q_N, q̇₁ … q̇_N), 2N signals.
//
// Its linear twin is the same network linearised about q = 0: α = β = χ = 0, the curvature −κ kept. The readouts,
// NRMSE, NARMA and memory capacity are tyche::learning's, beside a tapped delay line on the raw input.
//
// What the checks hold (tests/check_elastic_reservoir.cpp): the integrator against the exact solution of a
// damped oscillator under a held force; Jaeger's bound MC ≤ 2N for the linear twin; the symmetry by which a
// reservoir with an even potential (α = 0) driven by a symmetric input can produce only odd functionals of it
// (so that u²_{t−1} is out of reach of any linear readout, as of the twin's), while α ≠ 0 reaches it; the echo
// state property in the monostable regime and its failure when the nodes are bistable (κ above the on-site
// stiffness); and the monograph's contraction rate μ_el = (2γ√λ₀ − Δλ)/(2√λ₀ + 2γ), which a single linear node
// (Δλ = 0) contradicts once overdamped: its slowest rate is γ − √(γ² − λ₀), below μ_el for γ large.
//
// Limits: lumped nodes (no waveguide between them; the monograph's topological channel is phononic.hpp's); a
// fixed random input vector; no noise; no material damping law beyond Rayleigh's mass-proportional term; no
// transduction of the readout (the "linear mechanical readout" is computed). Wall-plug energy is not claimed: the
// reservoir's passive standby is a property of any unpowered structure.
#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <calx/linalg/dense.hpp>
#include <calx/linalg/eigen.hpp>
#include <calx/linalg/rectangular.hpp>
#include <calx/random/stream.hpp>
#include <physis/dynamics/flows.hpp>
#include <physical_computing/runtime/backend.hpp>

namespace physical_computing::mechanical {

struct ElasticReservoirParameters {
  std::size_t nodes = 20;
  double mass = 1;           // kg
  double damping = 0.3;      // γ, s⁻¹ (Γ = 2γM)
  double onsite = 1;         // k₀, N/m
  double spread = 0.5;       // k_r uniform in k₀(1 ± spread)
  double coupling = 0.3;     // k_c, N/m
  double alpha = 0.5;        // N/m²
  double beta = 1;           // N/m³
  double kappa = 0;          // N/m
  double chi = 0.5;          // N/m³
  double input_gain = 0.3;   // N per unit of input (B uniform in ±input_gain)
  double interval = 1.5;     // Δt, s
  std::size_t substeps = 30;
  std::uint64_t seed = 26;
};

class ElasticReservoir {
 public:
  explicit ElasticReservoir(ElasticReservoirParameters p) : p_(p), k_(p.nodes), b_(p.nodes) {
    if (p.nodes < 1 || !(p.mass > 0) || !(p.damping >= 0) || p.substeps < 1) throw std::invalid_argument("ElasticReservoir: parameters");
    calx::random::Stream rng(p.seed, 26, 2, 0);
    for (std::size_t r = 0; r < p.nodes; r++) k_[r] = p.onsite * (1 + p.spread * rng.uniform(-1, 1));
    for (std::size_t r = 0; r < p.nodes; r++) b_[r] = p.input_gain * rng.uniform(-1, 1);
  }

  const ElasticReservoirParameters& parameters() const { return p_; }
  std::size_t signals() const { return 2 * p_.nodes; }

  // The linearised twin: the same masses, springs, damping and input, α = β = χ = 0.
  ElasticReservoir linear_twin() const {
    ElasticReservoir t(*this);
    t.p_.alpha = t.p_.beta = t.p_.chi = 0;
    return t;
  }

  // Forces on the nodes (state z = (q, v)): the right-hand side of the first-order system.
  void field(const std::vector<double>& z, double u, std::vector<double>& dz) const {
    const std::size_t n = p_.nodes;
    for (std::size_t r = 0; r < n; r++) {
      const double q = z[r];
      double f = -k_[r] * q - (p_.beta * q * q * q + p_.alpha * q * q - p_.kappa * q) + b_[r] * u;
      if (r > 0) {
        const double d = q - z[r - 1];
        f -= p_.coupling * d + 2 * p_.chi * d * d * d;
      }
      if (r + 1 < n) {
        const double d = q - z[r + 1];
        f -= p_.coupling * d + 2 * p_.chi * d * d * d;
      }
      dz[r] = z[n + r];
      dz[n + r] = (f - 2 * p_.damping * p_.mass * z[n + r]) / p_.mass;
    }
  }

  // One sample interval under the held input u.
  void advance(std::vector<double>& z, double u) const {
    const double h = p_.interval / static_cast<double>(p_.substeps);
    auto f = [&](double, const physis::dynamics::State& y, physis::dynamics::State& dy) { field(y, u, dy); };
    for (std::size_t s = 0; s < p_.substeps; s++) physis::dynamics::rk4_step(f, 0.0, z, h);
  }

  // The signals for an input sequence from rest (or from z0): row t is the state after input u_t.
  calx::linalg::Rectangular run(const std::vector<double>& u, std::vector<double> z0 = {}) const {
    std::vector<double> z = z0.empty() ? std::vector<double>(signals(), 0.0) : std::move(z0);
    calx::linalg::Rectangular X(u.size(), signals());
    for (std::size_t t = 0; t < u.size(); t++) {
      advance(z, u[t]);
      for (std::size_t j = 0; j < signals(); j++) X(t, j) = z[j];
    }
    return X;
  }

  // The tangent stiffness K + ∇²V_nl at q (N/m).
  calx::linalg::Matrix tangent_stiffness(const std::vector<double>& q) const {
    const std::size_t n = p_.nodes;
    calx::linalg::Matrix H(n);
    for (std::size_t r = 0; r < n; r++) H(r, r) = k_[r] + 3 * p_.beta * q[r] * q[r] + 2 * p_.alpha * q[r] - p_.kappa;
    for (std::size_t r = 0; r + 1 < n; r++) {
      const double d = q[r] - q[r + 1], c = p_.coupling + 6 * p_.chi * d * d;
      H(r, r) += c, H(r + 1, r + 1) += c, H(r, r + 1) -= c, H(r + 1, r) -= c;
    }
    return H;
  }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "mechanical", d.substrate = "elastic reservoir of anharmonic mass-spring nodes";
    d.accepts = {tasks::Kind::learning, tasks::Kind::filter};
    d.inputs = {{"force on the input port", "N"}};
    d.outputs = {{"node displacements", "m"}, {"node velocities", "m/s"}};
    d.time_scale = p_.interval;
    d.materials.materials = {{"steel", "masses and springs"}, {"silicone elastomer", "anharmonic mounts"}};
    d.materials.reuse = computer::Reuse::reusable;
    d.materials.end_of_life = computer::EndOfLife::recyclable;
    d.model = "monograph ch. 26 reservoir ODE: chain of Duffing nodes with quartic couplings, Rayleigh damping, held input";
    d.limits = {"lumped nodes", "no noise", "computed readout", "fixed random input gains"};
    return d;
  }

 private:
  ElasticReservoirParameters p_;
  std::vector<double> k_, b_;
};

// ---- closed forms for the contraction ---------------------------------------------------------------------------------------------

// The slowest decay rate of q̈ + 2γq̇ + λq = 0: γ when underdamped, γ − √(γ² − λ) when overdamped.
inline double oscillator_decay_rate(double gamma, double lambda) {
  return gamma * gamma > lambda ? gamma - std::sqrt(gamma * gamma - lambda) : gamma;
}

// The monograph's contraction rate μ_el = (2γ√λ₀ − Δλ)/(2√λ₀ + 2γ) (ch. 26, the fading-memory theorem).
inline double monograph_contraction_rate(double gamma, double lambda0, double dlambda) {
  return (2 * gamma * std::sqrt(lambda0) - dlambda) / (2 * std::sqrt(lambda0) + 2 * gamma);
}

}  // namespace physical_computing::mechanical

// Coupled Urban Field Governance, Cyclic Floquet Urban Monodromy, and Braid-Topological
// Multicultural Street Mixing (`urban::event_field`, realizing Book A/C,
// `paper-algebraic-physical-cyclic-urban-dynamics`, and
// `paper-multicultural-street-field-theory-fluid-mixing`).
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <calx/linalg/expm.hpp>
#include <phainein/field/urban_field.hpp>
#include <ploke/higher_gauge.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace urban::event_field {

// ============================================================================
// 1. Coupled Scalar-Gauge Urban Field Governance + Plural Humanist Attractor Evaluation
// ============================================================================

struct UrbanGovernanceFieldReport {
  phainein::field::FieldEnergyReport energy;
  phainein::field::AttractorPolicyReport policy_audit;
  double gauge_invariance_error = 0.0;
  std::size_t refused_manipulations = 0;
  std::size_t pareto_undominated_count = 0;
};

inline UrbanGovernanceFieldReport evaluate_urban_field_governance(
    const phainein::ir::ManifestComplex& district_complex,
    const phainein::field::FieldState& state,
    const phainein::field::UrbanFieldParams& params,
    const std::vector<phainein::field::ValueAttractorSpec>& attractors,
    const std::vector<phainein::field::PolicyOptionProfile>& options) {
  const auto en = phainein::field::compute_field_energy(district_complex, state, params);
  const auto pol = phainein::field::evaluate_attractor_metrics(attractors, options);
  return UrbanGovernanceFieldReport{
      en,
      pol,
      en.gauge_invariance_error,
      pol.refused_manipulation_ids.size(),
      pol.pareto_undominated_ids.size(),
  };
}

// ============================================================================
// 2. Cyclic Urban Dynamics & Floquet Periodicity (Magnus Non-Commutative Order Curvature)
//    Given M diurnal/weekly phase generators Q_0, ..., Q_{M-1} acting for durations dt_m:
//      exact monodromy Phi(T) = exp(dt_{M-1} Q_{M-1}) ... exp(dt_0 Q_0)
//      time-averaged approx Phi_avg(T) = exp(sum_m dt_m Q_m)
//      Floquet-Magnus order curvature = ||Phi(T) - Phi_avg(T)||_F (zero iff [Q_a, Q_b] == 0!)
// ============================================================================

struct CyclicFloquetReport {
  ploke::sheaf_gauge::DenseMat monodromy;
  ploke::sheaf_gauge::DenseMat reversed_monodromy;
  ploke::sheaf_gauge::DenseMat averaged_propagator;
  double magnus_order_curvature = 0.0;       // ||Phi_fwd - Phi_avg||_F
  double cycle_chirality_asymmetry = 0.0;    // ||Phi_fwd - Phi_rev||_F (diurnal irreversibility!)
  double monodromy_trace = 0.0;
};

inline CyclicFloquetReport audit_cyclic_urban_dynamics(
    const std::vector<ploke::sheaf_gauge::DenseMat>& phase_generators,
    const std::vector<double>& phase_durations) {
  if (phase_generators.empty() || phase_generators.size() != phase_durations.size()) {
    throw std::invalid_argument("audit_cyclic_urban_dynamics: matching non-empty phase list required");
  }
  const std::size_t n = phase_generators[0].size();
  auto mat_exp = [&](const ploke::sheaf_gauge::DenseMat& Q, double dt) {
    calx::linalg::Matrix M(n);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j) M(i, j) = dt * Q[i][j];
    const auto E = calx::linalg::expm(M);
    ploke::sheaf_gauge::DenseMat out = ploke::sheaf_gauge::detail::zeros(n, n);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j) out[i][j] = E(i, j);
    return out;
  };

  ploke::sheaf_gauge::DenseMat phi_fwd = ploke::sheaf_gauge::detail::eye(n);
  ploke::sheaf_gauge::DenseMat phi_rev = ploke::sheaf_gauge::detail::eye(n);
  ploke::sheaf_gauge::DenseMat Q_sum = ploke::sheaf_gauge::detail::zeros(n, n);

  for (std::size_t m = 0; m < phase_generators.size(); ++m) {
    const auto Em = mat_exp(phase_generators[m], phase_durations[m]);
    phi_fwd = ploke::sheaf_gauge::detail::matmul(Em, phi_fwd);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j) Q_sum[i][j] += phase_durations[m] * phase_generators[m][i][j];
  }
  for (std::size_t idx = phase_generators.size(); idx > 0; --idx) {
    const std::size_t m = idx - 1;
    const auto Em = mat_exp(phase_generators[m], phase_durations[m]);
    phi_rev = ploke::sheaf_gauge::detail::matmul(Em, phi_rev);
  }
  const auto phi_avg = mat_exp(Q_sum, 1.0);

  return CyclicFloquetReport{
      phi_fwd,
      phi_rev,
      phi_avg,
      ploke::sheaf_gauge::detail::frob_diff(phi_fwd, phi_avg),
      ploke::sheaf_gauge::detail::frob_diff(phi_fwd, phi_rev),
      ploke::sheaf_gauge::detail::trace(phi_fwd),
  };
}

// ============================================================================
// 3. Multicultural Street Fluid Mixing & Artin B3 Braid Topological Entropy
//    Combines physical scalar variance-decay mixing efficiency with topological braid mixing
//    entropy h_top (Boyland-Aref-Stremler): pseudo-Anosov civic crossings {+1, -2} yield
//    exponential mixing rate h_top = 2 ln(phi) = 0.962424 > 0 vs integrable commuting flow (0).
// ============================================================================

struct MulticulturalMixingReport {
  double braid_topological_entropy = 0.0;  // h_top = ln(rho) >= 0
  double kauffman_braid_trace = 0.0;
  double ordering_irreversibility = 0.0;
  double physical_mixing_efficiency = 0.0; // 1 - Var(final) / Var(initial) in [0, 1]
  bool pseudo_anosov_chaotic_mixing = false;
};

inline MulticulturalMixingReport audit_multicultural_braid_mixing(
    const std::vector<int>& encounter_braid_word,
    const std::vector<double>& initial_group_shares,
    double mixing_diffusivity = 0.2,
    std::size_t mixing_steps = 25) {
  if (initial_group_shares.size() < 3) {
    throw std::invalid_argument("audit_multicultural_braid_mixing: require >= 3 street cells");
  }
  const auto br = ploke::higher_gauge::audit_braid_action(encounter_braid_word, 1.25);

  auto variance = [](const std::vector<double>& v) {
    double mean = 0.0;
    for (double x : v) mean += x;
    mean /= static_cast<double>(v.size());
    double s = 0.0;
    for (double x : v) s += (x - mean) * (x - mean);
    return s / static_cast<double>(v.size());
  };

  // Effective advection-diffusion boosted by topological braid stretching exp(h_top).
  const double var0 = variance(initial_group_shares);
  const double alpha = std::clamp(mixing_diffusivity * (1.0 + br.topological_entropy), 0.0, 0.45);
  std::vector<double> c = initial_group_shares;
  std::vector<double> next(c.size(), 0.0);
  const std::size_t N = c.size();
  for (std::size_t step = 0; step < mixing_steps; ++step) {
    for (std::size_t i = 0; i < N; ++i) {
      const std::size_t im = (i + N - 1) % N;
      const std::size_t ip = (i + 1) % N;
      next[i] = c[i] + alpha * (c[im] - 2.0 * c[i] + c[ip]);
    }
    c.swap(next);
  }
  const double var1 = variance(c);
  const double eff = (var0 > 1e-15) ? std::clamp(1.0 - var1 / var0, 0.0, 1.0) : 1.0;

  return MulticulturalMixingReport{
      br.topological_entropy,
      br.word_trace,
      br.reversed_commutator,
      eff,
      br.topological_entropy > 0.1,
  };
}

}  // namespace urban::event_field

// Generative Wealth, Coupled Scalar-Gauge Value Field Economy, Constraint-vs-Objective (C-O)
// Survival Firewall, and Embedded-Verifier Political Economy (`economics::generative_wealth`).
//
// Realizes the user's original foundational economic physics monographs:
//   - Coupled Ginzburg-Landau scalar-gauge value field on a 2-complex (phainein::field),
//   - Noether U(1) relational-wealth current & Hodge accumulation-vs-circulation split,
//   - Constraint-vs-Objective (C-O) firewall & sovereignty-scaling survival floors,
//   - Political economy of the verifier embedded inside the value circulation it audits,
//   - Stratified Order-1/2/3 Relational Wealth (R_wealth) functional & Rosetta lift.
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <phainein/field/urban_field.hpp>
#include <phainein/rosetta/generativity_four.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace economics::generative_wealth {

// ============================================================================
// 1. Coupled Scalar-Gauge Economic Value Field (Ginzburg-Landau + Noether Current)
// ============================================================================

struct ValueFieldEconomyReport {
  phainein::field::FieldEnergyReport initial_energy;
  phainein::field::FieldEnergyReport relaxed_energy;
  double noether_circulation_share = 0.0;  // curl + harmonic share of gauge-invariant Noether current
  double noether_accumulation_share = 0.0; // gradient share of Noether current
  double gauge_invariance_error = 0.0;
  bool energy_monotone_relaxed = true;
};

inline ValueFieldEconomyReport evaluate_value_field_economy(
    const phainein::ir::ManifestComplex& economy_complex,
    const phainein::field::FieldState& initial_state,
    const phainein::field::UrbanFieldParams& params,
    std::size_t relaxation_steps = 80,
    double dt = 0.02) {
  ValueFieldEconomyReport out;
  out.initial_energy = phainein::field::compute_field_energy(economy_complex, initial_state, params);

  phainein::field::FieldEvolutionConfig cfg;
  cfg.steps = relaxation_steps;
  cfg.dt = dt;
  cfg.temperature = 0.0;
  cfg.evolve_gauge = true;
  const auto evo = phainein::field::evolve_urban_field(economy_complex, initial_state, params, cfg);
  out.relaxed_energy = evo.final_report;
  out.noether_accumulation_share = out.relaxed_energy.flux_gradient_share;
  out.noether_circulation_share =
      out.relaxed_energy.flux_curl_share + out.relaxed_energy.flux_harmonic_share;
  out.gauge_invariance_error = std::max(out.initial_energy.gauge_invariance_error,
                                        out.relaxed_energy.gauge_invariance_error);
  out.energy_monotone_relaxed = evo.energy_monotone_nonincreasing;
  return out;
}

// ============================================================================
// 2. Constraint-vs-Objective (C-O) Firewall & Sovereignty-Scaling Survival Floor
// ============================================================================

struct COFirewallReport {
  std::vector<double> utilitarian_allocation;
  std::vector<double> co_admissible_allocation;
  double utilitarian_total_output = 0.0;
  double co_total_output = 0.0;
  double constitutional_shadow_cost = 0.0;
  std::size_t utilitarian_floor_violations = 0;
  std::size_t co_floor_violations = 0;
  bool firewall_separates_constraint_from_objective = false;
  bool feasible = true;
};

// Compares unconstrained marginal-return maximization (putting all available budget B - export
// onto the highest-productivity subsystem) against C-O constitutionally admissible allocation
// that guarantees every subsystem receives at least survival_floor[i] before optimizing surplus.
inline COFirewallReport audit_co_firewall(const std::vector<double>& marginal_returns,
                                          const std::vector<double>& survival_floors,
                                          double total_budget,
                                          double boundary_export_drain = 0.0) {
  const std::size_t n = marginal_returns.size();
  if (n == 0 || survival_floors.size() != n) {
    throw std::invalid_argument("audit_co_firewall: matching non-empty vectors required");
  }
  const double net_budget = std::max(0.0, total_budget - boundary_export_drain);
  double min_req = 0.0;
  for (double fl : survival_floors) {
    if (fl < 0.0 || !std::isfinite(fl)) throw std::invalid_argument("audit_co_firewall: invalid floor");
    min_req += fl;
  }

  // Find highest marginal-return subsystem.
  std::size_t best_i = 0;
  for (std::size_t i = 1; i < n; ++i) {
    if (marginal_returns[i] > marginal_returns[best_i]) best_i = i;
  }

  COFirewallReport rep;
  rep.feasible = (net_budget + 1e-12 >= min_req);
  rep.utilitarian_allocation.assign(n, 0.0);
  rep.utilitarian_allocation[best_i] = net_budget;
  rep.utilitarian_total_output = marginal_returns[best_i] * net_budget;

  rep.co_admissible_allocation.assign(n, 0.0);
  if (rep.feasible) {
    const double surplus = std::max(0.0, net_budget - min_req);
    for (std::size_t i = 0; i < n; ++i) {
      rep.co_admissible_allocation[i] = survival_floors[i] + (i == best_i ? surplus : 0.0);
      rep.co_total_output += marginal_returns[i] * rep.co_admissible_allocation[i];
    }
  } else {
    // Boundary-export collapse: proportional rationing below survival floor.
    const double ratio = (min_req > 1e-15) ? (net_budget / min_req) : 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      rep.co_admissible_allocation[i] = survival_floors[i] * ratio;
      rep.co_total_output += marginal_returns[i] * rep.co_admissible_allocation[i];
    }
  }

  for (std::size_t i = 0; i < n; ++i) {
    if (rep.utilitarian_allocation[i] + 1e-12 < survival_floors[i]) ++rep.utilitarian_floor_violations;
    if (rep.co_admissible_allocation[i] + 1e-12 < survival_floors[i]) ++rep.co_floor_violations;
  }
  rep.constitutional_shadow_cost = std::max(0.0, rep.utilitarian_total_output - rep.co_total_output);
  rep.firewall_separates_constraint_from_objective =
      rep.feasible && (rep.utilitarian_floor_violations > 0) && (rep.co_floor_violations == 0);
  return rep;
}

// ============================================================================
// 3. Political Economy of the Verifier Embedded in Value Circulation
// ============================================================================

struct VerifierPoliticalEconomyParams {
  double bilateral_fee_share = 0.25;      // alpha in [0, 1]
  double client_switching_rent = 100.0;   // R_sw > 0
  double external_detection_prob = 0.10;  // p_d in [0, 1]
  double sanction_penalty = 120.0;        // P >= 0
  double discrepancy_bounty = 45.0;       // B_dual for adversarial co-auditor
  double blind_pool_endowment = 30.0;     // decoupled fixed stipend
};

struct VerifierEquilibriumReport {
  double embedded_capture_temptation = 0.0;   // alpha * R_sw
  double embedded_expected_sanction = 0.0;    // p_d * P
  bool embedded_verifier_captured = false;
  double decoupled_capture_temptation = 0.0;  // 0 under blind-pool decoupling
  bool blind_pool_honest_dominant = true;
  double dual_coaudit_detection_prob = 0.0;   // 1 - (1 - p_d)^2 + competitive disclosure boost
  bool dual_coaudit_honest_dominant = false;
};

inline VerifierEquilibriumReport audit_embedded_verifier(const VerifierPoliticalEconomyParams& p) {
  VerifierEquilibriumReport r;
  r.embedded_capture_temptation = p.bilateral_fee_share * p.client_switching_rent;
  r.embedded_expected_sanction = p.external_detection_prob * p.sanction_penalty;
  r.embedded_verifier_captured = (r.embedded_capture_temptation > r.embedded_expected_sanction);

  r.decoupled_capture_temptation = 0.0;
  r.blind_pool_honest_dominant = (p.blind_pool_endowment >= 0.0) &&
                                 (r.decoupled_capture_temptation <= r.embedded_expected_sanction);

  // Dual adversarial co-auditors with discrepancy bounty raise effective detection probability
  // and add the bounty payoff for defecting from collusion.
  r.dual_coaudit_detection_prob =
      1.0 - (1.0 - p.external_detection_prob) * (1.0 - p.external_detection_prob);
  const double dual_expected_cost = r.dual_coaudit_detection_prob * p.sanction_penalty + p.discrepancy_bounty;
  r.dual_coaudit_honest_dominant = (dual_expected_cost >= r.embedded_capture_temptation);
  return r;
}

// ============================================================================
// 4. Stratified Order-1 / Order-2 / Order-3 Relational Wealth (R_wealth)
// ============================================================================

struct RelationalWealthReport {
  double order1_seed_perturbation = 0.0;     // delta G > 0
  double order2_handle_bridging = 0.0;       // h_2 in [0, 1] (0 if defensive collapse)
  double order3_open_port_coupling = 0.0;    // triadic A -> B -> C propagation factor
  double relational_wealth_index = 0.0;      // R_wealth = delta_G * h_2 * kappa_open
  std::string regime_label;
};

inline RelationalWealthReport evaluate_stratified_relational_wealth(
    double seed_perturbation,
    double receiver_creative_infidelity,
    double defensive_closure_penalty,
    double open_port_bandwidth) {
  if (seed_perturbation < 0.0 || receiver_creative_infidelity < 0.0 ||
      defensive_closure_penalty < 0.0 || open_port_bandwidth < 0.0) {
    throw std::invalid_argument("evaluate_stratified_relational_wealth: parameters must be non-negative");
  }
  RelationalWealthReport r;
  r.order1_seed_perturbation = seed_perturbation;
  r.order2_handle_bridging =
      std::max(0.0, receiver_creative_infidelity - defensive_closure_penalty) /
      (1.0 + receiver_creative_infidelity + defensive_closure_penalty);
  r.order3_open_port_coupling = open_port_bandwidth / (1.0 + open_port_bandwidth);
  r.relational_wealth_index =
      r.order1_seed_perturbation * r.order2_handle_bridging * r.order3_open_port_coupling;
  if (r.order1_seed_perturbation <= 1e-12) {
    r.regime_label = "No_Order1_Seed";
  } else if (r.order2_handle_bridging <= 1e-12) {
    r.regime_label = "Order2_Defensive_Collapse";
  } else if (r.order3_open_port_coupling <= 1e-12) {
    r.regime_label = "Closed_Dyadic_Capture";
  } else {
    r.regime_label = "Order3_Recouplable_Relational_Wealth";
  }
  return r;
}

}  // namespace economics::generative_wealth

// Power Partial Orders, Value-Mediation Chokepoints, Unweighed Care-Labor Accounting,
// and Circulatory Value vs. Scalar Proxy Alignment (`economics::power_mediation`).
//
// Realizes `paper-power-partial-order-value-mediation`,
// `paper-authority-return-definitions-unweighed-care-labor`, and
// `paper-circulatory-value-dissolving-rewards-ai-alignment`.
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace economics::power_mediation {

// ============================================================================
// 1. Power Partial-Order Poset & Value-Mediation Chokepoints
// ============================================================================

struct PowerMediationReport {
  bool is_valid_strict_poset = true;        // true iff directed graph is acyclic (irreflexive + asymmetric)
  std::vector<double> exit_asymmetry;       // incumbent leverage = 1 - outside_option[i] / dependent_surplus[i]
  std::vector<std::size_t> mediation_degree;// downstream + upstream choke count
  std::size_t primary_chokepoint = 0;
  double max_leverage_asymmetry = 0.0;
};

inline PowerMediationReport audit_power_mediation(
    std::size_t n_actors,
    const std::vector<std::pair<std::size_t, std::size_t>>& dominance_edges,
    const std::vector<double>& outside_options,
    const std::vector<double>& incumbent_surpluses) {
  if (n_actors == 0 || outside_options.size() != n_actors || incumbent_surpluses.size() != n_actors) {
    throw std::invalid_argument("audit_power_mediation: invalid actor dimensions");
  }
  std::vector<std::vector<char>> reach(n_actors, std::vector<char>(n_actors, 0));
  std::vector<std::size_t> indeg(n_actors, 0), outdeg(n_actors, 0);
  for (const auto& [u, v] : dominance_edges) {
    if (u >= n_actors || v >= n_actors) throw std::invalid_argument("audit_power_mediation: actor out of range");
    reach[u][v] = 1;
    ++outdeg[u];
    ++indeg[v];
  }
  // Warshall transitive closure to detect any cycle (violation of strict partial order!).
  for (std::size_t k = 0; k < n_actors; ++k)
    for (std::size_t i = 0; i < n_actors; ++i)
      if (reach[i][k])
        for (std::size_t j = 0; j < n_actors; ++j)
          if (reach[k][j]) reach[i][j] = 1;

  PowerMediationReport rep;
  for (std::size_t i = 0; i < n_actors; ++i) {
    if (reach[i][i]) rep.is_valid_strict_poset = false;
  }
  rep.exit_asymmetry.resize(n_actors, 0.0);
  rep.mediation_degree.resize(n_actors, 0);
  for (std::size_t i = 0; i < n_actors; ++i) {
    const double s = std::max(1e-12, incumbent_surpluses[i]);
    rep.exit_asymmetry[i] = std::clamp(1.0 - outside_options[i] / s, 0.0, 1.0);
    rep.max_leverage_asymmetry = std::max(rep.max_leverage_asymmetry, rep.exit_asymmetry[i]);
    rep.mediation_degree[i] = indeg[i] * outdeg[i];  // mediator pairs passing through actor i
    if (rep.mediation_degree[i] > rep.mediation_degree[rep.primary_chokepoint]) {
      rep.primary_chokepoint = i;
    }
  }
  return rep;
}

// ============================================================================
// 2. Unweighed Care-Labor & Authority-Return Accounting
//    Exposes measurement bias when unweighed care reproduction L_care is omitted from
//    authority-return ratios while market gross output Y_mkt appears healthy.
// ============================================================================

struct CareLaborAuditReport {
  double measured_market_return_ratio = 0.0;   // Y_mkt / L_mkt (blind to care!)
  double true_reproductive_return_ratio = 0.0; // Y_mkt / (L_mkt + w_care * L_care)
  double omission_inflation_factor = 1.0;      // measured / true >= 1
  double care_worker_net_balance = 0.0;        // transfer_to_care - continuity_floor
  bool hidden_care_floor_breach = false;       // market surplus > 0 yet care net balance < 0!
};

inline CareLaborAuditReport audit_care_labor_economy(double market_output,
                                                     double paid_market_labor,
                                                     double unweighed_care_labor,
                                                     double care_shadow_weight,
                                                     double care_transfer,
                                                     double care_continuity_floor) {
  if (!(paid_market_labor > 0.0) || unweighed_care_labor < 0.0 || care_shadow_weight < 0.0) {
    throw std::invalid_argument("audit_care_labor_economy: invalid labor parameters");
  }
  CareLaborAuditReport r;
  r.measured_market_return_ratio = market_output / paid_market_labor;
  const double true_denom = paid_market_labor + care_shadow_weight * unweighed_care_labor;
  r.true_reproductive_return_ratio = market_output / true_denom;
  r.omission_inflation_factor =
      (r.true_reproductive_return_ratio > 1e-15)
          ? (r.measured_market_return_ratio / r.true_reproductive_return_ratio)
          : 1.0;
  r.care_worker_net_balance = care_transfer - care_continuity_floor;
  r.hidden_care_floor_breach = (market_output > paid_market_labor) && (r.care_worker_net_balance < -1e-12);
  return r;
}

// ============================================================================
// 3. Circulatory Value vs. Scalar Proxy Reward Dissolving
//    Compares a 3-node value ring under (a) extractive scalar proxy maximization (draining
//    peripheral nodes into node 0 at rate eta) vs (b) divergence-free circulatory stewardship
//    (preserving positive reserves across all 3 nodes).
// ============================================================================

struct CirculatoryAlignmentReport {
  std::vector<double> scalar_proxy_final_stocks;
  std::vector<double> circulatory_final_stocks;
  double scalar_min_node_stock = 0.0;
  double circulatory_min_node_stock = 0.0;
  double scalar_proxy_total_stock = 0.0;
  double circulatory_total_stock = 0.0;
  bool scalar_causes_peripheral_collapse = false;
  bool circulatory_preserves_all_nodes = false;
};

inline CirculatoryAlignmentReport audit_circulatory_vs_scalar_alignment(double initial_stock = 10.0,
                                                                        double extract_rate = 0.25,
                                                                        double regen_rate = 0.12,
                                                                        double survival_threshold = 2.0,
                                                                        std::size_t steps = 25) {
  std::vector<double> s_st(3, initial_stock);
  std::vector<double> c_st(3, initial_stock);

  for (std::size_t t = 0; t < steps; ++t) {
    // Scalar proxy objective maximizes node 0 by extracting from nodes 1 and 2 without return circulation.
    const double d1 = extract_rate * s_st[1];
    const double d2 = extract_rate * s_st[2];
    s_st[0] += d1 + d2;
    s_st[1] = std::max(0.0, s_st[1] - d1 + regen_rate * std::min(s_st[1], initial_stock) * 0.2);
    s_st[2] = std::max(0.0, s_st[2] - d2 + regen_rate * std::min(s_st[2], initial_stock) * 0.2);

    // Divergence-free circulatory balance: balanced ring turnover 0->1->2->0 + mutual regeneration!
    const double flux = extract_rate * std::min({c_st[0], c_st[1], c_st[2]});
    const double f01 = flux, f12 = flux, f20 = flux;
    c_st[0] = c_st[0] - f01 + f20 + regen_rate * 0.5 * flux;
    c_st[1] = c_st[1] - f12 + f01 + regen_rate * 0.5 * flux;
    c_st[2] = c_st[2] - f20 + f12 + regen_rate * 0.5 * flux;
  }

  CirculatoryAlignmentReport r;
  r.scalar_proxy_final_stocks = s_st;
  r.circulatory_final_stocks = c_st;
  r.scalar_min_node_stock = *std::min_element(s_st.begin(), s_st.end());
  r.circulatory_min_node_stock = *std::min_element(c_st.begin(), c_st.end());
  r.scalar_proxy_total_stock = std::accumulate(s_st.begin(), s_st.end(), 0.0);
  r.circulatory_total_stock = std::accumulate(c_st.begin(), c_st.end(), 0.0);
  r.scalar_causes_peripheral_collapse = (r.scalar_min_node_stock < survival_threshold);
  r.circulatory_preserves_all_nodes = (r.circulatory_min_node_stock >= survival_threshold);
  return r;
}

}  // namespace economics::power_mediation

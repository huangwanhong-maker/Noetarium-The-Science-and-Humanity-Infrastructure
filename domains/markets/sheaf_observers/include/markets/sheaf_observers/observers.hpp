// Market Foam Observer Sheaves (H2), Reflexive Extension (U §6.1), Consent Factorisation (U §7.2),
// 2-Complex Kind-Creation Moves (F §10), and Classical Generative Cases (U §9)
// (`markets::sheaf_observers`, closing `domains/markets/theory/generative-relational-formalism.md` §7).
//
// Pure header-only C++20; zero file, console, or network I/O.

#pragma once

#include <morphe/topology/cw_complex.hpp>
#include <ploke/sheaf_gauge.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace markets::sheaf_observers {

// ============================================================================
// 1. Observer Cellular Sheaf (H2) over Market Valuations
// ============================================================================

struct ObserverLink {
  std::size_t observer_a = 0;
  std::size_t observer_b = 0;
  double scale_a = 1.0;  // observer a's unit/framing multiplier on shared traded kind
  double scale_b = 1.0;  // observer b's unit/framing multiplier on shared traded kind
  double weight = 1.0;
};

struct ObserverConsensusReport {
  std::size_t dim_h0_consensus = 0;     // > 0 iff consistent global price system exists
  std::size_t dim_h1_obstruction = 0;   // irreconcilable cohomological valuation frustration
  double initial_disagreement = 0.0;
  double post_diffusion_disagreement = 0.0;
  double robinson_consistency_radius = 0.0;
  std::vector<double> consensus_valuations;
  bool globally_consistent = false;
};

inline ObserverConsensusReport evaluate_observer_sheaf(
    std::size_t n_observers,
    const std::vector<ObserverLink>& links,
    const std::vector<double>& local_quotes,
    std::size_t diffusion_steps = 200) {
  if (local_quotes.size() != n_observers || n_observers == 0) {
    throw std::invalid_argument("evaluate_observer_sheaf: local_quotes size must equal n_observers > 0");
  }
  ploke::sheaf_gauge::CellularSheaf sheaf;
  sheaf.vertex_dims.assign(n_observers, 1);
  for (const auto& l : links) {
    sheaf.edges.push_back({l.observer_a, l.observer_b, 1, l.weight, {{l.scale_a}}, {{l.scale_b}}});
  }
  const auto coh = ploke::sheaf_gauge::analyze_sheaf(sheaf);
  const auto diff = ploke::sheaf_gauge::diffuse_sheaf(sheaf, local_quotes, diffusion_steps, 0.08);

  ObserverConsensusReport out;
  out.dim_h0_consensus = coh.dim_h0;
  out.dim_h1_obstruction = coh.dim_h1;
  out.initial_disagreement = diff.initial_disagreement_energy;
  out.post_diffusion_disagreement = diff.final_disagreement_energy;
  out.robinson_consistency_radius = diff.robinson_consistency_distance;
  out.consensus_valuations = diff.final_section;
  out.globally_consistent = (coh.dim_h0 >= 1);
  return out;
}

// ============================================================================
// 2. Reflexive Market Extension (U §6.1): Non-Commuting Observation & Transition
// ============================================================================

struct ReflexiveAuditReport {
  double obs_then_trans_price = 0.0;
  double trans_then_obs_price = 0.0;
  double commutator_magnitude = 0.0;  // |[O, T](p)| > 0 iff reflexive feedback breaks commutativity
  bool strictly_reflexive = false;
};

// Observation operator O(p) shifts perceived fundamental by kappa * (p - p_ref) (feedback loop);
// market transition T(p) adjusts price toward fundamental by eta * (p_fund - p) + drift * p^2.
inline ReflexiveAuditReport audit_reflexive_extension(double p0,
                                                      double p_ref,
                                                      double obs_feedback_kappa,
                                                      double market_speed_eta,
                                                      double nonlinear_drift = 0.15) {
  auto observe = [&](double p) { return p + obs_feedback_kappa * (p - p_ref); };
  auto transit = [&](double p) {
    return p + market_speed_eta * (p_ref - p) + nonlinear_drift * (p - p_ref) * (p - p_ref);
  };
  ReflexiveAuditReport r;
  r.obs_then_trans_price = transit(observe(p0));
  r.trans_then_obs_price = observe(transit(p0));
  r.commutator_magnitude = std::fabs(r.obs_then_trans_price - r.trans_then_obs_price);
  r.strictly_reflexive = (r.commutator_magnitude > 1e-12);
  return r;
}

// ============================================================================
// 3. Consent Factorisation (U §7.2) & 2-Complex Kind-Creation Move (F §10)
// ============================================================================

struct ConsentStep {
  std::vector<double> agent_utilities;
};

struct ConsentFactorisationReport {
  bool fully_consent_factored = true;
  std::size_t first_coercive_step = 0;
  std::size_t coerced_agent = 0;
  double worst_reservation_deficit = 0.0;
};

// Checks whether a multi-step market procedure factors through voluntary consent gates:
// at every intermediate step t, every participant's utility remains >= reservation_floor[i].
inline ConsentFactorisationReport audit_consent_factorisation(
    const std::vector<ConsentStep>& steps,
    const std::vector<double>& reservation_floors) {
  ConsentFactorisationReport r;
  for (std::size_t t = 0; t < steps.size(); ++t) {
    if (steps[t].agent_utilities.size() != reservation_floors.size()) {
      throw std::invalid_argument("audit_consent_factorisation: utility count mismatch");
    }
    for (std::size_t i = 0; i < reservation_floors.size(); ++i) {
      const double deficit = reservation_floors[i] - steps[t].agent_utilities[i];
      if (deficit > r.worst_reservation_deficit) r.worst_reservation_deficit = deficit;
      if (deficit > 1e-12 && r.fully_consent_factored) {
        r.fully_consent_factored = false;
        r.first_coercive_step = t;
        r.coerced_agent = i;
      }
    }
  }
  return r;
}

struct KindCreationTopologyDelta {
  long delta_vertices = 0;
  long delta_edges = 0;
  long delta_faces = 0;
  long delta_euler = 0;
  long delta_betti1 = 0;
};

// F §10 Kind-Creation Move on a Market Foam 2-complex: introduces a new exchangeable kind vertex k_new
// connected to two existing kinds (a, b) with an optional new triangular settlement 2-cell.
inline KindCreationTopologyDelta apply_kind_creation_move(morphe::topology::CWComplex& X,
                                                          std::size_t kind_a,
                                                          std::size_t kind_b,
                                                          bool attach_settlement_face) {
  if (kind_a >= X.vertices || kind_b >= X.vertices || kind_a == kind_b) {
    throw std::invalid_argument("apply_kind_creation_move: invalid parent kinds");
  }
  const auto hd_before = ploke::sheaf_gauge::build_hodge_dirac(X);
  const long chi_before =
      static_cast<long>(X.vertices) - static_cast<long>(X.edges.size()) + static_cast<long>(X.faces.size());

  // Locate existing edge between kind_a and kind_b if attaching a face.
  std::size_t existing_ab = X.edges.size();
  int existing_sign = +1;
  for (std::size_t e = 0; e < X.edges.size(); ++e) {
    if (X.edges[e][0] == kind_a && X.edges[e][1] == kind_b) {
      existing_ab = e;
      existing_sign = +1;
      break;
    }
    if (X.edges[e][0] == kind_b && X.edges[e][1] == kind_a) {
      existing_ab = e;
      existing_sign = -1;
      break;
    }
  }

  const std::size_t k_new = X.vertices++;
  const std::size_t e_ak = X.edges.size();
  X.edges.push_back({kind_a, k_new});
  const std::size_t e_kb = X.edges.size();
  X.edges.push_back({k_new, kind_b});
  if (attach_settlement_face && existing_ab < e_ak) {
    X.faces.push_back({kind_a, {{e_ak, +1}, {e_kb, +1}, {existing_ab, -existing_sign}}});
  }

  const auto hd_after = ploke::sheaf_gauge::build_hodge_dirac(X);
  const long chi_after =
      static_cast<long>(X.vertices) - static_cast<long>(X.edges.size()) + static_cast<long>(X.faces.size());
  return KindCreationTopologyDelta{
      1,
      2,
      (attach_settlement_face && existing_ab < e_ak) ? 1L : 0L,
      chi_after - chi_before,
      static_cast<long>(hd_after.betti1) - static_cast<long>(hd_before.betti1),
  };
}

// ============================================================================
// 4. Classical U §9 Generative Cases: Deposit Run, Cobweb, & Price Belief Selection
// ============================================================================

struct DepositRunReport {
  std::size_t depositors_withdrawn = 0;
  double remaining_reserves = 0.0;
  bool bank_insolvent = false;
  double critical_panic_fraction = 0.0;
};

// Deposit-run cascade: each depositor i withdraws if fraction already withdrawn >= panic_threshold[i],
// draining liquid reserves (early_payout per withdrawal).
inline DepositRunReport simulate_deposit_run(double liquid_reserves,
                                             double early_payout,
                                             const std::vector<double>& panic_thresholds,
                                             std::size_t initial_impatient) {
  const std::size_t N = panic_thresholds.size();
  if (N == 0 || !(early_payout > 0.0)) throw std::invalid_argument("simulate_deposit_run: invalid inputs");
  std::size_t withdrawn = std::min(N, initial_impatient);
  bool changed = true;
  while (changed) {
    changed = false;
    const double frac = static_cast<double>(withdrawn) / static_cast<double>(N);
    std::size_t count = initial_impatient;
    for (std::size_t i = initial_impatient; i < N; ++i) {
      if (frac >= panic_thresholds[i] - 1e-12) ++count;
    }
    if (count > withdrawn) {
      withdrawn = count;
      changed = true;
    }
  }
  DepositRunReport r;
  r.depositors_withdrawn = withdrawn;
  r.remaining_reserves = liquid_reserves - static_cast<double>(withdrawn) * early_payout;
  r.bank_insolvent = (r.remaining_reserves < -1e-12);
  r.critical_panic_fraction = std::min(1.0, liquid_reserves / (static_cast<double>(N) * early_payout));
  return r;
}

struct CobwebReport {
  double stability_ratio = 0.0;  // |supply_slope / demand_slope| (< 1 stable, > 1 explosive)
  bool convergent = false;
  double equilibrium_price = 0.0;
  std::vector<double> price_trajectory;
};

// Cobweb market: D(p_t) = a_d - b_d * p_t, S(p_{t-1}) = a_s + b_s * p_{t-1}, clearing D = S.
inline CobwebReport simulate_cobweb(double a_d, double b_d, double a_s, double b_s,
                                    double p0, std::size_t periods = 20) {
  if (!(b_d > 0.0) || !(b_s >= 0.0)) throw std::invalid_argument("simulate_cobweb: invalid slopes");
  CobwebReport r;
  r.stability_ratio = std::fabs(b_s / b_d);
  r.convergent = (r.stability_ratio < 1.0);
  r.equilibrium_price = (a_d - a_s) / (b_d + b_s);
  r.price_trajectory.reserve(periods + 1);
  double p = p0;
  r.price_trajectory.push_back(p);
  for (std::size_t t = 0; t < periods; ++t) {
    p = (a_d - a_s - b_s * p) / b_d;
    r.price_trajectory.push_back(p);
  }
  return r;
}

// Exact Price Equation for Market Belief Selection:
//   Delta z_bar = Cov(w, z) / w_bar + E[w * Delta z] / w_bar.
struct PriceBeliefSelectionReport {
  double z_bar_before = 0.0;
  double z_bar_after = 0.0;
  double delta_z_bar = 0.0;
  double selection_term = 0.0;      // Cov(w, z) / w_bar
  double transmission_term = 0.0;   // E[w * Delta z] / w_bar
  double identity_residual = 0.0;   // |delta_z_bar - (selection + transmission)| == 0
};

inline PriceBeliefSelectionReport price_equation_belief_selection(
    const std::vector<double>& belief_before,
    const std::vector<double>& belief_after,
    const std::vector<double>& wealth_growth_w) {
  const std::size_t n = belief_before.size();
  if (n == 0 || belief_after.size() != n || wealth_growth_w.size() != n) {
    throw std::invalid_argument("price_equation_belief_selection: matching non-empty vectors required");
  }
  double w_sum = 0.0, z_sum = 0.0, wz_after_sum = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    if (wealth_growth_w[i] < 0.0) throw std::invalid_argument("price_equation: weights must be >= 0");
    w_sum += wealth_growth_w[i];
    z_sum += belief_before[i];
    wz_after_sum += wealth_growth_w[i] * belief_after[i];
  }
  if (w_sum <= 1e-15) throw std::invalid_argument("price_equation: total weight must be positive");

  const double w_bar = w_sum / static_cast<double>(n);
  const double z_bar = z_sum / static_cast<double>(n);
  const double z_bar_prime = wz_after_sum / w_sum;

  double cov_wz = 0.0, e_wdz = 0.0;
  for (std::size_t i = 0; i < n; ++i) {
    cov_wz += (wealth_growth_w[i] - w_bar) * (belief_before[i] - z_bar);
    e_wdz += wealth_growth_w[i] * (belief_after[i] - belief_before[i]);
  }
  cov_wz /= static_cast<double>(n);
  e_wdz /= static_cast<double>(n);

  PriceBeliefSelectionReport r;
  r.z_bar_before = z_bar;
  r.z_bar_after = z_bar_prime;
  r.delta_z_bar = z_bar_prime - z_bar;
  r.selection_term = cov_wz / w_bar;
  r.transmission_term = e_wdz / w_bar;
  r.identity_residual = std::fabs(r.delta_z_bar - (r.selection_term + r.transmission_term));
  return r;
}

}  // namespace markets::sheaf_observers

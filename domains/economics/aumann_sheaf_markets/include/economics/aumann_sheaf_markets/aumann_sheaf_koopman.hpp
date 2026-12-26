// Aumann Common-Knowledge No-Trade Agreement, Cellular Sheaf H^0/H^1 Market
// Consensus Obstructions, and Koopman EDMD Macro Linearization
// (`economics::aumann_sheaf_markets`, ADR 0310).
//
// Composes `hermeneia::sheaf_cohomology_games` and `klimax::koopman_edmd`.
// Pure header-only C++20; zero file, console, or network I/O; zero raw new/delete.

#pragma once

#include <hermeneia/sheaf_cohomology_games.hpp>
#include <klimax/koopman_edmd.hpp>

#include <cmath>
#include <cstddef>
#include <vector>

namespace economics::aumann_sheaf_markets {

struct AumannSheafMarketAudit {
  // Aumann common-knowledge no-trade vs heterogeneous-prior speculation
  double common_prior_q{0.0};
  double common_prior_disagreement{0.0};
  bool no_trade_agreement_holds{false};
  double hetero_speculative_gap{0.0};
  // Cellular sheaf market consensus (flat vs frustrated valuation ring)
  std::size_t flat_dim_H0{0};
  std::size_t flat_dim_H1{0};
  std::size_t twisted_dim_H0{0};
  std::size_t twisted_dim_H1{0};
  int euler_poincare_residual{0};
  double twisted_frustration_energy{0.0};
  // Exact Koopman EDMD nonlinear macroeconomic lifting
  double koopman_recovery_err{0.0};
  double koopman_pred_err{0.0};
  bool koopman_exact_closure{false};
  std::vector<double> steps{};
  std::vector<double> true_macro_x2{};
  std::vector<double> koopman_macro_x2{};
};

inline AumannSheafMarketAudit audit_aumann_sheaf_markets(double event_weight_w = 0.20,
                                                         double hetero_shift = 0.15,
                                                         double twist_sign = -1.0,
                                                         double koopman_alpha = 0.85,
                                                         double koopman_beta = 0.60) {
  using namespace hermeneia::sheaf_cohomology_games;
  using namespace klimax::koopman_edmd;

  const auto au = audit_aumann_agreement(event_weight_w, hetero_shift);
  const auto sh_flat = audit_sheaf_cohomology(
      3, {{0, 1, 1.0, 1.0}, {1, 2, 1.0, 1.0}, {2, 0, 1.0, 1.0}});
  const auto sh_tw = audit_sheaf_cohomology(
      3, {{0, 1, 1.0, 1.0}, {1, 2, 1.0, 1.0}, {2, 0, 1.0, twist_sign}});
  const auto kp = audit_koopman_edmd(koopman_alpha, koopman_beta, 20);

  AumannSheafMarketAudit out{};
  out.common_prior_q = au.common_prior_qA;
  out.common_prior_disagreement = au.common_prior_disagreement;
  out.no_trade_agreement_holds = au.agreement_theorem_verified;
  out.hetero_speculative_gap = au.hetero_prior_disagreement;
  out.flat_dim_H0 = sh_flat.dim_H0;
  out.flat_dim_H1 = sh_flat.dim_H1;
  out.twisted_dim_H0 = sh_tw.dim_H0;
  out.twisted_dim_H1 = sh_tw.dim_H1;
  out.euler_poincare_residual = sh_tw.euler_poincare_residual;
  out.twisted_frustration_energy = sh_tw.frustration_energy;
  out.koopman_recovery_err = kp.matrix_recovery_error;
  out.koopman_pred_err = kp.multi_step_prediction_err;
  out.koopman_exact_closure = kp.exact_closure_verified;
  out.steps = kp.steps;
  out.true_macro_x2 = kp.true_x2_curve;
  out.koopman_macro_x2 = kp.koopman_x2_curve;
  return out;
}

}  // namespace economics::aumann_sheaf_markets

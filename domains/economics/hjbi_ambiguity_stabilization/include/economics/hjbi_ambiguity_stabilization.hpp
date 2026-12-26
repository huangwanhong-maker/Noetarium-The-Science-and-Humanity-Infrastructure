#pragma once

// economics::hjbi_ambiguity_stabilization — Macro-Financial Stabilization Under Knightian
// Ambiguity (Hansen-Sargent HJBI Differential Game) & Hopf-Cole Liquidity Regime Control.
// Pure header-only C++20, zero I/O.

#include "klimax/hjbi_stochastic_duality.hpp"

#include <vector>

namespace economics::hjbi_ambiguity_stabilization {

struct MacroAmbiguityReport {
  klimax::hjbi_stochastic_duality::HjbiRiccatiReport macro_hjbi;
  klimax::hjbi_stochastic_duality::HjbiRiccatiReport breakdown_probe;
  klimax::hjbi_stochastic_duality::HopfColeDualityReport liquidity_hopf_cole;
  bool robust_control_stabilizes = false;
  bool ambiguity_breakdown_detected = false;
  bool liquidity_duality_exact = false;
};

[[nodiscard]] inline MacroAmbiguityReport audit_macro_ambiguity_stabilization(
    double macro_drift_a = 0.50,
    double policy_leverage_b = 1.00,
    double shock_loading_d = 1.00,
    double gamma_robust = 1.50,
    double kl_temperature = 1.20) {
  MacroAmbiguityReport rep;
  rep.macro_hjbi = klimax::hjbi_stochastic_duality::solve_hjbi_riccati(
      macro_drift_a, policy_leverage_b, shock_loading_d, 2.0, 1.0, gamma_robust);
  rep.breakdown_probe = klimax::hjbi_stochastic_duality::solve_hjbi_riccati(
      macro_drift_a, policy_leverage_b, shock_loading_d, 2.0, 1.0,
      0.85 * rep.macro_hjbi.gamma_crit);

  // 3-regime macro liquidity Markov chain: {0: Calm, 1: Tightening, 2: Stress}
  const std::vector<std::vector<double>> p0 = {
      {0.60, 0.30, 0.10},
      {0.20, 0.50, 0.30},
      {0.10, 0.25, 0.65},
  };
  const std::vector<double> stage_loss = {0.20, 0.80, 2.50};
  const std::vector<double> terminal_loss = {0.0, 1.50, 4.00};
  rep.liquidity_hopf_cole = klimax::hjbi_stochastic_duality::solve_hopf_cole_lmdp(
      p0, stage_loss, terminal_loss, kl_temperature, 6);

  rep.robust_control_stabilizes =
      (rep.macro_hjbi.stabilizing_exists && rep.macro_hjbi.closed_loop_drift < 0.0);
  rep.ambiguity_breakdown_detected = !rep.breakdown_probe.stabilizing_exists;
  rep.liquidity_duality_exact = rep.liquidity_hopf_cole.duality_verified;
  return rep;
}

}  // namespace economics::hjbi_ambiguity_stabilization

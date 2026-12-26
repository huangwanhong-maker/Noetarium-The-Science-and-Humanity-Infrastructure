#pragma once

// economics::cvar_tail_coherence — Systemic Banking Capital Adequacy Auditing VaR
// Subadditivity Failure Versus Artzner-Coherent Rockafellar-Uryasev CVaR Diversification.
// Pure header-only C++20, zero I/O.

#include "phainein/coherent_cvar_duality.hpp"

namespace economics::cvar_tail_coherence {

struct SystemicTailRiskReport {
  phainein::coherent_cvar_duality::CoherentRiskAuditReport bond_portfolio;
  double diversification_pct_saved = 0.0;
  bool tail_coherence_certified = false;
};

[[nodiscard]] inline SystemicTailRiskReport audit_systemic_tail_coherence(
    double confidence_alpha = 0.95,
    double default_prob = 0.04,
    double bond_face = 100.0) {
  SystemicTailRiskReport rep;
  rep.bond_portfolio = phainein::coherent_cvar_duality::audit_var_vs_cvar_subadditivity(
      confidence_alpha, default_prob, bond_face);
  if (rep.bond_portfolio.cvar_single > 1e-12) {
    rep.diversification_pct_saved =
        rep.bond_portfolio.cvar_diversification_gain / (2.0 * rep.bond_portfolio.cvar_single);
  }
  rep.tail_coherence_certified = (rep.bond_portfolio.cvar_coherence_certified &&
                                  rep.bond_portfolio.var_violates_subadditivity);
  return rep;
}

}  // namespace economics::cvar_tail_coherence

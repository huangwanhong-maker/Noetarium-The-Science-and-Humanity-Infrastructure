#pragma once

// economics::financial_second_law_impact — Stochastic Thermodynamics of Market Execution:
// Financial Second Law No-Round-Trip-Arbitrage Audit (arXiv:2512.03123) Paired with
// Exact Almgren-Chriss Optimal Portfolio Liquidation.
// Pure header-only C++20, zero I/O.

#include "klimax/price_impact_second_law.hpp"

namespace economics::financial_second_law_impact {

struct MarketExecutionThermoReport {
  klimax::price_impact_second_law::FinancialSecondLawReport second_law;
  klimax::price_impact_second_law::AlmgrenChrissReport liquidation;
  double twap_savings_pct = 0.0;
  bool execution_thermo_certified = false;
};

[[nodiscard]] inline MarketExecutionThermoReport audit_market_execution_thermo(
    double decay_rho = 0.60,
    double risk_aversion_lam = 4.0,
    double volatility_sigma = 0.50) {
  MarketExecutionThermoReport rep;
  rep.second_law = klimax::price_impact_second_law::audit_financial_second_law(decay_rho, 0.10);
  rep.liquidation = klimax::price_impact_second_law::solve_almgren_chriss_execution(
      10.0, 1.0, 1.0, risk_aversion_lam, volatility_sigma);
  if (rep.liquidation.twap_cost > 1e-12) {
    rep.twap_savings_pct = rep.liquidation.optimal_savings / rep.liquidation.twap_cost;
  }
  rep.execution_thermo_certified = (rep.second_law.financial_second_law_holds &&
                                    rep.second_law.non_pd_manipulation_witnessed &&
                                    rep.liquidation.almgren_chriss_certified);
  return rep;
}

}  // namespace economics::financial_second_law_impact

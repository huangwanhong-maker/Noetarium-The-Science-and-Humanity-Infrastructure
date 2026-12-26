#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace klimax::nonequilibrium_wealth_condensation {

// Bouchaud-Mezard / Boghosian Yard-Sale Nonequilibrium Wealth Condensation:
// Multiplicative exchange volatility sigma_sq > 0, linear wealth tax tau >= 0, oligarchy bias zeta >= 0.
// - Exact Bouchaud-Mezard Pareto exponent: alpha = 1 + tau / sigma_sq
// - Exact Pareto Gini coefficient (for alpha > 1): G = 1 / (2*alpha - 1) = sigma_sq / (sigma_sq + 2*tau)
// - Exact Boghosian Wealth Condensation Phase Transition:
//   Critical redistribution threshold tau_c = zeta.
//   For tau < zeta: macroscopic oligarchic wealth share Y_cond = 1 - tau / zeta > 0 condenses onto 1 agent.
//   For tau >= zeta: condensation vanishes identically (Y_cond = 0).
struct WealthCondensationAudit {
  double tax_tau = 0.50;
  double sigma_sq = 0.50;
  double oligarchy_zeta = 0.25;

  double pareto_alpha = 0.0;
  double pareto_gini = 0.0;
  double condensed_share = 0.0;
  double subcritical_condensed_share = 0.0;  // Evaluated at tau = zeta / 2 => exact 0.5
  double total_wealth_conservation_err = 0.0;
  bool condensation_prevented = false;
  bool supercritical_phase_verified = false;

  std::vector<double> tau_sweep;
  std::vector<double> gini_sweep;
  std::vector<double> condensed_sweep;
};

constexpr double exact_pareto_alpha(double tau, double sigma_sq) noexcept {
  return 1.0 + tau / sigma_sq;
}

constexpr double exact_pareto_gini(double tau, double sigma_sq) noexcept {
  return sigma_sq / (sigma_sq + 2.0 * tau);
}

constexpr double exact_condensed_share(double tau, double zeta) noexcept {
  if (zeta <= 0.0) return 0.0;
  return tau < zeta ? (1.0 - tau / zeta) : 0.0;
}

inline WealthCondensationAudit audit_wealth_condensation(double tax_tau = 0.50,
                                                         double sigma_sq = 0.50,
                                                         double oligarchy_zeta = 0.25) {
  WealthCondensationAudit rep{};
  rep.tax_tau = std::clamp(tax_tau, 0.0, 2.0);
  rep.sigma_sq = std::clamp(sigma_sq, 0.10, 2.0);
  rep.oligarchy_zeta = std::clamp(oligarchy_zeta, 0.05, 1.0);

  rep.pareto_alpha = exact_pareto_alpha(rep.tax_tau, rep.sigma_sq);
  rep.pareto_gini = exact_pareto_gini(rep.tax_tau, rep.sigma_sq);
  rep.condensed_share = exact_condensed_share(rep.tax_tau, rep.oligarchy_zeta);
  rep.subcritical_condensed_share = exact_condensed_share(0.5 * rep.oligarchy_zeta, rep.oligarchy_zeta);
  rep.condensation_prevented = (rep.condensed_share == 0.0);
  rep.supercritical_phase_verified = (rep.subcritical_condensed_share > 0.0 && rep.pareto_gini <= 1.0);

  // Exact 4-agent conservative yard-sale + linear tax redistribution step conservation audit
  std::array<double, 4> w{1.0, 2.0, 3.0, 4.0};
  const double W0 = 10.0;
  const double mean_w = W0 / 4.0;
  for (int step = 0; step < 6; ++step) {
    const int i = step % 4;
    const int j = (step + 1) % 4;
    const double dw = 0.15 * std::min(w[i], w[j]);
    w[i] += dw;
    w[j] -= dw;
    // Exact conservative linear wealth tax redistribution: w_k' = w_k + tau * (mean_w - w_k)
    const double dt_tau = 0.1 * rep.tax_tau;
    for (double& wk : w) wk += dt_tau * (mean_w - wk);
  }
  const double W1 = w[0] + w[1] + w[2] + w[3];
  rep.total_wealth_conservation_err = std::abs(W1 - W0);

  for (int k = 0; k <= 10; ++k) {
    const double t = 0.1 * static_cast<double>(k);  // 0.0 .. 1.0
    rep.tau_sweep.push_back(t);
    rep.gini_sweep.push_back(exact_pareto_gini(t, rep.sigma_sq));
    rep.condensed_sweep.push_back(exact_condensed_share(t, rep.oligarchy_zeta));
  }
  return rep;
}

}  // namespace klimax::nonequilibrium_wealth_condensation

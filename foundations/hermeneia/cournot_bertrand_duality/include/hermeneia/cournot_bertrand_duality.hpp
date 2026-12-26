#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace hermeneia::cournot_bertrand_duality {

// Singh-Vives (1984) Exact Cournot-Bertrand Differentiated Oligopoly Duality & Reversal Theorem:
// Symmetric duopoly, inverse demand p_i = a - q_i - gamma*q_j, net market size M = a - c > 0, gamma in (-0.8, 0.8).
// - Cournot (quantity): q_C = M/(2+g), p_C - c = M/(2+g), pi_C = M^2 / (2+g)^2.
// - Bertrand (price):   p_B - c = M*(1-g)/(2-g), q_B = M/((1+g)*(2-g)), pi_B = M^2*(1-g)/((1+g)*(2-g)^2).
// Exact Singh-Vives Algebraic Identities:
//   1. Price gap:    p_C - p_B = M * g^2 / (4 - g^2) >= 0 (Bertrand ALWAYS has lower or equal price!)
//   2. Quantity gap: q_B - q_C = M * g^2 / ((1 + g) * (4 - g^2)) >= 0 (Bertrand ALWAYS has higher output!)
//   3. Profit gap:   pi_C - pi_B = 2 * M^2 * g^3 / ((1 + g) * (4 - g^2)^2)!
//      * Substitutes (g > 0): pi_C > pi_B (Cournot more profitable for firms)
//      * Complements (g < 0): pi_B > pi_C (EXACT PROFIT REVERSAL: Bertrand Pareto-dominates Cournot for BOTH firms & consumers!)
struct CournotBertrandAudit {
  double market_M = 12.0;
  double gamma = 0.50;

  double cournot_q = 0.0;
  double cournot_margin = 0.0;
  double cournot_profit = 0.0;
  double bertrand_q = 0.0;
  double bertrand_margin = 0.0;
  double bertrand_profit = 0.0;
  double price_gap_C_minus_B = 0.0;
  double profit_gap_C_minus_B = 0.0;
  double singh_vives_identity_err = 0.0;
  bool complements_reversal = false;
  bool duality_certified = false;

  std::vector<double> gamma_sweep;
  std::vector<double> cournot_pi_sweep;
  std::vector<double> bertrand_pi_sweep;
};

inline CournotBertrandAudit audit_cournot_bertrand(double market_M = 12.0, double gamma = 0.50) {
  CournotBertrandAudit rep{};
  rep.market_M = std::clamp(market_M, 2.0, 40.0);
  rep.gamma = std::clamp(gamma, -0.75, 0.75);
  const double M = rep.market_M;
  const double g = rep.gamma;

  rep.cournot_q = M / (2.0 + g);
  rep.cournot_margin = M / (2.0 + g);
  rep.cournot_profit = (M * M) / ((2.0 + g) * (2.0 + g));

  rep.bertrand_margin = M * (1.0 - g) / (2.0 - g);
  rep.bertrand_q = M / ((1.0 + g) * (2.0 - g));
  rep.bertrand_profit = rep.bertrand_margin * rep.bertrand_q;

  rep.price_gap_C_minus_B = rep.cournot_margin - rep.bertrand_margin;
  rep.profit_gap_C_minus_B = rep.cournot_profit - rep.bertrand_profit;
  const double closed_profit_gap = (2.0 * M * M * g * g * g) / ((1.0 + g) * (4.0 - g * g) * (4.0 - g * g));
  rep.singh_vives_identity_err = std::abs(rep.profit_gap_C_minus_B - closed_profit_gap);
  rep.complements_reversal = (g < -1e-12 && rep.bertrand_profit > rep.cournot_profit);
  rep.duality_certified =
      (rep.singh_vives_identity_err < 1e-12 && rep.price_gap_C_minus_B >= -1e-14 &&
       rep.bertrand_q >= rep.cournot_q - 1e-14);

  for (int i = -6; i <= 6; ++i) {
    const double gi = 0.1 * static_cast<double>(i);  // -0.6 .. +0.6
    rep.gamma_sweep.push_back(gi);
    rep.cournot_pi_sweep.push_back((M * M) / ((2.0 + gi) * (2.0 + gi)));
    rep.bertrand_pi_sweep.push_back((M * M * (1.0 - gi)) / ((1.0 + gi) * (2.0 - gi) * (2.0 - gi)));
  }
  return rep;
}

}  // namespace hermeneia::cournot_bertrand_duality

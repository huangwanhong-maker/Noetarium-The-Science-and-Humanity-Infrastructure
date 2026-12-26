#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::akerlof_lemons_unraveling {

// Exact Akerlof (1970) Market for Lemons Adverse-Selection Phase Transition:
//   Quality q ~ Uniform[q_min, q_max] (with q_min >= 0, q_max > q_min).
//   Seller reservation value = q; Buyer valuation = alpha * q (gains from trade alpha > 1).
//   At market price p, sellers with q <= p enter; conditional average quality is E[q | q <= p] = (q_min + p)/2.
//   Buyer willingness to pay = alpha * (q_min + p) / 2.
//   Equilibrium condition p <= alpha * (q_min + p) / 2:
//     - When q_min == 0 (classic Akerlof [0, 1] continuum):
//         * alpha < 2:  EXACT TOTAL UNRAVELING (only p* = 0 survives, 0% trade, 100% DWL!)
//         * alpha >= 2: FULL-TRADE EQUILIBRIUM (p* = q_max, 100% trade!)
//       with exact critical phase transition at alpha_c = 2.0!
//     - When q_min > 0 (quality floor q_min in (0, 1) on [q_min, 1]):
//         * For alpha < 2: partial-trade fixed point p*(alpha) = min(1, (alpha * q_min) / (2 - alpha))!
//         * Full-trade threshold drops smoothly to alpha_full = 2 / (1 + q_min)!
//         * Iterated unraveling map p_{k+1} = min(1, alpha * (q_min + p_k) / 2) contracts geometrically at rate alpha/2!

struct LemonsParams {
  double buyer_mult_alpha{1.5}; // buyer-to-seller value ratio alpha in [1.05, 2.8]
  double quality_floor_q0{0.2}; // minimum quality q_min in [0.0, 0.5] (max quality = 1.0)
};

struct LemonsResult {
  double buyer_mult_alpha{0.0};
  double quality_floor_q0{0.0};
  double full_trade_alpha_c{0.0};   // 2 / (1 + q0)
  double eq_cutoff_p{0.0};          // equilibrium highest traded quality p* in [q0, 1]
  double traded_fraction{0.0};      // (p* - q0) / (1 - q0) in [0, 1]
  double first_best_welfare{0.0};   // (alpha - 1) * (1 + q0) / 2
  double eq_welfare{0.0};           // (alpha - 1) * ((p*^2 - q0^2) / (2*(1 - q0)))
  double adverse_sel_dwl{0.0};      // first_best_welfare - eq_welfare >= 0
  double welfare_efficiency{0.0};   // eq_welfare / first_best_welfare
  double fixed_point_err{0.0};      // |p* - min(1, alpha*(q0 + p*)/2)|
  double iter_conv_err{0.0};        // |p_iter(60) - p*|
  bool complete_collapse{false};    // traded_fraction == 0
  bool full_trade_achieved{false};  // traded_fraction == 1
  std::vector<double> alpha_sweep;
  std::vector<double> traded_frac_sweep;
  std::vector<double> efficiency_sweep;
  bool certified{false};
};

inline double solve_lemons_cutoff(double alpha, double q0) noexcept {
  if (alpha >= 2.0 / (1.0 + q0) - 1e-15) return 1.0;
  if (q0 <= 1e-15) return 0.0;
  return std::clamp((alpha * q0) / (2.0 - alpha), q0, 1.0);
}

inline LemonsResult analyze_lemons_market(const LemonsParams& p) {
  LemonsResult r{};
  const double alpha = std::clamp(p.buyer_mult_alpha, 1.05, 2.80);
  const double q0 = std::clamp(p.quality_floor_q0, 0.0, 0.50);

  r.buyer_mult_alpha = alpha;
  r.quality_floor_q0 = q0;
  r.full_trade_alpha_c = 2.0 / (1.0 + q0);

  r.eq_cutoff_p = solve_lemons_cutoff(alpha, q0);
  r.traded_fraction = (r.eq_cutoff_p - q0) / (1.0 - q0);

  // First-best gains from trade = E[(alpha - 1)*q] = (alpha - 1) * (1 + q0)/2
  r.first_best_welfare = (alpha - 1.0) * 0.5 * (1.0 + q0);
  // Equilibrium gains from trade = integral_{q0}^{p*} (alpha - 1)*q / (1 - q0) dq
  r.eq_welfare = (alpha - 1.0) * (r.eq_cutoff_p * r.eq_cutoff_p - q0 * q0) / (2.0 * (1.0 - q0));
  r.adverse_sel_dwl = r.first_best_welfare - r.eq_welfare;
  r.welfare_efficiency = r.eq_welfare / r.first_best_welfare;

  const double wtp_at_p = alpha * 0.5 * (q0 + r.eq_cutoff_p);
  const double map_val = std::min(1.0, wtp_at_p);
  r.fixed_point_err = (r.eq_cutoff_p >= 1.0 - 1e-12)
      ? std::max(0.0, 1.0 - wtp_at_p)
      : std::abs(r.eq_cutoff_p - map_val);

  // Explicit iterative unraveling starting from full market p_0 = 1.0
  double pk = 1.0;
  for (int k = 0; k < 300; ++k) {
    pk = std::min(1.0, alpha * 0.5 * (q0 + pk));
    if (pk < q0) pk = q0;
  }
  r.iter_conv_err = std::abs(pk - r.eq_cutoff_p);

  r.complete_collapse = (r.traded_fraction < 1e-12);
  r.full_trade_achieved = (r.traded_fraction > 1.0 - 1e-12);

  // 15-point buyer valuation sweep across alpha in [1.1, 2.5]
  r.alpha_sweep.reserve(15);
  r.traded_frac_sweep.reserve(15);
  r.efficiency_sweep.reserve(15);
  for (int i = 0; i < 15; ++i) {
    const double ai = 1.1 + 0.1 * static_cast<double>(i);
    const double pi = solve_lemons_cutoff(ai, q0);
    const double tf = (pi - q0) / (1.0 - q0);
    const double ef = (pi * pi - q0 * q0) / (1.0 - q0 * q0);
    r.alpha_sweep.push_back(ai);
    r.traded_frac_sweep.push_back(tf);
    r.efficiency_sweep.push_back(ef);
  }

  r.certified = (r.fixed_point_err < 1e-12) &&
                (r.iter_conv_err < 1e-6) &&
                (r.adverse_sel_dwl >= -1e-12) &&
                (r.welfare_efficiency >= -1e-12 && r.welfare_efficiency <= 1.0 + 1e-12);
  return r;
}

} // namespace hermeneia::akerlof_lemons_unraveling

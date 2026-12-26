#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::tiebout_fiscal_sorting {

// Exact Tiebout (1956) Foot-Voting Fiscal Sorting vs Unified Samuelson Jurisdiction:
//   Two equal-mass citizen groups with public-good preferences theta_H >= theta_L > 0,
//   utility u_i(G, t) = theta_i * ln(G) - t, per-capita public-good cost c * G (c > 0):
//   - Unified mixed city (equal tax t = c*G): Samuelson optimum G_mix = (theta_H + theta_L) / (2 c)
//   - Tiebout sorted towns: Town H chooses G_H = theta_H / c, Town L chooses G_L = theta_L / c
//   - EXACT PARETO IMPROVEMENT FOR BOTH GROUPS:
//       du_H = theta_H * ln(2*theta_H / (theta_H + theta_L)) - (theta_H - theta_L)/2  >= 0!
//       du_L = theta_L * ln(2*theta_L / (theta_H + theta_L)) + (theta_H - theta_L)/2  >= 0!
//   - EXACT AGGREGATE TIEBOUT SORTING WELFARE GAIN == KL DIVERGENCE IDENTITY:
//       dW_Tiebout = (du_H + du_L)/2 = ((theta_H + theta_L)/2) * D_KL( (p_H, p_L) || (1/2, 1/2) ) >= 0!
//     where p_H = theta_H / (theta_H + theta_L), p_L = theta_L / (theta_H + theta_L)!

struct TieboutParams {
  double taste_high{12.0}; // high-demand public-good taste theta_H
  double taste_low{4.0};   // low-demand public-good taste theta_L
  double unit_cost_c{1.0}; // marginal cost c > 0
};

struct TieboutResult {
  double taste_high{0.0};
  double taste_low{0.0};
  double unit_cost_c{0.0};
  double G_mixed{0.0};            // (tH + tL) / (2 c)
  double G_sorted_H{0.0};         // tH / c
  double G_sorted_L{0.0};         // tL / c
  double gain_high_type{0.0};     // u_H(sorted) - u_H(mixed) >= 0
  double gain_low_type{0.0};      // u_L(sorted) - u_L(mixed) >= 0
  double avg_sorting_gain{0.0};   // (du_H + du_L) / 2
  double kl_formula_gain{0.0};    // theta_bar * D_KL(p_theta || Unif)
  double kl_identity_err{0.0};    // |avg_sorting_gain - kl_formula_gain|
  double samuelson_mixed_err{0.0};// |0.5*(tH/G_mix + tL/G_mix) - c|
  bool strict_pareto_gain{false}; // both types gain strictly when tH > tL
  std::vector<double> tH_sweep;
  std::vector<double> gain_H_sweep;
  std::vector<double> gain_L_sweep;
  std::vector<double> avg_gain_sweep;
  bool certified{false};
};

inline TieboutResult analyze_tiebout_sorting(const TieboutParams& p) {
  TieboutResult r{};
  const double tL = std::clamp(p.taste_low, 1.0, 20.0);
  const double tH = std::max(tL, std::clamp(p.taste_high, 1.0, 40.0));
  const double c = std::clamp(p.unit_cost_c, 0.25, 10.0);

  r.taste_high = tH;
  r.taste_low = tL;
  r.unit_cost_c = c;

  const double tbar = 0.5 * (tH + tL);
  r.G_mixed = tbar / c;
  r.G_sorted_H = tH / c;
  r.G_sorted_L = tL / c;

  const double uH_mix = tH * std::log(r.G_mixed) - c * r.G_mixed;
  const double uL_mix = tL * std::log(r.G_mixed) - c * r.G_mixed;
  const double uH_sort = tH * std::log(r.G_sorted_H) - c * r.G_sorted_H;
  const double uL_sort = tL * std::log(r.G_sorted_L) - c * r.G_sorted_L;

  r.gain_high_type = uH_sort - uH_mix;
  r.gain_low_type = uL_sort - uL_mix;
  r.avg_sorting_gain = 0.5 * (r.gain_high_type + r.gain_low_type);

  // Exact KL identity: tbar * [ pH ln(2 pH) + pL ln(2 pL) ]
  const double pH = tH / (tH + tL);
  const double pL = tL / (tH + tL);
  const double kl = pH * std::log(2.0 * pH) + pL * std::log(2.0 * pL);
  r.kl_formula_gain = tbar * kl;
  r.kl_identity_err = std::abs(r.avg_sorting_gain - r.kl_formula_gain);

  // Exact Samuelson condition for mixed city: average MRS == marginal cost c
  r.samuelson_mixed_err = std::abs(0.5 * (tH / r.G_mixed + tL / r.G_mixed) - c);
  r.strict_pareto_gain = (tH == tL)
      ? (std::abs(r.gain_high_type) < 1e-12 && std::abs(r.gain_low_type) < 1e-12)
      : (r.gain_high_type > 0.0 && r.gain_low_type > 0.0);

  // 13-point preference heterogeneity sweep tH in [tL, tL + 18]
  r.tH_sweep.reserve(13);
  r.gain_H_sweep.reserve(13);
  r.gain_L_sweep.reserve(13);
  r.avg_gain_sweep.reserve(13);
  for (int i = 0; i <= 12; ++i) {
    const double th_i = tL + 1.5 * static_cast<double>(i);
    const double tb_i = 0.5 * (th_i + tL);
    const double dH = th_i * std::log(th_i / tb_i) - (th_i - tb_i);
    const double dL = tL * std::log(tL / tb_i) - (tL - tb_i);
    r.tH_sweep.push_back(th_i);
    r.gain_H_sweep.push_back(dH);
    r.gain_L_sweep.push_back(dL);
    r.avg_gain_sweep.push_back(0.5 * (dH + dL));
  }

  r.certified = r.strict_pareto_gain &&
                (r.kl_identity_err < 1e-12) &&
                (r.samuelson_mixed_err < 1e-13) &&
                (r.avg_sorting_gain >= -1e-14);
  return r;
}

} // namespace hermeneia::tiebout_fiscal_sorting

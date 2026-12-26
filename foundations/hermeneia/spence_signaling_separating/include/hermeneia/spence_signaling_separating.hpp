#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::spence_signaling_separating {

// Michael Spence (1973) Job-Market Signaling & Cho-Kreps (1987) Intuitive Criterion Refinement:
//   - Two productivity types theta_H > theta_L > 0, high-type share lambda in (0, 1)
//   - Single-crossing education cost c(e, theta) = e / theta  (1/theta_H < 1/theta_L)
//   - Separating continuum [e_min, e_max]:
//       e_min = theta_L * (theta_H - theta_L)  (Riley least-cost separating equilibrium!)
//       e_max = theta_H * (theta_H - theta_L)
//       width = (theta_H - theta_L)^2
//   - Cho-Kreps Intuitive Criterion eliminates all e > e_min AND all pooling equilibria,
//     uniquely selecting e* = e_min!
//   - Exact Pareto-Inefficiency Threshold:
//       w_pool - u_H(Riley) == (theta_H - theta_L) * (lambda - (1 - theta_L / theta_H))!
//     Whenever lambda > lambda* = 1 - theta_L / theta_H, pooling strictly Pareto-dominates
//     the unique Cho-Kreps separating equilibrium for BOTH types!

struct SpenceParams {
  double theta_H{10.0};    // high-type productivity
  double theta_L{4.0};     // low-type productivity (< theta_H)
  double high_share_lam{0.7}; // prior share of high types in (0.05, 0.95)
};

struct SpenceResult {
  double theta_H{0.0};
  double theta_L{0.0};
  double high_share_lam{0.0};
  double e_min_riley{0.0};          // theta_L * (theta_H - theta_L)
  double e_max_sep{0.0};            // theta_H * (theta_H - theta_L)
  double sep_interval_width{0.0};   // (theta_H - theta_L)^2
  double u_H_riley{0.0};            // theta_H - e_min / theta_H
  double u_L_riley{0.0};            // theta_L
  double w_pool{0.0};               // lam * theta_H + (1 - lam) * theta_L
  double pareto_threshold_lam{0.0}; // 1 - theta_L / theta_H
  double high_type_pool_gain{0.0};  // w_pool - u_H_riley
  double pareto_factor_err{0.0};    // |high_type_pool_gain - (theta_H - theta_L)*(lam - lam*)|
  double signaling_dwl{0.0};        // lam * (e_min / theta_H)
  double low_ic_binding_err{0.0};   // |(theta_H - e_min / theta_L) - theta_L|
  double cho_kreps_dev_e{0.0};      // midpoint deviation breaking pooling under Intuitive Criterion
  bool single_crossing_holds{false};
  bool pooling_pareto_dominates{false};
  bool cho_kreps_breaks_pooling{false};
  std::vector<double> lam_sweep;
  std::vector<double> w_pool_sweep;
  std::vector<double> u_riley_sweep;
  bool certified{false};
};

inline SpenceResult analyze_spence_signaling(const SpenceParams& p) {
  SpenceResult r{};
  const double tL = std::clamp(p.theta_L, 1.0, 20.0);
  const double tH = std::max(tL + 1.0, std::clamp(p.theta_H, 2.0, 40.0));
  const double lam = std::clamp(p.high_share_lam, 0.05, 0.95);

  r.theta_H = tH;
  r.theta_L = tL;
  r.high_share_lam = lam;

  const double gap = tH - tL;
  r.e_min_riley = tL * gap;
  r.e_max_sep = tH * gap;
  r.sep_interval_width = r.e_max_sep - r.e_min_riley;

  r.u_H_riley = tH - r.e_min_riley / tH;
  r.u_L_riley = tL;
  r.w_pool = lam * tH + (1.0 - lam) * tL;

  r.pareto_threshold_lam = 1.0 - tL / tH;
  r.high_type_pool_gain = r.w_pool - r.u_H_riley;
  const double exact_factor = gap * (lam - r.pareto_threshold_lam);
  r.pareto_factor_err = std::abs(r.high_type_pool_gain - exact_factor);

  r.signaling_dwl = lam * (r.e_min_riley / tH);
  r.low_ic_binding_err = std::abs((tH - r.e_min_riley / tL) - tL);

  r.single_crossing_holds = (1.0 / tH) < (1.0 / tL);
  r.pooling_pareto_dominates = (r.w_pool > r.u_H_riley + 1e-12) && (r.w_pool > r.u_L_riley + 1e-12);

  // Cho-Kreps Intuitive Criterion witness breaking pooling at e=0:
  // Any e' in (tL*(tH - w_pool), tH*(tH - w_pool)) is equilibrium-dominated for Low type
  // (tH - e'/tL < w_pool) yet strictly profitable for High type (tH - e'/tH > w_pool)!
  const double dev_lo = tL * (tH - r.w_pool);
  const double dev_hi = tH * (tH - r.w_pool);
  r.cho_kreps_dev_e = 0.5 * (dev_lo + dev_hi);
  const bool low_loses = (tH - r.cho_kreps_dev_e / tL) < r.w_pool;
  const bool high_gains = (tH - r.cho_kreps_dev_e / tH) > r.w_pool;
  r.cho_kreps_breaks_pooling = low_loses && high_gains;

  // Sweep high-type share lambda across [0.1, 0.9] showing exact crossing at lambda* = 1 - tL/tH
  r.lam_sweep.reserve(17);
  r.w_pool_sweep.reserve(17);
  r.u_riley_sweep.reserve(17);
  for (int i = 0; i <= 16; ++i) {
    const double l = 0.10 + 0.05 * static_cast<double>(i);
    r.lam_sweep.push_back(l);
    r.w_pool_sweep.push_back(l * tH + (1.0 - l) * tL);
    r.u_riley_sweep.push_back(r.u_H_riley);
  }

  r.certified = r.single_crossing_holds &&
                (std::abs(r.sep_interval_width - gap * gap) < 1e-12) &&
                (r.pareto_factor_err < 1e-12) &&
                (r.low_ic_binding_err < 1e-12) &&
                r.cho_kreps_breaks_pooling &&
                (r.signaling_dwl > 0.0);
  return r;
}

} // namespace hermeneia::spence_signaling_separating

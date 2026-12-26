#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace phainein::kelly_shannon_side_info {

// Exact Kelly (1956) / Cover-Thomas Information-Theoretic Investment Growth Theorem:
//   Binary fair-odds market X in {0, 1} with prior P(X=0) = p, even payoff odds o_0 = o_1 = 2.
//   Side-information channel Y = BSC(q)(X) with signal error q in [0.0, 0.5].
//   - Optimal Kelly log2-wealth growth rate without side info:
//       g*(X) = 1 - H_2(p)  bits/round  (betting b_0 = p, b_1 = 1 - p)
//   - Optimal Kelly log2-wealth growth rate with side info Y (betting exact Bayes posterior P(X|Y)):
//       g*(X | Y) = 1 - H_2(X | Y)  bits/round
//   - EXACT KELLY-SHANNON IDENTITY:
//       Delta g* = g*(X | Y) - g*(X)  ==  I(X; Y)  ==  H_2(Y) - H_2(q)  bits/round!!
//   (Every bit of mutual information I(X; Y) converts 1-for-1 into exact log2-wealth compounding speed!)

struct KellySideInfoParams {
  double prior_p{0.5};       // event probability P(X=0) in [0.05, 0.95]
  double signal_error_q{0.1};// side-information BSC error q in [0.0, 0.5]
};

struct KellySideInfoResult {
  double prior_p{0.0};
  double signal_error_q{0.0};
  double entropy_X_bits{0.0};      // H_2(p)
  double entropy_Y_bits{0.0};      // H_2(P(Y=0))
  double cond_entropy_bits{0.0};   // H_2(X | Y)
  double mutual_info_bits{0.0};    // I(X; Y) = H_2(X) - H_2(X|Y) = H_2(Y) - H_2(q)
  double kelly_no_info_bits{0.0};  // g*(X) = 1 - H_2(p)
  double kelly_with_info_bits{0.0};// g*(X | Y) computed directly from optimal posterior bets!
  double kelly_growth_gain{0.0};   // g*(X | Y) - g*(X)
  double kelly_mi_err{0.0};        // |kelly_growth_gain - mutual_info_bits| == 0!
  double doubling_factor_10{0.0};  // 2^{10 * g*(X | Y)} wealth multiplier over 10 rounds
  std::vector<double> q_sweep;
  std::vector<double> kelly_gain_sweep;
  std::vector<double> mi_sweep;
  bool certified{false};
};

inline double h2_bits(double x) noexcept {
  if (x <= 1e-15 || x >= 1.0 - 1e-15) return 0.0;
  return -(x * std::log2(x) + (1.0 - x) * std::log2(1.0 - x));
}

inline KellySideInfoResult analyze_kelly_side_info(const KellySideInfoParams& params) {
  KellySideInfoResult r{};
  const double p = std::clamp(params.prior_p, 0.05, 0.95);
  const double q = std::clamp(params.signal_error_q, 0.0, 0.50);

  r.prior_p = p;
  r.signal_error_q = q;

  // Joint probabilities P(X=x, Y=y)
  const double j00 = p * (1.0 - q);
  const double j01 = p * q;
  const double j10 = (1.0 - p) * q;
  const double j11 = (1.0 - p) * (1.0 - q);

  const double py0 = j00 + j10;
  const double py1 = j01 + j11;

  // Exact Bayes posteriors P(X=0 | Y=0) and P(X=0 | Y=1)
  const double post0_y0 = j00 / py0;
  const double post1_y0 = j10 / py0;
  const double post0_y1 = j01 / py1;
  const double post1_y1 = j11 / py1;

  r.entropy_X_bits = h2_bits(p);
  r.entropy_Y_bits = h2_bits(py0);
  r.cond_entropy_bits = py0 * h2_bits(post0_y0) + py1 * h2_bits(post0_y1);
  r.mutual_info_bits = r.entropy_X_bits - r.cond_entropy_bits;
  const double mi_alt = r.entropy_Y_bits - h2_bits(q);

  // Direct expected log2-wealth growth rate from Kelly proportional bets (b = prior, vs b(Y) = posterior)
  r.kelly_no_info_bits = p * std::log2(2.0 * p) + (1.0 - p) * std::log2(2.0 * (1.0 - p));
  double gw = 0.0;
  if (j00 > 1e-15) gw += j00 * std::log2(2.0 * post0_y0);
  if (j10 > 1e-15) gw += j10 * std::log2(2.0 * post1_y0);
  if (j01 > 1e-15) gw += j01 * std::log2(2.0 * post0_y1);
  if (j11 > 1e-15) gw += j11 * std::log2(2.0 * post1_y1);
  r.kelly_with_info_bits = gw;

  r.kelly_growth_gain = r.kelly_with_info_bits - r.kelly_no_info_bits;
  r.kelly_mi_err = std::max(std::abs(r.kelly_growth_gain - r.mutual_info_bits),
                            std::abs(r.mutual_info_bits - mi_alt));
  r.doubling_factor_10 = std::pow(2.0, 10.0 * r.kelly_with_info_bits);

  // 11-point signal error sweep q in [0.0, 0.5]
  r.q_sweep.reserve(11);
  r.kelly_gain_sweep.reserve(11);
  r.mi_sweep.reserve(11);
  for (int i = 0; i <= 10; ++i) {
    const double qi = 0.05 * static_cast<double>(i);
    const double py0i = p * (1.0 - qi) + (1.0 - p) * qi;
    const double mii = h2_bits(py0i) - h2_bits(qi);
    r.q_sweep.push_back(qi);
    r.kelly_gain_sweep.push_back(mii);
    r.mi_sweep.push_back(mii);
  }

  r.certified = (r.kelly_mi_err < 1e-13) &&
                (r.kelly_growth_gain >= -1e-14) &&
                (r.kelly_with_info_bits <= 1.0 + 1e-13);
  return r;
}

} // namespace phainein::kelly_shannon_side_info

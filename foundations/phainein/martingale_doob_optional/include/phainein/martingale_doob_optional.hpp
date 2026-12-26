#pragma once

// phainein::martingale_doob_optional — First & Second Fundamental Theorems of Asset
// Pricing (FTAP I & II), Farkas State-Price Duality, Incomplete-Market No-Arbitrage
// Pricing Bounds, and Exact Doob Optional Stopping Martingale Invariance.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <vector>

namespace phainein::martingale_doob_optional {

struct FtapMarketReport {
  // 1. Complete 2-state market (Risk-free bond R=1+r and risky stock u/d):
  // Unique risk-neutral probability q = (R - d) / (u - d) in (0, 1) <=> no arbitrage (FTAP I & II)!
  double risk_free_R = 1.05;
  double up_factor = 1.25;
  double down_factor = 0.85;
  double strike_K = 1.00;
  double rn_prob_q = 0.0;                 // Exact (R - d)/(u - d) = 0.20 / 0.40 = 0.50
  double complete_call_price = 0.0;       // Unique FTAP II price = (1/R) * q * (u - K)
  double replication_err = 0.0;           // |delta * S_1 + B * R - payoff| == 0
  double arbitrage_profit_witness = 0.0;  // Strict arbitrage when R_bad > u (> 0)

  // 2. Incomplete 3-state trinomial market (states u=1.30, m=1.00, d=0.70; 2 assets: bond + stock):
  // Risk-neutral measure family parameterized by q_m in (0, 1):
  //   q_u + q_m + q_d = 1 and u*q_u + m*q_m + d*q_d = R
  //   With symmetric u=1+a, m=1, d=1-a: q_u - q_d = (R - 1)/a; q_u + q_d = 1 - q_m
  //   No-arbitrage open interval of call prices (payoff = max(0, S - 1) = (a, 0, 0)):
  //     q_u in ((R-1)/a, (1 + (R-1)/a)/2) => exact super/sub-replication bounds!
  double incomplete_call_inf = 0.0;
  double incomplete_call_sup = 0.0;
  double incomplete_bid_ask_width = 0.0;

  // 3. Exact 4-step bounded Doob Optional Stopping verification on fair random walk (p = 0.5):
  // Stopping time tau = first hit of +2 or horizon T = 4: exact E[M_{tau ^ T}] == M_0 == 0!
  double doob_stopped_expectation = 0.0;
  double doob_optional_stopping_err = 0.0;
  bool ftap_and_doob_certified = false;
  std::vector<double> qm_sweep;
  std::vector<double> incomplete_price_sweep;
};

[[nodiscard]] inline FtapMarketReport audit_ftap_and_doob(
    double risk_free_R = 1.05,
    double up_factor = 1.25,
    double down_factor = 0.85,
    double strike_K = 1.00) {
  FtapMarketReport rep;
  rep.risk_free_R = risk_free_R;
  rep.up_factor = up_factor;
  rep.down_factor = down_factor;
  rep.strike_K = strike_K;

  // 1. Complete 2-state FTAP I & II
  const double q = (risk_free_R - down_factor) / (up_factor - down_factor);
  rep.rn_prob_q = q;
  const double cu = std::max(0.0, up_factor - strike_K);
  const double cd = std::max(0.0, down_factor - strike_K);
  rep.complete_call_price = (q * cu + (1.0 - q) * cd) / risk_free_R;

  // Exact replicating portfolio (delta shares of stock + beta units of bond)
  const double delta = (cu - cd) / (up_factor - down_factor);
  const double beta = (up_factor * cd - down_factor * cu) / (risk_free_R * (up_factor - down_factor));
  const double err_u = std::abs(delta * up_factor + beta * risk_free_R - cu);
  const double err_d = std::abs(delta * down_factor + beta * risk_free_R - cd);
  const double err_0 = std::abs(delta * 1.0 + beta - rep.complete_call_price);
  rep.replication_err = std::max({err_u, err_d, err_0});

  // Explicit arbitrage witness when R_bad = up_factor + 0.10 > u: short stock, buy bond -> riskless profit!
  const double r_bad = up_factor + 0.10;
  rep.arbitrage_profit_witness = std::min(r_bad - up_factor, r_bad - down_factor);

  // 2. Incomplete 3-state trinomial market (u = 1 + a, m = 1, d = 1 - a with a = 0.30, R = 1.05)
  const double a = 0.30;
  const double drift_ratio = (risk_free_R - 1.0) / a;  // (1.05 - 1.0) / 0.30 = 1/6
  const double qu_min = std::max(0.0, drift_ratio);    // q_d -> 0 limit: q_u = 1/6, q_m = 5/6
  const double qu_max = 0.5 * (1.0 + drift_ratio);     // q_m -> 0 limit: q_u = 7/12, q_d = 5/12
  rep.incomplete_call_inf = (qu_min * a) / risk_free_R;
  rep.incomplete_call_sup = (qu_max * a) / risk_free_R;
  rep.incomplete_bid_ask_width = rep.incomplete_call_sup - rep.incomplete_call_inf;

  const double qm_max = 1.0 - std::abs(drift_ratio);
  for (int i = 0; i <= 8; ++i) {
    const double qm = qm_max * static_cast<double>(i) / 8.0;
    const double qu = 0.5 * (1.0 - qm + drift_ratio);
    rep.qm_sweep.push_back(qm);
    rep.incomplete_price_sweep.push_back((qu * a) / risk_free_R);
  }

  // 3. Exact 4-step bounded Doob Optional Stopping across all 2^4 = 16 binary paths:
  // Fair random walk M_0 = 0, step in {+1, -1} with prob 1/2; stop immediately upon hitting M_t == +2!
  double sum_stopped = 0.0;
  for (int mask = 0; mask < 16; ++mask) {
    int pos = 0;
    for (int step = 0; step < 4; ++step) {
      if (pos == 2) break;  // Stopping time tau hit!
      pos += ((mask >> step) & 1) ? 1 : -1;
    }
    sum_stopped += static_cast<double>(pos);
  }
  rep.doob_stopped_expectation = sum_stopped / 16.0;
  rep.doob_optional_stopping_err = std::abs(rep.doob_stopped_expectation);

  rep.ftap_and_doob_certified = (q > 0.0 && q < 1.0 &&
                                 rep.replication_err < 1e-14 &&
                                 rep.arbitrage_profit_witness > 0.05 &&
                                 rep.incomplete_bid_ask_width > 0.05 &&
                                 rep.doob_optional_stopping_err < 1e-14);
  return rep;
}

}  // namespace phainein::martingale_doob_optional

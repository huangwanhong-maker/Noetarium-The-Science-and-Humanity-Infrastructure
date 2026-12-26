#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace ploke::tropical_bellman_minplus {

// Le Boudec-Thiran Min-Plus Tropical Network Calculus & Pay-Bursts-Only-Once (PBOO) Theorem:
// Token-bucket arrival curve: alpha(t) = b + r*t (t > 0), with burst b > 0, rate r > 0.
// Two tandem rate-latency transit hubs: beta_i(t) = R_i * max(0, t - T_i) with r < min(R_1, R_2).
// - Exact Min-Plus Inf-Convolution Concatenation:
//     (beta_1 (x) beta_2)(t) = min(R_1, R_2) * max(0, t - (T_1 + T_2)).
// - Exact End-to-End Pay-Bursts-Only-Once (PBOO) Worst-Case Delay Bound:
//     D_PBOO = (T_1 + T_2) + b / min(R_1, R_2).
// - Naive Per-Hop Additive Delay Bound (paying burst twice with inflated hop-2 burst b + r*T_1):
//     D_naive = (T_1 + b / R_1) + (T_2 + (b + r*T_1) / R_2) > D_PBOO!
// - Exact Worst-Case End-to-End Backlog Bound:
//     B_max = b + r * (T_1 + T_2).
// Canonical defaults (b=6, r=2, R1=4, T1=1, R2=3, T2=2):
//   D_PBOO = 5.0, B_max = 12.0, D_naive = 43/6, exact PBOO delay saving = 13/6!
struct MinPlusCalculusAudit {
  double burst_b = 6.0;
  double rate_r = 2.0;
  double rate_R1 = 4.0;
  double lat_T1 = 1.0;
  double rate_R2 = 3.0;
  double lat_T2 = 2.0;

  double bottleneck_R = 0.0;      // min(R1, R2) = 3.0
  double total_latency_T = 0.0;   // T1 + T2 = 3.0
  double pboo_delay = 0.0;        // 5.0
  double naive_delay = 0.0;       // 43/6
  double pboo_delay_saving = 0.0; // 13/6 > 0
  double max_backlog = 0.0;       // 12.0
  double inf_conv_grid_err = 0.0; // Numerical min-plus convolution vs closed-form residual == 0
  bool minplus_certified = false;

  std::vector<double> t_sweep;
  std::vector<double> arrival_sweep;
  std::vector<double> service_sweep;
};

inline double rate_latency(double t, double R, double T) noexcept {
  return (t > T) ? (R * (t - T)) : 0.0;
}

inline MinPlusCalculusAudit audit_minplus_calculus(double burst_b = 6.0,
                                                   double rate_r = 2.0,
                                                   double rate_R1 = 4.0,
                                                   double lat_T1 = 1.0,
                                                   double rate_R2 = 3.0,
                                                   double lat_T2 = 2.0) {
  MinPlusCalculusAudit rep{};
  rep.burst_b = std::clamp(burst_b, 1.0, 20.0);
  rep.rate_R1 = std::clamp(rate_R1, 1.5, 12.0);
  rep.rate_R2 = std::clamp(rate_R2, 1.5, 12.0);
  rep.bottleneck_R = std::min(rep.rate_R1, rep.rate_R2);
  rep.rate_r = std::clamp(rate_r, 0.25, rep.bottleneck_R - 0.25);
  rep.lat_T1 = std::clamp(lat_T1, 0.25, 5.0);
  rep.lat_T2 = std::clamp(lat_T2, 0.25, 5.0);

  rep.total_latency_T = rep.lat_T1 + rep.lat_T2;
  rep.pboo_delay = rep.total_latency_T + rep.burst_b / rep.bottleneck_R;
  rep.naive_delay = (rep.lat_T1 + rep.burst_b / rep.rate_R1) +
                    (rep.lat_T2 + (rep.burst_b + rep.rate_r * rep.lat_T1) / rep.rate_R2);
  rep.pboo_delay_saving = rep.naive_delay - rep.pboo_delay;
  rep.max_backlog = rep.burst_b + rep.rate_r * rep.total_latency_T;

  // Verify discrete min-plus inf-convolution (beta_1 (x) beta_2)(t) == bottleneck_R * max(0, t - T_tot):
  double max_err = 0.0;
  for (int ti = 0; ti <= 10; ++ti) {
    const double t = static_cast<double>(ti);
    double best = 1e30;
    const int steps = 40 * std::max(1, ti);
    for (int j = 0; j <= steps; ++j) {
      const double s = t * static_cast<double>(j) / static_cast<double>(steps);
      const double val = rate_latency(s, rep.rate_R1, rep.lat_T1) +
                         rate_latency(t - s, rep.rate_R2, rep.lat_T2);
      best = std::min(best, val);
    }
    // Also evaluate exact breakpoints s in {0, T1, t - T2, t}:
    for (double s : {0.0, rep.lat_T1, t - rep.lat_T2, t}) {
      if (s >= 0.0 && s <= t) {
        best = std::min(best, rate_latency(s, rep.rate_R1, rep.lat_T1) +
                              rate_latency(t - s, rep.rate_R2, rep.lat_T2));
      }
    }
    const double exact = rate_latency(t, rep.bottleneck_R, rep.total_latency_T);
    max_err = std::max(max_err, std::abs(best - exact));
    rep.t_sweep.push_back(t);
    rep.arrival_sweep.push_back(ti == 0 ? 0.0 : (rep.burst_b + rep.rate_r * t));
    rep.service_sweep.push_back(exact);
  }
  rep.inf_conv_grid_err = max_err;
  rep.minplus_certified = (rep.inf_conv_grid_err < 1e-12 && rep.pboo_delay_saving > 0.0);
  return rep;
}

}  // namespace ploke::tropical_bellman_minplus

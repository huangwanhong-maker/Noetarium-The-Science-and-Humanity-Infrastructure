// Industrial ecology material circularity, multi-cycle geometric recycling retention, and
// quality-weighted downcycling cascades. Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact algebraic & geometric-series identities): closed-loop multi-cycle material
//     service-life multiplier 1 / (1 - r) = sum_{k=0}^inf r^k, finite N-cycle retention
//     (1 - r^N) / (1 - r), exact Linear Flow Index bounds LFI in [0, 1], and Ellen MacArthur
//     Material Circularity Indicator MCI in [0, 1] with MCI = 1 iff V = W = 0.
//   - Grade B (standard circular-economy metric): Ellen MacArthur Foundation (2015/2019) MCI
//     utility factor F(X) = 0.9 / X and quality-cascade purity thresholds.

#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace industrial_ecology::circularity {

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("industrial_ecology::circularity: ") + what);
}
}  // namespace detail

// ============================================================================================
// 1. Ellen MacArthur Foundation Material Circularity Indicator (MCI)
// ============================================================================================

struct ProductFlowSpec {
  double total_mass_kg             = 1.0;  // total product mass M > 0
  double recycled_input_frac       = 0.0;  // F_R in [0, 1]
  double reused_input_frac         = 0.0;  // F_U in [0, 1], F_R + F_U <= 1
  double collection_recycle_frac   = 0.0;  // C_R in [0, 1]
  double collection_reuse_frac     = 0.0;  // C_U in [0, 1], C_R + C_U <= 1
  double recycling_efficiency_end  = 0.85; // E_C in (0, 1]: efficiency of end-of-life recycling
  double recycling_efficiency_feed = 0.85; // E_F in (0, 1]: efficiency of producing recycled feedstock
  double utility_factor_X          = 1.0;  // X = (L / L_avg) * (U / U_avg) > 0
};

struct CircularitySummary {
  double virgin_feedstock_kg    = 0.0;  // V = M * (1 - F_R - F_U)
  double unrecoverable_waste_kg = 0.0;  // W = W_0 + (W_F + W_C) / 2
  double linear_flow_index      = 0.0;  // LFI = (V + W) / (2 M + (W_F - W_C)/2) in [0, 1]
  double mci                    = 0.0;  // MCI = max(0, 1 - LFI * (0.9 / X)) in [0, 1]
};

inline CircularitySummary compute_mci(const ProductFlowSpec& s) {
  detail::require(s.total_mass_kg > 0.0 && s.utility_factor_X > 0.0, "positive mass and utility factor");
  detail::require(s.recycled_input_frac >= 0.0 && s.reused_input_frac >= 0.0 &&
                  s.recycled_input_frac + s.reused_input_frac <= 1.0 + 1e-12,
                  "input fractions must be non-negative and sum <= 1");
  detail::require(s.collection_recycle_frac >= 0.0 && s.collection_reuse_frac >= 0.0 &&
                  s.collection_recycle_frac + s.collection_reuse_frac <= 1.0 + 1e-12,
                  "collection fractions must be non-negative and sum <= 1");
  detail::require(s.recycling_efficiency_end > 0.0 && s.recycling_efficiency_end <= 1.0 &&
                  s.recycling_efficiency_feed > 0.0 && s.recycling_efficiency_feed <= 1.0,
                  "recycling efficiencies must lie in (0, 1]");

  const double M = s.total_mass_kg;
  const double V = M * std::max(0.0, 1.0 - s.recycled_input_frac - s.reused_input_frac);
  const double W0 = M * std::max(0.0, 1.0 - s.collection_recycle_frac - s.collection_reuse_frac);
  const double WC = M * (1.0 - s.recycling_efficiency_end) * s.collection_recycle_frac;
  const double WF = M * ((1.0 - s.recycling_efficiency_feed) / s.recycling_efficiency_feed) * s.recycled_input_frac;
  const double W = W0 + 0.5 * (WF + WC);
  const double denom = 2.0 * M + 0.5 * (WF - WC);
  const double lfi = std::clamp((V + W) / denom, 0.0, 1.0);
  const double f_x = 0.9 / s.utility_factor_X;
  const double mci = std::clamp(1.0 - lfi * f_x, 0.0, 1.0);
  return {V, W, lfi, mci};
}

// ============================================================================================
// 2. Multi-Cycle Geometric Recycling Retention & Quality-Weighted Downcycling Cascade
// ============================================================================================

// Closed-loop infinite-horizon expected service lives per unit of primary extraction:
//   L_inf(r) = sum_{k=0}^inf r^k = 1 / (1 - r)   for recycling retention yield r in [0, 1).
inline double infinite_cycle_multiplier(double retention_yield_r) {
  detail::require(retention_yield_r >= 0.0 && retention_yield_r < 1.0, "retention yield must lie in [0, 1)");
  return 1.0 / (1.0 - retention_yield_r);
}

// Exact finite N-cycle cumulative material service (cycles k = 0..N-1): (1 - r^N) / (1 - r).
inline double finite_cycle_service(double retention_yield_r, int num_cycles) {
  detail::require(retention_yield_r >= 0.0 && retention_yield_r <= 1.0 && num_cycles >= 0,
                  "r in [0, 1] and num_cycles >= 0 required");
  if (num_cycles == 0) return 0.0;
  if (std::fabs(1.0 - retention_yield_r) < 1e-12) return static_cast<double>(num_cycles);
  return (1.0 - std::pow(retention_yield_r, num_cycles)) / (1.0 - retention_yield_r);
}

struct DowncyclingCascade {
  std::vector<double> mass_fraction;     // m_k = r^k
  std::vector<double> quality_level;     // q_k = q_0 * gamma^k
  int    usable_cycles            = 0;   // count of cycles with q_k >= q_min
  double total_mass_service       = 0.0; // sum_{k < usable} m_k
  double quality_weighted_service = 0.0; // sum_{k < usable} m_k * q_k
};

// Simulates open-loop material downcycling where each recovery cycle retains mass fraction r in [0, 1)
// and retains technical quality factor gamma in (0, 1], terminating once quality falls below q_min.
inline DowncyclingCascade simulate_downcycling_cascade(double retention_r, double quality_decay_gamma,
                                                       double q0 = 1.0, double q_min = 0.25,
                                                       int max_cycles = 100) {
  detail::require(retention_r >= 0.0 && retention_r < 1.0 &&
                  quality_decay_gamma > 0.0 && quality_decay_gamma <= 1.0 &&
                  q0 > 0.0 && q_min > 0.0 && max_cycles >= 1,
                  "valid cascade parameters required");
  DowncyclingCascade out;
  double m = 1.0;
  double q = q0;
  for (int k = 0; k < max_cycles; ++k) {
    if (q < q_min) break;
    out.mass_fraction.push_back(m);
    out.quality_level.push_back(q);
    out.total_mass_service += m;
    out.quality_weighted_service += m * q;
    out.usable_cycles += 1;
    m *= retention_r;
    q *= quality_decay_gamma;
  }
  return out;
}

}  // namespace industrial_ecology::circularity

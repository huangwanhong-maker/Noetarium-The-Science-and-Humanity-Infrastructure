#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace hermeneia::facility_location_no_money {

// Procaccia-Tennenholtz (2013) & Lu-Sun-Wang-Zhu Approximate Mechanism Design Without Money:
// 4 strategic agents on the real line at sorted locations x0 <= x1 <= x2 <= x3 (canonical (0, 2, 4, 10)):
// 1. 1-Facility Siting (Social Cost = sum_i |y - x_i|):
//    - Median mechanism y = x1 achieves EXACT optimal cost (x3 - x0) + (x2 - x1) (ratio = 1.0)
//      and is strictly strategyproof (zero manipulation gain over all single-agent deviations).
// 2. 2-Facility Siting (Social Cost = sum_i min(|y1 - x_i|, |y2 - x_i|)):
//    - Optimal 2-facility partition puts each facility at a contiguous cluster median:
//      on (0, 2, 4, 10): clusters {0,2,4} (y1=2, cost 4) + {10} (y2=10, cost 0) => OPT_2 = 4.0!
//    - Deterministic Endpoints Mechanism (y1, y2) = (x0, x3): strictly strategyproof!
//      Cost on (0, 2, 4, 10) = 0 + 2 + 4 + 0 = 6.0 => ratio = 3/2 <= n - 2 = 2.0 (worst-case tight at (0,5,5,10): 10/5 = 2.0!).
//    - Randomized Proportional Mechanism (Lu-Sun-Wang-Zhu): pick y1 = x_i uniformly (1/4 each),
//      then pick y2 = x_j with probability |x_j - x_i| / sum_k |x_k - x_i|: strictly strategyproof in expectation!
struct FacilityLocationAudit {
  std::array<double, 4> agents{0.0, 2.0, 4.0, 10.0};

  double one_fac_opt_cost = 0.0;        // 12.0
  double one_fac_median_cost = 0.0;     // 12.0 (exact 1.0 ratio)
  double one_fac_max_manip_gain = 0.0;  // 0.0 exact strategyproofness
  double two_fac_opt_cost = 0.0;        // 4.0
  double two_fac_endpoints_cost = 0.0;  // 6.0
  double two_fac_endpoints_ratio = 0.0; // 1.5 <= n - 2 = 2.0
  double two_fac_prop_expected_cost = 0.0; // Exact rational expected cost of Proportional mechanism
  double two_fac_prop_ratio = 0.0;
  double worst_case_det_bound = 2.0;    // Exact n - 2 = 2.0 tight bound for deterministic SP 2-facility
  bool mechanism_certified = false;

  std::vector<double> x3_sweep;
  std::vector<double> endpoints_ratio_sweep;
  std::vector<double> prop_ratio_sweep;
};

inline double two_fac_cost(const std::array<double, 4>& x, double y1, double y2) noexcept {
  double s = 0.0;
  for (double xi : x) s += std::min(std::abs(xi - y1), std::abs(xi - y2));
  return s;
}

inline double optimal_two_fac(const std::array<double, 4>& x) noexcept {
  // Exact optimum over all 3 contiguous splits {0}|{1,2,3}, {0,1}|{2,3}, {0,1,2}|{3}:
  const double c1 = 0.0 + (x[3] - x[1]);                    // {0} at x0, {1,2,3} at x2
  const double c2 = (x[1] - x[0]) + (x[3] - x[2]);          // {0,1} at x0, {2,3} at x2
  const double c3 = (x[2] - x[0]) + 0.0;                    // {0,1,2} at x1, {3} at x3
  return std::min({c1, c2, c3});
}

inline double proportional_expected_cost(const std::array<double, 4>& x) noexcept {
  double exp_c = 0.0;
  for (int i = 0; i < 4; ++i) {
    double denom = 0.0;
    for (int j = 0; j < 4; ++j) denom += std::abs(x[static_cast<std::size_t>(j)] - x[static_cast<std::size_t>(i)]);
    if (denom <= 1e-15) continue;
    for (int j = 0; j < 4; ++j) {
      const double dij = std::abs(x[static_cast<std::size_t>(j)] - x[static_cast<std::size_t>(i)]);
      if (dij > 0.0) {
        exp_c += 0.25 * (dij / denom) * two_fac_cost(x, x[static_cast<std::size_t>(i)], x[static_cast<std::size_t>(j)]);
      }
    }
  }
  return exp_c;
}

inline FacilityLocationAudit audit_facility_location(double x1 = 2.0, double x2 = 4.0, double x3 = 10.0) {
  FacilityLocationAudit rep{};
  const double a1 = std::clamp(x1, 0.5, 4.5);
  const double a2 = std::clamp(x2, a1, 8.0);
  const double a3 = std::clamp(x3, a2 + 1.0, 20.0);
  rep.agents = {0.0, a1, a2, a3};

  rep.one_fac_opt_cost = (a3 - 0.0) + (a2 - a1);
  rep.one_fac_median_cost = 0.0;
  for (double xi : rep.agents) rep.one_fac_median_cost += std::abs(xi - a1);

  // Verify 1-facility median strategyproofness over candidate misreports for every agent:
  double max_gain = 0.0;
  for (int i = 0; i < 4; ++i) {
    const double true_dist = std::abs(rep.agents[static_cast<std::size_t>(i)] - a1);
    for (double mis : {-5.0, 0.0, a1 - 0.5, a1, a2, a3, a3 + 5.0}) {
      auto fake = rep.agents;
      fake[static_cast<std::size_t>(i)] = mis;
      std::sort(fake.begin(), fake.end());
      const double new_dist = std::abs(rep.agents[static_cast<std::size_t>(i)] - fake[1]);
      max_gain = std::max(max_gain, true_dist - new_dist);
    }
  }
  rep.one_fac_max_manip_gain = max_gain;

  rep.two_fac_opt_cost = optimal_two_fac(rep.agents);
  rep.two_fac_endpoints_cost = two_fac_cost(rep.agents, 0.0, a3);
  rep.two_fac_endpoints_ratio = rep.two_fac_endpoints_cost / rep.two_fac_opt_cost;
  rep.two_fac_prop_expected_cost = proportional_expected_cost(rep.agents);
  rep.two_fac_prop_ratio = rep.two_fac_prop_expected_cost / rep.two_fac_opt_cost;
  rep.worst_case_det_bound = 2.0;
  rep.mechanism_certified =
      (std::abs(rep.one_fac_median_cost - rep.one_fac_opt_cost) < 1e-13 &&
       rep.one_fac_max_manip_gain < 1e-13 &&
       rep.two_fac_endpoints_ratio <= rep.worst_case_det_bound + 1e-12);

  for (int k = 0; k <= 8; ++k) {
    const double x3k = a2 + 1.0 + 1.5 * static_cast<double>(k);
    const std::array<double, 4> xk{0.0, a1, a2, x3k};
    const double optk = optimal_two_fac(xk);
    rep.x3_sweep.push_back(x3k);
    rep.endpoints_ratio_sweep.push_back(two_fac_cost(xk, 0.0, x3k) / optk);
    rep.prop_ratio_sweep.push_back(proportional_expected_cost(xk) / optk);
  }
  return rep;
}

}  // namespace hermeneia::facility_location_no_money

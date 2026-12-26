#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::shapley_airport_cost_game {

// Exact Littlechild-Owen (1973) 4-Class Airport Runway Cost-Sharing Game:
//   4 ordered aircraft classes with runway cost requirements 0 < c0 <= c1 <= c2 <= c3.
//   Coalitional cost function: c(S) = max_{i in S} c_i  (c(empty) = 0).
//   EXACT O(n) CLOSED-FORM SHAPLEY VALUE:
//     phi_0 = c0 / 4
//     phi_1 = phi_0 + (c1 - c0) / 3
//     phi_2 = phi_1 + (c2 - c1) / 2
//     phi_3 = phi_2 + (c3 - c2)
//   Certifies:
//     1. Exact coincidence with exhaustive 4! = 24 permutation Shapley definition (perm_err == 0)
//     2. Exact budget efficiency sum_i phi_i == c3 (efficiency_err == 0)
//     3. Exact Core stability across ALL 2^4 - 1 = 15 non-empty coalitions: sum_{i in S} phi_i <= c(S) (0 blocks!)
//     4. Exact incremental fairness & monotonicity phi_0 <= phi_1 <= phi_2 <= phi_3!

struct AirportCostParams {
  double c0{12.0}; // Light commuter jet runway cost
  double c1{24.0}; // Regional turboprop runway cost
  double c2{36.0}; // Narrow-body airliner runway cost
  double c3{60.0}; // Heavy wide-body jumbo runway cost
};

struct AirportCostResult {
  std::array<double, 4> req_costs{0.0, 0.0, 0.0, 0.0};
  std::array<double, 4> shapley_phi{0.0, 0.0, 0.0, 0.0};
  std::array<double, 4> perm_shapley{0.0, 0.0, 0.0, 0.0};
  double total_cost_c3{0.0};
  double sum_shapley{0.0};
  double efficiency_err{0.0};      // |sum_shapley - c3|
  double perm_shapley_err{0.0};    // max_i |shapley_phi[i] - perm_shapley[i]|
  int core_blocking_coalitions{0}; // count of S != empty with sum_{i in S} phi_i > c(S)
  double min_core_slack{0.0};      // min_{S != empty, V} (c(S) - sum_{i in S} phi_i) >= 0
  double jumbo_share_frac{0.0};    // phi_3 / c3
  bool in_core{false};
  std::vector<double> class_axis;
  std::vector<double> req_curve;
  std::vector<double> shapley_curve;
  bool certified{false};
};

inline AirportCostResult analyze_airport_game(const AirportCostParams& p) {
  AirportCostResult r{};
  std::array<double, 4> c{
      std::max(1.0, p.c0),
      std::max(1.0, p.c1),
      std::max(1.0, p.c2),
      std::max(1.0, p.c3),
  };
  std::sort(c.begin(), c.end());
  r.req_costs = c;
  r.total_cost_c3 = c[3];

  // Exact Littlechild-Owen closed-form Shapley vector
  r.shapley_phi[0] = c[0] / 4.0;
  r.shapley_phi[1] = r.shapley_phi[0] + (c[1] - c[0]) / 3.0;
  r.shapley_phi[2] = r.shapley_phi[1] + (c[2] - c[1]) / 2.0;
  r.shapley_phi[3] = r.shapley_phi[2] + (c[3] - c[2]);

  // Exhaustive 4! = 24 permutation Shapley verification
  std::array<int, 4> perm{0, 1, 2, 3};
  std::array<double, 4> acc{0.0, 0.0, 0.0, 0.0};
  int nperm = 0;
  do {
    double cur_max = 0.0;
    for (int idx : perm) {
      const double nxt = std::max(cur_max, c[static_cast<std::size_t>(idx)]);
      acc[static_cast<std::size_t>(idx)] += (nxt - cur_max);
      cur_max = nxt;
    }
    ++nperm;
  } while (std::next_permutation(perm.begin(), perm.end()));

  double perr = 0.0;
  double ssum = 0.0;
  for (std::size_t i = 0; i < 4; ++i) {
    r.perm_shapley[i] = acc[i] / static_cast<double>(nperm);
    perr = std::max(perr, std::abs(r.shapley_phi[i] - r.perm_shapley[i]));
    ssum += r.shapley_phi[i];
  }
  r.perm_shapley_err = perr;
  r.sum_shapley = ssum;
  r.efficiency_err = std::abs(ssum - c[3]);
  r.jumbo_share_frac = r.shapley_phi[3] / c[3];

  // Exhaustive Core audit over all 15 non-empty coalitions (mask 1..15)
  int blocks = 0;
  double min_slack = 1e18;
  for (int mask = 1; mask < 16; ++mask) {
    double cS = 0.0;
    double phiS = 0.0;
    for (int i = 0; i < 4; ++i) {
      if ((mask >> i) & 1) {
        cS = std::max(cS, c[static_cast<std::size_t>(i)]);
        phiS += r.shapley_phi[static_cast<std::size_t>(i)];
      }
    }
    const double slack = cS - phiS;
    if (slack < -1e-12) ++blocks;
    if (mask < 15) min_slack = std::min(min_slack, slack);
  }
  r.core_blocking_coalitions = blocks;
  r.min_core_slack = min_slack;
  r.in_core = (blocks == 0);

  r.class_axis = {1.0, 2.0, 3.0, 4.0};
  r.req_curve = {c[0], c[1], c[2], c[3]};
  r.shapley_curve = {r.shapley_phi[0], r.shapley_phi[1], r.shapley_phi[2], r.shapley_phi[3]};

  r.certified = r.in_core &&
                (r.efficiency_err < 1e-12) &&
                (r.perm_shapley_err < 1e-12) &&
                (r.shapley_phi[0] <= r.shapley_phi[1] + 1e-12) &&
                (r.shapley_phi[1] <= r.shapley_phi[2] + 1e-12) &&
                (r.shapley_phi[2] <= r.shapley_phi[3] + 1e-12);
  return r;
}

} // namespace hermeneia::shapley_airport_cost_game

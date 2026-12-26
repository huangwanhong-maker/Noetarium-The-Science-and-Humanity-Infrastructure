#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ploke::voronoi_power_laguerre {

// Exact 1D Semi-Discrete Optimal Transport & Laguerre Power Diagram on city corridor [0, 12]:
//   Three urban service hubs at fixed coordinates x = (2, 6, 10) with target capacity quotas (q0, q1, q2)
//   summing to L = 12 (with q0, q1, q2 >= 1).
//   Laguerre power cell C_i(w) = { x in [0,12] : (x - x_i)^2 - w_i <= (x - x_j)^2 - w_j for all j }.
//   Exact radical-axis cell boundaries:
//     b_01 = (x0 + x1)/2 + (w0 - w1)/(2*(x1 - x0)) = 4 + (w0 - w1)/8
//     b_12 = (x1 + x2)/2 + (w1 - w2)/(2*(x2 - x1)) = 8 + (w1 - w2)/8
//   Exact Kantorovich-Laguerre dual potentials achieving exact target quotas (fixing w1 = 0):
//     w0* = 8 * (q0 - 4),   w1* = 0,   w2* = 8 * (q2 - 4)!
//   Certifies:
//     1. Exact radical-axis power-distance tie at both boundaries (err == 0)
//     2. Exact capacity quota matching |len(C_i) - q_i| == 0
//     3. Exact quadratic transport cost sum_i int_{C_i} (x - x_i)^2 dx >= unweighted Voronoi min (4^3/12 * 3 = 16)!

struct LaguerreParams {
  double quota_q0{5.0}; // target catchment length for Hub 0 (at x=2) in [1, 7]
  double quota_q2{3.0}; // target catchment length for Hub 2 (at x=10) in [1, 7] (q1 = 12 - q0 - q2)
};

struct LaguerreResult {
  std::array<double, 3> hub_x{2.0, 6.0, 10.0};
  std::array<double, 3> target_q{0.0, 0.0, 0.0};
  std::array<double, 3> dual_weights_w{0.0, 0.0, 0.0};
  double b01{0.0};                  // radical axis between Hub 0 and Hub 1
  double b12{0.0};                  // radical axis between Hub 1 and Hub 2
  std::array<double, 3> cell_len{0.0, 0.0, 0.0};
  double quota_match_err{0.0};      // max_i |cell_len[i] - target_q[i]|
  double radical_axis_err{0.0};     // power-distance tie error at b01 and b12
  double total_transport_cost{0.0}; // exact sum int_{C_i} (x - x_i)^2 dx
  double voronoi_min_cost{16.0};    // exact unweighted Voronoi minimum = 16.0
  double capacity_cost_excess{0.0}; // total_transport_cost - voronoi_min_cost >= 0
  std::vector<double> q0_sweep;
  std::vector<double> cost_sweep;
  std::vector<double> w0_sweep;
  bool certified{false};
};

inline double quad_cell_cost(double a, double b, double xi) noexcept {
  const double d1 = b - xi;
  const double d0 = a - xi;
  return (d1 * d1 * d1 - d0 * d0 * d0) / 3.0;
}

inline LaguerreResult analyze_laguerre_diagram(const LaguerreParams& p) {
  LaguerreResult r{};
  const double q0 = std::clamp(p.quota_q0, 1.0, 7.0);
  const double q2 = std::clamp(p.quota_q2, 1.0, std::min(7.0, 11.0 - q0));
  const double q1 = 12.0 - q0 - q2;

  r.target_q = {q0, q1, q2};
  // Exact Kantorovich dual potentials (fixing w1 = 0)
  const double w0 = 8.0 * (q0 - 4.0);
  const double w1 = 0.0;
  const double w2 = 8.0 * (q2 - 4.0);
  r.dual_weights_w = {w0, w1, w2};

  // Compute exact radical-axis boundaries from Laguerre weights
  r.b01 = 0.5 * (r.hub_x[0] + r.hub_x[1]) + (w0 - w1) / (2.0 * (r.hub_x[1] - r.hub_x[0]));
  r.b12 = 0.5 * (r.hub_x[1] + r.hub_x[2]) + (w1 - w2) / (2.0 * (r.hub_x[2] - r.hub_x[1]));

  r.cell_len = {r.b01, r.b12 - r.b01, 12.0 - r.b12};
  r.quota_match_err = std::max({std::abs(r.cell_len[0] - q0),
                                std::abs(r.cell_len[1] - q1),
                                std::abs(r.cell_len[2] - q2)});

  // Verify power-distance equality (x - x_i)^2 - w_i == (x - x_j)^2 - w_j at both radical axes
  const double p0_at_01 = (r.b01 - r.hub_x[0]) * (r.b01 - r.hub_x[0]) - w0;
  const double p1_at_01 = (r.b01 - r.hub_x[1]) * (r.b01 - r.hub_x[1]) - w1;
  const double p1_at_12 = (r.b12 - r.hub_x[1]) * (r.b12 - r.hub_x[1]) - w1;
  const double p2_at_12 = (r.b12 - r.hub_x[2]) * (r.b12 - r.hub_x[2]) - w2;
  r.radical_axis_err = std::max(std::abs(p0_at_01 - p1_at_01), std::abs(p1_at_12 - p2_at_12));

  r.total_transport_cost = quad_cell_cost(0.0, r.b01, r.hub_x[0]) +
                           quad_cell_cost(r.b01, r.b12, r.hub_x[1]) +
                           quad_cell_cost(r.b12, 12.0, r.hub_x[2]);
  r.voronoi_min_cost = 16.0;
  r.capacity_cost_excess = r.total_transport_cost - r.voronoi_min_cost;

  // Sweep Hub 0 quota q0 across [1.5, 6.5] keeping q2 fixed
  r.q0_sweep.reserve(11);
  r.cost_sweep.reserve(11);
  r.w0_sweep.reserve(11);
  for (int i = 0; i <= 10; ++i) {
    const double qi = 1.5 + 0.5 * static_cast<double>(i);
    const double b1 = qi;
    const double b2 = 12.0 - q2;
    const double cost_i = quad_cell_cost(0.0, b1, 2.0) +
                          quad_cell_cost(b1, b2, 6.0) +
                          quad_cell_cost(b2, 12.0, 10.0);
    r.q0_sweep.push_back(qi);
    r.cost_sweep.push_back(cost_i);
    r.w0_sweep.push_back(8.0 * (qi - 4.0));
  }

  // Exact analytical identity for total transport cost:
  //   C(b01, b12) = 16 + 4*(b01 - 4)^2 + 4*(b12 - 8)^2!
  const double exact_quad = 16.0 + 4.0 * (r.b01 - 4.0) * (r.b01 - 4.0) + 4.0 * (r.b12 - 8.0) * (r.b12 - 8.0);
  const bool quad_ok = std::abs(r.total_transport_cost - exact_quad) < 1e-12;

  r.certified = quad_ok &&
                (r.quota_match_err < 1e-12) &&
                (r.radical_axis_err < 1e-12) &&
                (r.capacity_cost_excess >= -1e-12) &&
                (r.b01 < r.b12);
  return r;
}

} // namespace ploke::voronoi_power_laguerre

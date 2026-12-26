#pragma once

// hermeneia::rochet_cyclical_monotonicity — Multidimensional Mechanism Design via
// Rochet's Theorem & Tropical Min-Plus Shortest-Path Payment Potentials:
// Zero Negative Cycles <=> Dominant-Strategy Incentive Compatibility (arXiv:2505.13687).
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace hermeneia::rochet_cyclical_monotonicity {

// For type space Theta = {0, ..., n-1} and allocation rule x: Theta -> A,
// define edge weight w(i -> j) = v(i, x(i)) - v(i, x(j)).
// Rochet's Theorem: payment vector p exists such that v(i, x(i)) - p(i) >= v(i, x(j)) - p(j)
// for all i, j  <=>  p(i) - p(j) <= w(i -> j)  <=>  directed graph has NO negative cycle!
// Moreover, Bellman-Ford shortest-path potential phi(i) from node 0 yields an exact DSIC payment
// p(i) = -phi(i) with max IC deviation regret == 0!
struct RochetAuditReport {
  std::size_t n_types = 3;
  double min_cycle_weight = 0.0;      // >= 0 iff cyclically monotone (implementable!)
  bool cyclically_monotone = false;   // Exact Rochet necessary & sufficient condition
  double max_ic_regret = 0.0;         // Max_{i,j} (v(i,x(j)) - p(j)) - (v(i,x(i)) - p(i))
  std::vector<double> payments;       // Exact tropical shortest-path DSIC payments (p[0]=0)
  std::vector<double> utilities;      // Agent net utilities u_i = v(i, x(i)) - p_i
};

[[nodiscard]] inline RochetAuditReport audit_rochet_allocation(
    const std::vector<std::vector<double>>& val_matrix) {
  RochetAuditReport rep;
  const std::size_t n = val_matrix.size();
  rep.n_types = n;
  if (n == 0) return rep;

  // Build Rochet edge-weight matrix W[i][j] = v(i, x(i)) - v(i, x(j))
  std::vector<std::vector<double>> dist(n, std::vector<double>(n, 0.0));
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j)
      dist[i][j] = val_matrix[i][i] - val_matrix[i][j];

  // Floyd-Warshall all-pairs min-plus tropical closure
  auto fw = dist;
  for (std::size_t k = 0; k < n; ++k)
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j)
        fw[i][j] = std::min(fw[i][j], fw[i][k] + fw[k][j]);

  // Minimum directed simple 2-cycle & 3-cycle weight (plus general negative-cycle guard via fw[i][i])
  double min_cyc = 1e300;
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) {
      if (i == j) continue;
      min_cyc = std::min(min_cyc, dist[i][j] + dist[j][i]);
      for (std::size_t k = 0; k < n; ++k) {
        if (k == i || k == j) continue;
        min_cyc = std::min(min_cyc, dist[i][j] + dist[j][k] + dist[k][i]);
      }
    }
  }
  bool any_neg_diag = false;
  for (std::size_t i = 0; i < n; ++i) {
    if (fw[i][i] < -1e-12) any_neg_diag = true;
  }
  rep.min_cycle_weight = min_cyc;
  rep.cyclically_monotone = (min_cyc >= -1e-12 && !any_neg_diag);

  // Extract Bellman-Ford / shortest-path potential p[j] = -fw[0][j] when implementable
  // Check: fw[0][j] <= fw[0][i] + W[i][j] => (-fw[0][i]) - (-fw[0][j]) <= W[i][j] => p[i] - p[j] <= v(i,x(i)) - v(i,x(j))!
  rep.payments.assign(n, 0.0);
  rep.utilities.assign(n, 0.0);
  if (rep.cyclically_monotone) {
    for (std::size_t i = 0; i < n; ++i) {
      rep.payments[i] = -fw[0][i];
      rep.utilities[i] = val_matrix[i][i] - rep.payments[i];
    }
    double max_reg = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
      for (std::size_t j = 0; j < n; ++j) {
        const double dev = (val_matrix[i][j] - rep.payments[j]) - (val_matrix[i][i] - rep.payments[i]);
        max_reg = std::max(max_reg, dev);
      }
    }
    rep.max_ic_regret = std::max(0.0, max_reg);
  } else {
    // Unimplementable: negative cycle forces positive IC regret under ANY payment vector
    rep.max_ic_regret = -min_cyc / static_cast<double>(n);
  }
  return rep;
}

struct RochetComparisonReport {
  RochetAuditReport implementable_rule;
  RochetAuditReport cyclic_obstruction_rule;
  double twist_param_alpha = 0.0;
  bool rochet_theorem_certified = false;
  std::vector<double> twist_sweep;
  std::vector<double> min_cycle_sweep;
};

// 3-type, 2-dimensional urban zoning allocation (Transit Density d, Green Floor g):
// Types: t0 = (1, 1), t1 = (3, 1), t2 = (1, 3).
// Efficient allocation: x(t0)=(1,1), x(t1)=(3,1), x(t2)=(1,3) -> diagonal dominates => zero negative cycles!
// Twisted rule with parameter alpha in [0, 1]: rotates x(t1) toward (1,3) and x(t2) toward (3,1):
// At alpha > 0.5, a strict negative 2-cycle emerges (w(1->2) + w(2->1) = 8*(1 - 2*alpha) < 0)!
[[nodiscard]] inline RochetComparisonReport audit_multidimensional_rochet(double twist_alpha = 0.75) {
  RochetComparisonReport rep;
  const double al = std::clamp(twist_alpha, 0.0, 1.0);
  rep.twist_param_alpha = al;

  const double types[3][2] = {{1.0, 1.0}, {3.0, 1.0}, {1.0, 3.0}};
  auto eval_twist = [&](double tw) {
    const double alloc[3][2] = {
        {1.0, 1.0},
        {3.0 * (1.0 - tw) + 1.0 * tw, 1.0 * (1.0 - tw) + 3.0 * tw},
        {1.0 * (1.0 - tw) + 3.0 * tw, 3.0 * (1.0 - tw) + 1.0 * tw},
    };
    std::vector<std::vector<double>> V(3, std::vector<double>(3, 0.0));
    for (std::size_t i = 0; i < 3; ++i)
      for (std::size_t j = 0; j < 3; ++j)
        V[i][j] = types[i][0] * alloc[j][0] + types[i][1] * alloc[j][1];
    return audit_rochet_allocation(V);
  };

  rep.implementable_rule = eval_twist(0.0);
  rep.cyclic_obstruction_rule = eval_twist(al);

  for (int i = 0; i <= 10; ++i) {
    const double tw = 0.1 * static_cast<double>(i);
    const auto r = eval_twist(tw);
    rep.twist_sweep.push_back(tw);
    rep.min_cycle_sweep.push_back(r.min_cycle_weight);
  }

  rep.rochet_theorem_certified = (rep.implementable_rule.cyclically_monotone &&
                                  rep.implementable_rule.max_ic_regret < 1e-13 &&
                                  (al <= 0.500001 || !rep.cyclic_obstruction_rule.cyclically_monotone));
  return rep;
}

}  // namespace hermeneia::rochet_cyclical_monotonicity

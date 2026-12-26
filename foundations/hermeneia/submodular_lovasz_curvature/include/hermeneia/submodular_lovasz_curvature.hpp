#pragma once

// hermeneia::submodular_lovasz_curvature — Monotone Submodular Welfare Maximization,
// Exact Lovasz/Choquet Convex Extension, Multilinear Extension Envelope, and
// Conforti-Cornuejols Total Curvature Bounds (1 - e^{-c})/c.
// Pure header-only C++20, zero I/O.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

namespace hermeneia::submodular_lovasz_curvature {

struct SubmodularSetFunction {
  std::size_t n = 0;
  std::vector<double> values;  // indexed by bitmask 0..(1<<n)-1
};

[[nodiscard]] inline SubmodularSetFunction make_facility_location_submodular(
    const std::vector<double>& demand_weights,
    const std::vector<std::vector<double>>& affinity_u_by_i) {
  SubmodularSetFunction fn;
  if (affinity_u_by_i.empty()) return fn;
  fn.n = affinity_u_by_i[0].size();
  const std::size_t m = demand_weights.size();
  const std::size_t total = static_cast<std::size_t>(1) << fn.n;
  fn.values.assign(total, 0.0);
  for (std::size_t mask = 1; mask < total; ++mask) {
    double sum = 0.0;
    for (std::size_t u = 0; u < m; ++u) {
      double best = 0.0;
      for (std::size_t i = 0; i < fn.n; ++i) {
        if ((mask >> i) & 1U) {
          best = std::max(best, affinity_u_by_i[u][i]);
        }
      }
      sum += demand_weights[u] * best;
    }
    fn.values[mask] = sum;
  }
  return fn;
}

[[nodiscard]] inline SubmodularSetFunction make_concave_modular_submodular(
    const std::vector<double>& weights,
    double alpha) {
  SubmodularSetFunction fn;
  fn.n = weights.size();
  const std::size_t total = static_cast<std::size_t>(1) << fn.n;
  fn.values.assign(total, 0.0);
  for (std::size_t mask = 1; mask < total; ++mask) {
    double s = 0.0;
    for (std::size_t i = 0; i < fn.n; ++i) {
      if ((mask >> i) & 1U) s += weights[i];
    }
    fn.values[mask] = std::pow(s, alpha);
  }
  return fn;
}

[[nodiscard]] inline double lovasz_extension(const SubmodularSetFunction& fn, const std::vector<double>& x) {
  const std::size_t n = fn.n;
  std::vector<std::size_t> order(n);
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
    return x[a] > x[b];
  });
  double val = 0.0;
  std::size_t mask = 0;
  double prev_f = fn.values[0];
  for (std::size_t k = 0; k < n; ++k) {
    const std::size_t idx = order[k];
    mask |= (static_cast<std::size_t>(1) << idx);
    const double curr_f = fn.values[mask];
    val += x[idx] * (curr_f - prev_f);
    prev_f = curr_f;
  }
  return val;
}

[[nodiscard]] inline double multilinear_extension(const SubmodularSetFunction& fn, const std::vector<double>& x) {
  const std::size_t total = fn.values.size();
  double acc = 0.0;
  for (std::size_t mask = 1; mask < total; ++mask) {
    double prob = 1.0;
    for (std::size_t i = 0; i < fn.n; ++i) {
      prob *= ((mask >> i) & 1U) ? x[i] : (1.0 - x[i]);
    }
    acc += fn.values[mask] * prob;
  }
  return acc;
}

[[nodiscard]] inline double curvature_bound_factor(double c) {
  if (c <= 1e-12) return 1.0;
  return (1.0 - std::exp(-c)) / c;
}

struct SubmodularAuditReport {
  std::size_t n_ground = 0;
  std::size_t budget_k = 0;
  bool is_normalized = false;
  bool is_monotone = false;
  bool is_submodular = false;
  std::size_t submodular_violations = 0;
  double total_curvature_c = 0.0;
  double nemhauser_wolsey_bound = 0.0;     // 1 - 1/e
  double curvature_sharpened_bound = 0.0;  // (1 - e^{-c}) / c
  double greedy_value = 0.0;
  double exact_opt_value = 0.0;
  double greedy_opt_ratio = 0.0;
  bool beats_curvature_bound = false;
  std::vector<std::size_t> greedy_selection;
  std::vector<std::size_t> optimal_selection;
  double max_lovasz_vertex_err = 0.0;
  double lovasz_jensen_gap = 0.0;          // theta*f_hat(x)+(1-theta)*f_hat(y) - f_hat(theta*x+(1-theta)*y) >= 0
  double lovasz_at_probe = 0.0;
  double multilinear_at_probe = 0.0;
  double envelope_gap_F_minus_L = 0.0;     // F(x) - f_hat(x) >= 0 for submodular functions
  bool lovasz_convexity_verified = false;
};

[[nodiscard]] inline SubmodularAuditReport audit_submodular_welfare(
    const SubmodularSetFunction& fn,
    std::size_t budget_k) {
  SubmodularAuditReport rep;
  const std::size_t n = fn.n;
  const std::size_t total = fn.values.size();
  rep.n_ground = n;
  rep.budget_k = budget_k;
  if (n == 0 || total == 0) return rep;

  rep.is_normalized = std::abs(fn.values[0]) < 1e-14;
  rep.is_monotone = true;
  std::size_t viol = 0;
  for (std::size_t mask = 0; mask < total; ++mask) {
    for (std::size_t i = 0; i < n; ++i) {
      if ((mask >> i) & 1U) continue;
      const double gain_s = fn.values[mask | (static_cast<std::size_t>(1) << i)] - fn.values[mask];
      if (gain_s < -1e-12) rep.is_monotone = false;
      for (std::size_t j = 0; j < n; ++j) {
        if (j == i || ((mask >> j) & 1U)) continue;
        const std::size_t mask_j = mask | (static_cast<std::size_t>(1) << j);
        const double gain_t = fn.values[mask_j | (static_cast<std::size_t>(1) << i)] - fn.values[mask_j];
        if (gain_t > gain_s + 1e-12) ++viol;
      }
    }
  }
  rep.submodular_violations = viol;
  rep.is_submodular = (viol == 0);

  // Exact Conforti-Cornuejols total curvature c = 1 - min_j [f(N) - f(N\{j})] / f({j})
  const std::size_t full_mask = total - 1;
  double min_ratio = 1.0;
  for (std::size_t j = 0; j < n; ++j) {
    const double sing = fn.values[static_cast<std::size_t>(1) << j];
    if (sing > 1e-14) {
      const double marg_full = fn.values[full_mask] - fn.values[full_mask ^ (static_cast<std::size_t>(1) << j)];
      min_ratio = std::min(min_ratio, marg_full / sing);
    }
  }
  rep.total_curvature_c = std::clamp(1.0 - min_ratio, 0.0, 1.0);
  rep.nemhauser_wolsey_bound = 1.0 - std::exp(-1.0);
  rep.curvature_sharpened_bound = curvature_bound_factor(rep.total_curvature_c);

  // Exact greedy under cardinality constraint |S| <= budget_k
  std::size_t g_mask = 0;
  for (std::size_t step = 0; step < std::min(budget_k, n); ++step) {
    std::size_t best_i = n;
    double best_gain = -1.0;
    for (std::size_t i = 0; i < n; ++i) {
      if ((g_mask >> i) & 1U) continue;
      const double gain = fn.values[g_mask | (static_cast<std::size_t>(1) << i)] - fn.values[g_mask];
      if (gain > best_gain) {
        best_gain = gain;
        best_i = i;
      }
    }
    if (best_i < n) {
      g_mask |= (static_cast<std::size_t>(1) << best_i);
      rep.greedy_selection.push_back(best_i);
    }
  }
  rep.greedy_value = fn.values[g_mask];

  // Exact brute-force optimum over |S| <= budget_k
  std::size_t opt_mask = 0;
  double opt_val = -1.0;
  for (std::size_t mask = 0; mask < total; ++mask) {
    std::size_t pop = 0;
    for (std::size_t i = 0; i < n; ++i) pop += ((mask >> i) & 1U);
    if (pop <= budget_k && fn.values[mask] > opt_val) {
      opt_val = fn.values[mask];
      opt_mask = mask;
    }
  }
  rep.exact_opt_value = opt_val;
  for (std::size_t i = 0; i < n; ++i) {
    if ((opt_mask >> i) & 1U) rep.optimal_selection.push_back(i);
  }
  rep.greedy_opt_ratio = (opt_val > 1e-14) ? (rep.greedy_value / opt_val) : 1.0;
  rep.beats_curvature_bound = (rep.greedy_opt_ratio + 1e-12 >= rep.curvature_sharpened_bound);

  // Lovasz exact vertex identity on all 2^n corners
  double max_v_err = 0.0;
  std::vector<double> corner(n, 0.0);
  for (std::size_t mask = 0; mask < total; ++mask) {
    for (std::size_t i = 0; i < n; ++i) corner[i] = ((mask >> i) & 1U) ? 1.0 : 0.0;
    max_v_err = std::max(max_v_err, std::abs(lovasz_extension(fn, corner) - fn.values[mask]));
  }
  rep.max_lovasz_vertex_err = max_v_err;

  // Lovasz Jensen convexity + Lovasz <= Multilinear envelope check on fractional points
  std::vector<double> x(n, 0.0), y(n, 0.0), mid(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    x[i] = 0.15 + 0.70 * static_cast<double>(i) / static_cast<double>(std::max<std::size_t>(n - 1, 1));
    y[i] = 0.85 - 0.65 * static_cast<double>(i) / static_cast<double>(std::max<std::size_t>(n - 1, 1));
    mid[i] = 0.5 * (x[i] + y[i]);
  }
  const double lx = lovasz_extension(fn, x);
  const double ly = lovasz_extension(fn, y);
  const double lm = lovasz_extension(fn, mid);
  const double fm = multilinear_extension(fn, mid);
  rep.lovasz_jensen_gap = 0.5 * (lx + ly) - lm;
  rep.lovasz_at_probe = lm;
  rep.multilinear_at_probe = fm;
  rep.envelope_gap_F_minus_L = fm - lm;
  rep.lovasz_convexity_verified =
      (max_v_err < 1e-13 && rep.lovasz_jensen_gap >= -1e-12 && rep.envelope_gap_F_minus_L >= -1e-12);

  return rep;
}

}  // namespace hermeneia::submodular_lovasz_curvature

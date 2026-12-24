// Multi-objective Pareto dominance, non-dominated filtering, and utopia-knee frontier analysis.
//
// Exact zero-tolerance dominance delegates directly to heuresis::multiobjective::dominates and
// heuresis::multiobjective::weakly_dominates; tolerance-aware variants guard exact dynamic programming
// and floating-point cost accumulation against rounding artefacts.

#pragma once

#include <heuresis/multiobjective/dominance.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace optimization::problem {

using CostVector = std::vector<double>;

// Tolerance-aware weak Pareto dominance (all components minimized):
//   a <=_eps b  iff  a_i <= b_i + eps for every i.
inline bool weakly_dominates(std::span<const double> a, std::span<const double> b, double eps = 1e-9) {
  if (a.size() != b.size()) {
    throw std::invalid_argument("optimization::problem::weakly_dominates: dimension mismatch");
  }
  if (eps == 0.0) return heuresis::multiobjective::weakly_dominates(a, b);
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a[i] > b[i] + eps) return false;
  }
  return true;
}

// Tolerance-aware strict Pareto dominance (all components minimized):
//   a <_eps b  iff  (for all i, a_i <= b_i + eps) and (exists i, a_i < b_i - eps).
inline bool dominates(std::span<const double> a, std::span<const double> b, double eps = 1e-9) {
  if (a.size() != b.size()) {
    throw std::invalid_argument("optimization::problem::dominates: dimension mismatch");
  }
  if (eps == 0.0) return heuresis::multiobjective::dominates(a, b);
  bool strict = false;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (a[i] > b[i] + eps) return false;
    if (a[i] < b[i] - eps) strict = true;
  }
  return strict;
}

// Return the indices of all non-dominated vectors in `points` (preserving original index order).
inline std::vector<std::size_t> non_dominated_indices(std::span<const CostVector> points, double eps = 1e-9) {
  if (eps == 0.0) return heuresis::multiobjective::non_dominated(points);
  std::vector<std::size_t> kept;
  kept.reserve(points.size());
  for (std::size_t i = 0; i < points.size(); ++i) {
    bool is_dom = false;
    for (std::size_t j = 0; j < points.size(); ++j) {
      if (i != j && dominates(points[j], points[i], eps)) {
        is_dom = true;
        break;
      }
    }
    if (!is_dom) kept.push_back(i);
  }
  return kept;
}

// Filter an arbitrary sequence of items using a callable `cost_fn(item) -> std::span<const double>` or `CostVector`.
template <typename T, typename CostFn>
std::vector<T> filter_pareto(const std::vector<T>& items, CostFn&& cost_fn, double eps = 1e-9) {
  std::vector<CostVector> vecs;
  vecs.reserve(items.size());
  for (const auto& item : items) {
    auto v = cost_fn(item);
    vecs.emplace_back(v.begin(), v.end());
  }
  const auto indices = non_dominated_indices(vecs, eps);
  std::vector<T> out;
  out.reserve(indices.size());
  for (std::size_t idx : indices) out.push_back(items[idx]);
  return out;
}

// Verify that a collection of internal cost vectors forms a strict Pareto antichain (no element dominates another).
inline bool is_pareto_antichain(std::span<const CostVector> points, double eps = 1e-9) {
  for (std::size_t i = 0; i < points.size(); ++i) {
    for (std::size_t j = 0; j < points.size(); ++j) {
      if (i != j && dominates(points[i], points[j], eps)) return false;
    }
  }
  return true;
}

// Normalized Euclidean distance of each Pareto-front member to the componentwise utopia point.
// Dimensions with span <= 1e-9 contribute 0 (unit span denominator) so degenerate axes do not divide by zero.
inline std::vector<double> utopia_distances(std::span<const CostVector> points) {
  const std::size_t n = points.size();
  if (n == 0) return {};
  const std::size_t m = points[0].size();
  for (std::size_t i = 1; i < n; ++i) {
    if (points[i].size() != m) {
      throw std::invalid_argument("optimization::problem::utopia_distances: inconsistent objective dimensions");
    }
  }
  std::vector<double> mins(m, std::numeric_limits<double>::infinity());
  std::vector<double> maxs(m, -std::numeric_limits<double>::infinity());
  for (const auto& p : points) {
    for (std::size_t d = 0; d < m; ++d) {
      mins[d] = std::min(mins[d], p[d]);
      maxs[d] = std::max(maxs[d], p[d]);
    }
  }
  std::vector<double> spans(m, 1.0);
  for (std::size_t d = 0; d < m; ++d) {
    const double sp = maxs[d] - mins[d];
    spans[d] = sp > 1e-9 ? sp : 1.0;
  }
  std::vector<double> dists(n, 0.0);
  for (std::size_t i = 0; i < n; ++i) {
    double sq = 0.0;
    for (std::size_t d = 0; d < m; ++d) {
      const double z = (points[i][d] - mins[d]) / spans[d];
      sq += z * z;
    }
    dists[i] = std::sqrt(sq);
  }
  return dists;
}

// Index of the utopia-closest balanced knee solution on a non-empty Pareto front.
inline std::size_t select_knee_index(std::span<const CostVector> points) {
  if (points.empty()) {
    throw std::invalid_argument("optimization::problem::select_knee_index: empty Pareto front");
  }
  const auto dists = utopia_distances(points);
  return static_cast<std::size_t>(std::distance(dists.begin(), std::min_element(dists.begin(), dists.end())));
}

// Index of the extreme minimum along each objective dimension on a non-empty Pareto front.
inline std::vector<std::size_t> select_extreme_indices(std::span<const CostVector> points) {
  if (points.empty()) {
    throw std::invalid_argument("optimization::problem::select_extreme_indices: empty Pareto front");
  }
  const std::size_t m = points[0].size();
  std::vector<std::size_t> out(m, 0);
  for (std::size_t d = 0; d < m; ++d) {
    std::size_t best = 0;
    for (std::size_t i = 1; i < points.size(); ++i) {
      if (points[i][d] < points[best][d]) best = i;
    }
    out[d] = best;
  }
  return out;
}

}  // namespace optimization::problem

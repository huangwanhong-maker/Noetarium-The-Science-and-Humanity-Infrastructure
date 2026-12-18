// Ridge-regularized least squares on a simplex. The returned gap is a
// certificate for the declared objective, including when the fit is singular.
#pragma once

#include <calx/linalg/cholesky.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace economics::synthetic {
using Series = std::vector<double>;
using Rows = std::vector<Series>;

struct Solver {
  double tolerance = 1e-11; // Frank-Wolfe gap divided by squared data scale
  std::size_t iterations = 10000;
};
struct Balance {
  Series weights;
  double intercept = 0, rms = 0, effective_size = 0;
  double objective = 0, gap = 0, scale = 0;
  std::size_t iterations = 0;
};

namespace detail {
inline void require(bool condition, const char* message) {
  if (!condition) throw std::invalid_argument(message);
}
inline double number(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("nonfinite panel calculation");
  return static_cast<double>(x);
}
inline double mean(std::span<const double> y) {
  require(!y.empty(), "mean of empty series");
  return number(std::accumulate(y.begin(), y.end(), 0.L) / y.size());
}
inline double dot(std::span<const double> a, std::span<const double> b) {
  require(a.size() == b.size(), "incompatible series");
  long double s = 0;
  for (std::size_t j = 0; j < a.size(); ++j)
    s += static_cast<long double>(a[j]) * b[j];
  return number(s);
}
inline double rms(std::span<const double> a) {
  require(!a.empty(), "empty RMS");
  double norm = 0;
  for (double v : a)
    norm = std::hypot(norm, v);
  return number(norm / std::sqrt(static_cast<double>(a.size())));
}
inline void check_values(std::span<const double> y, std::size_t count) {
  require(y.size() == count, "balanced panel requires equal series lengths");
  for (double x : y)
    require(std::isfinite(x), "nonfinite outcome");
}
inline void normalize(Series& x) {
  const double s = number(std::accumulate(x.begin(), x.end(), 0.L));
  require(s > 0, "weight vector has no mass");
  for (double& w : x)
    w /= s;
}

// Minimize w'G w on successive faces. Solve the equality-constrained system
// on a face, stop at the first blocking coordinate, then use reduced costs
// to decide which inactive coordinate must re-enter.
inline void simplex(const calx::linalg::Matrix& g, const std::vector<std::size_t>& multiplicity, const Solver& solver,
                    Balance& out) {
  const auto n = g.n;
  auto& w = out.weights;
  w.assign(n, 1. / n);
  std::vector<bool> active(n, true);
  const double jitter = std::min(solver.tolerance / 8, 5e-13);
  for (std::size_t it = 0; it < solver.iterations; ++it) {
    std::vector<std::size_t> free;
    for (std::size_t j = 0; j < n; ++j)
      if (active[j]) free.push_back(j);
    if (free.empty()) throw std::runtime_error("simplex lost all active coordinates");
    calx::linalg::Matrix face(free.size());
    for (std::size_t j = 0; j < free.size(); ++j) {
      for (std::size_t k = 0; k < free.size(); ++k)
        face(j, k) = g(free[j], free[k]);
      face(j, j) += jitter / multiplicity[free[j]]; // numerical tie breaker, never included in the gap
    }
    auto solution = calx::linalg::cholesky_solve(calx::linalg::cholesky(face), Series(free.size(), 1));
    normalize(solution);
    std::size_t drop = n;
    double step = 1;
    for (std::size_t j = 0; j < free.size(); ++j) {
      if (solution[j] >= 0) continue;
      const double x = w[free[j]], limit = x / (x - solution[j]);
      if (drop == n || limit < step) {
        drop = free[j];
        step = limit;
      }
    }
    for (std::size_t j = 0; j < free.size(); ++j)
      w[free[j]] = std::max(0., std::lerp(w[free[j]], solution[j], step));
    if (drop != n) {
      active[drop] = false;
      w[drop] = 0;
      normalize(w);
      continue;
    }
    normalize(w);
    Series grad(n);
    for (std::size_t j = 0; j < n; ++j) {
      long double x = 0;
      for (std::size_t k = 0; k < n; ++k)
        x += static_cast<long double>(g(j, k)) * w[k];
      grad[j] = number(2 * x);
    }
    const auto add = static_cast<std::size_t>(std::min_element(grad.begin(), grad.end()) - grad.begin());
    const double gap = std::max(0., dot(w, grad) - grad[add]);
    if (gap <= solver.tolerance) {
      out.gap = number(static_cast<long double>(gap) * out.scale * out.scale);
      out.iterations = it + 1;
      return;
    }
    if (active[add]) throw std::runtime_error("balance gap exceeds requested precision on active face");
    active[add] = true;
  }
  throw std::runtime_error("balance did not converge within iteration budget");
}
} // namespace detail

// Each candidate is a row observed on the same coordinates as the target.
// The objective is mean squared residual + zeta² * sum_j w_j².
// With an intercept, the intercept is unpenalized and eliminated by centering.
inline Balance balance(const Rows& candidates, std::span<const double> target, double zeta, bool intercept,
                       Solver solver = {}) {
  using namespace detail;
  const auto n = candidates.size(), k = target.size();
  require(n && k, "no observations for balancing");
  require(std::isfinite(zeta) && zeta >= 0, "invalid ridge scale");
  require(solver.iterations && solver.tolerance >= 1e-14 && solver.tolerance < 1, "invalid solver settings");
  require(n <= Series{}.max_size() / n, "balance matrix too large");
  check_values(target, k);
  Balance out;
  out.scale = zeta;
  Rows x = candidates;
  Series offsets(n);
  for (std::size_t i = 0; i < n; ++i) {
    check_values(x[i], k);
    for (std::size_t t = 0; t < k; ++t)
      x[i][t] = number(x[i][t] - target[t]);
    if (intercept) offsets[i] = mean(x[i]);
    for (double& v : x[i]) {
      v = number(v - offsets[i]);
      out.scale = std::max(out.scale, std::abs(v));
    }
  }
  if (out.scale == 0) {
    out.weights.assign(n, 1. / n);
  } else {
    for (auto& row : x)
      for (double& v : row)
        v /= out.scale;
    // Collapse indistinguishable centered histories before solving. A
    // group of m identical columns carrying mass u has minimum sum of
    // squared weights u²/m, attained by u/m per donor. Solving in sorted
    // feature order also removes input-order tie breaking on singular faces.
    std::vector<std::size_t> order(n), reps, multiplicity, group(n);
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](auto i, auto j) { return x[i] < x[j]; });
    for (auto i : order) {
      if (reps.empty() || x[i] != x[reps.back()]) {
        reps.push_back(i);
        multiplicity.push_back(0);
      }
      ++multiplicity.back();
      group[i] = reps.size() - 1;
    }
    calx::linalg::Matrix g(reps.size());
    for (std::size_t i = 0; i < reps.size(); ++i) {
      for (std::size_t j = 0; j <= i; ++j)
        g(i, j) = g(j, i) = dot(x[reps[i]], x[reps[j]]) / k;
      g(i, i) += (zeta / out.scale) * (zeta / out.scale) / multiplicity[i];
    }
    simplex(g, multiplicity, solver, out);
    const auto masses = out.weights;
    out.weights.resize(n);
    for (std::size_t i = 0; i < n; ++i)
      out.weights[i] = masses[group[i]] / multiplicity[group[i]];
  }
  out.intercept = -dot(offsets, out.weights);
  out.effective_size = 1. / dot(out.weights, out.weights);
  Series residual(k);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < k; ++j)
      residual[j] += x[i][j] * out.weights[i];
  out.rms = number(rms(residual) * out.scale);
  out.objective =
      number(static_cast<long double>(out.rms) * out.rms + static_cast<long double>(zeta) * zeta / out.effective_size);
  return out;
}
} // namespace economics::synthetic

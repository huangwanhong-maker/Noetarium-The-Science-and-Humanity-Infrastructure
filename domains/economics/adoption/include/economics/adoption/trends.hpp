// Projection of an event-study rectangle under bounded deviations from
// parallel trends. A finite union of small linear programs handles the
// unknown largest pre-period change. This is a conservative projection.
#pragma once

#include "inference.hpp"
#include <calx/optimisation/linear_programming.hpp>

namespace economics::adoption {
struct Departures {
  std::optional<double> curvature{}; // bound on absolute second differences, all dates
  std::optional<double> relative{};  // post slope / maximum absolute pre slope
  std::size_t max_periods = 80;      // dense simplex budget, excluding base
};
struct TrendBounds {
  Interval effect;
  Series lower_gap, upper_gap; // extremal untreated paths, including base -1
  std::size_t branches = 0, feasible = 0;
};

namespace detail {
inline void validate_interval(Interval q) {
  require(std::isfinite(q.lower) && std::isfinite(q.upper) && q.lower <= q.upper, "invalid uncertainty interval");
}
inline void check_witness(const Series& x, std::size_t p, std::span<const Interval> pre, Departures d) {
  long double max_slope = 0;
  long double magnitude = d.curvature.value_or(0.);
  for (auto a : pre)
    magnitude = std::max(magnitude, static_cast<long double>(std::max(std::abs(a.lower), std::abs(a.upper))));
  for (double a : x)
    magnitude = std::max(magnitude, std::abs(static_cast<long double>(number(a))));
  auto tolerance = 1e-8L * magnitude;
  auto verify = [&](bool test) {
    if (!test) throw std::runtime_error("adoption: unreliable trend program solution");
  };
  verify(std::abs(x[p]) <= tolerance);
  for (std::size_t j = 0; j < p; ++j) {
    verify(x[j] >= pre[j].lower - tolerance && x[j] <= pre[j].upper + tolerance);
    max_slope = std::max(max_slope, std::abs(static_cast<long double>(x[j]) - x[j + 1]));
  }
  if (d.relative)
    for (std::size_t j = p + 1; j < x.size(); ++j)
      verify(std::abs(static_cast<long double>(x[j]) - x[j - 1]) <= *d.relative * max_slope + tolerance);
  if (d.curvature)
    for (std::size_t j = 2; j < x.size(); ++j)
      verify(std::abs(x[j] - 2.L * x[j - 1] + x[j - 2]) <= *d.curvature + tolerance);
}
} // namespace detail

// pre ends at -2, the omitted -1 has deviation zero, post starts at 0.
// Nullopt means the stated box and restrictions are incompatible.
inline std::optional<TrendBounds> trend_bounds(std::span<const Interval> pre, std::span<const Interval> post, Departures d,
                                               std::span<const double> coefficients = {}) {
  using namespace calx::optimisation;
  using detail::require;
  const auto p = pre.size(), q = post.size();
  require(p && q, "need a pre-period contrast and post outcomes");
  require(d.curvature || d.relative, "missing trend restriction");
  for (auto a : {d.curvature, d.relative})
    require(!a || (*a >= 0 && std::isfinite(*a)), "invalid trend restriction");
  // The LP column count includes split free variables and slacks.
  if (q > d.max_periods || p > d.max_periods - q || p + q > std::numeric_limits<std::size_t>::max() / 64 ||
      p + q > Series{}.max_size() / (64 * (p + q)))
    throw std::length_error("adoption: trend problem exceeds dense budget");
  auto n = p + 1 + q;
  for (auto a : pre)
    detail::validate_interval(a);
  for (auto a : post)
    detail::validate_interval(a);
  Series mean;
  if (coefficients.empty()) {
    mean.assign(q, 1. / q);
    coefficients = mean;
  }
  require(coefficients.size() == q, "one contrast coefficient per post period");
  detail::finite(coefficients);
  double scale = 0;
  for (auto a : coefficients)
    scale = std::max(scale, std::abs(a));
  require(scale > 0, "zero post contrast");
  long double lo = 0, hi = 0;
  for (std::size_t i = 0; i < q; ++i) {
    long double a = coefficients[i];
    lo += a * (a < 0 ? post[i].upper : post[i].lower);
    hi += a * (a < 0 ? post[i].lower : post[i].upper);
  }
  // Normalize the gap variable before simplex so that expressing an
  // outcome in fraction or currency subunits leaves tolerances comparable.
  double gap_scale = d.curvature.value_or(0.);
  for (auto a : pre)
    gap_scale = std::max({gap_scale, std::abs(a.lower), std::abs(a.upper)});
  if (gap_scale == 0) gap_scale = 1;
  LinearProgram lp;
  constexpr double inf = std::numeric_limits<double>::infinity();
  lp.lower.assign(n, -inf);
  lp.upper.assign(n, inf);
  for (std::size_t i = 0; i < p; ++i) {
    lp.lower[i] = pre[i].lower / gap_scale;
    lp.upper[i] = pre[i].upper / gap_scale;
  }
  lp.lower[p] = lp.upper[p] = 0;
  lp.c.assign(n, 0.);
  for (std::size_t i = 0; i < q; ++i)
    lp.c[p + 1 + i] = coefficients[i] / scale;
  std::size_t rows = (d.curvature ? 2 * (n - 2) : 0) + (d.relative ? 2 * q : 0);
  lp.a_ub = calx::linalg::Rectangular(rows, n);
  lp.b_ub.assign(rows, 0.);
  auto& A = lp.a_ub;
  std::size_t start = 0;
  if (d.curvature)
    for (std::size_t j = 2; j < n; ++j)
      for (double sign : {-1., 1.}) {
        A(start, j) = A(start, j - 2) = sign;
        A(start, j - 1) = -2 * sign;
        lp.b_ub[start++] = *d.curvature / gap_scale;
      }
  TrendBounds result{{inf, -inf}, {}, {}};
  result.branches = d.relative && *d.relative > 0 ? 2 * p : 1;
  for (std::size_t branch = 0; branch < result.branches; ++branch) {
    if (d.relative) {
      // For any feasible path some signed pre slope attains the maximum.
      // Conversely a bound by any one signed pre slope implies the bound
      // by the maximum. The union therefore requires no guessed maximizer.
      auto k = branch / 2;
      double ratio = branch % 2 ? *d.relative : -*d.relative;
      std::size_t row = start;
      for (std::size_t j = p + 1; j < n; ++j)
        for (double sign : {-1., 1.}) {
          for (std::size_t l = 0; l < n; ++l)
            A(row, l) = 0;
          A(row, j) = sign;
          A(row, j - 1) = -sign;
          A(row, k + 1) -= ratio;
          A(row, k) += ratio;
          ++row;
        }
    }
    auto minimum = simplex(lp, {1e-11});
    if (minimum.status == LpStatus::infeasible) continue;
    for (auto& a : lp.c)
      a = -a;
    auto maximum = simplex(lp, {1e-11});
    for (auto& a : lp.c)
      a = -a;
    if (minimum.status != LpStatus::optimal || maximum.status != LpStatus::optimal)
      throw std::runtime_error("adoption: trend program did not reach a bounded optimum");
    ++result.feasible;
    for (auto* path : {&minimum.x, &maximum.x})
      for (auto& v : *path)
        v = detail::number(v * gap_scale);
    detail::check_witness(minimum.x, p, pre, d);
    detail::check_witness(maximum.x, p, pre, d);
    // The treatment contrast is observed contrast minus untreated deviation.
    double lower = detail::number(lo - detail::inner(coefficients, std::span(maximum.x).last(q)));
    double upper = detail::number(hi - detail::inner(coefficients, std::span(minimum.x).last(q)));
    if (lower < result.effect.lower) {
      result.effect.lower = lower;
      result.lower_gap = std::move(maximum.x);
    }
    if (upper > result.effect.upper) {
      result.effect.upper = upper;
      result.upper_gap = std::move(minimum.x);
    }
  }
  if (!result.feasible) return std::nullopt;
  if (result.effect.lower > result.effect.upper) throw std::runtime_error("adoption: crossed trend bounds");
  return result;
}

namespace detail {
inline std::optional<TrendBounds> project(std::span<const int> times, std::span<const Interval> box, Departures d,
                                          std::span<const double> coef) {
  require(box.size() == times.size() && !times.empty() &&
              times.size() < static_cast<std::size_t>(std::numeric_limits<int>::max()),
          "invalid event box");
  auto p = static_cast<std::size_t>(std::count_if(times.begin(), times.end(), [](int t) { return t < 0; }));
  for (std::size_t j = 0; j < times.size(); ++j)
    require(times[j] == static_cast<int>(j) - static_cast<int>(p) - (j < p), "expected consecutive events omitting -1");
  return trend_bounds(box.first(p), box.subspan(p), d, coef);
}
} // namespace detail

inline std::optional<TrendBounds> point_projection(const Study& study, Departures d, std::span<const double> coef = {}) {
  detail::require(study.window.fixed, "trend projection requires fixed composition");
  std::vector<int> times;
  std::vector<Interval> box;
  for (const auto& e : study.events) {
    times.push_back(e.time);
    box.push_back({e.effect.value, e.effect.value});
  }
  return detail::project(times, box, d, coef);
}

inline std::optional<TrendBounds> band_projection(const Bands& bands, Departures d, std::span<const double> coef = {}) {
  detail::require(bands.fixed, "trend projection requires fixed composition");
  return detail::project(bands.times, bands.simultaneous, d, coef);
}
} // namespace economics::adoption

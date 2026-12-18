// Conditional identified sets under bounded changes in the untreated gap.
// This conditions on the observed pre path and donor weights. No sampling
// uncertainty is attached. See the guide before interpreting these bounds.
#pragma once
#include "sdid.hpp"

namespace economics::synthetic {
enum class Restriction { slope, curvature };
struct TrendBounds {
  double center = 0, lower = 0, upper = 0;
  double radius_per_unit = 0, breakdown = 0;
  double max_pre_change = 0;     // max absolute observed pre difference of the stated order, NaN if unavailable
  Series lower_path, upper_path; // post untreated gaps attaining lower and upper contrast respectively
};

// Raw gap = treated mean - donor-weighted control mean, before pre adjustment.
// For slope bounds, continue from the last raw pre gap. For curvature, also
// preserve the final observed pre slope. Contrast coefficients may be signed.
inline TrendBounds bound_trend(std::span<const double> gap, std::size_t pre, Restriction order, double limit,
                               std::span<const double> coefficients = {}) {
  detail::require(order == Restriction::slope || order == Restriction::curvature, "unsupported gap restriction");
  const bool curvature = order == Restriction::curvature;
  detail::require(pre >= 1 + static_cast<std::size_t>(curvature) && pre < gap.size(), "insufficient pre or post periods");
  detail::check_values(gap, gap.size());
  detail::require(std::isfinite(limit) && limit >= 0, "invalid trend bound");
  const auto n = gap.size() - pre;
  Series average;
  if (coefficients.empty()) {
    average.assign(n, 1. / n);
    coefficients = average;
  }
  detail::check_values(coefficients, n);
  TrendBounds r;
  if (pre < 2 + static_cast<std::size_t>(curvature)) r.max_pre_change = NAN;
  for (std::size_t i = 1 + static_cast<std::size_t>(curvature); i < pre; ++i) {
    long double change = static_cast<long double>(gap[i]) - gap[i - 1];
    if (curvature) change -= static_cast<long double>(gap[i - 1]) - gap[i - 2];
    r.max_pre_change = std::max(r.max_pre_change, detail::number(std::abs(change)));
  }
  // Each shock contributes to all later gaps. One reverse cumulative sum
  // gives its total loading for slope shocks, two for curvature shocks.
  long double sum = 0, integral = 0, width = 0;
  Series worst(n);
  for (std::size_t i = n; i-- > 0;) {
    sum += coefficients[i];
    integral += sum;
    const long double weight = curvature ? integral : sum;
    width += std::abs(weight);
    worst[i] = weight == 0 ? 0 : weight > 0 ? limit : -limit;
  }
  detail::require(width > 0, "zero contrast");
  const long double slope = curvature ? static_cast<long double>(gap[pre - 1]) - gap[pre - 2] : 0;
  long double offset = 0, departure = 0, center = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const long double trend = gap[pre - 1] + (i + 1) * slope;
    offset += worst[i];
    departure = curvature ? departure + offset : offset;
    r.lower_path.push_back(detail::number(trend + departure));
    r.upper_path.push_back(detail::number(trend - departure));
    center += coefficients[i] * (static_cast<long double>(gap[pre + i]) - trend);
  }
  r.radius_per_unit = detail::number(width);
  r.center = detail::number(center);
  r.lower = detail::number(center - width * limit);
  r.upper = detail::number(center + width * limit);
  r.breakdown = detail::number(std::abs(center) / width);
  return r;
}
} // namespace economics::synthetic

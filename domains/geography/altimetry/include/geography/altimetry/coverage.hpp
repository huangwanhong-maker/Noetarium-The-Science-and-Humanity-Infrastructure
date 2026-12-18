// What can irregular overpasses establish between measurements under a
// bounded rate of stage change? Exact continuous-time envelopes, no grid.
#pragma once
#include "observations.hpp"

namespace geography::altimetry {
struct Reading {
  double day, low, high;
};
struct Range {
  double low, high;
};
struct Coverage {
  double duration, max_gap;
  Range average, days_at_or_below;
};
namespace detail {
inline void validate(std::span<const Reading> observations) {
  require(observations.size() >= 2, "altimetry: need two times");
  for (std::size_t i = 0; i < observations.size(); ++i) {
    auto p = observations[i];
    require(std::isfinite(p.day) && std::isfinite(p.low) && std::isfinite(p.high) && p.low <= p.high &&
                (i == 0 || p.day > observations[i - 1].day),
            "altimetry: invalid time series");
  }
  checked(static_cast<long double>(observations.back().day) - observations.front().day);
}
struct Path {
  long double integral = 0, below = 0;
  void add(long double a, long double b, long double length, long double threshold) {
    integral += length * std::midpoint(a, b);
    auto [lo, hi] = std::minmax(a, b);
    if (hi <= threshold)
      below += length;
    else if (lo < threshold)
      below += length * (threshold - lo) / (hi - lo);
  }
};
} // namespace detail

struct RequiredRate {
  double rate;
  std::size_t first, second; // a pair certifying the minimum
};
// A diagnostic over all pairs. Adjacent differences alone can miss a
// conflict at non-neighboring times if the intervening bands are wide.
inline RequiredRate minimum_rate(std::span<const Reading> input) {
  detail::validate(input);
  RequiredRate result{0, 0, 1};
  long double largest = 0;
  for (std::size_t j = 1; j < input.size(); ++j)
    for (std::size_t i = 0; i < j; ++i) {
      auto a = input[i], b = input[j];
      const auto distance = std::max(static_cast<long double>(b.low) - a.high, static_cast<long double>(a.low) - b.high);
      const auto rate = distance / (static_cast<long double>(b.day) - a.day);
      if (rate > largest) {
        result.first = i;
        result.second = j;
        largest = rate;
      }
    }
  result.rate = detail::checked(largest);
  if (result.rate < largest) result.rate = std::nextafter(result.rate, std::numeric_limits<double>::infinity());
  return result;
}

class Envelope {
  struct Point {
    long double day, low, high;
  };
  std::vector<Point> series_;
  long double rate_;
  void tighten(const Point& from, Point& to) const {
    const auto margin = rate_ * std::abs(from.day - to.day);
    to.low = std::max(to.low, from.low - margin);
    to.high = std::min(to.high, from.high + margin);
    if (to.low > to.high) {
      const auto tolerance =
          32 * std::numeric_limits<long double>::epsilon() *
          std::max({std::abs(to.low), std::abs(to.high), std::abs(margin), std::abs(from.low), std::abs(from.high)});
      detail::require(to.low - to.high <= tolerance, "altimetry: rate incompatible with observations");
      to.low = to.high = std::midpoint(to.low, to.high);
    }
  }
  // Each extremal path consists of two segments between successive
  // tightened intervals. Reflect the upper path for a common formula.
  void add(detail::Path& path, long double a, long double b, long double duration, double threshold, int sign) const {
    if (rate_ == 0) {
      path.add(a, b, duration, threshold);
      return;
    }
    const auto x = std::clamp((duration + sign * (a - b) / rate_) / 2, 0.L, duration);
    const auto mid = std::midpoint(a, b) - sign * duration * rate_ / 2;
    path.add(a, mid, x, threshold);
    path.add(mid, b, duration - x, threshold);
  }

public:
  // Conditional on simultaneous intervals and |dh/dt| <= rate in m/day.
  explicit Envelope(std::span<const Reading> input, double rate) : rate_(rate) {
    detail::validate(input);
    detail::require(detail::nonnegative(rate), "altimetry: invalid rate limit");
    for (auto p : input)
      series_.push_back({p.day, p.low, p.high});
    for (std::size_t j = 1; j < series_.size(); ++j)
      tighten(series_[j - 1], series_[j]);
    for (std::size_t j = series_.size() - 1; j > 0; --j)
      tighten(series_[j], series_[j - 1]);
  }
  Range at(double day) const {
    detail::require(!series_.empty() && day >= series_.front().day && day <= series_.back().day,
                    "altimetry: time outside overpass interval");
    auto next = std::lower_bound(series_.begin(), series_.end(), day, [](const Point& p, double d) { return p.day < d; });
    if (day == next->day) return {detail::checked(next->low), detail::checked(next->high)};
    const auto& a = *(next - 1);
    const auto x = rate_ * (day - a.day), y = rate_ * (next->day - day);
    return {detail::checked(std::max(a.low - x, next->low - y)), detail::checked(std::min(a.high + x, next->high + y))};
  }
  Coverage summarize(double threshold) const {
    detail::require(series_.size() >= 2 && std::isfinite(threshold), "altimetry: invalid threshold");
    detail::Path lower, upper;
    long double longest = 0;
    for (std::size_t j = 1; j < series_.size(); ++j) {
      const auto& a = series_[j - 1];
      const auto& b = series_[j];
      const auto length = b.day - a.day;
      longest = std::max(longest, length);
      add(lower, a.low, b.low, length, threshold, 1);
      add(upper, a.high, b.high, length, threshold, -1);
    }
    const auto total = series_.back().day - series_.front().day;
    return {detail::checked(total),
            detail::checked(longest),
            {detail::checked(lower.integral / total), detail::checked(upper.integral / total)},
            {detail::checked(upper.below), detail::checked(lower.below)}};
  }
};
} // namespace geography::altimetry

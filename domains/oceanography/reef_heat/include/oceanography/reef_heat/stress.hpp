#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace oceanography::reef_heat {

// Integer hundredths of degrees C, or hundredths of degree C weeks for an
// accumulated product. Celsius temperatures may be negative.
struct Range {
  int low, high;
  bool contains(int x) const { return low <= x && x <= high; }
};
struct Rule {
  std::size_t days = 84;
  int trigger = 100;
  void validate() const {
    if (!days || days > 3660 || trigger <= 0 || trigger > 20000) throw std::invalid_argument("invalid heat rule");
  }
};
namespace detail {
inline void temperature(Range r) {
  if (r.low < -10000 || r.high > 10000 || r.low > r.high) throw std::invalid_argument("temperature range");
}
inline void length(std::size_t n) {
  if (!n || n > 10000000) throw std::length_error("daily heat series length");
}
inline int contribution(int x, int baseline, int gate) { return x - baseline >= gate ? x - baseline : 0; }
inline int rounded(int total) { return (total + 3) / 7; }
} // namespace detail

struct Day {
  std::size_t end;   // one past the last day of the complete window
  Range accumulated; // exact hundredths of degree C days before division
  Range published;   // nearest hundredth of a degree C week
};

// Calendar positions, including missing dates represented by explicit bounds.
// A shared baseline at one endpoint and all temperatures at their opposite
// endpoints simultaneously attain the entire lower or upper trajectory.
inline std::vector<Day> stress(std::span<const Range> temperatures, Range reference, Rule rule = {}) {
  rule.validate();
  detail::temperature(reference);
  detail::length(temperatures.size());
  std::vector<Day> result;
  int low = 0, high = 0;
  auto add = [&](Range x, int sign) {
    low += sign * detail::contribution(x.low, reference.high, rule.trigger);
    high += sign * detail::contribution(x.high, reference.low, rule.trigger);
  };
  for (std::size_t i = 0; i < temperatures.size(); ++i) {
    detail::temperature(temperatures[i]);
    if (i >= rule.days) add(temperatures[i - rule.days], -1);
    add(temperatures[i], 1);
    if (i + 1 >= rule.days) result.push_back({i + 1, {low, high}, {detail::rounded(low), detail::rounded(high)}});
  }
  return result;
}

struct Report {
  std::size_t end;
  Range published;
};

namespace detail {
inline void validate(std::span<const Report> data, std::size_t n, Rule rule) {
  if (data.size() > 10000000) throw std::length_error("too many reports");
  for (auto r : data)
    if (r.end < rule.days || r.end > n || r.published.low < 0 || r.published.high > 11000000 ||
        r.published.low > r.published.high)
      throw std::invalid_argument("invalid stress report");
}
} // namespace detail

// With complete temperatures, accumulated heat is a nonincreasing step
// function of the integer baseline. Intersect both one-sided constraints.
inline std::optional<Range> identify(std::span<const int> observed, std::span<const Report> reports, Range prior,
                                     Rule rule = {}) {
  rule.validate();
  detail::temperature(prior);
  detail::length(observed.size());
  detail::validate(reports, observed.size(), rule);
  for (auto x : observed)
    detail::temperature({x, x});
  std::vector<int> prefix(observed.size() + 1);
  auto passes = [&](int base, bool upper) {
    // Ring increments are bounded. Store rolling totals to avoid growth over long series.
    int total = 0;
    for (std::size_t i = 0; i < observed.size(); ++i) {
      if (i >= rule.days) total -= detail::contribution(observed[i - rule.days], base, rule.trigger);
      total += detail::contribution(observed[i], base, rule.trigger);
      prefix[i + 1] = detail::rounded(total);
    }
    return std::ranges::all_of(
        reports, [&](auto r) { return upper ? prefix[r.end] <= r.published.high : prefix[r.end] >= r.published.low; });
  };
  if (!passes(prior.high, true) || !passes(prior.low, false)) return std::nullopt;
  int lo = prior.low, hi = prior.high;
  while (lo < hi) {
    int mid = lo + (hi - lo) / 2;
    if (passes(mid, true))
      hi = mid;
    else
      lo = mid + 1;
  }
  int start = lo;
  if (!passes(start, false)) return std::nullopt;
  hi = prior.high;
  while (lo < hi) {
    int mid = lo + (hi - lo + 1) / 2;
    if (passes(mid, false))
      lo = mid;
    else
      hi = mid - 1;
  }
  return Range{start, lo};
}
} // namespace oceanography::reef_heat

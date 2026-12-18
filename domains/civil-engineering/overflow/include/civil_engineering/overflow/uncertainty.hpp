// Sharp interval sensitivity for an observed hydrograph and two fixed
// admission histories. Both see the same unknown concentration per block.
#pragma once

#include "balance.hpp"

namespace civil_engineering::overflow {

struct Interval {
  double lower, upper;
};
struct Assay {
  double volume_m3, baseline_m3, alternative_m3;
  Interval concentration_mg_l;
};
struct Contrast {
  Interval inflow_kg, advantage_kg;
  std::optional<Interval> advantage_share; // conditional on positive total inlet load
};

inline Contrast compare(const std::vector<Assay>& data) {
  if (data.empty()) throw std::invalid_argument("overflow: no measurements");
  using detail::Real;
  struct Increment {
    Real slope, mass;
  };
  std::vector<Increment> increments;
  Real base = 0, full = 0, delta = 0, low = 0, high = 0;
  for (const auto& a : data) {
    const auto [l, u] = a.concentration_mg_l;
    detail::positive(l);
    detail::positive(u);
    detail::positive(a.volume_m3);
    detail::positive(a.baseline_m3);
    detail::positive(a.alternative_m3);
    if (l > u || a.baseline_m3 > a.volume_m3 || a.alternative_m3 > a.volume_m3)
      throw std::invalid_argument("overflow: invalid concentration interval or admission");
    if (!a.volume_m3) continue;
    const Real v = a.volume_m3, d = Real(a.alternative_m3) - a.baseline_m3;
    const Real width = Real(u) - l;
    base += v * l;
    full += v * u;
    delta += d * l;
    low += d * (d < 0 ? u : l);
    high += d * (d < 0 ? l : u);
    if (width > 0) increments.push_back({d / v, v * width});
  }
  Contrast result{{detail::number(base / 1000), detail::number(full / 1000)},
                  {detail::number(low / 1000), detail::number(high / 1000)},
                  {}};
  if (full > 0) {
    // For fixed extra inlet mass choose the most favorable marginal
    // admission differences. Between successive corners the ratio is
    // monotone or constant, so only whole increments need evaluation.
    const auto endpoint = [&](bool maximum) {
      std::sort(increments.begin(), increments.end(),
                [maximum](auto a, auto b) { return maximum ? a.slope > b.slope : a.slope < b.slope; });
      Real t = base, a = delta, best = t > 0 ? a / t : (maximum ? -1 : 1);
      for (auto [slope, mass] : increments) {
        t += mass;
        a += slope * mass;
        best = maximum ? std::max(best, a / t) : std::min(best, a / t);
      }
      return detail::number(best);
    };
    result.advantage_share = Interval{endpoint(false), endpoint(true)};
  }
  return result;
}

} // namespace civil_engineering::overflow

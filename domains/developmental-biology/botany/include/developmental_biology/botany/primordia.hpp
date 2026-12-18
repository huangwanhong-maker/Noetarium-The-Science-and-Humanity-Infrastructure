// An indexed circular Fibonacci gap process. See P. Prusinkiewicz (2026),
// "Emergence of the Golden Angle in Flower Heads", system 3 and theorem 4.
#pragma once

#include <developmental_biology/botany/lindenmayer.hpp>
#include <morphe/arithmetic/rational.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <utility>
#include <vector>

namespace developmental_biology::botany {

struct RimSite {
  std::size_t label;  // persistent, one-based primordium index
  bool long_gap;      // gap from this site to the next around the rim
};

// Stage 1 is a single point followed by a short gap. Split all long gaps
// using only their predecessor-stage neighbors, including across the seam.
inline std::vector<RimSite> fibonacci_rim(std::size_t stage, std::size_t limit = 1'000'000) {
  if (!stage || !limit) throw std::invalid_argument("positive rim stage and site limit required");
  std::vector<RimSite> rim{{1, false}};
  for (std::size_t n = 1; n < stage; ++n) {
    const auto size = rim.size();
    const auto splits = std::count_if(rim.begin(), rim.end(), [](auto p) { return p.long_gap; });
    if (std::size_t(splits) > limit - size) throw std::length_error("rim exceeds site limit");
    std::vector<RimSite> next;
    next.reserve(size + splits);
    for (std::size_t j = 0; j < size; ++j) {
      const auto [left, split] = rim[j];
      if (!split) {
        next.push_back({left, true});
      } else if (n % 2 == 0) {
        next.push_back({left, false});
        next.push_back({size + left, true});
      } else {
        const auto right = rim[(j + 1) % size].label;
        next.push_back({left, true});
        next.push_back({size + right, false});
      }
    }
    rim = std::move(next);
  }
  return rim;
}

struct RimCounts {
  Integer perimeter_long, perimeter_short;
  Integer step_long, step_short;  // from label i to i+1, excluding the closing pair

  // Positive integer gap lengths can encode any rational length ratio.
  morphe::arithmetic::Rational turns(Integer long_units, Integer short_units) const {
    if (short_units <= 0 || long_units < short_units)
      throw std::invalid_argument("require long gap >= short gap > 0");
    return {step_long * long_units + step_short * short_units,
            perimeter_long * long_units + perimeter_short * short_units};
  }
};

// The incidence matrix of ordinary Fibonacci substitution suffices for the
// perimeter. The two differences below implement the Fibonacci subword theorem.
inline RimCounts rim_counts(std::uint64_t stage) {
  if (stage < 4) throw std::invalid_argument("rim angle needs stage four or later");
  const LSystem gaps("S", {{'S', "L"}, {'L', "LS"}});
  const auto c = gaps.census(stage - 1);
  const auto l = c.count('L'), s = c.count('S');
  return {l, s, l - s, s - (l - s)};
}

// Direct angular embedding in label order. This path uses the circular
// substitution alone, independently of the theorem used in rim_counts.
inline std::vector<double> rim_angles(std::size_t stage, double long_to_short = std::numbers::phi,
                                      std::size_t limit = 1'000'000) {
  if (!(long_to_short >= 1. && std::isfinite(long_to_short)))
    throw std::invalid_argument("invalid ratio of rim gap lengths");
  const auto rim = fibonacci_rim(stage, limit);
  const auto length = [&](RimSite point) { return point.long_gap ? 1.L : 1.L / long_to_short; };
  long double perimeter = 0.;
  for (auto point : rim) perimeter += length(point);
  long double distance = 0.;
  std::vector<double> angles(rim.size());
  double previous = -1.;
  for (auto point : rim) {
    const auto angle = double(2 * std::numbers::pi_v<long double> * distance / perimeter);
    if (!(angle > previous && angle < 2 * std::numbers::pi))
      throw std::domain_error("rim gaps too small to resolve");
    angles[point.label - 1] = angle;
    previous = angle;
    distance += length(point);
  }
  return angles;
}
} // namespace developmental_biology::botany

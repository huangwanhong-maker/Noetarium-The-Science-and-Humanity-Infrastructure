// Conservative vertical remapping. Interfaces in Pa, from the surface
// toward space. Partial columns are amounts per horizontal area.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace air_quality::retrieval {
using Values = std::vector<double>;
using View = std::span<const double>;

namespace detail {
inline void require(bool condition, const char* reason) {
  if (!condition) throw std::invalid_argument(reason);
}
inline bool positive(double v) { return std::isfinite(v) && v > 0; }
inline double number(long double v) {
  if (!std::isfinite(v) || std::abs(v) > std::numeric_limits<double>::max())
    throw std::overflow_error("retrieval: numerical range exceeded");
  return static_cast<double>(v);
}
inline void check(View v, std::size_t n) {
  require(n > 0 && v.size() == n, "retrieval: inconsistent or empty dimensions");
  for (double x : v)
    require(std::isfinite(x), "retrieval: missing or nonfinite input");
}
inline double dot(View a, View b) {
  check(a, b.size());
  check(b, a.size());
  long double value = 0;
  for (std::size_t i = 0; i < a.size(); ++i)
    value += static_cast<long double>(a[i]) * b[i];
  return number(value);
}
inline double sum(View a) {
  check(a, a.size());
  return number(std::accumulate(a.begin(), a.end(), 0.L));
}
} // namespace detail

class Grid {
  Values edge_;

public:
  explicit Grid(Values interfaces_pa) : edge_(std::move(interfaces_pa)) {
    detail::require(edge_.size() >= 2 && edge_.back() >= 0, "retrieval: missing interfaces or negative pressure");
    detail::check(edge_, edge_.size());
    for (std::size_t i = 1; i < edge_.size(); ++i)
      detail::require(edge_[i] < edge_[i - 1], "retrieval: order pressure interfaces strictly from surface to top");
  }
  static Grid hybrid(View a_pa, View b, double surface_pa) {
    detail::check(a_pa, b.size());
    detail::check(b, a_pa.size());
    detail::require(detail::positive(surface_pa), "retrieval: invalid surface pressure");
    Values edges;
    for (std::size_t i = 0; i < a_pa.size(); ++i)
      edges.push_back(std::fma(b[i], surface_pa, a_pa[i]));
    return Grid(std::move(edges));
  }
  std::size_t layers() const { return edge_.empty() ? 0 : edge_.size() - 1; }
  const Values& interfaces() const { return edge_; }
  double depth(std::size_t i) const {
    if (i >= layers()) throw std::out_of_range("retrieval: layer index");
    return edge_[i] - edge_[i + 1];
  }
};

// Hydrostatic approximation. Water mass fractions are kg water per kg
// moist air. The input mole fraction is mol trace gas per mol dry air.
// Output is mol trace gas per m^2. No vertical averaging is implicit.
inline Values partial_columns(const Grid& grid, View mole_fraction, View specific_humidity, double gravity = 9.80665,
                              double dry_molar_mass = 0.0289644) {
  detail::check(mole_fraction, grid.layers());
  detail::check(specific_humidity, grid.layers());
  detail::require(detail::positive(gravity) && detail::positive(dry_molar_mass), "retrieval: invalid air mass constants");
  Values result(grid.layers());
  for (std::size_t i = 0; i < grid.layers(); ++i) {
    const double q = specific_humidity[i];
    detail::require(q >= 0 && q < 1 && mole_fraction[i] >= 0 && mole_fraction[i] <= 1,
                    "retrieval: invalid atmospheric fraction");
    result[i] =
        detail::number(static_cast<long double>(grid.depth(i)) * (1 - q) * mole_fraction[i] / gravity / dry_molar_mass);
  }
  return result;
}

struct Matched {
  Values partial;     // on target, including optional fill
  Values added;       // contribution of fill on each target layer
  double omitted = 0; // input amount outside the target interval
};

class Overlap {
  struct Entry {
    std::size_t input, output;
    double fraction;
  };
  Values source_fraction_, coverage_;
  std::vector<Entry> pieces_;
  static Values covered(const Grid& grid, const Grid& other) {
    Values v;
    const auto& a = grid.interfaces();
    const auto& b = other.interfaces();
    detail::require(grid.layers() && other.layers(), "retrieval: invalid grid");
    for (std::size_t i = 0; i < grid.layers(); ++i) {
      const double width = std::max(0., std::min(a[i], b.front()) - std::max(a[i + 1], b.back()));
      v.push_back(width / grid.depth(i));
    }
    return v;
  }

public:
  Overlap(const Grid& source, const Grid& target)
      : source_fraction_(covered(source, target)), coverage_(covered(target, source)) {
    const auto& a = source.interfaces();
    const auto& b = target.interfaces();
    std::size_t i = 0, j = 0;
    while (i < source.layers() && j < target.layers()) {
      const auto top_a = a[i + 1], top_b = b[j + 1];
      const double width = std::min(a[i], b[j]) - std::max(top_a, top_b);
      if (width > 0) pieces_.push_back({i, j, width / source.depth(i)});
      if (top_a >= top_b) ++i;
      if (top_a <= top_b) ++j;
    }
  }
  const Values& source_fraction() const { return source_fraction_; }
  const Values& target_coverage() const { return coverage_; }

  // Uniform amount per Pa in each layer. Without an explicit full-layer
  // background column, fail on uncovered target pressure intervals.
  Matched apply(View input, View background = {}) const {
    detail::check(input, source_fraction_.size());
    if (!background.empty()) detail::check(background, coverage_.size());
    Matched out;
    long double omitted = 0;
    for (std::size_t i = 0; i < input.size(); ++i)
      omitted += (1.L - source_fraction_[i]) * input[i];
    out.omitted = detail::number(omitted);
    std::vector<long double> sum(coverage_.size());
    for (const auto& c : pieces_)
      sum[c.output] += static_cast<long double>(c.fraction) * input[c.input];
    for (std::size_t j = 0; j < sum.size(); ++j) {
      detail::require(coverage_[j] == 1 || !background.empty(), "retrieval: pressure gap requires an explicit background");
      const double add = background.empty() ? 0. : (1. - coverage_[j]) * background[j];
      out.added.push_back(add);
      out.partial.push_back(detail::number(sum[j] + add));
    }
    return out;
  }

  // Adjoint of partial-column remapping with the background held fixed.
  Values pullback(View kernel) const {
    detail::check(kernel, coverage_.size());
    std::vector<long double> sum(source_fraction_.size());
    for (const auto& c : pieces_)
      sum[c.input] += static_cast<long double>(c.fraction) * kernel[c.output];
    Values out;
    for (auto v : sum)
      out.push_back(detail::number(v));
    return out;
  }
};
} // namespace air_quality::retrieval

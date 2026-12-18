#pragma once
// First-order conservative remapping. Keep sampled area and integrals
// separate, including when the source domain does not span the target.
#include <geography/remap/grid.hpp>

#include <optional>

namespace geography::remap {
struct Cell {
  double area = 0, overlap = 0, covered = 0, integral = 0; // areas in m²
  [[nodiscard]] double coverage() const { return covered / area; }
  [[nodiscard]] std::optional<double> mean() const {
    if (covered == 0) return {};
    return detail::finite(static_cast<long double>(integral) / covered);
  }
  [[nodiscard]] double per_area() const { return detail::finite(static_cast<long double>(integral) / area); }
};

struct Transfer {
  std::vector<Cell> cells;
  double input = 0, transferred = 0, outside = 0; // source, destination and excluded integrals
  double observed_area = 0, transferred_area = 0;
};

namespace detail {
inline void validate(std::size_t n, std::span<const double> values, std::span<const double> coverage) {
  if (values.size() != n || (!coverage.empty() && coverage.size() != n)) throw std::invalid_argument("remap field length");
  for (std::size_t i = 0; i < n; ++i) {
    double a = coverage.empty() ? 1 : coverage[i];
    if (!(a >= 0 && a <= 1) || (a > 0 && !std::isfinite(values[i])))
      throw std::invalid_argument("invalid coverage or observed value");
  }
}

struct Slope {
  double x = 0, y = 0;
};

inline Transfer distribute(const Plan& p, std::span<const double> values, std::span<const double> coverage, bool extensive,
                           std::span<const Slope> slope = {}) {
  Transfer out;
  long double input = 0, area = 0, used = 0, total = 0;
  for (std::size_t i = 0; i < values.size(); ++i) {
    double c = coverage.empty() ? 1 : coverage[i];
    if (c == 0) continue;
    long double a = static_cast<long double>(c) * p.source_area(i);
    input += extensive ? values[i] : values[i] * a;
    area += a;
  }
  out.cells.reserve(p.target().size());
  for (std::size_t j = 0; j < p.target().size(); ++j) {
    long double overlap = 0, covered = 0, integral = 0;
    p.intersections(j, [&](Intersection part) {
      overlap += part.area;
      auto i = part.source;
      double c = coverage.empty() ? 1 : coverage[i];
      if (c == 0) return;
      long double a = static_cast<long double>(c) * part.area;
      covered += a;
      if (extensive)
        integral += static_cast<long double>(part.area) / p.source_area(i) * values[i];
      else {
        long double value = values[i];
        if (!slope.empty())
          value += static_cast<long double>(part.dx) * slope[i].x + static_cast<long double>(part.dy) * slope[i].y;
        integral += a * value;
      }
    });
    out.cells.push_back({p.target_area(j), finite(overlap), finite(covered), finite(integral)});
    used += covered;
    total += integral;
  }
  out.input = finite(input);
  out.transferred = finite(total);
  out.outside = finite(input - total);
  out.observed_area = finite(area);
  out.transferred_area = finite(used);
  return out;
}
} // namespace detail

// Each value is a mean per observed area. Missing values are allowed
// only with exactly zero coverage. Assume uniform subcell coverage.
inline Transfer means(const Plan& p, std::span<const double> values, std::span<const double> coverage = {}) {
  detail::validate(p.source().size(), values, coverage);
  return detail::distribute(p, values, coverage, false);
}

// Each value is the total already attributed to the covered part of
// its source cell. Transfer the same fraction as the geographic overlap.
// Do not multiply a total by coverage a second time.
inline Transfer totals(const Plan& p, std::span<const double> values, std::span<const double> coverage = {}) {
  detail::validate(p.source().size(), values, coverage);
  return detail::distribute(p, values, coverage, true);
}
} // namespace geography::remap

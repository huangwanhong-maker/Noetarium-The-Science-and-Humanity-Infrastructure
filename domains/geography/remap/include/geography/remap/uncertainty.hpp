#pragma once
// Pull scalar regional summaries back to native pixels. Each native
// measurement contributes once, even across seams or split target cells.
#include <geography/remap/overlap.hpp>

namespace geography::remap {
enum class Quantity { observed_mean, per_area, integral, total };

struct Sensitivity {
  double estimate = 0;
  Field value, coverage; // partial derivatives at fixed mask
};

// For total, the source is extensive and the output a weighted sum
// of extensive amounts. Other quantities use intensive input.
// Geometry and supplied output weights stay fixed during differentiation.
inline Sensitivity sensitivity(const Plan& p, std::span<const double> values, std::span<const double> weights,
                               std::span<const double> fractions = {}, Quantity what = Quantity::observed_mean) {
  if (weights.size() != p.target().size() || (what != Quantity::observed_mean && what != Quantity::per_area &&
                                              what != Quantity::integral && what != Quantity::total))
    throw std::invalid_argument("invalid remap functional");
  auto result = what == Quantity::total ? totals(p, values, fractions) : means(p, values, fractions);
  long double estimate = 0;
  std::vector<long double> dx(values.size()), dc(values.size());
  for (std::size_t j = 0; j < weights.size(); ++j) {
    const auto& cell = result.cells[j];
    if (!std::isfinite(weights[j])) throw std::invalid_argument("nonfinite geographic weight");
    if (weights[j] == 0) continue;
    if (what == Quantity::observed_mean && cell.covered == 0)
      throw std::domain_error("no observed area for a weighted mean");
    long double divisor = what == Quantity::observed_mean ? cell.covered : what == Quantity::per_area ? cell.area : 1;
    long double weight = weights[j] / divisor;
    long double center = what == Quantity::observed_mean ? cell.integral / divisor : 0;
    estimate += weight * cell.integral;
    p.intersections(j, [&](Intersection part) {
      auto i = part.source;
      double c = fractions.empty() ? 1 : fractions[i];
      if (c == 0) return;
      if (what == Quantity::total)
        dx[i] += weight * part.area / p.source_area(i);
      else {
        dx[i] += weight * part.area * c;
        dc[i] += weight * part.area * (values[i] - center);
      }
    });
  }
  Sensitivity s{detail::finite(estimate), Field(values.size()), Field(values.size())};
  for (std::size_t i = 0; i < values.size(); ++i) {
    s.value[i] = detail::finite(dx[i]);
    s.coverage[i] = detail::finite(dc[i]);
  }
  return s;
}

// a' (diag(independent) + sum_k mode_k mode_k') b. Each mode is
// a vector of signed loadings on a shared unit-variance random effect.
inline double covariance(std::span<const double> a, std::span<const double> b, std::span<const double> independent,
                         std::span<const Field> modes = {}) {
  if (a.size() != b.size() || a.size() != independent.size()) throw std::invalid_argument("covariance length");
  long double sum = 0;
  for (std::size_t i = 0; i < a.size(); ++i) {
    if (!(independent[i] >= 0 && std::isfinite(independent[i]) && std::isfinite(a[i]) && std::isfinite(b[i])))
      throw std::invalid_argument("invalid geographic covariance");
    sum += static_cast<long double>(a[i]) * b[i] * independent[i];
  }
  for (const auto& loading : modes) {
    if (loading.size() != a.size()) throw std::invalid_argument("geographic mode length");
    long double x = 0, y = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
      if (!std::isfinite(loading[i])) throw std::invalid_argument("nonfinite geographic loading");
      x += static_cast<long double>(loading[i]) * a[i];
      y += static_cast<long double>(loading[i]) * b[i];
    }
    sum += x * y;
  }
  return detail::finite(sum);
}
} // namespace geography::remap

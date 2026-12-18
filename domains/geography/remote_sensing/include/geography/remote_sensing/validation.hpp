#pragma once

#include "optical.hpp"

#include <calx/linalg/dense.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace geography::remote_sensing {

// One stratum per mapped class. The optional extra stratum contains unmapped cells.
// Reference counts from independent simple random samples *without replacement*.
struct Stratum {
  std::uint64_t population;
  std::vector<std::uint64_t> by_reference;
};

struct AreaEstimate {
  double mapped_area = 0, total_area = 0;
  std::vector<double> map_area;                      // Cell-count estimate, without reference adjustment.
  calx::linalg::Matrix confusion_area;               // Map rows, reference columns. Mapped cells only.
  std::vector<double> unmapped_by_reference;         // Estimated absolute areas in the optional stratum.
  std::vector<double> adjusted_area, standard_error; // Entire target, including the optional stratum.
  calx::linalg::Matrix covariance;                   // Adjusted class areas, in squared area units.
  // Accuracy is conditional on mapped support. A zero denominator gives NaN.
  std::vector<double> user_accuracy, producer_accuracy;
  double overall_accuracy = missing, overall_se = missing;
};

inline AreaEstimate estimate_area(std::span<const Stratum> mapped, double cell_area,
                                  const std::optional<Stratum>& unmapped = std::nullopt) {
  const std::size_t k = mapped.size();
  if (!k || k > std::numeric_limits<std::size_t>::max() / k || !(cell_area > 0 && std::isfinite(cell_area)))
    throw std::invalid_argument("invalid class count or cell area");
  AreaEstimate result;
  result.confusion_area = calx::linalg::Matrix(k);
  result.covariance = calx::linalg::Matrix(k);
  result.map_area.resize(k);
  result.adjusted_area.resize(k);
  result.unmapped_by_reference.resize(k);
  result.standard_error.resize(k);
  result.user_accuracy.assign(k, missing);
  result.producer_accuracy.assign(k, missing);

  double correct = 0, correct_variance = 0;
  for (std::size_t i = 0; i < k + unmapped.has_value(); ++i) {
    const auto& row = i == k ? *unmapped : mapped[i];
    if (row.by_reference.size() != k) throw std::invalid_argument("reference class count mismatch");
    std::uint64_t n = 0;
    for (auto m : row.by_reference) {
      if (m > row.population - n) throw std::invalid_argument("reference count exceeds population");
      n += m;
    }
    if (!row.population) continue;
    if (n < 2 && n != row.population)
      throw std::invalid_argument("each populated stratum needs at least two labels or a census");
    const double area = cell_area * row.population;
    result.total_area += area;
    if (!std::isfinite(result.total_area)) throw std::overflow_error("class area overflow");
    if (i < k) {
      result.mapped_area += area;
      result.map_area[i] = area;
    }
    // Estimated covariance of each class-total vector for independent strata.
    const double fpc = double(row.population - n) / row.population;
    const double factor = n == row.population ? 0 : area * area * fpc / (n - 1);
    if (!std::isfinite(factor)) throw std::overflow_error("class covariance overflow");
    for (std::size_t j = 0; j < k; ++j) {
      const double proportion = double(row.by_reference[j]) / n;
      const double estimate = area * proportion;
      if (i < k)
        result.confusion_area(i, j) = estimate;
      else
        result.unmapped_by_reference[j] = estimate;
      result.adjusted_area[j] += estimate;
      if (j == i) {
        correct += estimate;
        correct_variance += factor * proportion * (double(n - row.by_reference[j]) / n);
        result.user_accuracy[i] = proportion;
      }
      // Sum the pairwise contributions. This preserves symmetry, the fixed total,
      // and precision for probabilities close to one.
      for (std::size_t l = 0; l < j; ++l) {
        const double pair = factor * proportion * (double(row.by_reference[l]) / n);
        result.covariance(j, j) += pair;
        result.covariance(l, l) += pair;
        result.covariance(j, l) -= pair;
        result.covariance(l, j) -= pair;
      }
    }
  }
  if (!result.total_area) throw std::invalid_argument("empty reference population");
  if (result.mapped_area) {
    result.overall_accuracy = correct / result.mapped_area;
    result.overall_se = std::sqrt(correct_variance) / result.mapped_area;
  }
  for (std::size_t j = 0; j < k; ++j) {
    double column = 0;
    for (std::size_t i = 0; i < k; ++i)
      column += result.confusion_area(i, j);
    if (column) result.producer_accuracy[j] = result.confusion_area(j, j) / column;
    result.standard_error[j] = std::sqrt(result.covariance(j, j));
    if (!std::isfinite(result.standard_error[j])) throw std::overflow_error("class covariance overflow");
  }
  return result;
}
} // namespace geography::remote_sensing

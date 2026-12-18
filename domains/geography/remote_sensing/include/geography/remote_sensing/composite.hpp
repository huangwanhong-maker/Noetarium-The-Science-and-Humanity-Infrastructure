#pragma once

#include "optical.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <span>
#include <vector>

namespace geography::remote_sensing {

struct Composite {
  std::size_t clear_count = 0;
  std::size_t medoid_index = 0; // Index in the original span, including any masked pixels.
  Spectrum geomedian{};
  double median_distance = missing; // Median Euclidean distance from the geometric median.
  double stationarity = missing;    // Minimum subgradient norm of the mean distance.
  std::size_t iterations = 0;
  bool converged = false;
};

namespace detail {
inline double distance(const Spectrum& x, const Spectrum& y) {
  double sum = 0;
  for (std::size_t k = 0; k < x.size(); ++k) {
    double d = x[k] - y[k];
    sum += d * d;
  }
  return std::sqrt(sum);
}

struct Direction {
  Spectrum vector{};
  double reciprocal = 0;
  double length = 0;
  std::size_t coincident = 0;
};

inline Direction direction(const Spectrum& center, std::span<const Pixel> stack, std::span<const std::size_t> valid) {
  Direction d;
  for (auto i : valid) {
    const auto& x = stack[i].reflectance;
    double norm = distance(x, center);
    if (norm == 0) {
      ++d.coincident;
      continue;
    }
    d.reciprocal += 1 / norm;
    for (std::size_t k = 0; k < x.size(); ++k)
      d.vector[k] += (x[k] - center[k]) / norm;
  }
  d.length = distance(d.vector, {});
  return d;
}
} // namespace detail

// Exact Euclidean medoid, followed by modified Weiszfeld with explicit handling of
// coincident spectra (Vardi & Zhang, 2000). Equal weights within one aligned stack.
inline std::optional<Composite> composite(std::span<const Pixel> stack, double tolerance = 1e-9,
                                          std::size_t max_iterations = 512) {
  if (!(tolerance > 0 && tolerance < 1) || !max_iterations) throw std::invalid_argument("invalid geomedian controls");
  std::vector<std::size_t> valid;
  for (std::size_t i = 0; i < stack.size(); ++i)
    if (stack[i].clear()) valid.push_back(i);
  if (valid.empty()) return std::nullopt;
  Composite result;
  result.clear_count = valid.size();
  double best = std::numeric_limits<double>::infinity();
  for (auto i : valid) {
    double cost = 0;
    for (auto j : valid)
      cost += detail::distance(stack[i].reflectance, stack[j].reflectance);
    if (cost < best) {
      result.medoid_index = i;
      best = cost;
    }
  }

  // A geometric median among the observations must also be a medoid. Starting here
  // resolves repeated spectra and near-singular optima without adding pseudo-distances.
  auto& center = result.geomedian;
  center = stack[result.medoid_index].reflectance;
  for (;;) {
    const auto d = detail::direction(center, stack, valid);
    const double excess = std::max(0., d.length - d.coincident);
    result.stationarity = excess / valid.size();
    if (result.stationarity <= tolerance) {
      result.converged = true;
      break;
    }
    if (result.iterations >= max_iterations) return result;
    const double scale = excess / (d.length * d.reciprocal);
    for (std::size_t k = 0; k < center.size(); ++k)
      center[k] += scale * d.vector[k];
    ++result.iterations;
  }
  std::vector<double> distances;
  distances.reserve(valid.size());
  for (auto i : valid)
    distances.push_back(detail::distance(stack[i].reflectance, center));
  std::sort(distances.begin(), distances.end());
  result.median_distance = (distances[(valid.size() - 1) / 2] + distances[valid.size() / 2]) / 2;
  return result;
}
} // namespace geography::remote_sensing

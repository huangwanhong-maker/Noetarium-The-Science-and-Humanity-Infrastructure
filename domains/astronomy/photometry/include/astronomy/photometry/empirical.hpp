// Empirical pixel-response templates from aligned finite calibration stamps.
#pragma once

#include "forced.hpp"
#include <calx/linalg/eigen.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace astronomy::photometry {

struct ProfileBasis {
  std::vector<Image> profiles; // Unit-sum mean, then zero-sum shape changes.
  Image variances;             // Descending retained variances in scaled coordinates.
  double explained_fraction;
};

// Learn the same finite support in every stamp. A zero scale marks a fixed
// exclusion. Other scales are positive noise SDs, shared across the training set.
inline ProfileBasis learn_profiles(Shape shape, std::span<const Image> training, View scales, std::size_t modes,
                                   std::size_t max_pixels = 1024) {
  const auto n = shape.size();
  detail::check(scales, n);
  std::vector<std::size_t> active;
  for (std::size_t i = 0; i < n; ++i) {
    if (scales[i] < 0) throw std::invalid_argument("photometry: invalid calibration scale");
    if (scales[i] > 0) active.push_back(i);
  }
  const auto p = active.size();
  if (p > max_pixels) throw std::length_error("photometry: dense pixel covariance limit");
  if (training.size() < 2 || modes >= training.size() || modes >= p)
    throw std::invalid_argument("photometry: insufficient calibration support");
  detail::allocation(p, p);
  Image mean(n), row(p);
  Matrix scatter(p);
  std::size_t count = 0;
  // Multivariate Welford update on unit-sum profiles. The mean stays
  // in detector coordinates while scatter is scaled by the fixed noise.
  for (const auto& stamp : training) {
    if (stamp.size() != n) throw std::invalid_argument("photometry: wrong calibration shape");
    long double sum = 0;
    for (auto i : active)
      sum += stamp[i];
    detail::positive(double(sum));
    const double weight = double(count) / (count + 1);
    ++count;
    for (std::size_t j = 0; j < p; ++j) {
      const auto i = active[j];
      const double diff = double(stamp[i] / sum) - mean[i];
      mean[i] += diff / count;
      row[j] = diff / scales[i];
      for (std::size_t k = 0; k <= j; ++k)
        scatter(j, k) += weight * row[j] * row[k];
    }
  }
  detail::check(mean, n);
  detail::check(scatter.a, p * p);
  const auto eig = calx::linalg::symmetric_eigen(scatter);
  const double total = std::accumulate(eig.values.begin(), eig.values.end(), 0.);
  ProfileBasis out{{mean}, {}, total > 0 ? 0. : missing};
  for (std::size_t m = 0; m < modes; ++m) {
    const auto column = p - 1 - m;
    const double energy = eig.values[column];
    if (!(energy > 64 * p * std::numeric_limits<double>::epsilon() * eig.values.back()))
      throw std::domain_error("photometry: unsupported calibration mode");
    Image mode(n);
    for (std::size_t j = 0; j < p; ++j)
      mode[active[j]] = eig.vectors(j, column) * scales[active[j]];
    // Remove roundoff in the sum constraint and fix an arbitrary sign.
    const double offset = std::accumulate(mode.begin(), mode.end(), 0.);
    std::size_t largest = active[0];
    for (auto i : active) {
      mode[i] -= offset * mean[i];
      if (std::abs(mode[i]) > std::abs(mode[largest])) largest = i;
    }
    if (mode[largest] < 0)
      for (auto& x : mode)
        x = -x;
    detail::check(mode, n);
    out.profiles.push_back(std::move(mode));
    out.variances.push_back(energy / (count - 1));
    out.explained_fraction += energy / total;
  }
  return out;
}
} // namespace astronomy::photometry

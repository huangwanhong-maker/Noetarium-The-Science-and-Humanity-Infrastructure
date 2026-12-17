// Comparing a clustering data vector with a model when the covariance comes from
// N independent simulated surveys. Sellentin & Heavens (2016), equations 12 and 15.

#pragma once

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <astronomy/cosmology/inference.hpp>
#include <calx/linalg/dense.hpp>

namespace astronomy::large_scale_structure {

class MockErrors {
 public:
  explicit MockErrors(const std::vector<std::vector<double>>& mocks) : count_(mocks.size()) {
    const std::size_t p = mocks.empty() ? 0 : mocks.front().size();
    if (p == 0 || count_ <= p) throw std::invalid_argument("MockErrors needs more independent mocks than components");
    calx::linalg::Matrix covariance(p);
    std::vector<double> mean(p), delta(p);
    // Online, centred rank-one updates retain symmetry even with large means.
    for (std::size_t n = 0; n < count_; ++n) {
      const auto& row = mocks[n];
      if (row.size() != p) throw std::invalid_argument("mock dimensions differ");
      for (std::size_t i = 0; i < p; ++i) {
        if (!std::isfinite(row[i])) throw std::invalid_argument("nonfinite mock component");
        delta[i] = row[i] - mean[i];
        mean[i] += delta[i] / (n + 1);
      }
      const double w = static_cast<double>(n) / (n + 1);
      for (std::size_t i = 0; i < p; ++i)
        for (std::size_t j = 0; j <= i; ++j) covariance(i, j) += w * delta[i] * delta[j];
    }
    for (std::size_t i = 0; i < p; ++i)
      for (std::size_t j = 0; j <= i; ++j) {
        covariance(i, j) /= count_ - 1;
        if (!std::isfinite(covariance(i, j))) throw std::domain_error("nonfinite mock covariance");
        covariance(j, i) = covariance(i, j);
      }
    errors_ = cosmology::CorrelatedErrors(covariance);
  }

  // −2 log[L(model)/L(perfect fit)] with fixed sample covariance and the
  // independence-Jeffreys prior on the unknown covariance. No Hartlap factor.
  double deviance(const std::vector<double>& residual) const {
    return count_ * std::log1p(quadratic(residual) / (count_ - 1));
  }

  // Alternative Gaussian approximation with the expectation-corrected precision.
  double hartlap_chi_squared(const std::vector<double>& residual) const {
    if (count_ <= errors_.size() + 2) throw std::domain_error("Hartlap correction needs N > p + 2");
    const double factor = static_cast<double>(count_ - errors_.size() - 2) / (count_ - 1);
    return factor * quadratic(residual);
  }

 private:
  double quadratic(const std::vector<double>& residual) const {
    if (residual.size() != errors_.size()) throw std::invalid_argument("residual dimension differs from mocks");
    for (double v : residual) if (!std::isfinite(v)) throw std::invalid_argument("nonfinite residual");
    return errors_.chi_squared(residual);
  }
  std::size_t count_;
  cosmology::CorrelatedErrors errors_;
};

}  // namespace astronomy::large_scale_structure

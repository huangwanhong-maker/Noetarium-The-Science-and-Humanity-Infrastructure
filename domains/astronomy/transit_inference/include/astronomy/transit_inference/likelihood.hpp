// Jointly fit the transit and additive segment baselines. Whiten each
// design column once, then project it out for every transit trial.
#pragma once
#include "noise.hpp"
#include <calx/linalg/qr.hpp>

namespace astronomy::transit_inference {

using calx::linalg::Matrix;
using calx::linalg::Rectangular;

struct Trends {
  int degree = 1;                // -1 omits the polynomial
  std::vector<Vector> columns{}; // additional columns, separate slopes in each segment
};

struct Baseline {
  std::size_t segment;
  double center, scale;
  Vector coefficients;
  Matrix covariance; // conditional on the specified planet and noise
};

struct Evaluation {
  double chi2 = 0, log_likelihood = 0, restricted = 0;
  std::size_t residual_count = 0; // after baseline fitting
  std::vector<Baseline> baseline;
  Vector transit, trend, innovations, correlated;
};

class Likelihood {
  struct Block {
    std::size_t first, n;
    double center, scale;
    calx::linalg::Qr qr;
  };
  std::vector<Sample> samples_;
  Whitening whitening_;
  std::vector<Block> blocks_;
  std::vector<Vector> columns_;
  std::size_t dof_;
  double log_design_ = 0, jitter_;

  Vector residual(std::span<const double> mean) const {
    detail::size(mean, samples_.size());
    Vector y(mean.size());
    for (std::size_t i = 0; i < y.size(); ++i)
      y[i] = samples_[i].flux - mean[i];
    return y;
  }

public:
  Likelihood(std::span<const Sample> data, const Noise& noise = {}, const Trends& trends = {})
      : samples_(data.begin(), data.end()), whitening_(samples_, noise), dof_(data.size()), jitter_(noise.jitter) {
    if (trends.degree < -1 || trends.degree > 2)
      throw std::invalid_argument("transit inference: baseline degree must be -1,0,1 or 2");
    const auto count = static_cast<std::size_t>(trends.degree + 1);
    columns_.resize(count, Vector(data.size()));
    for (const auto& column : trends.columns) {
      detail::size(column, data.size());
      columns_.push_back(column);
    }
    const auto p = columns_.size();
    for (std::size_t first = 0; first < data.size();) {
      auto last = first + 1;
      while (last < data.size() && data[last].segment == data[first].segment)
        ++last;
      if (last - first <= p) throw std::invalid_argument("transit inference: too few data for the local baseline");
      const double center = std::midpoint(data[first].time, data[last - 1].time);
      const double half = data[last - 1].time - center, scale = half > 0 ? half : 1;
      blocks_.push_back({first, last - first, center, scale, {}});
      for (std::size_t i = first; i < last; ++i) {
        const double x = (data[i].time - center) / scale;
        if (count >= 1) columns_[0][i] = 1;
        if (count >= 2) columns_[1][i] = x;
        if (count == 3) columns_[2][i] = x * x;
      }
      dof_ -= p;
      first = last;
    }
    if (!p) return;
    std::vector<Vector> transformed;
    for (const auto& col : columns_)
      transformed.push_back(whitening_.apply(col));
    for (auto& block : blocks_) {
      Rectangular x(block.n, p);
      for (std::size_t j = 0; j < p; ++j)
        for (std::size_t i = 0; i < block.n; ++i)
          x(i, j) = transformed[j][block.first + i];
      block.qr = calx::linalg::qr(std::move(x), true, 1e-10);
      if (block.qr.rank != p) throw std::invalid_argument("transit inference: rank-deficient local baseline");
      for (std::size_t j = 0; j < p; ++j)
        log_design_ += 2 * std::log(std::abs(block.qr.factors(j, j)));
    }
  }

  std::size_t residual_count() const { return dof_; }
  std::span<const Sample> samples() const { return samples_; }
  Vector signal(const Planet& planet, std::size_t order = 8) const {
    Passage orbit(planet, order);
    Vector mean;
    mean.reserve(samples_.size());
    for (const auto& s : samples_)
      mean.push_back(orbit.flux(s.time, s.width));
    return mean;
  }

  // Coordinates in the whitened residual subspace. Their squared norm
  // equals the minimum chi-square over every local baseline coefficient.
  Vector project(std::span<const double> mean) const {
    const auto z = whitening_.apply(residual(mean));
    if (columns_.empty()) return z;
    Vector coordinates;
    coordinates.reserve(dof_);
    for (const auto& b : blocks_) {
      const auto y = calx::linalg::apply_qt(b.qr, std::span(z).subspan(b.first, b.n));
      coordinates.insert(coordinates.end(), y.begin() + columns_.size(), y.end());
    }
    return coordinates;
  }

  Evaluation assess(std::span<const double> mean) const {
    auto r = residual(mean);
    const auto z = whitening_.apply(r);
    Evaluation out;
    out.residual_count = dof_;
    out.transit.assign(mean.begin(), mean.end());
    out.trend.resize(mean.size());
    if (!columns_.empty()) {
      for (const auto& b : blocks_) {
        auto beta = calx::linalg::least_squares(b.qr, std::span(z).subspan(b.first, b.n));
        for (std::size_t i = b.first; i < b.first + b.n; ++i)
          for (std::size_t j = 0; j < columns_.size(); ++j)
            out.trend[i] += columns_[j][i] * beta[j];
        out.baseline.push_back(
            {samples_[b.first].segment, b.center, b.scale, std::move(beta), calx::linalg::normal_inverse(b.qr)});
      }
    }
    for (std::size_t i = 0; i < r.size(); ++i)
      r[i] -= out.trend[i];
    out.innovations = whitening_.apply(r);
    out.chi2 = std::inner_product(out.innovations.begin(), out.innovations.end(), out.innovations.begin(), 0.);
    const double raw = out.chi2 + whitening_.log_determinant();
    out.log_likelihood = -.5 * (raw + mean.size() * std::log(detail::turn));
    out.restricted = -.5 * (raw + log_design_ + dof_ * std::log(detail::turn));
    if (!std::isfinite(out.restricted) || !std::isfinite(out.log_likelihood))
      throw std::overflow_error("transit inference: likelihood outside numeric range");

    // Posterior mean of the integrated correlated process at the data
    // times, K C^{-1} r = r - diag(sigma_i^2+jitter^2) C^{-1} r.
    out.correlated = whitening_.adjoint(out.innovations);
    for (std::size_t i = 0; i < r.size(); ++i) {
      const auto s = samples_[i].error;
      out.correlated[i] = r[i] - (s * s + jitter_ * jitter_) * out.correlated[i];
    }
    return out;
  }
};

struct NoiseScores {
  Vector restricted;
  std::size_t best;
};

// The rows and the design must be identical for every candidate. Use an
// out-of-transit mask established before fitting or provide a fixed mean.
inline NoiseScores compare_noise(std::span<const Sample> data, std::span<const Noise> grid, const Trends& trends = {},
                                 std::span<const double> mean = {}) {
  if (grid.empty()) throw std::invalid_argument("transit inference: empty covariance grid");
  NoiseScores out{{}, 0};
  Vector quiet;
  if (mean.empty()) {
    quiet.assign(data.size(), 1);
    mean = quiet;
  }
  for (const auto& model : grid) {
    const auto fit = Likelihood(data, model, trends).assess(mean);
    out.restricted.push_back(fit.restricted);
    if (fit.restricted > out.restricted[out.best]) out.best = out.restricted.size() - 1;
  }
  return out;
}

} // namespace astronomy::transit_inference

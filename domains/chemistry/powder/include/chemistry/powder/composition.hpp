#pragma once

#include <chemistry/powder/inference.hpp>

namespace chemistry::powder {
using calx::linalg::Matrix;

// A weighed standard fixes each phase's response up to one common
// multiplier. The library, instrument and phase order must agree.
inline Vector fractions(const Vector& sample, const Vector& standard, const Vector& weighed) {
  if (sample.empty() || sample.size() != standard.size() || sample.size() != weighed.size())
    throw std::invalid_argument("unaligned phase calibration");
  Vector result(sample.size());
  double total = 0;
  for (std::size_t i = 0; i < sample.size(); ++i) {
    if (!(sample[i] >= 0 && standard[i] > 0 && weighed[i] > 0 && std::isfinite(sample[i]) &&
          std::isfinite(standard[i]) && std::isfinite(weighed[i])))
      throw std::invalid_argument("nonnegative sample and positive calibration required");
    result[i] = sample[i] / standard[i] * weighed[i];
    if (sample[i] && !result[i]) throw std::overflow_error("lost phase in calibration");
    total += result[i];
  }
  if (!(total > 0 && std::isfinite(total))) throw std::domain_error("unresolved total phase intensity");
  for (auto& value : result) value /= total;
  return result;
}

struct Composition {
  Vector mass;
  Matrix independent, paired_blocks;
  bool on_knot = false;
};

// The two scans share an angular grid. Standard deviations refer only to
// channels in the selected window. Block scores combine corresponding
// angles before squaring, allowing correlated errors in the calibration.
inline Composition quantify(const Fit& sample, const Fit& standard, const Vector& weighed,
                             const Vector& sample_sd, const Vector& standard_sd, std::size_t block_size) {
  const auto mass = fractions(sample.amplitudes, standard.amplitudes, weighed);
  const auto p = mass.size(), n = sample.residual.size();
  if (!block_size || block_size >= n || sample.begin != standard.begin || sample_sd.size() != n ||
      standard_sd.size() != n)
    throw std::invalid_argument("common angular window and at least two blocks required");
  const auto blocks = 1 + (n - 1) / block_size;
  Composition out{mass, Matrix(p), Matrix(p)};
  for (const Fit* fit : {&sample, &standard}) {
    if (fit->influence.rows != p || fit->influence.cols != n || fit->influence.a.size() != p * n ||
        fit->residual.size() != n || fit->status.size() != p)
      throw std::invalid_argument("malformed sensitivity matrix or unmatched channels");
    for (std::size_t i = 0; i < p; ++i) {
      if (!(fit->amplitudes[i] > 0)) throw std::domain_error("no regular covariance for an absent phase");
      if (fit->status[i] != Shift::interior && fit->status[i] != Shift::fixed) out.on_knot = true;
    }
  }
  auto outer = [p](Matrix& covariance, const Vector& v, double factor) {
    for (std::size_t i = 0; i < p; ++i)
      for (std::size_t j = 0; j < p; ++j) {
        covariance(i, j) += factor * v[i] * v[j];
        if (!std::isfinite(covariance(i, j))) throw std::overflow_error("nonfinite fraction covariance");
      }
  };
  Vector block(p), change(p);
  for (std::size_t channel = 0; channel < n; ++channel) {
    auto add = [&](const Fit& f, double sd, double sign) {
      if (!(sd >= 0 && std::isfinite(sd))) throw std::invalid_argument("invalid detector SD");
      double center = 0;
      for (std::size_t i = 0; i < p; ++i) {
        change[i] = sign * f.influence(i, channel) / f.amplitudes[i];
        center += mass[i] * change[i];
      }
      for (std::size_t i = 0; i < p; ++i) {
        const double derivative = mass[i] * (change[i] - center);
        block[i] += derivative * f.residual[channel];
        change[i] = derivative * sd;
      }
      outer(out.independent, change, 1.);
    };
    add(sample, sample_sd[channel], 1.);
    add(standard, standard_sd[channel], -1.);
    if ((channel + 1) % block_size == 0 || channel + 1 == n) {
      outer(out.paired_blocks, block, static_cast<double>(blocks) / static_cast<double>(blocks - 1));
      std::fill(block.begin(), block.end(), 0.);
    }
  }
  return out;
}
} // namespace chemistry::powder

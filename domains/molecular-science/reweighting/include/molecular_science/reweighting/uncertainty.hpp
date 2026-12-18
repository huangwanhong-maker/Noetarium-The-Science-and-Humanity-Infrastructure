// Joint long-run covariance of MBAR-derived scalar statistics.
// Sum the slots of a sweep before estimating any temporal correlations.
#pragma once

#include "fit.hpp"
#include <molecular_science/sampling/free_energy.hpp>
#include <optional>

namespace molecular_science::reweighting {
// Compare trapezoidal thermodynamic integration to an MBAR estimate on
// the SAME frames. The native derivatives are du/dlambda at the sampled
// state of each frame, in chronological order just like the energy rows.
inline Estimate integration(const Ensemble& fit, View lambda, View native) {
  const auto& origin = fit.origin();
  detail::check(lambda, fit.free_energies().size());
  detail::check(native, origin.size());
  const auto k = lambda.size();
  std::vector<long double> sums(k);
  Values mean(k), counts(k);
  for (std::size_t j = 0; j < origin.size(); ++j) {
    sums[origin[j]] += native[j];
    ++counts[origin[j]];
  }
  for (std::size_t i = 0; i < k; ++i)
    mean[i] = detail::number(sums[i] / counts[i]);
  const auto ti = sampling::thermodynamic_integration(lambda, mean);
  Estimate out{detail::number(ti), Values(origin.size())};
  for (std::size_t j = 0; j < origin.size(); ++j) {
    const auto i = origin[j];
    const long double width = static_cast<long double>(lambda[std::min(i + 1, k - 1)]) - lambda[i ? i - 1 : 0];
    out.influence[j] = detail::number(.5L * width * (static_cast<long double>(native[j]) - mean[i]) / counts[i]);
  }
  return out;
}

struct Uncertainty {
  Matrix covariance, independent_frames;
  std::vector<Matrix> contributions; // one covariance matrix per independent run
  double standard_error(std::size_t i) const {
    detail::require(i < covariance.n, "reweighting: unknown estimate");
    return std::sqrt(covariance(i, i));
  }
  std::optional<double> variance_ratio(std::size_t i) const {
    detail::require(i < covariance.n && i < independent_frames.n, "reweighting: unknown estimate");
    if (independent_frames(i, i) == 0) return {};
    return covariance(i, i) / independent_frames(i, i);
  }
};

namespace detail {
// A zero-padded moving sum gives the Bartlett kernel exactly, including
// the edge weights. This approach preserves positive semidefiniteness.
inline Matrix bartlett(const std::vector<std::vector<long double>>& x, std::size_t width) {
  const auto n = x.size(), d = x.front().size();
  require(width > 0 && width < n, "reweighting: bandwidth must be positive and shorter than its trajectory");
  std::vector<long double> window(d), gram(d * d);
  for (std::size_t t = 0; t < n + width - 1; ++t) {
    for (std::size_t i = 0; i < d; ++i) {
      if (t >= width) window[i] -= x[t - width][i];
      if (t < n) window[i] += x[t][i];
    }
    for (std::size_t i = 0; i < d; ++i)
      for (std::size_t j = 0; j <= i; ++j)
        gram[i * d + j] += window[i] * window[j];
  }
  // Scores are derivatives for unit masses and already include the
  // estimator's normalization. At width 1 use the usual sample correction.
  const long double factor = static_cast<long double>(n) / (n - 1) / width;
  Matrix out(d);
  for (std::size_t i = 0; i < d; ++i)
    for (std::size_t j = 0; j <= i; ++j)
      out(i, j) = out(j, i) = number(factor * gram[i * d + j]);
  return out;
}
} // namespace detail

inline Uncertainty covariance(const Ensemble& fit, std::span<const Estimate> estimates,
                              std::span<const std::size_t> widths) {
  const auto d = estimates.size();
  detail::require(d && d <= std::numeric_limits<std::size_t>::max() / d && widths.size() == fit.trajectories().size(),
                  "reweighting: missing estimates or invalid bandwidth list");
  for (const auto& e : estimates) {
    detail::check(e.influence, fit.origin().size());
    detail::require(std::isfinite(e.value), "reweighting: nonfinite estimate");
  }
  Uncertainty out{Matrix(d), Matrix(d), {}};
  std::size_t start = 0;
  for (std::size_t a = 0; a < widths.size(); ++a) {
    const auto& run = fit.trajectories()[a];
    detail::require(widths[a] > 0 && widths[a] < run.frames, "reweighting: insufficient trajectory length");
    std::vector<std::vector<long double>> x(run.frames, std::vector<long double>(d));
    for (std::size_t i = 0; i < d; ++i) {
      // Remove a constant score first to retain precision in near-null
      // contrasts. Center independent runs separately.
      long double mean = 0;
      for (std::size_t t = 0; t < run.frames; ++t) {
        for (std::size_t j = 0; j < run.slots.size(); ++j) {
          const auto& v = estimates[i].influence;
          x[t][i] += static_cast<long double>(v[start + t * run.slots.size() + j]) - v[start + j];
        }
        mean += x[t][i];
      }
      for (auto& y : x)
        y[i] -= mean / run.frames;
    }
    auto independent = detail::bartlett(x, 1);
    out.contributions.push_back(widths[a] == 1 ? independent : detail::bartlett(x, widths[a]));
    for (std::size_t i = 0; i < d * d; ++i) {
      out.independent_frames.a[i] =
          detail::number(static_cast<long double>(out.independent_frames.a[i]) + independent.a[i]);
      out.covariance.a[i] = detail::number(static_cast<long double>(out.covariance.a[i]) + out.contributions.back().a[i]);
    }
    start += run.frames * run.slots.size();
  }
  return out;
}

inline Uncertainty covariance(const Ensemble& fit, std::span<const Estimate> estimates, std::size_t width) {
  return covariance(fit, estimates, std::vector<std::size_t>(fit.trajectories().size(), width));
}
} // namespace molecular_science::reweighting

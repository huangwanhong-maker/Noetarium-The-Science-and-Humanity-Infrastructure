#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <stdexcept>
#include <vector>

namespace oceanography::reef_heat {

struct Pair {
  int day; // sequential calendar index, gaps allowed at fit time
  double surface, logger;
};

struct Calibration {
  double surface, offset, slope; // predict y = surface + offset + slope * (x - surface)
  double offset_variance, covariance, slope_variance;
  double prediction(double x) const { return surface + offset + slope * (x - surface); }
  double mean_variance(double x) const {
    if (!std::isfinite(x)) throw std::invalid_argument("nonfinite satellite predictor");
    const double d = x - surface;
    const double v = offset_variance + d * (2 * covariance + d * slope_variance);
    if (!std::isfinite(v)) throw std::overflow_error("nonfinite prediction variance");
    return std::max(0., v);
  }
};

namespace detail {
inline void celsius(double x) {
  if (!(x >= -100 && x <= 100)) throw std::invalid_argument("expected temperature in degrees Celsius");
}
template <class F> void bartlett(std::span<const Pair> pairs, unsigned bandwidth, F add) {
  if (bandwidth > 3660) throw std::invalid_argument("lag bandwidth");
  for (std::size_t j = 0; j < pairs.size(); ++j) {
    if (j && pairs[j].day <= pairs[j - 1].day) throw std::invalid_argument("strictly ordered calendar required");
    add(j, j, 1.);
    for (std::size_t i = j; i > 0;) {
      --i;
      const auto gap = static_cast<std::int64_t>(pairs[j].day) - pairs[i].day;
      if (gap > bandwidth) break;
      const double w = 1. - static_cast<double>(gap) / (1. + bandwidth);
      add(j, i, w);
      add(i, j, w);
    }
  }
}
} // namespace detail

// Centering makes the two normal equations diagonal. Treat the satellite
// series and its training mean as fixed in the covariance calculation.
inline Calibration fit(std::span<const Pair> pairs, unsigned bandwidth) {
  if (pairs.size() < 3) throw std::invalid_argument("need three or more paired dates");
  const double n = static_cast<double>(pairs.size());
  double x = 0, y = 0;
  for (auto p : pairs) {
    detail::celsius(p.surface);
    detail::celsius(p.logger);
    x += p.surface;
    y += p.logger;
  }
  x /= n;
  y /= n;
  double xy = 0, xx = 0;
  for (auto p : pairs) {
    const double t = p.surface - x;
    xx += t * t;
    xy += t * (p.logger - y);
  }
  if (xx <= 1e-12 * n) throw std::domain_error("no surface contrast");
  Calibration model{x, y - x, xy / xx, 0, 0, 0};
  std::vector<double> a, b;
  for (auto p : pairs) {
    const double residual = p.logger - model.prediction(p.surface);
    a.push_back(residual / n);
    b.push_back(residual * (p.surface - x) / xx);
  }
  detail::bartlett(pairs, bandwidth, [&](std::size_t j, std::size_t i, double w) {
    const double k = w * n / (n - 2);
    model.offset_variance += a[i] * a[j] * k;
    model.covariance += a[i] * b[j] * k;
    model.slope_variance += b[i] * b[j] * k;
  });
  model.offset_variance = std::max(0., model.offset_variance);
  model.slope_variance = std::max(0., model.slope_variance);
  return model;
}

struct Comparison {
  double raw_rmse, shifted_rmse, linear_rmse;
  double change, se; // fitted linear squared error minus offset-only squared error
};

inline Comparison compare(std::span<const Pair> pairs, const Calibration& model, unsigned bandwidth) {
  if (pairs.size() < 2 || !std::isfinite(model.surface) || !std::isfinite(model.offset) || !std::isfinite(model.slope))
    throw std::invalid_argument("invalid forecast comparison");
  const double n = static_cast<double>(pairs.size());
  double raw = 0, shifted = 0, linear = 0;
  std::vector<double> delta;
  for (auto p : pairs) {
    detail::celsius(p.surface);
    detail::celsius(p.logger);
    double a = p.surface - p.logger, b = a + model.offset, c = model.prediction(p.surface) - p.logger;
    raw += a * a;
    shifted += b * b;
    linear += c * c;
    delta.push_back(c * c - b * b);
  }
  const double change = (linear - shifted) / n;
  if (!std::isfinite(change)) throw std::overflow_error("invalid forecast errors");
  // Scale the centered loss differences before accumulating products.
  // Squaring finite losses can overflow even when the final SE fits.
  double scale = 0;
  for (auto& d : delta) {
    d -= change;
    scale = std::max(scale, std::abs(d));
  }
  if (!std::isfinite(scale)) throw std::overflow_error("unrepresentable centered loss");
  if (scale)
    for (auto& d : delta)
      d /= scale;
  double v = 0;
  detail::bartlett(pairs, bandwidth, [&](std::size_t j, std::size_t i, double w) { v += w * delta[j] * delta[i]; });
  const double se = scale * std::sqrt(std::max(0., v) / (n * (n - 1)));
  if (!std::isfinite(v) || !std::isfinite(se)) throw std::overflow_error("nonfinite forecast uncertainty");
  return {std::sqrt(raw / n), std::sqrt(shifted / n), std::sqrt(linear / n), change, se};
}

struct Heat {
  double weeks;
  int day; // calendar date of last observation
};

// For each contiguous full window, evaluate unrounded degree heating weeks
// and the smallest common temperature shift reaching a specified dose.
// Missing dates break the window. Negative shifts denote cooling.
// The gate compares binary floating-point anomalies without a tolerance.
// For exact centidegree measurements and thresholds, use stress.hpp.
struct Sensitivity {
  std::vector<Heat> doses;
  double shift;
  int first;
};

inline Sensitivity sensitivity(std::span<const int> dates, std::span<const double> celsius, double reference,
                               double target = 4., std::size_t length = 84, double gate = 1.) {
  detail::celsius(reference);
  if (celsius.size() != dates.size() || dates.empty() || !(target > 0 && target <= 1e6) || !(gate > 0 && gate <= 200) ||
      !length || length > 3660)
    throw std::invalid_argument("invalid heat sensitivity input");
  Sensitivity out{{}, std::numeric_limits<double>::infinity(), 0};
  std::vector<double> v;
  std::size_t start = 0;
  for (std::size_t i = 0; i < dates.size(); ++i) {
    detail::celsius(celsius[i]);
    if (i) {
      auto dt = static_cast<std::int64_t>(dates[i]) - dates[i - 1];
      if (dt <= 0) throw std::invalid_argument("calendar order");
      if (dt > 1) start = i;
    }
    if (i - start + 1 < length) continue;
    v.assign(celsius.begin() + i + 1 - length, celsius.begin() + i + 1);
    std::sort(v.rbegin(), v.rend());
    long double sum = 0, dose = 0;
    for (std::size_t k = 0; k < length; ++k) {
      const double anomaly = v[k] - reference;
      sum += anomaly;
      if (anomaly >= gate) dose += anomaly;
      const double shift = std::max(gate - anomaly, static_cast<double>((7.L * target - sum) / (k + 1)));
      if (shift < out.shift) {
        out.shift = shift;
        out.first = dates[i];
      }
    }
    out.doses.push_back({static_cast<double>(dose / 7), dates[i]});
  }
  if (out.doses.empty()) throw std::domain_error("no complete calendar window");
  return out;
}

} // namespace oceanography::reef_heat

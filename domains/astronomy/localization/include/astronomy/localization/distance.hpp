// Positive-distance law in a direction of an LVK three-dimensional sky map.
#pragma once
#include <calx/quadrature/gauss.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <numeric>
#include <utility>
#include <stdexcept>

namespace astronomy::localization {
class Distance {
  double scale_, shift_, s_, b_, left_, right_, den_, log_norm_, mean_, sd_;
  // r = scale * (u + shift). Cancel the constant in the Gaussian tail
  // and bound the radius factor even for a very large positive mean.
  double kernel(double u) const {
    double z = (u + shift_) / (1 + shift_);
    return z * z * std::exp(-.5 * (s_ * u) * (s_ * u) - b_ * u);
  }
  double integral(double a, double b, unsigned moment = 0, double center = 0) const {
    if (a >= b) return 0;
    static const auto rule = calx::quadrature::gauss_legendre(16);
    const auto panels = static_cast<unsigned>(std::ceil((b - a) / 2.5));
    double sum = 0;
    for (unsigned j = 0; j < panels; ++j) {
      const double x = std::lerp(a, b, static_cast<double>(j) / panels);
      const double y = std::lerp(a, b, static_cast<double>(j + 1) / panels);
      sum += rule.on(x, y, [&](double u) {
        double d = u - center;
        return kernel(u) * (moment == 2 ? d * d : moment == 1 ? d : 1.);
      });
    }
    return sum;
  }
  double coord(double r) const {
    if (!(r >= 0)) throw std::invalid_argument("nonnegative radial coordinate");
    return std::clamp(r / scale_ - shift_, left_, right_);
  }

public:
  Distance(double mu, double sigma) {
    if (!std::isfinite(mu) || !(std::isfinite(sigma) && sigma > 0)) throw std::invalid_argument("invalid radial law");
    const double m = mu / sigma;
    if (!std::isfinite(m) || std::abs(m) > 1e12) throw std::invalid_argument("unresolved radial scale");
    shift_ = std::max(0., m);
    const auto neg = std::max(0., -m);
    s_ = 1 / (1 + neg);
    b_ = neg * s_;
    scale_ = sigma * s_;
    // Endpoints where the nonconstant exponent reaches -55.
    left_ = -std::min(shift_, std::sqrt(110.));
    right_ = 110 / (std::hypot(b_, std::sqrt(110.) * s_) + b_);
    den_ = integral(left_, right_);
    log_norm_ = .5 * neg * neg + .5 * std::log(2 * std::numbers::pi) + std::log(sigma) - 3 * std::log(scale_) -
                2 * std::log1p(shift_) - std::log(den_);
    const auto mean_u = integral(left_, right_, 1) / den_;
    mean_ = scale_ * (shift_ + mean_u);
    sd_ = scale_ * std::sqrt(integral(left_, right_, 2, mean_u) / den_);
    if (!std::isfinite(log_norm_) || !std::isfinite(mean_) || !std::isfinite(sd_) || sd_ <= 0)
      throw std::overflow_error("radial law outside representable range");
  }
  double log_normalization() const { return log_norm_; }
  // Maximum of p(r|sky)/r^2, with the continuous limit at zero.
  double log_volume_peak() const { return -std::log(den_) - 3 * std::log(scale_) - 2 * std::log1p(shift_); }
  // Level set at a log density 'drop' below that maximum. Solve the
  // quadratic after removing the large negative-mean Gaussian constant.
  std::pair<double, double> interval(double drop) const {
    if (!(drop >= 0 && std::isfinite(drop))) throw std::invalid_argument("invalid density drop");
    double radius = std::sqrt(2.) * std::sqrt(drop);
    double end = drop == 0 ? 0 : radius * (radius / (std::hypot(b_, s_ * radius) + b_));
    const auto lo = scale_ * std::max(0., shift_ - radius), hi = scale_ * (shift_ + end);
    if (!std::isfinite(hi)) throw std::overflow_error("unrepresentable radius");
    return {lo, hi};
  }
  double mean() const { return mean_; }
  double standard_deviation() const { return sd_; }
  double density(double r) const {
    if (!(r >= 0)) throw std::invalid_argument("nonnegative radial coordinate");
    double u = r / scale_ - shift_;
    return u < left_ || u > right_ ? 0 : kernel(u) / den_ / scale_;
  }
  double probability(double lo, double hi) const {
    if (!(lo <= hi)) throw std::invalid_argument("radial interval order");
    return std::clamp(integral(coord(lo), coord(hi)) / den_, 0., 1.);
  }
  double cdf(double r) const { return probability(0, r); }
  double quantile(double p) const {
    if (!(p >= 0 && p <= 1)) throw std::invalid_argument("invalid radial probability");
    if (p == 0) return 0;
    if (p == 1) return std::numeric_limits<double>::infinity();
    double a = left_, b = right_;
    for (int i = 0; i < 64; ++i) {
      double m = std::midpoint(a, b);
      if (m == a || m == b) break;
      bool below = p <= .5 ? (integral(left_, m) < p * den_) : (integral(m, right_) > (1 - p) * den_);
      if (below)
        a = m;
      else
        b = m;
    }
    return scale_ * (std::midpoint(a, b) + shift_);
  }
};
} // namespace astronomy::localization

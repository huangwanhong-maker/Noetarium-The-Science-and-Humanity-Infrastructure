// Independent narrowband Gaussian estimates. All spectral shapes
// describe Omega_GW, so the detector transfer is applied exactly once.
#pragma once

#include "response.hpp"
#include <calx/linalg/qr.hpp>
#include <numeric>
#include <utility>

namespace astronomy::stochastic_gw {
struct Power {
  double slope;
  double reference = 25.;
  double operator()(double hz) const {
    detail::require(detail::positive(hz) && detail::positive(reference) && std::isfinite(slope),
                    "stochastic GW: invalid power law");
    return detail::positive_number(std::exp(slope * (std::log(hz) - std::log(reference))));
  }
};

struct Broken {
  double low, high, turnover, sharpness, reference = 25.;
  double operator()(double hz) const {
    detail::require(detail::positive(hz) && detail::positive(turnover) && detail::positive(reference) &&
                        detail::positive(sharpness) && std::isfinite(low) && std::isfinite(high),
                    "stochastic GW: invalid broken power law");
    const auto curve = [&](double f) {
      const double x = std::log(f) - std::log(turnover), t = sharpness * x;
      // Use the asymptotic slope on the appropriate side of the break.
      return (x < 0 ? low : high) * x + (high - low) * std::log1p(std::exp(-std::abs(t))) / sharpness;
    };
    return detail::positive_number(std::exp(curve(hz) - curve(reference)));
  }
};

struct Statistic {
  double score, information; // log[L(A)/L(0)] = A*score - A^2*information/2
  void validate() const {
    detail::require(detail::positive(information) && std::isfinite(score), "stochastic GW: invalid statistic");
  }
  double amplitude() const {
    validate();
    return detail::number(static_cast<long double>(score) / information);
  }
  double sigma() const {
    validate();
    return 1. / std::sqrt(information);
  }
  double snr() const { return detail::number(static_cast<long double>(score) * sigma()); }
};

namespace detail {
struct Sum {
  long double score = 0, info = 0;
  void add(Bin bin, double shape) {
    bin.validate();
    require(std::isfinite(shape), "stochastic GW: nonfinite shape");
    const long double z = static_cast<long double>(bin.response) * shape / bin.sigma;
    score += z * bin.value / bin.sigma;
    info += z * z;
  }
  Statistic finish() const {
    if (!(info > 0)) throw std::domain_error("stochastic GW: no sensitivity to template");
    return {number(score), positive_number(info)};
  }
};
} // namespace detail

template <class Shape> Statistic filter(Data data, Shape shape) {
  detail::Sum sum;
  for (auto b : data)
    sum.add(b, shape(b.hz));
  return sum.finish();
}

struct Combined {
  Spectrum bins; // one normalized Omega estimate per informative frequency
  double residual_chi_square = 0.;
  std::size_t residual_dof = 0;
};

// Exact sufficient compression at identical frequencies for any common
// isotropic spectrum and fixed calibration. Zero response contributes
// only to the residual. Align rounded grids explicitly before merging.
inline Combined stack(Spectrum data) {
  for (auto b : data)
    b.validate();
  std::sort(data.begin(), data.end(), [](Bin a, Bin b) { return a.hz < b.hz; });
  Combined out;
  long double residual = 0;
  for (std::size_t start = 0; start < data.size();) {
    auto end = start;
    detail::Sum sum;
    while (end < data.size() && data[end].hz == data[start].hz)
      sum.add(data[end++], 1.);
    double omega = 0.;
    if (sum.info > 0) {
      const auto fit = sum.finish();
      omega = fit.amplitude();
      out.bins.push_back({data[start].hz, omega, fit.sigma()});
    }
    for (std::size_t i = start; i < end; ++i) {
      const auto& b = data[i];
      const long double z = (b.value - static_cast<long double>(omega) * b.response) / b.sigma;
      residual += z * z;
    }
    start = end;
  }
  if (out.bins.empty()) throw std::domain_error("stochastic GW: no informative bins");
  out.residual_chi_square = detail::number(residual);
  out.residual_dof = data.size() - out.bins.size();
  return out;
}

// Lowest frequency at which a given fraction of the total squared
// signal-to-noise ratio has accumulated. The input must be ordered.
template <class Shape> double information_edge(Data ordered, Shape shape, double fraction) {
  detail::require(fraction > 0 && fraction <= 1, "stochastic GW: invalid information fraction");
  detail::Sum sum;
  std::vector<long double> cumulative;
  double last = 0;
  for (auto b : ordered) {
    detail::require(b.hz >= last, "stochastic GW: unsorted frequencies");
    sum.add(b, shape(b.hz));
    cumulative.push_back(sum.info);
    last = b.hz;
  }
  sum.finish();
  const auto i = std::lower_bound(cumulative.begin(), cumulative.end(), fraction * sum.info);
  return ordered[std::size_t(i - cumulative.begin())].hz;
}

using calx::linalg::Matrix;
struct Components {
  Values amplitude;
  Matrix covariance, template_correlation;
  double residual_chi_square;
  std::size_t residual_dof;
};

// One row of template values per component, in data order. Solve the
// column-normalized whitened model by pivoted QR. Signed amplitudes.
inline Components separate(Data data, std::span<const Values> shapes, double tolerance = 1.e-10) {
  const auto n = data.size(), k = shapes.size();
  detail::require(k && n >= k && n <= std::numeric_limits<std::size_t>::max() / k && tolerance > 0 && tolerance < 1,
                  "stochastic GW: invalid component fit shape or tolerance");
  calx::linalg::Rectangular x(n, k);
  Values y(n), norm(k);
  for (const auto& s : shapes)
    detail::require(s.size() == n, "stochastic GW: unequal template lengths");
  for (std::size_t i = 0; i < n; ++i) {
    const auto& b = data[i];
    b.validate();
    y[i] = detail::number(static_cast<long double>(b.value) / b.sigma);
    for (std::size_t j = 0; j < k; ++j) {
      x(i, j) = detail::number(static_cast<long double>(b.response) * shapes[j][i] / b.sigma);
      norm[j] = std::hypot(norm[j], x(i, j));
    }
  }
  for (std::size_t j = 0; j < k; ++j) {
    if (!detail::positive(norm[j])) throw std::domain_error("stochastic GW: blind component");
    for (std::size_t i = 0; i < n; ++i)
      x(i, j) /= norm[j];
  }
  Matrix correlation(k);
  for (std::size_t j = 0; j < k; ++j)
    for (std::size_t l = 0; l <= j; ++l) {
      long double s = 0;
      for (std::size_t i = 0; i < n; ++i)
        s += static_cast<long double>(x(i, j)) * x(i, l);
      correlation(j, l) = correlation(l, j) = detail::number(s);
    }
  const auto qr = calx::linalg::qr(std::move(x), true, tolerance);
  if (qr.rank != k) throw std::domain_error("stochastic GW: unresolved template combination");
  auto amplitudes = calx::linalg::least_squares(qr, y);
  for (std::size_t j = 0; j < k; ++j)
    amplitudes[j] = detail::number(amplitudes[j] / norm[j]);
  // R^{-1} in pivot order. Undo both permutation and scaling when
  // projecting unit-variance measurement errors to coefficient space.
  Matrix inverse(k), cov(k);
  for (std::size_t j = 0; j < k; ++j)
    for (std::size_t i = j + 1; i-- > 0;) {
      long double z = i == j ? 1. : 0.;
      for (std::size_t l = i + 1; l <= j; ++l)
        z -= static_cast<long double>(qr.factors(i, l)) * inverse(l, j);
      inverse(i, j) = detail::number(z / qr.factors(i, i));
    }
  for (std::size_t i = 0; i < k; ++i)
    for (std::size_t j = 0; j <= i; ++j) {
      long double s = 0;
      for (std::size_t l = i; l < k; ++l)
        s += static_cast<long double>(inverse(i, l)) * inverse(j, l);
      const auto a = qr.permutation[i], b = qr.permutation[j];
      cov(a, b) = cov(b, a) = detail::number(s / norm[a] / norm[b]);
      if (a == b) detail::positive_number(cov(a, b));
    }
  const auto transformed = calx::linalg::apply_qt(qr, y);
  long double chi = 0;
  for (std::size_t i = k; i < n; ++i)
    chi += static_cast<long double>(transformed[i]) * transformed[i];
  return {std::move(amplitudes), std::move(cov), std::move(correlation), detail::number(chi), n - k};
}

struct Tangent {
  double omega, slope; // limiting power law evaluated at the query frequency
};

// Continuous power-law integrated curve. For each frequency maximize
// A(alpha) f^alpha at a prescribed expected SNR. The log objective is
// concave, its derivative the difference in log frequency from the
// current information-weighted mean, its curvature -2 times the variance.
class Sensitivity {
  Values x_, weight_;
  struct Moment {
    double log_info, mean, variance;
  };
  Moment evaluate(double alpha) const {
    double peak = -std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < x_.size(); ++i)
      peak = std::max(peak, weight_[i] + 2 * alpha * x_[i]);
    detail::number(peak);
    long double total = 0, first = 0, second = 0;
    const long double center = x_[0];
    for (std::size_t i = 0; i < x_.size(); ++i) {
      const auto w = std::exp(weight_[i] + 2 * alpha * x_[i] - peak);
      const auto d = x_[i] - center;
      total += w;
      first += d * w;
      second += d * d * w;
    }
    const auto mean = first / total;
    return {detail::number(peak + std::log(total)), detail::number(mean + center),
            detail::number(std::max(0.L, second / total - mean * mean))};
  }

public:
  explicit Sensitivity(Data data) {
    for (auto b : data) {
      b.validate();
      if (b.response == 0) continue;
      x_.push_back(std::log(b.hz));
      weight_.push_back(2. * (std::log(std::abs(b.response)) - std::log(b.sigma)));
    }
    detail::require(!x_.empty(), "stochastic GW: no usable sensitivity");
  }
  Tangent envelope(double hz, double min_slope, double max_slope, double snr = 1.) const {
    detail::require(detail::positive(hz) && std::isfinite(min_slope) && std::isfinite(max_slope) &&
                        min_slope <= max_slope && detail::positive(snr),
                    "stochastic GW: invalid sensitivity request");
    const double target = std::log(hz);
    auto lo = min_slope, hi = max_slope;
    const auto value = [&](double a, const Moment& m) {
      return Tangent{detail::positive_number(std::exp(std::log(snr) + a * target - .5 * m.log_info)), a};
    };
    auto left = evaluate(lo);
    if (left.mean >= target || lo == hi) return value(lo, left);
    auto right = evaluate(hi);
    if (right.mean <= target) return value(hi, right);
    auto a = std::midpoint(lo, hi);
    for (int i = 0; i < 100; ++i) {
      const auto m = evaluate(a);
      const double residual = target - m.mean;
      if (std::abs(residual) < 1.e-13 || a == lo || a == hi) return value(a, m);
      if (residual > 0)
        lo = a;
      else
        hi = a;
      const auto next = m.variance > 0 ? a + .5 * residual / m.variance : lo;
      a = next > lo && next < hi ? next : std::midpoint(lo, hi);
    }
    throw std::runtime_error("stochastic GW: unresolved power-law envelope");
  }
};
} // namespace astronomy::stochastic_gw

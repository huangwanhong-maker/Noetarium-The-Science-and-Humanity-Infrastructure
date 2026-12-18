// Conjugate regression on a candidate segment of an irregular satellite series.
#pragma once

#include <geography/remote_sensing/monitoring.hpp>
#include <calx/special_functions/gamma.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::trajectories {
using remote_sensing::Day;
using remote_sensing::Days;
using remote_sensing::Observation;
using remote_sensing::year_days;
using Vector = std::vector<double>;

// Given variance v, coefficient prior SDs equal sqrt(v) times the supplied
// factors. v has an inverse gamma prior whose expectation is noise_rms^2.
struct Prior {
  double level, noise_rms;
  double level_scale = 5, trend_scale = 1, season_scale = 1;
  double shape = 3;
};

struct Options {
  std::size_t max_breaks = 5;
  unsigned harmonics = 1; // 0, 1 or 2 annual Fourier pairs.
  std::size_t min_clear = 18;
  Days min_span{365};
  unsigned min_months = 8; // Distinct calendar months of year with clear data.
  double hazard_per_year = .15;
};

namespace detail {
inline constexpr double impossible = -std::numeric_limits<double>::infinity();
inline constexpr std::size_t extent = 6;
using Row = std::array<double, extent>;
using Matrix = std::array<Row, extent>;
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline double check(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("trajectories: numerical range exceeded");
  return x;
}
inline void date(Day d) {
  using namespace std::chrono;
  if (d < sys_days{year::min() / January / 1} || d > sys_days{year::max() / December / 31})
    throw std::invalid_argument("trajectories: date outside the supported calendar");
}
inline Row design(Day d, Day start) {
  date(d);
  const double t = (d - start).count() / year_days;
  const double phi = 2 * std::numbers::pi * (d.time_since_epoch().count() / year_days);
  return {1., t, std::cos(phi), std::sin(phi), std::cos(2 * phi), std::sin(2 * phi)};
}
inline double add(double x, double y) {
  if (x == impossible) return y;
  if (y == impossible) return x;
  return std::max(x, y) + std::log1p(std::exp(-std::abs(x - y)));
}
} // namespace detail

struct Student {
  double location, scale, df;
  double variance() const { return scale * scale * (df / (df - 2)); }
  double cdf(double y) const {
    if (std::isnan(y)) throw std::invalid_argument("trajectories: invalid CDF argument");
    const double t = (y - location) / scale;
    // Use the central probability near zero. The usual two-sided
    // argument df/(df+t^2) can round to one around the median.
    if (std::abs(t) < 1) {
      const double middle = calx::special_functions::beta_i(.5, df / 2, t * t / (df + t * t));
      return .5 + std::copysign(.5 * middle, t);
    }
    const double half = .5 * calx::special_functions::student_t_two_sided(t, df);
    return t < 0 ? half : 1 - half;
  }
  double log_density(double y) const {
    const double u = std::abs((y - location) / scale) / std::sqrt(df);
    return std::lgamma((df + 1) / 2) - std::lgamma(df / 2) - std::log(scale) - .5 * std::log(df * std::numbers::pi) -
           (df + 1) * std::log(std::hypot(1., u));
  }
};

struct Segment {
  std::size_t begin, end; // Half-open indices in the clear series.
  Day first, last;
  std::size_t terms;
  detail::Row coefficients; // Intercept at first, slope per year, then cosine and sine pairs.
  detail::Matrix inverse_precision;
  double shape, rate, log_likelihood; // Inverse gamma parameters and integrated log likelihood.

  Student at(Day when, bool include_noise = false) const {
    if (terms > coefficients.size() || terms < 2) throw std::invalid_argument("trajectories: invalid segment");
    const auto x = detail::design(when, first);
    double mean = 0, variance = include_noise ? 1. : 0.;
    for (std::size_t i = 0; i < terms; ++i) {
      mean += x[i] * coefficients[i];
      for (std::size_t j = 0; j < terms; ++j)
        variance += x[i] * x[j] * inverse_precision[i][j];
    }
    if (!detail::positive(variance)) throw std::runtime_error("trajectories: invalid prediction variance");
    return {detail::check(mean), detail::check(std::sqrt(rate / shape * variance)), 2 * shape};
  }
  Student trend() const { return {coefficients[1], std::sqrt(rate / shape * inverse_precision[1][1]), 2 * shape}; }
};

namespace detail {
// Update the QR factor of [prior precision root; X] with a Givens
// rotation per column. Carry along centered responses, accumulating
// discarded squares to avoid subtracting nearly equal residual sums.
class Regression {
  std::size_t terms;
  Prior prior;
  Matrix r{};
  Row rhs{};
  double log_root = 0, rate;
  std::size_t count = 0;

public:
  Regression(Prior p, unsigned h) : terms(2 + 2 * h), prior(p), rate((p.shape - 1) * p.noise_rms * p.noise_rms) {
    for (std::size_t j = 0; j < terms; ++j) {
      const auto scale = j == 0 ? p.level_scale : j == 1 ? p.trend_scale : p.season_scale;
      r[j][j] = 1 / scale;
      log_root -= std::log(scale);
    }
    if (!positive(rate)) throw std::invalid_argument("trajectories: invalid prior variance");
  }
  void update(Row x, double value) {
    double y = value - prior.level;
    for (std::size_t j = 0; j < terms; ++j) {
      const double h = std::hypot(r[j][j], x[j]), c = r[j][j] / h, s = x[j] / h;
      r[j][j] = h;
      for (std::size_t k = j + 1; k < terms; ++k) {
        const double a = r[j][k];
        r[j][k] = c * a + s * x[k];
        x[k] = c * x[k] - s * a;
      }
      const double a = rhs[j];
      rhs[j] = c * a + s * y;
      y = c * y - s * a;
    }
    rate = check(rate + .5 * y * y);
    ++count;
  }
  double evidence() const {
    const double a = prior.shape, b = (a - 1) * prior.noise_rms * prior.noise_rms, post = a + .5 * count;
    double log_det = 0;
    for (std::size_t j = 0; j < terms; ++j)
      log_det += std::log(r[j][j]);
    return check(-.5 * count * std::log(2 * std::numbers::pi) + log_root - log_det + a * std::log(b) -
                 post * std::log(rate) + std::lgamma(post) - std::lgamma(a));
  }
  Segment summary(std::size_t begin, Day first, Day last) const {
    Row beta = rhs;
    Matrix inverse{}, v{};
    for (std::size_t j = terms; j-- > 0;) {
      for (std::size_t k = j + 1; k < terms; ++k)
        beta[j] -= r[j][k] * beta[k];
      beta[j] = check(beta[j] / r[j][j]);
      for (std::size_t l = j; l < terms; ++l) {
        double z = (j == l);
        for (std::size_t k = j + 1; k <= l; ++k)
          z -= r[j][k] * inverse[k][l];
        inverse[j][l] = z / r[j][j];
      }
    }
    beta[0] += prior.level;
    for (std::size_t j = 0; j < terms; ++j)
      for (std::size_t k = 0; k < terms; ++k)
        for (std::size_t l = std::max(j, k); l < terms; ++l)
          v[j][k] += inverse[j][l] * inverse[k][l];
    return {begin, begin + count, first, last, terms, beta, v, prior.shape + .5 * count, rate, evidence()};
  }
};
} // namespace detail

} // namespace geography::trajectories

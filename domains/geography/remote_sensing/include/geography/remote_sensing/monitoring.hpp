#pragma once

#include "optical.hpp"

#include <calx/linalg/qr.hpp>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <numbers>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::remote_sensing {

using Day = std::chrono::sys_days;
using Days = std::chrono::days;
inline constexpr double year_days = 365.2425;

struct Observation {
  Day date;
  double value = missing;
};

struct FitOptions {
  unsigned harmonics = 1; // One or two.
  std::size_t min_clear = 24;
  Days min_span{730};
  double max_phase_gap_days = 90;
  double huber_cutoff = 1.345; // In units of the supplied observation noise.
  std::size_t max_iterations = 100;
};

struct Prediction {
  double mean;
  double mean_se; // Conditional on the final regression weights and noise scale.
  double observation_sd;
};

namespace detail {
inline void valid_date(Day d) {
  using namespace std::chrono;
  if (d < sys_days{year::min() / January / 1} || d > sys_days{year::max() / December / 31})
    throw std::invalid_argument("invalid optical date");
}
inline void validate(std::span<const Observation> series) {
  for (std::size_t i = 0; i < series.size(); ++i) {
    valid_date(series[i].date);
    if (std::isinf(series[i].value) || (i && series[i - 1].date >= series[i].date))
      throw std::invalid_argument("expected strictly increasing dates and finite indices or NaN");
  }
}
inline std::array<double, 6> design(Day date, Day start) {
  const double t = (date - start).count() / year_days, phase = 2 * std::numbers::pi * t;
  return {1, t, std::cos(phase), std::sin(phase), std::cos(2 * phase), std::sin(2 * phase)};
}
inline double median(std::vector<double> v) {
  std::sort(v.begin(), v.end());
  return std::midpoint(v[v.size() / 2], v[(v.size() - 1) / 2]);
}
} // namespace detail

class SeasonalFit {
public:
  // Intercept at origin, linear slope per year, cos/sin pairs in harmonic order.
  std::span<const double> coefficients() const { return beta_; }
  const calx::linalg::Matrix& covariance() const { return covariance_; }
  Day origin() const { return origin_; }
  Day last_clear() const { return last_clear_; }
  Day training_end() const { return end_; }
  double max_phase_gap_days() const { return max_phase_gap_; }
  std::size_t clear_count() const { return clear_count_; }
  std::size_t downweighted_count() const { return downweighted_; }
  std::size_t iterations() const { return iterations_; }
  double noise() const { return noise_; }

  Prediction predict(Day date) const {
    detail::valid_date(date);
    const auto x = detail::design(date, origin_);
    double mean = 0, var = 0;
    for (std::size_t i = 0; i < beta_.size(); ++i) {
      mean += x[i] * beta_[i];
      for (std::size_t j = 0; j < beta_.size(); ++j)
        var += x[i] * covariance_(i, j) * x[j];
    }
    if (!std::isfinite(mean) || !std::isfinite(var)) throw std::overflow_error("unstable optical prediction");
    const double se = std::sqrt(std::max(var, 0.));
    return {mean, se, std::hypot(noise_, se)};
  }

private:
  SeasonalFit() = default;
  Day origin_{}, last_clear_{}, end_{};
  std::vector<double> beta_;
  calx::linalg::Matrix covariance_;
  double noise_ = 0, max_phase_gap_ = 0;
  std::size_t clear_count_ = 0, downweighted_ = 0, iterations_ = 0;
  friend SeasonalFit fit_baseline(std::span<const Observation>, double, FitOptions);
};

// Fixed-scale Huber regression by iteratively reweighted pivoted QR. Sigma is a
// caller-supplied noise floor in index units. No data from the monitored period enter.
inline SeasonalFit fit_baseline(std::span<const Observation> training, double sigma, FitOptions options = {}) {
  if ((options.harmonics != 1 && options.harmonics != 2) || !options.max_iterations || options.min_span <= Days{0} ||
      !(options.max_phase_gap_days > 0 && options.max_phase_gap_days <= year_days) ||
      !(sigma > 0 && std::isfinite(sigma)) || !(options.huber_cutoff > 0 && std::isfinite(options.huber_cutoff * sigma)))
    throw std::invalid_argument("invalid seasonal fit controls");
  detail::validate(training);
  std::vector<Observation> clear;
  for (auto x : training)
    if (!std::isnan(x.value)) clear.push_back(x);
  const std::size_t n = clear.size(), p = 2 + 2 * options.harmonics;
  if (n <= p || n < options.min_clear || clear.back().date - clear.front().date < options.min_span)
    throw std::invalid_argument("too few clear observations or too short a baseline");

  SeasonalFit fit;
  fit.clear_count_ = n;
  fit.origin_ = clear.front().date;
  fit.last_clear_ = clear.back().date;
  fit.end_ = training.back().date;

  std::vector<double> phases;
  std::vector<std::array<double, 6>> design;
  for (auto x : clear) {
    design.push_back(detail::design(x.date, fit.origin_));
    phases.push_back(std::fmod(double((x.date - fit.origin_).count()), year_days));
  }
  std::sort(phases.begin(), phases.end());
  fit.max_phase_gap_ = year_days + phases.front() - phases.back();
  for (std::size_t i = 1; i < n; ++i)
    fit.max_phase_gap_ = std::max(fit.max_phase_gap_, phases[i] - phases[i - 1]);
  if (fit.max_phase_gap_ > options.max_phase_gap_days) throw std::invalid_argument("insufficient seasonal coverage");

  std::vector<double> weight(n, 1), response(n), residual(n);
  const double cutoff = options.huber_cutoff * sigma;
  for (std::size_t iter = 0; iter < options.max_iterations; ++iter) {
    calx::linalg::Rectangular A(n, p);
    for (std::size_t i = 0; i < n; ++i) {
      double w = std::sqrt(weight[i]);
      for (std::size_t j = 0; j < p; ++j)
        A(i, j) = w * design[i][j];
      response[i] = w * clear[i].value;
    }
    const auto qr = calx::linalg::qr(std::move(A));
    if (qr.rank != p) throw std::invalid_argument("rank deficient seasonal baseline");
    fit.beta_ = calx::linalg::least_squares(qr, response);
    double change = 0;
    fit.downweighted_ = 0;
    for (std::size_t i = 0; i < n; ++i) {
      residual[i] = clear[i].value - std::inner_product(fit.beta_.begin(), fit.beta_.end(), design[i].begin(), 0.);
      if (!std::isfinite(residual[i])) throw std::overflow_error("unstable seasonal residual");
      const double error = std::abs(residual[i]);
      double next = error > cutoff ? cutoff / error : 1.;
      if (next < 1) ++fit.downweighted_;
      change = std::max(change, std::abs(next - weight[i]));
      weight[i] = next;
    }
    if (change <= 1e-10) {
      fit.iterations_ = iter + 1;
      const double middle = detail::median(residual);
      for (double& r : residual)
        r = std::abs(r - middle);
      fit.noise_ = std::max(sigma, 1.482602218505602 * detail::median(residual));
      fit.covariance_ = calx::linalg::normal_inverse(qr);
      for (double& c : fit.covariance_.a) {
        c *= fit.noise_ * fit.noise_;
        if (!std::isfinite(c)) throw std::overflow_error("unstable seasonal covariance");
      }
      return fit;
    }
  }
  throw std::runtime_error("Huber seasonal regression failed to converge");
}

// Peak phase of the annual component only, measured from the training origin.
// The local delta-method approximation is unreliable for very weak seasonality.
struct AnnualCycle {
  double amplitude, amplitude_se;
  double peak_days, peak_se_days;
};

inline std::optional<AnnualCycle> annual_cycle(const SeasonalFit& fit, double min_signal = 2) {
  if (!(min_signal >= 0 && std::isfinite(min_signal))) throw std::invalid_argument("invalid annual signal threshold");
  const auto b = fit.coefficients();
  const double a = b[2], s = b[3], r = std::hypot(a, s);
  if (!(r > 0)) return std::nullopt;
  const auto& c = fit.covariance();
  const double u = a / r, v = s / r;
  const double amplitude_se = std::sqrt(std::max(0., u * u * c(2, 2) + 2 * u * v * c(2, 3) + v * v * c(3, 3)));
  if (r <= min_signal * amplitude_se) return std::nullopt;
  constexpr double factor = year_days / (2 * std::numbers::pi);
  const double time_se = factor * std::sqrt(std::max(0., v * v * c(2, 2) - 2 * u * v * c(2, 3) + u * u * c(3, 3))) / r;
  double peak = factor * std::atan2(s, a);
  if (peak < 0) peak += year_days;
  return AnnualCycle{r, amplitude_se, peak, time_se};
}

struct MonitorOptions {
  double threshold = 3; // Signed residual magnitude, in predictive SD.
  std::size_t min_observations = 3;
  Days min_duration{14};
  Days max_gap{45};
  Days max_horizon{730}; // From last clear baseline measurement.
};

struct Event {
  std::optional<Day> last_in_band; // Prior held-out observation below the threshold.
  Day first, confirmed, last;
  double peak_z; // Signed.
  std::size_t count;
};

struct Monitoring {
  std::vector<double> z; // Aligned with the entire held-out series, including NaNs.
  std::vector<Event> events;
  std::size_t clear_count = 0;
  Days longest_gap{}; // From the last clear baseline measurement through the last input date.
};

// A normal observation, a sign change, or a long unobserved interval breaks persistence.
inline Monitoring monitor(const SeasonalFit& fit, std::span<const Observation> series, MonitorOptions opts = {}) {
  if (!(opts.threshold > 0 && std::isfinite(opts.threshold)) || opts.min_observations < 2 || opts.min_duration < Days{0} ||
      opts.max_gap <= Days{0} || opts.max_horizon <= Days{0})
    throw std::invalid_argument("invalid optical monitoring controls");
  detail::validate(series);
  if (!series.empty() &&
      (series.front().date <= fit.training_end() || series.back().date - fit.last_clear() > opts.max_horizon))
    throw std::invalid_argument("overlapping or out-of-horizon monitoring data");

  Monitoring result;
  result.z.reserve(series.size());
  Day previous = fit.last_clear();
  std::optional<Day> last_in_band;
  int sign = 0;
  std::size_t count = 0;
  Day first{};
  double peak = 0;
  bool confirmed = false;
  for (auto x : series) {
    const auto gap = x.date - previous;
    result.longest_gap = std::max(result.longest_gap, gap);
    if (std::isnan(x.value)) {
      result.z.push_back(missing);
      continue;
    }
    previous = x.date;
    ++result.clear_count;
    const auto prediction = fit.predict(x.date);
    const double z = (x.value - prediction.mean) / prediction.observation_sd;
    if (!std::isfinite(z)) throw std::overflow_error("invalid optical innovation");
    result.z.push_back(z);
    if (std::abs(z) < opts.threshold) {
      sign = 0;
      last_in_band = x.date;
      continue;
    }
    const int direction = z > 0 ? 1 : -1;
    if (sign != direction || gap > opts.max_gap) {
      sign = direction;
      count = 0;
      first = x.date;
      peak = z;
      confirmed = false;
    }
    ++count;
    if (std::abs(z) > std::abs(peak)) peak = z;
    if (confirmed) {
      auto& current = result.events.back();
      current.last = x.date;
      current.peak_z = peak;
      current.count = count;
    } else if (count >= opts.min_observations && x.date - first >= opts.min_duration) {
      confirmed = true;
      result.events.push_back({last_in_band, first, x.date, x.date, peak, count});
    }
  }
  return result;
}
} // namespace geography::remote_sensing

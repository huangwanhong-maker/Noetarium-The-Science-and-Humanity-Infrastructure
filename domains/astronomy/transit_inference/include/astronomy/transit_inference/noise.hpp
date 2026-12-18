// Exact Kalman innovations of non-overlapping averages of a sum of
// independent stationary Ornstein-Uhlenbeck processes. Each segment
// starts with a fresh stationary draw, including after a detector change.
#pragma once
#include "passage.hpp"

#include <set>
#include <span>
#include <utility>

namespace astronomy::transit_inference {

struct Sample {
  double time, width, flux, error;
  std::size_t segment = 0;
};
struct Exponential {
  double sd, days; // point-process standard deviation and e-folding time
};
struct Noise {
  double jitter = 0; // independent per recorded average
  std::vector<Exponential> terms{};
};

namespace detail {
inline void check(const Noise& noise) {
  if (!(noise.jitter >= 0 && std::isfinite(noise.jitter)))
    throw std::invalid_argument("transit inference: invalid jitter");
  for (const auto& term : noise.terms)
    if (!(term.sd > 0 && term.days > 0 && std::isfinite(term.sd) && std::isfinite(term.days)))
      throw std::invalid_argument("transit inference: invalid covariance term");
}

// Conditional variance of the box average for unit stationary variance
// given the state at the start, x = exposure / correlation time.
inline long double integrated_variance(long double x) {
  if (x < 1.e-3L) return x * (2.L / 3 + x * (-.5L + x * (7.L / 30 + x * (-1.L / 12 + x * (31.L / 1260 - x / 160)))));
  const long double g = -std::expm1(-x) / x;
  return 2 * (1 - g) / x - g * g;
}

inline void size(std::span<const double> values, std::size_t n) {
  if (values.size() != n) throw std::invalid_argument("transit inference: vector size mismatch");
  for (double x : values)
    if (!std::isfinite(x)) throw std::invalid_argument("transit inference: non-finite vector");
}
} // namespace detail

class Whitening {
  struct Step {
    bool reset;
    Vector projection, decay, gain;
    double sd;
  };
  std::vector<Step> steps_;
  double logdet_ = 0;

public:
  Whitening(std::span<const Sample> samples, const Noise& noise) {
    if (samples.empty()) throw std::invalid_argument("transit inference: empty series");
    detail::check(noise);
    const auto k = noise.terms.size();
    if (k && k > std::numeric_limits<std::size_t>::max() / k)
      throw std::length_error("transit inference: too many kernels");
    std::vector<long double> covariance(k * k), h(k), a(k), u(k), q(k), gain(k);
    std::set<std::size_t> seen;
    steps_.reserve(samples.size());
    for (std::size_t i = 0; i < samples.size(); ++i) {
      const auto& s = samples[i];
      if (!(std::isfinite(s.time) && s.width >= 0 && std::isfinite(s.width) && s.error > 0 && std::isfinite(s.error) &&
            std::isfinite(s.flux)))
        throw std::invalid_argument("transit inference: invalid cadence or measurement");
      const bool reset = i == 0 || samples[i - 1].segment != s.segment;
      long double gap = 0;
      if (reset) {
        if (!seen.insert(s.segment).second) throw std::invalid_argument("transit inference: a segment must be contiguous");
        std::fill(covariance.begin(), covariance.end(), 0);
        for (std::size_t j = 0; j < k; ++j)
          covariance[j * k + j] = 1;
      } else {
        const auto& prev = samples[i - 1];
        gap = (static_cast<long double>(s.time) - prev.time) - .5L * (static_cast<long double>(s.width) + prev.width);
        const double tolerance = 4 * std::numeric_limits<double>::epsilon() *
                                 std::max({std::abs(s.time), std::abs(prev.time), s.width, prev.width});
        if (s.time < prev.time || gap < -tolerance)
          throw std::invalid_argument("transit inference: unordered or overlapping exposures");
        gap = std::max(0.L, gap);
      }
      auto& step = steps_.emplace_back(Step{reset, Vector(k), Vector(k), Vector(k), 0});
      long double variance =
          static_cast<long double>(s.error) * s.error + static_cast<long double>(noise.jitter) * noise.jitter;
      // Conditional moments of the next end state and of the exposure
      // average, given the previous end state. Their innovations covary.
      for (std::size_t j = 0; j < k; ++j) {
        const auto term = noise.terms[j];
        const long double x = static_cast<long double>(s.width) / term.days, z = gap / term.days;
        const long double g = x > 0 ? -std::expm1(-x) / x : 1;
        h[j] = term.sd * g * std::exp(-z);
        a[j] = std::exp(-(x + z));
        q[j] = -std::expm1(-2 * (x + z));
        u[j] = term.sd * g * (-std::expm1(-x - 2 * z));
        variance +=
            static_cast<long double>(term.sd) * term.sd * (detail::integrated_variance(x) - g * g * std::expm1(-2 * z));
        step.projection[j] = static_cast<double>(h[j]);
        step.decay[j] = static_cast<double>(a[j]);
      }
      for (std::size_t j = 0; j < k; ++j) {
        long double v = 0;
        for (std::size_t l = 0; l < k; ++l)
          v += covariance[j * k + l] * h[l];
        variance += h[j] * v;
        gain[j] = u[j] + a[j] * v;
      }
      step.sd = static_cast<double>(std::sqrt(variance));
      if (!(step.sd > 0 && std::isfinite(step.sd)))
        throw std::domain_error("transit inference: invalid innovation variance");
      logdet_ += 2 * std::log(step.sd);
      for (std::size_t j = 0; j < k; ++j) {
        step.gain[j] = static_cast<double>(gain[j] / variance);
        if (!std::isfinite(step.gain[j])) throw std::domain_error("transit inference: unstable filter gain");
        for (std::size_t l = 0; l <= j; ++l) {
          const long double entry =
              a[j] * a[l] * covariance[j * k + l] + (j == l ? q[j] : 0) - gain[j] * gain[l] / variance;
          covariance[l * k + j] = covariance[j * k + l] = entry;
        }
      }
    }
  }

  double log_determinant() const { return logdet_; }

  Vector apply(std::span<const double> values) const {
    detail::size(values, steps_.size());
    Vector result(values.size()), state(steps_[0].gain.size());
    for (std::size_t i = 0; i < steps_.size(); ++i) {
      const auto& step = steps_[i];
      if (step.reset) std::fill(state.begin(), state.end(), 0);
      const double v = values[i] - std::inner_product(step.projection.begin(), step.projection.end(), state.begin(), 0.);
      result[i] = v / step.sd;
      for (std::size_t j = 0; j < state.size(); ++j)
        state[j] = step.decay[j] * state[j] + step.gain[j] * v;
    }
    return result;
  }

  // Adjoint of the innovation transform. adjoint(apply(v)) = C^{-1} v.
  Vector adjoint(std::span<const double> values) const {
    detail::size(values, steps_.size());
    Vector result(values.size()), state(steps_[0].gain.size());
    for (std::size_t i = steps_.size(); i-- > 0;) {
      const auto& step = steps_[i];
      result[i] = values[i] / step.sd + std::inner_product(step.gain.begin(), step.gain.end(), state.begin(), 0.);
      for (std::size_t j = 0; j < state.size(); ++j)
        state[j] = step.reset ? 0 : step.decay[j] * state[j] - step.projection[j] * result[i];
    }
    return result;
  }
};
} // namespace astronomy::transit_inference

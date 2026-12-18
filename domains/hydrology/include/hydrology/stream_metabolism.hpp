// Single-station dissolved oxygen state space model. Exact propagation for
// piecewise-constant forcing and rates. All observations are at interval ends.
#pragma once
#include "oxygen.hpp"
#include <cstddef>
#include <numbers>
#include <optional>
#include <vector>

namespace hydrology::metabolism {
struct Interval {
  double days, depth_m, light, celsius;
  std::optional<double> observed_mg_l; // nullopt skips the measurement update
  double pressure_kpa = 101.325;
};
struct Window {
  double initial_mg_l; // prior mean before the first interval
  std::vector<Interval> intervals;
};
struct Metabolism {
  double production, respiration; // nonnegative magnitudes, g O2 / m^2 / day
  double k600;                    // day^-1
};
struct Noise {
  double measurement_sd; // mg/L
  double process_sd;     // mg/L per sqrt(day)
  double initial_sd = 0; // mg/L
};
struct State {
  double mean, variance;
};
struct Estimate {
  State predicted, filtered, smoothed; // latent concentration in mg/L
  double measurement_variance;         // predictive, includes measurement noise
  std::optional<double> standardized_innovation;
};
struct Series {
  std::vector<Estimate> states;
  std::size_t observations = 0;
  double negative_log_likelihood = 0; // conditional on initial state distribution
};

namespace detail {
using oxygen::detail::checked;
using oxygen::detail::nonnegative;
using oxygen::detail::positive;
using oxygen::detail::require;
inline long double square(long double x) { return x * x; }
inline void validate(Noise n) {
  positive(n.measurement_sd);
  nonnegative(n.process_sd);
  nonnegative(n.initial_sd);
  positive(checked(square(n.measurement_sd)));
  checked(square(n.initial_sd));
  checked(square(n.process_sd));
}
struct Driver {
  double dt, inv_depth, relative_light, saturation, factor;
  std::optional<double> observation;
};
struct Record {
  double start;
  std::vector<Driver> data;
};

inline Record prepare(const Window& w) {
  nonnegative(w.initial_mg_l);
  require(!w.intervals.empty(), "metabolism: empty time window");
  long double duration = 0, light = 0;
  for (const auto& d : w.intervals) {
    positive(d.days);
    positive(d.depth_m);
    nonnegative(d.light);
    if (d.observed_mg_l) nonnegative(*d.observed_mg_l);
    duration += d.days;
    light += static_cast<long double>(d.days) * d.light;
  }
  Record r{w.initial_mg_l, {}};
  r.data.reserve(w.intervals.size());
  for (const auto& d : w.intervals) {
    const double f = light > 0 ? checked(d.light * duration / light) : 0;
    r.data.push_back({d.days, checked(1. / d.depth_m), f, oxygen::saturation_mg_l(d.celsius, d.pressure_kpa),
                      oxygen::exchange_per_day(1, d.celsius), d.observed_mg_l});
  }
  return r;
}

// The same linear transition drives the smoother and the likelihood fit.
// Its covariance is independent of production and respiration.
struct Step {
  long double a, equilibration, production, respiration, process_variance;
  long double predicted_variance, measurement_variance, gain, retained, filtered_variance;
  Step(const Driver& d, double k600, Noise n, long double previous) {
    const long double k = static_cast<long double>(k600) * d.factor;
    a = std::exp(-k * d.dt);
    equilibration = -std::expm1(-k * d.dt) * d.saturation;
    const auto h = oxygen::detail::residence(k, d.dt) * d.inv_depth;
    production = h * d.relative_light;
    respiration = -h;
    process_variance = square(n.process_sd) * oxygen::detail::residence(2 * k, d.dt);
    predicted_variance = square(a) * previous + process_variance;
    measurement_variance = predicted_variance + square(n.measurement_sd);
    checked(measurement_variance);
    gain = d.observation ? predicted_variance / measurement_variance : 0;
    retained = d.observation ? square(n.measurement_sd) / measurement_variance : 1;
    filtered_variance = predicted_variance * retained;
  }
};

inline long double normalization(long double variance) {
  return std::log(variance) + std::log(2 * std::numbers::pi_v<long double>);
}
} // namespace detail

inline Series filter(const Window& window, Metabolism m, Noise n) {
  using namespace detail;
  nonnegative(m.k600);
  nonnegative(m.production);
  nonnegative(m.respiration);
  validate(n);
  const auto data = prepare(window);
  std::vector<Step> steps;
  steps.reserve(data.data.size());
  Series out;
  out.states.reserve(data.data.size());
  long double mean = data.start, variance = square(n.initial_sd), likelihood = 0;
  for (const auto& d : data.data) {
    const auto& s = steps.emplace_back(d, m.k600, n, variance);
    mean = s.a * mean + s.equilibration + s.production * m.production + s.respiration * m.respiration;
    Estimate entry{};
    entry.predicted = {checked(mean), checked(s.predicted_variance)};
    entry.measurement_variance = checked(s.measurement_variance);
    if (d.observation) {
      const auto z = (*d.observation - mean) / std::sqrt(s.measurement_variance);
      entry.standardized_innovation = checked(z);
      ++out.observations;
      likelihood += (normalization(s.measurement_variance) + square(z)) / 2;
      mean = s.retained * mean + s.gain * (*d.observation);
    }
    variance = s.filtered_variance;
    entry.smoothed = entry.filtered = {checked(mean), checked(variance)};
    out.states.push_back(entry);
  }
  out.negative_log_likelihood = checked(likelihood);
  // Rauch–Tung–Striebel backward pass. Use the conditional variance
  // decomposition to avoid cancellation when process noise is small.
  for (std::size_t j = steps.size() - 1; j > 0; --j) {
    const auto& s = steps[j];
    if (s.predicted_variance == 0) continue;
    auto& x = out.states[j - 1];
    const auto& next = out.states[j];
    const auto vf = steps[j - 1].filtered_variance;
    const auto gain = vf * s.a / s.predicted_variance;
    x.smoothed.mean = checked(x.filtered.mean + gain * (next.smoothed.mean - next.predicted.mean));
    x.smoothed.variance =
        checked(vf * (s.process_variance / s.predicted_variance) + square(gain) * next.smoothed.variance);
  }
  return out;
}

// A free-running prediction conditional on the opening information and
// the entire exogenous forcing window, with no endpoint measurements.
inline Series forecast(Window w, Metabolism m, Noise n) {
  for (auto& d : w.intervals)
    d.observed_mg_l.reset();
  return filter(w, m, n);
}
} // namespace hydrology::metabolism

// Low-oxygen excursions on observation records, and a simultaneous band
// calibrated from maxima over independent complete observation windows.
#pragma once
#include "stream_metabolism.hpp"
#include <span>

namespace hydrology::metabolism {
struct Reading {
  double time_days;
  std::optional<double> mg_l; // may be a model value or band endpoint
};
struct Episode {
  double begin_days, end_days, minimum_mg_l, deficit_mg_day_l;
  bool onset_censored, recovery_censored;
};
struct Exposure {
  double assessed_days = 0, unknown_days = 0, below_days = 0, deficit_mg_day_l = 0;
  std::vector<Episode> episodes;
};

// Interpolate only adjacent available readings separated by at most max_gap.
// Crossing times and the integral of the positive deficit are exact for
// that piecewise linear record. Touching the threshold ends an episode.
inline Exposure exposure(std::span<const Reading> data, double floor_mg_l, double max_gap_days) {
  using namespace detail;
  nonnegative(floor_mg_l);
  positive(max_gap_days);
  require(data.size() >= 2, "oxygen: require at least two reading times");
  Exposure out;
  bool continues = false;
  for (std::size_t j = 0; j < data.size(); ++j) {
    const auto& y = data[j];
    require(std::isfinite(y.time_days) && (!y.mg_l || std::isfinite(*y.mg_l)), "oxygen: invalid record");
    if (j == 0) continue;
    const auto& x = data[j - 1];
    const double dt = checked(y.time_days - x.time_days);
    positive(dt);
    if (!x.mg_l || !y.mg_l || dt > max_gap_days * (1 + 32 * std::numeric_limits<double>::epsilon())) {
      out.unknown_days = checked(out.unknown_days + dt);
      continues = false;
      continue;
    }
    out.assessed_days = checked(out.assessed_days + dt);
    const long double a = static_cast<long double>(floor_mg_l) - *x.mg_l;
    const long double b = static_cast<long double>(floor_mg_l) - *y.mg_l;
    if (a <= 0 && b <= 0) {
      continues = false;
      continue;
    }
    const long double fraction = a <= 0 ? b / (b - a) : b <= 0 ? a / (a - b) : 1;
    const auto duration = fraction * dt;
    const auto deficit = duration * (std::max(0.L, a) + std::max(0.L, b)) / 2;
    const double start = a > 0 ? x.time_days : checked(y.time_days - duration);
    const double finish = b > 0 ? y.time_days : checked(x.time_days + duration);
    const double minimum = std::min(*x.mg_l, *y.mg_l);
    if (!continues) out.episodes.push_back({start, finish, minimum, 0, a > 0, b > 0});
    auto& event = out.episodes.back();
    event.end_days = finish;
    event.recovery_censored = b > 0;
    event.minimum_mg_l = std::min(event.minimum_mg_l, minimum);
    event.deficit_mg_day_l = checked(event.deficit_mg_day_l + deficit);
    out.below_days = checked(out.below_days + duration);
    out.deficit_mg_day_l = checked(out.deficit_mg_day_l + deficit);
    continues = b > 0;
  }
  return out;
}

struct Calibration {
  Metabolism rates;
  Noise noise;
  std::vector<double> durations;
  std::vector<double> scores;
  std::size_t rank;                 // one based
  std::optional<double> multiplier; // empty when the requested rank exceeds sample size
};
struct Band {
  std::vector<Reading> lower, center, upper; // interval endpoints only
};

namespace detail {
inline void schedule(const Window& day, const std::vector<double>& durations) {
  require(day.intervals.size() == durations.size(), "oxygen: different observation counts");
  for (std::size_t i = 0; i < durations.size(); ++i)
    require(day.intervals[i].days == durations[i], "oxygen: different sampling grids");
}
} // namespace detail

// Use a separately fitted model. Treat entire trajectories as the units
// for split conformal prediction. Marginal coverage requires exchangeable
// calibration and test trajectories, which seasonal drift may violate.
inline Calibration calibrate(std::span<const Window> windows, Metabolism rates, Noise noise, double level) {
  using namespace detail;
  require(level > 0 && level < 1 && !windows.empty(), "oxygen: calibration needs windows and a level in (0, 1)");
  const auto rank = static_cast<std::size_t>(std::ceil((windows.size() + 1.) * level));
  Calibration c{rates, noise, {}, {}, rank, {}};
  for (const auto& d : windows.front().intervals)
    c.durations.push_back(d.days);
  for (const auto& day : windows) {
    schedule(day, c.durations);
    const auto y = forecast(day, rates, noise);
    double maximum = 0;
    for (std::size_t i = 0; i < day.intervals.size(); ++i) {
      const auto& o = day.intervals[i].observed_mg_l;
      require(o.has_value(), "oxygen: incomplete calibration record");
      nonnegative(*o);
      const auto& z = y.states[i];
      maximum = std::max(maximum, checked(std::abs(*o - z.predicted.mean) / std::sqrt(z.measurement_variance)));
    }
    c.scores.push_back(maximum);
  }
  if (rank <= c.scores.size()) {
    auto ordered = c.scores;
    std::nth_element(ordered.begin(), ordered.begin() + rank - 1, ordered.end());
    c.multiplier = ordered[rank - 1];
  }
  return c;
}

inline std::optional<Band> band(const Calibration& c, const Window& window) {
  detail::schedule(window, c.durations);
  if (!c.multiplier) return std::nullopt;
  detail::nonnegative(*c.multiplier);
  const auto y = forecast(window, c.rates, c.noise);
  Band b;
  double t = 0;
  for (std::size_t j = 0; j < y.states.size(); ++j) {
    const auto& x = y.states[j];
    const long double h = (*c.multiplier) * std::sqrt(x.measurement_variance);
    const auto value = x.predicted.mean;
    const double next = detail::checked(t + c.durations[j]);
    if (next <= t) throw std::overflow_error("oxygen: indistinguishable times");
    t = next;
    b.lower.push_back({t, detail::checked(value - h)});
    b.center.push_back({t, value});
    b.upper.push_back({t, detail::checked(value + h)});
  }
  return b;
}
} // namespace hydrology::metabolism

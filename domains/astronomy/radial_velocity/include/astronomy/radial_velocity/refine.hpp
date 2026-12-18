// Joint local refinement after a grid search, profiling all linear
// coefficients at every trial. The covariance model remains fixed.
#pragma once

#include <astronomy/radial_velocity/search.hpp>
#include <calx/optimisation/nelder_mead.hpp>

namespace astronomy::radial_velocity {

struct Start {
  Shape shape;
  double min_frequency, max_frequency;
  double max_eccentricity = .95; // set to zero for a circular fit
};
struct Refined {
  Fit fit;
  bool converged;
  int evaluations;
};

namespace detail {
inline double span_days(const Series& series) {
  double low = std::numeric_limits<double>::infinity(), high = -low;
  for (auto d : series.rows())
    if (series.model().channels[d.channel].velocity) {
      low = std::min(low, d.time);
      high = std::max(high, d.time);
    }
  require(high > low, "radial velocity: no velocity time baseline");
  return finite(high - low);
}
} // namespace detail

inline Refined refine(const Series& series, std::span<const Start> starts, int budget = 2500) {
  detail::require(!starts.empty() && budget > 0, "radial velocity: missing seeds or budget");
  series.check_capacity(starts.size());
  auto duration = detail::span_days(series);
  Vector x, step, frequencies;
  for (const auto& s : starts) {
    auto p = s.shape;
    detail::validate(p);
    auto f = 1 / p.period;
    // Periods constructed as 1/f at a grid endpoint can move one ulp
    // outside the bracket on conversion back to frequency.
    if (std::isfinite(f)) {
      if (f < s.min_frequency && std::nextafter(f, s.min_frequency) >= s.min_frequency) f = s.min_frequency;
      if (f > s.max_frequency && std::nextafter(f, s.max_frequency) <= s.max_frequency) f = s.max_frequency;
    }
    frequencies.push_back(f);
    detail::require(s.min_frequency > 0 && s.min_frequency < s.max_frequency && s.min_frequency <= f &&
                        f <= s.max_frequency && std::isfinite(s.max_frequency) && s.max_eccentricity <= .9999 &&
                        (p.eccentricity < s.max_eccentricity || (s.max_eccentricity == 0 && p.eccentricity == 0)),
                    "radial velocity: invalid local refinement bounds");
    // Measure frequency changes in cycles across the actual baseline.
    x.push_back(0);
    auto above = s.max_frequency - f, below = f - s.min_frequency;
    step.push_back(std::copysign(std::min(.05, duration * std::max(above, below) / 2), above - below));
    if (s.max_eccentricity != 0) {
      // Polar eccentricity components remove the arbitrary periastron
      // phase in the circular limit. tanh maps to the allowed open disk.
      auto u = std::atanh(p.eccentricity / s.max_eccentricity);
      x.push_back(u * std::cos(p.mean));
      x.push_back(u * std::sin(p.mean));
      step.push_back(.06);
      step.push_back(.06);
    }
  }
  detail::require(static_cast<Index>(budget) > x.size(), "radial velocity: budget smaller than initial simplex");
  auto decode = [&](std::span<const double> z) {
    std::vector<Shape> shapes;
    Index i = 0;
    for (const auto& s : starts) {
      auto f = frequencies[shapes.size()] + z[i++] / duration;
      if (!(f >= s.min_frequency && f <= s.max_frequency)) return std::vector<Shape>{};
      Shape p{1 / f, 0, 0};
      if (s.max_eccentricity != 0) {
        auto u = z[i++], v = z[i++];
        p.eccentricity = s.max_eccentricity * std::tanh(std::hypot(u, v));
        p.mean = std::atan2(v, u);
      }
      shapes.push_back(p);
    }
    return shapes;
  };
  auto objective = [&](std::span<const double> z) {
    auto shapes = decode(z);
    if (shapes.empty()) return std::numeric_limits<double>::infinity();
    auto f = series.factor(shapes);
    if (!f) return std::numeric_limits<double>::infinity();
    return detail::norm2(detail::residual(f->qr, series.whitened_values()));
  };
  calx::optimisation::NelderMeadOptions options;
  options.initial_step = step;
  options.max_evaluations = budget;
  options.adaptive = x.size() > 3;
  auto out = calx::optimisation::nelder_mead(objective, x, options);
  if (!std::isfinite(out.value)) throw std::domain_error("radial velocity: singular local fit");
  return {series.fit(decode(out.x)), out.converged, out.evaluations};
}
} // namespace astronomy::radial_velocity

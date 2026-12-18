// Innovations for a stationary exponential process plus independent errors
// and calibration offsets shared by the observations in one visit.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <set>
#include <span>
#include <stdexcept>
#include <vector>

namespace astronomy::variability {
using Vector = std::vector<double>;
struct Observation {
  double time, value, error; // exposure midpoint in days, measurement, 1-sigma
  std::size_t band = 0;
  double duration = 0;     // width in days, uniform response in measurement units
  std::int64_t visit = -1; // -1 means no shared calibration offset
};

struct Noise {
  double red_sigma = 0, decay_days = 1, visit_sigma = 0;
  Vector jitter{}; // optional additional independent sigma per band
};

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(what);
}
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("variability: numerical range exceeded");
  return x;
}
inline double sumsq(std::span<const double> x) {
  double s = 0;
  for (const auto v : x)
    s += v * v;
  return finite(s);
}
} // namespace detail

// For data in arbitrary order, returns one standardized innovation at each
// input index. The time-ordered transform W obeys W C W^T = I. It is linear
// in the data, so it whitens columns of the design matrix as well.
class Innovations {
public:
  Innovations(std::span<const Observation> data, const Noise& noise = {}) : steps_(data.size()) {
    using detail::require;
    const auto valid = [](double v) { return v >= 0 && std::isfinite(v); };
    require(!data.empty(), "variability: empty series");
    require(valid(noise.red_sigma) && valid(noise.visit_sigma) && valid(noise.decay_days) && noise.decay_days > 0 &&
                std::all_of(noise.jitter.begin(), noise.jitter.end(), valid),
            "variability: invalid covariance parameters");
    std::vector<std::size_t> order(data.size());
    std::iota(order.begin(), order.end(), 0);
    std::vector<bool> used(data.size());
    for (const auto& o : data) {
      require(std::isfinite(o.time) && std::isfinite(o.value) && valid(o.error) && o.error > 0 && valid(o.duration) &&
                  o.visit >= -1,
              "variability: invalid observation");
      require(o.band < data.size(), "variability: invalid passband");
      used[o.band] = true;
      bands_ = std::max(bands_, o.band + 1);
    }
    require(std::count(used.begin(), used.end(), true) == static_cast<std::ptrdiff_t>(bands_),
            "variability: use consecutive bands starting at zero");
    require(noise.jitter.empty() || noise.jitter.size() == bands_, "variability: jitter size");
    std::stable_sort(order.begin(), order.end(), [&](auto i, auto j) { return data[i].time < data[j].time; });

    // Predict the red process and the zero point of the current visit.
    // The latter is reset on entering a new contiguous visit.
    const auto square = [](long double x) { return x * x; };
    const auto red = square(noise.red_sigma);
    long double p = red, q = 0, r = 0;
    double previous_time = data[order.front()].time;
    std::int64_t previous_visit = -1;
    std::set<std::int64_t> seen;
    for (std::size_t k = 0; k < order.size(); ++k) {
      const auto i = order[k];
      const auto& o = data[i];
      const bool same = o.visit >= 0 && o.visit == previous_visit;
      if (!same && o.visit >= 0 && noise.visit_sigma > 0)
        require(seen.insert(o.visit).second, "variability: noncontiguous calibration visit");
      const auto dt = (static_cast<long double>(o.time) - previous_time) / noise.decay_days;
      const long double phi = std::exp(-dt);
      const long double a = p * phi * phi - red * std::expm1(-2 * dt);
      const long double b = same ? q * phi : 0;
      const long double c = same ? r : (o.visit >= 0 ? square(noise.visit_sigma) : 0);
      const auto white = square(o.error) + (noise.jitter.empty() ? 0 : square(noise.jitter[o.band]));
      const auto variance = white + a + c + 2 * b;
      if (!(variance > 0) || !std::isfinite(variance)) throw std::domain_error("variability: singular innovation");
      const double scale = detail::finite(static_cast<double>(1 / std::sqrt(variance)));
      if (!scale) throw std::overflow_error("variability: vanishing precision");
      steps_[k] = {i,
                   static_cast<double>(phi),
                   same,
                   scale,
                   static_cast<double>((a + b) / variance),
                   static_cast<double>((c + b) / variance)};
      logdet_ += static_cast<double>(std::log(variance));

      // Joseph update avoids subtracting two almost equal variances when
      // the errors are tiny compared with the calibration drift.
      const auto g = (a + b) / variance, h = (b + c) / variance;
      p = (1 - g) * (1 - g) * a - 2 * g * (1 - g) * b + g * g * (c + white);
      q = -h * (1 - g) * a + ((1 - h) * (1 - g) + g * h) * b - g * (1 - h) * c + g * h * white;
      r = (1 - h) * (1 - h) * c - 2 * h * (1 - h) * b + h * h * (a + white);
      previous_time = o.time;
      previous_visit = o.visit;
    }
  }

  std::size_t bands() const { return bands_; }
  double log_determinant() const { return logdet_; }
  Vector whiten(std::span<const double> input) const {
    detail::require(input.size() == steps_.size(), "variability: mismatched series length");
    Vector v(input.begin(), input.end());
    apply(v);
    return v;
  }
  void apply(Vector& v) const {
    detail::require(v.size() == steps_.size(), "variability: mismatched series length");
    double red = 0, visit = 0;
    for (const auto& step : steps_) {
      red *= step.phi;
      if (!step.same) visit = 0;
      const auto e = v[step.row] - red - visit;
      v[step.row] = detail::finite(e * step.scale);
      red += step.red_gain * e;
      visit += step.visit_gain * e;
    }
  }

private:
  struct Step {
    std::size_t row;
    double phi;
    bool same;
    double scale, red_gain, visit_gain;
  };
  std::vector<Step> steps_;
  std::size_t bands_ = 0;
  double logdet_ = 0;
};
} // namespace astronomy::variability

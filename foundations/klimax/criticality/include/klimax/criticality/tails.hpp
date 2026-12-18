// Conditional likelihood on a fixed, finite support of positive integer sizes.
// All hypotheses use exactly the same normalization interval and observations.
#pragma once
#include "bursts.hpp"

namespace klimax::criticality::bursts {

struct Window {
  Mass first, last;
  double max_exponent = 8., max_rate = 8.;
  std::size_t width() const {
    if (!first || first >= last || last - first < 2 || last - first >= 1'000'000 ||
        !(max_exponent > 0 && max_rate > 0 && std::isfinite(max_exponent) && std::isfinite(max_rate) &&
          std::isfinite(max_exponent * std::log1p(double(last - first) / first) + max_rate * (last - first))))
      throw std::invalid_argument("expected finite parameter bounds and 3 to 1000000 integer sizes");
    return std::size_t(last - first) + 1;
  }
};

struct Sample {
  std::vector<std::size_t> frequencies;
  std::size_t below = 0, above = 0, included = 0;
};
inline Sample histogram(std::span<const Mass> sizes, Window window) {
  Sample h{std::vector<std::size_t>(window.width())};
  for (auto v : sizes) {
    if (v < window.first)
      ++h.below;
    else if (v > window.last)
      ++h.above;
    else {
      ++h.included;
      ++h.frequencies[std::size_t(v - window.first)];
    }
  }
  return h;
}

struct Law {
  Window window;
  double exponent, rate;    // masses proportional to s^(-exponent) exp(-rate*s)
  double log_normalization; // using s/first and s-first
  double log_likelihood, ks;
  bool at_upper_bound;

  double log_mass(Mass x) const {
    if (x < window.first || x > window.last) return -std::numeric_limits<double>::infinity();
    return -log_normalization - exponent * std::log1p(double(x - window.first) / window.first) -
           rate * double(x - window.first);
  }
  std::vector<double> probabilities() const {
    std::vector<double> p(window.width());
    for (std::size_t k = 0; k < p.size(); ++k)
      p[k] = std::exp(log_mass(window.first + k));
    return p;
  }
};

struct Comparison {
  Sample sample;
  Law power, exponential, tapered;
  double improvement; // twice the log likelihood gain over power
};

namespace detail {
struct Moment {
  double alpha, rate;
  double model_log, model_size;
  double var_log, var_size, cov, log_normalization;
};
struct Point {
  double coordinate, score, information;
  Moment moment;
};

// The score is nonincreasing. Safeguard Newton updates by a sign bracket
// so a boundary solution also works for a sample at a single endpoint.
template <class Function> inline Point optimize(double upper, Function f) {
  auto lo = f(0.);
  if (lo.score <= 0) return lo;
  auto hi = f(upper);
  if (hi.score >= 0) return hi;
  Point current = lo;
  for (int k = 0; k < 100; ++k) {
    double next = current.coordinate;
    if (current.information > 0) next += current.score / current.information;
    if (!(next > lo.coordinate && next < hi.coordinate)) next = std::midpoint(lo.coordinate, hi.coordinate);
    if (next == current.coordinate || next == hi.coordinate || next == lo.coordinate) break;
    current = f(next);
    if (current.score == 0 || (current.information > 0 && std::abs(current.score / current.information) < 1e-12))
      return current;
    if (current.score > 0)
      lo = current;
    else
      hi = current;
    if (hi.coordinate - lo.coordinate < 1e-12) return current;
  }
  if (hi.coordinate - lo.coordinate > 1.e-9) throw std::runtime_error("unresolved truncated likelihood");
  return current;
}

class Fit {
  Window range_;
  const Sample& data_;
  std::vector<double> logs_;
  double mean_log_, mean_size_;

  Moment evaluate(double a, double b) const {
    long double z = 0, l = 0, x = 0, ll = 0, xx = 0, lx = 0;
    for (std::size_t i = 0; i < logs_.size(); ++i) {
      const auto t = logs_[i];
      const long double w = std::exp(-a * t - b * i);
      z += w;
      l += t * w;
      x += i * w;
      ll += w * t * t;
      xx += w * i * i;
      lx += w * t * i;
    }
    l /= z;
    x /= z;
    return {a,
            b,
            double(l),
            double(x),
            double(std::max(0.L, ll / z - l * l)),
            double(std::max(0.L, xx / z - x * x)),
            double(lx / z - l * x),
            double(std::log(z))};
  }

  Moment power(double b) const {
    return optimize(range_.max_exponent,
                    [&](double alpha) {
                      auto m = evaluate(alpha, b);
                      return Point{alpha, m.model_log - mean_log_, m.var_log, m};
                    })
        .moment;
  }

  Law law(const Moment& m) const {
    const double ll = -static_cast<long double>(data_.included) *
                      (static_cast<long double>(m.log_normalization) + m.alpha * mean_log_ + m.rate * mean_size_);
    if (!std::isfinite(ll)) throw std::overflow_error("log likelihood overflow");
    Law result{
        range_, m.alpha, m.rate, m.log_normalization, ll, 0., m.alpha == range_.max_exponent || m.rate == range_.max_rate};
    long double observed = 0, model = 0;
    for (std::size_t i = 0; i < logs_.size(); ++i) {
      observed += data_.frequencies[i];
      model += std::exp(-m.alpha * logs_[i] - m.rate * i - m.log_normalization);
      result.ks = std::max(result.ks, double(std::abs(observed / data_.included - model)));
    }
    return result;
  }

public:
  Fit(Window range, const Sample& sample) : range_(range), data_(sample), logs_(range.width()) {
    if (!data_.included) throw std::invalid_argument("no observations in size interval");
    long double l = 0, x = 0;
    for (std::size_t i = 0; i < logs_.size(); ++i) {
      logs_[i] = std::log1p(double(i) / range.first);
      l += static_cast<long double>(data_.frequencies[i]) * logs_[i];
      x += static_cast<long double>(data_.frequencies[i]) * i;
    }
    mean_log_ = double(l / data_.included);
    mean_size_ = double(x / data_.included);
  }

  Law pure() const { return law(power(0.)); }

  Law cutoff(bool profile) const {
    auto solution = optimize(range_.max_rate, [&](double b) {
      auto m = profile ? power(b) : evaluate(0., b);
      // Project size onto log size when alpha is free, the Schur
      // complement of the two-parameter information matrix.
      double curvature = m.var_size;
      if (m.alpha > 0 && m.alpha < range_.max_exponent && m.var_log > 0) curvature -= m.cov * m.cov / m.var_log;
      return Point{b, m.model_size - mean_size_, curvature, m};
    });
    return law(solution.moment);
  }
};

// A boundary optimum may return a tiny positive rate and a one-ulp
// difference in likelihood. Count ties consistently in data and refits.
inline double improvement(const Law& power, const Law& tapered) {
  const auto difference = tapered.log_likelihood - power.log_likelihood;
  const auto scale = std::max({1., std::abs(power.log_likelihood), std::abs(tapered.log_likelihood)});
  if (std::abs(difference) <= 32 * std::numeric_limits<double>::epsilon() * scale) return 0.;
  if (difference < 0) throw std::runtime_error("nested fit lost likelihood");
  return 2 * difference;
}
} // namespace detail

inline Comparison compare(std::span<const Mass> sizes, Window range) {
  auto h = histogram(sizes, range);
  detail::Fit f(range, h);
  auto power = f.pure(), exponential = f.cutoff(false), tapered = f.cutoff(true);
  return {std::move(h), power, exponential, tapered, detail::improvement(power, tapered)};
}

inline double mean_log_mass(const Law& model, std::span<const Mass> observations) {
  std::size_t n = 0;
  long double total = 0;
  for (auto v : observations)
    if (v >= model.window.first && v <= model.window.last) {
      total += model.log_mass(v);
      ++n;
    }
  if (!n) throw std::invalid_argument("no validation data in size interval");
  return double(total / n);
}

struct Calibration {
  std::size_t draws;
  double goodness_p, taper_p;
  std::size_t power_boundary, taper_boundary;
};

// Conditional on a fixed support and event count. Each replicate refits both
// models from scratch. Stream must supply uniform() in the unit interval.
template <class Stream>
Calibration calibrate(std::span<const Mass> sizes, Window range, std::size_t draws, Stream& stream) {
  if (!draws || draws == std::numeric_limits<std::size_t>::max()) throw std::invalid_argument("invalid bootstrap count");
  auto observed = compare(sizes, range);
  auto cdf = observed.power.probabilities();
  std::partial_sum(cdf.begin(), cdf.end(), cdf.begin());
  std::size_t poor = 1, gain = 1, power_boundary = 0, taper_boundary = 0;
  Sample simulated{std::vector<std::size_t>(cdf.size()), 0, 0, observed.sample.included};
  for (std::size_t k = 0; k < draws; ++k) {
    std::fill(simulated.frequencies.begin(), simulated.frequencies.end(), 0);
    for (std::size_t i = 0; i < simulated.included; ++i) {
      const auto u = stream.uniform();
      if (!(u >= 0 && u <= 1)) throw std::invalid_argument("invalid uniform draw");
      auto j = std::size_t(std::upper_bound(cdf.begin(), cdf.end(), u * cdf.back()) - cdf.begin());
      ++simulated.frequencies[std::min(j, cdf.size() - 1)];
    }
    detail::Fit f(range, simulated);
    auto power = f.pure(), taper = f.cutoff(true);
    poor += power.ks >= observed.power.ks;
    gain += detail::improvement(power, taper) >= observed.improvement;
    power_boundary += power.at_upper_bound;
    taper_boundary += taper.at_upper_bound;
  }
  return {draws, double(poor) / (draws + 1), double(gain) / (draws + 1), power_boundary, taper_boundary};
}

} // namespace klimax::criticality::bursts

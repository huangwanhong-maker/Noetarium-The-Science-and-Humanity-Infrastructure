// Positive-lag regression after partial observation. Compare the slope at
// one step with decay across many steps (Wilting & Priesemann 2018).
#pragma once

#include <calx/optimisation/minimise.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace klimax::criticality::relaxation {
using Trial = std::vector<double>;

enum class Centering {
  pooled, // one stationary level for the entire record
  trial,  // separate level per trial
  time    // synchronized trials with an arbitrary shared mean at each time
};

struct Lag {
  std::size_t steps;
  double slope;
  double weight = 1;
};

struct Slopes {
  std::size_t origins;       // usable starts, shared by all lags
  std::size_t groups;        // offsets removed
  double predictor_variance; // pooled within groups
  std::vector<Lag> lags;
};

namespace detail {
inline double finite(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("relaxation: out of range");
  return static_cast<double>(x);
}

// Multivariate Welford updates for the first row of the joint scatter.
// Every response uses the same predictor values, even with missing data.
struct Scatter {
  std::size_t n = 0;
  long double mean = 0, variance = 0;
  std::vector<long double> means, covariance;
  explicit Scatter(std::size_t k) : means(k), covariance(k) {}
  void add(const Trial& x, std::size_t t) {
    for (std::size_t k = 0; k <= means.size(); ++k)
      if (std::isnan(x[t + k])) return;
    ++n;
    const long double delta = x[t] - mean;
    mean += delta / n;
    variance += delta * (x[t] - mean);
    for (std::size_t k = 0; k < means.size(); ++k) {
      const auto y = x[t + 1 + k];
      means[k] += (y - means[k]) / n;
      covariance[k] += delta * (y - means[k]);
    }
  }
};
} // namespace detail

// Trials share a time grid and a time origin. NaN denotes a missing bin.
// Only complete windows of length max_lag+1 contribute. Never join trials.
inline Slopes regress(std::span<const Trial> trials, std::size_t max_lag, Centering center = Centering::pooled) {
  if (trials.empty() || !max_lag || max_lag >= trials.front().size())
    throw std::invalid_argument("relaxation: require trials longer than a positive lag");
  const auto n = trials.front().size();
  for (const auto& trial : trials) {
    if (trial.size() != n) throw std::invalid_argument("relaxation: incompatible trial grids");
    for (auto x : trial)
      if (std::isinf(x)) throw std::invalid_argument("relaxation: infinite measurement");
  }
  Slopes result{};
  std::vector<long double> xy(max_lag);
  long double xx = 0;
  auto combine = [&](const detail::Scatter& s) {
    if (s.n < 2) return;
    result.origins += s.n;
    ++result.groups;
    xx += s.variance;
    for (std::size_t k = 0; k < max_lag; ++k)
      xy[k] += s.covariance[k];
  };
  const auto starts = n - max_lag;
  if (center == Centering::time) {
    for (std::size_t t = 0; t < starts; ++t) {
      detail::Scatter s(max_lag);
      for (const auto& x : trials)
        s.add(x, t);
      combine(s);
    }
  } else if (center == Centering::trial) {
    for (const auto& x : trials) {
      detail::Scatter s(max_lag);
      for (std::size_t t = 0; t < starts; ++t)
        s.add(x, t);
      combine(s);
    }
  } else if (center == Centering::pooled) {
    detail::Scatter s(max_lag);
    for (const auto& x : trials)
      for (std::size_t t = 0; t < starts; ++t)
        s.add(x, t);
    combine(s);
  } else
    throw std::invalid_argument("relaxation: unknown centering rule");
  if (!(xx > 0)) throw std::domain_error("relaxation: no within-group predictor variation");
  result.predictor_variance = detail::finite(xx / (result.origins - result.groups));
  for (std::size_t k = 0; k < max_lag; ++k)
    result.lags.push_back({k + 1, detail::finite(xy[k] / xx)});
  return result;
}

struct Options {
  double step_duration = 1;
  double lower = 0, upper = 1;
  bool fit_offset = false; // constrain upper below one to identify a separate intercept
  std::size_t grid = 128;
};

enum class Location { lower, interior, upper };

struct Decay {
  std::size_t first;
  double multiplier; // per bin
  double amplitude;  // decay component at lag first
  double offset;
  Location location;
  std::optional<double> time_constant; // step_duration / -log(multiplier) for 0<m<1
  double weighted_rms;
  double constant_rms;

  double predict(std::size_t lag) const {
    if (lag < first) throw std::invalid_argument("relaxation: lag before fitted range");
    if (lag == first) return detail::finite(offset + static_cast<long double>(amplitude));
    return detail::finite(offset + static_cast<long double>(amplitude) * std::pow(static_cast<long double>(multiplier),
                                                                                  static_cast<long double>(lag - first)));
  }
};

// Fit y(k) = offset + amplitude m^(k-first) by weighted least squares
// on the original slope scale. Nonpositive individual slopes are allowed.
// Profile out the linear terms at each m and refine the grid's minima.
inline Decay fit(std::span<const Lag> points, Options o = {}) {
  if (!(o.step_duration > 0 && std::isfinite(o.step_duration) && o.lower >= 0 && o.lower < o.upper && o.upper <= 1) ||
      (o.fit_offset && o.upper == 1) || o.grid < 8 || o.grid > 65536)
    throw std::invalid_argument("relaxation: invalid step, bounds or search resolution");
  if (points.size() < (o.fit_offset ? 4U : 3U))
    throw std::invalid_argument("relaxation: require residual degrees of freedom");
  long double scale = 0, max_weight = 0;
  std::size_t previous = 0;
  for (auto p : points) {
    if (p.steps <= previous || !std::isfinite(p.slope) || !std::isfinite(p.weight) || !(p.weight > 0))
      throw std::invalid_argument("relaxation: ordered positive lags and weights, finite measurements required");
    scale = std::max(scale, std::abs(static_cast<long double>(p.slope)));
    max_weight = std::max(max_weight, static_cast<long double>(p.weight));
    previous = p.steps;
  }
  if (scale == 0) throw std::domain_error("relaxation: all slopes are zero");
  if (o.fit_offset && std::all_of(points.begin(), points.end(), [&](Lag p) { return p.slope == points.front().slope; }))
    throw std::domain_error("relaxation: constant slope cannot identify a decay plus background");
  const auto first = points.front().steps;
  const auto count = points.size();
  std::vector<long double> x(count), y(count), w(count);
  long double total = 0, mean = 0, flat = 0;
  for (std::size_t i = 0; i < count; ++i) {
    y[i] = points[i].slope / scale;
    w[i] = points[i].weight / max_weight;
    total += w[i];
    mean += w[i] * y[i];
  }
  mean /= total;
  for (std::size_t i = 0; i < count; ++i)
    flat += w[i] * (y[i] - mean) * (y[i] - mean);
  struct Solution {
    long double slope, intercept, error;
    double m;
  };
  auto profile = [&](double m) {
    long double xbar = 0, xx = 0, xy = 0;
    const auto ybar = o.fit_offset ? mean : 0;
    for (std::size_t i = 0; i < count; ++i) {
      const auto delta = points[i].steps - first;
      x[i] = delta ? std::pow(static_cast<long double>(m), static_cast<long double>(delta)) : 1;
      if (o.fit_offset) xbar += w[i] * x[i];
    }
    xbar /= total;
    for (std::size_t i = 0; i < count; ++i) {
      xx += w[i] * (x[i] - xbar) * (x[i] - xbar);
      xy += w[i] * (x[i] - xbar) * (y[i] - ybar);
    }
    if (!(xx > 0)) throw std::domain_error("relaxation: linear coefficients cannot be resolved");
    const auto a = std::max(0.L, xy / xx);
    long double ss = 0;
    for (std::size_t i = 0; i < count; ++i) {
      const auto r = (y[i] - ybar) - a * (x[i] - xbar);
      ss += w[i] * r * r;
    }
    return Solution{a, ybar - a * xbar, ss, m};
  };
  Solution best = profile(o.lower);
  auto update = [&](double m) {
    auto candidate = profile(m);
    if (candidate.error < best.error) best = candidate;
    return static_cast<double>(candidate.error / total);
  };
  // Resolve narrow structure near the unit multiplier. Include both
  // endpoints and refine adjacent intervals also at boundary minima.
  std::vector<double> grid(o.grid + 1), residual(o.grid + 1);
  for (std::size_t i = 0; i <= o.grid; ++i) {
    const auto u = 1 - static_cast<double>(i) / static_cast<double>(o.grid);
    grid[i] = std::lerp(o.lower, o.upper, 1 - u * u * u);
    residual[i] = update(grid[i]);
  }
  for (std::size_t i = 0; i <= o.grid; ++i) {
    auto l = i ? i - 1 : i, r = i == o.grid ? i : i + 1;
    if (residual[i] > residual[l] || residual[i] > residual[r] ||
        (residual[i] == residual[l] && residual[i] == residual[r]) || !(grid[l] < grid[r]))
      continue;
    const double width = grid[r] - grid[l];
    auto local = calx::optimisation::brent_minimise([&](double u) { return update(std::lerp(grid[l], grid[r], u)); }, 0.,
                                                    1., 1e-12);
    if (!local.converged) throw std::runtime_error("relaxation: failed to refine a profile minimum");
    update(std::clamp(grid[l] + width * local.x, grid[l], grid[r]));
  }
  if (!(best.slope > 0) || (o.fit_offset && !(flat > 0)))
    throw std::domain_error("relaxation: no identifiable positive decay amplitude");
  using detail::finite;
  Decay d{first,
          best.m,
          finite(best.slope * scale),
          finite(best.intercept * scale),
          best.m == o.lower ? Location::lower : (best.m == o.upper ? Location::upper : Location::interior),
          {},
          finite(std::sqrt(best.error / total) * scale),
          finite(std::sqrt(flat / total) * scale)};
  if (best.m > 0 && best.m < 1) d.time_constant = finite(-static_cast<long double>(o.step_duration) / std::log(best.m));
  return d;
}

struct Uncertainty {
  Decay estimate;
  std::vector<Decay> deletions;
  std::optional<double> multiplier_error;
  std::optional<double> time_error;
};

// Resample entire independent trials, never individual lags. Recalculate
// both centering and regression. Boundary fits invalidate linearized errors.
inline Uncertainty jackknife(std::span<const Trial> trials, std::size_t max_lag, Centering center, Options o = {}) {
  if (trials.size() < 3) throw std::invalid_argument("relaxation: need at least three independent trials");
  auto solve = [&](std::span<const Trial> sample) { return fit(regress(sample, max_lag, center).lags, o); };
  Uncertainty u{solve(trials), {}, {}, {}};
  std::vector<Trial> reduced(trials.begin() + 1, trials.end());
  bool interior = u.estimate.location == Location::interior;
  for (std::size_t i = 0; i < trials.size(); ++i) {
    if (i) reduced[i - 1] = trials[i - 1];
    auto d = solve(reduced);
    interior = interior && d.location == Location::interior;
    u.deletions.push_back(d);
  }
  if (interior) {
    const long double n = trials.size();
    auto error = [&](auto get) {
      long double avg = 0, ss = 0;
      for (const auto& d : u.deletions)
        avg += get(d) / n;
      for (const auto& d : u.deletions) {
        long double delta = get(d) - avg;
        ss += delta * delta;
      }
      return detail::finite(std::sqrt((n - 1) * ss / n));
    };
    u.multiplier_error = error([](const Decay& d) { return d.multiplier; });
    u.time_error = error([](const Decay& d) { return *d.time_constant; });
  }
  return u;
}
} // namespace klimax::criticality::relaxation

// Annual block maxima and design-life risk. See climate-risk/hazards.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <random>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/optimisation/nelder_mead.hpp>

namespace climate_risk::hazards {

struct AnnualMax {
  double location, scale, shape; // GEV convention xi > 0 for a heavy upper tail

  void validate() const {
    if (!(std::isfinite(location) && scale > 0 && std::isfinite(scale) && std::isfinite(shape)))
      throw std::invalid_argument("annual maximum: invalid GEV parameters");
  }
  // -log F(x). The two finite support boundaries have different tails.
  double intensity(double x) const {
    validate();
    if (!std::isfinite(x)) throw std::invalid_argument("annual maximum: invalid threshold");
    const double z = (x - location) / scale;
    if (shape == 0) return std::exp(-z);
    if (shape * z <= -1) return shape < 0 ? 0 : std::numeric_limits<double>::infinity();
    return std::exp(-std::log1p(shape * z) / shape);
  }
  double exceedance(double x) const { return -std::expm1(-intensity(x)); }

  double level(double years) const {
    validate();
    if (!(years > 1 && std::isfinite(years)))
      throw std::invalid_argument("annual maximum: return period must exceed one year");
    const double y = -std::log(-std::log1p(-1 / years));
    const double h = location + scale * (shape == 0 ? y : std::expm1(shape * y) / shape);
    if (!std::isfinite(h)) throw std::overflow_error("annual maximum: return level overflow");
    return h;
  }
  double log_density(double x) const {
    validate();
    if (!std::isfinite(x)) throw std::invalid_argument("annual maximum: invalid observation");
    const double z = (x - location) / scale;
    if (shape != 0 && shape * z <= -1) return -std::numeric_limits<double>::infinity();
    const double a = shape == 0 ? z : std::log1p(shape * z) / shape;
    return -std::log(scale) - (1 + shape) * a - std::exp(-a);
  }
};

struct Peak {
  double covariate, maximum;
};

struct Trend {
  AnnualMax baseline;
  double reference = 0, location_slope = 0, log_scale_slope = 0;
  AnnualMax operator()(double covariate) const {
    const double d = covariate - reference;
    AnnualMax v{baseline.location + d * location_slope, baseline.scale * std::exp(d * log_scale_slope), baseline.shape};
    v.validate();
    return v;
  }
};

// Unbiased sample probability-weighted moments. Center before subtraction.
inline AnnualMax l_moments(std::vector<double> sample) {
  const auto n = sample.size();
  if (n < 3 || !std::all_of(sample.begin(), sample.end(), [](double x) { return std::isfinite(x); }))
    throw std::invalid_argument("GEV L-moments: need at least three finite observations");
  std::sort(sample.begin(), sample.end());
  const long double center = sample[n / 2];
  long double b0 = 0, b1 = 0, b2 = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const long double x = (sample[i] - center) / n, rank = i;
    b0 += x;
    b1 += x * rank / (n - 1);
    b2 += x * rank * (rank - 1) / (n - 1) / (n - 2);
  }
  const double l2 = double(2 * b1 - b0), tau = double((6 * b2 - 6 * b1 + b0) / (2 * b1 - b0));
  if (!(l2 > 0 && tau > -1 && tau < 1)) throw std::domain_error("GEV L-moments: degenerate spread or skew");
  const auto skew = [](double xi) {
    return 2 * (xi == 0 ? std::log(3.) / std::log(2.) : std::expm1(xi * std::log(3.)) / std::expm1(xi * std::log(2.))) - 3;
  };
  double lo = -64, hi = 1;
  for (int i = 0; i < 90; ++i) {
    const double x = std::midpoint(lo, hi);
    if (skew(x) < tau)
      lo = x;
    else
      hi = x;
  }
  const double xi = std::midpoint(lo, hi);
  const double g = std::lgamma(1 - xi);
  const double sigma = l2 * std::exp(-g) * (std::abs(xi) < 1e-10 ? 1 / std::log(2.) : xi / std::expm1(xi * std::log(2.)));
  const double correction = std::abs(xi) < 1e-8 ? std::numbers::egamma : std::expm1(g) / xi;
  AnnualMax model{double(b0 + center) - sigma * correction, sigma, xi};
  model.validate();
  return model;
}

struct Options {
  bool varying_location = true;
  bool varying_scale = false;
  std::optional<double> fixed_shape;
  double minimum_shape = -.45, maximum_shape = .6;
};

struct Fit {
  Trend model;
  double log_likelihood;
  std::size_t parameters;
  bool shape_boundary;
  double aic() const { return 2 * (parameters - log_likelihood); }
};

inline Fit fit(std::span<const Peak> data, Options options = {}) {
  const bool trend = options.varying_location || options.varying_scale;
  const auto fixed = options.fixed_shape;
  if (!(options.minimum_shape > -.5 && options.minimum_shape < options.maximum_shape && options.maximum_shape < 1 &&
        (!fixed || (*fixed >= options.minimum_shape && *fixed <= options.maximum_shape))))
    throw std::invalid_argument("GEV fit: require -0.5 < minimum < maximum < 1 and fixed shape within bounds");
  const std::size_t k = 2 + int(options.varying_location) + int(options.varying_scale) + int(!fixed);
  if (data.size() <= k) throw std::invalid_argument("GEV fit: insufficient blocks");
  long double mean = 0, x0 = 0;
  for (const auto& row : data) {
    if (!std::isfinite(row.maximum) || !std::isfinite(row.covariate))
      throw std::invalid_argument("GEV fit: invalid block");
    mean += row.maximum;
    x0 += row.covariate;
  }
  mean /= data.size();
  x0 /= data.size();
  long double sx = 0, sy = 0;
  for (const auto& row : data) {
    sx += (row.covariate - x0) * (row.covariate - x0);
    sy += (row.maximum - mean) * (row.maximum - mean);
  }
  const double ux = trend ? double(std::sqrt(sx / data.size())) : 1, uy = double(std::sqrt(sy / data.size()));
  if (!(ux > 0 && uy > 0 && std::isfinite(ux + uy))) throw std::domain_error("GEV fit: unresolved variation");
  const double origin = double(x0), offset = double(mean);
  std::vector<Peak> scaled;
  for (const auto& row : data)
    scaled.push_back({trend ? (row.covariate - origin) / ux : 0, (row.maximum - offset) / uy});
  const auto decode = [&](std::span<const double> x) {
    std::size_t j = 2;
    const double b = options.varying_location ? x[j++] : 0;
    const double c = options.varying_scale ? x[j++] : 0;
    return Trend{{x[0], std::exp(x[1]), fixed ? *fixed : x[j]}, 0, b, c};
  };
  constexpr double bad = std::numeric_limits<double>::infinity();
  const auto nll = [&](std::span<const double> x) {
    const auto t = decode(x);
    if (!(t.baseline.shape >= options.minimum_shape && t.baseline.shape <= options.maximum_shape)) return bad;
    double value = 0;
    for (const auto& row : scaled) {
      const double s = t.baseline.scale * std::exp(row.covariate * t.log_scale_slope);
      const double m = t.baseline.location + row.covariate * t.location_slope;
      if (!(s > 0 && std::isfinite(s) && std::isfinite(m))) return bad;
      value -= AnnualMax{m, s, t.baseline.shape}.log_density(row.maximum);
      if (!std::isfinite(value)) return bad;
    }
    return value;
  };
  calx::optimisation::NelderMeadOptions search;
  search.initial_step = {.08};
  search.max_evaluations = 6000;
  search.x_tolerance = 2e-8;
  double best = bad;
  Trend result{};
  // Distinct starts, each expanded to include every observed maximum.
  for (double start : {0., -.2, .25}) {
    const double shape = fixed ? *fixed : std::clamp(start, options.minimum_shape, options.maximum_shape);
    double spread = .8;
    for (auto r : scaled)
      spread = std::max(spread, -1.4 * shape * (r.maximum + .45));
    std::vector<double> seed{-.45, std::log(spread)};
    if (options.varying_location) seed.push_back(0);
    if (options.varying_scale) seed.push_back(0);
    if (!fixed) seed.push_back(shape);
    const auto sol = calx::optimisation::nelder_mead(nll, seed, search);
    if (sol.converged && sol.value < best) {
      best = sol.value;
      const auto t = decode(sol.x);
      result = {{offset + t.baseline.location * uy, t.baseline.scale * uy, t.baseline.shape},
                origin,
                t.location_slope * uy / ux,
                t.log_scale_slope / ux};
    }
    if (fixed) break;
  }
  if (!std::isfinite(best)) throw std::runtime_error("GEV fit: no converged likelihood solution");
  result.baseline.validate();
  const double xi = result.baseline.shape;
  return {result, -best - data.size() * std::log(uy), k,
          !fixed && std::min(xi - options.minimum_shape, options.maximum_shape - xi) < 1.e-6};
}

// Conditional parametric bootstrap. Covariates and future scenario stay fixed.
// Report sensitivity to the shape bounds and fail visibly on bad refits.
struct LevelSample {
  double estimate;
  std::vector<double> levels;
  std::size_t boundary_count = 0;
};

inline LevelSample bootstrap_level(std::span<const Peak> data, Options options, double future, double years,
                                   std::size_t replicates, std::uint64_t seed) {
  if (replicates < 2) throw std::invalid_argument("GEV bootstrap: need at least two replicates");
  const auto current = fit(data, options);
  LevelSample result{current.model(future).level(years), {}};
  std::vector<Peak> simulated(data.begin(), data.end());
  std::mt19937_64 gen(seed);
  for (std::size_t k = 0; k < replicates; ++k) {
    for (auto& obs : simulated) {
      // Open interval, reproducible across standard libraries.
      const double p = (static_cast<double>(gen() >> 12) + .5) * 0x1p-52;
      obs.maximum = current.model(obs.covariate).level(1 / p);
    }
    const auto replicate = fit(simulated, options);
    result.boundary_count += replicate.shape_boundary;
    result.levels.push_back(replicate.model(future).level(years));
  }
  return result;
}

struct Horizon {
  double expected_exceedances;
  double any_exceedance; // independent annual blocks conditional on the supplied scenario
};

inline Horizon risk(std::span<const AnnualMax> sequence, double threshold) {
  if (sequence.empty()) throw std::invalid_argument("design life: empty scenario");
  double count = 0, rate = 0;
  for (const auto& model : sequence) {
    const double a = model.intensity(threshold);
    rate += a;
    count -= std::expm1(-a);
  }
  return {count, -std::expm1(-rate)};
}

// Find the single level with exceedance probability p over the whole sequence.
inline double design_level(std::span<const AnnualMax> sequence, double p) {
  if (sequence.empty() || !(p > 0 && p < 1)) throw std::invalid_argument("design life: invalid probability or duration");
  const double target = -std::log1p(-p);
  // F_i(h)=1-p gives a lower bound. F_i(h)=(1-p)^(1/N) gives an upper bound.
  const double years = -1 / std::expm1(-target / sequence.size());
  double lo = -std::numeric_limits<double>::infinity(), hi = lo;
  for (const auto& model : sequence) {
    lo = std::max(lo, model.level(1 / p));
    hi = std::max(hi, model.level(years));
  }
  for (int i = 0; i < 100; ++i) {
    const double mid = std::midpoint(lo, hi);
    if (mid == lo || mid == hi) break;
    if (risk(sequence, mid).any_exceedance > p)
      lo = mid;
    else
      hi = mid;
  }
  return hi;
}

} // namespace climate_risk::hazards

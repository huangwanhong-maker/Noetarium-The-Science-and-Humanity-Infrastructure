// Confidence sets for a jump, a ratio and a declared finite set of specifications.
#pragma once
#include "design.hpp"
#include <calx/random/stream.hpp>
#include <tyche/probability/distributions.hpp>
#include <optional>

namespace economics::cutoffs {

struct Interval {
  double lower, upper;
  bool contains(double value) const { return lower <= value && value <= upper; }
};
struct Curvature {
  double left = 0, right = 0; // upper bounds on absolute second derivatives in score units
};
struct Inference {
  double estimate, se, bias_bound, radius;
  Interval interval;
};

namespace detail {
using Normal = tyche::probability::Normal;
inline double critical(double level) {
  require(level >= 0.5 && level < 1, "cutoffs: confidence level must lie in [0.5,1)");
  return Normal{}.upper_quantile((1 - level) / 2);
}
inline void validate(const Estimate& e) {
  for (double x : {e.jump.outcome, e.jump.uptake, e.var_y, e.var_d, e.cov_yd, e.left_load, e.right_load})
    require(std::isfinite(x), "cutoffs: nonfinite estimate");
  require(e.var_y >= 0 && e.var_d >= 0 && e.left_load >= 0 && e.right_load >= 0 &&
              std::abs(Real(e.cov_yd)) <= (1 + 1e-13L) * std::sqrt(Real(e.var_y)) * std::sqrt(Real(e.var_d)),
          "cutoffs: invalid covariance or bias loadings");
}
inline Real variance(const Estimate& e, Real t) {
  return std::max(Real(0), e.var_y + t * (t * e.var_d - 2 * Real(e.cov_yd)));
}
inline Real bound(const Estimate& e, Curvature m) {
  require(m.left >= 0 && m.right >= 0 && std::isfinite(m.left) && std::isfinite(m.right),
          "cutoffs: finite nonnegative curvature bounds required");
  return Real(e.left_load) * m.left + Real(e.right_load) * m.right;
}
inline Interval around(double value, double radius) {
  return {checked(Real(value) - radius), checked(Real(value) + radius)};
}

// Solve for the radius in outcome units. Bisection on the excess over B
// keeps the tail probability stable even when B / se is very large.
inline double half_width(double se, double B, double level) {
  auto z = critical(level);
  supported(se > 0, "cutoffs: no estimable sampling variance for this contrast");
  if (!B) return checked(Real(z) * se);
  double low = 0, high = z;
  for (int k = 0; k < 64; ++k) {
    auto t = std::midpoint(low, high);
    double tail = Normal{}.survival(t) + Normal{}.survival(t + 2 * (B / se));
    if (tail > 1 - level)
      low = t;
    else
      high = t;
  }
  return checked(Real(B) + Real(se) * high);
}
inline Inference evaluate(const Estimate& e, double t, Curvature y, Curvature d, double level) {
  validate(e);
  require(std::isfinite(t), "cutoffs: nonfinite effect under test");
  double v = checked(Real(e.jump.outcome) - Real(t) * e.jump.uptake);
  double se = checked(std::sqrt(variance(e, t)));
  double bias = checked(bound(e, y) + std::abs(Real(t)) * bound(e, d));
  double radius = half_width(se, bias, level);
  return {v, se, bias, radius, around(v, radius)};
}
} // namespace detail

// With no supplied bound, assumes smoothing bias is negligible. For a
// bounded-curvature analysis use the ordinary local-linear estimate by default.
inline Inference confidence(const Estimate& e, Curvature y = {}, double level = .95) {
  return detail::evaluate(e, 0, y, {}, level);
}

// Test a candidate without dividing by the first stage. Accept exactly when
// interval.contains(0). Fixed windows and separate smoothness bounds for Y,D.
inline Inference test_effect(const Estimate& e, double effect, Curvature y = {}, Curvature d = {}, double level = .95) {
  detail::require(e.fuzzy, "cutoffs: testing a ratio requires uptake observations");
  return detail::evaluate(e, effect, y, d, level);
}

struct Ratio {
  std::optional<double> point, delta_se;
  bool first_stage_separated = false;
  std::vector<Interval> regions;
  bool contains(double value) const {
    return std::any_of(regions.begin(), regions.end(), [&](auto interval) { return interval.contains(value); });
  }
};

// Invert (Y - t D)^2 <= z^2 Var(Y - t D) for all real t at fixed windows.
// No smoothness bound here. In particular a weak first stage can give two
// rays, the whole line or an empty set in degenerate cases.
inline Ratio fieller(const Estimate& e, double level = .95) {
  using namespace detail;
  require(e.fuzzy, "cutoffs: Fieller inversion requires uptake observations");
  validate(e);
  const Real z = critical(level);
  const Real y = e.jump.outcome, d = e.jump.uptake;
  Ratio result;
  if (d != 0) {
    Real t = y / d;
    // The linearized ratio is a diagnostic. Failure to represent it must
    // not prevent test inversion at a nearly zero first stage.
    if (std::abs(t) <= std::numeric_limits<double>::max()) {
      result.point = checked(t);
      Real se = std::sqrt(variance(e, t)) / std::abs(d);
      if (se <= std::numeric_limits<double>::max()) result.delta_se = checked(se);
    }
  }
  Real a = d * d - z * z * e.var_d, b = 2 * (z * z * e.cov_yd - y * d), c = y * y - z * z * e.var_y;
  const Real scale = std::max({std::abs(a), std::abs(b), std::abs(c)});
  if (scale > 0) {
    a /= scale;
    b /= scale;
    c /= scale;
  }
  result.first_stage_separated = a > 0;
  auto& set = result.regions;
  constexpr double inf = std::numeric_limits<double>::infinity();
  if (a == 0) {
    if (b > 0)
      set.push_back({-inf, checked(-c / b)});
    else if (b < 0)
      set.push_back({checked(-c / b), inf});
    else if (c <= 0)
      set.push_back({-inf, inf});
    return result;
  }
  Real disc = b * b - 4 * a * c;
  if (std::abs(disc) <= 16 * std::numeric_limits<Real>::epsilon() * (b * b + std::abs(4 * a * c))) disc = 0;
  if (disc <= 0) {
    if (a < 0)
      set.push_back({-inf, inf});
    else if (disc == 0) {
      double t = checked(-b / (2 * a));
      set.push_back({t, t});
    }
    return result;
  }
  Real q = -.5L * (b + std::copysign(std::sqrt(disc), b));
  double lo = checked(q / a), hi = checked(c / q);
  if (lo > hi) std::swap(lo, hi);
  if (a > 0)
    set.push_back({lo, hi});
  else {
    set.push_back({-inf, lo});
    set.push_back({hi, inf});
  }
  return result;
}

// Conditional finite-sample alternative for bounded responses. Supply a
// known range width and curvature before observing the responses. Weights
// must be fixed given the scores and clusters. See the guide for conditions.
struct Limits {
  double width;
  Curvature curvature;
  Limits(double width, Curvature curvature) : width(width), curvature(curvature) {}
};
struct Bounded {
  double bias_bound, sampling_bound;
  Interval interval;
};
namespace detail {
inline double hoeffding(const Estimate& e, Limits limits, double level) {
  require(level > 0 && level < 1 && limits.width > 0 && std::isfinite(limits.width) && e.range_scale > 0 &&
              std::isfinite(e.range_scale),
          "cutoffs: invalid range, scale or confidence level");
  return checked(Real(e.range_scale) * limits.width * std::sqrt(.5L * std::log(2.L / (1 - level))));
}
} // namespace detail

inline Bounded bounded_confidence(const Estimate& e, Limits y, double level = .95) {
  detail::validate(e);
  auto bias = detail::checked(detail::bound(e, y.curvature));
  auto noise = detail::hoeffding(e, y, level);
  return {bias, noise, detail::around(e.jump.outcome, detail::checked(detail::Real(bias) + noise))};
}

// For each null t, a single Hoeffding test of Y - t D has radius
// R_y + |t| R_d. Invert both half-lines, with no delta approximation.
inline std::vector<Interval> bounded_ratio(const Estimate& e, Limits y, Limits d, double level = .95) {
  using namespace detail;
  require(e.fuzzy, "cutoffs: bounded ratio requires uptake observations");
  validate(e);
  const Real ry = bound(e, y.curvature) + hoeffding(e, y, level);
  const Real rd = bound(e, d.curvature) + hoeffding(e, d, level);
  constexpr double inf = std::numeric_limits<double>::infinity();
  std::vector<Interval> regions;
  for (int sign : {-1, 1}) {
    // t = sign * u, u >= 0. Each inequality has the form slope * u <= intercept.
    Real lo = 0, hi = inf;
    for (int face : {-1, 1}) {
      Real slope = -Real(face * sign) * e.jump.uptake - rd;
      Real intercept = ry - Real(face) * e.jump.outcome;
      if (slope > 0)
        hi = std::min(hi, intercept / slope);
      else if (slope < 0)
        lo = std::max(lo, intercept / slope);
      else if (intercept < 0)
        hi = -1;
    }
    if (lo > hi) continue;
    const double upper = std::isinf(hi) ? inf : checked(hi);
    const double lower = checked(lo);
    if (sign < 0)
      regions.push_back({-upper, -lower});
    else if (!regions.empty() && regions.front().upper == 0 && lower == 0)
      regions.front().upper = upper;
    else
      regions.push_back({lower, upper});
  }
  return regions;
}

struct FamilyOptions {
  double level = .95;
  std::size_t draws = 0; // zero requests Bonferroni, otherwise Gaussian multiplier maxima
  std::uint64_t seed = 1729;
};
struct Bands {
  Series estimates, se;
  calx::linalg::Matrix covariance;
  double critical = 0;
  std::vector<Interval> pointwise, simultaneous;
};

// Simultaneous uncertainty in the corrected reduced-form jumps. Prespecify
// the whole finite grid. All fits share rows, group definitions and cutoff.
inline Bands bandwidths(Sample data, std::span<const Design> grid, FamilyOptions options = {}) {
  using namespace detail;
  const double z = critical(options.level);
  std::size_t k = grid.size();
  require(k && k <= Series{}.max_size() / k, "cutoffs: empty or oversized family");
  require(options.draws < Series{}.max_size(), "cutoffs: invalid draw count");
  double rank = std::ceil(options.level * static_cast<double>(options.draws + 1));
  require(!options.draws || rank <= options.draws, "cutoffs: too few draws for requested level");
  Bands r;
  r.covariance = calx::linalg::Matrix(k);
  std::vector<Series> scores(k);
  for (std::size_t j = 0; j < k; ++j) {
    require(grid[j].cutoff == grid.front().cutoff, "cutoffs: use one cutoff for all bandwidths");
    auto e = fit(data, grid[j]).corrected;
    auto ci = confidence(e, {}, options.level);
    r.estimates.push_back(ci.estimate);
    r.se.push_back(ci.se);
    r.pointwise.push_back(ci.interval);
    for (auto pair : e.scores)
      scores[j].push_back(pair.outcome);
    for (std::size_t t = 0; t <= j; ++t) {
      Real cov = 0;
      for (std::size_t i = 0; i < e.scores.size(); ++i)
        cov += Real(scores[j][i]) * scores[t][i];
      r.covariance(j, t) = r.covariance(t, j) = checked(cov);
    }
  }
  r.critical = Normal{}.upper_quantile((1 - options.level) / (2. * k));
  if (options.draws && k > 1) {
    // Only k Gaussian directions at most. For standardized scores S with
    // G rows (clusters), S' Z has law P R' N from S P = Q R, even at low rank.
    const auto g = scores.front().size();
    require(g <= Series{}.max_size() / k, "cutoffs: score matrix too large");
    calx::linalg::Rectangular matrix(g, k);
    for (std::size_t j = 0; j < k; ++j)
      for (std::size_t i = 0; i < g; ++i)
        matrix(i, j) = scores[j][i] / r.se[j];
    auto f = calx::linalg::qr(std::move(matrix));
    calx::random::Stream rng(options.seed, 0, 0, 0);
    Series maxima(options.draws), draw(std::min(k, g));
    for (auto& m : maxima) {
      for (auto& v : draw)
        v = rng.normal();
      for (std::size_t j = 0; j < k; ++j) {
        double t = 0;
        for (std::size_t i = 0; i < std::min(j + 1, draw.size()); ++i)
          t += draw[i] * f.factors(i, j);
        m = std::max(m, std::abs(t));
      }
    }
    auto quantile = maxima.begin() + static_cast<std::ptrdiff_t>(rank - 1);
    std::nth_element(maxima.begin(), quantile, maxima.end());
    r.critical = std::max(z, *quantile);
  }
  for (std::size_t j = 0; j < k; ++j)
    r.simultaneous.push_back(around(r.estimates[j], checked(Real(r.se[j]) * r.critical)));
  return r;
}
} // namespace economics::cutoffs

// Temporal contrasts, line-of-sight geometry and empirical GNSS comparisons.
#pragma once

#include <geography/deformation/network.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::deformation {

struct Kinematics {
  // Speed, optionally annual sine and cosine, then jumps in input order,
  // then optional sensitivity to an acquisition-dependent nuisance variable.
  Vector coefficients;
  Matrix covariance;
  std::size_t degrees_of_freedom;
  double chi_square; // temporal model misfit beyond network closure
};

// Time in years. Every column is differenced against the relevant datum.
// Separate components can share a trend without sharing a displacement level.
inline Kinematics kinematics(const Network& fit, std::span<const double> time, bool annual = false,
                             std::span<const double> jumps = {}, std::span<const double> nuisance = {}) {
  const auto n = fit.epochs();
  if (time.size() != n || (!nuisance.empty() && nuisance.size() != n))
    throw std::invalid_argument("deformation: one time and covariate per epoch");
  for (std::size_t i = 0; i < n; i++) {
    detail::finite(time[i]);
    if (i && !(time[i] > time[i - 1])) throw std::invalid_argument("deformation: times must increase");
  }
  for (auto t : jumps)
    if (!(t > time.front() && t <= time.back())) throw std::invalid_argument("deformation: jump outside time span");
  for (auto b : nuisance)
    detail::finite(b);
  std::vector<std::size_t> indices;
  for (std::size_t i = 0; i < n; i++)
    if (i != fit.datum(i)) indices.push_back(i);
  const auto m = indices.size();
  if (jumps.size() >= m) throw std::invalid_argument("deformation: insufficient epochs");
  const auto p = 1 + 2 * std::size_t(annual) + jumps.size() + !nuisance.empty();
  if (p > m) throw std::invalid_argument("deformation: insufficient independent displacements");
  Design a(m, p);
  Vector y(m);
  Matrix c(m);
  for (std::size_t i = 0; i < m; ++i) {
    const auto k = indices[i], anchor = fit.datum(k);
    std::size_t col = 0;
    a(i, col++) = time[k] - time[anchor];
    if (annual) {
      const double t = 2 * std::numbers::pi * (time[k] - time[0]);
      const double t0 = 2 * std::numbers::pi * (time[anchor] - time[0]);
      a(i, col++) = std::sin(t) - std::sin(t0);
      a(i, col++) = std::cos(t) - std::cos(t0);
    }
    for (auto t : jumps)
      a(i, col++) = (time[k] >= t) - (time[anchor] >= t);
    if (!nuisance.empty()) a(i, col) = nuisance[k] - nuisance[anchor];
    y[i] = fit.displacements()[k];
    for (std::size_t j = 0; j < m; ++j)
      c(i, j) = fit.covariance()(k, indices[j]);
  }
  const detail::Adjustment model(std::move(a), std::move(y), c);
  return {model.solution(), model.covariance(), m - p, detail::square(model.residual())};
}

using ENU = std::array<double, 3>;

// Derivative of slant range with respect to ground motion (positive away).
// Angles are radians at the ground. Bearing points from the ground to the
// sensor, clockwise from geodetic north. Convert flight headings before use.
inline ENU range_direction(double incidence, double bearing) {
  if (!(incidence >= 0 && incidence <= std::numbers::pi / 2))
    throw std::invalid_argument("deformation: incidence outside [0,pi/2]");
  detail::finite(bearing);
  return {-std::sin(incidence) * std::sin(bearing), -std::sin(incidence) * std::cos(bearing), -std::cos(incidence)};
}

struct Projection {
  ENU direction;
  double observed;
};

namespace detail {
inline void unit(const ENU& direction) {
  if (std::abs(norm(direction) - 1) > 1e-10) throw std::invalid_argument("deformation: need unit ENU directions");
}
inline Adjustment motion_model(std::span<const Projection> rows, const Matrix& covariance, double threshold) {
  size(rows.size());
  Design a(rows.size(), 3);
  Vector y(rows.size());
  for (std::size_t i = 0; i < rows.size(); i++) {
    unit(rows[i].direction);
    y[i] = rows[i].observed;
    for (std::size_t k = 0; k < 3; k++)
      a(i, k) = rows[i].direction[k];
  }
  return Adjustment(std::move(a), std::move(y), covariance, threshold);
}
} // namespace detail

class Motion {
  detail::Adjustment fit_;

public:
  // Additional GNSS constraints are ordinary rows with explicit covariance.
  Motion(std::span<const Projection> rows, const Matrix& covariance, double threshold = 1.e-11)
      : fit_(detail::motion_model(rows, covariance, threshold)) {}
  std::size_t rank() const { return fit_.rank(); }
  double chi_square() const { return detail::square(fit_.residual()); }
  std::size_t degrees_of_freedom() const { return fit_.count() - rank(); }
  std::optional<Estimate> contrast(const ENU& direction) const { return fit_.contrast(direction); }
  Matrix covariance() const { return fit_.covariance(); } // only for full-rank geometry
};

// GNSS projection with different look vectors at two sites. Covariance
// order is target E,N,U, reference E,N,U including all cross terms.
inline Estimate relative_range(const ENU& target, const ENU& reference, const ENU& target_direction,
                               const ENU& reference_direction, const Matrix& errors) {
  detail::unit(target_direction);
  detail::unit(reference_direction);
  detail::semidefinite(errors, 6);
  Vector a(6);
  double value = 0;
  for (std::size_t j = 0; j < 3; j++) {
    a[j] = target_direction[j];
    a[j + 3] = -reference_direction[j];
    value += a[j] * detail::finite(target[j]) + a[j + 3] * detail::finite(reference[j]);
  }
  long double variance = 0;
  for (std::size_t i = 0; i < 6; i++)
    for (std::size_t j = 0; j < 6; j++)
      variance += static_cast<long double>(a[i]) * errors(i, j) * a[j];
  return {detail::checked(value), std::sqrt(std::max(0., detail::checked(static_cast<double>(variance))))};
}

struct Match {
  std::size_t site, block;
  double radar, ground; // same axis, sign, datum, units and time window
};

struct Agreement {
  std::size_t records, sites, blocks;
  double bias, rms, centered_rms;
  double pair_rms;                             // RMS of all unique inter-site residual differences
  double min_without_block, max_without_block; // sensitivity of pair RMS
};

// Mean within each unique site before computing equal-site diagnostics.
// Compare every site pair in linear time with a centered sum of squares.
// Removing one whole spatial block at a time avoids treating the O(n^2)
// differences as independent observations.
inline Agreement agreement(std::span<const Match> rows) {
  struct Group {
    std::size_t count = 0, block = 0;
    long double sum = 0;
  };
  std::map<std::size_t, Group> sites;
  for (const auto& row : rows) {
    auto& g = sites[row.site];
    if (g.count && g.block != row.block) throw std::invalid_argument("deformation: site in multiple spatial blocks");
    ++g.count;
    g.block = row.block;
    g.sum += static_cast<long double>(detail::finite(row.radar)) - detail::finite(row.ground);
  }
  struct Moments {
    std::size_t count = 0;
    long double mean = 0, square = 0;
    void add(long double x) {
      const auto dx = x - mean;
      mean += dx / ++count;
      square += dx * (x - mean);
    }
    // Merge nonempty disjoint groups using the between-group variance.
    void merge(const Moments& b) {
      if (!b.count) return;
      const auto d = b.mean - mean;
      const auto n = count + b.count;
      square += b.square + d * d * count * b.count / n;
      mean += d * b.count / n;
      count = n;
    }
    double pairs() const {
      if (count < 2) throw std::invalid_argument("deformation: need two sites after block deletion");
      return detail::checked(static_cast<double>(std::sqrt(2 * square / (count - 1))));
    }
  };
  Moments all;
  std::map<std::size_t, Moments> groups;
  for (auto [key, g] : sites) {
    groups[g.block].add(g.sum / g.count);
    all.add(g.sum / g.count);
  }
  // Prefix/suffix combination avoids instability when the omitted
  // group accounts for almost all variation in the complete data.
  if (groups.size() < 2) throw std::invalid_argument("deformation: need multiple spatial blocks");
  auto lo = std::numeric_limits<double>::infinity();
  double hi = 0;
  std::vector<Moments> prefix(1);
  for (const auto& [key, g] : groups) {
    auto acc = prefix.back();
    acc.merge(g);
    prefix.push_back(acc);
  }
  Moments suffix;
  for (auto it = groups.rbegin(); it != groups.rend(); ++it) {
    prefix.pop_back();
    auto reduced = prefix.back();
    reduced.merge(suffix);
    const auto score = reduced.pairs();
    lo = std::min(lo, score);
    hi = std::max(hi, score);
    suffix.merge(it->second);
  }
  const double mean = detail::checked(static_cast<double>(all.mean));
  const double spread = detail::checked(static_cast<double>(std::sqrt(all.square / all.count)));
  return {rows.size(), all.count, groups.size(), mean, detail::checked(std::hypot(mean, spread)), spread, all.pairs(),
          lo,          hi};
}

} // namespace geography::deformation

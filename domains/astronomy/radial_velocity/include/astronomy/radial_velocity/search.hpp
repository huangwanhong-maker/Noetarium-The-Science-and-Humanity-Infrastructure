// Conditional Keplerian profile search and fixed-grid Gaussian null trials.
#pragma once

#include <astronomy/radial_velocity/profile.hpp>
#include <calx/random/stream.hpp>
#include <cstdint>

namespace astronomy::radial_velocity {

struct Grid {
  double min_frequency, max_frequency; // cycles/day
  Index intervals;                     // both ends included
  Vector eccentricities{0};
  Index mean_samples = 12; // equally spaced M for each positive eccentricity
  Index trials = 0;
  std::uint64_t seed = 0;
};

struct Peak {
  Shape shape;
  double improvement; // null chi2 minus alternative chi2
};

struct Scan {
  double null_chi2;
  std::vector<std::optional<Peak>> grid; // best phase and e at each frequency
  std::vector<Peak> peaks;               // local maxima, strongest first
  Index templates = 0, skipped = 0, exceedances = 0;
  Vector null_maxima;
  std::optional<double> false_alarm;
};

namespace detail {
inline bool normalize(Vector& x, double reference, double tol) {
  auto norm = std::sqrt(norm2(x));
  if (!(norm > reference * tol)) return false;
  for (auto& v : x)
    v /= norm;
  return true;
}

// Project out the same known signals and linear baseline at every
// candidate. The residual coordinate space has identity covariance.
inline Vector residual(const la::Qr& q, std::span<const double> x) {
  auto r = la::apply_qt(q, x);
  r.erase(r.begin(), r.begin() + q.rank);
  return r;
}

inline bool project(const la::Qr& q, Vector& a, Vector& b, double tol) {
  auto na = std::sqrt(norm2(a)), nb = std::sqrt(norm2(b));
  a = residual(q, a);
  b = residual(q, b);
  if (!normalize(a, std::max(na, nb), tol)) return false;
  // Reorthogonalization is important near daily and annual aliases.
  for (int j = 0; j < 2; ++j) {
    double d = std::inner_product(a.begin(), a.end(), b.begin(), 0.);
    for (Index k = 0; k < a.size(); ++k)
      b[k] -= d * a[k];
  }
  return normalize(b, std::max(na, nb), tol);
}

inline double score(const Vector& r, const Vector& a, const Vector& b) {
  double u = 0, v = 0;
  for (Index i = 0; i < r.size(); ++i) {
    u += r[i] * a[i];
    v += r[i] * b[i];
  }
  return finite(u * u + v * v);
}
} // namespace detail

inline Scan scan(const Series& series, const Grid& grid, std::span<const Shape> known = {}) {
  detail::require(grid.min_frequency > 0 && grid.max_frequency > grid.min_frequency && std::isfinite(grid.max_frequency) &&
                      grid.intervals > 0 && grid.intervals < std::numeric_limits<Index>::max() && grid.mean_samples > 0 &&
                      !grid.eccentricities.empty() && grid.trials <= std::numeric_limits<std::uint32_t>::max(),
                  "radial velocity: invalid search dimensions");
  Index count = 0;
  for (auto e : grid.eccentricities) {
    detail::validate(Shape{1 / grid.min_frequency, e, 0});
    auto n = e == 0 ? Index{1} : grid.mean_samples;
    detail::require(n <= std::numeric_limits<Index>::max() - count, "radial velocity: too many templates");
    count += n;
  }
  detail::checked_size(grid.intervals + 1, count);
  series.check_capacity(known.size() + 1);
  auto f = series.factor(known);
  if (!f) throw std::domain_error("radial velocity: singular null model");
  auto r = detail::residual(f->qr, series.whitened_values());
  std::vector<Vector> draws;
  if (grid.trials) detail::checked_size(grid.trials, r.size());
  for (Index i = 0; i < grid.trials; ++i) {
    calx::random::Stream rng(grid.seed, static_cast<std::uint32_t>(i), 0, 0);
    Vector z(r.size());
    for (auto& v : z)
      v = rng.normal();
    draws.push_back(std::move(z));
  }

  Scan out{};
  out.null_chi2 = detail::norm2(r);
  out.null_maxima.resize(grid.trials);
  for (Index i = 0; i <= grid.intervals; ++i) {
    auto frequency = std::lerp(grid.min_frequency, grid.max_frequency, static_cast<double>(i) / grid.intervals);
    std::optional<Peak> best;
    for (auto e : grid.eccentricities) {
      Index n = e == 0 ? 1 : grid.mean_samples;
      for (Index j = 0; j < n; ++j) {
        Shape z{1 / frequency, e, tau * j / n};
        auto [a, b] = series.columns(z);
        ++out.templates;
        if (!detail::project(f->qr, a, b, series.model().rank_tolerance)) {
          ++out.skipped;
          continue;
        }
        auto delta = detail::score(r, a, b);
        if (!best || delta > best->improvement) best = Peak{z, delta};
        for (Index k = 0; k < draws.size(); ++k)
          out.null_maxima[k] = std::max(out.null_maxima[k], detail::score(draws[k], a, b));
      }
    }
    out.grid.push_back(best);
  }
  for (Index i = 0; i < out.grid.size(); ++i)
    if (out.grid[i]) {
      auto d = out.grid[i]->improvement;
      if (i > 0 && out.grid[i - 1] && out.grid[i - 1]->improvement >= d) continue;
      if (i + 1 < out.grid.size() && out.grid[i + 1] && out.grid[i + 1]->improvement > d) continue;
      out.peaks.push_back(*out.grid[i]);
    }
  std::stable_sort(out.peaks.begin(), out.peaks.end(), [](auto a, auto b) { return a.improvement > b.improvement; });
  if (grid.trials && !out.peaks.empty()) {
    for (auto z : out.null_maxima)
      if (z >= out.peaks.front().improvement) ++out.exceedances;
    out.false_alarm = (out.exceedances + 1.) / (grid.trials + 1.);
  }
  return out;
}
} // namespace astronomy::radial_velocity

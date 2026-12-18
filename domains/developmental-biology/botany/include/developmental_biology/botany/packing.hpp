// Finite point packing diagnostics and common-angle optimization.
#pragma once

#include <developmental_biology/botany/phyllotaxis.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace developmental_biology::botany {

struct Sphere {
  double radius;
  Vec3 center{};
};

struct Spacing {
  double minimum = 0., mean = 0., standard_deviation = 0.;
  std::vector<std::size_t> nearest;
  std::vector<double> distance;
  std::map<std::size_t, std::size_t> lag_histogram;
};

// By default measure Euclidean chord distance. A supplied sphere requests
// shortest great-circle arc length and requires positions on that sphere.
inline Spacing spacing(std::span<const Vec3> points, std::optional<Sphere> sphere = std::nullopt) {
  using namespace physis::geometry::operators;
  using physis::geometry::norm;
  const auto n = points.size();
  if (n < 2) throw std::invalid_argument("spacing needs at least two sites");
  std::vector<Vec3> directions;
  if (sphere) {
    if (!(sphere->radius > 0. && std::isfinite(sphere->radius)))
      throw std::invalid_argument("sphere radius must be positive and finite");
    for (const auto& point : points) {
      const auto v = point - sphere->center;
      if (!(std::abs(norm(v) / sphere->radius - 1) <= 1e-10))
        throw std::domain_error("point off the specified sphere");
      directions.push_back(detail::normalized_axis(v));
    }
  }
  Spacing result;
  result.nearest.resize(n);
  result.distance.assign(n, std::numeric_limits<double>::infinity());
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = i + 1; j < n; ++j) {
      double d;
      if (sphere) {
        const auto& a = directions[i];
        const auto& b = directions[j];
        d = sphere->radius * (2 * std::atan2(norm(a - b), norm(a + b)));
      } else d = norm(points[i] - points[j]);
      if (!std::isfinite(d)) throw std::domain_error("unrepresentable distance");
      // Equal distances keep the lower index, by iteration order.
      if (d < result.distance[i]) {
        result.distance[i] = d;
        result.nearest[i] = j;
      }
      if (d < result.distance[j]) {
        result.distance[j] = d;
        result.nearest[j] = i;
      }
    }
  result.minimum = *std::min_element(result.distance.begin(), result.distance.end());
  long double mean = 0.;
  for (std::size_t i = 0; i < n; ++i) {
    const auto j = result.nearest[i];
    ++result.lag_histogram[i < j ? j - i : i - j];
    mean += (result.distance[i] - mean) / (i + 1);
  }
  result.mean = double(mean);
  long double rms = 0.;
  for (double d : result.distance) rms = std::hypot(rms, (d - mean) / std::sqrt((long double)n));
  result.standard_deviation = double(rms);
  return result;
}

struct Packing {
  double divergence;           // radians in [0, pi]
  double minimum_separation;   // attained Euclidean distance
  double upper_estimate;       // numerical bisection bound
};

// Maximize the minimum chord distance with annular areas fixed and a single
// divergence angle. Each index lag excludes periodic open arcs of angles.
// Bisection tests the entire [0, pi] interval, including separated components.
inline Packing optimize_divergence(const Receptacle& surface, std::size_t n, double relative_tolerance = 1e-8) {
  if (n < 2 || n > 1024) throw std::invalid_argument("finite packing search accepts 2 to 1024 sites");
  if (!(relative_tolerance >= 1e-10 && relative_tolerance < 1.))
    throw std::invalid_argument("packing relative tolerance must lie in [1e-10, 1)");
  constexpr auto pi = std::numbers::pi_v<long double>;
  const auto sites = surface.spiral(n, 0.);
  struct Pair { long double base, swing; };
  std::vector<Pair> pairs;
  pairs.reserve(n * (n - 1) / 2);
  long double upper = std::numeric_limits<long double>::infinity();
  for (std::size_t k = 1; k < n; ++k)
    for (std::size_t i = k; i < n; ++i) {
      const auto& a = sites[i].position;
      const auto& b = sites[i - k].position;
      const long double x = a[0], y = b[0], dz = (long double)a[2] - b[2];
      const auto swing = 2 * std::sqrt(x) * std::sqrt(y);
      if (!(swing > 0 && std::isfinite(swing)))
        throw std::domain_error("unresolved meridian radius in packing");
      pairs.push_back({std::hypot(x - y, dz), swing});
      upper = std::min(upper, std::hypot(x + y, dz));
    }
  if (!(upper > 0 && std::isfinite(upper))) throw std::domain_error("unresolved packing scale");

  // For lag k, d^2 = base^2 + swing^2 sin^2(k delta / 2).
  using Interval = std::pair<long double, long double>;
  std::vector<Interval> forbidden;
  auto feasible_angle = [&](long double target) -> std::optional<long double> {
    forbidden.clear();
    std::size_t cursor = 0;
    for (std::size_t k = 1; k < n; ++k) {
      long double square = 0.;
      for (std::size_t i = k; i < n; ++i) {
        const auto [base, swing] = pairs[cursor++];
        if (target <= base) continue;
        const auto q = ((target - base) / swing) * ((target + base) / swing);
        if (q > 1) return std::nullopt;
        square = std::max(square, q);
      }
      if (square == 0.) continue;
      const auto width = 2 * std::asin(std::sqrt(square));
      for (std::size_t j = 0; j <= k / 2; ++j) {
        const auto center = 2 * pi * j;
        forbidden.emplace_back((center - width) / k, (center + width) / k);
      }
    }
    std::sort(forbidden.begin(), forbidden.end());
    long double candidate = 0.;
    for (const auto& [lo, hi] : forbidden) {
      if (candidate <= lo) break;
      candidate = std::max(candidate, hi);
      if (candidate > pi) return std::nullopt;
    }
    return candidate;
  };

  long double lower = 0., angle = 0.;
  for (int iteration = 0; iteration < 80 && upper - lower > relative_tolerance * upper; ++iteration) {
    const auto trial = lower + (upper - lower) / 2;
    if (const auto feasible = feasible_angle(trial)) {
      lower = trial;
      angle = *feasible;
    } else upper = trial;
  }
  // Recompute in returned coordinates so an unresolved optimum is visible.
  const auto d = spacing(positions(surface.spiral(n, double(angle)))).minimum;
  if (!(d > 0. && upper - d <= 2 * relative_tolerance * upper))
    throw std::domain_error("insufficient precision for the packing tolerance");
  return {double(angle), d, std::max(d, double(upper))};
}
} // namespace developmental_biology::botany

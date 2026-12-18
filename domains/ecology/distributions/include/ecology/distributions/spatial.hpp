#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace ecology::distributions {
struct Point {
  double x, y;
};
struct Rectangle {
  double left, bottom, right, top;
  void check() const {
    if (!(std::isfinite(right - left) && std::isfinite(top - bottom) && right > left && top > bottom))
      throw std::invalid_argument("invalid rectangle");
  }
  bool contains(Point p) const { return p.x >= left && p.x < right && p.y >= bottom && p.y < top; }
  double distance(Point p) const {
    return std::hypot(std::max({left - p.x, p.x - right, 0.}), std::max({bottom - p.y, p.y - top, 0.}));
  }
};
struct Split {
  std::vector<std::size_t> train, test, buffer;
};
inline Split holdout(std::span<const Point> centers, Rectangle withheld, double gap) {
  withheld.check();
  if (!(std::isfinite(gap) && gap >= 0)) throw std::invalid_argument("invalid buffer distance");
  Split result;
  for (std::size_t i = 0; i < centers.size(); ++i) {
    auto p = centers[i];
    if (!std::isfinite(p.x) || !std::isfinite(p.y)) throw std::invalid_argument("invalid coordinates");
    if (withheld.contains(p))
      result.test.push_back(i);
    else if (withheld.distance(p) < gap)
      result.buffer.push_back(i);
    else
      result.train.push_back(i);
  }
  if (result.test.empty() || result.train.empty()) throw std::invalid_argument("empty spatial partition");
  return result;
}

struct Stem {
  Point position;
  double intensity; // fitted or known intensity per unit area at this location
};
struct Clustering {
  double radius;
  std::size_t pairs; // unordered
  double k;
  double centered_l;
};
enum class Reference { poisson, fixed_total };

// Translation correction in a rectangular window. The first radius
// reached by a pair receives both directed contributions.
inline std::vector<Clustering> clustering(Rectangle window, std::span<const Stem> stems, std::span<const double> radii,
                                          Reference null = Reference::poisson) {
  window.check();
  const double width = window.right - window.left, height = window.top - window.bottom;
  if (stems.size() < 2 || radii.empty() || (null != Reference::poisson && null != Reference::fixed_total))
    throw std::invalid_argument("clustering data");
  double previous = -1;
  for (auto r : radii) {
    if (!(r > previous && r >= 0 && r < std::min(width, height))) throw std::invalid_argument("radii inside shorter edge");
    previous = r;
  }
  std::vector<Stem> sorted(stems.begin(), stems.end());
  for (auto& a : sorted)
    if (!window.contains(a.position) || !std::isfinite(a.intensity) || a.intensity <= 0)
      throw std::invalid_argument("stem location or intensity");
  std::sort(sorted.begin(), sorted.end(), [](auto& a, auto& b) { return a.position.x < b.position.x; });
  std::vector<long double> hist(radii.size());
  std::vector<std::size_t> bins(radii.size());
  for (std::size_t i = 0; i < sorted.size(); ++i) {
    auto& a = sorted[i];
    for (std::size_t j = i + 1; j < sorted.size(); ++j) {
      auto& b = sorted[j];
      double x = b.position.x - a.position.x;
      if (x > radii.back()) break;
      double y = std::abs(a.position.y - b.position.y);
      if (y > radii.back()) continue;
      auto bin = std::lower_bound(radii.begin(), radii.end(), std::hypot(x, y));
      if (bin == radii.end()) continue;
      const auto k = static_cast<std::size_t>(bin - radii.begin());
      ++bins[k];
      hist[k] += 2.L / a.intensity / b.intensity / (width - x) / (height - y);
    }
  }
  std::vector<Clustering> result;
  long double correction =
      null == Reference::fixed_total ? static_cast<long double>(stems.size()) / (stems.size() - 1) : 1;
  long double sum = 0;
  std::size_t pairs = 0;
  for (std::size_t i = 0; i < radii.size(); ++i) {
    sum += hist[i];
    pairs += bins[i];
    const auto k = static_cast<double>(correction * sum);
    if (!std::isfinite(k)) throw std::overflow_error("unstable spatial pair weights");
    result.push_back({radii[i], pairs, k, std::sqrt(k / std::numbers::pi) - radii[i]});
  }
  return result;
}
} // namespace ecology::distributions

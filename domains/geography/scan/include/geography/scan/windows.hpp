// Candidate spatial windows. Geometry and travel times must be specified
// independently of the pattern of marks to be tested.
#pragma once
#include <morphe/combinatorics/shortest_paths.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <set>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::scan {
struct Point {
  double x, y;
};
using Window = std::vector<std::size_t>;

// Duplicated memberships at different radii count once. A list of indices
// is itself the identity of a window, including any boundary ties.
class Windows {
public:
  explicit Windows(std::size_t sites) : sites_(sites) {
    if (sites < 2) throw std::invalid_argument("scan: need at least two locations");
  }
  std::size_t sites() const { return sites_; }
  const std::set<Window>& members() const { return unique_; }

  void add(Window indices) {
    std::sort(indices.begin(), indices.end());
    if (indices.empty() || indices.size() >= sites_ || indices.back() >= sites_ ||
        std::adjacent_find(indices.begin(), indices.end()) != indices.end())
      throw std::invalid_argument("scan: expected a proper subset without repeats");
    unique_.insert(std::move(indices));
  }

  static Windows discs(std::span<const Point> points, std::span<const double> radii) {
    Windows result(points.size());
    const auto sorted = scales(radii);
    for (auto p : points)
      if (!std::isfinite(p.x) || !std::isfinite(p.y)) throw std::invalid_argument("scan: nonfinite coordinate");
    std::vector<double> distances(points.size());
    for (auto center : points) {
      for (std::size_t j = 0; j < points.size(); ++j) {
        const double d = std::hypot(points[j].x - center.x, points[j].y - center.y);
        if (!std::isfinite(d)) throw std::overflow_error("scan: distance overflow");
        distances[j] = d;
      }
      result.nested(distances, sorted);
    }
    return result;
  }

  // Directed outward reach within a travel budget. Reverse the arcs before
  // calling to ask which origins can reach each destination.
  static Windows service_areas(const morphe::combinatorics::WeightedAdjacency& graph, std::span<const double> budgets) {
    Windows result(graph.size());
    const auto sorted = scales(budgets);
    for (const auto& row : graph)
      for (auto a : row)
        if (a.to >= graph.size() || a.weight < 0 || !std::isfinite(a.weight))
          throw std::invalid_argument("scan: invalid network edge");
    for (std::size_t i = 0; i < graph.size(); ++i)
      result.nested(morphe::combinatorics::dijkstra(graph, i, sorted.back()).distance, sorted);
    return result;
  }

private:
  std::size_t sites_;
  std::set<Window> unique_;
  static std::vector<double> scales(std::span<const double> values) {
    if (values.empty()) throw std::invalid_argument("scan: supply at least one distance");
    for (double d : values)
      if (d < 0 || !std::isfinite(d)) throw std::invalid_argument("scan: invalid distance");
    std::vector<double> sorted(values.begin(), values.end());
    std::sort(sorted.begin(), sorted.end());
    sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
    return sorted;
  }
  void nested(const std::vector<double>& distances, const std::vector<double>& sorted) {
    std::vector<std::pair<double, std::size_t>> order;
    for (std::size_t j = 0; j < sites_; ++j)
      if (distances[j] <= sorted.back()) order.emplace_back(distances[j], j);
    std::sort(order.begin(), order.end());
    Window current;
    for (double budget : sorted) {
      auto before = current.size();
      while (current.size() < order.size() && order[current.size()].first <= budget)
        current.push_back(order[current.size()].second);
      if (current.size() > before && current.size() < sites_) add(current);
    }
  }
};
} // namespace geography::scan

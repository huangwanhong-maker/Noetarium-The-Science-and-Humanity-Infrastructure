// Minimum stage connecting each cell to any source. No momentum,
// infiltration, water balance or finite propagation time is implied.
#pragma once

#include "surface.hpp"

#include <functional>
#include <iterator>
#include <queue>

namespace geography::terrain {

class Connection {
  Surface surface_;
  Field level_;
  std::vector<Cell> parent_, source_, order_;

public:
  // A generalization of Priority-Flood to undirected barriers. With
  // raised sills, finalizing a cell when first seen can miss a lower pass.
  Connection(Surface surface, const std::vector<Cell>& seeds)
      : surface_(std::move(surface)), level_(size(), infinity), parent_(size(), none), source_(size(), none) {
    using Item = std::pair<double, Cell>;
    std::priority_queue<Item, std::vector<Item>, std::greater<>> queue;
    for (Cell i : seeds) {
      if (i >= size() || !surface_.active(i) || source_[i] != none)
        throw std::invalid_argument("terrain: invalid or duplicate source");
      source_[i] = i;
      level_[i] = surface_.height(i);
      queue.emplace(level_[i], i);
    }
    while (!queue.empty()) {
      const auto [height, i] = queue.top();
      queue.pop();
      if (height > level_[i]) continue;
      order_.push_back(i);
      surface_.neighbours(i, [&](Step step) {
        const Cell j = step.cell;
        const double candidate = std::max(height, step.pass);
        if (candidate < level_[j]) {
          level_[j] = candidate;
          parent_[j] = i;
          source_[j] = source_[i];
          queue.emplace(candidate, j);
        }
      });
    }
  }

  const Surface& surface() const { return surface_; }
  Cell size() const { return surface_.size(); }
  double level(Cell i) const { return level_.at(i); }
  Cell source(Cell i) const { return source_.at(i); }
  Cell parent(Cell i) const { return parent_.at(i); }
  const auto& order() const { return order_; } // reached cells, parent before child
  bool reached(Cell i) const { return source(i) != none; }
  bool connected(Cell i, double stage) const {
    detail::require_finite(stage);
    return level(i) <= stage;
  }
  double depth(Cell i, double stage) const {
    return connected(i, stage) ? detail::finite(stage - surface_.height(i)) : 0.;
  }
  std::vector<Cell> path(Cell i) const {
    std::vector<Cell> result;
    if (reached(i))
      for (Cell j = i; j != none; j = parent_[j])
        result.push_back(j);
    return result;
  }
  // Volume occupied if every depression is raised to its first spill.
  // An active cell without a path prevents a finite total.
  double fill_volume(std::span<const double> area) const {
    detail::field(area, size(), true);
    double total = 0;
    for (Cell i = 0; i < size(); ++i)
      if (surface_.active(i)) {
        if (!reached(i)) throw std::domain_error("terrain: enclosed component without a source");
        total += area[i] * (level(i) - surface_.height(i));
      }
    return detail::finite(total);
  }
};

struct Extent {
  Cell cells = 0;
  double area = 0, volume = 0;
};

struct Stage {
  double level;
  Extent extent;
};

// Store only distinct activation levels. Previously connected cells
// acquire area * delta(stage) additional volume. Newly joined basins
// may already contain positive depth at first connection.
class Curve {
  std::vector<Stage> knots_;

  static Extent advance(Stage knot, double level) {
    Extent e = knot.extent;
    if (e.area > 0) e.volume = detail::finite(e.volume + e.area * (level - knot.level));
    return e;
  }
  template <class Activation>
  void build(const Surface& surface, std::span<const double> area, const std::vector<Cell>& order, Activation activation) {
    detail::field(area, surface.size(), true);
    for (Cell i : order) {
      const double h = activation(i);
      if (knots_.empty() || knots_.back().level != h) {
        Extent e = knots_.empty() ? Extent{} : advance(knots_.back(), h);
        knots_.push_back({h, e});
      }
      Extent& e = knots_.back().extent;
      ++e.cells;
      e.area = detail::finite(e.area + area[i]);
      e.volume = detail::finite(e.volume + area[i] * (h - surface.height(i)));
    }
  }

public:
  Curve(const Connection& connection, std::span<const double> area) {
    build(connection.surface(), area, connection.order(), [&](Cell i) { return connection.level(i); });
  }
  // Elevation-only comparator, independent of sources, gates and paths.
  Curve(const Surface& surface, std::span<const double> area) {
    std::vector<Cell> order;
    for (Cell i = 0; i < surface.size(); ++i)
      if (surface.active(i)) order.push_back(i);
    std::sort(order.begin(), order.end(),
              [&](Cell i, Cell j) { return std::pair{surface.height(i), i} < std::pair{surface.height(j), j}; });
    build(surface, area, order, [&](Cell i) { return surface.height(i); });
  }
  const std::vector<Stage>& knots() const { return knots_; }
  Extent at(double stage) const {
    detail::require_finite(stage);
    auto it = std::upper_bound(knots_.begin(), knots_.end(), stage, [](double h, const Stage& x) { return h < x.level; });
    return it == knots_.begin() ? Extent{} : advance(*std::prev(it), stage);
  }
  // The infimum stage where connected volume reaches a positive target.
  // A spill can cause a discontinuous jump beyond that target.
  double stage_for_volume(double target) const {
    if (!(target > 0 && std::isfinite(target))) throw std::invalid_argument("terrain: invalid target volume");
    auto it = std::lower_bound(knots_.begin(), knots_.end(), target,
                               [](const Stage& x, double v) { return x.extent.volume < v; });
    if (it == knots_.begin()) {
      if (knots_.empty()) throw std::domain_error("terrain: empty curve");
      return it->level;
    }
    const auto& prev = *std::prev(it);
    if (!prev.extent.area) {
      if (it == knots_.end()) throw std::domain_error("terrain: no positive area");
      return it->level;
    }
    const double linear = prev.level + (target - prev.extent.volume) / prev.extent.area;
    return detail::finite(it == knots_.end() ? linear : std::min(linear, it->level));
  }
};

struct Range {
  Mask certain, possible;
  Field min_depth, max_depth;
};

// The upper terrain must raise or close every link and cell relative
// to the lower terrain. Closed links may become passable only toward
// the lower endpoint. Fixed mask, layout and sources throughout.
inline Range bounds(Surface low, Surface high, const std::vector<Cell>& seeds, double min_stage, double max_stage) {
  const auto& a = low.layout();
  const auto& b = high.layout();
  if (a.rows != b.rows || a.columns != b.columns || a.dx != b.dx || a.dy != b.dy || a.neighbourhood != b.neighbourhood ||
      low.mask() != high.mask() || !(min_stage <= max_stage && std::isfinite(min_stage) && std::isfinite(max_stage)))
    throw std::invalid_argument("terrain: incompatible bounds");
  const Cell n = low.size();
  for (Cell i = 0; i < n; ++i)
    if (low.active(i)) {
      if (low.height(i) > high.height(i)) throw std::invalid_argument("terrain: reversed height interval");
      high.neighbours(i, [&](Step step) {
        auto other = low.step(i, step.direction);
        if (!other || other->pass > step.pass) throw std::invalid_argument("terrain: reversed crossing bounds");
      });
    }
  Connection easiest(std::move(low), seeds), hardest(std::move(high), seeds);
  Range out{Mask(n), Mask(n), Field(n), Field(n)};
  for (Cell i = 0; i < n; ++i) {
    out.certain[i] = hardest.connected(i, min_stage);
    out.possible[i] = easiest.connected(i, max_stage);
    out.min_depth[i] = hardest.depth(i, min_stage);
    out.max_depth[i] = easiest.depth(i, max_stage);
  }
  return out;
}

} // namespace geography::terrain

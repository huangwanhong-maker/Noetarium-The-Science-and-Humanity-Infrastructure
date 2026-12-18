// Spatial routing on a conditioned DEM. For algorithms, conventions,
// units and limitations see terrain/routing.md.
#pragma once

#include "connection.hpp"
#include <array>
#include <tuple>

namespace geography::terrain {

enum class Method { steepest, angular, multiple };
enum class Plateau { single, split };
struct Rule {
  Method method = Method::steepest;
  double exponent = 1.1; // only used for multiple downslope receivers
  Plateau plateau = Plateau::single;
};

struct Arc {
  Cell to;
  double fraction, distance, slope;
};

class Routing {
  Rule rule_;
  std::vector<std::vector<Arc>> arcs_;
  std::vector<Cell> order_, rank_;
  Field level_;

  // Find the fewest equal-level crossings to a lower neighbour or
  // outlet. Cell centres on depressions keep their exact spill level.
  void flat_ranks(const Connection& map) {
    std::vector<Cell> queue;
    for (Cell i = 0; i < size(); ++i) {
      if (!map.surface().active(i)) continue;
      if (!map.reached(i)) throw std::invalid_argument("terrain: component without a drainage outlet");
      level_[i] = map.level(i);
      bool exit = map.source(i) == i;
      map.surface().neighbours(i, [&](Step e) {
        if (e.pass <= level_[i] && map.level(e.cell) < level_[i]) exit = true;
      });
      if (exit) {
        rank_[i] = 0;
        queue.push_back(i);
      }
    }
    for (Cell head = 0; head < queue.size(); ++head) {
      Cell i = queue[head];
      map.surface().neighbours(i, [&](Step e) {
        Cell j = e.cell;
        if (e.pass <= level_[i] && level_[j] == level_[i] && rank_[j] == none) {
          rank_[j] = rank_[i] + 1;
          queue.push_back(j);
        }
      });
    }
    if (queue.size() != order_.size()) throw std::logic_error("terrain: incomplete flat routing");
  }

  void flat(const Surface& surface, Cell i) {
    auto& arcs = arcs_[i];
    surface.neighbours(i, [&](Step e) {
      if (e.pass <= level_[i] && level_[e.cell] == level_[i] && rank_[e.cell] + 1 == rank_[i])
        arcs.push_back({e.cell, 1, e.distance, 0});
    });
    if (arcs.empty()) throw std::logic_error("terrain: flat without a path");
    if (rule_.plateau == Plateau::single) {
      auto best = std::min_element(arcs.begin(), arcs.end(), [](Arc a, Arc b) { return a.distance < b.distance; });
      arcs.front() = *best;
      arcs.erase(arcs.begin() + 1, arcs.end());
    } else {
      for (auto& arc : arcs)
        arc.fraction = 1. / arcs.size();
    }
  }

  // D-infinity on rectangular cells. Compare the unconstrained descent
  // vector on each triangular facet to the two bounding rays. All ray
  // candidates were already compared as individual links.
  void angular(const Surface& surface, Cell i, const std::array<std::optional<Arc>, 8>& lower, Arc best) {
    auto& arcs = arcs_[i];
    double max_slope = best.slope;
    arcs.push_back(best);
    for (std::size_t k = 0; k < 8; k += 2)
      if (lower[k]) {
        auto cardinal = *lower[k];
        const double across = k % 4 == 0 ? surface.layout().dy : surface.layout().dx;
        const double width = std::atan2(across, cardinal.distance);
        for (auto diagonal : {(k + 7) % 8, (k + 1) % 8})
          if (lower[diagonal]) {
            auto corner = *lower[diagonal];
            const double drop = level_[cardinal.to] - level_[corner.to];
            if (!(drop > 0)) continue;
            const double along = cardinal.slope, transverse = detail::finite(drop / across);
            const double theta = std::atan2(transverse, along);
            if (!(theta > 0 && theta < width)) continue;
            const double steepness = detail::finite(std::hypot(along, transverse));
            if (steepness <= max_slope) continue;
            max_slope = steepness;
            corner.fraction = theta / width;
            cardinal.fraction = 1 - corner.fraction;
            arcs = {cardinal, corner};
          }
      }
  }

  void descending(const Surface& surface, Cell i) {
    std::array<std::optional<Arc>, 8> lower{};
    std::optional<Arc> best;
    surface.neighbours(i, [&](Step e) {
      if (e.pass > level_[i] || level_[e.cell] >= level_[i]) return;
      const double slope = detail::finite((level_[i] - level_[e.cell]) / e.distance);
      if (!(slope > 0)) throw std::domain_error("terrain: positive slope underflow");
      lower[e.direction] = Arc{e.cell, 1., e.distance, slope};
      if (!best || slope > best->slope) best = lower[e.direction];
    });
    if (!best) throw std::logic_error("terrain: expected a lower cell");
    auto& arcs = arcs_[i];
    if (rule_.method == Method::steepest)
      arcs.push_back(*best);
    else if (rule_.method == Method::angular)
      angular(surface, i, lower, *best);
    else {
      double total = 0;
      for (auto arc : lower)
        if (arc) {
          arc->fraction = std::pow(arc->slope / best->slope, rule_.exponent);
          if (!(arc->fraction > 0)) throw std::domain_error("terrain: flow weight underflow");
          total += arc->fraction;
          arcs.push_back(*arc);
        }
      for (auto& arc : arcs)
        arc.fraction /= total;
    }
    for (auto arc : arcs)
      if (!(arc.fraction > 0)) throw std::domain_error("terrain: unresolved flow fraction");
  }

public:
  explicit Routing(const Connection& map, Rule rule = {})
      : rule_(rule), arcs_(map.size()), order_(map.order()), rank_(map.size(), none), level_(map.size(), infinity) {
    if ((rule.method != Method::steepest && rule.method != Method::angular && rule.method != Method::multiple) ||
        !(rule.exponent > 0 && std::isfinite(rule.exponent)) ||
        (rule.plateau != Plateau::single && rule.plateau != Plateau::split))
      throw std::invalid_argument("terrain: invalid flow rule");
    if (rule.method == Method::angular && map.surface().stride() != 1)
      throw std::invalid_argument("terrain: angular routing requires eight neighbours");
    flat_ranks(map);
    for (Cell i : order_)
      if (map.source(i) != i) {
        if (rank_[i])
          flat(map.surface(), i);
        else
          descending(map.surface(), i);
      }
    std::sort(order_.begin(), order_.end(),
              [&](Cell i, Cell j) { return std::tie(level_[i], rank_[i], i) > std::tie(level_[j], rank_[j], j); });
  }
  Cell size() const { return arcs_.size(); }
  const Rule& rule() const { return rule_; }
  bool active(Cell i) const { return rank_.at(i) != none; }
  bool outlet(Cell i) const { return active(i) && arcs_[i].empty(); }
  double level(Cell i) const { return level_.at(i); }
  Cell flat_rank(Cell i) const { return rank_.at(i); }
  const auto& arcs(Cell i) const { return arcs_.at(i); }
  const auto& order() const { return order_; } // all active cells, upstream first
};

} // namespace geography::terrain

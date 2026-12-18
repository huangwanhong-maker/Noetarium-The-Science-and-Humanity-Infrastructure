// Conservative overlay of extensive and intensive rasters with an optional
// polygonal reporting region. The sparse plan can be reused across layers.
#pragma once
#include <geography/overlay/grid.hpp>

namespace geography::overlay {
struct Overlap {
  std::size_t source, target;
  Exact area;
};

struct CountCell : Support {
  Exact count;
};

struct Counts {
  std::vector<CountCell> cells;
  Exact valid_input, mapped, outside_zone, outside_target, unsupported;
};

struct Exposure {
  Exact requested_area, unknown_population_area;
  Exact known_population, assessed_population, unknown_hazard_population, exposed_population;
  // Extreme counts under arbitrary within-source-cell placement of the
  // reported totals and arbitrary labels on missing hazard support.
  Exact placement_lower, placement_upper;
  std::optional<double> population_weighted_mean;
};

struct Transitions {
  static constexpr int unmapped = -1; // An existing cell with no class.
  static constexpr int exterior = -2; // Outside that grid's footprint.
  std::map<std::pair<int, int>, Exact> area;
  Exact requested_area, common_footprint, paired_valid_area;
};

class Plan {
public:
  Plan(Grid source, Grid target) : Plan(std::move(source), std::move(target), nullptr) {}
  Plan(Grid source, Grid target, const Region& zone) : Plan(std::move(source), std::move(target), &zone) {}

  const Grid& source() const { return source_; }
  const Grid& target() const { return target_; }
  const std::vector<Overlap>& entries() const { return entries_; }
  // Selected areas include any part outside the *other* grid.
  Exact source_support(std::size_t i) const {
    if (i >= source_.size()) throw std::out_of_range("overlay: source index");
    return src_.empty() ? source_.cell_area() : src_[i];
  }
  Exact target_support(std::size_t i) const {
    if (i >= target_.size()) throw std::out_of_range("overlay: target index");
    return dst_.empty() ? target_.cell_area() : dst_[i];
  }

  std::vector<Statistics> intensive(Layer field) const {
    detail::validate(field, source_.size());
    std::vector<detail::Moments> moments(target_.size());
    for (const auto& e : entries_)
      moments[e.target].add(e.area, field, e.source);
    std::vector<Statistics> result;
    result.reserve(moments.size());
    for (std::size_t i = 0; i < moments.size(); ++i)
      result.push_back(moments[i].finish(target_support(i)));
    return result;
  }

  // The table partitions the supplied zone or, by default, the union of
  // both grid footprints. Areas use squared world-coordinate units.
  Transitions transitions(std::span<const int> before, std::span<const int> after) const {
    const auto check = [](std::span<const int> classes, std::size_t n) {
      if (classes.size() != n ||
          std::any_of(classes.begin(), classes.end(), [](int c) { return c < Transitions::unmapped; }))
        throw std::invalid_argument("overlay: invalid class layer");
    };
    check(before, source_.size());
    check(after, target_.size());
    constexpr int outside = Transitions::exterior;
    Transitions out;
    // Unmatched areas are just marginal areas minus common areas. Work
    // by class to avoid storing a second pair of dense cell arrays.
    std::map<int, Exact> first, second;
    for (std::size_t i = 0; i < before.size(); ++i)
      first[before[i]] += source_support(i);
    for (std::size_t i = 0; i < after.size(); ++i)
      second[after[i]] += target_support(i);
    for (const auto& e : entries_) {
      const int a = before[e.source], b = after[e.target];
      first[a] -= e.area;
      second[b] -= e.area;
      out.area[{a, b}] += e.area;
      out.common_footprint += e.area;
      if (a >= 0 && b >= 0) out.paired_valid_area += e.area;
    }
    Exact either = out.common_footprint;
    for (const auto& [c, a] : first) {
      if (!a.is_zero()) out.area[{c, outside}] = a;
      either += a;
    }
    for (const auto& [c, a] : second) {
      if (!a.is_zero()) out.area[{outside, c}] = a;
      either += a;
    }
    out.requested_area = src_.empty() ? either : requested_;
    if (out.requested_area > either) out.area[{outside, outside}] = out.requested_area - either;
    return out;
  }

  // Optional nonnegative suitability per unit target area redistributes
  // only the source count already within the selected overlap. If all
  // recipients carry zero weight, report that mass as unsupported.
  Counts counts(Layer population, std::span<const double> suitability = {}) const {
    detail::validate(population, source_.size(), true);
    if (!suitability.empty()) detail::validate({suitability}, target_.size(), true);
    const auto weight = [&](const Overlap& e) {
      return suitability.empty() ? e.area : e.area * detail::coordinate(suitability[e.target]);
    };

    Counts result;
    result.cells.resize(target_.size());
    for (std::size_t j = 0; j < target_.size(); ++j)
      result.cells[j].selected_area = target_support(j);

    for (std::size_t i = 0, k = 0; i < source_.size(); ++i) {
      const std::size_t start = k;
      Exact covered, weighted;
      while (k < entries_.size() && entries_[k].source == i) {
        const auto& e = entries_[k++];
        auto& out = result.cells[e.target];
        out.covered_area += e.area;
        if (!population.present(i)) continue;
        out.valid_area += e.area;
        covered += e.area;
        weighted += weight(e);
      }
      if (!population.present(i)) continue;
      const auto count = detail::coordinate(population.values[i]);
      const auto density = count / source_.cell_area();
      const auto selected = source_support(i);
      result.valid_input += count;
      result.outside_zone += count - density * selected;
      result.outside_target += density * (selected - covered);
      const auto included = density * covered;
      if (weighted.is_zero()) {
        result.unsupported += included;
        continue;
      }
      result.mapped += included;
      const auto rate = included / weighted;
      for (std::size_t m = start; m < k; ++m) {
        const auto& e = entries_[m];
        result.cells[e.target].count += rate * weight(e);
      }
    }
    return result;
  }

  // Population is extensive on source cells, hazard intensive on target
  // cells. The observation model is constant density per population cell.
  Exposure exposure(Layer population, Layer hazard, double threshold) const {
    detail::validate(population, source_.size(), true);
    detail::validate(hazard, target_.size());
    if (!std::isfinite(threshold)) throw std::invalid_argument("overlay: nonfinite threshold");
    Exposure result;
    result.requested_area = requested_;
    result.unknown_population_area = requested_;
    Exact total_hazard;
    for (std::size_t i = 0, k = 0; i < source_.size(); ++i) {
      Exact assessed, exposed, integral;
      while (k < entries_.size() && entries_[k].source == i) {
        const auto& e = entries_[k++];
        if (!population.present(i) || !hazard.present(e.target)) continue;
        const double h = hazard.values[e.target];
        assessed += e.area;
        integral += e.area * detail::coordinate(h);
        if (h >= threshold) exposed += e.area;
      }
      if (!population.present(i)) continue;
      const auto selected = source_support(i);
      result.unknown_population_area -= selected;
      const auto count = detail::coordinate(population.values[i]);
      const auto density = count / source_.cell_area();
      result.known_population += density * selected;
      result.assessed_population += density * assessed;
      result.exposed_population += density * exposed;
      total_hazard += density * integral;
      if (exposed == source_.cell_area()) result.placement_lower += count;
      if (!exposed.is_zero() || assessed < selected) result.placement_upper += count;
    }
    result.unknown_hazard_population = result.known_population - result.assessed_population;
    if (!result.assessed_population.is_zero())
      result.population_weighted_mean = detail::real(total_hazard / result.assessed_population);
    return result;
  }

private:
  Grid source_, target_;
  std::vector<Exact> src_, dst_;
  std::vector<Overlap> entries_;
  Exact requested_;

  static std::vector<Exact> selected(const Grid& grid, const Region& zone) {
    std::vector<Exact> a(grid.size());
    for (const auto& c : grid.coverage(zone))
      a[c.cell] = c.area;
    return a;
  }

  Plan(Grid source, Grid target, const Region* zone) : source_(std::move(source)), target_(std::move(target)) {
    detail::same_frame(source_.frame(), target_.frame());
    if (zone) {
      src_ = selected(source_, *zone);
      dst_ = selected(target_, *zone);
      requested_ = zone->area();
    } else
      requested_ = source_.cell_area() * detail::coordinate(source_.size());

    for (std::size_t i = 0; i < source_.size(); ++i) {
      const Exact selected_area = source_support(i);
      if (selected_area.is_zero()) continue;
      // Express this CCW parallelogram in target pixel coordinates.
      Ring s = source_.cell(i);
      for (auto& p : s)
        p = target_.pixel(p);
      if (target_.determinant_.sign() < 0) std::reverse(s.begin(), s.end());
      const detail::Box b(s);
      const auto xs = detail::indices(b.xmin, b.xmax, target_.columns());
      const auto ys = detail::indices(b.ymin, b.ymax, target_.rows());
      const bool aligned = (s[0].x == s[1].x && s[1].y == s[2].y) || (s[0].y == s[1].y && s[1].x == s[2].x);
      for (std::size_t r = ys.first; r < ys.end; ++r) {
        for (std::size_t c = xs.first; c < xs.end; ++c) {
          const auto j = r * target_.columns() + c;
          const auto available = target_support(j);
          if (available.is_zero()) continue;
          const auto x = detail::coordinate(c), y = detail::coordinate(r);
          // A partial mask on both sides requires the true triple
          // intersection. Multiplying two marginal fractions loses it.
          const bool mask = zone && selected_area != source_.cell_area() && available != target_.cell_area();
          Ring fragment;
          Exact area;
          if (aligned) {
            const auto x0 = std::max(x, b.xmin), y0 = std::max(y, b.ymin);
            const auto x1 = std::min(x + 1, b.xmax), y1 = std::min(y + 1, b.ymax);
            area = (x1 - x0) * (y1 - y0) * target_.cell_area();
            if (mask) fragment = detail::rectangle(x0, y0, x1, y1);
          } else {
            fragment = detail::clip(s, detail::rectangle(x, y, x + 1, y + 1));
            area = detail::signed_area(fragment) * target_.cell_area();
            if (area.is_zero()) continue;
          }
          if (mask) area = zone->inside(target_.world(std::move(fragment)));
          if (area < 0 || area > selected_area || area > available)
            throw std::logic_error("overlay: cell intersection outside supports");
          if (!area.is_zero()) entries_.push_back({i, j, std::move(area)});
        }
      }
    }
  }
};
} // namespace geography::overlay

// Live stocks of tagged stems on a permanent plot. All components use the two
// observed inventories. A missing tag alone does not establish a cause of loss.
#pragma once

#include <ecology/forest/inventory.hpp>

#include <cmath>
#include <cstddef>
#include <map>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>

namespace ecology::forest {

enum class Event { unclassified, died, removed, below_limit, ingrowth, planted };

struct TaggedTree {
  std::string tag;
  Tree tree;
  Event event = Event::unclassified; // Only label tags observed at one end.
};

struct PlotStock {
  double stems = 0, basal_m2 = 0;
  double aboveground_kg = 0, root_kg = 0, carbon_kg = 0; // dry mass and associated C

  PlotStock scaled(double f) const { return {stems * f, basal_m2 * f, aboveground_kg * f, root_kg * f, carbon_kg * f}; }

  PlotStock& operator+=(PlotStock b) {
    stems += b.stems;
    basal_m2 += b.basal_m2;
    aboveground_kg += b.aboveground_kg;
    root_kg += b.root_kg;
    carbon_kg += b.carbon_kg;
    return *this;
  }

  friend PlotStock operator-(PlotStock a, PlotStock b) {
    a += b.scaled(-1);
    return a;
  }
};

struct Remeasurement {
  double area_ha = 0, years = 0;
  PlotStock opening, closing;                           // plot totals
  PlotStock survivor_growth;                            // signed difference of matched stems
  PlotStock ingrowth, planted, other_entries;           // closing values
  PlotStock deaths, removals, below_limit, other_exits; // positive opening values
  PlotStock change_per_ha_year;
  std::size_t matched = 0, decreasing_dbh = 0;
  std::size_t fallback = 0, outside_range = 0, without_root_model = 0; // records, both visits
  double mean_dbh_increment_cm_year = NAN;                             // matched stems only
  double death_fraction_min = NAN, death_fraction_max = NAN;           // bounds among opening stems
};

namespace repeat_detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}

inline void finite(const PlotStock& v) {
  require(std::isfinite(v.stems) && std::isfinite(v.basal_m2) && std::isfinite(v.aboveground_kg) &&
              std::isfinite(v.root_kg) && std::isfinite(v.carbon_kg),
          "remeasure: invalid stock, check diameter, growth units and equations");
}

struct Record {
  const TaggedTree& t;
  std::size_t group;
  PlotStock value;
};

inline auto census(std::span<const TaggedTree> visit, const Scheme& scheme, double minimum_dbh_cm, PlotStock& total,
                   Remeasurement& result) {
  std::map<std::string, Record> index;
  for (const auto& t : visit) {
    const auto d = t.tree.dbh;
    require(!t.tag.empty() && std::isfinite(d) && d > 0 && d >= minimum_dbh_cm,
            "remeasure: a tag and eligible positive DBH required");
    const auto group = assign(scheme, t.tree.taxon).group;
    require(group < scheme.groups.size(), "remeasure: invalid allometry group");
    const auto& g = scheme.groups[group];
    require(g.d_min >= 0 && g.d_min <= g.d_max && g.d_max > 0, "remeasure: invalid allometry range");
    const auto e = estimate(scheme, t.tree.taxon, d);
    require(e.aboveground > 0 && e.roots >= 0,
            "remeasure: aboveground model and nonnegative roots required for every stem");
    const PlotStock value{1, std::numbers::pi * (d / 200) * (d / 200), e.aboveground, e.roots, e.carbon};
    finite(value);
    require(index.emplace(t.tag, Record{t, group, value}).second, "remeasure: repeated stem tag on one visit");
    total += value;
    result.fallback += e.assignment.match == Match::fallback;
    result.outside_range += e.outside_range;
    result.without_root_model += !g.roots;
  }
  finite(total);
  return index;
}

inline bool conflicts(const std::string& a, const std::string& b) { return !a.empty() && !b.empty() && a != b; }
} // namespace repeat_detail

// Both visits are complete enumerations of the same fixed-area plot and use the
// same inclusion rule. Provide only live stems meeting the declared DBH limit.
inline Remeasurement remeasure(std::span<const TaggedTree> first, std::span<const TaggedTree> last, const Scheme& scheme,
                               double area_ha, double years, double minimum_dbh_cm) {
  using namespace repeat_detail;
  require(area_ha > 0 && std::isfinite(area_ha) && years > 0 && std::isfinite(years) && minimum_dbh_cm >= 0 &&
              std::isfinite(minimum_dbh_cm),
          "remeasure: invalid plot area, duration or stem limit");
  require(scheme.carbon_fraction >= 0 && scheme.carbon_fraction <= 1 && scheme.open_grown > 0 &&
              std::isfinite(scheme.open_grown),
          "remeasure: invalid carbon fraction or biomass multiplier");
  Remeasurement r;
  r.area_ha = area_ha;
  r.years = years;
  const auto a = census(first, scheme, minimum_dbh_cm, r.opening, r);
  const auto b = census(last, scheme, minimum_dbh_cm, r.closing, r);
  double dbh_change = 0;
  for (const auto& [id, initial] : a) {
    const auto it = b.find(id);
    if (it != b.end()) {
      const auto& current = it->second;
      require(initial.t.event == Event::unclassified && current.t.event == Event::unclassified,
              "remeasure: labelled entry or exit found at both visits");
      const auto& x = initial.t.tree.taxon;
      const auto& y = current.t.tree.taxon;
      require(initial.group == current.group && !conflicts(x.species, y.species) && !conflicts(x.genus, y.genus) &&
                  !conflicts(x.family, y.family),
              "remeasure: reconcile taxon and allometry group before pairing");
      const double delta = current.t.tree.dbh - initial.t.tree.dbh;
      dbh_change += delta;
      ++r.matched;
      r.decreasing_dbh += delta < 0;
      r.survivor_growth += current.value - initial.value;
    } else {
      switch (initial.t.event) {
      case Event::died:
        r.deaths += initial.value;
        break;
      case Event::removed:
        r.removals += initial.value;
        break;
      case Event::below_limit:
        r.below_limit += initial.value;
        break;
      case Event::unclassified:
        r.other_exits += initial.value;
        break;
      default:
        throw std::invalid_argument("remeasure: invalid exit classification");
      }
    }
  }
  for (const auto& [id, current] : b)
    if (!a.contains(id)) {
      switch (current.t.event) {
      case Event::ingrowth:
        r.ingrowth += current.value;
        break;
      case Event::planted:
        r.planted += current.value;
        break;
      case Event::unclassified:
        r.other_entries += current.value;
        break;
      default:
        throw std::invalid_argument("remeasure: invalid entry classification");
      }
    }
  r.change_per_ha_year = (r.closing - r.opening).scaled(1 / area_ha / years);
  finite(r.change_per_ha_year);
  if (r.matched) {
    r.mean_dbh_increment_cm_year = dbh_change / static_cast<double>(r.matched) / years;
    require(std::isfinite(r.mean_dbh_increment_cm_year), "remeasure: invalid annual diameter increment");
  }
  if (r.opening.stems > 0) {
    r.death_fraction_min = r.deaths.stems / r.opening.stems;
    r.death_fraction_max = (r.deaths.stems + r.other_exits.stems) / r.opening.stems;
  }
  return r;
}

} // namespace ecology::forest

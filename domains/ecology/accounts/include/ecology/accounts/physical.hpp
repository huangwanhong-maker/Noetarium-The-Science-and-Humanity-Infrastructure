// Spatial physical ecosystem accounting. See accounts/README.md for the
// relationship to SEEA EA, mapping changes, reference levels and service units.
#pragma once

#include <ecology/ecosystems/services.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ecology::accounts {
using ecosystems::Grid;
using ecosystems::Pools;
inline constexpr int unmapped = -1;
inline constexpr double missing = std::numeric_limits<double>::quiet_NaN();

namespace detail {
inline void validate(const Grid& grid) {
  if (!grid.cols || grid.rows > std::numeric_limits<std::size_t>::max() / grid.cols ||
      !(std::isfinite(grid.cell_ha()) && grid.cell_ha() > 0) ||
      std::any_of(grid.cover.begin(), grid.cover.end(), [](int type) { return type < unmapped; }))
    throw std::invalid_argument("accounts: invalid cells or class codes");
  grid.validate();
}

inline void pair(const Grid& a, const Grid& b, std::span<const double> areas) {
  validate(a);
  validate(b);
  if (a.rows != b.rows || a.cols != b.cols || a.cell != b.cell || (!areas.empty() && areas.size() != a.cover.size()))
    throw std::invalid_argument("accounts: matched grid geometry and support required");
  for (double x : areas)
    if (!(std::isfinite(x) && x >= 0)) throw std::invalid_argument("accounts: invalid area");
}

inline double finite(long double x) {
  if (!std::isfinite(x) || std::abs(x) > std::numeric_limits<double>::max())
    throw std::overflow_error("accounts: amount outside representable range");
  return static_cast<double>(x);
}

inline void add(double& x, double amount) { x = finite(static_cast<long double>(x) + amount); }
} // namespace detail

struct Extent {
  double opening_ha = 0, closing_ha = 0, persistent_ha = 0;
  double expansion_ha = 0, contraction_ha = 0; // transitions between known types
  double newly_mapped_ha = 0, lost_mapping_ha = 0;
};
struct ExtentAccount {
  std::map<int, Extent> by_type;
  std::map<std::pair<int, int>, double> transitions_ha; // includes unmapped
  double total_ha = 0, common_ha = 0, converted_ha = 0;
  double unmapped_opening_ha = 0, unmapped_closing_ha = 0;
};

// Optional effective hectares per cell allow partial coverage at a boundary.
// Both dates use the same spatial support, zero excludes a cell at both dates.
inline ExtentAccount extent(const Grid& a, const Grid& b, std::span<const double> areas = {}) {
  detail::pair(a, b, areas);
  ExtentAccount out;
  // Accumulate cell areas before assigning accounting categories.
  std::map<std::pair<int, int>, long double> matrix;
  for (std::size_t i = 0; i < a.cover.size(); ++i) {
    const double area = areas.empty() ? a.cell_ha() : areas[i];
    if (area > 0) matrix[{a.cover[i], b.cover[i]}] += area;
  }
  for (const auto& [key, x] : matrix) {
    const auto [from, to] = key;
    const double area = detail::finite(x);
    out.transitions_ha[key] = area;
    detail::add(out.total_ha, area);
    if (from == unmapped)
      detail::add(out.unmapped_opening_ha, area);
    else
      detail::add(out.by_type[from].opening_ha, area);
    if (to == unmapped)
      detail::add(out.unmapped_closing_ha, area);
    else
      detail::add(out.by_type[to].closing_ha, area);
    if (from != unmapped && to != unmapped) {
      detail::add(out.common_ha, area);
      if (from == to)
        out.by_type[to].persistent_ha = area;
      else {
        detail::add(out.converted_ha, area);
        detail::add(out.by_type[from].contraction_ha, area);
        detail::add(out.by_type[to].expansion_ha, area);
      }
    } else if (to != unmapped)
      out.by_type[to].newly_mapped_ha = area;
    else if (from != unmapped)
      out.by_type[from].lost_mapping_ha = area;
  }
  return out;
}

struct Reference {
  // A decreasing reference (good < poor) supports pressures such as turbidity.
  double poor, good;
  double normalize(double x) const {
    if (!(std::isfinite(poor) && std::isfinite(good) && good != poor && std::isfinite(x)))
      throw std::invalid_argument("accounts: invalid observation or reference levels");
    if (good > poor) {
      if (x <= poor) return 0;
      if (x >= good) return 1;
    } else {
      if (x >= poor) return 0;
      if (x <= good) return 1;
    }
    const long double value = (static_cast<long double>(x) - poor) / (static_cast<long double>(good) - poor);
    return detail::finite(value);
  }
};
struct Indicator {
  std::string name, unit;
  std::map<int, Reference> references;
  std::vector<double> opening, closing; // NaN on a mapped cell means unmeasured
  double weight = 1;
};
struct Statistic {
  double support_ha = 0;
  double mean = missing;     // normalized to [0,1]
  double raw_mean = missing; // in indicator units, NaN for the composite
};
struct ConditionRow {
  Statistic opening, closing, paired_opening, paired_closing;
  double change = missing; // paired closing minus paired opening, normalized
};
struct ConditionAccount {
  std::map<std::string, std::map<int, ConditionRow>> indicators;
  std::map<std::string, std::string> units;
  std::map<int, ConditionRow> composite;
};

namespace detail {
struct Average {
  long double area = 0, sum = 0, raw = 0;
  void add(double ha, double fraction, double value) {
    area += ha;
    sum += static_cast<long double>(ha) * fraction;
    raw += static_cast<long double>(ha) * value;
  }
  Statistic summary(bool composite) const {
    if (area == 0) return {};
    return {finite(area), finite(sum / area), composite ? missing : finite(raw / area)};
  }
};

struct Series {
  Average opening, closing, first, last;
  ConditionRow summary(bool composite) const {
    ConditionRow result{opening.summary(composite), closing.summary(composite), first.summary(composite),
                        last.summary(composite)};
    if (first.area > 0) result.change = result.paired_closing.mean - result.paired_opening.mean;
    return result;
  }
};

struct Reading {
  double raw = missing, fraction = missing;
  bool seen() const { return std::isfinite(fraction); }
};

inline Reading read(const Indicator& indicator, int type, double x) {
  if (type == unmapped || std::isnan(x)) return {};
  auto ref = indicator.references.find(type);
  if (ref == indicator.references.end()) throw std::invalid_argument("accounts: missing reference levels for mapped type");
  return {x, ref->second.normalize(x)};
}

inline void update(std::map<int, Series>& rows, double area, int from, int to, Reading a, Reading b) {
  if (from != unmapped) {
    auto& row = rows[from];
    if (a.seen()) row.opening.add(area, a.fraction, a.raw);
    if (from == to && a.seen() && b.seen()) {
      row.first.add(area, a.fraction, a.raw);
      row.last.add(area, b.fraction, b.raw);
    }
  }
  if (to != unmapped) {
    auto& row = rows[to];
    if (b.seen()) row.closing.add(area, b.fraction, b.raw);
  }
}
} // namespace detail

// The composite uses complete cases at a date. Paired change requires all
// indicators at both dates and the same ecosystem type in both grids.
inline ConditionAccount condition(const Grid& a, const Grid& b, std::span<const Indicator> indicators,
                                  std::span<const double> areas = {}) {
  detail::pair(a, b, areas);
  if (indicators.empty()) throw std::invalid_argument("accounts: no condition indicators");
  ConditionAccount out;
  long double weight = 0;
  const auto n = a.cover.size();
  for (const auto& indicator : indicators) {
    if (indicator.name.empty() || indicator.unit.empty() || !out.units.emplace(indicator.name, indicator.unit).second ||
        indicator.opening.size() != n || indicator.closing.size() != n ||
        !(std::isfinite(indicator.weight) && indicator.weight > 0))
      throw std::invalid_argument("accounts: invalid indicator metadata, length or weight");
    for (const auto& [type, ref] : indicator.references) {
      if (type < 0) throw std::invalid_argument("accounts: invalid reference type");
      ref.normalize(ref.good);
    }
    weight += indicator.weight;
  }
  if (!std::isfinite(weight)) throw std::overflow_error("accounts: overflowing total weight");
  std::vector<std::map<int, detail::Series>> series(indicators.size() + 1);
  for (std::size_t i = 0; i < n; ++i) {
    const double ha = areas.empty() ? a.cell_ha() : areas[i];
    if (ha == 0) continue;
    const int from = a.cover[i], to = b.cover[i];
    long double first = 0, last = 0;
    bool all_a = true, all_b = true;
    for (std::size_t k = 0; k < indicators.size(); ++k) {
      const auto& v = indicators[k];
      const auto x = detail::read(v, from, v.opening[i]), y = detail::read(v, to, v.closing[i]);
      detail::update(series[k], ha, from, to, x, y);
      if (x.seen())
        first += v.weight * x.fraction;
      else
        all_a = false;
      if (y.seen())
        last += v.weight * y.fraction;
      else
        all_b = false;
    }
    detail::update(series.back(), ha, from, to, {0, all_a ? detail::finite(first / weight) : missing},
                   {0, all_b ? detail::finite(last / weight) : missing});
  }
  for (std::size_t k = 0; k < indicators.size(); ++k) {
    auto& rows = out.indicators[indicators[k].name];
    for (const auto& [type, row] : series[k])
      rows[type] = row.summary(false);
  }
  for (const auto& [type, row] : series.back())
    out.composite[type] = row.summary(true);
  return out;
}

struct Service {
  std::string name, unit, period;
};
struct Delivery {
  std::size_t cell;
  std::string user;
  double amount;
};
struct FlowAccount {
  Service service;
  std::map<int, double> by_type;         // realized supply
  std::map<std::string, double> by_user; // realized use
  std::map<std::pair<int, std::string>, double> transfers;
  std::vector<double> by_cell;
  double available = 0, used = 0, unallocated = 0;
  std::size_t unknown_cells = 0;
};

// Each row is a distinct cell-user transfer for a single period and service.
// The cell ceiling is an extensive physical amount, not a rate per hectare.
// Amounts on unmapped or unknown cells cannot be allocated.
inline FlowAccount supply_and_use(const Grid& grid, const Service& service, std::span<const double> available,
                                  std::span<const Delivery> deliveries) {
  detail::validate(grid);
  if (service.name.empty() || service.unit.empty() || service.period.empty() || available.size() != grid.cover.size())
    throw std::invalid_argument("accounts: physical service, unit, period and per-cell ceilings required");
  FlowAccount result;
  result.service = service;
  result.by_cell.assign(available.size(), 0);
  std::vector<long double> allocated(available.size());
  std::set<std::pair<std::size_t, std::string>> seen;
  std::map<std::pair<int, std::string>, long double> flows;
  for (const auto& d : deliveries) {
    if (d.cell >= available.size() || d.user.empty() || !(d.amount >= 0 && std::isfinite(d.amount)) ||
        grid.cover[d.cell] == unmapped || !std::isfinite(available[d.cell]) || !seen.emplace(d.cell, d.user).second)
      throw std::invalid_argument("accounts: invalid, repeated or unsupported delivery");
    allocated[d.cell] += d.amount;
    flows[{grid.cover[d.cell], d.user}] += d.amount;
  }
  long double total = 0, used = 0, residual = 0;
  for (std::size_t i = 0; i < available.size(); ++i) {
    const auto cap = available[i];
    if (std::isnan(cap)) {
      if (grid.cover[i] != unmapped) ++result.unknown_cells;
      result.by_cell[i] = missing;
      continue;
    }
    if (!(std::isfinite(cap) && cap >= 0) || (grid.cover[i] == unmapped && cap > 0))
      throw std::invalid_argument("accounts: invalid or unmapped service ceiling");
    if (grid.cover[i] == unmapped) {
      result.by_cell[i] = missing;
      continue;
    }
    const long double slack = static_cast<long double>(cap) - allocated[i];
    if (slack < -8 * std::numeric_limits<double>::epsilon() * cap)
      throw std::invalid_argument("accounts: delivery exceeds available service in a cell");
    total += cap;
    used += allocated[i];
    residual += std::max(0.L, slack);
    result.by_cell[i] = detail::finite(allocated[i]);
  }
  for (const auto& [key, amount] : flows) {
    result.transfers[key] = detail::finite(amount);
    detail::add(result.by_type[key.first], result.transfers[key]);
    detail::add(result.by_user[key.second], result.transfers[key]);
  }
  result.available = detail::finite(total);
  result.used = detail::finite(used);
  result.unallocated = detail::finite(residual);
  return result;
}

// Four-pool stock balance on the same footprint. Missing coefficients
// leave unknown stock, never a default zero. Stock changes in Mg C.
struct CarbonBalance {
  double opening = 0, closing = 0, common_ha = 0;
  double persistent_change = 0, conversion_change = 0;
  double entering_support = 0, leaving_support = 0;
  double unknown_opening_ha = 0, unknown_closing_ha = 0;
};

inline CarbonBalance carbon_balance(const Grid& a, const Grid& b, const std::map<int, Pools>& first,
                                    const std::map<int, Pools>& last, std::span<const double> areas = {}) {
  detail::pair(a, b, areas);
  CarbonBalance out;
  auto stock = [](const auto& pools, int type, double ha) {
    const auto it = pools.find(type);
    if (type == unmapped || it == pools.end()) return missing;
    const auto& p = it->second;
    if (!(p.above >= 0 && p.below >= 0 && p.soil >= 0 && p.dead >= 0))
      throw std::invalid_argument("accounts: invalid carbon pools");
    return detail::finite(static_cast<long double>(ha) * p.total());
  };
  for (std::size_t i = 0; i < a.cover.size(); ++i) {
    const double ha = areas.empty() ? a.cell_ha() : areas[i];
    if (ha == 0) continue;
    const auto x = stock(first, a.cover[i], ha), y = stock(last, b.cover[i], ha);
    if (std::isnan(x))
      detail::add(out.unknown_opening_ha, ha);
    else
      detail::add(out.opening, x);
    if (std::isnan(y))
      detail::add(out.unknown_closing_ha, ha);
    else
      detail::add(out.closing, y);
    if (!std::isnan(x) && !std::isnan(y)) {
      detail::add(out.common_ha, ha);
      detail::add(a.cover[i] == b.cover[i] ? out.persistent_change : out.conversion_change, y - x);
    } else if (!std::isnan(y))
      detail::add(out.entering_support, y);
    else if (!std::isnan(x))
      detail::add(out.leaving_support, x);
  }
  return out;
}
} // namespace ecology::accounts

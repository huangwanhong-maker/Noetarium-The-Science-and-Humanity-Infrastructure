#pragma once

#include "observations.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <span>
#include <stdexcept>

namespace urban::thermal {

struct Segment {
  Field field;
  double start_c = missing, end_c = missing;
};

inline Segment segment(Reading start, Reading end) {
  if (start.field != end.field) throw std::invalid_argument("different thermal fields across an interval");
  return {start.field, start.celsius, end.celsius};
}

enum class Period { day, night };

struct Interval {
  std::uint64_t place;
  Instant start, end;
  Period period;    // Split intervals at light transitions before calling.
  double occupants; // Constant over the interval, may be a fractional expected count.
  Segment baseline;
  std::optional<Segment> design = std::nullopt;
};

struct Heat {
  double hours = 0, celsius_hours = 0, above_hours = 0, degree_hours = 0;
  double mean_c() const { return hours ? celsius_hours / hours : missing; }
};

struct Service {
  // All quantities below refer exclusively to paired observations.
  double hours = 0, cooler_hours = 0;
  double cooling_degree_hours = 0, warming_degree_hours = 0; // All temperatures.
  double avoided_degree_hours = 0, added_degree_hours = 0;   // Changes in excess above the base.
  double mean_cooling_c() const { return hours ? (cooling_degree_hours - warming_degree_hours) / hours : missing; }
};

struct WeightedHours {
  double requested = 0;
  Heat baseline, design;
  Service paired;
  double paired_coverage() const { return requested ? paired.hours / requested : missing; }
};

struct Totals {
  WeightedHours place, people; // Place-hours and person-hours respectively.
};

struct PeriodTotals {
  Totals all, day, night;
};

struct Ledger {
  Reading base;
  PeriodTotals city;
  std::map<std::uint64_t, PeriodTotals> by_place;
  std::size_t long_intervals = 0;
};

namespace detail {
struct Integral {
  double duration = 0, positive = 0;
};

// ∫1(f>0) and ∫max(f,0) on the unit interval for a linear segment.
inline Integral integrate_positive(double a, double b) {
  if (a <= 0 && b <= 0) return {};
  if (a >= 0 && b >= 0) return {1, a / 2 + b / 2};
  const double peak = std::max(a, b);
  const double fraction = peak / std::abs(a - b);
  return {fraction, fraction * peak / 2};
}

inline bool available(const Segment& line, Field field) {
  if (line.field != field) throw std::invalid_argument("mixed thermal fields");
  check_celsius(line.start_c);
  check_celsius(line.end_c);
  return std::isfinite(line.start_c) && std::isfinite(line.end_c);
}

inline Heat integral(const Segment& line, double base) {
  const auto e = integrate_positive(line.start_c - base, line.end_c - base);
  return {1, line.start_c / 2 + line.end_c / 2, e.duration, e.positive};
}

// Avoided excess = max(a,0) - max(min(a,b),0). The lower envelope changes
// slope only where a and b cross, including when both are below the base.
inline Service paired(const Segment& a, const Segment& b, double base) {
  const double d0 = a.start_c - b.start_c, d1 = a.end_c - b.end_c;
  const auto cooling = integrate_positive(d0, d1), warming = integrate_positive(-d0, -d1);
  const double low0 = std::min(a.start_c, b.start_c) - base, low1 = std::min(a.end_c, b.end_c) - base;
  double common;
  if ((d0 < 0 && d1 > 0) || (d0 > 0 && d1 < 0)) {
    const double t = d0 / (d0 - d1);
    const double mid = std::lerp(a.start_c, a.end_c, t) - base;
    common = t * integrate_positive(low0, mid).positive + (1 - t) * integrate_positive(mid, low1).positive;
  } else
    common = integrate_positive(low0, low1).positive;
  const double avoided = std::max(0., integral(a, base).degree_hours - common);
  const double added = std::max(0., integral(b, base).degree_hours - common);
  return {1, cooling.duration, cooling.positive, warming.positive, avoided, added};
}

inline void accumulate(WeightedHours& out, const WeightedHours& unit, double scale) {
  auto add = [scale](double& value, double increment) {
    value += scale * increment;
    if (!std::isfinite(value)) throw std::overflow_error("thermal integration overflow");
  };
  auto combine = [&](Heat& x, const Heat& y) {
    add(x.hours, y.hours);
    add(x.celsius_hours, y.celsius_hours);
    add(x.above_hours, y.above_hours);
    add(x.degree_hours, y.degree_hours);
  };
  add(out.requested, unit.requested);
  combine(out.baseline, unit.baseline);
  combine(out.design, unit.design);
  auto& x = out.paired;
  const auto& y = unit.paired;
  add(x.hours, y.hours);
  add(x.cooler_hours, y.cooler_hours);
  add(x.cooling_degree_hours, y.cooling_degree_hours);
  add(x.warming_degree_hours, y.warming_degree_hours);
  add(x.avoided_degree_hours, y.avoided_degree_hours);
  add(x.added_degree_hours, y.added_degree_hours);
}
} // namespace detail

// Windows can be interleaved across places. Within one place give a contiguous
// partition in UTC, including explicit missing intervals to preserve support.
inline Ledger integrate(std::span<const Interval> windows, Reading base, Seconds max_interval = std::chrono::hours{3}) {
  detail::check_field(base.field);
  detail::check_celsius(base.celsius);
  if (windows.empty() || std::isnan(base.celsius) || max_interval <= Seconds{0})
    throw std::invalid_argument("invalid thermal integration controls");
  Ledger report{base, {}, {}};
  std::map<std::uint64_t, Instant> next;
  for (const auto& w : windows) {
    detail::check_date(w.start);
    detail::check_date(w.end);
    if (w.start >= w.end || (w.period != Period::day && w.period != Period::night) ||
        !(std::isfinite(w.occupants) && w.occupants >= 0) || (next.contains(w.place) && next.at(w.place) != w.start))
      throw std::invalid_argument("invalid interval or noncontiguous place history");
    next[w.place] = w.end;
    const bool baseline = detail::available(w.baseline, base.field);
    const bool design = w.design && detail::available(*w.design, base.field);
    WeightedHours unit;
    unit.requested = 1;
    if (w.end - w.start > max_interval)
      ++report.long_intervals;
    else {
      if (baseline) unit.baseline = detail::integral(w.baseline, base.celsius);
      if (design) unit.design = detail::integral(*w.design, base.celsius);
      if (baseline && design) unit.paired = detail::paired(w.baseline, *w.design, base.celsius);
    }
    const double hours = std::chrono::duration<double, std::ratio<3600>>(w.end - w.start).count();
    auto update = [&](PeriodTotals& totals) {
      auto add = [&](Totals& dest) {
        detail::accumulate(dest.place, unit, hours);
        detail::accumulate(dest.people, unit, hours * w.occupants);
      };
      add(totals.all);
      add(w.period == Period::day ? totals.day : totals.night);
    };
    update(report.city);
    update(report.by_place[w.place]);
  }
  return report;
}
} // namespace urban::thermal

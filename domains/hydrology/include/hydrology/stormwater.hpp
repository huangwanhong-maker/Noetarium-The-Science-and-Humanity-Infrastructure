// Event-scale urban drainage. See stormwater.md for model assumptions and units.
// Surface water depths in mm, clock in hours, rates at the outlet in m³/s and g/s.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace hydrology::stormwater {

struct Soil {
  double conductivity_mm_h = 0; // zero seals the surface
  double suction_mm = 0;        // positive magnitude at the wetting front
  double moisture_deficit = 0;  // volumetric, saturated minus initial
};

struct Surface {
  double area_m2;
  Soil soil{};
  double depression_mm = 0;
  double lag_h = 0;
  double initial_g_m2 = 0;    // mobile stock at event start
  double washoff_per_mm = 0;  // first-order loss per mm of generated runoff
  double routed_fraction = 0; // remainder goes directly to the common drain
  std::size_t control = 0;
};

struct Control {
  double area_m2; // separate footprint, exposed to rain
  Soil soil{};
  double depth_mm = 0; // total water-equivalent storage depth
  double drain_offset_mm = 0;
  double drain_time_h = 1; // e-folding time above offset at full opening
  double drain_limit_m3_s = std::numeric_limits<double>::infinity();
  double removal_per_h = 0; // first-order treatment of the mixed stock
};

struct District {
  std::vector<Surface> surfaces;
  std::vector<Control> controls;
  double travel_h = 0; // common linear reservoir, zero passes through
  double capacity_m3_s = std::numeric_limits<double>::infinity();
};

struct Rain {
  double duration_h;
  double intensity_mm_h;
  double gate = 1; // common prescribed drain opening, [0,1]
};

struct Infiltration {
  double infiltrated_mm; // increment over the block
  double remaining_mm;   // pond and excess before depression storage
};

struct Step {
  double end_h, intensity_mm_h;
  double outlet_m3_s, excess_m3_s; // mean arrival rate and amount above capacity per second
  double spill_m3_s, drain_m3_s;   // before common routing
  double control_m3, outlet_g_s;   // end storage and mean exported mass rate
};

struct Overload {
  double start_h, end_h, peak_excess_m3_s, excess_m3;
};

struct Event {
  std::vector<Step> series;
  std::vector<Overload> overloads;
  double area_m2 = 0, rain_m3 = 0, infiltrated_m3 = 0, stored_m3 = 0;
  double spill_m3 = 0, drain_m3 = 0, outlet_m3 = 0, peak_m3_s = 0, excess_m3 = 0;
  double initial_g = 0, surface_g = 0, stored_g = 0, infiltrated_g = 0, removed_g = 0, outlet_g = 0;
  double water_error_m3 = 0, mass_error_g = 0; // signed closure residuals
};

namespace detail {
inline bool nonnegative(double x) { return x >= 0 && std::isfinite(x); }
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline bool fraction(double x) { return x >= 0 && x <= 1; }

inline void validate(Soil s) {
  if (!nonnegative(s.conductivity_mm_h) || !nonnegative(s.suction_mm) || !fraction(s.moisture_deficit))
    throw std::invalid_argument("stormwater: invalid conductivity, suction or deficit");
}

inline void validate(Rain r) {
  if (!positive(r.duration_h) || !nonnegative(r.intensity_mm_h) || !fraction(r.gate))
    throw std::invalid_argument("stormwater: invalid duration, intensity or drain opening");
}

inline double area(const District& site) {
  if (!nonnegative(site.travel_h) || !(site.capacity_m3_s >= 0))
    throw std::invalid_argument("stormwater: invalid travel time or capacity");
  double sum = 0;
  for (const auto& s : site.surfaces) {
    validate(s.soil);
    if (!positive(s.area_m2) || !nonnegative(s.depression_mm) || !nonnegative(s.lag_h) || !nonnegative(s.initial_g_m2) ||
        !nonnegative(s.washoff_per_mm) || !fraction(s.routed_fraction) ||
        (s.routed_fraction > 0 && s.control >= site.controls.size()))
      throw std::invalid_argument("stormwater: invalid surface or receiving control");
    sum += s.area_m2;
  }
  for (const auto& c : site.controls) {
    validate(c.soil);
    if (!positive(c.area_m2) || !nonnegative(c.depth_mm) || !nonnegative(c.drain_offset_mm) ||
        c.drain_offset_mm > c.depth_mm || !positive(c.drain_time_h) || !(c.drain_limit_m3_s >= 0) ||
        !nonnegative(c.removal_per_h))
      throw std::invalid_argument("stormwater: invalid control storage or outlet");
    sum += c.area_m2;
  }
  if (!positive(sum)) throw std::invalid_argument("stormwater: invalid district area");
  return sum;
}

// K times the time to advance from cumulative infiltration f to f+d
// under ponding, with capillary depth a. Keep the leading quadratic term
// when the wetting front is shallow and subtraction would lose it.
inline double travel(double f, double d, double a) {
  if (a == 0) return d;
  const double u = d / (f + a);
  if (u > .01) return d - a * std::log1p(u);
  double remainder = 1. / 10;
  for (int n = 9; n >= 2; --n)
    remainder = 1. / n - u * remainder;
  return u * (f + a * u * remainder);
}

// Monotone implicit Green-Ampt update, limited by available water.
inline double ponded(double f, double a, double kt, double supply) {
  if (a == 0 || supply <= kt) return std::min(kt, supply);
  if (travel(f, supply, a) <= kt) return supply;
  // Upper bound follows by integrating F/(F+a) >= F/(d+a) from zero
  // to d. When f>0 the initial capacity provides another upper bound.
  double lo = kt, hi = std::min(supply, 2 * kt + std::sqrt(2 * kt * a));
  if (f > 0) hi = std::min(hi, kt * (1 + a / f));
  for (int iter = 0; iter < 64; ++iter) {
    const double mid = lo + (hi - lo) * .5;
    if (mid == lo || mid == hi) break;
    if (travel(f, mid, a) < kt)
      lo = mid;
    else
      hi = mid;
  }
  return lo + (hi - lo) * .5;
}
} // namespace detail

// Time until rainfall begins to pond on a surface with no initial water.
inline double ponding_time_h(Soil soil, double cumulative_mm, double intensity_mm_h) {
  detail::validate(soil);
  if (!detail::nonnegative(cumulative_mm) || !detail::nonnegative(intensity_mm_h))
    throw std::invalid_argument("stormwater: invalid infiltration state or intensity");
  const double k = soil.conductivity_mm_h, a = soil.suction_mm * soil.moisture_deficit;
  if (intensity_mm_h <= k) return std::numeric_limits<double>::infinity();
  const double fp = a * k / (intensity_mm_h - k);
  return std::max(0., fp - cumulative_mm) / intensity_mm_h;
}

// Constant supply over an interval. A prior pond can empty and rainfall can
// start a second pond in the same interval. No between-storm soil recovery.
inline Infiltration green_ampt(Soil soil, double cumulative_mm, double pond_mm, double intensity_mm_h, double duration_h) {
  detail::validate(soil);
  if (!detail::nonnegative(cumulative_mm) || !detail::nonnegative(pond_mm) || !detail::nonnegative(intensity_mm_h) ||
      !detail::positive(duration_h))
    throw std::invalid_argument("stormwater: invalid infiltration interval or state");
  const double k = soil.conductivity_mm_h, a = soil.suction_mm * soil.moisture_deficit;
  const double supply = pond_mm + intensity_mm_h * duration_h;
  if (!std::isfinite(supply)) throw std::overflow_error("stormwater: unrepresentable depth");
  if (k == 0 || supply == 0) return {0, supply};
  if (pond_mm == 0 && intensity_mm_h <= k) return {supply, 0};

  double before = 0, time = duration_h;
  if (intensity_mm_h > k) {
    const double to_threshold = a * k / (intensity_mm_h - k) - cumulative_mm;
    // The minimum pond on the fully ponded trajectory occurs at Fp,
    // where the infiltration capacity equals the supply rate. If supply
    // cannot sustain it to Fp, the front reaches Fp by supply alone.
    if (to_threshold > pond_mm) {
      const double rain_time = (to_threshold - pond_mm) / intensity_mm_h;
      if (pond_mm == 0 || rain_time > detail::travel(cumulative_mm, to_threshold, a) / k) {
        if (rain_time >= duration_h) {
          if (pond_mm == 0) return {supply, 0};
          // The interval might end before the initial pond has emptied.
          const double d = detail::ponded(cumulative_mm, a, k * duration_h, supply);
          return {d, supply - d};
        }
        before = to_threshold;
        time -= rain_time;
      }
    }
  }
  const double d = detail::ponded(cumulative_mm + before, a, k * time, std::max(0., supply - before));
  const double infiltrated = std::min(supply, before + d);
  return {infiltrated, supply - infiltrated};
}

namespace detail {
struct Parcel {
  double water = 0, mass = 0;
  void add(Parcel p) {
    water += p.water;
    mass += p.mass;
  }
  Parcel scaled(double factor) const { return {factor * water, factor * mass}; }
};

struct Patch {
  double cumulative_mm = 0, pond_mm = 0, stock_g = 0;
  Parcel lag;
};

struct Pool {
  double cumulative_mm = 0;
  Parcel stored;
};

// Analytical response of a linear reservoir to constant water and mass
// input rates. The discharged fractions differ for old and new material.
inline Parcel route(Parcel& state, Parcel input, double dt, double lag) {
  if (lag == 0) return input;
  const double x = dt / lag, old_release = -std::expm1(-x);
  const double new_release = x < 1e-4 ? x * (.5 - x * (1. / 6 - x * (1. / 24 - x / 120))) : 1 - old_release / x;
  Parcel flow = state.scaled(old_release);
  flow.add(input.scaled(new_release));
  state = state.scaled(std::exp(-x));
  state.add(input.scaled(x < 1e-4 ? 1 - new_release : old_release / x));
  return flow;
}

// Recession of storage above the outlet. A constant capacity-limited
// release can cross into exponential recession within the same step.
inline double drain(double live, const Control& c, double gate, double dt) {
  if (live == 0 || gate == 0 || c.drain_limit_m3_s == 0) return 0;
  const double max_rate = 3600 * c.drain_limit_m3_s;
  const double threshold = max_rate * c.drain_time_h;
  const double high = std::max(0., live - threshold);
  const double open_h = dt * gate;
  if (open_h <= high / max_rate) return open_h * max_rate;
  const double low_h = open_h - high / max_rate;
  return high + (live - high) * (-std::expm1(-low_h / c.drain_time_h));
}

inline Parcel advance(const Surface& s, Patch& p, double intensity, double dt, Event& e) {
  const auto f = green_ampt(s.soil, p.cumulative_mm, p.pond_mm, intensity, dt);
  p.cumulative_mm += f.infiltrated_mm;
  e.infiltrated_m3 += f.infiltrated_mm * s.area_m2 / 1000;
  p.pond_mm = std::min(s.depression_mm, f.remaining_mm);
  const double excess = f.remaining_mm - p.pond_mm;
  const double washed = p.stock_g * (-std::expm1(-s.washoff_per_mm * excess));
  p.stock_g -= washed;
  return route(p.lag, {excess * s.area_m2 / 1000, washed}, dt, s.lag_h);
}

inline Parcel advance(const Control& c, Pool& p, Parcel runon, Rain r, Step& point, Event& e) {
  const double volume_mm = c.area_m2 / 1000;
  const double dt = r.duration_h;
  const auto f =
      green_ampt(c.soil, p.cumulative_mm, p.stored.water / volume_mm, r.intensity_mm_h + runon.water / volume_mm / dt, dt);
  p.cumulative_mm += f.infiltrated_mm;
  const double received = p.stored.water + runon.water + r.intensity_mm_h * dt * volume_mm;
  const double infiltrated = std::min(received, f.infiltrated_mm * volume_mm);
  const double available = f.remaining_mm * volume_mm;
  const double full = c.depth_mm * volume_mm;
  const double live = std::max(0., std::min(available, full) - c.drain_offset_mm * volume_mm);
  const double released = std::min(live, drain(live, c, r.gate, dt));
  const double stored = std::min(available - released, full);
  const double spill = available - released - stored;
  const double mass = p.stored.mass + runon.mass;
  const double removed = mass * (-std::expm1(-c.removal_per_h * dt));
  // Direct rainfall carries zero pollutant. Remaining mass leaves each
  // pathway in the same proportion as the water in this mixed volume.
  const double mixed = infiltrated + available;
  const double mobile = mass - removed;
  const double to_soil = mixed == 0 ? 0 : mobile * (infiltrated / mixed);
  p.stored = {stored, mixed == 0 ? 0 : mobile * (stored / mixed)};
  e.infiltrated_m3 += infiltrated;
  e.infiltrated_g += to_soil;
  e.removed_g += removed;
  e.spill_m3 += spill;
  e.drain_m3 += released;
  point.drain_m3_s += released / (3600 * dt);
  point.spill_m3_s += spill / (3600 * dt);
  point.control_m3 += stored;
  return {spill + released, mixed == 0 ? 0 : mobile * ((spill + released) / mixed)};
}
} // namespace detail

// All reservoirs begin empty. Append explicit dry blocks to include recession.
// Each forcing block is partitioned into equal substeps at most max_step_h.
inline Event run(const District& district, std::span<const Rain> storm, double max_step_h = 1. / 120) {
  if (storm.empty() || !detail::positive(max_step_h))
    throw std::invalid_argument("stormwater: empty storm or invalid step");
  Event e;
  e.area_m2 = detail::area(district);
  std::vector<detail::Patch> patches(district.surfaces.size());
  std::vector<detail::Pool> pools(district.controls.size());
  std::vector<detail::Parcel> runon(pools.size());
  detail::Parcel network;
  for (std::size_t i = 0; i < patches.size(); ++i) {
    const auto& s = district.surfaces[i];
    patches[i].stock_g = s.initial_g_m2 * s.area_m2;
    e.initial_g += patches[i].stock_g;
  }
  double start = 0;
  for (auto block : storm) {
    detail::validate(block);
    const double steps = std::max(1., std::ceil(block.duration_h / max_step_h));
    if (steps >= static_cast<double>(e.series.max_size() - e.series.size()))
      throw std::length_error("stormwater: too many requested substeps");
    const auto n = static_cast<std::size_t>(steps);
    const double dt = block.duration_h / steps;
    e.rain_m3 += block.intensity_mm_h * block.duration_h * e.area_m2 / 1000;
    for (std::size_t j = 0; j < n; ++j) {
      Step point{};
      point.end_h = start + (j + 1 == n ? block.duration_h : (j + 1) * dt);
      point.intensity_mm_h = block.intensity_mm_h;
      const double left = e.series.empty() ? 0 : e.series.back().end_h;
      if (!(point.end_h > left && std::isfinite(point.end_h)))
        throw std::overflow_error("stormwater: duration or timestep outside clock resolution");
      std::fill(runon.begin(), runon.end(), detail::Parcel{});
      detail::Parcel drain_in;
      for (std::size_t i = 0; i < patches.size(); ++i) {
        const auto& s = district.surfaces[i];
        const auto flow = detail::advance(s, patches[i], block.intensity_mm_h, dt, e);
        if (s.routed_fraction > 0) runon[s.control].add(flow.scaled(s.routed_fraction));
        drain_in.add(flow.scaled(1 - s.routed_fraction));
      }
      for (std::size_t i = 0; i < pools.size(); ++i)
        drain_in.add(
            detail::advance(district.controls[i], pools[i], runon[i], {dt, block.intensity_mm_h, block.gate}, point, e));
      const auto out = detail::route(network, drain_in, dt, district.travel_h);
      point.outlet_m3_s = out.water / (3600 * dt);
      point.outlet_g_s = out.mass / (3600 * dt);
      point.excess_m3_s = std::max(0., point.outlet_m3_s - district.capacity_m3_s);
      if (!detail::nonnegative(point.outlet_m3_s) || !detail::nonnegative(point.outlet_g_s))
        throw std::overflow_error("stormwater: nonfinite outlet");
      e.peak_m3_s = std::max(e.peak_m3_s, point.outlet_m3_s);
      e.outlet_m3 += out.water;
      e.outlet_g += out.mass;
      if (point.excess_m3_s > 0) {
        if (e.series.empty() || e.series.back().excess_m3_s == 0) e.overloads.push_back({left, left, 0, 0});
        auto& episode = e.overloads.back();
        episode.end_h = point.end_h;
        episode.peak_excess_m3_s = std::max(episode.peak_excess_m3_s, point.excess_m3_s);
        const double excess = point.excess_m3_s * (3600 * dt);
        episode.excess_m3 += excess;
        e.excess_m3 += excess;
      }
      e.series.push_back(point);
    }
    start += block.duration_h;
  }

  e.stored_m3 = network.water;
  e.stored_g = network.mass;
  for (std::size_t i = 0; i < patches.size(); ++i) {
    const auto& p = patches[i];
    e.stored_m3 += p.lag.water + p.pond_mm * district.surfaces[i].area_m2 / 1000;
    e.stored_g += p.lag.mass;
    e.surface_g += p.stock_g;
  }
  for (const auto& p : pools) {
    e.stored_m3 += p.stored.water;
    e.stored_g += p.stored.mass;
  }
  e.water_error_m3 = e.rain_m3 - e.infiltrated_m3 - e.outlet_m3 - e.stored_m3;
  e.mass_error_g = e.initial_g - e.surface_g - e.stored_g - e.infiltrated_g - e.removed_g - e.outlet_g;
  if (!std::isfinite(e.water_error_m3) || !std::isfinite(e.mass_error_g))
    throw std::overflow_error("stormwater: unrepresentable balance");
  return e;
}

// Largest mean intensity over any window of the specified duration.
// Rain outside the record is zero. A maximum of the piecewise linear
// moving integral has at least one window edge at a block boundary.
inline double max_mean_intensity(std::span<const Rain> storm, double duration_h) {
  if (storm.empty() || !detail::positive(duration_h))
    throw std::invalid_argument("stormwater: missing storm or invalid averaging duration");
  std::vector<double> time{0}, depth{0};
  double max_rate = 0, wet_duration = 0;
  for (auto r : storm) {
    detail::validate(r);
    if (r.intensity_mm_h > max_rate) {
      max_rate = r.intensity_mm_h;
      wet_duration = r.duration_h;
    }
    time.push_back(time.back() + r.duration_h);
    depth.push_back(depth.back() + r.intensity_mm_h * r.duration_h);
    if (!std::isfinite(depth.back()) || !std::isfinite(time.back()) || time.back() <= time[time.size() - 2])
      throw std::overflow_error("stormwater: unrepresentable rainfall record");
  }
  if (duration_h <= wet_duration) return max_rate;
  const auto cumulative = [&](double t) {
    if (t <= 0) return 0.;
    if (t >= time.back()) return depth.back();
    const auto i = static_cast<std::size_t>(std::upper_bound(time.begin(), time.end(), t) - time.begin() - 1);
    return depth[i] + (t - time[i]) * storm[i].intensity_mm_h;
  };
  double peak = 0;
  for (std::size_t i = 0; i < time.size(); ++i)
    peak = std::max({peak, cumulative(time[i] + duration_h) - depth[i], depth[i] - cumulative(time[i] - duration_h)});
  return std::min(max_rate, peak / duration_h);
}

// Rational-method reference under the same hyetograph. Its inputs are
// declared assumptions, independent of Green-Ampt or the storage design.
inline double rational_peak_m3_s(std::span<const Rain> storm, double area_m2, double runoff_coefficient,
                                 double concentration_time_h) {
  if (!detail::positive(area_m2) || !detail::fraction(runoff_coefficient))
    throw std::invalid_argument("stormwater: invalid area or runoff coefficient");
  return area_m2 * runoff_coefficient * max_mean_intensity(storm, concentration_time_h) / 3.6e6;
}

// M(V) curve. Interpolate mass linearly within a reporting step.
// No defined mass share exists when no pollutant has left the district.
inline std::optional<double> mass_share(const Event& e, double volume_fraction) {
  if (!detail::fraction(volume_fraction)) throw std::invalid_argument("stormwater: expected a volume fraction");
  if (!(e.outlet_m3 > 0 && e.outlet_g > 0)) return std::nullopt;
  if (volume_fraction == 0 || volume_fraction == 1) return volume_fraction;
  double left = 0, water = volume_fraction * e.outlet_m3, mass = 0;
  for (const auto& point : e.series) {
    const double dt = 3600 * (point.end_h - left);
    left = point.end_h;
    if (point.outlet_m3_s <= 0) continue;
    const double used = std::min(dt, water / point.outlet_m3_s);
    mass += point.outlet_g_s * used;
    water -= point.outlet_m3_s * used;
    if (water <= 0) break;
  }
  return std::clamp(mass / e.outlet_g, 0., 1.);
}

struct Scenario {
  District baseline, alternative;
  std::vector<Rain> storm;
};
struct Range {
  double lower = std::numeric_limits<double>::infinity();
  double upper = -std::numeric_limits<double>::infinity();
  void include(double value) {
    lower = std::min(lower, value);
    upper = std::max(upper, value);
  }
};

struct Avoided {
  Range peak_m3_s, excess_m3, outlet_m3, outlet_g;
};

// Pair first, then bound the avoided quantity across supplied scenarios.
// A negative value means a larger response under the alternative.
inline Avoided compare(std::span<const Scenario> scenarios, double max_step_h = 1. / 120) {
  if (scenarios.empty()) throw std::invalid_argument("stormwater: empty comparison");
  Avoided out;
  for (const auto& s : scenarios) {
    const auto a = run(s.baseline, s.storm, max_step_h);
    const auto b = run(s.alternative, s.storm, max_step_h);
    if (std::abs(a.area_m2 - b.area_m2) > 1e-10 * std::max(a.area_m2, b.area_m2))
      throw std::invalid_argument("stormwater: paired footprints must agree");
    out.peak_m3_s.include(a.peak_m3_s - b.peak_m3_s);
    out.excess_m3.include(a.excess_m3 - b.excess_m3);
    out.outlet_m3.include(a.outlet_m3 - b.outlet_m3);
    out.outlet_g.include(a.outlet_g - b.outlet_g);
  }
  return out;
}
} // namespace hydrology::stormwater

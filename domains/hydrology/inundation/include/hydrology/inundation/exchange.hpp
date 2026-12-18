// Storage and bidirectional inlet exchange. See ../../../README.md for units.
#pragma once

#include <physis/continuum/shallow_water_2d.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace hydrology::inundation {
namespace sheet = physis::continuum::sheet;
using sheet::Amount;
using sheet::Exchange;
using sheet::State;
inline constexpr double unlimited = std::numeric_limits<double>::infinity();

struct Store {
  double invert_m, area_m2;
  double dead_m = 0;        // permanent pool below the outlet
  double time_s = 0;        // residence time above the outlet, zero releases immediately up to capacity
  double capacity_m3_s = 0; // closed by default
};

struct Inlet {
  std::size_t cell, store;
  double rim_m;             // absolute height
  double effective_area_m2; // discharge coefficient times area
  double capacity_m3_s = unlimited;
  double weir = unlimited; // optional Q <= weir * upstream depth above rim ^ (3/2)
  bool check_valve = false;
};

struct Transfer {
  std::vector<Exchange> at_inlet; // in to storage, out to street
  std::vector<Amount> outlet;
};

namespace detail {
inline bool nonnegative(double x) { return x >= 0 && std::isfinite(x); }
inline bool positive(double x) { return x > 0 && std::isfinite(x); }
inline bool valid(Amount a) { return nonnegative(a.water) && nonnegative(a.tracer) && (a.water > 0 || a.tracer == 0); }

inline bool valid(State a) {
  return valid(Amount{a.h, a.tracer}) && std::isfinite(a.qx) && std::isfinite(a.qy) &&
         (a.h > 0 || (a.qx == 0 && a.qy == 0));
}

inline Amount take(Amount& a, double volume) {
  double water = std::clamp(volume, 0., a.water);
  if (water == 0) return {};
  if (water == a.water) return std::exchange(a, Amount{});
  double tracer = a.tracer * (water / a.water);
  a.water -= water;
  a.tracer -= tracer;
  return {water, tracer};
}

// Integral of dV/dt = -min(capacity, live_volume/time) for a mixed store.
inline Amount release(Store s, Amount& a, double dt) {
  double live = std::max(0., a.water - s.dead_m * s.area_m2);
  if (live == 0 || s.capacity_m3_s == 0) return {};
  double volume;
  if (s.time_s == 0)
    volume = std::min(live, dt * s.capacity_m3_s);
  else {
    double threshold = s.capacity_m3_s * s.time_s;
    double linear = std::max(0., live - threshold);
    double first = std::min(linear, dt * s.capacity_m3_s);
    double time = std::max(0., dt - first / s.capacity_m3_s);
    volume = first + (live - first) * (-std::expm1(-time / s.time_s));
    if (first < linear) volume = first;
  }
  return take(a, std::min(live, volume));
}

// Positive root of (V/k)^2 + V/A = drop, k = Cd * aperture * sqrt(2g) * dt.
// Scale by the smaller of the unrestricted flow and equalization volumes.
inline double orifice(double k, double area, double drop) {
  if (k == 0 || drop <= 0) return 0;
  const double free = k * std::sqrt(drop), level = area * drop;
  if (free < level) {
    const double r = free / level;
    return free / (std::hypot(1., .5 * r) + .5 * r);
  }
  const double r = level / free;
  return level / (.5 + std::hypot(.5, r));
}

inline double weir_limit(double upper, double k, double area, double depth) {
  if (upper == 0 || k == unlimited) return upper;
  auto limited = [&](double volume) {
    double head = std::max(0., depth - volume / area);
    return volume > k * head * std::sqrt(head);
  };
  if (!limited(upper)) return upper;
  double lo = 0, hi = upper;
  for (unsigned iter = 0; iter < 56; ++iter) {
    double v = std::midpoint(lo, hi);
    if (limited(v))
      hi = v;
    else
      lo = v;
  }
  return lo;
}

inline Amount withdraw(State& w, double depth, double area) {
  if (depth <= 0 || w.h == 0) return {};
  if (depth >= w.h) {
    Amount all{w.h * area, w.tracer * area};
    w = {};
    return all;
  }
  double remaining = w.h - depth;
  double fraction = remaining / w.h;
  Amount out{area * depth, w.tracer * (depth / w.h) * area};
  w.h = remaining;
  w.qx *= fraction;
  w.qy *= fraction;
  w.tracer *= fraction;
  return out;
}
} // namespace detail

// Each inlet connects one distinct surface cell to a common-head store.
// Different stores share neither inlets nor pipe links.
class Drainage {
  std::size_t cells_;
  double area_, sqrt2g_;
  std::vector<Store> stores_;
  std::vector<Inlet> inlets_;
  std::vector<double> lips_; // rim relative to local surface
  std::vector<std::vector<std::size_t>> groups_;

  // Signed transfer over dt at a trial *final* storage head. In the
  // reverse direction the jet falls freely until the street reaches the lip.
  double volume(std::size_t i, double h, double head, double dt) const {
    const auto& d = inlets_[i];
    if (d.capacity_m3_s == 0 || d.weir == 0 || d.effective_area_m2 == 0) return 0;
    const double street = h - lips_[i], pool = std::max(0., head - d.rim_m);
    const double k = dt * sqrt2g_ * d.effective_area_m2, limit = dt * d.capacity_m3_s;
    if (street > pool) {
      double v = std::min({detail::orifice(k, area_, street - pool), limit, area_ * h});
      return detail::weir_limit(v, d.weir * dt, area_, street);
    }
    if (pool == 0 || d.check_valve || street == pool) return 0;
    double v = std::min(limit, detail::orifice(k, area_, pool - street));
    if (street < 0) v = std::min(v, k * std::sqrt(pool));
    return -std::min(v, d.weir * dt * pool * std::sqrt(pool));
  }

  void exchange(std::size_t j, std::span<State> w, Amount& pool, double dt, Transfer& flows) const {
    const auto& s = stores_[j];
    const auto& links = groups_[j];
    if (links.empty()) return;
    auto head = [&](double v) {
      double y = s.invert_m + v / s.area_m2;
      if (!std::isfinite(y)) throw std::overflow_error("inundation storage head overflow");
      return y;
    };
    auto trial = [&](double v) {
      const double y = head(v);
      double next = pool.water;
      for (auto i : links)
        next += volume(i, w[inlets_[i].cell].h, y, dt);
      if (!std::isfinite(next)) throw std::overflow_error("inundation transfer overflow");
      return next;
    };
    // trial is nonincreasing. Use the lower bracket, so all reverse
    // transfers together are affordable even on a roundoff tie.
    double lo = 0, hi = trial(0);
    if (trial(hi) >= hi)
      lo = hi;
    else {
      for (unsigned iter = 0; iter < 80; ++iter) {
        double mid = std::midpoint(lo, hi);
        if (mid == lo || mid == hi) break;
        if (trial(mid) >= mid)
          lo = mid;
        else
          hi = mid;
      }
    }
    double y = head(lo);
    // First collect all discharges, then return the mixed water. Store
    // incoming and outgoing quantities independently for a reversing inlet.
    for (auto i : links) {
      auto& cell = w[inlets_[i].cell];
      double v = volume(i, cell.h, y, dt);
      if (v > 0) {
        auto incoming = detail::withdraw(cell, v / area_, area_);
        pool += incoming;
        flows.at_inlet[i].in = incoming;
      } else
        flows.at_inlet[i].out.water = -v;
    }
    for (auto i : links) {
      auto& out = flows.at_inlet[i].out;
      if (out.water == 0) continue;
      out = detail::take(pool, out.water);
      auto& cell = w[inlets_[i].cell];
      cell.h += out.water / area_;
      cell.tracer += out.tracer / area_;
      if (!detail::valid(cell)) throw std::overflow_error("inundation return overflow");
    }
  }

public:
  Drainage(const sheet::Basin& basin, std::vector<Store> stores, std::vector<Inlet> inlets)
      : cells_(basin.grid().size()), area_(basin.grid().dx * basin.grid().dy),
        sqrt2g_(std::sqrt(2 * basin.parameters().gravity)), stores_(std::move(stores)), inlets_(std::move(inlets)),
        groups_(stores_.size()) {
    for (const auto& s : stores_)
      if (!std::isfinite(s.invert_m) || !detail::positive(s.area_m2) || !detail::nonnegative(s.dead_m) ||
          !detail::nonnegative(s.time_s) || !(s.capacity_m3_s >= 0) || !std::isfinite(s.area_m2 * s.dead_m))
        throw std::invalid_argument("invalid inundation store");
    std::vector<bool> used(cells_);
    for (std::size_t i = 0; i < inlets_.size(); ++i) {
      const auto& a = inlets_[i];
      if (a.cell >= cells_ || used[a.cell] || !basin.bed()[a.cell].active || a.store >= stores_.size() ||
          !std::isfinite(a.rim_m) || a.rim_m < basin.bed()[a.cell].elevation || a.rim_m < stores_[a.store].invert_m ||
          !detail::nonnegative(a.effective_area_m2) || !(a.capacity_m3_s >= 0) || !(a.weir >= 0))
        throw std::invalid_argument("invalid or repeated inundation inlet");
      used[a.cell] = true;
      groups_[a.store].push_back(i);
      lips_.push_back(a.rim_m - basin.bed()[a.cell].elevation);
      if (!std::isfinite(lips_.back())) throw std::overflow_error("inundation lip overflow");
    }
  }
  std::span<const Inlet> inlets() const { return inlets_; }
  std::span<const Store> stores() const { return stores_; }
  Transfer route(std::span<State> w, std::span<Amount> water, double dt) const {
    if (w.size() != cells_ || water.size() != stores_.size() || !detail::positive(dt))
      throw std::invalid_argument("invalid inundation routing arguments");
    for (const auto& a : inlets_)
      if (!detail::valid(w[a.cell])) throw std::invalid_argument("invalid inlet state");
    for (auto a : water)
      if (!detail::valid(a)) throw std::invalid_argument("invalid inundation stored amounts");
    Transfer flows{std::vector<Exchange>(inlets_.size()), std::vector<Amount>(stores_.size())};
    for (std::size_t j = 0; j < stores_.size(); ++j) {
      exchange(j, w, water[j], dt, flows);
      flows.outlet[j] = detail::release(stores_[j], water[j], dt);
    }
    return flows;
  }
};
} // namespace hydrology::inundation

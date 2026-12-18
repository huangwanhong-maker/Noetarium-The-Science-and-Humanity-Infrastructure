// Rain on a projected grid with finite supply, infiltration, passive
// tracer, shared storage and bidirectional drainage. Time in seconds.
#pragma once

#include <hydrology/inundation/exchange.hpp>
#include <hydrology/stormwater.hpp>
#include <geography/terrain/surface.hpp>

#include <optional>

namespace hydrology::inundation {

struct Ground {
  double manning = 0;
  stormwater::Soil soil{};
};

struct Input {
  double rainfall_mm_h = 0, point_m3_s = 0, concentration_kg_m3 = 0;
};

struct Supply {
  double rate_m3_s = 0, concentration_kg_m3 = 0;
};

struct Interval {
  double seconds;
  std::vector<Input> street = {};       // empty, broadcast or grid length
  std::vector<Supply> underground = {}; // empty or one per storage node
};

struct Conditions {
  std::vector<State> cells;
  std::vector<double> cumulative_mm;
  std::vector<Amount> storage;
};

struct Exposure {
  double max_depth_m = 0, peak_s = 0, above_s = 0, depth_seconds = 0;
  std::optional<double> first_s;
};

struct Record {
  double end_s = 0;
  std::size_t steps = 0;
  Amount rain, point, underground, infiltration;
  Exchange boundary;
  std::vector<Exchange> by_face;
  Transfer drainage;
  Amount remaining;
  std::vector<State> gauges;
  std::vector<Amount> storage;
};

struct Run {
  Conditions final;
  std::vector<Record> series;
  std::vector<Exposure> exposure;
  Amount initial, residual; // initial + supply - losses - final
  std::size_t steps = 0;
};

struct Options {
  double max_step_s = 1, threshold_m = .05;
  std::size_t max_steps = 1000000;
  std::vector<std::size_t> gauges = {};
};

namespace detail {
inline void sample(Exposure& e, double a, double b, double time, double dt, double threshold) {
  if (b > e.max_depth_m) {
    e.max_depth_m = b;
    e.peak_s = time + dt;
  }
  e.depth_seconds += dt * (.5 * a + .5 * b);
  if (a > threshold && b > threshold)
    e.above_s += dt;
  else if (a <= threshold && b > threshold) {
    double crossing = dt * ((threshold - a) / (b - a));
    if (!e.first_s) e.first_s = time + crossing;
    e.above_s += dt - crossing;
  } else if (a > threshold)
    e.above_s += dt * ((a - threshold) / (a - b));
  if (!std::isfinite(e.depth_seconds)) throw std::overflow_error("inundation exposure overflow");
}

inline sheet::Basin build(const geography::terrain::Surface& terrain, const std::vector<Ground>& ground,
                          std::vector<sheet::Boundary> boundaries, sheet::Parameters p) {
  const auto grid = terrain.layout();
  if (grid.neighbourhood != geography::terrain::Neighbours::sides || ground.size() != terrain.size())
    throw std::invalid_argument("inundation requires one ground record per cell and side neighbours only");
  std::vector<sheet::Bed> bed;
  std::vector<sheet::Obstacle> barriers;
  bed.reserve(ground.size());
  for (std::size_t i = 0; i < terrain.size(); ++i) {
    (void)stormwater::ponding_time_h(ground[i].soil, 0., 0.);
    bed.push_back({terrain.values()[i], ground[i].manning, terrain.active(i)});
  }
  for (auto [ij, sill] : terrain.gates()) {
    auto [i, j] = ij;
    if (sill) sill = std::max({*sill, terrain.height(i), terrain.height(j)});
    barriers.push_back({i, j, sill});
  }
  return {{grid.rows, grid.columns, grid.dx, grid.dy}, std::move(bed), std::move(barriers), std::move(boundaries), p};
}
} // namespace detail

class District {
  sheet::Basin basin_;
  Drainage drains_;
  std::vector<Ground> ground_;
  double area_;

  void check(const Interval& block) const {
    if (!detail::positive(block.seconds) || (block.street.size() > 1 && block.street.size() != ground_.size()) ||
        (!block.underground.empty() && block.underground.size() != drains_.stores().size()))
      throw std::invalid_argument("invalid inundation interval size");
    for (std::size_t i = 0; i < block.street.size(); ++i) {
      const auto& a = block.street[i];
      if (!detail::nonnegative(a.rainfall_mm_h) || !detail::nonnegative(a.point_m3_s) ||
          !detail::nonnegative(a.concentration_kg_m3) ||
          (a.point_m3_s > 0 && (block.street.size() != ground_.size() || !basin_.bed()[i].active)))
        throw std::invalid_argument("invalid rain or point inflow");
    }
    for (const auto& a : block.underground)
      if (!detail::nonnegative(a.rate_m3_s) || !detail::nonnegative(a.concentration_kg_m3))
        throw std::invalid_argument("invalid storage inflow");
  }

  void supply(Conditions& c, const Interval& block, double dt, Record& report) const {
    for (std::size_t i = 0; i < c.cells.size(); ++i) {
      if (!basin_.bed()[i].active) continue;
      auto& w = c.cells[i];
      const auto input = block.street.empty() ? Input{} : block.street[block.street.size() == 1 ? 0 : i];
      double rain = (input.rainfall_mm_h / 3600000.) * dt, point = dt * input.point_m3_s;
      double depth = rain + point / area_;
      if (depth > 0) {
        report.rain += Amount{area_ * rain, area_ * rain * input.concentration_kg_m3};
        report.point += Amount{point, point * input.concentration_kg_m3};
      }
      // Green-Ampt uses millimetres and hours. Pool and incident supply
      // are completely mixed over this substep before infiltrating.
      const auto& soil = ground_[i].soil;
      double lost = 0;
      if (soil.conductivity_mm_h > 0 && (w.h > 0 || depth > 0)) {
        const double rate = input.rainfall_mm_h + 3600000. * input.point_m3_s / area_;
        auto part = stormwater::green_ampt(soil, c.cumulative_mm[i], 1000 * w.h, rate, dt / 3600);
        lost = part.remaining_mm == 0 ? w.h + depth : std::min(w.h + depth, part.infiltrated_mm * .001);
        c.cumulative_mm[i] += 1000 * lost;
        if (!std::isfinite(c.cumulative_mm[i])) throw std::overflow_error("inundation infiltration overflow");
      }
      w.h += depth;
      w.tracer += depth * input.concentration_kg_m3;
      if (!detail::valid(w)) throw std::overflow_error("inundation source overflow");
      if (lost > 0) report.infiltration += detail::withdraw(w, lost, area_);
    }
    for (std::size_t j = 0; j < block.underground.size(); ++j) {
      auto a = block.underground[j];
      Amount source{dt * a.rate_m3_s, dt * a.rate_m3_s * a.concentration_kg_m3};
      report.underground += source;
      c.storage[j] += source;
    }
    auto f = drains_.route(c.cells, c.storage, dt);
    for (std::size_t i = 0; i < f.at_inlet.size(); ++i)
      report.drainage.at_inlet[i] += f.at_inlet[i];
    for (std::size_t j = 0; j < f.outlet.size(); ++j)
      report.drainage.outlet[j] += f.outlet[j];
  }

public:
  District(const geography::terrain::Surface& terrain, std::vector<Ground> ground, std::vector<Store> stores = {},
           std::vector<Inlet> inlets = {}, std::vector<sheet::Boundary> boundaries = {}, sheet::Parameters p = {})
      : basin_(detail::build(terrain, ground, std::move(boundaries), p)),
        drains_(basin_, std::move(stores), std::move(inlets)), ground_(std::move(ground)),
        area_(basin_.grid().dx * basin_.grid().dy) {}

  [[nodiscard]] const sheet::Basin& basin() const { return basin_; }
  [[nodiscard]] const Drainage& drains() const { return drains_; }
  [[nodiscard]] Conditions dry() const {
    return {std::vector<State>(ground_.size()), std::vector<double>(ground_.size()),
            std::vector<Amount>(drains_.stores().size())};
  }
  [[nodiscard]] Amount stored(const Conditions& c) const {
    if (c.storage.size() != drains_.stores().size() || c.cumulative_mm.size() != ground_.size())
      throw std::invalid_argument("wrong inundation state size");
    Amount amount = basin_.stored(c.cells);
    for (auto a : c.storage) {
      if (!detail::valid(a)) throw std::invalid_argument("invalid stored volume or mass");
      amount += a;
    }
    for (std::size_t i = 0; i < ground_.size(); ++i)
      if (!detail::nonnegative(c.cumulative_mm[i]) || (!basin_.bed()[i].active && c.cumulative_mm[i] != 0))
        throw std::invalid_argument("invalid cumulative infiltration");
    return amount;
  }

  [[nodiscard]] Run simulate(Conditions c, std::span<const Interval> weather, Options opt = {}) const {
    if (!detail::positive(opt.max_step_s) || !detail::nonnegative(opt.threshold_m))
      throw std::invalid_argument("invalid inundation time step or threshold");
    for (auto i : opt.gauges)
      if (i >= ground_.size() || !basin_.bed()[i].active) throw std::invalid_argument("invalid inundation gauge");
    Run r;
    r.initial = stored(c);
    r.exposure.resize(c.cells.size());
    for (std::size_t i = 0; i < c.cells.size(); ++i) {
      r.exposure[i].max_depth_m = c.cells[i].h;
      if (c.cells[i].h > opt.threshold_m) r.exposure[i].first_s = 0.;
    }
    Amount sources = r.initial, sinks;
    double time = 0;
    for (const auto& block : weather) {
      check(block);
      Record report;
      report.by_face.resize(basin_.boundaries().size());
      report.drainage.at_inlet.resize(drains_.inlets().size());
      report.drainage.outlet.resize(drains_.stores().size());
      double end = time + block.seconds;
      if (!std::isfinite(end) || end <= time) throw std::overflow_error("inundation clock exhausted");
      while (time < end) {
        if (r.steps >= opt.max_steps) throw std::runtime_error("inundation step budget exhausted");
        auto flow = basin_.step(c.cells, std::min(end - time, opt.max_step_s));
        double dt = flow.elapsed;
        if (time + dt <= time) throw std::runtime_error("inundation time below resolution");
        c.cells.swap(flow.cells);
        supply(c, block, dt, report);
        report.boundary += flow.boundary;
        for (std::size_t i = 0; i < flow.by_face.size(); ++i)
          report.by_face[i] += flow.by_face[i];
        for (std::size_t i = 0; i < c.cells.size(); ++i)
          detail::sample(r.exposure[i], flow.cells[i].h, c.cells[i].h, time, dt, opt.threshold_m);
        time = dt == end - time ? end : time + dt;
        ++report.steps;
        ++r.steps;
      }
      report.end_s = end;
      report.remaining = stored(c);
      for (auto i : opt.gauges)
        report.gauges.push_back(c.cells[i]);
      report.storage = c.storage;
      sources += report.rain;
      sources += report.point;
      sources += report.underground;
      sources += report.boundary.in;
      sinks += report.boundary.out;
      sinks += report.infiltration;
      for (auto a : report.drainage.outlet)
        sinks += a;
      r.series.push_back(std::move(report));
    }
    sinks += stored(c);
    r.residual = {sources.water - sinks.water, sources.tracer - sinks.tracer};
    r.final = std::move(c);
    return r;
  }
};
} // namespace hydrology::inundation

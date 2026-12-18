// Convert exact planar grid intersections into additive class exposures.
#pragma once

#include "plan.hpp"
#include <geography/overlay/overlay.hpp>

namespace geography::disaggregation {

struct Raster {
  Plan plan;
  std::vector<Record> observations; // only sources with known counts
  std::vector<std::size_t> cell;    // compact target index to original row-major cell
  Vector fraction;                  // covered share of each retained target cell
};

// Treat each ancillary *total* as uniform within its target pixel. Require
// complete donor cells. Targets outside the source footprint are omitted,
// and partial targets are explicitly labelled by their coverage fraction.
inline Raster from_overlay(const geography::overlay::Plan& geometry, std::span<const std::optional<Count>> controls,
                           std::span<const Vector> ancillary) {
  const auto ns = geometry.source().size(), nt = geometry.target().size();
  if (controls.size() != ns || ancillary.size() != nt || ancillary.empty())
    throw std::invalid_argument("disaggregation: inconsistent raster dimensions");
  const auto d = ancillary.front().size();
  for (const auto& x : ancillary)
    detail::check(x, d);
  using geography::overlay::Exact;
  std::vector<Exact> covered(ns), retained(nt);
  for (const auto& e : geometry.entries()) {
    covered[e.source] += e.area;
    retained[e.target] += e.area;
  }
  for (const auto& area : covered)
    if (area != geometry.source().cell_area())
      throw std::invalid_argument("disaggregation: incomplete source cell in raster overlap");
  std::vector<Source> sources;
  for (auto n : controls)
    sources.push_back({Vector(d), n});
  std::vector<std::size_t> cell, index(nt);
  Vector fraction;
  for (std::size_t t = 0; t < nt; ++t) {
    if (retained[t].is_zero()) continue;
    index[t] = cell.size();
    cell.push_back(t);
    const auto f = (retained[t] / geometry.target().cell_area()).to_double();
    if (!detail::positive(f)) throw std::overflow_error("disaggregation: target fraction underflow");
    fraction.push_back(f);
  }
  std::vector<Part> parts;
  for (const auto& e : geometry.entries()) {
    const double share = (e.area / geometry.target().cell_area()).to_double();
    if (!detail::positive(share)) throw std::overflow_error("disaggregation: intersection fraction underflow");
    Vector x(d);
    for (std::size_t j = 0; j < d; ++j) {
      x[j] = ancillary[e.target][j] * share;
      if (ancillary[e.target][j] != 0 && x[j] == 0) throw std::overflow_error("disaggregation: ancillary underflow");
      sources[e.source].exposure[j] += x[j];
    }
    parts.push_back({e.source, index[e.target], std::move(x)});
  }
  std::vector<Record> observed;
  for (const auto& source : sources)
    if (source.control) observed.push_back({{source.exposure, *source.control}});
  return {Plan(std::move(sources), cell.size(), std::move(parts)), std::move(observed), std::move(cell),
          std::move(fraction)};
}

} // namespace geography::disaggregation

// Geographical witnesses to the rank of a superlevel-set inclusion.
// The anchor and its guaranteed connected core use geometry only, so
// weights may change across draws without changing the selected site.
#pragma once

#include "persistence.hpp"

namespace geography::landscape {

struct RegionWitness {
  std::size_t anchor;
  std::vector<std::size_t> core, possible;
};

struct SpatialRanks {
  std::size_t sites;
  std::vector<RegionWitness> patches, holes;
  ImageRank rank() const { return {patches.size(), holes.size()}; }

  // Sum any fixed nonnegative additive weights over the patch (or
  // bounded background component) containing each anchor. These are
  // simultaneous bounds within a family for the supplied map of weights.
  std::vector<Range> masses(std::span<const double> weights, bool background = false) const {
    if (weights.size() != sites) throw std::invalid_argument("wrong number of cell weights");
    for (auto w : weights)
      if (!std::isfinite(w) || w < 0) throw std::invalid_argument("expected finite nonnegative cell weights");
    auto sum = [&](const auto& cells) {
      long double total = 0;
      for (auto i : cells) {
        if (i >= sites) throw std::invalid_argument("invalid region index");
        total += weights[i];
      }
      if (total > std::numeric_limits<double>::max()) throw std::overflow_error("region weight overflow");
      return double(total);
    };
    std::vector<Range> result;
    for (const auto& witness : background ? holes : patches)
      result.push_back({sum(witness.core), sum(witness.possible)});
    return result;
  }
};

namespace detail {

inline std::vector<RegionWitness> witnesses(Frame frame, const Map& certain, const Map& possible, bool dual) {
  if (dual) frame.neighbours = frame.neighbours == Neighbours::sides ? Neighbours::sides_and_corners : Neighbours::sides;
  const auto outer = analyse(frame, possible);
  const auto inner = analyse(frame, certain);
  std::vector<std::size_t> best(outer.patches.size(), absent), id(outer.patches.size(), absent);
  for (std::size_t j = 0; j < inner.patches.size(); ++j) {
    const auto& patch = inner.patches[j];
    auto index = outer.label[patch.first].value();
    if (dual && outer.patches[index].edge.exterior_m > 0) continue;
    auto& core = best[index];
    if (core == absent || inner.patches[core].sites < patch.sites) core = j;
  }
  std::vector<RegionWitness> result;
  for (std::size_t k = 0; k < best.size(); ++k) {
    if (best[k] == absent) continue;
    id[k] = result.size();
    result.push_back({inner.patches[best[k]].first, {}, {}});
  }
  for (std::size_t i = 0; i < outer.label.size(); ++i) {
    if (!outer.label[i]) continue;
    const auto k = *outer.label[i];
    if (id[k] == absent) continue;
    auto& region = result[id[k]];
    region.possible.push_back(i);
    if (inner.label[i] == best[k]) region.core.push_back(i);
  }
  return result;
}

} // namespace detail

// A site in a certain connected core belongs to a distinct component
// for every high >= level >= low and every realization in the envelope.
inline SpatialRanks locate(Frame frame, std::span<const std::optional<Range>> ranges, double high, double low,
                           Missing missing = Missing::unconstrained) {
  detail::validate_envelope(frame, ranges, missing);
  if (!(high >= low) || !std::isfinite(high) || !std::isfinite(low))
    throw std::invalid_argument("expected finite descending thresholds");
  auto n = ranges.size();
  SpatialRanks result{n, {}, {}};
  Map certain(n), possible(n);
  auto flag = [](bool target) { return target ? Cell::target : Cell::background; };
  for (std::size_t i = 0; i < n; ++i) {
    certain[i] = flag(ranges[i] ? ranges[i]->lower >= high : missing == Missing::target);
    possible[i] = flag(ranges[i] ? ranges[i]->upper >= low : missing != Missing::background);
  }
  result.patches = detail::witnesses(frame, certain, possible, false);
  for (std::size_t i = 0; i < n; ++i) {
    const bool excluded = possible[i] == Cell::background;
    possible[i] = flag(certain[i] == Cell::background);
    certain[i] = flag(excluded);
  }
  result.holes = detail::witnesses(frame, certain, possible, true);
  return result;
}

} // namespace geography::landscape

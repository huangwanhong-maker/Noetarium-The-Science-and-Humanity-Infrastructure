// Image persistence of nested planar superlevel sets. See persistence.md
// for the component and dual sweeps, mask semantics and sources.
#pragma once

#include "patches.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::landscape {

struct Range {
  double lower, upper;
};
using Envelope = std::vector<std::optional<Range>>;

enum class Missing { unconstrained, background, target };

// Intervals contain t when death < t <= birth. Missing endpoints mean
// unbounded in that direction. An endpoint at infinity can have a site
// if the site was active even before the first finite event.
struct ThresholdBar {
  std::optional<double> birth, death;
  std::optional<std::size_t> birth_site, death_site;
  bool spans(double high, double low) const {
    if (!(high >= low) || !std::isfinite(high) || !std::isfinite(low))
      throw std::invalid_argument("expected finite descending thresholds");
    return (!birth || high <= *birth) && (!death || low > *death);
  }
};

struct ImageRank {
  std::size_t patches = 0, holes = 0;
  bool operator==(const ImageRank&) const = default;
};

struct ImagePersistence {
  std::vector<ThresholdBar> patches, holes;

  // Rank of the map from certain foreground at high to possible
  // foreground at low. A lower bound for every admissible realization.
  ImageRank rank(double high, double low) const {
    if (!(high >= low) || !std::isfinite(high) || !std::isfinite(low))
      throw std::invalid_argument("expected finite descending thresholds");
    auto count = [&](const auto& bars) {
      return std::size_t(std::count_if(bars.begin(), bars.end(), [&](const auto& b) { return b.spans(high, low); }));
    };
    return {count(patches), count(holes)};
  }
  ImageRank rank(double level) const { return rank(level, level); }
};

inline Envelope measurement_bounds(const Field& field, double radius = 0) {
  if (radius < 0 || !std::isfinite(radius)) throw std::invalid_argument("invalid absolute measurement error");
  Envelope bounds;
  bounds.reserve(field.size());
  for (auto x : field) {
    if (!x)
      bounds.emplace_back();
    else {
      const Range r{*x - radius, *x + radius};
      if (!std::isfinite(r.lower) || !std::isfinite(r.upper))
        throw std::invalid_argument("nonfinite measurement interval");
      bounds.push_back(r);
    }
  }
  return bounds;
}

namespace detail {

struct RasterEvent {
  std::optional<double> level;
  std::size_t site;
  bool mark;
};

// Sweep components of the larger set. The image has one generator for
// each such component meeting the smaller set. In the complementary
// sweep the exterior is a permanently marked component quotiented out.
class ImageSweep {
  struct Node {
    std::size_t parent = absent, mass = 1;
    std::size_t mark = absent; // index of the oldest marking event
  };

  Frame frame_;
  bool dual_;
  std::size_t n_, degree_;
  std::vector<RasterEvent> events_;
  std::vector<Node> nodes_;
  std::vector<ThresholdBar> bars_;

  std::size_t root(std::size_t i) {
    while (i != nodes_[i].parent) {
      nodes_[i].parent = nodes_[nodes_[i].parent].parent;
      i = nodes_[i].parent;
    }
    return i;
  }

  void finish(std::size_t mark, const RasterEvent* merge) {
    if (mark == absent || mark == 0) return;
    auto born = events_[mark];
    if (merge && merge->level == born.level) return;
    ThresholdBar bar{born.level, {}, born.site, {}};
    if (merge) {
      bar.death = merge->level;
      bar.death_site = merge->site;
    }
    if (dual_) {
      std::swap(bar.birth, bar.death);
      std::swap(bar.birth_site, bar.death_site);
    }
    bars_.push_back(bar);
  }

  void join(std::size_t i, std::size_t j, const RasterEvent& event) {
    i = root(i);
    j = root(j);
    if (i == j) return;
    if (nodes_[i].mass < nodes_[j].mass) std::swap(i, j);
    auto& a = nodes_[i];
    auto& b = nodes_[j];
    finish(std::max(a.mark, b.mark), &event);
    a.mark = std::min(a.mark, b.mark);
    b.parent = i;
    a.mass += b.mass;
  }

  void open(const RasterEvent& event) {
    const auto i = event.site;
    nodes_[i].parent = i;
    for (std::size_t d = 0; d < degree_; ++d) {
      auto j = adjacent(frame_, i, d);
      if (j == absent) {
        if (dual_) join(i, n_, event);
      } else if (nodes_[j].parent != absent)
        join(i, j, event);
    }
  }

public:
  ImageSweep(Frame frame, bool dual)
      : frame_(frame), dual_(dual), n_(frame.grid().size()),
        degree_((frame.neighbours == Neighbours::sides) != dual ? 4 : 8), nodes_(n_ + 1) {}

  std::vector<ThresholdBar> run(std::span<const std::optional<Range>> ranges, Missing missing) {
    events_.push_back({{}, n_, true}); // reserve mark zero for exterior
    if (dual_) nodes_[n_] = {n_, 1, 0};
    for (std::size_t i = 0; i < n_; ++i) {
      if (ranges[i]) {
        const auto [lower, upper] = *ranges[i];
        events_.push_back({dual_ ? lower : upper, i, false});
        events_.push_back({dual_ ? upper : lower, i, true});
      } else if (missing == Missing::unconstrained) {
        events_.push_back({{}, i, false});
      } else if ((missing == Missing::background) == dual_) {
        events_.push_back({{}, i, false});
        events_.push_back({{}, i, true});
      }
    }
    // Open an entire tie block before marking it. Birth sites on a
    // plateau are deterministic, with no significance to their ordering.
    std::sort(events_.begin() + 1, events_.end(), [&](const RasterEvent& a, const RasterEvent& b) {
      if (a.level.has_value() != b.level.has_value()) return !a.level;
      if (a.level != b.level) return dual_ ? *a.level < *b.level : *a.level > *b.level;
      if (a.mark != b.mark) return !a.mark;
      return a.site < b.site;
    });
    for (std::size_t j = 1; j < events_.size(); ++j) {
      const auto& e = events_[j];
      if (e.mark) {
        auto& mark = nodes_[root(e.site)].mark;
        if (mark == absent) mark = j;
      } else
        open(e);
    }
    for (std::size_t i = 0; i <= n_; ++i)
      if (nodes_[i].parent == i) finish(nodes_[i].mark, nullptr);
    return std::move(bars_);
  }
};

inline void validate_envelope(Frame frame, std::span<const std::optional<Range>> ranges, Missing missing) {
  if (frame.grid().size() != ranges.size()) throw std::invalid_argument("interval grid extent");
  if (missing != Missing::unconstrained && missing != Missing::background && missing != Missing::target)
    throw std::invalid_argument("unknown missing-site policy");
  for (auto r : ranges)
    if (r && (!std::isfinite(r->lower) || !std::isfinite(r->upper) || r->lower > r->upper))
      throw std::invalid_argument("invalid site interval");
}
} // namespace detail

// Four-neighbor vertex samples and eight-neighbor closed pixels have
// opposite connectivities in the complement. The frame is open.
inline ImagePersistence image_persistence(Frame frame, std::span<const std::optional<Range>> ranges,
                                          Missing missing = Missing::unconstrained) {
  detail::validate_envelope(frame, ranges, missing);
  auto patches = detail::ImageSweep(frame, false).run(ranges, missing);
  auto holes = detail::ImageSweep(frame, true).run(ranges, missing);
  return {std::move(patches), std::move(holes)};
}

} // namespace geography::landscape

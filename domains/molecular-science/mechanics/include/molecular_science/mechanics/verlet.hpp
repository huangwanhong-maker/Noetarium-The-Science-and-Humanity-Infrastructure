// Fixed orthorhombic box. The outer list includes a buffer for motion between rebuilds.
#pragma once
#include <molecular_science/geometry/geometry.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::mechanics {

class VerletList {
 public:
  using Pair = std::pair<std::size_t, std::size_t>;

  VerletList(geometry::Box box, double cutoff, double skin)
      : box_(box), radius_(cutoff + skin), half_skin_(skin / 2) {
    box.volume();
    const auto [x, y, z] = box.lengths;
    if (!(cutoff > 0 && cutoff <= std::min({x, y, z}) / 2 &&
          skin >= 0 && std::isfinite(radius_) && std::isfinite(radius_ * radius_)))
      throw std::invalid_argument("VerletList requires a valid minimum-image cutoff and nonnegative skin");
  }

  // Entries are unique, i < j. Recheck distance against the physical cutoff on every call.
  // The returned span is invalidated on the next rebuild.
  std::span<const Pair> update(std::span<const geometry::Vec3> x) {
    bool stale = builds_ == 0 || x.size() != previous_.size() || half_skin_ == 0;
    for (std::size_t i = 0; i < x.size(); ++i) {
      if (!geometry::finite(x[i])) throw std::invalid_argument("VerletList requires finite positions");
      if (!stale && geometry::norm2(box_.minimum_image(x[i] - previous_[i])) >= half_skin_ * half_skin_)
        stale = true;
    }
    if (stale) rebuild(x);
    return pairs_;
  }
  std::size_t builds() const { return builds_; }

 private:
  void rebuild(std::span<const geometry::Vec3> x) {
    // Every occupied bin has width >= radius unless there is only one bin.
    // A sparse map also works for a compact cluster in a large empty box.
    using Cell = std::array<std::size_t, 3>;
    Cell counts{};
    for (std::size_t d = 0; d < 3; ++d)
      counts[d] = std::max<std::size_t>(1, static_cast<std::size_t>(
          std::min(static_cast<double>(x.size()), std::floor(box_.lengths[d] / radius_))));
    std::map<Cell, std::vector<std::size_t>> cells;
    std::vector<Pair> pairs;
    for (std::size_t i = 0; i < x.size(); ++i) {
      const auto r = box_.wrap(x[i]);
      Cell home{}, neighbours{};
      for (std::size_t d = 0; d < 3; ++d) {
        const double u = std::clamp(r[d] / box_.lengths[d], 0., 1.);
        home[d] = std::min(counts[d] - 1, static_cast<std::size_t>(u * static_cast<double>(counts[d])));
        neighbours[d] = std::min<std::size_t>(counts[d], 3);
      }
      // Iterate unique periodic images even along directions with only one or two bins.
      const auto adjacent = [&](std::size_t d, std::size_t off) {
        return (home[d] + counts[d] + off - 1) % counts[d];
      };
      for (std::size_t a = 0; a < neighbours[0]; ++a)
        for (std::size_t b = 0; b < neighbours[1]; ++b)
          for (std::size_t c = 0; c < neighbours[2]; ++c) {
            const auto it = cells.find({adjacent(0, a), adjacent(1, b), adjacent(2, c)});
            if (it == cells.end()) continue;
            for (const auto j : it->second)
              if (geometry::norm2(box_.minimum_image(x[j] - x[i])) <= radius_ * radius_)
                pairs.emplace_back(j, i);
          }
      cells[home].push_back(i);
    }
    previous_.assign(x.begin(), x.end());
    pairs_ = std::move(pairs);
    ++builds_;
  }

  geometry::Box box_;
  double radius_, half_skin_;
  std::size_t builds_ = 0;
  geometry::Positions previous_;
  std::vector<Pair> pairs_;
};
}  // namespace molecular_science::mechanics

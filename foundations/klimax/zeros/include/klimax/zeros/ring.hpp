// Exact one-dimensional Ising control with unit nearest-neighbor
// couplings, periodic boundary and one clockwise bond per site.
#pragma once

#include "transform.hpp"

#include <cstdint>
#include <map>
#include <tuple>

namespace klimax::zeros {

inline Histogram ising_ring(std::size_t sites) {
  if (sites < 2 || sites > 63) throw std::invalid_argument("zeros: exact ring requires 2 through 63 sites");
  // Fix the first spin to +1. Track last spin, internal bond energy
  // and magnetization. Every intermediate count is bounded by 2^62.
  using State = std::tuple<int, int, int>;
  std::map<State, std::uint64_t> counts{{{1, 0, 1}, 1}};
  for (std::size_t i = 1; i < sites; ++i) {
    std::map<State, std::uint64_t> next;
    for (auto [key, n] : counts) {
      auto [s, e, m] = key;
      for (int t : {-1, 1})
        next[{t, e - s * t, m + t}] += n;
    }
    counts.swap(next);
  }
  // Close the ring and restore the globally inverted configurations.
  std::map<std::pair<int, int>, std::uint64_t> density;
  for (auto [key, n] : counts) {
    auto [s, e, m] = key;
    density[{e - s, m}] += n;
    density[{e - s, -m}] += n;
  }
  Histogram h{sites, 0, {}};
  h.bins.reserve(density.size());
  for (auto [key, n] : density)
    h.bins.push_back({static_cast<double>(key.first), static_cast<double>(key.second), n});
  return h;
}
} // namespace klimax::zeros

// Class-specific connectivity on an open, projected, equal-cell raster.
// Unknown sites stay explicit so callers can bracket connection probabilities.
#pragma once

#include <klimax/criticality/percolation.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace geography::landscape {
namespace pc = klimax::criticality::percolation;
using pc::Neighbours;
using Field = std::vector<std::optional<double>>;
enum class Cell : std::uint8_t { background, target, unknown };
using Map = std::vector<Cell>;

struct Frame {
  std::size_t rows, columns;
  double width_m, height_m;
  Neighbours neighbours = Neighbours::sides;

  pc::Grid grid() const {
    pc::Grid g{rows, columns, pc::Boundary::open, neighbours};
    const auto n = g.size();
    if (!(width_m > 0 && height_m > 0) || !(width_m * height_m > 0) || !std::isfinite(width_m * height_m * n) ||
        !std::isfinite(2 * (width_m + height_m) * n))
      throw std::invalid_argument("invalid projected cell dimensions");
    return g;
  }
  double area_m2() const { return grid().size() * (width_m * height_m); }
};

inline Map classify(const Field& field, double threshold) {
  if (!std::isfinite(threshold)) throw std::invalid_argument("nonfinite threshold");
  Map result;
  result.reserve(field.size());
  for (auto x : field) {
    if (x && !std::isfinite(*x)) throw std::invalid_argument("nonfinite measurement");
    result.push_back(!x ? Cell::unknown : *x >= threshold ? Cell::target : Cell::background);
  }
  return result;
}

struct Contacts {
  double background_m = 0, unknown_m = 0, exterior_m = 0;
  double total_m() const { return background_m + unknown_m + exterior_m; }
};
struct Patch {
  std::size_t first, sites;
  double area_m2;
  Contacts edge;
};
struct Influence {
  // Number of distinct ordered pairs of other occupied sites separated
  // by deleting this site, or reunited by a single addition.
  std::uint64_t through_pairs = 0;
  // Absolute change in the sum of squared masses, including the site itself.
  std::uint64_t all_pairs = 0;
};
struct Analysis {
  std::size_t target = 0, unknown = 0;
  std::vector<Patch> patches;
  std::vector<std::optional<std::size_t>> label;
  std::vector<std::optional<Influence>> change;
  Contacts edge;
  std::uint64_t sum_squares = 0;
  double pair_probability = 0, mesh_m2 = 0;
  std::optional<double> conditional_probability;
};

namespace detail {
constexpr std::size_t absent = std::numeric_limits<std::size_t>::max();
constexpr std::array<int, 8> dx = {-1, 1, 0, 0, -1, 1, -1, 1};
constexpr std::array<int, 8> dy = {0, 0, -1, 1, -1, -1, 1, 1};
inline std::size_t adjacent(Frame f, std::size_t i, std::size_t d) {
  const auto x = std::int64_t(i % f.columns) + dx[d], y = std::int64_t(i / f.columns) + dy[d];
  if (x < 0 || x >= std::int64_t(f.columns) || y < 0 || y >= std::int64_t(f.rows)) return absent;
  return std::size_t(y) * f.columns + std::size_t(x);
}
inline std::uint64_t square(std::uint64_t x) { return x * x; }
struct Search {
  std::size_t parent = absent, discovery = 0, low = 0, next = 0, size = 1, cut = 0;
  std::uint64_t squares = 0;
};
} // namespace detail

// Low links certify which child subtrees are detached if a vertex is removed.
// No recursion, including for a long one-cell corridor.
inline Analysis analyse(Frame f, std::span<const Cell> map) {
  const auto n = f.grid().size();
  if (map.size() != n) throw std::invalid_argument("map extent");
  const std::size_t degree = f.neighbours == Neighbours::sides ? 4 : 8;
  Analysis a;
  a.label.resize(n);
  a.change.resize(n);
  std::vector<detail::Search> records(n);
  std::vector<std::size_t> stack;
  for (std::size_t start = 0; start < n; ++start) {
    if (map[start] == Cell::unknown) {
      ++a.unknown;
      continue;
    }
    if (map[start] == Cell::background) continue;
    if (map[start] != Cell::target) throw std::invalid_argument("unknown cell code");
    if (a.label[start]) continue;
    const auto id = a.patches.size();
    auto& patch = a.patches.emplace_back(Patch{start, 0, 0, {}});
    auto visit = [&](std::size_t i, std::size_t parent) {
      a.label[i] = id;
      auto& u = records[i];
      u.parent = parent;
      u.low = u.discovery = ++a.target;
      ++patch.sites;
      stack.push_back(i);
    };
    visit(start, detail::absent);
    while (!stack.empty()) {
      auto i = stack.back();
      auto& u = records[i];
      if (u.next == degree) {
        stack.pop_back();
        if (u.parent != detail::absent) {
          auto& p = records[u.parent];
          p.size += u.size;
          p.low = std::min(p.low, u.low);
          if (u.low >= p.discovery) {
            p.cut += u.size;
            p.squares += detail::square(u.size);
          }
        }
        continue;
      }
      const auto d = u.next++;
      auto j = detail::adjacent(f, i, d);
      if (j == detail::absent || map[j] != Cell::target) {
        if (d < 4) {
          const double length = d < 2 ? f.height_m : f.width_m;
          if (j == detail::absent)
            patch.edge.exterior_m += length;
          else if (map[j] == Cell::unknown)
            patch.edge.unknown_m += length;
          else
            patch.edge.background_m += length;
        }
      } else if (!a.label[j])
        visit(j, i);
      else if (j != u.parent)
        u.low = std::min(u.low, records[j].discovery);
    }
    patch.area_m2 = patch.sites * (f.width_m * f.height_m);
    a.edge.background_m += patch.edge.background_m;
    a.edge.unknown_m += patch.edge.unknown_m;
    a.edge.exterior_m += patch.edge.exterior_m;
    a.sum_squares += detail::square(patch.sites);
  }
  a.pair_probability = double(a.sum_squares) / double(detail::square(n));
  a.mesh_m2 = double(a.sum_squares) / n * (f.width_m * f.height_m);
  if (a.target) a.conditional_probability = double(a.sum_squares) / double(detail::square(a.target));
  for (std::size_t i = 0; i < n; ++i) {
    if (map[i] == Cell::unknown) continue;
    if (map[i] == Cell::target) {
      auto& u = records[i];
      auto m = a.patches[*a.label[i]].sites;
      auto after = u.squares + detail::square(m - 1 - u.cut);
      a.change[i] = Influence{detail::square(m - 1) - after, detail::square(m) - after};
    } else {
      std::array<std::size_t, 8> seen{};
      std::size_t count = 0, mass = 0;
      std::uint64_t before = 0;
      for (std::size_t d = 0; d < degree; ++d) {
        auto j = detail::adjacent(f, i, d);
        if (j == detail::absent || !a.label[j]) continue;
        auto id = *a.label[j];
        if (std::find(seen.begin(), seen.begin() + count, id) != seen.begin() + count) continue;
        seen[count++] = id;
        auto size = a.patches[id].sites;
        mass += size;
        before += detail::square(size);
      }
      a.change[i] = Influence{detail::square(mass) - before, detail::square(mass + 1) - before};
    }
  }
  return a;
}
} // namespace geography::landscape

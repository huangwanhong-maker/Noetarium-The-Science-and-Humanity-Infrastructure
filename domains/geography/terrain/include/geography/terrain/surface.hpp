// Rectangular terrain samples and undirected links. Units, corner
// convention and source assumptions are in terrain/README.md.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::terrain {

using Cell = std::size_t;
using Mask = std::vector<std::uint8_t>;
using Field = std::vector<double>;
inline constexpr Cell none = std::numeric_limits<Cell>::max();
inline constexpr double infinity = std::numeric_limits<double>::infinity();

enum class Neighbours { sides, sides_and_corners };
struct Layout {
  Cell rows, columns;
  double dx = 1, dy = 1; // physical centre spacing
  Neighbours neighbourhood = Neighbours::sides;
};

// An omitted sill closes this pair. A finite sill adds a lower bound
// on the height required to cross. Both endpoint heights still apply.
struct Gate {
  Cell first, second;
  std::optional<double> sill = {};
};

struct Step {
  Cell cell;
  std::size_t direction; // E, NE, N, NW, W, SW, S, SE
  double distance, pass;
};

namespace detail {
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("terrain: unrepresentable result");
  return x;
}
inline void require_finite(double x) {
  if (!std::isfinite(x)) throw std::invalid_argument("terrain: nonfinite input");
}
inline void field(std::span<const double> data, Cell n, bool nonnegative = false) {
  if (data.size() != n) throw std::invalid_argument("terrain: field size");
  for (double x : data) {
    require_finite(x);
    if (nonnegative && x < 0) throw std::invalid_argument("terrain: negative mass");
  }
}
inline std::pair<Cell, Cell> key(Cell u, Cell v) { return {std::min(u, v), std::max(u, v)}; }
} // namespace detail

class Surface {
  Layout layout_;
  Field z_;
  Mask active_;
  std::map<std::pair<Cell, Cell>, std::optional<double>> gates_;
  double diagonal_;

  Cell neighbour(Cell i, std::size_t direction) const {
    constexpr int row[] = {0, -1, -1, -1, 0, 1, 1, 1};
    constexpr int col[] = {1, 1, 0, -1, -1, -1, 0, 1};
    const Cell r = i / layout_.columns, c = i % layout_.columns;
    if ((!r && row[direction] < 0) || (r + 1 == layout_.rows && row[direction] > 0) || (!c && col[direction] < 0) ||
        (c + 1 == layout_.columns && col[direction] > 0))
      return none;
    // Addition or subtraction is bounded by the extent checks above.
    const Cell base = row[direction] < 0 ? i - layout_.columns : row[direction] > 0 ? i + layout_.columns : i;
    return col[direction] < 0 ? base - 1 : col[direction] > 0 ? base + 1 : base;
  }

public:
  Surface(Layout layout, Field elevation, const std::vector<Gate>& gates = {}, Mask active = {})
      : layout_(layout), z_(std::move(elevation)), active_(std::move(active)),
        diagonal_(std::hypot(layout.dx, layout.dy)) {
    if (!layout.rows || !layout.columns || layout.rows > (none - 1) / layout.columns ||
        size() != layout.rows * layout.columns)
      throw std::invalid_argument("terrain: invalid grid size");
    if (!(layout.dx > 0 && layout.dy > 0 && std::isfinite(diagonal_)) ||
        (layout.neighbourhood != Neighbours::sides && layout.neighbourhood != Neighbours::sides_and_corners))
      throw std::invalid_argument("terrain: invalid spacing or neighbourhood");
    if (active_.empty()) active_.assign(size(), 1);
    if (active_.size() != size()) throw std::invalid_argument("terrain: wrong mask size");
    for (Cell i = 0; i < size(); ++i) {
      if (active_[i] > 1) throw std::invalid_argument("terrain: nonbinary mask");
      if (active_[i])
        detail::require_finite(z_[i]);
      else
        z_[i] = 0;
    }
    for (auto [u, v, sill] : gates) {
      if (sill) detail::require_finite(*sill);
      if (u >= size() || v >= size() || !active_[u] || !active_[v])
        throw std::invalid_argument("terrain: invalid gate endpoint");
      bool adjacent = false;
      for (std::size_t k = 0; k < 8; k += stride())
        adjacent |= neighbour(u, k) == v;
      if (!adjacent || !gates_.emplace(detail::key(u, v), sill).second)
        throw std::invalid_argument("terrain: gate is repeated or not a link");
    }
  }
  const Layout& layout() const { return layout_; }
  Cell size() const { return z_.size(); }
  bool active(Cell i) const { return active_.at(i) != 0; }
  double height(Cell i) const {
    if (!active(i)) throw std::invalid_argument("terrain: inactive cell");
    return z_[i];
  }
  std::size_t stride() const { return layout_.neighbourhood == Neighbours::sides ? 2 : 1; }
  const auto& gates() const { return gates_; }
  const Mask& mask() const { return active_; }
  const Field& values() const { return z_; } // inactive entries are zero placeholders

  bool boundary(Cell i) const {
    if (!active(i)) return false;
    Cell r = i / layout_.columns, c = i % layout_.columns;
    return !r || !c || r + 1 == layout_.rows || c + 1 == layout_.columns;
  }

  std::optional<Step> step(Cell i, std::size_t k) const {
    if (k >= 8) throw std::out_of_range("terrain: direction");
    if (!active(i) || k % stride()) return {};
    Cell j = neighbour(i, k);
    if (j == none || !active_[j]) return {};
    double pass = std::max(z_[i], z_[j]);
    if (!gates_.empty()) {
      auto found = gates_.find(detail::key(i, j));
      if (found != gates_.end()) {
        if (!found->second) return {};
        pass = std::max(pass, *found->second);
      }
    }
    return Step{j, k, k % 2 ? diagonal_ : k % 4 ? layout_.dy : layout_.dx, pass};
  }

  template <class F> void neighbours(Cell i, F&& visit) const {
    for (std::size_t k = 0; k < 8; k += stride())
      if (auto edge = step(i, k)) visit(*edge);
  }
  std::vector<Cell> perimeter() const {
    std::vector<Cell> result;
    for (Cell i = 0; i < size(); ++i)
      if (boundary(i)) result.push_back(i);
    return result;
  }
};

} // namespace geography::terrain

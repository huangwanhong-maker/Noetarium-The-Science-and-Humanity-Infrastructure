// Affine pixel supports and exact coverage, with no coordinate conversion.
#pragma once
#include <geography/overlay/geometry.hpp>

#include <map>
#include <optional>
#include <span>
#include <cstdint>

namespace geography::overlay {
namespace detail {
// Half-open candidate range [floor(lo),ceil(hi)), intersected with grid.
// Clip *before* narrowing. Remote coordinates can exceed machine integers.
struct Range {
  std::size_t first, end;
};
inline Range indices(const Exact& lo, const Exact& hi, std::size_t n) {
  if (hi <= 0 || lo >= coordinate(n)) return {0, 0};
  const auto floor = [](const Exact& x) { return static_cast<std::size_t>((x.numerator() / x.denominator()).to_int64()); };
  return {lo <= 0 ? 0 : floor(lo), hi >= coordinate(n) ? n : floor(hi) + !hi.is_integer()};
}

inline Ring rectangle(const Exact& x0, const Exact& y0, const Exact& x1, const Exact& y1) {
  return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

inline void same_frame(const std::string& a, const std::string& b) {
  if (a != b) throw std::invalid_argument("overlay: incompatible coordinate frames");
}
} // namespace detail

struct Coverage {
  std::size_t cell;
  Exact area, fraction;
};

class Grid {
public:
  // Origin at the outer corner of cell zero. Column varies fastest.
  Grid(std::size_t columns, std::size_t rows, Point origin, Point column_step, Point row_step, std::string frame = {})
      : columns_(columns), rows_(rows), o_(std::move(origin)), u_(std::move(column_step)), v_(std::move(row_step)),
        determinant_(detail::cross(u_, v_)), area_(abs(determinant_)), frame_(std::move(frame)) {
    constexpr auto max = std::numeric_limits<std::size_t>::max();
    if (!columns || !rows || columns > max / rows || columns > std::numeric_limits<long long>::max() ||
        rows > std::numeric_limits<long long>::max())
      throw std::invalid_argument("overlay: invalid grid size");
    if (determinant_.is_zero()) throw std::invalid_argument("overlay: singular transform");
  }

  std::size_t columns() const { return columns_; }
  std::size_t rows() const { return rows_; }
  std::size_t size() const { return columns_ * rows_; }
  const std::string& frame() const { return frame_; }
  const Exact& cell_area() const { return area_; }
  Point project(const Point& p) const { return {o_.x + u_.x * p.x + v_.x * p.y, o_.y + u_.y * p.x + v_.y * p.y}; }
  Point pixel(const Point& p) const {
    const Point q{p.x - o_.x, p.y - o_.y};
    return {detail::cross(q, v_) / determinant_, detail::cross(u_, q) / determinant_};
  }
  Ring cell(std::size_t i) const {
    if (i >= size()) throw std::out_of_range("overlay: cell index");
    const auto x = detail::coordinate(i % columns_), y = detail::coordinate(i / columns_);
    return world(detail::rectangle(x, y, x + 1, y + 1));
  }

  // Zero-area contact contributes no cells. Distant components have
  // independent windows, even if they belong to the same reporting zone.
  std::vector<Coverage> coverage(const Region& zone) const {
    detail::same_frame(frame_, zone.frame());
    std::map<std::size_t, Exact> areas;
    for (const Polygon& part : zone.parts()) {
      Ring shell;
      for (const Point& p : part.shell())
        shell.push_back(pixel(p));
      const detail::Box limits(shell);
      const auto xs = detail::indices(limits.xmin, limits.xmax, columns_);
      const auto ys = detail::indices(limits.ymin, limits.ymax, rows_);
      for (std::size_t r = ys.first; r < ys.end; ++r)
        for (std::size_t c = xs.first; c < xs.end; ++c) {
          const auto i = r * columns_ + c;
          const Ring w = cell(i);
          auto a = detail::covered(part.pieces_, w, detail::Box(w));
          if (!a.is_zero()) areas[i] += a;
        }
    }
    std::vector<Coverage> result;
    result.reserve(areas.size());
    for (const auto& [i, a] : areas)
      result.push_back({i, a, a / area_});
    return result;
  }

private:
  std::size_t columns_, rows_;
  Point o_, u_, v_;
  Exact determinant_, area_;
  std::string frame_;
  Ring world(Ring pixel_ring) const {
    for (auto& p : pixel_ring)
      p = project(p);
    if (determinant_.sign() < 0) std::reverse(pixel_ring.begin(), pixel_ring.end());
    return pixel_ring;
  }
  friend class Plan;
};

// Values on the full grid, optionally masked by a binary validity flag.
// Input spans are read only for the duration of each calculation.
struct Layer {
  std::span<const double> values;
  std::span<const std::uint8_t> valid{};
  bool present(std::size_t i) const { return valid.empty() || valid[i] != 0; }
};

struct Support {
  Exact selected_area; // Requested area, including portions outside source.
  Exact covered_area;  // Intersected with source extent, regardless of masks.
  Exact valid_area;    // Intersected with valid source cells.
};

struct Statistics : Support {
  std::optional<double> mean, variance, minimum, maximum;
};

namespace detail {
inline void validate(Layer layer, std::size_t n, bool nonnegative = false) {
  if (layer.values.size() != n || (!layer.valid.empty() && layer.valid.size() != n))
    throw std::invalid_argument("overlay: wrong layer or mask size");
  for (std::size_t i = 0; i < n; ++i) {
    if (!layer.valid.empty() && layer.valid[i] > 1) throw std::invalid_argument("overlay: mask must be binary");
    if (layer.present(i) && (!std::isfinite(layer.values[i]) || (nonnegative && layer.values[i] < 0)))
      throw std::invalid_argument("overlay: invalid measurement");
  }
}

// The exact second central moment remains nonnegative even for tiny
// differences on a large datum. Round only after computing the moments.
struct Moments {
  Statistics stats;
  Exact sum, sum_sq;
  void add(const Exact& area, Layer data, std::size_t i) {
    stats.covered_area += area;
    if (!data.present(i)) return;
    stats.valid_area += area;
    const double x = data.values[i];
    const Exact f = coordinate(x);
    sum += area * f;
    sum_sq += area * f * f;
    if (!stats.minimum || x < *stats.minimum) stats.minimum = x;
    if (!stats.maximum || x > *stats.maximum) stats.maximum = x;
  }

  Statistics finish(const Exact& selected_area) {
    stats.selected_area = selected_area;
    if (!stats.valid_area.is_zero()) {
      const auto mean = sum / stats.valid_area;
      stats.mean = real(mean);
      stats.variance = real(sum_sq / stats.valid_area - mean * mean);
    }
    return stats;
  }
};
} // namespace detail

inline Statistics zonal(const Grid& grid, const Region& zone, Layer field) {
  detail::validate(field, grid.size());
  detail::Moments m;
  for (const Coverage& c : grid.coverage(zone))
    m.add(c.area, field, c.cell);
  return m.finish(zone.area());
}
} // namespace geography::overlay

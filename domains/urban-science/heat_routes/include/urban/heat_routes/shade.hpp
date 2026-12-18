// Direct-beam visibility along polylines on a flat metric map.
// Project the solid footprint and every swept wall, then union intervals.
// Coordinates are east and north. See heat_routes/README.md.
#pragma once

#include "routes.hpp"
#include <architecture/environment/sun.hpp>
#include <urban/access/access.hpp>

#include <array>
#include <numbers>

namespace urban::heat_routes {

using Point = physis::computational_geometry::Point2;
using Line = std::vector<Point>;
using Sun = architecture::environment::Sun;

struct Block {
  Line footprint;
  double height = 0.;
  std::vector<Line> holes = {};
};

struct Frame {
  Second begin = 0, end = 0;
  Sun sun;               // only the direction is used
  double open_rate = 1.; // transmission or shortwave flux for a fully lit receiver
};

namespace detail {
inline void position(Point p) {
  require(std::isfinite(p[0]) && std::isfinite(p[1]), "heat routes: nonfinite map coordinate");
}
inline long double orient(Point a, Point b, Point c) {
  const auto x = static_cast<long double>(a[0]), y = static_cast<long double>(a[1]);
  return (b[0] - x) * (c[1] - y) - (b[1] - y) * (c[0] - x);
}
inline bool touches(Point a, Point b, Point c, Point d) {
  for (std::size_t j = 0; j < 2; ++j)
    if (std::max(a[j], b[j]) < std::min(c[j], d[j]) || std::max(c[j], d[j]) < std::min(a[j], b[j])) return false;
  const auto same = [](long double x, long double y) { return (x < 0 && y < 0) || (x > 0 && y > 0); };
  return !same(orient(a, b, c), orient(a, b, d)) && !same(orient(c, d, a), orient(c, d, b));
}
inline void ring(Line& points) {
  if (points.size() > 1 && points.front() == points.back()) points.pop_back();
  const auto n = points.size();
  require(n >= 3, "heat routes: incomplete ring");
  for (const auto& p : points)
    position(p);
  long double area = 0;
  for (std::size_t k = 0; k < n; ++k) {
    const auto a = points[k], b = points[(k + 1) % n], c = points[(k + 2) % n];
    require(a != b, "heat routes: repeated vertex");
    if (orient(a, b, c) == 0) {
      const bool forward = a[0] != b[0] ? (a[0] < b[0]) == (b[0] < c[0]) : (a[1] < b[1]) == (b[1] < c[1]);
      require(forward, "heat routes: ring folds back on itself");
    }
    area += orient(points[0], a, b);
    for (std::size_t j = k + 2; j < n; ++j) {
      if (k == 0 && j == n - 1) continue;
      require(!touches(a, b, points[j], points[(j + 1) % n]), "heat routes: ring self-intersection");
    }
  }
  require(std::isfinite(area) && area != 0, "heat routes: degenerate ring");
}
inline void separate(const Line& a, const Line& b) {
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      require(!touches(a[i], a[(i + 1) % a.size()], b[j], b[(j + 1) % b.size()]),
              "heat routes: ring boundaries must be disjoint");
}

struct Local {
  long double x, y;
};
inline long double crossing(Local a, Local b) { return std::lerp(a.x, b.x, -a.y / (b.y - a.y)); }

struct Slice {
  long double length;
  std::vector<std::pair<long double, long double>> covered;
  void insert(long double lo, long double hi) {
    lo = std::max(0.L, lo);
    hi = std::min(length, hi);
    if (hi > lo) covered.emplace_back(lo, hi);
  }
  // A wall sweeps a parallelogram. All points have coordinates along
  // the walking direction (x) and transverse to the street (y).
  void wall(Local a, Local b, Local shift) {
    const std::array<Local, 4> shape{a, b, Local{b.x + shift.x, b.y + shift.y}, Local{a.x + shift.x, a.y + shift.y}};
    long double lo = length, hi = 0;
    auto collect = [&](long double x) {
      lo = std::min(lo, x);
      hi = std::max(hi, x);
    };
    for (std::size_t j = 0; j < 4; ++j) {
      const auto p = shape[j], q = shape[(j + 1) % 4];
      if (p.y == 0) collect(p.x);
      if ((p.y < 0 && q.y > 0) || (p.y > 0 && q.y < 0)) collect(crossing(p, q));
    }
    insert(lo, hi);
  }
};
} // namespace detail

class ShadeMap {
  struct Shape {
    Block block;
    Point lo, hi;
  };
  std::vector<Shape> objects_;
  double height_;

  static double component(double x) { return std::abs(x) < 8 * std::numeric_limits<double>::epsilon() ? 0. : x; }

  detail::Slice slice(Point a, Point b, Sun sun) const {
    const double dx = detail::checked(b[0] - a[0]), dy = detail::checked(b[1] - a[1]);
    const double length = detail::checked(std::hypot(dx, dy));
    detail::require(length > 0, "heat routes: zero-length street segment");
    detail::Slice result{length, {}};
    if (sun.altitude <= 0) {
      result.insert(0, length);
      return result;
    }
    const long double ux = dx / length, uy = dy / length;
    const auto rotate = [&](long double x, long double y) { return detail::Local{x * ux + y * uy, y * ux - x * uy}; };
    const auto local = [&](Point p) {
      return rotate(static_cast<long double>(p[0]) - a[0], static_cast<long double>(p[1]) - a[1]);
    };
    const double cot = sun.altitude == std::numbers::pi / 2 ? 0. : 1 / std::tan(sun.altitude);
    const double east = -component(std::sin(sun.azimuth)) * cot, north = -component(std::cos(sun.azimuth)) * cot;
    for (const auto& box : objects_) {
      const auto& block = box.block;
      if (block.height <= height_) continue;
      const double x = detail::checked(east * (block.height - height_)),
                   y = detail::checked(north * (block.height - height_));
      if (std::min(a[0], b[0]) > box.hi[0] + std::max(x, 0.) || std::max(a[0], b[0]) < box.lo[0] + std::min(x, 0.) ||
          std::min(a[1], b[1]) > box.hi[1] + std::max(y, 0.) || std::max(a[1], b[1]) < box.lo[1] + std::min(y, 0.))
        continue;
      const auto shift = rotate(x, y);
      std::vector<long double> crossing;
      const auto add = [&](const Line& ring) {
        auto p = local(ring.back());
        for (auto q : ring) {
          const auto next = local(q);
          result.wall(p, next, shift);
          if ((p.y > 0) != (next.y > 0)) crossing.push_back(detail::crossing(p, next));
          p = next;
        }
      };
      add(block.footprint);
      for (const auto& hole : block.holes)
        add(hole);
      // Even/odd fill includes the receiver-height footprint and removes
      // courtyard interiors. Shadow from a courtyard wall remains.
      std::sort(crossing.begin(), crossing.end());
      for (std::size_t j = 1; j < crossing.size(); j += 2)
        result.insert(crossing[j - 1], crossing[j]);
    }
    std::sort(result.covered.begin(), result.covered.end());
    return result;
  }

public:
  explicit ShadeMap(std::vector<Block> blocks, double receiver_height = 1.1) : height_(receiver_height) {
    detail::require(height_ >= 0 && std::isfinite(height_), "heat routes: invalid receiver height");
    using physis::computational_geometry::inside_ring;
    for (auto& block : blocks) {
      detail::require(block.height > 0 && std::isfinite(block.height), "heat routes: invalid obstacle height");
      detail::ring(block.footprint);
      for (std::size_t i = 0; i < block.holes.size(); ++i) {
        auto& hole = block.holes[i];
        detail::ring(hole);
        detail::separate(hole, block.footprint);
        detail::require(inside_ring(block.footprint, hole.front()), "heat routes: hole outside footprint");
        for (std::size_t j = 0; j < i; ++j) {
          const auto& other = block.holes[j];
          detail::separate(hole, other);
          detail::require(!inside_ring(hole, other.front()) && !inside_ring(other, hole.front()),
                          "heat routes: nested holes");
        }
      }
      auto lo = block.footprint.front(), hi = lo;
      for (const auto& p : block.footprint)
        for (std::size_t i = 0; i < 2; ++i) {
          lo[i] = std::min(lo[i], p[i]);
          hi[i] = std::max(hi[i], p[i]);
        }
      objects_.push_back({std::move(block), lo, hi});
    }
  }

  // A union of all occluded intervals in distance along a polyline.
  // Under the horizon the direct beam vanishes everywhere.
  std::vector<Band> bands(const Line& path, Sun sun, double open_rate = 1.) const {
    detail::require(path.size() >= 2 && std::isfinite(sun.azimuth) && std::abs(sun.altitude) <= std::numbers::pi / 2 &&
                        open_rate >= 0 && std::isfinite(open_rate),
                    "heat routes: invalid polyline, sun or incident rate");
    for (auto p : path)
      detail::position(p);
    long double length = 0;
    std::vector<std::pair<long double, long double>> shadow;
    for (std::size_t i = 1; i < path.size(); ++i) {
      auto s = slice(path[i - 1], path[i], sun);
      for (auto [a, b] : s.covered) {
        a += length;
        b += length;
        if (!shadow.empty() && a <= shadow.back().second)
          shadow.back().second = std::max(shadow.back().second, b);
        else
          shadow.emplace_back(a, b);
      }
      length += s.length;
    }
    detail::checked(double(length));
    std::vector<Band> out;
    const auto append = [&](long double end, double value) {
      const double u = std::clamp(double(end / length), 0., 1.);
      if (u <= (out.empty() ? 0. : out.back().until)) return;
      if (!out.empty() && out.back().first == value)
        out.back().until = u;
      else
        out.push_back({u, value, value});
    };
    for (const auto& [a, b] : shadow) {
      append(a, open_rate);
      append(b, 0.);
    }
    append(length, open_rate);
    return out;
  }
  Profile snapshot(const Line& path, Sun sun, Metric m = Metric::sunlight(), double open_rate = 1.) const {
    detail::require(m == Metric::sunlight() || m == Metric::shortwave(), "heat routes: shadows require radiative units");
    detail::rate(m, open_rate);
    return Profile::steady(m, bands(path, sun, open_rate));
  }
  Profile sequence(const Line& path, std::span<const Frame> frames, Metric m = Metric::sunlight()) const {
    detail::require(m == Metric::sunlight() || m == Metric::shortwave(), "heat routes: shadows require radiative units");
    std::vector<Window> windows;
    for (const auto& f : frames) {
      detail::rate(m, f.open_rate);
      windows.push_back({f.begin, f.end, bands(path, f.sun, f.open_rate)});
    }
    return {m, std::move(windows)};
  }
};

// Use the directed straight segments and travel times of an access
// network. One fixed solar direction per scenario, times rounded to
// nearest second with a positive minimum.
inline Network snapshots(const urban::access::Network& streets, const ShadeMap& shade, std::span<const Sun> suns) {
  const auto n = streets.x.size();
  detail::require(streets.y.size() == n && streets.arcs.size() == n && !suns.empty(),
                  "heat routes: incompatible street geometry");
  std::vector<Link> links;
  for (std::size_t i = 0; i < n; ++i)
    for (const auto& a : streets.arcs[i]) {
      const auto j = a.to;
      detail::require(j < n && a.weight > 0 && a.weight <= detail::bound, "heat routes: invalid access arc");
      const Line path{{streets.x[i], streets.y[i]}, {streets.x[j], streets.y[j]}};
      Link link{i, j, std::max<Second>(1, std::llround(a.weight)), {}};
      for (auto sun : suns)
        link.profiles.push_back(shade.snapshot(path, sun));
      links.push_back(std::move(link));
    }
  return Network(n, std::move(links));
}
} // namespace urban::heat_routes

// Exact planar area on rational coordinates. See overlay/README.md.
#pragma once

#include <morphe/arithmetic/rational.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace geography::overlay {
using Exact = morphe::arithmetic::Rational;
namespace detail {
using morphe::arithmetic::Integer;

inline Exact coordinate(Exact x) { return x; }
template <std::integral I> inline Exact coordinate(I x) { return Exact(Integer(x)); }

// Preserve the value of the supplied binary coordinate, including subnormals.
template <std::floating_point F> inline Exact coordinate(F x) {
  constexpr int bits = std::numeric_limits<F>::digits;
  static_assert(std::numeric_limits<F>::radix == 2 && bits <= 63, "supply doubles or explicit rational values");
  if (!std::isfinite(x)) throw std::invalid_argument("overlay: nonfinite coordinate");
  if (x == 0) return 0;
  int exponent = 0;
  const F fraction = std::frexp(x, &exponent);
  Integer n(static_cast<long long>(std::ldexp(fraction, bits)));
  exponent -= bits;
  if (exponent == 0) return Exact(n);
  const auto factor = morphe::arithmetic::pow(Integer(2), static_cast<unsigned long long>(std::abs(exponent)));
  return exponent > 0 ? Exact(n * factor) : Exact(n, factor);
}

inline double real(const Exact& x) {
  const double y = x.to_double();
  if (!std::isfinite(y) || (y == 0 && !x.is_zero())) throw std::overflow_error("overlay: statistic outside double range");
  return y;
}
} // namespace detail

struct Point {
  Exact x, y;
  template <class X, class Y> Point(X x, Y y) : x(detail::coordinate(std::move(x))), y(detail::coordinate(std::move(y))) {}
  friend bool operator==(const Point&, const Point&) = default;
};
using Ring = std::vector<Point>;
enum class Location { outside, boundary, inside };

namespace detail {
inline Point operator-(const Point& a, const Point& b) { return {a.x - b.x, a.y - b.y}; }
inline Exact cross(const Point& a, const Point& b) { return a.x * b.y - a.y * b.x; }
inline Exact orient(const Point& a, const Point& b, const Point& c) { return cross(b - a, c - a); }
inline Exact signed_area(const Ring& r) {
  Exact twice = 0;
  for (std::size_t i = 1; i + 1 < r.size(); ++i)
    twice += orient(r[0], r[i], r[i + 1]);
  return twice / 2;
}

struct Box {
  Exact xmin, ymin, xmax, ymax;
  explicit Box(const Ring& r) : xmin(r.front().x), ymin(r.front().y), xmax(xmin), ymax(ymin) {
    for (const auto& p : r) {
      xmin = std::min(xmin, p.x);
      xmax = std::max(xmax, p.x);
      ymin = std::min(ymin, p.y);
      ymax = std::max(ymax, p.y);
    }
  }
  bool overlaps(const Box& b) const { return xmax > b.xmin && b.xmax > xmin && ymax > b.ymin && b.ymax > ymin; }
};

inline bool between(const Point& a, const Point& b, const Point& p) {
  return std::min(a.x, b.x) <= p.x && p.x <= std::max(a.x, b.x) && std::min(a.y, b.y) <= p.y && p.y <= std::max(a.y, b.y);
}

inline bool intersects(const Point& a, const Point& b, const Point& c, const Point& d) {
  if (std::max(a.x, b.x) < std::min(c.x, d.x) || std::max(c.x, d.x) < std::min(a.x, b.x) ||
      std::max(a.y, b.y) < std::min(c.y, d.y) || std::max(c.y, d.y) < std::min(a.y, b.y))
    return false;
  const int s = orient(a, b, c).sign(), t = orient(a, b, d).sign();
  const int u = orient(c, d, a).sign(), v = orient(c, d, b).sign();
  return (s * t < 0 && u * v < 0) || (s == 0 && between(a, b, c)) || (t == 0 && between(a, b, d)) ||
         (u == 0 && between(c, d, a)) || (v == 0 && between(c, d, b));
}

inline void simple(Ring& r) {
  if (r.size() > 1 && r.front() == r.back()) r.pop_back();
  const auto n = r.size();
  if (n < 3) throw std::invalid_argument("overlay: ring needs three distinct vertices");
  for (std::size_t i = 0; i < n; ++i) {
    const auto& a = r[i];
    const auto& b = r[(i + 1) % n];
    const auto& c = r[(i + 2) % n];
    if (a == b || (orient(a, b, c).is_zero() && !between(a, c, b)))
      throw std::invalid_argument("overlay: empty or reversing edge");
    for (std::size_t j = i + 2; j < n; ++j) {
      if (i == 0 && j + 1 == n) continue;
      if (intersects(a, b, r[j], r[(j + 1) % n])) throw std::invalid_argument("overlay: self-intersecting ring");
    }
  }
  if (signed_area(r).is_zero()) throw std::invalid_argument("overlay: degenerate ring");
}

inline bool touch(const Ring& a, const Ring& b) {
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      if (intersects(a[i], a[(i + 1) % a.size()], b[j], b[(j + 1) % b.size()])) return true;
  return false;
}

inline Location locate(const Ring& r, const Point& p) {
  bool in = false;
  for (std::size_t i = 0; i < r.size(); ++i) {
    const auto& a = r[i];
    const auto& b = r[(i + 1) % r.size()];
    const int s = orient(a, b, p).sign();
    if (s == 0 && between(a, b, p)) return Location::boundary;
    if ((a.y > p.y) != (b.y > p.y) && (s > 0) == (b.y > a.y)) in = !in;
  }
  return in ? Location::inside : Location::outside;
}

// Sutherland–Hodgman for convex CCW rings. Keep points on the clip line,
// inserting new points only at strict crossings to avoid duplicate edges.
inline Ring clip(Ring subject, const Ring& window) {
  Ring out;
  for (std::size_t i = 0; i < window.size() && subject.size() >= 3; ++i) {
    const auto& a = window[i];
    const auto& b = window[(i + 1) % window.size()];
    out.clear();
    const Point* prev = &subject.back();
    Exact from = orient(a, b, *prev);
    for (const auto& p : subject) {
      auto to = orient(a, b, p);
      if (from.sign() * to.sign() < 0) {
        const auto t = from / (from - to);
        out.emplace_back(prev->x + t * (p.x - prev->x), prev->y + t * (p.y - prev->y));
      }
      if (to.sign() >= 0) out.push_back(p);
      prev = &p;
      from = std::move(to);
    }
    subject.swap(out);
  }
  return subject;
}

struct Piece {
  Ring ring;
  Box bounds;
  int sign;
  Piece(Ring r, int s) : ring(std::move(r)), bounds(ring), sign(s) {}
};

// A ring equals the signed sum of triangles in the fan from vertex zero.
// Internal diagonals cancel even when a triangle leaves a concave shell.
// Convex rings already form a single clip window.
inline void decompose(const Ring& input, int weight, std::vector<Piece>& pieces) {
  Ring r = input;
  if (signed_area(r).sign() < 0) std::reverse(r.begin(), r.end());
  bool convex = true;
  for (std::size_t i = 0; i < r.size(); ++i)
    if (orient(r[i], r[(i + 1) % r.size()], r[(i + 2) % r.size()]).sign() < 0) {
      convex = false;
      break;
    }
  if (convex) {
    pieces.emplace_back(std::move(r), weight);
    return;
  }
  for (std::size_t i = 1; i + 1 < r.size(); ++i) {
    const int s = orient(r.front(), r[i], r[i + 1]).sign();
    if (s > 0) pieces.emplace_back(Ring{r.front(), r[i], r[i + 1]}, weight);
    if (s < 0) pieces.emplace_back(Ring{r.front(), r[i + 1], r[i]}, -weight);
  }
}

inline Exact covered(const std::vector<Piece>& pieces, const Ring& window, const Box& bounds) {
  Exact area = 0;
  for (const auto& p : pieces)
    if (p.bounds.overlaps(bounds)) area += p.sign * signed_area(clip(p.ring, window));
  return area;
}
} // namespace detail

class Polygon {
public:
  explicit Polygon(Ring shell, std::vector<Ring> holes = {}) : shell_(std::move(shell)), holes_(std::move(holes)) {
    detail::simple(shell_);
    area_ = abs(detail::signed_area(shell_));
    detail::decompose(shell_, 1, pieces_);
    for (std::size_t i = 0; i < holes_.size(); ++i) {
      auto& h = holes_[i];
      detail::simple(h);
      if (detail::touch(shell_, h) || detail::locate(shell_, h.front()) != Location::inside)
        throw std::invalid_argument("overlay: hole must lie strictly inside shell");
      for (std::size_t j = 0; j < i; ++j) {
        const auto& other = holes_[j];
        if (detail::touch(h, other) || detail::locate(h, other.front()) != Location::outside ||
            detail::locate(other, h.front()) != Location::outside)
          throw std::invalid_argument("overlay: touching, overlapping or nested holes");
      }
      area_ -= abs(detail::signed_area(h));
      detail::decompose(h, -1, pieces_);
    }
  }
  const Ring& shell() const { return shell_; }
  const std::vector<Ring>& holes() const { return holes_; }
  const Exact& area() const { return area_; }

  Location locate(const Point& p) const {
    const auto outer = detail::locate(shell_, p);
    if (outer != Location::inside) return outer;
    for (const auto& h : holes_) {
      const auto loc = detail::locate(h, p);
      if (loc == Location::boundary) return loc;
      if (loc == Location::inside) return Location::outside;
    }
    return Location::inside;
  }

private:
  Ring shell_;
  std::vector<Ring> holes_;
  std::vector<detail::Piece> pieces_;
  Exact area_;
  friend class Region;
  friend class Grid;
  friend Exact intersection_area(const Polygon&, const Polygon&);
};

inline Exact intersection_area(const Polygon& a, const Polygon& b) {
  Exact sum = 0;
  for (const auto& p : b.pieces_)
    sum += p.sign * detail::covered(a.pieces_, p.ring, p.bounds);
  return sum;
}

class Region {
public:
  explicit Region(std::vector<Polygon> parts, std::string frame = {})
      : parts_(std::move(parts)), frame_(std::move(frame)) {
    if (parts_.empty()) throw std::invalid_argument("overlay: empty region");
    for (std::size_t i = 0; i < parts_.size(); ++i) {
      area_ += parts_[i].area();
      for (std::size_t j = 0; j < i; ++j)
        if (!intersection_area(parts_[i], parts_[j]).is_zero())
          throw std::invalid_argument("overlay: region components overlap in area");
    }
  }

  const Exact& area() const { return area_; }
  const std::string& frame() const { return frame_; }
  const std::vector<Polygon>& parts() const { return parts_; }

private:
  std::vector<Polygon> parts_;
  std::string frame_;
  Exact area_;
  Exact inside(const Ring& convex_ccw) const {
    const detail::Box box(convex_ccw);
    Exact area = 0;
    for (const auto& p : parts_)
      area += detail::covered(p.pieces_, convex_ccw, box);
    return area;
  }
  friend class Plan;
  friend class Grid;
};

inline Exact intersection_area(const Region& a, const Region& b) {
  if (a.frame() != b.frame()) throw std::invalid_argument("overlay: incompatible coordinate frames");
  Exact sum = 0;
  for (const auto& p : a.parts())
    for (const auto& q : b.parts())
      sum += intersection_area(p, q);
  return sum;
}
} // namespace geography::overlay

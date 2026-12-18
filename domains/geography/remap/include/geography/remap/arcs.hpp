#pragma once
// Convex spherical footprints. Sides follow the shorter great-circle arc.
// The same solid angles apply to a geographic sphere or the celestial sky.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::swath {
struct Point {
  double longitude, latitude;
}; // degrees

namespace detail {
inline constexpr long double rad = std::numbers::pi_v<long double> / 180;
inline constexpr long double tolerance = std::max(2e-16L, 32 * std::numeric_limits<long double>::epsilon());

struct Ray {
  long double x = 0, y = 0, z = 0;
  Ray operator+(Ray b) const { return {x + b.x, y + b.y, z + b.z}; }
  Ray operator-(Ray b) const { return {x - b.x, y - b.y, z - b.z}; }
  Ray operator*(long double a) const { return {x * a, y * a, z * a}; }
};
inline long double dot(Ray a, Ray b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Ray cross(Ray a, Ray b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline long double length(Ray a) { return std::sqrt(dot(a, a)); }
inline Ray unit(Ray a) {
  long double q = length(a);
  if (!(q > tolerance)) throw std::invalid_argument("degenerate or antipodal spherical edge");
  return a * (1 / q);
}
inline Ray ray(Point pt) {
  if (!(std::isfinite(pt.longitude) && pt.latitude >= -90 && pt.latitude <= 90))
    throw std::invalid_argument("invalid spherical coordinates");
  long double p = rad * std::remainder(pt.longitude, 360.), t = rad * pt.latitude;
  return {std::cos(t) * std::cos(p), std::cos(t) * std::sin(p), std::sin(t)};
}
using Ring = std::vector<Ray>;
struct Plane {
  Ray origin, normal;
  // Subtract a nearby endpoint before the dot product. This reduces
  // cancellation when the edge length is small relative to the radius.
  long double side(Ray v) const {
    long double d = dot(normal, v - origin);
    return std::abs(d) <= tolerance ? 0 : d;
  }
};
inline Ray center(const Ring& v) {
  Ray sum{};
  for (auto q : v)
    sum = sum + q;
  return unit(sum);
}
inline long double area(const Ring& v) {
  if (v.size() < 3) return 0;
  // Signed triangle fan about the interior. For small triangles compute
  // the determinant using edge differences to retain the solid angle.
  Ray c = center(v), a = v.back();
  long double total = 0;
  for (auto b : v) {
    long double triple = dot(c, cross(a - c, b - c));
    total += 2 * std::atan2(triple, 1 + dot(c, a) + dot(a, b) + dot(b, c));
    a = b;
  }
  return std::abs(total);
}
inline void append(Ring& v, Ray a) {
  if (v.empty() || length(a - v.back()) > tolerance) v.push_back(a);
}
inline void close(Ring& v) {
  if (v.size() > 1 && length(v.front() - v.back()) <= tolerance) v.pop_back();
  if (v.size() < 3) v.clear();
}
struct Halves {
  Ring inside, outside;
};
inline Halves split(const Ring& v, const Plane& edge) {
  Halves out;
  if (v.empty()) return out;
  Ray a = v.back();
  long double da = edge.side(a);
  for (auto b : v) {
    long double db = edge.side(b);
    if ((da < 0 && db > 0) || (da > 0 && db < 0)) {
      // The chord crossing and the arc crossing lie on one ray.
      long double t = std::abs(da) / (std::abs(da) + std::abs(db));
      Ray q = unit(a + (b - a) * t);
      append(out.inside, q);
      append(out.outside, q);
    }
    if (db >= 0) append(out.inside, b);
    if (db <= 0) append(out.outside, b);
    a = b;
    da = db;
  }
  close(out.inside);
  close(out.outside);
  return out;
}
} // namespace detail

class Polygon {
  detail::Ring ring_;
  std::vector<detail::Plane> edges_;
  long double omega_;

public:
  // Strictly convex, in boundary order, either orientation. A positive
  // dot product with the normalized vertex mean bounds the footprint
  // to a single open hemisphere, including its arc interiors.
  explicit Polygon(std::vector<Point> points) {
    using namespace detail;
    const auto n = points.size();
    if (n < 3) throw std::invalid_argument("a footprint needs three corners");
    for (Point p : points)
      ring_.push_back(ray(p));
    auto mid = center(ring_);
    for (auto q : ring_)
      if (dot(mid, q) <= tolerance) throw std::invalid_argument("footprint extends past its hemisphere");
    for (std::size_t i = 0; i < n; ++i) {
      auto a = ring_[i], b = ring_[(i + 1) % n];
      Plane e{a, unit(cross(a, b - a))};
      if (e.side(mid) < 0) e.normal = e.normal * (-1);
      for (std::size_t j = 0; j < n; ++j)
        if (j != i && j != (i + 1) % n && e.side(ring_[j]) <= 0)
          throw std::invalid_argument("unordered or nonconvex footprint");
      edges_.push_back(e);
    }
    omega_ = area(ring_);
    if (!(omega_ > 0 && omega_ < 2 * std::numbers::pi_v<long double>))
      throw std::invalid_argument("invalid footprint area");
  }
  [[nodiscard]] long double solid_angle() const { return omega_; }
  [[nodiscard]] bool contains(Point p) const {
    auto v = detail::ray(p);
    for (auto& edge : edges_)
      if (edge.side(v) < 0) return false;
    return true;
  }
  const detail::Ring& rays() const { return ring_; }
  std::span<const detail::Plane> planes() const { return edges_; }
};

inline long double intersection(const Polygon& a, const Polygon& b) {
  auto region = a.rays();
  for (auto& e : b.planes()) {
    region = detail::split(region, e).inside;
    if (region.empty()) return 0;
  }
  return detail::area(region);
}
} // namespace geography::swath

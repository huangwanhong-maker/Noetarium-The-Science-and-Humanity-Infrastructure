#pragma once
// Rectilinear geographic cells with edges along parallels and meridians.
// Degrees east from an unwrapped western edge, degrees north from the
// southern edge. Height is zero relative to the reference ellipsoid.

#include <geodesy/figure/ellipsoid.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace geography::remap {
using geodesy::figure::Ellipsoid;
using Field = std::vector<double>;

namespace detail {
inline constexpr long double rad = std::numbers::pi_v<long double> / 180.L;
inline double positive(long double x) {
  double y = static_cast<double>(x);
  if (!(y > 0 && std::isfinite(y))) throw std::overflow_error("unrepresentable geographic extent");
  return y;
}
inline double finite(long double x) {
  double v = static_cast<double>(x);
  if (!std::isfinite(v)) throw std::overflow_error("geographic remapping overflow");
  return v;
}
inline void edges(const Field& a) {
  if (a.size() < 2) throw std::invalid_argument("geographic axis needs two edges");
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!std::isfinite(a[i]) || (i && a[i] <= a[i - 1])) throw std::invalid_argument("geographic edges must increase");
}
} // namespace detail

class Grid {
  Field lon_, lat_;

public:
  Grid(Field longitude, Field latitude) : lon_(std::move(longitude)), lat_(std::move(latitude)) {
    detail::edges(lon_);
    detail::edges(lat_);
    if (lat_.front() < -90 || lat_.back() > 90 || lon_.back() - lon_.front() > 360 ||
        rows() > Field{}.max_size() / columns())
      throw std::invalid_argument("invalid geographical extent or size");
  }
  std::size_t columns() const { return lon_.size() - 1; }
  std::size_t rows() const { return lat_.size() - 1; }
  std::size_t size() const { return rows() * columns(); }
  bool cyclic() const { return lon_.back() - lon_.front() == 360; }
  const Field& longitude() const { return lon_; }
  const Field& latitude() const { return lat_; }
};

// Equal-area ordinate on an oblate ellipsoid. Divide physical area by
// a² before working with moments. Taking a definite difference directly
// avoids subtracting nearly equal sine values next to the pole.
class Metric {
  long double e2_, a2_;
  long double radians(long double angle) const { return detail::rad * angle; }

public:
  explicit Metric(const Ellipsoid& ellipsoid = Ellipsoid::wgs84())
      : e2_(ellipsoid.e2()), a2_(static_cast<long double>(ellipsoid.a()) * ellipsoid.a()) {
    if (!(e2_ >= 0 && e2_ < 1 && a2_ > 0 && std::isfinite(a2_)))
      throw std::invalid_argument("invalid remapping ellipsoid");
  }
  long double radius_squared() const { return a2_; }
  long double band(long double south, long double north) const {
    if (!(south >= -90 && north <= 90 && south <= north)) throw std::invalid_argument("invalid latitude band");
    if (north == south) return 0;
    long double middle = (south + north) * .5L;
    long double ds = 2 * std::sin(radians((north - south) * .5L)) * std::sin(radians(90 - std::abs(middle)));
    if (e2_ == 0) return ds;
    long double a = std::sin(radians(south)), b = std::sin(radians(north)), e = std::sqrt(e2_);
    long double rational = (1 + e2_ * a * b) / ((1 - e2_ * a * a) * (1 - e2_ * b * b));
    return (1 - e2_) * .5L * (ds * rational + std::atanh(e * ds / (1 - e2_ * a * b)) / e);
  }
  long double ordinate(double latitude) const { return latitude < 0 ? -band(latitude, 0) : band(0, latitude); }
  double area(double west, double east, double south, double north) const {
    if (!(east > west && east - west <= 360 && north > south)) throw std::invalid_argument("invalid geographic rectangle");
    return detail::positive(a2_ * radians(static_cast<long double>(east) - west) * band(south, north));
  }
};

namespace detail {
struct Part {
  std::size_t source;
  double width, offset; // overlap width and centroid minus source centre in equal-area axes
};
using Parts = std::vector<std::vector<Part>>;

// Keep two one-dimensional sparse overlaps. A longitude pair can have
// two pieces across the seam. Merge their first moments before application.
inline Parts intersections(const Field& from, const Field& to, const Metric& m, bool longitude) {
  Parts links(to.size() - 1);
  auto width = [&](long double lo, long double hi) { return longitude ? (hi - lo) * rad : m.band(lo, hi); };
  for (int wrap = longitude ? -1 : 0; wrap <= (longitude ? 1 : 0); ++wrap) {
    long double shift = 0;
    if (longitude) shift = std::remainder(static_cast<long double>(from.front()) - to.front(), 360.L) + 360.L * wrap;
    auto src = [&](std::size_t i) -> long double {
      return longitude ? (static_cast<long double>(from[i]) - from.front()) + shift : from[i];
    };
    auto dst = [&](std::size_t i) -> long double {
      return longitude ? static_cast<long double>(to[i]) - to.front() : to[i];
    };
    std::size_t i = 0, j = 0;
    while (i + 1 < from.size() && j + 1 < to.size()) {
      long double west = src(i), east = src(i + 1), a = dst(j), b = dst(j + 1), lo = std::max(west, a),
                  hi = std::min(east, b);
      if (hi > lo) {
        long double overlap = width(lo, hi);
        long double offset = .5L * (width(west, lo) - width(hi, east));
        links[j].push_back({i, positive(overlap), finite(offset)});
      }
      if (east <= b) ++i;
      if (b <= east) ++j;
    }
  }
  if (longitude)
    for (auto& parts : links) {
      if (parts.size() < 2 || parts.front().source != parts.back().source) continue;
      auto& u = parts.front();
      auto z = parts.back();
      u.offset = (u.offset * u.width + z.offset * z.width) / (u.width + z.width);
      u.width += z.width;
      parts.pop_back();
    }
  return links;
}
} // namespace detail

struct Intersection {
  std::size_t source;
  double area, dx, dy; // m², radian and dimensionless ordinate offsets
};

class Plan {
  Grid from_, to_;
  Metric metric_;
  detail::Parts x_, y_;
  Field lon_width_, lat_width_, to_lon_, to_lat_;

  void widths(const Grid& g, Field& lon, Field& lat) {
    for (std::size_t i = 0; i < g.columns(); ++i)
      lon.push_back(detail::positive((static_cast<long double>(g.longitude()[i + 1]) - g.longitude()[i]) * detail::rad));
    for (std::size_t j = 0; j < g.rows(); ++j)
      lat.push_back(detail::positive(metric_.band(g.latitude()[j], g.latitude()[j + 1])));
  }

  double area(std::size_t i, const Field& lon, const Field& lat) const {
    if (i >= lon.size() * lat.size()) throw std::out_of_range("remap cell outside grid");
    return detail::positive(metric_.radius_squared() * lon[i % lon.size()] * lat[i / lon.size()]);
  }

public:
  Plan(Grid source, Grid target, const Ellipsoid& ellipsoid = Ellipsoid::wgs84())
      : from_(std::move(source)), to_(std::move(target)), metric_(ellipsoid),
        x_(detail::intersections(from_.longitude(), to_.longitude(), metric_, true)),
        y_(detail::intersections(from_.latitude(), to_.latitude(), metric_, false)) {
    widths(from_, lon_width_, lat_width_);
    widths(to_, to_lon_, to_lat_);
  }
  const Grid& source() const { return from_; }
  const Grid& target() const { return to_; }
  const Metric& metric() const { return metric_; }
  double source_area(std::size_t i) const { return area(i, lon_width_, lat_width_); }
  double target_area(std::size_t i) const { return area(i, to_lon_, to_lat_); }
  double width(std::size_t column) const { return lon_width_.at(column); }
  double height(std::size_t row) const { return lat_width_.at(row); }

  template <class Function> void intersections(std::size_t destination, Function visit) const {
    if (destination >= to_.size()) throw std::out_of_range("remap destination outside grid");
    for (auto y : y_[destination / to_.columns()])
      for (auto x : x_[destination % to_.columns()])
        visit(Intersection{y.source * from_.columns() + x.source,
                           detail::positive(metric_.radius_squared() * x.width * y.width), x.offset, y.offset});
  }
};
} // namespace geography::remap

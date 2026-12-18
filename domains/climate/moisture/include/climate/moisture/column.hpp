// Water-vapor transport in an explicit pressure slab. SI units throughout.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace climate::moisture {
inline constexpr double gravity = 9.80665, earth_radius = 6371000.;
struct Location {
  double latitude, longitude;
}; // degrees, east positive
struct Vector {
  double east = 0, north = 0;
  double magnitude() const { return std::hypot(east, north); }
  // Positive in the specified direction of travel, clockwise from north.
  double along(double degrees) const {
    if (!std::isfinite(degrees)) throw std::invalid_argument("moisture: invalid bearing");
    const auto angle = std::remainder(degrees, 360.) * (std::numbers::pi / 180.);
    return east * std::sin(angle) + north * std::cos(angle);
  }
};
struct Reading {
  double pressure, humidity; // Pa, specific humidity kg/kg of moist air
  Vector wind;               // m/s toward east and north
  Location location{0, 0};
  double seconds = 0; // relative to any common time origin
};
using Sounding = std::vector<Reading>;

struct Layer {
  double bottom, top, max_gap; // Pa, strictly decreasing with height
};
struct Coverage {
  double missing_bottom = 0, missing_top = 0, skipped = 0; // Pa within requested interval
  double widest = 0;                                       // full width of widest intersecting sampling interval
  double fraction = 0;
  bool complete() const { return missing_bottom == 0 && missing_top == 0 && skipped == 0; }
};

namespace detail {
inline void require(bool ok, const char* text) {
  if (!ok) throw std::invalid_argument(text);
}
inline double checked(double value) {
  if (!std::isfinite(value)) throw std::overflow_error("moisture: non-finite calculation");
  return value;
}
inline void valid(Location x) {
  require(std::abs(x.latitude) <= 90 && std::abs(x.longitude) <= 180, "moisture: invalid position");
}
inline void valid(Vector v) { require(std::isfinite(v.east) && std::isfinite(v.north), "moisture: invalid vector"); }
inline void valid(Layer layer) {
  require(std::isfinite(layer.bottom) && layer.bottom > layer.top && layer.top > 0 && layer.max_gap > 0 &&
              std::isfinite(layer.max_gap),
          "moisture: invalid pressure layer");
}
inline void valid(const Reading& r) {
  require(std::isfinite(r.pressure) && r.pressure > 0 && r.humidity >= 0 && r.humidity < 1 && std::isfinite(r.seconds),
          "moisture: invalid sounding level");
  valid(r.wind);
  valid(r.location);
}

using Triple = std::array<double, 3>;
inline double dot(Triple a, Triple b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
struct Frame {
  Triple radial, east, north;
  explicit Frame(Location p) {
    valid(p);
    constexpr double rad = std::numbers::pi / 180;
    auto lat = p.latitude * rad, lon = p.longitude * rad;
    const auto c = std::cos(lat), s = std::sin(lat), a = std::cos(lon), b = std::sin(lon);
    radial = {c * a, c * b, s};
    east = {-b, a, 0};
    north = {-s * a, -s * b, c};
  }
};
} // namespace detail

// Geodesic normal coordinates and wind parallel transported along the
// shortest great circle to the common center. Only the near hemisphere.
struct Local {
  Vector displacement; // m in the tangent plane
  Vector wind;
};
namespace detail {
inline Local local(const Frame& o, Location location, Vector v) {
  valid(v);
  const Frame p(location);
  const auto z = dot(p.radial, o.radial);
  require(z > 1e-12, "moisture: beyond local hemisphere");
  const auto x = dot(p.radial, o.east), y = dot(p.radial, o.north);
  const auto r = std::hypot(x, y);
  const auto factor = earth_radius * (r > 0 ? std::atan2(r, z) / r : 1.);
  Triple w{};
  for (int i = 0; i < 3; ++i)
    w[i] = p.east[i] * v.east + p.north[i] * v.north;
  // v' = v -(v.o)/(1+p.o) (p+o) preserves tangency and norm.
  const auto turn = dot(w, o.radial) / (1 + z);
  return {{x * factor, y * factor}, {checked(dot(w, o.east) - turn * x), checked(dot(w, o.north) - turn * y)}};
}
} // namespace detail

inline Local local(Location center, Location point, Vector wind) {
  return detail::local(detail::Frame(center), point, wind);
}

// Omit unavailable observations before calling. No extrapolation or
// silent normalization by the covered fraction.
inline Coverage inspect(std::span<const Reading> profile, Layer layer) {
  detail::valid(layer);
  detail::require(profile.size() >= 2, "moisture: need at least two levels");
  detail::valid(profile.front());
  detail::valid(profile.back());
  const auto [bottom, top, limit] = layer;
  Coverage c;
  c.missing_bottom = bottom - std::clamp(profile.front().pressure, top, bottom);
  c.missing_top = std::clamp(profile.back().pressure, top, bottom) - top;
  for (std::size_t j = 0; j < profile.size(); ++j) {
    detail::valid(profile[j]);
    if (!j) continue;
    const auto p = profile[j - 1].pressure, q = profile[j].pressure;
    detail::require(p > q, "moisture: pressure must decrease strictly");
    auto overlap = std::min(bottom, p) - std::max(top, q);
    if (overlap <= 0) continue;
    c.widest = std::max(c.widest, p - q);
    if (p - q > limit) c.skipped += overlap;
  }
  c.fraction = std::clamp(1 - (c.missing_bottom + c.missing_top + c.skipped) / (bottom - top), 0., 1.);
  return c;
}
namespace detail {
inline void supported(std::span<const Reading> profile, Layer layer) {
  if (!inspect(profile, layer).complete()) throw std::domain_error("moisture: incomplete pressure support");
}
struct Node {
  double pressure, humidity;
  Vector wind, displacement;
  double seconds;
};
inline Node map(const Reading& r, const std::optional<Frame>& origin) {
  auto [offset, wind] = origin ? local(*origin, r.location, r.wind) : Local{{}, r.wind};
  return {r.pressure, r.humidity, wind, offset, r.seconds};
}
inline Node interpolate(const Node& a, const Node& b, double p) {
  auto fraction = (a.pressure - p) / (a.pressure - b.pressure);
  auto mix = [&](double u, double v) { return std::lerp(u, v, fraction); };
  auto vector = [&](Vector u, Vector v) { return Vector{mix(u.east, v.east), mix(u.north, v.north)}; };
  return {p, mix(a.humidity, b.humidity), vector(a.wind, b.wind), vector(a.displacement, b.displacement),
          mix(a.seconds, b.seconds)};
}
} // namespace detail

struct Column {
  double water = 0; // kg m^-2, numerically mm of water
  Vector transport; // kg m^-1 s^-1
  std::optional<Vector> effective_wind;
  std::optional<double> wind_spread; // moisture-weighted RMS vector departure, m/s
};

// Linear interpolation of q and u,v separately in pressure. Two-node
// Gauss quadrature integrates q, q*u and q*|u|^2 exactly on each piece.
inline Column integrate(std::span<const Reading> profile, Layer layer, std::optional<Location> center = {}) {
  detail::supported(profile, layer);
  std::optional<detail::Frame> origin;
  if (center) origin.emplace(*center);
  Column out;
  Vector mean;
  double m2 = 0;
  constexpr auto offset = .5 / std::numbers::sqrt3;
  for (std::size_t j = 1; j < profile.size(); ++j) {
    const auto hi = std::min(profile[j - 1].pressure, layer.bottom);
    const auto lo = std::max(profile[j].pressure, layer.top);
    if (hi <= lo) continue;
    auto a = detail::map(profile[j - 1], origin), b = detail::map(profile[j], origin);
    for (double v : {.5 - offset, .5 + offset}) {
      auto sample = detail::interpolate(a, b, std::lerp(lo, hi, v));
      const auto w = (hi - lo) / (2 * gravity) * sample.humidity;
      if (w == 0) continue;
      const auto old = out.water;
      out.water = detail::checked(old + w);
      const auto f = w / out.water;
      const auto [u, n] = sample.wind;
      out.transport.east = detail::checked(out.transport.east + w * u);
      out.transport.north = detail::checked(out.transport.north + w * n);
      const auto x = u - mean.east, y = n - mean.north;
      m2 = detail::checked(m2 + f * old * (x * x + y * y));
      mean.east += f * x;
      mean.north += f * y;
    }
  }
  if (out.water > 0) {
    out.effective_wind = mean;
    out.wind_spread = detail::checked(std::sqrt(m2 / out.water));
  }
  return out;
}
} // namespace climate::moisture

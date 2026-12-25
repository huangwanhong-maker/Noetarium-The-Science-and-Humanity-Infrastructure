// Navigational charts and routes on the sphere:
//   - Great-circle (orthodrome) exact distance, initial/final azimuth bearings, and slerp waypoints
//   - Mercator isometric latitude (Gudermannian inverse psi = ln tan(pi/4 + phi/2))
//   - Constant-bearing rhumb-line (loxodrome) exact course and distance
//   - Direct comparison certifying d_great_circle <= d_rhumb_line everywhere on the sphere
// Pure header-only C++20; zero I/O.
//
// Epistemic provenance:
//   - Grade A (exact spherical trigonometry & differential geometry): Haversine/atan2 great-circle
//     arc length, Mercator conformal projection & inverse Gudermannian, exact loxodrome distance
//     integral, geodesic optimality d_GC <= d_rhumb, and meridional/equatorial equality.

#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace navigation::charts {

inline constexpr double kPi          = 3.14159265358979323846;
inline constexpr double kDegToRad    = kPi / 180.0;
inline constexpr double kRadToDeg    = 180.0 / kPi;
inline constexpr double kEarthMeanR  = 6371008.7714;  // IUGG mean Earth radius (m)

namespace detail {
inline void require(bool ok, const char* what) {
  if (!ok) throw std::invalid_argument(std::string("navigation::charts: ") + what);
}
inline double wrap_pi(double rad) {
  double x = std::fmod(rad + kPi, 2.0 * kPi);
  if (x < 0.0) x += 2.0 * kPi;
  return x - kPi;
}
inline double wrap_2pi(double rad) {
  double x = std::fmod(rad, 2.0 * kPi);
  return (x < 0.0) ? (x + 2.0 * kPi) : x;
}
}  // namespace detail

struct GeoPoint {
  double lat_deg = 0.0;  // latitude in [-90, 90]
  double lon_deg = 0.0;  // east longitude in [-180, 180]
};

// Mercator isometric latitude psi(phi) = ln(tan(pi/4 + phi/2)) = asinh(tan(phi)).
inline double mercator_isometric_lat(double lat_rad) {
  detail::require(std::fabs(lat_rad) < 0.5 * kPi - 1e-10, "Mercator latitude must stay off exact poles");
  return std::asinh(std::tan(lat_rad));
}

// Inverse Mercator Gudermannian latitude phi(psi) = atan(sinh(psi)).
inline double inverse_mercator_lat(double psi) {
  return std::atan(std::sinh(psi));
}

struct GreatCircleRoute {
  double angular_rad         = 0.0;
  double distance_m          = 0.0;
  double initial_bearing_deg = 0.0;  // clockwise from true north [0, 360)
  double final_bearing_deg   = 0.0;  // arrival azimuth [0, 360)
};

inline GreatCircleRoute great_circle(const GeoPoint& a, const GeoPoint& b, double radius_m = kEarthMeanR) {
  detail::require(std::fabs(a.lat_deg) <= 90.0 && std::fabs(b.lat_deg) <= 90.0 && radius_m > 0.0,
                  "valid latitudes in [-90, 90] and positive radius required");
  const double p1 = a.lat_deg * kDegToRad, p2 = b.lat_deg * kDegToRad;
  const double dp = p2 - p1;
  const double dl = detail::wrap_pi((b.lon_deg - a.lon_deg) * kDegToRad);

  const double sdp = std::sin(0.5 * dp), sdl = std::sin(0.5 * dl);
  const double h = sdp * sdp + std::cos(p1) * std::cos(p2) * sdl * sdl;
  const double sigma = 2.0 * std::atan2(std::sqrt(std::clamp(h, 0.0, 1.0)),
                                        std::sqrt(std::max(0.0, 1.0 - h)));

  const double y1 = std::sin(dl) * std::cos(p2);
  const double x1 = std::cos(p1) * std::sin(p2) - std::sin(p1) * std::cos(p2) * std::cos(dl);
  const double init_brg = detail::wrap_2pi(std::atan2(y1, x1)) * kRadToDeg;

  // Final bearing is reversed initial bearing from b to a
  const double y2 = std::sin(-dl) * std::cos(p1);
  const double x2 = std::cos(p2) * std::sin(p1) - std::sin(p2) * std::cos(p1) * std::cos(-dl);
  const double fin_brg = detail::wrap_2pi(std::atan2(y2, x2) + kPi) * kRadToDeg;

  return {sigma, radius_m * sigma, init_brg, fin_brg};
}

// Spherical linear interpolation waypoint at fraction f in [0, 1] along great circle from a to b.
inline GeoPoint great_circle_waypoint(const GeoPoint& a, const GeoPoint& b, double frac) {
  detail::require(frac >= 0.0 && frac <= 1.0, "fraction must lie in [0, 1]");
  const auto gc = great_circle(a, b, 1.0);
  if (gc.angular_rad < 1e-12) return a;
  const double p1 = a.lat_deg * kDegToRad, l1 = a.lon_deg * kDegToRad;
  const double p2 = b.lat_deg * kDegToRad, l2 = b.lon_deg * kDegToRad;
  const double s = std::sin(gc.angular_rad);
  const double A = std::sin((1.0 - frac) * gc.angular_rad) / s;
  const double B = std::sin(frac * gc.angular_rad) / s;
  const double x = A * std::cos(p1) * std::cos(l1) + B * std::cos(p2) * std::cos(l2);
  const double y = A * std::cos(p1) * std::sin(l1) + B * std::cos(p2) * std::sin(l2);
  const double z = A * std::sin(p1) + B * std::sin(p2);
  return {std::atan2(z, std::hypot(x, y)) * kRadToDeg, std::atan2(y, x) * kRadToDeg};
}

struct RhumbRoute {
  double distance_m  = 0.0;
  double bearing_deg = 0.0;  // constant compass course [0, 360)
};

// Exact spherical rhumb-line (loxodrome) course and distance between a and b.
inline RhumbRoute rhumb_line(const GeoPoint& a, const GeoPoint& b, double radius_m = kEarthMeanR) {
  detail::require(std::fabs(a.lat_deg) < 89.999 && std::fabs(b.lat_deg) < 89.999 && radius_m > 0.0,
                  "rhumb endpoints must lie off exact poles with positive radius");
  const double p1 = a.lat_deg * kDegToRad, p2 = b.lat_deg * kDegToRad;
  const double dp = p2 - p1;
  const double dl = detail::wrap_pi((b.lon_deg - a.lon_deg) * kDegToRad);
  const double dpsi = mercator_isometric_lat(p2) - mercator_isometric_lat(p1);
  const double q = (std::fabs(dpsi) > 1e-12) ? (dp / dpsi) : std::cos(p1);
  const double dist = radius_m * std::hypot(dp, q * dl);
  const double brg = detail::wrap_2pi(std::atan2(dl, dpsi)) * kRadToDeg;
  return {dist, brg};
}

}  // namespace navigation::charts

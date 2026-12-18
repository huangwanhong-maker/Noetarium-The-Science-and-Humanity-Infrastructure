// A second estimator using flux across a great-circle polyline or closed
// convex control area. The normal component varies linearly along each arc.
#pragma once
#include <climate/moisture/column.hpp>

namespace climate::moisture {
struct Station {
  Location location;
  Vector transport; // kg m^-1 s^-1, expressed at this station
  double seconds;   // representative time on one common clock
};
struct Limits {
  double max_length; // m per leg
  double max_span;   // seconds over all stations
};
struct Leg {
  double meters;
  double start_normal, end_normal; // kg m^-1 s^-1, positive to the left
  double left, right;              // nonnegative gross flows, kg/s
};
struct Gate {
  std::vector<Leg> legs;
  double length = 0, longest = 0, span = 0;
  double left = 0, right = 0; // kg/s in each direction
  double net() const { return left - right; }
};
struct Boundary {
  Gate gate;
  bool interior_left;
  double area; // m^2
  double inflow() const { return interior_left ? gate.left : gate.right; }
  double outflow() const { return interior_left ? gate.right : gate.left; }
  double convergence() const { return detail::checked((inflow() - outflow()) / area); }
};

namespace detail {
inline Triple cross(Triple a, Triple b) {
  return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
inline Triple minus(Triple a, Triple b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline double length(Triple a) { return std::hypot(a[0], a[1], a[2]); }

inline double normal_flux(const Frame& at, Triple normal, Vector flow) {
  return checked(dot(at.east, normal) * flow.east + dot(at.north, normal) * flow.north);
}

// Integrate the positive part of the linear interpolant, resolving a
// sign crossing inside an arc rather than clipping endpoint values.
inline double positive(double a, double b) {
  if (a < b) std::swap(a, b);
  if (a <= 0) return 0;
  if (b >= 0) return .5 * a + .5 * b;
  return .5 * a / (1 - b / a);
}
inline Boundary survey(std::span<const Station> path, Limits limits, bool closed) {
  Boundary result{};
  auto& [gate, left, area] = result;
  const auto count = path.size();
  require(count >= (closed ? 3u : 2u), "moisture: insufficient boundary stations");
  require(std::isfinite(limits.max_length) && limits.max_length > 0 && std::isfinite(limits.max_span) &&
              limits.max_span >= 0,
          "moisture: invalid survey limits");
  std::vector<Frame> frames;
  Triple mean{};
  double early = path.front().seconds, late = early;
  for (auto& p : path) {
    require(std::isfinite(p.seconds), "moisture: invalid station time");
    auto& frame = frames.emplace_back(p.location);
    valid(p.transport);
    for (int j = 0; j < 3; ++j)
      mean[j] += frame.radial[j] / count;
    early = std::min(early, p.seconds);
    late = std::max(late, p.seconds);
  }
  gate.span = checked(late - early);
  if (gate.span > limits.max_span) throw std::domain_error("moisture: survey time span exceeds limit");
  if (closed)
    for (auto& frame : frames)
      require(dot(mean, frame.radial) > 1e-12, "moisture: boundary exceeds local hemisphere");
  int orientation = 0;
  for (std::size_t i = 0; i < (closed ? count : count - 1); ++i) {
    const auto j = (i + 1) % count;
    const auto a = frames[i].radial, b = frames[j].radial;
    auto normal = cross(a, minus(b, a));
    const auto r = length(normal);
    require(r > 1e-12, "moisture: coincident or antipodal vertices");
    for (double& v : normal)
      v /= r;
    const auto meters = earth_radius * std::atan2(r, dot(a, b));
    if (meters > limits.max_length) throw std::domain_error("moisture: boundary leg exceeds limit");
    if (closed) {
      // Every other vertex must be strictly on the same side of
      // each geodesic, ruling out backtracking and self-intersection.
      for (std::size_t k = 0; k < count; ++k)
        if (i != k && j != k) {
          const auto side = dot(minus(frames[k].radial, a), normal);
          if (!orientation) orientation = side > 0 ? 1 : -1;
          require(side * orientation > 1e-12, "moisture: polygon must be ordered and strictly convex");
        }
    }
    const auto start = normal_flux(frames[i], normal, path[i].transport);
    const auto end = normal_flux(frames[j], normal, path[j].transport);
    const auto l = checked(meters * positive(start, end)), h = checked(meters * positive(-start, -end));
    gate.legs.push_back({meters, start, end, l, h});
    gate.left = checked(gate.left + l);
    gate.right = checked(gate.right + h);
    gate.length += meters;
    gate.longest = std::max(gate.longest, meters);
  }
  if (!closed) return result;
  left = orientation > 0;
  area = 0;
  const auto a = frames.front().radial;
  for (std::size_t i = 1; i + 1 < count; ++i) {
    const auto b = frames[i].radial, c = frames[i + 1].radial;
    const auto volume = std::abs(dot(a, cross(minus(b, a), minus(c, a))));
    area += 2 * std::atan2(volume, 1 + dot(a, b) + dot(b, c) + dot(c, a)) * earth_radius * earth_radius;
  }
  require(area > 0, "moisture: zero enclosed area");
  return result;
}
} // namespace detail

// Traverse the stations in order. Net flow is positive to the left.
inline Gate crossing(std::span<const Station> path, Limits limits) { return detail::survey(path, limits, false).gate; }

// Omit a repeated closing vertex. Inward flow is orientation invariant.
inline Boundary enclose(std::span<const Station> polygon, Limits limits) { return detail::survey(polygon, limits, true); }
} // namespace climate::moisture

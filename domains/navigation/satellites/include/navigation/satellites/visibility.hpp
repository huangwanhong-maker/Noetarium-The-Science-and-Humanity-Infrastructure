// When a satellite is seen, and when it sees the Sun (decision 0254 of the infrastructure).
//
// A pass over a place is an interval in which the elevation stands above a mask; its ends and its culmination are roots found between samples `step` apart, so that a pass shorter than a step may be missed. An eclipse is an
// interval in which a part of the Sun's disc, or all of it, is hidden by the Earth (a sphere; the air's refraction left out).
//
// Checks: tests/check_satellites.cpp.

#pragma once

#include <cmath>
#include <vector>

#include <calx/optimisation/minimise.hpp>
#include <calx/solvers/roots.hpp>
#include <geodesy/figure/ellipsoid.hpp>
#include <geodesy/figure/local.hpp>
#include <physis/mechanics/perturbations.hpp>

namespace navigation::satellites {

struct Interval { double begin = 0, end = 0; };
// Where f(t) > 0 in [t0, t1], sampled every `step`.
template <class F>
inline std::vector<Interval> positive(F&& f, double t0, double t1, double step) {
  std::vector<Interval> out;
  double t = t0, y = f(t0);
  bool in = y > 0;
  double begin = t0;
  while (t < t1) {
    const double u = std::min(t + step, t1), z = f(u);
    if ((z > 0) != in) {
      const double x = calx::solvers::brent(f, t, u, 1e-6).x;
      if (in) out.push_back({begin, x});
      else begin = x;
      in = !in;
    }
    t = u, y = z;
  }
  if (in) out.push_back({begin, t1});
  return out;
}

struct Pass { double rise = 0, culmination = 0, set = 0, highest = 0, azimuth_rise = 0, azimuth_set = 0; };
// position(t): in the Earth's frame (ITRS), m.
template <class Position>
inline std::vector<Pass> passes(Position&& position, const geodesy::figure::Place& place, double t0, double t1, double mask, double step = 30) {
  auto look = [&](double t) { return place.look_at(position(t)); };
  std::vector<Pass> out;
  for (const auto& i : positive([&](double t) { return look(t).elevation - mask; }, t0, t1, step)) {
    // The highest of the samples, refined between its neighbours.
    double best = i.begin, most = -10;
    const int n = std::max(8, static_cast<int>((i.end - i.begin) / step) + 1);
    for (int k = 0; k <= n; k++)
      if (const double t = i.begin + (i.end - i.begin) * k / n, e = look(t).elevation; e > most) most = e, best = t;
    const double h = (i.end - i.begin) / n;
    const auto m = calx::optimisation::brent_minimise([&](double t) { return -look(t).elevation; }, std::max(i.begin, best - h), std::min(i.end, best + h), 1e-9);
    out.push_back({i.begin, m.x, i.end, look(m.x).elevation, look(i.begin).azimuth, look(i.end).azimuth});
  }
  return out;
}
// The point below, on the ellipsoid, at each instant.
template <class Position>
inline std::vector<geodesy::figure::Geodetic> ground_track(Position&& position, const std::vector<double>& instants) {
  const auto e = geodesy::figure::Ellipsoid::wgs84();
  std::vector<geodesy::figure::Geodetic> out;
  for (double t : instants) out.push_back(e.geodetic(position(t)));
  return out;
}
struct Eclipses { std::vector<Interval> any, total; };
// position(t) and sun(t) from the Earth's centre, in one frame.
template <class Position, class Sun>
inline Eclipses eclipses(Position&& position, Sun&& sun, double t0, double t1, double step = 30, double earth = 6378136.3, double sun_radius = 6.957e8) {
  // The angles between the discs' edges, which cross 0 with a slope (sunlight itself is flat at both ends).
  auto edges = [&](double t, int sign) {
    const auto r = position(t), s = sun(t);
    const std::array<double, 3> d{s[0] - r[0], s[1] - r[1], s[2] - r[2]};
    const double a = std::asin(sun_radius / physis::mechanics::norm(d)), b = std::asin(std::min(1.0, earth / physis::mechanics::norm(r)));
    return b + sign * a - std::atan2(physis::mechanics::norm(physis::mechanics::cross(r, d)), -physis::mechanics::dot(r, d));
  };
  return {positive([&](double t) { return edges(t, 1); }, t0, t1, step), positive([&](double t) { return edges(t, -1); }, t0, t1, step)};
}

}  // namespace navigation::satellites

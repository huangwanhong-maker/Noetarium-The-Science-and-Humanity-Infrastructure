// Constant-divergence spirals indexed by surface area from the apex.
#pragma once

#include <physis/geometry/rotation.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>

namespace developmental_biology::botany {
using physis::geometry::Vec3;

inline constexpr double golden_angle = 2 * std::numbers::pi * (2. - std::numbers::phi);

struct Site {
  Vec3 position, normal;
  double area_fraction, azimuth;
};

class Receptacle {
 public:
  // Disk in z = 0, spherical cap about +z, or z = height (1 - rho^2/R^2).
  static Receptacle disk(double radius) { return paraboloid(radius, 0.); }

  static Receptacle cap(double radius, double opening) {
    if (!(opening > 0. && opening <= std::numbers::pi))
      throw std::invalid_argument("cap opening must lie in (0, pi]");
    return Receptacle(radius, opening, true);
  }

  static Receptacle paraboloid(double radius, double height) {
    if (!(height >= 0. && std::isfinite(height)))
      throw std::invalid_argument("paraboloid height must be nonnegative and finite");
    return Receptacle(radius, height, false);
  }

  double area() const { return area_; }

  Site sample(double fraction, double azimuth) const {
    if (!(fraction >= 0. && fraction <= 1. && std::isfinite(azimuth)))
      throw std::invalid_argument("invalid area fraction or azimuth");
    const long double t = fraction;
    long double rho, z, nr, nz;
    if (sphere_) {
      // t = (1 - cos(theta))/(1 - cos(opening)).
      const auto u = half_sine_ * std::sqrt(t);
      nr = 2 * u * std::sqrt(std::max(0.L, 1 - u * u));
      nz = 1 - 2 * u * u;
      if (fraction == 1.) {
        nr = parameter_ == std::numbers::pi ? 0. : std::sin(parameter_);
        nz = std::cos(parameter_);
      }
      rho = radius_ * nr;
      z = radius_ * nz;
    } else {
      // s = sqrt(1 + slope^2), u = sqrt(1 + slope^2 rho^2 / R^2).
      // Solve u^3 - 1 = t (s^3 - 1) without subtracting close cubes.
      const long double u = s_ * std::cbrt(t + (1 - t) / s_ / s_ / s_);
      const long double v = std::clamp(t * factor(s_) / factor(u), 0.L, 1.L);
      const auto r = std::sqrt(v);
      rho = radius_ * r;
      z = parameter_ * (1 - v);
      nz = 1 / std::hypot(1.L, slope_ * r);
      nr = slope_ * r * nz;
    }
    const auto c = std::cos(azimuth), s = std::sin(azimuth);
    return {{double(rho * c), double(rho * s), double(z)},
            {double(nr * c), double(nr * s), double(nz)}, fraction, azimuth};
  }

  std::vector<Site> spiral(std::size_t count, double divergence = golden_angle, double phase = 0.) const {
    if (!count || count > (1ULL << 52) || !std::isfinite(divergence) || !std::isfinite(phase))
      throw std::invalid_argument("invalid spiral size or angle");
    const auto principal = [](long double x) { return std::atan2(std::sin(x), std::cos(x)); };
    const long double start = principal(phase), increment = principal(divergence);
    std::vector<Site> sites;
    sites.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
      const auto azimuth = std::remainder(start + i * increment, 2 * std::numbers::pi_v<long double>);
      sites.push_back(sample((i + .5) / count, double(azimuth)));
    }
    return sites;
  }

 private:
  // (s^3 - 1)/(s^2 - 1), continuously extended at s = 1.
  static long double factor(long double s) { return s + 1 / (s + 1); }

  Receptacle(double radius, double parameter, bool sphere)
      : radius_(radius), parameter_(parameter), sphere_(sphere) {
    if (!(radius > 0. && std::isfinite(radius)))
      throw std::invalid_argument("radius must be positive and finite");
    constexpr auto pi = std::numbers::pi_v<long double>;
    if (sphere_) {
      half_sine_ = std::sin(parameter_ / 2);
      const auto r = radius_ * half_sine_;
      area_ = double(4 * pi * r * r);
    } else {
      slope_ = 2 * parameter_ / radius_;
      s_ = std::hypot(1.L, slope_);
      area_ = double((2 * pi / 3) * radius_ * radius_ * factor(s_));
    }
    if (!(area_ > 0. && std::isfinite(area_)))
      throw std::domain_error("surface area is outside the representable range");
  }

  long double radius_, parameter_, half_sine_ = 0., slope_ = 0., s_ = 1.;
  bool sphere_;
  double area_;
};

inline std::vector<Vec3> positions(std::span<const Site> sites) {
  std::vector<Vec3> points;
  points.reserve(sites.size());
  for (const auto& site : sites) points.push_back(site.position);
  return points;
}

struct DivergenceFit {
  double divergence;       // regression slope, modulo one turn
  double circular_mean;    // adjacent increments only
  double concentration;    // mean resultant length of adjacent increments
  double rms_residual;     // unwrapped angle residual, radians
};

namespace detail {
inline Vec3 normalized_axis(const Vec3& v) {
  const auto length = physis::geometry::norm(v);
  if (!(length > 0. && std::isfinite(length))) throw std::invalid_argument("zero or invalid axial vector");
  return {v[0] / length, v[1] / length, v[2] / length};
}
} // namespace detail

// Positions in consecutive index order. Fit an intercept and a slope around
// a supplied oriented axis. The unknown phase drops out of the differences.
inline DivergenceFit fit_divergence(std::span<const Vec3> points, Vec3 axis = {0., 0., 1.}, Vec3 origin = {}) {
  using namespace physis::geometry::operators;
  using physis::geometry::cross;
  using physis::geometry::dot;
  const auto n = points.size();
  if (n < 3) throw std::invalid_argument("need at least three ordered positions");
  axis = detail::normalized_axis(axis);
  constexpr auto tol = 64 * std::numeric_limits<double>::epsilon();
  constexpr auto pi = std::numbers::pi_v<long double>;
  std::vector<long double> offsets(n);
  Vec3 previous{};
  long double c = 0., s = 0.;
  for (std::size_t i = 0; i < n; ++i) {
    // Each projection rotates through the same right angle under this cross.
    auto projection = cross(axis, detail::normalized_axis(points[i] - origin));
    if (!(physis::geometry::norm(projection) > tol))
      throw std::domain_error("axial point has unresolved azimuth");
    projection = detail::normalized_axis(projection);
    if (i > 0) {
      const double cosine = dot(previous, projection);
      const double sine = dot(axis, cross(previous, projection));
      offsets[i] = std::atan2(sine, cosine);
      c += cosine;
      s += sine;
    }
    previous = projection;
  }
  const long double mean = std::atan2(s, c);
  const long double concentration = std::hypot(c, s) / (n - 1);
  if (!(concentration > tol)) throw std::domain_error("increments have no resolved circular mean");

  // Unwrap about the estimated trend before centring the regression. The
  // residuals remain small even when the sequence spans many revolutions.
  long double sx = 0., sxy = 0., sy = 0.;
  const long double mid = (n - 1) / 2.L;
  for (std::size_t i = 0; i < n; ++i) {
    if (i) {
      const auto d = std::remainder(offsets[i] - mean, 2 * pi);
      if (std::abs(d) >= pi - tol) throw std::domain_error("ambiguous angular unwrap");
      offsets[i] = offsets[i - 1] + d;
    }
    const auto x = i - mid;
    sx += x * x;
    sxy += x * offsets[i];
    sy += offsets[i];
  }
  const auto correction = sxy / sx;
  long double error = 0.;
  for (std::size_t i = 0; i < n; ++i) {
    const auto residual = offsets[i] - sy / n - correction * (i - mid);
    error += residual * residual;
  }
  return {double(std::remainder(mean + correction, 2 * pi)), double(mean),
          double(std::min(1.L, concentration)), double(std::sqrt(error / n))};
}
} // namespace developmental_biology::botany

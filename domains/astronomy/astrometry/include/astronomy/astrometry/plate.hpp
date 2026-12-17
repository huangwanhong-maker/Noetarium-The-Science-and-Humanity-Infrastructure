// A gnomonic tangent plane (Calabretta & Greisen 2002, A&A 395, 1077) and an affine
// plate solution from identified comparison stars. Sky directions are ICRS in radians.
#pragma once

#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/linalg/qr.hpp>

namespace astronomy::astrometry {

struct Direction { double ra, dec; };
struct Tangent { double east, north; };  // slopes, radians to first order
struct Pixel { double x, y; };

namespace detail {
inline void validate(Direction d) {
  if (!std::isfinite(d.ra) || !(std::abs(d.dec) <= std::numbers::pi / 2))
    throw std::invalid_argument("astrometry: invalid ICRS direction");
}

// Rows are already divided by their measurement errors. Equilibrate the columns
// before testing rank, then return the estimates and covariance in physical units.
struct Fit {
  std::vector<double> values;
  calx::linalg::Matrix covariance;
  double chi_squared;
};
inline Fit solve(calx::linalg::Rectangular a, const std::vector<double>& b) {
  if (a.rows < a.cols) throw std::invalid_argument("astrometry: insufficient observations");
  for (double x : b)
    if (!std::isfinite(x)) throw std::invalid_argument("astrometry: non-finite measurement");
  std::vector<double> scale(a.cols);
  for (std::size_t j = 0; j < a.cols; ++j) {
    for (std::size_t i = 0; i < a.rows; ++i) scale[j] = std::hypot(scale[j], a(i, j));
    if (!std::isfinite(scale[j])) throw std::invalid_argument("astrometry: non-finite design");
    if (scale[j] == 0) throw std::domain_error("astrometry: unobservable parameter");
    for (std::size_t i = 0; i < a.rows; ++i) a(i, j) /= scale[j];
  }
  const auto f = calx::linalg::qr(std::move(a), true, 1e-12);
  if (f.rank < scale.size()) throw std::domain_error("astrometry: rank deficient design");
  auto x = calx::linalg::least_squares(f, b);
  auto cov = calx::linalg::normal_inverse(f);
  for (std::size_t j = 0; j < x.size(); ++j) {
    x[j] /= scale[j];
    for (std::size_t k = 0; k <= j; ++k) cov(k, j) = cov(j, k) = cov(j, k) / scale[j] / scale[k];
  }
  const auto y = calx::linalg::apply_qt(f, b);
  double chi2 = 0;
  for (std::size_t i = f.rank; i < y.size(); ++i) chi2 += y[i] * y[i];
  return {std::move(x), std::move(cov), chi2};
}
}  // namespace detail

inline Tangent project(Direction centre, Direction star) {
  detail::validate(centre);
  detail::validate(star);
  const double d = star.ra - centre.ra, s = std::sin(centre.dec), c = std::cos(centre.dec);
  const double x = std::cos(star.dec) * std::cos(d), z = std::sin(star.dec);
  const double w = c * x + s * z;
  if (!(w > 8 * std::numeric_limits<double>::epsilon()))
    throw std::domain_error("astrometry: star at or beyond the tangent horizon");
  return {std::cos(star.dec) * std::sin(d) / w, (c * z - s * x) / w};
}

inline Direction unproject(Direction centre, Tangent p) {
  detail::validate(centre);
  if (!std::isfinite(p.east) || !std::isfinite(p.north))
    throw std::invalid_argument("astrometry: non-finite tangent coordinates");
  const double c = std::cos(centre.dec), s = std::sin(centre.dec);
  const double x = c - s * p.north;
  const double ra = std::fmod(centre.ra + std::atan2(p.east, x), 2 * std::numbers::pi);
  return {ra < 0 ? ra + 2 * std::numbers::pi : ra, std::atan2(s + c * p.north, std::hypot(x, p.east))};
}

struct Match { Pixel pixel; Direction star; double sigma; };  // isotropic tangent error per axis

struct Plate {
  Direction centre;
  Pixel origin;
  // Each row is intercept, x slope, y slope at the pixel origin.
  std::array<double, 3> east, north;
  calx::linalg::Matrix covariance;  // same for both axes, zero cross-covariance
  double chi_squared;
  std::size_t degrees_of_freedom;

  Direction sky(Pixel p) const {
    auto at = [&](const auto& a) { return a[0] + a[1] * (p.x - origin.x) + a[2] * (p.y - origin.y); };
    return unproject(centre, {at(east), at(north)});
  }
  Pixel detector(Direction star) const {
    const auto [u, v] = project(centre, star);
    const double det = east[1] * north[2] - east[2] * north[1];
    const double scale = std::hypot(east[1], east[2]) * std::hypot(north[1], north[2]);
    if (!(std::abs(det) > 1e-12 * scale)) throw std::domain_error("astrometry: singular plate");
    return {origin.x + ((u - east[0]) * north[2] - (v - north[0]) * east[2]) / det,
            origin.y + ((v - north[0]) * east[1] - (u - east[0]) * north[1]) / det};
  }
};

inline Plate fit_plate(Direction centre, std::span<const Match> stars) {
  if (stars.size() < 3) throw std::invalid_argument("astrometry: at least three comparison stars");
  const Pixel origin = stars.front().pixel;
  calx::linalg::Rectangular a(stars.size(), 3);
  std::vector<double> east(stars.size()), north(stars.size());
  for (std::size_t i = 0; i < stars.size(); ++i) {
    const auto& [p, star, sigma] = stars[i];
    if (!(sigma > 0 && std::isfinite(sigma))) throw std::invalid_argument("astrometry: invalid plate uncertainty");
    const auto t = project(centre, star);
    a(i, 0) = 1 / sigma;
    a(i, 1) = (p.x - origin.x) / sigma;
    a(i, 2) = (p.y - origin.y) / sigma;
    east[i] = t.east / sigma;
    north[i] = t.north / sigma;
  }
  auto e = detail::solve(a, east);
  const auto n = detail::solve(std::move(a), north);
  Plate plate{centre, origin, {e.values[0], e.values[1], e.values[2]}, {n.values[0], n.values[1], n.values[2]},
              std::move(e.covariance), e.chi_squared + n.chi_squared, 2 * (stars.size() - 3)};
  plate.detector(stars.front().star);  // A full-rank detector layout can still map to a line.
  return plate;
}

}  // namespace astronomy::astrometry

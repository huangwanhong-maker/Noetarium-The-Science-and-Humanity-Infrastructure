// Moving groups in catalogue units. See astronomy/moving_groups/README.md.
#pragma once

#include <astronomy/astrometry/plate.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

namespace astronomy::moving_groups {

using astrometry::Direction; // ICRS, radians
using Vector = std::array<double, 3>;
inline constexpr double au_per_year_kms = 149597870.7 / (365.25 * 86400.);

struct Basis {
  Vector sight, east, north;
};
inline Basis basis(Direction d) {
  if (!std::isfinite(d.ra) || !(std::abs(d.dec) <= std::numbers::pi / 2))
    throw std::invalid_argument("moving groups: invalid ICRS direction");
  const double x = std::cos(d.ra), y = std::sin(d.ra), c = std::cos(d.dec), s = std::sin(d.dec);
  return {{c * x, c * y, s}, {-y, x, 0}, {-s * x, -s * y, c}};
}

struct Errors {
  double parallax, pmra, pmdec; // standard deviations in mas, mas/yr, mas/yr
  double parallax_pmra_corr = 0, parallax_pmdec_corr = 0, pmra_pmdec_corr = 0;
};
struct Radial {
  double velocity, error; // barycentric km/s, positive receding
};
struct Star {
  Direction direction;
  double parallax, pmra, pmdec; // mas, mas/yr. pmra includes cos(dec)
  Errors error;
  std::optional<Radial> radial = {};
  double known_offset = 0; // additive source-specific parallax bias in the measured catalogue
};

struct Node {
  double parallax; // latent positive parallax in mas
  double weight;   // relative prior mass
};

// A finite Gaussian population in *parallax*. Midpoint cells with weight proportional to density.
// For alternative prior shapes or distance grids supply Node pairs including cell widths/Jacobians.
inline std::vector<Node> gaussian_grid(double lower, double upper, double mean, double sigma, std::size_t cells) {
  if (!(lower > 0 && upper > lower && std::isfinite(upper) && std::isfinite(mean) && sigma > 0 && std::isfinite(sigma) &&
        cells))
    throw std::invalid_argument("moving groups: invalid parallax grid");
  std::vector<Node> grid;
  grid.reserve(cells);
  for (std::size_t j = 0; j < cells; ++j) {
    const double q = std::lerp(lower, upper, (j + .5) / cells), z = (q - mean) / sigma;
    if (q <= lower || q >= upper || (!grid.empty() && q <= grid.back().parallax))
      throw std::range_error("moving groups: grid spacing below working precision");
    const double w = std::exp(-.5 * z * z);
    if (w > 0) grid.push_back({q, w});
  }
  if (grid.empty()) throw std::range_error("moving groups: unsupported prior interval");
  return grid;
}

enum Index : std::size_t { vx, vy, vz, expansion, parallax_offset, spin_x, spin_y, spin_z, radial_offset, dimension };
using Parameters = std::array<double, dimension>;

struct Model {
  std::vector<Node> grid;
  double dispersion = .5;       // isotropic one-dimensional velocity SD, km/s
  double broad_probability = 0; // optional second kinematic component with the same mean
  double broad_dispersion = 10;
  Vector centre_pc{};                    // reference location for the reported velocity
  bool fit_expansion = false;            // km/s/pc
  double parallax_offset_sd = 0;         // residual, common to the field, mas
  double spin_sd = 0;                    // one SD per frame-spin axis, mas/yr
  double radial_offset_sd = 0;           // common spectroscopic offset, km/s
  double radial_outlier_probability = 0; // independent broadening of the radial observation alone
  double radial_outlier_sd = 20;         // additional Gaussian noise in that component, km/s
};

namespace detail {
inline double dot(const Vector& a, const Vector& b) { return std::inner_product(a.begin(), a.end(), b.begin(), 0.); }
inline double dot(const Parameters& a, const Parameters& b) {
  return std::inner_product(a.begin(), a.end(), b.begin(), 0.);
}
inline bool positive(double v) { return v > 0 && std::isfinite(v); }
inline bool nonnegative(double v) { return v >= 0 && std::isfinite(v); }
inline double finite(long double v) {
  const double result = static_cast<double>(v);
  if (!std::isfinite(result)) throw std::overflow_error("moving groups: non-finite calculation");
  return result;
}
inline void validate(const Parameters& p, const Vector& centre) {
  for (double x : p)
    if (!std::isfinite(x)) throw std::invalid_argument("moving groups: non-finite parameter");
  for (double x : centre)
    if (!std::isfinite(x)) throw std::invalid_argument("moving groups: non-finite centre");
}

struct AstrometricError {
  double east_on_parallax, north_on_parallax;
  double east_variance, covariance, north_variance;
};

// Schur complement conditional on measured parallax, before adding the velocity dispersion.
inline AstrometricError conditional(const Errors& e) {
  const double a = e.parallax_pmra_corr, b = e.parallax_pmdec_corr, c = e.pmra_pmdec_corr;
  if (!positive(e.parallax) || !positive(e.pmra) || !positive(e.pmdec) ||
      !(std::abs(a) < 1 && std::abs(b) < 1 && std::abs(c) < 1))
    throw std::invalid_argument("moving groups: invalid astrometric uncertainties or correlations");
  const double u = (1 - a) * (1 + a), v = (1 - b) * (1 + b), w = c - a * b;
  if (!(u * v - w * w > 0)) throw std::invalid_argument("moving groups: astrometric covariance is not positive definite");
  AstrometricError out{finite(e.pmra * a / e.parallax), finite(e.pmdec * b / e.parallax), finite(u * e.pmra * e.pmra),
                       finite(w * e.pmra * e.pmdec), finite(v * e.pmdec * e.pmdec)};
  if (!(out.east_variance > 0 && out.north_variance > 0)) throw std::range_error("moving groups: covariance underflow");
  return out;
}

struct Geometry {
  Parameters east{}, north{}, radial{}; // per-unit-velocity projections for the centre
  Vector spin_east, spin_north;
};
inline Geometry geometry(Direction direction, const Vector& centre) {
  const auto [r, e, n] = basis(direction);
  Geometry g;
  for (std::size_t k = 0; k < 3; ++k) {
    g.east[k] = e[k];
    g.north[k] = n[k];
    g.radial[k] = r[k];
    // Added proper motion is omega cross r.
    g.spin_east[k] = n[k];
    g.spin_north[k] = -e[k];
  }
  g.east[expansion] = -dot(e, centre);
  g.north[expansion] = -dot(n, centre);
  g.radial[expansion] = -dot(r, centre);
  return g;
}
} // namespace detail

struct Prediction {
  double parallax, pmra, pmdec;
  double true_radial, measured_radial;
};

// Project an arbitrary velocity field, even when a particular fit holds some parameters fixed.
// x=1000*r/parallax in pc. Local mean velocity = v_c + expansion*(x-centre).
inline Prediction project(Direction direction, double parallax, const Vector& centre_pc, const Parameters& p,
                          double known_offset = 0) {
  if (!detail::positive(parallax) || !std::isfinite(known_offset))
    throw std::invalid_argument("moving groups: invalid latent parallax or offset");
  detail::validate(p, centre_pc);
  const auto g = detail::geometry(direction, centre_pc);
  const Vector spin{p[spin_x], p[spin_y], p[spin_z]};
  const double scale = parallax / au_per_year_kms;
  const double rv = detail::finite(detail::dot(g.radial, p) + p[expansion] * (1000. / parallax));
  return {detail::finite(parallax + known_offset + p[parallax_offset]),
          detail::finite(scale * detail::dot(g.east, p) + detail::dot(g.spin_east, spin)),
          detail::finite(scale * detail::dot(g.north, p) + detail::dot(g.spin_north, spin)), rv,
          detail::finite(rv + p[radial_offset])};
}
} // namespace astronomy::moving_groups

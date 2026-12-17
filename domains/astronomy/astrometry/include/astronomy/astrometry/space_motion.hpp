// From trigonometric parallax to stellar kinematics. Bailer-Jones (2015),
// PASP 127, 994 and Luri et al. (2018), A&A 616, A9. All inputs in SI units.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

#include <astronomy/astrometry/scans.hpp>
#include <calx/linalg/cholesky.hpp>
#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/solvers/roots.hpp>

namespace astronomy::astrometry {

struct DistanceMoments {
  double mean, variance;  // m, m²
};

// Prior p(r) proportional to r² exp(-r/L) for r > 0. The log-distance
// Jacobian changes 2 to 3. Split at *every* stationary point before
// integration, so a narrow nearby peak cannot hide beside a broad second one.
inline DistanceMoments distance_moments(double parallax, double sigma, double length, double zero_point = 0) {
  const double q = (parallax - zero_point) / sigma, b = (au_m / length) / sigma;
  if (!(sigma > 0 && length > 0 && std::isfinite(q) && b > 0 && std::isfinite(b)))
    throw std::invalid_argument("astrometry: invalid parallax, error or prior scale");
  // u = log(r/L), x = exp(u). Multiplying minus the log-density slope by
  // x² gives x³ - 3x² + qb x - b². Its turning points bracket all roots.
  const auto slope = [&](double u) {
    const double x = std::exp(u), z = b / x;
    return 3 - x + z * (z - q);
  };
  const auto log_density = [&](double u) {
    const double x = std::exp(u), residual = q - b / x;
    return 3 * u - x - 0.5 * residual * residual;
  };
  auto root = [](const auto& f, double lo, double hi) {
    const auto r = calx::solvers::brent(f, lo, hi, 1e-14);
    if (!r.converged) throw std::runtime_error("astrometry: unresolved distance bracket");
    return r.x;
  };
  constexpr double lo = -60, hi = 60;
  std::vector<double> bounds{lo};
  const double c = q * b / 3;
  if (c < 1) {
    const double high = 1 + std::sqrt(1 - c);
    for (double x : {c / high, high})
      if (x > 0 && std::log(x) > lo && std::log(x) < hi) bounds.push_back(std::log(x));
  }
  bounds.push_back(hi);
  std::vector<double> cuts{lo};
  for (std::size_t i = 1; i < bounds.size(); ++i) {
    const double a = bounds[i - 1], z = bounds[i];
    if (slope(a) == 0 && a > lo) cuts.push_back(a);
    if (std::signbit(slope(a)) != std::signbit(slope(z)) && slope(a) != 0 && slope(z) != 0)
      cuts.push_back(root(slope, a, z));
  }
  cuts.push_back(hi);
  double peak = -std::numeric_limits<double>::infinity(), mode = 0;
  for (double u : cuts) {
    const double value = log_density(u);
    if (value > peak) { peak = value; mode = u; }
  }
  // A remote second peak can carry negligible probability but dominate the
  // variance. Retain the extra log weight of x² out to the prior scale.
  const double drop = 60 + 2 * std::max(0.0, -mode);
  auto level = [&](double u) { return log_density(u) - peak + drop; };
  if (!std::isfinite(peak) || !(level(lo) < 0 && level(hi) < 0))
    throw std::range_error("astrometry: distance posterior outside numerical range");
  std::vector<std::pair<double, double>> pieces;
  for (std::size_t i = 1; i < cuts.size(); ++i) {
    double a = cuts[i - 1], z = cuts[i];
    if (level(a) < 0 && level(z) < 0) continue;
    if (level(a) < 0) a = root(level, a, z);
    if (level(z) < 0) z = root(level, a, z);
    if (a < z) pieces.emplace_back(a, z);
  }
  auto integral = [&](auto moment) {
    double sum = 0;
    for (const auto& [a, z] : pieces) {
      auto f = [&](double u) { return std::exp(log_density(u) - peak) * moment(std::exp(u)); };
      const auto v = calx::quadrature::integrate(f, a, z, 0, 2e-10);
      if (!v.converged || !std::isfinite(v.value)) throw std::runtime_error("astrometry: distance integration failed");
      sum += v.value;
    }
    return sum;
  };
  const double norm = integral([](double) { return 1.0; });
  if (!(norm > 0)) throw std::runtime_error("astrometry: unresolved distance peak");
  const double mean = integral([](double x) { return x; }) / norm;
  const double variance = integral([&](double x) { return (x - mean) * (x - mean); }) / norm;
  return {length * mean, length * (length * variance)};
}

struct Kinematics {
  std::array<double, 3> position, velocity;  // ICRS barycentric posterior means, m and m/s
  calx::linalg::Matrix covariance;           // x, y, z, vx, vy, vz
  DistanceMoments distance;
};

// Fixed sky direction, locally flat proper-motion prior. Marginalise the
// fitted position and any linear photocentre parameters. The radial velocity
// is an independent measurement of the system velocity, positive away.
inline Kinematics space_motion(Direction direction, const Solution& solution, double radial_velocity,
                               double radial_sigma, double length, double zero_point = 0) {
  detail::validate(direction);
  const auto& C = solution.covariance;
  const auto [east, north] = solution.proper_motion;
  if (C.n < 5 || C.a.size() != C.n * C.n || !(radial_sigma >= 0 && std::isfinite(radial_sigma)) ||
      !std::isfinite(east) || !std::isfinite(north) || !std::isfinite(radial_velocity))
    throw std::invalid_argument("astrometry: invalid space-motion inputs");
  calx::linalg::Matrix block(3);
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j) {
      block(i, j) = C(2 + i, 2 + j);
      if (!std::isfinite(block(i, j)) || block(i, j) != C(2 + j, 2 + i))
        throw std::invalid_argument("astrometry: expected a finite symmetric covariance");
    }
  if (!calx::linalg::cholesky(block).positive_definite)
    throw std::invalid_argument("astrometry: need positive definite motion and parallax covariance");
  const double plx = solution.parallax - zero_point;
  const auto d = distance_moments(plx, std::sqrt(C(4, 4)), length);
  const double ca = std::cos(direction.ra), sa = std::sin(direction.ra);
  const double cd = std::cos(direction.dec), sd = std::sin(direction.dec);
  using Vector = std::array<double, 3>;
  const Vector r{ca * cd, sa * cd, sd};
  const std::array<Vector, 2> tangent{{{-sa, ca, 0}, {-ca * sd, -sa * sd, cd}}};
  // Conditional velocity mean = r_distance * beta + au * k, k = C_mu,p / C_p,p.
  const std::array<double, 2> k{C(2, 4) / C(4, 4), C(3, 4) / C(4, 4)};
  const std::array<double, 2> beta{east - k[0] * plx, north - k[1] * plx};
  Vector trend{};
  Kinematics out{{}, {}, calx::linalg::Matrix(6), d};
  for (std::size_t i = 0; i < 3; ++i) {
    out.position[i] = d.mean * r[i];
    out.velocity[i] = radial_velocity * r[i];
    for (std::size_t a = 0; a < 2; ++a) {
      trend[i] += beta[a] * tangent[a][i];
      out.velocity[i] += (d.mean * beta[a] + au_m * k[a]) * tangent[a][i];
    }
  }
  auto& cov = out.covariance;
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j) {
      cov(i, 3+j) = cov(3+j, i) = d.variance * r[i] * trend[j];
      if (j > i) continue;
      cov(j, i) = cov(i, j) = d.variance * r[i] * r[j];
      double v = d.variance * trend[i] * trend[j] + radial_sigma * radial_sigma * r[i] * r[j];
      for (std::size_t a = 0; a < 2; ++a)
        for (std::size_t b = 0; b < 2; ++b)
          v += (d.variance + d.mean * d.mean) * (C(2+a, 2+b) - k[a] * C(4, 2+b)) * tangent[a][i] * tangent[b][j];
      cov(3+j, 3+i) = cov(3+i, 3+j) = v;
    }
  return out;
}

}  // namespace astronomy::astrometry

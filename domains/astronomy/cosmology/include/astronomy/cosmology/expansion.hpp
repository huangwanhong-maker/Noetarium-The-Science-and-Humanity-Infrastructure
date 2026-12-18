// Joint derivative reconstruction of transverse and radial BAO distances.
// The ruler cancels from the dimensionless consistency tests. See expansion.md.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/cosmology/inference.hpp>
#include <calx/quadrature/gauss_kronrod.hpp>

namespace astronomy::cosmology::expansion {

using Matrix = calx::linalg::Matrix;
using Kind = Oscillations::Kind;
using Point = Oscillations::Point;

enum class Kernel { gaussian, matern52 };

struct Prior {
  double transverse_sigma = 2, radial_sigma = 2, length = .65;
  Kernel kernel = Kernel::gaussian;
  double matter = .3, scale = 30; // fiducial flat matter + Λ, scale = c/(H0 r_d)
};

struct Query {
  double z;
  Kind field;
  unsigned derivative = 0; // 0, 1, 2 for D_M/r_d and 0, 1 for D_H/r_d
};

struct Posterior {
  std::vector<double> mean;
  Matrix covariance;
};

struct Moment {
  double mean, variance;
};

struct Diagnostics {
  Moment flat;        // M' - B
  Moment homogeneous; // B³ + B(M M'' - M'²) - B' M M'
};

struct Kinematics {
  double deceleration, drift_over_h0, curvature;
};

namespace detail {

inline void check(Query q) {
  if (!(q.z >= 0 && std::isfinite(q.z) &&
        ((q.field == Kind::across && q.derivative <= 2) || (q.field == Kind::along && q.derivative <= 1))))
    throw std::invalid_argument("expansion: invalid redshift, field or order");
}

inline double fiducial(Query q, const Prior& p) {
  const auto e2 = [&](double z) { return p.matter * std::pow(1 + z, 3) + 1 - p.matter; };
  const auto radial = [&](double z) { return p.scale / std::sqrt(e2(z)); };
  const unsigned order = q.derivative + (q.field == Kind::along);
  if (order == 1) return radial(q.z);
  if (order == 2) return -1.5 * p.matter * (1 + q.z) * (1 + q.z) * radial(q.z) / e2(q.z);
  if (q.z == 0) return 0;
  const auto d = calx::quadrature::integrate(radial, 0, q.z, 1e-13, 1e-12);
  if (!d.converged) throw std::domain_error("expansion: fiducial distance failed to converge");
  return d.value;
}

// Derivatives with respect to the signed redshift separation, through order four.
inline double derivative(double delta, unsigned n, const Prior& p) {
  const double scale = (p.kernel == Kernel::gaussian ? 1. : std::sqrt(5.)) / p.length;
  const double t = std::abs(delta) * scale;
  if (t > 750) return 0;
  const double t2 = t * t;
  double result;
  if (p.kernel == Kernel::gaussian) {
    const std::array poly{1., -t, t2 - 1, t * (3 - t2), t2 * (t2 - 6) + 3};
    result = std::exp(-.5 * t2) * poly[n];
  } else {
    const std::array poly{3 + 3 * t + t2, -t * (1 + t), t2 - t - 1, t * (3 - t), t2 - 5 * t + 3};
    result = std::exp(-t) * poly[n] / 3;
  }
  return (delta < 0 && n % 2 ? -result : result) * std::pow(scale, static_cast<int>(n));
}

inline double kernel(Query a, Query b, const Prior& p) {
  if (a.field != b.field) return 0;
  const double sigma = a.field == Kind::across ? p.transverse_sigma : p.radial_sigma;
  double k = (b.derivative % 2 ? -1 : 1) * derivative(a.z - b.z, a.derivative + b.derivative, p);
  // Condition the transverse residual on the exact M(0)=0 identity.
  if (a.field == Kind::across) k -= derivative(a.z, a.derivative, p) * derivative(b.z, b.derivative, p);
  return k * sigma * sigma;
}

inline double dot(const std::vector<double>& a, const std::vector<double>& b) {
  return std::inner_product(a.begin(), a.end(), b.begin(), 0.);
}

} // namespace detail

class Reconstruction {
public:
  // For a mixed BAO table retain the marginal covariance of the linear
  // measurements. The isotropic D_V/r_d is nonlinear in M and B.
  explicit Reconstruction(const Oscillations& sample, Prior p = {}) : prior_(p) {
    std::vector<std::size_t> kept;
    std::vector<Point> points;
    for (std::size_t i = 0; i < sample.points().size(); ++i)
      if (sample.points()[i].kind != Kind::mean) {
        points.push_back(sample.points()[i]);
        kept.push_back(i);
      }
    Matrix noise(kept.size());
    for (std::size_t i = 0; i < kept.size(); ++i)
      for (std::size_t j = 0; j < kept.size(); ++j)
        noise(i, j) = sample.covariance()(kept[i], kept[j]);
    condition(points, noise);
  }

  Reconstruction(std::span<const Point> observations, const Matrix& noise, Prior p = {}) : prior_(p) {
    condition(observations, noise);
  }

  std::size_t size() const { return data_.size(); }

  Posterior predict(std::span<const Query> queries) const {
    Posterior out{{}, Matrix(queries.size())};
    std::vector<std::vector<double>> responses;
    for (std::size_t i = 0; i < queries.size(); ++i) {
      const auto q = queries[i];
      detail::check(q);
      std::vector<double> k;
      k.reserve(size());
      for (const auto& x : data_)
        k.push_back(detail::kernel(q, x, prior_));
      responses.push_back(total_.whiten(std::move(k)));
      const auto& row = responses.back();
      const double mean = detail::fiducial(q, prior_) + detail::dot(row, y_);
      if (!std::isfinite(mean)) throw std::domain_error("expansion: nonfinite posterior");
      out.mean.push_back(mean);
      for (std::size_t j = 0; j <= i; ++j) {
        const double prior = detail::kernel(q, queries[j], prior_);
        double v = prior - detail::dot(row, responses[j]);
        if (!std::isfinite(v) || (i == j && v < -1e-10 * std::abs(prior)))
          throw std::domain_error("expansion: unstable posterior covariance");
        if (i == j) v = std::max(0., v);
        out.covariance(i, j) = out.covariance(j, i) = v;
      }
    }
    return out;
  }

  // M, M', M'', B, B', B(0). B is the radial distance D_H/r_d, not H(z).
  Posterior local(double z) const {
    return predict(std::array{Query{z, Kind::across}, Query{z, Kind::across, 1}, Query{z, Kind::across, 2},
                              Query{z, Kind::along}, Query{z, Kind::along, 1}, Query{0., Kind::along}});
  }

  // Joint Gaussian posterior across redshifts for the flat-geometry residual.
  Posterior flat_residuals(std::span<const double> z) const {
    std::vector<Query> rows;
    for (const double x : z) {
      rows.push_back({x, Kind::across, 1});
      rows.push_back({x, Kind::along});
    }
    const auto joint = predict(rows);
    const auto& c = joint.covariance;
    Posterior out{{}, Matrix(z.size())};
    for (std::size_t i = 0; i < z.size(); ++i) {
      out.mean.push_back(joint.mean[2 * i] - joint.mean[2 * i + 1]);
      for (std::size_t j = 0; j <= i; ++j) {
        const auto a = 2 * i, b = 2 * j;
        out.covariance(i, j) = out.covariance(j, i) = (c(a, b) - c(a, b + 1)) + (c(a + 1, b + 1) - c(a + 1, b));
      }
    }
    return out;
  }

private:
  Prior prior_;
  std::vector<Query> data_;
  std::vector<double> y_;
  CorrelatedErrors total_;

  void condition(std::span<const Point> sample, const Matrix& covariance) {
    const auto& p = prior_;
    if (!(p.matter >= 0 && p.matter <= 1 && p.scale > 0 && p.length > 0 && p.radial_sigma > 0 && p.transverse_sigma > 0 &&
          std::isfinite(p.scale + p.length + p.transverse_sigma + p.radial_sigma) &&
          (p.kernel == Kernel::gaussian || p.kernel == Kernel::matern52)))
      throw std::invalid_argument("expansion: invalid mean or kernel parameters");
    if (sample.empty() || covariance.n != sample.size())
      throw std::invalid_argument("expansion: expected observations and matching covariance");
    // Reject invalid measurement errors even if adding the kernel would hide them.
    (void)CorrelatedErrors(covariance);
    Matrix total = covariance;
    for (std::size_t i = 0; i < sample.size(); ++i) {
      const auto& row = sample[i];
      Query q{row.z, row.kind};
      detail::check(q);
      if (!std::isfinite(row.value)) throw std::invalid_argument("expansion: nonfinite observation");
      data_.push_back(q);
      y_.push_back(row.value - detail::fiducial(q, p));
      for (std::size_t j = 0; j <= i; ++j) {
        const double v = detail::kernel(q, data_[j], p);
        total(i, j) += v;
        if (i != j) total(j, i) += v;
      }
    }
    total_ = CorrelatedErrors(total);
    y_ = total_.whiten(std::move(y_));
  }
};

namespace detail {

// Noncentral Gaussian moments by Wick contractions. For covariance of
// monomials retain only terms pairing a left and a right variable. This avoids
// subtracting large expectation products near the homogeneous limit.
using Term = std::array<unsigned, 3>;
inline long double contractions(const Posterior& p, const Term& left, const Term& right, unsigned remaining,
                                bool connected) {
  if (!remaining) return connected ? 1.L : 0.L;
  const auto index = [&](unsigned i) { return i < 3 ? left[i] : right[i - 3]; };
  unsigned i = 0;
  while (!(remaining & (1u << i)))
    ++i;
  remaining ^= 1u << i;
  long double value = p.mean[index(i)] * contractions(p, left, right, remaining, connected);
  for (unsigned j = i + 1; j < 6; ++j)
    if (remaining & (1u << j)) {
      value += p.covariance(index(i), index(j)) *
               contractions(p, left, right, remaining ^ (1u << j), connected || (i < 3 && j >= 3));
    }
  return value;
}

inline void check_local(const Posterior& local) {
  if (local.mean.size() != 6 || local.covariance.n != 6 || local.covariance.a.size() != 36 ||
      !std::all_of(local.mean.begin(), local.mean.end(), [](double v) { return std::isfinite(v); }) ||
      !std::all_of(local.covariance.a.begin(), local.covariance.a.end(), [](double v) { return std::isfinite(v); }))
    throw std::invalid_argument("expansion: expected a finite local posterior");
}

} // namespace detail

inline Diagnostics consistency(const Posterior& local) {
  detail::check_local(local);
  const auto& c = local.covariance;
  const double var = c(1, 1) + c(3, 3) - 2 * c(1, 3);
  constexpr std::array terms{detail::Term{3, 3, 3}, detail::Term{3, 0, 2}, detail::Term{3, 1, 1}, detail::Term{4, 0, 1}};
  constexpr std::array sign{1, 1, -1, -1};
  long double mean = 0, variance = 0;
  for (unsigned i = 0; i < 4; ++i) {
    mean += sign[i] * detail::contractions(local, terms[i], terms[i], 7, true);
    for (unsigned j = 0; j < 4; ++j)
      variance += sign[i] * sign[j] * detail::contractions(local, terms[i], terms[j], 63, false);
  }
  if (!(var >= 0 && variance >= 0 && std::isfinite(double(variance)) && std::isfinite(double(mean))))
    throw std::domain_error("expansion: invalid moments");
  return {{local.mean[1] - local.mean[3], var}, {double(mean), double(variance)}};
}

// Evaluate nonlinear ratios at a point, e.g. a posterior draw. Gaussian
// denominators need not have finite inverse moments.
inline Kinematics kinematics(double z, std::span<const double> values) {
  if (!(z > 0 && std::isfinite(z) && values.size() == 6 && values[0] > 0 && values[3] > 0 && values[5] > 0 &&
        std::all_of(values.begin(), values.end(), [](double v) { return std::isfinite(v); })))
    throw std::invalid_argument("expansion: kinematics require positive z and distances");
  const double slope = values[1] / values[3], scale = values[5] / values[0];
  return {-1 - (1 + z) * values[4] / values[3], 1 + z - values[5] / values[3], (slope - 1) * (slope + 1) * scale * scale};
}

} // namespace astronomy::cosmology::expansion

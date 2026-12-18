// Two-channel SLC covariance, polarimetry, phase and Wishart inference.
// Requires co-registered complex data. Detected VV and VH powers are insufficient.
#pragma once

#include "sar_intensity.hpp"
#include <calx/quadrature/gauss_kronrod.hpp>
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>

namespace geography::remote_sensing::sar {

using Complex = std::complex<double>;
struct Pair {
  Complex first, second;
};

// Hermitian [first, cross; conj(cross), second]. Cross is first * conj(second).
struct Covariance {
  double first, second;
  Complex cross;
};

// Known zero means. Each sample supplies both channel values on the same support.
inline Covariance multilook(std::span<const Pair> samples) {
  if (samples.empty()) throw std::invalid_argument("SAR: empty complex support");
  long double first = 0, second = 0;
  std::complex<long double> cross{};
  for (auto [a, b] : samples) {
    if (!std::isfinite(std::abs(a)) || !std::isfinite(std::abs(b)))
      throw std::invalid_argument("SAR: invalid complex sample");
    const std::complex<long double> u(a), v(b);
    first += std::norm(u);
    second += std::norm(v);
    cross += u * std::conj(v);
  }
  const long double n = samples.size();
  Covariance c{double(first / n), double(second / n), Complex(cross / n)};
  if (!std::isfinite(c.first) || !std::isfinite(c.second) || !std::isfinite(std::abs(c.cross)) ||
      (first > 0 && c.first == 0) || (second > 0 && c.second == 0))
    throw std::overflow_error("SAR: unrepresentable covariance");
  return c;
}

namespace detail {
inline double correlation(const Covariance& c) {
  if (!(c.first >= 0 && c.second >= 0 && std::isfinite(c.first) && std::isfinite(c.second) &&
        std::isfinite(std::abs(c.cross))))
    throw std::invalid_argument("SAR: invalid covariance");
  if (c.first == 0 || c.second == 0) {
    if (c.cross != Complex{}) throw std::invalid_argument("SAR: cross power without support");
    return 0;
  }
  const double rho = std::abs(c.cross) / std::sqrt(c.first) / std::sqrt(c.second);
  if (rho > 1 + 64 * std::numeric_limits<double>::epsilon()) throw std::invalid_argument("SAR: indefinite covariance");
  return std::min(1., rho);
}
} // namespace detail

struct Polarimetry {
  double span, dominant_power, minor_power, degree, entropy_bits, dprvi;
};

// Same-acquisition dual-polarization samples. DpRVI uses both eigenvalues
// of the full covariance, including the complex off-diagonal.
inline Polarimetry polarimetry(const Covariance& c) {
  const double rho = detail::correlation(c);
  const double span = detail::positive(c.first + c.second);
  const double p = c.first / span, q = c.second / span;
  const double degree = std::min(1., std::hypot(p - q, 2 * (std::abs(c.cross) / span)));
  const double dominant = .5 * (1 + degree);
  // det(C) / lambda_max avoids subtracting nearly equal eigenvalues.
  const double minor = p * q * (1 - rho) * (1 + rho) / dominant;
  const double entropy = minor > 0 ? -dominant * std::log2(dominant) - minor * std::log2(minor) : 0;
  return {span, span * dominant, span * minor, degree, entropy, 1 - degree * dominant};
}

struct Interferogram {
  double coherence, phase, p_uncorrelated, phase_sd;
};

// Co-registered repeat passes in one polarization. Null p-value for exact
// independent circular complex Gaussian looks. phase_sd is asymptotic only.
inline Interferogram interferogram(const Covariance& c, double looks) {
  const double rho = detail::correlation(c);
  if (c.first == 0 || c.second == 0 || !(detail::looks(looks) > 1))
    throw std::invalid_argument("SAR: coherence requires two powered channels and more than one look");
  if (rho == 0) return {0, missing, 1, missing};
  const double residual = (1 - rho) * (1 + rho);
  const double sd = std::sqrt(residual / (2 * looks)) / rho;
  return {rho, std::arg(c.cross), std::pow(residual, looks - 1), sd};
}

// z=amplitude*exp(-i 4 pi range/wavelength). Positive means away from sensor.
// Supply already unwrapped, referenced and corrected residual phase, radians.
inline double range_change(double residual_phase, double wavelength) {
  if (!std::isfinite(residual_phase) || !(std::isfinite(wavelength) && wavelength > 0))
    throw std::invalid_argument("SAR: invalid interferometric range arguments");
  const double value = wavelength * (residual_phase / (4 * std::numbers::pi));
  if (!std::isfinite(value)) throw std::overflow_error("SAR: range overflow");
  return value;
}

struct CovarianceChange {
  double deviance; // -2 log likelihood ratio
  double p_equal;
};

namespace detail {
inline double log_determinant(const Covariance& c) {
  const double rho = correlation(c);
  if (!(c.first > 0 && c.second > 0 && rho < 1 - 64 * std::numeric_limits<double>::epsilon()))
    throw std::invalid_argument("SAR: singular or unresolved covariance");
  return std::log(c.first) + std::log(c.second) + std::log1p(-rho) + std::log1p(rho);
}

// Under the null, R=det(A)det(B)/det((A+B)/2)^2 has the distribution
// of X Y, independent X~Beta(L-1,1/2), Y~Beta(L-1,3/2). See sar.md.
inline double product_tail(double minus_log_r, double looks) {
  using namespace calx::special_functions;
  if (minus_log_r == 0) return 1;
  const double a = looks - 1;
  const double log_normalizer = std::numbers::ln2 - log_beta(a, .5);
  // Near R=1 compute the complement. exp(-loss) can round to one, and
  // rounding in I_R(a,1/2) is amplified by the singular endpoint density.
  const bool complement = a * minus_log_r <= 1;
  // Split at X=R, then X=exp(-s^2) removes the endpoint singularity at X=1.
  const auto term = [&](double s) {
    const double u = s * s;
    const double density = std::exp(log_normalizer - a * u) * s / std::sqrt(-std::expm1(-u));
    const double v = std::min(0., u - minus_log_r);
    return density * (complement ? beta_i(1.5, a, -std::expm1(v)) : beta_i(a, 1.5, std::exp(v)));
  };
  const auto area = calx::quadrature::integrate(term, 0, std::sqrt(minus_log_r), complement ? 1e-14 : 1e-290, 1e-9);
  if (!area.converged) throw std::runtime_error("SAR: Wishart integration failed");
  if (complement) return probability(1 - area.value);
  return probability(beta_i(a, .5, std::exp(-minus_log_r)) + area.value);
}
} // namespace detail

// Two independent, equally multilooked 2x2 complex covariances. The
// likelihood ratio is invariant to a common nonsingular change of basis.
inline CovarianceChange compare_covariance(const Covariance& a, const Covariance& b, double looks) {
  if (!(detail::looks(looks) >= 2)) throw std::invalid_argument("SAR: covariance test requires at least two looks");
  const auto x = detail::log_determinant(a), y = detail::log_determinant(b);
  const Covariance pooled{std::midpoint(a.first, b.first),
                          std::midpoint(a.second, b.second),
                          {std::midpoint(a.cross.real(), b.cross.real()), std::midpoint(a.cross.imag(), b.cross.imag())}};
  const double loss = std::max(0., 2 * detail::log_determinant(pooled) - x - y);
  return {2 * looks * loss, detail::product_tail(loss, looks)};
}

} // namespace geography::remote_sensing::sar

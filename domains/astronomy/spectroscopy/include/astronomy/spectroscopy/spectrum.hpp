// Stellar spectra on x = c log(lambda/lambda_ref). Velocity coordinates in m/s.
#pragma once

#include <calx/approximation/spline.hpp>
#include <physis/units/constants.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace astronomy::spectroscopy {

inline constexpr double c = physis::units::si::speed_of_light;

// Longitudinal special-relativistic shift, positive for recession.
inline double log_shift(double velocity) {
  if (!(std::abs(velocity) < c)) throw std::invalid_argument("expected a subluminal radial velocity");
  return c * std::atanh(velocity / c);
}

inline double wavelength_factor(double velocity) {
  return std::exp(log_shift(velocity) / c);
}

inline double gaussian_sigma(double resolving_power) {
  if (!(resolving_power > 0 && std::isfinite(resolving_power)))
    throw std::invalid_argument("expected finite positive resolving power");
  const double sigma = c / resolving_power / std::sqrt(8 * std::log(2.));
  if (!std::isfinite(sigma)) throw std::invalid_argument("unrepresentable instrumental width");
  return sigma;
}

// A continuous template on its fully supported interval. Supply normalized
// flux or any fixed relative flux scale. No extrapolation across either edge.
class SpectralTemplate {
  using Spline = calx::approximation::Spline;
  double reference_nm_ = 0;
  std::optional<double> constant_;
  Spline flux_;

  // Sample the Gaussian integral of the input spline at the original knots.
  // Keep a full symmetric kernel at the ends by trimming away unsupported knots.
  static Spline convolve(const Spline& raw, double sigma) {
    const auto& x = raw.nodes();
    if (!(x.back() - x.front() > 14 * sigma))
      throw std::invalid_argument("template too narrow for the Gaussian line spread function");
    double step = sigma / 8;
    for (std::size_t i = 1; i < x.size(); ++i) step = std::min(step, .5 * (x[i] - x[i-1]));
    const double radius = std::ceil(7 * sigma / step);
    if (!(radius >= 1 && radius <= 100000))
      throw std::invalid_argument("unresolved Gaussian or excessively uneven wavelength sampling");
    const auto n = static_cast<std::size_t>(radius);
    const double h = 7 * sigma / radius;
    std::vector<double> weight(n + 1);
    double total = 1;
    for (std::size_t j = 1; j <= n; ++j) {
      const double u = h * static_cast<double>(j) / sigma;
      weight[j] = std::exp(-.5 * u * u);
      total += 2 * weight[j];
    }
    std::vector<double> nodes, values;
    for (double u : x) if (u >= x.front() + 7 * sigma && u <= x.back() - 7 * sigma) {
      double sum = raw(u);
      for (std::size_t j = 1; j <= n; ++j) {
        const double dx = h * static_cast<double>(j);
        sum += weight[j] * (raw(u - dx) + raw(u + dx));
      }
      if (!std::isfinite(sum)) throw std::domain_error("nonfinite broadened flux");
      nodes.push_back(u);
      values.push_back(sum / total);
    }
    if (nodes.size() < 4) throw std::invalid_argument("too few knots after Gaussian broadening");
    return Spline(std::move(nodes), std::move(values));
  }

 public:
  // resolving_power = 0 means that the supplied template already has the
  // desired resolution. Otherwise apply *additional* constant-R broadening.
  SpectralTemplate(std::vector<double> wavelength_nm, std::vector<double> flux, double resolving_power = 0) {
    if (wavelength_nm.size() < 4 || wavelength_nm.size() != flux.size())
      throw std::invalid_argument("template needs at least four paired wavelengths and fluxes");
    reference_nm_ = wavelength_nm.front();
    for (std::size_t i = 0; i < wavelength_nm.size(); ++i) {
      if (!std::isfinite(flux[i])) throw std::invalid_argument("template requires finite flux");
      wavelength_nm[i] = coordinate(wavelength_nm[i]);
    }
    // Broadening and pixel integration preserve a flat continuum exactly.
    // Avoid making it appear to carry velocity information through roundoff.
    if (std::all_of(flux.begin(), flux.end(), [&](double y) { return y == flux.front(); }))
      constant_ = flux.front();
    flux_ = Spline(std::move(wavelength_nm), std::move(flux));
    if (resolving_power != 0) flux_ = convolve(flux_, gaussian_sigma(resolving_power));
  }

  double coordinate(double wavelength_nm) const {
    if (!(wavelength_nm > 0 && std::isfinite(wavelength_nm)))
      throw std::invalid_argument("expected a positive finite wavelength");
    const double x = c * std::log1p((wavelength_nm - reference_nm_) / reference_nm_);
    if (!std::isfinite(x)) throw std::invalid_argument("unrepresentable wavelength ratio");
    return x;
  }

  // Mean over a top-hat pixel on the log-wavelength axis. The width and
  // coordinate are both expressed in m/s. A point sample has zero width.
  double sample(double x, double width = 0) const {
    if (!(width >= 0 && std::isfinite(width) && std::isfinite(x)))
      throw std::invalid_argument("invalid spectral sample");
    const double a = x - .5 * width, b = x + .5 * width;
    if (a < flux_.front() || b > flux_.back()) throw std::out_of_range("spectral sample outside template");
    if (width == 0) return constant_ ? *constant_ : flux_(x);
    if (!(b > a)) throw std::invalid_argument("unrepresentable pixel width");
    if (constant_) return *constant_;
    // Subtracting cumulative integrals loses accuracy far from the first
    // knot, even for a pixel centred exactly on another knot. Split at
    // each knot and integrate the local cubic by two-point Gauss quadrature.
    const auto& nodes = flux_.nodes();
    auto next = std::upper_bound(nodes.begin(), nodes.end(), a);
    double left = a, mean = 0;
    while (left < b) {
      const double right = std::min(*next++, b);
      const double length = right - left, mid = left + .5 * length, h = length / std::sqrt(12.);
      const double part = .5 * flux_(mid-h) + .5 * flux_(mid+h);
      mean = std::lerp(mean, part, length / (right - a));
      left = right;
    }
    return mean;
  }

  double operator()(double wavelength_nm, double velocity = 0, double width = 0) const {
    return sample(coordinate(wavelength_nm) - log_shift(velocity), width);
  }
};

struct NormalizedBin {
  double left_nm, right_nm, flux, sigma;
};

struct LineMeasurement {
  double equivalent_width_nm, centroid_nm;
  double width_sigma_nm, centroid_sigma_nm;
};

// Absorption gives positive equivalent width, emission negative. Errors are
// propagated from independent fluxes with a known continuum. The centroid
// is the first moment of the continuum deficit, including signed noise.
inline LineMeasurement measure_line(std::span<const NormalizedBin> bins) {
  if (bins.empty()) throw std::invalid_argument("empty line window");
  double area = 0, moment = 0, variance = 0, last = 0;
  const double origin = bins.front().left_nm;
  for (const auto& b : bins) {
    if (!(b.left_nm > 0 && b.left_nm >= last && b.right_nm > b.left_nm && std::isfinite(b.right_nm) &&
          std::isfinite(b.flux) && b.sigma > 0 && std::isfinite(b.sigma)))
      throw std::invalid_argument("invalid or overlapping spectral bin");
    const double d = b.right_nm - b.left_nm, w = (1 - b.flux) * d;
    area += w;
    moment += w * (b.left_nm - origin + .5 * d);
    variance += (d * b.sigma) * (d * b.sigma);
    last = b.right_nm;
  }
  if (!(area != 0 && std::isfinite(area))) throw std::domain_error("undefined line centroid");
  const double offset = moment / area;
  double centroid_variance = 0;
  for (const auto& b : bins) {
    const double d = b.right_nm - b.left_nm;
    const double e = d * b.sigma * (b.left_nm - origin + .5 * d - offset) / area;
    centroid_variance += e * e;
  }
  if (!(std::isfinite(variance) && std::isfinite(centroid_variance) && std::isfinite(origin + offset)))
    throw std::domain_error("unrepresentable line moments");
  return {area, origin + offset, std::sqrt(variance), std::sqrt(centroid_variance)};
}
}  // namespace astronomy::spectroscopy

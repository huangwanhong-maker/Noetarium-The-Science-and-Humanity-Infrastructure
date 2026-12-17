// Detector-network timing and tensor response. See network.md for the conventions,
// including the distinction between a timing likelihood and a null-stream diagnostic.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <astronomy/gravitational_waves/detectors.hpp>
#include <calx/linalg/cholesky.hpp>
#include <calx/linalg/qr.hpp>
#include <calx/linalg/rectangular.hpp>

namespace astronomy::gravitational_waves {

// Gaussian, high-SNR arrival-time uncertainty in seconds (Fairhurst 2009).
// Bandwidth is the noise-weighted standard deviation of frequency in Hz.
inline double timing_precision(double snr, double bandwidth) {
  const double inverse = 2 * std::numbers::pi * snr * bandwidth;
  if (!(snr > 0 && bandwidth > 0 && std::isfinite(inverse) && std::isfinite(1 / inverse)))
    throw std::invalid_argument("timing_precision requires a positive SNR and effective bandwidth");
  return 1 / inverse;
}

inline calx::linalg::Matrix independent_errors(std::span<const double> rms) {
  calx::linalg::Matrix covariance(rms.size());
  for (std::size_t i = 0; i < rms.size(); ++i) {
    const double variance = rms[i] * rms[i];
    if (!(rms[i] > 0 && variance > 0 && std::isfinite(variance))) throw std::invalid_argument("invalid detector uncertainty");
    covariance(i, i) = variance;
  }
  return covariance;
}

namespace detail {
inline void check_direction(const Direction& n) {
  if (!(std::abs(std::hypot(n[0], n[1], n[2]) - 1) <= 1e-12)) throw std::invalid_argument("expected a unit source direction");
}

// C = UᵀU. Solving Uᵀ y = x whitens x. Check both halves since Cholesky
// reads only the lower triangle and the input covariance can come from a file.
inline calx::linalg::Matrix network_factor(std::span<const Detector> detectors, const calx::linalg::Matrix& covariance) {
  const auto m = detectors.size();
  if (m < 2 || covariance.n != m || covariance.a.size() != m * m)
    throw std::invalid_argument("expected at least two detectors and a matching covariance");
  for (std::size_t i = 0; i < m; ++i) {
    for (double x : detectors[i].place) if (!std::isfinite(x)) throw std::invalid_argument("invalid detector site");
    for (std::size_t j = 0; j <= i; ++j) {
      const double x = covariance(i, j), y = covariance(j, i);
      if (!(std::isfinite(x) && std::isfinite(y) && std::abs(x - y) <= 1e-13 * std::max(std::abs(x), std::abs(y))))
        throw std::invalid_argument("expected finite symmetric network covariance");
    }
  }
  const auto factor = calx::linalg::cholesky(covariance);
  if (!factor.positive_definite) throw std::invalid_argument("network covariance must be positive definite");
  return calx::linalg::transpose(factor.l);
}
}  // namespace detail

struct TimingFit {
  double geocentric_time = 0;  // s relative to the same epoch as the detector arrivals
  double chi_squared = 0;
};

class TimingEvent {
 public:
  // One Gaussian time estimate per detector, covariance in s², Greenwich
  // sidereal angle in radians. Subtract a nearby common epoch before input.
  TimingEvent(std::vector<Detector> detectors, std::vector<double> arrivals,
              const calx::linalg::Matrix& covariance, double sidereal)
      : detectors_(std::move(detectors)), arrivals_(std::move(arrivals)), sidereal_(sidereal),
        factor_(detail::network_factor(detectors_, covariance)) {
    if (arrivals_.size() != detectors_.size() || !std::isfinite(sidereal))
      throw std::invalid_argument("invalid detector timing data");
    for (double t : arrivals_) if (!std::isfinite(t)) throw std::invalid_argument("nonfinite arrival time");
    ones_ = calx::linalg::solve_upper_transpose(factor_, std::vector<double>(detectors_.size(), 1.));
    for (double x : ones_) norm_ += x * x;
    if (!(norm_ > 0 && std::isfinite(norm_))) throw std::domain_error("unresolved timing precision");
  }

  // Eliminate the unknown common arrival time independently for each event.
  // With fixed covariance and a flat time prior the marginal likelihood is
  // proportional to exp(−χ²/2), with a direction-independent prefactor.
  TimingFit fit(double right_ascension, double declination) const {
    if (!(std::isfinite(right_ascension) && std::abs(declination) <= std::numbers::pi / 2))
      throw std::invalid_argument("invalid sky coordinates");
    const Direction n = towards(right_ascension, declination, sidereal_);
    std::vector<double> residual(detectors_.size());
    const double epoch = arrivals_.front();
    for (std::size_t i = 0; i < detectors_.size(); ++i)
      residual[i] = (arrivals_[i] - epoch) - lateness(detectors_[i], n);
    const auto y = calx::linalg::solve_upper_transpose(factor_, residual);
    double time = 0, chi = 0;
    for (std::size_t i = 0; i < y.size(); ++i) time += y[i] * ones_[i];
    time /= norm_;
    for (std::size_t i = 0; i < y.size(); ++i) {
      const double v = y[i] - time * ones_[i];
      chi += v * v;
    }
    if (!(std::isfinite(chi) && std::isfinite(epoch + time))) throw std::domain_error("nonfinite timing fit");
    return {epoch + time, chi};
  }

 private:
  std::vector<Detector> detectors_;
  std::vector<double> arrivals_;
  double sidereal_, norm_ = 0;
  calx::linalg::Matrix factor_;
  std::vector<double> ones_;
};

struct SkyPixel {
  double right_ascension, declination, chi_squared, probability;
};

struct TimingMap {
  std::vector<SkyPixel> pixels;  // decreasing probability mass, all of equal solid angle

  // Whole-pixel area (sr) of the smallest set with at least the requested mass.
  double credible_area(double probability) const {
    if (!(probability > 0 && probability <= 1) || pixels.empty()) throw std::invalid_argument("invalid credible mass or map");
    // Every finite Gaussian score has positive likelihood, even when its
    // stored relative probability underflows to zero.
    if (probability == 1) return 4 * std::numbers::pi;
    double sum = 0;
    for (std::size_t i = 0; i < pixels.size(); ++i) {
      sum += pixels[i].probability;
      if (sum >= probability) return 4 * std::numbers::pi * (i + 1) / pixels.size();
    }
    return 4 * std::numbers::pi;
  }
};

// Isotropic sky prior. Multiple events must be independent observations of the
// same sky direction, e.g. repeated images with different Earth rotations.
inline TimingMap timing_map(std::span<const TimingEvent> events, std::size_t ra_bins, std::size_t sin_dec_bins) {
  TimingMap map;
  if (events.empty() || ra_bins == 0 || sin_dec_bins == 0 || ra_bins > map.pixels.max_size() / sin_dec_bins)
    throw std::invalid_argument("expected timing events and a nonempty angular grid");
  map.pixels.reserve(ra_bins * sin_dec_bins);
  for (std::size_t i = 0; i < sin_dec_bins; ++i) {
    const double dec = std::asin(2 * (i + 0.5) / sin_dec_bins - 1);
    for (std::size_t j = 0; j < ra_bins; ++j) {
      const double ra = 2 * std::numbers::pi * (j + 0.5) / ra_bins;
      double chi = 0;
      for (const auto& event : events) chi += event.fit(ra, dec).chi_squared;
      if (!std::isfinite(chi)) throw std::domain_error("nonfinite joint timing score");
      map.pixels.push_back({ra, dec, chi, 0});
    }
  }
  std::sort(map.pixels.begin(), map.pixels.end(), [](const auto& a, const auto& b) { return a.chi_squared < b.chi_squared; });
  const double best = map.pixels.front().chi_squared;
  double total = 0;
  for (auto& p : map.pixels) {
    p.probability = std::exp(-0.5 * (p.chi_squared - best));
    total += p.probability;
  }
  for (auto& p : map.pixels) p.probability /= total;
  return map;
}

struct NetworkProjection {
  std::size_t rank = 0;            // number of independent tensor responses
  double coherent_energy = 0;     // squared norm in whitened signal space
  double null_energy = 0;         // squared norm orthogonal to it
  std::vector<std::complex<double>> null_streams;
  std::optional<std::array<std::complex<double>, 2>> polarisations;  // plus and cross, only for rank 2
};

class NetworkResponse {
 public:
  // For a particular Earth-fixed source direction and polarisation angle (rad).
  // Noise covariance is for one quadrature AFTER phase alignment. Real and
  // imaginary parts must have independent noise with the same real covariance.
  NetworkResponse(std::span<const Detector> detectors, const Direction& direction, double polarisation,
                  const calx::linalg::Matrix& covariance, double rank_tolerance = 1e-12)
      : factor_(detail::network_factor(detectors, covariance)) {
    detail::check_direction(direction);
    if (!std::isfinite(polarisation) || !(rank_tolerance > 0 && rank_tolerance < 1))
      throw std::invalid_argument("invalid polarisation angle or rank tolerance");
    std::vector<double> plus, cross;
    for (const auto& detector : detectors) {
      const auto f = pattern(detector, direction, polarisation);
      if (!(std::isfinite(f.plus) && std::isfinite(f.cross))) throw std::invalid_argument("invalid detector response");
      plus.push_back(f.plus);
      cross.push_back(f.cross);
      delays_.push_back(lateness(detector, direction));
    }
    const auto design = calx::linalg::Rectangular::from_columns({
        calx::linalg::solve_upper_transpose(factor_, plus), calx::linalg::solve_upper_transpose(factor_, cross)});
    basis_ = calx::linalg::qr(design, true, rank_tolerance);
  }

  // One complex Fourier coefficient per detector. With the exp(−2πift)
  // transform convention, multiply by exp(+2πif delay) to undo travel time.
  NetworkProjection project(double frequency, std::span<const std::complex<double>> data) const {
    if (data.size() != delays_.size() || !(frequency >= 0 && std::isfinite(frequency)))
      throw std::invalid_argument("expected one Fourier coefficient per detector and a nonnegative frequency");
    std::vector<double> real, imag;
    for (std::size_t i = 0; i < data.size(); ++i) {
      const auto aligned = data[i] * std::polar(1., 2 * std::numbers::pi * frequency * delays_[i]);
      if (!(std::isfinite(aligned.real()) && std::isfinite(aligned.imag()))) throw std::invalid_argument("invalid strain coefficient");
      real.push_back(aligned.real());
      imag.push_back(aligned.imag());
    }
    const auto x = calx::linalg::apply_qt(basis_, calx::linalg::solve_upper_transpose(factor_, real));
    const auto y = calx::linalg::apply_qt(basis_, calx::linalg::solve_upper_transpose(factor_, imag));
    NetworkProjection out;
    out.rank = basis_.rank;
    for (std::size_t i = 0; i < data.size(); ++i) {
      const std::complex<double> v{x[i], y[i]};
      if (i < out.rank) out.coherent_energy += std::norm(v);
      else {
        out.null_energy += std::norm(v);
        out.null_streams.push_back(v);
      }
    }
    if (!(std::isfinite(out.coherent_energy) && std::isfinite(out.null_energy))) throw std::domain_error("nonfinite network energy");
    if (out.rank == 2) {
      const auto r = calx::linalg::r_factor(basis_);
      const auto re = calx::linalg::solve_upper(r, std::span(x).first(2));
      const auto im = calx::linalg::solve_upper(r, std::span(y).first(2));
      auto& h = out.polarisations.emplace();
      for (std::size_t j = 0; j < 2; ++j) h[basis_.permutation[j]] = {re[j], im[j]};
    }
    return out;
  }

 private:
  calx::linalg::Matrix factor_;
  std::vector<double> delays_;
  calx::linalg::Qr basis_;
};

}  // namespace astronomy::gravitational_waves

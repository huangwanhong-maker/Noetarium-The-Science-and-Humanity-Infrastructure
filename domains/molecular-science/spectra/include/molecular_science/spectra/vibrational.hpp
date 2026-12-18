// Vibrational spectra from uniformly sampled classical trajectories.
// Frequencies in spectroscopic wavenumbers (cm^-1). See README for units.
#pragma once
#include <molecular_science/dynamics/integrate.hpp>
#include <calx/signal/spectrum.hpp>
#include <calx/transforms/fft.hpp>
#include <physis/units/constants.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::spectra {
using geometry::Positions;
using geometry::Vec3;
inline constexpr double cm_per_ps = physis::units::si::speed_of_light * 1e-10;

enum class Taper { hann, rectangular };

struct Sampling {
  double dt_ps;                 // time between saved frames
  std::size_t segment = 0;      // 0 uses the entire record
  std::size_t hop = 0;          // 0 advances by floor(segment / 2)
  Taper taper = Taper::hann;
  bool demean = true;           // remove each segment's mean before tapering
  double required_cm = 0;       // if given, Nyquist must strictly exceed this wavenumber
};

struct SpectralDensity {
  double dt_ps, spacing_cm, nyquist_cm;
  std::size_t segments, hop, unused;
  std::vector<double> correlation; // tapered linear lags i * dt_ps, raw units
  std::vector<double> wavenumber;  // spacing_cm = 1/(2 L c dt), includes DC and Nyquist
  std::vector<double> density;     // one-sided power per cm^-1

  // E.g. give the number of active modes to obtain the corresponding area.
  std::vector<double> normalized_density(double area = 1) const {
    const double integral = spacing_cm * std::accumulate(density.begin(), density.end(), 0.);
    if (!(integral > 0 && std::isfinite(integral))) throw std::domain_error("zero or nonfinite spectral power");
    if (!(area > 0 && std::isfinite(area))) throw std::invalid_argument("expected positive finite area");
    auto result = density;
    for (auto& v : result) {
      v = (v / integral) * area;
      if (!std::isfinite(v)) throw std::domain_error("nonfinite normalized power");
    }
    return result;
  }
};

namespace detail {
inline void validate_charges(std::span<const double> q) {
  double sum = 0, absolute = 0;
  for (double v : q) {
    sum += v;
    absolute += std::abs(v);
  }
  if (q.empty() || !(std::isfinite(absolute) && std::abs(sum) <= 1e-12 * absolute))
    throw std::invalid_argument("expected finite charges and neutral cell");
}

// The neutral-cell dipole or its time derivative. Subtract a common origin
// before summing to reduce loss of precision on long unwrapped trajectories.
inline Vec3 weighted_sum(std::span<const Vec3> samples, std::span<const double> q) {
  if (samples.size() != q.size()) throw std::invalid_argument("site count differs from charge count");
  Vec3 y{};
  for (std::size_t j = 0; j < q.size(); ++j) {
    if (!finite(samples[j])) throw std::invalid_argument("nonfinite trajectory sample");
    y += q[j] * (samples[j] - samples.front());
  }
  if (!finite(y)) throw std::domain_error("nonfinite dipole or current");
  return y;
}

// Accumulate the periodograms of independent scalar channels. Padding to
// 2L also gives the linear (non-circular) tapered autocorrelation by IFFT.
template<class Channel>
SpectralDensity transform(std::size_t frames, std::size_t channels, Sampling s, Channel channel) {
  using calx::transforms::Complex;
  const std::size_t length = s.segment ? s.segment : frames;
  const std::size_t hop = s.hop ? s.hop : length / 2;
  if (length < 4 || length > frames || hop > length || length > std::vector<Complex>().max_size()/2 ||
      !(s.dt_ps > 0 && std::isfinite(s.dt_ps) && s.required_cm >= 0 && std::isfinite(s.required_cm)) ||
      (s.taper != Taper::hann && s.taper != Taper::rectangular))
    throw std::invalid_argument("invalid spectral sampling or taper");
  const std::size_t count = 1 + (frames - length) / hop, n = 2 * length;
  const double nyquist = .5 / (cm_per_ps * s.dt_ps), spacing = nyquist / static_cast<double>(length);
  if (!(std::isfinite(nyquist) && spacing > 0 && s.required_cm < nyquist))
    throw std::invalid_argument("unrepresentable sampling grid or insufficient Nyquist frequency");
  const auto w = s.taper == Taper::hann ? calx::signal::hann(length) : std::vector<double>(length,1.);
  const double power = std::inner_product(w.begin(),w.end(),w.begin(),0.);
  std::vector<Complex> x(n), spectrum(n);
  for (std::size_t segment = 0; segment < count; ++segment) {
    const std::size_t start = segment * hop;
    for (std::size_t d = 0; d < channels; ++d) {
      // Subtract a reference before summing so even a large constant
      // component has exactly zero power after demeaning.
      const double origin = s.demean ? channel(start,d) : 0;
      double mean = 0;
      for (std::size_t j = 0; j < length; ++j) {
        x[j] = channel(start + j, d) - origin;
        if (s.demean) mean += x[j].real();
      }
      mean /= static_cast<double>(length);
      for (std::size_t j = 0; j < length; ++j) x[j] = w[j] * (x[j].real() - mean);
      std::fill(x.begin() + static_cast<std::ptrdiff_t>(length), x.end(), Complex{});
      calx::transforms::fft(x);
      for (std::size_t j = 0; j <= length; ++j) spectrum[j] += std::norm(x[j]);
    }
  }
  SpectralDensity result{s.dt_ps, spacing, nyquist, count, hop, (frames-length) % hop, {}, {}, {}};
  result.wavenumber.reserve(length+1);
  result.density.reserve(length+1);
  for (std::size_t j = 0; j <= length; ++j) {
    spectrum[j] /= power * static_cast<double>(count);
    const bool interior = j != 0 && j != length;
    if (interior) spectrum[n-j] = spectrum[j];
    result.wavenumber.push_back(static_cast<double>(j) * spacing);
    const double value = spectrum[j].real() * (interior ? 2 : 1) * (cm_per_ps * s.dt_ps);
    if (!std::isfinite(value)) throw std::domain_error("spectral power overflow");
    result.density.push_back(value);
  }
  calx::transforms::fft(spectrum,true);
  result.correlation.reserve(length);
  for (std::size_t j = 0; j < length; ++j) {
    if (!std::isfinite(spectrum[j].real())) throw std::domain_error("nonfinite autocorrelation");
    result.correlation.push_back(spectrum[j].real());
  }
  return result;
}
}  // namespace detail

// Sum m_i <v_i(0) dot v_i(t)>. Velocities in nm/ps and masses in Da.
// Projecting out centre-of-mass velocity is independent of time demeaning.
inline SpectralDensity velocity_spectrum(std::span<const Positions> v, std::span<const double> masses,
                                         Sampling s, bool remove_translation = false) {
  const double total = std::accumulate(masses.begin(),masses.end(),0.);
  if (!(total > 0 && std::isfinite(total))) throw std::invalid_argument("invalid total mass");
  std::vector<double> scale;
  for (double m : masses) {
    if (!(m > 0)) throw std::invalid_argument("nonpositive mass");
    scale.push_back(std::sqrt(m));
  }
  std::vector<Vec3> com(v.size());
  for (std::size_t t = 0; t < v.size(); ++t) {
    geometry::validate(v[t], masses);
    if (remove_translation)
      for (std::size_t j = 0; j < masses.size(); ++j) com[t] += (masses[j] / total) * v[t][j];
  }
  return detail::transform(v.size(), 3 * masses.size(), s, [&](std::size_t t, std::size_t d) {
    return scale[d/3] * (v[t][d/3][d%3] - com[t][d%3]);
  });
}

struct Infrared {
  SpectralDensity signal;                 // input dipole or dipole derivative
  std::vector<double> current_density;     // (e nm/ps)^2 per cm^-1

  // Classical approximation to the isotropic Kubo-transformed spectrum.
  // Product of real refractive index and Beer-Lambert coefficient in cm^-1.
  std::vector<double> alpha_times_index(double kelvin, double volume_nm3) const {
    using namespace physis::units::si;
    constexpr double epsilon0 = 8.8541878188e-12; // F/m, CODATA 2022
    constexpr double current_unit = elementary_charge * 1e3; // e nm/ps to C m/s
    if (!(kelvin > 0 && volume_nm3 > 0 && std::isfinite(kelvin) && std::isfinite(volume_nm3)))
      throw std::invalid_argument("IR absorption requires positive temperature and volume");
    // Convert from per wavenumber to per Hz, then divide by 100 for m^-1 to cm^-1.
    const double factor = current_unit * current_unit / (100 * speed_of_light) /
        (6 * epsilon0 * speed_of_light * boltzmann * kelvin * (volume_nm3 * 1e-27)) / 100;
    if (!(factor > 0 && std::isfinite(factor))) throw std::domain_error("unrepresentable absorption scale");
    auto result = current_density;
    for (std::size_t j = 0; j < result.size(); ++j) {
      // Restore the two-sided convention for the Fourier transform of <J(0).J(t)>.
      result[j] *= factor / (j && j + 1 < result.size() ? 2 : 1);
      if (!std::isfinite(result[j])) throw std::domain_error("nonfinite absorption");
    }
    return result;
  }
};

// Input total cell dipoles in e nm. A discontinuous rewrapping of individual
// ions would appear here as broadband power. Use a continuous dipole branch.
inline Infrared dipole_spectrum(std::span<const Vec3> dipoles, Sampling s) {
  for (auto m : dipoles) if (!finite(m)) throw std::invalid_argument("nonfinite cell dipole");
  auto power = detail::transform(dipoles.size(), 3, s,
                                 [&](std::size_t t, std::size_t d) { return dipoles[t][d]; });
  auto current = power.density;
  for (std::size_t j = 0; j < current.size(); ++j) {
    const double omega = 2 * std::numbers::pi * cm_per_ps * power.wavenumber[j]; // rad/ps
    current[j] *= omega * omega;
    if (!std::isfinite(current[j])) throw std::domain_error("nonfinite dipole-derived power");
  }
  return {std::move(power), std::move(current)};
}

// Direct dipole derivatives in e nm/ps, including electronic terms if supplied.
inline Infrared current_spectrum(std::span<const Vec3> derivatives, Sampling s) {
  for (auto j : derivatives) if (!finite(j)) throw std::invalid_argument("nonfinite dipole derivative");
  auto power = detail::transform(derivatives.size(), 3, s,
                                 [&](std::size_t t, std::size_t d) { return derivatives[t][d]; });
  auto current = power.density;
  return {std::move(power), std::move(current)};
}

// Fixed charges. Form the total derivative before correlating to retain
// interference and intermolecular cross terms.
inline Infrared charge_current_spectrum(std::span<const Positions> v, std::span<const double> charges, Sampling s) {
  detail::validate_charges(charges);
  std::vector<Vec3> current;
  current.reserve(v.size());
  for (const auto& frame : v) current.push_back(detail::weighted_sum(frame, charges));
  return current_spectrum(current, s);
}

class FixedChargeTrajectory {
  std::vector<double> charges_, masses_;
  std::vector<Positions> velocities_;
  std::vector<Vec3> dipoles_;
  double start_ = 0, dt_ = 0;

 public:
  explicit FixedChargeTrajectory(std::vector<double> charges) : charges_(std::move(charges)) {
    detail::validate_charges(charges_);
  }

  // Call from a dynamics observer on unwrapped, uniformly spaced frames.
  void append(const dynamics::State& state) {
    state.validate();
    const Vec3 m = detail::weighted_sum(state.x, charges_);
    const auto n = velocities_.size();
    if (!n) {
      masses_ = state.masses;
      start_ = state.time;
    } else {
      if (masses_ != state.masses) throw std::invalid_argument("trajectory masses changed");
      const double elapsed = state.time - start_;
      if (n == 1) dt_ = elapsed;
      const double expected = static_cast<double>(n) * dt_;
      if (!(dt_ > 0 && std::isfinite(elapsed) && std::isfinite(expected) &&
            std::abs(elapsed - expected) <= 1e-7 * dt_ + 1e-9 * expected))
        throw std::invalid_argument("expected regularly spaced trajectory frames");
    }
    velocities_.push_back(state.v);
    dipoles_.push_back(m);
  }

  double dt_ps() const {
    if (velocities_.size() < 2) throw std::logic_error("trajectory needs two times");
    return dt_;
  }
  const auto& charges() const { return charges_; }
  const auto& masses() const { return masses_; }
  const auto& velocities() const { return velocities_; }
  const auto& dipoles() const { return dipoles_; }
};
}  // namespace molecular_science::spectra

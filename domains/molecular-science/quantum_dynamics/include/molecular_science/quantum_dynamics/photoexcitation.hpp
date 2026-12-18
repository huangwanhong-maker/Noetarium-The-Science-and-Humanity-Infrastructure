// Sudden excitation and finite-time absorption in one chosen polarization.
// The dipole is in e bohr, the incident energy and optional Gaussian width in hartree.
// See quantum_dynamics/wavepackets.md for the kernel, normalization and resolution.
#pragma once

#include "split_operator.hpp"

namespace molecular_science::quantum_dynamics::packet {

// Multiply one incident nuclear channel by a vector of vertical dipoles.
// Keep the absolute dipole strength, including coordinate dependence.
template <class Dipole> State excite(const Grid& grid, const Channel& nuclear, std::size_t channels, Dipole transition) {
  if (!channels || nuclear.size() != grid.size())
    throw std::invalid_argument("wavepacket: mismatched excitation dimensions");
  State result(channels, Channel(grid.size()));
  for (std::size_t p = 0; p < grid.size(); ++p) {
    const auto dipole = transition(grid.point(p));
    if (dipole.size() != channels) throw std::invalid_argument("wavepacket: wrong transition dimension");
    for (std::size_t c = 0; c < channels; ++c)
      result[c][p] = dipole[c] * nuclear[p];
  }
  detail::validate(result, channels, grid.size());
  return result;
}

struct AbsorptionGrid {
  Coordinates energy_hartree;   // centered one-period grid, increasing
  Coordinates strength_density; // e^2 bohr^2 / hartree
  double spacing_hartree;
};

class DipoleCorrelation {
  Channel correlation_;
  double dt_;

  Complex coefficient(std::size_t n, double width) const {
    const auto x = width * (n * dt_);
    const auto fejer = 1. - double(n) / correlation_.size();
    return (fejer * std::exp(-.5 * x * x)) * correlation_[n];
  }
  static void validate_width(double width) {
    if (!(width >= 0 && std::isfinite(width))) throw std::invalid_argument("wavepacket: invalid Gaussian broadening");
  }

public:
  // C(t) = exp(+i E_initial t) <mu psi | U(t) | mu psi>. Initial plus equally
  // spaced times. The Fejer weight makes the discrete spectral measure positive
  // in exact arithmetic for a unitary step.
  DipoleCorrelation(const SplitOperator& op, const State& prepared, double initial_hartree, std::size_t steps,
                    std::size_t stride = 1)
      : dt_(stride * op.step().time_au) {
    if (!stride || !steps || steps % stride || !detail::positive(dt_) || op.step().absorber ||
        !std::isfinite(initial_hartree))
      throw std::invalid_argument("wavepacket: unitary forward samples required");
    op.evolve(
        prepared, steps,
        [&](std::size_t, double t, const State& state) {
          const auto c = detail::phase(initial_hartree * t) * overlap(prepared, state);
          if (!detail::finite(c)) throw std::domain_error("wavepacket: unresolved dipole correlation");
          correlation_.push_back(c);
        },
        stride);
  }
  const Channel& values() const { return correlation_; }
  double sample_interval_au() const { return dt_; }
  double strength() const { return correlation_.front().real(); }

  // Direct evaluation is useful for selected photon energies.
  double density(double energy_hartree, double gaussian_sigma_hartree = 0) const {
    validate_width(gaussian_sigma_hartree);
    const double angle = energy_hartree * dt_;
    if (!(std::abs(angle) <= std::numbers::pi)) throw std::invalid_argument("wavepacket: energy outside Nyquist interval");
    long double sum = strength();
    for (std::size_t n = 1; n < correlation_.size(); ++n)
      sum += 2 * (coefficient(n, gaussian_sigma_hartree) * detail::phase(angle * n)).real();
    return detail::checked(sum * dt_ / (2 * std::numbers::pi));
  }

  // Uniform evaluation by the inverse DFT of a Hermitian extension.
  // Extra bins interpolate the finite observation window.
  AbsorptionGrid profile(std::size_t bins, double gaussian_sigma_hartree = 0) const {
    validate_width(gaussian_sigma_hartree);
    if (bins < detail::product(2, correlation_.size()) - 1 || bins > 0xffffffffULL)
      throw std::invalid_argument("wavepacket: insufficient or excessive Fourier bins");
    const double spacing = 2 * std::numbers::pi / dt_ / bins;
    if (!detail::positive(spacing)) throw std::domain_error("wavepacket: unresolved frequency spacing");
    Channel samples(bins);
    samples[0] = strength();
    for (std::size_t n = 1; n < correlation_.size(); ++n) {
      samples[n] = coefficient(n, gaussian_sigma_hartree);
      samples[bins - n] = std::conj(samples[n]);
    }
    calx::transforms::fft(samples, true);
    AbsorptionGrid out{Coordinates(bins), Coordinates(bins), spacing};
    for (std::size_t i = 0; i < bins; ++i) {
      const auto k = i < bins / 2 ? bins - bins / 2 + i : i - bins / 2;
      out.energy_hartree[i] = detail::checked((double(i) - double(bins / 2)) * spacing);
      out.strength_density[i] = detail::checked(samples[k].real() / spacing);
    }
    return out;
  }
};

} // namespace molecular_science::quantum_dynamics::packet

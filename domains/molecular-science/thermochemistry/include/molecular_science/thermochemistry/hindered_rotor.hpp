// One periodic internal coordinate, constant reduced inertia and a real
// Fourier potential. Energies and the kinetic coefficient use cm^-1.
#pragma once

#include <molecular_science/thermochemistry/nuclear.hpp>
#include <calx/linalg/eigen.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::thermochemistry {

inline double torsional_constant(double reduced_inertia_da_nm2) {
  return nuclear_detail::positive(nuclear_detail::kinetic / nuclear_detail::positive(reduced_inertia_da_nm2));
}

struct FourierTerm { double cosine_cm = 0., sine_cm = 0.; };

struct HinderedRotor {
  double kinetic_cm;                    // coefficient of -d^2/dphi^2
  double constant_cm;
  std::vector<FourierTerm> harmonics;   // element k-1 multiplies cos(k phi), sin(k phi)
  unsigned symmetry = 1;                // indistinguishable orientations, distinct from number of wells

  void validate() const {
    nuclear_detail::positive(kinetic_cm);
    if (!std::isfinite(constant_cm) || !symmetry || harmonics.size() > 512)
      throw std::invalid_argument("invalid rotor constant, symmetry or Fourier order");
    for (std::size_t k = 1; k <= harmonics.size(); ++k) {
      const auto [a, b] = harmonics[k - 1];
      if (!(std::isfinite(a) && std::isfinite(b)) || (k % symmetry != 0 && (a != 0 || b != 0)))
        throw std::invalid_argument("nonfinite harmonic or incompatible internal symmetry");
    }
  }

  double operator()(double angle) const {
    validate();
    if (!std::isfinite(angle)) throw std::invalid_argument("nonfinite rotor angle");
    const double x = std::atan2(std::sin(angle), std::cos(angle));
    long double value = constant_cm;
    for (std::size_t k = 1; k <= harmonics.size(); ++k) {
      const auto [a, b] = harmonics[k - 1];
      value += a * std::cos(k * x) + b * std::sin(k * x);
    }
    if (!std::isfinite(double(value))) throw std::range_error("nonfinite torsion energy");
    return double(value);
  }

  // V/2 [1 - cos(period * (phi - minimum_angle))].
  static HinderedRotor cosine(double kinetic_cm, double barrier_cm, unsigned period,
                              unsigned symmetry = 1, double minimum_angle = 0.) {
    if (!period || period > 512 || !(barrier_cm >= 0. && std::isfinite(barrier_cm)) ||
        !std::isfinite(minimum_angle))
      throw std::invalid_argument("invalid cosine potential");
    const auto a = barrier_cm / 2;
    const auto phase = period * std::atan2(std::sin(minimum_angle), std::cos(minimum_angle));
    HinderedRotor rotor{kinetic_cm, a, std::vector<FourierTerm>(period), symmetry};
    rotor.harmonics.back() = {-a * std::cos(phase), -a * std::sin(phase)};
    rotor.validate();
    return rotor;
  }
};

struct RotorFit {
  HinderedRotor rotor;
  double rms_cm, maximum_error_cm;
};

// Equal-weight projection of samples at 2 pi j / N. No duplicated endpoint.
// Constrain Fourier order to multiples of the requested internal symmetry.
inline RotorFit fit_rotor(double kinetic_cm, std::span<const double> samples_cm,
                          std::size_t order, unsigned symmetry = 1) {
  const auto n = samples_cm.size();
  if (order > 512 || n <= 2 * order || !symmetry || n % symmetry)
    throw std::invalid_argument("rotor scan must resolve the order and cover complete symmetry sectors");
  HinderedRotor rotor{kinetic_cm, 0., std::vector<FourierTerm>(order), symmetry};
  long double mean = 0.;
  for (double y : samples_cm) {
    if (!std::isfinite(y)) throw std::invalid_argument("nonfinite scan energy");
    mean += y;
  }
  mean /= n;
  rotor.constant_cm = double(mean);
  constexpr auto turn = 2 * std::numbers::pi_v<long double>;
  for (std::size_t k = 1; k <= order; ++k) {
    if (k % symmetry != 0) continue;
    long double c = 0., s = 0.;
    for (std::size_t j = 0; j < n; ++j) {
      const auto phase = turn * k * j / n;
      c += (samples_cm[j] - mean) * std::cos(phase);
      s += (samples_cm[j] - mean) * std::sin(phase);
    }
    rotor.harmonics[k - 1] = {double(2 * c / n), double(2 * s / n)};
  }
  rotor.validate();
  double rms = 0., largest = 0.;
  for (std::size_t j = 0; j < n; ++j) {
    const auto residual = std::abs(samples_cm[j] - rotor(double(turn * j / n)));
    largest = std::max(largest, residual);
    rms = std::hypot(rms, residual / std::sqrt(double(n)));
  }
  if (!std::isfinite(rms)) throw std::range_error("rotor scan residual overflow");
  return {std::move(rotor), rms, largest};
}

// Real normalized basis 1, sqrt(2) cos(m phi), sqrt(2) sin(m phi)
// under dphi/(2 pi). Integrate the products analytically. Remove the
// constant shift before diagonalizing to preserve small energy splittings.
// Sector r includes both conjugate residues +-r mod symmetry. Supplying
// weights selects explicit statistical degeneracies and removes the divisor.
inline NuclearSpectrum rotor_levels(const HinderedRotor& rotor, std::size_t cutoff,
                                    std::span<const unsigned> sector_weights = {}) {
  rotor.validate();
  if (!cutoff || cutoff > 512 || cutoff < rotor.harmonics.size())
    throw std::invalid_argument("rotor cutoff must cover all harmonics and lie in [1, 512]");
  if (!sector_weights.empty() &&
      (sector_weights.size() != rotor.symmetry / 2 + 1 || cutoff < rotor.symmetry / 2))
    throw std::invalid_argument("rotor statistical weights must cover every conjugate sector");
  const int m = static_cast<int>(cutoff), order = static_cast<int>(rotor.harmonics.size());
  auto c = [&](int k) {
    k = std::abs(k);
    return k && k <= order ? rotor.harmonics[k - 1].cosine_cm / 2 : 0.;
  };
  auto s = [&](int k) {
    const int j = std::abs(k);
    return j && j <= order ? (k > 0 ? .5 : -.5) * rotor.harmonics[j - 1].sine_cm : 0.;
  };
  auto w = [](int i) { return i ? std::numbers::sqrt2 : 1.; };
  calx::linalg::Matrix h(2 * cutoff + 1);
  for (int i = 0; i <= m; ++i) {
    for (int j = 0; j <= i; ++j) {
      h(i, j) = (.5 * w(i) * w(j)) * (c(i - j) + c(i + j));
      if (j) h(m + i, m + j) = c(i - j) - c(i + j);
    }
    if (i) {
      for (int j = 0; j <= m; ++j)
        h(m + i, j) = (.5 * w(i) * w(j)) * (s(i + j) + s(i - j));
      h(i, i) += rotor.kinetic_cm * i * i;
      h(m + i, m + i) += rotor.kinetic_cm * i * i;
    }
  }
  for (double x : h.a)
    if (!std::isfinite(x)) throw std::range_error("nonfinite rotor Hamiltonian");
  std::vector<std::vector<std::size_t>> sectors(std::min<std::size_t>(rotor.symmetry / 2, cutoff) + 1);
  for (std::size_t i = 0; i < h.n; ++i) {
    const auto r = (i <= cutoff ? i : i - cutoff) % rotor.symmetry;
    sectors[std::min(r, rotor.symmetry - r)].push_back(i);
  }
  NuclearSpectrum spectrum{{}, sector_weights.empty() ? rotor.symmetry : 1};
  for (std::size_t r = 0; r < sectors.size(); ++r) {
    const auto g = sector_weights.empty() ? 1U : sector_weights[r];
    if (!g) continue;
    const auto& indices = sectors[r];
    calx::linalg::Matrix block(indices.size());
    for (std::size_t i = 0; i < indices.size(); ++i)
      for (std::size_t j = 0; j <= i; ++j) block(i, j) = h(indices[i], indices[j]);
    const auto energies = calx::linalg::symmetric_eigen(block).values;
    for (double x : energies) {
      const auto energy = rotor.constant_cm + x;
      if (!std::isfinite(energy)) throw std::range_error("nonfinite torsional eigenvalue");
      spectrum.levels.push_back({energy, g});
    }
  }
  if (spectrum.levels.empty()) throw std::invalid_argument("all rotor statistical weights vanish");
  std::sort(spectrum.levels.begin(), spectrum.levels.end(), [](const auto& a, const auto& b) {
    return a.energy_cm < b.energy_cm;
  });
  return spectrum;
}

struct RotorResult {
  NuclearSpectrum spectrum;
  NuclearPartition partition;
  std::size_t cutoff;
  double change;      // successive change in log q, Z/RT, Hthermal/RT and Cp/R
  double tail_bound;  // omitted weighted Boltzmann tail, separate from Ritz error
};

inline RotorResult hindered_rotor(const HinderedRotor& rotor, double temperature,
                                  double tolerance = 1e-8, std::size_t maximum_cutoff = 192,
                                  std::span<const unsigned> sector_weights = {}) {
  detail::check_tp(temperature, bar);
  rotor.validate();
  if (!(tolerance > 0 && tolerance < 1) || maximum_cutoff > 512)
    throw std::invalid_argument("invalid rotor convergence controls");
  std::size_t cutoff = std::max<std::size_t>(4, rotor.harmonics.size());
  if (!sector_weights.empty()) cutoff = std::max<std::size_t>(cutoff, rotor.symmetry / 2);
  if (maximum_cutoff <= cutoff) throw std::invalid_argument("rotor needs two distinct basis sizes");
  const auto max_weight = sector_weights.empty() ? 1U : *std::max_element(sector_weights.begin(), sector_weights.end());
  long double floor = rotor.constant_cm;
  for (auto term : rotor.harmonics) floor -= std::hypot(term.cosine_cm, term.sine_cm);
  const auto rt = gas_constant * temperature;
  const long double beta = static_cast<long double>(kelvin_per_cm) / temperature;
  auto previous = nuclear_partition(rotor_levels(rotor, cutoff, sector_weights), temperature);
  while (cutoff < maximum_cutoff) {
    cutoff = std::min(maximum_cutoff, cutoff + std::max<std::size_t>(4, cutoff / 2));
    auto spectrum = rotor_levels(rotor, cutoff, sector_weights);
    const auto q = nuclear_partition(spectrum, temperature);
    const double change = std::max({std::abs(q.log_q - previous.log_q),
                                    std::abs(q.zero_point - previous.zero_point) / rt,
                                    std::abs(q.thermal_enthalpy - previous.thermal_enthalpy) / rt,
                                    std::abs(q.cp - previous.cp) / gas_constant});

    // Min-max with V >= floor bounds the remaining full-space eigenvalues
    // from below by the paired free-rotor ladder shifted by floor.
    const long double first = cutoff + 1;
    const long double x = beta * (floor - q.ground_cm + first * first * rotor.kinetic_cm);
    const long double step = beta * (2 * first + 1) * rotor.kinetic_cm;
    const double tail = double(nuclear_detail::tail(x, step, 2) * max_weight /
                               (spectrum.symmetry * std::exp(q.log_q)));
    if (change <= tolerance && tail <= tolerance)
      return {std::move(spectrum), q, cutoff, change, tail};
    previous = q;
  }
  throw std::runtime_error("unconverged hindered rotor, increase maximum Fourier cutoff");
}

} // namespace molecular_science::thermochemistry

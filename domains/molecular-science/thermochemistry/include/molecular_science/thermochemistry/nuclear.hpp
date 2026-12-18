// Discrete nuclear levels and their ideal-gas contributions. Energies in
// cm^-1 relative to the potential reference, molar quantities in SI units.
#pragma once

#include <molecular_science/thermochemistry/ideal_gas.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace molecular_science::thermochemistry {

struct NuclearLevel {
  double energy_cm;
  std::uint64_t degeneracy = 1;
};

struct NuclearSpectrum {
  std::vector<NuclearLevel> levels;
  unsigned symmetry = 1;  // conventional divisor, omitted for explicit spin statistics
};

struct NuclearPartition {
  double temperature;
  double ground_cm;  // lowest included level relative to the potential reference
  double log_q;      // ground-referenced natural logarithm, including any divisor
  double zero_point, thermal_enthalpy, entropy, cp;
};

namespace nuclear_detail {
inline double positive(double x) {
  if (!(x > 0. && std::isfinite(x))) throw std::invalid_argument("nuclear motion requires a positive finite scale");
  return x;
}

inline constexpr double da_kg = 1.66053906892e-27;  // CODATA 2022
// h/(8 pi^2 c), in (cm^-1) Da nm^2, with c converted to cm/s.
inline constexpr double kinetic = si::planck /
    (8 * std::numbers::pi * std::numbers::pi * 100 * si::speed_of_light * da_kg * 1.e-18);

// Sum (g + k dg) (1 + (x + k b)^2) exp(-x - k b) for k >= 0.
// A lower bound on each reduced energy gives an upper bound on the
// corresponding term since (1+x^2)exp(-x) has derivative -(x-1)^2 exp(-x).
inline long double tail(long double x, long double b, long double g, long double dg = 0.) {
  if (!(x >= 0 && b > 0)) return std::numeric_limits<long double>::infinity();
  if (x == std::numeric_limits<long double>::infinity()) return 0.;
  const auto u = -1 / std::expm1(-b), r = std::exp(-b);
  if (!std::isfinite(u)) return std::numeric_limits<long double>::infinity();
  if (x > 1e6L) return 0.;  // far below floating-point range even with the u^2 factor
  const long double w = r == 0 ? 0 : b * u;
  const auto p = 1 + x * x;
  const auto a = g * (p + r * (2 * x * w + w * w * (1 + r)));
  const auto c = dg * r * u * (p + 2 * x * w * (1 + r) + w * w * (1 + 4 * r + r * r));
  return std::exp(std::log(a + c) + std::log(u) - x);
}

inline void add(MolecularState& state, const NuclearPartition& q) {
  if (q.temperature != state.temperature) throw std::invalid_argument("inconsistent level temperature");
  state.log_q.vibration += q.log_q;
  state.zero_point += q.zero_point;
  state.thermal_enthalpy += q.thermal_enthalpy;
  state.enthalpy += q.zero_point + q.thermal_enthalpy;
  state.internal_energy += q.zero_point + q.thermal_enthalpy;
  state.entropy += q.entropy;
  state.cp += q.cp;
  state.gibbs += q.zero_point - gas_constant * q.temperature * q.log_q;
  detail::check_state(state);
}
} // namespace nuclear_detail

// Shift first, then accumulate a weighted central moment. A change of
// electronic reference must change only the ground energy of the spectrum.
inline NuclearPartition nuclear_partition(const NuclearSpectrum& spectrum, double temperature) {
  detail::check_tp(temperature, bar);
  if (spectrum.levels.empty() || !spectrum.symmetry)
    throw std::invalid_argument("empty nuclear spectrum or zero symmetry");
  double ground = std::numeric_limits<double>::infinity();
  for (const auto& level : spectrum.levels) {
    if (!std::isfinite(level.energy_cm) || !level.degeneracy)
      throw std::invalid_argument("invalid nuclear energy or degeneracy");
    ground = std::min(ground, level.energy_cm);
  }
  long double sum = 0., mean = 0., variance = 0.;
  for (const auto& level : spectrum.levels) {
    const long double x = (static_cast<long double>(level.energy_cm) - ground) * kelvin_per_cm / temperature;
    if (x > 900) continue;
    const auto weight = level.degeneracy * std::exp(-x);
    if (weight == 0.) continue;
    const auto delta = x - mean;
    variance += delta * delta * (sum * weight / (sum + weight));
    sum += weight;
    mean += delta * weight / sum;
  }
  const double log_q = double(std::log(sum) - std::log(static_cast<long double>(spectrum.symmetry)));
  const double z = gas_constant * kelvin_per_cm * ground;
  const double h = double(gas_constant * temperature * mean);
  const double s = double(gas_constant * (log_q + mean));
  const double cp = double(gas_constant * std::max(0.L, variance / sum));
  for (double x : {log_q, z, h, s, cp})
    if (!std::isfinite(x)) throw std::range_error("nuclear state outside floating-point range");
  return {temperature, ground, log_q, z, h, s, cp};
}

struct ModeReplacement {
  std::size_t mode;  // zero-based index in Molecule::vibration_cm
  NuclearSpectrum spectrum;
};

// Remove the selected RRHO modes before calling ideal_gas. This avoids
// subtraction of large, nearly cancelling harmonic and exact terms.
inline MolecularState replace_modes(const Molecule& molecule, double temperature,
                                    std::span<const ModeReplacement> replacements, double pressure = bar) {
  auto reduced = molecule;
  const auto& frequencies = molecule.vibration_cm;
  std::vector<bool> omit(frequencies.size());
  for (const auto& r : replacements) {
    if (r.mode >= omit.size() || omit[r.mode] || molecule.rotation_cm.empty())
      throw std::invalid_argument("invalid or duplicate vibrational index");
    nuclear_detail::positive(frequencies[r.mode]);
    omit[r.mode] = true;
  }
  reduced.vibration_cm.clear();
  for (std::size_t i = 0; i < frequencies.size(); ++i)
    if (!omit[i]) reduced.vibration_cm.push_back(frequencies[i]);
  auto state = ideal_gas(reduced, temperature, pressure);
  for (const auto& r : replacements) nuclear_detail::add(state, nuclear_partition(r.spectrum, temperature));
  return state;
}

} // namespace molecular_science::thermochemistry

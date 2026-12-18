// Ideal-gas molecular thermochemistry. K, Pa, J/mol, J/(mol K) and cm⁻¹.
// See README.md for the energy reference and partition-function conventions.
#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <physis/units/constants.hpp>

namespace molecular_science::thermochemistry {
namespace si = physis::units::si;

inline constexpr double gas_constant = si::boltzmann * si::avogadro;
inline constexpr double kelvin_per_cm = 100 * si::planck * si::speed_of_light / si::boltzmann;
inline constexpr double bar = 100000;

struct GasState {
  double temperature, pressure;
  double enthalpy, entropy, cp, gibbs, internal_energy;
};

namespace detail {
inline void check_tp(double t, double p) {
  if (!(t > 0 && p > 0 && std::isfinite(t * gas_constant) && std::isfinite(p)))
    throw std::invalid_argument("thermochemistry: expected positive finite T and p");
}
inline void check_state(const GasState& s) {
  if (!(std::isfinite(s.enthalpy) && std::isfinite(s.gibbs) && std::isfinite(s.internal_energy) &&
        std::isfinite(s.entropy) && s.cp > 0 && std::isfinite(s.cp)))
    throw std::domain_error("thermochemistry: invalid heat capacity or nonfinite state");
}
}  // namespace detail

struct ElectronicLevel {
  double excitation_cm;  // relative to the ground state
  unsigned degeneracy;
};

struct Molecule {
  double molar_mass;                    // kg/mol
  std::vector<double> rotation_cm;       // atom {}, linear {B}, nonlinear {A,B,C}
  unsigned symmetry;                     // number of indistinguishable proper rotations
  std::vector<double> vibration_cm;      // one entry per mode, including repeats
  std::vector<ElectronicLevel> electronic{{0, 1}};
  double electronic_energy = 0;          // J/mol, excludes zero-point motion
};

// Adapter for geometry::inertia and the wavenumbers of geometry::vibrations
// at a minimum, after removing rigid displacements. Principal moments ascend.
inline Molecule from_modes(std::span<const double> masses_da, std::array<double, 3> moments_da_nm2,
                           std::vector<double> frequencies_cm, unsigned symmetry) {
  constexpr double dalton = 1.66053906892e-27;  // kg, CODATA 2022
  constexpr double conversion = si::planck / (8 * std::numbers::pi * std::numbers::pi *
                                              100 * si::speed_of_light * dalton * 1e-18);
  double mass = 0;
  for (double x : masses_da) {
    if (!(x > 0 && std::isfinite(x))) throw std::invalid_argument("from_modes: invalid mass");
    mass += x;
  }
  const auto [a, b, c] = moments_da_nm2;
  if (!(mass > 0 && std::isfinite(mass) && symmetry > 0 && a >= 0 && a <= b && b <= c &&
        std::isfinite(c) && c <= a + b + 1e-10 * c))
    throw std::invalid_argument("from_modes: invalid moments, mass or symmetry");
  std::vector<double> rotation;
  if (masses_da.size() == 1) {
    if (c != 0 || symmetry != 1 || !frequencies_cm.empty()) throw std::invalid_argument("from_modes: invalid atom");
  } else {
    const bool linear = a <= 1e-10 * c;
    if (b <= 0 || (masses_da.size() == 2 && !linear) || frequencies_cm.size() != 3 * masses_da.size() - (linear ? 5 : 6))
      throw std::invalid_argument("from_modes: wrong mode count or degenerate rotor");
    if (linear) rotation = {conversion / c};
    else rotation = {conversion / a, conversion / b, conversion / c};
  }
  for (double v : frequencies_cm)
    if (!(v > 0 && std::isfinite(v))) throw std::invalid_argument("from_modes: expected a minimum");
  return {mass * dalton * si::avogadro, std::move(rotation), symmetry, std::move(frequencies_cm)};
}

struct LogPartition {
  double translation = 0, rotation = 0, vibration = 0, electronic = 0;
  double total() const { return translation + rotation + vibration + electronic; }
};

struct MolecularState : GasState {
  LogPartition log_q;        // reference at the lowest vibrational level
  double zero_point;         // harmonic ZPE
  double thermal_enthalpy;   // H(T) − H(0)
};

inline MolecularState ideal_gas(const Molecule& m, double temperature, double pressure = bar) {
  detail::check_tp(temperature, pressure);
  const auto rotors = m.rotation_cm.size();
  if (!(m.molar_mass > 0 && std::isfinite(m.molar_mass) && std::isfinite(m.electronic_energy) &&
        m.symmetry > 0 && (rotors == 0 || rotors == 1 || rotors == 3)) ||
      (rotors == 0 && (m.symmetry != 1 || !m.vibration_cm.empty())))
    throw std::invalid_argument("ideal_gas: invalid mass, energy, atom or rotor");

  const double rt = gas_constant * temperature, log_kt = std::log(si::boltzmann) + std::log(temperature);
  LogPartition q;
  // The volume per molecule kT/p accounts for indistinguishable particles.
  q.translation = log_kt - std::log(pressure) + 1.5 * (std::log(2 * std::numbers::pi) +
                  std::log(m.molar_mass) - std::log(si::avogadro) + log_kt - 2 * std::log(si::planck));
  double h = 2.5, cp = 2.5;  // H_thermal/(RT), Cp/R

  if (rotors) {
    const double power = rotors == 1 ? 1. : 1.5;
    q.rotation = (rotors == 3 ? .5 * std::log(std::numbers::pi) : 0.) - std::log(m.symmetry);
    for (double b : m.rotation_cm) {
      if (!(b > 0 && std::isfinite(b))) throw std::invalid_argument("ideal_gas: invalid rotational constant");
      q.rotation += (power / rotors) * (std::log(temperature) - std::log(kelvin_per_cm) - std::log(b));
    }
    cp += power;
    h += power;
  }

  double zero = 0;
  for (double v : m.vibration_cm) {
    if (!(v > 0 && std::isfinite(v))) throw std::invalid_argument("ideal_gas: frequencies must be positive");
    const double theta = kelvin_per_cm * v, x = theta / temperature;
    zero += .5 * gas_constant * theta;
    if (x > 750) continue;  // frozen mode, still contributes ZPE
    if (!(x > 0)) throw std::range_error("ideal_gas: unresolved reduced frequency");
    const double pop = std::exp(-x), denom = -std::expm1(-x);
    q.vibration -= x < .5 ? std::log(denom) : std::log1p(-pop);
    const double factor = x / denom;
    h += factor * pop;
    cp += factor * factor * pop;
  }

  // Weighted central moment of excitation/(kT) gives the electronic Cp/R.
  double sum = 0, mean = 0, moment = 0;
  bool ground = false;
  for (const auto& level : m.electronic) {
    if (!(level.excitation_cm >= 0 && std::isfinite(level.excitation_cm) && level.degeneracy > 0))
      throw std::invalid_argument("ideal_gas: invalid electronic level");
    ground |= level.excitation_cm == 0;
    const double x = kelvin_per_cm * level.excitation_cm / temperature;
    if (x > 750) continue;
    const double w = level.degeneracy * std::exp(-x);
    if (w == 0) continue;
    sum += w;
    const double delta = x - mean;
    mean += (w / sum) * delta;
    moment += w * delta * (x - mean);
  }
  if (!ground) throw std::invalid_argument("ideal_gas: missing electronic ground state");
  q.electronic = std::log(sum);
  cp += moment / sum;
  h += mean;

  const double base = m.electronic_energy + zero;
  const GasState state{temperature, pressure, base + rt * h, gas_constant * (q.total() + h),
                       gas_constant * cp, base - rt * q.total(), base + rt * (h - 1)};
  detail::check_state(state);
  return {state, q, zero, rt * h};
}

// Two NASA seven-coefficient intervals, with formation enthalpy already
// included in the fit. The input reference pressure is part of the data.
struct Nasa7 {
  double minimum, split, maximum, reference_pressure;
  std::array<double, 7> low, high;

  GasState at(double t, double p = bar) const {
    detail::check_tp(t, p);
    if (!(minimum > 0 && minimum < split && split < maximum && std::isfinite(maximum) &&
          reference_pressure > 0 && std::isfinite(reference_pressure)))
      throw std::invalid_argument("NASA7: invalid temperature intervals or reference pressure");
    if (t < minimum || t > maximum) throw std::out_of_range("NASA7: temperature outside the fit");
    const auto& a = t <= split ? low : high;
    const double cp = a[0] + t * (a[1] + t * (a[2] + t * (a[3] + t * a[4])));
    const double h = a[5] + t * (a[0] + t * (a[1]/2 + t * (a[2]/3 + t * (a[3]/4 + t * a[4]/5))));
    const double s = a[6] + a[0] * std::log(t) + t * (a[1] + t * (a[2]/2 + t * (a[3]/3 + t * a[4]/4)))
                     + std::log(reference_pressure) - std::log(p);
    const GasState state{t, p, gas_constant * h, gas_constant * s, gas_constant * cp,
                         gas_constant * (h - t*s), gas_constant * (h - t)};
    detail::check_state(state);
    return state;
  }
};

struct Reaction {
  double enthalpy, entropy, cp, gibbs, log_k;
};

// Signed stoichiometric numbers, positive for products. Standard states
// must share one energy convention, temperature and reference pressure.
inline Reaction reaction(std::span<const GasState> states, std::span<const double> coefficients) {
  if (states.empty() || states.size() != coefficients.size())
    throw std::invalid_argument("reaction: one stoichiometric number per species");
  const auto& ref = states.front();
  detail::check_tp(ref.temperature, ref.pressure);
  bool product = false, reactant = false;
  long double h = 0, s = 0, cp = 0, g = 0;
  for (std::size_t i = 0; i < states.size(); ++i) {
    const auto& a = states[i];
    const long double nu = coefficients[i];
    detail::check_state(a);
    if (!(a.temperature == ref.temperature && a.pressure == ref.pressure && std::isfinite(nu)))
      throw std::invalid_argument("reaction: inconsistent reference states or invalid coefficient");
    product |= nu > 0;
    reactant |= nu < 0;
    h += nu * a.enthalpy;
    s += nu * a.entropy;
    cp += nu * a.cp;
    g += nu * a.gibbs;
  }
  if (!product || !reactant) throw std::invalid_argument("reaction: need reactants and products");
  const Reaction result{double(h), double(s), double(cp), double(g), double(-g / (gas_constant * ref.temperature))};
  if (!(std::isfinite(result.enthalpy) && std::isfinite(result.entropy) && std::isfinite(result.cp) &&
        std::isfinite(result.gibbs) && std::isfinite(result.log_k)))
    throw std::range_error("reaction: nonfinite result");
  return result;
}

// Eyring rate in (m³/mol)^(molecularity−1)/s, given ΔG‡ in J/mol.
inline double log_tst_rate(double barrier, double temperature, unsigned molecularity = 1,
                           double reference_pressure = bar, double transmission = 1) {
  detail::check_tp(temperature, reference_pressure);
  if (!(std::isfinite(barrier) && molecularity > 0 && transmission > 0 && std::isfinite(transmission)))
    throw std::invalid_argument("log_tst_rate: invalid barrier, molecularity or transmission factor");
  const double rt = gas_constant * temperature;
  const double result = std::log(si::boltzmann / si::planck) + std::log(temperature) + std::log(transmission)
      - barrier / rt + (molecularity - 1) * (std::log(rt) - std::log(reference_pressure));
  if (!std::isfinite(result)) throw std::range_error("log_tst_rate: nonfinite result");
  return result;
}

}  // namespace molecular_science::thermochemistry

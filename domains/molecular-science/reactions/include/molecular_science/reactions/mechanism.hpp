// Closed, isothermal ideal-gas kinetics at fixed volume. All rates and
// concentrations use mol, m³, s, K and J. One Mechanism per temperature.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <numeric>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <calx/integrators/radau.hpp>
#include <molecular_science/graphs/smiles.hpp>
#include <molecular_science/thermochemistry/ideal_gas.hpp>
#include <physis/chemistry/kinetics.hpp>

namespace molecular_science::reactions {

struct Species {
  std::string name;
  graphs::Molecule structure;
  thermochemistry::GasState standard;
};

inline Species from_smiles(std::string name, std::string_view smiles, thermochemistry::GasState standard) {
  auto parsed = graphs::molecule(smiles);
  if (!parsed.ok) throw std::invalid_argument("from_smiles: " + parsed.why);
  return {std::move(name), std::move(parsed.molecule), standard};
}

struct Arrhenius {
  double pre_exponential, exponent = 0, activation_energy = 0;  // A, b, Ea in J/mol
  double log_rate(double temperature) const {
    if (!(temperature > 0 && std::isfinite(temperature) && pre_exponential > 0 &&
          std::isfinite(pre_exponential) && std::isfinite(exponent) && std::isfinite(activation_energy)))
      throw std::invalid_argument("Arrhenius: invalid parameter or temperature");
    const double value = std::log(pre_exponential) + exponent * std::log(temperature)
                       - activation_energy / (thermochemistry::gas_constant * temperature);
    if (!std::isfinite(value)) throw std::range_error("Arrhenius: nonfinite log rate");
    return value;
  }
};

using Side = std::vector<std::pair<std::string, unsigned>>;
struct Reaction {
  std::string name;
  Side reactants, products;
  Arrhenius forward;
};

struct Constants {
  double forward, reverse;
  double log_k, log_kc;  // dimensionless K°, then concentration form in mol/m³
};

struct Flux {
  double forward, reverse;
  double net() const { return forward - reverse; }
};

// Atomic number, mass number. Unspecified isotope is a separate pool (0).
using Nuclide = std::pair<int, int>;
struct Inventory {
  std::map<Nuclide, double> atoms;  // mol of nuclei per m³
  double charge = 0;                // mol of signed elementary charges per m³

  double mass_density(const std::map<Nuclide, double>& kg_per_mol) const {
    double total = 0;
    for (const auto& [key, amount] : atoms) {
      const auto m = kg_per_mol.find(key);
      if (m == kg_per_mol.end() || !(m->second > 0 && std::isfinite(m->second)))
        throw std::invalid_argument("mass_density: supply a positive molar mass for every isotope pool");
      total += m->second * amount;
    }
    if (!std::isfinite(total)) throw std::range_error("mass_density: overflow");
    return total;
  }
};

struct Evolution {
  std::vector<double> concentrations;
  double pressure;    // Pa
  double max_drift;   // max absolute change of a nuclear or charge inventory over accepted steps
  std::size_t accepted, rejected;
};

namespace detail {
using physis::chemistry::Integer;
using physis::chemistry::Rational;
struct Composition {
  std::map<Nuclide, Integer> atoms;
  Integer charge;
};

inline Composition composition(const graphs::Molecule& m) {
  if (m.atoms.empty()) throw std::invalid_argument("mechanism: empty molecule");
  Composition result;
  for (const auto& a : m.atoms) {
    if (a.element <= 0 || std::size_t(a.element) >= graphs::symbols.size() || a.hydrogens < 0 || a.isotope < 0)
      throw std::invalid_argument("mechanism: invalid atom");
    result.atoms[{a.element, a.isotope}] += 1;
    if (a.hydrogens) result.atoms[{1, 0}] += a.hydrogens;
    result.charge += a.charge;
  }
  return result;
}

inline void check_side(const Side& side) {
  std::set<std::string> used;
  if (side.empty()) throw std::invalid_argument("mechanism: empty reaction side");
  unsigned order = 0;
  for (const auto& [name, coefficient] : side) {
    if (!coefficient || !used.insert(name).second || coefficient > std::numeric_limits<unsigned>::max() - order)
      throw std::invalid_argument("mechanism: expected distinct species with positive coefficients and representable order");
    order += coefficient;
  }
}

// Store the binary floating-point value exactly in the physis network.
// The physical input constants themselves have finite precision.
inline Rational as_rational(double k) {
  int exponent;
  const double mantissa = std::frexp(k, &exponent);
  constexpr int digits = std::numeric_limits<double>::digits;
  const Integer numerator(static_cast<long long>(std::ldexp(mantissa, digits)));
  return Rational(numerator) * morphe::arithmetic::pow(Rational(2), exponent - digits);
}

inline double finite(double x) {
  if (!std::isfinite(x)) throw std::range_error("mechanism: nonfinite result");
  return x;
}
}  // namespace detail

class Mechanism {
 public:
  Mechanism(const std::vector<Species>& species, const std::vector<Reaction>& reactions) {
    if (species.empty() || reactions.empty()) throw std::invalid_argument("mechanism: missing species or reactions");
    std::vector<thermochemistry::GasState> states;
    std::set<std::string> names;
    std::map<Nuclide, std::size_t> rows;
    for (const auto& s : species) {
      if (s.name.empty() || !names.insert(s.name).second) throw std::invalid_argument("mechanism: invalid species name");
      net_.species.push_back(s.name);
      states.push_back(s.standard);
      formulas_.push_back(detail::composition(s.structure));
      for (const auto& entry : formulas_.back().atoms) rows.try_emplace(entry.first, rows.size());
    }
    morphe::algebra::Matrix atoms(rows.size(), species.size());
    std::vector<detail::Integer> charges;
    for (std::size_t i = 0; i < species.size(); ++i) {
      for (const auto& [key, count] : formulas_[i].atoms) atoms(rows.at(key), i) = count;
      charges.push_back(formulas_[i].charge);
    }
    names.clear();
    for (const auto& r : reactions) {
      if (r.name.empty() || !names.insert(r.name).second) throw std::invalid_argument("mechanism: invalid reaction name");
      detail::check_side(r.reactants);
      detail::check_side(r.products);
      net_.add(r.name + " forward", r.reactants, r.products, 1);
      net_.add(r.name + " reverse", r.products, r.reactants, 1);
    }
    if (!physis::chemistry::balance(net_, atoms, charges).balanced())
      throw std::invalid_argument("mechanism: reaction violates elemental, isotope or charge balance");

    const auto& ref = states.front();
    rt_ = thermochemistry::gas_constant * ref.temperature;
    std::vector<double> nu(states.size());
    for (std::size_t r = 0; r < reactions.size(); ++r) {
      changes_.emplace_back();
      for (std::size_t i = 0; i < nu.size(); ++i) {
        nu[i] = static_cast<double>(net_.change(i, 2*r));
        if (nu[i]) changes_.back().emplace_back(i, nu[i]);
      }
      const double log_k = thermochemistry::reaction(states, nu).log_k;
      const double change = std::accumulate(nu.begin(), nu.end(), 0.);
      const double log_kc = log_k + change * (std::log(ref.pressure) - std::log(rt_));
      const double log_kf = reactions[r].forward.log_rate(ref.temperature);
      const double kf = detail::finite(std::exp(log_kf)), kr = detail::finite(std::exp(log_kf - log_kc));
      if (!(kf > 0 && kr > 0)) throw std::range_error("mechanism: rate constant underflow");
      rates_.push_back({kf, kr, log_k, log_kc});
      net_.reactions[2*r].rate = detail::as_rational(kf);
      net_.reactions[2*r+1].rate = detail::as_rational(kr);
    }
  }

  const physis::chemistry::Network& network() const { return net_; }
  const std::vector<Constants>& constants() const { return rates_; }

  Inventory inventory(std::span<const double> c) const {
    check(c);
    Inventory result;
    for (std::size_t i = 0; i < c.size(); ++i) {
      for (const auto& [key, count] : formulas_[i].atoms)
        result.atoms[key] = detail::finite(result.atoms[key] + c[i] * count.to_double());
      result.charge = detail::finite(result.charge + c[i] * formulas_[i].charge.to_double());
    }
    return result;
  }

  double pressure(std::span<const double> c) const {
    check(c);
    return detail::finite(rt_ * std::accumulate(c.begin(), c.end(), 0.));
  }

  std::vector<Flux> fluxes(std::span<const double> c) const {
    check(c);
    std::vector<Flux> result;
    for (std::size_t r = 0; r < rates_.size(); ++r) result.push_back({rate(2*r, c), rate(2*r+1, c)});
    return result;
  }

  std::vector<double> derivative(std::span<const double> c) const {
    check(c);
    std::vector<double> result(c.size());
    field(c, result);
    return result;
  }

  Evolution integrate(std::span<const double> initial, double seconds,
                      double relative = 1e-9, double absolute = 1e-12) const {
    if (!(seconds >= 0 && std::isfinite(seconds) && relative > 0 && std::isfinite(relative)
          && absolute > 0 && std::isfinite(absolute))) throw std::invalid_argument("integrate: invalid duration or tolerance");
    const auto start = inventory(initial);
    calx::integrators::RadauOptions options;
    options.relative = relative;
    options.absolute = absolute;
    double drift = 0;
    auto out = calx::integrators::radau(
      [&](double, const auto& c, auto& dc) { field(c, dc); },
      [&](double, const auto& c, auto& j) { jacobian(c, j); },
      0., {initial.begin(), initial.end()}, seconds, options,
      [&](const calx::integrators::RadauStep& step) {
        const auto current = inventory(step.y1);
        for (const auto& [key, count] : current.atoms) drift = std::max(drift, std::abs(count - start.atoms.at(key)));
        drift = std::max(drift, std::abs(current.charge - start.charge));
        return true;
      });
    const double p = pressure(out.y);
    return {std::move(out.y), p, drift, out.accepted, out.rejected};
  }

 private:
  physis::chemistry::Network net_;
  std::vector<detail::Composition> formulas_;
  std::vector<Constants> rates_;
  // Update only species with a nonzero net coefficient. Unchanged
  // catalysts can still appear in the rate law and its derivatives.
  std::vector<std::vector<std::pair<std::size_t, double>>> changes_;
  double rt_;

  void check(std::span<const double> c) const {
    if (c.size() != formulas_.size()) throw std::invalid_argument("mechanism: expected one concentration per species");
    for (double x : c)
      if (!(x >= 0 && std::isfinite(x))) throw std::domain_error("mechanism: negative or nonfinite concentration");
  }

  // Differentiate the monomial directly, so zero concentrations also work.
  // Newton trial stages can be negative. Accepted steps are checked.
  double rate(std::size_t r, std::span<const double> c, std::size_t differentiate = std::size_t(-1)) const {
    double v = r % 2 ? rates_[r/2].reverse : rates_[r/2].forward;
    for (const auto& [i, power] : net_.reactions[r].reactants)
      v *= std::pow(c[i], double(power - (i == differentiate)));
    return detail::finite(v);
  }

  void field(std::span<const double> c, std::vector<double>& dc) const {
    std::fill(dc.begin(), dc.end(), 0.);
    for (std::size_t r = 0; r < net_.reactions.size(); r += 2) {
      const double v = rate(r, c) - rate(r+1, c);
      for (const auto& [i, nu] : changes_[r/2]) dc[i] += nu * v;
    }
    for (double x : dc) detail::finite(x);
  }

  void jacobian(std::span<const double> c, calx::linalg::Matrix& j) const {
    for (std::size_t r = 0; r < net_.reactions.size(); ++r) {
      const auto& step = net_.reactions[r];
      for (const auto& [k, power] : step.reactants) {
        const double dv = (r % 2 ? -1. : 1.) * power * rate(r, c, k);
        for (const auto& [i, nu] : changes_[r/2]) j(i, k) += nu * dv;
      }
    }
    for (double x : j.a) detail::finite(x);
  }
};

}  // namespace molecular_science::reactions

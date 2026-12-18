// Chemical evidence as linear functionals of standard-state parameters.
// Energies J/mol, entropies and heat capacities J/(mol K), T in K.
// See the thermonet guide for the temperature basis and convention.
#pragma once

#include <molecular_science/thermochemistry/ideal_gas.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace chemistry::thermonet {

using Vector = std::vector<double>;
inline constexpr double R = molecular_science::thermochemistry::gas_constant;

struct Species {
  std::string name;
  // Conserved component counts in consistent order (optional signed charge).
  std::vector<int> composition;
};

enum class Property { enthalpy, entropy, heat_capacity, gibbs, log_equilibrium };

namespace detail {
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("thermonet: nonfinite arithmetic");
  return x;
}
inline void validate(std::span<const double> a, std::size_t n) {
  if (a.size() != n || !std::all_of(a.begin(), a.end(), [](double x) { return std::isfinite(x); }))
    throw std::invalid_argument("thermonet: invalid vector size or value");
}
inline double dot(std::span<const double> x, std::span<const double> y) {
  if (x.size() != y.size()) throw std::invalid_argument("thermonet: dot product dimensions");
  long double s = 0;
  for (std::size_t i = 0; i < x.size(); ++i)
    s += static_cast<long double>(x[i]) * y[i];
  return finite(static_cast<double>(s));
}
} // namespace detail

class ThermalModel {
  std::vector<Species> species_;
  double reference_, low_, high_;
  unsigned degree_;

  // Per-species coefficients are H(reference)/reference, S(reference),
  // then Cp's monomial coefficients in x=(T-reference)/reference.
  Vector kernel(Property p, double t) const {
    if (!(low_ <= t && t <= high_)) throw std::out_of_range("thermonet: temperature outside interval");
    const double x = (t - reference_) / reference_;
    Vector out(stride());
    double power = 1;
    double integral = std::abs(x) < 0.5 ? std::log1p(x) : std::log(t) - std::log(reference_);
    for (unsigned j = 0; j <= degree_; ++j) {
      const double dh = power * x / (j + 1);
      double ds = integral, dg = dh - (t / reference_) * ds;
      if (std::abs(x) < 0.25) {
        // Integrate x^j/(1+x), then integrate once more for -G.
        // Direct subtraction near the reference can lose every digit.
        ds = dg = 0;
        double term = power * x;
        for (unsigned n = 0; n < 32; ++n) {
          const double inc = term / (j + n + 1);
          ds += inc;
          dg -= inc * x / (j + n + 2);
          term *= -x;
        }
      }
      switch (p) {
      case Property::enthalpy:
        out[0] = reference_;
        out[j + 2] = reference_ * dh;
        break;
      case Property::entropy:
        out[1] = 1;
        out[j + 2] = ds;
        break;
      case Property::heat_capacity:
        out[j + 2] = power;
        break;
      case Property::gibbs:
      case Property::log_equilibrium:
        out[0] = reference_;
        out[1] = -t;
        out[j + 2] = reference_ * dg;
        break;
      default:
        throw std::invalid_argument("thermonet: unknown property");
      }
      integral = dh - integral;
      power *= x;
    }
    for (auto& y : out) {
      if (p == Property::log_equilibrium) y = -y / t / R;
      detail::finite(y);
    }
    return out;
  }

public:
  ThermalModel(std::vector<Species> species, double reference, double low, double high, unsigned cp_degree = 0)
      : species_(std::move(species)), reference_(reference), low_(low), high_(high), degree_(cp_degree) {
    if (species_.empty() || species_[0].composition.empty() || cp_degree > 2 ||
        !(0 < low && low <= reference && reference <= high && low < high && std::isfinite(high)))
      throw std::invalid_argument("thermonet: invalid species or thermal basis");
    if (size() > Vector().max_size() / stride()) throw std::length_error("thermonet: coefficient count");
    std::set<std::string> names;
    for (const auto& s : species_) {
      if (s.name.empty() || !names.insert(s.name).second || s.composition.size() != species_[0].composition.size() ||
          std::all_of(s.composition.begin(), s.composition.end(), [](int x) { return x == 0; }))
        throw std::invalid_argument("thermonet: distinct species names and nonzero matching compositions required");
    }
  }
  std::size_t size() const { return species_.size(); }
  std::size_t stride() const { return 3 + degree_; }
  std::size_t parameters() const { return size() * stride(); }
  const Species& species(std::size_t i) const { return species_.at(i); }
  double reference() const { return reference_; }

  // Absolute species rows must use one consistent thermochemical convention.
  Vector standard(std::size_t i, Property p, double t) const {
    if (i >= size()) throw std::out_of_range("thermonet: unknown species");
    if (p == Property::log_equilibrium) throw std::invalid_argument("thermonet: ln K requires a reaction");
    const auto v = kernel(p, t);
    Vector row(parameters());
    std::copy(v.begin(), v.end(), row.begin() + i * stride());
    return row;
  }

  // Products positive. Verify all supplied conserved components before
  // assembling the stoichiometric sum of standard-state rows.
  Vector reaction(std::span<const double> nu, Property p, double t) const {
    detail::validate(nu, size());
    if (*std::min_element(nu.begin(), nu.end()) >= 0 || *std::max_element(nu.begin(), nu.end()) <= 0)
      throw std::invalid_argument("thermonet: reaction needs both sides");
    for (std::size_t j = 0; j < species_[0].composition.size(); ++j) {
      long double diff = 0, scale = 0;
      for (std::size_t i = 0; i < size(); ++i) {
        const auto v = static_cast<long double>(nu[i]) * species_[i].composition[j];
        diff += v;
        scale += std::abs(v);
      }
      if (!std::isfinite(scale) || std::abs(diff) > 128 * std::numeric_limits<double>::epsilon() * scale)
        throw std::invalid_argument("thermonet: unbalanced reaction");
    }
    const auto v = kernel(p, t);
    Vector row(parameters());
    for (std::size_t i = 0; i < size(); ++i)
      for (std::size_t j = 0; j < v.size(); ++j)
        row[i * stride() + j] = detail::finite(nu[i] * v[j]);
    return row;
  }
};

// For an elementary reversible reaction of ideal gases in consistent
// mol/m^3 concentration units, convert measured rate constants to ln K.
// The molecular-science reactions module implements the forward model.
inline double log_equilibrium_from_rates(double forward, double reverse, double delta_nu, double t,
                                         double standard_pressure = 100000) {
  if (!(forward > 0 && reverse > 0 && t > 0 && standard_pressure > 0 && std::isfinite(forward) && std::isfinite(reverse) &&
        std::isfinite(delta_nu) && std::isfinite(t) && std::isfinite(standard_pressure)))
    throw std::invalid_argument("thermonet: invalid rate data");
  return detail::finite(std::log(forward) - std::log(reverse) +
                        delta_nu * (std::log(R) + std::log(t) - std::log(standard_pressure)));
}

} // namespace chemistry::thermonet

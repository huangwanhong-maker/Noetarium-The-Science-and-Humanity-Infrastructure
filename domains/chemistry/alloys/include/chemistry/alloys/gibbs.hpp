// Binary phases at fixed pressure. Energies in J/mol of atoms, entropy
// and heat capacity in J/(mol K). x always denotes mole fraction B.
#pragma once

#include <physis/units/constants.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <utility>
#include <variant>
#include <vector>

namespace chemistry::alloys {

using Real = long double;
inline constexpr Real R = physis::units::si::boltzmann * physis::units::si::avogadro;
inline constexpr Real standard_K = 298.15L;

struct Term {
  Real h = 0, s = 0, cp = 0; // enthalpy and entropy at standard_K, constant heat capacity
};
struct Solution {
  Term a, b;
  std::vector<Term> interaction; // Redlich-Kister L_j(T) multiplies x(1-x)(1-2x)^j
};
struct Compound {
  Real x;
  Term value; // fixed composition, including pure phases
};
using Phase = std::variant<Solution, Compound>;
using Model = std::vector<Phase>;

struct Properties {
  Real gibbs, enthalpy, entropy, heat_capacity;
};
struct Derivatives {
  Real slope, curvature; // g_x, g_xx
  Real enthalpy_slope, entropy_slope;
  Real mu_a, mu_b;
};
struct State {
  Properties energy;
  std::optional<Derivatives> derivatives; // interior of a solution only
};

namespace detail {
inline Real finite(Real y) {
  if (!std::isfinite(y)) throw std::overflow_error("alloys: nonfinite thermodynamic result");
  return y;
}
inline void temperature(Real t) {
  if (!(t > 0 && std::isfinite(t))) throw std::invalid_argument("alloys: expected an absolute temperature");
}
inline void composition(Real x) {
  if (!(x >= 0 && x <= 1)) throw std::invalid_argument("alloys: expected a fraction in [0,1]");
}
inline void validate(Term t) {
  if (!std::isfinite(t.h) || !std::isfinite(t.s) || !std::isfinite(t.cp))
    throw std::invalid_argument("alloys: nonfinite Gibbs coefficient");
}
inline void validate(const Solution& s) {
  validate(s.a);
  validate(s.b);
  if (s.interaction.size() > 7) throw std::invalid_argument("alloys: at most seven Redlich-Kister terms");
  for (auto c : s.interaction)
    validate(c);
}

struct Polynomial {
  Real value = 0, first = 0, second = 0;
  void append(Real y, Real c) {
    second = second * y + 2 * first;
    first = first * y + value;
    value = value * y + c;
  }
  Real slope(Real x) const { return (1 - 2 * x) * value - 2 * x * (1 - x) * first; }
  Real curvature(Real x) const { return -2 * value - 4 * (1 - 2 * x) * first + 4 * x * (1 - x) * second; }
};
} // namespace detail

inline Properties thermal(Term c, Real t) {
  detail::temperature(t);
  detail::validate(c);
  auto h = detail::finite(c.h + c.cp * (t - standard_K));
  auto s = detail::finite(c.s + c.cp * std::log(t / standard_K));
  return {detail::finite(h - t * s), h, s, c.cp};
}

// Liquid relative to a pure solid of the same element. Supports
// a constant heat capacity difference between liquid and solid.
inline Term fusion(Real melting_K, Real heat, Real delta_cp = 0) {
  detail::temperature(melting_K);
  if (!(heat > 0 && std::isfinite(heat) && std::isfinite(delta_cp)))
    throw std::invalid_argument("alloys: invalid heat of fusion or heat capacity difference");
  return {detail::finite(heat - delta_cp * (melting_K - standard_K)),
          detail::finite(heat / melting_K - delta_cp * std::log(melting_K / standard_K)), delta_cp};
}

inline Real mole_fraction(Real mass_b, Real molar_mass_a, Real molar_mass_b) {
  detail::composition(mass_b);
  if (!(molar_mass_a > 0 && molar_mass_b > 0 && std::isfinite(molar_mass_a) && std::isfinite(molar_mass_b)))
    throw std::invalid_argument("alloys: invalid molar masses");
  auto v = mass_b * molar_mass_a;
  return detail::finite(v / (v + (1 - mass_b) * molar_mass_b));
}

namespace detail {
// Use zero mixing for derivatives with respect to model coefficients.
// The ideal configurational entropy does not depend on those parameters.
inline State solution(const Solution& s, Real t, Real x, Real mixing) {
  detail::validate(s);
  detail::composition(x);
  auto a = thermal(s.a, t), b = thermal(s.b, t);
  if (x == 0 || x == 1) return {x == 0 ? a : b, {}};
  const auto y = 1 - 2 * x, q = x * (1 - x);
  detail::Polynomial enthalpy, entropy, cp;
  for (auto i = s.interaction.rbegin(); i != s.interaction.rend(); ++i) {
    auto p = thermal(*i, t);
    enthalpy.append(y, p.enthalpy);
    entropy.append(y, p.entropy);
    cp.append(y, p.heat_capacity);
  }
  auto lx = std::log(x), la = std::log1p(-x);
  using detail::finite;
  auto h = finite(std::lerp(a.enthalpy, b.enthalpy, x) + q * enthalpy.value);
  auto sigma = finite(std::lerp(a.entropy, b.entropy, x) + q * entropy.value - mixing * ((1 - x) * la + x * lx));
  auto cv = finite(std::lerp(a.heat_capacity, b.heat_capacity, x) + q * cp.value);
  auto g = finite(h - t * sigma);
  auto dh = finite(b.enthalpy - a.enthalpy + enthalpy.slope(x));
  auto ds = finite(b.entropy - a.entropy + entropy.slope(x) - mixing * (lx - la));
  auto slope = finite(dh - t * ds);
  auto curvature = finite(mixing * t / q + enthalpy.curvature(x) - t * entropy.curvature(x));
  return {{g, h, sigma, cv}, Derivatives{slope, curvature, dh, ds, finite(g - x * slope), finite(g + (1 - x) * slope)}};
}

} // namespace detail

inline State evaluate(const Solution& s, Real t, Real x) { return detail::solution(s, t, x, R); }

inline State evaluate(const Phase& phase, Real t, Real x) {
  if (auto* s = std::get_if<Solution>(&phase)) return evaluate(*s, t, x);
  const auto& line = std::get<Compound>(phase);
  detail::composition(x);
  if (x != line.x) throw std::invalid_argument("alloys: composition differs from fixed phase");
  return {thermal(line.value, t), {}};
}
} // namespace chemistry::alloys

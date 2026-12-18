// Excess Gibbs potentials for liquid mixtures. Inputs use kelvin and
// mole amounts. All derivatives follow from the same extensive potential.
#pragma once

#include <calx/differentiation/jet.hpp>
#include <physis/units/constants.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>

namespace chemistry::phases::liquid {

inline constexpr double R = physis::units::si::boltzmann * physis::units::si::avogadro;

namespace detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}

inline double finite(double v) {
  if (!std::isfinite(v)) throw std::overflow_error("liquid: nonfinite thermodynamic function or derivative");
  return v;
}
template <class Scalar> Scalar positive_exp(const Scalar& log_ratio) {
  using std::exp;
  auto v = exp(log_ratio);
  if (!(v > 0) || !std::isfinite(calx::differentiation::value(v)))
    throw std::overflow_error("liquid: interaction exponential out of range");
  return v;
}

template <class Scalar, std::size_t N> Scalar sum(const std::array<Scalar, N>& n) {
  Scalar total = 0;
  for (auto& x : n)
    total += x;
  return total;
}
} // namespace detail

// Dimensionless a + b/T + c log(T / 1 K) + d T for T given in kelvin.
struct Law {
  double a = 0, b = 0, c = 0, d = 0;
  bool zero() const { return a == 0 && b == 0 && c == 0 && d == 0; }
  template <class Scalar> Scalar operator()(const Scalar& T) const {
    using std::log;
    return a + b / T + c * log(T) + d * T;
  }
};
template <std::size_t N> using Parameters = std::array<std::array<Law, N>, N>;

template <std::size_t N> struct Nrtl {
  static constexpr std::size_t count = N;
  Parameters<N> tau{}, alpha{};

  template <class Scalar> Scalar operator()(const Scalar& T, const std::array<Scalar, N>& n) const {
    for (std::size_t i = 0; i < N; ++i)
      detail::require(tau[i][i].zero(), "NRTL: diagonal tau must vanish");
    return potential(
        n, [&](std::size_t i, std::size_t j) { return tau[i][j](T); },
        [&](std::size_t i, std::size_t j) { return alpha[i][j](T); });
  }

  // G^E/(RT) for amounts n. The inner sums run down column i.
  template <class Scalar, class Tau, class Alpha>
  static Scalar potential(const std::array<Scalar, N>& n, Tau interaction, Alpha nonrandomness) {
    Scalar excess = 0;
    for (std::size_t i = 0; i < N; ++i) {
      Scalar num = 0, den = 0;
      for (std::size_t j = 0; j < N; ++j) {
        const auto t = interaction(j, i);
        const auto a = nonrandomness(j, i);
        detail::require(a >= 0, "NRTL: negative nonrandomness parameter");
        const auto local = n[j] * detail::positive_exp(-a * t);
        den += local;
        num += local * t;
      }
      excess += n[i] * num / den;
    }
    return excess;
  }
};

template <std::size_t N> struct Wilson {
  static constexpr std::size_t count = N;
  Parameters<N> log_lambda{}; // includes liquid volume ratios

  template <class Scalar> Scalar operator()(const Scalar& T, const std::array<Scalar, N>& n) const {
    using std::log;
    const auto total = detail::sum(n);
    Scalar excess = 0;
    for (std::size_t i = 0; i < N; ++i) {
      detail::require(log_lambda[i][i].zero(), "Wilson: diagonal Lambda must equal one");
      Scalar den = 0;
      for (std::size_t j = 0; j < N; ++j)
        den += n[j] * detail::positive_exp(log_lambda[i][j](T));
      excess -= n[i] * log(den / total);
    }
    return excess;
  }
};

template <std::size_t N> struct Uniquac {
  static constexpr std::size_t count = N;
  std::array<double, N> r{}, q{}; // relative van der Waals volume and area
  Parameters<N> log_tau{};
  double coordination = 10;

  template <class Scalar> Scalar operator()(const Scalar& T, const std::array<Scalar, N>& n) const {
    using std::log;
    detail::require(coordination > 0 && std::isfinite(coordination), "UNIQUAC: require positive coordination");
    const auto total = detail::sum(n);
    Scalar volume = 0, area = 0, excess = 0;
    for (std::size_t i = 0; i < N; ++i) {
      detail::require(r[i] > 0 && q[i] > 0 && std::isfinite(r[i]) && std::isfinite(q[i]),
                      "UNIQUAC: require positive sizes and areas");
      detail::require(log_tau[i][i].zero(), "UNIQUAC: diagonal tau must equal one");
      volume += r[i] * n[i];
      area += q[i] * n[i];
    }
    for (std::size_t i = 0; i < N; ++i) {
      Scalar local = 0;
      for (std::size_t j = 0; j < N; ++j)
        local += n[j] * q[j] * detail::positive_exp(log_tau[j][i](T));
      // Cancel each x_i analytically so the infinite-dilution limit is finite.
      excess += n[i] * (log(r[i] * total / volume) + .5 * coordination * q[i] * log(q[i] * volume / (r[i] * area)) -
                        q[i] * log(local / area));
    }
    return excess;
  }
};

struct Margules {
  static constexpr std::size_t count = 2;
  Law first{}, second{}; // limiting log gamma of each solute

  template <class Scalar> Scalar operator()(const Scalar& T, const std::array<Scalar, 2>& n) const {
    const auto total = detail::sum(n);
    return n[0] * n[1] * (first(T) * n[1] + second(T) * n[0]) / (total * total);
  }
};

template <std::size_t N> struct Properties {
  std::array<double, N> fractions, log_gamma;
  double reduced_excess;                            // g^E / (RT)
  double reduced_mixing;                            // (g^ideal_mix + g^E) / (RT)
  double gibbs, enthalpy, entropy, heat_capacity;   // molar excesses J/mol, J/(mol K)
  std::array<double, N> partial_enthalpy;           // partial molar excess enthalpies
  std::array<std::array<double, N>, N> derivatives; // d log_gamma[i] / d n[j] at one total mole
};

// Differentiate G^E/(RT) in independent mole numbers and temperature.
// The potential must be homogeneous of degree one in the mole numbers.
template <class Model> auto evaluate(const Model& model, double T, const std::array<double, Model::count>& amounts) {
  constexpr auto N = Model::count;
  static_assert(N >= 2);
  detail::require(T > 0 && std::isfinite(T), "liquid: invalid temperature");
  for (double x : amounts)
    detail::require(x >= 0 && std::isfinite(x), "liquid: invalid amount");
  const double largest = *std::max_element(amounts.begin(), amounts.end());
  detail::require(largest > 0, "liquid: at least one component must be present");
  double total = 0;
  for (double x : amounts)
    total += x / largest;
  std::array<double, N + 1> coordinates;
  for (std::size_t i = 0; i < N; ++i)
    coordinates[i] = (amounts[i] / largest) / total;
  coordinates[N] = T;
  auto input = calx::differentiation::variables(coordinates);
  std::array<calx::differentiation::Jet<N + 1>, N> n;
  std::copy_n(input.begin(), N, n.begin());
  const auto f = model(input[N], n);
  using detail::finite;
  Properties<N> s{};
  s.reduced_mixing = s.reduced_excess = finite(f.v);
  s.gibbs = finite(R * T * f.v);
  s.enthalpy = finite(-R * T * T * f.d[N]);
  s.entropy = finite(-R * (f.v + T * f.d[N]));
  s.heat_capacity = finite(-R * T * (2 * f.d[N] + T * f.h[N][N]));
  for (std::size_t i = 0; i < N; ++i) {
    const double x = coordinates[i];
    s.fractions[i] = x;
    if (x > 0) s.reduced_mixing += x * std::log(x);
    s.log_gamma[i] = finite(f.d[i]);
    s.partial_enthalpy[i] = finite(-R * T * T * f.h[i][N]);
    for (std::size_t j = 0; j < N; ++j)
      s.derivatives[i][j] = finite(f.h[i][j]);
  }
  return s;
}

template <std::size_t N> struct Bubble {
  double pressure; // Pa
  std::array<double, N> vapor;
};

// Modified Raoult law, ideal vapor and negligible liquid pressure correction.
// Stability of the assumed single liquid must be established separately.
template <std::size_t N> Bubble<N> bubble(const Properties<N>& s, const std::array<double, N>& saturation) {
  std::array<double, N> logp{};
  double shift = -std::numeric_limits<double>::infinity();
  for (std::size_t i = 0; i < N; ++i) {
    detail::require(std::isfinite(saturation[i]) && saturation[i] > 0, "bubble: invalid pure vapor pressure");
    const double x = s.fractions[i];
    detail::require(x >= 0 && x <= 1 && std::isfinite(s.log_gamma[i]), "bubble: invalid liquid state");
    logp[i] = x > 0 ? std::log(x) + s.log_gamma[i] + std::log(saturation[i]) : -std::numeric_limits<double>::infinity();
    shift = std::max(shift, logp[i]);
  }
  detail::require(std::isfinite(shift) && std::abs(detail::sum(s.fractions) - 1) < 1e-12,
                  "bubble: invalid mole fractions");
  Bubble<N> result{};
  double total = 0;
  for (std::size_t i = 0; i < N; ++i) {
    result.vapor[i] = std::exp(logp[i] - shift);
    total += result.vapor[i];
  }
  result.pressure = detail::positive_exp(shift + std::log(total));
  for (auto& p : result.vapor)
    p /= total;
  return result;
}
} // namespace chemistry::phases::liquid

// Acid families in a closed aqueous solution. Numeric molalities relative to 1 mol/kg.
#pragma once
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <vector>
#include <span>

namespace chemistry::solutions {
struct Acid {
  double total;
  int charge;              // fully protonated
  std::vector<double> pka; // successive thermodynamic dissociations
};
struct Ion {
  double amount;
  int charge;
};
struct Mixture {
  std::vector<Acid> acids;
  std::vector<Ion> spectators;
  double pkw = 14;
};
enum class Model { ideal, davies };
inline double log_gamma(double charge, double ionic_strength, Model model) {
  if (!(ionic_strength >= 0 && std::isfinite(ionic_strength) && std::isfinite(charge)))
    throw std::invalid_argument("invalid activity arguments");
  if (model == Model::ideal) return 0;
  if (ionic_strength > .5) throw std::domain_error("outside Davies range");
  const double s = std::sqrt(ionic_strength);
  return -.509 * charge * charge * (s / (1 + s) - .3 * ionic_strength);
}
struct Solution {
  double ph, hydrogen, hydroxide, strength, charge_residual;
  std::vector<std::vector<double>> populations;
};
namespace detail {
inline void validate(const Mixture& mix) {
  auto valid = [](double x) { return x >= 0 && std::isfinite(x); };
  if (!(mix.pkw > 0 && mix.pkw < 40)) throw std::invalid_argument("invalid water pKw");
  for (auto [m, z] : mix.spectators)
    if (!valid(m) || !z || std::abs(double(z)) > 20) throw std::invalid_argument("invalid spectator ion");
  for (auto& a : mix.acids) {
    if (!valid(a.total) || a.pka.empty() || a.pka.size() > 20 || std::abs(double(a.charge)) > 20)
      throw std::invalid_argument("invalid analytical acid family");
    for (double k : a.pka)
      if (!std::isfinite(k) || std::abs(k) > 100) throw std::invalid_argument("invalid pKa");
  }
}
inline Solution evaluate(const Mixture& mix, double ph, double strength, Model model) {
  auto g = [&](double z) { return log_gamma(z, strength, model); };
  const double h = std::pow(10., -ph - g(1)), oh = std::pow(10., ph - mix.pkw - g(-1));
  Solution state{ph, h, oh, (h + oh) / 2, 0, {}};
  double compensation = 0;
  auto add = [&](double c, double z) {
    // Neumaier compensation retains small populations between cancelling terms.
    const double before = state.charge_residual, term = c * z;
    state.charge_residual += term;
    compensation += std::abs(before) >= std::abs(term) ? (before - state.charge_residual) + term
                                                       : (term - state.charge_residual) + before;
    state.strength += .5 * z * z * c;
  };
  for (auto ion : mix.spectators)
    add(ion.amount, ion.charge);
  for (auto& a : mix.acids) {
    std::vector<double> c{0};
    int z = a.charge;
    for (double k : a.pka) {
      c.push_back(c.back() + ph - k + g(z) - g(z - 1));
      --z;
    }
    const double top = *std::max_element(c.begin(), c.end());
    double sum = 0;
    for (double& x : c) {
      x = std::pow(10., x - top);
      sum += x;
    }
    z = a.charge;
    for (double& x : c) {
      x *= a.total / sum;
      add(x, z--);
    }
    state.populations.push_back(std::move(c));
  }
  state.charge_residual = (state.charge_residual + compensation) + (h - oh);
  if (!std::isfinite(state.strength + std::abs(state.charge_residual))) throw std::domain_error("concentration overflow");
  return state;
}
inline Solution neutral(const Mixture& mix, double strength, Model model) {
  // At fixed activity coefficients the charge decreases monotonically with pH.
  double lo = -30, hi = 50;
  if (evaluate(mix, lo, strength, model).charge_residual < 0 || evaluate(mix, hi, strength, model).charge_residual > 0)
    throw std::domain_error("pH outside search interval");
  for (int it = 0; it < 85; ++it) {
    double mid = std::midpoint(lo, hi);
    if (evaluate(mix, mid, strength, model).charge_residual > 0)
      lo = mid;
    else
      hi = mid;
  }
  return evaluate(mix, std::midpoint(lo, hi), strength, model);
}
} // namespace detail
inline Solution speciate(const Mixture& mix, Model model = Model::ideal) {
  detail::validate(mix);
  if (model == Model::ideal) return detail::neutral(mix, 0, model);
  double lo = 0, hi = .5;
  if (detail::neutral(mix, hi, model).strength > hi)
    throw std::domain_error("mixture exceeds Davies ionic strength limit");
  for (int it = 0; it < 55; ++it) {
    double mid = std::midpoint(lo, hi);
    if (detail::neutral(mix, mid, model).strength > mid)
      lo = mid;
    else
      hi = mid;
  }
  return detail::neutral(mix, std::midpoint(lo, hi), model);
}

// One ideal sparingly soluble salt C_a A_b. Totals include both dissolved and solid amounts.
struct Precipitate {
  double solid, cation, anion;
};
inline Precipitate precipitate(double cations, double anions, int a, int b, double log10_ksp) {
  if (!(a > 0 && b > 0 && cations >= 0 && anions >= 0 && std::isfinite(cations + anions + std::abs(log10_ksp))))
    throw std::invalid_argument("invalid solubility inputs");
  const double upper = std::min(cations / a, anions / b);
  // Solve for the amount still dissolved, avoiding cancellation at low solubility.
  const double c0 = cations / a <= anions / b ? 0. : std::max(0., cations - a * upper);
  const double d0 = anions / b <= cations / a ? 0. : std::max(0., anions - b * upper);
  auto residual = [&](double amount) {
    return a * std::log10(c0 + a * amount) + b * std::log10(d0 + b * amount) - log10_ksp;
  };
  if (upper == 0 || residual(upper) <= 0) return {0, cations, anions};
  double lo = -320, hi = std::log10(upper);
  if (hi < lo || residual(std::pow(10., lo)) > 0) throw std::domain_error("solubility below floating point range");
  for (int it = 0; it < 90; ++it) {
    double mid = std::midpoint(lo, hi);
    if (residual(std::pow(10., mid)) < 0)
      lo = mid;
    else
      hi = mid;
  }
  const double x = std::pow(10., std::midpoint(lo, hi));
  return {upper - x, c0 + a * x, d0 + b * x};
}
} // namespace chemistry::solutions

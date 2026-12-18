// Sensitivity of a closed, single-phase ideal gas at chemical equilibrium.
// All extensive quantities use the actual number of moles in the supplied feed.
#pragma once
#include "equilibrium.hpp"
#include <numeric>

namespace molecular_science::thermochemistry {

struct GasResponse {
  Equilibrium equilibrium;
  double temperature, pressure, total_moles;
  double volume, enthalpy, entropy;
  double frozen_cp, equilibrium_cp, equilibrium_cv;
  double expansion, compressibility; // d log V/d log T and -d log V/d log p
  double isentropic_exponent;
  std::vector<double> dn_dlog_temperature, dn_dlog_pressure, dn_dperturbation;

  double sound_speed(double total_mass_kg) const {
    if (!(total_mass_kg > 0) || !std::isfinite(total_mass_kg))
      throw std::invalid_argument("positive finite mass required");
    const double speed = std::sqrt(isentropic_exponent * total_moles * gas_constant * temperature / total_mass_kg);
    if (!(speed > 0) || !std::isfinite(speed)) throw std::range_error("acoustic speed outside numerical range");
    return speed;
  }
};

namespace detail {
inline double tail_inner(std::span<const double> a, std::span<const double> b, std::size_t start) {
  return std::inner_product(a.begin() + start, a.end(), b.begin() + start, 0.);
}
inline void normalize_columns(Rectangular& a) {
  for (std::size_t j = 0; j < a.cols; ++j) {
    double norm = 0;
    for (std::size_t i = 0; i < a.rows; ++i)
      norm = std::hypot(norm, a(i, j));
    if (norm > 0)
      for (std::size_t i = 0; i < a.rows; ++i)
        a(i, j) /= norm;
  }
}
} // namespace detail

// Optional perturbation is the derivative of the standard molar Gibbs
// energies (J/mol) with respect to one external parameter, at fixed T,p.
inline GasResponse thermal_response(std::span<const GasSpecies> species, std::span<const double> feed,
                                    double pressure = bar, std::span<const double> perturbation = {}) {
  using namespace calx::linalg;
  const auto n = species.size();
  if (!perturbation.empty() && perturbation.size() != n) throw std::invalid_argument("wrong perturbation length");
  GasResponse out{};
  auto& eq = out.equilibrium;
  eq = equilibrate(species, feed, pressure);
  out.temperature = species.front().standard.temperature;
  out.pressure = pressure;
  out.total_moles = std::accumulate(eq.moles.begin(), eq.moles.end(), 0.);
  const double nr = out.total_moles * gas_constant, rt = gas_constant * out.temperature;
  out.volume = out.total_moles * rt / pressure;
  const auto m = species.front().atoms.size();
  Rectangular atoms(n, m), scaled(n, m);
  std::vector<double> q(n), h(n), dg(n);
  for (std::size_t i = 0; i < n; ++i) {
    const auto& ref = species[i].standard;
    if (!perturbation.empty() && !std::isfinite(perturbation[i])) throw std::invalid_argument("nonfinite perturbation");
    if (!std::isfinite(eq.log_fractions[i])) continue; // excluded by the inventory
    q[i] = std::exp(.5 * eq.log_fractions[i]);
    for (std::size_t j = 0; j < m; ++j) {
      atoms(i, j) = species[i].atoms[j];
      scaled(i, j) = q[i] * atoms(i, j);
    }
    h[i] = q[i] * (ref.enthalpy / rt);
    if (!perturbation.empty()) dg[i] = -q[i] * (perturbation[i] / rt);
    out.frozen_cp += eq.moles[i] * ref.cp;
    out.enthalpy += eq.moles[i] * ref.enthalpy;
    out.entropy +=
        eq.moles[i] * (ref.entropy - gas_constant * (eq.log_fractions[i] + std::log(pressure) - std::log(ref.pressure)));
  }

  // For u_i = dn_i/(N sqrt(x_i)), element balance imposes B^T u=0,
  // B=diag(sqrt(x)) A. In QR coordinates the first rank entries vanish.
  // The remaining ideal gas Hessian is I-zz^T, with z the tail of Q^T q.
  detail::normalize_columns(atoms);
  detail::normalize_columns(scaled);
  const auto f = qr(std::move(scaled));
  const auto r = f.rank;
  if (!r || r != qr(std::move(atoms)).rank) throw std::domain_error("numerically unresolved elemental constraints");
  const auto z = apply_qt(f, q);
  const double denom = std::inner_product(z.begin(), z.begin() + r, z.begin(), 0.);
  if (!(denom > 64 * std::numeric_limits<double>::epsilon()))
    throw std::domain_error("ill-conditioned equilibrium response");

  auto amounts = [&](std::vector<double> force) {
    const auto total = detail::tail_inner(z, force, r) / denom;
    std::fill(force.begin(), force.begin() + r, 0.);
    for (std::size_t i = r; i < n; ++i)
      force[i] += z[i] * total;
    auto u = apply_q(f, force);
    for (std::size_t i = 0; i < n; ++i) {
      u[i] *= q[i] * out.total_moles;
      if (!std::isfinite(u[i])) throw std::range_error("amount derivative overflow");
    }
    return u;
  };
  const auto heat = apply_qt(f, h);
  const double cross = detail::tail_inner(z, heat, r);
  out.dn_dlog_temperature = amounts(heat);
  auto compression = z;
  for (auto& a : compression)
    a = -a;
  out.dn_dlog_pressure = amounts(compression);
  if (!perturbation.empty()) out.dn_dperturbation = amounts(apply_qt(f, dg));
  out.expansion = 1 + cross / denom;
  out.compressibility = 1 + detail::tail_inner(z, z, r) / denom;
  out.equilibrium_cp = out.frozen_cp + nr * (detail::tail_inner(heat, heat, r) + cross * cross / denom);
  out.equilibrium_cv = out.equilibrium_cp - nr * out.expansion * out.expansion / out.compressibility;
  out.isentropic_exponent = out.equilibrium_cp / (out.equilibrium_cv * out.compressibility);
  if (!(out.equilibrium_cv > 0 && out.isentropic_exponent > 0 && out.volume > 0) || !std::isfinite(out.equilibrium_cp) ||
      !std::isfinite(out.volume) || !std::isfinite(out.isentropic_exponent) || !std::isfinite(out.enthalpy) ||
      !std::isfinite(out.entropy))
    throw std::domain_error("nonphysical or unresolved thermodynamic response");
  return out;
}

enum class Fixed { enthalpy, entropy };

struct ThermalRoot {
  GasResponse state;
  double residual;
  std::size_t iterations;
};

// The callable supplies consistent standard states at each trial temperature.
// Species order and elemental counts are held fixed throughout the solve.
template <class Model>
ThermalRoot equilibrium_at(Model model, std::span<const double> feed, double pressure, Fixed coordinate, double target,
                           double low, double high, double relative_tolerance = 1e-11, std::size_t max_steps = 80) {
  if (!(low > 0 && low < high && std::isfinite(high) && std::isfinite(target) && relative_tolerance > 0 &&
        relative_tolerance < 1 && max_steps > 0))
    throw std::invalid_argument("invalid temperature bracket, tolerance or target");
  if (coordinate != Fixed::enthalpy && coordinate != Fixed::entropy)
    throw std::invalid_argument("unknown thermodynamic coordinate");
  std::vector<std::vector<unsigned>> inventory;
  const bool hp = coordinate == Fixed::enthalpy;
  auto at = [&](double t, std::size_t step) {
    auto gases = model(t);
    if (gases.size() != feed.size()) throw std::invalid_argument("species count changed");
    if (inventory.empty())
      for (auto& gas : gases)
        inventory.push_back(gas.atoms);
    for (std::size_t i = 0; i < gases.size(); ++i)
      if (gases[i].atoms != inventory[i] || gases[i].standard.temperature != t)
        throw std::invalid_argument("inconsistent temperature model");
    auto s = thermal_response(gases, feed, pressure);
    const double residual = (hp ? s.enthalpy : s.entropy) - target;
    if (!std::isfinite(residual)) throw std::range_error("thermal residual overflow");
    return ThermalRoot{std::move(s), residual, step};
  };
  auto derivative = [&](const GasResponse& s) { return hp ? s.equilibrium_cp : s.equilibrium_cp / s.temperature; };
  auto solved = [&](const ThermalRoot& root) {
    const auto& s = root.state;
    return std::abs(root.residual) <= relative_tolerance * derivative(s) * s.temperature;
  };
  auto a = at(low, 0);
  if (solved(a)) return a;
  auto b = at(high, 0);
  if (solved(b)) return b;
  if (!(a.residual < 0 && b.residual > 0)) throw std::domain_error("target outside equilibrium bracket");
  double t = std::midpoint(low, high);
  for (std::size_t i = 0; i < max_steps; ++i) {
    auto trial = at(t, i + 1);
    if (solved(trial)) return trial;
    if (trial.residual < 0)
      low = t;
    else
      high = t;
    const auto proposal = t - trial.residual / derivative(trial.state);
    t = low < proposal && proposal < high ? proposal : std::midpoint(low, high);
    if (t == low || t == high) break;
  }
  throw std::runtime_error("thermal target unresolved in temperature bracket");
}
} // namespace molecular_science::thermochemistry

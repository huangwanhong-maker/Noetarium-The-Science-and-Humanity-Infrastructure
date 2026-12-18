#pragma once
#include <physis/units/constants.hpp>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <vector>
#include <span>
namespace chemistry::electrochemistry {
namespace si = physis::units::si;
inline constexpr double faraday = si::elementary_charge * si::avogadro;
inline constexpr double gas = si::boltzmann * si::avogadro;
inline double thermal_voltage(double temperature, int electrons) {
  if (!(temperature > 0 && std::isfinite(temperature) && electrons > 0))
    throw std::invalid_argument("invalid temperature or electron count");
  return gas * temperature / (electrons * faraday);
}
struct Cell {
  double potential, gibbs, log_equilibrium;
}; // V, J/mol, natural log
inline Cell nernst(double standard, double log_quotient, double temperature, int electrons) {
  if (!std::isfinite(standard) || !std::isfinite(log_quotient)) throw std::invalid_argument("invalid cell");
  const double vt = thermal_voltage(temperature, electrons);
  const double e = standard - vt * log_quotient;
  return {e, -electrons * faraday * e, standard / vt};
}
// Positive anodic current density in A/m². R is area-specific resistance in ohm m².
inline double butler_volmer(double overpotential, double exchange, double alpha, double temperature, int electrons = 1,
                            double resistance = 0) {
  const double vt = thermal_voltage(temperature, electrons);
  if (!(std::isfinite(overpotential) && exchange > 0 && alpha > 0 && alpha < 1 && resistance >= 0 &&
        std::isfinite(exchange + resistance)))
    throw std::invalid_argument("invalid electrode");
  auto current = [&](double eta) {
    const auto z = eta / vt;
    return exchange * (std::expm1(alpha * z) - std::expm1(-(1 - alpha) * z));
  };
  if (resistance == 0) {
    auto j = current(overpotential);
    if (!std::isfinite(j)) throw std::overflow_error("current exceeded range");
    return j;
  }
  double lo = std::min(0., overpotential), hi = std::max(0., overpotential);
  for (;;) {
    double eta = std::midpoint(lo, hi);
    if (eta == lo || eta == hi) break;
    if (eta + resistance * current(eta) < overpotential)
      lo = eta;
    else
      hi = eta;
  }
  const double eta = std::midpoint(lo, hi), j = current(eta);
  if (!std::isfinite(j) || std::abs(eta + resistance * j - overpotential) > 1e-10 * std::abs(overpotential))
    throw std::range_error("unresolved ohmic drop");
  return j;
}

struct Electrode {
  double formal_potential, diffusion, bulk_oxidized; // V, m²/s, mol/m³
  double temperature = 298.15;
  int electrons = 1;
};

// Initially oxidized solute, reversible planar electrode, equal diffusivities.
// Backward Euler with a Nernst boundary, fixed far field, no double-layer current.
inline std::vector<double> voltammetry(const Electrode& e, std::span<const double> voltage, double dt, double depth,
                                       std::size_t intervals) {
  double vt = thermal_voltage(e.temperature, e.electrons);
  if (!(voltage.size() >= 2 && e.diffusion > 0 && e.bulk_oxidized > 0 && dt > 0 && depth > 0 && intervals >= 3 &&
        std::isfinite(e.formal_potential) && std::isfinite(e.diffusion + e.bulk_oxidized + dt + depth)))
    throw std::invalid_argument("invalid diffusion grid");
  const double dx = depth / intervals, r = e.diffusion * dt / (dx * dx);
  if (!(r > 0 && std::isfinite(2 * r))) throw std::invalid_argument("invalid diffusion scale");
  const auto n = intervals;
  std::vector<double> c(n + 1, e.bulk_oxidized), inv(n), currents;
  for (std::size_t i = 1; i < n; ++i)
    inv[i] = 1 / (1 + 2 * r - r * (r * inv[i - 1]));
  for (double v : voltage) {
    if (!std::isfinite(v)) throw std::invalid_argument("invalid potential step");
    const double z = (v - e.formal_potential) / vt;
    const double a = std::exp(-std::abs(z));
    c[0] = e.bulk_oxidized * (z >= 0 ? 1. : a) / (1 + a);
    for (std::size_t i = 1; i < n; ++i)
      c[i] = (c[i] + r * c[i - 1]) * inv[i];
    for (std::size_t i = n - 1; i > 0; --i)
      c[i] += r * inv[i] * c[i + 1];
    const double grad = (-3 * c[0] + 4 * c[1] - c[2]) / (2 * dx);
    currents.push_back(-e.electrons * faraday * e.diffusion * grad);
  }
  return currents;
}
} // namespace chemistry::electrochemistry

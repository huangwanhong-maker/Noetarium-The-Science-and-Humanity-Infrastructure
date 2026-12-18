// Gibbs equilibrium of a finite set of ideal gases at given T and p.
// The unknowns are independent element potentials and the log total amount.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include <calx/linalg/qr.hpp>
#include <calx/optimisation/linear_programming.hpp>
#include <molecular_science/thermochemistry/ideal_gas.hpp>

namespace molecular_science::thermochemistry {

struct GasSpecies {
  std::vector<unsigned> atoms;  // counts, same element ordering for all gases
  GasState standard;
};

struct Equilibrium {
  std::vector<double> moles, fractions, log_fractions;
  double initial_gibbs = 0, gibbs = 0;  // total J
  double max_relative_imbalance = 0;
  std::size_t iterations = 0;
};

namespace detail {
using calx::linalg::Rectangular;

// Find a composition strictly positive for every feasible species by averaging
// the feed with LP optima that maximize each missing species. Scale the columns
// by the maximum allowed by each atom inventory and each nonempty row to one.
inline std::vector<double> feasible_seed(std::span<const GasSpecies> species,
                                         std::vector<double> feed, const std::vector<double>& inventory) {
  const auto n = species.size(), m = inventory.size();
  calx::optimisation::LinearProgram lp;
  lp.a_eq = Rectangular(m, n);
  lp.b_eq.resize(m);
  lp.c.resize(n);
  std::vector<double> capacity(n, std::numeric_limits<double>::infinity());
  for (std::size_t j = 0; j < m; ++j) {
    lp.b_eq[j] = inventory[j] > 0 ? 1 : 0;
    for (std::size_t i = 0; i < n; ++i)
      if (const auto a = species[i].atoms[j]) capacity[i] = std::min(capacity[i], inventory[j] / a);
  }
  for (std::size_t j = 0; j < m; ++j) for (std::size_t i = 0; i < n; ++i) {
    const auto a = species[i].atoms[j];
    lp.a_eq(j, i) = inventory[j] > 0 ? a * capacity[i] / inventory[j] : a;
  }
  // A new optimum can supply several previously absent gases at once.
  for (std::size_t i = 0; i < n; ++i) {
    if (feed[i] > 0 || capacity[i] == 0) continue;
    lp.c[i] = -1;
    const auto fit = calx::optimisation::simplex(lp, {.tolerance = 1e-12});
    lp.c[i] = 0;
    if (fit.status != calx::optimisation::LpStatus::optimal)
      throw std::runtime_error("equilibrate: cannot establish feasible species");
    if (fit.x[i] <= 1e-12) continue;
    for (std::size_t k = 0; k < n; ++k)
      if (fit.x[k] > 1e-12) feed[k] += capacity[k] * fit.x[k];
  }
  const double total = std::accumulate(feed.begin(), feed.end(), 0.);
  for (double& x : feed) x /= total;
  return feed;
}

struct Equations {
  Rectangular atoms;  // one row per feasible species, one column per independent element
  std::vector<double> targets, initial, change;

  // At stationarity log x_i = a_i · λ − g_i. First enforce Σx_i = 1,
  // then n Σa_ij x_i = b_j. Evaluate each sum relative to its own largest
  // term so a rare element still constrains its potential.
  double evaluate(const std::vector<double>& variables, double progress, std::vector<double>& log_x,
                  std::vector<double>& residuals, Rectangular& jacobian) const {
    const auto n = atoms.rows, m = atoms.cols;
    for (std::size_t i = 0; i < n; ++i) {
      double x = initial[i] - progress * change[i];
      for (std::size_t j = 0; j < m; ++j) x = std::fma(atoms(i, j), variables[j], x);
      if (!std::isfinite(x)) return std::numeric_limits<double>::infinity();
      log_x[i] = x;
    }
    std::fill(jacobian.a.begin(), jacobian.a.end(), 0.);
    double error = 0;
    for (std::size_t j = 0; j <= m; ++j) {
      double largest = -std::numeric_limits<double>::infinity();
      for (std::size_t i = 0; i < n; ++i)
        if (j == m || atoms(i, j) > 0) largest = std::max(largest, log_x[i]);
      double sum = 0;
      for (std::size_t i = 0; i < n; ++i) {
        const double a = j == m ? 1 : atoms(i, j);
        if (a == 0) continue;
        const double w = a * std::exp(log_x[i] - largest);
        sum += w;
        for (std::size_t k = 0; k < m; ++k) jacobian(j, k) += w * atoms(i, k);
      }
      for (std::size_t k = 0; k < m; ++k) jacobian(j, k) /= sum;
      jacobian(j, m) = j == m ? 0 : 1;
      residuals[j] = largest + std::log(sum) + (j == m ? 0 : variables[m] - targets[j]);
      error = std::max(error, std::abs(residuals[j]));
    }
    return error;
  }

  // Trace a path from the strictly positive seed to the requested standard
  // states. Halve a failed continuation step and retry from the last solution.
  double solve(std::vector<double>& log_x, std::size_t& iterations) const {
    const auto size = atoms.cols + 1;
    std::vector<double> accepted(size), slope(size), trial(size), residuals(size);
    Rectangular jacobian(size, size);
    double progress = 0, step = 1;
    for (double delta : change) if (std::abs(delta) > 3) step = std::min(step, 3 / std::abs(delta));
    while (progress < 1) {
      const double next = std::min(1., progress + step);
      if (next <= progress || iterations > 4096) throw std::runtime_error("equilibrate: continuation stalled");
      // A secant prediction follows nearly linear changes of element
      // potentials even when some equilibrium mole fractions are tiny.
      auto x = accepted;
      for (std::size_t k = 0; k < size; ++k) x[k] += (next - progress) * slope[k];
      double error = evaluate(x, next, log_x, residuals, jacobian);
      for (int iter = 0; iter < 32 && error > 5e-13; ++iter) {
        ++iterations;
        const auto dx = calx::linalg::least_squares(jacobian, residuals);
        bool improved = false;
        for (double alpha = 1; alpha >= 1e-8; alpha *= .5) {
          for (std::size_t k = 0; k < size; ++k) trial[k] = x[k] - alpha * dx[k];
          const double candidate = evaluate(trial, next, log_x, residuals, jacobian);
          if (candidate < error) {
            x.swap(trial);
            error = candidate;
            improved = true;
            break;
          }
        }
        if (!improved) break;
      }
      if (error <= 5e-13) {
        for (std::size_t k = 0; k < size; ++k) slope[k] = (x[k] - accepted[k]) / (next - progress);
        accepted.swap(x);
        progress = next;
        step *= 1.5;
      } else {
        step *= .5;
        if (step < 1e-12) throw std::runtime_error("equilibrate: unresolved element potentials");
      }
    }
    return std::exp(accepted.back());
  }
};
}  // namespace detail

// All standard states carry the same temperature and reference pressure.
// Pressure is the desired total mixture pressure in Pa. Feed is in moles.
inline Equilibrium equilibrate(std::span<const GasSpecies> species, std::span<const double> feed,
                                double pressure = bar) {
  if (species.empty() || feed.size() != species.size() || species[0].atoms.empty())
    throw std::invalid_argument("equilibrate: missing species, feed or elements");
  const auto n = species.size(), m = species[0].atoms.size();
  const auto& ref = species[0].standard;
  detail::check_tp(ref.temperature, ref.pressure);
  detail::check_tp(ref.temperature, pressure);
  const double rt = gas_constant * ref.temperature, ln_p = std::log(pressure) - std::log(ref.pressure);
  double total = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const auto& gas = species[i];
    detail::check_state(gas.standard);
    if (!(gas.atoms.size() == m && *std::max_element(gas.atoms.begin(), gas.atoms.end()) > 0 &&
          gas.standard.temperature == ref.temperature && gas.standard.pressure == ref.pressure &&
          feed[i] >= 0 && std::isfinite(feed[i])))
      throw std::invalid_argument("equilibrate: invalid composition or incompatible reference state");
    total += feed[i];
  }
  if (!(total > 0 && std::isfinite(total))) throw std::invalid_argument("equilibrate: invalid total feed");
  std::vector<double> inventory(m), scaled(n);
  for (std::size_t i = 0; i < n; ++i) {
    scaled[i] = feed[i] / total;
    if (feed[i] > 0 && scaled[i] == 0) throw std::range_error("equilibrate: unresolved feed fraction");
    for (std::size_t j = 0; j < m; ++j) inventory[j] += scaled[i] * species[i].atoms[j];
  }
  const auto seed = detail::feasible_seed(species, scaled, inventory);
  std::vector<std::size_t> active;
  for (std::size_t i = 0; i < n; ++i) if (seed[i] > 0) active.push_back(i);

  // The same independent columns span all attainable chemical-potential
  // offsets. Projecting those offsets away avoids following a steep but
  // physically irrelevant change of the energy reference for each element.
  calx::linalg::Rectangular atoms(active.size(), m);
  std::vector<double> initial, change;
  for (std::size_t i = 0; i < active.size(); ++i) {
    const auto& gas = species[active[i]];
    for (std::size_t j = 0; j < m; ++j) atoms(i, j) = gas.atoms[j];
    initial.push_back(std::log(seed[active[i]]));
    change.push_back(gas.standard.gibbs / rt + ln_p + initial.back());
    if (!std::isfinite(change.back())) throw std::range_error("equilibrate: invalid reduced energy");
  }
  const auto factor = calx::linalg::qr(atoms);
  const auto offset = calx::linalg::least_squares(factor, change);
  calx::linalg::Rectangular reduced(active.size(), factor.rank);
  std::vector<double> targets;
  for (std::size_t j = 0; j < factor.rank; ++j) {
    const auto e = factor.permutation[j];
    targets.push_back(std::log(inventory[e]));
    for (std::size_t i = 0; i < active.size(); ++i) {
      reduced(i, j) = atoms(i, e);
      change[i] -= offset[e] * atoms(i, e);
    }
  }
  const detail::Equations equations{std::move(reduced), std::move(targets), std::move(initial), std::move(change)};
  Equilibrium result;
  std::vector<double> log_x(active.size());
  const double amount = equations.solve(log_x, result.iterations);
  result.moles.resize(n);
  result.fractions.resize(n);
  result.log_fractions.assign(n, -std::numeric_limits<double>::infinity());
  std::vector<double> balance(m);
  for (std::size_t k = 0; k < active.size(); ++k) {
    const auto i = active[k];
    result.log_fractions[i] = log_x[k];
    result.fractions[i] = std::exp(log_x[k]);
    const double relative = amount * result.fractions[i];
    result.moles[i] = total * relative;
    for (std::size_t j = 0; j < m; ++j) balance[j] += relative * species[i].atoms[j];
    const double g = species[i].standard.gibbs;
    result.gibbs += result.moles[i] * (g + rt * (ln_p + log_x[k]));
    if (feed[i] > 0) result.initial_gibbs += feed[i] * (g + rt * (ln_p + std::log(scaled[i])));
  }
  for (std::size_t j = 0; j < m; ++j) {
    const double error = inventory[j] > 0 ? std::abs(balance[j] / inventory[j] - 1) : balance[j];
    if (!(error < 1e-9)) throw std::runtime_error("equilibrate: element balance failed");
    result.max_relative_imbalance = std::max(result.max_relative_imbalance, error);
  }
  if (!(std::isfinite(result.initial_gibbs) && std::isfinite(result.gibbs)))
    throw std::range_error("equilibrate: total energy outside floating-point range");
  return result;
}

}  // namespace molecular_science::thermochemistry

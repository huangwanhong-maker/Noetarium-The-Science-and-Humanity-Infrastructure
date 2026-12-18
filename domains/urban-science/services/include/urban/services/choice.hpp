// Capacity-constrained spatial choice with an outside alternative.
// Expected flows are continuous. All capacities and demand refer to the same period.
#pragma once

#include <calx/linalg/conjugate_gradient.hpp>
#include <nomos/measurement/accessibility.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <set>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban::services {

using Vector = std::vector<double>;
using Link = nomos::measurement::Reachable;

struct Origin {
  double demand;
  std::size_t group = 0;
  double outside = 1; // Positive weight of leaving this system.
};

struct Provider {
  double capacity;
  double attraction = 1; // Fixed weight at zero cost, independent of a change in capacity.
};

struct Market {
  std::vector<Origin> origins;
  std::vector<Provider> providers;
  std::vector<Link> links; // Only eligible pairs, once each. Cost units must match beta.
  double beta = 0;
};

struct Controls {
  double tolerance = 1e-9;
  std::size_t max_iterations = 160;
};

struct Choice {
  Vector flow;                              // In link order.
  Vector outside, probability;              // Outside counts and service probabilities by origin.
  Vector load;                              // Occupancy by provider, excluding the outside option.
  std::vector<std::optional<double>> price; // Capacity shadow values, absent for closed sites.
  double served = 0, travel = 0;            // Total expected units and total travel cost.
  double surplus = 0, dual = 0, max_relative_error = 0;
  std::size_t iterations = 0;
};

namespace detail {
inline bool positive(double value) { return value > 0 && std::isfinite(value); }
inline bool nonnegative(double value) { return value >= 0 && std::isfinite(value); }
inline double checked(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("services: nonfinite calculation");
  return x;
}
inline double validate(const Market& m) {
  if (m.origins.empty() || !nonnegative(m.beta))
    throw std::invalid_argument("services: require demand and nonnegative decay");
  double total = 0;
  for (const auto& i : m.origins) {
    if (!positive(i.demand) || !positive(i.outside))
      throw std::invalid_argument("services: invalid demand or outside weight");
    total = checked(total + i.demand);
  }
  double capacity = 0;
  for (const auto& j : m.providers) {
    if (!nonnegative(j.capacity) || !positive(j.attraction)) throw std::invalid_argument("services: invalid provider");
    capacity = checked(capacity + j.capacity);
  }
  std::set<std::pair<std::size_t, std::size_t>> unique;
  for (const auto& [i, j, t] : m.links)
    if (i >= m.origins.size() || j >= m.providers.size() || !nonnegative(t) || !nonnegative(m.beta * t) ||
        !unique.emplace(i, j).second)
      throw std::invalid_argument("services: duplicate or invalid opportunity");
  return total;
}

struct State {
  Vector flow, row, load, price;
  double error = 0, objective = 0;
};

// Eliminate the provider multipliers exactly in the entropy dual.
// At fixed origin log normalizers theta, each provider accepts at most its
// capacity, apportioned in proportion to demand_i * exp(u_ij - theta_i).
inline State evaluate(const Market& m, const Vector& log_mass, const Vector& theta) {
  const auto n = m.origins.size(), p = m.providers.size();
  State s;
  s.flow.resize(m.links.size());
  s.row.resize(n);
  s.load.resize(p);
  s.price.resize(p);
  Vector largest(p, -std::numeric_limits<double>::infinity()), sum(p);
  for (std::size_t k = 0; k < m.links.size(); ++k) {
    const auto& edge = m.links[k];
    if (!m.providers[edge.supply].capacity) continue;
    const auto j = edge.supply;
    largest[j] = std::max(largest[j], log_mass[k] - theta[edge.demand]);
  }
  for (std::size_t k = 0; k < m.links.size(); ++k) {
    const auto& edge = m.links[k];
    const auto j = edge.supply;
    if (!m.providers[j].capacity) continue;
    s.flow[k] = std::exp(log_mass[k] - theta[edge.demand] - largest[j]);
    sum[j] += s.flow[k];
  }
  long double objective = 0;
  for (std::size_t j = 0; j < p; ++j)
    if (sum[j] > 0) {
      const double cap = m.providers[j].capacity;
      const double raw = largest[j] + std::log(sum[j]);
      s.price[j] = std::max(0., raw - std::log(cap));
      s.load[j] = s.price[j] > 0 ? cap : std::min(cap, std::exp(raw));
      objective += s.load[j] + cap * s.price[j];
    }
  for (std::size_t i = 0; i < n; ++i) {
    const auto d = m.origins[i].demand;
    s.row[i] = d * std::exp(-theta[i]);
    objective += static_cast<long double>(d) * (theta[i] + std::expm1(-theta[i]));
  }
  for (std::size_t k = 0; k < m.links.size(); ++k) {
    const auto& edge = m.links[k];
    const auto j = edge.supply;
    if (sum[j] == 0) continue;
    s.flow[k] *= s.load[j] / sum[j];
    s.row[edge.demand] += s.flow[k];
  }
  for (std::size_t i = 0; i < n; ++i) {
    const auto d = m.origins[i].demand;
    s.error = std::max(s.error, checked(std::abs(s.row[i] - d) / d));
  }
  s.objective = checked(double(objective));
  return s;
}

// The reduced Newton matrix is diag(row) - F_active diag(1/c) F_active^T.
// Solve a larger sparse SPD system with precisely this Schur complement.
// The outside contribution makes the origin block strictly diagonally dominant.
inline calx::linalg::ConjugateGradientResult solve_block(const Market& m, const State& s, const Vector& rhs) {
  const auto n = m.origins.size(), p = m.providers.size();
  Vector a;
  std::vector<std::size_t> rows, columns;
  auto push = [&](std::size_t i, std::size_t j, double value) {
    rows.push_back(i);
    columns.push_back(j);
    a.push_back(value);
  };
  for (std::size_t i = 0; i < n; ++i)
    push(i, i, s.row[i]);
  for (std::size_t j = 0; j < p; ++j)
    push(n + j, n + j, s.price[j] > 0 ? s.load[j] : 1.);
  for (std::size_t k = 0; k < m.links.size(); ++k) {
    const auto& edge = m.links[k];
    if (!s.price[edge.supply] || !s.flow[k]) continue;
    push(edge.demand, n + edge.supply, -s.flow[k]);
    push(n + edge.supply, edge.demand, -s.flow[k]);
  }
  std::vector<std::uint64_t> perm;
  const auto csr = calx::linalg::compress<std::size_t>(n + p, n + p, rows, columns, &perm);
  Vector values(perm.size());
  for (std::size_t k = 0; k < perm.size(); ++k)
    values[k] = a[perm[k]];
  return calx::linalg::conjugate_gradient(csr, std::span<const double>(values), rhs, 1e-10);
}

inline Vector direction(const Market& m, const State& s) {
  const auto n = m.origins.size();
  Vector rhs(n + m.providers.size());
  for (std::size_t i = 0; i < n; ++i)
    rhs[i] = s.row[i] - m.origins[i].demand;
  auto solution = solve_block(m, s, rhs);
  solution.x.resize(n);
  if (solution.converged && positive(std::inner_product(rhs.begin(), rhs.begin() + n, solution.x.begin(), 0.)))
    return solution.x;
  for (std::size_t i = 0; i < n; ++i)
    solution.x[i] = checked(rhs[i] / s.row[i]);
  return solution.x;
}

// Construct a feasible primal table, shrinking only rows in excess and
// sending each remaining balance to the outside alternative.
inline Choice certificate(const Market& m, const State& s, const Vector& log_mass, std::size_t iterations) {
  const auto n = m.origins.size(), p = m.providers.size();
  Choice out;
  out.iterations = iterations;
  out.max_relative_error = s.error;
  out.dual = s.objective;
  out.flow = s.flow;
  out.load.resize(p);
  out.price.resize(p);
  out.probability.resize(n);
  out.outside.resize(n);
  for (std::size_t j = 0; j < p; ++j)
    if (m.providers[j].capacity > 0) out.price[j] = s.price[j];
  Vector assigned(n);
  for (std::size_t k = 0; k < m.links.size(); ++k)
    assigned[m.links[k].demand] += s.flow[k];
  long double value = 0;
  for (std::size_t k = 0; k < m.links.size(); ++k) {
    const auto& [i, j, cost] = m.links[k];
    const auto d = m.origins[i].demand;
    if (assigned[i] > d) out.flow[k] *= d / assigned[i];
    const auto f = out.flow[k];
    if (f > 0) value += static_cast<long double>(f) * (log_mass[k] - std::log(f));
    out.travel = checked(out.travel + f * cost);
    out.load[j] += f;
  }
  for (std::size_t i = 0; i < n; ++i) {
    const auto d = m.origins[i].demand;
    out.outside[i] = std::max(0., d - assigned[i]);
    out.probability[i] = std::min(d, assigned[i]) / d;
    out.served += std::min(d, assigned[i]);
    if (out.outside[i] > 0) value += static_cast<long double>(out.outside[i]) * (std::log(d) - std::log(out.outside[i]));
  }
  out.surplus = checked(double(value));
  return out;
}
} // namespace detail

inline Choice choose(const Market& m, Controls options = {}) {
  const double total = detail::validate(m);
  if (!(options.tolerance > 0 && options.tolerance < 1) || !options.max_iterations)
    throw std::invalid_argument("services: invalid solver controls");
  const auto n = m.origins.size();
  Vector log_mass;
  log_mass.reserve(m.links.size());
  for (const auto& [i, j, t] : m.links) {
    const auto& origin = m.origins[i];
    log_mass.push_back(std::log(origin.demand) + std::log(m.providers[j].attraction) - std::log(origin.outside) -
                       m.beta * t);
  }
  Vector theta(n), trial(n);
  auto s = detail::evaluate(m, log_mass, theta);
  for (std::size_t iter = 0;; ++iter) {
    if (s.error <= options.tolerance) {
      auto result = detail::certificate(m, s, log_mass, iter);
      if (std::abs(result.dual - result.surplus) <= options.tolerance * std::max(total, std::abs(result.dual)))
        return result;
    }
    if (iter == options.max_iterations) throw std::runtime_error("services: iteration limit");
    const auto step = detail::direction(m, s);
    double gain = 0, largest = 0;
    for (std::size_t i = 0; i < n; ++i) {
      gain += step[i] * (s.row[i] - m.origins[i].demand);
      largest = std::max(largest, std::abs(step[i]));
    }
    if (!detail::positive(gain)) throw std::runtime_error("services: unresolved Newton direction");
    bool accepted = false;
    const auto slack = 64 * std::numeric_limits<double>::epsilon() * std::max(total, std::abs(s.objective));
    for (double alpha = largest > 8 ? 8 / largest : 1.; alpha > 0; alpha *= .5) {
      for (std::size_t i = 0; i < n; ++i)
        trial[i] = theta[i] + alpha * step[i];
      auto next = detail::evaluate(m, log_mass, trial);
      if (next.objective <= s.objective - 1e-4 * alpha * gain + slack) {
        theta = trial;
        s = std::move(next);
        accepted = true;
        break;
      }
      if (alpha * largest < 1e-14) break;
    }
    if (!accepted) throw std::runtime_error("services: failed line search");
  }
}

struct Marginal {
  Vector flow, probability, load, price; // Derivatives along the supplied capacity change.
  double served = 0, travel = 0, surplus = 0;
};

// Implicit differentiation at a strictly complementary equilibrium with
// fixed utilities, eligibility and demand. A new site or a switch in the
// binding set requires a fresh nonlinear solve.
inline Marginal marginal(const Market& m, std::span<const double> change, Controls controls = {}, double margin = 1e-6) {
  const auto n = m.origins.size(), p = m.providers.size();
  if (!(margin > controls.tolerance && margin < 1) || change.size() != p)
    throw std::invalid_argument("services: invalid margin or capacity direction");
  const auto c = choose(m, controls);
  detail::State state{c.flow, Vector(n), c.load, Vector(p)};
  Vector rhs(n + p);
  Marginal out{Vector(m.links.size()), Vector(n), Vector(p), Vector(p)};
  for (std::size_t i = 0; i < n; ++i) {
    state.row[i] = m.origins[i].demand;
    if (!(c.outside[i] > controls.tolerance * state.row[i]))
      throw std::domain_error("services: outside probability unresolved for differentiation");
  }
  for (std::size_t j = 0; j < p; ++j) {
    if (!std::isfinite(change[j])) throw std::invalid_argument("services: nonfinite capacity change");
    const auto capacity = m.providers[j].capacity;
    if (capacity == 0) {
      if (change[j] != 0) throw std::domain_error("services: cannot differentiate opening a site");
      continue;
    }
    const double price = *c.price[j];
    if (price > margin) {
      state.price[j] = price;
      state.load[j] = capacity;
      rhs[n + j] = change[j];
      out.surplus = detail::checked(out.surplus + price * change[j]);
    } else if (price > 0 || capacity - c.load[j] <= margin * capacity)
      throw std::domain_error("services: unresolved capacity switch");
  }
  const auto solve = detail::solve_block(m, state, rhs);
  if (!solve.converged) throw std::runtime_error("services: unresolved sensitivity");
  for (std::size_t j = 0; j < p; ++j)
    out.price[j] = -solve.x[n + j];
  for (std::size_t i = 0; i < n; ++i) {
    const auto uptake = c.outside[i] * solve.x[i];
    out.probability[i] = uptake / m.origins[i].demand;
    out.served = detail::checked(out.served + uptake);
  }
  for (std::size_t k = 0; k < m.links.size(); ++k) {
    const auto& [i, j, t] = m.links[k];
    out.flow[k] = c.flow[k] * (solve.x[n + j] - solve.x[i]);
    out.load[j] = detail::checked(out.load[j] + out.flow[k]);
    out.travel = detail::checked(out.travel + t * out.flow[k]);
  }
  return out;
}

} // namespace urban::services

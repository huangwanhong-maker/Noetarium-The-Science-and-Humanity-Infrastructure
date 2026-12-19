#pragma once

#include <ecology/connectivity/circuits.hpp>
#include <algorithm>
#include <numeric>
#include <optional>
#include <span>

namespace ecology::connectivity {

// A proposed step survives with weight exp(-beta*cost). A missing
// probability in an outgoing row represents loss. Targets absorb on arrival.
struct Move {
  std::size_t from, to;
  double probability, cost;
};
struct Passage {
  std::vector<double> start;
  std::vector<std::size_t> targets;
  std::vector<Move> moves;
  std::size_t deadline;
};

// Reference weights on passable neighbours are either uniform or
// proportional to conductance. Freeze them when varying just the cost.
inline Passage movement(const ResistanceGrid& grid, std::vector<double> start, std::vector<std::size_t> targets,
                        std::size_t deadline, bool conductance = false) {
  if (!grid.nx || !grid.ny || grid.nx > std::numeric_limits<std::size_t>::max() / grid.ny ||
      grid.nx * grid.ny != grid.resistance.size() || grid.resistance.size() != start.size() ||
      !(grid.cell > 0 && std::isfinite(grid.cell)))
    throw std::invalid_argument("invalid movement grid");
  for (std::size_t i = 0; i < start.size(); ++i) {
    if (!(grid.resistance[i] > 0) || (start[i] != 0 && !grid.passable(i)))
      throw std::invalid_argument("invalid resistance or origin");
  }
  for (auto g : targets)
    if (g >= start.size() || !grid.passable(g)) throw std::invalid_argument("target on barrier or off grid");
  Passage p{std::move(start), std::move(targets), {}, deadline};
  std::vector<double> weights(p.start.size());
  for (const auto& e : detail::edges(grid)) {
    const double r = e.mean_r * e.length, c = grid.cell * r, w = conductance ? 1 / r : 1.;
    if (!(c > 0 && w > 0 && std::isfinite(c) && std::isfinite(w))) throw std::overflow_error("movement edge scale");
    p.moves.push_back({e.a, e.b, w, c});
    p.moves.push_back({e.b, e.a, w, c});
    weights[e.a] += w;
    weights[e.b] += w;
  }
  for (auto& e : p.moves) {
    if (!std::isfinite(weights[e.from])) throw std::overflow_error("reference transition weight");
    e.probability /= weights[e.from];
    if (!(e.probability > 0)) throw std::underflow_error("reference probability");
  }
  return p;
}

namespace passage_detail {
using Index = std::size_t;
inline constexpr double missing = -std::numeric_limits<double>::infinity();

inline double add_log(double a, double b) {
  if (a == missing) return b;
  if (b == missing) return a;
  return std::max(a, b) + std::log1p(std::exp(-std::abs(a - b)));
}

// Backward first-hit recursion. H_t at a target is log(1) for every
// budget t, so no walk is counted again after its first hit.
struct Table {
  Index n;
  std::vector<bool> end;
  std::vector<double> weight, history;
  double log_mass = missing;
  Table(const Passage& p, double beta, bool keep) : n(p.start.size()), end(n), weight(p.moves.size(), missing) {
    if (!n || p.targets.empty() || !(std::isfinite(beta) && beta >= 0))
      throw std::invalid_argument("empty passage or invalid penalty");
    if (p.deadline > 1'000'000 || (keep && n > 16'000'000 / (p.deadline + 1)))
      throw std::length_error("first-passage workspace");
    for (Index j : p.targets) {
      if (j >= n || end[j]) throw std::invalid_argument("unknown or repeated target");
      end[j] = true;
    }
    long double total = 0;
    for (double x : p.start) {
      if (!(x >= 0 && x <= 1)) throw std::invalid_argument("origin probabilities");
      total += x;
    }
    if (std::abs(total - 1) > 1e-12L) throw std::invalid_argument("origin mass must sum to one");
    std::vector<long double> sum(n);
    for (Index k = 0; k < p.moves.size(); ++k) {
      auto e = p.moves[k];
      if (e.from >= n || e.to >= n || !(e.probability >= 0 && e.probability <= 1 && e.cost >= 0 && std::isfinite(e.cost)))
        throw std::invalid_argument("invalid movement step");
      if ((sum[e.from] += e.probability) > 1 + 1e-12L) throw std::invalid_argument("outgoing mass exceeds one");
      if (e.probability == 0 || end[e.from]) continue;
      weight[k] = std::log(e.probability) - beta * e.cost;
      if (!std::isfinite(weight[k])) throw std::overflow_error("nonfinite log weight");
    }
    std::vector<double> initial(n, missing);
    for (auto target : p.targets)
      initial[target] = 0;
    std::vector<double> prev = initial, next;
    if (keep) {
      history.reserve((p.deadline + 1) * n);
      history.insert(history.end(), initial.begin(), initial.end());
    }
    for (Index t = 0; t < p.deadline; ++t) {
      next = initial;
      for (Index k = 0; k < weight.size(); ++k) {
        const auto& e = p.moves[k];
        if (weight[k] == missing || prev[e.to] == missing) continue;
        const double q = weight[k] + prev[e.to];
        if (!std::isfinite(q)) throw std::overflow_error("nonfinite path weight");
        next[e.from] = add_log(next[e.from], q);
      }
      prev.swap(next);
      if (keep) history.insert(history.end(), prev.begin(), prev.end());
    }
    for (Index i = 0; i < n; ++i)
      if (p.start[i] > 0 && prev[i] != missing) log_mass = add_log(log_mass, std::log(p.start[i]) + prev[i]);
  }
};

struct Moments {
  double mass = 0, cost = 0, reward = 0, m2_cost = 0, m2_reward = 0, cross = 0;
  // Merge populations using central moments. Conditional on a site and
  // remaining time, the next step is independent of all previous rewards.
  void merge(const Moments& source, double probability, double c, double r) {
    const double w = source.mass * probability;
    if (!w) return;
    const double dc = (source.cost + c) - cost, dr = (source.reward + r) - reward;
    const double frac = w / (mass + w), mix = mass * frac;
    if (mix > 0) {
      m2_cost += mix * dc * dc;
      m2_reward += mix * dr * dr;
      cross += mix * dc * dr;
    }
    m2_cost += source.m2_cost * probability;
    m2_reward += source.m2_reward * probability;
    cross += source.cross * probability;
    cost += frac * dc;
    reward += frac * dr;
    mass += w;
  }
};
} // namespace passage_detail

// A missing path has log mass -infinity. A very unlikely but possible
// arrival instead has a finite log mass, even below floating point range.
inline double log_arrival(const Passage& p, double beta) { return passage_detail::Table(p, beta, false).log_mass; }

struct PathSummary {
  double log_mass;
  double cost, cost_variance, reward, reward_variance, covariance;
  double steps;
  std::vector<double> origins, destinations, first_hit, visits, traversals;
};

// All results except log_mass condition on reaching a target by the
// deadline. Visits include the origin and terminal occurrence.
inline std::optional<PathSummary> passage(const Passage& p, double beta, std::span<const double> reward = {}) {
  using namespace passage_detail;
  if (!reward.empty() &&
      (reward.size() != p.moves.size() || !std::ranges::all_of(reward, [](double x) { return std::isfinite(x); })))
    throw std::invalid_argument("one finite reward per movement arc");
  const Table b(p, beta, true);
  if (b.log_mass == missing) return std::nullopt;
  PathSummary out{};
  out.log_mass = b.log_mass;
  const auto n = b.n;
  out.origins.resize(n);
  out.destinations.resize(n);
  out.first_hit.resize(p.deadline + 1);
  out.visits.resize(n);
  out.traversals.resize(p.moves.size());
  std::vector<Moments> current(n), next(n);
  Moments stopped;
  for (Index i = 0; i < n; ++i) {
    const double h = b.history[p.deadline * n + i];
    if (p.start[i] > 0 && h != missing)
      current[i].mass = out.origins[i] = std::exp((std::log(p.start[i]) + h) - b.log_mass);
  }
  for (Index t = 0; t <= p.deadline; ++t) {
    for (Index i = 0; i < n; ++i) {
      out.visits[i] += current[i].mass;
      if (!b.end[i]) continue;
      out.destinations[i] += current[i].mass;
      out.first_hit[t] += current[i].mass;
      out.steps += t * current[i].mass;
      stopped.merge(current[i], 1, 0, 0);
    }
    if (t == p.deadline) break;
    std::fill(next.begin(), next.end(), Moments{});
    const auto offset = (p.deadline - t) * n;
    for (Index k = 0; k < p.moves.size(); ++k) {
      const auto& e = p.moves[k];
      if (!current[e.from].mass || b.weight[k] == missing || b.history[offset - n + e.to] == missing) continue;
      const double q = std::exp((b.weight[k] + b.history[offset - n + e.to]) - b.history[offset + e.from]);
      out.traversals[k] += current[e.from].mass * q;
      next[e.to].merge(current[e.from], q, e.cost, reward.empty() ? 0 : reward[k]);
    }
    current.swap(next);
  }
  if (!(std::abs(stopped.mass - 1) < 1e-8)) throw std::runtime_error("conditional path flow lost precision");
  out.cost = stopped.cost;
  out.reward = stopped.reward;
  out.cost_variance = stopped.m2_cost / stopped.mass;
  out.reward_variance = stopped.m2_reward / stopped.mass;
  out.covariance = stopped.cross / stopped.mass;
  for (double x : {out.cost, out.reward, out.cost_variance, out.reward_variance, out.covariance})
    if (!std::isfinite(x)) throw std::overflow_error("path moment overflow");
  return out;
}
} // namespace ecology::connectivity

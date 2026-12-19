#pragma once

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace klimax::passages {

using Vector = std::vector<double>;
using Table = std::vector<Vector>;

struct Chain {
  Vector initial;
  // step[t][i][j] is the conditional probability from i at t to j at t+1.
  std::vector<Table> step;
};

enum class Region { interior, source, target };
using Partition = std::vector<Region>;

namespace detail {
inline void require(bool ok, const char* message) {
  if (!ok) throw std::invalid_argument(message);
}
inline void check_row(const Vector& row, std::size_t n) {
  require(row.size() == n, "inconsistent state dimension");
  double sum = 0;
  for (double x : row) {
    require(x >= 0 && x <= 1, "invalid probability");
    sum += x;
  }
  require(std::abs(sum - 1) <= 2e-12, "probabilities must sum to one");
}
inline void check(const Chain& chain) {
  const auto n = chain.initial.size();
  require(n > 0, "empty chain");
  check_row(chain.initial, n);
  for (const auto& p : chain.step) {
    require(p.size() == n, "transition matrix dimensions");
    for (const auto& row : p)
      check_row(row, n);
  }
}
inline void check(const Chain& chain, const Partition& sets) {
  check(chain);
  require(sets.size() == chain.initial.size(), "partition dimensions");
  bool a = false, b = false;
  for (auto side : sets) {
    a |= side == Region::source;
    b |= side == Region::target;
    require(side == Region::source || side == Region::target || side == Region::interior, "invalid region");
  }
  require(a && b, "need nonempty source and target");
}
inline Vector push(const Vector& x, const Table& p) {
  Vector y(x.size());
  for (std::size_t i = 0; i < x.size(); ++i)
    if (x[i] > 0)
      for (std::size_t j = 0; j < x.size(); ++j)
        y[j] += x[i] * p[i][j];
  return y;
}
} // namespace detail

struct Paths {
  // All state fields are indexed by (time, state), including both ends.
  Table marginal;
  Table next_target;       // Probability that the next basin is B by T, including now.
  Table last_source;       // Given the state, previous basin A since 0. Zero off support.
  Table occupancy;         // Unconditional reactive probability, interior states only.
  std::vector<Table> flux; // Probability of traversing an edge on a completed passage.
  Vector exits, entries;   // Expected completed passages leaving A and entering B per epoch.
  double expected_count = 0;
  double expected_steps = 0; // Sum of the durations over completed passages, in expectation.
};

inline Paths paths(const Chain& chain, const Partition& sets) {
  detail::check(chain, sets);
  const auto n = sets.size(), tmax = chain.step.size();
  Paths out;
  out.marginal.assign(tmax + 1, Vector(n));
  out.next_target = out.last_source = out.occupancy = out.marginal;
  out.exits.resize(tmax + 1);
  out.entries.resize(tmax + 1);
  out.flux.assign(tmax, Table(n, Vector(n)));
  out.marginal[0] = chain.initial;
  // Propagate joint probabilities of (state, last basin A) directly.
  // This avoids dividing by a vanishing population in a reversed kernel.
  Table joint(tmax + 1, Vector(n));
  for (std::size_t t = 0; t <= tmax; ++t) {
    if (t) {
      out.marginal[t] = detail::push(out.marginal[t - 1], chain.step[t - 1]);
      joint[t] = detail::push(joint[t - 1], chain.step[t - 1]);
    }
    for (std::size_t i = 0; i < n; ++i) {
      const double prob = out.marginal[t][i];
      if (sets[i] == Region::source) joint[t][i] = prob;
      if (sets[i] == Region::target) joint[t][i] = 0;
      if (prob > 0) out.last_source[t][i] = joint[t][i] / prob;
    }
  }
  for (std::size_t u = tmax + 1; u > 0; --u) {
    const auto t = u - 1;
    for (std::size_t i = 0; i < n; ++i) {
      if (sets[i] == Region::target) out.next_target[t][i] = 1;
      if (t == tmax) continue;
      for (std::size_t j = 0; j < n; ++j) {
        const double move = chain.step[t][i][j] * out.next_target[t + 1][j];
        if (sets[i] == Region::interior) out.next_target[t][i] += move;
        const double f = joint[t][i] * move;
        out.flux[t][i][j] = f;
        if (sets[i] == Region::source) out.exits[t] += f;
        if (sets[j] == Region::target) out.entries[t + 1] += f;
        out.expected_steps += f;
      }
      out.occupancy[t][i] = joint[t][i] * out.next_target[t][i];
    }
    out.expected_count += out.exits[t];
  }
  return out;
}

struct FirstVisit {
  Vector source, target;
  double unresolved;
};

// Competing events. An initial state in a basin counts at time zero.
inline FirstVisit first_visit(const Chain& chain, const Partition& sets) {
  detail::check(chain, sets);
  const auto length = chain.step.size() + 1;
  FirstVisit out{Vector(length), Vector(length), 0};
  Vector p = chain.initial;
  for (std::size_t t = 0; t < length; ++t) {
    for (std::size_t i = 0; i < p.size(); ++i) {
      if (sets[i] == Region::interior) continue;
      (sets[i] == Region::source ? out.source : out.target)[t] += p[i];
      p[i] = 0;
    }
    if (t + 1 < length) p = detail::push(p, chain.step[t]);
  }
  out.unresolved = std::accumulate(p.begin(), p.end(), 0.);
  return out;
}
} // namespace klimax::passages

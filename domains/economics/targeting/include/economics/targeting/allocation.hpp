// Disjoint-group seat lotteries and composition sensitivity.
#pragma once

#include <economics/targeting/evaluation.hpp>
#include <calx/random/stream.hpp>

namespace economics::targeting {

// Pair fractional entries within each group before pairing the group
// remainders. Preserves every marginal in expectation. Group and total
// offer counts are rounded to one of the adjacent integers. Seat counts
// here are unweighted. A heterogeneous cost cap requires a different draw.
inline std::vector<int> draw(const Vector& rates, const Labels& groups, calx::random::Stream& rng) {
  detail::require(!rates.empty() && rates.size() == groups.size(), "targeting: one disjoint lottery group per person");
  auto n = rates.size();
  std::vector<long double> p(rates.begin(), rates.end());
  std::map<Index, Index> active;
  auto combine = [&](Index a, Index b) {
    // One endpoint of the feasible chord fixes at least one entry.
    auto up = std::min(1 - p[a], p[b]), down = std::min(p[a], 1 - p[b]);
    if (rng.uniform() < down / (up + down)) {
      if (p[b] <= 1 - p[a]) {
        p[a] += p[b];
        p[b] = 0;
      } else {
        p[b] -= 1 - p[a];
        p[a] = 1;
      }
    } else {
      if (p[a] <= 1 - p[b]) {
        p[b] += p[a];
        p[a] = 0;
      } else {
        p[a] -= 1 - p[b];
        p[b] = 1;
      }
    }
    if (p[a] > 0 && p[a] < 1) return a;
    if (p[b] > 0 && p[b] < 1) return b;
    return n;
  };
  for (Index i = 0; i < n; ++i) {
    detail::probability(rates[i]);
    if (p[i] == 0 || p[i] == 1) continue;
    auto [it, fresh] = active.emplace(groups[i], i);
    if (!fresh) {
      auto left = combine(it->second, i);
      if (left < n)
        it->second = left;
      else
        active.erase(it);
    }
  }
  Index last = n;
  for (auto& [group, i] : active)
    last = last == n ? i : combine(last, i);
  if (last < n) p[last] = rng.uniform() < p[last];
  std::vector<int> offers;
  for (auto z : p)
    offers.push_back(z == 1);
  return offers;
}

struct Extremum {
  double value;
  Vector shares;
};
struct Composition {
  Extremum worst, best;
  std::optional<Range> simultaneous; // outer interval for all allowed compositions
};

namespace detail {
inline Extremum extremum(const Vector& x, const Vector& lower, const Vector& upper, bool maximize) {
  Labels order(x.size());
  std::iota(order.begin(), order.end(), Index{0});
  std::stable_sort(order.begin(), order.end(), [&](auto i, auto j) { return maximize ? x[i] > x[j] : x[i] < x[j]; });
  auto shares = lower;
  long double left = 1 - std::accumulate(lower.begin(), lower.end(), 0.L);
  long double total = 0;
  for (auto i : order) {
    auto d = std::min(std::max(left, 0.L), static_cast<long double>(upper[i]) - lower[i]);
    shares[i] = finite(shares[i] + d);
    total += static_cast<long double>(shares[i]) * x[i];
    left -= d;
  }
  return {finite(total), std::move(shares)};
}
} // namespace detail

// The evaluated quantities must be comparable gains for disjoint groups
// or for a specified finite list of target distributions. Optimize over
// all mixtures with lower[i] <= share[i] <= upper[i].
inline Composition composition(const Evaluation& evaluation, const Vector& lower, const Vector& upper) {
  auto& x = evaluation.estimates;
  auto k = x.size();
  detail::require(k > 0, "targeting: no target distributions");
  detail::check(lower, k);
  detail::check(upper, k);
  detail::check(x, k);
  for (Index i = 0; i < k; ++i) {
    detail::probability(lower[i]);
    detail::probability(upper[i]);
    detail::require(lower[i] <= upper[i], "targeting: invalid composition limits");
  }
  detail::require(std::accumulate(lower.begin(), lower.end(), 0.L) <= 1 + 1.e-14L &&
                      std::accumulate(upper.begin(), upper.end(), 0.L) >= 1 - 1.e-14L,
                  "targeting: infeasible shares");
  auto lo = detail::extremum(x, lower, upper, false);
  auto hi = detail::extremum(x, lower, upper, true);
  std::optional<Range> interval;
  if (!evaluation.bounds.empty()) {
    Vector l, u;
    for (auto& b : evaluation.bounds) {
      l.push_back(b.simultaneous.low);
      u.push_back(b.simultaneous.high);
    }
    detail::check(l, k);
    detail::check(u, k);
    interval = Range{detail::extremum(l, lower, upper, false).value, detail::extremum(u, lower, upper, true).value};
  }
  return {std::move(lo), std::move(hi), interval};
}

} // namespace economics::targeting

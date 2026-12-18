// Sharp ecological bounds for a focal group versus the remainder.
// The target is a linear score on an unobserved group-specific OD table.
// Integer job counts and integer scores allow exact certificate checks.
#pragma once
#include <urban/segregation/segregation.hpp>
#include <morphe/combinatorics/flows.hpp>

#include <numeric>
#include <variant>

namespace urban::segregation {
struct Problem {
  Table capacity; // all jobs on each link
  Table score;    // signed integer cost per job
  Values home;    // focal-group totals by home
  Values work;    // empty if focal-group totals by workplace are unknown
};

struct Endpoint {
  Table allocation;              // focal jobs by link
  Values home_price, work_price; // dual prices for the signed minimization
  double total = 0, mean = 0;    // in the original score
};
struct Range {
  Endpoint lower, upper;
};
struct Impossible {
  std::vector<bool> homes, works; // source side of a cut with deficient capacity
  double capacity = 0;
};
using Identification = std::variant<Range, Impossible>;

namespace detail {
// Restrict total population and node count times the score range so
// shifted costs, feasible objectives and shortest residual prices stay
// exactly representable by the binary64 flow solver.
inline double problem(const Problem& p) {
  shape(p.capacity);
  shape(p.score);
  auto n = p.capacity.rows, m = p.capacity.cols;
  require(p.score.rows == n && p.score.cols == m && p.home.size() == n && (p.work.empty() || p.work.size() == m),
          "segregation: incompatible ecological margins");
  double jobs = 0, group = 0, largest = 1;
  for (double x : p.capacity.a) {
    whole(x);
    require(x <= 0x1p46 - jobs, "segregation: total beyond exact flow range");
    jobs += x;
  }
  for (double x : p.score.a) {
    whole(std::abs(x));
    largest = std::max(largest, std::abs(x));
  }
  require(largest * std::max(jobs, static_cast<double>(n + m + 2)) <= 0x1p46,
          "segregation: score beyond exact flow range");
  for (Index i = 0; i < n; ++i) {
    whole(p.home[i]);
    double row = 0;
    for (Index j = 0; j < m; ++j)
      row += p.capacity(i, j);
    require(p.home[i] <= row, "segregation: focal home count exceeds total");
    group += p.home[i];
  }
  require(group > 0, "segregation: no focal group");
  if (!p.work.empty()) {
    double sum = 0;
    for (Index j = 0; j < m; ++j) {
      whole(p.work[j]);
      double col = 0;
      for (Index i = 0; i < n; ++i)
        col += p.capacity(i, j);
      require(p.work[j] <= col, "segregation: focal workplace count exceeds total");
      sum += p.work[j];
    }
    require(group == sum, "segregation: focal margins have different totals");
  }
  return group;
}

inline double cut(const Problem& p, const Impossible& r) {
  double total = 0;
  for (Index i = 0; i < p.home.size(); ++i)
    if (!r.homes[i])
      total += p.home[i];
    else
      for (Index j = 0; j < p.work.size(); ++j)
        if (!r.works[j]) total += p.capacity(i, j);
  for (Index j = 0; j < p.work.size(); ++j)
    if (r.works[j]) total += p.work[j];
  return total;
}
inline bool endpoint(const Problem& p, const Endpoint& v, double sign, double mass) {
  auto n = p.capacity.rows, m = p.capacity.cols;
  if (v.allocation.rows != n || v.allocation.cols != m || v.allocation.a.size() != p.capacity.a.size() ||
      v.home_price.size() != n || v.work_price.size() != m)
    return false;
  auto valid = [](double a) { return std::isfinite(a) && std::floor(a) == a && std::abs(a) <= 0x1p48; };
  for (double a : v.home_price)
    if (!valid(a)) return false;
  for (double b : v.work_price)
    if (!valid(b) || (p.work.empty() && b)) return false;
  double total = 0;
  Values col(m);
  for (Index i = 0; i < n; ++i) {
    double row = 0;
    for (Index j = 0; j < m; ++j) {
      double x = v.allocation(i, j);
      if (!(x >= 0 && x <= p.capacity(i, j) && x == std::floor(x))) return false;
      const double rc = sign * p.score(i, j) - v.home_price[i] - v.work_price[j];
      if ((x < p.capacity(i, j) && rc < 0) || (x > 0 && rc > 0)) return false;
      row += x;
      col[j] += x;
      total += p.score(i, j) * x;
    }
    if (row != p.home[i]) return false;
  }
  return (p.work.empty() || p.work == col) && v.total == total && v.mean == total / mass;
}
} // namespace detail

inline bool verify(const Problem& p, const Identification& answer) {
  auto mass = detail::problem(p);
  if (auto r = std::get_if<Impossible>(&answer))
    return !p.work.empty() && r->homes.size() == p.home.size() && r->works.size() == p.work.size() &&
           r->capacity == detail::cut(p, *r) && r->capacity < mass;
  auto& r = std::get<Range>(answer);
  return detail::endpoint(p, r.lower, 1, mass) && detail::endpoint(p, r.upper, -1, mass);
}

namespace detail {
inline void score(const Problem& p, Endpoint& v, double mass) {
  for (Index j = 0; j < p.score.a.size(); ++j)
    v.total += v.allocation.a[j] * p.score.a[j];
  v.mean = v.total / mass;
}

// A fractional knapsack in each row. The last assigned score is the
// threshold. With integral capacities and targets no job is split.
inline Endpoint by_home(const Problem& p, double mass, double sign) {
  auto n = p.capacity.rows, m = p.capacity.cols;
  Endpoint v{table(n, m), Values(n), Values(m)};
  Ids order(m);
  for (Index i = 0; i < n; ++i) {
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(),
                     [&](Index j, Index k) { return sign * p.score(i, j) < sign * p.score(i, k); });
    double remaining = p.home[i];
    v.home_price[i] = sign * p.score(i, order.front());
    for (Index j : order) {
      if (!remaining) break;
      double x = std::min(remaining, p.capacity(i, j));
      v.allocation(i, j) = x;
      if (x > 0) v.home_price[i] = sign * p.score(i, j);
      remaining -= x;
    }
  }
  score(p, v, mass);
  return v;
}

using Arcs = std::vector<morphe::combinatorics::FlowArc>;
inline Arcs network(const Problem& p) {
  auto n = p.capacity.rows, m = p.capacity.cols;
  Arcs arcs;
  for (Index i = 0; i < n; ++i)
    arcs.push_back({n + m, i, p.home[i], 0});
  for (Index j = 0; j < m; ++j)
    arcs.push_back({n + j, n + m + 1, p.work[j], 0});
  for (Index i = 0; i < n; ++i)
    for (Index j = 0; j < m; ++j)
      if (p.capacity(i, j) > 0) arcs.push_back({i, n + j, p.capacity(i, j), 0});
  return arcs;
}

// Residual potentials from a zero-cost super-source. Include even
// disconnected components. Every residual step must have reduced cost >= 0.
inline void prices(const Problem& p, Endpoint& v, double sign) {
  auto n = p.capacity.rows, m = p.capacity.cols;
  Values dist(n + m);
  for (Index step = 0; step < n + m; ++step) {
    bool changed = false;
    for (Index i = 0; i < n; ++i)
      for (Index j = 0; j < m; ++j) {
        double c = sign * p.score(i, j), x = v.allocation(i, j);
        if (x < p.capacity(i, j) && dist[n + j] > dist[i] + c) {
          dist[n + j] = dist[i] + c;
          changed = true;
        }
        if (x > 0 && dist[i] > dist[n + j] - c) {
          dist[i] = dist[n + j] - c;
          changed = true;
        }
      }
    if (!changed) {
      for (Index i = 0; i < n; ++i)
        v.home_price[i] = -dist[i];
      for (Index j = 0; j < m; ++j)
        v.work_price[j] = dist[n + j];
      return;
    }
  }
  throw std::logic_error("segregation: negative residual cycle");
}
inline Endpoint both(const Problem& p, Arcs& arcs, double mass, double sign) {
  auto n = p.capacity.rows, m = p.capacity.cols;
  double least = 0;
  for (Index a = n + m; a < arcs.size(); ++a)
    least = std::min(least, sign * p.score(arcs[a].from, arcs[a].to - n));
  for (Index a = n + m; a < arcs.size(); ++a)
    arcs[a].cost = sign * p.score(arcs[a].from, arcs[a].to - n) - least;
  auto f = morphe::combinatorics::min_cost_flow(n + m + 2, arcs, n + m, n + m + 1, mass,
                                                std::numeric_limits<double>::infinity(), 0.);
  if (f.value != mass) throw std::logic_error("segregation: feasible flow lost");
  Endpoint v{table(n, m), Values(n), Values(m)};
  for (Index a = n + m; a < arcs.size(); ++a)
    v.allocation(arcs[a].from, arcs[a].to - n) = f.flow[a];
  prices(p, v, sign);
  score(p, v, mass);
  return v;
}
} // namespace detail

inline Identification identify(const Problem& p) {
  auto mass = detail::problem(p);
  auto n = p.capacity.rows, m = p.capacity.cols;
  Identification out;
  if (p.work.empty())
    out = Range{detail::by_home(p, mass, 1), detail::by_home(p, mass, -1)};
  else {
    auto arcs = detail::network(p);
    auto feasible = morphe::combinatorics::max_flow(n + m + 2, arcs, n + m, n + m + 1, 0.);
    if (feasible.value < mass) {
      Impossible cert{std::vector<bool>(n), std::vector<bool>(m), feasible.cut_capacity};
      for (Index i = 0; i < n; ++i)
        cert.homes[i] = feasible.source_side[i];
      for (Index j = 0; j < m; ++j)
        cert.works[j] = feasible.source_side[n + j];
      out = std::move(cert);
    } else
      out = Range{detail::both(p, arcs, mass, 1), detail::both(p, arcs, mass, -1)};
  }
  if (!verify(p, out)) throw std::logic_error("segregation: failed ecological certificate");
  return out;
}
} // namespace urban::segregation

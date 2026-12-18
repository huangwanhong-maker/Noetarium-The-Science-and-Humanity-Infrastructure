// Size reserve and credit ex ante for a fixed index contract. Optimize
// expected shortfall against an adversary allowed to transport probability
// across whole seasons. Solve by separating violated affine cost bounds.
#pragma once
#include "ledger.hpp"
#include <calx/optimisation/linear_programming.hpp>
#include <numeric>
#include <span>
#include <utility>

namespace policy::liquidity {
using Vector = std::vector<double>;
using Table = std::vector<Vector>;

struct Limits {
  double reserve, line; // finite capacity bounds
  double setup = std::numeric_limits<double>::infinity();
  double emergency = std::numeric_limits<double>::infinity(); // hard cap on every listed destination
};
struct Ambiguity {
  Vector probabilities; // source law, one entry per row
  Table distance;       // nonnegative cost per unit mass from source i to destination j
  double radius = 0;
  double fraction = 1; // probability in the upper tail, 1 for the mean
};
struct Solution {
  Capacity capacity;
  double lower, upper;     // lower bound over all capacities, robust upper bound at capacity
  double threshold, price; // tail threshold and unscaled transport dual price
  Vector losses;           // at fitted capacity, one per destination
  Table transport, tail;   // source by destination, totals 1 and fraction respectively
  Plane minorant;          // global lower plane, minimized over the feasible polygon for lower
  std::size_t iterations, cuts;
};
struct Options {
  std::size_t max_iterations = 128;
  double tolerance = 2e-8; // relative to the spread from net outlay to maximum financed cost
};

namespace detail {
// Clip the capacity rectangle by a half-space, retaining feasible lines
// and points even when some capacities or remaining funds are exactly zero.
template <class F> inline void clip(std::vector<Capacity>& polygon, F excess) {
  if (polygon.empty()) return;
  auto a = polygon.back();
  std::vector<Capacity> next;
  for (auto b : polygon) {
    const long double x = excess(a), y = excess(b);
    if ((x > 0) != (y > 0)) {
      const auto t = double(x / (x - y));
      next.push_back({std::lerp(a.reserve, b.reserve, t), std::lerp(a.line, b.line, t)});
    }
    if (y <= 0) next.push_back(b);
    a = b;
  }
  polygon = std::move(next);
}
inline std::vector<Capacity> vertices(std::span<const Schedule> years, Costs c, Limits b) {
  require(!years.empty(), "liquidity: no destination seasons");
  check(c);
  nonnegative(b.reserve);
  nonnegative(b.line);
  require(b.setup >= 0 && b.emergency >= 0, "liquidity: invalid budget or emergency cap");
  const auto premium = years.front().premium();
  double first = 0, both = 0;
  for (const auto& y : years) {
    require(y.premium() == premium, "liquidity: setup premium must be known before the season");
    first = std::max(first, y.dates().back().before - b.emergency);
    both = std::max(both, y.dates().back().after - b.emergency);
  }
  constexpr auto tolerance = 16 * std::numeric_limits<double>::epsilon();
  // Treat differences at the scale of input rounding as ties. This
  // preserves a line or point when e.g. 0.05 * 12 meets a 0.6 budget.
  if (first > b.reserve && first - b.reserve <= tolerance * first) first = b.reserve;
  if (first > b.reserve || premium > b.setup) return {};
  std::vector<Capacity> polygon{{first, 0.}, {first, b.line}, {b.reserve, b.line}, {b.reserve, 0.}};
  clip(polygon, [&](Capacity x) {
    const auto gap = static_cast<long double>(both) - x.reserve - x.line;
    return std::abs(gap) <= tolerance * both ? 0.L : gap;
  });
  if (std::isfinite(b.setup))
    clip(polygon, [&](Capacity x) {
      const auto gap = static_cast<long double>(premium) - b.setup + static_cast<long double>(c.holding) * x.reserve +
                       static_cast<long double>(c.commitment) * x.line;
      return std::abs(gap) <= tolerance * b.setup ? 0.L : gap;
    });
  return polygon;
}
struct Data {
  Vector p;
  std::vector<std::size_t> home;
  double unit = 0;
};
inline Data validate(const Ambiguity& a, std::size_t targets, Options options) {
  nonnegative(a.radius);
  require(!a.probabilities.empty() && a.distance.size() == a.probabilities.size(), "liquidity: inconsistent source law");
  require(a.fraction > 0 && a.fraction <= 1, "liquidity: invalid tail fraction");
  require(options.max_iterations && options.tolerance > 0 && options.tolerance < 1, "liquidity: invalid solver options");
  Data d;
  long double sum = 0;
  for (std::size_t i = 0; i < a.probabilities.size(); ++i) {
    const auto p = a.probabilities[i];
    nonnegative(p);
    sum += p;
    const auto& row = a.distance[i];
    require(row.size() == targets, "liquidity: one cost per destination");
    for (auto x : row) {
      nonnegative(x);
      d.unit = std::max(d.unit, x);
    }
    auto zero = std::find(row.begin(), row.end(), 0.);
    require(zero != row.end(), "liquidity: source requires a zero-cost destination");
    d.home.push_back(static_cast<std::size_t>(zero - row.begin()));
  }
  require(std::abs(sum - 1.L) < 1.e-12L, "liquidity: probabilities do not sum to one");
  for (auto p : a.probabilities)
    d.p.push_back(double(p / sum));
  if (!d.unit) d.unit = 1;
  return d;
}
struct Cut {
  std::size_t i, j;
  Plane plane;
};
struct Scale {
  double origin, amount, distance;
};
inline Scale scaling(std::span<const Schedule> years, Costs c, Limits b, const Data& d) {
  double offset = std::numeric_limits<double>::infinity(), top = -offset;
  const auto fees = finite(c.holding * b.reserve + c.commitment * b.line);
  for (const auto& s : years) {
    const auto p = support(s, {}, c);
    top = std::max(top, finite(p.intercept + fees));
    offset = std::min(offset, finite(s.needs() + s.premium() + s.charges() - s.payout()));
  }
  return {offset, top > offset ? finite(top - offset) : 1., d.unit};
}

struct Master {
  Capacity capacity;
  double threshold, price;
  Vector multipliers;
};
inline Master master(const Ambiguity& a, const Data& d, const std::vector<Capacity>& corners, const std::vector<Cut>& cuts,
                     Scale s) {
  namespace op = calx::optimisation;
  // Put each generated cut in a column. Probability mu transports
  // unnormalized tail mass assigned to this affine support. Maximize the
  // smallest weighted cost across the feasible capacity vertices.
  const auto rows = d.p.size(), base = rows + 1, n = cuts.size() + 1;
  op::LinearProgram lp;
  lp.c.resize(n);
  lp.c.back() = -1.;
  lp.lower.resize(n);
  lp.lower.back() = -std::numeric_limits<double>::infinity();
  lp.b_eq = {a.fraction};
  lp.a_eq = {1, n};
  lp.b_ub = d.p;
  lp.b_ub.push_back(std::min(1., a.radius / s.distance));
  lp.b_ub.resize(base + corners.size());
  lp.a_ub = {lp.b_ub.size(), n};
  for (std::size_t r = 0; r < cuts.size(); ++r) {
    const auto& t = cuts[r];
    lp.a_eq(0, r) = 1.;
    lp.a_ub(t.i, r) = 1.;
    lp.a_ub(rows, r) = a.distance[t.i][t.j] / s.distance;
    for (std::size_t k = 0; k < corners.size(); ++k)
      lp.a_ub(base + k, r) = finite((s.origin - t.plane(corners[k])) / s.amount);
  }
  for (std::size_t k = 0; k < corners.size(); ++k)
    lp.a_ub(base + k, n - 1) = 1.;
  const auto solution = op::simplex(lp, {1.e-10, 0});
  if (solution.status != op::LpStatus::optimal) throw std::runtime_error("liquidity: unresolved capacity master LP");
  long double total = 0, reserve = 0, line = 0;
  for (std::size_t k = 0; k < corners.size(); ++k) {
    const long double w = std::max(0., -finite(solution.duals_ub[base + k]));
    total += w;
    reserve += w * corners[k].reserve;
    line += w * corners[k].line;
  }
  if (std::abs(total - 1) > 1.e-7) throw std::runtime_error("liquidity: unresolved capacity mixture");
  const auto threshold = finite(std::fma(-s.amount, solution.duals_eq[0], s.origin));
  const auto price =
      std::max(0., finite(double(-static_cast<long double>(solution.duals_ub[rows]) * s.amount / s.distance)));
  Vector mu;
  for (std::size_t r = 0; r < cuts.size(); ++r)
    mu.push_back(std::max(0., finite(solution.x[r])));
  return {{double(reserve / total), double(line / total)}, threshold, price, std::move(mu)};
}

// Convert nonnegative cut multipliers to an admissible adversarial tail.
// After one-sided trimming, any missing mass can go to each row's initial
// zero-cost cut. This also yields a global supporting lower bound.
inline Plane recover(Solution& out, const Data& d, const Ambiguity& a, const std::vector<Cut>& cuts, Vector mu) {
  const auto n = d.p.size();
  std::vector<long double> row(n);
  for (std::size_t r = 0; r < cuts.size(); ++r)
    row[cuts[r].i] += mu[r];
  long double total = 0, distance = 0;
  for (std::size_t r = 0; r < cuts.size(); ++r) {
    const auto [i, j, t] = cuts[r];
    if (!a.radius && a.distance[i][j] > 0.) mu[r] = 0.;
    if (row[i] > d.p[i]) mu[r] = double(static_cast<long double>(mu[r]) * d.p[i] / row[i]);
    total += mu[r];
    distance += static_cast<long double>(mu[r]) * a.distance[i][j];
  }
  long double factor = 1;
  if (total > a.fraction) factor = a.fraction / total;
  if (distance > a.radius) factor = std::min(factor, a.radius / distance);
  std::fill(row.begin(), row.end(), 0.L);
  for (std::size_t r = 0; r < cuts.size(); ++r) {
    mu[r] = double(mu[r] * factor);
    row[cuts[r].i] += mu[r];
  }
  long double missing = a.fraction - std::accumulate(row.begin(), row.end(), 0.L);
  for (std::size_t i = 0; i < n && missing > 0; ++i) {
    const auto add = std::clamp(missing, 0.L, std::max(0.L, d.p[i] - row[i]));
    mu[i] += double(add);
    row[i] += add;
    missing -= add;
  }
  if (std::abs(missing) > 1.e-10 * a.fraction) throw std::runtime_error("liquidity: failed to reconstruct tail mass");
  out.tail.assign(n, Vector(out.losses.size()));
  long double intercept = 0, reserve = 0, line = 0;
  for (std::size_t r = 0; r < cuts.size(); ++r) {
    const auto [i, j, t] = cuts[r];
    out.tail[i][j] += mu[r];
    const long double w = static_cast<long double>(mu[r]) / a.fraction;
    intercept += w * t.intercept;
    reserve += w * t.reserve;
    line += w * t.line;
  }
  out.transport = out.tail;
  for (std::size_t i = 0; i < n; ++i)
    out.transport[i][d.home[i]] += double(std::max(0.L, d.p[i] - row[i]));
  return {finite(double(intercept)), finite(double(reserve)), finite(double(line))};
}
} // namespace detail

// Each column represents an entire year with the same ex-ante contract.
// Empty optional means that capacity or fee limits preclude a design.
inline std::optional<Solution> design(std::span<const Schedule> years, Costs c, Limits b, const Ambiguity& a,
                                      Options options = {}) {
  using namespace detail;
  const auto d = validate(a, years.size(), options);
  const auto corners = vertices(years, c, b);
  if (corners.empty()) return std::nullopt;
  const auto scale = scaling(years, c, b, d);
  std::vector<Cut> cuts;
  for (std::size_t i = 0; i < d.p.size(); ++i)
    cuts.push_back({i, d.home[i], support(years[d.home[i]], {}, c)});
  for (std::size_t step = 0; step < options.max_iterations; ++step) {
    auto fit = master(a, d, corners, cuts, scale);
    Solution s{};
    s.capacity = fit.capacity;
    s.threshold = fit.threshold;
    s.price = a.radius >= scale.distance ? 0. : fit.price;
    s.iterations = step + 1;
    s.cuts = cuts.size();
    std::vector<Plane> planes;
    for (const auto& history : years) {
      const auto p = support(history, s.capacity, c);
      planes.push_back(p);
      s.losses.push_back(p(s.capacity));
    }

    // Recompute the true row maxima, including destinations absent from
    // the master. Together with a feasible capacity this gives an upper bound.
    long double excess = static_cast<long double>(s.price) * a.radius;
    std::vector<Cut> active;
    for (std::size_t i = 0; i < d.p.size(); ++i) {
      std::size_t best = 0;
      long double gap = 0;
      for (std::size_t j = 0; j < years.size(); ++j) {
        const long double t =
            static_cast<long double>(s.losses[j]) - s.threshold - static_cast<long double>(s.price) * a.distance[i][j];
        if (t > gap) {
          best = j;
          gap = t;
        }
      }
      excess += gap * d.p[i];
      if (gap > 0 && d.p[i] > 0) active.push_back({i, best, planes[best]});
    }
    s.upper = finite(double(s.threshold + excess / a.fraction));
    s.minorant = recover(s, d, a, cuts, std::move(fit.multipliers));
    s.lower = std::numeric_limits<double>::infinity();
    for (auto x : corners)
      s.lower = std::min(s.lower, s.minorant(x));
    const auto tolerance = options.tolerance * scale.amount;
    if (std::abs(s.upper - s.lower) <= tolerance) return s;
    if (s.lower > s.upper) throw std::runtime_error("liquidity: inconsistent bounds");
    for (const auto& t : active) {
      auto same = [&](const Cut& r) {
        return t.i == r.i && t.j == r.j && t.plane.intercept == r.plane.intercept && t.plane.reserve == r.plane.reserve &&
               t.plane.line == r.plane.line;
      };
      if (std::none_of(cuts.begin(), cuts.end(), same)) cuts.push_back(t);
    }
    if (cuts.size() == s.cuts) break;
  }
  throw std::runtime_error("liquidity: unresolved optimality gap");
}
} // namespace policy::liquidity

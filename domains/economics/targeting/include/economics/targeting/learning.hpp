// Enumerate the declared partitions and solve the allocation problem
// in each. Access and cost limits apply to a separate baseline roster.
#pragma once

#include <economics/targeting/scores.hpp>
#include <calx/optimisation/linear_programming.hpp>
#include <array>
#include <optional>

namespace economics::targeting {
struct Cut {
  Index feature;
  double threshold; // left at equality
};
struct Partition {
  std::optional<Cut> root, left, right;
  Index leaves() const { return 1 + Index(bool(root)) + Index(bool(left)) + Index(bool(right)); }
  Index leaf(const Vector& x) const {
    if (!root) return 0;
    if (x.at(root->feature) <= root->threshold) return left && x.at(left->feature) > left->threshold;
    return 1 + Index(bool(left)) + Index(right && x.at(right->feature) > right->threshold);
  }
};
struct Rule {
  Partition partition;
  Vector rates; // from left to right
  Index dimension;
  Vector allocate(const Roster& roster) const {
    detail::mass(roster);
    detail::require(roster.front().x.size() == dimension && rates.size() == partition.leaves(),
                    "targeting: rule dimension");
    detail::require(partition.root || (!partition.left && !partition.right), "targeting: missing root");
    for (auto cut : {partition.root, partition.left, partition.right})
      if (cut) detail::require(cut->feature < dimension && std::isfinite(cut->threshold), "targeting: invalid split");
    for (auto p : rates)
      detail::probability(p);
    Vector result;
    for (auto& r : roster)
      result.push_back(rates[partition.leaf(r.x)]);
    return result;
  }
};
struct Access {
  Vector membership;               // nonnegative share per person, can overlap across groups
  double minimum = 0, maximum = 1; // interval for group's mean offer probability
};
struct Constraints {
  Roster people;
  Vector cost;   // resource units per offer
  double budget; // maximum expected resource use per population member
  std::vector<Access> access{};
};
struct Scenario {
  Vector gains;    // welfare of offering relative to no offer on the development rows
  Vector tilt{};   // optional multiplier on development weights
  double mass = 1; // relative probability for the average criterion
};
enum class Criterion { average, maximin, minimax_regret };
struct Search {
  std::vector<Cut> cuts;
  Index depth = 2;
  Index minimum_clusters = 1; // distinct development clusters represented in each leaf
  bool deterministic = false;
};
struct Learned {
  Rule rule;
  Vector gains;     // original welfare units
  Vector benchmark; // per-scenario optima for regret, otherwise empty
  double objective; // gain for average or maximin, maximum regret for minimax_regret
  double cost;
  Vector access;
  Index supported_partitions, feasible_partitions;
};

namespace detail {
inline constexpr double feasibility = 1.e-8;
struct Restrictions {
  // Each row lower <= dot(row, allocation) <= upper.
  std::vector<Vector> rows;
  Vector lower, upper;
  double cost_scale;
};
inline Restrictions restrictions(const Constraints& plan) {
  auto n = plan.people.size();
  long double total = mass(plan.people);
  check(plan.cost, n);
  require(std::isfinite(plan.budget) && plan.budget >= 0, "targeting: invalid budget");
  double scale = 0;
  Vector cost;
  for (Index i = 0; i < n; ++i) {
    require(plan.cost[i] >= 0, "targeting: negative resource cost");
    cost.push_back(finite(plan.people[i].weight / total * plan.cost[i]));
    scale += cost.back();
  }
  scale = finite(scale);
  if (scale == 0) scale = 1;
  for (double& v : cost)
    v /= scale;
  Restrictions out{{cost}, {0}, {std::min(1., plan.budget / scale)}, scale};
  for (auto& a : plan.access) {
    check(a.membership, n);
    probability(a.minimum);
    probability(a.maximum);
    require(a.minimum <= a.maximum, "targeting: conflicting access bounds");
    Vector group;
    long double sum = 0;
    for (Index i = 0; i < n; ++i) {
      probability(a.membership[i]);
      group.push_back(a.membership[i] * plan.people[i].weight);
      sum += group.back();
    }
    require(sum > 0, "targeting: empty access group");
    for (auto& w : group)
      w = finite(w / sum);
    out.rows.push_back(std::move(group));
    out.lower.push_back(a.minimum);
    out.upper.push_back(a.maximum);
  }
  return out;
}
struct Welfare {
  std::vector<Vector> rows;
  Vector average;
  double scale;
};
inline Welfare welfare(const Roster& data, const std::vector<Scenario>& scenarios) {
  Index n = data.size();
  require(!scenarios.empty(), "targeting: empty scenario set");
  Welfare out;
  long double bound = 0, total = 0;
  for (auto& s : scenarios) {
    check(s.gains, n);
    if (!s.tilt.empty()) check(s.tilt, n);
    require(std::isfinite(s.mass) && s.mass > 0, "targeting: invalid scenario mass");
    total += s.mass;
    long double sum = 0;
    std::vector<long double> w(n);
    for (Index i = 0; i < n; ++i) {
      w[i] = static_cast<long double>(data[i].weight) * (s.tilt.empty() ? 1. : s.tilt[i]);
      require(w[i] >= 0, "targeting: negative composition multiplier");
      sum += w[i];
    }
    require(sum > 0 && std::isfinite(sum), "targeting: no finite scenario support");
    long double norm = 0;
    Vector scores(n);
    for (Index i = 0; i < n; ++i) {
      scores[i] = finite((w[i] / sum) * s.gains[i]);
      norm += std::abs(scores[i]);
    }
    bound = std::max(bound, norm);
    out.rows.push_back(std::move(scores));
  }
  out.scale = bound > 0 ? finite(bound) : 1;
  out.average.assign(n, 0);
  for (Index j = 0; j < scenarios.size(); ++j)
    for (Index i = 0; i < n; ++i) {
      out.rows[j][i] /= out.scale;
      out.average[i] += finite((scenarios[j].mass / total) * out.rows[j][i]);
    }
  return out;
}

inline double dot(const Vector& x, const Vector& y) {
  long double sum = 0;
  for (Index i = 0; i < x.size(); ++i)
    sum += static_cast<long double>(x[i]) * y[i];
  return finite(sum);
}
inline Vector aggregate(const Vector& row, const Labels& leaf, Index k) {
  std::array<long double, 4> sums{};
  for (Index i = 0; i < leaf.size(); ++i)
    sums[leaf[i]] += row[i];
  Vector out;
  for (Index j = 0; j < k; ++j)
    out.push_back(finite(sums[j]));
  return out;
}
struct Candidate {
  Partition cuts;
  Vector average;
  std::vector<Vector> rows, gains;
};
inline std::optional<Candidate> collapse(const Partition& cuts, const Roster& data, const Welfare& w, const Roster& roster,
                                         const Restrictions& limits, Index minimum) {
  auto k = cuts.leaves();
  Labels train, test;
  std::array<std::set<Index>, 4> ids;
  for (auto& x : data) {
    Index j = cuts.leaf(x.x);
    train.push_back(j);
    if (ids[j].size() < minimum) ids[j].insert(x.cluster);
  }
  for (Index j = 0; j < k; ++j)
    if (ids[j].size() < minimum) return {};
  for (auto& x : roster)
    test.push_back(cuts.leaf(x.x));
  Candidate c{cuts, aggregate(w.average, train, k), {}, {}};
  for (auto& a : limits.rows)
    c.rows.push_back(aggregate(a, test, k));
  for (auto& g : w.rows)
    c.gains.push_back(aggregate(g, train, k));
  return c;
}
struct Answer {
  Vector p;
  double value = -std::numeric_limits<double>::infinity();
};
inline bool feasible(const Candidate& c, const Restrictions& limits, const Vector& p, double tol) {
  for (Index j = 0; j < c.rows.size(); ++j) {
    double x = dot(c.rows[j], p);
    if (x < limits.lower[j] - tol || x > limits.upper[j] + tol) return false;
  }
  return true;
}

// For robustness use a hypograph variable t and solve
// max t s.t. t <= gain(s,p) - offset(s) simultaneously for every s.
// All objective coefficients have a common scale and l1 norm <= 1.
inline Answer solve(const Candidate& c, const Restrictions& limits, bool deterministic, const Vector& linear,
                    const Vector& offset = {}) {
  auto k = c.cuts.leaves();
  auto value = [&](const Vector& p) {
    if (offset.empty()) return dot(linear, p);
    double result = std::numeric_limits<double>::infinity();
    for (Index j = 0; j < offset.size(); ++j)
      result = std::min(result, dot(c.gains[j], p) - offset[j]);
    return result;
  };
  Answer best;
  if (deterministic) {
    for (Index mask = 0; mask < (Index{1} << k); ++mask) {
      Vector p(k);
      for (Index j = 0; j < k; ++j)
        p[j] = (mask >> j) & 1u;
      if (!feasible(c, limits, p, 1.e-12)) continue;
      auto score = value(p);
      if (score > best.value) best = {std::move(p), score};
    }
    return best;
  }
  using namespace calx::optimisation;
  LinearProgram lp;
  auto cols = k + Index(!offset.empty());
  lp.c.assign(cols, 0.);
  lp.lower.assign(cols, 0.);
  lp.upper.assign(cols, 1.);
  if (offset.empty()) {
    for (Index j = 0; j < k; ++j)
      lp.c[j] = -linear[j];
  } else {
    lp.c[k] = -1.;
    lp.lower[k] = -3.;
    lp.upper[k] = 3.;
  }
  lp.a_ub = calx::linalg::Rectangular(2 * c.rows.size() + offset.size(), cols);
  for (Index j = 0; j < c.rows.size(); ++j) {
    for (Index l = 0; l < k; ++l) {
      lp.a_ub(2 * j, l) = c.rows[j][l];
      lp.a_ub(2 * j + 1, l) = -c.rows[j][l];
    }
    lp.b_ub.push_back(limits.upper[j]);
    lp.b_ub.push_back(-limits.lower[j]);
  }
  for (Index j = 0; j < offset.size(); ++j) {
    auto r = 2 * c.rows.size() + j;
    for (Index l = 0; l < k; ++l)
      lp.a_ub(r, l) = -c.gains[j][l];
    lp.a_ub(r, k) = 1.;
    lp.b_ub.push_back(-offset[j]);
  }
  LpOptions options;
  options.tolerance = 1.e-11;
  auto result = simplex(lp, options);
  if (result.status == LpStatus::infeasible) return best;
  if (result.status != LpStatus::optimal) throw std::runtime_error("targeting: unresolved allocation program");
  result.x.resize(k);
  for (auto& p : result.x) {
    if (!(p >= -feasibility && p <= 1 + feasibility)) throw std::runtime_error("targeting: invalid solution");
    p = std::clamp(p, 0., 1.);
  }
  auto score = value(result.x);
  if (!feasible(c, limits, result.x, feasibility) || !(std::abs(score + result.value) <= feasibility))
    throw std::runtime_error("targeting: failed allocation residual");
  return {std::move(result.x), score};
}
} // namespace detail

// Search the entire declared class, including the constant rule and
// asymmetric depth-two trees. Scenario benchmarks share the same class
// and access constraints as the robust solution.
inline Learned learn(const Roster& data, const std::vector<Scenario>& scenarios, const Constraints& plan,
                     const Search& search, Criterion criterion = Criterion::average) {
  using detail::require;
  detail::mass(data);
  auto dim = data.front().x.size();
  auto limits = detail::restrictions(plan);
  require(dim == plan.people.front().x.size(), "targeting: development and deployment feature counts differ");
  require(search.depth <= 2 && search.minimum_clusters > 0, "targeting: invalid tree search");
  require(search.cuts.size() <= 32 && scenarios.size() <= 64 && plan.access.size() <= 64,
          "targeting: use at most 32 cuts, 64 scenarios and 64 access groups");
  require(criterion == Criterion::average || criterion == Criterion::maximin || criterion == Criterion::minimax_regret,
          "targeting: unknown criterion");
  auto w = detail::welfare(data, scenarios);
  std::vector<std::optional<Cut>> choices{std::nullopt};
  std::set<std::pair<Index, double>> used;
  for (auto c : search.cuts) {
    require(c.feature < dim && std::isfinite(c.threshold) && used.emplace(c.feature, c.threshold).second,
            "targeting: invalid or duplicate cut");
    if (search.depth == 2) choices.push_back(c);
  }
  auto enumerate = [&](auto visit) {
    auto process = [&](Partition cuts) {
      auto c = detail::collapse(cuts, data, w, plan.people, limits, search.minimum_clusters);
      if (c) visit(*c);
    };
    process({});
    if (search.depth)
      for (auto root : search.cuts)
        for (auto left : choices)
          for (auto right : choices)
            process({root, left, right});
  };
  Vector offsets;
  if (criterion == Criterion::maximin) offsets.assign(scenarios.size(), 0.);
  if (criterion == Criterion::minimax_regret) {
    offsets.assign(scenarios.size(), -std::numeric_limits<double>::infinity());
    enumerate([&](const detail::Candidate& c) {
      for (Index j = 0; j < offsets.size(); ++j) {
        auto a = detail::solve(c, limits, search.deterministic, c.gains[j]);
        offsets[j] = std::max(offsets[j], a.value);
      }
    });
    for (auto v : offsets)
      if (!std::isfinite(v)) throw std::domain_error("targeting: no feasible allocation");
  }
  Index supported = 0, feasible = 0;
  detail::Answer best;
  Partition chosen;
  Vector gains, rates;
  enumerate([&](const detail::Candidate& c) {
    ++supported;
    auto a = detail::solve(c, limits, search.deterministic, c.average, offsets);
    if (a.p.empty()) return;
    ++feasible;
    // Prefer fewer leaves on numerical ties, then input order.
    double eps = 1.e-12;
    if (a.value > best.value + eps || (std::abs(a.value - best.value) <= eps && a.p.size() < best.p.size())) {
      best = std::move(a);
      chosen = c.cuts;
      gains.clear();
      rates.clear();
      for (auto& g : c.gains)
        gains.push_back(detail::finite(detail::dot(g, best.p) * w.scale));
      for (auto& r : c.rows)
        rates.push_back(detail::dot(r, best.p));
    }
  });
  if (best.p.empty()) throw std::domain_error("targeting: no feasible allocation");
  bool regret = criterion == Criterion::minimax_regret;
  if (!regret) offsets.clear();
  for (auto& v : offsets)
    v = detail::finite(v * w.scale);
  double objective = detail::finite(best.value * w.scale);
  auto cost = detail::finite(rates.front() * limits.cost_scale);
  if (cost > plan.budget && cost - plan.budget > detail::feasibility * plan.budget)
    throw std::runtime_error("targeting: resource limit unresolved at current scale");
  rates.erase(rates.begin());
  return {{chosen, std::move(best.p), dim},
          std::move(gains),
          std::move(offsets),
          regret ? -objective : objective,
          cost,
          std::move(rates),
          supported,
          feasible};
}
} // namespace economics::targeting

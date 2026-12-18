// Fit mixtures of trigger curves under a mean and a peak budget.
// Each panel is a competing historical or stress scenario.
#pragma once
#include <climate_risk/index_support.hpp>
#include <calx/optimisation/linear_programming.hpp>

namespace climate_risk::index_support {
struct Terms {
  double mean_budget, annual_limit;
  double excess_cost;                    // relative to unmet need
  double tail_mass = 1, tail_weight = 0; // mixture of mean and upper-tail risk
};
struct Plane {
  Vector slope;
  double intercept;
  double at(std::span<const double> weights) const {
    if (weights.size() != slope.size()) throw std::invalid_argument("index dimension");
    return intercept + detail::dot(slope, weights);
  }
};
struct Design {
  Vector weights;
  double risk, lower_bound;
  std::size_t solves, cuts;
  bool converged;
};

namespace detail {
inline void check(Terms t) {
  fraction(t.mean_budget);
  fraction(t.annual_limit);
  fraction(t.tail_weight);
  if (!(t.tail_mass > 0 && t.tail_mass <= 1 && t.excess_cost >= 0 && t.excess_cost <= 1))
    throw std::invalid_argument("invalid risk terms");
}
struct Row {
  Vector a;
  double b;
};
inline void add(Vector& target, double scale, std::span<const double> x) {
  for (std::size_t j = 0; j < target.size(); ++j)
    target[j] += scale * x[j];
}
inline std::vector<Row> budgets(std::span<const Panel> scenarios, Terms t, std::size_t k) {
  std::vector<Row> rows;
  rows.push_back({Vector(k, 1.), 1.});
  for (const auto& panel : scenarios) {
    double sum = weight(panel);
    Vector mean(k);
    for (const auto& year : panel) {
      double mass = validate(year, k);
      Vector costs(k);
      for (const auto& d : year.districts)
        add(costs, d.exposure / mass, d.signals);
      add(mean, year.weight / sum, costs);
      rows.push_back({std::move(costs), t.annual_limit});
    }
    rows.push_back({std::move(mean), t.mean_budget});
  }
  return rows;
}
inline Plane cut(std::span<const Season> panel, Terms t, std::span<const double> w) {
  const auto k = w.size();
  std::vector<Plane> planes;
  Vector prob, loss;
  const auto sum = weight(panel);
  for (const auto& year : panel) {
    const double mass = validate(year, k);
    Plane g{Vector(k), 0};
    for (const auto& d : year.districts) {
      const auto pay = dot(d.signals, w);
      const auto [l, h] = d.need;
      const auto q = d.exposure / mass;
      // Worst endpoint is chosen after fixing the payout. Each branch
      // is globally affine and underestimates the maximum at other w.
      if (h - pay >= t.excess_cost * (pay - l)) {
        g.intercept += q * h;
        add(g.slope, -q, d.signals);
      } else {
        g.intercept -= q * t.excess_cost * l;
        add(g.slope, q * t.excess_cost, d.signals);
      }
    }
    prob.push_back(year.weight);
    loss.push_back(g.at(w));
    planes.push_back(std::move(g));
  }
  auto tail = tail_weights(loss, prob, t.tail_mass);
  Plane result{Vector(k), 0};
  for (std::size_t i = 0; i < prob.size(); ++i) {
    double p = (1 - t.tail_weight) * (prob[i] / sum) + t.tail_weight * tail[i];
    result.intercept += p * planes[i].intercept;
    add(result.slope, p, planes[i].slope);
  }
  return result;
}

struct Solution {
  Vector weights;
  double lower;
};
inline Solution master(const std::vector<Row>& rows, const std::vector<Plane>& cuts, std::size_t k) {
  using namespace calx::optimisation;
  LinearProgram lp;
  lp.c.resize(k + 1);
  lp.c.back() = 1.;
  lp.a_ub = calx::linalg::Rectangular(rows.size() + cuts.size(), k + 1);
  auto constraint = [&](const Vector& row, double t, double value) {
    auto i = lp.b_ub.size();
    for (std::size_t j = 0; j < k; ++j)
      lp.a_ub(i, j) = row[j];
    lp.a_ub(i, k) = t;
    lp.b_ub.push_back(value);
  };
  for (const auto& r : rows)
    constraint(r.a, 0, r.b);
  for (const auto& p : cuts)
    constraint(p.slope, -1, -p.intercept);
  LpOptions opt;
  opt.tolerance = 2e-11;
  auto res = simplex(lp, opt);
  if (res.status != LpStatus::optimal) throw std::runtime_error("unresolved trigger master");
  // Any nonnegative multipliers work if the mass on cuts is <= 1.
  // Keep the simplex domain when pricing the residual coefficient so
  // a small dual infeasibility cannot give an optimistic lower bound.
  long double mass = 0;
  for (std::size_t i = 0; i < res.duals_ub.size(); ++i) {
    auto& u = res.duals_ub[i];
    if (!std::isfinite(u)) throw std::runtime_error("invalid trigger dual");
    u = std::max(0., -u);
    if (i >= rows.size()) mass += u;
  }
  long double lower = 0;
  std::vector<long double> prices(k);
  for (std::size_t i = 0; i < lp.b_ub.size(); ++i) {
    long double u = res.duals_ub[i] / std::max(1.L, mass);
    lower -= u * lp.b_ub[i];
    for (std::size_t j = 0; j < k; ++j)
      prices[j] += u * lp.a_ub(i, j);
  }
  lower += std::min(0.L, *std::min_element(prices.begin(), prices.end()));
  res.x.resize(k);
  for (auto& x : res.x) {
    if (!(x >= -1e-7 && x <= 1. + 1e-7)) throw std::runtime_error("invalid trigger allocation");
    x = std::max(0., x);
  }
  // Zero bounds are structural exclusions. Do not let a tiny positive
  // roundoff on an excluded instrument shrink the entire solution.
  for (const auto& r : rows)
    if (r.b == 0)
      for (std::size_t j = 0; j < k; ++j)
        if (r.a[j] > 0) res.x[j] = 0;
  double scale = 1.;
  for (const auto& r : rows) {
    auto c = dot(r.a, res.x);
    if (c > r.b) scale = std::min(scale, r.b / c);
  }
  for (auto& x : res.x)
    x *= scale;
  if (!std::isfinite(lower)) throw std::runtime_error("nonfinite trigger bound");
  return {std::move(res.x), std::max(0., static_cast<double>(lower))};
}
} // namespace detail

inline Plane support_plane(std::span<const Season> panel, Terms t, std::span<const double> w) {
  detail::check(t);
  for (double x : w)
    detail::fraction(x);
  return detail::cut(panel, t, w);
}

// All scenarios share a dictionary of signal curves and one set of
// weights. A nonconverged result still has an incumbent and a bound.
inline Design fit(std::span<const Panel> scenarios, Terms terms, std::size_t max_solves = 150, double tolerance = 1e-8) {
  detail::check(terms);
  if (scenarios.empty() || scenarios.front().empty() || scenarios.front().front().districts.empty() ||
      !(tolerance > 0 && tolerance < 1) || !max_solves)
    throw std::invalid_argument("empty index design or invalid controls");
  const auto k = scenarios.front().front().districts.front().signals.size();
  const auto rows = detail::budgets(scenarios, terms, k);
  std::vector<Plane> cuts;
  Vector point(k);
  Design best{{}, 2, 0, 0, 0, false};
  for (;;) {
    double worst = -1;
    const auto start = cuts.size();
    for (const auto& panel : scenarios) {
      auto p = detail::cut(panel, terms, point);
      const auto value = p.at(point);
      worst = std::max(worst, value);
      if (value > best.lower_bound + tolerance) cuts.push_back(std::move(p));
    }
    if (worst < best.risk) {
      best.risk = std::max(0., worst);
      best.weights = point;
    }
    if (best.lower_bound > best.risk + 1.e-8) throw std::runtime_error("inconsistent trigger bounds");
    best.converged = best.risk - best.lower_bound <= tolerance;
    if (best.converged || best.solves == max_solves || start == cuts.size()) return best;
    auto candidate = detail::master(rows, cuts, k);
    best.lower_bound = std::max(best.lower_bound, candidate.lower);
    point = std::move(candidate.weights);
    ++best.solves;
    best.cuts = cuts.size();
  }
}
} // namespace climate_risk::index_support

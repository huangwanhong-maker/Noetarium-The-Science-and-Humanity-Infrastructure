#pragma once

#include <social_provision/overlap/laws.hpp>

namespace social_provision::overlap {

struct Regret {
  double value;
  std::size_t rival;
  Values mass;
};

namespace detail {
inline void menu(const Laws& s, const std::vector<Values>& actions) {
  if (actions.empty() || actions.size() > 64) throw std::invalid_argument("regret menu size");
  for (auto& v : actions) {
    s.check(v);
    for (auto x : v)
      if (x < 0) throw std::invalid_argument("benefits must be in [0,1]");
  }
}
} // namespace detail

// The chosen mixture and its competitor must face the SAME joint law.
inline Regret regret(const Laws& s, const std::vector<Values>& actions, const Values& mixture) {
  detail::menu(s, actions);
  if (mixture.size() != actions.size() || !std::ranges::all_of(mixture, [](double x) { return x >= 0 && x <= 1; }) ||
      std::abs(std::accumulate(mixture.begin(), mixture.end(), 0.) - 1) > 1e-9)
    throw std::invalid_argument("action probabilities");
  Values v(s.size());
  for (std::size_t i = 0; i < mixture.size(); ++i)
    for (Mask k = 0; k < s.size(); ++k)
      v[k] += mixture[i] * actions[i][k];
  // Keep roundoff at a convex combination of ones inside the score range.
  for (auto& x : v)
    x = std::min(1., x);
  Regret worst{-1, 0, {}};
  for (std::size_t i = 0; i < actions.size(); ++i) {
    auto gap = bounds(s, contrast(actions[i], v)).upper;
    if (gap.value > worst.value) worst = {gap.value, i, std::move(gap.mass)};
  }
  return worst;
}

struct Decision {
  Values probabilities;
  double lower;
  Regret worst;
  std::size_t iterations;
};

// Row generation for minimax regret. Each mass returned by the oracle adds
// a lower bound on attainable worst-case regret, valid for every mixture.
inline Decision minimax(const Laws& s, const std::vector<Values>& actions, double gap = 1e-8, std::size_t limit = 256) {
  detail::menu(s, actions);
  if (!(gap >= 1e-10 && gap <= 1) || !limit || limit > 1024) throw std::invalid_argument("invalid regret search");
  Values cost(actions.size());
  cost.push_back(1);
  detail::Program master(cost);
  Values sum(actions.size(), 1);
  sum.push_back(0);
  master.eq(sum, 1);
  for (std::size_t pass = 1; pass <= limit; ++pass) {
    auto solution = master.solve();
    Values mix(solution.x.begin(), solution.x.end() - 1);
    for (auto& x : mix)
      x = std::max(0., x);
    double total = std::accumulate(mix.begin(), mix.end(), 0.);
    for (auto& x : mix)
      x /= total;
    auto oracle = regret(s, actions, mix);
    if (solution.value > oracle.value + 2e-8) throw std::runtime_error("inconsistent regret bounds");
    if (oracle.value - solution.value <= gap) return {std::move(mix), solution.value, std::move(oracle), pass};
    Values row = master.row();
    for (std::size_t i = 0; i < actions.size(); ++i)
      row[i] = -mean(oracle.mass, actions[i]);
    row.back() = -1;
    const double right = row[oracle.rival];
    master.le(std::move(row), right);
  }
  throw std::runtime_error("regret gap unresolved");
}
} // namespace social_provision::overlap

#pragma once

#include <social_provision/overlap/laws.hpp>

namespace social_provision::overlap {
struct Measurement {
  Values score;
  double error = 0; // absolute error in a future release of the population moment
};

struct Ambiguity {
  double width;
  Values first, second;
  // Both distributions can yield this same vector of future reports.
  Values common_reading;
};

// Maximize the remaining identification width over all feasible future readings.
// Two exact means can produce the same noisy reading iff their intervals overlap.
inline Ambiguity diameter(const Laws& s, const Values& target, const std::vector<Measurement>& plan) {
  s.check(target);
  if (plan.size() > 128) throw std::length_error("too many dense measurements");
  Values c = target;
  for (auto x : target)
    c.push_back(-x);
  detail::Program lp(std::move(c));
  lp.population(s);
  lp.population(s, s.size());
  for (auto& r : plan) {
    s.check(r.score);
    if (!(r.error >= 0 && r.error <= 1)) throw std::invalid_argument("measurement error");
    auto row = r.score;
    for (auto x : r.score)
      row.push_back(-x);
    if (!r.error)
      lp.eq(std::move(row), 0);
    else {
      lp.le(row, 2 * r.error);
      for (auto& x : row)
        x = -x;
      lp.le(std::move(row), 2 * r.error);
    }
  }
  auto opt = lp.solve();
  auto mid = opt.x.begin() + s.size();
  Values a(opt.x.begin(), mid), b(mid, opt.x.end()), reading;
  if (!s.accepts(a, 2e-8) || !s.accepts(b, 2e-8)) throw std::runtime_error("invalid ambiguity witnesses");
  for (auto& r : plan) {
    double x = mean(a, r.score), y = mean(b, r.score);
    if (std::abs(x - y) > 2 * r.error + 2e-8) throw std::runtime_error("disjoint measurement sets");
    reading.push_back(.5 * (x + y));
  }
  return {mean(b, target) - mean(a, target), std::move(a), std::move(b), std::move(reading)};
}

// Small menus only. The candidate order breaks ties. Marginal improvements
// need not be submodular, so compare complete designs.
struct Survey {
  std::vector<std::size_t> chosen;
  unsigned cost;
  Ambiguity unresolved;
  std::size_t evaluated;
};

inline Survey design(const Laws& s, const Values& target, const std::vector<Measurement>& menu,
                     const std::vector<unsigned>& costs, unsigned budget) {
  if (menu.size() != costs.size() || menu.size() > 64) throw std::invalid_argument("invalid design menu");
  for (std::size_t i = 0; i < menu.size(); ++i) {
    s.check(menu[i].score);
    if (!(menu[i].error >= 0 && menu[i].error <= 1) || !costs[i]) throw std::invalid_argument("invalid measurement");
  }
  Survey best{{}, 0, diameter(s, target, {}), 1};
  std::vector<Measurement> plan;
  std::vector<std::size_t> chosen;
  auto visit = [&](auto& self, std::size_t first, unsigned cost) -> void {
    for (std::size_t j = first; j < menu.size(); ++j) {
      if (costs[j] > budget - cost) continue;
      if (best.evaluated >= 65536) throw std::length_error("too many feasible survey plans");
      const unsigned total = cost + costs[j];
      plan.push_back(menu[j]);
      chosen.push_back(j);
      auto v = diameter(s, target, plan);
      ++best.evaluated;
      if (v.width < best.unresolved.width - 1e-10 ||
          (std::abs(v.width - best.unresolved.width) <= 1e-10 && total < best.cost)) {
        best.chosen = chosen;
        best.cost = total;
        best.unresolved = std::move(v);
      }
      self(self, j + 1, total);
      chosen.pop_back();
      plan.pop_back();
    }
  };
  visit(visit, 0, 0);
  return best;
}
} // namespace social_provision::overlap

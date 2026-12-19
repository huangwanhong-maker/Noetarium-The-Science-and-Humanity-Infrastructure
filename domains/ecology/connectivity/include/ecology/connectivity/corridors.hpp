#pragma once

#include <ecology/connectivity/passage.hpp>
#include <cstdint>

namespace ecology::connectivity {

// Probability of touching a site set at least once conditional on success.
// Suppress every incoming transition into the set, without diverting its
// probability to surviving routes. Remove blocked starts as well.
inline std::optional<double> contact(const Passage& p, double beta, std::span<const std::size_t> sites) {
  const double before = log_arrival(p, beta);
  auto restricted = p;
  std::vector<bool> excluded(p.start.size());
  for (auto i : sites) {
    if (i >= excluded.size()) throw std::invalid_argument("unknown contact site");
    excluded[i] = true;
    restricted.start[i] = 0;
  }
  if (before == passage_detail::missing) return std::nullopt;
  if (sites.empty()) return 0.;
  const double mass = std::accumulate(restricted.start.begin(), restricted.start.end(), 0.);
  if (!mass) return 1.;
  for (auto& x : restricted.start)
    x /= mass;
  for (auto& e : restricted.moves)
    if (excluded[e.to]) e.probability = 0;
  const double change = std::log(mass) + log_arrival(restricted, beta) - before;
  if (!(change <= 1e-9)) throw std::runtime_error("lost precision in contact calculation");
  return -std::expm1(std::min(0., change));
}

struct Crossing {
  Passage proposal;
  double beta;
};

struct Improvement {
  std::vector<std::size_t> sites;
  double reduction; // fraction removed from the cost of entering a site
  unsigned price;
};

struct CorridorPlan {
  std::uint32_t mask;
  std::uint64_t spent;
  std::vector<double> gain; // log of the arrival mass ratio in each scenario
  double floor, regret;
};
struct CorridorMenu {
  std::vector<double> baseline, best_gain;
  std::vector<CorridorPlan> plans;
  std::size_t robust, minimax; // indices in plans
};

// Enumerate an explicit finite menu. An improvement multiplies the cost of
// every step entering one of its sites. Reference probabilities and the
// deadline are fixed within each scenario. No site may be discounted twice.
inline CorridorMenu compare_corridors(const std::vector<Crossing>& cases, const std::vector<Improvement>& actions,
                                      std::uint64_t budget) {
  if (cases.empty()) throw std::invalid_argument("no movement scenarios");
  if (actions.size() > 20) throw std::length_error("too many corridor actions for enumeration");
  std::vector<std::uint32_t> owner(cases.front().proposal.start.size());
  std::vector<double> factor(owner.size(), 1.);
  for (std::size_t j = 0; j < actions.size(); ++j) {
    const auto& a = actions[j];
    if (a.sites.empty() || !(a.reduction >= 0 && a.reduction <= 1))
      throw std::invalid_argument("empty improvement or invalid reduction");
    for (auto i : a.sites) {
      if (i >= owner.size() || owner[i]) throw std::invalid_argument("unknown or repeated treatment site");
      owner[i] = std::uint32_t(1) << j;
      factor[i] = 1 - a.reduction;
    }
  }
  CorridorMenu out{};
  for (const auto& scenario : cases) {
    if (scenario.proposal.start.size() != owner.size()) throw std::invalid_argument("unaligned movement landscapes");
    const double z = log_arrival(scenario.proposal, scenario.beta);
    if (!std::isfinite(z)) throw std::domain_error("relative gain requires a reachable destination");
    out.baseline.push_back(z);
  }
  out.best_gain.resize(cases.size());
  const auto count = std::uint32_t(1) << actions.size();
  for (std::uint32_t mask = 0; mask < count; ++mask) {
    std::uint64_t cost = 0;
    for (std::size_t j = 0; j < actions.size(); ++j)
      if ((mask >> j) & 1u) cost += actions[j].price;
    if (cost > budget) continue;
    CorridorPlan plan{mask, cost, {}, std::numeric_limits<double>::infinity(), 0};
    for (std::size_t i = 0; i < cases.size(); ++i) {
      double gain = 0;
      if (mask) {
        auto p = cases[i].proposal;
        for (auto& e : p.moves)
          if (mask & owner[e.to]) e.cost *= factor[e.to];
        gain = log_arrival(p, cases[i].beta) - out.baseline[i];
        if (!(gain >= -1e-9 && std::isfinite(gain))) throw std::runtime_error("nonmonotone corridor comparison");
        gain = std::max(gain, 0.);
      }
      plan.gain.push_back(gain);
      plan.floor = std::min(plan.floor, gain);
      out.best_gain[i] = std::max(out.best_gain[i], gain);
    }
    out.plans.push_back(std::move(plan));
  }
  // Ties use lower price, then the first mask in enumeration order.
  for (std::size_t j = 0; j < out.plans.size(); ++j) {
    auto& a = out.plans[j];
    for (std::size_t i = 0; i < cases.size(); ++i)
      a.regret = std::max(a.regret, out.best_gain[i] - a.gain[i]);
    const auto& b = out.plans[out.robust];
    const auto& c = out.plans[out.minimax];
    if (a.floor > b.floor || (a.floor == b.floor && a.spent < b.spent)) out.robust = j;
    if (a.regret < c.regret || (a.regret == c.regret && a.spent < c.spent)) out.minimax = j;
  }
  return out;
}
} // namespace ecology::connectivity

// Budgeted representation of conservation features under uncertain scenarios.
// See conservation/README.md for modeling choices, bounds and limitations.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ecology::conservation {
using Cost = std::uint64_t;                       // whole units of a currency, effort, or area
using Amounts = std::vector<std::vector<double>>; // scenario, feature
enum class Status { available, required, excluded };
enum class Criterion { mean, worst };

struct Goal {
  double target; // positive, in units of this feature
  double weight = 1;
};
struct Site {
  Cost cost;
  Amounts amount;
  Status status = Status::available;
};

struct Portfolio {
  std::vector<std::size_t> selected;
  Cost cost = 0;
  Amounts represented, shortfall; // absolute units, one row per scenario
  std::vector<double> scores;     // [0,1], weighted capped representation
  double mean = 0, worst = 0;     // mean under supplied weights and minimum across scenarios
  bool targets_met = false;       // every feature in every scenario reaches its target
  bool complete = false;          // search exhausted, only set by optimize()
  std::size_t nodes = 0;          // visited search nodes
  double upper_bound = 1;         // bound on the optimal objective, 1 for unevaluated searches
};

class Landscape {
  // Capped achievement in target units. Keep long double in the search to
  // avoid premature saturation when a feature has very small contributions.
  using Vector = std::vector<long double>;
  struct State {
    Vector fractions;
    Vector scores;
    long double mean = 0, worst = 0;
    Cost cost = 0;
    long double score(Criterion objective) const { return objective == Criterion::mean ? mean : worst; }
  };
  struct Choice {
    State state;
    std::vector<std::size_t> selected;
  };

public:
  Landscape(std::vector<Goal> goals, std::vector<Site> sites, std::vector<double> scenario_weights = {})
      : goals_(std::move(goals)), sites_(std::move(sites)) {
    if (goals_.empty() || sites_.empty() || sites_.front().amount.empty())
      throw std::invalid_argument("conservation: supply goals, sites and scenarios");
    const auto n = sites_.front().amount.size();
    if (scenario_weights.empty()) scenario_weights.assign(n, 1.);
    if (scenario_weights.size() != n) throw std::invalid_argument("conservation: weight count must match scenarios");
    for (const auto& g : goals_) {
      if (!(std::isfinite(g.target) && g.target > 0))
        throw std::invalid_argument("conservation: targets must be positive");
      feature_.push_back(g.weight);
    }
    scenario_ = Vector(scenario_weights.begin(), scenario_weights.end());
    normalize(feature_);
    normalize(scenario_);
    for (std::size_t i = 0; i < sites_.size(); ++i) {
      const auto& site = sites_[i];
      if (site.amount.size() != n) throw std::invalid_argument("conservation: inconsistent scenario count");
      Vector rates;
      for (const auto& row : site.amount) {
        if (row.size() != goals_.size()) throw std::invalid_argument("conservation: inconsistent feature count");
        for (std::size_t j = 0; j < row.size(); ++j) {
          const double a = row[j];
          if (!(std::isfinite(a) && a >= 0)) throw std::invalid_argument("conservation: invalid contribution");
          rates.push_back(a >= goals_[j].target ? 1.L : static_cast<long double>(a) / goals_[j].target);
        }
      }
      fractions_.push_back(std::move(rates));
      switch (site.status) {
      case Status::required:
        required_.push_back(i);
        break;
      case Status::available:
        optional_.push_back(i);
        break;
      case Status::excluded:
        break;
      default:
        throw std::invalid_argument("conservation: invalid site status");
      }
    }
  }

  // Resolve an externally supplied plan, including checks on exclusions,
  // mandatory sites and double counting. No budget is imposed here.
  Portfolio evaluate(std::span<const std::size_t> selected) const {
    std::vector<bool> chosen(sites_.size());
    for (const auto i : selected) {
      if (i >= sites_.size() || chosen[i] || sites_[i].status == Status::excluded)
        throw std::invalid_argument("conservation: unknown, repeated or excluded site");
      chosen[i] = true;
    }
    for (const auto i : required_)
      if (!chosen[i]) throw std::invalid_argument("conservation: missing required site");
    return report(std::vector<std::size_t>(selected.begin(), selected.end()));
  }

  // Marginal improvement per cost, with a single-site safeguard. If the
  // worst score is tied, favor a step with a larger mean improvement per cost.
  Portfolio greedy(Cost budget, Criterion objective = Criterion::mean) const {
    return report(seed(budget, objective).selected);
  }

  // Branch and bound. If interrupted by the node limit, the incumbent remains
  // feasible and upper_bound covers all unexplored subtrees.
  Portfolio optimize(Cost budget, Criterion objective = Criterion::mean, std::size_t node_limit = 1000000) const {
    auto best = seed(budget, objective);
    if (!node_limit) throw std::invalid_argument("conservation: positive node limit required");
    struct Frame {
      std::size_t next;
      State state;
      std::size_t path;
      long double bound; // inherited bound for a pending exclusion branch
    };
    const auto root = initial(budget);
    auto path = required_;
    std::vector<Frame> pending{{0, root, path.size(), 1}};
    std::size_t nodes = 0;
    while (!pending.empty() && nodes < node_limit) {
      auto frame = std::move(pending.back());
      pending.pop_back();
      path.resize(frame.path);
      auto& state = frame.state;
      auto& index = frame.next;
      ++nodes;
      if (better(state, best.state, objective)) {
        best = {state, path};
      }
      // Skip sites that cannot fit or cannot improve any unsatisfied goal.
      while (index < optional_.size()) {
        const auto site = optional_[index];
        if (sites_[site].cost <= budget - state.cost && useful(state, site)) break;
        ++index;
      }
      if (index == optional_.size()) continue;
      const auto bound = std::min(frame.bound, upper(state, index, budget, objective));
      const auto incumbent = best.state.score(objective);
      if (bound < incumbent || (bound == incumbent && state.cost >= best.state.cost)) continue;
      const auto site = optional_[index++];
      auto more = add(state, site);
      frame.bound = bound;
      pending.push_back(std::move(frame));
      path.push_back(site);
      pending.push_back({pending.back().next, std::move(more), path.size(), bound});
    }
    auto result = report(best.selected);
    result.nodes = nodes;
    result.complete = pending.empty();
    long double high = best.state.score(objective);
    for (const auto& frame : pending)
      high = std::max(high, frame.bound);
    result.upper_bound = std::max(static_cast<double>(high), objective == Criterion::mean ? result.mean : result.worst);
    return result;
  }

private:
  std::vector<Goal> goals_;
  std::vector<Site> sites_;
  Vector scenario_, feature_;
  std::vector<Vector> fractions_;
  std::vector<std::size_t> required_, optional_;

  static void normalize(Vector& weights) {
    long double total = 0;
    for (auto w : weights) {
      if (!(std::isfinite(w) && w > 0)) throw std::invalid_argument("conservation: positive finite weights required");
      total += w;
    }
    if (!std::isfinite(total)) throw std::invalid_argument("conservation: overflowing total weight");
    for (auto& w : weights)
      w /= total;
  }

  State initial(Cost budget) const {
    State state{Vector(fractions_.front().size()), Vector(scenario_.size())};
    for (const auto i : required_) {
      if (sites_[i].cost > budget - state.cost) throw std::invalid_argument("conservation: required sites exceed budget");
      state = add(state, i);
    }
    return state;
  }

  bool useful(const State& state, std::size_t i) const {
    for (std::size_t j = 0; j < state.fractions.size(); ++j)
      if (state.fractions[j] < 1 && fractions_[i][j] > 0) return true;
    return false;
  }

  State add(const State& state, std::size_t i) const {
    if (sites_[i].cost > std::numeric_limits<Cost>::max() - state.cost)
      throw std::overflow_error("conservation: cost overflow");
    State next = state;
    next.cost += sites_[i].cost;
    next.worst = 1;
    next.mean = 0;
    std::size_t k = 0;
    for (std::size_t s = 0; s < scenario_.size(); ++s) {
      long double score = 0;
      for (auto w : feature_) {
        next.fractions[k] = std::min(1.L, next.fractions[k] + fractions_[i][k]);
        score += w * next.fractions[k];
        ++k;
      }
      next.scores[s] = std::min(1.L, score);
      next.mean += scenario_[s] * next.scores[s];
      next.worst = std::min(next.worst, next.scores[s]);
    }
    next.mean = std::min(1.L, next.mean);
    return next;
  }

  static bool better(const State& a, const State& b, Criterion c) {
    return a.score(c) > b.score(c) || (a.score(c) == b.score(c) && a.cost < b.cost);
  }

  static long double density(long double gain, Cost cost) {
    if (cost) return gain / cost;
    return gain > 0 ? std::numeric_limits<long double>::infinity() : 0;
  }

  Choice seed(Cost budget, Criterion c) const {
    if (c != Criterion::mean && c != Criterion::worst) throw std::invalid_argument("conservation: unknown objective");
    auto state = initial(budget);
    auto path = required_;
    Choice best{state, path};
    std::vector<bool> chosen(sites_.size());
    for (;;) {
      std::size_t winner = sites_.size();
      std::pair<long double, long double> top{0, 0};
      for (const auto i : optional_) {
        if (chosen[i] || sites_[i].cost > budget - state.cost) continue;
        auto next = add(state, i);
        if (path.size() == required_.size() && better(next, best.state, c)) {
          best = {next, path};
          best.selected.push_back(i);
        }
        const std::pair rank{density(next.score(c) - state.score(c), sites_[i].cost),
                             density(next.mean - state.mean, sites_[i].cost)};
        if (rank > top) {
          top = rank;
          winner = i;
        }
      }
      if (winner == sites_.size()) break;
      path.push_back(winner);
      chosen[winner] = true;
      state = add(state, winner);
      if (better(state, best.state, c)) best = {state, path};
    }
    return best;
  }

  // Single-site marginal gains in each scenario can only decrease after
  // adding sites. A fractional knapsack of current gains therefore supplies
  // a separate upper bound for each scenario, even when sites are indivisible.
  long double upper(const State& state, std::size_t start, Cost budget, Criterion c) const {
    long double aggregate = c == Criterion::mean ? 0.L : 1.L;
    std::vector<std::pair<long double, Cost>> items;
    for (std::size_t s = 0; s < scenario_.size(); ++s) {
      items.clear();
      auto remaining = budget - state.cost;
      for (std::size_t idx = start; idx < optional_.size(); ++idx) {
        const auto site = optional_[idx];
        const auto cost = sites_[site].cost;
        if (cost > remaining) continue;
        long double gain = 0;
        std::size_t j = feature_.size() * s;
        for (auto weight : feature_) {
          gain += weight * std::min(1 - state.fractions[j], fractions_[site][j]);
          ++j;
        }
        if (gain > 0) items.emplace_back(gain, cost);
      }
      std::sort(items.begin(), items.end(),
                [](const auto& a, const auto& b) { return density(a.first, a.second) > density(b.first, b.second); });
      long double value = state.scores[s];
      for (auto [gain, cost] : items) {
        if (cost > remaining) {
          value += gain * static_cast<long double>(remaining) / cost;
          break;
        }
        remaining -= cost;
        value += gain;
      }
      value = std::min(1.L, value);
      if (c == Criterion::mean)
        aggregate += scenario_[s] * value;
      else
        aggregate = std::min(aggregate, value);
    }
    // Favor exploration in close floating-point comparisons.
    const long double pad =
        16 * std::numeric_limits<long double>::epsilon() * (optional_.size() + scenario_.size() + feature_.size() + 1);
    return std::min(1.L, aggregate + pad);
  }

  Portfolio report(std::vector<std::size_t> selected) const {
    Portfolio result;
    std::sort(selected.begin(), selected.end());
    result.selected = std::move(selected);
    State state{Vector(fractions_.front().size()), Vector(scenario_.size())};
    std::vector<Vector> totals(scenario_.size(), Vector(feature_.size()));
    for (const auto i : result.selected) {
      state = add(state, i);
      for (std::size_t s = 0; s < scenario_.size(); ++s)
        for (std::size_t j = 0; j < feature_.size(); ++j)
          totals[s][j] += sites_[i].amount[s][j];
    }
    result.cost = state.cost;
    result.mean = static_cast<double>(state.mean);
    result.worst = static_cast<double>(state.worst);
    result.scores.assign(state.scores.begin(), state.scores.end());
    result.represented = Amounts(scenario_.size(), std::vector<double>(feature_.size()));
    result.shortfall = result.represented;
    result.targets_met = true;
    for (std::size_t s = 0; s < scenario_.size(); ++s) {
      for (std::size_t j = 0; j < feature_.size(); ++j) {
        const auto x = totals[s][j];
        if (x > std::numeric_limits<double>::max()) throw std::overflow_error("conservation: amount overflow");
        result.represented[s][j] = static_cast<double>(x);
        result.shortfall[s][j] = static_cast<double>(std::max(0.L, goals_[j].target - x));
        if (x < goals_[j].target) result.targets_met = false;
      }
    }
    return result;
  }
};
} // namespace ecology::conservation

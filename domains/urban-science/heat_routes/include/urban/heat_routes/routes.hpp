// Exact nondominated walks for a whole-second deadline and several
// simultaneous exposure scenarios. See heat_routes/README.md.
#pragma once

#include "exposure.hpp"
#include <morphe/combinatorics/shortest_paths.hpp>

#include <functional>
#include <map>
#include <queue>
#include <tuple>

namespace urban::heat_routes {

using Ids = std::vector<std::size_t>;
struct Link {
  std::size_t from = 0, to = 0;
  Second seconds = 0;
  std::vector<Profile> profiles; // same order of scenarios on every link
};
struct Request {
  std::size_t source = 0;
  Ids destinations; // stop on first entry to any one
  Second departure = 0, budget = 0;
};
struct Walk {
  std::size_t destination = 0;
  Second elapsed = 0;
  Values exposure; // one integral per scenario
  Ids links;       // link indices in travel order
};
struct Frontier {
  Metric metric;
  std::vector<Walk> walks;
  std::size_t generated = 0; // cumulative stored labels, including superseded labels
};
struct Limits {
  std::size_t labels = 1000000; // fail explicitly on exhaustion
};

class Network {
  std::vector<Link> links_;
  std::vector<Ids> out_;
  morphe::combinatorics::WeightedAdjacency reverse_;
  std::size_t scenarios_;
  Metric metric_;
  bool stationary_ = true;
  Second begin_ = -detail::bound, end_ = detail::bound;

  struct Label {
    std::size_t vertex;
    Second elapsed;
    Values exposure;
    std::size_t parent, link;
    bool live = true;
    bool dominates(const Label& b) const {
      if (elapsed > b.elapsed) return false;
      for (std::size_t k = 0; k < exposure.size(); ++k)
        if (exposure[k] > b.exposure[k]) return false;
      return true;
    }
  };

public:
  Network(std::size_t vertices, std::vector<Link> links) : links_(std::move(links)), out_(vertices), reverse_(vertices) {
    detail::require(vertices && !links_.empty() && !links_.front().profiles.empty(),
                    "heat routes: empty network or scenario list");
    scenarios_ = links_.front().profiles.size();
    metric_ = links_.front().profiles.front().metric();
    for (std::size_t k = 0; k < links_.size(); ++k) {
      const auto& a = links_[k];
      detail::require(a.from < vertices && a.to < vertices && a.seconds > 0 && a.seconds <= detail::bound,
                      "heat routes: invalid link endpoints or duration");
      detail::require(a.profiles.size() == scenarios_, "heat routes: missing scenario");
      for (const auto& p : a.profiles) {
        detail::require(!p.windows().empty() && p.metric() == metric_, "heat routes: incompatible exposure metrics");
        stationary_ &= p.stationary();
        begin_ = std::max(begin_, p.windows().front().begin);
        end_ = std::min(end_, p.windows().back().end);
      }
      out_[a.from].push_back(k);
      reverse_[a.to].push_back({a.from, double(a.seconds)});
    }
    detail::require(end_ > begin_, "heat routes: no common observation window");
  }
  std::size_t vertices() const { return out_.size(); }
  const std::vector<Link>& links() const { return links_; }
  Metric metric() const { return metric_; }
  bool stationary() const { return stationary_; }
  std::size_t scenarios() const { return scenarios_; }

  // An optional multiplier applied to every scenario on each link, e.g.
  // the transmitted fraction after adding direct-beam shade.
  Frontier frontier(const Request& request, Limits limits = {}, std::span<const double> transmission = {}) const {
    const auto n = vertices();
    const auto [origin, goals, start, budget] = request;
    detail::window(start, budget);
    detail::require(origin < n && !goals.empty() && limits.labels > 0, "heat routes: invalid request");
    detail::require(start >= begin_ && start + budget <= end_,
                    "heat routes: requested horizon lacks complete exposure data");
    if (!transmission.empty()) {
      detail::require(transmission.size() == links_.size() && metric_.quantity != Quantity::degree_seconds,
                      "heat routes: attenuation requires one radiative multiplier per link");
      for (double x : transmission)
        detail::require(x >= 0 && x <= 1, "heat routes: transmission outside [0,1]");
    }
    std::vector<bool> goal(n);
    std::vector<std::pair<std::size_t, double>> targets;
    for (auto g : goals) {
      detail::require(g < n, "heat routes: unknown destination");
      goal[g] = true;
      targets.emplace_back(g, 0.);
    }
    const auto remaining = morphe::combinatorics::dijkstra(reverse_, targets, double(budget)).distance;
    Frontier result{metric_, {}};
    if (remaining[origin] > budget) return result;

    std::vector<Label> labels;
    std::vector<std::map<Second, Ids>> at(n);
    Ids terminal;
    using Item = std::pair<Second, std::size_t>;
    std::priority_queue<Item, std::vector<Item>, std::greater<>> queue;
    const auto offer = [&](Label candidate) {
      const auto v = candidate.vertex;
      // At intermediate vertices dynamic fields allow dominance only
      // for the SAME arrival second. The destination has no suffix.
      auto& front = goal[v] ? terminal : at[v][stationary_ ? 0 : candidate.elapsed];
      for (auto id : front)
        if (labels[id].dominates(candidate)) return;
      if (labels.size() >= limits.labels)
        throw std::length_error("heat routes: label budget exhausted before an exact frontier was available");
      std::erase_if(front, [&](std::size_t id) {
        if (!candidate.dominates(labels[id])) return false;
        labels[id].live = false;
        return true;
      });
      const auto id = labels.size();
      front.push_back(id);
      if (!goal[v]) queue.emplace(candidate.elapsed, id);
      labels.push_back(std::move(candidate));
    };
    constexpr std::size_t none = std::numeric_limits<std::size_t>::max();
    offer({origin, 0, Values(scenarios_), none, none});
    while (!queue.empty()) {
      const auto [elapsed, id] = queue.top();
      queue.pop();
      if (!labels[id].live) continue;
      // A completed walk below this prefix in every component also
      // dominates every extension, since all exposure costs are nonnegative.
      bool settled = false;
      for (auto k : terminal)
        if (labels[k].dominates(labels[id])) {
          settled = true;
          break;
        }
      if (settled) continue;
      const auto vertex = labels[id].vertex;
      for (auto p : out_[vertex]) {
        const auto& a = links_[p];
        if (a.seconds > budget - elapsed || remaining[a.to] > budget - elapsed - a.seconds) continue;
        auto exposure = labels[id].exposure;
        const double gain = transmission.empty() ? 1. : transmission[p];
        for (std::size_t j = 0; j < scenarios_; ++j) {
          const auto added = a.profiles[j].integrate(start + elapsed, a.seconds);
          exposure[j] = detail::checked(exposure[j] + gain * added);
        }
        offer({a.to, elapsed + a.seconds, std::move(exposure), id, p});
      }
    }
    for (auto id : terminal) {
      const auto& last = labels[id];
      Walk w{last.vertex, last.elapsed, last.exposure, {}};
      for (auto p = id; labels[p].parent != none; p = labels[p].parent)
        w.links.push_back(labels[p].link);
      std::reverse(w.links.begin(), w.links.end());
      result.walks.push_back(std::move(w));
    }
    std::sort(result.walks.begin(), result.walks.end(), [](const Walk& a, const Walk& b) {
      return std::tie(a.elapsed, a.exposure) < std::tie(b.elapsed, b.exposure);
    });
    result.generated = labels.size();
    return result;
  }
};

struct Preference {
  Values weights;       // positive scenario weights, empty for uniform
  double tail_mass = 0; // 0 worst case, 1 mean, otherwise mean over worst probability mass
  bool regret = false;
  double time_price = 0; // extra cost per second, in units of the chosen metric
};
struct Selection {
  std::size_t index = 0; // into Frontier.walks
  double score = 0.;
  Values clairvoyant; // optimum in each scenario if revealed before route choice
};

namespace detail {
inline double tail(const Values& cost, const Values& weight, double fraction) {
  if (fraction == 0) return *std::max_element(cost.begin(), cost.end());
  Ids order;
  long double mass = 0;
  for (std::size_t j = 0; j < cost.size(); ++j) {
    order.push_back(j);
    mass += weight[j];
  }
  std::sort(order.begin(), order.end(), [&](auto a, auto b) { return cost[a] > cost[b]; });
  const long double target = mass * fraction;
  if (!(target > 0 && std::isfinite(target)))
    throw std::invalid_argument("heat routes: invalid scenario probability mass");
  long double remaining = target, sum = 0;
  for (auto j : order) {
    const long double take = std::min(remaining, static_cast<long double>(weight[j]));
    sum += take * cost[j];
    remaining -= take;
    if (remaining <= 0) break;
  }
  return checked(double(sum / target));
}
} // namespace detail

inline Selection select(const Frontier& f, const Preference& rule = {}) {
  detail::require(!f.walks.empty() && !f.walks.front().exposure.empty(), "heat routes: no eligible walk");
  const auto n = f.walks.front().exposure.size();
  const auto weight = rule.weights.empty() ? Values(n, 1.) : rule.weights;
  detail::require(weight.size() == n && rule.tail_mass >= 0 && rule.tail_mass <= 1 && rule.time_price >= 0 &&
                      std::isfinite(rule.time_price),
                  "heat routes: invalid preference");
  for (double v : weight)
    detail::require(v > 0 && std::isfinite(v), "heat routes: invalid scenario weight");
  constexpr double infinity = std::numeric_limits<double>::infinity();
  Selection out{0, infinity, Values(n, infinity)};
  const auto cost = [&](const Walk& w, std::size_t j) {
    return detail::checked(w.exposure[j] + rule.time_price * w.elapsed);
  };
  for (const auto& w : f.walks) {
    detail::require(w.exposure.size() == n && w.elapsed >= 0, "heat routes: malformed frontier");
    for (std::size_t j = 0; j < n; ++j) {
      detail::require(w.exposure[j] >= 0, "heat routes: invalid exposure");
      out.clairvoyant[j] = std::min(out.clairvoyant[j], cost(w, j));
    }
  }
  Values scores(n);
  for (std::size_t i = 0; i < f.walks.size(); ++i) {
    const auto& w = f.walks[i];
    for (std::size_t j = 0; j < n; ++j)
      scores[j] = cost(w, j) - (rule.regret ? out.clairvoyant[j] : 0.);
    const double risk = detail::tail(scores, weight, rule.tail_mass);
    if (risk < out.score || (risk == out.score && w.elapsed < f.walks[out.index].elapsed)) {
      out.score = risk;
      out.index = i;
    }
  }
  return out;
}
} // namespace urban::heat_routes

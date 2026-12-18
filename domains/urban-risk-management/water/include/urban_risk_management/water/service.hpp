// Pressure-driven group service during overlapping outages.
#pragma once
#include <civil_engineering/water/water.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban_risk_management::water {
namespace hydraulic = civil_engineering::water;
using Seconds = std::int64_t;
struct Service {
  double minimum_pressure_m = 0, required_pressure_m = 20;
  double adequate_fraction = .9;
};
struct Users {
  std::string junction, group;
  double people = 0;
  double demand_share = 1; // partition junction demand
  double priority = 1;     // relative weight in the weighted volume objective
};
struct Outage {
  std::string link;
  Seconds start_s = 0, end_s = std::numeric_limits<Seconds>::max(); // [start,end)
};
struct Impact {
  double required_m3 = 0, delivered_m3 = 0, deficit_m3 = 0;
  double active_person_h = 0, below_person_h = 0, isolated_person_h = 0;
  double equivalent_person_h = 0; // unmet fraction x people x hours
  double weighted_deficit_m3 = 0;
  std::optional<double> delivered_fraction() const {
    if (!required_m3) return std::nullopt;
    return delivered_m3 / required_m3;
  }
};
struct Burden {
  Impact total;
  std::map<std::string, Impact> by_group;
};
struct Junction {
  std::string id;
  double requested_m3_s, delivered_m3_s;
  std::optional<double> pressure_m; // absent when isolated from every reservoir
};
struct Period {
  Seconds start_s, end_s;
  std::set<std::string> failed;
  std::vector<Junction> junctions;
  Burden burden;
};
struct Interruption {
  Seconds start_s, end_s; // observed part only
  bool left_censored, right_censored;
};
struct Trajectory {
  std::vector<Period> periods;
  Burden burden;

  // A period with no demand can establish neither failure nor recovery.
  // Keep censored episodes separate rather than bridging unobserved gaps.
  std::vector<Interruption> interruptions(const std::string& junction, double minimum_fraction) const {
    if (!(minimum_fraction > 0 && minimum_fraction <= 1))
      throw std::invalid_argument("urban water: invalid interruption threshold");
    std::vector<Interruption> result;
    bool observed = false, below = false;
    for (const auto& period : periods) {
      const auto it =
          std::find_if(period.junctions.begin(), period.junctions.end(), [&](const auto& j) { return j.id == junction; });
      if (it == period.junctions.end()) throw std::invalid_argument("urban water: unknown junction");
      if (!it->requested_m3_s) {
        observed = below = false;
        continue;
      }
      const bool deficient = it->delivered_m3_s / it->requested_m3_s < minimum_fraction;
      if (deficient && !below) result.push_back({period.start_s, period.end_s, !observed, true});
      if (deficient) result.back().end_s = period.end_s;
      if (below && !deficient) result.back().right_censored = false;
      observed = true;
      below = deficient;
    }
    return result;
  }
};

namespace detail {
inline void require(bool b, const std::string& msg) {
  if (!b) throw std::invalid_argument("urban water: " + msg);
}
inline bool nonnegative(double x) { return std::isfinite(x) && x >= 0; }
inline double finite(double x) {
  if (!std::isfinite(x)) throw std::overflow_error("urban water: numerical overflow");
  return x;
}
inline void accumulate(Impact& a, const Impact& b, double factor = 1) {
  a.required_m3 = finite(a.required_m3 + factor * b.required_m3);
  a.delivered_m3 = finite(a.delivered_m3 + factor * b.delivered_m3);
  a.deficit_m3 = finite(a.deficit_m3 + factor * b.deficit_m3);
  a.active_person_h = finite(a.active_person_h + factor * b.active_person_h);
  a.isolated_person_h = finite(a.isolated_person_h + factor * b.isolated_person_h);
  a.below_person_h = finite(a.below_person_h + factor * b.below_person_h);
  a.equivalent_person_h = finite(a.equivalent_person_h + factor * b.equivalent_person_h);
  a.weighted_deficit_m3 = finite(a.weighted_deficit_m3 + factor * b.weighted_deficit_m3);
}
inline void accumulate(Burden& a, const Burden& b, double factor = 1) {
  accumulate(a.total, b.total, factor);
  for (const auto& [g, x] : b.by_group)
    accumulate(a.by_group[g], x, factor);
}
} // namespace detail

// Repeated steady states for reservoir-fed networks. Tank storage and
// operational controls need a stateful solver, outside this model.
class Model {
public:
  Model(hydraulic::Network network, std::vector<Users> users, Service service = {})
      : network_(std::move(network)), users_(std::move(users)), service_(service) {
    using detail::nonnegative;
    using detail::require;
    const auto& n = network_;
    require(n.tanks.empty() && n.controls.empty(), "storage and operational controls are unsupported");
    require(!n.junctions.empty() && !n.reservoirs.empty(), "need junctions and a reservoir");
    require(n.headloss == "H-W" || n.headloss == "D-W", "unsupported head loss");
    require(nonnegative(n.demand_multiplier), "invalid demand multiplier");
    require(nonnegative(service.minimum_pressure_m) && std::isfinite(service.required_pressure_m) &&
                service.required_pressure_m > service.minimum_pressure_m,
            "invalid pressure range");
    require(service.adequate_fraction > 0 && service.adequate_fraction <= 1, "invalid service threshold");
    if (!n.patterns.empty()) {
      require(n.pattern_step >= 1 && n.pattern_step <= 0x1p53 && std::floor(n.pattern_step) == n.pattern_step,
              "pattern step must be positive whole seconds");
      step_ = static_cast<Seconds>(n.pattern_step);
      for (const auto& [key, values] : n.patterns)
        require(!key.empty() && !values.empty() && std::all_of(values.begin(), values.end(), nonnegative),
                "invalid pattern");
    }
    auto node = [&](const std::string& id, const std::string& pattern) {
      require(!id.empty() && nodes_.emplace(id, nodes_.size()).second, "duplicate or empty node name");
      require(pattern.empty() || n.patterns.contains(pattern), "missing pattern for " + id);
    };
    for (const auto& j : n.junctions) {
      node(j.id, j.pattern);
      require(std::isfinite(j.elevation) && nonnegative(j.demand), "invalid elevation or demand at " + j.id);
    }
    for (const auto& r : n.reservoirs) {
      node(r.id, r.pattern);
      require(std::isfinite(r.head), "invalid reservoir head");
    }
    std::set<std::string> links;
    auto link = [&](const auto& p) {
      require(!p.id.empty() && links.insert(p.id).second, "empty or duplicate link name");
      require(nodes_.contains(p.from) && nodes_.contains(p.to) && p.from != p.to, "invalid endpoints of " + p.id);
      if (p.open) available_.insert(p.id);
    };
    for (const auto& p : n.pipes) {
      link(p);
      require(nonnegative(p.length) && p.length > 0 && nonnegative(p.diameter) && p.diameter > 0 &&
                  nonnegative(p.roughness) && (n.headloss == "D-W" || p.roughness > 0) && nonnegative(p.minor_loss),
              "invalid pipe " + p.id);
    }
    for (const auto& p : n.pumps) {
      link(p);
      require(!p.curve.empty() && p.pattern.empty() && p.power == 0, "need a fixed-speed pump curve");
      for (std::size_t k = 0; k < p.curve.size(); ++k) {
        const auto [q, h] = p.curve[k];
        require(nonnegative(q) && nonnegative(h) && (!k || (q > p.curve[k - 1].first && h < p.curve[k - 1].second)),
                "invalid pump curve");
      }
      require(p.curve.front().second > 0 && (p.curve.size() > 1 || p.curve.front().first > 0),
              "invalid pump operating point");
    }
    std::vector<long double> share(n.junctions.size());
    std::set<std::pair<std::string, std::string>> assigned;
    for (const auto& u : users_) {
      require(nodes_.contains(u.junction) && nodes_.at(u.junction) < n.junctions.size() && !u.group.empty() &&
                  assigned.emplace(u.junction, u.group).second,
              "invalid or duplicate junction and group");
      require(nonnegative(u.people) && nonnegative(u.priority) && u.demand_share > 0 && u.demand_share <= 1,
              "invalid people, priority or demand share");
      share[nodes_.at(u.junction)] += u.demand_share;
    }
    for (std::size_t i = 0; i < share.size(); ++i)
      require((!share[i] && n.junctions[i].demand == 0) || std::abs(share[i] - 1) <= 1e-12,
              "shares must partition junction demand");
    for (auto& u : users_)
      u.demand_share /= static_cast<double>(share[nodes_.at(u.junction)]);
  }

  void check_link(const std::string& id) const {
    detail::require(available_.contains(id), "unknown or normally closed link " + id);
  }

  // Absolute start and end keep patterns in phase across subintervals.
  Trajectory evaluate(Seconds end_s, const std::vector<Outage>& outages = {}, Seconds start_s = 0) const {
    detail::require(start_s >= 0 && start_s < end_s, "invalid study window");
    std::set<Seconds> boundaries{start_s, end_s};
    for (const auto& o : outages) {
      check_link(o.link);
      detail::require(o.start_s >= 0 && o.start_s < o.end_s, "invalid outage interval");
      if (o.start_s > start_s && o.start_s < end_s) boundaries.insert(o.start_s);
      if (o.end_s > start_s && o.end_s < end_s) boundaries.insert(o.end_s);
    }
    if (step_) {
      const auto offset = step_ - start_s % step_;
      if (offset < end_s - start_s) {
        for (auto t = start_s + offset; t < end_s;) {
          boundaries.insert(t);
          if (end_s - t <= step_) break;
          t += step_;
        }
      }
    }
    Trajectory out;
    for (auto it = boundaries.begin(); *it < end_s; ++it) {
      std::set<std::string> failed;
      for (const auto& o : outages)
        if (o.start_s <= *it && *it < o.end_s) failed.insert(o.link);
      auto p = period(*it, *std::next(it), failed);
      detail::accumulate(out.burden, p.burden);
      out.periods.push_back(std::move(p));
    }
    return out;
  }

private:
  hydraulic::Network network_;
  std::vector<Users> users_;
  Service service_;
  std::map<std::string, std::size_t> nodes_;
  std::set<std::string> available_;
  Seconds step_ = 0;

  // Structural isolation is determined separately from hydraulic shortfall.
  // Suppress any isolated subgraph before solving. A disconnected high
  // elevation junction cannot act as a source for its lower neighbours.
  std::vector<bool> supplied(const hydraulic::Network& n, const std::vector<bool>& open) const {
    std::vector<std::vector<std::size_t>> adjacency(nodes_.size());
    std::size_t k = 0;
    const auto edge = [&](const auto& p, bool directed) {
      if (!open[k++]) return;
      const auto i = nodes_.at(p.from), j = nodes_.at(p.to);
      adjacency[i].push_back(j);
      if (!directed) adjacency[j].push_back(i);
    };
    for (const auto& p : n.pipes)
      edge(p, p.check_valve);
    for (const auto& p : n.pumps)
      edge(p, true);
    std::vector<bool> reached(nodes_.size());
    std::vector<std::size_t> stack;
    for (const auto& r : n.reservoirs)
      stack.push_back(nodes_.at(r.id));
    while (!stack.empty()) {
      const auto i = stack.back();
      stack.pop_back();
      if (reached[i]) continue;
      reached[i] = true;
      for (const auto j : adjacency[i])
        if (!reached[j]) stack.push_back(j);
    }
    return reached;
  }

  Period period(Seconds first, Seconds end, const std::set<std::string>& failed) const {
    Period p{first, end, failed, {}, {}};
    auto n = network_;
    // Resolve integer pattern indices here to avoid rounding a time to
    // the following step. The civil solver then receives fixed inputs.
    const auto scale = [&](const std::string& pattern) {
      if (pattern.empty()) return 1.;
      const auto& values = n.patterns.at(pattern);
      return values[static_cast<std::uint64_t>(first / step_) % values.size()];
    };
    for (auto& r : n.reservoirs)
      r.head = detail::finite(r.head * scale(r.pattern));
    std::vector<double> required;
    for (auto& j : n.junctions) {
      const bool fallback = j.pattern.empty() && n.patterns.contains(n.default_pattern);
      j.demand = detail::finite(j.demand * n.demand_multiplier * scale(fallback ? n.default_pattern : j.pattern));
      required.push_back(j.demand);
    }
    n.patterns.clear();
    n.demand_multiplier = 1;
    std::vector<bool> active;
    for (auto& pipe : n.pipes)
      active.push_back(pipe.open = pipe.open && !failed.contains(pipe.id));
    for (auto& pump : n.pumps)
      active.push_back(pump.open = pump.open && !failed.contains(pump.id));
    auto reachable = supplied(n, active);
    const auto connected = [&](const auto& link) {
      return reachable[nodes_.at(link.from)] && reachable[nodes_.at(link.to)];
    };
    for (auto& pipe : n.pipes)
      pipe.open = pipe.open && connected(pipe);
    for (auto& pump : n.pumps)
      pump.open = pump.open && connected(pump);
    for (std::size_t i = 0; i < n.junctions.size(); ++i)
      if (!reachable[i]) n.junctions[i].demand = 0;
    hydraulic::Options options;
    options.pressure_driven = true;
    options.minimum_pressure = service_.minimum_pressure_m;
    options.required_pressure = service_.required_pressure_m;
    const auto solution = hydraulic::solve(n, options);
    if (!solution.converged || solution.status_rounds >= 12 || !std::isfinite(solution.residual) ||
        !std::isfinite(solution.balance))
      throw std::runtime_error("urban water: hydraulic solution did not settle");
    reachable = supplied(n, solution.open);
    for (std::size_t i = 0; i < n.junctions.size(); ++i) {
      Junction j{n.junctions[i].id, required[i], 0, std::nullopt};
      if (reachable[i]) {
        j.pressure_m = detail::finite(solution.pressure[i]);
        j.delivered_m3_s = detail::finite(solution.demand[i]);
      }
      p.junctions.push_back(j);
    }

    const double seconds = static_cast<double>(end - first);
    for (const Users& u : users_) {
      const auto& j = p.junctions[nodes_.at(u.junction)];
      auto& group = p.burden.by_group[u.group];
      if (!j.requested_m3_s) continue;
      const auto fraction = j.delivered_m3_s / j.requested_m3_s;
      Impact b;
      b.required_m3 = j.requested_m3_s * u.demand_share * seconds;
      b.delivered_m3 = j.delivered_m3_s * u.demand_share * seconds;
      b.deficit_m3 = (j.requested_m3_s - j.delivered_m3_s) * u.demand_share * seconds;
      b.active_person_h = u.people * (seconds / 3600);
      if (fraction < service_.adequate_fraction) b.below_person_h = b.active_person_h;
      if (!j.pressure_m) b.isolated_person_h = b.active_person_h;
      b.equivalent_person_h = b.active_person_h * (1 - fraction);
      b.weighted_deficit_m3 = b.deficit_m3 * u.priority;
      detail::accumulate(group, b);
      detail::accumulate(p.burden.total, b);
    }
    return p;
  }
};
} // namespace urban_risk_management::water

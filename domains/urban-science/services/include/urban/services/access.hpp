// Structural shortages, population-weighted disparities and potential access.
#pragma once

#include "choice.hpp"
#include <morphe/combinatorics/flows.hpp>
#include <nomos/measurement/inequality.hpp>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <map>
#include <optional>
#include <stdexcept>
#include <vector>

namespace urban::services {

struct Bottleneck {
  double demand = 0, reachable_capacity = 0, maximum = 0;
  double isolated = 0, aggregate_shortage = 0, spatial_mismatch = 0;
  std::vector<std::size_t> constrained_origins, neighbours;
  double constrained_demand = 0, neighbour_capacity = 0;
  Vector flow; // One maximum assignment, in link order.
};

// Infinite internal arcs make the source side of a minimum cut closed
// under reachability from origins to their providers.
inline Bottleneck bottleneck(const Market& market) {
  namespace mc = morphe::combinatorics;
  Bottleneck out;
  out.demand = detail::validate(market);
  const auto n = market.origins.size(), p = market.providers.size(), source = n + p, sink = source + 1;
  std::vector<mc::FlowArc> arcs;
  std::vector<bool> reached(p), possible(n);
  for (const auto& [i, j, t] : market.links) {
    arcs.push_back({i, n + j, std::numeric_limits<double>::infinity()});
    reached[j] = true;
    if (market.providers[j].capacity > 0) possible[i] = true;
  }
  for (std::size_t i = 0; i < n; ++i) {
    const auto d = market.origins[i].demand;
    arcs.push_back({source, i, d});
    if (!possible[i]) out.isolated += d;
  }
  for (std::size_t j = 0; j < p; ++j) {
    const auto c = market.providers[j].capacity;
    arcs.push_back({n + j, sink, c});
    if (reached[j]) out.reachable_capacity += c;
  }
  const auto flow = mc::max_flow(sink + 1, arcs, source, sink, 0.);
  out.maximum = flow.value;
  out.flow.assign(flow.flow.begin(), flow.flow.begin() + market.links.size());
  for (std::size_t i = 0; i < n; ++i)
    if (flow.source_side[i]) {
      out.constrained_origins.push_back(i);
      out.constrained_demand += market.origins[i].demand;
    }
  for (std::size_t j = 0; j < p; ++j)
    if (flow.source_side[n + j]) {
      out.neighbours.push_back(j);
      out.neighbour_capacity += market.providers[j].capacity;
    }
  out.aggregate_shortage = std::max(0., out.demand - out.isolated - out.reachable_capacity);
  out.spatial_mismatch = std::max(0., out.demand - out.maximum - out.isolated - out.aggregate_shortage);
  return out;
}

struct Group {
  double demand = 0, served = 0, isolated = 0, travel = 0;
  double rate() const { return served / demand; }
};

struct Distribution {
  double gini, theil, within, between;
};

struct Access {
  std::map<std::size_t, Group> groups;
  double rate = 0, group_floor = 1, mean_squared_shortfall = 0;
  std::optional<Distribution> inequality; // Undefined for zero service everywhere.
};

namespace detail {
inline Access summarize(const Market& m, const Choice& assignment) {
  Access out;
  std::vector<bool> possible(m.origins.size());
  for (std::size_t k = 0; k < m.links.size(); ++k) {
    const auto& [i, j, t] = m.links[k];
    if (m.providers[j].capacity > 0) possible[i] = true;
    out.groups[m.origins[i].group].travel += t * assignment.flow[k];
  }
  Vector weights;
  double total = 0;
  for (std::size_t i = 0; i < m.origins.size(); ++i) {
    const auto& origin = m.origins[i];
    const auto d = origin.demand;
    weights.push_back(d);
    total += d;
    auto& group = out.groups[origin.group];
    group.demand += d;
    group.served += d * assignment.probability[i];
    if (!possible[i]) group.isolated += d;
    const double unmet = 1 - assignment.probability[i];
    out.mean_squared_shortfall += d * unmet * unmet;
  }
  out.mean_squared_shortfall /= total;
  out.rate = assignment.served / total;
  Vector means, mass;
  for (const auto& entry : out.groups) {
    const auto& g = entry.second;
    out.group_floor = std::min(out.group_floor, g.rate());
    means.push_back(g.rate());
    mass.push_back(g.demand);
  }
  if (out.rate > 0) {
    using namespace nomos::measurement;
    const double t = theil_t(assignment.probability, weights), b = theil_t(means, mass);
    out.inequality = Distribution{std::max(0., gini(assignment.probability, weights)), t, std::max(0., t - b), b};
  }
  return out;
}
} // namespace detail

struct Analysis {
  Vector gravity;
  nomos::measurement::FloatingCatchment floating;
  Bottleneck limit;
  Choice choice;
  Access access;
};

inline Analysis analyze(const Market& market, Controls controls = {}) {
  auto choice = choose(market, controls);
  Vector demand, supply;
  for (const auto& i : market.origins)
    demand.push_back(i.demand);
  for (const auto& j : market.providers)
    supply.push_back(j.capacity);
  namespace measurement = nomos::measurement;
  const measurement::Catchment decay{std::numeric_limits<double>::infinity(), measurement::Decay::exponential,
                                     market.beta};
  auto access = detail::summarize(market, choice);
  auto floating = measurement::two_step(market.links, demand, supply, decay);
  for (const auto& link : market.links)
    if (supply[link.supply] > 0 && !std::isfinite(floating.ratio[link.supply]))
      throw std::overflow_error("services: unresolved floating catchment ratio");
  for (const auto value : floating.access)
    detail::checked(value);
  return {measurement::gravity(market.links, supply, demand.size(), decay), std::move(floating), bottleneck(market),
          std::move(choice), std::move(access)};
}

} // namespace urban::services

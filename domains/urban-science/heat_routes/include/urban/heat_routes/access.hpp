// Access with time and exposure constraints. Separate a common route
// from routes chosen after a scenario is revealed. See heat_routes/README.md.
#pragma once

#include "routes.hpp"

#include <optional>

namespace urban::heat_routes {

struct Cohort {
  std::size_t group = 0;
  double people = 0.;
  Request trip;
  double cap = std::numeric_limits<double>::quiet_NaN(); // maximum integrated exposure, same units as the network
};

struct Access {
  double people = 0, in_time = 0, fixed_route = 0, adaptive = 0;
  double fastest_person_seconds = 0, minimax_person_seconds = 0;
  double fastest_person_exposure = 0, minimax_person_exposure = 0; // among people with at least one timely route
  double coverage() const {
    if (!(people > 0)) throw std::domain_error("heat routes: empty population");
    return fixed_route / people;
  }
};

struct TripAudit {
  std::optional<Walk> fastest, minimax;
  double fastest_peak = 0, minimax_peak = 0, adaptive_peak = 0;
};
struct Assessment {
  Access all;
  std::map<std::size_t, Access> groups;
  std::vector<TripAudit> trips;
  double least_coverage = 1.;
};

namespace detail {
inline double peak(const Values& v) { return *std::max_element(v.begin(), v.end()); }
inline void add(Access& a, const Cohort& q, const TripAudit& trip) {
  const auto count = q.people;
  a.people = checked(a.people + count);
  if (!trip.fastest) return;
  a.in_time = checked(a.in_time + count);
  if (trip.minimax_peak <= q.cap) a.fixed_route = checked(a.fixed_route + count);
  if (trip.adaptive_peak <= q.cap) a.adaptive = checked(a.adaptive + count);
  a.fastest_person_seconds = checked(a.fastest_person_seconds + count * trip.fastest->elapsed);
  a.minimax_person_seconds = checked(a.minimax_person_seconds + count * trip.minimax->elapsed);
  a.fastest_person_exposure = checked(a.fastest_person_exposure + count * trip.fastest_peak);
  a.minimax_person_exposure = checked(a.minimax_person_exposure + count * trip.minimax_peak);
}
} // namespace detail

inline Assessment assess(const Network& graph, std::span<const Cohort> demand, Limits limits = {},
                         std::span<const double> transmission = {}) {
  detail::require(!demand.empty(), "heat routes: no population requests");
  Assessment out;
  for (const auto& q : demand) {
    detail::require(q.people > 0 && std::isfinite(q.people) && q.cap >= 0 && std::isfinite(q.cap),
                    "heat routes: invalid population or exposure limit");
    auto& a = out.trips.emplace_back();
    const auto f = graph.frontier(q.trip, limits, transmission);
    if (!f.walks.empty()) {
      const auto robust = select(f);
      a.minimax = f.walks[robust.index];
      a.minimax_peak = robust.score;
      a.adaptive_peak = detail::peak(robust.clairvoyant);
      for (const auto& w : f.walks) {
        if (w.elapsed > f.walks.front().elapsed) break;
        const auto value = detail::peak(w.exposure);
        if (!a.fastest || value < a.fastest_peak) {
          a.fastest = w;
          a.fastest_peak = value;
        }
      }
    }
    detail::add(out.all, q, a);
    detail::add(out.groups[q.group], q, a);
  }
  for (const auto& [id, g] : out.groups)
    out.least_coverage = std::min(out.least_coverage, g.coverage());
  return out;
}

struct Project {
  std::uint64_t cost = 0;
  Ids links; // directed link IDs
  double transmission =
      std::numeric_limits<double>::quiet_NaN(); // remaining direct component, zero gives full interception
};
enum class Priority { least_served, total_coverage, exposure };
struct Plan {
  Ids chosen;
  std::uint64_t cost = 0;
  Assessment access;
  std::size_t evaluated = 0;
};

// Enumerate all affordable subsets. Recompute the route set for every
// portfolio, including the empty one. Overlap uses the most protective
// treatment at a link. Supply distinct links for partial-length coverage.
inline Plan invest(const Network& graph, std::span<const Cohort> demand, std::span<const Project> projects,
                   std::uint64_t budget, Priority priority = Priority::least_served, std::size_t max_plans = 10000,
                   Limits limits = {}) {
  detail::require(graph.metric().quantity != Quantity::degree_seconds,
                  "heat routes: direct shade cannot scale temperature");
  detail::require(priority == Priority::least_served || priority == Priority::total_coverage ||
                      priority == Priority::exposure,
                  "heat routes: unknown priority");
  for (const auto& p : projects) {
    detail::require(p.cost > 0 && p.transmission >= 0 && p.transmission <= 1 && !p.links.empty(),
                    "heat routes: invalid project");
    for (auto link : p.links)
      detail::require(link < graph.links().size(), "heat routes: project outside network");
  }
  const auto rank = [&](const Assessment& r) {
    const double coverage = r.all.fixed_route, floor = r.least_coverage, benefit = -r.all.minimax_person_exposure;
    if (priority == Priority::total_coverage) return std::tuple{coverage, floor, benefit};
    if (priority == Priority::exposure) return std::tuple{benefit, floor, coverage};
    return std::tuple{floor, coverage, benefit};
  };
  Plan best;
  Ids chosen;
  std::uint64_t cost = 0;
  const auto consider = [&]() {
    if (best.evaluated >= max_plans)
      throw std::length_error("heat routes: portfolio budget exhausted before exact optimization");
    Values transmission(graph.links().size(), 1.);
    for (auto j : chosen)
      for (auto link : projects[j].links)
        transmission[link] = std::min(transmission[link], projects[j].transmission);
    auto a = assess(graph, demand, limits, transmission);
    if (!best.evaluated || rank(a) > rank(best.access) || (rank(a) == rank(best.access) && cost < best.cost)) {
      best.chosen = chosen;
      best.cost = cost;
      best.access = std::move(a);
    }
    ++best.evaluated;
  };
  consider();
  std::size_t next = 0;
  for (;;) {
    while (next < projects.size() && projects[next].cost > budget - cost)
      ++next;
    if (next == projects.size()) {
      if (chosen.empty()) break;
      const auto last = chosen.back();
      chosen.pop_back();
      cost -= projects[last].cost;
      next = last + 1;
    } else {
      chosen.push_back(next);
      cost += projects[next].cost;
      ++next;
      consider();
    }
  }
  return best;
}
} // namespace urban::heat_routes

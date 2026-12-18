// Round-trip access to fixed public-service sessions with indivisible places shared across all origins and groups.
#pragma once

#include <urban/journeys/journeys.hpp>
#include <morphe/combinatorics/flows.hpp>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>
#include <vector>

namespace urban::journeys {

using Count = std::int64_t;
inline constexpr Count population_limit = 2'147'483'647;

struct Cohort {
  Index home;
  Seconds earliest, home_by;
  Count people;
  Index group;
  bool step_free = false;
};

struct Slot {
  Index site;
  Seconds start, end;
  Count places;
  bool step_free = false;
};

struct Option {
  Index cohort, slot;
  Seconds leave, back; // latest departure from home, earliest arrival back home
};

namespace detail {
inline void validate(const std::vector<Cohort>& cohorts, const std::vector<Slot>& slots) {
  Count total = 0;
  for (const auto& c : cohorts) {
    check_time(c.earliest);
    check_time(c.home_by);
    if (c.earliest > c.home_by || c.people <= 0 || c.people > population_limit - total)
      throw std::invalid_argument("cohorts need ordered times and positive counts within the total population limit");
    total += c.people;
  }
  if (!total) throw std::invalid_argument("allocation needs a population");
  for (const auto& s : slots) {
    check_time(s.start);
    check_time(s.end);
    if (s.start >= s.end || s.places < 0 || s.places > population_limit)
      throw std::invalid_argument("slots need positive duration and a valid number of places");
  }
}
} // namespace detail

// Two searches per offered session and mobility class, shared by every cohort. A slot must be attended in full.
inline std::vector<Option> appointment_options(const Timetable& table, const std::vector<Cohort>& cohorts,
                                               const std::vector<Slot>& slots, Index max_boardings = 3) {
  detail::validate(cohorts, slots);
  bool needed[2] = {};
  for (const auto& c : cohorts) {
    table.check_stop(c.home);
    needed[c.step_free] = true;
  }
  std::vector<Option> result;
  for (Index j = 0; j < slots.size(); ++j) {
    const auto& s = slots[j];
    table.check_stop(s.site);
    if (!s.places) continue;
    for (bool accessible : {false, true}) {
      if (!needed[accessible] || (accessible && !s.step_free)) continue;
      const Rules rules{max_boardings, accessible};
      const auto outbound = table.latest_departures(s.site, s.start, rules);
      const auto inbound = table.arrivals(s.site, s.end, rules);
      for (Index i = 0; i < cohorts.size(); ++i) {
        const auto& c = cohorts[i];
        if (c.step_free != accessible) continue;
        const Seconds leave = outbound[c.home], back = inbound[c.home];
        if (leave != never && leave >= c.earliest && back <= c.home_by) result.push_back({i, j, leave, back});
      }
    }
  }
  return result;
}

enum class Priority {
  least_time, // among maximum-throughput assignments
  group_floor // first maximize minimum group coverage at that throughput, then minimize total time
};

struct Booking {
  Index option; // input index
  Count people;
};

struct Group {
  Index id;
  Count people = 0, without_option = 0, served = 0;
  Count denied_by_competition() const { return people - without_option - served; }
  double coverage() const { return static_cast<double>(served) / static_cast<double>(people); }
};

struct Allocation {
  Count people = 0, without_option = 0, served = 0;
  Seconds total_seconds = 0; // person-seconds out of home, excluding the service itself
  double minimum_coverage = 0;
  std::vector<Group> groups;
  std::vector<Count> served_by_cohort, occupied;
  std::vector<Booking> bookings;
  Count denied_by_competition() const { return people - without_option - served; }
};

// Options may be supplied externally, e.g. after additional eligibility tests. Each cohort-slot pair is unique.
inline Allocation allocate(const std::vector<Cohort>& cohorts, const std::vector<Slot>& slots,
                           const std::vector<Option>& options, Priority priority) {
  namespace flow = morphe::combinatorics;
  detail::validate(cohorts, slots);
  if (priority != Priority::least_time && priority != Priority::group_floor)
    throw std::invalid_argument("unknown allocation priority");

  Allocation result;
  std::map<Index, Index> group_index;
  std::vector<Index> membership;
  for (const auto& c : cohorts) {
    const auto [it, added] = group_index.emplace(c.group, group_index.size());
    if (added) result.groups.push_back({c.group});
    membership.push_back(it->second);
    result.groups[it->second].people += c.people;
    result.people += c.people;
  }
  const Index source = 0, surplus = 1, groups = 2, origins = groups + result.groups.size();
  const Index sites = origins + cohorts.size(), sink = sites + slots.size();
  std::vector<flow::FlowArc> arcs;
  const auto add = [&](Index u, Index v, Count cap, Seconds cost = 0) {
    arcs.push_back({u, v, static_cast<double>(cap), static_cast<double>(cost)});
  };

  // Reserving the floor amounts on arcs directly from the source leaves the balance in one common pool.
  add(source, surplus, result.people);
  for (Index g = 0; g < result.groups.size(); ++g) {
    add(source, groups + g, 0);
    add(surplus, groups + g, result.groups[g].people);
  }
  for (Index i = 0; i < cohorts.size(); ++i)
    add(groups + membership[i], origins + i, cohorts[i].people);
  for (Index j = 0; j < slots.size(); ++j)
    add(sites + j, sink, slots[j].places);

  const Index start = arcs.size();
  std::set<std::pair<Index, Index>> pairs;
  std::vector<bool> feasible(cohorts.size());
  std::vector<Seconds> costs;
  Seconds largest_cost = 0;
  for (const auto& edge : options) {
    const Index i = edge.cohort, j = edge.slot;
    if (i >= cohorts.size() || j >= slots.size() || !pairs.emplace(i, j).second)
      throw std::invalid_argument("invalid or duplicate cohort and slot pair");
    const auto& c = cohorts[i];
    const auto& s = slots[j];
    if (!s.places || (c.step_free && !s.step_free) || edge.leave < c.earliest || edge.leave > s.start ||
        edge.back < s.end || edge.back > c.home_by)
      throw std::invalid_argument("appointment option violates availability or eligibility");
    feasible[i] = true;
    const Seconds cost = (s.start - edge.leave) + (edge.back - s.end);
    largest_cost = std::max(largest_cost, cost);
    costs.push_back(cost);
    add(origins + i, sites + j, std::min(c.people, s.places), cost);
  }
  for (Index i = 0; i < cohorts.size(); ++i)
    if (!feasible[i]) {
      result.without_option += cohorts[i].people;
      result.groups[membership[i]].without_option += cohorts[i].people;
    }
  // The underlying flow engine uses binary64. Leave room for simple residual path lengths and reduced costs.
  if (largest_cost && static_cast<double>(sink + 1) * static_cast<double>(largest_cost) > 0x1p50)
    throw std::length_error("journey network exceeds exact path cost range");
  const auto throughput = flow::max_flow(sink + 1, arcs, source, sink, 0);
  const Count goal = static_cast<Count>(throughput.value);

  // Setting a rate a/b requires ceil(a*n_g/b) people served in group g. Integer products are bounded by
  // population_limit^2. Reaching goal then saturates every reserved arc, with no large penalty constants.
  const auto reserve = [&](Count a, Count b) {
    Count extra = goal;
    for (Index g = 0; g < result.groups.size(); ++g) {
      const Count n = result.groups[g].people, required = (a * n + b - 1) / b;
      if (extra < required) return false;
      extra -= required;
      arcs[1 + 2 * g].capacity = static_cast<double>(required);
      arcs[2 + 2 * g].capacity = static_cast<double>(n - required);
    }
    arcs[0].capacity = static_cast<double>(extra);
    return true;
  };
  Count num = 0, den = 1;
  if (priority == Priority::group_floor && goal > 0 && goal < result.people) {
    // In an optimal allocation some group attains the minimum. Search its possible numerators for every distinct size.
    std::set<Count> sizes;
    for (const auto& g : result.groups)
      sizes.insert(g.people);
    for (Count n : sizes) {
      Count lo = (num * n + den - 1) / den, hi = std::min(goal, n);
      while (lo <= hi) {
        const Count m = lo + (hi - lo) / 2;
        if (reserve(m, n) && flow::max_flow(sink + 1, arcs, source, sink, 0).value == throughput.value) {
          num = m;
          den = n;
          lo = m + 1;
        } else
          hi = m - 1;
      }
    }
  }
  if (!reserve(num, den)) throw std::logic_error("infeasible group coverage bound");
  const auto solution =
      flow::min_cost_flow(sink + 1, arcs, source, sink, throughput.value, std::numeric_limits<double>::infinity(), 0);
  if (solution.value != throughput.value) throw std::logic_error("allocation lost throughput");
  result.served_by_cohort.resize(cohorts.size());
  result.occupied.resize(slots.size());
  for (Index k = 0; k < options.size(); ++k) {
    const auto& e = options[k];
    const Count count = static_cast<Count>(solution.flow[start + k]);
    if (!count) continue;
    result.bookings.push_back({k, count});
    result.served_by_cohort[e.cohort] += count;
    result.occupied[e.slot] += count;
    result.groups[membership[e.cohort]].served += count;
    result.served += count;
    result.total_seconds += count * costs[k];
  }
  result.minimum_coverage = 1;
  for (const auto& g : result.groups)
    result.minimum_coverage = std::min(result.minimum_coverage, g.coverage());
  return result;
}

} // namespace urban::journeys
